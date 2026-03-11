/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)exit.c	1.44	92/08/28 SMI"	/* from SVr4.0 1.74 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/proc.h>
#include <sys/ucontext.h>
#include <sys/procfs.h>
#include <sys/vnode.h>
#include <sys/acct.h>
#include <sys/var.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/wait.h>
#include <sys/siginfo.h>
#include <sys/procset.h>
#include <sys/class.h>
#include <sys/file.h>
#include <sys/session.h>
#include <sys/kmem.h>
#include <sys/callo.h>
#include <sys/vtrace.h>
#include <vm/page.h>

#ifdef KPERF
int exitflg;
#endif /* KPERF */

extern void semexit();
extern void shmexit();
extern void xsdexit();
extern void hdeexit();

/*
 * convert code/data pair into old style wait status
 */

static int
wstat(code, data)
{
	register stat = (data & 0377);

	switch (code) {
		case CLD_EXITED:
			stat <<= 8;
			break;
		case CLD_DUMPED:
			stat |= WCOREFLG;
			break;
		case CLD_KILLED:
			break;
		case CLD_TRAPPED:
		case CLD_STOPPED:
			stat <<= 8;
			stat |= WSTOPFLG;
			break;
		case CLD_CONTINUED:
			stat = WCONTFLG;
			break;
		default:
			cmn_err(CE_PANIC, "wstat: bad code");
			/* NOTREACHED */
	}
	return (stat);
}

/*
 * exit system call: pass back caller's arg.
 */

struct exita {
	int	rval;
};

/* ARGSUSED */

void
rexit(uap, rvp)
	register struct exita *uap;
	rval_t *rvp;
{
	register struct proc *p = ttoproc(curthread);

	exit(CLD_EXITED, uap->rval);
}

/*
 * Release resources.
 * Enter zombie state.
 * Wake up parent and init processes,
 * and dispose of children.
 */

void
exit(why, what)
	int why;
	int what;
{
	register int rv;
	register struct proc *p = ttoproc(curthread);
	klwp_id_t lwp = ttolwp(curthread);
	register struct proc *q;
	struct ufchunk *ufp, *nufp;
	sess_t *sp;

	/*
	 * stop and discard the process's lwps except for the
	 * current one.
	 */
	exitlwps(p);

	/* untimeout the realtime timers */
	if (curthread->t_alarmid) {
		(void) untimeout(curthread->t_alarmid);
		curthread->t_alarmid = 0;
	}
	if (curthread->t_itimerid) {
		(void) untimeout(curthread->t_itimerid);
		curthread->t_itimerid = 0;
	}
	if (p->p_rprof_timerid) {
		(void) untimeout(p->p_rprof_timerid);
		p->p_rprof_timerid = 0;
	}

	mutex_enter(&p->p_lock);
	curthread->t_flag |= LWPEXIT;
#ifdef	SUN_SRC_COMPAT
	if (code == CLD_KILLED)
		u.u_acflag |= AXSIG;
#endif

	sigfillset(&p->p_ignore);
	sigemptyset(&p->p_sig);
	sigemptyset(&p->p_tlist->t_sig);
	sigemptyset(&p->p_sigmask);
	sigdelq(p, NULL, 0);
	sigdelq(p, curthread, 0);
	term_mstate(curthread);
	p->p_mterm = gethrtime();
	prlwpexit(curthread);		/* notify /proc */
	prexit(p);
	mutex_exit(&p->p_lock);

	if (p->p_exec) {
		VN_RELE(p->p_exec);
		p->p_exec = NULLVP;
	}

	closeall(1);
	if (lwp->lwp_curinfo)
		kmem_free((caddr_t)lwp->lwp_curinfo,
			sizeof (*lwp->lwp_curinfo));
	lwp->lwp_curinfo = NULL;

	mutex_enter(&pidlock);
	sp = p->p_sessp;
	if (sp->s_sidp == p->p_pidp && sp->s_vp != NULL) {
		mutex_exit(&pidlock);
		freectty(sp);
	} else
		mutex_exit(&pidlock);

	/*
	 * Don't worry about locking when using u_flist because we are the
	 * only lwp at this point.
	 */
	ufp = u.u_flist.uf_next;
	u.u_flist.uf_next = (struct ufchunk *)NULL;
	while (ufp) {
		nufp = ufp->uf_next;
		kmem_free(ufp, sizeof (struct ufchunk));
		ufp = nufp;
	}

	VN_RELE(u.u_cdir);
	/*
	 * Now that u.u_cdir is stale, reassign it a safe value in case
	 * someone looks while we sleep.  Don't hold rootdir because it
	 * would need to be released and it won't go away anyway.
	 */
	u.u_cdir = rootdir;
	if (u.u_rdir) {
		VN_RELE(u.u_rdir);
		u.u_rdir = NULLVP;
	}
	if (u.u_ttyvp)
		VN_RELE(u.u_ttyvp);

	/*
	 * Insert calls to "exitfunc" functions.
	 * XXX - perhaps these should go in a configurable table,
	 * as is done with the init functions.
	 */
	semexit();		/* IPC shared memory exit */
#ifdef XENIX_MERGE
	if (p->p_sdp)
		xsdexit();	/* XENIX shared data exit */
#endif
	rv = wstat(why, what);

#ifdef SYSACCT
	acct(rv & 0xff);
#endif

	/*
	 * Release any resources associated with C2 auditing
	 */
#ifdef C2_AUDIT
	if (audit_active) {
		/*
		 * audit exit system call
		 */
		audit_exit();
	}
#endif

	p->p_utime += p->p_cutime;
	p->p_stime += p->p_cstime;

	/*
	 * Free address space.
	 */
	relvm(p);

	mutex_enter(&pidlock);
	if ((q = p->p_orphan) != NULL) {

		register proc_t *nokp = p->p_nextofkin;

		for (;;) {
			q->p_nextofkin = nokp;
			if (q->p_nextorph == NULL)
				break;
			q = q->p_nextorph;
		}
		q->p_nextorph = nokp->p_orphan;
		nokp->p_orphan = p->p_orphan;
		p->p_orphan = NULL;
	}

	if ((q = p->p_child) != NULL) {
		register struct proc	*np;
		register struct proc	*initp = proc_init;

		pgdetach(p);

		do {
			np = q->p_sibling;
			q->p_ppid = 1;
			q->p_parent = initp;
			q->p_sibling = initp->p_child;
			initp->p_child = q;
			if (q->p_flag & STRC) {
				mutex_enter(&q->p_lock);
				sigtoproc(q, NULL, SIGKILL, 0);
				mutex_exit(&q->p_lock);
			}
			if (q->p_stat == SZOMB)
				sigcld(q);
		} while ((q = np) != NULL);

		p->p_child = NULL;
	}

#ifdef KPERF
	if (kpftraceflg)
		exitflg = 1;
#endif /* KPERF */
	TRACE_1 (TR_FAC_PROC, TR_PROC_EXIT, "proc_exit:pid %d", p->p_pid);

	mutex_enter(&p->p_lock);
	p->p_stat = SZOMB;
	p->p_flag &= ~STRC;
	p->p_tlist = NULL;
	ASSERT(p->p_lwpcnt == 1);
	p->p_lwpcnt = 0;
	p->p_wdata = what;
	p->p_wcode = (char)why;
	/*
	 * curthread's proc pointer is changed to point at p0 because
	 * curthread's original proc pointer can be freed as soon as
	 * the child sends a SIGCLD to its parent.
	 */
	curthread->t_dontswap++;	/* can't swap this thread anymore */
	ttoproc(curthread) = &p0;
	mutex_exit(&p->p_lock);
	sigcld(p);
	mutex_exit(&pidlock);
#ifdef C2_AUDIT
	if (audit_active) {
		/*
		 * free C2 audit structures
		 */
		audit_pfree(p);
	}
#endif
	thread_exit();
	/* NOTREACHED */
}

/*
 * Format siginfo structure for wait system calls.
 */

void
winfo(pp, ip, waitflag)
	register proc_t *pp;
	register k_siginfo_t *ip;
	int waitflag;
{
	ASSERT(MUTEX_HELD(&pidlock));

	struct_zero((caddr_t)ip, sizeof (k_siginfo_t));
	ip->si_signo = SIGCLD;
	ip->si_code = pp->p_wcode;
	ip->si_pid = pp->p_pid;
	ip->si_status = pp->p_wdata;
	ip->si_stime = pp->p_stime;
	ip->si_utime = pp->p_utime;

	if (waitflag) {
		pp->p_wcode = 0;
		pp->p_wdata = 0;
	}
}

/*
 * Wait system call.
 * Search for a terminated (zombie) child,
 * finally lay it to rest, and collect its status.
 * Look also for stopped children,
 * and pass back status from them.
 */

int
waitid(idtype, id, ip, options)
	idtype_t idtype;
	id_t id;
	int options;
	k_siginfo_t *ip;
{
	int found;
	int child_cpu;
	register proc_t *cp, *pp;

	if (options & ~WOPTMASK)
		return (EINVAL);

	switch (idtype) {
		case P_PID:
		case P_PGID:
			if (id < 0 || id >= MAXPID)
				return (EINVAL);
		case P_ALL:
			break;
		default:
			return (EINVAL);
	}

	pp = ttoproc(curthread);
	/*
	 * lock parent mutex so that sibling chain can be searched.
	 */
	mutex_enter(&pidlock);
	while ((cp = pp->p_child) != NULL) {

		found = 0;

		do {

			if (idtype == P_PID && id != cp->p_pid) {
				continue;
			}
			if (idtype == P_PGID && id != cp->p_pgrp) {
				continue;
			}

			found++;

			switch (cp->p_wcode) {

			case CLD_EXITED:
			case CLD_DUMPED:
			case CLD_KILLED:
				if (!(options & WEXITED))
					break;
				if (options & WNOWAIT) {
					winfo(cp, ip, 0);
					mutex_exit(&pidlock);
				    } else {
					winfo(cp, ip, 1);
					child_cpu = cp->p_cpu;
					freeproc(cp);
					mutex_exit(&pidlock);
					/*
					 * pidlock can be relased here
					 * because curthread is a thread
					 * in struct pp.
					 */
					mutex_enter(&pp->p_lock);
					pp->p_cpu += child_cpu;
					if (pp->p_cpu > 80)
						pp->p_cpu = 80;
					mutex_exit(&pp->p_lock);
				}
				return (0);

			case CLD_TRAPPED:
				if (!(options & WTRAPPED))
					break;
				winfo(cp, ip, !(options & WNOWAIT));
				mutex_exit(&pidlock);
				return (0);

			case CLD_STOPPED:
				if (!(options & WSTOPPED))
					break;
				winfo(cp, ip, !(options & WNOWAIT));
				mutex_exit(&pidlock);
				return (0);

			case CLD_CONTINUED:
				if (!(options & WCONTINUED))
					break;
				winfo(cp, ip, !(options & WNOWAIT));
				mutex_exit(&pidlock);
				return (0);
			}

			if (idtype == P_PID)
				break;

		} while ((cp = cp->p_sibling) != NULL);

		if (!found)
			break;

		if (options & WNOHANG) {
			ip->si_pid = 0;
			mutex_exit(&pidlock);
			return (0);
		}

		if (idtype == P_PID) {
			if (!cv_wait_sig(&cp->p_cv, &pidlock)) {
				mutex_exit(&pidlock);
				return (EINTR);
			}
		} else {
			if (!cv_wait_sig(&pp->p_cv, &pidlock)) {
				mutex_exit(&pidlock);
				return (EINTR);
			}
		}
	}
	mutex_exit(&pidlock);
	return (ECHILD);
}

/*
 * For implementations that don't require binary compatibility,
 * the wait system call may be made into a library call to the
 * waitid system call.
 */

struct waita {
	int *stat_loc; /* the library function copies this value from r_val2 */
};

/* ARGSUSED */

int
wait(uap, rvp)
	struct waita *uap;
	rval_t *rvp;
{
	register error;
	k_siginfo_t info;

	error =  waitid(P_ALL, (id_t)0, &info, WEXITED|WTRAPPED);
	if (error)
		return (error);
	rvp->r_val1 = info.si_pid;
	rvp->r_val2 = wstat(info.si_code, info.si_status);
	return (0);
}

struct waitida {
	idtype_t idtype;
	id_t	 id;
	siginfo_t *infop;
	int	 options;
};

/* ARGSUSED */

int
waitsys(uap, rvp)
	struct waitida *uap;
	rval_t *rvp;
{
	register error;
	k_siginfo_t info;

	error =  waitid(uap->idtype, uap->id, &info, uap->options);
	if (error)
		return (error);
	if (copyout((caddr_t)&info, (caddr_t)uap->infop, sizeof (k_siginfo_t)))
		return (EFAULT);
	return (0);
}

/*
 * Remove zombie children from the process table.
 */

void
freeproc(p)
	proc_t *p;
{
	register proc_t *q;
	int s;

	ASSERT(p->p_stat == SZOMB);
	ASSERT(p->p_tlist == NULL);
	ASSERT(MUTEX_HELD(&pidlock));

	prfree(p);	/* inform /proc */

	/*
	 * We wait until now to free the cred structure because a
	 * zombie process's credentials may be examined by /proc.
	 * No cred locking needed because there are no threads at this point.
	 */
	crfree(p->p_cred);

	if (p->p_nextofkin) {
		p->p_nextofkin->p_cutime += p->p_utime;
		p->p_nextofkin->p_cstime += p->p_stime;
	}

	if ((q = p->p_nextofkin) == NULL)
		;
	else if (q->p_orphan == p)
		q->p_orphan = p->p_nextorph;
	else {
		for (q = q->p_orphan; q; q = q->p_nextorph)
			if (q->p_nextorph == p)
				break;
		ASSERT(q && q->p_nextorph == p);
		q->p_nextorph = p->p_nextorph;
	}

	if ((q = p->p_parent) == NULL)
		;
	else if (q->p_child == p)
		q->p_child = p->p_sibling;
	else {
		for (q = q->p_child; q; q = q->p_sibling)
			if (q->p_sibling == p)
				break;
		ASSERT(q && q->p_sibling == p);
		q->p_sibling = p->p_sibling;
	}

	pid_exit(p);	/* frees pid and proc structure */
}
