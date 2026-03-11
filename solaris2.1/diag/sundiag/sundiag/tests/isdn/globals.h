#ident   "@(#)globals.h 1.15 92/10/15 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */


extern	int		process_test_args(), routine_usage();

extern	int		errno;

extern	int		err_flag;

extern	int		parent;

extern	int		me;

extern	int		user_specified_name;

extern	int		loopback;

extern	char		err_msg[];

extern	char		*test_usage_msg;

extern	char    	*packet_read, *packet_written, *write_packet; 

extern	int		rpid[], wpid[], dpid[]; 

extern	int		rseg_id, wseg_id, seg_size;

extern	reader_info_t	*rseg_addr, *reader_info[];

extern	global_info_t   global_info[];

extern	char    	packet_id[];
extern	int     	packet_id_size;

extern	char		*dn[];

extern	int		dfd[];

extern	FILE		*dfp[];

extern	char		*reader_state[];

extern	isdn_activation_status_t        te_state, nt_state; 
extern	int                             req_state;

extern	char		*event_msg[];
extern	char		*state_msg[];

extern	char		*channel_name[];

extern	char		*test_arg[];
