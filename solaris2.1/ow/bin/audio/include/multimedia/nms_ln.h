/* @(#)nms_ln.h 1.1 89/12/31 */

#ifndef _nms_ln_h
#define _nms_ln_h

/******************************************************************************
FILENAME:		ln.h

MRU:	890207

DESCRIPTION:
    Include file for VBX driver for SunOS.  Contains system configuration
parameters, various mnemonic constants, and definitions of the data structures
used by the driver.

CALLING FORMAT AND ARGUMENT DESCRIPTIONS:

OTHER DATA ACCESS, OTHER ACTIONS:

COMMENTS:

Copyright 1989 by Natural Microsystems.  All rights reserved.
*****************************************************************************/


/* The first set of constants define the system configuration and may be changed
to better suit a particular system.  */

#define NLN	7
			/* Number of possible lines.  The standard VBX/I board
			    supports 7 different DIP switch settings at address
			    0x168,0x248,0x148,0x228,0x3e8,0x128, or 0x2e8 */

#define BKSIZ    8
			/* This block size is the # of words passed during
			    each 125uS interrupt on the board.	Depends mainly
			    on host machine speed and efficiency of xfer loops
			    in lnintr() of ln.c.  Too large results in
			    catastrophic loss of interrupts on board; too small
			    results in poor performance.  See ME/2 manuals for
			    more description.  Recoding of loops in ln.c in
			    assembly language has been accompanied by setting
			    this to 8.  */

#define KBUFSZ	10000
		       /* Two buffers of this size will be allocated in the
			    kernel for each open line.	This sets a maximum
			    for buffers passed to the driver using ioctl().
			    During 24kbps speech, a 10K buffer means that
			    each line must be serviced at user level once every
			    three seconds.  */



/* The rest of the mnemonic definitions are subject to change only during
development.  */

#define LNU(dev)    (minor(dev))

#define LPPRI	    (PZERO+1)	    /* Read sleep is interruptible */


/* Board I/O register size and offsets. */

#define BDREGSZ     8		    /* Eight bytes of I/O registers */

#define BDDATA	    0		    /* To read and write board data */
#define BDCMD	    1		    /* To write board commands */
#define BDSTAT	    2		    /* To read board status register */

#define BDPIOFF     2		    /* Write to turn prog ctl int off */
#define BDDIOFF     4		    /* Write to turn data interrupt off */
#define BDDION	    5		    /* Write to turn data interrupt on */
#define BDRSTON     6		    /* Write to assert a board reset */
#define BDRSTOFF    7		    /* Write to lift board reset */


/* For interrogating board status from BDSTAT */

#define WRTMSK	    1		    /* =1 after PC write before 320 read */
#define RDMSK	    8		    /* =1 after 320 write before PC read */


/* Commands to the board from the driver */

#define FRMACK	    0		    /* Frame transfer complete */
#define FRMNAK	    0x80	    /* No frame ready in driver */


/* Events from the board recognized by the driver */

#ifndef RSTDN
#define RSTDN	    1		    /* Board reset completed OK */
#define FRMREQ	    3		    /* Frame transfer request */
#define BLKTAK	    4		    /* Board ready for block transfer */
#define BRQERR	    5		    /* No frame ready on board */


/* Events generated in the driver */

#define EMPTY	    0		    /* No event to send up */
#define BUFDONC     0x18	    /* Buffer done; next started */
#define BUFDONQ     0x19	    /* Buffer done; no other available */
#define READTO	    0x1a	    /* Read timed out without board event */
#define READWK	    0x1c	    /* QWAKE command used to wake read */
#define CLOSED	    0x1d	    /* Closing the line wakes read */
#define QFULL	    0x1e	    /* Event queue full; events lost */
#define BXERR	    0x1f	    /* Problem in driver during block xfer */
#endif


/* Commands handled internally to the driver - range and ID */

#define INTCMDB     0x18	    /* Start of internal command range */
#define INTCMDE     0x1e	    /* End of internal command range (incl) */

#ifndef NEXTBUF
#define NEXTBUF     0x18	    /* Submit a follow on buffer */
#define DRVSTAT     0x19	    /* Retrieve driver static data for line */
#define QREAD	    0x1a	    /* Read an event from the event queue */
#define QWAKE	    0x1b	    /* Queue a RDWAKE event (wake a read) */
#define QFLUSH	    0x1c	    /* Flush the event queue */
#define BFLUSH	    0x1d	    /* Flush the buffer queue */
#endif
#define GETBUF	    0x1e	    /* Get data from buffer coming UP */


/* Error codes of our own definition returned by the driver. */

#ifndef STNYOP
#define STNYOP	    0xc081	    /* Device not yet open; close or ioctl */
#define STALOP	    0xc082	    /* Device already open; open */
#define STHPOP	    0xc083	    /* Problem resetting board on open */
#define STCMTO	    0xc084	    /* Timeout sending command to board */
#define STBSYV	    0xc085	    /* Buffer channel busy on cmd with bufs */
#define STBOVR	    0xc086	    /* Buffer channel full on NEXTBUF */
#define STRDLK	    0xc087	    /* Read attempt while previous in progress*/
#define STGIOP	    0xc088	    /* IOCTL parameter error */
#endif
#define STGBIU	    0xc089	    /* Both buffers in use on GETBUF */
#define STGBMT	    0xc08a	    /* No buffers coming up on GETBUF */
#define STKBSZ	    0xc08b	    /* Kernel buffer size exceeded */


/* Miscellaneous */

#define DOWNMSK     1		    /* Buffer direction bit for down (play) */
#define UPMSK	    2		    /* Buffer direction bit for up (record) */

#define OQSIZ	    64		    /* Size of driver event queue */

#define CMDDELAY    500 	    /* uS to wait for init or clear channel */


/* The following are data structure definitions for the driver.  Instances are
at the top of ln.c.  */

/* The buffer control structure below contains info for one of the two queued
buffers on its way to the board.  This structure only exists within the overall
static data for each line which follows.  The .bpad member holds the pointer to
one of the two kernel buffers from open of a line until close.	A completely
clear buffer is defined as one with both .bdir and .bnfrms =0.	A buffer need
only have .bnfrms =0 to be considered clear for submitting a command or a follow
on buffer with NEXTBUF.  A buffer to be retrieved with GETBUF must have the
UPMSK bit set in .bdir and if it is in the "next" buffer position, must also have .bnfrms = 0.  The .bfrmct member is bumped but not used in the driver - it is provided as a convenience for upper level code and must be interrogated using
DRVSTAT.  */

struct bctl
    {
    caddr_t bpad;		    /* Kernel buffer address */
    caddr_t bcpad;		    /* Address of current frame in buffer */
    short bdir;	                    /* Direction bits - both if transcode */
    short bfrmsz;                   /* Size of each frame in words */
    short bnfrms;                   /* Number of frames left in buffer */
    long bfrmct;		    /* Current frame count */
    };


/* The following structure is static data for each line.  Contains all useful
info except for interrupt search tables which must survive from one driver call
or one interrupt to the next.  The event queue is a ring with pointers equal
when empty.  Attempt to stuff with .lnquwp pointing just before .lnqurp
results in previous two entries being clobbered with QFULL followed by the
event which caused the overflow. */

struct linedt
    {
    short physln; 		    /* Physical line # = unit # */
    short lnioad;		    /* Base I/O address of this line */
    short brdid;		    /* Reserved for firmware version # */
    short opnflg;                   /* =1 while line is open; =0 when closed */
    short bdstat; 		    /* Status read from board at BDSTAT */
    struct bctl cb;		    /* Current buffer control structure */
    struct bctl nb;		    /* Next buffer control structure */
    char lnqueue[OQSIZ];	    /* Event queue */
    caddr_t lnqurp;		    /* Event queue read pointer */
    caddr_t lnquwp;		    /* Event queue write pointer */
    short rdlock; 		    /* =1 while reading to prevent another */
    short rdtoflg;		    /* =1 when read wakes if timeout; else =0*/
    };


/* The following is the parameter buffer header which is pointed to by the
"data" argument of an ioctl() call.  The first member .pbnparm indicates how
many word sized parameters are to be found immediately following the header for
passing down with the command.	Note that the buffer pointer is in user space
while those in the bctl structure above are in kernel space.  Otherwise, the
members have definitions just like their counterparts in the bctl structure. If
the .pbnfrms member is nonzero, .pbdbuf must point to a valid data buffer. */

struct parmbh
    {
    short pbnparm;		    /* # of word sized parameters after hdr */
    short pbdir;		    /* Direction bits - both if transcode */
    short pbfrmsz;		    /* Size of each frame in words */
    short pbnfrms;		    /* Number of frames left in buffer */
    long pbfrmct;		    /* Current frame count */
    caddr_t pbdbuf;		    /* Address of data buffer in user space */
    };


/* The following limit is imposed by the size of the data arg which may be
passed on an ioctl() call. */

#define MAXNPRMS       (127-((sizeof (struct parmbh))>>1))


/* And finally a structure to include both the header and any possible parameters. */

struct parmar
    {
    struct parmbh pbh;
    short parm[MAXNPRMS];
    };	

#endif /* ! _nms_impl_h */
