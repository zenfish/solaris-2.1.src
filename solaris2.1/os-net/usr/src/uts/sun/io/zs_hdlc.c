/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)zs_hdlc.c 1.12	92/10/08 SMI"

/*
 *	HDLC protocol handler for Z8530 SCC.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/kmem.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/stat.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/buf.h>
#include <sys/mkdev.h>
#include <sys/cmn_err.h>
#include <sys/errno.h>
#include <sys/ksynch.h>
#include <sys/fcntl.h>

#include <sys/zsdev.h>
#include <sys/ser_sync.h>
#include <sys/debug/debug.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/strsun.h>
#include <sys/dlpi.h>

static char _depends_on[] = "drv/zs";

#define	MAXZSH		2		/* see me about sun4d... */
#define	MAXZSHCLONES	(MAXZSH * 4)	/* three clone opens per instance */
int zsh_timer_count = 10;
int zsh_default_mru = 1024;
extern timestruc_t hrestime;
extern int nzs;
extern struct zscom *zscom;
struct syncline *zssline;
struct ser_str *zsh_str = NULL;
unsigned char zsh_usedminor[MAXZSHCLONES];
kmutex_t *stp_lock;			/* protect linked ser_str list */

/*
 * The HDLC protocol
 */
extern void setzssoft();
extern void zsopinit(struct zscom *zs, struct zsops *zso);

int zsh_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result);
static int  zsh_identify(dev_info_t *dev);
static int  zsh_probe(dev_info_t *dev);
static int  zsh_attach(dev_info_t *dev, ddi_attach_cmd_t cmd);
static int  zsh_detach(dev_info_t *dev, ddi_detach_cmd_t cmd);
static int  zsh_open(queue_t *rq, dev_t *dev, int flag, int sflag, cred_t *cr);
static int  zsh_close(queue_t *rq, int flag);
static int  zsh_wput(queue_t *wq, mblk_t *mp);
static void zsh_start(struct syncline *zss);
static void zsh_ioctl(queue_t *wq, mblk_t *mp);

static struct module_info hdlc_minfo = {
	0x5a48,		/* module ID number: "ZH" */
	"zsh",		/* module name */
	0,		/* minimum packet size accepted */
	INFPSZ,		/* maximum packet size accepted */
	32*1024,	/* queue high water mark (bytes) */
	0		/* queue low water mark (bytes) */
};

static struct qinit hdlc_rinit = {
	putq,		/* input put procedure */
	NULL,		/* input service procedure */
	zsh_open,	/* open procedure */
	zsh_close,	/* close procedure */
	NULL,		/* reserved */
	&hdlc_minfo,	/* module info */
	NULL		/* reserved */
};

static struct qinit hdlc_winit = {
	zsh_wput,	/* output put procedure */
	NULL,		/* output service procedure */
	NULL,		/* open procedure */
	NULL,		/* close procedure */
	NULL,		/* reserved */
	&hdlc_minfo,	/* module info */
	NULL		/* reserved */
};

struct streamtab hdlctab = {
	&hdlc_rinit,	/* initialize read queue */
	&hdlc_winit,	/* initialize write queue */
	NULL,		/* mux read qinit */
	NULL		/* mux write qinit */
};

#define	ZSH_CONF_FLAG   (D_NEW | D_MP)

DDI_DEFINE_STREAM_OPS(zsh_ops, \
			zsh_identify, \
			zsh_probe, \
			zsh_attach, \
			zsh_detach, \
			nodev, \
			zsh_info, \
			ZSH_CONF_FLAG, \
			&hdlctab);


/*
 * This is the loadable module wrapper.
 */

#include <sys/errno.h>
#include <sys/modctl.h>

extern dseekneg_dold_flag;
extern struct mod_ops mod_driverops;


/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a driver */
	"Onboard serial HDLC/SDLC driver",
	&zsh_ops,	/* our own ops for this module */
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv,
	NULL
};

int
_init(void)
{
	return (mod_install(&modlinkage));
}

int
_fini(void)
{
	return (mod_remove(&modlinkage));
}

int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}


/*
 * The HDLC interrupt entry points.
 */
static void	zsh_txint(struct zscom *zs);
static void	zsh_xsint(struct zscom *zs);
static void	zsh_rxint(struct zscom *zs);
static void	zsh_srint(struct zscom *zs);
static int	zsh_softint(struct zscom *zs);

extern struct zsops zsops_null;
struct zsops zsops_hdlc = {
	zsh_txint,
	zsh_xsint,
	zsh_rxint,
	zsh_srint,
	zsh_softint
};

static int	zsh_program(struct zscom *zs, struct scc_mode *sm);
static void	zsh_setmstat(struct zscom *zs, int event);
static void	zsh_rxbad(struct zscom *zs);
static void	zsh_txbad(struct zscom *zs);
static void	zsh_watchdog(struct zscom *zs);
static void	zsh_callback(struct zscom *zs);


/*
 * The HDLC Driver.
 */

/*
 * Special macros to handle STREAMS operations.
 * These are required to address memory leakage problems.
 */

/*
 * Should be called holding only the adaptive (zs_excl) mutex.
 */
#define	zsh_getblock(zs) \
{ \
	register int n = ZSH_MAX_RSTANDBY; \
	while (--n >= zss->sl_rstandby_min) { \
		if (!zss->sl_rstandby[n]) { \
			if ((zss->sl_rstandby[n] = allocb(zss->sl_mru, \
							BPRI_MED)) == NULL){ \
				if ((zss->sl_txstate != TX_OFF) && \
				    (zss->sl_bufcid == 0)) { \
					zss->sl_bufcid = bufcall(zss->sl_mru, \
								BPRI_MED, \
						zsh_callback, (long)zs); \
					break; \
				} \
			} \
		} \
	} \
}

/*
 * Should be called holding the spin (zs_excl_hi) mutex.
 */
#define	ZSH_ALLOCB(mp) \
	{ \
		register int n = ZSH_MAX_RSTANDBY; \
		ASSERT(mutex_owned(zs->zs_excl_hi)); \
		mp = NULL; \
		while (--n >= 0)  { \
			if (mp = zss->sl_rstandby[n]) { \
				zss->sl_rstandby[n] = NULL; \
				if (n < zss->sl_rstandby_min) { \
					zss->sl_rstandby_min = n; \
				} \
				break; \
			} \
		} \
		ZSSETSOFT(zs); \
	}

/*
 * Should be called holding the spin (zs_excl_hi) mutex.
 */
#define	ZSH_PUTQ(mp) \
	{ \
		zss->sl_rdone[zss->sl_rdone_wptr] = mp; \
		if ((zss->sl_rdone_wptr)+1 == ZSH_RDONE_MAX) { \
			zss->sl_rdone_wptr = 0; \
		} else \
			zss->sl_rdone_wptr++; \
		if (zss->sl_rdone_wptr == zss->sl_rdone_rptr) { \
		SCC_BIS(9, (zs->zs_unit & 1) ? \
			ZSWR9_RESET_CHAN_B : ZSWR9_RESET_CHAN_A); \
		} \
	}

/*
 * Should be called holding the spin (zs_excl_hi) mutex.
 */
#define	ZSH_FREEMSG(mp) \
	{ \
		mp->b_datap->db_type = M_RSE; \
		ZSH_PUTQ(mp); \
	}

/*
 * Should be called holding only the adaptive (zs_excl) mutex.
 */
#define	ZSH_GETQ(mp) \
	{ \
		if (zss->sl_rdone_rptr != zss->sl_rdone_wptr) { \
			mp = zss->sl_rdone[zss->sl_rdone_rptr++]; \
			if (zss->sl_rdone_rptr == ZSH_RDONE_MAX) \
				zss->sl_rdone_rptr = 0; \
		} else { \
			mp = NULL; \
		} \
	}

/*
 * Should be called holding only the adaptive (zs_excl) mutex.
 */
#define	ZSH_FLUSHQ \
{ \
	register mblk_t *tmp; \
	while (1){ \
		ZSH_GETQ(tmp); \
		if (!(tmp)) \
			break; \
		freemsg(tmp); \
	} \
}


static int
zsh_identify(dev_info_t *dev)
{
	if (strcmp(ddi_get_name(dev), "zsh") == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

static int
zsh_probe(dev_info_t *dev)
{
	return (DDI_PROBE_DONTCARE);
}

/*ARGSUSED*/
static int
zsh_attach(dev_info_t *dev, ddi_attach_cmd_t cmd)
{
	register int	unit;
	char		name[2] = { '\0', '\0' };

	/*
	 * Since zsh is a child of the "pseudo" nexus, we can expect the
	 * attach routine to be called only once.  We need to create all
	 * necessary devices in one shot.  There is never more than one
	 * SCC chip that supports zsh devices.
	 */

	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);
	if (zscom == NULL)
		return (DDI_FAILURE);	/* zsattach not done */
	unit = 2 * ddi_get_instance(dev);
	if (unit > 1)
		return (DDI_FAILURE);	/* only use cpu ports */

	if (zssline == NULL) {
		zssline = (struct syncline *)
			kmem_zalloc (nzs * sizeof (struct syncline),
				KM_NOSLEEP);
	}

	if (ddi_create_minor_node(dev, "zsh", S_IFCHR,
	    NULL, DDI_PSEUDO, CLONE_DEV) == DDI_FAILURE) {
		ddi_remove_minor_node(dev, NULL);
		cmn_err(CE_WARN, "zsh clone device creation failed.\n");
		return (DDI_FAILURE);
	}

	name[0] = (char)(unit + '0');
	if (ddi_create_minor_node(dev, name, S_IFCHR,
	    unit, DDI_PSEUDO, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(dev, NULL);
		return (DDI_FAILURE);
	}

	unit++;
	name[0] = (char)(unit + '0');
	if (ddi_create_minor_node(dev, name, S_IFCHR,
	    unit, DDI_PSEUDO, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(dev, NULL);
		return (DDI_FAILURE);
	}
	stp_lock = (kmutex_t *)kmem_zalloc (sizeof (kmutex_t), KM_NOSLEEP);
	if (stp_lock == NULL)
		return (DDI_FAILURE);
	mutex_init(stp_lock, "zsh_stp_lock", MUTEX_DRIVER, (void *)0);

	return (DDI_SUCCESS);
}

/* ARGSUSED */
int
zsh_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int instance, error;
	register struct zscom *zs;

	if ((instance = UNIT(dev)) >= nzs)
		return (DDI_FAILURE);

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (zscom == NULL) {
			error = DDI_FAILURE;
		} else {
			zs = &zscom[instance];
			*result = (void *) zs->zs_dip;
			error = DDI_SUCCESS;
		}
		break;
	case DDI_INFO_DEVT2INSTANCE:
		*result = (void *)instance;
		error = DDI_SUCCESS;
		break;
	default:
		error = DDI_FAILURE;
	}
	return (error);
}

/*ARGSUSED*/
static int
zsh_detach(dev_info_t *dev, ddi_detach_cmd_t cmd)
{
	register struct zscom		*zs0, *zs1;
	register struct syncline	*zss0, *zss1;
	register int			instance;

	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);

	instance = (2 * ddi_get_instance(dev));
	zs0 = &zscom[instance];
	zs1 = &zscom[instance + 1];
	if ((zs0->zs_ops == &zsops_hdlc) || (zs1->zs_ops == &zsops_hdlc)) {
		return (DDI_FAILURE);		/* in use as zsh device */
	}
	zss0 = &zssline[instance];
	zss1 = &zssline[instance + 1];
	if ((zss0->sl_txstate != TX_OFF) ||
	    (zss1->sl_txstate != TX_OFF)) {
		return (DDI_FAILURE);		/* device(s) not closed */
	}
	kmem_free ((caddr_t)zssline, nzs * sizeof (struct syncline));
	mutex_destroy(stp_lock);
	kmem_free (stp_lock, sizeof (kmutex_t));
	ddi_remove_minor_node(dev, NULL);

	return (DDI_SUCCESS);
}

/*
 * Open routine.
 */

/*ARGSUSED*/
static int
zsh_open(queue_t *rq, dev_t *dev, int flag, int sflag, cred_t *cr)
{
	register struct zscom *zs;
	register struct syncline *zss;
	register struct ser_str *stp;
	register int	unit;
	register int	i;

	if (sflag != CLONEOPEN) {
		if (rq->q_ptr) {
			return (EBUSY);  /* We got a stream that is in use */
		}
		unit = UNIT(*dev);
		if (unit >= MAXZSH) {
			return (ENXIO);  /* unit not configured */
		}

		if ((zscom == NULL) || (zssline == NULL)) {
			return (ENXIO);  /* device not found by autoconfig */
		}
		zs = &zscom[unit];

		mutex_enter(zs->zs_excl);
		if ((zs->zs_ops != &zsops_null) &&
		    (zs->zs_ops != &zsops_hdlc)) {
			mutex_exit(zs->zs_excl);
			return (EBUSY);	 /* another protocol got here first */
		}

		zss = &zssline[unit];
		stp = zss->sl_stream;
		mutex_enter(stp_lock);
		stp = kmem_zalloc (sizeof (struct ser_str), KM_NOSLEEP);
		if (stp == NULL) {
			cmn_err(CE_WARN,
			    "zsh data open failed, no memory, rq=%x\n",
			    rq);
			mutex_exit(stp_lock);
			mutex_exit(zs->zs_excl);
			return (ENOMEM);
		}
		stp->str_lock = (kmutex_t *)
			kmem_zalloc (sizeof (kmutex_t), KM_NOSLEEP);
		mutex_init(stp->str_lock, "zsh_str_lock",
			MUTEX_DRIVER, (void *)0);
		stp->str_state = NULL;
		stp->str_com = (caddr_t)zs;
		zss->sl_stream = stp;
		mutex_exit(stp_lock);

		zss->sl_xhead = NULL;
		zss->sl_xactb = NULL;
		zss->sl_rhead = NULL;
		zss->sl_ractb = NULL;
		zss->sl_mstat = NULL;
		zss->sl_xstandby = NULL;

		zs->zs_priv = (caddr_t)zss;

		zss->sl_mru = zsh_default_mru;
		zss->sl_rstandby_min = 0;
		zsh_getblock(zs);
		zss->sl_rstandby_min = ZSH_MAX_RSTANDBY;
		if (zss->sl_rstandby[0] == NULL) {
			cmn_err(CE_WARN,
				"zsh_open: can't alloc message block\n");
			mutex_destroy(stp->str_lock);
			kmem_free (stp->str_lock, sizeof (kmutex_t));
			zss->sl_stream = NULL;
			kmem_free (stp, sizeof (struct ser_str));
			mutex_exit(zs->zs_excl);
			return (ENOSR);
		}
		mutex_enter(zs->zs_excl_hi);
		zss->sl_txstate = TX_OFF;
		zss->sl_rr0 = SCC_READ0();
		zss->sl_flags &= (SF_INITIALIZED | SF_FDXPTP);
		zsopinit(zs, &zsops_hdlc);
		if (zss->sl_flags & SF_INITIALIZED) {
			SCC_WRITE(3, (ZSWR3_RX_ENABLE |
				ZSWR3_RXCRC_ENABLE | ZSWR3_RX_8));
			SCC_WRITE(5, (ZSWR5_TX_8 | ZSWR5_DTR |
				ZSWR5_TXCRC_ENABLE));
			if (!(zss->sl_mode.sm_config & CONN_IBM)) {
				SCC_BIS(5, ZSWR5_RTS);
				zss->sl_rr0 |= ZSRR0_CTS;
				SCC_BIS(5, ZSWR5_TX_ENABLE);
			}
		}
		zss->sl_txstate = TX_IDLE;
		mutex_exit(zs->zs_excl_hi);
		mutex_exit(zs->zs_excl);
		mutex_enter(stp_lock);
	} else {
		mutex_enter(stp_lock);
		for (unit = MAXZSH; unit < MAXZSHCLONES; unit++)
			if (!zsh_usedminor[unit]) {
				zsh_usedminor[unit] = unit;
				break;
		}
		if (unit >= MAXZSHCLONES) {	/* no slots available */
			mutex_exit(stp_lock);
			return (ENODEV);
		}
		*dev = makedevice(getmajor(*dev), unit);

		stp = kmem_zalloc (sizeof (struct ser_str), KM_NOSLEEP);
		if (stp == NULL) {
			cmn_err(CE_WARN,
				"zsh clone open failed, no memory, rq=%x\n",
				rq);
			mutex_exit(stp_lock);
			return (ENOMEM);
		}
		stp->str_lock = (kmutex_t *)
				kmem_zalloc (sizeof (kmutex_t), KM_NOSLEEP);
		mutex_init(stp->str_lock, "zsh_str_lock",
			MUTEX_DRIVER, (void *)0);
		stp->str_state = STR_CLONE;
		stp->str_com = NULL;	/* can't determine without ppa */
	}
	stp->str_rq = rq;
	stp->str_inst = unit;
	stp->str_next = zsh_str;	/* add to linked list */
	zsh_str = stp;
	rq->q_ptr = WR(rq)->q_ptr = (caddr_t)stp;
	mutex_exit(stp_lock);
	if (!qprocsareon(rq))
		qprocson(rq);
	return (0);
}

/*
 * Close routine.
 */
/*ARGSUSED*/
static int
zsh_close(queue_t *rq, int flag)
{
	register struct ser_str *stp, *pstp;
	register struct zscom *zs;
	register struct syncline *zss;
	register u_char c;
	register int i;

	/*
	 * Note that a close is only called on the last close of a
	 * particular stream.  Assume that we need to do it all.
	 */
	stp = (struct ser_str *)rq->q_ptr;
	if (stp == NULL)
		return (0);			/* already been closed once */
	zs = (struct zscom *)stp->str_com;
	if (zs == NULL)
		return (0);			/* device never opened */
	qprocsoff(rq);				/* no new business after this */

	if (stp->str_state == STR_CLONE) {
		mutex_enter(stp_lock);
		zsh_usedminor[stp->str_inst] = 0;
	} else {
		zss = (struct syncline *)zs->zs_priv;
		mutex_enter(zs->zs_excl);
		ZSH_FLUSHQ;

		/*
		 * Stop the Watchdog Timer.
		 */
		if (SIO_WATCHDOG_ON)
			zss->sl_wd_id = untimeout(zss->sl_wd_id);

		/*
		 * Cancel outstanding "bufcall" request.
		 */
		if (zss->sl_bufcid) {
			unbufcall(zss->sl_bufcid);
			zss->sl_bufcid = 0;
		}

		mutex_enter(zs->zs_excl_hi);
		SCC_WRITE(5, 0);		/* Quiesce transmitter */
		SCC_WRITE(3, 0);		/* Quiesce receiver */
		SCC_WRITE0(ZSWR0_RESET_TXINT);		/* reset TX */
		SCC_WRITE0(ZSWR0_RESET_STATUS);		/* reset XS */
		c = SCC_READDATA();			/* reset RX */
		ZSDELAY();
		c = SCC_READDATA();
		ZSDELAY();
		c = SCC_READDATA();
		ZSDELAY();
		SCC_WRITE0(ZSWR0_RESET_ERRORS);
		mutex_exit(zs->zs_excl_hi);

		/*
		 * Free up everything we ever allocated.
		 */
		if (zss->sl_rhead) {
			freemsg(zss->sl_rhead);
			zss->sl_ractb = NULL;	/* already freed */
			zss->sl_rhead = NULL;
		}

		if (zss->sl_ractb) {
			freemsg(zss->sl_ractb);
			zss->sl_ractb = NULL;
		}

		for (i = 0; i < ZSH_MAX_RSTANDBY; i++) {
			if (zss->sl_rstandby[i]) {
				freemsg(zss->sl_rstandby[i]);
			}
			zss->sl_rstandby[i] = NULL;
		}

		if (zss->sl_xhead) {
			freemsg(zss->sl_xhead);
			zss->sl_xhead = NULL;
		}

		ZSH_FLUSHQ;

		if (zss->sl_xstandby) {
			freemsg(zss->sl_xstandby);
			zss->sl_xstandby = NULL;
		}

		if (zss->sl_mstat) {
			freemsg(zss->sl_mstat);
			zss->sl_mstat = NULL;
		}

		zss->sl_stream = NULL;		/* struct will be freed below */
		zss->sl_txstate = TX_OFF;	/* so it can't rearm in close */
		zsopinit(zs, &zsops_null);
		mutex_exit(zs->zs_excl);
		mutex_enter(stp_lock);
	}

	/*
	 * Remove ser_str structure from linked list
	 */
	for (pstp = NULL, stp = zsh_str;
		stp && (stp->str_rq != rq);
		pstp = stp, stp = stp->str_next);
	if (stp) {
		if (pstp)
			pstp->str_next = stp->str_next;
		else
			zsh_str = stp->str_next;
		mutex_destroy(stp->str_lock);
		kmem_free (stp->str_lock, sizeof (kmutex_t));
		kmem_free (stp, sizeof (struct ser_str));
	}
	mutex_exit(stp_lock);
	rq->q_ptr = WR(rq)->q_ptr = NULL;
	return (0);
}

/*
 * Put procedure for write queue.
 */
static int
zsh_wput(queue_t *wq, mblk_t *mp)
{
	register struct ser_str *stp = (struct ser_str *)wq->q_ptr;
	register struct zscom *zs;
	register struct syncline *zss = NULL;
	register u_char s0;
	register u_long	prim, error = 0;
	register union DL_primitives *dlp;
	register int	ppa;
	register mblk_t	*tmp;

	/*
	 * stp->str_com supplied by open or DLPI attach.
	 */
	if (stp == NULL) {
		freemsg(mp);
		return (0);
	}
	zs = (struct zscom *)stp->str_com;
	if ((zs == NULL) && (mp->b_datap->db_type != M_PROTO)) {
		freemsg(mp);
		cmn_err(CE_WARN,
		    "zsh: clone device %d must be attached before use!\n",
		    stp->str_inst);
		return (0);
	}

	if (stp->str_state == STR_CLONE) {	/* Clone opened, limited. */
		if ((mp->b_datap->db_type != M_PROTO) &&
		    (mp->b_datap->db_type != M_IOCTL)) {
			freemsg(mp);
			cmn_err(CE_WARN,
			    "zsh%x: invalid operation for clone dev.\n",
			    stp->str_inst);
			return (0);
		}
	} else {
		zss = (struct syncline *)zs->zs_priv;
	}

	switch (mp->b_datap->db_type) {

	case M_DATA:
		/*
		 * Queue the message up to be transmitted.
		 * Set "in progress" flag and call the start routine.
		 */
		if (!(zss->sl_flags & SF_INITIALIZED)) {
			cmn_err(CE_WARN,
				"zsh%x not initialized, can't send message",
				zs->zs_unit);
			freemsg(mp);
			return (0);
		}
		mutex_enter(zs->zs_excl);
		putq(wq, mp);
		if (!zss->sl_xstandby) {
			zss->sl_xstandby = getq(wq);
		}

		if (zss->sl_flags & SF_XMT_INPROG) {
			mutex_enter(zs->zs_excl_hi);
			if ((zss->sl_flags & SF_XMT_INPROG)) {
				mutex_exit(zs->zs_excl_hi);
				mutex_exit(zs->zs_excl);
				return (0);
			}
			mutex_exit(zs->zs_excl_hi);
		}

		if (!zss->sl_wd_id) {
			zss->sl_wd_count = zsh_timer_count;
			zss->sl_txstate = TX_IDLE;
			zss->sl_wd_id = timeout(zsh_watchdog, (caddr_t)zs,
					SIO_WATCHDOG_TICK);
		}

		mutex_enter(zs->zs_excl_hi);
		if (zss->sl_mode.sm_config & CONN_IBM) {
			SCC_BIS(15, ZSR15_CTS);
			SCC_BIS(5, ZSWR5_RTS);
			s0 = SCC_READ0();
			if (s0 & ZSRR0_CTS) {
				zss->sl_rr0 |= ZSRR0_CTS;
			} else {
				zss->sl_flags |= SF_XMT_INPROG;
				zss->sl_txstate = TX_RTS;
				zss->sl_rr0 &= ~ZSRR0_CTS;
				zss->sl_wd_count = zsh_timer_count;
				mutex_exit(zs->zs_excl_hi);
				mutex_exit(zs->zs_excl);
				return (0);
			}
		}
		zss->sl_wd_count = zsh_timer_count;
		zss->sl_flags |= SF_XMT_INPROG;
		zsh_start(zss);
		mutex_exit(zs->zs_excl_hi);
		mutex_exit(zs->zs_excl);
		break;

	case M_PROTO:
		/*
		 * Here is where a clone device finds out about the
		 * hardware it is going to attach to.  The request is
		 * validated and a ppa is extracted from it and validated.
		 * This number is used to index the hardware data structure
		 * and the protocol data structure, in case the latter
		 * was not provided by a data-path open before this.
		 */
		if (stp->str_state == STR_CLONE) {
			if (MBLKL(mp) < DL_ATTACH_REQ_SIZE) {
				prim = DL_ATTACH_REQ;
				error = DL_BADPRIM;
			} else {
				dlp = (union DL_primitives *)mp->b_rptr;
				prim = dlp->dl_primitive;
				if (prim != DL_ATTACH_REQ)
					error = DL_BADPRIM;
				else {
					ppa = dlp->attach_req.dl_ppa;
					if (ppa >= MAXZSH)
						error = DL_BADPPA;
					else {
						mutex_enter(stp->str_lock);
						zs = &zscom[ppa];
						stp->str_com = (caddr_t)zs;
						zs->zs_priv = (caddr_t)
								&zssline[ppa];
						mutex_exit(stp->str_lock);
					}
				}
			}
			if (error)
				dlerrorack(wq, mp, prim, error, 0);
			else
				dlokack(wq, mp, DL_ATTACH_REQ);
		} else {
			freemsg(mp);
			return (EINVAL);
		}
		break;

	case M_IOCTL:
		zsh_ioctl(wq, mp);
		break;

	/*
	 * We're at the bottom of the food chain, so we flush our
	 * write queue, clear the FLUSHW bit (so it doesn't go round
	 * and round forever), then flush our read queue (since there's
	 * no read put procedure down here) and pass it up for any
	 * higher modules to deal with in their own way.
	 */
	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW) {

			mutex_enter(zs->zs_excl);
			flushq(wq, FLUSHDATA);
			mutex_enter(zs->zs_excl_hi);
			tmp = zss->sl_xstandby;
			zss->sl_xstandby = NULL;
			mutex_exit(zs->zs_excl_hi);
			if (tmp)
				freemsg(tmp);
			mutex_exit(zs->zs_excl);
			*mp->b_rptr &= ~FLUSHW;
		}

		if (*mp->b_rptr & FLUSHR) {
			mutex_enter(zs->zs_excl);
			ZSH_FLUSHQ;
			mutex_exit(zs->zs_excl);
			qreply(wq, mp);  /* let the read queues have at it */
		} else
			freemsg(mp);
		break;

	default:
		/*
		 * "No, I don't want a subscription to Chain Store Age,
		 * thank you anyway."
		 */
		freemsg(mp);
		break;
	}
	return (0);
}

/*
 * Get the next message from the write queue, set up the necessary pointers,
 * state info, etc., and start the transmit "engine" by sending the first
 * character.  We'll then rotate through txint until done, then get an xsint.
 */
static void
zsh_start(struct syncline *zss)
{
	register struct zscom *zs;
	register queue_t *wq;
	register mblk_t *mp;
	register u_char s0;

	/*
	 * Attempt to grab the next M_DATA message off the queue (that's
	 * all that will be left after wput) and begin transmission.
	 * This routine is normally called after completion of a previous
	 * frame, or when zsh_wput gets a new message.  If we are in a
	 * mode that put us in the TX_RTS state, waiting for CTS, and CTS
	 * is not up yet, we have no business here.  Ditto if we're in
	 * either the TX_ACTIVE or TX_CRC states.  In these cases we
	 * don't clear SF_CALLSTART, so we don't forget there's work to do.
	 */
	ASSERT(zss->sl_stream);
	ASSERT(zss->sl_stream->str_com);
	ASSERT(zss->sl_stream->str_rq);
	zs = (struct zscom *)zss->sl_stream->str_com;
	wq = WR(zss->sl_stream->str_rq);

	switch (zss->sl_txstate) {

	/*
	 * In these states it is illegal to start transmitting a new message.
	 */
	case TX_ACTIVE:
	case TX_CRC:
		return;

	/*
	 * IBM/HDX: If we got put in this state because CTS was not up, and
	 * it's still not up, we must bail out.  Otherwise, fall through.
	 */
	case TX_RTS:
		if (!(SCC_READ0() & ZSRR0_CTS))
			return;

	default:
		if ((zss->sl_flags & SF_PHONY)) {
			zss->sl_flags &= ~SF_PHONY;
			SCC_BIC(5, ZSWR5_TX_ENABLE);
			SCC_BIC(5, ZSWR5_RTS);
			zss->sl_rr0 &= ~ZSRR0_CTS;
			zss->sl_txstate = TX_IDLE;
			if (mp = zss->sl_xstandby) {
				SCC_BIS(15, ZSR15_CTS);
				SCC_BIS(5, ZSWR5_RTS);
				s0 = SCC_READ0();
				if (s0 & ZSRR0_CTS) {
					zss->sl_rr0 |= ZSRR0_CTS;
					goto transmit;
				} else {
					zss->sl_flags |= SF_XMT_INPROG;
					zss->sl_txstate = TX_RTS;
					zss->sl_rr0 &= ~ZSRR0_CTS;
					zss->sl_wd_count = zsh_timer_count;
					return;
				}
			}
			zss->sl_flags &= ~SF_XMT_INPROG;
			return;
		}
		mp = zss->sl_xstandby;
		if (mp == NULL) {
			if (zss->sl_mode.sm_config & CONN_IBM &&
				!(zss->sl_flags & SF_FDXPTP)) {
				zss->sl_flags |= SF_PHONY;
				ZSH_ALLOCB(mp);
				if (!mp) {
					return;
				}
				mp->b_wptr = mp->b_rptr + 1;
				goto transmit;
			}
			zss->sl_txstate = TX_IDLE;
			zss->sl_flags &= ~SF_XMT_INPROG;
			return;
		}

transmit:
		ZSSETSOFT(zs);
		zss->sl_xstandby = NULL;
		zss->sl_xhead = mp;
		zss->sl_xactb = mp;
		zss->sl_wd_count = zsh_timer_count;
		if (zss->sl_mode.sm_config & CONN_IBM) {
			SCC_BIS(5, ZSWR5_TX_ENABLE);
		}
		zss->sl_txstate = TX_ACTIVE;
		zss->sl_ocnt = 0;
		SCC_BIS(10, ZSWR10_UNDERRUN_ABORT);	/* abort on underrun */
		SCC_WRITE0(ZSWR0_RESET_TXCRC);		/* reset transmit CRC */
		SCC_WRITEDATA(*zss->sl_xactb->b_rptr++);    /* resets TXINT */
		SCC_WRITE0(ZSWR0_RESET_EOM);		/* reset underrun bit */
		if (!(zss->sl_flags & SF_PHONY))
			zss->sl_ocnt++;
	}
	return;
}

/*
 * Process an "ioctl" message sent down to us.
 */
static void
zsh_ioctl(queue_t *wq, mblk_t *mp)
{
	register struct ser_str *stp = (struct ser_str *)wq->q_ptr;
	register struct zscom *zs = (struct zscom *)stp->str_com;
	register struct syncline *zss  = (struct syncline *)zs->zs_priv;
	register struct iocblk   *iocp = (struct iocblk *)mp->b_rptr;
	register struct scc_mode *sm;
	register struct sl_stats *st;
	register int		 *speed, *mru, *mtu;
	register u_char		 *msignals;
	register int		 error = 0;

	mutex_enter(zs->zs_excl);

	switch (iocp->ioc_cmd) {

	case S_IOCGETMODE:
		sm = (struct scc_mode *)mp->b_cont->b_rptr;
		bcopy ((char *)&zss->sl_mode, (char *)sm,
			sizeof (struct scc_mode));
		break;

	case S_IOCGETSTATS:
		st = (struct sl_stats *)mp->b_cont->b_rptr;
		bcopy ((char *)&zss->sl_st, (char *)st,
			sizeof (struct sl_stats));
		break;

	case S_IOCGETSPEED:
		speed = (int *)mp->b_cont->b_rptr;
		*speed = zss->sl_mode.sm_baudrate;
		break;

	case S_IOCGETMCTL:
		msignals = (u_char *)mp->b_cont->b_rptr;
		*msignals = zss->sl_rr0 & (ZSRR0_CD | ZSRR0_CTS);
		break;

	case S_IOCGETMRU:
		mru = (int *)mp->b_cont->b_rptr;
		*mru = zss->sl_mru;
		break;

	case S_IOCSETMODE:
		sm = (struct scc_mode *)mp->b_cont->b_rptr;
		if (sm->sm_rxclock == RXC_IS_PLL) {
			zss->sl_mode.sm_retval = SMERR_RXC;
			error = EINVAL;		/* not supported */
		} else {
			if (((zss->sl_mode.sm_config ^ sm->sm_config) &
				CONN_SIGNAL) != 0) { /* Changing, going... */
				if (sm->sm_config & CONN_SIGNAL) { /* ...up. */
					zss->sl_mstat = allocb(
						sizeof (struct sl_status),
						BPRI_MED);
				} else {			 /* ...down. */
					if (zss->sl_mstat)
						freemsg(zss->sl_mstat);
					zss->sl_mstat = NULL;
				}
			}
			if (!(sm->sm_config & CONN_IBM)) {
				if (sm->sm_config & CONN_HDX) {
					zss->sl_mode.sm_retval = SMERR_HDX;
					error = EINVAL;
					break;
				}
				if (sm->sm_config & CONN_MPT) {
					zss->sl_mode.sm_retval = SMERR_MPT;
					error = EINVAL;
					break;
				}
			}
			zss->sl_flags &= ~SF_FDXPTP;		/* "conmode" */
			if ((sm->sm_config & (CONN_HDX | CONN_MPT)) == 0)
				zss->sl_flags |= SF_FDXPTP;

			mutex_exit(zs->zs_excl);
			error = zsh_program(zs, sm);
			mutex_enter(zs->zs_excl);
		}
		break;

	case S_IOCCLRSTATS:
		(void) bzero ((caddr_t)&zss->sl_st, sizeof (struct sl_stats));
		break;

	case S_IOCSETMRU:
		mru = (int *)mp->b_cont->b_rptr;
		zss->sl_mru = *mru;
		break;

	default:
		error = EINVAL;

	}
	iocp->ioc_error = error;
	mp->b_datap->db_type = (error) ? M_IOCNAK : M_IOCACK;
	mutex_exit(zs->zs_excl);
	qreply(wq, mp);
}

/*
 * Transmit interrupt service procedure
 */
static void
zsh_txint(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register mblk_t *mp = zss->sl_xactb;
	register u_char rr0 = SCC_READ0();

	switch (zss->sl_txstate) {

	case TX_ACTIVE:
		if (mp->b_rptr < mp->b_wptr) {
			SCC_WRITEDATA(*mp->b_rptr++);
			zss->sl_ocnt++;
			break;
		}
		mp = mp->b_cont;
		zss->sl_xactb = mp;
		if (mp == NULL) {
			/*
			 * This is where the fun starts.  At this point the
			 * last character in the frame has been sent.  We
			 * issue a RESET_TXINT so we won't get another txint
			 * until the CRC has been completely sent.  Also we
			 * reset the Abort-On-Underrun bit so that CRC is
			 * sent at EOM, rather than an Abort.
			 */
			zss->sl_txstate = TX_CRC;
			SCC_WRITE0(ZSWR0_RESET_TXINT);
			if (!(zss->sl_flags & SF_PHONY)) {
				SCC_BIC(10, ZSWR10_UNDERRUN_ABORT);
			}
			zss->sl_st.opack++;
			zss->sl_st.ochar += zss->sl_ocnt;
			zss->sl_ocnt = 0;
			ZSH_FREEMSG(zss->sl_xhead);
			zss->sl_xhead = zss->sl_xactb = NULL;
			ZSSETSOFT(zs);
			break;
		} else {
			SCC_WRITEDATA(*mp->b_rptr++);
			zss->sl_ocnt++;
			break;
		}
	/*
	 * This txint means we have sent the CRC bytes at EOF.
	 * The next txint will mean we are sending or have sent the
	 * flag character at EOF, but we handle that differently, and
	 * enter different states, depending on whether we're IBM or not.
	 */
	case TX_CRC:
		if (zss->sl_mode.sm_config & CONN_IBM) {
			zss->sl_txstate = TX_FLAG;	/* IBM path */
		} else {
			zss->sl_txstate = TX_LAST;	/* non-IBM path */
			zsh_start(zss);
		}
		break;

	/*
	 * This txint means the closing flag byte is going out the door.
	 * We use this state to allow this to complete before dropping RTS.
	 */
	case TX_FLAG:
		zss->sl_txstate = TX_LAST;
		zsh_start(zss);
		break;

	/*
	 * Arriving here means the flag should be out and it's finally
	 * time to close the barn door.
	 */
	case TX_LAST:
		SCC_WRITE0(ZSWR0_RESET_TXINT);
		if (zss->sl_mode.sm_config & CONN_IBM) {
			SCC_BIC(5, ZSWR5_TX_ENABLE);
			SCC_BIC(5, ZSWR5_RTS);
			zss->sl_rr0 &= ~ZSRR0_CTS;
		}
		zss->sl_txstate = TX_IDLE;
		break;

	/*
	 * If transmit was aborted, do nothing - watchdog will recover.
	 */
	case TX_ABORTED:
	default:
		SCC_WRITE0(ZSWR0_RESET_TXINT);
		break;
	}
	return;
}

/*
 * External Status Change interrupt service procedure
 */
static void
zsh_xsint(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register mblk_t *mp;
	register u_char s0, x0;

	s0 = SCC_READ0();
	x0 = s0 ^ zss->sl_rr0;
	zss->sl_rr0 = s0;
	SCC_WRITE0(ZSWR0_RESET_STATUS);

	if (s0 & ZSRR0_TXUNDER) {
		switch (zss->sl_txstate) {
		/*
		 * A transmitter underrun has occurred.  If we are not
		 * here as the result of an abort sent by the watchdog
		 * timeout routine, we need to send an abort to flush
		 * the transmitter.  Otherwise there is a danger of
		 * trashing the next frame but still sending a good crc.
		 * The TX_ABORTED flag is set so that the watchdog
		 * routine can initiate recovery.
		 */
		case TX_ACTIVE:
			SCC_WRITE0(ZSWR0_RESET_TXINT);
			zss->sl_st.underrun++;
			zsh_txbad(zs);
			if (!(zss->sl_mode.sm_config & CONN_IBM)) {
				SCC_WRITE0(ZSWR0_SEND_ABORT);
				zss->sl_txstate = TX_ABORTED;
			}
			break;

		default:
			break;
		}
	}

	if ((x0 & ZSRR0_BREAK) && (s0 & ZSRR0_BREAK)) {
		zss->sl_st.abort++;
		zsh_rxbad(zs);

	} else if ((zss->sl_rhead) && (s0 & ZSRR0_SYNC)) {
		/*
		 * Tricky code to avoid disaster in the case where
		 * an abort was detected while receiving a packet,
		 * but the abort did not last long enough to be
		 * detected by zsh_xsint - this can happen since
		 * the ZSRR0_BREAK is not latched.  Since an abort
		 * will automatically cause the SCC to enter
		 * hunt mode, hopefully, the sync/hunt bit will be
		 * set in this case (although if the interrupt is
		 * sufficiently delayed, the SCC may have sync'ed
		 * in again if it has detected a flag).
		 */
		zss->sl_st.abort++;
		zsh_rxbad(zs);
	}

	if ((x0 & s0 & ZSRR0_CTS) && (zss->sl_txstate == TX_RTS)) {
		zsh_start(zss);
	}

	/*
	 * We don't care about CTS transitions unless we are in either
	 * IBM or SIGNAL mode, or both.  So, if we see CTS drop, and we
	 * care, and we are not idle, send up a report message.
	 */
	if ((zss->sl_mode.sm_config & (CONN_IBM | CONN_SIGNAL)) &&
	    (x0 & ZSRR0_CTS) && ((s0 & ZSRR0_CTS) == 0) &&
	    (zss->sl_txstate != TX_IDLE)) {
		zsh_setmstat(zs, CS_CTS_DOWN);
		zss->sl_st.cts++;
		zsh_txbad(zs);
	}

	if ((x0 & ZSRR0_CD) && ((s0 & ZSRR0_CD) == 0) &&
	    (zss->sl_mode.sm_config & CONN_SIGNAL) &&
	    (zss->sl_flags & SF_RECEIVING)) {
		zsh_setmstat(zs, CS_DCD_DOWN);
		zss->sl_st.dcd++;
		zsh_rxbad(zs);
	}
	return;
}

/*
 * Receive interrupt service procedure
 */
static void
zsh_rxint(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register mblk_t *bp = zss->sl_ractb;
	register u_char c;

	if ((bp = zss->sl_ractb) == NULL) {
		ZSH_ALLOCB(zss->sl_ractb);
		bp = zss->sl_ractb;
	}

	while (bp) {
		if (zss->sl_rhead == NULL) {	/* Beginning of frame */
			zss->sl_rhead = bp;
			zss->sl_flags |= SF_RECEIVING;
			SCC_BIS(15, ZSR15_BREAK);
			zss->sl_rr0 &= ~ZSRR0_BREAK;
			if (zss->sl_mode.sm_config & (CONN_IBM|CONN_SIGNAL)) {
				SCC_BIS(15, ZSR15_CD);
				zss->sl_rr0 |= ZSRR0_CD;
			}
		}
		if (bp->b_wptr >= bp->b_datap->db_lim) {
			ZSH_ALLOCB(bp->b_cont);
			bp = zss->sl_ractb = bp->b_cont;
			continue;
		}
		c = SCC_READDATA();		/* Also resets interrupt */
		*bp->b_wptr++ = c;
		return;
	}
	zss->sl_st.nobuffers++;
	zsh_rxbad(zs);
	return;
}

/*
 * Special Receive Condition Interrupt routine
 */
static void
zsh_srint(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register mblk_t *bp;
	register u_char s1, c;

	SCC_READ(1, s1);
	c = SCC_READDATA();
	SCC_WRITE0(ZSWR0_RESET_ERRORS);

	if (s1 & ZSRR1_RXEOF) {			/* end of frame */
		if (s1 & ZSRR1_FE) {		/* bad CRC */
			zss->sl_st.crc++;
			zsh_rxbad(zs);
			return;
		}

		SCC_BIC(15, ZSR15_BREAK);
		if (zss->sl_mode.sm_config & (CONN_IBM|CONN_SIGNAL)) {
			SCC_BIC(15, ZSR15_CD);
		}
		if ((bp = zss->sl_ractb) == 0) {	/* confused */
			return;
		}
		if (zss->sl_rhead == 0) {	/* confused */
			return;
		}

		/*
		 * Drop one CRC byte from length because it came in
		 * before the special interrupt got here.
		 */
		bp->b_wptr--;
		if (bp->b_wptr < bp->b_rptr) {
			bp->b_wptr = bp->b_rptr;
		}

		/*
		 * put on done queue
		 */
		ZSH_PUTQ(zss->sl_rhead);
		zss->sl_rhead = NULL;
		ZSH_ALLOCB(zss->sl_ractb);
		zss->sl_flags &= ~SF_RECEIVING;
		ZSSETSOFT(zs);

	} else if (s1 & ZSRR1_DO) {
		zss->sl_st.overrun++;
		zsh_rxbad(zs);
	}
	return;
}

/*
 * Handle a second stage interrupt.
 * Does mostly lower priority buffer management stuff.
 */
static int
zsh_softint(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register queue_t *q;
	register mblk_t *mp;

	mutex_enter(zs->zs_excl);
	if (zss->sl_stream == NULL || (q = zss->sl_stream->str_rq) == NULL) {
		mutex_exit(zs->zs_excl);
		return (0);
	}

	/*
	 * Make sure the receiver has an available message block.
	 */
	zsh_getblock(zs);

	/*
	 * Send up any received messages and modem signal changes.
	 */
	enterstr(q);
	enterq(q);
	if ((mp = zss->sl_mstat) && (zss->sl_flags & SF_DOSTAT)) {
		mp->b_datap->db_type = M_PROTO;
		mp->b_wptr += sizeof (struct sl_status);
		putnext(q, mp);
		zss->sl_mstat = allocb(sizeof (struct sl_status), BPRI_MED);
	}

	while (1) {
		ZSH_GETQ(mp);
		if (!mp)
			break;
		if (mp->b_datap->db_type == M_RSE) {
			freemsg(mp);
			continue;
		}
		if (mp->b_datap->db_type == M_DATA) {
			zss->sl_st.ichar += msgdsize(mp);
			zss->sl_st.ipack++;
		}
		if (!(canputnext(q))) {
			zss->sl_st.ierror++;
			freemsg(mp);
			continue;
		}
		putnext(q, mp);
	}
	leaveq(q);
	leavestr(q);

	if (!zss->sl_xstandby) {
		q = WR(zss->sl_stream->str_rq);
		if (q != NULL) {
			enterstr(q);
			enterq(q);
			zss->sl_xstandby = getq(q);
			leaveq(q);
			leavestr(q);
		}
	}

	mutex_exit(zs->zs_excl);
	return (0);
}

/*
 * Initialization routine.
 * Sets Clock sources, baud rate, modes and miscellaneous parameters.
 */
static int
zsh_program(struct zscom *zs, struct scc_mode *sm)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register struct zs_prog *zspp;
	register u_short	tconst = 0;
	register int	wr11 = 0;
	register int	baud = 0;
	register int	pll = 0;
	register int	speed = 0;
	register int	flags = ZSP_SYNC;
	int		err = 0;

	ddi_trigger_softintr(zs);	/* get our house in order */

	mutex_enter(zs->zs_excl);

	switch (sm->sm_txclock) {
		case TXC_IS_TXC:
			wr11 |= ZSWR11_TXCLK_TRXC;
			break;
		case TXC_IS_RXC:
			wr11 |= ZSWR11_TXCLK_RTXC;
			break;
		case TXC_IS_BAUD:
			wr11 |= ZSWR11_TXCLK_BAUD;
			wr11 |= ZSWR11_TRXC_OUT_ENA + ZSWR11_TRXC_XMIT;
			baud++;
			break;
		case TXC_IS_PLL:
			wr11 |= ZSWR11_TXCLK_DPLL;
			pll++;
			break;
		default:
			zss->sl_mode.sm_retval = SMERR_TXC;
			err = EINVAL;
			goto out;
	}
	switch (sm->sm_rxclock) {
		case RXC_IS_RXC:
			wr11 |= ZSWR11_RXCLK_RTXC;
			break;
		case RXC_IS_TXC:
			wr11 |= ZSWR11_RXCLK_TRXC;
			break;
		case RXC_IS_BAUD:
			wr11 |= ZSWR11_RXCLK_BAUD;
			baud++;
			break;
		case RXC_IS_PLL:
			wr11 |= ZSWR11_RXCLK_DPLL;
			pll++;
			break;
		default:
			zss->sl_mode.sm_retval = SMERR_RXC;
			err = EINVAL;
			goto out;
	}
	if (baud && pll) {
		zss->sl_mode.sm_retval = SMERR_PLL;
		err = EINVAL;
		goto out;
	}
	if (pll && !(sm->sm_config & CONN_NRZI)) {
		zss->sl_mode.sm_retval = SMERR_PLL;
		err = EINVAL;
		goto out;
	}

	/*
	 * If we're going to use the BRG and the speed we want is != 0...
	 */
	if ((baud) && (speed = sm->sm_baudrate)) {
		tconst = (PCLK + speed) / (2 * speed) - 2;
		if (tconst == 0) {
			zss->sl_mode.sm_retval = SMERR_BAUDRATE;
			err = EINVAL;
			goto out;
		}
		sm->sm_baudrate = PCLK / (2 * ((int)tconst + 2));
	} else {
		tconst = 0;	/* Stop BRG.  Also quiesces pin 24. */
	}

	if (pll) {
		speed  = sm->sm_baudrate * 32;
		tconst = (PCLK + speed) / (2 * speed) - 2;
		if (tconst == 0) {
			zss->sl_mode.sm_retval = SMERR_BAUDRATE;
			err = EINVAL;
			goto out;
		}
		speed = PCLK / (2 * ((int)tconst + 2));
		sm->sm_baudrate = speed / 32;
		flags |= ZSP_PLL;
	}

	if ((sm->sm_config & (CONN_LPBK|CONN_ECHO)) == (CONN_LPBK|CONN_ECHO)) {
		zss->sl_mode.sm_retval = SMERR_LPBKS;
		err = EINVAL;
		goto out;
	}
	if (sm->sm_config & CONN_LPBK)
		flags |= ZSP_LOOP;
	if (sm->sm_config & CONN_NRZI)
		flags |= ZSP_NRZI;
	if (sm->sm_config & CONN_ECHO)
		flags |= ZSP_ECHO;

	while ((zspp = (struct zs_prog *)
	    kmem_zalloc (sizeof (struct zs_prog), KM_NOSLEEP)) == NULL)
		;

	zspp->zs = zs;
	zspp->flags = (u_char)flags;
	zspp->wr4 = ZSWR4_SDLC;
	zspp->wr11 = (u_char)wr11;
	zspp->wr12 = (u_char)(tconst & 0xff);
	zspp->wr13 = (u_char)((tconst >> 8) & 0xff);
	zspp->wr3 = (u_char)(ZSWR3_RX_ENABLE | ZSWR3_RXCRC_ENABLE | ZSWR3_RX_8);
	zspp->wr5 = (u_char)(ZSWR5_TX_8 | ZSWR5_DTR | ZSWR5_TXCRC_ENABLE);
	if (zss->sl_flags & SF_FDXPTP) {
		zspp->wr5 |= ZSWR5_RTS;
		zss->sl_rr0 |= ZSRR0_CTS;		/* Assume CTS is high */
	}
	if (sm->sm_config & CONN_IBM) {
		zspp->wr15 = (u_char)
			(ZSR15_TX_UNDER | ZSR15_BREAK | ZSR15_SYNC | ZSR15_CTS);
	} else {
		zspp->wr5 |= ZSWR5_TX_ENABLE;
		zspp->wr15 = (u_char)
				(ZSR15_TX_UNDER | ZSR15_BREAK | ZSR15_SYNC);
		if (sm->sm_config & CONN_SIGNAL)
			zspp->wr15 |= ZSR15_CTS;
	}

	mutex_enter(zs->zs_excl_hi);
	zs_program(zspp);
	zss->sl_flags |= SF_INITIALIZED;
	mutex_exit(zs->zs_excl_hi);
	kmem_free ((caddr_t)zspp, sizeof (struct zs_prog));
	bzero ((caddr_t)&zss->sl_st, (u_int)sizeof (struct sl_stats));
	bcopy ((char *)sm, (char *)&zss->sl_mode, sizeof (struct scc_mode));
	zss->sl_mode.sm_retval = 0;	/* successful */
out:
	mutex_exit(zs->zs_excl);
	return (err);
}

/*
 * Function to store modem signal changes in sl_mstat field.
 * Note that these events are supposed to be so far apart in time that
 * we should always be able to send up the event and allocate a message
 * block before another one happens.  If not, we'll overwrite this one.
 */
static void
zsh_setmstat(struct zscom *zs, int event)
{
	register struct syncline *zss  = (struct syncline *)zs->zs_priv;
	register struct sl_status *mstat;

	if ((zss->sl_mstat != NULL) && (zss->sl_mode.sm_config & CONN_SIGNAL)) {
		mstat = (struct sl_status *)zss->sl_mstat->b_wptr;
		mstat->type = (zss->sl_mode.sm_config & CONN_IBM) ?
				SLS_LINKERR : SLS_MDMSTAT;
		mstat->status = event;
		mstat->tstamp = hrestime;
		ZSSETSOFT(zs);
	}
	return;
}

/*
 * Received Bad Frame procedure
 */
static void
zsh_rxbad(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register u_char c;

	SCC_BIC(15, ZSR15_BREAK);
	if (zss->sl_mode.sm_config & CONN_IBM) {
		SCC_BIC(15, ZSR15_CD);
		SCC_BIC(3, ZSWR3_RX_ENABLE);
	}

	/*
	 * swallow bad characters
	 */
	c = SCC_READDATA();
	c = SCC_READDATA();
	c = SCC_READDATA();

	SCC_BIS(3, ZSWR3_HUNT);	/* enter hunt mode - ignores rest of frame */

	zss->sl_st.ierror++;

	/*
	 * Free active receive message.
	 */
	if (zss->sl_rhead) {
		ZSH_FREEMSG(zss->sl_rhead);
		zss->sl_ractb = NULL;
	}
	if (zss->sl_rhead) {
		zss->sl_rhead = NULL;
		ZSH_ALLOCB(zss->sl_ractb);
	}
	if (zss->sl_mode.sm_config & CONN_IBM) {
		SCC_BIS(3, ZSWR3_RX_ENABLE);
	}
	ZSSETSOFT(zs);
}

/*
 * Transmit error procedure
 */
static void
zsh_txbad(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register mblk_t *mp;

	if (zss->sl_xhead) {		/* free the message we were sending */
		ZSH_FREEMSG(zss->sl_xhead);
		zss->sl_xactb = NULL;
	}
	zss->sl_xhead = NULL;

	if (zss->sl_mode.sm_config & CONN_IBM) {
		SCC_BIC(5, ZSWR5_TX_ENABLE);	/* disable transmitter */
		if (!(zss->sl_flags & SF_FDXPTP)) {
			/* drop RTS and our notion of CTS */
			SCC_BIC(5, ZSWR5_RTS);
			zss->sl_rr0 &= ~ZSRR0_CTS;
		}
	}
	zss->sl_txstate = TX_IDLE;
	if (!(zss->sl_flags & SF_PHONY))
		zss->sl_st.oerror++;

	return;
}

/*
 * Transmitter watchdog timeout routine
 */
static void
zsh_watchdog(struct zscom *zs)
{
	register struct syncline *zss = (struct syncline *)zs->zs_priv;
	register queue_t *wq;
	register mblk_t *mp;

	/*
	 * The main reason for this routine is because, under some
	 * circumstances, a transmit interrupt may get lost (ie., if
	 * underrun occurs after the last character has been sent, and
	 * the tx interrupt following the abort gets scheduled before
	 * the current tx interrupt has been serviced).  Transmit can
	 * also get hung if the cable is pulled out and the clock was
	 * coming in from the modem.
	 */

	if ((zss->sl_stream) && (zss->sl_stream->str_rq))
		wq = WR(zss->sl_stream->str_rq);
	else
		return;		/* guard against close/callback race */

	mutex_enter(zs->zs_excl);
	switch (zss->sl_txstate) {

	case TX_ABORTED:
		/*
		 * Transmitter was hung ... try restarting it.
		 */
		zss->sl_txstate = (zss->sl_mode.sm_config & CONN_HDX) ?
					TX_RTS : TX_IDLE;
		mutex_enter(zs->zs_excl_hi);
		zsh_start(zss);
		mutex_exit(zs->zs_excl_hi);
		break;

	case TX_ACTIVE:
		/*
		 * Transmit is hung for some reason. Reset tx interrupt.
		 * Flush transmit fifo by sending an abort command
		 * which also sets the Underrun/EOM latch in WR0 and in
		 * turn generates an External Status interrupt that
		 * will reset the necessary message buffer pointers.
		 * The watchdog timer will cycle again to allow the SCC
		 * to settle down after the abort command.  The next
		 * time through we'll see that the state is now TX_ABORTED
		 * and call zsh_start to grab a new message.
		 */
		if (--zss->sl_wd_count <= 0) {
			mutex_enter(zs->zs_excl_hi);
			SCC_WRITE0(ZSWR0_RESET_TXINT);
			SCC_WRITE0(ZSWR0_SEND_ABORT);
			zsh_txbad(zs);
			zss->sl_txstate = TX_ABORTED; /* must be after txbad */
			mutex_exit(zs->zs_excl_hi);
			cmn_err(CE_WARN, "zsh%x: transmit hung\n", zs->zs_unit);
		}
		break;

	case TX_RTS:
		/*
		 * Timer expired after we raised RTS.  CTS never came up.
		 * Call zsh_txbad, which should know what to do for all modes.
		 */
		mutex_enter(zs->zs_excl_hi);
		if (--zss->sl_wd_count <= 0) {
			zss->sl_st.cts++;
			zsh_txbad(zs);
			zsh_setmstat(zs, CS_CTS_TO);
			ZSSETSOFT(zs);
		}
		mutex_exit(zs->zs_excl_hi);
		break;

	default:
		break;
	}

	if (zss->sl_txstate != TX_OFF)
		zss->sl_wd_id = timeout(zsh_watchdog, (caddr_t)zs,
					SIO_WATCHDOG_TICK);
	else
		zss->sl_wd_id = 0;	/* safety */

	mutex_exit(zs->zs_excl);
	return;
}

static void
zsh_callback(struct zscom *zs)
{
	register struct syncline *zss;
	mutex_enter(zs->zs_excl);
	zss = (struct syncline *)zs->zs_priv;
	zsh_getblock(zs);
	mutex_exit(zs->zs_excl);
}
