/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sysclass.c	1.19	92/07/14 SMI"	/* from SVr4.0 1.12 */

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
#include <sys/cmn_err.h>
#include <sys/proc.h>
#include <sys/debug.h>
#include <sys/inline.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <sys/kmem.h>

/*
 * Class specific code for the sys class. There are no
 * class specific data structures associated with
 * the sys class and the scheduling policy is trivially
 * simple. There is no time slicing.
 */

void		sys_init();
STATIC int	sys_fork(), sys_enterclass(), sys_nosys();
STATIC void	sys_forkret(), sys_nullsys(), sys_preempt(), sys_setrun();
STATIC void	sys_sleep(), sys_wakeup();

struct classfuncs sys_classfuncs = {
	/* messages to class manager */
	{
		sys_nosys,	/* admin */
		sys_nosys,	/* getclinfo */
		sys_nullsys,	/* getglobpri */
		sys_nosys,	/* parmsin */
		sys_nosys,	/* parmsout */
	},
	/* operations on threads */
	{
		sys_enterclass,	/* enterclass */
		sys_nullsys,	/* exitclass */
		sys_fork,
		sys_forkret,	/* forkret */
		sys_nullsys,	/* parmsget */
		sys_nosys,	/* parmsset */
		sys_nosys,	/* proccmp */
		sys_nullsys,	/* stop */
		sys_nullsys,	/* swapin */
		sys_nullsys,	/* swapout */
		sys_nullsys,	/* trapret */
		sys_preempt,
		sys_setrun,
		sys_sleep,
		sys_nullsys,	/* tick */
		sys_wakeup,
	}

};


/* ARGSUSED */
void
sys_init(cid, clparmsz, clfuncspp, maxglobprip)
	id_t		cid;
	int		clparmsz;
	classfuncs_t	**clfuncspp;
	pri_t		*maxglobprip;
{
	*clfuncspp = &sys_classfuncs;

	if (v.v_maxsyspri < PSLEP) {
		cmn_err(CE_WARN,
		    "Max system class priority must be >= %d, "
		    "configured value is %d\n- resetting v.v_maxsyspri to %d\n",
		    PSLEP, v.v_maxsyspri, PSLEP);
		v.v_maxsyspri = PSLEP;
	}
	*maxglobprip = (pri_t)v.v_maxsyspri;
}

STATIC int
sys_enterclass()
{
	return (0);
}

/* ARGSUSED */
STATIC int
sys_fork(t, ct)
	kthread_id_t t;
	kthread_id_t ct;
{
	/*
	 * No class specific data structure
	 */
	return (0);
}


/* ARGSUSED */
STATIC void
sys_forkret(t, ct)
	kthread_id_t t;
	kthread_id_t ct;
{
	kthread_id_t last;
	register proc_t *pp = ttoproc(t);
	register proc_t *cp = ttoproc(ct);

	ASSERT (t == curthread);

	mutex_enter (&pp->p_lock);
	pp->p_flag &= ~HOLDLWPS;
	last = t;
	while ((t = t->t_forw) != last) {
		if ((t->t_flag & HOLDLWP) == 0)
			lwp_continue(t);
	}
	mutex_exit (&pp->p_lock);

	mutex_enter (&cp->p_lock);
	continuelwps(cp);
	mutex_exit (&cp->p_lock);
}


STATIC int
sys_nosys()
{
	return (ENOSYS);
}


STATIC void
sys_nullsys()
{
}

STATIC void
sys_preempt(t)
	kthread_id_t	t;
{
	extern int	kslice;

	if (kslice)
		setbackdq(t);
	else
		setfrontdq(t);
}


STATIC void
sys_setrun(t)
	kthread_id_t	t;
{
	/*
	 * Processes in the sys class always go on the back of the queue.
	 */
	t->t_state = TS_RUN;
	setbackdq(t);
}


/* ARGSUSED */
STATIC void
sys_sleep(t, disp)
	kthread_id_t	t;
	short	disp;
{
}


/*
 * Processes waking up go to the back of their queue.
 */
STATIC void
sys_wakeup(t)
	kthread_id_t	t;
{
	struct cpu	*cp;

	ASSERT(SCHEDLOCK_HELD());

	setbackdq(t);
}
