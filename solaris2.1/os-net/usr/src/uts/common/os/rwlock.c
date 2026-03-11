#ident	"@(#)rwlock.c	1.19	92/09/04 SMI"

/*
 * This file contains the readers/writer locking intrinsics.
 */

#include <sys/param.h>
#include <sys/kmem.h>
#include <sys/thread.h>
#include <sys/cmn_err.h>
#include <sys/vtrace.h>
#include <sys/dki_lkinfo.h>
#include <sys/dki_lock.h>
#include <sys/tblock.h>
#include <sys/sleepq.h>
#include <sys/prioinherit.h>

extern char *panicstr;
extern void panic_hook();

/* rwlock default (no statistics) functions */
static void rw_sleep_init(krwlock_t *, char *, krw_type_t, void *);
static void rw_sleep_destroy(krwlock_t *);

/* rwlock default with statistics functions */
static void rw_stat_init(krwlock_t *, char *, krw_type_t, void *);
static void rw_stat_enter(krwlock_t *, krw_t);
static int rw_stat_tryenter(krwlock_t *, krw_t);
static void rw_stat_downgrade(krwlock_t *);
static int rw_stat_tryupgrade(krwlock_t *);
static lkstat_t *rw_stat_get(krwlock_t *);
static lkstat_t *rw_no_stats(krwlock_t *);
static void rw_stat_exit(krwlock_t *);
static void rw_stat_destroy(krwlock_t *);

/* Driver-type initialization */
static void rw_driver_init(krwlock_t *, char *, krw_type_t, void *);
static void rw_driver_stat_init(krwlock_t *, char *, krw_type_t, void *);

extern int lock_stats;

static struct rwlock_stats * rwlock_stats_alloc(int sleep);
static void rwlock_stats_free(struct rwlock_stats *sp);

/*
 * The internal data of readers/writer locks is protected by a mutex.
 * The mutex is chosen from an array based on the address of the
 * readers/writer lock.
 */
#define	RW_MUTEXES	32		/* size of hashed mutex array */
#define	RW_MUTEX(rwlp)	(&rw_mutex[((u_int)(rwlp) >> 5) % RW_MUTEXES])

static kmutex_t	rw_mutex[RW_MUTEXES];	/* don't do stats on these */

void
rw_mutex_init()
{
	char	name[30];
	int	i;
	kmutex_t	*lp;

	i = 0;
	for (lp = rw_mutex; lp < &rw_mutex[RW_MUTEXES]; lp++) {
		sprintf(name, "rw hash mutex %2d", i++);
		mutex_init(lp, name, MUTEX_DEFAULT, NULL);
	}
}

/* rw_lock operations for various types */
struct rwlock_ops {
	void	(*rw_init)(krwlock_t *, char *, krw_type_t, void *);
	void	(*rw_enter)(krwlock_t *, krw_t);
	int	(*rw_tryenter)(krwlock_t *, krw_t);
	void	(*rw_downgrade)(krwlock_t *);
	int	(*rw_tryupgrade)(krwlock_t *);
	lkstat_t *(*rw_stats)(krwlock_t *);
	void	(*rw_exit)(krwlock_t *);
	void	(*rw_destroy)(krwlock_t *);
};

static struct rwlock_ops rwlock_ops[] = {
	{
		rw_sleep_init,		/* RW_SLEEP: vanilla without stats */
		rw_enter,
		rw_tryenter,
		rw_downgrade,
		rw_tryupgrade,
		rw_no_stats,
		rw_exit,
		rw_sleep_destroy
	},
	{
		rw_stat_init,		/* sleep with statistics */
		rw_stat_enter,
		rw_stat_tryenter,
		rw_stat_downgrade,
		rw_stat_tryupgrade,
		rw_stat_get,
		rw_stat_exit,
		rw_stat_destroy
	},
	{
		rw_driver_init		/* driver (default) */
					/* type converted by init routine */
	},
	{
		rw_driver_stat_init	/* driver (default) with stats */
					/* type converted by init routine */
	},
	{
		rw_driver_init		/* RW_DEFAULT: stats if enabled */
					/* type converted by init routine */
	}
};

#define	RWLOCK_NTYPES (sizeof (rwlock_ops) / sizeof (struct rwlock_ops))

/*
 * Macro to find the ops vector based on the offset stored in the mutex.
 *
 * This lets rw_enter, for example say:
 * (*(RWLOCK_OP(type_offset)->rw_enter))(lp);
 * Which is faster than:
 * (*(rwlock_ops[type]->rw_enter))(lp);
 * Because type_offset precomputes the multiply needed by indexing.
 */
#define	RWLOCK_OP(type) ((struct rwlock_ops *) ((caddr_t)rwlock_ops + (type)))

/*
 * get internal type number that is set in the lock itself.
 */
#define	RWLOCK_INT_TYPE(type)	\
	((caddr_t)&rwlock_ops[(type)] - (caddr_t)rwlock_ops)
/*
 * get the old type (i.e. RW_SLEEP or RW_SLEEP_STAT from the offset stored
 * in the lock's "type" field (only after it's been init'd).
 */
#define	RWLOCK_TYPE(offset)	((offset) / sizeof (struct rwlock_ops))

lkstat_t *
rwlock_stats(krwlock_t *lp)
{
	return ((*(RWLOCK_OP(lp->type)->rw_stats))(lp));
}

/* ARGSUSED */
static lkstat_t *
rw_no_stats(krwlock_t *lp)
{
	return (NULL);
}

/* ARGSUSED */
void
rw_init(krwlock_t *rwlp, char *name, krw_type_t type, void *arg)
{
	register struct rwlock_ops *op;
	register u_int ops_offset;

	if ((unsigned)type >= RWLOCK_NTYPES) {
		cmn_err(CE_PANIC,
			"rw_init: bad type %d name %s", type, name);
	}
	/*
	 * Make the type field in the lock be the offset in rwlock_ops
	 * for the start of the ops for this type.  This will save a little
	 * time in rw_enter().
	 */
	op = &rwlock_ops[type];
	ops_offset = (caddr_t)op - (caddr_t)rwlock_ops;
	ASSERT(ops_offset < 256);	/* must fit in a byte */
	rwlp->type = (u_char) ops_offset;
	(*op->rw_init)(rwlp, name, type, arg);
}

void
rw_destroy(krwlock_t *rwlp)
{
	(*(RWLOCK_OP(rwlp->type)->rw_destroy))(rwlp);
}

void
rw_enter(krwlock_t *rwlp, krw_t rw)
{
	int s;
	register kmutex_t *lp;

	if (rwlp->type != RWLOCK_INT_TYPE(RW_SLEEP)) {
		(*(RWLOCK_OP(rwlp->type)->rw_enter))(rwlp, rw);
		return;
	}

	lp = RW_MUTEX(rwlp);

	switch (rw) {
	case RW_READER:
		TRACE_2 (TR_FAC_LOCK, TR_RW_ENTER_RD_START,
			"rw_enter_reader_start:rwlp %x holdcnt %d",
			rwlp, rwlp->un.rw.holdcnt);
		mutex_enter(lp);

		ASSERT((rwlp->un.rw.holdcnt >= 0) ||
		    rwlp->owner != curthread || panicstr);

		while ((rwlp->un.rw.holdcnt < 0) || rwlp->un.rw.writewanted) {
			if (panicstr) {
				mutex_exit(lp);
				panic_hook();
				return;
			}

			/*
			 * block on readers' sleep queue
			 */
			s = sched_lock();
			t_block((caddr_t)rwlp, &rwlp->waiters, SOBJ_RDR);
			mutex_exit_locked(lp);
			pi_willto(curthread);
			sched_unlock(s);
			swtch();
			mutex_enter(lp);
		}
		rwlp->un.rw.holdcnt++;
		curthread->t_dontswap++;
		if (rwlp->owner == NULL)
			rwlp->owner = curthread;
		if (locktrace)
			locktrace_enter(rwlp, 'r');
		mutex_exit(lp);
		TRACE_2 (TR_FAC_LOCK, TR_RW_ENTER_RD_END,
			"rw_enter_reader_end:rwlp %x holdcnt %d",
			rwlp, rwlp->un.rw.holdcnt);
		break;

	case RW_WRITER:
		TRACE_2 (TR_FAC_LOCK, TR_RW_ENTER_WR_START,
			"rw_enter_writer_start:rwlp %x holdcnt %d",
			rwlp, rwlp->un.rw.holdcnt);
		mutex_enter(lp);
		ASSERT((rwlp->un.rw.holdcnt >= 0) ||
		    rwlp->owner != curthread || panicstr);
		while (rwlp->un.rw.holdcnt != 0) {
			if (panicstr) {
				mutex_exit(lp);
				panic_hook();
				return;
			}
			rwlp->un.rw.writewanted++;
 			/*
			 * Block on writer's sleep queue
			 */
			s = sched_lock();
			t_block((caddr_t)rwlp, &rwlp->waiters, SOBJ_WRT);
			mutex_exit_locked(lp);
			pi_willto(curthread);
			sched_unlock(s);
			swtch();
			mutex_enter(lp);
			rwlp->un.rw.writewanted--;
		}
		rwlp->un.rw.holdcnt = -1;
		curthread->t_dontswap++;
		rwlp->owner = curthread;
		if (rwlp->waiters) {
			s = sched_lock();
			if (!t_waitqempty(rwlp->waiters, QOBJ_RDR))
				if (!pi_inheritor(curthread, rwlp->waiters))
					pi_inheritfrom(curthread,
					    rwlp->waiters);
			sched_unlock(s);
		}
		if (locktrace)
			locktrace_enter(rwlp, 'w');
		mutex_exit(lp);
		TRACE_2 (TR_FAC_LOCK, TR_RW_ENTER_WR_END,
			"rw_enter_writer_end:rwlp %x holdcnt %d",
			rwlp, rwlp->un.rw.holdcnt);
		break;

	default:
		cmn_err(CE_PANIC,
			"rw_enter: bad rw %d, rwlp = 0x%x", rw, rwlp);
		break;
	}
}

int
rw_tryenter(krwlock_t *rwlp, krw_t rw)
{
	register int rc = 0;
	register kmutex_t *lp;

	if (rwlp->type != RWLOCK_INT_TYPE(RW_SLEEP)) {
		return ((*(RWLOCK_OP(rwlp->type)->rw_tryenter))(rwlp, rw));
	}

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	/*
	 * ASSERT((rwlp->un.rw.holdcnt >= 0) || rwlp->owner != curthread);
	 *	cannot make this assertion since some code avoids
	 *	recursive locking by calling rw_tryenter().
	 */
	switch (rw) {

	case RW_READER:
		if (rwlp->un.rw.holdcnt >= 0) {
			curthread->t_dontswap++;
			rwlp->un.rw.holdcnt++;
			if (rwlp->owner == NULL)
				rwlp->owner = curthread;
			if (locktrace)
				locktrace_enter(rwlp, 'r');
			rc = 1;
		}
		break;

	case RW_WRITER:
		if  (rwlp->un.rw.holdcnt == 0) {
			curthread->t_dontswap++;
			rwlp->un.rw.holdcnt = -1;
			rwlp->owner = curthread;
			if (locktrace)
				locktrace_enter(rwlp, 'w');
			rc = 1;
		}
		break;

	default:
		cmn_err(CE_PANIC,
			"rw_tryenter: bad rw %d, rwlp = 0x%x", rw, rwlp);
		break;
	}

	mutex_exit(lp);
	return (rc);
}

void
rw_downgrade(krwlock_t *rwlp)
{
	int s;
	register kmutex_t *lp;

	if (rwlp->type != RWLOCK_INT_TYPE(RW_SLEEP)) {
		(*(RWLOCK_OP(rwlp->type)->rw_downgrade))(rwlp);
		return;
	}

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	ASSERT(((rwlp->un.rw.holdcnt < 0) && (rwlp->owner == curthread)) ||
	    panicstr);

	/*
	 * Should be called only by a thread holding the write lock.
	 */
	if (locktrace) {
		lockinfo_t *lip;

		lip = getlip(rwlp, curthread);
		if (lip->owner != curthread)
			panic("rw_downgrade: not writer, down grade failed");
	}
	rwlp->un.rw.holdcnt = 1;

	if (!(rwlp->un.rw.writewanted)) {
 		/*
		 * if no waiting writers then wakeup readers
		 */
		s = sched_lock();
		pi_waive(curthread, rwlp->waiters);
		t_release_all(&rwlp->waiters, QOBJ_RDR);
		sched_unlock(s);
	}
	mutex_exit(lp);
}

int
rw_tryupgrade(krwlock_t *rwlp)
{
	int rc;
	register kmutex_t *lp;

	if (rwlp->type != RWLOCK_INT_TYPE(RW_SLEEP)) {
		return ((*(RWLOCK_OP(rwlp->type)->rw_tryupgrade))(rwlp));
	}

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	ASSERT(rwlp->un.rw.holdcnt >= 1);
	if (rwlp->un.rw.writewanted || rwlp->un.rw.holdcnt > 1) {
		rc = 0;
	} else {
		rwlp->owner = curthread;
		rwlp->un.rw.holdcnt = -1;
		rc = 1;
	}
	mutex_exit(lp);
	return (rc);
}

void
rw_exit(krwlock_t *rwlp)
{
	int s;
	register kmutex_t *lp;

	TRACE_2 (TR_FAC_LOCK, TR_RW_EXIT_START,
		"rw_exit_start:rwlp %x holdcnt %d",
		rwlp, rwlp->un.rw.holdcnt);

	if (rwlp->type != RWLOCK_INT_TYPE(RW_SLEEP)) {
		(*(RWLOCK_OP(rwlp->type)->rw_exit))(rwlp);
		return;
	}

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	ASSERT(rwlp->un.rw.holdcnt != 0);

	if (rwlp->un.rw.holdcnt < 0) {		/* if this is a write lock */
		ASSERT(rwlp->owner == curthread || panicstr);
		rwlp->owner = NULL;

		if (rwlp->waiters) {
			s = sched_lock();
			ASSERT(rwlp->un.rw.writewanted >= 0);	/* not neg */
			pi_waive(curthread, rwlp->waiters);
			if (rwlp->un.rw.writewanted > 0)
				t_release(&rwlp->waiters, QOBJ_WRT);
			else t_release_all(&rwlp->waiters, QOBJ_RDR); /* zero */
			sched_unlock(s);
		}
		if (locktrace)
			locktrace_exit(rwlp, 'w');
		rwlp->un.rw.holdcnt = 0;
	} else {
		if (locktrace)
			locktrace_exit(rwlp, 'r');
		rwlp->un.rw.holdcnt--;
		/*
		 * If this reader was the "owner of record,"
		 * clear the owner field.
		 */
		if (rwlp->owner == curthread) {
			/*
			 * Release owner and inheritance.
			 */
			rwlp->owner = NULL;
			if (rwlp->waiters) {
				s = sched_lock();
				pi_waive(curthread, rwlp->waiters);
				sched_unlock(s);
			}
		}
		/*
		 * If there are no other readers, check for waiting writers
		 */
		if ((rwlp->un.rw.holdcnt == 0) && rwlp->un.rw.writewanted > 0) {
			s = sched_lock();
			t_release(&rwlp->waiters, QOBJ_WRT);
			sched_unlock(s);
		}
	}
	curthread->t_dontswap--;
	mutex_exit(lp);

	TRACE_2 (TR_FAC_LOCK, TR_RW_EXIT_END,
		"rw_exit_end:rwlp %x holdcnt %d",
		rwlp, rwlp->un.rw.holdcnt);
}

/*
 * rwlock default (without statistics) functions
 */
/* ARGSUSED */
static void
rw_sleep_init(krwlock_t *rwlp, char *name, krw_type_t type, void *arg)
{
	rwlp->un.rw.holdcnt = 0;
	rwlp->owner = NULL;
	rwlp->waiters = 0;
	rwlp->un.rw.writewanted = 0;
}

static void
rw_sleep_destroy(krwlock_t *rwlp)
{
	if (locktrace) {
		register int holdcnt = rwlp->un.rw.holdcnt;

		if (holdcnt) {
			if (holdcnt > 1)
				cmn_err(CE_PANIC, "rw_sleep_destroy: "
				    "lock has multiple readers, lp %x\n", rwlp);
			locktrace_exit(rwlp, (holdcnt > 0) ? 'r' : 'w');
		}
	}
}

/* rwlock default functions */
static lkstat_t *
rw_stat_get(krwlock_t *rwlp)
{
	if (rwlp->un.sp) {
		return (rwlp->un.sp->lkstat);
	} else {
		return (NULL);
	}
}

/* ARGSUSED */
static void
rw_stat_init(krwlock_t *rwlp, char *name, krw_type_t type, void *arg)
{
	register struct rwlock_stats *sp;

	rwlp->owner = NULL;
	rwlp->waiters = 0;
	sp = rwlock_stats_alloc(KM_SLEEP);
	rwlp->un.sp = sp;
	strncpy(sp->name, name, LOCK_NAME_LEN);
	sp->lkinfo.lk_name = sp->name;
	sp->lkstat = lkstat_alloc(&sp->lkinfo, KM_SLEEP);
	rw_init(&sp->real, name, RW_SLEEP, NULL);
}

static void
rw_stat_enter(krwlock_t *rwlp, krw_t rw)
{
	hrtime_t	start_time, end_time, wait_time;
	int s;
	int waited = 0;		/* had to wait for lock */
	register struct rwlock_stats *sp = rwlp->un.sp;
	register krwlock_t *rlp = &sp->real;
	lkstat_t *statsp = sp->lkstat;
	register kmutex_t *lp;

	start_time = gethrtime();
	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	switch (rw) {

	case RW_READER:
		while (rlp->un.rw.holdcnt < 0 || rlp->un.rw.writewanted) {
			if (panicstr) {
				mutex_exit(lp);
				panic_hook();
				return;
			}
			waited = 1;
			/*
			 * Block on reader's sleep queue
			 */
			s = sched_lock();
			t_block((caddr_t)rwlp, &rwlp->waiters, SOBJ_RDR);
			mutex_exit_locked(lp);
			pi_willto(curthread);
			sched_unlock(s);
			swtch();
			mutex_enter(lp);
		}
		rlp->un.rw.holdcnt++;
		if (rwlp->owner == NULL)
			rwlp->owner = curthread;
		if (rlp->un.rw.holdcnt == 1) {
			/* time set on first read acquisition only */
			statsp->ls_solordcnt++;
			end_time = gethrtime();
			statsp->ls_stime = *(dl_t *)&end_time;
		} else if (waited) {
			end_time = gethrtime();
		}
		statsp->ls_rdcnt++;
		if (locktrace)
			locktrace_enter(rwlp, 'r');
		break;

	case RW_WRITER:
		while (rlp->un.rw.holdcnt != 0) {
			if (panicstr) {
				mutex_exit(lp);
				panic_hook();
				return;
			}
			rlp->un.rw.writewanted++;
			waited = 1;
			/*
			 * Block on writer's sleep queue
			 */
			s = sched_lock();
			t_block((caddr_t)rwlp, &rwlp->waiters, SOBJ_WRT);
			mutex_exit_locked(lp);
			pi_willto(curthread);
			sched_unlock(s);
			swtch();
			mutex_enter(lp);
			rlp->un.rw.writewanted--;
		}
		rlp->un.rw.holdcnt = -1;
		rwlp->owner = curthread;
		statsp->ls_wrcnt++;
		end_time = gethrtime();
		statsp->ls_stime = *(dl_t *)&end_time;
		if (locktrace)
			locktrace_enter(rwlp, 'w');
		break;

	default:
		cmn_err(CE_PANIC,
			"rw_enter: bad rw %d, rwlp = 0x%x", rw, rwlp);
		break;
	}

	curthread->t_dontswap++;

	if (waited) {
		hrtsub(&start_time, &end_time, &start_time);
		* (dl_t *) &wait_time = statsp->ls_wtime;
		hrtadd(&wait_time, &wait_time, &start_time);
		statsp->ls_wtime = * (dl_t *)&wait_time;
		statsp->ls_fail++;
	}
	mutex_exit(lp);
}

static int
rw_stat_tryenter(krwlock_t *rwlp, krw_t rw)
{
	int rc = 0;
	lkstat_t *statsp = rwlp->un.sp->lkstat;
	register krwlock_t *rlp = &rwlp->un.sp->real;
	register kmutex_t *lp;
	hrtime_t	t1;

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	switch (rw) {

	case RW_READER:
		if (rlp->un.rw.holdcnt >= 0) {
			rlp->un.rw.holdcnt++;
			if (rwlp->owner == NULL)
				rwlp->owner = curthread;
			if (rlp->un.rw.holdcnt == 1) {
				/* stime set at first acquisition only */
				statsp->ls_solordcnt++;
				t1 = gethrtime();
				statsp->ls_stime = *(dl_t *)&t1;
			}
			statsp->ls_rdcnt++;
			curthread->t_dontswap++;
			if (locktrace)
				locktrace_enter(rwlp, 'r');
			rc = 1;
		}
		break;

	case RW_WRITER:
		if  (rlp->un.rw.holdcnt == 0) {
			rlp->un.rw.holdcnt = -1;
			statsp->ls_wrcnt++;
			curthread->t_dontswap++;
			rwlp->owner = curthread;
			statsp->ls_stime = *(dl_t *)&hrestime;
			if (locktrace)
				locktrace_enter(rwlp, 'w');
			rc = 1;
		}
		break;

	default:
		cmn_err(CE_PANIC,
			"rw_tryenter: bad rw %d, rwlp = 0x%x", rw, rwlp);
		break;
	}

	mutex_exit(lp);
	return (rc);
}

static void
rw_stat_downgrade(krwlock_t *rwlp)
{
	int s;
	register krwlock_t *rlp = &rwlp->un.sp->real;
	lkstat_t *statsp = rwlp->un.sp->lkstat;
	register kmutex_t *lp;

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	ASSERT(rwlp->un.sp->real.un.rw.holdcnt < 0);

	/*
	 * Should be called only by a thread holding the write lock.
	 * The strongest possible assertion is the one above.
	 */
	if (locktrace) {
		lockinfo_t *lip;

		lip = getlip(rwlp, curthread);
		if (lip->owner != curthread)
			panic("rw_stat_downgrade: not writer, dwngrd failed");
	}
	rlp->un.rw.holdcnt = 1;

	/*
	 * Statistics times do not need to be updated here, since we're
	 * not dropping the lock.  The hold period started when we first
	 * got the lock.
	 */
	statsp->ls_solordcnt++;

	if (!(rlp->un.rw.writewanted)) {
 		/*
		 * if no waiting writers then wakeup readers
		 */
		s = sched_lock();
		pi_waive(curthread, rwlp->waiters);
		t_release_all(&rwlp->waiters, QOBJ_RDR);
		sched_unlock(s);
	}
	mutex_exit(lp);
}

static int
rw_stat_tryupgrade(krwlock_t *rwlp)
{
	register int rc = 0;
	register krwlock_t *rlp = &rwlp->un.sp->real;
	lkstat_t *statsp = rwlp->un.sp->lkstat;
	register kmutex_t *lp;

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	ASSERT(rlp->un.rw.holdcnt >= 1);

	/*
	 * Statistics times do not need to be updated here, since we're
	 * not dropping the lock.  The hold period started when we first
	 * got the lock.
	 */
	if (rlp->un.rw.writewanted == 0 && rlp->un.rw.holdcnt == 1) {
		rwlp->owner = curthread;
		rlp->un.rw.holdcnt = -1;
		statsp->ls_wrcnt++;
		rc = 1;
	}
	mutex_exit(lp);
	return (rc);
}

static void
rw_stat_exit(krwlock_t *rwlp)
{
	hrtime_t	hold_time, now, start_time;
	int s;
	lkstat_t	*statsp = rwlp->un.sp->lkstat;
	krwlock_t	*rlp = &rwlp->un.sp->real;
	register kmutex_t *lp;

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	ASSERT(rlp->un.rw.holdcnt != 0);
	if (rlp->un.rw.holdcnt < 0) {		/* if this is a write lock */
		rwlp->owner = NULL;
		if (rwlp->waiters) {
			s = sched_lock();
			ASSERT(rlp->un.rw.writewanted >= 0);	/* not neg */
			if (rlp->un.rw.writewanted > 0) {
				pi_waive(curthread, rwlp->waiters);
				t_release(&rwlp->waiters, QOBJ_WRT);
			} else {				/* zero */
				pi_waive(curthread, rwlp->waiters);
				t_release_all(&rwlp->waiters, QOBJ_RDR);
			}
			sched_unlock(s);
		}

		/*
		 * Add holding period to total hold time.
		 */
		now = gethrtime();
		* (dl_t *) &start_time = statsp->ls_stime;
		hrtsub(&hold_time, &now, &start_time);
		* (dl_t *) &start_time = statsp->ls_htime;
		hrtadd(&hold_time, &hold_time, &start_time);
		statsp->ls_htime =  * (dl_t *) &hold_time;

		if (locktrace)
			locktrace_exit(rwlp, 'w');
		rlp->un.rw.holdcnt = 0;
	} else {
		/*
		 * read exit
		 */
		if (locktrace)
			locktrace_exit(rwlp, 'r');
		/*
		 * If this reader was the "owner of record,"
		 * clear the owner field.
		 */
		if (rwlp->owner == curthread) {
			/*
			 * Release owner and inheritance.
			 */
			rwlp->owner = NULL;
			if (rwlp->waiters) {
				s = sched_lock();
				pi_waive(curthread, rwlp->waiters);
				sched_unlock(s);
			}
		}

		/*
		 * If no other readers, add holding period to total hold time,
		 * and wake up any waiting writers.
		 */
		if (--(rlp->un.rw.holdcnt) == 0) {
			now = gethrtime();
			* (dl_t *) &start_time = statsp->ls_stime;
			hrtsub(&hold_time, &now, &start_time);
			* (dl_t *) &start_time = statsp->ls_htime;
			hrtadd(&hold_time, &hold_time, &start_time);
			statsp->ls_htime =  * (dl_t *) &hold_time;
			/*
			 * Check for waiting writers.
			 */
			if (rlp->un.rw.writewanted) {
				s = sched_lock();
				t_release(&rwlp->waiters, QOBJ_WRT);
				sched_unlock(s);
			}
		}
	}
	curthread->t_dontswap--;
	mutex_exit(lp);
}

/*
 * Free resources associated with stats lock (stats and lockinfo).
 */
static void
rw_stat_destroy(krwlock_t *rwlp)
{

	if (locktrace) {
		register int holdcnt = rwlp->un.sp->real.un.rw.holdcnt;
		if (holdcnt != 0) {
			if (holdcnt > 1)
				cmn_err(CE_PANIC, "rw_stat_destroy: "
				    "lock has multiple readers, lp %x\n", rwlp);
			locktrace_exit(rwlp, (holdcnt > 0) ? 'r' : 'w');
		}
	}
	lkstat_sum_on_destroy(rwlp->un.sp->lkstat);
	lkstat_free(rwlp->un.sp->lkstat, TRUE);
	rwlock_stats_free(rwlp->un.sp);
	rwlp->un.sp = NULL;
}

/*
 * Return 1 if the lock is a readers lock.
 * Used in page_lock.c
 * Caller must hold lock for either read or write.
 */
int
rw_read_locked(krwlock_t *rwlp)
{
	int ret = 0;
	register kmutex_t *lp;
	register int holdcnt;

	if (panicstr)
		return (1);		/* can't tell if panicing */

	lp = RW_MUTEX(rwlp);
	mutex_enter(lp);

	switch (RWLOCK_TYPE(rwlp->type)) {
	case RW_SLEEP:
		holdcnt = rwlp->un.rw.holdcnt;
		break;

	case RW_SLEEP_STAT:
		holdcnt = rwlp->un.sp->real.un.rw.holdcnt;
		break;

	default:
		holdcnt = 0;
		break;
	}
	if (holdcnt > 0) {
		ret = 1;
	} else {
		ASSERT(holdcnt != 0);
	}
	mutex_exit(lp);
	return (ret);
}


/*
 * rw_read_held() - return nonzero if the lock is held (by someone) for read.
 *
 * For asserts.
 *
 * This is different from rw_read_locked, because that function ASSERTs that
 * the lock must be held for write if not for read.
 *
 * The associated mutex is not needed, since the lock will not go from read
 * to write or unheld without action by this thread (which should hold it).
 */
int
rw_read_held(krwlock_t *rwlp)
{
	int ret = 0;

	if (panicstr)
		return (1);

	switch (RWLOCK_TYPE(rwlp->type)) {
	case RW_SLEEP:
		if (rwlp->un.rw.holdcnt > 0)
			ret = 1;
		break;

	case RW_SLEEP_STAT:
		if (rwlp->un.sp->real.un.rw.holdcnt > 0)
			ret = 1;
		break;

	default:
		break;
	}
	return (ret);
}


/*
 * rw_write_held() - return nonzero if the lock is held (by someone) for write.
 *
 * For asserts.
 *
 * The associated mutex is not needed, since the lock will not go from read
 * to write or unheld without action by this thread (which should hold it).
 */
int
rw_write_held(krwlock_t *rwlp)
{
	int ret = 0;
	if (panicstr)
		return (1);

	switch (RWLOCK_TYPE(rwlp->type)) {
	case RW_SLEEP:
		if (rwlp->un.rw.holdcnt < 0)
			ret = 1;
		break;

	case RW_SLEEP_STAT:
		if (rwlp->un.sp->real.un.rw.holdcnt < 0)
			ret = 1;
		break;

	default:
		break;
	}
	return (ret);
}

/*
 * Return the number of current readers.
 * For locktrace_enter() and locktrace_exit()
 *
 * Always called with the mutex for this rwlock held.
 */
int
rw_lock_readers(krwlock_t *rwlp)
{
	int readers = 0;

	ASSERT(MUTEX_HELD(RW_MUTEX(rwlp)));

	switch (RWLOCK_TYPE(rwlp->type)) {

	case RW_SLEEP:
		readers = rwlp->un.rw.holdcnt;
		break;

	case RW_SLEEP_STAT:
		readers = rwlp->un.sp->real.un.rw.holdcnt;
		break;

	default:
		break;
	}
	if (readers < 0)
		readers = 0;
	return (readers);
}

/*
 * Return a pointer to the thread that owns this lock, if any.
 */
kthread_t *
rw_owner(krwlock_t *rwlp)
{
	return (rwlp->owner);
}

/* ARGSUSED */
static void
rw_driver_init(krwlock_t *rwlp, char *name, krw_type_t type, void *arg)
{
	if (lock_stats) {
		type = RW_SLEEP_STAT;
	} else {
		type = RW_SLEEP;
	}
	rw_init(rwlp, name, type, NULL);
}

/* ARGSUSED */
static void
rw_driver_stat_init(krwlock_t *rwlp, char *name, krw_type_t type, void *arg)
{
	rw_init(rwlp, name, RW_SLEEP_STAT, NULL);
}

static void * rwlock_stats_header;

static struct rwlock_stats *
rwlock_stats_alloc(int sleep)
{
	register struct rwlock_stats *sp;

	if (Km_ready) {
		sp = (struct rwlock_stats *)
		    kmem_zalloc(sizeof (struct rwlock_stats), sleep);
	} else {
		sp = (struct rwlock_stats *)
		    startup_alloc(sizeof (struct rwlock_stats),
			&rwlock_stats_header);
		sp->flag = RWSTAT_STARTUP_ALLOC;
	}
	if (sp == NULL)
		panic("rwlock_stats_alloc: can't alloc mutex_stats");
	return (sp);
}

static void
rwlock_stats_free(struct rwlock_stats *sp)
{
	if (sp->flag & RWSTAT_STARTUP_ALLOC) {
		startup_free((void *)sp, sizeof (*sp), &rwlock_stats_header);
	} else {
		kmem_free((caddr_t)sp, sizeof (*sp));
	}
}
