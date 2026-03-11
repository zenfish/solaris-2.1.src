#ident   "@(#)globals.c 1.14 92/10/12 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <sys/types.h>
#include <sys/isdnio.h>
#include "sdrtns.h"
#include "isdn.h"

/*
 * misc
 */
char	err_msg[200];
char	*test_usage_msg = " ";
int	parent = TRUE;
int	user_specified_name = FALSE;
int	loopback = FALSE;
int	err_flag = FALSE;
int	me;


/*
 * malloc memory pointers
 */
char    *packet_read, *packet_written, *write_packet;


/*
 * activation state variables
 */
isdn_activation_status_t        te_state, nt_state;
int				req_state;

/*
 * reader, writer and done process ids
 */
int	rpid[MAX_READERS], wpid[MAX_WRITERS], dpid[MAX_READERS + MAX_WRITERS];


/*
 * shared memory data
 */
int		rseg_id, wseg_id, seg_size;
reader_info_t	*rseg_addr, *reader_info[MAX_READERS];
 

/*
 * packet id string
 */
char	packet_id[] = "packet 000000";
int	packet_id_size = sizeof packet_id - 1;


/*
 * info each process needs to know
 */
global_info_t   global_info[] = {
	{ISDN_MODE_HDLC, 	256,	10},
	{ISDN_MODE_HDLC, 	256, 	10},
	{ISDN_MODE_HDLC, 	1024, 	10},
	{ISDN_MODE_HDLC, 	1024, 	10},
	{ISDN_MODE_HDLC, 	1024, 	10},
	{ISDN_MODE_HDLC, 	1024, 	10},
	{0, 0, 0},	/* last 2 entries for management */
	{0, 0, 0}
};


/*
 * device name array (%d replaced with correct unit number at runtime)
 */
char	*dn[] = {
	"/dev/isdn/%d/te/d",
	"/dev/isdn/%d/nt/d",
	"/dev/isdn/%d/te/b1",
	"/dev/isdn/%d/nt/b1",
	"/dev/isdn/%d/te/b2",
	"/dev/isdn/%d/nt/b2",
	"/dev/isdn/%d/te/mgt",
	"/dev/isdn/%d/nt/mgt"
};


/*
 * array of file descriptors
 */
int	dfd[MAX_DEVICES];


/*
 * array of file pointers
 */
FILE	*dfp[MAX_DEVICES];


/*
 * names for reader states
 */
char    *reader_state[] = {
        "not used",
        "idle",
        "running",
        "passed",
        "failed"
};


/*
 * event messages
 * MUST BE COMPATIBLE WITH "isdn_message_t" IN isdnio.h
 */
char	*event_msg[] = {
	"ISDN_VPH_VENDOR",
        "ISDN_PH_AI",
        "ISDN_PH_DI",
        "ISDN_PH_AR",
        "ISDN_PH_DATA_RQ",
        "ISDN_PH_DATA_IN",
        "ISDN_MPH_AI",
        "ISDN_MPH_DI",
        "ISDN_MPH_EI1",
        "ISDN_MPH_EI2",
        "ISDN_MPH_II_C",
        "ISDN_MPH_II_D"
};


/*
 * activation state messages
 * MUST BE COMPATIBLE WITH "isdn_activation_state_t" IN isdnio.h
 */
char	*state_msg[] = {
	"ISDN_OFF",           	/* Interface is powered down */
	"ISDN_UNPLUGGED",	/* Power but no physical-layer connection */
	"ISDN_DEACTIVATE_REQ",	/* Pending deactivation, NT only */
	"ISDN_DEACTIVATED",	/* Activation is permitted */
	"ISDN_ACTIVATE_REQ",	/* Attempting to activate */
	"ISDN_ACTIVATED"	/* Interface is activated */
};


/*
 * channel names for status and error reporting
 */
char	*channel_name[] = {
	"TE D channel",
	"NT D channel",
	"TE B1 channel",
	"NT B1 channel",
	"TE B2 channel",
	"NT B2 channel",
	"TE management",
	"NT management"
};


/*
 * command line arg usage messages
 */
char	*test_arg[] = {
	"S=packet size [default is 1024]",
	"P=packet count [default is 10]",
	"M1=B1 channel data mode [default is T, for transparent]",
	"M2=B2 channel data mode [default is H, for HDLC]",
	0
};
