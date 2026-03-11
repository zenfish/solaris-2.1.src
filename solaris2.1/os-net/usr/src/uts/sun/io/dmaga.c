/*
 * Copyright (c) 1988-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)dmaga.c	1.16	92/07/14 SMI"

/* from 4.1.1 sbusdev/dmaga.c 1.14 */

/*
 * SBus DMA gate array 'driver'
 */

#include <sys/types.h>
#include <sys/cpu.h>
#include <sys/kmem.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/dmaga.h>

typedef struct dma_softc {
	struct dma_softc *dma_next;	/* next in a linked list */
	struct dmaga *dma_regs;		/* pointer to mapped in registers */
	dev_info_t *dma_dev;		/* backpointer to dev structure */
	int dma_use;			/* use count */
} dma_softc_t;

static dma_softc_t *dma_softc;

static int dmaidentify(dev_info_t *dev);
static int dmaattach(dev_info_t *dev, ddi_attach_cmd_t cmd);

static struct bus_ops dma_bus_ops = {
	i_ddi_bus_map,
	i_ddi_get_intrspec,
	i_ddi_add_intrspec,
	i_ddi_remove_intrspec,
	i_ddi_map_fault,
	ddi_dma_map,
	ddi_dma_mctl,
	ddi_ctlops,
	ddi_bus_prop_op
};

static struct dev_ops dma_ops = {

	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ddi_no_info,		/* info */
	dmaidentify,		/* identify */
	nulldev,		/* probe */
	dmaattach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	(struct cb_ops *)0,	/* driver operations */
	&dma_bus_ops		/* bus operations */
};

/*
 * module configuration section
 */

#include <sys/errno.h>
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module. This one is a driver */
	"Direct Memory Access driver",	/* Name of the module. */
	&dma_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, 0
};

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

static int
dmaidentify(dev_info_t *dev)
{
	if ((strcmp(ddi_get_name(dev), "dma") == 0) ||
	    (strcmp(ddi_get_name(dev), "espdma") == 0)) {
		return (DDI_IDENTIFIED);
	}
	return (DDI_NOT_IDENTIFIED);
}

/*ARGSUSED*/
static int
dmaattach(dev_info_t *dev, ddi_attach_cmd_t cmd)
{
	register dma_softc_t *dp;
	register int unit = ddi_get_instance(dev);

	dp = (dma_softc_t *) kmem_zalloc(sizeof (dma_softc_t), KM_SLEEP);

	/*
	 * map in the device registers
	 */

	if (ddi_map_regs(dev, 0, (caddr_t *)&dp->dma_regs, 0, 0)) {
		printf("dma%d: unable to map registers\n", unit);
		kmem_free(dp, sizeof (dma_softc_t));
		return (DDI_FAILURE);
	}

	ddi_set_driver_private(dev, (caddr_t) dp);

	dp->dma_dev = dev;
	dp->dma_next = dma_softc;
	dma_softc = dp;
	ddi_report_dev(dev);
	return (DDI_SUCCESS);
}

/*
 * For DMA debugging:
 *
 * #define DMA_ALLOC_DEBUG
 */

#ifdef	DMA_ALLOC_DEBUG
int	dma_alloc_debug  = 1;
#endif	/* DMA_ALLOC_DEBUG */

struct dmaga *
dma_alloc(dev_info_t *cdev)
{
#ifndef MPSAS
	register dma_softc_t *dp;

	for (dp = dma_softc; dp; dp = dp->dma_next) {
		/*
		 * What we need to do is 'find' the dma gate array
		 * 'associated' with the caller.
		 *
		 * For existing sun4c's, it means the first one in the
		 * same SBus slot.
		 *
		 * For existing sun4m's the 'associated' dma gate array
		 * is the one which is the parent of the caller.
		 *
		 * It is not clear what this means for others, however we
		 * first try to find a 'dma' parent, then if that fails,
		 * we look for a 'dma' device in the same slot on all
		 * architectures.
		 *
		 * This is a slightly uncomfortable solution to this problem.
		 */
		if ((dev_info_t)ddi_get_parent(cdev) == dp->dma_dev ||
		    ddi_dev_affinity(dp->dma_dev, cdev) == DDI_SUCCESS) {
			dp->dma_use++;
#ifdef	DMA_ALLOC_DEBUG
			if (dma_alloc_debug)
				printf("dma_alloc returns dma%d (dp %x)\n",
					ddi_get_instance(dp->dma_dev), dp);
#endif	/* DMA_ALLOC_DEBUG */
			return (dp->dma_regs);
		}
	}

#ifdef	DMA_ALLOC_DEBUG
	if (dma_alloc_debug)
		printf("dma_alloc returns 0\n");
#endif	/* DMA_ALLOC_DEBUG */
#endif	/* MPSAS */

	return ((struct dmaga *) 0);
}

void
dma_free(struct dmaga *regs)
{
	register dma_softc_t *dp;
	/*
	 * We used to lock exclusive access upon the mapped
	 * in registers for the DMA gate array, but this has
	 * not been actually ever needed. If we end up needing
	 * it, then this routine becomes useful for that.
	 *
	 * Barring that, this routine is useful for tracking
	 * who might still be using a dma gate array's registers.
	 *
	 * XXX	We should probably complain if the dma_use count
	 *	goes negative.
	 */
	for (dp = dma_softc; dp; dp = dp->dma_next) {
		if (dp->dma_regs == regs) {
			dp->dma_use--;
			if (dp->dma_use <= 0)
				dp->dma_use = 0;
			break;
		}
	}
}
