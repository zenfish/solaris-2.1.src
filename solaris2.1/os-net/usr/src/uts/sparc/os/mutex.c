#ident	"@(#)mutex.c	1.19	92/09/21 SMI"

/*
 * This files contains rountines that implement mutex locks.
 */

#include <sys/param.h>
#include <sys/time.h>
#include <sys/cpuvar.h>
#include <sys/thread.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/cmn_err.h>
#include <sys/dki_lock.h>
#include <sys/kmem.h>
#include <sys/time.h>
#include <sys/tblock.h>
#include <sys/sleepq.h>
#include <sys/prioinherit.h>
#include <sys/psw.h>

extern char *panicstr;
extern void panic_hook();

/*
 * Lock statistics enable.  This enables all DEFAULT locks to use statistics
 * if set non-zero before the lock in initialized.  Use /etc/system to set this.
 * Spin locks must select statistics at compile time.
 *
 * Other locks can be using statistics based on compile-time _LOCKTEST
 * or _MPSTATS defines or by specifying the statistics types directly to
 * mutex_init().
 */
int lock_stats = 0;		/* set non-zero to enable statistics */

static struct mutex_stats *mutex_stats_alloc(int sleep);
static void mutex_stats_free(struct mutex_stats *sp);


/* ARGSUSED */
static void
mutex_nop(kmutex_t *lp)
{
}

/*
 * General use mutex functions
 */
static lkstat_t *mutex_no_stats(kmutex_t *);
static lkstat_t *mutex_stat_get(kmutex_t *);

/*
 * Adaptive mutex functions.
 * 	Since adaptive is the default, it just goes to mutex_enter/exit(),
 *	which checks for non-adaptive types.
 */
static void	mutex_adaptive_init(kmutex_t *, char *, kmutex_type_t, void *);
void		mutex_adaptive_enter(kmutex_t *);
static void	mutex_adaptive_exit(kmutex_t *);
int		mutex_adaptive_tryenter(kmutex_t *);

/*
 * Spin mutex functions.
 */
static void	mutex_spin_init(kmutex_t *, char *, kmutex_type_t, void *);
static void	mutex_spin_enter(kmutex_t *);
static void	mutex_spin_exit(kmutex_t *);
static int	mutex_spin_tryenter(kmutex_t *);
static int	mutex_spin_owned(kmutex_t *);
static kthread_t	*mutex_spin_owner(kmutex_t *);

/*
 * Adaptive mutexes with statistics.
 */
static void	mutex_adstat_init(kmutex_t *, char *, kmutex_type_t, void *);
static void	mutex_adstat_enter(kmutex_t *);
static void	mutex_adstat_exit(kmutex_t *);
static int	mutex_adstat_tryenter(kmutex_t *);
static int	mutex_adstat_owned(kmutex_t *);
static kthread_t	*mutex_adstat_owner(kmutex_t *);
static void	mutex_stat_destroy(kmutex_t *);

/*
 * Spin mutexes with statistics.
 */
static void	mutex_spstat_init(kmutex_t *, char *, kmutex_type_t, void *);
static void	mutex_spstat_enter(kmutex_t *);
static void	mutex_spstat_exit(kmutex_t *);
static int	mutex_spstat_tryenter(kmutex_t *);

/*
 * Driver mutex types.
 *  	These init routines change the type to adaptive or spin.
 */
static void	mutex_driver_init(kmutex_t *, char *, kmutex_type_t, void *);
static void	mutex_drstat_init(kmutex_t *, char *, kmutex_type_t, void *);
static void	mutex_addef_init(kmutex_t *, char *, kmutex_type_t, void *);
static void	mutex_err(kmutex_t *);


/*
 * Mutex operations for variant types.
 */
struct mutex_ops {
	void	(*m_init)(kmutex_t *, char *, kmutex_type_t, void *);
	void	(*m_enter)(kmutex_t *);
	void	(*m_exit)(kmutex_t *);
	int	(*m_tryenter)(kmutex_t *);
	int	(*m_owned)(kmutex_t *);
	lkstat_t *(*m_stats)(kmutex_t *);
	void	(*m_destroy)(kmutex_t *);
	kthread_t *(*m_owner)(kmutex_t *);
};

static struct mutex_ops mutex_ops[] = {
	{
		mutex_adaptive_init,		/* 0 adaptive */
		mutex_err,		/* handled in mutex_adaptive_enter() */
		mutex_adaptive_exit,
		mutex_adaptive_tryenter,
		mutex_owned,
		mutex_no_stats,
		mutex_nop,
		mutex_owner,
	},
	{
		mutex_spin_init,		/* 1 spin */
		mutex_spin_enter,
		mutex_spin_exit,
		mutex_spin_tryenter,
		mutex_spin_owned,
		mutex_no_stats,
		mutex_nop,
		mutex_spin_owner,
	},
	{
		mutex_adstat_init,		/* 2 adaptive w statistics */
		mutex_adstat_enter,
		mutex_adstat_exit,
		mutex_adstat_tryenter,
		mutex_adstat_owned,
		mutex_stat_get,
		mutex_stat_destroy,
		mutex_adstat_owner,
	},
	{
		mutex_spstat_init,		/* 3 spin w statistics */
		mutex_spstat_enter,
		mutex_spstat_exit,
		mutex_spstat_tryenter,
		mutex_spin_owned,
		mutex_stat_get,
		mutex_stat_destroy,
		mutex_spin_owner,
	},
	{
		mutex_driver_init,		/* 4 driver */
		mutex_err,
		mutex_err,
		(int (*)())mutex_err,
		(int (*)())mutex_err,
		(lkstat_t *(*)())mutex_err,
		mutex_err
	},
	{
		mutex_drstat_init,		/* 5 driver w statistics */
		mutex_err,
		mutex_err,
		(int (*)())mutex_err,
		(int (*)())mutex_err,
		(lkstat_t *(*)())mutex_err,
		mutex_err
	},
	{
		mutex_addef_init,		/* 6 adaptive default */
		mutex_err,
		mutex_err,
		(int (*)())mutex_err,
		(int (*)())mutex_err,
		(lkstat_t *(*)())mutex_err,
		mutex_err
	}
};

#define	MUTEX_NTYPES (sizeof (mutex_ops) / sizeof (struct mutex_ops))

/*
 * Macro to find the ops vector based on the offset stored in the mutex.
 *
 * This lets mutex_enter, for example say:
 *	(*(MUTEX_OP(type_offset)->m_enter))(lp);
 * Which is faster than:
 *	(*(mutex_ops[m_type]->m_enter))(lp);
 * Because type_offset precomputes the multiply needed by indexing.
 */
#define	MUTEX_OP(type) ((struct mutex_ops *) ((caddr_t)mutex_ops + (type)))

/*
 * get the old type (i.e. MUTEX_ADAPTIVE, MUTEX_SPIN etc.
 * from the offset stored in the lock's "type" field
 * (only after it's been init'd).
 */
#define	MUTEX_TYPE(offset)	((offset) / sizeof (struct mutex_ops))

/*
 * Get internal type, stored in the mutex, from the external kmutex_type_t.
 */
#define	MUTEX_INT_TYPE(type)	((type) * sizeof (struct mutex_ops))


/*
 * mutex_init:
 *
 * initialize a mutex lock.
 */
/* ARGSUSED */
void
mutex_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	register struct mutex_ops *op;
	register u_int	ops_offset;

	if ((unsigned)type >= MUTEX_NTYPES)
		cmn_err(CE_PANIC, "mutex_init: bad type %d mutex %x", type, lp);

	/*
	 * Make the type field in the lock be the offset in mutex_ops
	 * for the start of the ops for this type.  This will save a little
	 * time in mutex_enter().
	 */
	op = &mutex_ops[type];
	ops_offset = (caddr_t)op - (caddr_t)mutex_ops;
	ASSERT(ops_offset < 256);		/* must fit in a byte */
	lp->m_generic.m_type = ops_offset;
	(*op->m_init)(lp, name, type, arg);
}

/*
 * mutex_destroy:
 */
void
mutex_destroy(kmutex_t *lp)
{
	(*(MUTEX_OP(lp->m_generic.m_type)->m_destroy))(lp);
}

/*
 * Adaptive Mutexes.
 */
/* ARGSUSED */
static void
mutex_adaptive_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	lp->m_adaptive2.m_owner_lock = 0;
	lp->m_adaptive.m_waiters = 0;
}

/*
 * Adaptive locks spin when owner is running on a different processor and
 * otherwise sleeps.  This is done until the lock is acquired.
 *
 * This routine is called from the assembler mutex_enter() routine if the
 * lock is held or of the wrong type.
 */
void
mutex_adaptive_enter(kmutex_t *lp)
{
	register struct adaptive_mutex *rlp = &lp->m_adaptive;
	int		s;
	kthread_id_t	owner;
	u_int		owner_lock;	/* owner/lock word in mutex */
	struct cpu 	*cpup;
	int		cpun;

	if (lp->m_generic.m_type != MUTEX_INT_TYPE(MUTEX_ADAPTIVE)) {
		(*(MUTEX_OP(lp->m_generic.m_type)->m_enter))(lp);
		return;
	}

	/*
	 * This function must not be called higher than splclock.
	 *
	 * This can be checked by looking at cpu_on_intr, but to be sure in the
	 * face of possible migration, preemption is disabled and on_intr is
	 * double-checked.
	 */
#ifdef MP
#if DEBUG
	if (CPU->cpu_on_intr && !panicstr) {
		kpreempt_disable();
		ASSERT(CPU->cpu_on_intr == 0);
		kpreempt_enable();
	}
#endif /* DEBUG */
#else /* MP */
	ASSERT(CPU->cpu_on_intr == 0 || panicstr);
#endif /* MP */

	/*
	 * Set t_dontswap BEFORE getting the lock to avoid a
	 * small window after the lock is set.
	 */
	curthread->t_dontswap++;

	/*
	 * Assembler version has already tried the lock.  Loop non-atomicly
	 * until the lock appears to be free.
	 * If can't get lock and panicking, ignore lock;
	 */
	do {
spin:
		if (panicstr) {	/* hook for panic */
			panic_hook();
			return;
		}
		while ((owner_lock = lp->m_adaptive2.m_owner_lock) != 0) {
			owner = (kthread_id_t)MUTEX_OWNER_PTR(owner_lock);

			if (owner == curthread)
				cmn_err(CE_PANIC,
				    "recursive mutex_enter. mutex %x caller %x",
				    lp, caller());
#ifndef MP	/* if the architecture doesn't support MP */
			if (owner == MUTEX_NO_OWNER)
				cmn_err(CE_PANIC, "No mutex owner");
#else /* MP */
			/*
			 * If the owner is NULL,  or running on another CPU,
			 * spin.  Otherwise block.  We cannot dereference the
			 * owner, since it could be freed at any time.
			 */
			if (owner == MUTEX_NO_OWNER)
				continue;
			for (cpun = 0; cpun < NCPU; cpun++) {
				cpup = cpu[cpun];
				if (cpup != NULL && cpup->cpu_thread == owner)
					goto spin;
			}

#endif /* MP */
			/*
			 * Owner is not running,
			 * or pinned underneath this thread, so block.
			 */
			s = sched_lock();
			if (rlp->m_waiters == 0) {
				tstile_alloc(&rlp->m_waiters);
#ifdef MP
				lock_mutex_flush(); /* flush waiters update */
#endif /* MP */
			}

			/*
			 * double-check owner_lock field - if it has changed,
			 * re-evaluate.
			 */
			if (lp->m_adaptive2.m_owner_lock == owner_lock) {
				t_block((caddr_t)rlp, &rlp->m_waiters,
				    SOBJ_MTX);
				pi_willto(curthread);
				sched_unlock(s);
				swtch();
			} else {
				/*
				 * If we allocated a turnstile above, but
				 * we are not going to wait, there will
				 * be an empty turnsile list for someone to
				 * handle in mutex_exit().
				 */
				sched_unlock(s);
			}
		}
	} while (!mutex_adaptive_tryenter(lp));
	/*
	 * mutex_adaptive_tryenter() got the lock and set the owner,
	 * so just return.
	 */
}

int
mutex_tryenter(kmutex_t *lp)
{
	return ((*(MUTEX_OP(lp->m_generic.m_type)->m_tryenter))(lp));
}


/*
 * mutex_vector_exit()
 *
 * This routine is called from the assembler mutex_exit() routine if the
 * lock is not adaptive.
 */
void
mutex_vector_exit(kmutex_t *lp)
{
	(*(MUTEX_OP(lp->m_generic.m_type)->m_exit))(lp);
}

/*
 * mutex_vector_exit_locked()
 *
 * This routine is called from the assembler mutex_exit_locked() routine
 * if the lock is not adaptive. We already hold schedlock.
 */
void
mutex_vector_exit_locked(kmutex_t *lp)
{
	static void mutex_adstat_exit_locked(kmutex_t *);

	if (lp->m_generic.m_type == MUTEX_INT_TYPE(MUTEX_ADAPTIVE_STAT))
		mutex_adstat_exit_locked(lp);
	else
		(*(MUTEX_OP(lp->m_generic.m_type)->m_exit))(lp);
}

/*
 * mutex_adaptive_exit()
 *
 * This routine is called from mutex_vector_exit() if the assembler
 * mutex_exit() routine detected a mismatch on the owner field, indicating
 * that the thread called mutex_exit() on a lock that it didn't hold.
 */
static void
mutex_adaptive_exit(kmutex_t *lp)
{
	kmutex_t m = *lp;		/* get snapshot for panic message */

	if (panicstr)
		return;

	cmn_err(CE_PANIC, "mutex_adaptive_exit: mutex not owned by thread, "
	    "lp %x owner %x lock %x waiters %x curthread %x\n",
	    lp, MUTEX_OWNER(&m), m.m_adaptive.m_lock, m.m_adaptive.m_waiters,
	    curthread);
}

/*
 * Release a thread blocked on the adaptive mutex.
 * The lock has already been cleared by mutex_exit() in assembler.
 * The waiters field has already been checked.
 * If we got here, there were waiters (but might not be anymore).
 */
void
mutex_adaptive_release(kmutex_t *lp)
{
	int sl;

	sl = sched_lock();
	if (pi_inheritor(curthread, lp->m_adaptive.m_waiters))
		pi_waive(curthread, lp->m_adaptive.m_waiters);
	t_release(&lp->m_adaptive.m_waiters, QOBJ_MTX);
	sched_unlock(sl); /* takes pending kernel preemption */
	curthread->t_dontswap--;
}

/*
 * Release a thread blocked on the adaptive mutex. Called with
 * schedlock already held.
 * The lock has already been cleared by mutex_exit_locked() in
 * assembler.
 * The waiters field has already been checked.
 * If we got here, there were waiters (but might not be anymore).
 */
void
mutex_adaptive_release_locked(kmutex_t *lp)
{
	ASSERT(SCHEDLOCK_HELD());
	if (pi_inheritor(curthread, lp->m_adaptive.m_waiters))
		pi_waive(curthread, lp->m_adaptive.m_waiters);
	t_release(&lp->m_adaptive.m_waiters, QOBJ_MTX);
	curthread->t_dontswap--;
}


int
mutex_owned(kmutex_t *lp)
{
	if (panicstr)
		return (1);

	if (lp->m_generic.m_type != MUTEX_INT_TYPE(MUTEX_ADAPTIVE)) {
		return ((*(MUTEX_OP(lp->m_generic.m_type)->m_owned))(lp));
	} else {
		return (MUTEX_OWNER(lp) == curthread);
	}
}

kthread_t *
mutex_owner(kmutex_t *lp)
{
	if (lp->m_generic.m_type != MUTEX_INT_TYPE(MUTEX_ADAPTIVE)) {
		return ((*(MUTEX_OP(lp->m_generic.m_type)->m_owner))(lp));
	} else {
		register kthread_id_t t;

		t = MUTEX_OWNER(lp);
		if (t == MUTEX_NO_OWNER)
			t = NULL;
		return (t);
	}
}

lkstat_t *
mutex_stats(kmutex_t *lp)
{
	return ((*(MUTEX_OP(lp->m_generic.m_type)->m_stats))(lp));
}

/* ARGSUSED */
static lkstat_t *
mutex_no_stats(kmutex_t *lp)
{
	return (NULL);
}


/*
 * Adaptive Mutexes with Statistics.
 * The statistics structure is maintained separately and pointed to
 * by the mutex.
 */
/* ARGSUSED */
static void
mutex_adstat_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	register struct mutex_stats *sp;

	sp = mutex_stats_alloc(KM_SLEEP);	/* allocates zeroed struct */
	MUTEX_STATS_SET(lp, sp);	/* set stats pointer and dummylock */
	strncpy(sp->name, name, LOCK_NAME_LEN);
	sp->lkinfo.lk_name = sp->name;
	sp->lkstat = lkstat_alloc(&sp->lkinfo, KM_SLEEP);
}

/*
 * Mutex_destroy for locks with statistics.  Used for spin and adaptive types.
 * Just free the stats package after adding accumulated statistics.
 */
static void
mutex_stat_destroy(kmutex_t *lp)
{
	register struct mutex_stats *sp = MUTEX_STATS(lp);

	lkstat_sum_on_destroy(sp->lkstat);
	lkstat_free(sp->lkstat, TRUE);
	mutex_stats_free(sp);
	/*
	 * clear the stats pointer in the lock.  If the lock continues to
	 * be used, it'll look like an adaptive lock.
	 */
	lp->m_stats.m_stats_lock = NULL; /* clear pointer just in case ... */
	lp->m_stats.m_type = 0;		/* clear type */
}

/*
 * The lock statistics are protected by the mutex itself so they are updated
 * only after the lock is obtained.
 */
static void
mutex_adstat_enter(kmutex_t *lp)
{
	hrtime_t	start_time, end_time, wait_time;
	register struct mutex_stats *sp;
	register kmutex_t	*rlp;
	lkstat_t		*statsp;

	sp = MUTEX_STATS(lp);		/* get pointer to stats package */
	ASSERT(sp != MUTEX_NO_STATS);
	rlp = &sp->m_real;		/* real mutex inside stats package */
	statsp = sp->lkstat;		/* statsistics pointer */
	ASSERT(statsp != NULL);

	/*
	 * This function must not be called higher than splclock.
	 *
	 * This can be checked by looking at cpu_on_intr, but to be sure in the
	 * face of possible migration, preemption is disabled and on_intr is
	 * double-checked.
	 */
#ifdef MP
#if DEBUG
	if (CPU->cpu_on_intr && !panicstr) {
		kpreempt_disable();
		ASSERT(CPU->cpu_on_intr == 0);
		kpreempt_enable();
	}
#endif /* DEBUG */
#else /* MP */
	ASSERT(CPU->cpu_on_intr == 0 || panicstr);
#endif /* MP */

	curthread->t_dontswap++;

	/*
	 * Try to set the lock with adaptive_tryenter().
	 * If it fails, note the start time and wait in mutex_enter().
	 */
	if (!mutex_adaptive_tryenter(rlp)) {
		start_time = gethrtime();
		mutex_enter(rlp);

		/*
		 * read time and store as start of holding period, and compute
		 * wait time.  Unfortunately, the dl_t in the lockinfo struct
		 * isn't necessarily aligned right for hrtime_t, so we have
		 * to copy things.
		 */
		end_time = gethrtime();
		statsp->ls_fail++;
		hrtsub(&start_time, &end_time, &start_time);
		* (dl_t *) &wait_time = statsp->ls_wtime;
		hrtadd(&wait_time, &wait_time, &start_time);
		statsp->ls_wtime = * (dl_t *)&wait_time;
	} else {
		end_time = gethrtime();
	}
	statsp->ls_stime = * (dl_t *) &end_time;
	statsp->ls_wrcnt++;		/* increment exclusive lock count */
}

int
mutex_adstat_tryenter(kmutex_t *lp)
{
	hrtime_t		 t1;
	register struct mutex_stats *sp;
	register kmutex_t	*rlp;
	lkstat_t		*statsp;
	int			rc;

	sp = MUTEX_STATS(lp);		/* get pointer to stats package */
	ASSERT(sp != MUTEX_NO_STATS);
	statsp = sp->lkstat;
	rlp = &sp->m_real;		/* real mutex inside stats package */

	rc = mutex_adaptive_tryenter(rlp);
	if (rc) {
		statsp = sp->lkstat;	/* statsistics pointer */
		ASSERT(statsp != NULL);
		statsp->ls_wrcnt++;	/* increment exclusive lock count */
		t1 = gethrtime();
		statsp->ls_stime = *(dl_t *)&t1; /* start time of hold */
	}
	return (rc);
}

/*
 * release a thread blocked on the adaptive mutex and unlock the mutex.
 */
static void
mutex_adstat_exit(kmutex_t *lp)
{
	hrtime_t		hold_time, now, start_time;
	register kmutex_t	*rlp;
	register struct mutex_stats *sp = MUTEX_STATS(lp);
	lkstat_t		*statsp = sp->lkstat;

	ASSERT(sp != MUTEX_NO_STATS);
	rlp = &sp->m_real;		/* real mutex inside stats package */

	now = gethrtime();

	if (MUTEX_OWNER(rlp) != curthread && panicstr == NULL)
		cmn_err(CE_PANIC,
		    "mutex_exit: mutex not held by thread: "
		    "owner %x thread %x",
		    MUTEX_OWNER(rlp), curthread);

	* (dl_t *) &start_time = statsp->ls_stime;
	hrtsub(&hold_time, &now, &start_time);
	* (dl_t *) &start_time = statsp->ls_htime;
	hrtadd(&hold_time, &hold_time, &start_time);
	statsp->ls_htime =  * (dl_t *) &hold_time;

	mutex_exit(rlp);		/* release real mutex */
}


/*
 * release a thread blocked on the adaptive mutex and unlock the mutex.
 * This is called from mutex_vector_exit_locked(), which is used when
 * we already hold schedlock.
 */
static void
mutex_adstat_exit_locked(kmutex_t *lp)
{
	hrtime_t		hold_time, now, start_time;
	register kmutex_t	*rlp;
	register struct mutex_stats *sp = MUTEX_STATS(lp);
	lkstat_t		*statsp = sp->lkstat;

	ASSERT(sp != MUTEX_NO_STATS);
	rlp = &sp->m_real;		/* real mutex inside stats package */

	now = gethrtime();

	if (MUTEX_OWNER(rlp) != curthread && panicstr == NULL)
		cmn_err(CE_PANIC,
		    "mutex_exit: mutex not held by thread: "
		    "owner %x thread %x",
		    MUTEX_OWNER(rlp), curthread);

	* (dl_t *) &start_time = statsp->ls_stime;
	hrtsub(&hold_time, &now, &start_time);
	* (dl_t *) &start_time = statsp->ls_htime;
	hrtadd(&hold_time, &hold_time, &start_time);
	statsp->ls_htime =  * (dl_t *) &hold_time;

	mutex_exit_locked(rlp);		/* release real mutex */
}

static int
mutex_adstat_owned(kmutex_t *lp)
{
	register struct mutex_stats *sp = MUTEX_STATS(lp);

	ASSERT(sp != MUTEX_NO_STATS);
	return (MUTEX_OWNER(&sp->m_real) == curthread);
}

static kthread_t *
mutex_adstat_owner(kmutex_t *lp)
{
	register struct mutex_stats *sp = MUTEX_STATS(lp);
	register kthread_id_t t;

	ASSERT(sp != MUTEX_NO_STATS);
	t = MUTEX_OWNER(&sp->m_real);
	if (t == MUTEX_NO_OWNER)
		t = NULL;
	return (t);
}

static lkstat_t *
mutex_stat_get(kmutex_t *lp)
{
	register struct mutex_stats *sp = MUTEX_STATS(lp);

	ASSERT(sp != MUTEX_NO_STATS);
	return (sp->lkstat);
}

/*
 * Spin Mutexes.
 * 	Arg to init is the spl level associated with the lock.
 */
/* ARGSUSED */
static void
mutex_spin_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	ASSERT((int)arg > 0);
	LOCK_INIT_CLEAR(&lp->m_spin.m_spinlock);
	LOCK_INIT_HELD(&lp->m_spin.m_dummylock); /* indicates not default */
	lp->m_spin.m_minspl = (int)arg;
}

static void
mutex_spin_enter(kmutex_t *lp)
{
	/*
	 * Note:  Spin mutexes are used at high spl levels, so cannot do
	 * lock tracing.  Otherwise, lock tracing would have to block all
	 * interrupts.
	 *
	 * Also note that the mutex spl fields are only shorts, but this
	 * is enough for lock_set_spl on Suns.  Other machines may have
	 * to convert ipl levels to shorts or use larger mutexes.
	 */
	lp->m_spin.m_oldspl = lock_set_spl(&lp->m_spin.m_spinlock,
	    lp->m_spin.m_minspl);
}

static int
mutex_spin_tryenter(kmutex_t *lp)
{
	int	s;

	s = splr(lp->m_spin.m_minspl);
	if (lock_try(&lp->m_spin.m_spinlock)) {
		lp->m_spin.m_oldspl = s;
		return (1);
	}
	(void) splx(s);
	return (0);
}

static void
mutex_spin_exit(kmutex_t *lp)
{
	lock_clear_splx(&lp->m_spin.m_spinlock, lp->m_spin.m_oldspl);
}

static int
mutex_spin_owned(kmutex_t *lp)
{
	return (LOCK_HELD(&lp->m_spin.m_spinlock));
}

static kthread_t *
mutex_spin_owner(kmutex_t *lp)
{
	return (NULL);
}

/*
 * Spin Mutexes with statistics.
 * 	Arg to init is the spl level associated with the lock.
 *	The spl level must be non-zero.
 */
/* ARGSUSED */
static void
mutex_spstat_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	register struct mutex_stats *sp;

	sp = mutex_stats_alloc(KM_SLEEP);	/* allocates zeroed struct */
	MUTEX_STATS_SET(lp, sp);	/* set stats pointer and dummylock */
	strncpy(sp->name, name, LOCK_NAME_LEN);
	sp->lkinfo.lk_name = sp->name;
	sp->lkstat = lkstat_alloc(&sp->lkinfo, KM_SLEEP);
	mutex_spin_init(&sp->m_real, name, MUTEX_SPIN, arg);
}


static void
mutex_spstat_enter(kmutex_t *lp)
{
	int	s;
	hrtime_t start_time, end_time;
	int waited = 0;
	register struct mutex_stats *sp = MUTEX_STATS(lp);
	register lkstat_t *statsp;
	register struct spin_mutex *rlp;

	ASSERT(sp != NULL);
	rlp = &sp->m_real.m_spin;
	statsp = sp->lkstat;
	ASSERT(statsp != NULL);

	start_time = gethrtime();			/* note start time */
	s = splr(rlp->m_minspl);
	if (lock_try(&rlp->m_spinlock)) {
		rlp->m_oldspl = s;
	} else {
		(void) splx(s);
		rlp->m_oldspl = lock_set_spl(&rlp->m_spinlock, rlp->m_minspl);
		statsp->ls_fail++;
		waited = 1;
	}
	end_time = gethrtime();
	statsp->ls_stime = *(dl_t *)&end_time;

	if (waited) {
		/*
		 * compute wait time and add to accumulated wait time.
		 */
		hrtsub(&start_time, &end_time, &start_time);
		* (dl_t *) &end_time = statsp->ls_wtime;
		hrtadd(&end_time, &end_time, &start_time);
		statsp->ls_wtime = * (dl_t *) &end_time;
	}
	statsp->ls_wrcnt++;
}

static int
mutex_spstat_tryenter(kmutex_t *lp)
{
	hrtime_t t1;
	register struct mutex_stats *sp = MUTEX_STATS(lp);
	register lkstat_t *statsp;

	ASSERT(sp != MUTEX_NO_STATS);
	statsp = sp->lkstat;
	ASSERT(statsp != NULL);

	if (mutex_spin_tryenter(&sp->m_real)) {
		t1 = gethrtime();
		statsp->ls_stime = *(dl_t *)&t1;	/* start time of hold */
		statsp->ls_wrcnt++;
		return (1);
	}
	return (0);
}

static void
mutex_spstat_exit(kmutex_t *lp)
{
	hrtime_t	now, start_time, hold_time;
	register struct mutex_stats *sp = MUTEX_STATS(lp);
	register lkstat_t *statsp;
	register struct spin_mutex *rlp;

	ASSERT(sp != MUTEX_NO_STATS);
	rlp = &sp->m_real.m_spin;
	statsp = sp->lkstat;
	ASSERT(statsp != NULL);

	now = gethrtime();
	* (dl_t *) &start_time = statsp->ls_stime;
	hrtsub(&hold_time, &now, &start_time);
	* (dl_t *) &start_time = statsp->ls_htime;
	hrtadd(&hold_time, &hold_time, &start_time);
	statsp->ls_htime =  * (dl_t *) &hold_time;

	lock_clear_splx(&rlp->m_spinlock, rlp->m_oldspl);
}


/*
 * Driver Mutexes.
 * 	Arg to init is the spl level associated with the lock.
 *	The spl level arg can be zero if no interrupt handler uses the lock.
 *
 *  	These init routines change the type to adaptive or spin.
 *	First version of driver type is two-word mutex, same as current
 *	implementation of other mutexes.  If other mutex types change,
 *	driver mutexes must somehow adapt without changing the size of
 *	the kmutex_t structure passed by old drivers.   This can be done
 *	by dynamically allocating the mutex.
 */
static void
mutex_driver_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	if (SPIN_LOCK((pl_t)arg)) {
		type = MUTEX_SPIN;
	} else {
		type = MUTEX_DEFAULT;
		arg = NULL;
	}
	mutex_init(lp, name, type, arg);
}

/*
 * Driver Mutexes with statistics.
 * 	Arg to init is the spl level associated with the lock.
 *	The spl level arg can be zero if no interrupt handler uses the lock.
 *	See comments on mutex_driver_init().
 */
static void
mutex_drstat_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	if (SPIN_LOCK((pl_t)arg)) {
		type = MUTEX_SPIN_STAT;
	} else {
		type = MUTEX_ADAPTIVE_STAT;
		arg = NULL;
	}
	mutex_init(lp, name, type, arg);
}

/*
 * Adaptive Default:  use statistics if patched on.
 */
static void
mutex_addef_init(kmutex_t *lp, char *name, kmutex_type_t type, void *arg)
{
	if (lock_stats)
		type = MUTEX_ADAPTIVE_STAT;
	else
		type = MUTEX_ADAPTIVE;
	mutex_init(lp, name, type, arg);
}

/*
 * Place holder for driver mutex operations.  Since the init routine
 * changes the type, this function should never be called.
 */
static void
mutex_err(kmutex_t *lp)
{
	cmn_err(CE_PANIC, "mutex_err called lp %x\n", lp);
}

static void * mutex_stats_header;

static struct mutex_stats *
mutex_stats_alloc(int sleep)
{
	register struct mutex_stats *sp;

	if (Km_ready) {
		sp = (struct mutex_stats *)
			kmem_zalloc(sizeof (struct mutex_stats), sleep);
	} else {
		sp = (struct mutex_stats *)
			startup_alloc(sizeof (struct mutex_stats),
			&mutex_stats_header);
		bzero((caddr_t) sp, sizeof (*sp));
		sp->flag = MSTAT_STARTUP_ALLOC;
	}
	/*
	 * kmem_alloc() currently guarantees good alignment because of
	 * buddy-system implementation (not guaranteed).  If that
	 * implementation changes, change the above allocation to allocate
	 * extra bytes as needed.  The way it is, however, if we ask for
	 * extra bytes and move the pointer accordingly, we'll allocate
	 * way too much.  The test below makes sure kmem_alloc() hasn't
	 * changed without this being changed, too.
	 */
	if (((u_int)sp % MUTEX_PTR_ALIGN) != 0)
		panic("mutex_stats_alloc: bad alignment for mutex_stats");
	if (sp == NULL)
		panic("mutex_stats_alloc: can't alloc mutex_stats");
	return (sp);
}

static void
mutex_stats_free(struct mutex_stats *sp)
{
	if (sp->flag & MSTAT_STARTUP_ALLOC) {
		startup_free((void *)sp, sizeof (*sp), &mutex_stats_header);
	} else {
		kmem_free((caddr_t)sp, sizeof (*sp));
	}
}
