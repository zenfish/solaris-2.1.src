/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)kstat.c	1.4	92/09/04 SMI"

/*
 * kernel statistics driver
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/file.h>
#include <sys/cmn_err.h>
#include <sys/t_lock.h>
#include <sys/proc.h>
#include <sys/fcntl.h>
#include <sys/uio.h>
#include <sys/kmem.h>
#include <sys/cred.h>
#include <sys/mman.h>
#include <sys/errno.h>
#include <sys/ioccom.h>
#include <sys/cpuvar.h>
#include <sys/stat.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/modctl.h>
#include <sys/kobj.h>
#include <sys/kstat.h>

extern nodev();
static int kstat_open(dev_t *, int, int, struct cred *);
static int kstat_close(dev_t, int, int, struct cred *);
static int kstat_ioctl(dev_t, int, int, int, struct cred *, int *);
static dev_info_t *kstat_devi;

static int read_kstat_data(int *, char *, cred_t *);
static int write_kstat_data(int *, char *, cred_t *);

struct cb_ops	kstat_cb_ops = {
	kstat_open,		/* open */
	kstat_close,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	kstat_ioctl,		/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* prop_op */
	0,			/* streamtab  */
	D_NEW | D_MTSAFE	/* Driver compatibility flag */
};

static int kstat_identify(dev_info_t *);
static int kstat_attach(dev_info_t *, ddi_attach_cmd_t);
static int kstat_detach(dev_info_t *, ddi_detach_cmd_t);
static int kstat_info(dev_info_t *dip, ddi_info_cmd_t infocmd,
	void *arg, void **result);

struct dev_ops	kstat_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	kstat_info,		/* get_dev_info */
	kstat_identify,		/* identify */
	nulldev,		/* probe */
	kstat_attach,		/* attach */
	kstat_detach,		/* detach */
	nodev,			/* reset */
	&kstat_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* no bus operations */
};

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,
	"kernel statistics driver",
	&kstat_ops,
};

static struct modlinkage modlinkage = {
	MODREV_1,
	&modldrv,
	NULL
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
kstat_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "kstat") == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

static int
kstat_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);

	if (ddi_create_minor_node(devi, "kstat", S_IFCHR,
	    0, NULL, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (DDI_FAILURE);
	}
	kstat_devi = devi;
	return (DDI_SUCCESS);
}

static int
kstat_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);

	ddi_remove_minor_node(devi, NULL);
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
kstat_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
	void **result)
{
	register int error;

	switch (infocmd) {
	    case DDI_INFO_DEVT2DEVINFO:
		*result = (void *) kstat_devi;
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

/*
 * kstat_clients is non-zero if and only if /dev/kstat is open.
 * Since kstat_open() is called for every open, but kstat_close() is
 * only called for the last close, the intuitive thing to do
 * (kstat_clients++ on open, kstat_clients-- on close) is wrong.
 * So instead, we simply set kstat_clients = 1 on each open, and
 * set kstat_clients = 0 on the last close.
 */

/* ARGSUSED */
static int
kstat_open(dev_t *devp, int flag, int otyp, struct cred *cred)
{
	mutex_enter(&kstat_chain_lock);
	kstat_clients = 1;
	mutex_exit(&kstat_chain_lock);
	return (0);
}

/* ARGSUSED */
static int
kstat_close(dev_t dev, int flag, int otyp, struct cred *cred)
{
	mutex_enter(&kstat_chain_lock);
	kstat_clients = 0;
	mutex_exit(&kstat_chain_lock);
	return (0);
}

/*ARGSUSED*/
static int
kstat_ioctl(dev_t dev, int cmd, int data, int flag, cred_t *cred, int *rvalp)
{
	int rc = 0;
	kstime_t hrt;

	switch (cmd) {

	    case KSTAT_IOC_CHAIN_ID:
		mutex_enter(&kstat_chain_lock);
		*rvalp = kstat_chain_id;
		mutex_exit(&kstat_chain_lock);
		break;

	    case KSTAT_IOC_READ:
		rc = read_kstat_data(rvalp, (char *) data, cred);
		break;

	    case KSTAT_IOC_WRITE:
		rc = write_kstat_data(rvalp, (char *) data, cred);
		break;

	    case KSTAT_IOC_TIME:
		mutex_enter(&kstat_chain_lock);
		hrt = kstat_time();
		*rvalp = kstat_chain_id;
		mutex_exit(&kstat_chain_lock);
		if (copyout((char *) &hrt, (char *) data, sizeof (hrt)))
			rc = EFAULT;
		break;

	    default:
		/* invalid request */
		rc = EINVAL;

	}
	return (rc);
}

static int
read_kstat_data(int *rvalp, char *user_ksp, cred_t *cred)
{
	kstat_t user_kstat, *ksp;
	int error = 0;

	if (copyin(user_ksp, (char *) &user_kstat, sizeof (kstat_t)))
		return (EFAULT);

	if (user_kstat.ks_kid == -1)
		return (ENXIO);
	mutex_enter(&kstat_chain_lock);
	ksp = kstat_lookup_bykid(user_kstat.ks_kid);
	if (ksp == NULL) {
		mutex_exit(&kstat_chain_lock);
		return (ENXIO);
	}
	KSTAT_ENTER(ksp->ks_lock);
	if (ksp->ks_update)
		error = (*ksp->ks_update)(ksp, KSTAT_READ);
	if (!error)
		error = (*ksp->ks_copy)(ksp, &user_kstat, KSTAT_READ);

	/*
	 * We (may) have set or modified the ks_ndata and ks_data_size fields
	 * of the user kstat; now copy it back to userland.
	 */
	if (copyout((char *) &user_kstat, user_ksp, sizeof (kstat_t)) &&
	    error == 0)
		error = EFAULT;

	*rvalp = kstat_chain_id;
	KSTAT_EXIT(ksp->ks_lock);
	mutex_exit(&kstat_chain_lock);
	return (error);
}

static int
write_kstat_data(int *rvalp, char *user_ksp, cred_t *cred)
{
	kstat_t user_kstat, *ksp;
	int error = 0;

	if (copyin(user_ksp, (char *) &user_kstat, sizeof (kstat_t)))
		return (EFAULT);

	if (user_kstat.ks_kid == -1)
		return (ENXIO);
	mutex_enter(&kstat_chain_lock);
	ksp = kstat_lookup_bykid(user_kstat.ks_kid);
	if (ksp == NULL) {
		mutex_exit(&kstat_chain_lock);
		return (ENXIO);
	}
	if (!suser(cred)) {
		mutex_exit(&kstat_chain_lock);
		return (EPERM);
	}
	if (!(ksp->ks_flags & KSTAT_FLAG_WRITABLE)) {
		mutex_exit(&kstat_chain_lock);
		return (EACCES);
	}
	KSTAT_ENTER(ksp->ks_lock);
	error = (*ksp->ks_copy)(ksp, &user_kstat, KSTAT_WRITE);
	if (!error && ksp->ks_update)
		error = (*ksp->ks_update)(ksp, KSTAT_WRITE);

	*rvalp = kstat_chain_id;
	KSTAT_EXIT(ksp->ks_lock);
	mutex_exit(&kstat_chain_lock);
	return (error);
}
