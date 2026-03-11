/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)icmpddi.c	1.11	92/08/28 SMI"

#ifndef BUILD_STATIC    

#include <sys/types.h>
#include <sys/conf.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/stream.h>
#include <sys/errno.h>
#include <sys/modctl.h>
#include <sys/sunddi.h>
#include <sys/stat.h>
#include <sys/ddi.h>

#define D_SD_CHAR_MAJOR 96
#define D_SD_COMMENT "ICMP Streams device"
#define D_SD_INFO icmpinfo
#define D_SD_NAME "icmp"
#define D_SD_OPS_NAME icmp_ops
/*
 * D_SD_FLAGS have to match D_SD_FLAGS in ipddi.c since this driver is
 * effectively a clone of the ip driver with the icmp module autopushed.
 */
#define	D_SD_FLAGS D_NEW|D_MTPERQ|D_MTOUTPERIM
#define D_SM_COMMENT "ICMP Streams module"
#define D_SM_INFO icmpinfo
#define D_SM_NAME "icmp"
#define D_SM_OPS_NAME icmp_mops
#define D_SM_FLAGS D_NEW|D_MTPERQ|D_MTOUTPERIM

extern	int	nulldev();
extern	int	nodev();

#ifdef D_SD_INFO
extern	struct mod_ops mod_driverops;
extern	struct streamtab D_SD_INFO;

static int	_mi_driver_info(dev_info_t *dip, ddi_info_cmd_t infocmd,
			void *arg, void **result);
static	int	_mi_driver_attach(dev_info_t * devi,  ddi_attach_cmd_t cmd);
static	int	_mi_driver_identify(   dev_info_t * devi   );

/* inter-module dependencies */
char _depends_on[] = "drv/ip";

DDI_DEFINE_STREAM_OPS( icmp_ops, _mi_driver_identify, nulldev, \
		      _mi_driver_attach, nodev, nodev, \
		      _mi_driver_info, D_SD_FLAGS, &D_SD_INFO );

static struct modldrv modldrv = {
	&mod_driverops,	 /* Type of module */
	D_SD_COMMENT,
	&D_SD_OPS_NAME,		/* driver ops */
};
#endif

#ifdef D_SM_INFO
extern	struct streamtab D_SM_INFO;
extern struct mod_ops mod_strmodops;

static int	_mi_module_info(dev_info_t *dip, ddi_info_cmd_t infocmd,
			void *arg, void **result);
static	int	_mi_module_attach(dev_info_t *devi, ddi_attach_cmd_t cmd);
static	int	_mi_module_identify(dev_info_t *devi);

DDI_DEFINE_STREAM_OPS( icmp_mops, _mi_module_identify, nulldev, \
		  _mi_module_attach, nodev, nodev, \
		  _mi_module_info, D_SM_FLAGS, &D_SM_INFO );

static struct fmodsw _mi_module_fmodsw = {
	D_SM_NAME,
	&D_SM_INFO,
	D_SM_FLAGS
};

static struct modlstrmod modlstrmod = {
	&mod_strmodops, D_SM_COMMENT, &_mi_module_fmodsw
};
#endif

static struct modlinkage modlinkage = {
	MODREV_1,
	(void *) &modlstrmod,
	(void *) &modldrv,
	NULL
};

_init()
{
	extern struct streamtab ipinfo;


	/* XXX  - cb_icmp_ops declared by DDI_DEFINE_STREAM() macro */
	cb_icmp_ops.cb_str = &ipinfo;

	return(mod_install(&modlinkage));
}

static int
_fini()
{
	return (EBUSY);
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#ifdef D_SD_INFO
static	dev_info_t	* _mi_driver_dev_info;

/* ARGSUSED */
static int
_mi_driver_attach (devi, cmd)
	dev_info_t	* devi;
	ddi_attach_cmd_t cmd;
{
	_mi_driver_dev_info = devi;
	if (ddi_create_minor_node(devi, "icmp", S_IFCHR,
	    0, NULL, CLONE_DEV) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (-1);
	}
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
_mi_driver_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (_mi_driver_dev_info == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) _mi_driver_dev_info;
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

static int
_mi_driver_identify (devi)
	dev_info_t * devi;
{
	if (strcmp((char *)ddi_get_name(devi), D_SD_NAME) == 0)
		return (DDI_IDENTIFIED);
	return (DDI_NOT_IDENTIFIED);
}
#endif

#ifdef D_SM_INFO
static	dev_info_t	* _mi_module_dev_info;

/* ARGSUSED */
static int
_mi_module_attach (devi, cmd)
	dev_info_t	* devi;
	ddi_attach_cmd_t cmd;
{
	_mi_module_dev_info = devi;
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
_mi_module_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register dev_t dev = (dev_t) arg;
	register int error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (_mi_module_dev_info == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) _mi_module_dev_info;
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

static int
_mi_module_identify (devi)
	dev_info_t * devi;
{
	if (strcmp((char *)ddi_get_name(devi), D_SM_NAME) == 0)
		return (DDI_IDENTIFIED);
	return (DDI_NOT_IDENTIFIED);
}
#endif

#endif BUILD_STATIC
