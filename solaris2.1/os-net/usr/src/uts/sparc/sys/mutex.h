/*
 *	Copyright (c) 1991, Sun Microsystems, Inc.
 */

#ifndef _SYS_MUTEX_H
#define	_SYS_MUTEX_H

#pragma ident	"@(#)mutex.h	1.4	92/07/28 SMI"

#ifndef	_ASM

#include <sys/types.h>
#include <sys/machlock.h>
#include <sys/turnstile.h>
#include <sys/dki_lkinfo.h>

#ifdef	__cplusplus
extern "C" {
#endif


/*
 * Mutex types.
 *
 * The basic mutex type is MUTEX_ADAPTIVE, and this is expected to be used
 * in almost all of the kernel.  MUTEX_SPIN provides interrupt blocking
 * and must be used in interrupt handlers above LOCK_LEVEL.
 *
 * The _STAT variants of these types keep statistics on how many times
 * the mutex was held and waited for, and for how long.
 *
 * MUTEX_DEFAULT is the type usually specified (except in drivers) to
 * mutex_init().  This lets the system choose whether the mutex will
 * have statistics kept on it or not, based on compile time options
 * and the runtime flag 'lock_stats'.
 *
 * MUTEX_DRIVER is always used by drivers and automatically selects spin
 * or adaptive types, depending on the arg, and also selects whether to
 * keep statistics as in MUTEX_DEFAULT.
 *
 * The DRIVER mutex types 4 and 5 must be implemented as 2-word mutexes
 * for Sun Sparc DDI binary compatibility.  If the size of the mutex
 * must be increased beyond 2 words, a those type names may be reassigned
 * but the old types must still support 2-word mutexes, perhaps by pointing
 * to a longer dynamicly-allocated mutex.
 */
typedef enum {
	MUTEX_ADAPTIVE = 0,	/* spin if owner is running */
	MUTEX_SPIN,		/* spin and block interrupts */
	MUTEX_ADAPTIVE_STAT,	/* adaptive with statistics */
	MUTEX_SPIN_STAT,	/* spin with statistics */
	MUTEX_DRIVER_NOSTAT = 4, /* driver mutex */
	MUTEX_DRIVER_STAT = 5,	/* driver mutex with statistics */
	MUTEX_ADAPTIVE_DEF	/* adaptive (with statistics if enabled) */
} kmutex_type_t;

#if defined(_LOCKTEST) || defined(_MPSTATS)
#define	MUTEX_DEFAULT		MUTEX_ADAPTIVE_STAT
#define	MUTEX_DRIVER		MUTEX_DRIVER_STAT
#define	MUTEX_SPIN_DEFAULT	MUTEX_SPIN_STAT
#else
#define	MUTEX_DEFAULT		MUTEX_ADAPTIVE_DEF
#define	MUTEX_DRIVER		MUTEX_DRIVER_NOSTAT
#define	MUTEX_SPIN_DEFAULT	MUTEX_SPIN
#endif

/*
 * Default argument for MUTEX_ADAPTIVE:  This should not be used for
 * type MUTEX_DEFAULT.  That should be passed NULL.
 * For type MUTEX_SPIN and MUTEX_SPIN_STAT, the argument is the %psr PIL
 * level that should be blocked while the mutex is held.
 */
#define	DEFAULT_WT	NULL


/*
 * Mutex structure:
 *
 * The m_lock field in the low-order byte of the first word of the mutex
 * is used as the lock for adaptive mutexes.  By leaving this byte set and
 * otherwise unused in other types of mutexes, the adaptive mutex_enter()
 * can simply try to set it without first checking the type.  If the ldstub
 * isn't successful on the first try, then the type field is checked before
 * proceeding.
 *
 * The owner field is stuffed into the first word with the lock so that
 * both the lock and the owner can be cleared at the same time with a single
 * store instruction.  This allows priority inheritance to work correctly
 * even if mutex_exit() is preempted.
 *
 * The 24-bit fields are used to hold the significant bits of either the
 * owning thread pointer or a pointer to the stats package.  This relies
 * on the upper 3 bits of those pointers being 111 (address above 0xe0000000),
 * and on those structures being 32-bit aligned so the low-order 5 bits
 * are zero.  The Sparc ABI currently requires the kernel to be above
 * 0xe0000000.  Note that this squeezing is necessary so we can clear the
 * owner and the lock into the same word for clearing.
 *
 * This would've been much easier and cleaner with a compare-and-swap
 * instruction.
 *
 * The lock and type fields must by bytes 3 and 4, respectively, in all
 * mutex types.
 */
typedef union mutex {
	/*
	 * Generic mutex.  Fields common to all mutex types.
	 */
	struct generic_mutex {
		char	_filler1[3];	/* 0-2  type specific */
		lock_t	m_lock;		/* 3	reserved for adaptive lock */

		uchar_t	m_type;		/* 4	type */
		char	_filler2[3];	/* 5-7  type specific */
	} m_generic;

	/*
	 * Default adaptive mutex (without stats).
	 */
	struct adaptive_mutex {
		uint_t	m_owner : 24;	/* 0-2  24 bits of owner thread_id */
		lock_t	m_lock;		/* 3	lock */

		uchar_t	m_type;		/* 4	type (zero) */
		char	_filler;	/* 5	unused */
		turnstile_id_t	m_waiters; /* 6-7 cookie for the turnstile */
	} m_adaptive;

	/*
	 * Another way of looking at adaptive mutexes.
	 */
	struct adaptive_mutex2 {
		uint_t	m_owner_lock;	/* 0-3	owner and lock */

		uchar_t	m_type;		/* 4	type (zero) */
		char	_filler;	/* 5	unused */
		turnstile_id_t	m_waiters; /* 6-7 cookie for the turnstile */
	} m_adaptive2;

	/*
	 * Spin Mutex.
	 */
	struct spin_mutex {
		ushort_t m_oldspl;	/* 0-1	old %psr value */
		lock_t	m_spinlock;	/* 2	real lock */
		lock_t	m_dummylock;	/* 3	lock (always set) */

		uchar_t	m_type;		/* 4	type */
		char	_filler;	/* 5	unused */
		ushort_t m_minspl;	/* 6-7	min PSR_PIL val if lock held */
	} m_spin;

	/*
	 * Any mutex with statistics.
	 */
	struct stat_mutex {
		uint_t	m_stats_lock;	/* 0-2	24 bits of stats package ptr */
					/* 3	followed by non-zero lock */
		uchar_t	m_type;		/* 4	type */
		uchar_t	_filler[3];	/* 5-7	unused */
	} m_stats;
} kmutex_t;


/*
 * Macro to retrieve 32-bit pointer field out of mutex.
 * Relies on 32-byte alignment of mutex_stats and thread structures.
 * Also relies on KERNELBASE (and all thread and stats pointers) being above
 * 0xe0000000.
 */
#define	MUTEX_OWNER_PTR(owner_lock)	\
	    ((((owner_lock) >> MUTEX_PTR_SHIFT) | MUTEX_PTR_OR) & \
		MUTEX_PTR_MASK)
#define	MUTEX_PTR(lp)	MUTEX_OWNER_PTR((lp)->m_adaptive2.m_owner_lock)
#define	MUTEX_OWNER(lp)	((kthread_id_t) MUTEX_PTR(lp))
#define	MUTEX_NO_OWNER	((kthread_id_t)MUTEX_PTR_OR)
#define	MUTEX_STATS_SET(lp, ptr) \
		((lp)->m_stats.m_stats_lock = \
			(((u_int)(ptr) << MUTEX_PTR_SHIFT) | LOCK_HELD_VALUE))
#define	MUTEX_NO_STATS	((struct mutex_stats *) MUTEX_PTR_OR)
#define	MUTEX_STATS(lp)	((struct mutex_stats *) MUTEX_PTR(lp))

/*
 * Statistics package which replaces the owner field for some mutexes.
 */
struct mutex_stats {
	kmutex_t	m_real;			/* real mutex */
	lkinfo_t	lkinfo;			/* lock name and flags */
	lkstat_t	*lkstat;		/* statistics */
	char		name[LOCK_NAME_LEN];	/* name */
	uchar_t		flag;			/* flag */
};

/*
 * flags in mutex_stats.flag
 */
#define	MSTAT_STARTUP_ALLOC	1	/* allocated from startup pool */

/*
 * lock function prototypes
 */
#if defined(_KERNEL) && defined(__STDC__)

extern	void	lock_mutex_flush(void);

#define	SCHEDLOCK_HELD()	LOCK_HELD(&schedlock.m_spin.m_spinlock)

#endif	/* defined(_KERNEL) && defined(__STDC__) */

#ifdef	__cplusplus
}
#endif
#endif	/* _ASM */

#define	MUTEX_PTR_SHIFT	3		/* shift to convert 24-bit field */
#define	MUTEX_PTR_OR	0xe0000000	/* mask to set into 32-bit pointer */
#define	MUTEX_PTR_ALIGN	32		/* lower 5 bits must be zero */
#define	MUTEX_PTR_MASK	0xffffffe0	/* mask to clear lower 5 bits */

#endif	/* _SYS_MUTEX_H */
