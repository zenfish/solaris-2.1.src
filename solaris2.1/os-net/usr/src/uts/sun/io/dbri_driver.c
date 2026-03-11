/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)dbri_driver.c	1.20	92/08/31 SMI"

/*
 * SunOS STREAMS DBRI (AT&T T5900FC) driver - kernel interface module
 */

#include <sys/types.h>
#include <sys/machtypes.h>
#include <sys/modctl.h>
#include <sys/conf.h>
#include <sys/kmem.h>
#include <sys/stat.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>

#include <sys/audioio.h>
#include <sys/audiovar.h>
#include <sys/isdnio.h>
#include <sys/dbriio.h>
#include <sys/dbrireg.h>
#include <sys/dbrivar.h>
#include <sys/audiodebug.h>


/*
 * Global variables
 */
void *Dbri_state;		/* SunDDI soft state pointer */
extern aud_ops_t dbri_audio_ops; /* virtual function table */
clock_t Dbri_mshz;		/* ms per clock tick */


/*
 * Function prototypes
 */
static int dbri_identify(dev_info_t *);
static int dbri_attach(dev_info_t *, ddi_attach_cmd_t);
static int dbri_detach(dev_info_t *, ddi_detach_cmd_t);
static int dbri_info(dev_info_t *, ddi_info_cmd_t, void *, void **);
static int dbri_initunit(dbri_unit_t *);
static boolean_t dbri_sanity_check();


/*
 * STREAMS data structures
 */
static struct module_info dbri_minfo = {
	DBRI_IDNUM,		/* mi_idum */
	DBRI_NAME,		/* mi_idname */
	DBRI_MINPSZ,		/* mi_minpsz */
	DBRI_MAXPSZ,		/* mi_maxpsz */
	DBRI_HIWAT,		/* mi_hiwat */
	DBRI_LOWAT,		/* mi_lowat */
};

static struct qinit dbri_rinit = {
	audio_rput,		/* qi_putp */
	audio_rsrv,		/* qi_srvp */
	dbri_open,		/* qi_qopen */
	audio_close,		/* qi_qclose */
	NULL,			/* qi_qadmin */
	&dbri_minfo,		/* qi_minfo */
	NULL,			/* qi_mstat */
};

static struct qinit dbri_winit = {
	audio_wput,		/* qi_putp */
	audio_wsrv,		/* qi_srvp */
	NULL,			/* qi_qopen */
	NULL,			/* qi_qclose */
	NULL,			/* qi_qadmin */
	&dbri_minfo,		/* qi_minfo */
	NULL,			/* qi_mstat */
};

static struct streamtab dbri_sinfo = {
	&dbri_rinit,		/* st_rdinit */
	&dbri_winit,		/* st_wrinit */
	NULL,			/* st_muxrdinit */
	NULL,			/* st_muxwrinit */
};


/*
 * Use macros to define our ops structure
 */
DDI_DEFINE_STREAM_OPS(dbri_ops, \
    dbri_identify, nulldev, dbri_attach, dbri_detach, nodev, \
    dbri_info, D_NEW | D_MP, &dbri_sinfo);


/*
 * The DBRI chip can support full 32-bit DMA addresses
 *
 * XXX - Check burstsizes, speed, and counter
 */
ddi_dma_lim_t dbri_dma_limits = {
	(ulong_t)0x00000000,	/* dlim_addr_lo */
	(ulong_t)0xffffffff,	/* dlim_addr_hi */
	(uint_t)0x1fff,		/* dlim_cntr_max */
	(uint_t)0x1d,		/* dlim_burstsizes (1,4,8,16) */
	0x01,			/* dlim_minxfer */
	1024,			/* dlim_speed */
};


/*
 * Loadable module wrapper
 */
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

/*
 * This driver requires that the Device-Independent Audio routines
 * be loaded in.
 */
static char _depends_on[] = "misc/diaudio";

int Dbri_keepcnt = 0;	/* XXX - 0 means unloadable */

static struct modldrv modldrv = {
	&mod_driverops,		/* Type of module (driver) */
	"DBRI Audio/ISDN Driver",
	&dbri_ops
};

/*
 * Module linkage information for the kernel
 */
static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};


static int
_init(void)
{
	int e;

	/*
	 * Initialize our global variable which contains the number
	 * of ms per clock tick.  This variable is used by the TICKS
	 * macro which converts milliseconds to clock ticks for use
	 * by timeout.  If the system clock ever reaches 1kHz or more,
	 * this needs to be changed.
	 */
	Dbri_mshz = 1000/HZ;

	/*
	 * Normal driver initialization
	 */
	if (e = ddi_soft_state_init(&Dbri_state, sizeof (dbri_unit_t), 2))
		return (e);

	if (e = mod_install(&modlinkage))
		ddi_soft_state_fini(&Dbri_state);

	return (e);
}


static int
_fini(void)
{
	int e;

#if 0
	/*
	 * Check to see if the driver is busy
	 */
	if (Dbri_keepcnt)
		return (EBUSY);
#endif

	if ((e = mod_remove(&modlinkage)) != 0)
		return (e);

	/*
	 * Clean up our soft state
	 */
	ddi_soft_state_fini(&Dbri_state);

	return (e);
}


static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}


/*
 */
/*ARGSUSED*/
static int
dbri_info(dev_info_t *dip, ddi_info_cmd_t cmd, void *arg, void **result)
{
	int ret, instance;
	dbri_unit_t *unitp;
	dev_t dev = (dev_t)arg;

	instance = MINORUNIT(dev);

	switch (cmd) {
	case DDI_INFO_DEVT2DEVINFO:
		unitp = (dbri_unit_t *)ddi_get_soft_state(Dbri_state, instance);
		if (unitp == NULL)
			return (DDI_FAILURE);
		*result = (void *)unitp->dip;
		ret = DDI_SUCCESS;
		break;

	case DDI_INFO_DEVT2INSTANCE:
		*result = (void *)instance;
		ret = DDI_SUCCESS;
		break;

	default:
		ret = DDI_FAILURE;
	}

	return (ret);
}


/*
 * DBRI Identify routine
 *
 * NB: there is no guarantee of how many times this routine is called or
 * when it is called, so do not maintain counters of the number of
 * devices here.
 */
static int
dbri_identify(dev_info_t *dip)
{
	if (strncmp(ddi_get_name(dip), "SUNW,DBRI", 9) == 0)
		return (DDI_IDENTIFIED);
	else
		return (DDI_NOT_IDENTIFIED);
}


/*
 * dbri_attach - DBRI attach routine.  This only sets up the kernel-side
 * of things.  The real DBRI setup is done in dbri_initunit().
 */
static int
dbri_attach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{
	dbri_unit_t *unitp;	/* DBRI instance state */
	dbri_reg_t *regsp;	/* DBRI registers */
	int instance;		/* SunDDI instance number */
	char version;		/* DBRI version letter */

	if (cmd != DDI_ATTACH)
		return (DDI_FAILURE);

	ATRACEINIT();

	regsp = NULL;
	unitp = NULL;

	/*
	 * Check the sanity of the DBRI configuration tables
	 */
	if (dbri_sanity_check() == B_FALSE)
		return (DDI_FAILURE);

	/*
	 * DBRI must be a bus master to work properly so ensure it is not
	 * installed in a slave-only S-Bus slot.
	 *
	 * XXX - This test can find an error where none exists.  See
	 * bugid# 1090158.
	 */
	if (ddi_slaveonly(dip) == 0) {
		cmn_err(CE_WARN, "A DBRI device is installed in a slave-only ");
		cmn_err(CE_CONT, "S-Bus slot.\n");
		return (DDI_FAILURE);
	}

	instance = ddi_get_instance(dip);

	/*
	 * Allocate and initialize our per-unit state information
	 */
	if (ddi_soft_state_zalloc(Dbri_state, instance) != DDI_SUCCESS)
		return (DDI_FAILURE);

	unitp = (dbri_unit_t *)ddi_get_soft_state(Dbri_state, instance);

	mutex_init(&unitp->lock, "DBRI per-unit lock", MUTEX_DRIVER,
	    &unitp->icookie);

	unitp->instance = instance;
	unitp->dip = dip;

	/*
	 * Get DBRI version letter to determine whether or not we will
	 * accept the device
	 */
	version = (ddi_get_name(dip))[9]; /* this looks disgusting */
	switch (version) {
	case 'a':		/* Way too old... */
	case 'b':		/* Too old... */
	case 'c':		/* Better, but already obsolete */
		cmn_err(CE_WARN, "DBRI revision \"%c\" is obsolete",
		    version);
		goto failed;

	case 'd':		/* We'll accept it, but we don't like it */
		cmn_err(CE_WARN, "DBRI revision \"%c\" needs to be upgraded",
		    version);
		break;

	case 'e':		/* This one makes us happiest (so far) */
	case 'f':		/* This one might make us smile */
		break;

	default:
		cmn_err(CE_WARN, "DBRI revision \"%c\" device is unexpected",
		    version);
		goto failed;
	}
	unitp->version = version;

	/*
	 * Map in the registers
	 */
	if (ddi_map_regs(dip, 0, (caddr_t *)&regsp, 0, 0) != 0) {
		cmn_err(CE_WARN, "DBRI driver could not map in registers");
		goto failed;
	}
	unitp->regsp = regsp;

	/*
	 * Install interrupt handler
	 */
	if (ddi_add_intr(dip, 0, &unitp->icookie, NULL, dbri_intr,
	    (caddr_t)unitp) != DDI_SUCCESS) {
		cmn_err(CE_WARN, "DBRI driver could not install interrupt ");
		cmn_err(CE_CONT, "routine.\n");
		goto failed;
	}

	if (dbri_initunit(unitp) != 0)
		goto failed;

	ddi_report_dev(dip);

	return (DDI_SUCCESS);

failed:
	mutex_destroy(&unitp->lock);

	if (regsp != NULL)
		ddi_unmap_regs(dip, 0, (caddr_t *)&regsp, 0, 0);

	if (unitp != NULL)
		ddi_soft_state_free(Dbri_state, instance);

	/* XXX - icookie */

	return (DDI_FAILURE);
}


/*
 * dbri-detach - Clean up after an attach in preperation for the driver
 * being unloaded.
 */
static int
dbri_detach(dev_info_t *dip, ddi_detach_cmd_t cmd)
{
	dbri_unit_t *unitp;
	dbri_reg_t *chip;
	aud_stream_t *as;
	int instance;
	int i;

	if (cmd != DDI_DETACH)
		return (DDI_FAILURE);

	instance = ddi_get_instance(dip);

	unitp = ddi_get_soft_state(Dbri_state, instance);
	if (unitp == NULL)
		return (DDI_FAILURE);

	unitp->openinhibit = B_TRUE; /* Just for consistency */
	chip = unitp->regsp;

	/*
	 * If we don't reset the chip, it may do master-mode things into
	 * memory regions we're asking to have unmapped.  Resetting will
	 * remove knowledge of interrupt queues, etc., from the unit.
	 */
	chip->n.sts = DBRI_STS_R;
	unitp->initialized = B_FALSE;

	/*
	 * Remove pending timeouts
	 */
	if (unitp->keepalive_id) {
		untimeout(unitp->keepalive_id);
		unitp->keepalive_id = 0;
	}
	if (unitp->tetimer_id) {
		untimeout(unitp->tetimer_id);
		unitp->tetimer_id = 0;
	}
	if (unitp->nttimer_id) {
		untimeout(unitp->nttimer_id);
		unitp->nttimer_id = 0;
	}
	if (unitp->mmcwatchdog_id) {
		untimeout(unitp->mmcwatchdog_id);
		unitp->mmcwatchdog_id = 0;
	}
	if (unitp->mmcvolume_id) {
		untimeout(unitp->mmcvolume_id);
		unitp->mmcvolume_id = 0;
	}
	if (unitp->mmcdataok_id) {
		untimeout(unitp->mmcdataok_id);
		unitp->mmcdataok_id = 0;
	}

	/*
	 * Remove all minor nodes for this unit
	 */
	ddi_remove_minor_node(dip, NULL);

	/*
	 * Destroy the per-unit mutex
	 */
	mutex_destroy(&unitp->lock);

	/*
	 * Clean-up each audio stream
	 */
	for (i = 0; i < Dbri_nstreams; i++) {
		as = &unitp->ioc[i].as;

		/*
		 * Destroy condition variable on control and output
		 * streams
		 */
		if (as == as->control_as || as == as->output_as)
			cv_destroy(&as->cv);
	}

	/*
	 * Free allocated IOPB space and kernel memory
	 */
	ddi_dma_free(unitp->dma_handle);
	ddi_iopb_free(unitp->iopbkbase);

	kmem_free(unitp->cmdbase, unitp->cmdsize);

	/*
	 * Remove this unit's interrupt handler
	 */
	ddi_remove_intr(dip, 0, unitp->icookie);

	/*
	 * Unmap the device's registers
	 */
	ddi_unmap_regs(dip, 0, (caddr_t *)&unitp->regsp, 0, 0);

	/*
	 * And finally free the unit structure itself...
	 */
	ddi_soft_state_free(Dbri_state, instance);

	return (DDI_SUCCESS);
}


/*
 * Initialize an instance of a DBRI chip
 */
static int
dbri_initunit(dbri_unit_t *unitp)
{
	aud_stream_t *as;	/* Audio stream */
	dbri_stream_t *ds;	/* DBRI stream */
	caddr_t a, c;		/* Allocated memory pointers */
	uint_t iopbsize, cmdsize; /* Allocated memory sizes */
	aud_cmdlist_t *cmdlist;
	dbri_md_t *mdpool;
	dbri_cmd_t *cmdpool;
	int ncmds;
	int i, j;
	ddi_dma_cookie_t cookie;
	char name[128];		/* XXX - oh no!  a constant! */
	minor_t minornum;
	int status;
	extern char *strcat();

	LOCK_UNIT(unitp);

	unitp->openinhibit = B_TRUE; /* Inhibit opens on the unit */

	unitp->iopbkbase = NULL;
	unitp->cmdbase = NULL;

	/*
	 * Ensure that these timeout id's are going to cause no harm
	 * if used in an untimeout call.  Zero seems to be special-
	 * cased in untimeout (/usr/src/uts/common/os/clock.c).
	 *
	 * XXX - manual pages do not state zero is special in untimeout
	 * so this may not be a strict guarantee
	 */
	unitp->tetimer_id = 0;
	unitp->nttimer_id = 0;
	unitp->keepalive_id = 0;
	unitp->mmcvolume_id = 0;
	unitp->mmcwatchdog_id = 0;
	unitp->mmcdataok_id = 0;

	/*
	 * Initialize the device-independent state
	 */
	unitp->distate.ddstate = (void *)unitp;
	unitp->distate.monitor_gain = 0;
	unitp->distate.output_muted = B_FALSE;
	unitp->distate.ops = &dbri_audio_ops;

	ncmds = 0;
	for (i = 0; i < Dbri_nstreams; i++) {
		ds = &unitp->ioc[i];
		as = &ds->as;

		/*
		 * Create minor nodes
		 */
		if (Dbri_chantab[i].devname != NULL &&
		    Dbri_chantab[i].minordev != DBRI_MINOR_NODEV) {
			/*
			 * Format the name and the calculate the minor
			 * device number based on instance and true minor
			 * number.
			 */
			strcpy(name, Dbri_chantab[i].devname);
			minornum = dbrimakeminor(unitp->instance,
			    Dbri_chantab[i].minordev);

			status = ddi_create_minor_node(unitp->dip, name,
			    S_IFCHR, minornum, DDI_NT_AUDIO, 0);

			if (status == DDI_FAILURE) {
				cmn_err(CE_WARN, "dbri: Could not create ");
				cmn_err(CE_CONT, "minor node %s", name);
				ddi_remove_minor_node(unitp->dip, NULL);
				goto failed;
			}
		}

		/* XXX - right now we are using one lock per DBRI unit */
		as->lock = &unitp->lock;

		/*
		 * We wait for opens using the cv in the control stream
		 * and we wait for output draining via the cv in the
		 * output stream.
		 */
		if (as == as->control_as) {
			cv_init(&as->cv, "audio open cv", CV_DRIVER,
				(void *)&unitp->icookie);
		}
		if (as == as->output_as) {
			cv_init(&as->cv, "audio drain cv", CV_DRIVER,
				(void *)&unitp->icookie);
		}

		as->distate = &unitp->distate;
		as->traceq = NULL;
		as->info.minordev = Dbri_chantab[i].minordev;
		as->input_as = &unitp->ioc[Dbri_chantab[i].input_ch].as;
		as->output_as = &unitp->ioc[Dbri_chantab[i].output_ch].as;
		as->control_as = &unitp->ioc[Dbri_chantab[i].control_ch].as;
		as->maxfrag_size = DBRI_MAXPSZ;
		as->info.sample_rate = Dbri_chantab[i].samplerate;
		as->info.channels = Dbri_chantab[i].channels;
		as->info.precision = Dbri_chantab[i].length;
		as->info.encoding = AUDIO_ENCODING_ULAW; /* XXX */
		as->info.gain = AUDIO_MAX_GAIN;
		as->info.balance = AUDIO_MID_BALANCE;
		as->info.buffer_size = Dbri_chantab[i].buffer_size;
		as->type = Dbri_chantab[i].audtype;
		ds->pipe = DBRI_BAD_PIPE;
		ds->reol = B_FALSE;
		ds->channel = i;
		ds->i_info.type = Dbri_chantab[i].isdntype;
		strcpy(ds->config, Dbri_chantab[i].config);

		ds->i_var.t101 = Default_T101_timer;
		ds->i_var.t102 = Default_T102_timer;
		ds->i_var.t103 = Default_T103_timer;
		ds->i_var.t104 = Default_T104_timer;
		ds->i_var.asmb = Default_asmb;
		ds->i_var.power = Default_power;

		switch (i) {
		case DBRI_AUDIO_OUT:
			as->info.port = AUDIO_SPEAKER;
			as->info.gain = DBRI_DEFAULT_GAIN;
			/*
			 * Include LI and LO once we know if it's an SB
			 */
			as->info.avail_ports = AUDIO_SPEAKER | AUDIO_HEADPHONE;
			break;

		case DBRI_AUDIO_IN:
			as->info.port = AUDIO_MICROPHONE;
			as->info.gain = DBRI_DEFAULT_GAIN;
			as->info.avail_ports = AUDIO_MICROPHONE;
			break;

		case DBRI_AUDIOCTL:
			break;

		case DBRI_TE_D_IN:
		case DBRI_TE_D_OUT:
		case DBRI_NT_D_IN:
		case DBRI_NT_D_OUT:
			as->info.encoding = AUDIO_ENCODING_NONE;
			break;

		default:
			break;
		} /* switch */

		ncmds += Dbri_chantab[i].numbufs;
	} /* for each dbri stream */

	/*
	 * Make the minor nodes for /dev/sound
	 */
	strcpy(name, "sound");
	strcat(name, strchr(Dbri_chantab[DBRI_AUDIO_OUT].devname, ','));
	minornum = dbrimakeminor(unitp->instance,
	    Dbri_chantab[DBRI_AUDIO_OUT].minordev);
	status = ddi_create_minor_node(unitp->dip, name,
	    S_IFCHR, minornum, DDI_NT_AUDIO, 0);

	if (status == DDI_FAILURE) {
		cmn_err(CE_WARN, "dbri: Could not create ");
		cmn_err(CE_CONT, "minor node %s", name);
		ddi_remove_minor_node(unitp->dip, NULL);
		goto failed;
	}

	strcpy(name, "sound");
	strcat(name, strchr(Dbri_chantab[DBRI_AUDIOCTL].devname, ','));
	minornum = dbrimakeminor(unitp->instance,
	    Dbri_chantab[DBRI_AUDIOCTL].minordev);
	status = ddi_create_minor_node(unitp->dip, name,
	    S_IFCHR, minornum, DDI_NT_AUDIO, 0);

	if (status == DDI_FAILURE) {
		cmn_err(CE_WARN, "dbri: Could not create ");
		cmn_err(CE_CONT, "minor node %s", name);
		ddi_remove_minor_node(unitp->dip, NULL);
		goto failed;
	}

	/*
	 * The size of the allocated IOPB space for each unit
	 * is the size of the command queue, the interrupt
	 * queue(s), and the size of the descriptors for all
	 * of the dbri streams.  There is one dbri_cmd for each
	 * message descriptor but we allocate those from normal
	 * kernel memory.  The message descriptors start on a
	 * 4-word alignment (so we need an extra 16 bytes to allow
	 * for it).
	 */
	iopbsize = (sizeof (dbri_cmdq_t) +
	    (DBRI_NUM_INTQS * sizeof (dbri_intq_t)) +
	    (ncmds * sizeof (dbri_md_t)) + DBRI_MD_ALIGN);
	cmdsize = (ncmds * sizeof (dbri_cmd_t));

	unitp->iopbsize = iopbsize;
	if (ddi_iopb_alloc(unitp->dip, &dbri_dma_limits,
	    iopbsize, (caddr_t *)&unitp->iopbkbase) != 0) {
		cmn_err(CE_WARN, "DBRI cannot allocate IOPB space");
		goto failed;
	}

	if (ddi_dma_addr_setup(unitp->dip, (struct as *)0,
	    (caddr_t)unitp->iopbkbase, iopbsize,
	    DDI_DMA_RDWR|DDI_DMA_CONSISTENT, DDI_DMA_DONTWAIT, 0,
	    &dbri_dma_limits, &unitp->dma_handle)) {
		cmn_err(CE_WARN, "DBRI cannot DMA map IOPB space");
		goto failed;
	}

	if (ddi_dma_htoc(unitp->dma_handle, 0, &cookie)) {
		cmn_err(CE_WARN, "DBRI translate address of IOPB space");
		goto failed;
	}
	unitp->iopbiobase = cookie.dmac_address;

	a = unitp->iopbkbase;
	bzero(a, iopbsize);

	unitp->cmdqp = (dbri_cmdq_t *)(void *)a;
	a += sizeof (dbri_cmdq_t);
	unitp->intq.intq_bp = (dbri_intq_t *)(void *)a;
	a += DBRI_NUM_INTQS * sizeof (dbri_intq_t);

	/*
	 * Set up the interrupt queue
	 */
	ddi_dma_htoc(unitp->dma_handle,
	    (off_t)unitp->intq.intq_bp - (off_t)unitp->cmdqp,
	    &unitp->intq.dma_cookie);

	/*
	 * Allocate memory for the command pools
	 */
	unitp->cmdsize = cmdsize;
	unitp->cmdbase = (caddr_t)kmem_zalloc(cmdsize, KM_NOSLEEP);
	if (unitp->cmdbase == NULL) {
		cmn_err(CE_WARN, "DBRI cannot allocate kernel memory");
		goto failed;
	}
	c = unitp->cmdbase;

	/*
	 * Force 4-word alignment for the descriptors
	 */
	a = (caddr_t)(((ulong_t)a + (DBRI_MD_ALIGN-1)) &
	    (ulong_t)(~(DBRI_MD_ALIGN-1)));
	ASSERT(((ulong_t)a % DBRI_MD_ALIGN) == 0);

	/*
	 * Initialize all of the dbri_streams
	 */
	for (i = 0; i < Dbri_nstreams; i++) {
		ds = &unitp->ioc[i];
		as = &ds->as;
		cmdlist = &as->cmdlist;

		ncmds = Dbri_chantab[i].numbufs;
		if (ncmds > 0) {
			mdpool = (dbri_md_t *)(void *)a;
			a += ncmds * sizeof (dbri_md_t);
			cmdpool = (dbri_cmd_t *)(void *)c;
			c += ncmds * sizeof (dbri_cmd_t);

			for (j = 0; j < ncmds; j++, mdpool++, cmdpool++) {
				cmdpool->cmd.next = cmdlist->free;
				cmdpool->md = mdpool;
				cmdlist->free = &cmdpool->cmd;
			}
		} else {
			/*
			 * XXX - Check to see if 0 is okay here
			 */
			if (Dbri_chantab[i].redundant != 0) {
#define	REDUNAS(CH) (unitp->ioc[Dbri_chantab[(CH)].redundant].as)
				cmdlist->free = REDUNAS(i).cmdlist.free;
#undef	REDUNAS
			}
		}
	} /* for each stream */

	/*
	 * Initialize this unit and start the audio interface
	 */
	dbri_initchip(unitp);

	unitp->openinhibit = B_FALSE; /* Allow opens on the unit */

	UNLOCK_UNIT(unitp);
	return (0);

failed:
	/*
	 * De-allocate any memory we allocated before we failed
	 *
	 * XXX - check for more resources allocated above that we need
	 * to free.
	 */
	if (unitp->iopbkbase != NULL) {
		ddi_iopb_free(unitp->iopbkbase);
		unitp->iopbkbase = NULL;
		unitp->iopbsize = 0;
	}
	if (unitp->cmdbase != NULL) {
		kmem_free(unitp->cmdbase, unitp->cmdsize);
		unitp->cmdbase = NULL;
		unitp->cmdsize = 0;
	}

	UNLOCK_UNIT(unitp);
	return (1);
}


/*
 * dbri_sanity_check - This checks the DBRI configuration tables
 * and returns B_TRUE if they check out okay.  It returns B_FALSE
 * if they look like they have a problem.
 */
static boolean_t
dbri_sanity_check()
{
	dbri_chnl_t chan;
	isdn_port_t port;

	/*
	 * Validate the port table
	 */
	for (chan = 0; chan < DBRI_LAST_CHNL; chan++) {
		if (Dbri_chantab[chan].chan != chan) {
			cmn_err(CE_WARN, "dbri: %s: channel[%d].chan = %d",
			    (Dbri_chantab[chan].chan) ?
				"Invalid entry" : "FYI",
			    chan, Dbri_chantab[chan].chan);
			if (Dbri_chantab[chan].chan)
				return (B_FALSE);
		}
	}

	/*
	 * Validate the port table
	 */
	for (port = 0; port < ISDN_LAST_PORT; port++) {
		if (Dbri_porttab[port].port != port) {
			if (port == ISDN_PRI_MGT)
				continue;
			cmn_err(CE_WARN, "dbri: %s: port[%d].port = %d",
			    (Dbri_porttab[port].port == ISDN_PORT_NONE) ?
				"Invalid entry" : "FYI",
			    port, Dbri_porttab[port].port);
			if (Dbri_porttab[port].port)
				return (B_FALSE);
		}
	}

	return (B_TRUE);
}
