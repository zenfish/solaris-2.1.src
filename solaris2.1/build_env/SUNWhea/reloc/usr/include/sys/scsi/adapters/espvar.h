
/*
 * Copyright (c) 1988-1991 by Sun Microsystems, Inc.
 */

#ifndef _SYS_SCSI_ADAPTERS_ESPVAR_H
#define	_SYS_SCSI_ADAPTERS_ESPVAR_H

#pragma ident	"@(#)espvar.h	1.18	92/09/23 SMI"

/*
 * Emulex ESP (Enhanced Scsi Processor) Definitions,
 * Software && Hardware.
 */

/*
 * General SCSI includes
 */
#include <sys/scsi/scsi.h>

/*
 * Include hardware definitions for the ESP generation chips.
 */
#include <sys/scsi/adapters/espreg.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Compile options
 */
#if DEBUG || lint

#define	ESPDEBUG		/* turn on debugging code */
#define	ESPTEST

#ifdef ESPTEST
#define	ESP_TEST_FAST_SYNC	/* turn on fast synch. test code */
#define	ESP_TEST_PARITY		/* turn on parity test code */
#define	ESP_TEST_ABORT		/* turn on abort test code */
#define	ESP_TEST_RESET		/* turn on device reset code */
#define	ESP_TEST_TIMEOUT	/* turn on timeout test code */
#define	ESP_TEST_BUS_RESET	/* turn on bus reset code */
#define	ESP_TEST_RQSENSE	/* test rqsense with renegotiation */
#define	ESP_NEW_HW_DEBUG	/* turn on debug code for new h/w */
#endif /* ESPTEST */

#endif /* DEBUG */

#ifdef	__STDC__
#define	VOLATILE	volatile
#else
#define	VOLATILE
#endif

/*
 * Software Definitions
 */

#define	POLL_TIMEOUT		(1 * 30000000)	/* in usec, about 1/2 min */
#define	SHORT_POLL_TIMEOUT	(1000000) /* in usec, about 1 secs */
#define	ESP_MUTEX		(&esp->e_tran.tran_mutex)


/*
 * Data Structure for this Host Adapter.
 */


/*
 * Tag lookup array structure
 */
struct t_slots {
	short			e_dups;
	u_char			e_tags;
	long			e_timeout;
	long			e_timebase;
	struct scsi_cmd *	t_slot[NTAGS];
};


#define	N_SLOTS			(NTARGETS*NLUNS_PER_TARGET)

struct esp {
	/*
	 * Configuration information for this host adapter
	 */

	/*
	 * This structure must be first.
	 *
	 * Each host adapter will export the address of this structure,
	 * which defines function entry points, as well as a splx() cookie
	 * needed to mask interrupts for this device, to the library. The
	 * library will use the address of this structure to to form
	 * SCSI device addresses- the address of this structure will
	 * be encoded in the 'a_cookie' field of the SCSI device address.
	 *
	 * All requests are defined such that the SCSI address is either
	 * a formal paramter, or contained within a formal parameter.
	 *
	 * Therefore, each function entry in the driver will know that
	 * the 'a_cookie' field points to a transport structure, which
	 * will then allow each function to retrieve a pointer to the
	 * correct softc structure.
	 *
	 * Change from 4.X: cross reference to autoconfig structure
	 * (dev_info) now in transport structure.
	 */

	struct scsi_transport	e_tran;
#define	e_dev  e_tran.tran_dev


	/*
	 * Next in a linked list of host adapters
	 */

	struct esp	*e_next;

	/*
	 * Type byte for this host adapter (53C90, 53C90A, ESP-236)
	 */

	u_char		e_type;

	/*
	 * value for configuration register 1.
	 * Also contains Initiator Id.
	 */

	u_char		e_espconf;

	/*
	 * value for configuration register 2 (ESP100A)
	 */

	u_char		e_espconf2;

	/*
	 * value for configuration register 3 (ESP236/FAS)
	 */

	u_char		e_espconf3[NTARGETS];
	u_char		e_espconf3_fastscsi;

	/*
	 * clock conversion register value for this host adapter.
	 * clock cycle value * 1000 for this host adapter,
	 * to retain 5 significant digits.
	 */

	u_char		e_clock_conv;
	u_short		e_clock_cycle;

	/*
	 * selection timeout register value
	 */

	u_char		e_stval;

	/*
	 * State of the host adapter
	 */
	u_char	e_sdtr;		/*
				 * Count of sync data negotiation messages:
				 * zeroed for every selection attempt,
				 * every reconnection, and every disconnect
				 * interrupt. Each SYNCHRONOUS DATA TRANSFER
				 * message, both coming from the target, and
				 * sent to the target, causes this tag to be
				 * incremented. This allows the received
				 * message handling to determine whether
				 * a received SYNCHRONOUS DATA TRANSFER
				 * message is in response to one that we
				 * sent.
				 */
	u_char	e_stat;		/* soft copy of status register */
	u_char	e_intr;		/* soft copy of interrupt register */
	u_char	e_step;		/* soft copy of step register */
	u_char	e_abort;	/* indicates that an abort message went out */
	u_char	e_reset;	/*
				 * indicates that a device reset message
				 * went out
				 */
	u_char	e_last_cmd;	/* last cmd sent to esp chip */

	u_short e_state;	/* state of the driver */
	u_short e_laststate;	/* last state of the driver */

	/*
	 * Message handling: enough space is reserved for the expected length
	 * of all messages we could either send or receive.
	 *
	 * For sending, we expect to send only SYNCHRONOUS extended messages
	 * (5 bytes). We keep a history of the last message sent, and in order
	 * to control which message to send, an output message length is set
	 * to indicate whether and how much of the message area is to be used
	 * in sending a message. If a target shifts to message out phase
	 * unexpectedly, the default action will be to send a MSG_NOP message.
	 *
	 * After the successful transmission of a message, the initial message
	 * byte is moved to the e_last_msgout area for tracking what was the
	 * last message sent.
	 */

#define	OMSGSIZE	12
	u_char		e_cur_msgout[OMSGSIZE];
	u_char		e_last_msgout;
	u_char		e_omsglen;


	/*
	 * We expect, at, most, to receive a maximum of 7 bytes
	 * of an incoming extended message (MODIFY DATA POINTER),
	 * and thus reserve enough space for that.
	 */

#define	IMSGSIZE	8
	u_char		e_imsgarea[IMSGSIZE];

	/*
	 * These are used to index how far we've
	 * gone in receiving incoming  messages.
	 */

	u_char		e_imsglen;
	u_char		e_imsgindex;

	/*
	 * Saved last msgin.
	 */
	u_char		e_last_msgin;



	/*
	 * Target information
	 *	Synchronous SCSI Information,
	 *	Disconnect/reconnect capabilities
	 *	Noise Susceptibility
	 */
	u_char	e_offset[NTARGETS];	/* synchronous offset */
	u_char	e_period[NTARGETS];	/* synchronous periods */
	u_char	e_neg_period[NTARGETS];	/* synchronous periods (negotiated) */
	u_char	e_backoff[NTARGETS];	/* synchronous period compensation */
					/* 0: no backoff 1: do backoff now */
					/* 2: no backoff now but goto async */
					/* on next failure */
	u_char	e_default_period;	/* default sync period */
	u_char	e_req_ack_delay;	/* req ack delay in offset reg */

	/*
	 * This u_char is a bit map for targets
	 * whose SYNC capabilities are known.
	 */
	u_char		e_sync_known;

	/*
	 * This u_char is a bit map for targets who
	 * don't appear to be able to disconnect.
	 */
	u_char		e_nodisc;

	/*
	 * This u_char is a bit map for targets
	 * who seem to be susceptible to noise.
	 */
	u_char		e_weak;

	/*
	 * This u_char is a bit map for targets
	 * that have been successfully probed
	 * talked to before.
	 */
	u_char		e_targets;

	/*
	 * This byte is a bit map for targets who don't appear
	 * to be able to support tagged commands.
	 */
	u_char		e_notag;

#ifdef PUT_ON_HOLD
	/*
	 * while aborting or resetting,	 cmds are put
	 * on hold Q, and restarted later
	 */
	u_char		e_put_on_hold;
#endif /* PUT_ON_HOLD */

	/*
	 * flag to indicate that we are in esp_poll so there is no
	 * need to do an INT_OFF
	 */
	u_char		e_in_esp_poll;

	/*
	 * various chip and system idiosyncracies
	 */
	u_int		e_options;

	/*
	 * Scratch Buffer, allocated out of iopbmap for commands
	 * The same size as the ESP's fifo.
	 */
	u_char		*e_cmdarea;

	/*
	 * Scratch Buffer DMA cookie
	 */

	ddi_dma_cookie_t	e_dmacookie;
	ddi_dma_handle_t	e_dmahandle;


	/*
	 * Instrumentation
	 */
	struct kstat *e_istats; /* interrupt statistics */
	u_long e_npolling;	/* number of polling commands stored up */
	u_long e_ncmds;		/* number of commands stored here at present */
	u_long e_ndisc;		/* number of disconnected cmds at present */
	u_long e_preempt;	/* number of times a select was preempted */
#ifdef ESPDEBUG
	u_long e_totalcmds;	/* total number of commands */
	u_long e_disconnects;	/* number of disconnects */
	u_long e_nsync;		/* number of synchronous scsi data xfers */
#endif
#ifdef LINKED_CMDS
	u_long e_nlinked;	/* number of linked commands */
#endif

	/*
	 * Hardware pointers
	 */

	/*
	 * Pointer to mapped in ESP registers
	 */

	VOLATILE struct espreg *e_reg;


	/*
	 * Pointer to mapped in DMA Gate Array registers
	 */

	VOLATILE struct dmaga * e_dma;
	u_long			e_lastdma;	/* last dma address */
	u_long			e_lastcount;	/* last dma count */
	short			e_dslot;	/* delta to next slot */
	short			e_last_slot;	/* last active target/lun */
	short			e_cur_slot;	/* current active target/lun */

	struct scsi_cmd *	e_slots[N_SLOTS];

	struct scsi_cmd *	e_readyf[N_SLOTS];
	struct scsi_cmd *	e_readyb[N_SLOTS];

	struct t_slots *	e_tagQ[N_SLOTS];

				/*
				 * if throttle >= 0 then
				 * continue submitting cmds
				 * if throttle == 0 then hold cmds
				 * if throttle < 0 then drain
				 */
	short			e_throttle[N_SLOTS];
	short			e_tcmds[N_SLOTS];

				/*
				 * if a device reset has been performed, a
				 * delay is required before accessing the target
				 * again; reset delays are in secs (assuming
				 * that watchdog runs every 1 sec; watchdog
				 * decrements the reset delay)
				 */
	char			e_reset_delay[NTARGETS];


#ifdef PUT_ON_HOLD
	struct scsi_cmd *	e_on_holdf[N_SLOTS];
	struct scsi_cmd *	e_on_holdb[N_SLOTS];
#endif /* PUT_ON_HOLD */

	struct scsi_cmd *	e_arq_pkt[N_SLOTS];
	struct scsi_extended_sense *e_rq_sense_data[N_SLOTS];
	struct scsi_cmd *	e_save_pkt[N_SLOTS];

	/*
	 * we use a separate thread for calling back into the target driver
	 * this thread unqueues packets from the callback queue
	 */
	struct scsi_cmd *	e_callbackf;
	struct scsi_cmd *	e_callbackb;
	kcondvar_t		e_callback_cv;
	kmutex_t		e_callback_mutex;
	kthread_t *		e_callback_thread;
	void	*		e_lkarg;

	/*
	 * a queue for packets in case the esp mutex is locked
	 */
	kmutex_t		e_startQ_mutex;
	struct scsi_cmd *	e_startf;
	struct scsi_cmd *	e_startb;

#define	NPHASE 16
#ifdef	ESPDEBUG
	/*
	 * SCSI analyzer function data structures.
	 */
	int	e_xfer;				/* size of current transfer */
	short	e_phase_index;			/* next entry in table */
	struct	scsi_phases {			/* SCSI analyzer structure */
		short	e_save_state;
		short	e_save_stat;
		int	e_val1, e_val2;
		int	e_reserved;
	} e_phase[NPHASE];
#endif	/* ESPDEBUG */

};

/*
 * e_req_ack_delay:
 * the values for req/ack delay have been emperically determined; a value
 * of 0x20 for 101 was found to be preferable but this caused "illegal
 * cmd interrupt" when a xfer > 64K was broken up (we were still using
 * the 16 bit counter) in data phase; after restarting the xfer, the esp
 * immediately returned "illegal cmd" because it is not legal to give a
 * cmd while ACK is left asserted; it is not known yet why ACK is left
 * asserted if this delay is 0x20; anyway, emulex now recommends 0x50
 * The sunergy macio chip has more problems than the c2 with the value 0x20.
 */
#define	DEFAULT_REQ_ACK_DELAY_101 0x50	/* delay assert period by 1/2 cycle */
#define	DEFAULT_REQ_ACK_DELAY_236 0x60	/* delay assert period by 1 cycle */

/*
 * define for e_options
 */
#define	ESP_OPT_SBUS_RERUNS	0x0001	/* ESC has rerun problem */
#define	ESP_OPT_FAS		0x0002	/* FAS type */
#define	ESP_OPT_DMA_OUT_TAG	0x0004	/* can dma out tags */
#define	ESP_OPT_MASK_OFF_STAT	0x0008	/* mask off status reserved bit */



#ifdef	ESPDEBUG
/*
 * Log state and phase history of activity
 */
#define	LOG_STATE(esp, arg0, arg1, arg2, arg3) { \
	esp->e_phase[esp->e_phase_index].e_save_state = arg0; \
	esp->e_phase[esp->e_phase_index].e_save_stat = arg1; \
	esp->e_phase[esp->e_phase_index].e_val1 = arg2; \
	esp->e_phase[esp->e_phase_index].e_val2 = arg3; \
	esp->e_phase[esp->e_phase_index].e_reserved = 0xbadfeed; \
	esp->e_phase_index = (++esp->e_phase_index) & (NPHASE-1); \
};
#else	/* ESPDEBUG */
#define	LOG_STATE(esp, arg0, arg1, arg2, arg3) {};
#endif	/* ESPDEBUG */

/*
 * Representations of Driver states (stored in tags e_state && e_laststate).
 */

/*
 * Totally idle. There may or may not disconnected commands still
 * running on targets.
 */

#define	STATE_FREE	0x00

/*
 * Selecting States. These states represent a selection attempt
 * for a target.
 */

#define	STATE_SELECT_NORMAL	0x0100
#define	STATE_SELECT_N_STOP	0x0200
#define	STATE_SELECT_N_SENDMSG	0x0400
#define	STATE_SYNC_ASKING	0x0800
#define	STATE_SELECT_N_TAG	0x1000
#define	STATE_SELECTING		0xFF00	/* Select mask */


/*
 * When the driver is neither idle nor selecting, it is in one of
 * the information transfer phases. These states are not unique
 * bit patterns- they are simple numbers used to mark transitions.
 * They must start at 1 and proceed sequentially upwards and
 * match the indexing of function vectors declared in the function
 * esp_phasemanage().
 */

#define	STATE_ITPHASES		0x00FF	/* Phase mask */

/*
 * These states cover finishing sending a command out (if it wasn't
 * sent as a side-effect of selecting), or the case of starting
 * a command that was linked to the previous command (i.e., no
 * selection phase for this particular command as the target
 * remained connected when the previous command completed).
 */

#define	ACTS_CMD_START		0x01
#define	ACTS_CMD_DONE		0x02

/*
 * These states are the begin and end of sending out a message.
 * The message to be sent is stored in the field e_msgout (see above).
 */

#define	ACTS_MSG_OUT		0x03
#define	ACTS_MSG_OUT_DONE	0x04

/*
 * These states are the beginning, middle, and end of incoming messages.
 *
 */

#define	ACTS_MSG_IN		0x05
#define	ACTS_MSG_IN_MORE	0x06
#define	ACTS_MSG_IN_DONE	0x07


/*
 * This state is reached when the target may be getting
 * ready to clear the bus (disconnect or command complete).
 */

#define	ACTS_CLEARING		0x08


/*
 * These states elide the begin and end of a DATA phase
 */

#define	ACTS_DATA		0x09
#define	ACTS_DATA_DONE		0x0A

/*
 * This state indicates that we were in status phase. We handle status
 * phase by issuing the ESP command 'CMD_COMP_SEQ' which causes the
 * ESP to read the status byte, and then to read a message in (presumably
 * one of COMMAND COMPLETE, LINKED COMMAND COMPLETE or LINKED COMMAND
 * COMPLETE WITH FLAG).
 *
 * This state is what is expected to follow after the issuance of the
 * ESP command 'CMD_COMP_SEQ'.
 */

#define	ACTS_C_CMPLT		0x0B

/*
 * This state is used by the driver to indicate that it
 * is in the middle of processing a reselection attempt.
 */

#define	ACTS_RESEL		0x0C

/*
 * Hiwater mark of vectored states
 */

#define	ACTS_ENDVEC		0x0C

/*
 * This state is used by the driver to indicate that it doesn't know
 * what the next state is, and that it should look at the ESP's status
 * register to find out what SCSI bus phase we are in in order to select
 * the next state to transition to.
 */

#define	ACTS_UNKNOWN		0x1A

/*
 * This state is used by the driver to indicate that a self-inititated
 * Bus reset is in progress.
 */

#define	ACTS_RESET		0x1C


/*
 * This state is used by the driver to indicate to itself that it is
 * in the middle of aborting things.
 */

#define	ACTS_ABORTING		0x1D

/*
 * This state is used by the driver to indicate to itself that it is
 * in the middle of spanning a target driver completion call.
 */

#define	ACTS_SPANNING		0x1E

/*
 * This state is used by the driver to just hold the state of
 * the softc structure while it is either aborting or resetting
 * everything.
 */

#define	ACTS_FROZEN		0x1F

/*
 * These additional states are only used by the scsi bus analyzer.
 */
#define	ACTS_PREEMPTED		0x21
#define	ACTS_PROXY		0x22
#define	ACTS_SYNCHOUT		0x23
#define	ACTS_CMD_LOST		0x24
#define	ACTS_DATAOUT		0x25
#define	ACTS_DATAIN		0x26
#define	ACTS_STATUS		0x27
#define	ACTS_DISCONNECT		0x28
#define	ACTS_NOP		0x29
#define	ACTS_REJECT		0x2A
#define	ACTS_RESTOREDP		0x2B
#define	ACTS_SAVEDP		0x2C
#define	ACTS_BAD_RESEL		0x2D
#define	ACTS_LOG		0x0F
#define	ACTS_SELECT		0x2E	   /* ACTS_FREE too */
#define	ACTS_TAG		0x2F
#define	ACTS_CMD		0x30

#define	ACTS_NEW_STATE		0x40
#define	ACTS_ESP_CMD		0x41

/*
 * Interrupt dispatch actions
 */

#define	ACTION_RETURN		-1	/* return from interrupt */
#define	ACTION_FINSEL		0	/* finish selection */
#define	ACTION_RESEL		1	/* handle reselection */
#define	ACTION_PHASEMANAGE	2	/* manage phases */
#define	ACTION_FINISH		3	/* this command done */
#define	ACTION_FINRST		4	/* finish reset recovery */
#define	ACTION_SEARCH		5	/* search for new command to start */
#define	ACTION_ABORT_CURCMD	6	/* abort current command */
#define	ACTION_ABORT_ALLCMDS	7	/* abort all commands */
#define	ACTION_RESET		8	/* reset bus */
#define	ACTION_SELECT		9	/* handle selection */

/*
 * Proxy command definitions.
 *
 * At certain times, we need to run a proxy command for a target
 * (if only to select a target and send a message).
 *
 * We use the tail end of the cdb that is internal to the scsi_cmd
 * structure to store the proxy code, the proxy data (e.g., the
 * message to send).
 *
 * We also store a boolean result code in this area so that the
 * user of a proxy command knows whether it succeeded.
 */

/*
 * Offsets into the cmd_db[] array for proxy data
 */

#define	ESP_PROXY_TYPE		CDB_GROUP0
#define	ESP_PROXY_RESULT	ESP_PROXY_TYPE+1
#define	ESP_PROXY_DATA		ESP_PROXY_RESULT+1

/*
 * Currently supported proxy types
 */

#define	ESP_PROXY_SNDMSG	1

/*
 * Reset actions
 */

#define	ESP_RESET_ESP		0x1	/* reset ESP chip */
#define	ESP_RESET_DMA		0x2	/* reset DMA gate array */
#define	ESP_RESET_BRESET	0x4	/* reset SCSI bus */
#define	ESP_RESET_IGNORE_BRESET 0x8	/*
					 * ignore SCSI Bus RESET interrupt
					 * while resetting bus.
					 */
#define	ESP_RESET_SCSIBUS	(ESP_RESET_BRESET|ESP_RESET_IGNORE_BRESET)
#define	ESP_RESET_SOFTC		0x10	/* reset SOFTC structure */

#define	ESP_RESET_HW		(ESP_RESET_ESP|ESP_RESET_DMA|ESP_RESET_SCSIBUS)
#define	ESP_RESET_ALL		(ESP_RESET_HW|ESP_RESET_SOFTC)

#define	ESP_RESET_MSG		0x20

/*
 * Debugging macros and defines
 */

#ifdef	ESPDEBUG

#define	INFORMATIVE	(espdebug)
#define	DEBUGGING	(espdebug > 1)

#define	EPRINTF(str)		if (espdebug > 1) eprintf(esp, str)
#define	EPRINTF1(str, a)	if (espdebug > 1) eprintf(esp, str, a)
#define	EPRINTF2(str, a, b)	if (espdebug > 1) eprintf(esp, str, a, b)
#define	EPRINTF3(str, a, b, c)	if (espdebug > 1) eprintf(esp, str, a, b, c)
#define	EPRINTF4(str, a, b, c, d)	\
	if (espdebug > 1) eprintf(esp, str, a, b, c, d)
#define	EPRINTF5(str, a, b, c, d, e)	\
	if (espdebug > 1) eprintf(esp, str, a, b, c, d, e)

#define	IPRINTF(str)		if (espdebug) eprintf(esp, str)
#define	IPRINTF1(str, a)	if (espdebug) eprintf(esp, str, a)
#define	IPRINTF2(str, a, b)	if (espdebug) eprintf(esp, str, a, b)
#define	IPRINTF3(str, a, b, c)	if (espdebug) eprintf(esp, str, a, b, c)
#define	IPRINTF4(str, a, b, c, d)	\
	if (espdebug) eprintf(esp, str, a, b, c, d)
#define	IPRINTF5(str, a, b, c, d, e)	\
	if (espdebug) eprintf(esp, str, a, b, c, d, e)

#else	/* ESPDEBUG */

#define	EPRINTF(str)
#define	EPRINTF1(str, a)
#define	EPRINTF2(str, a, b)
#define	EPRINTF3(str, a, b, c)
#define	EPRINTF4(str, a, b, c, d)
#define	EPRINTF5(str, a, b, c, d, e)
#define	IPRINTF(str)
#define	IPRINTF1(str, a)
#define	IPRINTF2(str, a, b)
#define	IPRINTF3(str, a, b, c)
#define	IPRINTF4(str, a, b, c, d)
#define	IPRINTF5(str, a, b, c, d, e)

#endif	/* ESPDEBUG */

/*
 * Shorthand macros and defines
 */

/*
 * Short hand defines
 */

#define	SAME_CMD	0
#define	INT_CMD		1
#define	NEW_CMD		2


#define	CLEAR_THROTTLE	512
#define	PAD_LIMIT	1025

#define	NODISC(tgt)		(esp->e_nodisc & (1<<(tgt)))
#define	NOTAG(tgt)		(esp->e_notag & (1<<(tgt)))
#define	TAGGED(tgt)		((esp->e_notag & (1<<(tgt))) == 0)
#define	SYNC_KNOWN(tgt)		(esp->e_sync_known & (1<<(tgt)))
#define	CURRENT_CMD(esp)	((esp)->e_slots[(esp)->e_cur_slot])

#define	SLOT(sp)		((short) (Tgt((sp)) * NLUNS_PER_TARGET|\
				    (Lun((sp)))))
#define	NEXTSLOT(slot, d)	((slot)+(d)) & ((N_SLOTS)-1)
#define	FIFO_CNT(ep)		((ep)->esp_fifo_flag & 0x1f)
#define	MY_ID(esp)		((esp)->e_espconf & ESP_CONF_BUSID)
#define	INTPENDING(esp)		((esp)->e_dma->dmaga_csr&DMAGA_INT_MASK)
#define	INTS_OFF(esp)		((esp)->e_dma->dmaga_csr &= ~DMAGA_INTEN);
#define	INTS_ON(esp)		((esp)->e_dma->dmaga_csr |= DMAGA_INTEN);

#define	Tgt(sp) ((sp)->cmd_pkt.pkt_address.a_target)
#define	Lun(sp) ((sp)->cmd_pkt.pkt_address.a_lun)

#define	New_state(esp, state)\
	(esp)->e_laststate = (esp)->e_state, (esp)->e_state = (state)

#define	Esp_cmd(esp, cmd)\
	(esp)->e_reg->esp_cmd = (cmd), (esp)->e_last_cmd = (cmd)

#define	ESP_PREEMPT(esp)	\
	New_state((esp), STATE_FREE), (esp)->e_last_slot = (esp)->e_cur_slot, \
	(esp)->e_cur_slot = UNDEFINED,	(esp)->e_preempt++

#define	CNUM		(ddi_get_instance(esp->e_tran.tran_dev))
#define	TRUE		1
#define	FALSE		0
#define	UNDEFINED	-1
#define	INVALID_MSG	0x7f


/*
 * Some manifest miscellaneous constants
 */

#define	MEG		(1000 * 1000)
#define	FIVE_MEG	(5 * MEG)
#define	TEN_MEG		(10 * MEG)
#define	TWENTY_MEG	(20 * MEG)
#define	TWENTYFIVE_MEG	(25 * MEG)
#define	FORTY_MEG	(40 * MEG)
#define	ESP_FREQ_SLOP	(25000)



/*
 * tags can be tentatively allocated (reserved) in esp_start() or alloc'ed
 * esp_startcmd(), if reservation was lost (highly unlikely)
 */
#define	RESERVE_TAG	0
#define	ALLOC_TAG	1


#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_SCSI_ADAPTERS_ESPVAR_H */
