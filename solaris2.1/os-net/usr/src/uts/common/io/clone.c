/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)clone.c	1.23	92/07/29 SMI" /* from S5R4 1.10 */

/*
 * Clone Driver.
 */

#include "sys/types.h"
#include "sys/param.h"
#include "sys/errno.h"
#include "sys/signal.h"
#include "sys/vfs.h"
#include "sys/vnode.h"
#include "sys/psw.h"
#include "sys/pcb.h"
#include "sys/user.h"
#include "sys/stropts.h"
#include "sys/stream.h"
#include "sys/errno.h"
#include "sys/sysinfo.h"
#include "sys/ddi.h"
#include "sys/systm.h"
#include "sys/conf.h"
#include "sys/debug.h"
#include "sys/cred.h"
#include "sys/mkdev.h"
#include "sys/open.h"
#include "sys/strsubr.h"

#include "sys/sunddi.h"

struct vnode *makespecvp();	/* Device file system */

int clnopen();
static struct module_info clnm_info = { 0, "CLONE", 0, 0, 0, 0 };
static struct qinit clnrinit = { NULL, NULL, clnopen, NULL, NULL,
					&clnm_info, NULL };
static struct qinit clnwinit = { NULL, NULL, NULL, NULL, NULL,
					&clnm_info, NULL };

struct streamtab clninfo = { &clnrinit, &clnwinit };

/*
 * XXX: old conf.c entry had d_open filled plus a d_str filled in?
 * XXX: can't see why, thus it's not here.
 */

static int cln_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int cln_identify(dev_info_t *devi);
static int cln_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);
static dev_info_t *cln_dip;		/* private copy of devinfo pointer */

#define	CLONE_CONF_FLAG		(D_NEW|D_MTSAFE)
	DDI_DEFINE_STREAM_OPS(clone_ops, cln_identify, nulldev,	\
			cln_attach, nodev, nodev,		\
			cln_info, CLONE_CONF_FLAG, &clninfo);

#define	CBFLAG(maj)	(devopsp[(maj)]->devo_cb_ops->cb_flag)

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/modctl.h>


extern nodev(), nulldev();
extern dseekneg_flag;
extern struct mod_ops mod_driverops;
extern struct dev_ops clone_ops;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"Clone Pseudodriver 'clone'",
	&clone_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv,
	NULL
};


static int
_init()
{
	return (mod_install(&modlinkage));
}

static int
_fini()
{
	/*
	 * Since the clone driver's reference count is unreliable,
	 * make sure we are never unloaded.
	 */
	return (EBUSY);
}

static int
_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

static int
cln_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "clone") == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}

/* ARGSUSED */
static int
cln_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	cln_dip = devi;
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
cln_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (cln_dip == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) cln_dip;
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

/*
 * Clone open.  Maj is the major device number of the streams
 * device to open.  Look up the device in the cdevsw[].  Attach
 * its qinit structures to the read and write queues and call its
 * open with the sflag set to CLONEOPEN.  Swap in a new vnode with
 * the real device number constructed from either
 *	a) for old-style drivers:
 *		maj and the minor returned by the device open, or
 *	b) for new-style drivers:
 *		the whole dev passed back as a reference parameter
 *		from the device open.
 */
int
clnopen(qp, devp, flag, sflag, crp)
	register queue_t *qp;
	dev_t *devp;
	int flag;
	int sflag;
	cred_t *crp;
{
	register struct streamtab *stp;
	dev_t newdev;
	int error = 0;
	klwp_id_t lwp;
	major_t maj;
	minor_t emaj;
	int	safety;
	struct dev_ops * ops;
	struct qinit *rinit, *winit;
	syncq_t	*outer;

	if (sflag)
		return (ENXIO);

	/*
	 * Get the device to open.
	 */
	emaj = getminor(*devp); /* minor is major for a cloned drivers */
	maj = etoimajor(emaj);	/* get internal major of cloned driver */

	if (maj >= devcnt)
		return (ENXIO);

	/*
	 * XXX: there is no corresponding release for clone driver opens.
	 */
	if ((ops = ddi_hold_installed_driver(maj)) == NULL)
		return (ENXIO);

	if ((stp = STREAMSTAB(maj)) == NULL) {
		ddi_rele_driver(maj);
		return (ENXIO);
	}

	newdev = makedevice(emaj, 0);	/* create new style device number  */

	safety =  CBFLAG(maj) & D_MTSAFETY_MASK;

	/*
	 * Save so that we can restore the q on failure.
	 */
	rinit = qp->q_qinfo;
	winit = WR(qp)->q_qinfo;

	ASSERT((qp->q_flag & QMT_TYPEMASK) == QMTSAFE);
	qp->q_flag &= ~QMT_TYPEMASK;
	WR(qp)->q_flag &= ~QMT_TYPEMASK;
	ASSERT(qp->q_syncq == SQ(qp) && WR(qp)->q_syncq == SQ(qp));

	switch (safety) {
	case D_MTSAFE|D_MTOUTPERIM:
	case D_MTSAFE :
		qp->q_flag |= QMTSAFE;
		WR(qp)->q_flag |= QMTSAFE;
		break;
	case D_MTPERQ|D_MTOUTPERIM:
	case D_MTPERQ :
		qp->q_flag |= QPERQ;
		WR(qp)->q_flag |= QPERQ;
		break;
	case D_MTQPAIR|D_MTOUTPERIM:
	case D_MTQPAIR :
		qp->q_flag |= QPAIR;
		WR(qp)->q_flag |= QPAIR;
		break;
	case D_MTPERMOD:
		qp->q_flag |= QPERMOD;
		WR(qp)->q_flag |= QPERMOD;
		break;
	case 0 :	/* unsafe driver */
		qp->q_flag |= QUNSAFE;
		WR(qp)->q_flag |= QUNSAFE;
		break;
	default:
		cmn_err(CE_CONT,
			"clnopen: bad MT flags in f_flag/cb_flag: 0x%x",
			safety);
		return (EINVAL);
	}
	if (safety & D_MTOUTPERIM) {
		qp->q_flag |= QMTMOD;
		WR(qp)->q_flag |= QMTMOD;
	}

	/*
	 * Substitute the real qinit values for the current ones.
	 * Have to drop the claim across setq. This is safe since
	 * no other thread can access this queue at this point
	 * (stream open, close, push, and pop are single threaded
	 * by the framework.)
	 */
	/* setq might sleep in kmem_alloc - avoid holding locks. */
	releaseq(qp);
	setq(qp, stp->st_rdinit, stp->st_wrinit);
	claimq(qp);

	if (!safety) {
		syncq_t *sq = qp->q_syncq;

		/*
		 * Unsafe driver.
		 * Allow the open procedure be re-entered during a sleep
		 * by making sure SQ_EXCL is not set.
		 */
		qprocson(qp);
		mutex_enter(&unsafe_driver);
		ASSERT(!(sq->sq_flags& SQ_EXCL));
	} else if ((qp->q_syncq->sq_flags & SQ_HOT) == 0) {
		syncq_t *sq = qp->q_syncq;

		/*
		 * The enterq in qattach was done for the hot clone module
		 * thus we have to set SQ_EXCL manually.
		 */
		mutex_enter(SQLOCK(sq));
		ASSERT(!(sq->sq_flags& SQ_EXCL));
		sq->sq_flags |= SQ_EXCL;
		mutex_exit(SQLOCK(sq));
	}

	/*
	 * If there is an outer perimeter get exclusive access during
	 * the open procedure.
	 */
	if ((outer = qp->q_syncq->sq_outer) != NULL) {
		/*
		 * Leave the queue so that we can do outer_enter
		 * before the re-entering it.
		 * We use a special enterq to avoid dropping SQ_BLOCKE
		 * (since doing this would create a window
		 * where another thread could enter the queue.)
		 */
		leaveq(qp);
		outer_enter(outer, qp->q_syncq, SQ_GOAWAY);
		enterq_special(qp, SQ_BLOCKED);
	}
	/*
	 * Call the device open with the stream flag CLONEOPEN.  The device
	 * will either fail this or return a minor device number (for old-
	 * style drivers) or the whole device number (for new-style drivers).
	 */
	if (CBFLAG(maj) & D_OLD)  {

		int oldev;

		qp->q_flag |= QOLD;
		WR(qp)->q_flag |= QOLD;

		/*
		 * newdev is minor for pre-SVR4 drivers.
		 * old style drivers get the old device format
		 * so make sure it fits.
		 */
		if ((oldev = (o_dev_t)cmpdev(newdev)) == NODEV) {
			error =  ENXIO;
		} else if ((newdev = (*qp->q_qinfo->qi_qopen)(qp, oldev,
		    flag, CLONEOPEN)) == OPENFAIL) {
			lwp = ttolwp(curthread);
			error =  (lwp->lwp_error == 0 ? ENXIO : lwp->lwp_error);
		} else {

			/* return new style dev to caller */

			*devp = makedevice(emaj, (newdev & OMAXMIN));
		}
	} else {
		qp->q_flag &= ~QOLD;
		WR(qp)->q_flag &= ~QOLD;
		if (!(error = (*qp->q_qinfo->qi_qopen)
		    (qp, &newdev, flag, CLONEOPEN, crp))) {
			if ((getmajor(newdev) >= devcnt) ||
			    !(stp = STREAMSTAB(getmajor(newdev)))) {
				(*qp->q_qinfo->qi_qclose)
					(qp, flag, crp);
				error = ENXIO;
			} else {
				major_t m = getmajor(newdev);
				if (m != maj)  {
					(void) ddi_hold_installed_driver(m);
				}
				*devp = newdev;
			}
		}
	}
	if (outer != NULL)
		outer_exit(outer, qp->q_syncq);

	if (error) {
		/*
		 * open failed; pretty up to look like original
		 * queue.
		 */
		flush_syncq(qp->q_syncq, qp);
		flush_syncq(WR(qp)->q_syncq, WR(qp));
		mutex_enter(&qp->q_lock);
		qp->q_flag &= ~QMT_TYPEMASK;
		qp->q_flag |= QMTSAFE;
		mutex_exit(&qp->q_lock);
		mutex_enter(&WR(qp)->q_lock);
		WR(qp)->q_flag &= ~QMT_TYPEMASK;
		WR(qp)->q_flag |= QMTSAFE;
		mutex_exit(&WR(qp)->q_lock);
		/* setq might sleep in kmem_alloc - avoid holding locks. */
		releaseq(qp);
		setq(qp, rinit, winit);
		claimq(qp);
		if (!safety) {
			mutex_exit(&unsafe_driver);
			qprocsoff(qp);
		}

		ddi_rele_driver(maj);
	}
	return (error);
}
