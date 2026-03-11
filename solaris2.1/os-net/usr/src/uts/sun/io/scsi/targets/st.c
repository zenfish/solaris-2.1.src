/*
 * Copyright (c) 1988-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)st.c	1.44	92/10/13 SMI"

#ifdef DEBUG
#define	STDEBUG
#endif

#define	ARQ	/* enable auto request sense */

/*
 * SCSI Tape Driver
 */

/*
 * The order of these includes is important.
 */

#include <sys/scsi/scsi.h>
#include <sys/file.h>
#include <sys/mtio.h>
#include <sys/scsi/targets/stdef.h>
#include <sys/stat.h>
#include <sys/cmn_err.h>

#define	ST_SCSI_DEVP		(un->un_sd)
#define	ST_DEVINFO		(ST_SCSI_DEVP->sd_dev)
#define	ST_INQUIRY		(ST_SCSI_DEVP->sd_inq)
#define	ST_RQSENSE		(ST_SCSI_DEVP->sd_sense)
#define	ST_MUTEX		(&ST_SCSI_DEVP->sd_mutex)
#define	ROUTE			(&ST_SCSI_DEVP->sd_address)

#define	BSD_BEHAVIOR		(getminor(un->un_dev) & MT_BSD)
#define	SVR4_BEHAVIOR		((getminor(un->un_dev) & MT_BSD) == 0)
#define	SCBP(pkt)		((struct scsi_status *)(pkt)->pkt_scbp)
#define	SCBP_C(pkt)		((*(pkt)->pkt_scbp) & STATUS_MASK)
#define	CDBP(pkt)		((union scsi_cdb *)(pkt)->pkt_cdbp)
#define	BP_PKT(bp)		((struct scsi_pkt *)(bp)->av_back)
#define	SET_BP_PKT(bp, pkt)	((bp)->av_back = (struct buf *)(pkt))
#define	BP_UCMD(bp)		((struct uscsi_cmd *)(bp)->b_back)
#define	USCSI_CMD(bp)		(((bp) == un->un_sbufp) && (BP_UCMD(bp)))

#define	IS_CLOSING(un)		((un)->un_state == ST_STATE_CLOSING || \
	((un)->un_state == ST_STATE_SENSING && \
		(un)->un_laststate == ST_STATE_CLOSING))

#define	ASYNC_CMD	0
#define	SYNC_CMD	1

/*
 * Macros for internal coding of count for SPACE command:
 *
 * Isfmk is 1 when spacing filemarks; 0 when spacing records:
 * bit 24 set indicates a space filemark command.
 * Fmk sets the filemark bit (24) and changes a backspace
 * count into a positive number with the sign bit set.
 * Blk changes a backspace count into a positive number with
 * the sign bit set.
 * space_cnt converts backwards counts to negative numbers.
 */
#define	Isfmk(x)	((x & (1<<24)) != 0)
#define	Fmk(x)		((1<<24)|((x < 0) ? ((-x) | (1<<30)): x))
#define	Blk(x)		((x < 0)? ((-x)|(1<<30)): x)
#define	space_cnt(x)	(((x) & (1<<30))? (-((x)&((1<<24)-1))):(x)&((1<<24)-1))

/*
 * Debugging turned on via conditional compilation switch -DSTDEBUG
 */

#ifdef	STDEBUG
int	st_debug = 0x0;

#define	DEBUGGING	((scsi_options & SCSI_DEBUG_TGT) || st_debug > 1)
#define	ST_DEBUG		if (st_debug == 1) scsi_log
#define	ST_DEBUG2		if (st_debug > 1) scsi_log
#else
#define	DEBUGGING	(0)
#define	ST_DEBUG		if (0) scsi_log
#define	ST_DEBUG2		if (0) scsi_log
#endif

int st_report_soft_errors_on_close = 0;

static char *st_label = "st";

/*
 *
 * Global Data Definitions
 *
 */

extern struct st_drivetype st_drivetypes[];
extern int st_ndrivetypes, st_retry_count, st_io_time, st_space_time;
extern st_error_level;
extern struct scsi_key_strings scsi_cmds[];

/*
 *
 * Local Static Data
 *
 */
static void *st_state;
static int st_max_instance;
static char *wrongtape =
	"wrong tape for writing- use DC6150 tape (or equivalent)\n";

#define	GET_SOFT_STATE(dev)						\
	register struct scsi_tape *un;					\
	register int instance;						\
									\
	instance = MTUNIT(dev);						\
	if ((un = ddi_get_soft_state(st_state, instance)) == NULL)	\
		return (ENXIO);


static struct driver_minor_data {
	char	*name;
	int	minor;
	int	type;
} st_minor_data[] = {
	{"l", MT_DENSITY1, S_IFCHR},
	{"m", MT_DENSITY2, S_IFCHR},
	{"", MT_DENSITY2, S_IFCHR},
	{"h", MT_DENSITY3, S_IFCHR},
	{"c", MT_DENSITY4, S_IFCHR},
	{"ln", MT_DENSITY1 | MT_NOREWIND, S_IFCHR},
	{"mn", MT_DENSITY2 | MT_NOREWIND, S_IFCHR},
	{"n", MT_DENSITY2 | MT_NOREWIND, S_IFCHR},
	{"hn", MT_DENSITY3 | MT_NOREWIND, S_IFCHR},
	{"cn", MT_DENSITY4 | MT_NOREWIND, S_IFCHR},
	{"lb", MT_DENSITY1 | MT_BSD, S_IFCHR},
	{"mb", MT_DENSITY2 | MT_BSD, S_IFCHR},
	{"b", MT_DENSITY2 | MT_BSD, S_IFCHR},
	{"hb", MT_DENSITY3 | MT_BSD, S_IFCHR},
	{"cb", MT_DENSITY4 | MT_BSD, S_IFCHR},
	{"lbn", MT_DENSITY1 | MT_NOREWIND | MT_BSD, S_IFCHR},
	{"mbn", MT_DENSITY2 | MT_NOREWIND | MT_BSD, S_IFCHR},
	{"bn", MT_DENSITY2 | MT_NOREWIND | MT_BSD, S_IFCHR},
	{"hbn", MT_DENSITY3 | MT_NOREWIND | MT_BSD, S_IFCHR},
	{"cbn", MT_DENSITY4 | MT_NOREWIND | MT_BSD, S_IFCHR},
	{0}
};

/*
 * Configuration Data
 */


/*
 * Device driver ops vector
 */
static int stopen(), stclose(), stread(), stwrite();
static int ststrategy(), stioctl();
extern int nulldev(), nodev();

static struct cb_ops st_cb_ops = {

	stopen,			/* open */
	stclose,		/* close */
	ststrategy,		/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	stread,			/* read */
	stwrite,		/* write */
	stioctl,		/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_64BIT | D_MP | D_NEW	/* Driver compatibility flag */

};

static int stinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int stidentify(dev_info_t *dev);
static int stprobe(dev_info_t *dev);
static int stattach(dev_info_t *dev, ddi_attach_cmd_t cmd);
static int stdetach(dev_info_t *dev, ddi_detach_cmd_t cmd);

static struct dev_ops st_ops = {

	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	stinfo,			/* info */
	stidentify,		/* identify */
	stprobe,		/* probe */
	stattach,		/* attach */
	stdetach,		/* detach */
	nodev,			/* reset */
	&st_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* bus operations */

};

#ifndef lint
static char _depends_on[] = "misc/scsi";
#endif
/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module. This one is a driver */
	"SCSI Sequential Access Driver",	/* Name of the module. */
	&st_ops		/* driver ops */
};


static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

/*
 * This is the driver initialization routine.
 */
_init(void)
{
	int e;

	if (((e = ddi_soft_state_init(&st_state,
	    sizeof (struct scsi_tape), ST_MAXUNIT)) != 0))
		return (e);

	if ((e = mod_install(&modlinkage)) != 0)
		ddi_soft_state_fini(&st_state);

	return (e);
}

_fini(void)
{
	int e;

	if ((e = mod_remove(&modlinkage)) != 0)
		return (e);

	ddi_soft_state_fini(&st_state);

	return (e);
}

_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

/*
 * Local Function Declarations
 */

static void clean_print(dev_info_t *dev, char *label, u_int level,
	char *title, char *data, int len);
static int st_doprobe(struct scsi_device *devp, int (*canwait)());
static void st_known_tape_type(struct scsi_tape *un);
static int strw(dev_t dev, struct uio *uio, int flag);
static int find_eom(dev_t dev);
static int check_density_or_wfm(dev_t dev, int wfm, int mode, int stepflag);
static int stioctl(dev_t dev, int cmd, int arg, int flag,
	cred_t *cred_p, int *rval_p);
static int stioctl_cmd(dev_t dev, struct uscsi_cmd *,
	enum uio_seg, enum uio_seg);
static void ststart(struct scsi_tape *un);
static void stdone(struct scsi_tape *un);
static void stinit(struct scsi_tape *un);
static void make_st_cmd(struct scsi_tape *un, struct buf *bp,
	int (*func)());
static void make_st_uscsi_cmd(struct scsi_tape *, struct uscsi_cmd *,
	struct buf *, int (*)());
static void stintr(struct scsi_pkt *pkt);
static void st_set_state(struct scsi_tape *un);
static void st_test_append(struct buf *bp);
static int strunout();
static int stcmd(dev_t dev, int com, int count, int wait);
static int st_write_fm(dev_t dev, int wfm);
static int st_determine_generic(dev_t dev);
static int st_determine_density(dev_t dev, int rw);
static int st_get_density(dev_t dev);
static int st_set_density(dev_t dev);
static int st_loadtape(dev_t dev);
static int st_modeselect(dev_t dev);
static int st_handle_incomplete(struct scsi_tape *un);
static int st_wrongtapetype(struct scsi_tape *un);
static int st_check_error(struct scsi_tape *un);
static int st_handle_sense(struct scsi_tape *un);
static int st_handle_autosense(struct scsi_tape *un);
static int st_decode_sense(struct scsi_tape *un, int amt);
static int st_report_soft_errors(dev_t dev);

#ifdef STDEBUG
static void
st_debug_cmds(struct scsi_tape *un, int com, int count, int wait);
#endif /* STDEBUG */

/*
 *
 *	Autoconfiguration Routines
 *
 */

static int
stidentify(dev_info_t *dev)
{
	if (strcmp(ddi_get_name(dev), st_label) == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}


static int
stprobe(dev_info_t *devi)
{
	int instance;
	register struct scsi_device *devp;

	devp = (struct scsi_device *) ddi_get_driver_private(devi);
	instance = ddi_get_instance(devi);

	/*
	 * Keep a count of how many tapes we have for the
	 * Runout Routine.
	 */
	if (instance > st_max_instance)
		st_max_instance = instance;

	if (ddi_get_soft_state(st_state, instance) != NULL)
		return (DDI_PROBE_PARTIAL);


	/*
	 * Turn around and call probe routine to see whether
	 * we actually have a tape at this SCSI nexus.
	 */

	return (st_doprobe(devp, NULL_FUNC));
}

/*ARGSUSED*/
static int
stattach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	int instance;
	register struct scsi_device *devp;
	struct driver_minor_data *dmdp;
	register struct scsi_tape *un;

	devp  = (struct scsi_device *) ddi_get_driver_private(devi);
	instance = ddi_get_instance(devi);
	un = ddi_get_soft_state(st_state, instance);

	ST_DEBUG(devp, st_label, SCSI_DEBUG,
	    "stattach: instance=%x\n", instance);

	for (dmdp = st_minor_data; dmdp->name != NULL; dmdp++) {
		if (ddi_create_minor_node(devi, dmdp->name, dmdp->type,
		    (MTMINOR(instance)) | dmdp->minor,
		    DDI_NT_TAPE, NULL) == DDI_FAILURE) {

			ddi_remove_minor_node(devi, NULL);
			if (un) {
				cv_destroy(&un->un_clscv);
				cv_destroy(&un->un_sbuf_cv);
				if (un->un_sbufp) {
					freerbuf (un->un_sbufp);
				}
				if (un->un_mspl) {
					ddi_iopb_free((caddr_t) un->un_mspl);
				}
				scsi_free_consistent_buf(un->un_rqs_bp);
				scsi_destroy_pkt(un->un_rqs, NULL);
				ddi_soft_state_free(st_state, instance);
				devp->sd_private = (opaque_t) 0;
				devp->sd_sense =
					(struct scsi_extended_sense *) 0;

			}
			ddi_prop_remove_all(devi);
			return (DDI_FAILURE);
		}
	}

	/*
	 * Add a zero-length attribute to tell the world we support
	 * kernel ioctls (for layered drivers)
	 */
	(void) ddi_prop_create(DDI_DEV_T_NONE, devi, DDI_PROP_CANSLEEP,
	    DDI_KERNEL_IOCTL, NULL, 0);

	ddi_report_dev(devi);

#ifdef ARQ
	/*
	 * enable autorequest sense; keep the rq packet around in case
	 * the autorequest sense fails because of a busy condition
	 */
	un->un_arq_enabled =
	    ((scsi_ifsetcap(ROUTE, "auto-rqsense", 1, 1) == 1)? 1: 0);

	ST_DEBUG(devp, st_label, SCSI_DEBUG, "auto request sense %s\n",
		(un->un_arq_enabled ? "enabled" : "disabled"));
#endif

	st_known_tape_type(un);

	return (DDI_SUCCESS);
}

/*
 * stdetach:
 * we allow a detach if and only if:
 * - no tape is currently inserted
 * - tape position is at BOT or unknown (if it is not at BOT then a no rewind
 *   device was opened and we have to preserve state)
 */
/*ARGSUSED*/
static int
stdetach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	int instance;
	register struct scsi_device *devp;
	register struct scsi_tape *un;

	switch (cmd) {

	case DDI_DETACH:

		/*
		 * check if every instance can be unloaded before actually
		 * starting to unload this one; this prevents the needless
		 * detach/re-attach sequence
		 */
		for (instance = 0; instance < st_max_instance; instance++) {
			if ((un = (struct scsi_tape *)
			    ddi_get_soft_state(st_state, instance)) == NULL) {
				continue;
			}

			if (((un->un_dp->options & ST_UNLOADABLE) == 0) ||
			    (un->un_state != ST_STATE_CLOSED)) {
				/*
				 * we cannot unload some targets because the
				 * inquiry returns junk unless immediately
				 * after a reset
				 */
				ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
				    "cannot unload instance %x\n", instance);
				return (DDI_FAILURE);
			}

			/*
			 * if we are not at BOT then it is not safe to unload
			 */
			if (!(((un->un_fileno == 0) && (un->un_blkno == 0)) ||
			    (un->un_fileno < 0))) {
				ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
				    "cannot detach instance %x: ", instance);
				ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
				    "fileno=%x, blkno=%x\n",
				    un->un_fileno, un->un_blkno);
				return (DDI_FAILURE);
			}
		}

		/*
		 * Undo what we did in stattach & st_doprobe, freeing resources
		 * and removing things we installed.  The system
		 * framework guarantees we are not active with this devinfo
		 * node in any other entry points at this time.
		 */
		instance = ddi_get_instance(devi);

		if ((un = (struct scsi_tape *)
		    ddi_get_soft_state(st_state, instance)) == NULL) {
			return (DDI_FAILURE);
		} else {
			int err = 0;

			ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "stdetach: instance=%x, un=%x\n", instance, un);

			/*
			 * if the tape has been removed then we may unload;
			 * do a test unit ready and if it returns NOT READY
			 * then we assume that it is safe to unload.
			 * as a side effect, fileno may be set to -1 if the
			 * the test unit ready fails;
			 * also un_state may be set to non-closed, so reset it
			 */
			if (un->un_dev) {
				err = stcmd(un->un_dev, SCMD_TEST_UNIT_READY,
				    0, SYNC_CMD);
			}
			un->un_state = ST_STATE_CLOSED;
			ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "err=%x, un_status=%x, fileno=%x, blkno=%x\n",
			    err, un->un_status, un->un_fileno, un->un_blkno);

			/*
			 * check again:
			 * if we are not at BOT then it is not safe to unload
			 */
			if (!(((un->un_fileno == 0) && (un->un_blkno == 0)) ||
			    (un->un_fileno < 0))) {
				ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
				    "cannot detach: fileno=%x, blkno=%x\n",
				    un->un_fileno, un->un_blkno);
				return (DDI_FAILURE);
			}
		}

		/*
		 * now remove other data structures allocated in st_doprobe()
		 */
		ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "destroying/freeing\n");
		cv_destroy(&un->un_clscv);
		cv_destroy(&un->un_sbuf_cv);
		if (un->un_sbufp) {
			freerbuf (un->un_sbufp);
		}
		if (un->un_mspl) {
			ddi_iopb_free((caddr_t) un->un_mspl);
		}
		if (un->un_rqs) {
			scsi_free_consistent_buf(un->un_rqs_bp);
			scsi_destroy_pkt(un->un_rqs, NULL);

		}
		if (un->un_arq_enabled) {
			scsi_ifsetcap(ROUTE, "auto-rqsense", 1, 0);
		}
		devp = ST_SCSI_DEVP;
		ddi_soft_state_free(st_state, instance);
		devp->sd_private = (opaque_t) 0;
		devp->sd_sense = (struct scsi_extended_sense *) 0;

		ddi_prop_remove_all(devi);
		ddi_remove_minor_node(devi, NULL);
		ST_DEBUG(0, st_label, SCSI_DEBUG, "stdetach done\n");
		return (DDI_SUCCESS);

	default:
		ST_DEBUG(0, st_label, SCSI_DEBUG, "stdetach failed\n");
		return (DDI_FAILURE);
	}
}



/* ARGSUSED */
static int
stinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev;
	register struct scsi_tape *un;
	register int instance, error;
	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		dev = (dev_t) arg;
		instance = MTUNIT(dev);
		if ((un = ddi_get_soft_state(st_state, instance)) == NULL)
			return (DDI_FAILURE);
		*result = (void *) ST_DEVINFO;
		error = DDI_SUCCESS;
		break;
	case DDI_INFO_DEVT2INSTANCE:
		dev = (dev_t) arg;
		instance = MTUNIT(dev);
		*result = (void *)instance;
		error = DDI_SUCCESS;
		break;
	default:
		error = DDI_FAILURE;
	}
	return (error);
}

static int
st_doprobe(struct scsi_device *devp, int (*canwait)())
{
	struct scsi_pkt *rqpkt = 0;
	struct scsi_tape *un = 0;
	int km_flags = (canwait != NULL_FUNC)? KM_SLEEP : KM_NOSLEEP;
	int instance;
	int rval = DDI_PROBE_PARTIAL;
	struct buf *bp;

	/*
	 * Call the routine scsi_probe to do some of the dirty work.
	 * If the INQUIRY command succeeds, the field sd_inq in the
	 * device structure will be filled in.
	 */

	ST_DEBUG(devp, st_label, SCSI_DEBUG, "probing %d.%d\n",
		devp->sd_address.a_target, devp->sd_address.a_lun);

	switch (scsi_probe(devp, (int (*)()) canwait)) {

	case SCSIPROBE_EXISTS:
		if (devp->sd_inq->inq_dtype == DTYPE_SEQUENTIAL) {
			ST_DEBUG2(devp, st_label, SCSI_DEBUG,
			    "probe exists\n");
			break;
		}
		/* FALLTHROUGH */
	case SCSIPROBE_BUSY:
	case SCSIPROBE_NONCCS:
	case SCSIPROBE_NOMEM:
	case SCSIPROBE_NORESP:
	case SCSIPROBE_FAILURE:
	default:
		ST_DEBUG2(devp, st_label, SCSI_DEBUG,
		    "probe failure: nothing there\n");
		return (rval);
	}

	bp = scsi_alloc_consistent_buf(&devp->sd_address, (struct buf *) NULL,
	    SENSE_LENGTH, B_READ, canwait, NULL);
	if (!bp) {
		return (rval);
	}
	rqpkt = scsi_init_pkt(&devp->sd_address,
	    (struct scsi_pkt *) NULL, (opaque_t) bp, CDB_GROUP0, 1, 0,
	    PKT_CONSISTENT, canwait, NULL);
	if (!rqpkt) {
		goto error;
	}
	*((caddr_t *) &devp->sd_sense) = bp->b_un.b_addr;

	makecom_g0(rqpkt, devp, FLAG_NOPARITY,
	    SCMD_REQUEST_SENSE, 0, SENSE_LENGTH);


	/*
	 * The actual unit is present.
	 * Now is the time to fill in the rest of our info..
	 */
	instance = ddi_get_instance(devp->sd_dev);

	if (ddi_soft_state_zalloc(st_state, instance) != DDI_SUCCESS) {
		goto error;
	}
	un = ddi_get_soft_state(st_state, instance);

	un->un_sbufp = getrbuf (km_flags);

	(void) ddi_iopb_alloc(devp->sd_dev, (ddi_dma_lim_t *) 0, (u_int) MSIZE,
	    (caddr_t *) &un->un_mspl);

	if (!un->un_sbufp || !un->un_mspl) {
		if (un->un_mspl) {
			ddi_iopb_free((caddr_t) un->un_mspl);
		}
		ST_DEBUG2(devp, st_label, SCSI_DEBUG,
		    "probe partial failure: no space\n");
		goto error;
	}

	cv_init (&un->un_sbuf_cv, "st_sbuf", CV_DRIVER, devp->sd_lkarg);
	cv_init (&un->un_clscv, "st_c", CV_DRIVER, devp->sd_lkarg);

	un->un_fileno	= -1;
	rqpkt->pkt_time = st_io_time;
	rqpkt->pkt_comp = stintr;
	un->un_rqs	= rqpkt;
	un->un_sd	= devp;
	un->un_rqs_bp	= bp;

	ST_DEBUG2(devp, st_label, SCSI_DEBUG, "probe success\n");
	return (DDI_PROBE_SUCCESS);

error:
	if (bp) {
		scsi_free_consistent_buf(bp);
	}

	if (rqpkt) {
		scsi_destroy_pkt(un->un_rqs, NULL);
		devp->sd_sense = (struct scsi_extended_sense *) 0;
	}

	if (un) {
		if (un->un_sbufp) {
			freerbuf (un->un_sbufp);
		}
		ddi_soft_state_free(st_state, instance);
		devp->sd_private = (opaque_t) 0;
	}
	return (rval);
}

/*
 * Attach tape. The controller is there.
 * Called by scsi_make_device.
 * Attach device (boot time or load time, if loadable module).
 * Also called by stopen.
 */

static void
st_known_tape_type(struct scsi_tape *un)
{
	struct st_drivetype *dp;
	auto int found = 0;

	/*
	 * Determine type of tape controller.  Type is determined by
	 * checking the result of the earlier inquiry command and
	 * comparing vendor ids with strings in a table declared in stdef.h.
	 */

	for (dp = st_drivetypes; dp < &st_drivetypes[st_ndrivetypes]; dp++) {
		if (dp->length == 0)
			continue;
		if (bcmp(ST_INQUIRY->inq_vid,	 dp->vid, dp->length) == 0) {
			found = 1;
			break;
		}
	}

	if (!found) {
		found = (sizeof (struct st_drivetype)) + 44;
		dp = (struct st_drivetype *)
		    kmem_zalloc((size_t) found, KM_SLEEP);
		dp->name = (caddr_t) ((u_long) dp + sizeof (*dp));
		/*
		 * Make up a name
		 */
		bcopy("Vendor '", dp->name, 8);
		bcopy((caddr_t) ST_INQUIRY->inq_vid, &dp->name[8], 8);
		bcopy("' Product '", &dp->name[16], 11);
		bcopy((caddr_t) ST_INQUIRY->inq_pid, &dp->name[27], 16);
		dp->name[43] = '\'';
		/*
		 * 'clean' vendor and product strings of non-printing chars
		 */
		for (found = 0; found < 43; found++) {
			if (dp->name[found] < 040 || dp->name[found] > 0176)
				dp->name[found] = '.';
		}
	}
	/* Store tape drive characteristics. */
	un->un_dp = dp;
	un->un_status = 0;
	un->un_attached = 1;
	if ((dp->options & ST_NOPARITY) == 0)
		un->un_rqs->pkt_flags &= ~FLAG_NOPARITY;
	scsi_log(ST_DEVINFO, st_label, CE_NOTE, "?<%s>\n", dp->name);
}


/*
 *
 *
 * Regular Unix Entry points
 *
 *
 */


/* ARGSUSED */
static int
stopen(dev_t *dev_p, int flag, int otyp, cred_t *cred_p)
{
	register dev_t dev = *dev_p;
	int err;
	u_int resid;

	GET_SOFT_STATE(dev);

	/*
	 * validate that we are addressing a sensible unit
	 */
	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stopen dev 0x%x flag 0x%x\n", instance, flag);

	if (!un->un_attached) {
		mutex_enter (ST_MUTEX);
		st_known_tape_type(un);
		mutex_exit (ST_MUTEX);
		if (!un->un_attached)
			return (ENXIO);
	}

	/*
	 * Check for the case of the tape in the middle of closing.
	 * This isn't simply a check of the current state, because
	 * we could be in state of sensing with the previous state
	 * that of closing.
	 */

	mutex_enter (ST_MUTEX);
	if (IS_CLOSING(un)) {
		while (IS_CLOSING(un)) {
			cv_wait (&un->un_clscv, ST_MUTEX);
		}
	} else if (un->un_state != ST_STATE_CLOSED) {
		mutex_exit (ST_MUTEX);
		return (EBUSY);
	}

	/*
	 * record current dev
	 */

	un->un_dev = dev;


	/*
	 * Clean up after any errors left by 'last' close.
	 * This also handles the case of the initial open.
	 */

	un->un_laststate = un->un_state;
	un->un_state = ST_STATE_OPENING;
	un->un_bytes_xferred = 0;

	/*
	 * At this point we 'own' the device
	 */
	mutex_exit (ST_MUTEX);

	/*
	 * See whether this is a generic device that we haven't figured
	 * anything out about yet.
	 */

	if (un->un_dp->type == ST_TYPE_INVALID) {
		if (st_determine_generic(dev)) {
			un->un_state = ST_STATE_CLOSED;
			return (EIO);
		}
	}


	resid = un->un_err_resid;	/* save resid for status reporting */
	err = stcmd(dev, SCMD_TEST_UNIT_READY, 0, SYNC_CMD);
	un->un_err_resid = resid;	/* restore resid */

	if (err != 0) {
		if (err == EINTR) {
			un->un_laststate = un->un_state;
			un->un_state = ST_STATE_CLOSED;
			return (err);
		}
		/*
		 * Make sure the tape is ready
		 */
		un->un_fileno = -1;
		if (un->un_status != KEY_UNIT_ATTENTION) {
			un->un_laststate = un->un_state;
			un->un_state = ST_STATE_CLOSED;
			return (EIO);
		}
	}

	resid = un->un_err_resid;	/* save resid for status reporting */
	if (un->un_fileno < 0 && st_loadtape(dev)) {
		un->un_err_resid = resid;	/* restore resid */
		un->un_laststate = un->un_state;
		un->un_state = ST_STATE_CLOSED;
		return (EIO);
	}

	/*
	 * do a mode sense to pick up state of current write-protect,
	 */
	(void) stcmd(dev, SCMD_MODE_SENSE, MSIZE, SYNC_CMD);

	/*
	 * If we are opening the tape for writing, check
	 * to make sure that the tape can be written.
	 */

	if (flag & FWRITE) {
		err = 0;
		if (un->un_mspl->wp)  {
			un->un_status = KEY_WRITE_PROTECT;
			un->un_laststate = un->un_state;
			un->un_state = ST_STATE_CLOSED;
			/* restore resid for status reporting */
			un->un_err_resid = resid;
			return (EACCES);
		} else {
			un->un_read_only = 0;
		}
	} else {
		un->un_read_only = 1;
	}

	/*
	 * If we're opening the tape write-only, we need to
	 * write 2 filemarks on the HP 1/2 inch drive, to
	 * create a null file.
	 */
	if ((flag == FWRITE) && (un->un_dp->options & ST_REEL))
		un->un_fmneeded = 2;
	else if (flag == FWRITE)
		un->un_fmneeded = 1;
	else
		un->un_fmneeded = 0;

	ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "fmneeded = %x\n", un->un_fmneeded);

	/*
	 * Now this is sort of stupid, but we need to check
	 * whether or not, independent of doing any I/O,
	 * whether or not we can set the requested density
	 * unless the device being opened is the 'generic'
	 * device open (the 'lowest' density) device.
	 *
	 * If we can, fine. If not, we have to bounce the
	 * open with EIO. We use the B_WRITE flag here
	 * because in this case we are not searching for
	 * the right density- we are taking the user
	 * specified density and seeing whether or not
	 * setting that density (for writing) would
	 * work.
	 *
	 * Later on this might get done again.
	 */

	if ((un->un_fileno < 0 || (un->un_fileno == 0 && un->un_blkno == 0)) &&
	    MT_DENSITY(dev) != 0) {
		if (st_determine_density(dev, B_WRITE)) {
			/* restore resid for status reporting */
			un->un_err_resid = resid;
			un->un_status = KEY_ILLEGAL_REQUEST;
			un->un_laststate = un->un_state;
			un->un_state = ST_STATE_CLOSED;
			return (EIO);
		}
		/*
		 * Destroy the knowledge that we have 'determined'
		 * density so that a later read at BOT comes along
		 * does the right density determination.
		 */
		un->un_density_known = 0;
	}


	/* restore resid for status reporting */
	un->un_err_resid = resid;

	/*
	 * Okay, the tape is loaded and either at BOT or somewhere past.
	 * Mark the state such that any I/O or tape space operations
	 * will get/set the right density, etc..
	 */

	un->un_laststate = un->un_state;
	un->un_state = ST_STATE_OPEN_PENDING_IO;
	un->un_lastop = ST_OP_NIL;

	/*
	 *  Set test append flag if writing.
	 *  First write must check that tape is positioned correctly.
	 */
	un->un_test_append = (flag & FWRITE);


	return (0);
}


/* ARGSUSED */
static int
stclose(dev_t dev, int flag, int otyp, cred_t cred_p)
{
	int err = 0;
	int norew, count;

	GET_SOFT_STATE(dev);

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stclose dev 0x%x flag %d\n", dev, flag);

	/*
	 * set state to indicate that we are in process of closing
	 */

	un->un_laststate = un->un_state;
	un->un_state = ST_STATE_CLOSING;

	/*
	 * BSD behavior:
	 * a close always causes a silent span to the next file if we've hit
	 * an EOF (but not yet read across it).
	 */

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stclose1: fileno=%x, blkno=%x, un_eof=%x\n", un->un_fileno,
	    un->un_blkno, un->un_eof);


	if (BSD_BEHAVIOR && (un->un_eof == ST_EOF)) {
		if (un->un_fileno >= 0) {
			un->un_fileno++;
			un->un_blkno = 0;
		}
		un->un_eof = ST_NO_EOF;
	}

	/*
	 * rewinding?
	 */
	norew = (getminor(dev) & MT_NOREWIND);


	/*
	 * SVR4 behavior for skipping to next file:
	 *
	 * If we have not seen a filemark, space to the next file
	 *
	 * If we have already seen the filemark we are physically in the next
	 * file and we only increment the filenumber
	 */

	if (norew && SVR4_BEHAVIOR && (flag & FREAD) && (un->un_blkno != 0) &&
	    (un->un_lastop != ST_OP_WRITE)) {
		switch (un->un_eof) {
		case ST_NO_EOF:
			/*
			 * if we were reading and did not read the complete file
			 * skip to the next file, leaving the tape correctly
			 * positioned to read the first record of the next file
			 * Check first for REEL if we are at EOT by trying to
			 * read a block
			 */
			if ((un->un_dp->options & ST_REEL) &&
			    (un->un_blkno == 0)) {
				if (stcmd(dev, SCMD_SPACE, Blk(1), SYNC_CMD)) {
					err = EIO;
					break;
				}
				if (un->un_eof >= ST_EOF_PENDING) {
					un->un_eof = ST_EOT_PENDING;
					un->un_fileno += 1;
					un->un_blkno   = 0;
					break;
				}
			}
			if (stcmd(dev, SCMD_SPACE, Fmk(1), SYNC_CMD)) {
				err = EIO;
			} else {
				ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
				    "stclose2: fileno=%x,blkno=%x,un_eof=%x\n",
				    un->un_fileno, un->un_blkno, un->un_eof);
				un->un_eof = ST_NO_EOF;
			}
			break;

		case ST_EOF_PENDING:
		case ST_EOF:
			un->un_fileno += 1;
			un->un_blkno   = 0;
			un->un_eof = ST_NO_EOF;
			break;

		case ST_EOT:
		case ST_EOT_PENDING:
			/* nothing to do */
			break;
		}
	}


	/*
	 * For performance reasons (HP 88780), the driver should
	 * postpone writing the second tape mark until just before a file
	 * positioning ioctl is issued (e.g., rewind).	This means that
	 * the user must not manually rewind the tape because the tape will
	 * be missing the second tape mark which marks EOM.
	 * However, this small performance improvement is not worth the risk.
	 */

	/*
	 * We need to back up over the filemark we inadvertently popped
	 * over doing a read in between the two filemarks that constitute
	 * logical eot for 1/2" tapes. Note that ST_EOT_PENDING is only
	 * set while reading.
	 *
	 * If we happen to be at physical eot (ST_EOM) (writing case),
	 * the writing of filemark(s) will clear the ST_EOM state, which
	 * we don't want, so we save this state and restore it later.
	 */

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "flag=%x, fmneeded=%x, lastop=%x, eof=%x\n",
		flag, un->un_fmneeded, un->un_lastop, un->un_eof);

	if (un->un_eof == ST_EOT_PENDING) {
		if (norew) {
			if (stcmd(dev, SCMD_SPACE, Fmk((-1)), SYNC_CMD)) {
				err = EIO;
			} else {
				un->un_blkno = 0;
				un->un_eof = ST_EOT;
			}
		} else {
			un->un_eof = ST_NO_EOF;
		}

	/*
	 * Do we need to write a file mark?
	 *
	 * only write filemarks if there are fmks to be written and
	 *   - open for write (possibly read/write)
	 *   - the last operation was a write
	 * or:
	 *   -	opened for wronly
	 *   -	no data was written
	 */
	} else if ((un->un_fmneeded > 0) &&
	    (((flag & FWRITE) && (un->un_lastop == ST_OP_WRITE)) ||
	    ((flag == FWRITE) && (un->un_lastop == ST_OP_NIL)))) {

		/* save ST_EOM state */
		int was_at_eom = (un->un_eof == ST_EOM)? 1: 0;

		/*
		 * Note that we will write a filemark if we had opened
		 * the tape write only and no data was written, thus
		 * creating a null file.
		 *
		 * If the user already wrote one, we only have to write 1 more.
		 * If they wrote two, we don't have to write any.
		 */

		count = un->un_fmneeded;
		if (count > 0) {
			if (stcmd(dev, SCMD_WRITE_FILE_MARK,
			    count, SYNC_CMD)) {
				err = EIO;
			}
			if ((un->un_dp->options & ST_REEL) && norew) {
				if (stcmd(dev, SCMD_SPACE, Fmk((-1)),
				    SYNC_CMD)) {
					err = EIO;
				}
				un->un_eof = ST_NO_EOF;
				/* fix up block number */
				un->un_blkno = 0;
			}
		}

		/*
		 * If we aren't going to be rewinding, and we were at
		 * physical eot, restore the state that indicates we
		 * are at physical eot. Once you have reached physical
		 * eot, and you close the tape, the only thing you can
		 * do on the next open is to rewind. Access to trailer
		 * records is only allowed without closing the device.
		 */
		if (norew == 0 && was_at_eom)
			un->un_eof = ST_EOM;
	}

	/*
	 * report soft errors if enabled and available
	 */
	if (st_report_soft_errors_on_close &&
	    (un->un_dp->options & ST_SOFT_ERROR_REPORTING)) {
		(void) st_report_soft_errors(dev);
	}

	/*
	 * Do we need to rewind? Can we rewind?
	 */

	if (norew == 0 && un->un_fileno >= 0 && err == 0) {
		/*
		 * We'd like to rewind with the
		 * 'immediate' bit set, but this
		 * causes problems on some drives
		 * where subsequent opens get a
		 * 'NOT READY' error condition
		 * back while the tape is rewinding,
		 * which is impossible to distinguish
		 * from the condition of 'no tape loaded'.
		 *
		 * Also, for some targets, if you disconnect
		 * with the 'immediate' bit set, you don't
		 * actually return right away, i.e., the
		 * target ignores your request for immediate
		 * return.
		 *
		 * Instead, we'll fire off an async rewind
		 * command. We'll mark the device as closed,
		 * and any subsequent open will stall on
		 * the first TEST_UNIT_READY until the rewind
		 * completes.
		 *
		 */
		(void) stcmd(dev, SCMD_REWIND, 0, ASYNC_CMD);
	}

	/*
	 * clear up state
	 */

	un->un_laststate = un->un_state;
	un->un_state = ST_STATE_CLOSED;
	un->un_lastop = ST_OP_NIL;

	/*
	 * Signal anyone awaiting a close operation to complete.
	 */
	mutex_enter (ST_MUTEX);
	cv_signal (&un->un_clscv);
	mutex_exit (ST_MUTEX);

	/*
	 * any kind of error on closing causes all state to be tossed
	 */

	if (err && un->un_status != KEY_ILLEGAL_REQUEST) {
		un->un_density_known = 0;
		/* stintr already set un_fileno to -1 */
	}


	ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stclose3: fileno=%x, blkno=%x, un_eof=%x\n", un->un_fileno,
			    un->un_blkno, un->un_eof);
	return (err);
}

/*
 * These routines perform raw i/o operations.
 */

/* ARGSUSED */
static int
stread(dev_t dev, struct uio *uiop, cred_t *cred_p)
{
	return (strw(dev, uiop, B_READ));
}

/* ARGSUSED */
static int
stwrite(dev_t dev, struct uio *uiop, cred_t *cred_p)
{
	return (strw(dev, uiop, B_WRITE));
}

/*
 * Perform max. record blocking.  For variable-length devices:
 * if greater than 64KB -1, block into 64 KB -2 requests; otherwise,
 * let it through unmodified.
 * For fixed-length record devices: 63K is max (default minphys).
 */
static void
stminphys(struct buf *bp)
{
	register struct scsi_tape *un;

	un = ddi_get_soft_state(st_state, MTUNIT(bp->b_edev));

	if (un->un_dp->options & ST_VARIABLE) {
		if (bp->b_bcount > ST_MAXRECSIZE_VARIABLE)
			bp->b_bcount = ST_MAXRECSIZE_VARIABLE_LIMIT;
	} else {
		if (bp->b_bcount > ST_MAXRECSIZE_FIXED)
			bp->b_bcount = ST_MAXRECSIZE_FIXED;
	}

}

static int
strw(dev_t dev, struct uio *uio, int flag)
{
	register int rval, len = uio->uio_iov->iov_len;

	GET_SOFT_STATE(dev);

	if ((un->un_dp->options & ST_VARIABLE) == 0) {
		if (uio->uio_iov->iov_len & (un->un_dp->bsize-1)) {
			scsi_log(ST_DEVINFO, st_label, CE_WARN,
			    "%s: not modulo %d block size\n",
			    (flag == B_WRITE) ? "write": "read",
			    un->un_dp->bsize);
			return (EINVAL);
		}
	}

	rval = physio(ststrategy, (struct buf *)NULL,
		dev, flag, stminphys, uio);
	/*
	 * if we have hit logical EOT during this xfer and there is not a
	 * full residue, then set un_eof back  to ST_EOM to make sure that
	 * the user will see at least one zero write
	 * after this short write
	 */
	if (un->un_eof == ST_WRITE_AFTER_EOM &&
	    uio->uio_resid != len)
		un->un_eof = ST_EOM;
	return (rval);
}


static int
ststrategy(struct buf *bp)
{
	register struct scsi_tape *un;
	dev_t dev = bp->b_edev;

	/*
	 * validate arguments
	 */
	if ((un = ddi_get_soft_state(st_state, MTUNIT(bp->b_edev))) == NULL) {
		bp->b_flags |= B_ERROR;
		bp->b_resid = bp->b_bcount;
		bp->b_error = ENXIO;
		iodone(bp);
		return (0);
	}

	if (bp != un->un_sbufp) {
		char reading = bp->b_flags & B_READ;
		int wasopening = 0;

		/*
		 * Check for legal operations
		 */
		if (un->un_fileno < 0) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "strategy with un->un_fileno < 0\n");
			goto b_done_err;
		}


		/*
		 * Process this first. If we were reading, and we're pending
		 * logical eot, that means we've bumped one file mark too far.
		 */

		/*
		 * Recursion warning: stcmd will route back through here.
		 */
		if (un->un_eof == ST_EOT_PENDING) {
			if (stcmd(dev, SCMD_SPACE, Fmk((-1)), SYNC_CMD)) {
				un->un_fileno = -1;
				un->un_density_known = 0;
				goto b_done_err;
			}
			un->un_blkno = 0; /* fix up block number.. */
			un->un_eof = ST_EOT;
		}

		/*
		 * If we are in the process of opening, we may have to
		 * determine/set the correct density. We also may have
		 * to do a test_append (if QIC) to see whether we are
		 * in a position to append to the end of the tape.
		 *
		 * If we're already at logical eot, we transition
		 * to ST_NO_EOF. If we're at physical eot, we punt
		 * to the switch statement below to handle.
		 */

		if ((un->un_state == ST_STATE_OPEN_PENDING_IO) ||
		    (un->un_test_append && (un->un_dp->options & ST_QIC))) {

			if (un->un_state == ST_STATE_OPEN_PENDING_IO) {
				if (st_determine_density(dev, (int) reading)) {
					goto b_done_err;
				}
			}

			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "pending_io@fileno %d rw %d qic %d eof %d\n",
			    un->un_fileno, (int) reading,
			    (un->un_dp->options & ST_QIC)? 1: 0,
			    un->un_eof);

			if (!reading && un->un_eof != ST_EOM) {
				if (un->un_eof == ST_EOT) {
					un->un_eof = ST_NO_EOF;
				} else if (un->un_fileno > 0 &&
				    (un->un_dp->options & ST_QIC)) {
					/*
					 * st_test_append() will do it all
					 */
					st_test_append(bp);
					return (0);
				}
			}
			if (un->un_state == ST_STATE_OPEN_PENDING_IO)
				wasopening = 1;
			un->un_laststate = un->un_state;
			un->un_state = ST_STATE_OPEN;
		}


		/*
		 * Process rest of END OF FILE and END OF TAPE conditions
		 */

		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "un_eof=%x, wasopening=%x\n",
		    un->un_eof, wasopening);

		switch (un->un_eof) {
		case ST_EOM:
			/*
			 * This allows writes to proceed past physical
			 * eot. We'll *really* be in trouble if the
			 * user continues blindly writing data too
			 * much past this point (unwind the tape).
			 * Physical eot really means 'early warning
			 * eot' in this context.
			 *
			 * Every other write from now on will succeed
			 * (if sufficient  tape left).
			 * This write will return with resid == count
			 * but the next one should be successful
			 *
			 * Note that we only transition to logical EOT
			 * if the last state wasn't the OPENING state.
			 * We explicitly prohibit running up to physical
			 * eot, closing the device, and then re-opening
			 * to proceed. Trailer records may only be gotten
			 * at by keeping the tape open after hitting eot.
			 *
			 * Also note that ST_EOM cannot be set by reading-
			 * this can only be set during writing. Reading
			 * up to the end of the tape gets a blank check
			 * or a double-filemark indication (ST_EOT_PENDING),
			 * and we prohibit reading after that point.
			 *
			 */
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "EOM\n");
			if (wasopening == 0)
				/*
				 * this allows strw() to reset it back to
				 * ST_EOM to make sure that the application
				 * will see a zero write
				 */
				un->un_eof = ST_WRITE_AFTER_EOM;
			un->un_status = SUN_KEY_EOT;
			goto b_done;

		case ST_WRITE_AFTER_EOM:
		case ST_EOT:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "EOT\n");
			un->un_status = SUN_KEY_EOT;
			if (SVR4_BEHAVIOR && reading)
				goto b_done_err;

			if (reading) {
				goto b_done;
			}
			un->un_eof = ST_NO_EOF;
			break;

		case ST_EOF_PENDING:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "EOF PENDING\n");
			un->un_status = SUN_KEY_EOF;
			if (SVR4_BEHAVIOR) {
				un->un_eof = ST_EOF;
				goto b_done;
			}
			/* FALLTHROUGH */
		case ST_EOF:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "EOF\n");
			un->un_status = SUN_KEY_EOF;
			if (SVR4_BEHAVIOR)
				goto b_done_err;

			if (BSD_BEHAVIOR) {
				un->un_eof = ST_NO_EOF;
				un->un_fileno += 1;
				un->un_blkno   = 0;
			}

			if (reading) {
				ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
				    "now file %d (read)\n",
				    un->un_fileno);
				goto b_done;
			}
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "now file %d (write)\n", un->un_fileno);
			break;
		default:
			un->un_status = 0;
			break;
		}
	}

	bp->b_flags &= ~(B_DONE|B_ERROR);
	bp->av_forw = 0;
	bp->b_resid = 0;
	SET_BP_PKT(bp, 0);

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "ststrategy: cmd=0x%x  count=%d  resid=%d  flags=0x%x  pkt=0x%x\n",
		(int) bp->b_forw, bp->b_bcount,
		bp->b_resid, bp->b_flags, BP_PKT(bp));

	mutex_enter (ST_MUTEX);
	if (un->un_quef) {
		un->un_quel->av_forw = bp;
	} else
		un->un_quef = bp;
	un->un_quel = bp;
	if (un->un_runq == NULL)
		ststart(un);
	mutex_exit (ST_MUTEX);
	return (0);

b_done_err:
	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "ststragey: b_done_err\n");
	bp->b_flags |= B_ERROR;
	bp->b_error = EIO;
b_done:
	un->un_err_resid = bp->b_resid = bp->b_bcount;
	iodone(bp);
	return (0);
}



/*
 * this routine spaces forward over filemarks
 */
static int
space_fmks(dev_t dev, int count)
{
	int rval = 0;

	GET_SOFT_STATE(dev);

	/*
	 * the risk with doing only one space operation is that we
	 * may accidentily jump in old data
	 * the exabyte 8500 reading 8200 tapes cannot use KNOWS_EOD
	 * because the 8200 does not append a marker; in order not to
	 * sacrifice the fast file skip, we do a slow skip if the low
	 * density device has been opened
	 */

	if ((un->un_dp->options & ST_KNOWS_EOD) &&
	    !((un->un_dp->type == ST_TYPE_EXB8500 && MT_DENSITY(dev) == 0))) {
		if (stcmd(dev, SCMD_SPACE, Fmk(count), SYNC_CMD)) {
			rval = EIO;
		}
	} else {
		while (count > 0) {
			if (stcmd(dev, SCMD_SPACE, Fmk(1), SYNC_CMD)) {
				rval = EIO;
				break;
			}
			count -= 1;
			/*
			 * read a block to see if we have reached
			 * end of medium (double filemark for reel or
			 * medium error for others)
			 */
			if (count > 0) {
				if (stcmd(dev, SCMD_SPACE, Blk(1),
				    SYNC_CMD)) {
					rval = EIO;
					break;
				}
				if ((un->un_eof >= ST_EOF_PENDING) &&
				    (un->un_dp->options & ST_REEL)) {
					un->un_status = SUN_KEY_EOT;
					rval = EIO;
					break;
				} else if (IN_EOF(un)) {
					un->un_eof = ST_NO_EOF;
					un->un_fileno++;
					un->un_blkno = 0;
					count--;
				} else if (un->un_eof > ST_EOF) {
					rval = EIO;
					break;
				}

			}
		}
		un->un_err_resid = count;
	}
	return (rval);
}

/*
 * this routine spaces to EOM
 * it keeps track of the current filenumber and returns the
 * filenumber after the last successful space operation
 */
#define	MAX_SKIP	0x1000 /* somewhat arbitrary */

static int
find_eom(dev_t dev)
{
	int count, savefile;
	register struct scsi_tape *un;
	register int instance;

	instance = MTUNIT(dev);
	if ((un = ddi_get_soft_state(st_state, instance)) == NULL)
		return (-1);

	savefile = un->un_fileno;

	/*
	 * see if the drive is smart enough to do the skips in
	 * one operation; 1/2" use two filemarks
	 */
	if ((un->un_dp->options & ST_KNOWS_EOD) &&
	    !((un->un_dp->type == ST_TYPE_EXB8500 && MT_DENSITY(dev) == 0))) {
		count = MAX_SKIP;
	} else {
		count = 1;
	}

	while (stcmd(dev, SCMD_SPACE, Fmk(count), SYNC_CMD) == 0) {
		savefile = un->un_fileno;
		/*
		 * If we're not EOM smart,  space a record
		 * to see whether we're now in the slot between
		 * the two sequential filemarks that logical
		 * EOM consists of (REEL) or hit nowhere land
		 * (8mm).
		 */
		if (count == 1) {
			/*
			 * no fast skipping, check a record
			 */
			if (stcmd(dev, SCMD_SPACE, Blk((1)), SYNC_CMD))
				break;
			else if ((un->un_eof >= ST_EOF_PENDING) &&
			    (un->un_dp->options & ST_REEL)) {
				un->un_status = KEY_BLANK_CHECK;
				un->un_fileno++;
				un->un_blkno = 0;
				break;
			} else if (IN_EOF(un)) {
				un->un_eof = ST_NO_EOF;
				un->un_fileno++;
				un->un_blkno = 0;
			} else if (un->un_eof > ST_EOF) {
				break;
			}
		}
		else
			savefile = un->un_fileno;
	}

	if (un->un_dp->options & ST_KNOWS_EOD) {
		savefile = un->un_fileno;
	}
	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "find_eom: %x\n", savefile);
	return (savefile);
}


/*
 * this routine is frequently used in ioctls below;
 * it determines whether we know the density and if not will
 * determine it
 * if we have written the tape before, one or more filemarks are written
 *
 * depending on the stepflag, the head is repositioned to where it was before
 * the filemarks were written in order not to confuse step counts
 */
#define	STEPBACK    0
#define	NO_STEPBACK 1

static int
check_density_or_wfm(dev_t dev, int wfm, int mode, int stepflag)
{

	GET_SOFT_STATE(dev);

	/*
	 * If we don't yet know the density of the tape we have inserted,
	 * we have to either unconditionally set it (if we're 'writing'),
	 * or we have to determine it. As side effects, check for any
	 * write-protect errors, and for the need to put out any file-marks
	 * before positioning a tape.
	 *
	 * If we are going to be spacing forward, and we haven't determined
	 * the tape density yet, we have to do so now...
	 */
	if (un->un_state == ST_STATE_OPEN_PENDING_IO) {
		if (st_determine_density(dev, mode)) {
			return (EIO);
		}
		/*
		 * Presumably we are at BOT. If we attempt to write, it will
		 * either work okay, or bomb. We don't do a st_test_append
		 * unless we're past BOT.
		 */
		un->un_laststate = un->un_state;
		un->un_state = ST_STATE_OPEN;
	} else if (un->un_fmneeded > 0 ||
			(un->un_lastop == ST_OP_WRITE && wfm)) {
		int blkno = un->un_blkno;
		int fileno = un->un_fileno;

		/*
		 * We need to write one or two filemarks.
		 * In the case of the HP, we need to
		 * position the head between the two
		 * marks.
		 */
		if (un->un_fmneeded > 0) {
			wfm = un->un_fmneeded;
			un->un_fmneeded = 0;
		}

		if (st_write_fm(dev, wfm)) {
			un->un_fileno = -1;
			un->un_density_known = 0;
			return (EIO);
		}

		if (stepflag == STEPBACK) {
			if (stcmd(dev, SCMD_SPACE, Fmk((-wfm)), SYNC_CMD)) {
				return (EIO);
			}
			un->un_blkno = blkno;
			un->un_fileno = fileno;
		}
	}

	/*
	 * Whatever we do at this point clears the state of the eof flag.
	 */

	un->un_eof = ST_NO_EOF;


	/*
	 * If writing, let's check that we're positioned correctly
	 * at the end of tape before issuing the next write.
	 */
	if (!un->un_read_only) {
		un->un_test_append = 1;
	}
	return (0);
}

/*
 * This routine implements the ioctl calls.  It is called
 * from the device switch at normal priority.
 */
/*ARGSUSED*/
static int
stioctl(dev_t dev, int cmd, int arg, int flag, cred_t *cred_p, int *rval_p)
{
	struct mtop *mtop, local;
	int savefile, tmp, rval;

	GET_SOFT_STATE(dev);
	/*
	 * first and foremost, handle any ST_EOT_PENDING cases.
	 * That is, if a logical eot is pending notice, notice it.
	 */


	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stioctl: fileno=%x, blkno=%x, un_eof=%x\n",
	    un->un_fileno, un->un_blkno, un->un_eof);

	if (un->un_eof == ST_EOT_PENDING) {
		int resid = un->un_err_resid;
		u_char status = un->un_status;
		u_char lastop = un->un_lastop;

		if (stcmd(dev, SCMD_SPACE, Fmk((-1)), SYNC_CMD)) {
			return (EIO);
		}
		un->un_lastop = lastop; /* restore last operation */
		if (status == SUN_KEY_EOF)
			un->un_status = SUN_KEY_EOT;
		else
			un->un_status = status;
		un->un_err_resid  = resid;
		un->un_err_blkno = un->un_blkno = 0; /* fix up block number */
		un->un_eof = ST_EOT;	/* now we're at logical eot */
	}

	/*
	 * now, handle the rest of the situations
	 */

	if (cmd == MTIOCGET) {
		/* Get tape status */
		struct mtget mtg_local;
		struct mtget *mtget = &mtg_local;
		bzero ((caddr_t) mtget, sizeof (struct mtget));
		mtget->mt_erreg = un->un_status;
		mtget->mt_resid = un->un_err_resid;
		mtget->mt_dsreg = un->un_retry_ct;
		mtget->mt_fileno = un->un_err_fileno;
		mtget->mt_blkno = un->un_err_blkno;
		mtget->mt_type = un->un_dp->type;
		mtget->mt_flags = MTF_SCSI | MTF_ASF;
		if (un->un_dp->options & ST_REEL) {
			mtget->mt_flags |= MTF_REEL;
			mtget->mt_bf = 20;
		} else {				/* 1/4" cartridges */
			switch (mtget->mt_type) {
			/* Emulex cartridge tape */
			case MT_ISMT02:
				mtget->mt_bf = 40;
				break;
			default:
				mtget->mt_bf = 126;
				break;
			}
		}
		un->un_status = 0;		/* Reset status */
		un->un_err_resid = 0;
		tmp = sizeof (struct mtget);
		if (ddi_copyout((caddr_t) mtget, (caddr_t) arg, tmp, flag))
			return (EFAULT);
		else
			return (0);
	}

	/*
	 * Run a generic USCSI command
	 */
	if (cmd == USCSICMD) {
		struct uscsi_cmd ucmd;
		int i;
		enum uio_seg uioseg;

		if (ddi_copyin((caddr_t)arg, (caddr_t)&ucmd,
		    sizeof (ucmd), flag)) {
			return (EFAULT);
		}
		uioseg = (flag & FKIOCTL) ? UIO_SYSSPACE : UIO_USERSPACE;
		i = stioctl_cmd(dev, &ucmd, uioseg, uioseg);
		if (ddi_copyout((caddr_t)&ucmd, (caddr_t)arg,
		    sizeof (ucmd), flag)) {
			if (i != 0) {
				return (EFAULT);
			}
		}
		return (i);
	}

	if (cmd != MTIOCTOP) {
		return (ENOTTY);
	}

	mtop = &local;
	if (ddi_copyin((caddr_t) arg, (caddr_t) mtop,
	    sizeof (struct mtop), flag))
		return (EFAULT);


	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stioctl: mt_op=%x\n", mtop->mt_op);
	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "fileno=%x, blkno=%x, un_eof=%x\n", un->un_fileno, un->un_blkno,
	    un->un_eof);

	rval = 0;
	un->un_status = 0;

	switch (mtop->mt_op) {
	case MTERASE:
		/*
		 * MTERASE rewinds the tape, erase it completely, and returns
		 * to the beginning of the tape
		 */
		if (un->un_dp->options & ST_REEL)
			un->un_fmneeded = 2;

		if (un->un_mspl->wp || un->un_read_only) {
			un->un_status = KEY_WRITE_PROTECT;
			un->un_err_resid = mtop->mt_count;
			un->un_err_fileno = un->un_fileno;
			un->un_err_blkno = un->un_blkno;
			return (EACCES);
		}
		if (check_density_or_wfm(dev, 1, B_WRITE, NO_STEPBACK) ||
		    stcmd(dev, SCMD_REWIND, 0, SYNC_CMD) ||
		    stcmd(dev, SCMD_ERASE, 0, SYNC_CMD)) {
			un->un_fileno = -1;
			rval = EIO;
		} else {
			/* QIC and helical scan rewind after erase */
			if (un->un_dp->options & ST_REEL)
				(void) stcmd(dev, SCMD_REWIND, 0, ASYNC_CMD);
		}
		break;

	case MTWEOF:
		/*
		 * write an end-of-file record
		 */
		if (un->un_mspl->wp || un->un_read_only) {
			un->un_status = KEY_WRITE_PROTECT;
			un->un_err_resid = mtop->mt_count;
			un->un_err_fileno = un->un_fileno;
			un->un_err_blkno = un->un_blkno;
			return (EACCES);
		}
		if (mtop->mt_count == 0)
			return (0);

		un->un_eof = ST_NO_EOF;

		if (!un->un_read_only) {
			un->un_test_append = 1;
		}

		if (un->un_state == ST_STATE_OPEN_PENDING_IO) {
			if (st_determine_density(dev, B_WRITE))
				return (EIO);
		}

		if (st_write_fm(dev, (int) mtop->mt_count)) {
			/*
			 * Failure due to something other than illegal
			 * request results in loss of state (stintr).
			 */
			rval = EIO;
		}
		break;

	case MTRETEN:
		/*
		 * retension the tape
		 * only for cartridge tape
		 */
		if ((un->un_dp->options & ST_QIC) == 0)
		    return (ENOTTY);

		if (check_density_or_wfm(dev, 1, 0, NO_STEPBACK) ||
		    stcmd(dev, SCMD_LOAD, 3, SYNC_CMD)) {
			un->un_fileno = -1;
			rval = EIO;
		}
		break;

	case MTREW:
		/*
		 * rewind  the tape
		 */
		if (check_density_or_wfm(dev, 1, 0, NO_STEPBACK)) {
			return (EIO);
		}
		(void) stcmd(dev, SCMD_REWIND, 0, SYNC_CMD);
		break;

	case MTOFFL:
		/*
		 * rewinds, and, if appropriate, takes the device offline by
		 * unloading the tape
		 */
		if (check_density_or_wfm(dev, 1, 0, NO_STEPBACK)) {
			return (EIO);
		}
		(void) stcmd(dev, SCMD_REWIND, 0, SYNC_CMD);
		(void) stcmd(dev, SCMD_LOAD, 0, SYNC_CMD);
		un->un_eof = ST_NO_EOF;
		break;

	case MTNOP:
		un->un_status = 0;		/* Reset status */
		un->un_err_resid = 0;
		break;

	case MTEOM:
		/*
		 * positions the tape at a location just after the last file
		 * written on the tape. For cartridge and 8 mm, this after
		 * the last file mark; for reel, this is inbetween the two
		 * last 2 file marks
		 */
		if (un->un_eof >= ST_EOT) {
			/*
			 * If the command wants to move to logical end
			 * of media, and we're already there, we're done.
			 * If we were at logical eot, we reset the state
			 * to be *not* at logical eot.
			 *
			 * If we're at physical or logical eot, we prohibit
			 * forward space operations (unconditionally).
			 */
			return (0);
		}

		if (check_density_or_wfm(dev, 1, B_READ, NO_STEPBACK)) {
			return (EIO);
		}

		/*
		 * find_eom() returns the last fileno we knew about;
		 */
		savefile = find_eom(dev);

		if (un->un_status != KEY_BLANK_CHECK) {
			un->un_fileno = -1;
			rval = EIO;
		} else {
			/*
			 * For 1/2" reel tapes assume logical EOT marked
			 * by two file marks or we don't care that we may
			 * be extending the last file on the tape.
			 */
			if (un->un_dp->options & ST_REEL) {
				if (stcmd(dev, SCMD_SPACE, Fmk((-1)),
				    SYNC_CMD)) {
					un->un_fileno = -1;
					rval = EIO;
					break;
				}
				/*
				 * Fix up the block number.
				 */
				un->un_blkno = 0;
				un->un_err_blkno = 0;
			}
			un->un_err_resid = 0;
			un->un_fileno = savefile;
			un->un_eof = ST_EOT;
		}
		un->un_status = 0;
		break;

	case MTFSF:
		/*
		 * forward space over filemark
		 *
		 * For ASF we allow a count of 0 on fsf which means
		 * we just want to go to beginning of current file.
		 * Equivalent to "nbsf(0)" or "bsf(1) + fsf".
		 * Allow stepping over double fmk with reel
		 */
		if ((un->un_eof >= ST_EOT) && (mtop->mt_count > 0) &&
		    ((un->un_dp->options & ST_REEL) == 0)) {
			/* we're at EOM */
			un->un_err_resid = mtop->mt_count;
			un->un_status = KEY_BLANK_CHECK;
			return (EIO);
		}

		/*
		 * physical tape position may not be what we've been
		 * telling the user; adjust the request accordingly
		 */
		if (mtop->mt_count && IN_EOF(un)) {
			un->un_fileno++;
			un->un_blkno = 0;
			/*
			 * For positive direction case, we're now covered.
			 * For zero or negative direction, we're covered
			 * (almost)
			 */
			mtop->mt_count--;
		}

		if (check_density_or_wfm(dev, 1, B_READ, STEPBACK)) {
			return (EIO);
		}


		/*
		 * Forward space file marks.
		 * We leave ourselves at block zero
		 * of the target file number.
		 */
		if (mtop->mt_count < 0) {
			mtop->mt_count = -mtop->mt_count;
			mtop->mt_op = MTNBSF;
			goto bspace;
		}
fspace:
		if ((tmp = mtop->mt_count) == 0) {
			if (un->un_blkno == 0) {
				un->un_err_resid = 0;
				un->un_err_fileno = un->un_fileno;
				un->un_err_blkno = un->un_blkno;
				break;
			} else if (un->un_fileno == 0) {
				rval = stcmd(dev, SCMD_REWIND, 0, SYNC_CMD);
			} else if (un->un_dp->options & ST_BSF) {
				rval = (stcmd(dev, SCMD_SPACE, Fmk((-1)),
				    SYNC_CMD) ||
				    stcmd(dev, SCMD_SPACE, Fmk(1), SYNC_CMD));
			} else {
				tmp = un->un_fileno;
				rval = (stcmd(dev, SCMD_REWIND, 0, SYNC_CMD) ||
				    stcmd(dev, SCMD_SPACE, Fmk(tmp),
				    SYNC_CMD));
			}
			if (rval) {
				un->un_fileno = -1;
				rval = EIO;
			}
		} else {
			rval = space_fmks(dev, tmp);
		}

		if (mtop->mt_op == MTBSF && rval != EIO) {
			/*
			 * we came here with a count < 0; we now need
			 * to skip back to end up before the filemark
			 */
			mtop->mt_count = 1;
			goto bspace;
		}
		break;


	case MTFSR:
		/*
		 * forward space to inter-record gap
		 *
		 */
		if (mtop->mt_count == 0) {
			return (0);
		}
		if ((un->un_eof >= ST_EOT) && (mtop->mt_count > 0)) {
			/* we're at EOM */
			un->un_err_resid = mtop->mt_count;
			un->un_status = KEY_BLANK_CHECK;
			return (EIO);
		}

		/*
		 * physical tape position may not be what we've been
		 * telling the user; adjust the position accordingly
		 */
		if (mtop->mt_count && IN_EOF(un)) {
			int blkno = un->un_blkno;
			int fileno = un->un_fileno;
			u_char lastop = un->un_lastop;
			if (stcmd(dev, SCMD_SPACE, Fmk((-1)), SYNC_CMD) == -1)
				return (EIO);
			un->un_blkno = blkno;
			un->un_fileno = fileno;
			un->un_lastop = lastop;
		}

		if (check_density_or_wfm(dev, 1, B_READ, STEPBACK)) {
			return (EIO);
		}

space_records:
		tmp = un->un_blkno + mtop->mt_count;
		if (tmp == un->un_blkno) {
			un->un_err_resid = 0;
			un->un_err_fileno = un->un_fileno;
			un->un_err_blkno = un->un_blkno;
			break;
		} else if (un->un_blkno < tmp ||
		    (un->un_dp->options & ST_BSR)) {
			/*
			 * If we're spacing forward, or the device can
			 * backspace records, we can just use the SPACE
			 * command.
			 */
			tmp = tmp - un->un_blkno;
			if (stcmd(dev, SCMD_SPACE, Blk(tmp), SYNC_CMD)) {
				rval = EIO;
			} else if (un->un_eof >= ST_EOF_PENDING) {
				/*
				 * check if we hit BOT/EOT
				 */
				if (tmp < 0 && un->un_eof == ST_EOM) {
					un->un_status = SUN_KEY_BOT;
					un->un_eof = ST_NO_EOF;
				} else if (tmp < 0 && un->un_eof ==
				    ST_EOF_PENDING) {
					int residue = un->un_err_resid;
					/*
					 * we skipped over a filemark
					 * and need to go forward again
					 */
					if (stcmd(dev, SCMD_SPACE, Fmk(1),
					    SYNC_CMD)) {
						rval = EIO;
					}
					un->un_err_resid = residue;
				}
				if (rval == 0)
					rval = EIO;
			}
		} else {
			/*
			 * else we rewind, space forward across filemarks to
			 * the desired file, and then space records to the
			 * desired block.
			 */

			int t = un->un_fileno;	/* save current file */

			if (tmp < 0) {
				/*
				 * Wups - we're backing up over a filemark
				 */
				if (un->un_blkno != 0 &&
				    (stcmd(dev, SCMD_REWIND, 0, SYNC_CMD) ||
				    stcmd(dev, SCMD_SPACE, Fmk(t), SYNC_CMD)))
					un->un_fileno = -1;
				un->un_err_resid = -tmp;
				if (un->un_fileno == 0 && un->un_blkno == 0) {
					un->un_status = SUN_KEY_BOT;
					un->un_eof = ST_NO_EOF;
				} else if (un->un_fileno > 0) {
					un->un_status = SUN_KEY_EOF;
					un->un_eof = ST_NO_EOF;
				}
				un->un_err_fileno = un->un_fileno;
				un->un_err_blkno = un->un_blkno;
				rval = EIO;
			} else if (stcmd(dev, SCMD_REWIND, 0, SYNC_CMD) ||
				    stcmd(dev, SCMD_SPACE, Fmk(t), SYNC_CMD) ||
				    stcmd(dev, SCMD_SPACE, Blk(tmp), SYNC_CMD))
			{
				un->un_fileno = -1;
				rval = EIO;
			}
		}
		break;


	case MTBSF:
		/*
		 * backward space of file filemark (1/2" and 8mm)
		 * tape position will end on the beginning of tape side
		 * of the desired file mark
		 */
		if ((un->un_dp->options & ST_BSF) == 0) {
			return (ENOTTY);
		}

		/*
		 * If a negative count (which implies a forward space op)
		 * is specified, and we're at logical or physical eot,
		 * bounce the request.
		 */

		if (un->un_eof >= ST_EOT && mtop->mt_count < 0) {
			un->un_err_resid = mtop->mt_count;
			un->un_status = SUN_KEY_EOT;
			return (EIO);
		}
		/*
		 * physical tape position may not be what we've been
		 * telling the user; adjust the request accordingly
		 */
		if (mtop->mt_count && IN_EOF(un)) {
			un->un_fileno++;
			un->un_blkno = 0;
			if (mtop->mt_count < 0) {
				mtop->mt_count--;
			} else if (mtop->mt_count == 0) {
				/*
				 * For all cases here, this means move
				 * to block zero of the current (physical)
				 * file.
				 */
				mtop->mt_count = 1;
				mtop->mt_op = MTNBSF;
				goto mtnbsf;
			} else if (mtop->mt_count > 0) {
				mtop->mt_count++;
			}
		}

		if (check_density_or_wfm(dev, 1, 0, STEPBACK)) {
			return (EIO);
		}

		if (mtop->mt_count <= 0) {
			/*
			 * for a negative count, we need to step forward
			 * first and then step back again
			 */
			mtop->mt_count = -mtop->mt_count+1;
			goto fspace;
		}

bspace:
	{
		/*
		 * Backspace files (MTNBSF):
		 *
		 *	For tapes that can backspace, backspace
		 *	count+1 filemarks and then run forward over
		 *	a filemark
		 *
		 *	For tapes that can't backspace,
		 *		calculate desired filenumber
		 *		(un->un_fileno - count), rewind,
		 *		and then space forward this amount
		 *
		 * Backspace filemarks (MTBSF)
		 *
		 *	For tapes that can backspace, backspace count
		 *	filemarks
		 *
		 *	For tapes that can't backspace, calculate
		 *	desired filenumber (un->un_fileno - count),
		 *	add 1, rewind, space forward this amount,
		 *	and mark state as ST_EOF_PENDING appropriately.
		 */
		int skip_cnt, end_at_eof;

		if (mtop->mt_op == MTBSF)
			end_at_eof = 1;
		else
			end_at_eof = 0;

		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "bspace: mt_op=%x, count=%x, fileno=%x, blkno=%x\n",
		    mtop->mt_op, mtop->mt_count, un->un_fileno, un->un_blkno);

		/*
		 * Handle the simple case of BOT
		 * playing a role in these cmds.
		 * We do this by calculating the
		 * ending file number. If the ending
		 * file is < BOT, rewind and set an
		 * error and mark resid appropriately.
		 * If we're backspacing a file (not a
		 * filemark) and the target file is
		 * the first file on the tape, just
		 * rewind.
		 */

		tmp = un->un_fileno - mtop->mt_count;
		if ((end_at_eof && tmp < 0) || (end_at_eof == 0 && tmp <= 0)) {
			if (stcmd (dev, SCMD_REWIND, 0, SYNC_CMD)) {
				rval = EIO;
			}
			if (tmp < 0) {
				rval = EIO;
				un->un_err_resid = -tmp;
				un->un_status = SUN_KEY_BOT;
			}
			break;
		}

		if (un->un_dp->options & ST_BSF) {
			skip_cnt = 1 - end_at_eof;
			/*
			 * If we are going to end up at the beginning
			 * of the file, we have to space one extra file
			 * first, and then space forward later.
			 */
			tmp = -(mtop->mt_count + skip_cnt);
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "skip_cnt=%x, tmp=%x\n", skip_cnt, tmp);
			if (stcmd(dev, SCMD_SPACE, Fmk(tmp), SYNC_CMD)) {
				rval = EIO;
			}
		} else {
			if (stcmd(dev, SCMD_REWIND, 0, SYNC_CMD)) {
				rval = EIO;
			} else {
				skip_cnt = tmp + end_at_eof;
			}
		}

		/*
		 * If we have to space forward, do so...
		 */
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "space forward skip_cnt=%x, rval=%x\n", skip_cnt, rval);
		if (rval == 0 && skip_cnt) {
			if (stcmd(dev, SCMD_SPACE, Fmk(skip_cnt), SYNC_CMD)) {
				rval = EIO;
			} else if (end_at_eof) {
				/*
				 * If we had to space forward, and we're
				 * not a tape that can backspace, mark state
				 * as if we'd just seen a filemark during a
				 * a read.
				 */
				if ((un->un_dp->options & ST_BSF) == 0) {
					un->un_eof = ST_EOF_PENDING;
					un->un_fileno -= 1;
					un->un_blkno = INF;
				}
			}
		}

		if (rval)
			un->un_fileno = -1;
		break;
	}

	case MTNBSF:
		/*
		 * backward space file to beginning of file
		 *
		 * If a negative count (which implies a forward space op)
		 * is specified, and we're at logical or physical eot,
		 * bounce the request.
		 */

		if (un->un_eof >= ST_EOT && mtop->mt_count < 0) {
			un->un_err_resid = mtop->mt_count;
			un->un_status = SUN_KEY_EOT;
			return (EIO);
		}
		/*
		 * physical tape position may not be what we've been
		 * telling the user; adjust the request accordingly
		 */
		if (mtop->mt_count && IN_EOF(un)) {
			un->un_fileno++;
			un->un_blkno = 0;
			if (mtop->mt_count < 0) {
				mtop->mt_count--;
			} else if (mtop->mt_count == 0) {
				/*
				 * For all cases here, this means move
				 * to block zero of the current (physical)
				 * file.
				 */
				mtop->mt_count = 1;
			} else if (mtop->mt_count > 0) {
				mtop->mt_count++;
			}
		}

		if (check_density_or_wfm(dev, 1, 0, STEPBACK)) {
			return (EIO);
		}

mtnbsf:
		if (mtop->mt_count <= 0) {
			mtop->mt_op = MTFSF;
			mtop->mt_count = -mtop->mt_count;
			goto fspace;
		}
		goto bspace;

	case MTBSR:
		/*
		 * backward space into inter-record gap
		 *
		 * If a negative count (which implies a forward space op)
		 * is specified, and we're at logical or physical eot,
		 * bounce the request.
		 */
		if (un->un_eof >= ST_EOT && mtop->mt_count < 0) {
			un->un_err_resid = mtop->mt_count;
			un->un_status = SUN_KEY_EOT;
			return (EIO);
		}

		if (mtop->mt_count == 0) {
			return (0);
		}

		/*
		 * physical tape position may not be what we've been
		 * telling the user; adjust the position accordingly.
		 * bsr can not skip filemarks and continue to skip records
		 * therefore if we are logically before the filemark but
		 * physically at the EOT side of the filemark, we need to step
		 * back; this allows fsr N where N > number of blocks in file
		 * followed by bsr 1 to position at the beginning of  last block
		 */
		if (IN_EOF(un)) {
			int blkno = un->un_blkno;
			int fileno = un->un_fileno;
			u_char lastop = un->un_lastop;
			if (stcmd(dev, SCMD_SPACE, Fmk((-1)), SYNC_CMD) == -1)
				return (EIO);
			un->un_blkno = blkno;
			un->un_fileno = fileno;
			un->un_lastop = lastop;
		}

		un->un_eof = ST_NO_EOF;

		if (check_density_or_wfm(dev, 1, 0, STEPBACK)) {
			return (EIO);
		}

		mtop->mt_count = -mtop->mt_count;
		goto space_records;

	default:
		rval = ENOTTY;
	}

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stioctl: fileno=%x, blkno=%x, un_eof=%x\n", un->un_fileno,
	    un->un_blkno, un->un_eof);

	if (un->un_fileno < 0)
		un->un_density_known = 0;
	return (rval);
}


/*
 * Run a command for uscsi ioctl.
 * cdbspace is address space of cdb.
 * dataspace is address space of the uscsi data buffer.
 */
static int
stioctl_cmd(dev_t dev, struct uscsi_cmd *ucmd,
	enum uio_seg cdbspace, enum uio_seg dataspace)
{
	struct buf *bp;
	struct uscsi_cmd *kcmd;
	caddr_t kcdb;
	int flag;
	int err;
	char *sync_cap_str;

	GET_SOFT_STATE(dev);

	/*
	 * Is this a request to reset the bus?
	 * If so, we need go no further.
	 */
	if (ucmd->uscsi_flags & (USCSI_RESET|USCSI_RESET_ALL)) {
		flag = ((ucmd->uscsi_flags & USCSI_RESET_ALL)) ?
			RESET_ALL : RESET_TARGET;
		err = (scsi_reset(ROUTE, flag)) ? 0 : 1;
		ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
			"reset %s %s\n",
			(flag == RESET_ALL) ? "all" : "target",
			(err == 0) ? "ok" : "failed");
		return (err);
	}

	/*
	 * In order to not worry about where the uscsi structure
	 * or cdb it points to came from, we kmem_alloc copies
	 * of them here.  This will allow reference to the data
	 * they contain long after this process has gone to
	 * sleep and its kernel stack has been unmapped, etc.
	 */

	kcdb = kmem_alloc((size_t) ucmd->uscsi_cdblen, KM_SLEEP);
	if (cdbspace == UIO_SYSSPACE) {
		bcopy(ucmd->uscsi_cdb, kcdb, ucmd->uscsi_cdblen);
	} else {
		if (copyin(ucmd->uscsi_cdb, kcdb,
				(u_int) ucmd->uscsi_cdblen)) {
			kmem_free(kcdb, (size_t) ucmd->uscsi_cdblen);
			return (EFAULT);
		}
	}

	kcmd = kmem_alloc(sizeof (struct uscsi_cmd), KM_SLEEP);
	bcopy((caddr_t) ucmd, (caddr_t) kcmd, sizeof (struct uscsi_cmd));
	kcmd->uscsi_cdb = kcdb;

	flag = (kcmd->uscsi_flags & USCSI_READ) ? B_READ : B_WRITE;

	if (DEBUGGING) {
		clean_print(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "uscsi cdb", kcdb, kcmd->uscsi_cdblen);
		if (kcmd->uscsi_buflen) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			"uscsi %s of %d bytes %s %s space\n",
			MTUNIT(dev),
			(flag == B_READ) ? "read" : "write",
			kcmd->uscsi_buflen,
			(flag == B_READ) ? "to" : "from",
			(dataspace == UIO_SYSSPACE) ? "system" : "user");
		}
	}

	/*
	 * Get buffer resources...
	 */
	mutex_enter (ST_MUTEX);
	while (un->un_sbuf_busy)
		cv_wait(&un->un_sbuf_cv, ST_MUTEX);
	un->un_sbuf_busy = 1;
	mutex_exit (ST_MUTEX);

	bp = un->un_sbufp;

	/*
	 * Force asynchronous mode, if necessary.
	 */
	if (ucmd->uscsi_flags & USCSI_ASYNC) {
		sync_cap_str = scsi_capstrings[SCSI_CAP_SYNCHRONOUS];
		if (scsi_ifgetcap(ROUTE, sync_cap_str, 1) == 1) {
			if (scsi_ifsetcap(ROUTE, sync_cap_str, 0, 1) == 1) {
				ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
					"forced async ok\n");
			} else {
				ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
					"forced async failed\n");
				err = EINVAL;
				goto done;
			}
		}
	}

	/*
	 * Re-enable synchronous mode, if requested
	 */
	if (ucmd->uscsi_flags & USCSI_SYNC) {
		sync_cap_str = scsi_capstrings[SCSI_CAP_SYNCHRONOUS];
		if (scsi_ifgetcap(ROUTE, sync_cap_str, 1) == 0) {
			int i = scsi_ifsetcap(ROUTE, sync_cap_str, 1, 1);
			ST_DEBUG(ST_DEVINFO, st_label, SCSI_DEBUG,
				"re-enabled sync %s\n",
				(i == 1) ? "ok" : "failed");
		}
	}

	if (kcmd->uscsi_buflen) {
		/*
		 * We're going to do actual I/O.
		 * Set things up for physio.
		 */
		struct iovec aiov;
		struct uio auio;
		struct uio *uio = &auio;

		bzero((caddr_t) &auio, sizeof (struct uio));
		bzero((caddr_t) &aiov, sizeof (struct iovec));
		aiov.iov_base = kcmd->uscsi_bufaddr;
		aiov.iov_len = kcmd->uscsi_buflen;

		uio->uio_iov = &aiov;
		uio->uio_iovcnt = 1;
		uio->uio_resid = aiov.iov_len;
		uio->uio_segflg = dataspace;
		uio->uio_loffset = 0;
		uio->uio_fmode = 0;

		/*
		 * Let physio do the rest...
		 */
		bp->b_forw = (struct buf *) kcdb[0];
		bp->b_back = (struct buf *) kcmd;
		err = physio(ststrategy, bp, dev, flag, stminphys, uio);
	} else {
		/*
		 * Mimic physio
		 */
		bp->b_forw = (struct buf *) kcdb[0];
		bp->b_back = (struct buf *) kcmd;
		bp->b_flags = B_BUSY | flag;
		bp->b_edev = dev;
		bp->b_dev = cmpdev(dev);
		bp->b_bcount = 0;
		bp->b_blkno = 0;
		bp->b_resid = 0;
		(void) ststrategy(bp);
		err = biowait(bp);
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "stioctl_cmd: biowait returns %d\n", err);
	}

done:
	ucmd->uscsi_status = err;
	ucmd->uscsi_resid = bp->b_resid;
	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stioctl_cmd status is 0x%x, resid is 0x%x\n",
	    ucmd->uscsi_status, ucmd->uscsi_resid);

	/*
	 * Free resources
	 */

	mutex_enter (ST_MUTEX);
	un->un_sbuf_busy = 0;
	cv_signal(&un->un_sbuf_cv);
	mutex_exit (ST_MUTEX);

	kmem_free(kcdb, kcmd->uscsi_cdblen);
	kmem_free(kcmd, sizeof (struct uscsi_cmd));

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stioctl_cmd returns 0x%x\n", err);
	return (err);
}

static int
st_write_fm(dev_t dev, int wfm)
{
	int i;

	GET_SOFT_STATE(dev);
	/*
	 * write one filemark at the time after EOT
	 */
	if (un->un_eof >= ST_EOT) {
		for (i = 0; i < wfm; i++) {
			if (stcmd(dev, SCMD_WRITE_FILE_MARK, 1, SYNC_CMD)) {
				return (EIO);
			}
		}
	} else if (stcmd(dev, SCMD_WRITE_FILE_MARK, wfm, SYNC_CMD)) {
				return (EIO);
	}
	return (0);
}


/*
 * Command start && done functions
 */

static void
ststart(struct scsi_tape *un)
{
	register struct buf *bp;

	if (un->un_runq || (bp = un->un_quef) == NULL) {
		return;
	}

	if (!BP_PKT(bp)) {
		make_st_cmd(un, bp, strunout);
		if (!BP_PKT(bp)) {
			un->un_state = ST_STATE_RESOURCE_WAIT;
			return;
		}
		un->un_state = ST_STATE_OPEN;
	}

	un->un_runq = bp;
	un->un_quef = bp->b_actf;
	bp->b_actf = 0;

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "ststart: cmd=0x%x count=%d resid=%d flags=0x%x pkt=0x%x\n",
		(int) bp->b_forw, bp->b_bcount,
		bp->b_resid, bp->b_flags, BP_PKT(bp));

	if (scsi_transport(BP_PKT(bp)) != TRAN_ACCEPT) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "transport rejected\n");
		bp->b_resid = bp->b_bcount;
		bp->b_flags |= B_ERROR;
		bp->b_error = EIO;
		stdone(un);
		mutex_enter (ST_MUTEX);
	}
}


static int
strunout()
{

	register int serviced, i;
	register int instance;
	register struct scsi_tape *un;
	static int last_scanned_instance;

	serviced = 1;
	instance = last_scanned_instance;
	last_scanned_instance = 0;

	for (i = 0; i < st_max_instance; i++) {
		if ((un = ddi_get_soft_state(st_state, instance))) {
			mutex_enter (ST_MUTEX);
			if (un->un_state == ST_STATE_RESOURCE_WAIT) {
				ststart(un);
				if (un->un_state == ST_STATE_RESOURCE_WAIT) {
					serviced = 0;
					if (!last_scanned_instance)
						last_scanned_instance =
						    instance;
					mutex_exit (ST_MUTEX);
					break;
				}
			}
			mutex_exit (ST_MUTEX);
		}
		/*
		 * Check for wrap around
		 */
		if (instance++ > st_max_instance)
			instance = 0;
	}
	return (serviced);
}

static void
stdone(struct scsi_tape *un)
{
	register struct buf *bp;

	bp = un->un_runq;
	un->un_runq = NULL;

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "stdone: cmd=0x%x count=%d	resid=%d  flags=0x%x\n",
		(int) *((caddr_t) (BP_PKT(bp))->pkt_cdbp),
		bp->b_bcount, bp->b_resid, bp->b_flags);

	/*
	 * Start the next one before releasing resources on this one
	 */
	if (un->un_quef) {
		ststart(un);
	}

	if (bp == un->un_sbufp && (bp->b_flags & B_ASYNC)) {
		/*
		 * Since we marked this ourselves as ASYNC,
		 * there isn't anybody around waiting for
		 * completion any more.
		 */
		int com = (int) bp->b_forw;
		if (com == SCMD_READ || com == SCMD_WRITE) {
			bp->b_un.b_addr = (caddr_t) 0;
		}
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "stdone(async): freeing pkt\n");
		scsi_destroy_pkt(BP_PKT(bp), NULL);
		un->un_sbuf_busy = 0;
		cv_signal(&un->un_sbuf_cv);
		mutex_exit (ST_MUTEX);
		return;
	}
	mutex_exit (ST_MUTEX);
	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "stdone: freeing pkt\n");
	scsi_destroy_pkt(BP_PKT(bp), NULL);
	biodone (bp);
}

/*
 * Utility functions
 */

static int
st_determine_generic(dev_t dev)
{
	u_char dens;
	int bsize;
	static char *cart = "0.25 inch cartridge";
	char *sizestr;

	GET_SOFT_STATE(dev);

	if (stcmd(dev, SCMD_MODE_SENSE, MSIZE, SYNC_CMD))
		return (-1);

	bsize = (un->un_mspl->high_bl << 16)	|
		(un->un_mspl->mid_bl << 8)	|
		(un->un_mspl->low_bl);

	if (bsize == 0) {
		un->un_dp->options |= ST_VARIABLE;
		un->un_dp->bsize = 10 << 10;
	} else if (bsize > ST_MAXRECSIZE_FIXED) {
		/*
		 * record size of this device too big.
		 * try and convert it to variable record length.
		 *
		 */
		un->un_dp->options |= ST_VARIABLE;
		if (st_modeselect(dev)) {
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "Fixed Record Size %d is too large\n",
			    bsize);
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "Cannot switch to variable record size\n");
			un->un_dp->options &= ~ST_VARIABLE;
			return (-1);
		}
		un->un_mspl->high_bl = un->un_mspl->mid_bl =
		    un->un_mspl->low_bl = 0;
	} else {
		un->un_dp->bsize = (u_short) bsize;
	}


	switch (dens = un->un_mspl->density) {
	default:
	case 0x0:
		/*
		 * default density, cannot determine any other
		 * information.
		 */
		sizestr = "Unknown type- assuming 0.25 inch cartridge";
		un->un_dp->type = ST_TYPE_DEFAULT;
		un->un_dp->options |= (ST_AUTODEN_OVERRIDE|ST_QIC);
		break;
	case 0x1:
	case 0x2:
	case 0x3:
	case 0x6:
		/*
		 * 1/2" reel
		 */
		sizestr = "0.50 inch reel";
		un->un_dp->type = ST_TYPE_REEL;
		un->un_dp->options |= ST_REEL;
		un->un_dp->densities[0] = 0x1;
		un->un_dp->densities[1] = 0x2;
		un->un_dp->densities[2] = 0x6;
		un->un_dp->densities[3] = 0x3;
		break;
	case 0x4:
	case 0x5:
	case 0x7:
	case 0x0b:

		/*
		 * Quarter inch.
		 */
		sizestr = cart;
		un->un_dp->type = ST_TYPE_DEFAULT;
		un->un_dp->options |= ST_QIC;

		un->un_dp->densities[1] = 0x4;
		un->un_dp->densities[2] = 0x5;
		un->un_dp->densities[3] = 0x7;
		un->un_dp->densities[0] = 0x0b;
		break;

	case 0x0f:
	case 0x10:
	case 0x11:
	case 0x12:
		/*
		 * QIC-120, QIC-150, QIC-320, QIC-600
		 */
		sizestr = cart;
		un->un_dp->type = ST_TYPE_DEFAULT;
		un->un_dp->options |= ST_QIC;
		un->un_dp->densities[0] = 0x0f;
		un->un_dp->densities[1] = 0x10;
		un->un_dp->densities[2] = 0x11;
		un->un_dp->densities[3] = 0x12;
		break;

	case 0x09:
	case 0x0a:
	case 0x0c:
	case 0x0d:
		/*
		 * 1/2" cartridge tapes. Include HI-TC.
		 */
		sizestr = cart;
		sizestr[2] = '5';
		sizestr[3] = '0';
		un->un_dp->type = ST_TYPE_HIC;
		un->un_dp->densities[0] = 0x09;
		un->un_dp->densities[1] = 0x0a;
		un->un_dp->densities[2] = 0x0c;
		un->un_dp->densities[3] = 0x0d;
		break;

	case 0x13:
	case 0x14:
		/*
		 * Helical Scan (Exabyte) devices
		 */
		if (dens == 0x13)
			sizestr = "3.81mm helical scan cartridge";
		else
			sizestr = "8mm helical scan cartridge";
		un->un_dp->type = ST_TYPE_EXABYTE;
		un->un_dp->options |= ST_AUTODEN_OVERRIDE;
		break;
	}

	/*
	 * Assume LONG ERASE and NO BUFFERED MODE
	 */

	un->un_dp->options |= (ST_LONG_ERASE|ST_NOBUF);

	/*
	 * set up large read and write retry counts
	 */

	un->un_dp->max_rretries = un->un_dp->max_wretries = 1000;

	/*
	 * If this is a 0.50 inch reel tape, and
	 * it is *not* variable mode, try and
	 * set it to variable record length
	 * mode.
	 */
	if ((un->un_dp->options & (ST_VARIABLE|ST_REEL)) == ST_REEL) {
		un->un_dp->options |= ST_VARIABLE;
		if (st_modeselect(dev)) {
			un->un_dp->options &= ~ST_VARIABLE;
		} else {
			un->un_dp->bsize = 10 << 10;
			un->un_mspl->high_bl = un->un_mspl->mid_bl =
			    un->un_mspl->low_bl = 0;
		}
	}

	/*
	 * Write to console about type of device found
	 */

	ST_DEBUG2(ST_DEVINFO, st_label, CE_NOTE,
	    "Generic Drive, Vendor=%s\n\t%s", un->un_dp->name,
	    sizestr);
	if (un->un_dp->options & ST_VARIABLE) {
		scsi_log(ST_DEVINFO, st_label, CE_NOTE,
		    "Variable record length I/O\n");
	} else {
		scsi_log(ST_DEVINFO, st_label, CE_NOTE,
		    "Fixed record length (%d byte blocks) I/O\n",
		    un->un_dp->bsize);
	}
	return (0);
}

static int
st_determine_density(dev_t dev, int rw)
{
	GET_SOFT_STATE(dev);

	/*
	 * If we're past BOT, density is determined already.
	 */
	if (un->un_fileno > 0) {
		/*
		 * XXX: put in a bitch message about attempting to
		 * XXX: change density past BOT.
		 */
		return (0);
	}

	/*
	 * If we're going to be writing, we set the density
	 */
	if (rw == 0 || rw == B_WRITE) {
		/* un_curdens is used as an index into densities table */
		un->un_curdens = MT_DENSITY(un->un_dev);
		if (st_set_density(dev)) {
			return (-1);
		}
		return (0);
	}
	/*
	 * If density is known already,
	 * we don't have to get it again.(?)
	 */
	if (un->un_density_known)
		return (0);
	if (st_get_density(dev)) {
		return (-1);
	}
	return (0);
}


/*
 * Try to determine density. We do this by attempting to read the
 * first record off the tape, cycling through the available density
 * codes as we go.
 */

static int
st_get_density(dev_t dev)
{
	int succes = 0, rval = -1, i;
	u_int size;
	u_char dens, olddens;

	GET_SOFT_STATE(dev);

	if (un->un_dp->options & ST_AUTODEN_OVERRIDE) {
		un->un_density_known = 1;
		return (0);
	}

	/*
	 * This will only work on variable record length tapes
	 * if and only if all variable record length tapes autodensity
	 * select.
	 */
	size = (unsigned) un->un_dp->bsize;
	un->un_tmpbuf = (caddr_t) kmem_alloc(size, KM_SLEEP);

	/*
	 * Start at the specified density
	 */

	dens = olddens = un->un_curdens = MT_DENSITY(un->un_dev);

	for (i = 0; i < NDENSITIES; i++, ((un->un_curdens == NDENSITIES-1) ?
					(un->un_curdens = 0) :
					(un->un_curdens += 1))) {
		/*
		 * If we've done this density before,
		 * don't bother to do it again.
		 */
		dens = un->un_dp->densities[un->un_curdens];
		if (i > 0 && dens == olddens)
			continue;
		olddens = dens;
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "trying density 0x%x\n", dens);
		if (st_set_density(dev))
			continue;

		succes = (stcmd(dev, SCMD_READ, (int) size, SYNC_CMD) == 0);
		if (stcmd(dev, SCMD_REWIND, 0, SYNC_CMD)) {
			break;
		}
		if (succes) {
			stinit(un);
			rval = 0;
			un->un_density_known = 1;
			break;
		}
	}
	(void) kmem_free(un->un_tmpbuf, size);
	un->un_tmpbuf = 0;
	return (rval);
}

static int
st_set_density(dev_t dev)
{

	GET_SOFT_STATE(dev);

	if ((un->un_dp->options & ST_AUTODEN_OVERRIDE) == 0) {
		un->un_mspl->density = un->un_dp->densities[un->un_curdens];
		if (st_modeselect(dev)) {
			return (-1);
		}
	}
	un->un_density_known = 1;
	return (0);
}

static int
st_loadtape(dev_t dev)
{

	GET_SOFT_STATE(dev);
	/*
	 * 'LOAD' the tape to BOT by rewinding
	 */
	if (stcmd(dev, SCMD_REWIND, 1, SYNC_CMD)) {
		return (-1);
	}

	/*
	 * run a MODE SENSE to get the write protect status, then run
	 * a MODESELECT operation in order to set any modes that might
	 * be appropriate for this device (like VARIABLE, etc..)
	 */

	if (stcmd(dev, SCMD_MODE_SENSE, MSIZE, SYNC_CMD) ||
	    st_modeselect(dev))
		return (-1);
	stinit(un);
	un->un_density_known = 0;
	return (0);
}


/*
 * Note: QIC devices aren't so smart.  If you try to append
 * after EOM, the write can fail because the device doesn't know
 * it's at EOM.	 In that case, issue a read.  The read should fail
 * because there's no data, but the device knows it's at EOM,
 * so a subsequent write should succeed.  To further confuse matters,
 * the target returns the same error if the tape is positioned
 * such that a write would overwrite existing data.  That's why
 * we have to do the append test.  A read in the middle of
 * recorded data would succeed, thus indicating we're attempting
 * something illegal.
 */

void bp_mapin(struct buf *bp);

static void
st_test_append(struct buf *bp)
{
	dev_t dev = bp->b_edev;
	register struct scsi_tape *un;
	u_char status;

	un = ddi_get_soft_state(st_state, MTUNIT(dev));

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "testing append to file %d\n", un->un_fileno);

	un->un_laststate = un->un_state;
	un->un_state = ST_STATE_APPEND_TESTING;
	un->un_test_append = 0;

	/*
	 * first, map in the buffer, because we're doing a double write --
	 * first into the kernel, then onto the tape.
	 */
	bp_mapin(bp);

	/*
	 * get a copy of the data....
	 */
	un->un_tmpbuf = (caddr_t) kmem_alloc((unsigned) bp->b_bcount,
	    KM_SLEEP);
	bcopy(bp->b_un.b_addr, un->un_tmpbuf, (u_int) bp->b_bcount);

	/*
	 * attempt the write..
	 */

	if (stcmd(dev, SCMD_WRITE, (int) bp->b_bcount, SYNC_CMD) == 0) {
success:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "append write succeeded\n");
		bp->b_resid = un->un_sbufp->b_resid;
		/*
		 * Note: iodone will do a bp_mapout()
		 */
		iodone(bp);
		un->un_laststate = un->un_state;
		un->un_state = ST_STATE_OPEN;
		(void) kmem_free (un->un_tmpbuf, (unsigned)bp->b_bcount);
		un->un_tmpbuf = 0;
		return;
	}

	/*
	 * The append failed. Do a short read. If that fails,  we are at EOM
	 * so we can retry the write command. If that succeeds, than we're
	 * all screwed up (the controller reported a real error).
	 *
	 * XXX: should the dummy read be > SECSIZE? should it be the device's
	 * XXX: block size?
	 *
	 */
	status = un->un_status;
	un->un_status = 0;
	(void) stcmd(dev, SCMD_READ, SECSIZE, SYNC_CMD);
	if (un->un_status == KEY_BLANK_CHECK) {
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "append at EOM\n");
		/*
		 * Okay- the read failed. We should actually have confused
		 * the controller enough to allow writing. In any case, the
		 * i/o is on its own from here on out.
		 */
		un->un_laststate = un->un_state;
		un->un_state = ST_STATE_OPEN;
		bcopy(bp->b_un.b_addr, un->un_tmpbuf, (u_int) bp->b_bcount);
		if (stcmd(dev, SCMD_WRITE, (int) bp->b_bcount, SYNC_CMD) == 0)
			goto success;
	}

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "append write failed- not at EOM\n");
	bp->b_resid = bp->b_bcount;
	bp->b_flags |= B_ERROR;
	bp->b_error = EIO;
	/*
	 * backspace one record to get back to where we were
	 */
	if (stcmd(dev, SCMD_SPACE, Blk(-1), SYNC_CMD))
		un->un_fileno = -1;

	un->un_err_resid = bp->b_resid;
	un->un_status = status;

	/*
	 * Note: iodone will do a bp_mapout()
	 */
	iodone(bp);
	un->un_laststate = un->un_state;
	un->un_state = ST_STATE_OPEN_PENDING_IO;
	(void) kmem_free (un->un_tmpbuf, (unsigned)bp->b_bcount);
	un->un_tmpbuf = 0;
}

/*
 * Special command handler
 */

/*
 * common stcmd code. The fourth parameter states
 * whether the caller wishes to await the results
 */

static int
stcmd(dev_t dev, int com, int count, int wait)
{
	register struct buf *bp;
	register int err;

	GET_SOFT_STATE(dev);

#ifdef	STDEBUG
	if (st_debug)
		st_debug_cmds(un, com, count, wait);
#endif

	mutex_enter (ST_MUTEX);
	while (un->un_sbuf_busy)
		cv_wait(&un->un_sbuf_cv, ST_MUTEX);
	un->un_sbuf_busy = 1;
	mutex_exit (ST_MUTEX);

	bp = un->un_sbufp;

	bp->b_flags = (wait) ? B_BUSY : B_BUSY|B_ASYNC;

	/*
	 * Set count to the actual size of the data tranfer.
	 * For commands with no data transfer, set bp->b_bcount
	 * to the value to be used when constructing the
	 * cdb in make_st_cmd().
	 */
	switch (com) {
	case SCMD_READ:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "special read %d\n", count);
		bp->b_flags |= B_READ;
		bp->b_un.b_addr = un->un_tmpbuf;
		break;

	case SCMD_WRITE:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "special write %d\n", count);
		bp->b_un.b_addr = un->un_tmpbuf;
		break;

	case SCMD_WRITE_FILE_MARK:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "write %d file marks\n", count);
		bp->b_bcount = count;
		count = 0;
		break;

	case SCMD_REWIND:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "rewind\n");
		bp->b_bcount = 0;
		count = 0;
		break;

	case SCMD_SPACE:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "space\n");
		bp->b_bcount = count;
		count = 0;
		break;

	case SCMD_LOAD:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "%s tape\n", (count) ? "load":"unload");
		bp->b_bcount = count;
		count = 0;
		break;

	case SCMD_ERASE:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "erase tape\n");
		bp->b_bcount = 0;
		count = 0;
		break;

	case SCMD_MODE_SENSE:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "mode sense\n");
		bp->b_flags |= B_READ;
		bp->b_un.b_addr = (caddr_t) (un->un_mspl);
		break;

	case SCMD_MODE_SELECT:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "mode select\n");
		bp->b_un.b_addr = (caddr_t) (un->un_mspl);
		break;

	case SCMD_TEST_UNIT_READY:
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "test unit ready\n");
		bp->b_bcount = 0;
		count = 0;
		break;
	}

	if (count > 0) {
		/*
		 * We're going to do actual I/O.
		 * Set things up for physio.
		 */
		struct iovec aiov;
		struct uio auio;
		struct uio *uio = &auio;

		bzero((caddr_t) &auio, sizeof (struct uio));
		bzero((caddr_t) &aiov, sizeof (struct iovec));
		aiov.iov_base = bp->b_un.b_addr;
		aiov.iov_len = count;

		uio->uio_iov = &aiov;
		uio->uio_iovcnt = 1;
		uio->uio_resid = aiov.iov_len;
		uio->uio_segflg = UIO_SYSSPACE;
		uio->uio_loffset = 0;
		uio->uio_fmode = 0;

		/*
		 * Let physio do the rest...
		 */
		bp->b_forw = (struct buf *) com;
		bp->b_back = NULL;
		err = physio(ststrategy, bp, dev,
			(bp->b_flags & B_READ) ? B_READ : B_WRITE,
			stminphys, uio);
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "stcmd: physio returns %d\n", err);
	} else {
		/*
		 * Mimic physio
		 */
		bp->b_forw = (struct buf *) com;
		bp->b_back = NULL;
		bp->b_edev = dev;
		bp->b_dev = cmpdev(dev);
		bp->b_blkno = 0;
		bp->b_resid = 0;
		(void) ststrategy(bp);
		if (!wait) {
			/*
			 * This is an async command- the caller won't wait
			 * and doesn't care about errors.
			 */
			return (0);
		}
		err = biowait(bp);
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "stcmd: biowait returns %d\n", err);
	}

	mutex_enter (ST_MUTEX);
	un->un_sbuf_busy = 0;
	cv_signal(&un->un_sbuf_cv);
	mutex_exit (ST_MUTEX);
	return (err);
}

/*
 * We assume someone else has set the density code
 */

static int
st_modeselect(dev_t dev)
{

	GET_SOFT_STATE(dev);

	un->un_mspl->reserved1 = un->un_mspl->reserved2 = 0;
	un->un_mspl->wp = 0;
	if (un->un_dp->options & ST_NOBUF)
		un->un_mspl->bufm = 0;
	else
		un->un_mspl->bufm = 1;
	un->un_mspl->bd_len = 8;
	un->un_mspl->high_nb = un->un_mspl->mid_nb = un->un_mspl->low_nb = 0;
	if ((un->un_dp->options & ST_VARIABLE) == 0) {
		un->un_mspl->high_bl = 0;
		un->un_mspl->mid_bl = (un->un_dp->bsize>>8) & 0xff;
		un->un_mspl->low_bl = (un->un_dp->bsize) & 0xff;
	} else {
		un->un_mspl->high_bl = un->un_mspl->mid_bl =
			un->un_mspl->low_bl = 0;
	}
	if (stcmd(dev, SCMD_MODE_SELECT, MSIZE, SYNC_CMD) ||
			stcmd(dev, SCMD_MODE_SENSE, MSIZE, SYNC_CMD)) {
		if (un->un_state >= ST_STATE_OPEN) {
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "unable to set tape mode\n");
			un->un_fileno = -1;
			return (ENXIO);
		}
		return (-1);
	}
	return (0);
}

static void
stinit(struct scsi_tape *un)
{
	un->un_blkno = 0;
	un->un_fileno = 0;
	un->un_lastop = ST_OP_NIL;
	un->un_eof = ST_NO_EOF;
	if (st_error_level != STERR_ALL) {
		if (DEBUGGING)
			st_error_level = STERR_ALL;
		else
			st_error_level = STERR_RETRYABLE;
	}
}

static void
make_st_cmd(struct scsi_tape *un, struct buf *bp, int (*func)())
{
	register struct scsi_pkt *pkt;
	register struct uscsi_cmd *ucmd;
	register count, com, flags, tval = st_io_time;
	char fixbit = (un->un_dp->options & ST_VARIABLE) ? 0: 1;

	flags = (scsi_options & SCSI_OPTIONS_DR) ? 0: FLAG_NODISCON;
	if (un->un_dp->options & ST_NOPARITY)
		flags |= FLAG_NOPARITY;
	/*
	 * fixbit is for setting the Fixed Mode and Suppress Incorrect
	 * Length Indicator bits on read/write commands, for setting
	 * the Long bit on erase commands, and for setting the Code
	 * Field bits on space commands.
	 * XXX why do we set lastop here?
	 */

	if (bp != un->un_sbufp) {		/* regular raw I/O */
		register int stat_size = (un->un_arq_enabled ?
			sizeof (struct scsi_arq_status) : 1);
		pkt = scsi_init_pkt(ROUTE, NULL, (opaque_t) bp,
		    CDB_GROUP0, stat_size, 0, 0, func, (caddr_t) un);
		if (pkt == (struct scsi_pkt *) 0) {
			return;
		}
		SET_BP_PKT(bp, pkt);
		if (un->un_dp->options & ST_VARIABLE) {
			count = bp->b_bcount;
		} else
			count = bp->b_bcount >> SECDIV;
		if (bp->b_flags & B_READ) {
			com = SCMD_READ;
			un->un_lastop = ST_OP_READ;
		} else {
			com = SCMD_WRITE;
			un->un_lastop = ST_OP_WRITE;
		}
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "%s %d amt 0x%x\n", (com == SCMD_WRITE) ?
		    "write": "read", un->un_blkno, bp->b_bcount);
	} else if ((ucmd = BP_UCMD(bp)) != 0) {
		/*
		 * uscsi - build command, allocate scsi resources
		 */
		make_st_uscsi_cmd(un, ucmd, bp, func);
		return;
	} else {				/* special I/O */
		char saved_lastop = un->un_lastop;
		register struct buf *allocbp = 0;
		register int stat_size = (un->un_arq_enabled ?
			sizeof (struct scsi_arq_status) : 1);

		un->un_lastop = ST_OP_CTL;	/* usual */

		com = (int) bp->b_forw;
		count = bp->b_bcount;

		switch (com) {
		case SCMD_READ:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "special read %d\n", count);
			if (un->un_dp->options & ST_VARIABLE) {
				fixbit = 2;	/* suppress SILI */
			} else
				count >>= SECDIV;
			allocbp = bp;
			un->un_lastop = ST_OP_READ;
			break;
		case SCMD_WRITE:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "special write %d\n", count);
			if ((un->un_dp->options & ST_VARIABLE) == 0)
				count >>= SECDIV;
			allocbp = bp;
			un->un_lastop = ST_OP_WRITE;
#ifdef NONEED
			if (un->un_dp->options & ST_REEL) {
				un->un_fmneeded = 2;
			}
#endif
			break;
		case SCMD_WRITE_FILE_MARK:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "write %d file marks\n", count);
			fixbit = 0;
			break;

		case SCMD_REWIND:
			fixbit = 0;
			count = 0;
			tval = st_space_time;
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "rewind\n");
			break;

		case SCMD_SPACE:
			fixbit = Isfmk(count);
			count = space_cnt(count);
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "space %d %s from file %d blk %d\n",
			    count, (fixbit) ? "filemarks" : "records",
			    un->un_fileno, un->un_blkno);
			tval = st_space_time;
			break;

		case SCMD_LOAD:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "%s tape\n", (count) ? "load":"unload");
			if ((flags&FLAG_NODISCON) == 0)
				fixbit = 0;
			tval = st_space_time;
			break;

		case SCMD_ERASE:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "erase tape\n");
			count = 0;
			/*
			 * We support long erase only
			 */
			fixbit = 1;
			if (un->un_dp->options & ST_LONG_ERASE) {
				tval = 3 * st_space_time;
			} else {
				tval = st_space_time;
			}
			break;

		case SCMD_MODE_SENSE:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "mode sense\n");
			allocbp = bp;
			fixbit = 0;
			un->un_lastop = saved_lastop;
			break;

		case SCMD_MODE_SELECT:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "mode select\n");
			allocbp = bp;
			fixbit = 0;
			un->un_lastop = saved_lastop;
			break;

		case SCMD_TEST_UNIT_READY:
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "test unit ready\n");
			fixbit = 0;
			un->un_lastop = saved_lastop;
			break;
		}
		pkt = scsi_init_pkt(ROUTE, NULL, (opaque_t) allocbp,
			CDB_GROUP0, stat_size, 0, 0, func, (caddr_t) un);
		if (pkt == (struct scsi_pkt *) 0) {
			return;
		}

	}

	makecom_g0_s(pkt, ST_SCSI_DEVP, flags, com, count, fixbit);
	pkt->pkt_time = tval;
	pkt->pkt_comp = stintr;
	pkt->pkt_private = (opaque_t) bp;
	SET_BP_PKT(bp, pkt);
}


/*
 * Build a command based on a uscsi command;
 * no autorequest sense on uscsi cmds
 */
static void
make_st_uscsi_cmd(struct scsi_tape *un, struct uscsi_cmd *ucmd,
    struct buf *bp, int (*func)())
{
	struct scsi_pkt *pkt;
	caddr_t cdb;
	int	cdblen;
	int	flags;

	un->un_lastop = ST_OP_CTL;	/* usual */

	cdb = ucmd->uscsi_cdb;
	cdblen = ucmd->uscsi_cdblen;

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "make_st_uscsi_cmd: buflen=%d bcount=%d\n",
		ucmd->uscsi_buflen, bp->b_bcount);
	pkt = scsi_init_pkt(ROUTE, NULL,
		(bp->b_bcount > 0) ? (opaque_t) bp : (opaque_t) 0,
		cdblen, 1, 0, 0, func, (caddr_t) un);
	if (pkt == (struct scsi_pkt *) NULL) {
		return;
	}

	bcopy(cdb, (caddr_t) pkt->pkt_cdbp, (u_int)cdblen);
	if (DEBUGGING) {
		clean_print(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "pkt_cdbp", (char *) cdb, cdblen);
	}
	flags = (un->un_dp->options & ST_NOPARITY) ? FLAG_NOPARITY : 0;
	if ((scsi_options & SCSI_OPTIONS_DR) == 0) {
		flags |= FLAG_NODISCON;
	}

	pkt->pkt_flags = flags;
	pkt->pkt_time = st_io_time;
	pkt->pkt_comp = stintr;
	pkt->pkt_private = (opaque_t) bp;
	SET_BP_PKT(bp, pkt);
}


/*
 *
 */
static void
strestart(caddr_t arg)
{
	struct scsi_tape *un = (struct scsi_tape *) arg;
	struct buf *bp;
	mutex_enter (ST_MUTEX);
	if ((bp = un->un_runq) == 0) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "busy restart aborted\n");
	} else if (scsi_transport(BP_PKT(bp)) != TRAN_ACCEPT) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "restart transport rejected\n");
		bp->b_resid = bp->b_bcount;
		bp->b_flags |= B_ERROR;
		stdone(un);
		return;
	}
	mutex_exit (ST_MUTEX);
}

/*
 * Command completion processing
 *
 */

static void
stintr(struct scsi_pkt *pkt)
{
	register struct scsi_tape *un;
	register struct buf *bp;
	register action;

	bp = (struct buf *) pkt->pkt_private;
	un = ddi_get_soft_state(st_state, MTUNIT(bp->b_edev));
	mutex_enter (ST_MUTEX);

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "stintr\n");

	if (pkt->pkt_reason != CMD_CMPLT) {
		action = st_handle_incomplete(un);
	/*
	 * At this point we know that the command was successfully
	 * completed. Now what?
	 */
	} else if (un->un_arq_enabled &&
	    (pkt->pkt_state & STATE_ARQ_DONE)) {
		/*
		 * the transport layer successfully completed an autorqsense
		 */
		action = st_handle_autosense(un);

	} else if (un->un_state == ST_STATE_SENSING) {
		/*
		 * okay. We were running a REQUEST SENSE. Find
		 * out what to do next.
		 */
		action = st_handle_sense(un);

		/*
		 * set pkt back to original packet in case we will have
		 * to requeue it
		 */
		pkt = BP_PKT(bp);
	} else {
		/*
		 * Okay, we weren't running a REQUEST SENSE. Call a routine
		 * to see if the status bits we're okay. As a side effect,
		 * clear state for this device, set non-error b_resid values,
		 * etc.
		 * If a request sense is to be run, that will happen.
		 */
		action = st_check_error(un);
	}

	/*
	 * Restore old state if we were sensing.
	 *
	 */
	if (un->un_state == ST_STATE_SENSING && action != QUE_SENSE)
		un->un_state = un->un_laststate;


	switch (action) {
	case COMMAND_DONE_ERROR:
		if (un->un_eof < ST_EOT_PENDING &&
		    un->un_state >= ST_STATE_OPEN) {
			/*
			 * all errors set state of the tape to 'unknown'
			 * unless we're at EOT or are doing append testing.
			 * If sense key was illegal request, preserve state.
			 */
			if (un->un_status != KEY_ILLEGAL_REQUEST)
				un->un_fileno = -1;
		}
		un->un_err_resid = bp->b_resid = bp->b_bcount;
		bp->b_flags |= B_ERROR;
		stdone(un);
		return;
	case COMMAND_DONE_ERROR_RECOVERED:
		un->un_err_resid = bp->b_resid = bp->b_bcount;
		bp->b_flags |= B_ERROR;
		st_set_state(un);
		stdone(un);
		return;
	case COMMAND_DONE:
		st_set_state(un);
		stdone(un);
		return;
	case QUE_SENSE:
		if (un->un_state != ST_STATE_SENSING) {
			un->un_laststate = un->un_state;
			un->un_state = ST_STATE_SENSING;
		}
		un->un_rqs->pkt_private = (opaque_t) bp;
		bzero((caddr_t)ST_RQSENSE, SENSE_LENGTH);
		if (scsi_transport(un->un_rqs) != TRAN_ACCEPT) {
			panic("stintr: transport of request sense fails");
			/*NOTREACHED*/
		}
		break;
	case QUE_COMMAND:
		if (scsi_transport(pkt) != TRAN_ACCEPT) {
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "requeue of command fails\n");
			un->un_fileno = -1;
			un->un_err_resid = bp->b_resid = bp->b_bcount;
			bp->b_flags |= B_ERROR;
			stdone(un);
			return;
		}
		break;
	case JUST_RETURN:
		break;
	}
	mutex_exit (ST_MUTEX);
}

static int
st_handle_incomplete(struct scsi_tape *un)
{
	static char *fail = "SCSI transport failed: reason '%s': %s\n";
	register rval = COMMAND_DONE_ERROR;
	struct buf *bp = un->un_runq;
	struct scsi_pkt *pkt = (un->un_state == ST_STATE_SENSING) ?
			un->un_rqs : BP_PKT(bp);
	int result;

	switch (pkt->pkt_reason) {
	case CMD_INCOMPLETE:	/* tran stopped with not normal state */
		/*
		 * this occurs when accessing a powered down drive, no
		 * need to complain; just fail the open
		 */
		break;

				/* cleanup already done: */
	case CMD_RESET:		/* SCSI bus reset destroyed command */
	case CMD_ABORTED:	/* Command tran aborted on request */
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "transport completed with %s\n",
			scsi_rname(pkt->pkt_reason));
		break;

				/* the following may need cleanup: */
	case CMD_DMA_DERR:	/* dma direction error occurred */
	case CMD_UNX_BUS_FREE:	/* Unexpected Bus Free Phase occurred */
	case CMD_TIMEOUT:	/* Command timed out */
	case CMD_TRAN_ERR:	/* unspecified transport error */
	case CMD_NOMSGOUT:	/* Targ refused to go to Msg Out phase */
	case CMD_CMD_OVR:	/* Command Overrun */
	case CMD_DATA_OVR:	/* Data Overrun */

				/* can't happen: */
	case CMD_STS_OVR:	/* Status Overrun */
	case CMD_BADMSG:	/* Message not Command Complete */
	case CMD_XID_FAIL:	/* Extended Identify message rejected */
	case CMD_IDE_FAIL:	/* Initiator Detected Err msg rejected */
	case CMD_ABORT_FAIL:	/* Abort message rejected */
	case CMD_REJECT_FAIL:	/* Reject message rejected */
	case CMD_NOP_FAIL:	/* No Operation message rejected */
	case CMD_PER_FAIL:	/* Msg Parity Error message rejected */
	case CMD_BDR_FAIL:	/* Bus Device Reset message rejected */
	case CMD_ID_FAIL:	/* Identify message rejected */
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "transport completed with %s\n",
			scsi_rname(pkt->pkt_reason));
		goto reset_target;

	default:
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "transport completed for unknown reason\n");
reset_target:
		if ((pkt->pkt_state & STATE_GOT_TARGET) &&
		    ((pkt->pkt_statistics & (STAT_BUS_RESET | STAT_DEV_RESET |
			STAT_ABORTED)) == 0)) {
			result = scsi_reset(ROUTE, RESET_TARGET);
			/*
			 * if target reset fails, then pull the chain
			 */
			if (result == 0) {
				result = scsi_reset(ROUTE, RESET_ALL);
			}
			if (result == 0) {
				/* no hope left to recover */
				scsi_log(ST_DEVINFO, st_label, CE_WARN,
				    "recovery by resets failed\n");
				return (rval);
			}
		}
		break;
	}

	if (un->un_state == ST_STATE_SENSING) {
		if ((int) un->un_retry_ct++ < st_retry_count)
			rval = QUE_SENSE;
	} else if ((int) un->un_retry_ct++ < st_retry_count) {
		if (bp == un->un_sbufp) {
			switch ((int)bp->b_forw) {
			case SCMD_MODE_SENSE:
			case SCMD_MODE_SELECT:
			case SCMD_REWIND:
			case SCMD_LOAD:
			case SCMD_TEST_UNIT_READY:
				/*
				 * These commands can be rerun with impunity
				 */
				rval = QUE_COMMAND;
				break;
			default:
				break;
			}
		}
	}

	if (un->un_state >= ST_STATE_OPEN) {
		scsi_log(ST_DEVINFO, st_label, CE_WARN,
		    fail, scsi_rname(pkt->pkt_reason),
			(rval == COMMAND_DONE_ERROR)?
			"giving up":"retrying command");
	}
	return (rval);
}


static int
st_handle_sense(struct scsi_tape *un)
{
	struct scsi_pkt *rqpkt = un->un_rqs;
	register int rval = COMMAND_DONE_ERROR;
	int amt;

	if (SCBP(rqpkt)->sts_busy) {
		ST_DEBUG2(ST_DEVINFO, st_label,
		    CE_WARN, "busy unit on request sense\n");
		if ((int) un->un_retry_ct++ < st_retry_count) {
			timeout (strestart, (caddr_t)un, ST_BSY_TIMEOUT);
			rval = JUST_RETURN;
		}
		return (rval);
	} else if (SCBP(rqpkt)->sts_chk) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "Check Condition on REQUEST SENSE\n");
		return (rval);
	}

	/* was there enough data? */
	amt = SENSE_LENGTH - rqpkt->pkt_resid;
	if ((rqpkt->pkt_state & STATE_XFERRED_DATA) == 0 ||
	    (amt < SUN_MIN_SENSE_LENGTH)) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "REQUEST SENSE couldn't get sense data\n");
		return (rval);
	}
	return (st_decode_sense(un, amt));
}

static int
st_handle_autosense(struct scsi_tape *un)
{
	register struct buf *bp = un->un_runq;
	struct scsi_pkt *pkt = BP_PKT(bp);
	struct scsi_arq_status *arqstat =
	    (struct scsi_arq_status *) pkt->pkt_scbp;
	register int rval = COMMAND_DONE_ERROR;
	int amt;

	if (arqstat->sts_rqpkt_status.sts_busy) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "busy unit on request sense\n");
		/*
		 * we return QUE_SENSE so stintr will setup the SENSE cmd.
		 * the disadvantage is that we do not have any delay for the
		 * second retry of rqsense and we have to keep a packet around
		 */
		return (QUE_SENSE);

	} else if (arqstat->sts_rqpkt_reason != CMD_CMPLT) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "transport error on REQUEST SENSE\n");
		if ((arqstat->sts_rqpkt_state & STATE_GOT_TARGET) &&
		    ((arqstat->sts_rqpkt_statistics &
		    (STAT_BUS_RESET | STAT_DEV_RESET | STAT_ABORTED)) == 0)) {
			if (scsi_reset(ROUTE, RESET_TARGET) == 0) {
				/*
				 * if target reset fails, then pull the chain
				 */
				if (scsi_reset(ROUTE, RESET_ALL) == 0) {
					ST_DEBUG2(ST_DEVINFO, st_label,
					    CE_WARN,
					    "recovery by resets failed\n");
				}
			}
		}
		return (rval);

	} else if (arqstat->sts_rqpkt_status.sts_chk) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "Check Condition on REQUEST SENSE\n");
		return (rval);
	}


	/* was there enough data? */
	amt = SENSE_LENGTH - arqstat->sts_rqpkt_resid;
	if ((arqstat->sts_rqpkt_state & STATE_XFERRED_DATA) == 0 ||
	    (amt < SUN_MIN_SENSE_LENGTH)) {
		ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
		    "REQUEST SENSE couldn't get sense data\n");
		return (rval);
	}

	bcopy((caddr_t) &arqstat->sts_sensedata, (caddr_t) ST_RQSENSE,
	    SENSE_LENGTH);

	return (st_decode_sense(un, amt));
}

static int
st_decode_sense(struct scsi_tape *un, int amt)
{
	register struct buf *bp = un->un_runq;
	struct scsi_pkt *pkt = BP_PKT(bp);
	register int rval = COMMAND_DONE_ERROR, resid;
	struct scsi_extended_sense *sensep = ST_RQSENSE;
	int severity;

	/*
	 * If the drive is an MT-02, reposition the
	 * secondary error code into the proper place.
	 *
	 * XXX	MT-02 is non-CCS tape, so secondary error code
	 * is in byte 8.  However, in SCSI-2, tape has CCS definition
	 * so it's in byte 12.
	 */
	if (un->un_dp->type == ST_TYPE_EMULEX)
		sensep->es_code = sensep->es_add_info[0];

	if (bp != un->un_sbufp) {
		if (sensep->es_valid) {
			resid = (sensep->es_info_1 << 24) |
				(sensep->es_info_2 << 16) |
				(sensep->es_info_3 << 8)  |
				(sensep->es_info_4);
			if ((un->un_dp->options & ST_VARIABLE) == 0)
				resid *= un->un_dp->bsize;

		} else if (pkt->pkt_state & STATE_XFERRED_DATA) {
			resid = pkt->pkt_resid;
		} else {
			resid = bp->b_bcount;
		}
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "st_handle_sense (rw): resid=%d (%d)  pkt_resid=%d\n",
			resid,
			(sensep->es_info_1 << 24) |
			(sensep->es_info_2 << 16) |
			(sensep->es_info_3 << 8)  |
			(sensep->es_info_4),
			pkt->pkt_resid);
		/*
		 * The problem is, what should we believe?
		 */
		if (resid && (pkt->pkt_resid == 0))
			pkt->pkt_resid = resid;
	} else {
		/*
		 * If the command is SCMD_SPACE, we need to get the
		 * residual as returned in the sense data, to adjust
		 * our idea of current tape position correctly
		 */
		if ((CDBP(pkt)->scc_cmd == SCMD_SPACE ||
		    CDBP(pkt)->scc_cmd == SCMD_WRITE_FILE_MARK) &&
		    (sensep->es_valid)) {
			resid = (sensep->es_info_1 << 24) |
			    (sensep->es_info_2 << 16) |
			    (sensep->es_info_3 << 8)  |
			    (sensep->es_info_4);
			bp->b_resid = resid;
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "st_handle_sense(other):	resid=%d\n",
			    resid);
		} else {
			/*
			 * If the special command is SCMD_READ,
			 * the correct resid will be set later.
			 */
			resid = bp->b_bcount;
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "st_handle_sense(special read):  resid=%d\n",
				resid);
		}
	}

	if (DEBUGGING || st_error_level == STERR_ALL) {
		clean_print(ST_DEVINFO, st_label, CE_NOTE,
		    "Failed CDB", (char *) pkt->pkt_cdbp, CDB_SIZE);
		clean_print(ST_DEVINFO, st_label, CE_CONT,
		    "sense data", (char *) sensep, amt);
		scsi_log(ST_DEVINFO, st_label, CE_CONT,
		    "count 0x%x resid 0x%x pktresid 0x%x\n",
		    bp->b_bcount, resid, pkt->pkt_resid);
	}

	switch (un->un_status = sensep->es_key) {
	case KEY_NO_SENSE:
		severity = STERR_INFORMATIONAL;
		goto common;

	case KEY_RECOVERABLE_ERROR:
		severity = STERR_RECOVERED;
	common:
		/*
		 * XXX only want reads to be stopped by filemarks.
		 * Don't want them to be stopped by EOT.  EOT matters
		 * only on write.
		 */
		if (sensep->es_filmk && !sensep->es_eom) {
			rval = COMMAND_DONE;
		} else if (sensep->es_eom) {
			rval = COMMAND_DONE;
		} else if (sensep->es_ili) {
			/*
			 * Fun with variable length record devices:
			 * for specifying larger blocks sizes than the
			 * actual physical record size.
			 */
			if ((un->un_dp->options & ST_VARIABLE) && resid > 0) {
				/*
				 * XXX! Ugly
				 */
				pkt->pkt_resid = resid;
				rval = COMMAND_DONE;
			} else if ((un->un_dp->options & ST_VARIABLE) &&
			    resid < 0) {
				rval = COMMAND_DONE_ERROR_RECOVERED;
				bp->b_error = EINVAL;
			} else {
				severity = STERR_FATAL;
				rval = COMMAND_DONE_ERROR;
				bp->b_error = EINVAL;
			}
		} else {
			/*
			 * we hope and pray for this just being
			 * something we can ignore (ie. a
			 * truly recoverable soft error)
			 */
			rval = COMMAND_DONE;
		}
		if (sensep->es_filmk) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "filemark\n");
			un->un_status = SUN_KEY_EOF;
			un->un_eof = ST_EOF_PENDING;
		}
		if (sensep->es_eom) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "eom\n");
			un->un_status = SUN_KEY_EOT;
			un->un_eof = ST_EOM;
		}
		break;

	case KEY_ILLEGAL_REQUEST:

		if (un->un_laststate >= ST_STATE_OPEN)
			severity = STERR_FATAL;
		else
			severity = STERR_INFORMATIONAL;
		rval = COMMAND_DONE_ERROR;
		break;

	case KEY_MEDIUM_ERROR:
		severity = STERR_FATAL;
		rval = COMMAND_DONE_ERROR_RECOVERED;
		break;

	case KEY_VOLUME_OVERFLOW:
		un->un_eof = ST_EOM;
		/* FALLTHROUGH */
	case KEY_HARDWARE_ERROR:
		severity = STERR_FATAL;
		rval = COMMAND_DONE_ERROR;
		break;

	case KEY_BLANK_CHECK:
		severity = STERR_INFORMATIONAL;

		/*
		 * In case Blank Check and a variable length record
		 * ever happen simultaneously
		 */
		if (sensep->es_ili) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "Blank Check and variable length\n");
			if ((un->un_dp->options & ST_VARIABLE) && resid > 0) {
				pkt->pkt_resid = resid;
			}
		}

		/*
		 * if not a special request and some data was xferred then it
		 * it is not an error yet
		 */
		if (bp != un->un_sbufp &&
		    (pkt->pkt_state & STATE_XFERRED_DATA)) {
			rval = COMMAND_DONE;
		} else {
			rval = COMMAND_DONE_ERROR_RECOVERED;
		}

		if (un->un_laststate >= ST_STATE_OPEN){
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "blank check\n");
			un->un_eof = ST_EOM;
		}
		if ((CDBP(pkt)->scc_cmd == SCMD_SPACE) &&
		    (un->un_dp->options & ST_KNOWS_EOD) &&
		    (severity = STERR_INFORMATIONAL)) {
			/*
			 * we were doing a fast forward by skipping
			 * multiple fmk at the time
			 */
			bp->b_flags |= B_ERROR;
			severity = STERR_RECOVERED;
			rval	 = COMMAND_DONE;
		}
		break;

	case KEY_WRITE_PROTECT:
		if (st_wrongtapetype(un)) {
			un->un_status = SUN_KEY_WRONGMEDIA;
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN, wrongtape);
			severity = STERR_UNKNOWN;
		} else
			severity = STERR_FATAL;
		rval = COMMAND_DONE_ERROR;
		bp->b_error = EACCES;
		break;

	case KEY_UNIT_ATTENTION:
		if (un->un_laststate <= ST_STATE_OPENING &&
				un->un_lastop == ST_OP_CTL) {
			severity = STERR_INFORMATIONAL;
			rval = COMMAND_DONE_ERROR;
		} else {
			severity = STERR_FATAL;
			rval = COMMAND_DONE_ERROR;
		}
		un->un_fileno = -1;
		break;

	case KEY_NOT_READY:
		/*
		 * XXX FIX ME XXX
		 */
		severity = STERR_INFORMATIONAL;
		rval = COMMAND_DONE_ERROR;
		break;

	case KEY_ABORTED_COMMAND:

		if (sensep->es_eom) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
				"eot on aborted command\n");
			un->un_eof = ST_EOM;
			severity = STERR_INFORMATIONAL;
			rval = COMMAND_DONE;
		} else {
			/*
			 * Probably a parity error...
			 */
			goto canretry;
		}
		break;
	default:
		if (sensep->es_ili) {
			/*
			 * Variable length records again:
			 * in case sense key is something weird
			 */
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "Undecoded Sense Key '%s' and variable length\n",
				sense_keys[un->un_status]);
			if ((un->un_dp->options & ST_VARIABLE) && resid > 0) {
				/*
				 * XXX! Ugly
				 */
				pkt->pkt_resid = resid;
				rval = COMMAND_DONE;
			} else {
				/*
				 * don't care if resid < 0 & variable mode
				 */
				severity = STERR_FATAL;
				rval = COMMAND_DONE_ERROR;
				bp->b_error = EINVAL;
			}
		} else {
			/*
			 * Undecoded sense key.	 Try retries and hope
			 * that will fix the problem.  Otherwise, we're
			 * dead.
			 */
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "Unhandled Sense Key '%s'\n",
			    sense_keys[un->un_status]);
		canretry:
			if ((int) un->un_retry_ct++ < st_retry_count) {
				severity = STERR_RETRYABLE;
				rval = QUE_COMMAND;
			} else {
				severity = STERR_FATAL;
				rval = COMMAND_DONE_ERROR;
			}
		}
	}

	if (DEBUGGING ||
		(un->un_laststate > ST_STATE_OPENING &&
			severity >= st_error_level)) {
		scsi_errmsg(ST_SCSI_DEVP, pkt, st_label, severity,
		    bp->b_blkno, un->un_err_blkno, scsi_cmds, sensep);
		if (sensep->es_filmk)
			scsi_log(ST_DEVINFO, st_label, CE_CONT,
			    "File Mark Detected\n");
		if (sensep->es_eom)
			scsi_log(ST_DEVINFO, st_label, CE_CONT,
			    "End-of-Media Detected\n");
		if (sensep->es_ili)
			scsi_log(ST_DEVINFO, st_label, CE_CONT,
			    "Incorrect Length Indicator Set\n");

	}
	return (rval);
}

static int
st_wrongtapetype(struct scsi_tape *un)
{

	/*
	 * Hack to handle  600A, 600XTD, 6150 && 660 vs. 300XL tapes...
	 */

	if (un->un_dp && (un->un_dp->options & ST_QIC) && un->un_mspl) {
		switch (un->un_dp->type) {
		case ST_TYPE_WANGTEK:
		case ST_TYPE_ARCHIVE:
			/*
			 * If this really worked, we could go off of
			 * the density codes set in the modesense
			 * page. For this drive, 0x10 == QIC-120,
			 * 0xf == QIC-150, and 0x5 should be for
			 * both QIC-24 and, maybe, QIC-11. However,
			 * the h/w doesn't do what the manual says
			 * that it should, so we'll key off of
			 * getting a WRITE PROTECT error AND wp *not*
			 * set in the mode sense information.
			 */
			/*
			 * XXX but we already know that status is
			 * write protect, so don't check it again.
			 */

			if (un->un_status == KEY_WRITE_PROTECT &&
						un->un_mspl->wp == 0) {
				return (1);
			}
			break;
		default:
			break;
		}
	}
	return (0);
}

static int
st_check_error(struct scsi_tape *un)
{
	struct buf *bp = un->un_runq;
	register struct scsi_pkt *pkt = BP_PKT(bp);
	register action;

	if (SCBP(pkt)->sts_busy) {
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG, "unit busy\n");
		if ((int) un->un_retry_ct++ < st_retry_count) {
			timeout(strestart, (caddr_t)un, ST_BSY_TIMEOUT);
			action = JUST_RETURN;
		} else {
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "unit busy too long\n");
			if (scsi_reset (ROUTE, RESET_TARGET) == 0) {
				(void) scsi_reset (ROUTE, RESET_ALL);
			}
			action = COMMAND_DONE_ERROR;
		}
	} else if (SCBP(pkt)->sts_chk) {
		/*
		 * we should only get here if the auto rqsense failed
		 * thru a uscsi cmd without autorequest sense
		 * so we just try again
		 */
		action = QUE_SENSE;
	} else {
		action = COMMAND_DONE;
	}
	return (action);
}

static void
st_calc_bnum(struct scsi_tape *un, struct buf *bp)
{
	register int n;

	if (un->un_dp->options & ST_VARIABLE) {
		n = ((bp->b_bcount - bp->b_resid  == 0)? 0: 1);
		un->un_bytes_xferred += (bp->b_bcount - bp->b_resid)/1000;
	} else {
		n = ((bp->b_bcount - bp->b_resid) >> SECDIV);
	}
	un->un_blkno += n;
}

static void
st_set_state(struct scsi_tape *un)
{
	struct buf *bp = un->un_runq;
	struct scsi_pkt *sp = BP_PKT(bp);
	struct uscsi_cmd *ucmd;


	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "st_set_state: un_eof=%x  fmneeded=%x  pkt_resid=0x%x (%d)\n",
		un->un_eof, un->un_fmneeded, sp->pkt_resid, sp->pkt_resid);

	if (bp != un->un_sbufp) {
		if (DEBUGGING && sp->pkt_resid) {
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "pkt_resid %d bcount %d\n",
			    sp->pkt_resid, bp->b_bcount);
		}
		bp->b_resid = sp->pkt_resid;
		st_calc_bnum(un, bp);
		if (bp->b_flags & B_READ) {
			un->un_lastop = ST_OP_READ;
			un->un_fmneeded = 0;
		} else {
			un->un_lastop = ST_OP_WRITE;
			if (un->un_dp->options & ST_REEL) {
				un->un_fmneeded = 2;
			} else {
				un->un_fmneeded = 1;
			}
		}
	} else {
		char saved_lastop = un->un_lastop;

		un->un_lastop = ST_OP_CTL;

		switch ((int)bp->b_forw) {
		case SCMD_WRITE:
			bp->b_resid = sp->pkt_resid;
			un->un_lastop = ST_OP_WRITE;
			st_calc_bnum(un, bp);
			if (un->un_dp->options & ST_REEL) {
				un->un_fmneeded = 2;
			} else {
				un->un_fmneeded = 1;
			}
			break;
		case SCMD_READ:
			bp->b_resid = sp->pkt_resid;
			un->un_lastop = ST_OP_READ;
			st_calc_bnum(un, bp);
			un->un_fmneeded = 0;
			break;
		case SCMD_WRITE_FILE_MARK:
			un->un_eof = ST_NO_EOF;
			un->un_fileno += (bp->b_bcount - bp->b_resid);
			un->un_blkno = 0;
			if (un->un_dp->options & ST_REEL) {
				un->un_fmneeded -=
					(bp->b_bcount - bp->b_resid);
				if (un->un_fmneeded < 0)
					un->un_fmneeded = 0;
			} else
				un->un_fmneeded = 0;

			break;
		case SCMD_REWIND:
			un->un_eof = ST_NO_EOF;
			un->un_fileno = 0;
			un->un_blkno = 0;
			break;

		case SCMD_SPACE:
		{
			int space_fmk, count;

			count = space_cnt(bp->b_bcount);
			space_fmk = ((bp->b_bcount) & (1<<24))? 1: 0;


			if (count >= 0) {
				if (space_fmk) {
					un->un_eof = ST_NO_EOF;
					un->un_fileno += (count - bp->b_resid);
					un->un_blkno = 0;
				} else {
					un->un_blkno += count - bp->b_resid;
				}
			} else if (count < 0) {
				if (space_fmk) {
					un->un_fileno -=
					    ((-count) - bp->b_resid);
					if (un->un_fileno < 0) {
						un->un_fileno = 0;
						un->un_blkno = 0;
					} else
						un->un_blkno = INF;
				} else {
					if (un->un_eof >= ST_EOF_PENDING) {
					/*
					 * we stepped back into
					 * a previous file; we are not
					 * making an effort to pretend that
					 * we are still in the current file
					 * ie. logical == physical position
					 * and leave it to stioctl to correct
					 */
						if (un->un_fileno > 0) {
							un->un_fileno--;
							un->un_blkno = INF;
						} else {
							un->un_blkno = 0;
						}
					} else
						un->un_blkno -=
						    (-count) - bp->b_resid;
				}
			}
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "aft_space rs %d fil %d blk %d\n",
			    bp->b_resid, un->un_fileno, un->un_blkno);
			break;
		}
		case SCMD_LOAD:
			if (bp->b_bcount&0x1) {
				un->un_fileno = 0;
			} else {
				un->un_fileno = -1;
			}
			un->un_density_known = 0;
			un->un_eof = ST_NO_EOF;
			un->un_blkno = 0;
			break;
		case SCMD_ERASE:
			un->un_eof = ST_NO_EOF;
			un->un_blkno = 0;
			un->un_fileno = 0;
			break;
		case SCMD_MODE_SELECT:
		case SCMD_MODE_SENSE:
		case SCMD_TEST_UNIT_READY:
			un->un_lastop = saved_lastop;
			break;
		default:
			if ((ucmd = BP_UCMD(bp)) != 0) {
				if (ucmd->uscsi_flags & USCSI_SILENT) {
					break;
				}
			}
			ST_DEBUG2(ST_DEVINFO, st_label, CE_WARN,
			    "unknown cmd causes loss of state\n");
			un->un_fileno = -1;
			break;
		}
	}

	un->un_err_resid = bp->b_resid;
	un->un_err_fileno = un->un_fileno;
	un->un_err_blkno = un->un_blkno;
	un->un_retry_ct = 0;

	/*
	 * If we've seen a filemark via the last read operation
	 * advance the file counter, but mark things such that
	 * the next read operation gets a zero count. We have
	 * to put this here to handle the case of sitting right
	 * at the end of a tape file having seen the file mark,
	 * but the tape is closed and then re-opened without
	 * any further i/o. That is, the position information
	 * must be updated before a close.
	 */

	if (un->un_lastop == ST_OP_READ && un->un_eof == ST_EOF_PENDING) {
		/*
		 * If we're a 1/2" tape, and we get a filemark
		 * right on block 0, *AND* we were not in the
		 * first file on the tape, and we've hit logical EOM.
		 * We'll mark the state so that later we do the
		 * right thing (in stclose(), ststrategy() or
		 * stioctl()).
		 *
		 */
		if ((un->un_dp->options & ST_REEL) &&
		    un->un_blkno == 0 && un->un_fileno > 0) {
			un->un_eof = ST_EOT_PENDING;
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "eot pending\n");
			un->un_fileno++;
			un->un_blkno = 0;
		} else if (BSD_BEHAVIOR) {
			/*
			 * If the read of the filemark was a side effect
			 * of reading some blocks (i.e., data was actually
			 * read), then the EOF mark is pending and the
			 * bump into the next file awaits the next read
			 * operation (which will return a zero count), or
			 * a close or a space operation, else the bump
			 * into the next file occurs now.
			 */
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "resid=%x, bcount=%x\n",
				bp->b_resid, bp->b_bcount);
			if (bp->b_resid != bp->b_bcount) {
				un->un_eof = ST_EOF;
			} else {
				un->un_eof = ST_NO_EOF;
				un->un_fileno++;
				un->un_blkno = 0;
			}
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "eof of file %d, un_eof=%d\n",
			    un->un_fileno, un->un_eof);
		} else if (SVR4_BEHAVIOR) {
			/*
			 * If the read of the filemark was a side effect
			 * of reading some blocks (i.e., data was actually
			 * read), then the next read should return 0
			 */
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "resid=%x, bcount=%x\n",
			    bp->b_resid, bp->b_bcount);
			if (bp->b_resid == bp->b_bcount) {
				un->un_eof = ST_EOF;
			}
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "eof of file=%d, un_eof=%d\n",
			    un->un_fileno, un->un_eof);
		}
	}
}


static void
clean_print(dev_info_t *dev, char *label, u_int level,
	char *title, char *data, int len)
{
	int	i;
	char	buf[256];

	sprintf(buf, "%s: ", title);
	for (i = 0; i < len; i++) {
		sprintf(&buf[strlen(buf)], "0x%x ", (data[i] & 0xff));
	}
	sprintf(&buf[strlen(buf)], "\n");

	scsi_log(dev, label, level, "%s", buf);
}

/*
 * Conditionally enabled debugging
 */
#ifdef	STDEBUG
static void
st_debug_cmds(struct scsi_tape *un, int com, int count, int wait)
{
	char tmpbuf[64];

	ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
	    "cmd=%s count=0x%x (%d)	 %ssync\n",
	    scsi_cmd_name(com, scsi_cmds, tmpbuf),
	    count, count,
	    wait == ASYNC_CMD ? "a" : "");
}

#endif	/* STDEBUG */

/*
 * this is very specific to exabyte
 */
static int
st_report_soft_errors(dev_t dev)
{
	struct scsi_pkt *rqpkt = 0;
	struct scsi_device *devp;
	u_char *sensep;
	int amt;
	int rval = 0;
	struct buf *bp;

	GET_SOFT_STATE(dev);

	devp = ST_SCSI_DEVP;

	/*
	 * allocate pkt
	 */
	bp = scsi_alloc_consistent_buf(&devp->sd_address, (struct buf *) NULL,
	    TAPE_SENSE_LENGTH, B_READ, NULL_FUNC, NULL);
	if (!bp) {
		return (-1);
	}
	rqpkt = scsi_init_pkt(&devp->sd_address,
	    (struct scsi_pkt *) NULL, (opaque_t) bp, CDB_GROUP0, 1, 0,
	    PKT_CONSISTENT, NULL_FUNC, NULL);
	if (!rqpkt) {
		rval = -1;
		goto done;
	}
	sensep = (u_char *) bp->b_un.b_addr;

	makecom_g0(rqpkt, devp, FLAG_NOPARITY,
	    SCMD_REQUEST_SENSE, 0, TAPE_SENSE_LENGTH);
	/*
	 * set CLRCNT (byte 5, bit 7 which clears the error counts)
	 */
	((union scsi_cdb *)(rqpkt)->pkt_cdbp)->g0_vu_1 = 1;
	rqpkt->pkt_time = st_io_time;

	/*
	 * do a request sense to retrieve soft error statistics
	 */
	bzero((caddr_t) sensep, SENSE_LENGTH);
	if (scsi_poll(rqpkt) < 0) {
		if (scsi_poll(rqpkt) < 0) {
			rval = -1;
			ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
			    "scsi_poll failed\n");
			goto done;
		}
	} else if (SCBP(rqpkt)->sts_busy) {
		rval = -1;
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "scsi_poll failed\n");
		goto done;
	}

	/*
	 * was there enough data?
	 */
	amt = TAPE_SENSE_LENGTH - rqpkt->pkt_resid;
	if ((rqpkt->pkt_state & STATE_XFERRED_DATA) == 0 ||
	    (amt < 19)) {
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "not enough data, amt=%x\n", amt);
		rval = -1;
		goto done;
	}
	if (amt >= 19) {
		u_int count;
		scsi_log(ST_DEVINFO, st_label, CE_NOTE,
		    "!Soft Error Report:\n");
		count = sensep[16] << 16 | sensep[17] << 8 | sensep[18];
		count &= 0xffffff;
		scsi_log(ST_DEVINFO, st_label, CE_CONT,
		    "!read/write error counter: %d\n", count);
		scsi_log(ST_DEVINFO, st_label, CE_CONT,
		    "!number of bytes transferred: %dK\n",
			un->un_bytes_xferred);
		if (un->un_bytes_xferred) {
			scsi_log(ST_DEVINFO, st_label, CE_CONT,
			    "!error_rate: %d%%\n",
			    (count * 100)/un->un_bytes_xferred);
		}
	}
	if (amt >= 22) {
		scsi_log(ST_DEVINFO, st_label, CE_CONT,
		    "!unit sense: 0x%b 0x%b 0x%b\n",
		    sensep[19], SENSE_19_BITS,
		    sensep[20], SENSE_20_BITS,
		    sensep[21], SENSE_21_BITS);
	}
	if (amt >= 27) {
		scsi_log(ST_DEVINFO, st_label, CE_CONT,
		    "!tracking retry counter: %d\n",
		    sensep[26]);
		scsi_log(ST_DEVINFO, st_label, CE_CONT,
		    "!read/write retry counter: %d\n",
		    sensep[27]);
	}

done:
	if (rqpkt) {
		scsi_free_consistent_buf(bp);
		scsi_destroy_pkt(rqpkt, NULL);
	}
	if (rval) {
		ST_DEBUG2(ST_DEVINFO, st_label, SCSI_DEBUG,
		    "soft error reporting failed\n");
	}
	return (rval);
}
