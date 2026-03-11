/*
 * Copyright (c) 1989-1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ipi.c	1.8	92/07/14 SMI"

/*
 * Host Adapter Layer for IPI Channels.
 *
 * This module links IPI device and controller drivers to
 * IPI Channel drivers.  The IPI Channel drivers call ipi_channel
 * to "register" with this module and declare their willingness
 * to accept requests.
 *
 * The basic structure passed by this module is the ipiq, which
 * contains pointers to the IPI command and response packets.
 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/buf.h>

#include <sys/cmn_err.h>
#include <sys/stropts.h>
#include <sys/kmem.h>
#include <sys/sysmacros.h>

#include <sys/time.h>
#include <sys/systm.h>
#include <sys/errno.h>

#include <sys/ddi.h>
#include <sys/sunddi.h>

#include <sys/ipi3.h>
#include <sys/ipi_driver.h>
#include <sys/ipi_chan.h>
#include <sys/vtrace.h>
#include <sys/debug.h>

#define	RESP_BUF_LEN	512	/* size of response unpacking buf (on stack) */

/*
 * Global IPI subsystem monitor lock (and its init arg)
 */
void *ipi_lkarg;
kmutex_t ipi_lock;

/*
 * Channel structure pointer anchor.
 * The number of channels is dynamically configured.
 */
static struct ipi_chan **ipi_chan;
static int	ipi_nchan;

/*
 * Debugging macros
 * The DPRINTF macro can be used by setting the debug_print_level to the
 * appropriate debugging level.  The debug levels are defined by the constants
 * below.  If multiple levels need to be output, just or the values together
 * into debug_print_level.  If debug_print_line is set, the line number of
 * the debugging statement is printed out also.
 *
 */
#define	IPI_WATCH	0x1
#define	IPI_REFNUM	0x2
#define	IPI_START	0x4
#define	IPI_RETRY	0x8

#define	IPIDBLVL	IPI_WATCH

#if 0
#define	IPIDEBUGSVR4
#endif

#ifdef IPIDEBUGSVR4
static int ipi_debug_print_line = 1;
static int ipi_debug_print_level = IPIDBLVL;

#define	DPRINTF(print_flag, args)			\
	if (ipi_debug_print_level & (print_flag) && ipi_debug_print_line) \
		prom_printf("ipi.c line %d: ", __LINE__);	\
	if (ipi_debug_print_level & (print_flag)) {	\
		prom_printf args;				\
	}

#define	IPI_PRINT_CMD(print_flag, args)			\
	if (ipi_debug_print_level & (print_flag) && ipi_debug_print_line) \
		prom_printf("ipi.c line %d: ", __LINE__);	\
	if (ipi_debug_print_level & (print_flag)) {	\
		ipi_print_cmd args;			\
	}

#define	IPI_PRINT_RESP(print_flag, args)			\
	if (ipi_debug_print_level & (print_flag) && ipi_debug_print_line) \
		prom_printf("ipi.c line %d: ", __LINE__);	\
	if (ipi_debug_print_level & (print_flag)) {	\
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
	if (ipi_debug_print_level & (print_flag) && ipi_debug_print_line) \
		prom_printf("ipi.c line %d: ", __LINE__);	\
	if (ipi_debug_print_level & (print_flag)) {	\
		debug_enter args;			\
	}

/* Need to get rid of these flags */
#else /* IPIDEBUGSVR4 */
#define	DPRINTF(print_flag, args)
#define	IPI_PRINT_CMD(print_flag, args)
#define	IPI_PRINT_RESP(print_flag, args)
#define	DEBUG_STOP(print_flag, args)
#endif /* IPIDEBUGSVR4 */

#define	CHANSET	4		/* number of channel pointers to extend by */

#define	IPI_RETRY_TIMEOUT	21	/* timeout for command retried */
#define	IPI_DEFAULT_TIMEOUT	19	/* default timeout for command */
static int ipi_retry_limit = IPI_RETRY_LIMIT;
static int ipi_retry_timeout = IPI_RETRY_TIMEOUT;
static int ipi_default_timeout = IPI_DEFAULT_TIMEOUT;


/*
 * Request lookup table.
 *
 * This table provides lookup of requests by command reference number.
 *
 * The range of command reference numbers should be larger than the number
 * of request packets in order to reduce the frequency re-use of
 * command reference numbers.  It cannot be increased beyond 64K-1.
 */
#define	MAX_REFNUM	1024		/* max cmd ref number (16 bits) */
int	ipi_lookup_len = MAX_REFNUM;	/* size of refnum lookup table */
static struct ipiq **ipi_ipiq_lookup;	/* lookup to IPIQ */

static int	ipi_refnum = 1;		/* Next cmd reference number to use */

/*
 * Header for list of ipiq allocations.
 */
struct ipiq_chunk ipiq_chunk_list = { &ipiq_chunk_list, 0};

#define	IPI_WATCH_TIME	8		/* interval between queue checks */
static int ipi_watch_time = IPI_WATCH_TIME;
#define	IPI_HZ	(drv_usectohz(1000000))

/*
 * Callback list.
 */
struct	ipi_callback {
	int	(*ic_fcn)();
};

#define	IPIQ_CBQ_LEN	10		/* one per driver should be enough */

static struct ipi_callback ipiq_callback_list[IPIQ_CBQ_LEN]; 	/* list */
static struct ipi_callback *ipiq_cb_in = ipiq_callback_list; 	/* in pointer */
static struct ipi_callback *ipiq_cb_out = &ipiq_callback_list[IPIQ_CBQ_LEN-1];
							/* out pointer */
static int	ipiq_free_wait;		/* processes waiting for ipiqs */
static kcondvar_t ipiq_fwcv;
static int	ipiq_callback_len;

static struct ipiq_stats {
	int	i_runout;		/* number of times out of ipiqs */
	int	i_runout_int;		/* number of times out of internal */
	int	i_max_qlen;		/* maximum callback length */
} ipiq_stats;

#define	PACK_SS(s1, s2)	(((s1) << 16) | (s2))

#define	PACK_CCCC(c1, c2, c3, c4) \
	(((c1) << 24) | ((c2) << 16) | ((c3) << 8) | (c4))

/* function prototypes */

static void ipi_init(void);
int ipi_device(int addr, int intpri, int flags, void (*async)(),
    void (*recover)(), caddr_t ctlr);
struct ipiq *ipi_setup(int addr, struct buf *bp, int cmdlen, int resplen,
    int (*callback)(), int flags);
void ipi_free(register struct ipiq *q);
void ipi_start(register struct ipiq *q, long flag, void (*func)());
/* setup q for call to channel */
static void ipi_setup_start(register struct ipiq *q, long flag, void (*func)());
void ipi_reset_slave(register struct ipiq *q, long flag, void (*func)());
void ipi_reset_chan(register struct ipiq *q, long flag, void (*func)());
void ipi_test_board(register struct ipiq *q, long flag, void (*func)());
void ipi_get_xfer_mode(register struct ipiq *q, long flag, void (*func)());
void ipi_set_xfer_mode(register struct ipiq *q, long flag, void (*func)(),
    int mode);
void ipi_reset_board(register struct ipiq *q, long flag, void (*func)());
void ipi_recover_chan(u_int chan, int code);
void ipi_intr(register struct ipiq *q);
void ipi_complete(register struct ipiq *q, int err);
int ipi_async(int chan, struct ipiq *q);
int ipi_poll(struct ipiq *qq, long time_out);
int ipi_channel(u_int chan, u_int slave, struct ipi_driver *dp, int arg,
    int intpri);
int ipi_free_chan(int chan);
void ipi_parse_resp(struct ipiq *q, struct ipi_resp_table *table, caddr_t arg);
static void ipi_print_parms(u_char *bp, u_char *cp);
int ipi_print_cmd(u_int chan, struct ipi3header *ip, char *message);
int ipi_print_resp(u_int chan, struct ipi3resp *rp, char *message);
void assign_refnum(struct ipiq *q);
void free_refnum(register struct ipiq *q);
struct ipiq *ipi_lookup(u_short refnum);
struct ipiq *ipi_lookup_cmdaddr(caddr_t io_addr);
int ipi_timeout(int csf, int new_time);
static void ipi_watch(void);		 /* look for hung IPI requests */
void ipi_retry(register struct ipiq *q);
void ipi_retry_slave(struct ipiq *qq, int slave);
int ipi_alloc(int csf, int count, int size, int flag);
struct ipiq *ipiq_get(struct ipiq_free_list *free_list, int size,
    int (*callback)());
void ipiq_free(struct ipiq_free_list *flp, register struct ipiq *q);
void ipiq_free_chunk(struct ipiq_free_list *flp,
    register struct ipiq_chunk *qcp);
int ipiq_wait(void);
static void ipiq_callback(int (*fp)());		/* schedule callback */
static int ipiq_call(void);			/* invoke callback */
int ipiq_audit(struct ipiq_free_list *free_list);
/*
 * Initialization:
 *	Called each time ipi_channel is called.  Therefore this allocation
 *	is only performed if an on-line channel board is configured.
 *  Setup IPI command reference number lookup.
 *  Start command timeout watchdog routine.
 */
static char	ipi_init_flag;		/* non-zero after initialization */

static void
ipi_init(void)
{
	if (ipi_init_flag)
		return;

	ipi_init_flag = 1;

#ifndef lint
	/*
	 * IPIQ must be aligned so that the low order bits of the intparm
	 * can be used for flags.  Lint doesn't understand why anyone would
	 * use constant expressions in conditionals.
	 */
	if (sizeof (struct ipiq) % sizeof (long)) {
		panic("ipiq improperly sized");
	}
#endif
	mutex_init(&ipi_lock, "IPI lock", MUTEX_DRIVER, ipi_lkarg);
	cv_init(&ipiq_fwcv, "IPI fqcv", CV_DRIVER, ipi_lkarg);

	/*
	 * Allocate and initialize command reference lookup table.
	 */
	ipi_ipiq_lookup = (struct ipiq **)
	    kmem_zalloc(sizeof (struct ipiq *) * ipi_lookup_len, KM_SLEEP);

	/*
	 * Schedule watchdog interrupt.
	 */
	(void) timeout(ipi_watch, (caddr_t)0, ipi_watch_time * IPI_HZ);

}

/*
 * Perform initialization for a device.
 *
 * Returns non-zero if the address passed is invalid or the channel and
 * slave are not attached.
 */
/* ARGSUSED */
int
ipi_device(
	int	addr,		/* IPI device address */
	int	intpri,
	int	flags,
	void	(*async)(),	/* async interrupt routine */
	void	(*recover)(),	/* driver recovery routine */
	caddr_t	ctlr)		/* driver info for ipiq structures */
{
	int	chan;
	int	slave;
	int	fac;
	struct ipi_chan *ch;
	struct ipi_slave *sl;

	if ((chan = IPI_CHAN(addr)) >= ipi_nchan || chan < 0 ||
	    (ch = ipi_chan[chan]) == NULL ||
	    ((slave = IPI_SLAVE(addr)) < 0 ||
	    slave >= IPI_NSLAVE) ||
	    ch->ic_slave[slave].ic_arg == 0 ||
	    (fac = IPI_FAC(addr)) != IPI_NO_ADDR &&
	    (fac < 0 || fac >= IPI_NFAC))
		return (-1);
	sl = &ch->ic_slave[slave];
	sl->ic_intpri = intpri;
	sl->ic_async = async;
	sl->ic_recover = recover;
	sl->ic_ctlr = ctlr;	/* driver info for ipiq structures */
	return (0);
}


/*
 * Allocate request (ipiq) structure for driver and setup DMA for buffer.
 *
 * The channel number is passed so that a compatible ipiq can be returned,
 * i.e. one with the appropriate mappings.
 * The command and response buffer lengths are passed in so that eventually
 * we can handle drivers that desire long responses.
 *
 * Returns NULL if temporarily out of IPIQs.
 * If buffer cannot be setup, returns NULL after setting error flags in buf.
 */
struct ipiq *
ipi_setup(
	int		addr,		/* IPI address */
	struct buf	*bp,		/* buffer for request (if any) */
	int		cmdlen,
	int		resplen,
	int		(*callback)(),	/* callback function */
	int		flags)		/* flags for request */
{
	register struct ipiq	*q;
	register struct ipi_chan *ch;
	register struct ipi_slave *sl;
	register u_int		chan;
	register u_int		slave;

	chan = IPI_CHAN(addr);
	slave = IPI_SLAVE(addr);
	if (chan >= ipi_nchan || slave >= IPI_NSLAVE ||
	    (ch = ipi_chan[chan]) == NULL ||
	    ((sl = &ch->ic_slave[slave])->ic_arg) == 0)
	{
		cmn_err(CE_WARN, "ipi_setup: invalid IPI address %x", addr);
		return (NULL);
	}

	q = (*ch->ic_driver->id_setup)(sl->ic_arg, bp, cmdlen, resplen,
	    callback, flags);

	if (q != NULL) {
		q->q_result = IP_SETUP;
		q->q_chan = ch;
		q->q_csf = addr;
		q->q_intclass = sl->ic_intpri;
		q->q_ctlr = sl->ic_ctlr;
		q->q_time = ch->ic_slave[slave].ic_time;
	}
	return (q);
}

/*
 * Release resources for request.
 */
void
ipi_free(register struct ipiq *q)
{
	free_refnum(q);
	(*q->q_chan->ic_driver->id_relse)(q);
}

/*
 * Send command to channel driver.
 */
void
ipi_start(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	struct ipi_chan	*ch;

	ch = q->q_chan;
	ipi_setup_start(q, flag, func);


	if (!((q->q_cmd->hdr_opcode == 0x10) &&
	    (q->q_cmd->hdr_opcode == 0x20))) {
		TRACE_4(TR_FAC_IPI, TR_IPI_START,
			"ipi_start:csf %x ref %x pkt|ref %x op|mod|slv|fac %x",
			q->q_csf, q->q_refnum,
			PACK_SS (q->q_cmd->hdr_pktlen, q->q_cmd->hdr_refnum),
			PACK_CCCC (q->q_cmd->hdr_opcode, q->q_cmd->hdr_mods,
				q->q_cmd->hdr_slave, q->q_cmd->hdr_facility));
	}

	if ((q->q_time <= 0) && (q->q_result & IP_INPROGRESS)) {
		DPRINTF(IPI_START, ("ipi_start: #retry = %d, timeout= %d, "
		    "refnum=%x\n", q->q_retry, q->q_time, q->q_refnum));
		IPI_PRINT_CMD(IPI_START, (IPI_CHAN(q->q_csf), q->q_cmd,
		    "ipi_start:starting untimed comm"));
	}
	q->q_chan_func = ch->ic_driver->id_cmd;
	(*q->q_chan_func)(q);
}

static void
ipi_setup_start(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	register int	addr;

	q->q_flag |= (flag & IP_DRIVER_FLAGS);
	q->q_func = func;
	q->q_result = IP_INPROGRESS;

	/*
	 * Set deadline for completion.
	 */
	if (q->q_time > 0) {
		ulong_t secs;
		/*
		 * Clock ticks since boot
		 */
		drv_getparm(LBOLT, &secs);
		secs /= IPI_HZ;
		q->q_time += secs;
	}

	/*
	 * Set IPI layer portion of packet.
	 */
	addr = q->q_csf;
	q->q_cmd->hdr_slave = IPI_SLAVE(addr);
	q->q_cmd->hdr_facility = IPI_FAC(addr);
	assign_refnum(q);		/* assign command reference number */
}

/*
 * Send reset slave command to channel driver.
 */
void
ipi_reset_slave(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	struct ipi_chan	*ch;

	ipi_setup_start(q, flag | IP_NO_RETRY, func);
	ch = q->q_chan;
	TRACE_2(TR_FAC_IPI, TR_IPI_RESET_SLAVE,
		"ipi_reset_slave:csf %x refnum %x", q->q_csf, q->q_refnum);
	q->q_chan_func = ch->ic_driver->id_reset_slave;
	(*q->q_chan_func)(q);
}

/*
 * Send reset channel command to channel driver.
 */
void
ipi_reset_chan(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	struct ipi_chan	*ch;

	ch = q->q_chan;

	/*
	 * If this is just a virtual channel, for addressing bus-attached
	 * controllers (like the ISP-80), don't really reset it and the
	 * other controllers.
	 */
	if (!(ch->ic_flags & IC_VIRT_CHAN)) {
		/*
		 * Tell all drivers that their controller will have to be reset.
		 * This should stop them from issuing new requests until the
		 * controller is reset/initialized.  This routine should
		 * not issue any I/O of it's own, since it would only get in the
		 * way of the channel reset.
		 */
		ipi_recover_chan(IPI_CHAN(q->q_csf), IPR_REINIT);
	}

	ipi_setup_start(q, flag, func);

	TRACE_2(TR_FAC_IPI, TR_IPI_RESET_CHAN,
		"ipi_reset_chan:csf %x refnum %x", q->q_csf, q->q_refnum);
	q->q_chan_func = ch->ic_driver->id_reset_chan;
	(*q->q_chan_func)(q);
}

/*
 * Send NO-OP command to channel driver to test board function.
 */
void
ipi_test_board(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	struct ipi_chan	*ch;

	ch = q->q_chan;
	ipi_setup_start(q, flag, func);
	TRACE_2(TR_FAC_IPI, TR_IPI_TEST_BOARD,
		"ipi_test_board:csf %x refnum %x", q->q_csf, q->q_refnum);
	q->q_chan_func = ch->ic_driver->id_test_board;
	(*q->q_chan_func)(q);
}

/*
 * Get transfer settings.
 *	Returns transfer setting octet in first byte of buffer.
 */
void
ipi_get_xfer_mode(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	struct ipi_chan	*ch;

	ch = q->q_chan;
	ipi_setup_start(q, flag, func);
	TRACE_2(TR_FAC_IPI, TR_IPI_GET_XFER_MODE,
		"ipi_get_xfer_mode:csf %x refnum %x", q->q_csf, q->q_refnum);
	q->q_chan_func = ch->ic_driver->id_get_xfer_mode;
	(*q->q_chan_func)(q);
}

/*
 * Set transfer settings.
 *	Returns transfer setting octet in first byte of buffer.
 */
void
ipi_set_xfer_mode(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)(),		/* interrupt routine */
	int	mode)			/* transfer mode */
{
	struct ipi_chan	*ch;

	ch = q->q_chan;
	ipi_setup_start(q, flag, func);
	TRACE_3(TR_FAC_IPI, TR_IPI_SET_XFER_MODE,
		"ipi_set_xfer_mode:csf %x refnum %x mode %x",
		q->q_csf, q->q_refnum, mode);
	q->q_chan_func = ch->ic_driver->id_set_xfer_mode;
	(*q->q_chan_func)(q, mode);
}

/*
 * Send reset board command to channel driver.
 */
void
ipi_reset_board(
	register struct ipiq *q,	/* request pointer */
	long	flag,			/* flags */
	void 	(*func)())		/* interrupt routine */
{
	struct ipi_chan	*ch;

	ch = q->q_chan;
	ipi_setup_start(q, flag, func);
	TRACE_2(TR_FAC_IPI, TR_IPI_RESET_BOARD,
		"ipi_reset_board:csf %x refnum %x", q->q_csf, q->q_refnum);
	q->q_chan_func = ch->ic_driver->id_reset_board;
	(*q->q_chan_func)(q);
}

/*
 * Indicate that all slaves should be reset.
 * 	Called by a channel driver with multiple channels
 *	after a successful reset of the board.
 *	Purpose is to notify device driver that a slave reset is required.
 */
void
ipi_recover_chan(u_int chan, int code)
{
	register struct ipi_chan *ch;
	register struct ipi_slave *sl;

	if (chan >= ipi_nchan || (ch = ipi_chan[chan]) == NULL) {
		cmn_err(CE_WARN, "ipi: channel %x not configured", chan);
		return;
	}
	for (sl = ch->ic_slave; sl < &ch->ic_slave[IPI_NSLAVE]; sl++) {
		if (sl->ic_recover)
			(*sl->ic_recover)(sl->ic_ctlr, code);
	}
}

/*
 * Handle interrupt from channel driver.
 */
void
ipi_intr(register struct ipiq	*q)
{
	register struct ipi_chan *ch;
	register struct ipiq	*qq;

	ch = q->q_chan;

	/*
	 * See if there are any interrupts queued.  These are
	 * interrupts that couldn't be handled because they occured while
	 * polling for other devices.
	 *
	 * Note that this loop starts at the head of the list each time,
	 * in case the list changes during the driver's interrupt routine.
	 */
	while ((qq = ch->ic_rupt.q_head) != NULL) {
		if ((ch->ic_rupt.q_head = qq->q_next) == NULL)
			ch->ic_rupt.q_tail = NULL;
		if (qq->q_result == IP_ASYNC) {
			(*qq->q_func)(qq);	/* call device driver */
			ipi_free(qq);
		} else {
			(*qq->q_func)(qq);	/* call device driver */
		}
	}

#ifdef TRACE
	if (q->q_resp) {
		TRACE_5(TR_FAC_IPI, TR_IPI_INTR_1,
			"ipi_intr:csf %x ref %x pkt|ref %x o|m|s|f %x ms %x",
			q->q_csf, q->q_refnum,
			PACK_SS (q->q_resp->hdr_pktlen, q->q_resp->hdr_refnum),
			PACK_CCCC (q->q_resp->hdr_opcode, q->q_resp->hdr_mods,
				q->q_resp->hdr_slave, q->q_resp->hdr_facility),
			q->q_resp->hdr_maj_stat);
	} else {
		if (((q->q_cmd->hdr_opcode != 0x10) &&
		    (q->q_cmd->hdr_opcode != 0x20)))
			TRACE_2(TR_FAC_IPI, TR_IPI_INTR_2,
				"ipi_intr:csf %x refnum %x",
				q->q_csf, q->q_refnum);
	}
#endif	/* TRACE */

	/*
	 * If the request is synchronous (using polling, not interrupts),
	 * this probably isn't really an interrupt, but an early presentation
	 * of an error or a simulated completion.  Just queue the request
	 * so ipi_poll will find it.
	 */
	if (q->q_flag & IP_SYNC) {
		q->q_next = NULL;
		ch = q->q_chan;
		if (ch->ic_rupt.q_head == NULL) {
			ch->ic_rupt.q_head = q;
		} else {
			ch->ic_rupt.q_tail->q_next = q;
		}
		ch->ic_rupt.q_tail = q;
	} else {
		if (q->q_result == IP_ASYNC) {
			(*q->q_func)(q);	/* call device driver */
			ipi_free(q);
		} else {
			(*q->q_func)(q);	/* call device driver */
		}
	}
}

/*
 * Reflect error detected by host adaptor layer to driver.
 */
void
ipi_complete(register struct ipiq *q, int err)
{
	if (err)
		q->q_result = err;
	ipi_intr(q);
}

/*
 * Setup request for asynchronous interrupt by channel.  Channel will
 * return the request through ipi_intr or the driver's poll routine.
 * The routine returns non-zero on error.
 * The request should be eventually freed by the channel driver.
 */
int
ipi_async(
	int		chan,	/* system channel number */
	struct ipiq	*q)	/* request containing asynchronous response */
{
	struct ipi_chan	*ch;
	struct ipi_slave *sl;
	u_int		slave;

	if (chan >= ipi_nchan || (ch = ipi_chan[chan]) == NULL) {
		cmn_err(CE_WARN,
		    "ipi_async: IPI channel %x not configured", chan);
		return (-1);
	}
	q->q_chan = ch;		/* setup channel pointer so ipi_free works */
	q->q_result = IP_ASYNC;
	q->q_csf = IPI_MAKE_ADDR(chan, slave = q->q_resp->hdr_slave,
	    q->q_resp->hdr_facility);
	if (slave < IPI_NSLAVE) {
		sl = &ch->ic_slave[slave];
		q->q_ctlr = sl->ic_ctlr;
		q->q_func = sl->ic_async;
	} else {
		cmn_err(CE_WARN,
		    "ipi_async: ipi %x slave number out of range", q->q_csf);
		return (-1);
	}
	return (0);
}

/*
 * Wait synchronously for a completion interrupt from a command.
 *	Interrupts for the same unit or controller are passed back to the
 *	driver.  All other interrupts received are held on a queue.
 * 	Always called from the process level with IPI interrupts masked.
 *
 *	Returns non-zero when the request completes.
 * 	Returns zero if the timeout elapses first.
 */
int
ipi_poll(
	struct ipiq	*qq,		/* the request being polled */
	long		time_out)	/* approx. time limit in microseconds */
{
	register struct ipi_chan *ch;
	register struct ipiq	*q;
	register struct ipiq	*pq;
	register int	slave, fac, addr;
	register struct ipi3header *ip;

	ch = qq->q_chan;
	ip = qq->q_cmd;
	fac = IPI_MAKE_ADDR(0, ip->hdr_slave, ip->hdr_facility);
	slave = IPI_MAKE_ADDR(0, ip->hdr_slave, IPI_NO_ADDR);

	/*
	 * First see if the interrupt or any others for the controller or
	 * the same device was queued during an earlier poll or by an
	 * error during ipi_start.
	 */
	pq = NULL;
	for (q = ch->ic_rupt.q_head; q != NULL; pq = q, q = q->q_next) {
		ip = q->q_cmd;
		addr = IPI_MAKE_ADDR(0, ip->hdr_slave, ip->hdr_facility);
		if (addr == slave || addr == fac) {
			if (pq != NULL)
				pq->q_next = q->q_next;
			else
				ch->ic_rupt.q_head = q->q_next;
			if (ch->ic_rupt.q_tail == q)
				ch->ic_rupt.q_tail = q;
			if (q->q_result == IP_ASYNC) {
				(*q->q_func)(q);	/* call device driver */
				ipi_free(q);
			} else {
				(*q->q_func)(q);	/* call device driver */
			}
			if (qq == q) {
				return (1);
			}
		}
	}

	time_out /= 0x1000; 	/* approx. time per loop */
	time_out++;
	while (time_out-- >= 0) {
		/*
		 * Call the channel driver's poll routine.
		 */
		if ((q = (ch->ic_driver->id_poll)(qq)) != NULL) {
#ifdef TRACE
	if (q->q_resp) {
		TRACE_5(TR_FAC_IPI, TR_IPI_POLL_1,
			"ipi_poll:csf %x ref %x pkt|ref %x o|m|s|f %x ms %x",
			q->q_csf, q->q_refnum,
			PACK_SS (q->q_resp->hdr_pktlen, q->q_resp->hdr_refnum),
			PACK_CCCC (q->q_resp->hdr_opcode, q->q_resp->hdr_mods,
				q->q_resp->hdr_slave, q->q_resp->hdr_facility),
			q->q_resp->hdr_maj_stat);
	} else {
		if (((q->q_cmd->hdr_opcode != 0x10) &&
		    (q->q_cmd->hdr_opcode != 0x20)))
			TRACE_2(TR_FAC_IPI, TR_IPI_POLL_2,
				"ipi_poll:csf %x refnum %x",
				q->q_csf, q->q_refnum);
	}
#endif	/* TRACE */
			ip = q->q_cmd;
			addr = IPI_MAKE_ADDR(0, ip->hdr_slave,
			    ip->hdr_facility);
			if (addr == slave || addr == fac) {
				if (q->q_result == IP_ASYNC) {
					/* call device driver */
					(*q->q_func)(q);
					ipi_free(q);
				} else {
					/* call device driver */
					(*q->q_func)(q);
				}
				if (qq == q)
					return (1);
			} else {
				/*
				 * The interrupt is not for the desired request,
				 * so just queue it on the channel.
				 */
				q->q_next = NULL;
				if (ch->ic_rupt.q_head)
					ch->ic_rupt.q_tail->q_next = q;
				else
					ch->ic_rupt.q_tail =
						ch->ic_rupt.q_head = q;
			}
		}
		drv_usecwait(0x1000);
	}
	return (0);
}


/*
 * Register channel driver.
 *
 * Called during initialization to set up the IPI layer to call channel driver
 * whenever requests come in for the channel.
 */
int
ipi_channel(
	u_int	chan,			/* system channel number */
	u_int	slave,			/* slave number (IPI_NO_ADDR for all) */
	struct ipi_driver *dp,		/* driver routines */
	int	arg,			/* argument to pass driver routines */
	int	intpri)			/* interrupt priority */
{
	struct ipi_chan **new_chan;
	struct ipi_chan	*ch;
	int	i;
	int 	j;

	ipi_init();
	/*
	 * If not enough channel pointers have been allocated, allocate them.
	 */
	if (ipi_nchan <= chan) {
		i = chan + CHANSET - ipi_nchan % CHANSET;
		new_chan = (struct ipi_chan **)
		    kmem_zalloc(sizeof (struct ipi_chan *) * i, KM_SLEEP);
		/*
		 * copy existing channel pointers.
		 */
		for (j = 0; j < ipi_nchan; j++)
			new_chan[j] = ipi_chan[j];
		/*
		 * free old pointers
		 */
		kmem_free((caddr_t)ipi_chan,
			(u_int)ipi_nchan * sizeof (struct ipi_chan *));
		ipi_chan = new_chan;
		ipi_nchan = i;
	}

	/*
	 * Return error if slave is already defined.
	 */
	if ((ch = ipi_chan[chan]) != NULL &&
	    (slave == IPI_NO_ADDR || ch->ic_slave[slave].ic_arg != 0 ||
	    ch->ic_driver != dp))
	{
		cmn_err(CE_WARN, "ipi_channel:  channel %d already defined",
		    chan);
		return (-1);
	}

	/*
	 * setup new channel.
	 */
	if (ch == NULL) {
		ipi_chan[chan] = ch =
			/* NNN check flag: KM_SLEEP */
			(struct ipi_chan *)kmem_zalloc(sizeof (struct ipi_chan),
			    KM_SLEEP);
		if (ch == NULL) {
			cmn_err(CE_WARN, "ipi_channel:  no memory to alloc "
			    "channel %d", chan);
			return (-1);
		}
		ch->ic_chan = chan;		/* system channel number */
		ch->ic_driver = dp;
		if (slave != IPI_NO_ADDR)
			ch->ic_flags |= IC_VIRT_CHAN;
	}

	/*
	 * Setup specified slave or all slaves on the channel.
	 */
	for (i = 0; i < IPI_NSLAVE; i++) {
		if (slave == IPI_NO_ADDR || slave == i) {
			ch->ic_slave[i].ic_arg = arg;
			ch->ic_slave[i].ic_intpri = intpri;
		}
	}

	return (0);
}

#if 0
/*
 * Free channel.
 *
 * This is used to undo the declaration of a channel after its configuration
 * routines (probe/slave/attach) have failed.
 */
int
ipi_free_chan(int chan)
{
	register struct ipi_chan *ch;

	if (chan >= ipi_nchan || (ch = ipi_chan[chan]) == NULL) {
		cmn_err(CE_WARN, "ipi_free_chan: channel %d not allocated",
		    chan);
		return (0);
	}
	cmn_err(CE_NOTE, "ipi channel %x deleted", chan);

	kmem_free((caddr_t)ch, sizeof (struct ipi_chan));
	ipi_chan[chan] = NULL;
	return (0);
}
#endif

/*
 * Parse response.
 *
 * Call functions in table for each parameter matched.
 * Align parameters apropriately.
 */
void
ipi_parse_resp(
	struct ipiq	*q,
	struct ipi_resp_table	*table,
	caddr_t		arg)		/* argument for parsing functions */
{
	register struct ipi_resp_table	*rtp;	/* response table pointer */
	register struct ipi3resp *rp;
	u_char		buf[RESP_BUF_LEN];
	register u_char	*cp;
	int		id;		/* parameter id */
	int		plen;		/* parameter length */
	int		rlen;		/* response length */

	rp = q->q_resp;
	rlen = rp->hdr_pktlen + sizeof (rp->hdr_pktlen)
		- sizeof (struct ipi3resp);
	cp = (u_char *)rp + sizeof (struct ipi3resp);

	for (; rlen > 0; cp += plen) {
		if ((plen = *cp + 1) > rlen) {
			break;
		}
		rlen -= plen;

		if (plen <= 1)
			continue;
		/*
		 * Find parameter ID in the table.
		 * Stop when reaching zero or matching parameter.
		 */
		id = cp[1];
		for (rtp = table; rtp->rt_parm_id != 0 &&
		    rtp->rt_parm_id != id; rtp++)
			;
		if (rtp->rt_func == NULL)
			continue;
		/*
		 * Check alignment if the parameter contains more than
		 * just the length and parameter ID.
		 */
		if (plen > 2 && (((int)cp + 2) % sizeof (long)) != 0) {
			if (plen - 2 > sizeof (buf)) {
				cmn_err(CE_PANIC,
				    "ipi_parse_resp: buffer too short");
			}
			bcopy((caddr_t)cp+2, (caddr_t)buf, (u_int)plen-2);
			(*rtp->rt_func)(q, id, buf, plen-2, arg);
		} else {
			(*rtp->rt_func)(q, id, cp+2, plen-2, arg);
		}
	}
}

/*
 * Print IPI parameters from response or command packet for debugging.
 */
static void
ipi_print_parms(
	u_char	*bp,	/* start of packet (for length and offset of parms) */
	u_char	*cp)	/* pointer to start of paramters */
{
	int	len;	/* length remaining in packet */
	int	plen;	/* length of parameter */
	int	col;	/* column number */

	/*
	 * Length is in first short, and doesn't include the 2 bytes for the
	 * length itself.  Subtract out the header length.
	 */
	len = ((struct ipi3header *)bp)->hdr_pktlen + sizeof (u_short) -
	    (cp-bp);
	/* DEBUG */
	if (len > 90) {
		cmn_err(CE_CONT, "\n len = %d  trunc to 90", len);
		len = 90;
	}

	/*
	 * print header for parameters
	 */
	if (len > 0)
		cmn_err(CE_CONT,
		    "\n  addr  len ID  1  2  3  4  5  6  7  8  9  "
		    "a  b  c  d  e  f 10\n");

	while (len > 0) {
		plen = *cp + 1;		/* plen includes length byte */
		if (plen > len) {
			cmn_err(CE_CONT, "Parameter length error:\n");
			plen = len;
		}
		len -= plen;
		cmn_err(CE_CONT, "  %4x : ", cp - bp);
		col = -2;		/* column number for length */
		while (plen-- > 0) {
			if (col++ >= 0x10) {
				cmn_err(CE_CONT, "\n  %4x :       ", cp - bp);
				col = 1;
			}
			cmn_err(CE_CONT, "%2x ", *cp++);
		}
		cmn_err(CE_CONT, "\n");
	}
	cmn_err(CE_CONT, "\n");
}

/*
 * Print command packet for debugging and errors.
 */
int
ipi_print_cmd(u_int chan, struct ipi3header *ip, char *message)
{
	if (ip == NULL) {
		cmn_err(CE_CONT, "%s: channel %x, null command\n", message,
		    chan);
		return;
	}
	cmn_err(CE_CONT, "%s: channel %x  slave %x  facility %x\n", message,
	    chan, ip->hdr_slave, ip->hdr_facility);
	cmn_err(CE_CONT, "IPI command:\n  len %x  refnum %x   opcode %2x  mod "
	    "%2x\n", ip->hdr_pktlen, ip->hdr_refnum, ip->hdr_opcode,
	    ip->hdr_mods);
	ipi_print_parms((u_char *)ip,
	    (u_char *)ip + sizeof (struct ipi3header));
}


/*
 * Print response for debugging and errors.
 */
int
ipi_print_resp(u_int chan, struct ipi3resp *rp, char *message)
{
	if (rp == NULL) {
		cmn_err(CE_CONT, "%s: channel %x, null response\n", message,
		    chan);
		return;
	}
	cmn_err(CE_CONT, "%s: channel %x  slave %x  facility %x\n", message,
	    chan, rp->hdr_slave, rp->hdr_facility);
	cmn_err(CE_CONT, "IPI Response:\n  len %x  refnum %x   opcode %2x  mod "
	    "%2x  stat %4x\n",
	    rp->hdr_pktlen, rp->hdr_refnum, rp->hdr_opcode, rp->hdr_mods,
	    rp->hdr_maj_stat);

	ipi_print_parms((u_char *)rp, (u_char *)rp + sizeof (struct ipi3resp));
}


/*
 * Find the next available command reference number and assign it to
 * this command.  Returns -1 if no free spot found.
 */
void
assign_refnum(struct ipiq *q)
{
	register int	i;
	struct ipiq	**lp;

	if (q->q_refnum != 0) {
		cmn_err(CE_WARN,
		    "ipi: assign_refnum:  q %x already has refnum %d",
		    q, q->q_refnum);
	}

	/*
	 * Find unused reference number.
	 */
	i = ipi_refnum;
	/* CSTYLED */
	for (lp = &ipi_ipiq_lookup[i]; *lp != NULL;) {
		++lp;
		if (++i >= ipi_lookup_len) {
			i = 1;
			lp = &ipi_ipiq_lookup[1];
		}
	}

	*lp = q;
	q->q_refnum = i;
	q->q_cmd->hdr_refnum = i;

	DPRINTF(IPI_REFNUM, ("assign: REFNUM AAA 0x%x 0x%x "
	    "q 0x%x q->q_cmd 0x%x \n",
	    q->q_refnum, q->q_cmd->hdr_refnum, q, q->q_cmd));

	/*
	 * setup next search start value.
	 */
	ipi_refnum = i + 1;		/* where to start next */
	if (ipi_refnum >= ipi_lookup_len)
		ipi_refnum = 1;
}

/*
 * Remove command reference number without freeing request.
 */
void
free_refnum(register struct ipiq *q)
{
	register int	refnum;
	register struct ipiq	**lp;

	DPRINTF(IPI_REFNUM, ("FREE: REFNUM AAA 0x%x q 0x%x \n", q->q_refnum,
	    q));

	if ((refnum = q->q_refnum) != 0) {
		lp = &ipi_ipiq_lookup[refnum];
		if (*lp != q) {
			cmn_err(CE_WARN, "free_refnum: q %x refnum %x lookup "
				"%x", q, refnum, *lp);
			cmn_err(CE_PANIC,
			    "free_refnum: freeing wrong reference number");
		} else {
			*lp = NULL;
		}
	}
}

/*
 * Lookup ipiq from command reference number.
 */
struct ipiq *
ipi_lookup(u_short refnum)
{
	register struct ipiq	*q;
	int	rval;		/* for ddi_dma_sync */

	if ((int)refnum >= ipi_lookup_len) {
		cmn_err(CE_WARN, "ipi_lookup: refnum (0x%x) > ipi_lookup_len "
		    "(0x%x)", refnum, ipi_lookup_len);
		return (NULL);
	}
	q = ipi_ipiq_lookup[refnum];
	if (!q) {
		cmn_err(CE_WARN, "ipi_ipiq_lookup returns null for refnum "
		    "0x%x", refnum);
	}
	if (q != NULL && q->q_refnum != refnum) {
		cmn_err(CE_WARN, "ipi_lookup: found wrong command for refnum");
		cmn_err(CE_WARN, "ipi_lookup: looking for %x, found %x q %x",
		    refnum, q->q_refnum, q);
		q = NULL;
	}
	return (q);
}

/*
 * Lookup ipiq from command I/O address.
 */
struct ipiq *
ipi_lookup_cmdaddr(caddr_t io_addr)
{
	register struct ipiq	*q;
	register struct ipiq_chunk *qcp;

	for (qcp = ipiq_chunk_list.qc_next; qcp != &ipiq_chunk_list;
	    qcp = qcp->qc_next) {
		for (q = qcp->qc_ipiqs; q < qcp->qc_end; q++)
			if (q->q_cmd_ioaddr == io_addr)
				return (q);
	}
	return (NULL);
}

/*
 * Set timeout value for channel (in seconds).
 *	returns old timeout value, or -1 if error.
 *
 *	The timeout is for all facilities on a slave.
 */
int
ipi_timeout(
	int	csf,		/* channel/slave/facility address */
	int	new_time)
{
	int	i;
	int	old_time;
	struct ipi_chan	*ch;

	if ((i = IPI_CHAN(csf)) >= ipi_nchan || (ch = ipi_chan[i]) == NULL)
		return (-1);
	if ((i = IPI_SLAVE(csf)) >= IPI_NSLAVE)
		return (-1);
	if (new_time < 0)
		return (-1);
	old_time = ch->ic_slave[i].ic_time;
	ch->ic_slave[i].ic_time = new_time;
	return (old_time);
}

#if 0
#define	IPI_DEBUG 1
#endif
#ifdef IPI_DEBUG
static int	ipi_debugaud = 0;
static ulong_t	ipi_lastactive = 0;
static int	ipi_qcount = 0;
extern struct ipiq_free_list	is_free_list[];
#endif

/*
 * Check for hung requests.
 */
static void
ipi_watch(void)
{
	register struct ipiq_chunk *qcp;
	register struct ipiq	*q;
	int	s;
#ifdef IPI_DEBUG
	int	active = 0;
	int	c;
#endif
	ulong_t time_since_boot;

	drv_getparm(LBOLT, &time_since_boot);
	time_since_boot /= IPI_HZ;

	mutex_enter(&ipi_lock);
	for (qcp = ipiq_chunk_list.qc_next; qcp != &ipiq_chunk_list;
	    qcp = qcp->qc_next) {
		for (q = qcp->qc_ipiqs; q < qcp->qc_end; q++) {
			if (q->q_time <= 0 || q->q_result != IP_INPROGRESS)
				continue;

			/*
			 * Wierd case of a q_time (ipi_default_timeout)
			 * and IP_INPROGRESS, ipi_lock must have been
			 * dropped prior to actually starting the
			 * command.
			 */
			if (q->q_refnum == 0 || q->q_func == 0) {
				continue;
			}
#ifdef IPI_DEBUG
			active++; /* some request is active */
#endif
			if (q->q_time < time_since_boot) {
				/* It looks late.  mask and check again. */

				if (q->q_time >= 0 &&
				    q->q_time < time_since_boot &&
				    q->q_result == IP_INPROGRESS) {
					cmn_err(CE_CONT,
					    "IPI 0x%x: missing intr "
					    "refnum %x qt %x tb %x qr %x\n",
					    q->q_csf, q->q_refnum, q->q_time,
					    time_since_boot, q->q_result);
					q->q_result = IP_MISSING;
					q->q_time = ipi_retry_timeout;
					(*q->q_func)(q);
					DPRINTF(IPI_WATCH, ("ipi_watch: "
					    "#retry = %d, timeout= %d, "
					    "refnum=%x\n", q->q_retry,
					    q->q_time, q->q_refnum));
					IPI_PRINT_CMD(IPI_WATCH,
					    (IPI_CHAN(q->q_csf),
					    q->q_cmd,
					    "ipi_watch:missing rupt11"));

				}
			}
		}
	}
#ifdef IPI_DEBUG
	if (active == 0) {
		if (ipi_debugaud && (time_since_boot - ipi_lastactive) > 10) {
			/*
			 * nothing for a while, count freelist entries and
			 * compare.  This algorithm is only valid to be used
			 * manually by enabling ipi_debugaud and controlling
			 * system activity.
			 */
			c = ipiq_audit(is_free_list);
			if (ipi_qcount == 0) {	/* first time */
				ipi_qcount = c;
			} else {
				if (c != ipi_count)
					cmn_err(CE_WARN, "ipi_watch: "
					    "is_free_list changed size! was %d,"
					    " now %d", ipi_qcount, c);
				else
					cmn_err(CE_WARN, "ipi_watch: "
					    "is_free_list size still %d", c);
			}
			/* don't check again for a while */
			ipi_lastactive = time_since_boot;
		}
	} else {
		ipi_lastactive = time_since_boot;
	}
#endif
	mutex_exit(&ipi_lock);
	timeout(ipi_watch, (caddr_t)0, ipi_watch_time * IPI_HZ);
}

/*
 * Retry.  Use original IPIQ to re-issue command.
 * 	Change the command reference number to make it possible to detect
 *	problems associated with the original request coming back.
 */
void
ipi_retry(register struct ipiq *q)	/* request which had failed */
{
	if (q->q_retry++ >= (u_char)ipi_retry_limit) {
		ipi_complete(q, IP_RETRY_FAILED);
	} else {
		/*
		 * Re-assign command reference number.
		 * XXX - channel driver should be notified of refnum change.
		 */
		free_refnum(q);
		q->q_refnum = 0;
		ipi_setup_start(q, q->q_flag, q->q_func);

		DPRINTF(IPI_RETRY, ("ipi_retry: #retry = %d, timeout= %d\n",
		    q->q_retry, q->q_time));
		IPI_PRINT_CMD(IPI_RETRY, (IPI_CHAN(q->q_csf), q->q_cmd,
		    "ipi_retry:missing rupt10"));

		TRACE_4(TR_FAC_IPI, TR_IPI_RETRY,
			"ipi_retry:csf %x ref %x pkt|ref %x op|mod|slv|fac %x",
			q->q_csf, q->q_refnum,
			PACK_SS (q->q_cmd->hdr_pktlen, q->q_cmd->hdr_refnum),
			PACK_CCCC (q->q_cmd->hdr_opcode, q->q_cmd->hdr_mods,
				q->q_cmd->hdr_slave, q->q_cmd->hdr_facility));
		(*q->q_chan_func)(q);
	}
}


/*
 * Ask device driver to retry all requests for a particular controller.
 * The request passed as an argument is not affected.
 * If slave is passed as IPI_NO_ADDR, all slaves on the channel are affected.
 *
 * This is necessary during controller or channel resets.
 */
void
ipi_retry_slave(struct ipiq *qq, int slave)
{
	register struct ipi_chan	*ch;
	register struct ipiq_chunk	*qcp;
	register struct ipiq		*q;

	ch = qq->q_chan;

	for (qcp = ipiq_chunk_list.qc_next; qcp != &ipiq_chunk_list;
	    qcp = qcp->qc_next) {
		for (q = qcp->qc_ipiqs; q < qcp->qc_end; q++) {
			if (q->q_chan == ch && q != qq &&
			    (slave == IPI_NO_ADDR ||
			    IPI_SLAVE(q->q_csf) == slave) &&
			    (q->q_result == IP_INPROGRESS ||
			    q->q_result == IP_MISSING)) {
				if (q->q_flag & IP_NO_RETRY) {
					DPRINTF(IPI_RETRY,
					    ("ipi_retry_slave: #retry = "
					    "%d, timeout= %d\n",
					    q->q_retry, q->q_time));
					IPI_PRINT_CMD(IPI_RETRY,
					    (IPI_CHAN(q->q_csf),
					    q->q_cmd, "ipi_retry_slave:missing "
					    "err = IP_NO_RETRY"));
					ipi_complete(q, IP_RETRY_FAILED);
				} else {
					DPRINTF(IPI_RETRY,
					    ("ipi_retry_slave: #retry = "
					    "%d, timeout= %d\n",
					    q->q_retry, q->q_time));
					IPI_PRINT_CMD(IPI_RETRY,
					    (IPI_CHAN(q->q_csf),
					    q->q_cmd,
					    "ipi_retry_slave:err = IP_RETRY"));
					ipi_complete(q, IP_RETRY);
				}
			}
		}
	}
}

/*
 * Allocate resources for future requests.
 *	Called during controller initialization by device driver.
 */
int
ipi_alloc(
	int	csf,		/* IPI address of controller */
	int	count,		/* upper bound on number of structs needed */
	int	size,		/* packet size required */
	int	flag)		/* IPI_MUST_ALLOC/IPI_MAY_ALLOC */
{
	register struct ipi_chan *ch;
	register struct ipi_slave *sl;
	register u_int		chan;
	register u_int		slave;

	chan = IPI_CHAN(csf);
	slave = IPI_SLAVE(csf);
	if (chan >= ipi_nchan || slave >= IPI_NSLAVE ||
	    (ch = ipi_chan[chan]) == NULL ||
	    ((sl = &ch->ic_slave[slave])->ic_arg) == 0)
	{
		cmn_err(CE_WARN, "ipi_alloc: invalid IPI address %x", csf);
		return (0);
	}
	return (*ch->ic_driver->id_alloc)(sl->ic_arg, slave, count, size, flag);
}


/*
 * Common Queue free list management for IPI channels.
 */
struct ipiq *
ipiq_get(
	struct ipiq_free_list *free_list,
	int	size,		/* length of command packet desired. */
	int	(*callback)())	/* routine to call when ipiq available */
{
	struct ipiq_free_list	*flp;
	struct ipiq		*q;

	/*
	 * Find non-empty list that's big enough.  Use callback or sleep
	 * if no requests are found.
	 */
	for (;;)  {
		for (flp = free_list; flp->fl_size > 0; flp++)
			if (size <= flp->fl_size && flp->fl_list.q_head)
				break;
		if (flp->fl_size > 0)
			break;
		ipiq_stats.i_runout++;
		if (callback == IPI_SLEEP) {
			ipiq_wait();
		} else if (callback == IPI_NULL) {
			return (NULL);
		} else {
			ipiq_callback(callback);
			return (NULL);
		}
	}

	q = flp->fl_list.q_head;
	flp->fl_list.q_head = q->q_next;

	/*
	 * Clean up the IPIQ for debugging -- delete some later for performance.
	 */
	q->q_func = NULL;
	q->q_dev = NULL;
	q->q_ctlr = NULL;
	q->q_buf = NULL;
	/* NNN */
	q->q_dma_info = NULL;
	q->q_dhandle = NULL;
	q->q_refnum = 0;

	q->q_flag = 0;
	q->q_next = NULL;
	q->q_chan = NULL;
	q->q_result = IP_INPROGRESS;
	q->q_resp = NULL;
	q->q_respq = NULL;
	q->q_time = ipi_default_timeout;
	q->q_retry = 0;
	q->q_cmd = (struct ipi3header *)q->q_cmd_pkt;
	q->q_cmd->hdr_pktlen = 0;
	q->q_cmd->hdr_opcode = 0;
	q->q_cmd->hdr_mods = 0;
	q->q_cmd->hdr_slave = 0;
	q->q_cmd->hdr_facility = 0;
	return (q);
}


/*
 * Free request
 */
void
ipiq_free(struct ipiq_free_list *flp, register struct ipiq *q)
{
	int	size;

	/*
	 * Find the right list.  There should be an exact match.
	 */
	size = q->q_cmd_len;
	for (; flp->fl_size < size; flp++)
		;
	ASSERT(flp->fl_size == size);

	q->q_time = 0;
	q->q_next = NULL;
	q->q_result = IP_FREE;

	/*
	 * If panicking, put free queue back on front of list so dump
	 * doesn't use all of them.  Otherwise, put queue on end of list
	 * to preserve evidence in case of crash.
	 */
	if (panicstr) {
		q->q_next = flp->fl_list.q_head;
		if (flp->fl_list.q_head == NULL)
			flp->fl_list.q_tail = q;
		flp->fl_list.q_head = q;
	} else {
		if (flp->fl_list.q_head == NULL) {
			flp->fl_list.q_head = q;
			flp->fl_list.q_tail = q;
		} else {
			flp->fl_list.q_tail->q_next = q;
			flp->fl_list.q_tail = q;
		}
	}
	if (ipiq_free_wait > 0) {
		ipiq_free_wait = 0;
		cv_broadcast(&ipiq_fwcv);
	}
	if (ipiq_callback_len)
		(void) ipiq_call();
}


/*
 * Add a number of ipiqs to the given free list.
 * The ipiqs in the chunk have been linked to each other front to back.
 */
void
ipiq_free_chunk(
	struct ipiq_free_list	*flp,		/* free list */
	register struct ipiq_chunk *qcp)	/* pointer to "chunk" */
{
	struct ipiq	*q;

	q = qcp->qc_end  - 1;		/* point to last q in chunk */
	q->q_next = NULL;
	if (flp->fl_list.q_head == NULL) {
		flp->fl_list.q_head = qcp->qc_ipiqs;
	} else {
		flp->fl_list.q_tail->q_next = qcp->qc_ipiqs;
	}
	flp->fl_list.q_tail = q;

	/*
	 * link on to system-wide list of all IPIQs.
	 */
	qcp->qc_next = ipiq_chunk_list.qc_next;
	ipiq_chunk_list.qc_next = qcp;
}

/*
 * Wait for there to be more free queue elements.
 */
int
ipiq_wait(void)
{
	ipiq_free_wait++;
	cv_wait(&ipiq_fwcv, &ipi_lock);
}

/*
 * Schedule callback when ipiq is available.
 */

static void
ipiq_callback(int (*fp)())
{
	struct ipi_callback	*p;

	p = ipiq_cb_out;
	while (p != ipiq_cb_in) {
		if (p->ic_fcn == fp) {
			return;
		}
		if (++p >= &ipiq_callback_list[IPIQ_CBQ_LEN])
			p = ipiq_callback_list;
	}
	if (++ipiq_callback_len > ipiq_stats.i_max_qlen)
		ipiq_stats.i_max_qlen++;
	p = ipiq_cb_in;
	p->ic_fcn = fp;
	if (++p >= &ipiq_callback_list[IPIQ_CBQ_LEN])
		p = ipiq_callback_list;
	ipiq_cb_in = p;
	ASSERT(ipiq_cb_in != ipiq_cb_out);
}

/*
 * Call all callback routines currently in the list.
 *	New callbacks can be added by the ones called, but we won't call them.
 */
static int
ipiq_call(void)
{
	struct ipi_callback	*p;
	struct ipi_callback	*end;
	int	(*fp)();

	p = ipiq_cb_out;
	end = ipiq_cb_in;
	while (ipiq_callback_len > 0)  {
		if (++p >= &ipiq_callback_list[IPIQ_CBQ_LEN])
			p = ipiq_callback_list;
		if (p == end)
			break;
		ipiq_cb_out = p;
		ipiq_callback_len--;
		fp = p->ic_fcn;
		p->ic_fcn = NULL;
		(void) (*fp)((caddr_t) 0);
	}
}


/*
 * freelist audit routine.
 */

int
ipiq_audit(struct ipiq_free_list *free_list)
{
	struct ipiq_free_list	*flp;
	struct ipiq		*q;
	int	sum = 0;

	/* count the number of qs on all the freelists. */

	for (flp = free_list; flp->fl_size > 0; flp++) {
		for (q = flp->fl_list.q_head; q != NULL; q = q->q_next)
			sum++;
	}

	return (sum);
}
