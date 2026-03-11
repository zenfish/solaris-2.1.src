/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)putnext.c	1.4	91/05/29 SMI"	/* from SVr4.0 1.39 */

/*		UNIX Device Driver Interface functions
 *	This file contains the C-versions of putnext() and put().
 *	Assembly language versions exist for some architectures.
 */

#include <sys/types.h>
#include <sys/systm.h>
#include <sys/debug.h>
#include <sys/t_lock.h>
#include <sys/cmn_err.h>
#include <sys/stream.h>
#include <sys/thread.h>
#include <sys/strsubr.h>
#include <sys/ddi.h>
#include <sys/vtrace.h>

/*
 * function: putnext()
 * purpose:  call the put routine of the queue linked to qp
 *
 * Note: this function is written to perform well on modern computer
 * architectures by e.g. preloading values into registers and "smearing" out
 * code.
 */
int
putnext(qp, mp)
	queue_t	*qp;
	mblk_t	*mp;
{
	syncq_t		*sq;
	int		ret;
	u_long		count;
	u_long		flags;
	struct qinit	*qi;
	int		(*putproc)();
	struct stdata	*stp;

	TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_START,
		"putnext_start:(%X, %X)", qp, mp);

	ASSERT(mp->b_datap->db_ref != 0);
	ASSERT(mp->b_next == NULL && mp->b_prev == NULL);
	stp = STREAM(qp);
	ASSERT(stp != NULL);
	flags = qp->q_flag;
	/*
	 * Prevent q_next from changing by holding sd_lock until
	 * acquiring SQLOCK.
	 */
	mutex_enter(&stp->sd_lock);
	if (flags & QUNSAFE) {
		/* Coming from an unsafe module */
		mutex_exit(&stp->sd_lock);
		ASSERT(UNSAFE_DRIVER_LOCK_HELD() || panicstr);
		/* Do the claimq before dropping the unsafe driver lock */
		claimq(qp);
		mutex_exit(&unsafe_driver);
		ret = put(qp->q_next, mp);
		releaseq(qp);
		mutex_enter(&unsafe_driver);
		TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
			"putnext_end:(%X, %X) done", qp, mp);
		return (ret);
	}
	ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	qp = qp->q_next;
	sq = qp->q_syncq;
	ASSERT(sq != NULL);
	qi = qp->q_qinfo;
	mutex_enter(SQLOCK(sq));
	mutex_exit(&stp->sd_lock);
	count = sq->sq_count;
	flags = sq->sq_flags;
	if (flags & (SQ_GOAWAY|SQ_HOT|SQ_UNSAFE)) {
		if (flags & SQ_GOAWAY) {
			fill_syncq(sq, qp, mp);
			mutex_exit(SQLOCK(sq));
			TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
				"putnext_end:(%X, %X) done", qp, mp);
			return (0);
		}
		if (flags & SQ_UNSAFE) {
			sq->sq_count = count + 1;
			ASSERT(sq->sq_count != 0);	/* Wraparound */
			sq->sq_flags = flags | SQ_EXCL;
			mutex_exit(SQLOCK(sq));
			putproc = qi->qi_putp;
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
				/* XXX re-ordering of messages? */
				fill_syncq(sq, qp, mp);
				mutex_exit(SQLOCK(sq));
				leaveq(qp);
				TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
					"putnext_end:(%X, %X) done", qp, mp);
				return (0);
			}
			mutex_exit(SQLOCK(sq));
			goto do_put;
		}
		/* Must be hot */
		ASSERT(flags & SQ_HOT);
	} else
		sq->sq_flags = flags | SQ_EXCL;
	sq->sq_count = count + 1;
	ASSERT(sq->sq_count != 0);		/* Wraparound */
	putproc = qi->qi_putp;
	mutex_exit(SQLOCK(sq));

do_put:
	ret = (*putproc)(qp, mp);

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
	TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
		"putnext_end:(%X, %X) done", qp, mp);
	return (ret);
}


/*
 * wrapper for qi_putp entry in module ops vec.
 * implements asynchronous putnext().
 * This routine is not supported for unsafe drivers.
 */
int
put(qp, mp)
	queue_t	*qp;
	mblk_t	*mp;
{
	syncq_t	*sq;
	int		ret;
	u_long		count;
	u_long		flags;
	struct qinit	*qi;
	int		(*putproc)();

	TRACE_2(TR_FAC_STREAMS_FR, TR_PUT_START,
		"put:(%X, %X)", qp, mp);
	ASSERT(mp->b_datap->db_ref != 0);
	ASSERT(mp->b_next == NULL && mp->b_prev == NULL);
	ASSERT(!MUTEX_HELD(&unsafe_driver) || panicstr);

	sq = qp->q_syncq;
	qi = qp->q_qinfo;
	ASSERT(sq != NULL);
	mutex_enter(SQLOCK(sq));
	count = sq->sq_count;
	flags = sq->sq_flags;
	if (flags & (SQ_GOAWAY|SQ_HOT|SQ_UNSAFE)) {
		if (flags & SQ_GOAWAY) {
			fill_syncq(sq, qp, mp);
			mutex_exit(SQLOCK(sq));
			TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
				"putnext_end:(%X, %X) done", qp, mp);
			return (0);
		}
		if (flags & SQ_UNSAFE) {
			sq->sq_count = count + 1;
			ASSERT(sq->sq_count != 0);	/* Wraparound */
			sq->sq_flags = flags | SQ_EXCL;
			mutex_exit(SQLOCK(sq));
			putproc = qi->qi_putp;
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
				/* XXX re-ordering of messages? */
				fill_syncq(sq, qp, mp);
				mutex_exit(SQLOCK(sq));
				leaveq(qp);
				TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
					"putnext_end:(%X, %X) done", qp, mp);
				return (0);
			}
			mutex_exit(SQLOCK(sq));
			goto do_put;
		}
		/* Must be hot */
		ASSERT(flags & SQ_HOT);
	} else
		sq->sq_flags = flags | SQ_EXCL;
	sq->sq_count = count + 1;
	ASSERT(sq->sq_count != 0);		/* Wraparound */
	putproc = qi->qi_putp;
	mutex_exit(SQLOCK(sq));

do_put:
	ret = (*putproc)(qp, mp);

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
	TRACE_2(TR_FAC_STREAMS_FR, TR_PUTNEXT_END,
		"putnext_end:(%X, %X) done", qp, mp);
	return (ret);
}
