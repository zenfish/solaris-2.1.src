/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_SLEEPQ_H
#define	_SYS_SLEEPQ_H

#pragma ident	"@(#)sleepq.h	1.5	92/07/14 SMI"


#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Type-number definitions for the various synchronization
 * objects defined for the system. The numeric values
 * assigned to the various definitions are explicit, since
 * the synch-object mapping array depends on these values.
 */

typedef enum syncobj
{
	SOBJ_NONE = 0,	/* synchonization object is undefined */
	SOBJ_MTX  = 1,	/* synchonization object is a mutex */
	SOBJ_RDR  = 2,	/* synchonization object is a readers' lock */
	SOBJ_WRT  = 3,	/* synchonization object is a writer's lock */
	SOBJ_CV   = 4,	/* synchonization object is a cond. variable */
	SOBJ_SEM  = 5	/* synchonization object is a semaphore */
} syncobj_t;

/*
 * Common definition for a sleep queue,
 * be it an old-style sleep queue, or
 * a constituent of a turnstile.
 */

typedef struct sleepq
{
	struct _kthread * sq_first;
} sleepq_t;

#ifdef	_KERNEL

#ifdef	__STDC__
extern void		sleepq_insert(sleepq_t *, struct _kthread *);
extern struct _kthread	*sleepq_wakeone(sleepq_t *);
extern int		sleepq_wakeall(sleepq_t *);
extern struct _kthread	*sleepq_wakeone_chan(sleepq_t *, int);
extern void		sleepq_wakeall_chan(sleepq_t *, int);
extern struct _kthread *sleepq_unsleep(sleepq_t *, struct _kthread *);
extern struct _kthread *sleepq_dequeue(sleepq_t *, struct _kthread *);

#else

extern void		sleepq_insert();
extern struct _kthread	*sleepq_wakeone();
extern void		sleepq_wakeall();
extern struct _kthread	*sleepq_wakeone_chan();
extern void		sleepq_wakeall_chan();
extern struct _kthread	*sleepq_unsleep();
extern struct _kthread	*sleepq_dequeue();

#endif	/* __STDC__ */

#endif	/* _KERNEL */

/*
 * The following stuff is in here for compatibility with
 * the old sleep/wakeup interface. It is to be hoped that
 * when all the drivers have been modified to use the new
 * facilities (chiefly condition variables), we we have
 * no further use for this stuff. When that happens, it can
 * go away.
 */

/*
 * sleep-wakeup hashing:  Each entry in sleepq[] points
 * to the front and back of a linked list of sleeping processes.
 * Processes going to sleep go to the back of the appropriate
 * sleep queue and wakeprocs wakes them from front to back (so the
 * first process to go to sleep on a given channel will be the first
 * to run after a wakeup on that channel).
 * NSLEEPQ must be a power of 2.  Sqhash(x) is used to index into
 * sleepq[] based on the sleep channel.
 */

#define	NSLEEPQ		64
#define	sqhash(X)	(&sleepq[((int)X >> 3) & (NSLEEPQ - 1)])

extern struct sleepq sleepq[];

#ifdef	__cplusplus
}
#endif


#endif	/* _SYS_SLEEPQ_H */
