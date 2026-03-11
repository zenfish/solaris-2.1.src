/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)conskbd.c	5.23	92/07/14 SMI"	/* SunOS4.0 5.13	*/

/*
 * Console kbd multiplexor driver for Sun.
 * The console "zs" port is linked under us, with the "kbd" module pushed
 * on top of it.
 * Minor device 0 is what programs normally use.
 * Minor device 1 is used to feed predigested keystrokes to the "workstation
 * console" driver, which it is linked beneath.
 */

#include "sys/types.h"
#include "sys/param.h"
#include "sys/sysmacros.h"
#include "sys/signal.h"
#include "sys/stropts.h"
#include "sys/stream.h"
#include "sys/ttold.h"
#include "sys/user.h"
#include "sys/proc.h"
#include "sys/buf.h"
#include "sys/file.h"
#include "sys/uio.h"
#include "sys/map.h"
#include <sys/stat.h>

#include "sys/kbio.h"

#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>

static int	directio;

static queue_t	*regqueue;	/* regular keyboard queue above us */
static queue_t	*consqueue;	/* console queue above us */
static queue_t	*lowerqueue;	/* queue below us */

static int	conskbdopen();
static int	conskbdclose();
static int	conskbduwput();
static int	conskbdlrput();
static int	conskbdlwserv();

static struct module_info conskbdm_info = {
	0,
	"conskbd",
	0,
	1024,
	2048,
	128
};

static struct qinit conskbdurinit = {
	putq,
	NULL,
	conskbdopen,
	conskbdclose,
	NULL,
	&conskbdm_info,
	NULL
};

static struct qinit conskbduwinit = {
	conskbduwput,
	NULL,
	conskbdopen,
	conskbdclose,
	NULL,
	&conskbdm_info,
	NULL
};

static struct qinit conskbdlrinit = {
	conskbdlrput,
	NULL,
	NULL,
	NULL,
	NULL,
	&conskbdm_info,
	NULL
};

static struct qinit conskbdlwinit = {
	putq,
	conskbdlwserv,
	NULL,
	NULL,
	NULL,
	&conskbdm_info,
	NULL
};

struct streamtab conskbd_str_info = {
	&conskbdurinit,
	&conskbduwinit,
	&conskbdlrinit,
	&conskbdlwinit,
};

static int conskbd_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int conskbd_identify(dev_info_t *devi);
static int conskbd_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);

static dev_info_t *conskbd_dip;		/* private copy of devinfo pointer */

#define	CONSKBD_CONF_FLAG	(D_NEW)
	DDI_DEFINE_STREAM_OPS(conskbd_ops, conskbd_identify, nulldev,	\
			conskbd_attach, nodev, nodev,			\
			conskbd_info, CONSKBD_CONF_FLAG, &conskbd_str_info);

static void conskbdioctl(/*queue_t *q, mblk_t *mp*/);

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
extern struct dev_ops conskbd_ops;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"Console kbd Multiplexer driver 'conskbd'",
	&conskbd_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv, 
	NULL
};


static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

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
conskbd_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "conskbd") == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}


/*ARGSUSED*/
static int
conskbd_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	if (ddi_create_minor_node(devi, "kbd", S_IFCHR,
	    0, NULL, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (-1);
	}
	conskbd_dip = devi;
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
conskbd_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (conskbd_dip == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) conskbd_dip;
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
conskbdopen(q, devp, flag, sflag, crp)
	queue_t *q;
	dev_t	*devp;
	int	flag, sflag;
	cred_t	*crp;
{
	register dev_t unit;

	unit = getminor(*devp);
	if (unit == 0) {
		/*
		 * Opening "/dev/kbd".
		 */
		if (lowerqueue == NULL) {
			/* nothing linked below us - you lose */
			return (EIO);
		}
		regqueue = q;
	} else if (unit == 1) {
		/*
		 * Opening the device to be linked under the console.
		 */
		consqueue = q;
	} else {
		/* we don't do that under Bozo's Big Tent */
		return (ENODEV);
	}

	return (0);
}

static int
conskbdclose(q, flag, crp)
	queue_t *q;
	int	flag;
	cred_t	*crp;
{
	if (q == regqueue) {
		directio = 0;	/* nothing to send it to */
		regqueue = NULL;
	} else if (q == consqueue) {
		/*
		 * Well, this is probably a mistake, but we will permit you
		 * to close the path to the console if you really insist.
		 */
		consqueue = NULL;
	}

	return (0);
}

/*
 * Put procedure for upper write queue.
 */
static int
conskbduwput(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	switch (mp->b_datap->db_type) {

	case M_IOCTL:
		conskbdioctl(q, mp);
		break;

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW) {
			flushq(q, FLUSHDATA);
			*mp->b_rptr &= ~FLUSHW;
		}
		if (*mp->b_rptr & FLUSHR) {
			flushq(RD(q), FLUSHDATA);
			qreply(q, mp);
		} else
			freemsg(mp);
		break;

	case M_DATA:
		if (lowerqueue == NULL)
			goto bad;
		putq(lowerqueue, mp);
		break;

	default:
	bad:
		/*
		 * Pass an error message up.
		 */
		mp->b_datap->db_type = M_ERROR;
		if (mp->b_cont) {
			freemsg(mp->b_cont);
			mp->b_cont = NULL;
		}
		mp->b_rptr = mp->b_datap->db_base;
		mp->b_wptr = mp->b_rptr + sizeof (char);
		*mp->b_rptr = EINVAL;
		qreply(q, mp);
	}
}

static void
conskbdioctl(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	register struct iocblk *iocp;
	mblk_t *replymp;
	register struct iocblk *replyiocp;
	register struct linkblk *linkp;

	if ((replymp = allocb((int)sizeof (struct iocblk), BPRI_HI)) == NULL)
		panic("conskbdioctl: can't allocate reply block");

	iocp = (struct iocblk *)mp->b_rptr;
	replyiocp = (struct iocblk *)replymp->b_wptr;
	replyiocp->ioc_cmd = iocp->ioc_cmd;
	replyiocp->ioc_id = iocp->ioc_id;
	replymp->b_wptr += sizeof (struct iocblk);

	switch (iocp->ioc_cmd) {

	case I_LINK:	/* stupid, but permitted */
	case I_PLINK:
		if (lowerqueue != NULL) {
			replyiocp->ioc_error = EINVAL;	/* XXX */
			goto iocnak;
		}
		linkp = (struct linkblk *)mp->b_cont->b_rptr;
		lowerqueue = linkp->l_qbot;
		replyiocp->ioc_count = 0;
		break;

	case I_UNLINK:	/* stupid, but permitted */
	case I_PUNLINK:
		linkp = (struct linkblk *)mp->b_cont->b_rptr;
		if (lowerqueue != linkp->l_qbot) {
			replyiocp->ioc_error = EINVAL;	/* XXX */
			goto iocnak;	/* not us */
		}
		lowerqueue = NULL;
		replyiocp->ioc_count = 0;
		break;

	case KIOCGDIRECT: {
		register mblk_t *datap;

		if ((datap = allocb((int) sizeof (int), BPRI_MED)) == NULL)
			panic("conskbdioctl: can't allocate KIOCGDIRECT response");
		*(int *)datap->b_wptr = directio;
		datap->b_wptr += (sizeof (int)/sizeof *datap->b_wptr);
		replymp->b_cont = datap;
		replyiocp->ioc_count = sizeof (int);
		break;
	}

	case KIOCSDIRECT:
		directio = *(int *)mp->b_cont->b_rptr;

		/*
		 * Pass this through, if there's something to pass
		 * it through to, so the system keyboard can reset
		 * itself.
		 */
		if (lowerqueue != NULL) {
			putq(lowerqueue, mp);
			freemsg(replymp);	/* not needed */
			return;
		}
		replyiocp->ioc_count = 0;
		break;

	default:
		/*
		 * Pass this through, if there's something to pass it
		 * through to; otherwise, reject it.
		 */
		if (lowerqueue != NULL) {
			putq(lowerqueue, mp);
			freemsg(replymp);	/* not needed */
			return;
		}
		replyiocp->ioc_error = EINVAL;
		goto iocnak;	/* nobody below us; reject it */
	}

	/*
	 * Common exit path for calls that return a positive
	 * acknowledgment with a return value of 0.
	 */
	replyiocp->ioc_rval = 0;
	replyiocp->ioc_error = 0;	/* brain rot */
	replymp->b_datap->db_type = M_IOCACK;
	qreply(q, replymp);
	freemsg(mp);
	return;

iocnak:
	replyiocp->ioc_rval = 0;
	replymp->b_datap->db_type = M_IOCNAK;
	qreply(q, replymp);
	freemsg(mp);
}

/*
 * Service procedure for lower write queue.
 * Puts things on the queue below us, if it lets us.
 */
static int
conskbdlwserv(q)
	register queue_t *q;
{
	register mblk_t *mp;

	while (canput(q->q_next) && (mp = getq(q)) != NULL)
		putnext(q, mp);
}

/*
 * Put procedure for lower read queue.
 * Pass everything up to minor device 0 if "directio" set, otherwise to minor
 * device 1.
 */
static int
conskbdlrput(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	int s;

	switch (mp->b_datap->db_type) {

	case M_FLUSH:
		if (*mp->b_rptr == FLUSHR) {
			flushq(q, FLUSHDATA);	/* XXX doesn't flush M_DELAY */
			*mp->b_rptr &= ~FLUSHR;	/* it has been flushed */
		}
		if (*mp->b_rptr == FLUSHW) {
			flushq(WR(q), FLUSHDATA);
			qreply(q, mp);	/* give the read queues a crack at it */
		} else
			freemsg(mp);
		break;

	case M_ERROR:
	case M_HANGUP:
		/* XXX - should we tell the upper queue(s) about this? */
		freemsg(mp);
		break;

	case M_DATA:
		if (directio)
			putnext(regqueue, mp);
		else {
			if (consqueue != NULL)
				putnext(consqueue, mp);
		}
		break;

	case M_IOCACK:
	case M_IOCNAK:
		putnext(regqueue, mp);
		break;

	default:
		freemsg(mp);	/* anything useful here? */
		break;
	}
}
