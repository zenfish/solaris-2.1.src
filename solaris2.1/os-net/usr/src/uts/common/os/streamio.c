/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)streamio.c	1.56	92/08/31 SMI"

#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/signal.h>
#include <sys/proc.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/vnode.h>
#include <sys/fs/snode.h>
#include <sys/file.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/stropts.h>
#include <sys/strstat.h>
#include <sys/var.h>
#include <sys/poll.h>
#include <sys/termio.h>
#include <sys/ttold.h>
#include <sys/systm.h>
#include <sys/uio.h>
#include <sys/cmn_err.h>
#include <sys/sad.h>
#include <sys/priocntl.h>
#include <sys/jioctl.h>
#include <sys/procset.h>
#include <sys/session.h>
#include <sys/kmem.h>
#include <sys/filio.h>
#include <sys/vtrace.h>
#include <sys/debug.h>
#include <sys/strredir.h>

/*
 * id value used to distinguish between different ioctl messages
 */
static long ioc_id;

/*
 *  Qinit structure and Module_info structures
 *	for stream head read and write queues
 */
int	strrput(), strwsrv();
struct 	module_info strm_info = { 0, "strrhead", 0, INFPSZ, STRHIGH, STRLOW };
struct  module_info stwm_info = { 0, "strwhead", 0, 0, 0, 0 };
struct	qinit strdata = { strrput, NULL, NULL, NULL, NULL, &strm_info, NULL };
struct	qinit stwdata = { NULL, strwsrv, NULL, NULL, NULL, &stwm_info, NULL };

extern char qrunflag;
extern long Strcount;
extern long strthresh;
extern kmutex_t	strresources;
extern kmutex_t muxifier;

/*
 * Stream head locking notes:
 *	There are four monitors associated with the stream head:
 *	1. v_stream monitor: in stropen() and strclose() v_lock
 *		is held while the association of vnode and stream
 *		head is established or tested for.
 *	2. open/close/push/pop monitor: sd_lock is held while each
 *		thread bids for exclusive access to this monitor
 *		for opening or closing a stream.  In addition, this
 *		monitor is entered during pushes and pops.  This
 *		guarantees that during plumbing operations there
 *		is only one thread trying to change the plumbing.
 *		Any other threads present in the stream are only
 *		using the plumbing.
 *	3. read/write monitor: in the case of read, a thread holds
 *		sd_lock while trying to get data from the stream
 *		head queue.  if there is none to fulfill a read
 *		request, it sets RSLEEP and calls cv_wait_sig() down
 *		in strwaitq() to await the arrival of new data.
 *		when new data arrives in strrput(), sd_lock is acquired
 *		before testing for RSLEEP and calling cv_broadcast().
 *		the behavior of strwrite(), strwsrv(), and WSLEEP
 *		mirror this.
 *	4. ioctl monitor: sd_lock is gotten to ensure that only one
 *		thread is doing an ioctl at a time.
 */

/*
 * Open a stream device.
 */
int
stropen(vp, devp, flag, crp)
	struct vnode *vp;
	dev_t *devp;
	int flag;
	cred_t *crp;
{
	register struct stdata *stp;
	register queue_t *qp;
	register int s;
	dev_t dummydev;
	struct autopush *ap;
	int error = 0;
	extern vnode_t *specfind();
	struct cred *cr = 0;
	long	rmin, rmax;

#ifdef C2_AUDIT
	if (audit_active)
		audit_stropen(vp, devp, flag, crp);
#endif

	/*
	 * If the stream already exists, wait for any open in progress
	 * to complete, then call the open function of each module and
	 * driver in the stream.  Otherwise create the stream.
	 */
	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STROPEN, "stropen:%X", vp);
retry:
	mutex_enter(&vp->v_lock);
	if (stp = vp->v_stream) {

		/*
		 * Waiting for stream to be created to device
		 * due to another open.
		 */
		mutex_exit(&vp->v_lock);
		mutex_enter(&stp->sd_lock);
		if (stp->sd_flag & (STWOPEN|STRCLOSE|STRPLUMB)) {
			if (flag & (FNDELAY|FNONBLOCK)) {
				error = EAGAIN;
				goto ckreturn;
			}
			if (!cv_wait_sig(&stp->sd_monitor, &stp->sd_lock)) {
				error = EINTR;
				goto ckreturn;
			}
			mutex_exit(&stp->sd_lock);
			goto retry;  /* could be clone! */
		}

		if (stp->sd_flag & (STRDERR|STWRERR)) {
			error = EIO;
			goto ckreturn;
		}

		stp->sd_flag |= STWOPEN;
		mutex_exit(&stp->sd_lock);

		/*
		 * Open all modules and devices down stream to notify
		 * that another user is streaming.  For modules, set the
		 * last argument to MODOPEN and do not pass any open flags.
		 * Ignore dummydev since this is not the first open.
		 */
		claimq(stp->sd_wrq);
		qp = stp->sd_wrq;
		while (SAMESTR(qp)) {
			qp = qp->q_next;
			if ((error = qreopen(RD(qp), devp, flag, crp)) != 0)
				break;
		}

		releaseq(stp->sd_wrq);
		mutex_enter(&stp->sd_lock);
		stp->sd_flag &= ~(STRHUP|STWOPEN);
		stp->sd_rerror = 0;
		stp->sd_werror = 0;
ckreturn:
		cv_broadcast(&stp->sd_monitor);
		mutex_exit(&stp->sd_lock);
		return (error);
	}

	/*
	 * This vnode isn't streaming.  SPECFS already
	 * checked for multiple vnodes pointing to the
	 * same stream, so create a stream to the driver.
	 *
	 * firewall - don't use too much memory
	 */

	if (strthresh && (Strcount > strthresh) && !suser(crp)) {
		mutex_exit(&vp->v_lock);
		return (ENOSR);
	}

	if (!(qp = allocq())) {
		cmn_err(CE_CONT, "stropen: out of queues\n");
		mutex_exit(&vp->v_lock);
		return (ENOSR);
	}

	if ((stp = shalloc(qp)) == NULL) {
		freeq(qp);
		mutex_exit(&vp->v_lock);
		return (ENOSR);
	}

	/*
	 * Initialize stream head.  shalloc() has given us
	 * exclusive access, and we have the vnode locked;
	 * we can do whatever we want with stp.
	 */
	stp->sd_flag = STWOPEN;
	stp->sd_siglist = NULL;
	stp->sd_pollist.ph_events = 0;
	stp->sd_pollist.ph_list = NULL;
	stp->sd_sigflags = 0;
	stp->sd_mark = NULL;
	stp->sd_closetime = STRTIMOUT * HZ;
	stp->sd_sidp = NULL;
	stp->sd_pgidp = NULL;
	stp->sd_vnode = vp;
	stp->sd_rerror = 0;
	stp->sd_werror = 0;
	stp->sd_wroff = 0;
	stp->sd_iocwait = 0;
	stp->sd_iocblk = NULL;
	stp->sd_pushcnt = 0;
	stp->sd_qn_minpsz = 0;
	stp->sd_qn_maxpsz = INFPSZ - 1;	/* used to check for intitailization */
	qp->q_ptr = WR(qp)->q_ptr = (_VOID *)stp;
	STREAM(qp) = STREAM(WR(qp)) = stp;
	qp->q_flag |= QMTSAFE;
	WR(qp)->q_flag |= QMTSAFE;
	/* setq might sleep in kmem_alloc - avoid holding locks. */
	setq(qp, &strdata, &stwdata);
	vp->v_stream = stp;
	mutex_exit(&vp->v_lock);

	if (vp->v_type == VFIFO) {
		stp->sd_strtab = (struct streamtab *)fifo_getinfo();
		goto opendone;
	}

	/*
	 * Open driver and create stream to it (via qattach).  Device
	 * opens may sleep, but must set PCATCH if they do so that
	 * signals will not cause a longjmp.  Failure to do this may
	 * result in the queues and stream head not being freed.
	 */
	stp->sd_strtab = STREAMSTAB(getmajor(*devp));
	dummydev = *devp;
	if (error = qattach(qp, devp, flag, CDEVSW, getmajor(*devp), crp)) {
		mutex_enter(&vp->v_lock);
		vp->v_stream = NULL;
		mutex_exit(&vp->v_lock);
		mutex_enter(&stp->sd_lock);
		cv_broadcast(&stp->sd_monitor);
		mutex_exit(&stp->sd_lock);
		freeq(RD(qp));
		shfree(stp);
		return (error);
	}

	/*
	 * check for autopush
	 */
	ap = strphash(getemajor(*devp));
	while (ap) {
		if (ap->ap_major == (getemajor(*devp))) {
			if (ap->ap_type == SAP_ALL)
				break;
			else if ((ap->ap_type == SAP_ONE) &&
				    (ap->ap_minor == geteminor(*devp)))
					break;
			else if ((ap->ap_type == SAP_RANGE) &&
				    (geteminor(*devp) >= ap->ap_minor) &&
				    (geteminor(*devp) <= ap->ap_lastminor))
					break;
		}
		ap = ap->ap_nextp;
	}
	if (ap == NULL)
		goto opendone;

	for (s = 0; s < ap->ap_npush; s++) {

		if (stp->sd_flag & (STRHUP|STRDERR|STWRERR)) {
			error = (stp->sd_flag & STRHUP) ? ENXIO : EIO;
			break;
		}
		if (stp->sd_pushcnt >= nstrpush) {
			error = EINVAL;
			break;
		}

		if (!findmodbyindex(ap->ap_list[s])) {
			error = EINVAL;
			break;
		}
		/*
		* push new module and call its open routine via qattach
		*/
		if (error = qattach(qp, &dummydev, 0, FMODSW, ap->ap_list[s],
		    crp)) {
			fmod_unlock(ap->ap_list[s]);
			mutex_enter(&stp->sd_lock);
			stp->sd_flag |= STREOPENFAIL;
			mutex_exit(&stp->sd_lock);
			break;
		} else {
			mutex_enter(&stp->sd_lock);
			stp->sd_pushcnt++;
			mutex_exit(&stp->sd_lock);
		}

		fmod_unlock(ap->ap_list[s]);

		/*
		* If flow control is on, don't break it - enable
		* first back queue with svc procedure
		*/
		if (RD(stp->sd_wrq)->q_flag & QWANTW) {
			/* Note: no setqback here - use pri -1. */
			backenable(RD(stp->sd_wrq->q_next), -1);
		}
	} /* for */

opendone:

	/*
	 * Wake up others that are waiting for stream to be created.
	 */
	mutex_enter(&stp->sd_lock);
	stp->sd_flag &= ~STWOPEN;

	/*
	 * As a performance concern we are caching the values of
	 * q_minpsz and q_maxpsz of the module below the stream
	 * head in the stream head.
	 */
	if (vp->v_type != VFIFO) {
		mutex_enter(QLOCK(stp->sd_wrq->q_next));
		rmin = stp->sd_wrq->q_next->q_minpsz;
		rmax = stp->sd_wrq->q_next->q_maxpsz;
		mutex_exit(QLOCK(stp->sd_wrq->q_next));
		mutex_enter(QLOCK(stp->sd_wrq));
		stp->sd_qn_minpsz = rmin;
		stp->sd_qn_maxpsz = rmax;
		mutex_exit(QLOCK(stp->sd_wrq));
	}

	cv_broadcast(&stp->sd_monitor);
	mutex_exit(&stp->sd_lock);
	return (error);
}

static int strsink();
static struct qinit deadrend = {
	strsink, NULL, NULL, NULL, NULL, &strm_info, NULL
};
static struct qinit deadwend = {
	NULL, NULL, NULL, NULL, NULL, &stwm_info, NULL
};

/*
 * Close a stream.
 * This is called from closef() on the last close of an open stream.
 * Strclean() will already have removed the siglist and pollist
 * information, so all that remains is to remove all multiplexor links
 * for the stream, pop all the modules (and the driver), and free the
 * stream structure.
 */

int
strclose(vp, flag, crp)
	struct vnode *vp;
	int flag;
	cred_t *crp;
{
	register struct stdata *stp;
	register queue_t *qp;
	mblk_t *mp;
	int id;
	int rval;

#ifdef C2_AUDIT
	if (audit_active)
		audit_strclose(vp, flag, crp);
#endif

	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STRCLOSE, "strclose:%X", vp);
	ASSERT(vp->v_stream);

	stp = vp->v_stream;
	ASSERT(!(stp->sd_flag & STPLEX));
	qp = stp->sd_wrq;

	ASSERT(stp->sd_pollist.ph_list == NULL);
	ASSERT(stp->sd_sidp == NULL);
	ASSERT(stp->sd_pgidp == NULL);

	mutex_enter(&stp->sd_lock);
	stp->sd_flag |= STRCLOSE;
	mutex_exit(&stp->sd_lock);

	mutex_enter(QLOCK(qp));
	if (mp = qp->q_first) /* message "held" by strwrite */
		qp->q_first = NULL;
	mutex_exit(QLOCK(qp));

	if (mp)  {
		if (stp->sd_flag & (STRHUP|STWRERR))
			freemsg(mp);
		else
			putnext(qp, mp);
	}

	mutex_enter(&stp->sd_lock);
	stp->sd_flag &= ~(STRDERR|STWRERR);	/* help unlink succeed */
	stp->sd_rerror = 0;
	stp->sd_werror = 0;
	mutex_exit(&stp->sd_lock);
	(void) munlinkall(stp, LINKCLOSE|LINKNORMAL, crp, &rval);

	while (SAMESTR(qp)) {
		/*
		 * Holding sd_lock prevents q_next from changing in
		 * this stream.
		 */
		mutex_enter(&stp->sd_lock);
		if (!(flag & (FNDELAY|FNONBLOCK)) && (stp->sd_closetime > 0)) {
			stp->sd_flag |= (STRTIME | WSLEEP);
			id = timeout(strtime, (caddr_t)stp, stp->sd_closetime);
			/*
			 * sleep until awakened by strwsrv() or strtime()
			 */
			while (stp->sd_flag & STRTIME && qp->q_next->q_count) {
				stp->sd_flag |= WSLEEP;

				/* ensure strwsrv gets enabled */
				mutex_enter(QLOCK(qp->q_next));
				qp->q_next->q_flag |= QWANTW;
				mutex_exit(QLOCK(qp->q_next));
				if (!cv_wait_sig(&qp->q_wait, &stp->sd_lock)) {
					break;
				}
			}
			stp->sd_flag &= ~(STRTIME | WSLEEP);
			mutex_exit(&stp->sd_lock);
			untimeout(id);
		}
		else
			mutex_exit(&stp->sd_lock);

		qdetach(RD(qp->q_next), 1, flag, crp);
	}

	/* Prevent qenable from re-enabling the stream head queue */
	disable_svc(RD(qp));

	/*
	 * Remove queues from runlist, if they are enabled.
	 */
	remove_runlist(RD(qp));

	/*
	 * Wait until service procedure of each queue is
	 * run, if QINSERVICE is set.
	 */
	wait_svc(RD(qp));

	/*
	 * Now, flush both queues.
	 * Note that flushq handles M_PASSFP by using freemsg_flush instead
	 * of freemsg.
	 */
	flushq(RD(qp), FLUSHALL);
	flushq(qp, FLUSHALL);

	/*
	 * If the write queue of the stream head is pointing to a
	 * read queue, we have a twisted stream.  If the read queue
	 * is alive, convert the stream head queues into a dead end.
	 * If the read queue is dead, free the dead pair.
	 */
	if (qp->q_next && !SAMESTR(qp)) {
		if (qp->q_next->q_qinfo == &deadrend) {	/* half-closed pipe */
			freeq(qp->q_next);
			freeq(RD(qp));
		} else if (qp->q_next == RD(qp)) {	/* fifo */
			freeq(RD(qp));
		} else {				/* pipe */
			strexclusive(qp);
			qp->q_qinfo = &deadwend;
			RD(qp)->q_qinfo = &deadrend;
			strshare(qp);
			STREAM(RD(qp)) = STREAM(qp) = NULL;
		}
	} else {
		freeq(RD(qp)); /* free stream head queue pair */
	}

	mutex_enter(&vp->v_lock);
	if (stp->sd_iocblk) {
		freemsg(stp->sd_iocblk);
		stp->sd_iocblk = NULL;
	}
	stp->sd_vnode = NULL;
	vp->v_stream = NULL;
	mutex_exit(&vp->v_lock);
	mutex_enter(&stp->sd_lock);
	cv_broadcast(&stp->sd_monitor);
	mutex_exit(&stp->sd_lock);
	shfree(stp);
	return (0);
}

static int
strsink(q, bp)
	register queue_t *q;
	register mblk_t *bp;
{
	register int s;
	struct copyresp *resp;

	switch (bp->b_datap->db_type) {
	case M_FLUSH:
		if ((*bp->b_rptr & FLUSHW) && !(bp->b_flag & MSGNOLOOP)) {
			*bp->b_rptr &= ~FLUSHR;
			bp->b_flag |= MSGNOLOOP;
			qreply(q, bp);
		} else {
			freemsg(bp);
		}
		break;

	case M_COPYIN:
	case M_COPYOUT:
		if (bp->b_cont) {
			freemsg(bp->b_cont);
			bp->b_cont = NULL;
		}
		bp->b_datap->db_type = M_IOCDATA;
		resp = (struct copyresp *)bp->b_rptr;
		resp->cp_rval = (caddr_t)1;	/* failure */
		qreply(q, bp);
		break;

	case M_IOCTL:
		if (bp->b_cont) {
			freemsg(bp->b_cont);
			bp->b_cont = NULL;
		}
		bp->b_datap->db_type = M_IOCNAK;
		qreply(q, bp);
		break;

	default:
		freemsg(bp);
		break;
	}
}

/*
 * Clean up after a process when it closes a stream.  This is called
 * from closef for all closes, whereas strclose is called only for the
 * last close on a stream.  The siglist is scanned for entries for the
 * current process, and these are removed.
 */
strclean(vp)
	struct vnode *vp;
{
	register struct strevent *sep, *psep, *tsep;
	struct stdata *stp;
	int update = 0;

	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STRCLEAN, "strclean:%X", vp);
	stp = vp->v_stream;
	psep = NULL;
	mutex_enter(&stp->sd_lock);
	sep = stp->sd_siglist;
	while (sep) {
		if (sep->se_procp == ttoproc(curthread)) {
			tsep = sep->se_next;
			if (psep)
				psep->se_next = tsep;
			else
				stp->sd_siglist = tsep;
			sefree(sep);
			update = 1;
			sep = tsep;
		} else {
			psep = sep;
			sep = sep->se_next;
		}
	}
	if (update) {
		stp->sd_sigflags = 0;
		for (sep = stp->sd_siglist; sep; sep = sep->se_next)
			stp->sd_sigflags |= sep->se_events;
		update = 0;
	}
	mutex_exit(&stp->sd_lock);
}

/*
 * Read a stream according to the mode flags in sd_flag:
 *
 * (default mode)		- Byte stream, msg boundries are ignored
 * RMSGDIS (msg discard)	- Read on msg boundries and throw away
 *				any data remaining in msg
 * RMSGNODIS (msg non-discard)	- Read on msg boundries and put back
 *				any remaining data on head of read queue
 *
 * Consume readable messages on the front of the queue until
 * ttolwp(curthread)->lwp_count
 * is satisfied, the readable messages are exhausted, or a message
 * boundary is reached in a message mode.  If no data was read and
 * the stream was not opened with the NDELAY flag, block until data arrives.
 * Otherwise return the data read and update the count.
 *
 * In default mode a 0 length message signifies end-of-file and terminates
 * a read in progress.  The 0 length message is removed from the queue
 * only if it is the only message read (no data is read).
 *
 * An attempt to read an M_PROTO or M_PCPROTO message results in an
 * EBADMSG error return, unless either RDPROTDAT or RDPROTDIS are set.
 * If RDPROTDAT is set, M_PROTO and M_PCPROTO messages are read as data.
 * If RDPROTDIS is set, the M_PROTO and M_PCPROTO parts of the message
 * are unlinked from and M_DATA blocks in the message, the protos are
 * thrown away, and the data is read.
 */
/* ARGSUSED */
int
strread(vp, uiop, crp)
	struct vnode *vp;
	struct uio *uiop;
	cred_t *crp;
{
	register struct stdata *stp;
	register mblk_t *bp, *nbp;
	int n;
	int done = 0;
	int error = 0;
	char rflg;
	short mark;
	short delim;
	unsigned char pri;

	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STRREAD_ENTER, "strread:%X", vp);
	ASSERT(vp->v_stream);
	stp = vp->v_stream;

	if (error = straccess(stp, JCREAD)) {
		goto oops1;
	}
	mutex_enter(&stp->sd_lock);
	if (stp->sd_flag & (STRDERR|STPLEX)) {
		error = (stp->sd_flag & STPLEX) ? EINVAL : stp->sd_rerror;
		goto oops;
	}

	/*
	 * Loop terminates when uiop->uio_resid == 0.
	 */
	rflg = 0;
	for (;;) {
		ASSERT(MUTEX_HELD(&stp->sd_lock));
		mark = 0;
		delim = 0;
		while (!(bp = getq(RD(stp->sd_wrq)))) {
			if (stp->sd_flag & STRHUP) {
				goto oops;
			}
			if (rflg && !(stp->sd_flag & STRDELIM)) {
				goto oops;
			}

			/*
			 * if FIFO/pipe, don't sleep here. Sleep in the
			 * fifo read routine.
			 */
			if (vp->v_type == VFIFO) {
				error = ESTRPIPE;
				goto oops;
			}

			TRACE_3(TR_FAC_STREAMS_FR,
				TR_STRREAD_WAIT,
				"strread calls strwaitq:%X, %X, %X",
						vp, uiop, crp);
			if ((error = strwaitq(stp, READWAIT, uiop->uio_resid,
			    uiop->uio_fmode, &done)) || done) {
				TRACE_3(TR_FAC_STREAMS_FR,
					TR_STRREAD_DONE,
					"strread error or done:%X, %X, %X",
					vp, uiop, crp);
				if ((uiop->uio_fmode & FNDELAY) &&
				    (stp->sd_flag & OLDNDELAY) &&
				    (error == EAGAIN))
					error = 0;
				goto oops;
			} else
				TRACE_3(TR_FAC_STREAMS_FR,
					TR_STRREAD_AWAKE,
					"strread awakes:%X, %X, %X",
					vp, uiop, crp);
		}
		if (stp->sd_mark == bp) {
			if (rflg) {
				putbq(RD(stp->sd_wrq), bp);
				goto oops;
			}
			mark = 1;
			stp->sd_mark = NULL;
		}
		if ((stp->sd_flag & STRDELIM) && (bp->b_flag & MSGDELIM))
			delim = 1;
		mutex_exit(&stp->sd_lock);

		pri = bp->b_band;
		if (qready())
			runqueues();

		switch (bp->b_datap->db_type) {

		case M_DATA:
ismdata:
			if (msgdsize(bp) == 0) {
				if (mark || delim) {
					freemsg(bp);
				} else if (rflg) {

					/*
					 * If already read data put zero
					 * length message back on queue else
					 * free msg and return 0.
					 */
					bp->b_band = pri;
					putbq(RD(stp->sd_wrq), bp);
				} else {
					freemsg(bp);
				}
				error =  0;
				goto oops1;
			}

			rflg = 1;
			while (bp && uiop->uio_resid) {
				if (n = MIN(uiop->uio_resid, bp->b_wptr -
				    bp->b_rptr)) {
					ASSERT(n > 0);
					error = uiomove((char *)bp->b_rptr,
						n, UIO_READ, uiop);
				}

				if (error) {
					freemsg(bp);
					goto oops1;
				}

				bp->b_rptr += n;
				while (bp && (bp->b_rptr >= bp->b_wptr)) {
					nbp = bp;
					bp = bp->b_cont;
					freeb(nbp);
				}
			}

			/*
			 * The data may have been the leftover of a PCPROTO, so
			 * if none is left reset the STRPRI flag just in case.
			 */
			mutex_enter(&stp->sd_lock);
			if (bp) {
				/*
				 * Have remaining data in message.
				 * Free msg if in discard mode.
				 */
				if (stp->sd_flag & RMSGDIS) {
					freemsg(bp);
					stp->sd_flag &= ~STRPRI;
				} else {
					bp->b_band = pri;
					if (mark && !stp->sd_mark) {
						stp->sd_mark = bp;
						bp->b_flag |= MSGMARK;
					}
					if (delim)
						bp->b_flag |= MSGDELIM;
					putbq(RD(stp->sd_wrq), bp);
				}
			} else {
				stp->sd_flag &= ~STRPRI;
			}
			mutex_exit(&stp->sd_lock);

			/*
			 * Check for signal messages at the front of the read
			 * queue and generate the signal(s) if appropriate.
			 * The only signal that can be on queue is M_SIG at
			 * this point.
			 */
			while (((bp = RD(stp->sd_wrq)->q_first)) &&
				(bp->b_datap->db_type == M_SIG)) {
					bp = getq(RD(stp->sd_wrq));
					strsignal(stp, *bp->b_rptr,
							(long)bp->b_band);
					freemsg(bp);
					if (qready()) {
						runqueues();
					}
			}

			if ((uiop->uio_resid == 0) || mark || delim ||
			    (stp->sd_flag & (RMSGDIS|RMSGNODIS))) {
				goto oops1;
			}
			mutex_enter(&stp->sd_lock);
			continue;

		case M_SIG:
			strsignal(stp, *bp->b_rptr, (long)bp->b_band);
			freemsg(bp);
			mutex_enter(&stp->sd_lock);
			continue;

		case M_PROTO:
		case M_PCPROTO:
			/*
			 * Only data messages are readable.
			 * Any others generate an error, unless
			 * RDPROTDIS or RDPROTDAT is set.
			 */
			if (stp->sd_flag & RDPROTDAT) {
				for (nbp = bp; nbp; nbp = bp->b_next) {
				    if ((bp->b_datap->db_type == M_PROTO) ||
					(bp->b_datap->db_type == M_PCPROTO))
					nbp->b_datap->db_type = M_DATA;
				    else
					break;
				}
				mutex_enter(&stp->sd_lock);
				stp->sd_flag &= ~STRPRI;
				mutex_exit(&stp->sd_lock);
				goto ismdata;
			} else if (stp->sd_flag & RDPROTDIS) {
				while (bp &&
				    ((bp->b_datap->db_type == M_PROTO) ||
				    (bp->b_datap->db_type == M_PCPROTO))) {
					nbp = unlinkb(bp);
					freeb(bp);
					bp = nbp;
				}
				mutex_enter(&stp->sd_lock);
				stp->sd_flag &= ~STRPRI;
				mutex_exit(&stp->sd_lock);
				if (bp) {
					bp->b_band = pri;
					goto ismdata;
				} else {
					break;
				}
			}
			/* fall thru */

		case M_PASSFP:
			if ((bp->b_datap->db_type == M_PASSFP) &&
			    (stp->sd_flag & RDPROTDIS)) {
				file_t *fp =
				    ((struct strrecvfd *)bp->b_rptr)->f.fp;

				mutex_enter(&fp->f_tlock);
				fp->f_refcnt++;
				mutex_exit(&fp->f_tlock);
				ASSERT(fp->f_refcnt >= 1);
				closef(fp);
				freemsg(bp);
				break;
			}
			putbq(RD(stp->sd_wrq), bp);
			error = EBADMSG;
			goto oops1;

		default:
			/*
			 * Garbage on stream head read queue.
			 */
			cmn_err(CE_WARN, "bad %x found at stream head\n",
				bp->b_datap->db_type);
			freemsg(bp);
			goto oops1;
		}
		mutex_enter(&stp->sd_lock);
	}
oops:
	mutex_exit(&stp->sd_lock);
oops1:
	return (error);
}

/*
 * Stream read put procedure.  Called from downstream driver/module
 * with messages for the stream head.  Data, protocol, and in-stream
 * signal messages are placed on the queue, others are handled directly.
 */

strrput(q, bp)
	register queue_t *q;
	register mblk_t *bp;
{
	register struct stdata *stp;
	register struct iocblk *iocbp;
	struct stroptions *sop;
	struct copyreq *reqp;
	struct copyresp *resp;
	unsigned char bpri;
	qband_t *qbp;

	stp = (struct stdata *)q->q_ptr;

	ASSERT(!(stp->sd_flag & STPLEX));
	ASSERT(qclaimed(q));
	TRACE_3(TR_FAC_STREAMS_FR,
		TR_STRRPUT_ENTER,
		"strrput called with message type:q %X bp %X type %X",
		q, bp, bp->b_datap->db_type);

	switch (bp->b_datap->db_type) {

	case M_DATA:
	case M_PROTO:
	case M_PCPROTO:
	case M_PASSFP:
		mutex_enter(&stp->sd_lock);
		if (bp->b_datap->db_type == M_PCPROTO) {
			/*
			 * Only one priority protocol message is allowed at the
			 * stream head at a time.
			 */
			if (stp->sd_flag & STRPRI) {
				TRACE_0(TR_FAC_STREAMS_FR,
					TR_STRRPUT_PROTERR,
					"M_PCPROTO already at head");
				freemsg(bp);
				mutex_exit(&stp->sd_lock);
				return;
			}
		}

		/*
		 * Marking doesn't work well when messages
		 * are marked in more than one band.  We only
		 * remember the last message received, even if
		 * it is placed on the queue ahead of other
		 * marked messages.
		 */
		if (bp->b_flag & MSGMARK)
			stp->sd_mark = bp;

		/*
		 * Wake sleeping read/getmsg
		 */
		putq(q, bp);
		if (stp->sd_flag & RSLEEP) {
			stp->sd_flag &= ~RSLEEP;
			cv_broadcast(&q->q_wait);
		}

		if (bp->b_datap->db_type == M_PCPROTO) {
			stp->sd_flag |= STRPRI;
			if (stp->sd_sigflags & S_HIPRI)
				strsendsig(stp->sd_siglist, S_HIPRI, 0L);
		} else if (q->q_first == bp) {
			if (stp->sd_sigflags & S_INPUT)
				strsendsig(stp->sd_siglist, S_INPUT,
				    (long)bp->b_band);
			if (bp->b_band == 0) {
			    if (stp->sd_sigflags & S_RDNORM)
				    strsendsig(stp->sd_siglist, S_RDNORM, 0L);
			} else {
			    if (stp->sd_sigflags & S_RDBAND)
				    strsendsig(stp->sd_siglist, S_RDBAND,
					(long)bp->b_band);
			}
		}
		mutex_exit(&stp->sd_lock);
		if (bp->b_datap->db_type == M_PCPROTO) {
			pollwakeup(&stp->sd_pollist, POLLPRI);
		} else if (q->q_first == bp) {
			pollwakeup(&stp->sd_pollist, POLLIN);
			if (bp->b_band == 0) {
				pollwakeup(&stp->sd_pollist, POLLRDNORM);
			} else {
				pollwakeup(&stp->sd_pollist, POLLRDBAND);
			}
		}
		return;


	case M_ERROR:
		/*
		 * An error has occured downstream, the errno is in the first
		 * bytes of the message.
		 */
		if ((bp->b_wptr - bp->b_rptr) == 2) {	/* New flavor */
			unsigned char rw = 0;

			mutex_enter(&stp->sd_lock);
			if (*bp->b_rptr != NOERROR) {	/* read error */
				if (*bp->b_rptr != 0) {
					stp->sd_flag |= STRDERR;
					rw |= FLUSHR;
				} else {
					stp->sd_flag &= ~STRDERR;
				}
				stp->sd_rerror = *bp->b_rptr;
			}
			bp->b_rptr++;
			if (*bp->b_rptr != NOERROR) {	/* write error */
				if (*bp->b_rptr != 0) {
					stp->sd_flag |= STWRERR;
					rw |= FLUSHW;
				} else {
					stp->sd_flag &= ~STWRERR;
				}
				stp->sd_werror = *bp->b_rptr;
			}
			if (rw) {
				TRACE_2(TR_FAC_STREAMS_FR,
					TR_STRRPUT_WAKE,
					"strrput cv_broadcast:q %X, bp %X",
					q, bp);
				cv_broadcast(&q->q_wait); /* readers */
				cv_broadcast(&WR(q)->q_wait); /* writers */
				cv_broadcast(&stp->sd_monitor); /* ioctllers */

				if (stp->sd_sigflags & S_ERROR)
					strsendsig(stp->sd_siglist, S_ERROR,
					    ((rw & FLUSHR) ?
					    (long)stp->sd_rerror :
					    (long)stp->sd_werror));
				mutex_exit(&stp->sd_lock);
				pollwakeup(&stp->sd_pollist, POLLERR);

				bp->b_datap->db_type = M_FLUSH;
				*bp->b_rptr = rw;
				bp->b_wptr = bp->b_rptr + 1;
				qreply(q, bp);
				return;
			} else
				mutex_exit(&stp->sd_lock);
		} else if (*bp->b_rptr != 0) {		/* Old flavor */
			mutex_enter(&stp->sd_lock);
			stp->sd_flag |= (STRDERR|STWRERR);
			stp->sd_rerror = *bp->b_rptr;
			stp->sd_werror = *bp->b_rptr;
			TRACE_2(TR_FAC_STREAMS_FR,
				TR_STRRPUT_WAKE2,
				"strrput wakeup #2:q %X, bp %X", q, bp);
			cv_broadcast(&q->q_wait); /* the readers */
			cv_broadcast(&WR(q)->q_wait); /* the writers */
			cv_broadcast(&stp->sd_monitor); /* the ioctllers */

			if (stp->sd_sigflags & S_ERROR)
				strsendsig(stp->sd_siglist, S_ERROR,
				    (stp->sd_werror ? (long)stp->sd_werror :
				    (long)stp->sd_rerror));
			mutex_exit(&stp->sd_lock);
			pollwakeup(&stp->sd_pollist, POLLERR);

			bp->b_datap->db_type = M_FLUSH;
			*bp->b_rptr = FLUSHRW;
			qreply(q, bp);
			return;
		}
		freemsg(bp);
		return;

	case M_HANGUP:

		freemsg(bp);
		mutex_enter(&stp->sd_lock);
		stp->sd_werror = ENXIO;
		stp->sd_flag |= STRHUP;

		/*
		 * send signal if controlling tty
		 */

		if (stp->sd_sidp) {
			prsignal(stp->sd_sidp, SIGHUP);
			if (stp->sd_sidp != stp->sd_pgidp)
				pgsignal(stp->sd_pgidp, SIGTSTP);
		}

		/*
		 * wake up read, write, and exception pollers and
		 * reset wakeup mechanism.
		 */
		cv_broadcast(&q->q_wait);	/* the readers */
		cv_broadcast(&WR(q)->q_wait);	/* the writers */
		cv_broadcast(&stp->sd_monitor);	/* the ioctllers */
		mutex_exit(&stp->sd_lock);
		strhup(stp);
		return;

	case M_UNHANGUP:
		freemsg(bp);
		mutex_enter(&stp->sd_lock);
		stp->sd_werror = 0;
		stp->sd_flag &= ~STRHUP;
		mutex_exit(&stp->sd_lock);
		return;

	case M_SIG:
		/*
		 * Someone downstream wants to post a signal.  The
		 * signal to post is contained in the first byte of the
		 * message.  If the message would go on the front of
		 * the queue, send a signal to the process group
		 * (if not SIGPOLL) or to the siglist processes
		 * (SIGPOLL).  If something is already on the queue,
		 * OR if we are delivering a delayed suspend (*sigh*
		 * another "tty" hack) and there's no one sleeping already,
		 * just enqueue the message.
		 */
		mutex_enter(&stp->sd_lock);
		if (q->q_first || (*bp->b_rptr == SIGTSTP &&
		    !(stp->sd_flag & RSLEEP))) {
			putq(q, bp);
			mutex_exit(&stp->sd_lock);
			return;
		}
		mutex_exit(&stp->sd_lock);
		/* flow through */

	case M_PCSIG:
		/*
		 * Don't enqueue, just post the signal.
		 */
		strsignal(stp, *bp->b_rptr, 0L);
		freemsg(bp);
		return;

	case M_FLUSH:
		/*
		 * Flush queues.  The indication of which queues to flush
		 * is in the first byte of the message.  If the read queue
		 * is specified, then flush it.  If FLUSHBAND is set, just
		 * flush the band specified by the second byte of the message.
		 *
		 * Note that flushq/flushband handles M_PASSFP by using
		 * freemsg_flush instead of freemsg.
		 */

		if (*bp->b_rptr & FLUSHR) {
			if (*bp->b_rptr & FLUSHBAND) {
				ASSERT((bp->b_wptr - bp->b_rptr) >= 2);
				flushband(q, *(bp->b_rptr + 1), FLUSHALL);
			} else
				flushq(q, FLUSHALL);
		}
		if ((*bp->b_rptr & FLUSHW) && !(bp->b_flag & MSGNOLOOP)) {
			*bp->b_rptr &= ~FLUSHR;
			bp->b_flag |= MSGNOLOOP;
			qreply(q, bp);
			return;
		}
		freemsg(bp);
		return;

	case M_IOCACK:
	case M_IOCNAK:
		iocbp = (struct iocblk *)bp->b_rptr;
		/*
		 * If not waiting for ACK or NAK then just free msg.
		 * If already have ACK or NAK for user then just free msg.
		 * If incorrect id sequence number then just free msg.
		 */
		mutex_enter(&stp->sd_lock);
		if ((stp->sd_flag & IOCWAIT) == 0 || stp->sd_iocblk ||
		    (stp->sd_iocid != iocbp->ioc_id)) {
			freemsg(bp);
			mutex_exit(&stp->sd_lock);
			return;
		}

		/*
		 * Assign ACK or NAK to user and wake up.
		 */
		stp->sd_iocblk = bp;
		cv_broadcast(&stp->sd_monitor);
		mutex_exit(&stp->sd_lock);
		return;

	case M_COPYIN:
	case M_COPYOUT:
		reqp = (struct copyreq *)bp->b_rptr;

		/*
		 * If not waiting for ACK or NAK then just fail request.
		 * If already have ACK, NAK, or copy request, then just
		 * fail request.
		 * If incorrect id sequence number then just fail request.
		 */
		mutex_enter(&stp->sd_lock);
		if ((stp->sd_flag & IOCWAIT) == 0 || stp->sd_iocblk ||
		    (stp->sd_iocid != reqp->cq_id)) {
			if (bp->b_cont) {
				freemsg(bp->b_cont);
				bp->b_cont = NULL;
			}
			bp->b_datap->db_type = M_IOCDATA;
			resp = (struct copyresp *)bp->b_rptr;
			resp->cp_rval = (caddr_t)1;	/* failure */
			mutex_exit(&stp->sd_lock);
			putnext(stp->sd_wrq, bp);
			if (qready())
				runqueues();
			return;
		}

		/*
		 * Assign copy request to user and wake up.
		 */
		stp->sd_iocblk = bp;
		cv_broadcast(&stp->sd_monitor);
		mutex_exit(&stp->sd_lock);
		return;

	case M_SETOPTS:
		/*
		 * Set stream head options (read option, write offset,
		 * min/max packet size, and/or high/low water marks for
		 * the read side only).
		 */

		bpri = 0;
		ASSERT((bp->b_wptr - bp->b_rptr) == sizeof (struct stroptions));
		sop = (struct stroptions *)bp->b_rptr;
		mutex_enter(&stp->sd_lock);
		if (sop->so_flags & SO_READOPT) {
			switch (sop->so_readopt & RMODEMASK) {
			case RNORM:
				stp->sd_flag &= ~(RMSGDIS | RMSGNODIS);
				break;

			case RMSGD:
				stp->sd_flag = ((stp->sd_flag & ~RMSGNODIS) |
				    RMSGDIS);
				break;

			case RMSGN:
				stp->sd_flag = ((stp->sd_flag & ~RMSGDIS) |
				    RMSGNODIS);
				break;
			}
			switch (sop->so_readopt & RPROTMASK) {
			case RPROTNORM:
				stp->sd_flag &= ~(RDPROTDAT | RDPROTDIS);
				break;

			case RPROTDAT:
				stp->sd_flag = ((stp->sd_flag & ~RDPROTDIS) |
				    RDPROTDAT);
				break;

			case RPROTDIS:
				stp->sd_flag = ((stp->sd_flag & ~RDPROTDAT) |
				    RDPROTDIS);
				break;
			}
		}

		if (sop->so_flags & SO_WROFF)
			stp->sd_wroff = sop->so_wroff;
		if (sop->so_flags & SO_MINPSZ)
			q->q_minpsz = sop->so_minpsz;
		if (sop->so_flags & SO_MAXPSZ)
			q->q_maxpsz = sop->so_maxpsz;
		if (sop->so_flags & SO_HIWAT) {
		    if (sop->so_flags & SO_BAND) {
			if (strqset(q, QHIWAT, sop->so_band, sop->so_hiwat))
				cmn_err(CE_WARN,
				    "strrput: could not allocate qband\n");
			else
				bpri = sop->so_band;
		    } else {
			q->q_hiwat = sop->so_hiwat;
		    }
		}
		if (sop->so_flags & SO_LOWAT) {
		    if (sop->so_flags & SO_BAND) {
			if (strqset(q, QLOWAT, sop->so_band, sop->so_lowat))
				cmn_err(CE_WARN,
				    "strrput: could not allocate qband\n");
			else
				bpri = sop->so_band;
		    } else {
			q->q_lowat = sop->so_lowat;
		    }
		}
		if (sop->so_flags & SO_MREADON)
			stp->sd_flag |= SNDMREAD;
		if (sop->so_flags & SO_MREADOFF)
			stp->sd_flag &= ~SNDMREAD;
		if (sop->so_flags & SO_NDELON)
			stp->sd_flag |= OLDNDELAY;
		if (sop->so_flags & SO_NDELOFF)
			stp->sd_flag &= ~OLDNDELAY;
		if (sop->so_flags & SO_ISTTY)
			stp->sd_flag |= STRISTTY;
		if (sop->so_flags & SO_ISNTTY)
			stp->sd_flag &= ~STRISTTY;
		if (sop->so_flags & SO_TOSTOP)
			stp->sd_flag |= STRTOSTOP;
		if (sop->so_flags & SO_TONSTOP)
			stp->sd_flag &= ~STRTOSTOP;
		if (sop->so_flags & SO_DELIM)
			stp->sd_flag |= STRDELIM;
		if (sop->so_flags & SO_NODELIM)
			stp->sd_flag &= ~STRDELIM;
		if (sop->so_flags & SO_STRHOLD)
			stp->sd_flag |= STRHOLD;

		freemsg(bp);

		mutex_enter(QLOCK(q));
		if (bpri == 0) {
			if ((q->q_count <= q->q_lowat) &&
			    (q->q_flag & QWANTW)) {

				q->q_flag &= ~QWANTW;
				mutex_exit(QLOCK(q));

				backenable(q, bpri);
			} else
				mutex_exit(QLOCK(q));
		} else {
			unsigned char i;

			ASSERT(MUTEX_HELD(QLOCK(q)) || panicstr);
			qbp = q->q_bandp;
			for (i = 1; i < bpri; i++)
				qbp = qbp->qb_next;
			if ((qbp->qb_count <= qbp->qb_lowat) &&
			    (qbp->qb_flag & QB_WANTW)) {
				qbp->qb_flag &= ~QB_WANTW;
				mutex_exit(QLOCK(q));

				backenable(q, bpri);
			} else
				mutex_exit(QLOCK(q));
		}
		ASSERT(!MUTEX_HELD(QLOCK(q)) || panicstr);
		mutex_exit(&stp->sd_lock);

		return;

	/*
	 * The following set of cases deal with situations where two stream
	 * heads are connected to each other (twisted streams).  These messages
	 * have no meaning at the stream head.
	 */
	case M_BREAK:
	case M_CTL:
	case M_DELAY:
	case M_START:
	case M_STOP:
	case M_IOCDATA:
	case M_STARTI:
	case M_STOPI:
		freemsg(bp);
		return;

	case M_IOCTL:
		/*
		 * Always NAK this condition
		 * (makes no sense)
		 */
		bp->b_datap->db_type = M_IOCNAK;
		qreply(q, bp);
		return;

	default:
		ASSERT(0);
		freemsg(bp);
		return;
	}
}

/*
 * Write attempts to break the write request into messages conforming
 * with the minimum and maximum packet sizes set downstream.
 *
 * Write will not block if downstream queue is full and
 * O_NDELAY is set, otherwise it will block waiting for the queue to get room.
 *
 * A write of zero bytes gets packaged into a zero length message and sent
 * downstream like any other message.
 *
 * If buffers of the requested sizes are not available, the write will
 * sleep until the buffers become available.
 *
 * Write (if specified) will supply a write offset in a message if it
 * makes sense. This can be specified by downstream modules as part of
 * a M_SETOPTS message.  Write will not supply the write offset if it
 * cannot supply any data in a buffer.  In other words, write will never
 * send down an empty packet due to a write offset.
 */
int
strwrite(vp, uiop, crp)
	struct vnode *vp;
	struct uio *uiop;
	cred_t *crp;
{
	register struct stdata *stp;
	register struct queue *wqp;
	register mblk_t *mp;
	long rmin, rmax;
	long iosize;
	char waitflag;
	int tempmode;
	int done = 0;
	int error = 0;
	int strmakemsg();

	ASSERT(vp->v_stream);
	stp = vp->v_stream;

	if (error = straccess(stp, JCWRITE))
		return (error);
	if (stp->sd_flag & STPLEX)
		return (EINVAL);
	if (stp->sd_flag & (STWRERR|STRHUP)) {
		if (stp->sd_flag & STRSIGPIPE)
			tsignal(curthread, SIGPIPE);

		/*
		 * this is for POSIX compatibility
		 */
		return ((stp->sd_flag & STRHUP) ? EIO : stp->sd_werror);
	}

	/*
	 * firewall - don't use too much memory
	 */

	if (strthresh && (Strcount > strthresh) && !suser(crp))
		return (ENOSR);

	wqp = stp->sd_wrq;

	/* get these values from them cached in the stream head */
	ASSERT (stp->sd_qn_maxpsz != (INFPSZ - 1));	/* Initialized ? */
	mutex_enter(QLOCK(wqp));
	rmin = stp->sd_qn_minpsz;
	rmax = stp->sd_qn_maxpsz;
	mutex_exit(QLOCK(wqp));

	/*
	 * Check the min/max packet size constraints.  If min packet size
	 * is non-zero, the write cannot be split into multiple messages
	 * and still guarantee the size constraints.
	 */
	TRACE_1(TR_FAC_STREAMS_FR, TR_STRWRITE_IN, "strwrite in:q %X", wqp);

	ASSERT((rmax >= 0) || (rmax == INFPSZ));
	if (rmax == 0) {
		return (0);
	}
	if (strmsgsz != 0) {
		if (rmax == INFPSZ)
			rmax = strmsgsz;
		else  {
			if (vp->v_type == VFIFO)
				rmax = MIN(PIPE_BUF, rmax);
			else	rmax = MIN(strmsgsz, rmax);
		}
	}
	if (rmin > 0) {
		if (uiop->uio_resid < rmin) {
			TRACE_3(TR_FAC_STREAMS_FR, TR_STRWRITE_OUT,
				"strwrite out:q %X out %d error %d",
				wqp, 0, ERANGE);
			return (ERANGE);
		}
		if ((rmax != INFPSZ) && (uiop->uio_resid > rmax)) {
			TRACE_3(TR_FAC_STREAMS_FR, TR_STRWRITE_OUT,
				"strwrite out:q %X out %d error %d",
				wqp, 1, ERANGE);
			return (ERANGE);
		}
	}

	/*
	 * Do until count satisfied or error.
	 */
	waitflag = WRITEWAIT;
	if (stp->sd_flag & OLDNDELAY)
		tempmode = uiop->uio_fmode & ~FNDELAY;
	else
		tempmode = uiop->uio_fmode;

	do {
		register int size = uiop->uio_resid;
		mblk_t *amp;	/* auto */

		mutex_enter(&stp->sd_lock);
		while (!canputnext(wqp)) {

			/*
			 * if FIFO/pipe, don't sleep here. Sleep in the
			 * fifo write routine.
			 */
			TRACE_1(TR_FAC_STREAMS_FR, TR_STRWRITE_WAIT,
				"strwrite wait:q %X wait", wqp);
			if (vp->v_type == VFIFO) {
				error = ESTRPIPE;
				mutex_exit(&stp->sd_lock);
				goto out;
			}
			if ((error = strwaitq(stp, waitflag, (off_t)0,
			    tempmode, &done)) || done) {
				mutex_exit(&stp->sd_lock);
				goto out;
			}
			TRACE_1(TR_FAC_STREAMS_FR, TR_STRWRITE_WAKE,
				"strwrite wake:q %X awakes", wqp);
		}
		mutex_exit(&stp->sd_lock);

		/*
		 * Determine the size of the next message to be
		 * packaged.  May have to break write into several
		 * messages based on max packet size.
		 */
		if (rmax == INFPSZ)
			iosize = uiop->uio_resid;
		else	iosize = MIN(uiop->uio_resid, rmax);

		if ((error = strmakemsg((struct strbuf *)NULL,
		    iosize, uiop, stp, (long)0, &amp)) || !amp) {
			goto out;
		}
		mp = amp;

		/*
		 * Put block downstream.
		 */
		if ((uiop->uio_resid == 0) && (stp->sd_flag & STRDELIM))
			mp->b_flag |= MSGDELIM;
		TRACE_2(TR_FAC_STREAMS_FR, TR_STRWRITE_PUT,
			"strwrite put:put %X to q %X", wqp, mp);
		putnext(wqp, mp);
		waitflag |= NOINTR;
		if (qready())
			runqueues();
		TRACE_2(TR_FAC_STREAMS_FR, TR_STRWRITE_RESID,
			"strwrite resid:q %X resid %d", wqp, uiop->uio_resid);
	} while (uiop->uio_resid);

out:
	TRACE_3(TR_FAC_STREAMS_FR, TR_STRWRITE_OUT,
		"strwrite out:q %X out %d error %d", wqp, 2, error);
	return (error);
}

/*
 * Stream head write service routine.
 * Its job is to wake up any sleeping writers when a queue
 * downstream needs data (part of the flow control in putq and getq).
 * It also must wake anyone sleeping on a poll().
 * For stream head right below mux module, it must also invoke put procedure
 * of next downstream module.
 */

strwsrv(q)
	register queue_t *q;
{
	register struct stdata *stp;
	register queue_t *tq;
	register qband_t *qbp;
	register int i;
	qband_t *myqbp;
	int isevent;
	unsigned char	qbf[NBAND];	/* band flushing backenable flags */
	queue_t	*mate = NULL;

	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STRWSRV, "strwsrv:q %X", q);
	stp = (struct stdata *)q->q_ptr;
	ASSERT(qclaimed(q));
	mutex_enter(&stp->sd_lock);
	ASSERT(!(stp->sd_flag & STPLEX));

	if (stp->sd_flag & WSLEEP) {
		stp->sd_flag &= ~WSLEEP;
		cv_broadcast(&q->q_wait);
	}
	mutex_exit(&stp->sd_lock);

	if ((tq = q->q_next) == NULL) {

		/*
		 * The other end of a stream pipe went away.
		 */
		return;
	}
	while (tq->q_next && !tq->q_qinfo->qi_srvp) {
		if (mate == NULL && STREAM(tq) != stp) {
			claimq(tq);
			mate = tq;
		}
		tq = tq->q_next;
	}

	if ((q->q_flag & QBACK)) {
		if ((tq->q_flag & QFULL)) {
			mutex_enter(QLOCK(tq));
			if (!(tq->q_flag & QFULL)) {
				mutex_exit(QLOCK(tq));
				goto wakeup;
			}
			/*
			 * The queue must have become full again. Set QWANTW
			 * again so strwsrv will be back enabled when
			 * the queue becomes non-full next time.
			 */
			tq->q_flag |= QWANTW;
			mutex_exit(QLOCK(tq));
		} else {
		wakeup:
			mutex_enter(&stp->sd_lock);
			if (stp->sd_sigflags & S_WRNORM)
				strsendsig(stp->sd_siglist, S_WRNORM, 0L);
			mutex_exit(&stp->sd_lock);
			pollwakeup(&stp->sd_pollist, POLLWRNORM);
		}
	}

	isevent = 0;
	i = 1;
	bzero((caddr_t)qbf, NBAND);
	mutex_enter(QLOCK(tq));
	if (myqbp = q->q_bandp)
		for (qbp = tq->q_bandp; qbp; qbp = qbp->qb_next) {
			ASSERT(myqbp);
			if ((myqbp->qb_flag & QB_BACK)) {
				if (qbp->qb_flag & QB_FULL) {
					/*
					 * The band must have become full again.
					 * Set QB_WANTW again so strwsrv will
					 * be back enabled when the band becomes
					 * non-full next time.
					 */
					qbp->qb_flag |= QB_WANTW;
				} else {
					isevent = 1;
					qbf[i] = 1;
				}
			}
			myqbp = myqbp->qb_next;
			i++;
		}
	mutex_exit(QLOCK(tq));

	if (isevent) {
	    for (i = tq->q_nband; i; i--) {
		if (qbf[i]) {
			mutex_enter(&stp->sd_lock);
			if (stp->sd_sigflags & S_WRBAND)
				strsendsig(stp->sd_siglist, S_WRBAND, (long)i);
			mutex_exit(&stp->sd_lock);
			pollwakeup(&stp->sd_pollist, POLLWRBAND);
		}
	    }
	}
	if (mate)
		releaseq(mate);
}


/*
 * XXX - The kbd and ms ioctls have been
 * hardcoded in the stream head.  This should
 * be fixed later on.
 */
#define	FORNOW
#ifdef FORNOW
#include <sys/kbio.h>
#include <sys/msio.h>
#include <sys/tty.h>
#include <sys/ptyvar.h>
#include <sys/vuid_event.h>
#endif
#ifdef LOCKNEST
#include <sys/fs/fifonode.h>
#endif

/*
 * ioctl for streams
 */
int
strioctl(vp, cmd, arg, flag, copyflag, crp, rvalp)
	struct vnode *vp;
	int cmd;
	int arg;
	int flag;
	int copyflag;
	cred_t *crp;
	int *rvalp;
{
	register struct stdata *stp;
	struct strioctl strioc;
	struct uio uio;
	struct iovec iov;
	enum jcaccess access;
	mblk_t *mp;
	int error = 0;
	int done = 0;
	char *fmt = NULL;
	long	rmin, rmax;

	ASSERT(vp->v_stream);
	ASSERT(copyflag == U_TO_K || copyflag == K_TO_K);
	stp = vp->v_stream;
	TRACE_3(TR_FAC_STREAMS_FR,
		TR_IOCTL_ENTER,
		"strioctl:stp %X cmd %X arg %X", stp, cmd, arg);

#ifdef C2_AUDIT
	if (audit_active)
		audit_strioctl(vp, cmd, arg, flag, copyflag, crp, rvalp);
#endif

	/*
	 *  if a message is being "held" awaiting possible consolidation,
	 *  send it downstream before processing ioctl.
	 */
	{
		register queue_t *q = stp->sd_wrq;

		delayed_write(q);
	}

	switch (cmd) {
	case I_RECVFD:
	case I_E_RECVFD:
		access = JCREAD;
		break;

	case I_FDINSERT:
	case I_SENDFD:
	case TIOCSTI:
		access = JCWRITE;
		break;

	case TCGETA:
	case TCGETS:
	case TIOCGETP:
	case TIOCGPGRP:
	case JWINSIZE:
	case TIOCGSID:
	case TIOCMGET:
	case LDGETT:
	case TIOCGETC:
	case TIOCLGET:
	case TIOCGLTC:
	case TIOCGETD:
	case TIOCGWINSZ:
	case LDGMAP:
	case I_CANPUT:
	case I_NREAD:
	case FIONREAD:
	case FIORDCHK:
	case I_FIND:
	case I_LOOK:
	case I_GRDOPT:
	case I_GETEV:
	case I_GETSIG:
	case I_PEEK:
	case I_GWROPT:
	case I_LIST:
	case I_CKBAND:
	case I_GETBAND:
	case I_GETCLTIME:
		access = JCGETP;
		break;

	/* We should never see these here, should be handled by iwscn */
	case SRIOCSREDIR:
	case SRIOCISREDIR:
		return (EINVAL);

	default:
		access = JCSETP;
		break;
	}


	if (error = straccess(stp, access))
		return (error);
	mutex_enter(&stp->sd_lock);

	switch (cmd) {
	case I_RECVFD:
	case I_E_RECVFD:
		if (stp->sd_flag & (STRDERR|STPLEX)) {
			error = (stp->sd_flag & STPLEX) ? EINVAL :
							stp->sd_rerror;
			mutex_exit(&stp->sd_lock);
			return (error);
		}
		break;

	default:
		if (stp->sd_flag & (STRDERR|STWRERR|STPLEX)) {
			error = (stp->sd_flag & STPLEX) ? EINVAL :
			    (stp->sd_werror ? stp->sd_werror : stp->sd_rerror);
			mutex_exit(&stp->sd_lock);
			return (error);
		}
	}

	mutex_exit(&stp->sd_lock);

	switch (cmd) {

	default:
		if (((cmd & IOCTYPE) == LDIOC) ||
		    ((cmd & IOCTYPE) == tIOC) ||
#ifndef FORNOW
		    ((cmd & IOCTYPE) == TIOC)) {
#else
		    ((cmd & IOCTYPE) == TIOC) ||
		    ((cmd & IOCTYPE) == KIOC) ||
		    ((cmd & IOCTYPE) == MSIOC) ||
		    ((cmd & IOCTYPE) == VUIOC)) {
#endif

			/*
			 * The ioctl is a tty ioctl - set up strioc buffer
			 * and call strdoioctl() to do the work.
			 */
			if (stp->sd_flag & STRHUP)
				return (ENXIO);
			strioc.ic_cmd = cmd;
			strioc.ic_timout = INFTIM;

			switch (cmd) {
#ifdef FORNOW
			case TIOCLBIS:  /* ttcompat */
			case TIOCLBIC:  /* ttcompat */
			case TIOCLSET:  /* ttcompat */
				strioc.ic_len = TRANSPARENT;
				strioc.ic_dp = (char *)&arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, STRINT, crp, rvalp));
#endif

			case TCXONC:
			case TCSBRK:
			case TCFLSH:
			case TCDSET:
				strioc.ic_len = sizeof (int);
				strioc.ic_dp = (char *)&arg;
				return (strdoioctl(stp, &strioc, NULL, K_TO_K,
					STRINT, crp, rvalp));

			case TCSETA:
			case TCSETAW:
			case TCSETAF:
				strioc.ic_len = sizeof (struct termio);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, STRTERMIO, crp, rvalp));

			case TCSETS:
			case TCSETSW:
			case TCSETSF:
				strioc.ic_len = sizeof (struct termios);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, STRTERMIOS, crp, rvalp));

			case LDSETT:
				strioc.ic_len = sizeof (struct termcb);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, STRTERMCB, crp, rvalp));

			case TIOCSETP:
				strioc.ic_len = sizeof (struct sgttyb);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, STRSGTTYB, crp, rvalp));

			case TIOCSTI:
				if (crp->cr_uid) {
					if ((flag & FREAD) == 0)
						return (EPERM);
					if (stp->sd_sidp !=
					    ttoproc(curthread)->p_sessp->s_sidp)
						return (EACCES);
				}
				strioc.ic_len = sizeof (char);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, "c", crp, rvalp));
#ifdef FORNOW
			case TIOCLGET:  /* ttcompat */
				strioc.ic_len = TRANSPARENT;
				strioc.ic_dp = (char *)&arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, STRINT, crp, rvalp));
#endif


			case TCGETA:
				fmt = STRTERMIO;

			case TCGETS:
				if (fmt == NULL)
					fmt = STRTERMIOS;

			case LDGETT:
				if (fmt == NULL)
					fmt = STRTERMCB;

			case TIOCGETP:
				if (fmt == NULL)
					fmt = STRSGTTYB;
				strioc.ic_len = 0;
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, fmt, crp, rvalp));

#ifdef FORNOW
			/*
			 * XXX - The kbd and ms ioctls have been
			 * hardcoded in the stream head.  This should
			 * be fixed later on.
			 */
			case TIOCSWINSZ:
				strioc.ic_len = sizeof (struct winsize);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case TIOCSSIZE:
				strioc.ic_len = sizeof (struct ttysize);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case TIOCSSOFTCAR:
			case KIOCTRANS:
			case KIOCTRANSABLE:
			case KIOCCMD:
			case KIOCSDIRECT:
			case KIOCSCOMPAT:
			case VUIDSFORMAT:
				strioc.ic_len = sizeof (int);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case KIOCSETKEY:
			case KIOCGETKEY:
				strioc.ic_len = sizeof (struct kiockey);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case KIOCSKEY:
			case KIOCGKEY:
				strioc.ic_len = sizeof (struct kiockeymap);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case KIOCSLED:
				strioc.ic_len = sizeof (char);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case MSIOSETPARMS:
				strioc.ic_len = sizeof (Ms_parms);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case VUIDSADDR:
			case VUIDGADDR:
				strioc.ic_len = sizeof (struct vuid_addr_probe);
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
					copyflag, (char *) NULL, crp, rvalp));

			case TIOCGSOFTCAR:
			case TIOCGWINSZ:
			case TIOCGSIZE:
			case KIOCGTRANS:
			case KIOCGTRANSABLE:
			case KIOCTYPE:
			case KIOCGDIRECT:
			case KIOCGCOMPAT:
			case KIOCLAYOUT:
			case KIOCGLED:
			case MSIOGETPARMS:
			case VUIDGFORMAT:
				strioc.ic_len = 0;
				strioc.ic_dp = (char *)arg;
				return (strdoioctl(stp, &strioc, NULL,
				copyflag, (char *) NULL, crp, rvalp));
#endif
			}
		}

		/*
		 * Unknown cmd - send down request to support
		 * transparent ioctls.
		 */

		strioc.ic_cmd = cmd;
		strioc.ic_timout = INFTIM;
		strioc.ic_len = TRANSPARENT;
		strioc.ic_dp = (char *)&arg;
		return (strdoioctl(stp, &strioc, NULL, copyflag, (char *)NULL,
		    crp, rvalp));

	case I_STR:
		/*
		 * Stream ioctl.  Read in an strioctl buffer from the user
		 * along with any data specified and send it downstream.
		 * Strdoioctl will wait allow only one ioctl message at
		 * a time, and waits for the acknowledgement.
		 */

		if (stp->sd_flag & STRHUP)
			return (ENXIO);
		error = strcopyin((caddr_t)arg, (caddr_t)&strioc,
		    sizeof (struct strioctl), STRIOCTL, copyflag);
		if (error)
			return (error);
		if ((strioc.ic_len < 0) || (strioc.ic_timout < -1))
			return (EINVAL);
		error = strdoioctl(stp, &strioc, NULL, copyflag, (char *)NULL,
		    crp, rvalp);
		if (error == 0)
			error = strcopyout((caddr_t)&strioc, (caddr_t)arg,
			    sizeof (struct strioctl), STRIOCTL, copyflag);
		return (error);

	case I_NREAD:
		/*
		 * Return number of bytes of data in first message
		 * in queue in "arg" and return the number of messages
		 * in queue in return value.
		 */
	    {
		int size = 0;
		int count = 0;

		mutex_enter(QLOCK(RD(stp->sd_wrq)));
		mp = RD(stp->sd_wrq)->q_first;
		while (mp) {
			if (!(mp->b_flag & MSGNOGET))
				break;
			mp = mp->b_next;
		}
		if (mp) {
			size = msgdsize(mp);
			count = 1;
		}
		error = strcopyout((caddr_t)&size, (caddr_t)arg,
				sizeof (size), STRINT, copyflag);
		mutex_exit(QLOCK(RD(stp->sd_wrq)));
		if (!error) {
			for (count = 0; mp; mp = mp->b_next)
				if (!(mp->b_flag & MSGNOGET))
					count++;
			*rvalp = count;
		}
		return (error);
	    }

	case FIONREAD:
		/*
		 * Return number of bytes of data in all data messages
		 * in queue in "arg".
		 */
	    {
		int size = 0;

		mutex_enter(QLOCK(RD(stp->sd_wrq)));
		mp = RD(stp->sd_wrq)->q_first;
		while (mp) {
			if (mp->b_flag & MSGNOGET)
				continue;
			size += msgdsize(mp);
			mp = mp->b_next;
		}
		error = strcopyout((caddr_t)&size, (caddr_t)arg,
				sizeof (size), STRINT, copyflag);
		mutex_exit(QLOCK(RD(stp->sd_wrq)));

		*rvalp = 0;

		return (error);
	    }
	case FIORDCHK:
		/*
		 * FIORDCHK does not use arg value (like FIONREAD),
		 * instead a count is returned. I_NREAD value may
		 * not be accurate but safe. The real thing to do is
		 * to add the msgdsizes of all data  messages until
		 * a non-data message.
		 */
	    {
		int size = 0;

		mutex_enter(QLOCK(RD(stp->sd_wrq)));
		mp = RD(stp->sd_wrq)->q_first;
		while (mp) {
			if (mp->b_flag & MSGNOGET)
				continue;
			size += msgdsize(mp);
			mp = mp->b_next;
		}

		*rvalp = size;
		mutex_exit(QLOCK(RD(stp->sd_wrq)));
		return (0);
	    }

	case I_FIND:
		/*
		 * Get module name.
		 */
	    {
		char mname[FMNAMESZ+2];
		queue_t *q;
		int i;

		error = strcopyin((caddr_t)arg, mname, FMNAMESZ+1, STRNAME,
		    copyflag);
		if (error)
			return (error);
		/*
		 * Protect the system from a name too long.
		 */
		mname[FMNAMESZ+1] = '\0';
		if (strlen(mname) > FMNAMESZ)
			return (EINVAL);

		/*
		 * Find module in fmodsw.
		 * XXX - What purpose does this serve?
		 */
		if ((i = findmod(mname)) < 0) {
			TRACE_0(TR_FAC_STREAMS_FR,
				TR_I_CANT_FIND, "couldn't I_FIND");
			return (EINVAL);
		}
		fmod_unlock(i);

		*rvalp = 0;

		/* Look downstream to see if module is there. */
		claimq(stp->sd_wrq);
		for (q = stp->sd_wrq->q_next; q; q = q->q_next) {
			if (q->q_flag&QREADR) {
				q = NULL;
				break;
			}
			if (strcmp(mname, q->q_qinfo->qi_minfo->mi_idname) == 0)
				break;
		}
		releaseq(stp->sd_wrq);

		*rvalp =  (q ? 1 : 0);
		return (error);
	    }

	case I_PUSH:
		/*
		 * Push a module.
		 */

	    {
		char mname[FMNAMESZ+2];
		int i;
		queue_t *q;
		dev_t dummydev;

		if (stp->sd_flag & STRHUP)
			return (ENXIO);
		mutex_enter(&stp->sd_lock);
		if (stp->sd_pushcnt >= nstrpush) {
			mutex_exit(&stp->sd_lock);
			return (EINVAL);
		}
		stp->sd_pushcnt++;
		mutex_exit(&stp->sd_lock);

		/*
		 * firewall - don't use too much memory
		 */

		if (strthresh && (Strcount > strthresh) && !suser(crp))
			return (ENOSR);

		/*
		 * Get module name and look up in fmodsw.
		 */
		error = strcopyin((caddr_t)arg, mname, FMNAMESZ+1, STRNAME,
		    copyflag);
		if (error)
			return (error);
		/*
		 * Protect the system from a name too long.
		 */
		mname[FMNAMESZ+1] = '\0';
		if (strlen(mname) > FMNAMESZ)
			return (EINVAL);
		if ((i = findmod(mname)) < 0)
			return (EINVAL);

		TRACE_2(TR_FAC_STREAMS_FR,
			TR_I_PUSH,
			"I_PUSH:mod %d to %X", i, stp);
		mutex_enter(&stp->sd_lock);
		while (stp->sd_flag & (STWOPEN|STRCLOSE|STRPLUMB)) {
			if (!cv_wait_sig(&stp->sd_monitor, &stp->sd_lock)) {
				mutex_exit(&stp->sd_lock);
				fmod_unlock(i);
				return (EINTR);
			}
		}
		if (stp->sd_flag & (STRDERR|STWRERR|STRHUP|STPLEX)) {
			error = (stp->sd_flag & STPLEX) ? EINVAL :
			    (stp->sd_werror ? stp->sd_werror :
			    stp->sd_rerror);
			mutex_exit(&stp->sd_lock);
			fmod_unlock(i);
			return (error);
		}
		stp->sd_flag |= STRPLUMB;
		mutex_exit(&stp->sd_lock);

		/*
		 * Push new module and call its open routine
		 * via qattach().  Modules don't change device
		 * numbers, so just ignore dummydev here.
		 */
		dummydev = vp->v_rdev;
		if ((error = qattach(RD(stp->sd_wrq), &dummydev, 0,
		    FMODSW, i, crp)) == 0) {
			if (vp->v_type == VCHR) { /* sorry, no pipes allowed */
				if (u.u_ttyp != NULL) {

					/*
					 * pre SVR4 driver has allocated the
					 * stream as a controlling terminal -
					 * check against SVR4 criteria and
					 * deallocate it if it fails
					 */
					if (!strctty(ttoproc(curthread), stp)) {
						*u.u_ttyp = 0;
						u.u_ttyp = NULL;
					}
				} else if (stp->sd_flag & STRISTTY) {

					/*
					 * this is a post SVR4 tty driver -
					 * try to allocate it as a
					 * controlling terminal
					 */
					(void) strctty(ttoproc(curthread), stp);
				}
			}
		} else {
			mutex_enter(&stp->sd_lock);
			stp->sd_pushcnt--;
			mutex_exit(&stp->sd_lock);
		}
		/*
		 * The module's open routine should prevent unloading, so
		 * we can unlock the fmodsw entry.
		 */
		fmod_unlock(i);

		/*
		 * If flow control is on, don't break it - enable
		 * first back queue with svc procedure.
		 */
		if (RD(stp->sd_wrq)->q_flag & QWANTW) {
			/* Note: no setqback here - use pri -1. */
			backenable(RD(stp->sd_wrq->q_next), -1);
		}

		mutex_enter(&stp->sd_lock);
		stp->sd_flag &= ~STRPLUMB;

		/*
		 * As a performance concern we are caching the values of
		 * q_minpsz and q_maxpsz of the module below the stream
		 * head in the stream head.
		 */
		mutex_enter(QLOCK(stp->sd_wrq->q_next));
		rmin = stp->sd_wrq->q_next->q_minpsz;
		rmax = stp->sd_wrq->q_next->q_maxpsz;
		mutex_exit(QLOCK(stp->sd_wrq->q_next));
		mutex_enter(QLOCK(stp->sd_wrq));
		stp->sd_qn_minpsz = rmin;
		stp->sd_qn_maxpsz = rmax;
		mutex_exit(QLOCK(stp->sd_wrq));

		cv_broadcast(&stp->sd_monitor);
		mutex_exit(&stp->sd_lock);
		return (error);
	    }

	case I_POP:
	    {
		queue_t	*q;
		int	error;

		if (stp->sd_flag&STRHUP)
			return (ENXIO);
		if (!stp->sd_wrq->q_next)	/* for broken pipes */
			return (EINVAL);

		/*
		 * single-thread open/close/push/pop
		 */
		mutex_enter(&stp->sd_lock);
		while (stp->sd_flag & (STWOPEN|STRCLOSE|STRPLUMB)) {
			if (flag & (FNDELAY|FNONBLOCK)) {
				mutex_exit(&stp->sd_lock);
				return (EAGAIN);
			}
			if (!cv_wait_sig(&stp->sd_monitor, &stp->sd_lock)) {
				mutex_exit(&stp->sd_lock);
				return (EINTR);
			}
			if (stp->sd_flag & (STRDERR|STWRERR|STRHUP|STPLEX)) {
				error = (stp->sd_flag & STPLEX) ? EINVAL :
				    (stp->sd_werror ? stp->sd_werror :
				    stp->sd_rerror);
				mutex_exit(&stp->sd_lock);
				return (error);
			}
		}
		stp->sd_flag |= STRPLUMB;
		mutex_exit(&stp->sd_lock);

		q = stp->sd_wrq->q_next;
		TRACE_2(TR_FAC_STREAMS_FR,
			TR_I_POP,
			"I_POP:%X from %X", q, stp);
		if (q->q_next && !(q->q_flag & QREADR)) {
			qdetach(RD(stp->sd_wrq->q_next), 1, flag, crp);
			mutex_enter(&stp->sd_lock);
			cv_broadcast(&stp->sd_monitor);
			stp->sd_pushcnt--;
			mutex_exit(&stp->sd_lock);
			error = 0;
		} else
			error = EINVAL;
		mutex_enter(&stp->sd_lock);
		stp->sd_flag &= ~STRPLUMB;

		/*
		 * As a performance concern we are caching the values of
		 * q_minpsz and q_maxpsz of the module below the stream
		 * head in the stream head.
		 */
		mutex_enter(QLOCK(stp->sd_wrq->q_next));
		rmin = stp->sd_wrq->q_next->q_minpsz;
		rmax = stp->sd_wrq->q_next->q_maxpsz;
		mutex_exit(QLOCK(stp->sd_wrq->q_next));
		mutex_enter(QLOCK(stp->sd_wrq));
		stp->sd_qn_minpsz = rmin;
		stp->sd_qn_maxpsz = rmax;
		mutex_exit(QLOCK(stp->sd_wrq));

		cv_broadcast(&stp->sd_monitor);
		mutex_exit(&stp->sd_lock);
		return (error);
	    }

	case I_LOOK:
		/*
		 * Get name of first module downstream.
		 * If no module, return an error.
		 */
	    {
		claimq(stp->sd_wrq);
		if (SAMESTR(stp->sd_wrq) && stp->sd_wrq->q_next->q_next) {
			error = strcopyout(
			    stp->sd_wrq->q_next->q_qinfo->qi_minfo->mi_idname,
			    (char *)arg, FMNAMESZ+1, STRNAME, copyflag);
			releaseq(stp->sd_wrq);
			return (error);
		}
		releaseq(stp->sd_wrq);
		return (EINVAL);
	    }

	case I_LINK:
	case I_PLINK:
		/*
		 * Link a multiplexor.
		 */
	    {
		struct file *fpdown;
		struct linkinfo *linkp, *alloclink();
		struct stdata *stpdown;
		queue_t *rq;
		int	qsafe;

		TRACE_1(TR_FAC_STREAMS_FR,
			TR_I_LINK, "I_LINK/I_PLINK:stp %X", stp);
		/*
		 * Test for invalid upper stream
		 */
		if (stp->sd_flag & STRHUP) {
			return (ENXIO);
		}
		if (vp->v_type == VFIFO) {
			return (EINVAL);
		}
		if (!stp->sd_strtab->st_muxwinit) {
			return (EINVAL);
		}
		if (error = getf(arg, &fpdown)) { /* gets rwlock */
			return (error);
		}
		mutex_enter(&muxifier);
		if (stp->sd_flag & STPLEX) {
			mutex_exit(&muxifier);
			releasef(fpdown);
			return (ENXIO);
		}

		/*
		 * Test for invalid lower stream.
		 */
		if (((stpdown = fpdown->f_vnode->v_stream) == NULL) ||
		    (stpdown == stp) || (stpdown->sd_flag &
		    (STPLEX|STRHUP|STRDERR|STWRERR|IOCWAIT)) ||
		    linkcycle(stp, stpdown)) {
			mutex_exit(&muxifier);
			releasef(fpdown);
			return (EINVAL);
		}
		TRACE_1(TR_FAC_STREAMS_FR,
			TR_STPDOWN, "stpdown:%X", stpdown);
		if (cmd == I_PLINK) {
			rq = NULL;
			qsafe = getendq(stp->sd_wrq)->q_flag & QMT_TYPEMASK;
		} else {
			rq = getendq(stp->sd_wrq);
			qsafe = rq->q_flag & QMT_TYPEMASK;
		}
		if (!(linkp = alloclink(rq, stpdown->sd_wrq, fpdown))) {
			releasef(fpdown);
			mutex_exit(&muxifier);
			return (EAGAIN);
		}
		strioc.ic_cmd = cmd;
		strioc.ic_timout = 0;
		strioc.ic_len = sizeof (struct linkblk);
		strioc.ic_dp = (char *)&linkp->li_lblk;

		/* Set up queues for link */
		strexclusive(stpdown->sd_wrq);
		rq = RD(stpdown->sd_wrq);
		ASSERT((rq->q_flag & QMT_TYPEMASK) == QMTSAFE);
		ASSERT(rq->q_syncq == SQ(rq) && WR(rq)->q_syncq == SQ(rq));
		rq->q_ptr = WR(rq)->q_ptr = NULL;
		mutex_enter(QLOCK(rq));
		rq->q_flag &= ~QMT_TYPEMASK;
		rq->q_flag |= (QWANTR|qsafe);
		mutex_exit(QLOCK(rq));
		mutex_enter(QLOCK(WR(rq)));
		WR(rq)->q_flag &= ~QMT_TYPEMASK;
		WR(rq)->q_flag |= (QWANTR|qsafe);
		mutex_exit(QLOCK(WR(rq)));
		/* setq might sleep in kmem_alloc - avoid holding locks. */
		/* Note: we are holding muxifier here. */
		setq(rq, stp->sd_strtab->st_muxrinit,
			stp->sd_strtab->st_muxwinit);
		strshare(stpdown->sd_wrq);

		if (error = strdoioctl(stp, &strioc, NULL, K_TO_K,
		    STRLINK, crp, rvalp)) {
			lbfree(linkp);

			strexclusive(stpdown->sd_wrq);
			mutex_enter(QLOCK(rq));
			rq->q_flag &= ~QMT_TYPEMASK;
			rq->q_flag |= QMTSAFE;
			mutex_exit(QLOCK(rq));
			mutex_enter(QLOCK(WR(rq)));
			WR(rq)->q_flag &= ~QMT_TYPEMASK;
			WR(rq)->q_flag |= QMTSAFE;
			mutex_exit(QLOCK(WR(rq)));
			/* setq might sleep in kmem_alloc. */
			setq(rq, &strdata, &stwdata);
			rq->q_ptr = WR(rq)->q_ptr = (_VOID *)stpdown;
			strshare(stpdown->sd_wrq);
			mutex_exit(&muxifier);
			releasef(fpdown);
			return (error);
		}
		mutex_enter(&stp->sd_lock);
		stpdown->sd_flag |= STPLEX;
		mutex_exit(&stp->sd_lock);
		mutex_enter(&fpdown->f_tlock);
		fpdown->f_count++;
		fpdown->f_refcnt--;
		cv_signal(&fpdown->f_done);
		mutex_exit(&fpdown->f_tlock);
		if (error = mux_addedge(stp, stpdown, linkp->li_lblk.l_index)) {
			int type;

			if (cmd == I_LINK) {
				type = LINKIOCTL|LINKNORMAL;
				strioc.ic_cmd = I_UNLINK;
			} else {	/* I_PLINK */
				type = LINKIOCTL|LINKPERSIST;
				strioc.ic_cmd = I_PUNLINK;
			}
			(void) munlink(stp, linkp, type, crp, rvalp);
			return (error);
		}

		/*
		 * Wake up any other processes that may have been
		 * waiting on the lower stream.  These will all
		 * error out.
		 */
		mutex_enter(&stpdown->sd_lock);
		cv_broadcast(&rq->q_wait);
		cv_broadcast(&WR(rq)->q_wait);
		cv_broadcast(&stpdown->sd_monitor);
		mutex_exit(&stpdown->sd_lock);
		mutex_exit(&muxifier);
		*rvalp = linkp->li_lblk.l_index;
		return (0);
	    }

	case I_UNLINK:
	case I_PUNLINK:
		/*
		 * Unlink a multiplexor.
		 * If arg is -1, unlink all links for which this is the
		 * controlling stream.  Otherwise, arg is an index number
		 * for a link to be removed.
		 */
	    {
		struct linkinfo *linkp;
		int type;

		TRACE_1(TR_FAC_STREAMS_FR,
			TR_I_UNLINK, "I_UNLINK/I_PUNLINK:%X", stp);
		if (vp->v_type == VFIFO) {
			return (EINVAL);
		}
		if (cmd == I_UNLINK)
			type = LINKIOCTL|LINKNORMAL;
		else	/* I_PUNLINK */
			type = LINKIOCTL|LINKPERSIST;
		if (arg == 0) {
			return (EINVAL);
		}
		if (arg == MUXID_ALL)
			error = munlinkall(stp, type, crp, rvalp);
		else {
			mutex_enter(&muxifier);
			if (!(linkp = findlinks(stp, arg, type))) {
				/* invalid user supplied index number */
				mutex_exit(&muxifier);
				return (EINVAL);
			}
			error = munlink(stp, linkp, type, crp, rvalp);
		}
		return (error);
	    }

	case I_FLUSH:
		/*
		 * send a flush message downstream
		 * flush message can indicate
		 * FLUSHR - flush read queue
		 * FLUSHW - flush write queue
		 * FLUSHRW - flush read/write queue
		 */
		if (stp->sd_flag & STRHUP)
			return (ENXIO);
		if (arg & ~FLUSHRW)
			return (EINVAL);
		while (1) {
			if (putnextctl1(stp->sd_wrq, M_FLUSH, arg)) {
				break;
			}
			if (error = strwaitbuf(1, BPRI_HI)) {
				return (error);
			}
		}

		if (qready())
			runqueues();
		return (0);

	case I_FLUSHBAND:
	    {
		struct bandinfo binfo;

		error = strcopyin((caddr_t)arg, (caddr_t)&binfo,
		    sizeof (struct bandinfo), STRBANDINFO, copyflag);
		if (error)
			return (error);
		if (stp->sd_flag & STRHUP)
			return (ENXIO);
		if (binfo.bi_flag & ~FLUSHRW)
			return (EINVAL);
		while (!(mp = allocb(2, BPRI_HI))) {
			if (error = strwaitbuf(2, BPRI_HI))
				return (error);
		}
		mp->b_datap->db_type = M_FLUSH;
		*mp->b_wptr++ = binfo.bi_flag | FLUSHBAND;
		*mp->b_wptr++ = binfo.bi_pri;
		putnext(stp->sd_wrq, mp);
		if (qready())
			runqueues();
		return (0);
	    }

	case I_SRDOPT:
		/*
		 * Set read options
		 *
		 * RNORM - default stream mode
		 * RMSGN - message no discard
		 * RMSGD - message discard
		 * RPROTNORM - fail read with EBADMSG for M_[PC]PROTOs
		 * RPROTDAT - convert M_[PC]PROTOs to M_DATAs
		 * RPROTDIS - discard M_[PC]PROTOs and retain M_DATAs
		 */
		if (arg & ~(RMODEMASK | RPROTMASK))
			return (EINVAL);

		mutex_enter(&stp->sd_lock);
		switch (arg & RMODEMASK) {
		case RNORM:
			stp->sd_flag &= ~(RMSGDIS | RMSGNODIS);
			break;
		case RMSGD:
			stp->sd_flag = (stp->sd_flag & ~RMSGNODIS) | RMSGDIS;
			break;
		case RMSGN:
			stp->sd_flag = (stp->sd_flag & ~RMSGDIS) | RMSGNODIS;
			break;
		}

		switch (arg & RPROTMASK) {
		case RPROTNORM:
			stp->sd_flag &= ~(RDPROTDAT | RDPROTDIS);
			break;

		case RPROTDAT:
			stp->sd_flag = ((stp->sd_flag & ~RDPROTDIS) |
			    RDPROTDAT);
			break;

		case RPROTDIS:
			stp->sd_flag = ((stp->sd_flag & ~RDPROTDAT) |
			    RDPROTDIS);
			break;
		}
		mutex_exit(&stp->sd_lock);
		return (0);

	case I_GRDOPT:
		/*
		 * Get read option and return the value
		 * to spot pointed to by arg
		 */
	    {
		int rdopt;

		rdopt = ((stp->sd_flag & RMSGDIS) ? RMSGD :
			((stp->sd_flag & RMSGNODIS) ? RMSGN : RNORM));
		rdopt |= ((stp->sd_flag & RDPROTDAT) ? RPROTDAT :
			((stp->sd_flag & RDPROTDIS) ? RPROTDIS : RPROTNORM));

		error = strcopyout((caddr_t)&rdopt, (caddr_t)arg,
				sizeof (rdopt), STRINT, copyflag);
		return (error);
	    }

	case I_SETSIG:
		/*
		 * Register the calling proc to receive the SIGPOLL
		 * signal based on the events given in arg.  If
		 * arg is zero, remove the proc from register list.
		 */
	    {
		struct strevent *sep, *psep;

		psep = NULL;
		mutex_enter(&stp->sd_lock);
		for (sep = stp->sd_siglist; sep && (sep->se_procp !=
		    ttoproc(curthread)); psep = sep, sep = sep->se_next)
			;

		if (arg) {
			if (arg & ~(S_INPUT|S_HIPRI|S_MSG|S_HANGUP|S_ERROR|
			    S_RDNORM|S_WRNORM|S_RDBAND|S_WRBAND|S_BANDURG)) {
				mutex_exit(&stp->sd_lock);
				return (EINVAL);
			}
			if ((arg & S_BANDURG) && !(arg & S_RDBAND)) {
				mutex_exit(&stp->sd_lock);
				return (EINVAL);
			}

			/*
			 * If proc not already registered, add it
			 * to list.
			 */
			if (!sep) {
				if (!(sep = sealloc(SE_SLEEP))) {
					mutex_exit(&stp->sd_lock);
					return (EAGAIN);
				}
				if (psep)
					psep->se_next = sep;
				else
					stp->sd_siglist = sep;
				sep->se_procp = ttoproc(curthread);
			}

			/*
			 * Set events.
			 */
			sep->se_events = arg;
		} else {
			/*
			 * Remove proc from register list.
			 */
			if (sep) {
				if (psep)
					psep->se_next = sep->se_next;
				else
					stp->sd_siglist = sep->se_next;
				sefree(sep);
			} else {
				mutex_exit(&stp->sd_lock);
				return (EINVAL);
			}
		}

		/*
		 * Recalculate OR of sig events.
		 */
		stp->sd_sigflags = 0;
		for (sep = stp->sd_siglist; sep; sep = sep->se_next)
			stp->sd_sigflags |= sep->se_events;
		mutex_exit(&stp->sd_lock);
		return (0);
	    }

	case I_GETSIG:
		/*
		 * Return (in arg) the current registration of events
		 * for which the calling proc is to be signalled.
		 */
	    {
		struct strevent *sep;

		mutex_enter(&stp->sd_lock);
		for (sep = stp->sd_siglist; sep; sep = sep->se_next)
			if (sep->se_procp == ttoproc(curthread)) {
				error = strcopyout((caddr_t)&sep->se_events,
				    (caddr_t)arg, sizeof (int), STRINT,
				    copyflag);
				mutex_exit(&stp->sd_lock);
				return (error);
			}
		mutex_exit(&stp->sd_lock);
		return (EINVAL);
	    }

	case I_PEEK:
	    {
		struct strpeek strpeek;
		int n;

		error = strcopyin((caddr_t)arg, (caddr_t)&strpeek,
		    sizeof (strpeek), STRPEEK, copyflag);
		if (error)
			return (error);

		mutex_enter(QLOCK(RD(stp->sd_wrq)));
		mp = RD(stp->sd_wrq)->q_first;
		while (mp) {
			if (!(mp->b_flag & MSGNOGET))
				break;
			mp = mp->b_next;
		}
		if (!mp || ((strpeek.flags & RS_HIPRI) &&
		    queclass(mp) == QNORM)) {
			*rvalp = 0;
			mutex_exit(QLOCK(RD(stp->sd_wrq)));
			return (0);
		}

		if (mp->b_datap->db_type == M_PASSFP) {
			mutex_exit(QLOCK(RD(stp->sd_wrq)));
			return (EBADMSG);
		}

		if (mp->b_datap->db_type == M_PCPROTO)
			strpeek.flags = RS_HIPRI;
		else
			strpeek.flags = 0;

		/*
		 * First process PROTO blocks, if any.
		 */
		iov.iov_base = strpeek.ctlbuf.buf;
		iov.iov_len = strpeek.ctlbuf.maxlen;
		uio.uio_iov = &iov;
		uio.uio_iovcnt = 1;
		uio.uio_loffset = 0;
		uio.uio_segflg = (copyflag == U_TO_K) ? UIO_USERSPACE :
		    UIO_SYSSPACE;
		uio.uio_fmode = 0;
		uio.uio_resid = iov.iov_len;
		while (mp && mp->b_datap->db_type != M_DATA &&
		    uio.uio_resid >= 0) {
			if ((n = MIN(uio.uio_resid, mp->b_wptr - mp->b_rptr)) &&
			    (error = uiomove((caddr_t)mp->b_rptr, n,
			    UIO_READ, &uio))) {
				mutex_exit(QLOCK(RD(stp->sd_wrq)));
				return (error);
			}
			mp = mp->b_cont;
		}
		strpeek.ctlbuf.len = strpeek.ctlbuf.maxlen - uio.uio_resid;

		/*
		 * Now process DATA blocks, if any.
		 */
		iov.iov_base = strpeek.databuf.buf;
		iov.iov_len = strpeek.databuf.maxlen;
		uio.uio_iovcnt = 1;
		uio.uio_resid = iov.iov_len;
		while (mp && uio.uio_resid) {
			if (mp->b_datap->db_type == M_DATA) {
				if ((n = MIN(uio.uio_resid,
					mp->b_wptr - mp->b_rptr)) &&
					(error = uiomove((char *)mp->b_rptr, n,
							UIO_READ, &uio))) {
					mutex_exit(QLOCK(RD(stp->sd_wrq)));
					return (error);
				}
			}
			mp = mp->b_cont;
		}
		mutex_exit(QLOCK(RD(stp->sd_wrq)));

		strpeek.databuf.len = strpeek.databuf.maxlen - uio.uio_resid;
		error = strcopyout((caddr_t)&strpeek, (caddr_t)arg,
		    sizeof (strpeek), STRPEEK, copyflag);
		if (error) {
			return (error);
		}
		*rvalp = 1;
		return (0);
	    }

	case I_FDINSERT:
	    {
		struct strfdinsert strfdinsert;
		struct file *resftp;
		struct stdata *resstp;
		queue_t *q;
		register long msgsize;
		long rmin, rmax;
		int strmakemsg();
		queue_t	*mate = NULL;

		if (stp->sd_flag & STRHUP)
			return (ENXIO);
		mutex_enter(&stp->sd_lock);
		if (stp->sd_flag & (STRDERR|STWRERR|STPLEX)) {
			error = (stp->sd_flag & STPLEX) ? EINVAL :
			    (stp->sd_werror ? stp->sd_werror : stp->sd_rerror);
			mutex_exit(&stp->sd_lock);
			return (error);
		}
		mutex_exit(&stp->sd_lock);
		error = strcopyin((caddr_t)arg, (caddr_t)&strfdinsert,
		    sizeof (strfdinsert), STRFDINSERT, copyflag);
		if (error)
			return (error);
		if (strfdinsert.offset < 0 ||
		    (strfdinsert.offset % sizeof (queue_t *)) != 0)
			return (EINVAL);
		if (getf(strfdinsert.fildes, &resftp) == 0) {
			if ((resstp = resftp->f_vnode->v_stream) == NULL) {
				releasef(resftp);
				return (EINVAL);
			}
		} else
			return (EINVAL);

		mutex_enter(&stp->sd_lock);
		if (resstp->sd_flag & (STRDERR|STWRERR|STRHUP|STPLEX)) {
			releasef(resftp);
			error = (resstp->sd_flag & STPLEX) ? EINVAL :
			    (resstp->sd_werror ? resstp->sd_werror :
			    resstp->sd_rerror);
			mutex_exit(&stp->sd_lock);
			return (error);
		}
		mutex_exit(&stp->sd_lock);

		/* get read queue of stream terminus */
		claimq(resstp->sd_wrq);
		for (q = resstp->sd_wrq->q_next; q->q_next; q = q->q_next)
			if (mate == NULL && STREAM(q) != resstp) {
				claimq(q);
				mate = q;
			}
		q = RD(q);
		if (mate)
			releaseq(mate);
		releaseq(resstp->sd_wrq);

		if (strfdinsert.ctlbuf.len <
		    strfdinsert.offset + sizeof (queue_t *)) {
			releasef(resftp);
			return (EINVAL);
		}

		/*
		 * Check for legal flag value.
		 */
		if (strfdinsert.flags & ~RS_HIPRI) {
			releasef(resftp);
			return (EINVAL);
		}

		/* get these values from those cached in the stream head */
		ASSERT (stp->sd_qn_maxpsz != (INFPSZ - 1)); /* Initialized? */
		mutex_enter(QLOCK(stp->sd_wrq));
		rmin = stp->sd_qn_minpsz;
		rmax = stp->sd_qn_maxpsz;
		mutex_exit(QLOCK(stp->sd_wrq));

		/*
		 * Make sure ctl and data sizes together fall within
		 * the limits of the max and min receive packet sizes
		 * and do not exceed system limit.  A negative data
		 * length means that no data part is to be sent.
		 */
		ASSERT((rmax >= 0) || (rmax == INFPSZ));
		if (rmax == 0) {
			releasef(resftp);
			return (ERANGE);
		}
		if (strmsgsz != 0) {
			if (rmax == INFPSZ)
				rmax = strmsgsz;
			else
				rmax = MIN(strmsgsz, rmax);
		}
		if ((msgsize = strfdinsert.databuf.len) < 0)
			msgsize = 0;
		if ((msgsize < rmin) ||
		    ((msgsize > rmax) && (rmax != INFPSZ)) ||
		    (strfdinsert.ctlbuf.len > strctlsz)) {
			releasef(resftp);
			return (ERANGE);
		}

		mutex_enter(&stp->sd_lock);
		while (!(strfdinsert.flags & RS_HIPRI) &&
		    !canputnext(stp->sd_wrq)) {
			if ((error = strwaitq(stp, WRITEWAIT, (off_t)0,
			    flag, &done)) || done) {
				mutex_exit(&stp->sd_lock);
				releasef(resftp);
				return (error);
			}
		}
		mutex_exit(&stp->sd_lock);

		iov.iov_base = strfdinsert.databuf.buf;
		iov.iov_len = strfdinsert.databuf.len;
		uio.uio_iov = &iov;
		uio.uio_iovcnt = 1;
		uio.uio_loffset = 0;
		uio.uio_segflg = (copyflag == U_TO_K) ? UIO_USERSPACE :
		    UIO_SYSSPACE;
		uio.uio_fmode = 0;
		uio.uio_resid = iov.iov_len;
		if ((error = strmakemsg(&strfdinsert.ctlbuf,
		    strfdinsert.databuf.len, &uio, stp,
		    strfdinsert.flags, &mp)) || !mp) {
			releasef(resftp);
			return (error);
		}

		/*
		 * Place pointer to queue 'offset' bytes from the
		 * start of the control portion of the message.
		 */

		*((queue_t **)(mp->b_rptr + strfdinsert.offset)) = q;

		/*
		 * Put message downstream.
		 */
		putnext(stp->sd_wrq, mp);
		if (qready())
			runqueues();
		releasef(resftp);
		return (error);
	    }

	case I_SENDFD:
	    {
		struct file *fp;

		if (error = getf(arg, &fp))
			return (error);
		error = do_sendfp(stp, fp, crp);
		releasef(fp);
		return (error);
	    }

	case I_RECVFD:
	case I_E_RECVFD:
	    {
		register struct strrecvfd *srf;
		union {
		    struct e_strrecvfd estrfd;	/* EFT data structure */
		    struct o_strrecvfd ostrfd;	/*
						 * non-EFT data structure -
						 * SVR3 compatibility mode.
						 */
		} str;

		int i, fd;

		mutex_enter(&stp->sd_lock);
		while (!(mp = getq(RD(stp->sd_wrq)))) {
			if (stp->sd_flag & STRHUP) {
				mutex_exit(&stp->sd_lock);
				return (ENXIO);
			}
			if ((error = strwaitq(stp, GETWAIT, (off_t) 0,
			    flag, &done)) || done) {
				mutex_exit(&stp->sd_lock);
				return (error);
			}
		}
		mutex_exit(&stp->sd_lock);
		if (mp->b_datap->db_type != M_PASSFP) {
			putbq(RD(stp->sd_wrq), mp);
			return (EBADMSG);
		}
		srf = (struct strrecvfd *)mp->b_rptr;
		if (error = ufalloc(0, &fd)) {
			putbq(RD(stp->sd_wrq), mp);
			return (error);
		}
		setf(fd, srf->f.fp);
		srf->f.fd = fd;
		if (cmd == I_RECVFD) {
			/* check to see if uid/gid values are too large. */

			if ((ushort)srf->uid > USHRT_MAX ||
			    (ushort)srf->gid > USHRT_MAX) {
				putbq(RD(stp->sd_wrq), mp);
				return (EOVERFLOW);
			}
			str.ostrfd.f.fd = srf->f.fd;
			str.ostrfd.uid = (o_uid_t) srf->uid;
			str.ostrfd.gid = (o_gid_t) srf->gid;
			for (i = 0; i < 8; i++)
				str.ostrfd.fill[i] = 0;		/* zero pad */

			if (error = strcopyout((caddr_t)&str.ostrfd,
			    (caddr_t)arg, sizeof (struct o_strrecvfd),
			    O_STRRECVFD, copyflag)) {
				int error2;

				if (error2 = getf(fd, &srf->f.fp)) {
					freemsg(mp);
					return (error2);
				}
				putbq(RD(stp->sd_wrq), mp);
				setf(fd, NULLFP);
				releasef(srf->f.fp);
				return (error);
			}
		} else {		/* I_E_RECVFD */

			str.estrfd.f.fd = srf->f.fd;
			str.estrfd.uid = (uid_t)srf->uid;
			str.estrfd.gid = (gid_t)srf->gid;
			for (i = 0; i < 8; i++)
				str.estrfd.fill[i] = 0;		/* zero pad */

			if (error = strcopyout((caddr_t)&str.estrfd,
			    (caddr_t)arg, sizeof (struct e_strrecvfd),
			    STRRECVFD, copyflag)) {
				int error2;

				if (error2 = getf(fd, &srf->f.fp)) {
					freemsg(mp);
					return (error2);
				}
				putbq(RD(stp->sd_wrq), mp);
				setf(fd, NULLFP);
				releasef(srf->f.fp);
				return (error);
			}
		}

		freemsg(mp);
		return (0);
	    }

	case I_SWROPT:
		/*
		 * Set/clear the write options. arg is a bit
		 * mask with any of the following bits set...
		 * 	SNDZERO - send zero length message
		 *	SNDPIPE - send sigpipe to process if
		 *		sd_werror is set and process is
		 *		doing a write or putmsg.
		 * The new stream head write options should reflect
		 * what is in arg.
		 */
		if (arg & ~(SNDZERO|SNDPIPE))
			return (EINVAL);

		mutex_enter(&stp->sd_lock);
		stp->sd_flag &= ~(STRSNDZERO|STRSIGPIPE);
		if (arg & SNDZERO)
			stp->sd_flag |= STRSNDZERO;
		if (arg & SNDPIPE)
			stp->sd_flag |= STRSIGPIPE;
		mutex_exit(&stp->sd_lock);
		return (0);

	case I_GWROPT:
	    {
		int wropt = 0;

		if (stp->sd_flag & STRSNDZERO)
			wropt |= SNDZERO;
		if (stp->sd_flag & STRSIGPIPE)
			wropt |= SNDPIPE;
		error = strcopyout((caddr_t)&wropt, (caddr_t)arg,
		    sizeof (wropt), STRINT, copyflag);
		return (error);
	    }

	case I_LIST:
		/*
		 * Returns all the modules found on this stream,
		 * upto the driver. If argument is NULL, return the
		 * number of modules (including driver). If argument
		 * is not NULL, copy the names into the structure
		 * provided.
		 */

	    {
		queue_t *q;
		int num_modules, space_allocated;
		struct str_list strlist;

		if (arg == NULL) { /* Return number of modules plus driver */
			q = stp->sd_wrq;
			*rvalp = stp->sd_pushcnt + 1;
		} else {
			error = strcopyin((caddr_t)arg, (caddr_t)&strlist,
			    sizeof (struct str_list), STRLIST, copyflag);
			if (error)
				return (error);
			if ((space_allocated = strlist.sl_nmods) <= 0)
				return (EINVAL);
			claimq(stp->sd_wrq);
			q = stp->sd_wrq;
			num_modules = 0;
			while (SAMESTR(q) && (space_allocated != 0)) {
				error = strcopyout(
				    q->q_next->q_qinfo->qi_minfo->mi_idname,
				    (caddr_t)(struct str_list *)
				    strlist.sl_modlist,
				    (FMNAMESZ + 1), STRNAME, copyflag);
				if (error) {
					releaseq(stp->sd_wrq);
					return (error);
				}
				q = q->q_next;
				space_allocated--;
				num_modules++;
				strlist.sl_modlist++;
			}
			releaseq(stp->sd_wrq);
			if (SAMESTR(q))  /* Space ran out */
				return (ENOSPC);
			error = strcopyout((caddr_t)&num_modules, (caddr_t)arg,
			    sizeof (int), STRINT, copyflag);
		}
		return (error);
	    }

	case I_CKBAND:
	    {
		queue_t *q;
		qband_t *qbp;

		/*
		 * Ignores MSGNOGET.
		 */
		if ((arg < 0) || (arg >= NBAND))
			return (EINVAL);
		q = RD(stp->sd_wrq);
		mutex_enter(QLOCK(q));
		if (arg > (int)q->q_nband) {
			*rvalp = 0;
		} else {
			if (arg == 0) {
				if (q->q_first)
					*rvalp = 1;
				else
					*rvalp = 0;
			} else {
				qbp = q->q_bandp;
				while (--arg > 0)
					qbp = qbp->qb_next;
				if (qbp->qb_first)
					*rvalp = 1;
				else
					*rvalp = 0;
			}
		}
		mutex_exit(QLOCK(q));
		return (0);
	    }

	case I_GETBAND:
	    {
		int intpri;
		queue_t *q;

		/*
		 * Ignores MSGNOGET.
		 */
		q = RD(stp->sd_wrq);
		mutex_enter(QLOCK(q));
		mp = q->q_first;
		if (!mp) {
			mutex_exit(QLOCK(q));
			return (ENODATA);
		}
		intpri = (int)mp->b_band;
		error = strcopyout((caddr_t)&intpri, (caddr_t)arg, sizeof (int),
		    STRINT, copyflag);
		mutex_exit(QLOCK(q));
		return (error);
	    }

	case I_ATMARK:
	    {
		queue_t *q;

		if (arg & ~(ANYMARK|LASTMARK))
			return (EINVAL);
		q = RD(stp->sd_wrq);
		mutex_enter(QLOCK(q));
		mp = q->q_first;

		/*
		 * Hack for sockets compatibility.  We need to
		 * ignore any messages at the stream head that
		 * are marked MSGNOGET and are not marked MSGMARK.
		 */
		while (mp && ((mp->b_flag & (MSGNOGET|MSGMARK)) == MSGNOGET))
			mp = mp->b_next;

		if (!mp)
			*rvalp = 0;
		else if ((arg == ANYMARK) && (mp->b_flag & MSGMARK))
			*rvalp = 1;
		else if ((arg == LASTMARK) && (mp == stp->sd_mark))
			*rvalp = 1;
		else
			*rvalp = 0;
		mutex_exit(QLOCK(q));
		return (0);
	    }

	case I_CANPUT:
	    {
		char band;

		if ((arg < 0) || (arg >= NBAND))
			return (EINVAL);
		band = (char)arg;
		*rvalp = bcanputnext(stp->sd_wrq, band);
		return (0);
	    }

	case I_SETCLTIME:
	    {
		long closetime;

		error = strcopyin((caddr_t)arg, (caddr_t)&closetime,
		    sizeof (long), STRLONG, copyflag);
		if (error)
			return (error);
		if (closetime < 0)
			return (EINVAL);

		/*
		 *  Convert between milliseconds and clock ticks.
		 */
		stp->sd_closetime = ((closetime / 1000) * HZ) +
		    ((((closetime % 1000) * HZ) + 999) / 1000);
		return (0);
	    }

	case I_GETCLTIME:
	    {
		long closetime;

		/*
		 * Convert between clock ticks and milliseconds.
		 */
		closetime = ((stp->sd_closetime / HZ) * 1000) +
		    (((stp->sd_closetime % HZ) * 1000) / HZ);
		error = strcopyout((caddr_t)&closetime, (caddr_t)arg,
		    sizeof (long), STRLONG, copyflag);
		return (error);
	    }

	case TIOCSSID:
	{
		pid_t sid;
		register error;

		if (stp->sd_sidp != ttoproc(curthread)->p_sessp->s_sidp)
			return (ENOTTY);
		if (error = strcopyin((caddr_t)arg, (caddr_t)&sid,
		    sizeof (pid_t), STRPIDT, copyflag))
			return (error);
		return (realloctty(ttoproc(curthread), sid));
	}

	case TIOCGSID:
		if (stp->sd_sidp == NULL)
			return (ENOTTY);
		return strcopyout((caddr_t)&stp->sd_sidp->pid_id,
		    (caddr_t)arg, sizeof (pid_t), STRPIDT, copyflag);

	case TIOCSPGRP:
	{
		pid_t pgrp;
		proc_t *q, *pgfind();


		if (stp->sd_sidp != ttoproc(curthread)->p_sessp->s_sidp)
			return (ENOTTY);
		if (error = strcopyin((caddr_t)arg, (caddr_t)&pgrp,
		    sizeof (pid_t), STRPIDT, copyflag))
			return (error);
		if (pgrp == stp->sd_pgidp->pid_id)
			return (0);
		if (pgrp <= 0 || pgrp >= MAXPID)
			return (EINVAL);
		mutex_enter(&pidlock);
		if ((q = pgfind(pgrp)) == NULL ||
		    q->p_sessp != ttoproc(curthread)->p_sessp) {
			mutex_exit(&pidlock);
			return (EPERM);
		}
		PID_RELE(stp->sd_pgidp);
		stp->sd_pgidp = q->p_pgidp;
		PID_HOLD(stp->sd_pgidp);
		mutex_exit(&pidlock);
		return (0);
	}

	case TIOCGPGRP:
		if (stp->sd_sidp == NULL)
			return (ENOTTY);
		return strcopyout((caddr_t)&stp->sd_pgidp->pid_id,
		    (caddr_t)arg, sizeof (pid_t), STRPIDT, copyflag);

	case FIONBIO:
	case FIOASYNC:
		return (0);	/* handled by the upper layer */
	}
}

int
do_sendfp(stp, fp, cr)
	struct stdata *stp;
	struct file *fp;
	struct cred *cr;
{
	register queue_t *qp;
	register struct strrecvfd *srf;
	mblk_t *mp;
	queue_t	*mate = NULL;

	if (stp->sd_flag & STRHUP)
		return (ENXIO);

	claimq(stp->sd_wrq);
	for (qp = stp->sd_wrq; qp->q_next; qp = qp->q_next) {
		if (mate == NULL && qp->q_next && STREAM(qp->q_next) != stp) {
			claimq(qp->q_next);
			mate = qp->q_next;
		}
	}

	/* XXX prevents substitution of the ops vector */
	if (qp->q_qinfo != &strdata) {
		ASSERT(mate == NULL);
		releaseq(stp->sd_wrq);
		return (EINVAL);
	}
	ASSERT(mate);
	if ((qp->q_flag & QFULL) ||
	    !(mp = allocb(sizeof (struct strrecvfd), BPRI_MED))) {
		releaseq(stp->sd_wrq);
		releaseq(mate);
		return (EAGAIN);
	}
	srf = (struct strrecvfd *)mp->b_rptr;
	mp->b_wptr += sizeof (struct strrecvfd);
	mp->b_datap->db_type = M_PASSFP;
	srf->f.fp = fp;
	srf->uid = curthread->t_cred->cr_uid;
	srf->gid = curthread->t_cred->cr_gid;
	mutex_enter(&fp->f_tlock);
	fp->f_count++;
	mutex_exit(&fp->f_tlock);
	/*
	 * Should the M_PASSFP message get stuck on the syncq
	 * (due to a close off the other side) then flush_syncq will take care
	 * of freeing the M_PASSFP using freemsg_flush.
	 */
	put(qp, mp);
	releaseq(stp->sd_wrq);
	releaseq(mate);
	return (0);
}


/*
 * Send an ioctl message downstream and wait for acknowledgement.
 */
int
strdoioctl(stp, strioc, ebp, copyflag, fmtp, crp, rvalp)
	struct stdata *stp;
	struct strioctl *strioc;
	mblk_t *ebp;		/* extended data for ioctl */
	int copyflag;
	char *fmtp;
	cred_t *crp;
	int *rvalp;
{
	register mblk_t *bp;
	struct iocblk *iocbp;
	struct copyreq *reqp;
	struct copyresp *resp;
	mblk_t *fmtbp;
	int id;
	int transparent = 0;
	int error = 0;
	int len = 0;
	caddr_t taddr;

	TRACE_2(TR_FAC_STREAMS_FR,
		TR_STRDOIOCTL,
		"strdoioctl:stp %X cmd %X", stp, strioc->ic_cmd);
	if (strioc->ic_len == TRANSPARENT) {	/* send arg in M_DATA block */
		transparent = 1;
		strioc->ic_len = sizeof (int);
	}

	if ((strioc->ic_len < 0) ||
	    ((strmsgsz > 0) && (strioc->ic_len > strmsgsz))) {
		if (ebp)
			freeb(ebp);
		return (EINVAL);
	}

	while (!(bp = allocb(max(sizeof (struct iocblk),
	    sizeof (struct copyreq)), BPRI_HI)))
		if (error = strwaitbuf(sizeof (struct iocblk), BPRI_HI)) {
			if (ebp)
				freeb(ebp);
			return (error);
		}

	iocbp = (struct iocblk *)bp->b_wptr;
	iocbp->ioc_count = strioc->ic_len;
	iocbp->ioc_cmd = strioc->ic_cmd;
	crhold(crp);
	iocbp->ioc_cr = crp;
	iocbp->ioc_error = 0;
	iocbp->ioc_rval = 0;
	bp->b_datap->db_type = M_IOCTL;
	bp->b_wptr += sizeof (struct iocblk);

	/*
	 * If there is data to copy into ioctl block, do so.
	 */
	if (iocbp->ioc_count) {
		if (transparent)
			id = K_TO_K;
		else
			id = copyflag;
		if (error = putiocd(bp, ebp, strioc->ic_dp, id,
						SE_NOSLP, fmtp)) {
			freemsg(bp);
			if (ebp)
				freeb(ebp);
			crfree(crp);
			return (error);
		}

		/*
		 * We could have slept copying in user pages.
		 * Recheck the stream head state (the other end
		 * of a pipe could have gone away).
		 */
		mutex_enter(&stp->sd_lock);
		if (stp->sd_flag & (STRHUP|STRDERR|STWRERR|STPLEX)) {
			error = ((stp->sd_flag & STPLEX) ? EINVAL :
			    (stp->sd_werror ? stp->sd_werror : stp->sd_rerror));
			freemsg(bp);
			crfree(crp);
			mutex_exit(&stp->sd_lock);
			return (error);
		}
		mutex_exit(&stp->sd_lock);
	} else {
		bp->b_cont = ebp;
	}
	mutex_enter(&stp->sd_lock);
	if (transparent)
		iocbp->ioc_count = TRANSPARENT;

	/*
	 * Block for up to STRTIMOUT sec if there is an outstanding
	 * ioctl for this stream already pending.  All processes
	 * sleeping here will be awakened as a result of an ACK
	 * or NAK being received for the outstanding ioctl, or
	 * as a result of the timer expiring on the outstanding
	 * ioctl (a failure), or as a result of any waiting
	 * process's timer expiring (also a failure).
	 */
	stp->sd_flag |= STR2TIME;
	id = timeout(str2time, (caddr_t)stp, STRTIMOUT*HZ);

	while (stp->sd_flag & IOCWAIT) {
		stp->sd_iocwait++;
		TRACE_0(TR_FAC_STREAMS_FR,
			TR_STRDOIOCTL_WAIT,
			"strdoioctl sleeps - IOCWAIT");
		if (!cv_wait_sig(&stp->sd_iocmonitor, &stp->sd_lock) ||
		    !(stp->sd_flag & STR2TIME)) {
			stp->sd_iocwait--;
			error = ((stp->sd_flag & STR2TIME) ? EINTR : ETIME);
			if (!stp->sd_iocwait)
				stp->sd_flag &= ~STR2TIME;
			mutex_exit(&stp->sd_lock);
			untimeout(id);
			freemsg(bp);
			crfree(crp);
			return (error);
		}
		stp->sd_iocwait--;
		if (stp->sd_flag & (STRHUP|STRDERR|STWRERR|STPLEX)) {
			error = ((stp->sd_flag & STPLEX) ? EINVAL :
			    (stp->sd_werror ? stp->sd_werror : stp->sd_rerror));
			if (!stp->sd_iocwait)
				stp->sd_flag &= ~STR2TIME;
			mutex_exit(&stp->sd_lock);
			untimeout(id);
			freemsg(bp);
			crfree(crp);
			return (error);
		}
	}
	if (!stp->sd_iocwait)
		stp->sd_flag &= ~STR2TIME;

	/*
	 * Have control of ioctl mechanism.
	 * Send down ioctl packet and wait for response.
	 */
	if (stp->sd_iocblk) {
		freemsg(stp->sd_iocblk);
		stp->sd_iocblk = NULL;
	}

	stp->sd_flag |= IOCWAIT;

	/*
	 * Assign sequence number.
	 */
	iocbp->ioc_id = stp->sd_iocid = getiocseqno();

	mutex_exit(&stp->sd_lock);
	untimeout(id);

	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STRDOIOCTL_PUT, "strdoioctl puts to:%X",
			stp->sd_wrq->q_next);
	putnext(stp->sd_wrq, bp);
	if (qready()) {
		runqueues();
	}

	/*
	 * Timed wait for acknowledgment.  The wait time is limited by the
	 * timeout value, which must be a positive integer (number of seconds
	 * to wait, or 0 (use default value of STRTIMOUT seconds), or -1
	 * (wait forever).  This will be awakened either by an ACK/NAK
	 * message arriving, the timer expiring, or the timer expiring
	 * on another ioctl waiting for control of the mechanism.
	 */
waitioc:
	mutex_enter(&stp->sd_lock);
	if (!(stp->sd_flag & STR3TIME) && strioc->ic_timout >= 0)
		id = timeout(str3time, (caddr_t) stp,
		    (strioc->ic_timout ? strioc->ic_timout: STRTIMOUT) * HZ);

	stp->sd_flag |= STR3TIME;
	/*
	 * If the reply has already arrived, don't sleep.  If awakened from
	 * the sleep, fail only if the reply has not arrived by then.
	 * Otherwise, process the reply.
	 */
	while (!stp->sd_iocblk) {
		if (stp->sd_flag & (STRDERR|STWRERR|STPLEX|STRHUP)) {
			error = ((stp->sd_flag & STPLEX) ? EINVAL :
			    (stp->sd_werror ? stp->sd_werror : stp->sd_rerror));
			stp->sd_flag &= ~STR3TIME;
			mutex_exit(&stp->sd_lock);
			if (strioc->ic_timout >= 0)
				untimeout(id);
			mutex_enter(&stp->sd_lock);
			stp->sd_flag &= ~IOCWAIT;
			cv_broadcast(&stp->sd_iocmonitor);
			mutex_exit(&stp->sd_lock);
			crfree(crp);
			return (error);
		}

		TRACE_0(TR_FAC_STREAMS_FR,
			TR_STRDOIOCTL_WAIT2,
			"strdoioctl sleeps awaiting reply");
		if (!cv_wait_sig(&stp->sd_monitor, &stp->sd_lock) ||
		    !(stp->sd_flag & STR3TIME))  {
			error = ((stp->sd_flag & STR3TIME) ? EINTR : ETIME);
			stp->sd_flag &= ~STR3TIME;
			bp = NULL;
			/*
			 * A message could have come in after we were scheduled
			 * but before we were actually run.
			 */
			if (stp->sd_iocblk) {
				bp = stp->sd_iocblk;
				stp->sd_iocblk = NULL;
			}
			mutex_exit(&stp->sd_lock);
			if (strioc->ic_timout >= 0)
				untimeout(id);
			mutex_enter(&stp->sd_lock);
			stp->sd_flag &= ~IOCWAIT;
			cv_broadcast(&stp->sd_iocmonitor);
			mutex_exit(&stp->sd_lock);
			if (bp) {
				if ((bp->b_datap->db_type == M_COPYIN) ||
				    (bp->b_datap->db_type == M_COPYOUT)) {
					if (bp->b_cont) {
						freemsg(bp->b_cont);
						bp->b_cont = NULL;
					}
					bp->b_datap->db_type = M_IOCDATA;
					resp = (struct copyresp *)bp->b_rptr;
					resp->cp_rval =
					    (caddr_t)1; /* failure */
					putnext(stp->sd_wrq, bp);
					if (qready()) {
						runqueues();
					}
				} else
					freemsg(bp);
			}
			crfree(crp);
			return (error);
		}
	}
	ASSERT(stp->sd_iocblk);
	TRACE_1(TR_FAC_STREAMS_FR,
		TR_STRDOIOCTL_ACK, "strdoioctl got reply:%X",
			bp->b_datap->db_type);
	bp = stp->sd_iocblk;
	stp->sd_iocblk = NULL;
	if ((bp->b_datap->db_type == M_IOCACK) ||
	    (bp->b_datap->db_type == M_IOCNAK)) {
		stp->sd_flag &= ~STR3TIME;
		mutex_exit(&stp->sd_lock);
		if (strioc->ic_timout >= 0)
			untimeout(id);
		mutex_enter(&stp->sd_lock);
		stp->sd_flag &= ~IOCWAIT;
		cv_broadcast(&stp->sd_iocmonitor);
		mutex_exit(&stp->sd_lock);
	}
	else
		mutex_exit(&stp->sd_lock);


	/*
	 * Have received acknowlegment.
	 */

	switch (bp->b_datap->db_type) {
	case M_IOCACK:
		/*
		 * Positive ack.
		 */
		iocbp = (struct iocblk *)bp->b_rptr;

		/*
		 * Set error if indicated.
		 */
		if (iocbp->ioc_error) {
			error = iocbp->ioc_error;
			break;
		}

		/*
		 * Set return value.
		 */
		*rvalp = iocbp->ioc_rval;

		/*
		 * Data may have been returned in ACK message (ioc_count > 0).
		 * If so, copy it out to the user's buffer.
		 */
		if (iocbp->ioc_count && !transparent) {
			if (strioc->ic_cmd == TCGETA ||
			    strioc->ic_cmd == TCGETS ||
			    strioc->ic_cmd == TIOCGETP ||
			    strioc->ic_cmd == LDGETT) {
				if (error = getiocd(bp, strioc->ic_dp,
				    copyflag, fmtp))
					break;
			} else if (error = getiocd(bp, strioc->ic_dp,
			    copyflag, (char *)NULL)) {
				break;
			}
		}
		if (!transparent) {
			if (len)	/* an M_COPYOUT was used with I_STR */
				strioc->ic_len = len;
			else
				strioc->ic_len = iocbp->ioc_count;
		}
		break;

	case M_IOCNAK:
		/*
		 * Negative ack.
		 *
		 * The only thing to do is set error as specified
		 * in neg ack packet.
		 */
		iocbp = (struct iocblk *)bp->b_rptr;

		error = (iocbp->ioc_error ? iocbp->ioc_error : EINVAL);
		break;

	case M_COPYIN:
		/*
		 * Driver or module has requested user ioctl data.
		 */
		reqp = (struct copyreq *)bp->b_rptr;
		fmtbp = bp->b_cont;
		bp->b_cont = NULL;
		if (reqp->cq_flag & RECOPY) {
			/* redo I_STR copyin with canonical processing */
			ASSERT(fmtbp);
			reqp->cq_size = strioc->ic_len;
			error = putiocd(bp, NULL, strioc->ic_dp,
			    copyflag, SE_SLEEP,
			    (fmtbp ? (char *)fmtbp->b_rptr : (char *)NULL));
			if (fmtbp)
				freeb(fmtbp);
		} else if (reqp->cq_flag & STRCANON) {
			/* copyin with canonical processing */
			ASSERT(fmtbp);
			error = putiocd(bp, NULL, reqp->cq_addr,
			    copyflag, SE_SLEEP,
			    (fmtbp ? (char *)fmtbp->b_rptr : (char *) NULL));
			if (fmtbp)
				freeb(fmtbp);
		} else {
			/* copyin raw data (i.e. no canonical processing) */
			error = putiocd(bp, NULL, reqp->cq_addr, copyflag,
			    SE_SLEEP, (char *)NULL);
		}
		if (error && bp->b_cont) {
			freemsg(bp->b_cont);
			bp->b_cont = NULL;
		}

		bp->b_wptr = bp->b_rptr + sizeof (struct copyresp);
		bp->b_datap->db_type = M_IOCDATA;
		resp = (struct copyresp *)bp->b_rptr;
		resp->cp_rval = (caddr_t)error;

		putnext(stp->sd_wrq, bp);
		if (qready()) {
			runqueues();
		}

		if (error) {
			if (strioc->ic_timout >= 0)
				untimeout(id);
			mutex_enter(&stp->sd_lock);
			stp->sd_flag &= ~(STR3TIME|IOCWAIT);
			cv_broadcast(&stp->sd_iocmonitor);
			mutex_exit(&stp->sd_lock);
			crfree(crp);
			return (error);
		}

		goto waitioc;

	case M_COPYOUT:
		/*
		 * Driver or module has ioctl data for a user.
		 */
		reqp = (struct copyreq *)bp->b_rptr;
		ASSERT(bp->b_cont);
		if (transparent) {
			taddr = reqp->cq_addr;
		} else {
			taddr = strioc->ic_dp;
			len = reqp->cq_size;
		}
		if (reqp->cq_flag & STRCANON) {
			/* copyout with canonical processing */
			if (fmtbp = bp->b_cont) {
				bp->b_cont = fmtbp->b_cont;
				fmtbp->b_cont = NULL;
			}
			error = getiocd(bp, taddr, copyflag,
			    (fmtbp ? (char *)fmtbp->b_rptr : (char *)NULL));
			if (fmtbp)
				freeb(fmtbp);
		} else {
			/* copyout raw data (i.e. no canonical processing) */
			error = getiocd(bp, taddr, copyflag, (char *)NULL);
		}
		freemsg(bp->b_cont);
		bp->b_cont = NULL;

		bp->b_wptr = bp->b_rptr + sizeof (struct copyresp);
		bp->b_datap->db_type = M_IOCDATA;
		resp = (struct copyresp *)bp->b_rptr;
		resp->cp_rval = (caddr_t)error;

		putnext(stp->sd_wrq, bp);
		if (qready()) {
			runqueues();
		}

		if (error) {
			if (strioc->ic_timout >= 0)
				untimeout(id);
			mutex_enter(&stp->sd_lock);
			stp->sd_flag &= ~(STR3TIME|IOCWAIT);
			cv_broadcast(&stp->sd_iocmonitor);
			mutex_exit(&stp->sd_lock);
			crfree(crp);
			return (error);
		}
		goto waitioc;

	default:
		ASSERT(0);
		break;
	}

	freemsg(bp);
	crfree(crp);
	return (error);
}

/*
 * For the SunOS keyboard driver.
 * Return the next available "ioctl" sequence number.
 * Exported, so that streams modules can send "ioctl" messages
 * downstream from their open routine.
 */
int
getiocseqno()
{
	int	i;

	mutex_enter(&strresources);
	i = ++ioc_id;
	mutex_exit(&strresources);
	return (i);
}

/*
 * Get the next message from the read queue.  If the message is
 * priority, STRPRI will have been set by strrput().  This flag
 * should be reset only when the entire message at the front of the
 * queue as been consumed.
 */
int
strgetmsg(vp, mctl, mdata, prip, flagsp, fmode, rvp)
	register struct vnode *vp;
	register struct strbuf *mctl;
	register struct strbuf *mdata;
	unsigned char *prip;
	int *flagsp;
	int fmode;
	rval_t *rvp;
{
	register struct stdata *stp;
	register mblk_t *bp, *nbp;
	mblk_t *savemp = NULL;
	mblk_t *savemptail = NULL;
	int n, bcnt;
	int done = 0;
	int flg = 0;
	int more = 0;
	int error = 0;
	char *ubuf;
	int mark;
	unsigned char pri;
	queue_t *q;
	int	tmp_error;

	ASSERT(vp->v_stream);
	stp = vp->v_stream;
	rvp->r_val1 = 0;

	if (error = straccess(stp, JCREAD))
		return (error);

	/* Possible race condition with stream head data, cheaper than locks */
	tmp_error = stp->sd_rerror;
	if (stp->sd_flag & (STRDERR|STPLEX)) {
		if (stp->sd_flag & STPLEX)
			return (EINVAL);
		if (tmp_error != 0)
			return (tmp_error);
	}

	switch (*flagsp) {
	case MSG_HIPRI:
		if (*prip != 0)
			return (EINVAL);
		break;

	case MSG_ANY:
	case MSG_BAND:
		break;

	default:
		return (EINVAL);
	}

	q = RD(stp->sd_wrq);
	mutex_enter(&stp->sd_lock);
	mark = 0;
	while (((*flagsp & MSG_HIPRI) && !(stp->sd_flag & STRPRI)) ||
	    ((*flagsp & MSG_BAND) && (!q->q_first ||
	    ((q->q_first->b_band < *prip) && !(stp->sd_flag & STRPRI)))) ||
	    !(bp = getq(q))) {
		/*
		 * If STRHUP, return 0 length control and data.
		 */
		if (stp->sd_flag & STRHUP) {
			mctl->len = mdata->len = 0;
			*flagsp = flg;
			mutex_exit(&stp->sd_lock);
			return (error);
		}
		if ((error = strwaitq(stp, GETWAIT, (off_t)0, fmode, &done)) ||
		    done) {
			mutex_exit(&stp->sd_lock);
			return (error);
		}
	}
	if (bp == stp->sd_mark) {
		mark = 1;
		stp->sd_mark = NULL;
	}

	if (bp->b_datap->db_type == M_PASSFP) {
		if (mark && !stp->sd_mark)
			stp->sd_mark = bp;
		putbq(q, bp);
		mutex_exit(&stp->sd_lock);
		return (EBADMSG);
	}
	mutex_exit(&stp->sd_lock);

	pri = bp->b_band;
	if (qready())
		runqueues();

	/*
	 * Set HIPRI flag if message is priority.
	 */
	if (stp->sd_flag & STRPRI)
		flg = MSG_HIPRI;
	else
		flg = MSG_BAND;

	/*
	 * First process PROTO or PCPROTO blocks, if any.
	 */
	if (mctl->maxlen >= 0 && bp && bp->b_datap->db_type != M_DATA) {
		bcnt = mctl->maxlen;
		ubuf = mctl->buf;
		while (bp && bp->b_datap->db_type != M_DATA && bcnt >= 0) {
			if ((n = MIN(bcnt, bp->b_wptr - bp->b_rptr)) &&
			    copyout((caddr_t)bp->b_rptr, ubuf, n)) {
				error = EFAULT;
				mutex_enter(&stp->sd_lock);
				stp->sd_flag &= ~STRPRI;
				mutex_exit(&stp->sd_lock);
				more = 0;
				freemsg(bp);
				goto getmout;
			}
			ubuf += n;
			bp->b_rptr += n;
			if (bp->b_rptr >= bp->b_wptr) {
				nbp = bp;
				bp = bp->b_cont;
				freeb(nbp);
			}
			if ((bcnt -= n) <= 0)
				break;
		}
		mctl->len = mctl->maxlen - bcnt;
	} else
		mctl->len = -1;


	if (bp && bp->b_datap->db_type != M_DATA) {
		/*
		 * More PROTO blocks in msg.
		 */
		more |= MORECTL;
		savemp = bp;
		while (bp && bp->b_datap->db_type != M_DATA) {
			savemptail = bp;
			bp = bp->b_cont;
		}
		savemptail->b_cont = NULL;
	}

	/*
	 * Now process DATA blocks, if any.
	 */
	if (mdata->maxlen >= 0 && bp) {
		bcnt = mdata->maxlen;
		ubuf = mdata->buf;
		while (bp && bcnt >= 0) {
			if ((n = MIN(bcnt, bp->b_wptr - bp->b_rptr)) &&
			    copyout((caddr_t)bp->b_rptr, ubuf, n)) {
				error = EFAULT;
				mutex_enter(&stp->sd_lock);
				stp->sd_flag &= ~STRPRI;
				mutex_exit(&stp->sd_lock);
				more = 0;
				freemsg(bp);
				goto getmout;
			}
			ubuf += n;
			bp->b_rptr += n;
			if (bp->b_rptr >= bp->b_wptr) {
				nbp = bp;
				bp = bp->b_cont;
				freeb(nbp);
			}
			if ((bcnt -= n) <= 0)
				break;
		}
		mdata->len = mdata->maxlen - bcnt;
	} else
		mdata->len = -1;

	if (bp) {			/* more data blocks in msg */
		more |= MOREDATA;
		if (savemp)
			savemptail->b_cont = bp;
		else
			savemp = bp;
	}

	mutex_enter(&stp->sd_lock);
	if (savemp) {
		savemp->b_band = pri;
		if (mark && !stp->sd_mark) {
			savemp->b_flag |= MSGMARK;
			stp->sd_mark = savemp;
		}
		putbq(q, savemp);
	} else {
		stp->sd_flag &= ~STRPRI;
	}
	mutex_exit(&stp->sd_lock);

	*flagsp = flg;
	*prip = pri;

	/*
	 * Getmsg cleanup processing - if the state of the queue has changed
	 * some signals may need to be sent and/or poll awakened.
	 */
getmout:
	while (bp = getq(q)) {
		if (bp->b_datap->db_type == M_SIG) {
			strsignal(stp, *bp->b_rptr, (long)bp->b_band);
			freemsg(bp);
			if (qready())
				runqueues();
		} else {
			putbq(q, bp);
			break;
		}
	}

	/*
	 * If we have just received a high priority message and a
	 * regular message is now at the front of the queue, send
	 * signals in S_INPUT processes and wake up processes polling
	 * on POLLIN.
	 */
	if ((bp = q->q_first) && !(bp->b_flag & MSGNOGET) &&
	    !(stp->sd_flag & STRPRI)) {
	    if (flg & MSG_HIPRI) {
		mutex_enter(&stp->sd_lock);
		if (stp->sd_sigflags & S_INPUT)
			strsendsig(stp->sd_siglist, S_INPUT, (long)bp->b_band);
		if (bp->b_band == 0) {
		    if (stp->sd_sigflags & S_RDNORM)
			    strsendsig(stp->sd_siglist, S_RDNORM, 0L);
		} else {
		    if (stp->sd_sigflags & S_RDBAND)
			    strsendsig(stp->sd_siglist, S_RDBAND,
				(long)bp->b_band);
		}
		mutex_exit(&stp->sd_lock);
		pollwakeup(&stp->sd_pollist, POLLIN);
		if (bp->b_band == 0) {
			pollwakeup(&stp->sd_pollist, POLLRDNORM);
		} else {
			pollwakeup(&stp->sd_pollist, POLLRDBAND);
		}
	    } else {
		if (pri != bp->b_band) {
		    mutex_enter(&stp->sd_lock);
		    if (bp->b_band == 0) {
			if (stp->sd_sigflags & S_RDNORM)
				strsendsig(stp->sd_siglist, S_RDNORM, 0L);
		    } else {
			if (stp->sd_sigflags & S_RDBAND)
				strsendsig(stp->sd_siglist, S_RDBAND,
				    (long)bp->b_band);
		    }
		    mutex_exit(&stp->sd_lock);
		    pollwakeup(&stp->sd_pollist, POLLIN);
		    if (bp->b_band == 0) {
			pollwakeup(&stp->sd_pollist, POLLRDNORM);
		    } else {
			pollwakeup(&stp->sd_pollist, POLLRDBAND);
		    }
		}
	    }
	}
	rvp->r_val1 = more;
	return (error);
}

/*
 * Put a message downstream.
 */
int
strputmsg(vp, mctl, mdata, pri, flag, fmode)
	register struct vnode *vp;
	register struct strbuf *mctl;
	register struct strbuf *mdata;
	unsigned char pri;
	register flag;
	int fmode;
{
	register struct stdata *stp;
	mblk_t *mp;
	register long msgsize;
	long rmin, rmax;
	int error, done;
	struct uio uio;
	struct iovec iov;
	int strmakemsg();

	ASSERT(vp->v_stream);
	stp = vp->v_stream;
#ifdef C2_AUDIT
	if (audit_active)
		audit_strputmsg(vp, mctl, mdata, pri, flag, fmode);
#endif

	if (error = straccess(stp, JCWRITE))
		return (error);
	if (stp->sd_flag & STPLEX)
		return (EINVAL);
	if (stp->sd_flag & (STRHUP|STWRERR)) {
		if (stp->sd_flag & STRSIGPIPE)
			tsignal(curthread, SIGPIPE);
		return (stp->sd_werror);
	}

	/*
	 * firewall - don't use too much memory
	 */

	if (strthresh && (Strcount > strthresh) && !suser(CRED()))
		return (ENOSR);

	/*
	 * Check for legal flag value.
	 */
	switch (flag) {
	case MSG_HIPRI:
		if ((mctl->len < 0) || (pri != 0))
			return (EINVAL);
		break;
	case MSG_BAND:
		break;

	default:
		return (EINVAL);
	}

	TRACE_1(TR_FAC_STREAMS_FR, TR_STRPUTMSG_IN,
		"strputmsg in:q %X", stp->sd_wrq);

	/* get these values from those cached in the stream head */
	ASSERT (stp->sd_qn_maxpsz != (INFPSZ - 1));	/* Initialized? */
	mutex_enter(QLOCK(stp->sd_wrq));
	rmin = stp->sd_qn_minpsz;
	rmax = stp->sd_qn_maxpsz;
	mutex_exit(QLOCK(stp->sd_wrq));

	/*
	 * Make sure ctl and data sizes together fall within the
	 * limits of the max and min receive packet sizes and do
	 * not exceed system limit.
	 */
	ASSERT((rmax >= 0) || (rmax == INFPSZ));
	if (rmax == 0) {
		return (ERANGE);
	}
	if (strmsgsz != 0) {
		if (rmax == INFPSZ)
			rmax = strmsgsz;
		else
			rmax = MIN(strmsgsz, rmax);
	}
	if ((msgsize = mdata->len) < 0) {
		msgsize = 0;
		rmin = 0;	/* no range check for NULL data part */
	}
	if ((msgsize < rmin) ||
	    ((msgsize > rmax) && (rmax != INFPSZ)) ||
	    (mctl->len > strctlsz)) {
		return (ERANGE);
	}

	/*
	 *  if a message is being "held" awaiting possible consolidation,
	 *  send it downstream before proceeding. Don't need to do canput
	 *  as must have been OK to be put there in the first place
	 */
	delayed_write(stp->sd_wrq);
	mutex_enter(&stp->sd_lock);
	while (!(flag & MSG_HIPRI) && !bcanputnext(stp->sd_wrq, pri)) {
	    TRACE_2(TR_FAC_STREAMS_FR, TR_STRPUTMSG_WAIT,
		"strputmsg wait:q %X waits pri %d", stp->sd_wrq, pri);
	    if ((error = strwaitq(stp, WRITEWAIT, (off_t) 0, fmode, &done)) ||
		done) {
			mutex_exit(&stp->sd_lock);
			TRACE_3(TR_FAC_STREAMS_FR, TR_STRPUTMSG_OUT,
				"strputmsg out:q %X out %d error %d",
				stp->sd_wrq, 0, error);
			return (error);
	    }
	    TRACE_1(TR_FAC_STREAMS_FR, TR_STRPUTMSG_WAKE,
			"strputmsg wake:q %X wakes", stp->sd_wrq);
	}
	mutex_exit(&stp->sd_lock);

	iov.iov_base = mdata->buf;
	iov.iov_len = mdata->len;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_loffset = 0;
	uio.uio_segflg = UIO_USERSPACE;
	uio.uio_fmode = 0;
	uio.uio_resid = iov.iov_len;
	if ((error = strmakemsg(mctl, mdata->len, &uio, stp,
					(long)flag, &mp)) || !mp) {
		TRACE_3(TR_FAC_STREAMS_FR, TR_STRPUTMSG_OUT,
			"strputmsg out:q %X out %d error %d",
			stp->sd_wrq, 1, error);
		return (error);
	}
	mp->b_band = pri;

	/*
	 * Put message downstream.
	 */
	putnext(stp->sd_wrq, mp);
	if (qready())
		runqueues();
	TRACE_3(TR_FAC_STREAMS_FR, TR_STRPUTMSG_OUT,
		"strputmsg out:q %X out %d error %d", stp->sd_wrq, 2, 0);
	return (0);
}

/*
 * Determines whether the necessary conditions are set on a stream
 * for it to be readable, writeable, or have exceptions.
 */
int
strpoll(stp, events, anyyet, reventsp, phpp)
	register struct stdata *stp;
	short events;
	int anyyet;
	short *reventsp;
	struct pollhead **phpp;
{
	register short retevents = 0;
	register mblk_t *mp;
	qband_t *qbp;
	long sd_flags = stp->sd_flag;

	if (sd_flags & STPLEX) {
		*reventsp = POLLNVAL;
		return (0);
	}
	if (((events & (POLLIN | POLLRDNORM | POLLRDBAND | POLLPRI)) &&
	    (sd_flags & STRDERR)) ||
	    ((events & (POLLOUT | POLLWRNORM | POLLWRBAND)) &&
	    (sd_flags & STWRERR))) {
		*reventsp = POLLERR;
		return (0);
	}
	claimq(stp->sd_wrq);
	if (sd_flags & STRHUP) {
		retevents |= POLLHUP;
	} else if (events & (POLLWRNORM | POLLWRBAND)) {
		register queue_t *tq;
		queue_t	*mate = NULL;
		queue_t	*qp;

		tq = qp = stp->sd_wrq->q_next;
		while (tq->q_next && !tq->q_qinfo->qi_srvp) {
			if (mate == NULL &&
			    STREAM(qp) != STREAM(tq)) {
				mate = tq;
				mutex_enter(SQLOCK(mate->q_syncq));
			}
			tq = tq->q_next;
		}
		mutex_enter(QLOCK(tq));
		if (events & POLLWRNORM) {
			ASSERT(MUTEX_HELD(QLOCK(tq)));
			if (tq->q_flag & QFULL)
				/* ensure backq svc procedure runs */
				tq->q_flag |= QWANTW;
			else
				retevents |= POLLOUT;
		}
		if (events & POLLWRBAND) {
			ASSERT(MUTEX_HELD(QLOCK(tq)));
			qbp = tq->q_bandp;
			if (qbp) {
				while (qbp) {
					if (qbp->qb_flag & QB_FULL)
						qbp->qb_flag |= QB_WANTW;
					else
						retevents |= POLLWRBAND;
					qbp = qbp->qb_next;
				}
			} else {
				retevents |= POLLWRBAND;
			}
		}
		mutex_exit(QLOCK(tq));
		if (mate)
			mutex_exit(SQLOCK(mate->q_syncq));
	}

	mutex_enter(QLOCK(stp->sd_wrq));
	mp = RD(stp->sd_wrq)->q_first;
	if (sd_flags & STRPRI) {
		ASSERT(mp != NULL);
		if (events & POLLPRI)
			retevents |= POLLPRI;
	} else if (events & (POLLRDNORM | POLLRDBAND | POLLIN)) {
		while (mp) {
			if ((events & POLLRDNORM) && (mp->b_band == 0))
				retevents |= POLLRDNORM;
			if ((events & POLLRDBAND) && (mp->b_band > 0))
				retevents |= POLLRDBAND;
			if (events & POLLIN)
				retevents |= POLLIN;

			/*
			 * MSGNOGET is really only to make poll return
			 * the intended events when the module is really
			 * holding onto the data.  Yeah, it's a hack and
			 * we need a better solution.
			 */
			if (mp->b_flag & MSGNOGET)
				mp = mp->b_next;
			else
				break;
		}
	}
	mutex_exit(QLOCK(stp->sd_wrq));
	releaseq(stp->sd_wrq);

	*reventsp = retevents;
	if (retevents) {
		return (0);
	}

	/*
	 * If poll() has not found any events yet, set up event cell
	 * to wake up the poll if a requested event occurs on this
	 * stream.  Check for collisions with outstanding poll requests.
	 */
	if (!anyyet) {
		*phpp = &stp->sd_pollist;
	}
	return (0);
}
