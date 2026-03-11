/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)tblock_sobj.c	1.7	92/07/14 SMI"

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/reboot.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/cpuvar.h>
#include <sys/sleepq.h>
#include <sys/tblock.h>
#include <sys/psw.h>
#include <sys/disp.h>

extern kthread_t	*rw_owner(krwlock_t *);
extern kthread_t	*mutex_owner(kmutex_t *);
extern kthread_t	*cv_owner(kcondvar_t *);
extern kthread_t	*sema_owner(ksema_t *);

kthread_t *
no_owner(caddr_t sobj)
{
	return ((kthread_t *)NULL);
}	/* end of no_owner */

/*
 * The following table is used to implement the
 * SOBJ_OWNER() and SOBJ_QNUM() macros.
 */
sobj_ops_t	sobj_ops[] =
{
	{ SOBJ_NONE,	QOBJ_DEF,	no_owner	},
	{ SOBJ_MTX,	QOBJ_MTX,	mutex_owner	},
	{ SOBJ_WRT,	QOBJ_RDR,	rw_owner	},
	{ SOBJ_WRT,	QOBJ_WRT,	rw_owner	},
	{ SOBJ_CV,	QOBJ_CV,	cv_owner	},
	{ SOBJ_SEM,	QOBJ_SEM,	sema_owner	},
};

static int	sobj_count = (sizeof (sobj_ops) / sizeof (sobj_ops_t));

/*
 * The current thread is blocking on a synchronization object
 * at address "sobj_addr," where the synchronization object
 * is of type "sobj_type."
 *
 * "tstile" is a reference to the synchronization object's attendant
 * turnstile pointer.
 */
void
t_block_sig(caddr_t sobj_addr, turnstile_id_t *tstile_id, syncobj_t sobj_type)
{
	curthread->t_schedflag |= WAKEABLE;
	t_block(sobj_addr, tstile_id, sobj_type);
}	/* end of t_block_sig */


/*
 * The current thread is blocking on a synchronization object
 * at address "sobj_addr," where the synchronization object
 * is of type "sobj_type."
 *
 * "tstile" is a reference to the synchronization object's attendant
 * turnstile pointer.
 */
void
t_block(caddr_t sobj_addr, turnstile_id_t *tstile_id, syncobj_t sobj_type)
{
	qobj_t	qnum;
	klwp_t	*lwp = ttolwp(curthread);

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(curthread != CPU->cpu_idle_thread);
	ASSERT(CPU->cpu_on_intr == 0);
	ASSERT(curthread->t_wchan0 == 0 && curthread->t_wchan == NULL);
	ASSERT(curthread->t_state == TS_ONPROC);

	CL_SLEEP(curthread, 0);		/* assign kernel priority */
	if (*tstile_id == 0)
		tstile_alloc(tstile_id);
	curthread->t_state = TS_SLEEP;
	curthread->t_wchan0 = 0;
	curthread->t_wchan = sobj_addr;
	curthread->t_qnum = (u_char)(qnum = SOBJ_QNUM(sobj_type));
	curthread->t_sobj_type = (u_char)sobj_type;
	curthread->t_tstile_id = tstile_id;
	if (lwp != NULL) {
		lwp->lwp_ru.nvcsw++;
		(void) new_mstate(curthread, LMS_SLEEP);
	}
	tstile_insert(*tstile_id, qnum, curthread);
}	/* end of t_block */

void
t_rwblock(caddr_t sobj_addr, turnstile_id_t *tstile_id, syncobj_t sobj_type)
{
	qobj_t		qnum;

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(curthread != CPU->cpu_idle_thread);
	ASSERT(CPU->cpu_on_intr == 0);
	ASSERT(curthread->t_wchan0 == 0 && curthread->t_wchan == NULL);
	ASSERT(curthread->t_state == TS_ONPROC);

	CL_SLEEP(curthread, 0);		/* assign kernel priority */
	if (*tstile_id == 0)
		tstile_alloc(tstile_id);
	curthread->t_state = TS_SLEEP;
	curthread->t_wchan0 = 0;
	curthread->t_wchan = sobj_addr;
	curthread->t_sobj_type = (u_char)sobj_type;
	curthread->t_tstile_id = tstile_id;
	if (ttolwp(curthread) != NULL)
		(void) new_mstate(curthread, LMS_SLEEP);
	tstile_rwinsert(*tstile_id, SOBJ_PRI(sobj_type), curthread);
}	/* end of t_rwblock */


/*
 * Wake up the first thread (i.e., the thread with the
 * highest dispatch priority) in the indicated sleep queue.
 */
kthread_t *
t_release(turnstile_id_t *tstile_id, qobj_t qnum)
{
	register kthread_t *tp;

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(CPU->cpu_on_intr == 0);

	if (*tstile_id == 0)
		return ((kthread_t *)NULL);
	tp = tstile_wakeone(*tstile_id, qnum);
	tstile_free(tstile_id);
	return (tp);
}	/* end of t_release */

/*
 * Wake up all threads in the indicated sleep queue.
 */
void
t_release_all(turnstile_id_t *tstile_id, qobj_t qnum)
{
	ASSERT(SCHEDLOCK_HELD());
	ASSERT(CPU->cpu_on_intr == 0);

	if (*tstile_id == 0)
		return;
	tstile_wakeall(*tstile_id, qnum);
	tstile_free(tstile_id);
}	/* end of t_release_all */

void
t_release_until(turnstile_id_t *tstile_id, syncobj_t sobj_type)
{
	ASSERT(SCHEDLOCK_HELD());
	ASSERT(CPU->cpu_on_intr == 0);

	if (*tstile_id == 0)
		return;
	tstile_wakeuntil(*tstile_id, sobj_type);
	tstile_free(tstile_id);
}	/* end of t_release_until */

/*
 * Return whether the indicated sleep queue
 * is empty (i.e., no threads are waiting in
 * this queue).
 */
int
t_waitqempty(turnstile_id_t tstile_id, qobj_t qnum)
{
	return (tstile_empty(tstile_id, qnum));
}	/* end of t_waitqempty */
