/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _VM_HAT_SUNM_H
#define	_VM_HAT_SUNM_H

#pragma ident	"@(#)hat_sunm.h	1.14	92/08/25 SMI" /* from S5R4 1.4 */

#include <sys/t_lock.h>
#include <vm/page.h>
#include <vm/hat.h>
#include <sys/mmu.h>
#include <sys/pte.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * VM - Hardware Address Translation management.
 *
 * This file describes the contents of the machine specific
 * hat data structures and the machine specific hat procedures.
 * The machine independent interface is described in <vm/hat.h>.
 */

/* private data for the sun mmu hat */
struct sunm {
	struct	ctx	*sunm_ctx;	/* hardware ctx info (if any) */
	struct	pmgrp	*sunm_pmgrps;	/* pmgrps belonging to this hat */
	struct	smgrp	*sunm_smgrps;	/* smgrps belonging to this hat */
	u_int		sunm_pmgldcnt;	/* number of pmgrps loaded in HW */
};

struct ctx {
	u_char	c_lock;			/* this ctx is locked */
	u_char	c_clean;		/* this ctx has no lines in cache */
	u_char	c_num;			/* hardware info (context number) */
	u_short	c_time;			/* pseudo-time for ctx lru */
	struct	as *c_as;		/* back pointer to address space */
};

struct sment {
	struct	pmgrp *sme_pmg;		/* what pmeg this maps */
	int	sme_valid;
};

struct smgrp {
	u_int	smg_lock: 1;
	u_int	smg_num: 15;		/* hardware info (smgrp #) */
	u_short	smg_keepcnt;		/* `keep' count */
	struct	as *smg_as;		/* address space using this smgrp */
	caddr_t	smg_base;		/* base address within address space */
	struct	smgrp *smg_next;	/* next smgrp for this as */
	struct	smgrp *smg_prev;	/* previous smgrp for this as */
	struct	sment *smg_sme;		/* sment array for this smgrp */
};


struct pmgrp {
	u_int	pmg_lock: 1;
	u_int	pmg_mapped: 1;		/* pmgrp is pointed to from seg map */
	u_int	pmg_num: 14;		/* hardware info (pmgrp #) */
	u_short	pmg_keepcnt;		/* `keep' count */
	struct	as *pmg_as;		/* address space using this pmgrp */
	caddr_t	pmg_base;		/* base address within address space */
	struct	pmgrp *pmg_next;	/* next pmgrp for this as */
	struct	pmgrp *pmg_prev;	/* previous pmgrp for this as */
	struct	sment *pmg_sme;		/* ptr to the sment for this pmgrp */
	struct	hment pmg_hme[NPMENTPERPMGRP];	/* hment array for this pmgrp */
	struct  pte   pmg_pte[NPMENTPERPMGRP];	/* SW copies of PTE's */
};

struct hwpmg {
	struct	pmgrp	*hwp_pmgrp;	/* pointer to SW pmgrp */
	struct	hwpmg	*hwp_next;	/* used in HW free list */
};

struct pmgseg {
	struct pmgrp	*pms_base;
	struct pmgseg	*pms_next;
	int		pms_size;
};

#define	PMGNUM_SW	0x3fff		/* magic pmgnum for software pmegs */

/*
 * Flags to pass to hat_pteunload() and hat_ptesync().
 */
#define	HAT_NOSYNC	0x00
#define	HAT_RMSYNC	0x01
#define	HAT_NCSYNC	0x02
#define	HAT_INVSYNC	0x04
#define	HAT_VADDR	0x08
#define	HAT_RMSTAT	0x10

/*
 * Flags to pass to hat_pteload() and segkmem_mapin().
 *
 * NOTE:  PTELD_LOCK, PTELD_NOSYNC and PTELD_ADVLOAD must be defined
 *	  as HAT_LOCK, HAT_NOSYNCLOAD and HAT_ADVLOAD since we currently
 *	  don't convert flags specified by the caller to SUN MMU specific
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

#ifdef _KERNEL

/*
 * Hat_mutex locks the hat layer.
 * It must be acquired to change any of the hat data structures;
 * also protects the p_ref, p_mod, p_nc, p_tnc bits and p_mapping
 * of the page struct.
 */
extern  kmutex_t hat_mutex;

/*
 * The sun mmu requires a reserved pmgrp (and smgrp for three level mmus)
 * that it uses for invalid portions of a context.  Startup code should
 * verify that they are invalid as changes in the bootup environment have
 * tended to use these mappings.
 */
extern	struct pmgrp *pmgrp_invalid;

#ifdef MMU_3LEVEL
extern  struct smgrp *smgrp_invalid;
#endif /* MMU_3LEVEL */

#if defined(__STDC__)
/*
 * These routines are all MACHINE-SPECIFIC interfaces to the hat routines.
 * These routines are called from machine specific places to do the
 * dirty work for things like boot initialization, mapin/mapout and
 * first level fault handling.
 */

/*
 * Boot time initialization routines.
 */
void	sunm_pmginit();
void	sunm_pmgreserve(struct as *, caddr_t);
void	sunm_pmgshuffle();
void	sunm_smginit();
void	sunm_smgreserve(struct as *, caddr_t);

/*
 * Reserve hat resources for the address range. In this implementation, this
 * means allocating and locking the pmegs. This currently only works with
 * kernel addresses.
 */
void	sunm_reserve(struct as *, caddr_t, u_int);

/*
 * Called by UNIX during pagefault to insure a context is allocated
 * for this address space and that the ctx time is updated.  Also
 * used internally before all operations involving the translation
 * hardware if you need to be in the correct context for the operation.
 * Done inline for performance reasons.
 */
struct	as *sunm_setup(struct as *, int);

void	sunm_pteload(struct as *, caddr_t, page_t *, struct pte, int);
u_int	sunm_vtop_prot(u_int);
void	sunm_mempte(page_t *, u_int, struct pte *);

#else /* !__STDC__ */
void	sunm_pmginit();
void	sunm_pmgreserve();	/* seg, addr */
void	sunm_getctx();		/* as */
void	sunm_reserve();		/* seg *, addr, len */
struct	as *sunm_setup();	/* as, allocflag */
void	sunm_pteload();		/* seg, addr, pp, pte, lock */
u_int	sunm_vtop_prot();	/* vprot */
void	sunm_mempte();		/* pp, vprot, ppte */
#endif /* !__STDC__ */

#endif /* _KERNEL */

/*
 * hat layer statistics.
 */

/*
 * Context, smeg, and pmeg statistics.
 */
struct vmhatstat {

	/* Context allocation statistics */
	u_int	vh_ctxfree;		/* ctx allocs without a ctx steal */
	u_int	vh_ctxstealclean;	/* ctx allocs requiring a ctx steal */
	u_int	vh_ctxstealflush;	/* ctx allocs requiring a ctx steal */
	u_int	vh_ctxmappmgs;		/* pmgs mapped at ctx allocation */

	/* SW pmg statistics */
	u_int	vh_pmgallocfree;	/* pmg allocs without a pmg steal */
	u_int	vh_pmgallocsteal;	/* pmg allocs requiring a pmg steal */

	/* HW pmg map and load/unload statistics */
	u_int	vh_pmgmap;		/* mappings of loaded pmgs */
	u_int	vh_pmgldfree;		/* allocs of free HW pmg */
	u_int	vh_pmgldnoctx;		/* allocs of HW pmg with no ctx */
	u_int	vh_pmgldcleanctx;	/* allocs of HW pmg with clean ctx */
	u_int	vh_pmgldflush;		/* allocs of HW pmg needing flush */
	u_int	vh_pmgldnomap;    /* allocs of HW pmg taking unmapped pmg */

	/* sunm_fault statitistics */
	u_int	vh_faultmap;		/* sunm_fault mapped HW pmg */
	u_int	vh_faultload;		/* sunm_fault loaded SW pmg in HW */
	u_int	vh_faultinhw;		/* sunm_fault failed to resolve fault */
	u_int	vh_faultnopmg;		/* sunm_fault failed to resolve fault */
	u_int	vh_faultctx;		/* sunm_fault setup context */

	/* HW smg allocation statistics */
	u_int	vh_smgfree;
	u_int	vh_smgnoctx;
	u_int	vh_smgcleanctx;
	u_int	vh_smgflush;

	/* added later to the end not to break pmegstat */
	u_int	vh_pmgallochas;		/* has already a pmeg */

	/* pmgseg statistics */
	u_int	vh_pmsalloc;
	u_int	vh_pmsfree;
	u_int	vh_pmsallocfail;

};

/*
 * Page cacheability statistics.
 */
struct cache_stats {
	int cs_ionc;		/* non-cached IO translations */
	int cs_ioc;		/* cached IO translations */
	int cs_knc;		/* non-cached kernel translations */
	int cs_kc;		/* cached kernel translations */
	int cs_unc;		/* non-cached user translations */
	int cs_uc;		/* cached user translations */
	int cs_other;		/* other non-type 0 pages */
	int cs_iowantchg;	/* # of IO cached to NC changes skipped */
	int cs_kchange;		/* # of kernel cached to non-cached changes */
	int cs_uchange;		/* # of user cached to non-cached changes */
	int cs_unloadfix;	/* # of unload's that made pages cachable */
	int cs_unloadnofix;	/* # of  " that didn't made pages cachable */
	int cs_skip;		/* XXX should be after cs_other */
};

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_HAT_SUNM_H */
