/*
 * Copyright (c) 1991-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sbus.c	1.17	92/09/06 SMI"	/* SVr4 5.0 */

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>
#include <sys/cmn_err.h>
#include <sys/errno.h>
#include <sys/mmu.h>
#include <sys/avintr.h>
#include <sys/kmem.h>

static int sbus_to_sparc(int), sparc_to_sbus(int);

static int
sbus_ctlops(dev_info_t *, dev_info_t *, ddi_ctl_enum_t, void *, void *);

static int
sbus_dma_map(dev_info_t *, dev_info_t *,
    struct ddi_dma_req *, ddi_dma_handle_t *);

static int
sbus_add_intrspec(dev_info_t *, dev_info_t *,
    ddi_intrspec_t, ddi_iblock_cookie_t *, ddi_idevice_cookie_t *,
    u_int (*int_handler)(caddr_t), caddr_t, int);

static struct bus_ops sbus_bus_ops = {
	i_ddi_bus_map,
	i_ddi_get_intrspec,
	sbus_add_intrspec,
	i_ddi_remove_intrspec,
	i_ddi_map_fault,
	sbus_dma_map,
	ddi_dma_mctl,
	sbus_ctlops,
	ddi_bus_prop_op
};

static int sbus_identify(dev_info_t *);
static int sbus_probe(dev_info_t *);
static int sbus_attach(dev_info_t *, ddi_attach_cmd_t cmd);

static struct dev_ops sbus_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ddi_no_info,		/* info */
	sbus_identify,		/* identify */
	sbus_probe,		/* probe- not the nodev */
	sbus_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	(struct cb_ops *)0,	/* driver operations */
	&sbus_bus_ops		/* bus operations */
};

#include <sys/modctl.h>
extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,		/* Type of module.  This one is a driver */
	"SBus nexus driver",	/* Name of module. */
	&sbus_ops		/* Driver ops */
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

/*
 * Our burstsizes- XXX- fix if we have more than one SBus
 */
static int sbus_burst_sizes;
static int sbus_max_burst_size, sbus_min_burst_size;

static int
sbus_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "sbus") == 0) {
		return (DDI_IDENTIFIED);
	}
	return (DDI_NOT_IDENTIFIED);
}

static int
sbus_probe(dev_info_t *dev)
{
	if (ddi_dev_is_sid(dev) == DDI_SUCCESS)
		return (DDI_PROBE_DONTCARE);
	else
		return (DDI_PROBE_FAILURE);
}

/*ARGSUSED*/
static int
sbus_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	ddi_report_dev(devi);

	/*
	 * We precompute this stuff here for speed in handling
	 * sbus_dma_map() and CTLOPS_IOMIN.
	 *
	 * XXX	If we ever need to support more than one instance of
	 *	this driver, we'll need to migrate these variables to
	 *	some per-instance state structure.  But for now ..
	 */
	sbus_burst_sizes = ddi_getprop(DDI_DEV_T_ANY, devi,
	    DDI_PROP_DONTPASS, "burst-sizes", 0x17);
	sbus_max_burst_size = 1 << (ddi_fls(sbus_burst_sizes) - 1);
	sbus_min_burst_size = 1 << (ddi_ffs(sbus_burst_sizes) - 1);

	return (DDI_SUCCESS);
}

static int
sbus_add_intrspec(dev_info_t *dip, dev_info_t *rdip, ddi_intrspec_t intrspec,
    ddi_iblock_cookie_t *iblock_cookiep, ddi_idevice_cookie_t *idevice_cookiep,
    u_int (*int_handler)(caddr_t int_handler_arg), caddr_t int_handler_arg,
    int kind)
{
	register int r;

	/*
	 * We only need to do idevice_cookie translation here.
	 */

	r = i_ddi_add_intrspec(dip, rdip, intrspec, iblock_cookiep,
		idevice_cookiep, int_handler, int_handler_arg, kind);

	if (r == DDI_SUCCESS && idevice_cookiep) {
		idevice_cookiep->idev_priority
		    = sparc_to_sbus(idevice_cookiep->idev_priority);
	}

	return (r);
}

static int
sbus_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareq, ddi_dma_handle_t *handlep)
{
	/*
	 * We only have burstsize constraints to add.
	 */

	dmareq->dmar_limits->dlim_burstsizes &= sbus_burst_sizes;
	return (ddi_dma_map(dip, rdip, dmareq, handlep));
}

/* #define SBUS_DEBUG */

#ifdef	SBUS_DEBUG
int sbus_debug_flag;
#define	sbus_debug	if (sbus_debug_flag) printf
#endif	SBUS_DEBUG


static int
sbus_ctlops(dev_info_t *dip, dev_info_t *rdip,
    ddi_ctl_enum_t op, void *arg, void *result)
{
	/*
	 * XXX	Why isn't this a big 'case' statement?
	 */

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

#ifdef	SBUS_DEBUG
			sbus_debug("number of range properties (slots) %d\n",
			    sparc_pd_getnrng(dip));
#endif	SBUS_DEBUG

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

					/* create identification property */

					sprintf(ident, "slot%x", slot);
					(void) ddi_prop_create(DDI_DEV_T_NONE,
					    cdip, DDI_PROP_CANSLEEP, "ident",
					    ident, sizeof (ident));

					return (impl_ddi_sbus_initchild(arg));
				}
			}
			return (DDI_FAILURE);
		}

		return (impl_ddi_sbus_initchild(arg));
	}

	if (op == DDI_CTLOPS_UNINITCHILD) {
		extern void impl_ddi_sunbus_removechild(dev_info_t *);

		impl_ddi_sunbus_removechild(arg);
		return (DDI_SUCCESS);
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

			/*
			 * XXX	Maybe we should print 'onboard SBus'
			 *	.. though 4c onboard is slot 0 and 4m
			 *	onboard is slot f .. so this is tricky.
			 */
			cmn_err(CE_CONT, "?SBus slot %x 0x%x",
			    rp->regspec_bustype, rp->regspec_addr);
		}

		for (i = 0, n = sparc_pd_getnintr(rdip); i < n; i++) {

			register int pri, sbuslevel;

			if (i == 0)
				cmn_err(CE_CONT, "? ");
			else
				cmn_err(CE_CONT, "?, ");

			pri = INT_IPL(sparc_pd_getintr(rdip, i)->intrspec_pri);
			/*
			 * When might 'sbuslevel' be -1 .. well on the 4m of
			 * course - the 'onboard SBus' generates interrupts
			 * at non-SBus levels .. sigh.
			 */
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
		if (DEVI_PD(rdip) && sparc_pd_getnreg(rdip) > 0) {
			/*
			 * Only early sun4c needs default for slave-only.
			 * Other archs have no slave-only slots. The test
			 * based on romvec version is actually generic.
			 *
			 * XXX: For sun4e, defvalue should be 4, always.
			 * To do this, set up a slave-only root node
			 * property in sun4e's autoconf.c:add_root_props()
			 * table with integer value 4.
			 */
			extern int prom_getversion(void);
			int defvalue = (prom_getversion() == 0) ? 8 : 0;
			u_int slot = sparc_pd_getreg(rdip, 0)->regspec_bustype;
			int slaveslot = ddi_getprop(DDI_DEV_T_ANY, dip, 0,
			    "slave-only", defvalue);
			if ((1<<slot) & slaveslot)
				return (DDI_SUCCESS);
		}
		return (DDI_FAILURE);
	} else if (op == DDI_CTLOPS_AFFINITY) {
		dev_info_t *dipb = (dev_info_t *) arg;
		if ((DEVI_PD(rdip) && sparc_pd_getnreg(rdip) > 0) &&
		    (DEVI_PD(dipb) && sparc_pd_getnreg(dipb) > 0)) {
			u_int slot = sparc_pd_getreg(rdip, 0)->regspec_bustype;
			u_int slot_b =
			    sparc_pd_getreg(dipb, 0)->regspec_bustype;
			if (slot == slot_b)
				return (DDI_SUCCESS);
		}
		return (DDI_FAILURE);
	} else {
		return (ddi_ctlops(dip, rdip, op, arg, result));
	}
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
	extern const char sbus_to_sparc_tbl[];

	if (sbuslevel < 1 || sbuslevel > 7)
		return (-1);
	else
		return ((int)sbus_to_sparc_tbl[sbuslevel]);
}

static int
sparc_to_sbus(int pri)
{
	register int sbuslevel;

	for (sbuslevel = 1; sbuslevel <= 7; sbuslevel++)
		if (sbus_to_sparc(sbuslevel) == pri)
			return (sbuslevel);
	return (-1);
}
