/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sleepq.c	1.6	92/07/14 SMI"

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/reboot.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/cpuvar.h>
#include <sys/pirec.h>
#include <sys/sleepq.h>
#include <sys/tblock.h>

/*
 * Operations on sleepq_t structures.
 */

/*
 * Insert thread "c" into sleep queue "spq" in
 * dispatch priority order.
 */
void
sleepq_insert(sleepq_t *spq, kthread_t *c)
{
	kthread_t	*tp;
	kthread_t	**tpp;

	ASSERT(SCHEDLOCK_HELD());
	tpp = &spq->sq_first;
	while (tp = *tpp)
	{
		if (DISP_PRIO(c) > DISP_PRIO(tp))
			break;
		tpp = &tp->t_link;
	}
	*tpp = c;
	c->t_link = tp;
}	/* end of sleepq_insert */

/*
 * Wake the first (highest dispatch priority) thread
 * in sleep queue "spq"
 */
kthread_t *
sleepq_wakeone(sleepq_t *spq)
{
	register kthread_t *tp;
	register kthread_t **tpp;

	ASSERT(SCHEDLOCK_HELD());
	tpp = &spq->sq_first;
	if ((tp = *tpp) != NULL) {
		*tpp = tp->t_link;
		tp->t_tstile_id = NULL;
		tp->t_wchan = NULL;
		tp->t_wchan0 = 0;
		tp->t_link = NULL;
		tp->t_sobj_type = (u_char)SOBJ_NONE;
		if (tp->t_schedflag & WAKEABLE)
		{
			tp->t_schedflag &= ~WAKEABLE;
			ttoproc(tp)->p_lwpblocked--;
		}
		ASSERT(tp->t_state == TS_SLEEP);
		tp->t_state = TS_RUN;
		CL_WAKEUP(tp);
	}
	return (tp);
}	/* end of sleepq_wakeone */

/*
 * Wake all threads in sleep queue "spq".
 * Returns the # of threads awakened.
 */
int
sleepq_wakeall(sleepq_t *spq)
{
	register kthread_t 	*tp;
	register kthread_t	**tpp;
	register int		cnt = 0;

	ASSERT(SCHEDLOCK_HELD());
	tpp = &spq->sq_first;
	while ((tp = *tpp) != NULL)
	{
		*tpp = tp->t_link;
		tp->t_tstile_id = NULL;
		tp->t_wchan = NULL;
		tp->t_wchan0 = 0;
		tp->t_link = NULL;
		tp->t_sobj_type = (u_char)SOBJ_NONE;
		ASSERT(tp->t_state == TS_SLEEP);
		tp->t_state = TS_RUN;
		if (tp->t_schedflag & WAKEABLE)
		{
			tp->t_schedflag &= ~WAKEABLE;
			ttoproc(tp)->p_lwpblocked--;
		}
		CL_WAKEUP(tp);
		++cnt;
	}
	spq->sq_first = NULL;
	return (cnt);
}	/* end of sleepq_wakeall */

/*
 * Yank a particular thread out of sleep queue "spq" and
 * wake it up.
 */
kthread_t *
sleepq_unsleep(sleepq_t *spq, kthread_t *t)
{
	register kthread_t	*nt;
	register kthread_t	**ptl;

	ASSERT(SCHEDLOCK_HELD());
	ptl = &spq->sq_first;
	while ((nt = *ptl) != NULL)
	{
		if (nt == t)
		{
			*ptl = t->t_link;
			t->t_tstile_id = NULL;
			t->t_wchan = NULL;
			t->t_wchan0 = 0;
			t->t_link = NULL;
			t->t_sobj_type = (u_char)SOBJ_NONE;
			if (t->t_schedflag & WAKEABLE)
			{
				t->t_schedflag &= ~WAKEABLE;
				ttoproc(t)->p_lwpblocked--;
			}
			return (t);
		}
		ptl = &nt->t_link;
	}
	return (NULL);
}	/* end of sleepq_unsleep */

/*
 * Yank a particular thread out of sleep queue
 * "spq" but don't wake it up.
 */
kthread_t *
sleepq_dequeue(sleepq_t *spq, kthread_t *t)
{
	register kthread_t	*nt;
	register kthread_t	**ptl;

	ASSERT(SCHEDLOCK_HELD());
	ptl = &spq->sq_first;
	while ((nt = *ptl) != NULL)
	{
		if (nt == t)
		{
			*ptl = t->t_link;
			t->t_link = NULL;
			return (t);
		}
		ptl = &nt->t_link;
	}
	return (NULL);
}	/* end of sleepq_dequeue */

kthread_t *
sleepq_wakeone_chan(sleepq_t *spq, int chan)
{
	register kthread_t 	*tp;
	register kthread_t	**tpp;

	tpp = &spq->sq_first;
	while (tp = *tpp)
	{
		if (tp->t_wchan == (caddr_t)chan && tp->t_wchan0 == 0)
		{
			*tpp = tp->t_link;
			tp->t_wchan = 0;
			tp->t_link = 0;
			if (tp->t_schedflag & WAKEABLE)
			{
				register proc_t	*p;

				tp->t_schedflag &= ~WAKEABLE;
				if ((p = ttoproc(tp)) != NULL)
					p->p_lwpblocked--;
			}
			ASSERT(tp->t_state == TS_SLEEP);
			tp->t_state = TS_RUN;
			CL_WAKEUP(tp);
			return (tp);
		}
		tpp = &tp->t_link;
	}
	return ((kthread_id_t)NULL);
}	/* end of sleepq_wakeone_chan */

void
sleepq_wakeall_chan(sleepq_t *spq, int chan)
{
	register kthread_t 	*tp;
	register kthread_t	**tpp;

	tpp = &spq->sq_first;
	while ((tp = *tpp) != NULL)
	{
		if (tp->t_wchan == (caddr_t)chan && tp->t_wchan0 == 0)
		{
			*tpp = tp->t_link;
			if (tp->t_schedflag & WAKEABLE)
			{
				register proc_t	*p;

				tp->t_schedflag &= ~WAKEABLE;
				if ((p = ttoproc(tp)) != NULL)
					p->p_lwpblocked--;
			}
			tp->t_wchan = 0;
			tp->t_link = 0;
			ASSERT(tp->t_state == TS_SLEEP);
			tp->t_state = TS_RUN;
			CL_WAKEUP(tp);
			continue;
		}
		tpp = &tp->t_link;
	}
}	/* end of sleepq_wakeall_chan */

/*
 * Insert thread "c" into sleep queue "spq" in
 * dispatch priority order, with higher priority
 * given to threads sleeping on synch objects of type
 * "sobj_type".
 */
void
sleepq_rwinsert(sleepq_t *spq, kthread_t *c, syncobj_t sobj_type)
{
	kthread_t	*tp;
	kthread_t	**tpp;

	ASSERT(SCHEDLOCK_HELD());
	tpp = &spq->sq_first;
	while (tp = *tpp)
	{
		pri_t	cpri;
		pri_t	tpri;

		cpri = DISP_PRIO(c);
		tpri = DISP_PRIO(tp);
		if (cpri > tpri)
			break;
		else if ((cpri == tpri) && (c->t_sobj_type == sobj_type))
		{
			if (tp->t_sobj_type != sobj_type)
					break;
		}
		tpp = &tp->t_link;
	}
	*tpp = c;
	c->t_link = tp;
}	/* end of sleepq_rwinsert */

/*
 * Starting at the beginning of the sleep queue,
 * wake all threads until you arrive at a thread
 * not waiting for a synch object of type sobj_type.
 */
int
sleepq_wakeuntil(sleepq_t *spq, syncobj_t sobj_type)
{
	register kthread_t 	*tp;
	register kthread_t	**tpp;
	int			cnt = 0;

	ASSERT(SCHEDLOCK_HELD());
	tpp = &spq->sq_first;
	while (tp = *tpp)
	{
		if (tp->t_sobj_type != sobj_type)
			return (cnt);
		*tpp = tp->t_link;
		tp->t_tstile_id = NULL;
		tp->t_wchan = NULL;
		tp->t_wchan0 = 0;
		tp->t_link = NULL;
		tp->t_sobj_type = (u_char)SOBJ_NONE;
		ASSERT(tp->t_state == TS_SLEEP);
		tp->t_state = TS_RUN;
		if (tp->t_schedflag & WAKEABLE)
		{
			tp->t_schedflag &= ~WAKEABLE;
			ttoproc(tp)->p_lwpblocked--;
		}
		CL_WAKEUP(tp);
		++cnt;
	}
	return (cnt);
}	/* end of sleepq_wakeuntil */
