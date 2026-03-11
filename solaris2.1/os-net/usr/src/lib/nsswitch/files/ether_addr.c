/*
 *	ether_addr.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)ether_addr.c	1.3	92/07/14 SMI"

/*
 * All routines necessary to deal with the file /etc/ethers.  The file
 * contains mappings from 48 bit ethernet addresses to their corresponding
 * hosts name.  The addresses have an ascii representation of the form
 * "x:x:x:x:x:x" where x is a hex number between 0x00 and 0xff;  the
 * bytes are always in network order.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <net/if_arp.h>
#include <netinet/if_ether.h>
#include <nsswitch.h>

static char *ethers = "/etc/ethers";
static char *ether_ntoa();

#ifndef PIC
#define _ether_hostton files_ether_hostton
#define _ether_ntohost files_ether_ntohost
#endif


/*
 * Given a host's name, this routine returns its 48 bit ethernet address.
 * Returns zero if successful, non-zero otherwise.
 */
_ether_hostton(errp, host, e)
	int *errp;
	char *host;		/* function input */
	ether_addr_t e;	/* function output */
{
	char currenthost[256];
	char buf[512];
	char *val = buf;
	register int reason;
	FILE *f;
	
	if ((f = fopen(ethers, "r")) == NULL) {
		*errp = __NSW_UNAVAIL;
		return (-1);
	}
	reason = -1;
	*errp = __NSW_NOTFOUND; /* perhaps, this is an overkill ! */
	while (fscanf(f, "%[^\n] ", val) == 1) {
		if ((ether_line(val, e, currenthost) == 0) &&
		    (strcmp(currenthost, host) == 0)) {
			*errp = __NSW_SUCCESS;
			reason = 0;
			break;
		}
	}
	fclose(f);
	return (reason);
}

/*
 * Given a 48 bit ethernet address, this routine return its host name.
 * Returns zero if successful, non-zero otherwise.
 */
_ether_ntohost(errp, host, e)
	int *errp;
	char *host;		/* function output */
	ether_addr_t e;	/* function input */
{
	ether_addr_t currente;
	char *a = ether_ntoa(e);
	char buf[512];
	char *val = buf;
	FILE *f;
	int reason;
	
	if ((f = fopen(ethers, "r")) == NULL) {
		*errp = __NSW_UNAVAIL;
		return (-1);
	}
	reason = -1;
	*errp = __NSW_NOTFOUND; /* perhaps, this is an overkill ! */
	while (fscanf(f, "%[^\n] ", val) == 1) {
		if ((ether_line(val, &currente, host) == 0) &&
		    (memcmp((char *) e, &currente, sizeof(currente)) == 0)) {
			*errp = __NSW_SUCCESS;
			reason = 0;
			break;
		}
	}
	fclose(f);
	return (reason);
}

/*
 * Parses a line from /etc/ethers into its components.  The line has the form
 * 8:0:20:1:17:c8	krypton
 * where the first part is a 48 bit ethernet addrerss and the second is
 * the corresponding hosts name.
 * Returns zero if successful, non-zero otherwise.
 */
static
ether_line(s, e, hostname)
	char *s;		/* the string to be parsed */
	ether_addr_t e;	/* ethernet address struct to be filled in */
	char *hostname;		/* hosts name to be set */
{
	register int i;
	unsigned int t[6];
	
	i = sscanf(s, " %x:%x:%x:%x:%x:%x %s",
	    &t[0], &t[1], &t[2], &t[3], &t[4], &t[5], hostname);
	if (i != 7) {
		return (7 - i);
	}
	for (i = 0; i < 6; i++)
		e[i] = (u_char) t[i];
	return (0);
}

/*
 * Converts a 48 bit ethernet number to its string representation.
 */
static char *
ether_ntoa(e)
	ether_addr_t e;
{
	static char *s;

	if (s == 0) {
		s = (char *)malloc((unsigned) 18);
		if (s == 0)
			return (0);
	}
	s[0] = 0;
	(void) sprintf(s, "%x:%x:%x:%x:%x:%x",
		e[0], e[1], e[2], e[3], e[4], e[5]);
	return (s);
}
