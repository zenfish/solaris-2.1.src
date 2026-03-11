/*
 * Copyright (c) 1983-1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)consfb.c	5.29	92/07/14 SMI"	/* SunOS4.0 5.16 */

/*
 * Console frame buffer driver for Sun.  Indirect driver to the
 * console frame buffer device if the stdout device is a frame buffer.
 */

#include <sys/types.h>
#include <sys/errno.h>
#include <sys/conf.h>

#include <sys/stat.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/promif.h>

/* #define CONSFBDEBUG	0 */
#ifdef	CONSFBDEBUG
static	int consfbdebug = CONSFBDEBUG;
#endif	CONSFBDEBUG

static int consfbopen(dev_t *, int, int, cred_t *);

static struct cb_ops consfb_cb_ops = {
	consfbopen,		/* open */
	nodev,			/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	nodev,			/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev, 			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_NEW | D_MP		/* Driver compatibility flag */
};

static int consfb_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int consfb_identify(dev_info_t *devi);
static int consfb_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);
static int consfb_detach(dev_info_t *devi, ddi_detach_cmd_t cmd);

struct dev_ops consfb_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	consfb_info,		/* info */
	consfb_identify,	/* identify */
	nulldev,		/* probe */
	consfb_attach,		/* attach */
	consfb_detach,		/* detach */
	nodev,			/* reset */
	&consfb_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* bus operations */
};

static dev_info_t *consfb_dip;	/* private copy of devinfo pointer */

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/modctl.h>


extern nodev(), nulldev();
extern dseekneg_flag;
extern struct mod_ops mod_driverops;
extern struct dev_ops consfb_ops;
kmutex_t cflock;

/*
 * Module linkage information for the kernel.
 */

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module.  This one is a pseudo driver */
	"Console frame buffer driver 'consfb'",
	&consfb_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *)&modldrv,
	NULL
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
_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

static int
consfb_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "consfb") == 0)
		return (DDI_IDENTIFIED);
	return (DDI_NOT_IDENTIFIED);
}

/*ARGSUSED*/
static int
consfb_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	if (cmd == DDI_ATTACH)  {
		if (ddi_create_minor_node(devi, "consfb", S_IFCHR,
		    0, NULL, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(devi, NULL);
			return (DDI_FAILURE);
		}
		consfb_dip = devi;
		mutex_init(&cflock, "consfb lock", MUTEX_DEFAULT, NULL);
		return (DDI_SUCCESS);
	}
	return (DDI_FAILURE);
}

/*ARGSUSED*/
static int
consfb_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	if (cmd == DDI_DETACH)  {
		ddi_remove_minor_node(devi, NULL);
		mutex_destroy(&cflock);
		return (DDI_SUCCESS);
	}
	return (DDI_FAILURE);
}

/*ARGSUSED*/
static int
consfb_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (consfb_dip == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) consfb_dip;
			error = DDI_SUCCESS;
		}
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


/*
 * If we have a frame buffer device, then we can get the name of
 * its driver and its pathname from promif functions.
 *
 * So, when someone opens /dev/fb, redirect the device reference
 * to the "primary" frame buffer, loading the driver if needed.
 *
 */
/*ARGSUSED*/
static int
consfbopen(dev_t *dev_p, int flag, int otyp, cred_t *cr)
{
	char fbdevname[OBP_MAXDEVNAME];
	char *fbpathname;
	static dev_t fbdev;
	int error;

	mutex_enter(&cflock);

	/*
	 * XXX: the underlying driver is probably never released.
	 * XXX: This driver is probably never released, because
	 * XXX: spec_open does not do the right thing.
	 */

	if (fbdev != (dev_t)0)
		goto got_fbdev;

	/*
	 * If the stdout device is a framebuffer, get the device and pathname
	 * You might do this at attach time, but it would cause
	 * the underlying driver to get loaded at that time.
	 */

	if (prom_stdout_is_framebuffer() == 0)  {
		mutex_exit(&cflock);
		return (ENXIO);
	}

	*fbdevname = (char)0;
	(void) prom_stdout_devname(cputype, fbdevname);
	fbpathname = prom_stdoutpath(cputype);

#ifdef	CONSFBDEBUG
	if (consfbdebug)  {
		printf("Console frame buffer device: <%s>\n", fbdevname);
		printf("Console frame buffer pathname: <%s>\n",
			fbpathname ? fbpathname : "NONE");
	}
#endif	CONSFBDEBUG

	if ((fbpathname == 0) || (*fbdevname == (char)0))  {
		mutex_exit(&cflock);
		return (ENXIO);
	}

	fbdev = ddi_pathname_to_dev_t(fbpathname);
	if (fbdev == (dev_t)-1)  {
		fbdev = 0;
		mutex_exit(&cflock);
		return (ENXIO);
	}

got_fbdev:

	*dev_p = fbdev;

	if (ddi_hold_installed_driver(getmajor(fbdev)) == NULL) {
		mutex_exit(&cflock);
		return (ENXIO);
	}

	if ((error = dev_open(dev_p, flag, otyp, cr)) != 0)
		ddi_rele_driver(getmajor(fbdev));

	mutex_exit(&cflock);
	return (error);
}
