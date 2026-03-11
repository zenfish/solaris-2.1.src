/*
 * Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)module_ross.c	1.13	92/10/14 SMI"

#include <sys/machparam.h>
#include <sys/module.h>
#include <sys/cpu.h>
#include <sys/pte.h>
#include <vm/hat_srmmu.h>

/*
 * Support for modules based on the Cypress CY604/CY605
 * memory management unit.
 */
extern void	ross_mmu_getasyncflt();
extern int	ross_mmu_ltic();

extern int vac_copyback;
extern char *cache_mode;
extern void ross_vac_init_asm();

/*
 * Maximum number of contexts for Ross.
 */
#define	MAX_NCTXS	(1 << 12)

int calls = 0;
int setbits = 0;
int clrbits = 0;
int ross_hw_workaround = 0;
int ross_hw_workaround2 = 0;
int mmu_slowflush;

int ross_mod_mcr = 0;

void
ross_vac_init()
{

	if (!calls++) {
		if (vac_copyback)
			setbits = 0x400;
		else
			clrbits = 0x400;
	}
	ross_vac_init_asm(clrbits, setbits);
	if (mmu_getcr() & 0x400) {
		cache |= CACHE_WRITEBACK;
		cache_mode = "write back";
	} else
		cache_mode = "write through";
}
#ifndef lint
extern void	ross_vac_flushall();
extern void	ross_vac_usrflush();
extern void	ross_vac_ctxflush();
extern void	ross_vac_rgnflush();
extern void	ross_vac_segflush();
extern void	ross_vac_pageflush();
extern void	ross_vac_pagectxflush();
extern void	ross_vac_flush();
extern void	ross_turn_cache_on();
extern void	ross_cache_flushall();
extern void	ross_cache_flushctx();
extern void	ross_cache_flushrgn();
extern void	ross_cache_flushseg();
extern void	ross_cache_flushpage();
extern void	ross_cache_flushpagectx();
extern int	ross_mmu_writepte();
extern int	ross_mp_mmu_writepte();
extern void	ross_mmu_writeptp();
#else	lint
void	ross_vac_init_asm(c, s) u_int c, s; { vac_copyback = c ^ s; }
void	ross_vac_flushall(){}
void	ross_vac_usrflush(){}
void	ross_vac_ctxflush(){}
void	ross_vac_rgnflush(){}
void	ross_vac_segflush(){}
void	ross_vac_pageflush(){}
void	ross_vac_pagectxflush(){}
void	ross_vac_flush(){}
void	ross_turn_cache_on(){}
void	ross_cache_flushall() {}
void	ross_cache_flushctx() {}
void	ross_cache_flushrgn() {}
void	ross_cache_flushseg() {}
void	ross_cache_flushpage() {}
void	ross_cache_flushpagectx() {}
int	ross_mmu_writepte() { return (0); }
int	ross_mp_mmu_writepte() { return (0); }
void	ross_mmu_writeptp(){}
#endif	lint

void	/*ARGSUSED*/
ross_module_setup(mcr)
	register int	mcr;
{
	extern int	cpuid;

	ross_hw_workaround = 1;
	ross_hw_workaround2 = 1;

	ross_mod_mcr = mcr;

	cache |= (CACHE_VAC | CACHE_VTAG | CACHE_IOCOHERENT);
	v_mmu_writepte = ross_mmu_writepte;
	v_mp_mmu_writepte = ross_mp_mmu_writepte;
	v_mmu_writeptp = ross_mmu_writeptp;
	v_mmu_getasyncflt = ross_mmu_getasyncflt;
	v_mmu_ltic = ross_mmu_ltic;

	v_vac_init = ross_vac_init;
	v_vac_usrflush = ross_vac_usrflush;
	v_vac_ctxflush = ross_vac_ctxflush;
	v_vac_rgnflush = ross_vac_rgnflush;
	v_vac_segflush = ross_vac_segflush;
	v_vac_pageflush = ross_vac_pageflush;
	v_vac_pagectxflush = ross_vac_pagectxflush;
	v_vac_flush = ross_vac_flush;
	v_turn_cache_on = ross_turn_cache_on;

	/*
	 * FIXME: For now, we don't have a function defined to flush all
	 * VAC and all TLB, since at the time of this writing nowhere
	 * in the OS do we flush all of the TLB *and* all of the VAC.
	 */
#ifdef	FIXME
	v_cache_flushall = ross_cache_flushall;
#endif	FIXME
	v_cache_flushctx = ross_cache_flushctx;
	v_cache_flushrgn = ross_cache_flushrgn;
	v_cache_flushseg = ross_cache_flushseg;
	v_cache_flushpage = ross_cache_flushpage;
	v_cache_flushpagectx = ross_cache_flushpagectx;

	/*
	 * Use the maximum number of contexts available for Ross.
	 */
	nctxs = MAX_NCTXS;
}

/*
 * The UP ross writepte function, this is only used on startup before
 * the other cpus are started.
 */
ross_mmu_writepte(pte, value, addr, level, cxn, rmkeep)
	struct pte *pte;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
	u_int rmkeep;
{
	u_int old;

	ASSERT((rmkeep & ~PTE_RM_MASK) == 0);
	old = *(u_int *)pte;
	value |= old & rmkeep;
	swapl(value, pte);
	if (PTE_ETYPE(old) == MMU_ET_PTE && cxn != -1)
		srmmu_vacflush(level, addr, cxn);
	return (old & PTE_RM_MASK);
}

/*
 * The MP ross writepte function.
 *
 * Other MP writepte functions avoid CAPTURE/RELEASE by invalidating
 * the pte before writing the new one.  This doesn't work on ross
 * because of a hw bug.
 */
ross_mp_mmu_writepte(pte, value, addr, level, cxn, rmkeep)
	struct pte *pte;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
	u_int rmkeep;
{
	u_int old, *ipte;
	int vcache;

	ASSERT((rmkeep & ~PTE_RM_MASK) == 0);
	ipte = (u_int *)pte;
	old = *ipte;
	if (PTE_ETYPE(old) == MMU_ET_PTE && cxn != -1) {
		/*
		 * 'vcache' controls whether we have to flush the vtags.
		 * It's set when we're replacing a valid pte with an
		 * invalid one.
		 */
		vcache = value == MMU_STD_INVALIDPTE;

		/*
		 * Software workaround for Ross Hardware bug.
		 * If the PTE is valid, clean and writable, then
		 * we don't want to invalidate it since the MMU
		 * will get confused. So, the CPUS are
		 * first captured to prevent any type of table
		 * walk or changing of permission bits underneath
		 * and then issue the necessary flushes and
		 * subsequently update the PTE
		 */
		CAPTURE_CPUS;
		if (vcache)
			srmmu_vacflush(level, addr, cxn);
		else
			srmmu_tlbflush(level, addr, cxn);
		value |= *ipte & rmkeep;
		old |= swapl(value, ipte);
		RELEASE_CPUS;
	} else {
		value |= old & rmkeep;
		swapl(value, ipte);
	}
	return (old & PTE_RM_MASK);
}

/*
 * The ross writeptp function.
 *
 * It uses CAPTURE/RELEASE for the same reasons writepte does.
 */
void
ross_mmu_writeptp(ptp, value, addr, level, cxn)
	struct ptp *ptp;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
{
	u_int *iptp, old;

	iptp = (u_int *)ptp;
	old = *iptp;
	if (PTE_ETYPE(old) == MMU_ET_PTP && cxn != -1) {
		if (!mmu_slowflush) {
			CAPTURE_CPUS;
			srmmu_vacflush(level, addr, cxn);
			swapl(value, iptp);
			RELEASE_CPUS;
		} else {
			XCALL_PROLOG;
			if (level)
				srmmu_tlbflush(level, addr, cxn);
			else
				srmmu_vacflush(level, addr, cxn);
			swapl(value, iptp);
			XCALL_EPILOG;
		}
	} else
		swapl(value, iptp);
}

#ifndef	lint
extern int	ross_mmu_ltic_ramcam();
#else	lint
int	ross_mmu_ltic_ramcam(r, c) u_int r, c; { return c ^ r; };
#endif	lint


/*
 * Lock Translation in Cache
 *
 * Retrieve the translation(s) for the range of memory specified, and
 * lock them in the TLB; return number of translations locked down.
 *
 * FIXME -- this routine currently assumes that we are not using short
 * translations; if we want to lock down segment or region
 * translations, we need to replace the call to mmu_probe with
 * something that tells us the short translation bits, pass those bits
 * on to the tlb, and step our virtual address to the end of the
 * locked area.
 *
 * Too bad the PTE and RAM bits don't quite line up.
 */
int
ross_mmu_ltic(svaddr, evaddr)
	register char  *svaddr;
	register char  *evaddr;
{
	unsigned	pte;
	unsigned	ram;
	unsigned	cam;
	int		rv = 0;

	svaddr = (char *) ((unsigned)svaddr &~ 0xFFF);

	while (svaddr < evaddr) {
		pte = mmu_probe(svaddr);
/*
 * Only lock down valid supervisor mappings.
 */
		if (((pte&0x1B) == 0x1A)) {
/*
 * cam is just virtual tag and context number
 * we know svaddr has zeros in the proper low bits,
 * so no math is needed here, but keep CAM around
 * in case we want to fold in context number or
 * clear out some bits for short translation.
 */
			cam = (unsigned)svaddr;
/*
 * ram has physical page and cacheable bit that line
 * up with the pte, access modes are offset by one
 * bit, and we force the valid bit on. Also, if
 * the translation is writable, set the modified bit
 * to prevent any attempt at tlb writeback. Later
 * we may want to worry about short-translation bits,
 * but not quite yet.
 */
			ram = ((pte & 0xFFFFFF80) |
			    ((pte & 0x1C) << 1) |
			    0x01);
			if ((pte & 0x1C) == 0x1C)
				ram |= 0x40;
/*
 * Blast into the support routine.
 * If the lockdown failed, stop where
 * we are and return the count; else,
 * increment the count and continue.
 */
			if (ross_mmu_ltic_ramcam(ram, cam))
				break;
			rv ++;
		}
		svaddr += PAGESIZE;
	}
	return (rv);
}
