/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)tblock_chan.c	1.15	92/07/14 SMI"

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/reboot.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/cpuvar.h>
#include <sys/disp.h>

struct sleepq sleepq[NSLEEPQ];

t_block_sig_chan(int chan)
{
	curthread->t_schedflag |= WAKEABLE;
	t_block_chan(chan);
}

t_block_chan(int chan)
{
	register struct sleepq *spq;
	kthread_id_t tp, *tpp;
	klwp_t *lwp = ttolwp(curthread);

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(curthread != CPU->cpu_idle_thread);
	ASSERT(CPU->cpu_on_intr == 0);
	ASSERT(curthread->t_wchan0 == 0 && curthread->t_wchan == NULL);
	ASSERT(curthread->t_state == TS_ONPROC);

	CL_SLEEP(curthread, 0);			/* assign kernel priority */
	curthread->t_state = TS_SLEEP;
	curthread->t_wchan0 = 0;
	curthread->t_wchan = (caddr_t)chan;
	if (lwp != NULL) {
		lwp->lwp_ru.nvcsw++;
		(void) new_mstate(curthread, LMS_SLEEP);
	}
	spq = sqhash(chan);
	sleepq_insert(spq, curthread);
}

kthread_id_t
t_release_chan(int chan)
{
	sleepq_t	*spq;

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(CPU->cpu_on_intr == 0);

	spq = sqhash(chan);
	return (sleepq_wakeone_chan(spq, chan));
}

t_release_all_chan(int chan)
{
	sleepq_t	*spq;

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(CPU->cpu_on_intr == 0);

	spq = sqhash(chan);
	sleepq_wakeall_chan(spq, chan);
}

t_waitqempty_chan(caddr_t chan)
{
	register sleepq_t *spq;
	kthread_id_t tp;

	spq = sqhash(chan);

	for (tp = spq->sq_first; tp != 0; tp = tp->t_link) {
		if (tp->t_wchan == chan && tp->t_wchan0 == 0)
			return (0);
	}
	return (1);
}

#ifndef LOCKNEST


lock_t	liplock;

int
lip_lock()
{
	return (lock_set_spl(&liplock, ipltospl(LOCK_LEVEL)));
}

int
lip_unlock(s)
	int s;
{
	lock_clear_splx(&liplock, s);
}

#endif /* LOCKNEST */
