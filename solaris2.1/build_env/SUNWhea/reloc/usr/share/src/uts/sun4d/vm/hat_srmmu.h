/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

/*
 * VM - Hardware Address Translation management.
 *
 * This file describes the contents of the sun referernce mmu (srmmu)
 * specific hat data structures and the srmmu specific hat procedures.
 * The machine independent interface is described in <vm/hat.h>.
 */

#ifndef _VM_HAT_SRMMU_H
#define	_VM_HAT_SRMMU_H

#pragma ident	"@(#)hat_srmmu.h	1.51	92/09/26 SMI"

#include <sys/t_lock.h>
#include <vm/hat.h>
#include <sys/types.h>
#include <sys/mmu.h>
#include <sys/pte.h>
#include <vm/seg.h>
#include <vm/page.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Software context structure. There is a one to one map from these context
 * structures to entries into the context (root) table of the Sparc Reference
 * MMU.
 * To conserve memory, efforts have been made to eliminate a few
 * of the things that were once stored in this structure.
 * XXX - Since the context number can be calculated from the
 * position that this structure is in the 'ctxs' array, c_num
 * could also be eliminated too.  This may be more trouble than it
 * is worth though. For a machine with 4096 contexts this would
 * save 4 pages.
 */

struct ctx {
	u_int c_num;		/* hardware info (context number) */
	struct as *c_as;	/* back pointer to the address space */
};

/*
 * Page table structure. There is one of these for each level 2 and level 3
 * page table in the system.
 */
struct ptbl {
	u_short		ptbl_lockcnt;	/* lock count for table */
	u_short		ptbl_keep : 1;	/* keep it */
	u_short		ptbl_validcnt : 15;	/* valid count for table */
	struct as	*ptbl_as;	/* address space using table */
	caddr_t		ptbl_base;	/* base address within address space */
	u_short		ptbl_next;	/* next table for address space */
	u_short		ptbl_prev;	/* previous table for address space */
};

struct l3pt {
	struct pte pte[MMU_NPTE_THREE];
};

struct l2pt {
	union ptpe ptpe[MMU_NPTE_TWO];
};

struct l1pt {
	union ptpe ptpe[MMU_NPTE_ONE];
};

/*
 * The srmmu structure is the mmu dependent hardware address translation
 * structure linked to the address space structure to show the translation.
 * provided by the srmmu for an address space.
 *
 * If srmmu_valid is NULL, there are no translations for the address space.
 */
struct srmmu {
	u_short	srmmu_next;	/* next srmmu on free/lru list */
	u_short	srmmu_prev;	/* previous srmmu on free/lru list */
	u_int	srmmu_l1pa;	/* physical addr of level 1 table */
	struct l1pt *srmmu_l1pt;	/* l1 page table */
	u_short	srmmu_l2pts;	/* level 2 tables for this hat */
	u_short	srmmu_l3pts;	/* level 3 tables for this hat */
	struct ctx *srmmu_ctx;	/* index into root context table */
	int	srmmu_lockcnt;	/* locked ptes in this hat */
	u_int	srmmu_cpusran;	/* mask of CPUs that have run in this as */
};

/*
 * Starting with context 0, the first NUM_LOCKED_CTXS contexts
 * are locked so that srmmu_getctx can't steal any of these
 * contexts.  At the time this software was being developed, the
 * only context that needs to be locked is context 0, the kernel
 * context, and so this constant was originally defined to be 1.
 */
#define	NUM_LOCKED_CTXS 1

/*
 * This mask allows assembly code to extract the l1pfn from an int.
 */

#define	HAT_L1PFNMASK	MMU_STD_PAGEMASK
#define	HAT_L1PFNSHIFT	MMU_STD_PAGESHIFT

/*
 * Flags to pass to srmmu_pteunload().
 */
#define	HAT_NOSYNC	0x00
#define	HAT_RMSYNC	0x01
#define	HAT_NCSYNC	0x02
#define	HAT_INVSYNC	0x04
#define	HAT_VADDR	0x08
#define	HAT_RMSTAT	0x10

/*
 * Flags to pass to srmmu_pteload() and segkmem_mapin().
 *
 * NOTE:  PTELD_LOCK, PTELD_NOSYNC and PTELD_ADVLOAD must be defined
 *	  as HAT_LOCK, HAT_NOSYNCLOAD and HAT_ADVLOAD since we currently
 *	  don't convert flags specified by the caller to SRMMU specific
 *	  flags.
 */
#define	PTELD_LOCK	HAT_LOCK	/* 0x01 */
#define	PTELD_INTREP	0x02
#define	PTELD_NOSYNC	HAT_NOSYNCLOAD	/* 0x04 */
#define	PTELD_ADVLOAD	HAT_ADVLOAD	/* 0x08 */
#define	PTELD_IOCACHE	0x10

#ifdef VMEMEM
#define	PTELD_OBMEM	0x20	/* force OBMEM if that isn't the default */
#endif /* VMEMEM */

/*
 * Limit on number of page tables because we use indices in the hat struct.
 * This allows for up to approximately:
 * 64K (l3 tables) * 64 (ptes/table) * 4K (bytes/page) = 16G to be
 * mapped at any one time!!!  Galaxy uses only one ASI (0) for
 * main memory, which means that the maximum possible memory size
 * is 4G.  Actual systems will probably have much less.	 sun4d
 * will have at maximum about 5G actual physical memory.  While it
 * is true that memory is often mapped multiple times when
 * processes share memory, it would be unusual for there to be
 * a significant amount of sharing when 5G is mapped.  Even if
 * there were alot of sharing, 16G is still good enough to map
 * memory 3.2 times (for sun4d)!  Furthermore, note that since
 * the page tables are managed as a stealable resource in a pool,
 * the system will still work when demand exceeds this already
 * ridiculously generous limits.
 * Low-end desktop machines that have between 4 & 64MB of memory
 * require that the size of structures be kept as compact as possible.
 */
#define	MAX_PTBLS	((1 << 16) - 1)
#define	PTBL_NULL	MAX_PTBLS

/*
 * Macros to define constant virtual locations.
 */
/* V_L1PT_ADDR* defined in devaddr.h */
/*
 * L1PT should only be used by srmmu_mapl1pt
 */
#define	L1PT		((struct l1pt *)V_L1PT_ADDR)

/*
 * L1PT_PTE should only be used by srmmu_mapl1pt
 */
#define	L1PT_PTE	(L1PT_pte)

/*
 * Used by srmmu_xlate to indicate the current context
 * should be used.  When we have a machine with 4G contexts
 * we'll pick a new value.
 */
#define	CUR_CTX		(-1)

/*
 * These macros extract the indices into the various page tables for
 * a given virtual address.
 */
#define	getl1in(a)   ((u_int) MMU_L1_INDEX((u_int)a))
#define	getl2in(a)   ((u_int) MMU_L2_INDEX((u_int)a))
#define	getl3in(a)   ((u_int) MMU_L3_INDEX((u_int)a))

/*
 * This macro takes a pte and returns a pointer to the page struct (if any)
 * that refers to the same page.
 */

/*
 * NOTE: The hat layer should not have to get the lock on a
 * page, since it will only be modifying the p_mapping field,
 * and this can be only done by the hat layer, which is already
 * protected by the hat_mutex.
 * Therefore, only ptetopp_n should be used.
 */

/*
 * find the pp without setting a lock.  we already have
 * the lock.
 */
#define	ptetopp_n(a)    (pte_valid(a) ? \
	page_numtopp_nolock((a)->PhysicalPageNumber) : NULL)

/*
 * NOTE: This should not be needed by the hat layer!
 * get the shared lock to the page when converting from pte to pp.
 */
#define	ptetopp_s(a)    (pte_valid(a) ? \
	page_numtopp_nowait((a)->PhysicalPageNumber, PG_SHARED) : NULL)

/*
 * NOTE: This should not be needed by the hat layer!
 * get the exclusive lock to the page when converting from
 * pte to pp.
 */
#define	ptetopp_e(a)    (pte_valid(a) ? \
	page_numtopp_nowait((a)->PhysicalPageNumber, PG_EXCL) : NULL)

/*
 * This macro takes an ptbl number and returns a pointer to the ptbl struct.
 */
#define	numtoptbl(num)	((num) == PTBL_NULL ? NULL : &ptbls[(num)])

/*
 * This macro takes a ptbl pointer and returns the ptbl number.
 */
#define	ptbltonum(a) ((a) == NULL ? PTBL_NULL : (a) - ptbls)

#define	numtosrmmu(num)	(&srmmus[(num)])
#define	srmmutonum(a)	((a) - srmmus)

/*
 * This macro takes a pte pointer and returns the pte number.
 */
#define	ptetonum(a)   ((a) - ptes)

/*
 * This macro take a hme pointer and returns the hme number
 */
#define	hmetonum(b)	((b) - hments)

/*
 * This macro takes a pte num and translates it into a hme pointer
 */
#define	numtohme(num) (&hments[(num)])

/*
 * This macro takes a hme and translates it into a pte
 */
#define	hmetopte(b) ((b) == NULL ? NULL : &ptes[((b) - hments)])

/*
 * This macro takes the table address field of a ptp structure and returns
 * a pointer to the page table it implies.
 */
#define	tatopte(ta)  ((struct pte *)((u_int)ptes + \
	(u_int)(((pa_t)(ta) << MMU_STD_PTPSHIFT) - pts_addr)))

/*
 * This macro takes a PageTablePointer (as is found in a ptp struct)
 * which points a physical address and
 * and converts it into a pointer to the first pte in the table implied
 * by that PageTablePointer as a virtual address
 * XXX how's this different from the tatopte macro?
 */
#define	ptptopte(ptp)  ((struct pte *)((u_int)ptes + \
	(u_int)(((pa_t)(ptp) << MMU_STD_PTPSHIFT) - pts_addr)))

/*
 * This macro takes a pointer to a pte structure and returns an integer
 * that can be used as a table address for a page table starting at that
 * pte.
 */
#define	ptetota(a)    ((u_int)((pts_addr + ((u_int)(a) - \
	(u_int)ptes)) >> MMU_STD_PTPSHIFT))

/*
 * This macro takes a pointer to a pte sturcture and returns the offset of
 * the pte in its page table.
 */
#define	ptetooff(a)   (((a) - ptes) & (NL3PTEPERPT - 1))
/*
 * This macro takes a pointer to a pte structure and returns the virtual
 * offset of the page in its page table.
 */
#define	ptetovoff(a)  (mmu_ptob(ptetooff(a)))
/*
 * This macro takes a ptbl pointer and returns a pointer to the first pte
 * in the ptbl.
 */
#define	ptbltopte(arg)	 (&ptes[((struct ptbl *)(arg) - ptbls) << NL3PTESHIFT])

/*
 * This macro takes a ptbl pointer and returns a pointer to the first hme
 * in the ptbl.
 */

#define	ptbltohme(arg)	  (&hments[((struct ptbl *)(arg) - ptbls) << \
	NL3PTESHIFT])
/*
 * This macro takes a pte and returns a pointer to the ptbl struct
 * for the page table containing the pte.
 */
#define	ptetoptbl(arg)	 (&ptbls[((struct pte *)(arg) - ptes) >> NL3PTESHIFT])

#define	ptetohme(arg)	 (&hments[((struct pte *)(arg) - ptes)])

/*
 * This macro takes a hme and returns a pointer to the ptbl struct
 * for the page table containing the hme.
 */
#define	hmetoptbl(a) ((a) == (struct hment *)NULL ? (struct ptbl *)PTBL_NULL : \
	&ptbls[((struct hment *)(a) - hments) >> NL3PTESHIFT])

/*
 * This macro takes a pte and returns the virtual address that
 * it maps.
 */
#define	ptetovaddr(a)	(ptetoptbl(a)->ptbl_base + ptetovoff(a))

/*
 * This macro takes a hme and returns the virtual address that
 * it maps.
 */
#define	hmetovaddr(a)	(ptetovaddr(hmetopte((a))))

/*
 * page table pointer to physical address (36 bits) and back.
 */
#define	ptp_to_pa(ptp)	(((pa_t) ((u_int) (ptp) & ~PTE_ETYPEMASK)) << 4)
#define	pa_to_ptp(pa)	((u_int) ((pa) >> 4) | MMU_ET_PTP)

/*
 * The srmmu_l1pa field of struct srmmu is only a u_int, but we
 * want to be able to contain the physial address of any possible
 * level-1 table, which is a 36-bit address.  Since the level-1
 * tables have to be aligned on a 1k boundary, we can shift the 36-bit
 * physical address by 10 when storing it in srmmu_l1pa.  (We only
 * need to shift by 4, but 10 seemed more "natural.")
 *
 * These macros convert a physical address to a shifted l1pa, and
 * convert an l1pa to page table pointer.
 */
#define	pa_to_l1pa(pa)		((u_int) ((pa) >> 10))
#define	l1pa_to_ptp(l1pa)	pa_to_ptp((pa_t)(l1pa) << 10)

/*
 * This macro synchronizes the I/O Mapper to a kernel pte mapping if
 * appropriate.
 */
#ifdef IOC
#define	IOMAP_SYNC(addr, ptr)	{ if (addr >= (caddr_t)SYSBASE) \
		((struct pte *)(V_IOMAP_ADDR))[ \
		mmu_btop((u_int)addr - SYSBASE)] = *ptr; }
#else
#define	IOMAP_SYNC(addr, ptr)
#endif

/*
 * We'll define these to be nothing for now.
 */
#define	CAPTURE_CPUS
#define	RELEASE_CPUS
#define	XCALL_PROLOG
#define	XCALL_EPILOG

#if defined(_KERNEL)

extern kmutex_t hat_mutex;

#ifndef _NO_LONGLONG
/*
 * pa_t is used for the 36-bit addresses to which the
 * SRMMU can map.  It should be called paddr_t, but that's
 * defined in sys/types.h (although no one really uses it).
 */
typedef unsigned long long pa_t;
#else
/*
 * The only compiler that doesn't understand long long is
 * the 4.x native cc.  Since that's only used for genassym
 * we can set pa_t to something harmless, and it doesn't
 * matter because genassym doesn't use pa_t.
 */
typedef unsigned long pa_t;
#endif

/*
 * These operations are not supported by the SRMMU hat code.
 */
#define	srmmu_asload(vaddr)
#define	srmmu_exec(oas, ostka, stksz, nas, nstka, flag)	0

/*
 * These routines are all MMU-SPECIFIC interfaces to the srmmu routines.
 * These routines are called from machine specific places to do the
 * dirty work for things like boot initialization, mapin/mapout and
 * first level fault handling.
 */
#ifdef __STDC__
void srmmu_ptecopy(struct pte *, struct pte *);
void srmmu_pteload(struct as *, caddr_t, struct page *, struct pte *, int);
void srmmu_mempte(struct page *, u_int, struct pte *, caddr_t);
u_int srmmu_vtop_prot(caddr_t, u_int);
u_int srmmu_ptov_prot(struct pte *);
union ptpe *srmmu_ptefind(struct as *, caddr_t);
struct ptbl *srmmu_ptblreserve(caddr_t, int);
struct as *srmmu_setup(struct as *, int);
u_int srmmu_update_pte(struct pte *pte, u_int newpte, caddr_t va, int lvl,
    int carryrm);

int srmmu_xlate(int ctx, caddr_t va, pa_t *pap, union ptpe *ptep, int *lvlp);
int srmmu_pte_pa(int ctx, caddr_t va, pa_t *ptepap, int *lvlp);

/*
 * conversion functions, 4m passes addresses as u_int so we'll
 * do the same to keep the code similar
 */
u_int va_to_pfn(u_int vaddr);		/* used in kvm_init() */
pa_t va_to_pa(u_int vaddr);		/* used in startup() and hat_srmmu.c */

/*
 * assembly routines used by hat_srmmu.c
 */
u_int ldphys36(pa_t paddr);
u_int stphys36(pa_t paddr, u_int val);
#endif

/*
 * Since the sun4m implemenatation always has page tables locked for the
 * entire kernel address space, srmmu_reserve() isn't needed. If srmmu_reserve()
 * is ever redefined to work on non-kernel addresses, it will have to be
 * implemented.
 */
#define	srmmu_reserve(as, addr, len)

/*
 * This data is used in MACHINE-SPECIFIC places.
 */
extern	struct ctx *ctxs, *ectxs;
extern	struct ptp *contexts, *econtexts;	/* The real context table */
extern	struct l1pt *l1pts, *el1pts;
extern	struct ptbl *ptbls, *eptbls;
extern	struct pte *ptes, *eptes;
extern	struct hment *hments, *ehments;
extern	struct srmmu *srmmus, *esrmmus;

extern	struct ctx *kctx;
extern	struct l1pt *kl1pt;
extern	struct srmmu *ksrmmu;

extern	u_int nctxs;
extern	u_int nl1pts;
extern	u_int npts;
extern	u_int nsrmmus;
extern	pa_t pts_addr;

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_HAT_SRMMU_H */
