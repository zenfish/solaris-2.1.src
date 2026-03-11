/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)rt.c	1.28	92/10/12 SMI"	/* from SVr4.0 1.22 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/psw.h>
#include <sys/pcb.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/priocntl.h>
#include <sys/class.h>
#include <sys/disp.h>
#include <sys/procset.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/rt.h>
#include <sys/rtpriocntl.h>
#include <sys/kmem.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/cpuvar.h>

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern void rt_init();

static struct sclass csw = {
	"RT",
	rt_init,
	0
};

extern struct mod_ops mod_schedops;

/*
 * Module linkage information for the kernel.
 */
static struct modlsched modlsched = {
	&mod_schedops, "realtime scheduling class", &csw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlsched, NULL
};

static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	if (module_keepcnt != 0)
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}


/*
 * Class specific code for the real-time class
 */

/*
 * Extern declarations for variables defined in the rt master file
 */
#define	RTMAXPRI 59
#define	RTNPROCS 60

rtdpent_t *rt_dptbl;	  /* real-time dispatcher parameter table */

pri_t rt_maxpri = RTMAXPRI;	/* maximum real-time priority */
int rt_nprocs = RTNPROCS;

#define	RTPMEMSZ	1024	/* request size for rtproc memory allocation */
#define	NANOSEC		1000000000

void		rt_init(id_t, int, classfuncs_t **, pri_t *);
static int	rt_admin(), rt_enterclass(), rt_fork(), rt_getclinfo();
static int	rt_nosys(), rt_parmsin(), rt_parmsout(), rt_parmsset();
static int	rt_proccmp();
static void	rt_exitclass(), rt_forkret(), rt_getglobpri(), rt_nullsys();
static void	rt_parmsget(), rt_preempt(), rt_setrun(), rt_sleep();
static void	rt_stop(), rt_swapin(), rt_swapout(), rt_tick(), rt_wakeup();


static id_t	rt_cid;		/* real-time class ID */
static rtproc_t	rt_plisthead;	/* dummy rtproc at head of rtproc list */
static int	rt_nanoperhz;
kmutex_t	rt_dptblock;	/* protects realtime dispatch table */
extern rtdpent_t *rt_getdptbl();

static struct classfuncs rt_classfuncs = {
	/* class ops */
	rt_admin,
	rt_getclinfo,
	rt_getglobpri,
	rt_parmsin,
	rt_parmsout,
	/* thread ops */
	rt_enterclass,
	rt_exitclass,
	rt_fork,
	rt_forkret,
	rt_parmsget,
	rt_parmsset,
	rt_proccmp,
	rt_stop,
	rt_swapin,
	rt_swapout,
	rt_nullsys,
	rt_preempt,
	rt_setrun,
	rt_sleep,
	rt_tick,
	rt_wakeup,
};

/*
 * Real-time class initialization. Called by dispinit() at boot time.
 * We can ignore the clparmsz argument since we know that the smallest
 * possible parameter buffer is big enough for us.
 */
/* ARGSUSED */
void
rt_init(cid, clparmsz, clfuncspp, maxglobprip)
id_t		cid;
int		clparmsz;
classfuncs_t	**clfuncspp;
pri_t		*maxglobprip;
{

	rt_dptbl = rt_getdptbl();
	rt_cid = cid;	/* Record our class ID */

	/*
	 * Initialize the rtproc list.
	 */
	rt_plisthead.rt_next = rt_plisthead.rt_prev = &rt_plisthead;

	/*
	 * compute conversion from nanoseconds to ticks
	 */
	rt_nanoperhz = NANOSEC / hz;

	/*
	 * We're required to return a pointer to our classfuncs
	 * structure and the highest global priority value we use.
	 */
	*clfuncspp = &rt_classfuncs;
	*maxglobprip = rt_dptbl[rt_maxpri].rt_globpri;
	mutex_init(&rt_dptblock, "rt dispatch tbl lock", MUTEX_DEFAULT,
	    DEFAULT_WT);
}

/*
 * Get or reset the rt_dptbl values per the user's request.
 */
/* ARGSUSED */
static int
rt_admin(uaddr, reqpcredp)
caddr_t	uaddr;
cred_t	*reqpcredp;
{
	rtadmin_t		rtadmin;
	register rtdpent_t	*tmpdpp;
	register int		userdpsz;
	register int		i;
	register int		rtdpsz;
	int			oldlvl;

	if (copyin(uaddr, (caddr_t)&rtadmin, sizeof (rtadmin_t)))
		return (EFAULT);

	rtdpsz = (rt_maxpri + 1) * sizeof (rtdpent_t);

	switch (rtadmin.rt_cmd) {

	case RT_GETDPSIZE:

		rtadmin.rt_ndpents = rt_maxpri + 1;
		if (copyout((caddr_t)&rtadmin, uaddr, sizeof (rtadmin_t)))
			return (EFAULT);
		break;

	case RT_GETDPTBL:

		userdpsz = min(rtadmin.rt_ndpents * sizeof (rtdpent_t),
		    rtdpsz);
		if (copyout((caddr_t)rt_dptbl,
		    (caddr_t)rtadmin.rt_dpents, userdpsz)) {
			return (EFAULT);
		}
		rtadmin.rt_ndpents = userdpsz / sizeof (rtdpent_t);
		if (copyout((caddr_t)&rtadmin, uaddr, sizeof (rtadmin_t))) {
			return (EFAULT);
		}
		break;

	case RT_SETDPTBL:

		/*
		 * We require that the requesting process have super user
		 * priveleges.  We also require that the table supplied by
		 * the user exactly match the current rt_dptbl in size.
		 */
		if (!suser(reqpcredp))
			return (EPERM);
		if (rtadmin.rt_ndpents * sizeof (rtdpent_t) != rtdpsz)
			return (EINVAL);

		/*
		 * We read the user supplied table into a temporary buffer
		 * where the time quantum values are validated before
		 * being copied to the rt_dptbl.
		 */
		tmpdpp = (rtdpent_t *)kmem_alloc(rtdpsz, KM_SLEEP);
		ASSERT(tmpdpp != NULL);
		if (copyin((caddr_t)rtadmin.rt_dpents,
		    (caddr_t)tmpdpp, rtdpsz)) {
			kmem_free(tmpdpp, rtdpsz);
			return (EFAULT);
		}
		for (i = 0; i < rtadmin.rt_ndpents; i++) {

			/*
			 * Validate the user supplied time quantum values.
			 */
			if (tmpdpp[i].rt_quantum <= 0 &&
			    tmpdpp[i].rt_quantum != RT_TQINF) {
				kmem_free(tmpdpp, rtdpsz);
				return (EINVAL);
			}
		}

		/*
		 * Copy the user supplied values over the current rt_dptbl
		 * values.  The rt_globpri member is read-only so we don't
		 * overwrite it.
		 */
		mutex_enter(&rt_dptblock);
		for (i = 0; i < rtadmin.rt_ndpents; i++)
			rt_dptbl[i].rt_quantum = tmpdpp[i].rt_quantum;
		mutex_exit(&rt_dptblock);
		kmem_free(tmpdpp, rtdpsz);
		break;

	default:
		return (EINVAL);
	}
	return (0);
}


/*
 * Allocate a real-time class specific proc structure and
 * initialize it with the parameters supplied. Also move thread
 * to specified real-time priority.
 */
/* ARGSUSED */
static int
rt_enterclass(t, cid, rtkparmsp, reqpcredp)
	kthread_id_t		t;
	id_t			cid;
	register rtkparms_t	*rtkparmsp;
	cred_t			*reqpcredp;
{
	register rtproc_t	*rtpp;
	register uint		oldflag;
	register boolean_t	wasonq;
	int s;

	/*
	 * For a thread to enter the real-time class the thread
	 * which initiates the request must be super-user.
	 * This may have been checked previously but if our
	 * caller passed us a credential structure we assume it
	 * hasn't and we check it here.
	 */
	if (reqpcredp != NULL && !suser(reqpcredp))
		return (EPERM);

	rtpp = (rtproc_t *)kmem_alloc(sizeof (rtproc_t), KM_SLEEP);
	if (rtpp == NULL)
		return (ENOMEM);

	module_keepcnt++;

	/*
	 * if this thread's lwp is swapped out then force
	 * it to be swapped in.
	 */
	s = sched_lock();
	if ((t->t_schedflag & TLOAD) == 0) {
		t->t_dontswap++;
		sched_unlock(s);
		if (memlow() || swapin(t)) {
			module_keepcnt--;
			t->t_dontswap--;
			kmem_free((caddr_t)rtpp, sizeof (rtproc_t));
			return (ENOMEM);
		}
		s = sched_lock();
		ASSERT(t->t_schedflag & TLOAD);
	}
	sched_unlock(s);

	/*
	 * Initialize the rtproc structure
	 */
	if (rtkparmsp == NULL) {
		/*
		 * Use default values
		 */
		rtpp->rt_pri = 0;
		rtpp->rt_pquantum = rt_dptbl[0].rt_quantum;
	} else {
		/*
		 * Use supplied values
		 */
		if (rtkparmsp->rt_pri == RT_NOCHANGE) {
			rtpp->rt_pri = 0;
		} else {
			rtpp->rt_pri = rtkparmsp->rt_pri;
		}
		if (rtkparmsp->rt_tqntm == RT_TQINF)
			rtpp->rt_pquantum = RT_TQINF;
		else if (rtkparmsp->rt_tqntm == RT_TQDEF ||
		    rtkparmsp->rt_tqntm == RT_NOCHANGE)
			rtpp->rt_pquantum = rt_dptbl[rtpp->rt_pri].rt_quantum;
		else
			rtpp->rt_pquantum = rtkparmsp->rt_tqntm;
	}
	rtpp->rt_flags = 0;
	rtpp->rt_tp = t;
	t->t_clfuncs = &(sclass[cid].cl_funcs->thread);
	t->t_cid = cid;
	/*
	 * Reset thread priority
	 */
	s = sched_lock();
	if (rtpp->rt_tp == curthread) {
		curthread->t_pri = rt_dptbl[rtpp->rt_pri].rt_globpri;
		if (DISP_PRIO(curthread) > maxrunpri)
			rtpp->rt_timeleft = rtpp->rt_pquantum;
		else {
			rtpp->rt_flags |= RTBACKQ;
			cpu_surrender(curthread);
		}
		t->t_cldata = rtpp;
	} else {
		wasonq = dispdeq(t);
		t->t_pri = rt_dptbl[rtpp->rt_pri].rt_globpri;
		if (wasonq == B_TRUE) {
			rtpp->rt_timeleft = rtpp->rt_pquantum;
			setbackdq(t);
		} else {
			rtpp->rt_flags |= RTBACKQ;
			if (t->t_state == TS_ONPROC)
				cpu_surrender(t);
		}
		t->t_cldata = (void *)rtpp;
	}
	/*
	 * Link new structure into rtproc list
	 */
	rtpp->rt_next = rt_plisthead.rt_next;
	rtpp->rt_prev = &rt_plisthead;
	rt_plisthead.rt_next->rt_prev = rtpp;
	rt_plisthead.rt_next = rtpp;
	sched_unlock(s);
	return (0);
}


/*
 * Free rtproc structure of thread.
 */
static void
rt_exitclass(rtprocp)
	rtproc_t *rtprocp;
{
	int s = sched_lock();
	rtprocp->rt_prev->rt_next = rtprocp->rt_next;
	rtprocp->rt_next->rt_prev = rtprocp->rt_prev;
	sched_unlock(s);
	kmem_free((caddr_t)rtprocp, sizeof (rtproc_t));
	module_keepcnt--;
}


/*
 * Allocate and initialize real-time class specific
 * proc structure for child.
 */
/* ARGSUSED */
static int
rt_fork(t, ct)
	kthread_id_t t, ct;
{
	rtproc_t	*prtpp;
	rtproc_t	*crtpp;
	int		s;

	module_keepcnt++;
	/*
	 * Initialize child's rtproc structure
	 */
	crtpp = (rtproc_t *)kmem_alloc(sizeof (rtproc_t), KM_SLEEP);
	prtpp = (rtproc_t *)t->t_cldata;
	crtpp->rt_timeleft = crtpp->rt_pquantum = prtpp->rt_pquantum;
	crtpp->rt_pri = prtpp->rt_pri;
	crtpp->rt_flags = prtpp->rt_flags & ~RTBACKQ;
	crtpp->rt_tp = ct;
	/*
	 * Link new structure into rtproc list
	 */
	ct->t_cldata = (void *)crtpp;
	s = sched_lock();
	crtpp->rt_next = rt_plisthead.rt_next;
	crtpp->rt_prev = &rt_plisthead;
	rt_plisthead.rt_next->rt_prev = crtpp;
	rt_plisthead.rt_next = crtpp;
	sched_unlock(s);
	return (0);
}


/*
 * The child goes to the back of its dispatcher queue while the
 * parent continues to run after a real time thread forks.
 */
/* ARGSUSED */
static void
rt_forkret(t, ct)
	kthread_id_t t;
	kthread_id_t ct;
{
	kthread_id_t		last;
	register rtproc_t	*rtpp;
	register proc_t		*pp = ttoproc(t);
	register proc_t		*cp = ttoproc(ct);

	ASSERT(t == curthread);

	mutex_enter (&pp->p_lock);
	pp->p_flag &= ~HOLDLWPS;
	last = t;
	t = t->t_forw;
	do {
		if ((t->t_flag & HOLDLWP) == 0)
			lwp_continue(t);
	} while ((t = t->t_forw) != last);
	mutex_exit (&pp->p_lock);

	mutex_enter (&cp->p_lock);
	cp->p_flag &= ~HOLDLWPS;
	last = ct;
	do {
		if ((ct->t_flag & HOLDLWP) == 0)
			lwp_continue(ct);
	} while ((ct = ct->t_forw) != last);
	mutex_exit (&cp->p_lock);
}


/*
 * Get information about the real-time class into the buffer
 * pointed to by rtinfop.  The maximum configured real-time
 * priority is the only information we supply.  We ignore the
 * class and credential arguments because anyone can have this
 * information.
 */
/* ARGSUSED */
static int
rt_getclinfo(rtinfop, reqpcid, reqpcredp)
rtinfo_t	*rtinfop;
id_t		reqpcid;
cred_t		*reqpcredp;
{
	rtinfop->rt_maxpri = rt_maxpri;
	return (0);
}


/*
 * Return the global scheduling priority corresponding to the
 * rt_pri value in the rtkparms buffer.
 */
static void
rt_getglobpri(rtkparmsp, globprip)
rtkparms_t	*rtkparmsp;
pri_t		*globprip;
{
	*globprip = rt_dptbl[rtkparmsp->rt_pri].rt_globpri;
}


static int
rt_nosys()
{
	return (ENOSYS);
}


static void
rt_nullsys()
{
}


/*
 * Get the real-time scheduling parameters of the thread pointed to by
 * rtprocp into the buffer pointed to by rtkparmsp.
 */
static void
rt_parmsget(rtprocp, rtkparmsp)
rtproc_t	*rtprocp;
rtkparms_t	*rtkparmsp;
{
	rtkparmsp->rt_pri = rtprocp->rt_pri;
	rtkparmsp->rt_tqntm = rtprocp->rt_pquantum;
}



/*
 * Check the validity of the real-time parameters in the buffer
 * pointed to by rtprmsp.  If our caller passes us a non-NULL
 * reqpcredp pointer we also verify that the requesting thread
 * (whose class and credentials are indicated by reqpcid and reqpcredp)
 * has the necessary permissions to set these parameters for a
 * target thread with class targpcid. We also convert the
 * rtparms buffer from the user supplied format to our internal
 * format (i.e. time quantum expressed in ticks).
 */
/* ARGSUSED */
static int
rt_parmsin(rtprmsp, reqpcid, reqpcredp, targpcid, targpcredp, rtpp)
register rtparms_t	*rtprmsp;
id_t			reqpcid;
cred_t			*reqpcredp;
id_t			targpcid;
cred_t			*targpcredp;
rtproc_t		*rtpp;
{
	/*
	 * First check the validity of parameters and convert
	 * the buffer to kernel format.
	 */
	if ((rtprmsp->rt_pri < 0 || rtprmsp->rt_pri > rt_maxpri) &&
	    rtprmsp->rt_pri != RT_NOCHANGE)
		return (EINVAL);

	if ((rtprmsp->rt_tqsecs == 0 && rtprmsp->rt_tqnsecs == 0) ||
	    rtprmsp->rt_tqnsecs >= NANOSEC)
		return (EINVAL);

	if (rtprmsp->rt_tqnsecs >= 0) {
		((rtkparms_t *)rtprmsp)->rt_tqntm = rtprmsp->rt_tqsecs * hz +
			(rtprmsp->rt_tqnsecs + rt_nanoperhz - 1) / rt_nanoperhz;
	} else {
		if (rtprmsp->rt_tqnsecs != RT_NOCHANGE &&
		    rtprmsp->rt_tqnsecs != RT_TQINF &&
		    rtprmsp->rt_tqnsecs != RT_TQDEF)
			return (EINVAL);
		((rtkparms_t *)rtprmsp)->rt_tqntm = rtprmsp->rt_tqnsecs;
	}

	/*
	 * If our caller passed us non-NULL cred pointers
	 * we are being asked to check permissions as well
	 * as the validity of the parameters. In order to
	 * set any parameters the real-time class requires
	 * that the requesting thread be real-time or
	 * super-user.  If the target thread is currently in
	 * a class other than real-time the requesting thread
	 * must be super-user.
	 */
	if (reqpcredp != NULL) {
		if (targpcid == rt_cid) {
			if (reqpcid != rt_cid && !suser(reqpcredp))
				return (EPERM);
		} else {  /* target thread is not real-time */
			if (!suser(reqpcredp))
				return (EPERM);
		}
	}

	return (0);
}

/*
 * Do required processing on the real-time parameter buffer
 * before it is copied out to the user. We ignore the class
 * and credential arguments passed by our caller because we
 * don't require any special permissions to read real-time
 * scheduling parameters.  All we have to do is convert the
 * buffer from kernel to user format (i.e. convert time quantum
 * from ticks to seconds-nanoseconds).
 */
/* ARGSUSED */
static int
rt_parmsout(rtkprmsp, reqpcid, reqpcredp, targpcredp)
register rtkparms_t	*rtkprmsp;
id_t			reqpcid;
cred_t			*reqpcredp;
cred_t			*targpcredp;
{
	register int		rtsecs;

	if (rtkprmsp->rt_tqntm < 0) {
		/*
		 * Quantum field set to special value (e.g. RT_TQINF)
		 */
		((rtparms_t *)rtkprmsp)->rt_tqnsecs = rtkprmsp->rt_tqntm;
		((rtparms_t *)rtkprmsp)->rt_tqsecs = 0;
	} else {
		/* Convert quantum from ticks to seconds-nanoseconds */

		rtsecs = rtkprmsp->rt_tqntm;
		((rtparms_t *)rtkprmsp)->rt_tqsecs = rtsecs / hz;
		((rtparms_t *)rtkprmsp)->rt_tqnsecs = (rtsecs -
			hz * ((rtparms_t *)rtkprmsp)->rt_tqsecs) *
							(NANOSEC / hz);
	}

	return (0);
}


/*
 * Set the scheduling parameters of the thread pointed to by rtprocp
 * to those specified in the buffer pointed to by rtkprmsp.
 * Note that the parameters are expected to be in kernel format
 * (i.e. time quantm expressed in ticks).  Real time parameters copied
 * in from the user should be processed by rt_parmsin() before they are
 * passed to this function.
 */
static int
rt_parmsset(rtkprmsp, rtpp, reqpcid, reqpcredp)
register rtkparms_t	*rtkprmsp;
register rtproc_t	*rtpp;
id_t			reqpcid;
cred_t			*reqpcredp;
{
	register int		oldlvl;
	kthread_id_t		tx;
	register boolean_t	wasonq;
	int s;


	/*
	 * Basic permissions enforced by generic kernel code
	 * for all classes require that a thread attempting
	 * to change the scheduling parameters of a target thread
	 * be super-user or have a real or effective UID
	 * matching that of the target thread. We are not
	 * called unless these basic permission checks have
	 * already passed. The real-time class requires in addition
	 * that the requesting thread be real-time unless it is super-user.
	 * This may also have been checked previously but if our caller
	 * passes us a credential structure we assume it hasn't and
	 * we check it here.
	 */
	if (reqpcredp != NULL && reqpcid != rt_cid && !suser(reqpcredp))
		return (EPERM);

	s = sched_lock();
	tx = rtpp->rt_tp;
	if (rtkprmsp->rt_pri != RT_NOCHANGE) {
		rtpp->rt_pri = rtkprmsp->rt_pri;
		if (rtpp->rt_tp == curthread) {
			tx->t_pri = rt_dptbl[rtpp->rt_pri].rt_globpri;
			if (DISP_PRIO(tx) <= maxrunpri) {
				rtpp->rt_flags |= RTBACKQ;
				cpu_surrender(curthread);
			}
		} else {
			wasonq = dispdeq(tx);
			tx->t_pri = rt_dptbl[rtpp->rt_pri].rt_globpri;
			if (wasonq == B_TRUE) {
				setbackdq(tx);
			} else {
				rtpp->rt_flags |= RTBACKQ;
				if (tx->t_state == TS_ONPROC)
					cpu_surrender(tx);
			}
		}
	}
	if (rtkprmsp->rt_tqntm == RT_TQINF)
		rtpp->rt_pquantum = RT_TQINF;
	else if (rtkprmsp->rt_tqntm == RT_TQDEF)
		rtpp->rt_timeleft = rtpp->rt_pquantum =
		    rt_dptbl[rtpp->rt_pri].rt_quantum;
	else if (rtkprmsp->rt_tqntm != RT_NOCHANGE)
		rtpp->rt_timeleft = rtpp->rt_pquantum = rtkprmsp->rt_tqntm;
	sched_unlock(s);
	return (0);
}


/*
 * Arrange for thread to be placed in appropriate location
 * on dispatcher queue.  Runs at splhi() since the clock
 * interrupt can cause RTBACKQ to be set.
 */
static void
rt_preempt(tid)
kthread_id_t	tid;
{
	rtproc_t	*rtpp = (rtproc_t *)(tid->t_cldata);

	ASSERT(SCHEDLOCK_HELD());

	if (tid == curthread)
		rtpp->rt_flags |= RTRAN;
	if ((rtpp->rt_flags & RTBACKQ) != 0) {
		rtpp->rt_timeleft = rtpp->rt_pquantum;
		rtpp->rt_flags &= ~RTBACKQ;
		setbackdq(tid);
	} else
		setfrontdq(tid);

}


/*
 * rt_proccmp() is part of the implementation of the PC_GETPARMS
 * command of the priocntl system call. When the user specifies
 * multiple threads to priocntl PC_GETPARMS the criteria
 * for selecting a thread from the set is class specific. The
 * criteria used by real-time is the real-time priority value
 * of the thread. rt_proccmp() simply compares two threads based
 * on real-time priority.  All the ugly work of looping through the
 * threads in the set is done by higher level (class independent)
 * functions.
 */
static int
rt_proccmp(rtproc1p, rtproc2p)
rtproc_t	*rtproc1p;
rtproc_t	*rtproc2p;
{
	int res;

	res = (rtproc1p->rt_pri - rtproc2p->rt_pri);
	return (res);
}


static void
rt_setrun(tid)
kthread_id_t	tid;
{
	rtproc_t	*rtpp = (rtproc_t *)(tid->t_cldata);

	ASSERT(SCHEDLOCK_HELD());

	rtpp->rt_timeleft = rtpp->rt_pquantum;
	rtpp->rt_flags &= ~RTBACKQ;
	tid->t_state = TS_RUN;
	setbackdq(tid);
}


/* ARGSUSED */
static void
rt_sleep(tid, disp)
kthread_id_t	tid;
short		disp;
{
	rtproc_t	*rtpp = (rtproc_t *)(tid->t_cldata);

	rtpp->rt_flags |= RTRAN;
}


/* ARGSUSED */
static void
rt_stop(tid, why, what)
kthread_id_t	tid;
int		why;
int		what;
{
	rtproc_t	*rtpp = (rtproc_t *)(tid->t_cldata);

	rtpp->rt_flags |= RTRAN;
}


/*
 * Real-time threads can't be unloaded and their u-blocks are locked
 * in core so we never need to "swap them in".  We are however, required
 * to return (in *runflagp)  an indication of whether there are currently
 * any loaded, runnable threads in this class.
 */
/* ARGSUSED */
static void
rt_swapin(fm, t, runflagp)
int		fm;
kthread_id_t 	*t;
int		*runflagp;
{
	register rtproc_t	*rtpp;
	kthread_id_t		tx, mtx;
	int maxpri = -1;
	int runnable = 0;
	int s;

	ASSERT(SCHEDLOCK_HELD());
	mtx = 0;
	*runflagp = 0;
	for (rtpp = rt_plisthead.rt_next; rtpp != &rt_plisthead;
	    rtpp = rtpp->rt_next) {
		tx = rtpp->rt_tp;
		if (tx->t_state == TS_RUN &&
		    ttoproc(tx)->p_stat != SIDL) {
			if (((tx->t_schedflag & TLOAD) == 0) &&
			    DISP_PRIO(tx) > maxpri) {
				mtx = tx;
				maxpri = DISP_PRIO(tx);
			}
			runnable++;
		}
	}
	if (mtx) {
		mtx->t_schedflag |= TLOAD;	/* XXX: bug! */
		ttoproc(mtx)->p_swapcnt++;
	}
	*t = NULL;
	*runflagp = (runnable > 0);
}


/*
 * Nominate a thread for sched() to "swap out".  We set *unloadokp to
 * B_FALSE so sched() will try to swap out the pages of the thread
 * we nominate but won't swap out the u-block or mark the thread unloaded.
 * We nominate the lowest priority thread which:
 *	(a) isn't locked in
 *	(b) has run since the last time it was nominated for swapout
 */
/* ARGSUSED */
static void
rt_swapout(fm, jl, t, unloadokp)
int		fm;
kthread_id_t 	jl;
kthread_id_t	*t;
boolean_t	*unloadokp;
{
	register minpri;
	register rtproc_t	*rtpp;
	kthread_id_t		tx, mtx;

	ASSERT(SCHEDLOCK_HELD());
	minpri = rt_maxpri + 1;
	for (rtpp = rt_plisthead.rt_next; rtpp != &rt_plisthead;
	    rtpp = rtpp->rt_next) {
		tx = rtpp->rt_tp;
		if (LOCK_HELD(&tx->t_lock) ||
		    tx->t_state == TS_ZOMB ||
		    (tx->t_flag & LWPEXIT) ||
		    ttoproc(tx)->p_stat == SIDL ||
		    ttoproc(tx)->p_as == NULL ||
		    !(tx->t_schedflag & TLOAD) ||
		    !(tx->t_schedflag & TSWAPOK) ||
		    tx->t_dontswap ||
		    ((rtpp->rt_flags & RTRAN) == 0))
			continue;
		if (DISP_PRIO(tx) < minpri) {
			mtx = tx;
			minpri = DISP_PRIO(tx);
		}
	}
	*unloadokp = B_FALSE;
	if (minpri == rt_maxpri + 1) {
		*t = NULL;
	} else {
		((rtproc_t *)(mtx->t_cldata))->rt_flags  &= ~RTRAN;
		*t = mtx;
	}
}


/*
 * Check for time slice expiration (unless thread has infinite time
 * slice).  If time slice has expired arrange for thread to be preempted
 * and placed on back of queue.
 */
static void
rt_tick(tid)
kthread_id_t	tid;
{
	register rtproc_t *rtpp = (rtproc_t *)(tid->t_cldata);
	int s;

	s = sched_lock();
	if (rtpp->rt_pquantum != RT_TQINF && --rtpp->rt_timeleft == 0) {
		rtpp->rt_flags |= RTBACKQ;
		cpu_surrender(tid);
	}
	sched_unlock(s);
}


/*
 * Place the thread waking up on the dispatcher queue.
 */
static void
rt_wakeup(tid)
kthread_id_t	tid;
{
	rtproc_t	*rtpp = (rtproc_t *)(tid->t_cldata);
	struct cpu	*cp;

	ASSERT(SCHEDLOCK_HELD());

	rtpp->rt_timeleft = rtpp->rt_pquantum;
	rtpp->rt_flags &= ~RTBACKQ;
	setbackdq(tid);
}
