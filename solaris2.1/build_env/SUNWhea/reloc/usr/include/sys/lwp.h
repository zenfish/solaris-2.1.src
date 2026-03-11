/*
 *	Copyright (c) 1991, Sun Microsystems, Inc.
 */

#ifndef	_SYS_LWP_H
#define	_SYS_LWP_H

#pragma ident	"@(#)lwp.h	1.19	92/09/20 SMI"

#include <sys/types.h>
#include <sys/signal.h>
#include <sys/siginfo.h>
#include <sys/pcb.h>
#include <sys/time.h>
#include <sys/msacct.h>
#include <sys/t_lock.h>
#include <sys/thread.h>
#if (defined(_KERNEL) || defined(_KMEMUSER)) && defined(_MACHDEP)
#include <sys/machparam.h>
#endif

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * The light-weight process object and the methods by which it
 * is accessed.
 */

#define	MAXSYSARGS	8	/* Maximum # of arguments passed to a syscall */

/* lwp_eosys values */
#define	NORMALRETURN	0	/* normal return; adjusts PC, registers */
#define	JUSTRETURN	1	/* just return, leave registers alone */
#define	RESTARTSYS	2	/* back up PC, restart system call */

/*
 * Resource usage, per-lwp plus per-process (sum over defunct lwps).
 */
struct lrusage {
	u_long	minflt;		/* minor page faults */
	u_long	majflt;		/* major page faults */
	u_long	nswap;		/* swaps */
	u_long	inblock;	/* input blocks */
	u_long	oublock;	/* output blocks */
	u_long	msgsnd;		/* messages sent */
	u_long	msgrcv;		/* messages received */
	u_long	nsignals;	/* signals received */
	u_long	nvcsw;		/* voluntary context switches */
	u_long	nivcsw;		/* involuntary context switches */
	u_long	sysc;		/* system calls */
	u_long	ioch;		/* chars read and written */
};

typedef struct _klwp	*klwp_id_t;

typedef struct _klwp {
	/*
	 * user-mode context
	 */
	struct pcb	lwp_pcb;		/* user regs save pcb */
	struct ucontext *lwp_oldcontext;	/* previous user context */

	/*
	 * system-call interface
	 */
	int	lwp_syscall;	/* system call number (for RFS) */
	int	*lwp_ap;	/* pointer to arglist */
	/*
	 * support for I/O
	 */
	char	lwp_error;	/* return error code */
	char	lwp_eosys;	/* special action on end of syscall */
	short	lwp_errcnt;	/* syscall error count */
	int	lwp_arg[MAXSYSARGS];	/* args to current syscall */
	int	*lwp_ar0;	/* address of user's saved R0 */
	label_t	lwp_qsav;	/* longjmp label for quits and interrupts */

	/*
	 * signal handling and debugger interface
	 */
	u_char	lwp_cursig;		/* current signal */
	u_char	lwp_curflt;		/* current fault */
	u_char	lwp_sysabort;		/* if set, abort syscall */
	u_char	lwp_asleep;		/* lwp asleep in syscall */
	stack_t lwp_sigaltstack;	/* alternate signal stack */
	struct sigqueue *lwp_curinfo;	/* siginfo for current signal */
	k_siginfo_t	lwp_siginfo;	/* siginfo for stop-on-fault */
	k_sigset_t	lwp_sigoldmask;	/* for sigsuspend */

	/*
	 * profiling. p_prlock in the proc is used in the event of multiple
	 * lwp's using the same profiling base/size.
	 */
	struct prof {			/* profile arguments */
		short	*pr_base;	/* buffer base */
		unsigned pr_size;	/* buffer size */
		unsigned pr_off;	/* pc offset */
		unsigned pr_scale;	/* pc scaling */
	} lwp_prof;

	/*
	 * Microstate accounting.  Timestamps are made at the start and the
	 * end of each microstate (see <sys/msacct.h> for state definitions)
	 * and the corresponding accounting info is updated.  The current
	 * microstate is kept in the thread struct, since there are cases
	 * when one thread must update another thread's state (a no-no
	 * for an lwp since it may be swapped/paged out).  The rest of the
	 * microstate stuff is kept here to avoid wasting space on things
	 * like kernel threads that don't have an associated lwp.
	 */
	struct mstate {
		int ms_prev;			/* previous running mstate */
		hrtime_t ms_start;		/* lwp creation time */
		hrtime_t ms_term;		/* lwp termination time */
		hrtime_t ms_state_start;	/* start time of this mstate */
		hrtime_t ms_acct[NMSTATES];	/* per mstate accounting */
	} lwp_mstate;

	/*
	 * Per-lwp resource usage.
	 */
	struct lrusage lwp_ru;

	/*
	 * Things to keep for real-time (SIGPROF) profiling.
	 */
	int	lwp_lastfault;
	caddr_t	lwp_lastfaddr;

	/*
	 * timers. Protected by lwp->procp->p_lock
	 */
	struct itimerval lwp_timer[3];

	/*
	 * used to stop/alert lwps
	 */
	char	lwp_oweupc;	/* owe a profiling tick on next AST */
	char	lwp_ast;	/* AST posted to lwp flag (no lock required) */
	char	lwp_state;	/* Running in User/Kernel mode (no lock req) */
	char	lwp_nostop;	/* Don't stop this lwp (no lock required) */
	kcondvar_t lwp_cv;
	clock_t	lwp_lbolt;

	/*
	 * Per-lwp time.
	 */
	clock_t	lwp_utime;	/* time spent at user level */
	clock_t lwp_stime;	/* time spent at system level */

	/*
	 * linkage
	 */
	struct _kthread	*lwp_thread;
	struct proc	*lwp_procp;
} klwp_t;

#if (defined(_KERNEL) || defined(_KMEMUSER)) && defined(_MACHDEP)

#define	TSTKSZ	(DEFAULTSTKSZ - sizeof (klwp_t))

/*
 * this is used when creating a lwp. this data structure should always be
 * a whole number of pages since the segment it comes from will only
 * allocate space in pages.
 */
struct lwpdata {
	char 	threadstack[TSTKSZ];	/* thread's stack area */
	klwp_t	lwp;			/* lwp */
};

#endif	/* (defined(_KERNEL) || defined(_KMEMUSER)) && defined(_MACHDEP) */

/* lwp states */
#define	LWP_USER	0x01		/* Running in user mode */
#define	LWP_SYS		0x02		/* Running in kernel mode */

#define	LWPNULL (klwp_t *)0

/* lwp create flags */
#define	LWP_DETACHED	0x00000040
#define	LWP_SUSPENDED	0x00000080

/*
 * No locking needed for AST field, but caller must be sure that the
 * thread and/or LWP will not be freed during this, and that the LWP
 * is not swapped out.
 */
#define	aston(t)		(!KT(t) ? (ttolwp(t)->lwp_ast = 1) : 0)
#define	astoff(t)		(!KT(t) ? (ttolwp(t)->lwp_ast = 0) : 0)
#define	aston_lwp(lwp)		(lwp != NULL ? (lwp->lwp_ast = 1) : 0)
#define	astoff_lwp(lwp)		(lwp != NULL ? (lwp->lwp_ast = 0) : 0)

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_LWP_H */
