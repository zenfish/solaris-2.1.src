/*
 * Copyright (c) 1989, 1990, 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)hat_srmmu.c	1.94	92/10/14 SMI"

/*
 * VM - Hardware Address Translation management.
 *
 * This file implements the machine specific hardware translation
 * needed by the VM system.  The machine independent interface is
 * described in <vm/hat.h> while the machine dependent interface
 * and data structures are described in <vm/hat_srmmu.h>.
 *
 * The hat layer manages the address translation hardware as a cache
 * driven by calls from the higher levels in the VM system.  Nearly
 * all the details of how the hardware is managed shound not be visable
 * about this layer except for miscellanous machine specific functions
 * (e.g. mapin/mapout) that work in conjunction with this code.  Other
 * than a small number of machine specific places, the hat data
 * structures seen by the higher levels in the VM system are opaque
 * and are only operated on by the hat routines.  Each address space
 * contains a struct hat and a page contains an opaque pointer which
 * is used by the hat code to hold a list of active translations to
 * that page.
 *
 * Hardware address translation routines for the SPARC(tm) Reference MMU.
 */

#include <sys/types.h>
#include <sys/systm.h>
#include <sys/mman.h>
#include <sys/sysmacros.h>
#include <sys/machparam.h>
#include <sys/vtrace.h>
#include <sys/kma.h>

#include <sys/kmem.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/cmn_err.h>
#include <sys/devaddr.h>
#include <sys/cpu.h>
#include <sys/cpuvar.h>
#include <sys/debug.h>

#include <vm/hat.h>
#include <vm/hat_srmmu.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/page.h>
#include <vm/devpage.h>
#include <vm/seg_kp.h>
#include <vm/rm.h>

extern int viking_ropte_bug;		/* sigh */

/*
 * Public function and data referenced by this hat
 */
extern struct	hatops	*sys_hatops;
extern		u_int	vac_mask;
extern		int	mmu_slowflush;	/* only use page flushes if set */

/*
 * Private vm_hat data structures.
 */
static struct srmmu	*srmmufree;	/* free srmmus */
static struct srmmu	*srmmufreel1;	/* free srmmus with l1s */
static struct srmmu	*srmmulru;	/* lru of allocated srmmus */
static struct ctx	*ctxhand;	/* hand for allocating contexts */
static struct ptbl	*ptblhand;	/* hand for page table alloc */
static struct ptbl	*ptblmax;	/* last page table open for alloc */
static u_short		ptbl_freelist;	/* page table free list */
static int		static_ctx;	/* are ctxs bound to srmmus? */

static void	srmmu_pteunload(struct ptbl *, struct pte *, int);
static void	srmmu_ptesync(struct page *, struct pte *, int);
static void	srmmu_ptblempty(struct ptbl *);
static void	srmmu_ptbllink(struct ptbl *, struct as *, caddr_t, int);
static void 	srmmu_ptblunlink(struct ptbl *, struct as *, int, caddr_t);
static void	srmmu_ptblfree(struct ptbl *);
static struct ptbl *srmmu_ptblalloc();
static struct pte *srmmu_ptealloc(struct as *, caddr_t);
static void	srmmu_getctx(struct as *);
static void	srmmu_l1alloc(struct srmmu *);
static void	srmmu_l1setup(struct srmmu *);
static void	srmmu_l2inval(struct as *, caddr_t);
static void	srmmu_l3inval(struct as *, caddr_t);
static void	srmmu_onlist(struct srmmu **, struct srmmu *);
static void	srmmu_offlist(struct srmmu **, struct srmmu *);
static void	srmmu_allocdata();

/*
 * Semi-private data
 */
struct srmmu	*srmmus, *esrmmus;
struct ctx	*ctxs, *ectxs;		/* used by <machine/mmu.c> */
struct ptbl	*ptbls, *eptbls;	/* the page table array */
struct pte	*ptes, *eptes;		/* the pte array */
struct l1pt	*l1pts, *el1pts;	/* the l1 page tables */
struct hment	*hments, *ehments;	/* the hments array */
struct ptp	*contexts, *econtexts;	/* The hardware context table */
u_int		nctxs = 0;		/* total number of contexts */
u_int		nl1pts = 0;		/* total number of l1 page tables */
u_int		npts = 0;		/* total number of page tables */
u_int		nsrmmus = 0;		/* total number of srmmu structs */
u_int		pts_addr;		/* physical address of page tables */
u_int		l1pts_addr;		/* physical address of l1 page tables */

#ifdef HAT_DEBUG
u_int load_debug = 0;
u_int prot_debug = 0;
u_int find_debug = 0;
u_int alloc_debug = 0;
u_int unload_debug = 0;
u_int setup_debug = 0;
u_int ptbl_debug = 0;
#endif

/*
 * In almost ALL parts of the HAT layer we have avoided using a
 * capture-release protocol when changing mappings and flushing the
 * caches, since the routine, hat_update_ptes() protects us from races
 * where other CPUs could be accessing a mapping while we are changing
 * that very same mapping.
 *
 * However, there is still one part which seems to require
 * capture-release: the VAC code for changing mappings from either
 * cached to uncached or cached to invalid when loading a new mapping
 * to a page would cause a cache consistency problem.  For experimental
 * purposes, one can try enabling the following variable to avoid using
 * capture-release even there.
 *
 * NOTE: WHEN CAPTURE-RELEASE IS NOT USED, IT IS NECESSARY TO
 * UNLOAD ALL MAPPINGS TO A PAGE BEFORE ANY OF THESE MAPPINGS BECOME
 * VALID AND UNCACHEABLE.  IN OTHER WORDS, YOU CAN'T SIMPLY TAKE EACH
 * MAPPING ONE AT A TIME AND MAKE IT GO FROM CACHEABLE TO INVALID TO
 * UNCACHEABLE.  OTHERWISE, MP CACHE CONSISTENCY WOULD BE BROKEN
 * BECAUSE ONE CPU COULD HAVE A CACHABLE MAPPING AND ANOTHER CPU
 * COULD HAVE AN UNCACHEABLE MAPPING.
 */
u_int avoid_capture_release = 0;

/*
 * Global data
 */
extern struct as kas;			/* kernel's address space */
struct ctx *kctx;			/* kernel's context */
struct l1pt *kl1pt;			/* kernel's l1 page table */
struct srmmu *ksrmmu;			/* kernel's srmmu struct */

#define	VAC_ALIGNED(a1, a2) ((((u_int)(a1) ^ (u_int)(a2)) & vac_mask) == 0)

/* XXX - should be in header file */
#define	PTE_RM_SHIFT 5

extern struct pte *L1PT_pte, *L1PT_pte2;

static void		srmmu_init();
static void		srmmu_alloc();
struct as *		srmmu_setup();
static void		srmmu_free();
static void		srmmu_swapin();
static void		srmmu_swapout();
static int		srmmu_dup();

static void		srmmu_memload();
static void		srmmu_devload();
void			srmmu_unlock();
static faultcode_t	srmmu_fault();
static int		srmmu_probe(struct hat *, struct as *, caddr_t);

void			srmmu_chgprot();
void			srmmu_unload();
static void		srmmu_sync();

void			srmmu_pageunload();
void			srmmu_pagesync();
void			srmmu_pagecachectl();

u_int			srmmu_getkpfnum();
u_int			srmmu_getpfnum();

void			srmmu_map();


struct hatops srmmu_hatops = {
	srmmu_init,
	srmmu_alloc,
	srmmu_setup,
	srmmu_free,
	srmmu_dup,
	srmmu_swapin,
	srmmu_swapout,
	srmmu_memload,
	srmmu_devload,
	srmmu_unlock,
	srmmu_fault,
	srmmu_chgprot,
	srmmu_unload,
	srmmu_sync,
	srmmu_pageunload,
	srmmu_pagesync,
	srmmu_pagecachectl,
	srmmu_getkpfnum,
	srmmu_getpfnum,
	srmmu_map,
	srmmu_probe
};

/*
 * Initialize the hardware address translation structures.
 * Called by startup() after the vm structures have been allocated
 * and mapped in.
 */
void
srmmu_init()
{
	register struct ptbl	*ptbl;
	register struct ctx	*ctx;
	register struct srmmu	*srmmu;
	register struct l1pt	*l1pt;
	int i;

	ASSERT(MUTEX_HELD(&hat_mutex));

	/*
	 * allocate srmmu data structures
	 * (this used to be in startup())
	 */
	srmmu_allocdata();

	/*
	 * All the arrays were zero filled in startup(), so there is no
	 * need to initialize them here (luckily 0 is an invalid pte).
	 */
	kctx = &ctxs[KCONTEXT];
	kctx->c_as = &kas;
	i = 0;
	for (ctx = ctxs; ctx < ectxs; ctx++)
		ctx->c_num = i++;

	/*
	 * If we have more contexts than srmmus, then bind the two together
	 * here.  This will always be true for viking, probably will be true
	 * for ross, and will never be true for tsunami.
	 */
	if (nsrmmus <= nctxs) {
		static_ctx = 1;
		ctx = ctxs + 1;
	} else
		static_ctx = 0;
	ksrmmu = srmmus;
	ksrmmu->srmmu_ctx = kctx;
	ksrmmu->srmmu_l1pt = kl1pt;
	ksrmmu->srmmu_l1pa = va_to_pa(kl1pt);
	ksrmmu->srmmu_l2pts = ksrmmu->srmmu_l3pts = PTBL_NULL;
	ksrmmu->srmmu_cpusran = 1;
	ksrmmu->srmmu_invptp = NULL;
	l1pt = l1pts + 1;
	for (srmmu = srmmus + 1; srmmu < esrmmus; srmmu++) {
		if (static_ctx)
			srmmu->srmmu_ctx = ctx++;
		if (l1pt < el1pts) {
			srmmu->srmmu_l1pa = va_to_pa((caddr_t)l1pt);
			srmmu->srmmu_l1pt = l1pt++;
			srmmu_onlist(&srmmufreel1, srmmu);
		} else
			srmmu_onlist(&srmmufree, srmmu);
		srmmu->srmmu_l2pts = srmmu->srmmu_l3pts = PTBL_NULL;
		srmmu->srmmu_invptp = NULL;
	}

	/*
	 * The first NUM_LOCKED_CTXS (0, .. NUM_LOCKED_CTXS-1)
	 * contexts are always locked, so we start allocating
	 * contexts at the context whose number is NUM_LOCKED_CTXS.
	 */
	ctxhand = &ctxs[NUM_LOCKED_CTXS];

	/*
	 * Initialize the page table clock hand.
	 */
	ptblhand = ptbls;
	/*
	 * Link all the ptbls into the free list.  Note that the fact that
	 * they end up on the free list in reverse order is counted on later
	 * when the kernel ptbls are allocated.
	 */
	ptbl_freelist = PTBL_NULL;
	for (ptbl = ptbls; ptbl < eptbls; ptbl++) {
		ptbl->ptbl_next = ptbl_freelist;
		ptbl_freelist = ptbltonum(ptbl);
	}

	sys_hatops = &srmmu_hatops;
}

/*
 * Allocate a level-1 page table for this address space.
 * Initialize it so that it has the kernel mappings.
 */
void
srmmu_alloc(hat, as)
	register struct hat *hat;
	register struct as *as;
{
	struct srmmu *srmmu;
	struct ctx *ctx;

	if (as == &kas) {
		hat->hat_data[0] = (u_int)ksrmmu;
		return;
	}

	mutex_enter(&hat_mutex);
	/*
	 * Move the 1st free srmmu onto the lru list.
	 */
	if (srmmufreel1 != NULL) {
		srmmu = srmmufreel1;
		srmmu_offlist(&srmmufreel1, srmmu);
		if (static_ctx)
			srmmu_l1setup(srmmu);
	} else if (srmmufree != NULL) {
		srmmu = srmmufree;
		srmmu_offlist(&srmmufree, srmmu);
		if (static_ctx) {
			ctx = srmmu->srmmu_ctx;
			mmu_writeptp(&contexts[ctx->c_num],
			    PTPOF(ksrmmu->srmmu_l1pa), NULL, 0, -1);
		}
	} else {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_alloc");
	}
	srmmu_onlist(&srmmulru, srmmu);

	hat->hat_data[0] = (u_int)srmmu;
	srmmu->srmmu_cpusran = 0;
	srmmu->srmmu_l3pts = PTBL_NULL;
	srmmu->srmmu_l2pts = PTBL_NULL;
	mutex_exit(&hat_mutex);
}

/*
 * Free all the translation resources for the specified address space.
 * Called from as_free when an address space is being destroyed.
 */
void
srmmu_free(hat, as)
	register struct hat *hat;
	register struct as *as;
{
	register struct ptbl *ptbl;
	register struct srmmu *srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	register struct ctx *ctx = srmmu->srmmu_ctx;

	ASSERT(MUTEX_HELD(&hat_mutex));

	if (srmmu->srmmu_lockcnt != 0) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_free");
	}

	/* Switch to kernel context */
	mmu_setctxreg(KCONTEXT);

	/*
	 * Invalidate the root ptp, and temporarily NULL srmmu_ctx so we
	 * don't flush each page in srmmu_ptblempy.
	 */
	if (!mmu_slowflush && ctx != NULL) {
		mmu_writeptp(&contexts[ctx->c_num],
		    PTPOF(ksrmmu->srmmu_l1pa), NULL, 0, ctx->c_num);
		srmmu->srmmu_ctx = NULL;
	}

	/*
	 * Release all the page tables owned by the address space.
	 * note that freeing a last 3rd level pt pointer in
	 * a 2nd level pt causes the 2nd level pt
	 * to be freed, and that freeing the last 2nd level pt in a 1st
	 * level pt causes the 1st level pt to be freed
	 */
	while (ptbl = numtoptbl(srmmu->srmmu_l3pts))
		srmmu_ptblempty(ptbl);
	if (srmmu->srmmu_l3pts != PTBL_NULL ||
	    srmmu->srmmu_l2pts != PTBL_NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_free: srmmu: %x", srmmu);
	}

	/*
	 * Disassociate the ctx from its as.
	 * Reclaim the ctx to the srmmu if they're static.
	 */
	if (ctx != NULL) {
		ctx->c_as = NULL;	/* This frees the context */
		if (static_ctx)
			srmmu->srmmu_ctx = ctx;
		else if (mmu_slowflush) {
			mmu_writeptp(&contexts[ctx->c_num],
			    PTPOF(ksrmmu->srmmu_l1pa), NULL, 0,
			    ctx->c_num);
			srmmu->srmmu_ctx = NULL;
		}
	}
	srmmu->srmmu_cpusran = 0;

	/*
	 * Put the srmmu on the appropriate free list.
	 */
	srmmu_offlist(&srmmulru, srmmu);
	if (srmmu->srmmu_l1pt != NULL)
		srmmu_onlist(&srmmufreel1, srmmu);
	else
		srmmu_onlist(&srmmufree, srmmu);
}

/*
 * For now, we do not duplicate the level-1 page table when
 * we are duplicating address spaces.  Rather, we let the
 * forked process fault in the mappings that the parent process
 * had.
 */
int
srmmu_dup(hat, as, newas)
	register struct hat *hat;
	register struct as *as;
	register struct as *newas;
{
	return (0);
}

/*
 * Set up any translation structures, for the specified address space,
 * that are needed or preferred when the process is being swapped in.
 */
void
srmmu_swapin(as)
	struct as *as;
{
}

/*
 * Free all of the translation resources, for the specified address space,
 * that can be freed while the process is swapped out. Called from as_swapout.
 */
void
srmmu_swapout(hat, as)
	struct as *as;
{
}

/*
 * Set up addr to map to page pp with protection prot.
 */
void
srmmu_memload(hat, as, addr, pp, prot, flags)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
	struct page *pp;
	u_int prot;
	int flags;
{
	struct pte ptpe;

	ASSERT(se_assert(&pp->p_selock));
	ASSERT(MUTEX_HELD(&hat_mutex));

	srmmu_mempte(pp, prot, &ptpe, addr);
	srmmu_pteload(as, addr, pp, &ptpe, flags);
}

/*
 * Cons up a struct pte using the device's pf bits and protection
 * prot to load into the hardware for address addr; treat as minflt.
 */
void
srmmu_devload(hat, as, addr, dp, pf, prot, flags)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
	devpage_t *dp;
	u_int pf;
	u_int prot;
	int flags;
{
	union	ptpe ptpe;

	ASSERT(MUTEX_HELD(&hat_mutex));

	ptpe.ptpe_int = MMU_STD_INVALIDPTP;
	ptpe.pte.PhysicalPageNumber = pf;
	ptpe.pte.AccessPermissions = srmmu_vtop_prot(addr, prot);
	ptpe.pte.Cacheable = pf_is_memory(pf);
	ptpe.pte.EntryType = MMU_ET_PTE;

	srmmu_pteload(as, addr, (struct page *)dp, (struct pte *)&ptpe, flags);
}

/*
 * Release one hardware address translation lock on the given address.
 * This means decrementing the keep count on the page table.
 */
void
srmmu_unlock(hat, as, addr)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
{
	register struct pte *ptpe;
	register struct ptbl *ptbl;
	struct pte tpte;
	struct as *oas;
	struct srmmu *srmmu;

	ASSERT(MUTEX_HELD(&hat_mutex));

	srmmu = (struct srmmu *)hat->hat_data[0];

	/*
	 * can't be preempted while temporarily changing contexts
	 * possible optimzation check after hat_setup:
	 *	if (oas == NULL)
	 *		kpreempt_enable();
	 * [if we didn't change contexts or were in the kernels
	 * context, we can be preempted]
	 */
	kpreempt_disable();

	oas = srmmu_setup(as, HAT_ALLOC);
	ptpe = (struct pte *)srmmu_ptefind(as, addr);
	if (ptpe == (struct pte *)NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_unlock: null ptpe");
	}

	/*
	 * If the address was mapped, we need to unlock
	 * the page table it resides in.
	 */
	mmu_readpte(ptpe, &tpte);
	if (pte_valid(&tpte)) {
		ASSERT(as == &kas || srmmu->srmmu_lockcnt > 0);
		if (as != &kas)
			srmmu->srmmu_lockcnt--;
		srmmu_unlock_ptbl(ptetoptbl(ptpe));
	}

	if (oas != NULL)
		(void) srmmu_setup(oas, HAT_DONTALLOC);

	kpreempt_enable();
}

/*
 * Unlock a ptbl.  Decrements the keepcnt, and cleans up after
 * things that might have been left in a strange state.
 *
 * VAC only:
 * Check to see if we now can cache any non-cached pages.  For now, we
 * use the simple minded algorithm and just unload any of the locked
 * translations if the corresponding page is currently marked as
 * non-cachable.  This situation doesn't happen all the much, so the
 * efficency doesn't have to be all that great.
 */
srmmu_unlock_ptbl(ptbl)
	register struct ptbl *ptbl;
{
	ASSERT(MUTEX_HELD(&hat_mutex));

	if (ptbl->ptbl_lockcnt < 1) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_unlock_ptbl: ptbl %x not locked",
			ptbl);
	}

	ptbl->ptbl_lockcnt--;

	if ((cache & CACHE_VAC) && ptbl->ptbl_lockcnt == 0) {
		register struct pte *apte;
		register struct hment *ahme;
		register int cnt;
		struct page *pp;

		/* get the first pte for this ptbl */
		apte = ptbltopte(ptbl);
		ahme = ptetohme(apte);
		for (cnt = 0; cnt < NL3PTEPERPT; cnt++, apte++, ahme++) {
			if (ahme->hme_valid &&
			    (pp = ahme->hme_page) != NULL && PP_ISTNC(pp)) {
				srmmu_pteunload(ptbl, apte, HAT_RMSYNC);
			}
		}
	}
}

faultcode_t
srmmu_fault(hat, addr)
	struct hat *hat;
	caddr_t addr;
{
	return (FC_NOMAP);
}

/*
 * This array maps the pte access permissions field to an 'ls -l' style
 * bit mask of the permissions it grants.  The 1st set is for the kernel,
 * and the 2nd set is for the users.
 */
u_int	srmmu_perms[] = {
	044,			/* r--r-- */
	066,			/* rw-rw- */
	055,			/* r-xr-x */
	077,			/* rwxrwx */
	011,			/* --x--x */
	064,			/* rw-r-- */
	050,			/* r-x--- */
	070			/* rwx--- */
};

/*
 * Perform the appropriate flush for the particular
 * level using the supplied address and context.
 */
srmmu_tlbflush(level, addr, cxn)
	int level;
	caddr_t addr;
	u_int cxn;
{
	if (level == 3)
		mmu_flushpagectx(addr, cxn);
	else if (level == 2)
		mmu_flushseg(addr, cxn);
	else if (level == 1)
		mmu_flushrgn(addr, cxn);
	else if (level == 0)
		mmu_flushctx(cxn);
	else {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_tlbflush: bad level %x", level);
	}
}

/*
 * Perform the appropriate flush for the particular
 * level using the supplied address and context.
 */
srmmu_vacflush(level, addr, cxn)
	int level;
	caddr_t addr;
	u_int cxn;
{
	if (level == 3)
		cache_flushpagectx(addr, cxn);
	else if (level == 2)
		cache_flushseg(addr, cxn);
	else if (level == 1)
		cache_flushrgn(addr, cxn);
	else if (level == 0)
		cache_flushctx(cxn);
	else {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_vacflush: bad level %x", level);
	}
}

/*
 * Change the protections in the virtual address range
 * given to the specified virtual protection.  If vprot is ~PROT_WRITE,
 * then remove write permission, leaving the other
 * permissions unchanged.  If vprot is ~PROT_USER, remove user permissions.
 */
static void
srmmu_chgprot(as, addr, len, vprot)
	struct as *as;
	caddr_t addr;
	u_int len;
	u_int vprot;			/* virtual page protections */
{
	register caddr_t a, ea;
	register struct pte *ptpe = NULL;
	register u_int pprot, newprot;
	register struct as *oas;
	struct pte old;
	struct srmmu *srmmu;
	struct ctx *ctx;
	int cxn;

	ASSERT(MUTEX_HELD(&hat_mutex));

	/*
	 * Make sure there is a context set up for the address space.
	 */
#ifdef HAT_DEBUG
	if (prot_debug)
		cmn_err(CE_CONT,
			"srmmu_chgprot: as %x addr %x len %x vprot %x\n",
			as, addr, len, vprot);
#endif

	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	ctx = srmmu->srmmu_ctx;
	cxn = ctx ? ctx->c_num : -1;
        /*
	 * can't be preempted while temporarily changing contexts
	 */
	kpreempt_disable();

	oas = srmmu_setup(as, HAT_ALLOC);

	/*
	 * Convert the virtual protections to physical ones. We can do
	 * this once with the first address because the kernel won't be
	 * in the same segment with the user, so it will always be
	 * one or the other for the entire length. If vprot is ~PROT_WRITE,
	 * turn off write permission.
	 */
	if (vprot != ~PROT_USER && vprot != ~PROT_WRITE)
		pprot = srmmu_vtop_prot(addr, vprot);
	for (a = addr, ea = addr + len; a < ea; a += MMU_PAGESIZE) {
		if (ptpe == NULL ||
		    ((u_int)a & (L3PTSIZE - 1)) < MMU_PAGESIZE) {
			ptpe = (struct pte *)srmmu_ptefind(as, a);
			/*
			 * If there is no page table, move the address up
			 * to the start of the next page table to avoid
			 * searching a bunch of invalid ptes.
			 */
			if (ptpe == NULL) {
				a = (caddr_t)((u_int)a & ~(L3PTSIZE - 1)) +
				    L3PTSIZE - MMU_PAGESIZE;
				continue;
			}
		} else
			ptpe++;
		mmu_readpte(ptpe, &old);
		if (!pte_valid(&old))
			continue;
		if (vprot == ~PROT_WRITE) {
			switch (old.AccessPermissions) {
			case MMU_STD_SRWURW:
			case MMU_STD_SRWXURWX:
			case MMU_STD_SRWUR:
				pprot = MMU_STD_SRUR;
				newprot = 1;
				break;
			case MMU_STD_SRWX:
				pprot = MMU_STD_SRX;
				newprot = 1;
				break;
			case MMU_STD_SRUR:
			case MMU_STD_SRXURX:
			case MMU_STD_SXUX:
			case MMU_STD_SRX:
				newprot = 0;
				break;
			}
		} else if (vprot == ~PROT_USER) {
			switch (old.AccessPermissions) {
			case MMU_STD_SRWURW:
			case MMU_STD_SRWXURWX:
			case MMU_STD_SRWUR:
				pprot = MMU_STD_SRWX;
				newprot = 1;
				break;
			case MMU_STD_SRUR:
			case MMU_STD_SXUX:
			case MMU_STD_SRXURX:
				pprot = MMU_STD_SRX;
				newprot = 1;
				break;
			case MMU_STD_SRWX:
			case MMU_STD_SRX:
				newprot = 0;
				break;
			}
		} else if (old.AccessPermissions != pprot)
			newprot = 1;
		else
			newprot = 0;
		if (newprot) {
			old.AccessPermissions = pprot;
			/*
			 * XXX -- Currently we are assuming that this is
			 * always a level 3 mapping.  We should probably
			 * have a way of srmmu_ptefind returning an
			 * indication of the level of the PTE, so we can
			 * set a variable level here.
			 */
			(void) mmu_writepte(ptpe, *(u_int *)&old, a, 3, cxn,
					    PTE_RM_MASK);
		}
	}

	if (oas != NULL)
		(void) srmmu_setup(oas, HAT_DONTALLOC);

	kpreempt_enable();
}

/*
 * Unload all the mappings in the range [addr..addr+len).
 * addr and len must be MMU_PAGESIZE aligned.
 */
void
srmmu_unload(as, addr, len)
	struct	as *as;
	caddr_t	addr;
	u_int	len;
{
	register struct pte *pte, *lastpte;
	register struct hment *hme;
	register struct ptbl *ptbl;
	register u_int span;
	struct pte tpte;
	struct as *oas;
	struct srmmu *srmmu;

	ASSERT(MUTEX_HELD(&hat_mutex));

#ifdef HAT_DEBUG
	if (unload_debug)
		cmn_err(CE_CONT, "srmmu_unload: as %x addr %x len %x\n",
			as, addr, len);
#endif

	srmmu = (struct srmmu *)as->a_hat->hat_data[0];

	/*
	 * can't be preempted while temporarily changing contexts
	 */
	kpreempt_disable();

	oas = srmmu_setup(as, HAT_ALLOC);
	for (; len != 0; addr += span, len -= span) {
		/*
		 * If the unmapped region covers an entire page table,
		 * save some flushing by blasting page tables instead
		 * of one page at a time.
		 */
		if (!mmu_slowflush &&
		    ((u_int)addr & L2PTOFFSET) == 0 && len >= L2PTSIZE) {
			srmmu_l2inval(as, addr);
			span = L2PTSIZE;
			continue;
		}
		if (!mmu_slowflush &&
		    ((u_int)addr & L3PTOFFSET) == 0 && len >= L3PTSIZE) {
			srmmu_l3inval(as, addr);
			span = L3PTSIZE;
			continue;
		}
		span = MIN(len, L3PTSIZE - ((u_int)addr & L3PTOFFSET));
		pte = (struct pte *)srmmu_ptefind(as, addr);
		if (pte == NULL)
			continue;
		ptbl = ptetoptbl(pte);
		hme = ptetohme(pte);
		lastpte = pte + mmu_btop(span);
		while (pte < lastpte) {
			mmu_readpte(pte, &tpte);
			if (pte_valid(&tpte)) {
				if (!hme->hme_valid) {
					mutex_exit(&hat_mutex);
					cmn_err(CE_PANIC,
						"srmmu_unload: invalid hme");
				}
				if (hme->hme_nosync) {
					ASSERT(as == &kas ||
						srmmu->srmmu_lockcnt > 0);
					if (as != &kas)
						srmmu->srmmu_lockcnt--;
					ptbl->ptbl_lockcnt--;
					srmmu_pteunload(ptbl, pte, HAT_NOSYNC);
				} else
					srmmu_pteunload(ptbl, pte, HAT_RMSYNC);
			} else if (hme->hme_valid || hme->hme_next != NULL ||
				    hme->hme_page != NULL) {
				mutex_exit(&hat_mutex);
				cmn_err(CE_PANIC, "srmmu_unload: bad hme");
			}
			pte++, hme++;
		}
	}

	if (oas != NULL)
		(void) srmmu_setup(oas, HAT_DONTALLOC);
	kpreempt_enable();
}

/*
 * Unload all the hardware translations that map page `pp'.
 */
static void
srmmu_pageunload(pp, hme)
	struct page *pp;
	struct hment *hme;
{
	struct pte *pte;
	struct ptbl *ptbl;

	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(se_assert(&pp->p_selock));

	pte = hmetopte(hme);
	ptbl = ptetoptbl(pte);
	srmmu_pteunload(ptbl, pte, HAT_RMSYNC);
}

/*
 * Get all the hardware dependent attributes for a page struct
 */
static void
srmmu_pagesync(pp, hme, clearflag)
	struct page *pp;
	struct hment *hme;
	u_int clearflag;
{
	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(se_assert(&pp->p_selock));

	srmmu_ptesync(pp, hmetopte(hme),
	    clearflag ? HAT_RMSYNC : HAT_RMSTAT);
}

/*
 * Returns a page frame number for a given kernel virtual address.
 *
 * Return -1 to indicate an invalid mapping (needed by kvtoppid)
 */
u_int
srmmu_getkpfnum(addr)
	caddr_t	addr;
{
	union ptpe	ptpe;

	ASSERT(MUTEX_HELD(&hat_mutex));

	ptpe.ptpe_int = mmu_probe(addr);
	return ((ptpe.pte.EntryType == MMU_ET_PTE) ?
		ptpe.pte.PhysicalPageNumber : -1);
}

/*
 * Returns a page frame number for a given use virtual address.
 */
u_int
srmmu_getpfnum(as, addr)
	struct as *as;
	caddr_t	addr;
{
	union ptpe	ptpe;
	struct as	*oas;

	ASSERT(MUTEX_HELD(&hat_mutex));

	/*
	 * can't be preempted while temporarily changing contexts
	 */
	kpreempt_disable();

	oas = srmmu_setup(as, HAT_ALLOC);
	ptpe.ptpe_int = mmu_probe(addr);

	if (oas != NULL)
		(void) srmmu_setup(oas, HAT_DONTALLOC);

	kpreempt_enable();

	return ((ptpe.pte.EntryType == MMU_ET_PTE) ?
		ptpe.pte.PhysicalPageNumber : NULL);
}

static void
srmmu_pagecachectl(pp, hme, flag)
	struct page *pp;
	struct hment *hme;
	u_int flag;
{

	ASSERT(se_assert(&pp->p_selock));
	ASSERT(MUTEX_HELD(&hat_mutex));

	/*
	 * ignore on pacs until spam.
	 */
	if (!(cache & CACHE_VAC))
		return;
	CAPTURE_CPUS
	srmmu_ptesync(pp, hmetopte(hme), HAT_NCSYNC);
	RELEASE_CPUS
}

/*
 * For compatability with AT&T and later optimizations
 */
static void
srmmu_map()
{
}

/*
 * End of machine independent interface routines.
 *
 * The next few routines implement some machine dependent functions
 * needed for the SRMMU. Note that each hat implementation can define
 * whatever additional interfaces make sense for that machine. These
 * routines are defined in <machine/vm_hat.h>.
 *
 * Start machine specific interface routines.
 */


/*
 * This routine is called for kernel initialization to cause a page table
 * to be allocated for the given address, locked, and linked into the
 * kernel address space.
 */
struct ptbl *
srmmu_ptblreserve(addr, lvl)
	caddr_t	addr;
	int	lvl;
{
	register struct ptbl *ptbl;

	ASSERT(MUTEX_HELD(&hat_mutex));

	ptbl = srmmu_ptblalloc();
	srmmu_ptbllink(ptbl, &kas, addr, lvl);
	ptbl->ptbl_keep = 1;
	/*
	 * Reduce end of page table search to the ptbl before this one.
	 * We can do this because all the kernel ptbl's are allocated
	 * in reverse order at boot time.
	 */
	ptblmax = ptbl - 1;

	return (ptbl);
}

/*
 * Called by UNIX during pagefault to insure the level 1 page table
 * has been initialized.
 */
static struct as *
srmmu_setup(as, allocflag)
	register struct as *as;
	int	allocflag;	/* XXX not used */
{
	register struct srmmu	*srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	register struct ctx	*ctx;
	struct as *oas;

	ASSERT(MUTEX_HELD(&hat_mutex));

	ctx = srmmu->srmmu_ctx;
	oas = (&ctxs[(mmu_getctx())])->c_as;
	if (oas == as)
		oas = NULL;

	if (as == &kas)
		return (oas);

	/*
	 * Maintain the lru list bu removing srmmu from its present place
	 * on the list, and moving it to the front.
	 */
	if (srmmu != srmmulru) {
		srmmu_offlist(&srmmulru, srmmu);
		srmmu_onlist(&srmmulru, srmmu);
	}

	/*
	 * Allocate a ctx and an l1pt to the srmmu, if it doesn't have them
	 * already.
	 */
	if (ctx == NULL) {
		/*
		 * Get a context, and flush the MMU's
		 * past info cached for this context.
		 * also, set up the hardware context
		 * entry.
		 */
		if (allocflag) {
			srmmu_getctx(as);
			ctx = srmmu->srmmu_ctx;
			if (srmmu->srmmu_l1pt != NULL)
				srmmu_l1setup(srmmu);
		}
	} else if (static_ctx && ctx->c_as == NULL)
		ctx->c_as = as;

	if (srmmu->srmmu_l1pt == NULL && allocflag)
		srmmu_l1alloc(srmmu);

	/* Now set the root pointer */
	if (ctx != NULL)
		mmu_setctxreg(ctx->c_num);

	return (oas);
}

/*
 * Loads the pte for the given address with the given pte. Also sets it
 * up as a mapping for page pp, if there is one.  The keep count of the
 * page table is incremented if the translation is to be locked.
 */
void
srmmu_pteload(as, addr, pp, pte, flags)
	struct	as *as;
	caddr_t	addr;
	struct	page *pp;
	struct	pte *pte;
	int	flags;
{
	register union ptpe *ptpe;
	register struct ptbl *ptbl;
	register struct hment *hme;
	struct pte old;
	struct as *oas;
	struct srmmu *srmmu;
	struct ctx *ctx;
	int remap, cxn;
	u_int   pfnum = pte->PhysicalPageNumber;

	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(as != NULL);

	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	ctx = srmmu->srmmu_ctx;
	cxn = ctx ? ctx->c_num : -1;

        /*
	 * can't be preempted while temporarily changing contexts
	 */
	kpreempt_disable();

	/*
	 * Make sure there is a context set up for the address space.
	 */
	oas = srmmu_setup(as, HAT_ALLOC);

	/*
	 * If it's a kernel address, the page table should already exist.
	 * Otherwise we may have to create one.
	 */
	ptpe = (union ptpe *)srmmu_ptealloc(as, addr);
	if (ptpe == (union ptpe *)NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_pteload: null ptpe");
	}

	ptbl = ptetoptbl(&ptpe->pte);
	hme = ptetohme(&ptpe->pte);

	ASSERT(hme->hme_next != hme);

	mmu_readpte(ptpe, &old);
	if (pp != NULL) {
		pte->Cacheable = !(PP_ISNC(pp));
		remap = pte_valid(&old);
		ASSERT(remap ? hme->hme_valid != 0 : 1);
		if (remap &&
		    old.PhysicalPageNumber != pte->PhysicalPageNumber) {
			mutex_exit(&hat_mutex);
			cmn_err(CE_PANIC,
			    "srmmu_pteload: remap page (ptpe: %x, pte: %x)",
			    ptpe, pte);
		}
	} else {
		if (cache & CACHE_VAC)
		/* We are loading up a translation without a page struct */
			pte->Cacheable = 0;
	}

	/*
	 * Increment the valid count if old one wasn't loaded.
	 */
	if (hme->hme_valid == 0) {
		ASSERT(old.EntryType == MMU_ET_INVALID);
		ptbl->ptbl_validcnt++;
	}
	ASSERT(!remap ? hme->hme_next == NULL : 1);

	ASSERT(ptbl->ptbl_validcnt >= 0 && ptbl->ptbl_validcnt <= NL3PTEPERPT);

	/*
	 * If we need to lock, increment the keep count.
	 */
	if (flags & PTELD_LOCK) {
		if (as != &kas)
			srmmu->srmmu_lockcnt++;
		ptbl->ptbl_lockcnt++;
	}

	/*
	 * If we are reloading the same pte (ignoring ref & mod bits),
	 * skip the vac and update code.
	 */
	if (((*(u_int *)&old ^ *(u_int *)pte) & ~PTE_RM_MASK) == 0)
		goto out;

	/*
	 * If (vac) active, then check for conflicts.
	 * A conflict exists if the new and existant mappings
	 * do not match in their "shm_alignment fields,
	 * XXX and one of them is writable XXX. If conflicts
	 * exist, the extant mappings are flushed UNLESS
	 * one of them is locked.  If one of them is locked,
	 * then the mappings are flushed and converted to
	 * non-cacheable mappings.  This conversion is reversed
	 * in srmmu_pteunload.
	 *
	 * In order to protect ourselves from processes that
	 * use mmap on /dev/mem (like the sundiag "pmem" test),
	 * treat the current process' stack and text pages
	 * as if they were locked.
	 */
	if ((cache & CACHE_VAC) && pp && pp->p_mapping && !PP_ISNC(pp)) {
		if (!remap) {
			register struct pte *apte;
			register struct hment *ahme;
			register struct hment *tmp_hme;
			register struct ptbl *aptbl;
			struct hat *hat;
			struct hat *tmp_hat;
			int first = 1;
			int unload = 0;
			int uncache = 0;

			/*
			 * If the requested mapping is inconsistent
			 * with another mapping and that mapping
			 * is in the same address space we have to
			 * make it non-cached.  The default thing
			 * to do is unload the inconsistent mapping
			 * but if they are in the same address space
			 * we run the risk of unmapping the pc or the
			 * stack which we will use as we return to the user,
			 * in which case we can then fault on the thing
			 * we just unloaded and get into an infinite loop.
			 */
			apte = (struct pte *)NULL;
			ahme = (struct hment *)pp->p_mapping;

			/*
			 * check for a mapping that is not consistent
			 */
			if (ahme && ahme->hme_noconsist) {
				if (ahme->hme_ncpref)
					uncache = 1;
				else
					unload = 1;
			} else {
				/*
				 * XXX - can assume this only if
				 * noconsist is clear, all other hats
				 * are assumed nonconsistent otherwise
				 * we have to know about them here.
				 * This code would have to be know
				 * about the other consistent hat, use:
				 * if (hat->hat_op == sunm_hatops)
				 */
				apte = hmetopte(ahme);
				aptbl = ptetoptbl(apte);

				/*
				 * No known inconsistent mappings,
				 * Now, check vac consistency modulus;
				 * if the first entry is aligned,
				 * then so are all others
				 */
				if (!VAC_ALIGNED(addr,
				    (caddr_t)ptetovaddr(apte))) {
					for (tmp_hme = (struct hment *)
					    pp->p_mapping; tmp_hme;
					    tmp_hme = tmp_hme->hme_next) {
						struct ptbl *tmp_ptbl;

						tmp_hat = &hats[tmp_hme->
						    hme_hat];

						if (tmp_hat->hat_op !=
						    &srmmu_hatops)
							continue;

						tmp_ptbl = hmetoptbl(tmp_hme);

						/*
						 * XXX Removed check for keep
						 */
						if ((tmp_ptbl->ptbl_as == as) ||
						    (tmp_ptbl->ptbl_lockcnt) ||
						    (tmp_ptbl->ptbl_keep)) {
							uncache = 1;
						}
					}
					if (!uncache) {
						unload = 1;
					}
				}
			}

			/*
			 * IF WE WANT TO AVOID USING CAPTURE-RELEASE, IT
			 * IS ABSOLUTELY NECESSARY TO DO AN UNLOAD.
			 * FOR MORE DETAILS, SEE THE COMMENTS ABOVE
			 * WHERE THIS PATCHEABLE VARIABLE IS DEFINED.
			 */
			if (avoid_capture_release && uncache) {
				uncache = 0;
				unload = 1;
			}

			if (unload) {
				/* inline hat_pageunload */
				for (ahme = pp->p_mapping; ahme != NULL;
				    ahme = ahme->hme_next) {
					hat = &hats[ahme->hme_hat];
					HATOP_PAGEUNLOAD(hat, pp, ahme);
				}
			} else if (uncache) {
				u_int apg, stklo = 0, stkhi = 0;

				/*
				 * XXX - Kernel stack detection.
				 * This should really be handled by
				 * having devload mappings to memory
				 * be non-consistent.
				 */
				if (segkp) {
					stklo = btop(segkp->s_base);
					stkhi = stklo + btop(segkp->s_size);
				}

				/*
				 * XXX - We will be holding CPUs for
				 * a while here.  Perhaps, we could use
				 * a lower level interupt for x-calls if
				 * this is a problem.
				 */
				CAPTURE_CPUS
				pte->Cacheable = 0;
				PP_SETTNC(pp);

				for (ahme = pp->p_mapping; ahme != NULL;
				    ahme = ahme->hme_next) {
					hat = &hats[ahme->hme_hat];
					apte = hmetopte(ahme);

					/*
					 * Don't even think about uncaching
					 * any kernel stacks.
					 */
					apg = btop(ptetovaddr(apte));
					if (apg >= stklo && apg < stkhi)
						continue;

					/*
					 * XXX - Should use the
					 * HATOP_PAGECACHECTL macro but using
					 * it causes a deadlock since the
					 * "mail box" lock is already held.
					 */
					srmmu_ptesync(pp, apte, HAT_NCSYNC);
				}
				RELEASE_CPUS
			}

		}
	}

	/*
	 * Load the pte.
	 * Must be done after the VAC consistency code above to avoid
	 * HAT race conditions with accesses from other CPUs.
	 *
	 * XXX -- Currently we are assuming that this is
	 * always a level 3 mapping.  We should probably
	 * have a way of srmmu_ptefind returning an
	 * indication of the level of the PTE, so we can
	 * set a variable level here.
	 */
	(void) mmu_writepte((struct pte *)ptpe, *(u_int *)pte, addr, 3, cxn,
			    PTE_RM_MASK);

	if (pp != NULL && !remap) { /* New translation */
		/*
		 * We are loading a new translation. Add the
		 * translation to the list for this page, and
		 * increment the rss.
		 */
		ASSERT(hme->hme_next != hme);
		hme_add(hme, pp);
		hme->hme_hat = as->a_hat - hats;
		as->a_rss += 1;
	}
out:
	/*
	 * Note whether this translation will be ghostunloaded or not.
	 */
	hme->hme_valid = 1;
	hme->hme_nosync = (flags & PTELD_NOSYNC) != 0;

	if (oas != NULL)
		(void) srmmu_setup(oas, HAT_DONTALLOC);

	kpreempt_enable();
}

/*
 * Construct a pte for a page.
 */
void
srmmu_mempte(pp, vprot, pte, addr)
	register struct page *pp;
	u_int	vprot;
	register struct pte *pte;
	caddr_t	addr;
{

	ASSERT(se_assert(&pp->p_selock));

	*(int *)pte = PTEOF(0, page_pptonum(pp),
	    srmmu_vtop_prot(addr, vprot), 1);
}

/*
 * Returns a pointer to the pte struct for the given virtual address.
 * If the necessary page tables do not exist, return NULL.
 */
union ptpe *
srmmu_ptefind(as, addr)
	struct	as *as;
	register caddr_t addr;
{
	struct srmmu *srmmu;
	struct ptp *ptp, tptp;

	ASSERT(MUTEX_HELD(&hat_mutex));

	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	ptp = (struct ptp *)srmmu->srmmu_l1pt + getl1in(addr);
	mmu_readptp(ptp, &tptp);
	if (tptp.EntryType == MMU_ET_INVALID) {
		/*
		 * If the entry is invalid, give up.
		 */
		return (NULL);
	}
	ptp = (struct ptp *)ptptopte(tptp.PageTablePointer) + getl2in(addr);

	mmu_readptp(ptp, &tptp);
	if (tptp.EntryType == MMU_ET_INVALID) {
		/*
		 * If the entry is invalid, give up.
		 */
		return (NULL);
	}

	/*
	 * Return the address of the level 3 entry.
	 */
	ptp = (struct ptp *)ptptopte(tptp.PageTablePointer) + getl3in(addr);
	return ((union ptpe *)ptp);
}

/*
 * Allocate a ctx for use by the specified address space:
 * When there is at least one free context, this algorithm will
 * always allocate a free context.  When there are no free contexts
 * this algorithm will approximately allocate one of the oldest
 * contexts, by stealing this context from a process that has had
 * it for a long time.	The algorithm does not need to keep track
 * of how old a context is.  This is an improvement over the
 * previous implementation which kept track of some rough time
 * figure, because keeping track of the time wasted extra storage
 * in each ctx structure (there are alot of these - one for each
 * context).  Since there are so many contexts (ie usually there
 * will be a free one anyway), and since this algorithm will still
 * tend to allocate old contexts when there are no free ones
 * left, this memory saving algorithm is superior.
 *
 * Another algorithm considered was one where the ctx structures
 * are kept on a free list.  Freed ctx structures would be put on the
 * head, and the next ctx structure would be obtained by searching
 * for a free one starting at the head, and putting it on the tail,
 * once it is allocated.  This approach will also tend to allocate
 * old contexts when there are no more free ones, but it requires
 * forward and backward pointers, and thus it would consume more
 * memory.
 */
static void
srmmu_getctx(as)
	struct as *as;
{
	register struct ctx *ctx;
	register struct srmmu *srmmu;
	register struct ctx *lastctx = &ctxs[nctxs-1];
	register struct ctx *firstctx = &ctxs[NUM_LOCKED_CTXS];
#define	NEXT_CTX(ctx)	(((ctx) >= lastctx) ? firstctx : ((ctx) + 1))

	ASSERT(MUTEX_HELD(&hat_mutex));

	if (static_ctx) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_getctx");
	}

	srmmu = (struct srmmu *)as->a_hat->hat_data[0];

	/*
	 * ctxhand was init. to &ctxs[NUM_LOCKED_CTXS] in
	 * srmmu_init.  This is the first non-locked context,
	 * so it will be allocated first.
	 */
	ctx = ctxhand;

	/*
	 * Starting with ctxhand, search for the next free
	 * context.  If we don't find any free contexts, just
	 * use ctxhand because the chances are it's old enough.
	 * This shouldn't happen very often because there are
	 * more than enough contexts.
	 */
	do {
		/*
		 * This context is free, so use it.
		 */
		if (ctx->c_as == NULL)
			break;
		ctx = NEXT_CTX(ctx);
	} while (ctx != ctxhand);

	/*
	 * Update the starting point for the next search.
	 * Note that if we have just allocated a context which
	 * is one of the oldest contexts, then the new value
	 * of ctxhand is also likely to point to an old context.
	 * NOTE: have to wrap ctxhand, too, or we walk on down
	 * memory past the right place.
	 */
	ctxhand = NEXT_CTX(ctx);

	if (ctx->c_as) {
		struct srmmu *tmp_srmmu;
		extern void mmu_setctxreg();

		/*
		 * First indicate that the context has been stolen
		 * so that resume doenot reset this up in the
		 * context that is being stolen after we have
		 * put it in kernel context
		 */
		tmp_srmmu = (struct srmmu *)ctx->c_as->a_hat->hat_data[0];
		ctx->c_as = NULL;
		tmp_srmmu->srmmu_ctx = NULL;
		/*
		 * It should be fairly rare that contexts need to be stolen,
		 * so the following code is not expected to be a performance
		 * problem.  However, it is needed for system integrity.
		 * Basically, since we are stealing this context, we need to
		 * tell all CPUs, (which may have threads running in this
		 * context) except the CPU running here, to switch into the
		 * kernel context.  Otherwise, they could continue running
		 * using this context, and thus operate in the context of
		 * another address space, the address space for which this
		 * context is currently being stolen.
		 */
		xc_call(KCONTEXT, 0, 0, X_CALL_MEDPRI,
			~(1 << (getprocessorid())), mmu_setctxreg);
		/*
		 * Now flush data (VAC) and TLBs cached for this context
		 */
		XCALL_PROLOG;
		cache_flushctx(ctx->c_num);
		XCALL_EPILOG;
	}
	ctx->c_as = as;
	srmmu->srmmu_ctx = ctx;
	/*
	 * XXX - It's really a waste to have the context number be in the
	 * ctx structure, since it can be determined easily from pointer
	 * to the ctx structure.
	 */
	ASSERT((srmmu->srmmu_ctx - ctxs) == (srmmu->srmmu_ctx->c_num));
#undef	NEXT_CTX
}

/*
 * This routine converts virtual page protections to physical ones.
 * The value returned is only ro/rw; the supervisor mode is simply
 * checked for sanity (since the actual bit is in the level 1 page table).
 */
u_int
srmmu_vtop_prot(addr, vprot)
	caddr_t	addr;
	register u_int	vprot;
{
	if ((vprot & PROT_ALL) != vprot) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_vtop_prot -- bad prot %x", vprot);
	}

	if (vprot & PROT_USER) { /* user permission */
		if (addr >= (caddr_t)KERNELBASE) {
			mutex_exit(&hat_mutex);
			cmn_err(CE_PANIC,
				"user addr %x vprot %x in kernel space\n",
				addr, vprot);
		}
	}

	switch (vprot) {
	case 0:
	case PROT_USER:
		/*
		 * XXX - No way to tell the difference between 0
		 * and MMU_STD_SRUR
		 *
		 * Since 0 might be a valid protection,
		 * the caller should not set valid bit
		 * if vprot == 0 to be sure.
		 */
		return (0);
	case PROT_READ:
	case PROT_EXEC:
	case PROT_READ | PROT_EXEC:
		return (MMU_STD_SRX);
	case PROT_WRITE:
	case PROT_WRITE | PROT_EXEC:
	case PROT_READ | PROT_WRITE:
	case PROT_READ | PROT_WRITE | PROT_EXEC:
		return (MMU_STD_SRWX);
	case PROT_EXEC | PROT_USER:
		return (MMU_STD_SXUX);
	case PROT_READ | PROT_USER:
		return (MMU_STD_SRWUR);
	case PROT_READ | PROT_EXEC | PROT_USER:
		return (MMU_STD_SRXURX);
	case PROT_WRITE | PROT_USER:
	case PROT_READ | PROT_WRITE | PROT_USER:
		return (MMU_STD_SRWURW);
	case PROT_WRITE | PROT_EXEC | PROT_USER:
	case PROT_READ | PROT_WRITE | PROT_EXEC | PROT_USER:
		return (MMU_STD_SRWXURWX);
	default:
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_vtop_prot: bad vprot %x", vprot);
		/* NOTREACHED */
	}
}

u_int
srmmu_ptov_prot(pte)
	struct pte *pte;
{
	u_int pprot;

	switch (pte->AccessPermissions) {
	case MMU_STD_SRUR:
		pprot = PROT_READ | PROT_USER;
		break;
	case MMU_STD_SRWURW:
		pprot = PROT_READ | PROT_WRITE | PROT_USER;
		break;
	case MMU_STD_SRXURX:
		pprot = PROT_READ | PROT_EXEC | PROT_USER;
		break;
	case MMU_STD_SRWXURWX:
		pprot = PROT_READ | PROT_WRITE | PROT_EXEC | PROT_USER;
		break;
	case MMU_STD_SXUX:
		pprot = PROT_EXEC | PROT_USER;
		break;
	case MMU_STD_SRWUR:	/* Hmmm, doesn't map nicely, demote */
		pprot = PROT_READ | PROT_USER;
		break;
	case MMU_STD_SRX:
		pprot = PROT_READ | PROT_EXEC;
		break;
	case MMU_STD_SRWX:
		pprot = PROT_READ | PROT_WRITE | PROT_EXEC;
		break;
	default:
		pprot = 0;
		break;
	}
	return (pprot);
}

#ifdef	VAC
/*
 * This routine syncs the virtual address cache for all mappings to
 * a particular physical page.	This routine originated in the
 * campus software, where it was used to keep I/O consistent with
 * what is in the vac, since hardware does not guarantee such
 * consistancy.	 Since such consistancy will probably be achieved
 * via hardware on Galaxy, this routine is probably not needed, but
 * it doesn't hurt to leave it around, just in case, for a little
 * while.
 */
void
srmmu_vacsync(pfnum)
	u_int pfnum;
{
	register page_t *pp;
	register struct hment *hme;
	register struct ptbl *ptbl;
	caddr_t vaddr;
	struct ctx *nctx;
	struct srmmu *srmmu;
	struct as *oas = NULL;

	ASSERT(MUTEX_HELD(&hat_mutex));
	pp = page_numtopp_nolock(pfnum);

	/*
	 * If the cache is off, the page isn't memory, or the page is
	 * non-cacheable, then none of the page could be in the cache
	 * in the first place.
	 */
	if (!(cache & CACHE_VAC) || (pp == (struct page *)NULL) ||
	    (PP_ISNC(pp) | PP_ISTNC(pp)))
		return;

	for (hme = pp->p_mapping; hme != NULL; hme = hme->hme_next) {
		ptbl = hmetoptbl(hme);
		/*
		 * If the translation has no context, it can't be
		 * in the cache.
		 */
		srmmu = (struct srmmu *)ptbl->ptbl_as->a_hat->hat_data[0];
		nctx = srmmu->srmmu_ctx;
		if (nctx != NULL) {
			/*
			 * Calculate the virtual address, switch to the
			 * correct context, and flush the page.
			 */
			vaddr = hmetovaddr(hme);
			XCALL_PROLOG;
			srmmu_vacflush(3, vaddr, nctx->c_num);
			XCALL_EPILOG;
		}
	}
}
#endif

static int
srmmu_probe(hat, as, addr)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
{
	union ptpe	ptpe;

#ifdef	lint
	hat = hat;
	as = as;
#endif

	ptpe.ptpe_int = mmu_probe(addr);
	return (pte_valid(&ptpe.pte));
}

/*
 * End machine specific interface routines.
 *
 * The remainder of the routines are private to this module and are
 * used by the routines above to implement a service to the outside
 * caller.
 *
 * Start private routines.
 */

/*
 * Unload the pte. If required, sync the referenced & modified bits.
 * If it's the last pte in the page table, and the table isn't locked,
 * free it up.
 */
static void
srmmu_pteunload(ptbl, pte, mode)
	register struct ptbl *ptbl;
	register struct pte *pte;
	int	mode;
{
	struct pte tpte;
	caddr_t vaddr;
	struct page *pp;
	register struct hment *hme, *ohme;
	struct as *as = ptbl->ptbl_as;

	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(as != NULL);

	ohme = hme = ptetohme(pte);	/* Get the software pte */

	if (hme->hme_valid == 0) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC,
			"srmmu_pteunload: hme: %x is invalid ptbl: %x",
			hme, ptbl);
	}
	ASSERT(hme->hme_valid != 0 && hme->hme_next != hme);
	hme->hme_valid = 0;

	/*
	 * Remove the pte from the list of mappings for the page.
	 */
	pp = hme->hme_page;	/* Find the page */
	vaddr = ptetovaddr(pte);

	if (pp != NULL) {	/* search for mapping */
		ASSERT(hme->hme_next != hme);
		hme_sub(hme, pp);
		as->a_rss -= 1;
		hme = (struct hment *)pp->p_mapping;

		if ((cache & CACHE_VAC) && PP_ISTNC(pp) &&
		    hme && !hme->hme_noconsist) {
			register struct hment *ahme, *bhme;
			caddr_t aa, ba;
			int ccf = 0;

			for (ahme = pp->p_mapping;
			    ahme != NULL;
			    ahme = ahme->hme_next) {

				if (ahme->hme_noconsist) {
					/* XXX - should be first on list */
					ccf = 1;
					break;
				}

				if ((bhme = ahme->hme_next) != NULL) {
					aa = hmetovaddr(ahme);
					ba = hmetovaddr(bhme);
					if (!VAC_ALIGNED(aa, ba)) {
						ccf = 1;
						break;
					}
				}
			}

			if (!ccf) {
				/*
				 * No more cache conflict.
				 */
				PP_CLRTNC(pp);
				if (pp->p_mapping) {
					if (!avoid_capture_release) {
						CAPTURE_CPUS
						for (ahme = pp->p_mapping;
						    ahme != NULL;
						    ahme = ahme->hme_next) {
							srmmu_ptesync(pp,
							    hmetopte(ahme),
							    HAT_NCSYNC);
						}
						RELEASE_CPUS
					} else {
						for (ahme = pp->p_mapping;
						    ahme != NULL;
						    ahme = ahme->hme_next) {
							srmmu_pteunload(
							    hmetoptbl(ahme),
							    hmetopte(ahme),
							    HAT_RMSYNC);
						}
					}
				}
			}

		}
	}

	mmu_readpte(pte, &tpte);
	if (tpte.EntryType != MMU_ET_INVALID) {
		mode |= HAT_INVSYNC;
		srmmu_ptesync(pp, pte, mode);
	}
	if (pp) {
		if (ohme->hme_next != NULL || ohme->hme_page != NULL) {
			mutex_exit(&hat_mutex);
			cmn_err(CE_PANIC,
				"srmmu_pteunload: ohme: %x ptbl: %x, pte: %x",
				ohme, ptbl, pte);
		}
	}
	ohme->hme_valid = ohme->hme_nosync = 0;

	mmu_readpte(pte, &tpte);
	ASSERT(tpte.EntryType == MMU_ET_INVALID);

	/*
	 * Decrement the valid count on level 3 page table.
	 */
	ptbl->ptbl_validcnt--;

	ASSERT(ptbl->ptbl_validcnt >= 0 && ptbl->ptbl_validcnt <= NL3PTEPERPT);

	/*
	 * If the level 3 page table validcnt becomes zero it implies that
	 * it is no longer being used, so free it up.
	 */
	if (ptbl->ptbl_validcnt == 0 && ptbl->ptbl_lockcnt == 0 &&
	    ptbl->ptbl_keep == 0) {
		struct ptp *l1ptp, *l2ptp, tl1ptp, tl2ptp;
		struct srmmu *srmmu;
		struct ctx *ctx;
		int cxn;

		srmmu = (struct srmmu *)as->a_hat->hat_data[0];
		ctx = srmmu->srmmu_ctx;
		cxn = ctx ? ctx->c_num : -1;
		/*
		 * Find the level 1 and level ptps that map this ptbl.
		 * If the l1 has been stolen, we must traverse the l2pts
		 * list to find the l2ptp.
		 */
		if (srmmu->srmmu_l1pt != NULL) {
			l1ptp = (struct ptp *)srmmu->srmmu_l1pt +
				getl1in(vaddr);
			mmu_readptp(l1ptp, &tl1ptp);
			ASSERT(tl1ptp.EntryType == MMU_ET_PTP ||
			    l1ptp == srmmu->srmmu_invptp);
			l2ptp = (struct ptp *)ptptopte(tl1ptp.PageTablePointer)
				+ getl2in(vaddr);
		} else {
			struct ptbl *aptbl;
			caddr_t base = (caddr_t)((u_int)vaddr & ~L2PTOFFSET);

			l1ptp = NULL;
			for (aptbl = numtoptbl(srmmu->srmmu_l2pts);
			    aptbl != NULL && aptbl->ptbl_base != base;
			    aptbl = numtoptbl(aptbl->ptbl_next))
				;
			if (aptbl == NULL) {
				mutex_exit(&hat_mutex);
				cmn_err(CE_PANIC, "srmmu_pteunload - no l2pt");
			}
			l2ptp = (struct ptp *)ptbltopte(aptbl) + getl2in(vaddr);
		}
		mmu_readptp(l2ptp, &tl2ptp);
		ASSERT(tl2ptp.EntryType == MMU_ET_PTP ||
		    l2ptp == srmmu->srmmu_invptp);

		/*
		 * Invalidate the level 2 entry.
		 */
		mmu_writeptp(l2ptp, MMU_STD_INVALIDPTP,
		    ptbl->ptbl_base, 2, cxn);

		/*
		 * Unlink the level 3 page table and add it to the free list.
		 */
		srmmu_ptblunlink(ptbl, as, 3, vaddr);
		srmmu_ptblfree(ptbl);

		/*
		 * Decrement the valid count on the level 2 page table.
		 */
		ptbl = ptetoptbl(l2ptp);
		ASSERT(ptbl->ptbl_as != NULL && ptbl->ptbl_as == as);

		ptbl->ptbl_validcnt--;
		ASSERT(ptbl->ptbl_validcnt >= 0 &&
		    ptbl->ptbl_validcnt <= NL3PTEPERPT);

		/*
		 * If the level 2 table is also empty now, free it too.
		 */
		if (ptbl->ptbl_validcnt == 0 && ptbl->ptbl_keep == 0) {
			/*
			 * Invalidate the level 2 entry, if it exists.
			 */
			if (l1ptp != NULL)
				mmu_writeptp(l1ptp, MMU_STD_INVALIDPTP,
				    ptbl->ptbl_base, 1, cxn);

			/*
			 * Level 2 tables are always locked, so unlock it.
			 */
			ASSERT(ptbl->ptbl_lockcnt == 1);
			ptbl->ptbl_lockcnt = 0;

			/*
			 * Unlink the table and add it to the free list.
			 */
			srmmu_ptblunlink(ptbl, as, 2, vaddr);
			srmmu_ptblfree(ptbl);
		}
	}
}

/*
 * Sync the referenced and modified bits of the page struct
 * with the pte. Clears the bits in the pte.
 * Also, synchronizes the Cacheable bit in the pte
 * with the noncacheable bit in the page struct.
 * Any change to the PTE requires the TLBs to be
 * flushed, so subsequent accesses or modifies will
 * really cause the memory image of the PTE to be
 * modified.
 *
 * NOTE: Assumes that there is no activity
 * on the page while munging the TLB entry, too (ugh).
 */
static void
srmmu_ptesync(pp, pte, flags)
	register struct page *pp;
	register struct pte *pte;
	int flags;
{
	register struct ptbl *ptbl;
	struct as *as = NULL;
	struct ctx *ctx = NULL;
	int cxn;
	caddr_t vaddr;
	struct hment *hme;
	struct srmmu *srmmu;
	u_int apte, rm;

	ASSERT(MUTEX_HELD(&hat_mutex));

	vaddr = ptetovaddr(pte);
	ptbl = ptetoptbl(pte);
	hme = ptetohme(pte);
	as = ptbl->ptbl_as;
	ASSERT(as != NULL);
	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	ctx = srmmu->srmmu_ctx;
	cxn = ctx ? ctx->c_num : -1;

	if (pp != NULL) {
		if (flags & HAT_RMSYNC) {
			extern void hat_setstat(struct as *, caddr_t, u_int);

			if (flags & HAT_INVSYNC)
				apte = MMU_STD_INVALIDPTE;
			else {
				mmu_readpte(pte, &apte);
				apte &= ~PTE_RM_MASK;
			}
			rm = mmu_writepte(pte, apte, vaddr, 3, cxn, 0);
			if (rm) {
				if (as->a_vbits) {
					/*
					 * The r and m bits are reversed
					 * from the sunmmu, setstat expects
					 * them in that order.
					 */
					hat_setstat(as, vaddr,
					    ((rm & PTE_REF_MASK) >>
					    PTE_RM_SHIFT - 1) |
					    ((rm & PTE_MOD_MASK) >>
					    PTE_RM_SHIFT + 1));
				}
				if (!hme->hme_nosync) {
					if ((rm & PTE_REF_MASK) &&
					    !PP_ISREF(pp))
						PP_SETREF(pp);
					if ((rm & PTE_MOD_MASK) &&
					    !PP_ISMOD(pp))
						PP_SETMOD(pp);
				}
			}
		} else if (flags & HAT_RMSTAT) {
			mmu_readpte(pte, &apte);
			if (viking_ropte_bug)
				apte = vb18_read_pte(pte, apte);
			if (!hme->hme_nosync) {
				if ((apte & PTE_REF_MASK) && !PP_ISREF(pp))
					PP_SETREF(pp);
				if ((apte & PTE_MOD_MASK) && !PP_ISMOD(pp))
					PP_SETMOD(pp);
			}
		} else if ((cache & CACHE_VAC) && (flags & HAT_NCSYNC)) {
			/*
			 * NOTE THAT SINCE THIS CODE CHANGES MAPPINGS FROM
			 * CACHED TO UNCACHED IT MUST BE DONE INSIDE OF
			 * A CAPTURE-RELEASE.  THIS IS TAKEN CARE OF BY THE
			 * CALLER.
			 */
			struct pte oldpte;

			mmu_readpte(pte, &oldpte);
			if (cxn == -1)
				cxn = mmu_getctx();
			if (oldpte.Cacheable && PP_ISNC(pp)) {
				/*
				 * Need to convert from a
				 * cached translation to a
				 * non-cached translation.
				 * There are lots of potential
				 * races here in the kernel's
				 * address space.  We assume
				 * that between the time that
				 * we flush the virtual
				 * address and reset the MMU
				 * that nothing will be
				 * getting into the cache
				 * from things like ethernet.
				 */
				oldpte.Cacheable = 0;
				*pte = oldpte;
				cache_flushpagectx(vaddr, cxn);
			} else if (!oldpte.Cacheable && !PP_ISNC(pp)) {
				oldpte.Cacheable = 1;
				*pte = oldpte;
				srmmu_tlbflush(3, vaddr, cxn);
			}
		}
	}

	if (flags & HAT_INVSYNC) {
		/*
		 * XXX -- Currently we are assuming that this is
		 * always a level 3 mapping.  We should probably
		 * have a way of srmmu_ptefind returning an
		 * indication of the level of the PTE, so we can
		 * set a variable level here.
		 */
		(void) mmu_writepte(pte, MMU_STD_INVALIDPTE, vaddr, 3, cxn, 0);
	}
}

/*
 * Return a pointer to the pte struct for the given virtual address.
 * If necessary, page tables are allocated to create the pte.
 */
static struct pte *
srmmu_ptealloc(as, addr)
	struct	as *as;
	caddr_t	addr;
{
	struct ptp *l1ptp, *l2ptp, tl1ptp, tl2ptp;
	struct pte *pte;
	union ptpe ptpe;
	register struct ptbl *ptbl = (struct ptbl *)NULL;
	struct srmmu *srmmu;

	ASSERT(MUTEX_HELD(&hat_mutex));

	/*
	 * Map in the level 1 page table (if necessary) and get the entry.
	 * Kernel addresses can be pulled from any level 1 table.
	 */
	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	l1ptp = (struct ptp *)srmmu->srmmu_l1pt + getl1in(addr);
	mmu_readptp(l1ptp, &tl1ptp);
	if (tl1ptp.EntryType == MMU_ET_INVALID) {
		ASSERT(as != &kas);
		/*
		 * Entry is invalid, so there's no level 2 page table.
		 * Allocate a level 2 page table, lock it and link it into
		 * the address space.
		 */
		ptbl = srmmu_ptblalloc();
		srmmu_ptbllink(ptbl, as, addr, 2);

		/*
		 * Lock the level 2 page table since they are alway held.
		 */
		ptbl->ptbl_lockcnt = 1;

		ptpe.ptp.PageTablePointer = ptetota(ptbltopte(ptbl));
		ptpe.ptp.EntryType = MMU_ET_PTP;
		mmu_writeptp(l1ptp, ptpe.ptpe_int, ptbl->ptbl_base, 1, -1);

		/*
		 * Get the level 2 entry.
		 */
		l2ptp = (struct ptp *)ptbltopte(ptbl) + getl2in(addr);
	} else {
		/*
		 * Level 2 page table is valid. Simply get the appropriate
		 * entry.
		 */
		l2ptp = (struct ptp *)tatopte(tl1ptp.PageTablePointer) +
			getl2in(addr);
	}

	mmu_readptp(l2ptp, &tl2ptp);
	if (tl2ptp.EntryType == MMU_ET_INVALID) {
		/*
		 * Level 2 entry is invalid, meaning there is no level
		 * 3 page table.  Allocate one and link it into the
		 * address space.
		 *
		 * NOTE:  we increment the valid count on the level 2
		 * table first so it doesn't get freed out from under
		 * us by srmmu_ptblalloc().
		 */
		(ptetoptbl((struct pte *)l2ptp))->ptbl_validcnt++;
		ptbl = srmmu_ptblalloc();
		srmmu_ptbllink(ptbl, as, addr, 3);

		/*
		 * Validate the level 2 entry (valid count already incremented).
		 */
		ptpe.ptp.PageTablePointer = ptetota(ptbltopte(ptbl));
		ptpe.ptp.EntryType = MMU_ET_PTP;
		mmu_writeptp(l2ptp, ptpe.ptpe_int, ptbl->ptbl_base, 2, -1);

		pte = ptbltopte(ptbl) + getl3in(addr);
	} else {
		/*
		 * Level 2 table was valid, simply return the level 3 entry.
		 */
		pte = tatopte(tl2ptp.PageTablePointer) + getl3in(addr);
	}
	return (pte);
}

/*
 * This routine allocates a ptbl structure and returns a pointer to it.
 * The algorithm is as follows:
 *	If there is a ptbl on the free list, take it.
 *	Else, loop through the ptbl array, starting at ptblhand, looking
 *	for an unlocked one. Take the first unlocked one you find, and
 *	free it up. If there are no unlocked ones, call a routine to
 *	create more. Currently this routine dies.
 */
static struct ptbl *
srmmu_ptblalloc()
{
	register struct ptbl *ptbl;

	ASSERT(MUTEX_HELD(&hat_mutex));
	/*
	 * If the free list isn't empty, we are done searching.
	 */
	if (ptbl_freelist != PTBL_NULL)
		goto found;
	/*
	 * Begin the search at the global hand.
	 */
	ptbl = ptblhand;
	for (;;) {
		/*
		 * Loop through all the page tables once.
		 */
		do {
			ptbl++;
			/*
			 * If we cross into the tables reserved for the kernel,
			 * go back to the beginning of the array.
			 * All the kernel tables are locked so there's
			 * no point in searching them.
			 */
			if (ptbl > ptblmax)
				ptbl = ptbls;
			/*
			 * If we find a page table that isn't locked, empty it.
			 * This causes it to be added to the free list.
			 */
			if (ptbl->ptbl_lockcnt == 0 && ptbl->ptbl_keep == 0) {
				ptblhand = ptbl;
				srmmu_ptblempty(ptbl);
				goto found;
			}
		} while (ptbl != ptblhand);
		/*
		 * If all the tables are locked, try to create more and
		 * rerun the search. This is currently not implemented.
		 */
		rm_outofhat();
	}
found:
	/*
	 * Remove the first table on the free list and use it.
	 */
	ptbl = numtoptbl(ptbl_freelist);
	ptbl_freelist = ptbl->ptbl_next;
	ptbl->ptbl_prev = ptbl->ptbl_next = PTBL_NULL;
	bzero((char *)ptbltopte(ptbl), sizeof (struct l3pt));
	bzero((char *)ptbltohme(ptbl), sizeof (struct hment) * NL3PTEPERPT);

	ASSERT(ptbl->ptbl_validcnt == 0 && ptbl->ptbl_lockcnt == 0 &&
	    ptbl->ptbl_keep == 0);
	return (ptbl);
}

/*
 * Put ptbl on freelist.
 */
static void
srmmu_ptblfree(ptbl)
	struct ptbl *ptbl;
{
	ASSERT(ptbl->ptbl_validcnt == 0 && ptbl->ptbl_keep == 0 &&
		ptbl->ptbl_lockcnt == 0);
	ptbl->ptbl_next = ptbl_freelist;
	ptbl_freelist = ptbltonum(ptbl);
}

/*
 * Empty and free the specified page table. All the valid ptes are unloaded,
 * which in turn causes the page table to be freed.
 */
static void
srmmu_ptblempty(ptbl)
	register struct ptbl *ptbl;
{
	register struct pte *pte;
	struct as *as = ptbl->ptbl_as;
	struct srmmu *srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	register struct hment *hme;
	register int i;
	struct pte tpte;

	ASSERT(MUTEX_HELD(&hat_mutex));

	/*
	 * Loop through all the ptes in the table.
	 */
	for (i = 0, pte = ptbltopte(ptbl), hme = ptbltohme(ptbl);
		i < NL3PTEPERPT; i++, hme++, pte++) {

		mmu_readpte(pte, &tpte);
		if (!pte_valid(&tpte)) {
			if (hme->hme_valid || hme->hme_next != NULL ||
			    hme->hme_page != NULL) {
				mutex_exit(&hat_mutex);
				cmn_err(CE_PANIC, "srmmu_ptblempty bad pte");
			}
			continue;
		}
		if (!hme->hme_valid) {
			mutex_exit(&hat_mutex);
			cmn_err(CE_PANIC, "srmmu_ptblempty bad hme");
		}
		if (hme->hme_nosync) {
			ASSERT(as == &kas || srmmu->srmmu_lockcnt > 0);
			if (as != &kas)
				srmmu->srmmu_lockcnt--;
			ptbl->ptbl_lockcnt--;
			srmmu_pteunload(ptbl, pte, HAT_NOSYNC);
		} else
			srmmu_pteunload(ptbl, pte, HAT_RMSYNC);

		/*
		 * If the valid count is 0, we are done.
		 */
		if (ptbl->ptbl_validcnt == 0)
			break;
	}
	if (ptbl->ptbl_validcnt || ptbl->ptbl_lockcnt || ptbl->ptbl_keep) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_ptblempty bad ptbl");
	}
}

/*
 * Link the ptbl into the list of ptbl's allocated to this address space.
 * Separate lists are kept for level 2 and level 3 tables.
 */
static void
srmmu_ptbllink(ptbl, as, addr, lvl)
	register struct ptbl *ptbl;
	struct	as *as;
	caddr_t	addr;
	int	lvl;
{
	register u_short *list;
	register u_int num;
	struct srmmu *srmmu;

	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(as != NULL);
	ASSERT(lvl == 3 || lvl == 2);

	num = ptbltonum(ptbl);
	ptbl->ptbl_as = as;
	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	if (lvl == 2)
		list = &srmmu->srmmu_l2pts;
	else
		list = &srmmu->srmmu_l3pts;
	ptbl->ptbl_next = *list;
	if (ptbl->ptbl_next != PTBL_NULL)
		(numtoptbl(ptbl->ptbl_next))->ptbl_prev = num;
	ptbl->ptbl_prev = PTBL_NULL;
	*list = num;
	if (lvl == 3)
		ptbl->ptbl_base = (caddr_t)((u_int)addr & ~(L3PTSIZE - 1));
	else
		ptbl->ptbl_base = (caddr_t)((u_int)addr & ~(L2PTSIZE - 1));
}

/*
 * Unlink the ptbl from the list of ptbl's allocated to this address space.
 * Separate lists are kept for level 2 and level 3 tables.
 */
static void
srmmu_ptblunlink(ptbl, as, lvl, vaddr)
	struct ptbl *ptbl;
	struct as *as;
	int	lvl;
	caddr_t vaddr;
{
	register u_short *list;
	caddr_t addr, raddr;
	struct srmmu *srmmu;

	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(as != NULL);
	ASSERT(ptbl->ptbl_validcnt == 0 && ptbl->ptbl_lockcnt == 0 &&
	    ptbl->ptbl_keep == 0);
	ASSERT(lvl == 3 || lvl == 2);

	addr = ptbl->ptbl_base;
	if (lvl == 3)
		raddr = (caddr_t)((u_int)vaddr & (~(L3PTSIZE - 1)));
	else
		raddr = (caddr_t)((u_int)vaddr & (~(L2PTSIZE - 1)));

	if (addr != raddr) {
		cmn_err(CE_WARN,
		    "srmmu_ptblunlink: addr %x raddr %x (vaddr %x) mismatch\n",
		    addr, raddr, vaddr);
		addr = raddr;
	}

	srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	if (lvl == 2) {
		ASSERT(ptbl->ptbl_as != NULL);
		list = &srmmu->srmmu_l2pts;
	} else {
		ASSERT(ptbl->ptbl_as != NULL);
		list = &srmmu->srmmu_l3pts;
	}

	if (*list == ptbltonum(ptbl)) {
		*list = ptbl->ptbl_next;
		if (*list != PTBL_NULL)
			(numtoptbl(*list))->ptbl_prev = PTBL_NULL;
	} else {
		(numtoptbl(ptbl->ptbl_prev))->ptbl_next = ptbl->ptbl_next;
		if (ptbl->ptbl_next != PTBL_NULL)
			(numtoptbl(ptbl->ptbl_next))->ptbl_prev =
			    ptbl->ptbl_prev;
	}
	ptbl->ptbl_as = NULL;
	ptbl->ptbl_next = ptbl->ptbl_prev = PTBL_NULL;
}

static void
srmmu_sync(struct as *as, caddr_t addr, u_int len, u_int clearflag)
{
	register caddr_t	a, ea;
	register struct hment	*hme;
	struct as		*oas;
	register union ptpe	*ptpe;

	ASSERT(MUTEX_HELD(&hat_mutex));

	kpreempt_disable();
	oas = srmmu_setup(as, HAT_ALLOC);

	for (a = addr, ea = addr + len; a < ea; a += MMU_PAGESIZE) {
		ptpe = srmmu_ptefind(as, a);
		if (ptpe == NULL)
			continue;
		hme = ptetohme(&ptpe->pte);
		if (hme->hme_valid)
			srmmu_ptesync(hme->hme_page, hmetopte(hme),
				clearflag ? HAT_RMSYNC : HAT_RMSTAT);
	}

	if (oas != NULL)
		srmmu_setup(oas, HAT_DONTALLOC);
	kpreempt_enable();
}

void
mmu_setctx(ctx)
	struct ctx *ctx;
{
	/*
	 * We must make sure that there are no user windows
	 * in the register file when we switch contexts.
	 * Otherwise the flushed windows will go to the
	 * wrong place.
	 */
	flush_user_windows();
	mmu_setctxreg(ctx->c_num);
}

/*
 * Alocate a level 1 pt.
 */
static void
srmmu_l1alloc(srmmu)
	struct srmmu *srmmu;
{
	struct srmmu *victim;
	struct ctx *ctx;

	ASSERT(MUTEX_HELD(&hat_mutex));

	if (srmmufreel1 != NULL) {
		victim = srmmufreel1;
		srmmu_offlist(&srmmufreel1, victim);
		srmmu_onlist(&srmmufree, victim);
	} else {
		for (victim = numtosrmmu(srmmulru->srmmu_prev);
		    victim != srmmulru;
		    victim = numtosrmmu(victim->srmmu_prev))
			if (victim->srmmu_lockcnt == 0 &&
			    victim->srmmu_l1pt != NULL)
				break;
		if (victim == srmmulru) {
			mutex_exit(&hat_mutex);
			cmn_err(CE_PANIC, "srmmu_l1alloc");
		}
		/*
		 * If the victim has a ctx, substitute the kernel's l1
		 * entry for the current one.  This will cause the victim
		 * to fault as soon as he runs, since kl1pt has no user
		 * mappings.
		 */
		ctx = victim->srmmu_ctx;
		if (ctx != NULL)
			mmu_writeptp(&contexts[ctx->c_num],
			    PTPOF(ksrmmu->srmmu_l1pa),
			    NULL, 0, ctx->c_num);
	}
	srmmu->srmmu_l1pt = victim->srmmu_l1pt;
	srmmu->srmmu_l1pa = victim->srmmu_l1pa;
	victim->srmmu_l1pt = NULL;
	victim->srmmu_l1pa = -1;
	srmmu_l1setup(srmmu);
}

/*
 * Install l1 in context table.
 */
static void
srmmu_l1setup(srmmu)
	struct srmmu *srmmu;
{
	struct ctx *ctx = srmmu->srmmu_ctx;
	struct ptbl *ptbl;
	struct ptp *ptp;
	union ptpe ptpe;

	mmu_writeptp(&contexts[ctx->c_num], PTPOF(srmmu->srmmu_l1pa),
	    NULL, 0, ctx->c_num);

	/*
	 * Duplicate the kernel mappings. The portion below
	 * KERNELBASE is also invalidated.
	 */
	bcopy((caddr_t)kl1pt, (caddr_t)(srmmu->srmmu_l1pt),
	    sizeof (struct l1pt));

	/*
	 * Load up this hat's l2 pts.
	 */
	ptpe.ptp.EntryType = MMU_ET_PTP;
	for (ptbl = numtoptbl(srmmu->srmmu_l2pts); ptbl != NULL;
	    ptbl = numtoptbl(ptbl->ptbl_next)) {
		ptp = (struct ptp *)srmmu->srmmu_l1pt +
			getl1in(ptbl->ptbl_base);
		ptpe.ptp.PageTablePointer = ptetota(ptbltopte(ptbl));
		mmu_writeptp(ptp, ptpe.ptpe_int,
		    ptbl->ptbl_base, 1, ctx->c_num);
	}
}

/*
 * Destroy a level 2 page table.
 */
static void
srmmu_l2inval(as, addr)
	struct as *as;
	caddr_t addr;
{
	struct ptp *ptp, tptp;
	struct pte *pte;
	struct srmmu *srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	struct ctx *ctx;
	struct ptbl *ptbl;
	int i;

	ASSERT(srmmu->srmmu_l1pt != NULL);
	ptp = (struct ptp *)srmmu->srmmu_l1pt + getl1in(addr);
	mmu_readptp(ptp, &tptp);
	if (tptp.EntryType != MMU_ET_PTP)
		return;

	/*
	 * Temporarily steal the ctx so we don't flush at the page level.
	 * The loop thru the l2 and empty all its l3s.  We first write
	 * a ptp with just entry type invalid so srmmu_pteunload can
	 * still do a sw table walk.
	 */
	ctx = srmmu->srmmu_ctx;
	if (ctx != NULL) {
		tptp.EntryType = MMU_ET_INVALID;
		mmu_writeptp(ptp, *(u_int *)&tptp, addr, 1, ctx->c_num);
		srmmu->srmmu_ctx = NULL;
		srmmu->srmmu_invptp = ptp;
	}
	pte = ptptopte(tptp.PageTablePointer);
	ptbl = ptetoptbl(pte);
	for (i = 0, ptp = (struct ptp *)pte; i < NL2PTEPERPT; i++, ptp++) {
		mmu_readptp(ptp, &tptp);
		if (tptp.EntryType == MMU_ET_PTP) {
			pte = ptptopte(tptp.PageTablePointer);
			srmmu_ptblempty(ptetoptbl(pte));
		}
		if (ptbl->ptbl_validcnt == 0)
			break;
	}
	if (ptbl->ptbl_validcnt || ptbl->ptbl_lockcnt || ptbl->ptbl_keep) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "srmmu_l2inval bad ptbl");
	}

	/*
	 * Now write the invalid ptp and restore the ctx.
	 */
	mmu_writeptp(srmmu->srmmu_invptp, MMU_STD_INVALIDPTP, addr, 1, -1);
	srmmu->srmmu_ctx = ctx;
	srmmu->srmmu_invptp = NULL;
}

/*
 * Destroy a level 3 page table.
 */
static void
srmmu_l3inval(as, addr)
	struct as *as;
	caddr_t addr;
{
	struct ptp *ptp, tptp;
	struct pte *pte;
	struct srmmu *srmmu = (struct srmmu *)as->a_hat->hat_data[0];
	struct ctx *ctx;
	struct ptbl *ptbl;

	ASSERT(srmmu->srmmu_l1pt != NULL);
	ptp = (struct ptp *)srmmu->srmmu_l1pt + getl1in(addr);
	mmu_readptp(ptp, &tptp);
	if (tptp.EntryType != MMU_ET_PTP)
		return;
	ptp = (struct ptp *)ptptopte(tptp.PageTablePointer) + getl2in(addr);
	mmu_readptp(ptp, &tptp);
	if (tptp.EntryType != MMU_ET_PTP)
		return;

	/*
	 * Temporarily steal the ctx so we don't flush at the page level.
	 * Then empty the l3.  We first write a ptp with just entry type
	 * invalid so srmmu_pteunload can still do a sw table walk.
	 */
	pte = ptptopte(tptp.PageTablePointer);
	ctx = srmmu->srmmu_ctx;
	if (ctx != NULL) {
		tptp.EntryType = MMU_ET_INVALID;
		mmu_writeptp(ptp, *(u_int *)&tptp, addr, 2, ctx->c_num);
		srmmu->srmmu_ctx = NULL;
		srmmu->srmmu_invptp = ptp;
	}
	ptbl = ptetoptbl(pte);
	srmmu_ptblempty(ptbl);

	/*
	 * Now write the invalid ptp and restore the ctx.
	 */
	mmu_writeptp(srmmu->srmmu_invptp, MMU_STD_INVALIDPTP, addr, 2, -1);
	srmmu->srmmu_ctx = ctx;
	srmmu->srmmu_invptp = NULL;
}

/*
 * Put srmmu on list head.
 */
static void
srmmu_onlist(head, srmmu)
	struct srmmu **head;
	struct srmmu *srmmu;
{
	struct srmmu *osrmmu;
	u_short num;

	num = srmmutonum(srmmu);
	osrmmu = *head;
	if (osrmmu == NULL)
		srmmu->srmmu_next = srmmu->srmmu_prev = num;
	else {
		srmmu->srmmu_next = srmmutonum(osrmmu);
		srmmu->srmmu_prev = osrmmu->srmmu_prev;
		numtosrmmu(osrmmu->srmmu_prev)->srmmu_next = num;
		osrmmu->srmmu_prev = num;
	}
	*head = srmmu;
}

/*
 * Take srmmu off list head.
 */
static void
srmmu_offlist(head, srmmu)
	struct srmmu **head;
	struct srmmu *srmmu;
{
	if (*head == srmmu) {
		if (srmmu->srmmu_next == srmmu->srmmu_prev)
			*head = NULL;
		else
			*head = numtosrmmu(srmmu->srmmu_next);
	}
	numtosrmmu(srmmu->srmmu_prev)->srmmu_next = srmmu->srmmu_next;
	numtosrmmu(srmmu->srmmu_next)->srmmu_prev = srmmu->srmmu_prev;
}

static void
srmmu_allocdata()
{

	/*
	 * Allocate the srmmu structures.  The constants are figured by
	 * the startup code.
	 */
	if ((srmmus = (struct srmmu *)
	    kmem_zalloc(sizeof (struct srmmu) * nsrmmus, KM_NOSLEEP)) == NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "Cannot allocate memory for srmmu structs");
	}
	esrmmus = srmmus + nsrmmus;

	if ((ctxs = (struct ctx *)
	    kmem_zalloc(sizeof (struct ctx) * nctxs, KM_NOSLEEP)) == NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "Cannot allocate memory for ctx structs");
	}
	ectxs = ctxs + nctxs;

	if ((ptbls = (struct ptbl *)
	    kmem_zalloc(sizeof (struct ptbl) * npts, KM_NOSLEEP)) == NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "Cannot allocate memory for ptbl structs");
	}
	eptbls = ptbls + npts;

	if ((hments = (struct hment *)
	    kmem_zalloc(sizeof (struct hment) * npts * NL3PTEPERPT,
	    KM_NOSLEEP)) == NULL) {
		mutex_exit(&hat_mutex);
		cmn_err(CE_PANIC, "Cannot allocate memory for hment structs");
	}
	ehments = hments + npts * NL3PTEPERPT;
}
