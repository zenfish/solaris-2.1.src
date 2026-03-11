/*
 * Copyright (c) 1988-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sd.c 1.59	92/10/13 SMI"

/*
 * SCSI disk driver
 * Tagged Queuing Support
 */

/*
 * Includes, Declarations and Local Data
 */

#include <sys/scsi/scsi.h>
#include <sys/dkbad.h>
#include <sys/dklabel.h>
#include <sys/dkio.h>
#include <sys/cdio.h>
#include <sys/vtoc.h>
#include <sys/scsi/targets/sddef.h>
#include <sys/stat.h>
#include <sys/kstat.h>

#ifdef TRACE
#include	<sys/vtrace.h>
#endif	/* TRACE */

/*
 * Global Error Levels for Error Reporting
 */
int sd_error_level	= SCSI_ERR_RETRYABLE;

/*
 * Local Static Data
 */

static int sd_io_time		= SD_IO_TIME;
static int sd_retry_count	= SD_RETRY_COUNT;
static int sd_rot_delay		= 4;	/* default 4ms Rotation delay */

/*
 * Local Function Prototypes
 */

static int sdopen(dev_t *dev_p, int flag, int otyp, cred_t *cred_p);
static int sdclose(dev_t dev, int flag, int otyp, cred_t *cred_p);
static int sdstrategy(struct buf *bp);
static int sddump(dev_t dev, caddr_t addr, daddr_t blkno, int nblk);
static int sdioctl(dev_t, int, int, int, cred_t *, int *);
static int sdread(dev_t dev, struct uio *uio, cred_t *cred_p);
static int sdwrite(dev_t dev, struct uio *uio, cred_t *cred_p);
static int sd_prop_op(dev_t, dev_info_t *, ddi_prop_op_t, int,
    char *, caddr_t, int *);


static int sd_doprobe(struct scsi_device *devp, int (*f)());
static void sd_validate_geometry(struct scsi_disk *un, int (*f)());
static int sd_winchester_exists(struct scsi_disk *un,
	struct scsi_pkt *rqpkt, int (*canwait)());
static int sd_read_capacity(struct scsi_disk *un,
	struct scsi_capacity *cptr);
static void sd_uselabel(struct scsi_disk *un, struct dk_label *l);

static int sdrw(dev_t dev, struct uio *uio, int rw);
static void sdmin(struct buf *bp);
static void sduscsimin(struct buf *bp);

static int sdioctl_cmd(dev_t, struct uscsi_cmd *, enum uio_seg, enum uio_seg);

static void sdstart(struct scsi_disk *un);
static int sdrunout(caddr_t arg);
static void sddone(struct scsi_disk *un, struct buf *bp);
static void make_sd_cmd(struct scsi_disk *un, struct buf *bp, int (*f)());

static int sd_check_wp(dev_t dev);
static int sd_unit_ready(dev_t dev);
static int sd_lock_unlock(dev_t dev, int flag);
static void sdrestart(caddr_t arg);
static void sd_restart_unit(register struct scsi_disk *un);
static int sd_start_stop(dev_t dev, caddr_t  data);
static int sd_eject(dev_t dev);
#ifdef MULTI_INIT
static int sd_reserve_release(dev_t dev, int cmd);
#endif /* MULTI_INIT */

static void sdintr(struct scsi_pkt *pkt);
static int sd_handle_incomplete(struct scsi_disk *un, struct buf *bp);
static int sd_handle_sense(struct scsi_disk *un, struct buf *bp);
static int sd_handle_autosense(struct scsi_disk *un, struct buf *bp);
static int sd_decode_sense(struct scsi_disk *un, struct buf *bp,
    struct scsi_status *statusp, u_long state, u_char resid);
static int sd_check_error(struct scsi_disk *un, struct buf *bp);
static int sd_handle_ua(struct scsi_disk *un);
static int sd_handle_mchange(struct scsi_disk *un);
static void sd_ejected(struct scsi_disk *un);
static void sd_not_ready(struct scsi_disk *un, struct scsi_pkt *pkt);
static void sd_offline(struct scsi_disk *un, int bechatty);

/*
 * CD rom specific staff
 */
static int sr_sector_mode(dev_t dev, int mode);

static int sr_pause_resume(dev_t dev, caddr_t data);
static int sr_play_msf(dev_t dev, caddr_t data, int flag);
static int sr_play_trkind(dev_t dev, caddr_t data, int flag);
static int sr_volume_ctrl(dev_t dev, caddr_t  data, int flag);
static int sr_read_subchannel(dev_t dev, caddr_t data, int flag);
static int sr_read_mode2(dev_t dev, caddr_t data, int flag);
static int sr_read_mode1(dev_t dev, caddr_t data, int flag);
static int sr_read_tochdr(dev_t dev, caddr_t data, int flag);
static int sr_read_tocentry(dev_t dev, caddr_t data, int flag);

/*
 * Vtoc Control
 */
static void sd_build_user_vtoc(struct scsi_disk *un, struct vtoc *vtoc);
static int sd_build_label_vtoc(struct scsi_disk *un, struct vtoc *vtoc);
static int sd_write_label(dev_t dev);

/*
 * Error and Logging Functions
 */
static void clean_print(dev_info_t *dev, char *label, u_int level,
	char *title, char *data, int len);
static void inq_fill(char *p, int l, char *s);


/*
 * Configuration Routines
 */
static int sdinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int sdidentify(dev_info_t *devi);
static int sdprobe(dev_info_t *devi);
static int sdattach(dev_info_t *devi, ddi_attach_cmd_t cmd);

extern struct scsi_key_strings scsi_cmds[];

/*
 *
 * Drive Type Table
 *
 * The only use for this table is to note which *special*
 * drives have problems that we should watch out for, else
 * generic CCS should suffice.
 *
 */


static struct sd_drivetype sdspecial[] = {
/* Emulex MD21 */
	{ "DASD", CTYPE_MD21, 0, 8, "EMULEX  ", 4, "MD21"},
};
#define	SDNSPECIAL	(sizeof (sdspecial) / (sizeof (sdspecial[0])))

static void *sd_state;
static int sd_max_instance;
static char *sd_label = "sd";

static char *diskokay = "disk okay\n";

#if DEBUG || lint
#define	SDDEBUG
#endif

/*
 * Debugging macros
 */
#ifdef	SDDEBUG
static int sddebug = 0;
#define	DEBUGGING	((scsi_options & SCSI_DEBUG_TGT) && sddebug > 1)
#define	SD_DEBUG	if (sddebug == 1) scsi_log
#define	SD_DEBUG2	if (sddebug > 1) scsi_log
#else	/* SDDEBUG */
#define	sddebug		(0)
#define	DEBUGGING	(0)
#define	SD_DEBUG	if (0) scsi_log
#define	SD_DEBUG2	if (0) scsi_log
#endif

/*
 * we use pkt_private area for storing bp and retry_count
 */
struct sd_pkt_private {
	struct buf	*sdpp_bp;
	int		 sdpp_retry_count;
};

#define	PP_LEN	(sizeof (struct sd_pkt_private))

#define	PKT_SET_BP(pkt, bp)	\
	((struct sd_pkt_private *) pkt->pkt_private)->sdpp_bp = bp
#define	PKT_GET_BP(pkt) \
	(((struct sd_pkt_private *) pkt->pkt_private)->sdpp_bp)


#define	PKT_SET_RETRY_CNT(pkt, n) \
	((struct sd_pkt_private *) pkt->pkt_private)->sdpp_retry_count = n

#define	PKT_GET_RETRY_CNT(pkt) \
	(((struct sd_pkt_private *) pkt->pkt_private)->sdpp_retry_count)

#define	PKT_INCR_RETRY_CNT(pkt, n) \
	((struct sd_pkt_private *) pkt->pkt_private)->sdpp_retry_count += n

static struct driver_minor_data {
	char	*name;
	int	minor;
	int	type;
} sd_minor_data[] = {
	{"a", 0, S_IFBLK},
	{"b", 1, S_IFBLK},
	{"c", 2, S_IFBLK},
	{"d", 3, S_IFBLK},
	{"e", 4, S_IFBLK},
	{"f", 5, S_IFBLK},
	{"g", 6, S_IFBLK},
	{"h", 7, S_IFBLK},
	{"a,raw", 0, S_IFCHR},
	{"b,raw", 1, S_IFCHR},
	{"c,raw", 2, S_IFCHR},
	{"d,raw", 3, S_IFCHR},
	{"e,raw", 4, S_IFCHR},
	{"f,raw", 5, S_IFCHR},
	{"g,raw", 6, S_IFCHR},
	{"h,raw", 7, S_IFCHR},
	{0}
};

/*
 * Urk!
 */
#define	SET_BP_ERROR(bp, err)	\
	(bp)->b_error = (bp)->b_oerror = (err), bp->b_flags |= B_ERROR

#define	IOSP	KSTAT_IO_PTR(un->un_stats)



#define	GET_SOFT_STATE(dev)						\
	register struct scsi_disk *un;					\
	register int instance, part;					\
									\
	part = SDPART(dev);						\
	instance = SDUNIT(dev);						\
	if ((un = ddi_get_soft_state(sd_state, instance)) == NULL)	\
		return (ENXIO);


/*
 * Configuration Data
 */

/*
 * Device driver ops vector
 */

static struct cb_ops sd_cb_ops = {

	sdopen,			/* open */
	sdclose,		/* close */
	sdstrategy,		/* strategy */
	nodev,			/* print */
	sddump,			/* dump */
	sdread,			/* read */
	sdwrite,		/* write */
	sdioctl,		/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	sd_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_64BIT | D_MP | D_NEW	/* Driver compatibility flag */

};

static struct dev_ops sd_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	sdinfo,			/* info */
	sdidentify,		/* identify */
	sdprobe,		/* probe */
	sdattach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	&sd_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* bus operations */
};

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops,		/* Type of module. This one is a driver */
	"SCSI Direct Access Disk Driver",	/* Name of the module. */
	&sd_ops,	/* driver ops */
};



static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

#ifndef lint
static char _depends_on[] = "misc/scsi";
#endif /* lint */

/* ARGSUSED */
_init(void)
{
	int e;

	if ((e = ddi_soft_state_init(&sd_state, sizeof (struct scsi_disk),
	    SD_MAXUNIT)) != 0)
		return (e);

	if ((e = mod_install(&modlinkage)) != 0)
		ddi_soft_state_fini(&sd_state);

	return (e);
}

_fini()
{
	int e;

	if ((e = mod_remove(&modlinkage)) != 0)
		return (e);

	ddi_soft_state_fini(&sd_state);

	return (e);
}

_info(modinfop)
	struct modinfo *modinfop;
{

	return (mod_info(&modlinkage, modinfop));
}

#endif	/* !BUILD_STATIC */

/*
 * Autoconfiguration Routines
 */

static int
sdidentify(dev_info_t *dev)
{
	if (strcmp(ddi_get_name(dev), sd_label) == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

static int
sdprobe(dev_info_t *devi)
{
	register struct scsi_device *devp;
	int instance;

	devp = (struct scsi_device *) ddi_get_driver_private(devi);

	instance = ddi_get_instance(devi);

	/*
	 * Keep a count of how many disks we have for the
	 * Runout Routine.
	 */
	if (instance > sd_max_instance)
		sd_max_instance = instance;

	if (ddi_get_soft_state(sd_state, instance) != NULL)
		return (DDI_PROBE_PARTIAL);

	/*
	 * Turn around and call utility probe routine
	 * to see whether we actually have a disk at
	 * this SCSI nexus.
	 */

	return (sd_doprobe(devp, NULL_FUNC));
}

/*ARGSUSED*/
static int
sdattach(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	int instance;
	register struct scsi_device *devp;
	struct driver_minor_data *dmdp;
	struct scsi_disk *un;
	char *node_type;
	char name[48];

	devp = (struct scsi_device *) ddi_get_driver_private(devi);
	instance = ddi_get_instance(devi);

	un = (struct scsi_disk *) ddi_get_soft_state(sd_state, instance);
	devp->sd_private = (opaque_t) un;

	for (dmdp = sd_minor_data; dmdp->name != NULL; dmdp++) {
		switch (un->un_dp->ctype) {
		case CTYPE_CDROM:
			node_type = DDI_NT_CD_CHAN;
			break;
		default:
			node_type = DDI_NT_BLOCK_CHAN;
			break;
		}
		sprintf(name, "%s", dmdp->name);
		if (ddi_create_minor_node(devi, name, dmdp->type,
		    (instance << 3) | dmdp->minor,
		    node_type, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(devi, NULL);
			/*
			 * Free Resouces alocatted in sd_doprobe
			 */
			if (un) {
				register struct sd_drivetype *dp;

				sema_destroy(&un->un_semoclose);
				cv_destroy (&un->un_sbuf_cv);
				freerbuf (un->un_sbufp);

				scsi_free_consistent_buf(un->un_rqs_bp);
				scsi_destroy_pkt(un->un_rqs, NULL);
				for (dp = sdspecial;
				    dp < &sdspecial[SDNSPECIAL]; dp++) {
					/*
					 * It turns out that order
					 * is important for strcmp()!
					 */
					if (bcmp(devp->sd_inq->inq_vid,
					    dp->vid,
					    strlen(dp->vid)) == 0 &&
					    bcmp(devp->sd_inq->inq_pid,
						dp->pid,
						strlen(dp->pid)) == 0) {
						un->un_dp = 0;
						break;
					}
				}
				if (un->un_dp != NULL) {
					kmem_free((caddr_t) un->un_dp,
					    sizeof (*un->un_dp));
				}
				ddi_soft_state_free(sd_state, instance);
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
	mutex_enter(SD_MUTEX);

	/*
	 * enable autorequest sense; keep the rq packet around in case
	 * the autorequest sense fails because of a busy condition
	 */
	un->un_arq_enabled =
	    ((scsi_ifsetcap(ROUTE, "auto-rqsense", 1, 1) == 1)? 1: 0);

	SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "auto request sense %s\n",
	    (un->un_arq_enabled ? "enabled" : "disabled"));

	sd_validate_geometry(un, NULL_FUNC);

	/*
	 * If this is a removable media device,
	 * invalidate the geometry in order to
	 * force the geometry to be re-examined
	 * at open time.
	 */
	if (ISREMOVABLE(un))
		un->un_gvalid = 0;
	mutex_exit(SD_MUTEX);

	return (DDI_SUCCESS);
}

static int
sd_doprobe(struct scsi_device *devp, int (*canwait)())
{
	auto struct scsi_capacity cbuf;
	register struct scsi_pkt *rqpkt = (struct scsi_pkt *) 0;
	register struct scsi_disk *un = (struct scsi_disk *) 0;
	register struct sd_drivetype *dp;
	register int rval = DDI_PROBE_PARTIAL;
	int made_dp = 0;
	int instance;
	int km_flags = (canwait != NULL_FUNC)? KM_SLEEP : KM_NOSLEEP;
	struct buf *bp;

	/*
	 * Call the routine scsi_probe to do some of the dirty work.
	 * If the INQUIRY command succeeds, the field sd_inq in the
	 * device structure will be filled in. The sd_sense structure
	 * will also be allocated.
	 */

	switch (scsi_probe(devp, canwait)) {
	default:
	case SCSIPROBE_NORESP:
	case SCSIPROBE_NONCCS:
	case SCSIPROBE_NOMEM:
	case SCSIPROBE_FAILURE:
	case SCSIPROBE_BUSY:
		return (rval);

	case SCSIPROBE_EXISTS:
		switch (devp->sd_inq->inq_dtype) {
		case DTYPE_DIRECT:
			SD_DEBUG2(devp->sd_dev, sd_label, SCSI_DEBUG,
			    "sdprobe: DTYPE_DIRECT\n");
			break;
		case DTYPE_RODIRECT:
			SD_DEBUG2(devp->sd_dev, sd_label, SCSI_DEBUG,
			    "sdprobe: DTYPE_RODIRECT\n");
			break;
		case DTYPE_NOTPRESENT:
		default:
			return (rval);
		}
	}


	/*
	 * Allocate a request sense packet.
	 */
	bp = scsi_alloc_consistent_buf(&devp->sd_address, (struct buf *) NULL,
	    SENSE_LENGTH, B_READ, canwait, NULL);
	if (!bp) {
		return (rval);
	}

	rqpkt = scsi_init_pkt(&devp->sd_address,
	    (struct scsi_pkt *) NULL, (opaque_t) bp, CDB_GROUP0, 1, PP_LEN,
	    PKT_CONSISTENT, canwait, NULL);
	if (!rqpkt) {
		goto error;
	}
	*((caddr_t *) &devp->sd_sense) = bp->b_un.b_addr;


	makecom_g0(rqpkt, devp, FLAG_NOPARITY,
	    SCMD_REQUEST_SENSE, 0, SENSE_LENGTH);

	/*
	 * The actual unit is present.
	 *
	 * The attach routine will check validity of label
	 * (and print out whether it is there).
	 *
	 * Now is the time to fill in the rest of our info..
	 */
	instance = ddi_get_instance(devp->sd_dev);

	if (ddi_soft_state_zalloc(sd_state, instance) != DDI_SUCCESS)
		goto error;

	un = ddi_get_soft_state(sd_state, instance);

	un->un_sbufp = getrbuf(km_flags);
	if (un->un_sbufp == (struct buf *) NULL) {
		goto error;
	}

	rqpkt->pkt_comp = sdintr;
	rqpkt->pkt_time = sd_io_time;

	rqpkt->pkt_flags |= (FLAG_SENSING | FLAG_HEAD);

	un->un_rqs = rqpkt;
	un->un_sd = devp;
	un->un_rqs_bp = bp;

	/*
	 * initialize open and exclusive open flags, used for CD only.
	 */
	un->un_exclopen = 0;

	sema_init (&un->un_semoclose, 1, "sd_o", SEMA_DRIVER, devp->sd_lkarg);
	cv_init(&un->un_sbuf_cv, "sd_sbuf_cv", CV_DRIVER, NULL);

	if (un->un_dp == 0) {
		/*
		 * Assume CCS drive, assume parity, but call
		 * it a CDROM if it is a RODIRECT device.
		 */
		un->un_dp = (struct sd_drivetype *)
		    kmem_zalloc(sizeof (struct sd_drivetype), km_flags);
		if (!un->un_dp) {
			goto error;
		}
		made_dp = 1;
		bcopy(devp->sd_inq->inq_vid, un->un_dp->vid, VIDMAX);
		bcopy(devp->sd_inq->inq_pid, un->un_dp->pid, PIDMAX);
		un->un_dp->pidlen = PIDMAX;
		if (devp->sd_inq->inq_dtype == DTYPE_RODIRECT)
			un->un_dp->ctype = CTYPE_CDROM;
		else
			un->un_dp->ctype = CTYPE_CCS;
		un->un_dp->vidlen = VIDMAX;
		un->un_dp->name = "CCS";
		un->un_dp->options = 0;
	}

	/*
	 * If the device is not a removable media device, make sure that
	 * it can be started (if possible) with the START command, and
	 * attempt to read it's capacity too (if possible).
	 */

	cbuf.capacity = (u_long)-1;
	cbuf.lbasize = (u_long)-1;
	if (devp->sd_inq->inq_dtype == DTYPE_DIRECT && !ISREMOVABLE(un)) {
		if (sd_winchester_exists(un, rqpkt, canwait)) {
			goto error;
		}
		/*
		 * try to read capacity, but do not get upset if it fails.
		 */
		(void) sd_read_capacity(un, &cbuf);
	}

	/*
	 * Look through our list of special drives to see whether
	 * this drive is known to have special problems.
	 */

	for (dp = sdspecial; dp < &sdspecial[SDNSPECIAL]; dp++) {
		/*
		 * It turns out that order is important for strcmp()!
		 */
#define	ISVID	sd_inq->inq_vid
#define	ISPID	sd_inq->inq_pid
		if (bcmp(devp->ISVID, dp->vid, strlen(dp->vid)) == 0 &&
		    bcmp(devp->ISPID, dp->pid, strlen(dp->pid)) == 0) {
			if (made_dp) {
				kmem_free((caddr_t) un->un_dp,
				    sizeof (*un->un_dp));
			}
			un->un_dp = dp;
			break;
		}
	}

	SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "sdprobe: drive selected\n");

	if ((un->un_dp->options & SD_NOPARITY) == 0)
		rqpkt->pkt_flags &= ~FLAG_NOPARITY;
	if (un->un_dp->options & SD_NODISC)
		rqpkt->pkt_flags |= FLAG_NODISCON;

	if (cbuf.capacity != 0) {
		un->un_capacity = cbuf.capacity;
		un->un_lbasize = cbuf.lbasize;
	} else if (!ISCD(un)) {
		un->un_capacity = 0;
		un->un_lbasize = DEV_BSIZE;
	} else if (ISCD(un)) {
		un->un_capacity = -1;
		un->un_lbasize = -1;
	}

	/*
	 * If SCSI-2 tagged queueing is supported by the disk drive and
	 * by the host adapter then we will enable it.
	 */
	un->un_tagflags = 0;
	if ((scsi_options & SCSI_OPTIONS_TAG) &&
	    (devp->sd_inq->inq_rdf == RDF_SCSI2) &&
	    (devp->sd_inq->inq_cmdque)) {
		if (scsi_ifsetcap(ROUTE, "tagged-qing", 1, 1) == 1) {
			un->un_tagflags = FLAG_STAG;
				SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
				    "tagged queueing enabled\n");

			un->un_throttle = MAX_THROTTLE;
		} else if (scsi_ifgetcap(ROUTE, "untagged-qing", 0) == 1) {
			un->un_dp->options |= SD_QUEUEING;
			un->un_throttle = 3;
		} else {
			un->un_dp->options &= ~SD_QUEUEING;
			un->un_throttle = 1;
		}
	/*
	 * Does the Host Adapter Support Internal Queueing?
	 */
	} else if (scsi_ifgetcap(ROUTE, "untagged-qing", 0) == 1) {
		un->un_dp->options |= SD_QUEUEING;
		un->un_throttle = 3;
	} else {
		un->un_dp->options &= ~SD_QUEUEING;
		un->un_throttle = 1;
	}


	return (DDI_PROBE_SUCCESS);

error:
	if (bp) {
		scsi_free_consistent_buf(un->un_rqs_bp);
	}
	if (rqpkt) {
		scsi_destroy_pkt(un->un_rqs, NULL);
		devp->sd_sense = (struct scsi_extended_sense *) 0;
	}

	if (un) {
		sema_destroy(&un->un_semoclose);
		cv_destroy (&un->un_sbuf_cv);
		if (un->un_sbufp) {
			freerbuf (un->un_sbufp);
		}
		if (made_dp) {
			kmem_free((caddr_t) un->un_dp, sizeof (*un->un_dp));
		}
		ddi_soft_state_free(sd_state, instance);
		devp->sd_private = (opaque_t) 0;
	}
	return (rval);
}

static int
sd_winchester_exists(struct scsi_disk *un,
    struct scsi_pkt *rqpkt, int (*canwait)())
{
	static char *emustring = "EMULEX  MD21/S2";
	register struct scsi_pkt *pkt;
	auto caddr_t wrkbuf;
	register rval = -1;
	struct buf *bp;

	/*
	 * Get a work packet to play with. Get one with a buffer big
	 * enough for another INQUIRY command, and get one with
	 * a cdb big enough for the READ CAPACITY command.
	 */


	bp = scsi_alloc_consistent_buf(ROUTE, (struct buf *) NULL,
	    SUN_INQSIZE, B_READ, canwait, NULL);
	if (!bp) {
		return (rval);
	}
	pkt = scsi_init_pkt(ROUTE, (struct scsi_pkt *) NULL,
	    (opaque_t) bp, CDB_GROUP1, 1, PP_LEN,
	    PKT_CONSISTENT, canwait, NULL);
	if (!pkt) {
		return (rval);
	}

	*((caddr_t *) &wrkbuf) = bp->b_un.b_addr;

	/*
	 * Send a TUR & throwaway START UNIT command.
	 *
	 * If we fail on this, we don't care present what
	 * precisely is wrong. Fire off a throwaway REQUEST
	 * SENSE command if the failure is a CHECK_CONDITION.
	 *
	 */
	makecom_g0(pkt, SD_SCSI_DEVP, FLAG_NOPARITY, SCMD_TEST_UNIT_READY,
	    0, 1);
	(void) scsi_poll(pkt);

	makecom_g0(pkt, SD_SCSI_DEVP, FLAG_NOPARITY, SCMD_START_STOP, 0, 1);
	(void) scsi_poll(pkt);
	if (SCBP(pkt)->sts_chk) {
		(void) scsi_poll (rqpkt);
	}

	/*
	 * Send another Inquiry command to the target. This is necessary
	 * for non-removable media direct access devices because their
	 * Inquiry data may not be fully qualified until they are spun up
	 * (perhaps via the START command above)
	 */

	bzero(wrkbuf, SUN_INQSIZE);
	makecom_g0(pkt, SD_SCSI_DEVP, FLAG_NOPARITY, SCMD_INQUIRY, 0,
	    SUN_INQSIZE);
	if (scsi_poll(pkt) < 0)	 {
		goto out;
	} else if (SCBP(pkt)->sts_chk) {
		(void) scsi_poll (rqpkt);
	} else {
		if ((pkt->pkt_state & STATE_XFERRED_DATA) &&
		    (SUN_INQSIZE - pkt->pkt_resid) >= SUN_MIN_INQLEN) {
			bcopy(wrkbuf, (caddr_t) SD_INQUIRY, SUN_INQSIZE);
		}
	}

	/*
	 * It would be nice to attempt to make sure that there is a disk there,
	 * but that turns out to be very hard- We used to use the REZERO
	 * command to verify that a disk was attached, but some SCSI disks
	 * can't handle a REZERO command. We can't use a READ command
	 * because the disk may not be formatted yet. Therefore, we just
	 * have to believe a disk is there until proven otherwise, *except*
	 * (hack hack hack) for the MD21.
	 */

	if (bcmp(SD_INQUIRY->inq_vid, emustring, strlen(emustring)) == 0) {
		/*
		 * Don't need to set noparity- the MD21 supports it
		 */
		makecom_g0(pkt, SD_SCSI_DEVP, 0, SCMD_REZERO_UNIT, 0, 0);
		if (scsi_poll(pkt) || SCBP_C(pkt) != STATUS_GOOD) {
			if (SCBP(pkt)->sts_chk) {
				(void) scsi_poll (rqpkt);
			}
			goto out;
		}
	}

	/*
	 * At this point, we've 'succeeded' with this winchester
	 */

	rval = 0;
out:
	scsi_free_consistent_buf(bp);
	scsi_destroy_pkt(pkt, NULL);
	return (rval);
}

sd_read_capacity(struct scsi_disk *un, struct scsi_capacity *cptr)
{
	struct	scsi_pkt *pkt;
	caddr_t buffer;
	register rval = -1;
	struct buf *bp;

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "reading the drive's capacity\n");

	bp = scsi_alloc_consistent_buf(ROUTE, (struct buf *) NULL,
	    sizeof (struct scsi_capacity), B_READ, NULL_FUNC, NULL);
	if (!bp) {
		return (ENOMEM);
	}
	pkt = scsi_init_pkt(ROUTE, (struct scsi_pkt *) NULL, (opaque_t) bp,
	    CDB_GROUP1, 1, PP_LEN, PKT_CONSISTENT, NULL_FUNC, NULL);
	if (!pkt) {
		return (ENOMEM);
	}
	*((caddr_t *) &buffer) = bp->b_un.b_addr;

	makecom_g1(pkt, SD_SCSI_DEVP, FLAG_NOPARITY, SCMD_READ_CAPACITY, 0, 0);
	if (scsi_poll(pkt) >= 0 && SCBP_C(pkt) == STATUS_GOOD &&
	    (pkt->pkt_state & STATE_XFERRED_DATA) && (pkt->pkt_resid == 0)) {
		/*
		 * The returned capacity is the LBA of the last
		 * addressable logical block, so the real capacity
		 * is one greater
		 */
		cptr->capacity =
		    ((struct scsi_capacity *)buffer)->capacity+1;
		cptr->lbasize =
		    ((struct scsi_capacity *)buffer)->lbasize;
		rval = 0;
	} else {
		if (SCBP(pkt)->sts_chk) {
			(void) scsi_poll (un->un_rqs);
		}
		rval = EIO;
	}

	scsi_free_consistent_buf(bp);
	scsi_destroy_pkt(pkt, NULL);
	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "drive capacity %d block size %d\n",
	    cptr->capacity, cptr->lbasize);

	if (cptr->capacity <= 0 || cptr->lbasize <= 0) {
		cptr->capacity = (u_long) -1;
		cptr->capacity = (u_long) -1;
		rval = EIO;
	}
	return (rval);
}

/*
 * Validate the geometry for this disk, e.g.,
 * see whether it has a valid label.
 */

static void
sd_validate_geometry(struct scsi_disk *un, int (*f)())
{
	register struct scsi_pkt *pkt;
	register int fnoparity, secsize = 0;
	auto struct dk_label *dkl;
	auto char *label = 0, labelstring[128];
	auto char buf[256];

	/*
	 * Leave room for further devlopment for variable sector size
	 */
	secsize = SECSIZE_FIVETWELVE;
	un->un_secsize = secsize;

	/*
	 * take a log base 2 of sector size (sorry)
	 */
	for (un->un_secdiv = 0; secsize = secsize >> 1; un->un_secdiv++)
		;

	/*
	 * It would be nice to support sector sizes other than 512...
	 */

	if (un->un_capacity > 0 && un->un_lbasize != un->un_secsize) {
		scsi_log(SD_DEVINFO, sd_label, CE_WARN,
		    "logical block size %d not supported\n", un->un_lbasize);
		return;
	}

	if (un->un_dp->options & SD_NOPARITY)
		fnoparity = FLAG_NOPARITY;
	else
		fnoparity = 0;

	/*
	 * Only DIRECT ACCESS devices will have Sun labels.
	 * CD's supposedly have a Sun label, too
	 */

	if (SD_INQUIRY->inq_dtype == DTYPE_DIRECT || ISCD(un)) {
		int i;
		struct buf *bp;
		bp = scsi_alloc_consistent_buf(ROUTE,
		    (struct buf *) NULL, un->un_secsize, B_READ, f, NULL);
		if (!bp) {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "no bp for disk label\n");
			return;
		}
		pkt = scsi_init_pkt(ROUTE, (struct scsi_pkt *) NULL,
		    (opaque_t) bp, CDB_GROUP1, 1, PP_LEN,
		    PKT_CONSISTENT, f, NULL);
		if (!pkt) {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "no memory for disk label\n");
			return;
		}

		*((caddr_t *) &dkl) = bp->b_un.b_addr;

		bzero ((caddr_t) dkl,  un->un_secsize);
		makecom_g0(pkt, SD_SCSI_DEVP, fnoparity, SCMD_READ, 0, 1);
		/*
		 * Ok, it's ready - try to read and use the label.
		 */
		un->un_gvalid = 0;
		for (i = 0; i < 3; i++) {
			if (scsi_poll(pkt) || SCBP_C(pkt) != STATUS_GOOD ||
			    (pkt->pkt_state & STATE_XFERRED_DATA) == 0 ||
			    (pkt->pkt_resid != 0)) {
				if (i > 2 && un->un_state == SD_STATE_NIL)
					scsi_log(SD_DEVINFO, sd_label, CE_WARN,
					    "unable to read label\n");
				if (SCBP(pkt)->sts_chk) {
					(void) scsi_poll (un->un_rqs);
				}
			} else {
				/*
				 * sd_uselabel will establish
				 * that the geometry is valid
				 */
				sd_uselabel(un, dkl);
				break;
			}
		}
		/*
		 * XXX: Use Mode Sense to determine things like
		 *	rpm, geometry, from SCSI-2 compliant
		 *	peripherals
		 */
		if (un->un_g.dkg_rpm == 0)
			un->un_g.dkg_rpm = 3600;
		bcopy ((caddr_t) dkl->dkl_asciilabel,
		    (caddr_t) un->un_asciilabel,
		    LEN_DKL_ASCII);
		label = (char *) un->un_asciilabel;
		scsi_free_consistent_buf(bp);
		scsi_destroy_pkt(pkt, NULL);
	} else if (un->un_capacity < 0) {
		return;
	} else	{
		/*
		 * This is a totally bogus geometry- really need to do a mode
		 * sense.
		 */
		label = 0;
		bzero((caddr_t) &un->un_g, sizeof (struct dk_geom));
		bzero((caddr_t) &un->un_vtoc, sizeof (struct dk_vtoc));
		un->un_g.dkg_pcyl = un->un_capacity >> 5;
		un->un_g.dkg_ncyl = un->un_g.dkg_pcyl - 2;
		un->un_g.dkg_acyl = 2;
		un->un_g.dkg_nhead = 1;
		un->un_g.dkg_nsect = 32;
		un->un_g.dkg_intrlv = 1;
		un->un_g.dkg_rpm = 3000;

		un->un_g.dkg_read_reinstruct = 0;
		un->un_g.dkg_write_reinstruct = 0;

		bzero((caddr_t)un->un_map,
			NDKMAP * (sizeof (struct dk_map)));
		un->un_map['c'-'a'].dkl_cylno = 0;
		un->un_map['c'-'a'].dkl_nblk = un->un_capacity;
		inq_fill(SD_INQUIRY->inq_vid, 8, labelstring);
		scsi_log(SD_DEVINFO, sd_label, CE_CONT,
		    "?<%s %d blocks>\n", labelstring, (int) un->un_capacity);
	}

	/*
	 * Special exception for CD's without a valid label.
	 * XXX: We should do this for all disks.
	 */

	if (ISCD(un) && !un->un_gvalid) {
		/*
		 * initialize the geometry and partition table.
		 */
		bzero((caddr_t)&un->un_g, sizeof (struct dk_geom));
		bzero((caddr_t)&un->un_vtoc, sizeof (struct dk_vtoc));
		bzero((caddr_t)un->un_map, NDKMAP * (sizeof (struct dk_map)));

		/*
		 * It's CDROM, therefore, no label. But it is still necessary
		 * to set up various geometry information, and we are doing
		 * this here.
		 *
		 * For the number of sector per track, we put the maximum
		 * number, assuming a CDROM can hold up to 600 Mbytes of
		 * data. For the rpm, we use the minimum for the disk.
		 */

		un->un_g.dkg_ncyl = 1;
		un->un_g.dkg_acyl = 0;
		un->un_g.dkg_bcyl = 0;
		un->un_g.dkg_nhead = 1;
		un->un_g.dkg_nsect = 0;
		un->un_g.dkg_intrlv = 1;
		un->un_g.dkg_rpm = 200;

		un->un_g.dkg_read_reinstruct = 0;
		un->un_g.dkg_write_reinstruct = 0;

		un->un_map['a'-'a'].dkl_cylno = 0;
		un->un_map['a'-'a'].dkl_nblk = un->un_capacity;
		un->un_map['c'-'a'].dkl_cylno = 0;
		un->un_map['c'-'a'].dkl_nblk = un->un_capacity;
		un->un_gvalid = 1;
	}

	if (un->un_state == SD_STATE_NIL) {
		New_state(un, SD_STATE_CLOSED);
		/*
		 * Print out a message indicating who and what we are.
		 * If the geometry is valid, print the label string,
		 * else print vendor and product info, if available
		 */
		if (un->un_gvalid && label) {
			scsi_log(SD_DEVINFO, sd_label, CE_CONT,
			    "?<%s>\n", label);
		} else {
			inq_fill(SD_INQUIRY->inq_vid, 8, labelstring);
			inq_fill(SD_INQUIRY->inq_pid, 16, &labelstring[64]);
			sprintf(buf, "?Vendor '%s', product '%s'",
			    labelstring, &labelstring[64]);
			if (un->un_capacity > 0) {
				sprintf(&buf[strlen(buf)],
					", %d %d byte blocks\n",
					(int) un->un_capacity,
					(int) un->un_lbasize);
			} else {
				sprintf(&buf[strlen(buf)],
					", (unknown capacity)\n");
			}
			scsi_log(SD_DEVINFO, sd_label, CE_CONT, buf);
		}
		if (sddebug) {
			inq_fill(SD_INQUIRY->inq_vid, 8, labelstring);
			inq_fill(SD_INQUIRY->inq_serial, 12, &labelstring[16]);
			inq_fill(SD_INQUIRY->inq_revision, 4, &labelstring[32]);
			scsi_log(SD_DEVINFO, sd_label, CE_CONT,
			    "?%s serial number: %s - %s\n",
			    labelstring, &labelstring[16],
			    &labelstring[32]);
		}
	}
}

/*
 * Check the label for righteousity, and snarf yummos from validated label.
 * Marks the geometry of the unit as being valid.
 */

static void
sd_uselabel(struct scsi_disk *un, struct dk_label *l)
{
	static char *geom = "Label says %d blocks, Drive says %d blocks\n";
	static char *badlab = "corrupt label - %s\n";
	short *sp, sum, count;
	long capacity;

	/*
	 * Check magic number of the label
	 */
	if (l->dkl_magic != DKL_MAGIC) {
		if (un->un_state == SD_STATE_NIL)
			scsi_log(SD_DEVINFO, sd_label, CE_WARN, badlab,
			    "wrong magic number");
		return;
	}

	/*
	 * Check the checksum of the label,
	 */
	sp = (short *)l;
	sum = 0;
	count = sizeof (struct dk_label) / sizeof (short);
	while (count--)	 {
		sum ^= *sp++;
	}

	if (sum) {
		if (un->un_state == SD_STATE_NIL) {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN, badlab,
			    "label checksum failed");
		}
		return;
	}

	/*
	 * Fill in disk geometry from label.
	 */
	un->un_g.dkg_ncyl = l->dkl_ncyl;
	un->un_g.dkg_acyl = l->dkl_acyl;
	un->un_g.dkg_bcyl = 0;
	un->un_g.dkg_nhead = l->dkl_nhead;
	un->un_g.dkg_bhead = l->dkl_bhead;
	un->un_g.dkg_nsect = l->dkl_nsect;
	un->un_g.dkg_gap1 = l->dkl_gap1;
	un->un_g.dkg_gap2 = l->dkl_gap2;
	un->un_g.dkg_intrlv = l->dkl_intrlv;
	un->un_g.dkg_pcyl = l->dkl_pcyl;
	un->un_g.dkg_rpm = l->dkl_rpm;

	/*
	 * The Read and Write reinstruct values may not be vaild
	 * for older disks.
	 */
	un->un_g.dkg_read_reinstruct = l->dkl_read_reinstruct;
	un->un_g.dkg_write_reinstruct = l->dkl_write_reinstruct;

	/*
	 * If labels don't have pcyl in them, make a guess at it.
	 * The right thing, of course, to do, is to do a MODE SENSE
	 * on the Rigid Disk Geometry mode page and check the
	 * information with that. Won't work for non-CCS though.
	 */

	if (un->un_g.dkg_pcyl == 0)
		un->un_g.dkg_pcyl = un->un_g.dkg_ncyl + un->un_g.dkg_acyl;

	/*
	 * Fill in partition table.
	 */

	bcopy((caddr_t) l->dkl_map, (caddr_t) un->un_map,
	    NDKMAP * sizeof (struct dk_map));

	/*
	 * Fill in VTOC Structure.
	 */
	bcopy((caddr_t) &l->dkl_vtoc, (caddr_t) &un->un_vtoc,
	    sizeof (struct dk_vtoc));

	un->un_gvalid = 1;			/* "it's here..." */

	capacity = un->un_g.dkg_ncyl * un->un_g.dkg_nhead * un->un_g.dkg_nsect;
	if (un->un_g.dkg_acyl)
		capacity +=  (un->un_g.dkg_nhead * un->un_g.dkg_nsect);

	if (un->un_capacity > 0) {
		if (capacity > un->un_capacity &&
		    un->un_state == SD_STATE_NIL) {
			if (ISCD(un)) { /* trust the label */
				un->un_capacity = capacity;
			} else {
				scsi_log(SD_DEVINFO, sd_label, CE_WARN, badlab,
				    "bad geometry");
				scsi_log(SD_DEVINFO, sd_label, CE_CONT, geom,
				    capacity, un->un_capacity);
				un->un_gvalid = 0;	/* "No it's not!.." */
			}
		} else {
			un->un_capacity = capacity;
			SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, geom,
			    capacity, un->un_capacity);
		}
	} else {
		/*
		 * We have a situation where the target didn't give us a
		 * good 'read capacity' command answer, yet there appears
		 * to be a valid label. In this case, we'll
		 * fake the capacity.
		 */
		un->un_capacity = capacity;
	}
}


/*
 * Unix Entry Points
 */

/* ARGSUSED3 */
static int
sdopen(dev_t *dev_p, int flag, int otyp, cred_t *cred_p)
{
	register dev_t dev = *dev_p;
	register int rval;
	auto struct scsi_capacity capbuf;

	GET_SOFT_STATE(dev);
	/*
	 * We use a semaphore here in order to serialize
	 * open and close requests on the device.
	 */
	sema_p (&un->un_semoclose);

	mutex_enter(SD_MUTEX);

	if (ISCD(un)) {
		if (flag & FWRITE) {
			mutex_exit(SD_MUTEX);
			sema_v (&un->un_semoclose);
			return (EROFS);
		}

		/*
		 * check for previous exclusive open, attempt to read capacity
		 */
		if ((un->un_exclopen) ||
		    ((flag & O_EXCL) && (un->un_ocmap.regopen[otyp] != 0))){
			goto fail;
		}

		if (sd_unit_ready(dev) != 0) {
			goto fail;
		}

		if (!un->un_gvalid || (int) un->un_capacity < 0 ||
		    un->un_lbasize < 0) {
			/*
			 * New Disk has been inserted.
			 * Switch the CD drive to read 512 bps
			 */
			if (sr_sector_mode(dev, 0)) {
				goto fail;
			}


			/*
			 * For CDs, capacity has to be read every open.
			 */
			un->un_capacity = -1;
			un->un_lbasize = -1;

			mutex_exit(SD_MUTEX);
			rval = sd_read_capacity(un, &capbuf);
			mutex_enter(SD_MUTEX);
			if (rval == 0) {
				un->un_capacity = capbuf.capacity;
				un->un_lbasize = capbuf.lbasize;
			}
			if ((int) un->un_capacity < 0 || un->un_lbasize < 0) {
				un->un_gvalid = 0;
				goto fail;
			}
		}
	} else {
		/*
		 * do a test unit ready to clear any unit attention
		 * from non-cd devices.
		 */
		(void) sd_unit_ready(dev);
	}

	if (un->un_gvalid == 0) {
		sd_validate_geometry(un, SLEEP_FUNC);
	}


	/*
	 * No, don't put an else here: sdattach may validate the geometry....
	 * Attempt to guess open for format by open flags && char device
	 */

	if (!ISCD(un)) {
		if (un->un_gvalid == 0 || un->un_map[part].dkl_nblk <= 0) {
			/*
			 * Are we opening this for format(8)?
			 */
			if ((flag & (FNDELAY|FNONBLOCK)) == 0 ||
			    otyp != OTYP_CHR) {
				goto fail;
			}
		}
	}

	if (un->un_state == SD_STATE_DETACHING) {
		New_state(un, SD_STATE_OPENING);
		if (sd_unit_ready(dev) != 0) {
			sd_offline(un, 1);
			goto fail;
		}
		/*
		 * disk now back on line...
		 */
		scsi_log(SD_DEVINFO, sd_label, CE_WARN, diskokay);

	} else if ((un->un_state == SD_STATE_CLOSED) ||
	    (un->un_state == SD_STATE_NIL) ||
	    (un->un_state == SD_STATE_EJECTED)) {
		if (sd_unit_ready(dev) != 0) {
			sd_offline(un, 1);
			goto fail;
		}
		New_state(un, SD_STATE_OPENING);
	}

	/*
	 * check to see if this disk is write protected,
	 * if it is and we have not set read-only, then fail
	 */
	mutex_exit(SD_MUTEX);
	if ((flag & FWRITE) && (sd_check_wp(dev))) {
		mutex_enter(SD_MUTEX);
		New_state(un, SD_STATE_CLOSED);
		mutex_exit(SD_MUTEX);
		sema_v (&un->un_semoclose);
		return (EROFS);
	}
	mutex_enter(SD_MUTEX);

	/*
	 * If this is a removable media device, try and send
	 * a PREVENT MEDIA REMOVAL command, but don't get upset
	 * if it fails.
	 * For a CD, however, it is an error
	 */
	if (ISREMOVABLE(un) && (un->un_ocmap.regopen[otyp] == 0)) {
		mutex_exit(SD_MUTEX);
		rval = sd_lock_unlock(dev, SD_REMOVAL_PREVENT);
		mutex_enter(SD_MUTEX);
		if (ISCD(un) && rval != 0) {
			goto fail;
		}
	}

	if (otyp >= OTYPCNT) {
		New_state(un, SD_STATE_CLOSED);
		mutex_exit (SD_MUTEX);
		sema_v (&un->un_semoclose);
		return (EINVAL);
	} else if (otyp == OTYP_LYR) {
		un->un_ocmap.lyropen[part]++;
	} else {
		un->un_ocmap.regopen[otyp] |= 1<<part;
	}
	New_state(un, SD_STATE_OPEN);

	/*
	 * set up open and exclusive open flags
	 */
	if (ISCD(un) && (flag & FEXCL))
		un->un_exclopen = 1;

	mutex_exit (SD_MUTEX);

	SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG, "open of part %d type %d\n",
		part, otyp);
	if (un->un_stats == (kstat_t *) 0) {
		un->un_stats = kstat_create("sd", instance, NULL, "disk",
			KSTAT_TYPE_IO, 1, 0);
		if (un->un_stats) {
			kstat_install(un->un_stats);
		}
	}
	sema_v (&un->un_semoclose);
	return (0);

fail:
	mutex_exit (SD_MUTEX);
	sema_v (&un->un_semoclose);
	return (ENXIO);

}


/*ARGSUSED*/
static int
sdclose(dev_t dev, int flag, int otyp, cred_t *cred_p)
{
	register u_char *cp;

	GET_SOFT_STATE(dev);

	if (otyp >= OTYPCNT)
		return (ENXIO);

	SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG, "close of part %d type %d\n",
	    part, otyp);
	sema_p (&un->un_semoclose);

	mutex_enter(SD_MUTEX);
	if (un->un_state < SD_STATE_OPEN) {
		mutex_exit(SD_MUTEX);
		sema_v (&un->un_semoclose);
		return (ENXIO);
	}
	if (otyp == OTYP_LYR) {
		un->un_ocmap.lyropen[part] -= 1;
	} else {
		un->un_ocmap.regopen[otyp] &= ~(1<<part);
	}
	cp = &un->un_ocmap.chkd[0];
	while (cp < &un->un_ocmap.chkd[OCSIZE]) {
		if (*cp != (u_char) 0) {
			break;
		}
		cp++;
	}

	/*
	 * XXXX: This is probably not right
	 */
	if (ISCD(un) && un->un_exclopen) {
		un->un_exclopen = 0;
	}

	if (cp == &un->un_ocmap.chkd[OCSIZE]) {
		SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG, "last close\n");
		if (un->un_state == SD_STATE_DETACHING) {
			sd_offline(un, 1);
		} else {
			int rval;
			New_state(un, SD_STATE_CLOSED);
			/*
			 * If this is a removable media device, try and send
			 * an ALLOW MEDIA REMOVAL command, but don't get upset
			 * if it fails.
			 *
			 * For now, if it is a removable media device,
			 * invalidate the geometry.
			 *
			 * XXX: Later investigate whether or not it
			 *	would be a good idea to invalidate
			 *	the geometry for all devices.
			 */

			if ((ISCD(un) && un->un_state != SD_STATE_EJECTED) ||
			    ISREMOVABLE(un)){
				mutex_exit(SD_MUTEX);
				rval = sd_lock_unlock(dev, SD_REMOVAL_ALLOW);
				if (ISCD(un) && rval != 0) {
					sema_v(&un->un_semoclose);
					return (ENXIO);
				}
				mutex_enter(SD_MUTEX);
			}

			if (ISREMOVABLE(un)) {
				sd_ejected(un);
			}
		}
		if (un->un_stats) {
			kstat_delete(un->un_stats);
			un->un_stats = 0;
		}
	}
	mutex_exit(SD_MUTEX);
	sema_v(&un->un_semoclose);
	return (0);
}

static void
sd_offline(struct scsi_disk *un, int bechatty)
{
	ASSERT(mutex_owned(SD_MUTEX));

	if (bechatty)
		scsi_log(SD_DEVINFO, sd_label, CE_WARN, "offline\n");

	un->un_capacity = -1;
	un->un_lbasize = -1;
	un->un_gvalid = 0;
}

static void
sd_not_ready(struct scsi_disk *un, struct scsi_pkt *pkt)
{
	ASSERT(mutex_owned(SD_MUTEX));

	switch (SD_RQSENSE->es_add_code) {
	case 0x04:
		if (sd_error_level >= SCSI_ERR_FATAL)
			scsi_log(SD_DEVINFO, sd_label, CE_NOTE,
			    "logical unit not ready\n");
		sd_restart_unit(un);
		break;
	case 0x05:
		if (sd_error_level >= SCSI_ERR_FATAL)
			scsi_log(SD_DEVINFO, sd_label, CE_NOTE,
			    "unit does not respond to selection\n");
		break;
	case 0x3a:
		if (sd_error_level >= SCSI_ERR_FATAL)
			scsi_log(SD_DEVINFO, sd_label, CE_NOTE,
			    "Caddy not inserted in drive\n");
		/*
		 * Invalidate capacity
		 */
		sd_ejected(un);

		/*
		 * Force no more retries
		 */
		PKT_SET_RETRY_CNT(pkt, sd_retry_count);

		break;
	default:
		if (sd_error_level >= SCSI_ERR_FATAL)
			scsi_log(SD_DEVINFO, sd_label, CE_NOTE,
			    "Unit not Ready. Additional sense code 0x%x\n",
				SD_RQSENSE->es_add_code);
		break;
	}
}

/*
 * Invalidate geometry information after detecting an ejected* media.
 */
static void
sd_ejected(register struct scsi_disk *un)
{
	ASSERT(mutex_owned(SD_MUTEX));

	un->un_capacity = -1;
	un->un_lbasize = -1;
	un->un_gvalid = 0;

}


static void
sd_restart_unit(register struct scsi_disk *un)
{

	register struct scsi_pkt *pkt;

	/*
	 * Pkt get
	 */
	pkt = scsi_init_pkt(ROUTE, (struct scsi_pkt *) NULL, NULL,
	    CDB_GROUP0, 1, PP_LEN, 0, NULL_FUNC, NULL);
	if (!pkt) {
		return;
	}
	makecom_g0(pkt, SD_SCSI_DEVP, FLAG_NOPARITY, SCMD_START_STOP, 0, 1);
		(void) scsi_poll(pkt);
	if (SCBP(pkt)->sts_chk) {
		(void) scsi_poll (un->un_rqs);
	}
	scsi_destroy_pkt(pkt, NULL);

	return;
}

/*
 * Given the device number return the devinfo pointer
 * from the scsi_device structure.
 */
/*ARGSUSED*/
static int
sdinfo(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev;
	register struct scsi_disk *un;
	register int instance, error;


	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		dev = (dev_t) arg;
		instance = SDUNIT(dev);
		if ((un = ddi_get_soft_state(sd_state, instance)) == NULL)
			return (DDI_FAILURE);
		*result = (void *) SD_DEVINFO;
		error = DDI_SUCCESS;
		break;
	case DDI_INFO_DEVT2INSTANCE:
		dev = (dev_t) arg;
		instance = SDUNIT(dev);
		*result = (void *)instance;
		error = DDI_SUCCESS;
		break;
	default:
		error = DDI_FAILURE;
	}
	return (error);
}

/*
 * property operation routine.	return the number of blocks for the partition
 * in question or forward the request to the propery facilities.
 */
static int
sd_prop_op(dev_t dev, dev_info_t *dip, ddi_prop_op_t prop_op, int mod_flags,
    char *name, caddr_t valuep, int *lengthp)
{
	int nblocks, length, km_flags;
	caddr_t buffer;
	struct scsi_disk *un;
	int instance;

	instance = SDUNIT(dev);
	if ((un = ddi_get_soft_state(sd_state, instance)) == NULL)
		return (DDI_PROP_NOT_FOUND);


	if (strcmp(name, "nblocks") == 0) {
		if (!un->un_gvalid) {
			return (DDI_PROP_NOT_FOUND);
		}
		nblocks = (int)un->un_map[SDPART(dev)].dkl_nblk;

		/*
		* get callers length set return length.
		*/
		length = *lengthp;		/* Get callers length */
		*lengthp = sizeof (int);	/* Set callers length */

		/*
		* If length only request or prop length == 0, get out now.
		* (Just return length, no value at this level.)
		*/
		if (prop_op == PROP_LEN)  {
			*lengthp = sizeof (int);
			return (DDI_PROP_SUCCESS);
		}

		/*
		* Allocate buffer, if required.	 Either way,
		* set `buffer' variable.
		*/
		switch (prop_op)  {

		case PROP_LEN_AND_VAL_ALLOC:

			km_flags = KM_NOSLEEP;

			if (mod_flags & DDI_PROP_CANSLEEP)
				km_flags = KM_SLEEP;

			buffer = (caddr_t)kmem_alloc ((size_t)sizeof (int),
			km_flags);
			if (buffer == NULL)  {
				scsi_log(SD_DEVINFO, sd_label, CE_WARN,
				    "no mem for property\n");
				return (DDI_PROP_NO_MEMORY);
			}
			*(caddr_t *)valuep = buffer; /* Set callers buf ptr */
			break;

		case PROP_LEN_AND_VAL_BUF:

			if (sizeof (int) > (length))
			return (DDI_PROP_BUF_TOO_SMALL);

			buffer = valuep; /* get callers buf ptr */
			break;
		}
		*((int *)buffer) = nblocks;
		return (DDI_PROP_SUCCESS);
	}

	/*
	* not mine pass it on.
	*/
	return (ddi_prop_op(dev, dip, prop_op, mod_flags,
		name, valuep, lengthp));
}

/*
 * These routines perform raw i/o operations.
 */

/* ARGSUSED2 */
static int
sdread(dev_t dev, struct uio *uio, cred_t *cred_p)
{
	return (sdrw(dev, uio, B_READ));
}

/* ARGSUSED2 */
static int
sdwrite(dev_t dev, struct uio *uio, cred_t *cred_p)
{
	return (sdrw(dev, uio, B_WRITE));
}

static int uscsi_maxphys = 0x80000;

static void
sduscsimin(struct buf *bp)
{
	if (bp->b_bcount > uscsi_maxphys)
		bp->b_bcount = uscsi_maxphys;
}


static void
sdmin(struct buf *bp)
{
	extern int maxphys;
	if (bp->b_bcount > maxphys)
		bp->b_bcount = maxphys;
}


static int
sdrw(dev_t dev, struct uio *uio, int flag)
{

	GET_SOFT_STATE(dev);
#ifdef lint
	part = part;
#endif /* lint */

	if (!un->un_gvalid)
		return (ENXIO);

	if (uio->uio_loffset & ((offset_t) (un->un_secsize-1))) {
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "file offset not modulo %d\n",
		    un->un_secsize);
		return (EINVAL);
	} else if (uio->uio_iov->iov_len & (un->un_secsize - 1)) {
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "transfer length not modulo %d\n", un->un_secsize);
		return (EINVAL);
	}
	return (physio(sdstrategy, (struct buf *) 0, dev, flag, sdmin, uio));
}


/*
 * strategy routine
 */

static int
sdstrategy(struct buf *bp)
{
	register struct scsi_disk *un;
	register struct diskhd *dp;
	register i;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(bp->b_edev))) == NULL ||
	    un->un_state == SD_STATE_DUMPING) {
nothere:
		bp->b_resid = bp->b_bcount;
		SET_BP_ERROR(bp, ENXIO);
		biodone(bp);
		return (0);
	}


	TRACE_1(TR_FAC_SCSI, TR_SDSTRATEGY_START, "sdstrategy: %x start", un);

	/*
	 * For a CD, a write is an error
	 */

	if (ISCD(un) && (bp != un->un_sbufp)) {
		if ((bp->b_flags & B_READ) == 0) {
			bp->b_resid = bp->b_bcount;
			SET_BP_ERROR(bp, ENXIO);
			biodone(bp);
			return (0);
		}
		/*
		 * If CD is still in mode 2, cannot read
		 */
		mutex_enter (SD_MUTEX);
		if (un->un_state == SD_STATE_MODE2) {
			mutex_exit(SD_MUTEX);
			goto nothere;
		}
		mutex_exit(SD_MUTEX);
	}

	if (bp != un->un_sbufp && un->un_state == SD_STATE_DETACHING) {
		mutex_enter (SD_MUTEX);
		if (sd_unit_ready(bp->b_edev) != 0) {
			mutex_exit (SD_MUTEX);
			goto nothere;
		}
		/*
		 * disk now back on line...
		 */
		New_state(un, SD_STATE_OPEN);
		mutex_exit (SD_MUTEX);
		scsi_log(SD_DEVINFO, sd_label, CE_WARN, diskokay);
	}

	bp->b_flags &= ~(B_DONE|B_ERROR);
	bp->b_resid = 0;
	bp->av_forw = 0;

	if (bp != un->un_sbufp) {
		if (un->un_gvalid == 0) {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "i/o to invalid geometry\n");
			SET_BP_ERROR(bp, ENXIO);
		} else {
			struct dk_map *lp = &un->un_map[SDPART(bp->b_edev)];
			register daddr_t bn = dkblock(bp);

			SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
			    "dkblock(bp) is %d\n",
			    dkblock(bp));

			i = 0;
			if (bn < 0) {
				i = -1;
			} else if (bn >= lp->dkl_nblk) {
				/*
				 * For proper comparison, file system block
				 * number has to be scaled to actual CD
				 * transfer size.
				 * Since all the CDROM operations
				 * that have Sun Labels are in the correct
				 * block size this will work for CD's.	This
				 * will have to change when we have different
				 * sector sizes.
				 *
				 * if bn == lp->dkl_nblk,
				 * Not an error, resid == count
				 */
				if (bn > lp->dkl_nblk) {
					i = -1;
				} else {
					i = 1;
				}
			} else if (bp->b_bcount & (un->un_secsize-1)) {
				/*
				 * This should really be:
				 *
				 * ... if (bp->b_bcount & (un->un_lbasize-1))
				 *
				 */
				i = -1;
			} else {
				/*
				 * sort by absolute block number.
				 */
				bp->b_resid = bn;
				if (!ISCD(un)) {
					bp->b_resid +=
					    lp->dkl_cylno *
					    un->un_g.dkg_nhead *
					    un->un_g.dkg_nsect;
				}
				/*
				 * zero out av_back - this will be a signal
				 * to sdstart to go and fetch the resources
				 */
				bp->av_back = (struct buf *) 0;
			}

			/*
			 * Check to see whether or not we are done
			 * (with or without errors).
			 */

			if (i != 0) {
				bp->b_resid = bp->b_bcount;
				if (i < 0) {
					bp->b_flags |= B_ERROR;
				} else {
					biodone(bp);
				}
			}
		}
	}

	if ((i = (bp->b_flags & (B_DONE|B_ERROR))) == 0) {
		/*
		 * We are doing it a bit non-standard. That is, the
		 * head of the b_actf chain is *not* the active command-
		 * it is just the head of the wait queue. The reason
		 * we do this is that the head of the b_actf chain is
		 * guaranteed to not be moved by disksort(), so that
		 * our restart command (pointed to by
		 * b_forw) and the head of the wait queue (b_actf) can
		 * have resources granted without it getting lost in
		 * the queue at some later point (where we would have
		 * to go and look for it).
		 */
		mutex_enter (SD_MUTEX);
		if (un->un_stats) {
			kstat_waitq_enter(IOSP);
		}
		dp = &un->un_utab;

		if (dp->b_actf == NULL) {
			dp->b_actf = bp;
			dp->b_actl = bp;
		} else {
			disksort(dp, bp);
		}

		ASSERT(un->un_ncmds >= 0);
		ASSERT(un->un_throttle > 0);
		if ((un->un_ncmds < un->un_throttle) && (dp->b_forw == NULL)) {
			mutex_exit(SD_MUTEX);
			sdstart(un);
			goto done;
		} else if (BP_PKT(dp->b_actf) == 0) {
			/*
			 * try and map this one
			 */
			make_sd_cmd(un, dp->b_actf, NULL_FUNC);
		}
		mutex_exit(SD_MUTEX);

	} else if ((i & B_DONE) == 0) {
		biodone(bp);
	}

done:
	TRACE_0(TR_FAC_SCSI, TR_SDSTRATEGY_END, "sdstrategy end");
	return (0);
}

/*
 *	System Crash Dump routine
 */

#define	NDUMP_RETRIES	5

static int
sddump(dev_t dev, caddr_t addr, daddr_t blkno, int nblk)
{
	struct dk_map *lp;
	struct scsi_pkt *pkt;
	register i, pflag, r;
	struct buf local, *bp;
	int err;

	GET_SOFT_STATE(dev);

	if (!un->un_gvalid || ISCD(un))
		return (ENXIO);

	lp = &un->un_map[part];
	if (blkno+nblk > lp->dkl_nblk) {
		return (EINVAL);
	}

	/*
	 * The first time through, reset the specific target device.
	 * Do a REQUEST SENSE if required.
	 */

	pflag = FLAG_NOINTR|FLAG_NODISCON;
	if (un->un_dp->options & SD_NOPARITY)
		pflag |= FLAG_NOPARITY;
	un->un_rqs->pkt_flags |= pflag;

	if (un->un_state != SD_STATE_DUMPING) {

		New_state(un, SD_STATE_DUMPING);

		/*
		 * Abort any active commands for this target
		 */

		(void) scsi_abort(ROUTE, (struct scsi_pkt *) 0);

		/*
		 * Reset the bus. I'd like to not have to do this,
		 * but this is the safest thing to do...
		 */

		if (scsi_reset(ROUTE, RESET_ALL) == 0) {
			return (EIO);
		}
		drv_usecwait((int) scsi_reset_delay * 1000000);

		for (i = 0; i < NDUMP_RETRIES; i++) {
			(void) scsi_poll(un->un_rqs);
			if (SCBP_C(un->un_rqs) == STATUS_GOOD)
				break;
			drv_usecwait(10000);
		}
		if (i >= NDUMP_RETRIES) {
			return (EIO);
		}
	}

	blkno += (lp->dkl_cylno * un->un_g.dkg_nhead * un->un_g.dkg_nsect);

	/*
	 * It should be safe to call the allocator here without
	 * worrying about being locked for DVMA mapping because
	 * the address we're passed is already a DVMA mapping
	 *
	 * We are also not going to worry about semaphore ownership
	 * in the dump buffer. Dumping is single threaded at present.
	 */

	bp = &local;
	bzero ((caddr_t) bp, sizeof (*bp));
	bp->b_flags = B_BUSY;
	bp->b_un.b_addr = addr;
	bp->b_bcount = nblk << DEV_BSHIFT;
	bp->b_resid = 0;

	pkt = scsi_init_pkt(ROUTE, NULL, (opaque_t) bp, CDB_GROUP1, 1, PP_LEN,
	    0, NULL_FUNC, NULL);

	if (!pkt) {
		scsi_log(SD_DEVINFO, sd_label, CE_WARN,
		    "no resources for dumping\n");
		return (EIO);
	}

	if (blkno >= (1<<20)) {
		makecom_g1(pkt, SD_SCSI_DEVP, pflag, SCMD_WRITE_G1,
		    (int) blkno, nblk);
	} else {
		makecom_g0(pkt, SD_SCSI_DEVP, pflag, SCMD_WRITE,
		    (int) blkno, nblk);
	}

	for (err = EIO, i = 0; i < NDUMP_RETRIES && err == EIO; i++) {
		if (scsi_poll(pkt)) {
			if (scsi_reset(ROUTE, RESET_ALL) == 0) {
				break;
			}
			drv_usecwait((int) (scsi_reset_delay) * 1000000);
			for (r = 0; r < NDUMP_RETRIES; r++) {
				(void) scsi_poll(un->un_rqs);
				if (SCBP_C(un->un_rqs) == STATUS_GOOD)
					break;
				drv_usecwait(10000);
			}
			if (r >= NDUMP_RETRIES) {
				return (EIO);
			}
		}
		switch (SCBP_C(pkt)) {
		case STATUS_GOOD:
			err = 0;
			break;
		case STATUS_BUSY:
			drv_usecwait(5*1000000);
			break;
		case STATUS_CHECK:
			/*
			* Hope this clears it up...
			*/
			(void) scsi_poll(un->un_rqs);
			break;
		default:
			break;
		}
	}
	scsi_destroy_pkt(pkt, NULL);
	return (err);
}

/*
 * This routine implements the ioctl calls.  It is called
 * from the device switch at normal priority.
 */
/* ARGSUSED3 */
static int
sdioctl(dev_t dev, int cmd, int arg, int flag, cred_t *cred_p, int *rval_p)
{
	auto long data[512 / (sizeof (long))];
	struct dk_cinfo *info;
	struct vtoc vtoc;
	struct uscsi_cmd *scmd;
	int i, err;
	u_short write_reinstruct;
	enum uio_seg uioseg;

	GET_SOFT_STATE(dev);
#ifdef lint
	part = part;
#endif /* lint */

	if (un->un_state == SD_STATE_DETACHING)
		return (ENXIO);

	bzero((caddr_t) data, sizeof (data));


	switch (cmd) {
	case DKIOCINFO:
		/*
		 * Controller Information
		 */
		info = (struct dk_cinfo *)data;
		switch (un->un_dp->ctype) {
		case CTYPE_MD21:
			info->dki_ctype = DKC_MD21;
			break;
		case CTYPE_CDROM:
			info->dki_ctype = DKC_CDROM;
			break;
		default:
			info->dki_ctype = DKC_SCSI_CCS;
			break;
		}
		info->dki_cnum = ddi_get_instance(ddi_get_parent(SD_DEVINFO));
		strcpy(info->dki_cname,
		    ddi_get_name(ddi_get_parent(SD_DEVINFO)));
		/*
		 * Unit Information
		 */
		info->dki_unit = ddi_get_instance(SD_DEVINFO);
		info->dki_slave = (Tgt(SD_SCSI_DEVP)<<3) | Lun(SD_SCSI_DEVP);
		strcpy(info->dki_dname, ddi_get_name(SD_DEVINFO));
		info->dki_flags = DKI_FMTVOL;
		info->dki_partition = SDPART(dev);

		/*
		 * Max Transfer size of this device
		 * I am using max phys here because that is what sdmin() is
		 * using.
		 */
		info->dki_maxtransfer = maxphys / DEV_BSIZE;

		/*
		 * We can't get from here to there yet
		 */
		info->dki_addr = 0;
		info->dki_space = 0;
		info->dki_prio = 0;
		info->dki_vec = 0;

		i = sizeof (struct dk_cinfo);
		if (ddi_copyout((caddr_t) data, (caddr_t) arg, i, flag))
			return (EFAULT);
		else
			return (0);

	case DKIOCGGEOM:
	/*
	 * Return the geometry of the specified unit.
	 */
		mutex_enter(SD_MUTEX);
		write_reinstruct = un->un_g.dkg_write_reinstruct;

		i = sizeof (struct dk_geom);

		if (un->un_g.dkg_write_reinstruct == 0)
			un->un_g.dkg_write_reinstruct =
			    (int)((int) (un->un_g.dkg_nsect * un->un_g.dkg_rpm *
			    sd_rot_delay) / (int) 60000);

		err = ddi_copyout((caddr_t)&un->un_g, (caddr_t) arg, i, flag);

		un->un_g.dkg_write_reinstruct = write_reinstruct;
		mutex_exit(SD_MUTEX);

		if (err)
			return (EFAULT);
		else
			return (0);

	case DKIOCSGEOM:
	/*
	 * Set the geometry of the specified unit.
	 */

		i = sizeof (struct dk_geom);
		if (ddi_copyin((caddr_t) arg, (caddr_t) data, i, flag))
			return (EFAULT);
		mutex_enter (SD_MUTEX);
		bcopy((caddr_t) data, (caddr_t) &un->un_g, i);
		mutex_exit (SD_MUTEX);
		return (0);

	case DKIOCGAPART:
	/*
	 * Return the map for all logical partitions.
	 */

		i = NDKMAP * sizeof (struct dk_map);
		if (ddi_copyout((caddr_t) un->un_map, (caddr_t) arg, i, flag))
			return (EFAULT);
		else
			return (0);


	case DKIOCSAPART:
	/*
	 * Set the map for all logical partitions.  We lock
	 * the priority just to make sure an interrupt doesn't
	 * come in while the map is half updated.
	 */

		i = NDKMAP * sizeof (struct dk_map);
		if (ddi_copyin((caddr_t) arg, (caddr_t) data, i, flag))
			return (EFAULT);
		mutex_enter (SD_MUTEX);
		bcopy((caddr_t) data, (caddr_t) un->un_map, i);
		mutex_exit (SD_MUTEX);
		return (0);

	case DKIOCGVTOC:
		if (un->un_gvalid == 0) {
			return (EINVAL);
		}
		mutex_enter (SD_MUTEX);
		sd_build_user_vtoc(un, &vtoc);
		mutex_exit (SD_MUTEX);

		i = sizeof (struct vtoc);
		if (ddi_copyout((caddr_t) &vtoc, (caddr_t) arg, i, flag))
			return (EFAULT);
		else
			return (0);

	case DKIOCSVTOC:
		if (un->un_g.dkg_ncyl == 0)
			return (EINVAL);
		if (ddi_copyin((caddr_t) arg, (caddr_t) &vtoc,
		    sizeof (struct vtoc), flag))
			return (EFAULT);

		mutex_enter (SD_MUTEX);
		if ((i = sd_build_label_vtoc(un, &vtoc)) == 0) {
			if ((i = sd_write_label(dev)) == 0) {
				sd_validate_geometry(un, SLEEP_FUNC);
			}
		}
		mutex_exit (SD_MUTEX);
		return (i);

	case DKIOCLOCK:
		return (sd_lock_unlock(dev, SD_REMOVAL_PREVENT));

	case DKIOCUNLOCK:
		return (sd_lock_unlock(dev, SD_REMOVAL_ALLOW));

#ifdef MULTI_INIT
	/*
	 * The Following Four Ioctl's are needed by the HADF Folks
	 */
	case DKIOCENFAILFAST:
		if ((i = drv_priv(cred_p)) != EPERM) {
			if ((int) arg == 1)
				un->un_resvd_status |= SD_FAILFAST;
			else
				un->un_resvd_status &= ~SD_FAILFAST;
		}
		return (i);

	case DKIOCTKOWN:
		if ((i = drv_priv(cred_p)) != EPERM) {
			if ((i = sd_reserve_release(dev, SD_TKOWN)) == 0)
				un->un_resvd_status |= SD_RESERVE;
		}
		return (i);

	case DKIOCRESERVE:
		if ((i = drv_priv(cred_p)) != EPERM) {
			if ((i = sd_reserve_release(dev, SD_RESERVE)) == 0)
				un->un_resvd_status |= SD_RESERVE;
		}
		return (i);

	case DKIOCRELEASE:
		if ((i = drv_priv(cred_p)) != EPERM) {
			if ((i = sd_reserve_release(dev, SD_RELEASE)) == 0)
				un->un_resvd_status &= ~SD_RESERVE;
		}
		return (i);

	case DKIOCPROBE:
		mutex_enter(SD_MUTEX);
		i = sd_unit_ready(dev);
		mutex_exit(SD_MUTEX);
		if (un->un_resvd_status & SD_RESERVE|SD_LOST_RESERVE) {
			if ((i = sd_reserve_release(dev, SD_RESERVE)) == 0) {
				un->un_resvd_status |= SD_RESERVE;
				un->un_resvd_status &= ~SD_LOST_RESERVE;
			}
		}
		return (i);
#endif

	case USCSICMD:
		/*
		 * Run a generic ucsi.h command.
		 */
		scmd = (struct uscsi_cmd *)data;
		if (ddi_copyin((caddr_t)arg, (caddr_t)scmd, sizeof (*scmd),
		    flag)) {
			return (EFAULT);
		}
		scmd->uscsi_flags &= ~USCSI_NOINTR;

		uioseg = (flag & FKIOCTL) ? UIO_SYSSPACE : UIO_USERSPACE;
		i = sdioctl_cmd(dev, scmd, uioseg, uioseg);
		if (ddi_copyout((caddr_t)scmd, (caddr_t)arg, sizeof (*scmd),
		    flag)) {
			if (i != 0)
				i = EFAULT;
		}
		return (i);

	case CDROMPAUSE:	/* no data passed */

		if (!ISCD(un))
			break;
		return (sr_pause_resume(dev, (caddr_t)0));

	case CDROMRESUME:	/* no data passed */

		if (!ISCD(un))
			break;
		return (sr_pause_resume(dev, (caddr_t)1));

	case CDROMPLAYMSF:

		if (!ISCD(un))
			break;
		return (sr_play_msf(dev, (caddr_t)arg, flag));

	case CDROMPLAYTRKIND:

		if (!ISCD(un))
			break;
		return (sr_play_trkind(dev, (caddr_t)arg, flag));

	case CDROMREADTOCHDR:

		if (!ISCD(un))
			break;
		return (sr_read_tochdr(dev, (caddr_t)arg, flag));

	case CDROMREADTOCENTRY:

		if (!ISCD(un))
			break;
		return (sr_read_tocentry(dev, (caddr_t)arg, flag));

	case CDROMSTOP:		/* no data passed */

		if (!ISCD(un))
			break;
		return (sd_start_stop(dev, (caddr_t)0));

	case CDROMSTART:	/* no data passed */

		if (!ISCD(un))
			break;
		return (sd_start_stop(dev, (caddr_t)1));

#ifndef FDEJECT
#define	FDEJECT (('f'<<8)|112)	/* floppy eject */
#endif
	case FDEJECT:	/* for eject command */
	case DKIOCEJECT:
	case CDROMEJECT:

		if (!ISREMOVABLE(un))
			break;
		return (sd_eject(dev));

	case CDROMVOLCTRL:

		if (!ISCD(un))
			break;
		return (sr_volume_ctrl(dev, (caddr_t)arg, flag));

	case CDROMSUBCHNL:

		if (!ISCD(un))
			break;
		return (sr_read_subchannel(dev, (caddr_t)arg, flag));

	case CDROMREADMODE2:

		if (!ISCD(un))
			break;
		return (sr_read_mode2(dev, (caddr_t)arg, flag));

	case CDROMREADMODE1:

		if (!ISCD(un))
			break;
		return (sr_read_mode1(dev, (caddr_t)arg, flag));

	default:
		break;
	}
	return (ENOTTY);
}

/*
 * Run a command for user (from sdioctl) or from someone else in the driver.
 *
 * space is for address space of cdb
 * addr_flag is for address space of the buffer
 */
static int
sdioctl_cmd(dev_t dev, struct uscsi_cmd *in,
    enum uio_seg cdbspace, enum uio_seg dataspace)
{
	register struct buf *bp;
	struct scsi_pkt *pkt;
	struct uscsi_cmd *scmd;
	caddr_t cdb;
	int err, rw;
	char *sync_cap_str;

	GET_SOFT_STATE(dev);
#ifdef lint
	part = part;
#endif /* lint */
	/*
	 * Is this a request to reset the bus?
	 * If so, we need go no further.
	 */
	if (in->uscsi_flags & (USCSI_RESET|USCSI_RESET_ALL)) {
		int flag = ((in->uscsi_flags & USCSI_RESET_ALL)) ?
			RESET_ALL : RESET_TARGET;
		err = (scsi_reset(ROUTE, flag)) ? 0 : 1;
		SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
			"reset %s %s\n",
			(flag == RESET_ALL) ? "all" : "target",
			(err == 0) ? "ok" : "failed");
		return (err);
	}

	/*
	 * In order to not worry about where the uscsi structure
	 * came from (or where the cdb it points to came from)
	 * we're going to make kmem_alloc'd copies of them
	 * here. This will also allow reference to the data
	 * they contain long after this process has gone to
	 * sleep and its kernel stack has been unmapped, etc.
	 */

	scmd = in;
	cdb = kmem_zalloc ((size_t) scmd->uscsi_cdblen, KM_SLEEP);
	if (cdbspace == UIO_SYSSPACE) {
		bcopy (scmd->uscsi_cdb, cdb, scmd->uscsi_cdblen);
	} else if (copyin(scmd->uscsi_cdb, cdb, (u_int) scmd->uscsi_cdblen)) {
		kmem_free(cdb, (size_t) scmd->uscsi_cdblen);
		return (EFAULT);
	}

	scmd = (struct uscsi_cmd *) kmem_alloc(sizeof (*scmd), KM_SLEEP);
	bcopy((caddr_t) in, (caddr_t) scmd, sizeof (*scmd));
	scmd->uscsi_cdb = cdb;
	rw = (scmd->uscsi_flags & USCSI_READ) ? B_READ : B_WRITE;

	/*
	 * Get the 'special' buffer...
	 */
	mutex_enter(SD_MUTEX);
	while (un->un_sbuf_busy)
		cv_wait(&un->un_sbuf_cv, SD_MUTEX);
	un->un_sbuf_busy = 1;
	bp = un->un_sbufp;

	mutex_exit(SD_MUTEX);
	/*
	 * Force asynchronous mode, if necessary.  Doing this here
	 * has the unfortunate effect of running other queued
	 * commands async also, but since the main purpose of this
	 * capability is downloading new drive firmware, we can
	 * probably live with it.
	 */
	if (scmd->uscsi_flags & USCSI_ASYNC) {
		sync_cap_str = scsi_capstrings[SCSI_CAP_SYNCHRONOUS];
		if (scsi_ifgetcap(ROUTE, sync_cap_str, 1) == 1) {
			if (scsi_ifsetcap(ROUTE, sync_cap_str, 0, 1) == 1) {
				SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
					"forced async ok\n");
			} else {
				SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
					"forced async failed\n");
				err = EINVAL;
				goto done;
			}
		}
	}

	/*
	 * Re-enable synchronous mode, if requested
	 */
	if (scmd->uscsi_flags & USCSI_SYNC) {
		sync_cap_str = scsi_capstrings[SCSI_CAP_SYNCHRONOUS];
		if (scsi_ifgetcap(ROUTE, sync_cap_str, 1) == 0) {
			int i = scsi_ifsetcap(ROUTE, sync_cap_str, 1, 1);
			SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
				"re-enabled sync %s\n",
				(i == 1) ? "ok" : "failed");
		}
	}

	/*
	 * If we're going to do actual I/O, let physio do all the right things
	 */
	if (scmd->uscsi_buflen) {
		auto struct iovec aiov;
		auto struct uio auio;
		register struct uio *uio = &auio;

		bzero((caddr_t) &auio, sizeof (struct uio));
		bzero((caddr_t) &aiov, sizeof (struct iovec));
		aiov.iov_base = scmd->uscsi_bufaddr;
		aiov.iov_len = scmd->uscsi_buflen;
		uio->uio_iov = &aiov;

		uio->uio_iovcnt = 1;
		uio->uio_resid = scmd->uscsi_buflen;
		uio->uio_segflg = dataspace;
		uio->uio_loffset = 0;
		uio->uio_fmode = 0;

		/*
		 * Let physio do the rest...
		 */
		bp->av_back = (struct buf *) 0;
		bp->b_forw = (struct buf *) scmd;
		err = physio(sdstrategy, bp, dev, rw, sduscsimin, uio);

	} else {
		/*
		* We have to mimic what physio would do here! Argh!
		*/
		bp->av_back = (struct buf *) 0;
		bp->b_forw = (struct buf *) scmd;
		bp->b_flags = B_BUSY | rw;
		bp->b_edev = dev;
		bp->b_dev = cmpdev(dev);	/* maybe unnecessary */
		bp->b_bcount = bp->b_blkno = 0;
		(void) sdstrategy(bp);
		err = biowait(bp);
	}

done:
	/*
	 * get the status block, if any, and
	 * release any resources that we had.
	 */

	in->uscsi_status = 0;
	if ((pkt = BP_PKT(bp)) != NULL) {
		in->uscsi_status = SCBP_C(pkt);
		in->uscsi_resid = bp->b_resid;
		scsi_destroy_pkt(pkt, NULL);
		bp->av_back = 0;
	}
	SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "sdioctl_cmd status = 0x%x\n", scmd->uscsi_status);

	/*
	 * Tell anybody who cares that the buffer is now free
	 */
	mutex_enter(SD_MUTEX);
	un->un_sbuf_busy = 0;
	cv_signal(&un->un_sbuf_cv);
	mutex_exit (SD_MUTEX);
	kmem_free(scmd->uscsi_cdb, (size_t) scmd->uscsi_cdblen);
	kmem_free((caddr_t) scmd, sizeof (*scmd));
	SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "sdioctl_cmd returns %d\n", err);
	return (err);
}

/*
 * Unit start and Completion
 */


static void
sdstart(struct scsi_disk *un)
{
	register int status;
	register struct buf *bp;
	register struct diskhd *dp;

	TRACE_1(TR_FAC_SCSI, TR_SDSTART_START, "sdstart: %x start", un);

retry:
	mutex_enter(SD_MUTEX);
	dp = &un->un_utab;
	if (((bp = dp->b_actf) == NULL) || (dp->b_forw != NULL) ||
	    (un->un_ncmds >= un->un_throttle)) {
		mutex_exit(SD_MUTEX);
		TRACE_0(TR_FAC_SCSI, TR_SDSTART_END, "sdstart end (no work)");
		return;
	}

	if (!BP_PKT(bp)) {
		make_sd_cmd(un, bp, sdrunout);
		if (!BP_PKT(bp) && !(bp->b_flags & B_ERROR)) {
			New_state(un, SD_STATE_RWAIT);
			mutex_exit(SD_MUTEX);
			TRACE_0(TR_FAC_SCSI, TR_SDSTART_END,
				"sdstart end (No Resources)");
			return;
		} else if (bp->b_flags & B_ERROR) {
			dp->b_actf = bp->b_actf;
			bp->b_actf = 0;
			bp->b_resid = bp->b_bcount;
			mutex_exit(SD_MUTEX);
			biodone(bp);
			goto retry;
		} else {
			New_state(un, SD_STATE_OPEN);
		}
	}

	/*
	 * If measuring stats, mark exit from wait queue and
	 * entrance into run 'queue' if and only if we are
	 * going to actually start a command.
	 */
	if (un->un_stats) {
		kstat_waitq_to_runq(IOSP);
	}

	/*
	 * remove from active queue
	 */
	dp->b_actf = bp->b_actf;
	bp->b_actf = 0;

	/*
	 * Clear Out the resid now.
	 */
	bp->b_resid = 0;

	/*
	 * We used to check whether or not to try and link commands here.
	 * Since we have found that there is no performance improvement
	 * for linked commands, this has not made much sense. At some
	 * point in the future, linked commands might make sense for
	 * atomicity of operations.
	 */

	/*
	 * increment ncmds before calling scsi_transport because sdintr
	 * may be called before we return from scsi_transport!
	 */
	un->un_ncmds++;

	mutex_exit(SD_MUTEX);
	if ((status = scsi_transport(BP_PKT(bp))) != TRAN_ACCEPT) {
		/*
		 * If the transport layer is busy and we are in tagged queueing
		 * mode, then we must have just run out of tags.  Put it back on
		 * the queue and it will get tried again later.
		 */
		mutex_enter(SD_MUTEX);
		un->un_ncmds--;
		if ((status == TRAN_BUSY) &&
		    (un->un_throttle > 1)) {
			bp->b_actf = dp->b_actf;
			dp->b_actf = bp;
			ASSERT(un->un_ncmds >= 0);
			ASSERT(un->un_throttle > 0);
			un->un_throttle = un->un_ncmds;
			if (un->un_stats)
				kstat_runq_back_to_waitq(IOSP);
			mutex_exit(SD_MUTEX);
		} else {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "transport rejected (%x)\n",
			    status);
			bp->b_flags |= B_ERROR;
			mutex_exit(SD_MUTEX);
			sddone(un, bp);
		}
	} else {
		mutex_enter (SD_MUTEX);

		if (dp->b_actf && !BP_PKT(dp->b_actf)) {
			make_sd_cmd(un, dp->b_actf, NULL_FUNC);
		}
		mutex_exit(SD_MUTEX);
	}
	TRACE_0(TR_FAC_SCSI, TR_SDSTART_END, "sdstart end");
}


/*ARGSUSED*/
static int
sdrunout(caddr_t arg)
{
	register int serviced, i;
	register int instance;
	register struct scsi_disk *un;
	static int last_scanned_instance;

	serviced = 1;
	instance = last_scanned_instance;
	last_scanned_instance = 0;

	un = (struct scsi_disk *) arg;
	/*
	 * We now support passing a structure to the callback
	 * routine.  If the arg is null we will still do the
	 * orignal code.
	 */
	if (un != NULL) {
		mutex_enter(SD_MUTEX);
		if (un->un_state == SD_STATE_RWAIT) {
			mutex_exit(SD_MUTEX);
			sdstart(un);
			mutex_enter(SD_MUTEX);
			if (un->un_state == SD_STATE_RWAIT) {
				serviced = 0;
				if (!last_scanned_instance)
					last_scanned_instance =
					    instance;
			}
		}
		mutex_exit(SD_MUTEX);
		return (serviced);
	}

	/*
	 * Optimization: Check all units waiting for dvma resources
	 * to compensate for different request sizes.  Also, resume
	 * scan with last unit waiting for dvma from last time.
	 *
	 * XXX: We scan the last unit twice to avoid race which
	 *	could result in requests not being started.
	 */
	for (i = -1; i < sd_max_instance; i++) {
		if ((un = ddi_get_soft_state(sd_state, instance))) {
			mutex_enter(SD_MUTEX);
			if (un->un_state == SD_STATE_RWAIT) {
				mutex_exit(SD_MUTEX);
				sdstart(un);
				mutex_enter(SD_MUTEX);
				if (un->un_state == SD_STATE_RWAIT) {
					serviced = 0;
					if (!last_scanned_instance)
						last_scanned_instance =
							instance;
					mutex_exit(SD_MUTEX);
					break;
				}
			}
			mutex_exit(SD_MUTEX);
		}
		/*
		 * Check for wrap around
		 */
		if (instance++ > sd_max_instance)
			instance = 0;
	}
	return (serviced);
}



/*
 * Done with a command.
 *
 * We enter with the device's mutex held, but release it
 * rather quickly.
 */
static void
sddone(struct scsi_disk *un, register struct buf *bp)
{
	register struct diskhd *dp;

	TRACE_1(TR_FAC_SCSI, TR_SDDONE_START, "sddone: %x start", un);

	mutex_enter(SD_MUTEX);
	dp = &un->un_utab;
	if (bp == dp->b_forw) {
		dp->b_forw = NULL;
	}

	if (un->un_stats) {
		u_long n_done = bp->b_bcount - bp->b_resid;
		if (bp->b_flags & B_READ) {
			IOSP->reads++;
			IOSP->nread += n_done;
		} else {
			IOSP->writes++;
			IOSP->nwritten += n_done;
		}
		kstat_runq_exit(IOSP);
	}


	/*
	 * Start the next one before releasing resources on this one
	 */
	if (un->un_state != SD_STATE_DUMPING && dp->b_actf) {
		mutex_exit(SD_MUTEX);
		sdstart(un);
	} else {
		mutex_exit(SD_MUTEX);
	}

	if (bp != un->un_sbufp) {
		scsi_destroy_pkt(BP_PKT(bp), NULL);
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "regular done: resid %d\n",
		    bp->b_resid);
	} else {
		ASSERT(un->un_sbuf_busy);
	}
	TRACE_0(TR_FAC_SCSI, TR_SDDONE_BIODONE_START, "sddone biodone start");
	biodone(bp);

	TRACE_0(TR_FAC_SCSI, TR_SDDONE_END, "sddone end");
}

static void
make_sd_cmd(struct scsi_disk *un, struct buf *bp, int (*func)())
{
	auto int count, com;
	register struct scsi_pkt *pkt;
	struct uscsi_cmd *scmd = (struct uscsi_cmd *) bp->b_forw;
	int flags, rw, tval;

	ASSERT(mutex_owned(SD_MUTEX));

	TRACE_1(TR_FAC_SCSI, TR_MAKE_SD_CMD_START, "make_sd_cmd: %x start", un);

	flags = (un->un_dp->options & SD_NOPARITY)? FLAG_NOPARITY : 0;

	if ((scsi_options&SCSI_OPTIONS_DR) == 0 ||
	    (un->un_dp->options & SD_NODISC) != 0) {
		flags |= FLAG_NODISCON;
	}
#ifdef B_ORDER
	/*
	 * if ordered cmd flag set, force this tagged cmd to be
	 * ordered too.	 For untagged I/O, disksort takes care if
	 * things.
	 */
	if ((bp->b_flags & B_ORDER) && (flags & FLAG_TAGMASK))
		flags |= (flags & ~FLAG_TAGMASK) | FLAG_OTAG;
#endif

	if (bp != un->un_sbufp) {
		struct dk_map *lp = &un->un_map[SDPART(bp->b_edev)];
		register int stat_size =  (un->un_arq_enabled ?
		    sizeof (struct scsi_arq_status) : 1);
		long secnt;
		daddr_t blkno;
		int dkl_nblk, delta;
		long resid;

		dkl_nblk = lp->dkl_nblk;


		/*
		 * Make sure we don't run off the end of a partition.
		 *
		 * Put this test here so that we can adjust b_count
		 * to accurately reflect the actual amount we are
		 * goint to transfer.
		 */

		/*
		 * First, compute partition-relative block number
		 */

		blkno = dkblock(bp);
		secnt = (bp->b_bcount + (un->un_secsize - 1)) >> un->un_secdiv;
		count = MIN(secnt, dkl_nblk - blkno);
		if (count != secnt) {
			/*
			 * We have an overrun
			 */
			resid = (secnt - count) << un->un_secdiv;
			SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
			    "overrun by %d sectors\n",
			    secnt - count);
			bp->b_bcount -= resid;
		} else {
			resid = 0;
		}

		/*
		 * Allocate a scsi packet.
		 * We are called in this case with
		 * the disk mutex held, but func is
		 * either NULL_FUNC or sdrunout,
		 * so we do not have to release
		 * the disk mutex here.
		 */
		TRACE_0(TR_FAC_SCSI, TR_MAKE_SD_CMD_RA_START,
		    "scsi_resalloc start");
		pkt = scsi_init_pkt(ROUTE, NULL, (opaque_t) bp, CDB_GROUP1,
		    stat_size, PP_LEN, 0, func, (caddr_t) un);
		if (!pkt) {
			bp->b_bcount += resid;
			return;
		}
		TRACE_1(TR_FAC_SCSI, TR_MAKE_SD_CMD_RA_END,
		    "scsi_resalloc %x end", pkt);
		rw = bp->b_flags & B_READ;
		if (rw) {
			com = SCMD_READ;
		} else {
			com = SCMD_WRITE;
		}

		/*
		 * Adjust block number to absolute
		 */
		delta = lp->dkl_cylno * un->un_g.dkg_nhead * un->un_g.dkg_nsect;
		blkno += delta;

		/*
		 * XXX: This needs to be reworked based upon lbasize
		 *
		 * If the block number or the sector count exceeds the
		 * capabilities of a Group 0 command, shift over to a
		 * Group 1 command. We don't blindly use use Group 1
		 * commands because a) some drives (CDC Wren IVs) get a
		 * bit confused, and b)* there is probably a fair amount
		 * of speed difference for a target to receive and decode
		 * a 10 byte command instead of a 6 byte command.
		 */

		if (blkno >= (2<<20) || count > 0xff) {
			com |= SCMD_GROUP1;
			makecom_g1(pkt, SD_SCSI_DEVP, flags, com,
			    (int) blkno, count);
		} else {
			makecom_g0(pkt, SD_SCSI_DEVP, flags, com,
			    (int) blkno, count);
		}
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "%s blk %d amt 0x%x resid %d\n", rw ?
		    "read" : "write", blkno, count << SECDIV, resid);
		pkt->pkt_flags = flags | un->un_tagflags;
		tval = sd_io_time;
	} else {
		register int stat_size =  (un->un_arq_enabled ?
		    sizeof (struct scsi_arq_status) : 1);

		/*
		* Set options.
		*/
		if ((scmd->uscsi_flags & USCSI_SILENT) && !(DEBUGGING)) {
			flags |= FLAG_SILENT;
		}
		if (scmd->uscsi_flags & USCSI_ISOLATE)
			flags |= FLAG_ISOLATE;
		if (scmd->uscsi_flags & USCSI_DIAGNOSE)
			flags |= FLAG_DIAGNOSE;

		/*
		* Set the pkt flags here so we save time later.
		*/
		if (scmd->uscsi_flags & USCSI_NOPARITY)
			flags |= FLAG_NOPARITY;
		if (scmd->uscsi_flags & USCSI_HEAD)
			flags |= FLAG_HEAD;
#ifdef NOTSUPPORTED
		if (scmd->uscsi_flags & USCSI_QUELOCK)
			flags |= FLAG_QUELOCK;
#endif
		if (scmd->uscsi_flags & USCSI_NOINTR)
			flags |= FLAG_NOINTR;
		if (scmd->uscsi_flags & USCSI_NODISCON)
			flags |= FLAG_NODISCON;

		/*
		* For tagged queueing, things get a bit complicated.  If it's
		* disabled, ignore the tag settings.  Otherwise, check first
		* for head of que and last for ordered que.  If neither head
		* nor order, use the default driver tag flags.
		*/

		if ((scsi_options & SCSI_OPTIONS_TAG) == 0) {
			flags &= ~FLAG_TAGMASK;
		} else if ((scmd->uscsi_flags & USCSI_NOTAG) == 0) {
			if (scmd->uscsi_flags & USCSI_HTAG)
				flags |= FLAG_HTAG;
			else if (scmd->uscsi_flags & USCSI_OTAG)
				flags |= FLAG_OTAG;
			else
				flags |= un->un_tagflags & FLAG_TAGMASK;
		}
		TRACE_0(TR_FAC_SCSI, TR_MAKE_SD_CMD_RA_START,
		    "scsi_init_pkt start");
		pkt = scsi_init_pkt(ROUTE, (struct scsi_pkt *) NULL,
		    (bp->b_bcount)? (opaque_t) bp: (opaque_t) 0,
		    scmd->uscsi_cdblen, stat_size, PP_LEN,
		    0, func, (caddr_t) un);

		TRACE_1(TR_FAC_SCSI, TR_MAKE_SD_CMD_RA_END,
		    "scsi_init_pkt %x end", pkt);
		if (!pkt) {
			return;
		}
		makecom_g0(pkt, SD_SCSI_DEVP, flags, scmd->uscsi_cdb[0], 0, 0);
		bcopy(scmd->uscsi_cdb,
		    (caddr_t) pkt->pkt_cdbp, scmd->uscsi_cdblen);
		if (scmd->uscsi_timeout == 0)
			tval = sd_io_time;
		else
			tval = scmd->uscsi_timeout;
	}

	if (un->un_dp->options & SD_NODISC)
		pkt->pkt_flags |= FLAG_NODISCON;

	pkt->pkt_comp = sdintr;
	pkt->pkt_time = tval;
	PKT_SET_BP(pkt, bp);
	bp->av_back = (struct buf *) pkt;

	TRACE_0(TR_FAC_SCSI, TR_MAKE_SD_CMD_END, "make_sd_cmd end");

	ASSERT(mutex_owned(SD_MUTEX));

}

/*
 * This routine called to see whether unit is (still) there. Must not
 * be called when un->un_sbufp is in use, and must not be called with
 * an unattached disk. Soft state of disk is restored to what it was
 * upon entry- up to caller to set the correct state.
 *
 * We enter with the disk mutex held.
 */

static int
sd_unit_ready(dev_t dev)
{
	auto struct uscsi_cmd scmd, *com = &scmd;
	auto char cmdblk[CDB_GROUP0];
	u_char state;
	int error;

	GET_SOFT_STATE(dev);
#ifdef lint
	part = part;
#endif /* lint */
	if (un->un_state == SD_STATE_DETACHING)
		return (ENXIO);

	state = un->un_last_state;
	/*
	 * Now that we protect the special buffer with
	 * a mutex, we could probably do a mutex_tryenter
	 * on it here and return failure if it were held...
	 */

	New_state(un, SD_STATE_OPENING);
	bzero((caddr_t) com, sizeof (struct uscsi_cmd));
	com->uscsi_bufaddr = 0;
	com->uscsi_buflen = 0;
	bzero(cmdblk, CDB_GROUP0);
	cmdblk[0] = (char) SCMD_TEST_UNIT_READY;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_WRITE;
	com->uscsi_cdb = cmdblk;
	com->uscsi_cdblen = CDB_GROUP0;

	/*
	 * allow for trying it twice...
	 */
	mutex_exit(SD_MUTEX);
	if ((error = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE)))
		goto done;

	error = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);

done:
	mutex_enter(SD_MUTEX);
	if (un->un_state != SD_STATE_DETACHING) {
		un->un_state = un->un_last_state;
		un->un_last_state = state;
	}
	return (error);
}

/*
 * This routine starts the drive, stops the drive or ejects the disc
 */
static int
sd_start_stop(dev_t dev, caddr_t  data)
{
	int r;
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP0];

	com = kmem_zalloc(sizeof (*com), KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP0);
	cdb[0] = SCMD_START_STOP;
	cdb[4] = (char) ((int) data & 0xff);

	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT;
	com->uscsi_timeout = 15;

	r = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free((caddr_t) com, sizeof (*com));
	return (r);
}

/*
 * This routine ejects the CDROM disc
 */
static int
sd_eject(dev_t dev)
{
	int	err;

	GET_SOFT_STATE(dev);
#ifdef lint
	part = part;
#endif /* lint */
	if (un->un_state == SD_STATE_DETACHING)
		return (ENXIO);

	/* first, unlocks the eject */
	if ((err = sd_lock_unlock(dev, SD_REMOVAL_ALLOW)) != 0) {
		return (err);
	}

	/* then ejects the disc */
	if ((err = (sd_start_stop(dev, (caddr_t)2))) == 0) {
		mutex_enter(SD_MUTEX);
		sd_ejected(un);
		mutex_exit(SD_MUTEX);
	}
	return (err);
}

 /*
 * Check Write Protection of a Removable Media Disk
 */

static int
sd_check_wp(dev_t dev)
{
	auto struct uscsi_cmd scmd, *com = &scmd;
	auto char cmdblk[CDB_GROUP0];
	caddr_t buffer;

	buffer = kmem_zalloc((size_t) 20, KM_SLEEP);
	bzero (cmdblk, CDB_GROUP0);
	cmdblk[0] = SCMD_MODE_SENSE;
	cmdblk[4] = 4;

	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_READ;
	com->uscsi_cdb = cmdblk;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_bufaddr = (caddr_t) buffer;
	com->uscsi_buflen = 20;
	com->uscsi_timeout = 15;

	if (sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE)) {
		/*
		 * Write protect mode sense failed - oh well,
		 * not all disks understand this query.. so presume
		 * those that don't are writable anyway.
		 */
		kmem_free(buffer, 20);
		return (0);
	}
	if (buffer[2] & 0x80) {
		kmem_free(buffer, 20);
		return (1);
	}

	kmem_free(buffer, 20);
	return (0);
}


/*
 * Lock or Unlock the door for removable media devices
 */

static int
sd_lock_unlock(dev_t dev, int flag)
{
	auto struct uscsi_cmd scmd, *com = &scmd;
	auto char cmdblk[CDB_GROUP0];

	com->uscsi_bufaddr = 0;
	com->uscsi_buflen = 0;
	bzero (cmdblk, CDB_GROUP0);
	cmdblk[0] = SCMD_DOORLOCK;
	cmdblk[4] = flag;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_WRITE;
	com->uscsi_cdb = cmdblk;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_timeout = 15;

	return (sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE));

}

#ifdef MULTI_INIT
static int
sd_reserve_release(dev_t dev, int cmd)
{
	register int i;
	auto struct uscsi_cmd scmd, *com = &scmd;
	auto char cmdblk[CDB_GROUP0];

	GET_SOFT_STATE(dev);
#ifdef lint
	part = part;
#endif /* lint */

	com->uscsi_bufaddr = 0;
	com->uscsi_buflen = 0;
	bzero (cmdblk, CDB_GROUP0);
	if (cmd == SD_RELEASE) {
		cmdblk[0] = SCMD_RELEASE;
	} else {
		cmdblk[0] = SCMD_RESERVE;
	}

	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_WRITE;
	com->uscsi_cdb = cmdblk;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_timeout = 15;

	i = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);

	if (cmd == SD_TKOWN && i != 0) {
		if (scsi_reset(ROUTE, RESET_TARGET) == 0) {
			if (scsi_reset(ROUTE, RESET_ALL) == 0) {
				return (EIO);
			}
		}
		com->uscsi_bufaddr = 0;
		com->uscsi_buflen = 0;
		com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_WRITE;
		com->uscsi_cdb = cmdblk;
		com->uscsi_cdblen = CDB_GROUP0;
		com->uscsi_timeout = 15;

		i = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	}

	return (i);
}
#endif /* MULTI_INIT */

/*
 * Re-initialize the unit geometry in case of
 * power down or media change
 */
static int
sd_handle_mchange(struct scsi_disk *un)
{
	int rval = 0;
	struct scsi_capacity cbuf;
	struct scsi_pkt *pkt;
	caddr_t cdb;

	ASSERT(mutex_owned(SD_MUTEX));
	/*
	 * If not a CD or other removeable
	 * media device, do not have to do this
	 */
	if (!(ISREMOVABLE(un)))
		return (0);

	sd_ejected(un);

	/*
	 * First, try to lock the door
	 */
	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
	    "locking the drive door\n");
	pkt = scsi_init_pkt(ROUTE, NULL, NULL, CDB_GROUP0, 1, PP_LEN,
	    0, NULL_FUNC, NULL);

	if (!pkt) {
		return (ENOMEM);
	}

	cdb = (caddr_t) CDBP(pkt);
	bzero(cdb, CDB_GROUP0);
	makecom_g0(pkt, SD_SCSI_DEVP, FLAG_NOINTR, SCMD_DOORLOCK, 0, 0);
	cdb[4] = SD_REMOVAL_PREVENT;
	if (scsi_poll(pkt) || SCBP_C(pkt) != STATUS_GOOD) {
		/*
		 * Throw away Request Sense, we should probally check why
		 * we have a problem here.
		 */
		(void) scsi_poll(un->un_rqs);
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "Prevent/Allow Medium Removal command failed\n");
		scsi_destroy_pkt(pkt, NULL);
		return (EIO);
	}
	scsi_destroy_pkt(pkt, NULL);

	mutex_exit(SD_MUTEX);
	if ((rval = sd_read_capacity(un, &cbuf))) {
		mutex_enter(SD_MUTEX);
		return (rval);
	}

	mutex_enter(SD_MUTEX);
	un->un_capacity = cbuf.capacity;
	un->un_lbasize = cbuf.lbasize;
	mutex_exit(SD_MUTEX);

	sd_validate_geometry(un, NULL_FUNC);
	mutex_enter(SD_MUTEX);

	if (!un->un_gvalid)
		rval = ENXIO;

	return (rval);
}



/*
 * Handle unit attention in case of
 * media change or power down
 */
static int
sd_handle_ua(struct scsi_disk *un)
{
	int	err;

	ASSERT(mutex_owned(SD_MUTEX));
	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sd_handle_ua\n");

	/*
	 * power on or reset sense code
	 */
	if (SD_RQSENSE->es_add_code == 0x29) {
		SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "power on or reset condition detected\n");
		if (err = sd_handle_mchange(un)) {
			return (err);
		}
		return (0);

	} else if (SD_RQSENSE->es_add_code == 0x28) { /* medium change */
		SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "medium might have changed condition detected\n");
		if (err = sd_handle_mchange(un)) {
			return (err);
		} else {
			SD_DEBUG(SD_DEVINFO, sd_label, SCSI_DEBUG,
			    "Caddy has just been inserted\n");
			return (0);
		}
	} else {
		return (0);
	}
}

/*
 * Interrupt Service Routines
 */

static void
sdrestart(caddr_t arg)
{
	struct scsi_disk *un = (struct scsi_disk *) arg;
	register struct buf *bp;
	int status;

	mutex_enter(SD_MUTEX);
	bp = un->un_utab.b_forw;
	if (bp) {
		un->un_ncmds++;
	}
	mutex_exit(SD_MUTEX);
	if (bp) {
		register struct scsi_pkt *pkt = BP_PKT(bp);

		if (pkt->pkt_flags & FLAG_SENSING) {
			pkt = un->un_rqs;
		} else {
			pkt->pkt_flags |= FLAG_HEAD;
		}

		if ((status = scsi_transport(pkt)) != TRAN_ACCEPT) {
			mutex_enter(SD_MUTEX);
			un->un_ncmds--;
			if ((status == TRAN_BUSY) && (un->un_throttle > 1)) {
				ASSERT(un->un_ncmds >= 0);
				ASSERT(un->un_throttle > 0);
				un->un_throttle = un->un_ncmds;
				mutex_exit(SD_MUTEX);
				timeout(sdrestart, (caddr_t)un, SD_BSY_TIMEOUT);
				return;
			}
			mutex_exit(SD_MUTEX);
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "sdrestart transport failed (%x)\n", status);
			bp->b_resid = bp->b_bcount;
			bp->b_flags |= B_ERROR;
			sddone(un, bp);

			/*
			 * return from here because sddone
			 * releases the mutex.
			 */
			return;
		}
	}
}


/*
 * Command completion processing
 */
static void
sdintr(struct scsi_pkt *pkt)
{
	register struct scsi_disk *un;
	register struct buf *bp;
	register action;
	int status;

	bp = PKT_GET_BP(pkt);
	un = ddi_get_soft_state(sd_state, SDUNIT(bp->b_edev));


	TRACE_1(TR_FAC_SCSI, TR_SDINTR_START, "sdintr: %x start", un);

	mutex_enter(SD_MUTEX);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "sdintr\n");

	un->un_ncmds--;
	ASSERT(un->un_ncmds >= 0);

	if (pkt->pkt_reason != CMD_CMPLT) {
		action = sd_handle_incomplete(un, bp);

	} else if (un->un_arq_enabled &&
	    (pkt->pkt_state & STATE_ARQ_DONE)) {
		/*
		 * the transport layer successfully completed an autorqsense
		 */
		action = sd_handle_autosense(un, bp);

	} else if (pkt->pkt_flags & FLAG_SENSING) {
		/*
		 * We were running a REQUEST SENSE. Find out what to do next.
		 */
		pkt = BP_PKT(bp);
		pkt->pkt_flags &= ~FLAG_SENSING;
		action = sd_handle_sense(un, bp);
	} else {
		/*
		 * Okay, we weren't running a REQUEST SENSE. Call a routine
		 * to see if the status bits we're okay. As a side effect,
		 * clear state for this device, set non-error b_resid values,
		 * etc. If a request sense is to be run, that will happen by
		 * sd_check_error() returning a QUE_SENSE action.
		 */
		action = sd_check_error(un, bp);
	}
	mutex_exit(SD_MUTEX);

	switch (action) {
	case COMMAND_DONE_ERROR:
error:
		bp->b_resid = bp->b_bcount;
		bp->b_flags |= B_ERROR;
		/*FALLTHROUGH*/
	case COMMAND_DONE:
		sddone(un, bp);
		return;
	case QUE_SENSE:
		mutex_enter(SD_MUTEX);
		pkt->pkt_flags |= FLAG_SENSING;
		/*
		 * XXX: (SGW) Do we need a conditional around the rqs packet
		 * to stop other rqs from blowing away the pkt_private?
		 */
		PKT_SET_BP(un->un_rqs, bp);
		bzero((caddr_t)SD_RQSENSE, SENSE_LENGTH);
		un->un_ncmds++;
		mutex_exit(SD_MUTEX);
		if ((status = scsi_transport(un->un_rqs)) != TRAN_ACCEPT) {
			un->un_ncmds--;
			/*
			 * this should never return BUSY; it should go to head
			 * off the queue
			 */
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "transport of request sense fails (%x)\n", status);
			mutex_enter(SD_MUTEX);
			Restore_state(un);
			mutex_exit(SD_MUTEX);
			goto error;
		}
		break;
	case QUE_COMMAND:
		mutex_enter(SD_MUTEX);
		un->un_ncmds++;
		mutex_exit(SD_MUTEX);
		if ((status = scsi_transport(BP_PKT(bp))) != TRAN_ACCEPT) {
			register struct diskhd *dp = &un->un_utab;
			mutex_enter(SD_MUTEX);
			un->un_ncmds--;
			if ((status == TRAN_BUSY) &&
			    (un->un_throttle > 1)) {
				/*
				 * put request back on the queue
				 */
				bp->b_actf = dp->b_actf;
				dp->b_actf = bp;
				un->un_throttle = un->un_ncmds;
				ASSERT(un->un_ncmds >= 0);
				ASSERT(un->un_throttle > 0);
				if (un->un_stats)
					kstat_runq_back_to_waitq(IOSP);
				mutex_exit(SD_MUTEX);
				return;
			}
			mutex_exit(SD_MUTEX);

			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "requeue of command fails (%x)\n", status);
			bp->b_resid = bp->b_bcount;
			bp->b_flags |= B_ERROR;
			sddone(un, bp);
			return;
		}
		break;
	case JUST_RETURN:
		break;
	}

	TRACE_0(TR_FAC_SCSI, TR_SDINTR_END, "sdintr end");
}


static int
sd_handle_incomplete(struct scsi_disk *un, struct buf *bp)
{
	static char *fail = "SCSI transport failed: reason '%s': %s\n";
	static char *notresp = "disk not responding to selection\n";
	register rval = COMMAND_DONE_ERROR;
	register struct scsi_pkt *pkt = BP_PKT(bp);
	int be_chatty =
	    (bp != un->un_sbufp || !(pkt->pkt_flags & FLAG_SILENT));
	int perr = (pkt->pkt_statistics & STAT_PERR);

	ASSERT(mutex_owned(SD_MUTEX));

	if (pkt->pkt_flags & FLAG_SENSING) {
		pkt = un->un_rqs;
	} else if (un->un_state == SD_STATE_DUMPING) {
		return (rval);
	}

	switch (pkt->pkt_reason) {

	case CMD_UNX_BUS_FREE:
		/*
		 * If we had a parity error that caused the target to
		 * drop BSY*, don't be chatty about it.
		 */

		if (perr && be_chatty)
			be_chatty = 0;
		break;
	case CMD_TAG_REJECT:
		pkt->pkt_flags = 0;
		un->un_tagflags = 0;
		if (un->un_dp->options & SD_QUEUEING) {
			un->un_throttle = 3;
		} else {
			un->un_throttle = 1;
		}
		(void) scsi_ifsetcap(ROUTE, "tagged-qing", 0, 1);
		rval = QUE_COMMAND;
		break;
	case CMD_INCOMPLETE:
		/*
		 * selection did not complete; we don't want to go
		 * thru a bus reset for this reason
		 */
		if (pkt->pkt_statistics == 0) {
			break;
		}
		/*FALLTHROUGH*/
	case CMD_TIMEOUT:
	default:
		/*
		 * the target may still be running the	command,
		 * so we should try and reset that target.
		 */
#define	C1	(STAT_BUS_RESET|STAT_DEV_RESET|STAT_ABORTED)
		if ((pkt->pkt_statistics & C1) == 0) {
			mutex_exit (SD_MUTEX);
			if (!(scsi_reset(ROUTE, RESET_TARGET)))
				(void) scsi_reset(ROUTE, RESET_ALL);
			mutex_enter (SD_MUTEX);
		}
		break;
	}

	/*
	 * If we were running a request sense, try it again if possible.
	 */

	if (pkt == un->un_rqs) {
		if ((int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			rval = QUE_SENSE;
		}
	} else if (bp == un->un_sbufp && (pkt->pkt_flags & FLAG_ISOLATE)) {
		rval = COMMAND_DONE_ERROR;
	} else {
		if ((int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			rval = QUE_COMMAND;
		}
	}

	if (pkt->pkt_state == STATE_GOT_BUS && rval == COMMAND_DONE_ERROR) {
		/*
		 * Looks like someone turned off this shoebox.
		 */
		scsi_log(SD_DEVINFO, sd_label, CE_WARN, notresp);
		New_state(un, SD_STATE_DETACHING);
	} else if (be_chatty) {
		/*
		 * suppress abort and reset console messages;
		 * they are usually the result of some error
		 * recovery (eg. timeout) which has already been reported
		 */
		if (((pkt->pkt_reason != CMD_ABORTED &&
		    pkt->pkt_reason != CMD_RESET)) ||
		    (sd_error_level == SCSI_ERR_ALL)) {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    fail, scsi_rname(pkt->pkt_reason),
			    (rval == COMMAND_DONE_ERROR) ?
			    "giving up": "retrying command");
		}
	}
	return (rval);
}

static int
sd_handle_sense(struct scsi_disk *un, struct buf *bp)
{
	struct scsi_pkt *rqpkt;

	ASSERT(mutex_owned(SD_MUTEX));

	rqpkt = un->un_rqs;

	return (sd_decode_sense(un, bp, SCBP(rqpkt),
	    rqpkt->pkt_state, (u_char) rqpkt->pkt_resid));
}

static int
sd_handle_autosense(struct scsi_disk *un, struct buf *bp)
{
	struct scsi_pkt *pkt = BP_PKT(bp);
	struct scsi_arq_status *arqstat;

	ASSERT(mutex_owned(SD_MUTEX));

	ASSERT(pkt != 0);
	arqstat = (struct scsi_arq_status *) (pkt->pkt_scbp);

	/*
	 * if busy, retry again with the rqsense pkt and let
	 * sd_handle_sense/sd_decode_sense handle the rest
	 */
	if (arqstat->sts_rqpkt_status.sts_busy) {
		return (QUE_SENSE);
	}

	bcopy((caddr_t) &arqstat->sts_sensedata, (caddr_t) SD_RQSENSE,
	    SENSE_LENGTH);

	return (sd_decode_sense(un, bp, &arqstat->sts_rqpkt_status,
	    arqstat->sts_rqpkt_state, arqstat->sts_rqpkt_resid));
}


static int
sd_decode_sense(struct scsi_disk *un, struct buf *bp,
    struct scsi_status *statusp, u_long state, u_char resid)
{
	register struct diskhd *dp = &un->un_utab;
	struct scsi_pkt *pkt;
	register rval = COMMAND_DONE_ERROR;
	int severity, amt, i;
	char *p;
	static char *hex = " 0x%x";
	char *rq_err_msg = 0;

	if (bp != 0) {
		pkt = BP_PKT(bp);
	} else
		pkt = 0;

	if (statusp->sts_busy) {
		scsi_log(SD_DEVINFO, sd_label, CE_WARN,
		    "Busy Status on REQUEST SENSE\n");
		if (pkt && (int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			if (dp->b_forw == NULL) {
				dp->b_forw = bp;
			} else if (dp->b_forw != bp) {
				/*
				 * put it back on the queue
				 */
				bp->b_actf = dp->b_actf;
				dp->b_actf = bp;
				if (un->un_stats)
					kstat_runq_back_to_waitq(IOSP);
			}
			timeout (sdrestart, (caddr_t)un, SD_BSY_TIMEOUT);
			rval = JUST_RETURN;
		}
		return (rval);

	} else if (SCBP(pkt)->sts_is) {
		if (un->un_resvd_status & SD_FAILFAST|SD_RESERVE) {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "Reservation Conflict, HALTING\n");
			return (rval);
		} else {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "Reservation Conflict\n");
			return (rval);
		}
	}

	if (statusp->sts_chk) {
		/*
		 * If the request sense failed, for any of a number
		 * of reasons, allow the original command to be
		 * retried.  Only log error on our last gasp.
		 */
		rq_err_msg = "Check Condition on REQUEST SENSE\n";
sense_failed:
		if ((int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			rval = QUE_COMMAND;
		} else {
			if (rq_err_msg) {
				scsi_log(SD_DEVINFO, sd_label, CE_WARN,
				    rq_err_msg);
			}
		}
		return (rval);
	}

	amt = SENSE_LENGTH - resid;
	if ((state & STATE_XFERRED_DATA) == 0 || amt == 0) {
		rq_err_msg = "Request Sense couldn't get sense data\n";
		goto sense_failed;
	}

	/*
	 * Now, check to see whether we got enough sense data to make any
	 * sense out if it (heh-heh).
	 */

	if (amt < SUN_MIN_SENSE_LENGTH) {
		rq_err_msg = "Not enough sense information\n";
		goto sense_failed;
	}

	if (SD_RQSENSE->es_class != CLASS_EXTENDED_SENSE) {
		auto char tmp[8];
		auto char buf[128];
		p = (char *) SD_RQSENSE;
		strcpy(buf, "undecodable sense information:");
		for (i = 0; i < amt; i++) {
			(void) sprintf(tmp, hex, *(p++)&0xff);
			strcpy(&buf[strlen(buf)], tmp);
		}
		i = strlen(buf);
		strcpy(&buf[i], "-(assumed fatal)\n");
		scsi_log(SD_DEVINFO, sd_label, CE_WARN, buf);
		return (rval);
	}

	if (SD_RQSENSE->es_valid) {
		un->un_err_blkno =
		    (SD_RQSENSE->es_info_1 << 24) |
		    (SD_RQSENSE->es_info_2 << 16) |
		    (SD_RQSENSE->es_info_3 << 8)  |
		    (SD_RQSENSE->es_info_4);
	} else {
		/*
		 * With the valid bit not being set, we have
		 * to figure out by hand as close as possible
		 * what the real block number might have been
		 */
		un->un_err_blkno = bp->b_blkno;
		if (un->un_gvalid) {
			struct dk_map *lp = &un->un_map[SDPART(bp->b_edev)];
			un->un_err_blkno = dkblock(bp) +
			    (lp->dkl_cylno * un->un_g.dkg_nhead *
			    un->un_g.dkg_nsect);
		}
	}

	if (DEBUGGING || sd_error_level == SCSI_ERR_ALL) {
		if (pkt) {
			clean_print(SD_DEVINFO, sd_label, CE_NOTE,
			    "Failed CDB", (char *) pkt->pkt_cdbp, CDB_SIZE);
			clean_print(SD_DEVINFO, sd_label, CE_NOTE,
			    "Sense Data", (char *) SD_RQSENSE, SENSE_LENGTH);
		}
	}

	switch (SD_RQSENSE->es_key) {
	case KEY_NOT_READY:
		/*
		 * If we get a not-ready indication, wait a bit and
		 * try it again. Some drives pump this out for about
		 * 2-3 seconds after a reset.
		 */
		sd_not_ready(un, pkt);
		if (pkt && (int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			severity = SCSI_ERR_RETRYABLE;
			if (dp->b_forw == NULL) {
				dp->b_forw = bp;
			} else if (dp->b_forw != bp) {
				/*
				 * put it back on the queue
				 */
				bp->b_actf = dp->b_actf;
				dp->b_actf = bp;
				if (un->un_stats)
					kstat_runq_back_to_waitq(IOSP);
			}
			timeout(sdrestart, (caddr_t)un, SD_BSY_TIMEOUT);
			rval = JUST_RETURN;
		} else {
			rval = COMMAND_DONE_ERROR;
			severity = SCSI_ERR_FATAL;
		}
		break;

	case KEY_NO_SENSE:
		if (pkt && (int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			severity = SCSI_ERR_RETRYABLE;
			rval = QUE_COMMAND;
		} else {
			rval = COMMAND_DONE_ERROR;
			severity = SCSI_ERR_FATAL;
		}
		break;

	case KEY_RECOVERABLE_ERROR:

		severity = SCSI_ERR_RECOVERED;
		rval = COMMAND_DONE;
		break;

	case KEY_HARDWARE_ERROR:
	case KEY_MEDIUM_ERROR:
		/*
		 * This really ought to be a fatal error, but we'll retry
		 * it upon a read, as some drives seem to report spurious
		 * media errors.
		 */
		if (bp != un->un_sbufp && (bp->b_flags & B_READ) != 0) {
			if (pkt &&
			    (int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
				PKT_INCR_RETRY_CNT(pkt, 1);
				rval = QUE_COMMAND;
				severity = SCSI_ERR_RETRYABLE;
				break;
			}
		}
		/*FALLTHROUGH*/
	case KEY_MISCOMPARE:
	case KEY_VOLUME_OVERFLOW:
	case KEY_WRITE_PROTECT:
	case KEY_BLANK_CHECK:
	case KEY_ILLEGAL_REQUEST:
totally_bad:
		severity = SCSI_ERR_FATAL;
		rval = COMMAND_DONE_ERROR;
		break;

	case KEY_ABORTED_COMMAND:
		severity = SCSI_ERR_RETRYABLE;
		rval = QUE_COMMAND;
		break;
	case KEY_UNIT_ATTENTION:
		rval = QUE_COMMAND;
		severity = SCSI_ERR_INFO;
		if (ISREMOVABLE(un)) {
			int ua_retry_count = 0;
			while (ua_retry_count++ < SD_UNIT_ATTENTION_RETRY) {
				if (sd_handle_ua(un) == 0)
					break;
				drv_usecwait(500000);
			}
			if (ua_retry_count == SD_UNIT_ATTENTION_RETRY) {
				rval = COMMAND_DONE_ERROR;
				severity = SCSI_ERR_FATAL;
				scsi_log(SD_DEVINFO, sd_label, CE_WARN,
				    "failed to handle UA\n");
				break;
			}
		} else {
			if (SD_RQSENSE->es_add_code == 0x29 &&
			    (un->un_resvd_status & SD_RESERVE) == 1) {
				un->un_resvd_status |= SD_LOST_RESERVE;
				scsi_log(SD_DEVINFO, sd_label, CE_WARN,
				    "Lost Reservation\n");
			}
		}

		break;
	default:
		/*
		 * Undecoded sense key.	 Try retries and hope
		 * that will fix the problem.  Otherwise, we're
		 * dead.
		 */
		scsi_log(SD_DEVINFO, sd_label, CE_WARN,
		    "Unhandled Sense Key '%s\n",
		    sense_keys[SD_RQSENSE->es_key]);
		if (pkt && (int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			severity = SCSI_ERR_RETRYABLE;
			rval = QUE_COMMAND;
		} else {
			severity = SCSI_ERR_FATAL;
			rval = COMMAND_DONE_ERROR;
		}
	}

	if (rval == QUE_COMMAND && bp == un->un_sbufp &&
	    pkt && (pkt->pkt_flags & FLAG_DIAGNOSE) == 0) {
		rval = COMMAND_DONE_ERROR;
	}

	if (bp == un->un_sbufp) {
		if ((pkt && pkt->pkt_flags & FLAG_SILENT) == 0) {
			scsi_errmsg(SD_SCSI_DEVP, pkt, sd_label, severity,
			    bp->b_blkno, un->un_err_blkno, scsi_cmds,
			    SD_RQSENSE);
		}
	} else if (DEBUGGING || severity >= sd_error_level) {
		scsi_errmsg(SD_SCSI_DEVP, pkt, sd_label, severity,
		    bp->b_blkno, un->un_err_blkno, scsi_cmds, SD_RQSENSE);
	}
	return (rval);
}

static int
sd_check_error(struct scsi_disk *un, struct buf *bp)
{
	struct diskhd *dp = &un->un_utab;
	register struct scsi_pkt *pkt = BP_PKT(bp);
	register action;

	ASSERT(mutex_owned(SD_MUTEX));

	if (SCBP(pkt)->sts_busy) {
		int tval = SD_BSY_TIMEOUT;
		if (SCBP(pkt)->sts_scsi2) {
			/* Queue Full status */
			tval = 0;
		} else if (SCBP(pkt)->sts_is) {
			/*
			 * Implicit assumption here is that a device
			 * will only be reserved long enough to
			 * permit a single i/o operation to complete.
			 */
			if ((un->un_resvd_status & SD_FAILFAST) == 1) {
				if ((un->un_resvd_status & SD_RESERVE) == 1) {
					scsi_log(SD_DEVINFO, sd_label, CE_WARN,
					    "Reservation Conflict, HALTING\n");
					bp->b_flags |= B_ERROR;
					return (COMMAND_DONE_ERROR);
				} else {
					scsi_log(SD_DEVINFO, sd_label, CE_WARN,
				"Returning EIO (!Reserved && FailFast)");
					bp->b_flags |= B_ERROR;
					return (COMMAND_DONE_ERROR);
				}
			} else {
				if ((un->un_resvd_status & SD_RESERVE) == 1) {
					scsi_log(SD_DEVINFO, sd_label, CE_WARN,
				"Returning EIO (Reserved && !FailFast)");
					bp->b_flags |= B_ERROR;
					return (COMMAND_DONE_ERROR);
				} else {
					scsi_log(SD_DEVINFO, sd_label, CE_WARN,
					    "Reservation Conflict\n");
					tval = sd_io_time *
					    drv_usectohz(1000000);
				}
			}
		}

		if ((int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
			PKT_INCR_RETRY_CNT(pkt, 1);
			if (tval) {
				if (dp->b_forw == NULL) {
					dp->b_forw = bp;
				} else if (dp->b_forw != bp) {
					/*
					 * put it back on the queue
					 */
					bp->b_actf = dp->b_actf;
					dp->b_actf = bp;
					if (un->un_stats)
						kstat_runq_back_to_waitq(IOSP);
				}
				timeout(sdrestart, (caddr_t)un, tval);
			}
			action = JUST_RETURN;
		} else {
			scsi_log(SD_DEVINFO, sd_label, CE_WARN,
			    "device busy too long\n");
			mutex_exit (SD_MUTEX);
			if (scsi_reset(ROUTE, RESET_TARGET)) {
				action = QUE_COMMAND;
			} else if (scsi_reset(ROUTE, RESET_ALL)) {
				action = QUE_COMMAND;
			} else {
				action = COMMAND_DONE_ERROR;
			}
			mutex_enter (SD_MUTEX);
		}

	} else if (SCBP(pkt)->sts_chk) {
		action = QUE_SENSE;
	} else {
		/*
		 * Get the low order bits of the command byte
		 */
		int com = GETCMD((union scsi_cdb *)pkt->pkt_cdbp);

		/*
		 * If the command is a read or a write, and we have
		 * a non-zero pkt_resid, that is an error. We should
		 * attempt to retry the operation if possible.
		 */
		action = COMMAND_DONE;
		if (pkt->pkt_resid && (com == SCMD_READ || com == SCMD_WRITE)) {
			if ((int) PKT_GET_RETRY_CNT(pkt) < sd_retry_count) {
				PKT_INCR_RETRY_CNT(pkt, 1);
				action = QUE_COMMAND;
			} else {
				/*
				 * As per 1037214, if we have exhausted retries
				 * a command with a residual is in error in
				 * this case.
				 */
				action = COMMAND_DONE_ERROR;
			}
			scsi_log(SD_DEVINFO, sd_label,
			    (action == QUE_COMMAND) ? CE_NOTE : CE_WARN,
			    "incomplete %s- %s\n",
			    (bp->b_flags & B_READ)? "read" : "write",
			    (action == QUE_COMMAND)? "retrying" :
			    "giving up");
			if (action == QUE_COMMAND)
				return (action);
		}

		/*
		 * pkt_resid will reflect, at this point, a residual
		 * of how many bytes left to be transferred there were
		 * from the actual scsi command.
		 *
		 * We only care about reporting this type of error
		 * in any but read or write commands. Since we have
		 * snagged any non-zero pkt_resids with read or writes
		 * above, all we have to do here is add pkt_resid to
		 * b_resid.
		 */

		bp->b_resid += pkt->pkt_resid;
		PKT_SET_RETRY_CNT(pkt, 0);
	}
	return (action);
}

/*
 * CD rom functions
 */

/*
 * This routine does a pause or resume to the cdrom player. Only affect
 * audio play operation.
 */
static int
sr_pause_resume(dev_t dev, caddr_t data)
{
	int	flag, r;
	char	cdb[CDB_GROUP1];
	register struct uscsi_cmd *com;

	com = (struct uscsi_cmd *) kmem_zalloc(sizeof (*com), KM_SLEEP);
	flag = (int)data;
	bzero((caddr_t)cdb, CDB_GROUP1);
	cdb[0] = SCMD_PAUSE_RESUME;
	if (flag)
		cdb[8] = 1;
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT;
	r = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free ((caddr_t) com, sizeof (*com));
	return (r);
}

/*
 * This routine plays audio by msf
 */
static int
sr_play_msf(dev_t dev, caddr_t data, int flag)
{
	int r;
	char	cdb[CDB_GROUP1];
	struct cdrom_msf		msf_struct;
	register struct cdrom_msf	*msf = &msf_struct;
	register struct uscsi_cmd *com;

	if (ddi_copyin((caddr_t)data, (caddr_t)msf, sizeof (struct cdrom_msf),
	    flag))
		return (EFAULT);

	com = (struct uscsi_cmd *) kmem_zalloc(sizeof (*com), KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP1);
	cdb[0] = SCMD_PLAYAUDIO_MSF;
	cdb[3] = msf->cdmsf_min0;
	cdb[4] = msf->cdmsf_sec0;
	cdb[5] = msf->cdmsf_frame0;
	cdb[6] = msf->cdmsf_min1;
	cdb[7] = msf->cdmsf_sec1;
	cdb[8] = msf->cdmsf_frame1;
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT;
	r = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free ((caddr_t) com, sizeof (*com));
	return (r);
}

/*
 * This routine plays audio by track/index
 */
static int
sr_play_trkind(dev_t dev, caddr_t data, int flag)
{
	int r;
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP1];
	struct cdrom_ti		ti_struct;
	register struct cdrom_ti	*ti = &ti_struct;

	if (ddi_copyin((caddr_t)data, (caddr_t)ti, sizeof (struct cdrom_ti),
	    flag))
		return (EFAULT);
	com = kmem_zalloc(sizeof (*com), KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP1);
	cdb[0] = SCMD_PLAYAUDIO_TI;
	cdb[4] = ti->cdti_trk0;
	cdb[5] = ti->cdti_ind0;
	cdb[7] = ti->cdti_trk1;
	cdb[8] = ti->cdti_ind1;
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT;
	r = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free((caddr_t) com, sizeof (*com));
	return (r);
}

#ifdef FIXEDFIRMWARE
/*
 * This routine control the audio output volume
 */
static int
sr_volume_ctrl(dev_t dev, caddr_t data, int flag)
{
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP0];
	struct cdrom_volctrl	volume;
	struct cdrom_volctrl	*vol = &volume;
	caddr_t buffer;
	int	rtn;
	struct scsi_disk *un;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_volume_ctrl\n");

	if (ddi_copyin((caddr_t)data, (caddr_t)vol,
	    sizeof (struct cdrom_volctrl), flag))
		return (EFAULT);

	buffer = kmem_zalloc((size_t) 20, KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP0);
	cdb[0] = SCMD_MODE_SELECT;
	cdb[4] = 20;

	/*
	 * fill in the input data. Set the output channel 0, 1 to
	 * output port 0, 1 respestively. Set output channel 2, 3 to
	 * mute. The function only adjust the output volume for channel
	 * 0 and 1.
	 */
	buffer[4] = 0xe;
	buffer[5] = 0xe;
	buffer[6] = 0x4;	/* set the immediate bit to 1 */
	buffer[12] = 0x01;
	buffer[13] = vol->channel0;
	buffer[14] = 0x02;
	buffer[15] = vol->channel1;

	com = (struct uscsi_cmd *) kmem_zalloc(sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_bufaddr = buffer;
	com->uscsi_buflen = 20;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT;

	rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free(buffer, 20);
	kmem_free((caddr_t) com, sizeof (*com));
	return (rtn);
}
#else
/*
 * This routine control the audio output volume
 */
static int
sr_volume_ctrl(dev_t dev, caddr_t  data, int flag)
{
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP1];
	struct cdrom_volctrl	volume;
	struct cdrom_volctrl	*vol = &volume;
	caddr_t buffer;
	int	rtn;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_volume_ctrl\n");

	if (ddi_copyin((caddr_t)data, (caddr_t)vol,
	    sizeof (struct cdrom_volctrl), flag))
		return (EFAULT);

	buffer = kmem_zalloc((size_t) 18, KM_SLEEP);
	bzero(cdb, CDB_GROUP1);

	cdb[0] = 0xc9;	/* vendor unique command */
	cdb[8] = 0x12;

	/*
	 * fill in the input data. Set the output channel 0, 1 to
	 * output port 0, 1 respestively. Set output channel 2, 3 to
	 * mute. The function only adjust the output volume for channel
	 * 0 and 1.
	 */
	buffer[10] = 0x01;
	buffer[11] = vol->channel0;
	buffer[12] = 0x02;
	buffer[13] = vol->channel1;

	com = (struct uscsi_cmd *) kmem_zalloc(sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_bufaddr = buffer;
	com->uscsi_buflen = 0x12;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT;
	rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free(buffer, 18);
	kmem_free((caddr_t) com, sizeof (*com));
	return (rtn);
}
#endif FIXEDFIRMWARE


static int
sr_read_subchannel(dev_t dev, caddr_t data, int flag)
{
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP1];
	caddr_t buffer;
	int	rtn;
	struct	cdrom_subchnl	subchanel;
	struct	cdrom_subchnl	*subchnl = &subchanel;
	struct scsi_disk *un;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_read_subchannel.\n");

	if (ddi_copyin((caddr_t)data, (caddr_t)subchnl,
	    sizeof (struct cdrom_subchnl), flag))
		return (EFAULT);

	buffer = kmem_zalloc((size_t) 16, KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP1);
	cdb[0] = SCMD_READ_SUBCHANNEL;
	cdb[1] = (subchnl->cdsc_format & CDROM_LBA) ? 0 : 0x02;
	/*
	 * set the Q bit in byte 2 to 1.
	 */
	cdb[2] = 0x40;
	/*
	 * This byte (byte 3) specifies the return data format. Proposed
	 * by Sony. To be added to SCSI-2 Rev 10b
	 * Setting it to one tells it to return time-data format
	 */
	cdb[3] = 0x01;
	cdb[8] = 0x10;

	com = (struct uscsi_cmd *) kmem_zalloc(sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_bufaddr = buffer;
	com->uscsi_buflen = 0x10;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_READ;

	rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	subchnl->cdsc_audiostatus = buffer[1];
	subchnl->cdsc_trk = buffer[6];
	subchnl->cdsc_ind = buffer[7];
	subchnl->cdsc_adr = buffer[5] & 0xF0;
	subchnl->cdsc_ctrl = buffer[5] & 0x0F;
	if (subchnl->cdsc_format & CDROM_LBA) {
		subchnl->cdsc_absaddr.lba =
		    ((u_char)buffer[8] << 24) +
		    ((u_char)buffer[9] << 16) +
		    ((u_char)buffer[10] << 8) +
		    ((u_char)buffer[11]);
		subchnl->cdsc_reladdr.lba =
		    ((u_char)buffer[12] << 24) +
		    ((u_char)buffer[13] << 16) +
		    ((u_char)buffer[14] << 8) +
		    ((u_char)buffer[15]);
	} else {
		subchnl->cdsc_absaddr.msf.minute = buffer[9];
		subchnl->cdsc_absaddr.msf.second = buffer[10];
		subchnl->cdsc_absaddr.msf.frame = buffer[11];
		subchnl->cdsc_reladdr.msf.minute = buffer[13];
		subchnl->cdsc_reladdr.msf.second = buffer[14];
		subchnl->cdsc_reladdr.msf.frame = buffer[15];
	}
	kmem_free(buffer, 16);
	kmem_free((caddr_t) com, sizeof (*com));
	if (ddi_copyout((caddr_t)subchnl, (caddr_t)data,
	    sizeof (struct cdrom_subchnl), flag))
		return (EFAULT);
	return (rtn);
}


static int
sr_read_mode2(dev_t dev, caddr_t data, int flag)
{
	register struct uscsi_cmd *com;
	u_char	cdb[CDB_GROUP0];
	int	rtn;
	auto struct cdrom_read mode2_struct;
	register struct	 cdrom_read *mode2 = &mode2_struct;
	register struct scsi_disk *un;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_read_mode2.\n");

	if (ddi_copyin(data, (caddr_t)mode2, sizeof (*mode2), flag)) {
		return (EFAULT);
	}

	if (un->un_secsize == SECSIZE_FIVETWELVE)
		mode2->cdread_lba >>= 2;

	bzero((caddr_t)cdb, CDB_GROUP0);
	cdb[0] = SCMD_READ;
	cdb[1] = (u_char)((mode2->cdread_lba >> 16) & 0XFF);
	cdb[2] = (u_char)((mode2->cdread_lba >> 8) & 0xFF);
	cdb[3] = (u_char)(mode2->cdread_lba & 0xFF);
	cdb[4] = mode2->cdread_buflen / 2336;

	com = (struct uscsi_cmd *) kmem_zalloc(sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = (caddr_t)cdb;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_bufaddr = mode2->cdread_bufaddr;
	com->uscsi_buflen = mode2->cdread_buflen;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_READ;

	mutex_enter(SD_MUTEX);
	if (sr_sector_mode(dev, 2) == 0) {
		mutex_exit(SD_MUTEX);
		rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_USERSPACE);
		mutex_enter(SD_MUTEX);
		if (sr_sector_mode(dev, 0) != 0) {
			scsi_log(SD_DEVINFO, sd_label,
			    CE_WARN, "can't to switch back to mode 1\n");
			if (rtn == 0)
				rtn = EIO;
		}
	}
	mutex_exit(SD_MUTEX);
	kmem_free ((caddr_t) com, sizeof (*com));
	return (rtn);
}

static int
sr_read_mode1(dev_t dev, caddr_t data, int flag)
{
	register struct uscsi_cmd *com;
	u_char	cdb[CDB_GROUP0];
	int	rtn;
	struct	cdrom_read	mode1_struct;
	struct	cdrom_read	*mode1 = &mode1_struct;
	struct scsi_disk *un;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_read_mode1.\n");

	if (ddi_copyin((caddr_t)data, (caddr_t)mode1,
	    sizeof (struct cdrom_read), flag))
		return (EFAULT);

	bzero((caddr_t)cdb, CDB_GROUP0);
	cdb[0] = SCMD_READ;
	cdb[1] = (u_char)((mode1->cdread_lba >> 16) & 0XFF);
	cdb[2] = (u_char)((mode1->cdread_lba >> 8) & 0xFF);
	cdb[3] = (u_char)(mode1->cdread_lba & 0xFF);
	cdb[4] = mode1->cdread_buflen >> 11;

	com = (struct uscsi_cmd *) kmem_zalloc (sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = (caddr_t)cdb;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_bufaddr = mode1->cdread_bufaddr;
	com->uscsi_buflen = mode1->cdread_buflen;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_READ;

	rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_USERSPACE);
	kmem_free((caddr_t) com, sizeof (*com));
	return (rtn);
}


static int
sr_read_tochdr(dev_t dev, caddr_t data, int flag)
{
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP1];
	caddr_t buffer;
	int	rtn;
	struct cdrom_tochdr	header;
	struct cdrom_tochdr	*hdr = &header;
	struct scsi_disk *un;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_read_tochdr.\n");


	buffer = kmem_zalloc((size_t) 4, KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP1);
	cdb[0] = SCMD_READ_TOC;
	cdb[6] = 0x00;
	/*
	 * byte 7, 8 are the allocation length. In this case, it is 4 bytes.
	 */
	cdb[8] = 0x04;
	com = (struct uscsi_cmd *) kmem_alloc (sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_bufaddr = buffer;
	com->uscsi_buflen = 0x04;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_READ;

	rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	hdr->cdth_trk0 = buffer[2];
	hdr->cdth_trk1 = buffer[3];
	kmem_free(buffer, 4);
	kmem_free((caddr_t) com, sizeof (*com));
	if (ddi_copyout((caddr_t)hdr, (caddr_t)data,
	    sizeof (struct cdrom_tochdr), flag))
		return (EFAULT);
	return (rtn);
}

/*
 * This routine read the toc of the disc and returns the information
 * of a particular track. The track number is specified by the ioctl
 * caller.
 */
static int
sr_read_tocentry(dev_t dev, caddr_t data, int flag)
{
	register struct uscsi_cmd *com;
	char	cdb[CDB_GROUP1];
	struct cdrom_tocentry	toc_entry;
	struct cdrom_tocentry	*entry = &toc_entry;
	caddr_t buffer;
	int	rtn, rtn1;
	int	lba;
	struct scsi_disk *un;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG, "in sr_read_tocentry.\n");

	if (ddi_copyin((caddr_t)data, (caddr_t)entry,
	    sizeof (struct cdrom_tocentry), flag))
		return (EFAULT);

	if (!(entry->cdte_format & (CDROM_LBA | CDROM_MSF))) {
		return (EINVAL);
	}

	buffer = kmem_zalloc((size_t) 12, KM_SLEEP);
	bzero((caddr_t)cdb, CDB_GROUP1);

	cdb[0] = SCMD_READ_TOC;
	/* set the MSF bit of byte one */
	cdb[1] = (entry->cdte_format & CDROM_LBA) ? 0 : 2;
	cdb[6] = entry->cdte_track;
	/*
	 * byte 7, 8 are the allocation length. In this case, it is 4 + 8
	 * = 12 bytes, since we only need one entry.
	 */
	cdb[8] = 0x0C;
	com = (struct uscsi_cmd *) kmem_alloc (sizeof (*com), KM_SLEEP);
	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP1;
	com->uscsi_bufaddr = buffer;
	com->uscsi_buflen = 0x0C;
	com->uscsi_flags = USCSI_DIAGNOSE|USCSI_SILENT|USCSI_READ;

	rtn = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	entry->cdte_adr = (buffer[5] & 0xF0) >> 4;
	entry->cdte_ctrl = (buffer[5] & 0x0F);
	if (entry->cdte_format & CDROM_LBA) {
		entry->cdte_addr.lba =
		    ((u_char)buffer[8] << 24) +
		    ((u_char)buffer[9] << 16) +
		    ((u_char)buffer[10] << 8) +
		    ((u_char)buffer[11]);
	} else {
		entry->cdte_addr.msf.minute = buffer[9];
		entry->cdte_addr.msf.second = buffer[10];
		entry->cdte_addr.msf.frame = buffer[11];
	}

	if (rtn) {
		kmem_free(buffer, 12);
		kmem_free((caddr_t) com, sizeof (*com));
		return (rtn);
	}

	/*
	 * Now do a readheader to determine which data mode it is in.
	 * ...If the track is a data track
	 */
	if ((entry->cdte_ctrl & CDROM_DATA_TRACK) &&
	    (entry->cdte_track != CDROM_LEADOUT)) {
		if (entry->cdte_format & CDROM_LBA) {
			lba = entry->cdte_addr.lba;
		} else {
			lba =
			    (((entry->cdte_addr.msf.minute * 60) +
			    (entry->cdte_addr.msf.second)) * 75) +
			    entry->cdte_addr.msf.frame;
		}
		bzero((caddr_t)cdb, CDB_GROUP1);
		cdb[0] = SCMD_READ_HEADER;
		cdb[2] = (u_char)((lba >> 24) & 0xFF);
		cdb[3] = (u_char)((lba >> 16) & 0xFF);
		cdb[4] = (u_char)((lba >> 8) & 0xFF);
		cdb[5] = (u_char)(lba & 0xFF);
		cdb[8] = 0x08;
		com->uscsi_buflen = 0x08;

		rtn1 = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
		if (rtn1) {
			kmem_free(buffer, 12);
			kmem_free((caddr_t) com, sizeof (*com));
			return (rtn1);
		}
		entry->cdte_datamode = buffer[0];

	} else {
		entry->cdte_datamode = (u_char) -1;
	}

	kmem_free(buffer, 12);
	kmem_free((caddr_t) com, sizeof (*com));

	if (ddi_copyout((caddr_t)entry, data,
	    sizeof (struct cdrom_tocentry), flag))
		return (EFAULT);
	return (rtn);
}

/*
 * This routine sets the drive to read 2048 bytes per sector
 */
static int
sr_mode_sense(dev_t dev, int page, char *page_data, int page_size)
{

	int r;
	char	cdb[CDB_GROUP0];
	register struct uscsi_cmd *com;

	com = kmem_zalloc(sizeof (*com), KM_SLEEP);

	bzero((caddr_t)cdb, CDB_GROUP0);
	cdb[0] = SCMD_MODE_SENSE;
	cdb[2] = (char) page;
	cdb[4] = (char) page_size;

	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_bufaddr = page_data;
	com->uscsi_buflen = page_size;
	com->uscsi_flags = USCSI_DIAGNOSE | USCSI_SILENT |
			    USCSI_READ;

	r = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);
	kmem_free((caddr_t) com, sizeof (*com));
	return (r);
}

/*
 * This routine does a mode select for the cdrom
 */
static int
sr_mode_select(dev_t dev, char *page_data, int page_size)
{

	int r;
	char	cdb[CDB_GROUP0];
	register struct uscsi_cmd *com;

	com = kmem_zalloc(sizeof (*com), KM_SLEEP);

	/*
	 * then, do a mode select to set what ever info
	 */
	bzero((caddr_t)cdb, CDB_GROUP0);
	cdb[0] = SCMD_MODE_SELECT;
	cdb[4] = (char) page_size;

	com->uscsi_cdb = cdb;
	com->uscsi_cdblen = CDB_GROUP0;
	com->uscsi_bufaddr = page_data;
	com->uscsi_buflen = page_size;
	com->uscsi_flags = USCSI_DIAGNOSE | USCSI_SILENT | USCSI_WRITE;

	r = sdioctl_cmd(dev, com, UIO_SYSSPACE, UIO_SYSSPACE);

	kmem_free((caddr_t) com, sizeof (*com));
	return (r);
}

/*
 * This routine sets the drive to read 512 bytes per sector
 */
static int
sr_sector_mode(dev_t dev, int mode)
{
	int r;
	u_char state;
	register char *sense, *select;
	struct scsi_disk *un;


	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	ASSERT(mutex_owned(SD_MUTEX));

	state = un->un_last_state;
	New_state(un, SD_STATE_OPENING);
	mutex_exit(SD_MUTEX);

	sense = kmem_zalloc(20, KM_SLEEP);
	if ((r = sr_mode_sense(dev, 0x81, sense, 20)) != 0) {
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "sr_sector_mode: Mode Sense failed\n");
		kmem_free((caddr_t) sense, 20);
		mutex_enter(SD_MUTEX);
		un->un_state = un->un_last_state;
		un->un_last_state = state;
		return (r);
	}
	select = kmem_zalloc(20, KM_SLEEP);

	select[3] = 0x08;

	if (mode == 2) {
		select[10] = 0x09;
		select[11] = 0x20;
		select[12] = 0x01;
		select[13] = 0x06;
		select[14] = sense[14] | 0x01;
		select[15] = sense[15];
	} else {
		select[10] = ((un->un_secsize >> 8) & 0xff);
		select[11] = (un->un_secsize & 0xff);
		select[12] = 0x01;
		select[13] = 0x06;
		select[14] = sense[14];
		select[15] = sense[15];
	}

	if (select[10] == sense[10] && select[11] == sense[11] &&
	    select[12] == 0x01 && select[13] == 0x06 &&
	    select[14] == sense[14]) {
		kmem_free((caddr_t) select, 20);
		kmem_free((caddr_t) sense, 20);
		mutex_enter(SD_MUTEX);
		un->un_state = un->un_last_state;
		un->un_last_state = state;
		return (0);
	}

	if ((r = sr_mode_select(dev, select, 20)) != 0) {
		SD_DEBUG2(SD_DEVINFO, sd_label, SCSI_DEBUG,
		    "sr_sector_mode: Mode Select failed\n");
		kmem_free((caddr_t) select, 20);
		kmem_free((caddr_t) sense, 20);
		mutex_enter(SD_MUTEX);
		un->un_state = un->un_last_state;
		un->un_last_state = state;
		return (r);
	}
	kmem_free((caddr_t) sense, 20);
	kmem_free((caddr_t) select, 20);
	mutex_enter(SD_MUTEX);
	return (0);
}

static void
sd_build_user_vtoc(struct scsi_disk *un, struct vtoc *vtoc)
{

	int i;
	long nblks;
	struct dk_map2 *lpart;
	struct dk_map	*lmap;
	struct partition *vpart;

	ASSERT(mutex_owned(SD_MUTEX));

	/*
	 * Return vtoc structure fields in the provided VTOC area, addressed
	 * by *vtoc.
	 *
	 */

	bzero((caddr_t) vtoc, sizeof (struct vtoc));

	bcopy((caddr_t) un->un_vtoc.v_bootinfo, (caddr_t) vtoc->v_bootinfo,
	    sizeof (vtoc->v_bootinfo));

	vtoc->v_sanity		= VTOC_SANE;
	vtoc->v_version		= un->un_vtoc.v_version;

	bcopy((caddr_t) un->un_vtoc.v_volume, (caddr_t) vtoc->v_volume,
	    LEN_DKL_VVOL);

	vtoc->v_sectorsz = un->un_secsize;
	vtoc->v_nparts = un->un_vtoc.v_nparts;

	bcopy((caddr_t) un->un_vtoc.v_reserved, (caddr_t) vtoc->v_reserved,
	    sizeof (vtoc->v_reserved));
	/*
	 * Convert partitioning information.
	 *
	 * Note the conversion from starting cylinder number
	 * to starting sector number.
	 */
	lmap = un->un_map;
	lpart = un->un_vtoc.v_part;
	vpart = vtoc->v_part;

	nblks = un->un_g.dkg_nsect * un->un_g.dkg_nhead;

	for (i = 0; i < V_NUMPAR; i++) {
		vpart->p_tag	= lpart->p_tag;
		vpart->p_flag	= lpart->p_flag;
		vpart->p_start	= lmap->dkl_cylno * nblks;
		vpart->p_size	= lmap->dkl_nblk;

		lmap++;
		lpart++;
		vpart++;
	}

	bcopy((caddr_t) un->un_vtoc.v_timestamp, (caddr_t) vtoc->timestamp,
	    sizeof (vtoc->timestamp));

	bcopy((caddr_t) un->un_asciilabel, (caddr_t) vtoc->v_asciilabel,
	    LEN_DKL_ASCII);

}

static int
sd_build_label_vtoc(struct scsi_disk *un, struct vtoc *vtoc)
{

	struct dk_map		*lmap;
	struct dk_map2		*lpart;
	struct partition	*vpart;
	long			nblks;
	long			ncyl;
	int			i;

	ASSERT(mutex_owned(SD_MUTEX));

	/*
	 * Sanity-check the vtoc
	 */
	if (vtoc->v_sanity != VTOC_SANE || vtoc->v_sectorsz != un->un_secsize ||
			vtoc->v_nparts != V_NUMPAR) {
		return (EINVAL);
	}

	nblks = un->un_g.dkg_nsect * un->un_g.dkg_nhead;

	vpart = vtoc->v_part;
	for (i = 0; i < V_NUMPAR; i++) {
		if ((vpart->p_start % nblks) != 0)
			return (EINVAL);
		ncyl = vpart->p_start % nblks;
		ncyl += vpart->p_size % nblks;
		if ((vpart->p_size % nblks) != 0)
			ncyl++;
		if (ncyl > (long)un->un_g.dkg_ncyl)
			return (EINVAL);
		vpart++;
	}


	/*
	 * Put appropriate vtoc structure fields into the disk label
	 *
	 */

	i = 3 * sizeof (unsigned long);
	bcopy((caddr_t) vtoc->v_bootinfo, (caddr_t) un->un_vtoc.v_bootinfo,
	    sizeof (vtoc->v_bootinfo));

	un->un_vtoc.v_sanity = vtoc->v_sanity;
	un->un_vtoc.v_version = vtoc->v_version;

	bcopy((caddr_t) vtoc->v_volume, (caddr_t) un->un_vtoc.v_volume,
	    LEN_DKL_VVOL);

	un->un_vtoc.v_nparts = vtoc->v_nparts;

	bcopy((caddr_t) vtoc->v_reserved, (caddr_t) un->un_vtoc.v_reserved,
	    sizeof (vtoc->v_reserved));

	/*
	 * Note the conversion from starting sector number
	 * to starting cylinder number.
	 * Return error if division results in a remainder.
	 */
	lmap = un->un_map;
	lpart = un->un_vtoc.v_part;
	vpart = vtoc->v_part;


	for (i = 0; i < (int)vtoc->v_nparts; i++) {
		lpart->p_tag  = vtoc->v_part[i].p_tag;
		lpart->p_flag = vtoc->v_part[i].p_flag;
		lmap->dkl_cylno = vpart->p_start / nblks;
		lmap->dkl_nblk = vpart->p_size;

		lmap++;
		lpart++;
		vpart++;
	}

	bcopy((caddr_t) vtoc->timestamp, (caddr_t) un->un_vtoc.v_timestamp,
	    sizeof (vtoc->timestamp));

	bcopy((caddr_t) vtoc->v_asciilabel, (caddr_t) un->un_asciilabel,
	    LEN_DKL_ASCII);

	return (0);
}

/*
 * Disk geometry macros
 *
 *	spc:		sectors per cylinder
 *	chs2bn:		cyl/head/sector to block number
 */
#define	spc(l)		(((l)->dkl_nhead*(l)->dkl_nsect)-(l)->dkl_apc)

#define	chs2bn(l, c, h, s)	\
			((daddr_t)((c)*spc(l)+(h)*(l)->dkl_nsect+(s)))


static int
sd_write_label(dev_t dev)
{
	int i, status;
	int sec, blk, head, cyl;
	short sum, *sp;
	register struct scsi_disk *un;
	caddr_t buffer;
	struct dk_label *dkl;
	struct uscsi_cmd	ucmd;
	union scsi_cdb cdb;

	if ((un = ddi_get_soft_state(sd_state, SDUNIT(dev))) == NULL ||
		(un->un_state == SD_STATE_DETACHING))
		return (ENXIO);

	ASSERT(mutex_owned(SD_MUTEX));

	buffer = kmem_zalloc(sizeof (struct dk_label), KM_SLEEP);
	dkl = (struct dk_label *) buffer;
	bzero((caddr_t) dkl, sizeof (struct dk_label));

	bcopy((caddr_t) un->un_asciilabel, (caddr_t) dkl->dkl_asciilabel,
	    LEN_DKL_ASCII);
	bcopy((caddr_t) &un->un_vtoc, (caddr_t) &(dkl->dkl_vtoc),
	    sizeof (struct dk_vtoc));

	dkl->dkl_rpm	= un->un_g.dkg_rpm;
	dkl->dkl_pcyl	= un->un_g.dkg_pcyl;
	dkl->dkl_apc	= un->un_g.dkg_apc;
	dkl->dkl_obs1	= un->un_g.dkg_obs1;
	dkl->dkl_obs2	= un->un_g.dkg_obs2;
	dkl->dkl_intrlv = un->un_g.dkg_intrlv;
	dkl->dkl_ncyl	= un->un_g.dkg_ncyl;
	dkl->dkl_acyl	= un->un_g.dkg_acyl;
	dkl->dkl_nhead	= un->un_g.dkg_nhead;
	dkl->dkl_nsect	= un->un_g.dkg_nsect;
	dkl->dkl_obs3	= un->un_g.dkg_obs3;

	bcopy((caddr_t) un->un_map, (caddr_t) dkl->dkl_map,
	    NDKMAP * sizeof (struct dk_map));

	dkl->dkl_magic			= DKL_MAGIC;
	dkl->dkl_write_reinstruct	= un->un_g.dkg_write_reinstruct;
	dkl->dkl_read_reinstruct	= un->un_g.dkg_read_reinstruct;

	/*
	 * Construct checksum for the new disk label
	 */
	sum = 0;
	sp = (short *) dkl;
	i = sizeof (struct dk_label)/sizeof (short);
	while (i--) {
		sum ^= *sp++;
	}
	dkl->dkl_cksum = sum;

	/*
	 * Do the USCSI Write here
	 */

	/*
	 * Write the Primary label using the USCSI interface
	 * Write at Block 0.
	 * Build and execute the uscsi ioctl.  We build a group0
	 * or group1 command as necessary, since some targets
	 * may not support group1 commands.
	 */
	(void) bzero((caddr_t) &ucmd, sizeof (ucmd));
	(void) bzero((caddr_t) &cdb, sizeof (union scsi_cdb));
	cdb.scc_cmd = SCMD_WRITE;
	ucmd.uscsi_flags = USCSI_WRITE;
	FORMG0ADDR(&cdb, 0);
	FORMG0COUNT(&cdb, (u_char)1);
	ucmd.uscsi_cdblen = CDB_GROUP0;
	ucmd.uscsi_cdb = (caddr_t) &cdb;
	ucmd.uscsi_bufaddr = (caddr_t) dkl;
	ucmd.uscsi_buflen = un->un_secsize;
	ucmd.uscsi_flags |= USCSI_SILENT;
	mutex_exit(SD_MUTEX);
	status = sdioctl_cmd(dev, &ucmd, UIO_SYSSPACE, UIO_SYSSPACE);
	mutex_enter(SD_MUTEX);
	if (status != 0) {
		kmem_free(buffer, sizeof (struct dk_label));
		return (status);
	}



	/*
	 * Calculate where the backup labels go.  They are always on
	 * the last alternate cylinder, but some older drives put them
	 * on head 2 instead of the last head.	They are always on the
	 * first 5 odd sectors of the appropriate track.
	 *
	 * We have no choice at this point, but to believe that the
	 * disk label is valid.	 Use the geometry of the disk
	 * as described in the label.
	 */
	cyl = dkl->dkl_ncyl + dkl->dkl_acyl - 1;
	head = dkl->dkl_nhead-1;

	/*
	 * Write and verify the backup labels.
	 */
	for (sec = 1; sec < 5 * 2 + 1; sec += 2) {
		blk = chs2bn(dkl, cyl, head, sec);
		if (blk < (2<<20)) {
			FORMG0ADDR(&cdb, blk);
			FORMG0COUNT(&cdb, (u_char)1);
			cdb.scc_cmd = SCMD_WRITE;
			ucmd.uscsi_cdblen = CDB_GROUP0;
		} else {
			FORMG1ADDR(&cdb, blk);
			FORMG1COUNT(&cdb, 1);
			cdb.scc_cmd = SCMD_WRITE;
			ucmd.uscsi_cdblen = CDB_GROUP1;
			cdb.scc_cmd |= SCMD_GROUP1;
		}
		mutex_exit(SD_MUTEX);
		status = sdioctl_cmd(dev, &ucmd, UIO_SYSSPACE, UIO_SYSSPACE);
		mutex_enter(SD_MUTEX);
		if (status != 0) {
			kmem_free(buffer, sizeof (struct dk_label));
			return (status);
		}
	}

	kmem_free(buffer, sizeof (struct dk_label));
	return (0);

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
 * Print a piece of inquiry data- cleaned up for non-printable characters
 * and stopping at the first space character after the beginning of the
 * passed string;
 */

static void
inq_fill(char *p, int l, char *s)
{
	register unsigned i = 0;
	char c;

	while (i++ < l) {
		if ((c = *p++) < ' ' || c >= 0177) {
			c = '*';
		} else if (i != 1 && c == ' ') {
			break;
		}
		*s++ = c;
	}
	*s++ = 0;
}
