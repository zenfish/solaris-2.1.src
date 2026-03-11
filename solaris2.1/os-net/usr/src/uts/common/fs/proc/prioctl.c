/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)prioctl.c	1.35	92/08/28 SMI"	/* SVr4.0 1.29	*/

#include <sys/types.h>
#include <sys/param.h>
#include <sys/cmn_err.h>
#include <sys/cred.h>
#include <sys/debug.h>
#include <sys/errno.h>
#include <sys/file.h>
#include <sys/immu.h>
#include <sys/inline.h>
#include <sys/kmem.h>
#include <sys/proc.h>
#include <sys/reg.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/cpuvar.h>

#include <sys/signal.h>
#include <sys/auxv.h>
#include <sys/user.h>

#include <sys/fault.h>
#include <sys/syscall.h>
#include <sys/procfs.h>

#include <vm/as.h>
#include <vm/seg.h>

#include <fs/proc/prdata.h>

STATIC	int	isprwrioctl(int);
STATIC	void	prsetrun(kthread_t *, prrun_t *);

/*
 * Control operations (lots).
 */
int
prioctl(vp, cmd, arg, flag, cr, rvalp)
	struct vnode *vp;
	int cmd;
	int arg;
	int flag;
	struct cred *cr;
	int *rvalp;
{
	caddr_t cmaddr = (caddr_t)arg;
	register proc_t *p;
	register user_t *up;
	register kthread_t *t;
	register klwp_t *lwp;
	register struct prnode *pnp = VTOP(vp);
	register int error;
	int zdisp;
	int s;

	/*
	 * For copyin()/copyout().
	 */
	union {
		caddr_t		va;
		int		signo;
		int		nice;
		u_int		lwpid;
		long		flags;
		prstatus_t	prstat;
		prrun_t		prrun;
		sigset_t	smask;
		siginfo_t	info;
		k_siginfo_t	kinfo;
		sysset_t	prmask;
		prgregset_t	regs;
		prfpregset_t	fpregs;
		prpsinfo_t	prps;
		sigset_t	holdmask;
		fltset_t	fltmask;
		prcred_t	prcred;
		prusage_t	prusage;
		prhusage_t	prhusage;
		auxv_t		auxv[NUM_AUX_VECTORS];
	} un;

	if (vp->v_type == VDIR ||
	    !(pnp->pr_type == PRT_PROC || pnp->pr_type == PRT_LWP))
		return (EINVAL);

	/*
	 * Fail ioctls which are logically "write" requests unless
	 * the user has write permission.
	 */
	if ((flag & FWRITE) == 0 && isprwrioctl(cmd))
		return (EBADF);

	/*
	 * Perform any necessary copyin() operations before
	 * locking the process.  Helps avoid deadlocks and
	 * improves performance.
	 *
	 * Also, detect invalid ioctl codes here to avoid
	 * locking a process unnnecessarily.
	 */
	error = 0;
	switch (cmd) {
	case PIOCGETPR:
	case PIOCGETU:
	case PIOCSTOP:
	case PIOCWSTOP:
	case PIOCLWPIDS:
	case PIOCGTRACE:
	case PIOCGENTRY:
	case PIOCGEXIT:
	case PIOCSRLC:
	case PIOCRRLC:
	case PIOCSFORK:
	case PIOCRFORK:
	case PIOCGREG:
	case PIOCGFPREG:
	case PIOCSTATUS:
	case PIOCLSTATUS:
	case PIOCPSINFO:
	case PIOCMAXSIG:
	case PIOCACTION:
	case PIOCGHOLD:
	case PIOCNMAP:
	case PIOCMAP:
	case PIOCGFAULT:
	case PIOCCFAULT:
	case PIOCCRED:
	case PIOCGROUPS:
	case PIOCUSAGE:
	case PIOCLUSAGE:
	case PIOCOPENPD:
	case PIOCNAUXV:
	case PIOCAUXV:
	case PIOCGWIN:
		break;

	case PIOCNWATCH:	/* no watchpoints yet */
	case PIOCGWATCH:
	case PIOCSWATCH:
	default:
		error = EINVAL;
		break;

	case PIOCOPENM:		/* open mapped object for reading */
		if (cmaddr == NULL)
			un.va = NULL;
		else if (copyin(cmaddr, (caddr_t) &un.va, sizeof (un.va)))
			error = EFAULT;
		break;

	case PIOCRUN:		/* make lwp or process runnable */
		if (cmaddr == NULL)
			un.prrun.pr_flags = 0;
		else if (copyin(cmaddr, (caddr_t) &un.prrun, sizeof (un.prrun)))
			error = EFAULT;
		break;

	case PIOCOPENLWP:	/* return /proc lwp file descriptor */
		if (copyin(cmaddr, (caddr_t) &un.lwpid, sizeof (un.lwpid)))
			error = EFAULT;
		break;

	case PIOCSTRACE:	/* set signal trace mask */
		if (copyin(cmaddr, (caddr_t) &un.smask, sizeof (un.smask)))
			error = EFAULT;
		break;

	case PIOCSSIG:		/* set current signal */
		if (cmaddr == NULL)
			un.info.si_signo = 0;
		else if (copyin(cmaddr, (caddr_t) &un.info, sizeof (un.info)))
			error = EFAULT;
		break;

	case PIOCKILL:		/* send signal */
	case PIOCUNKILL:	/* delete a signal */
		if (copyin(cmaddr, (caddr_t) &un.signo, sizeof (un.signo)))
			error = EFAULT;
		break;

	case PIOCNICE:		/* set nice priority */
		if (copyin(cmaddr, (caddr_t) &un.nice, sizeof (un.nice)))
			error = EFAULT;
		break;

	case PIOCSENTRY:	/* set syscall entry bit mask */
	case PIOCSEXIT:		/* set syscall exit bit mask */
		if (copyin(cmaddr, (caddr_t) &un.prmask, sizeof (un.prmask)))
			error = EFAULT;
		break;

	case PIOCSET:		/* set process flags */
	case PIOCRESET:		/* reset process flags */
		if (copyin(cmaddr, (caddr_t) &un.flags, sizeof (un.flags)))
			error = EFAULT;
		break;

	case PIOCSREG:		/* set general registers */
		if (copyin(cmaddr, (caddr_t) un.regs, sizeof (un.regs)))
			error = EFAULT;
		break;

	case PIOCSFPREG:	/* set floating-point registers */
		if (copyin(cmaddr, (caddr_t) &un.fpregs, sizeof (un.fpregs)))
			error = EFAULT;
		break;

	case PIOCSHOLD:		/* set signal-hold mask */
		if (copyin(cmaddr, (caddr_t) &un.holdmask,
		    sizeof (un.holdmask)))
			error = EFAULT;
		break;

	case PIOCSFAULT:	/* set mask of traced faults */
		if (copyin(cmaddr, (caddr_t) &un.fltmask, sizeof (un.fltmask)))
			error = EFAULT;
		break;
	}

	if (error)
		return (error);

	switch (cmd) {
	case PIOCPSINFO:
	case PIOCGETPR:
	case PIOCUSAGE:
	case PIOCLUSAGE:
		zdisp = ZYES;
		break;
	default:
		zdisp = ZNO;
		break;
	}

	if ((error = prlock(pnp, zdisp)) != 0)
		return (error);

	/*
	 * Choose a thread/lwp for the operation.
	 */
	p = pnp->pr_proc;
	ASSERT(p != NULL);
	if (zdisp == ZNO && cmd != PIOCSTOP && cmd != PIOCWSTOP) {
		if (pnp->pr_type == PRT_LWP && cmd != PIOCLSTATUS) {
			t = pnp->pr_thread;
			ASSERT(vp == t->t_trace);
		} else {
			s = sched_lock();
			t = prchoose(p);
			sched_unlock(s);
			ASSERT(vp == p->p_trace);
		}
		ASSERT(t != NULL);
		lwp = ttolwp(t);
	}

	error = 0;
	switch (cmd) {

	case PIOCNWATCH:	/* no watchpoints yet */
	case PIOCGWATCH:
	case PIOCSWATCH:
	default:
		prunlock(pnp);
		error = EINVAL;
		break;

	case PIOCGETPR:		/* read struct proc */
	{
		proc_t *prp = (proc_t *)kmem_alloc(sizeof (proc_t), KM_SLEEP);

		*prp = *p;
		prunlock(pnp);
		if (copyout((caddr_t) prp, cmaddr, sizeof (proc_t)))
			error = EFAULT;
		kmem_free((caddr_t) prp, sizeof (proc_t));
		break;
	}

	case PIOCGETU:		/* read u-area */
	{
		user_t *userp = (user_t *)kmem_alloc(sizeof (user_t), KM_SLEEP);

		up = prumap(p);
		*userp = *up;
		prunmap(p);
		prunlock(pnp);
		if (copyout((caddr_t) userp, cmaddr, sizeof (user_t)))
			error = EFAULT;
		kmem_free((caddr_t) userp, sizeof (user_t));
		break;
	}

	case PIOCOPENM:		/* open mapped object for reading */
	{
		register struct seg *seg;
		int n;
		struct vnode *xvp;

		/*
		 * By fiat, a system process has no address space.
		 */
		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else if (cmaddr) {
			struct as *as = p->p_as;

			AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
			seg = as_segat(as, un.va);
			AS_LOCK_EXIT(as, &as->a_lock);
			if (seg == NULL ||
			    (xvp = prgetvnode(p, seg, un.va)) == NULL)
				error = EINVAL;
		} else if ((xvp = p->p_exec) == NULL)
			error = EINVAL;
		else
			VN_HOLD(xvp);
		if (error == 0) {
			if ((error = VOP_ACCESS(xvp, VREAD, 0, cr)) == 0)
				error = fassign(&xvp, FREAD, &n);
			if (error) {
				VN_RELE(xvp);
			} else {
				*rvalp = n;
			}
		}
		prunlock(pnp);
		break;
	}

	case PIOCSTOP:		/* stop process or lwp from running */
	case PIOCWSTOP:		/* wait for process or lwp to stop */

		s = sched_lock();

		if (pnp->pr_type == PRT_LWP)
			t = pnp->pr_thread;
		else
			t = p->p_tlist;
		ASSERT(t != NULL);

		/*
		 * Can't apply to a system process.
		 */
		if ((p->p_flag & SSYS) || p->p_as == NULL) {
			sched_unlock(s);
			prunlock(pnp);
			error = EBUSY;
			break;
		}

		if (cmd == PIOCSTOP) {
			/*
			 * If already stopped, do nothing; otherwise flag
			 * it to be stopped the next time it tries to run.
			 * If sleeping at interruptible priority, set it
			 * running so it will stop within sleep().
			 *
			 * Take care to cooperate with jobcontrol: if an lwp
			 * is stopped due to the default action of a jobcontrol
			 * stop signal, flag it to be stopped the next time it
			 * starts due to a SIGCONT signal.  We sleep below,
			 * in PIOCWSTOP, for the lwp to stop again.
			 */
			do {
				if (!ISTOPPED(t)) {
					if (pnp->pr_type == PRT_LWP)
						t->t_flag |= TPRSTOP;
					else
						p->p_flag |= SPRSTOP;
					t->t_sigpending = 1; /* XXX: aston(t) */
				}
				if (t->t_state == TS_SLEEP &&
				    (t->t_schedflag & WAKEABLE)) {
					if (t->t_wchan0)
						t->t_flag |= TPRSTOP;
					else
						setrun_locked(t);
				}
#ifdef MP
				/*
				 * force the thread into the kernel
				 * if it is not already there.
				 */
				if (t->t_state == TS_ONPROC &&
				    t->t_cpu != CPU)
					poke_cpu(t->t_cpu->cpu_id);
#endif /* MP */
				if (pnp->pr_type == PRT_LWP)
					break;
			} while ((t = t->t_forw) != p->p_tlist);
		}

		/*
		 * Sleep until the lwp stops, but cooperate with
		 * jobcontrol:  Don't wake up if the lwp is stopped
		 * due to the default action of a jobcontrol stop signal.
		 * If this is the process file descriptor, sleep
		 * until all of the process's lwps stop.
		 */
		if (pnp->pr_type == PRT_LWP) {	/* lwp file descriptor */
			while (!ISTOPPED(t) && !VSTOPPED(t)) {
				sched_unlock(s);
				ASSERT(vp == t->t_trace);
				mutex_enter(&vp->v_lock);
				prunlock(pnp);
				if (!cv_wait_sig(&pnp->pr_wait, &vp->v_lock)) {
					mutex_exit(&vp->v_lock);
					return (EINTR);
				}
				mutex_exit(&vp->v_lock);
				if ((error = prlock(pnp, ZNO)) != 0)
					return (error);
				ASSERT(p == pnp->pr_proc);
				ASSERT(t == pnp->pr_thread);
				s = sched_lock();
			}
		} else {			/* process file descriptor */
			t = prchoose(p);
			ASSERT(t != NULL);
			while (!ISTOPPED(t) && !VSTOPPED(t) && !SUSPENDED(t)) {
				sched_unlock(s);
				ASSERT(vp == p->p_trace);
				mutex_enter(&vp->v_lock);
				prunlock(pnp);
				if (!cv_wait_sig(&pnp->pr_wait, &vp->v_lock)) {
					mutex_exit(&vp->v_lock);
					return (EINTR);
				}
				mutex_exit(&vp->v_lock);
				if ((error = prlock(pnp, ZNO)) != 0)
					return (error);
				ASSERT(p == pnp->pr_proc);
				s = sched_lock();
				t = prchoose(p);
				ASSERT(t != NULL);
			}
		}

		sched_unlock(s);

		if (cmaddr) {
			/*
			 * Return process/lwp status information.
			 */
			prgetstatus(t, &un.prstat);
			prunlock(pnp);
			if (copyout((caddr_t) &un.prstat, cmaddr,
			    sizeof (un.prstat)))
				error = EFAULT;
		} else {
			prunlock(pnp);
		}
		break;

	case PIOCRUN:		/* make lwp or process runnable */
	{
		register long flags = un.prrun.pr_flags;

		if (!ISTOPPED(t) && !VSTOPPED(t)) {
			prunlock(pnp);
			error = EBUSY;
			break;
		}

		if (flags)
			prsetrun(t, &un.prrun);
		s = sched_lock();
		if (pnp->pr_type == PRT_LWP || (flags & (PRSTEP|PRSTOP))) {
			if (ISTOPPED(t)) {
				t->t_flag |= TPSTART;
				setrun_locked(t);
			} else if (flags & PRSABORT) {
				t->t_flag &= ~TPRSTOP;
				setrun_locked(t);
			} else if (!(flags & PRSTOP)) {
				t->t_flag &= ~TPRSTOP;
			}
		} else {
			if (ISTOPPED(t)) {
				t->t_whystop = PR_REQUESTED;
				t->t_whatstop = 0;
				t = prchoose(p);
				ASSERT(ISTOPPED(t) || VSTOPPED(t));
				if (VSTOPPED(t) || t->t_whystop == PR_REQUESTED)
					allsetrun(p);
			} else {
				if (flags & PRSABORT) {
					t->t_flag &= ~TPRSTOP;
					setrun_locked(t);
				}
				allsetrun(p);
			}
		}
		sched_unlock(s);
		prunlock(pnp);
		break;
	}

	case PIOCLWPIDS:	/* get array of lwp identifiers */
	{
		int nlwp;
		int Nlwp;
		id_t *idp;
		id_t *Bidp;

		Nlwp = nlwp = p->p_lwpcnt;
		idp = (id_t *)kmem_alloc((Nlwp+1) * sizeof (id_t), KM_SLEEP);
		Bidp = idp;
		if ((t = p->p_tlist) != NULL) {
			do {
				if (t->t_flag & LWPEXIT)
					continue;
				ASSERT(nlwp > 0);
				--nlwp;
				*idp++ = t->t_tid;
			} while ((t = t->t_forw) != p->p_tlist);
		}
		*idp = 0;
		ASSERT(nlwp == 0);
		prunlock(pnp);
		if (copyout((caddr_t) Bidp, cmaddr, (Nlwp+1) * sizeof (id_t)))
			error = EFAULT;
		kmem_free((caddr_t) Bidp, (Nlwp+1) * sizeof (id_t));
		break;
	}

	case PIOCOPENLWP:	/* return /proc lwp file descriptor */
	{
		int n;
		vnode_t *xvp;

		if ((xvp = prlwpnode(p, un.lwpid)) == NULL)
			error = ENOENT;
		else if (error = fassign(&xvp, flag & (FREAD|FWRITE), &n)) {
			prunlock(pnp);
			VN_RELE(xvp);
			break;
		} else
			*rvalp = n;

		prunlock(pnp);
		break;
	}

	case PIOCOPENPD:	/* return /proc page data file descriptor */
	{
		int n;
		vnode_t *xvp;

		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else if ((xvp = prpdnode(p)) == NULL)
			error = ENOMEM;
		else if (error = fassign(&xvp, FREAD, &n)) {
			prunlock(pnp);
			VN_RELE(xvp);
			break;
		} else
			*rvalp = n;

		prunlock(pnp);
		break;
	}

	case PIOCGTRACE:	/* get signal trace mask */
		prassignset(&un.smask, &p->p_sigmask);
		prunlock(pnp);
		if (copyout((caddr_t) &un.smask, cmaddr, sizeof (un.smask)))
			error = EFAULT;
		break;

	case PIOCSTRACE:	/* set signal trace mask */
		prdelset(&un.smask, SIGKILL);
		prassignset(&p->p_sigmask, &un.smask);
		if (!sigisempty(&p->p_sigmask))
			p->p_flag |= SPROCTR;
		else if (prisempty(&p->p_fltmask)) {
			up = prumap(p);
			if (up->u_systrap == 0)
				p->p_flag &= ~SPROCTR;
			prunmap(p);
		}
		prunlock(pnp);
		break;

	case PIOCSSIG:		/* set current signal */
		if (un.info.si_signo < 0 || un.info.si_signo >= NSIG)
			/* Zero allowed here */
			error = EINVAL;
		else if (lwp->lwp_cursig == SIGKILL)
			/* "can't happen", but just in case */
			error = EBUSY;
		else if ((lwp->lwp_cursig = (u_char) un.info.si_signo) == 0) {
			/*
			 * Discard current siginfo_t, if any.
			 */
			if (lwp->lwp_curinfo) {
				kmem_free((caddr_t)lwp->lwp_curinfo,
				    sizeof (*lwp->lwp_curinfo));
				lwp->lwp_curinfo = NULL;
			}
		} else {
			/*
			 * If no current siginfo_t, allocate one.
			 */
			if (lwp->lwp_curinfo == NULL)
				lwp->lwp_curinfo = (sigqueue_t *)
				    kmem_alloc(sizeof (sigqueue_t), KM_SLEEP);
			/*
			 * Copy contents of info to current siginfo_t.
			 */
			bcopy((caddr_t)&un.info,
			    (caddr_t)&lwp->lwp_curinfo->sq_info,
			    sizeof (lwp->lwp_curinfo->sq_info));

			s = sched_lock();
			if (t->t_state == TS_SLEEP &&
			    (t->t_schedflag & WAKEABLE)) {
				/* Set signalled sleeping lwp running */
				setrun_locked(t);
			} else if (t->t_state == TS_STOPPED &&
			    lwp->lwp_cursig == SIGKILL) {
				/* If SIGKILL, set stopped lwp running */
				t->t_flag |= TXSTART|TPSTART;
				setrun_locked(t);
			}
			sched_unlock(s);
		}
		prunlock(pnp);
		break;

	case PIOCKILL:		/* send signal */
	{
		register int sig = un.signo;

		if (sig <= 0 || sig >= NSIG)
			error = EINVAL;
		else {
			bzero((caddr_t)&un.kinfo, sizeof (un.kinfo));
			un.kinfo.si_signo = sig;
			un.kinfo.si_code = SI_USER;
			un.kinfo.si_pid = ttoproc(curthread)->p_pid;
			un.kinfo.si_uid = cr->cr_ruid;
			sigaddq(p, (pnp->pr_type == PRT_LWP)? t : NULL,
			    &un.kinfo, KM_SLEEP);
		}
		prunlock(pnp);
		break;
	}

	case PIOCUNKILL:	/* delete a signal */
	{
		sigqueue_t *infop = NULL;

		if (un.signo <= 0 || un.signo >= NSIG || un.signo == SIGKILL)
			error = EINVAL;
		else {
			if (pnp->pr_type == PRT_LWP) {
				prdelset(&t->t_sig, un.signo);
				sigdeq(p, t, un.signo, &infop);
			} else {
				prdelset(&p->p_sig, un.signo);
				sigdeq(p, NULL, un.signo, &infop);
			}
			if (infop)
				kmem_free((caddr_t)infop, sizeof (*infop));
		}
		prunlock(pnp);
		break;
	}

	case PIOCNICE:		/* set nice priority */
	{
		int err;

		t = p->p_tlist;
		do {
			if (t->t_flag & LWPEXIT)
				continue;
			err = donice(t, cr, un.nice, (int *)NULL);
			if (error == 0)
				error = err;
		} while ((t = t->t_forw) != p->p_tlist);
		prunlock(pnp);
		break;
	}

	case PIOCGENTRY:	/* get syscall entry bit mask */
	case PIOCGEXIT:		/* get syscall exit bit mask */
		up = prumap(p);
		if (cmd == PIOCGENTRY) {
			prassignset(&un.prmask, &up->u_entrymask);
		} else {
			prassignset(&un.prmask, &up->u_exitmask);
		}
		prunmap(p);
		prunlock(pnp);
		if (copyout((caddr_t)&un.prmask, cmaddr, sizeof (un.prmask)))
			error = EFAULT;
		break;

	case PIOCSENTRY:	/* set syscall entry bit mask */
	case PIOCSEXIT:		/* set syscall exit bit mask */
		up = prumap(p);
		if (cmd == PIOCSENTRY) {
			prassignset(&up->u_entrymask, &un.prmask);
		} else {
			prassignset(&up->u_exitmask, &un.prmask);
		}
		if (!prisempty(&up->u_entrymask) ||
		    !prisempty(&up->u_exitmask)) {
			up->u_systrap = 1;
			p->p_flag |= SPROCTR;
		} else {
			up->u_systrap = 0;
			if (sigisempty(&p->p_sigmask) &&
			    prisempty(&p->p_fltmask))
				p->p_flag &= ~SPROCTR;
		}
		prunmap(p);
		prunlock(pnp);
		break;

	case PIOCSRLC:		/* obsolete: set running on last /proc close */
		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else
			p->p_flag |= SRUNLCL;
		prunlock(pnp);
		break;

	case PIOCRRLC:		/* obsolete: reset run-on-last-close flag */
		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else
			p->p_flag &= ~SRUNLCL;
		prunlock(pnp);
		break;

	case PIOCSFORK:		/* obsolete: set inherit-on-fork flag */
		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else
			p->p_flag |= SPRFORK;
		prunlock(pnp);
		break;

	case PIOCRFORK:		/* obsolete: reset inherit-on-fork flag */
		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else
			p->p_flag &= ~SPRFORK;
		prunlock(pnp);
		break;

	case PIOCSET:		/* set process flags */
	case PIOCRESET:		/* reset process flags */
	{
		register long flags = un.flags;

		if ((p->p_flag & SSYS) || p->p_as == NULL)
			error = EINVAL;
		else if (flags & ~(PR_FORK|PR_RLC|PR_KLC|PR_ASYNC|PR_PCOMPAT))
			error = EINVAL;
		else if (cmd == PIOCSET) {
			if (flags & PR_FORK)
				p->p_flag |= SPRFORK;
			if (flags & PR_RLC)
				p->p_flag |= SRUNLCL;
			if (flags & PR_KLC)
				p->p_flag |= SKILLCL;
			if (flags & PR_ASYNC)
				p->p_flag |= SPASYNC;
			if (flags & PR_PCOMPAT) {
				p->p_flag |= STRC;
				/* ptraced process must die if parent dead */
				if (p->p_ppid == 1)
					sigtoproc(p, NULL, SIGKILL, 0);
			}
		} else {
			if (flags & PR_FORK)
				p->p_flag &= ~SPRFORK;
			if (flags & PR_RLC)
				p->p_flag &= ~SRUNLCL;
			if (flags & PR_KLC)
				p->p_flag &= ~SKILLCL;
			if (flags & PR_ASYNC)
				p->p_flag &= ~SPASYNC;
			if (flags & PR_PCOMPAT)
				p->p_flag &= ~STRC;
		}
		prunlock(pnp);
		break;
	}

	case PIOCGREG:		/* get general registers */
		prgetprregs(lwp, un.regs);
		prunlock(pnp);
		if (copyout((caddr_t) un.regs, cmaddr, sizeof (prgregset_t)))
			error = EFAULT;
		break;

	case PIOCSREG:		/* set general registers */
		if (!ISTOPPED(t) && !VSTOPPED(t))
			error = EBUSY;
		else
			prsetprregs(lwp, un.regs);
		prunlock(pnp);
		break;

	case PIOCGFPREG:	/* get floating-point registers */
		if (prhasfp()) {
			prgetprfpregs(lwp, &un.fpregs);
			prunlock(pnp);
			if (copyout((caddr_t) &un.fpregs, cmaddr,
			    sizeof (un.fpregs)))
				error = EFAULT;
		} else {
			prunlock(pnp);
			error = EINVAL;	/* No FP support */
		}
		break;

	case PIOCSFPREG:	/* set floating-point registers */
		if (!ISTOPPED(t) && !VSTOPPED(t))
			error = EBUSY;
		else if (!prhasfp())
			error = EINVAL;	/* No FP support */
		else
			prsetprfpregs(lwp, &un.fpregs);
		prunlock(pnp);
		break;

	case PIOCSTATUS:	/* get process/lwp status */
		prgetstatus(t, &un.prstat);
		prunlock(pnp);
		if (copyout((caddr_t) &un.prstat, cmaddr, sizeof (un.prstat)))
			error = EFAULT;
		break;

	case PIOCLSTATUS:	/* get status for process & all lwps */
	{
		int Nlwp;
		register int nlwp;
		prstatus_t * Bprsp;
		register prstatus_t * prsp;

		nlwp = Nlwp = p->p_lwpcnt;
		Bprsp = (prstatus_t *)
		    kmem_alloc((Nlwp+1) * sizeof (prstatus_t), KM_SLEEP);
		prsp = Bprsp;
		prgetstatus(t, prsp);
		t = p->p_tlist;
		do {
			if (t->t_flag & LWPEXIT)
				continue;
			ASSERT(nlwp > 0);
			--nlwp;
			prgetstatus(t, ++prsp);
		} while ((t = t->t_forw) != p->p_tlist);
		ASSERT(nlwp == 0);
		prunlock(pnp);
		if (copyout((caddr_t)Bprsp, cmaddr,
		    (Nlwp+1) * sizeof (prstatus_t)))
			error = EFAULT;

		kmem_free((caddr_t)Bprsp, (Nlwp+1) * sizeof (prstatus_t));
		break;
	}

	case PIOCPSINFO:	/* get ps(1) information */
		prgetpsinfo(p, &un.prps);
		prunlock(pnp);
		if (copyout((caddr_t) &un.prps, cmaddr, sizeof (un.prps)))
			error = EFAULT;
		break;

	case PIOCMAXSIG:	/* get maximum signal number */
	{
		int n = NSIG-1;

		prunlock(pnp);
		if (copyout((caddr_t)&n, cmaddr, sizeof (int)))
			error = EFAULT;
		break;
	}

	case PIOCACTION:	/* get signal action structures */
	{
		register u_int sig;
		register struct sigaction * sap;

		sap = (struct sigaction *)
		    kmem_alloc((NSIG-1) * sizeof (struct sigaction), KM_SLEEP);
		up = prumap(p);
		for (sig = 1; sig < NSIG; sig++)
			prgetaction(p, up, sig, &sap[sig-1]);
		prunmap(p);
		prunlock(pnp);
		if (copyout((caddr_t) sap, cmaddr,
		    (NSIG-1) * sizeof (struct sigaction)))
			error = EFAULT;
		kmem_free((caddr_t) sap, (NSIG-1) * sizeof (struct sigaction));
		break;
	}

	case PIOCGHOLD:		/* get signal-hold mask */
	{
		sigktou(&t->t_hold, &un.holdmask);
		prunlock(pnp);
		if (copyout((caddr_t)&un.holdmask, cmaddr,
		    sizeof (un.holdmask)))
			error = EFAULT;
		break;
	}

	case PIOCSHOLD:		/* set signal-hold mask */
	{
		s = sched_lock();
		sigutok(&un.holdmask, &t->t_hold);
		sigdiffset(&t->t_hold, &cantmask);
		if (t->t_state == TS_SLEEP &&
		    (t->t_schedflag & WAKEABLE) &&
		    (fsig(&p->p_sig, t) || fsig(&t->t_sig, t)))
			setrun_locked(t);
		sched_unlock(s);
		prunlock(pnp);
		break;
	}

	case PIOCNMAP:		/* get number of memory mappings */
	{
		int n;

		n = prnsegs(p);
		prunlock(pnp);
		if (copyout((caddr_t) &n, cmaddr, sizeof (int)))
			error = EFAULT;
		break;
	}

	case PIOCMAP:		/* get memory map information */
	{
		register int n;
		register prmap_t *prmapp;

		/*
		 * Determine the number of segments and allocate storage
		 * to hold the array of prmap structures.  In addition
		 * to the "real" segments we need space for the zero-filled
		 * entry that terminates the list.
		 */
		n = prnsegs(p) + 1;
		prmapp = (prmap_t *) kmem_zalloc(n * sizeof (prmap_t),
						KM_SLEEP);
		prgetmap(p, prmapp);
		prunlock(pnp);
		if (copyout((caddr_t) prmapp, cmaddr, n * sizeof (prmap_t)))
			error = EFAULT;
		kmem_free((caddr_t) prmapp, n * sizeof (prmap_t));
		break;
	}

	case PIOCGFAULT:	/* get mask of traced faults */
		prassignset(&un.fltmask, &p->p_fltmask);
		prunlock(pnp);
		if (copyout((caddr_t) &un.fltmask, cmaddr, sizeof (un.fltmask)))
			error = EFAULT;
		break;

	case PIOCSFAULT:	/* set mask of traced faults */
		prassignset(&p->p_fltmask, &un.fltmask);
		if (!prisempty(&p->p_fltmask))
			p->p_flag |= SPROCTR;
		else if (sigisempty(&p->p_sigmask)) {
			up = prumap(p);
			if (up->u_systrap == 0)
				p->p_flag &= ~SPROCTR;
			prunmap(p);
		}
		prunlock(pnp);
		break;

	case PIOCCFAULT:	/* clear current fault */
		lwp->lwp_curflt = 0;
		prunlock(pnp);
		break;

	case PIOCCRED:		/* get process credentials */
	{
		register struct cred *cp;

		mutex_enter(&p->p_crlock);
		cp = p->p_cred;
		un.prcred.pr_euid = cp->cr_uid;
		un.prcred.pr_ruid = cp->cr_ruid;
		un.prcred.pr_suid = cp->cr_suid;
		un.prcred.pr_egid = cp->cr_gid;
		un.prcred.pr_rgid = cp->cr_rgid;
		un.prcred.pr_sgid = cp->cr_sgid;
		un.prcred.pr_ngroups = cp->cr_ngroups;
		mutex_exit(&p->p_crlock);

		prunlock(pnp);
		if (copyout((caddr_t) &un.prcred, cmaddr, sizeof (un.prcred)))
			error = EFAULT;
		break;
	}

	case PIOCGROUPS:	/* get supplementary groups */
	{
		register struct cred *cp;

		mutex_enter(&p->p_crlock);
		cp = p->p_cred;
		crhold(cp);
		mutex_exit(&p->p_crlock);

		prunlock(pnp);
		if (copyout((caddr_t) &cp->cr_groups[0], cmaddr,
		    max(cp->cr_ngroups, 1) * sizeof (cp->cr_groups[0])))
			error = EFAULT;
		crfree(cp);
		break;
	}

	case PIOCUSAGE:		/* get usage info */
	{
		/*
		 * For an lwp file descriptor, return just the lwp usage.
		 * For a process file descriptor, return total usage,
		 * all current lwps plus all defunct lwps.
		 */
		register prhusage_t * pup = &un.prhusage;

		bzero((caddr_t)pup, sizeof (prhusage_t));
		pup->pr_tstamp = gethrtime();

		if (pnp->pr_type == PRT_LWP) {
			t = pnp->pr_thread;
			if (t != NULL)
				prgetusage(t, pup);
			else
				error = ENOENT;
		} else {
			pup->pr_count  = p->p_defunct;
			pup->pr_create = p->p_mstart;
			pup->pr_term   = p->p_mterm;

			pup->pr_rtime    = p->p_mlreal;
			pup->pr_utime    = p->p_acct[LMS_USER];
			pup->pr_stime    = p->p_acct[LMS_SYSTEM];
			pup->pr_ttime    = p->p_acct[LMS_TRAP];
			pup->pr_tftime   = p->p_acct[LMS_TFAULT];
			pup->pr_dftime   = p->p_acct[LMS_DFAULT];
			pup->pr_kftime   = p->p_acct[LMS_KFAULT];
			pup->pr_ltime    = p->p_acct[LMS_USER_LOCK];
			pup->pr_slptime  = p->p_acct[LMS_SLEEP];
			pup->pr_wtime    = p->p_acct[LMS_WAIT_CPU];
			pup->pr_stoptime = p->p_acct[LMS_STOPPED];

			pup->pr_minf  = p->p_ru.minflt;
			pup->pr_majf  = p->p_ru.majflt;
			pup->pr_nswap = p->p_ru.nswap;
			pup->pr_inblk = p->p_ru.inblock;
			pup->pr_oublk = p->p_ru.oublock;
			pup->pr_msnd  = p->p_ru.msgsnd;
			pup->pr_mrcv  = p->p_ru.msgrcv;
			pup->pr_sigs  = p->p_ru.nsignals;
			pup->pr_vctx  = p->p_ru.nvcsw;
			pup->pr_ictx  = p->p_ru.nivcsw;
			pup->pr_sysc  = p->p_ru.sysc;
			pup->pr_ioch  = p->p_ru.ioch;

			/*
			 * Add the usage information for each active lwp.
			 */
			if ((t = p->p_tlist) != NULL &&
			    !(pnp->pr_flags & PRZOMB)) {
				do {
					if (t->t_flag & LWPEXIT)
						continue;
					pup->pr_count++;
					praddusage(t, pup);
				} while ((t = t->t_forw) != p->p_tlist);
			}
		}

		prunlock(pnp);
		prcvtusage(&un.prhusage);
		if (copyout((caddr_t) &un.prusage, cmaddr, sizeof (un.prusage)))
			error = EFAULT;
		break;
	}

	case PIOCLUSAGE:	/* get detailed usage info */
	{
		int Nlwp;
		register int nlwp;
		prhusage_t * Bpup;
		register prhusage_t * pup;
		hrtime_t curtime;

		nlwp = Nlwp = (pnp->pr_flags & PRZOMB)? 0 : p->p_lwpcnt;
		pup = Bpup = (prhusage_t *)
		    kmem_alloc((Nlwp+1) * sizeof (prhusage_t), KM_SLEEP);
		ASSERT(p == pnp->pr_proc);

		curtime = gethrtime();

		/*
		 * First the summation over defunct lwps.
		 */
		bzero((caddr_t)pup, sizeof (prhusage_t));
		pup->pr_count  = p->p_defunct;
		pup->pr_tstamp = curtime;
		pup->pr_create = p->p_mstart;
		pup->pr_term   = p->p_mterm;

		pup->pr_rtime    = p->p_mlreal;
		pup->pr_utime    = p->p_acct[LMS_USER];
		pup->pr_stime    = p->p_acct[LMS_SYSTEM];
		pup->pr_ttime    = p->p_acct[LMS_TRAP];
		pup->pr_tftime   = p->p_acct[LMS_TFAULT];
		pup->pr_dftime   = p->p_acct[LMS_DFAULT];
		pup->pr_kftime   = p->p_acct[LMS_KFAULT];
		pup->pr_ltime    = p->p_acct[LMS_USER_LOCK];
		pup->pr_slptime  = p->p_acct[LMS_SLEEP];
		pup->pr_wtime    = p->p_acct[LMS_WAIT_CPU];
		pup->pr_stoptime = p->p_acct[LMS_STOPPED];

		pup->pr_minf  = p->p_ru.minflt;
		pup->pr_majf  = p->p_ru.majflt;
		pup->pr_nswap = p->p_ru.nswap;
		pup->pr_inblk = p->p_ru.inblock;
		pup->pr_oublk = p->p_ru.oublock;
		pup->pr_msnd  = p->p_ru.msgsnd;
		pup->pr_mrcv  = p->p_ru.msgrcv;
		pup->pr_sigs  = p->p_ru.nsignals;
		pup->pr_vctx  = p->p_ru.nvcsw;
		pup->pr_ictx  = p->p_ru.nivcsw;
		pup->pr_sysc  = p->p_ru.sysc;
		pup->pr_ioch  = p->p_ru.ioch;

		prcvtusage(pup);

		/*
		 * Fill one prusage struct for each active lwp.
		 */
		if ((t = p->p_tlist) != NULL &&
		    !(pnp->pr_flags & PRZOMB)) {
			do {
				if (t->t_flag & LWPEXIT)
					continue;
				ASSERT(nlwp > 0);
				--nlwp;
				pup++;
				bzero((caddr_t)pup, sizeof (prhusage_t));
				pup->pr_tstamp = curtime;
				prgetusage(t, pup);
				prcvtusage(pup);
			} while ((t = t->t_forw) != p->p_tlist);
		}
		ASSERT(nlwp == 0);

		prunlock(pnp);
		if (copyout((caddr_t)Bpup, cmaddr,
		    (Nlwp+1) * sizeof (prusage_t)))
			error = EFAULT;
		kmem_free((caddr_t)Bpup, (Nlwp+1) * sizeof (prhusage_t));
		break;
	}

	case PIOCNAUXV:		/* get number of aux vector entries */
	{
		int n = NUM_AUX_VECTORS;

		prunlock(pnp);
		if (copyout((caddr_t)&n, cmaddr, sizeof (int)))
			error = EFAULT;
		break;
	}

	case PIOCAUXV:		/* get aux vector (see sys/auxv.h) */
	{
		up = prumap(p);
		bcopy((caddr_t)up->u_auxv, (caddr_t)un.auxv,
		    NUM_AUX_VECTORS * sizeof (auxv_t));
		prunmap(p);
		prunlock(pnp);
		if (copyout((caddr_t)un.auxv, cmaddr,
		    NUM_AUX_VECTORS * sizeof (auxv_t)))
			error = EFAULT;
		break;
	}

	case PIOCGWIN:		/* get gwindows_t (see sys/reg.h) */
	{
		gwindows_t *gwp;

		gwp = (gwindows_t *) kmem_zalloc(sizeof (gwindows_t), KM_SLEEP);
		prgetwindows(lwp, gwp);
		prunlock(pnp);
		if (copyout((caddr_t)gwp, cmaddr, sizeof (gwindows_t)))
			error = EFAULT;
		kmem_free((caddr_t)gwp, sizeof (gwindows_t));
		break;
	}

	}

	return (error);
}

/*
 * Make all threads in the process runnable.
 */
void
allsetrun(p)
	register proc_t *p;
{
	register kthread_t *t;

	ASSERT(MUTEX_HELD(&p->p_lock));
	ASSERT(SCHEDLOCK_HELD());
	p->p_flag &= ~SPRSTOP;
	if ((t = p->p_tlist) != NULL) {
		do {
			if (t->t_flag & LWPEXIT)
				continue;
			t->t_flag &= ~TPRSTOP;
			if (ISTOPPED(t)) {
				t->t_flag |= TPSTART;
				setrun_locked(t);
			}
		} while ((t = t->t_forw) != p->p_tlist);
	}
}

/*
 * Distinguish "writeable" ioctl requests from others.
 */
STATIC int
isprwrioctl(cmd)
	int cmd;
{
	switch (cmd) {
	case PIOCSTOP:
	case PIOCRUN:
	case PIOCSTRACE:
	case PIOCSSIG:
	case PIOCKILL:
	case PIOCUNKILL:
	case PIOCNICE:
	case PIOCSENTRY:
	case PIOCSEXIT:
	case PIOCSRLC:
	case PIOCRRLC:
	case PIOCSREG:
	case PIOCSFPREG:
	case PIOCSHOLD:
	case PIOCSFAULT:
	case PIOCCFAULT:
	case PIOCSFORK:
	case PIOCRFORK:
	case PIOCSET:
	case PIOCRESET:
	case PIOCSWATCH:
		return (1);
	}
	return (0);
}

/*
 * Apply PIOCRUN options.
 */
STATIC void
prsetrun(t, prp)
	register kthread_t *t;
	register prrun_t *prp;
{
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	register long flags = prp->pr_flags;
	register user_t *up;
	register int umapped = 0;

	ASSERT(MUTEX_HELD(&p->p_lock));

	if ((flags & PRCSIG) && lwp->lwp_cursig != SIGKILL) {
		/*
		 * Discard current siginfo_t, if any.
		 */
		lwp->lwp_cursig = 0;
		if (lwp->lwp_curinfo) {
			kmem_free(lwp->lwp_curinfo, sizeof (*lwp->lwp_curinfo));
			lwp->lwp_curinfo = NULL;
		}
	}
	if (flags & PRSABORT)
		lwp->lwp_sysabort = 1;
	if (flags & PRSHOLD) {
		sigutok(&prp->pr_sighold, &t->t_hold);
		sigdiffset(&t->t_hold, &cantmask);
	}
	if (flags & PRSTRACE) {
		prdelset(&prp->pr_trace, SIGKILL);
		prassignset(&p->p_sigmask, &prp->pr_trace);
		if (!sigisempty(&p->p_sigmask))
			p->p_flag |= SPROCTR;
		else if (prisempty(&p->p_fltmask)) {
			if (umapped == 0) {
				up = prumap(p);
				umapped++;
			}
			if (up->u_systrap == 0)
				p->p_flag &= ~SPROCTR;
		}
	}
	if (flags & PRSTEP)
		prstep(lwp);
	if (flags & PRSVADDR)
		prsvaddr(lwp, prp->pr_vaddr);
	if (flags & PRSFAULT) {
		prassignset(&p->p_fltmask, &prp->pr_fault);
		if (!prisempty(&p->p_fltmask))
			p->p_flag |= SPROCTR;
		else if (sigisempty(&p->p_sigmask)) {
			if (umapped == 0) {
				up = prumap(p);
				umapped++;
			}
			if (up->u_systrap == 0)
				p->p_flag &= ~SPROCTR;
		}
	}
	if (flags & PRCFAULT)
		lwp->lwp_curflt = 0;
	if (flags & PRSTOP)
		t->t_flag |= TPRSTOP;
	if (umapped)
		prunmap(p);
}
