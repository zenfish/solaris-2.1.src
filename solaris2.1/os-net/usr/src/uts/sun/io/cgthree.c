/*
 * Copyright (c) 1988-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)cgthree.c	1.29	92/08/20 SMI"

/*
 * SBus 8 bit color memory frame buffer driver
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/cred.h>
#include <sys/errno.h>
#include <sys/cmn_err.h>
#include <sys/open.h>
#include <sys/file.h>
#include <sys/debug.h>
#include <sys/stat.h>
#include <sys/kmem.h>

#include <sys/fbio.h>
#include <sys/memfb.h>
#include <sys/pixrect.h>
#include <sys/pr_impl_util.h>
#include <sys/pr_planegroups.h>
#include <sys/memvar.h>

#include <sys/cg3var.h>

#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>


/* configuration options */

#define	NO_HWINIT		/* support for broken PROMs */

#ifndef CG3DEBUG
#define	CG3DEBUG 0
#endif	/* CG3DEBUG */

#ifdef NO_HWINIT
int cg3_hwinit = 1;		/* must be non-zero to enable hw init */
int cg3_type = 0;		/* 0 = 66 Hz, 1 = 72 Hz, 2 = small */
#endif /* NO_HWINIT */

#if CG3DEBUG > 0
int cg3_debug = CG3DEBUG;
#define	DEBUGF(level, args)	_STMT(if (cg3_debug >= (level)) \
					cmn_err args; /* space */)
#else
#define	DEBUGF(level, args)	/* nothing */
#endif /* CG3DEBUG */

#define	CG3_CMAP_ENTRIES	MFB_CMAP_ENTRIES

/*
 * Per-instance data
 */
struct cg3_softc {
	kmutex_t	softc_lock;	/* protect softc	*/
	struct mfb_reg	*reg;		/* video chip registers */
#ifndef NO_SUNVIEW
	Pixrect		pr;		/* kernel pixrect */
	struct mprp_data prd;		/* pixrect private data */
#define	_w		pr.pr_size.x
#define	_h		pr.pr_size.y
#else	/* NO_SUNVIEW NOT DEFINED */
	short		_w, _h;		/* resolution */
#endif	/* ifndef NO_SUNVIEW */
	caddr_t		fb;		/* base of framebuffer */
	off_t		size;		/* total size of frame buffer */
	int		dummysize;	/* size of fictious overlay plane */
	int		mapped_by_prom;	/* if true, fb mapped by prom */
	ddi_iblock_cookie_t	iblkc;	/* for blocking cg3 intrs */
	dev_info_t	*devi;		/* for dev-to-devi conversion */
	u_short		cmap_index;	/* colormap update index */
	u_short		cmap_count;	/* colormap update count */
	union {				/* shadow color map */
		u_long	cmap_long[CG3_CMAP_ENTRIES * 3 / sizeof (u_long)];
		u_char	cmap_char[3][CG3_CMAP_ENTRIES];
	} cmap_image;
#define	cmap_rgb	cmap_image.cmap_char[0]
	u_char		cmbuf[CG3_CMAP_ENTRIES];	/* see FBIOPUTCMAP */
};

static int cg3_open(dev_t *, int, int, cred_t *);
static int cg3_close(dev_t, int, int, cred_t *);
static int cg3_ioctl(dev_t, int, int, int, cred_t *, int *);
static int cg3_mmap(dev_t, off_t, int);

static u_int cg3_intr(caddr_t);

static struct cb_ops cg3_cb_ops = {
	cg3_open,		/* open */
	cg3_close,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	cg3_ioctl,		/* ioctl */
	nodev,			/* devmap */
	cg3_mmap,		/* mmap */
	nodev, 			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_NEW|D_MP		/* Driver compatibility flag */
};

static int cg3_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int cg3_identify(dev_info_t *);
static int cg3_attach(dev_info_t *, ddi_attach_cmd_t);
static int cg3_detach(dev_info_t *, ddi_detach_cmd_t);

static struct dev_ops cgthree_ops = {
	DEVO_REV,
	0,			/* refcnt  */
	cg3_info,		/* info */
	cg3_identify,		/* identify */
	nulldev,		/* probe */
	cg3_attach,		/* attach */
	cg3_detach,		/* detach */
	nodev,			/* reset */
	&cg3_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* bus operations */
};

static void	*cg3_state;		/* opaque handle for all the state */

#define	getsoftc(instance)	\
	((struct cg3_softc *)ddi_get_soft_state(cg3_state, (instance)))

/*
 * default structure for FBIOGATTR ioctl
 */
static struct fbgattr cg3_attr =  {
/*	real_type		owner */
	FBTYPE_SUN3COLOR,	0,
/* fbtype: type		    h  w  depth cms  size */
	{ FBTYPE_SUN3COLOR, 0, 0, 8,    256,  0 },
/* fbsattr: flags emu_type	dev_specific */
	{ 0, FBTYPE_SUN4COLOR, { 0 } },
/*	emu_types */
	{ FBTYPE_SUN3COLOR, FBTYPE_SUN4COLOR, -1, -1}
};


/*
 * Enable/disable interrupt
 */
#define	cg3_int_enable(softc)		mfb_int_enable((softc)->reg)
#define	cg3_int_disable(softc)		mfb_int_disable((softc)->reg)

/*
 * Check if color map update is pending
 */
#define	cg3_update_pending(softc)	((softc)->cmap_count)

/*
 * Private support routines
 */
static void cg3_reset_cmap(u_char *, u_int);
static void cg3_cmap_bcopy(u_char *, u_char *, u_int);
static void cg3_update_cmap(struct cg3_softc *, u_int, u_int);

#ifndef NO_SUNVIEW
static cg3_putcolormap(Pixrect *, int, int, u_char *, u_char *, u_char *);
#endif /* ifndef NO_SUNVIEW */

#ifdef NO_HWINIT
static int cg3_pseudoPROM(dev_info_t *);
#endif /* NO_HWINIT */

#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,		/* This is a device driver */
	"cgthree framebuffer v1.29",
	&cgthree_ops,		/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

static int
_init(void)
{
	register int e;

	DEBUGF(1, (CE_CONT, "cg3: compiled %s, %s\n", __TIME__, __DATE__));

	if ((e = ddi_soft_state_init(&cg3_state,
	    sizeof (struct cg3_softc), 1)) != 0) {
		DEBUGF(1, (CE_CONT, "done\n"));
		return (e);
	}

	if ((e = mod_install(&modlinkage)) != 0) {
		ddi_soft_state_fini(&cg3_state);
		DEBUGF(1, (CE_CONT, "done\n"));
	}
	return (e);
}

static int
_fini(void)
{
	register int e;

	if ((e = mod_remove(&modlinkage)) != 0) {
		return (e);
	}
	ddi_soft_state_fini(&cg3_state);
	return (0);
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int
cg3_identify(register dev_info_t *devi)
{
	DEBUGF(10, (CE_CONT, "cg3_identify: %s\n", ddi_get_name(devi)));

	if (strcmp(ddi_get_name(devi), "cgthree") == 0 ||
	    strcmp(ddi_get_name(devi), "SUNW,cgthree") == 0) {
		DEBUGF(1, (CE_CONT, "cg3_identify: identified\n"));
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}


/*ARGSUSED*/
static int
cg3_attach(register dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	register int	instance = ddi_get_instance(devi);
	register struct cg3_softc *softc;
	register int	w, h, linebytes;
	auto int	proplen;
	char		name[16];

	DEBUGF(1, (CE_CONT, "cg3_attach%d, cmd 0x%x\n", instance, cmd));

	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);

#ifdef NO_HWINIT
	/*
	 * Some PROMs don't initialize the hardware on non-console
	 * framebuffers - this can be deduced by a missing width
	 * property.. ick.
	 */
	if (ddi_getproplen(DDI_DEV_T_ANY, devi, DDI_PROP_DONTPASS, "width",
	    &proplen) != DDI_PROP_SUCCESS || proplen != sizeof (int)) {

		/*
		 * Ok, so we peek to see if the device is
		 * out there, try and deduce the monitor type
		 * and the width & height then initialize
		 * it all appropriately (I mean, like why have
		 * a PROM anyway :-)  If we succeed, the "right"
		 * properties will be built into the tree.
		 */
		if (!cg3_pseudoPROM(devi)) {
			return (DDI_FAILURE);
			/*NOTREACHED*/
		}
	}
#endif /* NO_HWINIT */

	/*
	 * Allocate a cg3_softc instance structure for this instance
	 */
	if (ddi_soft_state_zalloc(cg3_state, instance) != 0) {
		return (DDI_FAILURE);
		/*NOTREACHED*/
	}

	softc = getsoftc(instance);
	softc->devi = devi;
	ddi_set_driver_private(devi, (caddr_t)softc);

	/*
	 * Create and initialize the softc and pixrect locks
	 */
	DEBUGF(1, (CE_CONT, "cg3: making mutexes for softc %x\n", softc));
	mutex_init(&softc->softc_lock,
		"cgthree softc", MUTEX_DRIVER, softc->iblkc);

	/*
	 * Map in the device registers
	 */
	if (ddi_map_regs(devi, 0, (caddr_t *)&softc->reg, MFB_OFF_REG,
	    (off_t)sizeof (struct mfb_reg)) != DDI_SUCCESS) {
		ddi_soft_state_free(cg3_state, instance);
		return (DDI_FAILURE);
		/*NOTREACHED*/
	}
	DEBUGF(1, (CE_CONT, "cg3_attach%d reg=0x%x\n",
	    instance, (u_int)softc->reg));

	/*
	 * Get the basic framebuffer properties
	 */
	softc->_w = w = ddi_getprop(DDI_DEV_T_ANY, devi,
	    DDI_PROP_DONTPASS, "width", 1152);
	softc->_h = h = ddi_getprop(DDI_DEV_T_ANY, devi,
	    DDI_PROP_DONTPASS, "height", 900);
	/*
	 * Compute the size of the frame buffer
	 */
	linebytes = ddi_getprop(DDI_DEV_T_ANY, devi,
	    DDI_PROP_DONTPASS, "linebytes", mpr_linebytes(w, 8));
	softc->size = ddi_ptob(devi, ddi_btopr(devi, linebytes * h));

	/*
	 * Compute the size of the dummy overlay/enable planes
	 * (we don't actually have one.. but there you are..
	 *  the graphics world seems full of schizoid devices)
	 */
	softc->dummysize = ddi_ptob(devi,
	    ddi_btopr(devi, mpr_linebytes(w, 1) * h)) * 2;

	/*
	 * If this instance is being used as the console,
	 * then the framebuffer may already be mapped in.
	 * Otherwise, we explicitly map it in here.
	 */
	if ((softc->fb = (caddr_t)ddi_getprop(DDI_DEV_T_ANY, devi,
	    DDI_PROP_DONTPASS, "address", 0)) != (caddr_t)0) {
		softc->mapped_by_prom = 1;
		DEBUGF(2, (CE_CONT, "cgthree%d mapped by PROM\n", instance));
	} else {
		/*
		 * XXX	This is a real waste of resources- we need only
		 *	map it in to have it work with SunView - the exception
		 *	rather than the rule.  We should only map it in when
		 *	we get the FBIOGPIXRECT ioctl.
		 */
		if (ddi_map_regs(devi, 0, (caddr_t *)&softc->fb,
		    MFB_OFF_FB, (off_t)softc->size) != DDI_SUCCESS) {
			goto failed;
			/*NOTREACHED*/
		}
	}

#ifndef NO_SUNVIEW
	/*
	 * SunView stuff
	 */
	softc->prd.mpr.md_linebytes = linebytes;
	softc->prd.mpr.md_image = (MPR_T *)softc->fb;
#endif	/* ifndef NO_SUNVIEW */

	DEBUGF(1, (CE_CONT, "cg3_attach%d fb 0x%x kpfnum 0x%x\n",
		instance, (u_int)softc->fb, kvtoppid((caddr_t)softc->fb)));

	/*
	 * Register the interrupt handler
	 */
	ddi_add_intr(devi, 0, &softc->iblkc, NULL, cg3_intr, (caddr_t)softc);

	/*
	 * Initialize hardware colormap and software colormap images
	 * and if we're not mapped by the PROM, turn the video on.
	 */
	cg3_reset_cmap(softc->cmap_rgb, CG3_CMAP_ENTRIES);
	cg3_update_cmap(softc, 0, CG3_CMAP_ENTRIES);
	if (!softc->mapped_by_prom)
		mfb_set_video(softc->reg, FBVIDEO_ON);

	sprintf(name, "cgthree%d", instance);
	if (ddi_create_minor_node(devi, name, S_IFCHR,
	    instance, DDI_NT_DISPLAY, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		goto failed;
		/*NOTREACHED*/
	}

	ddi_report_dev(devi);
	cmn_err(CE_CONT, "!%s%d: resolution %d x %d\n", ddi_get_name(devi),
	    instance, w, h);

	return (DDI_SUCCESS);
	/*NOTREACHED*/

failed:
	(void) cg3_detach(devi, DDI_DETACH);
	return (DDI_FAILURE);
}

static int
cg3_detach(register dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	register int instance;
	register struct cg3_softc *softc;

	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);

	instance = ddi_get_instance(devi);
	softc = getsoftc(instance);

	if (!softc->mapped_by_prom)
		mfb_set_video(softc->reg, 0);

	cg3_int_disable(softc);

	if (softc->iblkc)
		ddi_remove_intr(devi, (u_int)0, &softc->iblkc);

#ifndef NO_SUNVIEW
	if (!softc->mapped_by_prom && softc->fb != NULL)
		ddi_unmap_regs(devi, (u_int)0, (caddr_t *)&softc->fb,
		    MFB_OFF_FB, (off_t)softc->size);
#endif

	if (softc->reg != NULL)
		ddi_unmap_regs(devi, (u_int)0, (caddr_t *)&softc->reg,
		    MFB_OFF_REG, (off_t)sizeof (struct mfb_reg));

	/*
	 * Destroy the local mutexes
	 */
	mutex_destroy(&softc->softc_lock);

	(void) ddi_soft_state_free(cg3_state, instance);

	return (DDI_SUCCESS);
}

static int
cg3_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register int instance;
	register int error = DDI_FAILURE;
	register struct cg3_softc *softc;

#ifdef	lint
	dip = dip;
#endif

	switch (infocmd) {

	case DDI_INFO_DEVT2DEVINFO:
		instance = getminor((dev_t) arg);
		if ((softc = getsoftc(instance)) != NULL) {
			*result = (void *) softc->devi;
			error = DDI_SUCCESS;
		}
		break;

	case DDI_INFO_DEVT2INSTANCE:
		*result = (void *)getminor((dev_t) arg);
		error = DDI_SUCCESS;
		break;

	default:
		break;
	}

	return (error);
}


/*ARGSUSED*/
static int
cg3_open(dev_t *dev_p, int flag, int otyp, cred_t *cred_p)
{
	register int error;
	register int instance = getminor(*dev_p);

	DEBUGF(2, (CE_CONT, "cg3_open%d\n", instance));

	if (otyp != OTYP_CHR) {
		error = EINVAL;
	} else if (getsoftc(instance) == NULL) {
		error = ENXIO;
	} else {
		error = 0;
	}

	return (error);
}


/*ARGSUSED*/
static int
cg3_close(dev_t dev, int flag, int otyp, cred_t *cred_p)
{
	register int instance = getminor(dev);
	register struct cg3_softc *softc;
	register int error;

	DEBUGF(2, (CE_CONT, "cg3_close%d\n", instance));

	if (otyp != OTYP_CHR) {
		error = EINVAL;
	} else if ((softc = getsoftc(instance)) == NULL) {
		error = ENXIO;
	} else {
		/*
		 * Disable cursor compare
		 * Note that modifying the register needs to be atomic
		 */
		mutex_enter(&softc->softc_lock);
		softc->reg->control &= ~MFB_CR_CURSOR;
		mutex_exit(&softc->softc_lock);
		error = 0;
	}

	return (error);
}


/*
 * The cgthree framebuffer layout is described in
 * memfb.h - there are effectively four non-contiguous
 * regions; in order of increasing physical address:
 *
 * - the ID prom		 MFB_OFF_ID	< 1 page
 * - a page of control registers MFB_OFF_REG	< 1 page
 * - the framebuffer itself	 MFB_OFF_FB	for 1M or so
 * - a dummy overlay area	 MFB_OFF_DUMMY
 *
 * In the attach routine we separately mapped the
 * registers and framebuffer to separate kernel virtual
 * address ranges - softc->reg and softc->fb respectively.
 * So in this routine we convert the external offsets known
 * to userland into mappings of these regions. Note there is
 * no actual hardware corresponding to the dummy overlay area,
 * so any attempt to actually map it will be faulted.
 */
static int
cg3_mmap(dev_t dev, register off_t off, int prot)
{
	register struct cg3_softc *softc = getsoftc(getminor(dev));
	register caddr_t	kvaddr = (caddr_t)0;

#ifdef	lint
	prot = prot;
#endif

	DEBUGF(off ? 9 : 2,
		(CE_CONT, "cg3_mmap%d: 0x%x\n", getminor(dev), (u_int)off));

	if (off == MFB_REG_MMAP_OFFSET) {
		if (drv_priv(ddi_get_cred()) != EPERM)
			kvaddr = (caddr_t)softc->reg;
	} else if (off >= CG3_MMAP_OFFSET) {
		if ((off -= CG3_MMAP_OFFSET) < softc->size)
			kvaddr = (caddr_t)softc->fb + off;
	} else if ((u_int) off < softc->dummysize) {
		/*
		 * in 4.x, this case would return the kpfnum of
		 * the first page of a bogus dummy area regardless
		 * of the offset value, e.g.
		 *
		 * kvaddr = (caddr_t)softc->reg + (MFB_OFF_DUMMY-MFB_OFF_REG);
		 *
		 * We need to sort out what's really intended here..
		 */
		cmn_err(CE_WARN, "cg3_mmap: can't map dummy space!");
	} else if ((u_int) (off -= softc->dummysize) < softc->size)
		kvaddr = (caddr_t)softc->fb + off;

	if (kvaddr != 0) {
		DEBUGF(kvaddr != (caddr_t)softc->fb ? 9 : 2, (CE_CONT,
		    "cg3_mmap: kpfnum 0x%x (0x%x)\n", kvtoppid(kvaddr),
		    kvaddr));
		return (kvtoppid(kvaddr));
	} else
		return (-1);
}


/*
 * Compute color map update parameters: starting
 * index and count.  If count is already nonzero,
 * adjust values as necessary.
 */
static void
cg3_update_cmap(struct cg3_softc *softc, u_int index, u_int count)
{
	if (cg3_update_pending(softc)) {
		if (index + count >
		    (int)(softc->cmap_count += softc->cmap_index)) {
			softc->cmap_count = index + count;
		}
		if (index < (int)softc->cmap_index) {
			softc->cmap_index = index;
		}
		softc->cmap_count -= softc->cmap_index;
	} else {
		softc->cmap_index = index;
		softc->cmap_count = count;
	}
}


#ifndef NO_SUNVIEW
/*
 * More SunView specific stuff
 */

/*
 * Kernel pixrect ops vector
 */
static struct pixrectops cg3_pr_ops = {
	0,				/* patched to mem_rop */
	cg3_putcolormap,
	0,				/* patched to mem_putattributes */
#ifdef _PR_IOCTL_KERNEL_DEFINED
	0
#endif
};

/*
 * XXX	can I share code with ioctl?
 * XXX	vestigial overlay stuff
 *
 */
static
cg3_putcolormap(Pixrect *pr, int index, int count,
    u_char *red, u_char *green, u_char *blue)
{
	register struct cg3_softc *softc = getsoftc(mpr_d(pr)->md_primary);
	register u_int	rindex = (u_int)index;
	register u_int	rcount = (u_int)count;
	register u_char	*map;
	register u_int	entries;

	DEBUGF(5, (CE_CONT, "cg3_putcolormap%d index=%d count=%d\n",
		mpr_d(pr)->md_primary, index, count));

	/*
	 * we lock out all any other user of the softc color buffer,
	 * including the interrupt routine ...
	 * note that the mutex obviates the need to disable interrupts
	 */
	mutex_enter(&softc->softc_lock);

	map = softc->cmap_rgb;
	entries = CG3_CMAP_ENTRIES;

	/* check arguments */
	if (rindex >= entries || rindex + rcount > entries) {
		mutex_exit(&softc->softc_lock);
		return (PIX_ERR);
	}

	if (rcount == 0) {
		mutex_exit(&softc->softc_lock);
		return (0);
	}

	map += rindex * 3;
	cg3_cmap_bcopy(red,	map,	rcount);
	cg3_cmap_bcopy(green,	map+1,	rcount);
	cg3_cmap_bcopy(blue,	map+2,	rcount);

	cg3_update_cmap(softc, rindex, rcount);

	/* enable interrupt so we can load the hardware colormap */
	cg3_int_enable(softc);

	mutex_exit(&softc->softc_lock);
	return (0);
}
#endif /* ifndef NO_SUNVIEW */


#define	COPY(f, s, d, c)	(f((caddr_t)(s), (caddr_t)(d), (u_int)(c)))

/*ARGSUSED*/
static
cg3_ioctl(dev_t dev,
    register int cmd, register int arg, int mode, cred_t *cred_p, int *rval_p)
{
	register int instance = getminor(dev);
	register struct cg3_softc *softc = getsoftc(instance);
	register int error = 0;
#ifndef NO_SUNVIEW
	register int (*copyinfun)(caddr_t, caddr_t, size_t);
	register int (*copyoutfun)(caddr_t, caddr_t, size_t);

	/*
	 * Framebuffers should expect to be called by
	 * the kernel if they intend to support SunView.
	 *
	 * XXX	Fix the gross typecast when bcopy() is typed
	 *	correctly in <sys/ddi.h> (or use kcopy)
	 */
	if ((mode & FKIOCTL) == FKIOCTL)
		copyinfun = copyoutfun = (int (*)())bcopy;
	else {
		copyinfun  = copyin;
		copyoutfun = copyout;
	}

#else /* ifndef NO_SUNVIEW */

	if ((mode & FKIOCTL) == FKIOCTL) {
		return (ENOTTY);
	}

#define	copyinfun	copyin
#define	copyoutfun	copyout
#endif /* ifndef NO_SUNVIEW */

	DEBUGF(2, (CE_CONT, "cg3_ioctl%d: 0x%x\n", instance, cmd));

	switch (cmd) {

	case FBIOPUTCMAP:
	case FBIOGETCMAP: {
		auto struct fbcmap	fbcmap;
		register struct fbcmap	*cmap = &fbcmap;
		register u_int		index, count, entries;
		register u_char		*map;
		register u_char		*cmbuf = softc->cmbuf;

		if (COPY(copyinfun, arg, cmap, sizeof (struct fbcmap)) != 0) {
			error = EFAULT;
			break;
			/*NOTREACHED*/
		}

		index = (u_int)cmap->index;
		count = (u_int)cmap->count;

		switch (PIX_ATTRGROUP(index)) {
		case 0:
		case PIXPG_8BIT_COLOR:
			map = softc->cmap_rgb;
			entries = CG3_CMAP_ENTRIES;
			break;

		default:
			return (EINVAL);
			/*NOTREACHED*/
		}

		if ((index &= PIX_ALL_PLANES) >= entries ||
		    index + count > entries) {
			error = EINVAL;
			break;
			/*NOTREACHED*/
		}

		if (count == 0) {
			break;
			/*NOTREACHED*/
		}

		/*
		 * We force exclusive access for both read and write to the
		 * colormap image in softc.  This is a little stricter
		 * than needed, since there could be any number of readers
		 * so long as there were no writers.  Since color map reads
		 * are so rare the speed gain is not worth the complication.
		 */
		mutex_enter(&softc->softc_lock);

		if (cmd == FBIOPUTCMAP) {
			DEBUGF(2, (CE_CONT, "FBIOPUTCMAP\n"));

			map += index * 3;

			if (COPY(copyinfun, cmap->red, cmbuf, count) != 0)
				goto copyin_error;
			cg3_cmap_bcopy(cmbuf, map++, count);

			if (COPY(copyinfun, cmap->green, cmbuf, count) != 0)
				goto copyin_error;
			cg3_cmap_bcopy(cmbuf, map++, count);

			if (COPY(copyinfun, cmap->blue, cmbuf, count) != 0)
				goto copyin_error;
			cg3_cmap_bcopy(cmbuf, map, count);

			cg3_update_cmap(softc, index, count);
			cg3_int_enable(softc);
			mutex_exit(&softc->softc_lock);
			break;
			/*NOTREACHED*/
	copyin_error:
			/*
			 * and fix up the interrupts again
			 */
			if (cg3_update_pending(softc))
				cg3_int_enable(softc);
			error = EFAULT;
		} else {
			DEBUGF(2, (CE_CONT, "FBIOGETCMAP\n"));

			map += index * 3;

			cg3_cmap_bcopy(cmbuf, map++, -count);
			if (COPY(copyoutfun, cmbuf, cmap->red, count) != 0) {
				error = EFAULT;
				mutex_exit(&softc->softc_lock);
				break;
				/*NOTREACHED*/
			}

			cg3_cmap_bcopy(cmbuf, map++, -count);
			if (COPY(copyoutfun, cmbuf, cmap->green, count) != 0) {
				error = EFAULT;
				mutex_exit(&softc->softc_lock);
				break;
				/*NOTREACHED*/
			}

			cg3_cmap_bcopy(cmbuf, map, -count);
			if (COPY(copyoutfun, cmbuf, cmap->blue, count) != 0) {
				mutex_exit(&softc->softc_lock);
				error = EFAULT;
				break;
				/*NOTREACHED*/
			}
		}
		mutex_exit(&softc->softc_lock);
	}
	break;

	case FBIOGATTR: {
		auto struct fbgattr attr = cg3_attr;

		DEBUGF(2, (CE_CONT, "FBIOGATTR\n"));

		attr.fbtype.fb_width  = softc->_w;
		attr.fbtype.fb_height = softc->_h;
		attr.fbtype.fb_size   = softc->size;

		if (COPY(copyoutfun, &attr, arg, sizeof (struct fbgattr)))
			error = EFAULT;
	}	break;

	case FBIOGTYPE: {
		auto struct fbtype fb = cg3_attr.fbtype;

		DEBUGF(2, (CE_CONT, "FBIOGTYPE\n"));

		fb.fb_type = FBTYPE_SUN4COLOR;
		fb.fb_width  = softc->_w;
		fb.fb_height = softc->_h;
		fb.fb_size   = softc->size;

		if (COPY(copyoutfun, &fb, arg, sizeof (struct fbtype)) != 0)
			error = EFAULT;
	}	break;

#ifndef NO_SUNVIEW

	case FBIOGPIXRECT: {
		auto struct fbpixrect result;
		extern struct pixrectops mem_ops;

		if ((mode & FKIOCTL) != FKIOCTL) {
			error = ENOTTY;
			DEBUGF(2, (CE_CONT, "FBIOGPIXRECT issued by user\n"));
			break;
		}

		DEBUGF(2, (CE_CONT, "FBIOGPIXRECT\n"));

		/*
		 * protect setting this up - we don't want to copy the wrong
		 * result back to the other user
		 */
		mutex_enter(&softc->softc_lock);

		result.fbpr_pixrect = &softc->pr;

		/*
		 * Initialize pixrect and private data.
		 *
		 * Note that we patch in the 'mem' ops
		 * here "by hand" rather than statically
		 * because of modstubs - in future we should
		 * do a lookup on the devinfo node of the 'win'
		 * driver who can export mem_ops as a property..
		 */
		cg3_pr_ops.pro_rop = mem_ops.pro_rop;
		cg3_pr_ops.pro_putattributes = mem_ops.pro_putattributes;
		softc->pr.pr_ops = &cg3_pr_ops;

		/*
		 * pr_size set in attach
		 */
		softc->pr.pr_depth = 8;
		softc->pr.pr_data = (caddr_t)&softc->prd;

		/*
		 * md_linebytes, md_image set in attach
		 * md_offset already zero
		 */
		softc->prd.mpr.md_primary = (short) instance;
		softc->prd.mpr.md_flags = MP_DISPLAY | MP_PLANEMASK;
		softc->prd.planes = 255;

		/*
		 * enable video
		 */
		mfb_set_video(softc->reg, FBVIDEO_ON);

		if (COPY(copyoutfun, &result, arg, sizeof (result)) != 0)
			error = EFAULT;
		mutex_exit(&softc->softc_lock);
	}
	break;

#endif /* ifndef NO_SUNVIEW */

	case FBIOSVIDEO: {
		auto int video;

		DEBUGF(2, (CE_CONT, "FBIOSVIDEO\n"));
		if (COPY(copyinfun, arg, &video, sizeof (int)) != 0)
			error = EFAULT;
		else {
			mutex_enter(&softc->softc_lock);
			mfb_set_video(softc->reg, video & FBVIDEO_ON);
			mutex_exit(&softc->softc_lock);
		}
	}	break;

	case FBIOGVIDEO: {
		auto int video;

		DEBUGF(2, (CE_CONT, "FBIOGVIDEO\n"));
		mutex_enter(&softc->softc_lock);
		video = mfb_get_video(softc->reg) ? FBVIDEO_ON : FBVIDEO_OFF;
		mutex_exit(&softc->softc_lock);
		if (COPY(copyoutfun, &video, arg, sizeof (int)) != 0)
			error = EFAULT;
	}	break;

	default:
		error = ENOTTY;
		break;
	} /* switch (cmd) */

	return (error);
}


static u_int
cg3_intr(register caddr_t int_handler_arg)
{
	register struct cg3_softc *softc = (struct cg3_softc *)int_handler_arg;

	if (!mfb_int_pending(softc->reg)) {
		DEBUGF(6, (CE_NOTE, "cg3_intr%d: but none pending\n",
		    ddi_get_instance(softc->devi)));
		cg3_int_disable(softc);
		return (DDI_INTR_UNCLAIMED);
		/*NOTREACHED*/
	}

	cg3_int_disable(softc);

	/*
	 * now that we have the interrupts off it's safe to lock out
	 * the ioctl half of the color map update.  We don't want
	 * anyone changing our input as we copy it out to the
	 * registers.
	 */
	mutex_enter(&softc->softc_lock);

	DEBUGF(7, (CE_CONT, "cg3_intr%d\n", ddi_get_instance(softc->devi)));

	if (cg3_update_pending(softc)) {
		register struct mfb_cmap *cmap = &softc->reg->cmap;
		register LOOP_T		index = softc->cmap_index;
		register LOOP_T		count = softc->cmap_count;
		register u_long		*in, *out;

		in = &softc->cmap_image.cmap_long[0];
		out = (u_long *)&cmap->cmap;

		/*
		 * count multiples of 4 RGB entries
		 */
		count = (count + (index & 3) + 3) >> 2;

		/*
		 * round index to 4 entry boundary
		 */
		index &= ~3;

		cmap->addr = (u_char)index;
		PTR_INCR(u_long *, in, index * 3);

		/*
		 * copy 12 bytes (4 RGB entries)
		 * per loop iteration
		 */
		PR_LOOPV(count,
			*out = in[0];
			*out = in[1];
			*out = in[2];
			in += 3);

		softc->cmap_count = 0;
	}

	mutex_exit(&softc->softc_lock);
	return (DDI_INTR_CLAIMED);
}


/*
 * Initialize a colormap: background = white, all others = black
 */
static void
cg3_reset_cmap(register u_char *cmap, u_int entries)
{
	(void) bzero((char *)cmap, entries * 3);
	cmap[0] = cmap[1] = cmap[2] = 255;
}


/*
 * Copy colormap entries between red, green, or blue array and
 * interspersed rgb array.
 *
 * count > 0 : copy count bytes from buf to rgb
 * count < 0 : copy -count bytes from rgb to buf
 */
static void
cg3_cmap_bcopy(register u_char *bufp, register u_char *rgb, u_int count)
{
	register LOOP_T rcount = count;

	if (--rcount >= 0)
		PR_LOOPVP(rcount,
			*rgb = *bufp++;
			rgb += 3);
	else {
		rcount = -rcount - 2;
		PR_LOOPVP(rcount,
			*bufp++ = *rgb;
			rgb += 3);
	}
}

#ifdef	NO_HWINIT
/*
 * 76Hz sense codes for CG3 FB 501-1718 (prom 1.4)
 * - these really belong in memfb.h, but someone
 *   needs to sort out the namespace there..
 */
#define	MFB_SR_1152_900_76Hz_A	0x40
#define	MFB_SR_1152_900_76Hz_B	0x60

/*
 * tables to initialize the various bits of hardware with
 */

static u_char cg3_mfbvals_type0[] = {	/* 1152 x 900, 66 Hz */
	0x14, 0xbb,	0x15, 0x2b,	0x16, 0x04,	0x17, 0x14,
	0x18, 0xae,	0x19, 0x03,	0x1a, 0xa8,	0x1b, 0x24,
	0x1c, 0x01,	0x1d, 0x05,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x20,
	0
};

static u_char cg3_mfbvals_type1[] = {	/* 1152 x 900, 76 Hz */
	0x14, 0xb7,	0x15, 0x27,	0x16, 0x03,	0x17, 0x0f,
	0x18, 0xae,	0x19, 0x03,	0x1a, 0xae,	0x1b, 0x2a,
	0x1c, 0x01,	0x1d, 0x09,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x24,
	0
};

static u_char cg3_mfbvals_type2[] = {	/* 640 x 480, ??Hz */
	0x14, 0x70,	0x15, 0x20,	0x16, 0x08,	0x17, 0x10,
	0x18, 0x06,	0x19, 0x02,	0x1a, 0x31,	0x1b, 0x51,
	0x1c, 0x06,	0x1d, 0x0c,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x22,
	0
};

static u_char *cg3_mfbvals[] = {
	cg3_mfbvals_type0, cg3_mfbvals_type1, cg3_mfbvals_type2
};

static u_char cg3_dacvals[] = {
	4, 0xff,	5, 0x00,	6, 0x70,	7, 0x00,
	0
};

/*
 * Do what the PROM does for the times when the PROM doesn't
 */
static int
cg3_pseudoPROM(register dev_info_t *devi)
{
	auto struct mfb_reg	*mfb;
	static int		w, h;
	register int		mon_type, rval = 0;
	auto char		status;

	DEBUGF(1, (CE_CONT, "cg3_pseudoPROM%d\n", ddi_get_instance(devi)));

	/*
	 * Map in the device registers
	 */
	if (ddi_map_regs(devi, (u_int)0, (caddr_t *)&mfb, MFB_OFF_REG,
	    (off_t)sizeof (struct mfb_reg)) != DDI_SUCCESS) {
		return (0);
		/*NOTREACHED*/
	}

	/*
	 * Is there anything there?
	 */
	if (ddi_peekc(devi, (char *)&mfb->status, &status) == DDI_FAILURE) {
		goto failed;
		/*NOTREACHED*/
	}

	/*
	 * Now try and intuit (guess) what "it" is
	 */
	switch (((int)status) & MFB_SR_ID_MASK) {
	case MFB_SR_ID_COLOR:
		mon_type = ((int)status) & MFB_SR_RES_MASK;
		if (mon_type == MFB_SR_1152_900_76Hz_A ||
		    mon_type == MFB_SR_1152_900_76Hz_B)
			cg3_type = 1;
		break;

	default:
		cmn_err(CE_WARN,
		    "cg3_pseudoPROM%d: can't initialize type 0x%x",
		    ddi_get_instance(devi), status);
		goto failed;
		/*NOTREACHED*/
	}

	/*
	 * cg3_type is a global, and so might be externally
	 * patched to possibly stupid values, so we check it
	 * here .. sigh .. this is all pretty gross really ..
	 *
	 * XXX	Note that this isn't going to work in the event
	 *	you have two broken-but-different devices.
	 *	A (probably) better solution is to put the correct
	 *	property values into an hwconf file.
	 */
	switch (cg3_type) {
	case 2:
		w = 640;
		h = 480;
		break;

	case 0:
	case 1:
		w = 1152;
		h = 900;
		break;

	default:
		cmn_err(CE_WARN, "cg3_pseudoPROM%d: can't init unknown type %d",
		    ddi_get_instance(devi), cg3_type);
		goto failed;
		/*NOTREACHED*/
	}

	if (cg3_hwinit) {
		register u_char	*p;

		/*
		 * Initialize the video chip
		 */
		for (p = cg3_mfbvals[cg3_type]; *p; p += 2)
			((u_char *)mfb)[p[0]] = p[1];

		/*
		 * Initialize the DAC
		 */
		for (p = cg3_dacvals; *p; p += 2) {
			mfb->cmap.addr = p[0];
			mfb->cmap.ctrl = p[1];
		}
	}

	/*
	 * Create the basic properties that the PROM would've created.
	 *
	 * XXX	Do this with an hwconf file?
	 */
	(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
	    "width", (caddr_t)&w, sizeof (int));
	(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
	    "height", (caddr_t)&h, sizeof (int));

	DEBUGF(1, (CE_CONT, "cg3_pseudoPROM%d: type %d - %d x %d\n",
	    ddi_get_instance(devi), cg3_type, w, h));

succeeded:
	rval = 1;
	/*FALLTHRU*/
failed:
	ddi_unmap_regs(devi, 0, (caddr_t *)&mfb, MFB_OFF_REG,
	    (off_t)sizeof (struct mfb_reg));
	return (rval);
}
#endif /* NO_HWINIT */
