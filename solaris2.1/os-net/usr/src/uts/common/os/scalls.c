/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)scalls.c	1.41	92/10/13 SMI"	/* from SVr4.0 1.78 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/tuneable.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/proc.h>
#include <sys/var.h>
#include <sys/uadmin.h>
#include <sys/utsname.h>
#include <sys/utssys.h>
#include <sys/ustat.h>
#include <sys/statvfs.h>
#include <sys/fault.h>
#include <sys/ucontext.h>
#include <sys/procfs.h>
#include <sys/procset.h>
#include <sys/signal.h>
#include <sys/siginfo.h>
#include <sys/session.h>
#include <sys/class.h>
#include <sys/time.h>
#include <sys/sysconfig.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/systeminfo.h>
#include <sys/ulimit.h>
#include <sys/kmem.h>
#include <sys/unistd.h>
#include <sys/tspriocntl.h>
#include <sys/cmn_err.h>
#include <sys/machlock.h>
#include <sys/tblock.h>
#include <sys/debug.h>

#include <vm/as.h>
#include <vm/seg.h>
#include <vm/seg_vn.h>

#include <kerberos/krb.h>

extern	kmutex_t adjtime_lock;
extern	time_t	time; /* Defined in os/clock.c */

struct gtimea {
	int a;
};

/* ARGSUSED */
int
gtime(uap, rvp)
	struct gtimea *uap;
	rval_t *rvp;
{
	rvp->r_time = hrestime.tv_sec;
	return (0);
}

struct stimea {
	time_t	time;
};

/* ARGSUSED */
int
stime(uap, rvp)
	register struct stimea *uap;
	rval_t *rvp;
{
	extern wtodc();

	if (suser(CRED())) {
		mutex_enter(&adjtime_lock);
		time = hrestime.tv_sec = uap->time;
		wtodc();
		mutex_exit(&adjtime_lock);
		(void) rf_stime(CRED());	/* RFS */
		return (0);
	} else
		return (EPERM);
}

struct sysconfiga {
	int which;
};

int
sysconfig(uap, rvp)
	register struct sysconfiga *uap;
	rval_t *rvp;
{
	switch (uap->which) {

	default:
		return (EINVAL);

	case _CONFIG_CLK_TCK:
		rvp->r_val1 = HZ;	/* clock frequency per second */
		break;

	case _CONFIG_PROF_TCK:
		rvp->r_val1 = HZ;	/* profiling clock freq per sec */
		break;

	case _CONFIG_NGROUPS:
		/*
		 * Maximum number of supplementary groups.
		 */
		rvp->r_val1 = ngroups_max;
		break;

	case _CONFIG_OPEN_FILES:
		/*
		 * Maxiumum number of open files (soft limit).
		 */
		rvp->r_val1 = u.u_rlimit[RLIMIT_NOFILE].rlim_cur;
		break;

	case _CONFIG_CHILD_MAX:
		/*
		 * Maxiumum number of processes.
		 */
		rvp->r_val1 = v.v_maxup;
		break;

	case _CONFIG_POSIX_VER:
		rvp->r_val1 = _POSIX_VERSION; /* current POSIX version */
		break;

	case _CONFIG_PAGESIZE:
		rvp->r_val1 = PAGESIZE;
		break;

	case _CONFIG_XOPEN_VER:
		rvp->r_val1 = _XOPEN_VERSION; /* current XOPEN version */
		break;
	}

	return (0);
}

struct adjtimea {
	struct timeval *delta;
	struct timeval *olddelta;
};

/*
 * "standard" clock skew,  usec per tick
 */
int tickadj = MICROSEC/HZ;

/*
 * current clock skew, usecs per tick
 */
int tickdelta;

long timedelta;			/* unapplied time correction, usecs */
long bigadj = MICROSEC;		/* bigger skew */
int doresettodr;		/* reset clock flag */

/* ARGSUSED */
int
adjtime(uap, rvp)
	register struct adjtimea *uap;
	rval_t *rvp;
{
	register long ndelta;
	struct timeval atv, oatv;

	if (!suser(CRED()))
		return (EPERM);

	if (copyin((caddr_t)uap->delta, (caddr_t)&atv, sizeof (struct timeval)))
		return (EFAULT);

	/*
	 * If the fractional part of the time value is invalid, e.g.
	 * absolute value more than a million microseconds
	 * The SVVS test didn't initialize this field so it was garbage.
	 * There is no documented error return for this.
	 * XXX  If SVVS is broken, fix it.
	 */
	if (atv.tv_usec <= -MICROSEC || atv.tv_usec >= MICROSEC)
		return (EINVAL);

	/*
	 * The SVID specifies that if delta is 0, then there is
	 * no effect upon time correction, just return olddelta.
	 */
	mutex_enter(&adjtime_lock);
	if (uap->olddelta) {
		oatv.tv_sec = timedelta / MICROSEC;
		oatv.tv_usec = timedelta % MICROSEC;
	}

	ndelta = atv.tv_sec * MICROSEC + atv.tv_usec;
	if (ndelta) {
		if (ndelta > bigadj)
			tickdelta = 10 * tickadj;
		else
			tickdelta = tickadj;

		if (ndelta % tickdelta)
			ndelta = ndelta / tickadj * tickadj;

		timedelta = ndelta;
		doresettodr = 1;
	}
	mutex_exit(&adjtime_lock);

	if (uap->olddelta) {
		if (copyout((caddr_t)&oatv, (caddr_t)uap->olddelta,
		    sizeof (struct timeval)))
			return (EFAULT);
	}
	return (0);
}

struct setuida {
	uid_t	uid;
};

/* ARGSUSED */
int
setuid(uap, rvp)
	register struct setuida *uap;
	rval_t *rvp;
{
	register uid_t uid;
	register proc_t *p;
	int error = 0;

	if ((uid = uap->uid) > MAXUID || uid < (uid_t) 0)
		return (EINVAL);
	p = ttoproc(curthread);
	mutex_enter(&p->p_crlock);
	if (p->p_cred->cr_uid &&
	    (uid == p->p_cred->cr_ruid || uid == p->p_cred->cr_suid)) {
		p->p_cred = crcopy(p->p_cred);
		p->p_cred->cr_uid = uid;
		if (uid < (uid_t)USHRT_MAX)
			p->p_cred->cr_uid = (o_uid_t)uid;
		else
			p->p_cred->cr_uid = (o_uid_t)uid;
	} else if (suser(p->p_cred)) {
		p->p_cred = crcopy(p->p_cred);
		p->p_cred->cr_ruid = uid;
		p->p_cred->cr_suid = uid;
		if (uid < (uid_t)USHRT_MAX)
			p->p_cred->cr_uid = (o_uid_t) uid;
		else
			p->p_cred->cr_uid = (o_uid_t) UID_NOBODY;
		p->p_uid = (o_uid_t) uid;		/* XXX */
	} else
		error = EPERM;

	mutex_exit(&p->p_crlock);
	return (error);
}

/* ARGSUSED */
int
getuid(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	rvp->r_val1 = (int) curthread->t_cred->cr_ruid;
	rvp->r_val2 = (int) curthread->t_cred->cr_uid;
	return (0);
}

struct setgida {
	gid_t	gid;
};

/* ARGSUSED */
int
setgid(uap, rvp)
	register struct setgida *uap;
	rval_t *rvp;
{
	register gid_t gid;
	register proc_t *p;
	int error = 0;

	if ((gid = uap->gid) > MAXUID || gid < (gid_t) 0)
		return (EINVAL);
	p = ttoproc(curthread);
	mutex_enter(&p->p_crlock);
	if (p->p_cred->cr_uid &&
	    (gid == p->p_cred->cr_rgid || gid == p->p_cred->cr_sgid)) {
		p->p_cred = crcopy(p->p_cred);
		p->p_cred->cr_gid = gid;
		if (gid < (gid_t)USHRT_MAX)
			p->p_cred->cr_gid = (o_gid_t)gid;
		else
			p->p_cred->cr_gid = (o_gid_t)UID_NOBODY;
	} else if (suser(p->p_cred)) {
		p->p_cred = crcopy(p->p_cred);
		p->p_cred->cr_gid = gid;
		p->p_cred->cr_rgid = gid;
		p->p_cred->cr_sgid = gid;
		if (gid < (gid_t)USHRT_MAX)
			p->p_cred->cr_gid = (o_gid_t)gid;
		else
			p->p_cred->cr_gid = (o_gid_t)UID_NOBODY;
	} else
		error = EPERM;

	mutex_exit(&p->p_crlock);
	return (error);
}

/* ARGSUSED */
int
getgid(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	rvp->r_val1 = curthread->t_cred->cr_rgid;
	rvp->r_val2 = curthread->t_cred->cr_gid;
	return (0);
}

/* ARGSUSED */
int
getpid(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	rvp->r_val1 = ttoproc(curthread)->p_pid;
	rvp->r_val2 = ttoproc(curthread)->p_ppid;
	return (0);
}

struct seteuida {
	int	uid;
};

/* ARGSUSED */
int
seteuid(uap, rvp)
	register struct seteuida *uap;
	rval_t *rvp;
{
	register unsigned uid;
	register proc_t *p;
	int error = 0;

	if ((uid = uap->uid) > MAXUID || uid < (uid_t) 0)
		return (EINVAL);

	p = ttoproc(curthread);
	mutex_enter(&p->p_crlock);
	if (uid == p->p_cred->cr_ruid ||
	    uid == p->p_cred->cr_uid ||
	    uid == p->p_cred->cr_suid ||
	    suser(p->p_cred)) {
		p->p_cred = crcopy(p->p_cred);
		p->p_cred->cr_uid = uid;
		if (uid < USHRT_MAX)
			p->p_cred->cr_uid = uid;
		else
			p->p_cred->cr_uid = UID_NOBODY;
	} else
		error = EPERM;
	mutex_exit(&p->p_crlock);
	return (error);
}

struct setegida {
	int	gid;
};

/* ARGSUSED */
int
setegid(uap, rvp)
	register struct setegida *uap;
	rval_t *rvp;
{
	register unsigned gid;
	register proc_t *p;
	int error;

	if ((gid = uap->gid) > MAXUID || gid < (gid_t) 0)
		return (EINVAL);

	p = ttoproc(curthread);
	mutex_enter(&p->p_crlock);
	if (gid == p->p_cred->cr_rgid ||
	    gid == p->p_cred->cr_gid ||
	    gid == p->p_cred->cr_sgid ||
	    suser(p->p_cred)) {
		p->p_cred = crcopy(p->p_cred);
		if (gid < USHRT_MAX)
			p->p_cred->cr_gid = (o_gid_t) gid;	/* XXX */
		else
			p->p_cred->cr_gid = (o_gid_t) UID_NOBODY;
		error = 0;
	} else
		error = EPERM;
	mutex_exit(&p->p_crlock);
	return (error);
}

struct setgroupsa {
	u_int	gidsetsize;
	gid_t	*gidset;
};

/* ARGSUSED */
int
setgroups(uap, rvp)
	register struct setgroupsa *uap;
	rval_t *rvp;
{
	register proc_t *p;
	register cred_t *cr, *newcr;
	register u_short i, n = uap->gidsetsize;

	p = ttoproc(curthread);
	mutex_enter(&p->p_crlock);
	cr = p->p_cred;
	if (!suser(cr)) {
		mutex_exit(&p->p_crlock);
		return (EPERM);
	}

	if (n > (u_short)ngroups_max) {
		mutex_exit(&p->p_crlock);
		return (EINVAL);
	}

	newcr = crdup(cr);

	if (n != 0 &&
	    copyin((caddr_t)uap->gidset, (caddr_t)newcr->cr_groups,
	    n * sizeof (gid_t))) {
		mutex_exit(&p->p_crlock);
		crfree(newcr);
		return (EFAULT);
	}

	for (i = 0; i < n; i++) {
		if (newcr->cr_groups[i] < 0 || newcr->cr_groups[i] >= MAXUID) {
			mutex_exit(&p->p_crlock);
			crfree(newcr);
			return (EINVAL);
		}
	}
	newcr->cr_ngroups = n;

	p->p_cred = newcr;
	crfree(cr);
	mutex_exit(&p->p_crlock);

	return (0);
}

struct getgroupsa {
	int	gidsetsize;
	gid_t	*gidset;
};

int
getgroups(uap, rvp)
	register struct getgroupsa *uap;
	rval_t *rvp;
{
	register struct cred *cr;
	register gid_t n;

	cr = curthread->t_cred;
	n = cr->cr_ngroups;
	if (uap->gidsetsize != 0) {
		if ((gid_t)uap->gidsetsize < n)
			return (EINVAL);
		if (copyout((caddr_t)cr->cr_groups, (caddr_t)uap->gidset,
		    n * sizeof (gid_t)))
			return (EFAULT);
	}

	rvp->r_val1 = n;
	return (0);
}

struct setpgrpa {
	int	flag;
	int	pid;
	int	pgid;
};

/* ARGSUSED */
int
setpgrp(uap, rvp)
	register struct setpgrpa *uap;
	rval_t *rvp;
{
	register proc_t *p =  ttoproc(curthread);

	switch (uap->flag) {

	case 1: /* setpgrp() */
		mutex_enter(&pidlock);
		if (p->p_sessp->s_sidp != p->p_pidp && !pgmembers(p->p_pid)) {
			mutex_exit(&pidlock);
			sess_create();
		} else
			mutex_exit(&pidlock);
		rvp->r_val1 = p->p_sessp->s_sid;
		return (0);

	case 3: /* setsid() */
		mutex_enter(&pidlock);
		if (p->p_pgidp == p->p_pidp || pgmembers(p->p_pid)) {
			mutex_exit(&pidlock);
			return (EPERM);
		}
		mutex_exit(&pidlock);
		sess_create();
		rvp->r_val1 = p->p_sessp->s_sid;
		return (0);

	case 5: /* setpgid() */
	{
		register pid_t pgid;
		register pid_t pid;

		mutex_enter(&pidlock);
		if ((pid = uap->pid) == 0)
			pid = p->p_pid;
		else if (pid < 0 || pid >= MAXPID) {
			mutex_exit(&pidlock);
			return (EINVAL);
		} else if (pid != p->p_pid) {
			for (p = p->p_child; /* empty */; p = p->p_sibling) {
				if (p == NULL) {
					mutex_exit(&pidlock);
					return (ESRCH);
				}
				if (p->p_pid == pid)
					break;
			}
			if (p->p_flag & SEXECED) {
				mutex_exit(&pidlock);
				return (EACCES);
			}
			if (p->p_sessp != ttoproc(curthread)->p_sessp) {
				mutex_exit(&pidlock);
				return (EPERM);
			}
		}

		if (p->p_sessp->s_sid == pid) {
			mutex_exit(&pidlock);
			return (EPERM);
		}

		if ((pgid = uap->pgid) == 0)
			pgid = p->p_pid;
		else if (pgid < 0 || pgid >= MAXPID) {
			mutex_exit(&pidlock);
			return (EINVAL);
		}

		if (p->p_pgrp == pgid) {
			mutex_exit(&pidlock);
			break;
		} else if (p->p_pid == pgid) {
			pgexit(p);
			pgjoin(p, p->p_pidp);
		} else {
			register proc_t *q;

			if ((q = pgfind(pgid)) == NULL ||
			    q->p_sessp != p->p_sessp) {
				mutex_exit(&pidlock);
				return (EPERM);
			}
			pgexit(p);
			pgjoin(p, q->p_pgidp);
		}
		mutex_exit(&pidlock);
		wakeprocs((caddr_t)p->p_parent);
		break;
	}

	case 0: /* getpgrp() */
		mutex_enter(&pidlock);
		rvp->r_val1 = p->p_pgrp;
		mutex_exit(&pidlock);
		break;

	case 2: /* getsid() */
	case 4: /* getpgid() */
		if (uap->pid < 0 || uap->pid >= MAXPID) {
			return (EINVAL);
		}
		mutex_enter(&pidlock);
		if (uap->pid != 0 &&
			p->p_pid != uap->pid &&
			(p = prfind(uap->pid)) == NULL) {
			mutex_exit(&pidlock);
			return (ESRCH);
		}
		if (uap->flag == 2)
			rvp->r_val1 = p->p_sessp->s_sid;
		else
			rvp->r_val1 = p->p_pgrp;
		mutex_exit(&pidlock);
		break;

	}
	return (0);
}

/*
 * Indefinite wait.  No one should call wakeup() or wakeprocs()
 * with a chan of &u.
 */

pause()
{
	proc_t *p = ttoproc(curthread);

	mutex_enter (&p->p_lock);
	while (cv_wait_sig(&u.u_cv, &p->p_lock))
		;
	mutex_exit (&p->p_lock);
	return (EINTR);
}

/*
 * ssig() is the common entry for signal, sigset, sighold, sigrelse,
 * sigignore and sigpause.
 *
 * for implementations that don't require binary compatibility,
 * signal, sigset, sighold, sigrelse, sigignore and sigpause may
 * be made into library routines that call sigaction, sigsuspend and sigprocmask
 */

struct siga {
	int	signo;
	void	(*fun)();
};

int
ssig(uap, rvp)
	struct siga *uap;
	rval_t *rvp;
{
	register sig;
	register struct proc *p;
	register void (*func)();
	register flags;

	sig = uap->signo & SIGNO_MASK;

	if (sig <= 0 || sig >= NSIG || sigismember(&cantmask, sig))
		return (EINVAL);

	p = ttoproc(curthread);
	func = uap->fun;
	mutex_enter(&p->p_lock);
	switch (uap->signo & ~SIGNO_MASK) {

	case SIGHOLD:	/* sighold */
		sigaddset(&curthread->t_hold, sig);
		mutex_exit(&p->p_lock);
		return (0);

	case SIGRELSE:	/* sigrelse */
		sigdelset(&curthread->t_hold, sig);
		mutex_exit(&p->p_lock);
		return (0);

	case SIGPAUSE:	/* sigpause */
		sigdelset(&curthread->t_hold, sig);
		/* pause() */
		while (cv_wait_sig(&u.u_cv, &p->p_lock))
			;
		mutex_exit(&p->p_lock);
		return (EINTR);

	case SIGIGNORE:	/* signore */
		sigdelset(&curthread->t_hold, sig);
		func = SIG_IGN;
		flags = 0;
		break;

	case SIGDEFER:		/* sigset */
		if (sigismember(&curthread->t_hold, sig))
			rvp->r_val1 = (int) SIG_HOLD;
		else
			rvp->r_val1 = (int) u.u_signal[sig-1];
		if (func == SIG_HOLD) {
			sigaddset(&curthread->t_hold, sig);
			mutex_exit(&p->p_lock);
			return (0);
		}
		sigdelset(&curthread->t_hold, sig);
		flags = 0;
		break;

	case 0:	/* signal */
		rvp->r_val1 = (int) u.u_signal[sig-1];
		flags = SA_RESETHAND|SA_NODEFER;
		break;

	default:		/* error */
		mutex_exit(&p->p_lock);
		return (EINVAL);
	}
	mutex_exit(&p->p_lock);

	if (sigismember(&stopdefault, sig))
		flags |= SA_RESTART;
	else if (sig == SIGCLD) {
		flags |= SA_NOCLDSTOP;
		if (func == SIG_IGN)
			flags |= SA_NOCLDWAIT;
		else if (func != SIG_DFL) {
			register proc_t *cp;

			mutex_enter(&pidlock);
			for (cp = p->p_child; cp; cp = cp->p_sibling) {
				if (cp->p_stat == SZOMB) {
					sigaddset(&p->p_sig, SIGCLD);
					break;
				}
			}
			mutex_exit(&pidlock);
		}
	}

	mutex_enter(&p->p_lock);
	setsigact(sig, func, nullsmask, flags);
	mutex_exit(&p->p_lock);
	return (0);
}

struct sigwaita {
	sigset_t *set;
};

/*
 * Wait until a signal within a specified set is posted. The signal
 * is caught but not delivered. The value of the signal is returned
 * to the caller and the caller's signal mask is set to mask out signals
 * in the specified set.
 */
int
sigwait(uap, rvp)
	struct sigwaita *uap;
	rval_t *rvp;
{
	sigset_t set;
	k_sigset_t kset;
	k_sigset_t oldmask;
	proc_t *p = curproc;
	kthread_t *t = curthread;
	klwp_t *lwp = ttolwp(curthread);

	if (copyin((caddr_t)uap->set, (caddr_t)&set, sizeof (sigset_t)))
		return (EFAULT);
	sigutok(&set, &kset);
	sigdiffset(&kset, &cantmask);
	if (sigisempty(&kset))
		return (EINVAL);
	mutex_enter(&p->p_lock);
	/*
	 * set the thread's signal mask to mask out
	 * all signals except those in the specified
	 * set and those that can't be masked.
	 */
	oldmask = t->t_hold;
	sigfillset(&t->t_hold);
	sigdiffset(&t->t_hold, &kset);
	sigdiffset(&t->t_hold, &cantmask);
	while (cv_wait_sig(&u.u_cv, &p->p_lock))
		;
	/*
	 * restore thread's signal mask to its previous
	 * value, except for those signals in the specified
	 * set. they will remain masked.
	 */
	sigorset(&oldmask, &kset);
	t->t_hold = oldmask;
	/*
	 * Don't bother with signal if it is not maskable.
	 */
	mutex_exit(&p->p_lock);
	if (lwp->lwp_cursig == 0 || !sigismember(&kset, lwp->lwp_cursig)) {
		/*
		 * lwp_cursig is zero if pokelwps() awakened cv_wait_sig().
		 * this happens if some LWP in this process has forked or
		 * exited.
		 */
		return (EINTR);
	}

	rvp->r_val1 = lwp->lwp_cursig;
	lwp->lwp_cursig = 0;
	if (lwp->lwp_curinfo) {
		kmem_free((caddr_t)lwp->lwp_curinfo,
		    sizeof (*lwp->lwp_curinfo));
		lwp->lwp_curinfo = NULL;
	}

	return (0);
}

struct sigsuspenda {
	sigset_t *set;
};

/* ARGSUSED */
int
sigsuspend(uap, rvp)
	register struct sigsuspenda *uap;
	rval_t *rvp;
{
	sigset_t set;
	k_sigset_t kset;
	proc_t *p = curproc;

	if (copyin((caddr_t)uap->set, (caddr_t)&set, sizeof (sigset_t)))
		return (EFAULT);
	sigutok(&set, &kset);
	sigdiffset(&kset, &cantmask);
	mutex_enter(&p->p_lock);
	ttolwp(curthread)->lwp_sigoldmask = curthread->t_hold;
	curthread->t_hold = kset;
	curthread->t_flag |= TOMASK;
	/* pause() */
	while (cv_wait_sig(&u.u_cv, &p->p_lock))
		;
	mutex_exit (&p->p_lock);
	return (EINTR);
}

struct sigaltstacka {
	struct sigaltstack *ss;
	struct sigaltstack *oss;
};

/* ARGSUSED */
int
sigaltstack(uap, rvp)
	struct sigaltstacka *uap;
	rval_t *rvp;
{
	register klwp_t *lwp = ttolwp(curthread);
	struct sigaltstack ss;

	/*
	 * User's oss and ss might be the same address, so copyin first and
	 * save before copying out.
	 */
	if (uap->ss) {
		if (lwp->lwp_sigaltstack.ss_flags & SS_ONSTACK)
			return (EPERM);
		if (copyin((caddr_t) uap->ss, (caddr_t) &ss, sizeof (ss)))
			return (EFAULT);
		if (ss.ss_flags & ~(SS_ONSTACK|SS_DISABLE))
			return (EINVAL);
		if (!(ss.ss_flags & SS_DISABLE) && ss.ss_size < MINSIGSTKSZ)
			return (ENOMEM);
	}

	if (uap->oss) {
		if (copyout((caddr_t) &lwp->lwp_sigaltstack,
		    (caddr_t) uap->oss, sizeof (struct sigaltstack)))
			return (EFAULT);
	}

	if (uap->ss)
		lwp->lwp_sigaltstack = ss;

	return (0);
}

struct sigpendinga {
	int flag;
	sigset_t *set;
};

/* ARGSUSED */
int
sigpending(uap, rvp)
	register struct sigpendinga *uap;
	rval_t *rvp;
{
	sigset_t set;
	k_sigset_t kset;
	proc_t *p;

	switch (uap->flag) {
	case 1: /* sigpending */
		p = ttoproc(curthread);
		mutex_enter(&p->p_lock);
		kset = ttoproc(curthread)->p_sig;
		sigandset(&kset, &curthread->t_hold);
		mutex_exit(&p->p_lock);
		break;
	case 2: /* sigfillset */
		kset = fillset;
		break;
	default:
		return (EINVAL);
	}

	sigktou(&kset, &set);
	if (copyout((caddr_t) &set, (caddr_t) uap->set, sizeof (sigset_t)))
		return (EFAULT);
	return (0);
}

struct sigprocmaska {
	int how;
	sigset_t *set;
	sigset_t *oset;
};

/* ARGSUSED */
int
sigprocmask(uap, rvp)
	register struct sigprocmaska *uap;
	rval_t *rvp;
{
	k_sigset_t kset;
	proc_t *p;

	/*
	 * User's oset and set might be the same address, so copyin first and
	 * save before copying out.
	 */
	if (uap->set) {
		sigset_t set;
		if (copyin((caddr_t)uap->set, (caddr_t)&set, sizeof (sigset_t)))
			return (EFAULT);
		sigutok(&set, &kset);
	}

	p = ttoproc(curthread);
	if (uap->oset) {
		sigset_t set;

		sigktou(&curthread->t_hold, &set);
		if (copyout((caddr_t)&set, (caddr_t)uap->oset,
		    sizeof (sigset_t))) {
			return (EFAULT);
		}
	}

	mutex_enter(&p->p_lock);
	if (uap->set) {
		sigdiffset(&kset, &cantmask);
		switch (uap->how) {
		case SIG_BLOCK:
			sigorset(&curthread->t_hold, &kset);
			break;
		case SIG_UNBLOCK:
			sigdiffset(&curthread->t_hold, &kset);
			break;
		case SIG_SETMASK:
			curthread->t_hold = kset;
			break;
		default:
			mutex_exit(&p->p_lock);
			return (EINVAL);
		}
	}
	mutex_exit(&p->p_lock);
	return (0);
}

struct sigactiona {
	int sig;
	struct sigaction *act;
	struct sigaction *oact;
};

/* ARGSUSED */
int
sigaction(uap, rvp)
	register struct sigactiona *uap;
	rval_t *rvp;
{
	struct sigaction act;
	struct sigaction oact;
	k_sigset_t set;
	register int sig;
	proc_t *p;

	sig = uap->sig;

	if (sig <= 0 || sig >= NSIG ||
	    (uap->act != NULL && sigismember(&cantmask, sig)))
		return (EINVAL);

	/*
	 * act and oact might be the same address, so copyin act first.
	 */
	if (uap->act && copyin((caddr_t)uap->act, (caddr_t)&act, sizeof (act)))
		return (EFAULT);

	p = curproc;
	mutex_enter(&p->p_lock);

	if (uap->oact) {
		register flags;
		register void (*disp)();

		disp = u.u_signal[sig - 1];

		flags = 0;
		if (disp != SIG_DFL && disp != SIG_IGN) {
			set = u.u_sigmask[sig-1];
			if (sigismember(&p->p_siginfo, sig))
				flags |= SA_SIGINFO;
			if (sigismember(&u.u_sigrestart, sig))
				flags |= SA_RESTART;
			if (sigismember(&u.u_sigonstack, sig))
				flags |= SA_ONSTACK;
			if (sigismember(&u.u_sigresethand, sig))
				flags |= SA_RESETHAND;
			if (sigismember(&u.u_signodefer, sig))
				flags |= SA_NODEFER;
		} else
			sigemptyset(&set);

		switch (sig) {
		case SIGCLD:
			if (p->p_flag & SNOWAIT)
				flags |= SA_NOCLDWAIT;
			if (!(p->p_flag & SJCTL))
				flags |= SA_NOCLDSTOP;
			break;
		case SIGWAITING:
			if (p->p_flag & SWAITSIG)
				flags |= SA_WAITSIG;
			break;
		}

		oact.sa_handler = disp;
		oact.sa_flags = flags;
		sigktou(&set, &oact.sa_mask);
	}

	if (uap->act) {
		sigutok(&act.sa_mask, &set);
		setsigact(sig, act.sa_handler, set, act.sa_flags);
	}

	mutex_exit(&p->p_lock);

	if (uap->oact &&
	    copyout((caddr_t)&oact, (caddr_t) uap->oact, sizeof (oact)))
		return (EFAULT);

	return (0);
}

struct killa {
	pid_t	pid;
	int	sig;
};

/*
 * for implementations that don't require binary compatibility,
 * the kill system call may be made into a library call to the
 * sigsend system call
 */

#ifdef OLD_KILL_SYSCALL

/* ARGSUSED */
int
kill(uap, rvp)
	register struct killa *uap;
	rval_t *rvp;
{
	register id_t id;
	register idtype_t idtype;
	procset_t set;
	int error;

	if (uap->sig < 0 || uap->sig >= NSIG)
		return (EINVAL);

	if (uap->pid > 0) {
		idtype = P_PID;
		id = (id_t)uap->pid;
	} else if (uap->pid == 0) {
		idtype = P_PGID;
		id = (id_t)ttoproc(curthread)->p_pgrp;
	} else if (uap->pid == -1) {
		idtype = P_ALL;
		id = P_MYID;
	} else { /* uap->pid < -1 */
		idtype = P_PGID;
		id = (id_t)(-uap->pid);
	}

	setprocset(&set, POP_AND, idtype, id, P_ALL, P_MYID);
	error =  sigsendset(&set, uap->sig);
	return (error);
}

#else /* OLD_KILL_SYSCALL */

/* ARGSUSED */
int
kill(uap, rvp)
	register struct killa *uap;
	rval_t *rvp;
{
	register proc_t *p;
	sigsend_t v;
	int error;

	if (uap->sig < 0 || uap->sig >= NSIG)
		return (EINVAL);

	if (uap->pid == -1) {
		procset_t set;

		setprocset(&set, POP_AND, P_ALL, P_MYID, P_ALL, P_MYID);
		error = sigsendset(&set, uap->sig);
	} else if (uap->pid > 0) {
		mutex_enter(&pidlock);
		if ((p = prfind(uap->pid)) == NULL ||
		    p->p_stat == SIDL || p->p_stat == SZOMB)
			error = ESRCH;
		else {
			v.sig = uap->sig;
			v.perm = 0;
			v.checkperm = 1;
			error = sigsendproc(p, &v);
			if (error == 0 && v.perm == 0)
				error = EPERM;
		}
		mutex_exit(&pidlock);
	} else {
		int nfound = 0;
		pid_t pgid;

		if (uap->pid == 0)
			pgid = ttoproc(curthread)->p_pgrp;
		else
			pgid = -uap->pid;

		v.sig = uap->sig;
		v.perm = 0;
		v.checkperm = 1;
		error = 0;
		mutex_enter(&pidlock);
		for (p = pgfind(pgid); p && !error; p = p->p_pglink) {
			if (p->p_stat != SIDL && p->p_stat != SZOMB) {
				nfound++;
				error = sigsendproc(p, &v);
			}
		}
		mutex_exit(&pidlock);
		if (nfound == 0)
			error = ESRCH;
		else if (error == 0 && v.perm == 0)
			error = EPERM;
	}

	return (error);
}

#endif /* OLD_KILL_SYSCALL */

struct sigsenda {
	procset_t *psp;
	int	   sig;
};

/* ARGSUSED */
int
sigsendsys(uap, rvp)
	register struct sigsenda *uap;
	rval_t *rvp;
{
	int error;
	procset_t set;

	if (uap->sig < 0 || uap->sig >= NSIG)
		return (EINVAL);

	if (copyin((caddr_t)uap->psp, (caddr_t)&set, sizeof (procset_t)))
		return (EFAULT);
	error = sigsendset(&set, uap->sig);
	return (error);
}

/*
 * Return system and user times.
 */

struct timesa {
	time_t	(*times)[4];
};

int
times(uap, rvp)
	register struct timesa *uap;
	rval_t *rvp;
{
	register time_t	*times;
	proc_t *p = ttoproc(curthread);
	clock_t	p_time[4];

	times = (time_t *)uap->times;
	mutex_enter(&p->p_lock);
	p_time[0] = p->p_utime;
	p_time[1] = p->p_stime;
	p_time[2] = p->p_cutime;
	p_time[3] = p->p_cstime;
	mutex_exit(&p->p_lock);

	if (copyout((caddr_t)p_time, (caddr_t)times, sizeof (time_t) * 4)) {
		return (EFAULT);
	}

	rvp->r_time = lbolt;	/* XXX */
	return (0);
}

/*
 * Profiling.
 */

struct profila {
	short	*bufbase;
	unsigned bufsize;
	unsigned pcoffset;
	unsigned pcscale;
};

/* ARGSUSED */
int
profil(uap, rvp)
	register struct profila *uap;
	rval_t *rvp;
{
	klwp_id_t lwp = ttolwp(curthread);
	struct proc *p = ttoproc(curthread);

	/* Set all profiling variables atomicly */
	mutex_enter(&p->p_lock);
	lwp->lwp_prof.pr_base = uap->bufbase;
	lwp->lwp_prof.pr_size = uap->bufsize;
	lwp->lwp_prof.pr_off = uap->pcoffset;
	lwp->lwp_prof.pr_scale = uap->pcscale;
	mutex_exit(&p->p_lock);
	return (0);
}

/*
 * Alarm clock signal.
 */
struct alarma {
	int	deltat;
};

int
alarm(uap, rvp)
	register struct alarma *uap;
	rval_t *rvp;
{
	extern void sigalarm();
	int del;

	del = untimeout(curthread->t_alarmid);
	if (del < 0)
		rvp->r_val1 = 0;
	else
		rvp->r_val1 = (del + HZ - 1) / HZ;	/* convert to seconds */
	if (uap->deltat)
		curthread->t_alarmid = timeout(sigalarm, (caddr_t)curthread,
						uap->deltat * HZ);
	return (0);
}

/*
 * Mode mask for creation of files.
 */

struct umaska {
	int	mask;
};

int
umask(uap, rvp)
	register struct umaska *uap;
	rval_t *rvp;
{
	register mode_t t;

	t = u.u_cmask;
	u.u_cmask =  (mode_t) (uap->mask & PERMMASK);
	rvp->r_val1 = (int) t;
	return (0);
}

/*
 * ulimit could be moved into a user library, as calls to getrlimit and
 * setrlimit, were it not for binary compatibility restrictions
 */

struct ulimita {
	int	cmd;
	long	arg;
};

int
ulimit(uap, rvp)
	register struct ulimita *uap;
	rval_t *rvp;
{
	proc_t *p = ttoproc(curthread);

	switch (uap->cmd) {

	case UL_GFILLIM: /* Return current file size limit. */
		rvp->r_off = (u.u_rlimit[RLIMIT_FSIZE].rlim_cur >> SCTRSHFT);
		break;

	case UL_SFILLIM: /* Set new file size limit. */
	{
		register int error = 0;
		register rlim_t lim;

		lim = uap->arg << SCTRSHFT;
		if (error = rlimit(RLIMIT_FSIZE, lim, lim)) {
			return (error);
		}
		rvp->r_off = uap->arg;
		break;
	}

	case UL_GMEMLIM: /* Return maximum possible break value. */
	{
		register struct seg *seg, *sseg;
		register struct seg *nextseg;
		register struct as *as = p->p_as;
		register caddr_t brkend;
		register caddr_t brkbase;
		uint size;

		brkend = (caddr_t) ((int)
			(p->p_brkbase + p->p_brksize + PAGEOFFSET) & PAGEMASK);

		/*
		 * Find the segment with a virtual address
		 * greater than the end of the current break.
		 */
		nextseg = NULL;
		mutex_enter(&p->p_lock);
		brkbase = (caddr_t)p->p_brkbase;
		brkend = (caddr_t)p->p_brkbase + p->p_brksize;
		mutex_exit(&p->p_lock);

		AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
		sseg = seg = as->a_segs;
		if (seg != NULL) {
			do {
				if (seg->s_base >= brkend) {
					nextseg = seg;
					break;
				}
				seg = seg->s_next;
			} while (seg != sseg);
		}

		/*
		 * We reduce the max break value (base+rlimit[DATA])
		 * if we run into another segment, the ublock or
		 * the end of memory.  We also are limited by
		 * rlimit[VMEM].
		 */
		rvp->r_off = (off_t)
			(brkbase + u.u_rlimit[RLIMIT_DATA].rlim_cur);
		if (nextseg != NULL)
			rvp->r_off = umin(rvp->r_off, (off_t)nextseg->s_base);
		AS_LOCK_EXIT(as, &as->a_lock);
		/*
		 * Also handle case where rlimit[VMEM] has been
		 * lowered below the current address space size.
		 */
		size = u.u_rlimit[RLIMIT_VMEM].rlim_cur & PAGEMASK;
		if (as->a_size < size)
			size -= as->a_size;
		else
			size = 0;
		rvp->r_off = umin(rvp->r_off, (off_t)(brkend + size));
		break;
	}

	case UL_GDESLIM: /* Return approximate number of open files */
		rvp->r_off = u.u_rlimit[RLIMIT_NOFILE].rlim_cur;
		break;

	default:
		return (EINVAL);

	}
	return (0);
}

struct rlimita {
	int	resource;
	struct rlimit *rlp;
};

/* ARGSUSED */
int
getrlimit(uap, rvp)
	register struct rlimita *uap;
	rval_t *rvp;
{
	struct rlimit rlimit;
	struct proc *p = ttoproc(curthread);

	if (uap->resource < 0 || uap->resource >= RLIM_NLIMITS) {
		return (EINVAL);
	}
	mutex_enter(&p->p_lock);
	rlimit = u.u_rlimit[uap->resource];
	mutex_exit(&p->p_lock);

	if (copyout((caddr_t)&rlimit, (caddr_t)uap->rlp,
	    sizeof (struct rlimit))) {
		return (EFAULT);
	}
	return (0);
}

/* ARGSUSED */
int
setrlimit(uap, rvp)
	register struct rlimita *uap;
	rval_t *rvp;
{
	struct rlimit rlim;
	int error;

	if (uap->resource < 0 || uap->resource >= RLIM_NLIMITS)
		return (EINVAL);
	if (copyin((caddr_t)uap->rlp, (caddr_t)&rlim, sizeof (rlim)))
		return (EFAULT);
	error = rlimit(uap->resource, rlim.rlim_cur, rlim.rlim_max);
	return (error);
}

/*
 * utssys()
 */

struct utssysa {
	union {
		char *cbuf;
		struct ustat *ubuf;
	} ub;
	union {
		int	mv;		/* for USTAT */
		int	flags;		/* for FUSERS */
	} un;
	int	type;
	char	*outbp;			/* for FUSERS */
};

/* ARGSUSED */
int
utssys(uap, rvp)
	register struct utssysa *uap;
	rval_t *rvp;
{
	register int error = 0;

	switch (uap->type) {

	case UTS_UNAME:
	{
		char *buf = uap->ub.cbuf;

		if (copyout(utsname.sysname, buf, 8)) {
			error = EFAULT;
			break;
		}
		buf += 8;
		if (subyte(buf, 0) < 0) {
			error = EFAULT;
			break;
		}
		buf++;
		if (copyout(utsname.nodename, buf, 8)) {
			error = EFAULT;
			break;
		}
		buf += 8;
		if (subyte(buf, 0) < 0) {
			error = EFAULT;
			break;
		}
		buf++;
		if (copyout(utsname.release, buf, 8)) {
			error = EFAULT;
			break;
		}
		buf += 8;
		if (subyte(buf, 0) < 0) {
			error = EFAULT;
			break;
		}
		buf++;
		if (copyout(utsname.version, buf, 8)) {
			error = EFAULT;
			break;
		}
		buf += 8;
		if (subyte(buf, 0) < 0) {
			error = EFAULT;
			break;
		}
		buf++;
		if (copyout(utsname.machine, buf, 8)) {
			error = EFAULT;
			break;
		}
		buf += 8;
		if (subyte(buf, 0) < 0) {
			error = EFAULT;
			break;
		}
		rvp->r_val1 = 1;
		break;
	}

	case UTS_USTAT:
	{
		register struct vfs *vfsp;
		struct ustat ust;
		struct statvfs stvfs;
		char *cp, *cp2;
		int i;
		extern int rf_ustat();

		/*
		 * RFS HOOK.
		 */
		if (uap->un.mv < 0)
			return (rf_ustat((dev_t)uap->un.mv, uap->ub.ubuf));

		/*
		 * Search vfs list for user-specified device.
		 */
		mutex_enter(&vfslist);
		for (vfsp = rootvfs; vfsp != NULL; vfsp = vfsp->vfs_next)
			if (vfsp->vfs_dev == uap->un.mv ||
				cmpdev(vfsp->vfs_dev) == uap->un.mv)

				break;
		mutex_exit(&vfslist);
		if (vfsp == NULL) {
			error = EINVAL;
			break;
		}
		if (error = VFS_STATVFS(vfsp, &stvfs))
			break;

		/*
		 * Think about bringing something like this back if and when
		 * the sizes of an ino_t and a ulong become different.
		 * (i.e.: the size of f_ffree in a struct statvfs and the
		 * size of f_tinode in a struct ustat)
		 *
		 *	if (stvfs.f_ffree > USHRT_MAX) {
		 *		error = EOVERFLOW;
		 *		break;
		 *	}
		 */

		ust.f_tfree = (daddr_t) (stvfs.f_bfree * (stvfs.f_frsize/512));
		ust.f_tinode = (ino_t) stvfs.f_ffree;

		cp = stvfs.f_fstr;
		cp2 = ust.f_fname;
		i = 0;
		while (i++ < sizeof (ust.f_fname))
			if (*cp != '\0')
				*cp2++ = *cp++;
			else
				*cp2++ = '\0';
		while (*cp != '\0' &&
		    (i++ < sizeof (stvfs.f_fstr) - sizeof (ust.f_fpack)))
			cp++;
		cp++;
		cp2 = ust.f_fpack;
		i = 0;
		while (i++ < sizeof (ust.f_fpack))
			if (*cp != '\0')
				*cp2++ = *cp++;
			else
				*cp2++ = '\0';
		if (copyout((caddr_t)&ust, uap->ub.cbuf, sizeof (ust)))
			error = EFAULT;
		break;
	}

	case UTS_FUSERS:
	{
		static int uts_fusers();
		return (uts_fusers(uap->ub.cbuf, uap->un.flags,
							uap->outbp, rvp));
	}

	default:
		error = EINVAL;		/* ? */
		break;
	}

	return (error);
}

/*
 * Determine the ways in which processes are using a named file or mounted
 * file system (path).  Normally return 0 with rvp->rval1 set to the number of
 * processes found to be using it.  For each of these, fill a f_user_t to
 * describe the process and its useage.  When successful, copy this list
 * of structures to the user supplied buffer (outbp).
 *
 * In error cases, clean up and return the appropriate errno.
 */

static int
uts_fusers(path, flags, outbp, rvp)
	char *path;
	int flags;
	char *outbp;
	rval_t *rvp;
{
	vnode_t *fvp = NULL;
	int error;
	extern int lookupname();

	int dofusers();

	if ((error = lookupname(path, UIO_USERSPACE, FOLLOW, NULLVPP, &fvp))
	    != 0) {
		return (error);
	}
	ASSERT(fvp);
	error = dofusers(fvp, flags, outbp, rvp);
	VN_RELE(fvp);
	return (error);
}

int
dofusers(fvp, flags, outbp, rvp)
	vnode_t *fvp;
	int flags;
	char *outbp;
	rval_t *rvp;
{
	register proc_t *prp;
	register int pcnt = 0;		/* number of f_user_t's copied out */
	int error = 0;
	register int contained = (flags == F_CONTAINED);
	register vfs_t *cvfsp;
	register int use_flag = 0;
	register int fd;
	register struct ufchunk *ufp;
	file_t *fp;
	f_user_t *fuentry, *fubuf;	/* accumulate results here */
	int i;

	if ((fuentry = fubuf =
	    (f_user_t *)kmem_alloc(v.v_proc * sizeof (f_user_t), 0)) == NULL) {
		return (ENOMEM);
	}
	if (contained && !(fvp->v_flag & VROOT)) {
		error = EINVAL;
		goto out;
	}
	if (fvp->v_count == 1)		/* no other active references */
		goto out;
	cvfsp = fvp->v_vfsp;
	ASSERT(cvfsp);

	mutex_enter(&pidlock);
	for (prp = practive; prp != NULL; prp = prp->p_next) {
		register user_t *up;

		mutex_enter(&prp->p_lock);
		if (prp->p_stat == SZOMB || prp->p_stat == SIDL) {
			mutex_exit(&prp->p_lock);
			continue;
		}

		up = PTOU(prp);
		if (up->u_cdir && (VN_CMP(fvp, up->u_cdir) || contained &&
		    up->u_cdir->v_vfsp == cvfsp)) {
			use_flag |= F_CDIR;
		}
		if (up->u_rdir && (VN_CMP(fvp, up->u_rdir) || contained &&
		    up->u_rdir->v_vfsp == cvfsp)) {
			use_flag |= F_RDIR;
		}
		if (prp->p_exec && (VN_CMP(fvp, prp->p_exec) ||
		    contained && prp->p_exec->v_vfsp == cvfsp)) {
			use_flag |= F_TEXT;
		}
		if (prp->p_trace && (VN_CMP(fvp, prp->p_trace) ||
		    contained && prp->p_trace->v_vfsp == cvfsp)) {
			use_flag |= F_TRACE;
		}
		if (prp->p_sessp && (VN_CMP(fvp, prp->p_sessp->s_vp) ||
		    contained && prp->p_sessp->s_vp &&
		    prp->p_sessp->s_vp->v_vfsp == cvfsp)) {
			use_flag |= F_TTY;
		}
		mutex_exit(&prp->p_lock);

		ufp = &(up->u_flist);
		mutex_enter(&up->u_flock);	/* get other user's lock */
		for (fd = 0, i = 0; fd < up->u_nofiles; fd++, i++) {
			if (i >= NFPCHUNK) {
				i = 0;
				ufp = ufp->uf_next;
			}
			fp = ufp->uf_ofile[i];
			if (fp == NULL)
				continue;
			/*
			 * There is no race between the fp assignment and
			 * the line below because u_flock is held.  f_vnode
			 * will not change value because we make sure that
			 * the u_ofile entry is not updated until the
			 * final value for f_vnode is acquired.
			 */
			if (fp->f_vnode &&
			    (VN_CMP(fvp, fp->f_vnode) ||
			    contained && fp->f_vnode->v_vfsp == cvfsp)) {
				use_flag |= F_OPEN;
				break;		/* we don't count fds */
			}
		}
		mutex_exit(&up->u_flock);
		/*
		 * mmap usage??
		 */
		if (use_flag) {
			fuentry->fu_pid = prp->p_pid;
			fuentry->fu_flags = use_flag;
			fuentry->fu_uid = (uid_t) prp->p_uid;
			fuentry++;
			pcnt++;
			use_flag = 0;
		}
	}
	mutex_exit(&pidlock);
	if (copyout((caddr_t)fubuf, outbp, pcnt * sizeof (f_user_t))) {
		error = EFAULT;
	}
out:
	kmem_free(fubuf, v.v_proc * sizeof (f_user_t));
	rvp->r_val1 = pcnt;
	return (error);
}


struct uname {
	struct utsname *cbuf;
};

/* ARGSUSED */
int
uname(uap, rvp)
	register struct uname *uap;
	rval_t *rvp;
{
	register int error = 0;
	register struct utsname *buf = uap->cbuf;

	if (copyout(utsname.sysname, buf->sysname, strlen(utsname.sysname)+1)) {
		error = EFAULT;
		return (error);
	}
	if (copyout(utsname.nodename, buf->nodename,
	    strlen(utsname.nodename)+1)) {
		error = EFAULT;
		return (error);
	}
	if (copyout(utsname.release, buf->release, strlen(utsname.release)+1)) {
		error = EFAULT;
		return (error);
	}
	if (copyout(utsname.version, buf->version, strlen(utsname.version)+1)) {
		error = EFAULT;
		return (error);
	}
	if (copyout(utsname.machine, buf->machine, strlen(utsname.machine)+1)) {
		error = EFAULT;
		return (error);
	}
	rvp->r_val1 = 1;
	return (error);
}

#define	UADMIN_SYNC 0
#define	UADMIN_UMOUNT 1

static void
dis_vfs(op)
	int op;
{
	register struct vfs *pvfsp, *cvfsp, *ovfsp;

	/*
	 * Note: This routine runs through the vfs list so it should
	 * be holding the vfslock.  However, it calls dounmount which
	 * calls vfs_remove which also needs to hold the vfslock.
	 * Since dis_vfs() is only called during shutdown I will assume
	 * that it is ok not to hold the vfslock.
	 */
	pvfsp = rootvfs;
	cvfsp = pvfsp->vfs_next;

	while (cvfsp != NULL) {
		ovfsp = cvfsp;

		/*
		 * No need to have cred locking because only one
		 * thread is running at this point.
		 */
		switch (op) {
		case UADMIN_SYNC:
			(void) VFS_SYNC(cvfsp, SYNC_CLOSE, CRED());
			break;
		case UADMIN_UMOUNT:
			/*
			 * If I don't get the lock then somebody is already
			 * doing a unmount so skip it.  I can't wait because
			 * I would dead lock if unmount is waiting on vfslist.
			 */
			if (vn_vfslock(cvfsp->vfs_vnodecovered) == 0)
				(void) dounmount(cvfsp, CRED());
			break;
		default:
			break;
		}

		cvfsp = pvfsp->vfs_next;
		if (cvfsp == ovfsp) {
			pvfsp = cvfsp;
			cvfsp = cvfsp->vfs_next;
		}
	}
}

/*
 * Administrivia system call.
 */

struct uadmina {
	int	cmd;
	int	fcn;
	int	mdep;
};

/*
 * Temporary non-published CPU-control interface.
 * This will go away as soon as the permanent interface is established.
 */
#define	A_START_CPU	17	/* start CPU specified by 2nd arg */
#define	A_STOP_CPU	18	/* stop CPU specified by 2nd arg */
#define	A_STAT_CPU	19	/* Get CPU status (2nd arg is ptr to flags) */
#define	A_ASSIGN_CPU	20	/* Set CPU assignment for the current thread */
#define	A_CURRENT_CPU	21	/* return current CPU */

/* ARGSUSED */
int
uadmin(uap, rvp)
	register struct uadmina *uap;
	rval_t *rvp;
{
	int error = 0;
	int locked = 0;
	extern kmutex_t ualock;
	extern int swapctl();

	/*
	 * Check cmd arg (fcn is system dependent & defaulted in mdboot())
	 * if wrong.
	 */
	switch (uap->cmd) {
	case A_SWAPCTL:		/* swapctl checks permissions itself */
		return (swapctl(uap, rvp));

	case A_SHUTDOWN:
	case A_REBOOT:
	case A_REMOUNT:
	case A_START_CPU:
	case A_STOP_CPU:
		if (!suser(CRED()))
			return (EPERM);
		break;

	case A_STAT_CPU:
	case A_ASSIGN_CPU:
	case A_CURRENT_CPU:
		break;

	default:
		return (EINVAL);
	}

	switch (uap->cmd) {
	case A_SHUTDOWN:
	case A_REBOOT:
	case A_REMOUNT:
		if (!mutex_tryenter(&ualock))
			return (0);
		locked = 1;
	}

	switch (uap->cmd) {

	case A_SHUTDOWN:
	{
		register struct proc *p1 = ttoproc(curthread);
		register struct proc *p;

		exitlwps(p1);
		proc_init->p_flag |= SNOWAIT;
		mutex_enter(&pidlock);
		p = practive;
		while (p != NULL) {
			if (p->p_exec != NULL &&	/* kernel daemons */
			    p->p_stat != SZOMB &&
			    p != proc_init &&
			    p != p1) {
				mutex_enter(&p->p_lock);
				p->p_flag |= SNOWAIT;
				if (sigismember(&p->p_sig, SIGKILL)) {
					mutex_exit(&p->p_lock);
					p = p->p_next;
				} else {
					sigtoproc(p, NULL, SIGKILL, 0);
					mutex_exit(&p->p_lock);
					cv_timedwait(&p->p_cv, &pidlock,
					    lbolt + 2*HZ);
					p = practive;
				}
			} else {
				p = p->p_next;
			}
		}
		mutex_exit(&pidlock);
		dis_vfs(UADMIN_SYNC);
		dis_vfs(UADMIN_UMOUNT);
/*
		bdwait();
*/
		(void) VFS_MOUNTROOT(rootvfs, ROOT_UNMOUNT);
		/* FALLTHROUGH */
	}

	case A_REBOOT:
	{
		mdboot(uap->cmd, uap->fcn, uap->mdep);
		/* no return expected */
		break;
	}

	case A_REMOUNT:
		/* remount root file system */
		(void) VFS_MOUNTROOT(rootvfs, ROOT_REMOUNT);
		break;

	case A_START_CPU:
		error = cpu_online(uap->fcn);
		break;

	case A_STOP_CPU:
		error = cpu_offline(uap->fcn);
		break;

	case A_STAT_CPU:
		error = cpu_status(uap->fcn, &rvp->r_val1);
		break;

	case A_ASSIGN_CPU:
		error = cpu_bind(curthread, uap->fcn, uap->mdep);
		break;

	case A_CURRENT_CPU:
		rvp->r_val1 = CPU->cpu_id;
		break;

	default:
		error = EINVAL;
	}

	if (locked)
		mutex_exit(&ualock);
	return (error);
}

struct systeminfoa {
	int command;
	char *buf;
	long count;
};

char kerb_realm[REALM_SZ];

/* ARGSUSED */
int
systeminfo(uap, rvp)
	register struct systeminfoa *uap;
	rval_t *rvp;
{
	register int error = 0;
	register int strcnt, getcnt;

	switch (uap->command) {

	case SI_SYSNAME:
		getcnt = ((strcnt = strlen(utsname.sysname)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(utsname.sysname, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_HOSTNAME:
		getcnt = ((strcnt = strlen(utsname.nodename)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(utsname.nodename, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_RELEASE:
		getcnt = ((strcnt = strlen(utsname.release)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(utsname.release, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_VERSION:
		getcnt = ((strcnt = strlen(utsname.version)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(utsname.version, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_MACHINE:
		getcnt = ((strcnt = strlen(utsname.machine)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(utsname.machine, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_ARCHITECTURE:
		getcnt = ((strcnt = strlen(architecture)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(architecture, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if ((strcnt >= uap->count) &&
		    subyte(uap->buf+uap->count-1, 0) < 0) {
			error = EFAULT;
		}
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_HW_SERIAL:
		getcnt = ((strcnt = strlen(hw_serial)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(hw_serial, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_HW_PROVIDER:
		getcnt = ((strcnt = strlen(hw_provider)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(hw_provider, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		break;

	case SI_SRPC_DOMAIN:
		getcnt = ((strcnt = strlen(srpc_domain)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(srpc_domain, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_KERB_REALM:
		getcnt = ((strcnt = strlen(kerb_realm)) >= uap->count) ?
		    uap->count : strcnt + 1;
		if (copyout(kerb_realm, uap->buf, getcnt)) {
			error = EFAULT;
			break;
		}
		if (strcnt >= uap->count &&
		    subyte(uap->buf+uap->count-1, 0) < 0)
			error = EFAULT;
		rvp->r_val1 = strcnt + 1;
		break;

	case SI_SET_HOSTNAME:
	{
		size_t		len;
		char		name[SYS_NMLN];

		if (!suser(CRED())) {
			error = EPERM;
			break;
		}

		if ((error = copyinstr(uap->buf, name, SYS_NMLN, &len)) != 0)
			break;

		/*
		 * Must be non-NULL string and string
		 * must be less than SYS_NMLN chars.
		 */
		if (len < 2 || (len == SYS_NMLN && name[SYS_NMLN-1] != '\0')) {
			error = EINVAL;
			break;
		}

		/*
		 * Copy the name into the global utsname structure.
		 */
		strcpy(utsname.nodename, name);
		rvp->r_val1 = len;
		break;
	}

	case SI_SET_SRPC_DOMAIN:
	{
		char name[SYS_NMLN];
		size_t len;

		if (!suser(CRED())) {
			error = EPERM;
			break;
		}
		if ((error = copyinstr(uap->buf, name, SYS_NMLN, &len)) != 0)
			break;
		/*
		 * If string passed in is longer than length
		 * allowed for domain name, fail.
		 */
		if (len == SYS_NMLN && name[SYS_NMLN-1] != '\0') {
			error = EINVAL;
			break;
		}
		strcpy(srpc_domain, name);
		rvp->r_val1 = len;
		break;
	}

	case SI_SET_KERB_REALM:
	{
		char name[REALM_SZ];
		size_t len;

		if (!suser(CRED())) {
			error = EPERM;
			break;
		}
		if ((error = copyinstr(uap->buf, name, REALM_SZ, &len)) != 0)
			break;
		/*
		 * If string passed in is longer than length
		 * allowed for domain name, fail.
		 */
		if (len == REALM_SZ && name[REALM_SZ-1] != '\0') {
			error = EINVAL;
			break;
		}
		strcpy(kerb_realm, name);
		rvp->r_val1 = len;
		break;
	}

	default:
		error = EINVAL;
		break;
	}

	return (error);
}

kthread_id_t idtot();

struct lwp_createa {
	ucontext_t *ucp;
	int	flags;
};

/*
 * Create a lwp.
 */
int
syslwp_create(uap, rvp)
	struct lwp_createa *uap;
	rval_t *rvp;
{
	klwp_id_t lwp;
	proc_t *p = ttoproc(curthread);
	kthread_id_t t;
	ucontext_t uc;
	k_sigset_t sigmask;
	extern void lwp_rtt();

	if (copyin((caddr_t)uap->ucp, (caddr_t)&uc, sizeof (ucontext_t)))
		return (EFAULT);

	sigutok(&uc.uc_sigmask, &sigmask);
	lwp = lwp_create(lwp_rtt, NULL, NULL, curproc, TS_STOPPED,
	    curthread->t_pri, sigmask, curthread->t_cid);

	if (lwp == NULL)
		return (EAGAIN);

	/* load the lwp's user level registers */
	bcopy((caddr_t)&uc.uc_mcontext.gregs, (caddr_t)lwp->lwp_ar0,
	    sizeof (struct regs));
	lwp->lwp_ar0[PS] = PSL_USER;
	lwp->lwp_eosys = JUSTRETURN;

	mutex_enter(&p->p_lock);
	t = lwptot(lwp);

	/*
	 * Copy the syscall arguments for the benefit of debuggers.
	 */
	t->t_sysnum = SYS_lwp_create;
	lwp->lwp_ap = lwp->lwp_arg;
	*((struct lwp_createa *)lwp->lwp_ap) = *uap;

	rvp->r_val1 = t->t_tid;
	rvp->r_val2 = 0;

	if (!(uap->flags & LWP_DETACHED))
		t->t_flag |= TWAIT;

	if (!(uap->flags & LWP_SUSPENDED))
		lwp_continue(t);

	mutex_exit(&p->p_lock);

	return (0);
}

/*
 * Exit the calling lwp
 */
/* ARGSUSED */
int
syslwp_exit(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	proc_t *p = ttoproc(curthread);

	mutex_enter(&p->p_lock);
	lwp_exit();
	/* NOTREACHED */
}

struct lwp_suspenda {
	int lwpid;
};

/*
 * Stop an lwp of the current process
 */
/* ARGSUSED */
int
syslwp_suspend(uap, rvp)
	struct lwp_suspenda *uap;
	rval_t *rvp;
{
	kthread_id_t t;
	int error;
	proc_t *p = ttoproc(curthread);

	mutex_enter(&p->p_lock);
	if (uap->lwpid == 0)
		t = curthread;
	else if ((t = idtot(p->p_tlist, uap->lwpid)) == (kthread_id_t)NULL) {
		mutex_exit(&p->p_lock);
		return (EINVAL);
	}
	error = lwp_suspend(t);
	mutex_exit(&p->p_lock);
	return (error);
}

struct lwp_continuea {
	int lwpid;
};

/* ARGSUSED */
int
syslwp_continue(uap, rvp)
	struct lwp_continuea *uap;
	rval_t *rvp;
{
	kthread_id_t t;
	int error;
	proc_t *p = ttoproc(curthread);

	mutex_enter(&p->p_lock);
	if (((t = idtot(p->p_tlist, uap->lwpid)) == (kthread_id_t)NULL)) {
		mutex_exit(&p->p_lock);
		return (EINVAL);
	}
	error = lwp_continue(t);
	mutex_exit(&p->p_lock);
	return (error);
}

struct lwp_killa {
	int	lwpid;
	int	sig;
};

/* ARGSUSED */
int
lwp_kill(uap, rvp)
	struct lwp_killa *uap;
	rval_t *rvp;
{
	k_siginfo_t info;
	int sig = uap->sig;
	kthread_t *t;
	proc_t *p = ttoproc(curthread);

	if (sig < 0 || sig >= NSIG)
		return (EINVAL);
	mutex_enter(&p->p_lock);
	if ((t = idtot(p->p_tlist, uap->lwpid)) == (kthread_t *)NULL) {
		mutex_exit(&p->p_lock);
		return (EINVAL);
	}
	if (sig == 0)
		return (0);
	struct_zero((caddr_t)&info, sizeof (info));
	info.si_signo = sig;
	info.si_code = SI_LWP;
	info.si_pid = p->p_pid;
	info.si_uid = CRED()->cr_ruid;
	sigaddq(p, t, &info, KM_SLEEP);
	mutex_exit(&p->p_lock);
	return (0);
}

struct lwp_waita {
	int	lwpid;
	int	*departed;
};

/* ARGSUSED */
int
lwp_wait(uap, rvp)
	struct lwp_waita *uap;
	rval_t *rvp;
{
	extern kmutex_t reaplock;
	kthread_t *t, *first;
	proc_t *p = curproc;
	int anyzombie = 0;
	int zombcnt;
	int found;
	int id = uap->lwpid;
	int error = 0;

	mutex_enter(&p->p_lock);
	if (id == 0) {
		found = 0;
		while (1) {
			if (p->p_lwpcnt == 1 && !p->p_zombcnt) {
				mutex_exit(&p->p_lock);
				return (EINVAL);
			}
			t = p->p_zomblist;
			zombcnt = p->p_zombcnt;
			while (zombcnt-- > 0) {
				if (!(t->t_flag & TWAITFOR)) {
					found = 1;
					break;
				}
				t = t->t_next;
			}
			if (found)
				break;
			if (!cv_wait_sig(&p->p_lwpexit, &p->p_lock)) {
				mutex_exit(&p->p_lock);
				return (EINTR);
			}
		}
	} else {
		t = idtot(p->p_tlist, id);
		/* check zombie list if not on process's p_tlist. */
		if (t == NULL) {
			error = ESRCH;
			if (t = p->p_zomblist) {
				zombcnt = p->p_zombcnt;
				first = t;
				while (zombcnt-- > 0) {
					if (t->t_tid == id) {
						error = 0;
						break;
					}
					t = t->t_next;
				}
			}
		} else if (t == curthread || !(t->t_flag & TWAIT))
			error = EINVAL;
		if (!error && (t->t_flag & TWAITFOR))
			error = EINVAL;
		if (error) {
			mutex_exit(&p->p_lock);
			return (error);
		}
		t->t_flag |= TWAITFOR;
		while (!(t->t_flag & LWPZOMB)) {
			if (!cv_wait_sig(&p->p_lwpexit, &p->p_lock)) {
				mutex_exit(&p->p_lock);
				return (EINTR);
			}
		}
	}
	/*
	 * cleanup the zombie LWP. remove it from the process's
	 * zombie list and put in onto death-row.
	 */
	if (--p->p_zombcnt == 0)
		p->p_zomblist = NULL;
	else {
		t->t_next->t_prev = t->t_prev;
		t->t_prev->t_next = t->t_next;
		if (t == p->p_zomblist)
			p->p_zomblist = t->t_next;
	}
	mutex_exit(&p->p_lock);

	t->t_next = NULL;
	t->t_prev = NULL;
	mutex_enter(&reaplock);
	t->t_flag &= ~TWAIT;
	if (t->t_state == TS_FREE)
		deathrow_enq(t);
	mutex_exit(&reaplock);

	if (copyout((char *)&t->t_tid, (char *)uap->departed, sizeof (int)))
		return (EFAULT);
	rvp->r_val1 = 0;

	return (0);
}

/*
 * The calling LWP is preempted in favor of some other LWP.
 */
void
yield()
{
	int s;
	kthread_t *t = curthread;
	klwp_t *lwp = ttolwp(t);

	s = sched_lock();
	t->t_state = TS_RUN;
	lwp->lwp_ru.nivcsw++;
	setbackdq(curthread);
	CPU->cpu_kprunrun = 0;
	CPU->cpu_runrun = 0;
	sched_unlock(s);

	swtch();
}

/* ARGSUSED */
int
lwp_self(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	rvp->r_val1 = curthread->t_tid;
	return (0);
}

struct lwp_infoa {
	timestruc_t *tvp;
};

/*
 * Get the time accounting information for the calling LWP.
 */
/* ARGSUSED */
int
lwp_info(uap, rvp)
	struct lwp_infoa *uap;
	rval_t *rvp;
{
	timestruc_t tv[2];
	klwp_t *lwp = ttolwp(curthread);

	tv[0].tv_sec = (lwp->lwp_utime) / HZ;
	tv[0].tv_nsec = ((lwp->lwp_utime) % HZ) * (NANOSEC / HZ);

	tv[1].tv_sec = (lwp->lwp_stime) / HZ;
	tv[1].tv_nsec = ((lwp->lwp_stime) % HZ) * (NANOSEC / HZ);

	if (copyout((caddr_t)&tv, (caddr_t)uap->tvp, sizeof (tv)))
		return (EFAULT);

	return (0);
}

kthread_t *
idtot(head, id)
	kthread_t * head;
	int id;
{
	kthread_t * t;

	if (id == 0)
		return (curthread);
	t = head;
	do {
		if (t->t_tid == id)
			return (t);
	} while (head != (t = t->t_forw));
	return ((kthread_t *)NULL);
}

struct sleepq lwpsleepq[NSLEEPQ];

typedef struct lwp_mutex {
	char	type:7;
	char	wanted:1;
	lock_t lock;
} lwp_mutex_t;

typedef struct lwp_cond {
	char type:7;
	char wanted:1;
} lwp_cond_t;

/*
 * Return a uniq pair of identifiers (usually vnode/offset) that corresponds
 * to 'addr'.
 */
int
get_lwpchan(as, addr, lwpchan)
	struct as *as;
	caddr_t addr;
	quad *lwpchan;
{
	struct seg *seg;
	struct segvn_data *svd;
	int offset;

top:
	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	seg = as_segat(as, addr);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (0);
	}
	SEGOP_GETVP(seg, addr, (struct vnode **)&lwpchan->val[0]);
	/*
	 * If there is no vnode associated with this addr, it must
	 * be anonymous memory from /dev/zero, tmpfs, shared mem, etc.
	 * Use the addr of the anon struct as the identifier in this case.
	 */
	if (lwpchan->val[0] == 0) {
		struct anon_map *amp;
		struct anon *ap = NULL;
		/*
		 * XXX
		 * Assume address refers to an anonymous segvn
		 * page. this is not a general solution because
		 * it is not safe to assume that SEGOP_GETVP()
		 * will return a NULL vp only for the segvn case
		 */
		svd = (struct segvn_data *)seg->s_data;
		SEGVN_LOCK_ENTER(as, &svd->lock, RW_READER);
		if ((amp = svd->amp) != NULL)
			ap = amp->anon[svd->anon_index + seg_page(seg, addr)];
		SEGVN_LOCK_EXIT(as, &svd->lock);

		/*
		 * We may have to force an anon struct to be allocated for
		 * this addr.
		 */
		if (amp == NULL || ap == NULL) {
			AS_LOCK_EXIT(as, &as->a_lock);
			if (as_fault(as->a_hat, as, (caddr_t)addr,
			    sizeof (int), F_INVAL, S_WRITE) != 0)
				return (0);
			goto top;
		}
		lwpchan->val[0] = (long)ap;
		lwpchan->val[1] = ((long)addr & PAGEOFFSET);
		ASSERT(lwpchan->val[0] != 0);
	} else {
		offset = SEGOP_GETOFFSET(seg, addr);
		lwpchan->val[1] = offset + (addr - seg->s_base);
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (1);
}

extern kmutex_t lwplock;

struct lwp_mutex_locka {
	lwp_mutex_t *lp;
};

/*
 * A lwp blocks when the mutex is set.
 */
/* XXX - not portable.  must establish mapping to user's lock. */
/* XXX - watch out for locks crossing a page boundary. */
/* ARGSUSED */
int
lwp_mutex_lock(uap, rvp)
	struct lwp_mutex_locka *uap;
	rval_t *rvp;
{
	register kthread_t *t = curthread;
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	lwp_mutex_t *lp = uap->lp;
	int error = 0;
	int wanted;
	label_t ljb;
	quad lwpchan;

	(void) new_mstate(t, LMS_USER_LOCK);
	if (on_fault(&ljb)) {
		mutex_exit(&lwplock);
		no_fault();
		return (EFAULT);
	}
	mutex_enter(&lwplock);
	wanted = lp->wanted;
	lp->wanted = 1;
	while (!lock_try(&lp->lock)) {
		sigwaiting_check(NULL);
		get_lwpchan(curproc->p_as, (caddr_t)lp, &lwpchan);
		lwp_block(&lwpchan);
		mutex_exit(&lwplock);
		if (ISSIG(t, JUSTLOOKING) || ISHOLD(p))
			setrun(t);
		swtch();
		if (ISSIG(t, FORREAL) || lwp->lwp_sysabort || ISHOLD(p)) {
			error = EINTR;
			lwp->lwp_asleep = 0;
			lwp->lwp_sysabort = 0;
			mutex_enter(&lwplock);
			wanted = lp->wanted;
			break;
		}
		lwp->lwp_asleep = 0;
		mutex_enter(&lwplock);
		wanted = lp->wanted;
		lp->wanted = 1;
	}
	lp->wanted = wanted;
	mutex_exit(&lwplock);
	no_fault();
	return (error);
}

struct lwp_mutex_unlocka {
	lwp_mutex_t *lp;
};

/*
 * unblock a lwp that is trying to acquire this mutex. the blocked
 * lwp resumes and retries to acquire the lock.
 */
/* ARGSUSED */
int
lwp_mutex_unlock(uap, rvp)
	struct lwp_mutex_unlocka *uap;
	rval_t *rvp;
{
	lwp_mutex_t *lp = uap->lp;
	quad lwpchan;
	u_char wanted;
	label_t ljb;

	if (!get_lwpchan(curproc->p_as, (caddr_t)lp, &lwpchan))
		return (EFAULT);
	if (on_fault(&ljb)) {
		mutex_exit(&lwplock);
		no_fault();
		return (EFAULT);
	}
	mutex_enter(&lwplock);
	lock_clear(&lp->lock);
	if (lp->wanted != 0) {
		lwp_release(&lwpchan, &wanted);
		lp->wanted = wanted;
	}
	mutex_exit(&lwplock);
	no_fault();
	return (0);
}

struct lwp_cond_waita {
	lwp_cond_t *cv;
	lwp_mutex_t *mp;
	timestruc_t *ts;
};

/*
 * lwp_cond_wait() has three arguments, a pointer to a condition variable,
 * a pointer to a mutex, and a pointer to a timeval for a timed wait.
 * The kernel puts the LWP to sleep on a unique 64 bit int called a
 * LWPCHAN.  The LWPCHAN is the concatenation of a vnode and a offset
 * which represents a physical memory address.  In this case, the
 * LWPCHAN used is the physical address of the condition variable.
 */
/* ARGSUSED */
int
lwp_cond_wait(uap, rvp)
	struct lwp_cond_waita *uap;
	rval_t *rvp;
{
	lwp_cond_t *cv = uap->cv;	/* pointer to user's cond variable */
	lwp_mutex_t *mp = uap->mp;	/* pointer to user level mutex */
	timestruc_t ts;			/* timed wait value */
	struct timeval	tv;
	kthread_t *t = curthread;
	klwp_t *lwp = ttolwp(t);
	proc_t *p = ttoproc(t);
	quad lwpchan, lwpchan2;
	caddr_t timedwait;
	u_char wanted;
	int error = 0;
	int id = 0;	/* timeout's id */
	long tim;
	label_t ljb;

	(void) new_mstate(t, LMS_USER_LOCK);
	if ((timedwait = (caddr_t)uap->ts) != NULL &&
	    copyin(timedwait, (caddr_t)&ts, sizeof (timestruc_t)))
		return (EFAULT);

	/* convert user level condition variable, "cv", to a unique LWPCHAN. */
	if (!get_lwpchan(p->p_as, (caddr_t)cv, &lwpchan))
		return (EFAULT);
	/* convert user level mutex, "mp", to a unique LWPCHAN */
	if (!get_lwpchan(p->p_as, (caddr_t)mp, &lwpchan2))
		return (EFAULT);
	if (on_fault(&ljb)) {
		mutex_exit(&lwplock);
		no_fault();
		return (EFAULT);
	}
	if (timedwait) {
		tv.tv_sec = ts.tv_sec;
		tv.tv_usec = ts.tv_nsec/1000;
		tim = tv.tv_sec * hz + (tv.tv_usec * hz)/1000000;
		id = abstimeout((void (*)())setrun, (caddr_t)t, &tim);
	}
	sigwaiting_check(NULL);
	/*
	 * lwplock must be acquired before the LWP blocks because the
	 * LWP mustn't block after being put on the LWP sleep queue.
	 */
	mutex_enter(&lwplock);
	/*
	 * put the LWP to sleep on the condtion variable's LWPCHAN.
	 */
	cv->wanted = 1;
	lwp_block(&lwpchan);
	/*
	 * "mp" is the mutex that protects condtion variable "cv".
	 * this mutex is released becuase the LWP is on its sleep queue.
	 */
	lock_clear(&mp->lock);
	if (mp->wanted != 0) {
		lwp_release(&lwpchan2, &wanted);
		mp->wanted = wanted;
	}
	mutex_exit(&lwplock);
	no_fault();
	if (ISSIG(t, JUSTLOOKING) || ISHOLD(p) || (timedwait && tim <= lbolt)) {
		if (timedwait && tim > lbolt)
			untimeout(id);
		timedwait = NULL;
		setrun(t);
	}
	swtch();
	if (timedwait)
		id = untimeout(id);
	if (ISSIG(t, FORREAL) || lwp->lwp_sysabort || ISHOLD(p))
		error = EINTR;
	else if (id == -1)
		error = ETIME;
	lwp->lwp_asleep = 0;
	lwp->lwp_sysabort = 0;
	/* mutex is re-aquired by caller */
	return (error);
}

struct lwp_cond_signala {
	lwp_cond_t *cv;
};

/*
 * wakeup one lwp that's blocked on this condition variable.
 */
/* ARGSUSED */
int
lwp_cond_signal(uap, rvp)
	struct lwp_cond_signala *uap;
	rval_t *rvp;
{
	lwp_cond_t *cv = uap->cv;
	quad lwpchan;
	u_char wanted;
	label_t ljb;

	if (on_fault(&ljb)) {
		no_fault();
		return (EFAULT);
	}
	if (cv->wanted) {
		if (!get_lwpchan(curproc->p_as, (caddr_t)cv, &lwpchan)) {
			no_fault();
			return (EFAULT);
		}
		lwp_release(&lwpchan, &wanted);
		cv->wanted = wanted;
	}
	no_fault();
	return (0);
}

struct lwp_cond_broadcasta {
	lwp_cond_t *cv;
};

/*
 * wakeup every lwp that's blocked on this condition variable.
 */
/* ARGSUSED */
int
lwp_cond_broadcast(uap, rvp)
	struct lwp_cond_broadcasta *uap;
	rval_t *rvp;
{
	lwp_cond_t *cv = uap->cv;
	quad lwpchan;
	label_t ljb;

	if (on_fault(&ljb)) {
		no_fault();
		return (EFAULT);
	}
	if (cv->wanted) {
		if (!get_lwpchan(curproc->p_as, (caddr_t)cv, &lwpchan)) {
			no_fault();
			return (EFAULT);
		}
		lwp_release_all(&lwpchan);
		cv->wanted = 0;
	}
	no_fault();
	return (0);
}

typedef struct {
	short count;
	short blocked;
} lwp_sema_t;

struct lwp_sema_pa {
	lwp_sema_t *sp;
};

/* ARGSUSED */
int
lwp_sema_p(uap, rvp)
	struct lwp_sema_pa *uap;
	rval_t *rvp;
{
	register kthread_t *t;
	register klwp_t *lwp;
	register proc_t *p;
	lwp_sema_t *sp = uap->sp;
	int error = 0;
	label_t ljb;
	quad lwpchan;

	if (on_fault(&ljb)) {
		mutex_exit(&lwplock);
		no_fault();
		return (EFAULT);
	}
	t = curthread;
	mutex_enter(&lwplock);
	if (sp->count == 0) {
		p = curproc;
		lwp = ttolwp(t);
		sigwaiting_check(NULL);
		get_lwpchan(p->p_as, (caddr_t)sp, &lwpchan);
		lwp_block(&lwpchan);
		sp->blocked = 1;
		mutex_exit(&lwplock);
		if (ISSIG(t, JUSTLOOKING) || ISHOLD(p))
			setrun(t);
		swtch();
		if (ISSIG(t, FORREAL) || lwp->lwp_sysabort || ISHOLD(p))
			error = EINTR;
		lwp->lwp_asleep = 0;
		lwp->lwp_sysabort = 0;
		no_fault();
		return (error);
	} else {
		sp->count--;
		mutex_exit(&lwplock);
	}
	no_fault();
	return (0);
}

struct lwp_sema_va {
	lwp_sema_t *sp;
};

/* ARGSUSED */
int
lwp_sema_v(uap, rvp)
	struct lwp_sema_pa *uap;
	rval_t *rvp;
{
	register kthread_t *t;
	register klwp_t *lwp;
	register proc_t *p;
	u_char wanted;
	lwp_sema_t *sp = uap->sp;
	int error = 0;
	label_t ljb;
	quad lwpchan;

	if (on_fault(&ljb)) {
		mutex_exit(&lwplock);
		no_fault();
		return (EFAULT);
	}
	mutex_enter(&lwplock);
	if (sp->blocked) {
		get_lwpchan(curproc->p_as, (caddr_t)sp, &lwpchan);
		if (!lwp_release(&lwpchan, &wanted))
			sp->count++;
		else
			sp->blocked = wanted;
	} else {
		sp->count++;
	}
	mutex_exit(&lwplock);
	no_fault();
	return (0);
}

struct sleepq *
lwpsqhash(lwpchan)
	quad *lwpchan;
{
	return (&lwpsleepq[(lwpchan->val[0] >> 8) & (NSLEEPQ - 1)]);
}

lwp_block(lwpchan)
	quad *lwpchan;
{
	register proc_t *p = curproc;
	register klwp_t *lwp = ttolwp(curthread);
	register struct sleepq *spq;
	int s;

	/*
	 * Put the lwp in an orderly state for debugging,
	 * just as though it stopped on a /proc request.
	 */
	prstop(lwp, PR_REQUESTED, 0);

	mutex_enter(&p->p_lock);
	s = sched_lock();
	curthread->t_schedflag |= WAKEABLE;
	LWPCHAN(curthread)->val[0] = lwpchan->val[0];
	LWPCHAN(curthread)->val[1] = lwpchan->val[1];
	curthread->t_state = TS_SLEEP;
	lwp->lwp_asleep = 1;
	lwp->lwp_sysabort = 0;
	lwp->lwp_ru.nvcsw++;
	(void) new_mstate(curthread, LMS_SLEEP);
	spq = lwpsqhash(lwpchan);
	sleepq_insert(spq, curthread);
	sched_unlock(s);
	mutex_exit(&p->p_lock);
}

int
lwp_release(lwpchan, wanted)
	quad *lwpchan;
	u_char *wanted;
{
	register struct sleepq *spq;
	register kthread_id_t tp;
	register kthread_id_t *tpp;
	int s;

	s = sched_lock();
	spq = lwpsqhash(lwpchan);
	tpp = &spq->sq_first;
	while ((tp = *tpp) != NULL) {
		if (LWPCHAN(tp)->val[0] == lwpchan->val[0] &&
		    LWPCHAN(tp)->val[1] == lwpchan->val[1]) {
			if ((*tpp = tp->t_link) == NULL) {
				*wanted = 0;
			} else
				*wanted = iswanted(tp->t_link, lwpchan);
			tp->t_wchan0 = 0;
			tp->t_wchan = NULL;
			tp->t_link = 0;
			tp->t_state = TS_RUN;
			tp->t_schedflag &= ~WAKEABLE;
			ttoproc(tp)->p_lwpblocked--;
			CL_WAKEUP(tp);
			sched_unlock(s);
			return (1);
		}
		tpp = &tp->t_link;
	}
	sched_unlock(s);
	return (0);
}

lwp_release_all(lwpchan)
	quad *lwpchan;
{
	register struct sleepq *spq;
	register kthread_id_t tp;
	register kthread_id_t *tpp;
	int s;

	s = sched_lock();
	spq = lwpsqhash(lwpchan);
	tpp = &spq->sq_first;
	while ((tp = *tpp) != NULL) {
		if (LWPCHAN(tp)->val[0] == lwpchan->val[0] &&
		    LWPCHAN(tp)->val[1] == lwpchan->val[1]) {
			*tpp = tp->t_link;
			tp->t_schedflag &= ~WAKEABLE;
			tp->t_wchan0 = 0;
			tp->t_wchan = NULL;
			tp->t_link = 0;
			tp->t_state = TS_RUN;
			ttoproc(tp)->p_lwpblocked--;
			CL_WAKEUP(tp);
			continue;
		}
		tpp = &tp->t_link;
	}
	sched_unlock(s);
}

int
iswanted(t, lwpchan)
	kthread_id_t t;
	quad *lwpchan;
{
	ASSERT(SCHEDLOCK_HELD());

	if (t == NULL)
		t = lwpsqhash(lwpchan)->sq_first;
	for (; t != NULL; t = t->t_link) {
		if (LWPCHAN(t)->val[0] == lwpchan->val[0] &&
		    LWPCHAN(t)->val[1] == lwpchan->val[1]) {
			return (1);
		}
	}
	return (0);
}
