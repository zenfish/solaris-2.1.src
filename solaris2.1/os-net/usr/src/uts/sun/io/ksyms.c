#ident	"@(#)ksyms.c	1.7	92/03/04 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * ksyms driver - provides access to an ELF image containing 2 sections,
 * a symbol table and its associated string table. The two tables are
 * produced by concatenating the system symbol/string tables together.
 * See doc for more information.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/file.h>
#include <sys/cmn_err.h>
#include <sys/fcntl.h>
#include <sys/uio.h>
#include <sys/kmem.h>
#include <sys/cred.h>
#include <sys/mman.h>
#include <sys/errno.h>
#include <sys/stat.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/modctl.h>
#include <sys/ksyms.h>
#include <vm/as.h>
#include <vm/seg_vn.h>

extern nodev();

static int ksyms_identify(dev_info_t *);
static int ksyms_attach(dev_info_t *, ddi_attach_cmd_t);
static int ksyms_detach(dev_info_t *, ddi_detach_cmd_t);
static int ksyms_info(dev_info_t *, ddi_info_cmd_t, void *, void **);
static int ksyms_open(dev_t *, int, int, struct cred *);
static int ksyms_close(dev_t, int, int, struct cred *);
static int ksyms_read(dev_t, struct uio *, struct cred *);
static int ksyms_mmap(dev_t, off_t, int);
static int ksyms_prop_op(dev_t, dev_info_t *, ddi_prop_op_t,
    int, char *, caddr_t, int *);
static dev_info_t *ksyms_devi;

/*
 * Description of MT locks.
 *
 * image_mtx: protects ksyms_image global array.
 *
 * clone_mtx: protects ksyms_clones global array. Since this array holds
 * pointers to the image array, you must hold image_mtx BEFORE holding
 * clone_mtx. If you don't, you'll deadlock. Use where the clone array is
 * referenced/modified.
 *
 */
kmutex_t	*clone_mtx;	/* protect clone list */
kmutex_t	*image_mtx;	/* protect image list */

struct cb_ops	ksyms_cb_ops = {
	ksyms_open,		/* open */
	ksyms_close,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	ksyms_read,		/* read */
	nodev,			/* write */
	nodev,			/* ioctl */
	nodev,			/* devmap */
	ksyms_mmap,		/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	ksyms_prop_op,		/* prop_op */
	0,			/* streamtab  */
	D_NEW | D_MP		/* Driver compatibility flag */
};

struct dev_ops	ksyms_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ksyms_info,		/* info */
	ksyms_identify,		/* identify */
	nulldev,		/* probe */
	ksyms_attach,		/* attach */
	ksyms_detach,		/* detach */
	nodev,			/* reset */
	&ksyms_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* no bus operations */
};

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,
	"kernel symbols driver",
	&ksyms_ops,
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv,
	NULL
};

static int
_init()
{
	register int error;

	/* allocate mutex locks */
	clone_mtx = (kmutex_t *)kmem_alloc(sizeof (kmutex_t),
	    KM_SLEEP);
	image_mtx = (kmutex_t *)kmem_alloc(sizeof (kmutex_t),
	    KM_SLEEP);
	mutex_init(clone_mtx, "ksyms_clones", MUTEX_DEFAULT,
	    (void *)0);
	mutex_init(image_mtx, "ksyms_images", MUTEX_DEFAULT,
	    (void *)0);

	if ((error = mod_install(&modlinkage)) != 0) {
		mutex_destroy(clone_mtx);
		mutex_destroy(image_mtx);
		kmem_free(clone_mtx, sizeof (kmutex_t));
		kmem_free(image_mtx, sizeof (kmutex_t));
	}
	return (error);
}

static int
_fini()
{
	register int e;

	if ((e = mod_remove(&modlinkage)) != 0)
		return (e);

	ksyms_cleanup(0);	/* free any unreferenced ELF images */
	ksyms_reset();		/* dump our allocated tables */
	mutex_destroy(clone_mtx);
	mutex_destroy(image_mtx);
	kmem_free(clone_mtx, sizeof (kmutex_t));
	kmem_free(image_mtx, sizeof (kmutex_t));

	return (0);
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

/* ARGSUSED */
static int
ksyms_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		*result = (void *)ksyms_devi;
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
ksyms_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "ksyms") == 0) {
		return (DDI_IDENTIFIED);
	} else
		return (DDI_NOT_IDENTIFIED);
}

static int
ksyms_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);
	if (ddi_create_minor_node(devi, "ksyms", S_IFCHR, 0, NULL, NULL) ==
	    DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (DDI_FAILURE);
	} else {
		ksyms_devi = devi;
		return (DDI_SUCCESS);
	}
/* NOTREACHED */
}

static int
ksyms_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);
	ddi_remove_minor_node(devi, NULL);
	return (DDI_SUCCESS);
}

/*
 * property operations. Return the size of the referenced ksyms image. We
 * only  handle size property requests. Others are passed on.
 *
 * CAVEATS: The user should be open() ksyms first, and then use fstat().
 * If they don't, then the dev passed in may not refer to any currently
 * available image; certainly not the right one. (Don't use stat()!)
 */
static int
ksyms_prop_op(dev_t dev, dev_info_t *di, ddi_prop_op_t prop,
    int m, char *name, caddr_t valuep, int *lengthp)
{
	register struct elf_image *eip;
	register int km_flags;
	register caddr_t retbuf;
	register int status = DDI_PROP_SUCCESS;

	if (strcmp(name, "size") == 0) {
#ifdef	KSYMS_DEBUG
		printf("ksyms_prop_op: dev is %x\n", getminor(dev));
#endif	/* KSYMS_DEBUG */

		mutex_enter(image_mtx);
		if ((eip = ksyms_elfimage(dev)) == (struct elf_image *)0) {
			mutex_exit(image_mtx);
			return (DDI_PROP_NOT_FOUND);
		}

		/*
		 * allocate space if necessary. Set buffer to size.
		 */
		switch (prop) {

		case PROP_LEN:
			*lengthp = sizeof (int);
			status = DDI_PROP_SUCCESS;
			goto prop_xit;

		case PROP_LEN_AND_VAL_ALLOC:

			if (m & DDI_PROP_CANSLEEP)
				km_flags = KM_SLEEP;
			else
				km_flags = KM_NOSLEEP;
			retbuf = (caddr_t)kmem_alloc(sizeof (int), km_flags);
			if (retbuf == (caddr_t)0) {
				cmn_err(CE_CONT, "ksyms: no memory for \
size property.\n");
				status = DDI_PROP_NO_MEMORY;
				goto prop_xit;
			}
			/* LINTED [no alignment problem - treat as char. */
			*(caddr_t *)valuep = retbuf;
			*lengthp = sizeof (int);
			break;

		case PROP_LEN_AND_VAL_BUF:
			if (sizeof (int) > (*lengthp)) {
				status =  DDI_PROP_BUF_TOO_SMALL;
				goto prop_xit;
			} else
				*lengthp = sizeof (int);
			retbuf = valuep;
			break;
		}
#ifdef	KSYMS_DEBUG
		printf("ksyms_prop_op: returning size: %x\n",
		    eip->elf_size);
#endif	/* KSYMS_DEBUG */
		*((int *)retbuf) = (int)eip->elf_size;
		status = DDI_PROP_SUCCESS;
		goto prop_xit;
	} else
		return (ddi_prop_op(dev, di, prop, m, name,
		    valuep, lengthp));
prop_xit:
	mutex_exit(image_mtx);
	return (status);
}

/*
 * Open the ELF image to kernel symbol/string info.
 * This is a clone driver.  The minor number returned
 * associates a particular ELF image with this open.
 */
/* ARGSUSED */
static int
ksyms_open(dev_t *devp, int flag, int otyp, struct cred *cred)
{

	/* initialize the driver */
	ksyms_init();

	/* stop autounloading  */
	mutex_enter(&mod_unload_lock);
	(void) modunloadctrl(MOD_AUTOUNLOAD_OFF);
	mutex_exit(&mod_unload_lock);

	if (ksyms_create(devp) < 0) {
		mutex_enter(&mod_unload_lock);
		(void) modunloadctrl(MOD_AUTOUNLOAD_ON);
		mutex_exit(&mod_unload_lock);
		return (ENXIO);
	}

	return (0);
}

/* ARGSUSED */
static int
ksyms_close(dev_t dev, int flag, int otyp, struct cred *cred)
{
	/*
	 * We're no longer referencing this ELF image.  If somebody
	 * else is still accessing it or this image is a snapshot of the
	 * current modules loaded in the system, keep the image around.
	 * Otherwise, get rid of it now.
	 */
	ksyms_clsclone(dev);

	/*
	 * Request the reenablement of autounloading
	 */
	mutex_enter(&mod_unload_lock);
	(void) modunloadctrl(MOD_AUTOUNLOAD_ON);
	mutex_exit(&mod_unload_lock);
	return (0);
}

/* ARGSUSED */
static int
ksyms_read(dev_t dev, struct uio *uio, struct cred *cred)
{
	register int req;
	register int len;
	register int error = 0;
	struct elf_image *eip;
	off_t offset;

	mutex_enter(image_mtx);
	if ((eip = ksyms_elfimage(dev)) == NULL) {
		error = ENXIO;
		goto read_xit;
	}

	offset = (off_t)uio->uio_offset;
	for (req = 0; req < uio->uio_iovcnt; req++) {
		len = uio->uio_iov[req].iov_len;

		if (offset >= eip->elf_size)
			break;

		if (offset + len >= eip->elf_size)
			len = eip->elf_size - offset;

		error = uiomove(eip->elf_base + offset, len, UIO_READ, uio);

		if (error)
			goto read_xit;

		offset += len;
	}
read_xit:
	mutex_exit(image_mtx);
	return (error);
}

/*
 * return the address of the image referenced by dev.
 */
/* ARGUSED */
static int
ksyms_mmap(dev_t dev, off_t off, int prot)
{
	extern struct as kas;
	struct elf_image *eip;
	register caddr_t addr;
	register caddr_t pg_bound;
	register caddr_t pg_offset;

	/* Check the permissions - PROT_WRITE is not allowed */
	if (prot & PROT_WRITE) {
#ifdef	KSYMS_DEBUG
		printf("ksyms_mmap: Bad permissions.\n");
#endif	/* KSYMS_DEBUG */
		return (-1);
	}

	/* get the image associated with the device */
	mutex_enter(image_mtx);
	eip = ksyms_elfimage(dev);

	if ((eip == (struct elf_image *)0) || (off > eip->elf_size)) {
#ifdef	KSYMS_DEBUG
		printf("ksyms_mmap: bad image/ off: %x > size: %x\n",
		    off, eip->elf_size);
#endif	/* KSYMS_DEBUG */
		mutex_exit(image_mtx);
		return (-1);
	}

	addr = eip->elf_base;
	pg_offset = (caddr_t)((u_long)addr + (u_long)off);
	mutex_exit(image_mtx);
	/*
	 * Fault in page as we reference it. Round address down to
	 * page boundary. The size we ask for is sizeof (char), assuming
	 * that as_fault will get us the whole page.
	 */
	pg_bound = pg_offset - ((u_int)pg_offset % PAGESIZE);
	if (as_fault(kas.a_hat, &kas, pg_bound, sizeof (char), F_INVAL,
	    S_READ) != 0) {
#ifdef	KSYMS_DEBUG
		printf("ksyms_mmap: as_fault failed.\n");
#endif	/* KSYMS_DEBUG */
		return (-1);
	}
	return ((int)hat_getkpfnum(pg_offset));
}
