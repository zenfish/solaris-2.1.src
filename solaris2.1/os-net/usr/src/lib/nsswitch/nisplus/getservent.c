/*
 *	getservent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getservent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getservbyname	= nisplus_getservbyname
#pragma weak _getservbyport	= nisplus_getservbyport
#pragma weak _getservent	= nisplus_getservent
#pragma weak _setservent	= nisplus_setservent
#pragma weak _endservent	= nisplus_endservent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getservbyname	nisplus_getservbyname
#define _getservbyport	nisplus_getservbyport
#define _getservent	nisplus_getservent
#define _setservent	nisplus_setservent
#define _endservent	nisplus_endservent

#include <string.h>
#include <netdb.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

static struct servent *interpret_serv();

void _setservent();
void _endservent();

static struct servdata {
	int	stayopen;
	nis_libcinfo	ni;
	char	*serv_aliases[MAXALIASES+1];
	char	namebuf[BUFSIZ];	/* BUFSIZ made more sense in the */
					/*   file-based version, but...  */
	struct	servent serv;
} *servdata, *_servdata();

static struct servdata *
_servdata()
{
	register struct servdata *d = servdata;

	if (d == 0) {
		d = (struct servdata *)calloc(1, sizeof (struct servdata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_SERV_RDN) == 0) {
			free(d);
			return 0;
		}
		servdata = d;
	}
	return d;
}

struct servent *
_getservbyport(errp, port, proto)
	int *errp;
	int port;
	char *proto;
{
	struct servdata *d = _servdata();
	struct servent  *e = 0;
	nis_result	 *r;
	char		 astr[12];

	sprintf(astr, "%d", port);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setservent(errp, 0);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_SERV_TAG_PORT, astr, strlen(astr) + 1);
	e = interpret_serv(errp, d, r, proto);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

struct servent *
_getservbyname(errp, name, proto)
	int *errp;
	char *name;
	char *proto;
{
	struct servdata *d = _servdata();
	struct servent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setservent(errp, 0);
	if (*errp == __NSW_UNAVAIL) {	/* ==== see getservbyport above */
		return 0;
	}
	r = nisplus_match(&d->ni, NT_SERV_TAG_NAME, name, strlen(name) + 1);
	e = interpret_serv(errp, d, r, proto);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

void
_setservent(errp, stayopen)
	int *errp;
	int stayopen;
{
	/* the stayopen arg is not really used here */
	struct servdata *d = _servdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen |= stayopen;
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endservent(errp)
	int *errp;
{
	struct servdata *d = _servdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen = 0;
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct servent *
_getservent(errp)
	int *errp;
{
	struct servdata *d = _servdata();
	struct servent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_serv(errp, d, r, (char *)0);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
}

/*
 * interpret_serv() -- turn one or more NIS+ entries into a struct servent.
 *	Note that, in contrast to the interpreters for other tables, this
 *	one has an extra argument:  the protocol ("tcp", "udp", or NULL means
 *	wild-card) in which we're interested.  The protocol should really have
 *	been used as a second index when we did the lookup, but then we'd
 *	have to mangle or duplicate nisplus_match;  instead we take the tidy
 *	but inefficient approach.
 */
static struct servent *
interpret_serv(errp, d, r, proto)
	int		*errp;
	struct servdata *d;
	nis_result	*r;
	char		*proto;
{
	nis_object	*obj;
	int		nobj;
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
	d->serv.s_name  = 0;
	d->serv.s_port  = 0;
	d->serv.s_proto = 0;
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
		    obj->EN_data.en_cols.en_cols_len < NT_SERV_COL) {
			/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
			continue;
		}
		ecol = obj->EN_data.en_cols.en_cols_val;

		EC_SET(ecol, NT_SERV_NDX_PROTO, len, val);
		if (len < 2) {
			/* ==== Bogus entry, no? */
			continue;
		}
		val[len - 1] = 0;	/* Kiddie-proofing */
		if (proto != 0) {
			if (strcmp(proto, val) != 0) {
			/*  ^^^^^^ ==== or would we prefer case-insensitive? */
				continue;
			}
		}
		if (d->serv.s_proto == 0) {
			if (p + len <= endbuf) {
				d->serv.s_proto = p;
				memcpy(p, val, len);
				p += len;
			}
		}
				
		/* Canonical name: */
		EC_SET(ecol, NT_SERV_NDX_CNAME, len, val);
		if (d->serv.s_name == 0) {
			if (len > 1 && p + len <= endbuf) {
				d->serv.s_name = p;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* ==== else cname is bogus; should complain? */
		}
		/*
		 * ... else could check that all cnames are the same, but what
		 *     would we do if they were not?
		 */

		/* Service aliases: */
		EC_SET(ecol, NT_SERV_NDX_NAME, len, val);
		if (nnames < MAXALIASES &&
		    p + len <= endbuf &&
		    (d->serv.s_name==0 || strcmp(d->serv.s_name, val) != 0)){
			int i;
			for (i = 0; i < nnames; i++) {
				if (strcmp(d->serv_aliases[i], val) == 0) {
					break;
				}
			}
			if (i >= nnames) {
				d->serv_aliases[nnames] = p;
				++nnames;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* else we've already seen this alias */
		}

		/* Port number: */
		EC_SET(ecol, NT_SERV_NDX_PORT, len, val);
		if (len > 0) {
			val[len - 1] = 0;	/* Kiddie-proofing */
			d->serv.s_port = atoi(val);
			/* ==== ^^^ maybe should user strtol to syntax-check */
		}
	}
	d->serv_aliases[nnames] = 0;

	d->serv.s_aliases  = d->serv_aliases;

	if (d->serv.s_name != 0 && d->serv.s_port != 0 && d->serv.s_proto != 0) {
		*errp = __NSW_SUCCESS;
		return &d->serv;
	} else {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getservent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
}
