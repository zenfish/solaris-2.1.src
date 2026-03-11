/*
 * Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)module_tsu.c	1.20	92/10/14 SMI"

#include <sys/types.h>
#include <sys/machparam.h>
#include <sys/module.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/thread.h>

/*
 * Support for modules based on the
 * Sun TSUNAMI chip set.
 *
 * To enable this module, declare this near the top of module_conf.c:
 *
 *	extern void	tsu_module_setup();
 *
 * and add this line to the module_info table in module_conf.c:
 *
 *	{ 0xF0000000, 0x00000000, tsu_module_setup },
 */

#define	TSUNAMI_PROBE_BUG
#define	TSUNAMI_CONTROL_STORE_BUG
#define	TSUNAMI_TLB_FLUSH_BUG
#define	TSUNAMI_CONTROL_READ_BUG

#ifdef	TSUNAMI_PROBE_BUG
int tsunami_probe_bug = 0;		/* tsunami P2.1 */
#endif

#ifdef	TSUNAMI_CONTROL_STORE_BUG
int tsunami_control_store_bug = 0;	/* tsunami P2.1 */
#endif

#ifdef	TSUNAMI_TLB_FLUSH_BUG
int tsunami_tlb_flush_bug = 0;		/* tsunami P2.1 */
#endif

#ifdef  TSUNAMI_CONTROL_READ_BUG
int tsunami_control_read_bug = 0;	/* tsunami P2.2 */
#endif


int tsunami = 0;

#ifndef	lint
extern int	tsu_mmu_writepte();
extern void	tsu_mmu_writeptp();
extern void	tsu_mmu_chk_wdreset();
extern void	tsu_mmu_getasyncflt();
extern void	tsu_vac_init();
extern void	tsu_turn_cache_on();
extern void	tsu_pac_flushall();
extern void	tsu_pac_flushall();
#ifdef	TSUNAMI_TLB_FLUSH_BUG
extern void	tsu_mmu_flushall();
extern void	tsu_mmu_flushpage();
#endif
extern void	srmmu_mmu_flushall();
extern int	small_sun4m_ebe_handler();
extern int	tsu_mmu_probe();
#else
int	tsu_mmu_writepte(){ return (0); }
void	tsu_mmu_writeptp(){}
void	tsu_mmu_chk_wdreset(){}
void	tsu_mmu_getasyncflt(){}
void	tsu_vac_init(){}
void	tsu_turn_cache_on(){}
void	tsu_pac_flushall(){}
#ifdef	TSUNAMI_TLB_FLUSH_BUG
void	tsu_mmu_flushall(){}
void	tsu_mmu_flushpage(){}
#endif
void	srmmu_mmu_flushall(){}
int	small_sun4m_ebe_handler(){}
int	tsu_mmu_probe(){}
#endif

void		/*ARGSUSED*/
tsu_module_setup(mcr)
	int	mcr;
{
	extern int use_mp;

	small_sun4m_sys_setfunc();

	tsunami = 1;
	cache |= (CACHE_PAC | CACHE_PTAG);
	use_mp = 0;

#ifdef	TSUNAMI_PROBE_BUG
	tsunami_probe_bug = 1;
#endif
#ifdef	TSUNAMI_CONTROL_STORE_BUG
	tsunami_control_store_bug = 1;
#endif
#ifdef	TSUNAMI_TLB_FLUSH_BUG
	tsunami_tlb_flush_bug = 1;
#endif
#ifdef  TSUNAMI_CONTROL_READ_BUG
	tsunami_control_read_bug = 1;
#endif

	v_mmu_writepte = tsu_mmu_writepte;
	v_mmu_writeptp = tsu_mmu_writeptp;
	v_mmu_chk_wdreset = tsu_mmu_chk_wdreset;
	v_mmu_getasyncflt = tsu_mmu_getasyncflt;
	v_mmu_handle_ebe = small_sun4m_ebe_handler;
	v_vac_init = tsu_vac_init;
	v_turn_cache_on = tsu_turn_cache_on;
	v_pac_flushall = tsu_pac_flushall;

	/*
	 * Tsunami only has entire and page flush operations.
	 * Since the srmmu_mmu_flush{ctx,rgn,seg,pagectx}
	 * routines have extra code to borrow contexts, we
	 * can save time by mapping these to flushall
	 */
#ifdef TSUNAMI_TLB_FLUSH_BUG
	if (tsunami_tlb_flush_bug) {
		v_mmu_flushpage = tsu_mmu_flushpage;
		v_mmu_flushall = tsu_mmu_flushall;
		v_mmu_flushctx = tsu_mmu_flushall;
		v_mmu_flushrgn = tsu_mmu_flushall;
		v_mmu_flushseg = tsu_mmu_flushall;
		v_mmu_flushpagectx = tsu_mmu_flushall;
		v_cache_flushctx = tsu_mmu_flushall;
		v_cache_flushrgn = tsu_mmu_flushall;
		v_cache_flushseg = tsu_mmu_flushall;
		v_cache_flushpagectx = tsu_mmu_flushall;
	} else {
		v_mmu_flushctx = srmmu_mmu_flushall;
		v_mmu_flushrgn = srmmu_mmu_flushall;
		v_mmu_flushseg = srmmu_mmu_flushall;
		v_mmu_flushpagectx = srmmu_mmu_flushall;
		v_cache_flushctx = srmmu_mmu_flushall;
		v_cache_flushrgn = srmmu_mmu_flushall;
		v_cache_flushseg = srmmu_mmu_flushall;
		v_cache_flushpagectx = srmmu_mmu_flushall;
	}
#else
	v_mmu_flushctx = srmmu_mmu_flushall;
	v_mmu_flushrgn = srmmu_mmu_flushall;
	v_mmu_flushseg = srmmu_mmu_flushall;
	v_mmu_flushpagectx = srmmu_mmu_flushall;
#endif

#ifdef	TSUNAMI_PROBE_BUG
	if (tsunami_probe_bug) {
		/*
		 * Probe operations are slightly broken on tsunami and
		 * require special workarounds.
		 */
		v_mmu_probe = tsu_mmu_probe;
	}
#endif

#ifndef	TSUNAMI_TLB_FLUSH_BUG
	v_cache_flushctx = srmmu_mmu_flushall;
	v_cache_flushrgn = srmmu_mmu_flushall;
	v_cache_flushseg = srmmu_mmu_flushall;
	v_cache_flushpagectx = srmmu_mmu_flushall;
#endif

	nctxs = 64;
}

/*
 * Tsunami's writepte function is simple since it doesn't support MP.
 * We just load the old pte, or in any saved bits, store it, and flush
 * the tlb if the old pte was valid.
 */
tsu_mmu_writepte(pte, value, addr, level, cxn, rmkeep)
	struct pte *pte;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
	u_int rmkeep;
{
	u_int old, *ipte;

	ASSERT((rmkeep & ~PTE_RM_MASK) == 0);
	ipte = (u_int *)pte;
	old = *ipte;
	value |= old & rmkeep;
	*ipte = value;
	if (PTE_ETYPE(old) == MMU_ET_PTE && cxn != -1)
		srmmu_tlbflush(level, addr, cxn);
	return (old & PTE_RM_MASK);
}

/*
 * Tsunami's writeptp function.
 */
void
tsu_mmu_writeptp(ptp, value, addr, level, cxn)
	struct ptp *ptp;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
{
	u_int old;

	old = swapl(value, (u_int *)ptp);
	if (PTE_ETYPE(old) == MMU_ET_PTP && cxn != -1)
		srmmu_tlbflush(level, addr, cxn);
}
