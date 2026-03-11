/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)memerr.c	1.9	92/09/26 SMI"

#include <sys/types.h>
#include <sys/cmn_err.h>
#include <sys/memerr.h>

/*
 * Memory Error handling for sun4d
 */
static void memerr_CE_enable(void);

void
memerr_init(void)
{
	/* xxx */
	memerr_CE_enable();
}

/*
 * Turn on correctable error reporting.
 */
static void
memerr_CE_enable(void)
{
#ifdef notyet
	for (xxx; each MQH; xxx)
		turn_on_ECI();
#endif	/* notyet */
}

u_int	do_memerr_ce_log = 0;

void
memerr_CE_handler(u_int bus)
{
#ifdef notyet
	/* (CE-AR) "Correctable Error Address Register"	 */
	/* (CE-DR) "Correctable Error Data Register"	 */
	if (CE - AR[SBE])
		SWAP_CE - AR, _log_CE - AR_and_CE - DR();
	use_syndrome_to_find_which_bit_was_bad();
	if (ce_hard_analysis_enabled)
		re - read_64 - byte_block_to_see_if_hard_error();
	if (hard)
		replace_ce_page(PA, bit);
	return;
	if (ce_soft_analysis_enabled)
		find_page_on_soft_ce_list();
	increment_CE_count_for_page();
	if (CE_count > threshold)
		replace_ce_page(PA, bit)
			return;
#endif	/* notyet */

	if (do_memerr_ce_log)
		cmn_err(CE_WARN, "CE bus %d", bus);
}

void
memerr_UE_handler(u_int bus)
{
#ifdef notyet
	/* XXX does not know if this was a processor or DVMA access */
	for (all_MQH_chips)
		if (UE - AR[UE])
			SWAP_UE - AR, _log_UE - AR_and_UE - DR();
#endif	/* notyet */

	cmn_err(CE_PANIC, "UE: bus %d", bus);
}

#ifdef SUN4C_NOT
/*
 * Called on unrecoverable memory errors at user level. Send SIGBUS to the
 * current LWP.
 */
memerr_signal(addr)
	caddr_t	addr;
{
	k_siginfo_t	siginfo;
	register proc_t *p = ttoproc(curthread);

	bzero((caddr_t) & siginfo, sizeof (siginfo));
	siginfo.si_signo = SIGBUS;
	siginfo.si_code = FC_HWERR;
	siginfo.si_addr = addr;
	mutex_enter(&p->p_lock);
	sigaddq(p, curthread, &siginfo, KM_NOSLEEP);
	mutex_exit(&p->p_lock);
}
#endif	/* SUN4C_NOT */

#ifdef SUN4M_NOT
int
fix_nc_ecc(efsr, efar0, efar1)
	u_int	efsr, efar0, efar1;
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
	if (pp == (page_t *) NULL) {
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
	struct page	*pp;
{

	hat_pageunload(pp);
	page_destroy(pp, -1);
	cmn_err(CE_WARN, "page %x marked out of service.\n", ptob(pagenum));
}
#endif	/* SUN4M_NOT */
