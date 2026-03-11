/*
 * Copyright (c) 1989-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)scsi_control.c	1.6	92/07/14 SMI"

/*
 * Generic Abort and Reset Routines			*
 */

#include <sys/scsi/scsi.h>


#define	TO_TRAN(ap)	((struct scsi_transport *) ap->a_cookie)

int
scsi_abort(struct scsi_address *ap, struct scsi_pkt *pkt)
{
	return (*TO_TRAN(ap)->tran_abort)(ap, pkt);
}

int
scsi_reset(struct scsi_address *ap, int level)
{
	return (*TO_TRAN(ap)->tran_reset)(ap, level);
}
