/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)dbri_subr.c	1.20	92/10/13 SMI"

/*
 * Sun DBRI subroutines
 */

#include <sys/types.h>
#include <sys/machtypes.h>
#include <sys/ioccom.h>
#include <sys/systm.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/sysmacros.h>	/* for MIN */

#include <sys/audioio.h>
#include <sys/audiovar.h>
#include <sys/isdnio.h>
#include <sys/dbriio.h>
#include <sys/dbrireg.h>
#include <sys/dbrivar.h>
#include <sys/audiodebug.h>


/*
 * Local function prototypes
 */
static uint_t dbri_setup_chnl(aud_stream_t *, dbri_conn_req_t *, int *);
static void dbri_setup_sdp(dbri_unit_t *, uint_t, dbri_conn_req_t *, int);
static void dbri_setup_ntte(aud_stream_t *, dbri_chnl_t, serial_status_t *);
static int dbri_find_oldnext(aud_stream_t *, uint_t, int, uint_t, uint_t,
    uint_t *, uint_t *, uint_t *);
static void dbri_remove_dts(aud_stream_t *, uint_t);
static uint_t dbri_getpipe(dbri_unit_t *, dbri_chnl_t, dbri_mode_t);
static uint_t dbri_findshortpipe(aud_stream_t *, dbri_chnl_t, dbri_chnl_t);
static int dbri_check_req(aud_stream_t *, isdn_conn_req_t *, dbri_conn_req_t *,
    int *);
static int dbri_tsd_overlap(uint_t, uint_t, uint_t, uint_t);
static void dbri_keep_alive(caddr_t);
static void audio_ser_to_ser_config(aud_stream_t *, dbri_unit_t *);
static int dbri_disconnect(dbri_unit_t *, aud_stream_t *, uint_t);


/*
 * Reset the DBRI and MMCODEC chips to a known safe state.  Chip needs to
 * be in a fully reset state. This is currently called at attach time and
 * unload time. When called from attach the streams have just been setup
 * but nothing is connected. At UNLOAD time the chip could really be in
 * any state.
 */
void
dbri_initchip(dbri_unit_t *unitp)
{
	dbri_reg_t *regsp = unitp->regsp;
	dbri_intq_t *qp, *nqp;
	pipe_tab_t *pipep;
	dbri_chip_cmd_t	cmd;
	int i;

	ASSERT_UNITLOCKED(unitp);

	regsp->n.sts = DBRI_STS_R;		/* reset DBRI chip */
	unitp->initialized = B_FALSE;

	/*
	 * Kill off all timers
	 */
	unitp->keep_alive_running = B_FALSE;
	if (unitp->keepalive_id) {
		untimeout(unitp->keepalive_id);
		unitp->keepalive_id = 0;
	}

	pipep = &unitp->ptab[DBRI_PIPE_TE_D_IN];
	if (ISPIPEINUSE(pipep)) {
		if (unitp->tetimer_id) {
			untimeout(unitp->tetimer_id);
			unitp->tetimer_id = 0;
		}
	}

	pipep = &unitp->ptab[DBRI_PIPE_NT_D_IN];
	if (ISPIPEINUSE(pipep)) {
		if (unitp->nttimer_id) {
			untimeout(unitp->nttimer_id);
			unitp->nttimer_id = 0;
		}
	}

	/*
	 * Clear out structures.  This also intializes the command
	 * queue to all DBRI WAIT's since the WAIT opcode is 0
	 */
	bzero((caddr_t)unitp->intq.intq_bp,
	    DBRI_NUM_INTQS * sizeof (dbri_intq_t));
	bzero((caddr_t)unitp->cmdqp, sizeof (dbri_cmdq_t));

	/*
	 * Circularly chain the interrupt queues and set status pointers
	 */
	qp = unitp->intq.intq_bp;
	for (i = 0; i < (DBRI_NUM_INTQS - 1); ++i, qp++) {
		nqp = qp + 1;	/* can't do this calc in DBRI_ADDR */
		qp->nextq = DBRI_IOPBIOADDR(unitp, nqp);
	}

	/* last points back to first */
	qp->nextq = DBRI_IOPBIOADDR(unitp, unitp->intq.intq_bp);

	unitp->intq.curqp = unitp->intq.intq_bp;
	unitp->intq.off = 0;

	/*
	 * Now set status pointers for the command queue
	 */
	unitp->cmdqp->cmdhp = 0;
	unitp->init_cmdq = B_FALSE;

	bzero((caddr_t) &unitp->ser_sts, sizeof (serial_status_t));
	bzero((caddr_t) unitp->ptab, sizeof (unitp->ptab));
	for (i = 0; i < 10; i++) {			/* loop up to 2.5ms */
		drv_usecwait(250);			/* don't bog down bus */
		if (!(regsp->n.sts & DBRI_STS_R)) 	/* brk on reset done */
			break;
	}
	if (regsp->n.sts & DBRI_STS_R) {
		cmn_err(CE_WARN, "dbri: unable to reset chip");
		return;
	}

	mmcodec_reset(unitp);

	unitp->initialized = B_TRUE;

	cmd.opcode = DBRI_CMD_IIQ;
	cmd.arg[0] = (uint_t)DBRI_IOPBIOADDR(unitp, unitp->intq.curqp);
	dbri_command(unitp, cmd); /* Enable interrupts */

#if 0
	regsp->n.sts |= (DBRI_STS_G | DBRI_STS_E);
#endif

	return;
} /* dbri_initchip */


/*
 * dbri_con_stream - the top level routine that is called to connect up a
 * system level stream. This involves determining what individual DBRI
 * h/w streams must be setup and invoking the routines to actually
 * configure the h/w and then pointing them to the software streams.
 * Called from both dbri_ioctl and dbri_open. Note that the open call
 * must form it's own conp struct.
 *
 * NOTE: There is no need to add support for fixed data pipes.
 */
int
dbri_con_stream(aud_stream_t *as, isdn_conn_req_t *conp, int *error)
{
	uint_t pipe;
	uint_t opipe;
	aud_stream_t *oas;
	pipe_tab_t *pipep;
	dbri_conn_req_t dcon;
	dbri_unit_t *unitp;
	aud_stream_t *input_as, *output_as;

	*error = 0;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	if (unitp == NULL) {
		*error = ENODEV;
		return (DBRI_BADCONN);
	}

	ASSERT_UNITLOCKED(unitp);
	ATRACE(dbri_con_stream, '  as', as);

	/*
	 * Check the port values to insure that they are sane
	 */
	if ((conp->txport >= ISDN_LAST_PORT) ||
	    (conp->txport < ISDN_PORT_NONE) ||
	    (conp->rxport >= ISDN_LAST_PORT) ||
	    (conp->rxport < ISDN_PORT_NONE)) {
		*error = ENODEV;
		return (DBRI_BADCONN);
	}

	/*
	 * Setup DBRI h/w specific connection request from generic ISDN
	 * connection request.
	 */
	dcon.txchan = Dbri_porttab[conp->txport].txchan;
	dcon.rxchan = Dbri_porttab[conp->rxport].rxchan;

	/*
	 * Assign mode
	 *
	 * NB: this doesn't deal with fixed pipes
	 */
	if ((conp->txport != ISDN_HOST) && (conp->rxport != ISDN_HOST)) {
		dcon.mode = DBRI_MODE_SER;
	} else if (conp->mode == ISDN_MODE_TRANSPARENT) {
		dcon.mode = DBRI_MODE_XPRNT;
	} else {
		/* Grab mode of channel not connected to host from table */
		if (dcon.txchan == DBRI_HOST_CHNL)
			dcon.mode = Dbri_chantab[dcon.rxchan].mode;
		else
			dcon.mode = Dbri_chantab[dcon.txchan].mode;
	}

	if (ISDATASTREAM(as)) {
		/* Get appropriate input or output stream for data streams */
		as = (dcon.txchan == DBRI_HOST_CHNL) ? as->input_as
		    : as->output_as;
	}

	/*
	 * Check sanity of connection request
	 */
	if (dbri_check_req(as, conp, &dcon, error) == DBRI_BADCONN) {
		ATRACE(dbri_con_stream, '!chk', as);
		return (DBRI_BADCONN);
	}

	/*
	 * If it's an audio connection, setup CHI first
	 */
	if (ISAUDIOCONNECTION(dcon.txchan) || ISAUDIOCONNECTION(dcon.rxchan)) {
		/*
		 * For a serial-serial connection on the control stream
		 * we nned to mark the audio streams as such so that DBRI
		 * can be the master when we get an FXDT interrupt.
		 */
		if (ISCONTROLSTREAM(as)) {
			unitp->ser_sts.chi_flags |= CHI_FLAG_SER_STS;
			audio_ser_to_ser_config(as, unitp);

			/*
			 * XXX - could be a race if connection succeeds
			 * after this times out.
			 */
			if (unitp->ser_sts.chi_state |= CHI_IN_DATA_MODE) {
				unitp->ser_sts.chi_flags &= ~CHI_FLAG_SER_STS;
				return (DBRI_BADCONN);
			}
		} else {
			unitp->ser_sts.chi_flags &= ~CHI_FLAG_SER_STS;
			if (audio_con_stream(unitp, as, error) == DBRI_BADCONN)
				return (DBRI_BADCONN);
		}
	}

	/*
	 * Connect the DBRI serial side of pipe
	 */
	if ((pipe = dbri_setup_chnl(as, &dcon, error)) == DBRI_BAD_PIPE) {
		if (ISCONTROLSTREAM(as) &&
		    (ISAUDIOCONNECTION(dcon.txchan) ||
		    ISAUDIOCONNECTION(dcon.rxchan))) {
			unitp->ser_sts.chi_flags &= ~CHI_FLAG_SER_STS;
			audio_ser_to_ser_config(as, unitp);
		}
		ATRACE(dbri_con_stream, '!set', as);
		return (DBRI_BADCONN);
	}

	pipep = &unitp->ptab[pipe];
	ATRACE(dbri_con_stream, 'pipe', pipe);
	AsToDs(as)->pipe = pipe; /* save pipe index */

	pipep->as = as;		/* point back to as structure */
	pipep->txchan = dcon.txchan;
	pipep->rxchan = dcon.rxchan;
	as->mode = (dcon.mode == DBRI_MODE_XPRNT) ? AUDMODE_AUDIO
	    : AUDMODE_HDLC;

	/* for two way stream need to connect another pipe in other dir */
	if (conp->dir == ISDN_TWOWAY_STREAM) {
		/*
		 * swap dir of channels requested and adjust mode for
		 * TE-D out
		 */
		dcon.rxchan = Dbri_porttab[conp->txport].rxchan;
		dcon.txchan = Dbri_porttab[conp->rxport].txchan;

		/*
		 * D-channel only case where modes are different in each
		 * dir
		 */
		if (dcon.txchan == DBRI_TE_D_OUT)
			dcon.mode = Dbri_chantab[dcon.txchan].mode;

		opipe = pipe;	/* save old pipe and "as" for error case */
		oas = as;
		if (dcon.mode != DBRI_MODE_SER) {
			as = (dcon.txchan == DBRI_HOST_CHNL) ? as->input_as
			    : as->output_as;
		}

		pipe = dbri_setup_chnl(as, &dcon, error);
		if (pipe == DBRI_BAD_PIPE) {
			ATRACE(dbri_setup_chnl, 'badp', as);
			dbri_remove_dts(oas, opipe); /* xcon 1st pipe */
			pipep = &unitp->ptab[opipe];
			AsToDs(oas)->pipe = DBRI_BAD_PIPE;
			pipep->as = (aud_stream_t *)NULL;
			pipep->txchan = DBRI_NO_CHNL;
			pipep->rxchan = DBRI_NO_CHNL;
			oas->mode = AUDMODE_NONE;
			if (ISCONTROLSTREAM(as) &&
			    (ISAUDIOCONNECTION(dcon.txchan) ||
			    ISAUDIOCONNECTION(dcon.rxchan))) {
				unitp->ser_sts.chi_flags &= ~CHI_FLAG_SER_STS;
				audio_ser_to_ser_config(as, unitp);
			}
			return (DBRI_BADCONN);
		}
		pipep = &unitp->ptab[pipe];
		AsToDs(as)->pipe = pipe; /* save pipe index */
		pipep->as = as;	/* point back to as structure */
		pipep->txchan = dcon.txchan;
		pipep->rxchan = dcon.rxchan;
		as->mode = (dcon.mode == DBRI_MODE_XPRNT) ? AUDMODE_AUDIO
		    : AUDMODE_HDLC;
	}

	/*
	 * Mark ports that serial-serial connections use as busy.
	 */
	if (dcon.mode == DBRI_MODE_SER) {
		/*
		 * Ports in the first direction
		 */
		output_as = &unitp->ioc[dcon.txchan].as;
		input_as = &unitp->ioc[dcon.rxchan].as;

		output_as->output_as->info.open = B_TRUE;
		input_as->input_as->info.open = B_TRUE;

		/*
		 * If bidirectional, do the other direction
		 */
		if (conp->dir == ISDN_TWOWAY_STREAM) {
			output_as = &unitp->ioc[dcon.rxchan].as;
			input_as = &unitp->ioc[dcon.txchan].as;

			output_as->output_as->info.open = B_TRUE;
			input_as->input_as->info.open = B_TRUE;
		}
	}

	return (DBRI_GOODCONN);
} /* dbri_con_stream */


/*
 * dbri_xcon_stream - disconnect a stream from the hardware.  For a
 * serial to serial connection 2 way stream all the disconnect work is
 * done in this routine. For a data stream 2 way connection, this routine
 * is called twice by the close routine.
 */
int
dbri_xcon_stream(aud_stream_t *as, isdn_conn_req_t *conp)
{
	dbri_unit_t *unitp;
	uint_t pipe;
	pipe_tab_t *pipep;
	dbri_chnl_t txchan, rxchan;
	int result;
	aud_stream_t *input_as, *output_as;

	if (ISDATASTREAM(as)) {
		/* data stream so get information from as struct */
		if (!ISHWCONNECTED(as))
			return (DBRI_BADCONN);

		/*
		 * For a data stream only a single direction stream is
		 * dismantled at a time as called by the close routine.
		 */
		unitp = (dbri_unit_t *)as->distate->ddstate;

		/*
		 * If this is a D channel and the pipe doesn't point to
		 * itself, there are other pipes connected. Therefore,
		 * disconnect those pipes too.
		 */
		pipe = AsToDs(as)->pipe;
		ATRACE(dbri_xcon_stream, 'data', pipe);
		pipep = &unitp->ptab[pipe];

		if (ISTEDCHANNEL(as) || ISNTDCHANNEL(as)) {
			int inpipe;
			uint_t opipe;
			aud_stream_t *oas;

			/*
			 * Disconnect all channels hooked to the
			 * particular D-channel and then send a
			 * signal upstream with M_ERROR set.
			 */
			inpipe = (pipep->dts.r.vi == DBRI_DTS_VI)
			    ? B_TRUE : B_FALSE;

			while ((inpipe && (pipep->dts.r.oldin != pipe)) ||
			    (!inpipe && (pipep->dts.r.oldout != pipe))) {
				if (inpipe)
					opipe = pipep->dts.r.oldin;
				else
					opipe = pipep->dts.r.oldout;

				oas = unitp->ptab[opipe].as;
				if (dbri_disconnect(unitp, oas, opipe) ==
				    DBRI_BADCONN) {
					return (DBRI_BADCONN);
				}

				/*
				 * Now disable any further reading or writing
				 * to the stream. Check if we want to also
				 * send a M_HANGUP message upstream.
				 */
				dbri_error_msg(oas, M_ERROR);
			}
		}
		result = dbri_disconnect(unitp, as, pipe);

		return (result);
	}

	/*
	 * It's a control stream; must use connection request
	 */
	unitp = (dbri_unit_t *)as->distate->ddstate;
	if (unitp == NULL)
		return (DBRI_BADCONN);

	txchan = Dbri_porttab[conp->txport].txchan;
	rxchan = Dbri_porttab[conp->rxport].rxchan;

	/*
	 * XXX - want findshortpipe to deal with data streams also.  This is
	 * the loophole so if process dies then a control stream would be
	 * able to remove the channel (This means long pipes).  Also need
	 * to set pids.
	 */
	pipe = dbri_findshortpipe(as, rxchan, txchan);
	if (pipe == DBRI_BAD_PIPE)
		return (DBRI_BADCONN);

	/*
	 * Disconnect pipes
	 */
	if (dbri_disconnect(unitp, as, pipe) == DBRI_BADCONN)
		return (DBRI_BADCONN);
	if (conp->dir == ISDN_TWOWAY_STREAM) {
		rxchan = Dbri_porttab[conp->txport].rxchan;
		txchan = Dbri_porttab[conp->rxport].txchan;
		pipe = dbri_findshortpipe(as, rxchan, txchan);
		if (pipe == DBRI_BAD_PIPE)
			return (DBRI_BADCONN);

		if (dbri_disconnect(unitp, as, pipe) == DBRI_BADCONN)
			return (DBRI_BADCONN);
	}

	/*
	 * Mark ports that serial-serial connections use as not busy
	 */
	output_as = &unitp->ioc[txchan].as;
	input_as = &unitp->ioc[rxchan].as;

	output_as->output_as->info.open = B_FALSE;
	input_as->input_as->info.open = B_FALSE;

	if (conp->dir == ISDN_TWOWAY_STREAM) {
		output_as = &unitp->ioc[rxchan].as;
		input_as = &unitp->ioc[txchan].as;

		output_as->output_as->info.open = B_FALSE;
		input_as->input_as->info.open = B_FALSE;
	}

	/*
	 * If the connection used audio, then restore CHI to having
	 * the CODEC as the master.
	 */
	if (ISAUDIOCONNECTION(txchan) || (ISAUDIOCONNECTION(rxchan))) {
		unitp->ser_sts.chi_flags &= ~CHI_FLAG_SER_STS;
		audio_ser_to_ser_config(as, unitp);
		output_as = &unitp->ioc[DBRI_AUDIO_OUT].as;
		audio_sendsig(output_as->control_as);
		cv_signal(&output_as->control_as->cv); /* wakeup audio_open */
	}

	return (DBRI_GOODCONN);
} /* dbri_xcon_stream */


/*
 * audio_ser_to_ser_config
 */
static void
audio_ser_to_ser_config(aud_stream_t *as, dbri_unit_t *unitp)
{
	int i;

	mmcodec_set_audio_config(unitp, as, 8000, 1, 8, AUDIO_ENCODING_ULAW);

	/*
	 * XXX - Under 4.x this munged interrupt levels...
	 * this may not work right now.  It'll have to release and
	 * regain the mutex which will introduce races because of
	 * how the driver is structured now.
	 */
	for (i = 0; i < 5000; ++i) {
		drv_usecwait(100);
		if (unitp->ser_sts.chi_state == CHI_IN_DATA_MODE)
			break;
	}
} /* audio_ser_to_ser_config */


/*
 * dbri_disconnect
 */
static int
dbri_disconnect(dbri_unit_t *unitp, aud_stream_t *as, uint_t pipe)
{
	pipe_tab_t *pipep;
	serial_status_t *serialp;

	ASSERT_UNITLOCKED(unitp);

	pipep = &unitp->ptab[pipe];

	/*
	 * Stop data flow and clear out SDP command
	 */
	dbri_stop(as);
	pipep->sdp = 0;		/* clear in-memory copy of sdp command */

	/*
	 * if this is a base pipe disable the serial interface
	 */
	serialp = &unitp->ser_sts;
	switch (pipe) {
		case DBRI_PIPE_TE_D_IN:
			/* check if D_OUT in use ... if so break */
			pipep = &unitp->ptab[DBRI_PIPE_TE_D_OUT];
			if (pipep->sdp != 0)
				break;

			/*FALLTHROUGH*/
		case DBRI_PIPE_TE_D_OUT:
			/* check if D_IN in use ... if so break */
			pipep = &unitp->ptab[DBRI_PIPE_TE_D_IN];
			if (pipep->sdp != 0)
				break;

			dbri_te_unplug(unitp);
			drv_usecwait(250); /* XXX - delay for nice exit */

			if (unitp->initialized)	/* Disable interface */
				dbri_disable_te(unitp);

			break;

		case DBRI_PIPE_NT_D_IN:
			/* check if D_OUT in use ... if so break */
			pipep = &unitp->ptab[DBRI_PIPE_NT_D_OUT];
			if (pipep->sdp != 0)
				break;

			/*FALLTHROUGH*/
		case DBRI_PIPE_NT_D_OUT:
			/* check if D_IN in use ... if so break */
			pipep = &unitp->ptab[DBRI_PIPE_NT_D_IN];
			if (pipep->sdp != 0)
				break;

			/*
			 * Disable NT serial interface
			 */
			dbri_hold_g1(unitp);

			if (unitp->initialized) { /* disable interface */
				dbri_disable_nt(unitp);
				/*
				 * XXX - should relay control be in
				 * dbri_disable_nt?
				 */
				unitp->regsp->n.sts |= DBRI_STS_F;
			}
			serialp->nt_cmd = 0; 			/* clr cmd */
			serialp->nt_sbri.tss = DBRI_NTINFO0_G1;

			/*
			 * If NT D-channels not in use then kill alive
			 * timer and switch in relays.
			 */
			unitp->keep_alive_running = B_FALSE;
			if (unitp->keepalive_id) {
				untimeout(unitp->keepalive_id);
				unitp->keepalive_id = 0;
			}
			break;

		default:
			break;
	} /* switch on pipe */

	/*
	 * Remove the dts timeslot definitions
	 */
	if (pipep->monflag) {
		/*
		 * Clear flag so that when monitor pipe is removed the
		 * monitor pipe can remove this pipe too.
		 */
		pipep->monflag = B_FALSE;
	} else {
		/*
		 * Disconnect DBRI serial side of pipe
		 */
		dbri_remove_dts(as, pipe);
	}

	if (ISAUDIOCONNECTION(pipep->txchan) ||
	    ISAUDIOCONNECTION(pipep->rxchan)) {
		audio_xcon_stream(unitp, as);
	}

	pipep->txchan = DBRI_NO_CHNL;	/* clear out pipe indicators */
	pipep->rxchan = DBRI_NO_CHNL;
	pipep->as = (aud_stream_t *) NULL;
	pipep->pid = DBRI_NO_TAG;
	AsToDs(as)->pipe = DBRI_BAD_PIPE;
	as->mode = AUDMODE_NONE;

	return (DBRI_GOODCONN);
} /* dbri_disconnect */


/*
 * dbri_setup_chnl - calls the routines to get a new pipe, and then setup
 * the in memory copy of the sdp, dts, and te/nt commands.  Then issues
 * the sdp, dts, and te/nt commands when needed.
 */
static uint_t
dbri_setup_chnl(aud_stream_t *as, dbri_conn_req_t *dcon, int *error)
{
	uint_t npipe;
	pipe_tab_t *pipep;
	serial_status_t *serialp;
	dbri_chip_cmd_t cmd;
	dbri_chnl_t channel;
	dbri_unit_t *unitp;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);

	*error = 0;

	/*
	 * Grab any non-host channel
	 */
	channel = (dcon->txchan != DBRI_HOST_CHNL) ? dcon->txchan
	    : dcon->rxchan;

	/*
	 * Get a new pipe
	 */
	npipe = dbri_getpipe(unitp, channel, dcon->mode);
	if (npipe == DBRI_BAD_PIPE) {
		*error = EPIPE;
		return (DBRI_BAD_PIPE);
	}

	pipep = &unitp->ptab[npipe];
	serialp = &unitp->ser_sts;
	dbri_setup_sdp(unitp, npipe, dcon, Dbri_chantab[channel].dir);

	/*
	 * If this is a receive pipe then allow first SDP to point to
	 * posted receive descriptor chain instead of pointing to NULL.
	 */
	if ((Dbri_chantab[channel].dir == DBRI_IN) &&
	    (dcon->mode != DBRI_MODE_SER)) {
		AsToDs(as)->pipe = npipe;

		/* Force EOL precondition so that initial SDP is issued */
		AsToDs(as)->reol = B_TRUE;

		audio_process_input(as);
	} else {
		cmd.opcode = pipep->sdp;
		cmd.arg[0] = 0;		/* NULL address */
		dbri_command(unitp, cmd);

		cmd.opcode = DBRI_CMD_PAUSE;
		dbri_command(unitp, cmd);
	}

	/*
	 * Attach pipe and setup dts
	 */
	if (dbri_setup_dts(as, npipe, channel) == DBRI_BADCONN) {
		pipep->dts.word32 = 0; /* clear pipe in use */
		pipep->in_tsd.word32 = 0;
		pipep->out_tsd.word32 = 0;
		pipep->sdp = 0;
		*error = EPIPE;
		return (DBRI_BAD_PIPE);
	}

	/*
	 * For serial-to-serial connections, setup the other tsd of the
	 * dts command
	 */
	if (dcon->mode == DBRI_MODE_SER) {
		channel = dcon->rxchan; /* get rx channel this time */
		if (dbri_setup_dts(as, npipe, channel) == DBRI_BADCONN) {
			pipep->dts.word32 = 0; /* clear pipe in use */
			pipep->in_tsd.word32 = 0;
			pipep->out_tsd.word32 = 0;
			pipep->sdp = 0;
			*error = EPIPE;
			return (DBRI_BAD_PIPE);
		}
	}

	cmd.opcode = pipep->dts.word32;	/* DTS command */
	cmd.arg[0] = pipep->in_tsd.word32;
	cmd.arg[1] = pipep->out_tsd.word32;
	dbri_command(unitp, cmd);

	/*
	 * Setup serial interface if necessary and issue commands
	 */
	dbri_setup_ntte(as, channel, serialp);

	return (npipe);
} /* dbri_setup_chnl */


/*
 * dbri_setup_sdp - sets up the in memory copy of the sdp and te/nt
 * commands
 */
static void
dbri_setup_sdp(dbri_unit_t *unitp, uint_t pipe, dbri_conn_req_t *dcon, int dir)
{
	pipe_tab_t *pipep;

	ASSERT_UNITLOCKED(unitp);

	pipep = &unitp->ptab[pipe];

	/*
	 * Setup the sdp command.
	 *
	 * XXX5 - Don't enable UNDR interrupt reporting
	 */
	pipep->sdp = DBRI_CMD_SDP | DBRI_SDP_EOL | (uint_t)dcon->mode |
	    DBRI_SDP_PTR | DBRI_SDP_CLR | pipe;

	/*
	 * Detect collisions on TE D-channel
	 */
	if (dcon->mode == DBRI_MODE_HDLC_D)
		pipep->sdp |= DBRI_SDP_COLL;

	/*
	 * CHI and B-channels in transparent mode have MSB bit-ordering
	 */
	if (ISAUDIOCONNECTION(dcon->txchan) ||
	    ISAUDIOCONNECTION(dcon->rxchan) ||
	    dcon->mode == DBRI_MODE_XPRNT) {
		pipep->sdp |= DBRI_SDP_B;
	}

	if ((dir == DBRI_OUT) && (dcon->mode != DBRI_MODE_SER))
		pipep->sdp |= DBRI_SDP_D; /* set transmit direction */

	return;
} /* dbri_setup_sdp */


/*
 * dbri_setup_ntte - setup serial interface but *DO NOT* issue activate
 * command.  Also start timeout timers.
 */
static void
dbri_setup_ntte(aud_stream_t *as, dbri_chnl_t channel, serial_status_t *serialp)
{
	dbri_chip_cmd_t cmd;
	pipe_tab_t *pipep1, *pipep2;
	dbri_unit_t *unitp;
	dbri_stream_t *tds;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);

	if ((channel == DBRI_TE_D_IN) || (channel == DBRI_TE_D_OUT)) {
		tds = &unitp->ioc[DBRI_TE_D_OUT];

		/* make sure both pipes setup before enabling interface */
		pipep1 = &unitp->ptab[DBRI_PIPE_TE_D_OUT];
		pipep2 = &unitp->ptab[DBRI_PIPE_TE_D_IN];

		if ((pipep1->dts.r.id != DBRI_DTS_ID) ||
		    (pipep2->dts.r.id != DBRI_DTS_ID))
			return;

		dbri_disable_te(unitp);
		unitp->ser_sts.te_sbri.tss = DBRI_TEINFO0_F1;
		tds->i_info.activation = ISDN_DEACTIVATED;

		/*
		 * Because of the DBRI implementation, it is proper and
		 * required to send MPH-INFORMATION.ind(connected) here.
		 */
		dbri_primitive_mph_ii_c(as);

		/*
		 * Enable TE interface.  This is only done once initially
		 * and then is not touched again until close is called.
		 * This enables F3 as well as allows NT to activate the
		 * interface.
		 *
		 * Note: The exception is on expiry of T3. In that case,
		 * DBRI_STS_T may be toggled to force DBRI TE into F3,
		 * depending on the state of the activation state
		 * machine.
		 */
		dbri_enable_te(unitp);

		/*
		 * Setup TE command
		 */
		serialp->te_cmd = (DBRI_CMD_TE | DBRI_NTE_IRM_STATUS |
		    DBRI_NTE_IRM_SBRI | DBRI_NTE_ABV);

		if (tds->i_var.maint == ISDN_PARAM_MAINT_OFF)
			serialp->te_cmd &= ~DBRI_TE_QE;
		else
			serialp->te_cmd |= DBRI_TE_QE;

		cmd.opcode = serialp->te_cmd;
		dbri_command(unitp, cmd);

	} else if ((channel == DBRI_NT_D_IN) || (channel == DBRI_NT_D_OUT)) {
		tds = &unitp->ioc[DBRI_NT_D_OUT];

		/*
		 * check if interface already enabled
		 */

		/*
		 * Ensure both pipes setup before enabling interface
		 */
		pipep1 = &unitp->ptab[DBRI_PIPE_NT_D_OUT];
		pipep2 = &unitp->ptab[DBRI_PIPE_NT_D_IN];

		if ((pipep1->dts.r.id != DBRI_DTS_ID) ||
		    (pipep2->dts.r.id != DBRI_DTS_ID))
			return;

		unitp->ser_sts.nt_sbri.tss = DBRI_NTINFO0_G1;
		tds->i_info.activation = ISDN_DEACTIVATED;

		/* NT interface on but not active */
		dbri_enable_nt(unitp);

		if (!unitp->keep_alive_running) {
			unitp->keepalive_id = timeout(dbri_keep_alive,
			    (caddr_t)unitp, TICKS(Keepalive_timer));
		}
		unitp->keep_alive_running = B_TRUE;
		unitp->regsp->n.sts &= ~(DBRI_STS_F|DBRI_STS_X);

		/*
		 * setup NT command
		 */
		serialp->nt_cmd = DBRI_CMD_NT | DBRI_NTE_IRM_STATUS |
		    DBRI_NTE_IRM_SBRI | DBRI_NTE_ISNT | DBRI_NTE_ABV;

		if (tds->i_var.maint == ISDN_PARAM_MAINT_OFF)
			serialp->nt_cmd &= ~DBRI_NT_MFE;
		else
			serialp->nt_cmd |= DBRI_NT_MFE;

		cmd.opcode = serialp->nt_cmd;
		dbri_command(unitp, cmd);
	}

	return;
} /* dbri_setup_ntte */


/*
 * dbri_setup_dts - Find place to attach pipe in chain to setup DTS
 * command .  words. Also patch up oldpipe and nextpipe in memory copies
 * to reflect the fact that the new pipe was inserted.
 */
int
dbri_setup_dts(aud_stream_t *as, uint_t pipe, dbri_chnl_t channel)
{
	uint_t offset;
	uint_t length;
	int dir;
	uint_t oldpipe;
	uint_t nextpipe;
	uint_t bpipe;
	uint_t monpipe = 0;
	pipe_tab_t *monpipep;
	pipe_tab_t *nextpipep;
	pipe_tab_t *oldpipep;
	pipe_tab_t *bpipep;
	uint_t mode = DBRI_DTS_SINGLE;	/* bias to single mode */
	dbri_unit_t *unitp;
	pipe_tab_t *pipep;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);

	pipep = &unitp->ptab[pipe];
	offset = Dbri_chantab[channel].cycle;
	length = Dbri_chantab[channel].length;
	dir = Dbri_chantab[channel].dir;
	bpipe = Dbri_chantab[channel].bpipe; /* base pipe */
	bpipep = &unitp->ptab[bpipe]; /* base pipe pointer */

	/*
	 * These fields are not found in the Channel table for audio
	 * data, get them from the current audio configuration
	 * information
	 */
	if (ISAUDIOCONNECTION(channel)) {
		offset = get_aud_pipe_cycle(as, pipe, channel);
		length = get_aud_pipe_length(as, pipe, channel);
	}

	/*
	 * If this is the base pipe or there is only a single pipe on the
	 * tsd queue. If so we don't need to traverse the linked list to
	 * discover oldpipe and nextpipe.
	 */
	if ((bpipe == pipe) ||
	    ((dir == DBRI_IN) && (bpipep->in_tsd.r.next == bpipe)) ||
	    ((dir == DBRI_OUT) && (bpipep->out_tsd.r.next == bpipe))) {
		oldpipe = bpipe; /* output pipe */
		nextpipe = bpipe; /* next pipe */

	} else { /* more than 1 pipe in queue */
		/*
		 * check bit offsets as well as setup oldpipe, nextpipe,
		 * and monpipe.
		 */
		if (dbri_find_oldnext(as, bpipe, dir, length, offset, &oldpipe,
		    &nextpipe, &monpipe) == DBRI_BADCONN)
			return (DBRI_BADCONN);
	}

	/*
	 * If monitor pipe and the modes do not match we have a problem
	 * We can also only have a single monitor pipe attached to a main
	 * pipe.
	 */
	if (monpipe != 0) {
		monpipep = &unitp->ptab[monpipe];	/* get mon pipe ptr */

		/* check that modes match */
		if ((monpipep->sdp & DBRI_SDP_MODEMASK) == DBRI_SDP_FIXED) {
			return (DBRI_BADCONN);
		} else if (((pipep->sdp&DBRI_SDP_MODEMASK) !=
		    DBRI_SDP_SERIAL) &&
		    ((monpipep->sdp & DBRI_SDP_MODEMASK) !=
		    (pipep->sdp & DBRI_SDP_MODEMASK))) {
			return (DBRI_BADCONN);
		}

		/*
		 * Check if a monitor pipe already exists...
		 */
		if (monpipep->monflag)
			return (DBRI_BADCONN);

		monpipep->monflag = B_TRUE; /* tag main pipe having monitor */
		mode = DBRI_DTS_MONITOR;

	} else {
		/*
		 * Not a monitor pipe so patch up old and next pipe dts's
		 * and tsd's.
		 */
		oldpipep = &unitp->ptab[oldpipe];	/* get old pipe ptr */
		nextpipep = &unitp->ptab[nextpipe];	/* get next pipe ptr */
		if (dir == DBRI_IN) {
			oldpipep->in_tsd.r.next = pipe;
			nextpipep->dts.r.oldin = pipe;
		} else {
			oldpipep->out_tsd.r.next = pipe;
			nextpipep->dts.r.oldout = pipe;
		}
	}

	/*
	 * Setup dts command words
	 *
	 * Note that for serial to serial connections 1/2 of the dts
	 * command can already been setup. This is why we don't zero out
	 * anything. Upon release of tsd everything is cleared.
	 */
	pipep->dts.r.cmd = DBRI_OPCODE_DTS;
	pipep->dts.r.id = DBRI_DTS_ID;
	pipep->dts.r.pipe = pipe;
	if (dir == DBRI_IN) {
		pipep->dts.r.vi = DBRI_DTS_VI;
		pipep->dts.r.oldin = oldpipe;

		pipep->in_tsd.r.len = length;
		pipep->in_tsd.r.cycle = offset;
		pipep->in_tsd.r.mode = mode;
		pipep->in_tsd.r.mon = monpipe;
		pipep->in_tsd.r.next = nextpipe;
	} else {
		pipep->dts.r.vo = DBRI_DTS_VO;
		pipep->dts.r.oldout = oldpipe;

		pipep->out_tsd.r.len = length;
		pipep->out_tsd.r.cycle = offset;
		pipep->out_tsd.r.mode = mode;
		pipep->out_tsd.r.mon = monpipe;
		pipep->out_tsd.r.next = nextpipe;
	}

	return (DBRI_GOODCONN);
} /* dbri_setup_dts */


/*
 * dbri_find_oldnext - finds the oldpipe, nextpipe, and monitor pipes for
 * a list of 2 or more pipes. (ie determines where in DTS linked list of
 * tsd's new pipe should go.
 */
static int
dbri_find_oldnext(aud_stream_t *as, uint_t bpipe,
	int dir, uint_t len, uint_t cycle, uint_t *oldpipe, uint_t *nextpipe,
	uint_t *monpipe)
{
	dbri_unit_t *unitp;
	union dbri_dtstsd ttsd;
	int minvalue = INT_MAX; /* larger than any cycle */
	uint_t tpipe = bpipe;
	pipe_tab_t *tpipep;
	uint_t minpipe = bpipe;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);

	/*
	 * Skip over pipe 16 since it doesn't have a len or cycle
	 */
	if (bpipe == DBRI_PIPE_CHI) {
		tpipep = &unitp->ptab[bpipe];
		ttsd.word32 = (dir == DBRI_IN) ? tpipep->in_tsd.word32
		    : tpipep->out_tsd.word32;
		tpipe = ttsd.chi.next;

		/*
		 * If this is the only one, then it is the next and old
		 * pipe as well.
		 */
		if (tpipe == DBRI_PIPE_CHI) {
			*oldpipe = DBRI_PIPE_CHI;
			*nextpipe = DBRI_PIPE_CHI;
			return (DBRI_GOODCONN);
		}

		/*
		 * CHI transmit pipes can't start at zero, they must
		 * start at the length of the frame so that they actually
		 * *start* at zero - receive pipes can start at zero.
		 * Having a cycle of eg.128 imply the beginning of the
		 * frame really screws up the list management logic too
		 * Notice the receive side will go through the regular
		 * code.
		 *
		 * XXX - This could be cleaner
		 */
		if (cycle == CHI_DATA_MODE_LEN) {
			*oldpipe = DBRI_PIPE_CHI;
			*nextpipe = tpipe;
			return (DBRI_GOODCONN);
		} else if (ttsd.r.cycle == CHI_DATA_MODE_LEN) {
			*oldpipe = tpipe;
			*nextpipe = ttsd.r.next;
			return (DBRI_GOODCONN);
		}
	}

	/*
	 * This first loop looks for potential monitor pipes, overlaps in
	 * timeslots and finds the minimum bit offset value in the
	 * circular linked list.
	 */
	do {
		tpipep = &unitp->ptab[tpipe];
		ttsd.word32 = (dir == DBRI_IN) ? tpipep->in_tsd.word32
		    : tpipep->out_tsd.word32;

		/*
		 * Check if we timeslots match..perhaps monitor pipe
		 * candidate
		 *
		 * XXX - for CHI, len and cycle are not there, but are
		 * reserved fields of zero; this works since they won't
		 * match
		 */
		if ((ttsd.r.len == len) && (ttsd.r.cycle == cycle)) {
			/* Monitor pipes must tap off of an input pipe */
			if (dir == DBRI_OUT)
				return (DBRI_BADCONN);

			*oldpipe = tpipep->dts.r.oldin;
			*nextpipe = ttsd.r.next;
			*monpipe = tpipe;
			return (DBRI_GOODCONN);
		}

		/*
		 * Check for illegal overlapping offsets and cycles
		 */
		if (dbri_tsd_overlap(cycle, (cycle+len), ttsd.r.cycle,
		    (ttsd.r.cycle + ttsd.r.len))) {
			return (DBRI_BADCONN);
		}

		/*
		 * Get the minimum cycle bit offset in the list
		 */
		if ((uint_t)ttsd.r.cycle < (uint_t)minvalue) {
			minvalue = ttsd.r.cycle;
			minpipe = tpipe;
		}
		tpipe = ttsd.r.next;
	} while (tpipe != bpipe);

	/*
	 * Find spot in list to insert before.  Note that we are starting
	 * with the minimum offset element in list.
	 */
	tpipe = minpipe;
	do {
		tpipep = &unitp->ptab[tpipe];
		ttsd.word32 = (dir == DBRI_IN) ? tpipep->in_tsd.word32
		    : tpipep->out_tsd.word32;

		if ((uint_t)cycle < (uint_t)ttsd.r.cycle)
			break;

		tpipe = ttsd.r.next; /* advance to next pipe in list */

		if ((bpipe == DBRI_PIPE_CHI) && (tpipe == DBRI_PIPE_CHI))
			break;

	} while (tpipe != minpipe);

	/*
	 * Now set oldpipe and nextpipe variables
	 */
	*nextpipe = tpipe;
	tpipep = &unitp->ptab[tpipe];
	*oldpipe = (dir == DBRI_IN) ? tpipep->dts.r.oldin
	    : tpipep->dts.r.oldout;

	return (DBRI_GOODCONN);
} /* dbri_find_oldnext */


/*
 * dbri_remove_dts - disconnect up DBRI serial side of pipe
 */
static void
dbri_remove_dts(aud_stream_t *as, uint_t pipe)
{
	dbri_chip_cmd_t cmd;
	uint_t basepipe;
	uint_t oldpipe;
	uint_t nextpipe;
	pipe_tab_t *pipep;
	pipe_tab_t *basepipep;
	pipe_tab_t *oldpipep;
	pipe_tab_t *nextpipep;
	dbri_unit_t *unitp;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);


	/* check if this was a monitor pipe. */
	pipep = &unitp->ptab[pipe];
	if ((pipep->dts.r.vi == DBRI_DTS_VI) &&
	    (pipep->in_tsd.r.mode == DBRI_DTS_MONITOR)) {
		/*
		 * Monitor pipe so clear out monflag field of underlying
		 * base pipe if it is set, otherwise remove the underlying
		 * base pipe itself.
		 */
		basepipe = pipep->in_tsd.r.mon;
		basepipep = &unitp->ptab[basepipe];
		if (basepipep->monflag) {
			basepipep->monflag = B_FALSE;
			return;
		}

		/*
		 * Kill off underlying base pipe, find oldpipe and next pipe
		 * and patch them up
		 */
		if (basepipep->dts.r.vi == DBRI_DTS_VI) {
			oldpipe = basepipep->dts.r.oldin;
			oldpipep = &unitp->ptab[oldpipe];
			nextpipe = basepipep->in_tsd.r.next;
			nextpipep = &unitp->ptab[nextpipe];
			oldpipep->in_tsd.r.next = basepipep->in_tsd.r.next;
			nextpipep->dts.r.oldin = basepipep->dts.r.oldin;
		}
		if (basepipep->dts.r.vo == DBRI_DTS_VO) {
			oldpipe = basepipep->dts.r.oldout;
			oldpipep = &unitp->ptab[oldpipe];
			nextpipe = basepipep->out_tsd.r.next;
			nextpipep = &unitp->ptab[nextpipe];
			oldpipep->out_tsd.r.next = basepipep->out_tsd.r.next;
			nextpipep->dts.r.oldout = basepipep->dts.r.oldout;
		}

		/* The main pipe needs to be cleared out */
		basepipep->dts.r.id = ~DBRI_DTS_ID & 1;
		cmd.opcode = basepipep->dts.word32;	/* DTS cmd */
		cmd.arg[0] = basepipep->in_tsd.word32;
		cmd.arg[1] = basepipep->out_tsd.word32;
		dbri_command(unitp, cmd);

		/* clear out in memory copy of the dts command */
		pipep->dts.word32 = 0;
		pipep->in_tsd.word32 = pipep->out_tsd.word32 = 0;
	}

	/* find neighbors oldpipe and next pipe and patch them up */
	if (pipep->dts.r.vi == DBRI_DTS_VI) {
		oldpipe = pipep->dts.r.oldin;
		oldpipep = &unitp->ptab[oldpipe];
		nextpipe = pipep->in_tsd.r.next;
		nextpipep = &unitp->ptab[nextpipe];
		oldpipep->in_tsd.r.next = pipep->in_tsd.r.next;
		nextpipep->dts.r.oldin = pipep->dts.r.oldin;
	}
	if (pipep->dts.r.vo == DBRI_DTS_VO) {
		oldpipe = pipep->dts.r.oldout;
		oldpipep = &unitp->ptab[oldpipe];
		nextpipe = pipep->out_tsd.r.next;
		nextpipep = &unitp->ptab[nextpipe];
		oldpipep->out_tsd.r.next = pipep->out_tsd.r.next;
		nextpipep->dts.r.oldout = pipep->dts.r.oldout;
	}

	/*
	 * Clear the add/modify bit and issue the DTS command
	 */
	pipep->dts.r.id = ~DBRI_DTS_ID & 1;
	cmd.opcode = pipep->dts.word32;
	cmd.arg[0] = pipep->in_tsd.word32;
	cmd.arg[1] = pipep->out_tsd.word32;
	dbri_command(unitp, cmd);

	/*
	 * Clear out in memory copy of the dts and sdp command
	 */
	pipep->dts.word32 = 0;
	pipep->in_tsd.word32 = 0;
	pipep->out_tsd.word32 = 0;
	pipep->sdp = 0;

	return;
} /* dbri_remove_dts */


/*
 * dbri_getpipe - Get an available free pipe.  This routine allocates the
 * appropriate type of pipe {long or short} based on the data channel.
 * Note that if the channel is of an unknown type then a short pipe is
 * automatically allocated. This could be a problem in the future when
 * unknown pipes are setup by the user to the host.
 */
static uint_t
dbri_getpipe(dbri_unit_t *unitp, dbri_chnl_t chan, dbri_mode_t mode)
{
	uint_t pipe;
	uint_t maxpipe;
	pipe_tab_t *pipep;
	int pipetype;

	ASSERT_UNITLOCKED(unitp);

	/*
	 * D-channels are required to use predetermined pipes
	 */
	if ((chan == DBRI_TE_D_OUT) ||
	    (chan == DBRI_TE_D_IN) ||
	    (chan == DBRI_NT_D_OUT) ||
	    (chan == DBRI_NT_D_IN)) {
		pipe = Dbri_chantab[chan].bpipe;
		pipep = &unitp->ptab[pipe];

		if (ISPIPEINUSE(pipep)) {
			ATRACE(dbri_getpipe, 'bppe', pipe);
			return (DBRI_BAD_PIPE);
		}

		pipep->dts.r.id = DBRI_DTS_ID; /* clear and mark pipe in use */
		ATRACE(dbri_getpipe, 'bppe', pipe);
		return (pipe);
	}

	/*
	 * Non-predetermined pipes
	 */
	if ((mode == DBRI_MODE_SER) || (mode == DBRI_MODE_FIXED))
		pipetype = DBRI_SHORTPIPE;
	else
		pipetype = DBRI_LONGPIPE;

	if (pipetype == DBRI_LONGPIPE) {
		pipe = DBRI_PIPE_LONGFREE;
		maxpipe = DBRI_PIPE_CHI;
	} else {
		pipe = DBRI_PIPE_SHORTFREE;
		maxpipe = DBRI_MAX_PIPES;
	}

	/*
	 * Search the list of pipes looking for one not in use.
	 */
	for (; pipe < maxpipe; pipe++) {
		pipep = &unitp->ptab[pipe];
		if (!ISPIPEINUSE(pipep))
			break; /* free pipe available */
	}
	if (pipe == maxpipe)
		return (DBRI_BAD_PIPE);	/* no free pipes */

	pipep->dts.r.id = DBRI_DTS_ID; /* clear and mark pipe in use */

	ATRACE(dbri_getpipe, 'pipe', pipe);
	return (pipe);
} /* dbri_getpipe */


/*
 * dbri_findshortpipe - searches for a short pipe in use that matches
 * channels requested
 */
static uint_t
dbri_findshortpipe(aud_stream_t *as, dbri_chnl_t rxchan, dbri_chnl_t txchan)
{
	uint_t pipe;
	pipe_tab_t *pipep;
	dbri_unit_t *unitp;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);


	/*
	 * search short pipe list pointers for "as" to find a match.
	 */
	for (pipe = DBRI_PIPE_CHI; pipe < DBRI_MAX_PIPES; pipe++) {
		pipep = &unitp->ptab[pipe];
		if ((pipep->as == as) &&
		    (txchan == pipep->txchan) &&
		    (rxchan == pipep->rxchan)) {
			break;	/* found a match */
		}
	}
	if (pipe == DBRI_BAD_PIPE)
		return (DBRI_BAD_PIPE);	/* cannot find connection */

	pipep = &unitp->ptab[pipe];
	if (!ISPIPEINUSE(pipep))
		return (DBRI_BAD_PIPE);

	return (pipe);
} /* dbri_findshortpipe */


static struct {
	int length;
	char *name;
} dbri_cmd_info[16] = {
	{1, "WAIT"},
	{1, "PAUSE"},
	{2, "JMP"},
	{2, "IIQ"},
	{1, "REX"},
	{2, "SDP"},
	{1, "CDP"},
	{3, "DTS"},
	{2, "SSP"},
	{1, "CHI"},
	{1, "NT"},
	{1, "TE"},
	{1, "CDEC"},
	{-1, "TEST"},	/* SBus TEST/COPY is the only 3 word test command */
	{1, "CDM"},
	{0, "undefined"}
};


void
dbri_command(dbri_unit_t *unitp, dbri_chip_cmd_t cmd)
{
	uint_t unprocessed;
	dbri_cmdq_t *cmdq;
	int command_length;
	uint_t dbri_pc;
	uint_t *reg_cmdqp;
	uint_t tmp_cmdp;

	ASSERT_UNITLOCKED(unitp);

	cmdq = unitp->cmdqp;	/* base of cmdq */

	/*
	 * Protect this routine if the chip has not initialized
	 * successfully.
	 */
	if (!unitp->initialized)
		return;

	command_length = dbri_cmd_info[DBRI_OP(cmd.opcode)].length;
	if (command_length == -1) {
		/*
		 * Handle any special cases here.  The only current
		 * special case is the TEST command which has either one
		 * or two arguments based on the test type.
		 */
		switch (DBRI_TST_TYPE(cmd.opcode)) {
		case DBRI_TST_SBUS:
			command_length = 3;
			break;

		default:
			command_length = 2;
			break;
		}
	}

	/*
	 * Get command queue information
	 */
	if (!unitp->init_cmdq) {
		dbri_pc = 0;	/* Not initialized yet, it will be at 0 */
	} else {
		reg_cmdqp = (uint_t *)
		    DBRI_IOPBKADDR(unitp, unitp->regsp->n.cmdqp);
		dbri_pc = reg_cmdqp - &cmdq->cmd[0];
		if (dbri_pc > DBRI_MAX_CMDS) {
			dbri_panic(unitp, "DBRI Reg8 bad!\n");
			return;
		}
	}

	/*
	 * Calculate space at end of queue. cmdq->cmdhp always points to WAIT
	 */
	unprocessed = (cmdq->cmdhp >= dbri_pc)
	    ? (cmdq->cmdhp - dbri_pc) :
	    (DBRI_MAX_CMDS - (dbri_pc - cmdq->cmdhp));

	/*
	 * If the command queue is almost full, DBRI has not been processing
	 * commands and this indicates a serious problem.
	 *
	 * XXX - bad test
	 */
	if (unprocessed > (DBRI_MAX_CMDS - 10 /* XXX - magic number */)) {
		cmn_err(CE_WARN, "dbri: no space in command queue");
		return;		/* XXX - may want to return error here */
	}

	/*
	 * If at end of command queue, insert a JMP command, to wrap
	 * around to head of the command queue, followed by a WAIT
	 * command.
	 */
	if ((cmdq->cmdhp + command_length) >
	    (DBRI_MAX_CMDS - DBRI_CMD_JMP_LEN)) {
		cmdq->cmd[0] = DBRI_CMD_WAIT; /* jump to WAIT */

		/*
		 * Stuff the JMP command into the current word and 1 more
		 */
		cmdq->cmd[cmdq->cmdhp + 1] = (uint_t)
		    DBRI_IOPBIOADDR(unitp, &cmdq->cmd[0]);
		cmdq->cmd[cmdq->cmdhp] = DBRI_CMD_JMP;

		/*
		 * Point back to head of list
		 */
		cmdq->cmdhp = 0;
	}

	/*
	 * Write the command plus a WAIT command into the queue.  Insert
	 * commands last to first to avoid race with DBRI.
	 */
	switch (command_length) {
	case 1:
		if (DBRI_OP(cmd.opcode) == DBRI_OP(DBRI_CMD_WAIT)) {
			/* Don't advance pointer on WAIT command. */
			cmdq->cmd[cmdq->cmdhp] = cmd.opcode;
		} else {
			tmp_cmdp = cmdq->cmdhp + 1;
			cmdq->cmdhp = tmp_cmdp;
			cmdq->cmd[tmp_cmdp] = DBRI_CMD_WAIT;
			cmdq->cmd[--tmp_cmdp] = cmd.opcode;
		}
		DBRI_SYNC_CMDQ(unitp, 1, DDI_DMA_SYNC_FORDEV);
		break;

	case 2:
		tmp_cmdp = cmdq->cmdhp + 2;
		cmdq->cmdhp = tmp_cmdp;
		cmdq->cmd[tmp_cmdp] = DBRI_CMD_WAIT;
		cmdq->cmd[--tmp_cmdp] = cmd.arg[0];
		cmdq->cmd[--tmp_cmdp] = cmd.opcode;
		DBRI_SYNC_CMDQ(unitp, 2, DDI_DMA_SYNC_FORDEV);
		break;

	case 3:
		tmp_cmdp = cmdq->cmdhp + 3;
		cmdq->cmdhp = tmp_cmdp;
		cmdq->cmd[tmp_cmdp] = DBRI_CMD_WAIT;
		cmdq->cmd[--tmp_cmdp] = cmd.arg[1];
		cmdq->cmd[--tmp_cmdp] = cmd.arg[0];
		cmdq->cmd[--tmp_cmdp] = cmd.opcode;
		DBRI_SYNC_CMDQ(unitp, 3, DDI_DMA_SYNC_FORDEV);
		break;

	default:
		dbri_panic(unitp, "illegal dbri_command");
		return;
	} /* switch on command size */

	if (!unitp->init_cmdq) {
		unitp->regsp->n.cmdqp = (uint_t)
		    DBRI_IOPBIOADDR(unitp, &cmdq->cmd[0]);
		unitp->init_cmdq = B_TRUE;
	} else {
		unitp->regsp->n.sts |= DBRI_STS_P;	/* Queue ptr valid */
	}

	return;
} /* dbri_command */


#define	DBRI_VALID_CHANNEL(C) ((c >= DBRI_HOST_CHNL) && (c < DBRI_LAST_CHNL))

/*
 * dbri_check_req - Checks on sanity of connection setup
 */
static int
dbri_check_req(aud_stream_t *as, isdn_conn_req_t *conp, dbri_conn_req_t *dcon,
	int *error)
{
	pipe_tab_t *pipep;
	dbri_unit_t *unitp;
	aud_stream_t *output_as, *input_as;

	*error = 0;

	ATRACE(dbri_check_req, 'dchk', as);

	if (as == NULL) {
		ATRACE(dbri_check_req, 'asno', as);
		*error = ENODEV;
		return (DBRI_BADCONN);
	}

	switch (dcon->mode) {
	case DBRI_MODE_UNKNOWN:
	case DBRI_MODE_XPRNT:
	case DBRI_MODE_HDLC:
	case DBRI_MODE_HDLC_D:
	case DBRI_MODE_SER:
	case DBRI_MODE_FIXED:
		break;

	default:
		ATRACE(dbri_check_req, 'badm', dcon->mode);
		*error = EINVAL;
		return (DBRI_BADCONN);
	}

	unitp = (dbri_unit_t *)as->distate->ddstate;

	/*
	 * Check permissions of operations
	 */
	if (as->openflag == FREAD) {
		/*
		 * Read only stream
		 */
		if (conp->dir != ISDN_ONEWAY_STREAM) {
			ATRACE(dbri_check_req, '!1wy', 1);
			*error = EACCES;
			return (DBRI_BADCONN);
		}

		/*
		 * check host dir is read
		 */
		if (conp->txport != ISDN_HOST) {
			ATRACE(dbri_check_req, '!hst', 1);
			*error = EACCES;
			return (DBRI_BADCONN);
		}
	} else if (as->openflag == FWRITE) {
		/*
		 * Write only stream
		 */
		if (conp->dir != ISDN_ONEWAY_STREAM) {
			ATRACE(dbri_check_req, '!1wy', 2);
			*error = EACCES;
			return (DBRI_BADCONN);
		}
		/* check host direction is write */
		if (conp->rxport != ISDN_HOST) {
			ATRACE(dbri_check_req, '!hst', 2);
			*error = EACCES;
			return (DBRI_BADCONN);
		}
	} else {
		/*
		 * Read/write stream
		 */
		if (conp->dir != ISDN_TWOWAY_STREAM) {
			ATRACE(dbri_check_req, '!2wy', 3);
			*error = EACCES;
			return (DBRI_BADCONN);
		}
	}

	if (ISHWCONNECTED(as)) {
		ATRACE(dbri_check_req, 'conn', 4);
		*error = EEXIST;
		return (DBRI_BADCONN);
	}

	/*
	 * Check if data stream for serial-serial connections
	 */
	if ((dcon->mode == DBRI_MODE_SER) && ISDATASTREAM(as)) {
		ATRACE(dbri_check_req, '!ctl', 5);
		*error = ENOSTR;
		return (DBRI_BADCONN); /* Must be a control stream */
	}

	/*
	 * Check if control stream for data connection
	 */
	if ((dcon->mode != DBRI_MODE_SER) && !ISDATASTREAM(as)) {
		ATRACE(dbri_check_req, '!dta', 6);
		*error = ENOSTR;
		return (DBRI_BADCONN); /* Must be a control stream */
	}

	/*
	 * Check that D-channel requests are bidirectional and one side
	 * of the pipe's datastream goes to the host.
	 */
	if ((conp->txport == ISDN_TE_D) ||
	    (conp->txport == ISDN_NT_D) ||
	    (conp->rxport == ISDN_TE_D) ||
	    (conp->rxport == ISDN_NT_D)) {

		/*
		 * D-channel request must be bidirectional
		 */
		if (conp->dir != ISDN_TWOWAY_STREAM) {
			ATRACE(dbri_check_req, '!2wy', 7);
			*error = EINVAL;
			return (DBRI_BADCONN);
		}

		/*
		 * One side of D-channel must go to the host
		 */
		if ((conp->txport != ISDN_HOST) &&
		    (conp->rxport != ISDN_HOST)) {
			ATRACE(dbri_check_req, '!hst', 8);
			*error = EINVAL;
			return (DBRI_BADCONN);
		}
	} else {
		/*
		 * Check that the base pipes of the transmit and receive
		 * channels are setup
		 */
		if ((dcon->txchan != DBRI_NO_CHNL) &&
		    (dcon->txchan != DBRI_HOST_CHNL)) {
			pipep = &unitp->ptab[Dbri_chantab[dcon->txchan].bpipe];
			if ((!ISPIPEINUSE(pipep)) &&
			    (Dbri_chantab[dcon->txchan].bpipe !=
			    DBRI_PIPE_CHI)) {
				ATRACE(dbri_check_req, '!pip', 9);
				*error = ENOENT;
				return (DBRI_BADCONN);
			}
		}
		if ((dcon->rxchan != DBRI_NO_CHNL) &&
		    (dcon->rxchan != DBRI_HOST_CHNL)) {
			pipep = &unitp->ptab[Dbri_chantab[dcon->rxchan].bpipe];
			if ((!ISPIPEINUSE(pipep)) &&
			    (Dbri_chantab[dcon->rxchan].bpipe !=
			    DBRI_PIPE_CHI)) {
				ATRACE(dbri_check_req, '!pip', 10);
				*error = ENOENT;
				return (DBRI_BADCONN);
			}
		}
	}

	/*
	 * Here we check for channels not currently implemented.
	 */
	if ((dcon->txchan == DBRI_NO_CHNL) || (dcon->rxchan == DBRI_NO_CHNL)) {
		ATRACE(dbri_check_req, '!imp', 10);
		*error = ENOENT;
		return (DBRI_BADCONN);
	}

	/*
	 * If audio, check that mode is transparent
	 */
	if ((dcon->mode != DBRI_MODE_SER) &&
	    (ISAUDIOCONNECTION(dcon->txchan) ||
	    ISAUDIOCONNECTION(dcon->rxchan))) {
		if (dcon->mode != DBRI_MODE_XPRNT) {
			ATRACE(dbri_check_req, '!xpr', 11);
			*error = EINVAL;
			return (DBRI_BADCONN);
		}
	}

	/*
	 * Check serial-serial connections to ensure ports required to
	 * make the connection are not busy.
	 *
	 * XXX - Check for proper audio modes (u-Law or A-law, 8-bit,
	 * 8khz)
	 */
	if (dcon->mode == DBRI_MODE_SER) {
		output_as = &unitp->ioc[dcon->txchan].as;
		input_as = &unitp->ioc[dcon->rxchan].as;

		if (output_as->output_as->info.open ||
		    input_as->input_as->info.open) {
			*error = EBUSY;
			return (DBRI_BADCONN);
		}

		if (conp->dir == ISDN_TWOWAY_STREAM) {
			output_as = &unitp->ioc[dcon->rxchan].as;
			input_as = &unitp->ioc[dcon->txchan].as;

			if (output_as->output_as->info.open ||
			    input_as->input_as->info.open) {
				*error = EBUSY;
				return (DBRI_BADCONN);
			}
		}
	}

	ATRACE(dbri_check_req, 'okay', 0);

	return (DBRI_GOODCONN);	/* Everything ok */
} /* dbri_check_req */


/*
 * dbri_chnl_activated - Checks that the base channel is activated and
 * returns B_TRUE.
 *
 * XXX - May have to be expanded to also check for CHI active
 */
int
dbri_chnl_activated(aud_stream_t *as, dbri_chnl_t txchan, dbri_chnl_t rxchan)
{
	uint_t bpipe;
	aud_stream_t *bas;
	pipe_tab_t *pipep;
	dbri_unit_t *unitp;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	ASSERT_UNITLOCKED(unitp);

	/* Grab mode of channel not connected to host from table */
	if ((txchan != DBRI_HOST_CHNL) && (txchan != DBRI_NO_CHNL))
		bpipe = Dbri_chantab[txchan].bpipe;
	else if ((rxchan != DBRI_HOST_CHNL) && (rxchan != DBRI_NO_CHNL))
		bpipe = Dbri_chantab[rxchan].bpipe;
	else
		return (B_FALSE);

	if ((bpipe == DBRI_PIPE_TE_D_IN) ||
	    (bpipe == DBRI_PIPE_TE_D_OUT) ||
	    (bpipe == DBRI_PIPE_NT_D_IN) ||
	    (bpipe == DBRI_PIPE_NT_D_OUT)) {
		/* need to get the stream of the base channel */
		pipep = &unitp->ptab[bpipe];
		bas = pipep->as;
		if (AsToDs(bas->output_as)->i_info.activation != ISDN_ACTIVATED)
			return (B_FALSE);
	}

	/*
	 * Note that the default value is used for CHI.
	 */

	return (B_TRUE);
} /* dbri_chnl_activated */


/*
 * dbri_tsd_overlap - check if anywhere the values of a1 thru a2
 * inclusive lie within the values of x1 thru x2 inclusive.
 */
static int
dbri_tsd_overlap(uint_t a1, uint_t a2, uint_t x1, uint_t x2)
{
	return (((a1 < x1) && (a2 > x1)) || ((a1 > x1) && (a1 < x2)));
}


/*
 * dbri_keep_alive - keep alive timer routine that reads reg0 every 4
 * seconds to insure that there is activity on DBRI.  This prevents the
 * relays from bypassing the host.
 */
static void
dbri_keep_alive(caddr_t arg)
{
	dbri_unit_t *unitp = (dbri_unit_t *)(void *)arg;
	/*LINTED this is a register we need only read*/
	uint_t tmp;

	LOCK_UNIT(unitp);

	tmp = unitp->regsp->n.sts;	/* dummy read to keep chip alive */

	/*
	 * Restart keep alive timer
	 */
	if (unitp->keep_alive_running) {
		unitp->keepalive_id = timeout(dbri_keep_alive, (caddr_t)unitp,
		    TICKS(Keepalive_timer));
	}

	UNLOCK_UNIT(unitp);

	return;
} /* dbri_keep_alive */


/*
 * dbri_panic - Print out a message and either cause a system panic or
 * deactivate the current DBRI unit until the next time the system is
 * booted/unitp is reloaded.
 */
void
dbri_panic(dbri_unit_t *unitp, const char *message)
{
	dbri_reg_t *regsp = unitp->regsp;
	int i;

	ASSERT_UNITLOCKED(unitp);

	/*
	 * Prevent new opens on the device
	 */
	unitp->openinhibit = B_TRUE;

#if 1 /* XXX */
	/*
	 * To make this useful when using a logic analyzer, read all the
	 * registers so their values appear on the S-Bus.
	 *
	 * XXX - An optimizing compiler is going to get rid of these if
	 * they aren't made volatile
	 */
	i = regsp->r.reg0;
	i = regsp->r.reg1;
	i = regsp->r.reg2;
	i = regsp->r.reg3;
	i = regsp->r.reg8;
	i = regsp->r.reg9;
#endif /* XXX */

	/*
	 * Reset the chip and disallow it to become an SBus master
	 */
	regsp->n.sts = DBRI_STS_R; /* reset DBRI chip */
	drv_usecwait(2);	/* XXX - For safety? */
	regsp->n.sts |= (DBRI_STS_F|DBRI_STS_D);

	if (Dbri_panic) {
		cmn_err(CE_PANIC, "dbri: %s", message);
		/*NOTREACHED*/
	}

	cmn_err(CE_WARN, "dbri: %s", message);

	/*
	 * Send M_ERROR messages up all streams associated with this
	 * device.
	 */
	for (i = 0; i < Dbri_nstreams; i++)
		dbri_error_msg(unitp->ioc[i].as.output_as, M_ERROR);

	/*
	 * Device will no longer be used by this instance of the device
	 *
	 * XXX - Is this all we need to do?
	 */
	return;
}


/*
 * dbri_config_queue - Set the high and low water marks for a queue
 *
 * XXX - Needs testing, code review
 */
void
dbri_config_queue(aud_stream_t *as)
{
	long hiwater, lowater;
	long onesec;
	aud_stream_t *output_as;

	ASSERT_ASLOCKED(as);

	output_as = as->output_as;

	/*
	 * If the write queue is not open, then just return
	 */
	if (output_as->writeq == NULL)
		return;

	onesec = (output_as->info.sample_rate * output_as->info.channels *
	    output_as->info.precision) / 8;

	hiwater = onesec * 3;
	hiwater = MIN(hiwater, 80000);
	lowater = hiwater * 2 / 3;

	/*
	 * Tweak the high and low water marks based on throughput
	 * expectations.
	 */
	freezestr(output_as->writeq);
	strqset(output_as->writeq, QHIWAT, 0, hiwater);
	strqset(output_as->writeq, QLOWAT, 0, lowater);
	unfreezestr(output_as->writeq);

	return;
}


/*
 * dbri_error_msg - Send the specified message up the specified stream.
 *
 * Argument as always points to the write side audio stream (XXX - really?)
 */
void
dbri_error_msg(aud_stream_t *as, uchar_t msgtype)
{
	mblk_t *mp;

	ASSERT_ASLOCKED(as);

	/*
	 * If stream is not open, simply return
	 */
	if (as->readq == NULL)
		return;

	/*
	 * Initialize a message to send a SIGPOLL upstream
	 */
	if ((mp = allocb(sizeof (char), BPRI_HI)) == NULL)
		return;

	mp->b_datap->db_type = msgtype;
	*mp->b_wptr++ = SIGPOLL;

	/*
	 * Signal the specified stream
	 */
#if defined(AUDIOTRACE) /* XXX - Martin @ ICNC sees M_PCSIG with SIGTSTP??? */
	if (mp->b_datap->db_type == M_PCSIG) {
		if (*mp->b_rptr == SIGTSTP) {
			cmn_err(CE_WARN,
"dbri_error_msg somehow sent SIGTSTP upstream");
		}
	}
#endif /* XXX - debugging */

	UNLOCK_AS(as);	/* XXXXXX */
	putnext(as->readq, mp);
	LOCK_AS(as);	/* XXXXXX */

	return;
} /* dbri_error_msg */


int
dbri_power_subr(aud_stream_t *as, void *arg)
{
	uint_t power;

	power = (uint_t)arg;
	AsToDs(as)->i_var.power = power;
	AsToDs(as->output_as)->i_var.power = power;
	AsToDs(as->input_as)->i_var.power = power;
	AsToDs(as->control_as)->i_var.power = power;

	if ((power == ISDN_PARAM_POWER_OFF) && !ISCONTROLSTREAM(as)) {
		/*
		 * Send an M_HANGUP message upstream
		 */
		dbri_error_msg(as, M_HANGUP); /* XXX */
	} else {
		dbri_error_msg(as, M_UNHANGUP);	/* XXX */
	}
	/* XXX - For power-up case, should M_HANGUP be sent? */

	return (0);
} /* dbri_power_subr */


#define	IOCEQ(CH) (ds == AsToDs(unitp->ioc[(CH)].as.output_as))

/*
 * Turn interface "power" on or off.
 *
 * XXX - For the NT, should this routine control the relay?
 */
int
dbri_power(dbri_stream_t *ds, uint_t power_state)
{
	isdn_interface_t bri_type;
	dbri_unit_t *unitp;

	unitp = (dbri_unit_t *)(void *)DsToAs(ds)->distate->ddstate;

	/*
	 * Check for invalid args or redundant work
	 */
	if (power_state != ISDN_PARAM_POWER_OFF &&
	    power_state != ISDN_PARAM_POWER_ON)
		return (0);

	if (!IOCEQ(DBRI_NT_D_OUT) && !IOCEQ(DBRI_TE_D_OUT))
		return (0);

	if (ds->i_var.power == power_state)
		return (1);

	/*
	 * State has changed
	 */
	ds->i_var.power = power_state;

	if (IOCEQ(DBRI_NT_D_OUT)) {
		bri_type = ISDN_TYPE_NT;
		unitp->ioc[DBRI_NTMGT].i_var.power = power_state;
	} else {
		bri_type = ISDN_TYPE_TE;
		unitp->ioc[DBRI_TEMGT].i_var.power = power_state;
	}

	ATRACE(dbri_power, 'juce', power_state);

	if (power_state == ISDN_PARAM_POWER_OFF)
		dbri_bri_down(unitp, bri_type);

	if (power_state == ISDN_PARAM_POWER_ON) {
		if (bri_type == ISDN_TYPE_NT)
			dbri_enable_nt(unitp);
		else
			dbri_enable_te(unitp);
	}

	(void) dbri_bri_func(unitp, bri_type, dbri_power_subr,
	    (void *)power_state);

	if (power_state == ISDN_PARAM_POWER_ON)
		dbri_bri_up(unitp, bri_type);

	return (1);
}
#undef IOCEQ


/*
 * An interface is being brought up or down, perform the appropriate actions
 * on an aud_stream on that interface.
 *
 * If the interface is being brought down (arg == 0), stop IO on the pipe
 * and flush all pending output.
 *
 * If the interface is coming up, reset the eol state and queue record buffers.
 */
/*ARGSUSED*/
int
dbri_bri_up_down_subr(aud_stream_t *as, void *arg)
{
	int up = (int)arg;

	if (up) {
		if (as == as->input_as) {
			ATRACE(dbri_bri_up, 'rego', as);
			AsToDs(as)->reol = B_TRUE;
			audio_process_input(as);
		}
	} else {
		ATRACE(dbri_bri_down, 'bri-', as);
		dbri_stop(as);
		audio_flush_cmdlist(as);
	}
	return (0);
}


/*
 * Flush all pipes associated with a TE or NT.
 *
 * XXX - Should we flush output pipes only? Abort input pipes?
 */
void
dbri_bri_down(dbri_unit_t *unitp, isdn_interface_t bri_type)
{
	if (bri_type != ISDN_TYPE_TE && bri_type != ISDN_TYPE_NT)
		return;

	(void) dbri_bri_func(unitp, bri_type, dbri_bri_up_down_subr,
	    (void *)0);
	return;
}


/*
 * Restart all receive pipes associated with a TE or NT.
 */
void
dbri_bri_up(dbri_unit_t *unitp, isdn_interface_t bri_type)
{
	ATRACE(dbri_bri_up, 'bri+', bri_type);

	if (bri_type != ISDN_TYPE_TE && bri_type != ISDN_TYPE_NT)
		return;

	(void) dbri_bri_func(unitp, bri_type, dbri_bri_up_down_subr,
	    (void *)1);
	return;
}


/*
 * Run a function on all open BRI aud_streams. Return code is OR of all
 * return codes.
 */
int
dbri_bri_func(dbri_unit_t *unitp, isdn_interface_t bri_type, int (*func)(),
	void *arg)
{
	int i;
	int r = 0;

	if (bri_type != ISDN_TYPE_TE && bri_type != ISDN_TYPE_NT)
		return (r);

	for (i = 0; i < Dbri_nstreams; i++) {
		aud_stream_t *as;

		if (bri_type != Dbri_chantab[i].isdntype)
			continue;

		as = &unitp->ioc[i].as;

		if (!ISHWCONNECTED(as))
			continue;
		r |= func(as, arg);
	}
	return (r);
}


void
dbri_enable_te(dbri_unit_t *unitp)
{
	dbri_stream_t *ds;

	ds = &unitp->ioc[DBRI_TE_D_OUT];

	ds->i_var.enable = B_TRUE;
	if (ds->i_var.power == ISDN_PARAM_POWER_ON)
		unitp->regsp->n.sts |= DBRI_STS_T;
	return;
}


void
dbri_disable_te(dbri_unit_t *unitp)
{
	dbri_stream_t *ds;

	ds = &unitp->ioc[DBRI_TE_D_OUT];

	ds->i_var.enable = B_FALSE;
	unitp->regsp->n.sts &= ~DBRI_STS_T;
	return;
}


void
dbri_enable_nt(dbri_unit_t *unitp)
{
	dbri_stream_t *ds;

	ds = &unitp->ioc[DBRI_NT_D_OUT];

	ds->i_var.enable = B_TRUE;
	if (ds->i_var.power == ISDN_PARAM_POWER_ON)
		unitp->regsp->n.sts |= DBRI_STS_N;
	return;
}


void
dbri_disable_nt(dbri_unit_t *unitp)
{
	dbri_stream_t *ds;

	ds = &unitp->ioc[DBRI_NT_D_OUT];

	ds->i_var.enable = B_FALSE;
	unitp->regsp->n.sts &= ~DBRI_STS_N;
	return;
}


#if 0 /* XXX5 - Debugging aid */
#define	DBRI_DUMP_WORDS	(10)

/*
 * dbri_pipe_dump - diagnostic routine which executes a DBRI TEST command
 * to dump the memory associated with a given DBRI pipe.  We only need
 * to have the memory pass over the SBus so we can capture it in a logic
 * analyzer trace; we don't need to look at the data.  The length is in
 * words.
 */
void
dbri_pipe_dump(dbri_unit_t *unitp, int pipe, int offset, int length)
{
	ulong_t ram_dump_buffer[DBRI_DUMP_WORDS * 2];
	dbri_chip_cmd_t cmd;

	length = (length > DBRI_DUMP_WORDS) ? DBRI_DUMP_WORDS : length;
	length--; /* DBRI transfers length+1 words */

	cmd.opcode = DBRI_CMD_TEST | DBRI_TST_RAMPTR(0x20 * pipe + offset) |
	    DBRI_TST_SIZE(length) | DBRI_TST_TYPE(8);
	cmd.arg[0] = (uint_t)ram_dump_buffer;
	cmd.arg[1] = 0;		/* not used */
	dbri_command(unitp, cmd);

	return;
}
#endif /* XXX5 - Debugging aid */


#if 0 /* DEBUGGING */
/*
 * dbri_dump_state - Routine to dump driver state
 */
void
dbri_dump_state(dbri_unit_t *unitp)
{
	int i;
	pipe_tab_t *p;

	printf("\nDBRI unit #%d (0x%x): \n", unitp->instance, (uint_t)unitp);
	printf("Version: %c\n", unitp->version);
	printf("Registers@0x%x, INTQ@0x%x, CMDQ@0x%x\n", unitp->regsp,
	    (uint_t)&unitp->intq, (uint_t)unitp->cmdqp);
	p = unitp->ptab;
	for (i = 0; i < DBRI_NPIPES; i++) {
		printf("** Pipe #%d\n", i);
		printf("\tas=%x, pid=%d, sdp=%x, ssp=%x\n", (uint_t)p[i].as,
		    p[i].pid, p[i].sdp, p[i].ssp);
		printf("\tdts=%x, in_tsd=%x, out_tsd=%x\n", p[i].dts.word32,
		    p[i].in_tsd.word32, p[i].out_tsd.word32);
		printf("\tmon=%d, txchan=%d, rxchan=%d\n", p[i].monflag,
		    p[i].txchan, p[i].rxchan);
#if 0 /* XXX5 - Bug #3034 debugging aid */
		printf("\tundreolcount=%d\n", p[i].undreolcount);
#endif
	}
	printf("iopbkbase=%x, iopbiobase=%x, ippbsize=%d bytes\n",
	    (uint_t)unitp->iopbkbase, (uint_t)unitp->iopbiobase,
	    unitp->iopbsize);
	printf("cmdbase=%x, cmdsize=%d bytes\n", (uint_t)unitp->cmdbase,
	    unitp->cmdsize);
	printf("State: openinhibit=%s, initialized=%s\n",
	    unitp->openinhibit ? "TRUE" : "FALSE",
	    unitp->initialized ? "TRUE" : "FALSE");
	printf("\tkeepalive_running=%s\n",
	    unitp->keep_alive_running ? "TRUE" : "FALSE");

	return;
}
#endif 0 /* DEBUGGING */
