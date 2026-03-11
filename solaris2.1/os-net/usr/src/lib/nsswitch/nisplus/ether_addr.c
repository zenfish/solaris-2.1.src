/*
 *	ether_addr.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)ether_addr.c	1.4	92/07/14 SMI"

/*
 * All routines necessary to deal with the ethers NIS maps.  The maps
 * contain mapping between 48 bit ethernet addresses and their corresponding
 * hosts name.  The addresses have an ascii representation of the form
 * "x:x:x:x:x:x" where x is a hex number between 0x00 and 0xff;  the
 * bytes are always in network order.
 */

#ifdef UNDEF	/* ==== */
#include <stdio.h>
#endif UNDEF
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#ifdef UNDEF
#include <net/if_arp.h>
#endif UNDEF
#include <netinet/if_ether.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

#ifndef PIC
#define _ether_hostton nisplus_ether_hostton
#define _ether_ntohost nisplus_ether_ntohost
#endif

static struct etherdata {	/* The degenerate case... */
	nis_libcinfo	ni;
} *etherdata, *_etherdata();

static struct etherdata *
_etherdata()
{
	register struct etherdata *d = etherdata;

	if (d == 0) {
		d = (struct etherdata *)calloc(1, sizeof (struct etherdata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_ETHER_RDN) == 0) {
			free(d);
			return 0;
		}
		etherdata = d;
	}
	return d;
}

static char *ether_ntoa();
static int  interpret_ether();

/*
 * Given a host's name, this routine returns its 48 bit ethernet address.
 * Returns zero if successful, non-zero otherwise.
 */
_ether_hostton(errp, host, e)
	int *errp;
	char *host;		/* function input */
	ether_addr_t e;	/* function output */
{
	struct etherdata *d = _etherdata();
	nis_result	 *r;
	int		 status;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return -1;
	}

	if (*errp == __NSW_UNAVAIL) {
		return -1;
	}
	r = nisplus_match(&d->ni, NT_ETHER_TAG_NAME, host, strlen(host) + 1);
	status = interpret_ether(errp, d, r, 0, e);
	if (r != 0) {
		nis_freeresult(r);
	}
	return status;
}

/*
 * Given a 48 bit ethernet address, this routine returns its host name.
 * Returns zero if successful, non-zero otherwise.
 */
_ether_ntohost(errp, host, e)
	int *errp;
	char *host;		/* function output */
	ether_addr_t e;	/* function input */
{
	struct etherdata *d = _etherdata();
	nis_result	*r;
	char		*astr;
	int		status;

	astr = ether_ntoa(e);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return -1;
	}

	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return -1;
	}

	r = nisplus_match(&d->ni, NT_ETHER_TAG_ADDR, astr, strlen(astr) + 1);
	status = interpret_ether(errp, d, r, host, 0);
	if (r != 0) {
		nis_freeresult(r);
	}
	return status;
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

static int
interpret_ether(errp, d, r, host, e)
	int		*errp;
	struct etherdata *d;
	nis_result	*r;
	char		*host;
	ether_addr_t	e;
{
	nis_object	*obj;
	int		nobj;
	struct entry_col *ecol;
	char		*val;
	int		len;

	if (d == 0 || r == 0) {
		*errp = __NSW_UNAVAIL;
		return -1;
	}
	*errp = table_error_to_switch(NIS_RES_STATUS(r));
	if (*errp != __NSW_SUCCESS) {
		return -1;
	}

	obj  = NIS_RES_OBJECT(r);
	nobj = NIS_RES_NUMOBJ(r);

	if (nobj == 0) {
		/* NIS+ must be curdled, no? */
		*errp = __NSW_UNAVAIL;
		return -1;
	}

	/* ==== If we got multiple objects back, blithely ignore extras */

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

	if (obj->zo_data.zo_type != ENTRY_OBJ ||
	    /* ==== should check entry type? */
	    obj->EN_data.en_cols.en_cols_len < NT_ETHER_COL) {
		/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
		*errp = __NSW_NOTFOUND;
		return -1;
	}
	ecol = obj->EN_data.en_cols.en_cols_val;

	if (host != 0) {
		EC_SET(ecol, NT_ETHER_NDX_NAME, len, val);
		if (len < 2) {
			/* ==== Entry is probably bogus, but let's return */
			/*	success and zero-length name		  */
			*host = 0;
		} else {
			val[len - 1] = 0;
			memcpy(host, val, len);
		}
	}
	if (e != 0) {
		register int i;
		unsigned int t[6];

		EC_SET(ecol, NT_ETHER_NDX_ADDR, len, val);

		if (len < 2) {
			*errp = __NSW_NOTFOUND;
			return -1;
		}
		val[len - 1] = 0;

		i = sscanf(val, " %x:%x:%x:%x:%x:%x",
			   &t[0], &t[1], &t[2], &t[3], &t[4], &t[5]);
		if (i != 6) {
			*errp = __NSW_NOTFOUND;
			return (6 - i);
		}
		for (i = 0; i < 6; i++) {
			e[i] = (u_char) t[i];
		}
	}
	return 0;
}
