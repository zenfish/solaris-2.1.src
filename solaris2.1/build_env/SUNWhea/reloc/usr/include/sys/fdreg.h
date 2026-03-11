/*
 * Copyright (c) 1989-1991, by Sun Microsystems, Inc.
 */

#ifndef	_SYS_FDREG_H
#define	_SYS_FDREG_H

#pragma ident	"@(#)fdreg.h	1.7	92/07/22 SMI"

#ifndef	_ASM
#ifdef	__cplusplus
extern "C" {
#endif

union fdcreg {
	struct {
		u_char	fdc_control;
		u_char	fdc_fifo;
	} fdc_82072_reg;

	struct fdc_82077_reg {
		u_char	fdc_filler1[2];
		u_char	fdc_dor;	/* Digital Output Register */
		u_char	fdc_filler2;
		u_char	fdc_control;	/* DSR on write, MSR on read */
#define			fdc_msr	fdc_control
#define			fdc_dsr	fdc_control
		u_char	fdc_fifo;
		u_char	fdc_filler3;
		u_char	fdc_dir;	/* Digital Input Register */
#define			fdc_ccr	fdc_dir
	} fdc_82077_reg;
};
#endif	/* !_ASM */

/*
 * These defines are always the same for 82072 controller chip
 */

/* DSR - data rate select register */
#define	SWR		0x80	/* software reset */
#define	PD		0x40	/* power down */
#define	EPL		0x20	/* enable phase lock loop */
#define	PRECOMPMSK	0x1c	/* precomp mask */
#define	DRSELMSK	0x3	/* data rate select mask */

/* MSR - main status register */
#define	RQM 0x80	/* request for master - chip needs attention */
#define	DIO 0x40	/* data in/out - 1 = remove bytes from fifo */
#define	NDM 0x20	/* non-dma mode - 1 during execution phase */
#define	CB  0x10	/* controller busy - command in progress */

/* command types */

#define	GPLN 0x1b	/* gap length for read/write command */
#define	GPLF 0x54	/* gap length for format command */
#define	FDATA 0xe5	/* fill data fields during format */

/*
 * 82072 commands
 */
/* 0x00-0x01 not defined */
#define	RDTRK		0x02
#define	SPECIFY		0x03
#define	SNSDSTAT	0x04
#define	WRTCMD		0x05
#define	RDCMD		0x06
#define	RECALIBRATE	0x07
#define	SNSISTAT	0x08	/* Sense Interrupt Status */
#define	WRTDEL		0x09	/* Write Deleted Data Sector */
#define	RDID		0x0A	/* Read Identifier */
#define	MTONOFF		0x0B	/* motor on/off */
#define	RDDEL		0x0C	/* Read Deleted Data Sector */
#define	FMTTRK		0x0D	/* Format Track */
#define	DUMPREG		0x0E	/* Dump Registers */
#define	SEEK		0x0F	/* Seek */
/* 0x10-0x12 not defined */
#define	CONFIGURE	0x13
/* 0x14-0x1F not defined */

/*
 * Modifier bits for the command byte
 */
#define	MT		0x80
#define	MFM		0x40
#define	SK		0x20

#define	MOT		0x80


#define	SECSIZ512	0x02
#define	SSSDTL		0xff	/* special sector size */

#define	NCBRW		0x09	/* number cmd bytes for read/write cmds */
#define	NRBRW		0x07	/* number result bytes for read/write cmds */

/* 82072 results */
/* status reg0 */
#define	IC_SR0		0xc0	/* interrupt code */
#define	SE_SR0		0x20	/* seek end */
#define	EC_SR0		0x10	/* equipment check */
#define	NR_SR0		0x08	/* not ready */
#define	H_SR0		0x04	/* head address */
#define	DS_SR0		0x03	/* drive select */

/* status reg1 */
#define	EN_SR1		0x80	/* end of cylinder */
#define	DE_SR1		0x20	/* data error */
#define	OR_SR1		0x10	/* overrun/underrun */
#define	ND_SR1		0x04	/* no data */
#define	NW_SR1		0x02	/* not writable */
#define	MA_SR1		0x01	/* missing address mark */

/* status reg3 */
#define	WP_SR3		0x40	/* write protected */
#define	T0_SR3		0x10	/* track zero */

/* DOR - Digital Output register - 82077 only */
#define	EJECT   	0x80	/* eject diskette - was in Auxio */
#define	MOTEN   	0x10	/* motor enable bit */
#define	DMAGATE 	0x8	/* must be high to enable interrupts */
#define	RESET   	0x4	/* reset bit */
#define	DRVSEL  	0x3	/* drive select */
#define	ZEROBITS	0x22	/* the rest of the bits should be zero */

/* DIR - Digital Input register - 82077 only */
#define	DSKCHG  0x80		/* diskette was changed - was in Auxio */

#ifndef	_ASM
#define	Moton_delay	(drv_usectohz(750000))		/*
							 * motor on delay
							 * 0.75 seconds
							 */
#define	Motoff_delay	(6 * drv_usectohz(1000000))	/*
							 * motor off delay
							 * 6 seconds
							 */

/* for main status and fifo registers on chip */
#define	Msr(fdc)	(*((fdc)->c_control))
#define	Dsr(fdc)	(*((fdc)->c_control))
#define	Dor(fdc)	(*((fdc)->c_dor))
#define	Dir(fdc)	(*((fdc)->c_dir))
#define	Fifo(fdc)	(*((fdc)->c_fifo))
#define	Set_dor(fdc, bit, flag)	\
	{if (flag) Dor(fdc) |= bit; else Dor(fdc) &= ~bit; }
#endif	/* !_ASM */

/*
 * Definitions and structures for the floppy Auxiliary Input/Output register
 * on sun4[cm] machines.
 *
 *		07   06   05   04   03   02   01   00
 *	sun4c	1    1    DEN  CHG  SEL  TC   EJCT LED
 *	sun4m   1    1    DEN  0    IMUX 0    TC   LED
 *
 * The auxio register is designed poorly from a software perspective.
 *  a) it supports other functions as well as floppy
 *  b) TC is at a different bit position for sun4c versus 4m
 */

/*
 * Bits of the auxio register -- input bits must always be written with ones
 */

#define	AUX_MBO		0xF0		/* Must be written with ones */
#define	AUX_MBO4M	0xC0		/* Must be written with ones */

/*
 * NOTE: whenever writing to the auxio register, or in AUX_MBO!!!
 */

#define	AUX_TC4M	0x02	/* 4m Floppy termnal count (put) */
			/* 1 = transfer over */
#define	AUX_TC		0x04	/* 4c Floppy terminal count (oput) */
			/* 1 = transfer over */
#define	AUX_DENSITY	0x20	/* Floppy density (Input) */
			/* 1 = high, 0 = low */
/*
 * sun4c additional floppy auxio bits
 * sun4m uses internal dor for these bits
 */

#define	AUX_DISKCHG	0x10		/* Floppy diskette change (input) */
			/* 1 = new diskette inserted */
#define	AUX_DRVSELECT	0x08		/* Floppy drive select (output) */
			/* 1 = selected, 0 = deselected */
#define	AUX_EJECT	0x02		/* Floppy eject (output,NON inverted) */
			/* 0 = eject the diskette */

#ifdef	__cplusplus
}
#endif
#endif	/* !_SYS_FDREG_H */
