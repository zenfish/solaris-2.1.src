/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)fork.c	1.34	92/09/16 SMI"	/* from SVr4.0 1.63 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/systm.h>
#include <sys/cpuvar.h>
#include <sys/map.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/errno.h>
#include <sys/time.h>
#include <sys/proc.h>
#include <sys/cmn_err.h>
#include <sys/acct.h>
#include <sys/tuneable.h>
#include <sys/class.h>
#include <sys/kmem.h>
#include <sys/session.h>
#include <sys/ucontext.h>
#include <sys/procfs.h>
#include <sys/vmsystm.h>
#include <sys/vtrace.h>
#include <sys/debug.h>
#include <vm/as.h>

#if defined(__STDC__)
int procdup(proc_t *, proc_t *, int);
void setuctxt(proc_t *, user_t *);
int cfork(char *, rval_t *, int, int);
static void fork_fail(proc_t *);
#else
int procdup();
void setuctxt();
int cfork();
static void fork_fail();
#endif

/*
 * fork system call.
 */

int
fork(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	return (cfork(uap, rvp, 0, 0));
}

/*
 * The parent is stopped until the child invokes relvm().
 */
int
vfork(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	return (cfork(uap, rvp, 1, 0));
}

/*
 * fork1 system call
 */
int
fork1(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	return (cfork(uap, rvp, 0, 1));
}

/* ARGSUSED */
static int
cfork(uap, rvp, isvfork, isfork1)
	char *uap;
	rval_t *rvp;
	int isvfork;
	int isfork1;
{
	register npcond;
	void lwp_rtt();
	proc_t *p = ttoproc(curthread);
	proc_t *cp;
	klwp_id_t lwp = ttolwp(curthread);
	klwp_id_t clwp;
	kthread_id_t t;
	int error = 0;
	int i;
	int s;

	if (!holdlwps(p)) {
		return (EINTR);
	}

	/*
	 * Disallow if
	 *	- no processes at all, or
	 *	- not super-user and too many procs owned, or
	 *	- not super-user and would take last slot.
	 * Check done in pid_assign().
	 */

	npcond = NP_FAILOK |((CRED()->cr_uid && CRED()->cr_ruid)
			? NP_NOLAST : 0);

	/*
	 * Create a child proc struct. Place a VN_HOLD on appropriate vnodes.
	 */
	if (getproc(npcond, &cp) < 0) {
		mutex_enter(&p->p_lock);
		p->p_flag &= ~HOLDLWPS;
		/* XXX: continuelwps(p); ??? */
		mutex_exit(&p->p_lock);
		return (EAGAIN);
	}

#ifdef TRACE
	trace_process_fork((u_long) (cp->p_pid), (u_long) (curproc->p_pid));
#endif	/* TRACE */
	TRACE_2 (TR_FAC_PROC, TR_PROC_FORK,
		"proc_fork:cpid %d ppid %d", cp->p_pid, curproc->p_pid);

	/*
	 * Assign an address space to child
	 */
	if (isvfork) {
		cp->p_as = p->p_as;
		cp->p_flag |= SVFORK;
	} else {
		cp->p_as = as_dup(p->p_as);
		if (cp->p_as == NULL) {
			fork_fail(cp);
			mutex_enter(&pidlock);
			ASSERT(p->p_orphan == cp);
			p->p_orphan = cp->p_nextorph;
			ASSERT(p->p_child == cp);
			p->p_child = cp->p_sibling;
			pid_exit(cp);
			mutex_exit(&pidlock);

			mutex_enter(&p->p_lock);
			p->p_flag &= ~HOLDLWPS;
			/* XXX: continuelwps(p); ??? */
			mutex_exit(&p->p_lock);
			return (EAGAIN);
		}
		/* Duplicate parent's shared memory */
		if (p->p_segacct)
			shmfork(p, cp);
	}
	/*
	 * duplicate parent's lwps.
	 * mutual exclusion is not needed because the process is in the
	 * hold state and only the current lwp is running. however, if
	 * the p_lock mutex is not held, assertion checking for lwp
	 * routines will fail.
	 */
	t = curthread;
	i = ((isfork1) ? 1 : curproc->p_lwpcnt);
	for (;;) {
		clwp = forklwp(ttolwp(t), cp);
		if (clwp == NULL) {
			if (!isvfork) {
				struct as *as;

				shmexit(cp);
				as = cp->p_as;
				cp->p_as = NULL;
				as_free(as);
			}
			fork_fail(cp);
			/*
			 * XXX: we need to clean up any lwp/threads
			 * XXX: that were created by forklwp() prior
			 * XXX: to this failure to allocate.
			 * XXX: The system runs out of free threads.
			 */
			mutex_enter(&pidlock);
			ASSERT(p->p_orphan == cp);
			p->p_orphan = cp->p_nextorph;
			ASSERT(p->p_child == cp);
			p->p_child = cp->p_sibling;
			pid_exit(cp);
			mutex_exit(&pidlock);

			mutex_enter(&p->p_lock);
			p->p_flag &= ~HOLDLWPS;
			/* XXX: continuelwps(p); ??? */
			mutex_exit(&p->p_lock);
			return (EAGAIN);
		}
		if (--i == 0)
			break;
		t = t->t_forw;
	}

	/*
	 * If the active child lwp has been marked to stop
	 * on exit from this fork, arrange for all other
	 * lwps to stop in sympathy with the active lwp.
	 */
	if (PTOU(cp)->u_systrap &&
	    prismember(&PTOU(cp)->u_exitmask, curthread->t_sysnum))
		cp->p_flag |= SPRSTOP;

	/* set return values for child */
	lwp_setrval(ttolwp(cp->p_tlist), p->p_pid, 1);

	/* set return values for parent */
	rvp->r_val1 = (int) cp->p_pid;
	rvp->r_val2 = 0;

	mutex_enter(&pidlock);
	/*
	 * Now that there are lwps and threads attached, add the new
	 * process to the process group.
	 */
	pgjoin(cp, p->p_pgidp);
	cp->p_stat = SRUN;

	/*
	 * Mutual exclusion is only needed here when assertion checking
	 * is on.
	 */
	if (isvfork) {
		CPU_STAT_ADDQ(CPU, cpu_sysinfo.sysvfork, 1);
		mutex_exit(&pidlock);
		mutex_enter(&cp->p_lock);
		continuelwps(cp);
		mutex_exit(&cp->p_lock);
	} else {
		CPU_STAT_ADDQ(CPU, cpu_sysinfo.sysfork, 1);
		mutex_exit(&pidlock);
		CL_FORKRET(curthread, cp->p_tlist);
	}

	return (0);
}

/*
 * Free allocated resources from getproc() if a fork failed.
 */
static void
fork_fail(cp)
	register struct proc *cp;
{
	closeall(0);
	sigdelq(cp, NULL, 0);

	/*
	 * single threaded, so no locking needed here
	 */
	crfree(cp->p_cred);

	VN_RELE(u.u_cdir);
	if (u.u_rdir)
		VN_RELE(u.u_rdir);
	if (u.u_ttyvp)
		VN_RELE(u.u_ttyvp);
	if (cp->p_exec)
		VN_RELE(cp->p_exec);
#ifdef C2_AUDIT
	if (audit_active)
		audit_pfree(cp);
#endif
}

extern struct as kas;
extern id_t syscid;

/*
 * fork a kernel process.
 */
newproc(pc, cid, pri)
	void (*pc)();
	id_t cid;
	int  pri;
{
	int err;
	proc_t *p;
	struct user *up;
	klwp_id_t lwp;

	if (getproc(NULL, &p) < 0)
		return (EAGAIN);
	if (cid == syscid) {
		p->p_flag |= (SSYS | SLOCK | SNOWAIT);
		p->p_exec = NULL;
		/*
		 * kernel processes do not inherit /proc tracing flags.
		 */
		sigemptyset(&p->p_sigmask);
		premptyset(&p->p_fltmask);
		up = PTOU(p);
		up->u_systrap = 0;
		premptyset(&(up->u_entrymask));
		premptyset(&(up->u_exitmask));
		p->p_as = &kas;
	} else {
		p->p_as = NULL;
	}
	if ((lwp = lwp_create(pc, NULL, 0, p, TS_STOPPED, pri,
	    curthread->t_hold, cid)) == NULL) {
		fork_fail(p);
		mutex_enter(&pidlock);
		pid_exit(p);
		mutex_exit(&pidlock);
		return (EAGAIN);
	} else {
		mutex_enter(&pidlock);
		pgjoin(p, curproc->p_pgidp);
		p->p_stat = SRUN;
		mutex_exit(&pidlock);
		mutex_enter(&p->p_lock);
		lwp_continue(lwptot(lwp));
		mutex_exit(&p->p_lock);
	}
	return (0);
}

/*
 * create a child proc struct.
 */

getproc(cond, cpp)
	int cond;
	proc_t **cpp;
{
#ifdef XENIX_MERGE
	extern int xsemfork();
	extern int xsdfork();
#endif
	proc_t *pp, *cp;
	register n;
	pid_t newpid;
	file_t *fp;
	struct user *uarea;

	mutex_enter(&pidlock);
	if ((newpid = pid_assign(cond, &cp)) == -1) {
		/* no proc table entry is available */
		mutex_exit(&pidlock);
		if (cond & NP_FAILOK) {
			return (-1);	/* out of memory or proc slot */
		} else {
			cmn_err(CE_PANIC, "newproc - no procs\n");
		}
	}

	/*
	 * Make proc entry for child process
	 */

	mutex_init(&cp->p_lock, "proc", MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&cp->p_crlock, "proc crlock", MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&cp->p_pflock, "profiling", MUTEX_DEFAULT, DEFAULT_WT);
	pp = ttoproc(curthread);
	cp->p_as = NULL;
	cp->p_lwptotal = 0;
	cp->p_lwpblocked = -1;
	cp->p_lwpcnt = 0;
	cp->p_cstime = 0;
	cp->p_stime = 0;
	cp->p_cutime = 0;
	cp->p_utime = 0;
	cp->p_uid = pp->p_uid;
	cp->p_ignore = pp->p_ignore;
	cp->p_siginfo = pp->p_siginfo;
	cp->p_stat = SIDL;
	cp->p_flag = SLOAD | (pp->p_flag & (SJCTL|SNOWAIT));
	cp->p_sessp = pp->p_sessp;
	SESS_HOLD(pp->p_sessp);
	cp->p_exec = pp->p_exec;

	cp->p_brkbase = pp->p_brkbase;
	cp->p_brksize = pp->p_brksize;
	cp->p_stksize = pp->p_stksize;
	cp->p_segacct = 0;
	cp->p_pid = newpid;
	cp->p_epid = newpid;
	cp->p_ppid = pp->p_pid;
	cp->p_cpu = 0;
	cp->p_pri = pp->p_pri;

	cp->p_mstart = gethrtime();

#ifdef ASYNCIO
	/*
	 * Initialize child process' async request count
	 */
	cp->p_aiocount = 0;
	cp->p_aiowcnt = 0;
#endif /* ASYNCIO */

	/*
	 * Link up to parent-child-sibling chain.  No need to lock
	 * in general since only a call to freeproc() (done by the
	 * same parent as newproc()) diddles with the child chain.
	 */
	cp->p_sibling = pp->p_child;
	cp->p_parent = pp;
	pp->p_child = cp;

	cp->p_nextorph = pp->p_orphan;
	cp->p_nextofkin = pp;
	pp->p_orphan = cp;
	mutex_exit(&pidlock);

	mutex_enter(&pp->p_crlock);
	crhold(cp->p_cred = pp->p_cred);
	mutex_exit(&pp->p_crlock);

	cp->p_sysid = pp->p_sysid;	/* RFS HOOK */

	/*
	 * Bump up the counts on the file structures pointed at by the
	 * parents ofile table since the child will point at them too.
	 */
	bump_fcnts(pp);

	VN_HOLD(u.u_cdir);
	if (u.u_rdir)
		VN_HOLD(u.u_rdir);
	if (u.u_ttyvp)
		VN_HOLD(u.u_ttyvp);

	/*
	 * Duplicate any audit information kept in the process table
	 */
#ifdef C2_AUDIT
	if (audit_active)	/* copy audit data to cp */
		audit_newproc(cp);
#endif

	/*
	 * copy the parent's uarea.
	 */
	uarea = PTOU(cp);
	setuctxt(cp, uarea);
	cp->p_flag |= SULOAD;
#if HIRESCLK
	uarea->u_start = hrestime.tv_sec;
#else
	uarea->u_start = time;
#endif
	uarea->u_ticks = lbolt;
	uarea->u_mem = rm_assize(pp->p_as);
	uarea->u_acflag = AFORK;
	uarea->u_lock = 0;

	/*
	 * If inherit-on-fork, copy /proc tracing flags to child.
	 */
	if ((pp->p_flag & (SPROCTR|SPRFORK)) == (SPROCTR|SPRFORK)) {
		cp->p_flag |= (SPROCTR|SPRFORK);
		cp->p_sigmask = pp->p_sigmask;
		cp->p_fltmask = pp->p_fltmask;
	} else {
		sigemptyset(&cp->p_sigmask);
		premptyset(&cp->p_fltmask);
		uarea->u_systrap = 0;
		premptyset(&uarea->u_entrymask);
		premptyset(&uarea->u_exitmask);
	}

	if (cp->p_exec)
		VN_HOLD(cp->p_exec);
	*cpp = cp;
	return (0);
}

/*
 * Setup context of child process.
 */

void
setuctxt(p, up)
	proc_t *p;		/* child proc pointer */
	register user_t *up;	/* child u-block pointer */
{
	register struct ufchunk *pufp, *cufp, *tufp;

	/*
	 * XXX This code only works if the u_flist can not shrink.
	 */

	/* Copy u-block. */
	*up = *PTOU(curproc);

	mutex_init(&up->u_flock, "u flist lock", MUTEX_DEFAULT, DEFAULT_WT);
	/*
	 * I don't need to hold u_flock because all other lwp's in the
	 * parent have been held.
	 */
	pufp = u.u_flist.uf_next;
	cufp = &up->u_flist;
	cufp->uf_next = NULL;
	while (pufp) {
		tufp = (struct ufchunk *)
			kmem_alloc(sizeof (struct ufchunk), KM_SLEEP);
		*tufp = *pufp;
		pufp = pufp->uf_next;
		tufp->uf_next = NULL;
		cufp->uf_next = tufp;
		cufp = tufp;
	}
}

/*
 * Release virtual memory.
 * In the case of vfork(), the child was given exclusive access to its
 * parent's address space. The parent is waiting for the
 * child to release its exclusive claim via relvm().
 */
void
relvm(p)
	register proc_t *p;	/* process exiting or exec'ing */
{

	ASSERT(p->p_lwpcnt == 1);

	if (p->p_flag & SVFORK) {
		register proc_t *pp;
		/*
		 * child process is either exec'ing or exit'ing.
		 * the child is now separated from the parent's address
		 * space. the parent process is made dispatchable.
		 */
		mutex_enter(&p->p_lock);
		p->p_flag &= ~SVFORK;
		pp = p->p_parent;
		/*
		 * child sizes are copied back to parent because
		 * child may have grown.
		 */
		pp->p_brkbase = p->p_brkbase;
		pp->p_brksize = p->p_brksize;
		pp->p_stksize = p->p_stksize;
		cv_signal(&p->p_cv);
		mutex_exit(&p->p_lock);
	} else {
		if (p->p_as != NULL && p->p_as != &kas) { /* 2nd cond for RFS */
			struct as *as;

			if (u.u_nshmseg) {
				shmexit(p);
				u.u_nshmseg = 0;
			}
			/*
			 * We grab p->p_lock for the benefit of /proc
			 */
			mutex_enter(&p->p_lock);
			as = p->p_as;
			p->p_as = NULL;
			mutex_exit(&p->p_lock);
			as_free(as);
		}
	}
}

/*
 * Wait for child to exec or exit.
 * Called by parent of vfork'ed process.
 */
void
vfwait(pid)
	pid_t pid;
{
	register proc_t *pp = ttoproc(curthread);
	register proc_t *cp;

	/*
	 * Wait for child to exec or exit.
	 */
	mutex_enter(&pidlock);
	cp = prfind(pid);
	mutex_exit(&pidlock);
	if (cp != NULL) {
		mutex_enter(&cp->p_lock);
		ASSERT(cp->p_parent == pp);
		while (cp->p_flag & SVFORK)
			cv_wait(&cp->p_cv, &cp->p_lock);
		mutex_exit(&cp->p_lock);
	}
	mutex_enter(&pp->p_lock);
	continuelwps(pp);
	mutex_exit(&pp->p_lock);
}
