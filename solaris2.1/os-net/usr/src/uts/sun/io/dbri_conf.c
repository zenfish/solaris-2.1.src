/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)dbri_conf.c	1.14	92/08/31 SMI"

/*
 * Sun DBRI Dual Basic Rate Controller configuration file
 */

#include <sys/types.h>
#include <sys/machtypes.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>

#include <sys/audioio.h>
#include <sys/audiovar.h>
#include <sys/isdnio.h>
#include <sys/dbriio.h>
#include <sys/dbrireg.h>
#include <sys/dbrivar.h>
#include <sys/audiodebug.h>


/*
 * DBRI ISDN global variables that are patchable by the end-user through
 * kadb.
 */

/*
 * NT T101 timer in milliseconds (range: 5-30 seconds)
 */
int Default_T101_timer = 6000;

/*
 * NT T102 timer in milliseconds (range: 25-100 milliseconds)
 */
int Default_T102_timer = 33;

/*
 * TE T103 timer in milliseconds (range: 5-30 seconds)
 */
int Default_T103_timer = 6000;

/*
 * TE T104 timer in milliseconds (range: 0,500-1000 milliseconds)
 */
int Default_T104_timer = 600;

/*
 * DBRI keep-alive timer in milliseconds
 */
int Keepalive_timer = 4000;

/*
 * Dbri_panic - If TRUE, a fatal error causes a system panic, otherwise
 * the unit causing the error is disabled and the system will continue
 * without it.
 *
 * Dbri_fcscheck - If TRUE, received HDLC packets have their FCS re-checked
 * in software to be doubly sure of no packets problems between the BRI
 * wire and the CPU.
 */
int Dbri_panic = B_FALSE;
#if defined(DBRI_SWFCS)
int Dbri_fcscheck = B_TRUE;
#endif

enum isdn_param_asmb Default_asmb = ISDN_PARAM_TE_ASMB_CTS2;
int Default_power = B_TRUE;


/*
 * Dbri_porttab - This table is indexed by port number.  The first field
 * in each entry, the "port", must match the array index of the entry.
 */
dbri_port_tab_t Dbri_porttab[] = {
	/* ISDN port,		DBRI transmit chan,	DBRI receive chan */

	{ISDN_PORT_NONE,	DBRI_NO_CHNL,		DBRI_NO_CHNL},
	{ISDN_NONSTD,		DBRI_NO_CHNL,		DBRI_NO_CHNL},
	{ISDN_HOST,		DBRI_HOST_CHNL,		DBRI_HOST_CHNL},

	/* Management Ports */

	{ISDN_CTLR_MGT,		DBRI_DBRIMGT,		DBRI_DBRIMGT},
	{ISDN_TE_MGT,		DBRI_TEMGT,		DBRI_TEMGT},
	{ISDN_NT_MGT,		DBRI_NTMGT,		DBRI_NTMGT},

	/* No support for PRI */
	{ISDN_PRI_MGT,		DBRI_NO_CHNL,		DBRI_NO_CHNL},


	/* NT channel defines */
	{ISDN_NT_D,		DBRI_NT_D_OUT,		DBRI_NT_D_IN},
	{ISDN_NT_D_TRACE,	DBRI_NT_D_TRACE,	DBRI_NT_D_TRACE},
	{ISDN_NT_B1,		DBRI_NT_B1_OUT,		DBRI_NT_B1_IN},
	{ISDN_NT_B2,		DBRI_NT_B2_OUT,		DBRI_NT_B2_IN},
	{ISDN_NT_H,		DBRI_NT_H_OUT,		DBRI_NT_H_IN},
	{ISDN_NT_S,		DBRI_NO_CHNL,		DBRI_NO_CHNL},
	{ISDN_NT_Q,		DBRI_NO_CHNL,		DBRI_NO_CHNL},
	{ISDN_NT_B1_56,		DBRI_NT_B1_56_OUT,	DBRI_NT_B1_56_IN},
	{ISDN_NT_B2_56,		DBRI_NT_B2_56_OUT,	DBRI_NT_B2_56_IN},
	{ISDN_NT_B1_TR,		DBRI_NT_B1_TR_OUT,	DBRI_NT_B1_TR_IN},
	{ISDN_NT_B2_TR,		DBRI_NT_B2_TR_OUT,	DBRI_NT_B2_TR_IN},

	/* TE channel defines */
	{ISDN_TE_D,		DBRI_TE_D_OUT,		DBRI_TE_D_IN},
	{ISDN_TE_D_TRACE,	DBRI_TE_D_TRACE,	DBRI_TE_D_TRACE},
	{ISDN_TE_B1,		DBRI_TE_B1_OUT,		DBRI_TE_B1_IN},
	{ISDN_TE_B2,		DBRI_TE_B2_OUT,		DBRI_TE_B2_IN},
	{ISDN_TE_H,		DBRI_TE_H_OUT,		DBRI_TE_H_IN},
	{ISDN_TE_S,		DBRI_NO_CHNL,		DBRI_NO_CHNL},
	{ISDN_TE_Q,		DBRI_NO_CHNL,		DBRI_NO_CHNL},
	{ISDN_TE_B1_56,		DBRI_TE_B1_56_OUT,	DBRI_TE_B1_56_IN},
	{ISDN_TE_B2_56,		DBRI_TE_B2_56_OUT,	DBRI_TE_B2_56_IN},
	{ISDN_TE_B1_TR,		DBRI_TE_B1_TR_OUT,	DBRI_TE_B1_TR_IN},
	{ISDN_TE_B2_TR,		DBRI_TE_B2_TR_OUT,	DBRI_TE_B2_TR_IN},

	/* Codec defines */
	{ISDN_CHI,		DBRI_AUDIO_OUT,		DBRI_AUDIO_IN},

	/*
	 * NB: As items are added to isdn_port_t in isdnio.h they also
	 * need to be added here
	 */
	{ISDN_LAST_PORT,	DBRI_NO_CHNL,		DBRI_NO_CHNL}
};


/*
 * Dbri_chantab - This table is indexed by channel number.  The first field
 * in each entry, the "channel", must match the array index of the entry.
 *
 * The device name is formatted as "channel,interface" and is used to
 * make the device nodes in /dev.
 */
dbri_chantab_t Dbri_chantab[] = {
	/*
	 * DBRI chan,	ISDN port,	base pipe,		cycle, len,
	 *		direction,	mode,			samples, chans
	 *		input as,	output as,		control as,
	 *		audtype,	minor device,		isdn type,
	 *		numbufs,	buffer_size,		redundant,
	 *		name,		device name,		config
	 */
	/* TE channel defines */
	{DBRI_TE_D_OUT,	ISDN_TE_D,	DBRI_PIPE_TE_D_OUT,	17, 2,
			DBRI_OUT,	DBRI_MODE_HDLC_D,	2000, 1,
			DBRI_TE_D_IN,	DBRI_TE_D_OUT,		DBRI_TEMGT,
			AUDTYPE_BOTH,	DBRI_MINOR_TE_D,	ISDN_TYPE_TE,
			8,		0,			0,
			"DBRI_TE_D_OUT", "te,d",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_D_IN,	ISDN_TE_D,	DBRI_PIPE_TE_D_IN,	17, 2,
			DBRI_IN,	DBRI_MODE_HDLC,		2000, 1,
			DBRI_TE_D_IN,	DBRI_TE_D_OUT,		DBRI_TEMGT,
			AUDTYPE_BOTH,	DBRI_MINOR_NODEV,	ISDN_TYPE_TE,
			5,		256,			0,
			"DBRI_TE_D_IN",	 NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B1_OUT, ISDN_TE_B1,	DBRI_PIPE_TE_D_OUT,	0, 8,
			DBRI_OUT,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_TE_B1_IN,	DBRI_TE_B1_OUT,		DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B1_RW,	ISDN_TYPE_TE,
			8,		0,			0,
			"DBRI_TE_B1_OUT", "te,b1",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B1_IN,	ISDN_TE_B1,	DBRI_PIPE_TE_D_IN,	0, 8,
			DBRI_IN,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_TE_B1_IN,	DBRI_TE_B1_OUT,		DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B1_RO,	ISDN_TYPE_TE,
			8,		1600,			0,
			"DBRI_TE_B1_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B2_OUT, ISDN_TE_B2,	DBRI_PIPE_TE_D_OUT,	8, 8,
			DBRI_OUT,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_TE_B2_IN,	DBRI_TE_B2_OUT,		DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B2_RW,	ISDN_TYPE_TE,
			8,		0,			0,
			"DBRI_TE_B2_OUT", "te,b2",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B2_IN,	ISDN_TE_B2,	DBRI_PIPE_TE_D_IN,	8, 8,
			DBRI_IN,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_TE_B2_IN,	DBRI_TE_B2_OUT,		DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B2_RO,	ISDN_TYPE_TE,
			8,		1600,			0,
			"DBRI_TE_B2_IN", NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_TE_H_OUT,	ISDN_TE_H,	DBRI_PIPE_TE_D_OUT,	0, 16,
			DBRI_OUT,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_TE_H_IN,	DBRI_TE_H_OUT,		DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_H_RW,	ISDN_TYPE_TE,
			8,		0,			0,
			"DBRI_TE_H_OUT", "te,h",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_H_IN,	ISDN_TE_H,	DBRI_PIPE_TE_D_IN,	0, 16,
			DBRI_IN,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_TE_H_IN,	DBRI_TE_H_OUT,		DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_H_RO,	ISDN_TYPE_TE,
			8,		1600,			0,
			"DBRI_TE_H_IN",	 NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B1_56_OUT, ISDN_TE_B1_56, DBRI_PIPE_TE_D_OUT,	0, 7,
			DBRI_OUT,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_TE_B1_56_IN, DBRI_TE_B1_56_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B1_56_RW,	ISDN_TYPE_TE,
			0,		0,			DBRI_TE_B1_OUT,
			"DBRI_TE_B1_56_OUT", "te,b156",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B1_56_IN, ISDN_TE_B1_56, DBRI_PIPE_TE_D_IN,	0, 7,
			DBRI_IN,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_TE_B1_56_IN, DBRI_TE_B1_56_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B1_56_RO,	ISDN_TYPE_TE,
			0,		1600,			DBRI_TE_B1_IN,
			"DBRI_TE_B1_56_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B2_56_OUT, ISDN_TE_B2_56, DBRI_PIPE_TE_D_OUT,	8, 7,
			DBRI_OUT,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_TE_B2_56_IN, DBRI_TE_B2_56_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B2_56_RW,	ISDN_TYPE_TE,
			0,		0,			DBRI_TE_B2_OUT,
			"DBRI_TE_B2_56_OUT", "te,b256",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B2_56_IN, ISDN_TE_B2_56, DBRI_PIPE_TE_D_IN,	8, 7,
			DBRI_IN,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_TE_B2_56_IN, DBRI_TE_B2_56_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B2_56_RO,	ISDN_TYPE_TE,
			0,		1600,			DBRI_TE_B2_IN,
			"DBRI_TE_B2_56_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B1_TR_OUT, ISDN_TE_B1_TR, DBRI_PIPE_TE_D_OUT,	0, 8,
			DBRI_OUT,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_TE_B1_TR_IN, DBRI_TE_B1_TR_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B1_TR_RW,	ISDN_TYPE_TE,
			0,		0,			DBRI_TE_B1_OUT,
			"DBRI_TE_B1_TR_OUT", "te,b1t",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B1_TR_IN, ISDN_TE_B1,	DBRI_PIPE_TE_D_IN,	0, 8,
			DBRI_IN,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_TE_B1_TR_IN, DBRI_TE_B1_TR_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B1_TR_RO,	ISDN_TYPE_TE,
			0,		1600,			DBRI_TE_B1_IN,
			"DBRI_TE_B1_TR_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B2_TR_OUT, ISDN_TE_B2_TR, DBRI_PIPE_TE_D_OUT,	8, 8,
			DBRI_OUT,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_TE_B2_TR_IN, DBRI_TE_B2_TR_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B2_TR_RW,	ISDN_TYPE_TE,
			0,		0,			DBRI_TE_B2_OUT,
			"DBRI_TE_B2_TR_OUT", "te,b2t",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_B2_TR_IN, ISDN_TE_B2,	DBRI_PIPE_TE_D_IN,	8, 8,
			DBRI_IN,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_TE_B2_TR_IN, DBRI_TE_B2_TR_OUT,	DBRI_TEMGT,
			AUDTYPE_DATA,	DBRI_MINOR_TE_B2_TR_RO,	ISDN_TYPE_TE,
			0,		1600,			DBRI_TE_B2_IN,
			"DBRI_TE_B2_TR_IN", NULL,		DBRI_DEV_ISDN_B
	},

	/* NT channel defines */
	{DBRI_NT_D_OUT,	ISDN_NT_D,	DBRI_PIPE_NT_D_OUT,	17, 2,
			DBRI_OUT,	DBRI_MODE_HDLC,		2000, 1,
			DBRI_NT_D_IN,	DBRI_NT_D_OUT,		DBRI_NTMGT,
			AUDTYPE_BOTH,	DBRI_MINOR_NT_D,	ISDN_TYPE_NT,
			6,		0,			0,
			"DBRI_NT_D_OUT", "nt,d",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_D_IN,	ISDN_NT_D,	DBRI_PIPE_NT_D_IN,	17, 2,
			DBRI_IN,	DBRI_MODE_HDLC,		2000, 1,
			DBRI_NT_D_IN,	DBRI_NT_D_OUT,		DBRI_NTMGT,
			AUDTYPE_BOTH,	DBRI_MINOR_NODEV,	ISDN_TYPE_NT,
			4,		256,			0,
			"DBRI_NT_D_IN",	 NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B1_OUT, ISDN_NT_B1,	DBRI_PIPE_NT_D_OUT,	0, 8,
			DBRI_OUT,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_NT_B1_IN,	DBRI_NT_B1_OUT,		DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B1_RW,	ISDN_TYPE_NT,
			8,		0,			0,
			"DBRI_NT_B1_OUT", "nt,b1",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B1_IN,	ISDN_NT_B1,	DBRI_PIPE_NT_D_IN,	0, 8,
			DBRI_IN,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_NT_B1_IN,	DBRI_NT_B1_OUT,		DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B1_RO,	ISDN_TYPE_NT,
			4,		1600,			0,
			"DBRI_NT_B1_IN", NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B2_OUT, ISDN_NT_B2,	DBRI_PIPE_NT_D_OUT,	8, 8,
			DBRI_OUT,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_NT_B2_IN,	DBRI_NT_B2_OUT,		DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B2_RW,	ISDN_TYPE_NT,
			8,		0,			0,
			"DBRI_NT_B2_OUT", "nt,b2",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B2_IN,	ISDN_NT_B2,	DBRI_PIPE_NT_D_IN,	8, 8,
			DBRI_IN,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_NT_B2_IN,	DBRI_NT_B2_OUT,		DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B2_RO,	ISDN_TYPE_NT,
			4,		1600,			0,
			"DBRI_NT_B2_IN", NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_NT_H_OUT,	ISDN_NT_H,	DBRI_PIPE_NT_D_OUT,	0, 16,
			DBRI_OUT,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_NT_H_IN,	DBRI_NT_H_OUT,		DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_H_RW, 	ISDN_TYPE_NT,
			8,		0,			0,
			"DBRI_NT_H_OUT", "nt,h",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_H_IN,	ISDN_NT_H,	DBRI_PIPE_NT_D_IN,	0, 16,
			DBRI_IN,	DBRI_MODE_HDLC,		8000, 1,
			DBRI_NT_H_IN,	DBRI_NT_H_OUT,		DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_H_RO,	ISDN_TYPE_NT,
			8,		1600,			0,
			"DBRI_NT_H_IN",	 NULL,			DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B1_56_OUT, ISDN_NT_B1_56, DBRI_PIPE_NT_D_OUT,	0, 7,
			DBRI_OUT,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_NT_B1_56_IN, DBRI_NT_B1_56_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B1_56_RW,	ISDN_TYPE_NT,
			0,		0,			DBRI_NT_B1_OUT,
			"DBRI_NT_B1_56_OUT", "nt,b156",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B1_56_IN, ISDN_NT_B1_56, DBRI_PIPE_NT_D_IN,	0, 7,
			DBRI_IN,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_NT_B1_56_IN, DBRI_NT_B1_56_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B1_56_RO,	ISDN_TYPE_NT,
			0,		1600,			DBRI_NT_B1_IN,
			"DBRI_NT_B1_56_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B2_56_OUT, ISDN_NT_B2_56, DBRI_PIPE_NT_D_OUT,	8, 7,
			DBRI_OUT,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_NT_B2_56_IN, DBRI_NT_B2_56_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B2_56_RW,	ISDN_TYPE_NT,
			0,		0,			DBRI_NT_B2_OUT,
			"DBRI_NT_B2_56_OUT", "nt,b256",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B2_56_IN, ISDN_NT_B2_56, DBRI_PIPE_NT_D_IN,	8, 7,
			DBRI_IN,	DBRI_MODE_HDLC,		7000, 1,
			DBRI_NT_B2_56_IN, DBRI_NT_B2_56_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B2_56_RO,	ISDN_TYPE_NT,
			0,		1600,			DBRI_NT_B2_IN,
			"DBRI_NT_B2_56_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B1_TR_OUT, ISDN_NT_B1_TR, DBRI_PIPE_NT_D_OUT,	0, 8,
			DBRI_OUT,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_NT_B1_TR_IN, DBRI_NT_B1_TR_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B1_TR_RW,	ISDN_TYPE_NT,
			0,		0,			DBRI_NT_B1_OUT,
			"DBRI_NT_B1_TR_OUT", "nt,b1t",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B1_TR_IN, ISDN_NT_B1_TR, DBRI_PIPE_NT_D_IN,	0, 8,
			DBRI_IN,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_NT_B1_TR_IN, DBRI_NT_B1_TR_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B1_TR_RO,	ISDN_TYPE_NT,
			0,		1600,			DBRI_NT_B1_IN,
			"DBRI_NT_B1_TR_IN", NULL,		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B2_TR_OUT, ISDN_NT_B2_TR, DBRI_PIPE_NT_D_OUT,	8, 8,
			DBRI_OUT,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_NT_B2_TR_IN, DBRI_NT_B2_TR_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B2_TR_RW,	ISDN_TYPE_NT,
			0,		0,			DBRI_NT_B2_OUT,
			"DBRI_NT_B2_TR_OUT", "nt,b2t",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_B2_TR_IN, ISDN_NT_B2_TR, DBRI_PIPE_NT_D_IN,	8, 8,
			DBRI_IN,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_NT_B2_TR_IN, DBRI_NT_B2_TR_OUT,	DBRI_NTMGT,
			AUDTYPE_DATA,	DBRI_MINOR_NT_B2_TR_RO,	ISDN_TYPE_NT,
			0,		1600,			DBRI_NT_B2_IN,
			"DBRI_NT_B2_TR_IN", NULL,		DBRI_DEV_ISDN_B
	},

	/* CHI channel defines */
	{DBRI_AUDIO_OUT, ISDN_CHI,	DBRI_PIPE_CHI,		64, 8,
			DBRI_OUT,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_AUDIO_IN,	DBRI_AUDIO_OUT,		DBRI_AUDIOCTL,
			AUDTYPE_DATA,	DBRI_MINOR_AUDIO_RW,	ISDN_TYPE_OTHER,
			30,		0,			0,
			"DBRI_AUDIO_OUT", "aux,audio",		DBRI_DEV_ONBRD1
	},

	{DBRI_AUDIO_IN,	ISDN_CHI, 	DBRI_PIPE_CHI,		0, 8,
			DBRI_IN,	DBRI_MODE_XPRNT,	8000, 1,
			DBRI_AUDIO_IN,	DBRI_AUDIO_OUT,		DBRI_AUDIOCTL,
			AUDTYPE_DATA,	DBRI_MINOR_AUDIO_RO,	ISDN_TYPE_OTHER,
			16,		1600,			0,
			"DBRI_AUDIO_IN", NULL,			DBRI_DEV_ONBRD1
	},

	/*
	 * Management Ports
	 */

	/*
	 * DBRI chan,	ISDN port,	base pipe,		cycle, len,
	 *		direction,	mode,			samples, chans
	 *		input as,	output as,		control as,
	 *		audtype,	minor device,		isdn type,
	 */

	{DBRI_AUDIOCTL, ISDN_PORT_NONE, DBRI_PIPE_CHI,		0, 0,
			DBRI_NO_IO,	DBRI_MODE_UNKNOWN,	0, 0,
			DBRI_AUDIO_IN,	DBRI_AUDIO_OUT,		DBRI_AUDIOCTL,
			AUDTYPE_CONTROL, DBRI_MINOR_AUDIOCTL,	ISDN_TYPE_OTHER,
			0,		0,			0,
			"DBRI_AUDIOCTL", "aux,audioctl",	DBRI_DEV_ONBRD1
	},

	{DBRI_TEMGT,	ISDN_TE_MGT,	DBRI_PIPE_TE_D_IN,	0, 0,
			DBRI_NO_IO,	DBRI_MODE_UNKNOWN,	0, 0,
			DBRI_TE_D_IN,	DBRI_TE_D_OUT,		DBRI_TEMGT,
			AUDTYPE_CONTROL, DBRI_MINOR_TEMGT,	ISDN_TYPE_TE,
			0,		0,			0,
			"DBRI_TEMGT",	"te,mgt",		DBRI_DEV_ISDN_B
	},

	{DBRI_NTMGT,	ISDN_NT_MGT,	DBRI_PIPE_NT_D_IN,	0, 0,
			DBRI_NO_IO,	DBRI_MODE_UNKNOWN,	0, 0,
			DBRI_NT_D_IN,	DBRI_NT_D_OUT,		DBRI_NTMGT,
			AUDTYPE_CONTROL, DBRI_MINOR_NTMGT,	ISDN_TYPE_NT,
			0,		0,			0,
			"DBRI_NTMGT",	"nt,mgt",		DBRI_DEV_ISDN_B
	},

	{DBRI_DBRIMGT,	ISDN_PORT_NONE, DBRI_BAD_PIPE,		0, 0,
			DBRI_NO_IO,	DBRI_MODE_UNKNOWN,	0, 0,
			DBRI_DBRIMGT,	DBRI_DBRIMGT,		DBRI_DBRIMGT,
			AUDTYPE_CONTROL, DBRI_MINOR_DBRIMGT,	ISDN_TYPE_OTHER,
			0,		0,			0,
			"DBRI_DBRIMGT",	"mgt,mgt",		DBRI_DEV_ISDN_B
	},

	{DBRI_TE_D_TRACE, ISDN_PORT_NONE, DBRI_BAD_PIPE,	0, 0,
			DBRI_NO_IO,	DBRI_MODE_UNKNOWN,	0, 0,
			DBRI_TE_D_TRACE, DBRI_TE_D_TRACE,	DBRI_TE_D_TRACE,
			AUDTYPE_CONTROL, DBRI_MINOR_TE_D_TRACE,	ISDN_TYPE_OTHER,
			0,		0,			0,
			"DBRI_TE_D_TRACE", "te,dtrace",		DBRI_DEV_ISDN_B
	},

	{DBRI_NT_D_TRACE, ISDN_PORT_NONE, DBRI_BAD_PIPE,	0, 0,
			DBRI_NO_IO,	DBRI_MODE_UNKNOWN,	0, 0,
			DBRI_NT_D_TRACE, DBRI_NT_D_TRACE,	DBRI_NT_D_TRACE,
			AUDTYPE_CONTROL, DBRI_MINOR_NT_D_TRACE,	ISDN_TYPE_OTHER,
			0,		0,			0,
			"DBRI_NT_D_TRACE", "nt,dtrace",		DBRI_DEV_ISDN_B
	},

	/*
	 * NB: User could insert new channels here but they need to
	 * insert into the port table also.
	 */

	/*
	 * XXX - need to add other channels used for mmcodec such as
	 * control channels in control mode.
	 */

	/*
	 * XXX - also need some extra channels for the mmcodec data and
	 * control pipes as they can also use a base pipe and bit offsets.
	 */
};

int Dbri_nstreams = DBRI_NSTREAM;
