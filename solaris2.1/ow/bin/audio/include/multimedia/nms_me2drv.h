/* @(#)nms_me2drv.h 1.1 89/12/31 */

#ifndef _nms_me2drv_h
#define _nms_me2drv_h

/******************************************************************************
FILENAME:	 me2drv.h

MRU:	890110

DESCRIPTION:
       The functions (request packet function codes) which are supported by
       the ME/2 driver are described here along with error codes to be
       returned in the request packet header.  Most communication and
       activity is handled with generic IOCTL requests.  Those IOCTL calls
       which are for the driver itself or for functions built into the
       firmware on the board are described in detail here.

       This module is to be included in any C routine which plans to issue
       IOCTL calls to the ME/2 driver for the driver itself or for the
       TMS320 operating system or speech environment.  Other IOCTL calls
       for overlays downloaded to the board are handled with a separate
       include file supplied for each overlay.

CALLING FORMAT AND ARGUMENT DESCRIPTIONS:

       See the OS/2 manuals for the format of a general request packet and
       for IOCTL requests in particular.  The device driver itself is to be
       identified in config.sys by adding a line such as:

device=c:/me2/me2drv.sys /i:7 /b:10 /a:128,228,148,248,188,288

       where c:/me2 is the path where all ME/2 modules are kept.  All
       switches are optional, but if they are present they mean the
       following:

/i:N   chooses which hardware interrupt vector to install the ME/2 driver
       on.  All boards share the same vector.  In an AT, only vectors 3, 4,
       5, and 7 are available.	The default is 5.  If another vector is
       chosen, all boards must be modified to use the new vector.

/b:N   chooses the block size for transfers to the board.  Frames from the
       buffers described below will be segmented into blocks of this size
       with one block sent each 125uS.	Blocks too small will waste CPU
       time since interrupt service does not return to task level between
       blocks of a frame.  Blocks too large may seriously degrade board
       performance by causing 8kHz codec interrupts (speech, tones) to be
       missed.	The correct block size is primarily determined by machine
       speed; machine interrupts are turned off during the block transfer
       itself.	The block size N is in hex.  A block size larger than 14
       (20 decimal) should not be used because the TMS320 speed becomes the
       limitting factor.  The block size of 8 is the default and is
       appropriate for an 8MHz AT.  A single board running 24kbps speech
       will consume 4 blocks = 500uS each 20mS or about 2.5% of the
       processor for just data transfer to the board.  As a rough rule of
       thumb, choose a block size for an AT equal to the clock speed in
       MHz.  For a 6MHz AT, a block size of 6 moves 24kbps speech at 6
       blocks/frame or 4% of the processor; for a 12MHz AT, a block size of
       C (12 decimal) moves 24kbps speech in 3 blocks/frame or 2% of the
       processor.

/a:N,N,N,N,...	 selects I/O addresses to try for installing devices.  The
       default is to try to install 16 devices at the following addresses
       corresponding to the given device names:

       Device Name    Address (in hex)
       ===========    ================
       LINE0$	      168
       LINE1$	      248
       LINE2$	      148
       LINE3$	      228
       LINE4$	      3E8
       LINE5$	      128
       LINE6$	      2E8
       LINE7$	      108
       LINE8$	      188
       LINE9$	      288
       LINE10$	      1A8
       LINE11$	      2A8
       LINE12$	      1C8
       LINE13$	      2C8
       LINE14$	      328
       LINE15$	      348

       The actual I/O addresses in use will be the given address plus the
       next seven (xx8-xxF).  If some boards are not found, there will be
       gaps in the names of available devices after installation is
       complete.  At higher levels of ME/2, these physical devices may be
       mapped to logical line numbers to induce more desirable ordering.
       If any of these 16 address spaces conflicts with other hardware in
       the machine, the /a: switch may be used to keep the driver from
       trying those other addresses.  If the /a: switch is present, only
       those I/O addresses (in hex separated by commas) after the /a: will
       be tried, and furthermore, the addresses in order will be assigned
       sequential device names starting with "LINE0$" upward.  As for the
       default set, if a board is not found at some of the specified
       addresses, there will be gaps in the list of available device names
       after installation is complete.

OTHER DATA ACCESS, OTHER ACTIONS:

COMMENTS:

Copyright 1988 by Natural Microsystems.  All rights reserved.
*****************************************************************************/



/*
		 Function Calls Supported by the ME/2 Driver
		 ===========================================

	Only four of the functions are supported for the ME/2 driver:  Init
    (code =0), Open (=13), Close (=14), and Generic IOCTL (=16).  Init will be
    called only on boot during driver installation.  Init will be called for
    each possible board in turn and will not return failure but may return
    indicating no boards were installed.  The Open function may return failure
    if the device is already open or if the board does not respond (unlikely
    since it has already responded during initialization).  The Close and IOCTL
    functions will return failure if they are called from a process whose ID
    does not match that of the process initially opening the device or if the
    device is not yet open.  IOCTL functions for the board itself may fail if
    the board is not ready to accept a command within 125uS (never blocks;
    requests never queued).  The driver is considered BUSY if there are buffers
    waiting for output that have not been consumed yet.  A command with neither
    parameters nor data may be issued while BUSY, but a command with parameters
    and/or data issued while BUSY will fail except for those with IOCTL function
    codes 0x10-0x15 which are handled immediately within the driver without
    buffers being queued.  The NEXTBUF IOCTL call may be issued while BUSY with
    only one buffer queued, but will fail indicating buffer overflow if issued
    with two buffers queued.  When no buffers are queued, the driver returns
    DONE status.  Two of the events listed below under DRIVER EVENTS are not
    related to specific IOCTL calls.  When a Close is issued on the device, the
    event CLOSED is sent to wake any task hanging on a QREAD IOCTL call.  Also
    if an event comes from any source and the queue is full, the last two events
    on the existing queue will be destroyed to insert first the QFULL event and
    then the event that caused the overflow.

	    The following mnemonics identify bits of the status returned in
       the request packet after a device call.	The first (STDONE) will
       always be returned.  If an error has occurred, one of the second set
       will be added to the first.  If an error condition is returned, the
       caller may assume that the command was ignored with the device left
       in the state it had just before the call.  Note that on an error,
       OS/2 will convert the upper byte to 0xFF and return the result from
       the DosDevIOCTL call.
*/

#define     STDONE    0x100	/* no output buffers are queued */

#define     STBADC    0x8003	/* unsupported request command code */
#define     STGENF    0x800C	/* general command failure */
#define     STPIDV    0xC080	/* process ID violation */
#define     STNYOP    0xC081	/* device not yet open */
#define     STALOP    0xC082	/* device already open */
#define     STHPOP    0xC083	/* hardware problem on open */
#define     STCMTO    0xC084	/* timeout issuing command to hardware */
#define     STBSYV    0xC085	/* busy violation - buffers queued */
#define     STBOVR    0xC086	/* buffer queue overflow (NEXTBUF) */
#define     STRDLK    0xC087	/* read lock error - already reading */
#define     STGIOP    0xC088	/* general IOCTL parameter error */




/*
	 ME/2 IOCTL Calls to Driver, TMS320 OS, and Speech Environment
	 =============================================================

	    The following commands may be given and events may be
       expected from the operating system and speech environment levels
       of the ME/2 board.  Note that all command and event bytes for the
       operating system have upper 3 bits 0, and all command and event
       bytes for the speech environment have upper 3 bits 1.  The same
       structure will later be used for commands to overlays which may
       install themselves such as to use command and event codes with
       upper 3 bits 2-7.  The four relevant slots in an IOCTL call are
       function group, function code, parameter buffer address, and data
       buffer address.	The function group will be the same (value 0x80)
       for all calls to the board since 320 OS, speech environment, and
       overlays are distinguished in the command byte itself.  Then
       different function groups may be used for upper levels of ME/2 if
       desired.

	    A command to the board itself may or may not have parameters
       and/or data.  Internally, the mechanism for transferring information
       to the board will treat parameter and data buffers identically, but
       header information for both will be passed to the driver only in the
       parameter buffer.  The structure of the parameter buffer for all
       commands with either parameters or data is as follows:


       struct parmhdr
	    {
	    int nparms; 	 # of words of parameters after header
	    int direction;	 direction of data buffer frames
	    int framesize;	 size of data buffer frames
	    int nframes;	 number of data buffer frames
	    long framecount;	 current data buffer frame count
	    };


	    If an IOCTL call requires neither parameters nor data, both
       parameter and data addresses must be zero.  If an IOCTL call
       requires only parameters and not data, the data address must be
       zero, nparms must be nonzero, and the rest of the header is ignored
       but must be present.  If an IOCTL call requires only data and not
       parameters, both addresses must be nonzero, nparms must be zero, and
       the rest of the header is used for the data buffer.  The parameters
       (counted in words) must immediately follow framecount in the header.
       For each command that requires parameters, the above structure is
       included in another structure particular to the command as described
       below.  The data buffer for a command with parameter buffer:

       struct parmhdr cparms;

       must be structured as follows:

       struct buffer
	    {
	    struct frame
		 {
		 int framedata[cparms.framesize];
		 }
		 framearray[cparms.nframes];
	    };

	    The contents of particular frames both for parameter and data
       buffers has significance only to individual commands.  The direction
       word has only least significant 2 bits used.  The driver (not
       TMS320) controls the direction of a frame transfer based on these 2
       bits.  If only bit 0 is 1, the transfer is only down to the board.
       If only bit 1 is 1, the transfer is up from the board.  If both bits
       are 1, this is a buffer of transcoder frames and on each frame
       request, first a frame will be transferred down to the board and
       then a frame will be transferred up from the board overwriting the
       data just transferred down (on the TMS320 side, the data must reside
       in different sequential locations to accomplish this).  Both bits
       set to 0 is illegal.  All frames of a buffer must be of the same
       size.  The driver will make a further division of frames into blocks
       for the transfer based on machine speed, etc.  but this is
       transparent to the structure of the buffer.  The frame count may be
       an arbitrary long value determined by the application.  The frame
       count is incremented as an indication to the application which data
       the driver is currently working on; current value may be determined
       by a status read.

	    The driver will internally treat parameter and data buffers
       identically, and will create for the parameter buffer the following
       information equivalent to that passed for the data buffer.  The
       direction will always be down (= 1).  The frame size will equal
       nparms and will generally be 8 or less (is so for all OS and speech
       environment commands) but may be larger if necessary for a
       particular overlay.  The number of frames will be 1.  The frame
       count will not be significant and will be set to 0.  The address of
       the buffer will start immediately after framecount.

	    For each IOCTL call, the syntax will be to give its command as
       a mnemonic assigned a single hex byte value, its parameters as a C
       structure with nparms filled in, a description of the data buffer's
       frame contents, and a description of flow of control including
       events to be expected in response to a command as a mnemonic
       assigned a single hex byte value.

*/



/*     **********     DRIVER COMMANDS	  **********

	    This is a special group of commands and events between 0x18 and
       0x1F (upper end of the OS group) that is reserved for
       operations in the driver that never make it to the board level.
       These are kept with the same function group (0x80) as that for all
       commands which make it to the board.
*/


/* Command  -  Submit the next buffer of data for a command which
       requires multiple data buffers.	*/

#define     NEXTBUF   0X18

       /* Parameters  -  only for data

struct nxtbprms
       {
       struct parmhdr phdr = {0};
       };			      */

       /* Data	-  depends on initial command for which this is a follow
       up buffer  */

       /* Flow of Control and Events - If a command has supplied both
       parameters and a data buffer, this command should not be issued
       (will fail) until the BUFDONC event comes up indicating that the
       parameter buffer has been processed.  If a command has supplied only
       a data buffer, this command may be issued immediately to supply a
       second data buffer.  In either case, subsequent issuances of this
       command should follow BUFDONC events.  The last buffer submitted
       will have been processed when the BUFDONQ event is received.  */


/* Command  -  Provides status information about the driver level which
       includes information on this board's hardware ID, buffers, queue,
       and read status (read pending or not).  */

#define     DRVSTAT   0x19

       /* Parameters  -  only for data

struct dsttprms
       {
       struct parmhdr phdr = {0,2,??,1,0L};
       };					*/

       /* Data	-  For consistency, the same header will be used here as
       for buffers where the information gets to the board level.  In
       this case, however, the information will be filled in immediately
       by the driver.  Direction is up, framesize is as much status info as
       desired up to the maximum described below, nframes is 1, and
       framecount is ignored.  The status returned is simply the device's
       data segent in the driver.  See ME2DRV.MAC for information on the
       complete status available up to the 50 words used by each device.
       The most useful of the status information returned is described
       by the following C structure.

	  struct drvstat
	       {
	       int physln;     Physical line # (order in driver)
	       int lnioad;     I/O address of the board
	       int brdid;      Hardware ID; last word of ROM
	       int opnflg;     =1 to indicate board opened
	       int lnpid;      Process ID of owner (self)
	       int bdstat;     Board status as read at I/O base +2
	       long cblhand;   Current buffer lock handle (see OS/2)
	       long cbpad;     Current frame physical address
	       int cbdir;      Direction: 1,down; 2,up; 3,transcode
	       int cbfrmsz;    Current buffer frame size
	       int cbnfrms;    Number of frames left in buffer
	       long cbfrmct;   Frame count at current frame
	       };
       */

       /* Flow of Control and Events  -  Since there is no interaction
       with the board, the information will be available on return from
       the command and therefore no event is needed.  Note that the data
       buffer does not affect the queue of output buffers and may be issued
       during another command which is using those buffers. */


/* Command  -  Reads from the queue of events.	There are options for
       sleeping or returning immediately, but no option for reading an
       event nondestructively (leaving it in the queue). */

#define     QREAD     0x1A

       /* Parameters  -  A single long parameter (low word first)
       specifies the time a read should sleep before returning without an
       event coming up.  The value 0L means return immediately while the
       value -1L means sleep forever.

struct qrdprms
       {
       struct parmhdr phdr = {2,2,1,1,0L};
       long qrdtime;
       }					*/

       /* Data - Only a single event is returned at the specified address
       in all cases.  Note that read timeouts or interruptions are turned
       into events as well.  For consistency in treating all transfers as
       words, the event is placed at the address indicated and the next
       byte is cleared to 0 to form an int in the range 0 to 255.  */

       /* Flow of Control and Events - When the read is issued, first the
       queue is checked.  If an event is waiting, it is returned in the
       data buffer as described above.	If no event is waiting, the sleep
       time is checked.  If it is zero, the event EMPTY below is returned.
       If the time is nonzero, the task is blocked with the given sleep
       time (maybe forever).  When an event is placed in the queue from any
       source, it will wake the task and the event will be returned.  If
       the sleep timeout has occurred, the event READTO will be returned.
       If the operating system has interrupted and awakened the sleeping
       task, the READINT code will be returned.  This waking may also be
       caused by the following IOCTL command QWAKE directly.  Therefore,
       EMPTY, READTO, READINT, READWK, and CLOSED all indicate there is
       nothing in the event queue but that the read is returning anyway for
       a variety of reasons.  Note that the buffers identified by this
       command do not affect the output queue of buffers so that read may
       be issued during another command which is using those buffers.  */


/* Command  -  Wakes a sleeping QREAD. */

#define     QWAKE     0x1B

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  If there is a sleeping QREAD,
       the event READWK is placed on the queue and the task is awoken.
       If no read is sleeping, the event is placed on the queue anyway. */


/* Command  -  Flushes all events currently in the queue.  No effect if
       none are in the queue. */

#define     QFLUSH    0x1C

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  Events are flushed from the
       queue before the call returns. */


/* Command  -  Flushes all buffers currently waiting in the output
       queue. No effect if none are in the queue. */

#define     BFLUSH    0x1D

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  Internal driver information on
       queued buffers is cleared and buffer areas are unlocked before the
       call returns. */



/*     **********	 DRIVER EVENTS	     **********

	    These events are generated in the driver to indicate state of
       buffer and queue processing which is unknown at the board level.  At
       the low level inside the driver, a few other commands and events are
       used by the driver to communicate with the board for individual
       frame transfers.  These are not described here.
*/

#define     EMPTY     0 	/* No events are waiting in the queue */
#define     BUFDONC   0x18   /* Buffer done with one pending: #bufs 2->1 */
#define     BUFDONQ   0x19	/* Last buffer done: #bufs 1 -> 0 */
#define     READTO    0x1A	/* Event read sleep timeout occurred */
#define     READINT   0x1B	/* OS interrupt woke a sleeping read */
#define     READWK    0x1C	/* QWAKE call woke a sleeping read */
#define     CLOSED    0x1D    /* Read returned because device was closed */
#define     QFULL     0x1E	/* The event queue overflowed */
#define     BXERR     0x1F	/* Block transfer failure in driver. */





/*     **********    OPERATING SYSTEM COMMANDS	  **********

	    First come the operating system commands which include
       resetting the board, loading and running overlays, peeking and
       poking at TMS320 ports and data ram, and changing the program RAM
       bank in which the operating system and speech environment are
       running.

       HARDRST
       SOFTRST
       LOADMEM
       INSTALL
       DEINSTL
       PEEKMEM
       POKEMEM
       C2BANK0
       C2BANK1
       C2BANK2
       C2BANK3
       MUTEOFF
       MUTEON
       PEEKPRT
       POKEPRT
       LINEONH
       LINEOFH
       ATTNOFF
       ATTNON
*/



/* Command  -  Hard reset the board including the ports and bring up
       the operating system from scratch.  */

#define     HARDRST   0x01

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  Except under drastic
       circumstances, this should only be issued with overlay
       deinstalled and from speech environment level 0.  This command
       will undercut anything else in operation, reset port 2 and 3
       data to all 0's, and reinitialize the operating system state.
       Use of the physical reset line is somewhat stronger in that the
       interrupt mask resgister is reset whereas that register may not
       be touched in software.	Use of softreset below is weaker in
       that ports 2 and 3 are not cleared.  When completely reset, the
       RSTDN event is sent up to the PC.  */



/* Command  -  Soft reset the board leaving the ports alone but
       restarting the operating system from scratch.  */

#define     SOFTRST   0x02

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  Similar to hard reset except
       that ports 2 and 3 are not reset and the operating system is
       initialized with the current port 2 and 3 status internally.  */



/* Command  -  Loads data either to program RAM (0x800-0xFFF) or from
       all of program memory (0x0-0xFFF).  Generally used for
       downloading overlays but may also be used for downloading
       pieces of an overlay that is currently installed, or for
       reading any of program memory to examine board status, etc.  */

#define     LOADMEM   0x03

       /* Parameters - The first parameter indicates which memory bank
       to load to or from and should be one of the BANK mnemonics listed
       below only.  BANKC refers to the current OS bank.  The bank is
       inconsequential when loading from ROM.  The second argument is the
       word address in TMS320 program memory to load to or from.  For
       overlay loading, this will generally be 0x800.  Direction and size
       of transfer are determined by the data block below.

struct loadprms
       {
       struct parmhdr phdr = {2};
       int loadbank;		 memory bank to load to (from)
       int loadaddr;		 TMS320 address from 0x0 - 0xFFF
       };							 */
#define     BANKC    0x0
#define     BANK0    0xCE
#define     BANK1    0xDE
#define     BANK2    0xCF
#define     BANK3    0xDF

       /* Data	-  The direction specified in the data buffer header will
       determine whether the transfer is to or from TMS320 program
       memory with transcoding illegal.  The frame size should probably
       be limitted to 64 for overlay loading which uses 100 frames/sec
       but could go up to several hundred for 50 frame/sec algorithms.
       For multiple frame transfers, place almost all the data in the
       passed buffer using a standard sized frame, and submit any remainder
       in a subsequent LOADMEM with a single odd sized frame of data.
       A LOADMEM will terminate normally by running out of data to transfer
       so the data buffer submissions determine the size of the load.  Do
       not use NEXTBUF to submit subsequent buffers here in case there
       are system delays that prevent submitting the subsequent buffer
       before the previous buffer has run out. */

       /* Flow of Control and Events  -  After issuing the command, the
       first event to expect coming up should be BUFDONC within 10mS
       indicating the parameters have been transferred.  The data buffer
       will then be transferred at 10mS per frame with BUFDONQ coming up
       after the buffer is emptied.  Finally, a CMNDDN event coming up
       will signify that the LOADMEM is done.  */



/* Command  -  Runs code at fixed location 0x801 with argument nonzero in
       the current OS bank of the board which should assign a command
       task to process a set of functions for this overlay and do any other
       desired initialization.	This command will be successful only if no
       overlay is currently installed.	*/

#define     INSTALL   0x04

       /* Parameters  - none */

       /* Data	-  none */

       /* Flow of Control and Events  -  After command is issued and
       installation code has run, a CMNDDN event may be expected to come
       up.  After receiving a CMNDDN, any overlay specific commands may
       be used.  If an overlay was already installed, the event INSERR may
       be expected instead and no installation code will have been run.  */



/* Command  -  Runs code at fixed location 0x801 with argument zero in
       the current OS bank of the board which should deinstall the
       currently installed overlay.  This must include clearing all task
       assignments.  Any current or pending background tasks are killed or
       cleared automatically.  This command will succeed only if an
       overlay is currently installed.	*/

#define     DEINSTL   0x05

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  After the command is issued and
       the deinstallation code has run, a CMNDDN event may be expected.
       When the CMNDDN is received, the overlay's memory may be
       considered free for overwriting since no code in it will run again
       until a subsequent install.  If no overlay was installed when this
       command is issued, the INSERR event may be expected instead and no
       deinstallation code will have been run.	*/



/* Command  -  Peeks at a block of 8 words of TMS320 data ram memory.  In
       conjuction with usedef.asm, this will permit determination of
       various internal conditions of the operating system and speech
       environment.  It may also prove useful with certain overlays as a
       monitoring technique which does not require dealing with frame
       transfers.  */

#define     PEEKMEM   0x06

       /* Parameters - The single parameter gives the starting data
       ram address from 0 to 0x88.  Addresses 0 to 0x7f are on data ram
       page 0 and 0x80 to 0x8f are on data ram page 1.	Normally, but not
       necessarily, the parameter will be on an 8 word boundary.  The
       addressed word plus the next seven are supplied.  All operating
       system and speech environment data ram may be accessed with three
       peeks at loc 120 page 0, loc 0 page 1, and loc 8 page 1.

struct pekmprms
       {
       struct parmhdr phdr = {1,2,8,1,0L};
       int peekaddr;
       };				    */

       /* Data	-  Requires a single frame of size 8 and direction up.
       When reading operating system or speech environment data ram, see
       usedef.asm for interpretation of the 8 words received.  */

       /* Flow of Control and Events  -  After issuing the command, the
       first event received will be the BUFDONC indicating transfer of
       parameters finished.  Then a BUFDONQ will be received after all
       words have been transferred into the area supplied.  Finally a
       CMNDDN will indicate the peek command is complete.  */



/* Command  -  This command will place a single word anywhere in TMS320
       data ram.  It must be used with care, especially in operating
       system areas with bits changing dynamically.  */

#define     POKEMEM   0x07

       /* Parameters - The first parameter specifies a data ram
       address as for peeking above, except that since only a single word
       is involved, there is no limitation to 8 word boundaries or staying
       8 or more back from the end of ram.  The final parameter is the
       single word of data to be poked.

struct pokmprms
       {
       struct parmhdr phdr = {2,0,0,0,0L};
       int pokeaddr;
       int pokedata;
       };				   */

       /* Data	-  none */

       /* Flow of Control and Events  -  A BUFDONQ event may be expected
       when the transfer of parameters is complete followed by the CMNDDN
       event when the relevant word of data ram has been replaced.  */



/* Command  -  These four commands are used to change the board to
       running the operating system and speech environment from a
       different program memory bank.  The command code may be composed by
       adding the bank number from 0 to 3 to the command code for changing
       to bank 0.  No overlay may be installed while this is occurring.  In
       order not to overwrite possible overlay areas with moved OS or
       speech environment areas, the speech environment level should be the
       lowest number required by the overlays on each of the banks (old and
       new) involved when the change of bank takes place.  This may require
       either going to a lower level before the change or going to a higher
       level after the change.	*/

#define     C2BANK0   0x08
#define     C2BANK1   0x09
#define     C2BANK2   0x0A
#define     C2BANK3   0x0B

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  If an overlay is installed, the
       CBKERR event may be expected and no change will have taken place.
       Otherwise, the move will be made and one of the following events
       will signify the new operating system bank has been brought up;
       NOSBK0, NOSBK1, NOSBK2, or NOSBK3.  Any of the events stripped
       of its lower 2 bits will equal NOSBK0, and the lower 2 bits of any
       event indicate the new bank number from 0 to 3.	*/



/* Command  -  This command returns the current state of five TMS320 port
       registers without changing any.	It may be most useful in
       determining the telephone connection status.  */

#define     PEEKPRT   0x0E

       /* Parameters  -  only for data

struct pekpprms
       {
       struct parmhdr phdr = {0,2,5,1,0L};
       };				  */


       /* Data	-  Requires a single frame of size 5 and direction up to
       be specified.  The first word will contain the state as written to
       TMS320 port 2 with 8 bits corresponding to the 16 bit-on;bit-off
       commands.  The second is the equivalent for port 3 except that
       bits 6 and 7 for current bank will not be up to date.  The third
       through fifth words contain the status as directly read on ports 2
       through 4 of the TMS320.  See the hardware manual for the board
       and telstate.h for help in interpreting this information.  */

       /* Flow of Control and Events  -  After this command is issued,
       the BUFDONQ event may be expected indicating the status is in the
       buffer.	Immediately following will be the CMNDDN event indicating
       that the command is done.  */



/* Command  -  May modify any of the bits in ports 2 or 3 of the board.
       Must be used with care since changing some of these bits will
       interfere with system operation.  This command may be most useful
       in setting the telephone interconnect state.  */

#define     POKEPRT   0xF

       /* Parameters  -  The single parameter has three fields.  Bit 0
       specifies the desired final state of the port bit.  Bits 1-3
       indicate a number from 0 to 7 of the bit in the port to modify.
       Bits 4-5 are a number which should be 2 or 3 to select which port
       to modify.  See the hardware manual for the board and telstate.h
       to determine the function of each of the bits.

struct pokpprms
       {
       struct parmhdr phdr = {1,0,0,0,0L};
       int pokebit;
       };				   */

       /* Data	-  none */

       /* Flow of Control and Events  -  The BUFDONQ event may be
       expected to indicate that the parameter has been passed.  This
       will be followed by CMNDDN when the relevant bit has been set.  */


/* Command - The following set of 6 commands changes the state of bits in
       port 2 without requiring the transfer of parameters.  This permits
       them to be used during other operations in progress that are using
       the buffer transfer facilities such as play and record.	This is
       necessary for timely telephone interconnect control.  The commands
       thereby duplicate what is available from POKEPRT above.	See the
       hardware manual for more details on the function of each bit. */

#define     MUTEOFF   0xC	/* Turn MUTE off (local to outside line) */
#define     MUTEON    0xD	/* Turn MUTE on (local phone to internal) */
#define     LINEONH   0x10	/* Place outside line on hook */
#define     LINEOFH   0x11	/* Take outside line off hook */
#define     ATTNOFF   0x12	/* Do not attenuate to muted local phone */
#define     ATTNON    0x13	/* Attenuate to muted local phone */

       /* Parameters - none */

       /* Data - none */

       /* Flow of Control and Events - Bit will be set as requested and then
       TELCDN event will be sent up.  If requesting a state that was already
       in effect, no change will occur but TELCDN will still be sent. */



/*     **********     OPERATING SYSTEM EVENTS	  **********

	    The following events may be expected to come up through the
       driver as a result of operating sytem activity.	Most have been
       mentioned above in the context of various commands.  Events from
       0x0E to 0x17, however, have not been mentioned.	They must be
       considered serious system errors to be reported above and cause an
       abort.  They are likely to be due to an improperly running overlay
       and during development can give very useful debugging information.
*/

#define RSTDN	0x01	    /* board just finished reset (command 1 or 2)  */
#define CMNDDN	0x06	    /* command 3-7 or 0xE,0xF done		   */
#define TELCDN	0x07	    /* command 0xC,0xD,0x10-0x13 done		   */
#define NOSBK0	0x08	    /* just went to new OS bank 0		   */
#define NOSBK1	0x09	    /* just went to new OS bank 1		   */
#define NOSBK2	0x0A	    /* just went to new OS bank 2		   */
#define NOSBK3	0x0B	    /* just went to new OS bank 3		   */

#define CBKERR	0x0E	    /* change OS bank error (overlay or bkg active)*/
#define INSERR	0x0F	    /* install or deinstall error (when already)   */
#define PRMERR	0x10	    /* parameter get error (no frame ready)	   */
#define BKOERR	0x11	    /* too many bkgnd tasks assigned (3rd waiting) */
#define BSWERR	0x12	    /* bank error in polling lev bank switch	   */
#define FOVERR	0x13	    /* frame overrun error (last not yet xferred)  */
#define BRQERR	0x14	    /* block request error (no frame ready)	   */
#define POLOER	0x15	    /* polling level overflow error		   */
#define EQOERR	0x16	    /* event queue overflow error		   */
#define CQOERR	0x17	    /* command queue overflow error		   */


/*     **********     SPEECH ENVIRONMENT COMMANDS     **********

	    Finally come the speech environment commands which are
       concerned with bringing up and down the different speech
       environment levels, starting and killing the interval timer, and
       restarting loop current detection. */


/* Command  -  Bring up or bring down the various speech environment
       levels.	There are six commands here to move between the different
       levels.	On initialization, level 0 is in effect.  The levels are
       heirarchical in that everything running at one level will continue
       to run at a higher level.  Only transitions between adjacent
       levels are allowed.  Level 0 is just the operating system.  Level
       1 adds interval timer, loss of loop current detection, ring
       detection, and local phone off hook detection.  Level 2 adds
       buffering of samples to and from the codec.  And level 3 adds
       touch tone receiver processing of the buffered samples.	Level 1
       may not be brought down while an interval timeout is in progress.
       If level 3 is brought down while a touch tone is in progress, an
       ENDTONE event will be sent up first.  */


#define     SEV1UP    0x20	/*  Move from level 0 to level 1. */
#define     SEV1DWN   0x21	/*  Move from level 1 to level 0. */
#define     SEV2UP    0x22	/*  Move from level 1 to level 2. */
#define     SEV2DWN   0x23	/*  Move from level 2 to level 1. */
#define     SEV3UP    0x24	/*  Move from level 2 to level 3. */
#define     SEV3DWN   0x25	/*  Move from level 3 to level 2. */

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  If a command is issued with the
       speech environment at the wrong level for that command, the event
       LEVERR may be expected to come up and no level change will have
       occurred.  In addition, an attempt to bring down level 3 during a
       touch tone will generate an ENDTON before the level change, while
       an attempt to bring down level 1 during a timer timeout will result
       in a TIMEIP event with no level change.	Otherwise, when the level
       change is complete, one of four events indicating the newly attained
       level will come up.  See below for mnemonic assignments.  */


/* Command  -  Starts the interval timer passing a 32 bit long number of
       ticks (signed; must be positive) to count down at 100Hz.  */

#define     STRTTIM   0x26

       /* Parameters  -  Long positive number of ticks (framesize = 2)

struct timeprms
       {
       struct parmhdr phdr = {2,0,0,0,0L};
       long timecnt;
       };				   */

       /* Data	-  none */

       /* Flow of Control and Events  -  If the speech environment is not
       at least at level 1 or the timer is already in process, a TIMERR
       event may be expected to come up and the passed time count will
       have no effect.	Otherwise, the TIMEST event may be expected as
       soon as the timer is started.  After the elapsed time, the TIMEDN
       event will be sent up.  */


/* Command  -  Kills any interval timer in process.  */

#define     KILLTIM   0x27

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events  -  If the timer is not in process,
       the TIMERR event may be expected to come up.  Otherwise, the
       TIMEKL event will be sent up to indicate that there will be no
       TIMEDN event and that the timer is free for reassignment.  Note
       that if the kill command is issued just as the timer is timing
       out, there will be the TIMEDN followed by TIMERR events coming up
       instead of the TIMEKL event.  */


/* Command  -  Restarts the cycle of detecting assertion and loss of loop
       current.  */

#define     SLPDET    0x28

       /* Parameters  -  none */

       /* Data	-  none */

       /* Flow of Control and Events - Once speech environment level 1 or
       above is brought up, the 2.5 mS task will continuously be detecting
       an assertion of loop current for 640mS continuously after a previous
       loss, and a loss of loop current of 10mS after a previous assertion.
       These are marked by the events LPCRON and LPCROF respectively.  In
       the hardware itself, however, loop current will be detected
       continuously from the internal battery when the outside line is not
       taken off hook.	Taking the outside line off hook will thus be done
       assuming that loop current is already asserted, and the loop current
       transitions at the beginning of a phone call will show up as loss of
       loop current detected.  When this command is issued, the assumption
       is made that loop current is not yet asserted, and the cycle of
       verifying continuous assertion for 640mS will be begun.	Issuing
       this command just before taking the outside line off hook will
       ensure that any loss of loop current during the first half second of
       the phone call will not be detected and reported as such.  When the
       cycle of loop current detection has restarted the LPCSRT event will
       be sent up.  Then 640mS after loop current has been flowing
       continuously, the LPCRON event will be sent up.	After that, any
       loss of loop current greater than 10mS will cause the LPCROF event.
       */



/*     **********     SPEECH ENVIRONMENT EVENTS     **********

	    The following speech environment events are divided into
       several groups.	The first are the events which come up signifying a
       successful speech environment level change.
*/

#define SELEV0	0x20	 /* at new spc env level 0			     */
#define SELEV1	0x21	 /* at new spc env level 1			     */
#define SELEV2	0x22	 /* at new spc env level 2			     */
#define SELEV3	0x23	 /* at new spc env level 3			     */

/* The following event signifies restarting of loop current detection. */

#define LPCSRT	0x24

/* Next are the events to be expected during normal timer operation.  */

#define TIMEDN	0x25	 /* timer timeout				     */
#define TIMEST	0x26	 /* timer succesfully started			     */
#define TIMEKL	0x27	 /* timer succesfully killed			     */

/* The following asynchronous events may come up any time level 1 is
       running to indicate various changes in telephone interconnect state.  */

#define LPCRON	0x28	 /* loop current detected ( 640mS )		     */
#define LPCROF	0x29	 /* loop current lost ( 10mS )			     */
#define RNGBEG	0x2A	 /* beginning of ring				     */
#define RNGEND	0x2B	 /* end of ring 				     */
#define LOCONH	0x2C	 /* local phone went on hook			     */
#define LOCOFH	0x2D	 /* local phone went off hook			     */

/* The following events may be expected any time level 3 is running to
       indicate the occurrence or end of a touch tone.	Each ASCII code
       signifying the start of a tone will be paired with a matching ENDTON
       event when the tone is finished.  This is enforced by forcing an ENDTON
       if level 3 is brought down while a touch tone is in progress.  The
       touch tone mapping was done to be efficient in TMS320 code while
       hitting as many exact ASCII codes as possible.  Therefore  * and # are
       the only codes not mapping to ASCII equivalents.  Having all codes
       consecutive has the advantage of quick limit checking when
       searching for touch tone events.  */

#define ASCIIS	0x2E	 /* slightly remapped table of ASCII codes	     */
#define ASCIIP	0x2F	 /* for detection of touch tone 		     */
#define ASCII0	0x30
#define ASCII1	0x31
#define ASCII2	0x32
#define ASCII3	0x33
#define ASCII4	0x34
#define ASCII5	0x35
#define ASCII6	0x36
#define ASCII7	0x37
#define ASCII8	0x38
#define ASCII9	0x39
#define ENDTON	0x3A	 /* end of touch tone				     */

/* These events signal abnormal or error conditions as mentioned in the
       description of the commands above.  */

#define TIMERR	0x3D	 /* time start or kill error (already going or dead) */
#define TIMEIP	0x3E	 /* attempt to bring down level 1 with timer going   */
#define LEVERR	0x3F	 /* attempt to bring up or down from wrong level     */

#endif /* ! _nms_me2drv_h */
