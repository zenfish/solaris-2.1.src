#ident	"@(#)cpu.c	1.9	92/08/28 SMI"

/*
 * Architecture-independent CPU control functions.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/thread.h>
#include <sys/cpuvar.h>
#include <sys/uadmin.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/cmn_err.h>

#ifdef MP
extern int	mp_cpu_start(u_int);
extern int	mp_cpu_stop(u_int);
#else  /* not MP */
#define	mp_cpu_start(int)	EINVAL
#define	mp_cpu_stop(int)	EINVAL
#endif /* MP */

/*
 * Set affinity for a specified CPU.
 * A reference count is incremented and the affinity is held until the
 * reference count is decremented to zero by affinity_clear().  This is
 * so regions of code requiring affinity can be nested.
 * No locking is required since only the current thread is affected.
 */
void
affinity_set(int cpu_id)
{
	register kthread_id_t t = curthread;
	int		mask;

	mask = 1 << cpu_id;

	if (t->t_affinity != ~0 && (t->t_affinity & mask) == 0) {
		cmn_err(CE_PANIC,
		    "affinity_set: setting %x but mask already set to %x\n",
		    mask, t->t_affinity);
	}
	t->t_affinitycnt++;
	t->t_affinity = mask;

	/*
	 * Make sure we're running on the right CPU.
	 */
	if (cpu_id != CPU->cpu_id) {
		register int s;

		s = sched_lock();
		CL_SETRUN(t);
		sched_unlock(s);
		swtch();
	}
}

/*
 * Decrement the affinity reservation count and if it becomes zero,
 * clear the CPU affinity for the current thread.
 */
void
affinity_clear(_VOID)
{
	kthread_id_t t = curthread;

	if (--t->t_affinitycnt == 0)
		t->t_affinity = ~0;
}

/*
 * Start CPU activity (clear QUIESCE flag).
 */
int
cpu_online(int cpun)
{
	if (cpun < 0 || cpun >= NCPU)
		return (ENXIO);
	return (mp_cpu_start((u_int)cpun));
}

/*
 * Suspend CPU activity. (set QUIESCE flag).
 */
int
cpu_offline(int cpun)
{
	if (cpun < 0 || cpun >= NCPU)
		return (ENXIO);
	return (mp_cpu_stop((u_int)cpun));
}

/*
 * Get CPU flags.
 */
int
cpu_status(int cpun, int *status)
{
	struct cpu	*cp;

	if (cpun < 0 || cpun >= NCPU || (cp = cpu[cpun]) == NULL)
		return (ENXIO);
	*status = cp->cpu_flags;
	return (0);
}

/*
 * Bind or unbind a thread to a particular CPU.
 * This is a best-effort sort of thing.  Not all architectures will be able
 * to support this.
 *
 * (only the current thread is supported at this time, but the interface
 * has been set defined to do this for other threads eventually.)
 */
int
cpu_bind(kthread_t *t, int cpun, int on)
{
	int	error = 0;
	struct cpu *cp;

	/*
	 * For now, only the current thread is supported.  The locking
	 * is not in place for threads to change another thread's affinity.
	 * The way to do this is to have a separate LWP field for user-requested
	 * advisory binding, the t_affinity field can be set from that as
	 * long as there are no other reasons for hard affinity.
	 */
	if (t != curthread)
		return (EINVAL);

	switch (on) {
	case 1:
		if (cpun < 0 || cpun >= NCPU || (cp = cpu[cpun]) == NULL)
			error = ENXIO;
		else if (cp->cpu_flags & CPU_QUIESCED)
			error = EBUSY;
		else if ((curthread->t_affinity & (1 << cpun)) == 0)
			error = EINVAL;
		else
			affinity_set(cpun);
		break;

	case 0:
		affinity_clear();
		break;

	default:
		error = EINVAL;
	}
	return (error);
}
