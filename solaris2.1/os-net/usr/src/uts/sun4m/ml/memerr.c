#ident	"@(#)memerr.c	1.8	92/09/01 SMI"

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

extern void	hat_pagesync();
extern void	hat_pageunload();

#define	EFER_EE	0x1	/* Enables ECC Checking */
#define	EFER_EI	0x2	/* Enables Interrupt on CEs */
#define	EFAR1_PGNUM 0xFFFFF000	/* masked out 12 bit offset */
#define	EFDR_GENERATE_MODE	0x400
#define	EFAR0_PA	0x0000000F	/* PA<35:32>: physical address */
#define	EFAR0_MID_SHFT	(28)
#define	EFSR_ME		0x00010000	/* multiple errors */
#define	EFAR0_S		0x08000000	/* supervisor access */

/*
 * Memory error handling for sun4m
 */

void
sun4m_memerr_init()
{
	*(u_int *) v_memerr_addr |= EFER_EE | EFER_EI;
}

void
sun4m_memerr_disable()
{
	*(u_int *) v_memerr_addr &= ~(EFER_EE | EFER_EI); /* is this right? */
}

int
fix_nc_ecc(efsr, efar0, efar1)
	u_int	efsr,	efar0,	efar1;
{
	/* Fix a non-correctable ECC error by "retiring" the page */

	u_int	pagenum;
	struct page    *pp;

	pagenum = (((efar0 & EFAR0_PA) << EFAR0_MID_SHFT) |
				((efar1 & EFAR1_PGNUM) >> 4));

	if (efsr & EFSR_ME) {
		cmn_err(CE_WARN, "Multiple ECC Errors\n");
		return (-1);
	}
	if (efar0 & EFAR0_S) {
		cmn_err(CE_WARN, "ECC error recovery: Supervisor mode\n");
		return (-1);
	}
	pp = page_numtopp(pagenum, SE_EXCL);
	if (pp == (page_t *)NULL) {
		cmn_err(CE_WARN, "Ecc error recovery: no page structure\n");
		return (-1);
	}
	if (pp->p_vnode == 0) {
		cmn_err(CE_WARN, "ECC error recovery: no vnode\n");
		return (-1);
	}

	hat_pagesync(pp, HAT_ZERORM);

	if (PP_ISMOD(pp)) {
		if (hat_kill_procs(pp, pagenum) != 0) {
			return (-1);
		}
	}

	page_giveup(pagenum, pp);
	return (0);
}

page_giveup(pagenum, pp)
	u_int	pagenum;
	struct page    *pp;
{

	hat_pageunload(pp);
	page_destroy(pp, -1);
	cmn_err(CE_WARN, "page %x marked out of service.\n", ptob(pagenum));
}

sun4m_handle_ebe(mmu_fsr, addr, type, rp, rw)
	unsigned type;
	caddr_t addr;
	u_int mmu_fsr;
	struct regs *rp;
	enum seg_rw rw;
{
	extern int pac_parity_chk_dis();

	if (mmu_fsr & MMU_SFSR_FATAL) {
		union ptes upte;
#ifdef VME
		/*
		 * If this trap was caused by a VME device not
		 * completing an interrupt acknowledge cycle,
		 * complain and continue.
		 * NOTE: leaves the destination register of the load
		 * entirely unmodified ...
		 */
		(void) mmu_getpte(addr, &upte);
		if ((type == T_DATA_FAULT) &&
		    (impl_bustype(PTE_PFN(upte.pte_int)) == BT_VME)) {
			printf("VME dropped an INT-ACK cycle\n");
			mmu_print_sfsr(mmu_fsr);
			rp->r_pc = rp->r_npc;
			rp->r_npc = rp->r_npc + 4;
			return (1);
		}
#endif	VME

		/*
		 * If this trap was caused by a MBUS Uncorrectable
		 * error, it's an ECC uncorrectable error on read.
		 * This requires to print out the detailed info (
		 * including the SIMM number) before calling panic
		 */
		if (mmu_fsr & (MMU_SFSR_UC | MMU_SFSR_UD)) {
			caddr_t paddr;
			int parity_err;

			(void) spl7();
			if (cache & CACHE_PAC)
				parity_err = pac_parity_chk_dis(mmu_fsr, 0);
			if (parity_err)
				printf("module parity error:\n");
			else
				printf("fatal system fault:\n");
#ifndef VME
			mmu_getpte(addr, &upte);
#endif
			if (pte_valid(&upte.pte)) {
				paddr = (caddr_t)
					(upte.pte.PhysicalPageNumber <<
					MMU_PAGESHIFT)
					+ ((int) addr & MMU_PAGEOFFSET);
				log_mem_err(mmu_fsr, (u_int) 0,
					(u_int) paddr, (u_int) 1);
			} else
				printf("addr %x is not valid\n", addr);
			printf("Control Registers:\n");
			printf("\tsfsr = 0x%x, %s fault ", mmu_fsr,
				(rw == S_WRITE? "write": "read"));
			printf("at vaddr 0x%x\n", addr);
			panic("memory error");
			/* NOTREACHED */
		}
	}
	return (1);
}

#define	PCR_PC  0x00020000
#define	PCR_PE  0x00001000

int sunergy_parity_enable = 1;

void
sunergy_memerr_init()
{
	u_int pcr;

	if (sunergy_parity_enable) {
		pcr = srmmu_mmu_getcr();
		srmmu_mmu_setcr(pcr | PCR_PE);
	}
}

void
sunergy_memerr_disable()
{
	u_int pcr;

	if (sunergy_parity_enable) {
		pcr = srmmu_mmu_getcr();
		srmmu_mmu_setcr(pcr & ~PCR_PE);
	}
}


#define	MMU_SFSR_PERR	0x00006000	/* Tsunami: Parity Error */

#define	USER	0x10000			/* user-mode flag added to type */

sunergy_ebe_handler(reg, addr, type, rp)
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
		else
			cmn_err(CE_PANIC,
				"Non-parity synchronous error: ctx=%x "
				"va=%x pa=%x",
				ctx, addr, paddr);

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

	permanent = (sunergy_parerr_reset(paddr) == 0);
	cmn_err(CE_WARN, "Parity error at %x is %s.",
		paddr, permanent ? "permanent" : "transient");

	result = sunergy_parerr_recover(addr, permanent);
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
sunergy_parerr_reset(addr)
	u_int  addr;
{
	int	retval = 1;
	u_int	*p, i, s;

	/*
	 * Test the word with successive patterns, to see if the parity
	 * error is a permanent problem.
	 */
	s = splhigh();
	sunergy_memerr_disable();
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
	sunergy_memerr_init();
	(void) splx(s);
	return (retval);
}

/*
 * Recover from a parity error.  Returns 0 if successful, -1 if not.
 */

int
sunergy_parerr_recover(addr, perm)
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
