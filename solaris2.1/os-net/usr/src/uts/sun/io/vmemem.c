/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)vmemem.c	1.12	92/08/26 SMI"	/* SVr4 5.0 */

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/cmn_err.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/open.h>
#include <sys/stat.h>
#include <sys/ddi_impldefs.h>

/* #define	VMEMEM_DEBUG */

#ifdef	VMEMEM_DEBUG
int vmemem_debug_flag;
#define	vmemem_debug   if (vmemem_debug_flag) printf
#endif	VMEMEM_DEBUG


static void *vmemem_state_head;
struct vmemem_unit {
	int size;
	u_long pagesize;
	int xfersize;
	dev_info_t *dip;
};


static int vmemem_open(dev_t *, int, int, cred_t *);
static int vmemem_close(dev_t, int, int, struct cred *);
static int vmemem_read(dev_t, struct uio *, cred_t *);
static int vmemem_write(dev_t, struct uio *, cred_t *);
static int vmemem_mmap(dev_t, off_t, int);

static struct cb_ops vmemem_cb_ops = {

	vmemem_open,		/* open */
	vmemem_close,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	vmemem_read,		/* read */
	vmemem_write,		/* write */
	nodev,			/* ioctl */
	nodev,			/* devmap */
	vmemem_mmap,		/* mmap */
	ddi_segmap,		/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_NEW | D_MP		/* Driver compatibility flag */

};

static int vmemem_identify(dev_info_t *devi);
static int vmemem_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);
static int vmemem_detach(dev_info_t *devi, ddi_detach_cmd_t cmd);
static int vmemem_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
    void **result);

static struct dev_ops vmemem_ops = {

	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	vmemem_info,		/* getinfo */
	vmemem_identify,	/* identify */
	nulldev,		/* probe */
	vmemem_attach,		/* attach */
	vmemem_detach,		/* detach */
	nodev,			/* reset */
	&vmemem_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* bus operations */

};

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>
#include <sys/errno.h>
extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module.  This one is a driver */
	"VME memory driver", /* Name of module. */
	&vmemem_ops,	/* driver ops */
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
	int error;

	if ((error = ddi_soft_state_init(&vmemem_state_head,
		sizeof (struct vmemem_unit), 1)) != 0) {
			return (error);
	}
	if ((error = mod_install(&modlinkage)) != 0) {
		ddi_soft_state_fini(&vmemem_state_head);
	}
	return (error);
}


static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

/*
 * Check to see if anyone's using the driver, returning EBUSY if they are,
 */
static int
_fini(void)
{
	int error;

	if ((error = mod_remove(&modlinkage)) == 0) {
		ddi_soft_state_fini(&vmemem_state_head);
	}
	return (error);
}

static int
vmemem_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "vmemem") == 0) {
		return (DDI_IDENTIFIED);
	}
	return (DDI_NOT_IDENTIFIED);
}

static int
vmemem_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	register int xfersize, size, error = DDI_FAILURE;
	register struct vmemem_unit *un;
	int instance, ilen;
	char *ident;

	switch (cmd) {
	case DDI_ATTACH:
		instance = ddi_get_instance(devi);

		size = ddi_getprop(DDI_DEV_T_NONE, devi,
			DDI_PROP_DONTPASS | DDI_PROP_CANSLEEP, "size", -1);
		if (size == -1) {
#ifdef	VMEMEM_DEBUG
		    vmemem_debug(
			"vmemem_attach: No size prop for instance %d\n",
			instance);
#endif	VMEMEM_DEBUG
			break;
		}

		if (ddi_getlongprop(DDI_DEV_T_NONE, devi,
			DDI_PROP_DONTPASS | DDI_PROP_CANSLEEP, "ident",
			(caddr_t) &ident, &ilen) != DDI_PROP_SUCCESS) {
#ifdef	VMEMEM_DEBUG
		    vmemem_debug(
			"vmemem_attach: No ident prop for instance %d\n",
			instance);
#endif	VMEMEM_DEBUG
			break;
		}

		xfersize = ddi_getprop(DDI_DEV_T_NONE, devi,
			DDI_PROP_DONTPASS | DDI_PROP_CANSLEEP, "xfersize", -1);
		if (xfersize == -1) {
#ifdef	VMEMEM_DEBUG
		    vmemem_debug(
			"vmemem_attach: No xfersize prop for instance %d\n",
			instance);
#endif	VMEMEM_DEBUG
			break;
		}

		if (ddi_soft_state_zalloc(vmemem_state_head,
		    instance) != DDI_SUCCESS)
			break;

		if ((un = ddi_get_soft_state(vmemem_state_head,
		    instance)) == NULL) {
			ddi_soft_state_free(vmemem_state_head, instance);
			break;
		}

		if (ddi_create_minor_node(devi, ident, S_IFCHR, instance,
		    NULL, NULL) == DDI_FAILURE) {
			(void) kmem_free((_VOID *) ident, ilen);
			ddi_remove_minor_node(devi, NULL);
			ddi_soft_state_free(vmemem_state_head, instance);
			break;
		}
		(void) kmem_free((_VOID *) ident, ilen);
		un->dip = devi;
		un->size = size;
		un->xfersize = xfersize;
		un->pagesize = ddi_ptob(devi, 1);

#ifdef	VMEMEM_DEBUG
		vmemem_debug("vmemem_attach: (dip) %x, (size) %x\n",
		    devi, size);
#endif	VMEMEM_DEBUG

		ddi_report_dev(devi);
		error = DDI_SUCCESS;
		break;
	default:
		break;
	}
	return (error);
}


/*ARGSUSED*/
static int
vmemem_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	if (cmd == DDI_DETACH)  {
		int instance = ddi_get_instance(devi);

		ddi_remove_minor_node(devi, NULL);
		ddi_soft_state_free(vmemem_state_head, instance);
		return (DDI_SUCCESS);
	}
	return (DDI_FAILURE);
}

/*
 * This code used to live in mem.c
 */

static int
vmemem_open(dev_t *devp, int flag, int typ, cred_t *cred)
{
	register struct vmemem_unit *un;
	int instance;

	if (typ != OTYP_CHR)
		return (EINVAL);

	instance = getminor(*devp);
	if ((un = ddi_get_soft_state(vmemem_state_head, instance)) == NULL) {
		return (ENXIO);
	}
	return (0);
}

static int
vmemem_close(dev_t dev, int flag, int otyp, struct cred *cred)
{
	if (otyp != OTYP_CHR)
		return (EINVAL);

	return (0);
}

static int
vmemem_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register int instance, error = DDI_FAILURE;
	register struct vmemem_unit *un;


	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		instance = getminor((dev_t) arg);
		if ((un = ddi_get_soft_state(vmemem_state_head,
		    instance)) != NULL) {
			*result = (void *) un->dip;
			error = DDI_SUCCESS;
#ifdef	VMEMEM_DEBUG
		vmemem_debug("vmemem_info: returning (dip) %x\n", un->dip);
#endif	VMEMEM_DEBUG

		}
		break;

	case DDI_INFO_DEVT2INSTANCE:
		instance = getminor((dev_t) arg);
		*result = (void *) instance;
		error = DDI_SUCCESS;
		break;

	default:
		break;
	}
	return (error);
}

static int
vmemem_read(dev_t dev, struct uio *uio, cred_t *cred)
{
	return (vmemem_rw(dev, uio, UIO_READ, cred));
}

static int
vmemem_write(dev_t dev, struct uio *uio, cred_t *cred)
{
	return (vmemem_rw(dev, uio, UIO_WRITE, cred));
}

/* ARGSUSED */
static int
vmemem_rw(dev_t dev, struct uio *uio, int rw, cred_t *cred)
{
	register int o;
	register u_int c, v;
	register struct iovec *iov;
	register struct vmemem_unit *un;
	int instance, error = 0;
	u_long pagesize, msize;
	dev_info_t *dip;
	caddr_t reg;

	instance = getminor(dev);
	if ((un = ddi_get_soft_state(vmemem_state_head, instance)) == NULL) {
		return (ENXIO);
	}
	dip = un->dip;
	pagesize = un->pagesize;

	while (uio->uio_resid > 0 && error == 0) {
		iov = uio->uio_iov;
		if (iov->iov_len == 0) {
			uio->uio_iov++;
			uio->uio_iovcnt--;
			if (uio->uio_iovcnt < 0)
				cmn_err(CE_PANIC, "vmemem_rw\n");
			continue;
		}

		if (uio->uio_offset > un->size) {
			return (EFAULT);
		}

		if (uio->uio_offset == un->size) {
			return (0);		/* EOF */
		}

#ifdef	VMEMEM_DEBUG
		{ struct regspec *rp;

			rp = ddi_rnumber_to_regspec(dip, 0);
			if (rp == NULL) {
			    vmemem_debug(
				"vmemem_rw: No reg property for instance %d\n",
				instance);
			} else {
			    vmemem_debug(
				"vmemem_rw: Mapping (%x) bytes from off (%x) ",
				    rp->regspec_size, uio->uio_offset);
				vmemem_debug(
				    "within space (%x)\n", rp->regspec_bustype);
			}
		}
#endif	VMEMEM_DEBUG

		/*
		 * Mapin for VME bus, no cache operation
		 * is involved.
		 */

		msize = pagesize - ((int) uio->uio_offset & (pagesize - 1));
		if (ddi_map_regs(dip, 0, &reg, uio->uio_offset, (off_t)msize)) {
			return (EFAULT);
		}
		c = min((u_int) msize, (u_int) iov->iov_len);
		if (ddi_peekpokeio(dip, uio, rw, reg, (int)c,
		    un->xfersize) != DDI_SUCCESS)
			error = EFAULT;

		ddi_unmap_regs(dip, 0, &reg, uio->uio_offset, (off_t)msize);
	}
	return (error);
}


/*ARGSUSED*/
static int
vmemem_mmap(dev_t dev, off_t off, int prot)
{
	register struct vmemem_unit *un;
	dev_info_t *dip;
	u_long msize;
	int pfn, instance;
	caddr_t reg;

	instance = getminor(dev);
	if ((un = ddi_get_soft_state(vmemem_state_head, instance)) == NULL) {
		return (-1);
	}
	dip = un->dip;

	if (off >= un->size) {
		cmn_err(CE_WARN,
		    "vmemem_mmap: offset (%x) out of address space (%x)\n",
		    off, un->size);
		return (-1);
	}

#ifdef  VMEMEM_DEBUG
	{ struct regspec *rp;

		rp = ddi_rnumber_to_regspec(dip, 0);
		if (rp == NULL) {
			vmemem_debug(
			    "vmemem_mmap: No reg property for instance %d\n",
			    instance);
		} else {
			vmemem_debug(
			    "vmemem_mmap: Mapping (%x) bytes from offset (%x) ",
			    rp->regspec_size, off);
			vmemem_debug(
			    "within space (%x)\n", rp->regspec_bustype);
		}
	}
#endif  VMEMEM_DEBUG

	msize = un->pagesize - ((int) off & (un->pagesize - 1));
	if (ddi_map_regs(dip, 0, &reg, off, (off_t) msize)) {
		return (-1);
	}

	pfn = hat_getkpfnum(reg);
	ddi_unmap_regs(dip, 0, &reg, off, (off_t) msize);

#ifdef  VMEMEM_DEBUG
	vmemem_debug("vmemem_mmap: returning pfn %x\n", pfn);
#endif	VMEMEM_DEBUG

	return (pfn);
}
