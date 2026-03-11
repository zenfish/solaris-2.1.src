/*
 * Copyright (c) 1990 Sun Microsystems, Inc.
 */

/*
 * Defines for user SCSI commands					*
 */

#ifndef _SYS_SCSI_IMPL_USCSI_H
#define	_SYS_SCSI_IMPL_USCSI_H

#pragma ident	"@(#)uscsi.h	1.9	92/08/19 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * definition for user-scsi command structure
 */
struct uscsi_cmd {
	int	uscsi_flags;		/* read, write, etc. see below */
	short	uscsi_status;		/* resulting status  */
	short	uscsi_timeout;		/* Command Timeout */
	caddr_t	uscsi_cdb;		/* cdb to send to target */
	caddr_t	uscsi_bufaddr;		/* i/o source/destination */
	u_int	uscsi_buflen;		/* size of i/o to take place */
	u_int	uscsi_resid;		/* resid from i/o operation */
	u_char	uscsi_cdblen;		/* # of valid cdb bytes */
	u_char	uscsi_reserved_1;	/* Reserved for Future Use */
	u_char	uscsi_reserved_2;	/* Reserved for Future Use */
	u_char	uscsi_reserved_3;	/* Reserved for Future Use */
	caddr_t	uscsi_reserved_4;	/* Reserved for Future Use */
	void   *uscsi_reserved_5;	/* Reserved for Future Use */
};

/*
 * flags for uscsi_flags field
 */
#define	USCSI_WRITE	0x0000	/* send data to device */
#define	USCSI_SILENT	0x0001	/* no error messages */
#define	USCSI_DIAGNOSE	0x0002	/* fail if any error occurs */
#define	USCSI_ISOLATE	0x0004	/* isolate from normal commands */
#define	USCSI_READ	0x0008	/* get data from device */
#define	USCSI_NOPARITY	0x0010	/* run command without parity */
#define	USCSI_NODISCON	0x0020	/* run command without disconnects */
#define	USCSI_NOINTR	0x0040	/* No interrupts */
#define	USCSI_NOTAG	0x0100	/* Disable tagged queueing */
#define	USCSI_OTAG	0x0200	/* ORDERED QUEUE tagged cmd */
#define	USCSI_HTAG	0x0400	/* HEAD OF QUEUE tagged cmd */
#define	USCSI_HEAD	0x0800	/* Head of HA que */
#define	USCSI_ASYNC	0x1000	/* Set bus to asynchronous mode */
#define	USCSI_SYNC	0x2000	/* Return bus to sync mode if possible */
#define	USCSI_RESET	0x4000	/* Reset target */
#define	USCSI_RESET_ALL	0x8000	/* Reset all targets */

#define	USCSI_RESERVED	0xffff0000	/* Reserved Bits, must be zero */


/*
 * User SCSI io control command
 */
#define	USCSIIOC	(0x04 << 8)
#define	USCSICMD	(USCSIIOC|201) 	/* user scsi command */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_SCSI_IMPL_USCSI_H */
