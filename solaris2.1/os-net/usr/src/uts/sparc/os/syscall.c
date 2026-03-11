
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)syscall.c	1.16	92/10/02 SMI"

#include <sys/param.h>
#include <sys/vmparam.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/signal.h>
#include <sys/stack.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/debug.h>
#include <sys/errno.h>
#include <sys/proc.h>
#include <sys/var.h>
#include <sys/inline.h>
#include <sys/syscall.h>
#include <sys/ucontext.h>
#include <sys/cpuvar.h>
#include <sys/siginfo.h>
#include <sys/trap.h>
#include <sys/sysinfo.h>
#include <sys/vtrace.h>
#include <sys/procfs.h>

/*
 * XXX - A prototype for mod_getsysname() should exist in a header.
 */

char *mod_getsysname(int);

#ifdef SYSCALLTRACE
int syscalltrace = 0;
#endif /* SYSCALLTRACE */


/*
 * Arrange for the real time profiling signal to be dispatched.
 */
void
realsigprof(sysnum, error)
	int sysnum;
	int error;
{
	register proc_t *p;
	register klwp_t *lwp;

	if (curthread->t_rprof->rp_anystate == 0)
		return;
	p = ttoproc(curthread);
	lwp = ttolwp(curthread);
	mutex_enter(&p->p_lock);
	if (sigismember(&p->p_ignore, SIGPROF) ||
	    sigismember(&curthread->t_hold, SIGPROF)) {
		mutex_exit(&p->p_lock);
		return;
	}
	lwp->lwp_siginfo.si_signo = SIGPROF;
	lwp->lwp_siginfo.si_code = PROF_SIG;
	lwp->lwp_siginfo.si_errno = error;
	hrt2ts(gethrtime(), &lwp->lwp_siginfo.si_tstamp);
	lwp->lwp_siginfo.si_syscall = sysnum;
	lwp->lwp_siginfo.si_nsysarg =
	    (sysnum > 0 && sysnum < sysentsize) ? sysent[sysnum].sy_narg : 0;
	lwp->lwp_siginfo.si_fault = lwp->lwp_lastfault;
	lwp->lwp_siginfo.si_faddr = lwp->lwp_lastfaddr;
	lwp->lwp_lastfault = 0;
	lwp->lwp_lastfaddr = NULL;
	sigtoproc(p, curthread, SIGPROF, 0);
	mutex_exit(&p->p_lock);
	ASSERT(lwp->lwp_cursig == 0);
	if (issig(FORREAL))
		psig();
	mutex_enter(&p->p_lock);
	lwp->lwp_siginfo.si_signo = 0;
	bzero((caddr_t)curthread->t_rprof, sizeof (*curthread->t_rprof));
	mutex_exit(&p->p_lock);
}

/*
 * Called to restore the lwp's register window just before
 * returning to user level (only if the registers have been
 * fetched or modified through /proc).
 */
xregrestore(register klwp_id_t lwp)
{
	/*
	 * locals+ins modified by /proc; copy them out.
	 */
	(void) copyout((caddr_t)&lwp->lwp_pcb.pcb_xregs,
	    (caddr_t)lwp->lwp_ar0[SP], sizeof (struct rwindow));
	lwp->lwp_pcb.pcb_xregstat = XREGNONE;
}

/*
 * Called from the trap handler when a system call occurs
 */
void
syscall(type, rp)
	unsigned type;			/* trap 0 or 8 */
	register struct regs *rp;
{
	register unsigned code;
	register struct sysent *callp;
	register proc_t *p = ttoproc(curthread);
	register int syst_flag;
	register int error = 0;
	register klwp_t *lwp = ttolwp(curthread);
	clock_t syst;
	rval_t rval;
	register int indir;
	register int tryloadsys;
	extern nosys();
	extern char **syscallnames;

	lwp->lwp_ru.sysc++;

	/*
	 * Make sure the thread is holding the latest credentials for the
	 * process.  The credentials in the process right now apply to this
	 * thread for the entire system call.
	 */
	if (curthread->t_cred != p->p_cred) {
		crfree(curthread->t_cred);
		curthread->t_cred = crgetcred();
	}

	/*
	 * Undo special arrangements to single-step the lwp
	 * so that a debugger will see valid register contents.
	 * Also so that the pc is valid for syncfpu().
	 * Also so that a syscall like exec() can be stepped.
	 */
	if (lwp->lwp_pcb.pcb_step != STEP_NONE)
		(void) prundostep();

	/*
	 * take any pending floating point exceptions now
	 * If floating point unit has exception to handle, let sig handler
	 * run and then reexectute the system call trap instruction afterwards.
	 * This ensures that the floating point queue is empty, since we
	 * don't have any place to store it if the system call is getcontext()
	 */
	ASSERT(lwp->lwp_ar0 == (int *)rp);
	if (rp->r_psr & PSR_EF) {
		lwp->lwp_pcb.pcb_flags &= ~FP_TRAPPED;
		syncfpu();
		if (lwp->lwp_pcb.pcb_flags & FP_TRAPPED) {
			/*
			 * Clear the trap indication--we only need it until
			 * we notice it.  If the condition persists it will
			 * be set again when fp_resume calls fp_traps.
			 */
			lwp->lwp_pcb.pcb_flags &= ~FP_TRAPPED;
			/*
			 * trap will have been called and may stop process,
			 * so do single step support for /proc
			 */
			goto out;
		}
	}

	if ((code = rp->r_g1) == 0) {	/* indirect syscall */
		code = rp->r_o0;
		indir = 1;
	} else
		indir = 0;

	/*
	 * If we're an old SunOS 4.x binary, map the old mmap
	 * call (71) to SYS_mmap
	 */
	if (code == 71 && type == T_OSYSCALL)
		code = SYS_mmap;

	TRACE_1 (TR_FAC_SYSCALL, TR_SYSCALL_START,
		"syscall_start:syscall %d", code);
	CPU_STAT_ADDQ(CPU, cpu_sysinfo.syscall, 1);
	if (lwp->lwp_prof.pr_scale) {
		syst = p->p_stime;
		syst_flag = 1;
	} else
		syst_flag = 0;

	if (code >= sysentsize) {
		callp = &sysent[0];
		tryloadsys = 0;
	} else {
		callp = &sysent[code];
		tryloadsys = 1;
	}

#ifndef BUILD_STATIC
	/*
	 * Try to autoload the system call if necessary.
	 */
	if (LOADABLE_SYSCALL(callp) && tryloadsys) {
		int loaded = 1;
		rw_enter(callp->sy_lock, RW_READER);
		while (!LOADED_SYSCALL(callp) && loaded) {
			/*
			 * Give up the lock so that the module can get
			 * a write lock when it installs itself
			 */
			rw_exit(callp->sy_lock);
			/* Returns NULL on success */
			loaded = (modload("sys", syscallnames[code]) != -1);
			rw_enter(callp->sy_lock, RW_READER);
		}
		/* we've locked either the loaded syscall or nosys */
	}
#endif
	/*
	 * From the proc(4) manual page:
	 * When entry to a system call is being traced, the traced process
	 * stops after having begun the call to the system but before the
	 * system call arguments have been fetched from the process.
	 */
	curthread->t_sysnum = code;
	if (PTOU(p)->u_systrap && prismember(&PTOU(p)->u_entrymask, code)) {
		mutex_enter(&p->p_lock);
		stop(curthread, PR_SYSENTRY, code);
		mutex_exit(&p->p_lock);
	}

	/*
	 * Fetch the syscall arguments.
	 * We must copy the arguments to lwp_arg[] rather than
	 * using the registers directly out of &rp->o0 because
	 * the registers may be reset by a debugger through /proc,
	 * and we must ensure the integrity of the system regardless.
	 * Also, we deal with the indirect system call here rather
	 * than in a function called through sysent[0] because of
	 * the amount of /proc related code to be replicated.
	 */
	if (indir) {
		register int narg;

		if ((narg = callp->sy_narg) > 5) {
			if (copyin((caddr_t)rp->r_sp + MINFRAME,
			    (caddr_t)&lwp->lwp_arg[5],
			    (u_int)((narg - 5) * sizeof (int))))
				error = EFAULT;
			narg = 5;
		}
		if (narg) {
			wcopy((int *)&lwp->lwp_ar0[O1],
			    (int *)&lwp->lwp_arg[0], (size_t)narg);
		}
	} else {
		register int narg;

		if ((narg = callp->sy_narg) > 6) {
			if (copyin((caddr_t)rp->r_sp + MINFRAME,
			    (caddr_t)&lwp->lwp_arg[6],
			    (u_int)((narg - 6) * sizeof (int))))
				error = EFAULT;
			narg = 6;
		}
		if (narg) {
			wcopy((int *)&lwp->lwp_ar0[O0],
			    (int *)&lwp->lwp_arg[0], (size_t)narg);
		}
	}
	lwp->lwp_ap = lwp->lwp_arg;
	lwp->lwp_error = 0;
	lwp->lwp_eosys = NORMALRETURN;
	rval.r_val1 = 0;
	rval.r_val2 = rp->r_o1;

	if (lwp->lwp_sysabort) {
		/*
		 * lwp_sysabort may have been set via /proc while the process
		 * was stopped on PR_SYSENTRY.  If so, abort the system call.
		 * Override any error from the copyin() of the arguments.
		 */
		lwp->lwp_sysabort = 0;
		error = EINTR;
	}

#ifdef C2_AUDIT
	if (audit_active)	/* begin auditing for this syscall */
		audit_start(type, code, error, lwp);
#endif /* C2_AUDIT */

	if (error == 0) {
#ifdef SYSCALLTRACE
		if (syscalltrace) {
			register int i;
			char *cp;
			char *sysname;

			printf("%d: ", p->p_pid);
			if (code >= sysentsize)
				printf("0x%x", code);
			else
				sysname = mod_getsysname(code);
				printf("%s[0x%x]", sysname == NULL ? "NULL" :
				    sysname, code);
			cp = "(";
			for (i = 0; i < callp->sy_narg; i++) {
				printf("%s%x", cp, lwp->lwp_ap[i]);
				cp = ", ";
			}
			if (i)
				printf(")");
			printf(" %s", PTOU(p)->u_comm);
			printf("\n");
		}
#endif /* SYSCALLTRACE */

		lwp->lwp_syscall = code;

		error = (*(callp->sy_call))(lwp->lwp_ap, &rval);
	}
#ifdef C2_AUDIT
	if (audit_active)	/* put out audit record for this syscall */
		audit_finish(type, code, error, &rval);
#endif /* C2_AUDIT */
#ifndef BUILD_STATIC
	if (LOADABLE_SYSCALL(callp) && tryloadsys)
		rw_exit(callp->sy_lock);
#endif /* BUILD_STATIC */

	if (lwp->lwp_eosys == NORMALRETURN) {
		if (error) {
			int sig;
#ifdef SYSCALLTRACE
			if (syscalltrace)
				printf("%d: error=%d\n", p->p_pid, error);
#endif /* SYSCALLTRACE */
			if (error == EINTR &&
			    (sig = lwp->lwp_cursig) != 0 &&
			    sigismember(&PTOU(p)->u_sigrestart, sig) &&
			    PTOU(p)->u_signal[sig - 1] != SIG_DFL &&
			    PTOU(p)->u_signal[sig - 1] != SIG_IGN)
				error = ERESTART;
			rp->r_o0 = error;
			rp->r_psr |= PSR_C;	/* set carry bit */
		} else {
#ifdef SYSCALLTRACE
			if (syscalltrace)
				printf("%d: r_val1=0x%x, r_val2=0x%x\n",
				    p->p_pid, rval.r_val1, rval.r_val2);
#endif /* SYSCALLTRACE */
			rp->r_psr &= ~PSR_C;	/* reset carry bit */
			rp->r_o0 = rval.r_val1;
			rp->r_o1 = rval.r_val2;
		}
		/*
		 * The default action is to redo the trap instruction.
		 * We increment the pc and npc past it for NORMALRETURN.
		 * JUSTRETURN has set up a new pc and npc already.
		 * RESTARTSYS automatically restarts by leaving pc and npc
		 * alone.
		 */
		rp->r_pc = rp->r_npc;
		rp->r_npc += 4;
	}

	/*
	 * From the proc(4) manual page:
	 * When exit from a system call is being traced, the traced process
	 * stops on completion of the system call just prior to checking for
	 * signals and returning to user level.  At this point all return
	 * values have been stored into the traced process's saved registers.
	 */
	if (PTOU(p)->u_systrap && prismember(&PTOU(p)->u_exitmask, code)) {
		mutex_enter(&p->p_lock);
		stop(curthread, PR_SYSEXIT, code);
		mutex_exit(&p->p_lock);
	}

	/*
	 * If we are the parent returning from a successful
	 * vfork, wait for the child to exec or exit.
	 * This code must be here and not in the bowels of the system
	 * so that /proc can intercept exit from vfork in a timely way.
	 */
	if (code == SYS_vfork && error == 0)
		vfwait((pid_t)rval.r_val1);
	curthread->t_sysnum = 0;

	if (syst_flag && lwp->lwp_prof.pr_scale) {
		register int ticks;
		clock_t tv = p->p_stime;

		ticks = (tv - syst) * 1000/HZ;
		if (ticks) {
			mutex_enter(&p->p_pflock);
			addupc((void(*)())rp->r_pc, &lwp->lwp_prof, ticks);
			mutex_exit(&p->p_pflock);
		}
	}

	if (ISHOLD(p))
		holdlwp();

/*
 * Fast version of issig.
 *	1. uses register pointers to lwp and proc instead of reloading them.
 *	2. uses bit-wise OR of tests, since the usual case is none of them
 *	   are true, this saves orcc's and branches.
 *	3. load the signal flags instead of using sigisempty() macro which does
 *	   a branch to convert to boolean.
 */
#define	ISSIG_FAST(t, lwp, p, why)		\
	(((lwp)->lwp_cursig |			\
	    (p)->p_sig.__sigbits[0] |		\
	    (p)->p_sig.__sigbits[1] |		\
	    (t)->t_sig.__sigbits[0] |		\
	    (t)->t_sig.__sigbits[1] |		\
	    ((t)->t_flag & TPRSTOP) |		\
	    ((p)->p_flag & (EXITLWPS|SPRSTOP))) && \
		issig(why))

	curthread->t_sigpending = 0;
	if (ISSIG_FAST(curthread, lwp, p, FORREAL))
		psig();
	if (curthread->t_rprof != NULL)
		realsigprof(code, error);

	TRACE_0 (TR_FAC_SYSCALL, TR_SYSCALL_END, "syscall_end");
out:
	astoff(curthread);
	/*
	 * At this point, curthread->t_dontswap should be zero.
	 * However, due to the coding error of calling mutex_destroy()
	 * and rw_destroy() while still holding the respective lock,
	 * curthread->t_dontswap may still be non-zero.
	 * We compensate for these errors by setting it zero here.
	 */
	curthread->t_dontswap = 0;
	/*
	 * Restore register window if a debugger modified it.
	 * Set up to perform a single-step if a debugger requested it.
	 */
	if (lwp->lwp_pcb.pcb_xregstat != XREGNONE)
		xregrestore(lwp);
	/*
	 * Set state to LWP_USER here so preempt won't give us a kernel
	 * priority if it occurs after this point.  Call CL_TRAPRET() to
	 * restore the user-level priority.
	 *
	 * It is important that no locks (other than spinlocks) be entered
	 * after this point before returning to user mode (unless lwp_state
	 * is set back to LWP_SYS).
	 *
	 * XXX Sampled times past this point are charged to the user.
	 */
	lwp->lwp_state = LWP_USER;
	CL_TRAPRET(curthread);
	if (CPU->cpu_runrun)
		preempt();
	if (lwp->lwp_pcb.pcb_step != STEP_NONE)
		prdostep();
}

/*
 * Culmination of fork(), vfork(), and lwp_create().
 * Perform the actions normally done in syscall().
 */
void
lwp_rttchk(register kthread_t *t)
{
	register proc_t	*p = ttoproc(t);
	register klwp_t  *lwp = ttolwp(t);
	register int	code = t->t_sysnum;

	ASSERT(t == curthread);

	/*
	 * Duplication of code from trap() and syscall().
	 */
	if (code != 0) {
		/*
		 * syscall() code.
		 */
		if (lwp->lwp_eosys == NORMALRETURN) {
			register struct regs *rp = (struct regs *)lwp->lwp_ar0;
			rp->r_pc = rp->r_npc;
			rp->r_npc += 4;
		}
#ifdef SYSCALLTRACE
		if (syscalltrace) {
			register struct regs *rp = (struct regs *)lwp->lwp_ar0;
			printf("%d: r_val1=0x%x, r_val2=0x%x\n",
			    p->p_pid, rp->r_o0, rp->r_o1);
		}
#endif
		if (PTOU(p)->u_systrap) {
			ASSERT(code == SYS_fork ||
			    code == SYS_vfork ||
			    code == SYS_fork1 ||
			    code == SYS_lwp_create);

			if (prismember(&PTOU(p)->u_exitmask, code)) {
				mutex_enter(&p->p_lock);
				stop(t, PR_SYSEXIT, code);
				mutex_exit(&p->p_lock);
			}
		}
		t->t_sysnum = 0;
	}

	if (ISHOLD(p))
		holdlwp();

	/*
	 * t_sigpending is set on the current thread when
	 * a signal is posted to a preempted thread.
	 */
	t->t_sigpending = 0;
	if (ISSIG(t, FORREAL))
		psig();

	/*
	 * At this point, curthread->t_dontswap should be zero.
	 * However, due to the coding error of calling mutex_destroy()
	 * and rw_destroy() while still holding the respective lock,
	 * curthread->t_dontswap may still be non-zero.
	 * We compensate for these errors by setting it zero here.
	 */
	t->t_dontswap = 0;
	astoff(t);
	/*
	 * Restore register window if a debugger modified it.
	 * Set up to perform a single-step if a debugger requested it.
	 */
	if (lwp->lwp_pcb.pcb_xregstat != XREGNONE)
		xregrestore(lwp);

	/*
	 * Set state to LWP_USER here so preempt won't give us a kernel
	 * priority if it occurs after this point.  Call CL_TRAPRET() to
	 * restore the user-level priority.
	 *
	 * It is important that no locks (other than spinlocks) be entered
	 * after this point before returning to user mode (unless lwp_state
	 * is set back to LWP_SYS).
	 *
	 * XXX Sampled times past this point are charged to the user.
	 */
	lwp->lwp_state = LWP_USER;
	CL_TRAPRET(t);
	if (CPU->cpu_runrun)
		preempt();
	if (lwp->lwp_pcb.pcb_step != STEP_NONE)
		prdostep();
}

/*
 * nonexistent system call-- signal lwp (may want to handle it)
 * flag error if lwp won't see signal immediately
 */
nosys()
{
	tsignal(curthread, SIGSYS);
	return (ENOSYS);
}
