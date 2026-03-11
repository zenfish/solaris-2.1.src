/*
 * Copyright (c) 1989-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)fd.c	1.309/25/92 SMI"

/*
 * Intel 82072/82077 Floppy Disk Driver
 */

/*
 * Notes
 *
 *	0. The driver supports 3 flavors of hardware design:
 *		"fd"		- sun4c	- 82072 with Auxio
 *		"fd"		- clone	- 82077 with sun4c style Auxio
 *		"SUNW,fdtwo"	- sun4m	- 82077 with sun4m style Auxio
 *	   In addition it supports an apparent bug in some versions of
 *	   the 82077 controller.
 *
 *	1. The driver is mostly set up for multiple controllers, multiple
 *	drives. However- we *do* assume the use of the AUXIO register, and
 *	if we ever have > 1 fdc, we'll have to see what that means. This
 *	is all intrinsically machine specific, but there isn't much we
 *	can do about it.
 *
 *	2. The driver also is structured to deal with one drive active at
 *	a time. This is because the 82072 chip is known to be buggy with
 *	respect to overlapped seeks.
 *
 *	3. The high level interrupt code is in assembler, and runs in a
 *	sparc trap window. It acts as a pseudo-dma engine as well as
 *	handles a couple of other interrupts. When it gets its job done,
 *	it schedules a second stage interrupt (soft interrupt) which
 *	is then fielded here in fd_lointr.
 *
 *	4. Nearly all locking is done on a lower level MUTEX_DRIVER
 *	mutex. The locking is quite conservative, and is generally
 *	established very close to any of the entries into the driver.
 *	There is nearly no locking done of the high level MUTEX_DRIVER
 *	mutex (which generally is a SPIN mutex because the floppy usually
 *	interrupts above LOCK_LEVEL). The assembler high level interrupt
 *	handler grabs the high level mutex, but the code in the driver
 *	here is especially structured to not need to do this.
 *
 *	5. Fdrawioctl commands that pass data are not optimized for
 *	speed. If they need to be faster, the driver structure will
 *	have to be redone such that fdrawioctl calls physio after
 *	cons'ing up a uio structure and that fdstart will be able
 *	to detect that a particular buffer is a 'special' buffer.
 *
 *	6. Removable media support is not complete.
 *
 *	7. The driver is not unloadable at this time.
 */


#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/buf.h>
#include <sys/ioctl.h>
#include <sys/uio.h>
#include <sys/open.h>
#include <sys/conf.h>
#include <sys/file.h>
#include <sys/cmn_err.h>
#include <sys/kmem.h>
#include <sys/stat.h>

#include <sys/dklabel.h>
#include <sys/vtoc.h>
#include <sys/dkio.h>
#include <sys/fdio.h>

#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/kstat.h>
#include <sys/obpdefs.h>

#include <sys/fdreg.h>
#include <sys/fdvar.h>


/*
 * Defines
 */
#define	KIOSP	KSTAT_IO_PTR(un->un_iostat)
#define	KIOIP	KSTAT_INTR_PTR(fdc->c_intrstat)
#define	FD_TCBUG
#define	FD_DEBUG 1
#define	MEDIUM_DENSITY	0x40
#define	SEC_SIZE_CODE	(fdctlr.c_csb->csb_unit]->un_chars->medium ? 3 : 2)
#define	CMD_READ	(MT + SK + FDRAW_RDCMD + MFM)
#define	CMD_WRITE	(MT + FDRAW_WRCMD + MFM)
#define	IOCTL_DEBUG	0xaa	/* For debugging only */
#define	C		CE_CONT


/*
 * Sony MP-F17W-50D Drive Parameters
 *				High Capacity
 *	Capacity unformatted	2Mb
 *	Capacity formatted	1.47Mb
 *	Encoding method	 MFM
 *	Recording density	17434 bpi
 *	Track density		135 tpi
 *	Cylinders		80
 *	Heads			2
 *	Tracks			160
 *	Rotational speed	300 rpm
 *	Transfer rate		250/500 kbps
 *	Latency (average)	100 ms
 *	Access time
 *		Average		95 ms
 *		Track to track	3 ms
 *	Head settling time	15 ms
 *	Motor start time	500 ms
 *	Head load time		? ms
 */


/*
 * Function prototypes
 */

static int fd_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg,
		void **result);
static int fd_identify(dev_info_t *);
static int fd_attach(dev_info_t *, ddi_attach_cmd_t);
static int fd_detach(dev_info_t *, ddi_detach_cmd_t);
static dev_info_t *
fd_get_dev_info(dev_t, int);
static int
fd_prop_op(dev_t, dev_info_t *, ddi_prop_op_t, int, char *, caddr_t, int *);
static int fd_open(dev_t *, int, int, cred_t *);
static int fd_close(dev_t, int, int, cred_t *);
static int fd_strategy(struct buf *);
static int fd_read(dev_t, struct uio *, cred_t *);
static int fd_write(dev_t, struct uio *, cred_t *);
static int fd_ioctl(dev_t, int, int, int, cred_t *, int *);
static int fdrawioctl(struct fdctlr *, int, caddr_t);
static int fdformat(struct fdctlr *fdc, int slave, int cyl, int hd);


static void fdstart(struct fdctlr *);
static int fdexec(struct fdctlr *fdc, int flags);
static int fdrecover(struct fdctlr *);

static u_int fd_lointr(caddr_t arg);
static void fdwatch(caddr_t);

static void fdgetcsb(struct fdctlr *);
static void fdretcsb(struct fdctlr *);
static void fdreset(struct fdctlr *);
static int fdrecalseek(struct fdctlr *fdc, int slave, int arg, int execflg);
static int fdsensedrv(struct fdctlr *fdc, int slave);
static int fdcheckdisk(struct fdctlr *fdc, int slave);

static void fdselect(struct fdctlr *fdc, int slave, int onoff);
static void fdeject(struct fdctlr *, int slave);
static fdsense_chng(struct fdctlr *, int slave);

static int fdgetlabel(struct fdctlr *fdc, int slave);
static int fdrw(struct fdctlr *fdc, int, int, int, int, int, caddr_t, u_int);
static void fdunpacklabel(struct packed_label *, struct dk_label *);
static int fd_build_label_vtoc(struct fdunit *, struct vtoc *);
static void fd_build_user_vtoc(struct fdunit *, struct vtoc *);

static struct fdctlr *fd_getctlr(dev_t);
static int fd_unit_is_open(struct fdunit *);
static caddr_t fd_getauxiova();

extern u_int fd_intr(caddr_t);	/* defined in fd_asm.s */
extern u_int fd_fastintr(void); /* defined in fd_asm.s */
extern void set_auxioreg();

/*
 * bss (uninitialized data)
 */
struct	fdctlr	*fdctlrs;	/* linked list of controllers */

/*
 * initialized data
 */

static u_char rwretry = 10;
static u_char skretry = 5;

static struct driver_minor_data {
	char	*name;
	int	minor;
	int	type;
} fd_minor [] = {
	{ "a", 0, S_IFBLK},
	{ "b", 1, S_IFBLK},
	{ "c", 2, S_IFBLK},
	{ "a,raw", 0, S_IFCHR},
	{ "b,raw", 1, S_IFCHR},
	{ "c,raw", 2, S_IFCHR},
	{0}
};

/*
 * error handling
 *
 * for debugging, set rwretry and skretry = 1
 *		set fderrlevel to 1
 *		set fderrmask  to 224  or 100644
 *
 * after debug set rwretry to 10, skretry to 5, and fderrlevel to 3
 * set fderrmask to FDEM_ALL
 * remove the define FD_DEBUG
 *
 */
static int fderrmask = FDEM_ALL;
static int fderrlevel = 3;
static int tosec = 16;	/* long timeouts for sundiag for now */


/*
 * Specify/Configure cmd parameters
 */
static u_char fdspec[2] = { 0xc2, 0x33 };	/*  "specify" parameters */
static u_char fdconf[3] = { 0x64, 0x58, 0x00 }; /*  "configure" parameters */

/*
 * default characteristics
 */
static struct fd_char fdtypes[] = {
	{	/* struct fd_char fdchar_highdens */
		0, 		/* medium */
		500, 		/* transfer rate */
		80, 		/* number of cylinders */
		2, 		/* number of heads */
		512, 		/* sector size */
		18, 		/* sectors per track */
		-1, 		/* (NA) # steps per data track */
	},
	{	/* struct fd_char fdchar_meddens */
		1, 		/* medium */
		500, 		/* transfer rate */
		77, 		/* number of cylinders */
		2, 		/* number of heads */
		1024, 		/* sector size */
		8, 		/* sectors per track */
		-1, 		/* (NA) # steps per data track */
	},
	{	/* struct fd_char fdchar_lowdens  */
		0, 		/* medium */
		250, 		/* transfer rate */
		80, 		/* number of cylinders */
		2, 		/* number of heads */
		512, 		/* sector size */
		9, 		/* sectors per track */
		-1, 		/* (NA) # steps per data track */
	}
};
static int nfdtypes = sizeof (fdtypes) / sizeof (fdtypes[0]);

/*
 * Default Label & partition maps
 */
static struct packed_label fdlbl_high_80 = {
	{ "3.5\" floppy cyl 80 alt 0 hd 2 sec 18" },
	300, 				/* rotations per minute */
	80, 				/* # physical cylinders */
	0, 				/* alternates per cylinder */
	1, 				/* interleave factor */
	80, 				/* # of data cylinders */
	0, 				/* # of alternate cylinders */
	2, 				/* # of heads in this partition */
	18, 				/* # of 512 byte sectors per track */
	{
		{ 0, 79 * 2 * 18 }, 	/* part 0 - all but last cyl */
		{ 79, 1 * 2 * 18 }, 	/* part 1 - just the last cyl */
		{ 0, 80 * 2 * 18 }, 	/* part 2 - "the whole thing" */
		{ 0, 0 },
		{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
	}
};
static struct packed_label fdlbl_medium_80 = {
	{ "3.5\" floppy cyl 77 alt 0 hd 2 sec 8" },
	360, 				/* rotations per minute */
	77, 				/* # physical cylinders */
	0, 				/* alternates per cylinder */
	1, 				/* interleave factor */
	77, 				/* # of data cylinders */
	0, 				/* # of alternate cylinders */
	2, 				/* # of heads in this partition */
	8, 				/* # of 512 byte sectors per track */
	{
	{ 0, 76 * 2 * 8 * 2 }, 	/* part 0 - all but last cyl */
	{ 76, 1 * 2 * 8 * 2 }, 	/* part 1 - just the last cyl */
	{ 0, 77 * 2 * 8 * 2 }, 	/* part 2 - "the whole thing" */
	{ 0, 0 },
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
	}
};

static struct packed_label fdlbl_low_80 = {
	{ "3.5\" floppy cyl 80 alt 0 hd 2 sec 9" },
	300, 				/* rotations per minute */
	80, 				/* # physical cylinders */
	0, 				/* alternates per cylinder */
	1, 				/* interleave factor */
	80, 				/* # of data cylinders */
	0, 				/* # of alternate cylinders */
	2, 				/* # of heads in this partition */
	9, 				/* # of 512 byte sectors per track */
	{
		{ 0, 79 * 2 * 9 }, 	/* part 0 - all but last cyl */
		{ 79, 1 * 2 * 9 }, 	/* part 1 - just the last cyl */
		{ 0, 80 * 2 * 9 }, 	/* part 2 - "the whole thing" */
		{ 0, 0 },
		{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
	}
};

static struct fdcmdinfo {
	char *cmdname;		/* command name */
	u_char ncmdbytes;	/* number of bytes of command */
	u_char nrsltbytes;	/* number of bytes in result */
	u_char cmdtype;		/* characteristics */
} fdcmds[] = {
	"", 0, 0, 0, 			/* - */
	"", 0, 0, 0, 			/* - */
	"read_track", 9, 7, 1, 		/* 2 */
	"specify", 3, 0, 3, 		/* 3 */
	"sense_drv_status", 2, 1, 3, 	/* 4 */
	"write", 9, 7, 1, 		/* 5 */
	"read", 9, 7, 1, 		/* 6 */
	"recalibrate", 2, 0, 2, 		/* 7 */
	"sense_int_status", 1, 2, 3, 	/* 8 */
	"write_del", 9, 7, 1, 		/* 9 */
	"read_id", 2, 7, 2, 		/* A */
	"motor_on/off", 1, 0, 4, 	/* B */
	"read_del", 9, 7, 1, 		/* C */
	"format_track", 10, 7, 1, 	/* D */
	"dump_reg", 1, 10, 4, 		/* E */
	"seek", 3, 0, 2, 		/* F */
	"", 0, 0, 0, 			/* - */
	"", 0, 0, 0, 			/* - */
	"", 0, 0, 0, 			/* - */
	"configure", 4, 0, 4, 		/* 13 */
	/* relative seek */
};

static struct cb_ops fd_cb_ops = {
	fd_open, 		/* open */
	fd_close, 		/* close */
	fd_strategy, 		/* strategy */
	nodev, 			/* print */
	nodev, 			/* dump */
	fd_read, 		/* read */
	fd_write, 		/* write */
	fd_ioctl, 		/* ioctl */
	nodev, 			/* devmap */
	nodev, 			/* mmap */
	nodev, 			/* segmap */
	nochpoll, 		/* poll */
	fd_prop_op, 		/* cb_prop_op */
	0, 			/* streamtab  */
	D_NEW | D_MP		/* Driver compatibility flag */
};

static struct dev_ops	fd_ops = {
	DEVO_REV, 		/* devo_rev, */
	0, 			/* refcnt  */
	fd_info, 		/* info */
	fd_identify, 		/* identify */
	nulldev, 		/* probe */
	fd_attach, 		/* attach */
	fd_detach, 		/* detach */
	nodev, 			/* reset */
	&fd_cb_ops, 		/* driver operations */
	(struct bus_ops *)0	/* bus operations */
};

/*
 * loadable module support
 */

#include <sys/modctl.h>


extern struct mod_ops mod_driverops;
static struct modldrv modldrv = {
	&mod_driverops, 		/* Type of module. driver here */
	"Floppy Driver", 	/* Name of the module. */
	&fd_ops, 		/* Driver ops vector */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};
static int module_keepcnt = 1;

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
	int e;

	if ((e = mod_remove(&modlinkage)) != 0)
		return (e);

	/* ddi_soft_state_fini() */
	return (0);
}

static int
fd_identify(dev_info_t *devi)
{
	if (strcmp(ddi_get_name(devi), "fd") == 0 ||
		strcmp(ddi_get_name(devi), "SUNW,fdtwo") == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

/* ARGSUSED */
static int
fd_attach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{
	struct fdctlr *fdc;
	struct fdunit *un = (struct fdunit *) NULL;
	int status;
	int intr_set = 0;
	ddi_idevice_cookie_t idev_cookie;
	struct driver_minor_data *dmdp;
	ddi_iblock_cookie_t iblk_cookie;
	u_char *tap;
	u_char csr;

	FDERRPRINT(FDEP_L0, FDEM_ATTA, (C, "fd_attach\n"));

	fdc = (struct fdctlr *) kmem_zalloc(sizeof (*fdc), KM_SLEEP);
	fdc->c_dip = dip;
	if (ddi_map_regs(dip, 0, (caddr_t *)&fdc->c_reg, 0,
	    sizeof (union fdcreg))) {
		kmem_free((caddr_t) fdc, sizeof (*fdc));
		return (DDI_FAILURE);
	}

	/*
	 * See if we have (model property would help):
	 *
	 *	"fd"
	 *	No controller (SLC/ELC - device tree reports anyway)
	 *	Intel 82072 controller (sun4c)
	 * 	Intel 82077 controller (sun4c clone)
	 *
	 *	"SUNW,fdtwo"
	 *	Intel/NCR 82077 controller
	 *
	 * See if we have an 072 or 077.  If we have an 072 the
	 * DSR/MSR will be at location 0x2 since 0x2 maps (wraps) to 0x0.
	 * If we have an 077, the DOR will be at 0x2.
	 *
	 *		none	82072	82077
	 *	0	??	msr/dsr	statusa
	 *	1	??	fifo	statusb
	 *	2	??	msr/dsr	dor
	 *	3	??	fifo	tdr
	 *	4	??	msr/dsr	msr/dsr
	 */

	/*
	 * See which style of controller/support glue we have.
	 */
	if (strcmp(ddi_get_name(dip), "SUNW,fdtwo") == 0) {
		fdc->c_fdtype = FDCTYPE_82077|FDCTYPE_SUN4M;
		fdc->c_auxiova = fd_getauxiova();
		fdc->c_auxiodata = (u_char)(AUX_MBO4M|AUX_TC4M);
		fdc->c_auxiodata2 = (u_char)AUX_TC4M;
	} else if (strcmp(ddi_get_name(dip), "fd") == 0) {

		fdc->c_fdtype = 0;
		tap = (u_char *) fdc->c_reg;
		tap[2] = 0;
		drv_usecwait(100);
		if ((tap[2] & (RQM|CB)) == RQM) {
			fdc->c_fdtype = FDCTYPE_82072;
		} else {
			tap[2] = 0xaa;
			tap[0] = 0x55; /* ELC/SLC may hold 0xaa on bus */
			if (tap[2] == 0xaa) {
				tap[2] = 0x55;
				tap[0] = 0xaa; /* ditto */
				if (tap[2] == 0x55)
					fdc->c_fdtype = FDCTYPE_82077;
			}
		}

		if (fdc->c_fdtype == 0) {
			FDERRPRINT(FDEP_L0, FDEM_ATTA,
			    (C, "fdattach: no controller!\n"));
			ddi_unmap_regs(dip, 0, (caddr_t *) &fdc->c_reg,
			    (off_t) 0, (off_t) sizeof (*fdc));
			kmem_free((caddr_t) fdc, sizeof (*fdc));
			return (DDI_FAILURE);
		}
		fdc->c_fdtype |= FDCTYPE_SUN4C;
		fdc->c_auxiova = fd_getauxiova();
		fdc->c_auxiodata = (u_char)(AUX_MBO|AUX_TC);
		fdc->c_auxiodata2 = (u_char)AUX_TC;
		/* support for buggy 077 */
		if ((fdc->c_fdtype & FDCTYPE_CTRLMASK) == FDCTYPE_82077)
			fdc->c_fdtype |= FDCTYPE_TCBUG;
	}

	switch (fdc->c_fdtype & FDCTYPE_CTRLMASK) {
	case FDCTYPE_82072:

		FDERRPRINT(FDEP_L0, FDEM_ATTA, (C, "type is 82072\n"));
		/*
		 * Initialize addrs of key registers
		 */
		fdc->c_control =
		    (u_char *)&fdc->c_reg->fdc_82072_reg.fdc_control;
		fdc->c_fifo = (u_char *)&fdc->c_reg->fdc_82072_reg.fdc_fifo;
		fdc->c_dor = (u_char *) 0x0;
		fdc->c_dir = (u_char *) 0x0;
		break;

	case FDCTYPE_82077:
		FDERRPRINT(FDEP_L0, FDEM_ATTA, (C, "type is 82077\n"));
		/*
		 * Initialize addrs of key registers
		 */
		fdc->c_control =
		    (u_char *)&fdc->c_reg->fdc_82077_reg.fdc_control;
		fdc->c_fifo = (u_char *)&fdc->c_reg->fdc_82077_reg.fdc_fifo;
		fdc->c_dor = (u_char *)&fdc->c_reg->fdc_82077_reg.fdc_dor;
		fdc->c_dir = (u_char *)&fdc->c_reg->fdc_82077_reg.fdc_dir;


		FDERRPRINT(FDEP_L0, FDEM_ATTA,
		    (C, "fdattach: msr/dsr at 0x%x\n", fdc->c_control));

		/*
		 * The 82077 doesn't use the first configuration parameter
		 * so let's adjust that while we know we're an 82077.
		 */
		fdconf[0] = 0;
		break;
	}

	/*
	 * Try to register fast trap handler, if unable try standard
	 * interrupt handler, else bad
	 */
	if (ddi_add_fastintr(dip, 0, &fdc->c_block, 0, fd_fastintr) ==
		DDI_SUCCESS) {
		FDERRPRINT(FDEP_L0, FDEM_ATTA,
		    (C, "fdattach: fast intr\n"));
	} else if (ddi_add_intr(dip, 0, &fdc->c_block, 0,
		fd_intr, (caddr_t)0) == DDI_SUCCESS) {
		FDERRPRINT(FDEP_L0, FDEM_ATTA,
		    (C, "fdattach: standard intr\n"));
	} else {
		FDERRPRINT(FDEP_L0, FDEM_ATTA,
		    (C, "fdattach: can't add_intr\n"));
		goto bad;
	}

	intr_set = 1;
	status = ddi_add_softintr(dip, DDI_SOFTINT_LOW, &fdc->c_softid,
	    &iblk_cookie, &idev_cookie, fd_lointr, (caddr_t) fdc);

	if (status != DDI_SUCCESS) {
		goto bad;
	} else {
		fdc->c_softic = idev_cookie.idev_softint;
		intr_set = 2;
	}

	mutex_init(&fdc->c_hilock, "fdh", MUTEX_DRIVER, (void *) fdc->c_block);
	mutex_init(&fdc->c_lolock, "fdl", MUTEX_DRIVER, (void *) iblk_cookie);
	cv_init(&fdc->c_iocv, "fdio", CV_DRIVER, (void *) iblk_cookie);
	cv_init(&fdc->c_csbcv, "fdcsb", CV_DRIVER, (void *) iblk_cookie);
	cv_init(&fdc->c_motoncv, "fdmoton", CV_DRIVER, (void *) iblk_cookie);
	sema_init(&fdc->c_ocsem, 1, "fdoc", SEMA_DRIVER, (void *) iblk_cookie);

	fdc->c_intrstat = kstat_create("fd", 0, "fdc0", "controller",
		KSTAT_TYPE_INTR, 1, 0);
	if (fdc->c_intrstat) {
		fdc->c_hiintct = &KIOIP->intrs[KSTAT_INTR_HARD];
		kstat_install(fdc->c_intrstat);
	}

	/*
	 * set initial controller/drive/disk "characteristics/geometry"
	 */

	/*
	 * XXXX: Need to probe for more units on the controller than just one.
	 */
	un = fdc->c_un[0] = (struct fdunit *)
	    kmem_zalloc(sizeof (struct fdunit), KM_SLEEP);
	un->un_chars = (struct fd_char *)
	    kmem_alloc(sizeof (struct fd_char), KM_SLEEP);
	un->un_iostat = kstat_create("fd", 0, "fd0", "disk",
		KSTAT_TYPE_IO, 1, 0);
	if (un->un_iostat) {
		kstat_install(un->un_iostat);
	}
	un->un_curfdtype = 0;
	*un->un_chars = fdtypes[0];
	fdunpacklabel(&fdlbl_high_80, &un->un_label);
	/*
	 * We don't need to protect this.
	 */
	fdc->c_next = fdctlrs;
	fdctlrs = fdc;

	/*
	 * reset, specify and configure the controller
	 */
	mutex_enter(&fdc->c_lolock);
	switch (fdc->c_fdtype & FDCTYPE_GLUEMASK) {
	/* insure that the eject line is reset */
	case FDCTYPE_SUN4C:
		set_auxioreg(AUX_EJECT, 1);
#ifdef FD_TCBUG
		if ((fdc->c_fdtype & FDCTYPE_TCBUG) == 0)
#endif
		set_auxioreg(AUX_TC, 0);
		break;

	case FDCTYPE_SUN4M:
		Set_dor(fdc, ~(MOTEN|DRVSEL|RESET), 0);
		drv_usecwait(5);
		Set_dor(fdc, RESET|DRVSEL, 1);
		drv_usecwait(5);
		set_auxioreg(AUX_TC4M, 0);
		break;

	default:
		break;
	}
	fdgetcsb(fdc);
	fdreset(fdc);
	/* check for drive present */
	if (fdrecalseek(fdc, 0, -1, 0) != 0) {
		FDERRPRINT(FDEP_L2, FDEM_ATTA,
		    (C, "fd_attach: no drive?\n"));
		if (fdc->c_mtimeid)
			untimeout(fdc->c_mtimeid);
		mutex_exit(&fdc->c_lolock);
		kstat_delete(un->un_iostat);
		un->un_iostat = NULL;
		kstat_delete(fdc->c_intrstat);
		fdc->c_intrstat = NULL;
		cv_destroy(&fdc->c_iocv);
		cv_destroy(&fdc->c_csbcv);
		cv_destroy(&fdc->c_motoncv);
		sema_destroy(&fdc->c_ocsem);
		mutex_destroy(&fdc->c_hilock);
		mutex_destroy(&fdc->c_lolock);
		goto bad;
	}
	fdselect(fdc, 0, 0);	/* deselect drive zero (used in fdreset) */
	fdretcsb(fdc);
	mutex_exit(&fdc->c_lolock);

	for (dmdp = fd_minor; dmdp->name != NULL; dmdp++) {
		if (ddi_create_minor_node(dip, dmdp->name, dmdp->type,
		    dmdp->minor, DDI_NT_FD, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dip, NULL);
			goto bad;
		}
	}
	ddi_report_dev(dip);
	return (DDI_SUCCESS);
bad:
	if (fdc->c_reg) {
		ddi_unmap_regs(dip, 0, (caddr_t *)&fdc->c_reg, 0, 0);
	}
	if (un != (struct fdunit *)NULL) {
		if (un->un_chars)
			kmem_free(un->un_chars, sizeof (struct fd_char));
		kmem_free((caddr_t)un, sizeof (struct fdunit));
	}
	if (intr_set == 2) {
		ddi_remove_intr(dip, (u_int)0, fdc->c_block);
	}
	if (intr_set) {
		ddi_remove_softintr(fdc->c_softid);
	}
	kmem_free((caddr_t) fdc, sizeof (*fdc));
	return (DDI_FAILURE);
}

static int
fd_detach(dev_info_t *devi, ddi_detach_cmd_t cmd)
{
	int instance = ddi_get_instance(devi);
	struct fdctlr *fdc = fd_getctlr(instance);
	struct fdunit *un = fdc->c_un[0];
	struct driver_minor_data *dmdp;


	FDERRPRINT(FDEP_L0, FDEM_ATTA, (C, "fd_detach\n"));

	switch (cmd) {

	case DDI_DETACH:
		/*
		 * Restore the state of the device to what it was before
		 * we attached it.
		 */

		for (dmdp = fd_minor; dmdp->name != NULL; dmdp++)
			ddi_remove_minor_node(devi, NULL);
		/* reset controller? */

		if (fdc->c_mtimeid)
			untimeout(fdc->c_mtimeid);
		if (fdc->c_timeid)
			untimeout(fdc->c_timeid);

		kstat_delete(un->un_iostat);
		un->un_iostat = NULL;
		kstat_delete(fdc->c_intrstat);
		fdc->c_intrstat = NULL;
		cv_destroy(&fdc->c_iocv);
		cv_destroy(&fdc->c_csbcv);
		cv_destroy(&fdc->c_motoncv);
		sema_destroy(&fdc->c_ocsem);
		mutex_destroy(&fdc->c_hilock);
		mutex_destroy(&fdc->c_lolock);
		ddi_remove_intr(devi, (u_int)0, fdc->c_block);
		ddi_remove_softintr(fdc->c_softid);
		ddi_unmap_regs(devi, 0, (caddr_t *)&fdc->c_reg, 0, 0);
		kmem_free((caddr_t)un->un_chars, sizeof (struct fd_char));
		kmem_free((caddr_t)un, sizeof (struct fdunit));
		kmem_free((caddr_t) fdc, sizeof (*fdc));
		fdctlrs = fdc->c_next;
		return (DDI_SUCCESS);

	default:
		return (DDI_FAILURE);
	}
}

/* ARGSUSED */
static int
fd_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register struct fdctlr *fdc;
	register int error;

	switch (infocmd) {

	case DDI_INFO_DEVT2DEVINFO:
		if ((fdc = fd_getctlr((dev_t) arg)) == NULL) {
			error = DDI_FAILURE;
		} else {
			*result = (void *) fdc->c_dip;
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
 * property operation routine.	return the number of blocks for the partition
 * in question or forward the request to the propery facilities.
 */
static int
fd_prop_op(dev_t dev, dev_info_t *dip, ddi_prop_op_t prop_op, int flags,
    char *name, caddr_t valuep, int *lengthp)
{
	if (strcmp(name, "nblocks") == 0) {
		struct dk_map *lp;
		int nblocks, length, km_flags;
		caddr_t buffer;
		register struct fdunit *un;
		register struct fdctlr *fdc;

		fdc = fd_getctlr(dev);
		if (!fdc || !(un = fdc->c_un[FDUNIT(dev)]))
			return (DDI_PROP_NOT_FOUND);

		lp = &un->un_label.dkl_map[PARTITION(dev)];
		nblocks = (int)lp->dkl_nblk;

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
		 * Allocate buffer, if required.  Either way,
		 * set `buffer' variable.
		 */
		switch (prop_op)  {
		case PROP_LEN_AND_VAL_ALLOC:
			km_flags = KM_NOSLEEP;
			if (flags & DDI_PROP_CANSLEEP)
				km_flags = KM_SLEEP;
			buffer = (caddr_t) kmem_alloc(sizeof (int), km_flags);
			if (buffer == NULL)  {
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
	 * not mine, pass it on.
	 */
	return (ddi_prop_op(dev, dip, prop_op, flags, name, valuep, lengthp));
}

/* ARGSUSED3 */
static int
fd_open(dev_t *devp, int flag, int otyp, cred_t *cred_p)
{
	dev_t dev;
	int slave, part;
	struct fdctlr *fdc;
	struct fdunit *un;
	struct dk_map *dkm;
	u_char	pbit;
	int	err, part_is_open;

	dev = *devp;
	fdc = fd_getctlr(dev);
	slave = FDUNIT(dev);
	if ((fdc == (struct fdctlr *) 0) ||
	    (un = fdc->c_un[slave]) == (struct fdunit *) 0) {
		return (ENXIO);
	}

	/*
	 * Serialize opens/closes
	 */
	sema_p(&fdc->c_ocsem);

	/* check partition */
	part = PARTITION(dev);
	pbit = 1 << part;
	dkm = &un->un_label.dkl_map[part];
	if (dkm->dkl_nblk == 0) {
		sema_v(&fdc->c_ocsem);
		return (ENXIO);
	}

	FDERRPRINT(FDEP_L1, FDEM_OPEN,
	    (C, "fdopen: ctlr %d slave %d part %d\n",
	    ddi_get_instance(fdc->c_dip), slave, part));

	/*
	 * Insure that drive is present with a recalibrate on first open.
	 */
	mutex_enter (&fdc->c_lolock);
	if (fd_unit_is_open(un) == 0) {
		fdgetcsb(fdc);
		/*
		 * no check changed!
		 */
		err = fdrecalseek(fdc, slave, -1, 0);
		fdretcsb(fdc);
		if (err) {
			FDERRPRINT(FDEP_L2, FDEM_OPEN,
			    (C, "fd%d: drive not ready\n", UNIT(dev)));
			/* deselect drv on last close */
			fdselect(fdc, slave, 0);
			mutex_exit(&fdc->c_lolock);
			sema_v(&fdc->c_ocsem);
			return (ENXIO);
		}
	}

	/*
	 * Check for previous exclusive open, or trying to exclusive open
	 */
	if (otyp == OTYP_LYR) {
		part_is_open = (un->un_lyropen[part] != 0);
	} else {
		part_is_open = ((un->un_regopen[otyp] & (1<<part)) != 0);
	}
	if ((un->un_exclmask & pbit) || ((flag & FEXCL) && part_is_open)) {
		mutex_exit(&fdc->c_lolock);
		sema_v(&fdc->c_ocsem);
		FDERRPRINT(FDEP_L2, FDEM_OPEN, (C, "fd:just return\n"));
		return (EBUSY);
	}

	/* don't attempt access, just return successfully */
	if (flag & (FNDELAY | FNONBLOCK)) {
		FDERRPRINT(FDEP_L2, FDEM_OPEN,
		    (C, "fd: return busy..\n"));
		goto out;
	}

	fdc->c_csb.csb_unit = slave;
	FDERRPRINT(FDEP_L2, FDEM_OPEN, (C, "fd: calling fdgetlabel\n"));
	if (fdgetlabel(fdc, slave)) {
		/* didn't find label (couldn't read anything) */
		FDERRPRINT(FDEP_L3, FDEM_OPEN,
		    (C, "fd%d: drive not ready\n", UNIT(dev)));
		if (fd_unit_is_open(un) == 0) {
			/* deselect drv on last close */
			fdselect(fdc, slave, 0);
		}

		mutex_exit(&fdc->c_lolock);
		sema_v(&fdc->c_ocsem);
		return (EIO);
	}

	/*
	 * if opening for writing, check write protect on diskette
	 */
	if (flag & FWRITE) {
		fdgetcsb(fdc);
		err = fdsensedrv(fdc, slave) & WP_SR3;
		fdretcsb(fdc);
		if (err) {
			if (fd_unit_is_open(un) == 0)
				fdselect(fdc, slave, 0);
			mutex_exit(&fdc->c_lolock);
			sema_v(&fdc->c_ocsem);
			return (EROFS);
		}
	}

out:
	/*
	 * mark open as having succeeded
	 */
	if (flag & FEXCL) {
		un->un_exclmask |= pbit;
	}
	if (otyp == OTYP_LYR) {
		un->un_lyropen[part]++;
	} else {
		un->un_regopen[otyp] |= pbit;
	}
	mutex_exit(&fdc->c_lolock);
	sema_v(&fdc->c_ocsem);
	return (0);
}

/* ARGSUSED */
static int
fd_close(dev_t dev, int flag, int otyp, cred_t *cred_p)
{
	int slave, part_is_closed, part;
	register struct fdctlr *fdc;
	register struct fdunit *un;

	fdc = fd_getctlr(dev);
	if (!fdc || !(un = fdc->c_un[(slave = FDUNIT(dev))]))
		return (ENXIO);
	FDERRPRINT(FDEP_L1, FDEM_CLOS, (C, "fd_close\n"));
	part = PARTITION(dev);

	sema_p(&fdc->c_ocsem);
	mutex_enter(&fdc->c_lolock);

	if (otyp == OTYP_LYR) {
		un->un_lyropen[part]--;
		part_is_closed = (un->un_lyropen[part] == 0);
	} else {
		un->un_regopen[otyp] &= ~(1<<part);
		part_is_closed = 1;
	}
	if (part_is_closed)
		un->un_exclmask &= ~(1<<part);

	if (fd_unit_is_open(un) == 0) {
		/* deselect drive on last close */
		fdselect(fdc, slave, 0);
		un->un_flags &= ~FDUNIT_CHANGED;
	}
	mutex_exit(&fdc->c_lolock);
	sema_v(&fdc->c_ocsem);

	return (0);
}

/*
 * fd_strategy
 *	checks operation, hangs buf struct off fdctlr, calls fdstart
 *	if not already busy.  Note that if we call start, then the operation
 *	will already be done on return (start sleeps).
 */
static int
fd_strategy(register struct buf *bp)
{
	register struct fdctlr *fdc;
	register struct fdunit *un;
	u_int	phys_blkno;
	struct dk_map *dkm;


	FDERRPRINT(FDEP_L1, FDEM_STRA,
	    (C, "fd_strategy: bp = 0x%x, dev = 0x%x\n",
	    (int) bp, (int) bp->b_edev));
	FDERRPRINT(FDEP_L1, FDEM_STRA,
	    (C, "b_blkno=%x b_flags=%x b_count=%x\n",
	    bp->b_blkno, bp->b_flags, bp->b_bcount));
	fdc = fd_getctlr(bp->b_edev);
	un = fdc->c_un[FDUNIT(bp->b_edev)];
	dkm = &un->un_label.dkl_map[PARTITION(bp->b_edev)];

	if (un->un_chars->fdc_medium) {
		phys_blkno = (u_int) bp->b_blkno >> 1;
		if (bp->b_blkno & 1) {
			FDERRPRINT(FDEP_L3, FDEM_STRA,
			    (C, "b_blkno=0x%x not % 1k\n", bp->b_blkno));
			bp->b_error = EINVAL;
			goto bad;
		}
	} else {
		phys_blkno = (u_int) bp->b_blkno;
	}


	if ((phys_blkno > dkm->dkl_nblk)) {
		FDERRPRINT(FDEP_L3, FDEM_STRA,
		    (C, "fd%d: block %d is past the end! (nblk=%d)\n",
		    UNIT(bp->b_edev), bp->b_blkno, dkm->dkl_nblk));
		bp->b_error = ENOSPC;
		goto bad;
	}

	/* if at end of file, skip out now */
	if (phys_blkno == dkm->dkl_nblk) {
		if ((bp->b_flags & B_READ) == 0) {
			/* a write needs to get an error! */
			bp->b_error = ENOSPC;
			goto bad;
		}
		bp->b_resid = bp->b_bcount;
		biodone(bp);
		return (0);
	}

	/* if operation not a multiple of sector size, is error! */
	if (bp->b_bcount % un->un_chars->fdc_sec_size)	{
		FDERRPRINT(FDEP_L3, FDEM_STRA,
		    (C, "fd%d: b_bcount 0x%x not % 0x%x\n",
		    UNIT(bp->b_edev), bp->b_bcount,
		    un->un_chars->fdc_sec_size));
		FDERRPRINT(FDEP_L3, FDEM_STRA,
		    (C, "	b_blkno=0x%x b_flags=0x%x\n",
		    bp->b_blkno, bp->b_flags));
		bp->b_error = EINVAL;
		goto bad;
	}

	/*
	 * Put the buf request in the controller's queue, FIFO.
	 */
	bp->av_forw = 0;
	mutex_enter(&fdc->c_lolock);
	if (un->un_iostat) {
		kstat_waitq_enter(KIOSP);
	}
	if (fdc->c_actf)
		fdc->c_actl->av_forw = bp;
	else
		fdc->c_actf = bp;
	fdc->c_actl = bp;
	if (!(fdc->c_flags & FDCFLG_BUSY))
		fdstart(fdc);
	mutex_exit(&fdc->c_lolock);
	return (0);
bad:
	bp->b_resid = bp->b_bcount;
	bp->b_flags |= B_ERROR;
	biodone(bp);
	return (0);
}

/* ARGSUSED2 */
static int
fd_read(dev_t dev, struct uio *uio, cred_t *cred_p)
{
	FDERRPRINT(FDEP_L1, FDEM_RDWR, (C, "fd_read\n"));
	return (physio(fd_strategy, NULL, dev, B_READ, minphys, uio));
}

/* ARGSUSED2 */
static int
fd_write(dev_t dev, struct uio *uio, cred_t *cred_p)
{
	FDERRPRINT(FDEP_L1, FDEM_RDWR, (C, "fd_write\n"));
	return (physio(fd_strategy, NULL, dev, B_WRITE, minphys, uio));
}

static void
fdmotoff(caddr_t arg)
{
	register struct fdctlr *fdc = (struct fdctlr *)arg;

	mutex_enter(&fdc->c_lolock);
	FDERRPRINT(FDEP_L1, FDEM_MOFF, (C, "fdmotoff\n"));

	fdc->c_mtimeid = 0;
	if (!(Msr(fdc) & CB) && (Dor(fdc) & MOTEN))
		Set_dor(fdc, MOTEN, 0);
	mutex_exit(&fdc->c_lolock);
}

/* ARGSUSED */
static int
fd_ioctl(dev_t dev, int cmd, int arg, int mode, cred_t *cred_p, int *rval_p)
{
	union {
		struct dk_cinfo dki;
		struct dk_geom dkg;
		struct dk_allmap dka;
		struct fd_char fdchar;
		struct fd_drive drvchar;
		int	temp;
	} cpy;

	struct vtoc	vtoc;
	register struct fdunit *un;
	register struct fdctlr *fdc;
	int unit, slave;
	int err = 0;
	u_int	sec_size;

	FDERRPRINT(FDEP_L1, FDEM_IOCT,
	    (C, "fd_ioctl: cmd 0x%x, arg 0x%x\n", cmd, arg));

	unit = UNIT(dev);
	if (unit != 0) {
		return (ENXIO);
	}

	fdc = fd_getctlr(dev);
	slave = FDUNIT(dev);
	un = fdc->c_un[slave];
	sec_size = un->un_chars->fdc_sec_size;
	bzero ((caddr_t) &cpy, sizeof (cpy));

	switch (cmd) {
	case DKIOCINFO:
/* XXXX */	cpy.dki.dki_addr = 0;
		cpy.dki.dki_unit = FDCTLR(dev);
		cpy.dki.dki_ctype = -1;
		if ((fdc->c_fdtype & FDCTYPE_CTRLMASK) == FDCTYPE_82072)
			cpy.dki.dki_ctype = DKC_INTEL82072;
		if ((fdc->c_fdtype & FDCTYPE_CTRLMASK) == FDCTYPE_82077)
			cpy.dki.dki_ctype = DKC_INTEL82077;
		cpy.dki.dki_flags = DKI_FMTTRK;
		cpy.dki.dki_partition = PARTITION(dev);
		cpy.dki.dki_maxtransfer = maxphys / DEV_BSIZE;
		if (copyout((caddr_t)&cpy.dki, (caddr_t)arg, sizeof (cpy.dki)))
			err = EFAULT;
		break;
	case DKIOCGGEOM:
		cpy.dkg.dkg_ncyl = un->un_chars->fdc_ncyl;
		cpy.dkg.dkg_nhead = un->un_chars->fdc_nhead;
		cpy.dkg.dkg_nsect = un->un_chars->fdc_secptrack;
		cpy.dkg.dkg_intrlv = un->un_label.dkl_intrlv;
		cpy.dkg.dkg_rpm = un->un_label.dkl_rpm;
		cpy.dkg.dkg_pcyl = un->un_chars->fdc_ncyl;
		cpy.dkg.dkg_read_reinstruct =
		    (int)(cpy.dkg.dkg_nsect * cpy.dkg.dkg_rpm * 4) / 60000;
		cpy.dkg.dkg_write_reinstruct = cpy.dkg.dkg_read_reinstruct;
		if (copyout((caddr_t)&cpy.dkg, (caddr_t)arg, sizeof (cpy.dkg)))
			err = EFAULT;
		break;
	case DKIOCSGEOM:
		FDERRPRINT(FDEP_L3, FDEM_IOCT,
		    (C, "fd_ioctl: DKIOCSGEOM not supported\n"));
		err = ENOTTY;
		break;

	/*
	 * return the map of all logical partitions
	 */
	case DKIOCGAPART:
		if (copyout((caddr_t)&un->un_label.dkl_map,
		    (caddr_t)arg, sizeof (struct dk_allmap)))
			err = EFAULT;
		break;

	/*
	 * Set the map of all logical partitions
	 */
	case DKIOCSAPART:
		if (copyin((caddr_t)arg, (caddr_t) &cpy.dka, sizeof (cpy.dka)))
			err = EFAULT;
		else {
			mutex_enter(&fdc->c_lolock);
			for (unit = 0; unit < NDKMAP; unit++)
				un->un_label.dkl_map[unit] =
				    cpy.dka.dka_map[unit];
			mutex_exit(&fdc->c_lolock);
		}
		break;

	case DKIOCGVTOC:
		mutex_enter (&fdc->c_lolock);
		fd_build_user_vtoc(un, &vtoc);
		mutex_exit (&fdc->c_lolock);
		if (copyout((caddr_t) &vtoc, (caddr_t) arg, sizeof (vtoc)))
			err = EFAULT;
		break;

	case DKIOCSVTOC:
		if (!(un->un_flags & FDUNIT_LABELOK)) {
			err = EINVAL;
			break;
		}
		if (copyin((caddr_t) arg, (caddr_t) &vtoc, sizeof (vtoc))) {
			err = EFAULT;
			break;
		}
		mutex_enter (&fdc->c_lolock);
		if ((err = fd_build_label_vtoc(un, &vtoc)) != 0)
			break;
		err = fdrw(fdc, slave, FDWRITE, 0, 0, 1,
		    (caddr_t)&un->un_label, sizeof (struct dk_label));
		mutex_exit (&fdc->c_lolock);
		break;

	case FDIOGCHAR:
		if (copyout((caddr_t)un->un_chars, (caddr_t)arg,
		    sizeof (struct fd_char)))
			err = EFAULT;
		break;

	case FDIOSCHAR:
		if (copyin((caddr_t)arg, (caddr_t)&cpy.fdchar,
		    sizeof (struct fd_char))) {
			err = EFAULT;
			break;
		}

		switch (cpy.fdchar.fdc_transfer_rate) {
		case 500:
		case 300:
		case 250:
			mutex_enter(&fdc->c_lolock);
			*(un->un_chars) = cpy.fdchar;
			un->un_curfdtype = -1;
			mutex_exit(&fdc->c_lolock);
			break;

		default:
			FDERRPRINT(FDEP_L3, FDEM_IOCT,
			(C, "fd_ioctl: FDIOSCHAR odd transfer rate %d\n",
			    cpy.fdchar.fdc_transfer_rate));
			err = EINVAL;
			break;
		}
		break;

	case FDEJECT:  /* eject disk */
	case DKIOCEJECT:
		fdselect(fdc, slave, 1);
		fdeject(fdc, slave);
		break;

	case FDGETCHANGE: /* disk changed */

		if (copyin((caddr_t)arg, (caddr_t)&cpy.temp, sizeof (int))) {
			err = EFAULT;
			break;
		}

		mutex_enter(&fdc->c_lolock);
		if (un->un_flags & FDUNIT_CHANGED)
			cpy.temp |= FDGC_HISTORY;
		else
			cpy.temp &= ~FDGC_HISTORY;
		un->un_flags &= ~FDUNIT_CHANGED;

		if (fdsense_chng(fdc, slave)) {
			/* check disk only if changed */
			if (fdcheckdisk(fdc, slave)) {
				cpy.temp |= FDGC_CURRENT;
			} else {
				cpy.temp &= ~FDGC_CURRENT;
			}
		} else {
			cpy.temp &= ~FDGC_CURRENT;
		}
		mutex_exit(&fdc->c_lolock);
		if (copyout((caddr_t)&cpy.temp, (caddr_t)arg, sizeof (int)))
			err = EFAULT;
		break;

	case FDGETDRIVECHAR:

		if (copyin((caddr_t)arg, (caddr_t)&cpy.drvchar,
		    sizeof (struct fd_drive))) {
			err = EFAULT;
			break;
		}

		cpy.drvchar.fdd_ejectable = -1; /* we do support autoeject! */
		cpy.drvchar.fdd_maxsearch = nfdtypes; /* 3 - hi m lo density */
		/* the rest of the fd_drive struct is meaningless to us */

		if (copyout((caddr_t)&cpy.drvchar, (caddr_t)arg,
		    sizeof (struct fd_drive)))
			err = EFAULT;
		break;

	case FDSETDRIVECHAR:
		FDERRPRINT(FDEP_L3, FDEM_IOCT,
		    (C, "fd_ioctl: FDSETDRIVECHAR not supportedn\n"));
		err = ENOTTY;
		break;

	case FDIOCMD:
	{
		struct fd_cmd fc;
		register int cyl, hd, spc, spt;

		if (copyin((caddr_t)arg, (caddr_t)&fc, sizeof (fc))) {
			err = EFAULT;
			break;
		}

		if (fc.fdc_cmd == FDCMD_READ || fc.fdc_cmd == FDCMD_WRITE) {
			auto struct iovec aiov;
			auto struct uio auio;
			register struct uio *uio = &auio;

			spc = (fc.fdc_cmd == FDCMD_READ)? B_READ: B_WRITE;

			bzero((caddr_t) &auio, sizeof (struct uio));
			bzero((caddr_t) &aiov, sizeof (struct iovec));
			aiov.iov_base = fc.fdc_bufaddr;
			aiov.iov_len = (u_int)fc.fdc_secnt * sec_size;
			uio->uio_iov = &aiov;

			uio->uio_iovcnt = 1;
			uio->uio_resid = aiov.iov_len;
			uio->uio_segflg = UIO_USERSPACE;
			FDERRPRINT(FDEP_L2, FDEM_IOCT,
			    (C, "fd_ioctl: call physio\n"));
			err = physio(fd_strategy, (struct buf *) 0, dev,
			    spc, minphys, uio);
			break;
		} else if (fc.fdc_cmd != FDCMD_FORMAT_TRACK) {
			FDERRPRINT(FDEP_L3, FDEM_IOCT,
			    (C, "fd_ioctl: FDIOCSCMD not yet done\n"));
			err = EINVAL;
			break;
		}

		spt = un->un_chars->fdc_secptrack;	/* sec/trk */
		spc = un->un_chars->fdc_nhead * spt;	/* sec/cyl */
		cyl = fc.fdc_blkno / spc;
		hd = (fc.fdc_blkno % spc) / spt;

		mutex_enter(&fdc->c_lolock);
		if (fdformat(fdc, slave, cyl, hd))
			err = EIO;
		mutex_exit(&fdc->c_lolock);
		break;
	}

	case FDRAW:
		err = fdrawioctl(fdc, slave, (caddr_t) arg);
		break;
#ifdef FD_DEBUG
	case IOCTL_DEBUG:
		fderrlevel--;
		if (fderrlevel < 0)
			fderrlevel = 3;
		cmn_err(C, "fdioctl: CHANGING debug to %d", fderrlevel);
		return (0);
#endif FD_DEBUG
	default:
		FDERRPRINT(FDEP_L2, FDEM_IOCT,
		    (C, "fd_ioctl: invalid ioctl 0x%x\n", cmd));
		err = ENOTTY;
		break;
	}

	return (err);
}

/*
 * fdrawioctl
 */

static int
fdrawioctl(struct fdctlr *fdc, int slave, caddr_t arg)
{
	struct fd_raw fdr;
	struct fdcsb *csb;
	int i, err, flag;
	caddr_t fa;
	u_int	fc;
	register struct fdunit *un;

	FDERRPRINT(FDEP_L1, FDEM_RAWI,
	    (C, "fdrawioctl: cmd[0]=0x%x\n", fdr.fdr_cmd[0]));
	/*
	 * check if medium density is asked but not supported
	 */
	un = fdc->c_un[slave];
	if (un->un_chars->fdc_medium &&
	    (fdc->c_fdtype & FDCTYPE_CTRLMASK) == FDCTYPE_82072) {
		cmn_err(C, "fdrawioctl: Medium density not supported\n");
		return (ENXIO);
	}
	flag = B_READ;
	err = 0;
	fa = (caddr_t) 0;
	fc = (u_int) 0;

	if (copyin((caddr_t)arg, (caddr_t)&fdr, sizeof (fdr))) {
		return (EFAULT);
	}
	mutex_enter(&fdc->c_lolock);
	fdgetcsb(fdc);
	csb = &fdc->c_csb;
	csb->csb_unit = (u_char) slave;

	/* copy cmd bytes into csb */
	for (i = 0; i <= fdr.fdr_cnum; i++)
		csb->csb_cmds[i] = fdr.fdr_cmd[i];
	csb->csb_ncmds = (u_char) fdr.fdr_cnum;

	csb->csb_maxretry = 0;	/* let the application deal with errors */
	csb->csb_retrys = 0;

	switch (fdr.fdr_cmd[0] & 0x0f) {

	case FDRAW_SPECIFY:
		csb->csb_opflags = CSB_OFNORESULTS;
		csb->csb_nrslts = 0;
		break;

	case FDRAW_SENSE_DRV:
		csb->csb_opflags = CSB_OFIMMEDIATE;
		csb->csb_nrslts = 1;
		break;

	case FDRAW_REZERO:
	case FDRAW_SEEK:
		csb->csb_opflags = CSB_OFSEEKOPS + CSB_OFTIMEIT;
		csb->csb_nrslts = 2;
		break;

	case FDRAW_FORMAT:
		csb->csb_opflags = CSB_OFXFEROPS + CSB_OFTIMEIT;
		csb->csb_nrslts = NRBRW;
		flag = B_WRITE;

		fc = (u_int)(fdr.fdr_nbytes + 16);
		fa = kmem_zalloc(fc, KM_SLEEP);
		if (copyin(fdr.fdr_addr, fa, (u_int)fdr.fdr_nbytes)) {
			fdretcsb(fdc);
			mutex_exit(&fdc->c_lolock);
			kmem_free(fa, fc);
			return (EFAULT);
		}
		break;

	case FDRAW_WRCMD:
	case FDRAW_WRITEDEL:
		flag = B_WRITE;
		/* FALLTHROUGH */
	case FDRAW_RDCMD:
	case FDRAW_READDEL:
	case FDRAW_READTRACK:
		csb->csb_opflags = CSB_OFXFEROPS + CSB_OFTIMEIT;
		csb->csb_nrslts = NRBRW;
		break;

#ifdef notdef
	case FDRAW_READID:
		break;
	case FDRAW_SENSE_INT:
		break;
#endif
	default:
		fdretcsb(fdc);
		mutex_exit(&fdc->c_lolock);
		return (EINVAL);
	}

	if ((csb->csb_opflags & CSB_OFXFEROPS) && (fdr.fdr_nbytes == 0)) {
		fdretcsb(fdc);
		mutex_exit(&fdc->c_lolock);
		return (EINVAL);
	}
	csb->csb_opflags |= CSB_OFRAWIOCTL;

	if ((fdr.fdr_cmd[0] & 0x0f) != FDRAW_FORMAT) {
		if ((fc = (u_int) fdr.fdr_nbytes) > 0) {
			/*
			 * In SunOS 4.X, we used to as_fault things in.
			 * We really cannot do this in 5.0/SVr4. Unless
			 * someone really believes that speed is of the
			 * essence here, it is just much simpler to do
			 * this in kernel space and use copyin/copyout.
			 */
			fa = kmem_alloc((size_t) fc, KM_SLEEP);
			if (flag == B_WRITE) {
				if (copyin(fdr.fdr_addr, fa, fc)) {
					kmem_free(fa, fc);
					fdretcsb(fdc);
					mutex_exit(&fdc->c_lolock);
					return (EFAULT);
				}
			}
			csb->csb_addr = fa;
			csb->csb_len = fc;
		} else {
			csb->csb_addr = 0;
			csb->csb_len = 0;
		}
	} else {
		csb->csb_addr = fa;
		csb->csb_len = fc;
	}

	FDERRPRINT(FDEP_L1, FDEM_RAWI,
	    (C, "cmd: %x %x %x %x %x %x %x %x %x %x\n", csb->csb_cmds[0],
	    csb->csb_cmds[1], csb->csb_cmds[2], csb->csb_cmds[3],
	    csb->csb_cmds[4], csb->csb_cmds[5], csb->csb_cmds[6],
	    csb->csb_cmds[7], csb->csb_cmds[8], csb->csb_cmds[9]));
	FDERRPRINT(FDEP_L1, FDEM_RAWI,
	    (C, "nbytes: %x, opflags: %x, addr: %x, len: %x\n",
	    csb->csb_ncmds, csb->csb_opflags, (int) csb->csb_addr,
	    csb->csb_len));

	/*
	 * Note that we ignore any error return s from fdexec.
	 * This is the way the driver has been, and it may be
	 * that the raw ioctl senders simply don't want to
	 * see any errors return ed in this fashion.
	 */

	if ((csb->csb_opflags & CSB_OFNORESULTS) ||
	    (csb->csb_opflags & CSB_OFIMMEDIATE)) {
		(void) fdexec(fdc, 0); /* don't sleep, don't check change */
	} else {
		(void) fdexec(fdc, FDXC_SLEEP | FDXC_CHECKCHG);
	}

	FDERRPRINT(FDEP_L1, FDEM_RAWI,
	    (C, "rslt: %x %x %x %x %x %x %x %x %x %x\n", csb->csb_rslt[0],
	    csb->csb_rslt[1], csb->csb_rslt[2], csb->csb_rslt[3],
	    csb->csb_rslt[4], csb->csb_rslt[5], csb->csb_rslt[6],
	    csb->csb_rslt[7], csb->csb_rslt[8], csb->csb_rslt[9]));

	if ((fdr.fdr_cmd[0] & 0x0f) != FDRAW_FORMAT && fc &&
	    flag == B_READ && err == 0) {
		if (copyout(fa, fdr.fdr_addr, fc)) {
			err = EFAULT;
		}
	}

	/* copy cmd results into fdr */
	for (i = 0; (int)i <= (int)csb->csb_nrslts; i++)
		fdr.fdr_result[i] = csb->csb_rslt[i];
	fdr.fdr_nbytes = fdc->c_csb.csb_rlen; /* return resid */

	fdretcsb(fdc);
	mutex_exit(&fdc->c_lolock);
	if (fc) {
		kmem_free(fa, fc);
	}
	return (0);
}

/*
 * fdformat
 *	format a track - builds a table of sector data values with 16 bytes
 * (sizeof fdc's fifo) of dummy on end.	 This is so than when fdc->c_len
 * goes to 0 and fd_intr sends a TC that all the real formatting will
 * have already been done.
 */
static int
fdformat(struct fdctlr *fdc, int slave, int cyl, int hd)
{
	register struct fdcsb *csb;
	register struct fdunit *un;
	register struct fd_char *ch;
	int	cmdresult;
	u_char	*fmthdrs;
	register u_char *fd;
	int	i;

	FDERRPRINT(FDEP_L1, FDEM_FORM,
	    (C, "fdformat cyl %d, hd %d\n", cyl, hd));
	fdgetcsb(fdc);

	csb = &fdc->c_csb;
	un = fdc->c_un[slave];
	ch = un->un_chars;

	/* setup common things in csb */
	csb->csb_unit = (u_char) slave;

	/*
	 * Stupid controller needs to do a seek before
	 * each format to get to right cylinder.
	 */
	if (fdrecalseek(fdc, slave, cyl, FDXC_CHECKCHG)) {
		fdretcsb(fdc);
		return (EIO);
	}

	/*
	 * now do the format itself
	 */
	csb->csb_nrslts = NRBRW;
	csb->csb_opflags = CSB_OFXFEROPS | CSB_OFTIMEIT;

	csb->csb_cmds[0] = FDRAW_FORMAT;
	/* always or in MFM bit */
	csb->csb_cmds[0] |= MFM;
	csb->csb_cmds[1] = (hd << 2) | (slave & 0x03);
	csb->csb_cmds[2] = ch->fdc_medium ? 3 : 2;
	csb->csb_cmds[3] = ch->fdc_secptrack;
	csb->csb_cmds[4] = GPLF;
	csb->csb_cmds[5] = FDATA;
	csb->csb_ncmds = 6;
	csb->csb_maxretry = rwretry;
	csb->csb_retrys = 0;

	/*
	 * just kmem zalloc space for formattrk cmd
	 */
	/*
	 * NOTE: have to add size of fifo also - for dummy format action
	 */
	fd = fmthdrs = (u_char *)
	    kmem_zalloc(((u_int)4 * ch->fdc_secptrack) + 16, KM_SLEEP);

	csb->csb_addr = (caddr_t)fd;
	csb->csb_len = (4 * ch->fdc_secptrack) + 16;

	for (i = 1; i <= ch->fdc_secptrack; i++) {
		*fd++ = (u_char) cyl;		/* cylinder */
		*fd++ = (u_char) hd;		/* head */
		*fd++ = (u_char) i;	/* sector number */
		*fd++ = ch->fdc_medium ? 3 : 2; /* sec_size code */
	}

	if ((cmdresult = fdexec(fdc, FDXC_SLEEP | FDXC_CHECKCHG)) == 0) {
		if (csb->csb_cmdstat)
			cmdresult = EIO;	/* XXX TBD NYD for now */
	}
	fdretcsb(fdc);

	kmem_free((caddr_t)fmthdrs, ((u_int)4 * ch->fdc_secptrack) + 16);
	return (cmdresult);
}

/*
 * fdstart
 *	called from fd_strategy() or from fdXXXX() to setup and
 *	start operations of read or write only (using buf structs).
 *	Because the chip doesn't handle crossing cylinder boundaries on
 *	the fly, this takes care of those boundary conditions.	Note that
 *	it sleeps until the operation is done *within fdstart* - so that
 *	when fdstart return s, the operation is already done.
 */
static void
fdstart(register struct fdctlr *fdc)
{
	register struct buf *bp;
	register struct fdcsb *csb;
	register struct fdunit *un;
	register struct fd_char *ch;
	struct dk_map *dkm;
	u_int	i;
	u_int	secpcyl;	/* number of sectors per cylinder */
	u_int	bincyl;		/* (the number of the desired) block in cyl. */
	u_int	slave, part;
	u_int	cyl, head, sect;
	u_int	blk, len, tlen;
	caddr_t addr;
	u_int	phys_blkno;

loop:
	/*
	 * if no buf on queue, just bailout
	 */
	bp = fdc->c_actf;
	if (bp == (struct buf *) 0)
		return;

	slave = FDUNIT(bp->b_edev);	/* floppy unit number */
	un = fdc->c_un[slave];

	if (un->un_chars->fdc_medium) {
		phys_blkno = bp->b_blkno >> 1;
	} else {
		phys_blkno = bp->b_blkno;
	}

	if (un->un_iostat) {
		kstat_waitq_to_runq(KIOSP);
	}

	fdc->c_actf = bp->av_forw;
	fdc->c_current = bp;

	bp->b_flags &= ~B_ERROR;
	bp->b_error = 0;
	bp->b_resid = bp->b_bcount;	/* init resid */

	FDERRPRINT(FDEP_L1, FDEM_STRT,
	    (C, "fdstart: bp=0x%x blkno=0x%x bcount=0x%x\n",
	    (int) bp, (int) bp->b_blkno, bp->b_bcount));

	fdgetcsb(fdc);	/* get csb (maybe wait for it) */
	csb = &fdc->c_csb;
	ch = un->un_chars;
	part = PARTITION(bp->b_edev);
	dkm = &un->un_label.dkl_map[part];
	bp_mapin(bp);		/* map in buffers */

	/*
	 * now fill in the fdcsb to send to controller
	 */
	csb->csb_unit = slave;		/* floppy unit number */

	/* fill in cmd parameters that won't change */
	if (bp->b_flags & B_READ) {
#ifdef FD_TCBUG
		if (fdc->c_fdtype & FDCTYPE_TCBUG)
			csb->csb_cmds[0] = SK + FDRAW_RDCMD;
		else
#endif
			csb->csb_cmds[0] = MT + SK + FDRAW_RDCMD;
	} else {
#ifdef FD_TCBUG
		if (fdc->c_fdtype & FDCTYPE_TCBUG)
			csb->csb_cmds[0] = FDRAW_WRCMD;
		else
#endif
			csb->csb_cmds[0] = MT + FDRAW_WRCMD;
	}
	csb->csb_cmds[0] |= MFM;	/* always or in MFM bit */
	csb->csb_cmds[5] = ch->fdc_medium ? 3 : 2; /* sector size code */
	csb->csb_cmds[6] = ch->fdc_secptrack;	/* EOT - # of sectors/trk */
	csb->csb_cmds[7] = GPLN;		/* GPL - gap 3 size code */
	csb->csb_cmds[8] = SSSDTL;		/* DTL - be 0xFF if N != 0 */

	csb->csb_ncmds = NCBRW;		/* how many command bytes */
	csb->csb_nrslts = NRBRW;	/* number of result bytes */

	/*
	 * opflags for interrupt handler, et.al.
	 */
	csb->csb_opflags = CSB_OFXFEROPS | CSB_OFTIMEIT;

	blk = phys_blkno;	/* starting block */
	i = (dkm->dkl_cylno * ch->fdc_secptrack * ch->fdc_nhead);
	blk += i;		/* starting blk adjusted for the partition */
	i += dkm->dkl_nblk;	/* end of the partition */

	/*
	 * If off the end, limit to actual amount that can be transferred.
	 */

	/*
	 * XXX: Should this shift be by the floppy's sector size
	 * XXX: rather than the system's sector size?
	 */
	if ((blk + (bp->b_bcount / ch->fdc_sec_size)) > i)
		len = (i - blk) * ch->fdc_sec_size; /* to end of partition */
	else
		len = bp->b_bcount;
	addr = bp->b_un.b_addr;			/* data buffer address */

	/*
	 * now we have the real start blk,
	 * addr and len for xfer op
	 * sectors per cylinder
	 */
	secpcyl = ch->fdc_nhead * ch->fdc_secptrack;

	while (len != 0) {

		cyl = blk / secpcyl;
		bincyl = blk % secpcyl;
		head = bincyl / ch->fdc_secptrack;
		sect = (bincyl % ch->fdc_secptrack) + 1;
		/*
		 * If the desired block and length will go beyond the cylinder
		 * end, limit it to the cylinder end.
		 */
		/*
		 * XXX: Should this shift be by the floppy's sector size
		 * XXX: rather than the system's sector size?
		 */
#ifdef FD_TCBUG
		if (fdc->c_fdtype & FDCTYPE_TCBUG) {
			/*
			 * kludge for end-of-cylinder error.
			 */
			tlen = len;
			if (len > ((ch->fdc_secptrack - sect + 1) *
			    ch->fdc_sec_size))
				tlen = (ch->fdc_secptrack - sect + 1)
				    * ch->fdc_sec_size;
		} else {
#endif
			if (len > ((secpcyl - bincyl) * ch->fdc_sec_size))
				tlen = (secpcyl - bincyl) * ch->fdc_sec_size;
			else
				tlen = len;
#ifdef FD_TCBUG
		}
#endif
		FDERRPRINT(FDEP_L1, FDEM_STRT,
		    (C, "	  blk 0x%x, addr 0x%x, len 0x%x\n",
		    blk, (int) addr, len));
		FDERRPRINT(FDEP_L1, FDEM_STRT,
		    (C, "cyl:%x, head:%x, sec:%x\n", cyl, head, sect));
		FDERRPRINT(FDEP_L1, FDEM_STRT,
		    (C, "	  resid 0x%x, tlen %d\n", bp->b_resid, tlen));

		csb->csb_cmds[1] = (head << 2) | slave;
		csb->csb_cmds[2] = cyl;		/* C - cylinder address */
		csb->csb_cmds[3] = head;	/* H - head number */
		csb->csb_cmds[4] = sect;	/* R - sector number */
#ifdef FD_TCBUG
		if (fdc->c_fdtype & FDCTYPE_TCBUG)
			/*
			 * kludge for end-of-cylinder error.
			 */
			csb->csb_cmds[6] = sect + (tlen / ch->fdc_sec_size) - 1;
#endif

		csb->csb_len = tlen;
		csb->csb_addr = addr;
		csb->csb_maxretry = rwretry;	/* retry this many times max */
		csb->csb_retrys = 0;

		/*
		 * (try to) do the operation - failure return s an errno
		 */
		bp->b_error = fdexec(fdc, FDXC_SLEEP|FDXC_CHECKCHG);
		if (bp->b_error != 0) {
			/*
			 * yetch! - fdexec said not so good operation!
			 */
			FDERRPRINT(FDEP_L1, FDEM_STRT,
			    (C, "fdstart: bad exec of bp: 0x%x, err %d\n",
			    (int) bp, bp->b_error));
			bp->b_flags |= B_ERROR;
			break;
		}

		/*
		 * XXX what if csb->csb_rlen != 0 ?????
		 */
		blk += tlen / ch->fdc_sec_size;
		len -= tlen;
		addr += tlen;
		bp->b_resid -= tlen;
	}

	FDERRPRINT(FDEP_L1, FDEM_STRT,
	    (C, "fdstart done: b_resid %d, b_count %d, csb_rlen %d\n",
	    bp->b_resid, bp->b_bcount, fdc->c_csb.csb_rlen));

	fdc->c_current = 0;
	fdretcsb(fdc);
	if (un->un_iostat) {
		if (bp->b_flags & B_READ) {
			KIOSP->reads++;
			KIOSP->nread +=
			    (bp->b_bcount - bp->b_resid);
		} else {
			KIOSP->writes++;
			KIOSP->nwritten += (bp->b_bcount - bp->b_resid);
		}
		kstat_runq_exit(KIOSP);
	}
	bp_mapout(bp);
	biodone(bp);
	goto loop;
}

/*
 * fdexec
 *	all commands go thru here.  Assumes the command block
 *	fdctlr.c_csb is filled in.  The bytes are sent to the
 *	controller and then we do whatever else the csb says -
 *	like wait for immediate results, etc.
 *
 *	All waiting for operations done is in here - to allow retrys
 *	and checking for disk changed - so we don't have to worry
 *	about sleeping at interrupt level.
 *
 * RETURNS: 0 if all ok,
 *	ENXIO - diskette not in drive
 *	ETIMEDOUT - for immediate operations that timed out
 *	EBUSY - if stupid chip is locked busy???
 *	ENOEXEC - for timeout during sending cmds to chip
 */
/*
 * to sleep: set FDXC_SLEEP, to check for disk
 * changed: set FDXC_CHECKCHG
 */
static int
fdexec(register struct fdctlr *fdc, int flags)
{
	register struct fdcsb *csb;
	register int	i;
	int	to, slave;
	u_char	tmp;
	caddr_t a = (caddr_t) fdc;

	FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "fdexec: flags:%x\n", flags));
	csb = &fdc->c_csb;
	slave = csb->csb_unit;
retry:
	FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "fdexec: cmd is %s\n",
				fdcmds[csb->csb_cmds[0] & 0x1f].cmdname));

	switch (fdc->c_fdtype & FDCTYPE_CTRLMASK) {
	case FDCTYPE_82077:

		untimeout(fdc->c_mtimeid);

		set_rotational_speed(fdc, slave);

		if (!(Dor(fdc) & MOTEN)) {

			/*
			 * Turn on the motor
			 */
			FDERRPRINT(FDEP_L1, FDEM_EXEC,
			    (C, "fdexec: turning on motor\n",
			    fdcmds[csb->csb_cmds[0] & 0x1f].cmdname));

			Set_dor(fdc, MOTEN, 1);

			if (flags & FDXC_SLEEP) {
				cv_timedwait(&fdc->c_motoncv, &fdc->c_lolock,
						lbolt + Moton_delay);
			} else {
				drv_usecwait(1000000);
			}
		}
		break;
	}
	fdselect(fdc, slave, 1);	/* select drive */

	FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "fdexec: transfer rate = %d\n",
	    fdc->c_un[slave]->un_chars->fdc_transfer_rate));
	FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "fdexec: sec size = %d\n",
	    fdc->c_un[slave]->un_chars->fdc_sec_size));

	/*
	 * select data rate for this unit/command
	 */
	switch (fdc->c_un[slave]->un_chars->fdc_transfer_rate) {
	case 500:
		Dsr(fdc) = 0;
		break;
	case 300:
		Dsr(fdc) = 1;
		break;
	case 250:
		Dsr(fdc) = 2;
		break;
	}
	drv_usecwait(2);

	/*
	 * If checking for changed is enabled (i.e., not seeking in checkdisk),
	 * we sample the DSKCHG line to see if the diskette has wandered away.
	 */
	if ((flags & FDXC_CHECKCHG) && fdsense_chng(fdc, slave)) {
		FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "diskette changed\n"));
		fdc->c_un[slave]->un_flags |= FDUNIT_CHANGED;
		/*
		 * If the diskette is still gone... so are we, adios!
		 */
		if (fdcheckdisk(fdc, slave))
			return (ENXIO);
	}

	/*
	 * gather some statistics
	 */
	switch (csb->csb_cmds[0] & 0x1f) {
	case FDRAW_RDCMD:
		fdc->fdstats.rd++;
		break;
	case FDRAW_WRCMD:
		fdc->fdstats.wr++;
		break;
	case FDRAW_REZERO:
		fdc->fdstats.recal++;
		break;
	case FDRAW_FORMAT:
		fdc->fdstats.form++;
		break;
	default:
		fdc->fdstats.other++;
		break;
	}

	/*
	 * Always set the opmode *prior* to poking the chip.
	 * This way we don't have to do any locking at high level.
	 */

	csb->csb_raddr = 0;
	csb->csb_rlen = 0;
	if (csb->csb_opflags & CSB_OFSEEKOPS) {
		csb->csb_opmode = 2;
	} else if (csb->csb_opflags & CSB_OFIMMEDIATE) {
		csb->csb_opmode = 0;
	} else {
		csb->csb_opmode = 1;	/* normal data xfer commands */
		csb->csb_raddr = csb->csb_addr;
		csb->csb_rlen = csb->csb_len;
	}
	bzero((caddr_t)csb->csb_rslt, 10);
	csb->csb_status = 0;
	csb->csb_cmdstat = 0;

	/*
	 * give cmd to controller
	 */
	/*
	 * XXXX: check for a command in progress? - avoid catastrophic errs
	 */
	/*
	 * XXX ***
	 * I saw this (chip unexpectedly busy) happen when i shoved the
	 * floppy into the drive while
	 * running a dd if= /dev/rfd0c.	so it *is* possible for this to happen.
	 * we need to do a ctlr reset ...
	 */

	if (Msr(fdc) & CB) {
		/* tried to give command to chip when it is busy! */
		FDERRPRINT(FDEP_L3, FDEM_EXEC,
		    (C, "fdc: unexpectedly busy-stat 0x%x\n", Msr(fdc)));
#ifdef XXX
XXX arf! needs to avoid recusion
		fdreset(fdc);
		/* fdrecal already has csb */
		/* no check changed! */
		(void) fdrecalseek(fdc, unit, -1, 0);
#endif XXX
		csb->csb_cmdstat = 1;	/* XXX TBD ERRS NYD for now */
		return (EBUSY);
	}

	for (i = 0; i < (int) csb->csb_ncmds; i++) {
		/*
		 * XXX: Is this loop really necessary?
		 */
		for (to = FD_CRETRY; to; to--) {
			/* insure that rqm of main status reg is ok */
			if ((Msr(fdc) & (DIO|RQM)) == RQM)
				break;
		}
		if (to == 0) {
			/*
			 * Was a timeout - XXX TBD NYD
			 */
			FDERRPRINT(FDEP_L3, FDEM_EXEC,
			    (C, "fdc: no RQM - stat 0x%x\n", Msr(fdc)));
			csb->csb_cmdstat = 1;	/* XXX TBD ERRS NYD for now */
			return (ENOEXEC);
		}
		/*
		 * send command to controller
		 */
		Fifo(fdc) = csb->csb_cmds[i];
		FDERRPRINT(FDEP_L0, FDEM_EXEC,
		    (C, "fdexec: sent 0x%x, Msr 0x%x\n", csb->csb_cmds[i],
		    Msr(fdc)));
	}

	/*
	 * Start watchdog timer on data transfer type commands - required
	 * in case a diskette is not present or is unformatted
	 */
	if (csb->csb_opflags & CSB_OFTIMEIT) {
		fdc->c_timeid = timeout(fdwatch, a,
		    tosec * drv_usectohz(1000000));
	}

	FDERRPRINT(FDEP_L0, FDEM_EXEC,
	    (C, "fdexec: cmd sent, Msr 0x%x\n", Msr(fdc)));

	/*
	 * If the operation has no results - then just return
	 */

	if (csb->csb_opflags & CSB_OFNORESULTS) {
		if (fdc->c_fdtype & FDCTYPE_82077) {
			fdc->c_mtimeid = timeout(fdmotoff, a, Motoff_delay);
		}
		FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "fdexec: O K ..\n"));
		return (0);
	}

	/*
	 * If this operation has no interrupt AND an immediate result
	 * then we just busy wait for the results and stuff them into
	 * the csb
	 */
	if (csb->csb_opflags & CSB_OFIMMEDIATE) {
		to = FD_RRETRY;
		csb->csb_nrslts = 0;
		/*
		 * Wait while this command is still going on.
		 */
		while ((tmp = Msr(fdc)) & CB) {
			/*
			 * If RQM + DIO, then a result byte is at hand.
			 */
			if ((tmp & (RQM|DIO|CB)) == (RQM|DIO|CB)) {
				csb->csb_rslt[csb->csb_nrslts++] = Fifo(fdc);
				/*
				 * XXX limit number of status bytes read?
				 */
			} else if (--to == 0) {
				FDERRPRINT(FDEP_L4, FDEM_EXEC,
				    (C, "fdexec: timeout, Msr%x, nr%x\n",
				    Msr(fdc), csb->csb_nrslts));
				/*
				 * XXX what to do now?
				 */
				csb->csb_status = 2;
				if (fdc->c_fdtype & FDCTYPE_82077) {
					fdc->c_mtimeid = timeout(fdmotoff, a,
							    Motoff_delay);
				}
				/* should never be set, but... */
				return (ETIMEDOUT);
			}
		}
	}

	/*
	 * If told to sleep here, well then sleep!
	 */
	if (flags & FDXC_SLEEP) {
		fdc->c_flags |= FDCFLG_WAITING;
		while (fdc->c_flags & FDCFLG_WAITING) {
			cv_wait(&fdc->c_iocv, &fdc->c_lolock);
		}
	}

	/*
	 * kludge for end-of-cylinder error which must be ignored!!!
	 * This is sooooo bad!
	 */
#ifdef FD_TCBUG
	if ((fdc->c_fdtype & FDCTYPE_TCBUG) &&
	    ((csb->csb_rslt[0] & IC_SR0) == 0x40) &&
	    (csb->csb_rslt[1] & EN_SR1))
		csb->csb_rslt[0] &= ~IC_SR0;
#endif
	/*
	 * See if there was an error detected, if so, fdrecover()
	 * will check it out and say what to do.
	 *
	 * Don't do this, though, if this was the Sense Drive Status
	 * or the Dump Registers command.
	 */
	if (((csb->csb_rslt[0] & IC_SR0) || (csb->csb_status)) &&
	    ((csb->csb_cmds[0] != FDRAW_SENSE_DRV) &&
	    (csb->csb_cmds[0] != DUMPREG))) {
		/* if it can restarted OK, then do so, else return error */
		if (fdrecover(fdc) != 0) {
			if (fdc->c_fdtype & FDCTYPE_82077) {
				fdc->c_mtimeid = timeout(fdmotoff, a,
							Motoff_delay);
			}
			return (EIO);
		} else {
			/* ASSUMES that cmd is still intact in csb */
			goto retry;
		}
	}
	/* things went ok */
	if (fdc->c_fdtype & FDCTYPE_82077) {
		fdc->c_mtimeid = timeout(fdmotoff, a, Motoff_delay);
	}
	FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "fdexec: O K ..........\n"));
	return (0);
}

/*
 * fdrecover
 *	see if possible to retry an operation.
 *	All we can do is restart the operation.	 If we are out of allowed
 *	retries - return non-zero so that the higher levels will be notified.
 *
 * RETURNS: 0 if ok to restart, !0 if can't or out of retries
 */
static int
fdrecover(struct fdctlr *fdc)
{
	struct fdcsb *csb;

	FDERRPRINT(FDEP_L1, FDEM_RECO, (C, "fdrecover\n"));
	csb = &fdc->c_csb;

	if (fdc->c_flags & FDCFLG_TIMEDOUT) {
		struct fdcsb savecsb;

		fdc->c_flags ^= FDCFLG_TIMEDOUT;
		csb->csb_rslt[1] |= 0x08;
		FDERRPRINT(FDEP_L1, FDEM_RECO,
		    (C, "fd%d: %s timed out\n", csb->csb_unit,
		    fdcmds[csb->csb_cmds[0] & 0x1f].cmdname));

		/* use private csb */
		savecsb = fdc->c_csb;
		bzero ((caddr_t) &fdc->c_csb, sizeof (struct fdcsb));
		FDERRPRINT(FDEP_L1, FDEM_RECO, (C, "fdc: resetting\n"));
		fdreset(fdc);
		/* check change first?? */
		/* don't ckchg in fdexec, too convoluted */
		(void) fdrecalseek(fdc, savecsb.csb_unit, -1, 0);
		fdc->c_csb = savecsb; /* restore original csb */
	}

	/*
	 * gather statistics on errors
	 */
	if (csb->csb_rslt[1] & DE_SR1) {
		fdc->fdstats.de++;
	}
	if (csb->csb_rslt[1] & OR_SR1) {
		fdc->fdstats.run++;
	}
	if (csb->csb_rslt[1] & (ND_SR1+MA_SR1)) {
		fdc->fdstats.bfmt++;
	}
	if (csb->csb_rslt[1] & 0x08) {
		fdc->fdstats.to++;
	}

	/*
	 * If raw ioctl don't examine results just pass status
	 * back via fdraw. Raw commands are timed too, so put this
	 * after the above check.
	 */
	if (csb->csb_opflags & CSB_OFRAWIOCTL) {
		return (1);
	}

	/*
	 * if we have run out of retries, return an error
	 * XXX need better status interp
	 */
	csb->csb_retrys++;
	if (csb->csb_retrys > csb->csb_maxretry) {
		FDERRPRINT(FDEP_L3, FDEM_RECO,
		    (C, "fd%d: %s failed (%x %x %x)\n",
		    csb->csb_unit, fdcmds[csb->csb_cmds[0] & 0x1f].cmdname,
		    csb->csb_rslt[0], csb->csb_rslt[1], csb->csb_rslt[2]));
		if (csb->csb_rslt[1] & NW_SR1) {
			FDERRPRINT(FDEP_L3, FDEM_RECO,
			    (C, "fd%d: not writable\n", csb->csb_unit));
		}
		if (csb->csb_rslt[1] & DE_SR1) {
			FDERRPRINT(FDEP_L3, FDEM_RECO,
			    (C, "fd%d: crc error blk %d\n", csb->csb_unit,
			    (int) fdc->c_current->b_blkno));
		}
		if (csb->csb_rslt[1] & OR_SR1) {
			FDERRPRINT(FDEP_L3, FDEM_RECO,
			    (C, "fd%d: over/underrun\n", csb->csb_unit));
		}
		if (csb->csb_rslt[1] & (ND_SR1+MA_SR1)) {
			FDERRPRINT(FDEP_L3, FDEM_RECO,
			    (C, "fd%d: bad format\n", csb->csb_unit));
		}
		if (csb->csb_rslt[1] & 0x08) {
			FDERRPRINT(FDEP_L3, FDEM_RECO,
			    (C, "fd%d: timeout\n", csb->csb_unit));
		}

		csb->csb_cmdstat = 1; /* failed - give up */
		return (1);
	}

	if (csb->csb_opflags & CSB_OFSEEKOPS) {
		/* seek, recal type commands - just look at st0 */
		FDERRPRINT(FDEP_L2, FDEM_RECO,
		    (C, "fd%d: %s error : st0 0x%x\n", csb->csb_unit,
		    fdcmds[csb->csb_cmds[0] & 0x1f].cmdname,
		    csb->csb_rslt[0]));
	}
	if (csb->csb_opflags & CSB_OFXFEROPS) {
		/* rd, wr, fmt type commands - look at st0, st1, st2 */
		FDERRPRINT(FDEP_L2, FDEM_RECO,
		    (C, "fd%d: %s error : st0=0x%x st1=0x%x st2=0x%x\n",
		    csb->csb_unit, fdcmds[csb->csb_cmds[0] & 0x1f].cmdname,
		    csb->csb_rslt[0], csb->csb_rslt[1], csb->csb_rslt[2]));
	}

	return (0);	/* tell fdexec to retry */
}

/*
 * fd_lointr
 *	This is the low level SW interrupt handler triggered by the high
 *	level interrupt handler (or by fdwatch).
 */
static u_int
fd_lointr(caddr_t arg)
{
	register struct fdctlr *fdc = (struct fdctlr *) arg;
	register struct fdcsb *csb;

	csb = &fdc->c_csb;
	FDERRPRINT(FDEP_L1, FDEM_INTR, (C, "fdintr: opmode %d\n",
	    csb->csb_opmode));
	/*
	 * Check that lowlevel interrupt really meant to trigger us.
	 */
	if (csb->csb_opmode != 4) {
		/*
		 * This should probably be protected, but, what the
		 * heck...the cost isn't worth the accuracy for this
		 * statistic.
		 */
		if (fdc->c_intrstat)
			KIOIP->intrs[KSTAT_INTR_SPURIOUS]++;
		return (DDI_INTR_UNCLAIMED);
	}

	mutex_enter(&fdc->c_lolock);
	csb->csb_opmode = 0;

	/*  reset watchdog timer if armed and not already triggered */
	if (fdc->c_timeid)
		untimeout(fdc->c_timeid);

	if (fdc->c_flags & FDCFLG_WAITING) {
		/*
		 * somebody's waiting on finish of fdctlr/csb, wake them
		 */
		fdc->c_flags ^= FDCFLG_WAITING;
		cv_signal(&fdc->c_iocv);

		/*
		 * FDCFLG_BUSY is NOT cleared, NOR is the csb given back; so
		 * the operation just finished can look at the csb
		 */
	} else {
		FDERRPRINT(FDEP_L3, FDEM_INTR,
		    (C, "fdintr: nobody sleeping (%x %x %x)\n",
		    csb->csb_rslt[0], csb->csb_rslt[1], csb->csb_rslt[2]));
	}
	if (fdc->c_intrstat)
		KIOIP->intrs[KSTAT_INTR_SOFT]++;
	mutex_exit(&fdc->c_lolock);
	return (DDI_INTR_CLAIMED);
}

/*
 * fdwatch
 *	is called from timein() when a floppy operation has expired.
 */
static void
fdwatch(caddr_t arg)
{
	register struct fdctlr *fdc = (struct fdctlr *)arg;
	int old_opmode;
	struct fdcsb *csb;

	mutex_enter(&fdc->c_lolock);
	if (fdc->c_timeid == 0) {
		/*
		 * fdintr got here first, ergo, no timeout condition..
		 */
		mutex_exit(&fdc->c_lolock);
		return;
	}
	fdc->c_timeid = 0;
	csb = &fdc->c_csb;

	mutex_enter(&fdc->c_hilock);
	/*
	 * XXXX: We should probably reset the bloody chip
	 */
	old_opmode = csb->csb_opmode;
	csb->csb_opmode = 4;
	mutex_exit(&fdc->c_hilock);

	FDERRPRINT(FDEP_L1, FDEM_WATC,
	    (C, "fd%d: timeout, opmode:%d\n", csb->csb_unit, old_opmode));
	fdc->c_flags |= FDCFLG_TIMEDOUT;
	csb->csb_status = CSB_CMDTO;
	ddi_trigger_softintr(fdc->c_softid);
	KIOIP->intrs[KSTAT_INTR_WATCHDOG]++;
	mutex_exit(&fdc->c_lolock);
}

/*
 * fdgetcsb
 *	wait until the csb is free
 */
static void
fdgetcsb(struct fdctlr *fdc)
{
	FDERRPRINT(FDEP_L1, FDEM_GETC, (C, "fdgetcsb\n"));
	ASSERT(MUTEX_HELD(&fdc->c_lolock));
	while (fdc->c_flags & FDCFLG_BUSY) {
		fdc->c_flags |= FDCFLG_WANT;
		cv_wait(&fdc->c_csbcv, &fdc->c_lolock);
	}
	fdc->c_flags |= FDCFLG_BUSY; /* got it! */
}

/*
 * fdretcsb
 *	return csb
 */
static void
fdretcsb(struct fdctlr *fdc)
{
	FDERRPRINT(FDEP_L1, FDEM_RETC, (C, "fdretcsb\n"));
	fdc->c_flags &= ~FDCFLG_BUSY; /* let go */
	if (fdc->c_flags & FDCFLG_WANT) {
		fdc->c_flags ^= FDCFLG_WANT;
		cv_signal(&fdc->c_csbcv);
	}
}


/*
 * fdreset
 *	reset THE controller, and configure it to be
 *	the way it ought to be
 * ASSUMES: that it already owns the csb/fdctlr!
 */
static void
fdreset(register struct fdctlr *fdc)
{
	register struct fdcsb *csb;

	FDERRPRINT(FDEP_L1, FDEM_RESE, (C, "fdreset\n"));

	/* count resets */
	fdc->fdstats.reset++;

	/* toggle software reset */
	Dsr(fdc) = SWR;
	drv_usecwait(5);
	/*
	 * This sets the data rate to 500Kbps (for high density)
	 * XXX should use current characteristics instead XXX
	 */
	Dsr(fdc) = 0;
	drv_usecwait(5);
	switch (fdc->c_fdtype & FDCTYPE_CTRLMASK) {
	case FDCTYPE_82077:

		untimeout(fdc->c_mtimeid);

		/*
		 * when we bring the controller out of reset it will generate
		 * a polling interrupt. fdintr() will field it and schedule
		 * fd_lointr(). There will be no one sleeping but we are
		 * expecting an interrrupt so....
		 */
		fdc->c_flags |= FDCFLG_WAITING;

		/*
		 * The reset bit must be cleared to take the 077 out of
		 * reset state and the DMAGATE bit must be high to enable
		 * interrupts.
		 */
		Set_dor(fdc, DMAGATE|RESET, 1);
		cv_wait(&fdc->c_iocv, &fdc->c_lolock);
		break;

	default:
		fdc->c_flags |= FDCFLG_WAITING;
		cv_wait(&fdc->c_iocv, &fdc->c_lolock);
		break;
	}
	csb = &fdc->c_csb;

	/* setup common things in csb */
	csb->csb_unit = 0;
	csb->csb_nrslts = 0;
	csb->csb_opflags = CSB_OFNORESULTS;
	csb->csb_maxretry = 0;
	csb->csb_retrys = 0;

	/* send SPECIFY command to fdc */
	/* csb->unit is don't care */
	csb->csb_cmds[0] = FDRAW_SPECIFY;
	csb->csb_cmds[1] = fdspec[0]; /* step rate, head unload time */
	csb->csb_cmds[2] = fdspec[1]; /* head load time, DMA mode */
	csb->csb_ncmds = 3;

	/* XXX for now ignore errors, they "CAN'T HAPPEN" */
	(void) fdexec(fdc, 0);	/* no FDXC_CHECKCHG, ... */
	/* no results */

	/* send CONFIGURE command to fdc */
	/* csb->unit is don't care */
	csb->csb_cmds[0] = CONFIGURE;
	csb->csb_cmds[1] = fdconf[0]; /* motor info, motor delays */
	csb->csb_cmds[2] = fdconf[1]; /* enaimplsk, disapoll, fifothru */
	csb->csb_cmds[3] = fdconf[2]; /* track precomp */
	csb->csb_ncmds = 4;

	csb->csb_retrys = 0;

	/* XXX for now ignore errors, they "CAN'T HAPPEN" */
	(void) fdexec(fdc, 0);	/* no FDXC_CHECKCHG, ... */
	/* no results */
}

/*
 * fdrecalseek
 *	performs recalibrates or seeks if the "arg" is -1 does a
 *	recalibrate on a drive, else it seeks to the cylinder of
 *	the drive.  The recalibrate is also used to find a drive,
 *	ie if the drive is not there, the controller says "error"
 *	on the operation
 * NOTE: that there is special handling of this operation in the hardware
 * interrupt routine - it causes the operation to appear to have results;
 * ie the results of the SENSE INTERRUPT STATUS that the hardware interrupt
 * function did for us.
 * NOTE: because it uses sleep/wakeup it must be protected in a critical
 * section so create one before calling it!
 *
 * RETURNS: 0 for ok,
 *	else	errno from fdexec,
 *	or	ENODEV if error (infers hardware type error)
 */
static int
fdrecalseek(struct fdctlr *fdc, int slave, int arg, int execflg)
{
	register struct fdcsb *csb;
	int result;

	FDERRPRINT(FDEP_L1, FDEM_RECA, (C, "fdrecalseek to %d\n", arg));

	/* XXX TODO: check see argument for <= num cyls OR < 256 */

	csb = &fdc->c_csb;
	csb->csb_unit = (u_char) slave;
	csb->csb_cmds[1] = slave & 0x03;
	if (arg == -1) {			/* is recal... */
		csb->csb_cmds[0] = FDRAW_REZERO;
		csb->csb_ncmds = 2;
	} else {
		csb->csb_cmds[0] = FDRAW_SEEK;
		csb->csb_cmds[2] = (u_char)arg;
		csb->csb_ncmds = 3;
	}
	csb->csb_nrslts = 2;	/* 2 for SENSE INTERRUPTS */
	csb->csb_opflags = CSB_OFSEEKOPS | CSB_OFTIMEIT;
	/*
	 * MAYBE NYD need to set retries to different values? - depending on
	 * drive characteristics - if we get to high capacity drives
	 */
	csb->csb_maxretry = skretry;
	csb->csb_retrys = 0;

	/* send cmd off to fdexec */
	if (result = fdexec(fdc, FDXC_SLEEP | execflg)) {
		goto out;
	}

	/*
	 * if recal, test for equipment check error
	 * ASSUMES result = 0 from above call
	 */
	if (arg == -1) {
		result = 0;
	} else {
		/* for seeks, any old error will do */
		if ((csb->csb_rslt[0] & IC_SR0) || csb->csb_cmdstat)
			result = ENODEV;
	}

out:
	return (result);
}

/*
 * fdsensedrv
 *	do a sense_drive command.  used by fdopen and fdcheckdisk.
 */
static int
fdsensedrv(register struct fdctlr *fdc, int slave)
{
	struct fdcsb *csb;

	csb = &fdc->c_csb;

	/* setup common things in csb */
	csb->csb_unit = (u_char) slave;
	csb->csb_opflags = CSB_OFIMMEDIATE;
	csb->csb_cmds[0] = FDRAW_SENSE_DRV;
	/* MOT bit set means don't delay */
	csb->csb_cmds[1] = MOT | (slave & 0x03);
	csb->csb_ncmds = 2;
	csb->csb_nrslts = 1;
	csb->csb_maxretry = skretry;
	csb->csb_retrys = 0;

	/* XXX for now ignore errors, they "CAN'T HAPPEN" */
	(void) fdexec(fdc, 0);	/* DON't check changed!, no sleep */

	return (csb->csb_rslt[0]); /* return status byte 3 */
}

/*
 * fdcheckdisk
 *	check to see if the disk is still there - do a recalibrate,
 *	then see if DSKCHG line went away, if so, diskette is in; else
 *	it's (still) out.
 */

static int
fdcheckdisk(register struct fdctlr *fdc, int slave)
{
	auto struct fdcsb savecsb;
	struct fdcsb *csb;
	int	err, st3;
	int	seekto;			/* where to seek for reset of DSKCHG */

	FDERRPRINT(FDEP_L1, FDEM_CHEK,
	    (C, "fdcheckdisk, unit %d\n", slave));
	/*
	 * save old csb
	 */

	csb = &fdc->c_csb;
	savecsb = fdc->c_csb;
	bzero((caddr_t)csb, sizeof (*csb));

	/*
	 * Read drive status to see if at TRK0, if so, seek to cyl 1,
	 * else seek to cyl 0.	We do this because the controller is
	 * "smart" enough to not send any step pulses (which are how
	 * the DSKCHG line gets reset) if it sees TRK0 'cause it
	 * knows the drive is already recalibrated.
	 */
	st3 = fdsensedrv(fdc, slave);

	/* check TRK0 bit in status */
	if (st3 & T0_SR3)
		seekto = 1;	/* at TRK0, seek out */
	else
		seekto = 0;

	/*
	 * DON'T recurse check changed
	 */
	err = fdrecalseek(fdc, slave, seekto, 0);


	/* "restore" old csb, check change state */
	fdc->c_csb = savecsb;

	/* any recal/seek errors are too serious to attend to */
	if (err) {
		FDERRPRINT(FDEP_L2, FDEM_CHEK,
		    (C, "fdcheckdisk err %d\n", err));
		return (err);
	}

	/*
	 * if disk change still asserted, no diskette in drive!
	 */
	if (fdsense_chng(fdc, csb->csb_unit)) {
		FDERRPRINT(FDEP_L2, FDEM_CHEK,
		    (C, "fdcheckdisk no disk\n"));
		return (1);
	}
	return (0);
}

/*
 *	fdselect() - select drive, needed for external to chip select logic
 *	fdeject() - ejects drive, must be previously selected
 *	fdterm_count() - sends terminal count to previously selected drive
 *	fdsense_chng() - sense disk changed line from previously selected drive
 *		return s 1 is signal asserted, else 0
 *	fdsense_dnsty() - sense density line from previously selected drive
 *		return s 1 is signal asserted, else 0
 */

/*
 * on= > non-zero = select, 0 = de-select
 */
/* ARGSUSED */
static void
fdselect(struct fdctlr *fdc, int unit, int on)
{
	FDERRPRINT(FDEP_L1, FDEM_DSEL,
	    (C, "fdselect, unit %d, on = %d\n", unit, on));
	switch (fdc->c_fdtype & FDCTYPE_GLUEMASK) {
	case FDCTYPE_SUN4C:
		set_auxioreg(AUX_DRVSELECT, on);
		break;

	case FDCTYPE_SUN4M:
		Set_dor(fdc, DRVSEL, !on);
		break;

	default:
		break;
	}
}

/* ARGSUSED */
static void
fdeject(struct fdctlr *fdc, int unit)
{
	FDERRPRINT(FDEP_L1, FDEM_EJEC, (C, "fdeject\n"));
	/*
	 * assume delay of function calling sufficient settling time
	 * eject line is NOT driven by inverter so it is true low
	 */
	switch (fdc->c_fdtype & FDCTYPE_GLUEMASK) {
	case FDCTYPE_SUN4C:
		set_auxioreg(AUX_EJECT, 0);
		drv_usecwait(2);
		set_auxioreg(AUX_EJECT, 1);
		break;

	case FDCTYPE_SUN4M:
		Set_dor(fdc, EJECT, 1);
		drv_usecwait(2);
		Set_dor(fdc, EJECT, 0);
		break;
	}
	/*
	 * XXX set ejected state?
	 */
}

/* ARGSUSED */
static int
fdsense_chng(struct fdctlr *fdc, int unit)
{
	int changed = 0;

	FDERRPRINT(FDEP_L1, FDEM_SCHG, (C, "fdsense_chng\n"));
	switch (fdc->c_fdtype & FDCTYPE_GLUEMASK) {
	case FDCTYPE_SUN4C:
		if (*fdc->c_auxiova & AUX_DISKCHG)
			changed = 1;
		break;

	case FDCTYPE_SUN4M:
		if (Dir(fdc) & DSKCHG)
			changed = 1;
		break;
	}
	return (changed);
}

/*
 * fdgetlabel - read the SunOS label off the diskette
 *	if it can read a valid label it does so, else it will use a
 *	default.  If it can`t read the diskette - that is an error.
 *
 * RETURNS: 0 for ok - meaning that it could at least read the device,
 *	!0 for error XXX TBD NYD error codes
 */
static int
fdgetlabel(struct fdctlr *fdc, int slave)
{
	register struct dk_label *label;
	register struct fdunit *un;
	short *sp;
	short count;
	short xsum;
	int	i, tries;
	int	err = 0;
	short	oldlvl;

	FDERRPRINT(FDEP_L1, FDEM_GETL,
	    (C, "fdgetlabel: unit %d\n", slave));
	un = fdc->c_un[slave];
	un->un_flags &= ~(FDUNIT_LABELOK|FDUNIT_UNLABELED);

	/*
	 * get some space to play with the label
	 */
	label = (struct dk_label *)
	    kmem_zalloc(sizeof (struct dk_label), KM_SLEEP);

	FDERRPRINT(FDEP_L0, FDEM_GETL,
	    (C, "fdgetlabel, kmem_zalloc: ptr = 0x%x, size = 0x%x\n",
	    (int) label, sizeof (struct dk_label)));

	/*
	 * read block 0 (0/0/1) to find the label
	 * (disk is potentially not present or unformatted)
	 */
	/* noerrprint since this is a private cmd */
	oldlvl = fderrlevel;
	fderrlevel = FDEP_L4;
	/* try different characteristics (ie densities) */
	/*
	 * if un->un_curfdtype is -1 then the current characteristics
	 * were set by ioctl and need to try it as well as everything
	 * in the table
	 */
	if (un->un_curfdtype == -1)
		tries = nfdtypes+1;
	else
		tries = nfdtypes;
	for (i = 0; i < tries; i++) {
		FDERRPRINT(FDEP_L1, FDEM_GETL,
		    (C, "fdgetl: trying ....\n"));
		err = fdrw(fdc, slave, FDREAD, 0, 0, 1, (caddr_t)label,
		    sizeof (struct dk_label));
		if (!err)
			break;
		/*
		 * try the next entry in the characteristics tbl
		 *
		 * If curfdtype is -1, the nxt entry in tbl is 0 (the first).
		 */
		un->un_curfdtype = (un->un_curfdtype + 1) % nfdtypes;
		*(un->un_chars) = fdtypes[un->un_curfdtype];
		/*
		 * data transfer rate given to the controller in fdexec
		 */
	}
	fderrlevel = oldlvl;	/* print errors again */

	FDERRPRINT(FDEP_L1, FDEM_GETL,
	    (C, "fdgetl: fdtype=%d !!!\n", un->un_curfdtype));
	FDERRPRINT(FDEP_L1, FDEM_GETL,
	    (C, "fdgetl: rate=%d ssize=%d !!!\n",
	    un->un_chars->fdc_transfer_rate, un->un_chars->fdc_sec_size));

	if (err)
		goto out;			/* couldn't read anything */

	/*
	 * _something_ was read	 -  look for unixtype label
	 */
	if (label->dkl_magic != DKL_MAGIC) {
		/* not a label - no magic number */
		FDERRPRINT(FDEP_L1, FDEM_GETL,
		    (C, "fdgetl: not unix label\n"));
		goto nolabel;	/* no errors, tho` no label */
	}

	count = sizeof (struct dk_label)/sizeof (short);
	sp = (short *)label;
	xsum = 0;
	while (count--)
		xsum ^= *sp++;	/* should add up to 0 */
	if (xsum) {
		/* not a label - checksum didn't compute */
		FDERRPRINT(FDEP_L1, FDEM_GETL,
		    (C, "fdgetl: bad cksum\n"));
		goto nolabel;	/* no errors, tho` no label */
	}

	un->un_label = *label;
	un->un_flags |= FDUNIT_LABELOK;
	goto out;

nolabel:
	/*
	 * if not found fill in label info from default (mark default used)
	 */
	FDERRPRINT(FDEP_L1, FDEM_GETL,
	    (C, "fdgetlabel: unit %d\n", slave));
	un->un_flags |= FDUNIT_UNLABELED;
	switch (un->un_chars->fdc_secptrack) {
	case 9:
		fdunpacklabel(&fdlbl_low_80, &un->un_label);
		break;
	case 8:
		fdunpacklabel(&fdlbl_medium_80, &un->un_label);
		break;
	case 18:
	default:
		fdunpacklabel(&fdlbl_high_80, &un->un_label);
		break;
	}

out:
	kmem_free((caddr_t)label, sizeof (struct dk_label));
	return (err);
}

/*
 * fdrw- used only for reading labels  and for DKIOCSVTOC ioctl
 *	 which reads the 1 sector.
 */
static int
fdrw(struct fdctlr *fdc, int slave, int rw, int cyl, int head,
    int sector, caddr_t bufp, u_int len)
{
	register struct fdcsb *csb;
	struct	fd_char *ch;
	int	cmdresult;
	u_int	sec_size;
	u_int	i;
	caddr_t pt1, pt2;
	caddr_t temp_buf;

	FDERRPRINT(FDEP_L1, FDEM_RW, (C, "fdrw\n"));
	fdgetcsb(fdc);
	csb = &fdc->c_csb;
	ch = fdc->c_un[slave]->un_chars;
	sec_size = ch->fdc_sec_size;
	if (rw == FDREAD) {
#ifdef FD_TCBUG
		if (fdc->c_fdtype & FDCTYPE_TCBUG) {
			/*
			 * kludge for lack of Multitrack functionality
			 */
			csb->csb_cmds[0] = SK + FDRAW_RDCMD;
		} else
#endif
			csb->csb_cmds[0] = MT + SK + FDRAW_RDCMD;
	} else { /* write */
#ifdef FD_TCBUG
		if (fdc->c_fdtype & FDCTYPE_TCBUG) {
			/*
			 * kludge for lack of Multitrack functionality
			 */
			csb->csb_cmds[0] = FDRAW_WRCMD;
		} else
#endif
			csb->csb_cmds[0] = MT + FDRAW_WRCMD;
	}
	/* always or in MFM bit */
	csb->csb_cmds[0] |= MFM;
	csb->csb_cmds[1] = (u_char) (slave | ((head & 0x1) << 2));
	csb->csb_cmds[2] = (u_char) cyl;
	csb->csb_cmds[3] = (u_char) head;
	csb->csb_cmds[4] = (u_char) sector;
	csb->csb_cmds[5] = ch->fdc_medium ? 3 : 2; /* sector size code */
	/*
	 * kludge for end-of-cylinder error.
	 */
#ifdef FD_TCBUG
	if (fdc->c_fdtype & FDCTYPE_TCBUG)
		csb->csb_cmds[6] = sector + (len / ch->fdc_sec_size) - 1;
	else
#endif
		csb->csb_cmds[6] = fdc->c_un[slave]->un_chars->fdc_secptrack;
	/*
	 * Allocate more space for 1K sectors, if needed
	 */

	if (ch->fdc_medium) {
		temp_buf = (caddr_t)kmem_zalloc(1024, KM_SLEEP);
	}


	csb->csb_cmds[7] = GPLN;
	csb->csb_cmds[8] = SSSDTL;
	csb->csb_ncmds = NCBRW;
	csb->csb_addr = bufp;
	csb->csb_len = len;
	if (ch->fdc_medium) {
		csb->csb_addr = temp_buf;
		csb->csb_len = 1024;
	}
	csb->csb_maxretry = rwretry;
	csb->csb_retrys = 0;
	bzero((caddr_t) csb->csb_rslt, NRBRW);
	csb->csb_nrslts = NRBRW;
	csb->csb_opflags = CSB_OFXFEROPS | CSB_OFTIMEIT;
	cmdresult = 0;

	if (fdexec(fdc, FDXC_SLEEP | FDXC_CHECKCHG) != 0) {
		cmdresult = EIO;
		goto out;
	}

	/*
	 * Copy temp_buf to real buf if we have 1K sectors
	 */
	if (ch->fdc_medium) {

		pt1 = temp_buf;
		pt2 = bufp;

		for (i = 0; i < 512; i++) {
			*pt2++ = *pt1++;
		}
	}

	if (csb->csb_cmdstat)
		cmdresult = EIO;	/* XXX TBD NYD for now */
out:
	fdretcsb(fdc);
	return (cmdresult);
}

/*
 * fdunpacklabel
 *	this unpacks a (packed) struct dk_label into a standard dk_label.
 */
static void
fdunpacklabel(struct packed_label *from, struct dk_label *to)
{
	FDERRPRINT(FDEP_L1, FDEM_PACK, (C, "fdpacklabel\n"));
	bzero ((caddr_t)to, sizeof (*to));
	bcopy((caddr_t)&from->dkl_vname, (caddr_t)to->dkl_asciilabel,
	    sizeof (to->dkl_asciilabel));
	to->dkl_rpm = from->dkl_rpm;	/* rotations per minute */
	to->dkl_pcyl = from->dkl_pcyl;	/* # physical cylinders */
	to->dkl_apc = from->dkl_apc;	/* alternates per cylinder */
	to->dkl_intrlv = from->dkl_intrlv;	/* interleave factor */
	to->dkl_ncyl = from->dkl_ncyl;	/* # of data cylinders */
	to->dkl_acyl = from->dkl_acyl;	/* # of alternate cylinders */
	to->dkl_nhead = from->dkl_nhead; /* # of heads in this partition */
	to->dkl_nsect = from->dkl_nsect; /* # of 512 byte sectors per track */
	/* logical partitions */
	bcopy((caddr_t)from->dkl_map, (caddr_t)to->dkl_map,
	    sizeof (struct dk_map) * NDKMAP);
	to->dkl_vtoc = from->dkl_vtoc;
}

static struct fdctlr *
fd_getctlr(dev_t dev)
{
	register struct fdctlr *fdc = fdctlrs;
	int ctlr = FDCTLR(dev);

	while (fdc) {
		if (ddi_get_instance(fdc->c_dip) == ctlr)
			return (fdc);
		fdc = fdc->c_next;
	}
	return (fdc);
}

static int
fd_unit_is_open(struct fdunit *un)
{
	register i;
	for (i = 0; i < NDKMAP; i++)
		if (un->un_lyropen[i])
			return (1);
	for (i = 0; i < OTYPCNT - 1; i++)
		if (un->un_regopen[i])
			return (1);
	return (0);
}


static void
fd_build_user_vtoc(struct fdunit *un, struct vtoc *vtoc)
{

	int i;
	long nblks;
	struct dk_map2 *lpart;
	struct dk_map	*lmap;
	struct partition *vpart;


	/*
	 * Return vtoc structure fields in the provided VTOC area, addressed
	 * by *vtoc.
	 *
	 */

	bzero((caddr_t) vtoc, sizeof (struct vtoc));

	bcopy((caddr_t) un->un_label.dkl_vtoc.v_bootinfo,
	    (caddr_t) vtoc->v_bootinfo, sizeof (vtoc->v_bootinfo));

	vtoc->v_sanity		= VTOC_SANE;
	vtoc->v_version		= un->un_label.dkl_vtoc.v_version;

	bcopy((caddr_t) un->un_label.dkl_vtoc.v_volume,
	    (caddr_t) vtoc->v_volume, LEN_DKL_VVOL);

	vtoc->v_sectorsz = DEV_BSIZE;
	vtoc->v_nparts = un->un_label.dkl_vtoc.v_nparts;

	bcopy((caddr_t) un->un_label.dkl_vtoc.v_reserved,
	    (caddr_t) vtoc->v_reserved, sizeof (vtoc->v_reserved));
	/*
	 * Convert partitioning information.
	 *
	 * Note the conversion from starting cylinder number
	 * to starting sector number.
	 */
	lmap = un->un_label.dkl_map;
	lpart = un->un_label.dkl_vtoc.v_part;
	vpart = vtoc->v_part;

	nblks = un->un_chars->fdc_nhead * un->un_chars->fdc_secptrack;

	for (i = 0; i < V_NUMPAR; i++) {
		vpart->p_tag	= lpart->p_tag;
		vpart->p_flag	= lpart->p_flag;
		vpart->p_start	= lmap->dkl_cylno * nblks;
		vpart->p_size	= lmap->dkl_nblk;

		lmap++;
		lpart++;
		vpart++;
	}

	bcopy((caddr_t) un->un_label.dkl_vtoc.v_timestamp,
	    (caddr_t) vtoc->timestamp, sizeof (vtoc->timestamp));

	bcopy((caddr_t) un->un_label.dkl_asciilabel,
	    (caddr_t) vtoc->v_asciilabel, LEN_DKL_ASCII);

}

static int
fd_build_label_vtoc(struct fdunit *un, struct vtoc *vtoc)
{

	struct dk_map		*lmap;
	struct dk_map2		*lpart;
	struct partition	*vpart;
	long			nblks;
	long			ncyl;
	int			i;
	short sum, *sp;

	/*
	 * Sanity-check the vtoc
	 */
	if (vtoc->v_sanity != VTOC_SANE || vtoc->v_nparts != V_NUMPAR) {
		return (EINVAL);
	}

	nblks = un->un_chars->fdc_nhead * un->un_chars->fdc_secptrack;

	vpart = vtoc->v_part;
	for (i = 0; i < V_NUMPAR; i++) {
		if ((vpart->p_start % nblks) != 0)
			return (EINVAL);
		ncyl = vpart->p_start % nblks;
		ncyl += vpart->p_size % nblks;
		if ((vpart->p_size % nblks) != 0)
			ncyl++;
		if (ncyl > (long) un->un_chars->fdc_ncyl)
			return (EINVAL);
		vpart++;
	}


	/*
	 * Put appropriate vtoc structure fields into the disk label
	 *
	 */

	bcopy((caddr_t) vtoc->v_bootinfo,
	    (caddr_t) un->un_label.dkl_vtoc.v_bootinfo,
	    sizeof (vtoc->v_bootinfo));

	un->un_label.dkl_vtoc.v_sanity = vtoc->v_sanity;
	un->un_label.dkl_vtoc.v_version = vtoc->v_version;

	bcopy((caddr_t) vtoc->v_volume,
	    (caddr_t) un->un_label.dkl_vtoc.v_volume, LEN_DKL_VVOL);

	un->un_label.dkl_vtoc.v_nparts = vtoc->v_nparts;

	bcopy((caddr_t) vtoc->v_reserved,
	    (caddr_t) un->un_label.dkl_vtoc.v_reserved,
	    sizeof (vtoc->v_reserved));

	/*
	 * Note the conversion from starting sector number
	 * to starting cylinder number.
	 * Return error if division results in a remainder.
	 */
	lmap = un->un_label.dkl_map;
	lpart = un->un_label.dkl_vtoc.v_part;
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

	bcopy((caddr_t) vtoc->timestamp,
	    (caddr_t) un->un_label.dkl_vtoc.v_timestamp,
	    sizeof (vtoc->timestamp));

	bcopy((caddr_t) vtoc->v_asciilabel,
	    (caddr_t) un->un_label.dkl_asciilabel, LEN_DKL_ASCII);

	sum = 0;
	un->un_label.dkl_cksum = 0;
	sp = (short *) &un->un_label;
	i = sizeof (struct dk_label)/sizeof (short);
	while (i--) {
		sum ^= *sp++;
	}
	un->un_label.dkl_cksum = sum;

	return (0);

}

/*
 * Check for auxio register node
 */

int
fd_isauxiodip(dip, dipp)
	dev_info_t *dip;
	void *dipp;
{
	if (strcmp(ddi_get_name(dip), "auxio") == 0 ||
		strcmp(ddi_get_name(dip), "auxiliary-io") == 0) {
		*(dev_info_t **)dipp = dip;
		return (DDI_WALK_TERMINATE);
	}
	return (DDI_WALK_CONTINUE);
}

/*
 * Search for auxio register node, then for address property
 */

caddr_t
fd_getauxiova()
{
	dev_info_t *dip = (dev_info_t *)NULL;
	caddr_t addr;

	ddi_walk_devs(ddi_root_node(), fd_isauxiodip, (void *)&dip);
	if (dip == (dev_info_t *)NULL)
		return ((caddr_t)NULL);

	addr = (caddr_t)ddi_getprop(DDI_DEV_T_ANY,
		dip, DDI_PROP_DONTPASS, "address", 0);

	/*
	 * The device tree on some sun4c machines (SS1+) incorrectly
	 * reports the "auxiliary-io" as being word wide at an
	 * aligned address rather than byte wide at an offset of 3.
	 * Here we correct for this ..
	 */
	if (strcmp(ddi_get_name(dip), "auxiliary-io") == 0 &&
	    (((int) addr & 3) == 0))
		addr += 3;

	return (addr);
}


/*
 * set_rotational speed
 * 300 rpm for high and low density.
 * 360 rpm for medium density.
 * for now, we assume that 3rd density is supported only for Sun4M,
 * not for Clones. (else we would have to check for 82077, and do
 * specific things for the MEDIUM_DENSITY BIT for clones.
 * this code should not break CLONES.
 *
 * REMARK: there is a SOny requirement, to deselect the drive then
 * select it again after the medium density change, since the
 * leading edge of the select line latches the rotational Speed.
 * then after that, we have to wait 500 ms for the rotation to
 * stabilize.
 *
 */
static int
set_rotational_speed(struct fdctlr *fdc, int slave)
{
	int check;
	int is_medium;

	/*
	 * if we do not have a Sun4m, medium density is not supported.
	 */
	if ((fdc->c_fdtype & FDCTYPE_GLUEMASK) != FDCTYPE_SUN4M)
		return (0);

	if (slave)
		cmn_err(C, "unconsistency XXXX");
	/*
	 * if there is a change, do it, if not leave it alone.
	 *
	 * there is a change if un->un_chars->fdc_medium does not match
	 * un->un_flags & FDUNIT_MEDIUM
	 * un->un_flags & FDUNIT_MEDIUM specifies the last setting.
	 * un->un_chars->fdc_medium specifies next setting.
	 * if there is a change, wait 500ms according to Sony spec.
	 */

	is_medium = fdc->c_un[slave]->un_chars->fdc_medium;
	check = is_medium ^
		    ((fdc->c_un[slave]->un_flags & FDUNIT_MEDIUM) ? 1 : 0);

	if (check) {

		fdselect(fdc, slave, 0);
		drv_usecwait(5);
		Set_dor(fdc, MEDIUM_DENSITY, is_medium);
		if (is_medium)
		drv_usecwait(5);
		fdselect(fdc, slave, 1);	/* Sony requirement */
		FDERRPRINT(FDEP_L1, FDEM_EXEC, (C, "rotation:medium\n"));
		drv_usecwait(500000);
		fdc->c_un[slave]->un_flags ^= FDUNIT_MEDIUM;
	}
}
