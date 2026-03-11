/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_TURNSTILE_H
#define	_SYS_TURNSTILE_H

#pragma ident	"@(#)turnstile.h	1.7	92/07/28 SMI"

#include <sys/types.h>
#include <sys/param.h>
#include <sys/pirec.h>
#include <sys/sleepq.h>

#ifdef	__cplusplus
extern "C" {
#endif

#define	NTSTILE_SQ	2	/* # of sleep queues per turnstile */

/*
 * Definitions for which queue number to use
 * depending on the synchronization object type.
 */

typedef enum
{
	QOBJ_DEF = 0,		/* default queue to use */
	QOBJ_RDR = 0,		/* sleepq queue to use for readers */
	QOBJ_WRT = 1,		/* sleepq queue to use for writers */
	QOBJ_CV  = 0,		/* sleepq queue to use for cond. variables */
	QOBJ_MTX = 0,		/* sleepq queue to use for mutexes */
	QOBJ_SEM = 0		/* sleepq queue to use for semaphores */
} qobj_t;


typedef struct turnstile	turnstile_t;

typedef ushort_t		turnstile_id_t;

struct turnstile
{
	union tstile_un
	{
		/*
		 * ts_forw is a link for chaining turnstile_t's
		 * into a pool.
		 */
		turnstile_t	*ts_forw;

		/*
		 * ts_prioinv contains the priority inversion
		 * information about the synchronization object
		 * associated with this turnstile.
		 */
		pirec_t		ts_prioinv;
	} tsun;

	/*
	 * ts_id is the unique 16 bit id for this turnstile.
	 * It translates into a pair of 8 bit array indices
	 * into turnstile_space[][].
	 */
	turnstile_id_t	ts_id;
	short		ts_pad;

	/*
	 * When this goes to zero, deallocate the
	 * turnstile.
	 */
	int		ts_refcnt;
	/*
	 * Maintain separate queues for readers &
	 * writers locks.
	 */
	sleepq_t	ts_sleepq[NTSTILE_SQ];

};

#ifdef	_KERNEL

#ifdef	__STDC__

extern void		tstile_init(void);
extern int		tstile_more(int, int);
extern void		tstile_alloc(turnstile_id_t *);
extern void		tstile_free(turnstile_id_t *);
extern struct _kthread	*tstile_unsleep(turnstile_id_t *, struct _kthread *);
extern void		tstile_insert(turnstile_id_t,
					qobj_t,
					struct _kthread *);
extern void		tstile_rwinsert(turnstile_id_t,
					syncobj_t,
					struct _kthread *);
extern struct _kthread	*tstile_wakeone(turnstile_id_t, qobj_t);
extern void		tstile_wakeall(turnstile_id_t, qobj_t);
extern int		tstile_deq(struct _kthread *t);
extern pri_t		tstile_maxpri(turnstile_id_t);
extern void		tstile_setinv(turnstile_id_t, struct _kthread *, pri_t);
extern void		tstile_clrinv(turnstile_id_t, struct _kthread *);
extern void		tstile_raisepri(turnstile_id_t, pri_t);
extern int		tstile_prio_inverted(turnstile_id_t);
extern int		tstile_empty(turnstile_id_t, qobj_t);
extern struct _kthread *tstile_inheritor(turnstile_id_t);

#else

extern void		tstile_init();
extern int		tstile_more();
extern void		tstile_alloc();
extern void		tstile_free();
extern struct _kthread	*tstile_unsleep();
extern void		tstile_insert();
extern void		tstile_rwinsert();
extern struct _kthread	*tstile_wakeone();
extern void		tstile_wakeall();
extern int		tstile_deq();
extern pri_t		tstile_maxpri();
extern void		tstile_setinv();
extern pirec_t		*tstile_clrinv();
extern void		tstile_raisepri();
extern int		tstile_prio_inverted();
extern int		tstile_empty();
extern struct _kthread	*tstile_inheritor();

#endif	/* __STDC__ */

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_TURNSTILE_H */
