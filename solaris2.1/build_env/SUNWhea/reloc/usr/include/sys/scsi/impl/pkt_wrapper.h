/*
 * Copyright (c) 1989-1991, by Sun Microsystems, Inc.
 */

#ifndef	_SYS_SCSI_IMPL_PKT_WRAPPER_H
#define	_SYS_SCSI_IMPL_PKT_WRAPPER_H

#pragma	ident	"@(#)pkt_wrapper.h	1.18	92/09/22 SMI"

/*
 * Implementation specific SCSI definitions for wrapping around
 * the generic scsi command packet. The transport layer (host adapter)
 * intimately understands and uses the definitions here.
 */

#include	<sys/scsi/scsi_types.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Managing possibly discontiguous data segments
 *
 * It is theoretically possible for a SCSI target to
 * transfer data in a discontiguous fashion. In order
 * to manage this possibility in an efficient manner,
 * we'll define a bunch of structures for recording,
 * in various ways, the history of data transfers.
 *
 * The only time that this can get complicated is
 * when the target sends a MODIFY DATA POINTER message
 * that moves the active data pointer completely out
 * of bounds from a segment of data already transferred.
 *
 * The SAVE DATA POINTER and RESTORE POINTERS messages
 * typically only cause moving around within an already
 * defined segment.
 */

/*
 * An arbitrary structure that describes a data segment.
 * This simply has a zero based offset and a count. In
 * the case of a set of truly discontiguous transfers,
 * a list of these things will be constructed as the
 * transfer progresses. At the end of such a transfer
 * some sorting and merging will then be done to then
 * figure out how much data was actually moved.
 *
 * Please note that this is purely to do with counting
 * how much data was moved and must bear absolutely no
 * relationship whatsoever to pointer or DMA addresses.
 */

struct sd_seg {
	struct sd_seg *sd_next;	/* next in a null terminated list */
	u_long	sd_off;		/* offset from 0 for this segment */
	u_long	sd_cnt;		/* size of this segment */
};


/*
 * The transport layer deals with things in terms of the following structure.
 * Note that the target driver's view of things is the scsi_pkt that is
 * enfolded as the first element of the following structure.
 */
#define	PKT_PRIV_LEN	8	/* preferred pkt_private length */

struct scsi_cmd {
	struct scsi_pkt		cmd_pkt;	/* the generic packet itself */
	u_char			*cmd_cdbp;	/* active command pointer */
	u_char			*cmd_scbp;	/* active status pointer */
	u_long			cmd_data;	/* active data 'pointer' */
	u_long			cmd_saved_data;	/* saved data 'pointer' */
	u_long			cmd_dmacount;
	struct sd_seg		*cmd_dsegp;	/* current data count seg */
	struct sd_seg		cmd_dsegs;	/* first data count segment */
	ddi_dma_handle_t	cmd_dmahandle;	/* dma handle */
	ddi_dma_cookie_t	cmd_dmacookie;	/* current dma cookie */
	long			cmd_timeout;	/* command timeout */
	union scsi_cdb		cmd_cdb_un;	/* 'generic' Sun cdb */
#define	cmd_cdb	cmd_cdb_un.cdb_opaque
	u_long			cmd_flags;	/* private flags */
	u_char			cmd_pkt_private[PKT_PRIV_LEN];
	u_char			cmd_cdblen;	/* length of cdb */
	u_char			cmd_scblen;	/* length of scb */
	u_char			cmd_scb[STATUS_SIZE];	/* 4 byte scb */
	u_char			cmd_reserved[2];
	struct scsi_cmd		*cmd_forw;	/* ready fifo que link */
	u_short			cmd_age;	/* cmd age (tagged queing) */
	u_char			cmd_tag[2];	/* command tag */
};

/*
 * A note about the data 'pointers':
 *
 *	XXXXXX
 *
 * A note about the cmd_cdb && cmd_scb structures:
 *
 * 	If the command allocation requested exceeds the size of CDB_SIZE,
 *	the cdb will be allocated outside this structure (via kmem_alloc)
 *	The same applies to cmd_scb.
 *
 */

/*
 * These are the defined flags for this structure.
 *
 * The host adapter may not change the state of any
 * flags that fall within the CFLAG_RESERVED area.
 * The rest of the flag area can be used by the host
 * adapter to get its job done, and the defines made
 * here for that area are just suggested usages.
 */


#define	CFLAG_CMDDISC	0x0001		/* cmd currently disconnected */
#define	CFLAG_WATCH	0x0002		/* watchdog time for this command */
#define	CFLAG_FINISHED	0x0004		/* command completed */
#define	CFLAG_CHKSEG	0x0008		/* check cmd_data within seg */
#define	CFLAG_COMPLETED	0x0010		/* completion routine called */
#define	CFLAG_PREPARED	0x0020		/* pkt has been init'ed */
#define	CFLAG_TRANFLAG	0x00ff		/* covers transport part of flags */

#define	CFLAG_RESERVED	0xff00		/* reserved read only area */
#define	CFLAG_CMDPROXY	0x0100		/* cmd is a 'proxy' command */
#define	CFLAG_CMDARQ	0x0200		/* cmd is a 'rqsense' command */
#define	CFLAG_DMAVALID	0x0400		/* dma mapping valid */
#define	CFLAG_DMASEND	0x0800		/* data is going 'out' */
#define	CFLAG_CMDIOPB	0x1000		/* this is an 'iopb' packet */
#define	CFLAG_CDBEXTERN	0x2000		/* cdb kmem_alloc'd */
#define	CFLAG_SCBEXTERN	0x4000		/* scb kmem_alloc'd */
#define	CFLAG_FREE	0x8000		/* packet is on free list */
#define	CFLAG_SECMDS_ALLOC	0x10000	/* pkt has SECMDS_SIZE and */
					/* been fast alloc'ed */
#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_SCSI_IMPL_PKT_WRAPPER_H */
