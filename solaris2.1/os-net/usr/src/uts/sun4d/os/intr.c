/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)intr.c	1.56	92/09/26 SMI"

#include <sys/types.h>
#include <sys/thread.h>
#include <sys/cpuvar.h>
#include <vm/seg_kp.h>
#include <sys/asm_linkage.h>
#include <sys/var.h>
#include <sys/param.h>
#include <sys/proc.h>
#include <sys/sysmacros.h>
#include <sys/avintr.h>
#include <sys/t_lock.h>

#ifdef	DEBUG

extern kmutex_t schedlock;
extern kthread_id_t sli_owner;
extern void intr_bb_led_set(u_int);

static int sli_count = 0;
static kthread_id_t last_owner = 0;
static int vrfy_sched = 0;

void
vrfy_sched_unlock()
{
	if (vrfy_sched == 0) return;
	sli_count--;
	if (sli_count != 0) {
		printf("vrfy_sched_unlock: bogus sli_count!\n");
		for (;;) { }
	}

	last_owner = 0;
	intr_bb_led_set(0xfd);
}

void
vrfy_sched_lock_fast()
{
	if (vrfy_sched == 0) return;
	sli_count++;
	if (sli_count != 1) {
		printf("vrfy_sched_lock_fast: bogus sli_count!\n");
		for (;;) { }
	}

	last_owner = curthread;
	intr_bb_led_set(0x55);
}

void
vrfy_sched_lock_slow(caddr_t lock)
{
	if (vrfy_sched == 0) return;
	if (lock != (caddr_t)&schedlock.m_spin.m_spinlock) {
		return;
	}

	vrfy_sched_lock_fast();
}

void
vrfy_sched_trylock(caddr_t lock)
{
	if (vrfy_sched == 0) return;
	if (lock != (caddr_t)&schedlock.m_spin.m_spinlock) {
		return;
	}

	if (last_owner == curthread) {
		printf("vrfy_sched_trylock: sli_owner == ME!\n");
		intr_bb_led_set(0x0f);
		for (;;) { }
	}
}

#endif	/* DEBUG */

int int_count[16] = { 0, };	/* used by _interrupt in locore.s */

/*
 * BW Interrupt Table - Misc Interrupt assignment (bit masks)
 */
#define	INTTABLE_PROFILE	(1 << 0)
#define	INTTABLE_TICK		(1 << 1)

char *misc_bits = "\20\6XPT\5BOTH\4UCE\3CE\2TICK\1PROF";

extern u_int intr_get_table(u_int level);
extern void intr_clear_table(u_int level, u_int mask);
extern u_int intr_get_mask(void);
extern void intr_set_mask(u_int);

/*
 * Send a directed interrupt of specified level to a cpu.
 */
void
send_dirint(int cpu_id, int level)
{
	panic("send_dirint not fixed yet!\n");
}

/*
 * Clear a directed interrupt of specified level on a cpu.
 */
static void
clr_dirint(int cpu_id, int level)
{
	panic("clr_dirint not fixed yet!\n");
}

/*
 * Set Interrupt Target Register to the specified target.
 */
static void
set_itr(int cpu_id)
{
	panic("set_itr not fixed yet!\n");
}

static int no_robin = 1;
static u_char itr_owner;

#define	IGR_TARGET(cpu_id)	((0xff << 23) + (cpu_id << 3))

/*
 * set_interrupt_target - redirect (all?) interrupts to a cpu
 */
static void
set_interrupt_target(u_char cpu_id)
{
	if (cpu_id != itr_owner) {
		extern void intr_igr_set(u_int);
		u_int code = IGR_TARGET(cpu_id);	/* MAGIC! */
		intr_igr_set(code);
	}
}

/*
 * new_interrupt_target - round robin if everyone is busy
 */
static void
new_interrupt_target()
{
	extern int last_idle_cpu;
	u_char cpu_id = CPU->cpu_id;
	int target = last_idle_cpu;
	int maybe;

	if ((ncpus == 1) || (no_robin == 1)) {
		return;
	}

	if (last_idle_cpu != cpu_id) {
		set_interrupt_target(last_idle_cpu);
		return;
	}

	for (maybe = cpu_id; maybe < NCPU; maybe++) {
		int robin = (maybe < NCPU) ? maybe : maybe - NCPU;
		struct cpu *cp = cpu[robin];

		if ((cp != 0) && (cp->cpu_flags & CPU_EXISTS)) {
			set_interrupt_target(robin);
			return;
		}
	}
}

/*
 * note_not_idle - some cpu is leaving idle()
 */
void
note_not_idle()
{
}

/*
 * BEWARE: Here begins a maze of twisty little passages, all different
 */

/*
 * non-ambiguous (cpu) interrupt source id's are:
 * [6..15], [32*sbus+14..15]
 */
#define	INTR_MESSAGE(broadcast, target, intsid, levels)	\
	(((broadcast	& 0x0001) << 31) +		\
	((target	& 0x00ff) << 23) +		\
	((intsid	& 0x00ff) << 15) +		\
	(levels		& 0x7fff))

#define	INTR_SOFTUID(level)	(6 + ((level >> 1) & 0x7))

#define	INTR_HIM(device_id, level)	\
	INTR_MESSAGE(0, device_id, INTR_SOFTUID(level), (1 << (level-1)))

extern void intr_igr_set();	/* intr_misc.s */

/*
 * WARNING - This still doesn't conform completely to the scheme
 * described in the sun4d architecture manual.
 */

static int sbi_debug = 0;
#define	SBI_PRINTF	if (sbi_debug) printf
static int nexi_debug = 0;
#define	NEXI_PRINTF	if (nexi_debug) printf

/*
 * sun4d manifest constants
 */
#define	MAX_OBIO	10
#define	MAX_SBUS	14
#define	SLOTS_PER_SBI	4

#define	SBI_DEVICE(unit)		((unit << 4) + 0x2)
#define	SBI_TAKE_MASK(LEVEL)		(0xf << (LEVEL * 4))
#define	SBI_HOTSLOTS(LEVEL)		(0x1 << (LEVEL * 4))
#define	SBI_TAKE_ALL			(0xffffffff)

typedef struct {
	int spurious;
} spur_count_t;

static struct autovec *sbus_table[MAX_SBUS];
static struct autovec *bbus_table[MAX_OBIO];
static struct autovec *soft_table;

static spur_count_t sbus_spurious[MAX_SBUS * 16];
static spur_count_t bbus_spurious[MAX_OBIO * 16];
static spur_count_t soft_spurious[16];
static spur_count_t table_spurious[16];

#define	BBUS_AUTOVEC(cpu_id)		(bbus_table[cpu_id >> 1])
#define	SBUS_AUTOVEC(bus)		(sbus_table[bus])

#define	SBUS_SPURIOUS(bus, pri)		(sbus_spurious + (bus << 4))
#define	TABLE_SPURIOUS(pri)		(table_spurious + pri)
#define	SOFT_SPURIOUS(pri)		(soft_spurious + pri)
#define	BBUS_SPURIOUS(cpu_id, pri)	(bbus_spurious + ((cpu_id >> 1) << 4))

/*
 * sbi_isr_init - initialize sbi, protecting against OBP & boot program
 */
static void
sbi_isr_init(u_int unit)
{
	u_int device_id = SBI_DEVICE(unit);
	u_int sbi_mask = SBI_TAKE_ALL;
	u_int taken = intr_sbi_take(sbi_mask, device_id);

	SBI_PRINTF("sbi_isr_init: intr_sbi_take - "
		"unit=%d, device_id=0x%x, sbi_mask=0x%x, taken=0x%x\n",
		unit, device_id, sbi_mask, taken);

	taken &= sbi_mask;

	if (taken != 0) {
		/* yes, printf - we want to always see this msg */
		printf("sbi_isr_init: cleaning up left over state "
			"unit=%d, pending=0x%d\n", unit, taken);
		intr_sbi_release(taken, device_id);
	} else {
		SBI_PRINTF("sbi_isr_init: unit=%d, no interrupts pending\n",
			unit);
	}
}

/*
 * nexus_note_sbus - field interrupts from an SBus
 */
int
nexus_note_sbus(u_int unit, struct autovec *handler)
{
	struct autovec *old = SBUS_AUTOVEC(unit);

	SBUS_AUTOVEC(unit) = handler;

	if (old != 0) {
		NEXI_PRINTF("nexus_note_sbus: unit=%d, handler=0x%x\n",
			unit, old);
		return (-1);
	}

	/*
	 * Note: at this point in time, OBP/boot may have left the devices
	 * in a funny state in that they don't behave well w.r.t. our hardware.
	 * In particular, we've got to clean up the SBI-ISR.
	 */
	sbi_isr_init(unit);
	return (0);
}

/*
 * nexus_note_bbus - field interrupts from a bootbus
 */
int
nexus_note_bbus(u_int cpu_id, struct autovec *handler)
{
	struct autovec *old = BBUS_AUTOVEC(cpu_id);

	BBUS_AUTOVEC(cpu_id) = handler;

	if (old != 0) {
		NEXI_PRINTF("nexus_note_bbus: cpu_id=%d, handler=0x%x\n",
			cpu_id, old);
		return (-1);
	}

	/* bbus_bbc_init(unit); ??? */
	return (0);
}

/*
 * nexus_note_soft - field (soft) interrupts
 */
int
nexus_note_soft(struct autovec *handler)
{
	struct autovec *old = soft_table;

	soft_table = handler;

	if (old != 0) {
		NEXI_PRINTF("nexus_note_soft: handler=0x%x\n", old);
		return (-1);
	}

	/* xxx_init(unit); ??? */
	return (0);
}


/*
 * sbus_request - service a single bus's request(s)
 */
static void
sbus_request(u_int pri, u_int unit)
{
	struct autovec *table = SBUS_AUTOVEC(unit);
	struct autovec *group = table + (pri * SLOTS_PER_SBI);
	struct autovec *av = group;	/* av++ rather than group[i] */
	u_int device_id = SBI_DEVICE(unit);
	u_int sbi_mask = SBI_TAKE_MASK(pri);
	u_int taken = intr_sbi_take(sbi_mask, device_id);
	u_int hot = SBI_HOTSLOTS(pri);
	int i;

	SBI_PRINTF("sbus_request: pri=%d, unit=%d\n", pri, unit);
	SBI_PRINTF("sbus_request: intr_sbi_take - "
		"device_id=0x%x, sbi_mask=0x%x, taken=0x%x\n",
		device_id, sbi_mask, taken);

	taken &= sbi_mask;

	if ((taken == 0) || (table == 0)) {
		SBUS_SPURIOUS(unit, pri)->spurious++;
		SBI_PRINTF("sbus_intr: unit=0x%x, pri=%d spurious?\n",
			unit, pri);
		return;
	}

	for (i = 0; i < SLOTS_PER_SBI; i++) {
		if ((taken & hot) != 0) {
			u_int (*av_vector)() = av->av_vector;
			caddr_t av_intarg = av->av_intarg;
			kmutex_t *av_mutex = av->av_mutex;
			u_int rc;

			SBI_PRINTF("sbus_request:"
				" hot = 0x%x, taken = 0x%x, av=0x%s\n",
				hot, taken, av);

			if (av_vector == 0) {
				SBUS_SPURIOUS(unit, pri)->spurious++;
				SBI_PRINTF("sbus_request: "
					"av_vector(%d, %d) == 0!\n",
					unit, pri);
			} else if (av_mutex == 0) {
				SBI_PRINTF("sbus_request: "
					"av_mutex(%d, %d) == 0!\n",
					unit, pri);
				rc = (*av_vector)(av_intarg);
			} else {
				mutex_enter(av_mutex);
				rc = (*av_vector)(av_intarg);
				mutex_exit(av_mutex);
			}

			/* av->av_intcnt++; */

			if (rc == 0) {
				SBUS_SPURIOUS(unit, pri)->spurious++;
				SBI_PRINTF("sbus_request: "
					"handler(%d, %d) rc == 0!\n",
					unit, pri);
			}


			/*
			 * responsible for "squelching" the interrupt
			 * source.
			 */
			intr_sbi_release(hot, device_id);
			SBI_PRINTF("sbus_request: intr_sbi_release - "
				"hot=0x%x, device_id=0x%x\n",
				hot, device_id);
		}

		hot <<= 1;
		av++;
	}
}

/*
 * sbus_intr - sbus-based devices
 */
void
sbus_intr(u_int pri)
{
	u_int busses_mask = intr_get_table(pri);
	int i;

	SBI_PRINTF("sbus_intr: intr_get_table - "
		"pri=%d, busses_mask=0x%x\n",
		pri, busses_mask);

	if (busses_mask == 0) {
		TABLE_SPURIOUS(pri)->spurious++;
		SBI_PRINTF("sbus_intr: no table bits (%d) - spurious?\n", pri);
		return;
	}

	intr_clear_table(pri, busses_mask);

	SBI_PRINTF("sbus_intr: intr_clear_table - "
		"pri=%d, busses_mask=0x%x\n",
		pri, busses_mask);

	for (i = 0; i < MAX_SBUS; i++) {
		if ((busses_mask & (1 << i)) != 0) {
			sbus_request(pri, i);
		}
	}
}

/*
 * slow_intr - slowbus devices {zs@12}
 */
void
slow_intr(u_int pri)
{
	u_char cpu_id = CPU->cpu_id;
	struct autovec *table = BBUS_AUTOVEC(cpu_id);

	ASSERT(pri < 16);

	if (table == 0) {
		BBUS_SPURIOUS(cpu_id, pri)->spurious++;
		SBI_PRINTF("slow_intr: cpu_id=0x%x, pri=%d spurious?\n",
			cpu_id, pri);
		return;
	} else {
		struct autovec *av = table + pri;
		u_int (*av_vector)() = av->av_vector;
		caddr_t av_intarg = av->av_intarg;
		kmutex_t *av_mutex = av->av_mutex;
		u_int rc;

		if (av_vector == 0) {
			BBUS_SPURIOUS(cpu_id, pri)->spurious++;
			SBI_PRINTF("slow_intr: av_vector(%d, %d) == 0!\n",
				cpu_id, pri);
		} else if (av_mutex == 0) {
			SBI_PRINTF("slow_intr: av_mutex(%d, %d) == 0!\n",
				cpu_id, pri);
			rc = (*av_vector)(av_intarg);
		} else {
			mutex_enter(av_mutex);
			rc = (*av_vector)(av_intarg);
			mutex_exit(av_mutex);
		}

		/* av->av_intcnt++; */

		if (rc == 0) {
			BBUS_SPURIOUS(cpu_id, pri)->spurious++;
			SBI_PRINTF("slow_intr: handler(%d, %d) rc == 0!\n",
				cpu_id, pri);
		}
	}
}

/*
 * soft_pseudo_intr - dispatch hardware "soft" interrupt
 * must call *each and every* routine registered for this level!
 * we also accumulate results (via rc |= xx)
 */
u_int
soft_pseudo_intr(caddr_t av_intarg)
{
	struct autovec **private = (struct autovec **)av_intarg;
	struct autovec *av;
	u_int rc = 0;		/* meaningless? */

	if (private == 0) {
		/* PSEUDO_SPURIOUS(xx)->spurious++; */
		SBI_PRINTF("soft_pseudo_intr: private == 0!\n");
		return (0);
	}

	if (*private == 0) {
		/* PSEUDO_SPURIOUS(xx)->spurious++; */
		SBI_PRINTF("soft_pseudo_intr: *private == 0!\n");
		return (0);
	}

	/*
	 * 'private' is a list of ISR's, an ISR == 0 terminates the list
	 */
	for (av = *private; av->av_vector != 0; av++) {
		kmutex_t *av_mutex = av->av_mutex;
		u_int (*av_vector)() = av->av_vector;
		caddr_t av_intarg = av->av_intarg;

		if (av_mutex == 0) {
			SBI_PRINTF("soft_pseudo_intr: av_mutex == 0!\n");
			rc |= (*av_vector)(av_intarg);
		} else {
			mutex_enter(av_mutex);
			rc |= (*av_vector)(av_intarg);
			mutex_exit(av_mutex);
		}
	}

	return (rc);
}

static struct autovec frozbot[16];	/* dynamically allocate? */

/*
 * init_soft_stuffs - set up redirection to std autovec mechanism
 * Don't be fooled! It's not as simple as (*snibtz) = (*xvec);
 */
void
init_soft_stuffs()
{
	extern struct autovec *vectorlist[];
	struct autovec **xbase = vectorlist + INTLEVEL_SOFT;
	struct autovec *table = frozbot;
	int i;

	/*
	 * 'vectorlist(s)' are lists of ISR's, an ISR == 0 terminates the list
	 */
	for (i = 1; i < 16; i++) {
		struct autovec **xvec = xbase + i;
		struct autovec *snibtz = frozbot + i;

		/* bzero(snibtz, sizeof (struct autovec)); */
		snibtz->av_vector = soft_pseudo_intr;
		snibtz->av_intarg = (caddr_t) xvec;
		snibtz->av_mutex = 0;
	}

	nexus_note_soft(table);
}

/*
 * cpu_intr - other half of setsoftint {soft@1, soft@4, soft@6}
 */
void
cpu_intr(u_int pri)
{
	u_char cpu_id = CPU->cpu_id;
	struct autovec *table = soft_table;

	if (table == 0) {
		SOFT_SPURIOUS(0)->spurious++;
		SBI_PRINTF("cpu_intr: cpu_id=0x%x, pri=%d spurious?\n",
			cpu_id, pri);
		return;
	} else {
		struct autovec *av = table + pri;
		u_int (*av_vector)() = av->av_vector;
		caddr_t av_intarg = av->av_intarg;
		kmutex_t *av_mutex = av->av_mutex;
		u_int rc;

		if (av_vector == 0) {
			SOFT_SPURIOUS(pri)->spurious++;
			SBI_PRINTF("cpu_intr: av_vector(%d) == 0!\n", pri);
		} else if (av_mutex == 0) {
			SBI_PRINTF("cpu_intr: av_mutex(%d) == 0!\n", pri);
			rc = (*av_vector)(av_intarg);
		} else {
			mutex_enter(av_mutex);
			rc = (*av_vector)(av_intarg);
			mutex_exit(av_mutex);
		}

		/* av->av_intcnt++; */

		if (rc == 0) {
			SOFT_SPURIOUS(pri)->spurious++;
			SBI_PRINTF("cpu_intr: handler(pri) rc == 0!\n", pri);
		}
	}
}

extern struct cpu cpu0;		/* should be standardized (ie. in a hdr) */

static u_int igr_sendcount[16] = {0, };
static u_int gross_softhack = 0;
static u_int gross_softcount = 0;

#define	CPU_DEVICEID(cpu_id)	(cpu_id << 3)

/*
 * xmit_cpu_intr
 */
void
xmit_cpu_intr(u_int cpu_id, u_int pri)
{
	u_int device_id = CPU_DEVICEID(cpu_id);
	u_int msg = INTR_HIM(device_id, pri);

	if (cpu_id != cpu0.cpu_id) {
		gross_softcount++;
		if (gross_softhack != 0) {
			u_char cpu_id = cpu0.cpu_id;
			u_int device_id = CPU_DEVICEID(cpu_id);
			u_int new_msg = INTR_HIM(device_id, pri);
			msg = new_msg;
		}
	}

	igr_sendcount[pri]++;
	intr_igr_set(msg);
}

/*
 * setsoftint - primitive for ddi_impl.c
 */
void
setsoftint(u_int pri)
{
	u_char cpu_id = CPU->cpu_id;
	xmit_cpu_intr(cpu_id, pri);
}

/*
 * siron - primitive for sun/os/softint.c
 */
void
siron()
{
	setsoftint(1);
}
