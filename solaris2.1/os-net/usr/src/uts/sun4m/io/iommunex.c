/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)iommunex.c	1.33	92/07/14 SMI"

#include <sys/param.h>
#include <sys/conf.h>
#include <sys/sysmacros.h>
#include <sys/errno.h>
#include <sys/debug.h>
#include <sys/psw.h>
#include <sys/mmu.h>
#include <sys/pte.h>
#include <sys/ddidmareq.h>
#include <sys/devops.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>
#include <sys/ddi_implfuncs.h>
#include <sys/cpu.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>
#include <vm/seg.h>
#include <sys/map.h>
#include <sys/mman.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/page.h>
#include <sys/autoconf.h>
#include <sys/vmmac.h>
#include <sys/avintr.h>

#include <vm/hat_srmmu.h>
#include <sys/iommu.h>

/* a poor man's i/o activity logging */
/* #define	IOM_LOG */

#ifdef IOM_LOG
#define	XXMXPG	25

static int xxppc[XXMXPG+3];
static int xxppnc[XXMXPG+3];
static int xxpplog[XXMXPG+3];

static int xx0ncpp = 0;
static int xx0cpp = 0;

static int xxpp = 0;
static int xxraw = 0;

static int xxstill = 0;
#endif IOM_LOG

static int iommunex_debug = 0;
#define	RXPRINTF if (iommunex_debug) prom_printf

static int iommunex_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareq, ddi_dma_handle_t *handlep);

static int iommunex_dma_mctl(dev_info_t *dip, dev_info_t *rdip,
    ddi_dma_handle_t handle, enum ddi_dma_ctlops request,
    off_t *offp, u_int *lenp, caddr_t *objp, u_int cache_flags);

static int iommunex_ctlops(dev_info_t *, dev_info_t *, ddi_ctl_enum_t,
    void *, void *);

static struct bus_ops iommunex_bus_ops = {
	i_ddi_bus_map,
	i_ddi_get_intrspec,
	i_ddi_add_intrspec,
	i_ddi_remove_intrspec,
	i_ddi_map_fault,
	iommunex_dma_map,
	iommunex_dma_mctl,
	iommunex_ctlops,
	ddi_bus_prop_op
};

static int iommunex_identify(dev_info_t *);
static int iommunex_attach(dev_info_t *, ddi_attach_cmd_t);

static struct dev_ops iommu_ops = {
	DEVO_REV,
	0,		/* refcnt */
	ddi_no_info,	/* info */
	iommunex_identify,
	0,		/* probe */
	iommunex_attach,
	nodev,		/* detach */
	nodev,		/* reset */
	0,		/* cb_ops */
	&iommunex_bus_ops
};

#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module.  This one is a driver */
	"iommu nexus driver", /* Name of module. */
	&iommu_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

/*
 * This is the driver initialization routine.
 */

static int
_init(void)
{
	return (mod_install(&modlinkage));
}

static int
_fini(void)
{
	return (mod_remove(&modlinkage));
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int dvma_call_list_id = 0;	/*
					 * protected by ddi_callback_mutex
					 * (in ddi_set_callback(), and in
					 * real_callback_run())
					 */

static caddr_t dmaimplbase;		/* protected by dma_pool_lock */
static kmutex_t dma_pool_lock;

/*
 * iommunex_identify:
 */

static int
iommunex_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "iommu") == 0) {
		return (DDI_IDENTIFIED);
	}
	return (DDI_NOT_IDENTIFIED);
}

/*
 * iommunex_attach:
 *
 *	attach the iommu nexus.
 */

static int
iommunex_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	static char once = 1;
#ifdef IOM_LOG
	int i;
#endif IOM_LOG

	if (once) {
		mutex_init(&dma_pool_lock, "iommu dma pool lock",
		    MUTEX_DRIVER, (void *)-1);

#ifdef IOM_LOG
	for (i = 0; i < XXMXPG+3; i++) {
		xxpplog[i] = 0;
		xxppc[i] = 0;
		xxppnc[i] = 0;
	}
#endif IOM_LOG

		once = 0;
		ddi_report_dev(devi);
		return (DDI_SUCCESS);
	} else
		return (DDI_FAILURE);
}

/*
 * DMA routines
 */

/*
 * Shorthand defines
 */

#define	sr2iom_pg(npages)	((npages) * (MMU_PAGESIZE/IOMMU_PAGE_SIZE))

#define	DMAOBJ_PP_PP	dmao_obj.pp_obj.pp_pp
#define	DMAOBJ_PP_OFF	dmao_ogj.pp_obj.pp_offset
#define	ALO		dma_lim->dlim_addr_lo
#define	AHI		dma_lim->dlim_addr_hi
#define	OBJSIZE		dmareq->dmar_object.dmao_size
#define	ORIGVADDR	dmareq->dmar_object.dmao_obj.virt_obj.v_addr
#define	RED		((mp->dmai_rflags & DDI_DMA_REDZONE)? 1 : 0)
#define	DIRECTION	(mp->dmai_rflags & DDI_DMA_RDWR)
#define	PTECSIZE	(64)

/*
 * XXX: temporary
 */
#ifdef	IOC

#define	IOCACHE	(ioc && vme)
#define	IS_ODD_PFN(pfn) ((pfn) & 1)
extern int ioc;
#define	IOCACHED_SYS_VIRTUAL	\
	((mp->dmai_rflags & (DMP_LKSYSV|DMP_IOCACHE)) == \
	(DMP_LKSYSV|DMP_IOCACHE))
#else

#define	IOCACHE	0
#define	IOC_LINEMASK	0
#define	IOC_LINESIZE	0

#undef	DMP_IOCACHE
#define	DMP_IOCACHE	0

#define	check_ioctag(a)
#define	ioc_flush(x)
#define	IOCACHED_SYS_VIRTUAL	0

#endif

extern int impl_read_hwmap(struct as *, caddr_t, int, struct pte *, int);
extern u_long getdvmapages(int, u_long, u_long, u_int, int);
extern void putdvmapages(u_long, int);
extern int
dev2devdma(dev_info_t *, struct ddi_dma_req *, ddi_dma_impl_t *, void *, int);

/* #define	DMADEBUG */
#ifdef	DMADEBUG
static int dmadebug;
#else
#define	dmadebug	0
#endif	/* DMADEBUG */

#define	DMAPRINTF	if (dmadebug) printf
#define	DMAPRINT(x)			DMAPRINTF(x)
#define	DMAPRINT1(x, a)			DMAPRINTF(x, a)
#define	DMAPRINT2(x, a, b)		DMAPRINTF(x, a, b)
#define	DMAPRINT3(x, a, b, c)		DMAPRINTF(x, a, b, c)
#define	DMAPRINT4(x, a, b, c, d)	DMAPRINTF(x, a, b, c, d)
#define	DMAPRINT5(x, a, b, c, d, e)	DMAPRINTF(x, a, b, c, d, e)
#define	DMAPRINT6(x, a, b, c, d, e, f)	DMAPRINTF(x, a, b, c, d, e, f)

#ifdef IOC
static int
is_vme(dev_info_t *dip, dev_info_t *rdip)
{
	dev_info_t *pdip;

	for (pdip = rdip; pdip != dip; pdip = ddi_get_parent(pdip)) {
		if (strcmp(ddi_get_name(pdip), "vme") == 0) {
			return (1);
		}
	}
	return (0);
}
#endif

static int
iommunex_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareq, ddi_dma_handle_t *handlep)
{
	extern struct as kas;
	extern int use_cache;
	auto struct pte ptes[PTECSIZE + 1];
	auto struct pte *allocpte;
	register struct pte *ptep;
	ddi_dma_lim_t *dma_lim = dmareq->dmar_limits;
	register page_t *pp;
	register ddi_dma_impl_t *mp;
	struct as *as;
	u_int size, align, pfn;
	u_long addr, offset;
	int npages, rval;
	int memtype = 0;
	int naptes = 0;
	iommu_pte_t *piopte, *p_iom_start;
	int vme = 0;
	int real_npages, red;
	int start_padding = 0;
	int end_padding = 0;
	u_int iom_flag = 0;
	int i;
	u_long ioaddr;

#ifdef IOC
	int do_ioc;
#endif /* IOC */

#ifdef IOM_LOG
	int xxpgcnt;
#endif IOM_LOG


	vme = is_vme(dip, rdip);

	/*
	 * If we are going to IO cache something, make sure the minimum
	 * xfer size is at least an IOC_LINESIZE amount.
	 */
	if (vme && IOCACHE && (dmareq->dmar_flags & DDI_DMA_CONSISTENT) == 0) {
		dma_lim->dlim_minxfer =
		    max (dma_lim->dlim_minxfer, IOC_LINESIZE);
	}

	DMAPRINT6("dma_map: %s (%s) hi %x lo 0x%x min 0x%x burst 0x%x\n",
	    (handlep)? "alloc" : "advisory", ddi_get_name(rdip), AHI, ALO,
	    dma_lim->dlim_minxfer, dma_lim->dlim_burstsizes);

	/*
	 * If not an advisory call, get a dma record..
	 */

	if (handlep) {
		mutex_enter(&dma_pool_lock);
		mp = (ddi_dma_impl_t *) kmem_fast_alloc(&dmaimplbase,
		    sizeof (*mp), 2, (dmareq->dmar_fp == DDI_DMA_SLEEP) ?
		    KM_SLEEP : KM_NOSLEEP);
		mutex_exit(&dma_pool_lock);
		if (mp == 0) {
			rval = DDI_DMA_NORESOURCES;
			goto bad;
		}

		/*
		 * Save requestor's information
		 */

		mp->dmai_rdip = rdip;
		mp->dmai_rflags = dmareq->dmar_flags & DMP_DDIFLAGS;
		mp->dmai_minxfer = dma_lim->dlim_minxfer;
		mp->dmai_burstsizes = dma_lim->dlim_burstsizes;
		mp->dmai_object = dmareq->dmar_object;
		mp->dmai_offset = 0;
		mp->dmai_ndvmapages = 0;
		mp->dmai_minfo = 0;
	} else {
		mp = (ddi_dma_impl_t *) 0;
	}

	/*
	 * Validate range checks on dma limits
	 */

	if (dma_lim->dlim_burstsizes == 0) {
		rval = DDI_DMA_NOMAPPING;
		goto bad;
	}

	/*
	 * Check sanity for hi and lo address limits
	 */

	if (AHI <= ALO) {
		rval = DDI_DMA_NOMAPPING;
		goto bad;
	}

	/*
	 * The only valid address references we deal with here
	 * are in the Kernel's address range. This is because
	 * we are either going to map something across DVMA
	 * or we have the ability to directly access a kernel
	 * mapping (e.g., onboard ethernet on a sun4 and all
	 * dma masters on a sun4c).
	 */

	if (AHI < IOMMU_DVMA_BASE) {
		rval = DDI_DMA_NOMAPPING;
		goto bad;
	}

	size = OBJSIZE;
	if ((ALO + size > AHI) || (ALO + size <= ALO)) {
		if (!((ALO + size == 0) && (AHI == (u_long) -1))) {
			DMAPRINT("dma_map: size problem\n");
			if ((dmareq->dmar_flags & DDI_DMA_PARTIAL) == 0) {
				rval = DDI_DMA_TOOBIG;
				goto bad;
			}
			size = AHI - ALO;
		}
	}

	/*
	 * Validate the dma request.
	 *
	 * At the same time, determine whether or not the virtual address
	 * of the object to be mapped for I/O is already mapped (and locked)
	 * and addressable by the requestors dma engine.
	 */

	switch (dmareq->dmar_object.dmao_type) {
	default:
	case DMA_OTYP_PADDR:
		/*
		 * Not a supported type for this implementation
		 */
		rval = DDI_DMA_NOMAPPING;
		goto bad;


	case DMA_OTYP_VADDR:
		addr = (u_long) dmareq->dmar_object.dmao_obj.virt_obj.v_addr;
		offset = addr & MMU_PAGEOFFSET;
		as = dmareq->dmar_object.dmao_obj.virt_obj.v_as;
		if (as == (struct as *) 0)
			as = &kas;
		addr &= ~MMU_PAGEOFFSET;

		/*
		 * As a safety check and an optimization, check the entire
		 * passed range for being of the same type of memory and
		 * (usual case) all primary memory and at the same time,
		 * fetch the first chunk of ptes that we will need for
		 * doing any dma mapping. If the memory object is not all
		 * of the same type, that is an error. If the memory object
		 * is not primary memory, we will have to get clever here
		 * and now.
		 */

		npages = mmu_btopr(OBJSIZE + offset);

		if (npages > PTECSIZE + 1) {
			/*
			 * XXX: Need to call kmem_alloc with sleep here...
			 */
			allocpte = (struct pte *)
			    kmem_alloc(npages * sizeof (struct pte), KM_SLEEP);
			ASSERT(allocpte);
			if (mp)
				mp->dmai_minfo = (void *) allocpte;
			naptes = npages;
			ptep = allocpte;
		} else {
			ptep = ptes;
		}

		memtype = impl_read_hwmap(as, (caddr_t)addr, npages, ptep, 1);

		DMAPRINT4("dma_map: as %x addr %x off %x memtyp %d\n",
		    as, addr, offset, memtype);

		if (memtype < 0) {
			/*
			 * Memory type changes in the middle of the object.
			 */
			rval = DDI_DMA_NOMAPPING;
			goto bad;
		} else if (memtype != BT_OBMEM) {
			/*
			 * Object is not primary memory. Call another function
			 * to deal with this case. This function will check
			 * the legality of such a transfer, and fiddle with
			 * the dma handle, if appropriate, to finish setting
			 * it up. In the case where specific bus address
			 * values would go into a DMA cookie, the appropriate
			 * nexus drivers will then be required to deal with
			 * them. In the case where an MMU mapping is needed
			 * for the device to device transfer, well, we'll see.
			 */

			switch (memtype) {
			case BT_VME:
				if (!vme) {
					/* SBus -> VME not allowed */
					rval = DDI_DMA_NOMAPPING;
					goto bad;
				}

				/*
				 * must be VME -> VME
				 */
				rval = dev2devdma(rdip, dmareq, mp,
				    (void *)ptep, npages);
				if (rval == DDI_SUCCESS)
					goto out;
				else
					goto bad;

				/*NOTREACHED*/

			case BT_SBUS:
			case BT_VIDEO:
				/* go ahead and map it as usual. */
				break;

			case BT_OBIO:
			default:
				/*
				 * No DVMA into BT_OBIO.
				 */
				rval = DDI_DMA_NOMAPPING;
				goto bad;
			}

		} else {
			/*
			 * memory. make sure we don't IOCACHE iopb.
			 */
			if (mp &&
			    addr >= (u_long) mmu_ptob(KNCMAP_BASE) &&
			    addr < (u_long)mmu_ptob(
			    KNCMAP_BASE + KNCMAP_SIZE)) {
				mp->dmai_rflags |= DDI_DMA_CONSISTENT;
			}
		}

		pp = (page_t *) 0;
		break;

	case DMA_OTYP_PAGES:
		/*
		 * If this is an advisory call, then we're done.
		 */
		if (mp == 0) {
			goto out;
		}
		pp = dmareq->dmar_object.dmao_obj.pp_obj.pp_pp;
		offset = dmareq->dmar_object.dmao_obj.pp_obj.pp_offset;
		npages = mmu_btopr(OBJSIZE + offset);
		ptep = ptes;
		break;
	}

	/*
	 * At this point, we know for sure that we are going to need
	 * to do some mapping. If this is an advisory call, we're done
	 * because we already checked the legality of the DMA_OTYP_VADDR
	 * case above.
	 */

	if (mp == 0) {
		if (naptes) {
			kmem_free((caddr_t)allocpte,
			    naptes * sizeof (struct pte));
		}
		goto out;
	}

	/*
	 * At this point, we know that we are doing dma to or from memory
	 * that we have to allocate translation resources for and map.
	 *
	 * If we have an IO cache, see whether or not we can mark
	 * the transfer for enabling it.
	 */

#ifdef IOC
	if (IOCACHE &&
	    (do_ioc = is_iocable(mp, size, offset)) == IOC_LINE_LDIOC)
			mp->dmai_rflags |= DMP_IOCACHE;
#endif IOC

	/*
	 * Get the number of pages we need to allocate. If the request
	 * is marked DDI_DMA_PARTIAL, do the work necessary to set this
	 * up right. Up until now, npages is the total number of pages
	 * needed to map the entire object. We may rewrite npages to
	 * be the number of pages necessary to map a PTECSIZE window
	 * onto the object (including any beginning offset).
	 */

	if (mp->dmai_rflags & DDI_DMA_PARTIAL) {
		/*
		 * If the size was rewritten above due to device dma
		 * constraints, make sure that it still makes sense
		 * to attempt anything. Also, in this case, the
		 * ability to do a dma mapping at all predominates
		 * over any attempt at optimizing the size of such
		 * a mapping.
		 *
		 * XXX: Well, we don't really do any optimization here.
		 * XXX: We have the device's dma speed (in kb/s), but
		 * XXX: that is for some future microoptimization.
		 */

		if (size != OBJSIZE) {
			/*
			 * If the request is for partial mapping arrangement,
			 * the device has to be able to address at least the
			 * size of the window we are establishing.
			 */
			if (size < mmu_ptob(PTECSIZE + mmu_btopr(offset))) {
				rval = DDI_DMA_NOMAPPING;
				goto bad;
			}
			npages = mmu_btopr(size + offset);
		}
		/*
		 * If the size requested is less than a moderate amt,
		 * skip the partial mapping stuff- it's not worth the
		 * effort.
		 */
		if (npages > PTECSIZE + 1) {
			npages = PTECSIZE + mmu_btopr(offset);
			size = mmu_ptob(PTECSIZE);
			DMAPRINT4("dma_map: SZ %x pg %x sz %x ua %x\n",
			    OBJSIZE, npages, size, addr + offset);
		} else {
			mp->dmai_rflags ^= DDI_DMA_PARTIAL;
		}
	} else {
		/*
		 * We really need to have a running check
		 * of the amount of dvma pages available,
		 * but that is too hard. We hope that the
		 * amount of space 'permanently' taken
		 * up out of the beginning pool of dvma
		 * pages is not significant.
		 *
		 * We give more slack to requestors who
		 * cannot do partial mappings, but we
		 * do not give them carte blanche.
		 */
		if (npages >= mmu_btop(IOMMU_DVMA_RANGE) - 0x40) {
			rval = DDI_DMA_TOOBIG;
			goto bad;
		}
	}

	/*
	 * Establish dmai_size to be the size of the
	 * area we are mapping, not including any redzone,
	 * but accounting for any offset we are starting
	 * from. Note that this may be quite distinct from
	 * the actual size of the object itself.
	 *
	 * NOTE: napges, size does NOT include the paddings
	 *	 for IOC.
	 */

	mp->dmai_size = size;
	/*
	 * this records pages in IOMMU's view !!!!
	 */
	mp->dmai_ndvmapages = sr2iom_pg(npages);

	/*
	 * Okay- we have to do some mapping here. We either have
	 * to produce an alias mapping for a passed virtual address,
	 * or to produce a new mapping for a list of pages.
	 *
	 * Try and get a vac aligned DVMA mapping (if VAC_IOCOHERENT).
	 */

#ifdef IOC
	if (IOCACHE)
		/*
		 * On VME devices with IOC, we default a even page
		 * alignment requirement but this may be overwritten
		 * by the even stronger requirement, vac alignment,
		 * which is the following if (vac) test.
		 */
		align = (u_int) 0;
	else
#endif IOC
		align = (u_int) -1;

	if (vac) {
		extern int vac_mask;

		if (pp != NULL) {
			mutex_enter(&hat_mutex);
			if (pp->p_mapping != NULL)
				align = (u_int)
				    hmetovaddr(pp->p_mapping) & vac_mask;
			mutex_exit(&hat_mutex);
		} else {
			align = addr & vac_mask;
		}
	}

	red = RED;

#ifdef IOC
	/*
	 * we need a padding if we start with an odd pfn.
	 */
	if (IOCACHE) {
		if (IS_ODD_PFN(iommu_btop(align))) {
			start_padding = 1;
		}

		if (!IS_ODD_PFN(iommu_btop(align) + sr2iom_pg(npages) - 1)) {
			end_padding = 1;
			/*
			 * don't waste a page for red zone since
			 * we just paded a page at the end.
			 */
			if (red)
				red = 0;
		}
	}
#endif IOC

	ioaddr = getdvmapages(sr2iom_pg(npages) + start_padding
		+ end_padding + red, ALO, AHI,
		(start_padding) ? align - IOMMU_PAGE_SIZE : align,
		(dmareq->dmar_fp == DDI_DMA_SLEEP) ? 1 : 0);

	if (ioaddr == 0) {
		if (dmareq->dmar_fp == DDI_DMA_SLEEP)
			rval = DDI_DMA_NOMAPPING;
		else
			rval = DDI_DMA_NORESOURCES;
		goto bad;
	}

	if (start_padding)
		ioaddr += IOMMU_PAGE_SIZE;

	/*
	 * establish real virtual address for caller
	 * This field is invariant throughout the
	 * life of the mapping.
	 */

	mp->dmai_mapping = (u_long) (ioaddr + offset);

	/*
	 * At this point we have a range of virtual address allocated
	 * with which we now have to map to the requested object.
	 */

	piopte = iommu_ptefind(ioaddr);
	ASSERT(piopte != NULL);

	if (mp-> dmai_rflags & DDI_DMA_READ)
		iom_flag |= IOM_WRITE;

#ifdef IOM_LOG
	if (pp)
		xxpgcnt = 1;
	else
		xxpgcnt = 0;
#endif IOM_LOG

	while (npages > 0) {
		/* always starts with non-$ DVMA */
		iom_flag &= ~IOM_CACHE;

		/*
		 * First, fetch the pte(s) we're interested in.
		 */
		mutex_enter(&hat_mutex);
		if (pp) {
			pfn = page_pptonum(pp);

			if (pp->p_mapping != NULL) {
				/*
				 * For VAC machines.
				 */
				if (vac && !PP_ISNC(pp)) {
					extern int vac_mask;

					if (((u_int) hmetovaddr(
					    pp->p_mapping) & vac_mask)
					    == (ioaddr & vac_mask)) {
						iom_flag |= IOM_CACHE;

#ifdef IOM_LOG
						if (xxpgcnt <= XXMXPG)
							xxppc[xxpgcnt]++;
						else
							xxppc[XXMXPG+1]++;
#endif IOM_LOG

					} else {
						/*
						 * NOTE: this is the case
						 * where the page is marked as
						 * $able in system MMU but we
						 * cannot alias it on the
						 * IOMMU, so we have to flush
						 * out the cache and do a
						 * non-$ DVMA on this page.
						 */
						srmmu_vacsync(pfn);
#ifdef IOM_LOG
						if (xxpgcnt <= XXMXPG)
							xxppnc[xxpgcnt]++;
						else
							xxppnc[XXMXPG+1]++;
#endif IOM_LOG

					}
				}

				/*
				 * For PAC machines.
				 */
				if (!vac && use_cache && !PP_ISNC(pp)) {
						iom_flag |= IOM_CACHE;
				}
			} else {
				/*
				 * For PAC machines. It makes sense to
				 * stick the data into PAC since we
				 * don't need to have mappings to get
				 * into the right $-lines for PAC.
				 */
				if (!vac && use_cache && !PP_ISNC(pp)) {
					iom_flag |= IOM_CACHE;
				}
#ifdef IOM_LOG
				if (PP_ISNC(pp))
					xx0ncpp++;
				else
					xx0cpp++;
#endif IOM_LOG
			}
		} else {
			pfn = MAKE_PFNUM(ptep);
			/*
			 * whether it's VAC or PAC, it works
			 * the same way here.
			 */
			if (use_cache && ptep->Cacheable)
				iom_flag |= IOM_CACHE;
		}
		mutex_exit(&hat_mutex);

		/*
		 * We're breaking the rules here a bit.
		 *
		 * Since we're not using the hat layer,
		 * we won't grab hat_mutex. This is an
		 * important speed optimization.
		 *
		 * And now map it in. The for loop is to handle the case
		 * where system MMU has a larger pagesize than IOMMU's.
		 *
		 * NOTE: we cannot handle the case where IOMMU page size
		 *	 is larger than the system MMU's.
		 */
		for (i = 0; i < (MMU_PAGESIZE/IOMMU_PAGE_SIZE); i++) {
			iommu_pteload(piopte, pfn, iom_flag);

#ifdef IOC
			if (IOCACHE) {
				/*
				 * setup IOC.
				 */
				ioc_setup(iommu_btop(ioaddr), (do_ioc |
				    ((iom_flag & IOM_WRITE) ?
				    IOC_LINE_WRITE : 0)));
			}
#endif /* IOC */
			piopte++;
			pfn++;
			ioaddr += IOMMU_PAGE_SIZE;
		}

		/*
		 * adjust values of interest
		 */
		npages--;

		if (pp) {
			pp = pp->p_next;
#ifdef IOM_LOG
			xxpp++;
			xxpgcnt++;
#endif IOM_LOG
		} else {
			ptep++;
#ifdef IOM_LOG
			xxraw++;
#endif IOM_LOG
		}
	}

#ifdef IOM_LOG
		if (xxpgcnt) {
			xxpgcnt--;
			if (xxpgcnt <= XXMXPG)
				xxpplog[xxpgcnt]++;
			else
				xxpplog[XXMXPG+1]++;
		}
#endif IOM_LOG

	/*
	 * Establish the redzone, if required.
	 */

	if (red) {
		iommu_pteunload(piopte);
	}

out:
	/*
	 * return success
	 */

	if (mp) {
		DMAPRINT4("dma_map: handle %x flags %x kaddr %x size %x\n", mp,
		    mp->dmai_rflags, mp->dmai_mapping, mp->dmai_size);
		*handlep = (ddi_dma_handle_t) mp;
		if (mp->dmai_rflags & DDI_DMA_PARTIAL) {
			return (DDI_DMA_PARTIAL_MAP);
		} else {
			if (naptes) {
				kmem_free((caddr_t) allocpte,
				    naptes * sizeof (struct pte));
				mp->dmai_minfo = (void *) 0;
			}
			return (DDI_DMA_MAPPED);
		}
	} else {
		return (DDI_DMA_MAPOK);
	}
bad:
	if (naptes) {
		kmem_free((caddr_t) allocpte, naptes * sizeof (struct pte));
	}

	if (mp) {
		mutex_enter(&dma_pool_lock);
		kmem_fast_free(&dmaimplbase, (caddr_t) mp);
		mutex_exit(&dma_pool_lock);
	}
	if (rval == DDI_DMA_NORESOURCES &&
	    dmareq->dmar_fp != DDI_DMA_DONTWAIT) {
		ddi_set_callback(dmareq->dmar_fp,
		    dmareq->dmar_arg, &dvma_call_list_id);
	}
	return (rval);
}

/*
 * For non-coherent caches (sunergy), we always flush reads.
 * We also flush writes on machines with writeback caches.
 */
#define	IOMMU_NC_FLUSH()					\
{								\
	if (!(cache & CACHE_IOCOHERENT) &&			\
	    ((mp->dmai_rflags & DDI_DMA_READ) ||		\
	    (cache & CACHE_WRITEBACK))) {			\
		ASSERT((cache & CACHE_VAC) == 0);		\
		if (cache & CACHE_PAC)				\
			pac_flushall();				\
	}							\
}

static int
iommunex_dma_mctl(dev_info_t *dip, dev_info_t *rdip,
    ddi_dma_handle_t handle, enum ddi_dma_ctlops request,
    off_t *offp, u_int *lenp,
    caddr_t *objp, u_int cache_flags)
{
	extern struct as kas;
	register u_long addr, offset;
	register u_int npages;
	register ddi_dma_cookie_t *cp;
	register ddi_dma_impl_t *mp = (ddi_dma_impl_t *) handle;

	DMAPRINT1("dma_mctl: handle %x ", mp);

	switch (request) {
	case DDI_DMA_FREE:
	{
		int red;
		int start_padding = 0;
		int end_padding = 0;
		int vme = 0;

		addr = mp->dmai_mapping & ~IOMMU_PAGE_OFFSET;
		npages = mp-> dmai_ndvmapages;

		/*
		 * flush IOC and do a free DDI_DMA_SYNC_FORCPU.
		 */

		if (mp->dmai_rflags & DDI_DMA_READ) {
#ifdef IOC
			if (mp->dmai_rflags & DMP_IOCACHE && npages) {
				int tpages = npages;
				u_int tpfn = iommu_btop(addr);
				while (tpages-- > 0) {
					ioc_flush(tpfn);
					tpfn++;
				}

				/*
				 * read tag once to make sure it's really
				 * flushed. per 4m spec.
				 */
				ioc_read_tag(--tpfn);
			}

#endif /* IOC */
			sync_wrt_buf(addr, mp->dmai_rflags,
			    DDI_DMA_SYNC_FORCPU);
			IOMMU_NC_FLUSH();
		}

		if (npages)
			iommu_unload((caddr_t)addr, npages);

		red = RED;


#ifdef IOC
		vme = is_vme(dip, rdip);

		/*
		 * need to recover the padding pages.
		 */
		if (IOCACHE) {
			/*
			 * see if we padded at the beginning, and if we did,
			 * adjust the addr and bump up number of pages
			 * to be unloaded
			 */
			if (IS_ODD_PFN(iommu_btop(addr))) {
				start_padding = 1;
			}

			/*
			 * similarly check whether we padded at the end.
			 */
			if (! IS_ODD_PFN(iommu_btop(addr) + npages - 1)) {
				end_padding = 1;
				if (red)
					red = 0;
			}
		}
#endif /* IOC */

		if (mp->dmai_minfo) {
			kmem_free((caddr_t)mp->dmai_minfo,
			    npages * sizeof (struct pte));
		}

		if (npages) {
			putdvmapages((start_padding) ?
			    addr - IOMMU_PAGE_SIZE : addr,
			    npages + start_padding + end_padding + red);
		}

		/*
		 * put impl struct back on free list
		 */

		mutex_enter(&dma_pool_lock);
		kmem_fast_free(&dmaimplbase, (caddr_t)mp);
		mutex_exit(&dma_pool_lock);

		/*
		 * Now that we've freed some resource,
		 * if there is anybody waiting for it
		 * try and get them going.
		 */
		if (dvma_call_list_id != 0) {
			ddi_run_callback(&dvma_call_list_id);
		}
		break;
	}
	case DDI_DMA_SYNC:
	{
		int vme;

		DMAPRINT("sync\n");
		addr = mp->dmai_mapping & ~IOMMU_PAGE_OFFSET;
		npages = mp-> dmai_ndvmapages;

		if (cache_flags == DDI_DMA_SYNC_FORKERNEL)
			cache_flags = DDI_DMA_SYNC_FORCPU;

		if (cache_flags == DDI_DMA_SYNC_FORCPU && npages) {
			if (mp->dmai_rflags & DDI_DMA_READ) {
#ifdef IOC
				if (mp->dmai_rflags & DMP_IOCACHE) {
					int tpages = npages;
					u_int tpfn = iommu_btop(addr);

					while (tpages-- > 0) {
						ioc_flush(tpfn);
						tpfn++;
					}

					ioc_read_tag(--tpfn);
				}

#endif /* IOC */
				sync_wrt_buf(addr, mp->dmai_rflags,
				    DDI_DMA_SYNC_FORCPU);
				IOMMU_NC_FLUSH();
			}

		}
		if (cache_flags == DDI_DMA_SYNC_FORDEV && npages) {
#ifdef IOC
			vme = is_vme(dip, rdip);
			if (IOCACHE) {
				int tpages = npages;
				u_int tpfn = iommu_btop(addr);
				u_int do_ioc;

				if (mp->dmai_rflags & DMP_IOCACHE)
					do_ioc = IOC_LINE_LDIOC;
				else
					do_ioc = IOC_LINE_NOIOC;

				while (tpages-- > 0) {
					ioc_setup(tpfn, (do_ioc |
					    ((mp->dmai_rflags & DDI_DMA_READ) ?
					    IOC_LINE_WRITE : 0)));
					tpfn++;
				}
			}
#endif /* IOC */
		}
		break;
	}
	case DDI_DMA_HTOC:
		/*
		 * Note that we are *not* cognizant of partial mappings
		 * at this level. We only support offsets for cookies
		 * that would then stick within the current mapping for
		 * a device.
		 *
		 * XXX: should we return an error if the resultant cookie
		 * XXX: is less than minxfer?
		 */
		DMAPRINT3("htoc off %x mapping %x size %x\n",
		    (u_long) *offp, mp->dmai_mapping, mp->dmai_size);
		addr = (u_long) *offp;
		if (addr >= (u_long) mp->dmai_size) {
			return (DDI_FAILURE);
		}
		cp = (ddi_dma_cookie_t *) objp;
		cp->dmac_notused = 0;
		cp->dmac_address = (mp->dmai_mapping + addr);
		cp->dmac_size =
		    mp->dmai_mapping + mp->dmai_size - cp->dmac_address;
		cp->dmac_type = 0;
		break;

	case DDI_DMA_KVADDR:

		DMAPRINT("kvaddr not supported\n");
		return (DDI_FAILURE);

	case DDI_DMA_MOVWIN:
	{
		auto struct pte local;
		register struct pte *ptep;
		register page_t *pp;
		u_long kaddr, winsize, newoff, flags;
		int vac_still_aliased;
		iommu_pte_t *piopte;
		u_int iom_flag = 0;
		u_int pfn;
		int i;
		int vme = 0;
		int do_ioc;

		extern int use_cache;

		offset = mp->dmai_mapping & IOMMU_PAGE_OFFSET;
		winsize = iommu_ptob(mp->dmai_ndvmapages - iommu_btopr(offset));

		DMAPRINT3("movwin off %x len %x winsize %x\n", *offp, *lenp,
		    winsize);

		if ((mp->dmai_rflags & DDI_DMA_PARTIAL) == 0) {
			return (DDI_FAILURE);
		}

		if (*lenp != (u_int) -1 && *lenp != winsize) {
			DMAPRINT("bad length\n");
			return (DDI_FAILURE);
		}
		newoff = (u_long) *offp;
		if (newoff & (winsize - 1)) {
			DMAPRINT("bad off\n");
			return (DDI_FAILURE);
		}

		if (newoff == mp->dmai_offset) {
			/*
			 * Nothing to do...
			 */
			break;
		}

		/*
		 * Check out new address...
		 */
		if (newoff > mp->dmai_object.dmao_size - mp->dmai_minxfer) {
			DMAPRINT("newoff out of range\n");
			return (DDI_FAILURE);
		}

		/*
		 * Be nice, do a SYNC_FORCPU then unload the old mapping.
		 */
		addr = mp->dmai_mapping & ~IOMMU_PAGE_OFFSET;
		npages = mp-> dmai_ndvmapages;

		/*
		 * flush IOC and do a free DDI_DMA_SYNC_FORCPU.
		 */
		if (mp->dmai_rflags & DDI_DMA_READ) {
#ifdef IOC
			if (mp->dmai_rflags & DMP_IOCACHE && npages) {
				int tpages = npages;
				u_int tpfn = iommu_btop(addr);

				while (tpages-- > 0) {
					ioc_flush(tpfn);
					tpfn++;
				}

				ioc_read_tag(--tpfn);
			}
#endif	/* IOC */
			sync_wrt_buf(addr, mp->dmai_rflags,
			    DDI_DMA_SYNC_FORCPU);
			IOMMU_NC_FLUSH();
		}

		if (npages)
			iommu_unload((caddr_t)addr, npages);

		mp->dmai_offset = newoff;
		mp->dmai_size = mp->dmai_object.dmao_size - newoff;
		mp->dmai_size = MIN (mp->dmai_size, winsize);

		if (mp->dmai_object.dmao_type == DMA_OTYP_VADDR) {
			extern int vac_mask;

			ptep = (struct pte *) mp->dmai_minfo;
			ASSERT(ptep != NULL);
			ptep = ptep + (newoff >> MMU_PAGESHIFT);

			if (vac)
				vac_still_aliased = ((u_int)
				    (mp->dmai_object.dmao_obj.virt_obj.v_addr
				    + newoff) & vac_mask) ==
					(mp-> dmai_mapping & vac_mask);

#ifdef IOM_LOG
			if (vac_still_aliased)
				xxstill++;
#endif IOM_LOG

			DMAPRINT2("dma_mctl: remap newoff %x pte idx %d\n",
			    newoff, newoff >> MMU_PAGESHIFT);
			pp = (page_t *) 0;
		} else {
			ptep = &local;
			pp = mp->dmai_object.DMAOBJ_PP_PP;
			flags = 0;
			while (flags < newoff) {
				pp = pp->p_next;
				flags += MMU_PAGESIZE;
			}
		}

		/*
		 * The original page offset is always held in dmai_mapping
		 */
		addr = mp->dmai_mapping;
		npages = mmu_btopr (mp->dmai_size + (addr & MMU_PAGEOFFSET));

		DMAPRINT1("dma_mctl: remapping %d pages\n", npages);

#ifdef IOC
		vme = is_vme(dip, rdip);
#endif IOC

		piopte = iommu_ptefind(addr);
		ASSERT(piopte != NULL);

		if (mp->dmai_rflags & DDI_DMA_READ)
			iom_flag |= IOM_WRITE;

		while (npages > 0) {
			/* always starts with non-$ DVMA */
			iom_flag &= ~IOM_CACHE;

			/*
			 * First, fetch the pte(s) we're interested in.
			 */
			mutex_enter(&hat_mutex);
			if (pp) {
				pfn = page_pptonum(pp);

				if (pp->p_mapping != NULL) {
					if (vac && !PP_ISNC(pp)) {
						extern int vac_mask;

						if (((u_int) hmetovaddr(
						    pp->p_mapping) & vac_mask)
						    == (addr & vac_mask)) {
							iom_flag |= IOM_CACHE;
						} else {
							/*
							 * NOTE: this is the
							 * case where the page
							 * is marked as $able
							 * in SRMMU but we can
							 * not alias it on
							 * the IOMMU.
							 * We have to flush out
							 * the cache and do a
							 * non-$ DVMA on this
							 * page.
							 */
							srmmu_vacsync(pfn);
						}
					}

					if (!vac && use_cache && !PP_ISNC(pp)) {
						iom_flag |= IOM_CACHE;
					}

				} else {
					if (!vac && use_cache && !PP_ISNC(pp)) {
						iom_flag |= IOM_CACHE;
					}
				}
			} else {
				pfn = MAKE_PFNUM(ptep);
				if (vac && ptep->Cacheable) {
					if (vac_still_aliased)
						iom_flag |= IOM_CACHE;
					else
						/*
						 * Oops, it's no longer
						 * vac aliased.
						 */
						srmmu_vacsync(pfn);
				}

				if (!vac && use_cache && ptep->Cacheable) {
					iom_flag |= IOM_CACHE;
				}
			}
			mutex_exit(&hat_mutex);

			/*
			 * We're breaking the rules here a bit.
			 *
			 * Since we're not using the hat layer,
			 * we won't grab hat_mutex. This is an
			 * important speed optimization.
			 *
			 * And now map it in. The loop is to handle the case
			 * where system MMU has a larger pagesize than IOMMU's.
			 *
			 * NOTE: we cannot handle the case where IOMMU page
			 *	 size is larger than the system MMU's.
			 */
			for (i = 0; i < (MMU_PAGESIZE/IOMMU_PAGE_SIZE); i++) {
				iommu_pteload(piopte, pfn, iom_flag);

#ifdef IOC
				if (IOCACHE) {
					/*
					 * setup IOC.
					 */
					if (mp->dmai_rflags & DMP_IOCACHE)
						do_ioc = IOC_LINE_LDIOC;
					else
						do_ioc = IOC_LINE_NOIOC;
					ioc_setup(iommu_btop(addr),
					    (do_ioc | ((iom_flag & IOM_WRITE) ?
					    IOC_LINE_WRITE : 0)));
				}
#endif /* IOC */
				piopte++;
				pfn++;
				addr += IOMMU_PAGE_SIZE;
			}

			/*
			 * adjust values of interest
			 */
			npages--;
			if (pp) {
				pp = pp->p_next;
			} else {
				ptep++;
			}
		}

		if ((cp = (ddi_dma_cookie_t *) objp) != 0) {
			cp->dmac_notused = 0;
			cp->dmac_address = mp->dmai_mapping;
			cp->dmac_size = mp->dmai_size;
			cp->dmac_type = 0;
		}
		*offp = (off_t) newoff;
		*lenp = (u_int) winsize;
		break;
	}
	case DDI_DMA_REPWIN:
		if ((mp->dmai_rflags & DDI_DMA_PARTIAL) == 0) {
			DMAPRINT("repwin fail\n");
			return (DDI_FAILURE);
		}
		*offp = (off_t) mp->dmai_offset;
		addr = mp->dmai_ndvmapages -
		    iommu_btopr(mp->dmai_mapping & IOMMU_PAGE_OFFSET);
		*lenp = (u_int) mmu_ptob (addr);
		DMAPRINT2("repwin off %x len %x\n", mp->dmai_offset,
		    mp->dmai_size);
		break;

	case DDI_DMA_GETERR:
		DMAPRINT("geterr\n");
		break;

	case DDI_DMA_COFF:
		cp = (ddi_dma_cookie_t *) offp;
		addr = cp->dmac_address;
		if (addr < mp->dmai_mapping ||
		    addr >= mp->dmai_mapping + mp->dmai_size)
			return (DDI_FAILURE);
		*objp = (caddr_t) (addr - mp->dmai_mapping);
		DMAPRINT3("coff off %x mapping %x size %x\n",
		    (u_long) *objp, mp->dmai_mapping, mp->dmai_size);
		break;

	default:
		DMAPRINT1("unknown 0%x\n", request);
		return (DDI_FAILURE);
	}
	return (DDI_SUCCESS);
}

static int
dev2devdma(dev_info_t *rdip, struct ddi_dma_req *dmareq, ddi_dma_impl_t *mp,
    void *ptes, int nptes)
{
	struct dma_phys_mapc pd;
	pd.dma_req = dmareq;
	pd.mp = mp;
	pd.nptes = nptes;
	pd.ptes = ptes;
	return (ddi_ctlops(rdip, rdip, DDI_CTLOPS_DMAPMAPC, 0, (void *)&pd));
}

static int
sync_wrt_buf(u_long ioaddr, int flag, int cacheflag)
{
	iommu_pte_t *piopte;

	/*
	 * now we deal with write buffers
	 */

	piopte = iommu_ptefind(ioaddr);

	if (piopte != NULL) {
		/*
		 * We are nice, we flush at DMA_FREE time too! In
		 * case someone forgets to call DMA_SYNC.
		 */
		if (cacheflag == DDI_DMA_SYNC_FORCPU && flag & DDI_DMA_READ)
			flush_writebuffers();
	} else {
		prom_printf("sync_wrt_buf: bad ioaddr= 0x%x\n", ioaddr);
	}
}

static int
iommunex_report_dev(dev_info_t *dip, dev_info_t *rdip)
{
	register int i, n;
	register dev_info_t *pdev;
	extern int impl_bustype(u_int);

	if (DEVI_PD(rdip) == NULL)
		return (DDI_FAILURE);

	pdev = (dev_info_t *)DEVI(rdip)->devi_parent;
	cmn_err(CE_CONT, "?%s%d at %s%d",
	    DEVI(rdip)->devi_name, DEVI(rdip)->devi_instance,
	    DEVI(pdev)->devi_name, DEVI(pdev)->devi_instance);

	for (i = 0, n = sparc_pd_getnreg(rdip); i < n; i++) {

		register struct regspec *rp = sparc_pd_getreg(rdip, i);
		register char *name;

		if (i == 0)
			cmn_err(CE_CONT, "?: ");
		else
			cmn_err(CE_CONT, "? and ");

		switch (impl_bustype(PTE_BUSTYPE_PFN(rp->regspec_bustype,
		    mmu_btop(rp->regspec_addr)))) {

		case BT_OBIO:
			name = "obio";
			break;

		default:
			cmn_err(CE_CONT, "?space %x offset %x",
			    rp->regspec_bustype, rp->regspec_addr);
			continue;
		}
		cmn_err(CE_CONT, "?%s 0x%x", name, rp->regspec_addr);
	}

	/*
	 * We'd report interrupts here if any of our immediate
	 * children had any.
	 */
	cmn_err(CE_CONT, "?\n");
	return (DDI_SUCCESS);
}

static int
iommunex_ctlops(dev_info_t *dip, dev_info_t *rdip, ddi_ctl_enum_t op,
    void *a, void *r)
{
	switch (op) {

	case DDI_CTLOPS_REPORTDEV:
		return (iommunex_report_dev(dip, rdip));

	/*
	 * XXX	Bugid 1087610 - we need to deal with DDI_CTLOPS_PTOB etc.
	 */

	default:
		return (ddi_ctlops(dip, rdip, op, a, r));
	}
}
