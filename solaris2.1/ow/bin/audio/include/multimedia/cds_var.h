/*	@(#)cds_var.h 3.6 89/09/21 SMI	*/
/* Copyright (c) 1988 by Sun Microsystems, Inc. */

/*
 * CD/I Simulator Driver interface
 */
#ifndef _nmw_cds_var_h
#define _nmw_cds_var_h

#include <cds_reg.h>

/*
 * Define ioctl() operations
 */
#define CDIOC_DKMAP	_IOW(C, 101, Cdioc_dkp)	/* specify disk map */
#define CDIOC_PLAY	_IOW(C, 102, CDIblock)	/* start play */
#define CDIOC_RECORD	_IOW(C, 103, CDIblock)	/* start record */
#define CDIOC_STOP	_IOR(C, 104, CDIblock)	/* stop play/record */


/*
 * Definitions for CDIOC_DKMAP
 */
typedef u_long CDIblock;	/* (((60 * AMIN) + ASEC) * 75) + AFRAME */

typedef enum {
	/* defined CD/I sector modes */
	CD_ZERO = 0,		/* data block zeroed */
	CD_ROM = 1,		/* 2048 data bytes with ECC */
	CD_I = 2,		/* 2336 data bytes unscrambled */

	/* other modes */
	CD_HOLE = -1,		/* invalid sector (e.g., ERROR) */
	CD_NULL = -2,		/* invalid sector (e.g., HALT) */
	CD_AUDIO = -3,		/* 1176 sound samples (588 L/R pairs) */
	PCM_MONO = -4,		/* 1176 mono sound samples */
	CDI_SECTOR = -5,	/* XXX - 2352-byte unscrambled sector */
	CDI_FORM1 = -6,		/* XXX - 2056 subhdr and data bytes */
	CDI_FORM2 = -7,		/* XXX - 2332 subhdr and data bytes */

	INPUT_DATA_BLK = -8,	/* XXX - 2352 data bytes */
	INPUT_SUBCODE_BLK = -9,	/* XXX - 96 subcode bytes */
	INPUT_DATA_AND_SUBCODE_BLK = -10,	/* XXX - data and subcodes */
} CDImode;

#define	CD_I_BLKSIZ		2336	/* data bytes in a CDI sector */
#define	CD_ROM_BLKSIZ		2048	/* bytes in a cd-rom data block */
#define	CD_AUDIO_BLKSIZ		2352	/* bytes in an audio block */
#define	PCM_MONO_BLKSIZ		1176	/* bytes in a mono audio block */
#define	CDI_SECTOR_BLKSIZ	2352	/* bytes in a CDI sector */
#define	CDI_FORM1_BLKSIZ	2056	/* bytes in a FORM-1 sector */
#define	CDI_FORM2_BLKSIZ	2332	/* bytes in a FORM-2 sector */
#define	SUBCODE_BLKSIZ		96
#define	INPUT_BLKSIZ		CDI_SECTOR_BLKSIZ



#if defined(KERNEL) || defined(SIMULATOR)

/* Data structures used only by the driver */

/*
 * Driver-internal Simulator Control Table map entry
 */
typedef struct {
	Cds_sct		sct;		/* copy of original SCT entry */
} Cds_sctmap;

/*
 * Per-device data and state information
 */
typedef struct cds_device {
	/* Kernel State area */
	struct cds_ctlr	*cds_addr;	/* host virt addr of control regs */
	struct {
	unsigned	open : 1,	/* TRUE if device is open */
			closing : 1,	/* TRUE if close() in-progress */
			selwait : 1,	/* TRUE if select() waiting */
			play : 1,	/* TRUE if PLAY, else RECORD */
			error : 1, 	/* TRUE if error occurred */
			rc : 1,		/* TRUE if remote control data */
			nocds : 1,	/* TRUE if cds offline */
			nosct : 1,	/* TRUE if out of SCT entries */
			drain : 1,	/* TRUE if waiting for CDS to halt */
			enabled : 1,	/* TRUE if CDS play/record enabled */
			pause : 1	/* TRUE if CD/I pause in-progress */
			;
	} cds_state;			/* device state */
	u_int		cds_error;	/* most recent error code */
	u_long		cds_remotecmd;	/* most recent remote control cmd */
	u_int		cds_sleeping;	/* TRUE if sleep in-progress */
	u_int		cds_intflg;	/* set TRUE on interrupt receipt */
#ifdef KERNEL
	int		cds_spl;	/* spl level of interrupt	*/
	struct proc	*cds_proc;	/* controlling process		*/
	struct proc	*cds_sel;	/* select pending		*/
#else /*SIMULATOR*/
	int		cds_proc;	/* dummy value			*/

	/* User-level Simulator Control Area */
#endif /*SIMULATOR*/

	/* Disk Map area */
	u_int		cds_blocks;	/* # CD disk blocks in map	*/
	caddr_t		cds_map;	/* ptr to disk map		*/
	u_int		cds_mapsiz;	/* # bytes in disk map		*/
		/*
		 * cds_front refers to the segment of the disk map that
		 * should be mapped in the next SCT available entry.
		 *
		 * cds_back refers to the segment of the disk map to which
		 * the oldest SCT entry refers (needed for RECORD).
		 */
	caddr_t		cds_front;	/* next segment to map */
	caddr_t		cds_back;	/* oldest mapped segment */

	/* Simulator Control Table area */
	struct cds_sct	*cds_sctaddr;	/* host virtual address of SCT */
	u_int		cds_sctentries;	/* # entries in SCT */
	u_int		cds_sctfill; /* (cds_sctall) SCT allocation entry ptr */
	u_int		cds_sctdrain;	/* ptr for finding used entries */
	Cds_sctmap	*cds_sctmap;	/* ptr to host SCT map array */

	/* Simulator Buffer Memory Allocation area */
	u_long		cds_memaddr;	/* host virtual addr of buffer memory */
	u_long		cds_memsiz;	/* # bytes of buffer memory */
	u_long		cds_memmin;	/* min # bytes per chunk */
	u_long		cds_memmax;	/* max # bytes per chunk */
	struct map	*cds_memmap;	/* ptr to allocation map */
	u_int		cds_mementries;	/* # entries in allocation map */
} Cds_device;


/* bracket these debugging printfs with {} when used after an 'if' statement */
#define D1PRINTF  if (CDSdebug & 0x01) cdserror		/* unusual errors */
#define D2PRINTF  if (CDSdebug & 0x02) cdserror		/* special cases */
#define D3PRINTF  if (CDSdebug & 0x04) cdserror		/* trace */
#define D4PRINTF  if (CDSdebug & 0x08) cdserror		/* interrupt trace */
#define D5PRINTF  if (CDSdebug & 0x10) cdserror		/* timing trace */
#define D6PRINTF  if (CDSdebug & 0x20) cdserror		/* subr trace */
#define SPINWAIT  (CDSdebug & 0x100)		/* cpu intensive polling */
#define FAKEPLAY  (CDSdebug & 0x200)		/* cycle thru buffer */
int	CDSdebug;

int	CDSpage;
int	CDSdelay;
int	CDSval;
int	CDSwaits;
int	CDSnowaits;
int	CDSpagemask;
int	CDSmemsegs;
int	CDSminbufs;
int	CDSmemmin;
int	CDSsctsize;

char	*cds_errormsg[];		/* CDS error strings */

int	cds_start();			/* start play/record */
void	cds_interrupt();		/* CDS interrupt handler */
u_long	cds_mapmemory();		/* get mapping for CDS buffer */

/* disk map routines */
int	cds_set_mapptr();		/* set pointer in disk map */
u_long	cds_transfersize();		/* next transfer size from disk map */
int	cds_playdata();			/* copy data to CDS memory */
void	cds_update_pos();		/* add a constant to disk map ptr */


#ifndef TRUE
#define TRUE	(1)
#define FALSE	(0)
#endif /*!TRUE*/

#endif /*KERNEL||SIMULATOR*/


#ifdef SIMULATOR

#ifdef ISSIG
#undef ISSIG
#endif
int	CDShalt_signal;
#define ISSIG(x,y)		(CDShalt_signal)

void	cdserror();

#define sleep(x,y)		(sigpause(0), CDShalt_signal)

#include <malloc.h>
#define kmem_alloc(size)	(long)malloc((unsigned)size)
#define kmem_free(m, size)	(void)free((char *)m)

#else	/*KERNEL*/

#define cdserror	(void) printf

#endif /*KERNEL*/

#endif /*!_nmw_cds_var_h*/
