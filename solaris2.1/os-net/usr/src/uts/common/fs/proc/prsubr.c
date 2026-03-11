/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)prsubr.c	1.31	92/08/28 SMI"	/* from SVr4.0 1.44 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/cmn_err.h>
#include <sys/cred.h>
#include <sys/debug.h>
#include <sys/errno.h>
#include <sys/immu.h>
#include <sys/inline.h>
#include <sys/kmem.h>
#include <sys/mman.h>
#include <sys/proc.h>
#include <sys/reg.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/uio.h>
#include <sys/var.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/session.h>
#include "sys/tblock.h"

#include <sys/psw.h>
#include <sys/pcb.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <sys/ts.h>
#include <sys/bitmap.h>
#include <sys/poll.h>

#include <sys/fault.h>
#include <sys/syscall.h>
#include <sys/procfs.h>
#include <sys/cpuvar.h>

#include <vm/as.h>
#include <vm/rm.h>
#include <vm/seg.h>
#include <sys/vmparam.h>

#include <fs/proc/prdata.h>

struct prnode prrootnode;

extern u_int timer_resolution;

kmutex_t	pr_free_lock;

void
prinit(vswp, fstype)
	register struct vfssw *vswp;
	int fstype;
{
	register int dev;

	procfstype = fstype;
	ASSERT(procfstype != 0);
	/*
	 * Associate VFS ops vector with this fstype.
	 */
	vswp->vsw_vfsops = &prvfsops;

	/*
	 * Assign a unique "device" number (used by stat(2)).
	 */
	if ((dev = getudev()) == -1) {
		cmn_err(CE_WARN, "prinit: can't get unique device number");
		dev = 0;
	}
	procdev = makedevice(dev, 0);
	prmounted = 0;
	mutex_init(&prrootnode.pr_vnode.v_lock, "procfs v_lock",
				MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&pr_free_lock, "procfs free lock",
				MUTEX_DEFAULT, DEFAULT_WT);
}

/*
 * Choose an lwp from the complete set of lwps for the process.
 * This is called for any operation applied to the process
 * file descriptor that requires an lwp to operate upon.
 *
 * The algorithm for choosing an lwp is critical for /proc semantics;
 * don't touch this code unless you know all of the implications.
 */
kthread_t *
prchoose(p)
	register proc_t *p;
{
	register kthread_t *t;
	kthread_t *t_onproc = NULL;	/* running on processor */
	kthread_t *t_run = NULL;		/* runnable, on disp queue */
	kthread_t *t_sleep = NULL;	/* sleeping */
	kthread_t *t_hold = NULL;	/* sleeping, performing hold */
	kthread_t *t_susp = NULL;	/* suspended stop */
	kthread_t *t_jstop = NULL;	/* jobcontrol stop */
	kthread_t *t_req = NULL;		/* requested stop */
	kthread_t *t_istop = NULL;	/* event-of-interest stop */

	ASSERT(MUTEX_HELD(&p->p_lock));
	ASSERT(SCHEDLOCK_HELD());

	if ((t = p->p_tlist) == NULL)
		return (t);

	do {
		switch (t->t_state) {
		default:
			cmn_err(CE_PANIC,
			    "prchoose: bad thread state %d, thread 0x%x\n",
			    t->t_state, t);

			break;
		case TS_SLEEP:
			if ((p->p_flag & HOLDLWPS) &&	/* this is filthy */
			    t->t_wchan == (caddr_t)&p->p_holdlwps &&
			    t->t_wchan0 == 0) {
				if (t_hold == NULL)
					t_hold = t;
			} else if (t->t_wchan0 &&	/* virtually stopped */
			    (t->t_schedflag & WAKEABLE) &&
			    (t->t_flag & TPRSTOP)) {
				if (t_req == NULL)
					t_req = t;
			} else {
				if (t_sleep == NULL)
					t_sleep = t;
			}
			break;
		case TS_RUN:
			if (t_run == NULL)
				t_run = t;
			break;
		case TS_ONPROC:
			if (t_onproc == NULL)
				t_onproc = t;
			break;
		case TS_ZOMB:		/* last possible choice */
			break;
		case TS_STOPPED:
			switch (t->t_whystop) {
			case PR_SUSPENDED:
				if (t_susp == NULL)
					t_susp = t;
				break;
			case PR_JOBCONTROL:
				if (t_jstop == NULL)
					t_jstop = t;
				break;
			case PR_REQUESTED:
				if (t_req == NULL)
					t_req = t;
				break;
			default:
				if (t_istop == NULL)
					t_istop = t;
				break;
			}
			break;
		}
	} while ((t = t->t_forw) != p->p_tlist);

	if (t_onproc)
		t = t_onproc;
	else if (t_run)
		t = t_run;
	else if (t_sleep)
		t = t_sleep;
	else if (t_jstop)
		t = t_jstop;
	else if (t_istop)
		t = t_istop;
	else if (t_req)
		t = t_req;
	else if (t_hold)
		t = t_hold;
	else if (t_susp)
		t = t_susp;
	else			/* TS_ZOMB */
		t = p->p_tlist;

	return (t);
}

/*
 * Wakeup anyone sleeping on the /proc vnode for the process/lwp to stop.
 * Also call pollwakeup() if any lwps are waiting in poll() for POLLPRI
 * on the /proc file descriptor.  Called from stop() when a traced
 * process stops on an event of interest.  Also called from exit()
 * and prinvalidate() to indicate POLLHUP and POLLERR respectively.
 */
void
prnotify(vp)
	register struct vnode *vp;
{
	register prnode_t *pnp = VTOP(vp);

	mutex_enter(&vp->v_lock);
	cv_broadcast(&pnp->pr_wait);
	mutex_exit(&vp->v_lock);
	if (pnp->pr_flags & PRPOLL) {
		/*
		 * We call pollwakeup() with POLLHUP to ensure that
		 * the pollers are awakened even if they are polling
		 * for nothing (i.e., waiting for the process to exit).
		 * This enables the use of the PRPOLL flag for optimization
		 * (we can turn off PRPOLL only if we know no pollers remain).
		 */
		pnp->pr_flags &= ~PRPOLL;
		pollwakeup(&pnp->pr_pollhead, POLLHUP);
	}
}

/*
 * Called from a hook in freeproc() when a traced process is removed
 * from the process table.  The proc-table pointers of all associated
 * /proc vnodes are cleared to indicate that the process has gone away.
 */
void
prfree(p)
	struct proc *p;
{
	register struct vnode *vp;
	register struct prnode *pnp;
	register kthread_t *t;

	/*
	 * Make sure a zombie proc structure doesn't
	 * disappear while /proc is examining it.
	 */
	mutex_enter(&p->p_lock);
	ASSERT(p->p_tlist == NULL);

	vp = p->p_plist;
	while (vp != NULL) {
		pnp = VTOP(vp);
		ASSERT(pnp->pr_thread == NULL);
		ASSERT(pnp->pr_proc != NULL);
		pnp->pr_proc = NULL;
		/*
		 * We can't call prnotify() here because we are holding
		 * pidlock.  We assert that there is no need to.
		 */
		mutex_enter(&vp->v_lock);
		cv_broadcast(&pnp->pr_wait);
		mutex_exit(&vp->v_lock);
		ASSERT(!(pnp->pr_flags & PRPOLL));
		ASSERT(pnp->pr_pollhead.ph_list == NULL);

		vp = pnp->pr_vnext;
		pnp->pr_vnext = NULL;
	}
	p->p_trace = NULL;
	p->p_plist = NULL;

	mutex_exit(&p->p_lock);
}

/*
 * Called from a hook in exit() when a traced process is becoming a zombie.
 */
void
prexit(p)
	register struct proc *p;
{
	ASSERT(MUTEX_HELD(&p->p_lock));

	if (p->p_trace) {
		VTOP(p->p_trace)->pr_flags |= PRZOMB;
		prnotify(p->p_trace);
	}
}

/*
 * Called when an lwp is destroyed.
 * lwps either destroy themselves or a sibling destroys them.
 * The thread pointer t is not necessarily the curthread.
 */
void
prlwpexit(t)
	kthread_t *t;
{
	register struct vnode *vp;
	register struct prnode *pnp;
	register struct proc *p = ttoproc(t);

	ASSERT(MUTEX_HELD(&p->p_lock));
	ASSERT(p == ttoproc(curthread));

	for (vp = p->p_plist; vp != NULL; vp = pnp->pr_vnext) {
		pnp = VTOP(vp);
		if (pnp->pr_thread == t)
			pnp->pr_thread = NULL;
	}
	if (t->t_trace) {
		prnotify(t->t_trace);
		t->t_trace = NULL;
	}
	if (p->p_trace)
		prnotify(p->p_trace);
}

/*
 * Called from a hook in exec() when a process starts exec().
 */
void
prexecstart()
{
	register proc_t *p = ttoproc(curthread);

	/*
	 * The SPREXEC flag blocks /proc operations for
	 * the duration of the exec().
	 */
	mutex_enter(&p->p_lock);
	p->p_flag |= SPREXEC;
	mutex_exit(&p->p_lock);
}

/*
 * Called from a hook in exec() when a process finishes exec().
 */
void
prexecend()
{
	register proc_t *p = ttoproc(curthread);
	register vnode_t *vp;

	/*
	 * Wake up anyone waiting in /proc for the process to complete exec().
	 */
	mutex_enter(&p->p_lock);
	p->p_flag &= ~SPREXEC;
	if ((vp = p->p_trace) != NULL) {
		mutex_enter(&vp->v_lock);
		cv_broadcast(&VTOP(vp)->pr_wait);
		mutex_exit(&vp->v_lock);
	}
	if ((vp = curthread->t_trace) != NULL) {
		mutex_enter(&vp->v_lock);
		cv_broadcast(&VTOP(vp)->pr_wait);
		mutex_exit(&vp->v_lock);
	}
	mutex_exit(&p->p_lock);
}

/*
 * Ensure that the underlying object file is readable.
 */
int
prisreadable(p, cr)
	register proc_t *p;
	register struct cred *cr;
{
	register struct seg *seg;
	register struct vnode *vp;
	register int error = 0;

	if ((p->p_flag & SSYS) == 0 && p->p_as && (vp = p->p_exec) != NULL)
		error = VOP_ACCESS(vp, VREAD, 0, cr);

	return (error);
}

/*
 * Called from hooks in exec-related code when a traced process
 * attempts to exec(2) a setuid/setgid program or an unreadable
 * file.  Rather than fail the exec we invalidate the associated
 * /proc vnodes so that subsequent attempts to use them will fail.
 *
 * All /proc vnodes are retained on a linked list (rooted
 * at p_plist in the process structure) until last close.
 *
 * A controlling process must re-open the /proc file in order to
 * regain control.
 */
void
prinvalidate(up)
	register struct user *up;
{
	register kthread_t *t = curthread;
	register proc_t *p = ttoproc(t);
	register struct vnode *vp;
	register struct prnode *pnp;

	mutex_enter(&p->p_lock);

	/*
	 * At this moment, there can be only one lwp in the process.
	 */
	ASSERT(p->p_tlist == t && t->t_forw == t);

	/*
	 * Invalidate any currently active /proc vnodes.
	 */
	if ((vp = p->p_trace) != NULL) {
		VTOP(vp)->pr_flags |= PRINVAL;
		p->p_trace = NULL;
		prnotify(vp);
	}
	if ((vp = t->t_trace) != NULL) {
		VTOP(vp)->pr_flags |= PRINVAL;
		t->t_trace = NULL;
		prnotify(vp);
	}

	/*
	 * If any tracing flags are in effect and any vnodes are open for
	 * writing then set the requested-stop and run-on-last-close flags.
	 * Otherwise, clear all tracing flags.
	 */
	for (vp = p->p_plist; vp != NULL; vp = pnp->pr_vnext) {
		pnp = VTOP(vp);
		if (pnp->pr_writers)	/* some writer exists */
			break;
	}

	if ((p->p_flag & SPROCTR) && vp != NULL) {
		t->t_flag |= TPRSTOP;
		p->p_flag |= SRUNLCL|SPRSTOP;
	} else {
		premptyset(&up->u_entrymask);		/* syscalls */
		premptyset(&up->u_exitmask);
		up->u_systrap = 0;
		premptyset(&p->p_sigmask);		/* signals */
		premptyset(&p->p_fltmask);		/* faults */
		t->t_flag &= ~TPRSTOP;
		p->p_flag &= ~(SRUNLCL|SPRSTOP|SKILLCL|SPROCTR|SPRFORK);
		prnostep(ttolwp(t));
	}

	mutex_exit(&p->p_lock);
}

/*
 * Acquire the controlled process's p_lock.
 * Return the process pointer if successful, else NULL.
 */
proc_t *
pr_p_lock(pnp)
	register prnode_t *pnp;
{
	register proc_t *p;

	mutex_enter(&pidlock);
	if ((p = pnp->pr_proc) == NULL) {
		mutex_exit(&pidlock);
		return (NULL);
	}
	mutex_enter(&p->p_lock);
	mutex_exit(&pidlock);
	return (p);
}

/*
 * Lock the controlled process by grabbing its p->p_lock.
 * This prevents any lwp of the process from disappearing and
 * blocks most operations that a process can perform on itself.
 * Returns 0 on success, a non-zero error number on failure.
 *
 * 'zdisp' is ZYES or ZNO to indicate whether encountering a
 * zombie process is to be considered an error.
 *
 * error returns:
 *	ENOENT: process or lwp has disappeared
 *		(or has become a zombie and zdisp == ZNO).
 *	EAGAIN: procfs vnode has become invalid.
 *	EINTR:  signal arrived while waiting for exec to complete.
 */
int
prlock(pnp, zdisp)
	register struct prnode *pnp;
	register int zdisp;
{
	register proc_t *p;
	register kthread_t *t;

again:
	/*
	 * Return ENOENT immediately if there is no process.
	 */
	if ((p = pr_p_lock(pnp)) == NULL)
		return (ENOENT);

	ASSERT(p == pnp->pr_proc && p->p_stat != 0 && p->p_stat != SIDL);

	/*
	 * Return EAGAIN if we have encountered a security violation.
	 * (The process exec'd a set-id or unreadable executable file.)
	 */
	if (pnp->pr_flags & PRINVAL) {
		mutex_exit(&p->p_lock);
		return (EAGAIN);
	}

	/*
	 * Return ENOENT if process entered zombie state
	 * and we are not interested in zombies.
	 */
	if (zdisp == ZNO &&
	    ((pnp->pr_flags & PRZOMB) || p->p_stat == SZOMB)) {
		mutex_exit(&p->p_lock);
		return (ENOENT);
	}

	/*
	 * If lwp-specific, check to see if lwp has disappeared.
	 */
	if (pnp->pr_type == PRT_LWP) {
		if ((t = pnp->pr_thread) == NULL ||
		    (zdisp == ZNO && t->t_state == TS_ZOMB)) {
			mutex_exit(&p->p_lock);
			return (ENOENT);
		}
		ASSERT(t->t_state != TS_FREE);
		ASSERT(ttoproc(t) == p);
	}

	/*
	 * If process is undergoing an exec(), wait for
	 * completion and then start all over again.
	 */
	if (p->p_flag & SPREXEC) {
		register vnode_t *vp = PTOV(pnp);

		mutex_enter(&vp->v_lock);
		mutex_exit(&p->p_lock);
		if (!cv_wait_sig(&pnp->pr_wait, &vp->v_lock)) {
			mutex_exit(&vp->v_lock);
			return (EINTR);
		}
		mutex_exit(&vp->v_lock);
		goto again;
	}

	/*
	 * We return holding p->p_lock.
	 */
	return (0);
}

/*
 * Undo prlock.
 */
void
prunlock(pnp)
	struct prnode *pnp;
{
	register proc_t *p = pnp->pr_proc;

	ASSERT(p != NULL);

	mutex_exit(&p->p_lock);
}

/*
 * Return process/lwp status.
 * The u-block is mapped in by this routine and unmapped at the end.
 */
void
prgetstatus(t, sp)
	register kthread_t *t;
	register prstatus_t *sp;
{
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	register long flags;
	register user_t *up;
	u_long restonano;
	k_sigset_t pend;

	ASSERT(MUTEX_HELD(&p->p_lock));

	up = prumap(p);
	bzero((caddr_t)sp, sizeof (*sp));
	flags = 0L;
	if (t->t_state == TS_STOPPED) {
		flags |= PR_STOPPED;
		if ((t->t_flag & TPSTART) == 0)
			flags |= PR_ISTOP;
	} else if (VSTOPPED(t)) {
		flags |= PR_STOPPED|PR_ISTOP;
	}
	if (!(flags & PR_ISTOP) &&
	    ((t->t_flag & TPRSTOP) || (p->p_flag & SPRSTOP)))
		flags |= PR_DSTOP;
	if (lwp->lwp_asleep)
		flags |= PR_ASLEEP;
	if (lwp->lwp_pcb.pcb_step != STEP_NONE)
		flags |= PR_STEP;
	if (p->p_flag & SPRFORK)
		flags |= PR_FORK;
	if (p->p_flag & SRUNLCL)
		flags |= PR_RLC;
	if (p->p_flag & SKILLCL)
		flags |= PR_KLC;
	if (p->p_flag & SPASYNC)
		flags |= PR_ASYNC;
	if (p->p_flag & STRC)
		flags |= PR_PCOMPAT;
	sp->pr_flags = flags;
	if (VSTOPPED(t)) {
		sp->pr_why   = PR_REQUESTED;
		sp->pr_what  = 0;
	} else {
		sp->pr_why   = t->t_whystop;
		sp->pr_what  = t->t_whatstop;
	}

	if (t->t_whystop == PR_FAULTED)
		bcopy((caddr_t)&lwp->lwp_siginfo,
		    (caddr_t)&sp->pr_info, sizeof (k_siginfo_t));
	else if (lwp->lwp_curinfo)
		bcopy((caddr_t)&lwp->lwp_curinfo->sq_info,
		    (caddr_t)&sp->pr_info, sizeof (k_siginfo_t));

	sp->pr_cursig  = lwp->lwp_cursig;
	prassignset(&sp->pr_sigpend, &p->p_sig);
	prassignset(&sp->pr_lwppend, &t->t_sig);
	prassignset(&sp->pr_sighold, &t->t_hold);
	sp->pr_altstack = lwp->lwp_sigaltstack;
	prgetaction(p, up, lwp->lwp_cursig, &sp->pr_action);
	sp->pr_pid   = p->p_pid;
	sp->pr_ppid  = p->p_ppid;
	sp->pr_pgrp  = p->p_pgrp;
	sp->pr_sid   = p->p_sessp->s_sid;
	restonano = 1000000000 / timer_resolution;
	sp->pr_utime.tv_sec = p->p_utime / timer_resolution;
	sp->pr_utime.tv_nsec = (p->p_utime % timer_resolution) * restonano;
	sp->pr_stime.tv_sec = p->p_stime / timer_resolution;
	sp->pr_stime.tv_nsec = (p->p_stime % timer_resolution) * restonano;
	sp->pr_cutime.tv_sec = p->p_cutime / timer_resolution;
	sp->pr_cutime.tv_nsec = (p->p_cutime % timer_resolution) * restonano;
	sp->pr_cstime.tv_sec = p->p_cstime / timer_resolution;
	sp->pr_cstime.tv_nsec = (p->p_cstime % timer_resolution) * restonano;
	bcopy(sclass[t->t_cid].cl_name, sp->pr_clname,
	    min(sizeof (sclass[0].cl_name), sizeof (sp->pr_clname)-1));
	if ((t->t_state == TS_STOPPED &&
	    (t->t_whystop == PR_SYSENTRY || t->t_whystop == PR_SYSEXIT)) ||
	    (flags & PR_ASLEEP)) {
		register int i;
		sp->pr_syscall = t->t_sysnum;
		sp->pr_nsysarg = sysent[t->t_sysnum].sy_narg;
		for (i = 0; i < PRSYSARGS && i < sp->pr_nsysarg; i++)
			sp->pr_sysarg[i] = lwp->lwp_arg[i];
	}
	sp->pr_who = t->t_tid;
	sp->pr_nlwp = p->p_lwpcnt;
	sp->pr_brkbase = p->p_brkbase;
	sp->pr_brksize = p->p_brksize;
	sp->pr_stkbase = (caddr_t)USRSTACK - p->p_stksize;
	sp->pr_stksize = p->p_stksize;
	sp->pr_oldcontext = lwp->lwp_oldcontext;
	prgetprregs(lwp, sp->pr_reg);
	prunmap(p);

	/*
	 * Fetch the current instruction, if not a system process.
	 * We don't attempt this unless the lwp is stopped.
	 */
	if ((p->p_flag & SSYS) || p->p_as == NULL)
		sp->pr_flags |= (PR_ISSYS|PR_PCINVAL);
	else if (!(flags & PR_STOPPED))
		sp->pr_flags |= PR_PCINVAL;
	else {
		if (lwp->lwp_pcb.pcb_instr == 0)
			sp->pr_flags |= PR_PCINVAL;
		else
			sp->pr_instr = lwp->lwp_pcb.pcb_instr;
	}
}

/*
 * Get the sigaction structure for the specified signal.  The u-block
 * must already have been mapped in by the caller.
 */
void
prgetaction(p, up, sig, sp)
	register proc_t *p;
	register user_t *up;
	register u_int sig;
	register struct sigaction *sp;
{
	sp->sa_handler = SIG_DFL;
	premptyset(&sp->sa_mask);
	sp->sa_flags = 0;

	if (sig > 0 && sig < NSIG) {
		sp->sa_handler = up->u_signal[sig-1];
		prassignset(&sp->sa_mask, &up->u_sigmask[sig-1]);
		if (sigismember(&up->u_sigonstack, sig))
			sp->sa_flags |= SA_ONSTACK;
		if (sigismember(&up->u_sigresethand, sig))
			sp->sa_flags |= SA_RESETHAND;
		if (sigismember(&up->u_sigrestart, sig))
			sp->sa_flags |= SA_RESTART;
		if (sigismember(&p->p_siginfo, sig))
			sp->sa_flags |= SA_SIGINFO;
		if (sigismember(&up->u_signodefer, sig))
			sp->sa_flags |= SA_NODEFER;
		switch (sig) {
		case SIGCLD:
			if (p->p_flag & SNOWAIT)
				sp->sa_flags |= SA_NOCLDWAIT;
			if ((p->p_flag & SJCTL) == 0)
				sp->sa_flags |= SA_NOCLDSTOP;
			break;
		case SIGWAITING:
			if (p->p_flag & SWAITSIG)
				sp->sa_flags |= SA_WAITSIG;
			break;
		}
	}
}

/*
 * Count the number of segments in this process's address space.
 * We always return 0 for a system process.
 */
int
prnsegs(p)
	proc_t *p;
{
	int n = 0;
	caddr_t saddr, addr, eaddr;
	register struct seg *seg, *sseg;
	register struct as *as;

	if ((p->p_flag & SSYS) == 0 && (as = p->p_as) != NULL) {
		AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
		if ((seg = sseg = as->a_segs) != NULL) {
			do {
				saddr = seg->s_base;
				eaddr = seg->s_base + seg->s_size;
				do {
					(void) as_getprot(as, saddr, &addr);
					n++;
				} while ((saddr = addr) != eaddr);
			} while ((seg = seg->s_next) != sseg);
		}
		AS_LOCK_EXIT(as, &as->a_lock);
	}

	return (n);
}

/*
 * Fill an array of structures with memory map information.  The array
 * has already been zero-filled by the caller.
 */
void
prgetmap(p, prmapp)
	proc_t *p;
	prmap_t *prmapp;
{
	register prmap_t *mp;
	register struct seg *seg, *sseg;
	register struct as *as;
	struct seg *brkseg, *stkseg;
	caddr_t saddr, addr, eaddr;
	int prot;

	mp = prmapp;

	if ((p->p_flag & SSYS) || (as = p->p_as) == NULL)
		return;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	if ((seg = sseg = as->a_segs) == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return;
	}

	/*
	 * XXX - machine dependent?
	 */
	brkseg = as_segat(as, p->p_brkbase + p->p_brksize - 1);
	if (p->p_stksize)
		stkseg = as_segat(as, (caddr_t)USRSTACK - p->p_stksize);
	else
		stkseg = NULL;

	do {
		saddr = seg->s_base;
		eaddr = seg->s_base + seg->s_size;
		do {
			prot = as_getprot(as, saddr, &addr);
			mp->pr_vaddr = saddr;
			mp->pr_size = addr - saddr;
			mp->pr_off = SEGOP_GETOFFSET(seg, saddr);
			mp->pr_mflags = 0;
			if (prot & PROT_READ)
				mp->pr_mflags |= MA_READ;
			if (prot & PROT_WRITE)
				mp->pr_mflags |= MA_WRITE;
			if (prot & PROT_EXEC)
				mp->pr_mflags |= MA_EXEC;
			if (SEGOP_GETTYPE(seg, saddr) == MAP_SHARED)
				mp->pr_mflags |= MA_SHARED;
			if (seg == brkseg)
				mp->pr_mflags |= MA_BREAK;
			else if (seg == stkseg)
				mp->pr_mflags |= MA_STACK;
			mp->pr_pagesize = PAGESIZE;
			mp++;
		} while ((saddr = addr) != eaddr);
	} while ((seg = seg->s_next) != sseg);
	AS_LOCK_EXIT(as, &as->a_lock);
}

/*
 * Return the size of the /proc page data file.
 */
long
prpdsize(as)
	register struct as *as;
{
	register struct seg *seg, *sseg;
	register caddr_t saddr, eaddr;
	caddr_t addr;
	register int npage;
	register long size;

	ASSERT(as != NULL && AS_READ_HELD(as, &as->a_lock));

	if ((seg = sseg = as->a_segs) == NULL)
		return (0);

	size = sizeof (prpageheader_t);
	do {
		saddr = seg->s_base;
		eaddr = seg->s_base + seg->s_size;
		do {
			(void) as_getprot(as, saddr, &addr);
			npage = (addr-saddr)/PAGESIZE;
			size += sizeof (prasmap_t) + round(npage);
		} while ((saddr = addr) != eaddr);
	} while ((seg = seg->s_next) != sseg);

	return (size);
}

/*
 * Read page data information.
 * The process is locked and the address space will not grow.
 */
int
prpdread(pnp, uiop)
	prnode_t *pnp;
	struct uio *uiop;
{
	proc_t *p;
	caddr_t buf;
	long size;
	register prpageheader_t * php;
	register prasmap_t * pmp;
	struct seg *seg, *sseg;
	struct as *as;
	int error;

	if ((p = pnp->pr_proc) == NULL)
		return (ENOENT);

	if ((p->p_flag & SSYS) || (as = p->p_as) == NULL)
		return (0);

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);

	size = prpdsize(as);
	if (uiop->uio_resid < size) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (E2BIG);
	}
	if ((seg = sseg = as->a_segs) == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (0);
	}
	ASSERT(size > 0);

	buf = kmem_alloc(size, KM_SLEEP);
	php = (prpageheader_t *)buf;
	pmp = (prasmap_t *)(buf + sizeof (prpageheader_t));

	hrt2ts(gethrtime(), &php->pr_tstamp);
	php->pr_nmap = 0;
	php->pr_npage = 0;
	do {
		caddr_t addr;
		register caddr_t saddr = seg->s_base;
		register caddr_t eaddr = saddr + seg->s_size;

		do {
			register u_int len;
			register int npage;
			register int prot;

			prot = as_getprot(as, saddr, &addr);
			len = addr - saddr;
			npage = len/PAGESIZE;
			ASSERT(npage > 0);
			php->pr_nmap++;
			php->pr_npage += npage;
			pmp->pr_vaddr = saddr;
			pmp->pr_npage = npage;
			pmp->pr_off = SEGOP_GETOFFSET(seg, saddr);
			pmp->pr_mflags = 0;
			if (prot & PROT_READ)
				pmp->pr_mflags |= MA_READ;
			if (prot & PROT_WRITE)
				pmp->pr_mflags |= MA_WRITE;
			if (prot & PROT_EXEC)
				pmp->pr_mflags |= MA_EXEC;
			if (SEGOP_GETTYPE(seg, saddr) == MAP_SHARED)
				pmp->pr_mflags |= MA_SHARED;
			pmp->pr_pagesize = PAGESIZE;
			hat_getstatby(as, saddr, len, pnp->pr_hatid,
			    (char *)(pmp+1), 1);
			pmp = (prasmap_t *)((caddr_t)(pmp+1) + round(npage));
		} while ((saddr = addr) != eaddr);
	} while ((seg = seg->s_next) != sseg);

	AS_LOCK_EXIT(as, &as->a_lock);

	ASSERT((caddr_t)pmp == buf+size);
	error = uiomove(buf, size, UIO_READ, uiop);
	kmem_free(buf, size);

	return (error);
}

/*
 * Return a reference to the underlying vnode (if any) associated with the
 * given segment.  For this purpose we only report regular files (not, in
 * particular, devices).
 */
/* ARGSUSED */
vnode_t *
prgetvnode(p, seg, addr)
	proc_t *p;
	struct seg *seg;
	caddr_t addr;
{
	register struct as *as = seg->s_as;
	struct vnode *vp;

	if (as != NULL) {
		AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
		if (SEGOP_GETVP(seg, addr, &vp) == 0 && vp != NULL &&
		    vp->v_type == VREG) {
			AS_LOCK_EXIT(as, &as->a_lock);
			VN_HOLD(vp);
			return (vp);
		}
		AS_LOCK_EXIT(as, &as->a_lock);
	}
	return (NULL);
}

/*
 * Return information used by ps(1).
 */
void
prgetpsinfo(p, psp)
	register proc_t *p;
	register prpsinfo_t *psp;
{
	kthread_t *t;
	register char c, state;
	user_t *up;
	u_long hztime;
	dev_t d;
	int s;

	ASSERT(MUTEX_HELD(&p->p_lock));

	bzero((caddr_t)psp, sizeof (struct prpsinfo));

	s = sched_lock();
	t = prchoose(p);
	/* kludge: map thread state enum into process state enum */
	state = (t == NULL)? TS_ZOMB :
	    VSTOPPED(t)? TS_STOPPED : t->t_state;
	sched_unlock(s);

	switch (state) {
	case TS_SLEEP:		state = SSLEEP;		break;
	case TS_RUN:		state = SRUN;		break;
	case TS_ONPROC:		state = SONPROC;	break;
	case TS_ZOMB:		state = SZOMB;		break;
	case TS_STOPPED:	state = SSTOP;		break;
	default:		state = 0;		break;
	}
	switch (state) {
	case SSLEEP:	c = 'S';	break;
	case SRUN:	c = 'R';	break;
	case SZOMB:	c = 'Z';	break;
	case SSTOP:	c = 'T';	break;
	case SIDL:	c = 'I';	break;
	case SONPROC:	c = 'O';	break;
#ifdef SXBRK
	case SXBRK:	c = 'X';	break;
#endif
	default:	c = '?';	break;
	}
	psp->pr_state = state;
	psp->pr_sname = c;
	psp->pr_zomb = (state == SZOMB);
	psp->pr_cpu = p->p_cpu;
	psp->pr_flag = p->p_flag;
	/*
	 * We don't grab p_crlock here because doing so might
	 * cause us to become wedged behind a wedged process
	 * that is holding its own p_crlock.  This is a concession
	 * to the fact that there are still bugs in the system.
	 */
	/* mutex_enter(&p->p_crlock); */
	psp->pr_uid = p->p_cred->cr_ruid;
	psp->pr_gid = p->p_cred->cr_rgid;
	/* mutex_exit(&p->p_crlock); */
	psp->pr_pid = p->p_pid;
	psp->pr_ppid = p->p_ppid;
	psp->pr_pgrp = p->p_pgrp;
	psp->pr_sid = p->p_sessp->s_sid;
	psp->pr_addr = prgetpsaddr(p);
	if (state != SZOMB && !(p->p_flag & SSYS) && p->p_as != NULL) {
		psp->pr_size = btoc(rm_assize(p->p_as));
		psp->pr_rssize = rm_asrss(p->p_as);
		psp->pr_bysize = ctob(psp->pr_size);
		psp->pr_byrssize = ctob(psp->pr_rssize);
	}
	hztime = p->p_utime + p->p_stime;
	psp->pr_time.tv_sec = hztime / timer_resolution;
	psp->pr_time.tv_nsec =
	    (hztime % timer_resolution) * (1000000000 / timer_resolution);
	hztime = p->p_cutime + p->p_cstime;
	psp->pr_ctime.tv_sec = hztime / timer_resolution;
	psp->pr_ctime.tv_nsec =
	    (hztime % timer_resolution) * (1000000000 / timer_resolution);
	if (state == SZOMB || t == NULL) {
		psp->pr_lttydev = PRNODEV;
		psp->pr_ottydev = PRNODEV;
	} else {
		up = prumap(p);
		psp->pr_wchan = t->t_wchan;
		psp->pr_pri = t->t_pri;
		bcopy(sclass[t->t_cid].cl_name, psp->pr_clname,
		    min(sizeof (sclass[0].cl_name), sizeof (psp->pr_clname)-1));
		if (strcmp(sclass[t->t_cid].cl_name, "TS") == 0) {
			psp->pr_oldpri = v.v_maxsyspri - p->p_pri;
			psp->pr_nice = ((tsproc_t *)t->t_cldata)->ts_nice;
		} else {
			psp->pr_oldpri = 0;
			psp->pr_nice = 0;
		}
		d = cttydev(p);
#ifdef sun
		{
			extern dev_t rwsconsdev, rconsdev, uconsdev;
			/*
			 * If the controlling terminal is the real
			 * or workstation console device, map to what the
			 * user thinks is the console device.
			 */
			if (d == rwsconsdev || d == rconsdev)
				d = uconsdev;
		}
#endif
		psp->pr_lttydev = (d == NODEV) ? PRNODEV : d;
		psp->pr_ottydev = cmpdev(d);
		psp->pr_start.tv_sec = up->u_start;
		psp->pr_start.tv_nsec = 0L;
		bcopy(up->u_comm, psp->pr_fname,
		    min(sizeof (up->u_comm), sizeof (psp->pr_fname)-1));
		bcopy(up->u_psargs, psp->pr_psargs,
		    min(PRARGSZ-1, PSARGSZ));
		psp->pr_syscall = t->t_sysnum;
		prunmap(p);
	}
}

/*
 * Return resource usage information.
 */
void
prgetusage(t, pup)
	register kthread_t *t;
	register prhusage_t *pup;
{
	register klwp_t *lwp = ttolwp(t);
	register hrtime_t *mstimep;
	register struct mstate *ms = &lwp->lwp_mstate;
	register int state;
	hrtime_t curtime;
	hrtime_t waitrq;

	pup->pr_lwpid	= t->t_tid;
	pup->pr_count	= 1;
	pup->pr_create	= ms->ms_start;
	pup->pr_term	= ms->ms_term;
	curtime = pup->pr_tstamp;	/* passed by caller */
	if (ms->ms_term == 0)
		pup->pr_rtime = curtime - ms->ms_start;
	else
		pup->pr_rtime = ms->ms_term - ms->ms_start;

	pup->pr_utime    = ms->ms_acct[LMS_USER];
	pup->pr_stime    = ms->ms_acct[LMS_SYSTEM];
	pup->pr_ttime    = ms->ms_acct[LMS_TRAP];
	pup->pr_tftime   = ms->ms_acct[LMS_TFAULT];
	pup->pr_dftime   = ms->ms_acct[LMS_DFAULT];
	pup->pr_kftime   = ms->ms_acct[LMS_KFAULT];
	pup->pr_ltime    = ms->ms_acct[LMS_USER_LOCK];
	pup->pr_slptime  = ms->ms_acct[LMS_SLEEP];
	pup->pr_wtime    = ms->ms_acct[LMS_WAIT_CPU];
	pup->pr_stoptime = ms->ms_acct[LMS_STOPPED];

	/*
	 * Adjust for time waiting in the dispatcher queue.
	 */
	waitrq = t->t_waitrq;	/* hopefully atomic */
	if (waitrq != 0) {
		pup->pr_wtime += curtime - waitrq;
		curtime = waitrq;
	}

	/*
	 * Adjust for time spent in current microstate.
	 */
	switch (state = t->t_mstate) {
	case LMS_SLEEP:
		/*
		 * Update the timer for the current sleep state.
		 */
		switch (state = ms->ms_prev) {
		case LMS_TFAULT:
		case LMS_DFAULT:
		case LMS_KFAULT:
		case LMS_USER_LOCK:
			break;
		default:
			state = LMS_SLEEP;
			break;
		}
		break;
	case LMS_TFAULT:
	case LMS_DFAULT:
	case LMS_KFAULT:
	case LMS_USER_LOCK:
		state = LMS_SYSTEM;
		break;
	}
	switch (state) {
	case LMS_USER:		mstimep = &pup->pr_utime;	break;
	case LMS_SYSTEM:	mstimep = &pup->pr_stime;	break;
	case LMS_TRAP:		mstimep = &pup->pr_ttime;	break;
	case LMS_TFAULT:	mstimep = &pup->pr_tftime;	break;
	case LMS_DFAULT:	mstimep = &pup->pr_dftime;	break;
	case LMS_KFAULT:	mstimep = &pup->pr_kftime;	break;
	case LMS_USER_LOCK:	mstimep = &pup->pr_ltime;	break;
	case LMS_SLEEP:		mstimep = &pup->pr_slptime;	break;
	case LMS_WAIT_CPU:	mstimep = &pup->pr_wtime;	break;
	case LMS_STOPPED:	mstimep = &pup->pr_stoptime;	break;
	default:		panic("prgetusage: unknown microstate");
	}
	*mstimep += curtime - ms->ms_state_start;

	/*
	 * Resource usage counters.
	 */
	pup->pr_minf  = lwp->lwp_ru.minflt;
	pup->pr_majf  = lwp->lwp_ru.majflt;
	pup->pr_nswap = lwp->lwp_ru.nswap;
	pup->pr_inblk = lwp->lwp_ru.inblock;
	pup->pr_oublk = lwp->lwp_ru.oublock;
	pup->pr_msnd  = lwp->lwp_ru.msgsnd;
	pup->pr_mrcv  = lwp->lwp_ru.msgrcv;
	pup->pr_sigs  = lwp->lwp_ru.nsignals;
	pup->pr_vctx  = lwp->lwp_ru.nvcsw;
	pup->pr_ictx  = lwp->lwp_ru.nivcsw;
	pup->pr_sysc  = lwp->lwp_ru.sysc;
	pup->pr_ioch  = lwp->lwp_ru.ioch;
}

/*
 * Sum resource usage information.
 */
void
praddusage(t, pup)
	register kthread_t *t;
	register prhusage_t *pup;
{
	register klwp_t *lwp = ttolwp(t);
	register hrtime_t *mstimep;
	register struct mstate *ms = &lwp->lwp_mstate;
	register int state;
	hrtime_t curtime;
	hrtime_t waitrq;

	curtime = pup->pr_tstamp;	/* passed by caller */
	if (ms->ms_term == 0)
		pup->pr_rtime += curtime - ms->ms_start;
	else
		pup->pr_rtime += ms->ms_term - ms->ms_start;
	pup->pr_utime	+= ms->ms_acct[LMS_USER];
	pup->pr_stime	+= ms->ms_acct[LMS_SYSTEM];
	pup->pr_ttime	+= ms->ms_acct[LMS_TRAP];
	pup->pr_tftime	+= ms->ms_acct[LMS_TFAULT];
	pup->pr_dftime	+= ms->ms_acct[LMS_DFAULT];
	pup->pr_kftime	+= ms->ms_acct[LMS_KFAULT];
	pup->pr_ltime	+= ms->ms_acct[LMS_USER_LOCK];
	pup->pr_slptime	+= ms->ms_acct[LMS_SLEEP];
	pup->pr_wtime	+= ms->ms_acct[LMS_WAIT_CPU];
	pup->pr_stoptime += ms->ms_acct[LMS_STOPPED];

	/*
	 * Adjust for time waiting in the dispatcher queue.
	 */
	waitrq = t->t_waitrq;	/* hopefully atomic */
	if (waitrq != 0) {
		pup->pr_wtime += curtime - waitrq;
		curtime = waitrq;
	}

	/*
	 * Adjust for time spent in current microstate.
	 */
	switch (state = t->t_mstate) {
	case LMS_SLEEP:
		/*
		 * Update the timer for the current sleep state.
		 */
		switch (state = ms->ms_prev) {
		case LMS_TFAULT:
		case LMS_DFAULT:
		case LMS_KFAULT:
		case LMS_USER_LOCK:
			break;
		default:
			state = LMS_SLEEP;
			break;
		}
		break;
	case LMS_TFAULT:
	case LMS_DFAULT:
	case LMS_KFAULT:
	case LMS_USER_LOCK:
		state = LMS_SYSTEM;
		break;
	}
	switch (state) {
	case LMS_USER:		mstimep = &pup->pr_utime;	break;
	case LMS_SYSTEM:	mstimep = &pup->pr_stime;	break;
	case LMS_TRAP:		mstimep = &pup->pr_ttime;	break;
	case LMS_TFAULT:	mstimep = &pup->pr_tftime;	break;
	case LMS_DFAULT:	mstimep = &pup->pr_dftime;	break;
	case LMS_KFAULT:	mstimep = &pup->pr_kftime;	break;
	case LMS_USER_LOCK:	mstimep = &pup->pr_ltime;	break;
	case LMS_SLEEP:		mstimep = &pup->pr_slptime;	break;
	case LMS_WAIT_CPU:	mstimep = &pup->pr_wtime;	break;
	case LMS_STOPPED:	mstimep = &pup->pr_stoptime;	break;
	default:		panic("praddusage: unknown microstate");
	}
	*mstimep += curtime - ms->ms_state_start;

	/*
	 * Resource usage counters.
	 */
	pup->pr_minf  += lwp->lwp_ru.minflt;
	pup->pr_majf  += lwp->lwp_ru.majflt;
	pup->pr_nswap += lwp->lwp_ru.nswap;
	pup->pr_inblk += lwp->lwp_ru.inblock;
	pup->pr_oublk += lwp->lwp_ru.oublock;
	pup->pr_msnd  += lwp->lwp_ru.msgsnd;
	pup->pr_mrcv  += lwp->lwp_ru.msgrcv;
	pup->pr_sigs  += lwp->lwp_ru.nsignals;
	pup->pr_vctx  += lwp->lwp_ru.nvcsw;
	pup->pr_ictx  += lwp->lwp_ru.nivcsw;
	pup->pr_sysc  += lwp->lwp_ru.sysc;
	pup->pr_ioch  += lwp->lwp_ru.ioch;
}

/*
 * Convert a prhusage_t to a prusage_t, in place.
 * This means convert each hrtime_t to a timestruc_t.
 */
void
prcvtusage(pup)
	register prhusage_t *pup;
{
	hrt2ts(pup->pr_tstamp,	(timestruc_t *)&pup->pr_tstamp);
	hrt2ts(pup->pr_create,	(timestruc_t *)&pup->pr_create);
	hrt2ts(pup->pr_term,	(timestruc_t *)&pup->pr_term);
	hrt2ts(pup->pr_rtime,	(timestruc_t *)&pup->pr_rtime);
	hrt2ts(pup->pr_utime,	(timestruc_t *)&pup->pr_utime);
	hrt2ts(pup->pr_stime,	(timestruc_t *)&pup->pr_stime);
	hrt2ts(pup->pr_ttime,	(timestruc_t *)&pup->pr_ttime);
	hrt2ts(pup->pr_tftime,	(timestruc_t *)&pup->pr_tftime);
	hrt2ts(pup->pr_dftime,	(timestruc_t *)&pup->pr_dftime);
	hrt2ts(pup->pr_kftime,	(timestruc_t *)&pup->pr_kftime);
	hrt2ts(pup->pr_ltime,	(timestruc_t *)&pup->pr_ltime);
	hrt2ts(pup->pr_slptime,	(timestruc_t *)&pup->pr_slptime);
	hrt2ts(pup->pr_wtime,	(timestruc_t *)&pup->pr_wtime);
	hrt2ts(pup->pr_stoptime, (timestruc_t *)&pup->pr_stoptime);
}

/*
 * Determine whether a set is empty.
 */
int
setisempty(sp, n)
	register u_long *sp;
	register unsigned n;
{
	while (n--)
		if (*sp++)
			return (0);
	return (1);
}
