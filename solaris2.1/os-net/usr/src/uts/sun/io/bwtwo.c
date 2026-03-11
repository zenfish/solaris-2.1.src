/*
 * Copyright 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)bwtwo.c	1.27	92/10/02 SMI"

/*
 * Generic monochrome frame buffer driver
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/cred.h>
#include <sys/errno.h>
#include <sys/cmn_err.h>
#include <sys/open.h>
#include <sys/file.h>
#include <sys/kmem.h>
#include <sys/t_lock.h>
#include <sys/stat.h>

#include <sys/fbio.h>
#include <sys/bw2reg.h>
#include <sys/memfb.h>

#include <sys/pixrect.h>
#include <sys/pr_impl_util.h>
#include <sys/memvar.h>

#include <sys/p4reg.h>

#include <sys/cpu.h>

#include <sys/conf.h>
#include <sys/modctl.h>

#include <sys/ddi.h>
#include <sys/sunddi.h>

/* configuration options */

#ifndef NWIN
#define	NWIN	1		/* Without this there's no SunView or OW */
#endif /* NWIN */

#define	NO_HWINIT		/* support for broken PROMs */

#ifndef BW2DEBUG
#define	BW2DEBUG	0
#endif /* BW2DEBUG */

#ifdef NO_HWINIT
static int bw2_hwinit = 1;	/* must be non-zero to enable hw init */
#endif /* NO_HWINIT */

#if BW2DEBUG > 0
static int bw2_debug = BW2DEBUG;
#define	DEBUGF(level, args)	_STMT(if (bw2_debug >= (level)) \
					cmn_err args; /* space */)
#else /* BW2DEBUG > 0 */
#define	DEBUGF(level, args)	/* nothing */
#endif /* BW2DEBUG > 0 */

static int bw2_open(dev_t *, int, int, cred_t *);
static int bw2_close(dev_t, int, int, cred_t *);
static int bw2_ioctl(dev_t, int, int, int, cred_t *, int *);
static int bw2_mmap(dev_t, off_t, int);

static u_int bw2_intr(caddr_t);

static struct cb_ops bw2_cb_ops = {
	bw2_open,
	bw2_close,
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	bw2_ioctl,
	nodev,			/* devmap */
	bw2_mmap,
	nodev,			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,
	0,			/* streamtab  */
	D_NEW | D_MP		/* Driver compatibility flag */
};

static int bw2_getinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result);
static int bw2_identify(dev_info_t *);
static int bw2_probe(dev_info_t *);
static int bw2_attach(dev_info_t *, ddi_attach_cmd_t);
static int bw2_detach(dev_info_t *, ddi_detach_cmd_t);
static int bw2_reset(dev_info_t *, ddi_reset_cmd_t);

static struct dev_ops bwtwo_ops = {
	DEVO_REV,
	0,			/* refcnt  */
	bw2_getinfo,
	bw2_identify,
	bw2_probe,
	bw2_attach,
	bw2_detach,
	bw2_reset,
	&bw2_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* no bus operations */
};

/*
 * Per-instance data
 */
struct bw2_softc {
	kmutex_t	reg_mutex;	/* mutex for .. */
	void 		*reg;		/* video device registers */

	off_t		reg_offset;	/* offset to get to registers */
	off_t		reg_size;	/* sizeof registers */

#if NWIN > 0
	kmutex_t	pixrect_mutex;	/* mutex for .. */
	Pixrect		pr;		/* kernel pixrect */
	struct mpr_data prd;		/* pixrect private data */
#define	_w		pr.pr_size.x
#define	_h		pr.pr_size.y
#else NWIN > 0
	short		_w, _h;		/* resolution */
#endif NWIN > 0

	caddr_t		fb;		/* base vaddr of framebuffer */
	off_t		fb_offset;	/* offset to get to framebuffer */
	off_t		fb_size;	/* total size of frame buffer */
	int		linebytes;	/* bytes per line */
	int		bw2_type;	/* type of framebuffer */
	u_char		mapped_by_prom;	/* if true, fb mapped by prom */
	u_char		bw2_vstate;	/* original state of the video */

	ddi_iblock_cookie_t	iblkc;	/* for blocking bw2 intrs */
	dev_info_t	*devi;		/* for dev-to-devi conversion */
};

static void *bw2_state;		/* opaque handle where all the state hangs */

#define	getsoftc(minor)	\
	((struct bw2_softc *)ddi_get_soft_state(bw2_state, (minor)))

/*
 * Private support routines
 */

static int bw2_sid_probe(struct bw2_softc *softc);
static int bw2_nsid_probe(struct bw2_softc *softc);
static void bw2_set_video(struct bw2_softc *softc, u_int on, u_int intrclr);
static u_int bw2_get_video(struct bw2_softc *softc);
static u_int bw2_intr(caddr_t i_handler_arg);

/*
 * Probe the P4 bus to see what's out there..
 */
static int p4probe(dev_info_t *, caddr_t, int *, int *);

#ifndef DDI_COMPLIANT
/*
 * These routines only make sense in a sun4 world, and
 * so may not be available on all architectures.
 */
extern void setintrenable(int on), setvideoenable(int on);
extern int getvideoenable(void);

#pragma weak	setintrenable
#pragma weak	setvideoenable
#pragma weak	getvideoenable

#endif /* !DDI_COMPLIANT */

/*
 * nonSID configuration information
 */

#define	nonSID_BW2_PAGESIZE	(8192)
#define	nonSID_BW2_PROBESIZE	((256 * 1024) + nonSID_BW2_PAGESIZE)

#undef nonSID_BW2_PROBESIZE
#undef nonSID_BW2_PAGESIZE



extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module.  This one is a driver */
	"bwtwo framebuffer v1.1",
	&bwtwo_ops	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

static int
_init(void)
{
	register int e;

	DEBUGF(1, (CE_CONT, "bw2: compiled %s, %s\n", __TIME__, __DATE__));

	if ((e = ddi_soft_state_init(&bw2_state,
	    sizeof (struct bw2_softc), 1)) != 0) {
		return (e);
	}

	if ((e = mod_install(&modlinkage)) != 0) {
		ddi_soft_state_fini(&bw2_state);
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
	ddi_soft_state_fini(&bw2_state);
	return (0);
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int
bw2_identify(dev_info_t *devi)
{
	DEBUGF(10, (CE_CONT, "bw2_identify: %s\n", ddi_get_name(devi)));

	if (strcmp(ddi_get_name(devi), "bwtwo") == 0 ||
	    strcmp(ddi_get_name(devi), "SUNW,bwtwo") == 0) {
		DEBUGF(1, (CE_CONT, "bw2_identify: identified\n"));
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

/*
 * In this generic driver, the probe routine is
 * used as the great leveller between SID and nonSID
 * devices.  Hence it's a bit complex.
 */
static int
bw2_probe(dev_info_t *devi)
{
	register int instance, error;
	register struct bw2_softc *softc;

	DEBUGF(1, (CE_CONT, "bw2_probe%d\n", ddi_get_instance(devi)));

	instance = ddi_get_instance(devi);

	/*
	 * Allocate a soft state structure for this instance
	 * and set up some handy backward links
	 */
	if (ddi_soft_state_zalloc(bw2_state, instance) != DDI_SUCCESS) {
		return (DDI_PROBE_FAILURE);
		/*NOTREACHED*/
	}
	softc = getsoftc(instance);
	softc->devi = devi;
	ddi_set_driver_private(devi, (caddr_t)softc);

	/*
	 * Now prove the pudding (it's in the eating)
	 */
	if (ddi_dev_is_sid(devi) == DDI_SUCCESS)
		error = bw2_sid_probe(softc);
	else
		error = bw2_nsid_probe(softc);

	if (error == DDI_PROBE_FAILURE)
		ddi_soft_state_free(bw2_state, instance);

	return (error);
}

/*
 * The types of framebuffer we deal with
 */
#define	BW2_MFB			0	/* any self-identifying bwtwo */
#define	BW2_NONSID		4
#define	BW2_P4_ID_BW		(1 | BW2_NONSID)
#define	BW2_P4_ID_COLOR8P1	(2 | BW2_NONSID)

#ifdef NO_HWINIT
/*
 * Tables to initialize the various mfb bwtwo's.
 * Why doesn't the idPROM have this crap in it?
 */

static u_char bw2_mv_1600_1280_ecl[] = {	/* high-res ECL */
	0x14, 0x8b,	0x15, 0x28,	0x16, 0x03,	0x17, 0x13,
	0x18, 0x7b,	0x19, 0x05,	0x1a, 0x34,	0x1b, 0x2e,
	0x1c, 0x00,	0x1d, 0x0a,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x21,
	0
};

static u_char bw2_mv_1152_900_ecl[] = {		/* low-res ECL */
	0x14, 0x65,	0x15, 0x1e,	0x16, 0x04,	0x17, 0x0c,
	0x18, 0x5e,	0x19, 0x03,	0x1a, 0xa7,	0x1b, 0x23,
	0x1c, 0x00,	0x1d, 0x08,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x20,
	0
	/* Note - at 0x1a: increase 0xa7 for > 900 lines */
};

static u_char bw2_mv_1152_900_analog[] = {	/* low-res analog */
	0x14, 0xbb,	0x15, 0x2b,	0x16, 0x03,	0x17, 0x13,
	0x18, 0xb0,	0x19, 0x03,	0x1a, 0xa6,	0x1b, 0x22,
	0x1c, 0x01,	0x1d, 0x05,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x20,
	0
};

/*
 * New sense codes that almost certainly belong someplace else..
 */
#define	MFB_SR_1152_900_76HZ_A	0x40	/* 76Hz monitor sense codes */
#define	MFB_SR_1152_900_76HZ_B	0x60
#define	MFB_SR_ID_MSYNC		0x04	/* SR id of 501-1561 bwtwo */

static u_char bw2_mv_501_1561_66Hz[] = {	/* 501-1561 (prom 1.5) 66Hz */
	0x14, 0xbb,	0x15, 0x2b,	0x16, 0x04,	0x17, 0x14,
	0x18, 0xae,	0x19, 0x03,	0x1a, 0xa8,	0x1b, 0x24,
	0x1c, 0x01,	0x1d, 0x05,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x20,
	0
};

static u_char bw2_mv_501_1561_76Hz[] = {	/* 501-1561 (prom 1.5) 76Hz */
	0x14, 0xb7,	0x15, 0x27,	0x16, 0x03,	0x17, 0x0f,
	0x18, 0xae,	0x19, 0x03,	0x1a, 0xae,	0x1b, 0x2a,
	0x1c, 0x01,	0x1d, 0x09,	0x1e, 0xff,	0x1f, 0x01,
	0x10, 0x24,
	0
};
#endif /* NO_HWINIT */

static int
bw2_sid_probe(register struct bw2_softc *softc)
{
	auto int proplen;
	auto struct mfb_reg *mfb_reg;
	register dev_info_t *devi = softc->devi;

	/*
	 * Map in the device registers
	 */
	softc->reg_size = (off_t)sizeof (struct mfb_reg);
	softc->reg_offset = (off_t)MFB_OFF_REG;

	if (ddi_map_regs(devi, 0, (caddr_t *)&mfb_reg,
	    softc->reg_offset, softc->reg_size) != DDI_SUCCESS) {
		return (DDI_PROBE_FAILURE);
		/*NOTREACHED*/
	}

	DEBUGF(1, (CE_CONT, "bw2_sid_probe%d: mfb_reg 0x%x\n",
	    ddi_get_instance(devi), (u_int)mfb_reg));

	/*
	 * Some PROMs don't initialize the hardware on non-console
	 * framebuffers - this can be deduced by a missing width property..
	 * Ick.
	 */
	if (ddi_getproplen(DDI_DEV_T_ANY, devi, DDI_PROP_DONTPASS, "width",
	    &proplen) != DDI_PROP_SUCCESS || proplen != sizeof (int)) {
#ifdef NO_HWINIT
		auto int w = 1152, h = 900;
		auto char status;
		register int mon_type;
		register u_char *init;

		if (ddi_peekc(devi, (char *)&mfb_reg->status, &status)
		    == DDI_FAILURE) {
			goto failed;
			/*NOTREACHED*/
		}
		mon_type = (int)status & MFB_SR_RES_MASK;

		/*
		 * Now try and intuit what it is
		 */
		switch ((int)status & MFB_SR_ID_MASK) {
		case MFB_SR_ID_MONO_ECL:
			if (mon_type == MFB_SR_1600_1280) {
				w = 1600;
				h = 1280;
				init = bw2_mv_1600_1280_ecl;
			} else
				init = bw2_mv_1152_900_ecl;
			break;

		case MFB_SR_ID_MONO:
			init = bw2_mv_1152_900_analog;
			break;

		case MFB_SR_ID_MSYNC:
			if (mon_type == MFB_SR_1152_900_76HZ_A ||
			    mon_type == MFB_SR_1152_900_76HZ_B)
				init = bw2_mv_501_1561_76Hz;
			else
				init = bw2_mv_501_1561_66Hz;
			break;

		default:
			cmn_err(CE_WARN, "%s%d: can't identify type 0x%x",
			    ddi_get_name(devi), ddi_get_instance(devi),
			    (int)status);
			goto failed;
		}

		if (bw2_hwinit) {
			/*
			 * Initialize video chip
			 */
			for (0; *init; init += 2)
				((u_char *)mfb_reg)[init[0]] = init[1];
		}

		/*
		 * Create the basic properties the PROM would've created
		 */
		(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
		    "width", (caddr_t)&w, sizeof (int));
		(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
		    "height", (caddr_t)&h, sizeof (int));

		/* FALLTHRU */
#else /* NO_HWINIT */
		return (DDI_PROBE_FAILED);
#endif /* NO_HWINIT */
	}

	softc->reg = (void *)mfb_reg;
	softc->fb_offset = MFB_OFF_FB;
	softc->bw2_type = BW2_MFB;

	return (DDI_PROBE_DONTCARE);

failed:
	ddi_unmap_regs(devi, (u_int)0,
	    (caddr_t *)&mfb_reg, softc->reg_offset, softc->reg_size);
	return (DDI_PROBE_FAILURE);
}

static int
bw2_nsid_probe(register struct bw2_softc *softc)
{
	auto int p4type, w, h;
	auto caddr_t reg;
	register dev_info_t *devi = softc->devi;

	/*
	 * Map in the place where the registers might be..
	 */
	softc->reg_size = (off_t)sizeof (u_long);
	softc->reg_offset = (off_t)0;

	if (ddi_map_regs(devi, (u_int)0, (caddr_t *)&reg,
	    softc->reg_offset, softc->reg_size) == DDI_FAILURE) {
		return (DDI_PROBE_FAILURE);
		/*NOTREACHED*/
	}

	DEBUGF(1, (CE_CONT, "bw2_nsid_probe%d: reg 0x%x\n",
	    ddi_get_instance(devi), reg));

	if (ddi_peeks(devi, (short *)reg, (short *)0) != DDI_SUCCESS) {
		goto failed;
		/*NOTREACHED*/
	}

	/*
	 * If this is a P4 framebuffer, use the P4 type-code.
	 * Otherwise, we rely on hwconf() to have created some
	 * nice properties for us..
	 */
	switch (p4type = p4probe(devi, reg, &w, &h)) {
	case P4_ID_BW:
		softc->bw2_type = BW2_P4_ID_BW;
		softc->fb_offset = P4_BW_OFF;
		break;

	case P4_ID_COLOR8P1:
		softc->bw2_type = BW2_P4_ID_COLOR8P1;
		softc->fb_offset = P4_COLOR_OFF_OVERLAY;
		break;

	case -1:
		softc->bw2_type = BW2_NONSID;
		softc->fb_offset = 0;
		w = ddi_getprop(DDI_DEV_T_ANY, devi, 0,
		    "screen-#xpixels", 1152);
		h = ddi_getprop(DDI_DEV_T_ANY, devi, 0,
		    "screen-#ypixels", 900);
		break;

	default:
		DEBUGF(1, (CE_CONT, "%s%d: unrecognised type 0x%x\n",
		    ddi_get_name(devi), ddi_get_instance(devi), p4type));
		goto failed;
		/*NOTREACHED*/
	}

	(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
	    "width", (caddr_t)&w, sizeof (int));
	(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
	    "height", (caddr_t)&h, sizeof (int));

	/*
	 * The non-P4 framebuffer is just memory plus a yucky enable register
	 * (hostage to history, sigh) - we map it in later - but other
	 * devices have a separate "register" area which we'll be using.
	 */
	if (softc->bw2_type == BW2_NONSID) {
		ddi_unmap_regs(devi, (u_int)0,
		    &reg, softc->reg_offset, softc->reg_size);
	} else
		softc->reg = reg;

	return (DDI_PROBE_SUCCESS);
	/*NOTREACHED*/

failed:
	ddi_unmap_regs(devi, (u_int)0,
	    &reg, softc->reg_offset, softc->reg_size);
	return (DDI_PROBE_FAILURE);
}

static int
bw2_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	register int instance = ddi_get_instance(devi);
	register struct bw2_softc *softc = getsoftc(instance);
	register int w, h, linebytes;
	char name[16];

	DEBUGF(1, (CE_CONT, "bw2_attach%d cmd 0x%xn", instance, cmd));

	switch (cmd) {

	case DDI_ATTACH:

		/*
		 * Get the framebuffer dimensions, and compute mapped size
		 */
		softc->_w = w = ddi_getprop(DDI_DEV_T_ANY, devi,
		    DDI_PROP_DONTPASS, "width", 1152);
		softc->_h = h = ddi_getprop(DDI_DEV_T_ANY, devi,
		    DDI_PROP_DONTPASS, "height", 900);
		softc->linebytes = ddi_getprop(DDI_DEV_T_ANY, devi,
		    DDI_PROP_DONTPASS, "linebytes", mpr_linebytes(w, 1));
		softc->fb_size = (off_t)ddi_ptob(devi,
		    ddi_btopr(devi, softc->linebytes * h));

		/*
		 * If this instance of the device is being used as the
		 * console, then the framebuffer may already be mapped in.
		 */
		if ((softc->fb = (caddr_t)ddi_getprop(DDI_DEV_T_ANY, devi,
		    DDI_PROP_DONTPASS, "address", 0)) != (caddr_t)0) {
			softc->mapped_by_prom = 1;
			DEBUGF(2, (CE_CONT,
			    "bw2_attach%d mapped by PROM\n", instance));
		}

		/*
		 * This bit of code goes away eventually pending new
		 * mapping routines such that we can work out the
		 * right thing to return to the calling segment driver
		 * without explicitly mapping the framebuffer into the
		 * kernel address space .. until then, we explicitly map
		 * in the entire framebuffer here.
		 */
		if (!softc->mapped_by_prom) {
			if (ddi_map_regs(devi, (u_int)0,
			    (caddr_t *)&softc->fb, softc->fb_offset,
			    softc->fb_size) != DDI_SUCCESS) {
				goto failed;
				/*NOTREACHED*/
			}
		}

		DEBUGF(1, (CE_CONT, "bw2_attach%d fb 0x%x kpfnum 0x%x\n",
		    instance, (u_int)softc->fb,
		    kvtoppid((caddr_t)softc->fb)));

		/*
		 * Register the interrupt handler, if any.
		 */
		if (softc->bw2_type != BW2_MFB)
			ddi_add_intr(devi, (u_int)0, &softc->iblkc,
			    (ddi_idevice_cookie_t *)0, bw2_intr,
			    (caddr_t)softc);
		/*
		 * Create and initialize some mutexen.
		 * XXX	This is really overdone ..
		 */
		mutex_init(&softc->reg_mutex,
		    "bw2 reg", MUTEX_DRIVER, softc->iblkc);
		mutex_init(&softc->pixrect_mutex,
		    "bw2 pixrect", MUTEX_DRIVER, softc->iblkc);

		softc->bw2_vstate = bw2_get_video(softc);
		bw2_set_video(softc, FBVIDEO_ON, 1);

		sprintf(name, "bwtwo%d", instance);
		if (ddi_create_minor_node(devi, name, S_IFCHR,
		    instance, DDI_NT_DISPLAY, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(devi, NULL);
			goto failed;
		}

		ddi_report_dev(devi);
		cmn_err(CE_CONT, "!%s%d: resolution %d x %d\n",
		    ddi_get_name(devi), instance, w, h);

		return (DDI_SUCCESS);
		/*NOTREACHED*/

failed:
		if (!softc->mapped_by_prom && softc->fb != NULL)
			ddi_unmap_regs(devi, (u_int)0,
			    &softc->fb, softc->fb_offset, softc->fb_size);

		if (softc->reg != NULL)
			ddi_unmap_regs(devi, (u_int)0, (caddr_t *)&softc->reg,
			    softc->reg_offset, softc->reg_size);

		(void) ddi_soft_state_free(bw2_state, instance);

		return (DDI_FAILURE);

	default:
		/*
		 * Other values of 'cmd' are reserved and may be
		 * extended in future releases.  So we check to see
		 * that we're only responding for the case we've
		 * implemented here.
		 */
		return (DDI_FAILURE);
	}
}

/*
 * Here's what detach and reset are supposed to do.  If you leave them
 * as 'nodev' in your devops structure, all that will happen is that
 * your driver will refuse to unload.
 *
 * DON'T PANIC
 *
 * Now, assuming you want it to unload..
 *
 * The detach(9E) routine of a driver can be seen as the logical inverse
 * of the attach(9E) routine.  In other words it releases the resources
 * managed by a particular devinfo node to the system and quiesces
 * the hardware associated with that node.
 *
 * Once the detach(9E) routine has run successfully, the device should
 * be entirely quiescent, and, if there are no devinfo nodes left for
 * the driver to manage, the driver can be unloaded.
 *
 * detach(9E) is invoked by the system on each devinfo node owned by the
 * driver as part of the mod_remove(9F) routine called by _fini(9E).  The
 * _fini(9E) routine holds locks such that the open(9E) routine can never
 * run simultaneously with the _fini(9E) routine.  The system framework
 * also guarantees that the driver will not be active (open, mmap-ed or
 * otherwise made active) when the driver's detach entry point is called.
 * Of course, the driver must manage it's own interrupt handlers and
 * callbacks, which still may be called, thus if there are non-cancellable
 * callbacks, the driver must refuse to detach.
 *
 * The values taken by the 'cmd' parameter may be extended, so the driver
 * must allow for future extensions by returning DDI_FAILURE, as below.
 */

static int
bw2_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	register int instance = ddi_get_instance(devi);
	register struct bw2_softc *softc = getsoftc(instance);

	DEBUGF(1, (CE_CONT, "bw2_detach%d cmd 0x%x\n", instance, cmd));

	switch (cmd) {

	case DDI_DETACH:
		/*
		 * Restore the state of the device to what it was before
		 * we attached it.
		 */
		bw2_set_video(softc, softc->bw2_vstate, 1);

		ddi_remove_intr(devi, 0, &softc->iblkc);
		ddi_remove_minor_node(devi, NULL);
		ddi_prop_remove_all(devi);

		if (!softc->mapped_by_prom && softc->fb != NULL)
			ddi_unmap_regs(devi, (u_int)0,
			    &softc->fb, softc->fb_offset, softc->fb_size);

		if (softc->reg != NULL)
			ddi_unmap_regs(devi, (u_int)0, (caddr_t *)&softc->reg,
			    softc->reg_offset, softc->reg_size);

		mutex_destroy(&softc->pixrect_mutex);
		mutex_destroy(&softc->reg_mutex);

		ddi_soft_state_free(bw2_state, instance);
		return (DDI_SUCCESS);

	default:
		return (DDI_FAILURE);
	}
}

/*
 * An implementation may choose to issue the reset(9E) routine with the
 * parameter DDI_RESET_FORCE at halt time to ensure all the system hardware
 * is correctly quiesced before returning control to the monitor.
 *
 * As above, the semantics of the reset(9E) routine may be extended
 * via additional 'cmd' values, so the routine should return DDI_FAILURE
 * for unrecognised commands.
 */
static int
bw2_reset(dev_info_t *devi, ddi_reset_cmd_t cmd)
{
	register int instance = ddi_get_instance(devi);
	register struct bw2_softc *softc = getsoftc(instance);

	DEBUGF(1, (CE_CONT, "bw2_reset%d cmd 0x%x\n", instance, cmd));

	switch (cmd) {

	case DDI_RESET_FORCE:
		/*
		 * Unconditionally restore the state of framebuffer video
		 * enable and disable interrupts. Called at high interrupt
		 * level, so we must not block.
		 *
		 * XXX	This needs a little more thought, since we don't
		 *	want to contend for the mutex that bw2_set_video()
		 *	holds.  We also may be halting at the same time that
		 *	another (dead) thread is in the process of detaching
		 *	us, so our softc may already be gone.
		 */
		if (softc)
			bw2_set_video(softc, softc->bw2_vstate, 1);
		return (DDI_SUCCESS);

	default:
		return (DDI_FAILURE);
	}
}

static int
bw2_getinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register int error = DDI_FAILURE;
	register struct bw2_softc *softc;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if ((softc = getsoftc(getminor((dev_t) arg))) != NULL) {
			*result = softc->devi;
			error = DDI_SUCCESS;
		} else
			*result = NULL;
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
bw2_open(dev_t *dev_p, int flag, int otyp, cred_t *cr)
{
	register int instance = getminor(*dev_p);
	register struct bw2_softc *softc;
	register int error = 0;

	DEBUGF(2, (CE_CONT, "bw2_open%d\n", instance));

	if (otyp != OTYP_CHR)
		error = EINVAL;
	else if ((softc = getsoftc(instance)) == NULL)
		error = ENXIO;
	return (error);
}


/*ARGSUSED*/
static int
bw2_close(dev_t dev, int flag, int otyp, struct cred *cred)
{
	register int instance = getminor(dev);
	register struct bw2_softc *softc;
	register int error = 0;

	DEBUGF(2, (CE_CONT, "bw2_close%d\n", instance));

	if (otyp != OTYP_CHR)
		error = EINVAL;
	else if ((softc = getsoftc(instance)) == NULL)
		error = ENXIO;
	else {
		/*
		 * Disable cursor compare.
		 */
		if (softc->bw2_type == BW2_MFB) {
			mutex_enter(&softc->reg_mutex);
			((struct mfb_reg *)softc->reg)->control &=
			    ~MFB_CR_CURSOR;
			mutex_exit(&softc->reg_mutex);
		}
	}

	return (error);
}


#define	COPY(f, s, d, c)	(f((caddr_t)(s), (caddr_t)(d), (u_int)(c)))

/*ARGSUSED*/
static int
bw2_ioctl(dev_t dev, int cmd, int arg, int mode, cred_t *cred_p, int *rval_p)
{
	register int instance = getminor(dev);
	register struct bw2_softc *softc = getsoftc(instance);
	register int error = 0;
#if NWIN > 0
	register int (*copyinfun)(), (*copyoutfun)();

	/*
	 * Framebuffers should expect to be called by
	 * the kernel if they intend to support SunView.
	 *
	 * XXX	Fix the yucky typecast when bcopy() is typed
	 *	correctly in <sys/ddi.h> (or use kcopy())
	 */
	if ((mode & FKIOCTL) == FKIOCTL)
		copyinfun = copyoutfun = (int (*)())bcopy;
	else {
		copyinfun  = copyin;
		copyoutfun = copyout;
	}
#else /* NWIN > 0 */

	if ((mode & FKIOCTL) == FKIOCTL) {
		return (ENOTTY);
		/*NOTREACHED*/
	}

#define	copyinfun	copyin
#define	copyoutfun	copyout
#endif /* NWIN > 0 */

	DEBUGF(2, (CE_CONT, "bw2_ioctl%d: 0x%x\n", instance, cmd));

	switch (cmd) {
	case FBIOGTYPE: {
		static const struct fbtype bw2_fb_readonly = {
		/*	type		h  w  depth cms size */
			FBTYPE_SUN2BW,  0, 0, 1,    2,  0
		};
		auto struct fbtype bw2_fb = bw2_fb_readonly;

		DEBUGF(2, (CE_CONT, "FBIOGTYPE\n"));

		bw2_fb.fb_height = softc->_h;
		bw2_fb.fb_width = softc->_w;
		bw2_fb.fb_size = softc->fb_size;
		if (COPY(copyoutfun, &bw2_fb, arg, sizeof (struct fbtype)) != 0)
			error = EFAULT;
	}	break;

#if NWIN > 0

	/*
	 * Need to understand the use of these ioctl's a little better.
	 * Are they really restricted to SunView?  Should we only allow
	 * ioctl's that emanate from the kernel to grab the pixrect?  If
	 * not, we'd better prevent users from issuing FBIOFPIXRECT's on
	 * the pixrect the kernel is frolicking in..
	 *
	 * An alternative view is to suggest that only ioctl's that
	 * emanate from the kernel should cause the pixrect to be mapped
	 * in appropriately.
	 */
	case FBIOGPIXRECT: {
		auto struct fbpixrect result;

		DEBUGF(2, (CE_CONT, "FBIOGPIXRECT\n"));

		mutex_enter(&softc->pixrect_mutex);

		result.fbpr_pixrect = &softc->pr;

		/*
		 * Initialize pixrect and private data
		 */
		softc->pr.pr_ops = &mem_ops;

		/*
		 * pr_size (_w & _h) set in attach
		 */
		softc->pr.pr_depth = 1;
		softc->pr.pr_data = (caddr_t) &softc->prd;

		/*
		 * XXX Still thinking about how to do this properly.
		 *
		 * Unlike 4.x, we don't actually map the framebuffer into
		 * the kernel address space until SunView actually asks
		 * us for it .. (see attach routine for contradiction)
		 */
		if (!softc->mapped_by_prom && softc->fb == NULL) {
			if (ddi_map_regs(softc->devi, 0, &softc->fb,
			    softc->fb_offset, softc->fb_size) != DDI_SUCCESS) {
				error = EINVAL;
				break;
				/*NOTREACHED*/
			}
		}
		softc->prd.md_image = (MPR_T *)softc->fb;
		softc->prd.md_linebytes = softc->linebytes;

		/*
		 * md_offset already zero
		 */
		softc->prd.md_primary = instance;
		softc->prd.md_flags = MP_DISPLAY;

		/*
		 * Enable video, and clear interrupt
		 */
		bw2_set_video(softc, FBVIDEO_ON, 1);

		if (COPY(copyoutfun, &result, arg, sizeof (result)) != 0)
			error = EFAULT;

		mutex_exit(&softc->pixrect_mutex);
	}	break;

#ifdef FBIOFPIXRECT
	case FBIOFPIXRECT:
		DEBUGF(2, (CE_CONT, "FBIOFPIXRECT\n"));
		mutex_enter(&softc->pixrect_mutex);
#ifdef notdef
		/*
		 * XXX As above, still thinking about this..
		 *
		 * SunView has finished with the pixrect, so remove
		 * the kernel mapping.
		 */
		if (!softc->mapped_by_prom && softc->fb != NULL)
			ddi_unmap_regs(devi, (u_int)0, &softc->fb,
			    softc->fb_offset, softc->fb_size);
#endif /* notdef */
		mutex_exit(&softc->pixrect_mutex);
		break;
#endif /* FBIOFPIXRECT */

#endif /* NWIN > 0 */

	case FBIOSVIDEO: {
		auto int on;

		DEBUGF(2, (CE_CONT, "FBIOSVIDEO\n"));
		if (COPY(copyinfun, arg, &on, sizeof (int)) != 0)
			error = EFAULT;
		else
			bw2_set_video(softc, on, 0);
	}	break;

	case FBIOGVIDEO: {
		auto int video;

		DEBUGF(2, (CE_CONT, "FBIOGVIDEO\n"));

		video = bw2_get_video(softc);
		if (COPY(copyoutfun, &video, arg, sizeof (int)) != 0)
			error = EFAULT;
	}	break;

	default:
		error = ENOTTY;
	}

	return (error);
}

/*
 * Note that we treat all the fields of the softc that we use
 * as read-only in this routine -> don't need to grab any mutexen.
 * This could easily change if FBIOFPIXRECT starts undoing kernel
 * mappings.  We'd be better off with a devmap routine.
 */
/*ARGSUSED*/
static int
bw2_mmap(dev_t dev, off_t off, int prot)
{
	register struct bw2_softc *softc = getsoftc(getminor(dev));
	register caddr_t kvaddr = (caddr_t)0;

	DEBUGF(off ? 9 : 1,
	    (CE_CONT, "bw2_mmap%d: 0x%x\n", getminor(dev), (u_int)off));

	if (softc->bw2_type == BW2_MFB && off == MFB_REG_MMAP_OFFSET) {
		/*
		 * Need ddi_get_cred() here because segdev doesn't
		 * pass the credentials of the faultee through to here.
		 */
		if (drv_priv(ddi_get_cred()) != EPERM)
			kvaddr = (caddr_t)softc->reg;
	} else if ((u_int) off < softc->fb_size)
		kvaddr = (caddr_t)softc->fb + off;

	if (kvaddr != 0) {
		DEBUGF(kvaddr != (caddr_t)softc->fb ? 9 : 2, (CE_CONT,
		    "bw2_mmap: pfnum 0x%x (kva 0x%x)\n", kvtoppid(kvaddr),
		    kvaddr));
		return ((int) kvtoppid(kvaddr));
	} else
		return (-1);
}

static u_int
bw2_intr(register caddr_t i_handler_arg)
{
	register struct bw2_softc *softc = (struct bw2_softc *)i_handler_arg;
	register int serviced = DDI_INTR_UNCLAIMED;

	DEBUGF(7, (CE_CONT, "bw2_intr%d\n", ddi_get_instance(softc->devi)));

	mutex_enter(&softc->reg_mutex);

	switch (softc->bw2_type) {
	/*
	 * do not claim the interrupt when there is a cg4 here!
	*/
	case BW2_P4_ID_BW: {
		volatile u_long *p4reg = softc->reg;

		if (*p4reg & P4_REG_INTCLR)
			*p4reg |= P4_REG_INTCLR;
		serviced = DDI_INTR_CLAIMED;
	}	break;

	case BW2_NONSID:
#ifndef DDI_COMPLIANT
		(void) setintrenable(0);
#endif /* !DDI_COMPLIANT */
		serviced = DDI_INTR_CLAIMED;
		break;

	default:
		/*
		 * The mfb version of bwtwo should never interrupt
		 * (We didn't register it's interrupt routine either)
		 */
		break;
	}

	mutex_exit(&softc->reg_mutex);

	return (serviced);
}

static u_int
bw2_get_video(register struct bw2_softc *softc)
{
	register u_int r = 0;

	mutex_enter(&softc->reg_mutex);

	switch (softc->bw2_type) {
	case BW2_MFB:
		r = mfb_get_video((struct mfb_reg *)softc->reg);
		break;

	case BW2_P4_ID_BW:
	case BW2_P4_ID_COLOR8P1:
		r = ((*(u_long *)softc->reg) & P4_REG_VIDEO);
		break;

	case BW2_NONSID: {
#ifndef DDI_COMPLIANT
		r = getvideoenable();
#endif /* !DDI_COMPLIANT */
		break;
	}

	default:
		break;
	}

	mutex_exit (&softc->reg_mutex);

	return (r ? FBVIDEO_ON : FBVIDEO_OFF);
}

static void
bw2_set_video(register struct bw2_softc *softc, u_int videoon, u_int intrclr)
{
	volatile u_long *p4reg;
	register u_long bitson = 0;

	videoon = ((videoon & FBVIDEO_ON) == FBVIDEO_ON) ? 1 : 0;

	mutex_enter(&softc->reg_mutex);

	switch (softc->bw2_type) {
	case BW2_MFB:
		mfb_set_video((struct mfb_reg *)softc->reg, videoon);
		break;

	case BW2_P4_ID_BW:
	case BW2_P4_ID_COLOR8P1:
		if (intrclr)
			bitson = P4_REG_INTCLR;
		if (videoon)
			bitson |= P4_REG_VIDEO;
		p4reg = (u_long *)softc->reg;
		*p4reg = *p4reg & ~(P4_REG_VIDEO | P4_REG_INTCLR) | bitson;
		break;

	case BW2_NONSID:
#ifndef DDI_COMPLIANT
		(void) setvideoenable(videoon);
		if (intrclr)
			(void) setintrenable(0);
#endif /* !DDI_COMPLIANT */
		break;

	default:
		break;
	}

	mutex_exit(&softc->reg_mutex);
}

/*
 * This routine probes the P4 bus and finds what sort of
 * framebuffer is out there..  This version supports all
 * sorts of types of framebuffer, though it only *needs* to
 * cope with mono framebuffers.
 */

#define	P4_ID_TYPE_MASK		0x7f000000
#define	P4_REG_RESET		0x01		/* should be in p4reg.h */

static int
p4probe(dev_info_t *devi, caddr_t addr, int *w, int *h)
{
	static int mono_size[P4_ID_RESCODES][2] = {
		1600, 1280,
		1152,  900,
		1024, 1024,
		1280, 1024,
		1440, 1440,
		640, 480
	};

	static int color_size[P4_ID_RESCODES][2] = {
		1600, 1280,
		1152, 900,
		1024, 1024,
		1280, 1024,
		1440, 1440,
		1152, 900	/* 24-bit */
	};

	register long *reg = (long *) addr;
	long id;
	int type;

	/*
	 * peek the P4 register, then try to modify the type code
	 */
	if (ddi_peekl(devi, reg, &id) != DDI_SUCCESS || ddi_pokel(devi, reg,
	    (long)((id &= ~P4_REG_RESET) ^ P4_ID_TYPE_MASK)) != DDI_SUCCESS) {
		return (-1);
	}

	/*
	 * if the "type code" changed, put the old value back and quit
	 */
	if ((*reg ^ id) & P4_ID_TYPE_MASK) {
		*reg = id;
		return (-1);
	}

	/*
	 * Except for cg8, the high nibble is the type and the low nibble
	 * is the resolution ..
	 */
	switch (type = (id = (u_long) id >> 24) & P4_ID_MASK) {
	case P4_ID_FASTCOLOR:
		*w = color_size[5][0];	/* cgsix is 0x60 */
		*h = color_size[5][1];
		return (id);

	case P4_ID_COLOR8P1:
		if ((id &= ~P4_ID_MASK) < P4_ID_RESCODES) {
			*w = color_size[id][0];
			*h = color_size[id][1];
		}
		if (id < 5)
			return (type);
		return (type + id);

	case P4_ID_BW:
		if ((id &= ~P4_ID_MASK) < P4_ID_RESCODES) {
			*w = mono_size[id][0];
			*h = mono_size[id][1];
		}
		return (type);

	default:
		return (-1);
	}
}
