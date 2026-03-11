#ident	"@(#)lwp.h	1.4	92/07/14 SMI"
#ifndef _LWP_
#define _LWP_

#include	<sys/time.h>
#include	<locktypes.h>
#include	<sys/types.h>
#include	<sys/signal.h>
#include	<siginfo.h>
#include	<sys/ucontext.h>

typedef struct {
	short count;
	short wakecnt;
} lwp_sema_t;
typedef unsigned int lwpid_t;
typedef	mutex_t	lwp_mutex_t;
typedef	cond_t lwp_cond_t;

#define LWP_DETACHED	0x00000040	/* same as THR_DETACHED */
#define LWP_SUSPENDED	0x00000080	/* same as THR_STOP */

lwpid_t 	_lwp_create(ucontext_t *, unsigned long);
void		_lwp_exit(void);
lwpid_t		_lwp_wait(lwpid_t);
lwpid_t		_lwp_self(void);
int		_lwp_suspend(lwpid_t);
int		_lwp_continue(lwpid_t);
void		_lwp_mutex_lock(lwp_mutex_t *);
void		_lwp_mutex_unlock(lwp_mutex_t *);
int		_lwp_cond_wait(lwp_cond_t *, lwp_mutex_t *);
int		_lwp_cond_timedwait(lwp_cond_t *, lwp_mutex_t *, timestruc_t *);
int		_lwp_cond_signal(lwp_cond_t *);
int		_lwp_cond_broadcast(lwp_cond_t *);
int		_lwp_sema_p(lwp_sema_t *);
int		_lwp_sema_v(lwp_sema_t *);
#endif
