/* @(#)thread.h 1.3 90/11/19 */
/*
 * thread.h:
 * 	definitions needed to use libthread.a
 */
#ifndef _THREAD_
#define	_THREAD_
#include <sys/time.h>
#include <locktypes.h>

/* Thread specific synchronization objects */

/*
 * Semaphores
 */
typedef struct {
	mutex_t		semlock;
	condvar_t	cv;
	short		count;
	short		wakecnt;
} sema_t;

/*
 * Readers/writer lock
 */
typedef struct {
	mutex_t		rwlock;		/* protect the other fields here */
	condvar_t	rcv;		/* cv for waiting readers */
	condvar_t	wcv;		/* cv for waiting writers */
	char		writer;		/* current writer (if any)  */
	short		writewanted;	/* number of blocked write requests */
	short		readers;	/* number of current readers */
} rwlock_t;

typedef int rw_type_t;

#define	RW_READER	1
#define	RW_WRITER	2

#define	DEFAULTMUTEX	{0, 0, 0}
#define	SHAREDMUTEX	{THREAD_SYNC_SHARED, 0, 0}
#define	DEFAULTSEMA	{0, 0, 0, 0, 0, 0, 0}
#define	SHAREDSEMA	{THREAD_SYNC_SHARED, 0, 0, THREAD_SYNC_SHARED, 0, 0, 0}
#define	DEFAULTCV	{0, 0}
#define	SHAREDCV	{THREAD_SYNC_SHARED, 0}

/*
 * Tests on lock states.
 */
#define	SEMA_HELD(x)		((x)->count <= 0)
#define	RW_READ_HELD(x)		((x)->readers > 0)
#define	RW_WRITE_HELD(x)	((x)->writer == 1)

extern int	lwp_cond_broadcast(condvar_t *);
extern int	lwp_cond_signal(condvar_t *);
extern int	lwp_cond_wait(condvar_t *, mutex_t *, struct timeval *);
extern void	lwp_mutex_lock(mutex_t *);
extern void	lwp_mutex_unlock(mutex_t *);
extern int	_lock_try(unsigned char *);
extern void	_lock_clear(unsigned char *);

#endif
