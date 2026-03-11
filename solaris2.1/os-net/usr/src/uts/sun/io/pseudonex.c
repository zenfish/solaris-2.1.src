/*
 * Copyright (c) 1990-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)pseudonex.c	1.12	92/07/14 SMI"	/* SVr4 5.0 */

#include <sys/types.h>
#include <sys/cmn_err.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>

/*
 * #define PSEUDONEX_DEBUG 1
 */

/*
 * Config information
 */

static ddi_intrspec_t
pseudonex_get_intrspec(dev_info_t *, dev_info_t *, u_int);

static int
pseudonex_add_intrspec(dev_info_t *, dev_info_t *, ddi_intrspec_t,
	ddi_iblock_cookie_t *, ddi_idevice_cookie_t *, u_int (*)(caddr_t),
	caddr_t, int);

static void
pseudonex_remove_intrspec(dev_info_t *, dev_info_t *,
	ddi_intrspec_t, ddi_iblock_cookie_t);

static int
pseudonex_ctl(dev_info_t *, dev_info_t *, ddi_ctl_enum_t, void *, void *);

static struct bus_ops pseudonex_bus_ops = {
	nullbusmap,
	pseudonex_get_intrspec,		/* NO OP */
	pseudonex_add_intrspec,		/* NO OP */
	pseudonex_remove_intrspec,	/* NO OP */
	i_ddi_map_fault,
	ddi_dma_map,
	ddi_dma_mctl,
	pseudonex_ctl,
	ddi_bus_prop_op
};

static int pseudonex_identify(dev_info_t *devi);
static int pseudonex_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);

static struct dev_ops pseudo_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ddi_no_info,		/* info */
	pseudonex_identify,	/* identify */
	nulldev,		/* probe */
	pseudonex_attach,	/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	(struct cb_ops *)0,	/* driver operations */
	&pseudonex_bus_ops	/* bus operations */

};

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/modctl.h>

extern nodev(), nulldev();
extern dseekneg_flag;
extern struct mod_ops mod_driverops;
extern struct dev_ops pseudo_ops;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"nexus driver for 'pseudo'",
	&pseudo_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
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
pseudonex_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), DEVI_PSEUDO_NEXNAME) == 0) {
		return (DDI_IDENTIFIED);
	}
	return (DDI_NOT_IDENTIFIED);
}

/*
 * For each of the configured pseudo drivers and build devinfo nodes and
 * do an attach
 */
/*ARGSUSED*/
static int
pseudonex_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	/*
	 * We increment the instance number for each pseudo device we see.
	 */
	return (DDI_SUCCESS);
}

/*
 * pseudonex_get_intrspec: pseudonex convert an interrupt number to an
 *			   interrupt. NO OP for pseudo drivers.
 */
/*ARGSUSED*/
static ddi_intrspec_t
pseudonex_get_intrspec(dev_info_t *dip, dev_info_t *rdip, u_int inumber)
{
	return ((ddi_intrspec_t)0);
}

/*
 * pseudonex_add_intrspec:
 *
 *	Add an interrupt specification.
 *	NO OP for pseudo drivers.
 */
/*ARGSUSED*/
static int
pseudonex_add_intrspec(dev_info_t *dip, dev_info_t *rdip,
	ddi_intrspec_t intrspec, ddi_iblock_cookie_t *iblock_cookiep,
	ddi_idevice_cookie_t *idevice_cookiep,
	u_int (*int_handler)(caddr_t int_handler_arg),
	caddr_t int_handler_arg, int kind)
{
	return (DDI_FAILURE);
}

/*
 * pseudonex_remove_intrspec:	remove an interrupt specification.
 *				NO OP for the pseudo drivers.
 */
/*ARGSUSED*/
static void
pseudonex_remove_intrspec(dev_info_t *dip, dev_info_t *rdip,
	ddi_intrspec_t intrspec, ddi_iblock_cookie_t iblock_cookie)
{
}

static int
pseudonex_ctl(dev_info_t *dip, dev_info_t *rdip,
	ddi_ctl_enum_t ctlop, void *arg, void *result)
{
	switch (ctlop) {
	case DDI_CTLOPS_REPORTDEV:
		if (rdip == (dev_info_t *)0)
			return (DDI_FAILURE);
		cmn_err(CE_CONT, "?pseudo-device: %s%d\n",
		    ddi_get_name(rdip), ddi_get_instance(rdip));
		return (DDI_SUCCESS);

	case DDI_CTLOPS_INITCHILD:
	{
		dev_info_t *child = (dev_info_t *)arg;
		ddi_set_name_addr(child, "");
		return (DDI_SUCCESS);
	}

	case DDI_CTLOPS_UNINITCHILD:
	{
		dev_info_t *child = (dev_info_t *)arg;
		ddi_set_name_addr(child, NULL);
		return (DDI_SUCCESS);
	}

	/*
	 * These ops correspond to functions that "shouldn't" be called
	 * by a pseudo driver.  So we whinge when we're called.
	 */
	case DDI_CTLOPS_DMAPMAPC:
	case DDI_CTLOPS_REPORTINT:
	case DDI_CTLOPS_REGSIZE:
	case DDI_CTLOPS_NREGS:
	case DDI_CTLOPS_NINTRS:
	case DDI_CTLOPS_SIDDEV:
	case DDI_CTLOPS_SLAVEONLY:
	case DDI_CTLOPS_AFFINITY:
	case DDI_CTLOPS_IOMIN:
	case DDI_CTLOPS_POKE_INIT:
	case DDI_CTLOPS_POKE_FLUSH:
	case DDI_CTLOPS_POKE_FINI:
	case DDI_CTLOPS_INTR_HILEVEL:
	case DDI_CTLOPS_XLATE_INTRS:
		cmn_err(CE_CONT, "%s%d: invalid op (%d) from %s%d\n",
			ddi_get_name(dip), ddi_get_instance(dip),
			ctlop, ddi_get_name(rdip), ddi_get_instance(rdip));
		return (DDI_FAILURE);

	/*
	 * Everything else (e.g. PTOB/BTOP/BTOPR requests) we pass up
	 */
	default:
		return (ddi_ctlops(dip, rdip, ctlop, arg, result));
	}
}
