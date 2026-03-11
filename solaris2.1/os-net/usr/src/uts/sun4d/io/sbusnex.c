/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)sbusnex.c	1.58	92/10/01 SMI"

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>
#include <sys/cmn_err.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/debug.h>
#include <sys/sysmacros.h>
#include <sys/avintr.h>
#include <sys/psw.h>

#include <vm/seg.h>
#include <sys/map.h>
#include <sys/mman.h>
#include <sys/mmu.h>
#include <sys/pte.h>
#include <vm/hat.h>

#include <sys/iommu.h>

/*
 * Configuration information
 */

static int sbus_to_sparc(int), sparc_to_sbus(int);

static int
sbus_ctlops(dev_info_t *, dev_info_t *, ddi_ctl_enum_t, void *, void *);

static int
sbus_dma_map(dev_info_t *, dev_info_t *, struct ddi_dma_req *,
	ddi_dma_handle_t *);

static int
sbus_dma_mctl(dev_info_t *dip, dev_info_t *rdip, ddi_dma_handle_t handle,
	enum ddi_dma_ctlops request, off_t *offp, u_int *lenp,
	caddr_t *objp, u_int flags);

static int
sbus_add_intrspec(dev_info_t *dip, dev_info_t *rdip,
	ddi_intrspec_t intrspec, ddi_iblock_cookie_t *iblock_cookiep,
	ddi_idevice_cookie_t *idevice_cookiep,
	u_int (*int_handler)(caddr_t int_handler_arg),
	caddr_t int_handler_arg, int kind);

static void
sbus_remove_intrspec(dev_info_t *dip, dev_info_t *rdip,
	ddi_intrspec_t intrspec, ddi_iblock_cookie_t iblock_cookiep);

static struct bus_ops sbus_bus_ops = {
	i_ddi_bus_map,
	i_ddi_get_intrspec,
	sbus_add_intrspec,
	sbus_remove_intrspec,
	i_ddi_map_fault,
	sbus_dma_map,
	sbus_dma_mctl,
	sbus_ctlops,
	ddi_bus_prop_op
};

static int sbus_identify(dev_info_t *);
static int sbus_attach(dev_info_t *, ddi_attach_cmd_t cmd);

static struct dev_ops sbus_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ddi_no_info,		/* info */
	sbus_identify,		/* identify */
	0,			/* probe */
	sbus_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	(struct cb_ops *)0,	/* driver operations */
	&sbus_bus_ops		/* bus operations */
};

static int dvma_call_list_id = 0;	/* XXX protected by ? */
static caddr_t dmaimplbase;		/* protected by dma_pool_lock */
static kmutex_t dma_pool_lock;

static int fd_sbus_slot_id(dev_info_t *dip, dev_info_t *rdip);
static int fd_target_slot_id(struct pte *ptep);
static int fd_target_sbus_id(struct dma_phys_mapc *pd);

#define	SBI_INDEX(device_id)	(xdb_sbus_unit(device_id))

extern struct sbus_private sbus_pri_data[];

#define	get_autovec_base(dip) \
	(((struct sbus_private *)(DEVI((dip))->devi_driver_data))->vec)

#include <sys/modctl.h>
extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops, 	/* Type of module.  This one is a driver */
	"SBus nexus driver",	/* Name of module. */
	&sbus_ops,		/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

/*
 * These are the module initialization routines.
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

static int sbusnex_debug = 0;
#define	DPRINT	if (sbusnex_debug) printf

static int sbus_burst_sizes;
static int sbus_max_burst_size, sbus_min_burst_size;

static int
sbus_identify(dev_info_t *devi)
{
	char *name = ddi_get_name(devi);
	int rc = DDI_NOT_IDENTIFIED;

	if (strcmp(name, "sbus") == 0) {
		rc = DDI_IDENTIFIED;
	} else if (strcmp(name, "sbi") == 0) {
		rc = DDI_IDENTIFIED;
	}

	return (rc);
}

static char *mapstr = "sbus map space";

/*ARGSUSED*/
static int
sbus_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	static int first_sbus = 1; /* current unit number for attach */

	struct sbus_private *pprivate;
	int parent_node_id;
	int node_id;
	int device_id;
	int sbus_index;

	parent_node_id = ddi_get_nodeid(ddi_get_parent(devi));
	node_id = ddi_get_nodeid(devi);
	device_id = get_deviceid(node_id, parent_node_id);
	sbus_index = SBI_INDEX(device_id);

	if (first_sbus) {
		mutex_init(&dma_pool_lock, "rootnex dma pool lock",
			MUTEX_DEFAULT, NULL);

		/*
		 * this is actually the burst size that SBI
		 * can take as a target. It's known to support all
		 * Sbus transfers but we get it from OBP anyway.
		 */
		sbus_burst_sizes =
			ddi_getprop(DDI_DEV_T_ANY, devi,
				DDI_PROP_DONTPASS, "burst-sizes", -1);
		sbus_max_burst_size = 1 << (ddi_fls(sbus_burst_sizes) - 1);
		sbus_min_burst_size = 1 << (ddi_ffs(sbus_burst_sizes) - 1);

		first_sbus = 0;
	}

	/*
	 * We increment the unit number for each sbus we see.
	 */
	pprivate = &sbus_pri_data[sbus_index];

	/* save private data ptr */
	ddi_set_driver_private(devi, (caddr_t) pprivate);

#ifdef	DEBUG
	DPRINT("sbus: devi= 0x%x\n, pprivate=0x%x\n", devi, pprivate);
#endif /* DEBUG */

	pprivate->sbi_id = device_id;

	/*
	 * Map in SBI registers. Note, rnumber 1 is for sbi registers,
	 * rnumber 2 is for IOPTEs. Sbi reg has 1 page, but IOPTEs has
	 * 16 pages (64K). This may eat up too much kernelmap when
	 * mapping all MX_SBUS of them. But kernelmap is being enlargd now ...
	 * (it's current size is about 4.5M).
	 */

	if (ddi_map_regs(devi, 1, (caddr_t *)&pprivate->va_sbi, 0, 0)) {
		cmn_err(CE_CONT, "?sbus%d: unable to map SBI registers\n",
				sbus_index);
		return (-1);
	}

	/* map in XPT */
	if (ddi_map_regs(devi, 2, (caddr_t *)&pprivate->va_xpt, 0, 0)) {
		cmn_err(CE_CONT, "?sbus%d: unable to map XPT registers\n",
				sbus_index);
		return (-1);
	}

	/* initialize the resource map */
	pprivate->map = (struct map *)
		kmem_zalloc(sizeof (struct map) * SBUSMAP_FRAG, KM_NOSLEEP);

	if (pprivate->map == NULL) {
		cmn_err(CE_PANIC, "sbus_attach: kmem_zalloc failed\n");
	}

	mapinit(pprivate->map, (long) SBUSMAP_SIZE,
		(u_long) SBUSMAP_BASE, mapstr, SBUSMAP_FRAG);

	/* let intr.c knows about our interrupt list ... */
	nexus_note_sbus(sbus_index, pprivate->vec);

	/* now clean up the hardware */
	iommu_init(pprivate->va_xpt);
	stream_dvma_init(pprivate->va_sbi);

	ddi_report_dev(devi);
	return (0);
}


/*
 * DMA routines- for all sunmmu machines.
 */

static void sync_stream_buf(struct sbus_private *ppri, int slot_id,
	u_long ioaddr, int dmaflag, int cacheflag);

/*
 * Shorthand defines
 */

#define	DMAOBJ_PP_PP	dmao_obj.pp_obj.pp_pp
#define	DMAOBJ_PP_OFF	dmao_ogj.pp_obj.pp_offset
#define	ALO		dma_lim->dlim_addr_lo
#define	AHI		dma_lim->dlim_addr_hi
#define	OBJSIZE		dmareq->dmar_object.dmao_size
#define	ORIGVADDR	dmareq->dmar_object.dmao_obj.virt_obj.v_addr
#define	RED		((mp->dmai_rflags & DDI_DMA_REDZONE)? 1 : 0)
#define	DIRECTION	(mp->dmai_rflags & DDI_DMA_RDWR)
#define	PTECSIZE	(64)

extern int locked_kaddr(caddr_t, u_int, u_int, u_int);
extern int impl_read_hwmap(struct as *, caddr_t, int, struct pte *, int);
extern u_long getdvmapages(int, u_long, u_long, u_int, int, struct map *);
extern void putdvmapages(u_long, int, struct map *);

#define	DMADEBUG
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

int
sbus_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareq, ddi_dma_handle_t *handlep)
{
	extern struct as kas;
	auto struct pte ptes[PTECSIZE + 1];
	auto struct pte *allocpte;
	register struct pte *ptep;
	ddi_dma_lim_t *dma_lim = dmareq->dmar_limits;
	register page_t *pp;
	register ddi_dma_impl_t *mp;
	struct as *as;
	u_int size;
	u_int align = (u_int) -1;
	u_long addr, ioaddr, offset;
	int npages, rval;
	int memtype = 0;
	int naptes = 0;
	iommu_pte_t *piopte;
	u_int pfn;
	u_int iom_flag = 0;
	struct sbus_private *ppri =
		(struct sbus_private *) ddi_get_driver_private(dip);
	int slot_id = -1;	/* slot id for the DVMA master */
	int target_slot = -1;	/* slot id for the DVMA slave */
	int target_burst_sizes = 0;
	extern int stream_dvma;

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

		DMAPRINT1("sbus_dma_map: handlep != 0, mp= 0x%x\n",
			(u_int)(mp));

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
		mp->dmai_object = dmareq->dmar_object;
		mp->dmai_offset = 0;
		mp->dmai_ndvmapages = 0;
		mp->dmai_minfo = 0;
	} else {
		mp = (ddi_dma_impl_t *) 0;
	}

	/*
	 * Check sanity for hi and lo address limits
	 */

	if (AHI <= ALO) {
		rval = DDI_DMA_NOMAPPING;
		DMAPRINT("AHI <= ALO\n");
		goto bad;
	}

	if (AHI < IOMMU_DVMA_BASE) {
		rval = DDI_DMA_NOMAPPING;
		DMAPRINT("!(ALO >= IOMMU_DVMA_BASE)\n");
		goto bad;
	}

	size = OBJSIZE;
	if (ALO + size > AHI || ALO + size <= ALO) {
		if (!(ALO + size == 0 && AHI == (u_long) -1)) {
			DMAPRINT("dma_map: size problem\n");
			if ((dmareq->dmar_flags & DDI_DMA_PARTIAL) == 0) {
				rval = DDI_DMA_TOOBIG;
				DMAPRINT("(dmareq->dmar_flags & "
				    "DDI_DMA_PARTIAL) == 0\n");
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
			 * XXX: Need to call kmem_zalloc with sleep here...
			 */
			allocpte = (struct pte *)
			    kmem_zalloc(npages * sizeof (struct pte), KM_SLEEP);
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
		} else if (memtype > 0) {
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
cmn_err(CE_CONT, "?dev to dev DVMA!\n");

			target_slot = fd_target_slot_id(ptep);
			if (ppri->burst_size[target_slot] == 0) {
				target_burst_sizes = ddi_getprop(DDI_DEV_T_ANY,
				    rdip, DDI_PROP_DONTPASS, "burst-sizes", -1);

				if (target_burst_sizes == -1) {
					/*
					 * no burst size known to us, so we'll
					 * set it as a non-burstable device.
					 * but it should at be able to do 1,2,4
					 * bytes transfer.
					 */
					target_burst_sizes = 7;
				}

				ppri->burst_size[target_slot] =
				    target_burst_sizes;

				/*
				 * Set the actual slot config. reg.
				 */
				set_sbus_burst_size(ppri->va_sbi, target_slot,
				    target_burst_sizes);
			} else {
				target_burst_sizes =
				    ppri->burst_size[target_slot];
			}
			iom_flag |= IOPTE_INTRA;

		} else {
			/*
			 * it's memory, see if it's iopb.
			 */
			if (mp && addr >= (u_long) mmu_ptob(KNCMAP_BASE) &&
				addr < (u_long) mmu_ptob(KNCMAP_BASE
						+ KNCMAP_SIZE)) {
				mp->dmai_rflags |= DDI_DMA_CONSISTENT;
			}

			target_burst_sizes = sbus_burst_sizes;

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

		target_burst_sizes = sbus_burst_sizes;

		break;
	}

	dma_lim->dlim_burstsizes &= target_burst_sizes;
	if (mp)
		mp->dmai_burstsizes = dma_lim->dlim_burstsizes;

	/*
	 * Validate range checks on dma limits
	 */
	if (dma_lim->dlim_burstsizes == 0) {
		rval = DDI_DMA_NOMAPPING;
		goto bad;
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
		if (npages >= SBUSMAP_SIZE - 0x40) {
			rval = DDI_DMA_TOOBIG;
			goto bad;
		}
	}

	/*
	 * At this point, we know that we are doing dma to or from memory
	 * that we have to allocate translation resources for and map.
	 *
	 * Establish dmai_size to be the size of the
	 * area we are mapping, not including any redzone,
	 * but accounting for any offset we are starting
	 * from. Note that this may be quite distinct from
	 * the actual size of the object itself.
	 */

	mp->dmai_size = size;
	mp->dmai_ndvmapages = npages;

	/*
	 * Okay- we have to do some mapping here.
	 */
	ioaddr = getdvmapages(npages + RED, ALO, AHI, align,
	    (dmareq->dmar_fp == DDI_DMA_SLEEP)? 1 : 0, ppri->map);

	if (ioaddr == 0) {
		if (dmareq->dmar_fp == DDI_DMA_SLEEP)
			rval = DDI_DMA_NOMAPPING;
		else
			rval = DDI_DMA_NORESOURCES;
		goto bad;
	}

	piopte = iommu_ptefind(ppri->va_xpt, (caddr_t) ioaddr);
	if (piopte == NULL) {
		cmn_err(CE_PANIC, "sbus_dma_map: no iopte");
	}

	if (mp->dmai_rflags & DDI_DMA_READ)
		iom_flag |= IOPTE_WRITE;

	/*
	 * we always map kncmap (iopb) memory with
	 * consistent mode in case driver forgets
	 * to ask for consistent mode for iopb.
	 */
	if (!(iom_flag & IOPTE_INTRA)) {
		/* DVMA to memory */
		iom_flag |= IOPTE_CACHE;

		if (!(mp->dmai_rflags & DDI_DMA_CONSISTENT))
			/* stream mode */
			iom_flag |= IOPTE_STREAM;
	}

	/*
	 * establish real virtual address for caller
	 * This field is invariant throughout the
	 * life of the mapping.
	 */

	mp->dmai_mapping = (u_long) (ioaddr + offset);

#ifdef	DEBUG
	if (mp->dmai_mapping < IOMMU_DVMA_BASE) {
		cmn_err(CE_CONT, "?*** bad DVMA addr=0x%x, ioaddr=0x%x, "
		    "offset=0x%x\n",
			mp->dmai_mapping, ioaddr, offset);
	}
#endif	/* DEBUG */

	/*
	 * At this point we have a range of virtual address allocated
	 * with which we now have to map to the requested object.
	 */

	while (npages > 0) {
		/*
		 * First, fetch the pte(s) we're interested in.
		 */
		if (pp) {
			pfn = page_pptonum(pp);
		} else
			pfn = MAKE_PFNUM(ptep);

#ifdef	DMADEBUG
		if (dmadebug > 1) {
			cmn_err(CE_CONT, "?dma_map: pfn %x pte %x\n", pfn,
			    *((u_int *)ptep));
		}
#endif

		/*
		 * And now map it in.
		 */
		iommu_pteload(piopte, pfn, iom_flag);

		/*
		 * We're breaking the rules here a bit.
		 *
		 * Since we're not using the hat layer,
		 * we won't grab hat_mutex. This is an
		 * important speed optimization.
		 */

		/*
		 * adjust values of interest
		 */
		ioaddr += MMU_PAGESIZE;
		npages--;
		piopte++;

		if (pp) {
			pp = pp->p_next;
		} else {
			ptep++;
		}
	}

	/*
	 * Establish the redzone, if required.
	 */

	if (RED) {
		/*
		 * We don't have to grab hat_mutex here.
		 */
		iommu_pteunload(piopte);
	}

	/*
	 * be nice, invalidate stream read buffer
	 */
	if ((iom_flag & IOPTE_STREAM) && !(iom_flag & IOPTE_WRITE)) {
		if ((slot_id = fd_sbus_slot_id(dip, rdip)) < 0)
			panic("sbus_dma_map: bad slot_id");

		sync_stream_buf(ppri, slot_id, mp->dmai_mapping,
			mp->dmai_rflags, DDI_DMA_SYNC_FORDEV);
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

#ifdef	DEBUG
	cmn_err(CE_CONT, "?*** sbus_dma_map: failure(%d)\n", rval);
#endif	/* DEBUG */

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

static u_int
recover_iom_flag(iommu_pte_t *piopte)

{
	u_int flag = 0;
	iommu_pte_t tmp_pte;

	tmp_pte = *piopte;	/* read in pte. */

	return (tmp_pte.iopte & IOPTE_FLAG_MSK);
}

static int
sbus_dma_mctl(dev_info_t *dip, dev_info_t *rdip,
    ddi_dma_handle_t handle, enum ddi_dma_ctlops request,
    off_t *offp, u_int *lenp,
    caddr_t *objp, u_int cache_flags)
{
	extern struct as kas;
	register u_long addr, offset;
	register u_int npages;
	register ddi_dma_cookie_t *cp;
	register ddi_dma_impl_t *mp = (ddi_dma_impl_t *) handle;
	iommu_pte_t *piopte;
	struct sbus_private *ppri =
		(struct sbus_private *) ddi_get_driver_private(dip);
	int slot_id;
	u_int iom_flag, pfn;

	extern int stream_dvma;

	DMAPRINT1("dma_mctl: handle %x ", mp);

	switch (request) {
	case DDI_DMA_FREE:
	{
		addr = mp->dmai_mapping & ~MMU_PAGEOFFSET;

		/*
		 * 'Free' the dma mappings.
		 */

		npages = mp->dmai_ndvmapages;

		if (!(mp->dmai_rflags & DDI_DMA_CONSISTENT) &&
			(mp->dmai_rflags & DDI_DMA_READ)) {
			/* flush stream write buffers */
			if ((slot_id = fd_sbus_slot_id(dip, rdip)) < 0)
				panic("DDI_DMA_FREE: bad slot");

			sync_stream_buf(ppri, slot_id, addr,
				mp->dmai_rflags, DDI_DMA_SYNC_FORCPU);
		}

		iommu_unload(ppri->va_xpt, (caddr_t)addr, npages);

		if (mp->dmai_minfo) {
			kmem_free((caddr_t)mp->dmai_minfo,
			    npages * sizeof (struct pte));
		}

		if (npages) {
			putdvmapages(addr, npages + RED, ppri->map);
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

		DMAPRINT("sync\n");
		if ((slot_id = fd_sbus_slot_id(dip, rdip)) < 0)
			panic("DDI_DMA_SYNC: bad slot");

		sync_stream_buf(ppri, slot_id, mp->dmai_mapping,
			mp->dmai_rflags, cache_flags);
		break;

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

		/*
		 * If a physical address mapping has percolated this high,
		 * that is an error (maybe?).
		 */
		if (mp->dmai_rflags & DMP_PHYSADDR) {
			DMAPRINT("kvaddr of phys mapping\n");
			return (DDI_FAILURE);
		}

		/*
		 * Unfortunately on an IOMMU machine, the dvma cookie
		 * is not valid on the SRMMU at all. So we simply
		 * returns failure here.
		 *
		 * XXX: maybe we want to do a map in instead? but this
		 *	would create a leak since there is no
		 *	corresponding map out call in DDI. So just
		 *	return a error status and let driver
		 *	do map in/map out.
		 */
		return (DDI_FAILURE);

	case DDI_DMA_MOVWIN:
	{
		auto struct pte local;
		register struct pte *ptep;
		register page_t *pp;
		u_long ioaddr, winsize, newoff, flags;

		offset = mp->dmai_mapping & MMU_PAGEOFFSET;
		winsize = mmu_ptob(mp->dmai_ndvmapages - mmu_btopr(offset));

		DMAPRINT3("movwin off %x len %x winsize %x\n", *offp, *lenp,
		    winsize);

cmn_err(CE_CONT, "?*********** DDI_DMA_MOVWIN !!!! \n");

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
		 * Flush out stream buffer and	unload the old mapping.
		 */
		addr = mp->dmai_mapping & ~MMU_PAGEOFFSET;

		/*
		 * we recover iom_flag from the previous mapping.
		 * since we don't want to check if it's an intra-sbus,
		 * consistent mode and other bits again. We do this
		 * before we destroy the original mappings.
		 */

		piopte = iommu_ptefind(ppri->va_xpt, (caddr_t) addr);
		if (piopte == NULL) {
			cmn_err(CE_PANIC, "sbus_dma_map: no iopte");
		}
		iom_flag = recover_iom_flag(piopte);

		/*
		 * 'Free' the dma mappings.
		 */
		npages = mp->dmai_ndvmapages;

		if (!(mp->dmai_rflags & DDI_DMA_CONSISTENT) &&
			(mp->dmai_rflags & DDI_DMA_READ)) {
			/* flush stream buffers */
			if ((slot_id = fd_sbus_slot_id(dip, rdip)) < 0)
				panic("DDI_MOVWIN: bad slot");

			sync_stream_buf(ppri, slot_id, addr,
				mp->dmai_rflags, DDI_DMA_SYNC_FORCPU);
		}

		iommu_unload(ppri->va_xpt, (caddr_t)addr, npages);

		mp->dmai_offset = newoff;
		mp->dmai_size = mp->dmai_object.dmao_size - newoff;
		mp->dmai_size = MIN (mp->dmai_size, winsize);

		if (mp->dmai_object.dmao_type == DMA_OTYP_VADDR) {
			ptep = (struct pte *) mp->dmai_minfo;
			ASSERT(ptep != NULL);
			ptep = ptep + (newoff >> MMU_PAGESHIFT);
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
		ioaddr = mp->dmai_mapping;
		npages = mmu_btopr (mp->dmai_size + offset);

		DMAPRINT1("dma_mctl: remapping %d pages\n", npages);

		while (npages > 0) {
			/*
			 * First, fetch the pte(s) we're interested in.
			 */
			if (pp) {
				pfn = page_pptonum(pp);
			} else
				pfn = MAKE_PFNUM(ptep);

			/*
			 * And now map it in.
			 */
			iommu_pteload(piopte, pfn, iom_flag);

			/*
			 * We're breaking the rules here a bit.
			 *
			 * Since we're not using the hat layer,
			 * we won't grab hat_mutex. This is an
			 * important speed optimization.
			 */

			/*
			 * adjust values of interest
			 */
			ioaddr += MMU_PAGESIZE;
			npages--;
			piopte++;

			if (pp) {
				pp = pp->p_next;
			} else {
				ptep++;
			}
		}

		/*
		 * also invalidate read stream buffer
		 */

		if ((iom_flag & IOPTE_STREAM) && !(iom_flag & IOPTE_WRITE)) {
			if ((slot_id = fd_sbus_slot_id(dip, rdip)) < 0)
				panic("MOVWIN2: bad slot");

			sync_stream_buf(ppri, slot_id, mp->dmai_mapping,
				mp->dmai_rflags, DDI_DMA_SYNC_FORDEV);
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
		    mmu_btopr(mp->dmai_mapping & MMU_PAGEOFFSET);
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

/* #define SBUS_DEBUG */

#ifdef  SBUS_DEBUG
int sbus_debug_flag;
#define	sbus_debug	if (sbus_debug_flag) printf
#endif  SBUS_DEBUG

static int
sbus_ctlops(dev_info_t *dip, dev_info_t *rdip,
    ddi_ctl_enum_t op, void *arg, void *result)
{
	/*
	 * XXX  Why isn't this a big 'case' statement?
	 */

	if (op == DDI_CTLOPS_INITCHILD) {
		extern int impl_ddi_sbus_initchild(dev_info_t *);

		if (strcmp(ddi_get_name((dev_info_t *) arg), "sbusmem") == 0) {
			register dev_info_t *cdip = (dev_info_t *) arg;
			register int i, n;
			int slot, size;
			char ident[10];

			/* should we set DDI_PROP_NOTPROM? */

			slot = ddi_getprop(DDI_DEV_T_NONE, cdip,
			    DDI_PROP_DONTPASS | DDI_PROP_CANSLEEP, "slot", -1);
			if (slot == -1) {
#ifdef  SBUS_DEBUG
				sbus_debug("can't get slot property\n");
#endif  SBUS_DEBUG
				return (DDI_FAILURE);
			}

#ifdef  SBUS_DEBUG
			sbus_debug("number of range properties (slots) %d\n",
			    sparc_pd_getnrng(dip));
#endif  SBUS_DEBUG

			for (i = 0, n = sparc_pd_getnrng(dip); i < n; i++) {
				struct rangespec *rp = sparc_pd_getrng(dip, i);

				if (rp->rng_cbustype == (u_int) slot) {
					struct regspec r;

					/* create reg property */

					r.regspec_bustype = (u_int) slot;
					r.regspec_addr = 0;
					r.regspec_size = rp->rng_size;
					(void) ddi_prop_create(DDI_DEV_T_NONE,
					    cdip, DDI_PROP_CANSLEEP, "reg",
					    (caddr_t) &r,
					    sizeof (struct regspec));

#ifdef	SBUS_DEBUG
		sbus_debug("range property: cbustype %x\n", rp->rng_cbustype);
		sbus_debug("		    coffset  %x\n", rp->rng_coffset);
		sbus_debug("		    bustype  %x\n", rp->rng_bustype);
		sbus_debug("		    offset   %x\n", rp->rng_offset);
		sbus_debug("		    size     %x\n\n", rp->rng_size);
		sbus_debug("reg property:   bustype  %x\n", r.regspec_bustype);
		sbus_debug("		    addr     %x\n", r.regspec_addr);
		sbus_debug("                size     %x\n", r.regspec_size);
#endif	SBUS_DEBUG
					/* create size property for slot */

					size = rp->rng_size;
					(void) ddi_prop_create(DDI_DEV_T_NONE,
					    cdip, DDI_PROP_CANSLEEP, "size",
					    (caddr_t) &size, sizeof (int));

					sprintf(ident, "slot%x", slot);
					(void) ddi_prop_create(DDI_DEV_T_NONE,
					    cdip, DDI_PROP_CANSLEEP, "ident",
					    ident, sizeof (ident));

					return (impl_ddi_sbus_initchild(arg));
				}
			}
			return (DDI_FAILURE);
		}

		return (impl_ddi_sbus_initchild((dev_info_t *)arg));
	}

	if (op == DDI_CTLOPS_UNINITCHILD) {
		extern void impl_ddi_sunbus_removechild(dev_info_t *);

		impl_ddi_sunbus_removechild(arg);
		return (DDI_SUCCESS);
	}

	if (op == DDI_CTLOPS_IOMIN) {
		register int val = *((int *) result);

		/*
		 * The 'arg' value of nonzero indicates 'streaming' mode.
		 * If in streaming mode, pick the largest of our burstsizes
		 * available and say that that is our minimum value (modulo
		 * what mincycle is).
		 */
		if ((int) arg)
			val = maxbit(val, sbus_max_burst_size);
		else
			val = maxbit(val, sbus_min_burst_size);

		*((int *) result) = val;
		return (ddi_ctlops(dip, rdip, op, arg, result));
	}

	/*
	 * XX: These specific uglinesses are needed right now because
	 * XX: we do not store our child addresses as 'sbus' addresses
	 * XX: as yet. This will also have to change for OBPV2. This
	 * XX: could also be much more robust in that it should check
	 * XX: to make sure that the address really is an SBus address.
	 */

	if (op == DDI_CTLOPS_REPORTDEV) {

		register dev_info_t *pdev;
		register int i, n;

		int sbusid = DEVI(dip)->devi_instance;

		if (DEVI_PD(rdip) == NULL)
			return (DDI_FAILURE);

		pdev = (dev_info_t *)DEVI(rdip)->devi_parent;
		cmn_err(CE_CONT, "?%s%d at %s%d",
		    DEVI(rdip)->devi_name, DEVI(rdip)->devi_instance,
		    DEVI(pdev)->devi_name, DEVI(pdev)->devi_instance);

		for (i = 0, n = sparc_pd_getnreg(rdip); i < n; i++) {

			register struct regspec *rp = sparc_pd_getreg(rdip, i);

			if (i == 0)
				cmn_err(CE_CONT, "?: ");
			else
				cmn_err(CE_CONT, "? and ");
			cmn_err(CE_CONT, "? SBus%d slot %x 0x%x", sbusid,
			    rp->regspec_bustype, rp->regspec_addr);
		}

		for (i = 0, n = sparc_pd_getnintr(rdip); i < n; i++) {

			register int pri, sbuslevel;

			if (i == 0)
				cmn_err(CE_CONT, "? ");
			else
				cmn_err(CE_CONT, "?, ");

			pri = INT_IPL(sparc_pd_getintr(rdip, i)->intrspec_pri);

			if ((sbuslevel = sparc_to_sbus(pri)) != -1)
				cmn_err(CE_CONT, "?SBus level %d ", sbuslevel);

			cmn_err(CE_CONT, "?sparc ipl %d", pri);
		}

		cmn_err(CE_CONT, "?\n");
		return (DDI_SUCCESS);
	}

	if (op == DDI_CTLOPS_XLATE_INTRS) {
		static int sbus_ctl_xlate_intrs(dev_info_t *, dev_info_t *,
			int *, struct ddi_parent_private_data *);

		return (sbus_ctl_xlate_intrs(dip, rdip, arg, result));
	}

	if (op == DDI_CTLOPS_SLAVEONLY) {
		/* sun4d does not have slave only slots */
		return (DDI_FAILURE);
	} else if (op == DDI_CTLOPS_AFFINITY) {
		dev_info_t *dipb = (dev_info_t *) arg;
		int r_slot, b_slot;

		if ((b_slot = fd_sbus_slot_id(dip, dipb)) < 0)
			return (DDI_FAILURE);

		if ((r_slot = fd_sbus_slot_id(dip, rdip)) < 0)
			return (DDI_FAILURE);

		return ((b_slot == r_slot)? DDI_SUCCESS : DDI_FAILURE);

	} else if (op == DDI_CTLOPS_DMAPMAPC) {

#ifdef DEV_TO_DEV_DMA
		/*
		 * we sort of optimize of our DEV to DEV DVMA setup
		 * such that DMAPMAPC would never be called.
		 */
		struct dma_phys_mapc *pd = (struct dma_phys_mapc *) arg;

		/*
		 * here we verify that the target slot is on the same Sbus
		 * that master is on.
		 */
		if (fd_target_sbus_id(pd) == ddi_get_unit(dip))
			/* DDI_DMA_PARTIAL tells dma_setup to setup mappins. */
			return (DDI_DMA_PARTIAL);
		else
			return (DDI_FAILURE);
#endif DEV_TO_DEV_DMA
		cmn_err(CE_CONT, "?DDI_DMAPMAPC called!!\n");
		return (DDI_FAILURE);

	} else {
		return (ddi_ctlops(dip, rdip, op, arg, result));
	}
}

static void
sync_stream_buf(struct sbus_private *ppri, int slot_id,
	u_long ioaddr, int dmaflag, int cacheflag)
{
	iommu_pte_t *piopte;

	/*
	 * now we deal with stream buffers
	 */
	piopte = iommu_ptefind(ppri->va_xpt, (caddr_t) ioaddr);

	if (piopte == NULL) {
		cmn_err(CE_CONT, "?sync_stream_buf: bad ioaddr= 0x%x\n",
			ioaddr);
		return;
	}

	if ((piopte->iopte & IOPTE_STREAM) == 0) {
		/* nothing to do */
		return;
	}

	if (dmaflag & DDI_DMA_READ) {
		if (cacheflag == DDI_DMA_SYNC_FORCPU ||
		    cacheflag == DDI_DMA_SYNC_FORKERNEL) {
			flush_sbus_wrtbuf(ppri->va_sbi, slot_id);
		}
	}

	if (dmaflag & DDI_DMA_WRITE) {
		if (cacheflag == DDI_DMA_SYNC_FORDEV) {
			invalid_sbus_rdbuf(ppri->va_sbi, slot_id);
		}
	}
}

static
int
fd_target_slot_id(struct pte *ptep)
{
	int pfn, slot_id;

	pfn = MAKE_PFNUM(ptep);

	/* slot id is at PA<28:29> */
	slot_id = (pfn >> 16) & 0x3;

	ASSERT((slot_id >= 0) && (slot_id < MX_SBUS_SLOTS));

	return (slot_id);
}

static
int
fd_target_sbus_id(struct dma_phys_mapc *pd)
{
	int pfn, sbus_id;

	pfn = MAKE_PFNUM(pd->ptes);

	/* Sbus id is at PA<30:33> */
	sbus_id = (pfn >> 18) & 0xf;

	ASSERT((sbus_id >= 0) && (sbus_id < MX_SBUS));

	return (sbus_id);
}

static
int
fd_sbus_slot_id(dev_info_t *dip, dev_info_t *rdip)
{
	dev_info_t *ancestor = rdip;
	dev_info_t *tmp;

	/*
	 * look for the node that's a direct child of Sbus node.
	 */
	while (ancestor && (tmp = ddi_get_parent(ancestor)) != dip) {
		ancestor = tmp;
	}

	if (tmp != dip)
		/* this node is not on the Sbus root'ed by dip */
		return (-1);

	if ((DEVI_PD(ancestor))->par_nreg > 0) {
		/*
		 * resspec_bustype is the slot #.
		 */
		struct ddi_parent_private_data *ppd = DEVI_PD(ancestor);
		struct regspec *reg = ppd->par_reg;

		if (reg->regspec_bustype >= 0 &&
				reg->regspec_bustype < MX_SBUS_SLOTS)
			return ((int) reg->regspec_bustype);
		else {
			/* panic for now */
			panic("fd_sbus_slot_id: bad bustype!");
			return (-1);
		}
	} else {
		/* panic for now */
		panic("fd_sbus_slot_id: no reg property!");
		return (-1);
	}
}

static struct autovec *
sbus_find_vector(dev_info_t *dip, dev_info_t rdip, int pri)
{
	struct autovec *base = get_autovec_base(dip);
	struct autovec *av;
	int sbus_slot;

	if ((sbus_slot = fd_sbus_slot_id(dip, rdip)) < 0)
		panic("sbus_find_vector: bad sbus_slot");

	ASSERT(pri < MX_PRI);

	av = base + pri * MX_SBUS_SLOTS + sbus_slot; /* ptr arithmetic! */

	return (av);
}

static kmutex_t *
select_mutex(dev_info_t *rdip, char *name, u_int pri)
{
	struct cb_ops *cb_ops = ddi_get_driver(rdip)->devo_cb_ops;
	kmutex_t *mutex_p = NULL;
	int hot;

	if (cb_ops) {
		hot = cb_ops->cb_flag & D_MTSAFE;
	} else {
		hot = ddi_getprop(DDI_DEV_T_ANY, rdip, 0, "mt-attr", 0);
	}

	if (!hot) {
		extern kmutex_t unsafe_driver;
		mutex_p = &unsafe_driver;
	}

#if	0
	cmn_err(CE_CONT, "?\thard intr (%s%d) for %s\n",
		(hot ? "HOT-" : ""), pri, name);
#endif	/* DEBUG */

	return (mutex_p);
}

static int
sbus_add_hard(
	dev_info_t *dip,
	dev_info_t *rdip,
	ddi_intrspec_t intrspec,
	ddi_iblock_cookie_t *iblock_cookiep,
	ddi_idevice_cookie_t *idevice_cookiep,
	u_int (*int_handler)(caddr_t int_handler_arg),
	caddr_t int_handler_arg)
{
	char *name = ddi_get_name(rdip);

	struct intrspec *ispec = (struct intrspec *)intrspec;
	u_int pri = sparc_to_sbus(INT_IPL(ispec->intrspec_pri));
	struct autovec *av = sbus_find_vector(dip, rdip, pri);
	kmutex_t *mutex_p = select_mutex(rdip, name, pri);

	if (av == NULL) {
cmn_err(CE_CONT, "?sbus_add_hard: no new av slots!\n");
		return (DDI_FAILURE);
	}

	av->av_vector = int_handler;
	av->av_intarg = int_handler_arg;
	av->av_mutex = mutex_p;

	ispec->intrspec_func = int_handler;

	if (iblock_cookiep) {
		*iblock_cookiep = (ddi_iblock_cookie_t)
			ipltospl(INT_IPL(ispec->intrspec_pri));
	}

	if (idevice_cookiep) {
		idevice_cookiep->idev_vector = 0;
		idevice_cookiep->idev_priority = pri;
	}

	return (DDI_SUCCESS);
}


static void
sbus_rem_hard(
	dev_info_t *dip,
	dev_info_t *rdip,
	ddi_intrspec_t intrspec,
	ddi_iblock_cookie_t iblock_cookiep)
{
	char *name = ddi_get_name(rdip);
	struct intrspec *ispec = (struct intrspec *)intrspec;
	u_int pri = sparc_to_sbus(INT_IPL(ispec->intrspec_pri));
	struct autovec *av = sbus_find_vector(dip, rdip, pri);

#ifdef	DEBUG
	cmn_err(CE_CONT, "?sbus_rem_hard: name=%s, pri=%d, av=0x%x\n",
	    name, pri, av);
#endif	/* DEBUG */

	if (ispec->intrspec_func == (u_int (*)()) 0) {
		return;
	}

	if (av) {
		av->av_vector = 0;
		ispec->intrspec_func = (u_int (*)()) 0;
	} else {
cmn_err(CE_CONT, "?sbus_rem_hard: no av found!\n");
	}

}


/*
 * add_intrspec - Add an interrupt specification.
 */
static int
sbus_add_intrspec(
	dev_info_t *dip,
	dev_info_t *rdip,
	ddi_intrspec_t intrspec,
	ddi_iblock_cookie_t *iblock_cookiep,
	ddi_idevice_cookie_t *idevice_cookiep,
	u_int (*int_handler)(caddr_t int_handler_arg),
	caddr_t int_handler_arg,
	int kind)
{
	register int r;

	ASSERT(intrspec != 0);
	ASSERT(rdip != 0);
	ASSERT(ddi_get_driver(rdip) != 0);

	switch (kind) {
	case IDDI_INTR_TYPE_NORMAL:
		r = sbus_add_hard(dip, rdip, intrspec,
			iblock_cookiep, idevice_cookiep,
			int_handler, int_handler_arg);
		break;

	default:
		/*
		 * I can't do it, pass the buck to my parent
		 */
		r = i_ddi_add_intrspec(dip, rdip, intrspec,
			iblock_cookiep, idevice_cookiep,
			int_handler, int_handler_arg, kind);

		if (r == DDI_SUCCESS && idevice_cookiep) {
			idevice_cookiep->idev_priority =
			    sparc_to_sbus(idevice_cookiep->idev_priority);
		}
		break;
	}

	return (r);
}

/*
 * remove_intrspec - Remove an interrupt specification.
 */
static void
sbus_remove_intrspec(
	dev_info_t *dip,
	dev_info_t *rdip,
	ddi_intrspec_t intrspec,
	ddi_iblock_cookie_t iblock_cookiep)
{
	ASSERT(intrspec != 0);
	ASSERT(rdip != 0);

	sbus_rem_hard(dip, rdip, intrspec, iblock_cookiep);
}

/*
 * We're prepared to claim that the interrupt string is in
 * the form of a list of <SBusintr> specifications. Translate it.
 */
static int
sbus_ctl_xlate_intrs(dev_info_t *dip, dev_info_t *rdip, int *in,
	struct ddi_parent_private_data *pdptr)
{
	register int n;
	register size_t size;
	register struct intrspec *new;

	static char bad_sbusintr_fmt[] =
	    "sbus%d: bad interrupt spec for %s%d - SBus level %d\n";

	/*
	 * The list consists of <SBuspri> elements
	 */
	if ((n = *in++) < 1)
		return (DDI_FAILURE);

	pdptr->par_nintr = n;
	size = n * sizeof (struct intrspec);
	new = pdptr->par_intr = kmem_zalloc(size, KM_SLEEP);

	while (n--) {
		register int level = *in++;

		if (level < 1 || level > 7) {
			cmn_err(CE_CONT, bad_sbusintr_fmt,
			    DEVI(dip)->devi_instance, DEVI(rdip)->devi_name,
			    DEVI(rdip)->devi_instance, level);
			goto broken;
			/*NOTREACHED*/
		}

		new->intrspec_pri = sbus_to_sparc(level) | INTLEVEL_SBUS;
		new++;
	}

	return (DDI_SUCCESS);
	/*NOTREACHED*/

broken:
	kmem_free(pdptr->par_intr, size);
	pdptr->par_intr = (void *)0;
	pdptr->par_nintr = 0;
	return (DDI_FAILURE);
}

/*
 * Here's a slight ugliness.  Because the sun4m architecture decided to
 * change the mapping of SBus levels to sparc ipl's, we can't both hide
 * all the details of interrupt mappings here -and- maintain implementation
 * architecture dependence, sigh.  So, we reference a table that's defined
 * in autoconf.c of the relevant kernel architecture. Either this
 * remapping should never have happened, or the sun4m SBus shouldn't have
 * had the name 'sbus'.  But -hey- we all have to live with our past
 * misdemeanours .. and this doesn't seem too horrendous.
 */

static int
sbus_to_sparc(int sbuslevel)
{
	static const char sbus_to_sparc_tbl[] = {
		-1, 2, 3, 5, 7, 9, 11, 13
	};

	if (sbuslevel < 1 || sbuslevel > 7)
		return (-1);
	else
		return ((int)sbus_to_sparc_tbl[sbuslevel]);
}

static int
sparc_to_sbus(int pri)
{
	static const char sparc_to_sbus_tbl[] = {
		-1, -1, 1, 2, -1, 3, -1, 4,
		-1, 5, -1, 6, -1, 7, -1, -1
	};

	if (pri < 1 || pri > 15)
		return (-1);
	else
		return ((int)sparc_to_sbus_tbl[pri]);
}
