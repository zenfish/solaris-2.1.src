/*
 * Copyright (c) 1988-1991 Sun Microsystems, Inc.
 */

#pragma ident  "@(#)scsi_subr.c 1.25     92/10/13 SMI"

#include <sys/scsi/scsi.h>

/*
 * Utility SCSI routines
 */

/*
 * Polling support routines
 */

static int scsi_poll_busycnt = SCSI_POLL_TIMEOUT;

int
scsi_poll(struct scsi_pkt *pkt)
{
	register busy_count, rval = -1, savef;
	long savet;
	void (*savec)();

	/*
	 * save old flags..
	 */

	savef = pkt->pkt_flags;
	savec = pkt->pkt_comp;
	savet = pkt->pkt_time;
	pkt->pkt_flags |= FLAG_NOINTR;

	/*
	 * XXX there is nothing in the scsi spec that states that we should not
	 * do a callback for polled cmds; however, removing this will break sd
	 * and probably other target drivers
	 */
	pkt->pkt_comp = 0;

	/*
	 * we don't like a polled command without timeout.
	 * 60 seconds seems long enough.
	 */
	if (pkt->pkt_time == 0) {
		pkt->pkt_time = SCSI_POLL_TIMEOUT;
	}

	for (busy_count = 0; busy_count < scsi_poll_busycnt; busy_count++) {

		if (scsi_transport(pkt) != TRAN_ACCEPT) {
			break;
		}
		if (pkt->pkt_reason == CMD_INCOMPLETE && pkt->pkt_state == 0) {
			drv_usecwait(1000000);

		} else if (pkt->pkt_reason != CMD_CMPLT) {
			break;

		} else if (((*pkt->pkt_scbp) & STATUS_MASK) == STATUS_BUSY) {
			drv_usecwait(1000000);

		} else {
			rval = 0;
			break;
		}
	}

	pkt->pkt_flags = savef;
	pkt->pkt_comp = savec;
	pkt->pkt_time = savet;
	return (rval);
}

/*
 * Command packaging routines (here for compactness rather than speed)
 */


void
makecom_g0(struct scsi_pkt *pkt, struct scsi_device *devp,
    int flag, int cmd, int addr, int cnt)
{
	MAKECOM_G0(pkt, devp, flag, cmd, addr, (u_char) cnt);
}

void
makecom_g0_s(struct scsi_pkt *pkt, struct scsi_device *devp,
    int flag, int cmd, int cnt, int fixbit)
{
	MAKECOM_G0_S(pkt, devp, flag, cmd, cnt, (u_char) fixbit);
}

void
makecom_g1(struct scsi_pkt *pkt, struct scsi_device *devp,
    int flag, int cmd, int addr, int cnt)
{
	MAKECOM_G1(pkt, devp, flag, cmd, addr, cnt);
}

void
makecom_g5(struct scsi_pkt *pkt, struct scsi_device *devp,
    int flag, int cmd, int addr, int cnt)
{
	MAKECOM_G5(pkt, devp, flag, cmd, addr, cnt);
}

/*
 * Common iopbmap data area packet allocation routines
 */

struct scsi_pkt *
get_pktiopb(struct scsi_address *ap, caddr_t *datap, int cdblen, int statuslen,
    int datalen, int readflag, int (*func)())
{
	dev_info_t *pdip = ((struct scsi_transport *) ap->a_cookie)->tran_dev;
	struct scsi_pkt *pkt = (struct scsi_pkt *) 0;
	struct buf local;

	if (!datap)
		return (pkt);
	*datap = (caddr_t) 0;
	bzero ((caddr_t) &local, sizeof (struct buf));
	if (ddi_iopb_alloc(pdip, (ddi_dma_lim_t *) 0,
	    (u_int) datalen, &local.b_un.b_addr)) {
		return (pkt);
	}
	if (readflag)
		local.b_flags = B_READ;
	local.b_bcount = datalen;
	pkt = scsi_resalloc(ap, cdblen, statuslen, (caddr_t)&local, func);
	if (!pkt) {
		ddi_iopb_free(local.b_un.b_addr);
	} else {
		((struct scsi_cmd *)pkt)->cmd_flags |= CFLAG_CMDIOPB;
		*datap = local.b_un.b_addr;
	}
	return (pkt);
}

/*
 *  Equivalent deallocation wrapper
 */

void
free_pktiopb(struct scsi_pkt *pkt, caddr_t datap, int datalen)
{
	scsi_resfree(pkt);
	if (datap && datalen) {
		ddi_iopb_free(datap);
	}
}

/*
 * Common naming functions
 */

static char scsi_tmpname[64];

char *
scsi_dname(int dtyp)
{
	static char *dnames[] = {
		"Direct Access",
		"Sequential Access",
		"Printer",
		"Processor",
		"Write-Once/Read-Many",
		"Read-Only Direct Access",
		"Scanner",
		"Optical",
		"Changer",
		"Communications"
	};

	if ((dtyp & DTYPE_MASK) <= DTYPE_COMM) {
		return (dnames[dtyp&DTYPE_MASK]);
	} else if (dtyp == DTYPE_NOTPRESENT) {
		return ("Not Present");
	}
	return ("<unknown device type>");

}

char *
scsi_rname(u_char reason)
{
	static char *rnames[] = {
		"cmplt",
		"incomplete",
		"dma_derr",
		"tran_err",
		"reset",
		"aborted",
		"timeout",
		"data_ovr",
		"ovr",
		"sts_ovr",
		"badmsg",
		"nomsgout",
		"xid_fail",
		"ide_fail",
		"abort_fail",
		"reject_fail",
		"nop_fail",
		"per_fail",
		"bdr_fail",
		"id_fail",
		"unexpected_bus_free",
		"tag reject",
	};
	if (reason > CMD_TAG_REJECT) {
		return ("<unknown reason>");
	} else {
		return (rnames[reason]);
	}
}

char *
scsi_mname(u_char msg)
{
	static char *imsgs[18] = {
		"COMMAND COMPLETE",
		"EXTENDED",
		"SAVE DATA POINTER",
		"RESTORE POINTERS",
		"DISCONNECT",
		"INITIATOR DETECTED ERROR",
		"ABORT",
		"REJECT",
		"NO-OP",
		"MESSAGE PARITY",
		"LINKED COMMAND COMPLETE",
		"LINKED COMMAND COMPLETE (W/FLAG)",
		"BUS DEVICE RESET",
		"ABORT TAG",
		"CLEAR QUEUE",
		"INITIATE RECOVERY",
		"RELEASE RECOVERY",
		"TERMINATE PROCESS"
	};
	static char *imsgs_2[4] = {
		"SIMPLE QUEUE TAG",
		"HEAD OF QUEUE TAG",
		"ORDERED QUEUE TAG",
		"IGNORE WIDE RESIDUE"
	};

	if (msg < 18) {
		return (imsgs[msg]);
	} else if (IS_IDENTIFY_MSG(msg)) {
		return ("IDENTIFY");
	} else if (IS_2BYTE_MSG(msg) &&
	    (int) ((msg) & 0xF) < sizeof (imsgs_2)) {
		return (imsgs_2[msg & 0xF]);
	} else {
		return ("<unknown msg>");
	}

}

char *
scsi_cname(u_char cmd, register char **cmdvec)
{
	while (*cmdvec != (char *) 0) {
		if (cmd == **cmdvec) {
			return ((char *)((int)(*cmdvec)+1));
		}
		cmdvec++;
	}
	return (sprintf(scsi_tmpname, "<undecoded cmd 0x%x>", cmd));
}

char *
scsi_cmd_name(u_char cmd, struct scsi_key_strings *cmdlist, char *tmpstr)
{
	int i = 0;

	while (cmdlist[i].key !=  -1) {
		if (cmd == cmdlist[i].key) {
			return ((char *)cmdlist[i].message);
		}
		i++;
	}
	return (sprintf(tmpstr, "<undecoded cmd 0x%x>", cmd));
}

char *
scsi_esname(u_int key, char *tmpstr)
{
	struct scsi_key_strings extended_sense_list[] = {
		0x00, "no sense",
		0x01, "no index",
		0x02, "seek incomplete",
		0x03, "write fault",
		0x04, "drive not ready",
		0x05, "drive not selected",
		0x06, "no track 0",
		0x07, "multiple drives selected",
		0x08, "lun failure",
		0x09, "servo error",
		0x10, "ID error",
		0x11, "hard data error",
		0x12, "no addr mark",
		0x13, "no data field addr mark",
		0x14, "block not found",
		0x15, "seek error",
		0x16, "data sync mark error",
		0x17, "recoverable error",
		0x18, "soft data error",
		0x19, "defect list error",
		0x1a, "parameter overrun",
		0x1b, "synchronous xfer error",
		0x1c, "no primary defect list",
		0x1d, "compare error",
		0x1e, "recoverable error",
		0x20, "invalid command",
		0x21, "invalid block",
		0x22, "illegal command",
		0x24, "invalid cdb",
		0x25, "invalid lun",
		0x26, "invalid param list",
		0x27, "write protected",
		0x28, "media changed",
		0x29, "reset",
		0x2a, "mode select changed",
		-1, NULL,
	};
	int i = 0;

	while (extended_sense_list[i].key != -1) {
		if (key == extended_sense_list[i].key) {
			return ((char *)extended_sense_list[i].message);
		}
		i++;
	}
	return (sprintf(tmpstr, "<unknown extended sense code 0x%x>", key));
}

char *
scsi_sname(u_char sense_key)
{
	if (sense_key >= (u_char)(NUM_SENSE_KEYS+NUM_IMPL_SENSE_KEYS)) {
		return ("<unknown sense key>");
	} else {
		return (sense_keys[sense_key]);
	}
}

/*
 * Print a piece of inquiry data- cleaned up for non-printable characters
 * and stopping at the first space character after the beginning of the
 * passed string;
 */

static void
inq_fill(char *p, int l, char *s)
{
	register unsigned i = 0;
	char c;

	while (i++ < l) {
		if ((c = *p++) < ' ' || c >= 0177) {
			c = '*';
		} else if (i != 1 && c == ' ') {
			break;
		}
		*s++ = c;
	}
	*s++ = 0;
}

void
scsi_errmsg(struct scsi_device *devp, struct scsi_pkt *pkt, char *label,
    int severity, int blkno, int err_blkno,
    struct scsi_key_strings *cmdlist, struct scsi_extended_sense *sensep)
{
	u_char com;
	auto char buf[256], tmpbuf[64];
	dev_info_t dev = devp->sd_dev;
	static char *error_classes[] = {
		"All", "Unknown", "Informational",
		"Recovered", "Retryable", "Fatal"
	};

	bzero((caddr_t)buf, 256);
	com = ((union scsi_cdb *) pkt->pkt_cdbp)->scc_cmd & 0x1f;
	(void) sprintf(buf, "Error for command '%s'\tError Level: %s",
	    scsi_cmd_name(com, cmdlist, tmpbuf), error_classes[severity]);
	scsi_log(dev, label, CE_WARN, buf);

	bzero((caddr_t)buf, 256);
	if (blkno != -1 || err_blkno != -1 &&
	    com == SCMD_READ || com == SCMD_WRITE) {
		(void) sprintf(buf, "Block %d, Absolute Block: %d\n",
		    blkno, err_blkno);
		scsi_log(dev, label, CE_CONT, buf);
	}

	if (sensep) {
		bzero((caddr_t)buf, 256);
		(void) sprintf(buf, "Sense Key: %s\n",
		    sense_keys[sensep->es_key]);

		scsi_log(dev, label, CE_CONT, buf);
		if (sensep->es_add_code) {
			bzero((caddr_t)buf, 256);
			strcpy(buf, "Vendor '");
			inq_fill(devp->sd_inq->inq_vid, 8, &buf[strlen(buf)]);
			(void) sprintf(&buf[strlen(buf)],
			    "': ASC = 0x%x (%s), ASCQ = 0x%x",
			    sensep->es_add_code,
			    scsi_esname(sensep->es_add_code, tmpbuf),
			    sensep->es_qual_code);
			scsi_log(dev, label, CE_CONT, "%s\n", buf);
		}
	}
}


/*ARGSUSED*/
void
scsi_log(dev_info_t dev, char *label, u_int level,
    const char *fmt, ...)
{
	auto char name[256];
	auto char buf [256];
	va_list ap;
	int log_only = 0;
	int boot_only = 0;
	int console_only = 0;

	switch (*fmt) {
	case '!':
		log_only = 1;
		fmt++;
		break;
	case '?':
		boot_only = 1;
		fmt++;
		break;
	case '^':
		console_only = 1;
		fmt++;
		break;
	}


	if (dev) {
		if (level == CE_PANIC || level == CE_WARN) {
			sprintf(name, "%s (%s%d):\n",
				ddi_pathname(dev, buf), label,
				ddi_get_instance(dev));
		} else if (level == CE_NOTE ||
		    level >= (u_int) SCSI_DEBUG) {
			sprintf(name,
			    "%s%d:", label, ddi_get_instance(dev));
		} else if (level == CE_CONT) {
			name[0] = '\0';
		}
	} else {
		sprintf(name, "%s:", label);
	}


	va_start(ap, fmt);
	(void) vsprintf(buf, fmt, ap);
	va_end(ap);

	switch (level) {
		case CE_NOTE:
			level = CE_CONT;
			/* FALLTHROUGH */
		case CE_CONT:
		case CE_WARN:
		case CE_PANIC:
			if (boot_only) {
				cmn_err (level, "?%s\t%s", name, buf);
			} else if (console_only) {
				cmn_err (level, "^%s\t%s", name, buf);
			} else if (log_only) {
				cmn_err (level, "!%s\t%s", name, buf);
			} else {
				cmn_err (level, "%s\t%s", name, buf);
			}
			break;
		case (u_int) SCSI_DEBUG:
		default:
			{
				extern int conslogging;
				conslogging = 0;
				cmn_err (CE_CONT, "^DEBUG: %s\t%s", name, buf);
				conslogging = 1;
			}
			break;
	}
}
