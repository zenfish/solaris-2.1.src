#ident  "@(#)mach_small4m.c 1.2     92/10/14 SMI"

/*LINTLIBRARY*/

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#include <sys/machparam.h>
#include <sys/module.h>
#include <sys/cpu.h>
#include <sys/param.h>
#include <sys/trap.h>
#include <sys/memerr.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/pte.h>
#include <vm/page.h>
#include <vm/hat.h>
#include <vm/seg.h>
#include <sys/vnode.h>
#include <sys/cmn_err.h>
#include <sys/types.h>
#include <sys/async.h>
#include <sys/intreg.h>

extern void	hat_pagesync();
extern void	hat_pageunload();

#define	TSUNAMI_CONTROL_READ_BUG
#ifdef  TSUNAMI_CONTROL_READ_BUG
extern int tsunami_control_read_bug;
void tsu_cs_read_enter(void);
void tsu_cs_read_exit(void);
#endif

#define	PCR_PC  0x00020000
#define	PCR_PE  0x00001000

int small_sun4m_parity_enable = 1;

void
small_sun4m_memerr_init()
{
	u_int pcr;

	if (small_sun4m_parity_enable) {
		pcr = srmmu_mmu_getcr();
		srmmu_mmu_setcr(pcr | PCR_PE);
	}
}

void
small_sun4m_memerr_disable()
{
	u_int pcr;

	if (small_sun4m_parity_enable) {
		pcr = srmmu_mmu_getcr();
		srmmu_mmu_setcr(pcr & ~PCR_PE);
	}
}


#define	MMU_SFSR_PERR	0x00006000	/* Tsunami: Parity Error */

#define	USER	0x10000			/* user-mode flag added to type */

small_sun4m_ebe_handler(reg, addr, type, rp)
	u_int reg;
	caddr_t addr;
	unsigned type;
	struct regs *rp;
{
	u_int ctx = mmu_getctx();
	u_int result = 0;
	u_int paddr, permanent;
	proc_t *p = ttoproc(curthread);

	paddr = va_to_pa(addr);

	if ((reg & MMU_SFSR_PERR) == 0) {

		/*
		 * If it's the result of a user process getting a timeout
		 * or bus error on the sbus, just return and let the process
		 * be sent a bus error signal.
		 */
		if (type & USER && reg & (MMU_SFSR_TO | MMU_SFSR_BE))
			return (0);

		cmn_err(CE_PANIC,
			"Non-parity synchronous error: ctx=%x "
			"va=%x pa=%x", ctx, addr, paddr);

	} else if (X_FAULT_TYPE(reg) == FT_TRANS_ERROR) {

		/*
		 * Parity errors during table walks are unrecoverable.
		 */
		cmn_err(CE_PANIC, "Parity error during table walk.");

	} else if ((u_int) addr >= KERNELBASE) {

		/*
		 * Parity error in kernel address space.
		 */
		cmn_err(CE_PANIC,
			"Parity error in kernel space: ctx=%x, va=%x pa=%x",
			ctx, addr, paddr);
	}

	/*
	 * Here on parity errors in user space.  Determine if the
	 * the error is permanent and return non-zero if the process
	 * needs to be killed.
	 */
	cmn_err(CE_WARN,
		"Synchronous parity error: pid=%d ctx=%x va=%x pa=%x",
		p->p_pid, ctx, addr, paddr);
	cmn_err(CE_WARN, "Attempting recovery...");

	permanent = (small_sun4m_parerr_reset(paddr) == 0);
	cmn_err(CE_WARN, "Parity error at %x is %s.",
		paddr, permanent ? "permanent" : "transient");

	result = small_sun4m_parerr_recover(addr, permanent);
	cmn_err(CE_WARN, "System operation can continue.");

	return (result);
}


/*
 * Patterns to use to determine if a location has a hard or soft
 * parity error . The zero is also an end-of-list marker, as well
 *  as a pattern.
 */
static u_int parerr_patterns[] = {
	0xAAAAAAAA,	/* Alternating ones and zeroes */
	0x55555555,	/* Alternate the other way */
	0x01010101,	/* Walking ones ... */
	0x02020202,	/* ... four bytes at once ... */
	0x04040404,	/* ... from right to left */
	0x08080808,
	0x10101010,
	0x20202020,
	0x40404040,
	0x80808080,
	0x7f7f7f7f,	/* And now walking zeros, from left to right */
	0xbfbfbfbf,
	0xdfdfdfdf,
	0xefefefef,
	0xf7f7f7f7,
	0xfbfbfbfb,
	0xfdfdfdfd,
	0xfefefefe,
	0xffffffff,	/* All ones */
	0x00000000,	/* All zeroes -- must be last! */
};

/*
 * Reset a parity error so that we can continue operation.
 * Also, see if we get another parity error at the same location.
 * Return 0 if error reset, -1 if not.
 * %%% We need to test all the words in a cache line, if cache is on.
 */

extern void stphys();
extern u_int ldphys();

int always_perm = 0;		/* for testing only */

int
small_sun4m_parerr_reset(addr)
	u_int  addr;
{
	int	retval = 1;
	u_int	*p, i, s;

	/*
	 * Test the word with successive patterns, to see if the parity
	 * error is a permanent problem.
	 */
	s = splhigh();
	small_sun4m_memerr_disable();
	for (p = parerr_patterns; *p; p++) {

		stphys(addr, *p);	/* store the pattern */
		i = ldphys(addr);

		if (i != *p || always_perm) {
			cmn_err(CE_WARN,
				"Parity error at %x with pattern %x", addr,
*p);
			retval = 0;
		}
	}
	small_sun4m_memerr_init();
	(void) splx(s);
	return (retval);
}

/*
 * Recover from a parity error.  Returns 0 if successful, -1 if not.
 */

int
small_sun4m_parerr_recover(addr, perm)
	caddr_t addr;
	int perm;
{
	struct  page *pp;
	u_int   pagenum = va_to_pfn(addr);
	u_int	fatal = 0;
	u_int	result = 1;

	/*
	 * None of the following checks are expected to succeed
	 * since we should only get here as the result of a
	 * parity error on a user page.
	 */
	pp = page_numtopp(pagenum, SE_EXCL);
	if (pp == (page_t *)NULL) {
		cmn_err(CE_WARN, "parity error recovery: no page structure");
		fatal = 1;
	} else if (pp->p_vnode == 0) {
		cmn_err(CE_WARN, "parity error recovery: no vnode");
		fatal = 1;
	}
	if (fatal)
		cmn_err(CE_PANIC, "unrecoverable parity error");

	/*
	 * If the page has been modified, we can't recover.
	 */
	hat_pagesync(pp, HAT_ZERORM);
	if (PP_ISMOD(pp)) {
		cmn_err(CE_WARN,
			"Page %x was modified, error is unrecoverable.",
			pagenum);
		result = 0;
	}

	/*
	 * Destroy all the mappings to the page.  If the error is
	 * permanent, don't put it back on the free list.
	 */
	if (perm) {
		cmn_err(CE_WARN, "Page %x marked out of service.", pagenum);
		page_destroy(pp, -1);
	} else {
		cmn_err(CE_WARN, "Page %x put back on free list.", pagenum);
		page_destroy(pp, 0);
	}
	return (result);
}

int small_sun4m_l15ints_fatal = 1;	/* should only be zero for debugging */

void
small_sun4m_l15_async_fault()
{
	u_int sipr;	/* System Interrupt Pending Register */
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar;	/* Asynchronous Fault Address Reg. */
	u_int mfsr;	/* Memory Fault Status Reg. */
	u_int mfar;	/* Memory Fault Address Reg. */

	/*
	 * Read the System Interrupt Pending Register.
	 */
	sipr = *(u_int *)v_sipr_addr;

	/*
	 * If NONE of the interesting bits is set, then panic.
	 */
	if ((sipr & SIR_MODERROR) == 0)
		cmn_err(CE_WARN, "unknown level-15 interrupt");

	/*
	 * Handle Parity asynchronous faults first, because there is
	 * a minute possibility that this handler could cause
	 * further Parity faults (when storing non-fatal fault info
	 * in memory) before the first parity fault is handled.
	 */
#define	MFSR_VADDR	(v_sbusctl_addr + 0x20)
#define	MFAR_VADDR	(v_sbusctl_addr + 0x24)
#define	MFSR_ERR	0x80000000

#ifdef	TSUNAMI_CONTROL_READ_BUG
	/*
	 * 2.2 tsunami's have a bug that can cause reads to the
	 * SBus and IOMMU control space during DVMA to hang the
	 * processor.  As a workaround, we must disable DVMA
	 * before reads to this space and enable DVMA after.
	 *
	 * WARNING: tsu_cs_read_enter() disables traps!
	 */
	if (tsunami_control_read_bug)
		tsu_cs_read_enter();
#endif
	mfar = *(u_int *) MFAR_VADDR;
	mfsr = *(u_int *) MFSR_VADDR;
	afar = *(u_int *) MTS_AFAR_VADDR;
	afsr = *(u_int *) MTS_AFSR_VADDR;
#ifdef	TSUNAMI_CONTROL_READ_BUG
	if (tsunami_control_read_bug)
		tsu_cs_read_exit();
#endif

	if (mfsr & MFSR_ERR)
		cmn_err(small_sun4m_l15ints_fatal ? CE_PANIC : CE_WARN,
			"asynchronous memory fault: MFSR=%x MFAR=%x",
			mfsr, mfar);

	if (!curthread->t_nofault) {

		if (afsr & MTSAFSR_ERR)
			cmn_err(small_sun4m_l15ints_fatal ? CE_PANIC : CE_WARN,
				"asynchronous fault: AFSR=%x AFAR=%x",
				afsr, afar);
	}
}

int
small_sun4m_impl_bustype(u_int pfn)
{
	register int bt;

	switch (pfn >> 16) {

	case 0:
		bt = BT_OBMEM;
		break;

	case 1:	/* "sort of" obio */
	case 7: /* really SBus slot 4 .. */
		bt = BT_OBIO;
		break;

	case 3:
	case 4:
	case 5:
	case 6:
		bt = BT_SBUS;
		break;

	default:
		bt = BT_UNKNOWN;
		break;
	}

	return (bt);
}
