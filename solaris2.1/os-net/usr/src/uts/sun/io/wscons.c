/*
 * Copyright (c) 1987-1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)wscons.c	1.46	92/09/22 SMI"

/*
 * "Workstation console" multiplexor driver for Sun.
 *
 * Sends output to the primary frame buffer using the PROM monitor;
 * gets input from a stream linked below us that is the "keyboard
 * driver", below which is linked the primary keyboard.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/vnode.h>
#include <sys/termios.h>
#include <sys/termio.h>
#include <sys/ttold.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/tty.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/vmmac.h>
#include <sys/uio.h>
#include <sys/proc.h>
#include <sys/stat.h>

#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/promif.h>

#include <sys/kbio.h>

#include <sys/strredir.h>

#include <sys/fs/snode.h>
#include <sys/consdev.h>

#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>

#define	MINLINES	10
#define	MAXLINES	48
#define	LOSCREENLINES	34
#define	HISCREENLINES	48

#define	MINCOLS		10
#define	MAXCOLS		120
#define	LOSCREENCOLS	80
#define	HISCREENCOLS	120

#define	IFLAGS	(CS7|CREAD|PARENB)

extern vnode_t *rconsvp;
extern vnode_t *rwsconsvp;

static struct {
	int	wc_flags;		/* random flags (protected by */
					/* write-side exclusion lock  */
	dev_t	wc_dev;			/* major/minor for this device */
	tty_common_t wc_ttycommon;	/* data common to all tty drivers */
	int	wc_pendc;		/* pending output character */
	queue_t	*wc_kbdqueue;		/* "console keyboard" device queue below us */
	kmutex_t wc_global;		/* protects output buffer, etc. */

} wscons;

#define	WCS_ISOPEN	0x00000001	/* open is complete */
#define	WCS_STOPPED	0x00000002	/* output is stopped */
#define	WCS_DELAY	0x00000004	/* waiting for delay to finish */
#define	WCS_BUSY	0x00000008	/* waiting for transmission to finish */

static int	wcopen();
static int	wcclose();
static int	wcuwput();
static int	wclrput();

static struct module_info wcm_info = {
	0,
	"wc",
	0,
	INFPSZ,
	2048,
	128
};

static struct qinit wcurinit = {
	putq,
	NULL,
	wcopen,
	wcclose,
	NULL,
	&wcm_info,
	NULL
};

static struct qinit wcuwinit = {
	wcuwput,
	NULL,
	wcopen,
	wcclose,
	NULL,
	&wcm_info,
	NULL
};

static struct qinit wclrinit = {
	wclrput,
	NULL,
	NULL,
	NULL,
	NULL,
	&wcm_info,
	NULL
};

static struct qinit wclwinit = {
	putq,
	NULL,
	NULL,
	NULL,
	NULL,
	&wcm_info,
	NULL
};

struct streamtab wcinfo = {
	&wcurinit,
	&wcuwinit,
	&wclrinit,
	&wclwinit,
};

static int wc_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int wc_identify(dev_info_t *devi);
static int wc_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);
static dev_info_t *wc_dip;

#define	WC_CONF_FLAG	(D_NEW|D_MTPERQ)
	DDI_DEFINE_STREAM_OPS(wc_ops, wc_identify, nulldev,	\
		wc_attach, nodev, nodev,			\
		wc_info, WC_CONF_FLAG, &wcinfo);

static void	wcreioctl(/*long unit*/);
static void 	wcioctl(/*queue_t *q, mblk_t *mp*/);
static int	wcopoll(/*void*/);
static int	wcrstrt(/*void*/);
static void	wcstart(/*void*/);
static int	wconsout(/*void*/);

#ifndef BUILD_STATIC    

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/modctl.h>


extern nodev(), nulldev();
extern dseekneg_flag;
extern struct mod_ops mod_driverops;
extern struct dev_ops wc_ops;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"Workstation multiplexer Driver 'wc'",
	&wc_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv, 
	NULL
};

_init()
{     
	return (mod_install(&modlinkage));
} 
 

static int
_fini()
{
	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC

static int
wc_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "wc") == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}

/*ARGSUSED*/
static int
wc_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	if (ddi_create_minor_node(devi, "wscons", S_IFCHR,
	    0, NULL, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (-1);
	}
	wc_dip = devi;
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
wc_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (wc_dip == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) wc_dip;
			error = DDI_SUCCESS;
		}
		break;
	case DDI_INFO_DEVT2INSTANCE:
		*result = (void *)0;
		error = DDI_SUCCESS;
		break;
	default:
		error = DDI_FAILURE;
	}
	return (error);
}

/*ARGSUSED*/
static int
wcopen(q, devp, flag, sflag, crp)
	register queue_t *q;
	dev_t		 *devp;
	int		 flag, sflag;
	cred_t		 *crp;
{
	struct termios *termiosp;
	int len;

	if (getminor(*devp) != 0)
		return (ENXIO);		/* sorry, only one per customer */

	if (!(wscons.wc_flags & WCS_ISOPEN)) {
		mutex_init(&wscons.wc_ttycommon.t_excl,
			"wscons ttycommon", MUTEX_DEFAULT,
			DEFAULT_WT);
		mutex_init(&wscons.wc_global,
			"wscons global", MUTEX_DEFAULT,
			DEFAULT_WT);
		wscons.wc_ttycommon.t_iflag = 0;
		/*
		 * Get the default termios settings (cflag).
 		 * These are stored as a property in the
		 * "options" node.
		 */
		if (ddi_getlongprop(DDI_DEV_T_ANY, ddi_root_node(), 0, "ttymodes",
		    (caddr_t) &termiosp, &len) == DDI_PROP_SUCCESS &&
		    len == sizeof (struct termios)) {

			wscons.wc_ttycommon.t_cflag = termiosp->c_cflag;
			(void) kmem_free((_VOID *) termiosp, len);
		} else {
			/*
			 * Gack!  Whine about it.
			 */
			cmn_err(CE_WARN, "wc: Couldn't get ttymodes property!\n");
		}
		wscons.wc_ttycommon.t_iocpending = NULL;
		wscons.wc_flags = WCS_ISOPEN;
		/*
		 * If we can have either a normal or high-resolution screen,
		 * we should indicate the size of the screen.  Otherwise, we
		 * just say zero and let the program get the standard 34x80
		 * value from the "termcap" or "terminfo" file.
		 */
		wscons.wc_ttycommon.t_size.ws_row = 0;
		wscons.wc_ttycommon.t_size.ws_col = 0;
		wscons.wc_ttycommon.t_size.ws_xpixel = 0;
		wscons.wc_ttycommon.t_size.ws_ypixel = 0;
#ifdef	sun
		{
			u_short t_cols = 0;
			u_short t_rows = 0;
			register char *p;
			auto char wrkbuf[16];
			static char *cols = "screen-#columns";
			static char *rows = "screen-#rows";
			int plen, r;

			plen = 15;
			r = ddi_getlongprop_buf(DDI_DEV_T_ANY, wc_dip, 0,
			    cols, (caddr_t) wrkbuf, &plen);
			if (r != DDI_PROP_SUCCESS || plen < 0 || plen > 15) {
				goto gotcol;
			}
			p = wrkbuf;
			while (p < &wrkbuf[plen]) {
				t_cols *= 10;
				t_cols += *p++ - '0';
				if (*p == 0)
					break;
			}
gotcol:
			if (t_cols < MINCOLS)
				t_cols = LOSCREENCOLS;
			else if (t_cols > MAXCOLS)
				t_cols = HISCREENCOLS;
			wscons.wc_ttycommon.t_size.ws_col = t_cols;

			plen = 15;
			r = ddi_getlongprop_buf(DDI_DEV_T_ANY, wc_dip, 0,
			    rows, (caddr_t) wrkbuf, &plen);
			if (r != DDI_PROP_SUCCESS || plen < 0 || plen > 15) {
				goto gotrows;
			}
			p = wrkbuf;
			while (p < &wrkbuf[plen]) {
				t_rows *= 10;
				t_rows += *p++ - '0';
				if (*p == 0)
					break;
			}
gotrows:
			if (t_rows < MINLINES)
				t_rows = LOSCREENLINES;
			else if (t_rows > MAXLINES)
				t_rows = HISCREENLINES;
			wscons.wc_ttycommon.t_size.ws_row = t_rows;
		}
#endif	/* sun */
	}
	if (wscons.wc_ttycommon.t_flags & TS_XCLUDE) {
		if (!suser(CRED())) {
			ttolwp(curthread)->lwp_error = EBUSY;
			return (EBUSY);
		}
	}
	wscons.wc_ttycommon.t_readq = q;
	wscons.wc_ttycommon.t_writeq = WR(q);
	qprocson(q);
	return (0);
}

/*ARGSUSED*/
static int
wcclose(q, flag, crp)
	queue_t *q;
	int	flag;
	cred_t	*crp;
{

	ttycommon_close(&wscons.wc_ttycommon);
	qprocsoff(q);
	wscons.wc_flags = 0;
	return (0);
}

/*
 * Put procedure for upper write queue.
 * Respond to M_STOP, M_START, M_IOCTL, and M_FLUSH messages here;
 * queue up M_BREAK, M_DELAY, and M_DATA messages for processing by
 * the start routine, and then call the start routine; discard
 * everything else.
 */
static int
wcuwput(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	int s;

	switch (mp->b_datap->db_type) {

	case M_STOP:
		wscons.wc_flags |= WCS_STOPPED;
		freemsg(mp);
		break;

	case M_START:
		wscons.wc_flags &= ~WCS_STOPPED;
		wcstart();
		freemsg(mp);
		break;

	case M_IOCTL: {
		register struct iocblk *iocp;
		register struct linkblk *linkp;

		iocp = (struct iocblk *)mp->b_rptr;
		switch (iocp->ioc_cmd) {

		case I_LINK:	/* stupid, but permitted */
		case I_PLINK:
			if (wscons.wc_kbdqueue != NULL)
				goto iocnak;	/* somebody already linked */
			linkp = (struct linkblk *)mp->b_cont->b_rptr;
			wscons.wc_kbdqueue = linkp->l_qbot;
			mp->b_datap->db_type = M_IOCACK;
			iocp->ioc_count = 0;
			qreply(q, mp);
			break;

		case I_UNLINK:	/* stupid, but permitted */
		case I_PUNLINK:
			linkp = (struct linkblk *)mp->b_cont->b_rptr;
			if (wscons.wc_kbdqueue != linkp->l_qbot)
				goto iocnak;	/* not us */
			wscons.wc_kbdqueue = NULL;
			mp->b_datap->db_type = M_IOCACK;
			iocp->ioc_count = 0;
			qreply(q, mp);
			break;

		iocnak:
			mp->b_datap->db_type = M_IOCNAK;
			qreply(q, mp);
			break;

		case TCSETSW:
		case TCSETSF:
		case TCSETAW:
		case TCSETAF:
		case TCSBRK:
			/*
			 * The changes do not take effect until all
			 * output queued before them is drained.
			 * Put this message on the queue, so that
			 * "wcstart" will see it when it's done
			 * with the output before it.  Poke the
			 * start routine, just in case.
			 */
			putq(q, mp);
			wcstart();
			break;

		case KIOCSDIRECT:
			if (wscons.wc_kbdqueue != NULL) {
				putq(wscons.wc_kbdqueue, mp);
				qenable(wscons.wc_kbdqueue);
				break;
			}
			/* fall through */

		default:
			/*
			 * Do it now.
			 */
			wcioctl(q, mp);
			break;
		}
		break;
	}

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW) {
			/*
			 * Flush our write queue.
			 */
			flushq(q, FLUSHDATA);	/* XXX doesn't flush M_DELAY */
			*mp->b_rptr &= ~FLUSHW;	/* it has been flushed */
		}
		if (*mp->b_rptr & FLUSHR) {
			flushq(RD(q), FLUSHDATA);
			qreply(q, mp);	/* give the read queues a crack at it */
		} else
			freemsg(mp);
		break;

	case M_BREAK:
		/*
		 * Ignore these, as they make no sense.
		 */
		freemsg(mp);
		break;

	case M_DELAY:
	case M_DATA:
		/*
		 * Queue the message up to be transmitted,
		 * and poke the start routine.
		 */
		putq(q, mp);
		wcstart();
		break;

	default:
		/*
		 * "No, I don't want a subscription to Chain Store Age,
		 * thank you anyway."
		 */
		freemsg(mp);
		break;
	}
}

/*
 * Retry an "ioctl", now that "bufcall" claims we may be able to allocate
 * the buffer we need.
 */
/*ARGSUSED*/
static void
wcreioctl(unit)
	long unit;
{
	queue_t *q;
	register mblk_t *mp;

	if ((q = wscons.wc_ttycommon.t_writeq) == NULL)
		return;
	enterq(q);
	if ((mp = wscons.wc_ttycommon.t_iocpending) != NULL) {
		wscons.wc_ttycommon.t_iocpending = NULL;	/* not pending any more */
		wcioctl(q, mp);
	}
	leaveq(q);
}

/*
 * Process an "ioctl" message sent down to us.
 */
static void
wcioctl(q, mp)
	queue_t *q;
	register mblk_t *mp;
{
	register struct iocblk *iocp;
	register unsigned datasize;
	int error;

	iocp = (struct iocblk *)mp->b_rptr;

	if (iocp->ioc_cmd == TIOCSWINSZ) {
		/*
		 * Ignore all attempts to set the screen size; the value in the
		 * EEPROM is guaranteed (modulo PROM bugs) to be the value used
		 * by the PROM monitor code, so it is by definition correct.
		 * Many programs (e.g., "login" and "tset") will attempt to
		 * reset the size to (0, 0) or (34, 80), neither of which is
		 * necessarily correct.
		 * We just ACK the message, so as not to disturb programs that
		 * set the sizes.
		 */
		iocp->ioc_count = 0;	/* no data returned */
		mp->b_datap->db_type = M_IOCACK;
		qreply(q, mp);
		return;
	}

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
	if ((datasize =
	    ttycommon_ioctl(&wscons.wc_ttycommon, q, mp, &error)) != 0) {
		(void) bufcall((int)datasize, BPRI_HI, wcreioctl, (long)0);
		return;
	}

	if (error < 0) {
		if (iocp->ioc_cmd == TCSBRK)
			error = 0;
		else
			error = EINVAL;
	}
	if (error != 0) {
		iocp->ioc_error = error;
		mp->b_datap->db_type = M_IOCNAK;
	}
	qreply(q, mp);
}

static int
wcopoll()
{
	queue_t *q;

	ASSERT(wscons.wc_ttycommon.t_writeq != NULL);
	q = wscons.wc_ttycommon.t_writeq;
	enterq(q);
	if ((wscons.wc_flags & WCS_ISOPEN) == 0) {
		leaveq(q);
		return;
	}
	/* See if we can continue output */
	if ((wscons.wc_flags & WCS_BUSY) && wscons.wc_pendc != -1) {
		if (prom_mayput(wscons.wc_pendc) == 0) {
			wscons.wc_pendc = -1;
			wscons.wc_flags &= ~WCS_BUSY;
			if (!(wscons.wc_flags&(WCS_DELAY|WCS_STOPPED)))
				wcstart();
		} else
			(void) timeout((void (*)())wcopoll,
			    (caddr_t) 0, 1);
	}
	leaveq(q);
}

/*
 * Restart output on the console after a timeout.
 */
static int
wcrstrt()
{
	queue_t *q;

	ASSERT(wscons.wc_ttycommon.t_writeq != NULL);
	q = wscons.wc_ttycommon.t_writeq;
	enterq(q);
	wscons.wc_flags &= ~WCS_DELAY;
	wcstart();
	leaveq(q);
}

/*
 * Start console output
 */
static void
wcstart()
{
	register int c;
	register int cc;
	register queue_t *q;
	register mblk_t *bp;
	register mblk_t *nbp;
	int s;


	/*
	 * If we're waiting for something to happen (delay timeout to
	 * expire, current transmission to finish, output to be
	 * restarted, output to finish draining), don't grab anything
	 * new.
	 */
	if (wscons.wc_flags & (WCS_DELAY|WCS_BUSY|WCS_STOPPED))
		goto out;

	if ((q = wscons.wc_ttycommon.t_writeq) == NULL)
		goto out;	/* not attached to a stream */

	/*
	 * assumes that we have been called by whoever holds the
	 * exclusionary lock on the write-side queue (protects
	 * wc_flags and wc_pendc).
	 */
	for (;;) {
		if ((bp = getq(q)) == NULL)
			goto out;	/* nothing to transmit */

		/*
		 * We have a new message to work on.
		 * Check whether it's a delay or an ioctl (the latter
		 * occurs if the ioctl in question was waiting for the output
		 * to drain).  If it's one of those, process it immediately.
		 */
		switch (bp->b_datap->db_type) {

		case M_DELAY:
			/*
			 * Arrange for "wcrstrt" to be called when the
			 * delay expires; it will turn WCS_DELAY off,
			 * and call "wcstart" to grab the next message.
			 */
			(void) timeout((void (*)())wcrstrt, (caddr_t)0,
			    (int)(*(unsigned char *)bp->b_rptr + 6));
			wscons.wc_flags |= WCS_DELAY;
			freemsg(bp);
			goto out;	/* wait for this to finish */

		case M_IOCTL:
			/*
			 * This ioctl was waiting for the output ahead of
			 * it to drain; obviously, it has.  Do it, and
			 * then grab the next message after it.
			 */
			wcioctl(q, bp);
			continue;
		}

		if ((cc = bp->b_wptr - bp->b_rptr) == 0) {
			freemsg(bp);
			continue;
		}

		/*
		 * Direct output to the frame buffer if this device
		 * is not the "hardware" * console.
		 */
		if (prom_stdout_is_framebuffer()) {
			/*
			 * Never do output here;
			 * it takes forever.
			 */
			wscons.wc_flags |= WCS_BUSY;
			wscons.wc_pendc = -1;
			if (q->q_count > 128) {	/* do it soon */
				softcall(wconsout, (caddr_t)0);
			} else {		/* wait a bit */
				(void) timeout((void (*)())wconsout,
				    (caddr_t) 0, hz/30);
			}
			putbq(q, bp);
			goto out;
		}

		for (;;) {
			c = *bp->b_rptr++;
			cc--;
			if (prom_mayput(c) != 0) {
				wscons.wc_flags |= WCS_BUSY;
				wscons.wc_pendc = c;
				(void) timeout((void (*)())wcopoll,
				    (caddr_t)0, 1);
				if (bp != NULL)
				/* not done with this message yet */
					putbq(q, bp);
				goto out;
			}
			while (cc <= 0) {
				nbp = bp;
				bp = bp->b_cont;
				freeb(nbp);
				if (bp == NULL)
					goto out;
				cc = bp->b_wptr - bp->b_rptr;
			}
		}
	}
out:
	;
}

#define	MAXHIWAT	2000

/*
 * Output to frame buffer console.
 * It takes a long time to scroll.
 */
static int
wconsout()
{
	static char obuf[MAXHIWAT];
	register u_char *cp;
	register int cc;
	register queue_t *q;
	register mblk_t *bp;
	mblk_t *nbp;
	register char *current_position;
	register int bytes_left;
	int s;

	mutex_enter(&wscons.wc_global);
	if ((q = wscons.wc_ttycommon.t_writeq) == NULL) {
		mutex_exit(&wscons.wc_global);
		return;	/* not attached to a stream */
	}

	/*
	 * Set up to copy up to MAXHIWAT bytes.
	 */
	current_position = &obuf[0];
	bytes_left = MAXHIWAT;
	enterq(q);
	while ((bp = getq(q)) != NULL) {
		if (bp->b_datap->db_type == M_IOCTL) {
			/*
			 * This ioctl was waiting for the output ahead of
			 * it to drain; obviously, it has.  Put it back
			 * so that "wcstart" can handle it, and transmit
			 * what we've got.
			 */
			putbq(q, bp);
			goto transmit;
		}

		do {
			cp = bp->b_rptr;
			cc = bp->b_wptr - cp;
			while (cc != 0) {
				if (bytes_left == 0) {
					/*
					 * Out of buffer space; put this
					 * buffer back on the queue, and
					 * transmit what we have.
					 */
					bp->b_rptr = cp;
					putbq(q, bp);
					goto transmit;
				}
				/*
				 * Strip the characters to 7 bits along the
				 * way; the PROM doesn't handle 8-bit
				 * characters.
				 */
				*current_position++ = (*cp++) & 0177;
				cc--;
				bytes_left--;
			}
			nbp = bp;
			bp = bp->b_cont;
			freeb(nbp);
		} while (bp != NULL);
	}

transmit:
	mutex_exit(&wscons.wc_global);
	if ((cc = MAXHIWAT - bytes_left) != 0) {
#ifdef	MP
		if (fbvp) {
			struct snode *csp = VTOS(VTOS(fbvp)->s_commonvp);

			/*
			 * Holding this mutex prevents other cpus from adding
			 * mappings while we're in the PROM on this cpu.
			 */
			mutex_enter(&csp->s_lock);
			cnputs(obuf, cc, csp->s_mapcnt != 0);
			mutex_exit(&csp->s_lock);
		} else {
#endif
			cnputs(obuf, cc, 0);
#ifdef	MP
		}
#endif
	}
	wscons.wc_flags &= ~WCS_BUSY;
	wcstart();
	leaveq(q);
}

/*
 * Put procedure for lower read queue.
 * Pass everything up to queue above "upper half".
 */
static int
wclrput(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	register queue_t *upq;

	switch (mp->b_datap->db_type) {

	case M_FLUSH:
		if (*mp->b_rptr == FLUSHW || *mp->b_rptr == FLUSHRW) {
			/*
			 * Flush our write queue.
			 */
			flushq(WR(q), FLUSHDATA);	/* XXX doesn't flush M_DELAY */
			*mp->b_rptr = FLUSHR;	/* it has been flushed */
		}
		if (*mp->b_rptr == FLUSHR || *mp->b_rptr == FLUSHRW) {
			flushq(q, FLUSHDATA);
			*mp->b_rptr = FLUSHW;	/* it has been flushed */
			qreply(q, mp);	/* give the read queues a crack at it */
		} else
			freemsg(mp);
		break;

	case M_ERROR:
	case M_HANGUP:
		if ((upq = wscons.wc_ttycommon.t_readq) != NULL)
			putnext(q, mp);
		else
			freemsg(mp);
		break;

	case M_DATA:
		if ((upq = wscons.wc_ttycommon.t_readq) != NULL) {
			if (!canput(upq->q_next)) {
				ttycommon_qfull(&wscons.wc_ttycommon, q);
				freemsg(mp);
			} else
				putnext(upq, mp);
		} else
			freemsg(mp);
		break;

	default:
		freemsg(mp);	/* anything useful here? */
		break;
	}
}

/*
 * Auxiliary routines, for allowing the workstation console to be redirected.
 */

/*
 * Given a minor device number for a wscons instance, return a held vnode for
 * it.
 *
 * We currently support only one instance, for the "workstation console".
 */
static int
wcvnget(unit, vpp)
	int	unit;
	vnode_t	**vpp;
{
	if (unit != 0)
		return (ENXIO);

	/*
	 * rwsconsvp is already held, so we don't have to do it here.
	 */
	*vpp = rwsconsvp;
	return (0);
}

/*
 * Release the vnode that wcvnget returned.
 */
static void
wcvnrele(unit, vp)
	int	unit;
	vnode_t	*vp;
{
	/*
	 * Nothing to do, since we only support the workstation console
	 * instance that's held throughout the system's lifetime.
	 */
}

/*
 * The declaration and initialization of the wscons_srvnops has been
 * moved to space.c to allow "wc" to become a loadable module.
 */
