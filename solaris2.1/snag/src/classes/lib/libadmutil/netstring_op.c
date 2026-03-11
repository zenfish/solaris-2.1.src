#ident "@(#)netstring_op.c 1.3 91/07/26 SMI"

/************************************
 * This module is OBSOLETE
 *
 * All its functions have either been
 * deleted or else coalesced into
 * string_op.c
 ************************************/

/*/*
/* * Copyright (c) 1991 by Sun Microsystems, Inc.
/* */

/*#include <stdio.h>
/*#include <sys/types.h>
/*#include <sys/stat.h>
/*#include <sys/param.h>
/*#include <arpa/nameser.h>
/*#include <string.h>
/*#include <netinet/in.h>
/*#include <arpa/inet.h>

/*/*
/* * this routine is defined in the system header files,
/* * but isn't actually present in the system libraries for jup_dev3
/* *
/* * so we'll fake one here -- remove this later
/* *
/* * inet_network() routine appears to be in JA1.2, 
/* * so we'll try removing our local copy
/* */
/*/*****
/*unsigned long inet_network(char *ipaddr)
/*{
/*	struct in_addr ia;

/*	ia.s_addr = inet_addr(ipaddr);
/*	if (ia.s_addr == -1)
/*		return (-1);

/*	if (ia.S_un.S_un_b.s_b1 < 128) {
/*		ia.S_un.S_un_b.s_b2 = '\0';
/*		ia.S_un.S_un_b.s_b3 = '\0';
/*		ia.S_un.S_un_b.s_b4 = '\0';
/*		return (ia.s_addr);
/*	} else if (ia.S_un.S_un_b.s_b1 < 192) {
/*		ia.S_un.S_un_b.s_b3 = '\0';
/*		ia.S_un.S_un_b.s_b4 = '\0';
/*		return (ia.s_addr);
/*	} else if (ia.S_un.S_un_b.s_b1 < 224) {
/*		ia.S_un.S_un_b.s_b4 = '\0';
/*		return (ia.s_addr);
/*	} else {
/*		return (-1);
/*	}
/*}
/******/

/*/*
/* * input arg is any IP address in the form of a
/* * dotted decimal ASCII string
/* *
/* * for compatibility, the routine also attempts to accept
/* * incomplete IP network addresses in the "old" form
/* * that omitted the subnet/host octets altogether rather
/* * than carrying them around as zeros
/* *
/* * note that this compatibility with the "old" way of
/* * expressing IP network addresses means this routine will
/* * _not_ work right for the abbreviated net.host forms
/* * of system IP addresses
/* *
/* * successful return value is a pointer to a freshly malloc()ed
/* * dotted decimal ASCII string which is the IP address
/* * of the IP "network" (e.g. the host part [and subnet
/* * part if any] are "zeros")
/* *
/* * if the input arg didn't appear valid or couldn't be
/* * processed (or perhaps was the "broadcast" address
/* * 255.255.255.255 which many IP address processing routines
/* * don't properly distinguish from the error return -1), 
/* * the return value will be NULL
/* */
/*char *
/*ip_addr_2_netnum(char *ip_addr)
/*{
/*	struct in_addr ia;
/*	char input_work_buffer[25];
/*	char *traverse;
/*	char *reshown;
/*	int dot_count = 0;
/*	char c;

/*	/*
/*	 * for compatibility with the "old" way of carrying
/*	 * around IP network numbers that was used in /etc/netmasks
/*	 * in SunOS 4.x, try to accept input addresses
/*	 * with fewer than four octets by setting the "missing"
/*	 * octets to 0
/*	 */
/*	strcpy(input_work_buffer, ip_addr);
/*	traverse = input_work_buffer;
/*	while (c = *(traverse++)) {
/*		if (c == '.')
/*			++dot_count;
/*	}
/*	if (dot_count == 3)
/*		/* ok as is */;
/*	else if (dot_count == 2)
/*		strcat(input_work_buffer, ".0");
/*	else if (dot_count == 1)
/*		strcat(input_work_buffer, ".0.0");
/*	else if (dot_count == 0)
/*		strcat(input_work_buffer, ".0.0.0");
/*	else
/*		return(NULL);

/*	/*
/*	 * convert ASCII->binary, then convert back binary->ASCII
/*	 * the real point is to use a "standard" system routine 
/*	 * [inet_network()] to isolate the network part of the IP address
/*	 */
/*	if ((ia.s_addr = inet_network(input_work_buffer)) == -1)
/*		return (NULL);
/*	reshown = inet_ntoa(ia);
/*	if (*reshown == '0') {
/*		/* convert possible error return to a more usable form */
/*		*reshown = '\0';
/*		return (NULL);
/*	}
/*	/*
/*	 * malloc() the returned string into dynamic memory to be 
/*	 * absolutely sure that repeated calls to this routine 
/*	 * don't overwrite previously returned results
/*	 */
/*	reshown = strdup(reshown);
/*	return(reshown);
/*}
 */
