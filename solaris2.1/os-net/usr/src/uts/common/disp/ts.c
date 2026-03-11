/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ts.c	1.28	92/10/12 SMI"	/* from SVr4.0 1.23 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/priocntl.h>
#include <sys/class.h>
#include <sys/disp.h>
#include <sys/procset.h>
#include <sys/debug.h>
#include <sys/ts.h>
#include <sys/tspriocntl.h>
#include <sys/kmem.h>
#include <sys/errno.h>
#include <sys/cpuvar.h>

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern void ts_init();

static struct sclass csw = {
	"TS",
	ts_init,
	0
};

extern struct mod_ops mod_schedops;

/*
 * Module linkage information for the kernel.
 */
static struct modlsched modlsched = {
	&mod_schedops, "time sharing sched class", &csw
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
 * Class specific code for the time-sharing class
 */


/*
 * Extern declarations for variables defined in the ts master file
 */
#define	TSMAXUPRI 20
#define	TSNPROCS  60

pri_t	ts_maxupri = TSMAXUPRI;	/* max time-sharing user priority */
pri_t	ts_maxumdpri;		/* maximum user mode ts priority */

tsdpent_t  *ts_dptbl;	/* time-sharing disp parameter table */
pri_t	*ts_kmdpris;	/* array of global pris used by ts procs when */
			/*  sleeping or running in kernel after sleep */


#define	TSPMEMSZ	 2048	/* request size for tsproc memory allocation */

#define	tsumdpri	(tspp->ts_umdpri)
#define	tsmedumdpri	(ts_maxumdpri >> 1)

#define	TS_NEWUMDPRI(tspp)	\
{ \
if (((tspp)->ts_umdpri = (tspp)->ts_cpupri + (tspp)->ts_upri) > ts_maxumdpri) \
	(tspp)->ts_umdpri = ts_maxumdpri; \
else if ((tspp)->ts_umdpri < 0) \
	(tspp)->ts_umdpri = 0; \
}


void		ts_donice(), ts_init();
static int	ts_admin(), ts_enterclass(), ts_fork(), ts_getclinfo();
static int	ts_nosys(), ts_parmsin(), ts_parmsout(), ts_parmsset();
static int	ts_proccmp();
static void	ts_exitclass(), ts_forkret(), ts_getglobpri();
static void	ts_nullsys(), ts_parmsget(), ts_preempt();
static void	ts_setrun(), ts_sleep(), ts_swapin(), ts_swapout();
static void	ts_tick(), ts_trapret(), ts_update(), ts_wakeup();
extern tsdpent_t *ts_getdptbl();
extern pri_t *ts_getkmdpris();
extern pri_t td_getmaxumdpri();
extern pri_t ts_maxkmdpri; /* maximum kernel mode ts priority */

static pri_t	ts_maxglobpri;	/* maximum global priority used by ts class */
static id_t	ts_cid;		/* time-sharing class ID */
static tsproc_t	ts_plisthead;	/* dummy tsproc at head of tsproc list */
static caddr_t	ts_pmembase;	/* base addr of memory allocated for tsprocs */
kmutex_t	ts_dptblock;	/* protects time sharing dispatch table */


static struct classfuncs ts_classfuncs = {
	/* class functions */
	ts_admin,
	ts_getclinfo,
	ts_getglobpri,
	ts_parmsin,
	ts_parmsout,

	/* thread functions */
	ts_enterclass,
	ts_exitclass,
	ts_fork,
	ts_forkret,
	ts_parmsget,
	ts_parmsset,
	ts_proccmp,
	ts_nullsys,	/* stop */
	ts_swapin,
	ts_swapout,
	ts_trapret,
	ts_preempt,
	ts_setrun,
	ts_sleep,
	ts_tick,
	ts_wakeup,
};

/*
 * Time sharing class initialization.  Called by dispinit() at boot time.
 * We can ignore the clparmsz argument since we know that the smallest
 * possible parameter buffer is big enough for us.
 */
/* ARGSUSED */
void
ts_init(cid, clparmsz, clfuncspp, maxglobprip)
	id_t		cid;
	int		clparmsz;
	classfuncs_t	**clfuncspp;
	pri_t		*maxglobprip;
{

	ts_dptbl = ts_getdptbl();
	ts_kmdpris = ts_getkmdpris();
	ts_maxumdpri = ts_getmaxumdpri();
	ts_maxglobpri = max(ts_kmdpris[ts_maxkmdpri],
	    ts_dptbl[ts_maxumdpri].ts_globpri);

	ts_pmembase = NULL;	/* Just to be sure */

	ts_cid = cid;		/* Record our class ID */

	/*
	 * Initialize the tsproc list.
	 */
	ts_plisthead.ts_next = ts_plisthead.ts_prev = &ts_plisthead;

	/*
	 * We're required to return a pointer to our classfuncs
	 * structure and the highest global priority value we use.
	 */
	*clfuncspp = &ts_classfuncs;
	*maxglobprip = ts_maxglobpri;
	mutex_init(&ts_dptblock, "ts dispatch tbl lock", MUTEX_DEFAULT,
	    DEFAULT_WT);
}


/*
 * Get or reset the ts_dptbl values per the user's request.
 */
/* ARGSUSED */
static int
ts_admin(uaddr, reqpcredp)
	caddr_t	uaddr;
	cred_t	*reqpcredp;
{
	tsadmin_t		tsadmin;
	register tsdpent_t	*tmpdpp;
	register int		userdpsz;
	register int		i;
	register int		tsdpsz;
	int			oldlvl;

	if (copyin(uaddr, (caddr_t)&tsadmin, sizeof (tsadmin_t)))
		return (EFAULT);

	tsdpsz = (ts_maxumdpri + 1) * sizeof (tsdpent_t);

	switch (tsadmin.ts_cmd) {

	case TS_GETDPSIZE:

		tsadmin.ts_ndpents = ts_maxumdpri + 1;
		if (copyout((caddr_t)&tsadmin, uaddr, sizeof (tsadmin_t))) {
			return (EFAULT);
		}
		break;

	case TS_GETDPTBL:

		userdpsz = min(tsadmin.ts_ndpents * sizeof (tsdpent_t),
		    tsdpsz);
		if (copyout((caddr_t)ts_dptbl,
		    (caddr_t)tsadmin.ts_dpents, userdpsz)) {
			return (EFAULT);
		}

		tsadmin.ts_ndpents = userdpsz / sizeof (tsdpent_t);
		if (copyout((caddr_t)&tsadmin, uaddr, sizeof (tsadmin_t))) {
			return (EFAULT);
		}
		break;

	case TS_SETDPTBL:

		/*
		 * We require that the requesting process have super user
		 * priveleges.  We also require that the table supplied by
		 * the user exactly match the current ts_dptbl in size.
		 */
		if (!suser(reqpcredp)) {
			return (EPERM);
		}
		if (tsadmin.ts_ndpents * sizeof (tsdpent_t) != tsdpsz) {
			return (EINVAL);
		}

		/*
		 * We read the user supplied table into a temporary buffer
		 * where it is validated before being copied over the
		 * ts_dptbl.
		 */
		tmpdpp = (tsdpent_t *)kmem_alloc(tsdpsz, KM_SLEEP);
		ASSERT(tmpdpp != NULL);
		if (copyin((caddr_t)tsadmin.ts_dpents, (caddr_t)tmpdpp,
		    tsdpsz)) {
			kmem_free(tmpdpp, tsdpsz);
			return (EFAULT);
		}
		for (i = 0; i < tsadmin.ts_ndpents; i++) {

			/*
			 * Validate the user supplied values.  All we are doing
			 * here is verifying that the values are within their
			 * allowable ranges and will not panic the system.  We
			 * make no attempt to ensure that the resulting
			 * configuration makes sense or results in reasonable
			 * performance.
			 */
			if (tmpdpp[i].ts_quantum <= 0) {
				kmem_free(tmpdpp, tsdpsz);
				return (EINVAL);
			}
			if (tmpdpp[i].ts_tqexp > ts_maxumdpri ||
			    tmpdpp[i].ts_tqexp < 0) {
				kmem_free(tmpdpp, tsdpsz);
				return (EINVAL);
			}
			if (tmpdpp[i].ts_slpret > ts_maxumdpri ||
			    tmpdpp[i].ts_slpret < 0) {
				kmem_free(tmpdpp, tsdpsz);
				return (EINVAL);
			}
			if (tmpdpp[i].ts_maxwait < 0) {
				kmem_free(tmpdpp, tsdpsz);
				return (EINVAL);
			}
			if (tmpdpp[i].ts_lwait > ts_maxumdpri ||
			    tmpdpp[i].ts_lwait < 0) {
				kmem_free(tmpdpp, tsdpsz);
				return (EINVAL);
			}
		}

		/*
		 * Copy the user supplied values over the current ts_dptbl
		 * values.  The ts_globpri member is read-only so we don't
		 * overwrite it.
		 */
		mutex_enter(&ts_dptblock);
		for (i = 0; i < tsadmin.ts_ndpents; i++) {
			ts_dptbl[i].ts_quantum = tmpdpp[i].ts_quantum;
			ts_dptbl[i].ts_tqexp = tmpdpp[i].ts_tqexp;
			ts_dptbl[i].ts_slpret = tmpdpp[i].ts_slpret;
			ts_dptbl[i].ts_maxwait = tmpdpp[i].ts_maxwait;
			ts_dptbl[i].ts_lwait = tmpdpp[i].ts_lwait;
		}
		mutex_exit(&ts_dptblock);
		kmem_free(tmpdpp, tsdpsz);
		break;
	default:
		return (EINVAL);
	}
	return (0);
}


/*
 * Allocate a time-sharing class specific thread structure and
 * initialize it with the parameters supplied. Also move the thread
 * to specified time-sharing priority.
 */
/* ARGSUSED */
static int
ts_enterclass(t, cid, tsparmsp, reqpcredp)
	kthread_id_t	t;
	id_t		cid;
	tsparms_t	*tsparmsp;
	cred_t		*reqpcredp;
{
	tsproc_t		*tspp;
	register pri_t		reqtsuprilim;
	register pri_t		reqtsupri;
	register int 		oldlvl;
	boolean_t		wasonq;
	static int		tspexists = 0;	/* set on first occurence of */
						/*   a time-sharing process */
	int s;

	module_keepcnt++;
	tspp = (tsproc_t *)kmem_alloc(sizeof (tsproc_t), KM_SLEEP);

	/*
	 * Initialize the tsproc structure.
	 */
	if (tsparmsp == NULL) {
		/*
		 * Use default values.
		 */
		tspp->ts_uprilim = tspp->ts_upri = 0;
		tspp->ts_nice = 20;
		tspp->ts_umdpri = tspp->ts_cpupri = tsmedumdpri;
	} else {
		/*
		 * Use supplied values.
		 */
		if (tsparmsp->ts_uprilim == TS_NOCHANGE)
				reqtsuprilim = 0;
		else {
			if (tsparmsp->ts_uprilim > 0 && !suser(reqpcredp))
				return (EPERM);
			reqtsuprilim = tsparmsp->ts_uprilim;
		}

		if (tsparmsp->ts_upri == TS_NOCHANGE) {
			reqtsupri = reqtsuprilim;
		} else {
			if (tsparmsp->ts_upri > 0 && !suser(reqpcredp))
				return (EPERM);
			/*
			 * Set the user priority to the requested value
			 * or the upri limit, whichever is lower.
			 */
			reqtsupri = tsparmsp->ts_upri;
			if (reqtsupri > reqtsuprilim)
				reqtsupri = reqtsuprilim;
		}


		tspp->ts_uprilim = reqtsuprilim;
		tspp->ts_upri = reqtsupri;
		tspp->ts_nice = 20 - (20 * reqtsupri) / ts_maxupri;
		tspp->ts_cpupri = tsmedumdpri;
		TS_NEWUMDPRI(tspp);
	}

	tspp->ts_dispwait = 0;
	tspp->ts_flags = 0;
	tspp->ts_tp = t;

	t->t_clfuncs = &(sclass[cid].cl_funcs->thread);
	t->t_cid = cid;

	/*
	 * Reset priority. Process goes to a "user mode" priority
	 * here regardless of whether or not it has slept since
	 * entering the kernel.
	 */
	s = sched_lock();
	if (tspp->ts_tp == curthread) {
		curthread->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		if (DISP_PRIO(curthread) > maxrunpri)
			tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
		else {
			tspp->ts_flags |= TSBACKQ;
			cpu_surrender(curthread);
		}
		t->t_cldata = (void *)tspp;
	} else {
		wasonq = dispdeq(t);
		t->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
		if (wasonq == B_TRUE) {
			setbackdq(t);
		} else {
			tspp->ts_flags |= TSBACKQ;
			if (t->t_state == TS_ONPROC)
				cpu_surrender(t);
		}
		t->t_cldata = (void *)tspp;
	}

	/*
	 * Link new structure into tsproc list.
	 */
	tspp->ts_next = ts_plisthead.ts_next;
	tspp->ts_prev = &ts_plisthead;
	ts_plisthead.ts_next->ts_prev = tspp;
	ts_plisthead.ts_next = tspp;

	/*
	 * If this is the first time-sharing thread to occur since
	 * boot we set up the initial call to ts_update() here.
	 */
	if (tspexists)
		sched_unlock(s);
	else {
		tspexists = 1;
		sched_unlock(s);
		(void) timeout(ts_update, 0, HZ);
	}

	return (0);
}


/*
 * Free tsproc structure of thread.
 */
static void
ts_exitclass(tsprocp)
	tsproc_t *tsprocp;
{
	int s = sched_lock();
	tsprocp->ts_prev->ts_next = tsprocp->ts_next;
	tsprocp->ts_next->ts_prev = tsprocp->ts_prev;
	sched_unlock(s);
	kmem_free((caddr_t)tsprocp, sizeof (tsproc_t));
	module_keepcnt--;
}

ts_fork(t, ct)
	kthread_id_t t;
	kthread_id_t ct;
{
	register tsproc_t	*ptspp; /* ptr to parent's tsproc structure */
	register tsproc_t	*ctspp; /* ptr to child's tsproc structure */
	int			s;

	ctspp = (tsproc_t *)kmem_alloc(sizeof (tsproc_t), KM_SLEEP);
	module_keepcnt++;
	ptspp = (tsproc_t *)t->t_cldata;
	/*
	 * Initialize child's tsproc structure.
	 */
	ctspp->ts_timeleft = ts_dptbl[ptspp->ts_umdpri].ts_quantum;
	ctspp->ts_umdpri = ptspp->ts_umdpri;
	ctspp->ts_cpupri = ptspp->ts_cpupri;
	ctspp->ts_uprilim = ptspp->ts_uprilim;
	ctspp->ts_upri = ptspp->ts_upri;
	ctspp->ts_nice = ptspp->ts_nice;
	ctspp->ts_dispwait = 0;
	ctspp->ts_flags = ptspp->ts_flags;
	ctspp->ts_tp = ct;

	/*
	 * Link new structure into tsproc list.
	 */
	ct->t_cldata = (void *)ctspp;
	s = sched_lock();
	ctspp->ts_next = ts_plisthead.ts_next;
	ctspp->ts_prev = &ts_plisthead;
	ts_plisthead.ts_next->ts_prev = ctspp;
	ts_plisthead.ts_next = ctspp;
	sched_unlock(s);
}

/*
 * Child is placed at back of dispatcher queue and parent gives
 * up processor so that the child runs first after the fork.
 * This allows the child immediately execing to break the multiple
 * use of copy on write pages with no disk home. The parent will
 * get to steal them back rather than uselessly copying them.
 */
static void
ts_forkret(t, ct)
	register kthread_id_t	t;
	register kthread_id_t	ct;
{
	tsproc_t *tspp;
	kthread_id_t last;
	proc_t	*pp = ttoproc(t);
	proc_t	*cp = ttoproc(ct);
	int s;

	ASSERT(t == curthread);

	mutex_enter (&cp->p_lock);
	cp->p_flag &= ~HOLDLWPS;
	last = ct;
	do {
		if ((ct->t_flag & HOLDLWP) == 0)
			lwp_continue(ct);
	} while ((ct = ct->t_forw) != last);
	mutex_exit (&cp->p_lock);

	mutex_enter (&pp->p_lock);
	pp->p_flag &= ~HOLDLWPS;
	last = t;
	while ((t = t->t_forw) != last) {
		if ((t->t_flag & HOLDLWP) == 0)
			lwp_continue(t);
	}
	mutex_exit (&pp->p_lock);
	s = sched_lock();
	ts_setrun(curthread);
	sched_unlock(s);

	swtch();
}


/*
 * Get information about the time-sharing class into the buffer
 * pointed to by tsinfop. The maximum configured user priority
 * is the only information we supply.  We ignore the class and
 * credential arguments because anyone can have this information.
 */
/* ARGSUSED */
static int
ts_getclinfo(tsinfop, reqpcid, reqpcredp)
	tsinfo_t	*tsinfop;
	id_t		reqpcid;
	cred_t		*reqpcredp;
{
	tsinfop->ts_maxupri = ts_maxupri;
	return (0);
}


/*
 * Return the global scheduling priority that would be assigned
 * to a thread entering the time-sharing class with the ts_upri
 * value specified in the tsparms buffer.
 */
static void
ts_getglobpri(tsparmsp, globprip)
	tsparms_t	*tsparmsp;
	pri_t		*globprip;
{
	register pri_t	tspri;

	tspri = tsmedumdpri + tsparmsp->ts_upri;
	if (tspri > ts_maxumdpri)
		tspri = ts_maxumdpri;
	else if (tspri < 0)
		tspri = 0;
	*globprip = ts_dptbl[tspri].ts_globpri;
}


static int
ts_nosys()
{
	return (ENOSYS);
}


static void
ts_nullsys()
{
}


/*
 * Get the time-sharing parameters of the thread pointed to by
 * tsprocp into the buffer pointed to by tsparmsp.
 */
static void
ts_parmsget(tsprocp, tsparmsp)
	tsproc_t	*tsprocp;
	tsparms_t	*tsparmsp;
{
	tsparmsp->ts_uprilim = tsprocp->ts_uprilim;
	tsparmsp->ts_upri = tsprocp->ts_upri;
}


/*
 * Check the validity of the time-sharing parameters in the buffer
 * pointed to by tsparmsp. If our caller passes us a non-NULL
 * reqpcredp pointer we also verify that the requesting thread
 * (whose credentials are pointed to by reqpcredp) has the necessary
 * permissions to set these parameters for the target thread.
 */
/* ARGSUSED */
static int
ts_parmsin(tsparmsp, reqpcid, reqpcredp, targpcid, targpcredp, tspp)
	register tsparms_t	*tsparmsp;
	id_t			reqpcid;
	cred_t			*reqpcredp;
	id_t			targpcid;
	cred_t			*targpcredp;
	tsproc_t		*tspp;
{
	/*
	 * Check validity of parameters.
	 */
	if ((tsparmsp->ts_uprilim > ts_maxupri ||
	    tsparmsp->ts_uprilim < -ts_maxupri) &&
	    tsparmsp->ts_uprilim != TS_NOCHANGE)
		return (EINVAL);

	if ((tsparmsp->ts_upri > ts_maxupri ||
	    tsparmsp->ts_upri < -ts_maxupri) &&
	    tsparmsp->ts_upri != TS_NOCHANGE)
		return (EINVAL);

	if (reqpcredp == NULL || tsparmsp->ts_uprilim == TS_NOCHANGE)
		return (0);

	/*
	 * Our caller passed us non-NULL credential pointers so
	 * we are being asked to check permissions as well as
	 * the validity of the parameters.  The basic rules are
	 * that the calling thread must be super-user in order
	 * to raise the target thread' upri limit above its
	 * current value.  If the target thread is not currently
	 * time-sharing, the calling thread must be super-user in
	 * order to set a upri limit greater than zero.
	 */
	if (targpcid == ts_cid) {
		if (tsparmsp->ts_uprilim > tspp->ts_uprilim &&
		    !suser(reqpcredp))
			return (EPERM);
	} else {
		if (tsparmsp->ts_uprilim > 0 && !suser(reqpcredp))
			return (EPERM);
	}

	return (0);
}


/*
 * Nothing to do here but return success.
 */
static int
ts_parmsout()
{
	return (0);
}


/*
 * Set the scheduling parameters of the thread pointed to by tsprocp
 * to those specified in the buffer pointed to by tsparmsp.
 */
/* ARGSUSED */
static int
ts_parmsset(tsparmsp, tspp, reqpcid, reqpcredp)
	register tsparms_t	*tsparmsp;
	register tsproc_t	*tspp;
	id_t			reqpcid;
	cred_t			*reqpcredp;
{
	register int		oldlvl;
	boolean_t		wasonq;
	register char		nice;
	register pri_t		reqtsuprilim;
	register pri_t		reqtsupri;
	kthread_id_t		tx;
	int s;

	if (tsparmsp->ts_uprilim == TS_NOCHANGE)
			reqtsuprilim = tspp->ts_uprilim;
	else
		reqtsuprilim = tsparmsp->ts_uprilim;

	if (tsparmsp->ts_upri == TS_NOCHANGE)
		reqtsupri = tspp->ts_upri;
	else
		reqtsupri = tsparmsp->ts_upri;

	/*
	 * Make sure the user priority doesn't exceed the upri limit.
	 */
	if (reqtsupri > reqtsuprilim)
		reqtsupri = reqtsuprilim;

	/*
	 * Basic permissions enforced by generic kernel code
	 * for all classes require that a thread attempting
	 * to change the scheduling parameters of a target
	 * thread be super-user or have a real or effective
	 * UID matching that of the target thread. We are not
	 * called unless these basic permission checks have
	 * already passed. The time-sharing class requires in
	 * addition that the calling thread be super-user if it
	 * is attempting to raise the upri limit above its current
	 * value This may have been checked previously but if our
	 * caller passed us a non-NULL credential pointer we assume
	 * it hasn't and we check it here.
	 */
	if (reqpcredp != NULL) {
		if (reqtsuprilim > tspp->ts_uprilim && !suser(reqpcredp)) {
			return (EPERM);
		}
	}

	tspp->ts_uprilim = reqtsuprilim;
	tspp->ts_upri = reqtsupri;
	TS_NEWUMDPRI(tspp);

	/*
	 * Set ts_nice to the nice value corresponding to the user
	 * priority we are setting.
	 */
	nice = 20 - (tsparmsp->ts_upri * 20) / ts_maxupri;
	if (nice == 40)
		nice = 39;
	tspp->ts_nice = nice;

	if ((tspp->ts_flags & TSKPRI) != 0) {
		return (0);
	}

	s = sched_lock();
	tspp->ts_dispwait = 0;
	tx = tspp->ts_tp;
	if (tx == curthread) {
		tx->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		if (DISP_PRIO(tx) > maxrunpri)
			tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
		else {
			tspp->ts_flags |= TSBACKQ;
			cpu_surrender(curthread);
		}
	} else {
		wasonq = dispdeq(tx);
		tx->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		if (wasonq == B_TRUE) {
			tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
			setbackdq(tx);
		} else {
			tspp->ts_flags |= TSBACKQ;
			if (tx->t_state == TS_ONPROC)
				cpu_surrender(tx);
		}
	}
	sched_unlock(s);
	return (0);
}

/*
 * ts_proccmp() is part of the implementation of the PC_GETPARMS
 * command of the priocntl system call. When the user specifies
 * multiple thread to priocntl PC_GETPARMS the criteria
 * for selecting a thread from the set is class specific. The
 * criteria used by the time-sharing class is the upri value
 * of the thread. ts_proccmp() simply compares two threads based
 * on their upri values.  All the ugly work of looping through the
 * processes in the set is done by higher level (class independent)
 * functions.
 */
static int
ts_proccmp(tsproc1p, tsproc2p)
	tsproc_t	*tsproc1p;
	tsproc_t	*tsproc2p;
{
	int res;

	res = (tsproc1p->ts_upri - tsproc2p->ts_upri);
	return (res);
}


/*
 * Arrange for thread to be placed in appropriate location
 * on dispatcher queue.
 */
static void
ts_preempt(t)
	kthread_id_t	t;
{
	tsproc_t	*tspp = (tsproc_t *)(t->t_cldata);
	register klwp_t	*lwp;
	extern int	kslice;

	ASSERT(SCHEDLOCK_HELD());

	/*
	 * If preempted in the kernel, make sure the thread has
	 * a kernel priority.
	 */
	if (!(tspp->ts_flags & TSKPRI) && (lwp = curthread->t_lwp) != NULL &&
	    lwp->lwp_state == LWP_SYS) {
		tspp->ts_flags |= TSKPRI;
		t->t_pri = ts_kmdpris[0];
	}

	if ((tspp->ts_flags & (TSBACKQ|TSKPRI)) == TSBACKQ) {
		tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
		tspp->ts_dispwait = 0;
		tspp->ts_flags &= ~TSBACKQ;
		setbackdq(t);
	} else if ((tspp->ts_flags & (TSBACKQ|TSKPRI)) == (TSBACKQ|TSKPRI)) {
		tspp->ts_flags &= ~TSBACKQ;
		setbackdq(t);
	} else {
		if (kslice)
			setbackdq(t);
		else
			setfrontdq(t);
	}
}

static void
ts_setrun(t)
	kthread_id_t	t;
{
	tsproc_t *tspp = (tsproc_t *)(t->t_cldata);

	ASSERT(SCHEDLOCK_HELD());

	if ((tspp->ts_flags & TSKPRI) == 0) {
		tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
		tspp->ts_dispwait = 0;
	}
	tspp->ts_flags &= ~TSBACKQ;
	t->t_state = TS_RUN;
	setbackdq(t);
}


/*
 * Prepare thread for sleep. We reset the thread priority so it will
 * run at the requested priority (as specified by the disp argument)
 * when it wakes up.
 */
/* ARGSUSED */
static void
ts_sleep(t, disp)
	kthread_id_t		t;
	short			disp;
{
	tsproc_t	*tspp = (tsproc_t *)(t->t_cldata);

	ASSERT(SCHEDLOCK_HELD());

	tspp->ts_flags |= TSKPRI | TSSLEPT;
	if (disp > ts_maxkmdpri)
		disp = ts_maxkmdpri;
	t->t_pri = ts_kmdpris[disp];
}


/*
 * Nominate a thread for sched to "swap in".  Choose
 * the highest priority runnable thread which is unloaded.
 */
/* ARGSUSED */
static void
ts_swapin(fm, t, runflagp)
	int		fm;
	kthread_id_t	*t;
	int		*runflagp;
{
	register tsproc_t	*tspp;
	kthread_id_t		tx, mtx;
	register int		maxpri;
	register int		oldlvl;
	int s;

	ASSERT(SCHEDLOCK_HELD());
	maxpri = -1;
	*runflagp = 0;

	for (tspp = ts_plisthead.ts_next; tspp != &ts_plisthead;
	    tspp = tspp->ts_next) {
		tx = tspp->ts_tp;
		if (tx->t_state == TS_RUN && ttoproc(tx)->p_stat != SIDL) {
			if ((tx->t_schedflag & TLOAD) == 0) {
				if (DISP_PRIO(tx) > maxpri) {
					mtx = tx;
					maxpri = DISP_PRIO(tx);
				}
			} else {
				*runflagp = 1;
			}
		}
	}
	if (maxpri == -1)
		*t = NULL;
	else {
		*t = mtx;
	}
}


/*
 * Nominate a thread for sched to swap out. Nominate the lowest
 * priority sleeping or stopped thread, or if none, nominate
 * the lowest priority runnable thread.
 */
/* ARGSUSED */
static void
ts_swapout(fm, jl, t, unloadlwpok)
	int		fm;
	kthread_id_t	jl;
	kthread_id_t	*t;
	boolean_t	*unloadlwpok;
{
	register tsproc_t	*tspp;
	kthread_id_t		tx, mtx;
	register pri_t		minspri;
	register pri_t		minrpri;

	ASSERT(SCHEDLOCK_HELD());
	mtx = NULL;
	minspri = minrpri = ts_maxglobpri + 1;
	for (tspp = ts_plisthead.ts_next; tspp != &ts_plisthead;
	    tspp = tspp->ts_next) {
		tx = tspp->ts_tp;
		if (LOCK_HELD(&tx->t_lock) ||
		    (tx->t_flag & LWPEXIT) ||
		    ttoproc(tx)->p_stat == SIDL ||
		    !(tx->t_schedflag & TLOAD) ||
		    !(tx->t_schedflag & TSWAPOK) ||
		    tx->t_dontswap ||
		    tx == jl)
			continue;

		if ((tx->t_state == TS_SLEEP || tx->t_state == TS_STOPPED ||
		    (tx->t_state == TS_RUN && mtx == NULL)) &&
		    DISP_PRIO(tx) < minspri) {
			mtx = tx;
			minspri = DISP_PRIO(tx);
		}
	}
	*t = mtx;
	*unloadlwpok = B_TRUE;
}


/*
 * Check for time slice expiration.  If time slice has expired
 * move thread to priority specified in tsdptbl for time slice expiration
 * and set runrun to cause preemption.
 */

static void
ts_tick(t)
	kthread_id_t	t;
{
	tsproc_t *tspp = (tsproc_t *)(t->t_cldata);
	boolean_t	wasonq;
	int s;

	if ((tspp->ts_flags & TSKPRI) != 0)
		/*
		 * No time slicing of procs at kernel mode priorities.
		 */
		return;

	ASSERT(MUTEX_HELD(&pidlock));
	if (--tspp->ts_timeleft <= 0) {
		s = sched_lock();
		wasonq = dispdeq(t);
		tspp->ts_cpupri = ts_dptbl[tspp->ts_cpupri].ts_tqexp;
		TS_NEWUMDPRI(tspp);
		t->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		tspp->ts_dispwait = 0;
		if (wasonq == B_TRUE) {
			tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
			setbackdq(t);
		} else {
			tspp->ts_flags |= TSBACKQ;
			cpu_surrender(t);
		}
		sched_unlock(s);
	}
}


/*
 * If thread is currently at a kernel mode priority (has slept or was preempted)
 * we assign it the appropriate user mode priority and time quantum
 * here.  If we are lowering the thread' priority below that of
 * other runnable threads we will normally set runrun here to
 * cause preemption.
 */
static void
ts_trapret()
{
	int		s;
	int		flags;
	tsproc_t	*tspp = (tsproc_t *)curthread->t_cldata;

	if ((flags = tspp->ts_flags) & TSKPRI) {
		s = sched_lock();

		/*
		 * If thread has blocked in the kernel (as opposed to
		 * being merely preempted), recompute the user mode priority.
		 */
		if (flags & TSSLEPT) {
			tspp->ts_cpupri = ts_dptbl[tspp->ts_cpupri].ts_slpret;
			TS_NEWUMDPRI(tspp);
/*
 * XXX - this happens too frequently, allowing users with heavy system
 * XXX - call activity to run unpreempted for a long time.

			tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
			tspp->ts_dispwait = 0;
 */
		}

		curthread->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		tspp->ts_flags &= ~(TSKPRI | TSSLEPT);

		if (DISP_PRIO(curthread) < maxrunpri) {
			cpu_surrender(curthread);	/* XXX */
		}
		sched_unlock(s);
	}
}


/*
 * Update the ts_dispwait values of all time sharing threads that
 * are currently runnable at a user mode priority and bump the priority
 * if ts_dispwait exceeds ts_maxwait.  Called once per second via
 * timeout which we reset here.
 */
static void
ts_update()
{
	register tsproc_t	*tspp;
	register int		oldlvl;
	boolean_t		wasonq;
	kthread_id_t		tx;
	int s;

	s = sched_lock();
	for (tspp = ts_plisthead.ts_next; tspp != &ts_plisthead;
	    tspp = tspp->ts_next) {
		tx = tspp->ts_tp;
		if ((tspp->ts_flags & TSKPRI) != 0)
			continue;
		if ((tx->t_state != TS_RUN && tx->t_state != TS_ONPROC))
			continue;
		tspp->ts_dispwait++;
		if (tspp->ts_dispwait <= ts_dptbl[tsumdpri].ts_maxwait)
			continue;
		tspp->ts_cpupri = ts_dptbl[tspp->ts_cpupri].ts_lwait;
		TS_NEWUMDPRI(tspp);
		tspp->ts_dispwait = 0;
		wasonq = dispdeq(tx);
		tx->t_pri = ts_dptbl[tsumdpri].ts_globpri;
		if (wasonq == B_TRUE) {
			tspp->ts_timeleft = ts_dptbl[tsumdpri].ts_quantum;
			setbackdq(tx);
		} else {
			tspp->ts_flags |= TSBACKQ;
			cpu_surrender(tx);
		}
	}
	sched_unlock(s);
	(void) timeout(ts_update, 0, HZ);
}


/*
 * Processes waking up go to the back of their queue.  We don't
 * need to assign a time quantum here because thread is still
 * at a kernel mode priority and the time slicing is not done
 * for threads running in the kernel after sleeping.  The proper
 * time quantum will be assigned by ts_trapret before the thread
 * returns to user mode.
 */
/* ARGSUSED */
static void
ts_wakeup(t)
	kthread_id_t	t;
{
	tsproc_t	*tsprocp = (tsproc_t *)(t->t_cldata);

	ASSERT(SCHEDLOCK_HELD());

	tsprocp->ts_flags &= ~TSBACKQ;
	setbackdq(t);
}


/*
 * Increment the nice value of the specified thread by incr and
 * return the new value in *retvalp.
 */
void
ts_donice(t, incr, retvalp)
	kthread_id_t	t;
	int		incr;
	int		*retvalp;
{
	int		newnice;
	tsproc_t	*tspp;
	tsparms_t	tsparms;

	/*
	 * Specifying a nice increment greater than the upper limit of
	 * 2 * NZERO - 1 will result in the thread's nice value being
	 * set to the upper limit.  We check for this before computing
	 * the new value because otherwise we could get overflow
	 * if a super-user specified some ridiculous increment.
	 */
	if (incr > 2 * NZERO - 1)
		incr = 2 * NZERO - 1;

	tspp = t->t_cldata;
	newnice = tspp->ts_nice + incr;
	if (newnice >= 2 * NZERO)
		newnice = 2 * NZERO - 1;
	else if (newnice < 0)
		newnice = 0;

	tsparms.ts_uprilim = tsparms.ts_upri =
			-((newnice - NZERO) * ts_maxupri) / NZERO;
	/*
	* Reset the uprilim and upri values of the thread.
	*/
	(void) ts_parmsset(&tsparms, tspp, (id_t)0, (cred_t *)NULL);

	/*
	 * Although ts_parmsset already reset ts_nice it may
	 * not have been set to precisely the value calculated above
	 * because ts_parmsset determines the nice value from the
	 * user priority and we may have truncated during the integer
	 * conversion from nice value to user priority and back.
	 * We reset ts_nice to the value we calculated above.
	 */
	tspp->ts_nice = (char)newnice;

	if (retvalp)
		*retvalp = newnice - NZERO;
}
