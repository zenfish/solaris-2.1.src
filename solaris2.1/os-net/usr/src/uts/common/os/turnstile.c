/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)turnstile.c	1.7	92/07/14 SMI"

/*
 * Turnstiles are an abstract data type that
 * encapsulates the sleep queue and the priority
 * inheritance information associated with a
 * synchronization object.
 *
 * Turnstiles are allocated when a thread goes
 * to sleep waiting for a synchronization object.
 * When the last thread sleeping on this synchronization
 * object is awakened, the turnstile is returned
 * to the pool of available turnstiles.
 *
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/reboot.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/cpuvar.h>
#include <sys/pirec.h>
#include <sys/sleepq.h>
#include <sys/turnstile.h>
#include <sys/t_lock.h>
#include <sys/tblock.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>

#ifdef	TSTILESTATS
static int	tstile_more_cnt = 0;

static void tstile_stats_fill(u_int);
static void tstile_stats_init(void);
static void tstile_stats_alloc(void);
static void tstile_stats_free(void);
#endif	/* TSTILESTATS */

#define	TS_ROWSZ		512
#define	TS_COLSZ		128
#define	TS_ROWBITS		9
#define	TS_COLBITS		7
#define	TS_ROWMASK		((1 << TS_ROWBITS) - 1)
#define	TS_ROWCOL(row, col)	(col << TS_ROWBITS | row)
#define	TS_COL(ts_id)		((ts_id) >> TS_ROWBITS)
#define	TS_ROW(ts_id)		((ts_id) & TS_ROWMASK)
#define	TS_NEW(n, cond)		\
	(turnstile_t *)kmem_zalloc(n * sizeof (turnstile_t), cond)


typedef	struct
{
	turnstile_t	*tsp_list;	/* list of turnstiles in pool */
	lock_t		tsp_lock;	/* lock for this pool */
} ts_poolent_t;


typedef struct
{
	u_int		tsm_poolsz;		/* pool size */
	u_int		tsm_rowcnt;		/* # of active rows in bin */
	u_int		tsm_colsz;		/* # tstiles/column */
	kmutex_t	tsm_mutex;		/* bin allocation mutex */
	ts_poolent_t	tsm_pools;		/* turnstile pool */
	lock_t		tsm_lock;		/* turnstile module lock */
	u_char		tsm_init;		/* turnstile init flag */
	turnstile_t	*tsm_bin[TS_ROWSZ];	/* turnstile bins */
} tstile_module_t;


tstile_module_t	tstile_mod;

static turnstile_t	ts_chunk0[TS_COLSZ - 1];

/*
 * Add 1 bin's worth of turnstiles to the
 * pool of available turnstiles.
 */
static void
tstile_bin_install(turnstile_t *tstile, int ts_cnt)
{
	ts_poolent_t	*pent;

#ifdef	TSTILESTATS
	tstile_stats_fill(ts_cnt);
#endif	/* TSTILESTATS */
	tstile_mod.tsm_poolsz += ts_cnt;
	pent = &tstile_mod.tsm_pools;
	while (ts_cnt-- > 0)
	{
		tstile->tsun.ts_forw = pent->tsp_list;
		pent->tsp_list = tstile;
		++tstile;
	}
}	/* end of tstile_bin_install */

/*
 * Each turnstile is stamped with his uniquely
 * identifying turnstile-id. Thus, we can get
 * the turnstile-id of a turnstile in isolation.
 */
static void
tstile_bin_init(int r, int c, int sz)
{
	turnstile_t	*ts_bin;

	ts_bin = tstile_mod.tsm_bin[r];
	while (c < sz)
	{
		turnstile_t	*ts;

		ts = &ts_bin[c];
		ts->ts_id = TS_ROWCOL(r, c);
		ts->tsun.ts_forw = NULL;
		++c;
	}
}	/* end of tstile_bin_init */

/*
 * Initialize the turnstile pool:
 * o Allocate and initialize the first row of the
 *   turnstile bin.
 * o Put this first row into the turnstile pool.
 */
static void
tstile_poolinit()
{
	int		ts_colsz0;

	tstile_mod.tsm_poolsz = 0;
	tstile_mod.tsm_rowcnt = 1;
	tstile_mod.tsm_colsz = TS_COLSZ;
	tstile_mod.tsm_pools.tsp_list = NULL;
	mutex_init(&tstile_mod.tsm_mutex, "Turnstile pool mutex",
				MUTEX_DEFAULT, DEFAULT_WT);
	/*
	 * The very first turnstile ([0][0]) is never used:
	 * turnstile-id 0 is reserved to denote the that no
	 * turnstile is attached.  Thus, we don't bother to
	 * allocate any space for it.
	 */
	tstile_mod.tsm_bin[0] = (turnstile_t *)(&ts_chunk0[-1]);
	ts_colsz0 = tstile_mod.tsm_colsz - 1;
	tstile_bin_init(0, 1, tstile_mod.tsm_colsz);
	tstile_bin_install(ts_chunk0, ts_colsz0);
}	/* end of tstile_poolinit */

#ifdef	notdef

#define	TSTILE_LOCK(pent, s)	\
		s = lock_set_spl(&pent->tsp_lock, ipltospl(LOCK_LEVEL))
#define	TSTILE_UNLOCK(pent, s)	\
		lock_clear_splx(&pent->tsp_lock, s)

#else	/* notdef */

#define	TSTILE_LOCK(pent, s)
#define	TSTILE_UNLOCK(pent, s)

#endif	/* notdef */


#define	TSTILE_MOD_LOCK(s)	\
	s = lock_set_spl(&tstile_mod.tsm_lock, ipltospl(LOCK_LEVEL))

#define	TSTILE_MOD_UNLOCK(s)	\
	lock_clear_splx(&tstile_mod.tsm_lock, s)


/*
 * Initialize the turnstile_t management
 * mechanism.
 */
void
tstile_init()
{
	int	s;

	TSTILE_MOD_LOCK(s);
	if (!tstile_mod.tsm_init)
	{
#ifdef	TSTILESTATS
		tstile_stats_init();
#endif	/* TSTILESTATS */
		tstile_poolinit();
		tstile_mod.tsm_init = 1;
	}
	TSTILE_MOD_UNLOCK(s);
}	/* end of tstile_init */


/*
 * Check to see whether we need to allocate
 * more turnstiles: the intention is that we
 * try to keep pace with the number of threads
 * in the system.
 */
int
tstile_more(int	nthread, int slp)
{
	mutex_enter(&tstile_mod.tsm_mutex);
	if (nthread >= (tstile_mod.tsm_poolsz - 1))
	{
		turnstile_t	*ts_row;
		int		row_no;
		int		s;

#ifdef	TSTILESTATS
		++tstile_more_cnt;
#endif	/* TSTILESTATS */
		slp = slp ? KM_NOSLEEP : 0;
		ts_row = TS_NEW(tstile_mod.tsm_colsz, slp);
		if (ts_row == NULL)
		{
			mutex_exit(&tstile_mod.tsm_mutex);
			return (0);
		}
		row_no = tstile_mod.tsm_rowcnt++;
		tstile_mod.tsm_bin[row_no] = ts_row;
		tstile_bin_init(row_no, 0, tstile_mod.tsm_colsz);
		s = sched_lock();
		tstile_bin_install(ts_row, tstile_mod.tsm_colsz);
		sched_unlock(s);
	}
	mutex_exit(&tstile_mod.tsm_mutex);
	return (1);
}	/* end of tstile_more */

/*
 * Get a zeroed turnstile_t structure from the pool.
 */
void
tstile_alloc(turnstile_id_t *tstile_idp)
{
	int		old_spl;
	ts_poolent_t	*pent;
	turnstile_t	*ts;

	ASSERT(SCHEDLOCK_HELD());
#ifdef	TSTILESTATS
	tstile_stats_alloc();
#endif	/* TSTILESTATS */
	pent = &tstile_mod.tsm_pools;
	TSTILE_LOCK(pent, old_spl);
	ASSERT(pent->tsp_list != NULL);
	ts = pent->tsp_list;
	pent->tsp_list = pent->tsp_list->tsun.ts_forw;
	TSTILE_UNLOCK(pent, old_spl);
	/*
	 * Zero out the turnstile in-line.
	 */
	ts->ts_refcnt = 0;
	ts->ts_sleepq[0].sq_first = NULL;
	ts->ts_sleepq[1].sq_first = NULL;
	ASSERT(ts->tsun.ts_prioinv.pi_owner == NULL);
	pirec_clear(&ts->tsun.ts_prioinv);
	*tstile_idp = ts->ts_id;
}	/* end of tstile_alloc */

/*
 * If this turnstile is no longer needed, return it
 * to the pool of free turnstiles. We keep a reference
 * count associated with each turnstile, so that the
 * test to see whether they are in use is simple and
 * fast.
 */
void
tstile_free(turnstile_id_t *tstile_idp)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;

	ASSERT(SCHEDLOCK_HELD());
	row = (u_int)*tstile_idp;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	if (ts->ts_refcnt == 0)
	{
		ts_poolent_t	*pent;
		int		old_spl;

		ASSERT((ts->ts_sleepq[0].sq_first == NULL) &&
			(ts->ts_sleepq[1].sq_first == NULL));
		if (ts->tsun.ts_prioinv.pi_owner != NULL)
			pi_waive(ts->tsun.ts_prioinv.pi_owner, *tstile_idp);
		ASSERT(ts->tsun.ts_prioinv.pi_owner == NULL);
#ifdef	TSTILESTATS
		tstile_stats_free();
#endif	/* TSTILESTATS */
		pent = &tstile_mod.tsm_pools;
		TSTILE_LOCK(pent, old_spl);
		ts->tsun.ts_forw = pent->tsp_list;
		pent->tsp_list = ts;
		TSTILE_UNLOCK(pent, old_spl);
		*tstile_idp = 0;
	}
}	/* end of tstile_free */

/*
 * Insert a thread into the indicated sleep queue
 * of a turnstile.
 */
void
tstile_insert(turnstile_id_t tstile_id, qobj_t qnum, kthread_t *c)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;

	ASSERT(SCHEDLOCK_HELD());
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	++ts->ts_refcnt;
	sleepq_insert(&ts->ts_sleepq[qnum], c);
}	/* end of tstile_insert */

/*
 * Wake the first thread waiting in sleep queue
 * number "qnum" of the turnstile_t identified by
 * the turnstile-id "tstile_id".
 * Theoretically, this will awaken the blocked
 * thread with the highest dispatch priority.
 */
kthread_t *
tstile_wakeone(turnstile_id_t tstile_id, qobj_t qnum)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	kthread_t	*tp;

	ASSERT(SCHEDLOCK_HELD());
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	tp = sleepq_wakeone(&ts->ts_sleepq[qnum]);
	if (tp != NULL)
		--ts->ts_refcnt;
	return (tp);
}	/* end of tstile_wakeone */

/*
 * Wake all the threads in sleep queue # "qnum" of
 * the turnstile_t identified by the turnstile-id
 * "tstile_id".
 */
void
tstile_wakeall(turnstile_id_t tstile_id, qobj_t qnum)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;

	ASSERT(SCHEDLOCK_HELD());
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	ts->ts_refcnt -= sleepq_wakeall(&ts->ts_sleepq[qnum]);
}	/* end of tstile_wakeall */

/*
 * Remove a thread from the sleep queue where it resides.
 */
int
tstile_deq(kthread_t *t)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	sleepq_t	*spq;

	ASSERT(SCHEDLOCK_HELD());
	if (t->t_tstile_id != NULL)
	{
		row = (u_int)*t->t_tstile_id;
		col = TS_COL(row);
		row = TS_ROW(row);
		ts = &tstile_mod.tsm_bin[row][col];
		spq = &ts->ts_sleepq[t->t_qnum];
		if (sleepq_dequeue(spq, t))
			--ts->ts_refcnt;
		return (1);
	}
	return (0);
}	/* end of tstile_deq */

/*
 * Remove a thread "t" from its sleep queue in
 * this turnstile.
 */
kthread_t *
tstile_unsleep(turnstile_id_t *tstile_idp, kthread_t *t)
{
	turnstile_t	*tstile;
	int		row;
	int		col;
	sleepq_t	*sqp;
	kthread_t	*tp;
	pirec_t		*p;

	row = (int)*tstile_idp;
	col = TS_COL(row);
	row = TS_ROW(row);
	tstile = &tstile_mod.tsm_bin[row][col];
	p = &tstile->tsun.ts_prioinv;
	sqp = &tstile->ts_sleepq[t->t_qnum];
	if ((tp = sleepq_unsleep(sqp, t)) != NULL)
		--tstile->ts_refcnt;
	if (tstile->ts_refcnt == 0)
		pi_waive(p->pi_owner, *tstile_idp);
	return (tp);
}	/* end of tstile_unsleep */

/*
 * Compute the "priority" of an active turnstile/sleep queue.
 * We define this value to be the priority of the waiting
 * thread with the highest dispatch (effective) priority.
 *
 * This has its use in performing ex post facto priority
 * inheritance (pi_inheritfrom()).
 *
 */
pri_t
tstile_maxpri(turnstile_id_t tstile_id)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	int		qnum;
	kthread_t	*t;
	pri_t		q_maxpri = 0;


	ASSERT(SCHEDLOCK_HELD());
	if (tstile_id == 0)
		return (0);
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	for (qnum = 0; qnum < NTSTILE_SQ; ++qnum)
		if ((t = ts->ts_sleepq[qnum].sq_first) != NULL)
		{
			pri_t		q_pri;

			q_pri = DISP_PRIO(t);
			if (q_pri > q_maxpri)
				q_maxpri = q_pri;
		}
	return (q_maxpri);
}	/* end of tstile_maxpri */

/*
 * Mark the synchronization object that this turnstile_t is
 * associated with as priority inverted. This is accomplished
 * by filling in the fields of the pirec in the turnstile_t.
 */
void
tstile_setinv(turnstile_id_t tstile_id, kthread_t *blocking, pri_t pri)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	pirec_t		*p;

	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	p = &ts->tsun.ts_prioinv;
	pirec_init(p, blocking, pri);
	pi_setinv(blocking, p);
}	/* end of tstile_setinv */

/*
 * Mark the synchronization object that contains the
 * indicated turnstile as being no longer priority inverted.
 * We do this by removing the pirec_t from the "owner" thread's
 * list of pirec_t's and clearing the pirec_t embedded in the
 * turnstile_t.
 */
void
tstile_clrinv(turnstile_id_t tstile_id, kthread_t *owner)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	pirec_t		*p;

	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	p = &ts->tsun.ts_prioinv;
	if (p->pi_owner != NULL)
		pi_clrinv(owner, p);
}	/* end of tstile_clrinv */


/*
 * Raise the effective (dispatch) priority of the priority
 * inverted synchronization object that this turnstile is
 * associated with.
 */
void
tstile_raisepri(turnstile_id_t tstile_id, pri_t disp_pri)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	pirec_t		*p;
	int		dpri;

	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	p = &ts->tsun.ts_prioinv;
	dpri = (int)disp_pri;
	if (p->pi_epri_hi < dpri)
		p->pi_epri_hi = dpri;
}	/* end of tstile_raisepri */

/*
 * Determine whether the synchronization object that contains
 * this turnstile is already priority inverted.
 */
int
tstile_prio_inverted(turnstile_id_t tstile_id)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;
	pirec_t		*p;

	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	p = &ts->tsun.ts_prioinv;
	return (p->pi_owner != NULL);
}	/* end of tstile_prio_inverted */

/*
 * Return whether sleep queue number "qnum" of
 * the turnstile_t identified by "tstile_id" is
 * empty (i.e., no threads are waiting in this queue).
 */
int
tstile_empty(turnstile_id_t tstile_id, qobj_t qnum)
{
	if (tstile_id != 0)
	{
		u_int		row;
		u_int		col;
		turnstile_t	*ts;
		sleepq_t	*spq;

		row = (u_int)tstile_id;
		col = TS_COL(row);
		row = TS_ROW(row);
		ts = &tstile_mod.tsm_bin[row][col];
		spq = &ts->ts_sleepq[qnum];
		return (spq->sq_first == NULL);
	}
	return (1);
}	/* end of tstile_empty */

/*
 * Return a pointer to the thread inheriting a priority
 * via the synchronization object that contains the turnstile
 * identified by "tstile_id."
 */
kthread_t *
tstile_inheritor(turnstile_id_t tstile_id)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;

	if (tstile_id == 0)
		return (NULL);
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	return (ts->tsun.ts_prioinv.pi_owner);
}	/* end of tstile_inheritor */

/*
 * The stuff below is only for collecting usage
 * statistics, and it is not usually compiled in.
 */

#ifdef	TSTILESTATS

typedef struct
{
	u_int	available;
	u_int	allocated;
	u_int	released;
	u_int	hi_water;
} tstile_stats_t;

tstile_stats_t	tstile_stats;

/*
 * Clear the structures for maintaining
 * statistics about turnstile usage.
 */
static void
tstile_stats_init()
{

	tstile_stats_t	*st;

	st = &tstile_stats;
	st->available = st->allocated =
		st->released = st->hi_water = 0;
}	/* end of tstile_stats_init */

/*
 * Set the statistics to indicate that the turnstile
 * pool has been filled.
 */
static void
tstile_stats_fill(u_int count)
{
	tstile_stats.available += count;
}	/* end of tstile_stats_fill */

/*
 * Update stats to reflect that a turnstile has been
 * allocated.
 */
static void
tstile_stats_alloc()
{
	tstile_stats_t	*st;
	u_int		num_held;

	st = &tstile_stats;
	++st->allocated;
	--st->available;
	num_held = tstile_mod.tsm_poolsz - st->available;
	if (num_held > st->hi_water)
		st->hi_water = num_held;
}	/* end of tstile_stats_alloc */

/*
 * Update the stats to reflect that a turnstile
 * has been deallocated.
 */
static void
tstile_stats_free()
{
	tstile_stats_t	*st;

	st = &tstile_stats;
	++st->released;
	++st->available;
}	/* end of tstile_stats_free */

#endif	/* TSTILESTATS */

/*
 * Insert a thread into the sleep queue of a turnstile
 * and give priority to threads sleeping on synch objects
 * of type sobj_type.
 */
void
tstile_rwinsert(turnstile_id_t tstile_id, syncobj_t sobj_type, kthread_t *c)
{
	turnstile_t	*ts;
	u_int		row;
	u_int		col;

	ASSERT(SCHEDLOCK_HELD());
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	++ts->ts_refcnt;
	sleepq_rwinsert(&ts->ts_sleepq[0], c, sobj_type);
}	/* end of tstile_rwinsert */

void
tstile_wakeuntil(turnstile_id_t tstile_id, syncobj_t sobj_type)
{
	u_int		row;
	u_int		col;
	turnstile_t	*ts;

	ASSERT(SCHEDLOCK_HELD());
	row = (u_int)tstile_id;
	col = TS_COL(row);
	row = TS_ROW(row);
	ts = &tstile_mod.tsm_bin[row][col];
	ts->ts_refcnt -= sleepq_wakeuntil(&ts->ts_sleepq[0], sobj_type);
}	/* end of tstile_wakeuntil */
