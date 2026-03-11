/*
 * @(#)net.h	1.3 9/9/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * Network test header file.
 */


#include "errmsg.h"
#include "sdrtns.h"
#include "../../../lib/include/libonline.h"


#define	TESTDEVICE	"le0"		/* default test device */

#ifdef	MAXNAMELEN
#undef	MAXNAMELEN
#endif	MAXNAMELEN
#define	MAXNAMELEN	64		/* max host name length */

#define	MAXSTRLEN	256		/* max string length */
#define	MAXBYTE		0xFF		/* max byte */
#define	MAXWORD		0xFFFF		/* max word */
#define	MAXLONG		0xFFFFFFFF	/* max long */

#define	MAXTARGET	16		/* max number of targets to test */
#define	MAXIFS		16		/* max number of local interfaces */

#define	MAXDATAPKT	4152		/* max data packet buffer */

#define	MAXETHERPKT	1500		/* max ethernet packet len */
#define	MAXETHERDATA	1458		/* max ethernet echo data */

#define	MAXFDDIPKT	4500		/* max FDDI packet len */
#define	MAXFDDIDATA	1458		/* max FDDI echo data */

#define	MAXTRPKT	2050		/* max token ring packet len */
#define	MAXTRDATA	1458		/* max token ring echo data */

#define	MAXARPTABSIZE	1000		/* max ARP table size */
#define	NULLP		(char *)NULL	/* null pointer */

#define	MAXTIMEOUT	10		/* max seconds to timeout receive */
#define	MAXRETRY	7		/* max number of failure retry */
#define	SEND_DELAY	1000		/* # usecs to delay before send */

#define	NOPKTS		256		/* # of random and pattern packets */

#define	ALLPATTERNS	-1		/* all patterns indication */
#define	RND_TEST	1		/* random test */
#define	INC_TEST	2		/* incrementing test */
#define	PAT_TEST	4		/* pattern test */
#define	ALL_TEST	(PAT_TEST|INC_TEST|RND_TEST)

#define	ETHERSW_PORT_TBD	-1

#define	ER_SYS		-1		/* system operation error code */
#define	ER_TEST		-2		/* test operation error code */

#define	TRACE_ENTER(s)	func_name = s; TRACE_IN
#define	TRACE_EXIT()	TRACE_OUT


/*
 * Host address info data structure.
 */
typedef struct {
	char hostname[MAXNAMELEN];	/* host name */
	struct in_addr  inaddr;		/* internet address */
	struct ether_addr enaddr;	/* ethernet address */
	int etherport;			/* etherswitch port number */
} host_info_t;


/*
 * Device name and echo data length limits.
 */
typedef struct {
	char *device;
	int minecholen;
	int maxecholen;
} echo_datalen_t;


/*
 * ICMP echo header.
 */
typedef struct {
	u_char type;
	u_char code;
	u_short cksum;
	u_short id;
	u_short seq;
} icmp_echo_hdr_t;


/*
 * ICMP echo send packet format.
 */
typedef struct {
	icmp_echo_hdr_t icmph;
	u_char data[MAXDATAPKT];
} icmp_send_echo_t;


/*
 * ICMP echo received packet format.
 */
typedef struct {
	struct ip iph;
	icmp_echo_hdr_t icmph;
	u_char data[MAXDATAPKT];
} icmp_recv_echo_t;


/*
 * Kalpana etherswitch info structure.
 */
typedef struct {
	struct ether_addr dest;
	struct ether_addr src;
	u_short type;
} eswitch_info_t;


/* New functions */
#define bzero(s,n)	(void)memset((s), 0, (n))
#define bcopy(f,t,n)	(void)memcpy((t), (f), (n))
