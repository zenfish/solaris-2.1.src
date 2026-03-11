/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)snoop.h	1.2	92/01/05 SMI"	/* SunOS	*/

/*
 * Flags to control packet info display
 */
#define F_NOW		0x00000001	/* display in realtime */
#define F_SUM		0x00000002	/* display summary line */
#define F_ALLSUM	0x00000004	/* display all summary lines */
#define F_DTAIL		0x00000008	/* display detail lines */
#define F_TIME		0x00000010	/* display time */
#define F_ATIME		0x00000020	/* display absolute time */
#define F_RTIME		0x00000040	/* display relative time */
#define F_DROPS		0x00000080	/* display drops */
#define F_LEN		0x00000100	/* display pkt length */
#define F_NUM		0x00000200	/* display pkt number */
#define F_WHO		0x00000400	/* display src/dst */

/* The RPC XID cache structure.
 * When analyzing RPC protocols we
 * have to cache the xid of the RPC
 * request together with the program
 * number, proc, version etc since this
 * information is missing in the reply
 * packet.  Using the xid in the reply
 * we can lookup this previously stashed
 * information in the cache.
 */
#define XID_CACHE_SIZE 256
struct cache_struct {
	int xid_num;	/* RPC transaction id */
	int xid_frame;	/* Packet number */
	int xid_prog;	/* RPC program number */
	int xid_vers;	/* RPC version number */
	int xid_proc;	/* RPC procedure number */
} xid_cache[XID_CACHE_SIZE];

extern char *get_sum_line();
extern char *get_detail_line();
extern struct timeval prev_time;
extern char *getflag();
extern void show_header();
extern void xdr_init();
extern char *get_line();
extern char getxdr_char();
extern char showxdr_char();
extern u_char getxdr_u_char();
extern u_char showxdr_u_char();
extern short getxdr_short();
extern short showxdr_short();
extern u_short getxdr_u_short();
extern u_short showxdr_u_short();
extern long getxdr_long();
extern long showxdr_long();
extern u_long getxdr_u_long();
extern u_long showxdr_u_long();
extern char *getxdr_opaque();
extern char *getxdr_string();
extern char *showxdr_string();
extern char *getxdr_bytes();
extern void xdr_skip();
extern int getxdr_pos();
extern void show_space();
extern void show_trailer();
extern char *getxdr_date();
extern char *showxdr_date();
extern char *getxdr_hex();
extern char *showxdr_hex();
