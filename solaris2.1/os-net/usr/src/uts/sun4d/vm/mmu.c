/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)mmu.c	1.22	92/09/03 SMI"

#include <sys/types.h>
#include <sys/param.h>
#include <sys/pte.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/hat_srmmu.h>
#include <vm/seg_kmem.h>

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

	/*
	 * Make sure user windows are flushed before
	 * possibly taking a mapping away.
	 */
	if (!pte_valid(&pte))
		flush_user_windows();

	mutex_enter(&hat_mutex);

	srmmu_pteload(&kas, base, (struct page *)NULL, &pte, PTELD_NOSYNC);

	mutex_exit(&hat_mutex);
}

void
mmu_getpte(base, ppte)
	caddr_t base;
	struct pte *ppte;
{
	union ptpe pte;

	mutex_enter(&hat_mutex);

	if (srmmu_xlate(-1, base, NULL, &pte, NULL))
		*ppte = pte.pte;

	mutex_exit(&hat_mutex);
}

void
mmu_getkpte(base, ppte)
	caddr_t base;
	struct pte *ppte;
{
	mmu_getpte(base, ppte);
}
