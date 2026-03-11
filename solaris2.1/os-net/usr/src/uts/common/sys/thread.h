/*
 * Copyright (c) Sun Microsystems Inc. 1991
 */

#ifndef	_SYS_THREAD_H
#define	_SYS_THREAD_H

#pragma ident	"@(#)thread.h	1.26	92/08/28 SMI"

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/class.h>
#include <sys/debug.h>
#include <sys/lwp.h>
#include <sys/pirec.h>
#include <sys/sleepq.h>
#include <sys/turnstile.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * The thread object, its states, and the methods by which it
 * is accessed.
 */
typedef enum {
	TS_FREE,	/* thread at loose ends */
	TS_SLEEP,	/* awaiting an event */
	TS_RUN,		/* runnable, but not yet on a processor */
	TS_ONPROC,	/* process is being run on a processor */
	TS_ZOMB,	/* thread has died but isn't reaped. */
	TS_STOPPED	/* stopped, initial state */
} kthread_state;

struct ctxop {
	void	(*save_op)();	/* function to invoke to save context */
	void	(*restore_op)(); /* function to invoke to restore context */
	void	(*fork_op)();	/* function to invoke to fork context */
	void	(*free_op)();	/* function to invoke to free context */
	int	arg;		/* argument to above functions, ctx pointer */
	struct ctxop *next;	/* next context ops */
};

typedef struct _kthread	* kthread_id_t;

typedef struct _kthread {
	struct _kthread	*t_link; /* dispq, sleepq, and free queue link */

	caddr_t	t_stk;		/* base of stack */
	u_int	t_stksize;	/* size of stack */
	u_int	t_affinity;	/* processor affinity mask */
	int	t_affinitycnt;	/* interrupt level held when affinitycnt > 0 */
	u_int	t_flag;
	u_int	t_schedflag;	/* protected by sched_lock only */
	kthread_state t_state;	/* thread state	*/
	pri_t	t_pri;		/* assigned thread priority */
	pri_t	t_epri;		/* inherited thread priority */
	label_t	t_pcb;		/* pcb, save area when switching */
	/* XXX:  bad practice.  make the two wchans a quad structure. */
	long	t_wchan0;	/* begining of quad word (lwpchan) */
	caddr_t	t_wchan;	/* reason for blocking */
	id_t	t_cid;		/* scheduling class id */
	struct thread_ops *t_clfuncs;	/* scheduling class ops vector */
	void	*t_cldata;	/* per scheduling class specific data */
	struct ctxop	*t_ctx; /* thread context */
	u_int	t_lofault;	/* ret pc for failed page faults */
	label_t	*t_onfault;	/* on_fault() setjmp buf */
	label_t	*t_nofault;	/* nofault setjmp buf */
	caddr_t t_swap;		/* swappable thread storage */
	lock_t	t_lock;		/* used to resume() a thread */
	lock_t	t_dispskip;	/* mark thread in resume() skipped by disp() */
	struct cpu	*t_cpu;	/* CPU that thread last ran on */
	struct _kthread	*t_intr; /* interrupted (pinned) thread */
	u_int	t_did;		/* thread id for kernel debuggers */
	kcondvar_t	t_delay_cv;

	/*
	 * non swappable part of the lwp state.
	 */
	u_int		t_tid;		/* lwp's id */
	int 		t_alarmid;	/* alarm's timeout id */
	struct itimerval t_realitimer;	/* real interval timer */
	int 		t_itimerid;	/* real interval timer's timeout id */
	struct sigqueue	*t_sigqueue;	/* queue of siginfo structs */
	k_sigset_t	t_sig;		/* signals pending to this process */
	k_sigset_t	t_hold;		/* hold signal bit mask */
	char		t_sigpending;	/* set when a signal is pending */
	struct	_kthread *t_forw;	/* process's forward thread link */
	struct	_kthread *t_back;	/* process's backward thread link */
	klwp_t	*t_lwp;			/* thread's lwp pointer */
	struct	proc	*t_procp;	/* proc pointer */
	caddr_t t_audit_data;		/* per thread audit data */
	struct	_kthread *t_next;	/* doubly linked list of all threads */
	struct	_kthread *t_prev;
	short	t_dontswap;		/* not swappable when t_dontswap > 0 */
	short	t_preempt;		/* don't preempt thread if set */
	struct	vnode	*t_trace;	/* pointer to /proc lwp vnode */
	u_short	t_whystop;		/* reason for stopping */
	u_short	t_whatstop;		/* more detailed reason */
	short	t_sysnum;		/* system call number */
	char	t_pollflag;		/* flags for use during poll(2) */
	struct	cred	*t_cred;	/* pointer to current cred */
	/*
	 * Real time microstate profiling.
	 */
	int	t_mstate;		/* current microstate */
	hrtime_t t_waitrq;		/* timestamp for run queue wait time */
	struct rprof {
		int	rp_anystate;		/* set if any state non-zero */
		u_long	rp_state[NMSTATES];	/* mstate profiling counts */
	} *t_rprof;

	/*
	 * Priority inheritance data structures.
	 * -- see t_epri above.
	 */

	/*
	 * The list-head for the record of priority-inverted
	 * synchronization objects held by this thread.
	 */

	pirec_t		*t_prioinv;

	/*
	 * Pointer to id of turnstile where this thread is
	 * blocked.
	 */
	turnstile_id_t	*t_tstile_id;

	/*
	 * The type of synchronization object on which this thread is
	 * currently blocked.
	 * Used in conjunction with the address of the synchronization
	 * object, stored in t_wchan, we can enforce transitive
	 * priority inheritance across indirect blocking chains.
	 */

	u_char		t_sobj_type;
	u_char		t_qnum;

	/*
	 * Opaque MMU context information, used by resume to coordinate
	 * handling of MMU context hardware with the hat layer.
	 */
	u_int		t_mmuctx;

	/*
	 * PC where the thread started
	 */
	void		(*t_startpc)();

	/*
	 * kernel thread specific data
	 *	Borrowed from userland implementation of POSIX tsd
	 */
	struct tsd_thread {
		struct tsd_thread *ts_next;	/* threads with TSD */
		struct tsd_thread *ts_prev;	/* threads with TSD */
		u_int		  ts_nkeys;	/* entries in value array */
		void		  **ts_value;	/* array of value/key */
	} t_tsd;
} kthread_t;

extern struct lockinfo *getlip();
extern struct lockinfo **lockinfo;

/*
 * a thread is a kernel thread when its lwp pointer is NULL.
 * except for interrupt thread which set lwp to the pinned lwp
 */
#define	KT(x)	(ttolwp(x) == NULL)

/*
 * Thread flag (t_flag) definitions.
 */
#define	T_INTR_THREAD	0x0001	/* thread is an interrupt thread */
#define	HOLDLWP		0x0002	/* hold thread's lwp */
#define	TWAIT		0x0004	/* wait to be freed by lwp_wait() */
#define	LWPEXIT		0x0008	/* LWP has exited */
#define	TPRSTOP		0x0010	/* thread is being stopped via /proc */
#define	TPROPEN		0x0020	/* thread is open via /proc */
#define	TCSTART		0x0040	/* setrun() by lwp_continue() */
#define	TXSTART		0x0080	/* setrun() by SIGCONT */
#define	TPSTART		0x0100	/* setrun() by /proc */
#define	TOMASK		0x0200	/* use lwp_sigoldmask on return from signal */
#define	TALLOCSTK	0x0400  /* thread structure allocated from stk */
#define	LWPZOMB		0x0800	/* LWP is zombied until lwp_wait() reaps it */
#define	TWAITFOR	0x20000 /* some LWP is already waiting for this LWP */

#define	TRESERVED3	0x2000	/* reserved temporarily for lockfs */
#define	TRESERVED2	0x4000	/* reserved temporarily for lockfs */
#define	TRESERVED1	0x8000	/* reserved temporarily for lockfs */
/*
 * Thread scheduler flag (t_schedflag) definitions.
 */
#define	TLOAD		0x0001	/* thread is in memory */
#define	WAKEABLE	0x0002	/* thread blocked, signals enabled */
#define	TSWAPOK		0x0008	/* thread safe to swap out */
#define	T_INHERITED	0x0080	/* thread has an inherited priority */

/* pollflags */
#define	T_INPOLL	0x01	/* lwp in poll */
#define	T_POLLTIME	0x02	/* poll timeout pending */

/* True if thread is stopped on an event of interest */
#define	ISTOPPED(t) ((t)->t_state == TS_STOPPED && !((t)->t_flag & TPSTART))

/*
 * True if thread is virtually stopped.
 * (Asleep in lwp_cv_wait() or lwp_mutex_enter() and marked to stop.)
 */
#define	VSTOPPED(t)				\
	((t)->t_state == TS_SLEEP &&		\
	(t)->t_wchan0 &&			\
	((t)->t_schedflag & WAKEABLE) &&	\
	((t)->t_flag & TPRSTOP))

/* True if thread is stopped by lwp_stop() or was created stopped */
#define	SUSPENDED(t) ((t)->t_state == TS_STOPPED && !((t)->t_flag & TCSTART))

/* True if thread possesses an inherited priority */
#define	INHERITED(t)	((t)->t_schedflag & T_INHERITED)

#define	EPRIHI(t)	((t)->t_epri > (t)->t_pri)

/* The dispatch priority of a thread */
#define	DISP_PRIO(t) (INHERITED(t) ? (t)->t_epri : (t)->t_pri)

/* The assigned priority of a thread */
#define	ASSIGNED_PRIO(t)	((t)->t_pri)

/*
 * The following data structure is used to map
 * synchronization object type numbers to the
 * synchronization object's sleep queue number
 * or the synch. object's owner function.
 */

typedef struct
{
	syncobj_t	sobj_pri;
	qobj_t		sobj_qnum;
	kthread_t *	(*sobj_owner)();
} sobj_ops_t;

/*
 * proctot(x)
 *	convert a proc pointer to a thread pointer. this only works with
 *	procs that have only one lwp.
 *
 * proctolwp(x)
 *	convert a proc pointer to a lwp pointer. this only works with
 *	procs that have only one lwp.
 *
 * ttolwp(x)
 *	convert a thread pointer to its lwp pointer.
 *
 * ttoproc(x)
 *	convert a thread pointer to its proc pointer.
 *
 * lwptot(x)
 *	convert a lwp pointer to its thread pointer.
 *
 * lwptoproc(x)
 *	convert a lwp to its proc pointer.
 */
#define	proctot(x)	((x)->p_tlist)
#define	proctolwp(x)	((x)->p_tlist->t_lwp)
#define	ttolwp(x)	((x)->t_lwp)
#define	ttoproc(x)	((x)->t_procp)
#define	lwptot(x)	((x)->lwp_thread)
#define	lwptoproc(x)	((x)->lwp_procp)

#define	t_pc		t_pcb.val[0]
#define	t_sp		t_pcb.val[1]

#define	LWPCHAN(t)	((quad *)(&((t)->t_wchan0)))

extern kthread_id_t	allthreads;	/* head of active thread list */
extern kthread_id_t	threadp();	/* inline, returns thread pointer */
#define	curthread	(threadp())	/* current thread pointer */
#define	curproc		(ttoproc(curthread))	/* current process */

extern	struct _kthread	 t0;
extern	kmutex_t	pidlock;	/* global process lock */

extern sobj_ops_t	sobj_ops[];

#define	SOBJ_PRI(stype)		sobj_ops[stype].sobj_pri
#define	SOBJ_QNUM(stype)	sobj_ops[stype].sobj_qnum
#define	SOBJ_OWNER(stype, sobj)	(*sobj_ops[stype].sobj_owner)(sobj)

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_THREAD_H */
