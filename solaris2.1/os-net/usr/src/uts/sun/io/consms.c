/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)consms.c	5.24	92/07/14 SMI"	/* SunOS4.0 5.15	*/

/*
 * Console mouse driver for Sun.
 * The console "zs" port is linked under us, with the "ms" module pushed
 * on top of it.
 *
 * We don't do any real multiplexing here; this device merely provides a
 * way to have "/dev/mouse" automatically have the "ms" module present.
 * Due to problems with the way the "specfs" file system works, you can't
 * use an indirect device (a "stat" on "/dev/mouse" won't get the right
 * snode, so you won't get the right time of last access), and due to
 * problems with the kernel window system code, you can't use a "cons"-like
 * driver ("/dev/mouse" won't be a streams device, even though operations
 * on it get turned into operations on the real stream).
 */

#include "sys/types.h"
#include "sys/param.h"
#include "sys/stropts.h"
#include "sys/stream.h"
#include "sys/ttold.h"
#include "sys/user.h"
#include "sys/proc.h"
#include "sys/buf.h"
#include "sys/conf.h"
#include "sys/file.h"
#include "sys/uio.h"
#include "sys/map.h"
#include <sys/stat.h>

#include <sys/ddi.h>
#include <sys/sunddi.h>

#include "sys/consdev.h"

static queue_t	*upperqueue;	/* regular keyboard queue above us */
static queue_t	*lowerqueue;	/* queue below us */

static int	consmsopen();
static int	consmsclose();
static int	consmsuwput();
static int	consmslrput();
static int	consmslwserv();

static struct module_info consmsm_info = {
	0,
	"consms",
	0,
	1024,
	2048,
	128
};

static struct qinit consmsurinit = {
	putq,
	NULL,
	consmsopen,
	consmsclose,
	NULL,
	&consmsm_info,
	NULL
};

static struct qinit consmsuwinit = {
	consmsuwput,
	NULL,
	consmsopen,
	consmsclose,
	NULL,
	&consmsm_info,
	NULL
};

static struct qinit consmslrinit = {
	consmslrput,
	NULL,
	NULL,
	NULL,
	NULL,
	&consmsm_info,
	NULL
};

static struct qinit consmslwinit = {
	putq,
	consmslwserv,
	NULL,
	NULL,
	NULL,
	&consmsm_info,
	NULL
};

struct streamtab consms_str_info = {
	&consmsurinit,
	&consmsuwinit,
	&consmslrinit,
	&consmslwinit,
};

static void consmsioctl(/*queue_t *q, mblk_t *mp*/);

static int consms_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int consms_identify(dev_info_t *devi);
static int consms_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);
static dev_info_t *consms_dip;		/* private copy of devinfo pointer */

#define	CONSMS_CONF_FLAG	(D_NEW)
	DDI_DEFINE_STREAM_OPS(consms_ops, consms_identify, nulldev,	\
		consms_attach, nodev, nodev,				\
		consms_info, CONSMS_CONF_FLAG, &consms_str_info);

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
extern struct dev_ops consms_ops;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"Mouse Driver for Sun 'consms'",
	&consms_ops,	/* driver ops */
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
consms_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "consms") == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}

/* ARGSUSED */
static int
consms_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{

	if (ddi_create_minor_node(devi, "mouse", S_IFCHR,
	    0, NULL, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (-1);
	}
	consms_dip = devi;
	return (DDI_SUCCESS);
}

static int
consms_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (consms_dip == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) consms_dip;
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
consmsopen(q, devp, flag, sflag, crp)
	queue_t *q;
	dev_t	*devp;
	int	flag, sflag;
	cred_t	*crp;
{
#if 0
	if (mousedev == NODEV)
		return (ENODEV);	/* no mouse - you lose */
#endif
	upperqueue = q;
#if 0
	module_keepcnt++;		/* not unloadable */
#endif
	return (0);
}
 
/*ARGSUSED*/
static int
consmsclose(q, flag, crp)
	queue_t *q;
	int	flag;
	cred_t	*crp;
{
	upperqueue = NULL;
#if 0
	module_keepcnt--;		/* might be unloadable */
#endif
	return (0);
}

/*
 * Put procedure for upper write queue.
 */
static int
consmsuwput(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	switch (mp->b_datap->db_type) {

	case M_IOCTL:
		consmsioctl(q, mp);
		break;

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW)
			flushq(q, FLUSHDATA);
		if (*mp->b_rptr & FLUSHR)
			flushq(RD(q), FLUSHDATA);
		if (lowerqueue != NULL)
			putq(lowerqueue, mp);		/* pass it through */
		else {
			/*
			 * No lower queue; just reflect this back upstream.
			 */
			*mp->b_rptr &= ~FLUSHW;
			if (*mp->b_rptr & FLUSHR)
				qreply(q, mp);
			else
				freemsg(mp);
		}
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
		mp->b_wptr = mp->b_rptr + sizeof(char);
		*mp->b_rptr = EINVAL;
		qreply(q, mp);
	}
}

static void
consmsioctl(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	register struct iocblk *iocp;
	mblk_t *replymp;
	register struct iocblk *replyiocp;
	register struct linkblk *linkp;

	if ((replymp = allocb((int)sizeof(struct iocblk), BPRI_HI)) == NULL)
		panic("consmsioctl: can't allocate reply block");

	iocp = (struct iocblk *)mp->b_rptr;
	replyiocp = (struct iocblk *)replymp->b_wptr;
	replyiocp->ioc_cmd = iocp->ioc_cmd;
	replyiocp->ioc_id = iocp->ioc_id;
	replymp->b_wptr += sizeof(struct iocblk);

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

#ifdef notdef
	case TIOCGETD: {
		/*
		 * Pretend it's the mouse line discipline; what else
		 * could it be?
		 */
		register mblk_t *datap;

		if ((datap = allocb(sizeof(int), BPRI_MED)) == NULL)
			panic("consmsioctl: can't allocate TIOCGETD response");
		*(int *)datap->b_wptr = MOUSELDISC;
		datap->b_wptr += (sizeof(int)/sizeof *datap->b_wptr);
		replymp->b_cont = datap;
		replyiocp->ioc_count = sizeof(int);
		break;
	}
	case TIOCSETD:
		/*
		 * Unless they're trying to set it to the mouse line
		 * discipline, reject this call.
		 */
		if (*(int *)mp->b_cont->b_rptr != MOUSELDISC) {
			replyiocp->ioc_error = EINVAL;
			goto iocnak;
		}
		replyiocp->ioc_count = 0;
		break;
#endif notdef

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
consmslwserv(q)
	register queue_t *q;
{
	register mblk_t *mp;

	while (canput(q->q_next) && (mp = getq(q)) != NULL)
		putnext(q, mp);
}

/*
 * Put procedure for lower read queue.
 */
static int
consmslrput(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{

	switch (mp->b_datap->db_type) {

	case M_FLUSH:
		if (*mp->b_rptr & FLUSHW)
			flushq(WR(q), FLUSHDATA);
		if (*mp->b_rptr & FLUSHR)
			flushq(q, FLUSHDATA);
		if (upperqueue != NULL)
			putnext(upperqueue, mp);	/* pass it through */
		else {
			/*
			 * No upper queue; just reflect this back downstream.
			 */
			*mp->b_rptr &= ~FLUSHR;
			if (*mp->b_rptr & FLUSHW)
				qreply(q, mp);
			else
				freemsg(mp);
		}
		break;

	case M_ERROR:
	case M_HANGUP:
		/* XXX - should we tell the upper queue(s) about this? */
		freemsg(mp);
		break;

	case M_DATA:
	case M_IOCACK:
	case M_IOCNAK:
		if (upperqueue != NULL)
			putnext(upperqueue, mp);
		else
			freemsg(mp);
		break;

	default:
		freemsg(mp);	/* anything useful here? */
		break;
	}
}
