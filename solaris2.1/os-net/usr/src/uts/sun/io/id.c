/*
 * Copyright (c) 1991, 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)id.c	1.22	92/09/20 SMI"

/*
 * IPI disk driver.
 *
 * Handles the following string controllers and disks:
 *	Sun Panther	VME-based IPI-2 String Controller
 *	CDC MPI PA8R2A	IPI-2 Disk
 *	CDC MPI/CM-3	String Controller
 */

#include <sys/types.h>
#include <sys/devops.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/buf.h>
#include <sys/ioctl.h>
#include <sys/uio.h>
#include <sys/fcntl.h>
#include <sys/cmn_err.h>
#include <sys/stropts.h>
#include <sys/kmem.h>

#include <sys/errno.h>
#include <sys/open.h>
#include <sys/varargs.h>
#include <sys/debug.h>
#include <sys/cpu.h>
#include <sys/autoconf.h>
#include <sys/conf.h>
#include <sys/stat.h>

#include <sys/dkio.h>
#include <sys/hdio.h>
#include <sys/dkbad.h>
#include <sys/vtoc.h>

#include <sys/map.h>
#include <sys/vmmac.h>
#include <sys/file.h>

#include <sys/syslog.h>

#include <sys/ipi_driver.h>
#include <sys/ipi3.h>
#include <sys/idvar.h>
#include <sys/ipi_error.h>

#include <sys/kstat.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>

#define	MY_MAXINT 0x7FFFFFFF
#define	MY_MAXSHORT 0x00007FFF

#define	ID_NAME "id"
#define	IOSP	KSTAT_IO_PTR(un->un_stats)

/*
 * Debugging macros
 * The DPRINTF macro can be used by setting the debug_print_level to the
 * appropriate debugging level.  The debug levels are defined by the constants
 * below.  If multiple levels need to be output, just or the values together
 * into debug_print_level.  If debug_print_line is set, the line number of
 * the debugging statement is printed out also.
 *
 */
#define	INITIALIZATION_DEBUG	0x1
#define	RECOVERY_DEBUG		0x2
#define	Q_DEBUG			0x4
#define	ID_IOCTL		0x8
#define	ID_START		0x10
#define	ID_SEND_CMD		0x20
#define	ID_INTR			0x40
#define	ID_EXCEPTIONS		0x80
#define	ID_READ_WRITE		0x100
#define	ID_ENTRY_POINTS		0x200
#define	ID_STATUS		0x400
#define	ID_ERROR		0x800
#define	ID_IOCTL_CMD		0x1000
#define	ID_DEBUG		0x2000		/* Temporary debugging flag */
#define	ID_IO_DONE		0x4000
#define	ID_STRATEGY		0x8000
#define	ID_CONFIG		0x10000
#define	ID_RECOVER1		0x20000


#define	IDDBLVL			0

#if 0
#define	IDDEBUGSVR4
#endif

#ifdef  IDDEBUGSVR4
static int id_debug_print_line = 1;
static int id_debug_print_level = IDDBLVL;

static	void bufprintf(char *fmt, ...);
#define	_PRINTF prom_printf	/* For logging to the console */
#if 0
#define	_PRINTF bufprintf	/* For logging to a buffer */
#endif

#define	DPRINTF(print_flag, args)			\
	if (id_debug_print_level & (print_flag) && id_debug_print_line) \
		_PRINTF("id.c line %d: ", __LINE__);	\
	if (id_debug_print_level & (print_flag)) {	\
		_PRINTF args;				\
	}

#define	IPI_PRINT_CMD(print_flag, args)			\
	if (id_debug_print_level & (print_flag) && id_debug_print_line) \
		_PRINTF("id.c line %d: ", __LINE__);	\
	if (id_debug_print_level & (print_flag)) {	\
		ipi_print_cmd args;			\
	}

#define	IPI_PRINT_RESP(print_flag, args)			\
	if (id_debug_print_level & (print_flag) && id_debug_print_line) \
		_PRINTF("id.c line %d: ", __LINE__);	\
	if (id_debug_print_level & (print_flag)) {	\
		ipi_print_resp args;			\
	}

#include <sys/reboot.h>
#include <sys/debug/debug.h>
/*
 * This debug routine is NOT DDI compliant and should never be delivered
 * in releasable code.
 */
static void
debug_enter(char *msg)
{
	int s;
	label_t debug_save;
	extern struct debugvec *dvec;

	if (msg)
		_PRINTF("%s\n", msg);
	if (boothowto & RB_DEBUG) {
		/* We're at splzs already */
		debug_save = curthread->t_pcb;
		(void) setjmp(&curthread->t_pcb);
		{ func_t callit = (func_t)dvec; (*callit)(); }
		curthread->t_pcb = debug_save;
	} else {
		prom_enter_mon();
	}
}

#define	DEBUG_STOP(print_flag, args)			\
	if (id_debug_print_level & (print_flag) && id_debug_print_line) \
		_PRINTF("is.c line %d: ", __LINE__);	\
	if (id_debug_print_level & (print_flag)) {	\
		debug_enter args;			\
	}

#define		MAXLINESIZE	120
#define		TRACE_SIZE	8092
#define		RED_ZONE	20

static	int	to_trace = 0;
static	char	id_trace[TRACE_SIZE + RED_ZONE];	/* Print buffer */
static	int	force_zero = 0;

static	void
bufprintf(char *fmt, ...)
{
	/* char *vsprintf(char *buf, char *fmt, va_list adx); */
	va_list adx;
	char *rval;
	int j;


	va_start(adx, fmt);

	rval = vsprintf(&id_trace[to_trace], fmt, adx);
	j = 0;
	while (id_trace[to_trace]) {
		j++;
		to_trace++;
	}
	if (j > MAXLINESIZE || id_trace[TRACE_SIZE])
		cmn_err(CE_WARN,
		"sprintf output > MAXLINESIZE");
	if (id_trace[TRACE_SIZE + RED_ZONE -1])
		cmn_err(CE_PANIC,
		"sprintf output > MAXLINESIZE + RED_ZONE");
	id_trace[to_trace] = '\n';

	if (to_trace < TRACE_SIZE - MAXLINESIZE) {
		for (j = 1; j < 79; j++) {
			if (j < 41)
				id_trace[to_trace + j] = 'E';
			if (j < 2 || j == 39 || j == 40)
				id_trace[to_trace + j] = '\n';
			if (j > 40 && id_trace[to_trace + j]) {
				id_trace[to_trace + j] = 'B';
				if (j == 78)
				    id_trace[to_trace + j] = '\n';
			}
		}

	} else {
		for (j = 1; j < MAXLINESIZE; j++) {
			if (to_trace + j >= TRACE_SIZE)
				break;
			id_trace[to_trace + j] = 'W';
			if (j < 2 || (j % 60) == 0)
				id_trace[to_trace + j] = '\n';
		}

		/*
		 * Wrap around to beginning of buffer.
		 */

		to_trace = 0;
	}

	va_end(adx);
}

#else
#define	DPRINTF(print_flag, args)
#define	IPI_PRINT_CMD(print_flag, args)
#define	IPI_PRINT_RESP(print_flag, args)
#define	DEBUG_STOP(print_flag, args)
#endif IDDEBUGSVR4

#define	alloc(type, count, flag) ((type *)kmem_zalloc((count)*sizeof (type), \
	(flag)))

#define	MAX_NIDC	5		/* Maximum number of controllers */
static struct id_ctlr id_ctlr[MAX_NIDC];	/* ctlr array */
static int nidc = MAX_NIDC;		/* maximum controller number plus 1 */
#define	NIDC_EXTEND	5		/* amount to extend pointer array by */

static struct id_unit	**id_unit;	/* pointer to unit pointer array */
static  int		nid;
#define	NID_EXTEND	8		/* number of units to extend by */

static int id_print_attr;
static int id_watch_enable = 0;		/* enable watchdog for unit status */

#define	ALIGN(x, i)	(((u_long)x + (u_long)i) & ~(u_long)(i - 1))
#define	NBLKS(n, un)	((u_int)(n) >> (un)->un_log_bshift)

#define	MAX_CMDLEN	64
#define	MAX_RESPLEN	256

/*
 * Time limits in seconds.
 */
#define	ID_TIMEOUT	20	/* time limit on commands (in seconds) */
static int id_timeout = ID_TIMEOUT;
#define	ID_REC_TIMEOUT	16	/* time limit on recovery commands (seconds) */
static int id_rec_timeout =	ID_REC_TIMEOUT;
#define	ID_DUMP_TIMEOUT	16	/* time limit on ISP-80 dump */
static int id_dump_timeout	= ID_DUMP_TIMEOUT;
#define	ID_IDLE_TIME	10	/* wait time for ctlr to go idle */
static int id_idle_time =	ID_IDLE_TIME;
#define	ID_RST_TIMEOUT	45	/* wait time for controller reset */
static int id_rst_timeout =	ID_RST_TIMEOUT;
static int id_poll_timeout =	ID_POLL_TIMEOUT;	/* see idvar.h */
/*
 * Maximum number of commands that can be outstanding to controllers which
 * do not sort to attempt to optimize seek distance.
 */
#define	MAX_UNSORTED	4	/* maximum outstanding cmds if no seek alg */

/*
 * ID_MAX_PARMS = maximum number of attribute parameters that shall be
 * requested per attribute command.  (The controller may have a lower
 * restriction.)
 */
#define	ID_MAX_PARMS	16
#define	ID_RESP_PER_CTLR	4	/* allocated responses per ctrl */

/*
 * Maximum byte count for an I/O operation.
 */
#define	ID_MAXPHYS	(63 * 1024)

/*
 * Definitions for watchdog routines
 */
#define	ID_WATCH_TIME	17	/* seconds between watchdog runs */
#define	ID_MAX_IDLE	(2*ID_WATCH_TIME)
static int id_watch_time = ID_WATCH_TIME;
static int id_max_idle = ID_MAX_IDLE;
				/* maximum idle time for online device */
/*
 * Table for handling response.
 */
struct ipi_err_table {
	char	et_byte;	/* byte in parameter (ID is byte 0) */
	u_char	et_mask;	/* mask to apply or parameter ID */
	u_long	et_flags;	/* error code */
	char	*et_msg;	/* message to print */
};
#define	et_parmid et_mask	/* mask doubles as parameter ID for byte 0 */

static char	id_watch_started;

#define	b_cylin	b_resid		/* cylinder number for disksort */



static int _init(void);
static int id_print(dev_t dev, char *str);
static int idopen(dev_t *dev_p, int flag, int otyp, cred_t *cred_p);
static int idclose(dev_t dev, int flag, int otyp, cred_t *cred_p);
static int idstrategy(struct buf *bp);
static int iddump(dev_t dev, caddr_t addr, daddr_t blkno, int nblk);
static int idread(dev_t dev, struct uio *uio, cred_t *cred_p);
static int idwrite(dev_t dev, struct uio *uio, cred_t *cred_p);

int id_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result);
static dev_info_t *id_get_dev_info(dev_t dev, int devtype);
static int idioctl(dev_t dev, int cmd, int arg, int flag,
	cred_t *cred_p, int *rval_p);

static void id_intr(caddr_t intr_arg);  /* XXX almost same */
static int id_start(struct id_unit *un); /* XXX same as earlier id_start */

static int  id_prop_op(dev_t dev, dev_info_t *dip,
	ddi_prop_op_t prop_op, int mod_flags,
	char *name, caddr_t valuep, int *lengthp);

static id_init_ctlr(dev_info_t dip, int reg, int ctlr, int mode);
static int id_attr_vendor(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t cp);
static int id_attr_port(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t cp);
static int id_ctlr_conf(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t cp);
static int id_ctlr_reconf(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t cp);
static int id_set_ctlr_reconf(struct ipiq *q, int parm_id, u_char *parm,
	int len, caddr_t cp);
static int id_ctlr_fat_attr(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t cp);
static void id_init_unit(struct id_unit *un, int mode);
static id_findfac(dev_info_t dip, int unit, struct id_ctlr *c, int mode,
	int flag);
static int id_attr_physdk(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t unp);
static int id_attr_physdk_cm3(struct ipiq *q, int parm_id, u_char *parm,
	int len, caddr_t unp);
static int id_attr_nblks(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t unp);
static int id_phys_bsize(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t unp);
static int id_log_bsize(struct ipiq *q, int parm_id, u_char *parm, int len,
	caddr_t unp);
static int idrestart(caddr_t arg);
static void id_build_rdwr(struct ipiq *q, struct id_unit *un, daddr_t blkno,
	int nblks);
static int id_send_cmd(struct ipiq *q, long flags, int mode);
static void id_cmd_intr(register struct ipiq *q);
static void idasync(register struct ipiq *q);
static int id_error(struct ipiq *q, struct id_ctlr *c, struct id_unit *un,
	int code, int flags, char *msg, u_char *parm);
static daddr_t id_map(u_int minor_dev, daddr_t blkno, daddr_t nblk);
static void id_minphys(struct buf *bp);
static int id_cond_succ(struct id_unit *un, int code, int flags, int parm_pos,
	int paraval);
static int id_mch_exc(struct id_unit *un, int code, int flags, int parm_pos,
	int paraval);
static int id_altport(struct id_unit *un, int code, int flags, int parm_pos,
    int paraval);
static int id_mpioctl_sflags(struct id_unit *un, struct dk_mpflags *pmpflags);
static int id_mpioctl_sstate(struct id_unit *un, struct dk_smpstate *psstate);
static int id_reinit_drive(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_test_missing(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_ping_ctlr(struct id_ctlr *c, struct dk_mpcmd *pcmd);
static int id_ping_drive(struct id_unit *un);
static int id_ctlr_reset(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_fac_reset(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_fac_abort(struct id_unit *un, int opmod, int id, int parm);
static int id_abort_cmds(struct id_unit *un, int flags, int opmod, int id,
    int parm);
static int id_release(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_reserve(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_multiport_no(struct id_unit *un, struct dk_mpcmd *pcmd);
static int id_mpioctl_cmd(struct id_ctlr *c, struct id_unit *un,
    struct dk_mpcmd *pcmd);
static int id_ioctl_cmd(struct id_unit *un, struct hdk_cmd *com);
static int islabel(struct id_unit *un, register struct dk_label *l);
static int ck_cksum(register struct dk_label *l);
static int uselabel(register struct id_unit *un, register struct dk_label *l);
static int id_rdwr(register struct id_unit *un, register struct buf *bp,
    daddr_t block, long ipi_flags, int opcode);
static int id_format(register struct id_unit *un, daddr_t first_block,
    int nblocks, int opmod);
static int id_rdwr_deflist(register struct id_unit *un, register struct buf *bp,
    int opmod);
static int id_respx(struct ipiq *q, int id, struct respx_parm *rp, int len,
    struct buf *bp);
static int id_deflist_parmlen(struct ipiq *q, int id, struct parmlen_parm *rp,
    int len, struct buf *bp);
static int id_realloc(register struct id_unit *un, daddr_t first_block,
    int nblocks, int opmod);
static struct ipiq *id_build_attr_cmd(struct id_ctlr *c, struct id_unit *un,
    register struct ipi_resp_table *rt, int (*callback)());
static struct ipiq *id_build_set_attr_cmd(struct id_ctlr *c, struct id_unit *un,
    register struct ipi_resp_table *rtp, int (*callback)());
static void id_printerr(struct ipiq *q, char *msg);
static void id_watch(void);
static void id_watch_intr(struct ipiq *q);
static int id_error_parse(register struct ipiq *q,
    struct ipi_err_table *err_table, int (*fcn)(), struct id_ctlr *c,
    struct id_unit *un, register int flags);
static void id_missing_req(register struct ipiq *q);
static void id_recover_idle(caddr_t);
static int id_recover(register struct id_ctlr *c, register struct id_unit *un);
static int id_recover_start(caddr_t arg);
static void id_recover_intr(register struct ipiq *q);
static void id_recover_ctlr(struct id_ctlr *c, int code);
static void id_retry(struct ipiq *q);
static void id_q_retry(struct ipiq *q);
static int id_kmem_realloc(caddr_t *pp, u_int oldsize, u_int newsize);
static void id_update_map(struct id_unit *un);
static void id_readback(struct ipiq *q);
static int id_write_label_from_vtoc(struct id_unit *, struct vtoc *);
static void id_build_user_vtoc(struct id_unit *, struct vtoc *);

/*
 * Device driver ops vector
 */

static struct cb_ops id_cb_ops = {

	idopen,			/* open */
	idclose,		/* close */
	idstrategy,		/* strategy */
	id_print,		/* print */
	iddump,			/* dump */
	idread,			/* read */
	idwrite,		/* write */
	idioctl,		/* ioctl */
	nodev,			/* devmap */
	nodev,			/* mmap */
	nodev,			/* segmap */
	nochpoll,		/* poll */
	id_prop_op,		/* cb_prop_op */
	0,			/* streamtab */
	D_NEW|D_MP		/* Driver compatibility flag */
};


static int id_identify(dev_info_t *dip);
static int id_probe(dev_info_t *dip);
static int id_attach(dev_info_t *dip, ddi_attach_cmd_t cmd);

static struct dev_ops id_ops = {

	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt */
	id_info,		/* get_dev_info */
	id_identify,		/* identify */
	id_probe,		/* probe */
	id_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	&id_cb_ops,		/* driver operations */
	0			/* bus operations */
};

static struct driver_minor_data {
	char	*name;
	int	minor;
	int	type;
} id_minor_data[] = {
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
 * This is the loadable module wrapper: "module configuration section".
 */
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;


/*
 * Module linkage information for the kernel.
 */
/* info from conf.c */
static struct modldrv modldrv = {
	&mod_driverops,	/* Type of module.  This one is a driver */
	"IPI Disk Controller",	/* Name of the module */
	&id_ops,	/* driver ops */
};


static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

/* For IPI 'library' routines */

static char _depends_on[] = "drv/pn drv/ipi3sc";
static int module_keepcnt = 1; /* can't unload for now */

/*
 * This is the module initialization routine.
 */
/*ARGSUSED2*/
static int
_init(void)
{
	return (mod_install(&modlinkage));
}
static int
_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}
static int
_fini(void)
{
	if (module_keepcnt != 0)
		return (EBUSY);
	return (mod_remove(&modlinkage));
}

/*
 * Static Local data
 */

static struct ipi_resp_table port_id_table[] = {
	/* parm-id	minimum-len			function */
	ATTR_MULTI_PORT, sizeof (struct multiport_parm),	id_attr_port,
	0,		0,				NULL,
};

static struct ipi_resp_table vendor_id_table[] = {
	/* parm-id	minimum-len			function */
	ATTR_VENDOR,	28,				id_attr_vendor,
	0,		0,				NULL,
};

static struct ipi_resp_table ctlr_conf_table[] = {
	/* parm-id	minimum-len			function */
	ATTR_ADDR_CONF,	sizeof (struct addr_conf_parm),	id_ctlr_conf,
	ATTR_SLVCNF_BIT, sizeof (struct reconf_bs_parm), id_ctlr_reconf,
	ATTR_FAC_ATTACH, 0,				id_ctlr_fat_attr,
	0,		0,				NULL
};

static struct ipi_resp_table ctlr_set_conf_table[] = {
	/* parm-id	minimum-len			function */
	ATTR_SLVCNF_BIT, sizeof (struct reconf_bs_parm), id_set_ctlr_reconf,
	0,		0,				NULL
};


static struct ipi_resp_table attach_resp_table[] = {
	/* parm-id	minimum-len			function */
	ATTR_PHYSDK,	sizeof (struct physdk_parm),	id_attr_physdk,
	ATTR_PHYS_BSIZE, sizeof (struct physbsize_parm), id_phys_bsize,
	ATTR_LOG_BSIZE,	sizeof (struct datbsize_parm),	id_log_bsize,
	ATTR_LOG_GEOM,	sizeof (struct numdatblks_parm), id_attr_nblks,
	0,		0,		NULL
};


static struct ipi_resp_table id_deflist_table[] = {
	/* parm-id	minimum-len			function */
	RESP_EXTENT,	sizeof (struct respx_parm),	id_respx,
	ATTR_PARMLEN,	sizeof (struct parmlen_parm),	id_deflist_parmlen,
	0,		0,		NULL
};


/*
 * Constant used to determine equivalent facility parameters from
 * the slave parameter ID.  The facility ID is always 0x10 more.
 */
#define	IPI_FAC_PARM	0x10

/*
 * Macros to initialize table.  Used by IPI_ERR_TABLE_INIT
 */
#define	IPI_ERR_PARM(sid, fid, flags, msg) \
	{ 0,		(sid),		(flags), 	(msg) },
#define	IPI_ERR_BIT(byte, bit, flags, msg) \
	{ (byte),	1<<(bit),	(flags),	(msg) },

static struct ipi_err_table ipi_err_table[] = {
	IPI_ERR_TABLE_INIT()
	{ 0, 		0, 		0,		NULL }
};

static struct ipi_err_table ipi_cond_table[] = {
	IPI_COND_TABLE_INIT()
	{ 0, 		0, 		0,		NULL }
};

static struct opcode_name {
	u_char	opcode;
	char	*name;
} opcode_name[] = {
	{ IP_NOP,		"no-op",	},
	{ IP_ATTRIBUTES,	"Attributes"	},
	{ IP_REPORT_STAT,	"Report Status"	},
	{ IP_PORT_ADDR,		"Port Address " },
	{ IP_ABORT,		"Abort"		},
	{ IP_READ,		"read"		},
	{ IP_WRITE,		"write"		},
	{ IP_FORMAT,		"format"	},
	{ IP_READ_DEFLIST,	"read defects list"	},
	{ IP_WRITE_DEFLIST,	"write defect list"	},
	{ IP_SLAVE_DIAG,	"Slave Diagnostics"	},
	{ IP_READ_BUF,		"Read Buffer"	},
	{ IP_WRITE_BUF,		"Write Buffer"	},
	{ IP_POS_CTL,		"Position Control"	},
	{ IP_REPORT_POS,	"Report Position"	},
	{ IP_REALLOC,		"reallocate"	},
	{ IP_ALLOC_RESTOR,	"allocate restore"	},
	{ IP_DIAG_CTL,		"diag ctl"	},
	{ 0xff,			"async rupt"	},
	{ 0,			NULL		}	/* table end */
};

/*
 * Given the device number, return the devinfo pointer
 * or the instance number.  Note: this routine must be
 * successful on DDI_INFO_DEVT2INSTANCE even before attach.
 */
/* ARGSUSED */
int
id_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev = (dev_t) arg;
	register int instance;
	struct id_unit *un;

	instance = ID_INST(dev);

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (instance >= nid)
			return (DDI_FAILURE);
		if (!(un = id_unit[instance]))
			return (DDI_FAILURE);
		*result = (void *) un->un_dip;
		return (DDI_SUCCESS);

	case DDI_INFO_DEVT2INSTANCE:
		*result = (void *)instance;
		return (DDI_SUCCESS);

	default:
		return (DDI_FAILURE);
	}
}

/*
 * property operation routine.  return the number of blocks for the partition
 * in question or forward the request to the property facilities.
 */

static int
id_prop_op(dev_t dev, dev_info_t *dip,
	ddi_prop_op_t prop_op, int mod_flags,
	char *name, caddr_t valuep, int *lengthp)
{
	int nblocks, length, km_flags;
	caddr_t buffer;
	struct id_unit *un;
	int instance;

	if (strcmp(name, "nblocks") == 0) {
		if ((instance = ID_INST(dev)) >= nid) {
			cmn_err(CE_WARN, "id_prop_op: instance 0x%x doesn't "
			    "exist dev_t 0x%x", instance, dev);
			return (DDI_PROP_NOT_FOUND);
		}
		if (!(un = id_unit[instance]) ||
		    !(un->un_flags & ID_UN_PRESENT)) {
			cmn_err(CE_WARN, "id_prop_op: instance = 0x%x. "
			    "invalid unit struct 0x%x or un_dip doesn't exist. "
			    "or invalid geom on unit.  dev_t 0x%x", instance,
			    un, dev);
			return (DDI_PROP_NOT_FOUND);
		}
		nblocks = (int)un->un_lpart[ID_LPART(dev)].un_map.dkl_nblk;

		/*
		 * get caller's length; set return length.
		 */
		length = *lengthp;		/* Get callers length */
		*lengthp = sizeof (int);		/* Set callers length */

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

			if (mod_flags & DDI_PROP_CANSLEEP)
				km_flags = KM_SLEEP;

			buffer = (caddr_t)kmem_alloc((size_t)sizeof (int),
			    km_flags);
			if (buffer == NULL)  {
				cmn_err(CE_WARN, "id%d: no mem for property",
				    ddi_get_instance(un->un_dip));
				return (DDI_PROP_NO_MEMORY);
			}
			*(caddr_t *)valuep = buffer; /* Set caller's buf ptr */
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

	/* not mine.  pass it on.  */
	return (ddi_prop_op(dev, ddi_get_parent(dip), prop_op, mod_flags,
	    name, valuep, lengthp));
}

/*
 * Autoconfiguration Routines
 */

static int
id_identify(dev_info_t *dev)
{
	char *name = ddi_get_name(dev);

	if (strcmp(name, ID_NAME) == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}

/*
 * Determine existence of a drive.  Called at load time only.
 */
static int
id_probe(dev_info_t *dip)
{
	extern void *ipi_lkarg;
	struct	id_ctlr	*c;
	int	unit;
	int	csf;	/* IPI device (channel/slave/fac) number */
	int 	ctlr;	/* slave (string controller) number */
	dev_info_t *pdip;	/* Parents dev_info */

	pdip = ddi_get_parent(dip);
	csf = (int) ddi_get_driver_private(dip);
	ctlr = IPI_SLAVE(csf);
	c = &id_ctlr[ctlr];

	DPRINTF(ID_CONFIG, ("id_probe: IPI csf=0x%x\n", csf));

	/*
	 * Let's do th rest of the work initializing the controller. This
	 * should be done in the ipi3sc node, but it was too difficult to
	 * figure out how to do this in the time alloted (RAZ).
	 *
	 * Make sure init_ctlr is called once per ctlr.
	 */
	mutex_enter(&ipi_lock);
	if (c->c_ipi_addr == NULL) {
		/*
		 * Slave Address should be in parent's private data
		 */
		int slv = (int) ddi_get_driver_private(pdip);
		DPRINTF(ID_CONFIG, ("id_probe: look for slave @ %x\n", slv));
		cv_init(&c->c_cw, "c_cw", CV_DRIVER, ipi_lkarg);
		sema_init(&c->c_iosema, 1, "c_iosema", SEMA_DRIVER, ipi_lkarg);
		if (!id_init_ctlr(pdip, slv, ctlr, ID_ASYNCHWAIT)) {
			DPRINTF(ID_CONFIG, ("id_probe: no slave\n"));
			c->c_ipi_addr = NULL;
			cv_destroy(&c->c_cw);
			sema_destroy(&c->c_iosema);
			mutex_exit(&ipi_lock);
			return (DDI_PROBE_FAILURE);
		}
		DPRINTF(ID_CONFIG, ("id_probe: found slave\n"));
	}
	mutex_exit(&ipi_lock);

	unit = ID_MAKE_UNIT(IPI_CHAN(csf), IPI_SLAVE(csf), IPI_FAC(csf));
	/*
	 * Configure online drive
	 */
	if (id_findfac(dip, unit, c, ID_ASYNCHWAIT, 0)) {
		/*
		 * XXX: Actually, should be DDI_PROBE_PARTIAL(?)
		 */
		return (DDI_PROBE_FAILURE);
	}

	/*
	 * If we make it here, the controller is there, the device is there,
	 * so return success.
	 */
	return (DDI_PROBE_SUCCESS);
}

/*ARGSUSED*/
static int
id_attach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{
	struct driver_minor_data *dmdp;
	struct id_unit *un;
	int instance;

	instance = ddi_get_instance(dip);

	for (dmdp = id_minor_data; dmdp->name != NULL; dmdp++) {
		if (ddi_create_minor_node(dip, dmdp->name, dmdp->type,
		    (instance << 3) | dmdp->minor,
		    DDI_NT_BLOCK_CHAN, NULL) == DDI_FAILURE) {
			ddi_remove_minor_node(dip, NULL);
			return (DDI_FAILURE);
		}
	}
	if (instance < nid) {
		un = id_unit[instance];
		un->un_flags |= ID_ATTACHED;
	}

	if (un->un_stats == (struct kstat *) 0) {
		un->un_stats = kstat_create("id", instance, NULL, "disk",
		    KSTAT_TYPE_IO, 1, 0);
		if (un->un_stats) {
			kstat_install(un->un_stats);
		}
	}

	/*
	 * Add a zero-length attribute to tell the world we support
	 * kernel ioctls (for layered drivers)
	 */
	(void) ddi_prop_create(DDI_DEV_T_NONE, dip, DDI_PROP_CANSLEEP,
	    DDI_KERNEL_IOCTL, NULL, 0);

	/*
	 * report the existance of this device.
	 */
	ddi_report_dev(dip);

	/*
	 * Print out the disk description.
	 */
	cmn_err(CE_CONT, "?id%d:	<%s>\n", instance, un->un_asciilabel);
	return (DDI_SUCCESS);
}

/*
 * Initialize controller if it is present.
 * Called by id_probe.
 *
 * Returns non-zero if controller is present.
 *
 * Called with ipi_lock held.
 */
static int
id_init_ctlr(
	dev_info_t dip,		/* This ctlr's dip */
	int	csf,		/* IPI device (channel/slave/fac) number */
	int	ctlr,		/* slave (string controller) number */
	int	mode)		/* ID_SYNCH or ID_ASYNCWAIT */
{
	register struct id_ctlr	*c;

	ASSERT(mode != ID_ASYNCH);
	c = &id_ctlr[ctlr];

	c->c_dip = dip;
	c->c_flags |= IE_INIT_STAT;		/* the status is unknown */
	c->c_fac_flags = (1 << IDC_NUNIT) - 1;	/* assume all facilities */
	c->c_ipi_addr = csf;
	c->c_ctype = DKC_UNKNOWN;
	c->c_max_q = 1;		/* temporarily limit to one cmd at a time */
	c->c_max_q_len = MY_MAXINT; /* temp */
	c->c_max_parms = 1;
	c->c_ctlr = ctlr;

	if (ipi_device(csf, 0, 0, idasync, id_recover_ctlr, (caddr_t)c)) {
		return (0);	/* channel not present */
	}

	c->c_recover.rec_history = 0;
	c->c_recover.rec_state = IDR_RST_CTLR1;
	c->c_recover.rec_substate = 0;
	if (mode == ID_SYNCH)
		c->c_recover.rec_flags = IP_SYNC | IP_NO_RETRY;
	else
		c->c_recover.rec_flags = IP_NO_RETRY;

	(void) id_recover(c, (struct id_unit *)NULL);

	if (mode == ID_ASYNCHWAIT) {
		while (c->c_flags & IE_RECOVER)
			cv_wait(&c->c_cw, &ipi_lock);
	}

	DPRINTF(INITIALIZATION_DEBUG,
	    ("id_init_ctlr: woke up from sleep. mode = "
	    "0x%x == 0x%x\n", mode, ID_ASYNCHWAIT));

	if (c->c_recover.rec_state != IDR_NORMAL) {
		return (0);
	}

	/*
	 * Allocate enough command and response packets.
	 */
	if (ipi_alloc(csf, c->c_max_q, (int)c->c_rw_cmd_len, IPI_MUST_ALLOC)
	    == 0 || ipi_alloc(csf, ID_RESP_PER_CTLR, (int)c->c_max_resplen,
	    IPI_MUST_ALLOC) == 0) {
		return (0);
	}

	(void) ipi_timeout(csf, id_timeout);

	return (IPI_NSLAVE);		/* number of slaves */
}

/*
 * Inspect vendor ID parameter, and set controller type.
 */
/* ARGSUSED */
static int
id_attr_vendor(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x50) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	cp)		/* pointer id_ctlr structure */
{
	register struct vendor_parm *vp;
	register struct id_ctlr *c = (struct id_ctlr *)cp;

	vp = (struct vendor_parm *) parm;

	/*
	 * Set command packet length for controllers which don't require
	 * the transfer notification parameter.
	 */
	c->c_rw_cmd_len = sizeof (struct ipi_rdwr_cmd) - sizeof (u_short);
	c->c_max_parms = ID_MAX_PARMS;
	/*
	 * Set controller type based on manufacturer and model.
	 */
	if (strncmp(vp->manuf, "MPI/CM-3", 8) == 0) {
		c->c_ctype = DKC_CDC_9057;
		c->c_flags |= ID_CTLR_VERIFY;
		c->c_max_parms = 1;
	} else if (strcmp(vp->manuf, "IntelliStor") == 0 &&
	    strcmp(vp->model, "Model 00") == 0 &&
	    strcmp((char *)vp->rev, "R001") == 0) {
		c->c_ctype = DKC_FJ_M1060;	/* FJ/Intellistor */
		c->c_flags |= ID_CTLR_VERIFY;
	} else if (strncmp(vp->manuf, "SUNMICRO", 8) == 0 &&
	    strncmp(vp->model, "PANTHER", 7) == 0) {
		c->c_ctype = DKC_SUN_IPI1;	/* Panther */
		/*
		 * Set flag indicating this controller has enough
		 * sense to schedule requests based on head position.
		 */
		c->c_flags |= ID_SEEK_ALG;
		c->c_rw_cmd_len =
		    sizeof (struct ipi_rdwr_cmdx) - sizeof (u_short);
		c->c_max_parms = 1;
		/*
		 * Early versions of Panther don't support the slave
		 * reconfiguration parameter.
		 */
		if (vp->rev[3] == 0)
			c->c_flags |= ID_NO_RECONF;
		/*
		 * At least Rev 6. versions have a problem
		 * running out of rqes, so try and limit
		 * the max commands below what it reports.
		 * Unfortunately, it we don't set this
		 * value until later, so we have to use
		 * a special flag.
		 */
		if (vp->rev[3] <= 6) {
			c->c_flags |= ID_LIMIT_CMDS;
		}
	} else {
		c->c_ctype = DKC_UNKNOWN;
		cmn_err(CE_WARN, "?idc%d: unknown ctlr vendor id: "
		    "manuf '%s' model '%s'", ddi_get_instance(c->c_dip),
		    vp->manuf, vp->model);
	}
}

/*
 * Handle multi port parameter for drive.
 */
static int
id_attr_port(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x5e) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	cp)		/* pointer id_ctlr structure */
{
	register struct id_ctlr *c = (struct id_ctlr *)cp;
	register struct id_unit *un = (struct id_unit *)q->q_dev;
	register struct multiport_parm *mpp = (struct multiport_parm *) parm;

	cmn_err(CE_CONT, "?id_attr_port: id%d, ports =%x\n",
	    ddi_get_instance(un->un_dip), mpp->no_of_ports);
}


/*
 * Handle addressee configuration parameter for controller.
 */
/* ARGSUSED */
static int
id_ctlr_conf(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x65) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	cp)		/* pointer id_ctlr structure */
{
	register struct id_ctlr *c = (struct id_ctlr *)cp;
	register struct addr_conf_parm *acp = (struct addr_conf_parm *) parm;

	c->c_max_cmdlen = acp->ac_max_cmdlen;
	c->c_max_resplen = acp->ac_max_resplen;
	c->c_max_q = (acp->ac_max_queue > 0) ? acp->ac_max_queue : MY_MAXSHORT;
	c->c_max_q_len = (acp->ac_cmdbufsize > 0) ?
	    acp->ac_cmdbufsize : MY_MAXINT;
	/*
	 * If ID_LIMIT_CMDS is set, then limit
	 * commands lower than amount above (by how much?)
	 */
	if (c->c_flags & ID_LIMIT_CMDS) {
		if (c->c_max_q > 16) {
			c->c_max_q = 16;
		}
	}
}

/*
 * Handle slave reconfiguration (bit fields) parameter for controller.
 */
/* ARGSUSED */
static int
id_ctlr_reconf(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x6e) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	cp)		/* pointer id_ctlr structure */
{
	register struct id_ctlr *c = (struct id_ctlr *)cp;
	register struct reconf_bs_parm *rp = (struct reconf_bs_parm *) parm;

	if (rp->sr_seek_alg)
		c->c_flags |= ID_SEEK_ALG;
	c->c_reconf_bs_parm = *rp;
}

/*
 * Handle setting of slave reconfiguration (bit fields) parameter for ctlr.
 */
/* ARGSUSED */
static int
id_set_ctlr_reconf(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x6e) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	cp)		/* pointer id_ctlr structure */
{
	register struct id_ctlr *c = (struct id_ctlr *)cp;
	register struct reconf_bs_parm *rp;

	rp = &c->c_reconf_bs_parm;	/* point to copy in ctlr struct */

	rp->sr_inh_resp_succ = 0;
	rp->sr_inh_ext_substat = 0;
	rp->sr_tnp_req = 1;
	rp->sr_inh_slv_msg = 0;		/* enable slave messages */
	rp->sr_dis_cl1x = 0;		/* enable class 1 transitions */
	*(struct reconf_bs_parm *)parm = *rp;	/* set parm */
	return (0);
}

/*
 * Handle facilities attached parameter for controller.
 */
/* ARGSUSED */
static int
id_ctlr_fat_attr(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x6e) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	cp)		/* pointer id_ctlr structure */
{
	struct id_ctlr	*c = (struct id_ctlr *)cp;
	struct fat_parm *fp = (struct fat_parm *)parm;
	int		flags = 0;

	for (; len >= sizeof (*fp); fp++, len -= sizeof (*fp))
		flags |= 1 << fp->fa_addr;
	c->c_fac_flags = flags;
}


/*
 * Initialize unit by taking status and reading label via recovery procedure.
 */
static void
id_init_unit(struct id_unit *un, int mode)
{
	/*
	 * reset most flags.
	 */

	un->un_flags = (un->un_flags & IE_INIT_STAT) | IE_RECOVER;
	un->un_recover.rec_history = 0;
	un->un_recover.rec_state = IDR_STAT_UNIT;
	un->un_recover.rec_substate = 0;
	if (mode == ID_SYNCH)
		un->un_recover.rec_flags = IP_SYNC;
	else
		un->un_recover.rec_flags = 0;
	(void) id_recover(un->un_ctlr, un);
	if (mode == ID_ASYNCHWAIT) {
		while (un->un_flags & IE_RECOVER)
			cv_wait(&un->un_ctlr->c_cw, &ipi_lock);
	}
}

static int
id_findfac(
	dev_info_t	dip,
	int		unit,
	struct id_ctlr	*c,
	int		mode,
	int		flag)
{
	struct id_unit	*un;
	int		ctlr;		/* controller number */
	int		fac;		/* facility number */
	int		csf;		/* IPI channel/slave/facility address */
	int		instance;

	instance = ddi_get_instance(dip);
	ctlr = c->c_ctlr;

	/*
	 * Make sure we have enough unit pointers.
	 */
	if (instance >= nid) {
		if (flag)
			return (ENXIO);
		if (id_kmem_realloc((caddr_t *)&id_unit,
				(u_int)nid * sizeof (struct id_unit *),
				((u_int)instance + NID_EXTEND)
					* sizeof (struct id_unit *)))
			return (ENOMEM);
		nid = instance + NID_EXTEND;
	}

	/*
	 * Allocate unit structure.
	 */
	if ((un = id_unit[instance]) == NULL) {
		un = alloc(struct id_unit, 1, flag? KM_NOSLEEP: KM_SLEEP);
		if (!un)
			return (ENOMEM);
		un->un_unit = ID_CSF_PRINT(unit);
	}

	fac = ID_FAC(unit);
	csf = ID_CSF(unit);

	if (un->un_lbuf == NULL) {
		un->un_lbuf = getrbuf(flag? 0 : 1);
		if (!un->un_lbuf)
			return (ENOMEM);
	}
	if (un->un_lp == NULL) {
		un->un_lp = (struct dk_label *)
			kmem_zalloc(DEV_BSIZE, (flag)? KM_NOSLEEP: KM_SLEEP);
		if (!un->un_lp)
			return (ENOMEM);
	}

	if (!flag)
		mutex_enter(&ipi_lock);
	id_unit[instance] = un;
	un->un_ipi_addr = csf;
	un->un_flags |= IE_INIT_STAT;		/* suppress offline messages */
	c->c_unit[fac] = un;
	un->un_ctlr = c;
	un->un_dip = dip;

	/*
	 * Get attributes and label.
	 */
	DPRINTF(ID_CONFIG, ("id_findfac: look for 0x%x\n", csf));

	(void) id_init_unit(un, mode);

	if ((un->un_flags & ID_UN_PRESENT) == 0 && flag == 0) {
		DPRINTF(ID_CONFIG, ("id_findfac: 0x%x not there\n", csf));
		c->c_unit[fac] = NULL;
		un->un_ipi_addr = -1;
		un->un_ctlr = NULL;
		id_unit[instance] = NULL;
		if (!flag)
			mutex_exit(&ipi_lock);
		freerbuf(un->un_lbuf);
		kmem_free((caddr_t) un->un_lp, DEV_BSIZE);
		kmem_free((caddr_t)un, sizeof (struct id_unit));
		return (ENXIO);
	} else if (flag == 0) {
		mutex_exit(&ipi_lock);
	}
	DPRINTF(ID_CONFIG, ("id_findfac: 0x%x exists\n", csf));
	return (0);
}

/*
 * Inspect Physical disk configuration parameter - set unit geometry.
 */
/* ARGSUSED */
static int
id_attr_physdk(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x5f) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	unp)		/* pointer to id_unit structure */
{
	register struct id_unit *un = (struct id_unit *)unp;
	register struct physdk_parm *pp = (struct physdk_parm *)parm;
	register struct dk_geom *g = &un->un_g;

	if (un->un_ctlr->c_ctype == DKC_CDC_9057)
		return (id_attr_physdk_cm3(q, parm_id, parm, len, unp));
	g->dkg_pcyl = pp->pp_last_cyl + 1; /* number of physical cyls */
	g->dkg_ncyl = pp->pp_last_cyl;		/* allow one alternate */
	g->dkg_acyl = 1;
						/* alternate cylinders */
	g->dkg_bcyl = 0;			/* beginning cylinder */
	g->dkg_nhead = pp->pp_nheads;		/* tracks per cylinder */

	/*
	 * rot/min = 60 sec/min * 1000000 usec/sec  /  usec/rot
	 * 	but try not to divide by zero.
	 */
	if (pp->pp_rotper > 0)
		g->dkg_rpm = 60 * 1000000 / pp->pp_rotper;
	else
		g->dkg_rpm = 3600;		/* reasonable default */
	return (0);
}

/*
 * Inspect Physical disk configuration parameter - set unit geometry.
 *	This version just for CDC CM-3 which has non-standard layout.
 */
/* ARGSUSED */
static int
id_attr_physdk_cm3(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x5f) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	unp)		/* pointer to id_unit structure */
{
	register struct id_unit *un = (struct id_unit *)unp;
	register struct physdk_parm_cm3 *pp = (struct physdk_parm_cm3 *)parm;
	register struct dk_geom *g = &un->un_g;

	g->dkg_pcyl = pp->pp_last_cyl + 1; /* number of physical cyls */
	g->dkg_ncyl = pp->pp_last_cyl;		/* allow one alternate */
	g->dkg_acyl = 1;
						/* alternate cylinders */
	g->dkg_bcyl = 0;			/* beginning cylinder */
	g->dkg_nhead = pp->pp_nheads;		/* tracks per cylinder */

	/*
	 * rot/min = 60 sec/min * 1000000 usec/sec  /  usec/rot
	 * 	but try not to divide by zero.
	 */
	if (pp->pp_rotper > 0)
		g->dkg_rpm = 60 * 1000000 / pp->pp_rotper;
	else
		g->dkg_rpm = 3600;		/* reasonable default */
	return (0);
}

/*
 * Inspect Logical Geometry parameter - get logical blocks per track.
 *	The geometry should be already set from the physical disk configuration
 *	parameter, so doublecheck with this parameter.
 */
/* ARGSUSED */
static int
id_attr_nblks(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x5f) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	unp)		/* pointer to id_unit structure */
{
	register struct id_unit *un = (struct id_unit *)unp;
	register struct numdatblks_parm *pp = (struct numdatblks_parm *)parm;
	register struct dk_geom *g = &un->un_g;
	int	i;
	int	instance = ddi_get_instance(un->un_dip);

	g->dkg_nsect = pp->bpertrk;	/* number of blocks per track */
	un->un_first_block = pp->strtadr;
	if (pp->strtadr != 0) {
		cmn_err(CE_WARN, "id%d: warning: starting block address "
		    "nonzero: %d", instance, pp->strtadr);
	}
	if (pp->bpertrk == 0) {
		cmn_err(CE_WARN, "id%d: zero blocks per track", instance);
		return;
	}
	i = pp->bpercyl / pp->bpertrk;		/* tracks per cylinder */
	if (i != g->dkg_nhead) {
		cmn_err(CE_WARN, "id%d: inconsistent geometry: "
		    "blk/cyl %d blk/trk %d heads %d",
		    instance, pp->bpercyl, pp->bpertrk,
		    g->dkg_nhead);
	}
	if (pp->bpercyl == 0) {
		cmn_err(CE_WARN, "id%d: zero blocks per cylinder",
		    instance);
		return;
	}
	i = pp->bperpart / pp->bpercyl;		/* cylinder count */
	/* NNN i is int, g->dkg_pcyl is unsigned short. so added a cast */
	if (i > (u_int)g->dkg_pcyl) {
		cmn_err(CE_WARN, "id%d: inconsistent geometry: "
		    "tot blks %d blks/cyl %d pcyl %d",
		    instance, pp->bperpart, pp->bpercyl, g->dkg_pcyl);
		g->dkg_pcyl = MIN(i, (u_int)g->dkg_ncyl);
		g->dkg_ncyl = g->dkg_pcyl - g->dkg_acyl;
		cmn_err(CE_WARN, "id%d: setting pcyl %d ncyl %d acyl %d",
			instance, g->dkg_pcyl, g->dkg_ncyl, g->dkg_acyl);
	}
}


/*
 * Handle parameter:  Size of disk physical blocks.
 */
/* ARGSUSED */
static int
id_phys_bsize(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x5f) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	unp)		/* pointer to id_unit structure */
{
	register struct id_unit *un = (struct id_unit *)unp;
	register struct physbsize_parm *pp = (struct physbsize_parm *)parm;

	if ((un->un_phys_bsize = pp->pblksize) > 0)
		un->un_flags |= ID_FORMATTED;
}

/*
 * Handle parameter:  Size of disk logical blocks.
 */
/* ARGSUSED */
static int
id_log_bsize(
	struct ipiq	*q,
	int	parm_id,	/* parameter ID (0x5f) */
	u_char	*parm,		/* parameter */
	int	len,		/* length of parameter */
	caddr_t	unp)		/* pointer to id_unit structure */
{
	register struct id_unit *un = (struct id_unit *)unp;
	register struct datbsize_parm *pp = (struct datbsize_parm *)parm;
	int	i;

	un->un_log_bsize = pp->dblksize;
	for (i = DEV_BSHIFT; i < NBBY * NBPW; i++) {
		if (un->un_log_bsize == (1 << i)) {
			un->un_log_bshift = i;
			break;
		}
	}
	if (i == NBBY * NBPW) {
		cmn_err(CE_WARN, "id%d: invalid logical block size %d",
			ddi_get_instance(un->un_dip), un->un_log_bsize);
	}
}


static int
idopen(dev_t *dev_p, int flag, int otyp, cred_t *cred_p)
{
	int	char_dev;	/* non-zero for character device */
	int	instance;
	register struct id_unit	*un = NULL;

	char_dev = (otyp == OTYP_CHR);

	if ((instance = ID_INST(*dev_p)) < nid)
		un = id_unit[instance];

	if (un == NULL || !(un->un_flags & ID_UN_PRESENT)) {
		return (ENXIO);
	}

	mutex_enter(&ipi_lock);
	/*
	 * By the time we get here the disk is marked present if it exists
	 * at all.  We simply check to be sure the partition being opened
	 * is nonzero in size.  If a raw partition is opened with the
	 * nodelay flag, we let it succeed even if the size is zero.  This
	 * allows ioctls to later set the geometry and partitions.
	 */
	if ((un->un_flags & ID_UN_PRESENT) &&
	    (un->un_flags & ID_ATTACHED) &&
	    IE_STAT_PRESENT(un->un_flags) &&
	    IE_STAT_PRESENT(un->un_ctlr->c_flags)) {
		/*
		 * If this is the first open, schedule the watchdog routine.
		 */
		if (!id_watch_started) {
			id_watch_started = 1;
			(void) timeout(id_watch, (caddr_t)NULL,
			    id_watch_time * drv_usectohz(1000000));
		}
		if (un->un_lpart[ID_LPART(*dev_p)].un_map.dkl_nblk > 0) {
			mutex_exit(&ipi_lock);
			return (0);
		}
		if (char_dev && (flag & (FNDELAY | FNONBLOCK))) {
			mutex_exit(&ipi_lock);
			return (0);
		}
	}
/*
 * open raw device even if it's not found to be present,
 * if O_NDELAY was set during open(2)
 */
	mutex_exit(&ipi_lock);
	return (ENXIO);
}

/*
 * close routine for raw device
 *
 */

static int
idclose(dev_t dev, int flag, int otyp, cred_t *cred_p)
{
	int instance;
	struct id_unit *un;
	int 	errstart = 0;	/* error returned by id_start(un) */

	if ((otyp != OTYP_BLK) && (otyp != OTYP_CHR))
		return (EINVAL);
	if (otyp == OTYP_BLK)
		return (0);

	un = NULL;

	if ((instance = ID_INST(dev)) < nid)
		un = id_unit[instance];

	if (un == NULL) {
		return (ENXIO);
	}

	return (0);
}



static int
idstrategy(struct buf *bp)
{
	register int	instance;	/* instance number */
	register struct id_unit	*un;	/* unit structure */
	register struct id_ctlr *c;	/* controller struct */
	register struct dk_geom *g;	/* geometry pointer */
	register struct diskhd	*dp;	/* queue header */
	daddr_t			blkno;	/* block number */
	register struct dk_map	*lp;	/* logical partition */

	DPRINTF(ID_STRATEGY, ("idstrategy: Processing bp = 0x%x\n", bp));

	bp->b_flags &= ~(B_DONE|B_ERROR);
	bp->av_forw = NULL;
	bp->b_resid = bp->b_bcount;

	if ((instance = ID_INST(bp->b_edev)) >= nid ||
	    (un = id_unit[instance]) == NULL) {
		bp->b_error = ENXIO;
		bp->b_flags |= B_ERROR;
		DPRINTF(ID_IO_DONE,
		    ("idstrategy: Calling biodone, bp = 0x%x\n", bp));
		biodone(bp);
		return;
	}

	c = un->un_ctlr;
	g = &un->un_g;
	lp = &un->un_lpart[ID_LPART(bp->b_edev)].un_map;

	mutex_enter(&ipi_lock);
	if (!(un->un_flags & ID_ATTACHED) || !IE_STAT_PRESENT(un->un_flags) ||
	    (!IE_STAT_PRESENT(c->c_flags))) {
		bp->b_error = ENXIO;
		bp->b_flags |= B_ERROR;
		DPRINTF(ID_IO_DONE, ("idstrategy: Calling biodone bp = 0x%x\n",
		    bp));
		biodone(bp);
	} else if ((blkno = dkblock(bp)) >= lp->dkl_nblk || lp->dkl_nblk == 0) {
		if ((blkno != lp->dkl_nblk) || (bp->b_flags & B_READ) == 0) {
			bp->b_error = EINVAL;
			bp->b_flags |= B_ERROR;
		}
		DPRINTF(ID_IO_DONE, ("idstrategy: Calling biodone bp = 0x%x\n",
		    bp));
		biodone(bp);
	} else if (un->un_log_bsize == 0) {
		DPRINTF(ID_IO_DONE, ("idstrategy: Calling biodone bp = 0x%x\n",
		    bp));
		biodone(bp);
	} else if (bp->b_bcount < un->un_log_bsize) {
		bp->b_error = EINVAL;		/* not reading a full block */
		bp->b_flags |= B_ERROR;
		DPRINTF(ID_IO_DONE, ("idstrategy: Calling biodone bp = 0x%x\n",
		    bp));
		biodone(bp);
	} else {
		if (un->un_stats)
			kstat_waitq_enter(IOSP);

		bp->b_cylin = blkno / (daddr_t)(g->dkg_nsect * g->dkg_nhead) +
			lp->dkl_cylno + g->dkg_bcyl;
		/*
		 * If the operation is off the end of the disk, it's an error.
		 * This really shouldn't happen since we checked the block
		 * number against the end of the partition, but the label
		 * might be wrong.
		 */
		if (bp->b_cylin >= g->dkg_ncyl) {
			bp->b_flags = ENXIO;
			bp->b_flags |= B_ERROR;
			bp->b_resid = bp->b_bcount;
			DPRINTF(ID_IO_DONE, ("idstrategy: Calling biodone "
			    "bp = 0x%x\n", bp));
			biodone(bp);
		} else {
			/*
			 * Sort the new request into the list.
			 */
			disksort(&un->un_bufs, bp);
			(void) id_start(un);
		}
	}
	mutex_exit(&ipi_lock);

}

/* ddi print */
static int
id_print(dev_t dev, char *str)
{
	int 	instance = ID_INST(dev);

	cmn_err(CE_CONT, "?id%d: %s\n", instance, str);
	return (0);
}


/* code deleted from SunDBE */
/* end of included code from SunDBE */

/*
 * This routine starts an operation for a specific unit.  It is used only
 * in the normal asynchronous case, and is only called if the controller
 * is not known to be busy.  It is OK to call this routine even if there
 * are no outstanding operations, so it is called whenever the unit
 * becomes free.
 *
 * It is used by id_intr() and idstrategy().  It is always called
 * at disk interrupt priority.
 */


static int
id_start(struct id_unit *un)
{
	register struct diskhd	*dp = &un->un_bufs;
	register struct buf	*bp;
	register struct ipiq	*q;
	register struct id_ctlr		*c = un->un_ctlr;
	int			dk;
	daddr_t			blkno;
	int			nblks;
	struct un_lpart		*lp;	/* logical partition */

	while (((q = un->un_wait_q) != NULL || (bp = dp->b_actf) != NULL) &&
			IE_STAT_READY(un->un_flags) &&
			IE_STAT_READY(c->c_flags) &&
			!(un->un_flags & ID_LOCKED))
	{

		DPRINTF(ID_START, ("id_start: unit is ready. id%3x \n",
		    un->un_ipi_addr));

		if (c->c_cmd_q >= c->c_max_q ||
		    c->c_cmd_q_len + c->c_rw_cmd_len >= c->c_max_q_len) {
			c->c_flags |= ID_CTLR_WAIT;
			break;
		}

		/*
		 * First check for a queue already setup but waiting for a
		 * writeback.  If none, setup DMA and get command block.
		 */
		if (q != NULL) {
			un->un_wait_q = NULL;
			bp = q->q_buf;
			goto gotresources;
		}

		/*
		 * Take the buffer off the queue for this disk.
		 * If we fail to get an IPI packet or DMA resources,
		 * we'll requeue it. This allows ipi_setup to drop
		 * ipi_lock without total confusion ensuing.
		 */
		dp->b_actf = bp->av_forw;
		if (dp->b_actl == bp)
			dp->b_actl = NULL;

		q = ipi_setup(un->un_ipi_addr, bp,  c->c_rw_cmd_len,
		    MAX_RESPLEN, idrestart, 0);
		if (q == NULL) {
			if (bp->b_flags & B_ERROR) {
				DPRINTF(ID_IO_DONE, ("id_start: Calling "
				    "biodone bp = 0x%x\n", bp));
				cmn_err(CE_WARN, "id%d: id_start b_error %d",
				    bp->b_error);
				biodone(bp);
				q = NULL;
				bp = NULL;
				continue;
			}
			/*
			 * Requeue the buffer.
			 *
			 * It might be fairer to stick it at the
			 * front of the queue, but this should
			 * be an optimization.
			 */
			bp->av_forw = NULL;
			disksort(dp, bp);
			DPRINTF(ID_ERROR,
			    ("id_start: no DVMA resources?\n"));
			/*
			 * Return a value that says we couldn't satisfy a
			 * resource request.  See comment at end of this
			 * routine.
			 */
			return (0);
		}

		IPI_PRINT_CMD(ID_START,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "id_start"));

gotresources:
		/*
		 * If the transfer size would take it past the end of the
		 * partition, trim it down.  Also trim it down to a multiple
		 * of the block size.
		 */
		blkno = dkblock(bp);
		lp = &un->un_lpart[ID_LPART(bp->b_edev)];
		nblks = NBLKS(bp->b_bcount, un);
		if (blkno + nblks > lp->un_map.dkl_nblk) {
			nblks = lp->un_map.dkl_nblk - blkno;
		}
		bp->b_resid = bp->b_bcount - (nblks << un->un_log_bshift);

		/*
		 * Map block number within partition to real block number.
		 */
		blkno += lp->un_blkno;
		q->q_errblk = (int)blkno;

		/*
		 * Build the IPI command packet.
		 */
		id_build_rdwr(q, un, blkno, nblks);	/* form command */

		/*
		 * Update counts of outstanding commands.
		 */
		un->un_cmd_q++;
		c->c_cmd_q++;
		c->c_cmd_q_len += c->c_rw_cmd_len;

		/*
		 * Send command.
		 */

		DPRINTF(ID_START,
		    ("id_start: will ipi_start id%3x \n",
		    un->un_ipi_addr));

		/*
		 * If measuring stats, mark exit from
		 * wait queue and entrance into run 'queue'.
		 */
		if (un->un_stats) {
			/*
			 * XXX: Not right
			 */
			kstat_waitq_to_runq(IOSP);
		}
		ipi_start(q, (long)0, id_intr);

		q = NULL;
		bp = NULL;

	}

	/*
	 * If the unit or controller has gone away, give errors for all
	 * queued bufs.
	 */
	if (!IE_STAT_PRESENT(c->c_flags) || !IE_STAT_PRESENT(un->un_flags)) {

		cmn_err(CE_WARN, "id%d: offline", un->un_unit);

		DPRINTF(ID_START,
		    ("id_start: unit id%3x flags %x /"
		    "controller flags %x not present \n",
		    un->un_ipi_addr, un->un_flags, c->c_flags));

		while ((bp = dp->b_actf) != NULL) {
			dp->b_actf = bp->av_forw;
			if (dp->b_actl == bp)
				dp->b_actl = NULL;
			bp->b_error = ENXIO;
			bp->b_flags |= B_ERROR;
			DPRINTF(ID_IO_DONE, ("id_start: Calling biodone "
			    "bp = 0x%x\n", bp));
			biodone(bp);
		}
	}


	DPRINTF(ID_START,
	    ("id_start: returning (0) id%3x \n", un->un_ipi_addr));

	/*
	 * Returning 1 means we have succeeded.  We need to be careful because
	 * this routine is called both by the driver itself and by the system
	 * framework during a callback.  The driver itself doesn't care about
	 * the return value, but the callback framework does, so this is
	 * why we are returning a value.  A 1 means we have succeeded and the
	 * callback can be removed from the callback queue.  A 0 means our
	 * resource request failed or is still failing and we need to be
	 * re-queued for the request.
	 */
	return (1);
}

/*
 * Call id_start for any disks that have queued requests.
 * Used as a callback routine from ipi_setup. Called when
 * resources become available.
 *
 * Returns zero if any commands could not be restarted.
 */

static int
idrestart(caddr_t arg)    /* controller pointer or NULL for all controllers */
{
	struct id_ctlr *c = (struct id_ctlr *)arg;
	struct id_unit *un;
	register int	stat = 0, rstat = 1;
	int		unit;
	static int	next_unit = 0;


	unit = next_unit;
	do {
		if (++unit >= nid)
			unit = 0;
		if ((un = id_unit[unit]) && (c == NULL || un->un_ctlr == c) &&
		    (un->un_bufs.b_actf || un->un_wait_q)) {
			/*
			 * If, in our search to restart any particular
			 * unit, id_start returns zero indicating it
			 * had resource exhaustion, we need to remember
			 * to return zero in case we were invoked via
			 * a callback so that the callback code knows
			 * to call us back again later.
			 */
			if ((stat = id_start(un)) == 0) {
				rstat = 0;
			}
		}
	} while (unit != next_unit);
	next_unit = unit;
	return (rstat);
}

/*
 * Build a read/write command for request.  Ipi_setup has already been called.
 */
static void
id_build_rdwr(
	struct ipiq	*q,		/* setup request */
	struct id_unit	*un,		/* unit structure */
	daddr_t		blkno,		/* absolute block number */
	int		nblks)		/* length in blocks */
{
	register struct ipi3header	*ip;
	union packet {
		u_char	*pp;		/* pointer to next packet byte */
		u_long	*lp;		/* pointer parm len, id, and pad) */
		struct cmdx_parm *cxp;	/* pointer to command extent parm */
	} pu;

	DPRINTF(Q_DEBUG,
	    ("id_build_rdwr: CHECK q_buf 0x%x \n", q->q_buf));

	q->q_dev = (caddr_t)un;
	q->q_dma_len = nblks << un->un_log_bshift;

	/*
	 * Form IPI-3 Command packet.
	 */
	ip = (struct ipi3header *)q->q_cmd;

	if (ip->hdr_opcode == IP_READ_PHECC) {
		DPRINTF(ID_READ_WRITE,
		    ("id_build_rdwr: nblks= 0x%x \n", nblks));
	}

	if (IPI_SLAVE(un->un_ipi_addr) == 1) {
		DPRINTF(ID_READ_WRITE,
		    ("id_build_rdwr: incoming opcode = 0x%x \n",
		    ip->hdr_opcode));
	}

	if (!((ip->hdr_opcode == IP_READ_PHECC) ||
	    (ip->hdr_opcode == IP_WRITE_PHECC) ||
	    (ip->hdr_opcode == IP_READ_BUF) ||
	    (ip->hdr_opcode == IP_WRITE_BUF))) {
		if (q->q_buf->b_flags & B_READ) {
			ip->hdr_opcode = IP_READ;
		} else {
			ip->hdr_opcode = IP_WRITE;
		}
	}

	if (IPI_SLAVE(un->un_ipi_addr) == 1) {
		DPRINTF(ID_READ_WRITE,
		    ("id_build_rdwr: outgoing opcode = 0x%x \n",
		    ip->hdr_opcode));
	}

	ip->hdr_mods = IP_OM_BLOCK;

	/*
	 * fill in command extent (block count and block address).
	 */
	pu.pp = (u_char *)ip + sizeof (struct ipi3header);
	*pu.lp++ = (sizeof (struct cmdx_parm)+1) << 8 | CMD_EXTENT;
	pu.cxp->cx_count = nblks;
	pu.cxp->cx_addr = blkno;
	pu.pp += sizeof (struct cmdx_parm);

	/*
	 * Fill in the transfer notification parameter if needed.
	 * Note that this may leave pu.pp non-word-aligned.
	 */
	if (q->q_tnp_len == sizeof (caddr_t)) {
		*pu.lp++ = (sizeof (caddr_t)+1) << 8 | XFER_NOTIFY;
		*pu.lp++ = * (u_long *) q->q_tnp;
	} else if (q->q_tnp_len > 0) {
		*pu.pp++ = q->q_tnp_len + 1;	/* parameter length */
		*pu.pp++ = XFER_NOTIFY;		/* parameter ID */
		bcopy(q->q_tnp, (caddr_t)pu.pp, q->q_tnp_len);
		pu.pp += q->q_tnp_len;
	}

	if ((ip->hdr_opcode == IP_READ_BUF) ||
	    (ip->hdr_opcode == IP_WRITE_BUF)) {
		*pu.pp++ = 3;
		*pu.pp++ = BUFMODE_ID;
		*pu.pp++ = GENERIC_BUFFER;
		*pu.pp++ = 0;

	}

	/*
	 * Form packet length based on where the pointer ended up.
	 */
	ip->hdr_pktlen = (pu.pp - (u_char *)ip) - sizeof (ip->hdr_pktlen);
}

/*
 * Main Interrupt handler - used only for commands issued by id_start().
 */
static void
id_intr(caddr_t intr_arg)
{
	register struct id_unit *un;
	register struct id_ctlr *c;
	register struct buf *bp;
	int	started = 0;
	int	done = 0;
	int	flags;
	struct ipiq *q = (struct ipiq *)intr_arg;

	if (!q)
		return;

	DPRINTF(ID_INTR, ("id_intr: %x", IPI_CHAN(q->q_csf)));

	bp = q->q_buf;
	c = (struct id_ctlr *)q->q_ctlr;
	if ((un = (struct id_unit *)q->q_dev) == NULL) {
		cmn_err(CE_WARN, "id_intr: bad rupt. NULL q_dev q %x", q);
		id_printerr(q, "id_intr: bad rupt NULL q_dev\n");
		return;
	}

	/*
	 * Check for missing interrupt indication before decrementing
	 * queue counts, since this isn't a completion.
	 */
	if (q->q_result == IP_MISSING) {

		DPRINTF(ID_INTR, ("id_intr: calls "
		    "id_missing_req refnum= %x\n", q->q_refnum));
		IPI_PRINT_CMD(ID_INTR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt1"));

		id_missing_req(q);

		DPRINTF(ID_INTR, ("id_intr: return from "
		    "id_missing_req refnum =%x\n", q->q_refnum));
		IPI_PRINT_CMD(ID_INTR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt2"));

		return;
	}

	if (--un->un_cmd_q <= 0) {
		/*
		 * Note that nobody sets ID_WANTED at this time
		 */
		if (un->un_flags & ID_WANTED)
			cv_broadcast(&c->c_cw);
		if (un->un_cmd_q < 0) {
			id_printerr(q, "id_intr: neg un_cmd_q");
			un->un_cmd_q = 0;
		}
	}
	c->c_cmd_q--;
	c->c_cmd_q_len -= c->c_rw_cmd_len;
	if (c->c_cmd_q_len < 0) {
		id_printerr(q, 	"id_intr: neg c_cmd_q_len");
		c->c_cmd_q_len = 0;
	}

	switch (q->q_result) {
	case IP_SUCCESS:
		/*
		 * If successful, start any waiting commands right away
		 * unless we were waiting for a controller restart.
		 */
		if ((c->c_flags & ID_CTLR_WAIT) == 0) {
			(void) id_start(un);
			started = 1;
		}
		done = 1;
		break;

	case IP_ERROR:
	case IP_COMPLETE:
		flags = id_error_parse(q, ipi_err_table, id_error, c, un, 0);
		done = 1;
		if (flags & IE_REQUEUE) {
			done = 0;
			if (bp && un) {
				ipi_free(q);
				bp->av_forw == NULL;
				bp->b_resid = 0;
				disksort(&un->un_bufs, bp);
			} else {
				id_q_retry(q);
			}
		} else if (flags & IE_RETRY) {
			id_q_retry(q);
			done = 0;
		} else if ((flags & IE_CMD) == 0) {	/* non fatal */
			q->q_result = IP_SUCCESS;
		} else if (bp) {
			bp->b_flags |= B_ERROR;
		}
		break;

	case IP_RETRY:
		id_q_retry(q);
		break;

	default:
		if (bp) {
			bp->b_flags |= B_ERROR;
		}
		done = 1;
		break;
	}

	if (done) {
		/*
		 * Normal (non-readback) completion.
		 *
		 * Since ipi_free may do cache flushes to make
		 * CPU and I/O caches consistent, must do it
		 * before calling biodone().
		 */
		ipi_free(q);
		if (bp) {
			if (bp->b_resid) {
				cmn_err(CE_WARN,
				    "id_intr: complete resid %d of %d",
				    bp->b_resid, bp->b_bcount);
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
			biodone(bp);
		}
	}

	if (c->c_flags & ID_CTLR_WAIT) {
		c->c_flags &= ~ID_CTLR_WAIT;
		(void) idrestart((caddr_t)c);
	} else if (!started) {
		(void) id_start(un);
	}
	un->un_idle_time = 0;
}

/*
 * Send IPI command.
 * If drive is not ready, the command will be sent only if
 * IP_DRV_NOREADY is set in flags.
 *
 * Mode selects whether driver should wait by polling or sleeping or not
 * wait at all.  Returns non-zero on error or poll timeout.
 */
static int
id_send_cmd(struct ipiq *q, long flags, int mode)
{
	struct id_unit	*un;
	struct id_ctlr	*c;


	IPI_PRINT_CMD(ID_SEND_CMD,
	    (IPI_CHAN(q->q_csf), q->q_cmd, "id_send_cmd"));

	if ((un = (struct id_unit *)q->q_dev) != NULL) {
		if (!(IE_STAT_READY(un->un_flags)) &&
		    !(flags & IP_DRV_NOREADY_OK)) {
			return (ENXIO);
		}
		un->un_cmd_q++;
	}
	if ((c = (struct id_ctlr *)q->q_ctlr) != NULL) {
		if (!IE_STAT_READY(c->c_flags)) {
			if (un)
				un->un_cmd_q--;
			return (ENXIO);
		}
		c->c_cmd_q++;
		c->c_cmd_q_len += q->q_cmd->hdr_pktlen + sizeof (u_short);
	}

	switch (mode) {
	/*
	 * We're collapsing the ID_SYNCH case on ID_ASYNCHWAIT.  This code
	 * was held over from the old 4.x days where we might want to directly
	 * poll our hardware to see if it's there.  This was done since
	 * interrupts were disabled at early startup of the driver.
	 * Now, interrupts ARE enabled early on and this polling stuff causes
	 * spurrious interrupts.
	 */
	case ID_SYNCH:
	case ID_ASYNCHWAIT:
		ipi_start(q, flags | IP_WAKEUP, id_cmd_intr);

		while (q->q_result == IP_INPROGRESS ||
		    q->q_result == IP_RETRY) {
			cv_wait(&c->c_cw, &ipi_lock);
		}

		IPI_PRINT_CMD(ID_SEND_CMD,
		    (IPI_CHAN(q->q_csf), q->q_cmd,
		    "id_send_cmd: ASYNCHWAIT DONE"));

		break;

	case ID_ASYNCH:
		ipi_start(q, flags, id_cmd_intr);
		break;
	}
	return (0);
}

/*
 * Auxilliary Interrupt handler - used for commands not issued via id_start().
 *
 * NOTE:  This interface doesn't return sys/errno.h type error codes in the
 * buffer.  It uses the codes defined in idvar.h instead.  Since this
 * is used only by id_ioctl_cmd and related routines, this is OK.
 */
static void
id_cmd_intr(register struct ipiq *q)
{
	register struct id_unit *un;
	register struct id_ctlr *c;
	register struct buf *bp;
	int	err;
	int	flags;
	int	len;
	struct ipi3resp *rp;

	if (!q)
		return;

	IPI_PRINT_RESP(ID_INTR, (IPI_CHAN(q->q_csf), rp, "resp  id_cmd_intr"));

	/*
	 * Check for missing interrupt indication before decrementing
	 * queue counts, since this isn't a completion.
	 */
	if (q->q_result == IP_MISSING) {

		DPRINTF(ID_INTR, ("id_cmd_intr: will call "
		    "id_missing_req for refnum %x\n", q->q_refnum));
		IPI_PRINT_CMD(ID_INTR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt3"));

		id_missing_req(q);

		DPRINTF(ID_INTR, ("id_cmd_intr: id_missing_req "
		    "DONE for refnum %x\n", q->q_refnum));
		IPI_PRINT_CMD(ID_INTR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt4"));
		return;
	}

	err = IDE_NOERROR;
	bp = q->q_buf;
	c = (struct id_ctlr *)q->q_ctlr;
	un = (struct id_unit *) q->q_dev;
	if (--un->un_cmd_q <= 0) {
		/*
		 * Note that nobody sets ID_WANTED at this time
		 */
		if (un->un_flags & ID_WANTED) {
			cv_broadcast(&c->c_cw);
		}
		if (un->un_cmd_q < 0) {
			id_printerr(q, "id_cmd_intr: neg un_cmd_q");
			un->un_cmd_q = 0;
		}
	}
	c->c_cmd_q--;
	if ((len = q->q_cmd->hdr_pktlen) > 0)
		c->c_cmd_q_len -= len + sizeof (u_short);
	if (c->c_cmd_q_len < 0) {
		id_printerr(q, "id_cmd_intr: ctlr cmd_q_len negative");
		c->c_cmd_q_len = 0;
	}

	DPRINTF(ID_INTR, (" id_cmd_intr gets result= %x, "
	    "refnum= %x\n", q->q_result, q->q_refnum));

	switch (q->q_result) {
	case IP_SUCCESS:
		if (q->q_retry)
			err = IDE_RETRIED;	/* not an error */
		/*
		 * XXX - need to know more
		 * XXX -about the error that caused retry.
		 */
		break;

	case IP_ERROR:
	case IP_COMPLETE:
		/*
		 * XXX: Remember to take out IE_MSG
		 */
		flags =
		    id_error_parse(q, ipi_err_table, id_error, c, un, IE_MSG);
		if ((flags & IE_CMD) == 0 && (q->q_flag & IP_DIAGNOSE) == 0) {
			q->q_result = IP_SUCCESS;
		}
		if (flags & IE_CORR) {
			err = IDE_CORR;
		} else if (flags & IE_UNCORR) {
			err = IDE_UNCORR;
		} else {
			err = IDE_FATAL;
		}
		break;

	case IP_RETRY:
		id_q_retry(q);
		return;		/* don't do wakeup */

	default:
		err = IDE_FATAL;
		break;
	}

	DPRINTF(ID_INTR, ("id_cmd_intr: #retry = %d, timeout = %d\n",
	    q->q_retry, q->q_time));
	DPRINTF(ID_INTR, ("id_cmd_intr: err= %x, refnum=%x, "
	    "op= %x\n", err, q->q_refnum, q->q_cmd->hdr_opcode));

	if (err && bp) {
		bp->b_flags |= B_ERROR;
		bp->b_error = err;
	}
	if (c->c_flags & ID_CTLR_WAIT) {
		c->c_flags &= ~ID_CTLR_WAIT;
		(void) idrestart((caddr_t)c);
	}

	if (q->q_flag & IP_WAKEUP) {
		cv_broadcast(&c->c_cw);
		DPRINTF(ID_INTR, ("id_cmd_intr: #retry = %d, timeout = %d\n",
		    q->q_retry, q->q_time));
		DPRINTF(ID_INTR, ("id_cmd_intr: woken up caller. refnum "
		    "= %x \n", q->q_refnum));
	}
	if (un) {
		un->un_idle_time = 0;
	}
}

/*
 * Asynchronous interrupt handler
 */
static void
idasync(register struct ipiq *q)	/* interrupt info */
{
	register int	fac;
	register struct id_ctlr *c;	/* device structure */
	struct id_unit	*un;
	struct id_unit	new_unit;	/* temporary unit structure */

	c = (struct id_ctlr *)q->q_ctlr;
	if ((fac = q->q_resp->hdr_facility) != IPI_NO_ADDR && fac < IDC_NUNIT) {
		un = c->c_unit[fac];
		/*
		 * If the unit structure wasn't allocated, this might be
		 * a new device coming on-line.  Use a temporary unit
		 * structure to make the messages come out right.  The real
		 * unit structure will be allocated when the disk is opened.
		 */

		/*
		 * XXX: This probably doesn't work very well
		 */

		if (un == NULL) {
			bzero((caddr_t)&new_unit, sizeof (new_unit));
			un = &new_unit;
			un->un_ipi_addr = q->q_csf;
			un->un_unit = IPI_CHAN(q->q_csf) << 8 |
				IPI_SLAVE(q->q_csf) << 4 | fac;
			un->un_ctlr = c;
			c->c_unit[fac] = un;
		}
		q->q_dev = (caddr_t)un;
		(void) id_error_parse(q, ipi_err_table, id_error, c, un, 0);
		if (un == &new_unit) {
			q->q_dev = NULL;
			c->c_unit[fac] = NULL;
		}
	} else
		(void) id_error_parse(q, ipi_err_table, id_error, c,
			(struct id_unit *)NULL, 0);
}

/*
 * Error handler for all kinds of interrupts.  Called through id_error_parse.
 * 	Handles asynchronous interrupts also.
 */
static int
id_error(
	struct ipiq	*q,		/* request containing response */
	struct id_ctlr	*c,		/* controller */
	struct id_unit	*un,		/* unit - may be NULL */
	int		code,		/* error result/action code */
	int		flags,		/* error flags */
	char		*msg,		/* message */
	u_char 		*parm)		/* raw parameter (incl ID/len) */
{
	int	new_flags = 0;
	u_int	old_stat;
	u_int	*fp;			/* flags pointer */
	u_int	change_mask;		/* online/offline status change */

	if ((flags & (IE_MSG | IE_PRINT)) && !(q->q_flag & IP_SILENT))
		cmn_err(CE_CONT, "%s. ", msg);
	if ((flags & IE_FAC) && un == NULL) {
		cmn_err(CE_CONT, "?id%d: facility status for "
		    "unknown unit", ddi_get_instance(c->c_dip));
		new_flags |= IE_PRINT;
	}
	switch (code) {
	case 0:			/* nothing */
		break;
	case IE_RESP_EXTENT:	/* response extent parameter */
		new_flags |= id_respx(q, 0,
		    (struct respx_parm *)(parm + 2), 0, q->q_buf);
		break;
	case IE_MESSAGE:	/* for microcode messages */
	{
		struct msg_ucode_parm	*p;
		char	m, *cp;
		int	i;

		p = (struct msg_ucode_parm *) &parm[2];
		if (p->mu_flags & IPMU_FAIL_MSG) {
			cmn_err(CE_WARN,
			    "ipi3sc%d: ctlr failure fru %x message: '",
			    ddi_get_instance(c->c_dip), p->mu_u.mu_m.mu_fru);
		} else {
			/*
			 * XXXX: We would like to hide this message (with ?)
			 * XXXX: but for debugging purposes having
			 * XXXX: it present is too useful.
			 */

			cmn_err(CE_CONT,
			    "?ipi3sc%d: ctlr message (flags 0x%x): '",
			    ddi_get_instance(c->c_dip), p->mu_flags);
			cp = p->mu_u.mu_m.mu_msg;	/* first char of msg */
			i = parm[0] + 1 - (cp - (char *)parm);	/* msg len */
			while (i-- > 0) {
				m = *cp++;
				cmn_err(CE_CONT, "?%c", m == '\n' ? ' ' : m);
			}
			cmn_err(CE_CONT, "?'\n");
		}
		break;
	}
	case IE_STAT_OFF:	/* unit or controller went offline */
	case IE_STAT_ON:	/* unit or controller went online */
		change_mask = (flags & IE_STAT_MASK);
		if (flags & IE_FAC) {
			if (un)
				fp = &un->un_flags;
			else
				break;
		} else {
			fp = &c->c_flags;
		}
		old_stat = *fp;
		if (code == IE_STAT_OFF)
			*fp &= ~change_mask;
		else
			*fp |= change_mask;
		/*
		 * Print a message if the status has changed and a message
		 * hasn't been already printed due to the flags settings.
		 * However, don't print this message if the unit/ctlr flags
		 * or the passed-in flags indicate that this is the
		 * initial status for the unit/ctlr.
		 */
		if (!((flags | old_stat) & IE_INIT_STAT) &&
			old_stat != *fp && !(flags & (IE_MSG | IE_PRINT)))
		{
			id_printerr(q, msg);
		}
		break;
	case IE_IML:		/* reload slave */
id_printerr(q, "id_error: slave IML not supported");	/* xxx */
		new_flags |= IE_RETRY;			/* retry request */
		break;
	case IE_RESET:		/* reset slave */
id_printerr(q, "id_error: slave reset not supported");	/* xxx */
		new_flags |= IE_RETRY;			/* retry request */
		break;
	case IE_QUEUE_FULL:	/* buffer limits exceeded */
id_printerr(q, "id_error: full queue: not handled");	/* xxx */
		new_flags |= IE_RETRY;			/* retry request */
		break;
	case IE_READ_LOG:	/* log full */
id_printerr(q, "id_error: log read not supported");	/* xxx */
		new_flags |= IE_RETRY;			/* retry request */
		break;
	case IE_ABORTED:	/* command aborted */
id_printerr(q, "id_error: aborted command not supported");	/* xxx */
		new_flags |= IE_DUMP | IE_CMD;		/* dump cmd/resp */
		break;

	case IE_MCH:		/* handle machine exception */
		new_flags |= IE_REQUEUE;
		break;
	default:
		break;
	}
	return (new_flags);
}

/*
 * Perform logical disk section mapping.
 * Map logical block number into physical block number.
 */
static daddr_t
id_map(u_int minor_dev, daddr_t blkno, daddr_t nblk)
{
	register struct id_unit *un = id_unit[ID_INST(minor_dev)];
	register struct un_lpart *lp;


	if (un == NULL || !(un->un_flags & ID_UN_PRESENT))
		return (-1);
	lp = &un->un_lpart[ID_LPART(minor_dev)];
	if (blkno >= lp->un_map.dkl_nblk || (blkno+nblk) > lp->un_map.dkl_nblk)
		return (-1);
	/*
	 * Offset into the correct partition.
	 */
	return (blkno + lp->un_blkno);
}

/*
 * This routine dumps memory to the disk.  It assumes that the memory has
 * already been mapped into mainbus space.  It is called at disk interrupt
 * priority when the system is in trouble.
 */
static int
iddump(dev_t dev, caddr_t addr, daddr_t blkno, int nblk)
{
	int	instance;
	register struct id_unit *un;
	struct ipiq	*q;
	int		errno = 0;
	daddr_t		rblkno;		/* real block number */

	/*
	 * Check to make sure the operation makes sense.
	 */
	if ((instance = ID_INST(dev)) >= nid ||
	    (un = id_unit[instance]) == NULL ||
	    !(un->un_flags & ID_UN_PRESENT))
		return (ENXIO);

	un->un_lbuf->b_un.b_addr = addr;
	un->un_lbuf->b_flags = B_READ;
	un->un_lbuf->b_bcount = nblk * DEV_BSIZE;
	if (un->un_log_bsize != DEV_BSIZE) {
		blkno = (blkno * DEV_BSIZE) >> un->un_log_bshift;
		nblk = (nblk * DEV_BSIZE) >> un->un_log_bshift;
	}
	if ((rblkno = id_map(ID_MINOR(dev), blkno, nblk)) < 0) {
		return (EINVAL);
	}
	rblkno += un->un_first_block;	/* usually zero */

	mutex_enter(&ipi_lock);
	if ((q = ipi_setup(un->un_ipi_addr, un->un_lbuf,
	    un->un_ctlr->c_rw_cmd_len, MAX_RESPLEN, IPI_NULL, 0)) == NULL) {
		mutex_exit(&ipi_lock);
		return (EIO);
	}
	/*
	 * Construct IPI-3 packet.
	 */
	id_build_rdwr(q, un, rblkno, (int)nblk);

	/*
	 * Send command.
	 */
	if (id_send_cmd(q, (long)0, ID_ASYNCHWAIT) || q->q_result != IP_SUCCESS)
		errno = EIO;
	ipi_free(q);
	mutex_exit(&ipi_lock);
	return (errno);
}

static void
id_minphys(struct buf *bp)
{
	if (bp->b_bcount > ID_MAXPHYS)
		bp->b_bcount = ID_MAXPHYS;
}


/*
 * Do a raw read using the unit's raw I/O buffer.
 * Called from cdevsw() at normal priority.
 */
static int
idread(dev_t dev, struct uio *uio, cred_t *cred_p)
{
	register int instance = ID_INST(dev);

	if (instance >= nid)
		return (ENXIO);

	if (uio->uio_offset % DEV_BSIZE != 0)
		return (EINVAL);

	return (physio(idstrategy, NULL, dev, B_READ,
		id_minphys, uio));
}

/*
 * Do a raw write using the special per unit buffer.
 * Called from cdevsw() at normal priority.
 */
static int idwrite(dev_t dev, struct uio *uio, cred_t *cred_p)
{
	register int instance = ID_INST(dev);

	if (instance >= nid)
		return (ENXIO);

	if (uio->uio_offset % DEV_BSIZE != 0)
		return (EINVAL);

	return (physio(idstrategy, NULL, dev, B_WRITE,
		id_minphys, uio));
}


/*
 * This routine implements the ioctl calls for the disk.
 * It is called from the device switch at normal priority.
 */
#define	COPYOUT(a, b, c, f)	\
	ddi_copyout((caddr_t) (a), (caddr_t) (b), sizeof (c), f)
#define	COPYIN(a, b, c, f)	\
	ddi_copyin((caddr_t) (a), (caddr_t) (b), sizeof (c), f)

/* ARGSUSED */
static int
idioctl(dev_t dev, int cmd, int arg, int flag, cred_t *cred_p, int *rval_p)
{
	long id_data[512 / (sizeof (long))];

	register struct id_unit *un = id_unit[ID_INST(dev)];
	struct id_ctlr		*c;
	register union id_ptr {		/* union for usages of third arg */
		struct dk_cinfo	*cinf;	/* new dk_conf + dk_info */
		struct hdk_type	*typ;
		struct hdk_cmd	*com;
		struct hdk_diag	*diag;
		struct dk_geom	*geom;
		struct dk_map	*map;
		caddr_t		data;
	} p;
	struct vtoc vtoc;
	int	i, s, err;
	int 	size;

	DPRINTF(ID_IOCTL,
	    ("idioctl: dev = 0x%x, unit # 0x%x, cmd = 0x%x \n", dev,
	    ID_UNIT(dev), cmd));

	err = 0;			/* no error */

	if (un == NULL)
		return (ENXIO);
	c = un->un_ctlr;
	bzero((caddr_t) id_data, sizeof (id_data));
	sema_p(&c->c_iosema);

	switch (cmd) {
	/*
	 * Return info concerning the controller.
	 */
	case DKIOCINFO:
		p.cinf = (struct dk_cinfo *)id_data;
		p.cinf->dki_slave = c->c_ipi_addr;
		p.cinf->dki_unit = IPI_SLAVE(p.cinf->dki_slave);
		p.cinf->dki_ctype = c->c_ctype;
		p.cinf->dki_flags = DKI_FMTCYL | DKI_HEXUNIT;
		(void) strncpy(p.cinf->dki_dname, ddi_get_name(un->un_dip),
		    DK_DEVLEN);
		p.cinf->dki_cnum = c->c_ctlr;
		p.cinf->dki_addr = un->un_ipi_addr;
		p.cinf->dki_unit = ID_UNIT(dev);
		(void) strncpy(p.cinf->dki_cname,
		    ddi_get_name(un->un_ctlr->c_dip), DK_DEVLEN);
		p.cinf->dki_maxtransfer = maxphys / DEV_BSIZE;
		p.cinf->dki_partition = ID_LPART(dev);
		if (COPYOUT(id_data, arg, struct dk_cinfo, flag)) {
			err = EFAULT;
		}
		break;

	/*
	 * Return drive info
	 */
	case HDKIOCGTYPE:
		p.typ = (struct hdk_type *)id_data;
		p.typ->hdkt_drtype = 0;		/* drive type not used */
		p.typ->hdkt_hsect = un->un_g.dkg_nsect;
		p.typ->hdkt_promrev = 0;
		p.typ->hdkt_drstat = 0;
		if (COPYOUT(id_data, arg, struct hdk_type, flag))
			err = EFAULT;
		break;
	/*
	 * Set drive info -- only affects drive type.
	 * 	This doesn't make sense for IPI disks.  The disk
	 *	identifies itself.  Ignore without returning error.
	 */
	case HDKIOCSTYPE:
		break;
	/*
	 * Return the geometry of the specified unit.
	 */
	case DKIOCGGEOM:
		p.geom = (struct dk_geom *) id_data;
		*p.geom = un->un_g;
		if (COPYOUT(id_data, arg, struct dk_geom, flag))
			err = EFAULT;
		break;
	/*
	 * Set the geometry of the specified unit.
	 * Currently only the number of cylinders is expected to change from
	 * what was given in the label or attributes.
	 */
	case DKIOCSGEOM:
		p.geom = (struct dk_geom *) id_data;
		if (COPYIN(arg, id_data, struct dk_geom, flag)) {
			err = EFAULT;
			break;
		}
		mutex_enter(&ipi_lock);
		un->un_g = *p.geom;	/* set geometry */
		id_update_map(un);	/* fix partition table - just in case */
		mutex_exit(&ipi_lock);
		break;

	case DKIOCGVTOC:
		mutex_enter(&ipi_lock);
		if (!(un->un_flags && ID_LABEL_VALID)) {
			mutex_exit(&ipi_lock);
			err = EINVAL;
			break;
		}
		id_build_user_vtoc(un, &vtoc);
		mutex_exit(&ipi_lock);
		if (COPYOUT(&vtoc, arg, struct vtoc, flag)) {
			err = EFAULT;
		}
		break;

	case DKIOCSVTOC:
		mutex_enter(&ipi_lock);		/* XXX	needed? */
		if (un->un_g.dkg_ncyl == 0) {
			mutex_exit(&ipi_lock);
			err = EINVAL;
		}
		mutex_exit(&ipi_lock);
		if (COPYIN(arg, &vtoc, struct vtoc, flag)) {
			err = EFAULT;
			break;
		}
		err = id_write_label_from_vtoc(un, &vtoc);
		break;

	/*
	 * Return the map for all logical partitions.
	 */
	case DKIOCGAPART:

		for (i = 0; i < ID_NLPART; i++) {
			if (COPYOUT(&un->un_lpart[i].un_map, arg,
			    struct dk_map, flag)) {
				err = EFAULT;
				break;
			}
			/* increment destination pointer */
			arg = arg + sizeof (struct dk_map);
		}
		break;
	/*
	 * Set the map for all logical partitions.  We raise
	 * the priority just to make sure an interrupt doesn't
	 * come in while the map is half updated.
	 */
	case DKIOCSAPART:
		mutex_enter(&ipi_lock);
		for (i = 0; i < ID_NLPART; i++) {
			if (COPYIN(arg, &un->un_lpart[i].un_map,
			    struct dk_map, flag)) {
				err = EFAULT;
				break;
			}
			/* increment destination pointer */
			arg = arg + sizeof (struct dk_map);
		}
		if (err == 0) {
			id_update_map(un);
		}
		mutex_exit(&ipi_lock);
		break;

	/*
	 * Generic IPI command
	 */
	case HDKIOCSCMD:
		p.com = (struct hdk_cmd *) id_data;
		if (COPYIN(arg, id_data, struct hdk_cmd, flag)) {
			err = EFAULT;
			break;
		}
		if ((flag & FKIOCTL) == FKIOCTL)
			p.com->hdkc_flags |= HDK_KBUF;
		else
			p.com->hdkc_flags &= ~HDK_KBUF;
		err = id_ioctl_cmd(un, p.com);
		break;
	/*
	 * Get diagnostics
	 */
	case HDKIOCGDIAG:
		p.diag = (struct hdk_diag *) id_data;
		*p.diag = un->un_diag;
		if (COPYOUT(id_data, arg, struct hdk_diag, flag))
			err = EFAULT;
		break;


	default:
		err = ENOTTY;
		break;
	}
	sema_v(&c->c_iosema);
	return (err);
}




/*
 * IPI commands via ioctl interface.
 */
static int
id_ioctl_cmd(struct id_unit *un, struct hdk_cmd *com)
{
	int		s;
	int		flags = 0;
	long		ipi_flags;
	u_char		opcode;
	int		opmod;
	int		err = 0;
	struct	buf	*bp = NULL;
	caddr_t		uaddr = NULL;

	DPRINTF(ID_IOCTL_CMD,
	    ("id_ioctl_cmd: cmd 0x%x flags 0x%x blkno 0x%x "
	    "secnt %x bufaddr %x buflen %x\n",
	    com->hdkc_cmd, com->hdkc_flags, com->hdkc_blkno,
	    com->hdkc_secnt, com->hdkc_bufaddr, com->hdkc_buflen));

	/*
	 * This is what I would call major league sloppy code!
	 * Since opcode is a u_char and com->hdkc_cmd is a u_short, the
	 * upper byte of com->hdkc_cmd is really getting masked out by the
	 * compiler.  If this was time critical code, I'd say good try,
	 * but in this case I'd say use a stupid mask so code readers can
	 * quickly see what's going on.  I've left the code as is to show
	 * what NOT to do!
	 */
	opcode = com->hdkc_cmd;		/* IPI-3 opcode */
	opmod = com->hdkc_cmd >> 8;	/* opcode modifiers */
	DPRINTF(ID_IOCTL_CMD,
	    ("id_ioctl_cmd: opcode = 0x%x opcode mofifier = 0x%x\n",
	    opcode, opmod));
	/*
	 * Check the parameters.
	 */
	switch (opcode) {
	case IP_READ:
		flags |= B_READ;
		if (com->hdkc_buflen != (com->hdkc_secnt << un->un_log_bshift))
			return (EINVAL);
		break;
	case IP_WRITE:
		flags |= B_WRITE;
		if (com->hdkc_buflen != (com->hdkc_secnt << un->un_log_bshift))
			return (EINVAL);
		break;

	case IP_READ_BUF:
		flags |= B_READ;
		if (com->hdkc_buflen != (com->hdkc_secnt << un->un_log_bshift))
			return (EINVAL);
		break;

	case IP_WRITE_BUF:
		flags |= B_WRITE;
		if (com->hdkc_buflen != (com->hdkc_secnt << un->un_log_bshift))
			return (EINVAL);
		break;

	case IP_READ_PHECC:
		flags |= B_READ;
		if (com->hdkc_buflen != (com->hdkc_secnt << un->un_log_bshift))
			return (EINVAL);
		break;
	case IP_WRITE_PHECC:
		flags |= B_WRITE;
		if (com->hdkc_buflen != (com->hdkc_secnt << un->un_log_bshift))
			return (EINVAL);
		break;


	case IP_READ_DEFLIST:
		flags |= B_READ;
		if (com->hdkc_buflen == 0)
			return (EINVAL);
		break;

	case IP_WRITE_DEFLIST:
		flags |= B_WRITE;
		if (com->hdkc_buflen == 0)
			return (EINVAL);
		break;

	case IP_FORMAT:
	case IP_REALLOC:
		if (com->hdkc_buflen != 0)
			return (EINVAL);
		break;
	default:
		DPRINTF(ID_IOCTL_CMD,
		    ("id_ioctl_cmd: Unknown ioctl cmd 0x%x\n",
		    opcode));
		return (EINVAL);
	}

	/*
	 * Don't allow more than max at once.
	 */
	if (com->hdkc_buflen > ID_MAXBUFSIZE)
		return (EINVAL);

	/*
	 * If this command moves data, we need to map
	 * the user buffer into DVMA or IPI space.
	 */
	if (com->hdkc_buflen > 0) {
		if (com->hdkc_flags & HDK_KBUF) {
			uaddr = com->hdkc_bufaddr;
		} else {
			uaddr = kmem_alloc(com->hdkc_buflen, KM_SLEEP);
			if ((flags & B_READ) == 0) {
				if (copyin(com->hdkc_bufaddr, uaddr,
				    com->hdkc_buflen)) {
					kmem_free(uaddr, com->hdkc_buflen);
					DPRINTF(ID_IOCTL_CMD, ("id_ioctl_cmd:"
					    " EFAULT copyin udata\n"));
					return (EFAULT);
				}
			}
		}
		bp = getrbuf(1);
		bp->b_flags = B_BUSY | flags;
		bp->b_un.b_addr = uaddr;
		bp->b_bcount = com->hdkc_buflen;
		bp->b_resid = 0;
		bp->b_blkno = com->hdkc_blkno;
	}

	/*
	 * Set IPI layer flags.
	 */
	ipi_flags = 0;
	if (com->hdkc_flags & HDK_DIAGNOSE)
		ipi_flags |= IP_DIAGNOSE;
	if (com->hdkc_flags & HDK_SILENT)
		ipi_flags |= IP_SILENT;

	/*
	 * Execute the command.
	 */
	mutex_enter(&ipi_lock);
	if (err == 0) {
		switch (opcode) {
		case IP_FORMAT:
			err = id_format(un, com->hdkc_blkno, com->hdkc_secnt,
				opmod);
			break;

		case IP_READ:
			err = id_rdwr(un, bp, com->hdkc_blkno, ipi_flags,
			    IP_READ);
			break;

		case IP_WRITE:
			err = id_rdwr(un, bp, com->hdkc_blkno, ipi_flags,
			    IP_WRITE);
			break;
		case IP_READ_BUF:
			err = id_rdwr(un, bp, com->hdkc_blkno, ipi_flags,
			    IP_READ_BUF);
			break;

		case IP_WRITE_BUF:
			err = id_rdwr(un, bp, com->hdkc_blkno, ipi_flags,
			    IP_WRITE_BUF);
			break;

		case IP_READ_PHECC:
			err = id_rdwr(un, bp, com->hdkc_blkno, ipi_flags,
			    IP_READ_PHECC);
			break;

		case IP_WRITE_PHECC:
			err = id_rdwr(un, bp, com->hdkc_blkno, ipi_flags,
			    IP_WRITE_PHECC);
			break;

		case IP_READ_DEFLIST:
		case IP_WRITE_DEFLIST:
			err = id_rdwr_deflist(un, bp, opmod);
			break;

		case IP_REALLOC:
			err = id_realloc(un, com->hdkc_blkno, com->hdkc_secnt,
				opmod);
			break;

		case IP_ATTRIBUTES:
		default:
			err = EINVAL;
			break;
		}
	}


	if (err && (com->hdkc_flags & HDK_DIAGNOSE)) {
		un->un_diag.hdkd_errcmd = com->hdkc_cmd;
		if (bp && (bp->b_flags & B_ERROR)) {
			un->un_diag.hdkd_errsect = bp->b_blkno;
			un->un_diag.hdkd_severe = IDE_SEV(bp->b_error);
			un->un_diag.hdkd_errno = bp->b_error;
		} else {
			un->un_diag.hdkd_errsect = com->hdkc_blkno;
			un->un_diag.hdkd_severe = HDK_FATAL;
			un->un_diag.hdkd_errno = IDE_FATAL;
		}

	}
	mutex_exit(&ipi_lock);

	if (bp) {
		if ((com->hdkc_flags & HDK_KBUF) == 0) {
			if ((bp->b_flags & (B_READ|B_ERROR)) == B_READ) {
				if (copyout(bp->b_un.b_addr, com->hdkc_bufaddr,
					    com->hdkc_buflen - bp->b_resid)) {
					err = EFAULT;
				}
			}
			kmem_free(uaddr, com->hdkc_buflen);
		}
		freerbuf(bp);
	}
	if (err) {
		DPRINTF(ID_IOCTL_CMD,
		    ("id_ioctl_cmd: id%3x err %d (0x%x)\n",
		    un->un_unit, err, err));
	}
	return (err);
}

/*
 * This routine verifies that the block read is indeed a disk label.
 */
static int
islabel(struct id_unit *un, register struct dk_label *l)
{
	if (l->dkl_magic != DKL_MAGIC)
		return (0);
	if (!ck_cksum(l)) {
		cmn_err(CE_WARN, "id%d: corrupt label", un->un_unit);
		return (0);
	}
	return (1);
}

/*
 * This routine checks the checksum of the disk label.
 * It is used by islabel().
 */
static int
ck_cksum(register struct dk_label *l)
{
	register short *sp, sum = 0;
	register short count = sizeof (struct dk_label)/sizeof (short);

	sp = (short *)l;
	while (count--)
		sum ^= *sp++;
	return (sum ? 0 : 1);
}

/*
 * This routine puts the label information into the various parts of
 * the unit structure.  It is always called at disk interrupt priority.
 */
static int
uselabel(register struct id_unit *un, register struct dk_label *l)
{
	register struct dk_geom	*g = &un->un_g;
	int	i, intrlv;
	u_int instance = ddi_get_instance(un->un_dip);

	/*
	 * Check the label geometry against the geometry values read
	 * from the physical disk configuration attribute parameter.
	 * If they don't match, take the ones from the label, since they
	 * affect conversion of the partition starting cylinder to block number.
	 */
	g->dkg_acyl = g->dkg_pcyl - g->dkg_ncyl;	/* for checking */
	if (l->dkl_ncyl > g->dkg_ncyl || l->dkl_pcyl > g->dkg_pcyl ||
			l->dkl_acyl < g->dkg_acyl ||
			g->dkg_nhead != l->dkl_nhead ||
			g->dkg_nsect != l->dkl_nsect ||
			g->dkg_rpm != l->dkl_rpm) {
		cmn_err(CE_WARN, "id%d: warning: label doesn't match IPI "
		    "attribute info\n", instance);
		cmn_err(CE_CONT, "?id%d:label ncyl %d pcyl %d acyl %d "
		    "head %d sect %d rpm %d\n",
		    instance, l->dkl_ncyl, l->dkl_pcyl, l->dkl_acyl,
		    l->dkl_nhead, l->dkl_nsect, l->dkl_rpm);
		cmn_err(CE_CONT, "?id%d: geom ncyl %d pcyl %d acyl %d "
		    "head %d sect %d rpm %d\n",
		    instance, g->dkg_ncyl, g->dkg_pcyl, g->dkg_acyl,
		    g->dkg_nhead, g->dkg_nsect, g->dkg_rpm);
	}
	g->dkg_intrlv = l->dkl_intrlv;
	g->dkg_nhead = l->dkl_nhead;
	g->dkg_nsect = l->dkl_nsect;
	g->dkg_rpm = l->dkl_rpm;
	g->dkg_ncyl = l->dkl_ncyl;
	g->dkg_pcyl = l->dkl_pcyl;
	g->dkg_acyl = l->dkl_acyl;
	g->dkg_write_reinstruct = l->dkl_write_reinstruct;
	g->dkg_read_reinstruct = l->dkl_read_reinstruct;

	/*
	 * Fill in the logical partition map.
	 */
	for (i = 0; i < NDKMAP; i++)
		un->un_lpart[i].un_map = l->dkl_map[i];
	id_update_map(un);	/* update map with geometry info */
	bcopy((caddr_t) l->dkl_asciilabel, (caddr_t) un->un_asciilabel,
	    LEN_DKL_ASCII);
	un->un_vtoc = l->dkl_vtoc;
	un->un_flags |= ID_LABEL_VALID;
}

/*
 * Read or write disk data.
 *
 * The block number is absolute:  no patrition mapping is needed.
 *
 * Returns non-zero error number on failure.
 */
/* ARGUSED */
static int
id_rdwr(
	register struct id_unit	*un,	/* unit structure pointer */
	register struct buf	*bp,	/* buffer info */
	daddr_t	block,			/* starting physical block number */
	long	ipi_flags,
	int 	opcode)			/* ipi3 opcode */
{
	struct ipiq		*q;
	int			errno = 0;	/* error return code */
	int			nblks;

	if ((q = ipi_setup(un->un_ipi_addr, bp, un->un_ctlr->c_rw_cmd_len,
			MAX_RESPLEN, IPI_SLEEP, (int)ipi_flags)) == NULL)
		return (EIO);
	nblks = NBLKS(bp->b_bcount, un);
	q->q_errblk = (long)block;
	q->q_cmd->hdr_opcode = opcode;

	/*
	 * Construct IPI-3 packet.
	 */
	id_build_rdwr(q, un, block, nblks);

	/*
	 * Send command.
	 */
	if ((errno = id_send_cmd(q, (long)IP_ABS_BLOCK, ID_ASYNCHWAIT)) == 0 &&
			q->q_result != IP_SUCCESS)
	{
		bp->b_blkno = (daddr_t)q->q_errblk;
		errno = EIO;
	}
	ipi_free(q);
	return (errno);
}

/*
 * Format disk.
 * If first_block is less than zero, format entire disk.
 */
static int
id_format(
	register struct id_unit	*un,	/* unit structure pointer */
	daddr_t		first_block,	/* first block number */
	int		nblocks,	/* block count, all if < 0 */
	int		opmod)		/* opcode modifier */
{
	struct ipiq		*q;
	int			errno = 0;	/* error return code */
	int			blk_per_cyl;
	struct ipi3header	*ip;
	int			i;
	char			*cp;

	/*
	 * If a block number range is specified, make sure it is
	 * on a cylinder boundary.
	 */
	if (nblocks > 0 || first_block != 0) {
		blk_per_cyl = un->un_g.dkg_nsect;
		if ((first_block % blk_per_cyl) || (nblocks % blk_per_cyl))
			return (EINVAL);
	}

	if ((q = ipi_setup(un->un_ipi_addr, (struct buf *)NULL, sizeof (*ip),
			MAX_RESPLEN, IPI_SLEEP, 0)) == NULL)
		return (EIO);

	/*
	 * Form IPI-3 Command packet.
	 */
	ip = q->q_cmd;
	ip->hdr_opcode = IP_FORMAT;
	ip->hdr_mods = opmod | IP_OM_BLOCK;

	cp = (char *)(ip + 1);				/* point past header */

	/*
	 * Insert block size parameter, if used.
	 */
	if ((un->un_ctlr->c_flags & ID_NO_BLK_SIZE) == 0) {
		for (i = (int)(cp + 2); (i % sizeof (long)) != 0; i++)
			*cp++ = 0;			/* pad */
		*cp++ = sizeof (struct bsize_parm) + 1;	/* parm + id */
		*cp++ = BSIZE_PARM;
		((struct bsize_parm *) cp)->blk_size = DEV_BSIZE;
		cp += sizeof (struct bsize_parm);
	}

	/*
	 * Insert extent parameter, if needed.
	 */
	if (nblocks > 0 || first_block != 0) {
		for (i = (int)(cp + 2); (i % sizeof (long)) != 0; i++)
			*cp++ = 0;			/* pad */
		*cp++ = sizeof (struct cmdx_parm) + 1;	/* parm + id */
		*cp++ = CMD_EXTENT;
		((struct cmdx_parm *) cp)->cx_count = nblocks;
		((struct cmdx_parm *) cp)->cx_addr = first_block;
		cp += sizeof (struct cmdx_parm);
	}

	ip->hdr_pktlen = (cp - (char *)ip) - sizeof (ip->hdr_pktlen);

	q->q_dev = (caddr_t)un;
	q->q_time = 0;				/* no timeout */

	/*
	 * Send command.
	 */
	if ((errno = id_send_cmd(q, (long)IP_ABS_BLOCK, ID_ASYNCHWAIT)) == 0) {
		if (q->q_result != IP_SUCCESS) {
			cmn_err(CE_WARN, "id%d: id_format failed. result %x",
				ddi_get_instance(un->un_dip), q->q_result);
			errno = EIO;
		}
	}

	ipi_free(q);
	return (errno);
}

/*
 * Read or write defect list.
 */
static int
id_rdwr_deflist(
	register struct id_unit	*un,	/* unit structure pointer */
	register struct buf	*bp,	/* buffer */
	int			opmod)	/* opcode modifier */
{
	struct ipiq		*q;
	int			errno = 0;	/* error return code */
	struct ipi3header	*ip;
	int			i;
	char			*cp;

	if ((q = ipi_setup(un->un_ipi_addr, bp, sizeof (*ip),
			MAX_RESPLEN, IPI_SLEEP, 0)) == NULL)
		return (EIO);

	/*
	 * Form IPI-3 Command packet.
	 */
	ip = q->q_cmd;
	ip->hdr_opcode =
		(bp->b_flags & B_READ) ? IP_READ_DEFLIST : IP_WRITE_DEFLIST;
	ip->hdr_mods = opmod;
	cp = (char *)(ip + 1);				/* point past header */

	/*
	 * Add Transfer notification if required.
	 */
	if (q->q_tnp_len == sizeof (caddr_t)) {
		for (i = (int)(cp + 2); (i % sizeof (caddr_t)) != 0; i++)
			*cp++ = 0;			/* pad */
		*cp++ = sizeof (caddr_t) + 1;
		*cp++ = XFER_NOTIFY;
		bcopy(q->q_tnp, cp, sizeof (caddr_t));
		cp += sizeof (caddr_t);
	} else if (q->q_tnp_len > 0) {
		*cp++ = q->q_tnp_len + 1;
		*cp++ = XFER_NOTIFY;
		bcopy(q->q_tnp, cp, q->q_tnp_len);
		cp += q->q_tnp_len;
	}

	/*
	 * Insert Request Parameters as Data Parameter.
	 */
	*cp++ = 3;				/* parameter length */
	*cp++ = ATTR_REQPARM;			/* request parm parameter */
	if (un->un_ctlr->c_ctype == DKC_SUN_IPI1)
		*cp++ = RESP_AS_NDATA;
	else
		*cp++ = RESP_AS_DATA;		/* parms as data */
	*cp++ = DEFLIST_TRACK;			/* track defects list parm */

	/*
	 * Add command extent parameter for controllers that need it.
	 */
	if (un->un_ctlr->c_ctype == DKC_SUN_IPI1) {
		for (i = (int)(cp + 2); (i % sizeof (long)) != 0; i++)
			*cp++ = 0;			/* pad */
		*cp++ = sizeof (struct cmdx_parm) + 1;	/* len including ID */
		*cp++ = CMD_EXTENT;
		((struct cmdx_parm *) cp)->cx_count = bp->b_bcount;
		((struct cmdx_parm *) cp)->cx_addr = 0;
		cp += sizeof (struct cmdx_parm);
	}

	ip->hdr_pktlen = (cp - (char *)ip) - sizeof (ip->hdr_pktlen);

	q->q_dev = (caddr_t)un;
	bp->b_resid = bp->b_bcount;

	/*
	 * Send command.
	 */
	errno = id_send_cmd(q,
	    (long)IP_RESP_SUCCESS | IP_ABS_BLOCK | IP_BYTE_EXT, ID_ASYNCHWAIT);
	if (errno == 0) {
		if (q->q_result != IP_SUCCESS) {
			bp->b_blkno = (daddr_t)q->q_errblk;
			cmn_err(CE_WARN, "id%d: id_rdwr_deflist failed. "
			    "result %x\n", ddi_get_instance(un->un_dip),
			    q->q_result);
			errno = EIO;
		} else if (q->q_resp) {
			/*
			 * Handle response extent or parameter length
			 * parameter.
			 * This will set the residual count in the buffer.
			 */
			ipi_parse_resp(q, id_deflist_table, (caddr_t)bp);
		}
	}
	ipi_free(q);
	return (errno);
}

/*
 * Handle response extent parameter from read/write defect list,
 * or possibly a read or write command.
 */
/* ARGSUSED */
static int
id_respx(
	struct ipiq		*q,	/* request */
	int			id,	/* parameter ID - not used */
	struct respx_parm	*rp,	/* parameter */
	int			len,	/* parameter length - not used */
	struct buf		*bp)	/* buffer */
{
	register struct ipi3header *ip = (struct ipi3header *)q->q_cmd;
	struct id_unit *un;
	int rval;

	rval = 0;
	if (bp != NULL) {
		q->q_errblk = rp->rx_addr;
		if (q->q_flag & IP_BYTE_EXT) {
			bp->b_resid = rp->rx_resid;
		} else if ((un = (struct id_unit *)q->q_dev) != NULL) {
			bp->b_resid = rp->rx_resid << un->un_log_bshift;
		}
		if (bp->b_resid && (ip->hdr_opcode == IP_READ ||
		    ip->hdr_opcode == IP_WRITE)) {
			DPRINTF(ID_ERROR,
			    ("id%d: Response Extent on %s resid %d\n",
			    un->un_unit, (ip->hdr_opcode == IP_READ) ?
			    "read" : "write", bp->b_resid));
			rval = IE_RETRY;
		}
	}
	return (rval);
}


/*
 * Handle parameter length parameter from read/write defect list.
 */
/* ARGSUSED */
static int
id_deflist_parmlen(
	struct ipiq		*q,	/* request */
	int			id,	/* parameter ID - not used */
	struct parmlen_parm	*rp,	/* parameter */
	int			len,	/* parameter length - not used */
	struct buf		*bp)	/* buffer */
{
	bp->b_resid = bp->b_bcount - rp->parmlen;
	return (0);
}

/*
 * Reallocate a defective block.
 */
static int
id_realloc(
	register struct id_unit	*un,	/* unit structure pointer */
	daddr_t		first_block,	/* first block number */
	int		nblocks,	/* block count, all if < 0 */
	int		opmod)		/* opcode modifier */
{
	struct ipiq		*q;
	int			errno = 0;	/* error return code */
	struct ipi3header	*ip;
	int			i;
	char			*cp;

	if (nblocks <= 0)
		return (EINVAL);

	if ((q = ipi_setup(un->un_ipi_addr, (struct buf *)NULL,
			sizeof (*ip) + sizeof (struct cmdx_parm) +
			sizeof (long), MAX_RESPLEN, IPI_SLEEP, 0)) == NULL)
		return (EIO);

	/*
	 * Form IPI-3 Command packet.
	 */
	ip = q->q_cmd;
	ip->hdr_opcode = IP_REALLOC;
	ip->hdr_mods = opmod | IP_OM_BLOCK;

	cp = (char *)(ip + 1);				/* point past header */

	/*
	 * Insert extent parameter, if needed.
	 */
	if (nblocks > 0 || first_block != 0) {
		for (i = (int)(cp + 2); (i % sizeof (long)) != 0; i++)
			*cp++ = 0;			/* pad */
		*cp++ = sizeof (struct cmdx_parm) + 1;	/* parm + id */
		*cp++ = CMD_EXTENT;
		((struct cmdx_parm *) cp)->cx_count = nblocks;
		((struct cmdx_parm *) cp)->cx_addr = first_block;
		cp += sizeof (struct cmdx_parm);
	}

	ip->hdr_pktlen = (cp - (char *)ip) - sizeof (ip->hdr_pktlen);

	q->q_dev = (caddr_t)un;

	/*
	 * Send command.
	 */
	if ((errno = id_send_cmd(q, (long)IP_ABS_BLOCK, ID_ASYNCHWAIT)) == 0) {
		if (q->q_result != IP_SUCCESS) {
			cmn_err(CE_WARN, "id%d: id_realloc failed. result %x"
			    "\n", ddi_get_instance(un->un_dip), q->q_result);
			errno = EIO;
		}
	}

	ipi_free(q);
	return (errno);
}

/*
 * Build attribute command.
 *	Used only during recovery.  Leaves the number of parameters read
 *	in c->c_rec_data or un->un_rec_data.  (xxx - ugly side-effect).
 */
static struct ipiq *
id_build_attr_cmd(
	struct id_ctlr	*c,		/* controller */
	struct id_unit	*un,		/* unit (may be NULL) */
	register struct ipi_resp_table *rt,	/* response table */
	int	(*callback)())		/* callback routine for ipi_setup */
{
	register struct ipi_resp_table *rtp;	/* response table pointer */
	struct ipiq		*q;
	int			nparms;		/* number of parameter IDs */
	u_char			parms[ID_MAX_PARMS];
	u_char			*cp;
	int			addr;		/* IPI device address */
	struct ipi3header	*ip;
	u_char			*pp;		/* parameter pointer */
	int			len;		/* command length */

	cp = parms;
	nparms = 0;
	for (rtp = rt; rtp->rt_parm_id != 0 && nparms < (u_int)c->c_max_parms;
	    rtp++) {
		if (rtp->rt_parm_id == ATTR_SLVCNF_BIT &&
				(c->c_flags & ID_NO_RECONF))
			continue;
		*cp++ = rtp->rt_parm_id;
		nparms++;
	}
	if (un) {
		un->un_recover.rec_data = rtp - rt;
		addr = un->un_ipi_addr;
	} else {
		c->c_recover.rec_data = rtp - rt;
		addr = c->c_ipi_addr;
	}
	if (nparms <= 0)
		return (NULL);
	/*
	 * Figure length of command packet from table size.
	 * Doing this linearly is very cheap, since the tables are always short.
	 * Length is header + parm len, id, flags, + one for each attribute id.
	 */
	len = sizeof (struct ipi3header) + 3 + nparms;

	if ((q = ipi_setup(addr, (struct buf *)NULL, len, MAX_RESPLEN,
			callback, 0)) == NULL)
		return (q);

	/*
	 * Form IPI-3 Command packet.
	 */
	ip = (struct ipi3header *)q->q_cmd;
	bzero ((caddr_t)ip, (u_int)len);

	ip->hdr_opcode = IP_ATTRIBUTES;
	ip->hdr_mods = IP_OM_REPORT;

	/*
	 * Build request parameters parameter.
	 */
	pp = cp = (u_char *)(ip + 1);	/* point to start of parameters */
	cp++;				/* skip parameter length */
	*cp++ = ATTR_REQPARM;		/* request parm parameter */
	*cp++ = RESP_AS_PKT;		/* parameters in response */

	/*
	 * Insert parameter IDs into request parm parameter.
	 */
	bcopy((caddr_t)parms, (caddr_t)cp, (u_int)nparms);
	cp += nparms;

	/*
	 * Set parameter length and packet length.
	 */
	*pp = (cp - pp) - sizeof (*pp);
	ip->hdr_pktlen = (cp - (u_char *)ip) - sizeof (ip->hdr_pktlen);
	if (ip->hdr_pktlen + 2 != len)
		cmn_err(CE_WARN, "id_build_attr_cmd: miscalculated len %d "
		    "pktlen %d", len, ip->hdr_pktlen);
	q->q_dev = (caddr_t)un; 		/* may be NULL */
	return (q);
}

/*
 * Build set attribute command.
 *	Used only during recovery.  Leaves the number of parameters read
 *	in c->c_rec_data or un->un_rec_data.  (xxx - ugly side-effect).
 */
static struct ipiq *
id_build_set_attr_cmd(
	struct id_ctlr	*c,		/* controller */
	struct id_unit	*un,		/* unit (may be NULL) */
	register struct ipi_resp_table *rtp,	/* response table */
	int	(*callback)())		/* callback routine for ipi_setup */
{
	struct ipiq		*q;
	u_char			*cp;
	int			addr;		/* IPI device address */
	struct ipi3header	*ip;
	int			len;		/* command length */
	int			nparms;		/* number of parameters */
	caddr_t			arg;		/* arg to parameter function */

	if (rtp->rt_parm_id)
		nparms = 1;
	else
		nparms = 0;
	if (un) {
		un->un_recover.rec_data = nparms;
		addr = un->un_ipi_addr;
		arg = (caddr_t)un;
	} else {
		c->c_recover.rec_data = nparms;
		addr = c->c_ipi_addr;
		arg = (caddr_t)c;
	}
	if (nparms <= 0)
		return (NULL);
	/*
	 * Figure length of command packet from parameter size.
	 * Length is header + parm len, id, flags, + one for each attribute id.
	 */
	len = sizeof (struct ipi3header) + 3 + rtp->rt_min_len;

	if ((q = ipi_setup(addr, (struct buf *)NULL, len, MAX_RESPLEN,
			callback, 0)) == NULL)
		return (q);

	/*
	 * Form IPI-3 Command packet.
	 */
	ip = (struct ipi3header *)q->q_cmd;
	bzero ((caddr_t)ip, (u_int)len);

	ip->hdr_opcode = IP_ATTRIBUTES;
	ip->hdr_mods = IP_OM_LOAD;

	/*
	 * Insert parameter ID into request parm parameter.
	 */
	cp = (u_char *)(ip + 1);
	while (((int)cp + 2) % sizeof (long) != 0)
		*cp++ = 0;			/* pad for alignment */
	*cp++ = rtp->rt_min_len + 1;		/* length (including ID byte) */
	*cp++ = rtp->rt_parm_id;		/* parameter ID */
	(*rtp->rt_func)(q, rtp->rt_parm_id, cp, rtp->rt_min_len, arg);
	cp += rtp->rt_min_len;

	/*
	 * Set parameter length and packet length.
	 */
	ip->hdr_pktlen = (cp - (u_char *)ip) - sizeof (ip->hdr_pktlen);
	q->q_dev = (caddr_t)un; 		/* may be NULL */
	return (q);
}


/*
 * This routine prints out an error message with the appropriate device
 * or controller number and the block number if known.  The message may
 * be NULL, in which case no newline is printed, or would be if CE_WARN
 * allowed us to do what we wanted. This will be fixed at a later date.
 */
static void
id_printerr(struct ipiq *q, char *msg)
{
	char localbuf[64], nbuf[64];
	register struct buf *bp;
	register struct id_unit *un;
	register struct opcode_name *np;
	struct un_lpart	*lp;

	if (q->q_flag & IP_SILENT)
		return;

	if ((un = (struct id_unit *)q->q_dev) != NULL) {
		if ((bp = q->q_buf) != NULL) {
			if ((un->un_flags & ID_LABEL_VALID) &&
			    !(q->q_flag & IP_ABS_BLOCK)) {
				lp = &un->un_lpart[ID_LPART(bp->b_edev)];
				sprintf(localbuf, "id%d%c: block %d (%d abs) ",
				    un->un_unit, ID_LPART(bp->b_edev) + 'a',
				    q->q_errblk - lp->un_blkno, q->q_errblk);
			} else {
				sprintf(localbuf, "id%d: block %d ",
				    un->un_unit, q->q_errblk);
			}
		} else {
			sprintf(localbuf, "id%d ", un->un_unit);
		}
	} else if (q->q_ctlr) {
		sprintf(localbuf, "ipi3sc%d ",
		    ddi_get_instance(((struct id_ctlr *)(q->q_ctlr))->c_dip));
	} else {
		sprintf(localbuf, "id @ IPI 0x%x ", q->q_csf);
	}
	for (np = opcode_name; np->name; np++) {
		if (np->opcode == q->q_cmd->hdr_opcode) {
			break;
		}
	}
	if (np->name == NULL) {
		sprintf(nbuf, ": op = 0x%x: ", q->q_cmd->hdr_opcode);
	} else {
		sprintf(nbuf, ": %s: ", np->name);
	}
	if (msg)  {
		cmn_err(CE_WARN, "?%s%s%s\n", localbuf, nbuf, msg);
	} else {
		cmn_err(CE_WARN, "?%s%s", localbuf, nbuf);
	}
}

/*
 * Watchdog for idle controllers or devices that have gone away.
 */
static void
id_watch(void)
{
	struct id_unit	**unp;
	struct id_unit	*un;
	struct id_ctlr	*c;
	struct ipiq	*q;

	mutex_enter(&ipi_lock);
	if (id_watch_enable == 0)		/* patchable enable/disable */
		goto resched;

	for (unp = id_unit; unp != NULL && unp < &id_unit[nid]; unp++) {
		if ((un = *unp) == NULL)
			continue;
		/*
		 * If the unit isn't idle, assume the command timeout
		 * will trigger if the device goes offline.
		 */
		if (un->un_cmd_q > 0) {
			un->un_idle_time = 0;
			continue;
		}
		/*
		 * If the unit is idle, add the interval since we last
		 * checked to the idle time.  This exaggerates a bit.
		 */
		un->un_idle_time += id_watch_time;

		/*
		 * If the unit has been idle for too long, issue a REPORT
		 * STATUS command.
		 */
		if ((u_int)un->un_idle_time > id_max_idle) {
			c = un->un_ctlr;
			if (!IE_STAT_READY(un->un_flags) ||
					!IE_STAT_READY(c->c_flags))
				continue;

			q = ipi_setup(un->un_ipi_addr, (struct buf *)NULL,
				sizeof (struct ipi3header), MAX_RESPLEN,
				IPI_NULL, 0);
			if (q == NULL)
				continue;

			q->q_cmd->hdr_opcode = IP_REPORT_STAT;
			q->q_cmd->hdr_mods = IP_OM_CONDITION;
			q->q_cmd->hdr_pktlen = IPI_HDRLEN;
			q->q_dev = (caddr_t)un;
			q->q_time = id_rec_timeout;

			un->un_cmd_q++;
			c->c_cmd_q++;
			c->c_cmd_q_len += sizeof (struct ipi3header);

			ipi_start(q, (long)IP_RESP_SUCCESS, id_watch_intr);

			un->un_idle_time = 0;
		}
	}
resched:
	mutex_exit(&ipi_lock);
	(void) timeout(id_watch, (caddr_t)NULL,
	    id_watch_time * drv_usectohz(1000000));
}

/*
 * Interrupt handler for watchdog.
 */
static void
id_watch_intr(struct ipiq *q)
{
	if (q) {
		id_cmd_intr(q);
		switch (q->q_result) {
		case IP_SUCCESS:
			(void) id_error_parse(q, ipi_cond_table, id_error,
				(struct id_ctlr *)q->q_ctlr,
				(struct id_unit *)q->q_dev, IE_FAC);
			ipi_free(q);
			break;
		case IP_MISSING:
			DPRINTF(ID_INTR,
			    ("id_watch_intr: calling "
			    "id_missing_req\n"));
			DPRINTF(ID_INTR,
			    ("id_watch_intr: #retry = %d, "
			    "timeout= %d, refnum=%x\n", q->q_retry,
			    q->q_time, q->q_refnum));
			IPI_PRINT_CMD(ID_INTR,
			    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt5"));

			id_missing_req(q);

			DPRINTF(ID_INTR,
			    ("id_watch_intr: processed "
			    "id_missing_req\n"));
			DPRINTF(ID_INTR,
			    ("id_watch_intr: #retry = %d, "
			    "timeout= %d,refnum=%x\n", q->q_retry,
			    q->q_time, q->q_refnum));
			IPI_PRINT_CMD(ID_INTR,
			    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt6"));

			break;
		default:
			ipi_free(q);
			break;
		}
	}
}

/*
 * Walk the table for each parameter in the response given.
 * If any action should be taken, take it by calling the function given.
 *
 * Remember, speed is not important here.  Robustness and code size are.
 */
static int
id_error_parse(
	register struct ipiq	*q,	/* request with response */
	struct ipi_err_table *err_table,
	int		(*fcn)(),	/* function to handle errors */
	struct id_ctlr	*c,
	struct id_unit	*un,
	register int	flags)		/* initial error flags */
{
	register struct ipi_err_table	*etp;	/* error table pointer */
	register struct ipi3resp *rp;
	register u_char	*cp;
	struct {			/* parameter unpacking buffer */
		long	align;		/* to force alignment */
		u_char	pad[2];		/* to maintain alignment for buf */
		u_char	len;		/* parameter length */
		u_char	id;		/* parameter ID */
		u_char	buf[254];	/* rest of parameter (after len/ID) */
	} parm;
	u_char		*pp;		/* parameter pointer */
	int		id;		/* parameter id */
	int		plen;		/* parameter length */
	int		rlen;		/* response length */
	int		pflags;		/* flags on parameter */
	int		bflags;		/* flags on bit */
	int		result;		/* result for current check */
	int		dryrun;		/* set during dry run */

	/*
	 * The table is read twice, once to see if any print flags are set and
	 * again to do the real work.
	 */
	dryrun = 1;
loop:
	if ((rp = q->q_resp) == NULL) {
		id_printerr(q, "id_error_parse: no response where expected");
		return (IE_CMD);
	}
	rlen = rp->hdr_pktlen + sizeof (rp->hdr_pktlen)
		- sizeof (struct ipi3resp);
	cp = (u_char *)rp + sizeof (struct ipi3resp);

	/* ipi_print_resp(IPI_CHAN(q->q_csf), rp, "response of error"); */

	for (; rlen > 0; cp += plen) {
		if ((plen = cp[0] + 1) > rlen)
			break;
		rlen -= plen;
		if (plen <= 1)
			continue;	/* padding byte */

		/*
		 * Find parameter ID in the table.
		 */
		id = cp[1];
		pflags = 0;
		for (etp = err_table; etp->et_mask; etp++) {
			if (etp->et_byte != 0)
				continue;
			if (etp->et_parmid == id)
				break;
			if (etp->et_parmid + IPI_FAC_PARM == id) {
				pflags |= IE_FAC;
				break;
			}
		}

		/*
		 * If parameter not found in table, skip it.
		 */
		if (etp->et_mask == 0)
			continue;
		/*
		 * Check (and fix) alignment if the parameter contains more
		 * than just the length and parameter ID.
		 */
		pp = cp;
		if (plen > 2 && (((int)cp + 2) % sizeof (long)) != 0) {
			pp = &parm.len;
			bcopy((caddr_t)cp, (caddr_t)pp, (u_int)plen);
		}

		/*
		 * Set flags according to flags found in ID entry.
		 */
		pflags |= etp->et_flags & ~IE_MASK | flags;
		flags |= pflags & IE_RESP_MASK;
		result = etp->et_flags & IE_MASK;
		if (!dryrun || (pflags & IE_FIRST_PASS)) {
			if (pflags & (IE_MSG | IE_PRINT))
				id_printerr(q, (char *)NULL);
			/*
			 * run handler for parameter.
			 */
			flags |= (*fcn)(q, c, un, result, pflags,
				etp->et_msg, pp);
		}

		/*
		 * Test each condition mentioned in the table until
		 * the next parameter ID entry.
		 */
		bflags = 0;			/* in case no bit matches */
		while ((++etp)->et_byte) {
			if (etp->et_byte + 1 < plen &&
				(etp->et_mask & cp[etp->et_byte + 1])) {
				bflags = etp->et_flags & ~IE_MASK | pflags;
				flags |= bflags & IE_RESP_MASK;
				result = etp->et_flags & IE_MASK;
				if (!dryrun) {
					if ((bflags ^ pflags) & IE_MSG)
						id_printerr(q, (char *)NULL);
					/*
					 * run handler for this match.
					 */
					flags |= (*fcn)(q, c, un, result,
						bflags, etp->et_msg, pp);
				}
			}
		}
		if (!dryrun && ((pflags | bflags) & (IE_MSG | IE_PRINT)) &&
				!(q->q_flag & IP_SILENT))
			cmn_err(CE_CONT, "?\n");
	}
	if (dryrun) {
		dryrun = 0;
		goto loop;
	}
	if ((flags & IE_DUMP) && !(q->q_flag & IP_SILENT)) {
		IPI_PRINT_CMD(ID_ERROR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "command in error"));
		IPI_PRINT_RESP(ID_ERROR,
		    (IPI_CHAN(q->q_csf), rp, "response of error"));
	}
	if (!(flags & IE_DUMP)) {
		IPI_PRINT_CMD(ID_ERROR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "command to debug "));
		IPI_PRINT_RESP(ID_ERROR,
		    (IPI_CHAN(q->q_csf), rp, "response to debug "));
	}
	return (flags);
}

/*
 * Missing interrupt recovery.
 *
 * When an IPI command fails to give a completion response in the allotted
 * time, this routine is called.
 *
 * The recovery method:
 *
 * The point of probable failure is determined by attempting to communicate
 * with the nearest component first and working out on the channel until
 * the problem area is determined.
 *
 * First, a NOP command is sent to the channel adaptor board.  If that times
 * out, the channel board is reset, the controllers reset, and all outstanding
 * I/O is re-issued.
 *
 * xxx - a method to test whether one controller or an entire channel is bad
 * must be developed.
 *
 * If the channel board is OK, a NO-Op command is issued to the particular
 * slave device.  If that times out, the controller is reset and all
 * outstanding I/O is re-issued.
 *
 * If the slave is OK, the command is aborted and re-issued.  After a number
 * of retries, the command is considered to have failed and an error is issued.
 *
 * Alternate Reverse order method:
 *
 * This is not currently used, but could be a better way of doing things.
 *
 * If not an Abort command, issue an Abort command in case the hang up is
 * in the disk or string controller.  Mark the controller so that no other
 * commands will be issued to the controller until the abort comes back.
 *
 * If an Abort command fails or times out, reset the slave.  If that times out,
 * reset the channel and all the slaves on it.  If that times out,
 * reset the entire board (all channels).
 *
 * Some controllers may not be able to accept aborts for individual commands.
 * Handle these by escalating to doing a reset of the controller.
 *
 * After abort/reset processing, re-issue any commands that were outstanding
 * but hadn't completed.
 *
 * Always called with interrupts masked.
 *
 * If q has IP_SYNC flag set, will not return until recovery completed or
 * failure has occurred.  Otherwise, just starts recovery.  The interrupts
 * generated will continue the recovery.
 */
static void
id_missing_req(register struct ipiq *q)
{
	register struct id_ctlr		*c;
	struct id_unit		*un;
	int	s;
	int	unit;
	int	id;
	int	parm;
	int	errno = 0;

	if ((c = (struct id_ctlr *)q->q_ctlr) == NULL) {
		id_printerr(q, "missing rupt. q_ctlr NULL");
		return;
	}

	/*
	 * If recovery is already in progress, return.
	 */
	if (c->c_flags & IE_RECOVER) {
		id_printerr(q, "missing interrupt - recovery in progress");
		/* missing interrupt trace */

		IPI_PRINT_CMD(RECOVERY_DEBUG,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt7"));
		DPRINTF(RECOVERY_DEBUG,
		    ("id_missing_req: #retry = %d, "
		    "timeout= %d\n", q->q_retry, q->q_time));
		DPRINTF(RECOVERY_DEBUG,
		    (" #commands to disk= %d\n",
		    ((struct id_unit*)q->q_dev)->un_cmd_q));
		DPRINTF(RECOVERY_DEBUG,
		    (" #commands to controller= %d\n", c->c_cmd_q));

		/* missing interrupt trace end */
		return;
	} else {
		id_printerr(q, "missing interrupt - attempting recovery");
		/* missing interrupt trace */

		DPRINTF(RECOVERY_DEBUG,
		    ("id_missing_req: #retry = %d, "
		    "timeout= %d\n", q->q_retry, q->q_time));
		IPI_PRINT_CMD(RECOVERY_DEBUG,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "missing rupt7-a"));
		DPRINTF(RECOVERY_DEBUG,
		    (" #commands to disk= %d\n",
		    ((struct id_unit*)q->q_dev)->un_cmd_q));
		DPRINTF(RECOVERY_DEBUG,
		    (" #commands to controller= %d\n", c->c_cmd_q));

		/* missing interrupt trace end */
	}

	/*
	 * Setup controller in recovery mode.
	 */
	c->c_flags |= IE_RECOVER;
	c->c_flags &= ~IE_TRACE_RECOV;
	c->c_recover.rec_history = 0;
	c->c_recover.rec_state = IDR_TEST_BOARD;
	c->c_recover.rec_substate = 0;
	c->c_recover.rec_flags = (q->q_flag & IP_SYNC) | IP_NO_RETRY;
	(void) id_recover(c, (struct id_unit *)NULL);

	DPRINTF(RECOVERY_DEBUG,
	    ("id_missing_req: back from id_recover\n"));
}


/*
 * State transition table for recovery.
 */
struct id_next_state {
	char	ns_success;	/* next state if command successful */
	char	ns_failed;	/* next state if command failed */
	char	ns_failed_again; /* next state when command fails second time */
	char	*ns_msg;	/* message */
};

/*
 * Recovery table for controller.
 */
static struct id_next_state id_next_state[] = {
/*    present		next state	next state 	next state */
/*    state		on success	on failure 	on 2nd fail */

/*  0 IDR_NORMAL */	IDR_NORMAL,	IDR_NORMAL,	IDR_NORMAL,
	"recovery complete",
/*
 * Recovery from missing interrupt.
 */
/*  1 IDR_TEST_BOARD */	IDR_TEST_CHAN,	IDR_RST_BOARD,	IDR_REC_FAIL,
	"test board",
/*  2 IDR_RST_BOARD */	IDR_RST_CHAN,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"reset board",
/*  3 IDR_TEST_CHAN */	IDR_TEST_CTLR,	IDR_RST_CHAN,	IDR_RST_BOARD,
	"test chan",
/*  4 IDR_RST_CHAN */	IDR_RST_CTLR,	IDR_RST_BOARD,	IDR_REC_FAIL,
	"reset chan",
/*  5 IDR_TEST_CTLR */	IDR_IDLE_CTLR,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"test ctlr",
/*  6 IDR_RST_CTLR */	IDR_GET_XFR,	IDR_RST_CHAN,	IDR_REC_FAIL,
	"reset ctlr",
/*  7 IDR_GET_XFR */	IDR_SET_XFR,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"get xfr",
/*  8 IDR_SET_XFR */	IDR_STAT_CTLR,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"set xfr",
/*  9 IDR_STAT_CTLR */	IDR_ID_CTLR,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"stat ctlr",
/* 10 IDR_ID_CTLR */	IDR_ATTR_CTLR,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"id ctlr",
/* 11 IDR_ATTR_CTRL */	IDR_SATTR_CTLR1, IDR_RST_CTLR,	IDR_RST_CHAN,
	"attributes",
/* 12 IDR_SET_XFR1 */	IDR_RETRY,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"set xfr",
/* xxx - no path to IDR_ABORT for now (ISP-80 doesn't abort) */
/* 13 IDR_ABORT */	IDR_RETRY,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"abort",
/* 14 IDR_RETRY */	IDR_NORMAL,	IDR_RST_CTLR,	IDR_RST_CHAN,
	"retry",
/* 15 IDR_REC_FAIL */	IDR_REC_FAIL,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"recovery failed",

/*
 * Controller Re-initialization or initial configuration.
 */
/* xxx - eventually do more in the failure cases of these. */
/* 16 IDR_RST_CTLR1 */	IDR_GET_XFR1,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"reset ctlr",
/* 17 IDR_GET_XFR1 */	IDR_SET_XFR2,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"get xfr",
/* 18 IDR_SET_XFR2 */	IDR_STAT_CTLR1,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"set xfr",
/* 19 IDR_STAT_CTLR1 */ IDR_ID_CTLR1,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"stat ctlr",
/* 20 IDR_ID_CTLR1 */	IDR_ATTR_CTLR1,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"id ctlr",
/* 21 IDR_ATTR_CTRL1 */	IDR_SATTR_CTLR2, IDR_REC_FAIL,	IDR_REC_FAIL,
	"attr ctlr",
/* 22 IDR_SET_XFR3 */	IDR_NORMAL,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"set xfr",

/*
 * Unit Re-initialization or initial configuration..
 */
/* 23 IDR_STAT_UNIT */	IDR_ATTR_UNIT,	IDR_UNIT_FAILED, IDR_UNIT_FAILED,
	"stat unit",
/* 24 IDR_ATTR_UNIT */	IDR_READ_LABEL,	IDR_UNIT_FAILED, IDR_UNIT_FAILED,
	"attr unit",
/* 25 IDR_READ_LABEL */	IDR_UNIT_NORMAL, IDR_UNIT_FAILED, IDR_UNIT_FAILED,
	"read label",
/* 26 IDR_UNIT_NORMAL */ IDR_UNIT_NORMAL, IDR_UNIT_NORMAL, IDR_UNIT_NORMAL,
	"unit recovery complete",
/* 27 IDR_UNIT_FAILED */ IDR_UNIT_FAILED, IDR_UNIT_FAILED, IDR_UNIT_FAILED,
	"unit recovery failed",

/*
 * Additional states inserted.
 */
/* 28 IDR_SATTR_CTLR1 */ IDR_SET_XFR1,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"set ctlr attr",
/* 29 IDR_SATTR_CTLR2 */ IDR_SET_XFR3,	IDR_REC_FAIL,	IDR_REC_FAIL,
	"set ctlr attr",
/* 30 IDR_IDLE_CTLR */	 IDR_NORMAL,	IDR_DUMP_CTLR,	IDR_RST_CTLR,
	"idle ctlr",
/* 31 IDR_DUMP_CTLR */	 IDR_RST_CTLR,	IDR_RST_CTLR,	IDR_RST_CTLR,
	"dump ctlr",
};

#define	IDR_NSTATES (sizeof (id_next_state) / sizeof (struct id_next_state))

/*
 * Wrapper for calling id_recover through timeout().  Only one arg.
 */
static void
id_recover_idle(caddr_t arg)
{
	mutex_enter(&ipi_lock);
	(void) id_recover((struct id_ctlr *) arg, (struct id_unit *) NULL);
	mutex_exit(&ipi_lock);
}

/*
 * This routine does the real work of recovering a controller.
 * It gets reinvoked to issue the commands for every stage of recovery
 * or loops if in synchronous mode.
 */
static int
id_recover(register struct id_ctlr *c, register struct id_unit *un)
{
	register struct ipiq	*q;
	struct id_rec_state	*rp;
	u_int			*flagsp;
	long			ipi_flags;
	int			mode;
	int			state;
	int			next_state;
	int			(*callback)();
	int			unit;
	u_char			*cp;

	if (un) {
		rp = &un->un_recover;
		flagsp = &un->un_flags;
		DPRINTF(ID_RECOVER1|RECOVERY_DEBUG,
		    ("id_recover: Unit 0x%x State %s\n",
		    un->un_ipi_addr, id_next_state[rp->rec_state].ns_msg));
	} else {
		rp = &c->c_recover;
		flagsp = &c->c_flags;
		DPRINTF(ID_RECOVER1|RECOVERY_DEBUG,
		    ("id_recover: Ctlr 0x%x State %s\n",
		    c->c_ipi_addr, id_next_state[rp->rec_state].ns_msg));
	}

	*flagsp |= IE_RECOVER | IE_RECOVER_ACTV;
	ipi_flags = rp->rec_flags;		/* flags for ipi requests */
	callback = id_recover_start;

	while (*flagsp & IE_RECOVER) {
		state = rp->rec_state;
		if (*flagsp & IE_TRACE_RECOV) {
			if (un)
				cmn_err(CE_CONT, "?id%d: id_recover %d %s\n",
				    ddi_get_instance(un->un_dip), state,
				    id_next_state[state].ns_msg);
			else
				cmn_err(CE_CONT,
				    "?ipi3sc%d: id_recover %d %s\n",
				    ddi_get_instance(c->c_dip), state,
				    id_next_state[state].ns_msg);
		}
		next_state = id_next_state[state].ns_success;

		/*
		 * Build command.
		 */
		q = NULL;

		switch (state) {
		case IDR_NORMAL:		/* recovery complete */
			/*
			 * If a re-initialization became necessary during
			 * recovery, switch over to the right state to do it.
			 */
			if (c->c_flags & IE_RE_INIT) {
				c->c_flags &= ~IE_RE_INIT;
				rp->rec_state = IDR_RST_CTLR1;
				rp->rec_history = 0;
				break;
			}
			rp->rec_history |= 1 << state;
			if (c->c_flags & ID_C_PRESENT)
				cmn_err(CE_CONT,
				    "?idc%d: Recovery complete.\n",
				    ddi_get_instance(c->c_dip));
			/*
			 * If there is no seek algorithm, allow a smaller
			 * number of commands to be sent to the controller
			 * so that the rest can be sorted in the host.
			 */
			if (!(c->c_flags & ID_SEEK_ALG))
				c->c_max_q = MIN(c->c_max_q, MAX_UNSORTED);
			c->c_flags &= ~IE_RECOVER;
			c->c_flags |= ID_C_PRESENT;
			/*
			 * Call id_start in case I/O was
			 * waiting for recovery to complete.
			 */
			for (unit = 0; unit < IDC_NUNIT; unit++) {
				if ((un = c->c_unit[unit]) != NULL)
					(void) id_start(un);
			}
			if (!(ipi_flags & IP_SYNC))
				cv_broadcast(&c->c_cw);
			break;

		case IDR_REC_FAIL:		/* recovery failed miserably */
			/*
			 * Mark controller unusable.
			 */
			if (c->c_flags & ID_C_PRESENT)
			    cmn_err(CE_CONT, "?idc%d: Recovery failed.  "
				"Controller marked unusable.\n",
				ddi_get_instance(c->c_dip));
			c->c_flags &= ~(IE_RECOVER | IE_PAV);
			rp->rec_history |= 1 << state;
			/*
			 * Issue errors for pending commands.
			 */
			while ((q = c->c_retry_q) != NULL) {
				c->c_retry_q = q->q_next;
				/*
				 * XXX: I'm not sure about this q count
				 * XXX: stuff
				 */
				if ((un = (struct id_unit *)q->q_dev) != NULL)
					un->un_cmd_q++;
				c->c_cmd_q++;
				c->c_cmd_q_len +=
				    q->q_cmd->hdr_pktlen + sizeof (u_short);

				IPI_PRINT_CMD(RECOVERY_DEBUG,
				    (IPI_CHAN(q->q_csf),
				    q->q_cmd, "REC_FAIL in id_recover"));

				ipi_complete(q, IP_RETRY_FAILED);
			}
			if (!(ipi_flags & IP_SYNC))
				cv_broadcast(&c->c_cw);
			break;

		case IDR_UNIT_NORMAL:		/* unit recovery complete */

			un->un_flags |= ID_UN_PRESENT;
			un->un_flags &= ~IE_RECOVER;
			rp->rec_history |= 1 << state;
			if ((!q || q->q_result != IP_MISSING) && un->un_lp) {
				/*
				 * see comment in id_recover_intr() about
				 * reading the label.
				 */
				if (islabel(un, un->un_lp))
					uselabel(un, un->un_lp);
			}
			if (!(ipi_flags & IP_SYNC))
				cv_broadcast(&c->c_cw);
			break;

		case IDR_UNIT_FAILED:
			/*
			 * Unit may or may not be usable.  The LABEL_VALID
			 * flag and partition sizes will determine whether
			 * it can be opened.  Leave it's status alone so it
			 * can be opened for formatting, etc.
			 */
			un->un_flags &= ~IE_RECOVER;
			rp->rec_history |= 1 << state;
			if ((!q || q->q_result != IP_MISSING) && un->un_lp) {
				/*
				 * see comment in id_recover_intr() about
				 * reading the label.
				 */
				if (islabel(un, un->un_lp))
					uselabel(un, un->un_lp);
			}
			if (!(ipi_flags & IP_SYNC))
				cv_broadcast(&c->c_cw);
			break;

		case IDR_TEST_BOARD:		/* see if board is present */
			q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
				sizeof (struct ipi3header), 0, callback, 0);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_TEST_BOARD in id_recover"));

			ipi_test_board(q, ipi_flags, id_recover_intr);
			break;

		/*
		 * Unimplemented cases:  just go to next step.
		 */
		case IDR_TEST_CHAN:
		case IDR_GET_XFR:
		case IDR_GET_XFR1:
		case IDR_SET_XFR:
		case IDR_SET_XFR2:
		case IDR_SET_XFR1:
		case IDR_SET_XFR3:
			rp->rec_history |= 1 << state;
			rp->rec_state = next_state;
			rp->rec_substate = 0;
			break;

		case IDR_TEST_CTLR:
			q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
				sizeof (struct ipi3header), 0, callback, 0);
			if (q == NULL)
				goto setup_failed;
			q->q_cmd->hdr_opcode = IP_NOP;
			q->q_cmd->hdr_mods = 0;
			q->q_cmd->hdr_pktlen = IPI_HDRLEN;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_TEST_CTLR in id_recover"));

			ipi_start(q, ipi_flags, id_recover_intr);
			break;

		case IDR_RST_BOARD:
			q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
				sizeof (struct ipi3header), 0, callback, 0);
			if (q == NULL)
				goto setup_failed;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_RST_BOARD in id_recover"));

			ipi_reset_board(q, ipi_flags, id_recover_intr);
			break;

		case IDR_RST_CHAN:
			q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
				sizeof (struct ipi3header), 0, callback, 0);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_RST_CHAN in id_recover"));

			ipi_reset_chan(q, ipi_flags, id_recover_intr);
			break;

		case IDR_RST_CTLR:
		case IDR_RST_CTLR1:
			q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
				sizeof (struct ipi3header), 0, callback, 0);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rst_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_RST_CTLR1 in id_recover"));

			ipi_reset_slave(q, ipi_flags | IP_LOG_RESET,
				id_recover_intr);
			break;

		case IDR_STAT_CTLR:
		case IDR_STAT_CTLR1:
			if ((q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
					sizeof (struct ipi3header),
					MAX_RESPLEN, callback, 0)) == NULL)
				goto setup_failed;
			q->q_cmd->hdr_opcode = IP_REPORT_STAT;
			q->q_cmd->hdr_mods = IP_OM_CONDITION;
			q->q_cmd->hdr_pktlen = IPI_HDRLEN;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_STAT_CTLR1 in id_recover"));

			ipi_start(q, ipi_flags | IP_RESP_SUCCESS,
				id_recover_intr);
			break;

		case IDR_STAT_UNIT:
			if ((q = ipi_setup(un->un_ipi_addr, (struct buf *)NULL,
					sizeof (struct ipi3header),
					MAX_RESPLEN, callback, 0)) == NULL)
				goto setup_failed;
			q->q_cmd->hdr_opcode = IP_REPORT_STAT;
			q->q_cmd->hdr_mods = IP_OM_CONDITION;
			q->q_cmd->hdr_pktlen = IPI_HDRLEN;
			q->q_dev = (caddr_t)un;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_STAT_UNIT in id_recover"));

			ipi_start(q, ipi_flags | IP_RESP_SUCCESS,
				id_recover_intr);
			break;

		case IDR_ID_CTLR:
		case IDR_ID_CTLR1:
			c->c_ctype = DKC_UNKNOWN;
			q = id_build_attr_cmd(c, (struct id_unit *)NULL,
				vendor_id_table, callback);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_ID_CTLR1 in id_recover"));

			ipi_start(q, ipi_flags | IP_RESP_SUCCESS,
				id_recover_intr);
			break;

		case IDR_ATTR_CTLR:
		case IDR_ATTR_CTLR1:
			q = id_build_attr_cmd(c, (struct id_unit *)NULL,
				&ctlr_conf_table[rp->rec_substate], callback);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_ATTR_CTLR1 in id_recover"));

			ipi_start(q, ipi_flags | IP_RESP_SUCCESS,
				id_recover_intr);
			break;

		case IDR_SATTR_CTLR1:
		case IDR_SATTR_CTLR2:
			if (c->c_flags & ID_NO_RECONF) {
				rp->rec_history |= 1 << state;
				rp->rec_state = next_state;
				rp->rec_substate = 0;
				break;
			}
			q = id_build_set_attr_cmd(c, (struct id_unit *)NULL,
				&ctlr_set_conf_table[rp->rec_substate],
				callback);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_SATTR_CTLR1/2 in id_recover"));

			ipi_start(q, ipi_flags | IP_RESP_SUCCESS,
				id_recover_intr);
			break;

		case IDR_ATTR_UNIT:
			q = id_build_attr_cmd(c, un,
				&attach_resp_table[rp->rec_substate], callback);
			if (q == NULL)
				goto setup_failed;
			q->q_time = id_rec_timeout;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_ATTR_UNIT in id_recover"));

			ipi_start(q, ipi_flags | IP_RESP_SUCCESS,
			    id_recover_intr);
			break;

		case IDR_READ_LABEL:
			un->un_flags &= ~ID_LABEL_VALID;
			if (!(un->un_flags & ID_FORMATTED)) {
				rp->rec_history |= 1 << state;
				rp->rec_state = next_state;
				break;
			}
			if (un->un_lp == NULL) {
				id_printerr(q,
				    "id_recover: no memory for label");
				rp->rec_state = IDR_UNIT_FAILED;
				break;
			}
			un->un_lp->dkl_magic = 0;
			un->un_lbuf->b_flags = B_BUSY | B_READ;
			un->un_lbuf->b_un.b_addr = (caddr_t)un->un_lp;
			un->un_lbuf->b_bcount = sizeof (struct dk_label);
			if ((q = ipi_setup(un->un_ipi_addr, un->un_lbuf,
					c->c_rw_cmd_len,
					MAX_RESPLEN, callback, 0)) == NULL) {
				goto setup_failed;
			}
			id_build_rdwr(q, un, (daddr_t)0, 1); /* 1 block label */
			q->q_buf = un->un_lbuf;

			IPI_PRINT_CMD(RECOVERY_DEBUG,
			    (IPI_CHAN(q->q_csf), q->q_cmd,
			    "IDR_READ_LABEL in id_recover"));

			ipi_start(q, ipi_flags, id_recover_intr);
			break;

		case IDR_RETRY:			/* re-issue commands */
			while ((q = c->c_retry_q) != NULL) {
				c->c_retry_q = q->q_next;

				IPI_PRINT_CMD(RECOVERY_DEBUG,
				    (IPI_CHAN(q->q_csf), q->q_cmd,
				    "IDR_RETRY in id_recover"));

				id_retry(q);
			}
			rp->rec_history |= 1 << state;
			rp->rec_state = next_state;
			break;

		case IDR_IDLE_CTLR:		/* wait for cmds to finish */
			/*
			 * Wait in this state in case the missing interrupt was
			 * because we the controller was just busy with other
			 * commands.  No new commands are sent in the hope
			 * that things can get cleaned up.
			 *
			 * rp->rec_substate is time (seconds) in this state.
			 */

			DPRINTF(RECOVERY_DEBUG, ("IDR_IDLE_CTLR\n"));

			if (c->c_cmd_q == 0) {

				DPRINTF(RECOVERY_DEBUG,
				    ("IDR_IDLE_CTLR, no more commands?\n"));
				rp->rec_history |= 1 << state;
				rp->rec_state = next_state;
				rp->rec_substate = 0;

			} else if ((ipi_flags & IP_SYNC) == 0 &&
			    rp->rec_substate++ < id_idle_time) {

				DPRINTF(RECOVERY_DEBUG,
				    (" in IDR_IDLE_CTLR state, "
				    "goto out?\n"));
				(void) timeout(id_recover_idle, (caddr_t)c,
				    drv_usectohz(1000000));
				goto out;	/* Think about this. */

			} else {	/* time is up */

				DPRINTF(RECOVERY_DEBUG,
				    (" in IDR_IDLE_CTLR state, "
				    "timeout? \n"));

				rp->rec_history |= 1 << state;
				rp->rec_state = id_next_state[state].ns_failed;
				rp->rec_substate = 0;
			}
			break;

		case IDR_DUMP_CTLR:		/* take firmware dump */

			if (c->c_ctype != DKC_SUN_IPI1) {
				rp->rec_history |= 1 << state;
				rp->rec_state = next_state;
				break;
			}
			cmn_err(CE_NOTE, "idc%d: requesting controller dump",
			    ddi_get_instance(c->c_dip));

			if ((q = ipi_setup(c->c_ipi_addr, (struct buf *)NULL,
					sizeof (struct ipi3header)
					+ sizeof (struct ipi_diag_num) + 2,
					MAX_RESPLEN, callback, 0)) == NULL)
				goto setup_failed;
			q->q_cmd->hdr_opcode = IP_DIAG_CTL;
			q->q_cmd->hdr_mods = 0;
			cp = (u_char *)(q->q_cmd + 1);	/* past header */
			*cp++ = sizeof (struct ipi_diag_num)+1;	/* parm + id */
			*cp++ = IPI_DIAG_NUM;		/* parameter ID */
			((struct ipi_diag_num *)cp)->dn_diag_num = IPDN_DUMP;
			q->q_cmd->hdr_pktlen = cp + sizeof (struct ipi_diag_num)
				- (u_char *)q->q_cmd - sizeof (u_short);
			q->q_dev = (caddr_t)un;
			q->q_time = id_dump_timeout;
			ipi_start(q, ipi_flags | IP_SILENT, id_recover_intr);
			break;

		default:
			cmn_err(CE_WARN, "idc%d: id_recover: bad state %d",
			    ddi_get_instance(c->c_dip), rp->rec_state);
			rp->rec_history |= 1 << state;
			rp->rec_state = IDR_REC_FAIL;
			break;
		}

		/*
		 * Wait for command to complete.
		 * id_recover_intr() will handle the ending status.
		 */
		if (q) {
			if (q->q_result == IP_INPROGRESS) {
				break;	/* interrupt routine will restart */
			}
		}
	}
out:
	*flagsp &= ~IE_RECOVER_ACTV;
	return (0);

setup_failed:
	if (callback == IPI_NULL)
		cmn_err(CE_WARN, "idc%d: synchronous command setup failed",
		    ddi_get_instance(c->c_dip));
	*flagsp &= ~IE_RECOVER_ACTV;
	/*
	 * XXXX:
	 */
	cmn_err(CE_WARN, "id_recover: setup failed");
	return (1);
}


/*
 * Called when a controller tried to get recovery started but couldn't get
 * a request setup.  This routine is called through the callback
 * when a setup becomes possible and should be reattempted.
 */
/*ARGSUSED*/
static int
id_recover_start(caddr_t arg)
{
	register struct id_ctlr	*c;
	struct id_unit		*un;
	int			i;
	int			ctlr;
	int			stat;
	int			s;

	stat = 1;
	for (ctlr = 0; ctlr < nidc && stat == 0; ctlr++) {
		if ((c = &id_ctlr[ctlr]) == NULL)
			continue;
		if (c->c_flags & IE_RECOVER_ACTV)
			continue;
		if (c->c_flags & IE_RECOVER) {
			if (id_recover(c, (struct id_unit *)NULL))
				stat = 0;
		} else {
			for (i = 0; i < IDC_NUNIT && stat == 0; i++) {
				if ((un = c->c_unit[i]) != NULL &&
				    un->un_flags & IE_RECOVER) {
					if (id_recover(c, un))
						stat = 0;
				}
			}
		}
	}
	return (stat);
}

/*
 * Interrupt handler for recovery actions.
 */
static void
id_recover_intr(register struct ipiq *q)
{
	register struct id_ctlr *c;
	register struct id_unit	*un;
	struct id_rec_state	*rp;
	int			flags;
	struct id_next_state	*nsp;
	int			state, next_state;
	int			stay_in_state = 0;

	if (q == NULL)
		return;

	c = (struct id_ctlr *)q->q_ctlr;
	un = (struct id_unit *)q->q_dev;
	rp = un ? &un->un_recover : &c->c_recover;

	if ((state = rp->rec_state) >= IDR_NSTATES) {
		cmn_err(CE_CONT, "id_recover_intr: bad state %d\n", state);
		id_printerr(q, "bad recovery state");
		return;
	}

	switch (q->q_result) {
	case IP_ERROR:
	case IP_COMPLETE:
		if (q->q_resp) {
			flags = id_error_parse(q, ipi_err_table,
			    id_error, c, un, IE_MSG);
			if ((flags & IE_CMD) == 0)	/* non fatal */
				q->q_result = IP_SUCCESS;
		}
		break;

	case IP_RETRY_FAILED:
		/*
		 * When retry has failed, this result means a request
		 * sent by id_recover() was missing and now that the
		 * controller has been reset it can be freed.
		 */
		IPI_PRINT_CMD(ID_INTR,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "IP_RETRY_FAILED"));

		ipi_free(q);
		return;
	}

	switch (state) {
	case IDR_STAT_CTLR:
	case IDR_STAT_CTLR1:
		/*
		 * Evaluate the response from Report Addressee Status.
		 */
		if (q->q_result == IP_SUCCESS)
			(void) id_error_parse(q, ipi_cond_table, id_error,
				c, (struct id_unit *)NULL, IE_INIT_STAT);
		else if (q->q_result == IP_MISSING)
			break;
		/*
		 * Check flags.  If the controller isn't ready,
		 * consider the status operation a failure for the
		 * purposes of selecting the next state.  Ignore the
		 * IE_RECOVER and IE_RE_INIT flags for this test.
		 */
		if (!IE_STAT_READY(c->c_flags & ~(IE_RECOVER | IE_RE_INIT))) {
			q->q_result = IP_ERROR;
		}
		c->c_flags &= ~IE_INIT_STAT;
		break;

	case IDR_STAT_UNIT:
		/*
		 * Evaluate the response from Report Addressee Status.
		 */
		if (q->q_result == IP_SUCCESS)
			(void) id_error_parse(q, ipi_cond_table,
				id_error, c, un, IE_FAC);
		else if (q->q_result == IP_MISSING)
			break;
		/*
		 * Check flags.  If the unit isn't ready,
		 * consider the status operation a failure for the
		 * purposes of selecting the next state.  Ignore the
		 * IE_RECOVER and IE_RE_INIT flags for this test.
		 */
		if (!IE_STAT_READY(un->un_flags & ~(IE_RECOVER | IE_RE_INIT))) {
			q->q_result = IP_ERROR;
			un->un_flags &= ~ID_UN_PRESENT;
		} else {
			un->un_flags |= ID_UN_PRESENT;
		}
		un->un_flags &= ~IE_INIT_STAT;
		break;

	case IDR_ID_CTLR:
	case IDR_ID_CTLR1:
		if (id_print_attr)
			ipi_print_resp(IPI_CHAN(q->q_csf), q->q_resp,
				"ctlr id response");
		if (q->q_result == IP_SUCCESS) {
			ipi_parse_resp(q, vendor_id_table, (caddr_t)c);
			if (c->c_ctype == DKC_UNKNOWN)
				cmn_err(CE_WARN,
				    "ipi3sc%d: unknown string ctlr type\n",
				    ddi_get_instance(c->c_dip));
		}
		break;

	case IDR_ATTR_CTLR:
	case IDR_ATTR_CTLR1:
		if (q->q_result == IP_SUCCESS) {
			if (id_print_attr)
				ipi_print_resp(IPI_CHAN(q->q_csf), q->q_resp,
					"ctlr attr response");
			ipi_parse_resp(q, &ctlr_conf_table[rp->rec_substate],
				(caddr_t)c);
			rp->rec_substate += rp->rec_data;
			/*
			 * Stay in this state if not done with table.
			 */
			stay_in_state =
				ctlr_conf_table[rp->rec_substate]
				.rt_parm_id;
			if (stay_in_state == 0)
				c->c_flags &= ~IE_RE_INIT;
		}
		break;

	case IDR_ATTR_UNIT:
		if (q->q_result == IP_SUCCESS) {
if (id_print_attr)
	ipi_print_resp(IPI_CHAN(q->q_csf), q->q_resp, "unit attr response");
			ipi_parse_resp(q, &attach_resp_table[rp->rec_substate],
				(caddr_t)un);
			rp->rec_substate += rp->rec_data;
			/*
			 * Stay in this state if not done with table.
			 */
			stay_in_state =
				attach_resp_table[rp->rec_substate].rt_parm_id;
		}
		break;

	case IDR_RETRY:
		if (c->c_retry_q)
			stay_in_state = 1;
		break;

	case IDR_READ_LABEL:
		/*
		 * We used to check the label here, but that has the
		 * unfortunate consequence of examing data returned by
		 * dvma before the dvma mappings are released, but more
		 * importantly before the i/o cache has been flushed.
		 * In certain cases islabel() would determine the label
		 * bad while it was simply that not all the bytes of the
		 * label had made it to memory yet.  Instead of checking here,
		 * we check in the IDR_UNIT_NORMAL and IDR_UNIT_FAILED
		 * cases in id_recover() just before kmem_free() is called
		 * to release the buffer used for the label.  By that point
		 * the i/o cache has been flushed (indirectly by ipi_free()
		 * after the IDR_READ_LABEL case in id_recover()).
		 */
		break;
	}

	nsp = &id_next_state[state];
	if (!stay_in_state) {
		if (q->q_result == IP_SUCCESS)
			next_state = nsp->ns_success;
		else if (rp->rec_history & (1 << state))
			next_state = nsp->ns_failed_again;
		else
			next_state = nsp->ns_failed;
		rp->rec_state = next_state;
		rp->rec_history |= (1 << state);
		rp->rec_substate = 0;
		rp->rec_data = 0;
	} else {
		next_state = state;
	}

	if (un && (un->un_flags & IE_TRACE_RECOV)) {
		cmn_err(CE_CONT, "?id%d: id_recover_intr %d %s result %x\n",
		    ddi_get_instance(un->un_dip), state, nsp->ns_msg,
		    q->q_result);
	} else if (c->c_flags & IE_TRACE_RECOV) {
		cmn_err(CE_CONT,
		    "?ipi3sc%d: id_recover_intr %d %s result %x\n",
		    ddi_get_instance(c->c_dip), state, nsp->ns_msg,
		    q->q_result);
	}
	if (!(q->q_flag & IP_SYNC)) {
		if (q->q_result != IP_MISSING)
			ipi_free(q);		/* return ipiq to free list */
		if (((un ? un->un_flags : c->c_flags) & IE_RECOVER_ACTV) == 0)
			/* run next step of recovery */
			(void) id_recover(c, un);
	}
}

/*
 * xxx - recovery should be hierarchical.  Find a way to let the
 * channel driver do its own recovery depending on it's own capabilities.
 */

/*
 * Recover controller.
 *	Called by IPI layer when the channel has been reset and a controller
 *	reset is required.
 *
 *	The channel may have been reset because a controller on the channel
 *	was having problems, or because another channel on the same board
 *	needed recovery and the entire board was reset.
 *
 *	It may be possible to do a physical-only reset, allowing commands
 *	already in progress to be retained.  However, if the entire board
 *	was reset, a physical and logical reset must be performed, otherwise
 * 	the channel board state will not be consistent with the requests
 *	outstanding.
 */
static void
id_recover_ctlr(
	struct id_ctlr	*c,
	int		code)	/* xxx - may indicate action eventually */
{
	cmn_err(CE_CONT, "?ipi3sc%d: id_recover_ctlr\n",
	    ddi_get_instance(c->c_dip));
	switch (code) {
	case IPR_REINIT:
	case IPR_RESET:
		c->c_flags |= IE_RE_INIT;
		c->c_flags &= ~ID_C_PRESENT;
		break;
	default:
		cmn_err(CE_WARN, "ipi3sc%d: id_recover_ctlr: bad case %x\n",
		    ddi_get_instance(c->c_dip), code);
		break;
	}
}

static void
id_retry(struct ipiq *q)
{
	struct id_unit	*un;
	struct id_ctlr	*c;
	struct buf	*bp;

	if ((un = (struct id_unit *)q->q_dev) != NULL) {
		un->un_cmd_q++;
	}
	if ((c = (struct id_ctlr *)q->q_ctlr) != NULL) {
		c->c_cmd_q++;
		c->c_cmd_q_len += q->q_cmd->hdr_pktlen + sizeof (u_short);
	}

	/*
	 * Reset residue and error block number, if appropriate.
	 */
	if ((bp = q->q_buf) != NULL) {
		q->q_errblk = (int) (dkblock(bp) +
			un->un_lpart[ID_LPART(bp->b_edev)].un_blkno);
		bp->b_resid = bp->b_bcount - q->q_dma_len;
	}

	DPRINTF(RECOVERY_DEBUG, ("id_retry:retrying refnum=%x, opcode=%x\n",
	    q->q_refnum, q->q_cmd->hdr_opcode));
	DPRINTF(RECOVERY_DEBUG, ("id_retry: #retry = %d, timeout= %d\n",
	    q->q_retry, q->q_time));
	ipi_retry(q);
}

/*
 * Queue a q for eventual or immediate retry.
 */
static void
id_q_retry(struct ipiq *q)
{
	struct id_ctlr	*c;

	if ((c = (struct id_ctlr *)q->q_ctlr) &&
	    (c->c_flags & (IE_RECOVER | IE_RE_INIT))) {
		q->q_next = c->c_retry_q;
		c->c_retry_q = q;
	} else {
		id_retry(q);
	}
}


/*
 * Reallocate kmem_alloc-ed area.
 *	Only useful if newsize larger than oldsize.
 *	Works even if oldsize is zero.
 *	Returns non-zero on error, leaving old area allocated.
 */
static int
id_kmem_realloc(
	caddr_t	*pp,		/* pointer to area pointer */
	u_int	oldsize,	/* length of old area */
	u_int	newsize)	/* length of new area */
{
	caddr_t	new;
	caddr_t old;

	if (newsize < oldsize || (new = kmem_alloc(newsize, KM_SLEEP)) == NULL)
		return (-1);
	old = *pp;
	bcopy(old, new, oldsize);
	bzero(new + oldsize, newsize - oldsize);
	*pp = new;
	kmem_free(old, oldsize);
	return (0);
}


/*
 * Update starting block numbers for each of the partitions.
 * This saves converting a cylinder offset to a block offset on each command.
 * Must be called when changing partition map or geometry.
 */
static void
id_update_map(struct id_unit *un)
{
	struct un_lpart	*lp;

	for (lp = un->un_lpart; lp < &un->un_lpart[NDKMAP]; lp++) {
		lp->un_blkno = (lp->un_map.dkl_cylno + un->un_g.dkg_bcyl)
			* un->un_g.dkg_nhead * un->un_g.dkg_nsect
			+ un->un_first_block;
	}
}

static void
id_build_user_vtoc(struct id_unit *un, struct vtoc *vtoc)
{

	int i;
	long nblks;
	struct dk_map2 *lpart;
	struct un_lpart	*lmap;
	struct partition *vpart;


	/*
	 * Return vtoc structure fields in the provided VTOC area, addressed
	 * by *vtoc.
	 *
	 */

	bzero((caddr_t) vtoc, sizeof (struct vtoc));

	bcopy((caddr_t) un->un_vtoc.v_bootinfo,
	    (caddr_t) vtoc->v_bootinfo, sizeof (vtoc->v_bootinfo));

	vtoc->v_sanity		= VTOC_SANE;
	vtoc->v_version		= un->un_vtoc.v_version;

	bcopy((caddr_t) un->un_vtoc.v_volume,
	    (caddr_t) vtoc->v_volume, LEN_DKL_VVOL);

	vtoc->v_sectorsz = DEV_BSIZE;
	vtoc->v_nparts = un->un_vtoc.v_nparts;

	bcopy((caddr_t) un->un_vtoc.v_reserved,
	    (caddr_t) vtoc->v_reserved, sizeof (vtoc->v_reserved));
	/*
	 * Convert partitioning information.
	 *
	 * Note the conversion from starting cylinder number
	 * to starting sector number.
	 */
	lmap = un->un_lpart;
	lpart = un->un_vtoc.v_part;
	vpart = vtoc->v_part;

	nblks = un->un_g.dkg_nhead * un->un_g.dkg_nsect;

	for (i = 0; i < V_NUMPAR; i++) {
		vpart->p_tag	= lpart->p_tag;
		vpart->p_flag	= lpart->p_flag;
		vpart->p_start	= lmap->un_map.dkl_cylno * nblks;
		vpart->p_size	= lmap->un_map.dkl_nblk;

		lmap++;
		lpart++;
		vpart++;
	}

	bcopy((caddr_t) un->un_vtoc.v_timestamp,
	    (caddr_t) vtoc->timestamp, sizeof (vtoc->timestamp));

	bcopy((caddr_t) un->un_asciilabel,
	    (caddr_t) vtoc->v_asciilabel, LEN_DKL_ASCII);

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
id_write_label_from_vtoc(struct id_unit *un, struct vtoc *vtoc)
{
	struct un_lpart		*lmap;
	struct dk_map2		*lpart;
	struct partition	*vpart;
	long			nblks;
	long			ncyl;
	int			i;
	short sum, *sp;
	struct dk_label	*l;
	struct hdk_cmd	cmdblk;
	int			cyl, head;
	int			err;

	/*
	 * Sanity-check the vtoc
	 */
	if (vtoc->v_sanity != VTOC_SANE || vtoc->v_nparts != V_NUMPAR) {
		return (EINVAL);
	}

	nblks = un->un_g.dkg_nhead * un->un_g.dkg_nsect;

	vpart = vtoc->v_part;
	for (i = 0; i < V_NUMPAR; i++) {
		if ((vpart->p_start % nblks) != 0)
			return (EINVAL);
		ncyl = vpart->p_start % nblks;
		ncyl += vpart->p_size % nblks;
		if ((vpart->p_size % nblks) != 0)
			ncyl++;
		if (ncyl > (long) un->un_g.dkg_ncyl)
			return (EINVAL);
		vpart++;
	}


	l = (struct dk_label*) kmem_zalloc(sizeof (*l), KM_SLEEP);

	mutex_enter(&ipi_lock);

	bcopy((caddr_t) un->un_asciilabel, (caddr_t) l->dkl_asciilabel,
	    LEN_DKL_ASCII);
	bcopy((caddr_t) &un->un_vtoc, (caddr_t) &(l->dkl_vtoc),
	    sizeof (struct dk_vtoc));

	/*
	 * Put appropriate vtoc structure fields into the disk label
	 */

	bcopy((caddr_t) vtoc->v_bootinfo,
	    (caddr_t) un->un_vtoc.v_bootinfo,
	    sizeof (vtoc->v_bootinfo));

	un->un_vtoc.v_sanity = vtoc->v_sanity;
	un->un_vtoc.v_version = vtoc->v_version;

	bcopy((caddr_t) vtoc->v_volume,
	    (caddr_t) un->un_vtoc.v_volume, LEN_DKL_VVOL);

	un->un_vtoc.v_nparts = vtoc->v_nparts;

	bcopy((caddr_t) vtoc->v_reserved,
	    (caddr_t) un->un_vtoc.v_reserved,
	    sizeof (vtoc->v_reserved));

	/*
	 * Note the conversion from starting sector number
	 * to starting cylinder number.
	 * Return error if division results in a remainder.
	 */
	lmap = un->un_lpart;
	lpart = un->un_vtoc.v_part;
	vpart = vtoc->v_part;


	for (i = 0; i < (int)vtoc->v_nparts; i++) {
		lpart->p_tag  = vtoc->v_part[i].p_tag;
		lpart->p_flag = vtoc->v_part[i].p_flag;
		lmap->un_map.dkl_cylno = vpart->p_start / nblks;
		lmap->un_map.dkl_nblk = vpart->p_size;

		lmap++;
		lpart++;
		vpart++;
	}

	id_update_map(un);	/* update map with geometry info */

	bcopy((caddr_t) vtoc->timestamp,
	    (caddr_t) un->un_vtoc.v_timestamp,
	    sizeof (vtoc->timestamp));

	bcopy((caddr_t) vtoc->v_asciilabel,
	    (caddr_t) un->un_asciilabel, LEN_DKL_ASCII);

	l->dkl_rpm	= un->un_g.dkg_rpm;
	l->dkl_pcyl	= un->un_g.dkg_pcyl;
	l->dkl_apc	= un->un_g.dkg_apc;
	l->dkl_obs1	= un->un_g.dkg_obs1;
	l->dkl_obs2	= un->un_g.dkg_obs2;
	l->dkl_intrlv	= un->un_g.dkg_intrlv;
	l->dkl_ncyl	= un->un_g.dkg_ncyl;
	l->dkl_acyl	= un->un_g.dkg_acyl;
	l->dkl_nhead	= un->un_g.dkg_nhead;
	l->dkl_nsect	= un->un_g.dkg_nsect;
	l->dkl_obs3	= un->un_g.dkg_obs3;

	for (i = 0; i < NDKMAP; i++)
		l->dkl_map[i] = un->un_lpart[i].un_map;

	l->dkl_magic			= DKL_MAGIC;
	l->dkl_write_reinstruct	= un->un_g.dkg_write_reinstruct;
	l->dkl_read_reinstruct	= un->un_g.dkg_read_reinstruct;
	mutex_exit(&ipi_lock);

	sum = 0;
	sp = (short *) l;
	i = sizeof (struct dk_label)/sizeof (short);
	while (i--) {
		sum ^= *sp++;
	}
	l->dkl_cksum = sum;
	/*
	 * Write and verify the labels including backup
	 */

	cyl = l->dkl_ncyl + l->dkl_acyl - 1;
	head = l->dkl_nhead-1;

	/*
	 * Write absolute block zero and
	 * 5 copies in a bizarre place.
	 */

	for (i = 0; i < 5 * 2 + 1; i += 2) {
		if (i > 0) {
			cmdblk.hdkc_blkno = chs2bn(l, cyl, head, i);
		} else {
			cmdblk.hdkc_blkno = 0;
			i = -1;
			/*
			 * The += 2 will save us
			 */
		}
		cmdblk.hdkc_secnt = 1;
		cmdblk.hdkc_bufaddr = (caddr_t) l;
		cmdblk.hdkc_buflen = DEV_BSIZE;
		cmdblk.hdkc_flags = HDK_KBUF;
		cmdblk.hdkc_cmd = (1 << 8) | IP_WRITE;
		if ((err = id_ioctl_cmd(un, &cmdblk)) != 0)
			break;

	}
	if (err == 0) {
		mutex_enter(&ipi_lock);
		un->un_flags |= ID_LABEL_VALID;
		mutex_exit(&ipi_lock);
	}
	kmem_free((caddr_t)l, sizeof (struct dk_label));
	return (err);
}
