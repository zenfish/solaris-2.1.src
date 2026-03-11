#ifndef	lint
static	char sccsid[] = "@(#)option.c 2.131 92/10/15 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#include <stdio.h>              /* file i/o defs */
#include <sys/types.h>
#include <sys/socket.h>         /* network types */
#include <netinet/in.h>         /* "in_addr" struct def */
#include <netdb.h>              /* host, net, and port service defs */
#include <sys/fcntl.h>          /* O_RDWR */
#include <sys/sockio.h>         /* ioctl socket */
#include <sys/ioctl.h>          /* "ioctl" call defs for nit socket */
#include <net/if.h>             /* interface structures */

#ifdef SVR4
#include <sys/unistd.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>

#define bzero(s, n)     memset((s), 0, (n))
#endif SVR4

#include <curses.h>
/* followings are defined in curses.h, need to be undefined to avoid warning */
#undef WINDOW
#undef KEY_LEFT
#undef KEY_RIGHT
#ifdef SVR4
#include <sys/time.h>
#endif SVR4
#include "sundiag.h"
#include "../../lib/include/probe_sundiag.h"
#include "struct.h"
#ifdef SVR4
#include <sys/xtreg.h>
#else
#include <sundev/tmreg.h>
#include <sundev/xtreg.h>
#include <sundev/arreg.h>
#endif SVR4
#include "tty.h"
#include "../include/disk_strings.h"
#include "sundiag_msg.h"

#include <sys/mtio.h>

int	option_id;	/* test i.d. of the current option popup */
int	cur_instance=1;	/* to save the current instance # */
struct	mt_tape_info	tapes[]=MT_TAPE_INFO;

/************ following external variables are declared in tests.c ************/
extern	int	vmem_sync;	/* flag to indicate a VMEM sync is needed */
extern	char	*sp_src;	/* default ALM loopback source */
extern	char	*sp_des;	/* default ALM loopback destination */
extern	char	*sp2_src;	/* default ALM2 loopback source */
extern	char	*sp2_des;	/* default ALM2 loopback destination */
extern	char	*scsisp_src; /* default SCSI serial port loopback source */
extern	char	*scsisp_des; /* default SCSI serial port loopback destination */
extern	char	*sunlink_src[];	/* default SunLink loopback source */
extern	char	*sunlink_des[];	/* default SunLink loopback destination */
/******************************************************************************/

#ifndef SVR4
extern	char	*malloc();
extern	char	*sprintf();
#endif SVR4
extern	char	*strcpy();
extern	char	*mktemp();
extern  char    *inet_ntoa();
extern	char	*b_to_s();
extern	unsigned s_to_b();
extern	int	cpu_num[];	/* in libonlines.a */
extern	char	*pam_string[];	/* in panelprocs.c */

char target_host[62];
char audbri_ref_file[200];

struct	option_choice
{
  int	num;		/* number of choices */
  char	*label;		/* label of the choice */
  char	*helpstr;	/* help string label format-TestnameOption Choicename */
  int	type;		/* item type: PANEL_CYCLE, PANEL_TOGGLE, PANEL_TEXT */
  char	com;		/* the single letter command for TTY mode(not f,d,h) */
  char	*choice[34];	/* up to 32 choices, must be terminated with 2 NULL's */
};

struct	tmp_options	/* to store the scalable test options temporarily */
{
  char		*special;
  caddr_t	data;
};

static  Panel_item item1,item2,item3,item4,item5,item6,item7,item8,item9,item10;
static  Panel_item item11, item12, item13, item14, item15, item16, item17;
static  Panel_item item18, item19, item20, item21, item22, item23, item24;
/* these items are for scalability, hence the numbers should be out of range */
static  Panel_item item100, item101, item102, item103, item104, item105 ;
static  Panel_item processor_item[30];
static	struct tmp_options *opts=NULL;	/* points to the head of tmp_options */
static  int	qic150;		/* if this is a qic150 drive */
static	int	exabyte_8200;	/* if this is a Exabyte 2 G.B. drive */
static	int	exabyte_8500;	/* if this is a Exabyte 5 G.B. drive */
static  int     exabyte_8505;   /* if this is a Exabyte 8505 drive */
static  int	hp_flt;		/* if this is a hp reel drive(front load) */
static	int	halfin;		/* if this is a 1/2"(magnetics) drive */
static	int	cart_tape;	/* if this is a cartridge tape drive */
static  int     dat_tape;       /* if this is a Archive Python DAT */
static  int	ctlr_type;	/* to keep the SCSI controller types(SCSI2/3) */
static  int	longest=0;	/* longest current option item label */
static	int	tty_colno;	/* no. of columns in TTY popup's */
static	int	tty_odd;	/* whether option item start from odd column */
static	int	tty_offset;	/* offset from top of the option screen */
static	unsigned previous_pam;	/* to keep the previous pam before changed */
static 	processor_instance_proc(); 	/* forward declaration */
static	hsi_mixport_proc();	/* forward declaration */
static	sbus_hsi_mixport_proc();	/* forward declaration */
static  hawk_subtest_loop_proc();       /* forward declaration */
static	disk_rawtest_proc();	/* forward declaration */
static  zebra_access_proc();    /* forward declaration */ 
static  lpvi_image_proc();      /* forward declaration */
static  spif_tests_proc();      /* forward declaration */

#define	CYCLE_ITEM	0
#define	TOGGLE_ITEM	1
#define	TEXT_ITEM	2
#define	STACK_ITEM	3
#define	NUMERIC_TEXT	4
#define	MP_CHECK_BOX	5
#define	CHECK_BOX_ITEM	6

static	char	enable[]="Enable";
static	char	disable[]="Disable";

/* Number of Instances for scalability */
static  struct  option_choice	num_instances_choice=	
{
  1, "# of Instances:", "sundiag:NumInstanceChoice", NUMERIC_TEXT, 'x',
  {"1", NULL, NULL}
};

static  struct  option_choice	instances_choice=	
{
  1, "Instance:", "sundiag:InstancesChoice", NUMERIC_TEXT, 'y',
  {"1", NULL, NULL}
};

static  struct  option_choice	processor_mask_choice=	
{
  32, "Affinity Mask:", "sundiag:ProcessorMaskChoice", MP_CHECK_BOX, 'z',
  {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
  "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26",
  "27", "28", "29", "30", "31", NULL, NULL}
};

static  struct  option_choice	wait_choice=	/* Wait Time(VMEM) */
{
  8, "Wait Time:", "sundiag:VmemWaitChoice", STACK_ITEM, 'w',
  {"0", "5", "10", "15", "30", "60", "90", "random", NULL, NULL}
};
  
static	struct  option_choice	reserve_choice=	/* Reserve(VMEM) */
{
  1, "Reserve:", "sundiag:VmemReserveChoice", TEXT_ITEM, 'r',
  {NULL, NULL, NULL}
};
  
static	struct  option_choice	cpusp_choice=	/* Loopback(CPU_SP) */
{
  4, "Loopback:", "sundiag:CpuspChoice", CYCLE_ITEM, 'l',
  {"a", "b", "a b", "a-b", NULL, NULL}
};

/*
 *          --------------------------------------------------------
 * ...ITEM# |    ITEM4    |    ITEM3    |       ITEM2     |ITEM5   |
 *          |-------------|-------------|-----------------|--------|
 *   choice |    retry    |   timeout   |    test type    |Print   |
 *          |             |   (secs)    |(rand, incr, pat)|Warning |
 *          |-------------|-------------|-----------------|--------|
 *  default |      7      |     10      |         7       |    0   |
 *          |-------------|-------------|-----------------|--------|
 *   bit #  |23 . . . 16  | 15 . . . 8  |   7   . . .   1 |    0   |
 *          --------------------------------------------------------
 */

static  struct  option_choice   target_host_choice= /* Target host(NETS) */
{
  1, "Target Host:", "sundiag:NetTargetHostChoice", TEXT_ITEM, 'm',
  {NULL, NULL, NULL}
};
 
static  struct  option_choice test_type_choice= /* Test (NETS) */
{
  3, "Test Type:", "sundiag:NetTestTypeChoice", CHECK_BOX_ITEM, 'p',
  {"Random", "Increment", "Pattern", NULL, NULL}
};
 
static  struct  option_choice   timeout_choice= /* Timeout (NETS) */
{
  1, "Retry Timeout:", "sundiag:NetTimeoutChoice", NUMERIC_TEXT, 't',
  {"10", NULL, NULL}
};
 
static  struct  option_choice   retries_choice= /* Timeout Retries (NETS) */
{
  1, "No. of Retries:", "sundiag:NetRetriesChoice", NUMERIC_TEXT, 'r',
  {"7", NULL, NULL}
};
 
static  struct  option_choice   warning_choice= /* Warning (NETS) */
{
  2, "Print Warning:", "sundiag:NetWarningChoice", CYCLE_ITEM, 'w',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	raw_op_choice1=  /*Raw device test options(DISKS)*/
{
  2, "Rawtest Mode:", "sundiag:DisksRawOpChoice1", CYCLE_ITEM, 'o',
  {"Readonly", "Write/Read", NULL, NULL}
};

static	struct  option_choice	raw_op_choice2=  /*Raw device partition(DISKS)*/
{
  8, "Rawtest Partition:", "sundiag:DisksRawOpChoice2", STACK_ITEM, 'p',
  {"a(0)", "b(1)", "c(2)", "d(3)", "e(4)", "f(5)", "g(6)", "h(7)", NULL, NULL}
};

static  struct  option_choice   raw_op_choice3=  /*Raw device test size(DISKS)*/
{       /* All in Mega Bytes */
  9, "Rawtest Size(MB):", "sundiag:DisksRawOpChoice3", STACK_ITEM, 'm',
  {"100", "200", "400", "600", "800", "1000", "1200", "1400", "Entire",
	NULL, NULL}
};
 
static	struct  option_choice	fstest_choice=  /* fstest partition(DISKS) */
{
  9, "Fstest Partition:", "sundiag:DisksFstestChoice", STACK_ITEM, 'p',
  {"a(0)", "b(1)", "c(2)", "d(3)", "e(4)", "f(5)", "g(6)", "h(7)", "Random",
	NULL, NULL}
};

static	struct  option_choice	from_choice=	/* From(loopback assignment) */
{
  1, "From:", "sundiag:FromChoice", TEXT_ITEM, 'r',
  {NULL, NULL, NULL}
};

static	struct  option_choice	to_choice=	/* To(loopback assignment) */
{
  1, "To:", "sundiag:ToChoice", TEXT_ITEM, 't',
  {NULL, NULL, NULL}
};

static	struct  option_choice	audio_choice=		/* audio ouput(AUDIO) */
{
  2, "Audio Output:", "sundiag:AudioChoice", CYCLE_ITEM, 'a',
  {"Speaker", "Jack", NULL, NULL}
};

static	struct  option_choice	loud_choice=	/* audio volume(AUDIO) */
{
  1, "Volume:", "sundiag:AudioLoadChoice", TEXT_ITEM, 'v',
  {NULL, NULL, NULL}
};

static	struct  option_choice	cdtype_choice=		/* CD type(CDROM) */
{
  5, "CD Type:", "sundiag:CdtypeChoice", STACK_ITEM, 'c',
  {"Cdassist", "Sony2", "Hitachi4", "Pdo", "Other" , NULL, NULL}
};

static	struct  option_choice	datatest1_choice=	/* data test(CDROM)*/
{
  2, "Data Mode 1:", "sundiag:CdDatatestChoice", CYCLE_ITEM, 'n',
  {enable, disable, NULL, NULL}
};

static	struct  option_choice	datatest2_choice=	/* data test(CDROM)*/
{
  2, "Data Mode 2:", "sundiag:CdDatatest2Choice", CYCLE_ITEM, 'o',
  {enable, disable, NULL, NULL}
};

static	struct  option_choice	audiotest_choice=	/* audio test(CDROM) */
{
  2, "Audio Test:", "sundiag:CdAudiotestChoice", CYCLE_ITEM, 'a',
  {enable, disable, NULL, NULL}
};

static	struct  option_choice	volume_choice=		/* volume(CDROM) */
{
  1, "Volume:", "sundiag:CdVolumeChoice", TEXT_ITEM, 'v',
  {NULL, NULL, NULL}
};

static	struct  option_choice	datatrack_choice=	/* datatrack(CDROM) */
{
  1, "% Data/Track:", "sundiag:CdDatatrackChoice", TEXT_ITEM, 'p',
  {NULL, NULL, NULL}
};

static	struct  option_choice	readmode_choice=	/* read mode(CDROM) */
{
  2, "Read Mode:", "sundiag:CdReadmodeChoice", CYCLE_ITEM, 'm',
  {"Random", "Sequential", NULL, NULL}
};

static	struct  option_choice	isdn_size_choice=	/* isdn_size (ISDN) */
{
  1, "Packet Size:", "sundiag:IsdnPacketSize", TEXT_ITEM, 's',
  {"1024", NULL, NULL}
};

static  struct  option_choice   isdn_count_choice=   /* isdn_count(ISDN) */
{
  1, "Packet Count:", "sundiag:IsdnPacketCount", TEXT_ITEM, 'c',
  {"10", NULL, NULL}
};

static  struct  option_choice   isdn_b1_mode_choice=            /* isdn_channel (ISDN) */
{
  2, "B1 Data Mode:", "sundiag:IsdnB1ModeChoice", CYCLE_ITEM, 'e',
  {"HDLC", "Transparent", NULL, NULL}
};

static  struct  option_choice   isdn_b2_mode_choice=            /* isdn_channel (ISDN) */
{
  2, "B2 Data Mode:", "sundiag:IsdnB2ModeChoice", CYCLE_ITEM, 'g',
  {"HDLC", "Transparent", NULL, NULL}
};

static  struct  option_choice   audbri_loop_type_choice=	/* AUDBRI */
{
  2, "Type:", "sundiag:DbriLoopTypeChoice", STACK_ITEM, 't',
  {"Line-out/Line-in", "Headphone/Line-in", NULL, NULL}
};

static	struct  option_choice	audbri_loop_choice=	/* AUDBRI */
{
  2, "Loopback:", "sundiag:DbriLoopChoice", CYCLE_ITEM, 'e',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	audbri_loop_calib_choice=	/* AUDBRI */
{
  2, "Calibration:", "sundiag:DbriLoopCalibChoice", CYCLE_ITEM, 'c',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	audbri_audio_choice=	/* AUDBRI */
{
  2, "Audio Test:", "sundiag:DbriCrystalTestChoice", CYCLE_ITEM, 'm',
  {disable, enable, NULL, NULL}
};
static	struct  option_choice	audbri_crystal_choice=	/* AUDBRI */
{
  2, "Crystal Test:", "sundiag:DbriCrystalTestChoice", CYCLE_ITEM, 'x',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	audbri_controls_choice=	/* AUDBRI */
{
  2, "Controls Test:", "sundiag:DbriControlsTestChoice", CYCLE_ITEM, 'o',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	audbri_ref_file_choice=	/* AUDBRI */
{
  1, "Reference File:", "sundiag:DbriRefFileChoice", TEXT_ITEM, 'f',
  {NULL, NULL, NULL}
};

static  struct  option_choice sunergy_test_choice=  /* DBRI test for Sunergy */
{
  2, "Test:", "sundiag:SunergyTestChoice", CYCLE_ITEM, 'a',
  {"Crystal", "Audio", NULL, NULL}
};
 
static	struct  option_choice	format_choice=	/* format(SCSITAPE) */
{
  3, "Format:", "sundiag:ScsitapeFormatChoice", STACK_ITEM, 'o',
  {"QIC-11", "QIC-24", "QIC-11 & QIC-24", NULL, NULL}
};

static	struct  option_choice	density_choice=	/* density(SCSITAPE) */
{
  5, "Density:", "sundiag:ScsitapeDensityChoice", STACK_ITEM, 'e',
  {"800-BPI", "1600-BPI", "6250-BPI", "All", "Compression", NULL, NULL}
};

static	struct  option_choice	density_choice_nodc=	/* density(SCSITAPE) */
{
  4, "Density:", "sundiag:ScsitapeDensity2Choice", CYCLE_ITEM, 'e',
  {"800-BPI", "1600-BPI", "6250-BPI", "All", NULL, NULL}
};

static	struct  option_choice	density_choice_halfin=	/* density(SCSITAPE) */
{
  3, "Density:", "sundiag:ScsitapeDensity3Choice", CYCLE_ITEM, 'e',
  {"Both", "1600-BPI", "6250-BPI", NULL, NULL}
};
 
static  struct  option_choice   density_choice_exb8500= /* density(SCSITAPE) */
{
  4, "Density:", "sundiag:ScsitapeDensity4Choice", CYCLE_ITEM, 'e',
  {"EXB-8200", "EXB-8500", "All", "Compression", NULL, NULL}
};

static  struct  option_choice   density_choice_exb8500_nodc=    /* density(SCSITAPE) */
{
  3, "Density:", "sundiag:ScsitapeDensity5Choice", CYCLE_ITEM, 'e',
  {"EXB-8200", "EXB-8500", "Both", NULL, NULL}
};

static  struct  option_choice   density_choice_dat=    /* density(SCSITAPE) */
{
  3, "Density:", "sundiag:ScsitapeDensity6Choice", CYCLE_ITEM, 'e',
  {"Low", "Compression", "Both", NULL, NULL}
};

static  struct  option_choice   density_choice_dat_nodc= /* density(SCSITAPE) */{
  3, "Density:", "sundiag:ScsitapeDensity7Choice", CYCLE_ITEM, 'e',
  {"Low", NULL, NULL}
};

static	struct  option_choice	mode_choice=	/* mode(SCSITAPE) */
{
  2, "Mode:", "sundiag:ScsitapeModeChoice", CYCLE_ITEM, 'm',
  {"Write/Read", "Readonly", NULL, NULL}
};

static	struct  option_choice	length_choice=	/* length(SCSITAPE) */
{
  4, "Length:", "sundiag:ScsitapeLengthChoice", STACK_ITEM, 'l',
  {"EOT", "Specified", "Long", "Short", NULL, NULL}
};

static	struct  option_choice	block_choice=	/* block(SCSITAPE) */
{
  1, "# of Blocks:", "sundiag:ScsitapeBlockChoice", TEXT_ITEM, 'b',
  {NULL, NULL, NULL}
};

static	struct  option_choice	file_choice=	/* file test(SCSITAPE) */
{
  2, "File Test:", "sundiag:ScsitapeFileChoice", CYCLE_ITEM, 'i',
  {enable, disable, NULL, NULL}
};

static	struct  option_choice	stream_choice=	/* streaming(SCSITAPE) */
{
  2, "Streaming:", "sundiag:ScsitapeStreamChoice", CYCLE_ITEM, 's',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	recon_choice=	/* recon(SCSITAPE) */
{
  2, "Reconnect:", "sundiag:ScsitapeReconChoice", CYCLE_ITEM, 'r',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice   retension_choice=  /* retension(SCSITAPE) */
{
  2, "Retension:", "sundiag:ScsitapeRetensionChoice", CYCLE_ITEM, 't',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice   clean_choice=	/* clean_head(SCSITAPE) */
{
  2, "Clean Head:", "sundiag:ScsitapeCleanChoice", CYCLE_ITEM, 'c',
  {enable, disable, NULL, NULL}
};

static	struct  option_choice	pass_choice=	/* pass(SCSITAPE) */
{
  1, "# of Passes:", "sundiag:ScsitapePassChoice", TEXT_ITEM, 'p',
  {NULL, NULL, NULL}
};

static	struct  option_choice	user_choice=	/* user-defined options(USER) */
{
  1, "Option String:", "sundiag:UserChoice", TEXT_ITEM, 'o',
  {NULL, NULL, NULL}
};

static	struct  option_choice	floppy_choice=	/* floppy(IPC) */
{
  2, "Floppy Drive Test:", "sundiag:IpcFloppyChoice", CYCLE_ITEM, 'o',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	printer_choice=	/* printer(IPC) */
{
  2, "Printer Port Test:", "sundiag:IpcPrinterChoice", CYCLE_ITEM, 'p',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	clock_choice=	/* clock source(HSI) */
{
  2, "Clock Source:", "sundiag:HsiClockChoice", CYCLE_ITEM, 'c',
  {"On-board", "External", NULL, NULL}
};

static	struct  option_choice	type_choice=	/* port type(HSI) */
{
  4, "Port Type:", "sundiag:HsiTypeChoice", STACK_ITEM, 't',
  {"RS449", "V.35", "RS449&V.35", "RS449-V.35", NULL, NULL}
};

static	struct  option_choice	loopback_choice=	/* loopback(HSI) */
{
  4, "Loopback:", "sundiag:HsiLoopbackChoice", CYCLE_ITEM, 'l',
  {"0", "1", "0 1", "0-1", NULL, NULL}
};

static	struct  option_choice	loopback_choice1=	/* loopback1(HSI) */
{
  4, "Loopback:", "sundiag:HsiLoopback1Choice", CYCLE_ITEM, 'l',
  {"2", "3", "2 3", "2-3", NULL, NULL}
};

/*
 *          -----------------------------------------------
 * ...ITEM# |    ITEM3    |             |   ITEM2  |ITEM1 |
 *          |-------------|-------------|----------|------|
 *   choice |   loopback  |             | internal |clock |
 *          |             |             | loopback |      |
 *          |-------------|-------------|----------|------|
 *  default |      4      |             |     0    |   0  |
 *          |-------------|-------------|----------|------|
 *   bit #  | 7  6  5  4  |  3       2  |     1    |   0  |
 *          -----------------------------------------------
 * 
 *   This version currently supports up to three boards.  Each board
 *   having 4 ports => 12 ports supported.
 */

static  struct  option_choice   sbus_clock_choice=      /* clock source(HSI) */
{
  2, "Clock Source:", "sundiag:HsiSbusClockChoice", CYCLE_ITEM, 'c',
  {"Baud (on-board)", "External", NULL, NULL}
};
 
static  struct  option_choice   internal_loopback_choice=  
{
  2, "Internal Loopback:", "sundiag:HsiInternalLoopbackChoice", CYCLE_ITEM, 'i',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	sbus_loopback_choice= /* loopback(SBus-HSI0) */
{
  8, "Loopback:", "sundiag:HsiSbusLoopbackChoice", STACK_ITEM, 'l',
  {"0", "1", "2", "3", "0,1,2,3", "0-1,2-3", "0-2,1-3", "0-3,1-2", NULL, NULL}
};

static	struct  option_choice	sbus_loopback_choice1=	/* loopback(SBus-HSI1) */
{
  8, "Loopback:", "sundiag:HsiSbusLoopback1Choice", STACK_ITEM, 'l',
  {"4", "5", "6", "7", "4,5,6,7", "4-5,6-7", "4-6,5-7", "4-7,5-6", NULL, NULL}
};

static	struct  option_choice	sbus_loopback_choice2=	/* loopback(SBus-HSI2) */
{
  8, "Loopback:", "sundiag:HsiSbusLoopback2Choice", STACK_ITEM, 'l',
  {"8", "9", "10", "11", "8,9,10,11", "8-9,10-11", "8-10,9-11", "8-11,9-10", NULL, NULL}
};

static  struct  option_choice   cbr_mode_choice=
{
  3, "Mode:", "sundiag:CbrCbrModeChoice", CHECK_BOX_ITEM, 'm',
  {"PIO", "DVMA", "INTERRUPT", NULL, NULL}
};
 
static  struct  option_choice   pio_size_choice=        /* Crowbar (CBR) */
{
  1, "PIO Buffer Size (KB):", "sundiag:CbrPioSizeChoice", TEXT_ITEM, 'p',
  {NULL, NULL, NULL}
};

static  struct  option_choice dvma_size_choice=    /* Crowbar (CBR) */
{
  1, "DVMA Buffer Size (MB):", "sundiag:CbrDvmaSizeChoice", TEXT_ITEM, 'v',
  {NULL, NULL, NULL}
};

static  struct  option_choice   inter_counter_choice=   /* Crowbar (CBR) */
{
  1, "Interrupt Counter (B):", "sundiag:CbrInterCounterChoice", TEXT_ITEM, 'c',  {NULL, NULL, NULL}
};
 
static  struct  option_choice   inter_level_choice=  /* Crowbar (CBR) */
{
  7, "Interrupt Level:", "sundiag:CbrInterLevelChoice", STACK_ITEM, 'l',
  {"1", "2", "3", "4", "5", "6", "7", NULL, NULL}
};
 
static  struct  option_choice   pattern_choice=  /* Crowbar (CBR) */
{
  6, "Pattern:", "sundiag:CbrPatternChoice", STACK_ITEM, 'a',
  {"Checkerboard", "Walking ones", "Walking zeroes", "All zeroes",
   "All ones", "Alternating ones & zeroes", NULL, NULL}
};
 
static	struct  option_choice	gb_choice=	/* graphics buffer(GP) */
{
  2, "Graphics Buffer:", "sundiag:GpGbChoice", CYCLE_ITEM, 'b',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	presto_ratio_choice=	/* Presto (PRESTO) */
{
  2, "Performance Warning:", "sundiag:PrestoRatioChoice", CYCLE_ITEM, 'e',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	ntsc_choice=	/* NTSC loopback(TV1) */
{
  2, "NTSC loopback:", "sundiag:Tv1NtscChoice", CYCLE_ITEM, 'n',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	yc_choice=	/* YC loopback(TV1) */
{
  2, "YC loopback:", "sundiag:Tv1YcChoice", CYCLE_ITEM, 'c',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	yuv_choice=	/* YUV loopback(TV1) */
{
  2, "YUV loopback:", "sundiag:Tv1YuvChoice", CYCLE_ITEM, 'u',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	rgb_choice=	/* RGB loopback(TV1) */
{
  2, "RGB loopback:", "sundiag:Tv1RgbChoice", CYCLE_ITEM, 'r',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	fb_locking_choice= /* lock framebuffer(FB)*/
{
  2, "FB Locking:", "sundiag:FbLockingChoice", CYCLE_ITEM, 'l',
  {enable, disable, NULL, NULL}
};

static	struct  option_choice	fb_locking_choice2= /* lock framebuffer(FB)*/
{
  2, "FB Locking:", "sundiag:FbLockingChoice", CYCLE_ITEM, 'w',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice function_loop_choice= /*loops per function(CG12)*/
{
  1, "loops per function:", "sundiag:Cg12FunctionLoopChoice", TEXT_ITEM, 's',
  {NULL, NULL, NULL}
};

static  struct  option_choice board_loop_choice=  /*loops per board(CG12)*/
{
  1, "loops per board:", "sundiag:Cg12BoardLoopChoice", TEXT_ITEM, 'b',
  {NULL, NULL, NULL}
};

static  struct  option_choice egret_sub1_choice=  /* functional test (CG12) */
{
  2, "DSP:", "sundiag:Cg12EgretSub1Choice", CYCLE_ITEM, 'p',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub2_choice=  /* functional test (CG12) */
{
  2, "SRAM & DRAM:", "sundiag:Cg12EgretSub2Choice", CYCLE_ITEM, 'r',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub3_choice=  /* functional test (CG12) */
{
  2, "Video Memories:", "sundiag:Cg12EgretSub3Choice", CYCLE_ITEM, 'm',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub4_choice=  /* functional test (CG12) */
{
  2, "Lookup Tables:", "sundiag:Cg12EgretSub4Choice", CYCLE_ITEM, 'l',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub5_choice=  /* functional test (CG12) */
{
  2, "Vectors Generation:", "sundiag:Cg12EgretSub5Choice", CYCLE_ITEM, 'v',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub6_choice=  /* functional test (CG12) */
{
  2, "Polygons Generation:", "sundiag:Cg12EgretSub6Choice", CYCLE_ITEM, '1',
  {enable, disable, NULL, NULL}
};


static  struct  option_choice egret_sub7_choice=  /* functional test (CG12) */
{
  2, "Transformations:", "sundiag:Cg12EgretSub7Choice", CYCLE_ITEM, 't',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub8_choice=  /* functional test (CG12) */
{
  2, "Clipping & Hidden:", "sundiag:Cg12EgretSub8Choice", CYCLE_ITEM, 'c',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub9_choice=  /* functional test (CG12) */
{
  2, "Depth Cueing:", "sundiag:Cg12EgretSub9Choice", CYCLE_ITEM, 'u',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub10_choice=  /* functional test (CG12) */
{
  2, "Lighting & Shading:", "sundiag:Cg12EgretSub10Choice", CYCLE_ITEM, 'i',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice egret_sub11_choice=  /* functional test (CG12) */
{
  2, "Arbitration:", "sundiag:Cg12EgretSub11Choice", CYCLE_ITEM, 'a',
  {enable, disable, NULL, NULL}
};

static  struct  option_choice subtest_loop_choice= /*loops per function(GT)*/
{
   1, "Loops per subtest:", "sundiag:GtSubtestLoopChoice", TEXT_ITEM, 's',
   {NULL, NULL, NULL}
};

static  struct  option_choice test_sequence_loop_choice=  /*loops per board(GT)*/{
   1, "Loops per test sequence:", "sundiag:GtTestSequenceLoopChoice", TEXT_ITEM, 'b',
   {NULL, NULL, NULL}
};
 
static  struct  option_choice hawk_sub1_choice=  /* functional test (GT) */
{
  2, "Video Memory:", "sundiag:GtHawkSub1Choice", CYCLE_ITEM, 'v',
  {disable, enable, NULL, NULL}
};
 
static  struct  option_choice hawk_sub2_choice=  /* functional test (GT) */
{
  2, "CLUTs & WLUT:", "sundiag:GtHawkSub2Choice", CYCLE_ITEM, 'c',
  {disable, enable, NULL, NULL}
};
 
static  struct  option_choice hawk_sub3_choice=  /* functional test (GT) */
{
  2, "FE Local Memory:", "sundiag:GtHawkSub3Choice", CYCLE_ITEM, 'e',
  {disable, enable, NULL, NULL}
};
 
static  struct  option_choice hawk_sub4_choice=  /* functional test (GT) */
{
  2, "SU Shared RAM:", "sundiag:GtHawkSub4Choice", CYCLE_ITEM, 'u',
  {disable, enable, NULL, NULL}
};
 
static  struct  option_choice hawk_sub5_choice=  /* functional test (GT) */
{
  2, "Rendering Pipeline:", "sundiag:GtHawkSub5Choice", CYCLE_ITEM, 'r',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub6_choice=  /* functional test (GT) */
{
  2, "Video Memory:", "sundiag:GtHawkSub6Choice", CYCLE_ITEM, 'o',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub7_choice=  /* functional test (GT) */
{
  2, "FB Output:", "sundiag:GtHawkSub7Choice", CYCLE_ITEM, 'p',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub8_choice=  /* functional test (GT) */
{
  2, "Vectors:", "sundiag:GtHawkSub8Choice", CYCLE_ITEM, 'w',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub9_choice=  /* functional test (GT) */
{
  2, "Triangles:", "sundiag:GtHawkSub9Choice", CYCLE_ITEM, 't',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub10_choice=  /* functional test (GT) */
{
  2, "Spline Curves:", "sundiag:GtHawkSub10Choice", CYCLE_ITEM, '3',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub11_choice=  /* functional test (GT) */
{
  2, "Viewport Clipping:", "sundiag:GtHawkSub11Choice", CYCLE_ITEM, 'i',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub12_choice=  /* functional test (GT) */
{
  2, "Hidden Surface:", "sundiag:GtHawkSub12Choice", CYCLE_ITEM, 'j',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub13_choice=  /* functional test (GT) */
{
  2, "Edges Highlighting:", "sundiag:GtHawkSub13Choice", CYCLE_ITEM, '2',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub14_choice=  /* functional test (GT) */
{
  2, "Transparency:", "sundiag:GtHawkSub14Choice", CYCLE_ITEM, 'n',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub15_choice=  /* functional test (GT) */
{
  2, "Depth-Cueing:", "sundiag:GtHawkSub15Choice", CYCLE_ITEM, 'q',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub16_choice=  /* functional test (GT) */
{
  2, "Lighting & Shading:", "sundiag:GtHawkSub16Choice", CYCLE_ITEM, 'g',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub17_choice=  /* functional test (GT) */
{
  2, "Text:", "sundiag:GtHawkSub17Choice", CYCLE_ITEM, '1',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub18_choice=  /* functional test (GT) */
{
  2, "Picking:", "sundiag:GtHawkSub18Choice", CYCLE_ITEM, 'k',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub19_choice=  /* functional test (GT) */
{
  2, "Arbitration:", "sundiag:GtHawkSub19Choice", CYCLE_ITEM, 'a',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub20_choice=  /* functional test (GT) */
{
  2, "Stereo:", "sundiag:GtHawkSub20Choice", CYCLE_ITEM, 'm',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice hawk_sub21_choice=  /* functional test (GT) */
{
  2, "LightPen:", "sundiag:GtHawkSub21Choice", CYCLE_ITEM, '4',
  {disable, enable, NULL, NULL}
};

static  struct  option_choice	processor_choice=	
{
  32, "Processors:", "sundiag:ProcessorChoice", MP_CHECK_BOX, 'p',
  {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
  "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26",
  "27", "28", "29", "30", "31", NULL, NULL}
};

static  struct  option_choice mp4_lock_unlock_choice=    /* mptest (MP4) */
{
  2, "Lock/Unlock:", "sundiag:Mp4LockUnlockChoice", CYCLE_ITEM, 'u',
  {"enable", "disable", NULL, NULL}
};

static  struct  option_choice mp4_dataio_choice=    /* mptest (MP4) */
{
  2, "Data I/O:", "sundiag:Mp4DatioChoice", CYCLE_ITEM, 'i',
  {"enable", "disable", NULL, NULL}
};

static  struct  option_choice mp4_shmem_choice=    /* mptest (MP4) */
{
  2, "Shared Memory:", "sundiag:Mp4ShmemChoice", CYCLE_ITEM, 's',
  {"enable", "disable", NULL, NULL}
};

static  struct  option_choice mp4_cache_choice=    /* mptest (MP4) */
{
  2, "Cache Consistency:", "sundiag:Mp4CacheChoice", CYCLE_ITEM, 'c',
  {"enable", "disable", NULL, NULL}
};

static  struct  option_choice bpp_access_choice=  /* bpp test (ZEBRA1) */
{
  2, "Access:", "sundiag:BppAccessChoice", CYCLE_ITEM, 'a',
  {"Writeonly", "Readonly", NULL, NULL}
};

static  struct  option_choice bpp_mode_choice=     /* bpp test (ZEBRA1) */
{
  3, "Mode:", "sundiag:BppModeChoice", CYCLE_ITEM, 'm',
  {"Fast", "Medium", "Extended", NULL, NULL}
};

static  struct  option_choice lpvi_access_choice=  /* lpvi test (ZEBRA2) */
{
  2, "Access:", "sundiag:LpviAccessChoice", CYCLE_ITEM, 'a',
  {"Writeonly", "Readonly", NULL, NULL}  
};
 
static  struct  option_choice lpvi_mode_choice=     /* lpvi test (ZEBRA2) */ 
{ 
  3, "Mode:", "sundiag:LpviModeChoice", CYCLE_ITEM, 'm', 
  {"Fast", "Medium", "Extended", NULL, NULL} 
};

static  struct  option_choice lpvi_image_choice=   /* lpvi test (ZEBRA2) */
{
  3, "Image:", "sundiag:LpviImageChoice", CYCLE_ITEM, 'i',
  {"Default", "57fonts", "UserDefined", NULL, NULL}  
};
 
static  struct  option_choice lpvi_resolution_choice=  /* lpvi test (ZEBRA2) */ 
{ 
  2, "Resolution:", "sundiag:LpviResolutionChoice", CYCLE_ITEM, 'r', 
  {"400", "300", NULL, NULL} 
};

static	struct  option_choice	internal_choice= /* internal port(SPIF) */
{
  2, "Internal:", "sundiag:SpifInternalChoice", CYCLE_ITEM, 'i',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	parallel_print_choice= /* printer port(SPIF) */
{
  2, "Parallel Print:", "sundiag:SpifParallelPrintChoice", CYCLE_ITEM, 'p',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	sp96_choice= /* 96-pin loopback(SPIF) */
{
  2, "96-pin Loopback:", "sundiag:SpifSp96Choice", CYCLE_ITEM, '3',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	db25_choice= /* 25-pin loopback(SPIF) */
{
  2, "25-pin Loopback:", "sundiag:SpifDb25Choice", CYCLE_ITEM, 'w',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	echo_tty_choice= /* echo tty(SPIF) */
{
  2, "Echo TTY:", "sundiag:SpifEchoTtyChoice", CYCLE_ITEM, 'e',
  {disable, enable, NULL, NULL}
};

static	struct  option_choice	baud_rate_choice= /* port baud rate(SPIF) */
{
  9, "Baud Rate:", "sundiag:SpifBaudRateChoice", STACK_ITEM, 'b',
  {"110", "300", "600", "1200", "2400", "4800", "9600", "19,200", "38,400", NULL, NULL}
};

static	struct  option_choice	char_size_choice=	/* char size(SPIF) */
{
  4, "Char Size:", "sundiag:SpifCharSizeChoice", CYCLE_ITEM, 'c',
  {"5", "6", "7", "8", NULL, NULL}
};

static	struct  option_choice	stop_bit_choice=	/* stop_bit (SPIF) */
{
  2, "Stop Bit:", "sundiag:SpifStopBitChoice", CYCLE_ITEM, 's',
  {"1", "2", NULL, NULL}
};

static	struct  option_choice	parity_choice= /* parity(SPIF) */
{
  3, "Parity:", "sundiag:SpifParityChoice", CYCLE_ITEM, 'r',
  {"none", "odd", "even", NULL, NULL}
};

static	struct  option_choice	flowctl_choice= /* flow control type(SPIF) */
{
  3, "Flow Control:", "sundiag:SpifFlowctlChoice", CYCLE_ITEM, '2',
  {"xonoff", "rtscts", "both", NULL, NULL}
};

static	struct  option_choice	data_type_choice= /* test data type(SPIF) */
{
  3, "Data Type:", "sundiag:SpifDataTypeChoice", CYCLE_ITEM, 'a',
  {"0x55", "0xaa", "random", NULL, NULL}
};

static	struct  option_choice	serial_port_choice=  /* port type(SPIF)*/
{
  9, "Serial Port:", "sundiag:SpifSerialPortChoice", STACK_ITEM, 't',
  {"ttyz00", "ttyz01", "ttyz02", "ttyz03", "ttyz04", "ttyz05", "ttyz06",
  "ttyz07", "all", NULL, NULL}
};

static	struct  option_choice	serial_port_choice1=  /* port type(SPIF)*/
{
  9, "Serial Port:", "sundiag:SpifSerialPortChoice1", STACK_ITEM, 't',
  {"ttyz08", "ttyz09", "ttyz0a", "ttyz0b", "ttyz0c", "ttyz0d", "ttyz0e",
  "ttyz0f", "all", NULL, NULL}
};

static	struct  option_choice	serial_port_choice2=  /* port type(SPIF)*/
{
  9, "Serial Port:", "sundiag:SpifSerialPortChoice2", STACK_ITEM, 't',
  {"ttyz10", "ttyz11", "ttyz12", "ttyz13", "ttyz14", "ttyz15", "ttyz16",
  "ttyz17", "all", NULL, NULL}
};

static	struct  option_choice	serial_port_choice3=  /* port type(SPIF)*/
{
  9, "Serial Port:", "sundiag:SpifSerialPortChoice3", STACK_ITEM, 't',
  {"ttyz18", "ttyz19", "ttyz1a", "ttyz1b", "ttyz1c", "ttyz1d", "ttyz1e",
  "ttyz1f", "all", NULL, NULL}
};

static  struct  option_choice   xb_mode_choice =  /* xbtest mode (XB)*/
{
  2, "XBtest Mode:", "sundiag:XBtestModeChoice", CYCLE_ITEM, 'a',
  {"Transparent", "Non-transparent", NULL, NULL}
};
static  struct  option_choice   xb_time_choice =  /* xbtest time (XB) */
{
  1, "XBtest Time:", "sundiag:XBtestTimeChoice", TEXT_ITEM, 'v',
  {NULL, NULL, NULL}
};

/******************************************************************************
 * init_cpu_num() makes sure the CPU number displayed match the number defined*
 * by kernel.								      *
 ******************************************************************************/
init_cpu_num()
{
  int	i;

  for (i=0; i != number_processors; ++i)
  {
    processor_mask_choice.choice[i]=processor_mask_choice.choice[cpu_num[i]];
    processor_choice.choice[i] = processor_choice.choice[cpu_num[i]];
    pam_string[i] = pam_string[cpu_num[i]];
  }
}
/******************************************************************************
 * option_default_proc, notify procedure for default button in option popups. *
 ******************************************************************************/
option_default_proc()
{
  int	test_id;
  int	i, j, temp;

  test_id = option_id;
  switch (tests[test_id]->id)		/* depend on which test it is */
  {
    case PMEM:
	break;				/* does nothing */

    case VMEM:				/* wait time defaults to 0 */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	  (void)xv_set(item2, PANEL_VALUE, "0", 0);
	  for (i=0; i < max_instances; ++i)
	  {
	    (opts+i)->data = (caddr_t)0;
	    (opts+i)->special = (caddr_t)0;
	  }
	}
	else
	  for (i=0; i < max_instances; ++i)
	  {
	    tests[test_id]->data = (caddr_t)0; 
	    tests[test_id]->special = (caddr_t)0; 
	  }
	break;

    case AUDIO:
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	  (void)xv_set(item2, PANEL_VALUE, "100", 0);
	}
	else
	{
	  tests[test_id]->data = (caddr_t)0;
	  tests[test_id]->special = (caddr_t)100;
	}
	break;
    case DBRI:
	if (tests[test_id]->conf->uval.devinfo.status == 2)
	{ 
		if (!tty_mode)
		{
		  (void)xv_set(item1, PANEL_VALUE, 0, 0); 
		} 
		else
		{   
		  tests[test_id]->data = (caddr_t)0x1;
		} 
	}
	else
	{
		if (!tty_mode)
		{
		  (void)xv_set(item1, PANEL_VALUE, 0, 0); 
		  (void)xv_set(item2, PANEL_VALUE, 0, 0); 
		  (void)xv_set(item3, PANEL_VALUE, 0, 0);
		  (void)xv_set(item4, PANEL_VALUE, 0, 0);
		  (void)xv_set(item5, PANEL_VALUE, 0, 0);
		  (void)xv_set(item6, PANEL_VALUE, 1, 0); 
		  (void)xv_set(item7, PANEL_VALUE, "", 0); 
		} 
		else
		{   
		  tests[test_id]->special = (caddr_t)"";
		  tests[test_id]->data = (caddr_t)0x40;
		} 
	}
	break;

    case CPU_SP:			/* loopback defaults to a-b */
	if (!tty_mode)
	  (void)xv_set(item1, PANEL_VALUE, 3, 0);
	else
	  tests[test_id]->data = (caddr_t)3;
	break;

    case ENET0:
    case ENET1:
    case ENET2:
    case OMNI_NET:
    case FDDI:
    case FDDI_SBUS:
    case TRNET:
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, "", 0);
	  (void)xv_set(item2, PANEL_VALUE, 7, 0);
	  (void)xv_set(item3, PANEL_VALUE, 10, 0);
	  (void)xv_set(item4, PANEL_VALUE, 7, 0);
	  (void)xv_set(item5, PANEL_VALUE, 0, 0);
          for (i=0; i < max_instances; ++i)
          {
            (opts+i)->data = (caddr_t)0x070a0e;
            (opts+i)->special = (caddr_t)"";
          }
	}
	else
	{
          for (i=0; i < max_instances; ++i)
          {
	    tests[test_id]->data = (caddr_t)0x070a0e;
	    tests[test_id]->special = (caddr_t)"";
	  }
	}
	break;

    case CDROM:			/* default to other, datatests, audiotest */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 4, 0);
	  (void)xv_set(item2, PANEL_VALUE, 0, 0);
	  (void)xv_set(item3, PANEL_VALUE, 0, 0);
	  (void)xv_set(item4, PANEL_VALUE, "255", 0);
	  (void)xv_set(item5, PANEL_VALUE, 0, 0);
	  (void)xv_set(item6, PANEL_VALUE, 0, 0);
	  (void)xv_set(item7, PANEL_VALUE, "100", 0);
	}
	else
	{
	  tests[test_id]->data = (caddr_t)(4+(100<<8));
	  tests[test_id]->special = (caddr_t)255;
	}
	break;

    case SCSIDISK1:
    case XYDISK1:		
    case XDDISK1:
    case IPIDISK1:
    case IDDISK1:
    case SFDISK1:
    case OBFDISK1:
	j = 0x8 | 0x20;		/* partition C and "Entire" partition */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	  (void)xv_set(item2, PANEL_VALUE, 2, 0);
          (void)xv_set(item3, PANEL_VALUE, 0x8, 0);
	  for (i=0; i < max_instances; ++i)
	    (opts+i)->data = (caddr_t)j;
	}
	else
	  for (i=0; i < max_instances; ++i)
	    tests[test_id+i]->data = (caddr_t)j;
	break;

    case SCSIDISK2:
    case XYDISK2:
    case XDDISK2:
    case IPIDISK2:
    case IDDISK2:
    case SFDISK2:
    case OBFDISK2:
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 8, 0);
	  for (i=0; i < max_instances; ++i)
	    (opts+i)->data = (caddr_t)0x8;
	}
	else
	  for (i=0; i < max_instances; ++i)
	    tests[test_id+i]->data = (caddr_t)0x8;
	break;


    case MAGTAPE1:
    case MAGTAPE2:
    case SCSITAPE:
	if (!tty_mode)
	{
	  if (cart_tape) (void)xv_set(item1, PANEL_VALUE, 2, 0);
	  else if (hp_flt) (void)xv_set(item1, PANEL_VALUE, 3, 0);
	  else if (halfin) (void)xv_set(item1, PANEL_VALUE, 0, 0);
          else if (dat_tape) (void)xv_set(item1, PANEL_VALUE, 0, 0);

	  (void)xv_set(item2, PANEL_VALUE, 0, 0);
	  (void)xv_set(item3, PANEL_VALUE, 0, 0);
	  (void)xv_set(item4, PANEL_VALUE, "25300", 0);
	  if (exabyte_8200 || exabyte_8500 || exabyte_8505) 
            (void)xv_set(item5, PANEL_VALUE, 1, 0);
	  else (void)xv_set(item5, PANEL_VALUE, 0, 0);
	  (void)xv_set(item6, PANEL_VALUE, 1, 0);
	  if (ctlr_type == 3)
	    (void)xv_set(item7, PANEL_VALUE, 0, 0);
	  if (cart_tape || qic150)
	    (void)xv_set(item8, PANEL_VALUE, 0, 0);
	  (void)xv_set(item9, PANEL_VALUE, 0, 0);
	  if (hp_flt || halfin) (void)xv_set(item10, PANEL_VALUE, "25", 0);
	  else if (exabyte_8200 || exabyte_8500 || exabyte_8505) 
            (void)xv_set(item10, PANEL_VALUE, "8", 0);
	  else (void)xv_set(item10, PANEL_VALUE, "10", 0);
	}
	else
	{
	  if (hp_flt) tests[test_id]->data = (caddr_t)0x190043;
	  else if(halfin) tests[test_id]->data = (caddr_t)0x190040;
	  else if(exabyte_8200) tests[test_id]->data = (caddr_t)0x80060;
	  else if(exabyte_8500 || exabyte_8505) 
                 tests[test_id]->data = (caddr_t)0x80060;
          else if(dat_tape) tests[test_id]->data = (caddr_t)0x80060;
	  else tests[test_id]->data = (caddr_t)0xa0042;
	  tests[test_id]->special = (char *)25300;
	    /* 200 big blocks + 100 small blocks */
	}
	break;

    case TV1:	/* defaults to all loopback's disabled */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	  (void)xv_set(item2, PANEL_VALUE, 0, 0);
	  (void)xv_set(item3, PANEL_VALUE, 0, 0);
	  (void)xv_set(item4, PANEL_VALUE, 0, 0);
	}
	else
	  tests[test_id]->data = (caddr_t)0;
	break;

    case IPC:	/* defaults to neither floppy drive test nor printer test */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	  (void)xv_set(item2, PANEL_VALUE, 0, 0);
	}
	else
	  tests[test_id]->data = (caddr_t)0;
	break;

    case MCP:
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, sp2_src, 0);
	  (void)xv_set(item2, PANEL_VALUE, sp2_des, 0);
	}
	else
	{
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->from,
				sp2_src);
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->to,
				sp2_des);
	}
	break;

    case MTI:		/* default for loopback configuration */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, sp_src, 0);
	  (void)xv_set(item2, PANEL_VALUE, sp_des, 0);
	}
	else
	{
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->from,
				sp_src);
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->to,
				sp_des);
	}
	break;

    case SCP:	/* default for loopback configuration */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, sunlink_src[0], 0);
	  (void)xv_set(item2, PANEL_VALUE, sunlink_des[0], 0);
	}
	else
	{
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->from,
				sunlink_src[0]);
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->to,
				sunlink_des[0]);
	}
	break;

    case SCP2:	/* default for loopback configuration */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE,
			sunlink_src[tests[test_id]->unit], 0);
	  (void)xv_set(item2, PANEL_VALUE,
			sunlink_des[tests[test_id]->unit], 0);
	}
	else
	{
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->from,
				sunlink_src[tests[test_id]->unit]);
          (void)strcpy(((struct loopback *)(tests[test_id]->data))->to,
				sunlink_des[tests[test_id]->unit]);
	}
	break;

    /* defaults to On-board clock, "0 1 2 3" loopback, no internal loopback */
    case SBUS_HSI:  /* ifd0-3 */ 
        if (!tty_mode)
        {
          (void)xv_set(item1, PANEL_VALUE, 0, 0);
          (void)xv_set(item2, PANEL_VALUE, 0, 0);
          (void)xv_set(item3, PANEL_VALUE, 4, 0);
        }
        else
          tests[test_id]->data = (caddr_t)0x40;
        break;

    case CBR:
        if (!tty_mode)
        {
          (void)xv_set(item1, PANEL_VALUE, 0x7, 0);
          (void)xv_set(item2, PANEL_VALUE, "128", 0);
          (void)xv_set(item3, PANEL_VALUE, "1", 0);
          (void)xv_set(item4, PANEL_VALUE, "1", 0);
#ifndef SVR4
          (void)xv_set(item5, PANEL_VALUE, 2, 0);
#endif SVR4
          (void)xv_set(item6, PANEL_VALUE, 0, 0);
        }
        else
        {   
          tests[test_id]->data = (caddr_t)0x08010180;/* enable all three tests */
          tests[test_id]->special = (char *)0x7; /* enable 4 processors */
        }
        break;

    case HSI:	/* defaults to On-board, RS449, and 0-1(2-3) */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	  (void)xv_set(item2, PANEL_VALUE, 0, 0);
	  (void)xv_set(item3, PANEL_VALUE, 3, 0);
	}
	else
	  tests[test_id]->data = (caddr_t)3;
	break;

    case GP:		/* default to no Graphics Buffer */
	if (!tty_mode)
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	else
	  tests[test_id]->data = (caddr_t)0;
	break;

    case PRESTO:
	if (!tty_mode)
	  (void)xv_set(item1, PANEL_VALUE, 0, 0);
	else
	  tests[test_id]->data = (caddr_t)0;
	break;
    case VFC:
	break;				/* does nothing */

    case CG12:
	if (!tty_mode)
	{
          (void)xv_set(item1, PANEL_VALUE, 0, 0);
          (void)xv_set(item2, PANEL_VALUE, 0, 0);
          (void)xv_set(item3, PANEL_VALUE, 0, 0);
          (void)xv_set(item4, PANEL_VALUE, 0, 0);
          (void)xv_set(item6, PANEL_VALUE, 0, 0);
          (void)xv_set(item5, PANEL_VALUE, 0, 0);
          (void)xv_set(item7, PANEL_VALUE, 0, 0);
          (void)xv_set(item8, PANEL_VALUE, 0, 0);
          (void)xv_set(item9, PANEL_VALUE, 0, 0);
          (void)xv_set(item10, PANEL_VALUE, 0, 0);
          (void)xv_set(item11, PANEL_VALUE, 0, 0);
          (void)xv_set(item13, PANEL_VALUE, "1", 0);	/*function_loop_choice*/
	  (void)xv_set(item14, PANEL_VALUE, "1", 0);	/*board_loop_choice*/
	  (void)xv_set(item15, PANEL_VALUE, 0, 0);	/*fb_locking_choice*/
	} else
	{
	  tests[test_id]->data = (caddr_t)(1<<12);	/* function loop count */
	  tests[test_id]->special = (char *)1;	/* board loop count */
	}
	break;
	
    case GT:
        if (!tty_mode)
        {
          (void)xv_set(item1,  PANEL_VALUE, 1, 0);
          (void)xv_set(item2,  PANEL_VALUE, 1, 0);
          (void)xv_set(item3,  PANEL_VALUE, 1, 0);
          (void)xv_set(item4,  PANEL_VALUE, 1, 0);
          (void)xv_set(item6,  PANEL_VALUE, 1, 0);
          (void)xv_set(item5,  PANEL_VALUE, 1, 0);
          (void)xv_set(item7,  PANEL_VALUE, 1, 0);
          (void)xv_set(item8,  PANEL_VALUE, 1, 0);
          (void)xv_set(item9,  PANEL_VALUE, 1, 0);
          (void)xv_set(item10, PANEL_VALUE, 1, 0);
          (void)xv_set(item11, PANEL_VALUE, 1, 0);
          (void)xv_set(item12, PANEL_VALUE, 1, 0);
          (void)xv_set(item13, PANEL_VALUE, 1, 0);
          (void)xv_set(item14, PANEL_VALUE, 1, 0);
          (void)xv_set(item15, PANEL_VALUE, 1, 0);
          (void)xv_set(item16, PANEL_VALUE, 1, 0);
          (void)xv_set(item17, PANEL_VALUE, 1, 0);
          (void)xv_set(item18, PANEL_VALUE, 1, 0);
          (void)xv_set(item19, PANEL_VALUE, 1, 0);
          (void)xv_set(item20, PANEL_VALUE, 0, 0);
#ifndef SVR4
          (void)xv_set(item21, PANEL_VALUE, 0, 0);
#endif SVR4
          (void)xv_set(item22, PANEL_VALUE, "1", 0); /*function_loop_choice*/
          (void)xv_set(item23, PANEL_VALUE, "1", 0); /*board_loop_choice*/
	  (void)xv_set(item24, PANEL_VALUE, 1, 0);   /*fb_locking_choice*/
        } else
        {
          tests[test_id]->data = (caddr_t)0x01E7FFFF; /* function loop count */
          tests[test_id]->special = (char *)1;     /* board loop count */
        }
        break;

    case BW2: 		/* frame buffers running OpenWindows */
    case COLOR2:
    case COLOR3:
    case COLOR4:
    case COLOR5:
    case COLOR6:
    case COLOR8:
    case SBUS_BW2:
    case SBUS_COLOR6:
        if (!tty_mode)
        {
          (void)xv_set(item1,  PANEL_VALUE, 0, 0);  /* fb_locking enabled */
        }
        break;

    case MP4:
        if (!tty_mode)
        {
          (void)xv_set(item1, PANEL_VALUE, 0, 0);
          (void)xv_set(item2, PANEL_VALUE, 0, 0);
          (void)xv_set(item3, PANEL_VALUE, 0, 0);
          (void)xv_set(item4, PANEL_VALUE, 0, 0);
          (void)xv_set(item5, PANEL_VALUE, 0x0f, 0);
        } else
        {
          tests[test_id]->data = 0;               /* enable all three tests */
          tests[test_id]->special = (char *)0x0f; /* enable 4 processors */
        }
        break;

    case ZEBRA1:
	if (!tty_mode)
	{
          (void)xv_set(item1, PANEL_VALUE, 0, 0);	/* access_choice */
          (void)xv_set(item2, PANEL_VALUE, 0, 0);    /* mode_choice */
							/*Fast mode as default*/
	} else
	{
	  tests[test_id]->data = (caddr_t)(0<<2);	/* mode=0 for Fast */ 
	}
	break;

    case ZEBRA2:
	if (!tty_mode)
	{
          (void)xv_set(item1, PANEL_VALUE, 0, 0);	/* access_choice */
          (void)xv_set(item2, PANEL_VALUE, 0, 0);    /* mode_choice */
          (void)xv_set(item3, PANEL_VALUE, 0, 0);	/* image_choice */
          (void)xv_set(item4, PANEL_VALUE, 0, 0);    /* resolution_choice*/
	} else
	{
	  tests[test_id]->data = (caddr_t)(0<<2);    /* mode=0 for Fast */
	}
	break;

    case SPIF:	/* defaults to internal port */
	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_VALUE, 1, 0);   /* internal port */
	  (void)xv_set(item2, PANEL_VALUE, 0, 0);   /* printer port */
	  (void)xv_set(item3, PANEL_VALUE, 0, 0);   /* 96-pin loopback */
	  (void)xv_set(item4, PANEL_VALUE, 0, 0);   /* 25-pin loopback */
	  (void)xv_set(item5, PANEL_VALUE, 0, 0);   /* echo tty */
	  (void)xv_set(item6, PANEL_VALUE, 6, 0);   /* port baud rate */
	  (void)xv_set(item7, PANEL_VALUE, 3, 0);   /* character size */
	  (void)xv_set(item8, PANEL_VALUE, 0, 0);   /* stop bit */
	  (void)xv_set(item9, PANEL_VALUE, 0, 0);   /* parity port */
	  (void)xv_set(item10, PANEL_VALUE, 1, 0);  /* flow control type */
	  (void)xv_set(item11, PANEL_VALUE, 0, 0);  /* serial port */
	  (void)xv_set(item12, PANEL_VALUE, 0, 0);  /* test data type */
	}
	else
	{
	  tests[test_id]->data = (caddr_t)0x103601;
	}
	break;

    case XB:  /* xbox/xboard */
        if ( !tty_mode)
        {
          (void)xv_set(item1, PANEL_VALUE, 0, 0);   /* mode */
          (void)xv_set(item2, PANEL_VALUE, "6", 0); /* time */
        }
        else
        {
          tests[test_id]->data = (caddr_t)0;
          tests[test_id]->special = (caddr_t)6;
        }
        break;

    case USER:
	if (tests[test_id]->scalable)
	{
	  i = cur_instance;
	  if (i > number_processors) i = number_processors;
	}
	else
	  i = 1;
	i += test_id-1;
	if (!tty_mode)
	{
	  if (tests[i]->special != NULL)
	    (void)xv_set(item1, PANEL_VALUE, tests[i]->special, 0);
	  else
	    (void)xv_set(item1, PANEL_VALUE, "", 0);
	}
	else
	  tests[i]->env = tests[i]->special;
	break;

    case ISDN:                  /* default to Packet Size=1024,
					Packet Count=10, B1=T, B2=H */
        if (!tty_mode)
        {
          (void)xv_set(item1, PANEL_VALUE, "1024", 0); /* Size */
          (void)xv_set(item2, PANEL_VALUE, "10", 0); /* Count */
          (void)xv_set(item3, PANEL_VALUE, 1, 0); /* B1 Data Mode */
          (void)xv_set(item4, PANEL_VALUE, 0, 0); /* B2 Data Mode */
        } 
        else
        {   
	  tests[test_id]->data = (caddr_t)0x2a;
          tests[test_id]->special = (caddr_t)0x400;
        } 
        break;

    default:
	break;				/* does nothing */
  }

  /****** reset scalability stuff here ******/
  if (!tty_mode)
  {
    if (tests[test_id]->scalable)
    {
      for (i = test_id, j = 1 ; j <= max_instances ; i++, j++)
        tests[i]->tmp_pam = 0;
      (void)xv_set(item100, PANEL_VALUE, number_processors, 0);  
      i = cur_instance;
      if (i > number_processors)
      {
	i = number_processors;
	cur_instance = number_processors;
      }
      (void)xv_set(item101, PANEL_VALUE, i, 0);  
    }
    else
    {
      tests[test_id]->tmp_pam = 0;
      i = 1;
    }

    if (number_processors > 1)
    {
      (void)xv_set(item102, PANEL_VALUE, tests[test_id+i-1]->tmp_pam, 0);
      previous_pam = tests[test_id+i-1]->tmp_pam;
    }

    if ((int)xv_get(option_frame, FRAME_CMD_PUSHPIN_IN) == FALSE)
	  option_destroy_proc(XV_NULL-1, (Event *)(NULL-1));
	  /* set it permanently */
  }
  else		/* set it directly in TTY mode */
  {
    if (tests[test_id]->scalable)
    {
      for (i = test_id, j = 1 ; j <= max_instances ; i++, j++)
      {
        tests[i]->pam = 0;
	tests[i]->all_inst = number_processors;
      }
      if (cur_instance > number_processors) cur_instance = number_processors;
    }
    else
      tests[test_id]->pam = 0;
  }
}

/******************************************************************************
 * option_destroy_proc, sets up the arguments for the test according to       *
 * user's option selection before destroying the option popup without	      *
 * confirmer.								      *
 ******************************************************************************/
option_destroy_proc(item, event)
Panel_item item;
Event	*event;
{
  int	test_id, tmp, i, num, b, instance_id;
  char	*temp, *temp1;
  char  tmp2[92];
  unsigned long tmp1;

  test_id = option_id;
  if (tests[test_id]->scalable)
  {
    if (item != XV_NULL && item != XV_NULL-1)
    {
      processor_instance_proc(item100, (Event *)NULL);
      processor_instance_proc(item101, (Event *)NULL);
      /* to make sure the text item input is valid */
    }
    instance_id = cur_instance-1;
  }

  switch (tests[test_id]->id)		/* depend on which test it is */
  {
    case PMEM:
	break;				/* does nothing */

    case VMEM:				/* scalable */
	(opts+instance_id)->data = (caddr_t)xv_get(item1, PANEL_VALUE);
	(opts+instance_id)->special =
			(char *)atoi((char *)xv_get(item2, PANEL_VALUE));
	break;

    case AUDIO:
	tmp = atoi((char *)xv_get(item2, PANEL_VALUE));
	if (tmp > 255) tmp = 255;
	else if (tmp < 0) tmp = 0;
	tests[test_id]->special = (char *)tmp;
	tests[test_id]->data = (caddr_t)xv_get(item1, PANEL_VALUE);
	break;
    case DBRI:
	if (tests[test_id]->conf->uval.devinfo.status == 2)
	{
		tests[test_id]->data = 
		(caddr_t)(int)xv_get(item1, PANEL_VALUE) ;
	}
	else
	{
		sprintf(audbri_ref_file, "%s", xv_get(item7, PANEL_VALUE));
		tests[test_id]->special = audbri_ref_file;
		tests[test_id]->data = (caddr_t)(
		  ((int)xv_get(item6, PANEL_VALUE)<<6) |
		  ((int)xv_get(item5, PANEL_VALUE)<<5) |
		  ((int)xv_get(item4, PANEL_VALUE)<<4) |
		  ((int)xv_get(item3, PANEL_VALUE)<<3) |
		  ((int)xv_get(item2, PANEL_VALUE)<<2) |
		  (int)xv_get(item1, PANEL_VALUE) ); 
	}
	break;

    case CPU_SP:
	tests[test_id]->data = (caddr_t)xv_get(item1, PANEL_VALUE);
	break;

    case ENET0:				/* scalable */
    case ENET1:
    case ENET2:
    case OMNI_NET:
    case FDDI:
    case FDDI_SBUS:
    case TRNET:
        (opts+instance_id)->data = (caddr_t) (
                                    (int)xv_get(item4, PANEL_VALUE) << 16|
                                    (int)xv_get(item3, PANEL_VALUE) << 8 |
                                    (int)xv_get(item2, PANEL_VALUE) << 1 |
                                    (int)xv_get(item5, PANEL_VALUE));

        sprintf(target_host, "%s", xv_get(item1, PANEL_VALUE));
        (opts+instance_id)->special = target_host;
        break;

    case CDROM:
	tmp = atoi((char *)xv_get(item7, PANEL_VALUE));
	if (tmp > 100) tmp = 100;
	else if (tmp < 0) tmp = 0;
	tests[test_id]->data = (caddr_t)(tmp << 8);
	tmp = (int)xv_get(item1, PANEL_VALUE) |
	  ((int)xv_get(item2, PANEL_VALUE)<<3) | ((int)xv_get(item3, PANEL_VALUE)<<4) |
	  ((int)xv_get(item5, PANEL_VALUE)<<5) | ((int)xv_get(item6, PANEL_VALUE)<<6);
	tests[test_id]->data = (caddr_t)((int)tests[test_id]->data | tmp) ;
	tmp = atoi((char *)xv_get(item4, PANEL_VALUE));
	if (tmp > 255) tmp = 255;
	else if (tmp < 0) tmp = 0;
	tests[test_id]->special = (char *)tmp;
	break;
	
    case SCSIDISK1:		/* scalable */
    case XYDISK1:
    case XDDISK1:
    case IPIDISK1:
    case IDDISK1:
    case SFDISK1:
    case OBFDISK1:
	(opts+instance_id)->data = (caddr_t) (
		(int)(xv_get(item1, PANEL_VALUE) << 7) |
		(int)xv_get(item2, PANEL_VALUE) << 4 |
		(int)xv_get(item3, PANEL_VALUE));
	break;

    case SCSIDISK2:		/* scalable */
    case XYDISK2:
    case XDDISK2:
    case IPIDISK2:
    case IDDISK2:
    case SFDISK2:
    case OBFDISK2:
	(opts+instance_id)->data = (caddr_t)xv_get(item1, PANEL_VALUE);
	break;

    case MAGTAPE1:
    case MAGTAPE2:
    case SCSITAPE:
	tests[test_id]->data = (caddr_t)(
	  ((int)xv_get(item2, PANEL_VALUE)<<8) | 
	  ((int)xv_get(item3, PANEL_VALUE)<<3) |
	  ((int)xv_get(item5, PANEL_VALUE)<<5) | 
	  ((int)xv_get(item6, PANEL_VALUE)<<6) |
	  ((int)xv_get(item9, PANEL_VALUE)<<10)|
	  (atoi((char *)xv_get(item10, PANEL_VALUE))<<16));
	if (!qic150 && !exabyte_8200)	/* format */
	  tests[test_id]->data = (caddr_t)((int)(tests[test_id]->data) | (int)xv_get(item1, PANEL_VALUE));
	if (ctlr_type == 3)		/* take care of recon test option too */
	  tests[test_id]->data = (caddr_t)((int)(tests[test_id]->data) | (int)xv_get(item7, PANEL_VALUE) << 7);
	if (cart_tape || qic150)
	  tests[test_id]->data = (caddr_t)((int)(tests[test_id]->data) | (int)xv_get(item8, PANEL_VALUE) << 9);
	tests[test_id]->special =
			(char *)atoi((char *)xv_get(item4, PANEL_VALUE));
	break;

    case TV1:
	tests[test_id]->data = (caddr_t)((int)xv_get(item1, PANEL_VALUE) |
				    ((int)xv_get(item2, PANEL_VALUE) << 1) |
				    ((int)xv_get(item3, PANEL_VALUE) << 2) |
				    ((int)xv_get(item4, PANEL_VALUE) << 3));
	break;

    case IPC:
	tests[test_id]->data = (caddr_t)((int)xv_get(item1, PANEL_VALUE) |
				    ((int)xv_get(item2, PANEL_VALUE) << 1));
	break;

    case MCP:
    case MTI:
        (void)strcpy(((struct loopback *)(tests[test_id]->data))->from,
				(char *)xv_get(item1, PANEL_VALUE));
        (void)strcpy(((struct loopback *)(tests[test_id]->data))->to,
				(char *)xv_get(item2, PANEL_VALUE));

	break;

    case SCP:
    case SCP2:
        (void)strcpy(((struct loopback *)(tests[test_id]->data))->from,
				(char *)xv_get(item1, PANEL_VALUE));
        (void)strcpy(((struct loopback *)(tests[test_id]->data))->to,
				(char *)xv_get(item2, PANEL_VALUE));
	break;

    case SBUS_HSI:   /* refer to above sketch for data field arrangement */  
        tests[test_id]->data = (caddr_t) (
                                    (int)xv_get(item3, PANEL_VALUE) << 4 |
                                    (int)xv_get(item2, PANEL_VALUE) << 1 |
                                    (int)xv_get(item1, PANEL_VALUE) );
        break;

    case CBR:
        tests[test_id]->special = (char *)xv_get(item1, PANEL_VALUE);

        tmp = atoi((char *)xv_get(item2, PANEL_VALUE));
        if (tmp > 128) tmp = 128;
        else if (tmp < 0) tmp = 0;
        tests[test_id]->data =
            (caddr_t) (((int)tests[test_id]->data & (~0xff)) | tmp);

        tmp = atoi((char *)xv_get(item3, PANEL_VALUE));
        if (tmp > 16) tmp = 16;
        else if (tmp < 0) tmp = 0;
        tests[test_id]->data =
            (caddr_t) (((int)tests[test_id]->data & (~0xff00)) | (tmp<<8));

        tmp = atoi((char *)xv_get(item4, PANEL_VALUE));
        if (tmp > 512) tmp = 512;
        else if (tmp < 0) tmp = 0;
        tests[test_id]->data =
            (caddr_t) (((int)tests[test_id]->data & (~0x3ff0000)) | (tmp<<16));

#ifndef SVR4 
        tmp = (int)xv_get(item5, PANEL_VALUE);
        tests[test_id]->data =
            (caddr_t) (((int)tests[test_id]->data & ~0x1C000000) | (tmp<<26));
#endif SVR4
 
        tmp = (int)xv_get(item6, PANEL_VALUE);
        tests[test_id]->data =
            (caddr_t) (((int)tests[test_id]->data & ~0xE0000000) | (tmp<<29));
        break;

    case HSI:
	tests[test_id]->data = (caddr_t)((int)xv_get(item1, PANEL_VALUE) << 4 |
				    (int)xv_get(item2, PANEL_VALUE) << 2 |
				    (int)xv_get(item3, PANEL_VALUE));
	break;

    case GP:
	tests[test_id]->data = (caddr_t)xv_get(item1, PANEL_VALUE);
	break;

    case PRESTO:
	tests[test_id]->data = (caddr_t)xv_get(item1, PANEL_VALUE);
        break;

    case VFC:
	break;			/* does nothing */

    case CG12:
        tmp = atoi((char *)xv_get(item13, PANEL_VALUE));
        tests[test_id]->data = (caddr_t) (
	   (int)xv_get(item1, PANEL_VALUE) |
          ((int)xv_get(item2, PANEL_VALUE)<<1) | 
	  ((int)xv_get(item3, PANEL_VALUE)<<2) |
          ((int)xv_get(item4, PANEL_VALUE)<<3) | 
	  ((int)xv_get(item5, PANEL_VALUE)<<4) |
	  ((int)xv_get(item6, PANEL_VALUE)<<5) | 
	  ((int)xv_get(item7, PANEL_VALUE)<<6) |
	  ((int)xv_get(item8, PANEL_VALUE)<<7) | 
	  ((int)xv_get(item9, PANEL_VALUE)<<8) |
	  ((int)xv_get(item10, PANEL_VALUE)<<9)| 
	  ((int)xv_get(item11, PANEL_VALUE)<<10) |
	  ((int)xv_get(item15, PANEL_VALUE)<<11) |
	  (tmp<<12) );
        tmp = atoi((char *)xv_get(item14, PANEL_VALUE));
        tests[test_id]->special = (char *)tmp;
        break;

    case GT:
        tmp = atoi((char *)xv_get(item22, PANEL_VALUE));
        tests[test_id]->data = (caddr_t) (
	(int)xv_get(item1, PANEL_VALUE) |
        ((int)xv_get(item2, PANEL_VALUE)<<1)   | 
	((int)xv_get(item3, PANEL_VALUE)<<2)   |
        ((int)xv_get(item4, PANEL_VALUE)<<3)   | 
	((int)xv_get(item5, PANEL_VALUE)<<4)   |
        ((int)xv_get(item6, PANEL_VALUE)<<5)   | 
	((int)xv_get(item7, PANEL_VALUE)<<6)   |
        ((int)xv_get(item8, PANEL_VALUE)<<7)   | 
	((int)xv_get(item9, PANEL_VALUE)<<8)   |
        ((int)xv_get(item10, PANEL_VALUE)<<9)  | 
	((int)xv_get(item11, PANEL_VALUE)<<10) |
        ((int)xv_get(item12, PANEL_VALUE)<<11) | 
	((int)xv_get(item13, PANEL_VALUE)<<12) |
        ((int)xv_get(item14, PANEL_VALUE)<<13) | 
	((int)xv_get(item15, PANEL_VALUE)<<14) |
        ((int)xv_get(item16, PANEL_VALUE)<<15) | 
	((int)xv_get(item17, PANEL_VALUE)<<16) |
        ((int)xv_get(item18, PANEL_VALUE)<<17) | 
	((int)xv_get(item19, PANEL_VALUE)<<18) |
        ((int)xv_get(item20, PANEL_VALUE)<<19) | 
#ifndef SVR4
        ((int)xv_get(item21, PANEL_VALUE)<<20) | 
#endif SVR4
	((int)xv_get(item24, PANEL_VALUE)<<21) |
	(tmp << 24) );

        tmp = atoi((char *)xv_get(item23, PANEL_VALUE));
        tests[test_id]->special = (char *)tmp;
        break;

    case BW2: 		/* frame buffers running OpenWindows */
    case COLOR2:
    case COLOR3:
    case COLOR4:
    case COLOR5:
    case COLOR6:
    case COLOR8:
    case SBUS_BW2:
    case SBUS_COLOR6:
	tests[test_id]->data = (caddr_t)xv_get(item1, PANEL_VALUE);
        break;

    case MP4:
        tests[test_id]->data =  
        (caddr_t)((int)xv_get(item1, PANEL_VALUE) |
        ((int)xv_get(item2, PANEL_VALUE)<<1) |
        ((int)xv_get(item3, PANEL_VALUE)<<2) |
        ((int)xv_get(item4, PANEL_VALUE)<<3) );
        tests[test_id]->special = (char *)xv_get(item5, PANEL_VALUE);
        break;

    case ZEBRA1:
	tests[test_id]->data = (caddr_t) (
	(int)xv_get(item1, PANEL_VALUE) | (int)xv_get(item2, PANEL_VALUE)<<2);
	break;

    case ZEBRA2:
	tests[test_id]->data = (caddr_t) (
	(int)xv_get(item1, PANEL_VALUE) |
	((int)xv_get(item2, PANEL_VALUE)<<2) | 
	((int)xv_get(item3, PANEL_VALUE)<<4) |
	((int)xv_get(item4, PANEL_VALUE)<<6) );
	break;

    case SPIF:
	tests[test_id]->data = (caddr_t)(
	   (int)xv_get(item1, PANEL_VALUE)| 
	  ((int)xv_get(item2, PANEL_VALUE)<<1) | 
	  ((int)xv_get(item3, PANEL_VALUE)<<2) |
	  ((int)xv_get(item4, PANEL_VALUE)<<3) |
	  ((int)xv_get(item5, PANEL_VALUE)<<4) | 
	  ((int)xv_get(item8, PANEL_VALUE)<<5) | 
	  ((int)xv_get(item6, PANEL_VALUE)<<8) | 
	  ((int)xv_get(item7, PANEL_VALUE)<<12) | 
	  ((int)xv_get(item9, PANEL_VALUE)<<16) |
	  ((int)xv_get(item10, PANEL_VALUE)<<20) |
	  ((int)xv_get(item11, PANEL_VALUE)<<24) |
	  ((int)xv_get(item12, PANEL_VALUE)<<28) );
	break;

    case XB:
        tmp = atoi((char *)xv_get(item2, PANEL_VALUE));
        if (tmp > 32768) tmp = 32768;
        else if (tmp < 0) tmp = 0;
        tests[test_id]->special = (char *)tmp;
        tests[test_id]->data = (caddr_t)xv_get(item1, PANEL_VALUE);

	if ( tests[test_id]->data != 0 ) {
	    /* some cards in xbox ? non-transparent not allowed */
            if ((int)tests[test_id]->conf->uval.devinfo.status) {
           	confirm("Non-transparent mode is allowed only when all xbox slots are empty.", TRUE);
		tests[test_id]->data = (caddr_t)0;
            }
	}

        break;

    case USER:
	if (tests[test_id]->scalable)
	  i = test_id + instance_id;
	else
	  i = test_id;
	temp = (char *)xv_get(item1, PANEL_VALUE);
	if (tests[i]->env != NULL)
	{
	  if (strcmp(tests[i]->env, temp) == 0) break;
		/* nothing was changed */
	  if (tests[i]->env != tests[i]->special)
	      free(tests[i]->env);	/* free the old option string */
	}
	else if (strlen(temp) == 0) break;	/* no option was specified */
	temp1 = malloc(strlen(temp)+2);
	strcpy(temp1, temp);
	tests[i]->env = temp1;
	break;

    case ISDN:

	tmp1 = atoi((char *)xv_get(item2, PANEL_VALUE));
	if (tmp1 > 1073741824) tmp1 = 1073741824;
	else if (tmp1 < 0) tmp1 = 0;
	tests[test_id]->data = (caddr_t)(tmp1 << 2);

	tmp = ((int)xv_get(item3, PANEL_VALUE)<<1) |
	  (int)xv_get(item4, PANEL_VALUE);
	tests[test_id]->data = (caddr_t)((int)tests[test_id]->data | tmp) ;

	tmp1 = atoi((char *)xv_get(item1, PANEL_VALUE));
	if (tmp1 > 68719476736) tmp1 = 68719476736;
	else if (tmp1 < 0) tmp1 = 0;
	tests[test_id]->special = (char *)tmp1;

        break;

    default:
	break;
  }

  if (item == XV_NULL) return;

  /****** save value of all_inst and pam values ******/
  if (tests[test_id]->scalable)
  {
    tmp = (int)xv_get(item100, PANEL_VALUE);
    for (i = 0 ; i < max_instances ; i++)
    {
	tests[test_id+i]->pam = tests[test_id+i]->tmp_pam;
	tests[test_id+i]->special = (opts+i)->special;
	tests[test_id+i]->data = (opts+i)->data;
    }
    if (tmp != tests[test_id]->all_inst)	/* update the status display */
    {
      if ((running == GO || running == SUSPEND) && tests[test_id]->id == VMEM)
	vmem_sync = TRUE;		/* need to resync the VMEM test */
      for (i = 0 ; i < max_instances ; i++)
	tests[test_id+i]->all_inst = tmp;
      if (tests[test_id]->enable && tests[test_id]->type != 2)
        print_status();
    }
  }
  else
    tests[test_id]->pam = tests[test_id]->tmp_pam;

  if ((int)xv_get(option_frame, FRAME_CMD_PUSHPIN_IN) == FALSE)
    frame_destroy_proc(option_frame);
}

/******************************************************************************
 * panel_label(), sets the label of the option popup.			      *
 * Input: label, the string to be the label of the popup.		      *
 ******************************************************************************/
panel_label(label)
char	*label;			/* the option label */
{
  if (!tty_mode)
    (void)xv_set(option_frame, XV_LABEL, label, 0);
  else
    (void)mvwprintw(tty_option, 0, (58-(int)strlen(label))/2,
			"<< Test Options - %s >>", label);	/* centerized */
}

/******************************************************************************
 * panel_printf() prints one line of message on the panel subwindow.	      *
 * Input: panel_handle, the panel to display the message on.		      *
 *	  msg, the message to be displayed.				      *
 * Note: if tty_col/tty_row is -1, they are defaulted to col/row + OFFSET.    *
 * 	 if col is -1, it will be changed to the best fit position.	      *
 ******************************************************************************/
#define	TTY_COL1	3	/* starting position of the first column */
#define	TTY_COL2	42	/* starting position of the second column */
#define	TTY_COL23	28	/* 2nd column of 3 columns screen */
#define	TTY_COL3	54	/* 3rd column */
#define	TTY_COL_OFFSET	22	/* TTY column offset from the Xview version */
#define	TTY_ROW_OFFSET	2	/* TTY row offset from the Xview version */
panel_printf(panel_handle, msg, col, row, tty_col, tty_row)
Panel_item	panel_handle;	/* the panel to display the message on */
char		*msg;		/* message to be printed */
int		col, row;	/* starting character position of the message */
int	tty_col, tty_row;	/* starting position of the message(tty mode) */
{
  char	*tmp, *strchr(), save;
  int	offset;

  if (!tty_mode)
  {
    if (col == -1)		/* let's decide which column is the best */
    {
	tmp = strchr(msg, ':');
	if (tmp != NULL)
	{
	  offset = tmp - msg;
	  col = longest - offset -2;
	  if (col < 0) col = 0;
	}
	else col = 0;
    }

    (void)xv_create(panel_handle, PANEL_MESSAGE,
		PANEL_LABEL_STRING,	msg,
		PANEL_LABEL_BOLD,	TRUE,
		XV_X,			xv_col(panel_handle, col),
		XV_Y,			xv_row(panel_handle, row),
		0);
  }
  else
  {
    if (tty_row == -1) tty_row = row + TTY_ROW_OFFSET;
    if (col == -1)
    {
	if (tty_col == -1) tty_col = TTY_COL_OFFSET+3;
	tmp = strchr(msg, ':');
	if (tmp != NULL)
	{
	  ++tmp;
	  save = *tmp;
	  *tmp = '\0';
	  (void)mvwaddstr(tty_option, tty_row, tty_col, msg);
	  *tmp = save;
	  (void)mvwaddstr(tty_option, tty_row, tty_col+longest-3, tmp);
	}
	else
	  (void)mvwaddstr(tty_option, tty_row, tty_col, msg);
    }
    else
    {
      if (tty_col == -1) tty_col = col + TTY_COL_OFFSET;
      (void)mvwaddstr(tty_option, tty_row, tty_col, msg);
    }
  }
}

/******************************************************************************
 * option_item(), initialize the option items on option popup or on the	      *
 * option window in TTY mode.						      *
 * Note: if tty_col/tty_row is -1, they are defaulted to col/row + OFFSET +4. *
 ******************************************************************************/
static	Panel_item
option_item(panel_handle, choice, value, col, row, tty_col, tty_row)
Panel	panel_handle;
struct	option_choice	*choice;
int	value;				/* index to choice->choice */
int	col, row, tty_col, tty_row;
{
  Panel_item	item;
  char	buf[82];
  int i ;
  char choice_buf[300];

  if (tty_mode)
  {
    if (tty_col == -1) tty_col = TTY_COL_OFFSET+col+4;/* col defaulted to -1 */
    if (tty_row == -1) tty_row = row + TTY_ROW_OFFSET;
    if (value >= choice->num) value = 0;
    (void)sprintf(buf, "(%c)%s", choice->com, choice->label);
    (void)mvwaddstr(tty_option, tty_row, tty_col, buf);
    wclrtoeol(tty_option);

    (void)sprintf(buf, "%s", choice->choice[value]);
    (void)mvwaddstr(tty_option, tty_row, tty_col+longest-2, buf);
    wclrtoeol(tty_option);

    return((Panel_item)0);
  }
  else
  {
    switch (choice->type)
    {
      case CYCLE_ITEM:
	item = xv_create(panel_handle,	PANEL_CHOICE,
		PANEL_LABEL_STRING,     choice->label,
		XV_Y,			xv_row(panel_handle, row),
		0);

	  (void)xv_set(item, PANEL_CHOICE_STRINGS,
		choice->choice[0], choice->choice[1], 
		choice->choice[2], choice->choice[3], 0, 0);

	  (void)xv_set(item, PANEL_VALUE, value, 0);

	break;

      case STACK_ITEM:
	item = xv_create(panel_handle,	PANEL_CHOICE_STACK,
		PANEL_LABEL_STRING,     choice->label,
		XV_Y,			xv_row(panel_handle, row),
		0);

	if (choice->num <= 4)
	  (void)xv_set(item, PANEL_CHOICE_STRINGS,
		choice->choice[0], choice->choice[1],
		choice->choice[2], choice->choice[3], 0, 0);
	else if (choice->num <= 8)
	  (void)xv_set(item, PANEL_CHOICE_STRINGS,
		choice->choice[0], choice->choice[1],
		choice->choice[2], choice->choice[3],
		choice->choice[4], choice->choice[5],
		choice->choice[6], choice->choice[7], 0, 0);
	else
	  (void)xv_set(item, PANEL_CHOICE_STRINGS,
		choice->choice[0], choice->choice[1],
		choice->choice[2], choice->choice[3],
		choice->choice[4], choice->choice[5],
		choice->choice[6], choice->choice[7],
		choice->choice[8], choice->choice[9],
		choice->choice[10], choice->choice[11],
		choice->choice[12], choice->choice[13],
		choice->choice[14], choice->choice[15], 0, 0);

	(void)xv_set(item, PANEL_VALUE, value, 0);

	break;

      case TOGGLE_ITEM:
	item = xv_create(panel_handle, PANEL_TOGGLE,
		PANEL_CHOICE_STRINGS,	choice->label, 0,
		PANEL_TOGGLE_VALUE,	0, value,
        	XV_Y,           	xv_row(panel_handle, row),
		0);
	break;

      case TEXT_ITEM:
	item = xv_create(panel_handle,	PANEL_TEXT,
		PANEL_LABEL_STRING,     choice->label,
		PANEL_VALUE,  		choice->choice[value],
		PANEL_NOTIFY_LEVEL,	PANEL_SPECIFIED,
		PANEL_NOTIFY_STRING,	"\n\r\t\033",
		XV_Y,			xv_row(panel_handle, row),
		0);
	break;

      case NUMERIC_TEXT:
	item = xv_create(panel_handle,		PANEL_NUMERIC_TEXT,
		PANEL_LABEL_STRING,     	choice->label,
		PANEL_VALUE_DISPLAY_LENGTH,  	3,
		PANEL_VALUE_STORED_LENGTH,  	3,
		PANEL_VALUE,  			atoi(choice->choice[value]),
		PANEL_MIN_VALUE,  		0,
		PANEL_MAX_VALUE,  		128,
		PANEL_NOTIFY_LEVEL,		PANEL_SPECIFIED,
		PANEL_NOTIFY_STRING,		"\n\r\t\033",
		XV_Y,				xv_row(panel_handle, row),
		0);
	break;

      case MP_CHECK_BOX:
        item = xv_create(panel_handle,  PANEL_CHECK_BOX,
                PANEL_LABEL_STRING,     choice->label,
                PANEL_LAYOUT,           PANEL_HORIZONTAL,
                PANEL_CHOICE_NCOLS,     4,
                PANEL_CHOOSE_ONE,       FALSE,
                XV_Y,                   xv_row(panel_handle, row),
                0);

        for (i = 0; i < number_processors; i++)
            (void)xv_set(item, PANEL_CHOICE_STRING, i, choice->choice[i], 0);

        (void)xv_set(item, PANEL_VALUE, value, 0);
        break;

      case CHECK_BOX_ITEM:
	item = xv_create(panel_handle,	PANEL_CHECK_BOX,
		PANEL_LABEL_STRING,     choice->label,
		PANEL_LAYOUT,		PANEL_HORIZONTAL,
		PANEL_CHOICE_NCOLS,	4,
		PANEL_CHOOSE_ONE,       FALSE,
		XV_Y,			xv_row(panel_handle, row),
		0);

        for (i = 0; i < choice->num; i++)
            (void)xv_set(item, PANEL_CHOICE_STRING, i, choice->choice[i], 0);
 
	(void)xv_set(item, PANEL_VALUE, value, 0);
	break;

      default:
	return((Panel_item)0);
    }

    /* line them up and set help tag */
    (void)xv_set(item, PANEL_VALUE_X, xv_col(panel_handle, longest+col+1), 
	        XV_HELP_DATA,		choice->helpstr,
		0);

    return(item);
  }
}

/******************************************************************************
 * option_item2(), adjusts the col and row numbers according to the specified *
 * number of column(in tty_colno), row offset(in tty_offset), and whether     *
 * the starting row number is odd(in tty_odd).				      *
 * tty_row = (done_row+tty_odd)/tty_colno + tty_offset 			      *
 ******************************************************************************/
static	Panel_item
option_item2(panel_handle, choice, value, col, row)
Panel	panel_handle;
struct	option_choice	*choice;
int	value;				/* index to choice->choice */
int	col, row;
{
  int	colno, tty_col, tty_row ;

  if (!tty_mode)
    return(option_item(panel_handle, choice, value, col, row, -1, -1));
  else
  {
    colno = (row+tty_odd)%tty_colno;
    if (colno == 0) tty_col = TTY_COL1;
    else if (colno == 1)
    {
      if (tty_colno == 2) tty_col = TTY_COL2;
      else tty_col = TTY_COL23;
    }
    else
      tty_col = TTY_COL3;

    tty_row = (row+tty_odd)/tty_colno + tty_offset;
    return(option_item(panel_handle, choice, value, col, row,tty_col,tty_row));
  }
}

/******************************************************************************
 * Initialize the items in the option popup, depends on which test it is.     *
 * Input: test_id, internal test number.				      *
 * Output: the popup panel's handle.					      *
 * Note: if done_row > 10, the TTY screen needs to have multiple columns.     *
 ******************************************************************************/
Panel	init_opt_panel(test_id)
int		test_id;
{
  int	done_row=0, add_row;
  int	unit, i;
  float amt;
  Panel	panel_handle;
  char	tmp[62];			/* buffer for messages on popup's */
  char	tmp1[62];			/* buffer for messages on popup's */
  char	*tapename;
  struct option_choice	*tmp_choice;
  char  *tmpname="/tmp/sundiag.XXXXXX";
  char  domainname[40];                 /* buffer stores domainname */
  int   ypup;                           /* if yp running, & tmp pointer */
  static  long  hostid;                 /* to store hex value for ENET info */
  FILE  *enet_fp;                       /* points to tmpname */
  struct hostent *hp;                   /* host entry info for ENET info */
  struct sockaddr_in myaddr;            /* address of this machine */
  char name[12];                        /* used to store hostid number */
					/* returned by sysinfo */
  char net_device_name[20];		/* used to store network device name */


  if (!tty_mode)
    /* create the panel */
    panel_handle = xv_get(option_frame, FRAME_CMD_PANEL, 0); 

  option_id = test_id;			/* save the test I.D. */
  tty_colno = 1;			/* defaulted to just one column */
  longest = 21;		/* defaulted to 21(based on "# of Instances:"), */
			/* needs to be reassigned if longer than 15 */

  switch (tests[test_id]->id)		/* depend on which test it is */
  {
    case PMEM:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
	(void)sprintf(tmp, "Amount: %d MB",
		tests[test_id]->conf->uval.meminfo.amt);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);
	panel_printf(panel_handle, "Options: None", 1, 2, -1, -1);
	done_row = 3;
	break;

    case VMEM:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
	(void)sprintf(tmp, "Amount: %d MB",
		tests[test_id]->conf->uval.meminfo.amt);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 2, -1, -1);

	item1 = option_item(panel_handle, &wait_choice,
				(int)tests[test_id]->data, -1, 3, -1, -1);

	(void)sprintf(tmp1, "%d", (int)tests[test_id]->special);
	reserve_choice.choice[0] = tmp1;
	item2 = option_item(panel_handle, &reserve_choice, 0, -1, 4, -1, -1);

	if (!tty_mode)
	{
	  (void)xv_set(item2, 
		PANEL_VALUE_DISPLAY_LENGTH,	6,
		PANEL_VALUE_STORED_LENGTH,	6,
		0);
	}
	done_row = 5 ;
	break;

    case AUDIO:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);

	item1 = option_item(panel_handle, &audio_choice,
				(int)tests[test_id]->data&1, -1, 2, -1, -1);
	(void)sprintf(tmp1, "%d", (int)tests[test_id]->special);
	loud_choice.choice[0] = tmp1;
	item2 = option_item(panel_handle, &loud_choice, 0, -1, 3, -1, -1);
	if (!tty_mode)
	{
	  (void)xv_set(item2, 
		PANEL_VALUE_DISPLAY_LENGTH,	3,
		PANEL_VALUE_STORED_LENGTH,	3,
		0);
	}

	done_row = 4;
        break;

    case DBRI:
        panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);

	if (tests[option_id]->conf->uval.devinfo.status == 2)
	{
           item1 = option_item(panel_handle, &sunergy_test_choice,
                        (int)tests[test_id]->data & 0x1, -1, 2, -1, -1);
           done_row = 3;
	}
	else
	{
           item6 = option_item(panel_handle, &audbri_audio_choice,
                   ((int)tests[test_id]->data & 0x40) >> 6, -1, 7, -1, -1);
           item5 = option_item(panel_handle, &audbri_controls_choice,
                   ((int)tests[test_id]->data & 0x20) >> 5, -1, 6, -1, -1);
           item4 = option_item(panel_handle, &audbri_crystal_choice,
                   ((int)tests[test_id]->data & 0x10) >> 4, -1, 5, -1, -1);
           item3 = option_item(panel_handle, &audbri_loop_calib_choice,
                   ((int)tests[test_id]->data & 0x8) >> 3, -1, 4, -1, -1);
           item2 = option_item(panel_handle, &audbri_loop_choice,
                   ((int)tests[test_id]->data & 0x4) >> 2, -1, 3, -1, -1);
           item1 = option_item(panel_handle, &audbri_loop_type_choice,
                   (int)tests[test_id]->data & 0x1 , -1, 2, -1, -1);
	 
	   audbri_ref_file_choice.choice[0] =
					(char *)tests[test_id]->special;
	   item7 = option_item(panel_handle, 
				&audbri_ref_file_choice, 0, -1, 8, -1, -1);
	   if (!tty_mode) {
	     (void)xv_set(item7, 
		PANEL_VALUE_DISPLAY_LENGTH,	25,
		PANEL_VALUE_STORED_LENGTH,	200,
		0);
	   }
           done_row = 9;
	}
        break;
 
    case CPU_SP:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
	sprintf(tmp, "Ports: tty%c & tty%c", (char)tests[test_id]->special,
		(char)tests[test_id]->special+1);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 2, -1, -1);

	*(cpusp_choice.choice[0]) = (char)tests[test_id]->special;
	*(cpusp_choice.choice[1]) = (char)tests[test_id]->special+1;
	*(cpusp_choice.choice[2]) = (char)tests[test_id]->special;
	*(cpusp_choice.choice[2]+2) = (char)tests[test_id]->special+1;
	*(cpusp_choice.choice[3]) = (char)tests[test_id]->special;
	*(cpusp_choice.choice[3]+2) = (char)tests[test_id]->special+1;
	item1 = option_item(panel_handle, &cpusp_choice,
				(int)tests[test_id]->data, -1, 3, -1, -1);

	done_row = 4;
	break;

    case ENET0:
    case ENET1:
    case ENET2:
    case OMNI_NET:
    case FDDI:
    case FDDI_SBUS:
    case TRNET:
        panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: ", 1, 0, -1, -1);
        mktemp(tmpname);
        (void) sprintf(net_device_name, "%s", tests[test_id]->devname);
        get_myaddress(&myaddr, net_device_name);
        hp = gethostbyaddr((char *)&myaddr.sin_addr,
                        sizeof (struct in_addr), AF_INET);
        if (hp)
        {
            (void)sprintf(tmp,"Host Name: %s", hp->h_name);
            panel_printf(panel_handle, tmp, -1, 1, -1, -1);
            (void)sprintf(tmp,"Host Address: %s", inet_ntoa(myaddr.sin_addr));
            panel_printf(panel_handle, tmp, -1, 3, -1, -1);
        }
        else
        {
            (void)sprintf(tmp1, "can't get host entry");
            logmsg(tmp1, 1, FAILED_NET_INFO);
            (void)sprintf(tmp1,"Host Name: No Host Entry");
            panel_printf(panel_handle, tmp, -1, 1, -1, -1);
            (void)sprintf(tmp1,"Host Address: No Host Entry");
            panel_printf(panel_handle, tmp1, -1, 3, -1, -1);
        }
 
#ifdef SVR4
        sysinfo(SI_HW_SERIAL,name,11);
        hostid = atol(name);
#else
        hostid = gethostid();
#endif SVR4 

        (void)sprintf(tmp,"Host ID: %x", hostid);
        panel_printf(panel_handle, tmp, -1, 2, -1, -1);
 
        if ((ypup = getdomainname(domainname, 40)) == -1) {
                (void)sprintf(tmp1, "Can't get domain entry YP not running");
                logmsg(tmp1, 1, FAILED_NET_INFO);
                (void)sprintf(tmp1, "Domain Name: N/A - YP not running");
                panel_printf(panel_handle, tmp1, -1, 4, -1, -1);
        } else {
                (void)sprintf(tmp,"Domain Name: %s", domainname);
                panel_printf(panel_handle, tmp, -1, 4, -1, -1);
        }
 
        panel_printf(panel_handle, "Options:", 1, 5, -1, -1);

        sprintf(tmp1, "%s", tests[test_id]->special);
        target_host_choice.choice[0] = tmp1;
        item1 = option_item(panel_handle, &target_host_choice, 0, -1, 6, -1, -1);

	if (!tty_mode)
	{
            item2 = option_item(panel_handle, &test_type_choice, ((int)tests[test_id]->data & 0x0e) >> 1, -1, 7, -1, -1);
	}
	else
	{
            test_type_choice.choice[0] = (char *)
                        b_to_s2((((unsigned)tests[test_id]->data & 0x0e) >> 1),
				test_type_choice.num);
            item2 = option_item(panel_handle, &test_type_choice, 0, -1, 7, -1, -1);
	}

	(void)sprintf(tmp1, "%d", ((int)tests[test_id]->data & 0x0ff00) >> 8);
	timeout_choice.choice[0] = tmp1;
        item3 = option_item(panel_handle, &timeout_choice, 0, -1, 8, -1, -1);

	(void)sprintf(tmp1, "%u", ((unsigned int)tests[test_id]->data & 0xff0000) >> 16);
	retries_choice.choice[0] = tmp1;
        item4 = option_item(panel_handle, &retries_choice, 0, -1, 9, -1, -1);

        item5 = option_item(panel_handle, &warning_choice,
                                ((int)tests[test_id]->data & 0x1), 
                                -1, 10, -1, -1);
        if (!tty_mode)
        { 
          (void)xv_set(item1,
                PANEL_VALUE_DISPLAY_LENGTH,     20,
                PANEL_VALUE_STORED_LENGTH,      20,
                0);
          (void)xv_set(item3,
                PANEL_VALUE_DISPLAY_LENGTH,     3,
                PANEL_VALUE_STORED_LENGTH,      3,
                0);
          (void)xv_set(item4,
                PANEL_VALUE_DISPLAY_LENGTH,     3,
                PANEL_VALUE_STORED_LENGTH,      3,
                0);
        }
        done_row = 11;
	break;

    case CDROM:
	tty_colno = 2;		/* has 2 columns */
	tty_odd = 1;		/* add this before divided by tty_colno */
	tty_offset = 3;
	/* tty_row = (done_row+tty_odd)/tty_colno + tty_offset */
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, TTY_COL1-2, 2);
	amt = tests[test_id]->conf->uval.diskinfo.amt;
	(void)sprintf(tmp, "Capacity: %.1f MB", amt/1000);
	panel_printf(panel_handle, tmp, -1, 1, TTY_COL1, 3);
	unit = tests[test_id]->conf->uval.diskinfo.ctlr_type;
	(void)sprintf(tmp, "Controller: %s",
		disk_ctlr[unit>=NDISKCTLR?0:unit]);
	panel_printf(panel_handle, tmp, -1, 2, TTY_COL2, 3);
	(void)sprintf(tmp, "Host Adaptor: %s%d",
		tests[test_id]->conf->uval.diskinfo.ctlr,
		tests[test_id]->conf->uval.diskinfo.ctlr_num);
	panel_printf(panel_handle, tmp, -1, 3, TTY_COL1, 4);
	panel_printf(panel_handle, "Options:", 1, 4, TTY_COL1-2, 5);

	item1 = option_item2(panel_handle, &cdtype_choice,
		(int)tests[test_id]->data & 7, -1, 5);
	item2 = option_item2(panel_handle, &datatest1_choice,
		((int)tests[test_id]->data & 8) >> 3, -1, 6);
	item6 = option_item2(panel_handle, &datatest2_choice,
		((int)tests[test_id]->data & 0x40) >> 6, -1, 7);
	(void)sprintf(tmp1, "%d", (int)tests[test_id]->data >> 8);
	datatrack_choice.choice[0] = tmp1;
	item7 = option_item2(panel_handle, &datatrack_choice, 0, -1, 8);
	item5 = option_item2(panel_handle, &readmode_choice,
		((int)tests[test_id]->data & 0x20) >> 5, -1, 9);

	item3 = option_item2(panel_handle, &audiotest_choice,
		((int)tests[test_id]->data & 0x10) >> 4, -1, 10);
	(void)sprintf(tmp1, "%d", (int)tests[test_id]->special);
	volume_choice.choice[0] = tmp1;
	item4 = option_item2(panel_handle, &volume_choice, 0, -1, 11);
	if (!tty_mode)
	{
	  (void)xv_set(item4, 
		PANEL_VALUE_DISPLAY_LENGTH,	3,
		PANEL_VALUE_STORED_LENGTH,	3,
		0);
	  (void)xv_set(item7, 
		PANEL_VALUE_DISPLAY_LENGTH,	3,
		PANEL_VALUE_STORED_LENGTH,	3,
		0);
	}
	done_row = 12;
	break;

    case SCSIDISK1:
    case XYDISK1:
    case XDDISK1:
    case IPIDISK1:
    case IDDISK1:
    case SFDISK1:
    case OBFDISK1:
	longest = 24;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
	(void)sprintf(tmp, "Logical Name: %s",
		tests[test_id]->devname);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);
	amt = tests[test_id]->conf->uval.diskinfo.amt;
	(void)sprintf(tmp, "Capacity: %.1f MB", amt/1000);
	panel_printf(panel_handle, tmp, -1, 2, -1, -1);
	unit = tests[test_id]->conf->uval.diskinfo.ctlr_type;
	(void)sprintf(tmp, "Controller: %s",
		disk_ctlr[unit>=NDISKCTLR?0:unit]);
	panel_printf(panel_handle, tmp, -1, 3, -1, -1);
	if (tests[test_id]->conf->uval.diskinfo.ctlr_num != -1)
	  (void)sprintf(tmp, "Host Adaptor: %s%d",
		tests[test_id]->conf->uval.diskinfo.ctlr,
		tests[test_id]->conf->uval.diskinfo.ctlr_num);
	else
	  (void)sprintf(tmp, "Host Adaptor: %s",
		tests[test_id]->conf->uval.diskinfo.ctlr);
	panel_printf(panel_handle, tmp, -1, 4, -1, -1);

	panel_printf(panel_handle, "Options:", 1, 5, -1, -1);

	item1 = option_item(panel_handle, &raw_op_choice1,
			((int)tests[test_id]->data&0x80)>>7, -1, 6, -1, -1);
	item2 = option_item(panel_handle, &raw_op_choice2,
			((int)tests[test_id]->data&0x70)>>4, -1, 7, -1, -1);
        item3 = option_item(panel_handle, &raw_op_choice3,
			(int)tests[test_id]->data&0xf, -1, 8, -1, -1);

	done_row = 9;
	break;

    case SCSIDISK2:
    case XYDISK2:
    case XDDISK2:
    case IPIDISK2:
    case IDDISK2:
    case SFDISK2:
    case OBFDISK2:
	longest = 23;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
	(void)sprintf(tmp, "Logical Name: %s",
		tests[test_id]->devname);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);
	amt = tests[test_id]->conf->uval.diskinfo.amt;
	(void)sprintf(tmp, "Capacity: %.1f MB", amt/1000);
	panel_printf(panel_handle, tmp, -1, 2, -1, -1);
	unit = tests[test_id]->conf->uval.diskinfo.ctlr_type;
	(void)sprintf(tmp, "Controller: %s",
		disk_ctlr[unit>=NDISKCTLR?0:unit]);
	panel_printf(panel_handle, tmp, -1, 3, -1, -1);
	if (tests[test_id]->conf->uval.diskinfo.ctlr_num != -1)
	  (void)sprintf(tmp, "Host Adaptor: %s%d",
		tests[test_id]->conf->uval.diskinfo.ctlr,
		tests[test_id]->conf->uval.diskinfo.ctlr_num);
	else
	  (void)sprintf(tmp, "Host Adaptor: %s",
		tests[test_id]->conf->uval.diskinfo.ctlr);
	panel_printf(panel_handle, tmp, -1, 4, -1, -1);

	panel_printf(panel_handle, "Options:", 1, 5, -1, -1);
	item1 = option_item(panel_handle, &fstest_choice,
			(int)tests[test_id]->data&0xf, -1, 6, -1, -1);

	done_row = 7;
	break;

    case MAGTAPE1:
    case MAGTAPE2:
    case SCSITAPE:
	tty_colno = 2;		/* has 2 columns */
	tty_odd = 0;		/* add this before divided by tty_colno */
	tty_offset = 3;
	/* tty_row = (done_row+tty_odd)/tty_colno + tty_offset */
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, TTY_COL1-2, 2);

	tapename = "Unknown";
	qic150 = FALSE;
	exabyte_8200 = FALSE;
	exabyte_8500 = FALSE;
        exabyte_8505 = FALSE;
	hp_flt = FALSE;
	halfin = FALSE;
	cart_tape = FALSE;
        dat_tape = FALSE;
	for (i=0; tapes[i].t_type != 0; ++i)
	  if (tests[test_id]->conf->uval.tapeinfo.t_type == tapes[i].t_type)
	  {
	    tapename = tapes[i].t_name;
	    if (tapes[i].t_type==MT_ISVIPER1 || tapes[i].t_type==MT_ISWANGTEK1)
	      qic150 = TRUE;
	    else if (tapes[i].t_type==MT_ISEXABYTE)
              exabyte_8200 = TRUE;
            else if (tapes[i].t_type==MT_ISEXB8500)
              if (tests[test_id]->conf->uval.tapeinfo.status == FLT_COMP)
                exabyte_8505 = TRUE;
              else
                exabyte_8500 = TRUE; /* Add support for 5 G.B. drives too */
	    else if (tapes[i].t_type==MT_ISHP || tapes[i].t_type==MT_ISKENNEDY)
	      hp_flt = TRUE;
	    else if (tapes[i].t_type==MT_ISXY || tapes[i].t_type==MT_ISCPC)
	      halfin = TRUE;
            else if (tapes[i].t_type==MT_ISPYTHON)
              dat_tape = TRUE;
	    else
	      cart_tape = TRUE;
	    break;
	  }
	
	if (tapes[i].t_type == 0)	/* can't find the name */
	{
	  if (strcmp(tests[test_id]->conf->uval.tapeinfo.ctlr, "xtc") == 0 ||
	      strcmp(tests[test_id]->conf->uval.tapeinfo.ctlr, "tm") == 0)
	    halfin = TRUE;
	  else
	    cart_tape = TRUE;		/* default to SCSI tape */
	}

	(void)sprintf(tmp, "Drive Type: %s%s", tapename,
	    tests[test_id]->conf->uval.tapeinfo.status==FLT_COMP?"(DC)":"");
	panel_printf(panel_handle, tmp, -1, 1, TTY_COL1, 3);
	if (strcmp(tests[test_id]->conf->uval.tapeinfo.ctlr, "sc") != 0 &&
		(cart_tape || qic150))
	  ctlr_type = 3;			/* SCSI3, can do recon */
	else
	  ctlr_type = 2;			/* SCSI2 or other tape drives */
	(void)sprintf(tmp, "Host Adaptor: %s%d",
		tests[test_id]->conf->uval.tapeinfo.ctlr,
		tests[test_id]->conf->uval.tapeinfo.ctlr_num);
	panel_printf(panel_handle, tmp, -1, 2, TTY_COL2, 3);

	done_row = 3;
	panel_printf(panel_handle, "Options:", 1, done_row++, TTY_COL1-2, 4);
	
	if (exabyte_8500 || exabyte_8505)
            if (tests[test_id]->conf->uval.tapeinfo.status == FLT_COMP)
              item1 = option_item2(panel_handle, &density_choice_exb8500,
                        (int)tests[test_id]->data & 3, -1, done_row++);
            else
              item1 = option_item2(panel_handle, &density_choice_exb8500_nodc,
                        (int)tests[test_id]->data & 3, -1, done_row++);
        else if (dat_tape)
            if (tests[test_id]->conf->uval.tapeinfo.status == FLT_COMP)
              item1 = option_item2(panel_handle, &density_choice_dat,
                        (int)tests[test_id]->data & 3, -1, done_row++);
            else
              item1 = option_item2(panel_handle, &density_choice_dat_nodc,
                        (int)tests[test_id]->data & 3, -1, done_row++);

        else if (!qic150 && !exabyte_8200)
	  if (hp_flt)
	  {
	    if (tests[test_id]->conf->uval.tapeinfo.status == FLT_COMP)
	      item1 = option_item2(panel_handle, &density_choice,
		(int)tests[test_id]->data & 7, -1, done_row++);
	    else
	      item1 = option_item2(panel_handle, &density_choice_nodc,
		(int)tests[test_id]->data & 3, -1, done_row++);
	  }
	  else if (halfin)
	    item1 = option_item2(panel_handle, &density_choice_halfin,
		(int)tests[test_id]->data & 3, -1, done_row++);
	  else
	    item1 = option_item2(panel_handle, &format_choice,
		(int)tests[test_id]->data & 3, -1, done_row++);

	item2 = option_item2(panel_handle, &mode_choice,
		((int)tests[test_id]->data & 0x100) >> 8, -1, done_row++);
	item3 = option_item2(panel_handle, &length_choice,
		((int)tests[test_id]->data & 0x18) >> 3, -1, done_row++);
	(void)sprintf(tmp, "%u", (unsigned)(tests[test_id]->special));
	block_choice.choice[0] = tmp;
	item4 = option_item2(panel_handle, &block_choice, 0, -1, done_row++);

	if (!tty_mode)
	  (void)xv_set(item4, 
		PANEL_VALUE_DISPLAY_LENGTH,	10,
		PANEL_VALUE_STORED_LENGTH,	10,
		0);

	item5 = option_item2(panel_handle, &file_choice,
		((int)tests[test_id]->data & 0x20) >> 5, -1, done_row++);
	item6 = option_item2(panel_handle, &stream_choice,
		((int)tests[test_id]->data & 0x40) >> 6, -1, done_row++);

	if (ctlr_type == 3)	/* allow the SCSI-reconnect on SCSI3 only */
	  item7 = option_item2(panel_handle, &recon_choice,
		((int)tests[test_id]->data & 0x80) >> 7, -1, done_row++);

	if (cart_tape || qic150)
	  item8 = option_item2(panel_handle, &retension_choice,
		((int)tests[test_id]->data & 0x200) >> 9, -1, done_row++);

	item9 = option_item2(panel_handle, &clean_choice,
		((int)tests[test_id]->data & 0x400) >> 10, -1, done_row++);

	(void)sprintf(tmp1, "%u", (unsigned)(tests[test_id]->data) >> 16);
	pass_choice.choice[0] = tmp1;
	item10 = option_item2(panel_handle, &pass_choice, 0, -1, done_row++);
	if (!tty_mode)
	  (void)xv_set(item10, 
		PANEL_VALUE_DISPLAY_LENGTH,	10,
		PANEL_VALUE_STORED_LENGTH,	10,
		0);
	break;

    case TV1:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);
	item1 = option_item(panel_handle, &ntsc_choice,
			(int)tests[test_id]->data & 1, -1, 2, -1, -1);
	item2 = option_item(panel_handle, &yc_choice,
			((int)tests[test_id]->data & 2) >> 1, -1, 3, -1, -1);
	item3 = option_item(panel_handle, &yuv_choice,
			((int)tests[test_id]->data & 4) >> 2, -1, 4, -1, -1);
	item4 = option_item(panel_handle, &rgb_choice,
			((int)tests[test_id]->data & 8) >> 3, -1, 5, -1, -1);

	done_row = 6;
	break;

    case IPC:
	longest = 24;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);
	item1 = option_item(panel_handle, &floppy_choice,
			(int)tests[test_id]->data & 1, -1, 2, -1, -1);
	item2 = option_item(panel_handle, &printer_choice,
			((int)tests[test_id]->data & 2) >> 1, -1, 3, -1, -1);

	done_row = 4;
	break;

    case MCP:
    case MTI:
    case SCP:
    case SCP2:
	  if (tests[test_id]->id == MCP)
	  {
	    (void)sprintf(tmp, "%s%d", "Asynchronous Line Mux 2 #",
		tests[test_id]->unit);
	    unit = (unsigned int)'h' + tests[test_id]->unit;
	    (void)sprintf(tmp1, "Ports: tty%c0-tty%cf", unit, unit);
	  }
	  else if (tests[test_id]->id == MTI)
	  {
	    (void)sprintf(tmp, "%s%d", "Asynchronous Line Mux #",
		tests[test_id]->unit);
	    (void)sprintf(tmp1, "Ports: tty%d0-tty%df",
		tests[test_id]->unit, tests[test_id]->unit);
	  }
	  else if (tests[test_id]->id == SCP)
	  {
	    (void)sprintf(tmp, "%s%d", "SunLink Communication Processor #",
		tests[test_id]->unit);
	    unit = (unsigned int)'a' + tests[test_id]->unit;
	    (void)sprintf(tmp1, "Ports: dcp%c0-dcp%c3", unit, unit);
	  }
	  else			/* SCP2 */
	  {
	    (void)sprintf(tmp, "%s%d", "SunLink Communication Processor 2 #",
		tests[test_id]->unit);
	    (void)sprintf(tmp1, "Ports: mcph%d-mcph%d",
		tests[test_id]->unit*4, tests[test_id]->unit*4 + 3);
	  }
	  panel_label(tmp);
	  panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
	  panel_printf(panel_handle, tmp1, -1, 1, -1, -1);
	  done_row = 2;

	panel_printf(panel_handle, "Options:", 1, done_row++, -1, -1);
	panel_printf(panel_handle,"Loopback Assignments:",-1,done_row++,-1,-1);

	from_choice.choice[0] =
		((struct loopback *)(tests[test_id]->data))->from;
	item1 = option_item(panel_handle,&from_choice,0,-1,done_row++, -1, -1);

	to_choice.choice[0] =
		((struct loopback *)(tests[test_id]->data))->to;
	item2 = option_item(panel_handle,&to_choice,0,-1,done_row++, -1, -1);

	if (!tty_mode)
	{
	  (void)xv_set(item1, 
		PANEL_VALUE_DISPLAY_LENGTH,	16,
		PANEL_VALUE_STORED_LENGTH,	21,
		0);

	  (void)xv_set(item2, 
		PANEL_VALUE_DISPLAY_LENGTH,	16,
		PANEL_VALUE_STORED_LENGTH,	21,
		0);
	}

	break;

    case SBUS_HSI:  
	longest = 24;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);

	(void)sprintf(tmp, "Ports: %d, %d, %d, %d",
		tests[test_id]->unit*4, tests[test_id]->unit*4 + 1,
		tests[test_id]->unit*4 + 2, tests[test_id]->unit*4 + 3);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);

        (void)sprintf(tmp, "Port type: RS449");
        panel_printf(panel_handle, tmp, -1, 2, -1, -1);

        (void)sprintf(tmp, "Protocol: HDLC");
        panel_printf(panel_handle, tmp, -1, 3, -1, -1);

	panel_printf(panel_handle, "Options:", 1, 4, -1, -1);

	item1 = option_item(panel_handle, &sbus_clock_choice,
			((int)tests[test_id]->data & 1), -1, 5, -1, -1);

	item2 = option_item(panel_handle, &internal_loopback_choice,
			((int)tests[test_id]->data & 2) >> 1, -1, 6, -1, -1);

	if (tests[test_id]->unit == 0)
	  tmp_choice = &sbus_loopback_choice;
	else if (tests[test_id]->unit == 1)
	  tmp_choice = &sbus_loopback_choice1;
	else if (tests[test_id]->unit == 2)
	  tmp_choice = &sbus_loopback_choice2;

	item3 = option_item(panel_handle, tmp_choice,
			((int)tests[test_id]->data & 0x070) >> 4, -1, 7, -1, -1);

	if (!tty_mode)
	{
	  (void)xv_set(item1, PANEL_NOTIFY_PROC, sbus_hsi_mixport_proc, 0);
	  (void)xv_set(item2, PANEL_NOTIFY_PROC, sbus_hsi_mixport_proc, 0);
	  (void)xv_set(item3, PANEL_NOTIFY_PROC, sbus_hsi_mixport_proc, 0);
	}

	done_row = 8;
	break;

    case CBR:
        longest = 30;
        done_row = 0;
        panel_label(tests[test_id]->label);
        panel_printf(panel_handle, "Configurations:  ", 1, done_row, -1, -1);
        panel_printf(panel_handle, "128 KB PIO Mode", 16, done_row++, -1, -1);
        panel_printf(panel_handle, "16 MB DVMA Mode", 16, done_row++, -1, -1);
        panel_printf(panel_handle, "Options:", 1, done_row++, -1, -1);

        if (!tty_mode)
            item1 = option_item(panel_handle, &cbr_mode_choice,
               (int)tests[test_id]->special & 0x7, -1, done_row++, -1, -1);
        else
        {   
            cbr_mode_choice.choice[0] = (char *)
            b_to_s2((int)tests[test_id]->special & 0x7, cbr_mode_choice.num);
            item1 = option_item(panel_handle, &cbr_mode_choice, 0, -1, 
                    done_row++, -1, -1);
        }

        (void)sprintf(tmp1, "%d", (int)tests[test_id]->data & 0xff);
        pio_size_choice.choice[0] = tmp1;
        item2 = option_item(panel_handle, &pio_size_choice, 0, -1, 
                done_row++, -1, -1);
         
        (void)sprintf(tmp1, "%d", ((int)tests[test_id]->data & 0xff00) >> 8);
        dvma_size_choice.choice[0] = tmp1;
        item3 = option_item(panel_handle, &dvma_size_choice, 0, -1, 
                done_row++, -1, -1);
         
        (void)sprintf(tmp1, "%d", ((int)tests[test_id]->data & 0x3ff0000)>>16);
        inter_counter_choice.choice[0] = tmp1;
        item4 = option_item(panel_handle, &inter_counter_choice, 0, -1, 
                done_row++, -1, -1);      
 
#ifndef SVR4
        item5 = option_item(panel_handle, &inter_level_choice,
                ((int)tests[test_id]->data & 0x1C000000)>>26, -1, 
                done_row++, -1, -1);
#endif SVR4

        item6 = option_item(panel_handle, &pattern_choice,
                ((unsigned int)tests[test_id]->data & 0xE0000000)>>29, -1, 
                done_row++, -1, -1);
 
 
        if (!tty_mode)
        {
          (void)xv_set(item2,
                PANEL_VALUE_DISPLAY_LENGTH,     5,
                PANEL_VALUE_STORED_LENGTH,      5,
                0);
          (void)xv_set(item3,
                PANEL_VALUE_DISPLAY_LENGTH,     5,
                PANEL_VALUE_STORED_LENGTH,      5,
                0);
          (void)xv_set(item4,
                PANEL_VALUE_DISPLAY_LENGTH,     5,
                PANEL_VALUE_STORED_LENGTH,      5,
                0);
        }
        break;

    case HSI:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);

	(void)sprintf(tmp, "Ports: hss%d & hss%d",
		tests[test_id]->unit*2, tests[test_id]->unit*2 + 1);
	panel_printf(panel_handle, tmp, -1, 1, -1, -1);

	panel_printf(panel_handle, "Options:", 1, 2, -1, -1);

	item1 = option_item(panel_handle, &clock_choice,
			((int)tests[test_id]->data & 16) >> 4, -1, 3, -1, -1);
	item2 = option_item(panel_handle, &type_choice,
			((int)tests[test_id]->data & 12) >> 2, -1, 4, -1, -1);

	if (tests[test_id]->unit == 0)
	  tmp_choice = &loopback_choice;
	else
	  tmp_choice = &loopback_choice1;

	item3 = option_item(panel_handle, tmp_choice,
			(int)tests[test_id]->data & 3, -1, 5, -1, -1);

	if (!tty_mode)
	{
	  (void)xv_set(item2, PANEL_NOTIFY_PROC, hsi_mixport_proc, 0);
	  (void)xv_set(item3, PANEL_NOTIFY_PROC, hsi_mixport_proc, 0);
	}

	done_row = 6;
	break;

    case GP:
	longest = 24;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);
	item1 = option_item(panel_handle, &gb_choice,
			(int)tests[test_id]->data & 1, -1, 2, -1, -1);
	done_row = 3;
	break;

    case PRESTO:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
        (void)sprintf(tmp, "Cache Size: %d KB",
                tests[test_id]->conf->uval.meminfo.amt);
        panel_printf(panel_handle, tmp, -1, 1, -1, -1);
        panel_printf(panel_handle, "Options: None", 1, 2, -1, -1);
        done_row = 3;
        item1 = option_item(panel_handle, &presto_ratio_choice,
          ((int)tests[test_id]->data & 0x1), -1, done_row++, -1, -1);
        done_row++;
        break;
	
    case CG12:
	longest = 26;
	tty_colno = 2;		/* has 2 columns */
	tty_odd = 0;		/* add this before divided by tty_colno */
	tty_offset = 2;
	/* tty_row = (done_row+tty_odd)/tty_colno + tty_offset */
        panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, TTY_COL1-2, 1);
        panel_printf(panel_handle, "Options:", 1, 1, TTY_COL1-2, 2);
        item1 = option_item2(panel_handle, &egret_sub1_choice,
                        (int)tests[test_id]->data & 0x1, -1, 2);
        item2 = option_item2(panel_handle, &egret_sub2_choice,
                        ((int)tests[test_id]->data & 0x2) >> 1, -1, 3);
        item3 = option_item2(panel_handle, &egret_sub3_choice,
                        ((int)tests[test_id]->data & 0x4) >> 2, -1, 4);
        item4 = option_item2(panel_handle, &egret_sub4_choice,
                        ((int)tests[test_id]->data & 0x8) >> 3, -1, 5);
        item5 = option_item2(panel_handle, &egret_sub5_choice,
                        ((int)tests[test_id]->data & 0x10) >> 4, -1, 6);
        item6 = option_item2(panel_handle, &egret_sub6_choice,
                        ((int)tests[test_id]->data & 0x20) >> 5, -1, 7);
        item7 = option_item2(panel_handle, &egret_sub7_choice,
                        ((int)tests[test_id]->data & 0x40) >> 6, -1, 8);
        item8 = option_item2(panel_handle, &egret_sub8_choice,
                        ((int)tests[test_id]->data & 0x80) >> 7, -1, 9);
        item9 = option_item2(panel_handle, &egret_sub9_choice,
                        ((int)tests[test_id]->data & 0x100) >> 8, -1, 10);
        item10 = option_item2(panel_handle, &egret_sub10_choice,
                        ((int)tests[test_id]->data & 0x200) >> 9, -1, 11);
        item11 = option_item2(panel_handle, &egret_sub11_choice,
                        ((int)tests[test_id]->data & 0x400) >> 10, -1, 12);
        item15 = option_item2(panel_handle, &fb_locking_choice,
                        ((int)tests[test_id]->data & 0x800) >> 11, -1, 13);

        (void)sprintf(tmp1, "%d", (int)tests[test_id]->data >> 12);
        function_loop_choice.choice[0] = tmp1;
        item13 = option_item2(panel_handle, &function_loop_choice, 0, -1, 14);
        (void)sprintf(tmp1, "%d", (int)tests[test_id]->special);
        board_loop_choice.choice[0] = tmp1;
        item14 = option_item2(panel_handle, &board_loop_choice, 0, -1, 15);
        if (!tty_mode)
        {
          (void)xv_set(item13,
                PANEL_VALUE_DISPLAY_LENGTH,     7,
                PANEL_VALUE_STORED_LENGTH,      7,
                0);
          (void)xv_set(item14,
                PANEL_VALUE_DISPLAY_LENGTH,     7,
                PANEL_VALUE_STORED_LENGTH,      7,
                0);
        }
        done_row = 16;
        break;

      case GT:
	longest = 30;
	tty_colno = 2;		/* has 2 columns */
	tty_odd = 0;		/* add this before divided by tty_colno */
	tty_offset = 2;
	/* tty_row = (done_row+tty_odd)/tty_colno + tty_offset */
        panel_label(tests[test_id]->label);
        panel_printf(panel_handle, "Options:", 1, 0, TTY_COL1-2, 1);
 
	done_row = 1;
        item1 = option_item2(panel_handle, &hawk_sub1_choice,
                        (int)tests[test_id]->data & 0x1, -1, done_row++);
        item2 = option_item2(panel_handle, &hawk_sub2_choice,
                        ((int)tests[test_id]->data & 0x2) >> 1, -1, done_row++);
        item3 = option_item2(panel_handle, &hawk_sub3_choice,
                        ((int)tests[test_id]->data & 0x4) >> 2, -1, done_row++);
        item4 = option_item2(panel_handle, &hawk_sub4_choice,
                        ((int)tests[test_id]->data & 0x8) >> 3, -1, done_row++);
        item5 = option_item2(panel_handle, &hawk_sub5_choice,
                        ((int)tests[test_id]->data & 0x10) >>4, -1, done_row++);
        item6 = option_item2(panel_handle, &hawk_sub6_choice,
                        ((int)tests[test_id]->data & 0x20) >>5, -1, done_row++);
        item7 = option_item2(panel_handle, &hawk_sub7_choice,
                        ((int)tests[test_id]->data & 0x40) >>6, -1, done_row++);
        item8 = option_item2(panel_handle, &hawk_sub8_choice,
                        ((int)tests[test_id]->data & 0x80) >> 7,-1, done_row++);
        item9 = option_item2(panel_handle, &hawk_sub9_choice,
                        ((int)tests[test_id]->data & 0x100) >>8,-1, done_row++);
        item10 = option_item2(panel_handle, &hawk_sub10_choice,
                        ((int)tests[test_id]->data & 0x200) >>9,-1, done_row++);
        item11 = option_item2(panel_handle, &hawk_sub11_choice,
                        ((int)tests[test_id]->data & 0x400)>>10,-1, done_row++);
        item12 = option_item2(panel_handle, &hawk_sub12_choice,
                        ((int)tests[test_id]->data & 0x800)>>11,-1, done_row++);
        item13 = option_item2(panel_handle, &hawk_sub13_choice,
                        ((int)tests[test_id]->data & 0x1000)>>12,-1,done_row++);
        item14 = option_item2(panel_handle, &hawk_sub14_choice,
                        ((int)tests[test_id]->data & 0x2000)>>13,-1,done_row++);
        item15 = option_item2(panel_handle, &hawk_sub15_choice,
                        ((int)tests[test_id]->data & 0x4000)>>14,-1,done_row++);
        item16 = option_item2(panel_handle, &hawk_sub16_choice,
                        ((int)tests[test_id]->data & 0x8000)>>15,-1,done_row++);
        item17 = option_item2(panel_handle, &hawk_sub17_choice,
                        ((int)tests[test_id]->data&0x10000)>>16,-1,done_row++);
        item18 = option_item2(panel_handle, &hawk_sub18_choice,
                        ((int)tests[test_id]->data&0x20000)>>17,-1,done_row++);
        item19 = option_item2(panel_handle, &hawk_sub19_choice,
                        ((int)tests[test_id]->data&0x40000)>>18,-1,done_row++);
        item20 = option_item2(panel_handle, &hawk_sub20_choice,
                        ((int)tests[test_id]->data&0x80000)>>19,-1,done_row++);
#ifndef SVR4
        item21 = option_item2(panel_handle, &hawk_sub21_choice,
                        ((int)tests[test_id]->data&0x100000)>>20,-1,done_row++);
#endif SVR4
        item24 = option_item2(panel_handle, &fb_locking_choice2,
                        ((int)tests[test_id]->data&0x200000)>>21,-1,done_row++);

        (void)sprintf(tmp1, "%d", (int)tests[test_id]->data >> 24);
        subtest_loop_choice.choice[0] = tmp1;
        item22 = option_item2(panel_handle, &subtest_loop_choice,
							0,-1,done_row++);
        (void)sprintf(tmp1, "%d", (int)tests[test_id]->special);
        test_sequence_loop_choice.choice[0] = tmp1;
        item23 = option_item2(panel_handle, &test_sequence_loop_choice,
							0,-1,done_row++);
        if (!tty_mode)
        {
          (void)xv_set(item22,
                PANEL_VALUE_DISPLAY_LENGTH,     4,
                PANEL_VALUE_STORED_LENGTH,      4,
                0);
          (void)xv_set(item22, PANEL_NOTIFY_PROC, hawk_subtest_loop_proc, 0);
          (void)xv_set(item23,
                PANEL_VALUE_DISPLAY_LENGTH,     7,
                PANEL_VALUE_STORED_LENGTH,      7,
                0);
        }
        break;

    case BW2: 		/* frame buffers running OpenWindows */
    case COLOR2:
    case COLOR3:
    case COLOR4:
    case COLOR5:
    case COLOR6:
    case COLOR8:
    case SBUS_BW2:
    case SBUS_COLOR6:
	longest = 21;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);
	item1 = option_item(panel_handle, &fb_locking_choice,
			(int)tests[test_id]->data & 1, -1, 2, -1, -1);
	done_row = 3;
	break;

    case MP4:
        longest = 24;
        (void)sprintf(tmp, "%s", "Multiprocessors");
        panel_label(tests[test_id]->label);
        panel_printf(panel_handle, "Configurations:", 1, 0, -1, 2);
        (void)sprintf(tmp, "# of processors: %d", tests[test_id]->unit);
        panel_printf(panel_handle, tmp, 4, 1, -1, 3);
        panel_printf(panel_handle, "Options:", 1, 2, -1, 4);

        done_row = 3;
        if (!tty_mode)
        {
            item5 = option_item(panel_handle, &processor_choice,
               (int)tests[test_id]->special, -1, done_row, -1, -1);
	    if (number_processors % 4)
	        done_row = done_row + (number_processors/4) + 1;
            else
	        done_row = done_row + (number_processors/4);
        }
        else
        {
            processor_choice.choice[0] =
			b_to_s((unsigned)tests[test_id]->special);
            item5 = option_item(panel_handle, &processor_choice,
                0, -1, done_row++, -1, -1);
        }
         
        item1 = option_item(panel_handle, &mp4_lock_unlock_choice,
          ((int)tests[test_id]->data & 0x1), -1, done_row++, -1, -1);
 
        item2 = option_item(panel_handle, &mp4_dataio_choice,
          ((int)tests[test_id]->data & 0x2) >> 1, -1, done_row++, -1, -1);
 
        item3 = option_item(panel_handle, &mp4_shmem_choice,
          ((int)tests[test_id]->data & 0x4) >> 2, -1, done_row++, -1, -1);
 
        item4 = option_item(panel_handle, &mp4_cache_choice,
          ((int)tests[test_id]->data & 0x8) >> 3, -1, done_row++, -1, -1);
 
        done_row++;
        break;

    case ZEBRA1:
        panel_label(tests[test_id]->label);
        panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
        (void)sprintf(tmp, "Printing Device: %s",
                tests[test_id]->devname);
        panel_printf(panel_handle, tmp, -1, 1, -1, -1);
 
        panel_printf(panel_handle, "Options:", 1, 2, -1, -1);
        item1 = option_item(panel_handle, &bpp_access_choice,
                        (int)tests[test_id]->data & 0x3, -1, 3, -1, -1);
        item2 = option_item(panel_handle, &bpp_mode_choice,
                        ((int)tests[test_id]->data & 0xC) >> 2, -1, 4, -1, -1);

        if (!tty_mode)
        {
          (void)xv_set(item1, PANEL_NOTIFY_PROC, zebra_access_proc, 0);
        }
	done_row = 5;
	break;

    case ZEBRA2: 
        panel_label(tests[test_id]->label);
        panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
        (void)sprintf(tmp, "Printing Device: %s",
                tests[test_id]->devname);
        panel_printf(panel_handle, tmp, -1, 1, -1, -1);
 
        panel_printf(panel_handle, "Options:", 1, 2, -1, -1); 
        item1 = option_item(panel_handle, &lpvi_access_choice, 
                        (int)tests[test_id]->data & 0x3, -1, 3, -1, -1); 
        item2 = option_item(panel_handle, &lpvi_mode_choice,    
                        ((int)tests[test_id]->data & 0xC) >> 2, -1, 4, -1, -1);
        item3 = option_item(panel_handle, &lpvi_image_choice,  
                ((int)tests[test_id]->data & 0x30) >> 4, -1, 5, -1, -1); 
        item4 = option_item(panel_handle, &lpvi_resolution_choice,     
                        ((int)tests[test_id]->data & 0xC0) >> 6, -1, 6, -1, -1);

        if (!tty_mode) 
        { 
          (void)xv_set(item1, PANEL_NOTIFY_PROC, zebra_access_proc, 0); 
          (void)xv_set(item3, PANEL_NOTIFY_PROC, lpvi_image_proc, 0); 
        }
        done_row = 7;
        break; 

    case SPIF:
	longest = 22;
	tty_colno = 2;		/* has 2 columns */
	tty_odd = 0;		/* add this before divided by tty_colno */
	tty_offset = 2;
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations:", 1, 0, TTY_COL1-2, 1);
	if (tests[test_id]->unit == 0)
	   (void)sprintf(tmp1, "Ports: ttyz0-ttyz07");
	else if (tests[test_id]->unit == 1)
	   (void)sprintf(tmp1, "Ports: ttyz08-ttyz0f");
	else if (tests[test_id]->unit == 2)
	   (void)sprintf(tmp1, "Ports: ttyz10-ttyz17");
	panel_printf(panel_handle, tmp1, -1, 1, TTY_COL1, 2);
	if (tests[test_id]->unit == 0)
	   (void)sprintf(tmp1, "  stclp0");
	else if (tests[test_id]->unit == 1)
	   (void)sprintf(tmp1, "  stclp1");
	else if (tests[test_id]->unit == 2)
	   (void)sprintf(tmp1, "  stclp2");
	panel_printf(panel_handle, tmp1, -1, 2, TTY_COL2, 2);
	panel_printf(panel_handle, "Options:", 1, 3, TTY_COL1-2, 3);

	done_row = 4;
	item3 = option_item2(panel_handle, &sp96_choice,
			((int)tests[test_id]->data & 4) >> 2, -1, done_row++);
	item1 = option_item2(panel_handle, &internal_choice,
			((int)tests[test_id]->data & 1),  -1, done_row++);
	item4 = option_item2(panel_handle, &db25_choice,
			((int)tests[test_id]->data & 8) >> 3, -1, done_row++);
	item2 = option_item2(panel_handle, &parallel_print_choice,
			((int)tests[test_id]->data & 2) >> 1, -1, done_row++);
	item5 = option_item2(panel_handle, &echo_tty_choice,
			((int)tests[test_id]->data & 16) >> 4, -1, done_row++);
	item7 = option_item2(panel_handle, &char_size_choice,
			((int)tests[test_id]->data & 0xf000)>>12,-1,done_row++);
	item8 = option_item2(panel_handle, &stop_bit_choice,
			((int)tests[test_id]->data & 32) >> 5, -1, done_row++);
	item6 = option_item2(panel_handle, &baud_rate_choice,
			((int)tests[test_id]->data & 0xf00) >>8,-1,done_row++);
	item9 = option_item2(panel_handle, &parity_choice,
		((int)tests[test_id]->data & 0xf0000) >> 16, -1, done_row++);
	item10 = option_item2(panel_handle, &flowctl_choice,
		((int)tests[test_id]->data & 0xf00000) >> 20, -1, done_row++);
	item12 = option_item2(panel_handle, &data_type_choice,
	     (int)((int)tests[test_id]->data & 0xf0000000) >> 28,-1,done_row++);

	if (tests[test_id]->unit == 0)
	  item11 = option_item2(panel_handle, &serial_port_choice,
		  ((int)tests[test_id]->data & 0xf000000) >> 24,-1,done_row++);
	else if (tests[test_id]->unit == 1)
	  item11 = option_item2(panel_handle, &serial_port_choice1,
		  ((int)tests[test_id]->data & 0xf000000) >> 24,-1,done_row++);
	else if (tests[test_id]->unit == 2)
	  item11 = option_item2(panel_handle, &serial_port_choice2,
		  ((int)tests[test_id]->data & 0xf000000) >> 24,-1,done_row++);
	else if (tests[test_id]->unit == 3)
	  item11 = option_item2(panel_handle, &serial_port_choice3,
		  ((int)tests[test_id]->data & 0xf000000) >> 24,-1,done_row++);
        if (!tty_mode) 
        { 
          (void)xv_set(item3, PANEL_NOTIFY_PROC, spif_tests_proc, 0); 
          (void)xv_set(item4, PANEL_NOTIFY_PROC, spif_tests_proc, 0); 
          (void)xv_set(item2, PANEL_NOTIFY_PROC, spif_tests_proc, 0); 
          (void)xv_set(item5, PANEL_NOTIFY_PROC, spif_tests_proc, 0); 
        }
	break;

    case XB:
        panel_label(tests[test_id]->label);
        panel_printf(panel_handle, "Configurations:", 1, 0, -1, -1);
        (void)sprintf(tmp, "Bridge Device: %s",
		tests[test_id]->devname);
        panel_printf(panel_handle, tmp, -1, 1, -1, -1);
        panel_printf(panel_handle, "Options:", 1, 2, -1, -1);
        item1 = option_item(panel_handle, &xb_mode_choice,
        	(int)tests[test_id]->data & 0x1, -1, 3, -1, -1);

        (void)sprintf(tmp1, "%d", (int)tests[test_id]->special);
        xb_time_choice.choice[0] = tmp1;
        item2 = option_item(panel_handle, &xb_time_choice, 0, -1, 4, -1, -1);
	if (!tty_mode)
        {
            (void)xv_set(item2,
                  PANEL_VALUE_DISPLAY_LENGTH,     4,
                  PANEL_VALUE_STORED_LENGTH,      4,
                  0);
        }
	done_row = 5;
        break;

    case USER:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
        panel_printf(panel_handle, "Options:", 1, 1, -1, -1); 
	if (tests[test_id]->env != NULL)
	  user_choice.choice[0] = tests[test_id]->env;
	else
	  user_choice.choice[0] = "";
	item1 = option_item(panel_handle, &user_choice, 0, -1, 2, -1, -1);
	if (!tty_mode)
	{
	  (void)xv_set(item1, 
		PANEL_VALUE_DISPLAY_LENGTH,	24,
		PANEL_VALUE_STORED_LENGTH,	256,
		0);
	  (void)xv_set(item1, PANEL_VALUE, user_choice.choice[0], 0);
	}
	done_row = 3;
	break;

    case ISDN:
        panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
	panel_printf(panel_handle, "Options:", 1, 1, -1, -1);

	(void)sprintf(tmp1, "%u", (int)tests[test_id]->special);
        isdn_size_choice.choice[0] = tmp1;
        item1 = option_item(panel_handle, &isdn_size_choice, 0, -1, 2, -1, -1);
	(void)sprintf(tmp1, "%u", ((unsigned)tests[test_id]->data & 0xfffffffc) >> 2);
        isdn_count_choice.choice[0] = tmp1;
        item2 = option_item(panel_handle, &isdn_count_choice, 0, -1, 3, -1, -1);
        item3 = option_item(panel_handle, &isdn_b1_mode_choice,
               ((int)tests[test_id]->data & 0x2) >> 1, -1, 4, -1, -1);
        item4 = option_item(panel_handle, &isdn_b2_mode_choice,
                                (int)tests[test_id]->data & 0x1, -1, 5, -1, -1);
 
	if (!tty_mode)
        {
          (void)xv_set(item1,
                PANEL_VALUE_DISPLAY_LENGTH,     8,
                PANEL_VALUE_STORED_LENGTH,      8,
                0);
          (void)xv_set(item2,
                PANEL_VALUE_DISPLAY_LENGTH,     8,
                PANEL_VALUE_STORED_LENGTH,      8,
                0);
        }
        done_row = 6;
        break;
 
    default:
	panel_label(tests[test_id]->label);
	panel_printf(panel_handle, "Configurations: None", 1, 0, -1, -1);
        panel_printf(panel_handle, "Options: None", 1, 1, -1, -1); 
	done_row = 2 ;
	break;
  }

  if (!tty_mode)
  {
    if (number_processors > 1 || tests[test_id]->scalable)
    {
      panel_printf(panel_handle, "Scalability Options:", 1, done_row++, -1, -1);
      if (tests[test_id]->scalable)
      {
	item100 = option_item(panel_handle, &num_instances_choice, 0, 
		-1, done_row++, -1, -1);
	item101 = option_item(panel_handle, &instances_choice, 0, 
		-1, done_row++, -1, -1);
      }
      if (number_processors > 1)
        item102 = option_item(panel_handle, &processor_mask_choice, 0, 
		-1, done_row++, -1, -1);
    }
    else
      panel_printf(panel_handle,"Scalability Options: None",1,done_row++,-1,-1);

    if (tests[test_id]->scalable)
    {
      if (opts == NULL) opts =
	(struct tmp_options *)malloc(sizeof(struct tmp_options)*max_instances);
      for (i=0; i < max_instances; ++i)
      {
	tests[test_id+i]->tmp_pam = tests[test_id+i]->pam;  /* load the pam */
	(opts+i)->special = tests[test_id+i]->special;	/* load the special */
	(opts+i)->data = tests[test_id+i]->data;  /* load the data(options) */
      }
      (void)xv_set(item100, PANEL_MAX_VALUE, max_instances+1, 0);
      (void)xv_set(item100, PANEL_VALUE, tests[test_id]->all_inst, 0);
      (void)xv_set(item100, PANEL_NOTIFY_PROC, processor_instance_proc, 0);
      (void)xv_set(item101, PANEL_MAX_VALUE, max_instances+1, 0);
      (void)xv_set(item101, PANEL_VALUE, 1, 0);
      (void)xv_set(item101, PANEL_NOTIFY_PROC, processor_instance_proc, 0);
    }
    else
      tests[test_id]->tmp_pam = tests[test_id]->pam;

    cur_instance = 1;

    if (number_processors > 1)
    {
      (void)xv_set(item102, PANEL_VALUE, tests[test_id]->tmp_pam, 0);
      (void)xv_set(item102, PANEL_NOTIFY_PROC, processor_instance_proc, 0);
      previous_pam = tests[test_id]->tmp_pam;
    }

    /* add row for additional scalibility items */
    done_row = done_row + (number_processors-1)/5 ;

    (void)xv_create(panel_handle, PANEL_BUTTON,
	PANEL_LABEL_STRING, 	"Reset",
	XV_X,			xv_col(panel_handle, 10),
	XV_Y,			xv_row(panel_handle, done_row),
	PANEL_NOTIFY_PROC,	option_default_proc,
        XV_HELP_DATA,		"sundiag:OptionsReset",
	0);

    (void)xv_create(panel_handle, PANEL_BUTTON,
	PANEL_LABEL_STRING, 	"Apply",
	PANEL_NOTIFY_PROC,	option_destroy_proc,
        XV_HELP_DATA,		"sundiag:OptionsApply",
	0);
  }
  else					/* display it on TTY screen */
  {
    (void)sprintf(tmp, "%d", (int)tests[test_id]->all_inst);
    num_instances_choice.choice[0] = tmp;
    (void)sprintf(tmp1, "%d", (int)tests[test_id]->my_inst);
    instances_choice.choice[0] = tmp1;
    cur_instance = (int)tests[test_id]->my_inst;
    processor_mask_choice.choice[0] = b_to_s((int)tests[test_id]->pam);
    if (tty_colno == 1)			/* one column options */
    {
      if (number_processors > 1 || tests[test_id]->scalable)
      {
        panel_printf(panel_handle, "Scalability Options:",
					1, done_row++, -1, -1);
        if (tests[test_id]->scalable)
	{
	  item100 = option_item(panel_handle, &num_instances_choice, 0, 
		-1, done_row++, -1, -1);
	  item101 = option_item(panel_handle, &instances_choice, 0, 
		-1, done_row++, -1, -1);
	}
	if (number_processors > 1)
          item102 = option_item(panel_handle, &processor_mask_choice, 0, 
		-1, done_row++, -1, -1);
      }
      else
        panel_printf(panel_handle,"Scalability Options: None",1,
							done_row++,-1,-1);
    }
    else
    {
      done_row = (done_row+tty_odd-1)/tty_colno+tty_offset+1;
      /* calculate the adjusted done_row number */
      if (number_processors > 1 || tests[test_id]->scalable)
      {
        panel_printf(panel_handle, "Scalability Options:",
					1, done_row, TTY_COL1-2, done_row++);
        if (tests[test_id]->scalable)
	{
	  item100 = option_item(panel_handle, &num_instances_choice, 0, 
		-1, done_row, TTY_COL1, done_row);
	  item101 = option_item(panel_handle, &instances_choice, 0, 
		-1, done_row, TTY_COL23, done_row);
	  if (number_processors > 1)
            item102 = option_item(panel_handle, &processor_mask_choice, 0, 
		-1, done_row, TTY_COL3, done_row);
	}
	else
          item102 = option_item(panel_handle, &processor_mask_choice, 0, 
		-1, done_row, TTY_COL1, done_row);
      }
      else
        panel_printf(panel_handle,"Scalability Options: None", 1, done_row,
			TTY_COL1-2, done_row);
    }

    touchwin(tty_option);
    (void)wrefresh(tty_option);
    (void)refresh();			/* restore the cursor */
  }

  return(panel_handle);
}

/*
 * Get host's IP address via ioctl.
  */

static
get_myaddress(addr, device)
struct sockaddr_in *addr;
char *device;
{
        int soc;
        char buf[1024];
        struct ifconf ifc;
        struct ifreq ifreq, *ifr;
        int len;


#ifdef SVR4
        if ((soc = open("/dev/ip", O_RDWR)) < 0) {
            perror ("next: open /dev/ip");
            exit(-1);
        }
#else
        if ((soc = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        {
                perror ("next: socket(AF_INET, SOCK_DGRAM, 0)");
                exit(-1);
        }
#endif SVR4

        bzero((char *) &ifc, sizeof(ifc));
        ifc.ifc_len = sizeof(buf);
        ifc.ifc_buf = &buf[0];
        if (ifioctl(soc, SIOCGIFCONF, (char *)&ifc) < 0) 
	{
                perror ("next: ioctl (SIOCGIFCONF)");
                exit(-1);
        }
        ifr = ifc.ifc_req;
        for (len = ifc.ifc_len; len; len -= sizeof ifreq, ifr++) 
	{
                ifreq = *ifr;
                if (ifioctl(soc, SIOCGIFFLAGS, (char *)&ifreq) < 0) 
		{
                        perror  ("next: ioctl (SIOCGIFFLAGS)");
                        exit(-1);
                }
                if ((ifreq.ifr_flags & IFF_UP) &&
                    		ifr->ifr_addr.sa_family == AF_INET) 
		{
			/* skip to next interface if not our test device */
			if (strcmp (ifreq.ifr_name, device) != 0)
                        {			
                                continue;
                        }
 
                        bzero ((char *) addr, sizeof (struct sockaddr_in));
                        *addr = *((struct sockaddr_in *)&ifr->ifr_addr);
                        break;
                }
        }
        (void) close(soc);
}

#ifdef SVR4
#include <sys/stropts.h>
#endif SVR4

ifioctl(s, cmd, arg)
        int s;
        int cmd;
        char *arg;
{
#ifdef SVR4
        struct strioctl ioc;
        int ret;

        bzero((char *) &ioc, sizeof(ioc));
        ioc.ic_cmd = cmd;
        ioc.ic_timout = 0;
        if (cmd == SIOCGIFCONF) {
                ioc.ic_len = ((struct ifconf *) arg)->ifc_len;
                ioc.ic_dp = ((struct ifconf *) arg)->ifc_buf;
        } else {
                ioc.ic_len = sizeof(struct ifreq);
                ioc.ic_dp = arg;
        }
        ret = ioctl(s, I_STR, (char *) &ioc);
        if (ret != -1 && cmd == SIOCGIFCONF)
                ((struct ifconf *) arg)->ifc_len = ioc.ic_len;
        return(ret);
#else
        return (ioctl(s, cmd, arg));
#endif SVR4
}

/******************************************************************************
 * update_options() updates all options of the specified test instance on the *
 * popup.								      *
 * input: test ID of the instance to be updated.			      *
 ******************************************************************************/
static	void	update_options(test_id)
int	test_id;
{
  int	instance_id;
  char	tmp[62];			/* buffer for messages on popup's */

  instance_id = cur_instance-1;
  switch (tests[test_id]->id)
  {
    case VMEM:
	(void)panel_set(item1,PANEL_VALUE,(int)(opts+instance_id)->data,0);
	(void)sprintf(tmp, "%d", (int)(opts+instance_id)->special);
	(void)panel_set(item2,PANEL_VALUE,tmp,0);
	break;

    case SCSIDISK1:
    case XYDISK1:
    case XDDISK1:
    case IPIDISK1:
    case IDDISK1:
    case SFDISK1:
    case OBFDISK1:
	(void)panel_set(item1,PANEL_VALUE,
			((int)(opts+instance_id)->data&0x80)>>7,0);
	(void)panel_set(item2,PANEL_VALUE,
			((int)(opts+instance_id)->data&0x70)>>4,0);
        (void)panel_set(item3,PANEL_VALUE, (int)(opts+instance_id)->data&0xf,0);
	break;

    case SCSIDISK2:
    case XYDISK2:
    case XDDISK2:
    case IPIDISK2:
    case IDDISK2:
    case SFDISK2:
    case OBFDISK2:
	(void)panel_set(item1,PANEL_VALUE,(int)(opts+instance_id)->data&0xf,0);
	break;

    case ENET0:
    case ENET1:
    case ENET2:
    case OMNI_NET:
    case FDDI:
    case FDDI_SBUS:
    case TRNET:
        (void)panel_set(item5,PANEL_VALUE,(int)(opts+instance_id)->data&0x01,0);
        (void)panel_set(item4,PANEL_VALUE,
			((int)(opts+instance_id)->data & 0x0ff0000) >> 16, 0);
        (void)panel_set(item3,PANEL_VALUE,
                        ((int)(opts+instance_id)->data & 0x0ff00) >> 8,0);
        (void)panel_set(item2,PANEL_VALUE,
			((int)(opts+instance_id)->data & 0x0e) >> 1, 0);

        (void)sprintf(target_host, "%s", (int)(opts+instance_id)->special);
        (void)panel_set(item1,PANEL_VALUE,target_host,0);
        break;

    case USER:
	if (tests[test_id+instance_id]->env != NULL)
	  (void)panel_set(item1,PANEL_VALUE,tests[test_id+instance_id]->env,0);
	else
	  (void)panel_set(item1,PANEL_VALUE,"",0);
	break;

    default:			/* does nothing if not defined here */
	break;
  }

}

/******************************************************************************
 * Notify procedure for scalability test selection section in option popup.   *
 ******************************************************************************/
static	processor_instance_proc(item, event)
Panel_item item;
Event	*event;
{
  int i, test_id, tmp1, tmp2;

  test_id = option_id;

  if (item == item100)	/* for "# of Instances" option */
  {
    tmp1 = (int)xv_get(item100, PANEL_VALUE);

    if (tmp1 > max_instances)
    {
	if (event == (Event *)NULL) tmp1 = max_instances;
	else if (event_is_button(event)) tmp1 = 1;
	else tmp1 = max_instances;

        (void)xv_set(item, PANEL_VALUE, tmp1, 0);
    }
    else if (tmp1 < 1)
    {
	if (event == (Event *)NULL) tmp1 = 1;
	else if (event_is_button(event)) tmp1 = max_instances;
	else tmp1 = 1;

        (void)xv_set(item, PANEL_VALUE, tmp1, 0);
    }

    /* need to check if instance is greater than # of instances */
    tmp2 = (int)xv_get(item101, PANEL_VALUE);
    if(tmp2 > tmp1)
    {
	(void)xv_set(item101, PANEL_VALUE, tmp1, 0);
	cur_instance = tmp1;
	update_options(test_id);  /* update the options of this instance */
	if (number_processors > 1)
	{
	  (void)xv_set(item102, PANEL_VALUE, tests[test_id+tmp1-1]->tmp_pam, 0);
	  previous_pam = tests[test_id+tmp1-1]->tmp_pam;
	}
    }
  } /* end of (item100) */
  else if (item == item101)	/* for "Instances" option */
  {
    option_destroy_proc(XV_NULL, (Event *)NULL); /* save current options */

    tmp1 = (int)xv_get(item100, PANEL_VALUE);
    tmp2 = (int)xv_get(item101, PANEL_VALUE);
    if (tmp2 > tmp1)
    {
	if (event == (Event *)NULL) tmp2 = tmp1;
	else if (event_is_button(event)) tmp2 = 1;
	else tmp2 = tmp1;

        (void)xv_set(item, PANEL_VALUE, tmp2, 0);
    }
    else if (tmp2 < 1)
    {
	if (event == (Event *)NULL) tmp1 = 1;
	else if (event_is_button(event)) tmp2 = tmp1;
	else tmp2 = 1;

        (void)xv_set(item, PANEL_VALUE, tmp2, 0);
    }

    cur_instance = tmp2;		/* save current instance */
    update_options(test_id);	/* update the options of this instance */
    if (number_processors > 1)
    {
      (void)xv_set(item102, PANEL_VALUE, tests[test_id+tmp2-1]->tmp_pam, 0);
					/* update the PAM */
      previous_pam = tests[test_id+tmp2-1]->tmp_pam;
    }
  } /* end of (item101) */
  else if (item == item102)	/* for "Processor Mask" selection */
  {
    if (tests[test_id]->scalable)
      tmp2 = (int)xv_get(item101, PANEL_VALUE);
    else
      tmp2 = 1;
    tmp1 = (int)xv_get(item102, PANEL_VALUE);
    if (tmp1 == 0) previous_pam = 0;
    else
    {
	previous_pam ^= tmp1;
	(void)xv_set(item102, PANEL_VALUE, previous_pam, 0);
    }
    tests[test_id+tmp2-1]->tmp_pam = previous_pam;
  }
}

/******************************************************************************
 * Notify procedure for the "Loops per subtest" option in GT popup.
 ******************************************************************************/
static  hawk_subtest_loop_proc(item, value, event)
Panel_item item;
int     value;
Event   *event;
{
        int loop_num_value;

        loop_num_value = (int)xv_get(item22, PANEL_VALUE);

        if (loop_num_value > 1023)
        {
                (void)xv_set(item22, PANEL_VALUE, "1023", 0);
        }
}

/******************************************************************************
 * Notify procedure for the "Port Type" & "Loopback" toggles in SBUS-HSI popup. ******************************************************************************/
static	sbus_hsi_mixport_proc(item, value, event)
Panel_item item;
int	value;
Event	*event;
{
  int clock_value, internal_lpbk_value, loopback_value;

  clock_value          = (int)xv_get(item1, PANEL_VALUE);
  internal_lpbk_value  = (int)xv_get(item2, PANEL_VALUE);
  loopback_value       = (int)xv_get(item3, PANEL_VALUE);

  if (item == item1)				    /* clock source item */
  {
    if ((value == 1) && (internal_lpbk_value == 1))
        (void)xv_set(item2, PANEL_VALUE, 0, 0);     /* force internal lpbk=0  */
  }
  else if (item == item2)			    /* internal loopbk item   */
  {
    if ((value !=0) && ((loopback_value >= 5) || (clock_value)))       
	(void)xv_set(item2, PANEL_VALUE, 0, 0);     /* force intl lpbk=0 if it's */ 
  }                                                 /* port to port lpbk or  */
                                                    /* external clock source  */

  else 						    /* Loopback item */
  {
    if (value >= 5) 				    /* if port to port, then  */
	(void)xv_set(item2, PANEL_VALUE, 0, 0);     /* force internal lpbk=0  */
  }
}						    

/******************************************************************************
 * Notify procedure for the "Port Type" and "Loopback" toggles in HSI popup.   *
 ******************************************************************************/
/*ARGSUSED*/
static	hsi_mixport_proc(item, value, event)
Panel_item item;
int	value;
Event	*event;
{
  if (item == item2)		/* Port Type item */
  {
    if (value == 3)		/* mixed port loopback */
      (void)xv_set(item3, PANEL_VALUE, 3, 0);    /* force 0-1 looback */
  }
  else				/* must be Loopback item */
  {
    if (value != 3 && (int)xv_get(item2, PANEL_VALUE) == 3)
      (void)xv_set(item2, PANEL_VALUE, 0, 0);    /* force RS449 type */
  }
}

/******************************************************************************
 * Notify procedure for "access" cycle in ZEBRA popup.
 *****************************************************************************/ 
static  zebra_access_proc(item, value, event)
Panel_item item;
int     value;
Event   *event;
{
  if (item == item1 && value == 1)            /* access type  item */
  {
      (void)xv_set(item1, PANEL_VALUE, 0, 0);  /* force back to writeonly */
      (void)confirm("Only \"Writeonly\" option is supported at this time.",
		TRUE);
  }
}

/******************************************************************************
 * Notify procedure for "image" cycle in ZEBRA lpvi popup.
 *****************************************************************************/
static  lpvi_image_proc(item, value, event)
Panel_item item;
int     value;
Event   *event;
{
  if (item == item3 && value == 2)   /* image type item with UserDefined value*/
  {
      (void)confirm("Please use \"u_image\" as UserDefined filename.",
                TRUE);
  }
}
/******************************************************************************
 * Notify procedure for "SPIF" spiftest test selection popup.                 *
 ******************************************************************************/
/*ARGSUSED*/
static	spif_tests_proc(item, value, event)
Panel_item item;
int	value;
Event	*event;
{
  if (item == item3)	/* for "sp-96" option */
  {
    /* if user selecting "db-25, Print or echo-tty" option with sp-96 enabled */
    if (value == 1 && ( ((int)xv_get(item2, PANEL_VALUE) == 1) || 
       ((int)xv_get(item4, PANEL_VALUE) == 1) || 
       (int)xv_get(item5, PANEL_VALUE) == 1) )
    {
      (void)xv_set(item, PANEL_VALUE, 0, 0);	/* force back to "disable" */
      (void)confirm(
        "Can't enable SP-96 when DB-25, Print or echo-tty test option is selected!",
	TRUE);
    }
  }
  else if (item == item4)	/* for "db-25" selection */
  {
    /* if user selecting "db-25 or sp-96 and echo-tty" option */
    if (value == 1 && ( ((int)xv_get(item5, PANEL_VALUE) == 1) ||
       (int)xv_get(item3, PANEL_VALUE) == 1) )
    {
      (void)xv_set(item, PANEL_VALUE, 0, 0);	/* force back to "disable" */
      (void)confirm(
        "Can't enable DB-25 when echo-tty or SP-96 test option is selected!", 
	TRUE);
    }
  }
  else if (item == item5)	/* for "echo-tty" selection */
  {
    /* if user selecting "db-25 or sp-96 and echo-tty" option */
    if (value == 1 && ( ((int)xv_get(item4, PANEL_VALUE) == 1) ||
       (int)xv_get(item3, PANEL_VALUE) == 1) )
    {
      (void)xv_set(item, PANEL_VALUE, 0, 0);	/* force back to "disable" */
      (void)confirm(
        "Can't enable echo-tty when DB-25 or SP-96 test option is selected!", 
	TRUE);
    }
  }
  else if (item == item2)	/* for "Parallel Print" selection */
  {
    /* if user selecting "SP-96 and Print" option */
    if (value == 1 && ((int)xv_get(item3, PANEL_VALUE) == 1) )
    {
      (void)xv_set(item, PANEL_VALUE, 0, 0);	/* force back to "disable" */
      (void)confirm(
        "Can't enable Parallel Print when SP-96 test option is selected!", 
	TRUE);
    }
  }
}

/******************************************************************************
 * set_max_tests(), sets the "max" field in the groups[] structure to the     *
 *	value passed in.						      *
 * Input: max_num, the max. # of tests allowed to be concurrently running     *
 *			in a group.					      *
 * Output: none.							      *
 ******************************************************************************/
set_max_tests(max_num)
int	max_num;
{
  int	i;

  for (i=0; i != ngroups; ++i)
    groups[i].max_no = max_num;	/* that's it */
}

/******************************************************************************
 * tty_test_option_proc(), processes the TTY version of test option commands. *
 * Output: TRUE, if needs to update the screen afterward; otherwise FALSE.    *
 ******************************************************************************/
tty_test_option_proc()
{
  int	tmp, tmp1, tmp2;
  char	*temp;

  if (arg_no <= 2 && strlen(arg[0]) == 1)
  /* only single character and up-to-two-argument commands at this time */
  {
    switch (tests[option_id]->id)	/* depend on which test option it is */
    {
      case PMEM:
	break;			/* does nothing(print the error message) */

      case VMEM:
	if (arg_no == 1 && *arg[0] == wait_choice.com)
	{
	  tests[option_id]->data = (caddr_t)((int)tests[option_id]->data + 1);
	  if ((int)tests[option_id]->data == wait_choice.num)
	    tests[option_id]->data = (caddr_t)0;
	  return(TRUE);
	}
	else if (arg_no == 2 && *arg[0] == reserve_choice.com)
	{
	  tests[option_id]->special = (char *)atoi(arg[1]);
	  return(TRUE);
	}
	break;

      case AUDIO:
	if (arg_no == 1 && *arg[0] == audio_choice.com)
	{
	  tests[option_id]->data = (caddr_t)((int)tests[option_id]->data + 1);
	  if ((int)tests[option_id]->data == audio_choice.num)
	    tests[option_id]->data = (caddr_t)0;
	  return(TRUE);
	}
	else if (arg_no == 2 && *arg[0] == loud_choice.com)
	{
	  tmp = atoi(arg[1]);
	  if (tmp > 255) tmp = 255;
	  else if (tmp < 0) tmp = 0;
	  tests[option_id]->special = (char *)tmp;
	  return(TRUE);
	}
	break;

       case DBRI:
	if (tests[option_id]->conf->uval.devinfo.status == 2)
	{
		if (arg_no == 1)
		{
		  if (*arg[0] == sunergy_test_choice.com)
		  {
		    tests[option_id]->data = 
			(caddr_t) ((int)tests[option_id]->data ^ 0x1);         /* TOGGLE bit 1 */
		    return(TRUE);
		  }
		}
	}
	else
	{
		if (arg_no == 1)
		{
		  if (*arg[0] == audbri_loop_type_choice.com)
		  {
			tmp = (int)tests[option_id]->data & 0x1;
			if (++tmp == audbri_loop_type_choice.num)
				tmp = 0;
			tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0x1) | tmp);
			return(TRUE);
		  }
		  if (*arg[0] == audbri_loop_choice.com)
		  {
		    tests[option_id]->data = 
			(caddr_t) ((int)tests[option_id]->data ^ 0x04);         /* TOGGLE bit 2 */
		    return(TRUE);
		  } 
		  else if (*arg[0] == audbri_loop_calib_choice.com)
		  {
		    tests[option_id]->data = 
			(caddr_t) ((int)tests[option_id]->data ^ 0x08);         /* TOGGLE bit 3 */
		    return(TRUE);
		  } 
		  else if (*arg[0] == audbri_crystal_choice.com)
		  {
		    tests[option_id]->data = 
			(caddr_t) ((int)tests[option_id]->data ^ 0x10);         /* TOGGLE bit 4 */
		    return(TRUE);
		  }
		  else if (*arg[0] == audbri_controls_choice.com)
		  {
		    tests[option_id]->data = 
			(caddr_t) ((int)tests[option_id]->data ^ 0x20);         /* TOGGLE bit 5 */
		    return(TRUE);
		  }
		  else if (*arg[0] == audbri_audio_choice.com)
		  {
		    tests[option_id]->data = 
			(caddr_t) ((int)tests[option_id]->data ^ 0x40);         /* TOGGLE bit 6 */
		    return(TRUE);
		  }
		}
		else if (arg_no == 2 && *arg[0] == audbri_ref_file_choice.com)
		{
		  sprintf(audbri_ref_file, "%s", arg[1]);
		  tests[option_id]->special = audbri_ref_file;
		  return(TRUE);
		}
	}
	break;

      case CPU_SP:
	if (arg_no == 1 && *arg[0] == cpusp_choice.com)
	{
	  tests[option_id]->data = (caddr_t)((int)tests[option_id]->data + 1);
	  if ((int)tests[option_id]->data == cpusp_choice.num)
	    tests[option_id]->data = (caddr_t)0;
	  return(TRUE);
	}
	break;

      case ENET0:
      case ENET1:
      case ENET2:
      case OMNI_NET:
      case FDDI:
      case FDDI_SBUS:
      case TRNET:
        if (arg_no == 2 && *arg[0] == target_host_choice.com)
        {
            sprintf(target_host, "%s", arg[1]);
            tests[option_id]->special = target_host;
            return(TRUE);
        }
        else if (arg_no == 2 && *arg[0] == test_type_choice.com)
        {  
            tmp = (int)s_to_b2(arg[1], test_type_choice.num);
            tests[option_id]->data = (caddr_t)(
                        ((int)tests[option_id]->data & ~0x0e)| (tmp << 1));
            return(TRUE);
        }  
        else if (arg_no == 2 && *arg[0] == timeout_choice.com)
        {
	    tmp = atoi(arg[1]);
	    if (tmp > 128) tmp = 128;
	    else if (tmp < 0) tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		    ((int)tests[option_id]->data & ~0x0ff00) | (tmp << 8));
	    return(TRUE);
	}
        else if (arg_no == 2 && *arg[0] == retries_choice.com)
        {
	    tmp = atoi(arg[1]);
	    if (tmp > 128) tmp = 128;
	    else if (tmp < 0) tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		    ((int)tests[option_id]->data & ~0x0ff0000) | (tmp << 16));
	    return(TRUE);
        }
	else if (arg_no == 1 && *arg[0] == warning_choice.com)
	{
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x01);
            return(TRUE);
        }

	break;

      case CDROM:
	if (arg_no == 1)
	{
	  if (*arg[0] == cdtype_choice.com)
	  {
	    tmp = (int)tests[option_id]->data & 7;
	    if (++tmp == cdtype_choice.num)
	      tmp = 0;
	    tests[option_id]->data =(caddr_t)(
		((int)tests[option_id]->data & ~7) | tmp);
	    return(TRUE);
	  }
	  else if (*arg[0] == datatest1_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 8);
	    return(TRUE);
	  }
	  else if (*arg[0] == datatest2_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x40);
	    return(TRUE);
	  }
	  else if (*arg[0] == audiotest_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x10);
	    return(TRUE);
	  }
	  else if (*arg[0] == readmode_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x20);
	    return(TRUE);
	  }
	}
	else if (arg_no == 2 && *arg[0] == volume_choice.com)
	{
	  tmp = atoi(arg[1]);
	  if (tmp > 255) tmp = 255;
	  else if (tmp < 0) tmp = 0;
	  tests[option_id]->special = (char *)tmp;
	  return(TRUE);
	}
	else if (arg_no == 2 && *arg[0] == datatrack_choice.com)
	{
	  tmp = atoi(arg[1]);
	  if (tmp > 100) tmp = 100;
	  else if (tmp < 0) tmp = 0;
	  tests[option_id]->data = (caddr_t)(((int)tests[option_id]->data & ~0xFF00)
					| (tmp << 8));
	  return(TRUE);
	}
	break;

      case SCSIDISK1:
      case XYDISK1:
      case XDDISK1:
      case IPIDISK1:
      case IDDISK1:
      case SFDISK1:
      case OBFDISK1:
	if (arg_no == 1)
	{
	  if (*arg[0] == raw_op_choice1.com)
	  {
	    /* toggle the bit #7 */
	    tests[option_id]->data =
		(caddr_t)((int)tests[option_id]->data ^ 0x80);
	    return(TRUE);
	  }
	  else if (*arg[0] == raw_op_choice2.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0x70)>>4;
	    if (++tmp == raw_op_choice2.num)
	      tmp = 0;
            tests[option_id]->data = (caddr_t) (
			((int)tests[option_id]->data & ~0x70) | (tmp<<4));
	    return(TRUE);
	  }
          else if (*arg[0] == raw_op_choice3.com)
          {
            tmp = (int)tests[option_id]->data & 0xf;
            if (++tmp == raw_op_choice3.num)
              tmp = 0;
            tests[option_id]->data =
              (caddr_t)(((int)tests[option_id]->data & ~0xf) | tmp);
            return(TRUE);
          }
	}
	break;

      case SCSIDISK2:
      case XYDISK2:
      case XDDISK2:
      case IPIDISK2:
      case IDDISK2:
      case SFDISK2:
      case OBFDISK2:
	if (arg_no == 1)
	{
	  if (*arg[0] == fstest_choice.com)
	  {
	    tmp = (int)tests[option_id]->data & 0xf;
	    if (++tmp == fstest_choice.num)
	      tmp = 0;
            tests[option_id]->data = (caddr_t)tmp;
	    return(TRUE);
	  }
	}
	break;

      case MAGTAPE1:
      case MAGTAPE2:
      case SCSITAPE:
	if (arg_no == 1)
	{
	  if (*arg[0] == format_choice.com)
	  {
	      if (!cart_tape) break;
	      tmp = (int)tests[option_id]->data & 3;
	      if (++tmp == format_choice.num)
	        tmp = 0;
	      tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~3) | tmp);
	      return(TRUE);
	  }
	  else if (*arg[0] == density_choice.com)
	  {
	      if (qic150 || exabyte_8200 || cart_tape) break;
	      if (tests[option_id]->conf->uval.tapeinfo.status == FLT_COMP)
	      {
	        tmp = (int)tests[option_id]->data & 7;
	        if (++tmp == density_choice.num)
	          tmp = 0;
	        tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~7) | tmp);
	      }
	      else
	      {
	        tmp = (int)tests[option_id]->data & 3;
	        if (++tmp == density_choice_nodc.num)
	          tmp = 0;
		if (halfin)
		  if (tmp == density_choice_halfin.num)
		    tmp = 0;
	        tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~3) | tmp);
	      }
	      return(TRUE);
	  }
	  else if (*arg[0] == mode_choice.com)
	  {
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x100);
	      /* toggle the bit #8 */
	      return(TRUE);
	  }
	  else if (*arg[0] == length_choice.com)
	  {
	      tmp = ((int)tests[option_id]->data & 0x18) >> 3;
	      if (++tmp == length_choice.num)
	        tmp = 0;
	      tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0x18) | (tmp << 3));
	      return(TRUE);
	  }
	  else if (*arg[0] == file_choice.com)
	  {
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x20);
	      return(TRUE);
	  }
	  else if (*arg[0] == stream_choice.com)
	  {
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x40);
	      return(TRUE);
	  }
	  else if (*arg[0] == recon_choice.com)
	  {
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x80);
	      return(TRUE);
	  }
	  else if (*arg[0] == retension_choice.com)
	  {
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x200);
	      /* toggle the bit #9 */
	      return(TRUE);
	  }
	  else if (*arg[0] == clean_choice.com)
	  {
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x400);
	      /* toggle the bit #10 */
	      return(TRUE);
	  }
	}
	else if (arg_no == 2)
	{
	  if (*arg[0] == block_choice.com)
	  {
	      tests[option_id]->special = (char *)atoi(arg[1]);
	      return(TRUE);
	  }
	  else if (*arg[0] == pass_choice.com)
	  {
	      tests[option_id]->data= (caddr_t)(
		(unsigned)tests[option_id]->data&0xffff |
		((unsigned)atoi(arg[1])<<16));
	      return(TRUE);
	  }
	}

	break;

      case TV1:
	if (arg_no == 1)
	{
	  if (*arg[0] == ntsc_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 1);
	    /* toggle the bit #0 */
	    return(TRUE);
	  }
	  else if (*arg[0] == yc_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 2);
	    /* toggle the bit #1 */
	    return(TRUE);
	  }
	  else if (*arg[0] == yuv_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 4);
	    /* toggle the bit #2 */
	    return(TRUE);
	  }
	  else if (*arg[0] == rgb_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 8);
	    /* toggle the bit #3 */
	    return(TRUE);
	  }
	}
	break;

      case IPC:
	if (arg_no == 1)
	{
	  if (*arg[0] == floppy_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 1);
	    /* toggle the bit #0 */
	    return(TRUE);
	  }
	  else if (*arg[0] == printer_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 2);
	    /* toggle the bit #1 */
	    return(TRUE);
	  }
	}
	break;

      case MCP:
      case MTI:
      case SCP:
      case SCP2:
	if (arg_no == 2)
	{
	  if (*arg[0] == from_choice.com)
	  {
            (void)strcpy(((struct loopback *)(tests[option_id]->data))->from,
				arg[1]);
	    return(TRUE);
	  }
	  else if (*arg[0] == to_choice.com)
	  {
            (void)strcpy(((struct loopback *)(tests[option_id]->data))->to,
				arg[1]);
	    return(TRUE);
	  }
	}
	break;

      case SBUS_HSI:  
	if (arg_no == 1)
        /* __choice.com = the single letter command for TTY mode(not f,d,h) */
	{
	  if (*arg[0] == sbus_clock_choice.com)
	  {
	    tmp  = ((int)tests[option_id]->data & 1);           /* clock */
            tmp1 = ((int)tests[option_id]->data & 2) >> 1 ;     /* intl lpbk */

            if (++tmp == sbus_clock_choice.num)
                tmp = 0;
 
            if ((tmp==1) && (tmp1==1))          /* force intl lpbk=0 if choosing */
                tmp1 = 0;                       /* external clock source */

	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~1) | (tmp));

	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~2) | (tmp << 1));

	    return(TRUE);
	  }
	  else if (*arg[0] == internal_loopback_choice.com)
	  {
	    tmp  = ((int)tests[option_id]->data & 2)  >> 1;      /* intl lpbk */
            tmp1 = ((int)tests[option_id]->data & 1);            /* clock */
            tmp2 = ((int)tests[option_id]->data & 0x070 ) >> 4;  /* loopback */

	    if (++tmp == internal_loopback_choice.num)
	        tmp = 0;

            if ((tmp) && ((tmp1==1) || (tmp2 >= 5)))  /* can't choose intl lpbk */
                tmp = 0;                       /* w/ external clock source or */
                                               /* w/ port to port lpbk config */

	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~2)     | (tmp << 1));

	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~1)     | (tmp1));

	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0x070) | (tmp2 << 4));

	    return(TRUE);
	  }
	  else if (*arg[0] == sbus_loopback_choice.com)
	  {
	    tmp  = ((int)tests[option_id]->data & 0x070) >> 4;	/* loopback */
	    tmp1 = ((int)tests[option_id]->data & 2    ) >> 1;	/* intnl lpbk */

	    if (++tmp == sbus_loopback_choice.num) 
		tmp = 0;
	    
	    if ((tmp >= 5))     /* if port to port, force internal lpbk=0 */
   	    {
	    	tmp1 = 0;
	    }
	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0x070) | (tmp  << 4));

	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~2)     | (tmp1 << 1));

	    return(TRUE);
	  }
	}
	break;

      case CBR:
          if (arg_no == 2 && *arg[0] == cbr_mode_choice.com)
          {
              tests[option_id]->special = (char *)s_to_b2(arg[1], cbr_mode_choice.num);
              return(TRUE);
          }
          else if (arg_no == 2 && *arg[0] == pio_size_choice.com)
          {
             tmp = atoi(arg[1]);
             if (tmp > 128) tmp = 128;
             else if (tmp < 0) tmp = 0;
             tests[option_id]->data = (caddr_t)(
                    ((int)tests[option_id]->data & ~0xff) | tmp);
             return(TRUE);
          }
          else if (arg_no == 2 && *arg[0] == dvma_size_choice.com)
          {
             tmp = atoi(arg[1]);
             if (tmp > 16) tmp = 16;
             else if (tmp < 0) tmp = 0;
             tests[option_id]->data = (caddr_t)(
                    ((int)tests[option_id]->data & ~0xff00) | (tmp << 8));
             return(TRUE);
          }    
          else if (arg_no == 2 && *arg[0] == inter_counter_choice.com)
          {
             tmp = atoi(arg[1]);
             if (tmp > 512) tmp = 512;
             else if (tmp < 0) tmp = 0;
             tests[option_id]->data = (caddr_t)(
                    ((int)tests[option_id]->data & ~0x3ff0000) | (tmp << 16));
            return(TRUE);
          }    
#ifndef SVR4
          else if (*arg[0] == inter_level_choice.com)
          {
             tmp = ((int)tests[option_id]->data & 0x1C000000)>>26;
             if (++tmp == inter_level_choice.num)
                 tmp = 0;
             tests[option_id]->data = (caddr_t) (
                 ((int)tests[option_id]->data & ~0x1C000000) | (tmp<<26));
             return(TRUE);
          }    
#endif SVR4 
          else if (*arg[0] == pattern_choice.com)
          {
             tmp = ((unsigned int)tests[option_id]->data & 0xE0000000)>>29;
             if (++tmp == pattern_choice.num)
                 tmp = 0;
             tests[option_id]->data = (caddr_t) (
                 ((int)tests[option_id]->data & ~0xE0000000) | (tmp<<29));
             return(TRUE);
          }    
        break;

      case HSI:
	if (arg_no == 1)
	{
	  if (*arg[0] == clock_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 16);
	    /* toggle the bit #4 */
	    return(TRUE);
	  }
	  else if (*arg[0] == type_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 12) >> 2;
	    if (++tmp == type_choice.num)
	      tmp = 0;
	    if (tmp == 3) tmp = ((tmp << 2) | 3);	/* force 0-1 loopback */
	    else tmp = ((tmp << 2) | ((int)tests[option_id]->data & 3));
	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~15) | tmp);
	    return(TRUE);
	  }
	  else if (*arg[0] == loopback_choice.com)
	  {
	    tmp = (int)tests[option_id]->data & 3;
	    tmp1 = ((int)tests[option_id]->data & 12) >> 2;
	    if (++tmp == loopback_choice.num)
	      tmp = 0;
	    if (tmp == 3 || tmp1 != 3)
	      tmp = (tmp | (tmp1 << 2));	/* force RS449, otherwise */
	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~15) | tmp);
	    return(TRUE);
	  }
	}
	break;

      case GP:
	if (arg_no == 1)
	{
	  if (*arg[0] == gb_choice.com)
	  {
	    /* toggle the bit #0 */
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 1);
	    return(TRUE);
	  }
	}
	break;

      case PRESTO:
        if (arg_no == 1)
        {
          if (*arg[0] == presto_ratio_choice.com)
          {
            tests[option_id]->data = 
                (caddr_t) ((int)tests[option_id]->data ^ 0x01);
		/* TOGGLE bit 0 */
            return(TRUE);
          }
        }
        break;

      case VFC:
	break;

      case CG12:
        if (arg_no == 1)
        {
          if (*arg[0] == egret_sub1_choice.com)
          {
	    /* TOGGLE bit 0 */
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x01);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub2_choice.com)
          {
	    /* TOGGLE bit 1 */ 
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x02);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub3_choice.com)	 
          {
	    /* TOGGLE bit 2 */
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x04);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub4_choice.com)	 /* TOGGLE bit 3 */
          {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x08);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub5_choice.com)     /* TOGGLE bit 4 */
          {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x10);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub6_choice.com)	 /* TOGGLE bit 5 */
          {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x20);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub7_choice.com)  	 /* TOGGLE bit 6 */
          {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x40);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub8_choice.com)	 /* TOGGLE bit 7 */
          {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x80);
            return(TRUE);
          }
          else if (*arg[0] == egret_sub9_choice.com)     /* TOGGLE bit 8 */ 
          { 
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x100);
            return(TRUE); 
          } 
          else if (*arg[0] == egret_sub10_choice.com)     /* TOGGLE bit 9 */ 
          { 
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x200);
            return(TRUE); 
          } 
          else if (*arg[0] == egret_sub11_choice.com)     /* TOGGLE bit 10 */ 
          { 
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x400);
            return(TRUE); 
          } 
          else if (*arg[0] == fb_locking_choice.com)     /* TOGGLE bit 11 */ 
          { 
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x800);
            return(TRUE); 
          } 
        }
        if (arg_no == 2 && *arg[0] == function_loop_choice.com)
        {
          tmp = atoi(arg[1]);
          tests[option_id]->data =  (caddr_t) (
		((int)tests[option_id]->data & ~0xFFFFF000) | (tmp << 12) );
          return(TRUE);
        }
        else if (arg_no == 2 && *arg[0] == board_loop_choice.com)
        {
          tmp = atoi(arg[1]);
          tests[option_id]->special = (char *)tmp;
          return(TRUE);
        }
        break;

      case GT:
        if (arg_no == 1)
        {
          if (*arg[0] == hawk_sub1_choice.com)
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x01);  /* TOGGLE bit 0 */
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub2_choice.com)
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x02);  /* TOGGLE bit 1 */
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub3_choice.com)
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x04);  /* TOGGLE bit 2 */
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub4_choice.com)      /* TOGGLE bit 3 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x08);  /* TOGGLE bit 3 */
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub5_choice.com)     /* TOGGLE bit 4 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x10);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub6_choice.com)      /* TOGGLE bit 5 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x20);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub7_choice.com)      /* TOGGLE bit 6 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x40);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub8_choice.com)      /* TOGGLE bit 7 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x80);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub9_choice.com)     /* TOGGLE bit 8 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x100);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub10_choice.com)     /* TOGGLE bit 9 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x200);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub11_choice.com)     /* TOGGLE bit 10 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x400);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub12_choice.com)     /* TOGGLE bit 11 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x800);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub13_choice.com)     /* TOGGLE bit 12 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x1000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub14_choice.com)     /* TOGGLE bit 13 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x2000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub15_choice.com)     /* TOGGLE bit 14 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x4000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub16_choice.com)     /* TOGGLE bit 15 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x8000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub17_choice.com)     /* TOGGLE bit 16 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x10000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub18_choice.com)     /* TOGGLE bit 17 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x20000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub19_choice.com)     /* TOGGLE bit 18 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x40000);  
            return(TRUE);
          }
          else if (*arg[0] == hawk_sub20_choice.com)     /* TOGGLE bit 19 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x80000);  
            return(TRUE);
          }
#ifndef SVR4
          else if (*arg[0] == hawk_sub21_choice.com)     /* TOGGLE bit 20 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x100000);  
            return(TRUE);
          }
#endif SVR4
          else if (*arg[0] == fb_locking_choice2.com)     /* TOGGLE bit 21 */
          {
            tests[option_id]->data = 
	      (caddr_t)((int)tests[option_id]->data ^ 0x200000);  
            return(TRUE);
          }
        }  
        if (arg_no == 2 && *arg[0] == function_loop_choice.com)
        {
          tmp = atoi(arg[1]);
          if (tmp > 1023)
          {
                tmp = 1023;             /* this is the max value allowed */
          }                             /* w/ the bits provided by data field */
          tests[option_id]->data = (caddr_t) (
                ((int)tests[option_id]->data & ~0xFF000000) | (tmp << 24) );
          return(TRUE);
        }
        else if (arg_no == 2 && *arg[0] == test_sequence_loop_choice.com)
        {
          tmp = atoi(arg[1]);
          tests[option_id]->special = (char *)tmp;
          return(TRUE);
        }
        break;

      case BW2: 		/* frame buffers running OpenWindows */
      case COLOR2:
      case COLOR3:
      case COLOR4:
      case COLOR5:
      case COLOR6:
      case COLOR8:
      case SBUS_BW2:
      case SBUS_COLOR6:
        if (arg_no == 1)
        {
          if (*arg[0] == fb_locking_choice.com)
          {
            tests[option_id]->data = 
                (caddr_t) ((int)tests[option_id]->data ^ 0x01);
		/* TOGGLE bit 0 */
            return(TRUE);
          }
        }
        break;

      case MP4:
        if (arg_no == 1)
        {
          if (*arg[0] == mp4_lock_unlock_choice.com)
          {
            tests[option_id]->data = 
                (caddr_t) ((int)tests[option_id]->data ^ 0x01);
		/* TOGGLE bit 0 */
            return(TRUE);
          }
          else if (*arg[0] == mp4_dataio_choice.com)
          {
            tests[option_id]->data = 
                (caddr_t) ((int)tests[option_id]->data ^ 0x02);         /* TOGGLE bit 1 */
            return(TRUE);
          }
          else if (*arg[0] == mp4_shmem_choice.com)
          {
            tests[option_id]->data = 
                (caddr_t) ((int)tests[option_id]->data ^ 0x04);         /* TOGGLE bit 2 */
            return(TRUE);
          }
          else if (*arg[0] == mp4_cache_choice.com)
          {
            tests[option_id]->data = 
                (caddr_t) ((int)tests[option_id]->data ^ 0x08);         /* TOGGLE bit 3 */
            return(TRUE);
          }
        }  
        else if (arg_no == 2 && *arg[0] == processor_choice.com)
        {
          tests[option_id]->special = (char *)s_to_b(arg[1]);
          return(TRUE);
        } 
        break;

      case ZEBRA1:
        if (arg_no == 1)
        {
          if (*arg[0] == bpp_access_choice.com)
          {
              tty_message(
                   "Only \"Writeonly\" option is supported at this time.");
/*** Not need to toggle bit #0 at this time. ***
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x01);
*****/
              return(TRUE);
          }
          else if (*arg[0] == bpp_mode_choice.com)
          {
              tmp = ((int)tests[option_id]->data & 0xC) >> 2;
              if (++tmp == bpp_mode_choice.num)
                tmp = 0;
              tests[option_id]->data = (caddr_t) (
                        ((int)tests[option_id]->data & ~0xC) | (tmp << 2) );
              return(TRUE);
          }
        }
        break;

      case ZEBRA2:
        if (arg_no == 1)
        { 
          if (*arg[0] == lpvi_access_choice.com)
	  {
              tty_message( 
                   "Only \"Writeonly\" option is supported at this time."); 

/*** No need to toggle bit #0 at this time. ***
	      tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x01);
*****/    
              return(TRUE);
          }
          else if (*arg[0] == lpvi_mode_choice.com) 
          {
              tmp = ((int)tests[option_id]->data & 0xC) >> 2; 
              if (++tmp == lpvi_mode_choice.num) 
                tmp = 0;    
              tests[option_id]->data = (caddr_t) (
                        ((int)tests[option_id]->data & ~0xC) | (tmp << 2) );  
              return(TRUE); 
          }
          else if (*arg[0] == lpvi_image_choice.com)
          {
              tmp = ((int)tests[option_id]->data & 0x30) >> 4;
              if (++tmp == lpvi_image_choice.num)
                tmp = 0;    
	      else if (tmp == 2) 
		tty_message(
		     "Please use \"u_image\" as UserDefined filename.");

              tests[option_id]->data = (caddr_t) (
                        ((int)tests[option_id]->data & ~0x30) | (tmp << 4) );
              return(TRUE); 
          }
          else if (*arg[0] == lpvi_resolution_choice.com)
          {
              tmp = ((int)tests[option_id]->data & 0xC0) >> 6;
              if (++tmp == lpvi_resolution_choice.num)
                tmp = 0;    
              tests[option_id]->data = (caddr_t) (
                        ((int)tests[option_id]->data & ~0xC0) | (tmp << 6) );
              return(TRUE); 
          }
        } 
        break;

      case SPIF:
	if (arg_no == 1)
	{
	  if (*arg[0] == internal_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0x1);
	    if (++tmp == internal_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 0x1);
	    return(TRUE);
	  }
	  else if (*arg[0] == parallel_print_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0x4) >> 2; /* SP-96 bit */
	    if (tmp) /* SP-96 enabled */
	    {
	      if (!(int)tests[option_id+1]->enable)      /* print disable */
	      {
		tty_message(
        	"Can't enable Parallel Print test option when SP-96 is selected!");
		return(TRUE);
	      }
	    }
	
	    tmp = ((int)tests[option_id]->data & 0x2) >> 1; 
	    if (++tmp == parallel_print_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0x2) | (tmp << 1) );
	    return(TRUE);
	  }
	  else if (*arg[0] == sp96_choice.com)
	  {
	    tmp  = ((int)tests[option_id]->data & 0x2) >> 1; /* Print bit */
	    tmp1 = ((int)tests[option_id]->data & 0x8) >> 3; /* DB-25 bit */
	    tmp2 = ((int)tests[option_id]->data & 0x16) >> 4; /* echo-tty bit */
	    if ( tmp || tmp1 || tmp2 ) /* Print, DB-25 or echo-tty enabled */
	    {
	      if (!(int)tests[option_id+1]->enable)      /* SP-96 disable */
	      {
		if(tmp)
		{
		  tty_message(
        	  "Can't enable SP-96 test option when Print is selected!");
		  return(TRUE);
		}
		else if(tmp1)
		{
		  tty_message(
        	  "Can't enable SP-96 test option when DB-25 is selected!");
		  return(TRUE);
		}
		else 
		{
		  tty_message(
        	  "Can't enable SP-96 test option when echo-tty is selected!");
		  return(TRUE);
		}
	      }
	    }
	
	    tmp = ((int)tests[option_id]->data & 0x4) >> 2; 
	    if (++tmp == sp96_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0x4) | (tmp << 2) );
	    return(TRUE);
	  }
	  else if (*arg[0] == db25_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0x4) >> 2; /* SP-96 bit */
	    if (tmp) /* SP-96 enabled */
	    {
	      if (!(int)tests[option_id+1]->enable)      /* DB-25 disable */
	      {
		tty_message(
        	"Can't enable DB-25 test option when SP-96 is selected!");
		return(TRUE);
	      }
	    }
	
	    tmp = ((int)tests[option_id]->data & 16) >> 4; /* echo-tty bit */
	    if (tmp) /* echo-tty enabled */
	    {
	      if (!(int)tests[option_id+1]->enable)      /* DB-25 disable */
	      {
		tty_message(
        	"Can't enable DB-25 test option when echo-tty is selected!");
		return(TRUE);
	      }
	    }
	
	    tmp = ((int)tests[option_id]->data & 0x8) >> 3; 
	    if (++tmp == db25_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0x8) | (tmp << 3) );
	    return(TRUE);
	  }
	  else if (*arg[0] == echo_tty_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0x4) >> 2; /* SP-96 bit */
	    if (tmp) /* SP-96 enabled */
	    {
	      if (!(int)tests[option_id+1]->enable)      /* echo-tty disable */
	      {
		tty_message(
        	"Can't enable echo-tty test option when SP-96 is selected!");
		return(TRUE);
	      }
	    }
	
	    tmp = ((int)tests[option_id]->data & 0x8) >> 3; /* DB-25 bit */
	    if (tmp) /* DB-25 enabled */
	    {
	      if (!(int)tests[option_id+1]->enable)      /* echo-tty disable */
	      {
		tty_message(
        	"Can't enable echo-tty test option when DB-25 is selected!");
		return(TRUE);
	      }
	    }
	
	    tmp = ((int)tests[option_id]->data & 0x10) >> 4; 
	    if (++tmp == echo_tty_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0x10) | (tmp << 4) );
	    return(TRUE);
	  }
	  else if (*arg[0] == stop_bit_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 32) >> 5; 
	    if (++tmp == stop_bit_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~32) | (tmp << 5) );
	    return(TRUE);
	  }
	  else if (*arg[0] == baud_rate_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0xf00) >> 8;
	    if (++tmp == baud_rate_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0xf00) | (tmp << 8));
	    return(TRUE);
	  }
	  else if (*arg[0] == char_size_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0xf000) >> 12;
	    if (++tmp == char_size_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0xf000) | (tmp << 12));
	    return(TRUE);
	  }
	  else if (*arg[0] == parity_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0xf0000) >> 16;
	    if (++tmp == parity_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
			((int)tests[option_id]->data & ~0xf0000) | (tmp << 16));
	    return(TRUE);
	  }
	  else if (*arg[0] == flowctl_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0xf00000) >> 20;
	    if (++tmp == flowctl_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0xf00000) | (tmp << 20));
	    return(TRUE);
	  }
	  else if (*arg[0] == serial_port_choice.com)
	  {
	    tmp = ((int)tests[option_id]->data & 0xf000000) >> 24;
	    if (++tmp == serial_port_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0xf000000) | (tmp << 24));
	    return(TRUE);
	  }
	  else if (*arg[0] == data_type_choice.com)
	  {
	    tmp = (int)((int)tests[option_id]->data & 0xf0000000) >> 28;
	    if (++tmp == data_type_choice.num)
	      tmp = 0;
	    tests[option_id]->data = (caddr_t)(
		((int)tests[option_id]->data & ~0xf0000000) | (tmp << 28));
	    return(TRUE);
	  }
	}
	break;

      case XB:
        if (arg_no == 1 && *arg[0] == xb_mode_choice.com)
        {
           tests[option_id]->data = (caddr_t)((int)tests[option_id]->data + 1);
           if ((int)tests[option_id]->data == xb_mode_choice.num)
              tests[option_id]->data = (caddr_t)0;
           if ((int)tests[option_id]->conf->uval.devinfo.status)
              tests[option_id]->data = (caddr_t)0;
           return(TRUE);
        }
        else if (arg_no == 2 && *arg[0] == xb_time_choice.com)
        {
           tmp = atoi(arg[1]);
           if (tmp > 32768) tmp = 32768;
           else if (tmp < 0) tmp = 0;
           tests[option_id]->special = (char *)tmp;
           return(TRUE);
        }
        break;

      case USER:
	if (arg_no == 2 && *arg[0] == user_choice.com)
	{
	  if (tests[option_id]->env != NULL)
	  {
	    if (strcmp(tests[option_id]->env, arg[1]) == 0) return(TRUE);
		/* nothing was changed */
	    if (tests[option_id]->env != tests[option_id]->special)
	      free(tests[option_id]->env);	/* free the old option string */
	  }
	  else if (strlen(arg[1]) == 0) return(TRUE);
	  /* no option was specified */

	  temp = malloc(strlen(arg[1])+2);
	  strcpy(temp, arg[1]);
	  tests[option_id]->env = temp;
	  return(TRUE);
	}
	break;
      case ISDN:
	if (arg_no == 1)
	{
	  if (*arg[0] == isdn_b1_mode_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 2);
	    return(TRUE);
	  }
	  else if (*arg[0] == isdn_b2_mode_choice.com)
	  {
	    tests[option_id]->data = (caddr_t)((int)tests[option_id]->data ^ 1);
	    return(TRUE);
	  }
	}
	else if (arg_no == 2 && *arg[0] == isdn_size_choice.com)
	{
	  tmp = atoi(arg[1]);
	  if (tmp > 68719476736) tmp = 68719476736;
	  else if (tmp < 0) tmp = 0;
	  tests[option_id]->special = (char *)tmp;
	  return(TRUE);
	}
	else if (arg_no == 2 && *arg[0] == isdn_count_choice.com)
	{
	  tmp = atoi(arg[1]);
	  if (tmp > 1073741824) tmp = 1073741824;
	  else if (tmp < 0) tmp = 0;
	  tests[option_id]->data = 
		(caddr_t)(((int)tests[option_id]->data & ~0xFFFFFFFC) |
							 (tmp << 2));
	  return(TRUE);
	}
	break;

    } /* end of switch */

    tty_message(com_err);
    return(FALSE);
  }

  tty_message(format_err);
  return(FALSE);
}

