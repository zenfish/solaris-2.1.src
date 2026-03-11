/*
 * Copyright (c) 1988-1991, by Sun Microsystems, Inc.
 */

#ifndef	_SYS_SCSI_SCSI_TYPES_H
#define	_SYS_SCSI_SCSI_TYPES_H

#pragma ident	"@(#)scsi_types.h	1.8	92/07/14 SMI"

/*
 * Types for SCSI subsystems.
 *
 * This file picks up specific as well as generic type
 * defines, and also serves as a wrapper for many common
 * includes.
 */

#include	<sys/types.h>

#ifdef	__cplusplus
extern "C" {
#endif

#ifdef	__STDC__
typedef	void *	opaque_t;
#else	/* __STDC__ */
typedef	char *	opaque_t;
#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

/*
 * Each implementation will have it's own specific set
 * of types it wishes to define.
 */

/*
 * Generally useful files to include
 */

#include	<sys/scsi/scsi_params.h>
#include	<sys/scsi/scsi_address.h>
#include	<sys/scsi/scsi_pkt.h>
#include	<sys/scsi/scsi_ctl.h>
#include	<sys/scsi/scsi_resource.h>

#include	<sys/scsi/generic/commands.h>
#include	<sys/scsi/generic/status.h>
#include	<sys/scsi/generic/message.h>
#include	<sys/scsi/generic/mode.h>


/*
 * Sun SCSI type definitions
 */

#include	<sys/scsi/impl/types.h>

#endif	/* _SYS_SCSI_SCSI_TYPES_H */
