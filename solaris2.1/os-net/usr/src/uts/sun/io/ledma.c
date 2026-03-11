/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)ledma.c	1.8	92/09/21 SMI"

/*
 * DMA2 "ledma" driver.
 *
 * This driver identifies "ledma", maps in the DMA2 E-CSR register,
 * attaches the child node "le", and calls the le driver routine
 * attaches the child node "le", and exports the "learg" property
 * to pass info to the child le driver.
 */

#include	<sys/types.h>
#include	<sys/kmem.h>
#include	<sys/stream.h>
#include	<sys/ethernet.h>
#include	<sys/cmn_err.h>
#include	<sys/conf.h>
#include	<sys/ddi.h>
#include	<sys/sunddi.h>
#include	<sys/le.h>
#include	<sys/errno.h>
#include	<sys/modctl.h>

static	int	ledmaidentify(dev_info_t *);
static	int	ledmaattach(dev_info_t *, ddi_attach_cmd_t cmd);
static	int	ledmainit(dev_info_t *, int, int);
static	int	ledmaintr(dev_info_t *);

/*
 * DMA2 E-CSR bit definitions.
 * Refer to the Campus II DMA2 Chip Specification for details.
 */
#define	E_INT_PEND	(1 << 0)	/* e_irq_ is active */
#define	E_ERR_PEND	(1 << 1)	/* memory time-out/protection/parity */
#define	E_DRAINING	(3 << 2)	/* e-cache draining */
#define	E_INT_EN	(1 << 4)	/* enable interrupts */
#define	E_INVALIDATE	(1 << 5)	/* invalidate e-cache */
#define	E_SLAVE_ERR	(1 << 6)	/* slave access size error */
#define	E_RESET		(1 << 7)	/* reset */
#define	E_DRAIN		(1 << 10)	/* drain e-cache */
#define	E_DSBL_WR_DRN	(1 << 11)	/* disable e-cache wr desc drain */
#define	E_DSBL_RD_DRN	(1 << 12)	/* disable e-cache slave rd drain */
#define	E_ILACC		(1 << 15)	/* ILACC mode (untested) */
#define	E_DSBL_BUF_WR	(1 << 16)	/* disable slave write buffer */
#define	E_DSBL_WR_INVAL	(1 << 17)	/* disable slave write e-cache inval. */
#define	E_BURST_SIZE	(3 << 18)	/* sbus burst sizes mask */
#define	E_ALE_AS	(1 << 20)	/* define pin 35 active high/low */
#define	E_LOOP_TEST	(1 << 21)	/* enable external ethernet loopback */
#define	E_TP_AUI	(1 << 22)	/* select TP or AUI */
#define	E_DEV_ID	(0xf0000000)	/* device id mask */

#define	E_DMA2_ID	0xa0000000	/* DMA2 E-CSR device id */

/*
 * DMA2 E-CSR SBus burst sizes
 */
#define	E_BURST16	(0 << 18)	/* 16 byte SBus bursts */
#define	E_BURST32	(1 << 18)	/* 32 byte SBus bursts */

static struct bus_ops ledma_bus_ops = {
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

/*
 * Device ops - copied from dmaga.c .
 */
static struct dev_ops ledma_ops = {
	DEVO_REV,		/* devo_rev */
	0,			/* devo_refcnt */
	ddi_no_info,		/* devo_info */
	ledmaidentify,		/* devo_identify */
	nulldev,		/* devo_probe */
	ledmaattach,		/* devo_attach */
	nodev,			/* devo_detach */
	nodev,			/* devo_reset */
	(struct cb_ops *)0,	/* driver operations */
	&ledma_bus_ops		/* bus operations */
};

/*
 * This is the loadable module wrapper.
 */

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module. This one is a driver */
	"le dma driver",	/* Name of the module. */
	&ledma_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, 0
};

static int
_init()
{
	return (mod_install(&modlinkage));
}

static int
_fini()
{
	return (mod_remove(&modlinkage));
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int
ledmaidentify(dev_info_t *dip)
{
	if (strcmp(ddi_get_name(dip), "ledma") == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}

/* ARGSUSED1 */
static int
ledmaattach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{
	u_int	*csr;
	struct	leops	*lop;

	/*
	 * Map in the E-CSR control register.
	 */
	if (ddi_map_regs(dip, 0, (caddr_t*) &csr, 0, 0)) {
		cmn_err(CE_NOTE, "ledma%d: unable to map registers",
		    ddi_get_instance(dip));
		return (DDI_FAILURE);
	}

	/*
	 * DMA2 sanity check.
	 */
	if ((*csr & E_DEV_ID) != E_DMA2_ID) {
		cmn_err(CE_NOTE, "ledma%d: invalid DMA2 E-CSR format: 0x%x",
			ddi_get_instance(dip), *csr);
		ddi_unmap_regs(dip, 0, (caddr_t *)(&csr), 0, 0);
		return (DDI_FAILURE);
	}

	ddi_set_driver_private(dip, (caddr_t) csr);
	ddi_report_dev(dip);

	/*
	 * Export "learg" property to le driver.
	 */
	lop = (struct leops *)kmem_alloc(sizeof (*lop), KM_SLEEP);
	if (lop == NULL) {
		cmn_err(CE_NOTE, "lebuf%d:  kmem_alloc failed!",
		    ddi_get_instance(dip));
		ddi_unmap_regs(dip, 0, (caddr_t *)(&csr), 0, 0);
		return (DDI_FAILURE);
	}

	lop->lo_dip = ddi_get_child(dip);
	lop->lo_flags = 0;
	lop->lo_base = NULL;
	lop->lo_size = 0;
	lop->lo_init = ledmainit;
	lop->lo_intr = ledmaintr;
	lop->lo_arg = (caddr_t) dip;

	if (ddi_prop_create(DDI_DEV_T_NONE, dip, 0, "learg",
		(caddr_t) &lop, sizeof (struct leops*)) != DDI_PROP_SUCCESS) {
		cmn_err(CE_NOTE, "ledma:  cannot create learg property");
		ddi_unmap_regs(dip, 0, (caddr_t *)(&csr), 0, 0);
		kmem_free((caddr_t)lop, sizeof (*lop));
		return (DDI_FAILURE);
	}
	return (DDI_SUCCESS);
}

static	int	le_last_tp_aui;
/*
 * "Exported" by address and called by the le driver.
 *
 * SS10 uses AT&T 7213 which requires us to wait for 20ms during the
 * switch between TP and AUI.
 */
static int
ledmainit(dev_info_t *dip, int tp_aui, int init)
{
	u_int	*csr = (u_int *) ddi_get_driver_private(dip);
	int	tcsr;
	int	burst = -1;

	/*
	 * A nonzero tp_aui argument means Twisted Pair.
	 * Zero means AUI.
	 */
	if (tp_aui)
		tp_aui = E_TP_AUI;

	/*
	 * Hard reset.
	 * Readback flushes any system write buffers.
	 */
	if (init) {
		*csr = E_RESET;

		if (*csr)	/* readback */
			;
		(void) drv_usecwait(20000);

		/*
		 * Determine proper SBus burst size to use.
		 */
		if (burst == -1) {
			dev_info_t	*rootdip;
			dev_info_t	*mydip;

			rootdip = ddi_root_node();
			for (mydip = ddi_get_parent(dip); mydip != rootdip;
				ddi_get_parent(mydip))
				if (strcmp(ddi_get_name(mydip), "sbus") == 0)
					break;
			if (mydip == rootdip) {
				cmn_err(CE_NOTE,
				"ledmainit:  parent sbus node not found!\n");
				return (0);
			}
			burst = (ddi_getprop(DDI_DEV_T_ANY, dip, 0,
			    "burst-sizes", 0) & 32) ? E_BURST32 : E_BURST16;

			/*
			 * If the parent (sbus) doesn't support 32 byte
			 * bursts the go back to 16.
			 */
			if (!(ddi_getprop(DDI_DEV_T_ANY, mydip, 0,
				"burst-sizes", 0) & 32))
			    burst = E_BURST16;
		}

		/*
		 * Initialize DMA2 E_CSR.
		 */
		*csr = tp_aui | E_INT_EN | E_INVALIDATE | E_DSBL_RD_DRN
			| E_DSBL_WR_INVAL | burst;

		if (*csr)	/* readback */
			;
		drv_usecwait(20000);

		le_last_tp_aui = tp_aui;
	} else

		/*
		 * Avoid to delay 20ms unless we actually need to
		 * switch the TP/AUI.  Here we assume that the driver has
		 * already called ledmainit() at least once with the
		 * init being 1.
		 */
		if (tp_aui != le_last_tp_aui) {

			/*
			 * Just set the TP/AUI bits.
			 */
			tcsr = *csr & ~E_TP_AUI;
			tcsr |= tp_aui;
			*csr = tcsr;
			if (*csr)	/* readback */
			drv_usecwait(20000);

			le_last_tp_aui = tp_aui;
		}

	return (1);
}

/*
 * "Exported" by address and called by the le driver.
 * Return 1 if "serviced", 0 otherwise.
 */
static int
ledmaintr(dev_info_t *dip)
{
	u_int	*csr = (u_int *) ddi_get_driver_private(dip);

	if (*csr & (E_ERR_PEND | E_SLAVE_ERR)) {
		if (*csr & E_ERR_PEND)
			cmn_err(CE_NOTE, "ledma%d:  E_ERR_PEND!",
			    ddi_get_instance(dip));
		if (*csr & E_SLAVE_ERR)
			cmn_err(CE_NOTE, "ledma%d:  E_SLAVE_ERR!",
			    ddi_get_instance(dip));
		return (1);
	}

	return (0);
}
