/*
 * Copyright (c) 1989-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)scsi_transport.c	1.7	92/07/14 SMI"

/*
 * Main Transport Routine for SCSA
 */
#include <sys/scsi/scsi.h>

#define	P_TO_TRAN(pkt)	((struct scsi_transport *) pkt->pkt_address.a_cookie)

int
scsi_transport(struct scsi_pkt *pkt)
{
	return (*P_TO_TRAN(pkt)->tran_start)((struct scsi_cmd *)pkt);
}
