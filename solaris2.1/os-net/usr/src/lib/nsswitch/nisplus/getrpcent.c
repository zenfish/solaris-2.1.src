/*
 *	getrpcent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getrpcent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getrpcbyname   = nisplus_getrpcbyname
#pragma weak _getrpcbynumber = nisplus_getrpcbynumber
#pragma weak _getrpcent      = nisplus_getrpcent
#pragma weak _setrpcent      = nisplus_setrpcent
#pragma weak _endrpcent      = nisplus_endrpcent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getrpcbyname   nisplus_getrpcbyname
#define _getrpcbynumber nisplus_getrpcbynumber
#define _getrpcent      nisplus_getrpcent
#define _setrpcent      nisplus_setrpcent
#define _endrpcent      nisplus_endrpcent

#include <string.h>
#include <netdb.h>
#include <rpc/rpcent.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

static struct rpcent *interpret_rpc();

void _setrpcent();
void _endrpcent();

static struct rpcdata {
	int	stayopen;
	nis_libcinfo	ni;
	char	*rpc_aliases[MAXALIASES+1];
	char	namebuf[BUFSIZ];	/* BUFSIZ made more sense in the */
					/*   file-based version, but...  */
	struct	rpcent rpc;
} *rpcdata, *_rpcdata();

static struct rpcdata *
_rpcdata()
{
	register struct rpcdata *d = rpcdata;

	if (d == 0) {
		d = (struct rpcdata *)calloc(1, sizeof (struct rpcdata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_RPC_RDN) == 0) {
			free(d);
			return 0;
		}
		rpcdata = d;
	}
	return d;
}

struct rpcent *
_getrpcbynumber(errp, rpc)
	int *errp;
	int rpc;
{
	struct rpcdata *d = _rpcdata();
	struct rpcent  *e = 0;
	nis_result	 *r;
	char		 astr[12];

	sprintf(astr, "%d", rpc);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setrpcent(errp, 0);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_RPC_TAG_NUMBER, astr, strlen(astr) + 1);
	e = interpret_rpc(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

struct rpcent *
_getrpcbyname(errp, name)
	int *errp;
	char *name;
{
	struct rpcdata *d = _rpcdata();
	struct rpcent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setrpcent(errp, 0);
	if (*errp == __NSW_UNAVAIL) {	/* ==== see getrpcbynumber above */
		return 0;
	}
	r = nisplus_match(&d->ni, NT_RPC_TAG_NAME, name, strlen(name) + 1);
	e = interpret_rpc(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

void
_setrpcent(errp, stayopen)
	int *errp;
	int stayopen;
{
	/* the stayopen arg is not really used here */
	struct rpcdata *d = _rpcdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen |= stayopen;
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endrpcent(errp)
	int *errp;
{
	struct rpcdata *d = _rpcdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen = 0;
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct rpcent *
_getrpcent(errp)
	int *errp;
{
	struct rpcdata *d = _rpcdata();
	struct rpcent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_rpc(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
}

static struct rpcent *
interpret_rpc(errp, d, r)
	int		*errp;
	struct rpcdata *d;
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
	d->rpc.r_name   = 0;
	d->rpc.r_number = 0;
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
		    obj->EN_data.en_cols.en_cols_len < NT_RPC_COL) {
			/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
			continue;
		}
		ecol = obj->EN_data.en_cols.en_cols_val;

		/* Canonical name: */
		EC_SET(ecol, NT_RPC_NDX_CNAME, len, val);
		if (d->rpc.r_name == 0) {
			if (len > 1 && p + len <= endbuf) {
				d->rpc.r_name = p;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* ==== else cname is bogus; should complain? */
		}
		/*
		 * ... else could check that all cnames are the same, but what
		 *     would we do if they were not?
		 */

		/* Aliases of RPC program name: */
		EC_SET(ecol, NT_RPC_NDX_NAME, len, val);
		if (nnames < MAXALIASES &&
		    p + len <= endbuf &&
		    (d->rpc.r_name==0 || strcmp(d->rpc.r_name, val) != 0)){
			int i;
			for (i = 0; i < nnames; i++) {
				if (strcmp(d->rpc_aliases[i], val) == 0) {
					break;
				}
			}
			if (i >= nnames) {
				d->rpc_aliases[nnames] = p;
				++nnames;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* else we've already seen this alias */
		}

		/* RPC program number: */
		EC_SET(ecol, NT_RPC_NDX_NUMBER, len, val);
		if (len > 0) {
			val[len - 1] = 0;	/* Kiddie-proofing */
			d->rpc.r_number = atoi(val);
			/* ==== ^^^ maybe should user strtol to syntax-check */
		}
	}
	d->rpc_aliases[nnames] = 0;

	d->rpc.r_aliases  = d->rpc_aliases;

	if (d->rpc.r_name != 0 && d->rpc.r_number != 0) {
			   /* ==== ^^^^^^^^^^^^^^^^^^^ Reasonable test? */
		*errp = __NSW_SUCCESS;
		return &d->rpc;
	} else {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getrpcent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
}
