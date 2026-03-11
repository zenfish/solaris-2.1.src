/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ifndef _SYS_CPUVAR_H
#define	_SYS_CPUVAR_H

#pragma ident	"@(#)cpuvar.h	1.15	92/09/20 SMI"

#include <sys/thread.h>
#include <sys/sysinfo.h>	/* has cpu_stat_t definition */
#include <sys/gprof.h>
#include <sys/disp.h>

#if (defined(_KERNEL) || defined(_KMEMUSER)) && defined(_MACHDEP)
#include <sys/machcpuvar.h>
#endif

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * This struct is defined to implement tracing on MPs.
 */

#include <sys/types.h>
#include <sys/file.h>

typedef struct tracedata {
	char	*tbuf_start;		/* start of ring buffer */
	char	*tbuf_end;		/* end of ring buffer */
	char	*tbuf_wrap;		/* wrap-around threshold */
	char	*tbuf_head;		/* where data is written to */
	char	*tbuf_tail;		/* where data is flushed from */
	char	*tbuf_redzone;		/* red zone in the ring buffer */
	char	*tbuf_overflow;		/* set if red zone is entered */
	u_char	*real_event_map;	/* event enabled/used bitmap */
	u_char	*event_map;		/* either real or null event map */
	struct file *trace_file;	/* file to flush to */
	u_long	last_hrtime_lo32;	/* low 32 bits of hrtime at last TP */
	kthread_id_t	last_thread;	/* TID of thread at last TP */
	u_long	scratch[4];		/* traps-off TP register save area */
} tracedata_t;

/*
 * Per-CPU data.
 */
struct cpu {
	u_char		cpu_id;		/* CPU number */
	u_short		cpu_flags;	/* flags indicating CPU state */

	kthread_id_t	cpu_thread;	/* current thread */
	kthread_id_t	cpu_idle_thread; /* idle thread for this CPU */
	klwp_id_t	cpu_lwp;	/* current lwp (if any) */
	struct cpu_callo *cpu_callo;	/* CPU callout list */
	struct fpu	*cpu_fpu;	/* currently loaded fpu context */

	/*
	 * Scheduling variables.
	 */
	char		cpu_runrun;	/* scheduling flag - set to preempt */
	char		cpu_kprunrun;	/* force kernel preemption */
	pri_t		cpu_chosen_level; /* priority level at which cpu */
					/* was chosen for scheduling */
	kthread_id_t	cpu_dispthread;	/* thread selected for dispatch */

	/*
	 * Interrupt data.
	 */
	caddr_t		cpu_intr_stack;	/* interrupt stack */
	int		cpu_on_intr;	/* on interrupt stack */
	kthread_id_t	cpu_intr_thread; /* interrupt thread list */
	u_long		cpu_intr_actv;	/* interrupt levels active (bitmask) */
	int		cpu_base_spl;	/* priority for highest rupt active */

	/*
	 * Statistics.
	 */
	cpu_stat_t	cpu_stat;	/* per cpu statistics */

	caddr_t		cpu_caddr1;	/* per cpu CADDR1 */
	caddr_t		cpu_caddr2;	/* per cpu CADDR2 */

	struct	kern_profiling	*cpu_profiling; /* per cpu basis */
	tracedata_t	cpu_trace;	/* per cpu trace data */
#if (defined(_KERNEL) || defined(_KMEMUSER)) && defined(_MACHDEP)
	/*
	 * XXX - needs to be fixed. Structure size should not change.
	 *	 probably needs to be a pointer to an opaque structure.
	 * XXX - this is OK as long as cpu structs aren't in an array.
	 *	 A user program will either read the first part,
	 *	 which is machine-independent, or read the whole thing.
	 */
	struct machcpu 	cpu_m;		/* per architecture info */
#endif
};

/*
 * Flags in the CPU structure.
 */
#define	CPU_RUNNING	0x01		/* CPU running */
#define	CPU_READY	0x02		/* CPU ready for cross-calls */
#define	CPU_QUIESCED	0x04		/* CPU idled via uadmin() */
#define	CPU_EXISTS	0x08		/* CPU exists */
#define	CPU_ENABLE	0x10		/* CPU enabled */

/*
 * Macros for manipulating sets of CPUs.  Note that this bit field may
 * grow and change as support is added for more than 32 CPUs.
 */

#define	CPUSET(cpu)		(1 << (cpu))
#define	CPUSET_ALL		(~0)
#define	CPUSET_ALL_BUT(cpu)	(~CPUSET(cpu))

/*
 * Functions to add or remove CPUs from a set.
 */
#define	CPU_IN_SET(set, cpu)	((set) & CPUSET(cpu))
#define	CPUSET_ADD(set, cpu)	((set) |= CPUSET(cpu))
#define	CPUSET_DEL(set, cpu)	((set) &= ~CPUSET(cpu))

extern struct cpu	*cpu[];		/* indexed by CPU number */
extern int		ncpus;		/* number of CPUs present */

#define	CPU		(curthread->t_cpu)	/* Pointer to current CPU */

/*
 * Macros to update CPU statistics to be used when we know that an
 * interrupt thread that could interrupt us will not try to increment
 * the same cpu stat.  The benefit of using these routines over
 * CPU_STAT_ADD is that we only increment t_kpreempt instead of acquiring
 * a mutex.
 */
/*
 * XXX - these ignore the CPU pointer passed in.
 * XXX - change all the usage later.
 */

#define	CPU_STAT_ENTER_K(cpuptr) kpreempt_disable();

#define	CPU_STAT_EXIT_K(cpuptr) kpreempt_enable();

#define	CPU_STAT_ADD_K(cpuptr, thing, amount) \
	{	kpreempt_disable(); /* keep from switching CPUs */\
		CPU_STAT_ADDQ(CPU, thing, amount); \
		kpreempt_enable(); \
	}

/*
 * Macros to update CPU statistics
 */
#define	CPU_STAT_ENTER(cpuptr) \
	mutex_enter(&(cpuptr->cpu_stat.cpu_stat_lock))

#define	CPU_STAT_EXIT(cpuptr) \
	mutex_exit(&(cpuptr->cpu_stat.cpu_stat_lock))

#define	CPU_STAT_ADDQ(cpuptr, thing, amount) \
	cpuptr->cpu_stat.thing += amount

/*
 * NOTE:  This last macro is done this way for performance.  By defining
 *	  a local CPU pointer, we avoid 2 threadp() calls and 2 loads, and
 *	  also the problem of changing CPUs by preemption.
 *	  If preemption causes the thread to resume on another CPU, the
 *	  mutex still protects the field, and the other CPU's statistics
 *	  are updated anyway.
 *	  The macro expands to a block, so watch your syntax.
 */

#define	CPU_STAT_ADD(cpuptr, thing, amount) \
	{ struct cpu *xx___cpup; \
		xx___cpup = cpuptr; \
		CPU_STAT_ENTER(xx___cpup); \
		CPU_STAT_ADDQ(xx___cpup, thing, amount); \
		CPU_STAT_EXIT(xx___cpup); \
	}

/*
 * Macro to test thread's ability to run on the designated cpu.
 * Returns non-zero if the designated cpu is suitable.
 */
#define	cpu_affinity(tp, cp)  ((tp)->t_affinity & (1 << (cp)->cpu_id))

struct cpu_callo {
	struct cpu_callo *c_next;	/* pointer to next callout */
	int		(*c_func)();	/* pointer to function */
	int		c_arg;		/* argument */
	int		c_rv;		/* return value */
	u_char		c_done;		/* done flag */
	u_char		c_from_cpu;	/* called from CPU */
};

/*
 * CPU support routines.
 */
#if	defined(_KERNEL) && defined(__STDC__)	/* not for genassym.c */

/*
 * call_cpu() and call_cpu_soft() each call a function on another CPU.
 * The function may take one argument and return an int-sized value.
 * call_cpu() calls the function at a high interrupt priority, so the
 * function may not use mutexes or block.  call_cpu_soft() posts a low-
 * priority interrupt to the designated CPU to call the function, so
 * the function is allowed to use certain mutexes and to block.
 */
int	call_cpu(int cpun, int (*func)(), int arg);	/* call func on cpun */
int	call_cpu_soft(int cpun, int (*func)(), int arg); /* softcall cpun */
void	call_cpus(int (*func)(), int arg);
void	stop_cpus(char * msg);	 /* stop all CPUs (for panic) */
void	call_mon_enter(_VOID);
void	call_prom_exit(_VOID);

void	mp_startup_init(_VOID);	 /* initialize CPU data */
void	mbox_lock_init(_VOID);	 /* initialize cross-call locks */
void	mbox_init(int cpun);	 /* initialize cross-calls */
void	poke_cpu(int cpun);	 /* interrupt another CPU (to preempt) */
void	stop_cpus(char * msg);	 /* stop all CPUs (for panic) */

int	cpu_online(int cpun);
int	cpu_offline(int cpun);
int	cpu_status(int cpun, int *status);
int	cpu_bind(kthread_t *threadp, int cpun, int on);

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_CPUVAR_H */
