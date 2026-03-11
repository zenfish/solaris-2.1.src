/*
 * Copyright (c) 1988-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)mem.c	1.8	92/07/21 SMI" 
		/* From 4.1.1 sun4/mem.c 1.16 */

/*
 * Memory special file
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/user.h>
#include <sys/buf.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/vm.h>
#include <sys/uio.h>
#include <sys/mman.h>
#include <vm/seg.h>
#include <sys/stat.h>

#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/eeprom.h>
#include <vm/seg_kmem.h>
#include <vm/seg_vn.h>

#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/mem.h>
#include <sys/obpdefs.h>
#include <sys/types.h>
#include <sys/conf.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/modctl.h>

extern kmutex_t mm_lock;	/* protects mm_map */

caddr_t mm_map;

u_char	zero_minor = M_ZERO;	/* XXX - hack for mmap code */

#if defined(SAS) || defined(MPSAS)
extern int _availmem;	/* physical memory available in SAS */
#else
extern struct memlist *phys_install;
#endif SAS

static int mmopen(), mmread(), mmwrite(), mmmmap(), mmsegmap();

static int
mm_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result);
static int mm_identify(dev_info_t *);
static int mm_attach(dev_info_t *, ddi_attach_cmd_t);
static dev_info_t *mm_dip;	/* private copy of devinfo pointer */

struct cb_ops	mm_cb_ops = {

	mmopen,			/* open */
	nulldev,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	mmread,			/* read */
	mmwrite,		/* write */
	nodev,			/* ioctl */
	nodev,			/* devmap */
	mmmmap,			/* mmap */
	mmsegmap,		/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_NEW | D_MP | D_64BIT	/* Driver compatibility flag */
};

struct dev_ops	mm_ops = {

	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	mm_info,		/* get_dev_info */
	mm_identify,		/* identify */
	nulldev,		/* probe */
	mm_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	&mm_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* bus operations */

};



extern nodev(), nulldev();
extern dseekneg_flag;
extern struct mod_ops mod_driverops;
extern struct dev_ops loop_ops;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"memory special driver for 'mm'",
	&mm_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv, 
	NULL
};


_init()
{     
	return (mod_install(&modlinkage));
} 
 

static int
_fini()
{
	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

static int
mm_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "mm") == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}

/*ARGSUSED*/
static int
mm_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	int i;
	struct mem_minor {
		char *name;
		int minor;
	} mm[6] = {
		{ "mem",	0},
		{ "kmem",	1},
		{ "null",	2},
		{ "mbmem",	3},
		{ "mbio",	4},
		{ "zero",	12},
	};

	for (i = 0; i < 6; i++) {
		if (ddi_create_minor_node(devi, mm[i].name, S_IFCHR,
		    mm[i].minor, NULL, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(devi, NULL);
			return (-1);
		}
	}

	mm_dip = devi;
	return (DDI_SUCCESS);
}

/*ARGSUSED*/
static int
mm_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev = (dev_t) arg;
	register int instance, error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		*result = (void *)mm_dip;
		error = DDI_SUCCESS;
		break;
	case DDI_INFO_DEVT2INSTANCE:
		*result = (void *)0;
		error = DDI_SUCCESS;
		break;
	default:
		error = DDI_FAILURE;
	}
	return (error);
}

static int
mmopen(devp, flag, typ, cred)
	dev_t *devp;
	int flag;
	int typ;
	struct cred *cred;
{
	dev_t dev = *devp;

	switch (getminor(dev)) {

	case M_MEM:
	case M_KMEM:
	case M_NULL:
	case M_ZERO:
		/* standard devices */
		break;

	default:
		/* Unsupported or unknown type */
		return (EINVAL);
	}
	return (0);
}

static int
mmread(dev, uio, cred)
	dev_t dev;
	struct uio *uio;
	cred_t *cred;
{
	return (mmrw(dev, uio, UIO_READ, cred));
}

static int
mmwrite(dev, uio, cred)
	dev_t dev;
	struct uio *uio;
	cred_t *cred;
{
	return (mmrw(dev, uio, UIO_WRITE, cred));
}

/*
 * When reading the M_ZERO device, we simply copyout the zeroes
 * array in NZEROES sized chunks to the user's address.
 *
 * XXX - this is not very elegant and should be redone.
 */
#define	NZEROES		0x100
static char zeroes[NZEROES];

/*ARGSUSED*/
static int
mmrw(dev, uio, rw, cred)
	dev_t dev;
	struct uio *uio;
	enum uio_rw rw;
	cred_t *cred;
{
	register int o;
	register u_int c, v;
	register struct iovec *iov;
	int error = 0;
	struct memlist *pmem;

	while (uio->uio_resid > 0 && error == 0) {
		iov = uio->uio_iov;
		if (iov->iov_len == 0) {
			uio->uio_iov++;
			uio->uio_iovcnt--;
			if (uio->uio_iovcnt < 0)
				panic("mmrw");
			continue;
		}
		switch (getminor(dev)) {

		case M_MEM:
			v = btop(uio->uio_offset);
#if !defined(SAS) && !defined(MPSAS)
			for (pmem = phys_install;
			    pmem != (struct memlist *)NULL;
			    pmem = pmem->next) {
				if (v >= btop(pmem->address) &&
				    v < btop(pmem->address + pmem->size))
					break;
			}
			if (pmem == (struct memlist *)NULL)
				goto fault;
#else SAS
			if (v >= btop(_availmem))
				goto fault;
#endif SAS
			mutex_enter(&mm_lock);
			segkmem_mapin(&kvseg, mm_map, MMU_PAGESIZE,
			    (u_int)(rw == UIO_READ ? PROT_READ :
			    PROT_READ | PROT_WRITE), v, 0);
			o = (int)uio->uio_offset & PGOFSET;
			c = MIN((u_int)(NBPG - o), (u_int)iov->iov_len);
			/*
			 * We restrict ourselves to only do the rest of the
			 * page because we have only one page of mapping
			 * behind mm_map.
			 */
			c = MIN(c, (u_int)(NBPG -
				((int)iov->iov_base & PGOFSET)));
			error = uiomove((caddr_t)&mm_map[o], (long)c, rw, uio);
			segkmem_mapout(&kvseg, mm_map, MMU_PAGESIZE);
			mutex_exit(&mm_lock);
			break;

		case M_KMEM:
			c = iov->iov_len;
			if (kernacc((caddr_t)uio->uio_offset, c,
			    rw == UIO_READ ? B_READ : B_WRITE)) {
				mutex_enter(&mm_lock);
				error = uiomove((caddr_t)uio->uio_offset,
					(int)c, rw, uio);
				mutex_exit(&mm_lock);
				continue;
			}
			mutex_enter(&mm_lock);
			if (ddi_peekpokeio((dev_info_t *)0, uio, rw,
			    (caddr_t)uio->uio_offset, (int)c, sizeof (long))
			    != DDI_SUCCESS)
				error = EFAULT;
			mutex_exit(&mm_lock);
			break;

		case M_ZERO:
			if (rw == UIO_READ) {
				c = MIN(iov->iov_len, sizeof (zeroes));
				error = uiomove(zeroes, (int)c, rw, uio);
				break;
			}
			/* else it's a write, fall through to NULL case */

		case M_NULL:
			if (rw == UIO_READ)
				return (0);
			c = iov->iov_len;
			iov->iov_base += c;
			iov->iov_len -= c;
			uio->uio_offset += c;
			uio->uio_resid -= c;
			break;

		}
	}
	return (error);
fault:
	return (EFAULT);
}

/*ARGSUSED*/
static int
mmmmap(dev, off, prot)
	dev_t dev;
	off_t off;
{
	int pf;
	struct pte pte;
	register struct memlist *pmem;

	switch (getminor(dev)) {

	case M_MEM:
		pf = btop(off);
#if !defined(SAS) && !defined(MPSAS)
		for (pmem = phys_install;
		    pmem != (struct memlist *)NULL; pmem = pmem->next) {
			if (pf >= btop(pmem->address) &&
			    pf < btop(pmem->address + pmem->size))
				return (impl_obmem_pfnum(pf));
		}
#else SAS
		if (pf < btop(_availmem))
			return (impl_obmem_pfnum(pf));
#endif SAS
		break;

	case M_KMEM:
		mmu_getkpte((caddr_t)off, &pte);
		if (pte_valid(&pte))
			return (impl_make_pfnum(&pte));
		break;

	case M_ZERO:
		/*
		 * We shouldn't be mmap'ing to /dev/zero here as
		 * mmsegmap() should have already converted
		 * a mapping request for this device to a mapping
		 * using seg_vn for anonymous memory.
		 */
		break;

	}
	return (-1);
}

/*
 * This function is called when a memory device is mmap'ed.
 * Set up the mapping to the correct device driver.
 */
static int
mmsegmap(dev, off, as, addrp, len, prot, maxprot, flags, cred)
	dev_t dev;
	u_int off;
	struct as *as;
	caddr_t *addrp;
	u_int len;
	u_int prot, maxprot;
	u_int flags;
	struct cred *cred;
{
	struct segvn_crargs vn_a;
	int error;

	/*
	 * If we are not mapping /dev/zero, then use spec_segmap()
	 * to set up the mapping which resolves to using mmmap().
	 */
	if (getminor(dev) != M_ZERO) {
		return (spec_segmap(dev, off, as, addrp, len, prot, maxprot,
		    flags, cred));
	}

	as_rangelock(as);
	if ((flags & MAP_FIXED) == 0) {
		/*
		 * No need to worry about vac alignment since this
		 * is a "clone" object that doesn't yet exist.
		 */
		map_addr(addrp, len, (off_t)off, 0);
		if (*addrp == NULL) {
			as_rangeunlock(as);
			return (ENOMEM);
		}
	} else {
		/*
		 * User specified address -
		 * Blow away any previous mappings.
		 */
		(void) as_unmap(as, *addrp, len);
	}

	/*
	 * Use seg_vn segment driver for /dev/zero mapping.
	 * Passing in a NULL amp gives us the "cloning" effect.
	 */
	vn_a.vp = NULL;
	vn_a.offset = 0;
	vn_a.type = (flags & MAP_TYPE);
	vn_a.prot = prot;
	vn_a.maxprot = maxprot;
	vn_a.cred = cred;
	vn_a.amp = NULL;

	error = as_map(as, *addrp, len, segvn_create, (caddr_t)&vn_a);
	as_rangeunlock(as);
	return (error);
}
