/*
 * Copyright (c) 1988-1991 Sun Microsystems, Inc.
 */

#ifndef	_SYS_SCSI_IMPL_TYPES_H
#define	_SYS_SCSI_IMPL_TYPES_H

#pragma ident	"@(#)types.h	1.12	92/08/13 SMI"

/*
 * Local Types for SCSI subsystems
 */

#include <sys/types.h>
#include <sys/param.h>
#ifdef	_KERNEL
#include <sys/systm.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/kmem.h>
#include <sys/map.h>
#include <sys/open.h>
#include <sys/uio.h>
#include <sys/vmmac.h>

#include <sys/buf.h>
#include <sys/errno.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>

#include <sys/cpu.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>

#include <sys/scsi/conf/device.h>
#include <sys/scsi/impl/services.h>
#include <sys/scsi/impl/transport.h>
#include <sys/scsi/impl/pkt_wrapper.h>
#include <sys/scsi/conf/autoconf.h>
#endif	/* _KERNEL */

#include <sys/scsi/impl/uscsi.h>

#endif	/* _SYS_SCSI_IMPL_TYPES_H */
