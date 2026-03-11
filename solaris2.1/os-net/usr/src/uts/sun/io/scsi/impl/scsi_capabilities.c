/*
 * Copyright (c) 1988-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)scsi_capabilities.c	1.7	92/07/14 SMI"

/*
 *
 * Generic Capabilities Routines
 *
 */

#include <sys/scsi/scsi.h>

#define	TO_TRAN(ap)	((struct scsi_transport *) ap->a_cookie)

int
scsi_ifgetcap(struct scsi_address *ap, char *cap, int whom)
{
	return (*TO_TRAN(ap)->tran_getcap)(ap, cap, whom);
}

int
scsi_ifsetcap(struct scsi_address *ap, char *cap, int value, int whom)
{
	return (*TO_TRAN(ap)->tran_setcap)(ap, cap, value, whom);
}
