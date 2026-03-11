/*
 * Copyright (c) 1989-1992, by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)is.c 1.15	92/09/11 SMI"

/*
 * IPI Channel driver for the Sun IPI VME String Controller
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
#include <sys/sysmacros.h>

#include <sys/errno.h>
#include <sys/open.h>
#include <sys/varargs.h>
#include <sys/debug.h>
#include <sys/cpu.h>
#include <sys/autoconf.h>
#include <sys/conf.h>

#include <sys/ipi_driver.h>
#include <sys/ipi_chan.h>
#include <sys/ipi3.h>
#include <sys/isdev.h>
#include <sys/isvar.h>
#include <sys/vtrace.h>

#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>

#define	NORAWF	1	/* no read after write */

#define	RESET_DELAY	45000000	/* time limit for reset (microsecs) */
#define	IS_POST_RESET_WAIT	20	/* delay after reset for drive init */
static int reset_delay = RESET_DELAY;
static int is_post_reset_wait = IS_POST_RESET_WAIT;

static int	is_reset_enable = 1;	/* set zero to disable recovery reset */

/*
 * Debugging macros
 * The DPRINTF macro can be used by setting the debug_print_level to the
 * appropriate debugging level.  The debug levels are defined by the constants
 * below.  If multiple levels need to be output, just or the values together
 * into debug_print_level.  If debug_print_line is set, the line number of
 * the debugging statement is printed out also.
 *
 */
#define	IS_SETUP	0x1
#define	IS_ERROR	0x2
#define	IS_STOP		0x4
#define	IS_DMA		0x8
#define	IS_INTR		0x10
#define	IS_FINE_INTR	0x20		/* Finer grained interrupt debugging */
#define	IS_DEBUG	0x40
#define	IS_CMD		0x80
#define	IS_ALLOC	0x100
#define	IS_FREE		0x200

#define	ISDBLVL		0

#if 0
#define	ISDEBUGSVR4
#endif

#ifdef  ISDEBUGSVR4
static int is_debug_print_line = 1;
static int is_debug_print_level = ISDBLVL;

#define	DPRINTF(print_flag, args)			\
	if (is_debug_print_level & (print_flag) && is_debug_print_line) \
		prom_printf("is.c line %d: ", __LINE__);	\
	if (is_debug_print_level & (print_flag)) {	\
		prom_printf args;				\
	}

#define	IPI_PRINT_CMD(print_flag, args)			\
	if (is_debug_print_level & (print_flag) && is_debug_print_line) \
		prom_printf("is.c line %d: ", __LINE__);	\
	if (is_debug_print_level & (print_flag)) {	\
		ipi_print_cmd args;			\
	}

#define	IPI_PRINT_RESP(print_flag, args)			\
	if (is_debug_print_level & (print_flag) && is_debug_print_line) \
		prom_printf("is.c line %d: ", __LINE__);	\
	if (is_debug_print_level & (print_flag)) {	\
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
		prom_printf("%s\n", msg);
	s = splzs();
	if (boothowto & RB_DEBUG) {
		/* We're at splzs already */
		debug_save = curthread->t_pcb;
		(void) setjmp(&curthread->t_pcb);
		{ func_t callit = (func_t)dvec; (*callit)(); }
		curthread->t_pcb = debug_save;
	} else {
		prom_enter_mon();
	}
	(void) splx(s);
}

#define	DEBUG_STOP(print_flag, args)			\
	if (is_debug_print_level & (print_flag) && is_debug_print_line) \
		prom_printf("is.c line %d: ", __LINE__);	\
	if (is_debug_print_level & (print_flag)) {	\
		debug_enter args;			\
	}


/* Need to get rid of these debugging variables */
#else
#define	DPRINTF(print_flag, args)
#define	IPI_PRINT_CMD(print_flag, args)
#define	IPI_PRINT_RESP(print_flag, args)
#define	DEBUG_STOP(print_flag, args)
#endif  ISDEBUGSVR4

/*
 * Resource amounts.
 * This is the array of controllers for IPI
 */

static struct is_ctlr *is_ctlr;
static int nisc;

/*
 * Free lists.
 * Extra one at end terminates list with it's zero size.
 */
struct ipiq_free_list	is_free_list[IS_NLIST+1];


#define	ISHWSIZE  ISC_REG_SIZE
#define	PN_NAME "pn"
#define	PN_NAME_ALT "SUNW\054pn"

static kcondvar_t is_acv;

/*
 * It's a pity that CDELAY in param.h is not ddi compliant
 */

#define	DDI_CDELAY(c, n)	\
{ \
	register int N = n; \
	while (--N > 0) { \
		if (c) \
			break; \
		drv_usecwait(1); \
	} \
}

/*
 * Function prototypes
 */


static int
is_bus_ctl(dev_info_t *, dev_info_t *, ddi_ctl_enum_t, void *, void *);
static int is_identify(dev_info_t *);
static int is_probe(dev_info_t *);
static int is_attach(dev_info_t *, ddi_attach_cmd_t);


static void is_cmd(struct ipiq *);
static u_int isintr(caddr_t);
static struct ipiq *is_poll(struct ipiq *);
static struct ipiq *is_poll_intr(struct is_ctlr *);
static struct ipiq *is_get_resp(struct is_ctlr *, u_long);
static int is_asyn_ready(void);
static struct ipiq *is_fault(struct is_ctlr *, u_long);

static struct ipiq *
is_setup(struct is_ctlr *, struct buf *, int, int, int ((*)()), int);
static int is_await(caddr_t arg);

static void is_relse(struct ipiq *);
static void is_nop(struct ipiq *);
static void is_reset_slave(struct ipiq *);
static void run_is_reset_test(caddr_t);
static void is_reset_test(struct ipiq *);
static void is_get_xfer_mode(struct ipiq *);
static void is_set_xfer_mode(struct ipiq *, int);
static int is_alloc(struct is_ctlr *, u_int, int, int, int);



/*
 * IPI Host Adaptor Layer interface variables.
 */

static struct ipi_driver isc_ipi_driver = {
	is_cmd, is_poll, is_setup, is_relse,
	is_nop, is_nop, is_reset_slave, is_nop,
	is_nop, is_nop, is_alloc,
};

/*
 * autoconfiguration data
 */

struct bus_ops is_bus_ops = {
	nullbusmap,	/* ddi_regspec_t	(*bus_get_regspec)(); */
	0,		/* ddi_intrspec_t	(*bus_get_intrspec)(); */
	0,		/* int	(*bus_add_intrspec)(); */
	0,		/* void (*bus_remove_intrspec)(); */
	i_ddi_map_fault,
	ddi_dma_map,
	ddi_dma_mctl,
	is_bus_ctl,
	ddi_bus_prop_op,
};


struct dev_ops is_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ddi_no_info,
	is_identify,		/* identify */
	is_probe,		/* probe */
	is_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	(struct cb_ops *)0,	/* driver operations */
	&is_bus_ops		/* bus operations */
};

static ddi_dma_lim_t is_lim = {
	/*
	 * Low Limit (0)
	 */
	(u_long) 0x0,

	/*
	 * High Limit (top of 32 bit range)
	 */
	(u_long) 0xffffffff,

	/*
	 * Max counter range.
	 */
	(u_int) 0xffffffff,

	/*
	 * Possible burst sizes
	 * Panther can do from 2 to 256 byte bursts
	 */
	(u_int) 0x1fe,

	/*
	 * Min cycle (16 bits)
	 */
	(u_int) 0x2,

	/*
	 * Max transfer speed (20 mb/s)
	 */
	20480
};


/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

/*
 * Module linkage information for the kernel.
 */
/* from conf.c */
static struct modldrv modldrv = {
	&mod_driverops,  /* Type of module.  This one is a driver */
	"Panther VME IPI Slave Controller",
	&is_ops,	/* driver ops */

};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

static int module_keepcnt = 1; /* can't unload for now */

/*
 * This is the module initialization routine.
 */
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

/*ARGSUSED*/
static int
is_bus_ctl(dev_info_t *d, dev_info_t *r, ddi_ctl_enum_t o, void *a, void *v)
{
	char name[4];
	struct is_ctlr *c;
	struct regspec *child_regs;
	dev_info_t *child_dip;

	switch (o) {
	case DDI_CTLOPS_REPORTDEV:
	{
		u_int pnaddr;

		child_dip = (dev_info_t *) r;
		child_regs = ddi_rnumber_to_regspec(child_dip, 0);
		c = &is_ctlr[(int) child_regs->regspec_bustype];
		pnaddr = (u_int) sparc_pd_getreg(d,
		    child_regs->regspec_bustype)->regspec_addr;

		/*
		 * This is the reportdev for the ipi3sc node.  Since the
		 * existence of an ipi3sc node implies the existence of
		 * an acutual pn controller we use this opportunity to print
		 * out the actual controller information.  If the OBP for
		 * sun4m were done right there would be a pn node for each
		 * controller, but there is not so we do our best to make up
		 * for it here.
		 *
		 * NOTE: this code is VERY non-DDI compliant and is only
		 * here to make up for incorrect OBP information. DO NOT
		 * USE THIS CODE IN ANY OTHER NEXUS DRIVER.
		 */
		cmn_err(CE_CONT, "?%s%d at %s%d: ctlr %d, vme32d32 "
		    "0x%X, VME level %d vector 0x%x\n",
		    ddi_get_name(r), ddi_get_instance(r),
		    ddi_get_name(d), ddi_get_instance(d),
		    child_regs->regspec_bustype, pnaddr,
		    c->ic_intpri, c->ic_vec);
		return (DDI_SUCCESS);
	}

	case DDI_CTLOPS_INITCHILD:
	{
		int error;

		child_dip = (dev_info_t *) a;
		/*
		 * Make the child's name unique on this controller.
		 */
		error = impl_ddi_sunbus_initchild(child_dip);
		if (error != DDI_SUCCESS)
			return (error);

		/*
		 * IPI "Slave" Address for an ipi3sc node sits
		 * in the bustype field for its registers.
		 */
		child_regs = ddi_rnumber_to_regspec(child_dip, 0);
		if ((int)child_regs->regspec_bustype >= nisc) {
			return (DDI_FAILURE);
		}

		/*
		 * make IPI Slave address info available to ipi3sc
		 */
		c = &is_ctlr[(int) child_regs->regspec_bustype];
		if (c->ic_dip == NULL) {
			ddi_set_driver_private(child_dip, (caddr_t) -1);
		} else {
			ddi_set_driver_private(child_dip,
			    (caddr_t) c->ic_csflags);
		}
		return (DDI_SUCCESS);
	}

	case DDI_CTLOPS_UNINITCHILD:
	{
		dev_info_t *child_dip = (dev_info_t *)a;

		ddi_set_driver_private(child_dip, NULL);
		ddi_set_name_addr(child_dip, NULL);
		return (DDI_SUCCESS);
	}

      	/*
	 * These ops correspond to functions that "shouldn't" be called
	 * by an IPI 'target' driver.  So we whinge when we're called.
	 */
	case DDI_CTLOPS_DMAPMAPC:
	case DDI_CTLOPS_REPORTINT:
	case DDI_CTLOPS_REGSIZE:
	case DDI_CTLOPS_NREGS:
	case DDI_CTLOPS_NINTRS:
	case DDI_CTLOPS_SIDDEV:
	case DDI_CTLOPS_SLAVEONLY:
	case DDI_CTLOPS_AFFINITY:
	case DDI_CTLOPS_IOMIN:
	case DDI_CTLOPS_POKE_INIT:
	case DDI_CTLOPS_POKE_FLUSH:
	case DDI_CTLOPS_POKE_FINI:
	case DDI_CTLOPS_INTR_HILEVEL:
	case DDI_CTLOPS_XLATE_INTRS:
		return (DDI_FAILURE);

	default:
		/*
		 * Pass this request up to my parent, I don't know how to deal
		 * with it.
		 */
		return (ddi_ctlops(d, r, o, a, v));
	}
}


/*
 * Autoconfiguration Routines
 */

static int
is_identify(dev_info_t *dev)
{
	char *name = ddi_get_name(dev);

        /*
	 * This module drives PN_NAME devices
	 */

	if (strcmp(name, PN_NAME) == 0 || strcmp(name, PN_NAME_ALT) == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}



/*
 * Determine whether String Controller board is present.
 */
static int
is_probe(dev_info_t *dev)
{
	register is_reg_t *rp;
	register struct is_ctlr *c;
	ddi_idevice_cookie_t idc;
	ddi_iblock_cookie_t ibc;
	caddr_t reg;
	int	slv, pri, any_slave_present;
	long	id;

	/*
	 * We know how many slaves we will support
	 * simply from the number of register sets
	 * we have in our device node.
	 */

	if (nisc == 0) {
		if (ddi_dev_nregs(dev, &nisc) != DDI_SUCCESS) {
			return (DDI_PROBE_FAILURE);
		}
		is_ctlr = (struct is_ctlr *)
		    kmem_zalloc(nisc * sizeof (struct is_ctlr), KM_SLEEP);
	}

	/*
	 * Hang MTSAFE property off this node.
	 */

	slv = D_MP;
	(void) e_ddi_prop_create(DDI_DEV_T_NONE, dev, DDI_PROP_CANSLEEP,
	    "mt-attr", (caddr_t) &slv, (int) sizeof (int));

	/*
	 * Cross reference between dev_info_t and is_ctlr struct.
	 */
	ddi_set_driver_private(dev, (caddr_t) is_ctlr);
	any_slave_present = 0;

	for (slv = 0; slv < nisc; slv++) {
		c = &is_ctlr[slv];
		bzero((caddr_t) c, sizeof (struct is_ctlr));
		ibc = (ddi_iblock_cookie_t *) 0;
		reg = (caddr_t) 0;

		if (ddi_add_intr(dev, slv, &ibc, &idc, isintr, (caddr_t) c)) {
			goto failure;
		}

		if (ddi_map_regs(dev, (u_int)slv, &reg, (off_t)0, ISHWSIZE)) {
			goto failure;
		}

		/* get device register location */
		rp = (is_reg_t *) reg;
		c->ic_reg = rp;

		/*
		 * Attempt to read board ID register.
		 */
		if (ddi_peekl(dev, (long *)&rp->dev_bir, &id) != DDI_SUCCESS) {
			goto failure;
		}
		if (id == PM_ID) {
			cmn_err(CE_WARN, "is_probe: PM- is not supported");
			goto failure;
		}

		/*
		 * Wait for the reset which was
		 * started by booting to complete.
		 */
		DDI_CDELAY((rp->dev_csr & CSR_RESET) == 0, reset_delay);
		if (rp->dev_csr & CSR_RESET) {
			goto failure;
		}
#ifndef lint
		id = rp->dev_resp;		/* clear response reg valid */
#endif

		c->ic_flags |= IS_PRESENT;	/* indicate probe worked */
		c->ic_ctlr = slv;
		c->ic_chan = 0;
		c->ic_csflags = IPI_MAKE_ADDR(0, slv, IPI_NO_ADDR);
		c->ic_intpri = pri = idc.idev_priority;
		c->ic_vec = idc.idev_vector;
		c->ic_dip = dev;
		if (ipi_lkarg == (void *) 0) {
			ipi_lkarg = (void *) ibc;
			cv_init(&is_acv, "is_acv", CV_DRIVER, (void *) ibc);
		}
		/*
		 * Setup to be called by IPI Host Adapter layer for requests
		 * to the channel number supported by this channel board.
		 *
		 * This "cannot fail".
		 */
		if (ipi_channel(0, slv, &isc_ipi_driver, (int)c, pri)) {
			goto failure;
		}

		/*
		 * We have at least 1 valid slave (panther board)
		 */
		any_slave_present = 1;
		continue;

failure:

		if (ibc) {
			ddi_remove_intr(dev, slv, ibc);
		}

		if (reg) {
			ddi_unmap_regs(dev, slv, &reg, (off_t)0, (off_t)0);
		}

		/* Zero the ctlr entry so we can't use it. */
		bzero((caddr_t) c, sizeof (struct is_ctlr));
	}

	if (any_slave_present) {
		return (DDI_PROBE_SUCCESS);
	} else {
		kmem_free((caddr_t) is_ctlr, nisc * sizeof (struct is_ctlr));
		nisc = 0;
		ddi_set_driver_private(dev, (caddr_t) NULL);
		return (DDI_PROBE_FAILURE);
	}
}


/*
 * Attach IPI slave boards
 */

static int
is_attach(dev_info_t *dev, ddi_attach_cmd_t cmd)
{
	register struct is_ctlr *c;
	register struct ipiq_free_list *flp;
	u_int	slave;
	int	sc;

	for (sc = 0; sc < nisc; sc++) {
		c = &is_ctlr[sc];

		/*
		 * If a ctlr's dev_info_t pointer is NULL, then it doesn't
		 * exist, so move on to the next candidate
		 */
		if (c->ic_dip == NULL)
			continue;

		slave = IPI_SLAVE(c->ic_csflags);

		/*
		 * If the free list hasn't been initialized, do it now.
		 * Allocate a small number of requests for probing.
		 */
		mutex_enter(&ipi_lock);
		if ((flp = is_free_list)->fl_size == 0) {
			register int i;
			for (i = 0; i < IS_NLIST; i++, flp++)
				flp->fl_size = IS_SIZE(i);
			(void) is_alloc(c, slave, IS_INIT_ALLOC, IS_INIT_SIZE,
			    IPI_MUST_ALLOC);
		}

		/*
		 * There is a race condition here where an asynchronous
		 * response packet can come in prior to any handler
		 * for it being set up.
		 *
		 * At any rate, enable interrupts *after* calling ipi_channel
		 * so that the IPI mutex is sure to be initialized.
		 */
		c->ic_reg->dev_vector = c->ic_vec;
		c->ic_reg->dev_csr |= CSR_EIRRV;
#ifndef	NORAWF
		/*
		 * Flush write
		 */
		slave = c->ic_reg->dev_csr;
#endif
		mutex_exit(&ipi_lock);
	}

	/*
	 * Normally we would do a ddi_report_dev(dev); here but the pn
	 * nexus has an inappropriate OBP node (regs for each ipi3sc).
	 * So here we just print something like "pn0 at vme0" and the
	 * REPORTDEV ctlop takes care of printing the correct register
	 * information for each ipi3sc that really exists.
	 */
	cmn_err(CE_CONT, "?%s%d at %s%d\n", ddi_get_name(dev),
	    ddi_get_instance(dev), ddi_get_name(ddi_get_parent(dev)),
	    ddi_get_instance(ddi_get_parent(dev)));
	return (DDI_SUCCESS);
}


/*
 * Send a command to the IPI channel.
 */
static void
is_cmd(register struct ipiq *q)
{
	register struct is_ctlr *c = (struct is_ctlr *)q->q_ch_data;
	volatile u_long status;
	int rval, crit;


	q->q_next = NULL;

	/*
	 * If you DMA sync the command here, you shouldn't have to
	 * ever do it again since nobody should touch this command
	 * again until it is processed by the panther board.
	 */
	rval = ddi_dma_sync(q->q_ihandle, q->q_ioff,
	    q->q_cmd_len, DDI_DMA_SYNC_FORDEV);

	if (rval != DDI_SUCCESS) {
		cmn_err(CE_WARN, "is_cmd: ddi_dma_sync FORDEV failed "
		    "q=0x%x q->q_cmd 0x%x q->q_cmd_ioaddr 0x%x",
		    q, q->q_cmd, q->q_cmd_ioaddr);
	}

	/*
	 * Put the command onto the tail of the queue.
	 */

	if (c->ic_wait.q_head) {
		c->ic_wait.q_tail->q_next = q;
		c->ic_wait.q_tail = q;
		q = c->ic_wait.q_head;
	} else {
		c->ic_wait.q_head = c->ic_wait.q_tail = q;
	}

	/*
	 * If the command register is busy, schedule an interrupt
	 * when it isn't.
	 *
	 * This is a critical section, so mark it so. Note that
	 * this doesn't obviate locking, but it should at least
	 * give us a fighting chance to be not preempted away
	 * somewhere else.
	 */

	crit = ddi_enter_critical();
	status = c->ic_reg->dev_csr;

	if (status & CSR_CRBUSY) {
		if ((status & CSR_EICRNB) == 0) {
			c->ic_reg->dev_csr |= CSR_EICRNB;
#ifndef	NORAWF
			/*
			 * Flush write to csr by reloading status
			 */
			status = c->ic_reg->dev_csr;
#endif
		}
		ddi_exit_critical(crit);

	} else {

		/*
		 * Ready to send a command.
		 * Send the command by putting its DVMA address in
		 * the command register.
		 */
		c->ic_reg->dev_cmdreg = (u_long)q->q_cmd_ioaddr;

#ifndef	NORAWF
		/*
		 * Flush store buffer by reading the same register.
		 * Panther spec indicates that this register is
		 * indeed read/write.
		 */
		status = c->ic_reg->dev_cmdreg;
#endif

		ddi_exit_critical(crit);

		/*
		 * Advance the queue pointer.
		 */
		c->ic_wait.q_head = q->q_next;

 		/*
		 * Do all printout gup *after* leaving critical section
		 */

		DPRINTF(IS_CMD, ("is_cmd: q = 0x%x q_buf = "
		    "0x%x q_dma_info = 0x%x q_cmd_pkt 0x%x "
		    "cmd_ioaddr 0x%x\n", q, q->q_buf, q->q_dma_info,
		    q->q_cmd_pkt, q->q_cmd_ioaddr));

		IPI_PRINT_CMD(IS_CMD,
		    (IPI_CHAN(q->q_csf), q->q_cmd, "is_cmd: "));
		TRACE_4(TR_FAC_IPI, TR_IPI_IS_CMD,
			"is_cmd:ctlr %x refnum %x cmd_ioaddr %x opcode %x",
			c->ic_ctlr, q->q_refnum,
			q->q_cmd_ioaddr, q->q_cmd->hdr_opcode);

	}
}

/*
 * Interrupt handling routine.
 */
static u_int
isintr(caddr_t iarg)
{
	struct is_ctlr *c = (struct is_ctlr *) iarg;
	struct ipiq *q;

	mutex_enter(&ipi_lock);

	if ((q = is_poll_intr(c)) != NULL) {
		/*
		 * If we have a valid q, do the processing for the interrupt
		 */
		if (q != (struct ipiq *) -1 && q != (struct ipiq *) -2)
			ipi_intr(q);
		mutex_exit(&ipi_lock);
		return (DDI_INTR_CLAIMED);
	} else {
		mutex_exit(&ipi_lock);
		cmn_err(CE_WARN, "is%d: spurious interrupt", c->ic_ctlr);
		return (DDI_INTR_UNCLAIMED);
	}
}

/*
 * Poll routine called by IPI layer.
 */
static struct ipiq *
is_poll(struct ipiq *q)
{
	struct ipiq 	*qq;
	qq = is_poll_intr((struct is_ctlr *)q->q_ch_data);
	if (qq == (struct ipiq *) -1 || qq == (struct ipiq *) -2)
		qq = NULL;
	return (qq);
}

/*
 * Internal version of poll.
 */
static struct ipiq *
is_poll_intr(struct is_ctlr *c)
{
	struct ipiq	*q;		/* request associated with interrupt */
	struct ipiq	*rq;		/* request for pending commands */
	volatile u_long		status;
	u_long		response;
	int		ctlr;
	int		rval;
	caddr_t tmp;

	q = NULL;
	response = 0;
	ctlr = c->ic_ctlr;		/* controller number for messages */
	status = c->ic_reg->dev_csr;	/* read status register */

	DPRINTF(IS_FINE_INTR, ("is_poll_intr: IPI CSR = 0x%x\n", status));

	if (status & CSR_RRVLID) {
		DPRINTF(IS_INTR | IS_FINE_INTR,
		    ("is_poll_intr: Handling Interrupt status = CSR_RRVLID\n"));
		if ((status & (CSR_ERROR | CSR_MRINFO)) == 0) {
			/*
			 * Successful command completion.
			 * The response register has the command reference
			 * number.
			 */
			response = c->ic_reg->dev_resp;
			TRACE_3(TR_FAC_IPI, TR_IPI_INTR_OK,
				"ipi_intr_OK:ctlr %x status %x resp %x",
				ctlr, status, response);
			if ((q = ipi_lookup((u_short)response)) == NULL) {
				DPRINTF(IS_INTR | IS_FINE_INTR,
				    ("is%d: refnum %x lookup failed\n",
				    response, c->ic_ctlr));
			} else {
				q->q_result = IP_SUCCESS;
			}
		} else if (status & CSR_MRINFO) {
			q = is_get_resp(c, status);	/* handle response */
			if (!q) {
				DPRINTF(IS_INTR | IS_FINE_INTR,
				    ("is_poll_intr:q is null 3 fm "
				    "is_get_resp"));
			}
		} else {
			q = is_fault(c, status);	/* handle ERROR */
			if (!q) {
				DPRINTF(IS_INTR | IS_FINE_INTR,
				    ("is_poll_intr:q is null 4 fm is_fault"));
			}
		}
	}

	/*
	 * See if there are any more commands queued that can now be sent.
	 */
	if ((status & (CSR_EICRNB | CSR_CRBUSY)) == CSR_EICRNB) {
		/*
		 * If q isn't already set, set it to a invalid non-NULL value.
		 * If we set it to zero we cause the caller up above to
		 * signal that a spurrious interrupt occured when it hasn't.
		 */

		if (q == NULL)
			q = (struct ipiq *) -1;
		if ((rq = c->ic_wait.q_head) != NULL) {
			if ((c->ic_wait.q_head = rq->q_next) == NULL)
				c->ic_wait.q_tail = NULL;
			c->ic_reg->dev_cmdreg = (u_long)rq->q_cmd_ioaddr;

#ifndef	NORAWF
			/*
			 * Flush write by rereading same register
			 */
			status = c->ic_reg->dev_cmdreg;
#endif
		}
		if (c->ic_wait.q_head == NULL) {
			c->ic_reg->dev_csr &= ~CSR_EICRNB;
#ifndef	NORAWF
			/*
			 * Flush write by rereading same register
			 */
			status = c->ic_reg->dev_csr;
#endif
		}
	}

	if (q == NULL) {
		/*
		 * We *know* we're a vectored device, so we
		 * really cannot get 'spurious' interrupts.
		 * We get into this situation by stuffing
		 * a command into the command register in
		 * is_cmd when an interrupt is active
		 * but pinned on ipi_lock.
		 */
		q = (struct ipiq *) -2;
	}
	return (q);
}

/*
 * Get response.
 *	This rarely happens: robustness is more important than speed here.
 */
static struct ipiq *
is_get_resp(struct is_ctlr *c, u_long status)
{
	struct ipiq	*q;		/* request associated with interrupt */
	u_long		response;
	volatile u_long		*lp;
	volatile u_long		*rlp;
	union {				/* local copy of response */
		struct ipi3resp hdr;		/* to access header fields */
		u_long	l[1];			/* copy a word at a time */
		u_char	c[ISC_MAX_RESP];	/* maximum response size */
	} resp;
	int		ctlr;
	int		resp_len;	/* length of response packet */
	int		cmd_len;	/* length of command packet */
	char		async;		/* response is asynchronous */
	int		i;
	int 		rval;		/* from ddi_dma_sync */

	q = NULL;
	response = 0;
	ctlr = c->ic_ctlr;	/* controller number for messages */

	/*
	 * There is a response packet.  It must be read before the response
	 * register is read.  Get first word, containing refnum and length.
	 */
	rlp = &c->ic_reg->dev_resp_pkt[0];
	lp = resp.l;
	*lp++ = *rlp++;
	resp_len = i = resp.hdr.hdr_pktlen + sizeof (resp.hdr.hdr_pktlen);

	/*
	 * Check for short (or no) response.
	 */
	if (resp_len < sizeof (struct ipi3resp)) {
		response = c->ic_reg->dev_resp;		/* clear rupt */
		cmn_err(CE_WARN, "is%d: response too short.  len %d min"
		    " %d response %x", c->ic_ctlr, resp_len,
		    sizeof (struct ipi3resp), response);
		rlp--;
		TRACE_5(TR_FAC_IPI, TR_IPI_INTR_RESP,
			"ipi_intr_resp:ctlr %x status %s resp_pkt %x %x %x",
			ctlr, status, rlp[0], rlp[1], rlp[2]);
		return (NULL);
	}

	/*
	 * Check for response too long.
	 */
	if (resp_len > sizeof (resp)) {
		cmn_err(CE_WARN, "is%d: response too long. max %d "
		    "len %d truncating", c->ic_ctlr, sizeof (resp), resp_len);
		resp_len = i = sizeof (resp);
		resp.hdr.hdr_pktlen = resp_len - sizeof (u_short);
		while ((i -= sizeof (u_long)) > 0)
			*lp++ = *rlp++;
		ipi_print_resp(c->ic_chan, &resp.hdr, "truncated response");
	}

	/*
	 * Copy rest of response.  Use only word fetches.
	 * Response buffer should be word aligned.
	 */
	while ((i -= sizeof (u_long)) > 0)
		*lp++ = *rlp++;

	/*
	 * If asynchronous, get ipiq in which to place response.
	 * Otherwise find command from the reference number.
	 */
	async = (IP_RTYP(resp.hdr.hdr_maj_stat) == IP_RT_ASYNC);
	if (async) {
		q = ipiq_get(is_free_list, resp_len, is_asyn_ready);
		if (q == NULL) {
#ifndef	NORAWF
			volatile u_long stuff;
#endif
			/*
			 * No place to put asynchronous response.
			 * Don't read the response register, leaving the
			 * interrupt pending.  Disable the rupt, will re-enable
			 * when called back indicating an ipiq is free.
			 */
			c->ic_reg->dev_csr &= ~CSR_EIRRV;	/* disable */
#ifndef	NORAWF
			stuff = c->ic_reg->dev_csr;
#endif
			return (NULL);
		}
	} else if ((q = ipi_lookup(resp.hdr.hdr_refnum)) == NULL) {
		ipi_print_resp(c->ic_chan, &resp.hdr,
			"is_poll_intr: resp for unknown cmd");
		TRACE_5(TR_FAC_IPI, TR_IPI_INTR_RESP,
			"ipi_intr_resp:ctlr %x status %s resp_pkt %x %x %x",
			ctlr, status, resp.l[0], resp.l[1], resp.l[2]);
		response = c->ic_reg->dev_resp;		/* clear rupt */
		return (NULL);
	}

	/*
	 * Find place for response after command area.
	 * Command areas are allocated large enough for this.
	 */
	cmd_len = (q->q_cmd->hdr_pktlen
		+ sizeof (q->q_cmd->hdr_pktlen) + sizeof (long) - 1)
		& ~(sizeof (long) - 1);
	if (async)
		cmd_len = 0;
	lp = (u_long *) ((int)q->q_cmd + cmd_len);
	q->q_resp = (struct ipi3resp *)lp;
	for (rlp = resp.l; resp_len > 0; resp_len -= sizeof (u_long))
		*lp++ = *rlp++;

	/*
	 * Now that response packet has been read, it is safe to read the
	 * response register to clear the pending interrupt.  It should
	 * contain the command reference number.
	 */
	response = c->ic_reg->dev_resp;
	if (async) {
		q->q_resp->hdr_slave = IPI_SLAVE(c->ic_csflags);
		(void) ipi_async((int)c->ic_chan, q);
	} else {
		if (response != resp.hdr.hdr_refnum) {
			cmn_err(CE_WARN, "is%d: response reg %x not "
			    "same as packet refnum %x",
			    c->ic_ctlr, response, resp.hdr.hdr_refnum);
		}

		/*
		 * If major status was simple success (0x18), set result
		 * accordingly, otherwise, just complete (probably error).
		 */
		q->q_result =
			(resp.hdr.hdr_maj_stat == (IP_MS_SUCCESS | IP_RT_CCR))
			? IP_SUCCESS : IP_COMPLETE;
	}

	TRACE_5(TR_FAC_IPI, TR_IPI_INTR_RESP,
		"ipi_intr_resp:ctlr %x status %s resp_pkt %x %x %x",
		ctlr, status, resp.l[0], resp.l[1], resp.l[2]);

	/*
	 * Since responses are read via the CPU, not via DMA,
	 * no ddi_dma_sync is necessary.
	 */
	return (q);
}

/*
 * Callback from ipiq_get when a request area is available.
 * Enable all controllers for interrupt when response register valid.
 * The resulting interrupt will grab the ipiq (if really available) or
 * will just disable again.
 */
static int
is_asyn_ready(void)
{
	struct is_ctlr	*c;
	for (c = is_ctlr; c < &is_ctlr[nisc]; c++) {
		if (c->ic_flags & IS_PRESENT) {
#ifndef	NORAWF
			volatile u_long stuff;
#endif
			c->ic_reg->dev_csr |= CSR_EIRRV;	/* enable */
#ifndef	NORAWF
			stuff = c->ic_reg->dev_csr;
#endif
		}
	}
}

/*
 * Handle error from firmware.
 *
 * This type of error is indicated by status of RRVLID, ERROR, but not MRINFO.
 * The response register contains the value that was written into the command
 * register, not the reference number, since the error occurred in fetching
 * the command packet, the firmware doesn't know the reference number.
 *
 * Find the request and return it's pointer.
 */
static struct ipiq *
is_fault(struct is_ctlr *c, u_long status)
{
	int		ctlr;
	char		*msg;
	long		refnum;
	int		response;
	struct ipiq	*q;

	ASSERT((status & CSR_ERROR) != 0);

	ctlr = c->ic_ctlr;	/* controller number for messages */

	/*
	 * First word in response is the DVMA address of the command packet.
	 */
	response = c->ic_reg->dev_resp;

	cmn_err(CE_WARN, "is%d: error status %x response %x",
	    c->ic_ctlr, status, response);

	switch ((status & CSR_FAULT) >> CSR_FAULT_SHIFT) {
	case CSR_FAULT_VME_B:
		msg = "bus error";
		break;
	case CSR_FAULT_VME_T:
		msg = "timeout";
		break;
	case CSR_INVAL_CMD:
		msg = "invalid command reg write";
		break;
	default:
		msg = "unknown fault code";
		break;
	}

	/*
	 * Search for command packet with this I/O address.
	 */
	if ((q = ipi_lookup_cmdaddr((caddr_t)response)) != NULL) {
		q->q_result = IP_ERROR;
		refnum = q->q_refnum;
	} else {
		refnum = 0;
	}

	cmn_err(CE_WARN, "is%d: ctlr fault 0x%x - %s on cmd refnum 0x%x",
	    c->ic_ctlr, status, msg, refnum);

	TRACE_3(TR_FAC_IPI, TR_IPI_INTR_ERR,
		"ipi_intr_error:ctlr %x status %x resp %x",
		ctlr, status, response);

	return (q);
}

/*
 * Allocate command packet and do DMA setup.  Called even if no data transfer.
 */

/* ARGSUSED */
static struct ipiq *
is_setup(
	register struct is_ctlr *c,
	register struct buf *bp,
	int cmdlen,
	int resplen,
	int (*callback)(),
	int qflags)
{
	register struct ipiq *q;

	/*
	 * If there's a buffer, add length of TNP to requested packet length.
	 * Alignment restrictions handled during DMA mapping.
	 */
	if (bp) {
		cmdlen += 2 * sizeof (caddr_t);	/* 2 words for TNP and pad */
	}

	/*
	 * Allocate a command packet if possible.
	 */
	cmdlen += ISC_MAX_RESP + sizeof (caddr_t);	/* room for response */

again:

	if ((q = ipiq_get(is_free_list, cmdlen, callback)) == NULL) {
		DPRINTF(IS_ERROR,
		    ("is_setup: ipiq_get failed. q = 0x%x\n", q));
		return (NULL);
	}

	if (bp == NULL) {
		q->q_dhandle = 0;	/* no data transfer */
		q->q_dma_len = 0;
		q->q_tnp_len = 0;
		q->q_dma_info = NULL;
		q->q_tnp = NULL;
		q->q_buf = NULL;
	} else {
		ddi_dma_handle_t handle;
		ddi_dma_cookie_t cookie;
		int flags, err, (*cbarg)();
		caddr_t arg;

		if (callback == IPI_SLEEP) {
			cbarg = is_await;
			arg = (caddr_t) is_await;
		} else if (callback == IPI_NULL) {
			cbarg = NULL;
			arg = (caddr_t) 0;
		} else {
			cbarg = is_await;
			arg = (caddr_t) callback;
		}

		if (bp->b_flags & B_READ)
			flags = DDI_DMA_READ;
		else
			flags = DDI_DMA_WRITE;

		flags |= DDI_DMA_VME_USEA32;

		/*
		 * We either want to return right away (cbarg == NULL),
		 * or we want to force a callback to is_await.
		 *
		 * The reason we cannot do a direct callback to our
		 * caller is that we need to capture the ipi_lock
		 * when we get called back.
		 *
		 * The reason we cannot just sleep in the DMA routines
		 * is we need to make sure that the ipi_lock is
		 * released while we await some DMA resources.
		 */

		err = ddi_dma_buf_setup(c->ic_dip, bp, flags,
		    cbarg, arg, &is_lim, &handle);

		DPRINTF(IS_SETUP, ("is_setup: dma setup %d\n", err));

		switch (err) {
		case DDI_DMA_MAPPED:
			err = 0;
			break;

		case DDI_DMA_NORESOURCES:
			break;

		case DDI_DMA_NOMAPPING:
			bp->b_error = EFAULT;
			break;

		case DDI_DMA_TOOBIG:
			bp->b_error = EFBIG;
			break;
		default:
			bp->b_error = EIO;
			break;
		}

		if (err != DDI_DMA_MAPPED && err != DDI_DMA_NORESOURCES) {
			cmn_err(CE_WARN, "is_setup: dmasetup returns %d", err);
		}

		if (err == DDI_DMA_NORESOURCES) {
			ipiq_free(is_free_list, q);
			if (callback == IPI_SLEEP) {
				DPRINTF(IS_SETUP, ("is_setup: sleeps\n"));
				cv_wait(&is_acv, &ipi_lock);
				goto again;
			} else {
				return (NULL);
			}
		}

		if (err) {
			ipiq_free(is_free_list, q);
			cmn_err(CE_WARN, "is_setup: DMA err %d", bp->b_error);
			bp->b_flags |= B_ERROR;
			return (NULL);
		}

		if (ddi_dma_htoc(handle, 0, &cookie)) {
			cmn_err(CE_WARN, "is_setup: ddi_dma_htoc fails");
			ipiq_free(is_free_list, q);
			ddi_dma_free(handle);
			bp->b_flags |= B_ERROR;
			bp->b_error = EIO;
			return (NULL);
		}

		if (cookie.dmac_address & 0x1) {
			cmn_err(CE_PANIC, "is_setup: odd dma address 0x%x",
			    cookie.dmac_address);
			/* NOTREACHED */
		}

		q->q_dhandle = handle;
		/*
		 * It would be nice to propagate VME address modifiers
		 * here, but since the panther board doesn't use anything
		 * but 32 bit supervisor mode accesses. There's no
		 * point in complaining.
		 */
		q->q_dma_info = (caddr_t) cookie.dmac_address;
		q->q_buf = bp;
		q->q_dma_len = bp->b_bcount;
		q->q_tnp = (char *) &q->q_dma_info;
		q->q_tnp_len = sizeof (caddr_t);
	}
	q->q_ch_data = (caddr_t)c;

	DPRINTF(IS_SETUP,
	    ("is_setup: q = 0x%x q_cmd_pkt 0x%x\n"
	    "q_cmd_ioaddr 0x%x q_buf = 0x%x q_dma_info 0x%x "
	    "q_dhandle 0x%x q->q_ihandle 0x%x\n",
	    q, q->q_cmd_pkt, q->q_cmd_ioaddr, q->q_buf, q->q_dma_info,
	    q->q_dhandle, q->q_ihandle));

	return (q);
}

static int
is_await(caddr_t arg)
{
	int rval;
	int (*cfunc)() = (int (*)()) arg;

	DPRINTF(IS_SETUP, ("is_await: awakens\n"));
	mutex_enter(&ipi_lock);
	if (cfunc == is_await) {
		cv_broadcast(&is_acv);
		rval = 1;
	} else {
		rval = (*cfunc)((caddr_t)0);
	}
	mutex_exit(&ipi_lock);
	return (rval);
}

static void
is_relse(register struct ipiq *q)
{
	register struct is_ctlr *c;
	register struct ipiq	*rq;

	c = (struct is_ctlr *)q->q_ch_data;
	q->q_refnum = 0;
	if (q->q_dhandle) {
		/*
		 * ddi_dma_free calls ddi_dma_sync to handle cache consistency
		 */
		DPRINTF(IS_FREE, ("is_relse: dma_free q = "
		    "0x%x, q_dhandle = 0x%x\n",
		    q, q->q_dhandle));
		ddi_dma_free(q->q_dhandle);
		q->q_dhandle = (ddi_dma_handle_t) 0;
		q->q_dma_info = NULL;
		q->q_buf = NULL;
		q->q_dma_len = 0;
		q->q_tnp = NULL;
		q->q_tnp_len = 0;
	}

	if ((rq = q->q_respq) != NULL) {
		ipiq_free(is_free_list, rq);
		q->q_resp = NULL;
		q->q_respq = NULL;
	}
	ipiq_free(is_free_list, q);
}

/*
 * No-operation routine used for test_board, reset_board, reset_channel.
 */
/* ARGSUSED */
static void
is_nop(register struct ipiq *q)
{
	ipi_complete(q, IP_SUCCESS);
}

/*
 * Reset slave.
 *	This resets the Panther controller board.
 *	This routine is a no-op the first time after boot since the board
 *	was presumably reset by the boot.  This saves lot of time.
 */
static void
is_reset_slave(register struct ipiq *q)
{
	volatile u_long stuff;
	register struct is_ctlr	*c;

	c = (struct is_ctlr *)q->q_ch_data;
	if ((c->ic_flags & IS_ENABLE_RESET) == 0) {
		c->ic_flags |= IS_ENABLE_RESET;
		ipi_complete(q, IP_SUCCESS);
		return;
	}

	if (!is_reset_enable) {
		cmn_err(CE_NOTE,
		    "isc%d: is_reset_slave: slave reset not enabled",
		    c->ic_ctlr);
		ipi_complete(q, IP_ERROR);
		return;
	}

	cmn_err(CE_NOTE, "isc%d: resetting slave", c->ic_ctlr);

	/*
	 * Clear queue pointers.  Requests will be taken away by the IPI layer.
	 */
	c->ic_wait.q_head = c->ic_wait.q_tail = NULL;	/* drop queues */
	c->ic_reg->dev_csr = CSR_RESET;	/* reset controller board */
#ifndef	NORAWF
	stuff = c->ic_reg->dev_csr;
#endif
	ipi_retry_slave(q, IPI_SLAVE(q->q_csf)); /* retry all requests */
	is_reset_test(q);	/* test for completion */
}

/*
 * Callout-driven routine to respond to reset slave request.
 */
static void
run_is_reset_test(caddr_t arg)
{
	mutex_enter(&ipi_lock);
	is_reset_test((struct ipiq *) arg);
	mutex_exit(&ipi_lock);
}

static void
is_reset_test(register struct ipiq *q)
{
	register is_reg_t *rp;
	register struct is_ctlr	*c;
	volatile u_long stuff;


	c = (struct is_ctlr *)q->q_ch_data;
	rp = c->ic_reg;
	if (q->q_flag & IP_SYNC) {
		DDI_CDELAY((rp->dev_csr & CSR_RESET) == 0, reset_delay);
	} else if (rp->dev_csr & CSR_RESET) {
		timeout(run_is_reset_test, (caddr_t)q, drv_usectohz(1000000));
		return;
	} else if ((c->ic_flags & IS_RESET_WAIT) == 0) {
		/*
		 * Additional delay to get drives initialized.
		 */
		c->ic_flags |= IS_RESET_WAIT;
		timeout(run_is_reset_test, (caddr_t)q,
		    drv_usectohz(1000000) * is_post_reset_wait);
		return;
	}
	c->ic_flags &= ~IS_RESET_WAIT;
	if (rp->dev_csr & CSR_RESET) {
		cmn_err(CE_WARN, "is%d: ctlr reset timed out", c->ic_ctlr);
		ipi_complete(q, IP_ERROR);
		return;
	}
	stuff = rp->dev_resp;		/* clear response register valid */
	rp->dev_vector = c->ic_vec;
	rp->dev_csr |= CSR_EIRRV;	/* enable rupt on response */
#ifndef	NORAWF
	stuff = rp->dev_csr;
#endif
	ipi_complete(q, IP_SUCCESS);
}

/*
 * Allocate resources for future requests.
 *	Controller driver is declaring its maximum needs.  It isn't
 *	necessary to allocate all of the structures mentioned, since not
 *	all controllers will be completely busy at any one time, but it
 *	must be possible for the controller to set up a request of the
 *	largest declared size.
 *
 *	This may be called multiple times by the same controller if it
 *	requires differently sized packets.
 *
 *	If this is called more than once for the same sized packet for the
 *	same controller, the allocations don't add.  This is so the controller
 *	can go through re-initialization.
 */
/* ARGSUSED */
static int
is_alloc(struct is_ctlr  *c,
	u_int		slave,  /* slave address - not needed here */
	int		count,  /* upper bound on number of structs needed */
	int		size, 	/* packet size required */
	int		flag)   /*
				 * IPI_MAY_ALLOC = ok to fail,
				 * IPI_MUST_ALLOC = must succeed
				 */

{
	struct ipiq_free_list	*flp;		/* free list */
	struct ipiq_free_list	*fflp;		/* found free list */
	struct ipiq_chunk	*qcp;		/* New area of IPIQs */
	struct ipiq		*q;		/* IPI queues */
	caddr_t			cmd;		/* command packets */
	caddr_t			cmd_start;	/* start of command area */
	caddr_t		iopb_start;	/* start of command area */
	ddi_dma_handle_t handle = (ddi_dma_handle_t) 0;
	ddi_dma_cookie_t cookie;
	ddi_dma_req_t		dma_req;
	int			len;		/* length of packet area */
	int			chunk_len;	/* length of area for chunk */
	int			i;
	int			must_alloc;

	must_alloc = (flag == IPI_MUST_ALLOC);

	/*
	 * Add room for response, pad to minsize constraints
	 */

	size += ISC_MAX_RESP;
	while (size & 0x3)
		size++;

	/*
	 * We should probably use ddi_iomin to make sure that
	 * our min_effect and min_xfer fields fit within size.
	 */
	if (size > IS_MAX_SIZE)
		size = IS_MAX_SIZE;

	/*
	 * Find free list for this size.
	 */
	fflp = NULL;
	i = 0;
	for (flp = is_free_list; flp->fl_size > 0; flp++, i++) {
		if (size <= flp->fl_size) {
			size = flp->fl_size;
			fflp = flp;
			break;
		}
	}
	if (fflp == NULL)
		return (0);
	count -= c->ic_alloc[i];	/* subtract part already allocated */
	if (count <= 0)
		return (1);

	/*
	 * Allocate ipiqs in a "chunk", so IPI layer can find all ipiqs.
	 * Do this before going to effort of a ddi_iopb_alloc.
	 */
	chunk_len =
	    sizeof (struct ipiq_chunk) + (count - 1) * sizeof (struct ipiq);

	qcp = (struct ipiq_chunk *)kmem_zalloc((u_int)chunk_len, KM_SLEEP);

	if (qcp == NULL) {
		if (must_alloc)
			cmn_err(CE_WARN,
			    "is_alloc: couldn't get memory for ipiq chunks");
		return (0);
	}

	/*
	 * calculate lengths of areas needed.
	 */
	len = count * size;

	/*
	 * Now attempt to allocate IOPB space
	 */
	if (ddi_iopb_alloc(c->ic_dip, &is_lim, len, &iopb_start)) {
		if (must_alloc)
			cmn_err(CE_WARN,
			    "is%d: cannot allocate iopb space for len %d",
			    ddi_get_instance(c->ic_dip), len);
		kmem_free((caddr_t) qcp, chunk_len);
		return (0); 		/* shouldn't happen */
	}
	dma_req.dmar_limits = &is_lim;
	dma_req.dmar_flags =
	    DDI_DMA_RDWR|DDI_DMA_CONSISTENT|DDI_DMA_VME_USEA32;

	/*
	 * I'd like to not use DDI_DMA_SLEEP because we
	 * hold ipi_lock here.
	 */
	dma_req.dmar_fp = DDI_DMA_SLEEP;	/* XXX */
	dma_req.dmar_arg = NULL;		/* XXX */
	dma_req.dmar_object.dmao_size = len;
	dma_req.dmar_object.dmao_type = DMA_OTYP_VADDR;
	dma_req.dmar_object.dmao_obj.virt_obj.v_addr = iopb_start;
	dma_req.dmar_object.dmao_obj.virt_obj.v_as = NULL;

	if (ddi_dma_setup(c->ic_dip, &dma_req, &handle) != DDI_SUCCESS) {
		if (must_alloc)
			cmn_err (CE_WARN, "is_alloc: cannot map iopbs");
		ddi_iopb_free(iopb_start);
		kmem_free((caddr_t) qcp, chunk_len);
		return (0);		/* shouldn't happen */
	}

	if (ddi_dma_htoc(handle, (off_t) 0, &cookie)) {
		cmn_err(CE_WARN, "is_alloc: bad cookie in iopb");
		ddi_dma_free(handle);
		ddi_iopb_free(iopb_start);
		kmem_free((caddr_t) qcp, chunk_len);
		return (0);		/* shouldn't happen */
	}

	bzero((caddr_t) iopb_start, len);

	DPRINTF(IS_ALLOC, ("is_alloc: iopb_start dvma mapped "
	    "iopb_start = 0x%x mbinfo/cmd_ioaddr = 0x%x len = 0x%x "
	    "handle 0x%x \n",
	    iopb_start, cookie.dmac_address, len, handle));

	if (cookie.dmac_address & 0x1) {
		cmn_err(CE_WARN, "is_alloc: odd dma address 0x%x",
		    cookie.dmac_address);
	}

	c->ic_alloc[i] += count;	/* add to current allocation */

	/*
	 * Setup chunk.	Link all the queues together for the free list.
	 */
	cmd = iopb_start;
	for (q = qcp->qc_ipiqs; q < &qcp->qc_ipiqs[count]; q++) {
		q->q_cmd_pkt = cmd;
		q->q_cmd_len = size;
		q->q_ioff = (off_t) (cmd - iopb_start);
		if (ddi_dma_htoc(handle, q->q_ioff, &cookie))
			cmn_err(CE_PANIC, "is_alloc: ddi_dma_htoc fails");
		q->q_cmd_ioaddr = (caddr_t) cookie.dmac_address;
		q->q_ihandle = handle;

		DPRINTF(IS_ALLOC, ("is_alloc: COUNT %d q = 0x%x "
		    "cmd_pkt = 0x%x ioaddr = 0x%x handle 0x%x\n",
		    q - qcp->qc_ipiqs, q, q->q_cmd_pkt, q->q_cmd_ioaddr,
		    q->q_ihandle));

		q->q_next = q + 1;
		cmd += size;
	}
	q[-1].q_next = NULL;
	qcp->qc_end = q;

	/*
	 * Add the whole lot to the free list.
	 */
	ipiq_free_chunk(fflp, qcp);
	return (1);
}
