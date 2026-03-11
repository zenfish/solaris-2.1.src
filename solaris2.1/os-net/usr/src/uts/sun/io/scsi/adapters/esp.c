/*
 * Copyright (c) 1988-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)esp.c 1.56	92/10/15 SMI"

/*
 * esp - Emulex SCSI Processor host adapter driver with FAS support
 * Added tagged queuing and some optimizations
 */

/* #undef DEBUG */
/* #define	ESP_NO_WATCHDOG */
/* #define	ESP_PERF */
/* #define	TRACE */

static int esp_allow_tq = 0; /* if disabled, only on FAS */

/*
 * XXX this is still needed but should eventually go away
 */
#define	PUT_ON_HOLD

#include <sys/scsi/scsi.h>
#include <sys/scsi/adapters/espvar.h>
#include <sys/var.h>
#include <sys/proc.h>
#include  <sys/thread.h>
#include <sys/kstat.h>

#ifdef TRACE
#include <sys/vtrace.h>
#endif /* TRACE */

#ifdef	ESPDEBUG
static int espdebug = 0;
static int esp_debug_enter = 0;
void debug_enter(char *msg);
#endif	/* ESPDEBUG */


/*
 * External references
 */
extern u_char	scsi_cdb_size[];
char *strcat(char *s1, char *s2);

/*
 * We don't use these portions of the dma cookie, so we utilize the
 * storage for our own needs. Since a call to ddi_dma_htoc or ddi_dma_movwin
 * wipes a cookie, these values must be (re)initialized after such a call.
 */
#define	Handle		cmd_dmahandle
#define	Cookie		cmd_dmacookie
#define	cmd_dmawinsize	Cookie.dmac_notused
#define	cmd_curaddr	Cookie.dmac_type

/*
 * Local static data
 */
static u_char espconf = 0;
static u_char espconf2 = ESP_CONF2_SCSI2;
static u_char espconf3 = 0;
static struct esp *esp_softc = (struct esp *) 0;
static struct esp *esp_tail;
static int esp_watchdog_running = 0;
static long esp_watchdog_tick;


static char *esp_stat_bits = ESP_STAT_BITS;
static char *esp_int_bits = ESP_INT_BITS;
static char *dmaga_bits = DMAGA_BITS;
static char *msginperr = "SCSI bus MESSAGE IN phase parity error\n";
static char *prop_cfreq = "clock-frequency";
static int cfreq = TWENTYFIVE_MEG;

#define	KIOIP	KSTAT_INTR_PTR(esp->e_istats)

#ifdef ESP_TEST_RQSENSE
int esp_test_rqsense;
#endif /* ESP_TEST_RQSENSE */

#ifdef	ESP_TEST_PARITY
static int esp_ptest_emsgin;
static int esp_ptest_msgin;
static int esp_ptest_msg = -1;
static int esp_ptest_status;
static int esp_ptest_data_in;
#endif	/* ESP_TEST_PARITY */

#ifdef ESP_TEST_ABORT
static int esp_atest;
static int esp_atest_disc;
static int esp_atest_reconn;
#endif /* ESP_TEST_ABORT */

#ifdef ESP_TEST_RESET
static int esp_rtest;
static int esp_rtest_disc;
static int esp_rtest_not_active;
#endif /* ESP_TEST_RESET */

#ifdef ESP_TEST_TIMEOUT
static int esp_ttest;
static int esp_stest;
static int esp_ttest_slow_reconnect;
#endif /* ESP_TEST_TIMEOUT */

#ifdef ESP_TEST_BUS_RESET
static int esp_btest;
static int esp_btest_disc;
#endif /* ESP_TEST_BUS_RESET */

#ifdef ESP_TEST_TIMEOUT
static int esp_ttest;
static int esp_force_timeout;
#endif /* ESP_TEST_TIMEOUT */


/*
 * function prototypes
 */
static int esp_start(struct scsi_cmd *sp);
static int esp_abort(struct scsi_address *ap, struct scsi_pkt *pkt);
static int esp_reset(struct scsi_address *ap, int level);
static int esp_commoncap(struct scsi_address *ap, char *cap, int val,
    int tgtonly, int doset);
static int esp_getcap(struct scsi_address *ap, char *cap, int whom);
static int esp_setcap(struct scsi_address *ap, char *cap, int value, int whom);
static int esp_ustart(struct esp *esp, short start_slot, short flag);
static int esp_startcmd(struct esp *esp, struct scsi_cmd *sp);
#ifdef LINKED_CMDS
static int esp_link_start(struct esp *esp);
#endif
static int esp_finish(struct esp *esp);
static int esp_dopoll(struct esp *esp, int timeout);
static u_int esp_poll(caddr_t arg);
static void espsvc(struct esp *esp);
static int esp_phasemanage(struct esp *esp);
static int esp_handle_unknown(struct esp *esp);
static int esp_handle_cmd_start(struct esp *esp);
static int esp_handle_cmd_done(struct esp *esp);
static int esp_handle_msg_out(struct esp *esp);
static int esp_handle_msg_out_done(struct esp *esp);
static int esp_handle_clearing(struct esp *esp);
static int esp_handle_data(struct esp *esp);
static int esp_handle_data_done(struct esp *esp);
static int esp_handle_c_cmplt(struct esp *esp);
static int esp_handle_msg_in(struct esp *esp);
static int esp_handle_more_msgin(struct esp *esp);
static int esp_handle_msg_in_done(struct esp *esp);
static int esp_onebyte_msg(struct esp *esp);
static int esp_twobyte_msg(struct esp *esp);
static int esp_multibyte_msg(struct esp *esp);
static int esp_finish_select(struct esp *esp);
static int esp_reconnect(struct esp *esp);
static int esp_istart(struct esp *esp);
static void esp_runpoll(struct esp *esp, short slot, struct scsi_cmd *sp);
static int esp_reset_bus(struct esp *esp);
static int esp_reset_recovery(struct esp *esp);
static int esp_handle_selection(struct esp *esp);
static void esp_init_cmd(struct scsi_cmd *sp);
static void esp_makeproxy_cmd(struct scsi_cmd *sp,
    struct scsi_address *ap, int nmsg, ...);
static void esp_chip_disconnect(struct esp *esp);
static void esp_make_sdtr(struct esp *esp, int msgout_offset,
    int period, int offset);
static void esp_watch(caddr_t arg);
static void esp_watchsubr(struct esp *esp);
static void esp_cmd_timeout(struct esp *esp, struct scsi_cmd *sp, int slot);
static int esp_abort_curcmd(struct esp *esp);
static int esp_abort_cmd(struct esp *esp, struct scsi_cmd *sp, int slot);
static int esp_abort_allcmds(struct esp *esp);
static void esp_internal_reset(struct esp *esp, int reset_action);
static void esp_sync_backoff(struct esp *esp, struct scsi_cmd *sp, int slot);
static void esp_hw_reset(struct esp *esp, int action);
static void esplog(struct esp *esp, int level, const char *fmt, ...);
static void eprintf(struct esp *esp, const char *fmt, ...);
#ifdef ESPDEBUG
static void esp_stat_int_print(struct esp *esp);
#endif
static void esp_printstate(struct esp *esp, char *msg);
static void esp_dump_cmd(struct scsi_cmd *sp);
static void esp_dump_state(struct esp *esp);
static char *esp_state_name(u_short state);
static void esp_update_props(struct esp *esp, int tgt, u_int tickval,
    u_int offset);
static int _esp_start(struct esp *esp, struct scsi_cmd *sp, int flag);
static int _esp_abort(struct scsi_address *ap, struct scsi_pkt *pkt);
static int _esp_reset(struct scsi_address *ap, int level);
static int esp_alloc_tag(struct esp *esp, struct scsi_cmd *sp, int flag);
#ifdef NOTNOW
static int esp_alloc_tag(struct esp *esp, struct scsi_cmd *sp);
static void esp_dump_datasegs(struct scsi_cmd *sp);
#endif
static int esp_abort_ready_cmd(struct esp *esp, struct scsi_cmd *sp, int slot);
static void esp_flush_readyQ(struct esp *esp, int slot);
static void esp_flush_tagQ(struct esp *esp, int slot);
static void esp_flush_cmd(struct esp *esp, struct scsi_cmd *sp,
    u_char reason, u_long stat);
static int esp_abort_connected_cmd(struct esp *esp, struct scsi_cmd *sp,
    u_char msg);
static int esp_abort_disconnected_cmd(struct esp *esp, struct scsi_address *ap,
    struct scsi_cmd *sp, u_char msg);
static void esp_mark_packets(struct esp *esp, int slot, u_char reason,
    u_long stat);
static void esp_restart_on_holdQ(struct esp *esp);
static void esp_flush_on_holdQ(struct esp *esp, int slot,
    struct scsi_cmd *on_holdf, u_char reason, u_long stat);
static int esp_abort_on_hold_cmd(struct esp *esp, struct scsi_cmd *sp,
    int slot);
static int esp_reset_connected_cmd(struct esp *esp, struct scsi_address *ap,
    int slot);
static int esp_reset_disconnected_cmd(struct esp *esp, struct scsi_address *ap,
    int slot);
static void esp_test_reset1(struct esp *esp, int slot);
static int esp_test_reset2(struct esp *esp, struct scsi_cmd *sp, int slot);
static void esp_test_abort1(struct esp *esp, int slot);
static int esp_test_abort2(struct esp *esp, struct scsi_cmd *sp, int slot);
static int esp_test_bus_reset(struct esp *esp, struct scsi_cmd *sp);
static int esp_test_timeout(struct esp *esp, struct scsi_cmd *sp, int slot);
static void esp_reset_cleanup(struct esp *esp, struct scsi_cmd *cur_sp,
    int slot);
static int esp_create_arq_pkt(struct esp *esp, struct scsi_address *ap,
    int size);
static int esp_start_arq_pkt(struct esp *esp, struct scsi_cmd *sp);
static void esp_complete_arq_pkt(struct esp *esp, struct scsi_cmd *sp);
static void esp_determine_chip_type(struct esp *esp);
static int esp_create_callback_thread(struct esp *esp);
static void esp_callback(register struct esp *esp);
static void esp_call_pkt_comp(register struct esp *esp,
    register struct scsi_cmd *sp);
static int esp_set_window(struct esp *esp, register struct scsi_cmd *sp,
    const char *fmt);
static void esp_start_watch_reset_delay();
static void esp_watch_reset_delay(caddr_t arg);
static int esp_watch_reset_delay_subr(register struct esp *esp);

#ifdef ESPDEBUG
#undef New_state
#undef Esp_cmd

static void
New_state(struct esp *esp, u_short state)
{
	(esp)->e_laststate = (esp)->e_state; (esp)->e_state = (state);
	if (espdebug > 5)
		eprintf(esp, "last_state=%s (%x), new_state=%s (%x)\n",
			esp_state_name(esp->e_laststate),
			esp->e_laststate,
			esp_state_name(esp->e_state),
			esp->e_state);

	if (espdebug) {
		esp->e_phase[esp->e_phase_index].e_save_state = ACTS_NEW_STATE;
		esp->e_phase[esp->e_phase_index].e_save_stat = 0;
		esp->e_phase[esp->e_phase_index].e_val1 = state;
		esp->e_phase[esp->e_phase_index].e_val2 = esp->e_laststate;
		esp->e_phase[esp->e_phase_index].e_reserved = esp->e_cur_slot;
		esp->e_phase_index = (++esp->e_phase_index) & (NPHASE-1);
		esp->e_phase[esp->e_phase_index].e_save_state = (short) 0xdead;
	}
}


static void
Esp_cmd(struct esp *esp, int cmd)
{
	esp->e_last_cmd = (u_char) cmd;
	esp->e_reg->esp_cmd = (u_char) cmd;
	if (espdebug > 5)
		eprintf(esp, "cmd=%x\n", cmd);

	if (espdebug) {
		esp->e_phase[esp->e_phase_index].e_save_state = ACTS_ESP_CMD;
		esp->e_phase[esp->e_phase_index].e_save_stat = 0;
		esp->e_phase[esp->e_phase_index].e_val1 = cmd;
		esp->e_phase[esp->e_phase_index].e_val2 = esp->e_last_cmd;
		esp->e_phase[esp->e_phase_index].e_reserved = esp->e_cur_slot;
		esp->e_phase_index = (++esp->e_phase_index) & (NPHASE-1);
		esp->e_phase[esp->e_phase_index].e_save_state = (short) 0xdead;
	}
}

#endif /* ESPDEBUG */


#ifdef ESPDEBUG
#define	DISPLAY_LOGSTATE
#ifdef DISPLAY_LOGSTATE
#undef LOG_STATE

static void
LOG_STATE(struct esp *esp, int arg0, int arg1, int arg2, int arg3)
{
	if (espdebug > 5) {
		eprintf(esp,
		    "log state:%s %x %x %x\n", esp_state_name(arg0),
			arg1, arg2, arg3);
	}
	esp->e_phase[esp->e_phase_index].e_save_state = arg0;
	esp->e_phase[esp->e_phase_index].e_save_stat = arg1;
	esp->e_phase[esp->e_phase_index].e_val1 = arg2;
	esp->e_phase[esp->e_phase_index].e_val2 = arg3;
	esp->e_phase[esp->e_phase_index].e_reserved = esp->e_cur_slot;
	esp->e_phase_index = (++esp->e_phase_index) & (NPHASE-1);
	esp->e_phase[esp->e_phase_index].e_save_state = (short) 0xbeef;
}
#endif /* ESPDEBUG */
#endif /* DISPLAY_LOGSTATE */

#define	ESP_DMA_WRITE(esp, count, base) { \
	register volatile struct espreg *ep = esp->e_reg; \
	register volatile struct dmaga *dmar = esp->e_dma; \
	dmar->dmaga_csr &= ~DMAGA_ENDVMA; \
	SET_ESP_COUNT(ep, count); \
	if (DMAGA_REV(dmar) == ESC1_REV1) { \
		SET_DMAESC_COUNT(dmar, count); \
	} \
	dmar->dmaga_addr = esp->e_lastdma = base; \
	dmar->dmaga_csr |= DMAGA_WRITE | DMAGA_ENDVMA; \
}


#define	ESP_DMA_READ(esp, count, base) { \
	register volatile struct espreg *ep = esp->e_reg; \
	register volatile struct dmaga *dmar = esp->e_dma; \
	dmar->dmaga_csr &= ~DMAGA_ENDVMA; \
	SET_ESP_COUNT(ep, count); \
	if (DMAGA_REV(dmar) == ESC1_REV1) { \
		if (esp->e_options & ESP_OPT_SBUS_RERUNS) { \
			register u_int addr1 = (u_int) base; \
			register u_int addr2 = (u_int) \
			    roundup(base + count, MMU_PAGESIZE); \
			register u_int spec_count = (u_int) (addr2 - addr1); \
			SET_DMAESC_COUNT(dmar, spec_count); \
		} else \
		SET_DMAESC_COUNT(dmar, count); \
	} \
	dmar->dmaga_addr = esp->e_lastdma = base; \
	if (DMAGA_REV(dmar) == ESC1_REV1) { \
		dmar->dmaga_csr |= \
		    (dmar->dmaga_csr & ~DMAGA_WRITE) | DMAGA_ENDVMA; \
	} else { \
		dmar->dmaga_csr = \
		    (dmar->dmaga_csr & ~DMAGA_WRITE) | DMAGA_ENDVMA; \
	} \
}



/*
 * For DMA gate arrays, the PACKCNT field of the DMA
 * CSR register indicates how many bytes are still
 * latched up and need to be drained to memory.
 *
 * For the DMA+ CSR, the PACKCNT field will either
 * be zero or non-zero, indicating a empty/non-empty
 * D_CACHE. The DRAIN bit has no effect.
 *
 * The DMA2 CSR (as of right now- 6/1/90) actually
 * requires a write to the CSR register to force
 * the drain of the D_CACHE, so the practice of
 * writing the otherwise null-effect DRAIN bit is
 * still required.
 */
#define	DMA_DRAIN_TIMEOUT (200*100)

#define	ESP_FLUSH_DMA(dmar) \
	dmar->dmaga_csr |= DMAGA_FLUSH; \
	dmar->dmaga_csr &= ~(DMAGA_ENDVMA | DMAGA_WRITE | DMAGA_ENATC);


#define	ESP_DRAIN_DMA(dmar)  { \
	int i; \
	if (DMAGA_NPACKED(dmar)) { \
		if (DMAGA_REV(dmar) != ESC1_REV1) { \
			dmar->dmaga_csr |= DMAGA_DRAIN; \
		} \
		EPRINTF("draining dma\n"); \
		for (i = 0; i < DMA_DRAIN_TIMEOUT; i++) { \
			drv_usecwait(1); \
			if (DMAGA_NPACKED(dmar) == 0) \
				break; \
		} \
	} \
	ESP_FLUSH_DMA(dmar); \
	if ((i >= DMA_DRAIN_TIMEOUT) && (DMAGA_NPACKED(dmar))) { \
		panic("dma did not drain\n"); \
	} \
}

/*
 * This can be really weird. The DMA, DMA+, DMA2 and ESC all have
 * differing characteristics. The DMA+ reads from memory with
 * 16 byte bursts, but can write arbitrary sizes. The ESC has
 * some fun and games with minimum sizes. The DMA2 has a full
 * 32 bits of address and 24 bits of counter.
 * XXX seems hard to do with ddi_dma_lim structure??
 *
 * MJ: Whoever ports in ESC support will have to deal with this
 * MJ: Assume right now that we have all burst sizes up to 32
 * MJ: bytes and that our minimum transfer size is 4.
 *
 * XXX: Need to update dma limits for each type of dma
 */

static ddi_dma_lim_t *esplim;

/*
 * default esplim
 */
static ddi_dma_lim_t default_esplim = {
	(u_long) 0, (u_long) 0xffffffff, (u_int) ((1<<24)-1),
	DEFAULT_BURSTSIZE, 1, 5120
};

/*
 * DMA esplim
 */
static ddi_dma_lim_t dma1_esplim = {
	(u_long) 0, (u_long) 0xffffffff, (u_int) ((1<<24)-1),
	DEFAULT_BURSTSIZE, 1, 5120
};

/*
 * ESC1 esplim
 */
static ddi_dma_lim_t esc1_esplim = {
	(u_long) 0, (u_long) 0xffffffff, (u_int) ((1<<24)-1),
	DEFAULT_BURSTSIZE, 4, 5120
};

/*
 * DMA2 esplim
 */
static ddi_dma_lim_t dma2_esplim = {
	(u_long) 0, (u_long) 0xffffffff, (u_int) ((1<<24)-1),
	DEFAULT_BURSTSIZE, 1, 5120
};

/*
 * DMA3 esplim
 */
static ddi_dma_lim_t dma3_esplim = {
	(u_long) 0, (u_long) 0xffffffff, (u_int) (-1),
	DEFAULT_BURSTSIZE, 1, 10240
};

/*
 * autoconfiguration routines.
 */

static int
esp_dma_map(dev_info_t *dip, dev_info_t *rdip,
	    struct ddi_dma_req *dmareq, ddi_dma_handle_t *handlep);

static int
esp_bus_ctl(dev_info_t *d, dev_info_t *r, ddi_ctl_enum_t o, void *a, void *v);

static struct bus_ops esp_bus_ops = {
	nullbusmap,
	0,	/* ddi_intrspec_t	(*bus_get_intrspec)(); */
	0,	/* int		(*bus_add_intrspec)(); */
	0,	/* void		(*bus_remove_intrspec)(); */
	i_ddi_map_fault,
	esp_dma_map,
	ddi_dma_mctl,
	esp_bus_ctl,
	ddi_bus_prop_op,
};

static int esp_identify(dev_info_t *dev);
static int esp_probe(dev_info_t *);
static int esp_attach(dev_info_t *dev, ddi_attach_cmd_t cmd);
static struct dev_ops esp_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	ddi_no_info,		/* info */
	esp_identify,		/* identify */
	esp_probe,		/* probe */
	esp_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	(struct cb_ops *)0,	/* driver operations */
	&esp_bus_ops		/* bus operations */
};

static int
get_int_prop(dev_info_t *di, char *pname, int *pval, int *plen)
{
	return (ddi_prop_op(DDI_DEV_T_NONE, di, PROP_LEN_AND_VAL_BUF,
		DDI_PROP_DONTPASS | DDI_PROP_CANSLEEP,
		pname, (caddr_t)pval, plen));
}


/*ARGSUSED*/
static int
esp_bus_ctl(dev_info_t *d, dev_info_t *r, ddi_ctl_enum_t o, void *a, void *v)
{
	register struct scsi_device *devp;

	switch (o) {
	case DDI_CTLOPS_REPORTDEV:
		devp = (struct scsi_device *) ddi_get_driver_private(r);
		cmn_err(CE_CONT, "?%s%d at %s%d:",
		    ddi_get_name(r), ddi_get_instance(r),
		    ddi_get_name(d), ddi_get_instance(d));
		cmn_err(CE_CONT, "? target %d lun %d\n",
		    devp->sd_address.a_target, devp->sd_address.a_lun);
		return (DDI_SUCCESS);

	case DDI_CTLOPS_IOMIN:
	{
		/*
		 * MJ: we need to do something with this that is more
		 * MJ: intelligent than what we are doing.
		 */
		int val;


		val = *((int *) v);

		val = maxbit(val, esplim->dlim_minxfer);
		/*
		 * The 'arg' value of nonzero indicates 'streaming' mode.
		 * If in streaming mode, pick the largest of our burstsizes
		 * available and say that that is our minimum value (modulo
		 * what minxfer is).
		 */
		if ((int) a)
			val = maxbit(val,
			    1<<(ddi_fls(esplim->dlim_burstsizes)-1));
		else
			val = maxbit(val,
			    1<<(ddi_ffs(esplim->dlim_burstsizes)-1));

		*((int *) v) = val;
		return (ddi_ctlops(d, r, o, a, v));
	}

	case DDI_CTLOPS_INITCHILD:
	{
		dev_info_t *me = d;
		dev_info_t *dip = (dev_info_t *)a;
		register struct esp *esp;
		register struct scsi_device *sd;
		int t_len, targ, lun;
		char name[MAXNAMELEN];
		auto char buf[32];

		esp = (struct esp *)ddi_get_driver_private(me);

		t_len = sizeof (targ);
		if (get_int_prop(dip, "target", &targ, &t_len) != DDI_SUCCESS)
			return (DDI_NOT_WELL_FORMED);

		if (get_int_prop(dip, "lun", &lun, &t_len) != DDI_SUCCESS) {
			lun = 0;
		}

		sprintf(name, "%d,%d", targ, lun);
		ddi_set_name_addr(dip, name);

		sd = (struct scsi_device *)
			kmem_zalloc(sizeof (*sd), KM_NOSLEEP);
		if (sd == (struct scsi_device *) 0) {
			return (DDI_FAILURE);
		}

		sd->sd_dev = dip;
		sd->sd_address.a_cookie = (int) &esp->e_tran;
		sd->sd_address.a_target = (u_short) targ;
		sd->sd_address.a_lun = (u_char) lun;


		strcpy(buf, "sd mutex ");
		sprintf(name, "esp%d:%d.%d", CNUM, targ, lun);
		(void) strcat(&buf[strlen(buf)], name);
		mutex_init(&sd->sd_mutex, buf, MUTEX_DRIVER, sd->sd_lkarg);

		/*
		 * Duplicate Host Adapter's interrupt blocking specification
		 * into the SCSI device structure so that the target driver
		 * can create a class based off of it
		 */

		ddi_set_driver_private(dip, (caddr_t) sd);
		EPRINTF2("init child %s, sd=%x\n", name, sd);

		return (DDI_SUCCESS);
	}

	case DDI_CTLOPS_UNINITCHILD:
	{
		register struct scsi_device *sd;
		dev_info_t *dip = (dev_info_t *)a;

#ifdef ESPDEBUG
		register struct esp *esp;

		esp = (struct esp *)ddi_get_driver_private(d);
#endif /* ESPDEBUG */

		sd = (struct scsi_device *) ddi_get_driver_private(dip);
		if (sd != (struct scsi_device *) 0) {
			mutex_destroy(&sd->sd_mutex);
			scsi_unslave(sd);
			kmem_free((caddr_t) sd, sizeof (*sd));
		}
		EPRINTF1("remove child %s\n", ddi_get_name_addr(dip));

		ddi_set_driver_private(dip, NULL);
		ddi_set_name_addr(dip, NULL);
		return (DDI_SUCCESS);
	}

	/*
	 * These ops correspond to functions that "shouldn't" be called
	 * by a SCSI target driver.  So we whinge when we're called.
	 */
	case DDI_CTLOPS_DMAPMAPC:
	case DDI_CTLOPS_REPORTINT:
	case DDI_CTLOPS_REGSIZE:
	case DDI_CTLOPS_NREGS:
	case DDI_CTLOPS_NINTRS:
	case DDI_CTLOPS_SIDDEV:
	case DDI_CTLOPS_SLAVEONLY:
	case DDI_CTLOPS_AFFINITY:
	case DDI_CTLOPS_POKE_INIT:
	case DDI_CTLOPS_POKE_FLUSH:
	case DDI_CTLOPS_POKE_FINI:
	case DDI_CTLOPS_INTR_HILEVEL:
	case DDI_CTLOPS_XLATE_INTRS:
		cmn_err(CE_CONT, "%s%d: invalid op (%d) from %s%d\n",
			ddi_get_name(d), ddi_get_instance(d),
			o, ddi_get_name(r), ddi_get_instance(r));
		return (DDI_FAILURE);

	/*
	 * Everything else (e.g. PTOB/BTOP/BTOPR requests) we pass up
	 */
	default:
		return (ddi_ctlops(d, r, o, a, v));
	}
}

static int
esp_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareq, ddi_dma_handle_t *handlep)
{
	/*
	 * This is very easy. *WE* have the dma engine, so it is *our*
	 * limits which should override anybody below us. Parents above
	 * us may modify, but it is *us* who is the starting point.
	 */
	*dmareq->dmar_limits = *esplim;
	dmareq->dmar_flags |= DDI_DMA_PARTIAL;
	return (ddi_dma_map(dip, rdip, dmareq, handlep));
}

#ifndef lint
static char _depends_on[] = "misc/scsi";
#endif /* lint */

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static struct modldrv modldrv = {
	&mod_driverops, /* Type of module. This one is a driver */
	"ESP SCSI Host Adapter Driver", /* Name of the module. */
	&esp_ops,	/* driver ops */
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modldrv, NULL
};

#ifndef lint
static int module_keepcnt = 1; /* can't unload for now */
#endif /* lint */

_init(void)
{
	return (mod_install(&modlinkage));
}

_fini(void)
{
	return (mod_remove(&modlinkage));
}

_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

static int
esp_identify(dev_info_t *devi)
{
	char *dname = ddi_get_name(devi);
	/*
	 * Note the octal literal for a comma.
	 * Avoids Shannon's C-style awk script's complaints
	 */
	if (strcmp(dname, "esp") == 0 || strcmp(dname, "SUNW\054esp") == 0) {
		return (DDI_IDENTIFIED);
	} else {
		return (DDI_NOT_IDENTIFIED);
	}
}


static int
esp_probe(dev_info_t *dev)
{
	if (ddi_dev_is_sid(dev) == DDI_FAILURE) {
		caddr_t reg;
		if (ddi_map_regs(dev, 0, &reg, 0, 0) == DDI_SUCCESS) {
			long *realaddr;
			int i, j;
			realaddr = (long *) ((u_long) reg + DMAGA_OFFSET);
			i = ddi_peekl(dev, realaddr, (long *)0);
			j = ddi_peekc(dev, (char *) reg, (char *)0);
			ddi_unmap_regs(dev, 0, &reg, 0, 0);
			/*
			 * The top nibble should have a non-zero
			 * value of DMA_REV1 in it but it doesn't.
			 */
			if (i != DDI_SUCCESS || j != DDI_SUCCESS)
				return (DDI_PROBE_FAILURE);
			(void) ddi_prop_create(DDI_DEV_T_NONE,
			    dev, DDI_PROP_CANSLEEP, prop_cfreq,
			    (caddr_t) &cfreq, sizeof (int));
			return (DDI_PROBE_SUCCESS);
		} else {
			return (DDI_PROBE_FAILURE);
		}
	}
	return (DDI_PROBE_DONTCARE);
}

/*ARGSUSED*/
static int
esp_attach(dev_info_t *dev, ddi_attach_cmd_t cmd)
{
	auto ddi_iblock_cookie_t tmp;
	static char *prop_ini_id = "initiator-id";
	static char *prop_scsi_ini_id = "scsi-initiator-id";
	static char *prop_bur_size = "burst-sizes";
	register struct esp *esp;
	struct dmaga *dmar;
	volatile struct espreg *ep;
	int unit, i;

#ifdef ESPDEBUG
	if (esp_debug_enter) {
		debug_enter("esp_attach");
	}
#endif /* ESPDEBUG */

	unit = ddi_get_instance(dev);

	/*
	 * Since we know that some instantiations of this device can
	 * be plugged into slave-only SBus slots, check to see whether
	 * this is one such.
	 */
	if (ddi_slaveonly(dev) == DDI_SUCCESS) {
		cmn_err (CE_WARN, "esp%d: not used; device in slave-only spot",
		    unit);
		return (DDI_FAILURE);
	}

	/*
	 * map in device registers
	 */

	if (ddi_map_regs(dev, (u_int)0, (caddr_t *)&ep, (off_t)0, (off_t)0)) {
		cmn_err (CE_WARN, "esp%d: unable to map registers", unit);
		return (DDI_FAILURE);
	}

	if (ddi_dev_is_sid(dev) == DDI_SUCCESS) {
		major_t dmamaj;

		dmar = (struct dmaga *)0;
		if ((dmamaj = ddi_name_to_major("dma")) != -1)
			if (ddi_hold_installed_driver(dmamaj) != NULL)
				dmar = dma_alloc(dev);
	} else {
		dmar = (struct dmaga *) ((u_long) ep + DMAGA_OFFSET);
	}
	if (dmar == (struct dmaga *) 0) {
		cmn_err (CE_WARN, "esp%d: cannot find dma controller", unit);
		ddi_unmap_regs(dev, 0, (caddr_t *)&ep, 0, (off_t) sizeof (*ep));
		return (DDI_FAILURE);
	}

	/*
	 * Initialize state of DMA gate array.
	 * Must clear DMAGA_RESET on the ESC before accessing the esp.
	 */

#ifdef	ESPDEBUG
	if (espdebug > 1)
		cmn_err (CE_CONT, "esp_attach: DMA Rev: 0x%x\n",
		    DMAGA_REV(dmar));
#endif
	switch (DMAGA_REV(dmar)) {
	case DMA_REV1:
		esplim = &dma1_esplim;
		break;
	case DMA_REV2:
		esplim = &dma2_esplim;
		break;
	case ESC1_REV1:
		dmar->dmaga_csr &= ~DMAGA_RESET;
		esplim = &esc1_esplim;
		break;
	case DMA_REV3:
		esplim = &dma3_esplim;
		break;
	default:
		esplim = &default_esplim;
		break;
	}

	dmar->dmaga_csr &= ~DMAGA_WRITE;


	/*
	 * Allocate softc information.
	 */

	esp = (struct esp *) kmem_zalloc((unsigned) (sizeof (struct esp)),
	    KM_NOSLEEP);
	if (esp != (struct esp *) 0) {
		ddi_dma_handle_t tmp1 = 0;
		int result;

		esp->e_cmdarea = 0;
		result = ddi_iopb_alloc(dev, esplim, (u_int) FIFOSIZE,
		    (caddr_t *) &esp->e_cmdarea);

		if (result == 0) {
			result = ddi_dma_addr_setup(dev, (struct as *) 0,
			    (caddr_t)esp->e_cmdarea,
			    (u_int) FIFOSIZE,
			    DDI_DMA_RDWR | DDI_DMA_CONSISTENT,
			    DDI_DMA_DONTWAIT,
			    0, esplim, &tmp1);
		}

		if (result == 0) {
			result = ddi_dma_htoc(tmp1, (off_t) 0,
			    &esp->e_dmacookie);
		}

		if (result) {
			ddi_iopb_free((caddr_t) esp->e_cmdarea);
			if (tmp1) {
				ddi_dma_free(tmp1);
			}
			esp->e_cmdarea = 0;
		} else {
			esp->e_dmahandle = tmp1;
		}
	}

	if (esp == (struct esp *) 0 || esp->e_cmdarea == (u_char *) 0) {
		if (esp) {
			(void) kmem_free((caddr_t)esp, (sizeof (*esp)));
		}
		ddi_unmap_regs(dev, 0, (caddr_t *)&ep, 0, (off_t) sizeof (*ep));
		if (ddi_dev_is_sid(dev) == DDI_SUCCESS)
			dma_free(dmar);
		return (DDI_FAILURE);
	}

	/*
	 * By default we assume embedded devices and save time
	 * checking for timeouts in esp_watch() by skipping the rest of luns
	 * If we're talking to any non-embedded devices, we can't cheat
	 * and skip over non-zero luns anymore in esp_watch().
	 */
	esp->e_dslot = NLUNS_PER_TARGET;


	if (esp_softc == (struct esp *) NULL) {
		esp_softc = esp;

	} else {
		esp_tail->e_next = esp;
	}
	esp_tail = esp;		/* point to last esp in list */

	/*
	 * create a callback thread which will empty the queue
	 */
	esp_create_callback_thread(esp);

	/*
	 * Hang some properties of this node.
	 */

	i = D_MP;
	(void) ddi_prop_create(DDI_DEV_T_NONE, dev, DDI_PROP_CANSLEEP,
	    "mt-attr", (caddr_t) &i, (int) sizeof (int));

	/*
	 * Establish initial softc values
	 */
	if (ddi_add_intr(dev, (u_int) 0, &tmp,
	    (ddi_idevice_cookie_t *) 0, esp_poll, (caddr_t) esp)) {
		panic("esp_attach: cannot add intr");
		/* NOTREACHED */
	}

#ifdef	ESPDEBUG
	/*
	 * Initialize last state log.
	 */
	for (i = 0; i < NPHASE; i++) {
		esp->e_phase[i].e_save_state = STATE_FREE;
		esp->e_phase[i].e_save_stat = -1;
		esp->e_phase[i].e_val1 = -1;
		esp->e_phase[i].e_val2 = -1;
	}
	esp->e_phase_index = 0;
	esp->e_xfer = 0;
#endif	/* ESPDEBUG */

	/*
	 * Initialize throttle.
	 */
	for (i = 0; i < NTARGETS * NLUNS_PER_TARGET; i++)
		esp->e_throttle[i] = CLEAR_THROTTLE;

	esp->e_tran.tran_dev		= dev;
	esp->e_tran.tran_lkarg		= (void *) tmp;
	mutex_init(ESP_MUTEX, "esp mutex",
	    MUTEX_DRIVER, esp->e_tran.tran_lkarg);
	esp->e_tran.tran_start		= esp_start;
	esp->e_tran.tran_abort		= esp_abort;
	esp->e_tran.tran_reset		= esp_reset;
	esp->e_tran.tran_getcap		= esp_getcap;
	esp->e_tran.tran_setcap		= esp_setcap;
	esp->e_tran.tran_pktalloc	= scsi_impl_pktalloc;
	esp->e_tran.tran_dmaget		= scsi_impl_dmaget;
	esp->e_tran.tran_pktfree	= scsi_impl_pktfree;
	esp->e_tran.tran_dmafree	= scsi_impl_dmafree;

	esp->e_espconf = DEFAULT_HOSTID;
	i = ddi_getprop(DDI_DEV_T_ANY, dev, 0, prop_ini_id, -1);
	if (i == -1)
		i = ddi_getprop(DDI_DEV_T_ANY, dev, 0, prop_scsi_ini_id, -1);
	if (i != DEFAULT_HOSTID && i >= 0 && i <= 7) {
		esplog(esp, CE_NOTE, "initiator SCSI Id now %d\n", i);
		esp->e_espconf = (u_char) i;
	}

	if (scsi_options & SCSI_OPTIONS_PARITY)
		esp->e_espconf |= ESP_CONF_PAREN;
	esp->e_espconf |= (espconf & ~ESP_CONF_BUSID);

	esp->e_reg = ep;
	esp->e_dma = dmar;
	esp->e_last_slot = esp->e_cur_slot = UNDEFINED;

	ddi_report_dev(dev);
	IPRINTF1 ("DMA Rev: 0x%x\n", DMAGA_REV(dmar));

	/*
	 * find out what kind of ESP/FAS chip we have here
	 */
	esp_determine_chip_type(esp);

	/*
	 * Determine sbus burst size.
	 */
	i = ddi_getprop(DDI_DEV_T_ANY, dev, 0, prop_bur_size, -1);
	if (i != -1) {
		esplim->dlim_burstsizes &= i;
	}
	i = esplim->dlim_burstsizes;
	if ((i == 0xff) || (!((i & BURST16) || (i & BURST32)))) {
#ifdef	ESPDEBUG
		if (DEBUGGING) {
			IPRINTF2("Bad burst size %d- setting to %d",
			    i, DEFAULT_BURSTSIZE);
		}
#endif	/* ESPDEBUG */
		esplim->dlim_burstsizes = DEFAULT_BURSTSIZE;
	}


	/*
	 * The theory is that the layout of all cpu boards post SparcStation-1
	 * is clean enough to allow SYNC mode to be on all the time. This
	 * has actually turned out to be a poor theory.
	 */

	if (ddi_getprop(DDI_DEV_T_ANY, dev, DDI_PROP_DONTPASS,
	    "noisy-scsibus", 0)) {
		esp->e_weak = 0xff;
	}


	/*
	 * disable tagged queuing for all targets
	 * (will be enabled by target driver if necessary)
	 */
	esp->e_notag = 0xff;

	/*
	 * init stats
	 */
	esp->e_istats = kstat_create("esp", ddi_get_instance(dev),
		NULL, "controller", KSTAT_TYPE_INTR, 1, 0);
	if (esp->e_istats)
		kstat_install(esp->e_istats);
	ddi_set_driver_private(dev, (caddr_t) esp);

	/*
	 * start off watchdog now we are fully initialized
	 */
	if (esp_softc == esp) {
		esp_watchdog_tick = drv_usectohz((clock_t)
		    scsi_watchdog_tick * 1000000);
		(void) timeout (esp_watch, (caddr_t) 0, esp_watchdog_tick);
	}

	/*
	 * initialize mutex for startQ
	 */
	mutex_init(&esp->e_startQ_mutex, "esp_startQ_mutex", MUTEX_DRIVER,
		esp->e_lkarg);

	return (DDI_SUCCESS);
}

/*
 * Interface functions
 *
 * Visible to the external world via the transport structure.
 */

/*
 * esp_start - Accept commands for transport
 */

#ifdef ESP_PERF
static int esp_request_count;
static int esp_ticks;
static int esp_intr_count;
static int esp_ncmds;
static int esp_ndisc;
#endif

/*
 * initialize the packet and do some sanity checks
 * before taking the lock
 */
static int
esp_prepare_pkt(register struct esp *esp, register struct scsi_cmd *sp)
{
	register int size, cmdlen;

	if (sp->cmd_flags & CFLAG_DMAVALID) {
		u_long maxdma;
		switch (DMAGA_REV(esp->e_dma)) {
		default:
		case DMA_REV1:
		case DMA_REV2:
		case ESC1_REV1:
			maxdma = 1<<24;
			break;
		case DMA_REV3:
			maxdma = 1<<30; /* be reasonable - 2gb is enuff */
			break;
		}
		if (sp->cmd_dmacount >= maxdma) {
			IPRINTF("prepare pkt: dma count too high\n");
			return (TRAN_BADPKT);
		}
	}


	/*
	 * clear transport flags now in case this cmd is resubmitted
	 * with CFLAG_FINISHED or COMPLETED still set
	 */
	sp->cmd_flags &= ~CFLAG_TRANFLAG;


	/*
	 * Reinitialize some fields that need it
	 */

	esp_init_cmd(sp);


	/*
	 * The ESP chip only will automatically send 6, 10 or 12 byte
	 * cdb's.  Setting cmd_cdblen to a non-zero value signals this.
	 * Otherwise, we have to do it manually and send them out one at
	 * a time.  Setting cmd_cdblen to zero signals this condition.
	 * For non-group{0,1,2,5} cmds we use the cmdlen specified by
	 * the target driver if it is 6, 10, or 12.
	 */
	size = scsi_cdb_size[CDB_GROUPID(sp->cmd_cdbp[0])];
	cmdlen = sp->cmd_cdblen;
	if (size == 0 && (cmdlen != CDB_GROUP0 &&
	    cmdlen != CDB_GROUP1 && cmdlen != CDB_GROUP5)) {
		sp->cmd_cdblen = 0;
		IPRINTF("cdblen = 0\n");
	} else if (size != 0) {
		sp->cmd_cdblen = (u_char) size;
	}

	/*
	 * If disconnects globally disabled, force the pkt flags to
	 * reflect this.  This also disables tagged queueing as a
	 * side-effect.
	 * XXX the following are not entiry MP safe but very low risk
	 */

	if (NODISC(Tgt(sp))) {
	    sp->cmd_pkt.pkt_flags |= FLAG_NODISCON;
	}

#ifdef ESPDEBUG
	if (NOTAG(Tgt(sp)) && (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK)) {
		IPRINTF2("tagged packet for non-tagged target %d.%d\n",
		    Tgt(sp), Lun(sp));
		sp->cmd_pkt.pkt_flags &= ~FLAG_TAGMASK;
	}

	/*
	 * the scsa spec states that it is an error to have no
	 * completion function when FLAG_NOINTR is not set
	 */
	if ((sp->cmd_pkt.pkt_comp == NULL) &&
	    ((sp->cmd_pkt.pkt_flags & FLAG_NOINTR) == 0)) {
		IPRINTF("intr packet with pkt_comp == 0\n");
		return (TRAN_BADPKT);
	}
#endif /* ESPDEBUG */

	if (((sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) == 0) &&
	    TAGGED(Tgt(sp)) &&
	    ((sp->cmd_pkt.pkt_flags & FLAG_NODISCON) == 0) &&
	    ((sp->cmd_flags & CFLAG_CMDPROXY) == 0)) {
		EPRINTF2("non-tagged packet for tagged target %d.%d\n",
		    Tgt(sp), Lun(sp));
		sp->cmd_pkt.pkt_flags |= FLAG_NODISCON;
	}

	sp->cmd_timeout = sp->cmd_pkt.pkt_time; /* Set timeout */
#ifdef ESPDEBUG
	if (sp->cmd_timeout > 3600) {
		IPRINTF3("esp_prepare_pkt: excessive timeout %d.%d: %d\n",
		    Tgt(sp), Lun(sp), sp->cmd_timeout);
	}
#endif /* ESPDEBUG */

	sp->cmd_flags |= CFLAG_PREPARED;

	return (TRAN_ACCEPT);
}



#ifdef CHECK_TAGQ
esp_check_tagQ(struct esp *esp)
{
	int slot;

	for (slot = 0; slot < NTARGETS * NLUNS_PER_TARGET; slot++) {
		ASSERT(esp->e_tcmds[slot] >= 0);
		ASSERT(esp->e_tcmds[slot] <= 256);
		if (esp->e_tcmds[slot]) {
			int n = 0;
			int tag;

			for (tag = 0; tag < NTAGS; tag++) {
				if (esp->e_tagQ[slot]->t_slot[tag] != 0) {
					n++;
				}
			}
			if (esp->e_tcmds[slot] != n) {
				eprintf(esp,
				    "slot=%x, tagQ=%x, n=%x, tcmds=%x\n",
				    slot, esp->e_tagQ[slot], n,
				    esp->e_tcmds[slot]);
				debug_enter("checking tagQ\n");
			}
		}
	}
}
#endif

/*
 * when the startQ is emptied, we cannot tolerate TRAN_BUSY.
 * if the queue is not empty when the next request comes in esp_start
 * the order of requests is not preserved
 * if a transport busy condition occurs, we queue up startQ pkts in the ready
 * queue; the disadvantage is that the target driver has initially
 * the wrong value (too high) for the target queue but eventually
 * it should get it right; there is not really a big performance here
 */
#define	NO_TRAN_BUSY	0	/* _esp_start should not bounce these pkts */
#define	TRAN_BUSY_OK	1	/* _esp_start may bounce these pkts */

static void
esp_empty_startQ(struct esp *esp)
{
	register struct scsi_cmd *sp;
	register int rval;

	while (esp->e_startf) {
		sp = esp->e_startf;
		esp->e_startf = sp->cmd_forw;
		if (esp->e_startb == sp) {
			esp->e_startb = NULL;
		}
		mutex_exit (&esp->e_startQ_mutex);
		rval = _esp_start(esp, sp, NO_TRAN_BUSY);
		mutex_enter (&esp->e_startQ_mutex);
		/*
		 * the request should have been accepted but if not,
		 * put it back on the startQ
		 */
		if (rval != TRAN_ACCEPT) {
			if (esp->e_startf == NULL) {
				esp->e_startb = esp->e_startf = sp;
				sp->cmd_forw = NULL;
			} else {
				struct scsi_cmd *dp = esp->e_startb;
				dp->cmd_forw = esp->e_startb = sp;
				sp->cmd_forw = NULL;
			}
			break;
		}
	}
}

#define	ESP_CHECK_STARTQ(esp) \
	mutex_enter (&esp->e_startQ_mutex); \
	if (esp->e_startf) { \
		esp_empty_startQ(esp); \
	} \
	mutex_exit (&esp->e_startQ_mutex);

static int
esp_start(register struct scsi_cmd *sp)
{
	register struct esp *esp =
	    (struct esp *) sp->cmd_pkt.pkt_address.a_cookie;
	register int rval, got_mutex;

	TRACE_0(TR_FAC_SCSI, TR_ESP_START_START, "esp_start start");

	/*
	 * prepare packet before taking the mutex
	 */
	rval = esp_prepare_pkt(esp, sp);
	if (rval != TRAN_ACCEPT) {
		return (rval);
	}

	/*
	 * esp mutex can be held for a long time; therefore, if mutex is
	 * held, we queue the packet in a startQ; we now need to check
	 * the startQ before every mutex_exit(ESP_MUTEX);
	 * Don't put NOINTR cmds in startQ! Proxy cmds go directly
	 * to _esp_start
	 * If there is an interrupt pending, just queue the packet in
	 * the startQ; this drastically reduces spurious interrupts on an
	 * MP machine
	 */
	if ((sp->cmd_pkt.pkt_flags & FLAG_NOINTR) == 0){
		if (INTPENDING(esp)) {
			got_mutex = 0;
		} else {
			got_mutex = mutex_tryenter(ESP_MUTEX);
		}
	} else {
		mutex_enter (ESP_MUTEX);
		got_mutex = 1;
	}
	if (got_mutex) {
		if (esp->e_in_esp_poll == 0) {
			INTS_OFF (esp);
		}
		rval = _esp_start(esp, sp, TRAN_BUSY_OK);
		ESP_CHECK_STARTQ(esp);
		if (esp->e_in_esp_poll == 0) {
			INTS_ON (esp);
		}
		mutex_exit (ESP_MUTEX);
	} else {
		mutex_enter (&esp->e_startQ_mutex);
		if (esp->e_startf == NULL) {
			esp->e_startb = esp->e_startf = sp;
			sp->cmd_forw = NULL;
		} else {
			struct scsi_cmd *dp = esp->e_startb;
			dp->cmd_forw = esp->e_startb = sp;
			sp->cmd_forw = NULL;
		}
		mutex_exit (&esp->e_startQ_mutex);
	}

	TRACE_1(TR_FAC_SCSI, TR_ESP_START_END, "esp_start end, ncmds=%x",
		esp->e_ncmds);

	return (rval);
}


#ifdef ESPDEBUG
static int esp_no_queueing;
int esp_instant_return, esp_delay = 1;
#endif /* ESPDEBUG */


int esp_start_int_pending;

static void esp_call_pkt_comp(register struct esp *esp,
    register struct scsi_cmd *sp);

/*
 * _esp_start()
 * the flag arg is to force _esp_start to accept the pkt; pkts that were
 * on startQ or onholdQ cannot be bounced back with TRAN_BUSY
 */
static int
_esp_start(register struct esp *esp, register struct scsi_cmd *sp, int flag)
{
	register short slot;
	int target = Tgt(sp);
	int lun = Lun(sp);
	int rval = TRAN_ACCEPT;
	int n;

	slot =	(target * NLUNS_PER_TARGET) | lun;
	ASSERT(MUTEX_HELD(ESP_MUTEX));


#ifdef ESPDEBUG
	if (esp_instant_return) {
		if (target == 0 || target == 2 || target == 4 || target == 5 ||
		    target == 6 || esp != esp_softc) {
			sp->cmd_flags |= CFLAG_FINISHED;
			sp->cmd_pkt.pkt_resid = 0;
			drv_usecwait(esp_delay);
#ifdef ESP_PERF
			esp_request_count++;
#endif

			esp_call_pkt_comp(esp, sp);
			return (rval);
		}
	}

	EPRINTF2("_esp_start: sp=0x%x pkt_flags=0x%x\n",
	    sp, sp->cmd_pkt.pkt_flags);

	if (esp_no_queueing) {
		if ((esp->e_slots[slot] != (struct scsi_cmd *) 0) ||
			esp->e_readyf[slot]) {
			IPRINTF1("esp_start: transport busy, slot=%x\n", slot);
			if (espdebug) {
				(void) debug_enter("transport busy");
			}
			return (TRAN_BUSY);
		}
		sp->cmd_pkt.pkt_flags &= ~FLAG_TAGMASK;
	}

	if (esp->e_slots[slot] && NOTAG(Tgt(sp))) {
		EPRINTF1("slot=%x: transport busy, queuing packet\n", slot);
	}
	EPRINTF3("_esp_start: state= %d, e_npolling= %d, throttle= %d\n",
	    esp->e_state, esp->e_npolling, esp->e_throttle[slot]);
	EPRINTF4("e_ncmds= %d,	e_ndisc= %d, cmd_flags=%x, pkt_flags=%x\n",
	    esp->e_ncmds, esp->e_ndisc, sp->cmd_flags, sp->cmd_pkt.pkt_flags);

	if (sp->cmd_flags & CFLAG_CMDPROXY) {
		EPRINTF("_esp_start: running proxy cmd\n");
	}
#endif /* ESPDEBUG */

	/*
	 * prepare (init) packet if this hasn't been done yet and do some checks
	 */
	if ((sp->cmd_flags & CFLAG_PREPARED) == 0) {
		rval = esp_prepare_pkt(esp, sp);
		if (rval != TRAN_ACCEPT) {
			IPRINTF1("prepare pkt failed, slot=%x\n", slot);
			goto done;
		}
	}


	/*
	 * At this point we are not going to reject the packet.
	 * If we are busy aborting or resetting then queue it in the on hold
	 * queue  and we  call _esp_start at a later time.
	 * we let proxy packets go thru because these packets don't call a
	 * target driver completion routine
	 */
#ifdef ESP_PERF
	esp_request_count++;
#endif

#ifdef PUT_ON_HOLD
	if (esp->e_put_on_hold &&
	    (sp->cmd_flags & CFLAG_CMDPROXY) == 0) {
		if (esp->e_on_holdf[slot] == 0) {
			esp->e_on_holdf[slot] = sp;
			esp->e_on_holdb[slot] = sp;
		} else {
			esp->e_on_holdb[slot]->cmd_forw = sp;
			esp->e_on_holdb[slot] = sp;
		}
		sp->cmd_forw = NULL;
		EPRINTF1("putting on hold: sp=%x\n", sp);
		goto done;
	}
#endif /* PUT_ON_HOLD */

	/*
	 * we accepted the command; increment the count
	 * (we may reject later if TRAN_BUSY!; we test this later because
	 * we don't want to incur the extra overhead here)
	 */
	esp->e_ncmds++;
#ifdef ESPDEBUG
	esp->e_totalcmds++;
#endif

	if (lun) {
		EPRINTF("_esp_start: switching target and lun slot scan\n");
		esp->e_dslot = 1;
	}


	/*
	 * if it is a nointr packet, start it now
	 * (NO_INTR pkts are not queued in the startQ)
	 */
	if (sp->cmd_pkt.pkt_flags & FLAG_NOINTR) {
		EPRINTF("starting a nointr cmd\n");
		if ((esp->e_slots[slot] == 0) ||
		    (sp->cmd_flags & CFLAG_CMDPROXY)) {
			esp_runpoll(esp, slot, sp);
		} else {
			rval = TRAN_BUSY;
			esp->e_ncmds--;
#ifdef ESPDEBUG
			esp->e_totalcmds--;
#endif
#ifdef ESP_PERF
			esp_request_count--;
#endif
		}
		goto done;
	}

#ifdef NOTNOW
	/*
	 * reserve a tag, we may lose it and have to alloc in esp_startcmd
	 */
	if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
		sp->cmd_tag[1] = 0;
		(void) esp_alloc_tag(esp, sp, RESERVE_TAG);
	}
#endif


	/*
	 * accept the command:
	 * If no ready que and free slot, run cmd immediately.
	 * If no free slot, que up on ready que and initialize
	 * it if necessary.
	 *
	 * If FLAG_HEAD mode set, run cmd as soon as free slot
	 *  available.
	 */

#ifdef CHECK_TAGQ
	esp_check_tagQ(esp);
	ASSERT(esp->e_tcmds[slot] >= 0);
	ASSERT(esp->e_tcmds[slot] <= 256);
#endif
	/*
	 * queue up the command in the ready queue if this queue is non-empty
	 * or if we had a queue full condition
	 */
	if (esp->e_readyf[slot] || (sp->cmd_pkt.pkt_flags & FLAG_QUEHOLD)) {
		if ((sp->cmd_pkt.pkt_flags & FLAG_HEAD) ||
		    (sp->cmd_pkt.pkt_flags & FLAG_QUEHOLD)) {
			EPRINTF("que head/lock\n");
			sp->cmd_forw = esp->e_readyf[slot];
			esp->e_readyf[slot] = sp;
			if (esp->e_readyb[slot] == NULL) {
				esp->e_readyb[slot] = sp;
			}
			sp->cmd_pkt.pkt_flags &= ~FLAG_QUEHOLD;

			/*
			 * if this is a tagged cmd and ready queue is
			 * non-empty, we must have
			 * hit a queue full condition on the target
			 * HEAD of queue packets should not bounce back
			 */
		} else if (esp->e_readyf[slot] &&
			    (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) &&
			    (esp->e_tcmds[slot] >= esp->e_throttle[slot]) &&
			    (esp->e_throttle[slot] > 0) &&
			    (flag == TRAN_BUSY_OK) &&
			    ((sp->cmd_pkt.pkt_flags & FLAG_HEAD) == 0)) {
				IPRINTF2(
				    "transport busy, slot=%x, ncmds=%x\n",
				    slot, esp->e_ncmds);
				rval = TRAN_BUSY;
				esp->e_ncmds--;
#ifdef ESPDEBUG
				esp->e_totalcmds--;
#endif
#ifdef ESP_PERF
				esp_request_count--;
#endif
				goto done;
		} else {
			register struct scsi_cmd *dp = esp->e_readyb[slot];

			EPRINTF("que tail\n");
			ASSERT(dp != 0);

			esp->e_readyb[slot] = sp;
			sp->cmd_forw = NULL;
			dp->cmd_forw = sp;
		}

		/*
		 * just in case that the bus is free and we haven't
		 * been able to restart for some reason
		 * XXX this shouldn't really be necessary
		 */
		if ((esp->e_throttle[slot] == -1) &&
		    (esp->e_tcmds[slot] == 0)) {
			esp->e_throttle[slot] = CLEAR_THROTTLE;
		}
		if (esp->e_state == STATE_FREE && (esp->e_npolling == 0)) {
			(void) esp_ustart(esp, slot, NEW_CMD);
		}
	} else {
		/*
		 * Initialize queue and store cmd if busy right now.
		 * if there is an interrupt pending just queue the cmd
		 * if throttle is 0, we are delaying any cmds for this slot
		 */
		if ((esp->e_slots[slot]) || (esp->e_throttle[slot] == 0)) {
			EPRINTF2(
			    "cmd not started: e_slot=%x, throttle=%x\n",
			    esp->e_slots[slot], esp->e_throttle[slot]);
			goto queue_cmd;
		}

		n = esp->e_throttle[slot] - esp->e_tcmds[slot];
		if (n <= 0 && TAGGED(Tgt(sp))) {

			/* If tag queues empty, reset throttle */
			if (esp->e_tcmds[slot] == 0) {
				IPRINTF("reset throttle\n");
				esp->e_throttle[slot] = CLEAR_THROTTLE;
			} else {
				EPRINTF2(
				    "cmd not started: e_slot=%x, throttle=%x\n",
				    esp->e_slots[slot], esp->e_throttle[slot]);
				goto queue_cmd;
			}
		}


		/*
		 * Std slot que is empty, we can run cmd immediately.
		 */

		ASSERT(esp->e_slots[slot] == 0);

		/*
		 * Run the command (maybe).
		 * Okay- if this command is *not* a polling command,
		 * and we're not pending any polling commands, *and*
		 * the state is FREE, *then* we can start this command.
		 */
		if (esp->e_state == STATE_FREE && (esp->e_npolling == 0)) {
			EPRINTF("start cmd (maybe)\n");
			esp->e_cur_slot = slot;
			esp->e_slots[slot] = sp;
			(void) esp_startcmd(esp, sp);
		} else {
queue_cmd:
			EPRINTF("queue cmd\n");
			esp->e_readyf[slot] = esp->e_readyb[slot] = sp;
			sp->cmd_forw = NULL;
		}
	}

done:

#ifdef NOTNOW
	/*
	 * poll for interrupts except if we are aborting or resetting or
	 * cleaning up
	 * XXX this did not add to performance
	 */
	while ((esp->e_state <= ACTS_ENDVEC) && INTPENDING(esp)) {
		esp_start_int_pending++;
		espsvc(esp);
	}
#endif

	ASSERT(MUTEX_HELD(ESP_MUTEX));
	return (rval);
}


static int
esp_alloc_tag(register struct esp *esp, register struct scsi_cmd *sp,
	int flag)
{
	register struct t_slots *tag_slots;
	register u_char tag;
	int rval = 0;
	int target = Tgt(sp);
	int lun = Lun(sp);
	register short slot = (target * NLUNS_PER_TARGET) | lun;

	ASSERT(MUTEX_HELD(ESP_MUTEX));


	/*
	 * If tag queueing is off for this target or we're polling,
	 * disable tagged queueing.
	 */
	if (NOTAG(target) ||
		(esp_watchdog_running == 0) ||
		(sp->cmd_flags & CFLAG_CMDPROXY) ||
		(sp->cmd_pkt.pkt_flags	& (FLAG_NODISCON | FLAG_NOINTR))) {
		sp->cmd_pkt.pkt_flags &=  ~FLAG_TAGMASK;
		EPRINTF1("no tag for this command, slot=%x\n", slot);
		goto done;
	}


	/* Allocate tagged queue storage if not already done.  */
	tag_slots = esp->e_tagQ[slot];
	if ((int) tag_slots == NULL) {
		EPRINTF2("Target %d.%d allocating tag que\n",
		    target, Lun(sp));
		tag_slots = (struct t_slots *) kmem_zalloc(
			(unsigned) sizeof (struct t_slots), KM_NOSLEEP);
		if ((int) tag_slots == NULL) {
			/*
			 * Couldn't get space for tagged que.  Complain
			 * and disable tagged queueing.	 It beats
			 * dying...Seriously, this should not
			 * happen.
			 */
			esplog(esp, CE_WARN,
			    "Target %d.%d cannot alloc tag queue\n",
			    target, Lun(sp));
			esp->e_notag |= 1<<target;
			sp->cmd_pkt.pkt_flags &=  ~FLAG_TAGMASK;
			goto done;
		}
		esp->e_tagQ[slot] = tag_slots;
	}

	/* Allocate tag. */
	tag = (esp->e_tagQ[slot]->e_tags)++;
	if (esp->e_tagQ[slot]->e_tags >= NTAGS) {
		esp->e_tagQ[slot]->e_tags = 0;
	}
	EPRINTF1("tagged cmd, tag = %d\n", tag);


	/* Validate tag, should never fail. */
	if (tag_slots->t_slot[tag] != 0) {
		register int age, i;

		/*
		 * Check tag age.  If timeouts enabled and
		 * tag age greater than 1, print warning msg.
		 * If timeouts enabled and tag age greater than
		 * age limit, begin draining tag que to check for
		 * lost tag cmd.
		 */
		age = tag_slots->t_slot[tag]->cmd_age++;
		if (age >= scsi_tag_age_limit &&
		    tag_slots->t_slot[tag]->cmd_pkt.pkt_time) {
			IPRINTF2("tag %d in use, age= %d\n", tag, age);
			IPRINTF("draining tag queue\n");
			esp->e_throttle[slot] = -1;
		}

		/* If tag in use, scan until a free one is found. */
		for (i = 0; i < NTAGS; i++) {
			tag = (esp->e_tagQ[slot]->e_tags)++;
			if (!tag_slots->t_slot[tag]) {
				EPRINTF1("found free tag %d\n", tag);
				break;
			}
			EPRINTF1("found in use tag %d\n", tag);
		}

		/* If no free tags, we're in serious trouble. */
		if (tag_slots->t_slot[tag]) {
			esplog(esp, CE_WARN, "slot %x: All tags in use!!!\n",
				slot);
			rval = -1;
			goto done;
		}
	}

	/*
	 * Store assigned tag and tag queue type.  Note, in case
	 * of multiple choice, default to simple queue.
	 */
	sp->cmd_tag[1] = tag;
	switch (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
	case FLAG_STAG:
		EPRINTF1("simple que, tag= %d\n", tag);
		sp->cmd_tag[0] = MSG_SIMPLE_QTAG;
		break;
	case FLAG_HTAG:
		EPRINTF1("head of que, tag= %d\n", tag);
		sp->cmd_tag[0] = MSG_HEAD_QTAG;
		break;
	case FLAG_OTAG:
		EPRINTF1("ordered queue, tag= %d\n", tag);
		sp->cmd_tag[0] = MSG_ORDERED_QTAG;
		break;
	}

	if (flag == ALLOC_TAG) {
		tag_slots->t_slot[tag] =  sp;
		(esp->e_tcmds[slot])++;
	}

done:
	ASSERT(MUTEX_HELD(ESP_MUTEX));
	return (rval);
}


/*
 * esp_call_pkt_comp does sanity checking to ensure that we don't
 * call completion twice on the same packet or a packet that has been freed.
 * if there is a completion function specified, the packet is queued
 * up and it is left to the esp_callback thread to empty the queue at
 * a lower priority; note that there is one callback queue per esp
 */


static void
esp_call_pkt_comp(register struct esp *esp, register struct scsi_cmd *sp)
{
	register struct scsi_status *status =
	    (struct  scsi_status *) sp->cmd_pkt.pkt_scbp;

	ASSERT(sp != 0);

	ASSERT((sp->cmd_flags & CFLAG_COMPLETED) == 0);
	if (sp->cmd_flags & CFLAG_CMDARQ) {
		esp_complete_arq_pkt(esp, sp);
	} else if (sp->cmd_pkt.pkt_comp) {
		ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);
		ASSERT(esp->e_callback_thread != 0);
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT) {
			ASSERT(sp->cmd_flags & CFLAG_FINISHED);
		}
		sp->cmd_flags |= CFLAG_COMPLETED;
		if (sp->cmd_pkt.pkt_reason != CMD_CMPLT) {
			IPRINTF4(
			    "completion queued for %d.%d, reason=%x, stat=%x\n",
				Tgt(sp), Lun(sp), sp->cmd_pkt.pkt_reason,
				sp->cmd_pkt.pkt_statistics);
		} else {
			EPRINTF2("completion queued for %d.%dn",
				Tgt(sp), Lun(sp));
		}

		/*
		 * if there are no cmds left in the queues then we
		 * call the completion routine here
		 */
		mutex_enter (&esp->e_callback_mutex);
		if ((esp->e_ncmds == 0) ||
		    status->sts_chk || (esp->e_callback_thread == NULL) ||
		    (esp->e_callbackf == 0)) {
			mutex_exit (&esp->e_callback_mutex);
			mutex_exit (ESP_MUTEX);
			(*sp->cmd_pkt.pkt_comp)(sp);
			mutex_enter (ESP_MUTEX);
			return;
		}

		/*
		 * reset dslot to prevent checking all luns if we only probed
		 * them once
		 */
		if (esp->e_ncmds == 0) {
			esp->e_dslot = NLUNS_PER_TARGET;
		}

		/*
		 * append the packet or start a new queue
		 */
		if (esp->e_callbackf) {
			/*
			 * add to tail
			 */
			register struct scsi_cmd *dp = esp->e_callbackb;
			esp->e_callbackb = sp;
			sp->cmd_forw = NULL;
			dp->cmd_forw = sp;
		} else {
			/*
			 * start new queue
			 */
			esp->e_callbackf = esp->e_callbackb = sp;
			sp->cmd_forw = NULL;

			/*
			 * wakeup the callback thread
			 */
			cv_signal(&esp->e_callback_cv);
		}
		mutex_exit (&esp->e_callback_mutex);

	} else	{
		sp->cmd_flags |= CFLAG_COMPLETED;
		EPRINTF2("No completion routine for %x reason %x\n",
		    sp, sp->cmd_pkt.pkt_reason);
	}
}

/*
 * this is the function executed by the callback thread; it
 * empties the callback queue by calling the completion function of each
 * packet; note the release of the mutex before
 * calling the completion function
 * the cv_wait is at the end of the loop because by the time this thread
 * comes alive, there is already work to do.
 */
static void
esp_callback(register struct esp *esp)
{
	register struct scsi_cmd *sp;
#ifdef TRACE
	int n = 0;
#endif

	mutex_enter (&esp->e_callback_mutex);

	for (;;) {
		TRACE_0(TR_FAC_SCSI, TR_ESP_CALLBACK_START,
			"esp_callback start");
		while (esp->e_callbackf) {
			sp = esp->e_callbackf;
			esp->e_callbackf = sp->cmd_forw;
			if (esp->e_callbackb == sp) {
				esp->e_callbackb = NULL;
			}
			ASSERT (sp->cmd_pkt.pkt_comp != 0);
			mutex_exit (&esp->e_callback_mutex);
			(*sp->cmd_pkt.pkt_comp)(sp);
			mutex_enter (&esp->e_callback_mutex);
#ifdef TRACE
			n++;
#endif
		}
		TRACE_1(TR_FAC_SCSI, TR_ESP_CALLBACK_END,
			"esp_callback end (%d)", n);
		cv_wait(&esp->e_callback_cv, &esp->e_callback_mutex);
	}
}


/*
 * create a thread that performs the callbacks and init associated cv and mutex
 *
 * XXX: selection of priority is a little hard; jre suggest max - 2
 */
static int
esp_create_callback_thread(struct esp *esp)
{
	register kthread_t *t;

	if (esp->e_callback_thread != NULL) {
		return (0);
	}

	t = thread_create((caddr_t) NULL, 0, esp_callback,
		(caddr_t) esp, 0, &p0, TS_RUN, v.v_maxsyspri - 20);

	if (t == NULL) {
		return (-1);
	}
	esp->e_callback_thread = t;

	cv_init(&esp->e_callback_cv, "esp_callback_cv", CV_DRIVER, NULL);
	mutex_init(&esp->e_callback_mutex, "esp_callback_mutex", MUTEX_DRIVER,
		esp->e_lkarg);
	return (0);
}


/*
 * mark all packets on our side
 */
#define	MARK_PKT(sp, reason, stat)\
	if (sp->cmd_pkt.pkt_reason == CMD_CMPLT) {\
		sp->cmd_pkt.pkt_reason = reason; \
	} \
	sp->cmd_pkt.pkt_statistics |= stat;


#define	COMPLETE_PKT(sp, reason, stat) \
	MARK_PKT(sp, reason, stat); \
	esp_call_pkt_comp(esp, sp)


static void
esp_mark_packets(struct esp *esp, int slot, u_char reason, u_long stat)
{
	struct scsi_cmd *sp;

	if ((sp = esp->e_slots[slot]) != 0) {
		MARK_PKT(sp, reason, stat);
	}
	sp = esp->e_readyf[slot];
	while (sp != 0) {
		MARK_PKT(sp, reason, stat);
		sp = sp->cmd_forw;
	}


	if (esp->e_tcmds[slot]) {
		int n = 0;
		int tag;

		for (tag = 0; tag < NTAGS; tag++) {
			if ((sp = esp->e_tagQ[slot]->t_slot[tag]) != 0) {
				MARK_PKT(sp, reason, stat);
				n++;
			}
		}
		ASSERT(esp->e_tcmds[slot] == n);
	}
}


/*
 * esp_abort: abort a current cmd or all cmds for a target
 */

#ifdef ESPDEBUG
int esp_abort_con_success = 0;
int esp_abort_tag_con_success = 0;
int esp_abort_disc_success = 0;
int esp_abort_tag_disc_success = 0;
int esp_reset_con_success = 0;
int esp_reset_disc_success = 0;
int esp_reset_disc2_success = 0;
#endif


static int
esp_abort(struct scsi_address *ap, struct scsi_pkt *pkt)
{
	register struct esp *esp = (struct esp *) ap->a_cookie;
	register int rval;

	IPRINTF2("esp_abort: target %d.%d\n", ap->a_target, ap->a_lun);

	mutex_enter (ESP_MUTEX);
	if (esp->e_in_esp_poll == 0) {
		INTS_OFF (esp);
	}
	rval =	_esp_abort(ap, pkt);
	ESP_CHECK_STARTQ(esp);
	if (esp->e_in_esp_poll == 0) {
		INTS_ON (esp);
	}
	mutex_exit (ESP_MUTEX);

	return (rval);
}


/*
 * _esp_abort assumes that we already have the mutex
 *
 * aborts and resets got very complicated because a target driver may
 * call scsi_reset/abort while we are cleaning up the queues (ie. calling
 * the completion routines of all packets). In other words, _esp_abort may
 * eventually call itself or esp_reset.
 * another complication is that we try to preserve some order in completing
 * packets
 */
static int
_esp_abort(struct scsi_address *ap, struct scsi_pkt *pkt)
{
	register struct esp *esp = (struct esp *) ap->a_cookie;
	register struct scsi_cmd *sp = (struct scsi_cmd *) pkt;
	register int rval = FALSE;
	register short slot = (ap->a_target * NLUNS_PER_TARGET) | ap->a_lun;
	struct scsi_cmd *cur_sp = esp->e_slots[slot];
	int	tcmds = esp->e_tcmds[slot];
	int	abort_all = (sp == 0);
	int	abort_msg;
#ifdef PUT_ON_HOLD
	struct scsi_cmd *on_holdf = esp->e_on_holdf[slot];
#endif /* PUT_ON_HOLD */

	ASSERT(MUTEX_HELD(ESP_MUTEX));
	IPRINTF2("esp_abort for slot %x, sp=%x\n", slot, sp);

#ifdef PUT_ON_HOLD
	/*
	 * we don't want to be disturbed by changing ready list and tagQ
	 * so we hold off new cmds
	 * if there is already an on_holdQ, we are currently aborting or
	 * resetting
	 */
	if (esp->e_put_on_hold++) {
		if (abort_all) {
			/*
			 * if we aborting all cmds then zero hold Q
			 * we call completion later to preserve some order
			 */
			esp->e_on_holdf[slot] = (struct scsi_cmd *) NULL;
			esp->e_on_holdb[slot] = (struct scsi_cmd *) NULL;
		/*
		 * if we aborting a specific cmd, check first if it is
		 * still on hold
		 */
		} else if (esp_abort_on_hold_cmd(esp, sp, slot)) {
			rval = TRUE;
			goto done;
		}
	}
#endif /* PUT_ON_HOLD */

	/*
	 *   If no specific command was passed, all cmds here will be aborted
	 *
	 *   If a specific command was passed as an argument (to be aborted)
	 *   only the specified command will be aborted
	 *
	 *   Cases considered here:
	 *	The command is currently selecting; we cannot abort now
	 *	The command does not exist here.
	 *	The command exists here, but hasn't been started yet.
	 *	The command is currently active and connected; send abort msg
	 *	The command is currently active and disconnected; send
	 *	   proxy abort msg
	 */

	if (abort_all) {

		IPRINTF2("aborting all commands for %d.%d\n",
		    ap->a_target, ap->a_lun);

		abort_msg = MSG_ABORT;
		sp = cur_sp;

		/*
		 * no command exist?
		 */
		if (sp == (struct scsi_cmd *) 0 && tcmds == 0) {
			IPRINTF("nothing to abort\n");
			rval = TRUE;
			goto done;
		}


		/*
		 * no active command exists but there are disconnected
		 * tagged cmds?
		 */
		if ((sp	 == (struct scsi_cmd *) 0) && tcmds) {
			IPRINTF("aborting disconnected tagged cmds\n");
			rval = esp_abort_disconnected_cmd(esp, ap,
			    (struct scsi_cmd *) 0, abort_msg);
			goto done;
		}
		/*
		 * the other cases are handled below
		 * sp now points to the currently active command
		 */

	} else if (sp && (TAGGED(ap->a_target))) {
		IPRINTF2("aborting one tagged command for %d.%d\n",
		    ap->a_target, ap->a_lun);
		abort_msg = MSG_ABORT_TAG;

	} else if (sp) {
		IPRINTF2("aborting one non-tagged command for %d.%d\n",
		    ap->a_target, ap->a_lun);
		abort_msg = MSG_ABORT;
	}


	ASSERT(sp != 0);

	/*
	 * the command has been started but selection did not complete;
	 * We cannot abort at this point
	 */

	if (esp->e_state != STATE_FREE && esp->e_cur_slot == slot &&
	    sp->cmd_pkt.pkt_state == 0) {
		IPRINTF("cannot abort a cmd during selection\n");
		goto exit;

	/*
	 * the command has not been started yet
	 */

	} else if (sp->cmd_pkt.pkt_state == 0) {
		ASSERT(esp->e_slots[slot] == 0);
		if (abort_all == 0) {
			IPRINTF("aborting ready cmd\n");
			rval = esp_abort_ready_cmd(esp, sp, slot);
		} else {
			rval = TRUE;  /* abort all below */
		}

	/*
	 * the command is active and connected
	 */
	} else	if (esp->e_state != STATE_FREE && esp->e_cur_slot == slot) {
		IPRINTF("aborting a connected command\n");
		rval = esp_abort_connected_cmd(esp, sp, abort_msg);

	/*
	 * the command is disconnected but another command may be currently
	 * connected
	 */
	} else {
		IPRINTF("aborting a disconnected command\n");
		rval = esp_abort_disconnected_cmd(esp, ap, sp, abort_msg);
	}

done:
	if (abort_all && rval) {
		/*
		 * mark all commands here as aborted
		 * abort msg has been accepted, now cleanup queues;
		 */
		esp_mark_packets(esp, slot, CMD_ABORTED, STAT_ABORTED);
		esp_flush_tagQ(esp, slot);
		esp_flush_readyQ(esp, slot);
#ifdef PUT_ON_HOLD
		esp_flush_on_holdQ(esp, slot, on_holdf, CMD_ABORTED,
		    STAT_ABORTED);
#endif /* PUT_ON_HOLD */
	}

exit:
#ifdef PUT_ON_HOLD
	if (--esp->e_put_on_hold == 0) {
		/*
		 * we need to check all on_holdQs in case a target driver
		 * resubmitted for a different slot
		 */
		esp_restart_on_holdQ(esp);
		if (esp->e_state == STATE_FREE) {
			(void) esp_ustart(esp, slot, NEW_CMD);
		}
	}
#endif /* PUT_ON_HOLD */

	IPRINTF1("_esp_abort exit: npolling=%x\n", esp->e_npolling);
	ASSERT(MUTEX_HELD(ESP_MUTEX));

	return (rval);
}



#ifdef PUT_ON_HOLD
/*
 * empty the on_holdQ which accumulated while we were aborting/resetting
 * XXX this queue has become somewhat redundant since introducing the
 * startQ
 */
static void
esp_restart_on_holdQ(struct esp *esp)
{
	int slot = 0;
	int d_slot = esp->e_dslot;
	struct scsi_cmd *sp;
	struct scsi_cmd *nsp;
	int save_state = esp->e_state;

	if (esp->e_put_on_hold) {
		return;
	}

	New_state(esp, ACTS_FROZEN);

	do {
		sp = esp->e_on_holdf[slot];
		esp->e_on_holdf[slot] = esp->e_on_holdb[slot] = NULL;
		while (sp) {
			ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);
			nsp = sp->cmd_forw;
			(void) _esp_start(esp, sp, NO_TRAN_BUSY);
			sp = nsp;
		}
		slot = NEXTSLOT(slot, d_slot);
	} while (slot != 0);

	New_state(esp, save_state);
}

/*
 * flush entire on_hold queue
 */
static void
esp_flush_on_holdQ(struct esp *esp, int slot, struct scsi_cmd *on_holdf,
    u_char reason, u_long stat)
{
	struct scsi_cmd *sp, *nsp;

	if (on_holdf == 0) {
		return;
	}

	IPRINTF1("flushing entire on hold queue, slot=%x\n", slot);

	sp = on_holdf;

	while (sp != 0) {
		/*
		 * save the forward pointer before calling the completion
		 * routine
		 */
		nsp = sp->cmd_forw;
		ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);
		ASSERT(Tgt(sp) == slot/NLUNS_PER_TARGET);
		COMPLETE_PKT(sp, reason, stat);
		sp = nsp;
	}
	EPRINTF2("ncmds = %x, ndisc=%x\n", esp->e_ncmds, esp->e_ndisc);
}


/*
 * check if a cmd is on hold Q and abort it
 */
static int
esp_abort_on_hold_cmd(struct esp *esp, struct scsi_cmd *sp, int slot)
{
	struct scsi_cmd *ssp, *psp;

	if (esp->e_on_holdf[slot] == (struct scsi_cmd *) NULL ||
	    sp == (struct scsi_cmd *) NULL) {
		return (FALSE);
	}
	for (psp = ssp = esp->e_on_holdf[slot]; ssp != (struct scsi_cmd *) 0;
	    psp = ssp, ssp->cmd_forw) {
		if (ssp == sp) {
			break;
		}
	}

	if (ssp == 0) {
		return (FALSE);
	}

	IPRINTF2 ("aborting %d.%d (on hold)\n", Tgt(sp), Lun(sp));

	if (psp == esp->e_on_holdf[slot]) {
		esp->e_on_holdf[slot] = sp->cmd_forw;
		if (esp->e_on_holdb[slot] == sp) {
			esp->e_on_holdb[slot] = (struct scsi_cmd *) NULL;
		}
	} else {
		psp->cmd_forw = sp->cmd_forw;
	}
	if (esp->e_on_holdb[slot] == sp) {
		esp->e_on_holdb[slot] =
		    (psp == esp->e_on_holdf[slot]) ? NULL : psp;
	}
	ASSERT(Tgt(sp) == slot/NLUNS_PER_TARGET);
	COMPLETE_PKT(sp, CMD_ABORTED, STAT_ABORTED);
	return (TRUE);
}
#endif /* PUT_ON_HOLD */


/*
 * delete specified packet from the ready queue
 */
static int
esp_abort_ready_cmd(struct esp *esp, struct scsi_cmd *sp, int slot)
{
	struct scsi_cmd *ssp, *psp;

	/*
	 * command has not been started yet and is still in the ready queue
	 */
	IPRINTF2 ("aborting %d.%d (not yet started)\n", Tgt(sp), Lun(sp));
	ASSERT(esp->e_readyf[slot] != 0);
	ASSERT(esp->e_ncmds > 0);

	if (sp == 0) {
		/* should not happen */
		return (FALSE);
	}

	/*
	 * find packet on the ready queue and remove it
	 */
	for (psp = ssp = esp->e_readyf[slot]; ssp != (struct scsi_cmd *) 0;
	    psp = ssp, ssp->cmd_forw) {
		if (ssp == sp) {
			break;
		}
	}

	if (ssp == 0) {
		/* should not happen */
		return (FALSE);
	}
	if (psp == esp->e_readyf[slot]) {
		esp->e_readyf[slot] = sp->cmd_forw;
		if (esp->e_readyb[slot] == sp) {
			esp->e_readyb[slot] = (struct scsi_cmd *) NULL;
		}
	} else {
		psp->cmd_forw = sp->cmd_forw;
	}
	if (esp->e_readyb[slot] == sp) {
		esp->e_readyb[slot] =
		    (psp == esp->e_readyf[slot]) ? NULL : psp;
	}
	esp->e_ncmds--;
	ASSERT(Tgt(sp) == slot/NLUNS_PER_TARGET);
	COMPLETE_PKT(sp, CMD_ABORTED, STAT_ABORTED);
	return (TRUE);
}


/*
 * cleanup cmds in ready queue
 */
static void
esp_flush_readyQ(struct esp *esp, int slot)
{
	struct scsi_cmd *sp, *nsp;

	if (esp->e_readyf[slot] == 0) {
		return;
	}

	IPRINTF1("flushing ready queue, slot=%x\n", slot);
	ASSERT(esp->e_ncmds > 0);

	sp = esp->e_readyf[slot];
	esp->e_readyf[slot] = esp->e_readyb[slot] = (struct scsi_cmd *) NULL;

	while (sp != 0) {
		/*
		 * save the forward pointer before calling the completion
		 * routine
		 */
		nsp = sp->cmd_forw;
		ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);
		ASSERT(Tgt(sp) == slot/NLUNS_PER_TARGET);
		esp->e_ncmds--;
		esp_call_pkt_comp(esp, sp);
		sp = nsp;
	}
	EPRINTF2("ncmds = %x, ndisc=%x\n", esp->e_ncmds, esp->e_ndisc);
}


/*
 * cleanup the tag queue
 * preserve some order by starting with the oldest tag
 */
static void
esp_flush_tagQ(struct esp *esp, int slot)
{
	int tag, starttag;
	struct scsi_cmd *sp;
	struct t_slots *tagque = esp->e_tagQ[slot];


	if (esp->e_tcmds[slot] == 0) {
		/*
		 * is there a non-tagged cmd?
		 */
		if ((sp = esp->e_slots[slot]) != 0) {
			ASSERT(Tgt(sp) == slot/NLUNS_PER_TARGET);
			esp_flush_cmd(esp, sp, 0, 0);
		}
		return;
	}

	ASSERT(esp->e_ncmds > 0);
	IPRINTF2("flushing entire tag queue, slot=%x, tcmds=%x\n",
	    slot, esp->e_tcmds[slot]);

#ifdef ESPDEBUG
	{
		int n = 0;
		for (tag = 0; tag < NTAGS; tag++) {
			if ((sp = tagque->t_slot[tag]) != 0) {
				n++;
				ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);
				if (sp->cmd_pkt.pkt_reason == CMD_CMPLT) {
					if ((sp->cmd_flags & CFLAG_FINISHED) ==
					    0) {
						debug_enter("esp_flush_tagQ");
					}
				}
			}
		}
		ASSERT(esp->e_tcmds[slot] == n);
	}
#endif

	tag = starttag = esp->e_tagQ[slot]->e_tags;

	do {
		if ((sp = tagque->t_slot[tag]) != 0) {
			esp_flush_cmd(esp, sp, 0, 0);
		}
		tag = (tag + 1) % NTAGS;
	} while (tag != starttag);

	ASSERT(esp->e_tcmds[slot] == 0);
	EPRINTF2("ncmds = %x, ndisc=%x\n", esp->e_ncmds, esp->e_ndisc);
}

/*
 * cleanup one active command
 */
static void
esp_flush_cmd(struct esp *esp, struct scsi_cmd *sp, u_char reason,
    u_long  stat)
{
	register short slot = (Tgt(sp) * NLUNS_PER_TARGET) | Lun(sp);

	ASSERT(esp->e_ncmds > 0);
	ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);


	esp->e_ncmds--;
	if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
		ASSERT(sp == esp->e_tagQ[slot]->t_slot[sp->cmd_tag[1]]);
		(esp->e_tcmds[slot])--;
		esp->e_tagQ[slot]->t_slot[sp->cmd_tag[1]] =
		    (struct scsi_cmd *) NULL;
	}
	if (sp->cmd_flags & CFLAG_CMDDISC)
		esp->e_ndisc--;

	if (esp->e_slots[slot] == sp) {
		esp->e_slots[slot] = (struct scsi_cmd *) NULL;
	}
	COMPLETE_PKT(sp, reason, stat);

	EPRINTF2("ncmds = %x, ndisc=%x\n", esp->e_ncmds, esp->e_ndisc);
}

/*
 * abort a connected command by sending an abort msg
 */
static int
esp_abort_connected_cmd(struct esp *esp, struct scsi_cmd *sp, u_char  msg)
{
	int flag = sp->cmd_pkt.pkt_flags & FLAG_NOINTR;
	void (*savec)() = sp->cmd_pkt.pkt_comp;
	int i;
	volatile struct dmaga *dmar = esp->e_dma;

	IPRINTF2 ("Sending abort message to connected %d.%d\n",
	    Tgt(sp), Lun(sp));

	esp->e_npolling++;
	esp->e_abort = 0;
	esp->e_omsglen = 1;
	esp->e_cur_msgout[0] = msg;
	sp->cmd_pkt.pkt_comp = 0;
	sp->cmd_pkt.pkt_flags |=  FLAG_NOINTR;

	/*
	 * this should avoid bus timeouts and watchdog resets
	 */
	if (dmar->dmaga_csr & DMAGA_ENDVMA) {
		dmar->dmaga_csr &= ~DMAGA_ENDVMA;
		Esp_cmd(esp, CMD_SET_ATN);
		dmar->dmaga_csr |= DMAGA_ENDVMA;
	} else {
		Esp_cmd(esp, CMD_SET_ATN);
	}

	/*
	 * limit the time we are prepared to wait for completion
	 */
	for (i = 0; (i < SHORT_POLL_TIMEOUT) && esp->e_npolling; i += 100) {
		if (esp_dopoll(esp, SHORT_POLL_TIMEOUT)) {
			if (esp->e_abort)
				break;
			/*
			 * leave for others to clean up
			 */
			IPRINTF2("target %d.%d did not abort\n",
				Tgt(sp), Lun(sp));
			sp->cmd_pkt.pkt_comp  = savec;
			if (flag == 0)
				sp->cmd_pkt.pkt_flags &=  ~FLAG_NOINTR;
			esp->e_npolling--;
			return (FALSE);
		}
		if (esp->e_abort)
			break;
		drv_usecwait(100);
	}

	/*
	 * now check if the msg was taken
	 * e_abort is set in esp_handle_msg_out_done when the abort
	 * msg has actually gone out (ie. msg out phase occurred
	 */
	sp->cmd_pkt.pkt_comp  = savec;
	if (flag == 0)
		sp->cmd_pkt.pkt_flags &=  ~FLAG_NOINTR;
	if (esp->e_abort && (sp->cmd_flags & CFLAG_COMPLETED)) {
		IPRINTF2("target %d.%d aborted\n",
			Tgt(sp), Lun(sp));
		sp->cmd_flags &= ~CFLAG_COMPLETED;
		COMPLETE_PKT(sp, CMD_ABORTED, STAT_ABORTED);
#ifdef ESPDEBUG
		if (msg == MSG_ABORT) {
			esp_abort_con_success++;
		} else if (msg == MSG_ABORT_TAG) {
			esp_abort_tag_con_success++;
		}
#endif
		esp->e_abort = 0;
		return (TRUE);
	} else {
		IPRINTF2("target %d.%d did not abort\n",
			Tgt(sp), Lun(sp));
		/*
		 * the command probably completed
		 * but the original completion function was not called,
		 * so  do it here
		 */
		if (sp->cmd_flags & CFLAG_COMPLETED) {
			sp->cmd_flags &= ~CFLAG_COMPLETED;
			esp_call_pkt_comp(esp, sp);
		}
	}
	return (FALSE);
}


/*
 * abort a disconnected command; if it is a tagged command, we need
 * to include the tag
 */

static int
esp_abort_disconnected_cmd(struct esp *esp, struct scsi_address *ap,
    struct scsi_cmd *sp, u_char msg)
{
	/*
	 * Now deal with the harder case. We have a valid sp for the
	 * active command at this nexus
	 *
	 * In this case, the command is active but disconnected
	 */
	auto struct scsi_cmd local;
	int target = ap->a_target;
	int slot = target * NLUNS_PER_TARGET | ap->a_lun;
	struct scsi_cmd *savesp = sp;
	void (*savec)();

	/*
	 * if reset delay is active, we cannot start a selection
	 */
	if (esp->e_reset_delay[target] != 0) {
		return (FALSE);
	}

	if (TAGGED(target) && (msg == MSG_ABORT)){
		sp = &local;
		esp_makeproxy_cmd(sp, ap, 1, msg);

	} else if (sp) {
		if (TAGGED(target) && (msg == MSG_ABORT_TAG)){
			int tag = sp->cmd_tag[1];
			ASSERT(sp == esp->e_tagQ[slot]->t_slot[tag]);
			sp = &local;
			esp_makeproxy_cmd(sp, ap, 3, MSG_HEAD_QTAG, tag, msg);

		} else if (NOTAG(target) && (msg == MSG_ABORT)){
			sp = &local;
			esp_makeproxy_cmd(sp, ap, 1, msg);

		} else {
			return (FALSE);
		}
	} else {
		return (FALSE);
	}


	IPRINTF2 ("Sending proxy abort message to %d.%d\n",
	    ap->a_target, ap->a_lun);

	if (savesp) {
		savec = savesp->cmd_pkt.pkt_comp;
		savesp->cmd_pkt.pkt_comp = 0;
	}

	sp->cmd_flags &= ~CFLAG_TRANFLAG;
	if (_esp_start(esp, sp, TRAN_BUSY_OK) == TRAN_ACCEPT &&
	    sp->cmd_pkt.pkt_reason == CMD_CMPLT &&
	    sp->cmd_cdb[ESP_PROXY_RESULT] == TRUE) {
		IPRINTF2 ("Proxy abort succeeded for %d.%d\n",
		    ap->a_target, ap->a_lun);
		/*
		 * the abort may have been successful but the cmd completed
		 * before the abort went out?
		 */
		if (savesp) {
			savesp->cmd_pkt.pkt_comp = savec;
			if (savesp->cmd_flags & CFLAG_COMPLETED) {
				IPRINTF("cmd cmplt before being aborted\n");
				savesp->cmd_flags &= ~CFLAG_COMPLETED;
				esp_call_pkt_comp(esp, savesp);
			} else {
				esp_flush_cmd(esp, savesp, CMD_ABORTED,
				    STAT_ABORTED);
			}
		}
#ifdef ESPDEBUG
		if (msg == MSG_ABORT) {
			esp_abort_disc_success++;
		} else if (msg == MSG_ABORT_TAG) {
			esp_abort_tag_disc_success++;
		}
#endif
		return (TRUE);
	} else {
		IPRINTF2 ("Proxy abort failed for %d.%d\n",
		    ap->a_target, ap->a_lun);
		if (esp->e_slots[slot] == &local) {
			esp->e_slots[slot] = 0;
		}
		if (savesp) {
			savesp->cmd_pkt.pkt_comp = savec;
			/*
			 * did the cmd complete anyway?
			 */
			if (savesp->cmd_flags & CFLAG_COMPLETED) {
				savesp->cmd_flags &= ~CFLAG_COMPLETED;
				esp_call_pkt_comp(esp, savesp);
			} else	if (NOTAG(target)) {
				esp->e_slots[slot] = savesp;
			}
		}
		return (FALSE);
	}
}

/*
 * reset handling
 */

static int
esp_reset(struct scsi_address *ap, int level)
{
	struct esp *esp = (struct esp *) ap->a_cookie;
	register rval;

	IPRINTF3("esp_reset: target %d.%d, level %d\n",
		ap->a_target, ap->a_lun, level);

	mutex_enter (ESP_MUTEX);
	if (esp->e_in_esp_poll == 0) {
		INTS_OFF (esp);
	}
	rval = _esp_reset(ap, level);
	ESP_CHECK_STARTQ(esp);
	if (esp->e_in_esp_poll == 0) {
		INTS_ON (esp);
	}
	mutex_exit (ESP_MUTEX);

	return (rval);
}


/*
 * _esp_reset assumes that we have already entered the mutex
 */
static int
_esp_reset(struct scsi_address *ap, int level)
{
	register rval = FALSE;
	struct esp *esp = (struct esp *) ap->a_cookie;
	short slot = (ap->a_target * NLUNS_PER_TARGET) | ap->a_lun;

	ASSERT(MUTEX_HELD(ESP_MUTEX));

	IPRINTF2("esp_reset for slot %x, level=%x\n", slot, level);

	/*
	 * if we are dumping after a panic, then the watchdog may not be
	 * running
	 */
	if (panicstr) {
		esp_watchdog_running = 0;
	}

	if (level == RESET_ALL) {
		/*
		 * We know that esp_reset_bus() returns ACTION_RETURN.
		 */

		(void) esp_reset_bus(esp);

		/*
		 * Now call esp_dopoll() to field the reset interrupt
		 * which will than call esp_reset_recovery which will
		 * call completion for all commands.
		 *
		 * XXX: mark that we are in 'polling' mode so that
		 * XXX: esp_reset_recovery just returns up to esp_dopoll()
		 * XXX: with state == STATE_FREE. Gross, but esp_reset_recovery
		 * XXX: will clear the e_npolling flag, but remember that
		 * XXX: we were in 'polling' mode and just return ACTION_RETURN
		 *
		 */

		esp->e_npolling++;

		if (esp_dopoll(esp, POLL_TIMEOUT)) {
			esplog(esp, CE_WARN, "reset scsi bus failed");
		} else {
			rval = TRUE;
		}
	} else {
		struct scsi_cmd *cur_sp = esp->e_slots[slot];

		/*
		 * if reset delay active we cannot  access the target
		 */
		if (esp->e_reset_delay[ap->a_target]) {
			goto exit;
		}

#ifdef PUT_ON_HOLD
		/*
		 * we don't want to be disturbed
		 */
		esp->e_put_on_hold++;
#endif /* PUT_ON_HOLD */

		if (esp->e_slots[slot] == 0 && esp->e_npolling == 0) {
			/*
			 * no command is active for this target (non-tagged)
			 * or all cmds are disconnected (tagged)
			 */
			auto struct scsi_cmd local;
			register struct scsi_cmd *sp = &local;

			IPRINTF2 (
			    "Sending proxy reset message to %d.%d\n",
			    ap->a_target, ap->a_lun);

			esp_makeproxy_cmd(sp, ap, 1, MSG_DEVICE_RESET);
			if (_esp_start(esp, sp, TRAN_BUSY_OK) == TRAN_ACCEPT &&
			    sp->cmd_pkt.pkt_reason == CMD_CMPLT &&
			    sp->cmd_cdb[ESP_PROXY_RESULT] == TRUE) {
				IPRINTF2 ("proxy reset of %d.%d ok\n",
				    ap->a_target, ap->a_lun);
#ifdef ESPDEBUG
				esp_reset_disc_success++;
#endif
				rval = TRUE;
			} else {
				if (esp->e_slots[slot] == &local) {
					esp->e_slots[slot] =
					    (struct scsi_cmd *) NULL;
				}
			}

		/*
		 * is the non-tagged target currently disconnected?
		 */
		} else if (cur_sp && esp->e_npolling == 0 &&
		    (cur_sp->cmd_flags & CFLAG_CMDDISC) &&
		    (esp->e_cur_slot != slot) && NOTAG(ap->a_target)) {
			rval = esp_reset_disconnected_cmd(esp, ap, slot);

		/*
		 * is the target currently connected?
		 */
		} else if (esp->e_state != STATE_FREE &&
		    esp->e_cur_slot == slot && esp->e_npolling == 0) {
			rval = esp_reset_connected_cmd(esp, ap, slot);
		}

		/*
		 * cleanup if reset was successful
		 */
		if (rval == TRUE) {
			esp_reset_cleanup(esp, cur_sp, slot);
		} else {
			IPRINTF1("esp_reset failed for slot %x\n", slot);
		}

#ifdef PUT_ON_HOLD
		if (--(esp->e_put_on_hold) == 0) {
			esp_restart_on_holdQ(esp);

			/*
			 * if the reset failed, attempt to start new cmds
			 */
			if ((rval == FALSE) && (esp->e_state == STATE_FREE)) {
				(void) esp_ustart(esp, slot, NEW_CMD);
			}
		}
#endif /* PUT_ON_HOLD */
	}

exit:
	ASSERT(MUTEX_HELD(ESP_MUTEX));
	return (rval);
}

/*
 * reset delay is now handled by a separate watchdog; this ensures that
 * regardless of scsi_watchdog_tick, the reset delay will not change
 */
static int esp_reset_watch;
#define	ESP_WATCH_RESET_DELAY_TICK 1

static void
esp_start_watch_reset_delay()
{
	if (esp_reset_watch == 0) {
		esp_reset_watch = timeout (esp_watch_reset_delay, (caddr_t) 0,
		    drv_usectohz((clock_t)
		    ESP_WATCH_RESET_DELAY_TICK * 1000000));
	}
}

/*ARGSUSED*/
static void
esp_watch_reset_delay(caddr_t arg)
{
	struct esp *esp;
	int not_done = 0;

	for (esp = esp_softc; esp != (struct esp *) NULL; esp = esp->e_next) {
		if (esp->e_tran.tran_start == 0) {
			continue;
		}
		mutex_enter (ESP_MUTEX);
		INTS_OFF(esp);
		not_done += esp_watch_reset_delay_subr(esp);
		ESP_CHECK_STARTQ(esp);
		INTS_ON (esp);
		mutex_exit (ESP_MUTEX);
	}
	esp_reset_watch = 0;
	if (not_done) {
		EPRINTF("\trestart watch reset delay\n");
		esp_start_watch_reset_delay();
	} else {
		EPRINTF("\tno more reset delay watching\n");
	}
}


static int
esp_watch_reset_delay_subr(register struct esp *esp)
{
	register short slot, s;
	register int d = ((esp->e_dslot == 0)? 1 : esp->e_dslot);
	int start_slot = -1;
	int done = 0;

	for (slot = 0; slot < (NTARGETS*NLUNS_PER_TARGET); slot += d)  {

		/*
		 * check if a reset delay is active; if so clear throttle
		 * which will unleash the cmds in the ready Q
		 */
		s = slot/NLUNS_PER_TARGET;
		if (esp->e_reset_delay[s] != 0) {
			esp->e_reset_delay[s] -= ESP_WATCH_RESET_DELAY_TICK;
			if (esp->e_reset_delay[s] <= 0) {
				int i;

				/*
				 * clear throttle for all luns on  this target
				 */
				esp->e_reset_delay[s] = 0;
				for (i = slot;
				    i < (slot + NLUNS_PER_TARGET); i++) {
					/*
					 * XXX low risk fix for 1103713
					 * XXX real fix in next release 
					 */
					if (i >= (NTARGETS*NLUNS_PER_TARGET)) {
						break;
					}
					esp->e_throttle[i] = CLEAR_THROTTLE;
				}
				IPRINTF1("reset delay completed, slot=%x\n",
				    slot);
				if (start_slot == -1) {
					start_slot = slot;
				}
			} else {
				done = -1;
			}
		}
	}

	/*
	 * start a cmd if a reset delay expired
	 */
	if (start_slot != -1 && esp->e_state == STATE_FREE) {
		(void) esp_ustart(esp, start_slot, NEW_CMD);
	}
	return (done);
}


static void
esp_reset_cleanup(struct esp *esp, struct scsi_cmd *cur_sp, int slot)
{
	/*
	 * reset msg has been accepted, now cleanup queues;
	 * for all luns of this target
	 */
	int start, end;
	int i, s = slot / NLUNS_PER_TARGET;
#ifdef PUT_ON_HOLD
	auto struct scsi_cmd *on_holdf[NLUNS_PER_TARGET];
#endif /* PUT_ON_HOLD */

	IPRINTF1("esp_reset_cleanup: slot %x\n", slot);

	/*
	 * save on_hold queue ptrs and then clear pointers so
	 * new cmds do not get appended to the old ones
	 */
	if (esp->e_dslot == 1) {
		start = slot & ~(NLUNS_PER_TARGET-1);
		end = start + NLUNS_PER_TARGET;
#ifdef PUT_ON_HOLD
		bcopy((caddr_t) &esp->e_on_holdf[start], (caddr_t) on_holdf,
		    (sizeof (struct scsi_cmd *)) * NLUNS_PER_TARGET);
		bzero((caddr_t) &esp->e_on_holdf[start],
		    (sizeof (struct scsi_cmd *)) * NLUNS_PER_TARGET);
		bzero((caddr_t) &esp->e_on_holdb[start],
		    (sizeof (struct scsi_cmd *)) * NLUNS_PER_TARGET);
#endif /* PUT_ON_HOLD */
	} else {
		/*
		 * no luns are active for this target
		 */
		start = slot;
		end = slot + 1;
#ifdef PUT_ON_HOLD
		on_holdf[0] = esp->e_on_holdf[slot];
		esp->e_on_holdf[slot] = esp->e_on_holdb[slot] =
		    (struct scsi_cmd *) NULL;
#endif /* PUT_ON_HOLD */
	}

	/*
	 * if the watchdog is running
	 * set up a reset delay for this target
	 * a throttle of 0 forces all new requests into the
	 * ready Q
	 * if the watchdog is not running then delay here
	 */
	if (esp_watchdog_running) {
		esp->e_reset_delay[s] = (char) scsi_reset_delay;
		esp_start_watch_reset_delay();

	} else {
		drv_usecwait(scsi_reset_delay * 1000000);
	}


	/*
	 * first mark all packets before calling any completion
	 * routine
	 */
	for (i = start; i < end; i++) {
		esp_mark_packets(esp, i, CMD_RESET, STAT_DEV_RESET);
	}

	if (cur_sp) {
		/*
		 * this cmd may have been completed but pkt_comp was 0
		 */
		cur_sp->cmd_flags &= ~CFLAG_COMPLETED;
		COMPLETE_PKT(cur_sp, CMD_RESET, STAT_DEV_RESET);
	}


	for (i = start; i < end; i++) {

		/*
		 * make sure that reset delay is non zero; otherwise
		 * the throttle gets never cleared
		 */
		if (esp->e_reset_delay[s] != 0) {
			esp->e_throttle[i] = 0;
		}

		esp_flush_tagQ(esp, i);
		esp_flush_readyQ(esp, i);
#ifdef PUT_ON_HOLD
		esp_flush_on_holdQ(esp, i, on_holdf[i - start],
		    CMD_RESET, STAT_DEV_RESET);
#endif /* PUT_ON_HOLD */
	}
}


/*
 * reset a currently disconnected target
 */
static int
esp_reset_disconnected_cmd(struct esp *esp, struct scsi_address *ap, int slot)
{
	/*
	 * the command is active but disconnected
	 */
	auto struct scsi_cmd local;
	struct scsi_cmd *sp = esp->e_slots[slot];
	register struct scsi_cmd *savesp = sp;
	void (*savec)();
	int rval = FALSE;

	/*
	 * if reset delay active then we cannot access the target
	 */
	if (esp->e_reset_delay[ap->a_target]) {
		return (rval);
	}

	sp = &local;
	esp_makeproxy_cmd(sp, ap, 1, MSG_DEVICE_RESET);

	IPRINTF2 ("Sending proxy reset message to %d.%d\n",
	    ap->a_target, ap->a_lun);
	if (savesp) {
		savec = savesp->cmd_pkt.pkt_comp;
		savesp->cmd_pkt.pkt_comp = 0;
	}
	if (_esp_start(esp, sp, TRAN_BUSY_OK) == TRAN_ACCEPT &&
	    sp->cmd_pkt.pkt_reason == CMD_CMPLT &&
	    sp->cmd_cdb[ESP_PROXY_RESULT] == TRUE) {
		IPRINTF2 ("Proxy reset succeeded for %d.%d\n",
		    ap->a_target, ap->a_lun);
#ifdef ESPDEBUG
		esp_reset_disc2_success++;
#endif
		if (savesp) {
			savesp->cmd_pkt.pkt_comp = savec;
		}
		rval = TRUE;
	} else {
		IPRINTF2 ("Proxy reset failed for %d.%d\n",
		    ap->a_target, ap->a_lun);
		if (esp->e_slots[slot] == &local) {
			esp->e_slots[slot] = 0;
		}
		if (savesp) {
			savesp->cmd_pkt.pkt_comp = savec;
			if (savesp->cmd_flags & CFLAG_COMPLETED) {
				savesp->cmd_flags &= ~CFLAG_COMPLETED;
				esp_call_pkt_comp(esp, savesp);
			} else	if (NOTAG(ap->a_target)) {
				esp->e_slots[slot] = savesp;
			}
		}
	}
exit:
	return (rval);
}

/*
 * reset a target with a currently connected command
 */
static int
esp_reset_connected_cmd(struct esp *esp, struct scsi_address *ap, int slot)
{
	int i;
	int rval = FALSE;

	struct scsi_cmd *sp = esp->e_slots[slot];
	void (*savec)() = sp->cmd_pkt.pkt_comp;
	int flag = sp->cmd_pkt.pkt_flags & FLAG_NOINTR;
	volatile struct dmaga *dmar = esp->e_dma;

	if (sp->cmd_pkt.pkt_state == 0) {
		goto exit;
	}

	IPRINTF2 ("Sending reset message to connected %d.%d\n",
	    ap->a_target, ap->a_lun);

	esp->e_npolling++;
	esp->e_reset = 0;
	esp->e_omsglen = 1;
	esp->e_cur_msgout[0] = MSG_DEVICE_RESET;
	sp->cmd_pkt.pkt_comp = 0;
	sp->cmd_pkt.pkt_flags |= FLAG_NOINTR;

	/*
	 * this should avoid bus timeouts and watchdog
	 * resets
	 */
	if (dmar->dmaga_csr & DMAGA_ENDVMA) {
		dmar->dmaga_csr &= ~DMAGA_ENDVMA;
		Esp_cmd(esp, CMD_SET_ATN);
		dmar->dmaga_csr |= DMAGA_ENDVMA;
	} else {
		Esp_cmd(esp, CMD_SET_ATN);
	}

	for (i = 0; (i < SHORT_POLL_TIMEOUT) && esp->e_npolling; i += 100) {
		if (esp_dopoll(esp, SHORT_POLL_TIMEOUT)) {
			if (esp->e_reset)
				break;
			esp->e_omsglen = 0;
			esp->e_cur_msgout[0] = MSG_NOP;

			/*
			 * leave for others to clean up
			 */
			IPRINTF2("target %d.%d did not reset\n",
				ap->a_target, ap->a_lun);
			sp->cmd_pkt.pkt_comp = savec;
			if (flag == 0) {
				sp->cmd_pkt.pkt_flags &= ~FLAG_NOINTR;
			}
			esp->e_npolling--;
			goto exit;
		}
		if (esp->e_reset)
			break;
		drv_usecwait(100);
	}
	/*
	 * now check if the msg was taken
	 * e_reset is set in esp_handle_msg_out_done when
	 * msg has actually gone out  (ie. msg out phase occurred)
	 */
	sp->cmd_pkt.pkt_comp = savec;
	if (flag == 0)
	    sp->cmd_pkt.pkt_flags &= ~FLAG_NOINTR;
	if (esp->e_reset && (sp->cmd_flags & CFLAG_COMPLETED)) {
		IPRINTF2("target %d.%d reset\n", ap->a_target, ap->a_lun);
		/*
		 * call completion routine later
		 */
#ifdef ESPDEBUG
		esp_reset_con_success++;
#endif
		sp->cmd_flags &= ~CFLAG_COMPLETED;
		esp->e_reset = 0;
		rval = TRUE;
	} else {
		IPRINTF2("target %d.%d did not reset\n",
			ap->a_target, ap->a_lun);
		sp->cmd_pkt.pkt_comp  = savec;
		esp->e_omsglen = 0;
		esp->e_cur_msgout[0] = MSG_NOP;
		/*
		 * if the command completed, call completion
		 * routine now
		 */
		if (sp->cmd_flags & CFLAG_COMPLETED) {
			sp->cmd_flags &= ~CFLAG_COMPLETED;
			esp_call_pkt_comp(esp, sp);
		}
	}
exit:
	return (rval);
}

static int
esp_commoncap(struct scsi_address *ap, char *cap, int val,
    int tgtonly, int doset)
{
	register struct esp *esp = (struct esp *) ap->a_cookie;
	register cidx;
	register u_char tshift = (1<<ap->a_target);
	register u_char ntshift = ~tshift;
	register rval = FALSE;

	mutex_enter (ESP_MUTEX);
	INTS_OFF (esp);

	if ((tgtonly != 0 && tgtonly != 1) || cap == (char *) 0) {
		goto exit;
	}

	for (cidx = 0; scsi_capstrings[cidx]; cidx++) {
		if (strcmp(cap, scsi_capstrings[cidx]) == 0)
			break;
	}

	if (scsi_capstrings[cidx] == (char *) 0) {
		rval = UNDEFINED;
	} else if (doset && (val == 0 || val == 1)) {
		/*
		 * At present, we can only set binary (0/1) values
		 */

		switch (cidx) {
		case SCSI_CAP_DMA_MAX:
		case SCSI_CAP_MSG_OUT:
		case SCSI_CAP_PARITY:
		case SCSI_CAP_INITIATOR_ID:
			/*
			 * None of these are settable via
			 * the capability interface.
			 */
			break;

		case SCSI_CAP_DISCONNECT:

			if ((scsi_options & SCSI_OPTIONS_DR) == 0) {
				break;
			} else if (tgtonly) {
				if (val)
					esp->e_nodisc &= ntshift;
				else
					esp->e_nodisc |= tshift;
			} else {
				esp->e_nodisc = (val) ? 0 : 0xff;
			}
			rval = TRUE;
			break;

		case SCSI_CAP_SYNCHRONOUS:

			if ((scsi_options & SCSI_OPTIONS_SYNC) == 0) {
				break;
			} else if (tgtonly) {
				if (val) {
					esp->e_weak &= ntshift;
				} else {
					esp->e_weak |= tshift;
				}
				esp->e_sync_known &= ntshift;
			} else {
				esp->e_weak = (val) ? 0 : 0xff;
				esp->e_sync_known = 0;
			}
			rval = TRUE;
			break;

		case SCSI_CAP_TAGGED_QING:
			/* Must have disco/reco enabled for tagged queueing. */
			if (((scsi_options & SCSI_OPTIONS_DR) == 0) ||
			    ((scsi_options & SCSI_OPTIONS_TAG) == 0) ||
			    ((esp_allow_tq == 0) &&
			    ((esp->e_options & ESP_OPT_FAS) == 0))) {
				break;
			} else if (tgtonly) {
				if (val) {
					/*
					 * allocate the tagQ area later
					 */
					IPRINTF1("target %d: TQ enabled\n",
					    ap->a_target);
					esp->e_notag &= ntshift; /* enable */
				} else {
					int start, end, slot;
					int target = ap->a_target;
					u_int size = sizeof (struct t_slots);

					esp->e_notag |= tshift; /* disable */
					IPRINTF1("target %d: TQ disabled\n",
					    target);

					/*
					 * free all tagQ space
					 */
					start =	 target * NLUNS_PER_TARGET;
					end   =	 start + NLUNS_PER_TARGET;
					for (slot = start; slot < end; slot++) {
						if (esp->e_tagQ[slot]) {
							kmem_free((caddr_t)
							    esp->e_tagQ[slot],
							    size);
						}
					}
				}
			} else {
				esp->e_notag = (val) ? 0 : 0xff;
			}
			rval = TRUE;
			break;

		case SCSI_CAP_ARQ:
			if (esp_create_arq_pkt(esp, ap, val) == 0) {
				rval = TRUE;
			}
			break;

		case SCSI_CAP_WIDE_XFER:
		case SCSI_CAP_UNTAGGED_QING:
		default:
			rval = UNDEFINED;
			break;
		}

	} else if (doset == 0) {
		switch (cidx) {
		case SCSI_CAP_DMA_MAX:
			switch (DMAGA_REV(esp->e_dma)) {
			default:
			case DMA_REV1:
			case DMA_REV2:
			case ESC1_REV1:
				rval = 1<<24;
				break;
			case DMA_REV3:
				rval = 1<<30;
				break;
			}
			break;
		case SCSI_CAP_MSG_OUT:
			rval = TRUE;
			break;
		case SCSI_CAP_DISCONNECT:
			if ((scsi_options & SCSI_OPTIONS_DR) &&
			    (tgtonly == 0 || (esp->e_nodisc & tshift) == 0)) {
				rval = TRUE;
			}
			break;
		case SCSI_CAP_SYNCHRONOUS:
			if ((scsi_options & SCSI_OPTIONS_SYNC) &&
			    (tgtonly == 0 || esp->e_offset[ap->a_target])) {
				rval = TRUE;
			}
			break;
		case SCSI_CAP_PARITY:
			if (scsi_options & SCSI_OPTIONS_PARITY)
				rval = TRUE;
			break;
		case SCSI_CAP_INITIATOR_ID:
			rval = MY_ID(esp);
			break;
		case SCSI_CAP_TAGGED_QING:
			/* Must have disco/reco enabled for tagged queueing. */
			if (((scsi_options & SCSI_OPTIONS_DR) == 0) ||
			    ((scsi_options & SCSI_OPTIONS_TAG) == 0) ||
			    ((esp_allow_tq == 0) &&
			    ((esp->e_options & ESP_OPT_FAS) == 0))) {
				break;

			} else if (tgtonly && (esp->e_notag & tshift)) {
				break;
			}
			rval = TRUE;
			break;
		case SCSI_CAP_UNTAGGED_QING:
			rval = TRUE;
			break;
		case SCSI_CAP_ARQ:
			rval = TRUE;
			break;
#ifdef LINKED_CMDS
		case SCSI_CAP_LINKED_CMDS:
			rval = TRUE;
			break;
#else
		case SCSI_CAP_LINKED_CMDS:
			break;
#endif

		default:
			rval = UNDEFINED;
			break;
		}
	}
exit:
	ESP_CHECK_STARTQ(esp);
	INTS_ON (esp);
	mutex_exit (ESP_MUTEX);
	return (rval);
}

static int
esp_getcap(struct scsi_address *ap, char *cap, int whom)
{
	return (esp_commoncap(ap, cap, 0, whom, 0));
}

static int
esp_setcap(struct scsi_address *ap, char *cap, int value, int whom)
{
	return (esp_commoncap(ap, cap, value, whom, 1));
}

/*
 * Internal Search Routine.
 *
 * Search for a command to start.
 */
static int
esp_ustart(register struct esp *esp, short start_slot, short flag)
{
	register struct scsi_cmd *sp;
	register short slot;


#ifdef PUT_ON_HOLD
	/*
	 * do not start new cmds while we are on hold; proxy messages
	 * do not go thru esp_ustart
	 */
	if (esp->e_put_on_hold) {
		return (FALSE);
	}
#endif /* PUT_ON_HOLD */

	EPRINTF2("esp_ustart: start_slot=%x, flag=%x\n", start_slot, flag);

	if (start_slot == UNDEFINED)
		start_slot = 0;

	slot = start_slot;

	switch (flag) {
	case NEW_CMD:
	{
		register found = 0;
		register short dslot = esp->e_dslot;

#ifdef ESPDEBUG
		ASSERT(dslot != 0);
		if (dslot == NLUNS_PER_TARGET) {
			ASSERT((slot % NLUNS_PER_TARGET) == 0);
		}
#endif /* ESPDEBUG */

		/*
		 * check each std slot; if it is empty (ie. target not currently
		 * connected), then check the ready queue for packets
		 */
		do {
			sp = esp->e_slots[slot];
			if ((sp == 0) && esp->e_readyf[slot] &&
			    (esp->e_throttle[slot] >  esp->e_tcmds[slot]) &&
			    (esp->e_throttle[slot] != 0)) {
				if (INTPENDING(esp)) {
					espsvc(esp);
					return (FALSE);
				}
				sp = esp->e_readyf[slot];
				esp->e_readyf[slot] = sp->cmd_forw;
				if (sp->cmd_forw == NULL) {
					esp->e_readyb[slot] = NULL;
				}
				found++;
			} else {
				slot = NEXTSLOT(slot, dslot);
			}
		} while (found == 0 && slot != start_slot);

		if (!found) {
			EPRINTF("esp_ustart: no cmds to start\n");
			return (FALSE);
		}
		esp->e_cur_slot = slot;
		esp->e_slots[slot] = sp;
		ASSERT((sp->cmd_pkt.pkt_flags & FLAG_NOINTR) == 0);
		break;
	}
	case SAME_CMD:
		esp->e_cur_slot = slot;
		sp = esp->e_slots[slot];
		break;
	default:
		return (FALSE);
	}

	return (esp_startcmd(esp, sp));
}


/*
 * Start a command off
 */
#define	LOAD_CMDP	*(tp++)

#ifdef ESPDEBUG
static int esp_cmd_len;
#endif

static int
esp_startcmd(register struct esp *esp, register struct scsi_cmd *sp)
{
	register volatile struct espreg *ep = esp->e_reg;
	int cmd_len, i, nstate;
	register u_char cmd, tshift, target, lun;
	register caddr_t tp = (caddr_t) esp->e_cmdarea;

	target = Tgt(sp);
	lun    = Lun(sp);
	TRACE_0(TR_FAC_SCSI, TR_ESP_STARTCMD_START, "esp_startcmd start");

	EPRINTF2("esp_startcmd: sp=%x flags=%x\n",
	    sp, sp->cmd_pkt.pkt_flags);

#ifdef ESPDEBUG
	if (esp->e_cur_slot != ((target * NLUNS_PER_TARGET) | lun)) {
		eprintf(esp, "cur_slot=%x, target=%x, lun=%x, sp=%x\n",
		esp->e_cur_slot, target, lun, sp);
		debug_enter("esp_startcmd");
	}
	ASSERT((sp->cmd_flags & CFLAG_FREE) == 0);
#endif

	/*
	 * The only reason that this should happen
	 * is if we have a re-selection attempt starting.
	 */

	if (INTPENDING(esp)) {
		register int slot;
		register struct scsi_cmd *dp;
preempted:
		slot = esp->e_cur_slot;
		ESP_PREEMPT(esp);
		LOG_STATE(esp, ACTS_PREEMPTED, esp->e_stat, Tgt(sp), lun);
		TRACE_0(TR_FAC_SCSI, TR_ESP_STARTCMD_PREEMPT,
			"esp_startcmd preempt");
		/*
		 * put request back in the ready queue
		 * runpoll will retry NOINTR cmds so no need to put
		 * those on ready Q
		 */
		if ((sp->cmd_pkt.pkt_flags & FLAG_NOINTR) == 0) {
			esp->e_slots[slot] = (struct scsi_cmd *) NULL;
			dp = esp->e_readyf[slot];
			esp->e_readyf[slot] = sp;
			sp->cmd_forw = dp;
			if (esp->e_readyb[slot] == NULL) {
				esp->e_readyb[slot] = sp;
			}
			espsvc (esp);
		}
		return (FALSE);
	}


#ifdef NOTNOW /* not reliable yet; seemed like a good idea */
	/*
	 * allocate a tag if not already done
	 * if no tag available then put request back
	 * on the ready queue
	 */
	if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
		register struct t_slots *tag_slots;
		register int slot = esp->e_cur_slot;
		register tag = sp->cmd_tag[1];

		tag_slots = esp->e_tagQ[slot];
		ASSERT(tag_slots != NULL);

		/*
		 * check if tag is still available, if not alloc one
		 */
		if (tag_slots->t_slot[tag]) {
			if (esp_alloc_tag(esp, sp, ALLOC_TAG)) {
				register struct scsi_cmd *dp;

				dp = esp->e_readyf[slot];
				esp->e_readyf[slot] = sp;
				sp->cmd_forw = dp;
				if (esp->e_readyb[slot] == NULL) {
					esp->e_readyb[slot] = sp;
				}
				esp->e_slots[slot] = NULL;
				esp->e_last_slot = esp->e_cur_slot;
				esp->e_cur_slot = UNDEFINED;
				return (FALSE);
			}
		} else {
			tag_slots->t_slot[tag] =  sp;
			(esp->e_tcmds[slot])++;
		}
	}
#else
	/*
	 * allocate a tag; if no tag available then put request back
	 * on the ready queue and return; eventually a cmd returns and we
	 * get going again
	 */
	if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
		if ((esp_alloc_tag(esp, sp, ALLOC_TAG))) {
			register int slot;
			register struct scsi_cmd *dp;

			slot = esp->e_cur_slot;
			dp = esp->e_readyf[slot];
			esp->e_readyf[slot] = sp;
			sp->cmd_forw = dp;
			if (esp->e_readyb[slot] == NULL) {
				esp->e_readyb[slot] = sp;
			}
			esp->e_slots[slot] = NULL;
			esp->e_last_slot = esp->e_cur_slot;
			esp->e_cur_slot = UNDEFINED;
			return (FALSE);
		}
	}
#endif

	esp->e_sdtr = esp->e_omsglen = 0;
	tshift = 1<<target;

#ifdef	ESPDEBUG
	esp->e_xfer = sp->cmd_dmacount;
#endif	/* ESPDEBUG */

	/*
	 * The ESP chip will only automatically
	 * send 6, 10 or 12 byte SCSI cmds.
	 * NOTE: if cmd_len is 0, we xfer cmd bytes one at the time
	 * Also note that the "SELECT with ATN and STOP" stops with ATN
	 * asserted; if no msg is available, we send a NOP. Some targets
	 * may not like this.
	 */

	cmd_len = sp->cmd_cdblen;

#ifdef ESPDEBUG
	if (esp_cmd_len)
		cmd_len = 0;
#endif

	if (((esp->e_targets & tshift) == 0) ||
	    (esp->e_nodisc & tshift) ||
	    (sp->cmd_pkt.pkt_flags & FLAG_NODISCON) ||
	    (scsi_options & SCSI_OPTIONS_DR) == 0) {

		ASSERT((sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) == 0);

		EPRINTF("nodisc cmd\n");
		esp->e_last_msgout = MSG_NOP;
		nstate = STATE_SELECT_NORMAL;
		cmd = CMD_SEL_NOATN | CMD_DMA;
		LOG_STATE(esp, ACTS_SELECT, target, lun, -1);

	} else if ((sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) &&
	    esp->e_sync_known & tshift) {
		EPRINTF("tag cmd\n");
		LOAD_CMDP = esp->e_last_msgout = MSG_DR_IDENTIFY | lun;

		if ((esp->e_options & ESP_OPT_DMA_OUT_TAG) && cmd_len) {
			LOAD_CMDP = sp->cmd_tag[0];
			LOAD_CMDP = sp->cmd_tag[1];

			nstate = STATE_SELECT_NORMAL;
			cmd = CMD_SEL_ATN3 | CMD_DMA;

		} else {
			esp->e_cur_msgout[0] = sp->cmd_tag[0];
			esp->e_cur_msgout[1] = sp->cmd_tag[1];
			esp->e_omsglen = 2;
			EPRINTF2("tag %d, omsglen=%x\n",
			    sp->cmd_tag[1], esp->e_omsglen);

			cmd_len = 0;
			nstate = STATE_SELECT_N_TAG;
			cmd = CMD_SEL_STOP | CMD_DMA;
		}
		LOG_STATE(esp, ACTS_SELECT, target, lun, -1);
		LOG_STATE(esp, ACTS_TAG, sp->cmd_tag[0], sp->cmd_tag[1], -1);

	} else if ((sp->cmd_pkt.pkt_flags & (FLAG_NODISCON | FLAG_NOINTR)) &&
	    (sp->cmd_flags & CFLAG_CMDPROXY)) {
		IPRINTF2("proxy cmd, len=%x, msg=%x\n",
		    sp->cmd_cdb[ESP_PROXY_DATA],
		    sp->cmd_cdb[ESP_PROXY_DATA+1]);

		/*
		 * This is a proxy command. It will have
		 * a message to send as part of post-selection
		 * (e.g, MSG_ABORT or MSG_DEVICE_RESET)
		 * XXX: We should check to make sure that
		 * this is a valid PROXY command, i.e,
		 * a  valid message length.
		 */
		LOAD_CMDP = esp->e_last_msgout = MSG_IDENTIFY | lun;
		esp->e_omsglen = sp->cmd_cdb[ESP_PROXY_DATA];
		for (i = 0; i < (u_int) esp->e_omsglen; i++) {
			esp->e_cur_msgout[i] =
			    sp->cmd_cdb[ESP_PROXY_DATA+1+i];
		}
		sp->cmd_cdb[ESP_PROXY_RESULT] = FALSE;
		nstate = STATE_SELECT_N_SENDMSG;
		cmd = CMD_SEL_STOP | CMD_DMA;
		cmd_len = 0;
		LOG_STATE(esp, ACTS_PROXY, esp->e_stat,
			esp->e_cur_msgout[0], nstate);

	} else if ((esp->e_sync_known & tshift) ||
	    (esp_watchdog_running == 0) ||
	    (scsi_options & SCSI_OPTIONS_SYNC) == 0) {

		LOAD_CMDP = esp->e_last_msgout = MSG_DR_IDENTIFY | lun;

		ASSERT((sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) == 0);


		/* Send cmd. */
		if (cmd_len) {
			EPRINTF("std. cmd\n");
			nstate = STATE_SELECT_NORMAL;
			cmd = CMD_SEL_ATN | CMD_DMA;
		/*
		 * XXX: Things get a bit complicated for cdb's the esp
		 *	chip doesn't understand.  We have to send them out
		 *	one byte at a time.  This is not a fast process!
		 */
		} else {
			/* XXX	DOES THIS WORK ???? */

			IPRINTF("sending special cmd\n");
			cmd = CMD_SEL_STOP | CMD_DMA;
			nstate = STATE_SELECT_N_STOP;
		}
		LOG_STATE(esp, ACTS_SELECT, target, lun, -1);

	} else {
		/*
		 * Set up to send synch. negotiage message.  This is getting
		 * a bit tricky as we dma out the identify message and
		 * send the other messages via the fifo buffer.
		 */
		EPRINTF1("cmd with sdtr msg, tag=%x\n", sp->cmd_tag[1]);
		LOAD_CMDP = esp->e_last_msgout = MSG_DR_IDENTIFY | lun;
		LOG_STATE(esp, ACTS_SELECT, target, lun, -1);

#ifdef NONEED
		switch (sp->cmd_tag[0]) {
		case MSG_SIMPLE_QTAG:
			sp->cmd_pkt.pkt_flags |= FLAG_STAG;
			break;
		case MSG_HEAD_QTAG:
			sp->cmd_pkt.pkt_flags |= FLAG_HTAG;
			break;
		case MSG_ORDERED_QTAG:
			sp->cmd_pkt.pkt_flags |= FLAG_OTAG;
			break;
		}
#endif

		/* First the tag message bytes */
		i = 0;
		if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
			esp->e_cur_msgout[i++] = sp->cmd_tag[0];
			esp->e_cur_msgout[i++] = sp->cmd_tag[1];
			LOG_STATE(esp, ACTS_TAG,
			    sp->cmd_tag[0], sp->cmd_tag[1], -1);
		}

		if (esp->e_weak & tshift) {
			esp_make_sdtr(esp, i, 0, 0);
			LOG_STATE(esp, ACTS_SYNCHOUT, esp->e_stat, 0, 0);
		} else {
			int period = esp->e_neg_period[target];

			if (period == 0) {
				period = esp->e_default_period;
			} else {
				/*
				 * do not backoff if we have
				 * done this before
				 */
				if (esp->e_backoff[target] == 1) {
					/*
					 * increase period by 20 or 100% (FAS)
					 */
					if (period < FASTSCSI_THRESHOLD) {
						period = period * 2;
					} else {
						period = (period * 120)/100;
					}
					esp->e_backoff[target]++;
				}
			}
			esp_make_sdtr(esp, i, (int) period,
			    (int) DEFAULT_OFFSET);
			LOG_STATE(esp, ACTS_SYNCHOUT, esp->e_stat,
			    period, DEFAULT_OFFSET);
		}
		cmd_len = 0;
		cmd = CMD_SEL_STOP | CMD_DMA;
		nstate = STATE_SELECT_N_SENDMSG;
		/*
		 * XXX: Set sync known here because the Sony CDrom
		 * ignores the synch negotiation msg. Net effect
		 * is we negotiate on every I/O request forever.
		 */
		esp->e_sync_known |= (1<<target);
	}


	/*
	 * Now load cdb (if any)
	 */

	for (i = 0; i < cmd_len; i++)
		LOAD_CMDP = sp->cmd_cdbp[i];
	if (cmd_len) {
		LOG_STATE(esp, ACTS_CMD_START, esp->e_stat, sp->cmd_cdbp[0],
		    nstate);
	}


	/*
	 * calculate total dma amount:
	 */

	esp->e_lastcount = ((u_long) tp) - (u_long) (esp->e_cmdarea);

	/*
	 * load rest of chip registers
	 */

	ep->esp_busid = target;
	ep->esp_sync_period = esp->e_period[target] & SYNC_PERIOD_MASK;
#ifdef ESP_TEST_FAST_SYNC
	ep->esp_sync_offset = esp->e_offset[target] | esp->e_req_ack_delay;
#else
	ep->esp_sync_offset = esp->e_offset[target];
#endif

	if ((scsi_options & SCSI_OPTIONS_PARITY) &&
	    (sp->cmd_pkt.pkt_flags & FLAG_NOPARITY)) {
		ep->esp_conf = esp->e_espconf & ~ESP_CONF_PAREN;
	}

	ESP_DMA_READ(esp, esp->e_lastcount,
	    (u_long) esp->e_dmacookie.dmac_address);

	if (INTPENDING(esp)) {
		if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
			register int tag = sp->cmd_tag[1];
			register int slot = esp->e_cur_slot;
			/*
			 * free tag
			 */
			ASSERT(sp == esp->e_tagQ[slot]->t_slot[tag]);
			esp->e_tagQ[slot]->t_slot[tag] =
			    (struct scsi_cmd *) NULL;
			(esp->e_tcmds[slot])--;
		}
		goto preempted;
	}

	Esp_cmd(esp, (int) cmd);

	New_state(esp, (int) nstate);

	LOG_STATE(esp, nstate, esp->e_stat, target, lun);

#ifdef ESPDEBUG
	if (DEBUGGING) {
		auto char buf[256];
		buf[0] = '\0';
		sprintf(&buf[strlen(buf)], "sel %d.%d cmd[ ", target, lun);
		for (i = 0; i < (int) sp->cmd_cdblen; i++) {
			sprintf(&buf[strlen(buf)],
			    "0x%x ", sp->cmd_cdbp[i] & 0xff);
		}
		sprintf(&buf[strlen(buf)], "]\n\tstate=%s\n",
		    esp_state_name(esp->e_state));
		eprintf(esp, "%s", buf);
	}
#endif /* ESPDEBUG */

	TRACE_0(TR_FAC_SCSI, TR_ESP_STARTCMD_END, "esp_startcmd end");

	return (TRUE);
}

#ifdef LINKED_CMDS
static int
esp_link_start(register struct esp *esp)
{
	esp->e_nlinked++;
	if ((esp->e_stat & ESP_PHASE_MASK) != ESP_PHASE_COMMAND) {
		esp->e_stat = esp->e_reg->esp_stat & ~ESP_STAT_RES;
	}
	if ((esp->e_stat & ESP_PHASE_MASK) != ESP_PHASE_COMMAND) {
		/*
		 * XXX need a way to mark this particular failure
		 */

		esp_printstate(esp, "Linked command not in command phase");

		/*
		 * XXX: Needs to be 'soft' abort
		 */

		return (ACTION_ABORT_CURCMD);
	}

	/*
	 * we'll let esp_phasemanage do the dirty work from here on out...
	 */
	New_state(esp, ACTS_CMD_START);
	return (ACTION_PHASEMANAGE);
}
#endif


/*
 * Finish routines
 */
static int
esp_finish(register struct esp *esp)
{
	short last_slot;
	register int span_states = 0;
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register action = ACTION_SEARCH;
	register struct scsi_status *status =
	    (struct  scsi_status *) sp->cmd_pkt.pkt_scbp;

	EPRINTF("esp_finish\n");

	if ((sp->cmd_pkt.pkt_state & STATE_GOT_STATUS) == 0) {
		status->sts_chk = 0;
	}

	last_slot = esp->e_last_slot = esp->e_cur_slot;
	esp->e_cur_slot = UNDEFINED;
	esp->e_ncmds--;
	sp->cmd_flags |= CFLAG_FINISHED;

#ifdef	ESPDEBUG
	if (DEBUGGING) {
		eprintf(esp, "%d.%d; cmds=%d disc=%d npoll=%d; lastmsg 0x%x\n",
			Tgt(sp), Lun(sp), esp->e_ncmds, esp->e_ndisc,
			esp->e_npolling, esp->e_last_msgin);
		eprintf(esp, "\treason '%s'; cmd state 0x%b\n",
			scsi_rname(sp->cmd_pkt.pkt_reason),
			sp->cmd_pkt.pkt_state, scsi_state_bits);
	}
#endif	/* ESPDEBUG */


	if (esp->e_last_msgin == MSG_LINK_CMPLT ||
	    esp->e_last_msgin == MSG_LINK_CMPLT_FLAG) {
		span_states++;
	}

	/*
	 * XXX: ELSE WE NEED TO SET SPAN_STATES FOR COMMANDS COMPLETING
	 * XXX: WITH A CHECK CONDITION.
	 */
	if (status->sts_chk) {
		/*
		 * In the case that we are getting a check condition
		 * clear our knowledge of synchronous capabilities.
		 * This will unambiguously force a renegotiation
		 * prior to any possible data transfer (we hope),
		 * including the data transfer for a UNIT ATTENTION
		 * condition generated by somebody powering on and
		 * off a target.
		 * Note: only renegotiate if we were running sync mode
		 * with this target
		 */
		if (esp->e_offset[Tgt(sp)] != 0) {
			esp->e_sync_known &= ~(1<<Tgt(sp));
		}
	}

	/*
	 * go to state free and try to start a new cmd now
	 * XXX this probably breaks linked commands
	 * don't start the next cmd if the current cmd was a RQSENSE; this
	 * will give the target driver a chance to do some recovery
	 */
	New_state(esp, STATE_FREE);
	esp->e_slots[last_slot] = (struct scsi_cmd *) 0;

	if ((esp->e_ncmds > esp->e_ndisc) && (status->sts_chk == 0) &&
	    (*(sp->cmd_pkt.pkt_cdbp) != SCMD_REQUEST_SENSE) &&
	    (span_states == 0) && esp->e_npolling == 0) {
		(void) esp_ustart(esp, esp->e_last_slot, NEW_CMD);
		action = ACTION_RETURN;
	}

#ifdef ESP_TEST_RQSENSE
	if ((esp_test_rqsense & (1 << Tgt(sp))) &&
	    (*(sp->cmd_pkt.pkt_cdbp) != SCMD_REQUEST_SENSE)) {
		status->sts_chk = 1;
		esp->e_sync_known &= ~(1<<Tgt(sp));
		esp_test_rqsense = 0;
	}
#endif
#ifdef ESPDEBUG
	if ((sp->cmd_pkt.pkt_state & STATE_GOT_STATUS) && (espdebug > 1) &&
	    (status->sts_chk) && (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK)) {
		debug_enter("esp_finish with check condition");
	}
#endif

	if (sp->cmd_pkt.pkt_state & STATE_XFERRED_DATA) {
		/*
		 * XXX: We do not support more than one segment yet
		 */
		sp->cmd_pkt.pkt_resid =
		    sp->cmd_dmacount - sp->cmd_dsegp->sd_cnt;
		if (sp->cmd_flags & CFLAG_CMDIOPB) {
			(void) ddi_dma_sync (sp->Handle, 0, (u_int) -1,
			    DDI_DMA_SYNC_FORCPU);
		}
#ifdef	ESPDEBUG
		if (espdebug > 1 && sp->cmd_pkt.pkt_resid) {
			eprintf(esp, "%d.%d finishes with %d resid\n",
			    Tgt(sp), Lun(sp), sp->cmd_pkt.pkt_resid);
		}
#endif	/* ESPDEBUG */
	}

	/*
	 * Free tagged slot
	 */
	if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
		register struct t_slots *tag_slots;
		u_char tag;

		tag = sp->cmd_tag[1];
		tag_slots = esp->e_tagQ[last_slot];


		/*
		 * check first if the cmd has been placed in tag queue
		 * before decrementing tcmds[last_slot]
		 */

		ASSERT(tag_slots->t_slot[tag] != NULL);
		(esp->e_tcmds[last_slot])--;
		tag_slots->t_slot[tag] = NULL;

		/*
		 * If all cmds drained from tag que, clear throttle and
		 * start queueing up new cmds again.
		 */
		if (esp->e_throttle[last_slot] == -1 &&
		    esp->e_tcmds[last_slot] == 0) {
			esp->e_throttle[last_slot] = CLEAR_THROTTLE;
		}

		/*
		 * Figure out what to set tag que timeout for...
		 *
		 * Optimize: If we have duplicate's of same timeout
		 * we're using, then we'll use it again until we run
		 * out of duplicates.  This should be the normal case
		 * for block and raw I/O.
		 *
		 * If no duplicates, we have to scan through tag que and
		 * find the longest timeout value and use it.  This is
		 * going to take a while...
		 */
		if (sp->cmd_pkt.pkt_time >= tag_slots->e_timebase){
			int i;

			if (--(tag_slots->e_dups) >= 0) {
				tag_slots->e_timeout  = tag_slots->e_timebase;
				EPRINTF("using dup timeout value\n");

			} else if (esp->e_tcmds[last_slot]) {
				register struct scsi_cmd *ssp;
				register u_long n = 0;
			   /*
			    * XXX: This crude check assumes we don't do
			    *	   this too often which seems reasonable
			    *	   for block and raw I/O.
			    */
				for (i = 0; i < NTAGS; i++) {
					ssp = tag_slots->t_slot[i];
					if (ssp &&
					    (ssp->cmd_pkt.pkt_time > n)) {
						n = ssp->cmd_pkt.pkt_time;
					}
				}
				tag_slots->e_dups = 0;
				tag_slots->e_timeout = tag_slots->e_timebase;
				EPRINTF1("searching, new_timeout= %d\n", n);

			} else {
				tag_slots->e_dups = 0;
				tag_slots->e_timeout = tag_slots->e_timebase;
			}
		}
		EPRINTF4("releasing tag %d slot %d for target %d.%d\n",
		    tag, last_slot, Tgt(sp), Lun(sp));
	}



	if (sp->cmd_pkt.pkt_flags & FLAG_NOINTR) {
		esp->e_npolling -= 1;
		esp_call_pkt_comp(esp, sp);
		action = ACTION_RETURN;

#ifdef LINKED_CMDS
	} else if (span_states > 0) {
		/*
		 * If we're going to start a linked command,
		 * hold open the state of the host adapter...
		 * XXX this can't work because e_slots has already been cleared
		 */
		esp->e_state = ACTS_SPANNING;
		esp_call_pkt_comp(esp, sp);
		esp->e_state = STATE_FREE;

		/*
		 * This is we can check upon return that
		 * the target driver did the right thing...
		 *
		 * If the target driver didn't do the right
		 * thing, we have to abort the operation.
		 */

		if (esp->e_slots[last_slot] == 0) {
			/*
			 * XXX: HERE IS WHERE WE NEED A PROXY COMMAND IN
			 * XXX: IN ORDER TO SEND AN ABORT OPERATION MESSAGE
			 * XXX: TO THE TARGET!!!
			 */
			esplog(esp, CE_WARN,
			    "linked command not started by driver");
			action = ACTION_RESET;
		} else {
			esp->e_cur_slot = last_slot;
			action = esp_link_start(esp);
		}
#endif

	/*
	 * Target tag que full -- set throttle to avoid burning excessive
	 * cpu cycles for targets with small queues.  However, if que
	 * less than 1, ignore as another initiator is probably burning
	 * up the tags.	 Also, put the failed cmd back on ready que to
	 * run after next cmd completes from target.
	 */
	} else if ((*sp->cmd_scbp & STATUS_MASK) == STATUS_QFULL) {
		esp->e_throttle[last_slot] = esp->e_tcmds[last_slot];
		IPRINTF3("%d.%d: status queue full, new throttle= %d\n",
		    Tgt(sp), Lun(sp), esp->e_throttle[last_slot]);
		sp->cmd_pkt.pkt_flags |= FLAG_HEAD | FLAG_QUEHOLD;
		sp->cmd_flags &= ~CFLAG_TRANFLAG;
		(void) _esp_start(esp, sp, TRAN_BUSY_OK);
		action = ACTION_RETURN;

	} else {
		/*
		 * start an autorequest sense if there was a check condition
		 */
		if (status->sts_chk &&
		    (sp->cmd_scblen >= sizeof (struct scsi_arq_status))) {
			if (esp_start_arq_pkt(esp, sp)) {
				esp_call_pkt_comp(esp, sp);
			} else {
				action = ACTION_RETURN;
			}

		} else {
			if (INTPENDING(esp)) {
				espsvc(esp);
			}
			esp_call_pkt_comp(esp, sp);
		}
	}

	return (action);
}

/*
 * Interrupt Service Section:
 * Poll for command completion (i.e., no interrupts)
 * limit is in usec (and will not be very accurate)
 */

static int
esp_dopoll(register struct esp *esp, int limit)
{
	register int i, rval = 0;

	/*
	 * timeout is not very accurate since we don't know how
	 * long the poll takes
	 * also if the packet gets started fairly late, we may
	 * timeout prematurely
	 * esp_dopoll always returns if e_state transitions to STATE_FREE
	 */
	TRACE_0(TR_FAC_SCSI, TR_ESP_DOPOLL_START, "esp_dopoll start");

	if (limit == 0)
		limit = POLL_TIMEOUT;

	for (i = 0; i < limit; i += 100) {
		if (INTPENDING(esp)) {
			espsvc(esp);
			if (esp->e_state == STATE_FREE)
				break;
		}
		drv_usecwait(100);
	}

	if (i >= limit && esp->e_state != STATE_FREE) {
#ifdef ESPDEBUG
		esp_printstate(esp, "polled command timeout");
#endif /* ESPDEBUG */
		rval = -1;
	}
	TRACE_1(TR_FAC_SCSI, TR_ESP_DOPOLL_END, "esp_dopoll end (%x)", rval);
	return (rval);
}

/*
 * Autovector Interrupt Entry Point.
 */


static u_int
esp_poll(caddr_t arg)
{
	register n;
	register struct esp *esp = (struct esp *) arg;

	TRACE_0(TR_FAC_SCSI, TR_ESP_POLL_START, "esp_poll start");

	if (esp_softc == (struct esp *) 0 || (!INTPENDING(esp))) {
		return (DDI_INTR_UNCLAIMED);
	}

#ifdef ESP_PERF
	esp_intr_count++;
#endif
	n = 0;
	mutex_enter (ESP_MUTEX);
	INTS_OFF(esp);

	esp->e_in_esp_poll = 1;
	while (INTPENDING(esp)) {
		espsvc(esp);
		n++;
	}
	if (esp->e_istats) {
		KIOIP->intrs[KSTAT_INTR_HARD]++;
		KIOIP->intrs[KSTAT_INTR_MULTSVC] += (n-1);
	}

	ESP_CHECK_STARTQ(esp);

	esp->e_in_esp_poll = 0;
	INTS_ON(esp);
	mutex_exit (ESP_MUTEX);

	TRACE_0(TR_FAC_SCSI, TR_ESP_POLL_END, "esp_poll end");

	return (DDI_INTR_CLAIMED);
}

/*
 * General interrupt service routine.
 */

static void
espsvc(register struct esp *esp)
{
	static int (*evec[])(struct esp *esp) = {
		esp_finish_select,
		esp_reconnect,
		esp_phasemanage,
		esp_finish,
		esp_reset_recovery,
		esp_istart,
		esp_abort_curcmd,
		esp_abort_allcmds,
		esp_reset_bus,
		esp_handle_selection
	};
	register int action;
	register u_char intr;
	register volatile struct espreg *ep = esp->e_reg;
#ifdef TRACE
	register int i = 0;
#endif /* TRACE */

	/*
	 * A read of ESP interrupt register clears interrupt,
	 * so any other volatile information needs to be latched
	 * up prior to reading the interrupt register.
	 */


	TRACE_0(TR_FAC_SCSI, TR_ESPSVC_START, "espsvc start");

	/*
	 * Even if we aren't in STATE_SELECTING, latch
	 * up the step register (for future handling
	 * of being in target mode operation)
	 */

	esp->e_step = (ep->esp_step & ESP_STEP_MASK);
	esp->e_stat = ep->esp_stat;

	/*
	 * unclear what could cause a gross error;
	 * most of the time we get a data overrun after this.
	 */
	if (esp->e_stat & ESP_STAT_GERR) {
		esplog(esp, CE_WARN,
		    "gross error in esp status (%x)", esp->e_stat);
		IPRINTF5("esp_cmd=%x, stat=%x, intr=%x, step=%x, fifoflag=%x\n",
		    ep->esp_cmd, esp->e_stat, esp->e_intr, esp->e_step,
		    ep->esp_fifo_flag);
		if (esp->e_cur_slot != UNDEFINED) {
			struct scsi_cmd *sp = CURRENT_CMD(esp);
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT) {
				sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
			}
		} else {
			action = ACTION_ABORT_ALLCMDS;
			goto start_action;
		}
	}

	/*
	 * was there a dmaga error that caused espsvc() to be called?
	 */
	if (esp->e_dma->dmaga_csr & DMAGA_ERRPEND) {
		/*
		 * It would be desirable to set the ATN* line and attempt to
		 * do the whole schmear of INITIATOR DETECTED ERROR here,
		 * but that is too hard to do at present.
		 */
		esplog(esp, CE_WARN, "Unrecoverable DMA error on dma");
		if (esp->e_cur_slot != UNDEFINED) {
			struct scsi_cmd *sp = CURRENT_CMD(esp);
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
				sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
			action = ACTION_RESET;
			goto start_action;
		}
	}

	/*
	 * While some documentation claims that the
	 * ESP100A's msb in the stat register is an
	 * INTERRUPT PENDING bit, an errata sheet
	 * warned that you shouldn't depend on that
	 * being so (unless you're an ESP-236)
	 */

	if (esp->e_options & ESP_OPT_MASK_OFF_STAT) {
		esp->e_stat &= ~ESP_STAT_RES;
	} else	if ((esp->e_stat & ESP_STAT_IPEND) == 0) {
		esp->e_intr = intr = ep->esp_intr;
		esplog(esp, CE_WARN, "Spurious interrupt");
		action = ACTION_RETURN;
		goto start_action;
	}

	/*
	 * now it is finally safe to read the interrupt register
	 */
	esp->e_intr = intr = ep->esp_intr;



#ifdef	ESPDEBUG
	if (DEBUGGING) {
		eprintf (esp, "dma csr 0x%b addr 0x%x\n",
		    esp->e_dma->dmaga_csr, dmaga_bits, esp->e_dma->dmaga_addr);
		esp_stat_int_print(esp);
		eprintf(esp, "\tState %s Laststate %s\n",
			esp_state_name(esp->e_state),
			esp_state_name(esp->e_laststate));
	}
#endif	/* ESPDEBUG */

	/*
	 * Based upon the current state of the host adapter driver
	 * we should be able to figure out what to do with an interrupt.
	 * We have several possible interrupt sources, some of them
	 * modified by various status conditions.
	 *
	 * Basically, we'll get an interrupt through the dma gate array
	 * for one or more of the following three conditions:
	 *
	 *	1. The ESP is asserting an interrupt request.
	 *
	 *	2. The dma gate array counter has reached zero
	 *	   and TERMINAL COUNT interrupts have been enabled.
	 *
	 *	3. There has been a memory exception of some kind.
	 *
	 * In the latter two cases we are either in one of the SCSI
	 * DATA phases or are using dma in sending a command to a
	 * target. We will let the various handlers for these kind
	 * of states decode any error conditions in the gate array.
	 *
	 * The ESP asserts an interrupt with one or more of 8 possible
	 * bits set in its interrupt register. These conditions are
	 * SCSI bus reset detected, an illegal command fed to the ESP,
	 * one of DISCONNECT, BUS SERVICE, FUNCTION COMPLETE conditions
	 * for the ESP, a Reselection interrupt, or one of Selection
	 * or Selection with Attention.
	 *
	 * Of these possible interrupts, we can deal with some right
	 * here and now, irrespective of the current state of the driver.
	 *
	 * take care of the most likely interrupts first and call the action
	 * immediately
	 */

	if ((intr & (ESP_INT_RESET|ESP_INT_ILLEGAL|ESP_INT_SEL|ESP_INT_SELATN|
	    ESP_INT_RESEL)) == 0) {
		/*
		 * The rest of the reasons for an interrupt, including
		 * interrupts just from the dma gate array itself, can
		 * be handled based purely on the state that the driver
		 * is currently in now.
		 */

		if (esp->e_state & STATE_SELECTING) {
			action = esp_finish_select(esp);

		} else if (esp->e_state & STATE_ITPHASES) {
			action = esp_phasemanage(esp);

		} else {
#ifdef	ESPDEBUG
			if (INFORMATIVE) {
				esp_printstate(esp, "spurious interrupt");
			}
#endif	/* ESPDEBUG */
			esplog(esp, CE_WARN, "spurious interrupt");
			action = ACTION_RETURN;
		}

	} else if ((intr & ESP_INT_RESEL) && ((intr &
	    (ESP_INT_RESET|ESP_INT_ILLEGAL|ESP_INT_SEL|ESP_INT_SELATN)) == 0)) {

		if (esp->e_state & STATE_SELECTING) {
			action = esp_finish_select(esp);

		} else if (esp->e_state != STATE_FREE) {
			/*
			 * this 'cannot happen'.
			 */
			esp_printstate(esp, "illegal reselection");
			action = ACTION_RESET;
		} else {
			action = esp_reconnect(esp);
		}


	} else if (intr & ESP_INT_RESET) {

		/*
		 * If we detect a SCSI reset, we blow away the current
		 * command (if there is one) and all disconnected commands
		 * because we now don't know the state of them at all.
		 */

		action = ACTION_FINRST;

	} else if (intr & ESP_INT_ILLEGAL) {

		/*
		 * This should not happen. The one situation where
		 * we can get an ILLEGAL COMMAND interrupt is due to
		 * a bug in the ESP100 during reselection which we
		 * should be handling in esp_reconnect().
		 */

		esp_printstate (esp, "ILLEGAL bit set");
		eprintf(esp, "lastcmd=%x\n", esp->e_reg->esp_cmd);
#ifdef ESPDEBUG
		debug_enter("illegal bit");
#endif
		action = ACTION_ABORT_CURCMD;

	} else if (intr & (ESP_INT_SEL|ESP_INT_SELATN)) {

		action = ACTION_SELECT;

	}

start_action:
	while (action != ACTION_RETURN) {
		TRACE_3(TR_FAC_SCSI, TR_ESPSVC_ACTION_CALL,
			"espsvc call: state %s, action %d (%d)",
			esp_state_name(esp->e_state), action, i++);
		action = (*evec[action])(esp);
	}

	TRACE_0(TR_FAC_SCSI, TR_ESPSVC_END, "espsvc end");
}

/*
 * Manage phase transitions.
 */
#ifdef ESPDEBUG
#define	ESP_PHASE_LOG
#endif

#ifdef ESP_PHASE_LOG
static int phase_counts[128];
static u_short phases[256];
static u_char  phase_index;
#endif /* ESP_PHASE_LOG */

static int
esp_phasemanage(register struct esp *esp)
{
	register u_short state;
	register int action;
	static int (*pvecs[])(struct esp *esp) = {
		esp_handle_cmd_start,
		esp_handle_cmd_done,
		esp_handle_msg_out,
		esp_handle_msg_out_done,
		esp_handle_msg_in,
		esp_handle_more_msgin,
		esp_handle_msg_in_done,
		esp_handle_clearing,
		esp_handle_data,
		esp_handle_data_done,
		esp_handle_c_cmplt,
		esp_reconnect
	};
#ifdef TRACE
	register int i = 0;
#endif /* TRACE */

	TRACE_0(TR_FAC_SCSI, TR_ESP_PHASE_START, "esp_phasemanage start");

	do {
		EPRINTF1("esp_phasemanage: %s\n",
		    esp_state_name(esp->e_state & STATE_ITPHASES));

		TRACE_2(TR_FAC_SCSI, TR_ESP_PHASE_CALL,
			"esp_phasemanage call: state %s (%d)",
			esp_state_name(esp->e_state), i++);

		state = esp->e_state;

#ifdef ESP_PHASE_LOG
		phase_counts[state]++;
		phases[phase_index++] = state;
#endif
		if (state == ACTS_UNKNOWN) {
			action = esp_handle_unknown(esp);
		} else if (state == STATE_FREE || state > ACTS_ENDVEC) {
			esplog(esp, CE_WARN, "lost state in phasemanage");
			action = ACTION_ABORT_ALLCMDS;
		} else {
			action = (*pvecs[state-1]) (esp);
		}

	} while (action == ACTION_PHASEMANAGE);

	TRACE_0(TR_FAC_SCSI, TR_ESP_PHASE_END, "esp_phasemanage end");

#ifdef ESP_PHASE_LOG
	phases[phase_index++] = 0xffff;
#endif
	return (action);
}


static int
esp_handle_unknown(register struct esp *esp)
{
	EPRINTF("esp_handle_unknown:\n");
	LOG_STATE(esp, ACTS_UNKNOWN, esp->e_stat, -1, -1);

	if (esp->e_intr & ESP_INT_DISCON) {

		/*
		 * Okay. What to do now? Let's try (for the time being)
		 * assuming that the target went south and dropped busy,
		 * as a disconnect implies that either we received
		 * a completion or a disconnect message, or that we
		 * had sent an ABORT OPERATION or BUS DEVICE RESET
		 * message. In either case, we expected the disconnect
		 * and should have fielded it elsewhere.
		 *
		 * If we see a chip disconnect here, this is an unexpected
		 * loss of BSY*. Clean up the state of the chip and return.
		 *
		 */

		int msgout = esp->e_cur_msgout[0];
		struct scsi_cmd *sp = CURRENT_CMD(esp);
		int target = Tgt(sp);

		esp_chip_disconnect(esp);

		if (msgout == MSG_HEAD_QTAG) {
			msgout = esp->e_cur_msgout[2];
		}
		EPRINTF4("msgout: %x %x %x, last_msgout=%x\n",
			esp->e_cur_msgout[0], esp->e_cur_msgout[1],
			esp->e_cur_msgout[2], esp->e_last_msgout);

		if (msgout == MSG_ABORT || msgout == MSG_ABORT_TAG ||
		    msgout == MSG_DEVICE_RESET) {
			IPRINTF2 ("Successful %s message to target %d\n",
			    scsi_mname(msgout), Tgt(sp));

			if (sp->cmd_flags & CFLAG_CMDPROXY) {
				sp->cmd_cdb[ESP_PROXY_RESULT] = TRUE;
			}
			if (msgout == MSG_ABORT || msgout == MSG_ABORT_TAG) {
				esp->e_abort++;
			} else if (msgout == MSG_DEVICE_RESET) {
				esp->e_reset++;
				esp->e_offset[target] = 0;
				esp->e_sync_known &= ~(1<<target);
			}
		} else {
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
				sp->cmd_pkt.pkt_reason = CMD_UNX_BUS_FREE;
			LOG_STATE(esp, ACTS_CMD_LOST,
			    esp->e_stat, esp->e_xfer, -1);
#ifdef NOTNOW
			esp_printstate(esp, "unexpected bus free");
			debug_enter("unexpected bus free");
#endif
		}
		return (ACTION_FINISH);
	}

	/*
	 * we call actions here rather than returning to phasemanage
	 * (this is the most frequently called action)
	 */
	switch (esp->e_stat & ESP_PHASE_MASK) {
	case ESP_PHASE_DATA_IN:
	case ESP_PHASE_DATA_OUT:
		New_state(esp, ACTS_DATA);
		return (esp_handle_data(esp));

	case ESP_PHASE_MSG_OUT:
		New_state(esp, ACTS_MSG_OUT);
		return (esp_handle_msg_out(esp));

	case ESP_PHASE_MSG_IN:
		New_state(esp, ACTS_MSG_IN);
		return (esp_handle_msg_in(esp));

	case ESP_PHASE_STATUS:
		Esp_cmd(esp, CMD_FLUSH);
#ifdef	ESP_TEST_PARITY
		if (esp_ptest_status & (1<<Tgt(CURRENT_CMD(esp)))) {
			Esp_cmd(esp, CMD_SET_ATN);
		}
#endif	/* ESP_TEST_PARITY */
		Esp_cmd(esp, CMD_COMP_SEQ);
		New_state(esp, ACTS_C_CMPLT);
		LOG_STATE(esp, ACTS_C_CMPLT, esp->e_stat, -1, -1);
		return (esp_handle_c_cmplt(esp));

	case ESP_PHASE_COMMAND:
		New_state(esp, ACTS_CMD_START);
		return (esp_handle_cmd_start(esp));
	}

	esp_printstate(esp, "Unknown bus phase");
	return (ACTION_RESET);
}

static int
esp_handle_cmd_start(struct esp *esp)
{
	register volatile struct espreg *ep = esp->e_reg;
	struct scsi_cmd *sp = CURRENT_CMD(esp);
	register int amt = sp->cmd_cdblen;
	register u_long cmd_distance;

	EPRINTF("esp_handle_cmd:\n");


	/*
	 * If the cmd is a defined scsi-2 cdb and it'll fit in our dma buffer,
	 * we'll use dma.  If not, we send it one byte at a time and take
	 * forever!
	 */
	if (amt > 0) {
		register caddr_t tp = (caddr_t) esp->e_cmdarea;
		register int i;

		EPRINTF("esp_handle_cmd: send cmd\n");
		for (i = 0; i < amt; i++) {
			*tp++ = sp->cmd_cdbp[i];
		}
		ep->esp_cmd = CMD_FLUSH;

		ESP_DMA_READ(esp, amt, (u_long) esp->e_dmacookie.dmac_address);
		Esp_cmd(esp, CMD_DMA | CMD_TRAN_INFO);
		esp->e_lastcount = amt;
		LOG_STATE(esp, ACTS_CMD, sp->cmd_cdbp[0], -1, -1);
	} else {
		/*
		 * Check for command overflow.
		 */

		cmd_distance =
		    (u_long) sp->cmd_cdbp - (u_long) sp->cmd_pkt.pkt_cdbp;
		if (cmd_distance >= (u_long) CDB_GROUP5) {
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
				sp->cmd_pkt.pkt_reason = CMD_CMD_OVR;
			return (ACTION_ABORT_CURCMD);
		}
		if (cmd_distance == 0) {
			LOG_STATE(esp, ACTS_CMD_START, esp->e_stat,
			    sp->cmd_cdbp[0], -1);
		}

		/*
		 * Stuff next command byte into fifo
		 */

		Esp_cmd(esp, CMD_FLUSH);
		/* prevents problems with CDROM, see 1068706 */
		SET_ESP_COUNT(ep, 1);
		ep->esp_fifo_data = *(sp->cmd_cdbp++);

		Esp_cmd(esp, CMD_TRAN_INFO);
	}

	New_state(esp, ACTS_CMD_DONE);
	return (ACTION_RETURN);
}

static int
esp_handle_cmd_done(register struct esp *esp)
{
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register u_char intr = esp->e_intr;

	EPRINTF("esp_handle_cmd_done\n");


	/*
	 * The NOP command is required following a COMMAND
	 * or MESSAGE OUT phase in order to unlatch the
	 * FIFO flags register. This is needed for all
	 * ESP chip variants.
	 */

	Esp_cmd(esp, CMD_NOP);

	/*
	 * We should have gotten a BUS SERVICE interrupt.
	 * If it isn't that, and it isn't a DISCONNECT
	 * interrupt, we have a "cannot happen" situation.
	 */

	if ((intr & ESP_INT_BUS) == 0) {
		if ((intr & ESP_INT_DISCON) == 0) {
			esp_printstate(esp, "cmd transmission error");
			return (ACTION_ABORT_CURCMD);
		}
	} else {
		sp->cmd_pkt.pkt_state |= STATE_SENT_CMD;
	}

	/*
	 * If we dma'ed out the cdb, we have a little cleanup to do...
	 */
	if (sp->cmd_cdblen > 0) {
		register volatile struct dmaga *dmar = esp->e_dma;
		register int amt, i;

		dmar->dmaga_csr &= ~DMAGA_ENDVMA;
		amt = dmar->dmaga_addr - esp->e_lastdma;
		if (DMAGA_REV(dmar) != ESC1_REV1) {
			if ((i = DMAGA_NEXTBYTE(dmar)) != 0) {
				amt -= (4-i);
			}
		}
		ESP_FLUSH_DMA(dmar);

		if (amt < esp->e_lastcount) {
			i = esp->e_lastcount - amt;
			esplog(esp, CE_WARN, "cmd dma error");
			return (ACTION_ABORT_CURCMD);
		}
	}


	New_state(esp, ACTS_UNKNOWN);
	return (esp_handle_unknown(esp));
}

/*
 * Begin to send a message out
 */

static int
esp_handle_msg_out(register struct esp *esp)
{
	register i;
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register volatile struct espreg *ep = esp->e_reg;
	register u_char *msgout = esp->e_cur_msgout;
	char amt = esp->e_omsglen;

	EPRINTF("esp_handle_msg_out\n");

	/*
	 * Check to make *sure* that we are really
	 * in MESSAGE OUT phase. If the last state
	 * was ACTS_MSG_OUT_DONE, then we are trying
	 * to resend a message that the target stated
	 * had a parity error in it.
	 *
	 * If this is the case, and mark completion reason as CMD_NOMSGOUT.
	 * XXX: Right now, we just *drive* on. Should we abort the command?
	 */

	if ((esp->e_stat & ESP_PHASE_MASK) != ESP_PHASE_MSG_OUT &&
	    esp->e_laststate == ACTS_MSG_OUT_DONE) {
		esplog(esp, CE_WARN,
		    "Target %d refused message resend", Tgt(sp));
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_NOMSGOUT;
		New_state(esp, ACTS_UNKNOWN);
		return (ACTION_PHASEMANAGE);
	}

	/*
	 * Clean the fifo.
	 */

	Esp_cmd(esp, CMD_FLUSH);


	/*
	 * If msg only 1 byte, just dump it in the fifo and go.	 For
	 * multi-byte msgs, dma them to save time.  If we have no
	 * msg to send and we're in msg out phase, send a NOP.
	 *
	 * XXX: If target rejects synch. negotiate, we'll end up
	 *	having to send a nop msg because the esp chip doesn't
	 *	drop ATN* fast enough.
	 */
	if (amt == 1) {
		ep->esp_fifo_data = *msgout;
		ep->esp_cmd = CMD_TRAN_INFO;

	} else if (amt > 1) {
		register caddr_t tp = (caddr_t) esp->e_cmdarea;
		register char i;

		for (i = 0; i < amt; i++)
			*tp++ = *msgout++;
		ESP_DMA_READ(esp, amt, (u_long) esp->e_dmacookie.dmac_address);
		Esp_cmd(esp, CMD_DMA | CMD_TRAN_INFO);
		esp->e_lastcount = amt;
	} else {
		/*
		 * this happens when the target reject the first byte
		 * of an extended msg such as synch negotiate
		 * (see also comment above)
		 */
		ep->esp_fifo_data = *msgout = MSG_NOP;
		esp->e_omsglen = 1;
		Esp_cmd(esp, CMD_TRAN_INFO);
	}

#ifdef	ESPDEBUG
	if (DEBUGGING) {
		auto char buf[256];
		buf[0] = '\0';
		sprintf(&buf[strlen(buf)],
		    "msg out: %s", scsi_mname(esp->e_cur_msgout[0]));
		for (i = 1; i < (int) esp->e_omsglen; i++)
			sprintf(&buf[strlen(buf)],
			    " %x", esp->e_cur_msgout[i]);
		eprintf(esp, "%s\n", buf);
	}
#endif	/* ESPDEBUG */

	New_state(esp, ACTS_MSG_OUT_DONE);
	return (ACTION_RETURN);
}

static int
esp_handle_msg_out_done(register struct esp *esp)
{
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register volatile struct espreg *ep = esp->e_reg;
	register u_char msgout, phase, fifocnt;
	register int target = Tgt(sp);
	int	amt = esp->e_omsglen;

	msgout = esp->e_cur_msgout[0];
	if (msgout == MSG_HEAD_QTAG) {
		msgout = esp->e_cur_msgout[2];
	}
	EPRINTF4("msgout: %x %x %x, last_msgout=%x\n",
		esp->e_cur_msgout[0], esp->e_cur_msgout[1],
		esp->e_cur_msgout[2], esp->e_last_msgout);

	EPRINTF1("esp_handle_msgout_done: msgout=%x\n", msgout);




	/*
	 * If we dma'ed out the msg, we have a little cleanup to do...
	 */
	if (amt > 1) {
		register volatile struct dmaga *dmar = esp->e_dma;
		register int i;

		dmar->dmaga_csr &= ~DMAGA_ENDVMA;
		amt = dmar->dmaga_addr - esp->e_lastdma;
		if (DMAGA_REV(dmar) != ESC1_REV1) {
			if ((i = DMAGA_NEXTBYTE(dmar)) != 0) {
				amt -= (4-i);
			}
		}
		EPRINTF2("xfer= %d(%d)\n", amt, esp->e_lastcount);

		ESP_FLUSH_DMA(dmar);
	}


	/*
	 * If the ESP disconnected, then the message we sent caused
	 * the target to decide to drop BSY* and clear the bus.
	 */

	if (esp->e_intr == ESP_INT_DISCON) {
		if (msgout == MSG_DEVICE_RESET || msgout == MSG_ABORT ||
		    msgout == MSG_ABORT_TAG) {
			esp_chip_disconnect(esp);
			/*
			 * If we sent a device reset msg, then we need to do
			 * a synch negotiate again unless we have already
			 * inhibited synch.
			 */
			if (msgout == MSG_ABORT || msgout == MSG_ABORT_TAG) {
				esp->e_abort++;
			} else if (msgout == MSG_DEVICE_RESET) {
				esp->e_reset++;
				esp->e_offset[target] = 0;
				esp->e_sync_known &= ~(1<<target);
			}
			EPRINTF2 ("Successful %s message to target %d\n",
			    scsi_mname(msgout), target);

			if (sp->cmd_flags & CFLAG_CMDPROXY) {
				sp->cmd_cdb[ESP_PROXY_RESULT] = TRUE;
			}
			return (ACTION_FINISH);
		}
		/*
		 * If the target dropped busy on any other message, it
		 * wasn't expected. We will let the code in esp_phasemanage()
		 * handle this unexpected bus free event.
		 */

		goto out;
	}

	/*
	 * What phase have we transitioned to?
	 */

	phase = esp->e_stat & ESP_PHASE_MASK;

	/*
	 * Save current fifo count
	 */

	fifocnt = FIFO_CNT(ep);

	/*
	 * As per the ESP errata sheets, this must be done for
	 * all ESP chip variants.
	 *
	 * This releases the FIFO counter from its latched state.
	 * Note that we read the fifo counter above prior to doing
	 * this.
	 */

	Esp_cmd(esp, CMD_NOP);

	/*
	 * Clean the fifo? Yes, if and only if we haven't
	 * transitioned to Synchronous DATA IN phase.
	 * The ESP chip manual notes that in the case
	 * that the target has shifted to Synchronous
	 * DATA IN phase, that while the FIFO count
	 * register stays latched up with the number
	 * of bytes not transferred out, that the fifo
	 * itself is cleared and will contain only
	 * the incoming data bytes.
	 *
	 * The manual doesn't state what happens in
	 * other receive cases (transition to STATUS,
	 * MESSAGE IN, or asynchronous DATA IN phase),
	 * but I'll assume that there is probably
	 * a single-byte pad between the fifo and
	 * the SCSI bus which the ESP uses to hold
	 * the currently asserted data on the bus
	 * (known valid by a true REQ* signal). In
	 * the case of synchronous data in, up to
	 * 15 bytes of data could arrive, so the
	 * ESP must have to make room for by clearing
	 * the fifo, but in other cases it can just
	 * hold the current byte until the next
	 * ESP chip command that would cause a
	 * data transfer.
	 * XXX STILL NEEDED????
	 */

	if (fifocnt != 0 && (phase != ESP_PHASE_DATA_IN ||
	    esp->e_offset[target] == 0)) {
		Esp_cmd(esp, CMD_FLUSH);
	}

	/*
	 * If we finish sending a message out, and we are
	 * still in message out phase, then the target has
	 * detected one or more parity errors in the message
	 * we just sent and it is asking us to resend the
	 * previous message.
	 */

	if ((esp->e_intr & ESP_INT_BUS) && phase == ESP_PHASE_MSG_OUT) {
		/*
		 * As per SCSI-2 specification, if the message to
		 * be re-sent is greater than one byte, then we
		 * have to set ATN*.
		 */
		if (amt > 1) {
			Esp_cmd(esp, CMD_SET_ATN);
		}
		esplog(esp, CE_WARN,
		    "SCSI bus MESSAGE OUT phase parity error");
		sp->cmd_pkt.pkt_statistics |= STAT_PERR;
		New_state(esp, ACTS_MSG_OUT);
		return (ACTION_PHASEMANAGE);
	}

	/*
	 * Count that we sent a SYNCHRONOUS DATA TRANSFER message.
	 * (allow for a tag message before the sdtr msg)
	 */

	if (((esp->e_omsglen == 5 && msgout == MSG_EXTENDED &&
	    esp->e_cur_msgout[2] == MSG_SYNCHRONOUS)) ||
	    ((esp->e_omsglen == 7 &&
	    esp->e_cur_msgout[2] == MSG_EXTENDED &&
	    esp->e_cur_msgout[4] == MSG_SYNCHRONOUS))) {
		esp->e_sdtr++;
	}

out:
	esp->e_last_msgout = msgout;
	esp->e_omsglen = 0;
	New_state(esp, ACTS_UNKNOWN);
	return (esp_handle_unknown(esp));
}


static int
esp_handle_clearing(register struct esp *esp)
{
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register u_char lmsg = esp->e_last_msgin;

	EPRINTF("esp_handle_clearing:\n");

	if (esp->e_laststate == ACTS_C_CMPLT ||
	    esp->e_laststate == ACTS_MSG_IN_DONE) {
		if (INTPENDING(esp)) {
			register volatile struct espreg *ep = esp->e_reg;
			esp->e_step = (ep->esp_step & ESP_STEP_MASK);
			if (esp->e_options & ESP_OPT_MASK_OFF_STAT) {
				esp->e_stat = ep->esp_stat & ~ESP_STAT_RES;
			} else {
				esp->e_stat = ep->esp_stat;
			}
			esp->e_intr = ep->esp_intr;
			if (esp->e_intr & ESP_INT_RESET) {
				return (ACTION_RESET);
			}
		} else {
			/*
			 * change e_laststate for the next time around
			 */
			esp->e_laststate = ACTS_CLEARING;
			return (ACTION_RETURN);
		}
	}


	if (esp->e_intr != ESP_INT_DISCON) {
		if (lmsg != MSG_LINK_CMPLT && lmsg != MSG_LINK_CMPLT_FLAG) {

			/*
			 * If the chip/target didn't disconnect from the
			 * bus, that is a gross fatal error.
			 */
			esplog (esp, CE_WARN,
			    "Target %d didn't disconnect after sending %s",
			    Tgt(sp), scsi_mname(lmsg));
			if (sp->cmd_pkt.pkt_reason ==  CMD_CMPLT)
				sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
#ifdef ESPDEBUG_NOTNOW
			IPRINTF4("msgout: %x %x %x, last_msgout=%x\n",
				esp->e_cur_msgout[0], esp->e_cur_msgout[1],
				esp->e_cur_msgout[2], esp->e_last_msgout);
			IPRINTF1("last msgin=%x\n", lmsg);
			esp_dump_state(esp);
			debug_enter("no disconnect");
#endif
			return (ACTION_ABORT_CURCMD);
#ifdef LINKED_CMD
		} else {
			/*
			 * In this case, the last message in was a 'linked
			 * command complete' message and the target stays
			 * connected. We don't fiddle with any of the
			 * settings on the ESP chip. We return state
			 * such that the completing command is finished
			 * up and depend upon the finish routine to
			 * handle the case that a new command has to
			 * be available to start right away for this target.
			 */

			IPRINTF("esp_handle_clearing: linked\n");
			esp->e_last_msgout = 0xff;
			esp->e_omsglen = 0;
			return (esp_finish(esp));
#endif /* LINKED_CMD */
		}
	}

	/*
	 * At this point the ESP chip has disconnected. The bus should
	 * be either quiet or someone may be attempting a reselection
	 * of us (or somebody else). Call the routine that sets the
	 * chip back to a correct and known state.
	 */

#ifdef ESP_TEST_TIMEOUT
	if (esp_ttest_slow_reconnect & (1 << Tgt(sp))) {
		esp_ttest_slow_reconnect = 0;
		drv_usecwait(5000000);	/* 5 sec busy wait */
	}
#endif
	esp_chip_disconnect(esp);

	/*
	 * If the last message in was a disconnect, search
	 * for new work to do, else return to call esp_finish()
	 */

	if (lmsg == MSG_DISCONNECT) {
		int i;

		sp->cmd_pkt.pkt_statistics |= STAT_DISCON;
		sp->cmd_flags |= CFLAG_CMDDISC;
#ifdef ESPDEBUG
		esp->e_disconnects++;
#endif
		esp->e_ndisc++;
		New_state(esp, STATE_FREE);
		ASSERT(esp->e_cur_slot != UNDEFINED);
		EPRINTF2 ("disconnecting %d.%d\n", Tgt(sp), Lun(sp));

		if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
			register short slot = esp->e_cur_slot;
			register struct t_slots *tag_slots = esp->e_tagQ[slot];

			esp->e_slots[slot] = NULL;

			i = sp->cmd_pkt.pkt_time - tag_slots->e_timebase;

			if (i == 0) {
				EPRINTF("dup timeout\n");
				(tag_slots->e_dups)++;
			} else if (i > 0) {
				EPRINTF("new timeout\n");
				tag_slots->e_timeout = tag_slots->e_timebase =
				    sp->cmd_pkt.pkt_time;
				tag_slots->e_dups = 0;
			}
		}
		esp->e_last_slot = esp->e_cur_slot;
		esp->e_cur_slot = UNDEFINED;

		/*
		 * start a cmd here to save time
		 */
		if (esp_ustart(esp, esp->e_last_slot, NEW_CMD)) {
			return (ACTION_RETURN);
		}
		esp->e_last_msgout = 0xff;
		esp->e_omsglen = 0;
		return (ACTION_RETURN);
	} else {
		esp->e_last_msgout = 0xff;
		esp->e_omsglen = 0;
		return (esp_finish(esp));
	}
}

static int
esp_handle_data(struct esp *esp)
{
	register u_long end, amt;
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register int sending;

	EPRINTF("esp_handle_data:\n");

	if (IS_53C90(esp)) {
		Esp_cmd(esp, CMD_NOP);	/* per ESP errata sheet */
	}

	if ((sp->cmd_flags & CFLAG_DMAVALID) == 0) {
		esp_printstate(esp, "unexpected data phase");
		/*
		 * XXX: This isn't the right reason
		 */
bad:
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
		return (ACTION_ABORT_CURCMD);
	} else {
		sending = (sp->cmd_flags & CFLAG_DMASEND)? 1 : 0;
	}

	/*
	 * Make sure our counts are in good shape
	 */

	if (sp->cmd_flags & CFLAG_CHKSEG) {
		struct sd_seg *segp = sp->cmd_dsegp;

		if (sp->cmd_data < segp->sd_off ||
		    sp->cmd_data > segp->sd_off + segp->sd_cnt) {
			/*
			 * We don't support multiple segments yet, so
			 * this is a 'cannot happen'.
			 */
			esplog(esp, CE_WARN, "No support for multiple segs\n");
			goto bad;
		} else {
			/*
			 * Make sure that the current segment's count
			 * field is no larger than the data offset
			 */
			segp->sd_cnt = sp->cmd_data - segp->sd_off;
		}
		sp->cmd_flags ^= CFLAG_CHKSEG;
	}

	/*
	 * And make sure our DMA pointers are in good shape.
	 */

	/*
	 * Because SCSI is SCSI, the current DMA pointer has got to be
	 * greater than or equal to our DMA base address. All other cases
	 * that might have affected this always set curaddr to be >=
	 * to the DMA base address.
	 */
	ASSERT(sp->cmd_curaddr >= sp->cmd_dmacookie.dmac_address);
	end = sp->cmd_dmacookie.dmac_address + sp->cmd_dmacookie.dmac_size;

	EPRINTF4("cmd_data=%x, dmacount=%x, curaddr=%x, end=%x\n",
		    sp->cmd_data, sp->cmd_dmacount, sp->cmd_curaddr, end);
	EPRINTF1("dmawinsize = %x\n", sp->cmd_dmawinsize);

	if ((sp->cmd_data >= sp->cmd_dmacount) ||
	    (sp->cmd_curaddr >= end && sp->cmd_dmawinsize == 0)) {
		register int slot = Tgt(sp) * NTARGETS | Lun(sp);

		IPRINTF4("cmd_data=%x, dmacount=%x, curaddr=%x, end=%x\n",
		    sp->cmd_data, sp->cmd_dmacount, sp->cmd_curaddr, end);
		IPRINTF1("dmawinsize = %x\n", sp->cmd_dmawinsize);

		esp_printstate(esp, "data transfer overrun");

		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_DATA_OVR;
		/*
		 * A fix for bug id 1048141- if we get data transfer
		 * overruns, assume we have a weak scsi bus. Note that
		 * this won't catch consistent underruns or other
		 * noise related syndromes.
		 */
		esp_sync_backoff(esp, sp, slot);
		goto bad;

	} else if (sp->cmd_curaddr >= end && sp->cmd_dmawinsize) {
		u_long off;
		u_int len;

		if (ddi_dma_curwin(sp->Handle, (off_t *)&off, &len)) {
			esplog(esp, CE_WARN, "no dma window?");
			goto bad;
		}
		if (sp->cmd_data >= off + len || sp->cmd_data < off) {
			/*
			 * We can assume power of two for len.
			 */
			off = (sp->cmd_data & ~(len - 1));
			if (ddi_dma_movwin(sp->Handle, (off_t *)&off,
			    &len, &sp->Cookie)) {
				esplog (esp, CE_WARN,
				    "cannot set new dma window");
				goto bad;
			}
		}
		sp->cmd_dmawinsize = len;
		sp->cmd_curaddr = sp->Cookie.dmac_address;
		end = sp->cmd_curaddr + sp->Cookie.dmac_size;
		EPRINTF2("Window shift to %x %x\n",
		    sp->Cookie.dmac_address, sp->Cookie.dmac_size);
	}

	amt = end - sp->cmd_curaddr;
	if (ESP_MAX_DMACOUNT < amt)
		amt = ESP_MAX_DMACOUNT;

	/*
	 * Make sure that we don't cross a boundary we can't handle
	 */
	end = sp->cmd_curaddr + amt;
	if ((end & ~esplim->dlim_cntr_max) !=
	    (sp->cmd_curaddr & ~esplim->dlim_cntr_max)) {
		EPRINTF3("curaddr %x curaddr+amt %x cntr_max %x\n",
		    sp->cmd_curaddr, end, esplim->dlim_cntr_max);
		amt = (end & ~esplim->dlim_cntr_max) - sp->cmd_curaddr;
		if (amt == 0 || amt > ESP_MAX_DMACOUNT) {
			esplog (esp, CE_WARN, "illegal dma boundary? %x", amt);
			goto bad;
		}
	}

	end = sp->cmd_dmacookie.dmac_address +
	    sp->cmd_dmacount - sp->cmd_curaddr;
	if (amt > end) {
		EPRINTF4("ovflow amt %x s.b. %x curaddr %x count %x\n",
		    amt, end, sp->cmd_curaddr, sp->cmd_dmacount);
		amt = end;
	}


	esp->e_lastcount = amt;
#ifdef	ESPDEBUG
	esp->e_xfer = amt;
#endif	/* ESPDEBUG */

	EPRINTF4 ("%d.%d cmd 0x%x to xfer %x\n", Tgt(sp), Lun(sp),
	    sp->cmd_pkt.pkt_cdbp[0], amt);

	if ((esp->e_stat & ESP_PHASE_MASK) == ESP_PHASE_DATA_OUT) {
		if (!sending) {
			esplog(esp, CE_WARN,
			    "unwanted data out for Target %d", Tgt(sp));
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
				sp->cmd_pkt.pkt_reason = CMD_DMA_DERR;
			return (ACTION_ABORT_CURCMD);
		}
		ESP_DMA_READ(esp, amt, sp->cmd_curaddr);
		LOG_STATE(esp, ACTS_DATAOUT, esp->e_stat, amt, -1);
	} else {
		if (sending) {
			esplog (esp, CE_WARN,
			    "unwanted data in for Target %d", Tgt(sp));
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
				sp->cmd_pkt.pkt_reason = CMD_DMA_DERR;
			return (ACTION_ABORT_CURCMD);
		}
		ESP_DMA_WRITE(esp, amt, sp->cmd_curaddr);
		LOG_STATE(esp, ACTS_DATAIN, esp->e_stat, amt, -1);
	}


#ifdef	ESP_TEST_PARITY
	if (!sending && (esp_ptest_data_in & (1<<Tgt(sp)))) {
		Esp_cmd(esp, CMD_SET_ATN);
	}
#endif	/* ESP_TEST_PARITY */
	Esp_cmd(esp, CMD_TRAN_INFO|CMD_DMA);
	New_state(esp, ACTS_DATA_DONE);

	return (ACTION_RETURN);
}

static int
esp_handle_data_done(register struct esp *esp)
{
	register volatile struct espreg *ep = esp->e_reg;
	register volatile struct dmaga *dmar = esp->e_dma;
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register u_long xfer_amt;
	char spurious_data, do_drain_fifo, was_sending;
	register u_char stat, tgt, fifoamt;

	EPRINTF("esp_handle_data_done");

	tgt = Tgt(sp);
	stat = esp->e_stat;
	was_sending = (sp->cmd_flags & CFLAG_DMASEND) ? 1 : 0;
	spurious_data = do_drain_fifo = 0;

	/*
	 * Check for DMAGA errors (parity or memory fault)
	 */

	if (dmar->dmaga_csr & DMAGA_ERRPEND) {
		/*
		 * It would be desirable to set the ATN* line and attempt to
		 * do the whole schmear of INITIATOR DETECTED ERROR here,
		 * but that is too hard to do at present.
		 */
		esplog(esp, CE_WARN, "Unrecoverable DMA error on dma %s",
		    (was_sending) ? "send" : "receive");
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
#ifdef ESPDEBUG
		debug_enter("unrecoverable DMA error");
#endif
		return (ACTION_RESET);
	}

	/*
	 * Data Receive conditions:
	 *
	 * Check for parity errors. If we have a parity error upon
	 * receive, the ESP chip has asserted ATN* for us already.
	 *
	 * For Rev-1 and Rev-2 dma gate arrays,
	 * make sure the last bytes have flushed.
	 */

	if (!was_sending) {
#ifdef	ESP_TEST_PARITY
		if (esp_ptest_data_in & (1<<tgt)) {
			esp_ptest_data_in = 0;
			stat |= ESP_STAT_PERR;
		}
#endif	/* ESP_TEST_PARITY */
		if (stat & ESP_STAT_PERR) {
			esplog (esp, CE_WARN,
			    "SCSI bus DATA IN phase parity error");
			esp->e_cur_msgout[0] = MSG_INITIATOR_ERROR;
			esp->e_omsglen = 1;
			sp->cmd_pkt.pkt_statistics |= STAT_PERR;
		}

		ESP_DRAIN_DMA(dmar);
	} else {
		/*
		 * clear state of dma gate array
		 */

		ESP_FLUSH_DMA(dmar)
	}

	/*
	 * Check to make sure we're still connected to the target.
	 * If the target dropped the bus, that is a fatal error.
	 * We don't even attempt to count what we were transferring
	 * here. Let esp_handle_unknown clean up for us.
	 */

	if (esp->e_intr != ESP_INT_BUS) {
		New_state(esp, ACTS_UNKNOWN);
		return (ACTION_PHASEMANAGE);
	}

	/*
	 * Figure out how far we got.
	 * Latch up fifo amount first.
	 */

	fifoamt = FIFO_CNT(ep);

	if (stat & ESP_STAT_XZERO) {
		xfer_amt = esp->e_lastcount;
	} else {
		GET_ESP_COUNT(ep, xfer_amt);
		xfer_amt = esp->e_lastcount - xfer_amt;
	}
	/*
	 * Unconditionally knock off by the amount left
	 * in the fifo if we were sending out the SCSI bus.
	 *
	 * If we were receiving from the SCSI bus, believe
	 * what the chip told us (either XZERO or by the
	 * value calculated from the counter register).
	 * The reason we don't look at the fifo for
	 * incoming data is that in synchronous mode
	 * the fifo may have further data bytes, and
	 * for async mode we assume that all data in
	 * the fifo will have been transferred before
	 * the esp asserts an interrupt.
	 */

	if (was_sending) {
		xfer_amt -= fifoamt;
	}

	/*
	 * If this was a synchronous transfer, flag it.
	 * Also check for the errata condition of long
	 * last REQ/ pulse for some synchronous targets
	 */

	if (esp->e_offset[tgt]) {

		/*
		 * flag that a synchronous data xfer took place
		 */

		sp->cmd_pkt.pkt_statistics |= STAT_SYNC;
#ifdef ESPDEBUG
		esp->e_nsync++;
#endif

		if (IS_53C90(esp)) {
			static char *spur =
			    "Spurious %s phase from target %d\n";
			u_char phase;

			/*
			 * Okay, latch up new status register value
			 */

			/*
			 * Get a new stat from the esp chip register.
			 */

			esp->e_stat = stat = phase = ep->esp_stat;
			phase &= ESP_PHASE_MASK;

			/*
			 * Now, if we're still (maybe) in a data phase,
			 * check to be real sure that we are...
			 */

			if (phase == ESP_PHASE_DATA_IN) {
				if (FIFO_CNT(ep) == 0)
					spurious_data = 1;
			} else if (phase == ESP_PHASE_DATA_OUT) {
				if ((ep->esp_fifo_flag & ESP_FIFO_ONZ) == 0)
					spurious_data = -1;
			}

			if (spurious_data) {
				Esp_cmd(esp, CMD_MSG_ACPT);
				esplog (esp, CE_WARN,
				    spur, (spurious_data < 0) ?
				    "data out": "data in", tgt);

				/*
				 * It turns out that this can also
				 * come about if the target resets
				 * (and goes back to async SCSI mode)
				 * and we don't know about it.
				 *
				 * The degenerate case for this is
				 * turning off a lunchbox- this clears
				 * it's state. The trouble is is that
				 * we'll get a check condition (likely)
				 * on the next command after a power-cycle
				 * for this target, but we'll have to
				 * go into a DATA IN phase to pick up
				 * the sense information for the Request
				 * Sense that will likely follow that
				 * Check Condition.
				 *
				 * As a temporary fix, I'll clear
				 * the 'sync_known' flag for this
				 * target so that the next selection
				 * for this target will renegotiate
				 * the sync protocol to be followed.
				 */

				esp->e_sync_known &= ~(1<<tgt);
			}
			if (spurious_data == 0 && was_sending)
				do_drain_fifo = 1;
		} else {
			/*
			 * The need to handle for the ESP100A the case
			 * of turning off/on a target, thus destroying
			 * it's sync. setting is covered in esp_finish()
			 * where a CHECK CONDITION status causes the
			 * esp->e_sync_known flag to be cleared.
			 *
			 * If we are doing synchronous DATA OUT,
			 * we should probably drain the fifo.
			 * If we are doing synchronous DATA IN,
			 * we really don't dare do that (in case
			 * we are going from data phase to data
			 * phase).
			 */

			if (was_sending)
				do_drain_fifo = 1;
		}
	} else {
		/*
		 * If we aren't doing Synchronous Data Transfers,
		 * definitely offload the fifo.
		 */
		do_drain_fifo = 1;
	}

	/*
	 * Drain the fifo here of any left over
	 * that weren't transferred (if desirable).
	 */

	if (do_drain_fifo) {
		Esp_cmd(esp, CMD_FLUSH);
	}

	/*
	 * adjust pointers...
	 */

	sp->cmd_data += xfer_amt;
	sp->cmd_curaddr += xfer_amt;
	sp->cmd_dsegp->sd_cnt += xfer_amt;

#ifdef	ESPDEBUG
	if ((scsi_options & SCSI_DEBUG_HA) || espdebug > 1 ||
	    (espdebug > 1 && esp->e_lastcount >= 0x200 && xfer_amt & 0x1ff)) {
		eprintf (esp,
		    "DATA %s phase for %d.%d did 0x%x of 0x%x bytes\n",
		    (was_sending)? "OUT" : "IN", tgt, Lun(sp),
		    xfer_amt, esp->e_lastcount);
		esp_stat_int_print(esp);
#ifdef NOTYET
		esp_dump_datasegs(sp);
#endif
	}
#endif	/* ESPDEBUG */

	sp->cmd_pkt.pkt_state |= STATE_XFERRED_DATA;
	New_state(esp, ACTS_UNKNOWN);
	if (spurious_data == 0) {
		stat &= ESP_PHASE_MASK;
		if (stat == ESP_PHASE_DATA_IN || stat == ESP_PHASE_DATA_OUT) {
			esp->e_state = ACTS_DATA;
			return (esp_handle_data(esp));
		} else {
			return (esp_handle_unknown(esp));
		}
	} else {
		return (ACTION_RETURN);
	}
}

static int
esp_handle_c_cmplt(register struct esp *esp)
{
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	volatile struct espreg *ep = esp->e_reg;
	register u_char sts, msg, msgout, intr, perr;

	EPRINTF("esp_handle_c_cmplt:\n");


	/*
	 * if target is fast, we can get cmd. completion by the time we get
	 * here. Otherwise, we'll have to taken an interrupt.
	 */
	if (esp->e_laststate == ACTS_UNKNOWN) {
		if (INTPENDING(esp)) {
			esp->e_step = (ep->esp_step & ESP_STEP_MASK);
			if (esp->e_options & ESP_OPT_MASK_OFF_STAT) {
				esp->e_stat = ep->esp_stat & ~ESP_STAT_RES;
			} else {
				esp->e_stat = ep->esp_stat;
			}
			esp->e_intr = intr = ep->esp_intr;
			if (intr & ESP_INT_RESET) {
				return (ACTION_RESET);
			}
		} else {
			/*
			 * change e_laststate for the next time around
			 */
			esp->e_laststate = ACTS_C_CMPLT;
			return (ACTION_RETURN);
		}
	} else {
		intr = esp->e_intr;
	}

#ifdef	ESP_TEST_PARITY
	if (esp_ptest_status & (1<<Tgt(sp))) {
		esp_ptest_status = 0;
		esp->e_stat |= ESP_STAT_PERR;
	} else if ((esp_ptest_msgin & (1<<Tgt(sp))) && esp_ptest_msg == 0) {
		Esp_cmd(esp, CMD_SET_ATN);
		esp_ptest_msgin = 0;
		esp_ptest_msg = -1;
		esp->e_stat |= ESP_STAT_PERR;
	}
#endif	/* ESP_TEST_PARITY */

	if (intr == ESP_INT_DISCON) {
		New_state(esp, ACTS_UNKNOWN);
		return (esp_handle_unknown(esp));
	}

	if ((perr = (esp->e_stat & ESP_STAT_PERR)) != 0) {
		sp->cmd_pkt.pkt_statistics |= STAT_PERR;
	}

	msgout = 0;
	msg = sts = 0xff;

	/*
	 * The ESP manuals state that this sequence completes
	 * with a BUS SERVICE interrupt if just the status
	 * byte was received, else a FUNCTION COMPLETE interrupt
	 * if both status and a message was received.
	 *
	 * The manuals also state that ATN* is asserted if
	 * bad parity is detected.
	 *
	 * The one case that we cannot handle is where we detect
	 * bad parity for the status byte, but the target refuses
	 * to go to MESSAGE OUT phase right away. This means that
	 * if that happens, we will misconstrue the parity error
	 * to be for the completion message, not the status byte.
	 */
	if (intr & ESP_INT_FCMP) {
		sts = ep->esp_fifo_data;	/* assume good status byte */
		esp->e_last_msgin = esp->e_imsgarea[0] = msg =
		    ep->esp_fifo_data;
		if (perr) {
			esplog (esp, CE_WARN, msginperr);
			msgout = MSG_MSG_PARITY;
		}
	} else if (intr == ESP_INT_BUS) {
		/*
		 * We only got the status byte.
		 */
		sts = ep->esp_fifo_data;

		IPRINTF1("esp_handle_cmd_cmplt: sts=%x, no msg byte\n", sts);

		if (perr) {
			/*
			 * If we get a parity error on a status byte
			 * assume that it was a CHECK CONDITION
			 */
			sts = STATUS_CHECK;
			esplog (esp, CE_WARN,
			    "SCSI bus STATUS phase parity error");
			msgout = MSG_INITIATOR_ERROR;
		}
	} else {
		EPRINTF("esp_handle_cmd_cmplt: unexpected int\n");
		New_state(esp, ACTS_UNKNOWN);
		return (esp_handle_unknown(esp));
	}

	if (sts != 0xff) {
		sp->cmd_pkt.pkt_state |= STATE_GOT_STATUS;
		*(sp->cmd_scbp) = sts;
		EPRINTF1 ("Status=0x%x\n", sts);
	}
	LOG_STATE(esp, ACTS_STATUS, esp->e_stat, sts, msg);

	if (msgout == 0) {
		EPRINTF1 ("Completion Message=%s\n", scsi_mname(msg));
#ifdef LINKED_CMDS
		if (msg == MSG_COMMAND_COMPLETE ||
		    msg == MSG_LINK_CMPLT ||
		    msg == MSG_LINK_CMPLT_FLAG) {
#else
		if (msg == MSG_COMMAND_COMPLETE) {
#endif
			/*
			 * Actually, if the message was a 'linked command
			 * complete' message, the target isn't going to be
			 * clearing the bus.
			 */
			New_state(esp, ACTS_CLEARING);
		} else {
			esp->e_imsglen = 1;
			esp->e_imsgindex = 1;
			New_state(esp, ACTS_MSG_IN_DONE);
			return (esp_handle_msg_in_done(esp));
		}
	} else {
		esp->e_cur_msgout[0] = msgout;
		esp->e_omsglen = 1;
		New_state(esp, ACTS_UNKNOWN);
	}
	LOG_STATE(esp, ACTS_C_CMPLT, esp->e_stat, esp->e_xfer, -1);

	if (intr != ESP_INT_BUS) {
		/*
		 * do not give a MSG_ACPT if we are not in msg phase anymore
		 * and the target already dropped off the bus
		 * this would cause illegal command interrupts and all sorts
		 * of nasty recovery actions
		 * do not use the latched version because it may be obsolete
		 * by now
		 */
		esp->e_stat = esp->e_reg->esp_stat;
		if ((esp->e_stat & (ESP_STAT_MSG | ESP_STAT_CD)) ==
		    (ESP_STAT_MSG | ESP_STAT_CD))
			Esp_cmd(esp, CMD_MSG_ACPT);
		if (esp->e_state == ACTS_CLEARING) {
			return (esp_handle_clearing(esp));
		}
		return (ACTION_RETURN);
	} else {
		if (esp->e_state == ACTS_UNKNOWN) {
			return (esp_handle_unknown(esp));
		}
		return (ACTION_PHASEMANAGE);
	}
}

static int
esp_handle_msg_in(register struct esp *esp)
{
	EPRINTF("esp_handle_msg_in\n");

	/*
	 * Pick up a message byte.
	 * Clear the FIFO so we
	 * don't get confused.
	 */

	Esp_cmd(esp, CMD_FLUSH);
	if (IS_53C90(esp)) {
		Esp_cmd(esp, CMD_NOP);
	}
	Esp_cmd(esp, CMD_TRAN_INFO);
	esp->e_imsglen = 1;
	esp->e_imsgindex = 0;
	New_state(esp, ACTS_MSG_IN_DONE);

	/*
	 * give a little extra time by returning to phasemanage
	 */
	return (ACTION_PHASEMANAGE);
}

/*
 * We come here after issuing a MSG_ACCEPT
 * command and are expecting more message bytes.
 * The ESP should be asserting a BUS SERVICE
 * interrupt status, but may have asserted
 * a different interrupt in the case that
 * the target disconnected and dropped BSY*.
 *
 * In the case that we are eating up message
 * bytes (and throwing them away unread) because
 * we have ATN* asserted (we are trying to send
 * a message), we do not consider it an error
 * if the phase has changed out of MESSAGE IN.
 */


static int
esp_handle_more_msgin(register struct esp *esp)
{
	EPRINTF("esp_handle_more_msgin\n");

	if (esp->e_intr & ESP_INT_BUS) {
		if ((esp->e_stat & ESP_PHASE_MASK) == ESP_PHASE_MSG_IN) {
			/*
			 * Fetch another byte of a message in.
			 */
			Esp_cmd(esp, CMD_TRAN_INFO);
			New_state(esp, ACTS_MSG_IN_DONE);
			return (ACTION_RETURN);
		}

		/*
		 * If we were gobbling up a message and we have
		 * changed phases, handle this silently, else
		 * complain. In either case, we return to let
		 * esp_phasemanage() handle things.
		 *
		 * If it wasn't a BUS SERVICE interrupt,
		 * let esp_phasemanage() find out if the
		 * chip disconnected.
		 */

		if (esp->e_imsglen != 0) {
			esplog (esp, CE_WARN,
			    "Premature end of extended message");
		}
	}
	New_state(esp, ACTS_UNKNOWN);
	return (esp_handle_unknown(esp));
}

static int
esp_handle_msg_in_done(register struct esp *esp)
{
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register volatile struct espreg *ep = esp->e_reg;
	register sndmsg = 0;
	register u_char msgin;

	EPRINTF("esp_handle_msg_in_done:\n");
	if (esp->e_laststate == ACTS_MSG_IN) {
		if (INTPENDING(esp)) {
			esp->e_step = (ep->esp_step & ESP_STEP_MASK);
			if (esp->e_options & ESP_OPT_MASK_OFF_STAT) {
				esp->e_stat = ep->esp_stat & ~ESP_STAT_RES;
			} else {
				esp->e_stat = ep->esp_stat;
			}
			esp->e_intr = ep->esp_intr;
			if (esp->e_intr & ESP_INT_RESET) {
				return (ACTION_RESET);
			}
		} else {
			/*
			 * change e_laststate for the next time around
			 */
			esp->e_laststate = ACTS_MSG_IN_DONE;
			return (ACTION_RETURN);
		}
	}

	/*
	 * We can be called here for both the case where
	 * we had requested the ESP chip to fetch a message
	 * byte from the target (at the target's request).
	 * We can also be called in the case where we had
	 * been using the CMD_COMP_SEQ command to pick up
	 * both a status byte and a completion message from
	 * a target, but where the message wasn't one of
	 * COMMAND COMPLETE, LINKED COMMAND COMPLETE, or
	 * LINKED COMMAND COMPLETE (with flag). This is a
	 * legal (albeit extremely unusual) SCSI bus trans-
	 * -ition, so we have to handle it.
	 */

	if (esp->e_laststate != ACTS_C_CMPLT) {
#ifdef	ESP_TEST_PARITY
reloop:
#endif	/* ESP_TEST_PARITY */

		if (esp->e_intr & ESP_INT_DISCON) {
			esplog (esp, CE_WARN,
			    "premature end of input message");
			New_state (esp, ACTS_UNKNOWN);
			return (ACTION_PHASEMANAGE);
		}

		/*
		 * Note that if e_imsglen is zero, then we are skipping
		 * input message bytes, so there is no reason to look for
		 * parity errors.
		 */

		if (esp->e_imsglen != 0 && (esp->e_stat & ESP_STAT_PERR)) {

			esplog (esp, CE_WARN, msginperr);
			sndmsg = MSG_MSG_PARITY;
			sp->cmd_pkt.pkt_statistics |= STAT_PERR;
			Esp_cmd(esp, CMD_FLUSH);

		} else if ((msgin = (FIFO_CNT(ep))) != 1) {

			/*
			 * If we have got more than one byte in the fifo,
			 * that is a gross screwup, and we should let the
			 * target know that we have completely fouled up.
			 */
			eprintf(esp, "fifocount=%x\n", msgin);
			esp_printstate(esp, "input message botch");
			sndmsg = MSG_INITIATOR_ERROR;
			Esp_cmd(esp, CMD_FLUSH);
			esplog (esp, CE_WARN, "input message botch");

		} else if (esp->e_imsglen == 0) {


			/*
			 * If we are in the middle of gobbling up and throwing
			 * away a message (due to a previous message input
			 * error), drive on.
			 */

			msgin = ep->esp_fifo_data;
			New_state(esp, ACTS_MSG_IN_MORE);

		} else {
			esp->e_imsgarea[esp->e_imsgindex++] =
			    msgin = ep->esp_fifo_data;
		}

	} else {
		/*
		 * In this case, we have been called (from
		 * esp_handle_c_cmplt()) with the message
		 * already stored in the message array.
		 */

		msgin = esp->e_imsgarea[0];
	}


	/*
	 * Process this message byte (but not if we are
	 * going to be trying to send back some error
	 * anyway)
	 */

	if (sndmsg == 0 && esp->e_imsglen != 0) {

		if (esp->e_imsgindex < esp->e_imsglen) {

			EPRINTF2 ("message byte %d: 0x%x\n",
			    esp->e_imsgindex-1,
			    esp->e_imsgarea[esp->e_imsgindex-1]);

			New_state(esp, ACTS_MSG_IN_MORE);

		} else if (esp->e_imsglen == 1) {

#ifdef	ESP_TEST_PARITY
			if ((esp_ptest_msgin & (1<<Tgt(sp))) &&
			    esp_ptest_msg == msgin) {
				esp_ptest_msgin = 0;
				esp_ptest_msg = -1;
				Esp_cmd(esp, CMD_SET_ATN);
				esp->e_stat |= ESP_STAT_PERR;
				esp->e_imsgindex -= 1;
				goto reloop;
			}
#endif	/* ESP_TEST_PARITY */

			sndmsg = esp_onebyte_msg(esp);

		} else if (esp->e_imsglen == 2) {
#ifdef	ESP_TEST_PARITY
			if (esp_ptest_emsgin & (1<<Tgt(sp))) {
				esp_ptest_emsgin = 0;
				Esp_cmd(esp, CMD_SET_ATN);
				esp->e_stat |= ESP_STAT_PERR;
				esp->e_imsgindex -= 1;
				goto reloop;
			}
#endif	/* ESP_TEST_PARITY */

			if (esp->e_imsgarea[0] ==  MSG_EXTENDED) {
				static char *tool =
				    "Extended message 0x%x is too long";

				/*
				 * Is the incoming message too long
				 * to be stored in our local array?
				 */

				if ((int)(msgin+2) > IMSGSIZE) {
					esplog(esp, CE_WARN,
					    tool, esp->e_imsgarea[0]);
					sndmsg = MSG_REJECT;
				} else {
					esp->e_imsglen = msgin + 2;
					New_state(esp, ACTS_MSG_IN_MORE);
				}
			} else {
				sndmsg = esp_twobyte_msg(esp);
			}

		} else {
			sndmsg = esp_multibyte_msg(esp);
		}
	}

	if (sndmsg < 0) {
		/*
		 * If sndmsg is less than zero, one of the subsidiary
		 * routines needs to return some other state than
		 * ACTION_RETURN.
		 */
		return (-sndmsg);
	} else if (sndmsg > 0) {
		if (IS_1BYTE_MSG(sndmsg)) {
			esp->e_omsglen = 1;
		}
		esp->e_cur_msgout[0] = (u_char) sndmsg;
		/*
		 * The target is not guaranteed to go to message out
		 * phase, period. Moreover, until the entire incoming
		 * message is transferred, the target may (and likely
		 * will) continue to transfer message bytes (which
		 * we will have to ignore).
		 *
		 * In order to do this, we'll go to 'infinite'
		 * message in handling by setting the current input
		 * message length to a sentinel of zero.
		 *
		 * This works regardless of the message we are trying
		 * to send out. At the point in time which we want
		 * to send a message in response to an incoming message
		 * we do not care any more about the incoming message.
		 *
		 * If we are sending a message in response to detecting
		 * a parity error on input, the ESP chip has already
		 * set ATN* for us, but it doesn't hurt to set it here
		 * again anyhow.
		 */

		Esp_cmd(esp, CMD_SET_ATN);
		New_state(esp, ACTS_MSG_IN_MORE);
		esp->e_imsglen = 0;
	}
	/*
	 * do not give a MSG_ACPT if we are not in msg phase anymore
	 * and the target already dropped off the bus
	 */
	esp->e_stat = esp->e_reg->esp_stat;
	if ((esp->e_stat & (ESP_STAT_MSG | ESP_STAT_CD)) ==
	    (ESP_STAT_MSG | ESP_STAT_CD))
		Esp_cmd(esp, CMD_MSG_ACPT);

	if ((esp->e_laststate == ACTS_MSG_IN_DONE) &&
	    (esp->e_state == ACTS_CLEARING)) {
		return (esp_handle_clearing(esp));
	}
	return (ACTION_RETURN);
}

static int
esp_onebyte_msg(register struct esp *esp)
{
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register int msgout = 0;
	register u_char msgin = esp->e_last_msgin = esp->e_imsgarea[0];
	register tgt = Tgt(sp);

	EPRINTF("esp_onebyte_msg\n");

	if (msgin & MSG_IDENTIFY) {
		/*
		 * How did we get here? We should only see identify
		 * messages on a reconnection, but we'll handle this
		 * fine here (just in case we get this) as long as
		 * we believe that this is a valid identify message.
		 *
		 * For this to be a valid incoming message,
		 * bits 6-4 must must be zero. Also, the
		 * bit that says that I'm an initiator and
		 * can support disconnection cannot possibly
		 * be set here.
		 */

		char garbled = ((msgin & (BAD_IDENTIFY|INI_CAN_DISCON)) != 0);

		esplog (esp, CE_WARN, "%s message 0x%x from Target %d",
		    garbled ? "Garbled" : "Identify", msgin, tgt);

		if (garbled) {
			/*
			 * If it's a garbled message,
			 * try and tell the target...
			 */
			msgout = MSG_INITIATOR_ERROR;
		} else {
			New_state(esp, ACTS_UNKNOWN);
		}
		LOG_STATE(esp, ACTS_MSG_IN, esp->e_stat, msgin, -1);
		return (msgout);
	} else if (IS_2BYTE_MSG(msgin) || IS_EXTENDED_MSG(msgin)) {
		esp->e_imsglen = 2;
		New_state(esp, ACTS_MSG_IN_MORE);
		return (0);
	}

	New_state(esp, ACTS_UNKNOWN);

	switch (msgin) {
	case MSG_DISCONNECT:
		/*
		 * If we 'cannot' disconnect- reject this message.
		 * Note that we only key off of the pkt_flags here-
		 * it would be inappropriate to test against scsi_options
		 * or esp->e_nodisc here (they might have been changed
		 * after this command started). I realize that this
		 * isn't complete coverage against this error, but it
		 * is the best we can do. I thought briefly about setting
		 * (in esp_init_cmd) the FLAG_NODISCON bit in a packet
		 * if either of scsi_options or esp->e_nodisc indicated
		 * that disconnect/reconnect has been turned off, but
		 * that might really bolix up the true owner of the
		 * packet (the target driver) who has really only
		 * *loaned* us this packet during transport.
		 */
		if (sp->cmd_pkt.pkt_flags & FLAG_NODISCON) {
			msgout = MSG_REJECT;
			break;
		}
		LOG_STATE(esp, ACTS_DISCONNECT, esp->e_stat, esp->e_xfer, -1);
		/* FALLTHROUGH */
	case MSG_COMMAND_COMPLETE:
		/* FALLTHROUGH */
	case MSG_LINK_CMPLT:
		/* FALLTHROUGH */
	case MSG_LINK_CMPLT_FLAG:
		esp->e_state = ACTS_CLEARING;
		LOG_STATE(esp, ACTS_MSG_IN, esp->e_stat, msgin, -1);
		break;

	/* This has been taken care of above	*/
	/* case MSG_EXTENDED:			*/

	case MSG_NOP:
		LOG_STATE(esp, ACTS_NOP, esp->e_stat, -1, -1);
		break;

	case MSG_REJECT:
	{
		u_char reason = 0;
		u_char lastmsg = esp->e_last_msgout;
		/*
		 * The target is rejecting the last message we sent.
		 *
		 * If the last message we attempted to send out was an
		 * extended message, we were trying to negotiate sync
		 * xfers- and we're okay.
		 *
		 * Otherwise, a target has rejected a message that
		 * it should have handled. We will abort the operation
		 * in progress and set the pkt_reason value here to
		 * show why we have completed. The process of aborting
		 * may be via a message or may be via a bus reset (as
		 * a last resort).
		 */
		msgout = (TAGGED(tgt)? MSG_ABORT_TAG : MSG_ABORT);
		LOG_STATE(esp, ACTS_REJECT, esp->e_stat, -1, -1);

		switch (lastmsg) {
		case MSG_EXTENDED:
			esp->e_sdtr = 0;
			esp->e_offset[tgt] = 0;
			esp->e_sync_known |= (1<<tgt);
			msgout = 0;
			break;

		case MSG_NOP:
			reason = CMD_NOP_FAIL;
			break;
		case MSG_INITIATOR_ERROR:
			reason = CMD_IDE_FAIL;
			break;
		case MSG_MSG_PARITY:
			reason = CMD_PER_FAIL;
			break;
		case MSG_REJECT:
			reason = CMD_REJECT_FAIL;
			break;
		case MSG_SIMPLE_QTAG:
		case MSG_ORDERED_QTAG:
		case MSG_HEAD_QTAG:
			reason = CMD_TAG_REJECT;
			break;
		case MSG_ABORT:
		case MSG_ABORT_TAG:
			/*
			 * If an ABORT OPERATION message is rejected
			 * it is time to yank the chain on the bus...
			 */
			reason = CMD_ABORT_FAIL;
			msgout = -ACTION_ABORT_CURCMD;
			break;
		default:
			if (IS_IDENTIFY_MSG(lastmsg)) {
				if (TAGGED(tgt)) {
					/*
					 * this often happens when the
					 * target rejected our tag
					 */
					reason = CMD_TAG_REJECT;
				} else {
					reason = CMD_ID_FAIL;
				}
			} else {
				reason = CMD_TRAN_ERR;
				msgout = -ACTION_ABORT_CURCMD;
			}

			break;
		}

		if (msgout) {
			esplog (esp, CE_WARN,
			    "Target %d rejects our message '%s'",
			    tgt, scsi_mname(lastmsg));
			if (sp->cmd_pkt.pkt_reason == CMD_CMPLT) {
				IPRINTF2("sp %x, pkt_reason =  %x\n",
				    sp, reason);
				sp->cmd_pkt.pkt_reason = reason;
			}
		}
		break;
	}
	case MSG_RESTORE_PTRS:
		sp->cmd_cdbp = sp->cmd_pkt.pkt_cdbp;
		sp->cmd_scbp = sp->cmd_pkt.pkt_scbp;
		if (sp->cmd_data != sp->cmd_saved_data) {
			sp->cmd_flags |= CFLAG_CHKSEG;
			sp->cmd_data = sp->cmd_saved_data;
			/*
			 * Revalidate current window (if necessary)
			 */
			if (sp->cmd_dmawinsize) {
				if (esp_set_window(esp, sp, "RESTORE PTRS")) {
					sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
					msgout = -ACTION_ABORT_CURCMD;
				}
			}
		}
		LOG_STATE(esp, ACTS_RESTOREDP, esp->e_stat, esp->e_xfer, -1);
		break;

	case MSG_SAVE_DATA_PTR:
		sp->cmd_saved_data = sp->cmd_data;
		LOG_STATE(esp, ACTS_SAVEDP, esp->e_stat, esp->e_xfer, -1);
		break;


	/* These don't make sense for us, and	*/
	/* will be rejected			*/
	/*	case MSG_INITIATOR_ERROR	*/
	/*	case MSG_ABORT			*/
	/*	case MSG_MSG_PARITY		*/
	/*	case MSG_DEVICE_RESET		*/


	default:
		msgout = MSG_REJECT;
		esplog (esp, CE_WARN,
		    "Rejecting message '%s' from Target %d",
		    scsi_mname(msgin), tgt);
		LOG_STATE(esp, ACTS_MSG_IN, esp->e_stat, msgin, -1);
		break;
	}

	EPRINTF1 ("Message in: %s\n", scsi_mname(msgin));

	return (msgout);
}

static int
esp_twobyte_msg(struct esp *esp)
{
	esplog (esp, CE_WARN,
	    "Two byte message '%s' 0x%x rejected",
	    scsi_mname(esp->e_imsgarea[0]), esp->e_imsgarea[1]);
	return (MSG_REJECT);
}

/*
 * esp_update_props creates/modifies/removes a target sync mode speed
 * property containing tickval (KB/sec in hex)
 * If offset is 0 then asynchronous mode is assumed and the property
 * is removed
 */
static void
esp_update_props(struct esp *esp, int tgt, u_int tickval, u_int offset)
{
	static	char *prop_template = "target%d-sync-speed";
	static	char property[32];
	u_long	xfer_speed;
	int	length;
	dev_info_t *dip = esp->e_tran.tran_dev;

	xfer_speed = tickval;
	(void) sprintf(property, prop_template, tgt);

	if (ddi_getproplen(DDI_DEV_T_ANY, dip, DDI_PROP_DONTPASS,
	    property, &length) ==
	    DDI_PROP_SUCCESS) {
		if (offset == 0) {
			/*
			 * if target was switched back to async mode,
			 * remove property
			 */
			if (ddi_prop_remove(DDI_DEV_T_NONE, dip, property) !=
			    DDI_PROP_SUCCESS) {
				eprintf(esp, "cannot remove %s property\n",
				    property);
			}
			return;
		}
		if (ddi_prop_modify(DDI_DEV_T_NONE, dip, 0, property,
		    (caddr_t) &xfer_speed, sizeof (xfer_speed)) !=
		    DDI_PROP_SUCCESS) {
			eprintf(esp, "cannot modify %s property\n",
			    property);
		}
	} else if (offset != 0) {
		if (ddi_prop_create(DDI_DEV_T_NONE, dip, 0, property,
		    (caddr_t) &xfer_speed, sizeof (xfer_speed)) !=
		    DDI_PROP_SUCCESS) {
			eprintf(esp, "cannot create %s property\n",
			    property);
		}
	}
}


/*
 * XXX: Should be able to use %d.03%d instead of three different messages.
 */
static int
esp_multibyte_msg(register struct esp *esp)
{
	static char *mbs =
	    "Target %d now Synchronous at %d.%d MB/s max transmit rate\n";
	static char *mbs1 =
	    "Target %d now Synchronous at %d.0%d MB/s max transmit rate\n";
	static char *mbs2 =
	    "Target %d now Synchronous at %d.00%d MB/s max transmit rate\n";
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register volatile struct espreg *ep = esp->e_reg;
	u_char emsg = esp->e_imsgarea[2];
	int tgt = Tgt(sp);
	register msgout = 0;

	EPRINTF("esp_multibyte_msg:\n");

	if (emsg == MSG_SYNCHRONOUS) {
		u_int period, offset, regval;
		u_int minsync, maxsync, clockval;
		u_int xfer_freq, xfer_div, xfer_mod;

		period = esp->e_imsgarea[3]&0xff;
		offset = esp->e_imsgarea[4]&0xff;
		minsync = MIN_SYNC_PERIOD(esp);
		maxsync = MAX_SYNC_PERIOD(esp);
		EPRINTF3 ("received period %d offset %d from tgt %d\n",
		    period, offset, tgt);
#ifdef	ESP_TEST_FAST_SYNC
		EPRINTF3("calculated minsync %d, maxsync %d for tgt %d\n",
		    minsync, maxsync, tgt);
#endif	ESP_TEST_FAST_SYNC

		if ((++(esp->e_sdtr)) & 1) {
			/*
			 * In cases where the target negotiates synchronous
			 * mode before we do, and we either have sync mode
			 * disbled, or this target is known to be a weak
			 * signal target, we send back a message indicating
			 * a desire to stay in asynchronous mode (the SCSI-2
			 * spec states that if we have synchronous capability
			 * that we cannot reject a SYNCHRONOUS DATA TRANSFER
			 * REQUEST message).
			 */
			IPRINTF1("SYNC negotiation initiated by target %d\n",
			    tgt);
			msgout = MSG_EXTENDED;
			if (esp->e_options & ESP_OPT_FAS) {
				if (period < DEFAULT_FASTSYNC_PERIOD/4)
				    period = DEFAULT_FASTSYNC_PERIOD/4;
			} else {
				if (period < DEFAULT_SYNC_PERIOD/4)
				    period = DEFAULT_SYNC_PERIOD/4;
			}
			if ((esp->e_weak & (1<<tgt)) ||
			    (scsi_options & SCSI_OPTIONS_SYNC) == 0) {
				/*
				 * Only zero out the offset. Don't change
				 * the period.
				 */
				esp_make_sdtr(esp, 0, (int) period, 0);
				goto out;
			}
			if (esp->e_backoff[tgt] == 1) {
				/*
				 * increase period by 20 or 100% (FAS)
				 */
				if (period < FASTSCSI_THRESHOLD) {
					period = period * 2;
				} else {
					period = (period * 120)/100;
				}
				esp->e_backoff[tgt]++;
			}
		}

		xfer_freq = regval = 0;

		/*
		 * If the target's offset is bigger than ours,
		 * that's okay. We just set to our maximum.
		 */

		if (offset > DEFAULT_OFFSET) {
			offset = DEFAULT_OFFSET;
		}

		if (offset && period > maxsync) {
			/*
			 * We cannot transmit data in synchronous
			 * mode this slow, so convert to asynchronous
			 * mode.
			 */
			msgout = MSG_EXTENDED;
			esp_make_sdtr(esp, 0, (int) period, 0);
			goto out;

		} else if (offset && period < minsync) {
			/*
			 * If the target's period is less than ours,
			 * that's okay. We can only transmit so fast.
			 */

			period = minsync;
			regval = MIN_SYNC(esp);

		} else if (offset) {
			/*
			 * Conversion method for received PERIOD value
			 * to the number of input clock ticks to the ESP.
			 *
			 * We adjust the input period value such that
			 * we always will transmit data *not* faster
			 * than the period value received.
			 */

			clockval = esp->e_clock_cycle / 1000;
			regval = (((period << 2) + clockval - 1) / clockval);

			/*
			 * Strictly paranoia!
			 */
			if (regval > MAX_SYNC(esp)) {
				msgout = MSG_EXTENDED;
				esp_make_sdtr(esp, 0, (int) period, 0);
				goto out;
			}
		}

		esp->e_neg_period[tgt] = period;

		if (offset) {
			esp->e_period[tgt] = regval;
			ep->esp_sync_period = esp->e_period[tgt] &
				SYNC_PERIOD_MASK;
#ifdef ESP_TEST_FAST_SYNC
			esp->e_offset[tgt] = offset;
#else
			esp->e_offset[tgt] = offset | esp->e_req_ack_delay;
#endif
			ep->esp_sync_offset = offset | esp->e_req_ack_delay;

			if (esp->e_options & ESP_OPT_FAS) {
				/*
				 * if transferring > 5 MB/sec then enable
				 * fastscsi in conf3
				 */
				if (period < FASTSCSI_THRESHOLD) {
					esp->e_espconf3[tgt] |=
					    esp->e_espconf3_fastscsi;
				} else {
					esp->e_espconf3[tgt] &=
					    ~esp->e_espconf3_fastscsi;
				}
				ep->esp_conf3 = esp->e_espconf3[tgt];
			}

#ifdef	ESP_TEST_FAST_SYNC
			EPRINTF4(
				"sending period %d (%d), offset %d to tgt %d\n",
				period, esp->e_period[tgt] & SYNC_PERIOD_MASK,
				esp->e_offset[tgt] & 0xf, tgt);
			EPRINTF1 ("req/ack delay = %x\n", esp->e_req_ack_delay);
			EPRINTF1 ("conf3 = %x\n", esp->e_espconf3[tgt]);
#endif	ESP_TEST_FAST_SYNC

			/*
			 * Convert input clock cycle per
			 * byte to nanoseconds per byte.
			 * (ns/b), and convert that to
			 * k-bytes/second.
			 */

			xfer_freq = ESP_SYNC_KBPS((regval *
				esp->e_clock_cycle) / 1000);
			xfer_div = xfer_freq / 1000;
			xfer_mod = xfer_freq % 1000;


			if (xfer_mod > 99) {
				IPRINTF3 (mbs, tgt, xfer_div, xfer_mod);
			} else if (xfer_mod > 9) {
				IPRINTF3 (mbs1, tgt, xfer_div, xfer_mod);
			} else {
				IPRINTF3 (mbs2, tgt, xfer_div, xfer_mod);
			}
			esp_update_props(esp, tgt, xfer_freq, offset);

		} else if (esp->e_offset[tgt]) {
			/*
			 * We are converting back to async mode.
			 */
			ep->esp_sync_period = esp->e_period[tgt] = 0;
			ep->esp_sync_offset = esp->e_offset[tgt] = 0;

			esp_update_props(esp, tgt, 0, 0);
		}

		if (msgout) {
			esp_make_sdtr(esp, 0, (int) period, (int) offset);
		}
		esp->e_sync_known |= (1<<tgt);

	} else if (emsg == MSG_MODIFY_DATA_PTR) {
		/*
		 * XXX: This needs to be fixed
		 */
#ifdef	fixme
		long mod;

		if ((sp->cmd_flags & CFLAG_DMAVALID) == 0) {
			msgout = MSG_REJECT;
			goto out;
		}

		mod =	(esp->e_imsgarea[3]<<24) |
			(esp->e_imsgarea[4]<<16) |
			(esp->e_imsgarea[5]<<8) |
			(esp->e_imsgarea[6]);

		IPRINTF2 ("mod data ptr tgt %d by %d\n", tgt, mod);
#else
		msgout = MSG_REJECT;
#endif
	} else {
		esplog (esp, CE_WARN,
		    "Rejecting message %s 0x%x from Target %d",
		    scsi_mname(MSG_EXTENDED), emsg, tgt);
		msgout = MSG_REJECT;
	}
out:
	New_state(esp, ACTS_UNKNOWN);
	return (msgout);
}


/*
 * Complete the process of selecting a target
 */

static int
esp_finish_select(register struct esp *esp)
{
	register volatile struct espreg *ep = esp->e_reg;
	register volatile struct dmaga *dmar = esp->e_dma;
	register struct scsi_cmd *sp = CURRENT_CMD(esp);
	register int cmdamt, fifoamt;
	register u_char intr = esp->e_intr;
	u_char step = esp->e_step;
	u_short state = esp->e_state;
	int target;

	EPRINTF("esp_finish_select:\n");

	ASSERT(esp->e_cur_slot != UNDEFINED);
	ASSERT(sp != 0);
	target = Tgt(sp);
	ASSERT(esp->e_cur_slot == ((Tgt(sp) * NLUNS_PER_TARGET) | Lun(sp)));

	/*
	 * Check for DMA gate array errors
	 */

	if (dmar->dmaga_csr & DMAGA_ERRPEND) {
		/*
		 * It would be desirable to set the ATN* line and attempt to
		 * do the whole schmear of INITIATOR DETECTED ERROR here,
		 * but that is too hard to do at present.
		 */
		esplog (esp, CE_WARN,
		    "Unrecoverable DMA error during selection");
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
		return (ACTION_RESET);
	}

	/*
	 * Latch up fifo count
	 */

	fifoamt = FIFO_CNT(ep);

	/*
	 * How far did we go (by the DMA gate array's reckoning)?
	 */

	cmdamt = dmar->dmaga_addr - esp->e_lastdma;

	/*
	 * If the NEXTBYTE value is non-zero (and we have the
	 * rev 1 DMA gate array), we went one longword further
	 * less 4 minus the NEXTBYTE value....
	 */

	if (DMAGA_REV(dmar) == DMA_REV1) {
		int i;
		if ((i = DMAGA_NEXTBYTE(dmar)) != 0) {
			cmdamt -= (4-i);
		}
	}

	/*
	 * Shut off DMA gate array
	 */
	ESP_FLUSH_DMA(dmar);

	/*
	 * Now adjust cmdamt by the amount of data left in the fifo
	 */

	cmdamt -= fifoamt;

	/*
	 * Be a bit defensive...
	 */

	if (cmdamt < 0 || cmdamt > FIFOSIZE)
		cmdamt = 0;

#ifdef	ESPDEBUG
	if (DEBUGGING) {
		eprintf (esp,
		    "finsel: state %s, step %d; did %d of %d; fifo %d\n",
		    esp_state_name(state), step, cmdamt,
		    esp->e_lastcount, fifoamt);
		esp_stat_int_print(esp);
	}
#endif	/* ESPDEBUG */

	/*
	 * Did something respond to selection?
	 */

	if (intr == ESP_INT_DISCON) {
		/*
		 * This takes care of getting the bus, but no
		 * target responding to selection. Clean up the
		 * chip state.
		 */

		esp_chip_disconnect(esp);

		/*
		 * There is a definite problem where the MT02
		 * drops BSY if you use the SELECT && STOP command,
		 * which leaves ATN asserted after sending an identify
		 * message.
		 */

		if (step != 0 && (esp->e_targets & (1<<target)) &&
		    (state == STATE_SELECT_N_SENDMSG ||
		    state == STATE_SELECT_N_TAG ||
		    state == STATE_SELECT_N_STOP)) {

			if ((state == STATE_SELECT_N_SENDMSG ||
			    (state == STATE_SELECT_N_STOP)) &&
			    esp->e_cur_msgout[0] == MSG_EXTENDED) {
				register slot = esp->e_cur_slot;

				IPRINTF("esp_finish_sel:  sync neg. failed\n");
				esp->e_sync_known |= (1<<target);
				New_state(esp, STATE_FREE);
				if ((sp->cmd_flags & CFLAG_CMDPROXY) == 0) {
					/*
					 * Rerun the command again.
					 * if not a proxy cmd
					 */
					(void) esp_ustart(esp, slot, SAME_CMD);
					return (ACTION_RETURN);
				}

			} else if (esp->e_state == STATE_SELECT_N_TAG) {
				register slot;
				register struct t_slots *tag_slots;
				/*
				 * target rejected tag and dropped off the
				 * bus
				 */
				IPRINTF("esp_finish_sel:  tag asking failed\n");

				/* Clear tag slot and tag */
				slot = esp->e_cur_slot;
				tag_slots = esp->e_tagQ[slot];
				tag_slots->t_slot[(sp->cmd_tag[1])] = NULL;
				(esp->e_tcmds[slot])--;

				esp->e_notag |= (1<<target);
				sp->cmd_pkt.pkt_flags &=  ~FLAG_TAGMASK;
				/*
				 * Rerun the command again.
				 */
				New_state(esp, STATE_FREE);
				(void) esp_ustart(esp, slot, SAME_CMD);
				return (ACTION_RETURN);
			}
		}

		sp->cmd_pkt.pkt_state |= STATE_GOT_BUS;
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_INCOMPLETE;
		return (ACTION_FINISH);

	} else if (intr == (ESP_INT_FCMP|ESP_INT_RESEL)) {
		/*
		 * A reselection attempt glotzed our selection attempt.
		 * If we were running w/o checking parity on this
		 * command, restore parity checking.
		 * we put request back in the ready queue
		 */
		register int slot;
		register struct scsi_cmd *dp;

		slot = esp->e_cur_slot;
		esp->e_slots[slot] = (struct scsi_cmd *) NULL;
		ESP_PREEMPT(esp);
		LOG_STATE(esp, ACTS_PREEMPTED, esp->e_stat, 0, -1);
		if (sp->cmd_pkt.pkt_flags & FLAG_NOINTR) {
			/*
			 * runpoll will try again so no need to put it
			 * on ready Q
			 */
			return (esp_reconnect(esp));
		}

		dp = esp->e_readyf[slot];
		esp->e_readyf[slot] = sp;
		sp->cmd_forw = dp;
		if (esp->e_readyb[slot] == NULL) {
			esp->e_readyb[slot] = sp;
		}
		if ((scsi_options & SCSI_OPTIONS_PARITY) &&
		    (sp->cmd_pkt.pkt_flags & FLAG_NOPARITY)) {
			ep->esp_conf = esp->e_espconf;
		}
		if (sp->cmd_pkt.pkt_flags & FLAG_TAGMASK) {
			/*
			 * free tag
			 */
			register int tag = sp->cmd_tag[1];
			ASSERT(sp == esp->e_tagQ[slot]->t_slot[tag]);
			esp->e_tagQ[slot]->t_slot[tag] =
			    (struct scsi_cmd *) NULL;
			(esp->e_tcmds[slot])--;
		}
		return (esp_reconnect(esp));

	} else if (intr != (ESP_INT_BUS|ESP_INT_FCMP)) {
		esplog (esp, CE_WARN, "undetermined selection failure");
#ifdef ESPDEBUG
		esp_stat_int_print(esp);
#endif
		return (ACTION_RESET);
	}

	/*
	 * We succesfully selected a target (we think).
	 * Now we figure out how botched things are
	 * based upon the kind of selection we were
	 * doing and the state of the step register.
	 */

	esp->e_targets |= (1<<target);

	switch (step) {
	case ESP_STEP_ARBSEL:

		/*
		 * In this case, we selected the target, but went
		 * neither into MESSAGE OUT nor COMMAND phase.
		 * However, this isn't a fatal error, so we just
		 * drive on.
		 *
		 * This might be a good point to note that we have
		 * a target that appears to not accomodate disconnecting,
		 * but it really isn't worth the effort to distinguish
		 * such targets especially from others.
		 */

		/* FALLTHROUGH */

	case ESP_STEP_SENTID:
		/*
		 * In this case, we selected the target and sent
		 * message byte and have stopped with ATN* still on.
		 * This case should only occur if we use the SELECT
		 * AND STOP command.
		 */

		/* FALLTHROUGH */

	case ESP_STEP_NOTCMD:
		/*
		 * In this case, we either didn't transition to command
		 * phase, or, if we were using the SELECT WITH ATN3 command,
		 * we possibly didn't send all message bytes.
		 */

		cmdamt = 0;
		break;

	case ESP_STEP_PCMD:
		/*
		 * In this case, not all command bytes transferred.
		 */
		/* FALLTHROUGH */

	case ESP_STEP_DONE:
		/*
		 * This is the usual 'good' completion point.
		 * If we we sent message byte(s), we subtract
		 * off the number of message bytes that were
		 * ahead of the command.
		 */

		if (state == STATE_SELECT_NORMAL)
			cmdamt -= 1;
		break;

	default:
		esplog (esp, CE_WARN,
		    "bad sequence step (0x%x) in selection", step);
		return (ACTION_RESET);
	}

	/*
	 * If we sent any messages or sent a command, as
	 * per ESP errata sheets, we have to hit the
	 * chip with a CMD_NOP in order to unlatch the
	 * fifo counter.
	 */

	Esp_cmd(esp, CMD_NOP);

	/*
	 * *Carefully* dump out any cruft left in the fifo.
	 * If this target has shifted to synchronous DATA IN
	 * phase, then the ESP has already flushed the fifo
	 * for us.
	 */

	if (fifoamt != 0 &&
	    ((esp->e_stat & ESP_PHASE_MASK) != ESP_PHASE_DATA_IN ||
	    esp->e_offset[target] == 0)) {
		Esp_cmd(esp, CMD_FLUSH);
	}

	/*
	 * OR in common state...
	 */

	sp->cmd_pkt.pkt_state |= (STATE_GOT_BUS|STATE_GOT_TARGET);

	/*
	 * advance command pointer
	 */

	if (cmdamt > 0) {
		sp->cmd_pkt.pkt_state |= STATE_SENT_CMD;
		sp->cmd_cdbp = (u_char *) (((u_long)sp->cmd_cdbp) + cmdamt);
	}

	/*
	 * data pointer initialization has already been done
	 */
	New_state(esp, ACTS_UNKNOWN);
	return (esp_handle_unknown(esp));
}

/*
 * Handle the reconnection of a target
 */
static char *botched_tag =
	"Target %d.%d botched tagged queueing msg (0x%x, 0x%x)";

#define	RECONNECT_TAG_RCV_TIMEOUT 100	/* XXX is this reasonable? */

/*
 * Identify msg. to target number conversion table.
 * Note, id's > 64 are multi-bit and thus invalid so we don't
 * need bigger table.
 */
static char scsi_targetid[] = {
/*	 0   1	 2   3	 4   5	 6   7	 8   9	 a   b	 c   d	 e   f */
	-1,  0,	 1, -1,	 2, -1, -1, -1,	 3, -1, -1, -1, -1, -1, -1, -1,
	04, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	05, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	06, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	7
};


static int
esp_reconnect(register struct esp *esp)
{
	register volatile struct espreg *ep = esp->e_reg;
	register struct scsi_cmd *sp;
	register char target, lun;
	register u_char tmp, myid = (1<<MY_ID(esp));
	short slot = -1;

	EPRINTF("esp_reconnect:\n");

	switch (esp->e_state) {
	default:
		/*
		 * normal initial reconnect; we get another interrupt later
		 * for the tag
		 */
		New_state(esp, ACTS_RESEL);

		/*
		 * Pick up target id from fifo
		 */

		if (FIFO_CNT(ep) != 2) {
			/*
			 * There should only be the reselecting target's id
			 * and an identify message in the fifo.
			 */
			IPRINTF1("fifo cnt=%x\n", FIFO_CNT(ep));
			goto bad;
		}

		tmp = ep->esp_fifo_data;

		if ((tmp & myid) == 0) {
			/*
			 * Our SCSI id is missing. This 'cannot happen'.
			 */
			IPRINTF1("scsi id is missing (%x)\n", tmp);
			goto bad;
		}

		/*
		 * Turn off our id
		 */

		tmp ^= myid;

		if (tmp == 0) {
			/*
			 * There is no other SCSI id, therefore we cannot
			 * tell who is reselecting us. This 'cannot happen'.
			 */
			IPRINTF("no other scsi id\n");
			goto bad;
		}

		target = scsi_targetid[tmp];
		if (target == -1) {
			/*
			 * There is more than one reselection id on the bus.
			 * This 'cannot happen'.
			 */
			esplog(esp, CE_WARN,
			    ">2 reselection IDs on the bus, fifo= 0x%x", tmp);
			goto bad;
		}

		/*
		 * Now pick up identify message byte, and acknowledge it.
		 */

		if ((esp->e_stat & ESP_PHASE_MASK) != ESP_PHASE_MSG_IN) {
			/*
			 * If we aren't in MESSAGE IN phase,
			 * things are really screwed up.
			 */
			IPRINTF1("stat = %x\n", esp->e_stat);
			goto bad;
		}

		tmp = esp->e_last_msgin = ep->esp_fifo_data;

		/*
		 * XXX: Oh boy. We have problems. What happens
		 * XXX: if we have a parity error on the IDENTIFY
		 * XXX: message? We cannot know which lun is
		 * XXX: reconnecting, but we really need to know
		 * XXX: that in order to go through all the
		 * XXX: rigamarole of sending a MSG_PARITY_ERR
		 * XXX: message back to the target.
		 * XXX:
		 * XXX: In order to minimize a panic situation,
		 * XXX: we'll assume a lun of zero (i.e., synthesize
		 * XXX: the IDENTIFY message), and only panic
		 * XXX: if there is more than one active lun on
		 * XXX: this target.
		 */

		if (esp->e_stat & ESP_STAT_PERR) {
			tmp = MSG_IDENTIFY;
		}

		/*
		 * Check sanity of message.
		 */

		if (!(IS_IDENTIFY_MSG(tmp)) || (tmp & INI_CAN_DISCON)) {
			IPRINTF("bad message\n");
			goto bad;
		}

		lun = tmp & (NLUNS_PER_TARGET-1);

		LOG_STATE(esp, ACTS_RESEL, esp->e_stat, target, lun);

		Esp_cmd(esp, CMD_FLUSH);

		/*
		 * As per the ESP100 errata sheets, if a selection attempt
		 * is preempted by a reselection coming in, we'll get a
		 * spurious ILLEGAL COMMAND error interrupt from the ESP100.
		 * Instead of trying to figure out whether we were preempted
		 * or not, just gate off of whether ot not we are a ESP100
		 * or not.
		 */

		if (IS_53C90(esp)) {
			tmp = ep->esp_intr;
		}

		/*
		 * I believe that this needs to be done to unlatch the ESP.
		 */

		Esp_cmd(esp, CMD_NOP);


		/*
		 * If this target is synchronous, here is the
		 * place to set it up during a reconnect.
		 * Must setup for sync xfers because once identify msg ack'ed,
		 * we can go into data in phase and begin transferring data.
		 */

		ep->esp_sync_period = esp->e_period[target] & SYNC_PERIOD_MASK;

#ifdef ESP_TEST_FAST_SYNC
		ep->esp_sync_offset =
		    esp->e_offset[target] | esp->e_req_ack_delay;
#else
		ep->esp_sync_offset = esp->e_offset[target];
#endif

		if (esp->e_options & ESP_OPT_FAS) {
			ep->esp_conf3 = esp->e_espconf3[target];
		}

		esp->e_cur_slot = slot = (target * NLUNS_PER_TARGET) | lun;

		/*
		 * If tag queueing in use, DMA in tag.
		 * Otherwise, we're ready to go.
		 * XXX make this non-polled, interrupt driven
		 */
		if (TAGGED(target) && esp->e_tagQ[slot]) {
			register u_char *c =
				(u_char *) esp->e_cmdarea;

			/*
			 * accept the identify msg
			 */
			Esp_cmd(esp, CMD_MSG_ACPT);

			/*
			 * If we've been doing tagged queueing and this
			 * request doesn't  do it,
			 * maybe it was disabled for this one.	This is rather
			 * dangerous as it blows all pending tagged cmds away.
			 * But if target is confused, then we'll blow up
			 * shortly.
			 */
			*c++ = INVALID_MSG;
			*c   = INVALID_MSG;

			ESP_DMA_WRITE(esp, 2,
			    (u_long) esp->e_dmacookie.dmac_address);

			/*
			 * For tagged queuing, we should still be in msgin
			 * phase.
			 * If not, then either we aren't running tagged
			 * queueing like we thought or the target died.
			 */
			if (INTPENDING(esp) == 0) {
				EPRINTF1("slow reconnect, slot=%x\n", slot);
				return (ACTION_RETURN);
			}

			esp->e_stat = ep->esp_stat;
			esp->e_intr = ep->esp_intr;
			if ((esp->e_stat & ESP_PHASE_MASK) !=
			    ESP_PHASE_MSG_IN) {
				EPRINTF("esp_reconnect: not in msgin phase\n");
				goto NO_TAG_MSG;
			}

			if (esp->e_intr & ESP_INT_DISCON) {
				esplog(esp, CE_WARN,
				    "reconnect: unexpected bus free");
				goto bad;
			}
		} else {
			sp = esp->e_slots[slot];
			break;
		}
		/*FALLTHROUGH*/

	case ACTS_RESEL:
		{
			register u_char *c =
				(u_char *) esp->e_cmdarea;
			register struct t_slots *tag_slots;
			register volatile struct dmaga *dmar = esp->e_dma;
			int id, tag;
			u_int i;

			Esp_cmd(esp, CMD_DMA | CMD_TRAN_INFO);

			for (i = 0; i < (u_int) RECONNECT_TAG_RCV_TIMEOUT;
			    i++) {
				/*
				 * timeout is not very accurate but this
				 * should take no time at all
				 */
				if (INTPENDING(esp)) {
					esp->e_stat = esp->e_reg->esp_stat;
					esp->e_intr = esp->e_reg->esp_intr;
					if (esp->e_intr & ESP_INT_FCMP) {
						break;
					}
				}
			}

			if (i == (u_int) RECONNECT_TAG_RCV_TIMEOUT) {
				esp_printstate(esp, "rcv tag timeout");
				esplog(esp, CE_WARN,
				    "timeout on receiving tag msg");
				sp = NULL;
				goto NO_TAG_MSG;
			}

			ESP_DRAIN_DMA(dmar);

			if (esp->e_stat & ESP_STAT_PERR) {
				esplog(esp, CE_WARN,
				    "Parity error in tag msg\n");
				sp = NULL;
				goto NO_TAG_MSG;
			}


			slot = esp->e_cur_slot;
			if ((esp->e_stat & ESP_STAT_XZERO) == 0 ||
			    (id = *c++) < MSG_SIMPLE_QTAG ||
			    id > MSG_ORDERED_QTAG) {
				/*
				 * Target agreed to do tagged queueing
				 * and lied!
				 * This problem implies the drive firmware is
				 *  broken.
				 */
				lun = slot % NLUNS_PER_TARGET;
				esplog(esp, CE_WARN, botched_tag, target,
				    lun, id, *c);
				sp = NULL;
				goto NO_TAG_MSG;
			}
			tag = *c;

			LOG_STATE(esp, ACTS_TAG, id, tag, -1);

			/* Set ptr to reconnecting scsi pkt */
			tag_slots = esp->e_tagQ[slot];
			if ((int)tag_slots != NULL) {
				sp = tag_slots->t_slot[tag];
			} else {
				EPRINTF2("Invalid tag, que= 0x%x tag= %d\n",
				    id, tag);
				sp = NULL;
			}

			esp->e_slots[slot] = sp;
		}
	}

NO_TAG_MSG:

	if (esp->e_stat & ESP_STAT_PERR) {
		esplog(esp, CE_WARN, "Parity error in reconnect msg's\n");
		sp = 0;
	}


	if ((sp == (struct scsi_cmd *) 0) ||
#ifdef ESP_TEST_ABORT
	    (sp && (esp_atest_reconn & (1<<Tgt(sp)))) ||
#endif
	    (sp->cmd_flags & (CFLAG_CMDDISC|CFLAG_CMDPROXY)) == 0) {
		/*
		 * There is either no command to reconnect to, or the command
		 * that is recorded here is not the command that the target
		 * is attempting to reconnect to.
		 * Odd as it may seem, the below code seems to work pretty
		 * well. I've managed to test it on several targets, and
		 * the targets seem pretty amiable about accepting an ABORT
		 * OPERATION message during reconnection- even targets that
		 * get very bothered about ABORT OPERATION messages at other
		 * times.
		 * we cannot use esp_abort() here because the command is not
		 * really connected and esp_abort() would try a disconnected
		 * cmd abort operation
		 */

		auto struct scsi_address addr;
		auto struct scsi_cmd local;
		register struct scsi_cmd *sp1;
		int j;

		slot = esp->e_cur_slot;
		target = slot/NLUNS_PER_TARGET;
		lun = slot % NLUNS_PER_TARGET;
		sp1 = sp;
		sp = &local;
		addr.a_cookie = (int) &esp->e_tran;
		addr.a_target = target;
		addr.a_lun = lun;
		addr.a_sublun = 0;

		esp_makeproxy_cmd(sp, &addr, 1, MSG_ABORT);
		esp_init_cmd(sp);
		esp->e_npolling++;
		esp->e_ncmds++;

		esplog (esp, CE_WARN,
		    "No command for reconnect of Target %d Lun %d",
		    target, lun);

		/*
		 * Set ATN* in order to try and send an ABORT OPERATION msg.
		 * for tagged targets, we abort everything
		 */

		esp->e_cur_msgout[0] = MSG_ABORT;
		esp->e_omsglen = 1;
		Esp_cmd(esp, CMD_SET_ATN);
		Esp_cmd(esp, CMD_MSG_ACPT);
		esp->e_cur_slot = slot;
		esp->e_abort = 0;
		CURRENT_CMD(esp) = sp;
		New_state(esp, ACTS_UNKNOWN);
		for (j = 0; j < SHORT_POLL_TIMEOUT && esp->e_abort == 0;
		    j += 1000) {
			if (esp_dopoll(esp, 1000)) {
				/*
				 * bus did not go free
				 */
				esp->e_slots[slot] = sp1;
				if (esp->e_npolling)
					esp->e_npolling--;
				return (ACTION_RESET);
			} else {
				drv_usecwait(1000);
			}
		}
		/*
		 * did the bus go free but command never completed?
		 */
		if (j >= SHORT_POLL_TIMEOUT) {
			IPRINTF2(
			    "Sending abort msg for Target %d.%d failed",
			    target, lun);
			if (esp->e_slots[slot] == &local) {
				esp->e_slots[slot] = (struct scsi_cmd *) NULL;
			}
			if (esp->e_npolling)
				esp->e_npolling--;
			return (ACTION_RESET);
		}

		IPRINTF3("Proxy abort %s for Target %d Lun %d",
		    (sp->cmd_pkt.pkt_reason == CMD_CMPLT) ? "succeeded" :
		    "failed", target, lun);

		if (sp1) {
			esp->e_slots[slot] = sp1;
		}

		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT &&
		    sp->cmd_cdb[ESP_PROXY_RESULT] == TRUE) {
			short slot = (target * NLUNS_PER_TARGET) | lun;
#ifdef PUT_ON_HOLD
			struct scsi_cmd *on_holdf = esp->e_on_holdf[slot];
#endif /* PUT_ON_HOLD */

#ifdef ESP_TEST_ABORT
			if (esp_atest_reconn & (1<<target)) {
				esp_atest_reconn = 0;
			}
#endif
			/*
			 * now clean up the mess
			 */
#ifdef PUT_ON_HOLD
			esp->e_put_on_hold++;
			esp->e_on_holdf[slot] = esp->e_on_holdb[slot] =
			    (struct scsi_cmd *) NULL;
#endif /* PUT_ON_HOLD */
			esp_mark_packets(esp, slot, CMD_ABORTED, STAT_ABORTED);
			esp_flush_tagQ(esp, slot);
			esp_flush_readyQ(esp, slot);
#ifdef PUT_ON_HOLD
			esp_flush_on_holdQ(esp, slot, on_holdf, CMD_ABORTED,
			    STAT_ABORTED);
			if (--(esp->e_put_on_hold) == 0) {
				esp_restart_on_holdQ(esp);
			}
#endif /* PUT_ON_HOLD */
			return (ACTION_SEARCH);
		} else {
			return (ACTION_RESET);
		}
	} else if (sp->cmd_flags & CFLAG_CMDPROXY) {
		/*
		 * If we got here, we were already attempting to
		 * run a polled proxy command for this target.
		 * Set ATN and, copy in the message, and drive
		 * on (ignoring any parity error on the identify).
		 */
		IPRINTF2 ("esp_reconnect: fielding proxy cmd for %d.%d\n",
		    target, lun);

		Esp_cmd(esp, CMD_SET_ATN);
		esp->e_omsglen = sp->cmd_cdb[ESP_PROXY_DATA];
		tmp = 0;
		while (tmp < esp->e_omsglen) {
			esp->e_cur_msgout[tmp] =
			    sp->cmd_cdb[ESP_PROXY_DATA+1+tmp];
			tmp++;
		}
		sp->cmd_cdb[ESP_PROXY_RESULT] = FALSE;

	} else if (scsi_options & SCSI_OPTIONS_PARITY) {
		/*
		 * If we are doing PARITY checking, check for a parity
		 * error on the IDENTIFY message.
		 */
		if (sp->cmd_pkt.pkt_flags & FLAG_NOPARITY) {
			/*
			 * If we had detected a parity error
			 * on the IDENTIFY message, and this
			 * command is being run without checking,
			 * act as if we didn't get a parity
			 * error. The assumption here is that
			 * we only disable parity checking for
			 * targets that don't generate parity.
			 */
			ep->esp_conf = esp->e_espconf & ~ESP_CONF_PAREN;
		} else if (esp->e_stat & ESP_STAT_PERR) {
			esp->e_cur_msgout[0] = MSG_MSG_PARITY;
			esp->e_omsglen = 1;
		}
	}

	/*
	 * Accept the last message
	 */
	Esp_cmd(esp, CMD_MSG_ACPT);


	ASSERT(esp->e_cur_slot == slot);

	if (esp->e_ndisc != 0)
		esp->e_ndisc--;
	New_state(esp, ACTS_UNKNOWN);

	sp->cmd_flags &= ~CFLAG_CMDDISC;

	/*
	 * A reconnect implies a restore pointers operation
	 */

	sp->cmd_cdbp = sp->cmd_pkt.pkt_cdbp;
	sp->cmd_scbp = sp->cmd_pkt.pkt_scbp;
	if (sp->cmd_data != sp->cmd_saved_data) {
		sp->cmd_flags |= CFLAG_CHKSEG;
		sp->cmd_data = sp->cmd_saved_data;
		/*
		 * Revalidate current window (if necessary)
		 */
		if (sp->cmd_dmawinsize) {
			if (esp_set_window(esp, sp, "RECONNECTION")) {
				IPRINTF("esp_set_window failed\n");
				goto bad;
			}
		}
	}


	/*
	 * And zero out the SYNC negotiation counter
	 */

	esp->e_sdtr = 0;

	/*
	 * Return to await the FUNCTION COMPLETE interrupt we
	 * should get out of accepting the IDENTIFY message.
	 */

	EPRINTF2 ("Reconnecting %d.%d\n", target, lun);

	return (ACTION_RETURN);

bad:
	esp_printstate(esp, "failed reselection");
	LOG_STATE(esp, ACTS_BAD_RESEL, esp->e_stat, -1, -1);
#ifdef ESPDEBUG
	debug_enter("esp_reconnect");
#endif
	return (ACTION_RESET);
}

/*
 * Miscellaneous Service Subroutines
 */

static int
esp_istart(struct esp *esp)
{
	EPRINTF("esp_istart:\n");

	if (esp->e_state == STATE_FREE && esp->e_npolling == 0 &&
	    esp->e_ncmds > esp->e_ndisc) {
		(void) esp_ustart(esp, esp->e_last_slot, NEW_CMD);
	}
	return (ACTION_RETURN);
}

static void
esp_runpoll(register struct esp *esp, short slot, struct scsi_cmd *sp)
{
	int limit;
	int i;
	struct scsi_cmd *savesp;

	EPRINTF1("esp_runpoll: slot=%x\n", slot);
	TRACE_0(TR_FAC_SCSI, TR_ESP_RUNPOLL_START, "esp_runpoll start");

	/*
	 * mark that we're going to do a polling command
	 */

	esp->e_npolling++;

	while (esp->e_npolling) {
		/*
		 * drain any current active command(s)
		 */
		if ((esp->e_state != STATE_FREE) || INTPENDING(esp)) {
			if (esp_dopoll(esp, SHORT_POLL_TIMEOUT)) {
				eprintf(esp, "runpoll: timeout on draining\n");
				goto bad;
			}
		}
		/*
		 * If the draining of active commands killed the
		 * the current polled command, we're done..
		 */

		if (esp->e_npolling == 0) {
			break;
		}

		/*
		 * reset the active reset delay and delay to ensure that
		 * we are not accessing a target too quickly after a reset.
		 * if we don't reset this, esp_ustart will never be able to
		 * start a command because reset_delay is still set or
		 * throttle is not cleared.
		 * after the delay we clear all active reset_delays to avoid
		 * waiting again when we do a run_poll on other targets
		 */
		if (esp->e_reset_delay[slot/NLUNS_PER_TARGET]) {
			IPRINTF1("reset delay set for slot %x\n", slot);
			drv_usecwait(scsi_reset_delay * 1000000);
			for (i = 0; i < NTARGETS; i++) {
				if (esp->e_reset_delay[i]) {
					register int s, e;
					esp->e_reset_delay[i] = 0;
					s = i * NLUNS_PER_TARGET;
					e = s + NLUNS_PER_TARGET;
					for (; s < e; s++) {
						esp->e_throttle[s] =
						    CLEAR_THROTTLE;
					}
				}
			}
		}

		savesp = esp->e_slots[slot];

#ifdef NOTNEEDED
#ifdef ESPDEBUG
		{
			int target = slot/NLUNS_PER_TARGET;
			if (TAGGED(target)) {
				ASSERT(esp->e_slots[slot] == 0);
			}
		}
#endif
		if ((sp->cmd_flags & CFLAG_CMDPROXY) == 0) {
			/*
			 * this happens when a scsi_slave/probe comes in
			 * while this target is active
			 */
			if ((savesp = esp->e_slots[slot]) != 0) {
				int i;

				/*
				 * this is a non-tagged non-proxy command,
				 * we need to wait till target reconnects and
				 * completes
				 */
				for (i = 0; i < 1000; i += 1) {
					if (INTPENDING(esp)) {
						break;
					}
					drv_usecwait(1000);
				}
				if (i >= 1000) {
					/*
					 * we fail quietly
					 */
					if (sp->cmd_pkt.pkt_reason ==
					    CMD_CMPLT) {
						sp->cmd_pkt.pkt_reason =
							CMD_TRAN_ERR;
					}
					esp->e_npolling--;
					return;
				} else {
					continue;
				}
			}
		}
#endif
		esp->e_slots[slot] = sp;
		esp->e_cur_slot = slot;

		/*
		 * esp_startcmd() will return false if preempted and will
		 * not service the interrupt if NOINTR cmd
		 */
		if (esp_startcmd(esp, sp) != TRUE) {
			if ((esp->e_state == STATE_FREE) &&
			    INTPENDING(esp) == 0) {
				/*
				 * XXX	this should not happen but if it
				 * does it could get us in an indefinite loop
				 */
				IPRINTF("runpoll: cannot start new cmds\n");
				goto bad;
			}

			/*
			 * put back savesp in e_slots; this is important for
			 * non-tagged cmds; if a reset occurs during servicing
			 * the next interrupt, this cmd may never get completed
			 * if e_slots is empty and the caller may not be aware
			 * that a reset occurred
			 */
			esp->e_slots[slot] = savesp;
			continue;
		}

		/*
		 * We're now 'running' this command.
		 *
		 * esp_dopoll will always return when
		 * esp->e_state is STATE_FREE, and
		 * we'll use the npolling token to
		 * decide whether that command got done.
		 */
		ASSERT(sp != 0);
		limit = sp->cmd_pkt.pkt_time * 1000000;

		for (i = 0; (i < SHORT_POLL_TIMEOUT) && esp->e_npolling;
		    i += 100) {
			if (esp_dopoll(esp, limit)) {
				eprintf(esp, "runpoll: timeout on polling\n");
				goto bad;
			}
			/*
			 * If a preemption occurred that caused this
			 * command to actually not start, go around
			 * the loop again..
			 */
			if (sp->cmd_pkt.pkt_state == 0) {
				break;
			}
			drv_usecwait(100);
		}
		if (i >= SHORT_POLL_TIMEOUT) {
			goto bad;
		}
		if (esp->e_npolling && (esp->e_state == STATE_FREE)) {
			IPRINTF("esp_runpoll: npolling still set, retrying\n");
		}
	}

	/*
	 * If we stored up commands to do, start them off now.
	 */
	if (esp->e_state == STATE_FREE) {
		(void) esp_ustart(esp, NEXTSLOT(slot, esp->e_dslot), NEW_CMD);
	}
exit:
	TRACE_0(TR_FAC_SCSI, TR_ESP_RUNPOLL_END, "esp_runpoll end");
	return;

bad:
	if (sp->cmd_pkt.pkt_reason == CMD_CMPLT) {
		sp->cmd_pkt.pkt_reason = CMD_TRAN_ERR;
	}
	if ((sp->cmd_flags & CFLAG_CMDPROXY) == 0) {
		(void) esp_abort_allcmds(esp);
	} else {
		esp->e_npolling--;
	}
	goto exit;
}


static int
esp_reset_bus(struct esp *esp)
{
	EPRINTF("esp_reset_bus:\n");

	New_state(esp, ACTS_RESET);

	esp_internal_reset(esp, ESP_RESET_HW & ~ESP_RESET_IGNORE_BRESET);

	/*
	 * Now that we've reset the SCSI bus, we'll take a SCSI RESET
	 * interrupt and use that to clean up the state of things.
	 */

	return (ACTION_RETURN);
}

static int
esp_reset_recovery(struct esp *esp)
{

	register struct scsi_cmd *sp;
	register short slot, start_slot;
	auto struct scsi_cmd *eslots[NTARGETS * NLUNS_PER_TARGET];
	u_char was_polling;
#ifdef PUT_ON_HOLD
	auto struct scsi_cmd *on_holdf[NTARGETS * NLUNS_PER_TARGET];
#endif /* PUT_ON_HOLD */
	int i;


	EPRINTF("esp_reset_recovery:\n");

	if ((start_slot = esp->e_cur_slot) == UNDEFINED)
		start_slot = 0;

	/*
	 * for right now just claim that all
	 * commands have been destroyed by a SCSI reset
	 * and let already set reason fields or callers
	 * decide otherwise for specific commands.
	 */

	/*
	 * Preserve the state of whether
	 * we are in polling mode or not.
	 */

	was_polling = esp->e_npolling;

	/*
	 * We're blowing it all away. Remove any dead wood to the
	 * side so that completion routines don't get confused.
	 */

	bcopy((caddr_t) esp->e_slots, (caddr_t)eslots,
	    (sizeof (struct scsi_cmd *)) * NTARGETS * NLUNS_PER_TARGET);

	bzero((caddr_t)esp->e_slots,
		(sizeof (struct scsi_cmd *)) * NTARGETS * NLUNS_PER_TARGET);

#ifdef PUT_ON_HOLD
	bcopy((caddr_t) esp->e_on_holdf, (caddr_t) on_holdf,
	    (sizeof (struct scsi_cmd *)) * NTARGETS * NLUNS_PER_TARGET);
	bzero((caddr_t) esp->e_on_holdf,
		(sizeof (struct scsi_cmd *)) * NTARGETS * NLUNS_PER_TARGET);
	bzero((caddr_t)esp->e_on_holdb,
		(sizeof (struct scsi_cmd *)) * NTARGETS * NLUNS_PER_TARGET);
#endif /* PUT_ON_HOLD */


	for (i = 0; i < (NTARGETS * NLUNS_PER_TARGET); i++) {
		if (esp->e_tagQ[i]) {
			esp->e_tagQ[i]->e_timebase = 0;
			esp->e_tagQ[i]->e_timeout = 0;
			esp->e_tagQ[i]->e_dups = 0;
		}
	}

	if (esp->e_state != ACTS_RESET && esp->e_state != ACTS_ABORTING) {
		esp_internal_reset(esp, ESP_RESET_ESP|ESP_RESET_DMA);
#ifdef	ESPDEBUG
		if (INFORMATIVE) {
			register short z = esp->e_phase_index;

			z = (z - 2) & (NPHASE - 1);
			if (esp->e_phase[z].e_save_state != ACTS_RESET)
			    esp_printstate(esp, "unexpected SCSI bus reset");
		}
#endif	/* ESPDEBUG */
		/*
		 * XXX- The following message is generated even if the
		 *	reset is expected, such as in the case of probing
		 *	for scsi devices when the scsi wasn't involved
		 *	in the boot process. (Can we all say diskless boot?)
		 *	This message needs either to be removed or be
		 *	additionally qualified to not appear when it shouldn't.
		 *
		 * esplog (esp, LOG_NOTICE, "unexpected SCSI bus reset");
		 */
	}

	/*
	 * Call this routine to completely reset the state of the softc data.
	 */

	esp_internal_reset(esp, ESP_RESET_SOFTC);

	/*
	 * Hold the state of the host adapter open
	 */

	New_state(esp, ACTS_FROZEN);
#ifdef PUT_ON_HOLD
	esp->e_put_on_hold++;
#endif /* PUT_ON_HOLD */

	slot = start_slot;
	do {
		esp_mark_packets(esp, slot, CMD_RESET, STAT_BUS_RESET);
		if ((sp = eslots[slot]) != 0) {
			esp_flush_cmd(esp, sp, CMD_RESET, STAT_BUS_RESET);
		}

		esp_flush_tagQ(esp, slot);
		esp_flush_readyQ(esp, slot);
#ifdef PUT_ON_HOLD
		esp_flush_on_holdQ(esp, slot, on_holdf[slot], CMD_RESET,
		    STAT_BUS_RESET);
#endif /* PUT_ON_HOLD */

		slot = NEXTSLOT(slot, esp->e_dslot);
	} while (slot != start_slot);

#ifdef PUT_ON_HOLD
	/*
	 * empty all on_hold queues
	 */
	if (--(esp->e_put_on_hold) == 0) {
		esp_restart_on_holdQ(esp);
	}
#endif /* PUT_ON_HOLD */

	/*
	 * Move the state back to free...
	 */


	New_state(esp, STATE_FREE);

	/*
	 * and if anyone requeued, let our caller know to start 'em off,
	 * unless we were running in polled mode. It is the responsibility
	 * of the top of the thread for polled mode to restart things.
	 */

	if (esp->e_ncmds && !was_polling) {
		return (ACTION_SEARCH);
	} else {
		return (ACTION_RETURN);
	}
}

static int
esp_handle_selection(struct esp *esp)
{
	esplog (esp, CE_WARN, "Unexpected Selection Attempt");
	return (ACTION_RESET);
}

static void
esp_init_cmd(struct scsi_cmd *sp)
{
	sp->cmd_pkt.pkt_reason = CMD_CMPLT;
	sp->cmd_pkt.pkt_state = 0;
	sp->cmd_pkt.pkt_statistics = 0;

	/*
	 * Copy the cdb and scb pointers to the pkt wrapper area as we
	 * modify these parameters.
	 */
	sp->cmd_cdbp = sp->cmd_pkt.pkt_cdbp;
	sp->cmd_scbp = sp->cmd_pkt.pkt_scbp;
	*(sp->cmd_scbp) = 0;
	sp->cmd_flags &= ~CFLAG_TRANFLAG;
	if (sp->cmd_pkt.pkt_time != 0)
		sp->cmd_flags |= CFLAG_WATCH;
	if (sp->cmd_flags & CFLAG_DMAVALID) {
		off_t off;
		u_int len;
		if (ddi_dma_htoc(sp->Handle, 0, &sp->Cookie)) {
			esplog(0, CE_PANIC, "esp: htoc failed");
			/* NOTREACHED */
		}
		if (ddi_dma_curwin(sp->Handle, &off, &len) == DDI_SUCCESS) {
			sp->cmd_dmawinsize = len;
		} else {
			sp->cmd_dmawinsize = 0;
		}
		sp->cmd_pkt.pkt_resid = sp->cmd_dmacount;
		sp->cmd_curaddr = sp->cmd_dmacookie.dmac_address;
		sp->cmd_data = sp->cmd_saved_data = 0;
		sp->cmd_dsegp = &sp->cmd_dsegs;
		bzero ((caddr_t)sp->cmd_dsegp, sizeof (struct sd_seg));
		if (sp->cmd_flags & CFLAG_CMDIOPB) {
			(void) ddi_dma_sync (sp->Handle, 0, (u_int) -1,
			    DDI_DMA_SYNC_FORDEV);
		}
	} else {
		sp->cmd_pkt.pkt_resid = 0;
	}
	sp->cmd_age = 0;
	sp->cmd_timeout = 0;
}

static void
esp_makeproxy_cmd(struct scsi_cmd *sp, struct scsi_address *ap, int nmsgs, ...)
{
	va_list vap;
	int i;

	ASSERT(nmsgs <= (CDB_GROUP5 - CDB_GROUP0 - 3));
	bzero((caddr_t) sp, sizeof (*sp));
	sp->cmd_pkt.pkt_address = *ap;
	sp->cmd_pkt.pkt_flags = FLAG_NOINTR|FLAG_NOPARITY;
	sp->cmd_pkt.pkt_scbp = (opaque_t) &sp->cmd_scb[0];
	sp->cmd_pkt.pkt_cdbp = (opaque_t) &sp->cmd_cdb[0];
	sp->cmd_flags = CFLAG_CMDPROXY;
	sp->cmd_cdb[ESP_PROXY_TYPE] = ESP_PROXY_SNDMSG;
	sp->cmd_cdb[ESP_PROXY_RESULT] = FALSE;
	sp->cmd_cdb[ESP_PROXY_DATA] = (char) nmsgs;
	va_start(vap, nmsgs);
	for (i = 0; i < nmsgs; i++) {
		sp->cmd_cdb[ESP_PROXY_DATA + 1 + i] = (u_char) va_arg(vap, int);
	}
	va_end(vap);
}


/*
 * Handle resetting the chip in the case
 * that a DISCONNECT interrupt is received.
 */

static void
esp_chip_disconnect(register struct esp *esp)
{
	register volatile struct espreg *ep = esp->e_reg;
	register struct scsi_cmd *sp;

	EPRINTF("esp_chip_disconnect\n");


	/*
	 * We used to have some code in here that cleared
	 * the sync_period && sync_offset registers and
	 * then pushed in a CMD_FLUSH command. This seemed
	 * to cause some problems for reconnecting, so
	 * I nuked those commands. Things have been a bit
	 * happier since then.
	 */

	Esp_cmd(esp, CMD_EN_RESEL);
	if (esp->e_cur_slot != UNDEFINED && (sp = CURRENT_CMD(esp))) {

		/*
		 * If we were running this command without
		 * parity checking, then reload the conf
		 * register (to re-enable parity checking).
		 */
		if ((scsi_options & SCSI_OPTIONS_PARITY) &&
		    (sp->cmd_pkt.pkt_flags & FLAG_NOPARITY)) {
			ep->esp_conf = esp->e_espconf;
		}
	}
	esp->e_sdtr = 0;
}

static void
esp_make_sdtr(struct esp *esp, int msgout_offset, int period, int offset)
{
	register u_char *p = esp->e_cur_msgout + msgout_offset;
	*p++ = (u_char) MSG_EXTENDED;
	*p++ = (u_char) 3;
	*p++ = (u_char) MSG_SYNCHRONOUS;
	*p++ = (u_char) period;
	*p++ = (u_char) offset;
	esp->e_omsglen = 5 + msgout_offset;
	EPRINTF2("esp_make_sdtr: period = %x, offset = %x\n", period, offset);
}


/*
 * Command watchdog routines
 */

#ifdef ESPDEBUG
static int esp_reset_interval = 0;
static int esp_test_timeout_interval = 0;
#endif


/*ARGSUSED*/
static void
esp_watch(caddr_t arg)
{
	struct esp *esp;

	TRACE_0(TR_FAC_SCSI, TR_ESP_WATCH_START, "esp_watch start");

#ifdef ESP_PERF
	esp_ticks += scsi_watchdog_tick;

	if (esp_request_count >= 20000) {
		cmn_err(CE_CONT,
	    "%d reqs/sec (ticks=%d, intrs=%d, reqs=%d, n_cmds=%d, n_disc=%d)\n",
			esp_request_count/esp_ticks, esp_ticks,
			esp_intr_count, esp_request_count,
			(esp_ncmds * scsi_watchdog_tick)/esp_ticks,
			(esp_ndisc * scsi_watchdog_tick)/esp_ticks);
		esp_request_count = esp_ticks = esp_intr_count = esp_ncmds =
			esp_ndisc = 0;
	}
#endif

#ifdef ESP_NO_WATCHDOG
	goto again;
#endif

	if (esp_watchdog_running == 0) {
		esp_watchdog_running++;
	}

	for (esp = esp_softc; esp != (struct esp *) NULL; esp = esp->e_next) {
		if (esp->e_tran.tran_start == 0) {
			continue;
		}
		mutex_enter (ESP_MUTEX);
		INTS_OFF (esp);
		if (esp->e_istats) {
			KIOIP->intrs[KSTAT_INTR_WATCHDOG]++;
		}
		if (esp->e_ncmds) {
			esp_watchsubr(esp);
		}
		ESP_CHECK_STARTQ(esp);

#ifdef ESP_PERF
		esp_ncmds += esp->e_ncmds;
		esp_ndisc += esp->e_ndisc;
#endif
		INTS_ON (esp);
		mutex_exit (ESP_MUTEX);
	}

again:
	(void) timeout(esp_watch, (caddr_t) 0, esp_watchdog_tick);
	TRACE_0(TR_FAC_SCSI, TR_ESP_WATCH_END, "esp_watch end");
}




static void
esp_watchsubr(register struct esp *esp)
{
	register short slot;
	register struct scsi_cmd *sp;
	register int d = ((esp->e_dslot == 0)? 1 : esp->e_dslot);

#ifdef ESP_TEST_TIMEOUT
	if ((esp_ttest == 0) && esp_force_timeout) {
		if (++esp_reset_interval >= 60) {
			esp_reset_interval =  0;
			esp_abort_allcmds(esp);
			return;
		}
	}
#endif /* ESP_TEST_TIMEOUT */


	for (slot = 0; slot < N_SLOTS; slot += d)  {

#ifdef ESP_TEST_RESET
		esp_test_reset1(esp, slot);
#endif /* ESP_TEST_RESET */
#ifdef ESP_TEST_ABORT
		esp_test_abort1(esp, slot);
#endif /* ESP_TEST_ABORT */
#ifdef ESP_TEST_TIMEOUT
		if (esp_test_timeout(esp, esp->e_slots[slot], slot)) {
			return;
		}
#endif /* ESP_TEST_TIMEOUT */

		/*
		 * No connected command- check for disconnected tagged cmds
		 */
		if ((sp = esp->e_slots[slot]) == 0) {
			if (esp->e_tcmds[slot] > 0) {
#ifdef ESPDEBUG
				if (esp->e_tagQ[slot]->e_timeout > 3600) {
					IPRINTF2(
					    "excessive timeout slot %d: %d\n",
					    slot,
					    esp->e_tagQ[slot]->e_timeout);
				}
#endif /* ESPDEBUG */
				esp->e_tagQ[slot]->e_timeout -=
				    scsi_watchdog_tick;
				if (esp->e_tagQ[slot]->e_timeout < 0) {
					if (INTPENDING(esp)) {
						/*
						 * A pending interrupt
						 * defers the sentence
						 * of death.
						 */
						espsvc(esp);
						break;
					}
					esp_cmd_timeout(esp, 0, slot);
					break;
				}
				if ((esp->e_tagQ[slot]->e_timeout) <=
				    scsi_watchdog_tick){
					int i;
					IPRINTF1("pending timeout on slot=%x\n",
						slot);
					IPRINTF("draining all tag queues\n");
					for (i = 0; i < N_SLOTS; i += d) {
						if (esp->e_tcmds[i]) {
							esp->e_throttle[i] = -1;
						}
					}
				}
			}
			continue;
		}


		/*
		 * This command hasn't officially been started yet- drive on
		 */
		if (sp->cmd_pkt.pkt_state == 0 &&
		    esp->e_cur_slot != UNDEFINED && sp != CURRENT_CMD(esp)) {
			continue;
		}


#ifdef ESP_TEST_ABORT
		if (esp_test_abort2(esp, sp, slot)) {
			continue;
		}
		if (sp != esp->e_slots[slot]) {
			continue;
		}
#endif /* ESP_TEST_ABORT */

#ifdef ESP_TEST_RESET
		if (esp_test_reset2(esp, sp, slot)) {
			continue;
		}
		if (sp != esp->e_slots[slot]) {
			continue;
		}
#endif /* ESP_TEST_RESET */

#ifdef ESP_TEST_BUS_RESET
		if (esp_test_bus_reset(esp, sp)) {
			continue;
		}
		if (sp != esp->e_slots[slot]) {
			continue;
		}
#endif /* ESP_TEST_BUS_RESET */

		/*
		 * This command not to be watched- drive on
		 */

		if ((sp->cmd_flags & CFLAG_WATCH) == 0) {
			continue;
		}

#ifdef ESP_TEST_TIMEOUT
		if (esp_ttest & (1<<Tgt(sp))) {
			esp_ttest = 0;
			esp_cmd_timeout(esp, sp, slot);
			continue;
		}
		if ((esp_stest & (1<<Tgt(sp))) && (esp->e_cur_slot == slot) &&
			((esp->e_state	== ACTS_DATA_DONE) ||
			(esp->e_state  == ACTS_DATA)) &&
			((sp->cmd_flags & CFLAG_CMDDISC) == 0)) {
			esp_stest = 0;
			esp_cmd_timeout(esp, sp, slot);
			continue;
		}
		if (sp != esp->e_slots[slot]) {
			continue;
		}
#endif
		/*
		 * Else, knock	off  the timer if any time left.
		 */

		if (sp->cmd_timeout > 0) {
			sp->cmd_timeout -= scsi_watchdog_tick;
			continue;
		}

		/*
		 * No time left for this command. Last check
		 * before killing it.
		 */

		if (INTPENDING(esp)) {
			/*
			 * A pending interrupt
			 * defers the sentence
			 * of death.
			 */
			espsvc(esp);
			break;
		}

		esp_cmd_timeout(esp, sp, slot);
	}
}


#ifdef ESP_TEST_TIMEOUT
static int
esp_test_timeout(struct esp *esp, struct scsi_cmd *sp, int slot)
{
	int target = slot / NTARGETS;

	if (esp_ttest & (1 << target)) {
		if (++esp_test_timeout_interval >= 60) {
			esp_test_timeout_interval = 0;
			IPRINTF1("timeout test on slot %x\n", slot);
			esp_ttest = 0;
			esp_cmd_timeout(esp, sp, slot);
			return (TRUE);
		}
	}
	return (FALSE);
}


#endif /* ESP_TEST_TIMEOUT */

#ifdef ESP_TEST_RESET
static void
esp_test_reset1(struct esp *esp, int slot)
{
	/*
	 * reset an non-active target or reset disconnected tagged
	 * target
	 */
	if (esp_rtest && ((slot % NLUNS_PER_TARGET) == 0)) {
		if (esp_rtest_not_active &&
		    (esp->e_slots[slot] == 0) &&
		    (esp->e_tcmds[slot] == 0)) {
			struct scsi_address ap;
			int i = 0;
			char j = esp_rtest;

			while (j >>= 1)
				i++;
			if (i == slot/NLUNS_PER_TARGET) {
				ap.a_cookie = (int) esp;
				ap.a_target = (char) i;
				ap.a_lun = ap.a_sublun = 0;
				IPRINTF1("reset test not active slot=%x\n",
					slot);
				if (_esp_reset(&ap, RESET_TARGET))
					esp_rtest = 0;
			}
		} else if (!esp_rtest_not_active &&
		    (esp->e_slots[slot] == 0) &&
		    (esp->e_tcmds[slot] != 0)) {
			struct scsi_address ap;
			int i = 0;
			char j = esp_rtest;

			while (j >>= 1)
				i++;
			if (i == slot/NLUNS_PER_TARGET) {
				ap.a_cookie = (int) esp;
				ap.a_target = (char) i;
				ap.a_lun = ap.a_sublun = 0;
				IPRINTF1("reset test disc tagged slot=%x\n",
				    slot);
				if (_esp_reset(&ap, RESET_TARGET))
					esp_rtest = 0;
			}
		}
	}
}

static int
esp_test_reset2(struct esp *esp, struct scsi_cmd *sp, int slot)
{
	if (!esp_rtest_not_active && (esp_rtest & (1<<Tgt(sp)))) {
		if (esp_rtest_disc && (esp->e_slots[slot]) &&
		    (sp->cmd_flags & CFLAG_CMDDISC)) {
			IPRINTF1("reset test disc non-tagged, slot=%x\n", slot);
			if (_esp_reset(&sp->cmd_pkt.pkt_address,
			    RESET_TARGET)) {
				esp_rtest = 0;
				return (TRUE);
			}
		} else if (esp_rtest_disc == 0 && esp->e_slots[slot] &&
		    (sp->cmd_flags & CFLAG_CMDDISC) == 0) {
			IPRINTF1("reset test connected cmd, slot=%x\n", slot);
			if (_esp_reset(&sp->cmd_pkt.pkt_address,
			    RESET_TARGET)) {
				esp_rtest = 0;
				return (TRUE);
			}
		}
	}
	return (FALSE);
}
#endif

#ifdef ESP_TEST_ABORT
static void
esp_test_abort1(struct esp *esp, int slot)
{
	struct scsi_cmd *sp = 0;
	struct scsi_address ap;
	char target = slot/NLUNS_PER_TARGET;
	ap.a_cookie = (int) esp;
	ap.a_target = target;
	ap.a_lun = ap.a_sublun = 0;

	if (esp_atest & (1 << target)) {
		if (esp_atest_disc == 1 && (esp->e_slots[slot] == 0) &&
		    (esp->e_tcmds[slot] != 0)) {
			int tag;

			/*
			 * find the oldest tag
			 */
			for (tag = NTAGS-1; tag >= 0; tag--) {
				if ((sp = esp->e_tagQ[slot]->t_slot[tag]) != 0)
				    break;
			}
			IPRINTF2("abort test disc slot=%x, sp=%x\n", slot, sp);
			if (sp) {
				if (_esp_abort(&ap, &sp->cmd_pkt))
					esp_atest = 0;
			} else {
				if (_esp_abort(&ap, 0))
					esp_atest = 0;
			}

		} else if (esp_atest_disc == 2 && (esp->e_slots[slot] == 0) &&
		    (esp->e_tcmds[slot] != 0)) {

			IPRINTF1("abort all test: disc tagged slot=%x\n",
			    slot);
			if (_esp_abort(&ap, 0))
				esp_atest = 0;

		} else if (esp_atest_disc == 2 && NOTAG(target)) {

			IPRINTF1("abort all test: non-tagged slot=%x\n",
			    slot);
			if (_esp_abort(&ap, 0))
				esp_atest = 0;
		}
	}
}

static int
esp_test_abort2(struct esp *esp, struct scsi_cmd *sp, int slot)
{
	if (sp && (esp_atest & (1<<Tgt(sp)))) {
		if (esp_atest_disc && (sp->cmd_flags & CFLAG_CMDDISC) &&
		    esp->e_slots[slot]) {
			IPRINTF1("abort test disc non-tagged slot=%x\n",
				    slot);
			if (_esp_abort(&sp->cmd_pkt.pkt_address,
			    &sp->cmd_pkt)) {
				esp_atest = 0;
				return (TRUE);
			}
		} else if (esp_atest_disc == 0 && esp->e_slots[slot] &&
		    (sp->cmd_flags & CFLAG_CMDDISC) == 0) {
			IPRINTF1("abort test conn  slot=%x\n", slot);
			if (_esp_abort(&sp->cmd_pkt.pkt_address,
			    &sp->cmd_pkt)) {
				esp_atest = 0;
				return (TRUE);
			}
		}
	}
	return (FALSE);
}
#endif

#ifdef ESP_TEST_BUS_RESET
static int
esp_test_bus_reset(struct esp *esp, struct scsi_cmd *sp)
{
	if (esp_btest & (1<<Tgt(sp))) {
		if (esp_btest_disc && (sp->cmd_flags & CFLAG_CMDDISC)) {
			IPRINTF("bus reset test (disc cmd)\n");
			esp_btest = 0;
			esp_abort_allcmds(esp);
			return (TRUE);
		} else if (esp_btest_disc == 0 &&
		    (sp->cmd_flags & CFLAG_CMDDISC) == 0) {
			IPRINTF("bus reset test (connected cmd)\n");
			esp_btest = 0;
			esp_abort_allcmds(esp);
			return (TRUE);
		}
	}
	return (FALSE);
}
#endif

static void
esp_cmd_timeout(register struct esp *esp, register struct scsi_cmd *sp,
    int slot)
{
	int target = slot / NLUNS_PER_TARGET;
	int lun	   = slot % NLUNS_PER_TARGET;
	int d = ((esp->e_dslot == 0)? 1 : esp->e_dslot);
	int i;


	for (i = 0; i < N_SLOTS; i += d) {
		if (esp->e_throttle[i] == -1) {
			esp->e_throttle[i] = CLEAR_THROTTLE;
		}
	}

	if (((sp && (sp->cmd_flags & CFLAG_CMDDISC)) || (sp == 0)) &&
	    (esp->e_state != STATE_FREE && esp->e_cur_slot != slot)) {
		/*
		 * if the target is currently not connected, then we need
		 * to find out whether the timeout occurred because the
		 * connected target is stuck
		 * clear pkt_comp first so we can still check if the cmd
		 * finished
		 */
		struct scsi_cmd *savesp = sp;
		void (*savec)();

		if (sp) {
			savec = sp->cmd_pkt.pkt_comp;
			sp->cmd_pkt.pkt_comp = 0;
		}

		if (esp_dopoll(esp, SHORT_POLL_TIMEOUT)) {
			IPRINTF("timeout on draining\n");
			/*
			 * the currently connected target is the problem;
			 * switch over to the current target
			 */
			if (esp->e_cur_slot != UNDEFINED) {
				IPRINTF2("timeout is not slot %x but %x\n",
				    slot, esp->e_cur_slot);
				slot = esp->e_cur_slot;
				sp = esp->e_slots[slot];
				ASSERT(sp);
				target = Tgt(sp);
				ASSERT(sp == CURRENT_CMD(esp));
			}
		}
		if (savesp) {
			savesp->cmd_pkt.pkt_comp = savec;
			if (savesp->cmd_flags & CFLAG_COMPLETED) {
				savesp->cmd_flags &= ~CFLAG_COMPLETED;
				esp_call_pkt_comp(esp, savesp);
				/*
				 * the command finished; nothing to do
				 */
				if (savesp == sp) {
					return;
				}
			}
		}
	}

#ifdef ESPDEBUG
	/*
	 * dump all we know about this timeout
	 */

	if (sp) {
		if (sp->cmd_flags & CFLAG_CMDDISC) {
			esplog (esp, CE_WARN,
			    "Disconnected command timeout for Target %d.%d",
			    target, lun);
		} else {
			ASSERT(sp == CURRENT_CMD(esp));
			esplog (esp, CE_WARN,
			    "Current command timeout for Target %d.%d",
			    target, lun);
		}
	} else {
		esplog (0, CE_WARN,
		    "Disconnected tagged cmds (%d) timeout for Target %d.%d",
		    esp->e_tcmds[slot], target, lun);
	}

	if (sp) {
		auto char buf[128];
		register u_char *cp;
		register i;

		esplog (0, CE_WARN, "State=%s (0x%x), Last State=%s (0x%x)",
		    esp_state_name(esp->e_state), esp->e_state,
		    esp_state_name(esp->e_laststate), esp->e_laststate);

		cp = (u_char *) sp->cmd_pkt.pkt_cdbp;
		esplog (0, CE_WARN, "Cmd dump for Target %d Lun %d:",
				Tgt(sp), Lun(sp));
		buf[0] = '\0';
		for (i = 0; i < (int) sp->cmd_cdblen; i++) {
			(void) sprintf(&buf[strlen(buf)], " 0x%x", *cp++);
			if (strlen(buf) > 124)
				break;
		}
		esplog (0, CE_WARN, "cdb=[%s ]", buf);
		if (sp->cmd_pkt.pkt_state & STATE_GOT_STATUS)
			esplog (esp, CE_WARN,
				"Status=0x%x", sp->cmd_pkt.pkt_scbp[0]);

	}

	if (INFORMATIVE) {
		int dma_enabled = 0;
		volatile struct dmaga *dmar = esp->e_dma;

		if (sp == 0 || sp->cmd_flags & CFLAG_CMDDISC) {
			esp_printstate(esp, "Disconnected cmd timeout");
		} else {
			esp_printstate(esp, "Current cmd timeout");
		}

		/*
		 * disable DVMA to avoid a timeout on SS1
		 */
		if (dmar->dmaga_csr & DMAGA_ENDVMA) {
			dmar->dmaga_csr &= ~DMAGA_ENDVMA;
			dma_enabled++;
		}
		if (esp->e_options & ESP_OPT_MASK_OFF_STAT) {
			esp->e_stat = esp->e_reg->esp_stat & ~ESP_STAT_RES;
		} else {
			esp->e_stat = esp->e_reg->esp_stat;
		}
		if (dma_enabled) {
			dmar->dmaga_csr |= DMAGA_ENDVMA;
		}
	}
#endif	/* ESPDEBUG */

	/*
	 * Current command timeout appears to relate often to noisy SCSI
	 * in synchronous mode.
	 */
	if (sp && ((sp->cmd_flags & CFLAG_CMDDISC) == 0)) {
		esp_sync_backoff(esp, sp, slot);
	}

	if (sp) {
		if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
			sp->cmd_pkt.pkt_reason = CMD_TIMEOUT;

		sp->cmd_pkt.pkt_statistics |= STAT_TIMEOUT;
	} else if (esp->e_tagQ[slot]) {
		int tag;

		for (tag = 0; tag < NTAGS; tag++) {
			sp = esp->e_tagQ[slot]->t_slot[tag];
			if (sp) {
				if (sp->cmd_pkt.pkt_reason == CMD_CMPLT)
					sp->cmd_pkt.pkt_reason = CMD_TIMEOUT;

				sp->cmd_pkt.pkt_statistics |= STAT_TIMEOUT;
			}
		}
		sp = 0;
	}


	/*
	 * clear reset delay to prevent a deadlock
	 */
	esp->e_reset_delay[target] = 0;

	if (esp_abort_cmd(esp, sp, slot) == ACTION_SEARCH) {
		(void) esp_ustart(esp, 0, NEW_CMD);
	}
}


static void
esp_sync_backoff(register struct esp *esp, register struct scsi_cmd *sp,
    int slot)
{
	char phase = esp->e_reg->esp_stat & ESP_PHASE_MASK;
	u_short state = esp->e_state;
	u_char tgt = slot / NLUNS_PER_TARGET;
	u_char lun = slot % NLUNS_PER_TARGET;

	/*
	 * Only process data phase hangs.  Also, ignore any data phase
	 * hangs caused by request sense cmds as it's possible they could
	 * be caused by target reverting to asynch.
	 */
	IPRINTF3("esp_sync_backoff: target %d: state=%x, phase=%x\n",
	    tgt, state, phase);

	if (sp) {
		if (state != ACTS_DATA && state != ACTS_DATA_DONE) {
			IPRINTF2("Target %d.%d hang state not in data phase\n",
				tgt, lun);
			return;
		} else if (
		    phase != ESP_PHASE_DATA_IN && phase != ESP_PHASE_DATA_OUT) {
			IPRINTF2("Target %d.%d hang bus not in data phase\n",
				tgt, lun);
			return;
		} else if (
		    (u_char) *(sp->cmd_pkt.pkt_cdbp) == SCMD_REQUEST_SENSE) {
			IPRINTF2("Target %d.%d ignoring request sense hang\n",
				tgt, lun);
			return;
		}
	}

	/*
	 * First we reduce xfer rate 20% and always enable slow cable mode
	 * and if that fails we revert to async with slow cable mode
	 *
	 * XXX: Should I try delaying REQ pulse too?
	 */
	if (esp->e_offset[tgt] != 0) {
#ifdef	ESP_TEST_FAST_SYNC
		register u_int regval, maxreg;
		regval = esp->e_period[tgt];
		maxreg = MAX_SYNC(esp);
		IPRINTF4("regval %d maxreg %d backoff %d for tgt %d\n",
		    regval, maxreg, esp->e_backoff[tgt], tgt);
#endif	ESP_TEST_FAST_SYNC

		/*
		 * Compute sync transfer limits for later compensation.
		 */
		IPRINTF3("Target %d.%d back off using %s params\n", tgt,
			lun, ((esp->e_options & ESP_OPT_FAS)? "FAS" : "ESP"));

		/*
		 * XXX: Should I try delaying REQ pulse too?
		 * XXX: Should I backoff e_default_period too?
		 */

		if (esp->e_backoff[tgt]) {
			esp->e_period[tgt] = 0;
			esp->e_offset[tgt] = 0;
			esp->e_weak |= 1<<tgt;
			esplog(esp, CE_WARN,
			    "Target %d.%d reverting to async. mode",
			    tgt, lun);
		} else {
			(esp->e_backoff[tgt])++;
			esplog(esp, CE_WARN,
			    "Target %d.%d reducing sync. transfer rate",
			    tgt, lun);
		}

		/*
		 * Paranoia: Force sync. renegotiate
		 */
		esp->e_sync_known &= ~(1<<tgt);

	}
	if (((esp->e_options & ESP_OPT_FAS) == 0) &&
	    ((esp->e_espconf & ESP_CONF_SLOWMODE) == 0)) {
		/*
		 * always enable slow cable mode
		 */
		esp->e_espconf |= ESP_CONF_SLOWMODE;
		esp->e_reg->esp_conf |= ESP_CONF_SLOWMODE;
		esplog(esp, CE_WARN, "Reverting to slow SCSI cable mode");
	}
}

/*
 * Abort routines
 */

static int
esp_abort_curcmd(register struct esp *esp)
{
	if (esp->e_cur_slot != UNDEFINED)
		return (esp_abort_cmd(esp, CURRENT_CMD(esp), esp->e_cur_slot));
	else
		return (ACTION_RETURN);
}

static int
esp_abort_cmd(register struct esp *esp, register struct scsi_cmd *sp, int slot)
{
	struct scsi_address ap;

	ap.a_cookie = (int) esp;
	ap.a_target = slot / NLUNS_PER_TARGET;
	ap.a_lun    = slot % NLUNS_PER_TARGET;
	ap.a_sublun = 0;


	if (sp) {
		ASSERT(ap.a_target == Tgt(sp));
		ASSERT(ap.a_lun == Lun(sp));
	}

	/*
	 * first attempt to abort
	 */
	IPRINTF2("attempting abort target %d.%d\n", ap.a_target, ap.a_lun);
	if (sp && _esp_abort(&ap, &sp->cmd_pkt))
		return (ACTION_RETURN);
	else if (sp == 0 && _esp_abort(&ap, 0))
		return (ACTION_RETURN);

	if (esp->e_npolling != 0) {
		IPRINTF("esp_abort_cmd: npolling != 0");
		esp->e_npolling = 0;
	}

	/*
	 * if the target won't listen, then a device reset is useless.
	 * there is also the possibility that the cmd still completed while
	 * we were trying to abort and the target driver may have done a
	 * device reset which has blown away this sp.
	 */

	/*
	 * well, we've tried, now pull the chain
	 */
	IPRINTF("aborting all cmds by bus reset\n");
	return (esp_abort_allcmds(esp));
}

static int
esp_abort_allcmds(register struct esp *esp)
{
	/*
	 * Last resort: Reset everything.
	 */

	New_state(esp, ACTS_RESET);

	esp_internal_reset(esp, ESP_RESET_HW & ~ESP_RESET_IGNORE_BRESET);

	/*
	 * Now that we've reset the SCSI bus,  we'll take a SCSI RESET
	 * interrupt and use that to clean up the state of things.
	 */

	return (ACTION_RETURN);
}


/*
 * Hardware and Software internal reset routines
 */
static void
esp_determine_chip_type(register struct esp *esp)
{
	int i;
	u_char clock_conv;
	u_long ticks;
	volatile struct espreg *ep = esp->e_reg;


	/*
	 * Determine clock frequency of attached ESP chip.
	 *
	 * XXX: We might need to set things up so that non-multiples of
	 * XXX: 5 mhz can be supported. In the interim, if the frequency
	 * XXX: cannot be determined or isn't a multiple of 25mhz, we
	 * XXX: silently assume 20mhz and disable synchronous mode.
	 * Don't use DDI_PROP_DONTPASS on clock frequency property
	 * (it may not always be available in the esp node)
	 */

	i = ddi_getprop(DDI_DEV_T_ANY, esp->e_dev, 0, prop_cfreq, -1);

	/*
	 * Valid clock freqs. are between 10 and 40 MHz.  Otherwise
	 * presume 20 MHz. and complain.  (Notice, that we wrap to
	 * zero at 40 MHz.  Ick!)  This test should NEVER fail!
	 *
	 *	freq (MHz)	clock conversion factor
	 *	10		2
	 *	10.01-15	3
	 *	15.01-20	4
	 *	20.01-25	5
	 *	25.01-30	6
	 *	30.01-35	7
	 *	35.01-40	8 (0)
	 */
	if (i > FIVE_MEG) {
		clock_conv = (i + FIVE_MEG - 1)/ FIVE_MEG;
	} else {
		clock_conv = 0;
	}
	if (clock_conv < CLOCK_10MHZ || clock_conv > CLOCK_40MHZ) {
		esplog(esp, CE_WARN,
		    "Bad clock frequency- setting 20mhz, asynchronous mode");
		esp->e_weak = 0xff;
		clock_conv = CLOCK_20MHZ;
		i = TWENTY_MEG;
	}

	esp->e_clock_conv = clock_conv;
	esp->e_clock_cycle = CLOCK_PERIOD(i);
	ticks = ESP_CLOCK_TICK(esp);
	esp->e_stval = ESP_CLOCK_TIMEOUT(ticks);

#ifdef	ESP_TEST_FAST_SYNC
	IPRINTF5("%d mhz, clock_conv %d, clock_cycle %d, ticks %d, stval %d\n",
		i, esp->e_clock_conv, esp->e_clock_cycle,
		ticks, esp->e_stval);
#endif	ESP_TEST_FAST_SYNC


	ep->esp_conf2 = 0;
	ep->esp_conf2 = 0xa;
	esp->e_default_period = (u_char) CONVERT_PERIOD(DEFAULT_SYNC_PERIOD);
	if ((ep->esp_conf2&0xf) == 0xa) {
		esp->e_espconf2 = (u_char) espconf2;
		ep->esp_conf3 = 0;
		ep->esp_conf3 = 5;
		if (ep->esp_conf3 == 0x5) {
			for (i = 0; i < NTARGETS; i++) {
				esp->e_espconf3[i] = espconf3;
			}
			if (clock_conv > CLOCK_25MHZ) {
				esp->e_espconf2 |= ESP_CONF2_FENABLE;
				ep->esp_conf2 = esp->e_espconf2;
				if (scsi_options & SCSI_OPTIONS_FAST) {
					esp->e_default_period = (u_char)
					    CONVERT_PERIOD(
						DEFAULT_FASTSYNC_PERIOD);
				}
				esp->e_type = FAST;
#ifdef	ESP_TEST_FAST_SYNC
				IPRINTF1("conf3=%x\n", espconf3);
				IPRINTF("found FAST\n");
#endif	ESP_TEST_FAST_SYNC
			} else {
				ep->esp_conf2 = esp->e_espconf2;
				esp->e_type = ESP236;
			}
			ep->esp_conf3 = espconf3;
		} else {
			ep->esp_conf2 = esp->e_espconf2;
			esp->e_type = ESP100A;
		}
	} else {
		esp->e_type = ESP100;
	}

	esp_internal_reset(esp, ESP_RESET_ALL);
}


static void
esp_internal_reset(register struct esp *esp, int reset_action)
{

#ifdef	ESPDEBUG
	if (DEBUGGING) {
		reset_action |= ESP_RESET_MSG;
	}
#endif	/* ESPDEBUG */

	if (reset_action & ESP_RESET_MSG) {
		esp_printstate(esp, "Reset");
	}
	if (reset_action & ESP_RESET_HW) {
		esp_hw_reset(esp, reset_action);
	}

	if (reset_action & ESP_RESET_SOFTC) {
		esp->e_last_slot = esp->e_cur_slot;
		esp->e_cur_slot = UNDEFINED;
		bzero((caddr_t) esp->e_slots,
		    (sizeof (struct scsi_cmd *))*NTARGETS*NLUNS_PER_TARGET);
		bzero((caddr_t) esp->e_offset, NTARGETS * (sizeof (u_char)));
		bzero((caddr_t) esp->e_period, NTARGETS * (sizeof (u_char)));
		esp->e_sync_known = 0;
		esp->e_npolling = 0;
		esp->e_omsglen = 0;
		esp->e_cur_msgout[0] = INVALID_MSG;
		esp->e_last_msgout = INVALID_MSG;
		esp->e_last_msgin = INVALID_MSG;

		/*
		 * esp->e_weak && esp->e_nodisc && ncmds && ndiscs  are
		 * preserved across softc resets.
		 */
		New_state(esp, STATE_FREE);
	}
	LOG_STATE(esp, ACTS_RESET, esp->e_stat, -1, reset_action);
}

static void
esp_hw_reset(struct esp *esp, int action)
{
	register volatile struct espreg *ep = esp->e_reg;
	register volatile struct dmaga *dmar = esp->e_dma;
	u_char junk, i;
	int sbus_reruns;

	if (action & ESP_RESET_DMA) {
		if (action & ESP_RESET_MSG) {
			eprintf (esp, "resetting DMA engine\n");
		}

		/*
		 * This approach should preserve any LANCE bits...
		 */
		dmar->dmaga_csr |= DMAGA_RESET;

		/*
		 * *DON'T* use a straight assign to zero!
		 */
		dmar->dmaga_csr &= ~DMAGA_RESET; /* clear it */

		switch (DMAGA_REV(dmar)) {
		case ESC1_REV1:
			sbus_reruns =
			    ddi_getprop(DDI_DEV_T_ANY, esp->e_dev, 0,
			    "reruns", 0);
			if (sbus_reruns) {
				esp->e_options |= ESP_OPT_SBUS_RERUNS;
			}
			IPRINTF2 ("DMA Rev: 0x%x with %s\n", DMAGA_REV(dmar),
			    sbus_reruns ? "SBus Reruns" : "No SBus Reruns");

			if (!(esplim->dlim_burstsizes & BURST32))
				DMAESC_SETBURST16(dmar);
			dmar->dmaga_csr |= DMAESC_EN_ADD;
			break;

		case DMA_REV2:
			if (esp->e_type != ESP100)
				dmar->dmaga_csr |= DMAGA_TURBO;
			break;

		case DMA_REV3:
			dmar->dmaga_csr &= ~DMAGA_TURBO;
			dmar->dmaga_csr |= DMAGA_TWO_CYCLE;

			if (esplim->dlim_burstsizes & BURST32)
				DMA2_SETBURST32(dmar);
			break;

		default:
			break;
		}
	}

	if (action & ESP_RESET_ESP) {
		if (action & ESP_RESET_MSG)
			eprintf (esp, "resetting ESP chip\n");

		Esp_cmd(esp, CMD_RESET_ESP);	/* hard-reset ESP chip */
		/*
		 * according to Emulex, 2 NOPs with DMA are required here
		 * (essential for FAS101; id_code is unreliable if we don't
		 * do this)
		 */
		Esp_cmd(esp, CMD_NOP | CMD_DMA);
		Esp_cmd(esp, CMD_NOP | CMD_DMA);

		/*
		 * Re-load chip configurations
		 */

		ep->esp_clock_conv = esp->e_clock_conv & CLOCK_MASK;
		ep->esp_timeout = esp->e_stval;
		ep->esp_sync_period = 0;
		ep->esp_sync_offset = 0;

		/*
		 * enable default configurations
		 */

		if (esp->e_type == FAST) {
			register u_char idcode, fcode;

			idcode = ep->esp_id_code;
			fcode =
			    (u_char)(ep->esp_id_code & ESP_FCODE_MASK)>>
			    (u_char) 3;
			if (fcode == ESP_FAS236)
				esp->e_type = FAS236;
			else
				esp->e_type = FAS100A;
#ifdef	ESP_TEST_FAST_SYNC
			IPRINTF2("Family code %d, revision %d\n",
				fcode, (idcode & ESP_REV_MASK));
#endif	ESP_TEST_FAST_SYNC
		}

		ep->esp_conf = esp->e_espconf;
		switch (esp->e_type) {
		case FAS236:
			IPRINTF("type is FAS236\n");
			for (i = 0; i < NTARGETS; i++) {
				esp->e_espconf3[i] |= ESP_CONF3_236_FASTCLK;
			}
			ep->esp_conf3 = esp->e_espconf3[0];
			esp->e_espconf3_fastscsi = ESP_CONF3_236_FASTSCSI;

			ep->esp_conf2 = esp->e_espconf2;

			/*
			 * check if differential scsi bus; if so then no
			 * req/ack delay desired
			 */
			if (ddi_getprop(DDI_DEV_T_ANY, esp->e_dev,
			    DDI_PROP_DONTPASS, "differential", 0)) {
				IPRINTF("differential scsibus\n");
				esp->e_req_ack_delay = 0;
			} else {
				esp->e_req_ack_delay =
				    DEFAULT_REQ_ACK_DELAY_236;
			}
			esp->e_options |= ESP_OPT_DMA_OUT_TAG | ESP_OPT_FAS;
			break;

		case FAS100A:
			IPRINTF("type is FAS100A or 101A\n");
			for (i = 0; i < NTARGETS; i++) {
				esp->e_espconf3[i] |= ESP_CONF3_100A_FASTCLK;
			}
			ep->esp_conf3 = esp->e_espconf3[0];
			esp->e_espconf3_fastscsi = ESP_CONF3_100A_FASTSCSI;

			ep->esp_conf2 = esp->e_espconf2;
			esp->e_req_ack_delay = DEFAULT_REQ_ACK_DELAY_101;
			esp->e_options |= ESP_OPT_DMA_OUT_TAG | ESP_OPT_FAS;
			break;

		case FAST:
			IPRINTF("type is FAST\n");
			esp->e_options |= ESP_OPT_DMA_OUT_TAG | ESP_OPT_FAS;
			break;

		case ESP236:
			IPRINTF("type is ESP236\n");
			ep->esp_conf2 = esp->e_espconf2;
			ep->esp_conf3 = esp->e_espconf3[0];
			esp->e_options |= ESP_OPT_DMA_OUT_TAG;
			break;

		case ESP100A:
			IPRINTF("type is ESP100A\n");
			ep->esp_conf2 = esp->e_espconf2;
			esp->e_options |= ESP_OPT_DMA_OUT_TAG |
			    ESP_OPT_MASK_OFF_STAT;
			break;

		case ESP100:
			IPRINTF("type is ESP100\n");
			IPRINTF("disable sync mode\n");
			esp->e_weak = 0xff;
			esp->e_options |= ESP_OPT_MASK_OFF_STAT;
			break;

		default:
			IPRINTF("type is ???\n");
			break;
		}
		/*
		 * Just in case...
		 * clear interrupt
		 */
		junk = ep->esp_intr;

#ifdef	ESP_TEST_FAST_SYNC
		IPRINTF1("clock conversion = %x\n", esp->e_clock_conv);

		IPRINTF2("conf = %x (%x)\n", esp->e_espconf, ep->esp_conf);
		if (esp->e_type > ESP100) {
			IPRINTF2("conf2 = %x (%x)\n",
			    esp->e_espconf2, ep->esp_conf2);
		}
		if (esp->e_type > ESP100A) {
			IPRINTF1("conf3=%x (read back)\n", ep->esp_conf3);
			IPRINTF4("conf3 (for target 0 - 3) = %x %x %x %x\n",
			    esp->e_espconf3[0], esp->e_espconf3[1],
			    esp->e_espconf3[2], esp->e_espconf3[3]);
			IPRINTF3("conf3 (for target 4 - 6) = %x %x %x\n",
			    esp->e_espconf3[4],
			    esp->e_espconf3[5], esp->e_espconf3[6]);
			IPRINTF2("req_ack_delay (0x%x) = %x\n",
			    &esp->e_req_ack_delay, esp->e_req_ack_delay);

		}
#endif	ESP_TEST_FAST_SYNC
	}

	if (action & ESP_RESET_SCSIBUS) {
		if (action & ESP_RESET_MSG) {
			eprintf (esp, "resetting SCSI bus (%s)\n",
			    (action & ESP_RESET_IGNORE_BRESET) ?
			    "ignored" : "not ignored");
		}


		if (scsi_reset_delay > MAX_SCSI_RESET_DELAY) {
			scsi_reset_delay =  MAX_SCSI_RESET_DELAY;
		}

		if (action & ESP_RESET_IGNORE_BRESET) {
			ep->esp_conf = ESP_CONF_DISRINT | esp->e_espconf;
			Esp_cmd(esp, CMD_RESET_SCSI);
			ep->esp_conf = esp->e_espconf;
			if (esp_watchdog_running == 0) {
				drv_usecwait(scsi_reset_delay * 1000000);
			}
			junk = ep->esp_intr;
		} else {
			Esp_cmd(esp, CMD_RESET_SCSI);
			if (esp_watchdog_running == 0) {
				drv_usecwait(scsi_reset_delay * 1000000);
			}
		}
		if (esp_watchdog_running) {
			int i;

			for (i = 0; i < NTARGETS * NLUNS_PER_TARGET; i++) {
				esp->e_throttle[i] = 0;
			}
			for (i = 0; i < NTARGETS; i++) {
				esp->e_reset_delay[i] =
				    (char) scsi_reset_delay;
			}
			esp_start_watch_reset_delay();
		}
	}
#ifdef	lint
	junk = junk;
#endif	/* lint */
}


/*
 * Error logging, printing, and debug print routines
 */

#include <sys/varargs.h>
static char *esp_label = "esp";

static void
esplog(struct esp *esp, int level, const char *fmt, ...)
{
	auto char buf[256];
	dev_info_t *dev;
	va_list ap;

	if (esp) {
		dev = esp->e_dev;
	} else {
		dev = 0;
	}

	va_start(ap, fmt);
	(void) vsprintf(buf, fmt, ap);
	va_end(ap);

	scsi_log(dev, esp_label, level, "%s", buf);
}


/*VARARGS2*/
static void
eprintf(struct esp *esp, const char *fmt, ...)
{
	auto char buf [256];
	dev_info_t *dev;
	va_list ap;

	if (esp) {
		dev = esp->e_dev;
	} else {
		dev = 0;
	}

	va_start(ap, fmt);
	(void) vsprintf(buf, fmt, ap);
	va_end(ap);

#ifdef ESPDEBUG
	scsi_log(dev, esp_label, SCSI_DEBUG, "%s", buf);
#else
	scsi_log(dev, esp_label, CE_CONT, "%s", buf);
#endif
}


#ifdef ESPDEBUG
static void
esp_stat_int_print(struct esp *esp)
{
	eprintf(esp, "\tStat=0x%b, Intr=0x%b\n", esp->e_stat,
	    esp_stat_bits, esp->e_intr, esp_int_bits);
}
#endif /* ESPDEBUG */


static void
esp_printstate(register struct esp *esp, char *msg)
{
	register volatile struct espreg *ep = esp->e_reg;
	volatile struct dmaga *dmar = esp->e_dma;
	register struct scsi_cmd *sp;
	u_char fifo_flag;
	u_int csr = dmar->dmaga_csr;
	u_int count = dmar->dmaga_count;
	u_int addr = dmar->dmaga_addr;

	eprintf(esp, "%s\n", msg);
	eprintf((struct esp *) 0,
	    "\tState=%s Last State=%s\n", esp_state_name(esp->e_state),
	    esp_state_name(esp->e_laststate));

	/*
	 * disable DVMA to avoid a timeout on SS1
	 */
	if (dmar->dmaga_csr & DMAGA_ENDVMA) {
		dmar->dmaga_csr &= ~DMAGA_ENDVMA;
		fifo_flag = ep->esp_fifo_flag;
		dmar->dmaga_csr |= DMAGA_ENDVMA;
	} else {
		fifo_flag = ep->esp_fifo_flag;
	}

	eprintf((struct esp *) 0,
	    "\tLatched stat=0x%b intr=0x%b fifo 0x%x\n", esp->e_stat,
	    esp_stat_bits, esp->e_intr, esp_int_bits, fifo_flag);
	eprintf((struct esp *) 0,
	    "\tlast msg out: %s; last msg in: %s\n",
	    scsi_mname(esp->e_last_msgout), scsi_mname(esp->e_last_msgin));
	eprintf((struct esp *) 0, "\tDMA csr=0x%b\n", csr, dmaga_bits);
	eprintf((struct esp *) 0,
	    "\taddr=%x dmacnt=%x last=%x last_cnt=%x\n", addr, count,
	    esp->e_lastdma, esp->e_lastcount);

	if (esp->e_cur_slot != UNDEFINED && (sp = CURRENT_CMD(esp))) {
		esp_dump_cmd(sp);
	}
#ifdef	ESPDEBUG
	if (espdebug)
		esp_dump_state(esp);
#endif	/* ESPDEBUG */
}

#ifdef	ESPDEBUG
static void
esp_dump_state(struct esp *esp)
{
	register short x, z;
	auto char buf[128];

	z = esp->e_phase_index;
	for (x = 1; x <= NPHASE; x++) {
		register short y;

		z = --z & (NPHASE - 1);
		y = esp->e_phase[z].e_save_state;
		if (y == STATE_FREE)
			break;

		(void) sprintf(&buf[0], "\tcurrent phase 0x%x=%s",
			y, esp_state_name((u_short)y));

		(void) sprintf(&buf[strlen(buf)], "\tstat=0x%x",
			esp->e_phase[z].e_save_stat);

		if (esp->e_phase[z].e_val1 != -1) {
			(void) sprintf(&buf[strlen(buf)], "\t0x%x",
				esp->e_phase[z].e_val1);
		}

		if (esp->e_phase[z].e_val2 != -1) {
			(void) sprintf(&buf[strlen(buf)], "\t0x%x",
				esp->e_phase[z].e_val2);
		}
		eprintf((struct esp *) 0, "%s\n", buf);
	}
}
#endif	/* ESPDEBUG */

static void
esp_dump_cmd(struct scsi_cmd *sp)
{
	register i;
	register u_char *cp = (u_char *) sp->cmd_pkt.pkt_cdbp;
	auto char buf[128];

	buf[0] = '\0';
	eprintf((struct esp *) 0,
	    "\tCmd dump for Target %d Lun %d:\n", Tgt(sp), Lun(sp));


	(void) sprintf(&buf[0], "\tcdblen=%d, cdb=[", sp->cmd_cdblen);
	for (i = 0; i < (int) sp->cmd_cdblen; i++) {
		(void) sprintf(&buf[strlen(buf)], " 0x%x", *cp++);
	}
	if (sp->cmd_pkt.pkt_state & STATE_GOT_STATUS) {
		(void) sprintf(&buf[strlen(buf)],
		    " ]; Status=0x%x\n", sp->cmd_pkt.pkt_scbp[0]);
	} else {
		(void) sprintf(&buf[strlen(buf)], " ]\n");
	}
	eprintf((struct esp *) 0, buf);

	eprintf((struct esp *) 0,
	    "\tpkt_state=0x%b pkt_flags=0x%x pkt_statistics=0x%x\n",
	    sp->cmd_pkt.pkt_state, scsi_state_bits, sp->cmd_pkt.pkt_flags,
	    sp->cmd_pkt.pkt_statistics);
	eprintf((struct esp *) 0,
	    "\tcmd_flags=0x%x cmd_timeout=%d\n", sp->cmd_flags,
	    sp->cmd_timeout);

#ifdef NOTYET
	esp_dump_datasegs(sp);
#endif
}

#ifdef NOTYET
static void
esp_dump_datasegs(struct scsi_cmd *sp)
{
	/* XXXX */
}
#endif

static char *
esp_state_name(u_short state)
{
	if (state == STATE_FREE) {
		return ("FREE");
	} else if ((state & STATE_SELECTING) &&
		    (!(state & ACTS_LOG))) {
		if (state == STATE_SELECT_NORMAL)
			return ("SELECT");
		else if (state == STATE_SELECT_N_STOP)
			return ("SEL&STOP");
		else if (state == STATE_SELECT_N_SENDMSG)
			return ("SELECT_SNDMSG");
		else if (state == STATE_SELECT_N_TAG)
			return ("STATE_SELECT_N_TAG");
		else
			return ("SEL_NO_ATN");
	} else {
		static struct {
			char *sname;
			char state;
		} names[] = {
			"CMD_START",		ACTS_CMD_START,
			"CMD_DONE",		ACTS_CMD_DONE,
			"MSG_OUT",		ACTS_MSG_OUT,
			"MSG_OUT_DONE",		ACTS_MSG_OUT_DONE,
			"MSG_IN",		ACTS_MSG_IN,
			"MSG_IN_MORE",		ACTS_MSG_IN_MORE,
			"MSG_IN_DONE",		ACTS_MSG_IN_DONE,
			"CLEARING",		ACTS_CLEARING,
			"DATA",			ACTS_DATA,
			"DATA_DONE",		ACTS_DATA_DONE,
			"CMD_CMPLT",		ACTS_C_CMPLT,
			"UNKNOWN",		ACTS_UNKNOWN,
			"RESEL",		ACTS_RESEL,
			"ENDVEC",		ACTS_ENDVEC,
			"RESET",		ACTS_RESET,
			"ABORTING",		ACTS_ABORTING,
			"SPANNING",		ACTS_SPANNING,
			"FROZEN",		ACTS_FROZEN,
			"PREEMPTED",		ACTS_PREEMPTED,
			"PROXY",		ACTS_PROXY,
			"SYNCHOUT",		ACTS_SYNCHOUT,
			"CMD_LOST",		ACTS_CMD_LOST,
			"DATAOUT",		ACTS_DATAOUT,
			"DATAIN",		ACTS_DATAIN,
			"STATUS",		ACTS_STATUS,
			"DISCONNECT",		ACTS_DISCONNECT,
			"NOP",			ACTS_NOP,
			"REJECT",		ACTS_REJECT,
			"RESTOREDP",		ACTS_RESTOREDP,
			"SAVEDP",		ACTS_SAVEDP,
			"BAD_RESEL",		ACTS_BAD_RESEL,
			"LOG",			ACTS_LOG,
			"TAG",			ACTS_TAG,
			"CMD",			ACTS_CMD,
			"SELECT",		ACTS_SELECT,
#ifdef ESPDEBUG
			"ESP_CMD",		ACTS_ESP_CMD,
			"NEW_STATE",		ACTS_NEW_STATE,
#endif /* ESPDEBUG */
			0
		};
		register i;
		for (i = 0; names[i].sname; i++) {
			if (names[i].state == state)
				return (names[i].sname);
		}
	}
	return ("<BAD>");
}


static int
esp_set_window(struct esp *esp, register struct scsi_cmd *sp, const char *fmt)
{
	u_long off;
	u_int len;

	if (ddi_dma_curwin(sp->Handle, (off_t *)&off, &len)) {
		esplog(esp, CE_WARN, "no dma window on %s operation", fmt);
		return (-1);
	}
	if (sp->cmd_data >= off + len || sp->cmd_data < off) {
		/*
		 * We can assume power of two for len.
		 */
		off = (sp->cmd_data & (len - 1));
		if (ddi_dma_movwin(sp->Handle, (off_t *)&off, &len,
		    &sp->Cookie)) {
			esplog (esp, CE_WARN,
			    "unable to set new window at %x for %s operation",
			    sp->cmd_data, fmt);
			return (-1);
		}
		sp->cmd_dmawinsize = len;
		sp->cmd_curaddr = sp->Cookie.dmac_address;
	}
	return (0);
}


/*
 * get auto request sense packet ready
 */

#define	RQ_MAKECOM_COMMON(pktp, flag, cmd)   \
	(pktp)->pkt_flags = (flag), \
	((union scsi_cdb *)(pktp)->pkt_cdbp)->scc_cmd = (cmd), \
	((union scsi_cdb *)(pktp)->pkt_cdbp)->scc_lun = \
	    (pktp)->pkt_address.a_lun

#define	RQ_MAKECOM_G0(pktp, flag, cmd, addr, cnt)    \
	RQ_MAKECOM_COMMON((pktp), (flag), (cmd)), \
	FORMG0ADDR(((union scsi_cdb *)(pktp)->pkt_cdbp), (addr)), \
	FORMG0COUNT(((union scsi_cdb *)(pktp)->pkt_cdbp), (cnt))


static struct scsi_pkt *
get_rqpkt(struct scsi_address *ap, caddr_t *datap, int cdblen, int statuslen,
    int datalen, int readflag, int (*func)())
{
	struct scsi_pkt *pkt = (struct scsi_pkt *) 0;
	struct buf local;
	caddr_t p;

	if (!datap)
		return (pkt);

	*datap = (caddr_t) 0;
	bzero ((caddr_t) &local, sizeof (struct buf));


	p = (caddr_t) kmem_zalloc((unsigned) datalen, KM_NOSLEEP);
	if (p == 0) {
		return (pkt);
	}
	local.b_un.b_addr = p;

	if (readflag)
		local.b_flags = B_READ;
	local.b_bcount = datalen;

	pkt = scsi_init_pkt(ap,	 (struct scsi_pkt *) NULL, (opaque_t) &local,
	    cdblen, statuslen, 0, 0, func, NULL);
	if (!pkt) {
		kmem_free(p, (unsigned) datalen);
	} else {
		*datap = local.b_un.b_addr;
	}
	return (pkt);
}


static void
dummy_callback(struct scsi_cmd *sp)
{
	register struct esp *esp =
	    (struct esp *) sp->cmd_pkt.pkt_address.a_cookie;
	EPRINTF1("dummy callback sp=%s\n", sp);
}

static int
esp_create_arq_pkt(struct esp *esp, struct scsi_address *ap, int size)
{
	/*
	 * Allocate a request sense packet using get_pktiopb
	 */
	register struct scsi_cmd *rqpktp;
	int slot = ap->a_target * NLUNS_PER_TARGET | ap->a_lun;
	int rval = 0;

	/*
	 * if size is 0, then disable auto rqsense
	 */
	if (size == 0) {
		/*
		 * if there is still a pkt saved or no rqpkt
		 * then we cannot deallocate or there is nothing to do
		 */
		if (esp->e_save_pkt[slot]) {
			rval = -1;
		} else if ((rqpktp = esp->e_arq_pkt[slot]) != 0) {
			scsi_destroy_pkt((struct scsi_pkt *) rqpktp, NULL);
			kmem_free((caddr_t) esp->e_rq_sense_data[slot],
			    sizeof (struct scsi_extended_sense));
			esp->e_rq_sense_data[slot] = 0;
		}
	} else {
		/*
		 * it would be nicer if we could allow the target driver
		 * to specify the size but this is easier and OK for most
		 * drivers
		 */
		size = sizeof (struct scsi_extended_sense);
		rqpktp = (struct scsi_cmd *) get_rqpkt(ap,
		    (caddr_t *) &esp->e_rq_sense_data[slot],
		    CDB_GROUP0, 1, size, B_READ, NULL_FUNC);

		if (rqpktp) {
			RQ_MAKECOM_G0(((struct scsi_pkt *) rqpktp),
			    FLAG_NOPARITY | FLAG_SENSING | FLAG_HEAD |
			    FLAG_NODISCON,
			    (char) SCMD_REQUEST_SENSE, 0, (char) size);
			rqpktp->cmd_flags |= CFLAG_CMDARQ;
			rqpktp->cmd_pkt.pkt_comp = dummy_callback;
			esp->e_arq_pkt[slot] = rqpktp;
		} else {
			IPRINTF("unable to do auto request sense\n");
			rval = -1;
		}
	}
	return (rval);
}


/*
 * complete an arq packet by copying over transport info and the actual
 * request sense data
 */
static void
esp_complete_arq_pkt(struct esp *esp, struct scsi_cmd *sp)
{
	int slot = Tgt(sp) * NLUNS_PER_TARGET | Lun(sp);
	struct scsi_cmd *ssp = esp->e_save_pkt[slot];
	register struct scsi_arq_status *arqstat;

	EPRINTF1("completing arq pkt sp=%x\n", sp);

	ASSERT(ssp != 0);
	ASSERT(sp == esp->e_arq_pkt[slot]);

	arqstat = (struct scsi_arq_status *) (ssp->cmd_pkt.pkt_scbp);
	arqstat->sts_rqpkt_status = *((struct scsi_status *)
		(sp->cmd_pkt.pkt_scbp));
	arqstat->sts_rqpkt_reason = sp->cmd_pkt.pkt_reason;
	arqstat->sts_rqpkt_state  = sp->cmd_pkt.pkt_state;
	arqstat->sts_rqpkt_statistics = sp->cmd_pkt.pkt_statistics;
	arqstat->sts_rqpkt_resid  = sp->cmd_pkt.pkt_resid;
	(void) ddi_dma_sync (sp->Handle, 0, (u_int) -1, DDI_DMA_SYNC_FORCPU);
	arqstat->sts_sensedata = *(esp->e_rq_sense_data[slot]);

	ssp->cmd_pkt.pkt_state |= STATE_ARQ_DONE;

	esp->e_save_pkt[slot] = 0;

	/*
	 * now we can  finally complete the original packet
	 */
	esp_call_pkt_comp(esp, ssp);
}

/*
 * start an arq packet
 */

int esp_no_arq;

static int
esp_start_arq_pkt(struct esp *esp, struct scsi_cmd *sp)
{
	struct scsi_cmd *arqsp;
	int slot = Tgt(sp) * NLUNS_PER_TARGET | Lun(sp);

	arqsp = esp->e_arq_pkt[slot];

	if (esp_no_arq) {
		return (-1);
	}

	if (arqsp == sp) {
		IPRINTF("cannot arq on arq pkt\n");
		return (-1);
	}

	if (arqsp == 0) {
		IPRINTF("no arq packet\n");
		return (-1);
	}


	EPRINTF1("starting arq for slot %x\n", sp);

	bzero((caddr_t) esp->e_rq_sense_data[slot],
	    sizeof (struct scsi_extended_sense));
	EPRINTF3("slot=%x, arqsp=%x, save_pkt=%x\n", slot, arqsp,
		esp->e_arq_pkt[slot]);

	ASSERT(esp->e_save_pkt[slot] == 0);
	esp->e_save_pkt[slot] = sp;

	/*
	 * copy the timeout from the original packet by lack of a better
	 * value
	 * we could take the residue of the timeout but that could cause
	 * premature timeouts perhaps
	 */
	arqsp->cmd_pkt.pkt_time = sp->cmd_pkt.pkt_time;
	arqsp->cmd_flags &= ~CFLAG_TRANFLAG;
	if (_esp_start(esp, arqsp, TRAN_BUSY_OK) != TRAN_ACCEPT) {
		esp->e_save_pkt[slot] = 0;
		IPRINTF("arq packet has not been accepted\n");
		return (-1);
	}
	return (0);
}
