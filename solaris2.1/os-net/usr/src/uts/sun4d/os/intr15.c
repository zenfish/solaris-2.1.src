/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)intr15.c	1.6	92/10/01 SMI"

/*
 * intr15.c
 */

#include <sys/t_lock.h>		/* inc mutex.h, inc types.h */
#include <sys/signal.h>
#include <sys/cpuvar.h>
#include <sys/procset.h>
#include <sys/cmn_err.h>
#include <sys/memerr.h>

extern u_longlong_t intr_get_error();

/*
 * level15_handler - field level15 async-error events
 */

/* XXX can we call cmn_err() from level15? */

#define	STATUS2_AC_INT	(1 << 2)
#define	STATUS2_TMP_INT	(1 << 4)
#define	STATUS2_FAN_INT	(1 << 5)
#define	PF_RETEST_USEC	(1000000/2)	/* 0.5 sec. */
#define	PF_WARN_USEC	(1000000*10)	/* 10 sec */

#define	INTTABLE_MQH_CE		(1 << 2)
#define	INTTABLE_MQH_UE		(1 << 3)
#define	INTTABLE_MQH_BOTH	(1 << 4)
#define	INTTABLE_SBI_XPT	(1 << 5)

#define	MQH_BITS (INTTABLE_MQH_CE | INTTABLE_MQH_UE | INTTABLE_MQH_BOTH)

#define	CC_ERR_ME	((u_int) 1 << 31)
#define	CC_ERR_XP	((u_int) 1 << 30)
#define	CC_ERR_CC	((u_int) 1 << 29)
#define	CC_ERR_VP	((u_int) 1 << 28)
#define	CC_ERR_CP	((u_int) 1 << 27)
#define	CC_ERR_AE	((u_int) 1 << 26)
#define	CC_ERR_EV	((u_int) 1 << 25)

u_longlong_t    l15_cc_err;	/* for entrails DEBUG */
u_int		do_level15_lock = 0;

/*
 * intr15_mutex mutex for the entire level15_handler(). This will serialize
 * CPU's on those pesky l15 broadcasts. The goal in the level 15 handler is
 * correctness, not performance.
 */
kmutex_t	intr15_mutex;

/*
 * level15_init()  called from mlsetup().
 */
level15_init()
{
	mutex_init(&intr15_mutex, "intr15_mutex", MUTEX_SPIN_DEFAULT,
	    (void *) ipltospl(15));
}

/*
 * _interrupt() in locore.s has masked level15 in the IMR before enabling
 * traps and vectoring to this routine.
 */

#ifndef notyet
#define	xdb_bb_status2_get() 0
#endif

/* idiot lights -- completely unlocked */
u_int	intr15_count;
u_int	intr15_count_cc_ae;
u_int	intr15_count_cc_cp;
u_int	intr15_count_cc_vp;
u_int	intr15_count_cc_me;

void
level15_handler(void)
{

	/* get CPU id */

	struct cpu	*cp = CPU;
	u_int		cpu_id = cp->cpu_id;
	u_longlong_t	cc_err;
	u_int		cc_err_hi;
	u_short		inttab0;
	u_int		status2;

	if (do_level15_lock)
		mutex_enter(&intr15_mutex);

	intr15_count++;

	/*
	 * Critical Environment Indicators XXX must enable these in the BB
	 * control register
	 */

	status2 = xdb_bb_status2_get();

	/*
	 * Power Supply detected AC failure.
	 *
	 * Either we have 5ms till power is gone, or this is a brownout and this
	 * bit will be cleared.
	 *
	 * This is broadcast to all CPUS
	 */
	if (status2 & STATUS2_AC_INT) {
		int	count;

		/* XXX record AC failure in NVRAM */

		/*
		 * freeze this CPU until power goes away.
		 *
		 * in case we linger on, re-check power every PF_RETEST_USEC to
		 * see if we've come back to life.
		 *
		 * for prolonged coma, output some junk every PF_WARN_USEC
		 */

		for (count = 0; count != -1; count++) {

			if ((count % (PF_WARN_USEC / PF_RETEST_USEC)) == 0)
				cmn_err(CE_WARN, "AC Power Failure\n");

			usec_delay(PF_RETEST_USEC);

			if (0 == (xdb_bb_status2_get() & STATUS2_AC_INT))
				break;
		}

		cmn_err(CE_WARN, "AC Power Recovered\n");
	}
	/*
	 * Temperature Warning
	 *
	 * Every board has a temperature sensor, so there may be 1 or n
	 * level15's due to high temperature
	 */
	if (status2 & STATUS2_TMP_INT) {
		/*
		 * Send SIGPWR to init(1) it will run rc0, which will uadmin
		 * to powerdown.
		 */
		psignal(prfind(P_INITPID), SIGPWR);

		/* XXX note the board number */
		cmn_err(CE_WARN, "Temperature Failure\n");
	}
	/*
	 * Fan Failure
	 *
	 * There is 1 blower sensor per system this level15 is broadcast to all
	 * boards
	 */
	if (status2 & STATUS2_FAN_INT) {
		/*
		 * Send SIGPWR to init(1) it will run rc0, which will uadmin
		 * to powerdown.
		 */
		psignal(prfind(P_INITPID), SIGPWR);
		cmn_err(CE_WARN, "Fan Failure\n");
	}
#ifdef XXX
	if (CPU watchdog on other processor)
		call prom to    reboot;
#endif				/* XXX */

	/* CC-ER -- Cache Controller Error Register */

	cc_err = intr_get_error();
	l15_cc_err = cc_err;

	/*
	 * Must poll the local Cache Controller Error Register, as level-15's
	 * from the local CC don't set INTSID
	 *
	 * XXX As the CC will send the interrupt till the CC-ER[CP,AE] is
	 * cleared, clear the CC-ER before clearing IPR.
	 */

	cc_err_hi = cc_err >> 32;
	if (cc_err_hi && CC_ERR_ME) {
		intr15_count_cc_me++;
		cmn_err(CE_PANIC, "Multiple CC Errors: CC_ER 0x%x\n", cc_err);
	}
	if (cc_err_hi && CC_ERR_VP) {	/* SuperSPARC Parity Error */
		intr15_count_cc_vp++;
		cmn_err(CE_PANIC, "SuperSPARC Parity Error: CC_ER 0x%x\n",
		    cc_err);
	}
	if (cc_err_hi && CC_ERR_CP) {	/* Cache Parity Error */
		/* Read By SBus stream Device */
		/* Write back by cache to memory */
		/* foreign read by other processor or SBus device */
		/* foreign read to cache data via ECSR space */

		intr15_count_cc_cp++;
		cmn_err(CE_PANIC, "Cache Parity Error CC_ER 0x%x\n", cc_err);
	}
	if (cc_err_hi && CC_ERR_AE) {	/* Asynchronous Error */
#ifdef notyet
		/*
		 * if(Block Load from Memory) or(Block Store to Memory)
		 * or(Block Load from I/O space) or(Block Store to I/O space)
		 * set block copy flag for bcopy to check. else( Store to I/O
		 * Space) if (not probe) log & panic()
		 */
#endif				/* notyet */
		intr15_count_cc_ae++;
		cmn_err(CE_PANIC, "Asynchronous Error CC_ER 0x%x\n", cc_err);
	}
	/*
	 * Handle the sources indicated in Interrupt Source Identifier Note
	 * that while the MQH checks parity over 64-bit memory words, it
	 * sends only 1 interrupt per 64-byte block.
	 */


#define	BUS0 0
#define	BUS1 1

#ifdef notyet
	if (xdbus 1 exists) {
#endif	/* notyet */
		/*
		 * check for MQH errors on BUS1
		 */
		inttab0 = intr_get_table_bwb(0);	/* BUS1 table entry0 */
		if (inttab0 & INTTABLE_MQH_BOTH) {
			intr_clear_table_bwb(0, INTTABLE_MQH_BOTH);
			memerr_CE_handler(BUS1);
			memerr_UE_handler(BUS1);
		}
		if (inttab0 & INTTABLE_MQH_UE) {
			intr_clear_table_bwb(0, INTTABLE_MQH_UE);
			memerr_UE_handler(BUS1);
		}
		if (inttab0 & INTTABLE_MQH_CE) {
			intr_clear_table_bwb(0, INTTABLE_MQH_CE);
			memerr_CE_handler(BUS1);
		}
#ifdef notyet
	}
#endif	/* notyet */

	/*
	 * check for MQH errors on BUS0
	 */
	inttab0 = intr_get_table(0);	/* BUS0, table entry 0 */
	if (inttab0 & INTTABLE_MQH_BOTH) {
		intr_clear_table(0, INTTABLE_MQH_BOTH);
		memerr_CE_handler(BUS0);
		memerr_UE_handler(BUS1);
	}
	if (inttab0 & INTTABLE_MQH_UE) {
		intr_clear_table_bwb(0, INTTABLE_MQH_UE);
		memerr_UE_handler(BUS0);
	}
	if (inttab0 & INTTABLE_MQH_CE) {
		intr_clear_table_bwb(0, INTTABLE_MQH_CE);
		memerr_CE_handler(BUS0);
	}
	/*
	 * check for SBI errors (they're all reported on bus0)
	 */
	if (inttab0 & INTTABLE_SBI_XPT) {
#ifdef notyet
		/* SBus time-out on master access */
		/* SBus external page table parity error */
		if (probe)
			return ();
		else
			panic();
#endif				/* notyet */
		cmn_err(CE_PANIC, "XPT Parity Error\n");
	}

	if (do_level15_lock)
		mutex_exit(&intr15_mutex);

	/*
	 * allow level15's in on this processor again
	 */
	{
		u_int	imr = intr_get_mask();

		imr &= ~(1 << 15);
		intr_set_mask(imr);
	}

}
