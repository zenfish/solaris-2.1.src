/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_INET_INET_MT_
#define	_INET_INET_MT_

#include <sys/debug.h>	/* For ASSERT */

/*
 * This header provides encapsulation for the six module entry points in order
 * to run properly in the SunOS 5.0 MultiThread Streams environment.  This
 * file is included from module specific header files which must first set
 * up a series of macros for substitutions in this file.  This wouldn't be
 * quite as bad as it is, if only sub-string substitution worked properly,
 * but at the moment it doesn't.  So, here is the list of symbols that must
 * be defined before including this file:
 *
 *	INETMT_OPEN, INETMT_CLOSE, INETMT_RPUT, INETMT_WPUT must be defined
 *		to be the open, close, rput and wput routine names used in
 *		the module source file, e.g., tcp_open, tcp_close, tcp_rput,
 *		and tcp_wput.
 *	INETMT_OPEN_LOCAL, INETMT_CLOSE_LOCAL, INETMT_RPUT_LOCAL, and
 *		INETMT_WPUT_LOCAL must be defined to be a slightly different
 *		form of the usual names, e.g., tcp_open_local, etc.  (Sub-
 *		string substitution in #define directives would really help
 *		out!)
 *	INETMT_RSRV and INETMT_RSRV_LOCAL should be defined only if the
 *		module has a read service routine.
 *	INETMT_WSRV and INETMT_WSRV_LOCAL should be defined only if the
 *		module has a write service routine.
 *	INETMT_RW_LOCK must be defined to be the name to be used for the
 *		module reader/writer lock, e.g., tcp_rw_lock.
 *	INETMT_LOCK_NAME must be defined to be a string to use to identify the
 *		module reader/writer lock, e.g, "TCP R/W Lock".
 *	INETMT_MODULE_SYNCH should be defined only if the module requires
 *		module level synchronization, i.e., single-thread access at
 *		all times.
 *	INETMT_DEBUG_NAME may be defined to be a debug prefix string, if
 *		generation of debugging messages is desired, e.g., "tcp".
 *		If debugging messages are not desired, leave this undefined.
 *	INETMT_DP_MUTEX must be defined to be the name of the mutex used for
 *		the dp list. Note: the variable is declared in this file.
 *	INETMT_DP_LIST must be defined to be the name of the dp list.
 *		Note: the variable is declared in this file.
 *	INETMT_DP_LAST must be defined to be the name of the tail pointer for
 *		the dp list. Note: the variable is declared in this file.
 *
 */

#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/ddi.h>

#ifdef	OUTER_PERIMETER
staticf	int
INETMT_OPEN (q, devp, flag, sflag, credp)
	queue_t	* q;
	dev_t	* devp;
	int	flag;
	int	sflag;
	cred_t	* credp;
{
	int	ret;

	qprocson(q);
	ret = INETMT_OPEN_LOCAL(q, devp, flag, sflag, credp);
	if (ret)
		qprocsoff(q);
	return (ret);
}

staticf	int
INETMT_CLOSE (q)
	queue_t	* q;
{
	int	ret;

	qprocsoff(q);
	ret = INETMT_CLOSE_LOCAL(q);
	return (ret);
}

#undef	INETMT_RPUT_LOCAL
#undef	INETMT_RSRV_LOCAL
#undef	INETMT_WPUT_LOCAL
#undef	INETMT_WSRV_LOCAL

#undef	INETMT_RPUT
#undef	INETMT_RSRV
#undef	INETMT_WPUT
#undef	INETMT_WSRV

#else	/* OUTER_PERIMETER */

#ifdef	INETMT_DEBUG_NAME
#define	inetmt_dbg(a)	if (inetmt_debug) printf a
#else
#define	inetmt_dbg(a)	/* */
#endif

#ifdef	INETMT_MODULE_SYNCH
#define	INETMT_RW_LEVEL		RW_WRITER
#define	DO_JOB(op)		DO_WRITER(op, rw_exit)
#else
#define	INETMT_RW_LEVEL		RW_READER
#define	DO_JOB(op)		op; rw_exit(&INETMT_RW_LOCK)
#endif

#define	MUST_BLOCK(mp)		((mp)->b_flag & MSGNOGET)
#define	MUST_QUEUE(mp)		(INETMT_DP_LAST)

/*
 * The following macro is common code that is executed once the writer lock
 * has been obtained.  The supplied operation is invoked, the lock is
 * downgraded to reader status, and any deferred putnexts are then run.
 * Note that there are very similar sections of code in the INETMT_OPEN
 * and INETMT_CLOSE functions which need to change if this macro changes.
 */
static int processing_dplist;	/* protected by INETMT_DP_MUTEX */
#define	DO_WRITER(operation, relfn)                                     \
        {                                                               \
        mblk_t * mp1; queue_t * q1;                                     \
        operation;                                                      \
        relfn(&INETMT_RW_LOCK);                                         \
        mutex_enter(&INETMT_DP_MUTEX);                                  \
        if (!processing_dplist) {                                       \
                processing_dplist = 1;                                  \
                while ((mp1 = INETMT_DP_LIST) != nilp(mblk_t)) {        \
                        INETMT_DP_LIST = mp1->b_next;                   \
                        mutex_exit(&INETMT_DP_MUTEX);                   \
                        q1 = (queue_t *)mp1->b_prev;                    \
                        mp1->b_next = nilp(mblk_t);                     \
                        mp1->b_prev = nilp(mblk_t);                     \
                        mp1->b_flag |= MSGNOGET;                        \
                        put(q1, mp1);                                   \
			releaseq(q1);	/* Claimed before scheduling delayed put */\
                        mutex_enter(&INETMT_DP_MUTEX);                  \
                }                                                       \
                INETMT_DP_LAST = nilp(mblk_t);                          \
                processing_dplist = 0;                                  \
        }                                                               \
        mutex_exit(&INETMT_DP_MUTEX);                                   \
        inetmt_dbg(("do_writer: %s: now reader\n", INETMT_DEBUG_NAME)); \
        }
 
/*
 * The following macro is used to fork off a clean thread when we need to
 * wait for a writer lock or reschedule service.  Try to create a new thread,
 * and if that fails, resort to a one-tick timeout.
 */
#define	INETMT_THREAD(fn, arg)						\
	if (thread_create(0, 0, fn, (caddr_t)arg, 0, &p0, TS_RUN, 60) == 0) \
		timeout(fn, (caddr_t)arg, 1L);

staticf	void	inetmt_become_writer(queue_t * q, mblk_t * mp, pfi_t pfi);
staticf	void	inetmt_become_writer_wait(caddr_t ptr);
staticf	int	INETMT_CLOSE_LOCAL(queue_t * q);
staticf	boolean_t	inetmt_delayed_put(queue_t * q, mblk_t * mp);
staticf	void	inetmt_delayed_service(caddr_t ptr);
staticf	int	INETMT_OPEN_LOCAL(queue_t * q, dev_t * devp, int flag,
			int sflag, cred_t * credp);
staticf	void	INETMT_RPUT_LOCAL(queue_t * q, mblk_t * mp);
#ifdef	INETMT_RSRV
staticf	void	INETMT_RSRV_LOCAL(queue_t * q);
#endif
staticf	void	INETMT_WPUT_LOCAL(queue_t * q, mblk_t * mp);
#ifdef	INETMT_WSRV
staticf	void	INETMT_WSRV_LOCAL(queue_t * q);
#endif

/*
 * The delayed putnext queue.  Writer threads must not put messages up or
 * down stream since that could result in a thread attempting to reenter the
 * module as a reader, which would block forever.  Therefore, putnext calls
 * in writer context must be directed onto the delayed putnext queue.
 * Following the downgrade to reader status, the same thread then drives the
 * messages.  Threads that fail to obtain the reader lock on entry to the
 * put procedures while a writer is active also enqueue their jobs for later
 * processing on this same queue.  Consequently, the manipulation of this list
 * is guarded by a mutex.
 */
static	mblk_t	* INETMT_DP_LIST;
static	mblk_t	* INETMT_DP_LAST;
static	kmutex_t  INETMT_DP_MUTEX;

static	krwlock_t INETMT_RW_LOCK;

#ifdef	INETMT_DEBUG_NAME
static	boolean_t	inetmt_debug = true;
#else
static	boolean_t	inetmt_debug = false;
#endif

static kthread_id_t inetmt_writer_thread;
static mblk_t	* inetmt_writer_queue;
static mblk_t	* inetmt_writer_last;
static kmutex_t	  inetmt_writer_mutex;
static kcondvar_t inetmt_writer_wait;

static void
inetmt_writer()
{
	queue_t	* q;
	mblk_t	* mp;
	pfi_t	pfi;
	
	while (1) {
		mutex_enter(&inetmt_writer_mutex);
		while (inetmt_writer_queue == NULL)
			cv_wait(&inetmt_writer_wait, &inetmt_writer_mutex);
		mp = inetmt_writer_queue;
		inetmt_writer_queue = mp->b_next;
		if (inetmt_writer_queue == NULL)
			inetmt_writer_last = NULL;
		mutex_exit(&inetmt_writer_mutex);
		mp->b_next = NULL;
		pfi = (pfi_t)mp->b_prev;
		q = mp->b_queue;
		mp->b_prev = NULL;
		mp->b_queue = NULL;
		/* Wait for writer status. */
		enterq(q);
		rw_enter(&INETMT_RW_LOCK, RW_WRITER);
		DO_WRITER((*pfi)(q, mp), rw_exit);
		leaveq(q);
		releaseq(q);	/* Claimed before scheduling delayed processing */
	}
}

/*
 * The generic become_writer routine.  Modules call here already in reader
 * context.  We attempt to upgrade to writer.  If successful, we run the
 * job requested.  If not, we arrange to get called back on a thread that
 * can wait for the writer lock.  In either case, the caller does not know
 * whether the job has been run on return, so it should not depend on any
 * side-effects.
 */
staticf	void
inetmt_become_writer (q, mp, pfi)
	queue_t	* q;
	mblk_t	* mp;
	pfi_t	pfi;
{
	inetmt_dbg(("inetmt_become_writer: %s: q 0x%x, pfi 0x%x\n",
		INETMT_DEBUG_NAME, q, pfi));
	/* Try to upgrade to writer status right now. */
	if (rw_tryupgrade(&INETMT_RW_LOCK)) {
		DO_WRITER((*pfi)(q, mp), rw_exit);
		rw_enter(&INETMT_RW_LOCK, RW_READER);
		inetmt_dbg(("inetmt_become_writer: %s: bye\n",
			INETMT_DEBUG_NAME));
		return;
	}
	/* Didn't get it.  Store state in mp and arrange for a callback. */
	mp->b_queue = q;
	mp->b_prev = (mblk_t *)pfi;
	mp->b_next = nilp(mblk_t);
	inetmt_dbg(("inetmt_become_writer: %s: **deferred**, q 0x%x, mp 0x%x\n",
		INETMT_DEBUG_NAME, q, mp));
	/* Make sure nobody closes the stream while we delay */
	claimq(q);
	mutex_enter(&inetmt_writer_mutex);
	if (inetmt_writer_queue == NULL) 
		inetmt_writer_queue = mp;
	else
		inetmt_writer_last->b_next = mp;
	inetmt_writer_last = mp;
	cv_broadcast(&inetmt_writer_wait);
	mutex_exit(&inetmt_writer_mutex);
}

/*
 * This routine is used when close and open can not run the dp_list
 * since qprocsoff has been called (or qprocson has not been called
 * in the open case.
 */
staticf
void inetmt_dequeue_delayed()
{
	mblk_t	* mp1;
	queue_t	* q1;

	mutex_enter(&INETMT_DP_MUTEX);
	while ((mp1 = INETMT_DP_LIST) != nilp(mblk_t)) {
		INETMT_DP_LIST = mp1->b_next;
		mutex_exit(&INETMT_DP_MUTEX);
		q1 = (queue_t *)mp1->b_prev;
		mp1->b_next = nilp(mblk_t);
		mp1->b_prev = nilp(mblk_t);
		mp1->b_flag |= MSGNOGET;
		put(q1, mp1);
		releaseq(q1);	/* Claimed before scheduling delayed put */
		mutex_enter(&INETMT_DP_MUTEX);
	}
	INETMT_DP_LAST = nilp(mblk_t);
	mutex_exit(&INETMT_DP_MUTEX);
}

/*
 * Module close wrapper.  We wait to obtain the writer lock, then call the
 * real close routine.  Following a downgrade to reader status, we run the
 * deferred putnext queue.
 */
staticf	int
INETMT_CLOSE (q)
	queue_t	* q;
{
	int	ret;

	inetmt_dbg(("%s_close: q 0x%x\n", INETMT_DEBUG_NAME, q));
	/*
	 * It's our job to call qprocsoff before returning.  The guidelines
	 * state that we are really supposed to call qprocsoff before
	 * deallocating the instance data and zeroing q_ptr.  TO avoid
	 * deadlock we can not hold the writer lock while calling qprocsoff,
	 * but that is not a problem since the close routine can call 
	 * putnext even after qprocsoff has been called.
	 */
#ifndef INETMT_NO_QPROCSOFF
	qprocsoff(q);
#endif
	/* Enter as writer.  In this context, we can wait. */
	rw_enter(&INETMT_RW_LOCK, RW_WRITER);
	ret = INETMT_CLOSE_LOCAL(q);
	rw_exit(&INETMT_RW_LOCK);
	/*
	 * Run any messages that have been queued up while we were holding
	 * the writer lock.
	 */
	inetmt_dequeue_delayed();

	inetmt_dbg(("%s_close: bye, q 0x%x, ret %d\n", INETMT_DEBUG_NAME, q,
		ret));
	return (ret);
}

/*
 * inetmt_delayed_put is called by the put wrappers when they are unable to
 * obtain a reader reference.  It arranges to get the current job on the
 * delayed put queue.  It returns true if the job is in fact enqueued.  If
 * after obtaining the delayed put mutex we find that the writer has exited,
 * we return false, and the caller proceeds to process the job now.  Note
 * that we carefully overlap the dp mutex and the writer lock to ensure that
 * there is no processing leak.
 */
staticf	boolean_t
inetmt_delayed_put (q, mp)
	queue_t	* q;
	mblk_t	* mp;
{
	/* Get the delayed put mutex. */
	mutex_enter(&INETMT_DP_MUTEX);
	/*
	 * Make sure that the writer is still active.  (Note that the writer
	 * can not drop the lock while we hold the dp mutex.)
	 */
	if (!MUST_QUEUE(mp) &&
	    rw_tryenter(&INETMT_RW_LOCK, INETMT_RW_LEVEL)) {
		/* It's clear now, back to the regular path. */
		mutex_exit(&INETMT_DP_MUTEX);
		return (false);
	}
	/* Make sure nobody closes the stream while we delay */
	claimq(q);
	/* Save state in the message and put it on the list. */
	mp->b_next = nilp(mblk_t);
	mp->b_prev = (mblk_t *)q;
	if (!INETMT_DP_LIST)
		INETMT_DP_LIST = mp;
	else
		INETMT_DP_LAST->b_next = mp;
	INETMT_DP_LAST = mp;
	mutex_exit(&INETMT_DP_MUTEX);
	inetmt_dbg(("inetmt_delayed_put: %s: q 0x%x, mp 0x%x\n",
		INETMT_DEBUG_NAME, q, mp));
	return (true);
}

/*
 * When the service wrappers are unable to obtain a reader reference, they
 * start a new thread to wait for one.  That thread runs this routine.  However,
 * we can't simply call the service routine, since we have to properly enter
 * the queue through the Streams framework.  Therefore, since we don't know
 * how to do that directly, we reenable the queue and leave.
 */
staticf	void
inetmt_delayed_service (ptr)
	caddr_t	ptr;
{
	queue_t	* q = (queue_t *)ptr;

	rw_enter(&INETMT_RW_LOCK, INETMT_RW_LEVEL);
	qenable(q);
	rw_exit(&INETMT_RW_LOCK);
	releaseq(q);	/* Claimed before scheduling delayed service */
}

/*
 * The open processing wrapper.  We wait for writer status, call the real
 * open routine, process the deferred putnext queue, and whatever all else
 * the framework expects us to do.
 */
staticf	int
INETMT_OPEN (q, devp, flag, sflag, credp)
	queue_t	* q;
	dev_t	* devp;
	int	flag;
	int	sflag;
	cred_t	* credp;
{
static	boolean_t	initialized = false;
	int	ret;

	inetmt_dbg(("%s_open: q 0x%x, flags 0x%x\n",
		INETMT_DEBUG_NAME, q, q->q_flag));

	if (!initialized) {
		static char	mutex_name[40];
		/*
		 * One time initialization of our reader/writer lock and
		 * associated delayed putnext mutex.
		 */
/* RW_DEFAULT should really be RW_DRIVER, but that currently does not work. */
		rw_init(&INETMT_RW_LOCK, INETMT_LOCK_NAME, RW_DEFAULT,
			nilp(void));
		sprintf(mutex_name, "%s Mutex", INETMT_LOCK_NAME);
		mutex_init(&INETMT_DP_MUTEX, mutex_name,
			MUTEX_DEFAULT, 0);

		sprintf(mutex_name, "%s Writer Mutex", INETMT_LOCK_NAME);
		mutex_init(&inetmt_writer_mutex, mutex_name,
			   MUTEX_DEFAULT, 0);
		sprintf(mutex_name, "%s Writer Wait", INETMT_LOCK_NAME);
		cv_init(&inetmt_writer_wait, mutex_name, CV_DEFAULT, NULL);
		inetmt_writer_thread = thread_create(0, 0, inetmt_writer, 
						     (caddr_t)0, 0, &p0, 
						     TS_RUN, 60);
		if (inetmt_writer_thread == 0) {
			mi_panic("failed to create inetmt_writer thread");
		}

		initialized = true;
	}

	/* Wait for the writer lock. */
	rw_enter(&INETMT_RW_LOCK, RW_WRITER);
	/*
	 * We have to call qprocson before return, and before any putnexts,
	 * but only if the open succeeded. Thus we always call qprocson
	 * here since we do not delay any putnexts during the open. If there
	 * were open errors we do a qprocsoff do undo this. This will be safe
	 * since we are holding the INETMT_RW_LOCK thus no other thread
	 * can enter the queue.
	 */
#ifndef INETMT_NO_QPROCSOFF
	qprocson(q);
#endif
	inetmt_dbg(("%s_open: qprocson, q 0x%x\n", INETMT_DEBUG_NAME,
		    q));

	/* Call the real open routine. */
	ret = INETMT_OPEN_LOCAL(q, devp, flag, sflag, credp);
	if (ret) {
#ifndef INETMT_NO_QPROCSOFF
		qprocsoff(q);
#endif
		inetmt_dbg(("%s_open: qprocsoff, q 0x%x\n", INETMT_DEBUG_NAME,
			q));
	}
	rw_exit(&INETMT_RW_LOCK);
	/*
	 * Run any messages that have queued up while we
	 * were holding the writer lock.
	 */
	inetmt_dequeue_delayed();

	inetmt_dbg(("%s_open: bye, q 0x%x, ret %d\n", INETMT_DEBUG_NAME, q,
		ret));
	return (ret);
}

staticf	void
INETMT_RPUT (q, mp)
	queue_t	* q;
	mblk_t	* mp;
{
	ASSERT(q->q_ptr);
	inetmt_dbg((">%s_rput<", INETMT_DEBUG_NAME));
	if (MUST_BLOCK(mp)) {
		rw_enter(&INETMT_RW_LOCK, INETMT_RW_LEVEL);
		mp->b_flag &= ~MSGNOGET;
	} else 	if ((MUST_QUEUE(mp) ||
	    !rw_tryenter(&INETMT_RW_LOCK, INETMT_RW_LEVEL)) &&
	    inetmt_delayed_put(q, mp)) {
		inetmt_dbg(("<%s_rput*>", INETMT_DEBUG_NAME));
		return;
	}
	DO_JOB(INETMT_RPUT_LOCAL(q, mp));
	inetmt_dbg(("<%s_rput>", INETMT_DEBUG_NAME));
	return;
}

#ifdef	INETMT_RSRV
staticf	void
INETMT_RSRV (q)
	queue_t	* q;
{
	ASSERT(q->q_ptr);
	inetmt_dbg((">%s_rsrv<", INETMT_DEBUG_NAME));
	if (!rw_tryenter(&INETMT_RW_LOCK, INETMT_RW_LEVEL)) {
		/* Make sure nobody closes the stream while we delay */
		claimq(q);
		INETMT_THREAD(inetmt_delayed_service, q);
		inetmt_dbg(("<%s_rsrv*>", INETMT_DEBUG_NAME));
		return;
	}
	DO_JOB(INETMT_RSRV_LOCAL(q));
	inetmt_dbg(("<%s_rsrv>", INETMT_DEBUG_NAME));
}
#endif

staticf	void
INETMT_WPUT (q, mp)
	queue_t	* q;
	mblk_t	* mp;
{
	ASSERT(q->q_ptr);
	inetmt_dbg((">%s_wput<", INETMT_DEBUG_NAME));
	if (MUST_BLOCK(mp)) {
		rw_enter(&INETMT_RW_LOCK, INETMT_RW_LEVEL);
		mp->b_flag &= ~MSGNOGET;
	} else 	if ((MUST_QUEUE(mp) ||
	    !rw_tryenter(&INETMT_RW_LOCK, INETMT_RW_LEVEL)) &&
	    inetmt_delayed_put(q, mp)) {
		inetmt_dbg(("<%s_wput*>", INETMT_DEBUG_NAME));
		return;
	}
	DO_JOB(INETMT_WPUT_LOCAL(q, mp));
	inetmt_dbg(("<%s_wput>", INETMT_DEBUG_NAME));
	return;
}

#ifdef	INETMT_WSRV
staticf	void
INETMT_WSRV (q)
	queue_t	* q;
{
	ASSERT(q->q_ptr);
	inetmt_dbg((">%s_wsrv<", INETMT_DEBUG_NAME));
	if (!rw_tryenter(&INETMT_RW_LOCK, INETMT_RW_LEVEL)) {
		/* Make sure nobody closes the stream while we delay */
		claimq(q);
		INETMT_THREAD(inetmt_delayed_service, q);
		inetmt_dbg(("<%s_wsrv*>", INETMT_DEBUG_NAME));
		return;
	}
	DO_JOB(INETMT_WSRV_LOCAL(q));
	inetmt_dbg(("<%s_wsrv>", INETMT_DEBUG_NAME));
}
#endif

/*
 * The code that includes this file must use the macro become_writer which
 * gets redefined here.  In the source file itself, this macro can be
 * predefined for single-thread mode for portability, before this file is
 * included.  (Modules that define INETMT_MODULE_SYNCH do not use
 * become_writer.)
 */
#ifdef	become_writer
#undef	become_writer
#endif
#define	become_writer	inetmt_become_writer

#endif	/* ! OUTER_PERIMETER */

#endif	/* _INET_INET_MT_ */
