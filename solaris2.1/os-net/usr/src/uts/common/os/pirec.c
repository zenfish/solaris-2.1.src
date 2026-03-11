/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)pirec.c	1.7	92/07/14 SMI"

#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/reboot.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/cpuvar.h>
#include <sys/kmem.h>
#include <sys/pirec.h>
#include <sys/psw.h>

/*
 * Initialize the pirec using the function
 * arguments.
 */
void
pirec_init(pirec_t *p, kthread_t *t, pri_t epri)
{
	p->pi_epri_hi = (int)epri;
	p->pi_owner = t;
}	/* end of pirec_alloc */

void
pirec_clear(pirec_t *p)
{
	p->pi_epri_hi = 0;
	p->pi_forw = NULL;
	p->pi_back = NULL;
	p->pi_owner = NULL;
}	/* end of pirec_clear */

/*
 * Insert a pirec in a circular linked list
 * of pirec's.
 */
void
pirec_insque(pirec_t *p, pirec_t *q)
{
	ASSERT(p != q);
	p->pi_forw = q;
	p->pi_back = q->pi_back;
	q->pi_back->pi_forw = p;
	q->pi_back = p;
}	/* end of pirec_insque */

/*
 * Remove a pirec from a circular linked list
 * of pirec's.
 */
void
pirec_remque(pirec_t *p)
{
	p->pi_back->pi_forw = p->pi_forw;
	p->pi_forw->pi_back = p->pi_back;
}	/* end of pirec_remque */

/*
 * Traverse a thread's list of priority-inverted held
 * locks to compute the effective dispatch priority of
 * the thread.
 *
 * This operation is generally performed when a thread
 * releases a priority-inverted lock.
 */
pri_t
pirec_calcpri(pirec_t *pirec, pri_t disp_pri)
{
	pirec_t	*pir;

	if ((pir = pirec) != NULL)
	{
		int	dpri;

		dpri = (int)disp_pri;
		do
		{
			dpri = MAX(dpri, pir->pi_epri_hi);
			pir = pir->pi_forw;
		} while (pir != pirec);
		disp_pri = (pri_t)dpri;
	}
	return (disp_pri);
}	/* end of pirec_calcpri */

#ifdef PIREC_VERIFY
void
pirec_verify(pirec_t *pirec, kthread_t *t)
{
	pirec_t	*pir;

	if ((pir = pirec) != NULL)
	{
		do
		{
			ASSERT((pir->pi_forw != NULL) &&
				(pir->pi_back != NULL) &&
				(pir->pi_epri_hi != 0) &&
				(pir->pi_owner == t));
			pir = pir->pi_forw;
		} while (pir != pirec);
	}
}	/* end of pirec_calcpri */
#endif /* PIREC_VERIFY */
