/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ident	"@(#)mmu.c	1.24	92/10/14 SMI"

/*
 * VM - Sun-4c low-level routines.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/buf.h>
#include <sys/user.h>
#include <sys/systm.h>
#include <sys/vm.h>
#include <sys/mman.h>
#include <sys/map.h>
#include <sys/proc.h>

#include <vm/page.h>
#include <vm/seg.h>
#include <vm/as.h>

#include <sys/cmn_err.h>
#include <sys/cpu.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <vm/hat_srmmu.h>
#include <vm/seg_kmem.h>

extern	struct ctx *ctxs;
struct pte mmu_pteinvalid = {
	0,		/* page number */
	0,		/* cacheable */
	0,		/* modified */
	0,		/* referenced */
	0,		/* Access permissions */
	MMU_ET_INVALID	/* pte type */
};

/* Only here for compatibility */

void
mmu_setpte(base, pte)
	caddr_t base;
	struct pte pte;
{
	struct pte tpte = pte;

	/*
	 * Make sure user windows are flushed before
	 * possibly taking a mapping away.
	 */
	if (!pte_valid(&pte))
		flush_user_windows();
	srmmu_pteload(&kas, base, (struct page *)NULL, &pte, PTELD_NOSYNC);
	XCALL_PROLOG
	mmu_flushpage(base);	/* flush translation from all MMUs */
	XCALL_EPILOG
	if (tpte.Cacheable) {
		struct proc *p = curproc;
		struct pte *mypte;

		mypte = (struct pte *)srmmu_ptefind(p->p_as, base);
		if (mypte == (struct pte *)0)
			cmn_err(CE_PANIC, "mmu_setpte: pte not found");

		mmu_writepte(mypte, *(int *)&tpte, base, 3, KCONTEXT,
		    PTE_RM_MASK);
	}
}


void
mmu_getpte(base, ppte)
	caddr_t base;
	struct pte *ppte;
{
	struct pte *mypte;
	struct proc *p;
	u_int save_cnum;
	struct srmmu *srmmu_hat;
	struct ctx *temp_ctx;

	/*
	 * FIXME: does it make sense to simply use mmu_probe
	 * without first setting up the context, under
	 * circumstances where the scheduler is in some
	 * intermediate state.  In 4.1, this would be when
	 * noproc is set.
	 */

	p = curproc;

	/*
	 * If the current process already has a context allocated
	 * to it, then we can save time by using an mmu_probe.
	 * To use the mmu_probe requires temporarly changing to
	 * that process's context if we are currently running in
	 * another context.
	 */
	mutex_enter(&hat_mutex);
	if (p->p_as && p->p_as->a_hat &&
	    ((srmmu_hat = (struct srmmu *)
	    p->p_as->a_hat->hat_data[0]) != NULL) &&
	    ((temp_ctx = srmmu_hat->srmmu_ctx) != NULL)) {
		u_int temp_cnum;

		temp_cnum = temp_ctx->c_num;
		if ((save_cnum = mmu_getctx()) != temp_cnum) {
			mmu_setctxreg(temp_cnum);
			*(u_int *)ppte = mmu_probe(base);
			mmu_setctxreg(save_cnum);
		} else {
			*(u_int *)ppte = mmu_probe(base);
		}
		mutex_exit(&hat_mutex);
		return;
	}

	/*
	 * Well, the process doesn't have a context allocated yet,
	 * so software will have to do the table-walk.
	 */
	mypte = (struct pte *)srmmu_ptefind(p->p_as, base);
	if (mypte == (struct pte *)0)
		/* depends on pte size */
		*(u_int *)ppte = 0;
	else
		mmu_readpte(mypte, ppte);
	mutex_exit(&hat_mutex);

}

void
mmu_getkpte(base, ppte)
	caddr_t base;
	struct pte *ppte;
{
	struct pte *mypte;

	/*
	 * XXX could do this with a probe, but probably
	 * not worth it for this compatibility routine.
	 * Also, not sure whether ASI 0x3 (flush/probe)
	 * will be available on all SRMMU based machines.
	 */
	mutex_enter(&hat_mutex);
	mypte = (struct pte *)srmmu_ptefind((struct as *)&kas, base);
	if (mypte == (struct pte *)NULL)
		/* depends on pte size */
		*(u_int *)ppte = 0;
	else
		mmu_readpte(mypte, ppte);
	mutex_exit(&hat_mutex);

}
