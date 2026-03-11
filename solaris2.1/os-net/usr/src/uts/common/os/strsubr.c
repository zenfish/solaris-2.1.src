/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)strsubr.c	1.47	92/09/18 SMI"
/*	From:	SVr4.0	"kernel:os/strsubr.c	1.37"		*/

#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/signal.h>
#include <sys/proc.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/vnode.h>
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
#include <sys/procset.h>
#include <sys/session.h>
#include <sys/tuneable.h>
#include <sys/map.h>
#include <sys/kmem.h>
#include <sys/siginfo.h>
#include <sys/vtrace.h>
#include <sys/debug.h>

/* KPERF is for kernel perf. measurment tools */

#ifdef KPERF
#include <sys/disp.h>
#endif /* KPERF */

/*
 * WARNING:
 * The variables and routines in this file are private, belonging
 * to the STREAMS subsystem.  These should not be used by modules
 * or drivers.  Compatibility will not be guaranteed.
 */

#define	ncopyin(A, B, C, D)	copyin(A, B, C)		/* temporary */
#define	ncopyout(A, B, C, D)	copyout(A, B, C)	/* temporary */

/*
 * Strcount is protected by strmsglock so the buffer allocator
 * doesn't have to acquire both strmsglock *and* the strresources lock.
 */
#define	STRCOUNTINC(size)	{mutex_enter(&strmsglock); \
	Strcount += size; mutex_exit(&strmsglock); }

/*
 * Id value used to distinguish between different multiplexor links.
 */
static long lnk_id;

/*
 * Queue scheduling control variables.
 */
char qrunflag;			/* set iff queues are enabled */
struct queue *qhead;		/* head of queues to run */
struct queue *qtail;		/*  last queue */
kcondvar_t services_to_run;	/* wake up background service thread */
kmutex_t service_queue;		/* protects qhead, qtail.  used with */
				/* services_to_run to dispatch threads */
kcondvar_t free_external_buf;	/* dispatches liberator thread */
kmutex_t callback_frees;	/* protects queue of freebs */
kthread_id_t  liberator;
struct free_rtn *frees;
char strbcwait;			/* bufcall functions waiting */
char strbcflag;			/* bufcall functions ready to go */
struct bclist	strbcalls;	/* list of waiting bufcalls */
kmutex_t	bcall_lock;	/* keeps bufcall list consistent */
kmutex_t	bcall_monitor;	/* sleep/wakeup style monitor */
int strscanflag;		/* true when strscan timeout is pending */
kmutex_t	muxifier;	/* single-threads multiplexor creation */
kthread_id_t	bkgrnd_thread;
extern	void	mhsteal();

/*
 * Outer perimeter - this is a linked list of outer syncqs that are handed of
 * to the become_writer_thread for it to process.
 */
struct writer_work {
	struct writer_work	*ww_next;
	syncq_t			*ww_outer;
};
struct writer_work	*writer_work, *writer_tail;
kmutex_t	writer_lock;
kcondvar_t	writer_wait;
kthread_id_t	writer_thread;

struct	strstat strst;		/* Streams statistics structure */
kmutex_t strmsglock;		/* streams allocb buffer lock */

static struct seinfo *sefreelist;
static struct mux_node *mux_nodes;	/* mux info for cycle checking */
#define	SECACHE 10
static struct seinfo Secache[SECACHE];	/* emergency cache of seinfo's	*/
					/* in case memory runs out	*/
static struct seinfo *secachep;		/* cache list head		*/
struct strinfo Strinfo[NDYNAMIC];	/* dynamic resource info	*/
long Strcount;				/* count of streams resources	*/
					/* in bytes			*/
kmutex_t strresources;			/* protects global resources */

extern struct qinit strdata;
extern struct qinit stwdata;
extern ulong kmem_avail();
extern int mhsize;

static void	runservice();
void	runbufcalls();
queue_t	*dq_service();
void	background();
void	freebs();
static syncq_t *idx_to_syncq(int);
static syncq_t *new_syncq(void);
static void free_syncq(syncq_t *);
static void outer_insert(syncq_t *outer, syncq_t *sq);
static void outer_remove(syncq_t *outer, syncq_t *sq);
static void become_writer_thread(void);
static void write_now(syncq_t *outer);
static void queue_writer_work(syncq_t *outer);




kmutex_t world_of_syncqs;
extern syncq_t	*outer_perimeter[];
#ifdef TRACE
int	enqueued;		/* count of enqueued services */
#endif /* TRACE */

static void	blocksq(syncq_t *, u_long, int);
static void	unblocksq(syncq_t *, u_long, int);
static syncql_t	*build_sqlist(queue_t *, struct stdata *);
static void	free_sqlist(syncql_t *);

/*
 * for unsafe modules/drivers
 */

/*
 * Init routine run from main at boot time.
 */
void
strinit()
{
	register i;
	extern classfuncs_t kthread_ops;

	/*
	 * The current allocator assumes that mhsize
	 * is a multiple of doublewords to ensure that
	 * the returned buffer is always doubleword aligned.
	 */
	ASSERT((mhsize % sizeof (double)) == 0);

	/*
	 * set up seinfo cache (if memory runs out, we need a few of
	 * these so things have a chance to recover)
	 */
	sefreelist = NULL;
	for (i = 0; i < SECACHE; ++i) {
		Secache[i].s_next = secachep;
		secachep = &Secache[i];
	}

	/*
	 * Set up mux_node structures.
	 */
	if ((mux_nodes =
	    (struct mux_node *)kmem_alloc((sizeof (struct mux_node) * devcnt),
	    KM_NOSLEEP)) == NULL)
		cmn_err(CE_PANIC, "Could not allocate space for mux_nodes\n");
	for (i = 0; i < devcnt; i++) {
		mux_nodes[i].mn_imaj = i;
		mux_nodes[i].mn_indegree = 0;
		mux_nodes[i].mn_originp = NULL;
		mux_nodes[i].mn_startp = NULL;
		mux_nodes[i].mn_outp = NULL;
		mux_nodes[i].mn_flags = 0;
	}
	/*
	 * get all locks in place before threads start to run
	 */
	mutex_init(&bcall_lock, "bufcall event list", MUTEX_DEFAULT, NULL);
	mutex_init(&bcall_monitor, "sleep/wakeup style monitor",
			MUTEX_DEFAULT, NULL);
	mutex_init(&strmsglock, "streams msg buffer", MUTEX_DEFAULT, NULL);
	mutex_init(&strresources, "misc streams resources",
			MUTEX_DEFAULT, NULL);
	mutex_init(&callback_frees, "esballoc()ed frees", MUTEX_DEFAULT, NULL);
	mutex_init(&service_queue, "service queue", MUTEX_DEFAULT, NULL);
	mutex_init(&muxifier, "mux race breaker", MUTEX_DEFAULT, NULL);
	cv_init(&services_to_run, "wake up service threads", CV_DEFAULT, NULL);
	cv_init(&free_external_buf, "esballoc'ed buffer callbacks",
			CV_DEFAULT, NULL);
	mutex_init(&writer_lock, "writer work lock", MUTEX_DEFAULT, NULL);
	cv_init(&writer_wait, "writer work semaphore", CV_DEFAULT, NULL);

	/*
	 * Every so often we give msg memory back to the system.
	 */
	timeout(mhsteal, 0, 120 * HZ);

	/*
	 * XXX create nprocs worth of service threads
	 */
	bkgrnd_thread = thread_create(NULL, 2 * NBPG, background, 0, 0, &p0,
		TS_RUN, 60);
	if (bkgrnd_thread == (kthread_id_t)NULL)
		cmn_err(CE_PANIC, "strinit:thread_create() failed\n");
	liberator = thread_create(NULL, 2 * NBPG, freebs, 0, 0, &p0,
		TS_RUN, 60);
	if (liberator == (kthread_id_t)NULL)
		cmn_err(CE_PANIC, "strinit:thread_create() failed\n");
	writer_thread = thread_create(NULL, 2 * NBPG, become_writer_thread,
		0, 0, &p0, TS_RUN, 60);
	if (writer_thread == (kthread_id_t)NULL)
		cmn_err(CE_PANIC, "strinit:thread_create() failed\n");
}

/*
 * Send SIGPOLL signal to all processes registered on the given signal
 * list that want a signal for the specified event.  Always called
 * with exclusive access to siglist.
 */
void
strsendsig(siglist, event, data)
	register struct strevent *siglist;
	register event;
	long data;
{
	struct strevent *sep;
	k_siginfo_t info;

	info.si_signo = SIGPOLL;
	info.si_errno = 0;
	for (sep = siglist; sep; sep = sep->se_next) {
		if (sep->se_events & event) {
			switch (event) {
			case S_INPUT:
				info.si_code = POLL_IN;
				info.si_band = data;
				goto addq;

			case S_OUTPUT:
				info.si_code = POLL_OUT;
				info.si_band = data;
				goto addq;

			case S_HIPRI:
				info.si_code = POLL_PRI;
				info.si_band = 0;
				goto addq;

			case S_MSG:
				info.si_code = POLL_MSG;
				info.si_band = data;
				goto addq;

			case S_ERROR:
				info.si_code = POLL_ERR;
				info.si_band = 0;
				info.si_errno = (int)data;
				goto addq;

			case S_HANGUP:
				info.si_code = POLL_HUP;
				info.si_band = 0;
addq:
				TRACE_3(TR_FAC_STREAMS_FR,
					TR_STRSENDSIG,
				    "strsendsig:addq %X code %X band %X",
				    sep->se_procp, info.si_code, info.si_band);
				mutex_enter(&sep->se_procp->p_lock);
				sigaddq(sep->se_procp, NULL, &info, KM_NOSLEEP);
				mutex_exit(&sep->se_procp->p_lock);
				break;

			case S_RDBAND:
				if (sep->se_events & S_BANDURG) {
					psignal(sep->se_procp, SIGURG);
					break;
				}
				/* Fall through */

			case S_RDNORM:
			case S_WRBAND:
				psignal(sep->se_procp, SIGPOLL);
				break;

			default:
				cmn_err(CE_PANIC,
				    "strsendsig: unknown event %x\n", event);
			}
		}
	}
}


/*
 * Post the given ET_STREAM type event to the event queues
 * on sd_eventlist.
 */
void
strevpost(stp, event, data)
	struct stdata *stp;
	register int event;
	long data;
{
}

/*
 * Post the given ET_DRIVER type event to the given event
 * queue.  mp is an M_EVENT/M_PCEVENT message block pointer.
 */
void
strdrpost(mp)
	mblk_t *mp;
{
}

/*
 * Attach a stream device or module.
 * qp is a read queue; the new queue goes in so its next
 * read ptr is the argument, and the write queue corresponding
 * to the argument points to this queue.  Return 0 on success,
 * or a non-zero errno on failure.
 */
int
qattach(qp, devp, flag, table, idx, crp)
	register queue_t *qp;
	dev_t *devp;
	int flag;
	int table;
	int idx;
	cred_t *crp;
{
	register queue_t *rq;
	struct streamtab *qinfop;
	int sflg;
	int error = 0;
	int qflag;
	syncq_t	*outer;

	ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	if ((rq = allocq()) == NULL)
		return (ENXIO);
	if (table == CDEVSW) {

		qflag = devopsp[idx]->devo_cb_ops->cb_flag;
		qinfop = STREAMSTAB(idx);
		sflg = 0;
	} else {
		ASSERT(table == FMODSW);
		qflag = fmodsw[idx].f_flag;
		qinfop = fmodsw[idx].f_str;
		sflg = MODOPEN;
	}
	if (qflag & D_OLD) {
		rq->q_flag |= QOLD;
		WR(rq)->q_flag |= QOLD;
	}
	switch (qflag & D_MTSAFETY_MASK) {
	case D_MTSAFE|D_MTOUTPERIM:
	case D_MTSAFE :
		rq->q_flag |= QMTSAFE;
		WR(rq)->q_flag |= QMTSAFE;
		break;
	case D_MTPERQ|D_MTOUTPERIM:
	case D_MTPERQ :
		rq->q_flag |= QPERQ;
		WR(rq)->q_flag |= QPERQ;
		break;
	case D_MTQPAIR|D_MTOUTPERIM:
	case D_MTQPAIR :
		rq->q_flag |= QPAIR;
		WR(rq)->q_flag |= QPAIR;
		break;
	case D_MTPERMOD:
		rq->q_flag |= QPERMOD;
		WR(rq)->q_flag |= QPERMOD;
		break;
	case 0 :	/* unsafe driver */
		rq->q_flag |= QUNSAFE;
		WR(rq)->q_flag |= QUNSAFE;
		break;
	default:
		cmn_err(CE_CONT,
			"stropen: bad MT flags in f_flag/cb_flag: 0x%x",
			qflag & D_MTSAFETY_MASK);
		return (EINVAL);
	}
	if (qflag & D_MTOUTPERIM) {
		rq->q_flag |= QMTMOD;
		WR(rq)->q_flag |= QMTMOD;
	}

	TRACE_2(TR_FAC_STREAMS_FR, TR_QATTACH_FLAGS,
		"qattach:qflag == %X(%X)", qflag, *devp);
	qflag = rq->q_flag;
	STREAM(rq) = STREAM(WR(rq)) = STREAM(qp);
	/* setq might sleep in kmem_alloc - avoid holding locks. */
	setq(rq, qinfop->st_rdinit, qinfop->st_wrinit);
	rq->q_flag |= QWANTR;
	WR(rq)->q_flag |= QWANTR;

	/*
	 * Open the attached module or driver.
	 */
	if (rq->q_flag & QUNSAFE) {
		/*
		 * Do not do an enterq on the queue since
		 * that would prevent entry of the put and svc procedures
		 * during a sleep() in the open. Instead we do all what enterq
		 * does except setting SQ_EXCL.
		 */
		claimq(rq);
		mutex_enter(&unsafe_driver);
		insertq(STREAM(qp), rq);
		outer = NULL;
	} else {
		/*
		 * If there is an outer perimeter get exclusive access during
		 * the open procedure.
		 * Bump up the reference count on the queue.
		 */
		if ((outer = rq->q_syncq->sq_outer) != NULL)
			outer_enter(outer, rq->q_syncq, SQ_GOAWAY);
		enterq(rq);
		blockq(rq);
	}

	if (rq->q_flag & QOLD) {
		if ((cmpdev(*devp) == NODEV) ||
		    ((*rq->q_qinfo->qi_qopen)(rq, cmpdev(*devp), flag, sflg) ==
		    OPENFAIL)) {
			if ((rq->q_flag & QUNSAFE)) {
				removeq(rq);
				rq->q_next = NULL; WR(rq)->q_next = NULL;
				releaseq(rq);
				mutex_exit(&unsafe_driver);
			} else {
				unblockq(rq);
				if (outer != NULL)
					outer_exit(outer, rq->q_syncq);
				leaveq(rq);
			}
			ASSERT(rq->q_next == NULL ||
				backq(WR(rq))->q_next == WR(rq));
			ASSERT(WR(rq)->q_next == NULL ||
				backq(rq)->q_next == rq);
			rq->q_next = NULL; WR(rq)->q_next = NULL;
			qdetach(rq, 0, 0, crp);
			if ((error = ttolwp(curthread)->lwp_error) == 0)
	/* XXX */
				error = ENXIO;
			return (error);
		}
	} else {
		if (error =
		    (*rq->q_qinfo->qi_qopen)(rq, devp, flag, sflg, crp)) {
			if (rq->q_flag & QUNSAFE) {
				removeq(rq);
				rq->q_next = NULL; WR(rq)->q_next = NULL;
				releaseq(rq);
				mutex_exit(&unsafe_driver);
			} else {
				unblockq(rq);
				if (outer != NULL)
					outer_exit(outer, rq->q_syncq);
				leaveq(rq);
			}
			ASSERT(rq->q_next == NULL ||
				backq(WR(rq))->q_next == WR(rq));
			ASSERT(WR(rq)->q_next == NULL ||
				backq(rq)->q_next == rq);
			rq->q_next = NULL; WR(rq)->q_next = NULL;
			qdetach(rq, 0, 0, crp);
			return (error);
		}
	}
	if (rq->q_flag & QUNSAFE) {
		releaseq(rq);
		mutex_exit(&unsafe_driver);
	} else {
		if (outer != NULL)
			outer_exit(outer, rq->q_syncq);
		leaveq(rq);
	}
	ASSERT(qprocsareon(rq));
	ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	return (0);
}

/*
 * Handle second open of stream.  For modules, set the
 * last argument to MODOPEN and do not pass any open flags.
 * Ignore dummydev since this is not the first open.
 */
int
qreopen(qp, devp, flag, crp)
	queue_t	*qp;
	dev_t *devp;
	int flag;
	cred_t *crp;
{
	int	error;
	syncq_t	*outer;
	dev_t dummydev;

	ASSERT(qp->q_flag & QREADR);
	outer = qp->q_syncq->sq_outer;
	if (outer != NULL)
		outer_enter(outer, qp->q_syncq, SQ_GOAWAY);
	enterq(qp);
	if (qp->q_flag & QOLD) {	/* old interface */
		dev_t oldev;

		/*
		 * check if dev is too large for old interface
		 */
		if ((oldev = cmpdev(*devp)) == NODEV){
			if (outer != NULL)
				outer_exit(outer, qp->q_syncq);
			leaveq(qp);
			return (ENXIO);
		}
		if ((*qp->q_qinfo->qi_qopen)(qp, oldev, (qp->q_next ? 0 : flag),
		    (WR(qp)->q_next ? MODOPEN : 0), crp) == OPENFAIL) {
			/* XXX */
			if ((error = ttolwp(curthread)->lwp_error) == 0)
				error = ENXIO;
			if (outer != NULL)
				outer_exit(outer, qp->q_syncq);
			leaveq(qp);
			mutex_enter(&STREAM(qp)->sd_lock);
			STREAM(qp)->sd_flag |= STREOPENFAIL;
			mutex_exit(&STREAM(qp)->sd_lock);
			return (error);
		}
	} else {			/* new interface */
		dummydev = *devp;
		if (error = ((*qp->q_qinfo->qi_qopen)(qp, &dummydev,
			(WR(qp)->q_next ? 0 : flag),
			(WR(qp)->q_next ? MODOPEN : 0), crp))) {
			if (outer != NULL)
				outer_exit(outer, qp->q_syncq);
			leaveq(qp);
			mutex_enter(&STREAM(qp)->sd_lock);
			qp->q_stream->sd_flag |= STREOPENFAIL;
			mutex_exit(&STREAM(qp)->sd_lock);
			return (error);
		}
	}
	if (outer != NULL)
		outer_exit(outer, qp->q_syncq);
	leaveq(qp);

	/*
	 * successful MT-safe driver open should
	 * have done qprocson()
	 */
#ifndef LOCKNEST
	ASSERT(qprocsareon(RD(qp)));
#else
	qprocson(RD(qp));
#endif /* LOCKNEST */
	return (0);
}

/*
 * Detach a stream module or device.
 * If clmode == 1 then the module or driver was opened and its
 * close routine must be called.  If clmode == 0, the module
 * or driver was never opened or the open failed, and so its close
 * should not be called.
 */
void
qdetach(qp, clmode, flag, crp)
	register queue_t *qp;
	int clmode;
	int flag;
	cred_t *crp;
{
	syncq_t	* outer;

	ASSERT(STREAM(qp)->sd_flag & (STRCLOSE|STWOPEN|STRPLUMB));
	ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	outer = qp->q_syncq->sq_outer;

	if (qready())
		runqueues();

	if (clmode) {
		/* Get exclusive access at the outer perimeter */
		if (outer != NULL)
			outer_enter(outer, qp->q_syncq, SQ_GOAWAY);

		if (qp->q_flag & QUNSAFE) {
			/*
			 * Do not do an enterq on the queue
			 * since that would prevent entry of the put and svc
			 * procedures during a sleep() in the close. Instead
			 * we do everything that enterq does except setting
			 * SQ_EXCL.
			 * Special code in put, putnext and enterq make sure
			 * that no thread can accidentally enter when when
			 * drop the unsafe driver lock after blocking the
			 * queue.
			 */
			mutex_enter(&unsafe_driver);
			claimq(qp);
		} else
			enterq(qp);

		if (qp->q_flag & QOLD) {
			(*qp->q_qinfo->qi_qclose)(qp, flag);
		} else {
			(*qp->q_qinfo->qi_qclose)(qp, flag, crp);
		}
		if (outer != NULL)
			outer_exit(outer, qp->q_syncq);
		if (qp->q_flag & QUNSAFE) {
			syncq_t	*sq;

			ASSERT(UNSAFE_DRIVER_LOCK_HELD());
			/*
			 * Need to set SQ_BLOCKED to make put, putnext and
			 * enterq notice that they can't enter the queue
			 * when the unsafe_driver lock is dropped.
			 * It is not possible to use blockq() since it would
			 * drop unsafe_driver while waiting and we need to
			 * prevent entry into the queue before unsafe_driver
			 * is released.
			 *
			 * If there are threads blocked on the unsafe_driver
			 * lock in enterq or put* this implies that sq_count is
			 * greater than one. Thus removeq will drop the
			 * unsafe_driver lock and cv_wait until sq_count
			 * goes down to 1. This will cause enterq to do a
			 * leaveq and retry the entry causing it to wait
			 * for SQ_BLOCKED to be reset. The put* routines
			 * will put the message on the syncq and than leave the
			 * queue. The net effect is that removeq will succeed
			 * when all the put* calls are gone but with a possible
			 * thread blocked in enterq. The only thread calling
			 * enterq should be runservice which are handled
			 * separately below.
			 *
			 * Note: this assumes that unsafe drivers have
			 * one syncq per pair of queues (i.e. this will break
			 * if e.g. there were a single system-wide unsafe
			 * syncq.)
			 */
			sq = qp->q_syncq;
			mutex_enter(SQLOCK(sq));
			ASSERT((sq->sq_flags & SQ_BLOCKED) == 0);
			sq->sq_flags |= SQ_BLOCKED;
			mutex_exit(SQLOCK(sq));
			/*
			 * do for the queue what qprocsoff() did for
			 * its safe brethren:  disable qenable(),
			 * half-remove queue from stream.
			 */
			disable_svc(qp);
			removeq(qp);
			/*
			 * Do the missing piece to make it appear like we've
			 * done an enterq. Since sq_count == 1 (for this
			 * thread) and SQ_BLOCKED has been set it is not
			 * possible for SQ_EXCL to be set at this point.
			 * (It can not be set until after the unblockq below.)
			 */
			mutex_enter(SQLOCK(sq));
			ASSERT((sq->sq_flags & SQ_EXCL) == 0);
			sq->sq_flags |= SQ_EXCL;
			mutex_exit(SQLOCK(sq));
		}
		leaveq(qp);
	} else {
		/*
		 * qi_qopen failed - set SQ_BLOCKED so that we can unblockq
		 * later. blockq requires one claim on the queue which why
		 * we have to claimq/releaseq.
		 */
		ASSERT(qp->q_next == NULL && WR(qp)->q_next == NULL);
		claimq(qp);
		blockq(qp);
		releaseq(qp);
	}

	/*
	 * remove it from the service queue, if it is there.
	 */
	remove_runlist(qp);

	ASSERT(qp->q_syncq->sq_flags & SQ_BLOCKED &&
		WR(qp)->q_syncq->sq_flags & SQ_BLOCKED);

	/*
	 * Allow any threads blocked in enterq to proceed and discover
	 * the QWCLOSE is set.
	 * Note: This assumes that all users of enterq check QWCLOSE.
	 * Currently runservice is the only enterq that can happen
	 * after removeq has finished.
	 * Remove the messages on the syncq otherwise unblockq will
	 * drain these syncqs causing the put procedures to be called.
	 */
	if (qp->q_flag & QUNSAFE) {
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD());
		mutex_enter(&unsafe_driver);
	}
	flush_syncq(qp->q_syncq, qp);
	flush_syncq(WR(qp)->q_syncq, WR(qp));
	if (qp->q_flag & QUNSAFE) {
		mutex_exit(&unsafe_driver);
	}
	ASSERT((qp->q_flag & QPERMOD) ||
		((qp->q_syncq->sq_head == NULL) &&
		(WR(qp)->q_syncq->sq_head == NULL)));
	unblockq(qp);

	/*
	 * wait for any pending service processing to complete
	 */
	wait_svc(qp);

	/* Tidy up - removeq only does a half-remove from stream */
	qp->q_next = WR(qp)->q_next = NULL;
	ASSERT(!(qp->q_flag & QENAB));
	ASSERT(!(WR(qp)->q_flag & QENAB));

	flushq(qp, FLUSHALL);
	flushq(WR(qp), FLUSHALL);

	if (outer != NULL) {
		outer_remove(outer, qp->q_syncq);
		if (WR(qp)->q_syncq != qp->q_syncq)
			outer_remove(outer, WR(qp)->q_syncq);
		free_syncq(outer);	/* decrease sq_ref */
	}
	ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	/* freeq removes us from the outer perimeter if any */
	freeq(qp);
}

/* Prevent service procedures from being called */
void
disable_svc(qp)
	queue_t	*qp;
{
	ASSERT(qp->q_flag & QREADR);
	mutex_enter(QLOCK(qp));
	qp->q_flag |= QWCLOSE;
	mutex_exit(QLOCK(qp));
	mutex_enter(QLOCK(WR(qp)));
	WR(qp)->q_flag |= QWCLOSE;
	mutex_exit(QLOCK(WR(qp)));
}

/* Remove queues from runlist if they are enabled */
void
remove_runlist(qp)
	queue_t	*qp;
{
	ASSERT(qp->q_flag & QREADR);

	mutex_enter(&service_queue);
	if (qp->q_flag & QENAB)
		rmv_qp(&qhead, &qtail, qp);
	if (WR(qp)->q_flag & QENAB)
		rmv_qp(&qhead, &qtail, WR(qp));
	mutex_exit(&service_queue);
}

/*
 * wait for any pending service processing to complete
 */
void
wait_svc(qp)
	queue_t	*qp;
{
	ASSERT(qp->q_flag & QREADR);

	mutex_enter(QLOCK(qp));
	while (qp->q_flag & QINSERVICE)
		cv_wait(&qp->q_wait, QLOCK(qp));
	mutex_exit(QLOCK(qp));
	mutex_enter(QLOCK(WR(qp)));
	while (WR(qp)->q_flag & QINSERVICE)
		cv_wait(&WR(qp)->q_wait, QLOCK(WR(qp)));
	mutex_exit(QLOCK(WR(qp)));
}

/*
 * This function is placed in the callout table to wake up a process
 * waiting to close a stream that has not completely drained.
 */
void
strtime(stp)
	struct stdata *stp;
{
	TRACE_0(TR_FAC_STREAMS_FR, TR_STRTIME, "strtime");
	mutex_enter(&stp->sd_lock);
	if (stp->sd_flag & STRTIME) {
		cv_broadcast(&stp->sd_wrq->q_wait);
		stp->sd_flag &= ~STRTIME;
	}
	mutex_exit(&stp->sd_lock);
}

/*
 * This function is placed in the callout table to wake up all
 * processes waiting to send an ioctl down a particular stream,
 * as well as the process whose ioctl is still outstanding.  The
 * process placing this function in the callout table will remove
 * it if he gets control of the ioctl mechanism for the stream -
 * this should only run if there is a failure.  This wakes up
 * the same processes as str3time below.
 */
void
str2time(stp)
	struct stdata *stp;
{
	TRACE_0(TR_FAC_STREAMS_FR, TR_STR2TIME, "str2time");
	mutex_enter(&stp->sd_lock);
	if (stp->sd_flag & STR2TIME) {
		cv_broadcast(&stp->sd_iocmonitor);
		stp->sd_flag &= ~STR2TIME;
	}
	mutex_exit(&stp->sd_lock);
}

/*
 * This function is placed in the callout table to wake up the
 * process that has an outstanding ioctl waiting acknowledgement
 * on a stream, as well as any processes waiting to send their
 * own ioctl messages.  It should be removed from the callout table
 * when the acknowledgement arrives.  If this function runs, it
 * is the result of a failure.  This wakes up the same processes
 * as str2time above.
 */
void
str3time(stp)
	struct stdata *stp;
{
	TRACE_0(TR_FAC_STREAMS_FR, TR_STR3TIME, "str3time");
	mutex_enter(&stp->sd_lock);
	if (stp->sd_flag & STR3TIME) {
		cv_broadcast(&stp->sd_monitor);
		stp->sd_flag &= ~STR3TIME;
	}
	mutex_exit(&stp->sd_lock);
}

/*
 * Put ioctl data from user land to ioctl buffers.  Return non-zero
 * errno for failure, 1 for success.
 */
int
putiocd(bp, ebp, arg, copymode, flag, fmt)
	register mblk_t *bp;
	mblk_t *ebp;
	caddr_t arg;
	int copymode;
	int flag;
	char *fmt;
{
	register mblk_t *tmp;
	register int count, n;
	mblk_t *obp = bp;
	int error = 0;

	if (bp->b_datap->db_type == M_IOCTL)
		count = ((struct iocblk *)bp->b_rptr)->ioc_count;
	else {
		ASSERT(bp->b_datap->db_type == M_COPYIN);
		count = ((struct copyreq *)bp->b_rptr)->cq_size;
	}
	/*
	 * strdoioctl validates ioc_count, so if this assert fails it
	 * cannot be due to user error.
	 */
	ASSERT(count >= 0);

	while (count) {
		n = MIN(MAXIOCBSZ, count);
		if (flag == SE_SLEEP) {
			while (!(tmp = allocb(n, BPRI_HI))) {
				if (error = strwaitbuf(n, BPRI_HI))
					return (error);
			}
		} else if (!(tmp = allocb(n, BPRI_HI)))
			return (EAGAIN);
		error = strcopyin((caddr_t)arg, (caddr_t)tmp->b_wptr, n,
				fmt, copymode);
		if (error) {
			freeb(tmp);
			return (error);
		}
		if (fmt && (count > MAXIOCBSZ) && (copymode == U_TO_K))
			adjfmtp(&fmt, tmp, n);
		arg += n;
		tmp->b_datap->db_type = M_DATA;
		tmp->b_wptr += n;
		count -= n;
		bp = (bp->b_cont = tmp);
	}

	/*
	 * If ebp was supplied, place it between the
	 * M_IOCTL block and the (optional) M_DATA blocks.
	 */
	if (ebp) {
		ebp->b_cont = obp->b_cont;
		obp->b_cont = ebp;
	}
	return (0);
}

/*
 * Copy ioctl data to user-land.  Return non-zero errno on failure,
 * 0 for success.
 */
int
getiocd(bp, arg, copymode, fmt)
	register mblk_t *bp;
	caddr_t arg;
	int copymode;
	char *fmt;
{
	register int count, n;
	int error;

	if (bp->b_datap->db_type == M_IOCACK)
		count = ((struct iocblk *)bp->b_rptr)->ioc_count;
	else {
		ASSERT(bp->b_datap->db_type == M_COPYOUT);
		count = ((struct copyreq *)bp->b_rptr)->cq_size;
	}
	ASSERT(count >= 0);

	for (bp = bp->b_cont; bp && count;
	    count -= n, bp = bp->b_cont, arg += n) {
		n = MIN(count, bp->b_wptr - bp->b_rptr);
		error = strcopyout((caddr_t)bp->b_rptr, arg, n, fmt, copymode);
		if (error)
			return (error);
		if (fmt && bp->b_cont && (copymode == U_TO_K))
			adjfmtp(&fmt, bp, n);
	}
	ASSERT(count == 0);
	return (0);
}

/*
 * Allocate a linkinfo table entry given the write queue of the
 * bottom module of the top stream and the write queue of the
 * stream head of the bottom stream.
 *
 * linkinfo table entries are freed by nulling the li_lblk.l_qbot field.
 */
struct linkinfo *
alloclink(qup, qdown, fpdown)
	queue_t *qup, *qdown;
	file_t *fpdown;
{
	register struct linkinfo *linkp, *lp;

	mutex_enter(&strresources);
	if ((linkp = (struct linkinfo *) kmem_zalloc(sizeof (struct linkinfo),
	    SE_NOSLP)) == NULL) {
		strst.linkblk.fail++;
		mutex_exit(&strresources);
		return (NULL);
	}
	linkp->li_lblk.l_qtop = qup;
	linkp->li_lblk.l_qbot = qdown;

	/*
	 * Assign link id, being careful to watch out
	 * for wrap-around leading to id clashes.  Unlike
	 * ioctl ids, link ids can be long-lived.
	 */
	do {
		linkp->li_lblk.l_index = ++lnk_id;
		if (lnk_id == 0)
			linkp->li_lblk.l_index = ++lnk_id;
		for (lp = linkp->li_next; lp; lp = lp->li_next)
			if (lp->li_lblk.l_index == lnk_id)
				break;
	} while (lp);

	linkp->li_fpdown = fpdown;
	BUMPUP(strst.linkblk);
	Strinfo[DYN_LINKBLK].sd_cnt++;
	STRCOUNTINC(sizeof (struct linkinfo));
	linkp->li_next = (struct linkinfo *) Strinfo[DYN_LINKBLK].sd_head;
	if (linkp->li_next)
		linkp->li_next->li_prev = linkp;
	linkp->li_prev = NULL;
	Strinfo[DYN_LINKBLK].sd_head = (void *) linkp;
	mutex_exit(&strresources);
	return (linkp);
}

/*
 * Free a linkinfo entry.
 */
void
lbfree(linkp)
	register struct linkinfo *linkp;
{
	mutex_enter(&strresources);
	if (linkp->li_prev == NULL) {
		if (linkp->li_next)
			linkp->li_next->li_prev = NULL;
		Strinfo[DYN_LINKBLK].sd_head = (void *) linkp->li_next;
	} else {
		if (linkp->li_next)
			linkp->li_next->li_prev = linkp->li_prev;
		linkp->li_prev->li_next = linkp->li_next;
	}
	kmem_free(linkp, sizeof (struct linkinfo));
	Strinfo[DYN_LINKBLK].sd_cnt--;
	STRCOUNTINC(-sizeof (struct linkinfo));
	strst.linkblk.use--;
	mutex_exit(&strresources);
	return;
}

/*
 * Check for a potential linking cycle.
 * Return 1 if a link will result in a cycle,
 * and 0 otherwise.
 */
int
linkcycle(upstp, lostp)
	stdata_t *upstp;	/* upper stream head */
	stdata_t *lostp;	/* lower stream head */
{
	register struct mux_node *np;
	register struct mux_edge *ep;
	register int i;
	long lomaj;
	long upmaj;
	/*
	 * if the lower stream is a pipe/FIFO, return, since link
	 * cycles can not happen on pipes/FIFOs
	 */
	if (lostp->sd_vnode->v_type == VFIFO)
		return (0);

	for (i = 0; i < devcnt; i++) {
		np = &mux_nodes[i];
		MUX_CLEAR(np);
	}
	lomaj = getmajor(lostp->sd_vnode->v_rdev);
	upmaj = getmajor(upstp->sd_vnode->v_rdev);
	np = &mux_nodes[lomaj];
	for (;;) {
		if (!MUX_DIDVISIT(np)) {
			if (np->mn_imaj == upmaj)
				return (1);
			if (np->mn_outp == NULL) {
				MUX_VISIT(np);
				if (np->mn_originp == NULL)
					return (0);
				np = np->mn_originp;
				continue;
			}
			MUX_VISIT(np);
			np->mn_startp = np->mn_outp;
		} else {
			if (np->mn_startp == NULL) {
				if (np->mn_originp == NULL)
					return (0);
				else {
					np = np->mn_originp;
					continue;
				}
			}
			ep = np->mn_startp;
			np->mn_startp = ep->me_nextp;
			ep->me_nodep->mn_originp = np;
			np = ep->me_nodep;
		}
	}
}

/*
 * Find linkinfo table entry corresponding to the parameters.
 */
struct linkinfo *
findlinks(stp, index, type)
	stdata_t *stp;
	int index;
	int type;
{
	register struct linkinfo *linkp;
	register struct mux_edge *mep;
	struct mux_node *mnp;
	queue_t *qup;

	mutex_enter(&strresources);
	if ((type & LINKTYPEMASK) == LINKNORMAL) {
		qup = getendq(stp->sd_wrq);
		for (linkp = (struct linkinfo *) Strinfo[DYN_LINKBLK].sd_head;
		    linkp; linkp = linkp->li_next) {
			if ((qup == linkp->li_lblk.l_qtop) &&
			    (!index || (index == linkp->li_lblk.l_index))) {
				mutex_exit(&strresources);
				return (linkp);
			}
		}
	} else {
		ASSERT((type & LINKTYPEMASK) == LINKPERSIST);
		mnp = &mux_nodes[getmajor(stp->sd_vnode->v_rdev)];
		mep = mnp->mn_outp;
		while (mep) {
			if ((index == 0) || (index == mep->me_muxid))
				break;
			mep = mep->me_nextp;
		}
		if (!mep) {
			mutex_exit(&strresources);
			return (NULL);
		}
		for (linkp = (struct linkinfo *) Strinfo[DYN_LINKBLK].sd_head;
		    linkp; linkp = linkp->li_next) {
			if ((!linkp->li_lblk.l_qtop) &&
			    (mep->me_muxid == linkp->li_lblk.l_index)) {
				mutex_exit(&strresources);
				return (linkp);
			}
		}
	}
	mutex_exit(&strresources);
	return (NULL);
}

/*
 * Given a queue ptr, follow the chain of q_next pointers until you reach the
 * last queue on the chain and return it.
 */
queue_t *
getendq(q)
	register queue_t *q;
{
	ASSERT(q != NULL);
	while (SAMESTR(q))
		q = q->q_next;
	return (q);
}

/*
 * Unlink a multiplexor link.  Stp is the controlling stream for the
 * link, and linkp points to the link's entry in the linkinfo table.
 */
int
munlink(stp, linkp, flag, crp, rvalp)
	struct stdata *stp;
	struct linkinfo *linkp;
	int flag;
	cred_t *crp;
	int *rvalp;
{
	struct strioctl strioc;
	struct stdata *stpdown;
	queue_t *rq;
	int error = 0;

	ASSERT(MUTEX_HELD(&muxifier));
	if ((flag & LINKTYPEMASK) == LINKNORMAL)
		strioc.ic_cmd = I_UNLINK;
	else
		strioc.ic_cmd = I_PUNLINK;
	strioc.ic_timout = 0;
	strioc.ic_len = sizeof (struct linkblk);
	strioc.ic_dp = (char *)&linkp->li_lblk;

	error = strdoioctl(stp, &strioc, NULL, K_TO_K, STRLINK, crp, rvalp);

	/*
	 * If there was an error and this is not called via strclose,
	 * return to the user.  Otherwise, pretend there was no error
	 * and close the link.
	 */
	if (error) {
		if (flag & LINKCLOSE) {
			cmn_err(CE_CONT,
	"KERNEL: munlink: could not perform unlink ioctl, closing anyway\n");
			mutex_enter(&stp->sd_lock);
			/* the following allows strdoioctl() to work */
			stp->sd_flag &= ~(STRDERR|STWRERR);
			mutex_exit(&stp->sd_lock);
		} else {
			mutex_exit(&muxifier);
			return (error);
		}
	}

	stpdown = linkp->li_fpdown->f_vnode->v_stream;
	mutex_enter(&stpdown->sd_lock);
	stpdown->sd_flag &= ~STPLEX;
	mux_rmvedge(stp, linkp->li_lblk.l_index);
	rq = RD(stpdown->sd_wrq);
	/* Convert queue to a safe queue */
	/*
	 * Note that we could be loosing some messages here.
	 * This should not be a problem since it would be an application
	 * error to have messages in transit during an unlink.
	 */
	flush_syncq(rq->q_syncq, rq);
	flush_syncq(WR(rq)->q_syncq, WR(rq));

	mutex_enter(QLOCK(rq));
	rq->q_flag &= ~QMT_TYPEMASK;
	rq->q_flag |= QMTSAFE;
	mutex_exit(QLOCK(rq));
	mutex_enter(QLOCK(WR(rq)));
	WR(rq)->q_flag &= ~QMT_TYPEMASK;
	WR(rq)->q_flag |= QMTSAFE;
	mutex_exit(QLOCK(WR(rq)));
	/* setq might sleep in kmem_alloc - avoid holding locks. */
	setq(rq, &strdata, &stwdata);
	rq->q_ptr = WR(rq)->q_ptr = (_VOID *)stpdown;
	mutex_exit(&stpdown->sd_lock);
	mutex_exit(&muxifier);
	mutex_enter(&linkp->li_fpdown->f_tlock);
	linkp->li_fpdown->f_refcnt++;
	mutex_exit(&linkp->li_fpdown->f_tlock);
	closef(linkp->li_fpdown);
	lbfree(linkp);
	return (0);
}

/*
 * Unlink all multiplexor links for which stp is the controlling stream.
 * Return 0, or a non-zero errno on failure.
 */
int
munlinkall(stp, flag, crp, rvalp)
	struct stdata *stp;
	int flag;
	cred_t *crp;
	int *rvalp;
{
	struct linkinfo *linkp;
	int error = 0;

	mutex_enter(&muxifier);
	while (linkp = findlinks(stp, 0, flag)) {
		/*
		 * munlink() releases the muxifier lock.
		 */
		if (error = munlink(stp, linkp, flag, crp, rvalp))
			return (error);
		mutex_enter(&muxifier);
	}
	mutex_exit(&muxifier);
	return (0);
}

/*
 * A multiplexor link has been made.  Add an
 * edge to the directed graph.  Returns 0 on success
 * and an error number on failure.
 */
int
mux_addedge(upstp, lostp, muxid)
	stdata_t *upstp;	/* the upper stream */
	stdata_t *lostp;	/* the lower stream */
	int muxid;		/* index for link */
{
	register struct mux_node *np;
	register struct mux_edge *ep;
	long upmaj;
	long lomaj;

	upmaj = getmajor(upstp->sd_vnode->v_rdev);
	lomaj = getmajor(lostp->sd_vnode->v_rdev);
	np = &mux_nodes[upmaj];
	if (np->mn_outp) {
		ep = np->mn_outp;
		while (ep->me_nextp)
			ep = ep->me_nextp;
		if ((ep->me_nextp = (struct mux_edge *)kmem_alloc(
		    sizeof (struct mux_edge), 0)) == NULL) {
			cmn_err(CE_WARN,
				"Can not allocate memory for mux_edge\n");
			return (EAGAIN);
		}
		ep = ep->me_nextp;
	} else {
		if ((np->mn_outp = (struct mux_edge *)kmem_alloc(
		    sizeof (struct mux_edge), 0)) == NULL) {
			cmn_err(CE_WARN,
				"Can not allocate memory for mux_edge\n");
			return (EAGAIN);
		}
		ep = np->mn_outp;
	}
	ep->me_nextp = NULL;
	ep->me_muxid = muxid;
	ep->me_nodep = &mux_nodes[lomaj];
	return (0);
}

/*
 * A multiplexor link has been removed.  Remove the
 * edge in the directed graph.
 */
void
mux_rmvedge(upstp, muxid)
	stdata_t *upstp;	/* the upper stream */
	int muxid;		/* the link id */
{
	register struct mux_node *np;
	register struct mux_edge *ep;
	register struct mux_edge *pep = NULL;
	long upmaj;

	upmaj = getmajor(upstp->sd_vnode->v_rdev);
	np = &mux_nodes[upmaj];
	ASSERT (np->mn_outp != NULL);
	ep = np->mn_outp;
	while (ep) {
		if (ep->me_muxid == muxid) {
			if (pep)
				pep->me_nextp = ep->me_nextp;
			else
				np->mn_outp = ep->me_nextp;
			kmem_free(ep, sizeof (struct mux_edge));
			return;
		}
		pep = ep;
		ep = ep->me_nextp;
	}
	ASSERT(0);	/* should not reach here */
}

/*
 * Set the interface values for a pair of queues (qinit structure,
 * packet sizes, water marks).
 * setq assumes that the caller does not have a claim (enterq or claimq)
 * on the queue.
 */
void
setq(rq, rinit, winit)
	queue_t *rq;
	struct qinit *rinit, *winit;
{
	register queue_t  *wq;
	syncq_t	*sq, *outer;
	int	idx;
	u_long	qflag;
	u_long	wq_flags, rq_flags;


#ifdef notdef
	/* too stringent? */
	ASSERT(frozenstr(rq) || !qprocsareon(rq) || UNSAFE_DRIVER_LOCK_HELD());
#endif
	ASSERT(rq->q_flag & QREADR);

	wq = WR(rq);
	rq->q_qinfo = rinit;
	rq->q_hiwat = rinit->qi_minfo->mi_hiwat;
	rq->q_lowat = rinit->qi_minfo->mi_lowat;
	rq->q_minpsz = rinit->qi_minfo->mi_minpsz;
	rq->q_maxpsz = rinit->qi_minfo->mi_maxpsz;
	wq->q_qinfo = winit;
	wq->q_hiwat = winit->qi_minfo->mi_hiwat;
	wq->q_lowat = winit->qi_minfo->mi_lowat;
	wq->q_minpsz = winit->qi_minfo->mi_minpsz;
	wq->q_maxpsz = winit->qi_minfo->mi_maxpsz;
	/* Preserve SQ_EXCL, SQ_BLOCKED etc. */
	rq_flags = rq->q_syncq->sq_flags;
	wq_flags = wq->q_syncq->sq_flags;

	ASSERT((rq->q_flag & QMT_TYPEMASK) != 0);
	/* Remove old syncqs */
	sq = rq->q_syncq;
	outer = sq->sq_outer;
	if (outer != NULL) {
		outer_remove(outer, rq->q_syncq);
		if (wq->q_syncq != rq->q_syncq)
			outer_remove(outer, wq->q_syncq);
		free_syncq(outer);	/* decrease sq_ref */
	}
	ASSERT(sq->sq_outer == NULL);
	ASSERT(sq->sq_onext == NULL && sq->sq_oprev == NULL);

	if (sq != SQ(rq)) {
		free_syncq(sq);
		rq->q_syncq = NULL;
	}
	if (wq->q_syncq != sq && wq->q_syncq != SQ(rq)) {
		free_syncq(wq->q_syncq);
		wq->q_syncq = NULL;
	}
	ASSERT(rq->q_syncq == NULL || (rq->q_syncq->sq_head == NULL &&
				rq->q_syncq->sq_tail == NULL));
	ASSERT(wq->q_syncq == NULL || (wq->q_syncq->sq_head == NULL &&
				wq->q_syncq->sq_tail == NULL));

	sq = SQ(rq);
	sq->sq_flags &= ~SQ_TYPEMASK;
	ASSERT(sq->sq_head == NULL && sq->sq_tail == NULL);
	ASSERT(sq->sq_outer == NULL);
	ASSERT(sq->sq_onext == NULL && sq->sq_oprev == NULL);

	/* Create syncqs based on q_flag */
	rq->q_syncq = wq->q_syncq = sq;

	qflag = rq->q_flag & QMT_TYPEMASK;
	if (qflag & QMTSAFE)
		sq->sq_flags |= SQ_HOT;
	if (qflag & QUNSAFE)
		sq->sq_flags |= SQ_UNSAFE;

	if (qflag & QPERQ) {
		/* Allocate a separate syncq for the write side */
		sq = new_syncq();
		if (sq == NULL)
			panic("setq: kmem_alloc failed");
		sq->sq_flags = rq->q_syncq->sq_flags;
		ASSERT(sq->sq_outer == NULL && sq->sq_onext == NULL &&
		    sq->sq_oprev == NULL);
		wq->q_syncq = sq;
	}
	if (qflag & QPERMOD) {
		/* Allocate the per-module syncq */
		idx = findmod(rq->q_qinfo->qi_minfo->mi_idname);
		ASSERT(idx != -1);

		sq = idx_to_syncq(idx);
		fmod_unlock(idx);
		if (sq == NULL)
			panic("setq: kmem_alloc failed");
		/*
		 * Assert that we do have an inner perimeter syncq and that it
		 * does not have an outer perimeter associated with it.
		 */
		ASSERT(sq->sq_outer == NULL && sq->sq_onext == NULL &&
		    sq->sq_oprev == NULL);
		rq->q_syncq = wq->q_syncq = sq;
	}
	if (qflag & QMTMOD) {
		/* Allocate the outer syncq */
		idx = findmod(rq->q_qinfo->qi_minfo->mi_idname);
		ASSERT(idx != -1);

		outer = idx_to_syncq(idx);
		fmod_unlock(idx);
		if (outer == NULL) {
			if (wq->q_syncq != rq->q_syncq) {
				free_syncq(wq->q_syncq);
				wq->q_syncq = rq->q_syncq;
			}
			panic("setq: kmem_alloc failed");
		}
		mutex_enter(SQLOCK(outer));
		/* Assert that we got an outer perimeter */
		ASSERT(outer->sq_outer == NULL);
		if (outer->sq_onext == NULL) {
			/* Just allocated it */
			ASSERT(outer->sq_oprev == NULL);
			outer->sq_onext = outer->sq_oprev = outer;
		}
		mutex_exit(SQLOCK(outer));
		outer_insert(outer, rq->q_syncq);
		if (wq->q_syncq != rq->q_syncq)
			outer_insert(outer, wq->q_syncq);
	}
	/*
	 * Restore sq_flags from the original syncq (such as SQ_EXCL and
	 * SQ_BLOCKED)
	 */
	mutex_enter(SQLOCK(rq->q_syncq));
	rq->q_syncq->sq_flags |= rq_flags & ~SQ_TYPEMASK;
	mutex_exit(SQLOCK(rq->q_syncq));
	mutex_enter(SQLOCK(wq->q_syncq));
	wq->q_syncq->sq_flags |= wq_flags & ~SQ_TYPEMASK;
	mutex_exit(SQLOCK(wq->q_syncq));
}

/*
 * Make a protocol message given control and data buffers.
 * n.b., this can block; be careful of what locks you hold when calling it.
 */
int
strmakemsg(mctl, count, uiop, stp, flag, mpp)
	register struct strbuf *mctl;
	int count;
	struct uio *uiop;
	struct stdata *stp;
	long flag;
	mblk_t **mpp;
{
	register mblk_t *mp = NULL;
	register mblk_t *bp;
	caddr_t base;
	int pri;
	int msgtype;
	int wroff = (int)stp->sd_wroff;
	int offlg = 0;
	int error = 0;

	*mpp = NULL;
	if (flag & RS_HIPRI)
		pri = BPRI_MED;
	else
		pri = BPRI_LO;

	/*
	 * Create control part of message, if any.
	 */
	if ((mctl != NULL) && (mctl->len >= 0)) {
		register int ctlcount;
		int allocsz;

		if (flag & RS_HIPRI)
			msgtype = M_PCPROTO;
		else
			msgtype = M_PROTO;

		ctlcount = mctl->len;
		base = mctl->buf;

		/*
		 * Give modules a better chance to reuse M_PROTO/M_PCPROTO
		 * blocks by increasing the size to something more usable.
		 */
		allocsz = MAX(ctlcount, 64);

		/*
		 * Range checking has already been done; simply try
		 * to allocate a message block for the ctl part.
		 */
		while (!(bp = allocb(allocsz, pri))) {
			if (uiop->uio_fmode  & (FNDELAY|FNONBLOCK))
				return (EAGAIN);
			if (error = strwaitbuf(allocsz, pri))
				return (error);
		}

		bp->b_datap->db_type = msgtype;
		if (copyin(base, (caddr_t) bp->b_wptr, ctlcount)) {
			freeb(bp);
			return (EFAULT);
		}

		/*
		 * We could have slept copying in user pages.
		 * Recheck the stream head state (the other end
		 * of a pipe could have gone away).
		 */
		if (stp->sd_flag & (STRHUP|STWRERR|STPLEX)) {
			error = (stp->sd_flag & STPLEX) ?
				EINVAL : stp->sd_werror;
			freeb(bp);
			return (error);
		}
		bp->b_wptr += ctlcount;
		mp = bp;
	}

	/*
	 * Create data part of message, if any.
	 */
	if (count >= 0) {
		register int size;

		size = count + (offlg ? 0 : wroff);
		while ((bp = allocb(size, pri)) == NULL) {
			if (uiop->uio_fmode  & (FNDELAY|FNONBLOCK))
				return (EAGAIN);
			if (error = strwaitbuf(size, pri)) {
				freemsg(mp);
				return (error);
			}
		}
		if (wroff && !offlg++ &&
		    (wroff < bp->b_datap->db_lim - bp->b_wptr)) {
			bp->b_rptr += wroff;
			bp->b_wptr += wroff;
		}
		if ((size = MIN(count, bp->b_datap->db_lim - bp->b_wptr)) &&
		    (error = uiomove((caddr_t)bp->b_wptr, size, UIO_WRITE,
		    uiop))) {
			freeb(bp);
			freemsg(mp);
			return (error);
		}

		/*
		 * We could have slept copying in user pages.
		 * Recheck the stream head state (the other end
		 * of a pipe could have gone away).
		 */
		if (stp->sd_flag & (STRHUP|STWRERR|STPLEX)) {
			error = (stp->sd_flag & STPLEX) ?
				EINVAL : stp->sd_werror;
			freeb(bp);
			freemsg(mp);
			return (error);
		}
		bp->b_wptr += size;
		count -= size;
		if (!mp)
			mp = bp;
		else
			linkb(mp, bp);

	}
	*mpp = mp;
	return (0);
}

/*
 * Wait for a buffer to become available.  Return non-zero errno
 * if not able to wait, 0 if buffer is probably there.
 */
int
strwaitbuf(size, pri)
	int size;
	int pri;
{
	mutex_enter(&bcall_monitor);
	if (!bufcall(size, pri, cv_broadcast,
	    (long)&ttoproc(curthread)->p_flag_cv)) {
		mutex_exit(&bcall_monitor);
		return (ENOSR);
	}
	if (!cv_wait_sig(&(ttoproc(curthread)->p_flag_cv), &bcall_monitor)) {
		strunbcall(size, curthread);
		mutex_exit(&bcall_monitor);
		return (EINTR);
	}
	strunbcall(size, curthread);
	mutex_exit(&bcall_monitor);
	return (0);
}

/*
 * Remove a cv_broadcast for the given thread from the bufcall list for
 * the given buffer size.  'size' can be -1 for externally-supplied buffers.
 */
void
strunbcall(size, t)
	int size;
	kthread_id_t t;
{
	register struct strevent *sep, *prevsep;

	mutex_enter(&bcall_lock);
	sep = strbcalls.bc_head;
	prevsep = NULL;
	while (sep) {
		if ((sep->se_arg == (long)&ttoproc(t)->p_flag_cv) &&
		    (sep->se_func == cv_broadcast) &&
		    (sep->se_size == size)) {
			if (prevsep == NULL)
				strbcalls.bc_head = sep->se_next;
			else
				prevsep->se_next = sep->se_next;
			if (sep == strbcalls.bc_tail)
				strbcalls.bc_tail = prevsep;
			mutex_exit(&bcall_lock);
			sefree(sep);
			return;
		}
		prevsep = sep;
		sep = sep->se_next;
	}
	mutex_exit(&bcall_lock);
}

/*
 * This function waits for a read or write event to happen on a stream.
 */
int
strwaitq(stp, flag, count, fmode, done)
	register struct stdata *stp;
	int flag;
	off_t count;
	int fmode;
	int *done;
{
	int slpflg, slppri, errs;
	int error = 0;
	kcondvar_t *sleepon;
	mblk_t *mp;
	long *rd_count;
	int bid;

	if (fmode & (FNDELAY|FNONBLOCK)) {
		if (!(flag & NOINTR))
			error = EAGAIN;
		*done = 1;
		return (error);
	}

	ASSERT(MUTEX_HELD(&stp->sd_lock));
	if ((flag & READWAIT) || (flag & GETWAIT)) {
		slpflg = RSLEEP;
		sleepon = &RD(stp->sd_wrq)->q_wait;
		slppri = STIPRI;
		errs = STRDERR|STPLEX;

		/*
		 * If any module downstream has requested read notification
		 * by setting SNDMREAD flag using M_SETOPTS, send a message
		 * down stream.
		 */
		if ((flag & READWAIT) && (stp->sd_flag & SNDMREAD)) {
			while ((mp = allocb(sizeof (long), BPRI_MED)) == NULL) {
				bid = bufcall(sizeof (long), BPRI_MED, strqbuf,
				    (long)stp);
				if (bid == 0) {
					*done = 1;
					return (EAGAIN);
				} else {
					stp->sd_flag |= RDBUFWAIT;
					TRACE_5(TR_FAC_STREAMS_FR,
						TR_STRWAITQ_WAIT,
			"strwaitq sleeps for buffer:(%X, %X, %X, %X, %X)",
						stp, flag, count, fmode, done);
					if (!cv_wait_sig(sleepon,
					    &stp->sd_lock)) {
						TRACE_5(TR_FAC_STREAMS_FR,
							TR_STRWAITQ_INTR,
			"strwaitq interrupted:(%X, %X, %X, %X, %X)",
						    stp, flag, count,
						    fmode, done);
						if (stp->sd_flag & RDBUFWAIT) {
							/* interrupted sleep */
							stp->sd_flag &=
								~RDBUFWAIT;
							unbufcall(bid);
							*done = 1;
							return (EINTR);
						}
					} else
						TRACE_5(TR_FAC_STREAMS_FR,
							TR_STRWAITQ_WAKE,
				"strwaitq awakes:(%X, %X, %X, %X, %X)",
						    stp, flag, count,
						    fmode, done);
				}
			}
			mp->b_datap->db_type = M_READ;
			rd_count = (long *)mp->b_wptr;
			*rd_count = count;
			mp->b_wptr += sizeof (long);
			/*
			 * Send the number of bytes requested by the
			 * read as the argument to M_READ.
			 */
			mutex_exit(&stp->sd_lock);
			putnext(stp->sd_wrq, mp);
			if (qready())
				runqueues();
			mutex_enter(&stp->sd_lock);

			/*
			 * If any data arrived due to inline processing
			 * of putnext(), don't sleep.
			 */
			mp = RD(stp->sd_wrq)->q_first;
			while (mp) {
				if (!(mp->b_flag & MSGNOGET))
					break;
				mp = mp->b_next;
			}
			if (mp != NULL) {
				*done = 0;
				return (error);
			}
		}
	} else {
		slpflg = WSLEEP;
		sleepon = &stp->sd_wrq->q_wait;
		errs = STWRERR|STRHUP|STPLEX;
	}

	stp->sd_flag |= slpflg;
	TRACE_5(TR_FAC_STREAMS_FR, TR_STRWAITQ_WAIT2,
		"strwaitq sleeps (2):%X, %X, %X, %X, %X",
		stp, flag, count, fmode, done);
	if (!cv_wait_sig(sleepon, &stp->sd_lock)) {
		TRACE_5(TR_FAC_STREAMS_FR, TR_STRWAITQ_INTR2,
			"strwaitq interrupt #2:%X, %X, %X, %X, %X",
			stp, flag, count, fmode, done);
		stp->sd_flag &= ~slpflg;
		cv_broadcast(sleepon);
		if (!(flag & NOINTR))
			error = EINTR;
		*done = 1;
		return (error);
	} else
		TRACE_5(TR_FAC_STREAMS_FR, TR_STRWAITQ_WAKE2,
			"strwaitq awakes(2):%X, %X, %X, %X, %X",
			stp, flag, count, fmode, done);
	if (stp->sd_flag & errs) {
		*done = 1;
		return ((stp->sd_flag & STPLEX) ? EINVAL :
		    ((errs & STWRERR) ? stp->sd_werror : stp->sd_rerror));
	}
	*done = 0;
	return (error);
}

int
str2num(str)		/* string to number, updating pointer */
	register char **str;
{
	register int n;

	n = 0;
	for (; **str >= '0' && **str <= '9'; (*str)++)
		n = 10 * n + **str - '0';
	return (n);
}

/*
 * Update canon format pointer with "bytes" worth of data.
 */
void
adjfmtp(str, bp, bytes)
	register char **str;
	register mblk_t *bp;
	int bytes;
{
	register caddr_t addr;
	register caddr_t lim;
	long num;

	addr = (caddr_t)bp->b_rptr;
	lim = addr + bytes;
	while (addr < lim) {
		switch (*(*str)++) {
		case 's':			/* short */
			addr = SALIGN(addr);
			addr = SNEXT(addr);
			break;
		case 'i':			/* integer */
			addr = IALIGN(addr);
			addr = INEXT(addr);
			break;
		case 'l':			/* long */
			addr = LALIGN(addr);
			addr = LNEXT(addr);
			break;
		case 'b':			/* byte */
			addr++;
			break;
		case 'c':			/* character */
			if ((num = str2num(str)) == 0) {
				while (*addr++)
					;
			} else
				addr += num;
			break;
		case 0:
			return;
		default:
			break;
		}
	}
}

void
strqbuf(stp)
	register struct stdata *stp;
{
	mutex_enter(&stp->sd_lock);
	if (stp->sd_flag & RDBUFWAIT) {
		stp->sd_flag &= ~RDBUFWAIT;
		cv_broadcast(&RD(stp->sd_wrq)->q_wait);
	}
	mutex_exit(&stp->sd_lock);
}

/*
 * Perform job control discipline access checks.
 * Return 0 for success and the errno for failure.
 */

#define	cantsend(pp, sig) \
	(sigismember(&pp->p_ignore, sig) || sigisheld(pp, sig))

int
straccess(struct stdata *stp, enum jcaccess mode)
{
	extern kcondvar_t lbolt_cv;	/* XXX: should be in a header file */

	proc_t *pp;
	register sess_t *sp;
	int s;

	if (stp->sd_sidp == NULL)
		return (0);

	pp = ttoproc(curthread);
	mutex_enter(&pp->p_lock);
	sp = pp->p_sessp;

	for (;;) {

		/*
		 * if this is not the calling process's controlling terminal
		 * or the calling process is already in the foreground
		 * then allow access
		 */

		if (stp->sd_vnode->v_type == VFIFO ||
		    sp->s_dev != stp->sd_vnode->v_rdev ||
		    pp->p_pgidp == stp->sd_pgidp) {
			mutex_exit(&pp->p_lock);
			return (0);
		}

		/*
		 * check to see if controlling terminal has been deallocated
		 */

		if (sp->s_vp == NULL) {
			if (cantsend(pp, SIGHUP)) {
				mutex_exit(&pp->p_lock);
				return (EIO);
			}
			mutex_exit(&pp->p_lock);
			pgsignal(pp->p_pgidp, SIGHUP);
			mutex_enter(&pp->p_lock);
		}

		else if (mode == JCGETP) {
			mutex_exit(&pp->p_lock);
			return (0);
		    }

		else if (mode == JCREAD) {
			if (cantsend(pp, SIGTTIN) || pp->p_detached) {
				mutex_exit(&pp->p_lock);
				return (EIO);
			}
			mutex_exit(&pp->p_lock);
			pgsignal(pp->p_pgidp, SIGTTIN);
			mutex_enter(&pp->p_lock);
		}

		else {  /* mode == JCWRITE or JCSETP */
			if ((mode == JCWRITE && !(stp->sd_flag & STRTOSTOP)) ||
			    cantsend(pp, SIGTTOU)) {
				mutex_exit(&pp->p_lock);
				return (0);
			}
			if (pp->p_detached) {
				mutex_exit(&pp->p_lock);
				return (EIO);
			}
			mutex_exit(&pp->p_lock);
			pgsignal(pp->p_pgidp, SIGTTOU);
			mutex_enter(&pp->p_lock);
		}

		/*
		 * We call cv_wait_sig() to cause the appropriate
		 * action for the jobcontrol signal to take place.
		 * We will not actually go to sleep on &lbolt_cv;
		 * we will either stop or get a failure return.
		 */
		if (!cv_wait_sig(&lbolt_cv, &pp->p_lock)) {
			mutex_exit(&pp->p_lock);
			return (EINTR);
		}
	}
}

/*
 * Return size of message of block type (bp->b_datap->db_type)
 */
int
xmsgsize(bp)
	register mblk_t *bp;
{
	register unsigned char type;
	register count = 0;

	type = bp->b_datap->db_type;

	for (; bp; bp = bp->b_cont) {
		if (type != bp->b_datap->db_type)
			break;
		ASSERT(bp->b_wptr >= bp->b_rptr);
		count += bp->b_wptr - bp->b_rptr;
	}
	return (count);
}

/*
 * Allocate a stream head.
 */
struct stdata *
shalloc(qp)
	queue_t *qp;
{
	register stdata_t *stp;
	register struct shinfo *shp;

	mutex_enter(&strresources);
	if ((shp = (struct shinfo *) kmem_zalloc(sizeof (struct shinfo),
	    SE_SLEEP)) == NULL) {
		strst.stream.fail++;
		mutex_exit(&strresources);
		return (NULL);
	}
	stp = (stdata_t *) shp;
	stp->sd_wrq = WR(qp);
	mutex_init(&stp->sd_lock, "stream head", MUTEX_DEFAULT, NULL);
	cv_init(&stp->sd_monitor, "stream head monitor", CV_DEFAULT, NULL);
	cv_init(&stp->sd_iocmonitor, "stream head ioc monitor",
		CV_DEFAULT, NULL);
	BUMPUP(strst.stream);
	Strinfo[DYN_STREAM].sd_cnt++;
	STRCOUNTINC(sizeof (struct shinfo));
	shp->sh_next = (struct shinfo *) Strinfo[DYN_STREAM].sd_head;
	if (shp->sh_next)
		shp->sh_next->sh_prev = shp;
	shp->sh_prev = NULL;
	Strinfo[DYN_STREAM].sd_head = (void *) shp;
	mutex_exit(&strresources);
	return (stp);
}

/*
 * Free a stream head.
 */
void
shfree(stp)
	register struct stdata *stp;
{
	register struct shinfo *shp;

	mutex_enter(&strresources);
	ASSERT(!MUTEX_HELD(&stp->sd_lock));
	mutex_destroy(&stp->sd_lock);
	cv_destroy(&stp->sd_monitor);
	cv_destroy(&stp->sd_iocmonitor);
	shp = (struct shinfo *) stp;
	if (shp->sh_prev == NULL) {
		if (shp->sh_next)
			shp->sh_next->sh_prev = NULL;
		Strinfo[DYN_STREAM].sd_head = (void *) shp->sh_next;
	} else {
		if (shp->sh_next)
			shp->sh_next->sh_prev = shp->sh_prev;
		shp->sh_prev->sh_next = shp->sh_next;
	}
	kmem_free(shp, sizeof (struct shinfo));
	Strinfo[DYN_STREAM].sd_cnt--;
	STRCOUNTINC(-sizeof (struct shinfo));
	strst.stream.use--;
	mutex_exit(&strresources);
	return;
}

/*
 * Allocate a pair of queues and a syncq for the pair
 *
 * XXX The syncq is included to reduce memory fragmentation
 * for kernel memory allocators that only allocate in sizes that are
 * powers of two. If the kernel memory allocator changes this should
 * be revisitd.
 */
queue_t *
allocq()
{
	register queue_t *qp;
	register struct queinfo *qip;
	syncq_t	*sq;

	/*
	 * allocate a queinfo struct (which contains two queues and a syncq)
	 * we kmem_zalloc, so fields are zeroed.
	 */
	if ((qip = (struct queinfo *) kmem_zalloc(sizeof (struct queinfo),
	    SE_SLEEP)) == NULL) {
		mutex_enter(&strresources);
		strst.queue.fail++;
		mutex_exit(&strresources);
		return (NULL);
	}
	qp = &qip->qu_rqueue;
	sq = &qip->qu_syncq;
	qp->q_flag = QUSE | QREADR;
	WR(qp)->q_flag = QUSE;
	qp->q_syncq = sq;
	WR(qp)->q_syncq = sq;
#ifdef notdef
	qp->q_qinfo = NULL;
	qp->q_first = NULL;
	qp->q_last = NULL;
	qp->q_next = NULL;
	qp->q_ptr = NULL;
	qp->q_count = 0;
	qp->q_minpsz = 0;
	qp->q_maxpsz = 0;
	qp->q_hiwat = 0;
	qp->q_lowat = 0;
	qp->q_link = NULL;
	qp->q_bandp = NULL;
	qp->q_nband = 0;
	WR(qp)->q_qinfo = NULL;
	WR(qp)->q_first = NULL;
	WR(qp)->q_last = NULL;
	WR(qp)->q_next = NULL;
	WR(qp)->q_ptr = NULL;
	WR(qp)->q_count = 0;
	WR(qp)->q_minpsz = 0;
	WR(qp)->q_maxpsz = 0;
	WR(qp)->q_hiwat = 0;
	WR(qp)->q_lowat = 0;
	WR(qp)->q_link = NULL;
	WR(qp)->q_bandp = NULL;
	WR(qp)->q_nband = 0;
#endif /* notdef */

	/* for accounting purposes, count as 2 */
	mutex_enter(&strresources);
	BUMPUP(strst.queue);
	BUMPUP(strst.queue);
	Strinfo[DYN_QUEUE].sd_cnt += 2;
	STRCOUNTINC(sizeof (struct queinfo));
	qip->qu_next = (struct queinfo *) Strinfo[DYN_QUEUE].sd_head;
	if (qip->qu_next)
		qip->qu_next->qu_prev = qip;
	qip->qu_prev = NULL;
	Strinfo[DYN_QUEUE].sd_head = (void *) qip;
	mutex_exit(&strresources);
	mutex_init(QLOCK(qp), "read-side queue lock",
		MUTEX_DEFAULT, NULL);
	mutex_init(QLOCK(WR(qp)), "write-side queue lock",
		MUTEX_DEFAULT, NULL);
	cv_init(&qp->q_wait, "str q wait", CV_DEFAULT, NULL);
	cv_init(&WR(qp)->q_wait, "str q wait", CV_DEFAULT, NULL);
	mutex_init(&sq->sq_lock, "sync queue lock",
		MUTEX_DEFAULT, (void *)NULL);
	cv_init(&sq->sq_wait, "syncq queue wait", CV_DEFAULT, NULL);
	return (qp);
}

/*
 * Free a pair of queues and the "attached" syncq.
 * Discard any messages left on the syncq(s), remove the syncq(s) from the
 * outer perimeter, and free the syncq(s) if they are not the "attached" syncq.
 */
void
freeq(qp)
	register queue_t *qp;
{
	register struct queinfo *qip;
	register qband_t *qbp;
	register qband_t *nqbp;
	syncq_t *sq, *outer;

	ASSERT(qp->q_flag&QREADR);

	flush_syncq(qp->q_syncq, qp);
	flush_syncq(WR(qp)->q_syncq, WR(qp));
	outer = qp->q_syncq->sq_outer;
	if (outer != NULL) {
		outer_remove(outer, qp->q_syncq);
		if (WR(qp)->q_syncq != qp->q_syncq)
			outer_remove(outer, WR(qp)->q_syncq);
		free_syncq(outer);	/* decrease sq_ref */
	}
	/*
	 * Free any syncqs that are outside what allocq returned.
	 * sq_ref is 0 in the attached syncq allocated by allocq.
	 */
	if (qp->q_syncq->sq_ref > 0) {
		free_syncq(qp->q_syncq);
	}
	if (qp->q_syncq != WR(qp)->q_syncq && WR(qp)->q_syncq->sq_ref > 0) {
		free_syncq(WR(qp)->q_syncq);
	}

	ASSERT(!MUTEX_HELD(QLOCK(qp)));
	ASSERT(!MUTEX_HELD(QLOCK(WR(qp))));
	sq = SQ(qp);
	ASSERT(!MUTEX_HELD(SQLOCK(sq)));
#ifdef notdef
	ASSERT(!qprocsareon(qp));
#endif /* notdef */
	ASSERT(qp->q_first == NULL && WR(qp)->q_first == NULL);
	ASSERT(qp->q_count == 0 && WR(qp)->q_count == 0);
	ASSERT(sq->sq_head == NULL && sq->sq_tail == NULL);
	ASSERT(sq->sq_outer == NULL);
	ASSERT(sq->sq_onext == NULL && sq->sq_oprev == NULL);
	qbp = qp->q_bandp;
	while (qbp) {
		nqbp = qbp->qb_next;
		freeband(qbp);
		qbp = nqbp;
	}
	qbp = WR(qp)->q_bandp;
	while (qbp) {
		nqbp = qbp->qb_next;
		freeband(qbp);
		qbp = nqbp;
	}
	mutex_destroy(&qp->q_lock);
	mutex_destroy(&WR(qp)->q_lock);
	cv_destroy(&qp->q_wait);
	cv_destroy(&WR(qp)->q_wait);
	mutex_destroy(&sq->sq_lock);
	cv_destroy(&sq->sq_wait);
	mutex_enter(&strresources);
	qip = (struct queinfo *) qp;
	if (qip->qu_prev == NULL) {
		if (qip->qu_next)
			qip->qu_next->qu_prev = NULL;
		Strinfo[DYN_QUEUE].sd_head = (void *) qip->qu_next;
	} else {
		if (qip->qu_next)
			qip->qu_next->qu_prev = qip->qu_prev;
		qip->qu_prev->qu_next = qip->qu_next;
	}
	kmem_free(qip, sizeof (struct queinfo));
	STRCOUNTINC(-sizeof (struct queinfo));
	/* for accounting purposes, count individually */
	strst.queue.use -= 2;
	Strinfo[DYN_QUEUE].sd_cnt -= 2;
	mutex_exit(&strresources);
	return;
}

/*
 * Allocate a qband structure.
 */
qband_t *
allocband()
{
	register struct qbinfo *qbip;

	mutex_enter(&strresources);
	if ((qbip = (struct qbinfo *) kmem_zalloc(sizeof (struct qbinfo),
	    SE_NOSLP)) == NULL) {
		mutex_exit(&strresources);
		return (NULL);
	}
	Strinfo[DYN_QBAND].sd_cnt++;
	STRCOUNTINC(sizeof (struct qbinfo));
	qbip->qbi_next = (struct qbinfo *) Strinfo[DYN_QBAND].sd_head;
	if (qbip->qbi_next)
		qbip->qbi_next->qbi_prev = qbip;
	qbip->qbi_prev = NULL;
	Strinfo[DYN_QBAND].sd_head = (void *) qbip;
	mutex_exit(&strresources);
	return ((qband_t *) qbip);
}

/*
 * Free a qband structure.
 */
void
freeband(qbp)
	register qband_t *qbp;
{
	register struct qbinfo *qbip;

	mutex_enter(&strresources);
	qbip = (struct qbinfo *) qbp;
	if (qbip->qbi_prev == NULL) {
		if (qbip->qbi_next)
			qbip->qbi_next->qbi_prev = NULL;
		Strinfo[DYN_QBAND].sd_head = (void *) qbip->qbi_next;
	} else {
		if (qbip->qbi_next)
			qbip->qbi_next->qbi_prev = qbip->qbi_prev;
		qbip->qbi_prev->qbi_next = qbip->qbi_next;
	}
	STRCOUNTINC(-sizeof (struct qbinfo));
	Strinfo[DYN_QBAND].sd_cnt--;
	mutex_exit(&strresources);
	kmem_free(qbip, sizeof (struct qbinfo));
	return;
}

/*
 * Allocate a stream event cell.
 */
struct strevent *
sealloc(slpflag)
	int slpflag;
{
	register struct seinfo *sep;

	mutex_enter(&strresources);
	if (sefreelist) {
		sep = sefreelist;
		sefreelist = sep->s_next;
		sep->s_strevent.se_procp = NULL;
		sep->s_strevent.se_events = 0;
		sep->s_strevent.se_next = NULL;
	} else if (sep = (struct seinfo *)
	    kmem_zalloc(sizeof (struct seinfo), slpflag)) {
		Strinfo[DYN_STREVENT].sd_cnt++;
		STRCOUNTINC(sizeof (struct seinfo));
	} else {
		if (slpflag == SE_NOSLP) {
			/* use the cache for these */
			if (secachep) {
				sep = secachep;
				secachep = secachep->s_next;
				sep->s_strevent.se_procp = NULL;
				sep->s_strevent.se_events = 0;
				sep->s_strevent.se_next = NULL;
			}
		}
		if (sep == NULL) {
			/* failed anyhow */
			strst.strevent.fail++;
			mutex_exit(&strresources);
			return (NULL);
		}
	}
	BUMPUP(strst.strevent);
	sep->s_next = (struct seinfo *) Strinfo[DYN_STREVENT].sd_head;
	if (sep->s_next)
		sep->s_next->s_prev = sep;
	sep->s_prev = NULL;
	Strinfo[DYN_STREVENT].sd_head = (void *) sep;
	mutex_exit(&strresources);
	return ((struct strevent *) sep);
}

/*
 * Free a stream event cell
 */
void
sefree(sep)
	struct strevent *sep;
{
	register struct seinfo *seip;

	mutex_enter(&strresources);
	seip = (struct seinfo *) sep;
	if (seip->s_prev == NULL) {
		if (seip->s_next)
			seip->s_next->s_prev = NULL;
		Strinfo[DYN_STREVENT].sd_head = (void *) seip->s_next;
	} else {
		if (seip->s_next)
			seip->s_next->s_prev = seip->s_prev;
		seip->s_prev->s_next = seip->s_next;
	}
	if (seip >= &Secache[0] && seip <= &Secache[SECACHE]) {
		/* it's from the cache */
		seip->s_next = secachep;
		secachep = seip;
	} else {
		seip->s_next = sefreelist;
		sefreelist = seip;
	}
	strst.strevent.use--;
	mutex_exit(&strresources);
	return;
}


/*
 * Check linked list of strhead write queues with held messages;
 * put downstream those that have been held long enough.
 *
 * Run the service procedures of each enabled queue
 *	-- must not be reentered
 *
 * Called by service mechanism (processor dependent) if there
 * are queues to run.  The mechanism is reset.
 */
void
queuerun()
{
	register queue_t *q;

	TRACE_1(TR_FAC_STREAMS_FR, TR_QRUN_START,
		"queuerun starts:enqueued %d", enqueued);

	do {
		if (strbcflag)
			runbufcalls();
		for (;;) {
			mutex_enter(&service_queue);
			q = dq_service();
			mutex_exit(&service_queue);
			if (q) {
				TRACE_1(TR_FAC_STREAMS_FR, TR_QRUN_DQ,
					"queuerun dq's:q %X", q);
				runservice(q);
				TRACE_1(TR_FAC_STREAMS_FR, TR_QRUN_DONE,
					"queuerun finishes:q %X", q);
			} else {
				break;
			}
		}
	} while (strbcflag);

	TRACE_1(TR_FAC_STREAMS_FR, TR_QRUN_LEAVES,
		"queuerun leaves:enqueued %d\n", enqueued);
}

/*
 * Function to kick off queue scheduling for those system calls
 * that cause queues to be enabled (read, recv, write, send, ioctl).
 */
void
runqueues()
{
	TRACE_1(TR_FAC_STREAMS_FR, TR_RUNQUEUES,
		"runqueues: %x\n", (short)qrunflag);

	if (qrunflag) {
		queuerun();
		return;
	}
}

/*
 * dequeue service at head of service queue "qhead"
 */
queue_t *
dq_service()
{
	queue_t	*q = NULL;
	queue_t	*chaseq = NULL;

	ASSERT(MUTEX_HELD(&service_queue));
	for (q = qhead; q != NULL; q = q->q_link) {
		if (!(q->q_flag & QINSERVICE))
			break;
		TRACE_3(TR_FAC_STREAMS_FR,
			TR_DQ_SERVICE, "skipped q:%X(%X @ %X)",
			q, q->q_pad2[0], q->q_pad2[1]);
		chaseq = q;
	}
	if (q != NULL) {
		ASSERT(!(q->q_flag & QINSERVICE));
		if (qhead == q)
			qhead = q->q_link;
		else {
			ASSERT(chaseq != NULL);
			chaseq->q_link = q->q_link;
		}
		if (qtail == q) {
			qtail = chaseq;
		}
		if (qhead == NULL) {
			qtail = NULL;
			qrunflag = 0;
		}

#ifdef TRACE
		enqueued--;
#endif /* TRACE */
		mutex_enter(QLOCK(q));
		q->q_link = NULL;
		q->q_pad2[0] = (long)curthread;
		q->q_pad2[1] = _get_pc();
		q->q_flag &= ~QENAB;
		q->q_flag |= QINSERVICE;
		mutex_exit(QLOCK(q));
	}
	return (q);
}

/*
 * remove "qp" from list "qhead".  assumes qhead properly protected.
 */
void
rmv_qp(qhead, qtail, qp)
	struct queue	**qhead;
	struct queue	**qtail;
	struct queue	*qp;
{
	struct queue *q, *prev = NULL;

	TRACE_3(TR_FAC_STREAMS_FR,
		TR_RMV_QP, "rmv_qp:(%X, %X, %X)", *qhead, *qtail, qp);
	for (q = *qhead; q; q = q->q_link)  {
		if (q == qp) {
			if (prev)
				prev->q_link = q->q_link;
			else
				*qhead = q->q_link;
			if (q == *qtail)
				*qtail = prev;
			q->q_link = NULL;
#ifdef TRACE
			enqueued--;
#endif /* TRACE */
			mutex_enter(QLOCK(q));
			q->q_flag &= ~QENAB;
			mutex_exit(QLOCK(q));
			break;
		}
		prev = q;
	}
}

/*
 * run any possible bufcalls.
 */
void
runbufcalls()
{
	register struct strevent *sep;

	mutex_enter(&bcall_monitor);
	mutex_enter(&bcall_lock);
	if (strbcflag) {
		register int count;
		int	nevent;

		strbcwait = strbcflag = 0;
		/*
		 * count how many events are on the list
		 * now so we can check to avoid looping
		 * in low memory situations
		 */
		nevent = 0;
		for (sep = strbcalls.bc_head; sep; sep = sep->se_next)
			nevent++;

		/*
		 * get estimate of available memory from kmem_avail().
		 * awake all bufcall functions waiting for
		 * memory whose request could be satisfied
		 * by 'count' memory and let 'em fight for it.
		 */
		count = kmem_avail();
		while ((sep = strbcalls.bc_head) && nevent) {
			--nevent;
			if (sep->se_size <= count) {
				int	unsafe_here;
				int	unsafe_there;

				unsafe_here = UNSAFE_DRIVER_LOCK_HELD();
				strbcalls.bc_head = sep->se_next;
				unsafe_there = sep->se_unsafe;
				if (unsafe_here && !unsafe_there)
					mutex_exit(&unsafe_driver);
				else if (!unsafe_here && unsafe_there)
					mutex_enter(&unsafe_driver);
				mutex_exit(&bcall_lock);
				(*sep->se_func)(sep->se_arg);
				mutex_enter(&bcall_lock);
				if (unsafe_here && !unsafe_there)
					mutex_enter(&unsafe_driver);
				else if (!unsafe_here && unsafe_there)
					mutex_exit(&unsafe_driver);
				sefree(sep);
			} else {
				/*
				 * too big, try again later - note
				 * that nevent was decremented above
				 * so we won't retry this one on this
				 * iteration of the loop
				 */
				strbcalls.bc_head = sep->se_next;
				sep->se_next = NULL;
				strbcalls.bc_tail->se_next = sep;
				strbcalls.bc_tail = sep;
			}
		}
		if (strbcalls.bc_head)
			/*
			 * still some bufcalls we couldn't do
			 * let kmem_free know
			 */
			strbcwait = 1;
		else
			strbcalls.bc_tail = NULL;
	}

	mutex_exit(&bcall_lock);
	mutex_exit(&bcall_monitor);
}


/*
 * actually run queue's service routine.
 */
static void
runservice(q)
queue_t	*q;
{
	register qband_t *qbp;

	ASSERT(q->q_qinfo->qi_srvp);
	enterq(q);

	TRACE_2(TR_FAC_STREAMS_FR, TR_QRUNSERVICE_START,
		"runservice starts:%s(%X)", QNAME(q), q);

	if (!(q->q_flag & QWCLOSE))
		(*q->q_qinfo->qi_srvp)(q);

	TRACE_1(TR_FAC_STREAMS_FR, TR_QRUNSERVICE_END,
		"runservice ends:(%X)", q);

	leaveq(q);

	mutex_enter(&service_queue);
	mutex_enter(QLOCK(q));
	q->q_flag &= ~QINSERVICE;
	q->q_flag &= ~QBACK;
	for (qbp = q->q_bandp; qbp; qbp = qbp->qb_next)
		qbp->qb_flag &= ~QB_BACK;
	/*
	 * Wakeup thread waiting for the service procedure
	 * to be run (strclose and qdetach).
	 */
	cv_broadcast(&q->q_wait);

	if (q->q_flag & QENAB) {
		cv_broadcast(&services_to_run);
	}
	mutex_exit(QLOCK(q));
	mutex_exit(&service_queue);
}

/*
 * "background" service processing thread.
 */
void
background()
{
	queue_t	*q;
	int	ate = 0;

	for (;;) {
		if (strbcflag)
			runbufcalls();
		mutex_enter(&service_queue);
		if (q = dq_service()) {
			TRACE_1(TR_FAC_STREAMS_FR, TR_BACKGROUND_DQ,
				"background dq:%X", q);
			mutex_exit(&service_queue);
			runservice(q);
			ate++;
			TRACE_1(TR_FAC_STREAMS_FR, TR_BACKGROUND_DONE,
				"background finishes:%X", q);
		} else {
			TRACE_2(TR_FAC_STREAMS_FR, TR_BACKGROUND_AWAKE,
				"background:%s qlen %d", "sleeps", ate);
			cv_wait(&services_to_run, &service_queue);
			ate = 0;
			TRACE_2(TR_FAC_STREAMS_FR, TR_BACKGROUND_AWAKE,
				"background:%s qlen %d", "awakes", enqueued);
			mutex_exit(&service_queue);
		}
	}
}

/*
 * Main function of asynchronous freeb callback thread.
 * Dequeue frtn structures enqueued on frees list and call the user
 * free routine.
 */
void
freebs()
{
	struct	free_rtn	*freep;

	for (;;) {
		mutex_enter(&callback_frees);
		while (frees == NULL) {
			cv_wait(&free_external_buf, &callback_frees);
		}
		freep = frees;
		frees = freep->free_next;
		mutex_exit(&callback_frees);

		if (freep->free_unsafe) {
			mutex_enter(&unsafe_driver);
			(*freep->free_func)(freep->free_arg);
			mutex_exit(&unsafe_driver);
		}		else
			(*freep->free_func)(freep->free_arg);
	}
}

/*
 * Allocate an fmodsw[] entry for a loadable streams module. First
 * check if one is already allocated.
 */
struct fmodsw *
allocate_fmodsw(char *name)
{
	register struct fmodsw *fmp;
	register int mid;
	char lockname[64];

	mutex_enter(&fmodsw_lock);
	if ((mid = findmodbyname(name)) != -1) {
		mutex_exit(&fmodsw_lock);
		return (&fmodsw[mid]);
	}

	for (fmp = fmodsw; fmp < &fmodsw[fmodcnt]; fmp++)
		if (!ALLOCATED_STREAM(fmp))
			break;

	if (fmp == &fmodsw[fmodcnt]) {
		mutex_exit(&fmodsw_lock);
		return (0);
	}

	/*
	 * copy in no more chars than will fit in destination
	 */
	(void) strncpy(fmp->f_name, name, sizeof (fmp->f_name) - 1);
	fmp->f_name[FMNAMESZ] = 0;	/* guarantee NULL-termination */
	fmp->f_lock = (krwlock_t *)kmem_alloc(sizeof (krwlock_t), KM_SLEEP);
	(void) strncpy(lockname, name, 64);
	(void) strcat(lockname, "loadable stream lock");
	ASSERT(strlen(lockname) <= 64);
	rw_init(fmp->f_lock, lockname, RW_DEFAULT, DEFAULT_WT);

	mutex_exit(&fmodsw_lock);
	return (fmp);
}

/*
 * Currently not used.  Allocated entries are never released even if
 * the module is uninstalled/unloaded.  The same entry will be reused
 * if the module is reloaded.
 */
free_fmodsw(struct fmodsw * fmp)
{
	ASSERT(MUTEX_HELD(&fmodsw_lock));

	kmem_free(fmp->f_lock, sizeof (krwlock_t));
	fmp->f_lock = NULL;
	fmp->f_flag = 0;
	fmp->f_str = NULL;
	bzero(fmp->f_name, sizeof (fmp->f_name));
}

fmod_lock(int idx, int lock_type)
{
	register struct fmodsw * fmp;

	fmp = &fmodsw[idx];
	if (LOADABLE_STREAM(fmp))
		if (ALLOCATED_STREAM(fmp))
			rw_enter(fmp->f_lock, lock_type);
		else
			return (1);
	return (0);
}

fmod_unlock(int idx)
{
	register struct fmodsw * fmp;

	fmp = &fmodsw[idx];
	if (LOADABLE_STREAM(fmp))
		if (ALLOCATED_STREAM(fmp))
			rw_exit(fmp->f_lock);
		else
			return (1);
	return (0);
}

/*
 * Find module
 *
 * return index into fmodsw.
 * The fmodsw entry is locked for loadable streams.
 * If not found and it's one we'll autoload, then try to autoload it.
 * If not found, return -1.
 */
int
findmod(name)
	register char *name;
{
	int i;
	char **fnp;

	struct fmodsw *fmp;

	if ((fmp = allocate_fmodsw(name)) == 0)
		return (-1);

	if (LOADABLE_STREAM(fmp)) {
		rw_enter(fmp->f_lock, RW_READER);
		while (!STREAM_INSTALLED(fmp)) {
			rw_exit(fmp->f_lock);
			if (modload("strmod", name) == -1) {
				mutex_enter(&fmodsw_lock);
				free_fmodsw(fmp);
				mutex_exit(&fmodsw_lock);
				return (-1);
			}
			rw_enter(fmp->f_lock, RW_READER);
		}
	}
	return (fmp-fmodsw);

}

/*
 * Lookup a module by name and return the fmodsw index.
 */
findmodbyname(name)
	register char *name;
{
	register int i, j;

	ASSERT(MUTEX_HELD(&fmodsw_lock));

	for (i = 0; i < fmodcnt; i++) {
		if (fmodsw[i].f_name[0] == '\0')
			continue;
		for (j = 0; j < FMNAMESZ + 1; j++) {
			if (fmodsw[i].f_name[j] != name[j])
				break;
			if (name[j] == '\0')
				return (i);
		}
	}
	return (-1);
}

findmodbyindex(int idx)
{
	struct fmodsw * fmp;

	if (idx < 0 || idx >= fmodcnt)
		return (0);

	fmp = &fmodsw[idx];
	if (!ALLOCATED_STREAM(fmp))
		return (0);

	if (LOADABLE_STREAM(fmp)) {
		rw_enter(fmp->f_lock, RW_READER);
		while (!STREAM_INSTALLED(fmp)) {
			rw_exit(fmp->f_lock);
			if (modload("strmod", fmp->f_name) == -1) {
				return (0);
			}
			rw_enter(fmp->f_lock, RW_READER);
		}
	}
	return (1);
}

/*
 * Set the QBACK or QB_BACK flag in the given queue for
 * the given priority band.
 */
void
setqback(queue_t *q, unsigned char pri)
{
	register int i;
	qband_t *qbp;
	qband_t **qbpp;

	ASSERT(MUTEX_HELD(QLOCK(q)));
	if (pri != 0) {
		if (pri > q->q_nband) {
			qbpp = &q->q_bandp;
			while (*qbpp)
				qbpp = &(*qbpp)->qb_next;
			while (pri > q->q_nband) {
				if ((*qbpp = allocband()) == NULL) {
					cmn_err(CE_WARN,
					    "setqback: can't allocate qband\n");
					return;
				}
				(*qbpp)->qb_hiwat = q->q_hiwat;
				(*qbpp)->qb_lowat = q->q_lowat;
				q->q_nband++;
				qbpp = &(*qbpp)->qb_next;
			}
		}
		qbp = q->q_bandp;
		i = pri;
		while (--i)
			qbp = qbp->qb_next;
		qbp->qb_flag |= QB_BACK;
	} else {
		q->q_flag |= QBACK;
	}
}

int
strcopyin(from, to, len, fmt, copyflag)
	caddr_t from;
	caddr_t to;
	unsigned int len;
	char *fmt;
	int copyflag;
{
	if (copyflag == U_TO_K) {
		if (ncopyin(from, to, len, fmt))
			return (EFAULT);
	} else {
		ASSERT(copyflag == K_TO_K);
		bcopy(from, to, len);
	}
	return (0);
}

int
strcopyout(from, to, len, fmt, copyflag)
	caddr_t from;
	caddr_t to;
	unsigned int len;
	char *fmt;
	int copyflag;
{
	if (copyflag == U_TO_K) {
		if (ncopyout(from, to, len, fmt))
			return (EFAULT);
	} else {
		ASSERT(copyflag == K_TO_K);
		bcopy(from, to, len);
	}
	return (0);
}

void
strsignal(stp, sig, band)
	struct stdata *stp;
	int sig;
	long band;
{
	TRACE_3(TR_FAC_STREAMS_FR, TR_SENDSIG,
		"strsignal:%X, %X, %X", stp, sig, band);
	switch (sig) {
	case SIGPOLL:
		mutex_enter(&stp->sd_lock);
		if (stp->sd_sigflags & S_MSG)
			strsendsig(stp->sd_siglist, S_MSG, band);
		mutex_exit(&stp->sd_lock);
		break;

	default:
		if (stp->sd_pgidp) {
			pgsignal(stp->sd_pgidp, sig);
		}
		break;
	}
}

strhup(stp)
	struct stdata *stp;
{
	mutex_enter(&stp->sd_lock);
	if (stp->sd_sigflags & S_HANGUP)
		strsendsig(stp->sd_siglist, S_HANGUP, 0L);
	mutex_exit(&stp->sd_lock);
	pollwakeup(&stp->sd_pollist, POLLHUP);
}

stralloctty(sp, stp)
	register sess_t *sp;
	register struct stdata *stp;
{
	mutex_enter(&pidlock);
	stp->sd_sidp = sp->s_sidp;
	stp->sd_pgidp = sp->s_sidp;
	PID_HOLD(stp->sd_pgidp);
	PID_HOLD(stp->sd_sidp);
	mutex_exit(&pidlock);
}

strfreectty(stp)
	register struct stdata *stp;
{
	mutex_enter(&stp->sd_lock);
	pgsignal(stp->sd_pgidp, SIGHUP);
	mutex_enter(&pidlock);
	PID_RELE(stp->sd_pgidp);
	PID_RELE(stp->sd_sidp);
	stp->sd_pgidp = NULL;
	stp->sd_sidp = NULL;
	mutex_exit(&pidlock);
	mutex_exit(&stp->sd_lock);
	if (!(stp->sd_flag & STRHUP))
		strhup(stp);
}

/*
 * Unlink "all" persistant links.
 */
void
strpunlink(crp)
	struct cred *crp;
{
	struct stdata *stp;
	struct shinfo  *shp;
	int rval;
	/*
	 * for each allocated stream head, call munlinkall()
	 * with flag of LINKPERSIST to unlink any/all persistant
	 * links for the device.
	 */

	mutex_enter(&strresources);
	shp = (struct shinfo *) Strinfo[DYN_STREAM].sd_head;
	while (shp)
	{
		stp = (struct stdata *) shp;
		(void) munlinkall(stp, LINKIOCTL|LINKPERSIST, crp, &rval);
		shp = shp->sh_next;
	}
	mutex_exit(&strresources);
}

int
strctty(pp, stp)
	register proc_t *pp;
	register struct stdata *stp;
{
	extern vnode_t *makectty();
	register sess_t *sp = pp->p_sessp;
	register int s;

	if ((stp->sd_flag & (STRHUP|STRDERR|STWRERR|STPLEX)) == 0 &&
	    stp->sd_sidp == NULL &&		/* not allocated as ctty */
	    sp->s_sidp == pp->p_pidp &&		/* session leader */
	    sp->s_vp == NULL) {			/* without ctty */
		ASSERT(stp->sd_pgidp == NULL);
		alloctty(pp, makectty(stp->sd_vnode));
		stralloctty(sp, stp);
		mutex_enter(&stp->sd_lock);
		stp->sd_flag |= STRISTTY;	/* just to be sure */
		mutex_exit(&stp->sd_lock);
		return (1);
	}
	return (0);
}

/*
 * Special freemsg that handles M_PASSFP messages.
 * Used by flushq, flushband and flush_syncq.
 */
void
freemsg_flush(mp)
	mblk_t	*mp;
{
	if (mp->b_datap->db_type == M_PASSFP) {
		file_t *fp = ((struct strrecvfd *)mp->b_rptr)->f.fp;

		mutex_enter(&fp->f_tlock);
		fp->f_refcnt++;
		mutex_exit(&fp->f_tlock);
		ASSERT(fp->f_refcnt >= 1);
		closef(fp);
	}
	freemsg(mp);
}

/*
 * enable first back queue with svc procedure.
 * Use pri == -1 to avoid the setqback
 */
void
backenable(q, pri)
	queue_t	*q;
	int	pri;
{
	queue_t	*nq;
	queue_t	*mate = NULL;	/* in case of twisted stream */

	/*
	 * our presence might not prevent other modules in our own
	 * stream from popping/pushing since the caller of getq might not
	 * have a claim on the queue (some drivers do a getq on somebody
	 * else's queue - they know that the queue itself is not going away
	 * but the framework has to guarantee q_next in that stream.)
	 */
	claimq(q);

	/* find nearest back queue with service proc */
	for (nq = backq(q); nq && !nq->q_qinfo->qi_srvp; nq = backq(nq)) {
		if (mate == NULL && STREAM(q) != STREAM(nq)) {
			mate = nq;
			claimq(mate);
		}
	}
	if (nq) {
		/*
		 * backenable can be called either with no locks held
		 * or with the stream frozen (the latter occurs when a module
		 * calls rmvq with the stream frozen.) If the stream is frozen
		 * by the caller the caller will hold all qlocks in the stream.
		 */
		int held = MUTEX_HELD(QLOCK(nq));

		ASSERT(!held || frozenstr(nq));
		if (!held)
			mutex_enter(QLOCK(nq));
		if (pri != -1)
			setqback(nq, pri);
		mutex_exit(QLOCK(nq));	/* qenable does its own locking */
		qenable(nq);
		if (held)
			mutex_enter(QLOCK(nq));
		ASSERT(!held || MUTEX_HELD(QLOCK(nq)));
	}
	if (mate)
		releaseq(mate);
	releaseq(q);
}

/*
 * wait until we are the last thread in our Stream.
 * (so we don't change any q_next while there is anybody to notice).
 * if we are to guarantee that an unsafe driver's interrupt
 * handlers, timeouts, or other async events can reference
 * q_next we also need to ensure that unsafe_driver is held
 * across the relinking.
 *
 * Get all the locks necessary to change q_next. Wait for sq_count in
 * all syncqs to reach an acceptable level (1 for mysq and 0 for the
 * other syncqs.
 *
 * This routine is subject to starvation since it does not set any flag to
 * prevent threads from entering a module in the stream (i.e. sq_count can
 * increase on some syncq while it is waiting on some other syncq.)
 *
 * Assumes that only one thread attempts to call strlock for a given
 * stream. If this is not the case the two threads would deadlock.
 * This is guaranteed since strlock is only called by insertq and removeq
 * and streams plumbing changes are single-threaded for a given stream.
 */
static void
strlock(stream, sqlist, mysq)
	struct stdata	*stream;
	syncql_t	*sqlist;
	syncq_t		*mysq;
{
	syncql_t *sql, *sql2;

retry:
	mutex_enter(&unsafe_driver);
	mutex_enter(&stream->sd_lock);
	for (sql = sqlist; sql; sql = sql->sql_next) {
		syncq_t *sq = sql->sql_sq;
		u_int maxcnt;

		mutex_enter(SQLOCK(sq));
		if (sq->sq_count == 0 ||
		    (sq == mysq && sq->sq_count == 1)) {
			ASSERT(sq != mysq || sq->sq_count == 1);
			continue;
		}
		/* Failed - drop all locks that we have acquired so far */
		mutex_exit(&unsafe_driver);
		mutex_exit(&stream->sd_lock);
		for (sql2 = sqlist; sql2 != sql; sql2 = sql2->sql_next)
			mutex_exit(SQLOCK(sql2->sql_sq));
		/*
		 * Wait until the count in this syncq drops to an acceptable
		 * level
		 */
		maxcnt = (sq == mysq) ? 1 : 0;
		while (sq->sq_count > maxcnt) {
			sq->sq_flags |= SQ_WANTWAKEUP;
			cv_wait(&sq->sq_wait, SQLOCK(sq));
		}
		ASSERT(sq->sq_count == maxcnt);
		mutex_exit(SQLOCK(sq));
		goto retry;
	}
}

/*
 * Drop the locks that strlock acquired
 */
static void
strunlock(stream, sqlist)
	struct stdata	*stream;
	syncql_t	*sqlist;
{
	syncql_t *sql;

	mutex_exit(&unsafe_driver);
	mutex_exit(&stream->sd_lock);
	for (sql = sqlist; sql; sql = sql->sql_next)
		mutex_exit(SQLOCK(sql->sql_sq));
}


/*
 * given two read queues, insert a new single one after another.
 */
void
insertq(stream, new)
	struct stdata	*stream;
	queue_t		*new;
{
	queue_t	*after = RD(stream->sd_wrq);
	syncql_t *sqlist;
	int unsafe = MUTEX_HELD(&unsafe_driver);

	TRACE_4(TR_FAC_STREAMS_FR, TR_INSERTQ,
		"insertq:%X, %X %X, %X",
		after->q_qinfo, new->q_qinfo, after, new);
	ASSERT(after->q_flag & QREADR);
	ASSERT(new->q_flag & QREADR);
	new->q_next = after;
	WR(new)->q_next = WR(after)->q_next;

	if (unsafe)
		mutex_exit(&unsafe_driver);
	sqlist = build_sqlist(new, stream);
	strlock(stream, sqlist, new->q_syncq);
	if (WR(after)->q_next)
		OTHERQ(WR(after)->q_next)->q_next = new;
	WR(after)->q_next = WR(new);
	strunlock(stream, sqlist);
	if (unsafe)
		mutex_enter(&unsafe_driver);
	free_sqlist(sqlist);
}

/*
 * given a read queue, unlink it from any neighbors.
 */
void
removeq(qp)
	queue_t	*qp;
{
	struct stdata *stream;
	syncql_t *sqlist;
	int unsafe = MUTEX_HELD(&unsafe_driver);

	TRACE_4(TR_FAC_STREAMS_FR, TR_REMOVEQ,
		"removeq:%X (%X) from %X and %X",
		qp->q_qinfo, qp, WR(qp)->q_next, qp->q_next);
	ASSERT(qp->q_flag&QREADR);
	stream = STREAM(qp);
	ASSERT(stream);
	if (unsafe)
		mutex_exit(&unsafe_driver);
	sqlist = build_sqlist(qp, stream);
	strlock(stream, sqlist, qp->q_syncq);

	ASSERT(WR(qp)->q_next == NULL || backq(qp)->q_next == qp);
	ASSERT(qp->q_next == NULL || backq(WR(qp))->q_next == WR(qp));
	if (WR(qp)->q_next)
		backq(qp)->q_next = qp->q_next;
	if (qp->q_next)
		backq(WR(qp))->q_next = WR(qp)->q_next;
	strunlock(stream, sqlist);
	if (unsafe)
		mutex_enter(&unsafe_driver);
	free_sqlist(sqlist);
}

/*
 * Prevent further entry by setting a flag (like SQ_FROZEN, SQ_BLOCKED or
 * SQ_WRITER) on a syncq.
 * If maxcnt is not -1 it assumes that caller has "maxcnt" claim(s) on the
 * sync queue and waits until sq_count reaches maxcnt.
 *
 * This routine is used for both inner and outer syncqs.
 */
static void
blocksq(sq, flag, maxcnt)
	syncq_t	*sq;
	u_long		flag;
	int		maxcnt;
{
	boolean_t	unsafe;

	mutex_enter(SQLOCK(sq));
	/*
	 * Wait for SQ_FROZEN/SQ_BLOCKED to be reset.
	 * SQ_FROZEN will be set if there is a frozen stream that has a
	 * queue which also  refers to this "shared" syncq.
	 * SQ_BLOCKED will be set if there is "off" queue which also
	 * refers to this "shared" syncq.
	 */
	unsafe = UNSAFE_DRIVER_LOCK_HELD();
	while ((sq->sq_flags & flag) ||
	    (maxcnt != -1 && sq->sq_count > (unsigned)maxcnt)) {
		sq->sq_flags |= SQ_WANTWAKEUP;
		if (unsafe)
			mutex_exit(&unsafe_driver);
		cv_wait(&sq->sq_wait, SQLOCK(sq));
		if (unsafe) {
			mutex_exit(SQLOCK(sq));
			mutex_enter(&unsafe_driver);
			mutex_enter(SQLOCK(sq));
		}
	}
	sq->sq_flags |= flag;
	ASSERT(maxcnt == -1 || sq->sq_count == maxcnt);
	mutex_exit(SQLOCK(sq));
}

/*
 * Reset a flag that was set with blocksq.
 *
 * If "isouter" is set then the syncq is assumed to be an outer perimeter
 * and write_now is used instead of drain_syncq.
 */
static void
unblocksq(sq, resetflag, isouter)
	syncq_t	*sq;
	u_long		resetflag;
{
	u_short		flags;

	mutex_enter(SQLOCK(sq));
	ASSERT(sq->sq_flags & resetflag);
	flags = sq->sq_flags & ~resetflag;
	if (flags & (SQ_QUEUED|SQ_WANTWAKEUP)) {
		if ((flags & SQ_QUEUED) && !(flags & (SQ_STAYAWAY|SQ_EXCL))) {
			/*
			 * Have to make sure that the syncq is "claimed"
			 * when drain_syncq calls the put procedure.
			 */
			sq->sq_count++;
			ASSERT(sq->sq_count != 0);	/* Wraparound */
			if (isouter)
				write_now(sq);
			else
				drain_syncq(sq);
			ASSERT(sq->sq_count > 0);
			sq->sq_count--;
			/* Lock was dropped thus sq_flags might have changed */
			flags = sq->sq_flags & ~resetflag;
		}
		if (flags & SQ_WANTWAKEUP) {
			flags &= ~SQ_WANTWAKEUP;
			cv_broadcast(&sq->sq_wait);
		}
	}
	sq->sq_flags = flags;
	mutex_exit(SQLOCK(sq));
}

/*
 * Assumes that caller has one claim on the queue (on the syncq referenced
 * by the read side queue for a PERQ queue).
 */
void
blockq(q)
	queue_t	*q;
{
	syncq_t	*sq;

	if (!(q->q_flag & QREADR))
		q = RD(q);
	sq = q->q_syncq;
	blocksq(sq, SQ_BLOCKED, 1);
	if (q->q_syncq != WR(q)->q_syncq) {
		sq = WR(q)->q_syncq;
		blocksq(sq, SQ_BLOCKED, 0);
	}
}

/*
 * Undo what blockq() did.
 */
void
unblockq(q)
	queue_t	*q;
{
	syncq_t	*sq;

	if (!(q->q_flag & QREADR))
		q = RD(q);
	sq = q->q_syncq;
	unblocksq(sq, SQ_BLOCKED, 0);
	if (q->q_syncq != WR(q)->q_syncq) {
		sq = WR(q)->q_syncq;
		unblocksq(sq, SQ_BLOCKED, 0);
	}
}

/*
 * Ordered insert while removing duplicates.
 */
static void
sqlist_insert(headp, sql)
	syncql_t	**headp, *sql;
{
	syncql_t	**pp;

	for (pp = headp; *pp != NULL && (*pp)->sql_key < sql->sql_key;
	    pp = &(*pp)->sql_next)
		continue;
	if (*pp == NULL) {
		/* Insert at tail */
		*pp = sql;
		return;
	}
	if (sql->sql_key == (*pp)->sql_key) {
		/* Duplicate */
		SQLIST_FREE(sql);
		return;
	}

	/* Insert before current */
	sql->sql_next = *pp;
	*pp = sql;
}

/*
 * Allocate and build a list of all syncqs in a stream and the syncq(s)
 * associated with the "q" parameter. The resulting list is sorted in a
 * canonical order and is free of duplicates.
 */
static syncql_t *
build_sqlist(q, stp)
	queue_t		*q;
	struct stdata	*stp;
{
	syncql_t	*head, *sql;

	ASSERT(q->q_flag & QREADR);

	head = NULL;
	/* start with the current queue/qpair */
	sql = SQLIST_ALLOC();
	if (sql == NULL)
		panic("build_sqlist: kmem_alloc failed");
	sql->sql_sq = q->q_syncq;
	sqlist_insert(&head, sql);
	sql = SQLIST_ALLOC();
	if (sql == NULL)
		panic("build_sqlist: kmem_alloc failed");
	sql->sql_sq = WR(q)->q_syncq;
	sqlist_insert(&head, sql);

	/*
	 * Walk the write side queues until we hit either the driver or
	 * a twist in the stream (SAMESTR will return false in both these
	 * cases) then turn around and walk the read side queues back up to the
	 * stream head.
	 */
	q = stp->sd_wrq;
	while (q != NULL) {
		sql = SQLIST_ALLOC();
		if (sql == NULL)
			panic("build_sqlist: kmem_alloc failed");
		sql->sql_sq = q->q_syncq;
		sqlist_insert(&head, sql);
		if (SAMESTR(q))
			q = q->q_next;
		else if (!(q->q_flag & QREADR))
			q = RD(q);
		else
			q = NULL;
	}
	return (head);
}

/*
 * Free the list created by build_sqlist()
 */
static void
free_sqlist(sql)
	syncql_t	*sql;
{
	syncql_t	*next;

	for (; sql; sql = next) {
		next = sql->sql_next;
		SQLIST_FREE(sql);
	}
}

/*
 * Get exclusive access to the stream and all syncqs in the stream.
 *
 * Assumes that the caller holds NO enterq or claimq claims on any queue in this
 * stream.
 *
 * XXX: build_sqlist will walk the whole stream using q_next. Need to protect
 * the integrity of q_next (holding sd_lock?) Relying on the caller having
 * done an enterq?
 */
void
strexclusive(q)
	queue_t *q;
{
	struct stdata	*stp;
	syncql_t	*sql, *sqhead;

	if (!(q->q_flag & QREADR))
		q = RD(q);
	stp = STREAM(q);
	ASSERT(stp != NULL);

	/*
	 * Get a sorted list with all the duplicates removed containing
	 * all the syncqs referenced by this stream.
	 */

	sqhead = build_sqlist(q, stp);
	for (sql = sqhead; sql != NULL; sql = sql->sql_next)
		blocksq(sql->sql_sq, SQ_FROZEN, 0);
	free_sqlist(sqhead);
}

/*
 * relinquish exclusive access to a stream.
 */
void
strshare(q)
	queue_t *q;
{
	struct stdata	*stp;
	syncql_t	*sql, *sqhead;

	if (!(q->q_flag & QREADR))
		q = RD(q);
	/*
	 * Get a sorted list with all the duplicates removed containing
	 * all the syncqs referenced by this stream.
	 */
	stp = STREAM(q);
	ASSERT(stp != NULL);
	sqhead = build_sqlist(q, stp);
	for (sql = sqhead; sql != NULL; sql = sql->sql_next)
		unblocksq(sql->sql_sq, SQ_FROZEN, 0);
	free_sqlist(sqhead);
}

/*
 * Prevent any new entries into any syncq in this stream.
 * Used by freezestr.
 */
void
strblock(q)
	queue_t *q;
{
	struct stdata	*stp;
	syncql_t	*sql, *sqhead;

	q = RD(q);

	stp = STREAM(q);
	ASSERT(stp != NULL);

	/*
	 * Get a sorted list with all the duplicates removed containing
	 * all the syncqs referenced by this stream.
	 */

	sqhead = build_sqlist(q, stp);
	for (sql = sqhead; sql != NULL; sql = sql->sql_next)
		blocksq(sql->sql_sq, SQ_FROZEN, -1);
	free_sqlist(sqhead);
}

/*
 * Release the block on new entries into this stream
 */
void
strunblock(q)
	queue_t *q;
{
	struct stdata	*stp;
	syncql_t	*sql, *sqhead;

	q = RD(q);

	/*
	 * Get a sorted list with all the duplicates removed containing
	 * all the syncqs referenced by this stream.
	 */
	stp = STREAM(q);
	ASSERT(stp != NULL);
	sqhead = build_sqlist(q, stp);
	for (sql = sqhead; sql != NULL; sql = sql->sql_next)
		unblocksq(sql->sql_sq, SQ_FROZEN, 0);
	free_sqlist(sqhead);
}

int
qprocsareon(rq)
queue_t	*rq;
{
	return (!(rq->q_syncq->sq_flags & SQ_BLOCKED) &&
		!(WR(rq)->q_syncq->sq_flags & SQ_BLOCKED));
}

int
qclaimed(q)
queue_t	*q;
{
	return (q->q_syncq->sq_count > 0);
}

int
strclaimed(q)
queue_t	*q;
{
	stdata_t	*stp;

	stp = STREAM(q);
	return (stp && stp->sd_flag & STPLEX);
}

/*
 * Check if anyone has frozen this stream with freezestr
 */
int
frozenstr(q)
queue_t *q;
{
	return ((q->q_syncq->sq_flags & SQ_FROZEN) != 0);
}

void
delayed_write(q)
queue_t *q;
{
	mblk_t *mp;

	mutex_enter(QLOCK(q));
	if (mp = q->q_first)  {
		q->q_first = NULL;

		mutex_exit(QLOCK(q));
		putnext(q, mp);
	} else
		mutex_exit(QLOCK(q));
}

/*
 * Return 1 if the queue is not full past the extra amount allowed for
 * kernel printfs.  If the queue is full past that point, return 0.
 */
static int
canputextra(q)
	register queue_t *q;
{
	if (!q)
		return (0);

	ASSERT(STREAM(q) && MUTEX_HELD(&STREAM(q)->sd_lock));
	ASSERT(!(q->q_flag & QREADR));
	/* sd_lock protects q_next from changing */
	while (q->q_next && !q->q_qinfo->qi_srvp)
		q = q->q_next;
	ASSERT(!(q->q_flag & QREADR));
	if (q->q_count >= q->q_hiwat + 400) {
		return (0);
	}
	return (1);
}

/*
 * Check the uppermost write queue on the stream associated with vp for
 * space for a kernel message (from uprintf/writekmsg).  Allow some space
 * over the normal hiwater mark so we don't lose messages due to normal
 * flow control, but don't let the device (tty) run amok.
 * The sleep is interruptable.
 *
 * Returns 1 on success and 0 on failure.
 */
int
strcheckoutq(stp, wait)
	register struct stdata *stp;
	register int wait;
{
	int error = 0;
	int done = 0;

	ASSERT(qclaimed(stp->sd_wrq));
	ASSERT(stp->sd_wrq != NULL);

	if (stp->sd_flag & (STWRERR|STRHUP|STPLEX|STWOPEN|STRCLOSE))
		return (0);

	mutex_enter(&stp->sd_lock);
	if (!canputextra(stp->sd_wrq->q_next)) {
		if (!wait) {
			mutex_exit(&stp->sd_lock);
			return (0);
		}
		while (!canputnext(stp->sd_wrq)) {
			if (strwaitq(stp, WRITEWAIT|NOINTR, (off_t)0,
			    FWRITE, &done) || done) {
				mutex_exit(&stp->sd_lock);
				return (0);
			}
		}
	}
	mutex_exit(&stp->sd_lock);
	return (1);
}

/*
 * Variant of "strwrite" for printing kernel messages to a tty.
 * Arguments are a pointer to the stream head, the address of the
 * characters to print, and the number of characters to print.
 *
 * Flow control is ignored; it is assumed that if any special flow-control
 * checking is to be done, it's already been done by "strcheckoutq".
 *
 * Returns 1 on success and 0 on failure.
 */
int
stroutput(stp, base, count, wait)
	register struct stdata *stp;
	register char *base;
	register int count;
	register int wait;
{
	register queue_t *wqp;
	mblk_t *mp;
	struct uio uio;
	struct iovec iov;
	long rmin, rmax;
	long iosize;

	ASSERT(qclaimed(stp->sd_wrq));
	ASSERT(stp->sd_wrq != NULL);

	if (stp->sd_flag & (STWRERR|STRHUP|STPLEX|STWOPEN|STRCLOSE))
		return (0);

	/*
	 * Check the min/max packet size constraints.  If min packet size
	 * is non-zero, the write cannot be split into multiple messages
	 * and still guarantee the size constraints.
	 */
	wqp = stp->sd_wrq;
	rmin = wqp->q_next->q_minpsz;
	rmax = wqp->q_next->q_maxpsz;
	ASSERT(rmax >= 0 || rmax == INFPSZ);

	if (rmax == 0)
		return (0);

	if (strmsgsz != 0) {
		if (rmax == INFPSZ)
			rmax = strmsgsz;
		else
			rmax = MIN(strmsgsz, rmax);
	}

	if ((rmin > 0) && (count < rmin ||
	    (rmax != INFPSZ && count > rmax)))
		return (0);

	/*
	 * Do until count satisfied or error.
	 */
	iov.iov_base = base;
	iov.iov_len = count;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_offset = 0;
	uio.uio_segflg = UIO_SYSSPACE;
	if (wait)
		uio.uio_fmode = 0;
	else
		uio.uio_fmode = FNONBLOCK;
	uio.uio_resid = count;
	do {
		/*
		 * Determine the size of the next message to be
		 * packaged.  May have to break write into several
		 * messages based on max packet size.
		 */
		if (rmax == INFPSZ)
			iosize = uio.uio_resid;
		else
			iosize = MIN(uio.uio_resid, rmax);

		ASSERT(iosize != 0);
		if (strmakemsg((struct strbuf *)NULL, iosize, &uio,
		    stp, (long)0, &mp) || !mp)
			return (0);

		/*
		 * Put block downstream.
		 */
		putnext(wqp, mp);
	} while (uio.uio_resid);
	return (1);
}

/*
 * XXX Add comment about RISC optimizations?
 */

/*
 * Enter a queue.
 */
void
enterq(q)
	queue_t	*q;
{
	syncq_t	*sq;
	u_long		count;
	u_long		flags;

	/*
	 * Increment ref count to keep closes out of this queue.
	 * Allow entry when there are messages on the syncq.
	 */
	sq = q->q_syncq;
	ASSERT(sq);
retry:
	mutex_enter(SQLOCK(sq));
	flags = sq->sq_flags;
	count = sq->sq_count;
	while (flags & SQ_GOAWAY) {
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
		sq->sq_flags = flags | SQ_WANTWAKEUP;
		cv_wait(&sq->sq_wait, SQLOCK(sq));
		count = sq->sq_count;
		flags = sq->sq_flags;
	}
	if (flags & SQ_HOT) {
		sq->sq_count = count + 1;
		ASSERT(sq->sq_count != 0);	/* Wraparound */
		mutex_exit(SQLOCK(sq));
		return;
	}
	sq->sq_count = count + 1;
	ASSERT(sq->sq_count != 0);		/* Wraparound */
	sq->sq_flags = flags | SQ_EXCL;
	mutex_exit(SQLOCK(sq));
	if (flags & SQ_UNSAFE) {
		mutex_enter(&unsafe_driver);
		/*
		 * Check that nothing changed e.g. due to a pending
		 * close. This check is needed since qdetach only
		 * uses the unsafe_driver lock when closing an unsafe
		 * queue (which is necessary to support sleep in
		 * unsafe close routines.) Thus it is possible to
		 * sucessfully "enter" the syncq and then block on
		 * the unsafe_driver lock until the close routine
		 * has completed.
		 */
		mutex_enter(SQLOCK(sq));
		flags = sq->sq_flags;
		if (flags & SQ_STAYAWAY) {
			mutex_exit(SQLOCK(sq));
			leaveq(q);
			goto retry;
		}
		mutex_exit(SQLOCK(sq));
	}
}

/*
 * Like enterq but allows ok_flags to be set in the syncq.
 * Used by cloneopen() to avoid dropping SQ_BLOCKED.
 */
void
enterq_special(q, ok_flags)
	queue_t	*q;
	u_long	ok_flags;
{
	syncq_t	*sq;
	u_long		count;
	u_long		flags;

	/*
	 * Increment ref count to keep closes out of this queue.
	 * Allow entry when there are messages on the syncq.
	 */
	sq = q->q_syncq;
	ASSERT(sq);
retry:
	mutex_enter(SQLOCK(sq));
	flags = sq->sq_flags;
	count = sq->sq_count;
	while (flags & (SQ_GOAWAY & ~ok_flags)) {
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
		sq->sq_flags = flags | SQ_WANTWAKEUP;
		cv_wait(&sq->sq_wait, SQLOCK(sq));
		count = sq->sq_count;
		flags = sq->sq_flags;
	}
	if (flags & SQ_HOT) {
		sq->sq_count = count + 1;
		ASSERT(sq->sq_count != 0);	/* Wraparound */
		mutex_exit(SQLOCK(sq));
		return;
	}
	sq->sq_count = count + 1;
	ASSERT(sq->sq_count != 0);		/* Wraparound */
	sq->sq_flags = flags | SQ_EXCL;
	mutex_exit(SQLOCK(sq));
	if (flags & SQ_UNSAFE) {
		mutex_enter(&unsafe_driver);
		/*
		 * Check that nothing changed e.g. due to a pending
		 * close. This check is needed since qdetach only
		 * uses the unsafe_driver lock when closing an unsafe
		 * queue (which is necessary to support sleep in
		 * unsafe close routines.) Thus it is possible to
		 * sucessfully "enter" the syncq and then block on
		 * the unsafe_driver lock until the close routine
		 * has completed.
		 */
		mutex_enter(SQLOCK(sq));
		flags = sq->sq_flags;
		if (flags & (SQ_STAYAWAY & ~ok_flags)) {
			mutex_exit(SQLOCK(sq));
			leaveq(q);
			goto retry;
		}
		mutex_exit(SQLOCK(sq));
	}
}

/*
 * leave a q.  announce to framework that closes may procede.
 */
void
leaveq(q)
	queue_t	*q;
{
	syncq_t	*sq;
	u_long		count;
	u_long		flags;

	/*
	 * decrement ref count, drain the syncq if possible, and wake up
	 * any waiting close.
	 */
	sq = q->q_syncq;
	ASSERT(sq);
	mutex_enter(SQLOCK(sq));
	flags = sq->sq_flags;
	count = sq->sq_count;
	if (flags & (SQ_QUEUED|SQ_UNSAFE|SQ_WANTWAKEUP)) {
		if ((flags & SQ_QUEUED) && !(flags & SQ_STAYAWAY)) {
			drain_syncq(sq);
			/*
			 * SQLOCK was dropped by drain_syncq thus
			 * the flags and count might have changed
			 */
			flags = sq->sq_flags;
			count = sq->sq_count;
		}
		if (flags & SQ_UNSAFE)
			mutex_exit(&unsafe_driver);
		if (flags & SQ_WANTWAKEUP) {
			cv_broadcast(&sq->sq_wait);
			flags &= ~SQ_WANTWAKEUP;
		}
	}
	ASSERT(count != 0);
	sq->sq_count = count - 1;
	ASSERT(flags & (SQ_EXCL|SQ_HOT));
	sq->sq_flags = flags & ~SQ_EXCL;
	mutex_exit(SQLOCK(sq));
}


/*
 * XXX These routines should be removed once we are sure that they are
 * no longer used anywhere.
 */
void
enterstr(q)
queue_t	*q;
{
}

void
leavestr(q)
queue_t	*q;
{
}


/*
 * Prevent q_next from changing in this stream by incrementing sq_count.
 */
void
claimq(qp)
queue_t	*qp;
{
	syncq_t	*sq = qp->q_syncq;

	mutex_enter(SQLOCK(sq));
	sq->sq_count++;
	ASSERT(sq->sq_count != 0);	/* Wraparound */
	mutex_exit(SQLOCK(sq));
}

/*
 * Undo claimq.
 */
void
releaseq(qp)
queue_t	*qp;
{
	syncq_t	*sq = qp->q_syncq;
	u_long flags, count;

	mutex_enter(SQLOCK(sq));
	ASSERT(sq->sq_count > 0);
	flags = sq->sq_flags;
	count = sq->sq_count;
	if (flags & SQ_WANTWAKEUP) {
		cv_broadcast(&sq->sq_wait);
		flags &= ~SQ_WANTWAKEUP;
	}
	sq->sq_count = count - 1;
	sq->sq_flags = flags;
	mutex_exit(SQLOCK(sq));
}

/*
 * translate fmodsw index to a module-wide outer perimeter.
 * create outer syncq if need be.  give it an extra ref++
 * so that it persists, if so.
 *
 * XXX The outer_perimeter data structure only works for modules (or drivers
 * that have an fmodsw entry.)
 */
static syncq_t	*
idx_to_syncq(idx)
int idx;
{
	syncq_t	*syncq;

	ASSERT(idx >= 0 && idx <= fmodcnt);
	mutex_enter(&world_of_syncqs);
	if ((syncq = outer_perimeter[idx]) == NULL) {
		syncq = outer_perimeter[idx] = (syncq_t *)new_syncq();
		if (syncq == NULL) {
			mutex_exit(&world_of_syncqs);
			panic("setq: kmem_alloc failed");
		}
	} else {
		mutex_enter(SQLOCK(syncq));
		syncq->sq_ref++;
		mutex_exit(SQLOCK(syncq));
	}
	mutex_exit(&world_of_syncqs);
	return (syncq);
}

/*
 * Never returns NULL. Will sleep in kmem_alloc until there is memory.
 */
static syncq_t	*
new_syncq()
{
	syncq_t	*syncq;

	syncq = (syncq_t *)kmem_zalloc(sizeof (syncq_t), KM_SLEEP);
	if (syncq == NULL)
		panic("new_syncq: kmem_alloc failed");
	mutex_init(&syncq->sq_lock, "sync queue lock",
		MUTEX_DEFAULT, (void *)NULL);
	cv_init(&syncq->sq_wait, "syncq queue wait", CV_DEFAULT, NULL);
	syncq->sq_ref = 1;
	return (syncq);
}

static void
free_syncq(syncq)
	syncq_t	*syncq;
{
	int i;

	ASSERT(syncq->sq_ref != 0);
	mutex_enter(&world_of_syncqs);
	mutex_enter(SQLOCK(syncq));
	if (syncq->sq_ref-- > 1) {
		mutex_exit(SQLOCK(syncq));
		mutex_exit(&world_of_syncqs);
		return;
	}
	/*
	 * Recycle. Check if this syncq is referenced from outer_perimeter[]
	 */
	for (i = 0; i < fmodcnt; i++) {
		if (outer_perimeter[i] == syncq) {
			outer_perimeter[i] = NULL;
			if (syncq->sq_onext != NULL) {
				/*
				 * For an outer perimeter syncq next and prev
				 * will point to itself
				 */
				ASSERT(syncq->sq_onext == syncq &&
				    syncq->sq_oprev == syncq);
				syncq->sq_onext = syncq->sq_oprev = NULL;
			}
		}
	}
	mutex_exit(&world_of_syncqs);
	mutex_exit(SQLOCK(syncq));
	ASSERT(syncq->sq_head == NULL && syncq->sq_tail == NULL);
	ASSERT(syncq->sq_outer == NULL);
	ASSERT(syncq->sq_onext == NULL && syncq->sq_oprev == NULL);
	mutex_destroy(&syncq->sq_lock);
	cv_destroy(&syncq->sq_wait);
	kmem_free(syncq, sizeof (syncq_t));
}

/* Outer perimeter code */

/*
 * The outer syncq uses the fields and flags in the syncq slightly
 * differently from the inner syncqs.
 *	sq_count	Incremented when there are pending or running
 *			writers at the outer perimeter to prevent the set of
 *			inner syncqs that belong to the outer perimeter from
 *			changing.
 *	sq_refcnt	Used for garbage collection just like for the inner
 *			syncqs.
 *	sq_cbhead/cbtail	List of deferred become_writer operations.
 *
 *	SQ_BLOCKED	Set to prevent traversing of sq_next,sq_prev while
 *			inner syncqs are added to or removed from the
 *			outer perimeter.
 *	SQ_QUEUED	sq_cbhead/cbtail has messages queued or a message
 *			is about to be queued.
 *	SQ_WRITER	A thread is currently traversing all the inner syncqs
 *			setting the SQ_WRITER flag.
 */

/*
 * Get write access at the outer perimeter.
 * Note that read acces is done by enterq, putnext, and put by simply
 * incrementing sq_count in the inner syncq.
 *
 * Waits until "flags" is no longer set in the outer to prevent multiple
 * threads from having write access at the same time. SQ_WRITER has to be part
 * of "flags".
 *
 * Uses sq_count to keep away outer_insert/remove until the outer_exit is
 * finished.
 *
 * If osq is non-NULL then the writer flag will not be set on osq. This
 * will allow an enterq on osq after the become_writer.
 *
 * outer_enter is vulnerable to starvation since it does not prevent new
 * threads from entering the inner syncqs while it is waiting for sq_count to
 * go to zero.
 */
void
outer_enter(outer, osq, flags)
	syncq_t	*outer, *osq;
	u_long	flags;
{
	syncq_t	*sq;

	ASSERT(outer->sq_outer == NULL && outer->sq_onext != NULL &&
	    outer->sq_oprev != NULL);
	ASSERT(flags & SQ_WRITER);

	mutex_enter(SQLOCK(outer));
	while (outer->sq_flags & flags) {
		outer->sq_flags |= SQ_WANTWAKEUP;
		cv_wait(&outer->sq_wait, SQLOCK(outer));
	}

	ASSERT(!(outer->sq_flags & SQ_WRITER));
	outer->sq_flags |= SQ_WRITER;
	outer->sq_count++;
	ASSERT(outer->sq_count != 0);	/* wraparound */
	mutex_exit(SQLOCK(outer));

	/*
	 * Get everybody out of the syncqs sequentially.
	 * We accept SQ_BLOCKED being set since this is used
	 * during the open.
	 */
	for (sq = outer->sq_onext; sq != outer; sq = sq->sq_onext) {
		mutex_enter(SQLOCK(sq));
		if (sq != osq)
			sq->sq_flags |= SQ_WRITER;
		while (sq->sq_count > 0) {
			sq->sq_flags |= SQ_WANTWAKEUP;
			cv_wait(&sq->sq_wait, SQLOCK(sq));
		}
		mutex_exit(SQLOCK(sq));
	}
}

/*
 * Drop the write access at the outer perimeter.
 * Read acces is dropped implicitely (by putnext, put, and leaveq) by
 * decrementing sq_count.
 *
 * osq should be the same "our syncq" that was passed in to outer_enter.
 */
void
outer_exit(outer, osq)
	syncq_t	*outer;
	syncq_t	*osq;
{
	syncq_t	*sq;

	ASSERT(outer->sq_outer == NULL && outer->sq_onext != NULL &&
	    outer->sq_oprev != NULL);
	ASSERT(!MUTEX_HELD(SQLOCK(outer)));

	/*
	 * Drops SQLOCK(outer) across unblocksq(). This does no harm
	 * since write_now will drop that lock across the calls anyhow.
	 */
	mutex_enter(SQLOCK(outer));
	ASSERT(outer->sq_flags & SQ_WRITER);
	if (outer->sq_flags & SQ_QUEUED)
		write_now(outer);
	mutex_exit(SQLOCK(outer));
	/* sq_onext is stable since sq_count has not yet been decreased. */
	for (sq = outer->sq_onext; sq != outer; sq = sq->sq_onext) {
		if (sq != osq) {
			unblocksq(sq, SQ_WRITER, 0);
		} else {
			ASSERT(!(sq->sq_flags & SQ_WRITER));
		}
	}
	mutex_enter(SQLOCK(outer));
	outer->sq_flags &= ~SQ_WRITER;
#ifdef DEBUG
	for (sq = outer->sq_onext; sq != outer; sq = sq->sq_onext) {
		ASSERT(!(sq->sq_flags & SQ_WRITER));
	}
#endif
	if (outer->sq_flags & SQ_WANTWAKEUP) {
		outer->sq_flags &= ~SQ_WANTWAKEUP;
		cv_broadcast(&outer->sq_wait);
	}
	ASSERT(outer->sq_count > 0);
	outer->sq_count--;
	mutex_exit(SQLOCK(outer));
}

/*
 * Add another syncq to an outer perimeter.
 * Block out all other access to the outer perimeter while it is being
 * changed using blocksq.
 * Assumes that the caller has *not* done an outer_enter.
 *
 * Vulnerable to starvation in blocksq.
 */
static void
outer_insert(outer, sq)
	syncq_t	*outer, *sq;
{
	ASSERT(outer->sq_outer == NULL && outer->sq_onext != NULL &&
	    outer->sq_oprev != NULL);
	ASSERT(sq->sq_outer == NULL && sq->sq_onext == NULL &&
	    sq->sq_oprev == NULL);	/* Can't be in an outer perimeter */

	/* Get exclusive access to the outer perimeter list */
	blocksq(outer, SQ_BLOCKED, 0);
	ASSERT(outer->sq_flags & SQ_BLOCKED);
	ASSERT(!(outer->sq_flags & SQ_WRITER));

	mutex_enter(SQLOCK(sq));
	sq->sq_outer = outer;
	outer->sq_onext->sq_oprev = sq;
	sq->sq_onext = outer->sq_onext;
	outer->sq_onext = sq;
	sq->sq_oprev = outer;
	mutex_exit(SQLOCK(sq));
	unblocksq(outer, SQ_BLOCKED, 1);
}

/*
 * Remove a syncq from an outer perimeter.
 * Block out all other access to the outer perimeter while it is being
 * changed using blocksq.
 * Assumes that the caller has *not* done an outer_enter.
 *
 * Vulnerable to starvation in blocksq.
 */
static void
outer_remove(outer, sq)
	syncq_t	*outer, *sq;
{
	ASSERT(outer->sq_outer == NULL && outer->sq_onext != NULL &&
	    outer->sq_oprev != NULL);
	ASSERT(sq->sq_outer == outer);

	/* Get exclusive access to the outer perimeter list */
	blocksq(outer, SQ_BLOCKED, 0);
	ASSERT(outer->sq_flags & SQ_BLOCKED);
	ASSERT(!(outer->sq_flags & SQ_WRITER));

	mutex_enter(SQLOCK(sq));
	sq->sq_outer = NULL;
	sq->sq_onext->sq_oprev = sq->sq_oprev;
	sq->sq_oprev->sq_onext = sq->sq_onext;
	sq->sq_oprev = sq->sq_onext = NULL;
	mutex_exit(SQLOCK(sq));
	unblocksq(outer, SQ_BLOCKED, 1);
}

/*
 * Queue a defered become_writer callback for this outer perimeter.
 * If this is the first callback for this outer perimeter then add
 * this outer perimeter to the list of outer perimeters that
 * the become_writer_thread will process.
 *
 * Increments sq_count in the outer syncq to prevent the membership
 * of the outer perimeter (in terms of inner syncqs) to change while
 * the callback is pending.
 */
static void
queue_writer(outer, func, q, mp)
	syncq_t	*outer;
	void	(*func)();
	queue_t	*q;
	mblk_t	*mp;
{
	struct callback *callback;

	ASSERT(!MUTEX_HELD(SQLOCK(outer)));

	callback = (struct callback *)kmem_alloc(sizeof (struct callback),
						KM_SLEEP);
	if (callback == NULL)
		panic("queue_writer: kmem_alloc failed");

	callback->cb_fcn = func;
	callback->cb_queue = q;
	callback->cb_mp = mp;
	callback->cb_next = NULL;
	mutex_enter(SQLOCK(outer));
	outer->sq_count++;	/* Decremented when dequeued */
	ASSERT(outer->sq_count != 0);	/* Wraparound */
	if (outer->sq_cbhead == NULL) {
		/*
		 * First message. The setting of SQ_QUEUED is redundant
		 * if we are called from the first call in become_writer.
		 */
		outer->sq_cbhead = outer->sq_cbtail = callback;
		outer->sq_flags |= SQ_QUEUED;
		mutex_exit(SQLOCK(outer));
		/* signal become_writer thread */
		queue_writer_work(outer);
	} else {
		outer->sq_cbtail->cb_next = callback;
		outer->sq_cbtail = callback;
		mutex_exit(SQLOCK(outer));
	}
}

/*
 * Try and upgrade to write access at the outer perimeter. If this can
 * not be done without blocking then queue the callback to be done
 * by the become_writer_thread.
 *
 * This routine can only be called from put or service procedures plus
 * asynchronous callback routines that have properly entered to
 * queue (with enterq.) Thus become_writer assumes the caller has one claim
 * on the syncq associated with q.
 */
void
become_writer(q, mp, func)
	queue_t	*q;
	mblk_t	*mp;
	void	(*func)();
{
	syncq_t	*osq, *sq, *outer;
	int	failed;

	osq = q->q_syncq;
	ASSERT(osq->sq_count >= 1);
	outer = osq->sq_outer;
	if (outer == NULL)
		panic("become_writer: no outer perimeter");
	ASSERT(outer->sq_outer == NULL && outer->sq_onext != NULL &&
	    outer->sq_oprev != NULL);

	mutex_enter(SQLOCK(outer));
	/*
	 * If some thread is traversing sq_next, or if we are blocked by
	 * outer_insert or outer_remove, or if the we already have queued
	 * callbacks, then queue this callback for later processing.
	 */
	if (outer->sq_flags & SQ_GOAWAY) {
		/*
		 * Set SQ_QUEUED before dropping the lock - queue_writer
		 * will set SQ_QUEUED if this is the fist message.
		 */
		outer->sq_flags |= SQ_QUEUED;
		mutex_exit(SQLOCK(outer));
		queue_writer(outer, func, q, mp);
		return;
	}
	/*
	 * We are half-way to exclusive access to the outer perimeter.
	 * Prevent any outer_enter, become_writer, or outer_insert/remove
	 * while the inner syncqs are traversed.
	 */
	outer->sq_flags |= SQ_WRITER;
	outer->sq_count++;
	ASSERT(outer->sq_count != 0);	/* wraparound */
	mutex_exit(SQLOCK(outer));

	/*
	 * Check if we can run the function immediately. Mark all
	 * syncqs with the writer flag to prevent new entries into
	 * put and service procedures.
	 */
	failed = 0;
	for (sq = outer->sq_onext; sq != outer; sq = sq->sq_onext) {
		mutex_enter(SQLOCK(sq));
		ASSERT(!(sq->sq_flags & SQ_WRITER));
		if ((sq->sq_count > 0 && sq != osq) ||
		    sq->sq_count > 1)
			failed = 1;
		sq->sq_flags |= SQ_WRITER;
		mutex_exit(SQLOCK(sq));
	}
	if (failed) {
		/*
		 * Some other thread has a read claim on the outer perimeter.
		 * Queue the callback for deferred processing.
		 *
		 * queue_writer will set SQ_QUEUED before we drop SQ_WRITER
		 * so that other become_writer calls will queue their callbacks
		 * as well. queue_writer increments sq_count so we decrement
		 * to compensate for the our increment.
		 *
		 * Dropping SQ_WRITER enables the writer thread to work
		 * on this outer perimeter.
		 */
		queue_writer(outer, func, q, mp);
		mutex_enter(SQLOCK(outer));
		ASSERT(outer->sq_count > 1);
		outer->sq_count--;
		ASSERT(outer->sq_flags & SQ_WRITER);
		outer->sq_flags &= ~SQ_WRITER;
		if (outer->sq_flags & SQ_WANTWAKEUP) {
			outer->sq_flags &= ~SQ_WANTWAKEUP;
			cv_broadcast(&outer->sq_wait);
		}
		mutex_exit(SQLOCK(outer));
		return;
	}

#ifdef notdef
	/*
	 * The below comment is NOT TRUE!
	 *	It is possible for another thread to come in between us setting
	 *	SQ_WRITER on the outer syncq and the loop setting SQ_WRITER
	 *	on an individual syncq. If this thread calls become_writer
	 *	(which will queue the request) and returns before the
	 *	check on sq_count then the first become_writer will succeed.
	 */
	/*
	 * No other thread can have queued a writer callback yet since, when
	 * we traversed the inner syncq they all had a zero sq_count and we set
	 * SQ_WRITER as part of the traversal.
	 */
	ASSERT(!(outer->sq_flags & SQ_QUEUED) && outer->sq_cbhead == NULL);
#endif
	/* Can run it immediately */
	(*func)(q, mp);

#ifdef notdef
	/*
	 * XXX This assumes that the writer callback functions do not
	 * call become_writer themselves.
	 */
	ASSERT(!(outer->sq_flags & SQ_QUEUED) && outer->sq_cbhead == NULL);
#endif

	outer_exit(outer, (syncq_t *)NULL);
}

/*
 * Dequeue all writer callbacks from the outer perimeter and run them.
 */
static void
write_now(outer)
	syncq_t	*outer;
{
	struct callback *callback;

	ASSERT(MUTEX_HELD(SQLOCK(outer)));
	ASSERT(outer->sq_outer == NULL && outer->sq_onext != NULL &&
	    outer->sq_oprev != NULL);
	while ((callback = outer->sq_cbhead) != NULL) {
		outer->sq_cbhead = callback->cb_next;
		ASSERT(outer->sq_count != 0);
		outer->sq_count--;	/* Incremented when enqueued. */
		mutex_exit(SQLOCK(outer));
		/*
		 * Make sure that the queue is "claimed" when the callback
		 * is run.
		 */
		claimq(callback->cb_queue);
		(*callback->cb_fcn)(callback->cb_queue, callback->cb_mp);
		releaseq(callback->cb_queue);
		kmem_free((caddr_t)callback, sizeof (struct callback));
		mutex_enter(SQLOCK(outer));
	}
	outer->sq_flags &= ~SQ_QUEUED;
	outer->sq_cbtail = NULL;
	ASSERT(MUTEX_HELD(SQLOCK(outer)));
}


/*
 * Writer thread operations
 */

/*
 * Queue an outer perimeter to be processes by the become_writer thread.
 */
static void
queue_writer_work(outer)
	syncq_t	*outer;
{
	struct writer_work	*ww;

	ASSERT(!MUTEX_HELD(SQLOCK(outer)));

	ww = (struct writer_work *)kmem_alloc(sizeof (struct writer_work),
					KM_SLEEP);
	if (ww == NULL)
		panic("queue_writer_work: kmem_alloc failed\n");
	ww->ww_outer = outer;
	ww->ww_next = NULL;
	mutex_enter(&writer_lock);
	if (writer_work == NULL) {
		writer_work = writer_tail = ww;
		cv_broadcast(&writer_wait);
	} else {
		writer_tail->ww_next = ww;
		writer_tail = ww;
	}
	mutex_exit(&writer_lock);
}

static void
become_writer_thread()
{
	struct writer_work *ww;
	syncq_t	*outer;

	for (;;) {
		mutex_enter(&writer_lock);
		while ((ww = writer_work) == NULL)
			cv_wait(&writer_wait, &writer_lock);
		writer_work = ww->ww_next;
		mutex_exit(&writer_lock);
		outer = ww->ww_outer;
		kmem_free((caddr_t)ww, sizeof (struct writer_work));

		/*
		 * Note that SQ_WRITER is used on the outer perimeter
		 * to signal that a become_writer is either investigating
		 * running or that it is actually running a function.
		 */
		outer_enter(outer, (syncq_t *)NULL, SQ_BLOCKED|SQ_WRITER);

		/*
		 * All inner syncq are empty and have SQ_WRITER set
		 * to block entering the outer perimeter.
		 *
		 * We do not need to explicitely call write_now since
		 * outer_exit does it for us.
		 */
		outer_exit(outer, (syncq_t *)NULL);
	}
	/* NOTREACHED */
}

/* Handling of delayed messages on the inner syncq. */

/*
 * The list of messages on the inner syncq is referenced through
 * sq_head and sq_tail. The list of messages is doubly linked using
 * b_next and b_prev. The first message has a NULL b_prev and
 * the last message has a NULL b_next.
 */

/*
 * Perform delayed processing. The caller has to make sure that it is safe
 * to enter the syncq (e.g. by checking that none of the SQ_STAYAWAY bits are
 * set.)
 * Assume that the caller has a claim on the syncq.
 */
void
drain_syncq(sq)
	syncq_t	*sq;
{
	queue_t	*qp;
	mblk_t	*bp, *next;
	int	caller_unsafe;
	int	queue_unsafe;
	int	(*putproc)();
	struct qinit	*qi;

	TRACE_1(TR_FAC_STREAMS_FR, TR_DRAIN_SYNCQ_START,
		"drain_syncq start:%X", sq);
	ASSERT(MUTEX_HELD(SQLOCK(sq)));
	ASSERT((sq->sq_outer == NULL && sq->sq_onext == NULL &&
		sq->sq_oprev == NULL) ||
		(sq->sq_outer != NULL && sq->sq_onext != NULL &&
		sq->sq_oprev != NULL));
	/*
	 * sq_head might be NULL since SQ_QUEUED is not reset by drain_syncq
	 * until after sq_head has been set to NULL.
	 */
	ASSERT(sq->sq_flags & SQ_QUEUED);
	ASSERT(sq->sq_count > 0);
	/*
	 * Make sure that caller_unsafe and queue_unsafe can be compared.
	 */
	caller_unsafe = (UNSAFE_DRIVER_LOCK_HELD() != 0);
	queue_unsafe = ((sq->sq_flags & SQ_UNSAFE) != 0);
	while ((bp = sq->sq_head) != NULL) {
		ASSERT(bp->b_queue && bp->b_queue->q_syncq == sq);
		next = bp->b_next;
		qp = bp->b_queue;
		sq->sq_head = next;
		if (next == NULL) {
			sq->sq_tail = NULL;
		} else {
			next->b_prev = NULL;
		}
		bp->b_next = NULL;
		ASSERT(bp->b_prev == NULL);
		ASSERT(bp->b_datap->db_ref != 0);
		qi = qp->q_qinfo;
		mutex_exit(SQLOCK(sq));
		putproc = qi->qi_putp;

		/*
		 * We have to drop SQLOCK before attempting to get the
		 * unsafe_driver lock.
		 */
		if (caller_unsafe != queue_unsafe) {
			if (caller_unsafe)
				/* caller is unsafe, queue is safe */
				mutex_exit(&unsafe_driver);
			else
				/* caller is safe, queue is unsafe */
				mutex_enter(&unsafe_driver);
		}
		ASSERT(!queue_unsafe || UNSAFE_DRIVER_LOCK_HELD());

		(void) (*putproc)(qp, bp);
		if (caller_unsafe != queue_unsafe) {
			if (caller_unsafe)
				/* caller is unsafe, queue is safe */
				mutex_enter(&unsafe_driver);
			else
				/* caller is safe, queue is unsafe */
				mutex_exit(&unsafe_driver);
		}
		ASSERT(!caller_unsafe || UNSAFE_DRIVER_LOCK_HELD());
		mutex_enter(SQLOCK(sq));
	}
	sq->sq_flags &= ~SQ_QUEUED;
	ASSERT(MUTEX_HELD(SQLOCK(sq)));
	TRACE_1(TR_FAC_STREAMS_FR, TR_DRAIN_SYNCQ_END,
		"drain_syncq end:%X", sq);
}

/*
 * Add a message to the syncq. Set SQ_QUEUED if this was the first
 * message.
 */
void
fill_syncq(sq, q, mp)
	syncq_t	*sq;
	queue_t	*q;
	mblk_t	*mp;
{
	ASSERT(MUTEX_HELD(SQLOCK(sq)));
	ASSERT(mp->b_next == NULL);
	ASSERT(mp->b_prev == NULL);
	ASSERT(q->q_syncq == sq);
	ASSERT((sq->sq_outer == NULL && sq->sq_onext == NULL &&
		sq->sq_oprev == NULL) ||
		(sq->sq_outer != NULL && sq->sq_onext != NULL &&
		sq->sq_oprev != NULL));

	TRACE_3(TR_FAC_STREAMS_FR, TR_FILL_SYNCQ,
		"fill_syncq:%X %X %X", sq, q, mp);
	mp->b_queue = q;
	if (sq->sq_head == NULL) {
		ASSERT(sq->sq_tail == NULL);
		sq->sq_head = sq->sq_tail = mp;
		sq->sq_flags |= SQ_QUEUED;
	} else {
		ASSERT(sq->sq_head->b_prev == NULL);
		ASSERT(sq->sq_head == sq->sq_tail ?
			sq->sq_head->b_next == NULL :
			sq->sq_head->b_next != NULL);
		ASSERT(sq->sq_tail != NULL);
		ASSERT(sq->sq_tail->b_next == NULL);
		ASSERT(sq->sq_head == sq->sq_tail ?
			sq->sq_tail->b_prev == NULL :
			sq->sq_tail->b_prev != NULL);
		mp->b_prev = sq->sq_tail;
		sq->sq_tail->b_next = mp;
		sq->sq_tail = mp;
	}
}

/*
 * Remove all messages from a syncq (if qp is NULL) or remove all messages
 * that would be put into qp by drain_syncq.
 * Used when deleting the syncq (qp == NULL) or when detaching
 * a queue (qp != NULL).
 */
void
flush_syncq(sq, qp)
	syncq_t		*sq;
	queue_t		*qp;
{
	mblk_t		*bp, *next, *prev;
	queue_t		*qp2;

	mutex_enter(SQLOCK(sq));
	/*
	 * Walk sq_head and remove all mblks that
	 *	- match qp if qp is set
	 *	- all if qp is not set
	 */
	for (bp = sq->sq_head; bp != NULL; bp = next) {
		next = bp->b_next;
		prev = bp->b_prev;
		ASSERT(bp->b_queue && bp->b_queue->q_syncq == sq);
		if (qp == NULL || qp == bp->b_queue) {
			/* delete bp from sq_head/sq_tail */
			if (prev == NULL) {
				/* Deleting first */
				ASSERT(sq->sq_head == bp);
				sq->sq_head = next;
				if (next == NULL) {
					/* .. and last */
					ASSERT(sq->sq_tail == bp);
					sq->sq_tail = NULL;
				} else
					next->b_prev = NULL;
			} else {
				prev->b_next = next;
				if (next == NULL) {
					/* Deleting last */
					ASSERT(sq->sq_tail == bp);
					sq->sq_tail = prev;
				} else {
					/* In the middle */
					next->b_prev = prev;
				}
			}
			bp->b_prev = bp->b_next = NULL;
			/* Drop SQLOCK across putnext */
			mutex_exit(SQLOCK(sq));
			if ((qp2 = bp->b_queue) != NULL &&
			    qp2->q_next != NULL)
				putnext(qp2, bp);
			else
				freemsg_flush(bp);
			mutex_enter(SQLOCK(sq));
		}
	}
	if (sq->sq_head == NULL) {
		ASSERT(sq->sq_tail == NULL);
		sq->sq_flags &= ~SQ_QUEUED;
	}
	ASSERT(sq->sq_head == NULL || sq->sq_tail != NULL);
	mutex_exit(SQLOCK(sq));
}

#undef QLOCK
/*
 * replacement for QLOCK macro for those that can't use it.
 */
kmutex_t	*
QLOCK(q)
queue_t	*q;
{
	return (&(q)->q_lock);
}
