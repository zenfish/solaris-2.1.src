/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)cpu_driver.c	1.75	92/10/01 SMI"

#include <sys/machtypes.h>	/* >>> machlock.h bug <<< */
#include <sys/class.h>		/* classfuncs_t */
#include <sys/cmn_err.h>	/* CE_PANIC, CE_WARN, cmn_err */
#include <sys/cpuvar.h>		/* struct cpu, CPU, ncpus */
#include <sys/debug.h>		/* ASSERT */
#include <sys/xdb_inline.h>	/* xdb_cpu_unit */
#include <sys/errno.h>		/* EINVAL */
#include <sys/kmem.h>		/* kmem_zalloc, KM_SLEEP */
#include <sys/machparam.h>	/* NCPU */
#include <sys/obpdefs.h>	/* dnode_t, romp */
#include <sys/mmu.h>
#include <sys/param.h>		/* NULL */
#include <sys/proc.h>		/* struct proc */
#include <sys/reg.h>		/* struct rwindow */
#include <sys/stack.h>		/* MINFRAME */
#include <sys/t_lock.h>		/* ncpus */
#include <sys/thread.h>		/* struct thread */
#include <sys/types.h>		/* caddr_t, u_int */
#include <sys/vtrace.h>		/* null_event_map */
#include <vm/as.h>		/* struct as (implied) */
#include <vm/hat.h>		/* struct hat (implied) */
#include <vm/hat_srmmu.h>	/* contexts, struct srmmu */

#include <sys/disp.h>		/* swtch */
#include <sys/varargs.h>	/* va_list */

#include <sys/conf.h>
#include <sys/devops.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>	/* struct regspec, DEVI */

typedef struct {
	dev_info_t *dip;	/* OBP device tree name */
	int device_id;		/* hardware address */
	caddr_t mbox_reg;	/* OBP V3 mailbox protocol */
	int lbolt;		/* for deadman switch code */
} auxcpu_t;

/*
 * startup code must initialize:
 *	cpu0.cpu_id = index of cpu that kernel booted upon;
 *	cpu[cpu0.cpu_id] = &cpu0;
 *
 * ISSUE: should we hide auxcpu_t inside/after struct cpu?
 */
struct cpu cpu0;			/* gotta have one to start */
struct cpu *cpu[NCPU];			/* per-cpu generic data */
static auxcpu_t *auxcpu[NCPU];		/* per-cpu private data */

#ifdef	MP

/*
 * random function prototypes?
 */
extern void cpu_startup();
extern void idle();
extern void init_intr_threads(struct cpu *);
extern int spl0();

/*
 * disable "start_other_cpus",
 * ie. 0 => single cpu only
 */
int use_mp = 1;


/*
 * debugging output
 */
int cpu_debug = 0;
#define	CPU_PRINTF if (cpu_debug) printf


/*
 * prom_if function prototypes?
 */
extern void prom_enter_mon(void);
extern void prom_exit_to_mon(void);
extern int prom_startcpu(dnode_t node, struct regspec *context,
			int whichcontext, caddr_t pc);
extern int prom_idlecpu(dnode_t node);
extern int prom_resumecpu(dnode_t node);

/*
 * Processor initialization
 *
 * OBP turns control over to cpu_startup with:
 *	xx. Supervisor Mode
 *	xx. Traps Enabled/Disabled?
 *	xx. MMU turned on
 *	xx. context table set to requested value
 * cpu_startup adds:
 *	xx. %tbr -> scb
 *	xx. THREAD_REG(%g7) valid
 *	xx. Traps Enabled
 *	xx. PIL = MAX
 *	xx. ret pc & fp of parent window valid
 */

extern void srmmu_ctxtab_to_dev_reg(struct regspec *context);

static void
init_cpu(struct cpu *cpu)
{
	int cpu_id = cpu->cpu_id;
	auxcpu_t *aux = auxcpu[cpu_id];
	dev_info_t *dip = aux->dip;
	dnode_t nodeid = ddi_get_nodeid(dip);
	int whichcontext = 0;
	caddr_t pc = (caddr_t)cpu_startup;
	struct regspec context;
	int rc;

	srmmu_ctxtab_to_dev_reg(&context);
	rc = prom_startcpu(nodeid, &context, whichcontext, pc);
	if (rc != 0) {
		cmn_err(CE_CONT, "ERROR: prom_startcpu(cpu%d)=0x%x\n"
			"\tnode=0x%x, context=0x%x, whichcontext=%d, pc=0x%x\n",
			cpu_id, rc, nodeid, &context, whichcontext, pc);
	}
}

static int cpu_deferstart = 0;

/*
 * Startup function for an 'other' processor (besides OBP-Master).
 */
static void
mp_startup()
{
	struct cpu *self = CPU;
	int cpu_id = self->cpu_id;

	set_cpu_revision();

	self->cpu_flags |= CPU_RUNNING | CPU_READY | CPU_ENABLE | CPU_EXISTS;
	(void) spl0();	/* enable interrupts */
	CPU_PRINTF("cpu%d activated\n", cpu_id);
	check_options(0);

	if (cpu_deferstart != 0) {
		self->cpu_flags |= CPU_QUIESCED;
		cmn_err(CE_CONT, "cpu%d: going quiescent\n", cpu_id);
	}

	thread_exit();
	cmn_err(CE_PANIC, "mp_startup: may not complete");
	/*NOTREACHED*/
}

/*
 * fresh_thread - panic if none available
 */
static kthread_id_t
fresh_thread(void (*func)(), int stksize, int pri)
{
	kthread_id_t me = curthread;
	proc_t *pp = me->t_procp;
	kthread_id_t tp = thread_create(NULL, stksize, func, NULL, 0,
		pp, TS_STOPPED, pri);

	if (tp == NULL) {
		cmn_err(CE_PANIC, "fresh_thread: can't allocate new thread");
		/*NOTREACHED*/
	}

	return (tp);
}

extern pri_t maxclsyspri;

static kthread_id_t
cpu_startup_init(struct cpu *cpu)
{
	int cpu_id = cpu->cpu_id;
	kthread_id_t tp = fresh_thread(mp_startup, NULL, maxclsyspri);
	int sp = (int)tp->t_stk;

	tp->t_affinity = CPUSET(cpu_id);
	tp->t_affinitycnt = 1;
	tp->t_cpu = cpu;
	tp->t_state = TS_ONPROC;
	/* tp->t_sp = (u_int)((struct rwindow *)sp - 1); */
	/* tp->t_pc = (u_int)(mp_startup - 8; */
	return (tp);
}

static kthread_id_t
cpu_idle_init(struct cpu *cpu)
{
	int cpu_id = cpu->cpu_id;
	kthread_id_t tp = fresh_thread(idle, NBPG, -1);

	tp->t_affinity = CPUSET(cpu_id);
	tp->t_affinitycnt = 1;
	return (tp);
}

static void
cpu_init_unit(struct cpu *cpu)
{
	struct cpu *self = CPU;		/* can't use this until now?! */

	if (cpu != self) {
		cpu->cpu_lwp = NULL;
		cpu->cpu_idle_thread = cpu_idle_init(cpu);
		cpu->cpu_thread = cpu_startup_init(cpu);
		cpu->cpu_dispthread = cpu->cpu_thread;
		/* cpu->cpu_m.in_prom = 0; */
#ifdef TRACE
		cpu->cpu_trace.event_map = null_event_map;
#endif /* TRACE */

		init_intr_threads(cpu);
		/* init_cpu(cpu); */
	}
	/*
	 * interrupt and process switch stacks allocated later.
	 */
}

extern u_int runrun_mask;

/*
 * start_other_cpus is only called once - at boot time
 */
void
start_other_cpus()
{
	struct cpu *self = CPU;
	int unit;

	cmn_err(CE_CONT, "?OBP-Master initialization complete - online\n");
	cmn_err(CE_CONT, "?number of CPUs: %d\n", (use_mp == 0) ? 1 : ncpus);

	if (use_mp == 0) {
		return;
	}

	ASSERT(self == &cpu0);
	/*
	 * initialization for all but OBP-Master.
	 */
	for (unit = 0; unit < NCPU; unit++) {
		struct cpu *cp = cpu[unit];

		if (cp == 0) {
			continue;	/* doesn't exist */
		}

		if ((cp == self) || !(cp->cpu_flags & CPU_EXISTS)) {
			continue;
		}

		init_cpu(cp);
		CPUSET_ADD(runrun_mask, unit);
	}
}


/*
 * set_last_idle_cpu
 * called first thing within idle - ???
 */
void
set_last_idle_cpu()
{
	struct cpu *self = CPU;	/* huh, can't we migrate? */
}


/*
 * cpu_start/cpu_stop - (un)quiesce self
 * quiesced => CPU doesn't run threads (except interrupts).
 */
static int
cpu_start()
{
	struct cpu *self = CPU;	/* huh, can't we migrate? */
	self->cpu_flags &= ~CPU_QUIESCED;
	return (0);
}

static int
cpu_stop()
{
	struct cpu *self = CPU;	/* huh, can't we migrate? */
	self->cpu_flags |= CPU_QUIESCED;
	return (0);
}

/*
 * remote_cpu_start/remote_cpu_stop - poke the other guy
 */
static int
remote_cpu_start(struct cpu *cpu)
{
	int error = 0;
	cpu->cpu_flags &= ~CPU_QUIESCED;
	poke_cpu(cpu->cpu_id);
	return (error);
}

static int
remote_cpu_stop(struct cpu *cpu)
{
	int error = 0;
	cpu->cpu_flags |= CPU_QUIESCED;
	poke_cpu(cpu->cpu_id);
	return (error);
}

/*
 * Start CPU on user request.
 */
int
mp_cpu_start(u_int unit)
{
	struct cpu *self = CPU;	/* huh, can't we migrate? */
	int error = 0;
	struct cpu *cp;

	ASSERT(unit < NCPU);

	cp = cpu[unit];

	if (cp == NULL) {
		error = EINVAL;
	} else if (!(cp->cpu_flags & CPU_READY)) {
		error = EINVAL;
	} else if (cp == self) {
		error = cpu_start();
	} else {
		error = remote_cpu_start(cp);
	}

	return (error);
}

/*
 * Stop CPU on user request.
 */
int
mp_cpu_stop(u_int unit)
{
	struct cpu *self = CPU;	/* huh, can't we migrate? */
	int error = 0;
	struct cpu *cp;

	ASSERT(unit < NCPU);

	cp = cpu[unit];

	if (cp == NULL) {
		error = EINVAL;
	} else if (!(cp->cpu_flags & CPU_READY)) {
		error = EINVAL;
	} else if (cp == self) {
		error = cpu_stop();
	} else {
		error = remote_cpu_stop(cp);
	}

	return (error);
}

/* FIXME: common/sys/cpuvar.h */

/*ARGSUSED*/
int
call_cpu(int unit, int (*func)(), int arg)
{
	return (0);
}

extern void xmit_cpu_intr(u_int cpu_id, u_int pri);

void
poke_cpu(int cpu_id)
{
	u_int pri = 14;
	xmit_cpu_intr(cpu_id, pri);
}

static void
drive_cpu_into_prom_idle(struct cpu *target)
{
	int cpu_id = target->cpu_id;
	auxcpu_t *aux = auxcpu[cpu_id];
	dev_info_t *dip = aux->dip;
	dnode_t nodeid = ddi_get_nodeid(dip);

	cmn_err(CE_CONT, "Idling cpu%d...", cpu_id);
	prom_idlecpu(nodeid);
	cmn_err(CE_CONT, "done.\n");
}

static void
grab_cpu_from_prom_idle(struct cpu *target)
{
	int cpu_id = target->cpu_id;
	auxcpu_t *aux = auxcpu[cpu_id];
	dev_info_t *dip = aux->dip;
	dnode_t nodeid = ddi_get_nodeid(dip);

	cmn_err(CE_CONT, "Resuming cpu%d...", cpu_id);
	prom_resumecpu(nodeid);
	cmn_err(CE_CONT, "done.\n");
}


typedef	int (*cpu_func_t)(struct cpu *cpu, caddr_t client_data);

int
apply_to_cpus(cpu_func_t fcn, caddr_t client_data)
{
	int unit;

	for (unit = 0; unit < NCPU; unit++) {
		struct cpu *this = cpu[unit];

		if ((this != NULL) && (this->cpu_flags & CPU_EXISTS)) {
			int error = fcn(this, client_data);
			if (error != 0) {
				return (error);
			}
		};
	}
	return (0);
}

/* ARGSUSED */
static int
idle_somebody(struct cpu *cpu, caddr_t client_data)
{
	struct cpu *self = CPU;
	int error;

	if (cpu == self) {
		error = cpu_stop();
	} else {
		error = remote_cpu_stop(cpu);
	}

	return (error);
}

/* ARGSUSED */
static int
resume_somebody(struct cpu *cpu, caddr_t client_data)
{
	struct cpu *self = CPU;
	int error;

	if (cpu == self) {
		error = cpu_start();
	} else {
		error = remote_cpu_start(cpu);
	}

	return (error);
}

/*
 * routines to deal with debugging & panic
 * idle_other_cpus - called by debug_enter, dual=resume_other_cpus
 */
void
idle_other_cpus(void)
{
	int error = apply_to_cpus(idle_somebody, 0);
}

void
resume_other_cpus(void)
{
	int error = apply_to_cpus(resume_somebody, 0);
}

/*
 * stop_other_cpus - called by panic & halt
 */
void
stop_other_cpus(void)
{
	int error = apply_to_cpus(idle_somebody, 0);
}

extern void flush_windows(void);
extern void debug_enter(char *msg);
int deadman_enabled = 0;

/*
 * This function is called to make sure the clock (lbolt) is still running.
 * If it isn't, we are probably deadlocked somewhere so enter the debugger.
 */
void
deadman(void)
{
	struct cpu *cpu = CPU;
	int cpu_id = cpu->cpu_id;
	auxcpu_t *aux = auxcpu[cpu_id];

	/* Clear interrupt */

	if (deadman_enabled == 0) {
		return;
	}

	if (lbolt == aux->lbolt) {
		flush_windows();
		debug_enter("deadman?");	/* We're dead */
	}

	aux->lbolt = lbolt;
}

extern void cpu_intr(u_int);
extern void intr_bb_led_set(u_int);
static int mbox_lites = 1;
#define	DEBUG_LED(pattern)	{ if (mbox_lites) intr_bb_led_set(pattern); }

#define	OBP_ACTION_REQUESTED(obp_state)	(obp_state > OBP_MB_ACTIVE)

/*
 * level14_handler - field level14 events: profiling & OBP mailbox messages
 */
void
level14_handler(void)
{
	struct cpu *cp = CPU;
	u_int cpu_id = cp->cpu_id;
	auxcpu_t *aux = auxcpu[cpu_id];
	caddr_t mbox_reg = aux->mbox_reg;

	if (mbox_reg != NULL) {
		u_char obp_state = *mbox_reg;
		dev_info_t *dip = aux->dip;
		dnode_t self = ddi_get_nodeid(dip);

		if (OBP_ACTION_REQUESTED(obp_state)) {
			flush_windows();

			switch (obp_state) {
			case OBP_MB_EXIT_STOP: {
				DEBUG_LED(OBP_MB_EXIT_STOP);
				prom_stopcpu(self);
				DEBUG_LED(0x99);
				break;
				}
			case OBP_MB_ENTER_IDLE: {
				DEBUG_LED(OBP_MB_ENTER_IDLE);
				prom_idlecpu(self);
				DEBUG_LED(0x99);
				break;
				}
			case OBP_MB_BRKPT_IDLE: {
				DEBUG_LED(OBP_MB_BRKPT_IDLE);
				prom_idlecpu(self);
				DEBUG_LED(0x99);
				break;
				}
			case OBP_MB_WATCHDOG_STOP: {
				DEBUG_LED(OBP_MB_WATCHDOG_STOP);
				prom_stopcpu(self);
				DEBUG_LED(0x99);
				break;
				}
			default: {
				cmn_err(CE_PANIC, "level14_handler: "
					"OBP Mailbox error - request=0x%x\n",
					obp_state);
				}
			}

			return;		/* consumes one interrupt */
		}
	}

	/*
	 * any other level14 processing should go here,
	 * currently, for poke_cpu we do nothing but the rtt.
	 */
	cpu_intr(14);
}


/*
 * cb_ops
 */
extern int nulldev();
extern int nodev();
extern int nochpoll(dev_t dev, short events, int anyyet,
			short *reventsp, struct pollhead **phpp);

/*ARGSUSED*/
static int
cpu_getinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	int unit = 0;

	if (unit != 0) {
		cmn_err(CE_CONT, "cpu_getinfo: illegal unit(%d).\n", unit);
		return (NULL);
	}

	CPU_PRINTF("cpu_getinfo: unit= %d, dip= 0x%x\n",
		unit, (int)dip);
	return (0);
}

/*
 * property operation routine. return the number of blocks for the partition
 * in question or forward the request to the propery facilities.
 */
static int
cpu_prop_op(dev_t dev, dev_info_t *dip, ddi_prop_op_t prop_op, int mod_flags,
	char *name, caddr_t valuep, int *lengthp)
{
	int unit = 0;

	CPU_PRINTF("cpu_prop_op: name= <%s>, prop_op= 0x%x\n",
		name, prop_op);

	if (unit != 0) {
		cmn_err(CE_CONT, "cpu_prop_op: illegal unit(%d).\n", unit);
		return (DDI_PROP_NOT_FOUND);
	}

	/*
	 * not mine pass it on.
	 */
	return (ddi_prop_op(dev, dip, prop_op, mod_flags, name,
		valuep, lengthp));

}

struct cb_ops cpu_cb_ops = {
	nodev,			/* open */
	nulldev,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	nodev,			/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* chpoll */
	cpu_prop_op,		/* prop_op */
	0,			/* str */
	D_NEW			/* flag */
};

/*
 * OBP device node properties
 */
extern int prom_getprop(dnode_t nodeid, caddr_t name, caddr_t value);
extern int prom_getproplen(dnode_t nodeid, caddr_t name);

typedef struct {
	caddr_t vaddr;
	u_int bytes;
} vaddrspec_t;

static caddr_t
cpu_mailbox(int nodeid)
{
	char *mailbox = "mailbox-virtual";
	vaddrspec_t mbox_reg;
	u_int bytes = prom_getproplen(nodeid, mailbox);

	if (bytes != sizeof (vaddrspec_t)) {
		cmn_err(CE_CONT, "?cpu_mailbox: bad proplen=%d?\n", bytes);
		return (0);
	}

	if (prom_getprop(nodeid, mailbox, (caddr_t)&mbox_reg) == -1) {
		cmn_err(CE_CONT, "?cpu_mailbox: broken getprop?\n");
		return (0);
	}

	return (mbox_reg.vaddr);
}

static int
cpu_device_id(int nodeid)
{
	char *psdeviceid = "device-id";
	int device_id;

	if (prom_getproplen(nodeid, psdeviceid) != sizeof (int))
		return (-1);
	if (prom_getprop(nodeid, psdeviceid, (caddr_t)&device_id) == -1)
		return (-1);

	return (device_id);
}

/*
 * dev_ops
 */
static int
cpu_identify(dev_info_t *dip)
{
	char *name = ddi_get_name(dip);
	int rv = DDI_NOT_IDENTIFIED;

	CPU_PRINTF("cpu_identify: <%s> - ", name);

	if (strcmp(name, "modi4v0m") == 0) {
		rv = DDI_IDENTIFIED;
	}

	if ((strcmp(name, "TI,TMS390Z50") == 0) ||
	    (strcmp(name, "TI,TMS390Z55") == 0)) {
		rv = DDI_IDENTIFIED;
	}

	if (strcmp(name, "cpu") == 0) {
		rv = DDI_IDENTIFIED;
	}

	CPU_PRINTF((rv == DDI_IDENTIFIED) ?
		"DDI_IDENTIFIED\n" : "DDI_NOT_IDENTIFIED\n");

#if	0
	/*
	 * sanity check, if this fails, attach will also fail
	 */
	if (rv == DDI_IDENTIFIED) {
		dev_info_t *parent = ddi_get_parent(dip);
		int nodeid = ddi_get_nodeid(dip);
		int pnid = ddi_get_nodeid(parent);
		int device_id = cpu_device_id(pnid);

		if (device_id == -1) {	/* check for funny tree */
			int try = cpu_device_id(nodeid);
			if (try != -1) {
				cmn_err(CE_CONT, "cpu_identify: ");
				cmn_err(CE_WARN, "strange tree shape\n");
				device_id = try;
			}
		}

		if (device_id == -1) {
			/* huh? how'd you do that? */
			rv = DDI_NOT_IDENTIFIED;
			cmn_err(CE_CONT, "cpu_identify: ");
			cmn_err(CE_WARN, "no device_id property (0x%x)\n",
				pnid);
		}
	}
#endif	/* 0 */

	return (rv);
}

typedef struct cpu cpu_struct_t;
#define	ZALLOC_SLEEP(type)	\
	(type *)kmem_zalloc(sizeof (type), KM_SLEEP)

static int
cpu_attach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{
	dev_info_t *parent = ddi_get_parent(dip);
	int nodeid = ddi_get_nodeid(dip);
	int pnid = ddi_get_nodeid(parent);
	int device_id = cpu_device_id(pnid);
	caddr_t mbox_reg = cpu_mailbox(nodeid);
	int cpu_id = xdb_cpu_unit(device_id);
	struct cpu *cp;
	auxcpu_t *aux;

	CPU_PRINTF("cpu_attach: dip= 0x%x, device-id= 0x%x, mbox= 0x%x\n",
		(int)dip, device_id, (int)mbox_reg);

	if (device_id == -1) {	/* check for funny tree */
		int try = cpu_device_id(nodeid);
		if (try != -1) {
			cmn_err(CE_CONT, "cpu_attach: ");
			cmn_err(CE_WARN, "strange tree shape\n");
			device_id = try;
			cpu_id = xdb_cpu_unit(device_id);
		}
	}

	if (device_id == -1) {
		/* huh? how'd you do that? */
		cmn_err(CE_CONT, "cpu_attach: ");
		cmn_err(CE_PANIC, "no device_id property (0x%x)\n", pnid);
	}

	cp = (cpu_id == cpu0.cpu_id) ? &cpu0 : ZALLOC_SLEEP(cpu_struct_t);
	cp->cpu_id = (u_char)cpu_id;	/* we *know* this is one byte! */
	cp->cpu_flags |= CPU_EXISTS;

	aux = ZALLOC_SLEEP(auxcpu_t);
	auxcpu[cpu_id] = aux;
	aux->dip = dip;
	aux->device_id = device_id;
	aux->mbox_reg = mbox_reg;

	if (cpu_id != cpu0.cpu_id) {
		ncpus++;			/* should be locked?! */
	}

	cpu_init_unit(cp);		/* start_other_cpus? */
	cpu[cpu_id] = cp;		/* setup pointer to cpu struct. */
	ddi_report_dev(dip);
	return (0);
}

struct dev_ops cpu_ops = {
	DEVO_REV,		/* rev */
	0,			/* refcnt */
	cpu_getinfo,		/* getinfo */
	cpu_identify,		/* identify */
	nulldev,		/* probe */
	cpu_attach,		/* attach */
	nulldev,		/* detach */
	nulldev,		/* reset */
	&cpu_cb_ops,		/* driver operations */
	(struct bus_ops *)0,	/* bus operations */
};

#endif	MP
