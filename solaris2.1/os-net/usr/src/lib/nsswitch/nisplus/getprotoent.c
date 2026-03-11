/*
 *	getprotoent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getprotoent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getprotobyname   = nisplus_getprotobyname
#pragma weak _getprotobynumber = nisplus_getprotobynumber
#pragma weak _getprotoent      = nisplus_getprotoent
#pragma weak _setprotoent      = nisplus_setprotoent
#pragma weak _endprotoent      = nisplus_endprotoent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getprotobyname	  nisplus_getprotobyname
#define _getprotobynumber nisplus_getprotobynumber
#define _getprotoent	  nisplus_getprotoent
#define _setprotoent	  nisplus_setprotoent
#define _endprotoent	  nisplus_endprotoent

#include <string.h>
#include <netdb.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

static struct protoent *interpret_proto();

void _setprotoent();
void _endprotoent();

static struct protodata {
	int	stayopen;
	nis_libcinfo	ni;
	char	*proto_aliases[MAXALIASES+1];
	char	namebuf[BUFSIZ];	/* BUFSIZ made more sense in the */
					/*   file-based version, but...  */
	struct	protoent proto;
} *protodata, *_protodata();

static struct protodata *
_protodata()
{
	register struct protodata *d = protodata;

	if (d == 0) {
		d = (struct protodata *)calloc(1, sizeof (struct protodata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_PROTO_RDN) == 0) {
			free(d);
			return 0;
		}
		protodata = d;
	}
	return d;
}

struct protoent *
_getprotobynumber(errp, proto)
	int *errp;
	int proto;
{
	struct protodata *d = _protodata();
	struct protoent  *e = 0;
	nis_result	 *r;
	char		 astr[12];

	sprintf(astr, "%d", proto);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setprotoent(errp, 0);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_PROTO_TAG_NUMBER, astr, strlen(astr) + 1);
	e = interpret_proto(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

struct protoent *
_getprotobyname(errp, name)
	int *errp;
	char *name;
{
	struct protodata *d = _protodata();
	struct protoent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setprotoent(errp, 0);
	if (*errp == __NSW_UNAVAIL) {	/* ==== see getprotobynumber above */
		return 0;
	}
	r = nisplus_match(&d->ni, NT_PROTO_TAG_NAME, name, strlen(name) + 1);
	e = interpret_proto(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

void
_setprotoent(errp, stayopen)
	int *errp;
	int stayopen;
{
	/* the stayopen arg is not really used here */
	struct protodata *d = _protodata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen |= stayopen;
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endprotoent(errp)
	int *errp;
{
	struct protodata *d = _protodata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen = 0;
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct protoent *
_getprotoent(errp)
	int *errp;
{
	struct protodata *d = _protodata();
	struct protoent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_proto(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
}

static struct protoent *
interpret_proto(errp, d, r)
	int		*errp;
	struct protodata *d;
	nis_result	*r;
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
	d->proto.p_name  = 0;
	d->proto.p_proto = 0;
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
		    obj->EN_data.en_cols.en_cols_len < NT_PROTO_COL) {
			/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
			continue;
		}
		ecol = obj->EN_data.en_cols.en_cols_val;

		/* Canonical name: */
		EC_SET(ecol, NT_PROTO_NDX_CNAME, len, val);
		if (d->proto.p_name == 0) {
			if (len > 1 && p + len <= endbuf) {
				d->proto.p_name = p;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* ==== else cname is bogus; should complain? */
		}
		/*
		 * ... else could check that all cnames are the same, but what
		 *     would we do if they were not?
		 */

		/* Protocol aliases: */
		EC_SET(ecol, NT_PROTO_NDX_NAME, len, val);
		if (nnames < MAXALIASES &&
		    p + len <= endbuf &&
		    (d->proto.p_name==0 || strcmp(d->proto.p_name, val) != 0)){
			int i;
			for (i = 0; i < nnames; i++) {
				if (strcmp(d->proto_aliases[i], val) == 0) {
					break;
				}
			}
			if (i >= nnames) {
				d->proto_aliases[nnames] = p;
				++nnames;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* else we've already seen this alias */
		}

		/* Protocol number: */
		EC_SET(ecol, NT_PROTO_NDX_NUMBER, len, val);
		if (len > 0) {
			val[len - 1] = 0;	/* Kiddie-proofing */
			d->proto.p_proto = atoi(val);
			/* ==== ^^^ maybe should user strtol to syntax-check */
		}
	}
	d->proto_aliases[nnames] = 0;

	d->proto.p_aliases  = d->proto_aliases;

	if (d->proto.p_name != 0) {
		*errp = __NSW_SUCCESS;
		return &d->proto;
	} else {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getprotoent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
}
