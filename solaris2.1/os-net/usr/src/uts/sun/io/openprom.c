/*
 * Copyright (c) 1989 - 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)openprom.c	1.8	92/07/14 SMI"	/* SVr4 */

/*
 * Ported from 4.1.1_PSRA: "@(#)openprom.c 1.19 91/02/19 SMI";
 *
 * Porting notes:
 *
 * OPROMU2P unsupported after SunOS 4.x.
 *
 * Due to the static data (current_id), the driver enforces a single open.
 */

/*
 * Openprom eeprom options/devinfo driver.
 */

#include <sys/types.h>
#include <sys/errno.h>
#include <sys/file.h>
#include <sys/cmn_err.h>
#include <sys/kmem.h>
#include <sys/promif.h>
#include <sys/openpromio.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/stat.h>
#include <sys/modctl.h>

static int options_id;
static int current_id;
static int already_open = 0;
static kmutex_t oprom_lock;

static int opromopen(dev_t *, int, int, cred_t *);
static int opromioctl(/* dev_t, int, int, int, cred_t *, int * */);
static int opromclose(dev_t, int, int, cred_t *);

static int opinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int opidentify(dev_info_t *);
static int opattach(dev_info_t *, ddi_attach_cmd_t cmd);
static int opdetach(dev_info_t *, ddi_detach_cmd_t cmd);

static struct cb_ops	openeepr_cb_ops = {

	opromopen,		/* open */
	opromclose,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	opromioctl,		/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* prop_op */
	0,			/* streamtab  */
	D_NEW			/* Driver compatibility flag */

};

static struct dev_ops	openeepr_ops = {

	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	opinfo,			/* info */
	opidentify,		/* identify */
	nulldev,		/* probe */
	opattach,		/* attach */
	opdetach,		/* detach */
	nodev,			/* reset */
	&openeepr_cb_ops,	/* driver operations */
	(struct bus_ops *)0	/* bus operations */

};

/*
 * This is the loadable module wrapper.
 */

extern struct mod_ops mod_driverops;

/*
 * Module linkage information for the kernel.
 */
static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module.  This one is a driver */
	"OPENPROM/NVRAM Driver",
	&openeepr_ops,	/* driver ops */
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
	return (mod_install(&modlinkage));
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int
_fini(void)
{
	return (mod_remove(&modlinkage));
}

static dev_info_t *opdip;

/* ARGSUSED */
static int
opinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register int error = DDI_FAILURE;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		*result = (void *)opdip;
		error = DDI_SUCCESS;
		break;
	case DDI_INFO_DEVT2INSTANCE:
		if (getminor((dev_t) arg) == 0) {
			/* only a single instance supported */
			*result = (void *)0;
			error = DDI_SUCCESS;
		}
		break;
	default:
		break;
	}

	return (error);
}

static int
opidentify(dev_info_t *dip)
{

	if (strcmp(ddi_get_name(dip), "openeepr") == 0) {
		return (DDI_IDENTIFIED);
	}
	return (DDI_NOT_IDENTIFIED);
}

static int
opattach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{

	switch (cmd) {

	case DDI_ATTACH:
		opdip = dip;

		if (ddi_create_minor_node(dip, "openprom", S_IFCHR,
		    0, NULL, NULL) == DDI_FAILURE)
			return (DDI_FAILURE);

		mutex_init(&oprom_lock, "Openprom driver lock",
			MUTEX_DRIVER, NULL);

		if (!prom_is_openprom())
			return (DDI_SUCCESS);

		/*
		 * Find options node, any unit, don't care about driver
		 */
		if ((dip = ddi_find_devinfo("options", -1, 0)) ==
		    (dev_info_t *)0)  {

			/*
			 * No options node?
			 */
			cmn_err(CE_WARN, "openeepr: Can't find options node!");
			cmn_err(CE_CONT,
			    "openeepr: Driver will not be functional.\n");
			return (DDI_FAILURE);
		}
		options_id = ddi_get_nodeid(dip);

		break;

	default:
		return (DDI_FAILURE);
	}

	return (DDI_SUCCESS);
}

static int
opdetach(dev_info_t *dip, ddi_detach_cmd_t cmd)
{
	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);

	mutex_destroy(&oprom_lock);

	ddi_remove_minor_node(dip, NULL);

	return (DDI_SUCCESS);
}

/*
 * Allow a single open, fail if options node not found at attach time.
 * To allow multiple opens, the static data would have to be dynamic.
 * This differs from the 4.1.1 version of the program.
 */
/*ARGSUSED*/
static int
opromopen(dev_t *dev, int flag, int otyp, cred_t *credp)
{
	if (getminor(*dev) != 0)
		return (EIO);

	mutex_enter(&oprom_lock);

	if (already_open != 0)	{	/* Currently busy... */
		mutex_exit(&oprom_lock);
		return (EAGAIN);
	} else
		already_open = 1;

	mutex_exit(&oprom_lock);

	return (0);
}

/*ARGSUSED*/
static int
opromclose(dev_t dev, int flag, int otype, cred_t *cred_p)
{
	mutex_enter(&oprom_lock);

	already_open = 0;

	mutex_exit(&oprom_lock);

	return (0);
}

/*ARGSUSED*/
static int
opromioctl(dev_t dev, int cmd, caddr_t arg, int mode,
    cred_t *credp, int *rvalp)
{
	register struct openpromio *opp;
	register int valsize;
	register char *valbuf;
	register int error = 0;
	u_int userbufsize;
	int node_id;

	switch (cmd) {
	case OPROMGETOPT:
	case OPROMNXTOPT:
		if ((mode & FREAD) == 0) {
			return (EPERM);
		}
		node_id = options_id;
		break;
	case OPROMSETOPT:
	case OPROMSETOPT2:
		if ((mode & FWRITE) == 0) {
			return (EPERM);
		}
		node_id = options_id;
		break;
	case OPROMNEXT:
	case OPROMCHILD:
	case OPROMGETPROP:
	case OPROMNXTPROP:
		if ((mode & FREAD) == 0) {
			return (EPERM);
		}
		node_id = current_id;
		break;

	case OPROMGETCONS:
	case OPROMGETFBNAME:
	case OPROMGETBOOTARGS:
		if ((mode & FREAD) == 0) {
			return (EPERM);
		}
		break;

	default:
		return (EINVAL);
	}

	if (copyin(arg, (caddr_t) &userbufsize, sizeof (u_int)) != 0)
		return (EFAULT);

	if (userbufsize == 0 || userbufsize > OPROMMAXPARAM)
		return (EINVAL);

	opp = (struct openpromio *) kmem_zalloc(
	    userbufsize + sizeof (u_int) + 1, KM_SLEEP);

	if (opp == 0)
		return (EAGAIN);

	if (copyin((caddr_t)(arg + sizeof (u_int)),
	    (caddr_t)opp->oprom_array, (size_t)userbufsize) != 0) {
		error = EFAULT;
		goto done;
	}

	switch (cmd) {
	case OPROMGETOPT:
	case OPROMGETPROP:
		if ((prom_is_openprom() == 0) ||
		    (node_id == (int)OBP_NONODE) ||
		    (node_id == (int)OBP_BADNODE)) {
			error = EINVAL;
			goto done;
		}
		valsize = prom_getproplen((dnode_t)node_id, opp->oprom_array);
		if (valsize > 0 && valsize <= userbufsize) {
			valbuf = (char *)kmem_zalloc(
				(unsigned)valsize, KM_SLEEP);
			(void) prom_getprop((dnode_t)node_id, opp->oprom_array,
			    valbuf);
			opp->oprom_size = valsize;
			bzero(opp->oprom_array, userbufsize);
			bcopy(valbuf, (caddr_t)opp->oprom_array,
			    (size_t) valsize);
			kmem_free((_VOID *)valbuf, (size_t)valsize);
		}
		if (copyout((caddr_t)opp, arg,
			    (size_t)(userbufsize+sizeof (u_int))) != 0)
			error = EFAULT;
		break;

	case OPROMSETOPT:
	case OPROMSETOPT2:

		if ((prom_is_openprom() == 0) ||
		    (options_id == (int)OBP_NONODE) ||
		    (options_id == (int)OBP_BADNODE))  {
			error = EINVAL;
			goto done;
		}
		/*
		 * The property name is the first string, value second
		 */
		valbuf = opp->oprom_array+strlen(opp->oprom_array)+1;
		if (cmd == OPROMSETOPT) {
		    valsize = strlen(valbuf) + 1;  /* +1 for the null char */
		} else
		    valsize = (opp->oprom_array + userbufsize) - valbuf;

		if (prom_setprop((dnode_t)options_id, opp->oprom_array,
			    valbuf, valsize) < 0)
			error = EINVAL;

		break;

	case OPROMNXTOPT:
	case OPROMNXTPROP:
		if ((prom_is_openprom() == 0) ||
		    (node_id == (int)OBP_NONODE) ||
		    (node_id == (int)OBP_BADNODE))  {
			error = EINVAL;
			goto done;
		}
		valbuf = (char *)prom_nextprop((dnode_t)node_id,
		    opp->oprom_array);

		valsize = strlen(valbuf);

		if (valsize == 0)
			opp->oprom_size = 0;

		else if (++valsize <= userbufsize) {
			opp->oprom_size = valsize;
			bzero((caddr_t)opp->oprom_array, (size_t)userbufsize);
			bcopy((caddr_t)valbuf, (caddr_t)opp->oprom_array,
			    (size_t) valsize);
		}

		if (copyout((caddr_t)opp, arg,
			    userbufsize + sizeof (u_int)) != 0)
			error = EFAULT;

		break;

	case OPROMNEXT:
	case OPROMCHILD:
		if (prom_is_openprom() == 0) {
			error = EINVAL;
			goto done;
		}

		if (cmd == OPROMNEXT)
			current_id = (int)prom_nextnode(
			    *(dnode_t *)opp->oprom_array);
		else
			current_id = (int)prom_childnode(
			    *(dnode_t *)opp->oprom_array);

		opp->oprom_size = sizeof (int);

		bzero(opp->oprom_array, userbufsize);

		bcopy((caddr_t)&current_id, (caddr_t)opp->oprom_array,
		    sizeof (int));

		if (copyout((caddr_t)opp, arg,
			    userbufsize + sizeof (u_int)) != 0)
			error = EFAULT;
		break;

	case OPROMGETCONS:
		/*
		 * What type of console are we using?
		 * Is openboot supported on this machine?
		 */
		opp->oprom_size = sizeof (char);
		opp->oprom_array[0] = prom_stdin_is_keyboard() ?
		    OPROMCONS_STDIN_IS_KBD : OPROMCONS_NOT_WSCONS;

		opp->oprom_array[0] |= prom_stdout_is_framebuffer() ?
		    OPROMCONS_STDOUT_IS_FB : OPROMCONS_NOT_WSCONS;

		opp->oprom_array[0] |= prom_is_openprom() ?
		    OPROMCONS_OPENPROM : 0;

		if (copyout((caddr_t)opp, arg, sizeof (char) +
			    sizeof (u_int)) != 0)
			error = EFAULT;

		break;

	case OPROMGETFBNAME:
		/*
		 * Return stdoutpath, if it's a frame buffer.
		 */
		if ((prom_stdout_is_framebuffer() != 0) &&
		    (userbufsize > strlen(prom_stdoutpath(cputype)))) {
			strcpy(opp->oprom_array, prom_stdoutpath(cputype));
			opp->oprom_size = strlen(opp->oprom_array);
			error = copyout((caddr_t)opp, arg,
			    userbufsize + sizeof (u_int));
			if (error != 0)
				error = EFAULT;
		} else
			error = EINVAL;

		break;

	case OPROMGETBOOTARGS: {
		extern char kern_bootargs[];

		strcpy(opp->oprom_array, kern_bootargs);
		opp->oprom_size = strlen(opp->oprom_array);

		if (copyout((caddr_t) opp, arg,
			    opp->oprom_size + 1 + sizeof (u_int)) != 0)
			error = EFAULT;
	}	break;

	}
done:
	(void) kmem_free((char *) opp, userbufsize + sizeof (u_int) + 1);
	return (error);
}
