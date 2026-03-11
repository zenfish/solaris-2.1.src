/*	@(#)cds_reg.h 1.1 91/06/13 SMI	*/
/* Copyright (c) 1988 by Sun Microsystems, Inc. */

/*
 * CD/I Simulator Device definitions
 */
#ifndef _nmw_cds_reg_h
#define _nmw_cds_reg_h

#include <sys/types.h>
#include <sun4/sunmon.h>

#define	CDS_SIZE	(8 * 1024 * 1024)	/* VME memory space required */
#define CDS_INTPRIO	4		/* XXX - VME interrupt priority */
#define SCT_SIZE	512		/* maximum number of SCT entries */
#define CDS_LOCORE	USERCODE	/* byte offset to CSR area */

/*
 * The simulator firmware is loaded immediately following the
 * Control Register area, aligned appropriately.  The following
 * macros perform the alignment in both directions.
 * XXX - is this the right approach?
 */
#define CDS_ALIGN		(0xff)
/* convert from address of Control Registers to Program load address */
#define CDS_PROGALIGN(x)	(((u_long)(x) + sizeof (Cds_ctlr)	\
				    + CDS_ALIGN) & ~CDS_ALIGN)
/* convert from Program load address to address of Control Registers */
#define CDS_REGALIGN(x)		(Cds_ctlr *)((u_long)(x) - sizeof (Cds_ctlr) \
				    & ~CDS_ALIGN)

#define CD_SECTORSIZE		2352	/* number bytes per sector */
#define CD_FRAMES_PER_SEC	75	/* number sectors per second */

#define CDS_ALIGNMASK	0x3		/* buffer alignment mask */

/*
 * Simulator Control Table entry
 */
typedef struct cds_sct {
	u_char	sct_stat;	/* status flags */
	u_char	sct_type;	/* data type */
	u_char	sct_flags;	/* data modes */
	u_long	*sct_address;	/* Data Address */
	long	sct_count;	/* Data Byte Count */
	u_char	*sct_sub_data;	/* Subcode address */
	long	sct_sub_count;	/* Subcode count */
	u_char	*sct_q_data;	/* Q data address */
	long	sct_q_count;	/* Q data count */
} Cds_sct;

/* sct_stat */
#define	SCT_VALID	0x01		/* entry valid */
#define SCT_INPROGRESS	0x02		/* entry being processed */
#define SCT_DONE	0x04		/* entry complete */

/* sct_type */
#define SCT_BAD		0		/* Bad value of type */
#define SCT_HALT	1		/* stop CDS operation ERR_HALT */
#define SCT_HOLE	2		/* stop CDS operation ERR_SCTHOLE */
#define SCT_DELAY	3		/* countdown 'seek' delay */
#define SCT_ZERO	4		/* zeroed sector */
#define SCT_STEREOPCM	5		/* stereo PCM */
#define SCT_MONOPCM	6		/* mono PCM */
#define SCT_DATA_IN	7		/* data input block */
#define SCT_SUBCODE_IN	8		/* subcode input block */
#define SCT_DATA_AND_SUBCODE_IN	9	/* data and subcode input block */

/* sct_flags */
#define SCT_SCRAMBLE	0x01		/* scramble CD/I data */
#define SCT_HEADER	0x02		/* CD/I header fill */
#define SCT_CRC		0x04		/* CRC fill */
#define SCT_ECC		0x08		/* ECC fill */

typedef enum {
		RATE_DEFAULT,
		RATE_32_0,
		RATE_37_8,
		RATE_44_1,
		RATE_48_0,
	}	cds_rate_t;		/* Sampling rate */

/*
 * Device control/status registers
 *
 * This structure is assumed to start at physical memory address zero.
 * The CDS-virtual-address of physical address zero is set in cds_regaddr.
 *
 * The virtual addresses in this structure are relative to the CDS
 * address space.  That is, these are virtual addresses for the CDS CPU
 * and have nothing to do with the virtual addresses that the host CPU
 * must use to access the CDS or CDS memory.
 */
typedef struct cds_ctlr {
	/* Reserved space for trap vectors, etc. */
	u_char	cds_locore[CDS_LOCORE];

	/* Device Init Registers (values set by PROM routine) */
	struct cds_ctlr *cds_regaddr;	/* CDS virt-addr of this structure */
	u_long	cds_bufend;	/* CDS virt-addr of end of CDS memory */

	/* Firmware Init Registers (values looked at by PROM routine) */
	u_long	cds_progaddr;	/* virt-addr of CDS firmware entry point */
	u_long	cds_bufaddr;	/* virt-addr of CDS buffers */
	long	cds_intlev;	/* interrupt level (pid, if simulation) */
	long	cds_debug;	/* debug level */
	u_long	cds_inport;	/* input port selector */
	u_long	cds_binport;	/* bypass enable and input port selector */
	cds_rate_t 	cds_rate;	/* sample rate */

	/* Read-only (by host) Registers */
	u_long	cds_status;	/* Read-Only Status */
	long	cds_error;	/* Error Register */
	u_long	cds_rcdata;	/* Remote Control */

	/* Write-only (by host) Registers */
	u_long	cds_oneshot;	/* OneShot Control Register */

	/* Read-Write Registers */
	u_long	cds_ctrl;	/* Control Register */
	u_long	cds_playctr;	/* Play Counter (Control Table offset) */
	u_long	cds_sector;	/* Sector number */
	u_long	cds_sample;	/* Sample */
	u_long	cds_sctsiz;	/* number of entries in Control Table */

	/* Read-only (by host) Private Registers */
	u_long	cds_rcpending;	/* Remote Control Pending */
	u_long	cds_rcstate;	/* Remote Control Input State */

				/* *** the following must be at the end *** */
	Cds_sct	cds_sct[SCT_SIZE];	/* Control Table starts here */
} Cds_ctlr;

/* where do we look to see if the interface card is there at all? */
#define	cds_alive	cds_playctr

/* cds_oneshot */
#define CTRL_GO		0x010000	/* Start play/record */
#define CTRL_STOP	0x020000	/* Stop play/record */
#define CTRL_CLRERR	0x040000	/* Clear Error */
#define CTRL_CLRRC	0x080000	/* Clear Remote Control */
#define CTRL_RESET	0x400000	/* Reset to reload firmware */
#define CTRL_EXIT	0x800000	/* Exit to Monitor */

/* cds_ctrl */
#define CTRL_PLAY	0x0001		/* Play mode */
#define CTRL_RECORD	0x0002		/* Record mode */
#define	CTRL_DMA	0x0004		/* Perform	DMA.	*/
#define CTRL_INTENABLE	0x0100		/* Interrupt enable */

/* cds_status */
#define STAT_RUN	0x0001		/* Running (else, idle) */
#define STAT_ERROR	0x0002		/* Error (in cds_error) */
#define STAT_RC		0x0010		/* Remote Control (in cds_rcdata) */
#define STAT_RCPEND	0x0020		/* Remote Control Pending */
#define	STAT_INTPEND	0x0200		/* Interrupt Pending */

/* cds_error */
#define ERR_BADCMD	1		/* invalid oneshot or ctrl cmd */
#define ERR_RCOVERRUN	2		/* remote control data overrun */
#define ERR_RCFUCKUP	3		/* remote control internal error */
#define ERR_RCPHASE	4		/* remote control phase error */
#define ERR_SCTOVERRUN	5		/* control table overrun */
#define ERR_BADSCT	6		/* invalid control table entry */
#define ERR_SCTFUCKUP	7		/* control table internal error */
#define ERR_PLAYOVERRUN	8		/* play mode internal error */
#define ERR_HALT	9		/* SCT_HALT entry encountered */
#define ERR_SCTCNT	10		/* unaligned count field in SCT */
#define ERR_SCTHOLE	11		/* SCT_HOLE entry encountered */
#define ERR_RECSCTOVERRUN	12	/* Unix fell behind on record */
#define ERR_RECFIFOOVERRUN	13	/* Firmware fell behind on record */
#define ERR_MAX		14

/* cds_rcdata */
#define RC_CMDMASK	0xff
#define RC_DATAMASK	0xffff
#define RCCMD(x)	((x) & RC_CMDMASK)
#define RCDATA(x)	(((x) >> 16) & RC_DATAMASK)

/* 1-byte RS Remote Control commands */
#define RC_STOP		0x03		/* Stop command */
#define RC_PAUSE	0x05		/* Pause command */
#define RC_CONTINUE	0x04		/* Continue command */

/* 3-byte RS Remote Control commands */
#define RC_START	0x02		/* Start command */
#define RC_JUMPFORWARD	0x10		/* Jump Forward command */
#define RC_JUMPBACKWARD	0x11		/* Jump Backward command */
#define RC_PICTURENUM	0x12		/* CDV / LaserVision only */


#endif /*_nmw_cds_reg_h*/
