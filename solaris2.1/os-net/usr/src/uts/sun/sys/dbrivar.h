/*
 * Copyright (c) 1991-92 by Sun Microsystems, Inc.
 */

#ifndef _SYS_DBRIVAR_H
#define	_SYS_DBRIVAR_H

#pragma ident	"@(#)dbrivar.h	1.23	92/08/31 SMI"

/*
 * This file describes the ATT T5900FC (DBRI) ISDN chip and declares
 * parameters and data structures used by the audio driver.
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _KERNEL

#if !defined(DBRI_NOSETPORT)
#define	DBRI_NOSETPORT		/* Make this the default for now */
#endif


/*
 * Driver constants
 */
#define	DBRI_IDNUM	(0x6175)
#define	DBRI_NAME	"dbri"
#define	DBRI_MINPSZ	(0)
#define	DBRI_MAXPSZ	(8188)
#define	DBRI_HIWAT	(57000)
#define	DBRI_LOWAT	(32000)
#define	DBRI_DEFAULT_GAIN (128)	/* gain initialization */
#define	DBRI_NUM_INTQS	(6)	/* number of interrupt queues */


/*
 * Device minor numbers, the clone device becomes either DBRI_AUDIO_RW or
 * DBRI_AUDIO_RO depending on the open flags. DBRI_AUDIOCTL has been
 * changed from 0x80 to allow more minor devices to be added without
 * kludges. This breaks compatibility with the previous audio.c.
 *
 * Note: When new channel types are added to dbri_conf.c they must also
 * be added here as a new minor device. A device special file also needs
 * to be made in the /dev directory. The minor device number in the
 * /dev/directory must be the number below << 2 as the unit number is
 * encoded in the bottom two bits.
 */
typedef	enum {
	DBRI_MINOR_NODEV = 0,

	DBRI_MINOR_AUDIO_RW = 1,
	DBRI_MINOR_AUDIO_RO = 2,
	DBRI_MINOR_AUDIOCTL = 3,

	DBRI_MINOR_TE_B1_RW = 4,
	DBRI_MINOR_TE_B1_RO = 5,
	DBRI_MINOR_TE_B2_RW = 6,
	DBRI_MINOR_TE_B2_RO = 7,
	DBRI_MINOR_TE_D = 8,
	DBRI_MINOR_TEMGT = 9,

	DBRI_MINOR_NT_B1_RW = 10,
	DBRI_MINOR_NT_B1_RO = 11,
	DBRI_MINOR_NT_B2_RW = 12,
	DBRI_MINOR_NT_B2_RO = 13,
	DBRI_MINOR_NT_D = 14,
	DBRI_MINOR_NTMGT = 15,

	DBRI_MINOR_DBRIMGT = 16,

	DBRI_MINOR_TE_B1_56_RW = 17,
	DBRI_MINOR_TE_B1_56_RO = 18,
	DBRI_MINOR_TE_B1_TR_RW = 19,
	DBRI_MINOR_TE_B1_TR_RO = 20,
	DBRI_MINOR_NT_B1_56_RW = 21,
	DBRI_MINOR_NT_B1_56_RO = 22,
	DBRI_MINOR_NT_B1_TR_RW = 23,
	DBRI_MINOR_NT_B1_TR_RO = 24,
	DBRI_MINOR_TE_B2_56_RW = 25,
	DBRI_MINOR_TE_B2_56_RO = 26,
	DBRI_MINOR_TE_B2_TR_RW = 27,
	DBRI_MINOR_TE_B2_TR_RO = 28,
	DBRI_MINOR_NT_B2_56_RW = 29,
	DBRI_MINOR_NT_B2_56_RO = 30,
	DBRI_MINOR_NT_B2_TR_RW = 31,
	DBRI_MINOR_NT_B2_TR_RO = 32,
	DBRI_MINOR_TE_H_RW = 33,
	DBRI_MINOR_TE_H_RO = 34,
	DBRI_MINOR_NT_H_RW = 35,
	DBRI_MINOR_NT_H_RO = 36,
	DBRI_MINOR_TE_D_TRACE = 37,
	DBRI_MINOR_NT_D_TRACE = 38
} dbri_minor_t;


/*
 * We now have non-8-bit quantities for major and minor numbers.  The
 * encoding for the minor numbers is as follows:
 *
 *	...UUUUXccccccc
 *
 * Where:
 *   UUUU is the unit number (0..15)
 *   X is used to make a new number for self-clone opens
 *   ccccccc is the channel number (0..127)
 *
 * for a total of 12 bits used.
 */
#define	NCHANBITS	(8)
#define	NUNITBITS	(4)
#define	NCLONEBITS	(1)

#define	CHANOFFSET	(0)
#define	UNITOFFSET	(NCHANBITS)
#define	CLONEOFFSET	(UNITOFFSET + NUNITBITS)

#define	CHANMASK	(((1 << NCHANBITS) - 1) << CHANOFFSET)
#define	CLONEMASK	(((1 << NCLONEBITS) - 1) << CLONEOFFSET)
#define	UNITMASK	(((1 << NUNITBITS) - 1) << UNITOFFSET)

#define	MAKECHAN(x)	(((x) << CHANOFFSET) & CHANMASK)
#define	MAKECLONE(x)	(((x) << CLONEOFFSET) & CLONEMASK)
#define	MAKEUNIT(x)	(((x) << UNITOFFSET) & UNITMASK)
#define	GETCHAN(x)	(((x) & CHANMASK) >> CHANOFFSET)
#define	GETCLONE(x)	(((x) & CLONEMASK) >> CLONEOFFSET)
#define	GETUNIT(x)	(((x) & UNITMASK) >> UNITOFFSET)

#define	MINORDEV(dev)	GETCHAN(getminor(dev))
#define	MINORUNIT(dev)	GETUNIT(getminor(dev))
#define	dbrimakeminor(unit, min)	\
	(minor_t)(MAKEUNIT(unit) | MAKECHAN(min))
#define	dbrimakedev(maj, unit, min)	\
	makedevice((maj), dbrimakeminor(unit, min))
#define	dbrimakeclonedev(maj, unit, min)	\
	makedevice((maj), dbrimakeminor(unit, min) | MAKECLONE(1))

/*
 * DBRI channels
 */
typedef enum {
	DBRI_NO_CHNL = -2,
	DBRI_HOST_CHNL = -1,

	/* TE channel defines */
	DBRI_TE_D_OUT = 0,
	DBRI_TE_D_IN,
	DBRI_TE_B1_OUT,
	DBRI_TE_B1_IN,
	DBRI_TE_B2_OUT,
	DBRI_TE_B2_IN,
	DBRI_TE_H_OUT,
	DBRI_TE_H_IN,
	DBRI_TE_B1_56_OUT,
	DBRI_TE_B1_56_IN,
	DBRI_TE_B2_56_OUT,
	DBRI_TE_B2_56_IN,
	DBRI_TE_B1_TR_OUT,
	DBRI_TE_B1_TR_IN,
	DBRI_TE_B2_TR_OUT,
	DBRI_TE_B2_TR_IN,

	/* NT channel defines */
	DBRI_NT_D_OUT,
	DBRI_NT_D_IN,
	DBRI_NT_B1_OUT,
	DBRI_NT_B1_IN,
	DBRI_NT_B2_OUT,
	DBRI_NT_B2_IN,
	DBRI_NT_H_OUT,
	DBRI_NT_H_IN,
	DBRI_NT_B1_56_OUT,
	DBRI_NT_B1_56_IN,
	DBRI_NT_B2_56_OUT,
	DBRI_NT_B2_56_IN,
	DBRI_NT_B1_TR_OUT,
	DBRI_NT_B1_TR_IN,
	DBRI_NT_B2_TR_OUT,
	DBRI_NT_B2_TR_IN,

	/* CHI channel defines */
	DBRI_AUDIO_OUT,		/* Clone */
	DBRI_AUDIO_IN,		/* Clone */

	/*
	 * Not user visible channels. (?)
	 * Used for data and control pipes dealing with device control.
	 */
	DBRI_AUDIOCTL,		/* actually MMCODEC control */
	DBRI_TEMGT,		/* generic ISDN control on TE */
	DBRI_NTMGT,		/* generic ISDN control on NT */
	DBRI_DBRIMGT,		/* DBRI specific control */

	DBRI_TE_D_TRACE,	/* TE D-channel trace stream */
	DBRI_NT_D_TRACE,	/* NT D-channel trace stream */

	DBRI_LAST_CHNL
	/* DO NOT PUT ANY ENTRIES AFTER THIS LAST DUMMY ENTRY */
} dbri_chnl_t;

#define	DBRI_NSTREAM 	(DBRI_LAST_CHNL)	/* # of channels available */


/*
 * Data mode to be used by the pipe.  Note that this does not apply to
 * fixed pipes.
 */
typedef	enum {
	DBRI_MODE_UNKNOWN = -1,			/* mode predefined by def */
	DBRI_MODE_XPRNT = DBRI_SDP_TRANSPARENT,	/* Transparent mode */
	DBRI_MODE_HDLC = DBRI_SDP_HDLC,		/* HDLC mode */
	DBRI_MODE_HDLC_D = DBRI_SDP_TE_DCHNL,	/* HDLC-D mode */
	DBRI_MODE_SER = DBRI_SDP_SERIAL,	/* Serial to serial */
	DBRI_MODE_FIXED = DBRI_SDP_FIXED	/* Fixed mode */
} dbri_mode_t;


typedef struct dbri_conn_req {
	dbri_chnl_t txchan;	/* transmit channel type */
	dbri_chnl_t rxchan;	/* receive channel type */
	dbri_mode_t mode;	/* SDP command mode */
} dbri_conn_req_t;


/*
 */
typedef struct dbri_port_tab {
	isdn_port_t port;	/* isdn port */
	dbri_chnl_t txchan;	/* dbri transmit port */
	dbri_chnl_t rxchan;	/* dbri receive port */
} dbri_port_tab_t;


/*
 */
typedef struct dbri_chantab dbri_chantab_t;
struct dbri_chantab {
	dbri_chnl_t chan;	/* dbri channel */
	isdn_port_t port;	/* port associated w/chan */

	uint_t bpipe;		/* base pipe of channel */
	uint_t cycle;		/* bit offset of time slot */
	uint_t length;		/* bit length of time slot */
	int dir;		/* direction of this channel */
	dbri_mode_t mode;	/* pipe mode - default HDLC */

	int samplerate;		/* sample frames per second */
	int channels;		/* channels per sample frame */

	dbri_chnl_t input_ch;	/* input data stream */
	dbri_chnl_t output_ch;	/* output data stream */
	dbri_chnl_t control_ch;	/* control data stream */

	aud_streamtype_t audtype; /* audio type of stream */
	dbri_minor_t minordev;	/* dev minor #...well almost */
	isdn_interface_t isdntype; /* ISDN type of stream */
	int numbufs;		/* Number of descriptors */
	int buffer_size;	/* Default I/O buffer size */
	int redundant;		/* 0 or pointer to base channel */

	char *name;		/* Name string for printfs */
	char *devname;		/* Name string for making device nodes */
	char *config;		/* Configuration name string */
};


/*
 * Limit to ensure we can insert a JMP back to the head of list.  Note
 * that the JMP cmd is two words long.
 */
#define	DBRI_MAX_CMDS		(512)	/* max cmds in Q */
#define	DBRI_MAX_CMDSIZE	(3)	/* max # of words in a cmd */
#define	DBRI_END_CMDLIST	(DBRI_MAX_CMDS - DBRI_MAX_CMDSIZE - 2 - 1)


/*
 * DBRI internal command queue structure
 *
 * XXX - should be in dbrireg.h
 */
typedef struct dbri_cmdq {
	uint_t cmdhp;		/* next command to add to list */
	uint_t cmd[DBRI_MAX_CMDS]; /* space for command list */
} dbri_cmdq_t;

/*
 * Nice fluffy macro to sync a command queue in the given direction
 * (DDI_DMA_SYNC_FOR{DEV,CPU}). LEN is in words.
 */
#define	DBRI_SYNC_CMDQ(UNITP, LEN, DIR) \
	ddi_dma_sync((UNITP)->dma_handle, \
	    (off_t)(UNITP)->cmdqp - (off_t)(UNITP)->iopbkbase + \
	    (off_t)((UNITP)->cmdqp->cmdhp * sizeof (uint_t)), \
	    (LEN) * sizeof (uint_t), (DIR))


typedef struct {
	uint_t berr;		/* detectible bit errors */
	uint_t ferr;		/* frame sync errors */
} primitives_t;


/*
 * Status for TE, NT, and CHI interfaces
 */
typedef struct serial_status {
	/*
	 * TE Interface
	 */
	uint_t te_cmd;
	struct dbri_code_sbri te_sbri; /* SBRI interrupt TE status */
	primitives_t te_primitives; /* primitives for TE */

	/*
	 * NT Interface
	 */
	uint_t nt_cmd;
	struct dbri_code_sbri nt_sbri; /* SBRI interrupt NT status */
	primitives_t nt_primitives; /* primitives for NT */

	/*
	 * CHI Interface
	 */
	uint_t chi_cmd;		/* CHI command */
	uint_t chi_cdeccmd;	/* CDEC command */
	uint_t chi_cdm;		/* CDM command */
	uint_t chi_dd_val;	/* CHI dummy data value */
	uint_t chi_flags;	/* state info */
	uint_t chi_state;	/* current CHI state */
	uint_t chi_nofs;	/* # of CHIL nofs interrupts */
	boolean_t pal_present;	/* B_TRUE if a PAL is present */
	int mmcodec_ts_start;	/* cycle of the CODEC */

	/* HDLC status (XXX - this is per-stream information, right ?) */
	int ibeg;		/* # times IBEG interrupt */
	int iend;		/* # times IEND interrupt */

	int cmdi;		/* cmdi interrupt count */
} serial_status_t;


/*
 * Possible CHI state flags
 */
#define	CHI_FLAG_CODEC_RPTD	0x01
#define	CHI_FLAG_HAVE_PAL	0x02
#define	CHI_FLAG_WAIT_FOR_INIT	0x04
#define	CHI_FLAG_SER_STS	0x08


/*
 * Possible CHI Bus states
 */
#define	CHI_NO_STATE		0
#define	CHI_NO_DEVICES		1
#define	CHI_IN_DATA_MODE	2
#define	CHI_IN_CTRL_MODE	3
#define	CHI_WAIT_DCB_LOW	4
#define	CHI_WAIT_DCB_HIGH	5
#define	CHI_GOING_TO_DATA_MODE	6
#define	CHI_CODEC_CALIBRATION	7
#define	CHI_GOING_TO_CTRL_MODE	8
#define	CHI_POWERED_DOWN	9


/*
 * Frame lengths
 */
#define	CHI_DATA_MODE_LEN	128
#define	CHI_CTRL_MODE_LEN	256


typedef enum {
	DBRI_NO_TAG, DBRI_MM1_CTRL1W, DBRI_MM1_CTRL2W,
	DBRI_MM1_CTRL1R, DBRI_MM1_CTRL2R,
	DBRI_MM1_CTRL3R, DBRI_MM1_CTRL4R,
	DBRI_MM1_DATA, DBRI_MM2_CTRL1W,
	DBRI_MM2_CTRL2W, DBRI_MM2_CTRL1R,
	DBRI_MM2_CTRL2R, DBRI_MM2_CTRL3R,
	DBRI_MM2_CTRL4R, DBRI_MM2_DATA,
	DBRI_S_CHNL, DBRI_Q_CHNL, DBRI_NT_TE,
	DBRI_NT_CHI, DBRI_TE_NT, DBRI_TE_CHI,
	DBRI_CHI_NT, DBRI_CHI_TE
} short_pipe_id_t;


/*
 * Status for 16 long pipes and 16 short pipes
 */
typedef struct pipe_tab {
	aud_stream_t *as;	/* stream associated w/ port */
	short_pipe_id_t	pid;	/* pipe id number */
	uint_t sdp;		/* setup data pipe command bits */
	uint_t ssp;		/* set short pipe command bits */
	union dbri_dtscmd dts;	/* define time slot command bits */
	union dbri_dtstsd in_tsd; /* input time slot descriptor */
	union dbri_dtstsd out_tsd; /* output time slot descriptor */
	boolean_t monflag;	/* monitor flag indicator */
	dbri_chnl_t txchan;	/* transmit channel type */
	dbri_chnl_t rxchan;	/* receive channel type */
#if 0 /* XXX5 */
	int undreolcount;	/* XXX5 - per-pipe count of undr after eol */
#endif
} pipe_tab_t;


typedef struct isdn_var {
	enum isdn_param_maint maint; /* Maintenance mode */
	enum isdn_param_asmb asmb; /* Activation State Machine type */
	uint_t norestart;	/* XXX - Enable for restart hack */
	uint_t power;		/* ISDN_PARAM_POWER_OFF or ..ON */
	uint_t enable;		/* if (enable && power) enable interface */
	int t101;		/* NT ASM */
	int t102;		/* NT ASM */
	int t103;		/* TE ASM */
	int t104;		/* TE ASM */
} isdn_var_t;


/*
 * Reserved pipes
 */
#define	DBRI_PIPE_TE_D_IN	0
#define	DBRI_PIPE_TE_D_OUT	1
#define	DBRI_PIPE_NT_D_OUT	2
#define	DBRI_PIPE_NT_D_IN	3
#define	DBRI_PIPE_LONGFREE	4	/* initial start of free list */
#define	DBRI_PIPE_CHI		16	/* base pipe for CHI */
/*
 * These next few dedicated short pipes are needed as they contain s/w
 * status.  They should never be used for any other purpose.  If any
 * additional short pipes are needed for status insert them before the
 * define for the freelist and modify the start of the freelist.
 */
#define	DBRI_PIPE_DM_T_5_8	17	/* Data Mode tx TS's 5-8 */
#define	DBRI_PIPE_DM_R_5_6	18	/* Data Mode rx TS's 5-6 */
#define	DBRI_PIPE_DM_R_7_8	19	/* Data Mode rx TS's 7-8 */
#define	DBRI_PIPE_CM_T_1_4	20	/* Cntrl Mode tx TS's 1-4 */
#define	DBRI_PIPE_CM_R_1_2	21	/* Cntrl Mode rx TS's 1-2 */
#define	DBRI_PIPE_CM_R_3_4	22	/* Cntrl Mode rx TS's 3-4 */
#define	DBRI_PIPE_SB_PAL_T	23	/* SBox ID PAL transmit */
#define	DBRI_PIPE_SB_PAL_R	24	/* SBox ID PAL receive */
#define	DBRI_PIPE_CM_R_7	25	/* To read MMCODEC Manu info */
#define	DBRI_PIPE_DUMMYDATA	26	/* To transmit dummy data */
#define	DBRI_PIPE_SHORTFREE	27	/* initial start of free list */
#define	DBRI_MAX_PIPES		32	/* total number of pipes */
					/* also used for invalid pipe */
#define	DBRI_BAD_PIPE	DBRI_MAX_PIPES	/* total number of pipes */

/*
 * DBRI pipe types
 */
#define	DBRI_LONGPIPE	0	/* Long pipe type */
#define	DBRI_SHORTPIPE	1	/* Short pipe type */

#define	ISPIPEINUSE(a)	((a)->dts.r.id == DBRI_DTS_ID)
#define	ISHWCONNECTED(as) (ISDATASTREAM(as) && \
	(AsToDs(as)->pipe != DBRI_BAD_PIPE))
#define	ISTEDCHANNEL(as) ((AsToDs(as)->pipe == DBRI_PIPE_TE_D_IN) || \
	(AsToDs(as)->pipe == DBRI_PIPE_TE_D_OUT))
#define	ISNTDCHANNEL(as) ((AsToDs(as)->pipe == DBRI_PIPE_NT_D_IN) || \
	(AsToDs(as)->pipe == DBRI_PIPE_NT_D_OUT))
#define	ISXMITDIRECTION(as) (((dbri_unit_t *)	\
	(as)->distate->ddstate)->ptab[AsToDs(as)->pipe].sdp & DBRI_SDP_D)
#define	ISAUDIOCONNECTION(ch) (((ch) == DBRI_AUDIO_OUT) || \
	((ch) == DBRI_AUDIO_IN))

#define	DBRI_NO_IO	0x0	/* Not input or output */
#define	DBRI_IN		0x1	/* input direction */
#define	DBRI_OUT	0x2	/* output direction */
#define	DBRI_GOODCONN	1	/* good connection return val */
#define	DBRI_BADCONN	2	/* bad connection return value */


/*
 * Dbri message descriptor
 */
typedef struct dbri_cmd_md dbri_md_t;
struct dbri_cmd_md {
	union dbri_md _md;
};


/*
 * Each message descriptor MUST start on a 16-byte aligned address for
 * DBRI V5 silicon.  This is a hardware requirement!
 */
#define	DBRI_MD_ALIGN	(16)


/*
 * Nice fluffy macro to sync a message descriptor in the given direction
 * (DDI_DMA_SYNC_FOR{DEV,CPU}).
 */
#define	DBRI_SYNC_MD(UNITP, MDP, DIR) \
	ddi_dma_sync((UNITP)->dma_handle, \
	    (off_t)(MDP) - (off_t)(UNITP)->iopbkbase, \
	    sizeof (dbri_md_t), (DIR))

/*
 * Command list status and info within a specific stream
 */
typedef struct dbri_cmd dbri_cmd_t;
struct dbri_cmd {
	/* DI Audio */
	aud_cmd_t cmd;		/* generic driver's generic command */

	/* DD Audio */
	dbri_cmd_t *nextio;	/* next IO command */
	dbri_md_t *md;		/* pointer to message descriptor */

	/* OS Dependent */
	ddi_dma_handle_t buf_dma_handle;
	ddi_dma_cookie_t buf_dma_cookie;
};

#define	txmd	md->_md.tx
#define	rxmd	md->_md.rx
#define	words	md->_md._words

/*
 * Nice fluffy macro to sync a message descriptor in the given direction
 * (DDI_DMA_SYNC_FOR{DEV,CPU}).
 */
#define	DBRI_SYNC_BUF(DCP, SIZE, DIR) \
	ddi_dma_sync((DCP)->buf_dma_handle, 0, (SIZE), (DIR))


typedef struct dbri_stat {
	isdn_port_t port;
	ulong_t dma_underflow;
	ulong_t dma_overflow;
	ulong_t abort_error;
	ulong_t crc_error;
	ulong_t badbyte_error;
	ulong_t crc_error_soft;
	ulong_t recv_eol;
	ulong_t recv_error_octets;
} dbri_stat_t;

/*
 * Stream specific status info within a particular controller
 */
typedef struct dbri_stream dbri_stream_t;
struct dbri_stream {
	/*
	 * Device-Independent portion... this MUST be first!
	 */
	aud_stream_t as;

	/*
	 * Device's command list
	 */
	dbri_cmd_t *cmdptr;	/* cmd chain list head */
	dbri_cmd_t *cmdlast;	/* last IO command in list */

	/*
	 * Per-stream device-dependent information
	 */
	uint_t pipe;		/* index into hardware pipe table */
	dbri_chnl_t channel;	/* channel table index for this stream */
	boolean_t reol;		/* indicates receive EOL condition */
	boolean_t audio_uflow;	/* audio over/under-flow */
	boolean_t last_flow_error; /* XXX - DBRI bug #3034 */
	isdn_info_t i_info;	/* ISDN state and error information */
	isdn_var_t i_var;	/* driver's ISDN private variables */
	uint_t samples;		/* number samples converted */
	dbri_stat_t d_stats;	/* DBRI statistics */
	char config[MAX_AUDIO_DEV_LEN];
};

#define	AsToDs(as) ((dbri_stream_t *)(as))
#define	DsToAs(ds) (&(ds)->as)


typedef struct dbri_intr {
	dbri_intq_t *intq_bp;	/* interrupt queue base ptr */
	dbri_intq_t *curqp;	/* interrupt qptr to current qstruct */
	int off;		/* offset into qstruct */

	/* OS Dependent */
	ddi_dma_cookie_t dma_cookie;
} dbri_intr_t;


/*
 * Nice fluffy macro to DMA synchronize the current interrupt queue for
 * the given DBRI unit (it only makes sense to sync for the CPU, not the
 * device, so the direction is not an argument).  This macro only syncs
 * the current word in the interrupt queue.  It MUST be called before
 * each interrupt queue entry is read!
 */
#define	DBRI_SYNC_CURINTQ(UNITP) \
	ddi_dma_sync((UNITP)->dma_handle, \
	    (off_t)(UNITP)->intq.curqp - (off_t)(UNITP)->iopbkbase + \
	    (off_t)((UNITP)->intq.off * sizeof (uint_t)), \
	    sizeof (uint_t), DDI_DMA_SYNC_FORCPU)


/*
 * Controller specific status and info on a per controller basis
 */
typedef struct dbri_unit dbri_unit_t;
struct dbri_unit {
	aud_state_t distate;	/* HW Independant chip State */

	/*
	 * Physical unit information
	 */
	char version;		/* Version letter of chip (SUNW,DBRI%c) */
	dbri_reg_t *regsp;	/* addr of device registers */
	dbri_intr_t intq;	/* base of entire intq struct */
	dbri_cmdq_t *cmdqp;	/* DBRI chip command qptr */

	/*
	 * Software state
	 */
	pipe_tab_t ptab[DBRI_NPIPES]; /* pipe status table */
	serial_status_t ser_sts; /* serial status table */
	dbri_stream_t ioc[DBRI_NSTREAM]; /* Per stream info */

	/*
	 * Memory usage information
	 */
	caddr_t iopbkbase;	/* base of allocated iopb space for kernel */
	ulong_t iopbiobase;	/* base of allocated iopb space for io */
	uint_t iopbsize;		/* size of allocated iopb space */
	ddi_dma_handle_t dma_handle; /* DMA mapping for IOPB space */

	caddr_t cmdbase;	/* base of allocated kernel memory */
	size_t cmdsize;		/* size of allocated kernel memory */

	/*
	 * Driver state
	 */
	boolean_t openinhibit;	/* FALSE if opens on device allowed */
	boolean_t initialized;	/* TRUE if chip initialized */
	boolean_t init_cmdq;	/* TRUE if cmdq already init */
	int keep_alive_running;	/* Sanity reference count if NT|TE used */

	/*
	 * Timeout state (id's returned by timeout)
	 */
	int tetimer_id;		/* dbri_te_timer() */
	int nttimer_id;		/* dbri_nt_timer() */
	int keepalive_id;	/* dbri_keepalive() */
	int mmcvolume_id;	/* mmcodec_volume_timer() */
	int mmcwatchdog_id;	/* mmcodec_watchdog() */
	int mmcdataok_id;	/* mmcodec_data_mode_ok() */
	int mmcstartup_id;	/* mmcodec_startup_audio() */

	/*
	 * SunDDI interface
	 */
	kmutex_t lock;		/* per-unit lock */
	int instance;
	dev_info_t *dip;
	ddi_iblock_cookie_t icookie;
	kcondvar_t audiocon_cv;
	kcondvar_t drain_cv;

};

#define	DBRI_IOPBIOADDR(unitp, a) \
	(void *)((unitp)->iopbiobase + \
	    ((ulong_t)(a) - (ulong_t)(unitp)->iopbkbase))

#define	DBRI_IOPBKADDR(unitp, a) \
	(void *)((unitp)->iopbkbase + \
	    ((ulong_t)(a) - (ulong_t)(unitp)->iopbiobase))

#define	LOCK_UNIT(unitp)	mutex_enter(&(unitp)->lock)
#define	UNLOCK_UNIT(unitp)	mutex_exit(&(unitp)->lock)
#define	ASSERT_UNITLOCKED(unitp) \
	ASSERT(MUTEX_HELD(&(unitp)->lock))


/*
 * Macro to convert milliseconds into clock ticks for use by timeout.
 * There is guaranteed to be at least one tick.
 */
#define	TICKS(MS) (((MS)/Dbri_mshz > 0) ? ((MS)/Dbri_mshz) : 1)

/*
 * Parameters passed back in the AUDIO_GETDEV ioctl
 */
#define	DBRI_DEV_NAME 		"SUNW,dbri"
#define	DBRI_DEV_SPKRBOX	"speakerbox"
#define	DBRI_DEV_ONBRD1		"onboard1"
#define	DBRI_DEV_ISDN_B		"isdn_b"

/*
 * DBRI driver global variables
 */
extern ddi_dma_lim_t dbri_dma_limits;
extern struct as kas;

extern dbri_port_tab_t Dbri_porttab[];
extern dbri_chantab_t Dbri_chantab[];
extern int Dbri_nstreams;
extern int Default_T101_timer;
extern int Default_T102_timer;
extern int Default_T103_timer;
extern int Default_T104_timer;
extern enum isdn_param_asmb Default_asmb;
extern int Default_power;
extern int Keepalive_timer;
extern int Dbri_panic;
extern clock_t Dbri_mshz;
extern void *Dbri_state;	/* SunDDI soft state pointer */
extern int Dbri_keepcnt;


/*
 * DBRI-specific function prototypes
 */
#ifdef __STDC__
extern int dbri_open(queue_t *, dev_t *, int, int, cred_t *);
extern void dbri_start(aud_stream_t *);
extern void dbri_stop(aud_stream_t *);
extern void dbri_te_ph_activate_req(aud_stream_t *);
extern void dbri_nt_ph_activate_req(aud_stream_t *);
extern void dbri_nt_mph_deactivate_req(aud_stream_t *);
extern void dbri_primitive_mph_ai(aud_stream_t *);
extern void dbri_primitive_mph_di(aud_stream_t *);
extern void dbri_primitive_mph_ei1(aud_stream_t *);
extern void dbri_primitive_mph_ei2(aud_stream_t *);
extern void dbri_primitive_mph_ii_c(aud_stream_t *);
extern void dbri_primitive_mph_ii_d(aud_stream_t *);
extern void dbri_primitive_ph_ai(aud_stream_t *);
extern void dbri_primitive_ph_di(aud_stream_t *);
extern void dbri_hold_f3(dbri_unit_t *);
extern void dbri_hold_g1(dbri_unit_t *);
extern aud_return_t dbri_isdn_set_param(aud_stream_t *, isdn_param_t *,
    queue_t *, mblk_t *, long state);
extern aud_return_t dbri_isdn_get_param(aud_stream_t *, isdn_param_t *,
    queue_t *, mblk_t *, long state);
extern void dbri_te_unplug(dbri_unit_t *);
extern void dbri_nt_timer(caddr_t);
extern void dbri_panic(dbri_unit_t *, const char *);
extern void dbri_command(dbri_unit_t *, dbri_chip_cmd_t);
extern int dbri_con_stream(aud_stream_t *, isdn_conn_req_t *, int *);
extern int dbri_xcon_stream(aud_stream_t *, isdn_conn_req_t *);
extern void dbri_initchip(dbri_unit_t *);
extern int dbri_chnl_activated(aud_stream_t *, dbri_chnl_t, dbri_chnl_t);
extern void dbri_fxdt_intr(dbri_unit_t *, dbri_intrq_ent_t);
extern void dbri_chil_intr(dbri_unit_t *, dbri_intrq_ent_t);
extern int dbri_setup_dts(aud_stream_t *, uint_t, dbri_chnl_t);
extern void mmcodec_reset(dbri_unit_t *);
extern int audio_con_stream(dbri_unit_t *, aud_stream_t *, int *);
extern void audio_xcon_stream(dbri_unit_t *, aud_stream_t *);
extern uint_t dbri_play_gain(dbri_unit_t *, uint_t, uchar_t);
extern uchar_t dbri_output_muted(dbri_unit_t *, uchar_t);
extern uint_t dbri_outport(dbri_unit_t *, uint_t);
extern uint_t dbri_inport(dbri_unit_t *, uint_t);
extern uint_t dbri_record_gain(dbri_unit_t *, uint_t, uchar_t);
extern uint_t dbri_monitor_gain(dbri_unit_t *, uint_t);
extern int mmcodec_check_audio_config(dbri_unit_t *, uint_t, uint_t, uint_t,
    uint_t);
extern void mmcodec_set_audio_config(dbri_unit_t *, aud_stream_t *, uint_t,
    uint_t, uint_t, uint_t);
extern uint_t get_aud_pipe_cycle(aud_stream_t *, uint_t, dbri_chnl_t);
extern uint_t get_aud_pipe_length(aud_stream_t *, uint_t, dbri_chnl_t);
extern int mmcodec_getdev(dbri_unit_t *);
extern void mmcodec_startup_audio(dbri_unit_t *);
extern uint_t dbri_intr(caddr_t arg);
extern void dbri_bri_down(dbri_unit_t *, isdn_interface_t);
extern void dbri_bri_up(dbri_unit_t *, isdn_interface_t);
extern void dbri_enable_te(dbri_unit_t *);
extern void dbri_disable_te(dbri_unit_t *);
extern void dbri_enable_nt(dbri_unit_t *);
extern void dbri_disable_nt(dbri_unit_t *);
extern int dbri_power(dbri_stream_t *, uint_t);
extern int dbri_bri_func(dbri_unit_t *, isdn_interface_t, int (*)(), void *);
extern void dbri_error_msg(aud_stream_t *, uchar_t);
extern void dbri_dump_state(dbri_unit_t *);
extern void dbri_config_queue(aud_stream_t *);
#else
extern int dbri_open();
extern void dbri_start();
extern void dbri_stop();
extern void dbri_te_ph_activate_req();
extern void dbri_nt_ph_activate_req();
extern void dbri_nt_mph_deactivate_req();
extern void dbri_primitive_mph_ai();
extern void dbri_primitive_mph_di();
extern void dbri_primitive_mph_ei1();
extern void dbri_primitive_mph_ei2();
extern void dbri_primitive_mph_ii_c();
extern void dbri_primitive_mph_ii_d();
extern void dbri_primitive_ph_ai();
extern void dbri_primitive_ph_di();
extern void dbri_hold_f3();
extern void dbri_hold_g1();
extern void dbri_te_unplug();
extern void dbri_nt_timer();
extern void dbri_panic();
extern void dbri_command();
extern int dbri_con_stream();
extern int dbri_xcon_stream();
extern void dbri_initchip();
extern int dbri_chnl_activated();
extern void dbri_fxdt_intr();
extern void dbri_chil_intr();
extern int dbri_setup_dts();
extern void mmcodec_reset();
extern int audio_con_stream();
extern void audio_xcon_stream();
extern uint_t dbri_play_gain();
extern uchar_t dbri_output_muted();
extern uint_t dbri_outport();
extern uint_t dbri_inport();
extern uint_t dbri_record_gain();
extern uint_t dbri_monitor_gain();
extern int mmcodec_check_audio_config();
extern void mmcodec_set_audio_config();
extern uint_t get_aud_pipe_cycle();
extern uint_t get_aud_pipe_length();
extern int mmcodec_getdev();
extern void mmcodec_startup_audio();
extern uint_t dbri_intr();
extern void dbri_bri_down();
extern void dbri_bri_up();
extern void dbri_enable_te();
extern void dbri_disable_te();
extern void dbri_enable_nt();
extern void dbri_disable_nt();
extern int dbri_power();
extern int dbri_bri_func();
extern void dbri_error_msg();
extern void dbri_dump_state();
extern void dbri_config_queue();
#endif /* __STDC__ */

#if 0 /* XXX5 - Debugging aids */
#ifdef __STDC__
extern void dbri_pipe_dump(dbri_unit_t *, int, int, int);
#else
extern void dbri_pipe_dump();
#endif
#endif /* XXX5 - Debugging aids */


#endif /* _KERNEL */

#ifdef __cplusplus
}
#endif

#endif /* _SYS_DBRIVAR_H */
