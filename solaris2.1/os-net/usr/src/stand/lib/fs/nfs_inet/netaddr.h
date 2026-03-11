/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _NETADDR_H
#define	_NETADDR_H

#pragma ident	"@(#)netaddr.h	1.10	92/07/14 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * enumerated types for use by netaddr.c and functions that call it's
 * functions.
 */
enum netaddr_type {
	SOURCE = 0,	/* our address */
	DESTIN = 1	/* our destination's address */
};

/*
 * Maximum size of a ethernet packet according to ethernet protocol
 * is 1536 bytes, which includes the ethernet header.
 */
#define	MAX_PKT_SIZE	1536	/* ethernet pkt maximum data size. */

#ifdef	__cplusplus
}
#endif

#endif /* _NETADDR_H */
