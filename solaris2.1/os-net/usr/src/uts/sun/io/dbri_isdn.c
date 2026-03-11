/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)dbri_isdn.c	1.18	92/08/26 SMI"

/*
 * DBRI ISDN related routines
 */

#include <sys/types.h>
#include <sys/machtypes.h>
#include <sys/ioccom.h>
#include <sys/systm.h>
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
static void dbri_exit_f3(dbri_unit_t *);
static void dbri_exit_g1(dbri_unit_t *);


/*
 * dbri_te_timer - Expiry of T3.
 */
static void
dbri_te_timer(caddr_t arg)
{
	aud_stream_t *as = (aud_stream_t *)(void *)arg;
	dbri_unit_t *unitp;
	serial_status_t *serialp;

	if (as == NULL)
		return;

	LOCK_AS(as);
	ATRACE(dbri_te_timer, '  as', as);

	/* Don't do anything if H/W not connected */
	if (!ISHWCONNECTED(as))
		goto done;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	serialp = &unitp->ser_sts;

	switch (serialp->te_sbri.tss) {
	case DBRI_TEINFO3_F6:
		if (AsToDs(as)->i_var.asmb == ISDN_PARAM_TE_ASMB_CTS2) {
			/*
			 * XXX - France Telecom wants us to remain in F5
			 * after T3!
			 */
			dbri_primitive_mph_di(as);
			dbri_primitive_ph_di(as);
			goto done;
		}

		/*
		 * CCITT says to go to state F3 and send PH_DI and MPH_DI
		 */
		break;

	case DBRI_TEINFO0_F1:	/* CCITT: "impossible", it happens in DBRI */
	case DBRI_TEINFO0_F3:	/* no effect */
	case DBRI_TEINFO3_F7:	/* no effect */
		goto done;	/* Sending data */

	case DBRI_TEINFO0_F8:	/* blue book says "no effect", FT disagrees */
		/*
		 * In CTS2, if activation has not been achieved since
		 * F3->F6 or F3->F4, then go to F3 and emit PH-DI and
		 * MPH-DI.
		 *
		 * In I.430 and in CTS2 when activation has been
		 * achieved, then stay in F8.
		 */
		if ((AsToDs(as)->i_var.asmb != ISDN_PARAM_TE_ASMB_CTS2) ||
		    (AsToDs(as)->i_info.activation == ISDN_ACTIVATED))
			goto done;

		/*
		 * go to state F3
		 */
		break;

	default:
		break;
	}

	serialp->te_sbri.tss = DBRI_TEINFO0_F3;
	AsToDs(as)->i_info.activation = ISDN_DEACTIVATED;

	/*
	 * Force DBRI's TE state machine into F3 by resetting the TE
	 * activation bit and then setting.
	 *
	 * NB: Given DBRI's implementation, DBRI will report a transition
	 * to F1. This transition is to be interpreted as a transition to
	 * F3.
	 */
	dbri_disable_te(unitp);
	dbri_hold_f3(unitp);

	/* XXX - Stoltz bets that 2 frame times must go by */
	drv_usecwait(250);

	dbri_enable_te(unitp);

	dbri_primitive_mph_di(as);
	dbri_bri_down(unitp, ISDN_TYPE_TE);
	dbri_primitive_mph_di(as);
	dbri_primitive_ph_di(as);

done:
	UNLOCK_AS(as);

	return;
} /* dbri_te_timer */


/*
 * dbri_nt_timer - doubles up for both T1 and T2 timer expirations.  This
 * assumes that both timers cannot be operating simultaneously. If this
 * is not the case there must be two separate functions to deactivate the
 * NT interface.
 */
void
dbri_nt_timer(caddr_t arg)
{
	aud_stream_t *as = (aud_stream_t *)(void *)arg;
	dbri_unit_t *unitp;
	serial_status_t *serialp;

	if (as == NULL)
		return;

	LOCK_AS(as);
	ATRACE(dbri_nt_timer, '  as', as);

	if (!ISHWCONNECTED(as))
		goto done;

	unitp = (dbri_unit_t *)as->distate->ddstate;
	serialp = &unitp->ser_sts;

	if (serialp->nt_sbri.tss == DBRI_NTINFO4_G3) {
		/* If T101 or T102 expire in G3, then ignore them */
		goto done;

	} else if (serialp->nt_sbri.tss == DBRI_NTINFO2_G2) {
		/*
		 * This is T1 expiry, goto G4
		 */
		unitp->ser_sts.nt_sbri.tss = DBRI_NTINFO0_G4;
		AsToDs(as)->i_info.activation = ISDN_DEACTIVATE_REQ;

		dbri_disable_nt(unitp);
		dbri_bri_down(unitp, ISDN_TYPE_NT);
		dbri_hold_g1(unitp);

		dbri_primitive_ph_di(as);

		if (unitp->nttimer_id)
			untimeout(unitp->nttimer_id); /* XXX */
		unitp->nttimer_id = timeout(dbri_nt_timer, (caddr_t)as,
		    TICKS(AsToDs(as)->i_var.t102));

	} else if ((unitp->ser_sts.nt_sbri.tss == DBRI_NTINFO0_G4) ||
	    (AsToDs(as)->i_info.activation == ISDN_DEACTIVATE_REQ)) {
		/*
		 * This is T2 expiry in G4, goto G1.
		 */
		AsToDs(as)->i_info.activation = ISDN_DEACTIVATED;

		/*
		 * Since the hardware does not have a real G4, make sure
		 * that the serial status is correct.
		 */
		unitp->ser_sts.nt_sbri.tss = DBRI_NTINFO0_G1;

		/*
		 * Remote TE can successfully request activation now.
		 */
		dbri_enable_nt(unitp);

	} else {
		/*
		 * T2 expires in G1.
		 *
		 * XXX - If we get here then a bug has to be fixed.
		 * Since both timers above leave the interface ON,
		 * make sure that it is on now.
		 */
		dbri_enable_nt(unitp);
		cmn_err(CE_WARN, "dbri: timer bogosity!");
	}

done:
	UNLOCK_AS(as);

	return;
} /* dbri_nt_timer */


/*
 * dbri_te_unplug - adjusts the state of the isdnstate variable to
 * reflect an unplugged condition as well as conditionally signals the
 * user program and disables the "permit-activation" bit if this has not
 * been previously done.
 */
void
dbri_te_unplug(dbri_unit_t *unitp)
{
	pipe_tab_t *pipep;
	aud_stream_t *as;

	pipep = &unitp->ptab[DBRI_PIPE_TE_D_IN];

	/*
	 * XXX - Need to have semaphore valid variable to check if
	 * structure is valid.
	 */
	if (pipep->as == NULL)
		return;

	as = pipep->as->output_as;		/* get control as */
	ATRACE(dbri_te_unplug, '  as', as);

	if (unitp->tetimer_id) {
		untimeout(unitp->tetimer_id);
		unitp->tetimer_id = 0;
	}

	if (AsToDs(as)->i_info.activation != ISDN_UNPLUGGED) {
		/*
		 * Only signal upper layer when there is a change from
		 * active to not active.
		 */
		audio_sendsig(as);	/* XXX - done during close, bogus */
	}
	AsToDs(as)->i_info.activation = ISDN_UNPLUGGED;

	dbri_hold_f3(unitp);

	return;
} /* dbri_te_unplug */


/*
 * dbri_ph_activate_req - Activate TE
 */
void
dbri_te_ph_activate_req(aud_stream_t *as)
{
	dbri_unit_t *unitp = (dbri_unit_t *)as->distate->ddstate;
	aud_stream_t *tas;
	audtrace_hdr_t th;

	ASSERT_UNITLOCKED(unitp);
	as = as->output_as;	/* Use D-Channel */
	ATRACE(dbri_te_ph_activate_req, '  as', as);

	tas = &unitp->ioc[DBRI_TE_D_OUT].as;
	th.type = ISDN_PH_AR;
	th.seq = tas->control_as->sequence++;
	audio_trace_hdr(tas->control_as, &th);

	if ((AsToDs(as)->i_info.activation != ISDN_ACTIVATED) &&
	    (AsToDs(as)->i_info.activation != ISDN_ACTIVATE_REQ)) {
		/*
		 * Activate TE interface
		 *
		 * XXX - Should not do anything unless in F3
		 */
		dbri_exit_f3(unitp);

		AsToDs(as)->i_info.activation = ISDN_ACTIVATE_REQ;

		if (unitp->tetimer_id)
			untimeout(unitp->tetimer_id);
		unitp->tetimer_id = timeout(dbri_te_timer, (caddr_t)as,
		    TICKS(AsToDs(as)->i_var.t103));
	}

	return;
}


/*
 * Activate NT interface
 */
void
dbri_nt_ph_activate_req(aud_stream_t *as)
{
	dbri_unit_t *unitp = (dbri_unit_t *)as->distate->ddstate;
	audtrace_hdr_t th;
	aud_stream_t *tas;

	ASSERT_UNITLOCKED(unitp);
	as = as->output_as;	/* Use D-channel */
	ATRACE(dbri_nt_ph_activate_req, '  as', as);

	if ((unitp->ser_sts.nt_sbri.tss == DBRI_NTINFO2_G2) ||
	    (unitp->ser_sts.nt_sbri.tss == DBRI_NTINFO4_G3)) {
		ATRACE(dbri_nt_ph_activate_req, 'noop',
		    unitp->ser_sts.nt_sbri.tss);
		return;
	}

	tas = &unitp->ioc[DBRI_NT_D_OUT].as;
	th.type = ISDN_PH_AR;
	th.seq = tas->control_as->sequence++;
	audio_trace_hdr(tas->control_as, &th);

	dbri_exit_g1(unitp);

	if (unitp->nttimer_id)
		untimeout(unitp->nttimer_id);
	unitp->nttimer_id = timeout(dbri_nt_timer, (caddr_t)as,
	    TICKS(AsToDs(as)->i_var.t101));

	return;
}


/*
 * dbri_nt_mph_deactivate_req - Deactivate NT
 */
void
dbri_nt_mph_deactivate_req(aud_stream_t *as)
{
	dbri_unit_t *unitp = (dbri_unit_t *)as->distate->ddstate;

	ASSERT_UNITLOCKED(unitp);
	as = as->output_as;	/* Use D-channel */
	ATRACE(dbri_nt_mph_deactivate_req, '  as', as);

	if ((unitp->ser_sts.nt_sbri.tss == DBRI_NTINFO0_G1) ||
	    (unitp->ser_sts.nt_sbri.tss == DBRI_NTINFO0_G4)) {
		ATRACE(dbri_nt_mph_deactivate_req, 'noop',
		    unitp->ser_sts.nt_sbri.tss);
		return;
	}

	/*
	 * Either pending activation or activated.  Begin
	 * deactivation sequence.
	 */
	dbri_disable_nt(unitp);
	dbri_hold_g1(unitp);
	dbri_enable_nt(unitp);

	unitp->ser_sts.nt_sbri.tss = DBRI_NTINFO0_G4;
	AsToDs(as)->i_info.activation = ISDN_DEACTIVATE_REQ;
	dbri_primitive_ph_di(as);

	if (unitp->nttimer_id)
		untimeout(unitp->nttimer_id);
	unitp->nttimer_id = timeout(dbri_nt_timer, (caddr_t)as,
	    TICKS(AsToDs(as)->i_var.t102));

	return;
}


/*
 * TE sends:	ISDN_PH_AI, ISDN_PH_DI, ISDN_MPH_AI, ISDN_MPH_DI, ISDN_MPH_EI1,
 * 		ISDN_MPH_EI2, ISDN_MPH_II_C, ISDN_MPH_II_D
 * NT sends:	ISDN_PH_AI, ISDN_PH_DI, ISDN_MPH_AI, ISDN_MPH_DI, MPH_EI
 */

/*
 * Send a CCITT PH or MPH indication upstream.
 */
static void
dbri_send_primitive(aud_stream_t *as, isdn_message_type_t message)
{
	dbri_stream_t *ds = AsToDs(as);
	isdn_message_t *ip;
	mblk_t *mp;
	audtrace_hdr_t th;

	ATRACE(dbri_send_primitive, '  as', as);

	th.seq = as->control_as->sequence++;
	th.type = message;
	audio_trace_hdr(as->control_as, &th);

	as = as->control_as;

	if (as == NULL || !as->info.open || as->readq == NULL)
		return;

	if ((mp = allocb(sizeof (isdn_message_t), BPRI_HI)) == NULL)
		return;

	mp->b_datap->db_type = M_PROTO;
	ip = (isdn_message_t *)(void *)mp->b_wptr;
	mp->b_wptr += sizeof (*ip);

	bzero((caddr_t)ip, sizeof (*ip));
	ip->magic = ISDN_PROTO_MAGIC;
	ip->type = ds->i_info.type;
	ip->message = message;

#if defined(AUDIOTRACE)
	if (mp->b_datap->db_type == M_PCSIG) {
		if (*mp->b_rptr == SIGTSTP) {
			cmn_err(CE_WARN,
"dbri_send_primitive somehow sent SIGTSTP upstream");
		}
	}
#endif /* XXX - debugging */

	putnext(as->readq, mp);

	return;
}


/*
 * MPH-ACTIVATE Indication
 */
void
dbri_primitive_mph_ai(aud_stream_t *as)
{
	ATRACE(dbri_primitive_mph_ai, '  as', as);
	++AsToDs(as)->i_info.mph_ai;
	dbri_send_primitive(as, ISDN_MPH_AI);
	return;
}


/*
 * MPH-DEACTIVATE Indication
 */
void
dbri_primitive_mph_di(aud_stream_t *as)
{
	ATRACE(dbri_primitive_mph_di, '  as', as);
	++AsToDs(as)->i_info.mph_di;
	dbri_send_primitive(as, ISDN_MPH_DI);
	return;
}


void
dbri_primitive_mph_ei1(aud_stream_t *as)
{
	ATRACE(dbri_primitive_mph_ei1, '  as', as);
	++AsToDs(as)->i_info.mph_ei1;
	dbri_send_primitive(as, ISDN_MPH_EI1);
	return;
}


void
dbri_primitive_mph_ei2(aud_stream_t *as)
{
	ATRACE(dbri_primitive_mph_ei2, '  as', as);
	++AsToDs(as)->i_info.mph_ei2;
	dbri_send_primitive(as, ISDN_MPH_EI2);
	return;
}


void
dbri_primitive_mph_ii_c(aud_stream_t *as)
{
	ATRACE(dbri_primitive_mph_ii_c, '  as', as);
	++AsToDs(as)->i_info.mph_ii_c;
	dbri_send_primitive(as, ISDN_MPH_II_C);
	return;
}


void
dbri_primitive_mph_ii_d(aud_stream_t *as)
{
	ATRACE(dbri_primitive_mph_ii_d, '  as', as);
	++AsToDs(as)->i_info.mph_ii_d;
	dbri_send_primitive(as, ISDN_MPH_II_D);
	return;
}


void
dbri_primitive_ph_ai(aud_stream_t *as)
{
	ATRACE(dbri_primitive_ph_ai, '  as', as);
	++AsToDs(as)->i_info.ph_ai;
	dbri_send_primitive(as, ISDN_PH_AI);
	return;
}


void
dbri_primitive_ph_di(aud_stream_t *as)
{
	ATRACE(dbri_primitive_ph_di, '  as', as);
	++AsToDs(as)->i_info.ph_di;
	dbri_send_primitive(as, ISDN_PH_DI);
	return;
}


void
dbri_hold_f3(dbri_unit_t *unitp)
{
	serial_status_t	*serialp;
	dbri_chip_cmd_t	cmd;

	ASSERT_UNITLOCKED(unitp);
	ATRACE(dbri_hold_f3, 'unit', unitp);

	serialp = &unitp->ser_sts;
	if (!(serialp->te_cmd & DBRI_NTE_ACT))
		return;

	serialp->te_cmd &= ~(DBRI_NTE_ACT|DBRI_NTE_IRM_STATUS);

	cmd.opcode = serialp->te_cmd; /* NT command */
	dbri_command(unitp, cmd);

	/*
	 * XXX - Must ensure that the command has been processed
	 */
	cmd.opcode = DBRI_CMD_REX | DBRI_CMDI |
	    ((unitp->instance & 0x3f) << 10) | 1;
	dbri_command(unitp, cmd);

	return;
}


static void
dbri_exit_f3(dbri_unit_t *unitp)
{
	serial_status_t	*serialp;
	dbri_chip_cmd_t	cmd;

	ASSERT_UNITLOCKED(unitp);
	ATRACE(dbri_exit_f3, 'unit', unitp);

	serialp = &unitp->ser_sts;
	if (serialp->te_cmd & DBRI_NTE_ACT)
		return;

	serialp->te_cmd |= DBRI_NTE_ACT;
	serialp->te_cmd &= ~DBRI_NTE_IRM_STATUS;

	cmd.opcode = serialp->te_cmd; 		/* NT command */
	dbri_command(unitp, cmd);

	/*
	 * XXX - Must ensure that the command has been processed
	 */
	cmd.opcode = DBRI_CMD_REX | DBRI_CMDI |
	    ((unitp->instance & 0x3f) << 10) | 2;
	dbri_command(unitp, cmd);

	return;
}


void
dbri_hold_g1(dbri_unit_t *unitp)
{
	serial_status_t	*serialp;
	dbri_chip_cmd_t	cmd;

	ASSERT_UNITLOCKED(unitp);
	ATRACE(dbri_hold_g1, 'unit', unitp);

	serialp = &unitp->ser_sts;
	if ((serialp->nt_cmd & DBRI_NTE_ACT) == 0)
		return;

	serialp->nt_cmd &= ~(DBRI_NTE_ACT|DBRI_NTE_IRM_STATUS);

	cmd.opcode = serialp->nt_cmd; 		/* NT command */
	dbri_command(unitp, cmd);

	/*
	 * XXX - Must ensure that the command has been processed
	 */
	cmd.opcode = DBRI_CMD_REX | DBRI_CMDI |
	    ((unitp->instance & 0x3f) << 10) | 3;
	dbri_command(unitp, cmd);

	return;
}


static void
dbri_exit_g1(dbri_unit_t *unitp)
{
	serial_status_t	*serialp;
	dbri_chip_cmd_t	cmd;

	ASSERT_UNITLOCKED(unitp);
	ATRACE(dbri_exit_g1, 'unit', unitp);

	serialp = &unitp->ser_sts;
	if (serialp->nt_cmd & DBRI_NTE_ACT)
		return;

	serialp->nt_cmd |= DBRI_NTE_ACT;
	serialp->nt_cmd &= ~DBRI_NTE_IRM_STATUS;

	cmd.opcode = serialp->nt_cmd; 		/* NT command */
	dbri_command(unitp, cmd);

	/*
	 * XXX - Must ensure that the command has been processed
	 */
	cmd.opcode = DBRI_CMD_REX | DBRI_CMDI |
	    ((unitp->instance & 0x3f) << 10) | 4;
	dbri_command(unitp, cmd);

	return;
}


#define	IOCEQ(X)  (as == unitp->ioc[(X)].as.output_as)
#define	IOCEQMGT(X)  (as == unitp->ioc[(X)].as.control_as)

/*
 * dbri_isdn_set_param - handles the ISDN_PARAM_SET ioctl
 */
/*ARGSUSED*/
aud_return_t
dbri_isdn_set_param(aud_stream_t *as, isdn_param_t *iphp,
    queue_t *q, mblk_t *mp, long state)
{
	dbri_unit_t *unitp;
	dbri_stream_t *ds;
	aud_return_t change;

	ASSERT(state != 0);

	unitp = (dbri_unit_t *)as->distate->ddstate;
	change = AUDRETURN_NOCHANGE;

	switch (iphp->tag) {
	case ISDN_PARAM_NT_T101:
		if (IOCEQ(DBRI_NT_D_OUT) || IOCEQMGT(DBRI_NTMGT)) {
			AsToDs(as)->i_var.t101 = iphp->value.ms;
			audio_ack(q, mp, 0);
			change = AUDRETURN_CHANGE;
		} else {
			audio_ack(q, mp, EINVAL);
		}
		break;

	case ISDN_PARAM_NT_T102:
		if (IOCEQ(DBRI_NT_D_OUT) || IOCEQMGT(DBRI_NTMGT)) {
			AsToDs(as)->i_var.t102 = iphp->value.ms;
			audio_ack(q, mp, 0);
			change = AUDRETURN_CHANGE;
		} else {
			audio_ack(q, mp, EINVAL);
		}
		break;

	case ISDN_PARAM_TE_T103:
		if (IOCEQ(DBRI_TE_D_OUT) || IOCEQMGT(DBRI_TEMGT)) {
			AsToDs(as)->i_var.t103 = iphp->value.ms;
			audio_ack(q, mp, 0);
			change = AUDRETURN_CHANGE;
		} else {
			audio_ack(q, mp, EINVAL);
		}
		break;

	case ISDN_PARAM_TE_T104:
		if (IOCEQ(DBRI_TE_D_OUT) || IOCEQMGT(DBRI_TEMGT)) {
			AsToDs(as)->i_var.t104 = iphp->value.ms;
			audio_ack(q, mp, 0);
			change = AUDRETURN_CHANGE;
		} else {
			audio_ack(q, mp, EINVAL);
		}
		break;

	case ISDN_PARAM_MAINT:
		if (IOCEQMGT(DBRI_TEMGT))
			as = unitp->ioc[DBRI_TE_D_OUT].as.output_as;
		else if (IOCEQMGT(DBRI_NTMGT))
			as = unitp->ioc[DBRI_NT_D_OUT].as.output_as;
		else {
			audio_ack(q, mp, EINVAL);
			break;
		}

		ds = AsToDs(as);

		switch (iphp->value.maint) {
		case ISDN_PARAM_MAINT_OFF:
		case ISDN_PARAM_MAINT_ECHO:
		case ISDN_PARAM_MAINT_ON:
			ds->i_var.maint = iphp->value.maint;
			audio_ack(q, mp, 0);
			change = AUDRETURN_CHANGE; /* XXX - need signal? */
			break;

		default:
			audio_ack(q, mp, EINVAL);
			break;
		}
		break;

	case ISDN_PARAM_ASMB:
		/*
		 * If optional behaviours are allowed for the NT side,
		 * then add more conditionals here.
		 */

		if (!IOCEQMGT(DBRI_TEMGT)) {
			audio_ack(q, mp, EINVAL);
			break;
		}

		ds = AsToDs(unitp->ioc[DBRI_TE_D_OUT].as.output_as);

		switch (iphp->value.asmb) {
		case ISDN_PARAM_TE_ASMB_CCITT88:
		case ISDN_PARAM_TE_ASMB_CTS2:
			ds->i_var.asmb = iphp->value.asmb;
			audio_ack(q, mp, 0);
			change = AUDRETURN_CHANGE;
			break;

		default:
			audio_ack(q, mp, EINVAL);
			break;
		}
		break;

	case ISDN_PARAM_POWER:
		if (!IOCEQMGT(DBRI_TEMGT) && !IOCEQMGT(DBRI_NTMGT)) {
			audio_ack(q, mp, EINVAL);
			break;
		}

		ds = AsToDs(as);
		if (IOCEQMGT(DBRI_TEMGT))
			ds = AsToDs(unitp->ioc[DBRI_TE_D_OUT].as.output_as);
		else
			ds = AsToDs(unitp->ioc[DBRI_NT_D_OUT].as.output_as);

			switch (iphp->value.asmb) {
		case ISDN_PARAM_POWER_OFF:
		case ISDN_PARAM_POWER_ON:
			if (ds->i_var.power != iphp->value.flag) {
				(void) dbri_power(ds, iphp->value.flag);
				change = AUDRETURN_CHANGE;
				audio_ack(q, mp, 0);
			}
			break;

		default:
			audio_ack(q, mp, EINVAL);
			break;
		}
		break;

	case ISDN_PARAM_PAUSE:
		/*
		 * XXX - Do B1 and B1_56 point to the same place?
		 */
		switch (iphp->value.pause.port) {
		case ISDN_NT_B1:
		case ISDN_NT_B2:
		case ISDN_NT_H:
			if (!IOCEQMGT(DBRI_DBRIMGT) && !IOCEQMGT(DBRI_NTMGT)) {
				as = NULL;
			} else {
				as = unitp->ioc[iphp->value.pause.port]
				    .as.output_as;
			}
			break;

		case ISDN_TE_B1:
		case ISDN_TE_B2:
		case ISDN_TE_H:
			if (!IOCEQMGT(DBRI_DBRIMGT) && !IOCEQMGT(DBRI_TEMGT)) {
				as = NULL;
			} else {
				as = unitp->ioc[iphp->value.pause.port]
				    .as.output_as;
			}
			break;

		default:
			as = NULL;
		}

		if (as == NULL) {
			audio_ack(q, mp, EINVAL);
			break;
		}

		if (iphp->value.pause.paused) {
			audio_pause_record(as);
			audio_pause_play(as);
		} else {
			audio_resume_record(as);
			audio_resume_play(as);
		}
		break;

	default:
		audio_ack(q, mp, EINVAL);
		break;
	} /* switch on parameter tag */

	return (change);
}


/*
 * dbri_isdn_get_param - handles the ISDN_PARAM_GET ioctl
 */
aud_return_t
dbri_isdn_get_param(aud_stream_t *as, isdn_param_t *iphp,
    queue_t *q, mblk_t *mp, long state)
{
	dbri_unit_t *unitp;
	dbri_stream_t *ds;

	ASSERT(state != 0);

	unitp = (dbri_unit_t *)as->distate->ddstate;

	switch (iphp->tag) {
	case ISDN_PARAM_NT_T101:
		if (IOCEQ(DBRI_NT_D_OUT) || IOCEQMGT(DBRI_NTMGT)) {
			/* XXX - Get value from D-channel */
			iphp->value.ms = AsToDs(as)->i_var.t101;
		} else {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}
		break;

	case ISDN_PARAM_NT_T102:
		if (IOCEQ(DBRI_NT_D_OUT) || IOCEQMGT(DBRI_NTMGT)) {
			/* XXX - Get value from D-channel */
			iphp->value.ms = AsToDs(as)->i_var.t102;
		} else {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}
		break;

	case ISDN_PARAM_TE_T103:
		if (IOCEQ(DBRI_TE_D_OUT) || IOCEQMGT(DBRI_TEMGT)) {
			/* XXX - Get value from D-channel */
			iphp->value.ms = AsToDs(as)->i_var.t103;
		} else {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}
		break;

	case ISDN_PARAM_TE_T104:
		if (IOCEQ(DBRI_TE_D_OUT) || IOCEQMGT(DBRI_TEMGT)) {
			/* XXX - Get value from D-channel */
			iphp->value.ms = AsToDs(as)->i_var.t104;
		} else {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}
		break;

	case ISDN_PARAM_MAINT:
		if (IOCEQMGT(DBRI_TEMGT) || IOCEQMGT(DBRI_NTMGT)) {
			if (IOCEQMGT(DBRI_TEMGT))
				as = unitp->ioc[DBRI_TE_D_OUT].as.output_as;
			else if (IOCEQMGT(DBRI_NTMGT))
				as = unitp->ioc[DBRI_NT_D_OUT].as.output_as;
			ds = AsToDs(as);
			iphp->value.maint = ds->i_var.maint;
		} else {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}
		break;

	case ISDN_PARAM_ASMB:
		if (!IOCEQMGT(DBRI_TEMGT)) {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}

		ds = AsToDs(unitp->ioc[DBRI_TE_D_OUT].as.output_as);
		iphp->value.asmb = ds->i_var.asmb;
		break;

	case ISDN_PARAM_POWER:
		if (!IOCEQMGT(DBRI_TEMGT) && !IOCEQMGT(DBRI_NTMGT)) {
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}

		ds = AsToDs(as);
		if (IOCEQMGT(DBRI_TEMGT))
			as = unitp->ioc[DBRI_TE_D_OUT].as.output_as;
		else if (IOCEQMGT(DBRI_NTMGT))
			as = unitp->ioc[DBRI_NT_D_OUT].as.output_as;
		iphp->value.flag = ds->i_var.power;
		break;

	case ISDN_PARAM_PAUSE:
		switch (iphp->value.pause.port) {
		case ISDN_NT_B1:
		case ISDN_NT_B2:
		case ISDN_NT_H:
			if (IOCEQMGT(DBRI_DBRIMGT) || IOCEQMGT(DBRI_NTMGT)) {
				as = unitp->ioc[iphp->value.pause.port]
				    .as.output_as;
			} else {
				audio_ack(q, mp, EINVAL);
				return (AUDRETURN_NOCHANGE);
			}
			break;

		case ISDN_TE_B1:
		case ISDN_TE_B2:
		case ISDN_TE_H:
			if (IOCEQMGT(DBRI_DBRIMGT) || IOCEQMGT(DBRI_TEMGT)) {
				as = unitp->ioc[iphp->value.pause.port]
				    .as.output_as;
			} else {
				audio_ack(q, mp, EINVAL);
				return (AUDRETURN_NOCHANGE);
			}
			break;

		default:
			audio_ack(q, mp, EINVAL);
			return (AUDRETURN_NOCHANGE);
		}

		/* XXX */
		if (as->output_as->info.pause != as->input_as->info.pause)
			cmn_err(CE_WARN, "ISDN pause play != record");

		iphp->value.pause.paused = as->info.pause;
		break;

	default:
		audio_ack(q, mp, EINVAL);
		return (AUDRETURN_NOCHANGE);
	} /* switch on parameter tag */

	/*
	 * If we get here, there was not an error, so we have to
	 * copyout the data.
	 */
	audio_copyout(q, mp, (caddr_t)state, sizeof (isdn_param_t));

	return (AUDRETURN_NOCHANGE);
}

#undef IOCEQ
