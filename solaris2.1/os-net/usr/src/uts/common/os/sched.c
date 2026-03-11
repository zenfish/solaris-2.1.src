/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sched.c	1.28	92/09/23 SMI"	/* from SVr4.0 1.16 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/psw.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/proc.h>
#include <sys/systm.h>
#include <sys/cpuvar.h>
#include <sys/var.h>
#include <sys/tuneable.h>
#include <sys/debug.h>
#include <sys/inline.h>
#include <sys/cmn_err.h>
#include <sys/buf.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <vm/seg.h>
#include <vm/seg_kp.h>
#include <vm/as.h>
#include <vm/seg_kmem.h>
#include <sys/vmsystm.h>
#include <sys/modctl.h>

/*
 * The scheduler sleeps on runout when there is no one to swap in.
 * It sleeps on runin when it could not find space to swap someone
 * in or after swapping someone in.
 */

char	runout;
char	runin;

extern	kmutex_t	swap_lock;

/*
 * Memory scheduler.
 */
void
sched()
{
	kthread_id_t		t;
	kthread_id_t		tx;
	register sclass_t	*clp;
	register int		maxpri;
	register int		minpri;
	register int		i;
	int			runnable;
	int			runflag;
	kthread_id_t		justloaded;
	boolean_t		ulok;
	boolean_t		unloadlwpok;
	int			s;
	extern			int moddebug;

loop:
	/*
	 * Find a process to activate.
	 * Call the class specific swapin() functions to nominate
	 * one process from each class to bring in.  Select nominee
	 * with highest priority.
	 */

	s = sched_lock();
	maxpri = -1;
	runnable = 0;
	t = NULL;
	for (clp = &sclass[1]; clp < &sclass[nclass]; clp++) {
		if (!SCHED_INSTALLED(clp))
			continue;

		tx = NULL;
		runflag = 0;
		CL_SWAPIN(clp, freemem, &tx, &runflag);

		if (tx != NULL && DISP_PRIO(tx) > maxpri) {
			t = tx;
			maxpri = DISP_PRIO(tx);
		}
		if (runflag != 0)
			runnable++;
	}

	/*
	 * We only accept the nominated thread if it is unloaded.
	 * If the nominated thread fails this criteria or there
	 * is no nominated thread we wait.
	 */
	if (maxpri == -1 || (t->t_schedflag & TLOAD)) {
		if (freemem <= tune.t_gpgslo) {
			justloaded = NULL;
			sched_unlock(s);
			goto unload;
		}
block:
		runout++;
		curthread->t_state = TS_STOPPED;
		(void) new_mstate(curthread, LMS_SLEEP);
		sched_unlock(s);
		swtch();
		goto loop;
	}
	sched_unlock(s);

	/*
	 * See if there is memory for that process; if so, let it go.
	 */
	justloaded = NULL;

	if (freemem > tune.t_gpgslo ||
	    (runnable == 0 && freemem > tune.t_minarmem)) {
		if (swapin(t))
			goto unload;
		if (freemem > tune.t_gpgslo + minfree)	/* XXX */
			goto loop;
		if (freemem > tune.t_gpgslo) {	/* XXX */
			s = sched_lock();
			goto block;
		}
		justloaded = t;
	}

	/*
	 * Unload all unloadable modules, then
	 * look for a thread to swap out.
	 * Call the class specific swapout() functions to nominate
	 * one thread from each class to swap out.  Select nominee
	 * with lowest priority.
	 */

unload:

	modreap();

	/*
	 * We have to hold the scheduler lock for the duration.
	 * Otherwise the identity of the nominated thread may change.
	 */
	mutex_enter(&swap_lock);
	s = sched_lock();
	t = NULL;
	minpri = v.v_nglobpris;
	for (clp = &sclass[1]; clp < &sclass[nclass]; clp++) {
		if (!SCHED_INSTALLED(clp))
			continue;
		tx = NULL;
		ulok = 0;

		CL_SWAPOUT(clp, freemem, justloaded, &tx, &ulok);
		if (tx != NULL && DISP_PRIO(tx) < minpri) {
			t = tx;
			minpri = DISP_PRIO(tx);
			unloadlwpok = ulok;
		}
	}
	if (minpri != v.v_nglobpris && t != NULL) {
		int retval;

		ASSERT(ttolwp(t) != NULL);
		ASSERT(!(ttoproc(t)->p_flag & SSYS));
		if (t->t_state == TS_ZOMB ||
		    (t->t_flag & LWPEXIT) ||
		    ttoproc(t)->p_stat == SIDL ||
		    !(t->t_schedflag & TLOAD) ||
		    !(t->t_schedflag & TSWAPOK) ||
		    t->t_dontswap) {
			sched_unlock(s);
			mutex_exit(&swap_lock);
			goto unload;
		}
		if (unloadlwpok == B_TRUE) {
			t->t_schedflag &= ~TLOAD;
			if (t->t_state == TS_RUN)
				dq_srundec(DISP_PRIO(t));
			nswapped++;
		}
		sched_unlock(s);
		retval = swapout(t, unloadlwpok);	/* XXX */

		s = sched_lock();
		if (retval == 0 &&		/* swapout failed */
		    unloadlwpok == B_TRUE) {
			ASSERT(!(t->t_schedflag & TLOAD));
			t->t_schedflag |= TLOAD;
			if (t->t_state == TS_RUN)
				dq_sruninc(DISP_PRIO(t));
			nswapped--;
		}
	}

	/*
	 * Delay for 1 second and look again later.
	 */
	runin++;
	curthread->t_state = TS_STOPPED;
	(void) new_mstate(curthread, LMS_SLEEP);
	sched_unlock(s);
	mutex_exit(&swap_lock);
	swtch();
	goto loop;
}

int
swapin(t)
	kthread_id_t t;
{
	int err = 0;
	int s;

	/*
	 * We may not be sched().
	 * Check for low memory and kick off sched() if possible.
	 */
	while (curthread != &t0 && freemem <= tune.t_gpgslo) {
		s = sched_lock();
		if (t0.t_state == TS_STOPPED) {
			t0.t_state = TS_RUN;
			runin = runout = 0;
			setfrontdq(&t0);
		}
		sched_unlock(s);
		delay(HZ/10);
	}

	/*
	 * swapin() is called from several places; serialize here.
	 * The callers must ensure that the thread doesn't disappear.
	 */
	mutex_enter(&swap_lock);

	if (t->t_schedflag & TLOAD) {	/* sombody else swapped it in */
		mutex_exit(&swap_lock);
		return (0);
	}
	ASSERT(ttolwp(t) != NULL);
	ASSERT(!(ttoproc(t)->p_flag & SSYS));

	rw_enter(&kas.a_lock, RW_READER);
	err = segkp_fault(segkp->s_as->a_hat, segkp, t->t_swap,
	    swapsize(t->t_swap), F_SOFTLOCK, S_OTHER);
	rw_exit(&kas.a_lock);

	if (err == 0) {
		struct cpu *cpup = CPU;

		CPU_STAT_ENTER_K(cpup);
		CPU_STAT_ADDQ(cpup, cpu_vminfo.swapin, 1);
		CPU_STAT_ADDQ(cpup, cpu_vminfo.pgswapin,
		    btopr(swapsize(t->t_swap)));
		CPU_STAT_EXIT_K(cpup);

		s = sched_lock();
		ttoproc(t)->p_swapcnt--;
		ASSERT(!(t->t_schedflag & TLOAD));
		t->t_schedflag |= TLOAD;
		if (t->t_state == TS_RUN)
			dq_sruninc(DISP_PRIO(t));
		nswapped--;
		ASSERT(nswapped >= 0);
		sched_unlock(s);
	}

	mutex_exit(&swap_lock);
	return (err);
}

/*
 * Swap out lwps.  XXX: This needs work.
 * Returns 1 on success and 0 on failure.
 */
int
swapout(t, unloadlwpok)
	kthread_id_t t;
	boolean_t unloadlwpok;
{
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	int errx;
	struct cpu *cpup;

	ASSERT(MUTEX_HELD(&swap_lock));

	/*
	 * Don't swap it if it's locking down all its pages.
	 * XXX should use t_dontswap for this but it's busted (see syscall)
	 */
	if (p->p_as->a_paglck)
		return (0);

	if (unloadlwpok == B_TRUE) {
		rw_enter(&kas.a_lock, RW_READER);
		lwp->lwp_ru.nswap++;
		if (errx = segkp_fault(segkp->s_as->a_hat, segkp, t->t_swap,
		    swapsize(t->t_swap), F_SOFTUNLOCK, S_WRITE)) {
			lwp->lwp_ru.nswap--;
			rw_exit(&kas.a_lock);
			return (0);
		}
		p->p_swapcnt++;
		rw_exit(&kas.a_lock);
		CPU_STAT_ADD(CPU, cpu_vminfo.pgswapout,
		    btopr(swapsize(t->t_swap)));
	}

	/*
	 * unload address space when all of a process's lwps are swapped out.
	 */
	if (p->p_swapcnt == p->p_lwpcnt) {
		(void) as_swapout((struct as *)(p->p_as));
		cpup = CPU;
		CPU_STAT_ENTER(cpup);
		CPU_STAT_ADDQ(cpup, cpu_vminfo.swapout, 1);
		CPU_STAT_EXIT(cpup);
	}
	return (1);
}

/*
 * Make current thread swappable. Returns error argument passed in.
 */
int
setswappingon(error)
	int error;
{
	curthread->t_dontswap--;
	return (error);
}
