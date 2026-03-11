/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)profile.c	1.11	92/08/06 SMI"

/*
 * profile driver - initializes profile arrays for the kernel and
 * and loaded modules.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/file.h>
#include <sys/cmn_err.h>
#include <sys/t_lock.h>
#include <sys/proc.h>
#include <sys/fcntl.h>
#include <sys/uio.h>
#include <sys/kmem.h>
#include <sys/pte.h>
#include <sys/cred.h>
#include <sys/mman.h>
#include <sys/errno.h>
#include <sys/ioccom.h>
#include <sys/gprof.h>
#include <sys/cpuvar.h>
#include <sys/stat.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/modctl.h>
#include <sys/kobj.h>

#define	VALID_CPU(i)	((cpu[i] != NULL) && (cpu[i]->cpu_flags & CPU_RUNNING))

extern nodev();
static void display_data(int);
static int profile_open(dev_t *, int, int, struct cred *);
static int profile_close(dev_t, int, int, struct cred *);
static int profile_ioctl(dev_t, int, int, int, struct cred *, int *);
static int profile_init();
static int profile_cleanup();
static dev_info_t *profile_devi;

static kmutex_t	profile_lock;

struct cb_ops	profile_cb_ops = {
	profile_open,		/* open */
	profile_close,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	profile_ioctl,		/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* prop_op */
	0,			/* streamtab  */
	D_NEW | D_MP		/* Driver compatibility flag */
};

static int profile_identify(dev_info_t *);
static int profile_attach(dev_info_t *, ddi_attach_cmd_t);
static int profile_detach(dev_info_t *, ddi_detach_cmd_t);
static int profile_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
void **result);

struct dev_ops	profile_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	profile_info,		/* get_dev_info */
	profile_identify,	/* identify */
	nulldev,		/* probe */
	profile_attach,		/* attach */
	profile_detach,		/* detach */
	nodev,			/* reset */
	&profile_cb_ops,	/* driver operations */
	(struct bus_ops *)0	/* no bus operations */
};

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,
	"kernel profile driver",
	&profile_ops,
};

static struct modlinkage modlinkage = {
	MODREV_1,
	&modldrv,
	NULL
};

static int
_init(void)
{
	int rc;

	mutex_init(&profile_lock, "profile driver lock",
	    MUTEX_DEFAULT, (void *)0);
	if ((rc = mod_install(&modlinkage)) != 0)  {
		mutex_destroy(&profile_lock);
		return (rc);
	}
	return (0);
}

static int
_fini(void)
{
	int rc;

	if ((rc = mod_remove(&modlinkage)) == 0) {
		(void) profile_cleanup();
		mutex_destroy(&profile_lock);
		return (0);
	}
	return (rc);
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int
profile_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "profile") == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

static int
profile_attach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);

	if (ddi_create_minor_node(devi, "profile", S_IFCHR,
	    0, NULL, NULL) == DDI_FAILURE) {
		ddi_remove_minor_node(devi, NULL);
		return (DDI_FAILURE);
	}
	profile_devi = devi;
	return (DDI_SUCCESS);
}

static int
profile_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);

	ddi_remove_minor_node(devi, NULL);
	return (DDI_SUCCESS);
}

/* ARGSUSED */
static int
profile_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev = (dev_t) arg;
	register int instance, error;

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		*result = (void *) profile_devi;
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

/* ARGSUSED */
static int
profile_open(dev_t *devp, int flag, int otyp, struct cred *cred)
{

#ifdef	PROFILE_DEBUG
	cmn_err(CE_NOTE, "profile_open: dev: %x\n", getminor(*devp));
#endif	/* PROFILE_DEBUG */

	return (0);
}

/* ARGSUSED */
static int
profile_close(dev_t dev, int flag, int otyp, struct cred *cred)
{

#ifdef	PROFILE_DEBUG
	cmn_err(CE_NOTE, "profile_close: dev: %x\n", getminor(dev));
#endif	/* PROFILE_DEBUG */

	return (0);
}


/*ARGSUSED*/
static int
profile_ioctl(dev_t dev, int cmd, int data, int flag, cred_t *cred, int *rvalp)
{
	int rc = 0;

	switch (cmd) {

	case NCPUS_PROFILING:
		mutex_enter(&profile_lock);
		*rvalp = profile_ncpus();
		mutex_exit(&profile_lock);
		break;
	case INIT_PROFILING:
		mutex_enter(&profile_lock);
		rc = profile_init();
		mutex_exit(&profile_lock);
		break;
	case DEALLOC_PROFILING:
		mutex_enter(&profile_lock);
		rc = profile_cleanup();
		mutex_exit(&profile_lock);
		break;
	case MCOUNT_TRACING:
		mutex_enter(&profile_lock);
		rc = enable_mcount_tracing();
		mutex_exit(&profile_lock);
		break;
	default:
		/* invalid request */
		*rvalp = -1;
		return (EINVAL);
	}
	if (rc != 0)
		*rvalp = -1;
	return (rc);
}

extern	char	Sysbase[];
extern	char	etext[];
extern	char	_start[];

static int
profile_init()
{
	int i;
	struct 	module 	*mp;
	struct 	modctl 	*modp;
	int 	module_size;
	kernp_t	*p;
	u_int	sysbase;
	struct 	kobj_symbol_info *syminfo;
	u_int	old_tossize, old_ssiz;
	u_int 	fromssize, tossize;
	u_int 	new_highest, new_lowest;
	long 	tolimit = 0;
	u_int 	text_size;
	u_int	kernel_lowpc;
	u_int	kernel_highpc;
	int 	kernel_textsize;
	u_int	module_lowpc;
	u_int	module_highpc;
	int	module_textsize;
	int 	debug = 0;


	sysbase = (u_int)Sysbase;
	kernel_highpc = (u_int)etext;
	kernel_lowpc = (u_int)_start;
	kernel_textsize = (kernel_highpc - kernel_lowpc);
	cmn_err(CE_NOTE,
		"Profiling kernel, kernel_textsize = %d [%x..%x]",
		kernel_textsize, kernel_lowpc, kernel_highpc);

	module_size = 0;
	module_lowpc = 0xFFFFFFFF;
	modp = &modules;
	do {
		if ((mp = modp->mod_mp) != NULL) {
			syminfo = mp->syminfo;
			if (debug) {
				cmn_err(CE_NOTE,
				    "module %s id %d",
				    modp->mod_modname, syminfo->id);
				cmn_err(CE_NOTE,
				    "	base %x size %u",
				    syminfo->base1, syminfo->len1);
			}
			if (mp->syminfo->base1 > kernel_highpc) {
				new_highest = (unsigned int)
				    (syminfo->base1
				    + syminfo->len1);
				if (new_highest > module_highpc) {
					module_highpc = new_highest;
				}
				new_lowest = (unsigned int)
				    syminfo->base1;
				if (new_lowest < module_lowpc) {
					module_lowpc = new_lowest;
				}
			}
		}
		modp = modp->mod_next;
	} while (modp != &modules);

	if (module_highpc != 0) {
		module_textsize = (module_highpc - module_lowpc);
		cmn_err(CE_NOTE,
		    "Profiling modules, module_textsize = %d [%x..%x]",
		    module_textsize, module_lowpc, module_highpc);
	}

	text_size = ((kernel_textsize + module_textsize) / HISTFRACTION);
	if ((text_size % HISTFRACTION) != 0) text_size += 1;
	fromssize = text_size;
	tolimit = (((kernel_textsize + module_size) * ARCDENSITY)
	    / 100);
	if (tolimit < MINARCS) {
		tolimit = MINARCS;
	} else if (tolimit > MAXARCS) {
		tolimit = MAXARCS;
	}
	tossize = (tolimit * sizeof (struct tostruct));
	cmn_err(CE_NOTE, "needing %d bytes for clock sampling", text_size);
	cmn_err(CE_NOTE, "%d for call graph buffers", (fromssize + tossize));
#ifndef GPROF
	return (EPROF_UNDEF);
#else
	for (i = 0; i < NCPU; i++) {
		if (! VALID_CPU(i))
			continue;
		p = cpu[i]->cpu_profiling;
		if (p == NULL) {
			p = (kernp_t *) kmem_zalloc(sizeof (kernp_t),
				KM_NOSLEEP);
			if (p == NULL) {
				return (ENOMEM);
			}
			p->profiling = PROFILE_OFF;
		} else {
			return (EALREADY);
		}
		p->kcount = (u_short *)kmem_zalloc
		    ((size_t)text_size, KM_SLEEP);
		if (p->kcount == (u_short *)NULL) {
			p->kernel_textsize = 0;
			p->module_textsize = 0;
			p->text_size = 0;
			p->tolimit = 0;
			p->tossize = 0;
			p->profiling = PROFILE_OFF;
			p->tos = NULL;
			kmem_free(p, (sizeof (kernp_t)));
			cpu[i]->cpu_profiling = NULL;
			return (ENOMEM);
		}
		p->froms = (u_short *)kmem_zalloc
		    ((size_t)fromssize, KM_SLEEP);
		if (p->froms == (u_short *)NULL) {
			kmem_free(p->kcount, (size_t)text_size);
			p->kcount = NULL;
			p->kernel_textsize = 0;
			p->module_textsize = 0;
			p->text_size = 0;
			p->tolimit = 0;
			p->tossize = 0;
			p->profiling = PROFILE_OFF;
			p->tos = NULL;
			kmem_free(p, (sizeof (kernp_t)));
			cpu[i]->cpu_profiling = NULL;
			return (ENOMEM);
		}
		p->tos  = (struct tostruct *)
			kmem_zalloc((size_t)tossize, KM_SLEEP);
		if (p->tos == NULL) {
			kmem_free(p->kcount, (size_t)text_size);
			p->kcount = NULL;
			kmem_free(p->froms, (size_t)fromssize);
			p->froms = NULL;
			p->kernel_textsize = 0;
			p->module_textsize = 0;
			p->text_size = 0;
			p->tolimit = 0;
			p->tossize = 0;
			p->profiling = PROFILE_OFF;
			kmem_free(p, (sizeof (kernp_t)));
			cpu[i]->cpu_profiling = NULL;
			return (ENOMEM);
		}
		p->kernel_textsize = kernel_textsize;
		p->kernel_lowpc = (char *)kernel_lowpc;
		p->kernel_highpc = (char *)kernel_highpc;
		p->module_textsize = module_textsize;
		p->module_lowpc = (char *)module_lowpc;
		p->module_highpc = (char *)module_highpc;
		p->text_size = text_size;
		p->tolimit = tolimit;
		p->tossize = tossize;
		p->profiling_lock = 0;
		p->profiling = PROFILE_INIT;
		cpu[i]->cpu_profiling = p;
		if (debug) {
			display_data(i);
		}
		/*
		 * turn on the profiling timers for this
		 * cpu, enable_profiling is architecture
		 * dependent and lives in hardclk.c
		 */
		enable_profiling(i);
	}
	return (0);
#endif /* !GPROF */
}


static void
display_data(int cpu_index)
{
	kernp_t *p;

#ifdef GPROF
	p = cpu[cpu_index]->cpu_profiling;
	cmn_err(CE_NOTE, "kl = %x\n", p->kernel_lowpc);
	cmn_err(CE_NOTE, "kh = %x\n", p->kernel_highpc);
	cmn_err(CE_NOTE, "ksize = %d\n", p->kernel_textsize);
	cmn_err(CE_NOTE, "ml = %x\n", p->module_lowpc);
	cmn_err(CE_NOTE, "mh = %x\n", p->module_highpc);
	cmn_err(CE_NOTE, "msize = %d\n", p->module_textsize);
	cmn_err(CE_NOTE, "text_size = %d\n", p->text_size);
	cmn_err(CE_NOTE, "kcount = %x\n", p->kcount);
	cmn_err(CE_NOTE, "froms = %x\n", p->froms);
	cmn_err(CE_NOTE, "tos = %x, tolimit = %d\n",
	    p->tos, p->tolimit);
#else
	cmn_err(CE_WARN, "This module was not compiled with profiling.\n");
	cmn_err(CE_WARN, "The kernel and modules must be compiled ");
	cmn_err(CE_WARN, "with profiling in order to profile the system\n");
#endif
}

static int
profile_cleanup()
{
	int 	i;
	u_int	sysbase;
	kernp_t	*p;
	u_int	kc;
	u_int	kernel_lowpc;
	u_int	kernel_highpc;
	int 	kernel_textsize;
	u_int	where;
	u_int	size;
	int 	debug = 0;

	sysbase = (u_int)Sysbase;
	kernel_highpc = (u_int)etext;
	kernel_lowpc = (u_int)_start;
	for (i = 0; i < NCPU; i++) {
		if (! VALID_CPU(i))
			continue;
		p = cpu[i]->cpu_profiling;
		if (p == NULL) {
			continue;
		}
		if (p->profiling == PROFILE_ON) {
			return (EPROFILING);
		}
		where = (u_int)p->tos;
		size = p->tossize;
		if (debug)
			cmn_err(CE_WARN,
				"attempting to free tos at %x for %d bytes",
				where, size);
		if ((where > sysbase) && (size > 0)) {
			kmem_free((caddr_t)where, (size_t)size);
		} else {
			cmn_err(CE_WARN, "didn't free tos, addr %x size %d\n",
				where, size);
			if (debug) {
				display_data(i);
			}
		}
		where = (u_int)p->kcount;
		size = p->text_size;
		if (debug)
			cmn_err(CE_WARN,
				"attempting to free kcount at %x for %d bytes",
				where, size);
		if ((where > sysbase) && (size > 0)) {
			kmem_free((caddr_t)where, (size_t)size);
		} else {
			cmn_err(CE_WARN, "didn't free kcount addr %x size %d\n",
				where, size);
			if (debug){
				display_data(i);
			}
		}
		where = (u_int)p->froms;
		size = p->text_size;
		if (debug)
			cmn_err(CE_WARN, "free froms at %x for %d bytes",
				where, size);
		if ((where > sysbase) && (size > 0)) {
			kmem_free((caddr_t)where, (size_t)size);
		} else {
			cmn_err(CE_WARN, "didn't free froms, addr %x size %d\n",
				where, size);
			if (debug){
				display_data(i);
			}
		}
		p->kernel_textsize = 0;
		p->module_textsize = 0;
		p->text_size = 0;
		p->tolimit = 0;
		p->tossize = 0;
		p->profiling = PROFILE_OFF;
		p->tos = NULL;
		p->froms = NULL;
		p->kcount = NULL;
		kmem_free(p, (sizeof (kernp_t)));
		cpu[i]->cpu_profiling = NULL;
	}
	return (0);
}


static int
enable_mcount_tracing()
{
	int i;
	kernp_t	*p;

#ifdef TRACE
	for (i = 0; i < NCPU; i++) {
		if (! VALID_CPU(i))
			continue;
		p = cpu[i]->cpu_profiling;
		if (p == NULL) {
			p = (struct kernp_t *) kmem_zalloc(
			    sizeof (kernp_t), KM_NOSLEEP);
			if (p == NULL) {
				return (ENOMEM);
			}
			cmn_err(CE_NOTE,
			    "mcount tracing initialized for cpu %d", i);
		cpu[i]->cpu_profiling = p;
		} else {
			cmn_err(CE_NOTE, "mcount tracing re-initialized");
		}
	}
	return (0);
#else
	cmn_err(CE_NOTE, "This kernel was not compiled with tracing");
#endif
}


static int
profile_ncpus()
{
	int i, x;
	int which;

	which = 1;
	for (i = 1; i < NCPU; i++) {
		if (! VALID_CPU(i)) {
			continue;
		} else {
			if (i == 0) {
				x = 1;
			} else {
				x = (1 << i);
			}
			which |= x;
		}
	}
	return (which);
}
