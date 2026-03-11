/*
 * @(#)icmpecho.c	1.6 9/9/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 * Deyoung Hong
 *
 *	ICMP echo send and receive routines.
 */

#include <stdio.h>
#include <fcntl.h>
#include <netdb.h>
#include <malloc.h>
#include <memory.h>

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <sys/stropts.h>

#include <net/if.h>

#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>

#include <arpa/inet.h>

#include "net.h"


/* Static variables */
static int soc = -1;			/* ICMP socket */
static icmp_send_echo_t *txpkt = NULL;
static icmp_recv_echo_t *rxpkt = NULL;
static u_short id = 0;
static struct in_addr *connected = NULL;
extern int errno;
extern int instances;
extern int which_instances;
extern int maxdatalen;


/* Forward declarations */
char *hostaddr();
char *zalloc();
int in_cksum();
int open_socket();
int close();
int select();
int sendto();
int recvfrom();


/*
 * Routine to allocate transmit and receive buffers for ICMP echo packets.
 */
void
open_icmp_echo()
{
	if (soc < 0)
		soc = open_socket(SOCK_RAW, IPPROTO_ICMP);
	if (!txpkt) {
		txpkt = (icmp_send_echo_t *) zalloc(sizeof(icmp_send_echo_t));
		/* assign unique packet id for each instance */
		id = (MAXWORD / instances) * (which_instances - 1);
#ifdef	NETDEBUG
		send_message(0, VERBOSE, "Packet ID start at %d", id);
#endif	NETDEBUG
	}
	if (!rxpkt)
		rxpkt = (icmp_recv_echo_t *) zalloc(sizeof(icmp_recv_echo_t));
}


/*
 * Routine to free transmit and receive ICMP echo buffers.
 */
void
close_icmp_echo()
{
	if (soc >= 0) {
		(void) close(soc);
		soc = -1;
	}
	if (txpkt) {
		(void) free((char *)txpkt);
		txpkt = NULL;
	}
	if (rxpkt) {
		(void) free((char *)rxpkt);
		rxpkt = NULL;
	}
}


/*
 * Routine to send an ICMP echo request with specified data.
 */
void
send_icmp_echo(inaddr, data, len)
register struct in_addr *inaddr;
register u_char *data;
register int len;
{
	struct sockaddr to;
	struct sockaddr_in *p;
	register int tolen;
	register int n, l;

	func_name = "send_icmp_echo";
	TRACE_IN

	/* destination address */
	bzero((char *)&to, sizeof(to));
	p = (struct sockaddr_in *)&to;
	p->sin_family = AF_INET;
	p->sin_addr.s_addr = inaddr->s_addr;
	tolen = sizeof(to);

	/* set up ICMP echo request packet */
	txpkt->icmph.type = ICMP_ECHO;
	txpkt->icmph.code = 0;
	txpkt->icmph.seq = 0;
	while ((++id) == 0);
	txpkt->icmph.id = id;
	bcopy((char *)data, (char *)txpkt->data, len);
	l = len + sizeof(icmp_echo_hdr_t);
	txpkt->icmph.cksum = 0;			/* important */
	txpkt->icmph.cksum = in_cksum((u_short *)&txpkt->icmph, l);

	/* send it */
	send_message(0, DEBUG, "Send ICMP echo to %s (len=%d, id=%d)",
				hostaddr(inaddr), len, txpkt->icmph.id);
	usleep((u_int) (instances * SEND_DELAY));
	if (connected)
		n = send(soc, (char *)txpkt, l, 0);
	else
		n = sendto(soc, (char *)txpkt, l, 0, &to, tolen);
	if (n != l)
		send_message(ER_SYS, FATAL, er_syscall, "send/to", n,
								errmsg(errno));
	TRACE_OUT
}


/*
 * Routine to receive an ICMP echo reply, return number of ICMP echo data bytes.
 */
int
recv_icmp_echo(inaddr, data, datalen, timeout)
register struct in_addr *inaddr;
register u_char *data;
register int datalen, timeout;
{
	struct sockaddr from;
	struct timeval tv;
	int readfds;
	int fromlen;
	register struct sockaddr_in *p;
	register int avail, len, n;

	func_name = "recv_icmp_echo";
	TRACE_IN
	inaddr->s_addr = NULL;

	/* checking for available packet */
	tv.tv_sec = timeout;
	tv.tv_usec = 0;
	readfds = 1 << soc;
	while ((avail = select(32, (fd_set *)&readfds, (fd_set *)0,
						(fd_set *)0, &tv)) > 0) {
		/* source address */
		bzero((char *)&from, sizeof(from));
		p = (struct sockaddr_in *)&from;
		p->sin_family = AF_INET;
		fromlen = sizeof(from);
		len = sizeof(icmp_recv_echo_t);

		/* receive packet */
		if (connected) {
			n = recv(soc, (char *)rxpkt, len, 0);
			p->sin_addr.s_addr = connected->s_addr;
		} else {
			n = recvfrom(soc, (char *)rxpkt, len, 0,
							&from, &fromlen);
		}
		if (n < 0)
			send_message(ER_SYS, FATAL, er_syscall, "recvfrom", n,
								errmsg(errno));
		/* check for echo reply */
		len = n - (sizeof(struct ip) + sizeof(icmp_echo_hdr_t));
		if (len > 0 && rxpkt->icmph.type == ICMP_ECHOREPLY &&
						rxpkt->icmph.id == id) {
			send_message(0, DEBUG,
			       "Recv ICMP echo reply from %s (len=%d, id=%d)",
				hostaddr(&p->sin_addr), len, rxpkt->icmph.id);
			bcopy((char *)rxpkt->data, (char *)data, datalen);
			inaddr->s_addr = p->sin_addr.s_addr;
			TRACE_OUT
			return len;
		}
		else {
			send_message(0, DEBUG,
				"Recv other packet from %s (len=%d)",
						hostaddr(&p->sin_addr), n);
		}
	}
	if (avail < 0)
		send_message(ER_SYS, FATAL, er_syscall, "select", avail,
								errmsg(errno));
	TRACE_OUT
	return -1;
}


/*
 * Taken from "ping.c":
 * Checksum routine for Internet Protocol family headers (C Version)
 */
static int
in_cksum(addr, len)
register u_short *addr;
register int len;
{
	register int nleft = len;
	register u_short *w = addr;
	register u_short answer;
	u_short odd_byte = 0;
	register int sum = 0;

	func_name = "in_cksum";
	TRACE_IN
	/*
	 *  Our algorithm is simple, using a 32 bit accumulator (sum),
	 *  we add sequential 16 bit words to it, and at the end, fold
	 *  back all the carry bits from the top 16 bits into the lower
	 *  16 bits.
	 */
	while( nleft > 1 )  {
		sum += *w++;
		nleft -= 2;
	}

	/* mop up an odd byte, if necessary */
	if( nleft == 1 ) {
		*(u_char *)(&odd_byte) = *(u_char *)w;
		sum += odd_byte;
	}

	/*
	 * add back carry outs from top 16 bits to low 16 bits
	 */
	sum = (sum >> 16) + (sum & 0xffff);	/* add hi 16 to low 16 */
	sum += (sum >> 16);			/* add carry */
	answer = ~sum;				/* truncate to 16 bits */
	TRACE_OUT
	return answer;
}


/*
 * Connect to a specific target, so that we can send and receive only
 * to and from such target.
 */
void
connect_target(inaddr)
register struct in_addr *inaddr;
{
	struct sockaddr sa;
	register struct sockaddr_in *p;
	register int n;

	func_name = "connect_target";
	TRACE_IN
	p = (struct sockaddr_in *)&sa;
	bzero((char *) p, sizeof (sa));
	p->sin_family = AF_INET;
	p->sin_addr.s_addr = inaddr->s_addr;
	if ((n = connect(soc, &sa, sizeof (sa))) < 0)
		send_message(ER_SYS, FATAL, er_syscall, "connect", n,
								errmsg(errno));
	connected = inaddr;
	TRACE_OUT
}


#ifdef	NETDEBUG
/*
 * Under error condition, save the buffer in /tmp to examine.
 */
NETDEBUG_LOG(tlen, rlen)
register int tlen, rlen;
{
	register FILE *fp;
	register int i;
	register u_char *tbuf, *rbuf;

	tbuf = (u_char *) txpkt;
	rbuf = (u_char *) rxpkt;
	fp = fopen("/tmp/net.error.log", "w");
	(void) fprintf(fp, "SEND %d:\n( ", tlen);
	for (i = 0; i < sizeof (icmp_echo_hdr_t); i++)
		(void) fprintf(fp, "%02x ", *tbuf++);
	(void) fprintf(fp, ")\n");
	for (i = 0; i < tlen; i++)
		(void) fprintf(fp, "%02x ", *tbuf++);
	(void) fprintf(fp, "\nRECV %d:\n( ", rlen);
	for (i = 0; i < (sizeof (struct ip) + sizeof (icmp_echo_hdr_t)); i++)
		(void) fprintf(fp, "%02x ", *rbuf++);
	(void) fprintf(fp, ")\n");
	for (i = 0; i < rlen; i++)
		(void) fprintf(fp, "%02x ", *rbuf++);
	(void) fprintf(fp, "\n");
	(void) fclose(fp);
}
#endif	NETDEBUG


#ifdef	SVR4
/*
 * Sleep for so many microseconds.
 */
usleep(usec)
register u_int usec;
{
	struct timeval t;
	register u_int start, end;

	(void) gettimeofday(&t, (struct timezone *)NULL);
	start = t.tv_usec;
	do {
		(void) gettimeofday(&t, (struct timezone *)NULL);
		end = t.tv_usec;
		if (end < start) end += 1000000;
	} while ((end - start) < usec);
}
#endif	SVR4
