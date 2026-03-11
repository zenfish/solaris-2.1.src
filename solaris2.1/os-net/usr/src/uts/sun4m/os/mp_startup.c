/*
 * Copyright (c) 1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)mp_startup.c	1.44	92/10/10 SMI"

#include <sys/types.h>
#include <sys/thread.h>
#include <sys/cpuvar.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/proc.h>
#include <sys/disp.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/class.h>
#include <sys/cmn_err.h>
#include <sys/map.h>
#include <sys/intreg.h>
#include <sys/debug.h>
#include <sys/asm_linkage.h>
#include <sys/x_call.h>
#include <sys/asm_linkage.h>
#include <sys/var.h>
#include <sys/vtrace.h>
#include <vm/hat_srmmu.h>	/* needed for contexts below */
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg_kmem.h>

/*
 * Currently, must statically allocate CPU, and thread structs for all CPUs.
 */
struct cpu	cpus[NCPU];			/* CPU data */
struct cpu	*cpu[NCPU] = {&cpus[0]};	/* pointers to all CPUs */

extern int vac;
extern int cache;
extern int vac_copyback;

#ifdef	MP				/* Around almost entire file */
/*
 * Useful for disabling MP bring-up for an MP capable kernel
 * (a kernel that was built with MP defined)
 */
int use_mp = 1;

int mp_cpus = 0xf;	/* Use all CPU's (4) */

/*
 * This variable is used by the hat layer to decide whether or not
 * critical sections are needed to prevent race conditions.  For sun4m,
 * this variable is set once enough MP initialization has been done in
 * order to allow cross calls.
 */
int flushes_require_xcalls = 0;

/*
 * This variable is set when CPU 0 wants to indicate that the
 * other CPUs can continue.  It is set after CPU 0 knows that
 * all other CPUs have initialized their caches.
 */
int cpus_go_ahead = 0;

static void	mp_startup(void);
static caddr_t	map_regs(caddr_t, u_int, int);

caddr_t prom_mailbox[NCPU];		/* XXX - should be part of machcpu? */
u_int	cpu_nodeid[NCPU];
int	cpu_exists_flag[NCPU];


/*
 * Multiprocessor initialization.
 *
 * Allocate and initialize the cpu structure, startup and idle threads
 * for the specified CPU.
 */
static void
mp_startup_init(cpun)
	register int cpun;
{
	struct cpu *cp;
	kthread_id_t tp;
	caddr_t	sp;
	unsigned addr;
	proc_t *procp;
	extern void idle();
	extern u_int runrun_mask;
	char buf[100];
	struct srmmu *srmmu;
	extern pri_t maxclsyspri;
#ifdef	BCOPY_BUF
	extern int bcopy_buf;
#endif

	ASSERT(cpun < NCPU && cpu[cpun] == NULL);

	/*
	 * Obtain pointer to the appropriate cpu structure.
	 */
	cp = &cpus[cpun];
	procp = curthread->t_procp;

	/*
	 * Allocate and initialize the startup thread for this CPU.
	 * Interrupt and process switch stacks get allocated later
	 * when the CPU starts running.
	 */
	tp = thread_create(NULL, NULL, NULL, NULL, 0, procp,
	    TS_STOPPED, maxclsyspri);
	if (tp == NULL) {
		cmn_err(CE_PANIC,
	"mp_startup_init: Can't create startup thread for cpu: %d", cpun);
		/*NOTREACHED*/
	}

	/*
	 * Set state to TS_ONPROC since this thread will start running
	 * as soon as the CPU comes online.
	 *
	 * All the other fields of the thread structure are setup by
	 * thread_create().
	 */
	tp->t_state = TS_ONPROC;
	tp->t_preempt = 1;
	tp->t_affinity = 1 << cpun;
	tp->t_affinitycnt = 1;

	srmmu = (struct srmmu *)kas.a_hat->hat_data[0];
	srmmu->srmmu_cpusran |= 1 << cpun;
	tp->t_cpu = cp;

	/*
	 * Setup thread to start in mp_startup.
	 */
	sp = tp->t_stk;
	tp->t_pc = (u_int)mp_startup - 8;
	tp->t_sp = (u_int)((struct rwindow *)sp - 1);

	cpu[cpun] = cp;		/* setup pointer to cpu struct */
	cp->cpu_id = cpun;
	cp->cpu_thread = tp;
	cp->cpu_lwp = NULL;
	cp->cpu_dispthread = tp;
#ifdef TRACE
	cp->cpu_trace.event_map = null_event_map;
#endif /* TRACE */

	/*
	 * Now, initialize per-CPU idle thread for this CPU.
	 *
	 * XXX - Is PAGESIZE good enough for the idle thread stack?
	 */
	tp = thread_create(NULL, NBPG, idle, NULL, 0, procp, TS_STOPPED, -1);
	if (tp == NULL) {
		cmn_err(CE_PANIC,
		"mp_startup_init: Can't create idle thread for cpu: %d", cpun);
		/*NOTREACHED*/
	}
	cp->cpu_idle_thread = tp;
	tp->t_preempt = 1;
	tp->t_affinity = 1 << cpun;
	tp->t_affinitycnt = 1;
	tp->t_cpu = cp;
	runrun_mask |= tp->t_affinity;

	cp->cpu_m.in_prom = 0;

#ifdef	BCOPY_BUF
	cp->cpu_m.bcopy_res = bcopy_buf ? 0 : -1;
#endif

	/*
	 * Initialize per-CPU statistics locks.
	 */
	sprintf(buf, "cpu %d statistics lock", cpun);
	mutex_init(&cp->cpu_stat.cpu_stat_lock, buf,
	    MUTEX_DEFAULT, DEFAULT_WT);
}

int snooping = 0;

void
start_other_cpus()
{
	unsigned nodeid;
	unsigned who;
	int cpuid;
	int mp_setfunc_done = 0;

	extern int procset;
	extern int cpu_startup();
	extern int cpu_startup_vac();
	extern int calls;

	cmn_err(CE_CONT, "!cpu 0 initialization complete - online\n");
	if (!use_mp) {
		cmn_err(CE_CONT, "?***** Not in MP mode\n");
		return;
	}

	xc_init();		/* initialize processor crosscalls */
	cpuid = getprocessorid();

	if (snooping)
		start_snooping(CPU->cpu_id);

	nodeid = prom_nextnode(0); /* root node */
	calls = 0;
	for (nodeid = prom_childnode(nodeid); (nodeid != 0) && (nodeid != -1);
	    nodeid = prom_nextnode(nodeid)) {
		if ((prom_getproplen(nodeid, "mid") == sizeof (who)) &&
		    (prom_getprop(nodeid, "mid", &who) != -1)) {
			struct {
				unsigned hi, lo, sz;
			} reg;

			who = MID2CPU(who);
			cpu_nodeid[who] = nodeid;
#define	PROM_MAILBOX
#ifdef	PROM_MAILBOX
			if ((prom_getproplen(nodeid, "mailbox") ==
			    sizeof (reg)) &&
			    (prom_getprop(nodeid, "mailbox", &reg) != -1)) {
				prom_mailbox[who] =
				    (caddr_t)map_regs((caddr_t)reg.lo,
					reg.sz, (int)reg.hi);
			}
#endif	PROM_MAILBOX

			if (who != cpuid) {
				if ((mp_cpus & (1 << who)) == 0)
					continue;	/* skip this CPU */

				/*
				 * Indicate that for the sun4m architecture
				 * that cache flushes require x-calls.  Note
				 * that x-calls are initiated from code
				 * which may be shared by machines that may
				 * not require x-calls.
				 */
				if (!mp_setfunc_done) {
					mp_setfunc();
					mp_setfunc_done = 1;
					flushes_require_xcalls = 1;
				}

				reg.hi = 0;
				reg.lo = va_to_pa((u_int)contexts);
				reg.sz = 0;
				mp_startup_init(who);
				/*
				 * It is important to flush the VAC each
				 * time before starting up a CPU, since
				 * the CPUs that will be started do not
				 * have their caches on yet, and in
				 * copy-back (write-back) mode they will
				 * not see data just written.  This has
				 * lead to a variety of bizzare failures.
				 */
				if (vac) {
					vac_flushall();
					(void) prom_startcpu(nodeid, &reg, 0,
					    (caddr_t)cpu_startup_vac);
				}
				else
					(void) prom_startcpu(nodeid, &reg, 0,
					    (caddr_t)cpu_startup);

				procset |= 1<< who;
			}
		}
	}

	/*
	 * We (CPU0) are currently in write-through mode.
	 * Now we need to switch to copy-back mode if appropriate.
	 */
	if ((cache & CACHE_VAC) && vac_copyback) {
		vac_init();
		turn_cache_on(getprocessorid());
	}

	/*
	 * Dalay for 1 second, which should be long enough for all
	 * the CPUs started above to have initialized their caches.
	 * Then, set cpus_go_ahead so all other CPUs can continue
	 * only after all CPUs have initialized their caches.
	 * After setting cpus_go_ahead, flush the cache to make
	 * sure all other CPUs spinning on it see it set.
	 * It might seem more efficient to have us spin here waiting
	 * for all CPUs to set their cpu_exists_flag, but doing this
	 * will cause cache problems, while the other CPUs are trying
	 * to start up.
	 */
	DELAY(0x100000);
	cpus_go_ahead = 1;
	DELAY(0x100000);
	if (vac)
		vac_flushall();

	/*
	 * Now check to make sure each CPU that was started, actually
	 * started up, and if not update procset and print out a
	 * warning.
	 */
	for (who = 1; who <= 4; who++) {
		if ((cpu_exists_flag[who] == 0) &&
		    ((procset & (1 << who)) != 0)) {
			procset &= ~(1 << who);
			cmn_err(CE_WARN, "cpu%d failed to startup\n", who);
		}
	}
}

void
cpu_exists()
{
	int cpuid = getprocessorid();

	swapl(1, &cpu_exists_flag[cpuid]);
}

/*
 * Startup function for 'other' CPUs (besides 0).
 * Resumed from cpu_startup.
 */
static void
mp_startup(void)
{
	struct cpu *cp = CPU;
	extern void init_intr_threads();	/* in machdep.c */

	ncpus++;

	init_intr_threads(cp);
	cp->cpu_flags |= CPU_RUNNING | CPU_READY |
	    CPU_ENABLE | CPU_EXISTS;		/* ready */

	(void) spl0();			/* enable interrupts */

	/*
	 * Because mp_startup() gets fired off after init() starts, we
	 * can't use the '?' trick to do 'boot -v' printing - so we
	 * always direct the 'cpu .. online' messages to the log.
	 */
	cmn_err(CE_CONT, "!cpu %d initialization complete - online\n",
	    cp->cpu_id);

	if (snooping)
		start_snooping(CPU->cpu_id);

	/*
	 * Now we are done with the startup thread, so free it up.
	 */
	thread_exit();
	cmn_err(CE_PANIC, "mp_startup: cannot return");
	/*NOTREACHED*/
}

/*
 * quiesce CPU (self) via cross-call.
 * While quiesced, the CPU doesn't run any threads (except interrupts).
 */
int
cpu_stop()
{
	CPU->cpu_flags |= CPU_QUIESCED;
}

/*
 * Un-quiesce CPU (self) via cross-call.
 */
static int
cpu_start()
{
	CPU->cpu_flags &= ~CPU_QUIESCED;
}

/*
 * Start CPU on user request.
 */
int
mp_cpu_start(cpun)
	u_int cpun;
{
	int	error = 0;
	struct cpu *cp;
	extern int cpu_start();

	ASSERT(cpun < NCPU);

	cp = cpu[cpun];
	if (cp == NULL || !(cp->cpu_flags & CPU_READY))
		error = EINVAL;	/* must start new CPU by hand */
	else if (cp == CPU)
		error = cpu_start();
	else {
		(void) xc_sync(0, 0, 0, X_CALL_HIPRI,
		    (cpuset_t)CPUSET(cpun), cpu_start);
		error = cpu[cpun]->cpu_m.xc_retval[X_CALL_HIPRI];
	}
	/*
	 * FIXME: How can we return an error, when this is run
	 * via cross call.
	 */
	return (error);
}

/*
 * Stop CPU on user request.
 */
int
mp_cpu_stop(cpun)
	u_int cpun;
{
	int	error = 0;
	struct cpu *cp;
	extern int cpu_stop();

	ASSERT(cpun < NCPU);

	cp = cpu[cpun];
#ifdef XXX
	if (cpun == 0)
		error = EINVAL; 	/* Cannot stop first CPU on 4/E */
#endif
	if (cp == NULL || !(cp->cpu_flags & CPU_READY))
		error = EINVAL;		/* not running yet */
	else if (cp == CPU)
		error = cpu_stop();
	else {
		(void) xc_sync(0, 0, 0, X_CALL_HIPRI,
		    (cpuset_t)CPUSET(cpun), cpu_stop);
		error = cpu[cpun]->cpu_m.xc_retval[X_CALL_HIPRI];
	}
	/*
	 * FIXME: How can we return an error, when this is run
	 * via cross call.
	 */
	return (error);
}

#ifdef	PROM_MAILBOX

/*
 * XXX	There must be a better way to do this. It's only used for
 *	mapping in the mailbox registers in start_other_cpus();
 *	This is NOT a driver interface!
 */

#include <sys/vm.h>
#include <sys/mman.h>

/*
 * Given a physical address, a bus type, and a size, return a virtual
 * address that maps the registers.
 * Returns NULL on any error.
 * NOTE: for Sun-4M, the allowable values for "space" are 0..15
 * specifying the upper four bits of the 36-bit physical address,
 * or SPO_VIRTUAL. Other values will result in an error.
 */
static caddr_t
map_regs(caddr_t addr, u_int size, int space)
{
	register caddr_t reg = NULL;
	u_int pageval;
	int s;
	int offset = (int)addr & PGOFSET;
	long a = 0;
	int extent;

/*
 * XXX	This will go away with the boot stick, so bear with it for now.
 * XXX	The boot stick is here .. so why is this still here?
 */
#define	SPO_VIRTUAL	(-1)

	if (space == SPO_VIRTUAL)
		return (addr);
	else if (space < 16)
		pageval = btop((u_int)addr) + (btop(space<<28)<<4);
	else
		return (0);

	extent = btoc(size + offset);
	if (extent == 0)
		extent = 1;
	a = rmalloc(kernelmap, (size_t)extent);
	if (a == 0)
		panic("out of kernelmap for devices");
	reg = (caddr_t)((int)kmxtob(a) | offset);
	segkmem_mapin(&kvseg, (caddr_t)((int)reg&PAGEMASK),
		(u_int)mmu_ptob(extent), PROT_READ | PROT_WRITE,
		pageval, 0);
	return (reg);
}
#endif	/* PROM_MAILBOX */

#endif	/* MP */
