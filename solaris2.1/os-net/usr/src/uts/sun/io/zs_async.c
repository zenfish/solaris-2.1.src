/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)zs_async.c 1.109	92/11/01 SMI"

/*
 *	Asynchronous protocol handler for Z8530 chips
 *	Handles normal UNIX support for terminals & modems
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/kmem.h>
#include <sys/termios.h>
#include <sys/termio.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/tty.h>
#include <sys/ptyvar.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/buf.h>
#include <sys/reboot.h>
#include <sys/mkdev.h>
#include <sys/cmn_err.h>

#include <sys/strtty.h>
#include <sys/suntty.h>		/* XXX - temporary */

#include <sys/ksynch.h>

#include <sys/clock.h>
#include <sys/cpu.h>
#include <sys/consdev.h>
#include <sys/zsdev.h>
#include <sys/ser_async.h>
#include <sys/debug/debug.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/promif.h>

extern kcondvar_t lbolt_cv;
char		 *zssoftCAR;
extern int	 nzs;
extern struct zscom *zscom;
struct asyncline *zsaline;

int zsticks = 3;	/* polling frequency */
int zsasoftdtr = 0;	/* if nonzero, softcarrier raises dtr at attach */
int zsb134_weird = 0;	/* if set, old weird B134 behavior */

#define	NSPEED	16	/* max # of speeds */
u_short	zs_speeds[NSPEED] = {
	0,
	ZSPEED(50),
	ZSPEED(75),
	ZSPEED(110),
#ifdef lint
	ZSPEED(134),
#else
	ZSPEED(269/2),			/* XXX - This is sleazy */
#endif
	ZSPEED(150),
	ZSPEED(200),
	ZSPEED(300),
	ZSPEED(600),
	ZSPEED(1200),
	ZSPEED(1800),
	ZSPEED(2400),
	ZSPEED(4800),
	ZSPEED(9600),
	ZSPEED(19200),
	ZSPEED(38400),
};

#define	SLAVIO_BUG	/* this workaround required to fix bug 1102778 */

static int  zsa_open(queue_t *rq, dev_t *dev, int flag, int sflag, cred_t *cr);
static int  zsa_close(queue_t *q, int flag);
static int  zsa_wput(queue_t *q, mblk_t *mp);
void	    zsa_init(struct zscom *zs);

static struct module_info asyncm_info = {
	0,
	"zs",
	0,
	INFPSZ,
	2048,
	128
};

static struct qinit async_rinit = {
	putq,
	NULL,
	zsa_open,
	zsa_close,
	NULL,
	&asyncm_info,
	NULL
};

static struct qinit async_winit = {
	zsa_wput,
	NULL,
	NULL,
	NULL,
	NULL,
	&asyncm_info,
	NULL
};

struct streamtab asynctab = {
	&async_rinit,
	&async_winit,
	NULL,
	NULL,
};

/*
 * The async interrupt entry points.
 */
static void	zsa_txint(struct zscom *zs);
static void	zsa_xsint(struct zscom *zs);
static void	zsa_rxint(struct zscom *zs);
static void	zsa_srint(struct zscom *zs);
static int	zsa_softint(struct zscom *zs);

extern struct zsops zsops_null;
struct zsops zsops_async = {
	zsa_txint,
	zsa_xsint,
	zsa_rxint,
	zsa_srint,
	zsa_softint
};

extern dev_info_t *zs_get_dev_info(dev_t dev, int otyp);
extern void setzssoft();
extern void zsopinit(struct zscom *zs, struct zsops *zso);
extern void zs_program(struct zs_prog *zspp);

static int	zsa_poll(int repeats);
static int	zsa_process(struct asyncline *za);
static void	zsa_reioctl(long unit);
static void	zsa_ioctl(struct asyncline *za, queue_t *q, mblk_t *mp);
static int	dmtozs(int bits);
static int	zstodm(int bits);
static void	zsa_program(struct asyncline *za);
static int	zsa_restart(struct asyncline *za);
static void	zsa_start(struct asyncline *za);
static void	zsa_resume(struct asyncline *za);
int		zsgetspeed(dev_t dev);

/* ARGSUSED */
int
zsc_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int instance, error;
	register struct zscom *zs;
	register struct asyncline *za;

	if ((instance = UNIT(dev)) >= nzs)
		return (DDI_FAILURE);

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		za = &zsaline[instance];
		zs = za->za_common;
		if (zs == NULL) {
			error = DDI_FAILURE;
		} else {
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

/*
 * The Asynchronous Driver.
 */

/*
 * Determine if the zsminor device is in use as either a stdin or stdout
 * device, so we can be careful about how we initialize the DUART, if
 * it is, in fact, in use.
 *
 * Since this is expensive, we do it once and store away the answers,
 * since this gets called a number of times per phyical zs device.
 * Perhaps, this should be in a loadable module, so it can get thrown
 * away after all the zs devices are attached?
 */

/*
 * To determine if a given unit is being used by the PROM,
 * we need to map stdin/stdout devices as known to the PROM
 * to zs internal minor device numbers:
 *
 * PROM (real device)		zs minor	device
 *
 * "zs", 0, "a"			0		ttya
 * "zs", 0, "b"			1		ttyb
 * "zs", 1, "a"			2		keyboard
 * "zs", 1, "b"			3		mouse
 * "zs", 2, "a"			4		ttyc
 * "zs", 2, "b"			5		ttyd
 *
 * The following value mapping lines assume that insource
 * and outsink map as "screen, a, b, c, d, ...", and that
 * zs minors are "a, b, kbd, mouse, c, d, ...".
 */

static int zsa_inuse;		/* Strictly for debugging */

int
zsa_channel_is_active_in_rom(dev_info_t *dev, int zsminor)
{
	char pathname[OBP_MAXDEVNAME];
	char default_pathname[OBP_MAXDEVNAME];
	char *stdioname;
	char minordata[3];

	/*
	 * Basically, get my name and compare it to stdio devnames
	 * and if we get a match, then the device is in use as either
	 * stdin or stdout device (console tip line or keyboard device).
	 *
	 * We get two forms of the pathname, one complete with the
	 * the channel number, and if the channel is 'a', then
	 * we also deal with the user's ability to default to
	 * channel 'a', by omitting the channel number option.
	 * We then compare these pathnames to both the stdin and
	 * stdout pathnames.  If any of these match, then the channel
	 * is in use.
	 */

	ddi_pathname(dev, pathname);		/* device pathname */
	default_pathname[0] = (char)0;  /* default pathname if channel 'a' */
	if ((zsminor & 1) == 0)
		(void) strcpy(default_pathname, pathname);
	minordata[0] = ':';
	minordata[1] = (char)('a' + (zsminor & 1));
	minordata[2] = (char)0;
	(void) strcat(pathname, minordata);

	stdioname = prom_stdinpath(cputype);
	if (strcmp(pathname, stdioname) == 0)  {
		zsa_inuse |= (1 << zsminor);
		return (1);
	}
	if (strcmp(default_pathname, stdioname) == 0)  {
		zsa_inuse |= (1 << zsminor);
		return (1);
	}

	stdioname = prom_stdoutpath(cputype);
	if (strcmp(pathname, stdioname) == 0)  {
		zsa_inuse |= (1 << zsminor);
		return (1);
	}
	if (strcmp(default_pathname, stdioname) == 0)  {
		zsa_inuse |= (1 << zsminor);
		return (1);
	}

	return (0);
}

void
zsa_init(struct zscom *zs)
{
	register struct asyncline *za;

	/*
	 * This routine is called near the end of the zs module's attach
	 * process.  It initializes the TTY protocol-private data for this
	 * channel that needs to be in place before interrupts are enabled.
	 */
	if (zsaline == NULL) {
		zsaline = (struct asyncline *)
		    kmem_zalloc((nzs * sizeof (struct asyncline)), KM_SLEEP);
	}
	mutex_enter(zs->zs_excl);
	mutex_enter(zs->zs_excl_hi);
	za = &zsaline[zs->zs_unit];
	za->za_common = zs;
	za->za_flags_cv = COND_ALLOC();
	if (zssoftCAR[zs->zs_unit])
		za->za_ttycommon.t_flags |= TS_SOFTCAR;

	/*
	 * Raise modem control lines on serial ports associated
	 * with the console and (optionally) softcarrier lines.
	 * Drop modem control lines on all others so that modems
	 * will not answer and portselectors will skip these
	 * lines until they are opened by a getty.
	 */
	if (zsa_channel_is_active_in_rom(zs->zs_dip, zs->zs_unit))
		(void) zsmctl(zs, ZS_ON, DMSET);	/* raise dtr */
	else if (zsasoftdtr && (za->za_ttycommon.t_flags & TS_SOFTCAR))
		(void) zsmctl(zs, ZS_ON, DMSET);	/* raise dtr */
	else
		(void) zsmctl(zs, ZS_OFF, DMSET);	/* drop dtr */
	mutex_exit(zs->zs_excl_hi);
	mutex_exit(zs->zs_excl);
#ifdef lint
	if (nzs == 0)
		nzs = 2;
#endif lint

	return;
}

/*
 * Open routine.
 */

/*ARGSUSED*/
static int
zsa_open(queue_t *rq, dev_t *dev, int flag, int sflag, cred_t *cr)
{
	register struct zscom *zs;
	register struct asyncline *za;
	register int	speed, unit;
	struct termios *termiosp;
	int len;

	unit = UNIT(*dev);
	if (unit >= nzs)
		return (ENXIO);		/* unit not configured */

	zs = &zscom[unit];
	if (zs == NULL)
		return (ENXIO);		/* device not found by autoconfig */

	mutex_enter(zs->zs_excl);
	if ((zs->zs_ops != &zsops_null) &&
	    (zs->zs_ops != &zsops_async)) {
		mutex_exit(zs->zs_excl);
		return (EBUSY);	 /* another protocol got here first */
	}

	za = &zsaline[unit];
	zs->zs_priv = (caddr_t)za;
	zsopinit(zs, &zsops_async);

	/*
	 * Block waiting for carrier to come up,
	 * unless this is a no-delay open.
	 */
again:
	mutex_enter(zs->zs_excl_hi);
	if (!(za->za_flags & ZAS_ISOPEN)) {
		/*
		 * Get the default termios settings (cflag).
		 * These are stored as a property in the
		 * "options" node.
		 */
		if (ddi_getlongprop(DDI_DEV_T_ANY,
		    ddi_root_node(), 0, "ttymodes",
		    (caddr_t) &termiosp, &len) == DDI_PROP_SUCCESS &&
		    len == sizeof (struct termios)) {

			za->za_ttycommon.t_cflag = termiosp->c_cflag;
			(void) kmem_free((_VOID *) termiosp, len);
		} else {
			/*
			 * Gack!  Whine about it.
			 */
			cmn_err(CE_WARN,
				"zs: Couldn't get ttymodes property!\n");
		}
		if (*dev == rconsdev || *dev == kbddev) {
			speed = zsgetspeed(*dev);
			za->za_ttycommon.t_cflag &= ~(CBAUD);
			za->za_ttycommon.t_cflag |= speed;
		}
		za->za_overrun = 0;
		za->za_ttycommon.t_iflag = 0;
		za->za_ttycommon.t_iocpending = NULL;
		za->za_ttycommon.t_size.ws_row = 0;
		za->za_ttycommon.t_size.ws_col = 0;
		za->za_ttycommon.t_size.ws_xpixel = 0;
		za->za_ttycommon.t_size.ws_ypixel = 0;
		za->za_dev = *dev;
		za->za_wbufcid = 0;
		zsa_program(za);
	} else if ((za->za_ttycommon.t_flags & TS_XCLUDE) && !drv_priv(cr)) {
		mutex_exit(zs->zs_excl_hi);
		mutex_exit(zs->zs_excl);
		return (EBUSY);
	} else if ((*dev & OUTLINE) && !(za->za_flags & ZAS_OUT)) {
		mutex_exit(zs->zs_excl_hi);
		mutex_exit(zs->zs_excl);
		return (EBUSY);
	}

	if (*dev & OUTLINE)
		za->za_flags |= ZAS_OUT;
	(void) zsmctl(zs, ZS_ON, DMSET);

	/*
	 * Check carrier.
	 */
	if ((za->za_ttycommon.t_flags & TS_SOFTCAR) ||
	    (zsmctl(zs, 0, DMGET) & ZSRR0_CD))
		za->za_flags |= ZAS_CARR_ON;
	mutex_exit(zs->zs_excl_hi);

	/*
	 * If FNDELAY and FNONBLOCK are clear, block until carrier up.
	 * Quit on interrupt.
	 */
	if (!(flag & (FNDELAY|FNONBLOCK)) &&
	    !(za->za_ttycommon.t_cflag & CLOCAL)) {
		if (!(za->za_flags & (ZAS_CARR_ON|ZAS_OUT)) ||
		    ((za->za_flags & ZAS_OUT) && !(*dev & OUTLINE))) {
			za->za_flags |= ZAS_WOPEN;
			if (COND_WAIT_SIG(za->za_flags_cv, PRISAME,
			    (lock_t *)zs->zs_excl, ZS_PL) == FALSE) {
				za->za_flags &= ~ZAS_WOPEN;
				mutex_exit(zs->zs_excl);
				return (EINTR);
			}
			za->za_flags &= ~ZAS_WOPEN;
			if ((zs->zs_ops == &zsops_null) ||
				(zs->zs_ops == &zsops_async))
				zsopinit(zs, &zsops_async);
			else {
				mutex_exit(zs->zs_excl);
				return (EBUSY);
			}
			goto again;
		}
	} else if ((za->za_flags & ZAS_OUT) && !(*dev & OUTLINE)) {
			mutex_exit(zs->zs_excl);
			return (EBUSY);
	}

	za->za_ttycommon.t_readq = rq;
	za->za_ttycommon.t_writeq = WR(rq);
	rq->q_ptr = WR(rq)->q_ptr = (caddr_t)za;

	mutex_exit(zs->zs_excl);
	qprocson(rq);
	za->za_flags |= ZAS_ISOPEN;
	return (0);
}

/*
 * Close routine.
 */

/*ARGSUSED*/
static int
zsa_close(queue_t *q, int flag)
{
	register struct asyncline *za;
	register struct zscom *zs;

	if ((za = (struct asyncline *)q->q_ptr) == NULL)
		return (ENODEV);	/* already been closed once */

	zs = za->za_common;
	mutex_enter(zs->zs_excl);

	/*
	 * If we still have carrier, wait here until all the data is gone;
	 * if interrupted in close, ditch the data and continue onward.
	 */
	while ((za->za_flags & ZAS_CARR_ON) && ((za->za_ocnt > 0) ||
		(za->za_flags & (ZAS_BUSY|ZAS_DELAY|ZAS_BREAK))))
		if (COND_WAIT_SIG(lbolt_condp, PRISAME,
		    (lock_t *)zs->zs_excl, ZS_PL) == FALSE)
			break;

	/*
	 * If break is in progress, stop it.
	 */
	mutex_enter(zs->zs_excl_hi);
	if (zs->zs_wreg[5] & ZSWR5_BREAK) {
		SCC_BIC(5, ZSWR5_BREAK);
		za->za_flags &= ~ZAS_BREAK;
	}

	za->za_ocnt = 0;

	/*
	 * If line has HUPCL set or is incompletely opened,
	 * and it is not the console or the keyboard,
	 * fix up the modem lines.
	 */
	if ((za->za_dev != rconsdev) && (za->za_dev != kbddev) &&
	    (((za->za_flags & (ZAS_WOPEN|ZAS_ISOPEN)) != ZAS_ISOPEN) ||
		(za->za_ttycommon.t_cflag & HUPCL))) {
		/*
		 * If DTR is being held high by softcarrier,
		 * set up the ZS_ON set; if not, hang up.
		 */
		if (zsasoftdtr && (za->za_ttycommon.t_flags & TS_SOFTCAR))
			(void) zsmctl(zs, ZS_ON, DMSET);
		else
			(void) zsmctl(zs, ZS_OFF, DMSET);
		mutex_exit(zs->zs_excl_hi);
		/*
		 * Don't let an interrupt in the middle of close
		 * bounce us back to the top; just continue
		 * closing as if nothing had happened.
		 */
		if (COND_WAIT_SIG(lbolt_condp, PRISAME,
		    (lock_t *)zs->zs_excl, ZS_PL) == FALSE)
			goto out;
		mutex_enter(zs->zs_excl_hi);
	}

	/*
	 * If nobody's now using it, turn off receiver interrupts.
	 */
	if ((za->za_flags & (ZAS_ISOPEN|ZAS_WOPEN)) == 0) {
		SCC_BIC(1, ZSWR1_RIE);
	}
	mutex_exit(zs->zs_excl_hi);

out:
	/*
	 * Clear out device state.
	 */
	za->za_flags = 0;
	ttycommon_close(&za->za_ttycommon);
	COND_BROADCAST(za->za_flags_cv, NOPRMT);

	/*
	 * Cancel outstanding "bufcall" request.
	 */
	if (za->za_wbufcid) {
		unbufcall(za->za_wbufcid);
		za->za_wbufcid = 0;
	}

	/*
	 * Cancel outstanding timeout.
	 */
	if (za->za_polltid) {
		untimeout(za->za_polltid);
		za->za_polltid = 0;
	}

	zsopinit(zs, &zsops_null);
	mutex_exit(zs->zs_excl);
	qprocsoff(q);
	q->q_ptr = WR(q)->q_ptr = NULL;
	za->za_ttycommon.t_readq = NULL;
	za->za_ttycommon.t_writeq = NULL;
	return (0);
}

/*
 * Put procedure for write queue.
 * Respond to M_STOP, M_START, M_IOCTL, and M_FLUSH messages here;
 * set the flow control character for M_STOPI and M_STARTI messages;
 * queue up M_BREAK, M_DELAY, and M_DATA messages for processing
 * by the start routine, and then call the start routine; discard
 * everything else.  Note that this driver does not incorporate any
 * mechanism to negotiate to handle the canonicalization process.
 * It expects that these functions are handled in upper module(s),
 * as we do in ldterm.
 */
static int
zsa_wput(queue_t *q, mblk_t *mp)
{
	register struct asyncline	*za;
	register struct zscom		*zs;

	za = (struct asyncline *)q->q_ptr;
	zs = za->za_common;

	switch (mp->b_datap->db_type) {

	case M_STOP:
		/*
		 * Since we don't do real DMA, we can just let the
		 * chip coast to a stop after applying the brakes.
		 */
		mutex_enter(zs->zs_excl);
		za->za_flags |= ZAS_STOPPED;
		mutex_exit(zs->zs_excl);
		freemsg(mp);
		break;

	case M_START:
		mutex_enter(zs->zs_excl);
		if (za->za_flags & ZAS_STOPPED) {
			za->za_flags &= ~ZAS_STOPPED;
			/*
			 * If an output operation is in progress,
			 * resume it.  Otherwise, prod the start
			 * routine.
			 */
			if (za->za_ocnt > 0) {
				mutex_enter(zs->zs_excl_hi);
				zsa_resume(za);
				mutex_exit(zs->zs_excl_hi);
			} else {
				zsa_start(za);
			}
		}
		mutex_exit(zs->zs_excl);
		freemsg(mp);
		break;

	case M_IOCTL:
		switch (((struct iocblk *)mp->b_rptr)->ioc_cmd) {

		case TCSETSW:
		case TCSETSF:
		case TCSETAW:
		case TCSETAF:
		case TCSBRK:
			/*
			 * The changes do not take effect until all
			 * output queued before them is drained.
			 * Put this message on the queue, so that
			 * "zsa_start" will see it when it's done
			 * with the output before it.  Poke the
			 * start routine, just in case.
			 */
			putq(q, mp);
			mutex_enter(zs->zs_excl);
			zsa_start(za);
			mutex_exit(zs->zs_excl);
			break;

		default:
			/*
			 * Do it now.
			 */
			zsa_ioctl(za, q, mp);
			break;
		}
		break;

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW) {
			mutex_enter(zs->zs_excl);

			/*
			 * Abort any output in progress.
			 */
			if (za->za_flags & ZAS_BUSY)
				za->za_ocnt = 0;

			/*
			 * Flush our write queue.
			 */
			flushq(q, FLUSHDATA);	/* XXX doesn't flush M_DELAY */
			mutex_exit(zs->zs_excl);
			*mp->b_rptr &= ~FLUSHW;	/* it has been flushed */
		}
		if (*mp->b_rptr & FLUSHR) {
			flushq(RD(q), FLUSHDATA);
			qreply(q, mp);	/* give the read queues a crack at it */
		} else {
			freemsg(mp);
		}

		/*
		 * We must make sure we process messages that survive the
		 * write-side flush.  Without this call, the close protocol
		 * with ldterm can hang forever.  (ldterm will have sent us a
		 * TCSBRK ioctl that it expects a response to.)
		 */
		mutex_enter(zs->zs_excl);
		zsa_start(za);
		mutex_exit(zs->zs_excl);
		break;

	case M_BREAK:
	case M_DELAY:
	case M_DATA:
		/*
		 * Queue the message up to be transmitted,
		 * and poke the start routine.
		 */
		putq(q, mp);
		mutex_enter(zs->zs_excl);
		zsa_start(za);
		mutex_exit(zs->zs_excl);
		break;

	case M_STOPI:
		mutex_enter(zs->zs_excl);
		za->za_flowc = za->za_ttycommon.t_stopc;
		zsa_start(za);		/* poke the start routine */
		mutex_exit(zs->zs_excl);
		freemsg(mp);
		break;

	case M_STARTI:
		mutex_enter(zs->zs_excl);
		za->za_flowc = za->za_ttycommon.t_startc;
		zsa_start(za);		/* poke the start routine */
		mutex_exit(zs->zs_excl);
		freemsg(mp);
		break;

	case M_CTL:
		/*
		 * These MC_SERVICE type messages are used by upper
		 * modules to tell this driver to send input up
		 * immediately, or that it can wait for normal
		 * processing that may or may not be done.  Sun
		 * requires these for the mouse module.
		 */
		mutex_enter(zs->zs_excl);
		switch (*mp->b_rptr) {

		case MC_SERVICEIMM:
			za->za_flags |= ZAS_SERVICEIMM;
			break;

		case MC_SERVICEDEF:
			za->za_flags &= ~ZAS_SERVICEIMM;
			break;
		}
		mutex_exit(zs->zs_excl);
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
 * Transmitter interrupt service routine.
 * If there's more data to transmit in the current pseudo-DMA block,
 * and the transmitter is ready, send the next character if output
 * is not stopped or draining.
 * Otherwise, queue up a soft interrupt.
 */
static void
zsa_txint(struct zscom *zs)
{
	register struct asyncline *za = (struct asyncline *)zs->zs_priv;

	if (SCC_READ0() & ZSRR0_TX_READY) {
		if (za->za_flowc != '\0') {
			ZSDELAY();
			if (!(za->za_flags & ZAS_DRAINING)) {
				SCC_WRITEDATA(za->za_flowc);
				za->za_flowc = '\0';
			} else {
				SCC_WRITE0(ZSWR0_RESET_TXINT);
			}
			return;
		} else if (za->za_ocnt > 0) {
			ZSDELAY();
			if (!(za->za_flags & (ZAS_STOPPED|ZAS_DRAINING))) {
				SCC_WRITEDATA(*za->za_optr++);
				za->za_ocnt--;
			} else {
				SCC_WRITE0(ZSWR0_RESET_TXINT);
			}
			return;
		}
	}
	ZSDELAY();
	za->za_work++;
	SCC_WRITE0(ZSWR0_RESET_TXINT);
	ZSSETSOFT(zs);
	return;
}

/*
 * External/Status interrupt.
 */
static void
zsa_xsint(struct zscom *zs)
{
	register struct asyncline *za = (struct asyncline *)zs->zs_priv;
	register u_char s0, x0, c;

	s0 = SCC_READ0();
	x0 = s0 ^ za->za_rr0;
	za->za_rr0 = s0;
	SCC_WRITE0(ZSWR0_RESET_STATUS);

	if ((x0 & ZSRR0_BREAK) && (s0 & ZSRR0_BREAK) == 0) {
#ifdef SLAVIO_BUG
		/*
		 * ZSRR0_BREAK turned off.  This means that the break sequence
		 * has completed (i.e., the stop bit finally arrived).
		 */
		if ((s0 & ZSRR0_RX_READY) == 0) {
			/*
			 * SLAVIO will generate a separate STATUS change
			 * interrupt when the break sequence completes.
			 * SCC will combine both, taking the higher priority
			 * one, the receive.  Should still see the ext/stat.
			 * bit in REG3 on SCC.  If no ext/stat, it must be
			 * a SLAVIO.
			 */
			za->za_breakoff = 1;
		} else {
			/*
			 * The NUL character in the receiver is part of the
			 * break sequence; it is discarded.
			 */
			c = SCC_READDATA(); /* swallow null */
		}
#else /* SLAVIO_BUG */
		/*
		 * ZSRR0_BREAK turned off.  This means that the break sequence
		 * has completed (i.e., the stop bit finally arrived).  The NUL
		 * character in the receiver is part of the break sequence;
		 * it is discarded.
		 */
		c = SCC_READDATA(); /* swallow null */
#endif /* SLAVIO_BUG */
		SCC_WRITE0(ZSWR0_RESET_ERRORS);

		/*
		 * Note: this will cause an abort if a break occurs on
		 * the "keyboard device", regardless of whether the
		 * "keyboard device" is a real keyboard or just a
		 * terminal on a serial line.  This permits you to
		 * abort a workstation by unplugging the keyboard,
		 * even if the normal abort key sequence isn't working.
		 */
		if (za->za_dev == kbddev || za->za_dev == rconsdev) {
			debug_enter((char *)NULL);
			/*
			 * We just broke into the monitor or debugger,
			 * ignore the break in this case so whatever
			 * random program that was running doesn't get
			 * a SIGINT.
			 */
			return;
		}
		za->za_break++;
	}
	za->za_work++;
	za->za_ext++;
	ZSSETSOFT(zs);
	return;
}

/*
 * Receiver interrupt.  Try to put the character into the circular buffer
 * for this line; if it overflows, indicate a circular buffer overrun.
 * If this port is always to be serviced immediately, or the character
 * is a STOP character, or more than 15 characters have arrived, queue up
 * a soft interrupt to drain the circular buffer.
 */
static void
zsa_rxint(struct zscom *zs)
{
	register struct asyncline *za = (struct asyncline *)zs->zs_priv;
	register u_char c;

	do {
		c = SCC_READDATA();
#ifdef SLAVIO_BUG
		/*
		 * SLAVIO generates FE for the start of break and
		 * during break when parity is set.  End of break is
		 * detected when the first character is received.
		 * This charater is always garbage and is thrown away.
		 */
		if (za->za_slav_break) {
			za->za_slav_break = 0;
			za->za_rr0 |= ZSRR0_BREAK;
			zsa_xsint(zs);
			return;
		}
#endif /* SLAVIO_BUG */

		if (c == 0 && (za->za_rr0 & ZSRR0_BREAK)) {
			/*
			 * A break sequence was under way, and a NUL character
			 * was received.  Discard the NUL character, as it is
			 * part of the break sequence; if ZSRR0_BREAK turned
			 * off, indicating that the break sequence has com-
			 * pleted, call "zsa_xsint" to properly handle the
			 * error.  It would appear that External/Status
			 * interrupts get lost occasionally, so this ensures
			 * that one is delivered.
			 */
			SCC_READ(1, c);
			if (!(c & ZSRR0_BREAK)) {
				zsa_xsint(zs);
			}
			return;
		}

#ifdef SLAVIO_BUG
		if (c == 0 && za->za_breakoff) {
			/*
			 * A break sequence completed, but SLAVIO generates
			 * the NULL character interrupt late, so we throw the
			 * NULL away now.
			 */
			return;
		}
		/*
		 * make sure it gets cleared.
		 */
		za->za_breakoff = 0;
#endif /* SLAVIO_BUG */

		/*
		 * Handle framing errors.  How do you tell them from BREAKs?
		 */
		if ((za->za_ttycommon.t_iflag & PARMRK) &&
		    !(za->za_ttycommon.t_iflag & (IGNPAR|ISTRIP)) &&
		    c == 0377) {
			if (RING_POK(za, 2)) {
				RING_PUT(za, 0377);
				RING_PUT(za, c);
			} else {
				za->za_sw_overrun = 1;
			}
		} else {
			if (RING_POK(za, 1)) {
				RING_PUT(za, c);
			} else {
				za->za_sw_overrun = 1;
			}
		}
		za->za_work++;
		if ((za->za_flags & ZAS_SERVICEIMM) ||
		    ((za->za_ttycommon.t_iflag & IXON) &&
		    ((c & 0177) == za->za_ttycommon.t_stopc)) ||
		    (za->za_polltid == 0) || (RING_FRAC(za))) {
			ZSSETSOFT(zs);
		}
	} while (SCC_READ0() & ZSRR0_RX_READY);
	return;
}

/*
 * Special receive condition interrupt handler.
 */
static void
zsa_srint(struct zscom *zs)
{
	register struct asyncline *za = (struct asyncline *)zs->zs_priv;
	register short s1;
	register u_char c;

	SCC_READ(1, s1);
	c = SCC_READDATA();	/* swallow bad character */
#ifdef SLAVIO_BUG
	/*
	 * SLAVIO does not handle breaks properly when parity is enabled.
	 *
	 * In general, if a null character is received when a framing
	 * error occurs then it is a break condition and not a real
	 * framing error. The null character must be limited to the
	 * number of bits including the parity bit. For example, a 6
	 * bit character with parity would be null if the lower 7 bits
	 * read from the receive fifo were 0. (The higher order bits are
	 * padded with 1 and/or the stop bits.) The only exception to this
	 * general rule would be an 8 bit null character with parity being
	 * a 1 in the parity bit and a framing error. This exception
	 * can be determined by examining the parity error bit in RREG 1.
	 *
	 * A null character, even parity, 8 bits, no parity error,
	 * (0 0000 0000) with framing error is a break condition.
	 *
	 * A null character, even parity, 8 bits, parity error,
	 * (1 0000 0000) with framing error is a framing error.
	 *
	 * A null character, odd parity, 8 bits, parity error
	 * (0 0000 0000) with framing error is a break condition.
	 *
	 * A null character, odd parity, 8 bits, no parity error,
	 * (1 0000 0000) with framing error is a framing error.
	 */
	if (za->za_ttycommon.t_cflag & PARENB) {
		register u_char c1;
		switch (za->za_ttycommon.t_cflag & CSIZE) {

		case CS5:
			c1 = c & 0x3f;
			break;

		case CS6:
			c1 = c & 0x7f;
			break;

		case CS7:
			c1 = c & 0xff;
			break;

		case CS8:
			if ((za->za_ttycommon.t_cflag & PARODD) &&
			    !(s1 & ZSRR1_PE))
				c1 = 0xff;
			else if (!(za->za_ttycommon.t_cflag & PARODD) &&
			    (s1 & ZSRR1_PE))
				c1 = 0xff;
			else
				c1 = c;
			break;
		}

		/* We fake start of break condition. */
		if ((s1 & ZSRR1_FE) && c1 == 0) {
			za->za_slav_break = 1;
			return;
		}
	}
#endif /* SLAVIO_BUG */
	if (s1 & ZSRR1_PE) {
		/*
		 * Mark the parity error so zsa_process will
		 * notice it and send it up in an M_BREAK
		 * message;  ldterm will do the actual parity error
		 * processing
		 */
		if (RING_POK(za, 1)) {
			RING_MARK(za, c, S_PARERR);
		} else {
			za->za_sw_overrun = 1;
		}
		za->za_work++;
		ZSSETSOFT(zs);
	}
	SCC_WRITE0(ZSWR0_RESET_ERRORS);
	if (s1 & ZSRR1_DO) {
		za->za_hw_overrun = 1;
		za->za_work++;
		ZSSETSOFT(zs);
	}
	return;
}

/*
 * Handle a software interrupt.
 */
static int
zsa_softint(struct zscom *zs)
{
	register struct asyncline *za = (struct asyncline *)zs->zs_priv;

	if (zsa_process(za))	/* true if too much work at once */
		(void) zsa_poll(1);
	return (0);
}

/*
 * Poll for the need to do deferred processing of hardware events.
 */
static int
zsa_poll(int repeats)
{
	register struct asyncline *za;
	register short	more;
	static int 	repcount = 0;

	if (repcount == 0)
		repcount = repeats;	/* initialize */
	do {
		more = 0;
		for (za = &zsaline[0]; za < &zsaline[nzs]; za++) {
			if (za->za_common == NULL)
				continue;
			if (za->za_work) {
				za->za_work = 0;
				if (zsa_process(za)) {
					za->za_work = 1;
					more = 1;
				}
			}
		}
	} while (more);
	if (repcount-- > 0)
		za->za_polltid = timeout((void (*)())zsa_poll,
			(caddr_t)&repcount, zsticks);
	return (0);
}

/*
 * Process software interrupts (or poll)
 * Crucial points:
 * 1.	Check whether any output has been done immediately after handing
 *	input upstream, so that if IXOFF mode is set and this message
 *	pushed the queue above the high-water mark, the stop character has
 *	a chance of being sent before enough input arrives to exceed TTYHOG.
 *	This has happened in very busy systems.
 * 2.	At most 16 characters are passed upstream before the next line
 *	is serviced -- this "schedules" more fairly among lines.  (16
 *	characters fit into one 16-byte stream buffer.)
 * 3.	BUG - breaks are handled "out-of-band" - their relative position
 *	among input events is lost, as well as multiple breaks together.
 *	This is probably not a problem in practice.
 */
static int
zsa_process(struct asyncline *za)
{
	register struct zscom	*zs = za->za_common;
	register short		cc;
	register mblk_t		*bp;
	register queue_t	*q;
	register u_char		r0;
	register int		rv;

	if (zs->zs_flags & ZS_DOINGSOFT) {
		return (0);
	}
	mutex_enter(zs->zs_excl);
	q = za->za_ttycommon.t_readq;
	if (za->za_flags & ZAS_ISOPEN) {
		enterq(q);
	}
	mutex_enter(zs->zs_excl_hi);
	zs->zs_flags |= ZS_DOINGSOFT;
	r0 = SCC_READ0();
	if (za->za_ext) {
		za->za_ext = 0;
		/* carrier up? */
		if ((r0 & ZSRR0_CD) ||
		    (za->za_ttycommon.t_flags & TS_SOFTCAR)) {
			/* carrier present */
			if ((za->za_flags & ZAS_CARR_ON) == 0) {
				za->za_flags |= ZAS_CARR_ON;
				if (za->za_flags & ZAS_ISOPEN) {
					mutex_exit(zs->zs_excl_hi);
					mutex_exit(zs->zs_excl);
					(void) putnextctl(q, M_UNHANGUP);
					mutex_enter(zs->zs_excl);
					mutex_enter(zs->zs_excl_hi);
				}
				COND_BROADCAST(za->za_flags_cv, NOPRMT);
				za->za_flags |= ZAS_CARR_ON;
				if (za->za_flags & ZAS_ISOPEN) {
					mutex_exit(zs->zs_excl_hi);
					mutex_exit(zs->zs_excl);
					(void) putnextctl(q, M_UNHANGUP);
					mutex_enter(zs->zs_excl);
					mutex_enter(zs->zs_excl_hi);
				}
			}
		} else {
			if ((za->za_flags & ZAS_CARR_ON) &&
			    !(za->za_ttycommon.t_cflag & CLOCAL)) {
				/*
				 * Carrier went away.
				 * Drop DTR, abort any output in progress,
				 * indicate that output is not stopped, and
				 * send a hangup notification upstream.
				 */
				(void) zsmctl(zs, ZSWR5_DTR, DMBIC);
				if (za->za_flags & ZAS_BUSY)
					za->za_ocnt = 0;
				za->za_flags &= ~ZAS_STOPPED;
				if (za->za_flags & ZAS_ISOPEN) {
					mutex_exit(zs->zs_excl_hi);
					mutex_exit(zs->zs_excl);
					(void) putnextctl(q, M_HANGUP);
					mutex_enter(zs->zs_excl);
					mutex_enter(zs->zs_excl_hi);
				}
			}
			za->za_flags &= ~ZAS_CARR_ON;
		}
	}
	mutex_exit(zs->zs_excl_hi);
	if ((za->za_break != 0) && ((r0 & ZSRR0_BREAK) == 0)) {
		za->za_break = 0;
		if (za->za_flags & ZAS_ISOPEN) {
			mutex_exit(zs->zs_excl);
			(void) putnextctl(q, M_BREAK);
			mutex_enter(zs->zs_excl);
		}
	}
	/*
	 * If data has been added to the circular buffer, remove
	 * it from the buffer, and send it up the stream if there's
	 * somebody listening. Try to do it 16 bytes at a time. If we
	 * have more than 16 bytes to move, move 16 byte chunks and
	 * leave the runt for next time around (maybe it will grow).
	 */
	mutex_enter(zs->zs_excl_hi);
	if (za->za_flags & ZAS_ISOPEN) {
		if ((cc = RING_CNT(za)) > 0) {
			mutex_exit(zs->zs_excl_hi);
			if (cc > 16)
				cc = 16;
			if (bp = allocb(cc, BPRI_MED)) {
				u_char c;

				if (canput(q->q_next)) {
					mutex_enter(zs->zs_excl_hi);
					do {
						if (RING_ERR(za, S_PARERR)) {
							RING_UNMARK(za);
							c = RING_GET(za);
							break;
						} else
							*bp->b_wptr++ =
								RING_GET(za);
					} while (--cc);
					mutex_exit(zs->zs_excl_hi);
					mutex_exit(zs->zs_excl);
					if (bp->b_wptr > bp->b_rptr)
						putnext(q, bp);
					else
						freemsg(bp);
					/*
					 * If we have a parity error, send up
					 * an M_BREAK with the "bad" character
					 * as an argument.  Let ldterm figure
					 * out what to do with the error.
					 */
					if (cc)
					    (void) putnextctl1(q, M_BREAK, c);
					mutex_enter(zs->zs_excl);
					mutex_enter(zs->zs_excl_hi);
				} else {
					ttycommon_qfull(&za->za_ttycommon, q);
					freemsg(bp);
					mutex_enter(zs->zs_excl_hi);
					RING_EAT(za, cc);
				}
			} else {
				mutex_enter(zs->zs_excl_hi);
				RING_EAT(za, cc);
			}
		}
	} else {
		RING_INIT(za);
	}

	/*
	 * If a transmission has finished, indicate that it's
	 * finished, and start that line up again.
	 */
	if (za->za_ocnt <= 0 && (za->za_flags & ZAS_BUSY)) {
		za->za_flags &= ~ZAS_BUSY;
		mutex_exit(zs->zs_excl_hi);
		freeb(za->za_xmitblk);
#ifndef LOCKNEST	/* lostmess thinks this is a recursive call */
		if (za->za_flags & ZAS_ISOPEN) {
			enterq(za->za_ttycommon.t_writeq);
		}
#endif /* LOCKNEST */
		zsa_start(za);
#ifndef LOCKNEST	/* lostmess thinks this is a recursive call */
		if (za->za_flags & ZAS_ISOPEN) {
			leaveq(za->za_ttycommon.t_writeq);
		}
#endif /* LOCKNEST */
		mutex_enter(zs->zs_excl_hi);
	}

	/*
	 * A note about these overrun bits: all they do is *tell* someone
	 * about an error- They do not track multiple errors. In fact,
	 * you could consider them latched register bits if you like.
	 * We are only interested in printing the error message once for
	 * any cluster of overrun errrors.
	 */
	if (za->za_hw_overrun) {
		if (za->za_flags & ZAS_ISOPEN) {
			mutex_exit(zs->zs_excl_hi);
			mutex_exit(zs->zs_excl);
			cmn_err(CE_NOTE, "zs%d: silo overflow\n",
				UNIT(za->za_dev));
			mutex_enter(zs->zs_excl);
			mutex_enter(zs->zs_excl_hi);
		}
		za->za_hw_overrun = 0;
	}
	if (za->za_sw_overrun) {
		if (za->za_flags & ZAS_ISOPEN) {
			mutex_exit(zs->zs_excl_hi);
			mutex_exit(zs->zs_excl);
			cmn_err(CE_NOTE, "zs%d: ring buffer overflow\n",
				UNIT(za->za_dev));
			mutex_enter(zs->zs_excl);
			mutex_enter(zs->zs_excl_hi);
		}
		za->za_sw_overrun = 0;
	}
	rv = RING_CNT(za);		/* more work if ring buffer non-empty */
	zs->zs_flags &= ~ZS_DOINGSOFT;
	mutex_exit(zs->zs_excl_hi);
	if (za->za_flags & ZAS_ISOPEN) {
		leaveq(q);
	}
	mutex_exit(zs->zs_excl);
	return (rv);
}

/*
 * Retry an "ioctl", now that "bufcall" claims we may be able to allocate
 * the buffer we need.
 */
static void
zsa_reioctl(long unit)
{
	register struct asyncline *za = &zsaline[unit];
	register struct zscom *zs = za->za_common;
	register queue_t	*q;
	register mblk_t		*mp;

	/*
	 * The bufcall is no longer pending.
	 */
	mutex_enter(zs->zs_excl);
	za->za_wbufcid = 0;
	if ((q = za->za_ttycommon.t_writeq) == NULL) {
		mutex_exit(zs->zs_excl);
		return;
	}
	if ((mp = za->za_ttycommon.t_iocpending) != NULL) {
		/* not pending any more */
		za->za_ttycommon.t_iocpending = NULL;
		mutex_exit(zs->zs_excl);
		zsa_ioctl(za, q, mp);
	} else {
		mutex_exit(zs->zs_excl);
	}
	return;
}

/*
 * Process an "ioctl" message sent down to us.
 * Note that we don't need to get any locks until we are ready to access
 * the hardware.  Nothing we access until then is going to be altered
 * outside of the STREAMS framework, so we should be safe.
 */
static void
zsa_ioctl(struct asyncline *za, queue_t *wq, mblk_t *mp)
{
	register struct zscom *zs = za->za_common;
	register struct iocblk *iocp;
	register unsigned datasize;
	int error;

	if (za->za_ttycommon.t_iocpending != NULL) {
		/*
		 * We were holding an "ioctl" response pending the
		 * availability of an "mblk" to hold data to be passed up;
		 * another "ioctl" came through, which means that "ioctl"
		 * must have timed out or been aborted.
		 */
		freemsg(za->za_ttycommon.t_iocpending);
		za->za_ttycommon.t_iocpending = NULL;
	}

	iocp = (struct iocblk *)mp->b_rptr;

	/*
	 * The only way in which "ttycommon_ioctl" can fail is if the "ioctl"
	 * requires a response containing data to be returned to the user,
	 * and no mblk could be allocated for the data.
	 * No such "ioctl" alters our state.  Thus, we always go ahead and
	 * do any state-changes the "ioctl" calls for.  If we couldn't allocate
	 * the data, "ttycommon_ioctl" has stashed the "ioctl" away safely, so
	 * we just call "bufcall" to request that we be called back when we
	 * stand a better chance of allocating the data.
	 */
	datasize = ttycommon_ioctl(&za->za_ttycommon, wq, mp, &error);
	if (datasize != 0) {
		if (za->za_wbufcid)
			unbufcall(za->za_wbufcid);
		za->za_wbufcid = bufcall(datasize, BPRI_HI, zsa_reioctl,
		    (long)za->za_common->zs_unit);
		return;
	}

	mutex_enter(zs->zs_excl);

	if (error == 0) {
		/*
		 * "ttycommon_ioctl" did most of the work; we just use the
		 * data it set up.
		 */
		switch (iocp->ioc_cmd) {

		case TCSETS:
		case TCSETSW:
		case TCSETSF:
		case TCSETA:
		case TCSETAW:
		case TCSETAF:
			mutex_enter(zs->zs_excl_hi);
			zsa_program(za);
			mutex_exit(zs->zs_excl_hi);
			break;
		}
	} else if (error < 0) {
		/*
		 * "ttycommon_ioctl" didn't do anything; we process it here.
		 */
		error = 0;
		mutex_enter(zs->zs_excl_hi);
		switch (iocp->ioc_cmd) {

		case TIOCCONS:
			/*
			 * This ioctl is still accepted for the sake of
			 * compatibility with old releases, but it no longer
			 * does anything.
			 */
			break;

		case TCSBRK:
			if (*(int *)mp->b_cont->b_rptr == 0) {
				/*
				 * Set the break bit, and arrange for
				 * "zsa_restart" to be called in 1/4 second;
				 * it will turn the break bit off, and call
				 * "zsa_start" to grab the next message.
				 */
				SCC_BIS(5, ZSWR5_BREAK);
				(void) timeout((void (*)())zsa_restart,
					(caddr_t)za, hz/4);
				za->za_flags |= ZAS_BREAK;
			}
			break;

		case TIOCSBRK:
			SCC_BIS(5, ZSWR5_BREAK);
			break;

		case TIOCCBRK:
			SCC_BIC(5, ZSWR5_BREAK);
			break;

		case TIOCMSET:
			(void) zsmctl(zs, dmtozs(*(int *)mp->b_cont->b_rptr),
			    DMSET);
			break;

		case TIOCMBIS:
			(void) zsmctl(zs, dmtozs(*(int *)mp->b_cont->b_rptr),
			    DMBIS);
			break;

		case TIOCMBIC:
			(void) zsmctl(zs, dmtozs(*(int *)mp->b_cont->b_rptr),
			    DMBIC);
			break;

		case TIOCMGET:
			*(int *)mp->b_cont->b_rptr =
			    zstodm(zsmctl(zs, 0, DMGET));
			break;

		default:
			/*
			 * If we don't understand it, it's an error.  NAK it.
			 */
			error = EINVAL;
			break;
		}
		mutex_exit(zs->zs_excl_hi);
	}
	if (error != 0) {
		iocp->ioc_error = error;
		mp->b_datap->db_type = M_IOCNAK;
	}
	qreply(wq, mp);
	mutex_exit(zs->zs_excl);

	return;
}

static int
dmtozs(int bits)
{
	register int b = 0;

	if (bits & TIOCM_CAR)
		b |= ZSRR0_CD;
	if (bits & TIOCM_CTS)
		b |= ZSRR0_CTS;
	if (bits & TIOCM_RTS)
		b |= ZSWR5_RTS;
	if (bits & TIOCM_DTR)
		b |= ZSWR5_DTR;
	return (b);
}

static int
zstodm(int bits)
{
	register int b;

	b = 0;
	if (bits & ZSRR0_CD)
		b |= TIOCM_CAR;
	if (bits & ZSRR0_CTS)
		b |= TIOCM_CTS;
	if (bits & ZSWR5_RTS)
		b |= TIOCM_RTS;
	if (bits & ZSWR5_DTR)
		b |= TIOCM_DTR;
	return (b);
}

/*
 * Assemble registers and flags necessary to program the port to our liking.
 * For async operation, most of this is based on the values of
 * the "c_iflag" and "c_cflag" fields supplied to us.
 */
int zs_cd_dtr = ZSR15_CTS | ZSR15_CD;

static void
zsa_program(struct asyncline *za)
{
	register struct zscom *zs = za->za_common;
	register struct zs_prog *zspp;
	register int wr3, wr4, wr5, speed, baudrate, flags = 0;

	ASSERT(mutex_owned(zs->zs_excl));
	ASSERT(mutex_owned(zs->zs_excl_hi));

	if ((baudrate = za->za_ttycommon.t_cflag & CBAUD) == 0) {
		/* Hang up line. */
		(void) zsmctl(zs, ZS_OFF, DMSET);
		return;
	}

	/*
	 * Do not allow the console/keyboard device to have its receiver
	 * disabled; doing that would mean you couldn't type an abort
	 * sequence.
	 */
	if (za->za_dev == rconsdev || za->za_dev == kbddev ||
	    za->za_ttycommon.t_cflag & CREAD)
		wr3 = ZSWR3_RX_ENABLE;
	else
		wr3 = 0;
	wr4 = ZSWR4_X16_CLK;
	wr5 = (zs->zs_wreg[5] & (ZSWR5_RTS|ZSWR5_DTR)) | ZSWR5_TX_ENABLE;

	if (zsb134_weird && baudrate == B134) {	/* what a joke! */
		/*
		 * XXX - should B134 set all this crap in the compatibility
		 * module, leaving this stuff fairly clean?
		 */
		flags |= ZSP_PARITY_SPECIAL;
		wr3 |= ZSWR3_RX_6;
		wr4 |= ZSWR4_PARITY_ENABLE | ZSWR4_PARITY_EVEN;
		wr4 |= ZSWR4_1_5_STOP;
		wr5 |= ZSWR5_TX_6;
	} else {
		switch (za->za_ttycommon.t_cflag & CSIZE) {

		case CS5:
			wr3 |= ZSWR3_RX_5;
			wr5 |= ZSWR5_TX_5;
			break;

		case CS6:
			wr3 |= ZSWR3_RX_6;
			wr5 |= ZSWR5_TX_6;
			break;

		case CS7:
			wr3 |= ZSWR3_RX_7;
			wr5 |= ZSWR5_TX_7;
			break;

		case CS8:
			wr3 |= ZSWR3_RX_8;
			wr5 |= ZSWR5_TX_8;
			break;
		}

		if (za->za_ttycommon.t_cflag & PARENB) {
			/*
			 * The PARITY_SPECIAL bit causes a special rx
			 * interrupt on parity errors.  Turn it on if
			 * we're checking the parity of characters.
			 */
			if (za->za_ttycommon.t_iflag & INPCK)
				flags |= ZSP_PARITY_SPECIAL;
			wr4 |= ZSWR4_PARITY_ENABLE;
			if (!(za->za_ttycommon.t_cflag & PARODD))
				wr4 |= ZSWR4_PARITY_EVEN;
		}
		wr4 |= (za->za_ttycommon.t_cflag & CSTOPB) ?
				ZSWR4_2_STOP : ZSWR4_1_STOP;
	}

	/*
	 * The AUTO_CD_CTS flag enables the hardware flow control feature of
	 * the 8530, which allows the state of CTS and DCD to control the
	 * enabling of the transmitter and receiver, respectively.  The
	 * receiver and transmitter still must have their enable bits set in
	 * WR3 and WR5, respectively, for CTS and DCD to be monitored this way.
	 * Hardware flow control can thus be implemented with no help from
	 * software.
	 */
	if (za->za_ttycommon.t_cflag & CRTSCTS)
		wr3 |= ZSWR3_AUTO_CD_CTS;

	speed = zs->zs_wreg[12] + (zs->zs_wreg[13] << 8);

	if (((zs->zs_wreg[1] & ZSWR1_PARITY_SPECIAL) &&
		!(flags & ZSP_PARITY_SPECIAL)) ||
	    (!(zs->zs_wreg[1] & ZSWR1_PARITY_SPECIAL) &&
		(flags & ZSP_PARITY_SPECIAL)) ||
	    wr3 != zs->zs_wreg[3] || wr4 != zs->zs_wreg[4] ||
	    wr5 != zs->zs_wreg[5] || speed != zs_speeds[baudrate]) {

		za->za_flags |= ZAS_DRAINING;
		while ((zspp = (struct zs_prog *)
		    kmem_zalloc(sizeof (struct zs_prog), KM_SLEEP)) == NULL)
			;

		zspp->zs = zs;
		zspp->flags = (u_char)flags;
		zspp->wr4 = (u_char)wr4;
		zspp->wr11 = (u_char)(ZSWR11_TXCLK_BAUD | ZSWR11_RXCLK_BAUD);

		speed = zs_speeds[baudrate];
		zspp->wr12 = (u_char)(speed & 0xff);
		zspp->wr13 = (u_char)((speed >> 8) & 0xff);
		zspp->wr3 = (u_char)wr3;
		zspp->wr5 = (u_char)wr5;
		zspp->wr15 = (u_char)(ZSR15_BREAK | ZSR15_TX_UNDER | zs_cd_dtr);

		zs_program(zspp);
		za->za_flags &= ~ZAS_DRAINING;
		if (za->za_ocnt > 0)
			zsa_resume(za);
	}
	return;
}

/*
 * Restart output on a line after a delay or break timer expired.
 */
static int
zsa_restart(struct asyncline *za)
{
	register struct zscom *zs = za->za_common;
	queue_t *q;

	/*
	 * If break timer expired, turn off the break bit.
	 */
	mutex_enter(zs->zs_excl);
	if (za->za_flags & ZAS_BREAK) {
		mutex_enter(zs->zs_excl_hi);
		SCC_BIC(5, ZSWR5_BREAK);
		mutex_exit(zs->zs_excl_hi);
	}
	za->za_flags &= ~(ZAS_DELAY|ZAS_BREAK);
	if ((q = za->za_ttycommon.t_writeq) != NULL) {
		enterq(q);
	}
	zsa_start(za);
	if (q != NULL) {
		leaveq(q);
	}

	mutex_exit(zs->zs_excl);

	return (0);
}

/*
 * Start output on a line, unless it's busy, frozen, or otherwise.
 */
static void
zsa_start(struct asyncline *za)
{
	register struct zscom *zs = za->za_common;
	register int cc;
	register queue_t *q;
	register mblk_t *bp;
	u_char *xmit_addr;

	ASSERT(mutex_owned(zs->zs_excl));

	/*
	 * If the chip is busy (i.e., we're waiting for a break timeout
	 * to expire, or for the current transmission to finish, or for
	 * output to finish draining from chip), don't grab anything new.
	 */
	if (za->za_flags & (ZAS_BREAK|ZAS_BUSY|ZAS_DRAINING))
		return;

	/*
	 * If we have a flow-control character to transmit, do it now.
	 */
	if (za->za_flowc != '\0') {
		mutex_enter(zs->zs_excl_hi);
		if (SCC_READ0() & ZSRR0_TX_READY) {
			ZSDELAY();
			SCC_WRITEDATA(za->za_flowc);
			za->za_flowc = '\0';
		}
		mutex_exit(zs->zs_excl_hi);
		return;
	}

	/*
	 * If we're waiting for a delay timeout to expire, don't grab
	 * anything new.
	 */
	if (za->za_flags & ZAS_DELAY)
		return;

	if ((q = za->za_ttycommon.t_writeq) == NULL)
		return;	/* not attached to a stream */

	for (;;) {
		if ((bp = getq(q)) == NULL)
			return;	/* no data to transmit */

		/*
		 * We have a message block to work on.
		 * Check whether it's a break, a delay, or an ioctl (the latter
		 * occurs if the ioctl in question was waiting for the output
		 * to drain).  If it's one of those, process it immediately.
		 */
		switch (bp->b_datap->db_type) {

		case M_BREAK:
			/*
			 * Set the break bit, and arrange for "zsa_restart"
			 * to be called in 1/4 second; it will turn the
			 * break bit off, and call "zsa_start" to grab
			 * the next message.
			 */
			mutex_enter(zs->zs_excl_hi);
			SCC_BIS(5, ZSWR5_BREAK);
			mutex_exit(zs->zs_excl_hi);
			(void) timeout((void (*)())zsa_restart,
				(caddr_t)za, hz/4);
			za->za_flags |= ZAS_BREAK;
			freemsg(bp);
			return;	/* wait for this to finish */

		case M_DELAY:
			/*
			 * Arrange for "zsa_restart" to be called when the
			 * delay expires; it will turn MTS_DELAY off,
			 * and call "zsa_start" to grab the next message.
			 */
			(void) timeout((void (*)())zsa_restart, (caddr_t)za,
			    (int)(*(unsigned char *)bp->b_rptr + 6));
			za->za_flags |= ZAS_DELAY;
			freemsg(bp);
			return;	/* wait for this to finish */

		case M_IOCTL:
			/*
			 * This ioctl was waiting for the output ahead of
			 * it to drain; obviously, it has.  Do it, and
			 * then grab the next message after it.
			 */
			mutex_exit(zs->zs_excl);
			zsa_ioctl(za, q, bp);
			mutex_enter(zs->zs_excl);
			continue;
		}

		if ((cc = bp->b_wptr - bp->b_rptr) > 0)
			break;

		freemsg(bp);
	}

	/*
	 * We have data to transmit.  If output is stopped, put
	 * it back and try again later.
	 */
	if (za->za_flags & ZAS_STOPPED) {
		putbq(q, bp);
		return;
	}

	za->za_xmitblk = bp;
	xmit_addr = bp->b_rptr;
	bp = bp->b_cont;
	if (bp != NULL)
		putbq(q, bp);	/* not done with this message yet */

	/*
	 * In 5-bit mode, the high order bits are used
	 * to indicate character sizes less than five,
	 * so we need to explicitly mask before transmitting
	 */
	if ((za->za_ttycommon.t_cflag & CSIZE) == CS5) {
		register unsigned char *p = xmit_addr;
		register int cnt = cc;

		while (cnt--)
			*p++ &= (unsigned char) 0x1f;
	}

	/*
	 * Set up this block for pseudo-DMA.
	 */
	mutex_enter(zs->zs_excl_hi);
	za->za_optr = xmit_addr;
	za->za_ocnt = (short)cc;
	/*
	 * If the transmitter is ready, shove the first
	 * character out.
	 */
	if (SCC_READ0() & ZSRR0_TX_READY) {
		ZSDELAY();
		SCC_WRITEDATA(*za->za_optr++);
		za->za_ocnt--;
	}
	za->za_flags |= ZAS_BUSY;
	mutex_exit(zs->zs_excl_hi);
	return;
}

/*
 * Resume output by poking the transmitter.
 */
static void
zsa_resume(struct asyncline *za)
{
	register struct zscom *zs = za->za_common;

	ASSERT(mutex_owned(zs->zs_excl_hi));

	if (SCC_READ0() & ZSRR0_TX_READY) {
		ZSDELAY();
		if (za->za_flowc != '\0') {
			SCC_WRITEDATA(za->za_flowc);
			za->za_flowc = '\0';
		} else if (za->za_ocnt > 0) {
			SCC_WRITEDATA(*za->za_optr++);
			za->za_ocnt--;
		}
	}
	return;
}

/*
 * Get the current speed of the console and turn it into something
 * UNIX knows about - used to preserve console speed when UNIX comes up.
 */
int
zsgetspeed(dev_t dev)
{
	register struct asyncline *za;
	register struct zscom *zs;
	register int uspeed, zspeed;
	register u_char rr;

	za = &zsaline[UNIT(dev)];
	if (za->za_common == 0)
		return (ENXIO);
	zs = za->za_common;
	SCC_READ(12, zspeed);
	SCC_READ(13, rr);
	zspeed |= rr << 8;
	for (uspeed = 0; uspeed < NSPEED; uspeed++)
		if (zs_speeds[uspeed] == zspeed)
			return (uspeed);
	/* 9600 baud if we can't figure it out */
	return (ISPEED);
}
