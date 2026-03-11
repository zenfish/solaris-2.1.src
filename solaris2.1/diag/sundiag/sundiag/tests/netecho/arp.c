/*
 * @(#)arp.c	1.2 9/9/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc. 
 * Deyoung Hong
 *
 *	Routine to resolve an internet address to its ethernet address.
 */


#include <stdio.h>
#include <fcntl.h>
#include <memory.h>

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <sys/stropts.h>

#include <net/if.h>
#include <net/if_arp.h>

#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>

#include <arpa/inet.h>

#include "net.h"


/*
 * Forward declarations.
 */
char *hostaddr();
char *zalloc();
void open_icmp_echo();
void close_icmp_echo();
void send_icmp_echo();
int recv_icmp_echo();
void print_warning();
int arp_lookup();
int open_device();
int strioctl();
int close();


/*
 * Routine to resolve an internet address to its ethernet address.
 * We'll do this by searching for a map entry in the kernel ARP table,
 * if not found, we ping the target, then search again.
 */
void
arp_resolve(inaddr, enaddr)
register struct in_addr *inaddr;
register struct ether_addr *enaddr;
{
	struct in_addr from;
	u_char data[1];
	register int k;

	if (arp_lookup(inaddr, enaddr) == 0) return;
	open_icmp_echo();
	for (k = 0; k < MAXRETRY; k++) {
		send_icmp_echo(inaddr, data, 1);
		if (recv_icmp_echo(&from, data, 1, MAXTIMEOUT) < 0)
			print_warning(er_rcvicmp, hostaddr(inaddr));
		if (arp_lookup(inaddr, enaddr) == 0) {
			close_icmp_echo();
			return;
		}
	}
	send_message(ER_TEST, ERROR, er_arp, hostaddr(inaddr));
}


/*
 * Routine will search for an entry of the inet address in the kernel ARP
 * table, if found it will set the ether address and return 0, else nonzero.
 */
int
arp_lookup(inaddr, enaddr)
register struct in_addr *inaddr;
register struct ether_addr *enaddr;
{
	struct arpreq ar;
	register struct sockaddr_in *sin;
	register int s, stat;

	bzero((char *)&ar, sizeof ar);
	sin = (struct sockaddr_in *)&ar.arp_pa;
	sin->sin_family = AF_INET;
	sin->sin_addr.s_addr = inaddr->s_addr;

#ifdef	SVR4
	s = open_device("/dev/arp", O_RDONLY);
	if ((stat = strioctl(s, I_STR, (char *)&ar, sizeof ar)) == 0) {
		if (ar.arp_flags & ATF_COM)
			bcopy((char *)ar.arp_ha.sa_data, (char *)enaddr, 
						sizeof(struct ether_addr));
	}
#else	SVR4
	s = open_socket(SOCK_DGRAM, 0);
	if ((stat = ioctl(s, SIOCGARP, (char *)&ar)) == 0) {
		if (ar.arp_flags & ATF_COM)
			bcopy((char *)ar.arp_ha.sa_data, (char *)enaddr, 
						sizeof(struct ether_addr));
	}
#endif	SVR4
	(void) close(s);
	return stat;
}


