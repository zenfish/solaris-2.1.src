/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)priocntl.c	1.24	92/10/14 SMI"	/* from SVr4.0 1.15 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/psw.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/pcb.h>
#include <sys/user.h>
#include <sys/immu.h>
#include <sys/systm.h>
#include <sys/sysinfo.h>
#include <sys/var.h>
#include <sys/errno.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/procset.h>
#include <sys/debug.h>
#include <sys/inline.h>
#include <sys/priocntl.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <sys/ts.h>
#include <sys/tspriocntl.h>
#include <sys/modctl.h>
#include <sys/t_lock.h>

/*
 * Structure used to pass arguments to the priocntlsys() function.
 */
struct priocntlargs {
	int		pc_version;
	procset_t	*psp;
	int		cmd;
	caddr_t		arg;
};

/*
 * Structure used to pass arguments to the proccmp() function.
 * The arguments must be passed in a structure because proccmp()
 * is called indirectly through the dotoprocs() function which
 * will only pass through a single one word argument.
 */
struct pcmpargs {
	id_t	*pcmp_cidp;
	int	*pcmp_cntp;
	kthread_id_t	*pcmp_retthreadp;
};

/*
 * Structure used to pass arguments to the setparms() function
 * which is called indirectly through dotoprocs().
 */
struct stprmargs {
	struct pcparms	*stp_parmsp;	/* pointer to parameters */
	int		stp_error;	/* some errors returned here */
};


static int	proccmp(proc_t	*, struct pcmpargs	*);
static int	setparms(proc_t	*, struct stprmargs	*);
extern int	threadcmp(struct pcmpargs	*, kthread_id_t);

/*
 * The priocntl system call.
 */
int
priocntlsys(uap, rvp)
register struct priocntlargs	*uap;
rval_t				*rvp;
{
	pcinfo_t		pcinfo;
	pcparms_t		pcparms;
	pcadmin_t		pcadmin;
	procset_t		procset;
	struct stprmargs	stprmargs;
	struct pcmpargs		pcmpargs;
	int			count;
	kthread_id_t		retthreadp;
	register proc_t		*initpp;
	register int		clnullflag;
	register int		error = 0;
	register int		error1 = 0;
	extern int 		loaded_classes;
	extern kmutex_t		ualock;
	proc_t			*pt;
	kthread_id_t		tp;
	extern kmutex_t		class_lock;
	extern int	scheduler_load(char *, sclass_t *);

	/*
	 * First just check the version number. Right now there
	 * is only one version we know about and support.  If we
	 * get some other version number from the application it
	 * may be that the application was built with some future
	 * version and is trying to run on an old release of the
	 * system (that's us).  In any case if we don't recognize
	 * the version number all we can do is return error.
	 */
	if (uap->pc_version != PC_VERSION)
		return (EINVAL);


	switch (uap->cmd) {

	case PC_GETCID:

		/*
		 * If the arg pointer is NULL, the user just wants to know
		 * the number of classes. If non-NULL, the pointer should
		 * point to a valid user pcinfo buffer.
		 * In the dynamic world we need to return the number
		 * of loaded classes, not the max number of
		 * available classes that can be loaded.
		 */
		if (uap->arg == NULL) {
			rvp->r_val1 = loaded_classes;
			break;
		} else {
			if (copyin(uap->arg, (caddr_t)&pcinfo, sizeof (pcinfo)))
				return (EFAULT);
		}

		/*
		 * Get the class ID corresponding to user supplied name.
		 */
		error = getcid(pcinfo.pc_clname, &pcinfo.pc_cid);
		if (error)
			return (error);

		/*
		 * Can't get info about the sys class.
		 */
		if (pcinfo.pc_cid == 0)
			return (EINVAL);

		/*
		 * Get the class specific information.
		 * we MUST make sure that the class has not already
		 * been unloaded before we try the CL_GETCLINFO.
		 * If it has then we need to load it.
		 */
		error =
		    scheduler_load(pcinfo.pc_clname, &sclass[pcinfo.pc_cid]);
		if (error)
			return (error);
		error = CL_GETCLINFO(&sclass[pcinfo.pc_cid], pcinfo.pc_clinfo);
		if (error)
			return (error);

		if (copyout((caddr_t)&pcinfo, uap->arg, sizeof (pcinfo)))
			return (EFAULT);

		rvp->r_val1 = loaded_classes;

		break;

	case PC_GETCLINFO:

		/*
		 * If the arg pointer is NULL, the user just wants to know
		 * the number of classes. If non-NULL, the pointer should
		 * point to a valid user pcinfo buffer.
		 */
		if (uap->arg == NULL) {
			rvp->r_val1 = loaded_classes;
			break;
		} else {
			if (copyin(uap->arg, (caddr_t)&pcinfo, sizeof (pcinfo)))
				return (EFAULT);
		}

		if (pcinfo.pc_cid >= loaded_classes || pcinfo.pc_cid < 1)
			return (EINVAL);

		bcopy(sclass[pcinfo.pc_cid].cl_name, pcinfo.pc_clname,
			PC_CLNMSZ);

		/*
		 * Get the class specific information.
		 * we MUST make sure that the class has not already
		 * been unloaded before we try the CL_GETCLINFO.
		 * If it has then we need to load it.
		 */
		error =
		    scheduler_load(pcinfo.pc_clname, &sclass[pcinfo.pc_cid]);
		if (error)
			return (error);
		error = CL_GETCLINFO(&sclass[pcinfo.pc_cid], pcinfo.pc_clinfo);
		if (error)
			return (error);

		if (copyout((caddr_t)&pcinfo, uap->arg, sizeof (pcinfo)))
			return (EFAULT);

		rvp->r_val1 = loaded_classes;

		break;

	case PC_SETPARMS:
		if (copyin(uap->arg, (caddr_t)&pcparms, sizeof (pcparms)))
			return (EFAULT);

		/*
		 * First check the validity of the parameters
		 * we got from the user.  We don't do any permissions
		 * checking here because it's done on a per thread
		 * basis by parmsset().
		 */
		error = parmsin(&pcparms, NULL, NULL);
		if (error)
			return (error);

		/*
		 * Get the procset from the user.
		 */
		if (copyin((caddr_t)uap->psp, (caddr_t)&procset,
		    sizeof (procset)))
			return (EFAULT);

		/*
		 * For performance we do a quick check here to catch common
		 * cases where the current thread is the only one in the
		 * set.  In such cases we can call parmsset() directly,
		 * avoiding the relatively lengthy path through dotoprocs().
		 */
		if (cur_inset_only(&procset) == B_TRUE) {
			/* do a single LWP */
			if ((procset.p_lidtype == P_LWPID) ||
					(procset.p_ridtype == P_LWPID)) {
				mutex_enter(&curproc->p_lock);
				error = parmsset(&pcparms, curthread);
				mutex_exit(&curproc->p_lock);
			} else {
			/* do the entire process otherwise */
				stprmargs.stp_parmsp = &pcparms;
				stprmargs.stp_error = 0;
				error = setparms(curproc, &stprmargs);
			}
			if (error == 0 && stprmargs.stp_error != 0)
				error = stprmargs.stp_error;
			if (error)
				return (error);
		} else {
			stprmargs.stp_parmsp = &pcparms;
			stprmargs.stp_error = 0;

			error1 = error = ESRCH;

			/*
			 * The dotoprocs() call below will cause setparms()
			 * to be called for each thread in the specified
			 * procset. setparms() will in turn call parmsset()
			 * (which does the real work).
			 */
			if ((procset.p_lidtype != P_LWPID) ||
				(procset.p_ridtype != P_LWPID)) {
				error1 = dotoprocs(&procset, setparms,
						(char *)&stprmargs);
			}

			/*
			 * take care of the case when any of the
			 * operands happen to be LWP's
			 */

			if ((procset.p_lidtype == P_LWPID) ||
				(procset.p_ridtype == P_LWPID)) {
				error = dotolwp(&procset, parmsset,
					    (char *)&pcparms);
			}

			/*
			 * If setparms() encounters a permissions error for
			 * one or more of the threads it returns EPERM in
			 * stp_error so dotoprocs() will continue through
			 * the thread set.  If dotoprocs() returned an error
			 * above, it was more serious than permissions and
			 * dotoprocs quit when the error was encountered.
			 * We return the more serious error if there was one,
			 * otherwise we return EPERM if we got that back.
			 */

			if (error1 != ESRCH) {
				error = error1;
			}
			if (error == 0 && stprmargs.stp_error != 0)
				error = stprmargs.stp_error;
		}
		break;

	case PC_GETPARMS:
		if (copyin(uap->arg, (caddr_t)&pcparms, sizeof (pcparms)))
			return (EFAULT);

		if (pcparms.pc_cid >= loaded_classes ||
		    (pcparms.pc_cid < 1 && pcparms.pc_cid != PC_CLNULL))
			return (EINVAL);

		if (copyin((caddr_t)uap->psp, (caddr_t)&procset,
		    sizeof (procset)))
			return (EFAULT);

		/*
		 * Check to see if the current thread is the only one
		 * in the set. If not we must go through the whole set
		 * to select a thread.
		 */
		if (cur_inset_only(&procset) == B_TRUE) {
			/* do a single LWP */
			if ((procset.p_lidtype == P_LWPID) ||
					(procset.p_ridtype == P_LWPID)) {
				if (pcparms.pc_cid != PC_CLNULL &&
				    pcparms.pc_cid != curthread->t_cid)

				/*
				 * Specified thread not in specified class.
				 */
					return (ESRCH);
				else {
					mutex_enter(&curproc->p_lock);
					retthreadp = curthread;
				}
			} else {
				count = 0;
				retthreadp = NULL;
				pcmpargs.pcmp_cidp = &pcparms.pc_cid;
				pcmpargs.pcmp_cntp = &count;
				pcmpargs.pcmp_retthreadp = &retthreadp;
				/*
				 * Specified thread not in specified class.
				 */
				if (pcparms.pc_cid != PC_CLNULL &&
				    pcparms.pc_cid != curthread->t_cid)
					return (ESRCH);
				error = proccmp(curproc, &pcmpargs);
				if (error) {
					if (retthreadp != NULL)
						mutex_exit(&(curproc->p_lock));
					return (error);
				}
			}
		} else {
			/*
			 * get initpp early to avoid lock ordering problems
			 * (we cannot get pidlock while holding any p_lock).
			 */
			mutex_enter(&pidlock);
			initpp = prfind(P_INITPID);
			mutex_exit(&pidlock);
			ASSERT(initpp != NULL);

			/*
			 * Select the thread (from the set) whose
			 * parameters we are going to return.  First we
			 * set up some locations for return values, then
			 * we call proccmp() indirectly through dotoprocs().
			 * proccmp() will call a class specific routine which
			 * actually does the selection.  To understand how
			 * this works take a careful look at the code below,
			 * the dotoprocs() function, the proccmp() function,
			 * and the class specific cl_proccmp() functions.
			 */
			if (pcparms.pc_cid == PC_CLNULL)
				clnullflag = 1;
			else
				clnullflag = 0;
			count = 0;
			retthreadp = NULL;
			pcmpargs.pcmp_cidp = &pcparms.pc_cid;
			pcmpargs.pcmp_cntp = &count;
			pcmpargs.pcmp_retthreadp = &retthreadp;
			error1 = error = ESRCH;

			if ((procset.p_lidtype != P_LWPID) ||
					(procset.p_ridtype != P_LWPID)) {
				error1 = dotoprocs(&procset, proccmp,
						(char *)&pcmpargs);
			}

			/*
			 * take care of combination of LWP and process
			 * set case in a procset
			 */

			if ((procset.p_lidtype == P_LWPID) ||
					(procset.p_ridtype == P_LWPID)) {
				error = dotolwp(&procset, threadcmp,
					    (char *)&pcmpargs);
			}

			if ((retthreadp != curthread) &&
					MUTEX_HELD(&(curproc)->p_lock))
				mutex_exit(&(curproc)->p_lock);
			if (retthreadp != NULL)
			    ASSERT(MUTEX_HELD(&(ttoproc(retthreadp)->p_lock)));
			if (error1 != ESRCH) {
				error = error1;
			}
			if (error) {
				if (retthreadp != NULL)
				    mutex_exit(&(ttoproc(retthreadp)->p_lock));
				return (error);
			}
			/*
			 * dotoprocs() ignores the init process if it is
			 * in the set, unless it was the only process found.
			 * Since we are getting parameters here rather than
			 * setting them, we want to make sure init is not
			 * excluded if it is in the set.
			 */
			if (procinset(initpp, &procset) &&
				ttoproc(retthreadp) != initpp)
				(void) proccmp(initpp, &pcmpargs);

			/*
			 * If dotoprocs returned success it found at least
			 * one thread in the set.  If proccmp() failed to
			 * select a thread it is because the user specified
			 * a class and none of the threads in the set
			 * belonged to that class.
			 */
			if (retthreadp == NULL) {
				ASSERT(clnullflag == 0);
				return (ESRCH);
			}

			/*
			 * User can only use PC_CLNULL with one thread in set.
			 */
			if (clnullflag && count > 1)
				return (EINVAL);
		}

		if (retthreadp != NULL)
			ASSERT(MUTEX_HELD(&(ttoproc(retthreadp)->p_lock)));
		/*
		 * We've selected a thread so now get the parameters.
		 */
		parmsget(retthreadp, &pcparms);

		/*
		 * Prepare to return parameters to the user
		 */
		error = parmsout(&pcparms, retthreadp);
		if (error) {
			mutex_exit(&(ttoproc(retthreadp)->p_lock));
			return (error);
		}

		if (copyout((caddr_t)&pcparms, uap->arg, sizeof (pcparms))) {
			mutex_exit(&(ttoproc(retthreadp)->p_lock));
			return (EFAULT);
		}

		/*
		 * And finally, return the tid of the selected thread.
		 */
		rvp->r_val1 = ttoproc(retthreadp)->p_pid;
		mutex_exit(&(ttoproc(retthreadp)->p_lock));

		break;

	case PC_ADMIN:
		if (copyin(uap->arg, (caddr_t)&pcadmin, sizeof (pcadmin_t)))
			return (EFAULT);

		if (pcadmin.pc_cid >= loaded_classes ||
		    pcadmin.pc_cid < 1)
			return (EINVAL);

		/*
		 * Have the class do whatever the user is requesting.
		 */
		mutex_enter(&ualock);
		error = CL_ADMIN(&sclass[pcadmin.pc_cid], pcadmin.pc_cladmin,
				CRED());
		mutex_exit(&ualock);
		break;

	default:
		error = EINVAL;
		break;
	}
	return (error);
}


struct niceargs {
	int	niceness;
};

/*
 * We support the nice system call for compatibility although
 * the priocntl system call supports a superset of nice's functionality.
 * We support nice only for time sharing threads.  It will fail
 * if called by a thread from another class.
 * The code below is an aberration.  Class independent kernel code
 * (such as this) should never require specific knowledge of any
 * particular class.  An alternative would be to add a CL_NICE
 * function call to the class switch and require all classes other than
 * time sharing to implement a class specific nice function which simply
 * returns EINVAL.  This would be even uglier than the approach we have
 * chosen below.
 */

int
nice(uap, rvp)
register struct niceargs	*uap;
rval_t				*rvp;
{
	int error = 0;
	int err, retval;
	kthread_id_t t;

	mutex_enter(&curproc->p_lock);
	t = curproc->p_tlist;
	do {
		if (t->t_flag & LWPEXIT)
			continue;
		err = donice(t, CRED(), uap->niceness, &retval);
		if (error == 0)
			error = err;
	} while ((t = t->t_forw) != curproc->p_tlist);
	mutex_exit(&curproc->p_lock);
	rvp->r_val1 = retval;
	return (error);
}

extern void	ts_donice();

int
donice(t, cr, incr, retvalp)
	kthread_id_t	t;
	cred_t		*cr;
	int		incr;
	int		*retvalp;
{

	/*
	 * Check that the class is time-sharing.
	 */
	if (strcmp(sclass[t->t_cid].cl_name, "TS") != 0)
		/*
		 * Process from some class other than time-sharing.
		 */
		return (EINVAL);

	if ((incr < 0 || incr > 2 * NZERO) && !suser(cr))
		return (EPERM);

	/*
	 * Call the time-sharing class to take care of
	 * all the time-sharing specific stuff.
	 */
	ts_donice(t, incr, retvalp);

	return (0);
}


/*
 * The proccmp() function is part of the implementation of the
 * PC_GETPARMS command of the priocntl system call.  This function
 * works with the system call code and with the class specific
 * cl_proccmp() function to select one thread from a specified
 * procset based on class specific criteria. proccmp() is called
 * indirectly from the priocntl code through the dotoprocs function.
 * Basic strategy is dotoprocs() calls us once for each thread in
 * the set.  We in turn call the class specific function to compare
 * the current thread from dotoprocs to the "best" (according to
 * the class criteria) found so far.  We keep the "best" thread
 * in *pcmp_retprocpp.
 */
static int
proccmp(pp, argp)
	proc_t		*pp;
	struct pcmpargs	*argp;
{
	kthread_id_t		tx, ty;

	(*argp->pcmp_cntp)++;	/* Increment count of procs in the set */

	mutex_enter(&pp->p_lock);
	for (ty = tx = pp->p_tlist; tx->t_forw != pp->p_tlist;
				tx = tx->t_forw) {
		if (CL_PROCCMP(tx, tx->t_forw) <= 0)
			ty = tx->t_forw;
	}
	if (*argp->pcmp_retthreadp == NULL) {

		/*
		 * First time through for this set.
		 * keep the mutex held. He might be the one!
		 */
		*argp->pcmp_cidp = ty->t_cid;
		*argp->pcmp_retthreadp = ty;
		return (0);
	} else {
		tx = *argp->pcmp_retthreadp;
		if (CL_PROCCMP(ty, tx) <= 0) {
			mutex_exit(&pp->p_lock);
			return (0);
		}
		mutex_exit(&(ttoproc(tx)->p_lock));
	}

	*argp->pcmp_cidp = ty->t_cid;
	*argp->pcmp_retthreadp = ty;
	return (0);
}


int
threadcmp(argp, tp)
	struct	 pcmpargs	*argp;
	register kthread_id_t 	tp;
{
	register kthread_id_t	tx;
	register proc_t		*pp;

	ASSERT(MUTEX_HELD(&(ttoproc(tp))->p_lock));

	(*argp->pcmp_cntp)++;   /* Increment count of procs in the set */
	if (*argp->pcmp_retthreadp == NULL) {
		/*
		 * First time through for this set.
		 */
		*argp->pcmp_cidp = tp->t_cid;
		*argp->pcmp_retthreadp = tp;
		return (0);
	} else {
		tx = *argp->pcmp_retthreadp;
		if (CL_PROCCMP(tp, tx) <= 0) {
			return (0);
		}
		pp = ttoproc(tx);
		ASSERT(MUTEX_HELD(&pp->p_lock));
		if (pp != curproc) {
			mutex_exit(&pp->p_lock);
		}
	}

	*argp->pcmp_cidp = tp->t_cid;
	*argp->pcmp_retthreadp = tp;
	return (0);
}


/*
 * The setparms() function is called indirectly by priocntlsys()
 * through the dotoprocs() function.  setparms() acts as an
 * intermediary between dotoprocs() and the parmsset() function,
 * calling parmsset() for each thread in the set and handling
 * the error returns on their way back up to dotoprocs().
 */
static int
setparms(targpp, stprmp)
register proc_t			*targpp;
register struct stprmargs	*stprmp;
{
	register int	error = 0;
	register kthread_id_t t;
	int err;

	mutex_enter(&targpp->p_lock);
	t = targpp->p_tlist;
	do {
		err = parmsset(stprmp->stp_parmsp, t);
		if (error == 0)
			error = err;
	} while ((t = t->t_forw) != targpp->p_tlist);
	mutex_exit(&targpp->p_lock);
	if (error) {
		if (error == EPERM) {
			stprmp->stp_error = EPERM;
			return (0);
		} else {
			return (error);
		}
	} else
		return (0);
}
