/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)dbri.c	1.25	92/08/31 SMI"

/*
 * Sun DBRI Device-Independent Audio interface routines
 */

#include <sys/types.h>
#include <sys/machtypes.h>
#include <sys/ioccom.h>
#include <sys/debug.h>		/* for ASSERT */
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
 * Local function prototypes
 */
static void dbri_close(aud_stream_t *);
static void dbri_flushas(aud_stream_t *);
static aud_return_t dbri_ioctl(aud_stream_t *, queue_t *, mblk_t *);
static aud_return_t dbri_mproto(aud_stream_t *, mblk_t *);
static uint_t dbri_setflag(aud_stream_t *, enum aud_opflag, uint_t);
static aud_return_t dbri_setinfo(aud_stream_t *, mblk_t *);
static void dbri_queuecmd(aud_stream_t *, aud_cmd_t *);
static void dbri_txqcmd(aud_stream_t *, aud_cmd_t *);
static void dbri_rxqcmd(aud_stream_t *, aud_cmd_t *);
static boolean_t dbri_loopback(aud_stream_t *, isdn_loopback_request_t *, int);
static aud_stream_t *dbri_minortoas(dbri_unit_t *, int);


/*
 * Helpers
 */
#define	CHANAS(CH) (&unitp->ioc[(CH)].as)


/*
 * Global variables
 */
aud_ops_t dbri_audio_ops = {
	dbri_close, dbri_ioctl, dbri_mproto, dbri_start, dbri_stop,
	dbri_setflag, dbri_setinfo, dbri_queuecmd, dbri_flushas,
};


/*
 * dbri_open - Set device structure ptr and call generic routine.
 */
/*ARGSUSED*/
int
dbri_open(queue_t *q, dev_t *devp, int oflag, int sflag, cred_t *credp)
{
	dbri_unit_t *unitp;
	aud_stream_t *as;
	aud_stream_t *tas;
	isdn_conn_req_t conn;
	int instance;
	boolean_t busy = B_FALSE;
	int i, error;
	dbri_chantab_t *ctep;	/* Channel table entry pointer */

	instance = MINORUNIT(*devp);
	ATRACE(dbri_open, 'inst', instance);

	unitp = (dbri_unit_t *)ddi_get_soft_state(Dbri_state, instance);
	if (unitp == NULL) {
		ATRACE(dbri_open, '!sft', instance);
		return (ENODEV);
	}

	LOCK_UNIT(unitp);

	Dbri_keepcnt++;		/* Module in use... */

	if (unitp->openinhibit) {
		error = ENXIO;
		ATRACE(dbri_open, 'inhb', unitp);
		goto failed;
	}

	/*
	 * If there are still open streams and initchip is B_FALSE this
	 * means that we have done a reset of DBRI. Do not allow any more
	 * streams to open the device until the last of the original
	 * streams finally closes the device.
	 */
	if (unitp->initialized == B_FALSE) {
		for (i = 0; i < Dbri_nstreams; i++) {
			as = &unitp->ioc[i].as;
			if (as->info.open) {
				busy = B_TRUE;
				break;
			}
		}
		if (busy == B_TRUE) {
			ATRACE(dbri_open, 'busy', unitp);
			error = EBUSY;
			goto failed;
		}
	}


	/*
	 * Handle clone device opens
	 */
	if (sflag == CLONEOPEN) {
		if (MINORDEV(*devp) != 0) {
			error = ENODEV;
			goto failed;
		}

		if (oflag & FWRITE) {
			*devp = dbrimakedev(getmajor(*devp), instance,
			    DBRI_MINOR_AUDIO_RW);
		} else {
			*devp = dbrimakedev(getmajor(*devp), instance,
			    DBRI_MINOR_AUDIO_RO);
		}

	} else if (getminor(*devp) == 0) {
		/*
		 * Because the system temporarily uses the streamhead
		 * corresponding to major,0 during a clone open, and
		 * because audio_open can sleep, audio drivers are not
		 * allowed to use major,0 as a valid device number.
		 *
		 * A sleeping clone open and a non-close of major,0
		 * can mess up the reference counts on vnodes/snodes.
		 */
		error = ENODEV;
		goto failed;
	}

	/*
	 * Check for legal device.
	 */
	if ((as = dbri_minortoas(unitp, MINORDEV(*devp))) == NULL) {
		ATRACE(dbri_open, 'm2as', as);
		error = ENODEV;
		goto failed;
	}

	/*
	 * "as" is not the output_as if the aud_stream is a read-only
	 * data device.
	 */
	if (ISDATASTREAM(as) && ((oflag & (FREAD|FWRITE)) == FREAD)) {
		*devp = dbrimakedev(getmajor(*devp), instance,
		    as->input_as->info.minordev);
		if ((as = dbri_minortoas(unitp, MINORDEV(*devp))) == NULL) {
			ATRACE(dbri_open, 'm2a2', MINORDEV(*devp));
			error = ENODEV;
			goto failed;
		}
	}

	/*
	 * If this is a datastream, then we self-clone it
	 */
	if (ISDATASTREAM(as)) {
		*devp = dbrimakeclonedev(getmajor(*devp), instance,
		    as->info.minordev);
		sflag = CLONEOPEN;
	}

	/*
	 * audio_open now returns the play or record "as" we're interested in
	 * but if a device is opened r/w then the play "as" is returned.
	 */
	error = audio_open(as, q, devp, oflag, sflag);
	if (error != 0) {
		ATRACE(dbri_open, 'WHY?', as);
		goto failed;
	}

	ASSERT(as->writeq != NULL);

#if 0
	/*
	 * XXX - This may work better... but the loop that is used
	 * instead might have side-effects.
	 */
	ctep = &Dbri_chantab[AsToDs(as)->channel];
#else
	/*
	 * Loop through conf table searching for matching minordev.
	 */
	for (i = 0; i < Dbri_nstreams; i++) {
		ctep = &Dbri_chantab[i];
		if (ctep->minordev == MINORDEV(*devp))
			break;
	}
	if (i >= Dbri_nstreams) {
		ATRACE(dbri_open, 'ctef', ctep);
		error = ENODEV;
		goto failed;
	}
#endif

	/*
	 * Connect the hardware for a data stream
	 */
	if (ISDATASTREAM(as)) {
		/*
		 * Form the defaults for a connection request here
		 */
		conn.unit = instance;
		conn.txport = ISDN_HOST; /* read from host perspective */
		conn.rxport = ctep->port;
		conn.dir = (ctep->dir == DBRI_OUT) ?
		    ISDN_TWOWAY_STREAM : ISDN_ONEWAY_STREAM;

		/*
		 * Convert DBRI mode from channel table to ISDN mode type
		 * to compose a generic ISDN connection request.
		 */
		switch (ctep->mode) {
		case DBRI_MODE_XPRNT:
			conn.mode = ISDN_MODE_TRANSPARENT;
			break;

		case DBRI_MODE_HDLC:
		case DBRI_MODE_HDLC_D:
			conn.mode = ISDN_MODE_HDLC;
			break;

		case DBRI_MODE_SER:
		case DBRI_MODE_UNKNOWN:
		default:
			conn.mode = ISDN_MODE_UNKNOWN;
			break;
		}		/* switch on channel mode */

		/*
		 * Adjustment for audio write only connection request.
		 * This is a unidirectional write connection request.
		 */
		if ((ctep->dir == DBRI_OUT) && ((oflag & FREAD) == 0)) {
			conn.dir = ISDN_ONEWAY_STREAM;
			/* Only swap ports for write */
			conn.txport = conn.rxport;
			conn.rxport = ISDN_HOST;
		}

		if (dbri_con_stream(as, &conn, &error) == DBRI_BADCONN) {
			ATRACE(dbri_open, 'WHY?', as);
			UNLOCK_UNIT(unitp);
			(void) audio_close(as->writeq, 0, NULL);
			ATRACE(dbri_open, 'oerr', error);
			Dbri_keepcnt--;
			return (error);
		}

		dbri_config_queue(as);

	} else {
		switch (as->info.minordev) {
		case DBRI_MINOR_TE_D_TRACE:
			if (unitp->ioc[DBRI_TE_D_OUT].as.traceq != NULL) {
				UNLOCK_UNIT(unitp);
				(void) audio_close(as->writeq, 0, NULL);
				Dbri_keepcnt--;
				return (EBUSY);
			}
			tas = &unitp->ioc[DBRI_TE_D_OUT].as;
			tas->input_as->traceq = as->readq;
			tas->output_as->traceq = as->readq;
			tas->control_as->traceq = as->readq;
			break;

		case DBRI_MINOR_NT_D_TRACE:
			if (unitp->ioc[DBRI_NT_D_OUT].as.traceq != NULL) {
				UNLOCK_UNIT(unitp);
				(void) audio_close(as->writeq, 0, NULL);
				Dbri_keepcnt--;
				return (EBUSY);
			}
			tas = &unitp->ioc[DBRI_NT_D_OUT].as;
			tas->input_as->traceq = as->readq;
			tas->output_as->traceq = as->readq;
			tas->control_as->traceq = as->readq;
			break;

		default:
			break;
		}
	}

	ASSERT(q->q_ptr != NULL);

	ATRACE(dbri_open, '  as', as);

	UNLOCK_UNIT(unitp);
	return (0);

failed:
	Dbri_keepcnt--;

	ATRACE(dbri_open, 'oerr', error);
	UNLOCK_UNIT(unitp);
	return (error);
} /* dbri_open */


/*
 * dbri_close - DD close routine.  Called from DI with mutex held.
 */
static void
dbri_close(aud_stream_t *as)
{
	dbri_unit_t *unitp = (dbri_unit_t *)as->distate->ddstate;
	aud_stream_t *tas;
	aud_stream_t *input_as;

	ASSERT_ASLOCKED(as);

	input_as = as->input_as;

	/*
	 * Only data streams need be disconnected from the hardware
	 */
	if (ISDATASTREAM(as)) {
		/*
		 * If we are closing the input side of the stream, then
		 * reset the input buffer_size to the default value.
		 *
		 * XXX - Verify the following test for the above
		 * conditions.
		 */
		if ((as == input_as) ||
		    ((as == as->output_as) && (as->openflag & FREAD))) {
			input_as->info.buffer_size =
			    Dbri_chantab[AsToDs(input_as)->channel].buffer_size;
		}

		/*
		 * Reset private state
		 *
		 * XXX - check what cleanup needs to be done here
		 */
		AsToDs(as)->samples = 0;
		AsToDs(as)->reol = B_FALSE;
		AsToDs(as)->audio_uflow = B_FALSE;
		AsToDs(as)->last_flow_error = B_FALSE; /* XXX - DBRI bug#3034 */
		bzero((caddr_t)&AsToDs(as)->d_stats,
		    sizeof (AsToDs(as)->d_stats));

		/*
		 * Disassociate the stream from the HW.
		 */
		(void) dbri_xcon_stream(as, NULL);
	} else {
		switch (as->info.minordev) {
		case DBRI_MINOR_TE_D_TRACE:
			tas = &unitp->ioc[DBRI_TE_D_OUT].as;
			tas->input_as->traceq = NULL;
			tas->output_as->traceq = NULL;
			tas->control_as->traceq = NULL;
			break;

		case DBRI_MINOR_NT_D_TRACE:
			tas = &unitp->ioc[DBRI_NT_D_OUT].as;
			tas->input_as->traceq = NULL;
			tas->output_as->traceq = NULL;
			tas->control_as->traceq = NULL;
			break;

		default:
			break;
		}
	}

	ATRACE(dbri_close, 'CLOS', as);
	Dbri_keepcnt--;
	return;
} /* dbri_close */


/*
 * Process ioctls not already handled by the generic audio handler.
 */
static aud_return_t
dbri_ioctl(aud_stream_t *as, queue_t *q, mblk_t *mp)
{
	aud_return_t change;
	struct iocblk *iocp;
	dbri_unit_t *unitp = (dbri_unit_t *)as->distate->ddstate;
	struct copyresp *csp;
	audio_device_t	*devtp;
	isdn_activation_status_t *is;
	long state;
	int cmd;
	caddr_t uaddr;
	isdn_info_t *ii;
	dbri_stream_t *ds;
	isdn_interface_t intf;
	isdn_loopback_request_t	*lr;
	isdn_param_t *iphp;
	int flag;

	ASSERT_ASLOCKED(as);

	/*
	 * Default is no error, no change
	 */
	change = AUDRETURN_NOCHANGE;

	switch (mp->b_datap->db_type) {
	case M_IOCTL:
		iocp = (struct iocblk *)(void *)mp->b_rptr;
		cmd = iocp->ioc_cmd;
		state = 0;	/* initial state */
		break;

	case M_IOCDATA:
		csp = (struct copyresp *)(void *)mp->b_rptr;
		if (csp->cp_rval != 0) { /* error, just return */
			freemsg(mp);
			goto done;
		}
		cmd = csp->cp_cmd;
		state = (long)csp->cp_private;
		break;
	}

	ATRACE(dbri_ioctl, 'ioct', cmd);
	ds = AsToDs(as);

	switch (cmd) {
	case AUDIO_GETDEV:
		uaddr = *(caddr_t *)(void *)mp->b_cont->b_rptr;
		freemsg(mp->b_cont);
		mp->b_cont = allocb(sizeof (audio_device_t), BPRI_MED);
		if (mp->b_cont == NULL) {
			audio_ack(q, mp, ENOSR);
			goto done;
		}

		devtp = (audio_device_t *)(void *)mp->b_cont->b_rptr;
		mp->b_cont->b_wptr += sizeof (audio_device_t);
		strcpy(devtp->name, DBRI_DEV_NAME);
		devtp->version[0] = unitp->version;
		devtp->version[1] = NULL;
		strcpy(devtp->config, ds->config);
		audio_copyout(q, mp, uaddr, sizeof (audio_device_t));
		break;

	case ISDN_PH_ACTIVATE_REQ:
		if (!ISHWCONNECTED(as->output_as)) {
			audio_ack(q, mp, ENXIO);
			break;
		}

		if (AsToDs(as)->i_var.power != ISDN_PARAM_POWER_ON) {
			audio_ack(q, mp, ENXIO);
			break;
		}

		if (as == CHANAS(DBRI_TEMGT)) {
			dbri_te_ph_activate_req(as); /* Activate TE */
			audio_ack(q, mp, 0);
		} else if (as == CHANAS(DBRI_NTMGT)) {
			dbri_nt_ph_activate_req(as); /* Activate NT */
			audio_ack(q, mp, 0);
		} else {
			audio_ack(q, mp, EINVAL);
		}

		break;

	case ISDN_MPH_DEACTIVATE_REQ:
		if (AsToDs(as)->i_var.power != ISDN_PARAM_POWER_ON) {
			audio_ack(q, mp, ENXIO);
			break;
		}

		if ((as == CHANAS(DBRI_NTMGT)) &&
		    ISHWCONNECTED(as->output_as)) {
			dbri_nt_mph_deactivate_req(as);
			audio_ack(q, mp, 0);
		} else {
			/*
			 * There is no such thing as PH_DEACTIVATE_REQ
			 * for TE's.
			 */
			audio_ack(q, mp, EINVAL);
		}
		break;

	case ISDN_ACTIVATION_STATUS: /* get ISDN status */
		switch (state) {
		case 0:
			audio_copyin(q, mp,
			    *(caddr_t *)(void *)mp->b_cont->b_rptr,
			    sizeof (isdn_activation_status_t));
			return (AUDRETURN_NOCHANGE);

		default:
			is = (isdn_activation_status_t *)(void *)
			    mp->b_cont->b_rptr;

			switch (is->type) {
			case ISDN_TYPE_SELF:	/* This stream */
				as = as->output_as;
				if ((as != CHANAS(DBRI_TE_D_OUT)->output_as) &&
				    (as != CHANAS(DBRI_NT_D_OUT)->output_as)) {
					audio_ack(q, mp, EINVAL);
					goto done;
				}
				break;

			case ISDN_TYPE_TE:
				as = CHANAS(DBRI_TE_D_OUT)->output_as;
				break;

			case ISDN_TYPE_NT:
				as = CHANAS(DBRI_NT_D_OUT)->output_as;
				break;

			default:
				audio_ack(q, mp, EINVAL);
				goto done;
			} /* switch on ISDN status type */

			is->type = AsToDs(as)->i_info.type;
			is->activation = AsToDs(as)->i_info.activation;

			audio_copyout(q, mp, (caddr_t)state,
			    sizeof (isdn_activation_status_t));
			break;
		} /* switch on ioctl state */
		break;

	case ISDN_STATUS:	/* get ISDN status */
		switch (state) {
		case 0:
			audio_copyin(q, mp,
			    *(caddr_t *)(void *)mp->b_cont->b_rptr,
			    sizeof (isdn_info_t));
			return (AUDRETURN_NOCHANGE);

		default:
			ii = (isdn_info_t *)(void *)mp->b_cont->b_rptr;

			switch (ii->type) {
			case ISDN_TYPE_SELF:	/* Self */
				intf = AsToDs(as->output_as)->i_info.type;
				switch (intf) {
				case ISDN_TYPE_TE:
				case ISDN_TYPE_NT:
					ds = AsToDs(CHANAS(intf)->output_as);
					break;

				default:
					audio_ack(q, mp, EINVAL);
					goto done;
				}
				break;

			case ISDN_TYPE_TE:
				ds = AsToDs(CHANAS(DBRI_TE_D_OUT)->output_as);
				break;

			case ISDN_TYPE_NT:
				ds = AsToDs(CHANAS(DBRI_NT_D_OUT)->output_as);
				break;

			default:
				audio_ack(q, mp, EINVAL);
				goto done;
			}

			*ii = AsToDs(as)->i_info;

			ii->type = AsToDs(as)->i_info.type;
			ii->activation = ds->i_info.activation;
			ii->ph_ai = ds->i_info.ph_ai;
			ii->ph_di = ds->i_info.ph_di;
			ii->mph_ai = ds->i_info.mph_ai;
			ii->mph_di = ds->i_info.mph_di;
			ii->mph_ei1 = ds->i_info.mph_ei1;
			ii->mph_ei2 = ds->i_info.mph_ei2;
			ii->mph_ii_c = ds->i_info.mph_ii_c;
			ii->mph_ii_d = ds->i_info.mph_ii_d;

			ii->iostate = AsToDs(as)->i_info.iostate;

			ii->transmit.packets =
			    AsToDs(as)->i_info.transmit.packets;
			ii->transmit.octets =
			    AsToDs(as)->i_info.transmit.octets;
			ii->transmit.errors =
			    AsToDs(as)->i_info.transmit.errors;
			ii->receive.packets =
			    AsToDs(as)->i_info.receive.packets;
			ii->receive.octets =
			    AsToDs(as)->i_info.receive.octets;
			ii->receive.errors =
			    AsToDs(as)->i_info.receive.errors;
			audio_copyout(q, mp, (caddr_t)state,
			    sizeof (isdn_info_t));
			break;

		} /* switch ioctl state */
		break;

	case ISDN_SET_LOOPBACK:
	case ISDN_RESET_LOOPBACK:
		switch (state) {
		case 0:
			audio_copyin(q, mp,
			    *(caddr_t *)(void *)mp->b_cont->b_rptr,
			    sizeof (isdn_loopback_request_t));
			return (AUDRETURN_NOCHANGE);

		default:
			lr = (isdn_loopback_request_t *)(void *)
			    mp->b_cont->b_rptr;

			flag = (cmd == ISDN_SET_LOOPBACK) ? 0 : 1;

			if (dbri_loopback(as, lr, flag) == B_FALSE)
				audio_ack(q, mp, EINVAL);
			else
				audio_ack(q, mp, 0);
			break;
		} /* switch on ioctl state */
		break;

	case ISDN_PARAM_SET:
		switch (state) {
		case 0:
			audio_copyin(q, mp,
			    *(caddr_t *)(void *)mp->b_cont->b_rptr,
			    sizeof (isdn_param_t));
			return (AUDRETURN_NOCHANGE);

		default:
			iphp = (isdn_param_t *)(void *)mp->b_cont->b_rptr;
			change = dbri_isdn_set_param(as, iphp, q, mp, state);
			return (change);
		} /* switch on ioctls tate */

	case ISDN_PARAM_GET:
		switch (state) {
		case 0:
			audio_copyin(q, mp,
			    *(caddr_t *)(void *)mp->b_cont->b_rptr,
			    sizeof (isdn_loopback_request_t));
			return (AUDRETURN_NOCHANGE);

		default:
			iphp = (isdn_param_t*)(void *)mp->b_cont->b_rptr;
			change = dbri_isdn_get_param(as, iphp, q, mp, state);
			return (change);
		} /* switch on ioctl state */

	default:
		audio_ack(q, mp, EINVAL);
		break;
	} /* switch on ioctl type */

done:
	return (change);
} /* dbri_ioctl */


/*
 * dbri_mproto - handle synchronous M_PROTO messages
 */
/*ARGSUSED*/
static aud_return_t
dbri_mproto(aud_stream_t *as, mblk_t *mp)
{
	freemsg(mp);
	return (AUDRETURN_NOCHANGE);
}


/*
 * dbri_start - used to start/resume reads or writes for an entire list.
 *
 * NOTE: This is not called to CONTINUE lists from dbri_queuecmd.
 */
void
dbri_start(aud_stream_t *as)
{
	dbri_chip_cmd_t cmd;
	pipe_tab_t *pipep;
	dbri_unit_t *unitp;
	dbri_cmd_t *dcp;
	int pipe;

	ASSERT_ASLOCKED(as);
	ATRACE(dbri_start, '  as', as);

	pipe = AsToDs(as)->pipe;

	/*
	 * Check for invalid pipe before continuing
	 */
	if (pipe == DBRI_BAD_PIPE) {
		ATRACE(dbri_start, 'BADP', pipe);
		return;
	}
	ATRACE(dbri_start, 'pipe', pipe);

	/*
	 * If there are no commands or the stream is paused, go back
	 */
	if ((AsToDs(as)->cmdptr == NULL) || as->info.pause) {
		ATRACE(dbri_start, 'NOPA', AsToDs(as)->cmdptr);
		return;
	}
	ATRACE(dbri_start, '[go]', AsToDs(as)->pipe);

	unitp = (dbri_unit_t *)as->distate->ddstate;
	pipep = &unitp->ptab[pipe];
	pipep->sdp &= ~DBRI_SDP_CMDMASK; /* kill off any cmd bits set */
	/* XXX - potentially kill of CLR bit */
	pipep->sdp |= (DBRI_SDP_PTR | DBRI_SDP_CLR);

	/*
	 * Scan list for first non-complete message descriptor.
	 *
	 * Note: the first thing on the chain could be a done, skip, etc.
	 *
	 * Note: This is necessary for the transmit direction
	 * because when paused, we end up with 'done' descriptors
	 * and the next dbri_start will have to skip over them.
	 */
	for (dcp = AsToDs(as)->cmdptr; dcp != NULL; dcp = dcp->nextio) {
		if (dcp->cmd.skip || dcp->cmd.done)
			continue;
		if (!ISXMITDIRECTION(as)) {
			/* XXX - this sync necessary? */
			DBRI_SYNC_MD(unitp, dcp->md, DDI_DMA_SYNC_FORCPU);
			if (dcp->rxmd.com)
				continue;
		}
		break;
	}

	if (dcp == NULL) {
		ATRACE(dbri_start, 'bore', 0);
		return;
	}

	cmd.opcode = pipep->sdp;
	cmd.arg[0] = (uint_t)DBRI_IOPBIOADDR(unitp, &dcp->txmd);
	dbri_command(unitp, cmd); /* issue SDP command */
	ATRACE(dbri_start, 'sdp ', cmd.arg[0]);

	cmd.opcode = DBRI_CMD_PAUSE; /* PAUSE command */
	dbri_command(unitp, cmd);

	as->info.active = B_TRUE;

	/* On receive when we finally issue a SDP, clear eolflag */
	if (!ISXMITDIRECTION(as))
		AsToDs(as)->reol = B_FALSE;

	return;
} /* dbri_start */


/*
 * dbri_stop - stop reads or writes. Simply issues a SDP command with a
 * NULL pointer causing data to stop at the end of the current buffer.
 */
void
dbri_stop(aud_stream_t *as)
{
	dbri_chip_cmd_t cmd;
	pipe_tab_t *pipep;
	dbri_unit_t *unitp;
	int pipe;

	ASSERT_ASLOCKED(as);

	ATRACE(dbri_stop, '  as', as);
	pipe = AsToDs(as)->pipe;

	/*
	 * Check for invalid pipe before continuing
	 */
	if (pipe == DBRI_BAD_PIPE) {
		ATRACE(dbri_stop, 'BADP', pipe);
		return;
	}
	ATRACE(dbri_stop, 'pipe', pipe);

	/*
	 * Return if nothing to stop
	 */
	if (AsToDs(as)->cmdptr == NULL)
		return;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	pipep = &unitp->ptab[pipe];

	if (pipep->sdp == 0) {
		ATRACE(dbri_stop, 'nada', AsToDs(as)->pipe);
		return;
	}
	ATRACE(dbri_stop, 'STOP', AsToDs(as)->pipe);

	pipep->sdp &= ~DBRI_SDP_CMDMASK; /* kill off any command bits set */
	pipep->sdp |= (DBRI_SDP_PTR | DBRI_SDP_CLR);

	/*
	 * Issue an SDP command with NULL pointer
	 */
	cmd.opcode = pipep->sdp;
	cmd.arg[0] = 0;
	dbri_command(unitp, cmd);

	cmd.opcode = DBRI_CMD_PAUSE; /* PAUSE command */
	dbri_command(unitp, cmd);

	as->info.active = B_FALSE;
	AsToDs(as)->reol = B_TRUE;

	/*
	 * NB - There is a delay in dbri_flushas before releasing
	 * memory
	 */

	return;
} /* dbri_stop */


/*
 * dbri_setflag - Get or set a particular flag value
 */
static uint_t
dbri_setflag(aud_stream_t *as, enum aud_opflag op, uint_t val)
{
	ASSERT_ASLOCKED(as);

	switch (op) {
	case AUD_ERRORRESET:
		val = AsToDs(as)->audio_uflow;
		AsToDs(as)->audio_uflow = B_FALSE;
		/* NB: Do not reset ds->last_flow_error here */
		break;

	/* GET only */
	case AUD_ACTIVE:
		/*
		 * XXX - need to use status here like OVRN/UNDR and if
		 * not paused. Actually, a new routine.
		 */
		val = as->info.active;
		break;
	}

	return (val);
} /* dbri_setflag */


/*
 * dbri_setinfo - Get or set device-specific information in the audio
 * state structure. Returns B_TRUE if there is an error.
 */
static aud_return_t
dbri_setinfo(aud_stream_t *as, mblk_t *mp)
{
	dbri_stream_t *ds_out;
	dbri_stream_t *ds_in;
	dbri_stream_t *ds_as;
	dbri_unit_t *unitp;
	audio_info_t *ip;
	int error, set_config;
	uint_t sample_rate, channels, precision, encoding;
	uint_t gain;
	uchar_t balance;

	ASSERT_ASLOCKED(as);

	error = 0;
	unitp = (dbri_unit_t *)(as->distate->ddstate);

	ds_out = AsToDs(as->output_as);
	ds_in = AsToDs(as->input_as);
	ds_as = AsToDs(as);

	/*
	 * Set device-specific info into device-independent structure
	 */

	ds_out->as.info.samples = ds_out->samples;
	ds_in->as.info.samples = ds_in->samples;

	/*
	 * If getinfo, 'mp' is NULL...we're done
	 */
	if (mp == NULL)
		return (AUDRETURN_NOCHANGE); /* no error */

	ip = (audio_info_t *)(void *)mp->b_cont->b_rptr;

	if (ds_out == &unitp->ioc[DBRI_AUDIO_OUT]) {
		if ((Modify(ip->play.gain)) || (Modifyc(ip->play.balance))) {
			if (Modify(ip->play.gain))
				gain = ip->play.gain;
			else
				gain = ds_out->as.info.gain;

			if (Modifyc(ip->play.balance))
				balance = ip->play.balance;
			else
				balance = ds_out->as.info.balance;

			ds_out->as.info.gain = dbri_play_gain(unitp, gain,
			    balance);
			ds_out->as.info.balance = balance;
		}

		if (Modifyc(ip->output_muted)) {
			unitp->distate.output_muted = dbri_output_muted(unitp,
			    ip->output_muted);
		}

		if (Modify(ip->play.port)) {
			ds_out->as.info.port = dbri_outport(unitp,
			    ip->play.port);
		}
	}

	if (ds_in == &unitp->ioc[DBRI_AUDIO_IN]) {
		if ((Modify(ip->record.gain)) ||
		    (Modifyc(ip->record.balance))) {

			if (Modify(ip->record.gain))
				gain = ip->record.gain;
			else
				gain = ds_in->as.info.gain;
			if (Modifyc(ip->record.balance))
				balance = ip->record.balance;
			else
				balance = ds_in->as.info.balance;

			ds_in->as.info.gain = dbri_record_gain(unitp, gain,
			    balance);
			ds_in->as.info.balance = balance;
		}

		if (Modify(ip->monitor_gain)) {
			unitp->distate.monitor_gain = dbri_monitor_gain(unitp,
			    ip->monitor_gain);
		}

		if (Modify(ip->record.port)) {
			switch (ip->record.port) {
			case AUDIO_MICROPHONE:
			case AUDIO_LINE_IN:
				ds_in->as.info.port = dbri_inport(unitp,
				    ip->record.port);
				break;
			default:
				error = EINVAL;
				break;
			}
		}
	}

	/*
	 * Set the sample counters atomically, returning the old values.
	 */
	if (ds_out->as.info.open) {
		ds_out->as.info.samples = ds_out->samples;
		if (Modify(ip->play.samples))
			ds_out->samples = ip->play.samples;
	}

	if (ds_in->as.info.open) {
		ds_in->as.info.samples = ds_in->samples;
		if (Modify(ip->record.samples))
			ds_in->samples = ip->record.samples;
	}

	/*
	 * First, get the right values to use.
	 *
	 * XXX - As an optimization, if all new values match existing ones,
	 * we should just return.
	 */
	if (Modify(ip->play.sample_rate))
		sample_rate = ip->play.sample_rate;
	else if (Modify(ip->record.sample_rate))
		sample_rate = ip->record.sample_rate;
	else
		sample_rate = ds_as->as.info.sample_rate;

	if (Modify(ip->play.channels))
		channels = ip->play.channels;
	else if (Modify(ip->record.channels))
		channels = ip->record.channels;
	else
		channels = ds_as->as.info.channels;

	if (Modify(ip->play.precision))
		precision = ip->play.precision;
	else if (Modify(ip->record.precision))
		precision = ip->record.precision;
	else
		precision = ds_as->as.info.precision;

	if (Modify(ip->play.encoding))
		encoding = ip->play.encoding;
	else if (Modify(ip->record.encoding))
		encoding = ip->record.encoding;
	else
		encoding = ds_as->as.info.encoding;

	/*
	 * Now, if setting the same existing format, or not touching
	 * the "big four" parameters, don't do anything
	 */
	if ((sample_rate == ds_as->as.info.sample_rate) &&
	    (channels == ds_as->as.info.channels) &&
	    (precision == ds_as->as.info.precision) &&
	    (encoding == ds_as->as.info.encoding)) {

		set_config = B_FALSE;

	} else if (Modify(ip->play.sample_rate) ||
	    Modify(ip->play.precision) ||
	    Modify(ip->play.channels) ||
	    Modify(ip->play.encoding)) {
		/*
		 * So, a process wants to modify the play format - check
		 * and see if another process has it open for recording.
		 * If not, see if the new requested config is possible.
		 * Can't make changes on the control device, however.
		 */
		if (ds_in->as.info.open &&
		    ds_out->as.info.open &&
		    (ds_in->as.readq != ds_out->as.readq)) {
			error = EBUSY;
		} else if ((ds_as != ds_in) && (ds_as != ds_out)) {
			error = EINVAL;
		} else {
			set_config = B_TRUE;
			error = mmcodec_check_audio_config(unitp,
			    sample_rate, channels, precision, encoding);
		}

	} else if (Modify(ip->record.sample_rate) ||
	    Modify(ip->record.precision) ||
	    Modify(ip->record.channels) ||
	    Modify(ip->record.encoding)) {
		/*
		 * A process wants to modify the recording format - check
		 * to see if someone else is playing. If not, see if the
		 * new requested config is possible
		 */
		if (ds_in->as.info.open &&
		    ds_out->as.info.open &&
		    (ds_in->as.readq != ds_out->as.readq)) {
			error = EBUSY;
		} else {
			set_config = B_TRUE;
			error = mmcodec_check_audio_config(unitp,
			    sample_rate, channels, precision, encoding);
		}
	} else {
		set_config = B_FALSE; /* don't know what to do */
	}

	/*
	 * Check buffer_size here since we tweak it depending on the
	 * sample size so buffers contain integral numbers of samples.
	 *
	 * Actually, for hardware performance reasons, what is actually
	 * desired is a non-zero multiple of a nice DMA burst size.  Since
	 * a burst size will always be a multiple of a sample size, the
	 * burst size criteria also meets the sample size criteria.
	 */
	if (Modify(ip->record.buffer_size)) {
		if ((ds_as != ds_in) ||
		    ((ds_as == ds_out) && !(ds_out->as.openflag & FREAD)) ||
		    (ip->record.buffer_size > DBRI_MAXPACKET) ||
		    (ip->record.buffer_size <= 0)) {
			error = EINVAL;
		} else {
			int ss, is;

#if 1
			ss = 16;
#else
			ss = channels * precision / 8;
#endif
			is = ip->record.buffer_size -
			    (ip->record.buffer_size % ss);
			if (is < 16)
				is = 16;
			DsToAs(ds_in)->info.buffer_size = is;
		}
	}

	if (!error && set_config) {
		/*
		 * Update the "real" info structure (and others) accordingly
		 */
		ip->play.sample_rate = ip->record.sample_rate = sample_rate;
		ip->play.channels = ip->record.channels = channels;
		ip->play.precision = ip->record.precision = precision;
		ip->play.encoding = ip->record.encoding = encoding;
		mmcodec_set_audio_config(unitp, as, sample_rate, channels,
		    precision, encoding);

		/*
		 * !error means that the change was okayed... but
		 * mmcodec_set_audio_config twiddles with this value, so
		 * if the user specified a new value, insert it here.
		 */
		if (Modify(ip->record.buffer_size)) {
			DsToAs(ds_in)->info.buffer_size =
			    ip->record.buffer_size;
		}

		/*
		 * Don't ack the ioctl until it's actually done; save the
		 * mp on this stream and ack when it finishes.
		 */
		return (AUDRETURN_DELAYED);
	}

	dbri_config_queue(as);

	return (AUDRETURN_CHANGE);
}


/*
 * This routine is called whenever a new packet is added to the cmd chain.
 * It ties in the chip specific message descriptors then tells the chip to go.
 */
static void
dbri_queuecmd(aud_stream_t *as, aud_cmd_t *cmdp)
{
	int pipe;

	ASSERT_ASLOCKED(as);
	ATRACE(dbri_queuecmd, '  as', as);

	/*
	 * Check for invalid pipe before continuing
	 */
	pipe = AsToDs(as)->pipe;
	if (pipe == DBRI_BAD_PIPE) {
		ATRACE(dbri_queuecmd, 'BADP', pipe);
		return;
	}
	ATRACE(dbri_queuecmd, 'pipe', pipe);

	if (as == as->output_as)
		dbri_txqcmd(as, cmdp);
	else if (as == as->input_as)
		dbri_rxqcmd(as, cmdp);

	return;
} /* dbri_queuecmd */


/*
 * dbri_rxqcmd - Fill in a receive md's in the dbri command structure
 */
static void
dbri_rxqcmd(aud_stream_t *as, aud_cmd_t *cmdp)
{
	dbri_cmd_t *dcp;
	dbri_unit_t *unitp = (dbri_unit_t *)as->distate->ddstate;
	int e;

	ATRACE(dbri_rxqcmd, ' cmd', cmdp);
	for (dcp = (dbri_cmd_t *)(void *)cmdp;
	    dcp != NULL;
	    dcp = (dbri_cmd_t *)(void *)dcp->cmd.next) {

		ATRACE(dbri_rxqcmd, ' dcp', dcp);
		ASSERT((dcp->cmd.enddata - dcp->cmd.data) >=
		    as->info.buffer_size);

		/*
		 * Initialize bit fields and pointers
		 */
		dcp->nextio = NULL;
		dcp->words[0] = 0; /* clear out all bits */
		dcp->rxmd.bufp = 0; /* buffer pointer */
		dcp->rxmd.fp = NULL; /* forward md pointer */
		dcp->words[3] = 0; /* clear out all bits */
		dcp->cmd.tracehdr.type = ISDN_PH_DATA_IN;

		/*
		 * Setup for DMA transfers to the buffer from the device
		 */
		ATRACE(dbri_rxqcmd, 'insz', as->info.buffer_size);
		e = ddi_dma_addr_setup(unitp->dip, (struct as *)0,
		    (caddr_t)dcp->cmd.data, as->info.buffer_size,
		    DDI_DMA_READ, DDI_DMA_DONTWAIT, 0,
		    &dbri_dma_limits, &dcp->buf_dma_handle);
		if (e != DDI_DMA_MAPPED) {
			ATRACE(dbri_rxqcmd, '!dma', e);
			/* XXX - mark command as skip or something */
			return;
		}

		e = ddi_dma_htoc(dcp->buf_dma_handle, 0, &dcp->buf_dma_cookie);
		if (e != DDI_SUCCESS) {
			/*
			 * XXX - mark command as skip or something
			 *
			 * XXX - the sync flag below may be expensive and
			 * we are only throwing the buffer away.
			 */
			if (dcp->buf_dma_handle) {
				ddi_dma_free(dcp->buf_dma_handle);
				dcp->buf_dma_handle = 0;
			}
			ATRACE(dbri_rxqcmd, '!h2c', e);
			return;
		}

		dcp->rxmd.bufp = (uchar_t *)dcp->buf_dma_cookie.dmac_address;
		dcp->rxmd.bcnt = dcp->buf_dma_cookie.dmac_size;

		DBRI_SYNC_BUF(dcp, dcp->rxmd.cnt, DDI_DMA_SYNC_FORDEV);

		dcp->rxmd.fint = 1; /* Frame interrupt */

		DBRI_SYNC_MD(unitp, dcp->md, DDI_DMA_SYNC_FORDEV);

		if (AsToDs(as)->cmdptr == NULL) {
			ATRACE(dbri_rxqcmd, 'frst', AsToDs(as)->pipe);
			AsToDs(as)->cmdptr = dcp;
			AsToDs(as)->cmdlast = dcp;
		} else {
			ATRACE(dbri_rxqcmd, 'next', AsToDs(as)->pipe);
			AsToDs(as)->cmdlast->rxmd.fp =
			    DBRI_IOPBIOADDR(unitp, &dcp->rxmd);
			DBRI_SYNC_MD(unitp, AsToDs(as)->cmdlast->md,
			    DDI_DMA_SYNC_FORDEV);

			/*
			 * The dbri_cmd_t is now visible to DBRI.  Append
			 * to end of IO list.
			 */
			AsToDs(as)->cmdlast->nextio = dcp;
			AsToDs(as)->cmdlast = dcp;
		}
	}

	/*
	 * Done start I/O if the stream is paused.  Only issue an SDP if
	 * we have hit an EOL.
	 */
	if ((!as->info.pause) && (AsToDs(as)->reol))
		dbri_start(as);	/* issues SDP with new chain */

	return;
} /* dbri_rxqcmd */


/*
 * dbri_txqcmd - Fill in a transmit md's in the dbri command structure.
 *
 * Currently chucks packets when D-channels are not activated.
 */
static void
dbri_txqcmd(aud_stream_t *as, aud_cmd_t *cmdp)
{
	dbri_unit_t *unitp;
	pipe_tab_t *pipep;
	dbri_cmd_t *dcp;
	dbri_chip_cmd_t cmd;
	struct {
		dbri_cmd_t *head; /* first fragment in packet */
		dbri_cmd_t *tail; /* last fragment in packet */
	} packet;
	int activated;		/* Serial interface state */
	int length;
	enum {NOTSET, IDLE, CONTINUE, START} action;
	int e;
	int samplesize;
#if 0 /* XXX5 */
	extern int Dbri_debug_undr;
#endif

	action = NOTSET;
	packet.head = NULL;
	packet.tail = NULL;

	unitp = (dbri_unit_t *)as->distate->ddstate;

	/*
	 * Each fragment must be a multiple of the sample size in length
	 */
	samplesize = as->info.precision * as->info.channels;

	/*
	 * Determine the state of the serial interface
	 */
	pipep = &unitp->ptab[AsToDs(as)->pipe];
	activated = dbri_chnl_activated(as, pipep->txchan, pipep->rxchan);

	/*
	 * Process a chain of one or more fragments making a single
	 * packet.
	 *
	 * audio_process_output hides zero length fragments that are
	 * part of a non-zero length packet.
	 */
	for (dcp = (dbri_cmd_t *)(void *)cmdp;
	    dcp != NULL;
	    dcp = (dbri_cmd_t *)(void *)dcp->cmd.next) {

		dcp->nextio = NULL;
		dcp->cmd.tracehdr.type = ISDN_PH_DATA_RQ;

		length = dcp->cmd.enddata - dcp->cmd.data;
		ASSERT(length <= DBRI_MAXPACKET);

		/*
		 * For audio streams, If the fragment is not a multiple
		 * of the sample size, shut down the stream.
		 */
		if ((AsToDs(as)->channel == DBRI_AUDIO_OUT) &&
		    (((length * 8) % samplesize) != 0)) {
			ATRACE(dbri_txqcmd, 'ESMP', length);
			dbri_error_msg(as, M_ERROR);
			return;
		}

		if (dcp->cmd.done || dcp->cmd.skip || !activated) {
			ATRACE(dbri_txqcmd, 'DISC', dcp);
			dcp->cmd.done = B_TRUE;
			dcp->cmd.skip = B_TRUE;

			dcp->words[0] = 0; /* Clear bit fields */
			dcp->txmd.bufp = NULL; /* data */
			dcp->txmd.fp = NULL; /* forward md pointer */
			dcp->txmd.status = 0; /* status */
		} else {
			ATRACE(dbri_txqcmd, 'dcp ', dcp);
			/*
			 * This fragment is part of a packet to transmit.
			 */
			dcp->words[0] = 0; /* Clear out bit fields */
			dcp->txmd.fp = NULL; /* forward md pointer */
			dcp->txmd.status = 0; /* status */
			dcp->txmd.idl = 0;
			dcp->txmd.fcnt = 0;

			/*
			 * Setup for DMA transfers to the buffer from the device
			 */
			e = ddi_dma_addr_setup(unitp->dip, (struct as *)0,
			    (caddr_t)dcp->cmd.data, length,
			    DDI_DMA_WRITE, DDI_DMA_DONTWAIT, 0,
			    &dbri_dma_limits, &dcp->buf_dma_handle);
			if (e != 0) {
				/* XXX - mark command as skip or something */
				return;
			}

			e = ddi_dma_htoc(dcp->buf_dma_handle, 0,
			    &dcp->buf_dma_cookie);
			if (e != 0) {
				/*
				 * XXX - mark command as skip or
				 * something
				 *
				 * XXX - the sync flag below may be
				 * expensive and we are only throwing the
				 * buffer away.
				 */
				if (dcp->buf_dma_handle) {
					ddi_dma_free(dcp->buf_dma_handle);
					dcp->buf_dma_handle = 0;
				}
				return;
			}

			dcp->txmd.bufp = (uchar_t *)
			    dcp->buf_dma_cookie.dmac_address;
			dcp->txmd.cnt = dcp->buf_dma_cookie.dmac_size;
			DBRI_SYNC_BUF(dcp, dcp->txmd.cnt, DDI_DMA_SYNC_FORDEV);

			ATRACE(dbri_txqcmd, 'frag',
			    dcp->buf_dma_cookie.dmac_size);

			ASSERT(dcp->cmd.lastfragment != NULL);

			if (&dcp->cmd == dcp->cmd.lastfragment) {
				dcp->txmd.eof = 1;	/* Tag last pkt */
				dcp->txmd.fint = 1;	/* Frame intr */
			}

			/*
			 * Link the fragments together
			 */
			if (packet.head == NULL) {
				packet.head = dcp;
				packet.tail = dcp;
				packet.tail->txmd.fp = 0;
			} else {
				packet.tail->nextio = dcp;
				packet.tail->txmd.fp = (union dbri_md *)
				    DBRI_IOPBIOADDR(unitp, &dcp->txmd);
				packet.tail = dcp;
			}
			DBRI_SYNC_MD(unitp, dcp->md, DDI_DMA_SYNC_FORDEV);
		}
	}

	if (packet.head) {
		if (ISTEDCHANNEL(as)) {
			/*
			 * CCITT Fascicle III.8 - Rec. I.430, p180, 6.1.4
			 *
			 * The priority is set on the first packet fragment.
			 * Always negotiate access.
			 */
			packet.head->txmd.idl = 1;

			/*
			 * Use the correct priority for this SAPI.
			 * SAPI 0, call control, uses Class 1.
			 * All other SAPIs get Class 2.
			 */
			if ((packet.head->cmd.data[0] & 0xfc) == 0)
				packet.head->txmd.fcnt = DBRI_D_CLASS_1;
			else
				packet.head->txmd.fcnt = DBRI_D_CLASS_2;

			DBRI_SYNC_MD(unitp, packet.head->md,
			    DDI_DMA_SYNC_FORDEV);
		} else {
			ASSERT(packet.tail && packet.tail->txmd.eof);
			/*
			 * The "fcnt" field only takes effect in fragments
			 * with eof set and HDLC mode.
			 *
			 * For HDLC mode, send idles between frames.
			 */
			packet.tail->txmd.idl = 1;
			packet.tail->txmd.fcnt = 1;

			DBRI_SYNC_MD(unitp, packet.tail->md,
			    DDI_DMA_SYNC_FORDEV);
		}

		if (AsToDs(as)->cmdptr == NULL) {
			ATRACE(dbri_txqcmd, 'FRST', packet.head);
			AsToDs(as)->cmdptr = packet.head;
			AsToDs(as)->cmdlast = packet.tail;
			action = START;
		} else {
			ATRACE(dbri_txqcmd, 'APND', packet.head);
			ATRACE(dbri_txqcmd, '(to)', AsToDs(as)->cmdlast);
			AsToDs(as)->cmdlast->nextio = packet.head;
			AsToDs(as)->cmdlast->txmd.fp = DBRI_IOPBIOADDR(unitp,
			    &packet.head->txmd);
			DBRI_SYNC_MD(unitp, AsToDs(as)->cmdlast->md,
			    DDI_DMA_SYNC_FORDEV);
			AsToDs(as)->cmdlast = packet.tail;
			action = CONTINUE;
		}
	} else {
		ATRACE(dbri_txqcmd, 'nada', AsToDs(as)->pipe);
		action = IDLE;
	}

	if (as->info.pause)	/* don't start IO if paused */
		action = IDLE;

	/* Give md's to chip to start or continue I/O */
	switch (action) {
	case CONTINUE:
		cmd.opcode = DBRI_CMD_CDP | AsToDs(as)->pipe;
		dbri_command(unitp, cmd); /* issue CDP command */

		as->info.active = B_TRUE;
		ATRACE(dbri_txqcmd, 'cdp ', AsToDs(as)->pipe);

#if 0 /* XXX5 - DEBUG UNDR problems */
		if (Dbri_debug_undr) {
			/*
			 * Dave Parker wants 2 words of RAM dumped starting
			 * from an offset of 2 from the beginning of the
			 * transmit pipe's memory.
			 */
			dbri_pipe_dump(unitp, AsToDs(as)->pipe, 2, 2);
		}
#endif
		break;

	case START:
		dbri_start(as);		/* issues SDP with new chain */
		break;

	case IDLE:
		/*
		 * Ensure that garbage is collected
		 */
		audio_gc_output(as);
		break;

	case NOTSET:
		/* XXX - error! */
		cmn_err(CE_WARN, "dbri: txqcmd with no action given");
		break;
	}

	return;
} /* dbri_txqcmd */


/*
 * dbri_flushas - Flush the device's notion of queued commands.
 * AUD_STOP() mush be called before this routine.
 */
static void
dbri_flushas(aud_stream_t *as)
{
	dbri_cmd_t *dcp;

	ASSERT_ASLOCKED(as);
	ATRACE(dbri_flushas, 'flsh', as);

	/*
	 * XXX - This delay is bogus and needs to be reworked but makes
	 * things a little safer for now. It's purpose is to insure that
	 * all SBus accesses by the chip are complete *BEFORE* freeing up
	 * memory.
	 */
	drv_usecwait(250);

	for (dcp = AsToDs(as)->cmdptr; dcp != NULL; dcp = dcp->nextio) {
		if (dcp->buf_dma_handle) {
			ddi_dma_free(dcp->buf_dma_handle);
			dcp->buf_dma_handle = 0;
		}
	}

	AsToDs(as)->cmdptr = NULL;
	AsToDs(as)->cmdlast = NULL;

	return;
} /* dbri_flushas */


/*
 * dbri_loopback - Set up a loopback (flag = 0) or clear loopback
 * (flag = 1).
 */
static boolean_t
dbri_loopback(aud_stream_t *as, isdn_loopback_request_t *lr, int flag)
{
	dbri_unit_t *unitp;
	serial_status_t *serialp;
	dbri_chip_cmd_t cmd;
	int lb_bits;		/* loopback bits for NT or TE channel */

	ASSERT_ASLOCKED(as);

	unitp = (dbri_unit_t *)as->distate->ddstate;
	serialp = &unitp->ser_sts;
	lb_bits = 0;

	/*
	 * The request must occur on a D channel on either the NT or the
	 * TE interface.
	 */
	if (!ISTEDCHANNEL(as) && !ISNTDCHANNEL(as))
		return (B_FALSE);

	/*
	 * Check for a request that specifies channels we are not
	 * supporting.
	 */
	if (lr->channels &
	    ~(ISDN_LOOPBACK_D | ISDN_LOOPBACK_B1 | ISDN_LOOPBACK_B2))
		return (B_FALSE);

	/*
	 * Make a mask for the proper loopback bits in the NT/TE command
	 */
	if (lr->channels & (int)ISDN_LOOPBACK_D)
		lb_bits |= DBRI_NTE_LLB_D;
	if (lr->channels & (int)ISDN_LOOPBACK_B1)
		lb_bits |= DBRI_NTE_LLB_B1;
	if (lr->channels & (int)ISDN_LOOPBACK_B2)
		lb_bits |= DBRI_NTE_LLB_B2;

	switch (lr->type) {
	case ISDN_LOOPBACK_LOCAL:
		/* Bits are already okay, don't move them */
		break;

	case ISDN_LOOPBACK_REMOTE:
		/* Shift bits over 3 positions to get Remote mask */
		lb_bits <<= 3;
		break;

	default:
		return (B_FALSE);
	}

	/*
	 * Build a DBRI TE or NT command and execute it.
	 */
	if (ISTEDCHANNEL(as)) {
		if (flag)
			serialp->te_cmd &= ~(lb_bits);
		else
			serialp->te_cmd |= lb_bits;
		cmd.opcode = serialp->te_cmd;
	} else if (ISNTDCHANNEL(as)) {
		if (flag)
			serialp->nt_cmd &= ~(lb_bits);
		else
			serialp->nt_cmd |= lb_bits;
		cmd.opcode = serialp->nt_cmd;
	} else {
		return (B_FALSE);
	}
	dbri_command(unitp, cmd);

	return (B_TRUE);
} /* dbri_loopback */


/*
 * dbri_minortoas - Search channel table for a match on the minor device
 * number then grab the audio stream from that channel.
 */
static aud_stream_t *
dbri_minortoas(dbri_unit_t *unitp, int minordev)
{
	int i;

	ASSERT_UNITLOCKED(unitp);

	for (i = 0; i < Dbri_nstreams; i++) {
		if (Dbri_chantab[i].minordev == minordev)
			break;
	}
	if (i == Dbri_nstreams)
		return (NULL);

	return (&unitp->ioc[i].as);
} /* dbri_minortoas */
