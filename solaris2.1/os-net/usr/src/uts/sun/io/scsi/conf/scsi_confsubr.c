/*
 * Copyright (c) 1988-1991, Sun Microsystems, Inc.
 */

/*
 *	Utility SCSI configuration routines
 */

#pragma ident	"@(#)scsi_confsubr.c	1.19	92/08/19 SMI"

#include <sys/scsi/scsi.h>

kmutex_t scsi_rmutex;

#ifndef	BUILD_STATIC
#include <sys/modctl.h>

extern struct mod_ops mod_miscops;

static struct modlmisc modlmisc = {
	&mod_miscops,	/* Type of module */
	"SCSI Bus Utility Routines"
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlmisc, NULL
};

#ifndef lint
static int module_keepcnt = 1;	/* not unloadable */
#endif /* lint */

_init()
{
	mutex_init (&scsi_rmutex, "SCSI Resource Mutex",
	    MUTEX_DRIVER, (void *) -1);
	return (mod_install(&modlinkage));
}

/*
 * there is no _fini() routine because this module is never unloaded
 */

_info(modinfop)
struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#else
#error	This will not work for !BUILD_STATIC
#endif	/* BUILD_STATIC */


/*
 *
 * SCSI slave probe routine - provided as a service to target drivers
 *
 * Mostly attempts to allocate and fill devp inquiry data..
 */

#define	WRAPBUFFER(bp, addr, count, flag)	{\
		bzero((caddr_t)(bp), sizeof (struct buf)); \
		(bp)->b_un.b_addr = (caddr_t) addr; \
		(bp)->b_bcount = (count); \
		(bp)->b_flags = (flag); \
	}

#define	ROUTE	(&devp->sd_address)

int
scsi_slave(register struct scsi_device *devp, int (*callback)())
{
	register struct scsi_pkt *pkt = 0, *rqpkt = 0;
	auto u_long rqs = 0;
	register int rval = SCSIPROBE_NOMEM;
	auto struct buf local;

	if (devp->sd_inq == (struct scsi_inquiry *) 0) {
		(void) ddi_iopb_alloc(devp->sd_dev, (ddi_dma_lim_t *) 0,
		    (u_int) SUN_INQSIZE, (caddr_t *) &devp->sd_inq);
		if (devp->sd_inq == (struct scsi_inquiry *) 0)
			goto out;
	}

	if (!(pkt = scsi_pktalloc(ROUTE, CDB_GROUP0, 1, callback))) {
		goto out;
	}
	/*
	 * the first test unit ready will tell us whether a target
	 * responded and if there was one, it will clear the unit attention
	 * condition
	 */
	makecom_g0(pkt, devp, FLAG_NOINTR|FLAG_NOPARITY,
	    SCMD_TEST_UNIT_READY, 0, 0);
	if (scsi_poll(pkt) < 0) {
		if (pkt->pkt_reason == CMD_INCOMPLETE)
			rval = SCSIPROBE_NORESP;
		else
			rval = SCSIPROBE_FAILURE;
		goto out;
	}

	/*
	 * the second test unit ready, allows the host adapter to negotiate
	 * synchronous transfer period and offset
	 */
	if (scsi_poll(pkt) < 0) {
		if (pkt->pkt_reason == CMD_INCOMPLETE)
			rval = SCSIPROBE_NORESP;
		else
			rval = SCSIPROBE_FAILURE;
		goto out;
	}

	if (ddi_iopb_alloc(devp->sd_dev, (ddi_dma_lim_t *) 0,
	    (u_int) SENSE_LENGTH, (caddr_t *) &rqs)) {
		goto out;
	}
	WRAPBUFFER(&local, rqs, SENSE_LENGTH, B_READ);
	rqpkt = scsi_resalloc(ROUTE, CDB_GROUP0, 1, (opaque_t)&local, callback);
	if (!rqpkt) {
		goto out;
	}
	makecom_g0(rqpkt, devp, FLAG_NOINTR|FLAG_NOPARITY,
	    SCMD_REQUEST_SENSE, 0, 0);

	if (((struct scsi_status *) pkt->pkt_scbp)->sts_chk) {
		/*
		 * The controller type is as yet unknown, so we
		 * have to do a throwaway non-extended request sense, and hope
		 * that that clears the check condition for that
		 * unit until we can find out what kind of drive it is.
		 *
		 * A non-extended request sense is specified by stating that
		 * the sense block has 0 length, which is taken to mean
		 * that it is four bytes in length.
		 *
		 */
		if (scsi_poll(rqpkt) < 0) {
			rval = SCSIPROBE_FAILURE;
			goto out;
		}
	}

	/*
	 * At this point, we are guaranteed that something responded
	 * to this scsi bus target id. We don't know yet what
	 * kind of device it is, or even whether there really is
	 * a logical unit attached (as some SCSI target controllers
	 * lie about a unit being ready, e.g., the Emulex MD21).
	 */

	WRAPBUFFER(&local, devp->sd_inq, SUN_INQSIZE, B_READ);
	if (scsi_dmaget(pkt, (opaque_t)&local, callback) ==
	    (struct scsi_pkt *) 0) {
	    goto out;
	}

	bzero((caddr_t) devp->sd_inq, SUN_INQSIZE);
	makecom_g0(pkt, devp, FLAG_NOINTR|FLAG_NOPARITY,
	    SCMD_INQUIRY, 0, SUN_INQSIZE);

	if (scsi_poll(pkt) < 0) {
		rval = SCSIPROBE_FAILURE;
		goto out;
	}

	/*
	 * Okay we sent the INQUIRY command. scsi_poll() will
	 * shield us from incomplete commands, and attempt
	 * to shield us from BUSY status returns.
	 *
	 * If enough data was transferred, we count that the
	 * Inquiry command succeeded, else we have to assume
	 * that this is a non-CCS scsi target (or a nonexistent
	 * target/lun).
	 */

	if (((struct scsi_status *) pkt->pkt_scbp)->sts_chk) {
		(void) scsi_poll(rqpkt);
	}

	/*
	 * If we got a parity error on receive of inquiry data,
	 * we're just plain out of luck because we told the host
	 * adapter to not watch for parity errors.
	 */

	if ((pkt->pkt_state & STATE_XFERRED_DATA) == 0 ||
	    ((SUN_INQSIZE - pkt->pkt_resid) < SUN_MIN_INQLEN)) {
		rval = SCSIPROBE_NONCCS;
	} else {
		rval = SCSIPROBE_EXISTS;
	}

out:
	if ((rval != SCSIPROBE_EXISTS) && devp->sd_inq) {
		scsi_unslave(devp);
	}
	if (rqpkt) {
		scsi_resfree(rqpkt);
	}
	if (pkt) {
		scsi_resfree(pkt);
	}
	if (rqs) {
		ddi_iopb_free((caddr_t) rqs);
	}
	return (rval);
}


void
scsi_unslave(register struct scsi_device *devp)
{
	if (devp->sd_inq) {
		ddi_iopb_free((caddr_t) devp->sd_inq);
		devp->sd_inq = (struct scsi_inquiry *) NULL;
	}
}


#define	Tgt(pkt) ((pkt)->pkt_address.a_target)
#define	Lun(pkt) ((pkt)->pkt_address.a_lun)


static int
scsi_test(struct scsi_pkt *pkt)
{
	register rval = -1;

	pkt->pkt_flags |= FLAG_NOINTR;
	pkt->pkt_time = SCSI_POLL_TIMEOUT;

	if (scsi_transport(pkt) != TRAN_ACCEPT) {
		goto exit;

	} else if (pkt->pkt_reason == CMD_INCOMPLETE && pkt->pkt_state == 0) {
		goto exit;

	} else if (pkt->pkt_reason != CMD_CMPLT) {
		goto exit;

	} else if (((*pkt->pkt_scbp) & STATUS_MASK) == STATUS_BUSY) {
#ifdef DEBUG
		cmn_err(CE_CONT,
		    "scsi_test: %d.%d busy\n", Tgt(pkt), Lun(pkt));
#endif
		rval = 0;

	} else {
		rval = 0;
	}

exit:
	return (rval);
}


/*
 * scsi_probe does not do any test unit ready's which access the medium
 * and could cause busy or not ready conditions.
 * scsi_probe does 2 inquiries and a rqsense to clear unit attention
 * and to allow sync negotiation to take place
 * finally, scsi-probe does one more inquiry which should
 * reliably tell us what kind of target we have.
 * A scsi-2 compliant target should be able to  return inquiry with 250ms
 * and we actually wait more than a second after reset.
 */
int
scsi_probe(register struct scsi_device *devp, int (*callback)())
{
	register struct scsi_pkt *pkt = 0, *rqpkt = 0;
	auto u_long rqs = 0;
	register int rval = SCSIPROBE_NOMEM;
	auto struct buf local;

	if (devp->sd_inq == (struct scsi_inquiry *) 0) {
		(void) ddi_iopb_alloc(devp->sd_dev, (ddi_dma_lim_t *) 0,
		    (u_int) SUN_INQSIZE, (caddr_t *) &devp->sd_inq);
		if (devp->sd_inq == (struct scsi_inquiry *) 0)
			goto out;
	}

	if (!(pkt = scsi_pktalloc(ROUTE, CDB_GROUP0, 1, callback))) {
		goto out;
	}

	WRAPBUFFER(&local, devp->sd_inq, SUN_INQSIZE, B_READ);
	if (scsi_dmaget(pkt, (opaque_t)&local, callback) ==
	    (struct scsi_pkt *) 0) {
	    goto out;
	}

	bzero((caddr_t) devp->sd_inq, SUN_INQSIZE);
	makecom_g0(pkt, devp, FLAG_NOINTR|FLAG_NOPARITY,
	    SCMD_INQUIRY, 0, SUN_INQSIZE);

	/*
	 * the first inquiry will tell us whether a target
	 * responded
	 */

	if (scsi_test(pkt) < 0) {
		if (pkt->pkt_reason == CMD_INCOMPLETE)
			rval = SCSIPROBE_NORESP;
		else
			rval = SCSIPROBE_FAILURE;
		goto out;
	}

	/*
	 * if we are lucky, this inquiry succeeded
	 */
	if ((pkt->pkt_reason == CMD_CMPLT) &&
	    (((*pkt->pkt_scbp) & STATUS_MASK) == 0)) {
		goto done;
	}

	/*
	 * the second inquiry, allows the host adapter to negotiate
	 * synchronous transfer period and offset
	 */
	if (scsi_test(pkt) < 0) {
		if (pkt->pkt_reason == CMD_INCOMPLETE)
			rval = SCSIPROBE_NORESP;
		else
			rval = SCSIPROBE_FAILURE;
		goto out;
	}

	/*
	 * if target is still busy, give up now
	 */
	if (((struct scsi_status *) pkt->pkt_scbp)->sts_busy) {
		rval = SCSIPROBE_BUSY;
		goto out;
	}

	/*
	 * prepare rqsense packet
	 */
	if (ddi_iopb_alloc(devp->sd_dev, (ddi_dma_lim_t *) 0,
	    (u_int) SENSE_LENGTH, (caddr_t *) &rqs)) {
		goto out;
	}
	WRAPBUFFER(&local, rqs, SENSE_LENGTH, B_READ);
	rqpkt = scsi_resalloc(ROUTE, CDB_GROUP0, 1,
	    (opaque_t)&local, callback);
	if (!rqpkt) {
		goto out;
	}

	makecom_g0(rqpkt, devp, FLAG_NOINTR|FLAG_NOPARITY,
	    SCMD_REQUEST_SENSE, 0, 0);

	/*
	 * do a rqsense if there was a check condition
	 */

	if (((struct scsi_status *) pkt->pkt_scbp)->sts_chk) {
		/*
		 * The controller type is as yet unknown, so we
		 * have to do a throwaway non-extended request sense, and hope
		 * that that clears the check condition for that
		 * unit until we can find out what kind of drive it is.
		 *
		 * A non-extended request sense is specified by stating that
		 * the sense block has 0 length, which is taken to mean
		 * that it is four bytes in length.
		 *
		 */
		if (scsi_test(rqpkt) < 0) {
			rval = SCSIPROBE_FAILURE;
			goto out;
		}
	}

	/*
	 * At this point, we are guaranteed that something responded
	 * to this scsi bus target id. We don't know yet what
	 * kind of device it is, or even whether there really is
	 * a logical unit attached (as some SCSI target controllers
	 * lie about a unit being ready, e.g., the Emulex MD21).
	 */

	if (scsi_test(pkt) < 0) {
		rval = SCSIPROBE_FAILURE;
		goto out;
	}

	if (((struct scsi_status *) pkt->pkt_scbp)->sts_busy) {
		rval = SCSIPROBE_BUSY;
		goto out;
	}

	/*
	 * Okay we sent the INQUIRY command.
	 *
	 * If enough data was transferred, we count that the
	 * Inquiry command succeeded, else we have to assume
	 * that this is a non-CCS scsi target (or a nonexistent
	 * target/lun).
	 */

	if (((struct scsi_status *) pkt->pkt_scbp)->sts_chk) {
		(void) scsi_test(rqpkt);
		/*
		 * retry inquiry
		 */
		if (scsi_test(pkt) < 0) {
			rval = SCSIPROBE_FAILURE;
			goto out;
		}
		if (((struct scsi_status *) pkt->pkt_scbp)->sts_chk) {
			rval = SCSIPROBE_FAILURE;
			goto out;
		}
	}

done:
	/*
	 * If we got a parity error on receive of inquiry data,
	 * we're just plain out of luck because we told the host
	 * adapter to not watch for parity errors.
	 */

	if ((pkt->pkt_state & STATE_XFERRED_DATA) == 0 ||
	    ((SUN_INQSIZE - pkt->pkt_resid) < SUN_MIN_INQLEN)) {
		rval = SCSIPROBE_NONCCS;
	} else {
		rval = SCSIPROBE_EXISTS;
	}

out:
	if ((rval != SCSIPROBE_EXISTS) && devp->sd_inq) {
		scsi_unslave(devp);
	}
	if (rqpkt) {
		scsi_resfree(rqpkt);
	}
	if (pkt) {
		scsi_resfree(pkt);
	}
	if (rqs) {
		ddi_iopb_free((caddr_t) rqs);
	}
	return (rval);
}
