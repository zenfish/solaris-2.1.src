/*
 *	gethostent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)gethostent.c	1.7	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _gethostbyname = nisplus_gethostbyname
#pragma weak _gethostbyaddr = nisplus_gethostbyaddr
#pragma weak _gethostent    = nisplus_gethostent
#pragma weak _sethostent    = nisplus_sethostent
#pragma weak _endhostent    = nisplus_endhostent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _gethostbyname nisplus_gethostbyname
#define _gethostbyaddr nisplus_gethostbyaddr
#define _gethostent    nisplus_gethostent
#define _sethostent    nisplus_sethostent
#define _endhostent    nisplus_endhostent

#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

/*
 * This is the NIS+ backend for gethostbyname() et al.  The backends do not
 *   deal with h_errno or the error codes defined in <netdb.h>; rather, they
 *   return nsswitch error-codes, and the frontend does the appropriate
 *   conversion and writing into h_errno.
 */

static struct hostent *interpret_host();

void _sethostent();
void _endhostent();

typedef u_long iphaddr;

static struct hostdata {
	int	stayopen;
	nis_libcinfo	ni;
	char	*host_aliases[MAXALIASES+1];
	iphaddr	hostaddrs[MAXADDRS];
	char	*addr_list[MAXADDRS+1];
	char	namebuf[BUFSIZ];	/* BUFSIZ made more sense in the */
					/*   file-based version, but...  */
	struct	hostent host;
} *hostdata, *_hostdata();

static struct hostdata *
_hostdata()
{
	register struct hostdata *d = hostdata;

	if (d == 0) {
		d = (struct hostdata *)calloc(1, sizeof (struct hostdata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_HOST_RDN) == 0) {
			free(d);
			return 0;
		}
		hostdata = d;
	}
	return d;
}

struct hostent *
_gethostbyaddr(errp, addr, len, type)
	int *errp;
	char *addr;
	int len;
	int type;
{
	struct hostdata *d = _hostdata();
	struct hostent  *e = 0;
	nis_result	*r;
	char		*astr;

	astr = inet_ntoa(*(struct in_addr *)addr);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_sethostent(errp, 0);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_HOST_TAG_ADDR, astr, strlen(astr) + 1);
	e = interpret_host(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

struct hostent *
_gethostbyname(errp, name)
	int *errp;
	char *name;
{
	struct hostdata *d = _hostdata();
	struct hostent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_sethostent(errp, 0);
	if (*errp == __NSW_UNAVAIL) {	/* ==== see gethostbyaddr above */
		return 0;
	}
#ifdef NO_SEARCH
	r = nisplus_match(&d->ni, NT_HOST_TAG_NAME, name, strlen(name) + 1);
#else
	r = nisplus_search(NT_HOST_TAG_NAME, NT_HOST_RDN, name);
#endif NO_SEARCH
	e = interpret_host(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

void
_sethostent(errp, stayopen)
	int *errp;
	int stayopen;
{
	/* the stayopen arg is not really used here */
	struct hostdata *d = _hostdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen |= stayopen;
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endhostent(errp)
	int *errp;
{
	struct hostdata *d = _hostdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen = 0;
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct hostent *
_gethostent(errp)
	int *errp;
{
	struct hostdata *d = _hostdata();
	struct hostent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_host(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
}

static struct hostent *
interpret_host(errp, d, r)
	int		*errp;
	struct hostdata *d;
	nis_result	*r;
{
	nis_object	*obj;
	int		nobj;
	int		naddrs;
	int		nnames;
	char		*p;
	char		*endbuf;

	if (d == 0 || r == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	*errp = table_error_to_switch(NIS_RES_STATUS(r));
	if (*errp != __NSW_SUCCESS) {
		return 0;
	}

	obj  = NIS_RES_OBJECT(r);
	nobj = NIS_RES_NUMOBJ(r);

	if (nobj == 0) {
		/* NIS+ must be curdled, no? */
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	nnames = 0;
	naddrs = 0;
	d->host.h_name = 0;
	p = d->namebuf;
	endbuf = p + sizeof(d->namebuf);
	
	for ( ; nobj > 0 ; obj++, nobj-- ) {
		struct entry_col *ecol;
		char *val;
		int   len;

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

		if (obj->zo_data.zo_type != ENTRY_OBJ ||
		    /* ==== should check entry type? */
		    obj->EN_data.en_cols.en_cols_len < NT_HOST_COL) {
			/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
			continue;
		}
		ecol = obj->EN_data.en_cols.en_cols_val;

		/* Canonical name: */
		EC_SET(ecol, NT_HOST_NDX_CNAME, len, val);
		if (d->host.h_name == 0) {
			if (len > 1 && p + len <= endbuf) {
				d->host.h_name = p;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* ==== else cname is bogus; should complain? */
		}
		/*
		 * ... else could check that all cnames are the same, but what
		 *     would we do if they were not?
		 */

		/* Hostname aliases: */
		EC_SET(ecol, NT_HOST_NDX_NAME, len, val);
		if (nnames < MAXALIASES &&
		    p + len <= endbuf &&
		    (d->host.h_name==0 || strcmp(d->host.h_name, val) != 0)) {
			int i;
			for (i = 0; i < nnames; i++) {
				if (strcmp(d->host_aliases[i], val) == 0) {
					break;
				}
			}
			if (i >= nnames) {
				d->host_aliases[nnames] = p;
				++nnames;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* else we've already seen this alias */
		}

		/* Addresses: */
		EC_SET(ecol, NT_HOST_NDX_ADDR, len, val);
		if (len > 0 && naddrs < MAXADDRS) {
			iphaddr addr;
			int i;

			val[len - 1] = 0;	/* Kiddie-proofing */
			addr = inet_addr(val);
			for (i = 0; i < naddrs; i++) {
				if (d->hostaddrs[i] == addr) {
					break;
				}
			}
			if (i >= naddrs && addr != -1) {
				d->hostaddrs[naddrs] = addr;
				d->addr_list[naddrs] =
					(char *) &d->hostaddrs[naddrs];
				++naddrs;
			} /* else we've already seen this address */
		}
	}
	d->host_aliases[nnames] = 0;
	d->addr_list   [naddrs] = 0;

	d->host.h_aliases  = d->host_aliases;
	d->host.h_addrtype = AF_INET;
	d->host.h_length   = sizeof(iphaddr);
	d->host.h_addr_list= d->addr_list;

	if (d->host.h_name != 0 && naddrs > 0) {
		*errp = __NSW_SUCCESS;
		return &d->host;
	} else {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing gethostent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
}
