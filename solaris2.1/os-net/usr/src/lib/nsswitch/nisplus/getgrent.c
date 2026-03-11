/*
 *	getgrent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getgrent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getgrgid = nisplus_getgrgid
#pragma weak _getgrnam = nisplus_getgrnam
#pragma weak _getgrent = nisplus_getgrent
#pragma weak _getbymember = nisplus_getbymember
#pragma weak _setgrent = nisplus_setgrent
#pragma weak _endgrent = nisplus_endgrent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getgrgid nisplus_getgrgid
#define _getgrnam nisplus_getgrnam
#define _getgrent nisplus_getgrent
#define	_getbymember nisplus_getbymember
#define _setgrent nisplus_setgrent
#define _endgrent nisplus_endgrent

#include <grp.h>
#include <nsswitch.h>
#include <string.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

/* ==== ?? */
#define	MAXGRP	200

static struct grdata {
	nis_libcinfo ni;
	char	*agr_mem[MAXGRP];
	struct	group interpgp;
	char	interpline[BUFSIZ+1];
} *grdata, *_setgrdata();

static struct group *interpret_group();

struct group *_getgrgid(), *_getgrnam(), *_getgrent();
void _setgrent(), _endgrent();

static struct grdata *
_setgrdata()
{
	struct grdata *d = grdata;

	if (d == 0) { 
		d = (struct grdata *)calloc(1, sizeof (struct grdata));
		if (d == 0)
			return (0);
		if (nis_libcinfo_init(&d->ni, NT_GR_RDN) == 0) {
			free(d);
			return 0;
		}
		grdata = d;
	}
	return d;
}

struct group *
_getgrnam(errp, name)
	int *errp;
	char *name;
{
	struct grdata	*d = _setgrdata();
	struct group	*e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setgrent(errp);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_GR_TAG_NAME, name, strlen(name) + 1);
	e = interpret_group(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== _endent(errp)? */
	return e;
}

struct group *
_getgrgid(errp, gid)
	int *errp;
	int gid;
{
	struct grdata	*d = _setgrdata();
	struct group	*e = 0;
	nis_result	*r;
	char gidstr[20];

	(void) sprintf(gidstr, "%d", gid);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setgrent(errp);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_GR_TAG_GID, gidstr, strlen(gidstr) + 1);
	e = interpret_group(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== _endent(errp)? */
	return e;
}

void
_setgrent(errp)
	int *errp;
{
	struct grdata *d = _setgrdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endgrent(errp)
	int *errp;
{
	struct grdata *d = _setgrdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	nis_cursor_free(&d->ni.cursor);
}

struct group *
_getgrent(errp)
	int *errp;
{
	struct grdata	*d = _setgrdata();
	struct group	*e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_group(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
}

struct memdata {
	int	nsw_err;
	char	*uname;
	size_t	unamelen;
	gid_t	*gid_array;
	int	numgids;
	int	maxgids;
};

#define NEXT	0
#define	DONE	1	/* Stop callback iteration */

static int
gr_cback(objname, obj, g)
	nis_name	objname;
	nis_object	*obj;
	struct memdata	*g;
{
	struct entry_col *ecol;
	char		*val;
	int		len;
	char		*p;
	char		*endp;
	int		i;
	gid_t		gid;

	if (obj->zo_data.zo_type != ENTRY_OBJ ||
	    /* ==== should check entry type? */
	    obj->EN_data.en_cols.en_cols_len < NT_GR_COL) {
		/*
		 * We've found one bad entry, so throw up our hands
		 *   and say that we don't like any of the entries (?!)
		 */
		g->nsw_err = __NSW_NOTFOUND;
		return (DONE);
	}

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

	ecol = obj->EN_data.en_cols.en_cols_val;
	EC_SET(ecol, NT_GR_NDX_MEM, len, val);
	if (len == 0) {
		return (NEXT);
	}
	val[len - 1] = '\0';
	for (p = val;  (p = strstr(p, g->uname)) != 0;  p++) {
		if ((p == val || p[-1] == ',') &&
		    (p[g->unamelen] == ',' || p[g->unamelen] == '\0')) {
			/* Found uname */
			break;
		}
	}
	if (p == 0) {
		return (NEXT);
	}

	EC_SET(ecol, NT_GR_NDX_GID, len, val);
	if (len == 0) {
		return (NEXT);	/* Actually pretty curdled, but not enough */
				/*   for us to abort the callback sequence */
	}
	val[len - 1] = '\0';
	gid = strtol(val, &endp, 10);
	if (*endp != '\0') {
		return (NEXT);	/* Again, somewhat curdled */
	}
	i = g->numgids;
	while (i-- > 0) {
		if (g->gid_array[i] == gid) {
			return (NEXT);	/* We've already got it, presumably */
					/*   from another name service (!?) */
		}
	}
	if (g->numgids < g->maxgids) {
		g->gid_array[g->numgids++] = gid;
		return (NEXT);
	} else {
		return (DONE);	/* Filled up gid_array, so quit iterating */
	}
}

int
_getbymember(errp, uname, gid_array, numgids, maxgids)
	int	*errp;
	char	*uname;
	gid_t	gid_array[];
	int	numgids;
	int	maxgids;
{
	struct grdata	*d = _setgrdata();
	struct memdata	grdata;
	nis_result	*r = 0;

#define	BAD	-1

	/*
	 * ==== Hack-attack version, should be rewritten ====
	 *
	 * Eventually we should
	 *
	 *    (1) Use the gidlist in [auth_type=LOCAL]cred.org_dir entries
	 *	  (but right now, 29-Apr-92, nisaddcred doesn't put the
	 *	   right values in there),
	 *
	 *    (2) Failing that, use callbacks to dump group.org_dir
	 *	  (but, until we get an MT server, callbacks make the server
	 *	   do a fork(), so they're hideously expensive).
	 *
	 * So, for now, we'll do a nis_list that brings back all the bits in
	 * a rather large reply (do *not* USE_DGRAM), which will do interesting
	 * things to the memory use of any process that calls initgroups().
	 * So be it.
	 */

	extern nis_result *__nis_list_localcb(nis_name, u_long,
					      int (*)(), void *);

	if (strcmp(uname, "root") == 0) {
		/*
		 * Assume that "root" can only sensibly be in /etc/group,
		 *   not in NIS or NIS+
		 * If we don't do this, a hung name-service may cause
		 *   a root login or su to hang.
		 */
		*errp = __NSW_SUCCESS;
		return (numgids);
	}

	if (d == 0 || d->ni.workable == 0 || d->ni.table_name == 0) {
		*errp = __NSW_UNAVAIL;
		return (BAD);
	}
	
	grdata.nsw_err	= __NSW_SUCCESS;
	grdata.uname	= uname;
	grdata.unamelen	= strlen(uname);
	grdata.gid_array= gid_array;
	grdata.numgids	= numgids;
	grdata.maxgids	= maxgids;
	
	r = __nis_list_localcb(d->ni.table_name,
			       FOLLOW_LINKS | FOLLOW_PATH | ALL_RESULTS,
			       gr_cback, &grdata);
	if (r == 0) {
		*errp = __NSW_UNAVAIL;
		return (BAD);
	}
	
	*errp = table_error_to_switch(NIS_RES_STATUS(r));
	nis_freeresult(r);
	return (*errp == __NSW_SUCCESS ? grdata.numgids : BAD);
}

/* ==== A fine candidate for an inlining compiler */
static char *
copyit(len, val, bufptr, limit)
	int   len;
	char *val;
	char **bufptr;
	char *limit;
{
	char *p = *bufptr;
	char *q = p;
	
	if (val == 0) {
		val = p;
	}
	if (len == 0) {
		len = 1;
	}
	if (p + len <= limit) {
		memcpy(p, val, len);
		p += len;
		p[-1] = 0;
		*bufptr = p;
		return q;
	} else {
		return "";
	}
}

static char *
grskip(p,c)
        char *p;
        char c;
{
        while(*p && *p != c && *p != '\n') ++p;
        if (*p == '\n')
                *p = '\0';
        else if (*p != '\0')
                *p++ = '\0';
        return(p);
}

static struct group *
interpret_group(errp, d, r)
	int		*errp;
	struct grdata	*d;
	nis_result	*r;
{
	int		nobj;
	nis_object	*obj;
	struct entry_col *ecol;
	char 		*val;
	int		len;
	char		*p;
	char		*endbuf;
	char		**q;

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
	/* nobj > 1 would be pretty fishy too, but we'll just use one entry */

	p = d->interpline;
	endbuf = p + sizeof(d->interpline);

	if (obj->zo_data.zo_type != ENTRY_OBJ ||
	    /* ==== should check entry type? */
	    obj->EN_data.en_cols.en_cols_len < NT_GR_COL) {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getgrent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
	ecol = obj->EN_data.en_cols.en_cols_val;

	/* Group: */
	EC_SET(ecol, NT_GR_NDX_NAME, len, val);
	d->interpgp.gr_name = copyit(len, val, &p, endbuf);

	EC_SET(ecol, NT_GR_NDX_GID, len, val);
	if (len == 0) {
		d->interpgp.gr_gid = -1;
	} else {
		char *endnum;
		val[len - 1] = 0;	/* Kiddie-proofing */
		d->interpgp.gr_gid = strtol(val, &endnum, 10);
		if (*endnum != 0) {
			d->interpgp.gr_gid = -1;
		}
	}

	EC_SET(ecol, NT_GR_NDX_PASSWD, len, val);
	d->interpgp.gr_passwd = copyit(len, val, &p, endbuf);

	/* ====== Should probably use malloc() in order to deal with */
	/*	  arbitrarily large groups.			     */
	EC_SET(ecol, NT_GR_NDX_MEM, len, val);
	d->agr_mem[0] = copyit(len, val, &p, endbuf);

	d->interpgp.gr_mem = q = d->agr_mem;
	/* Now reuse p... */
	p = d->agr_mem[0];
	/*
	 * ==== We probably don't need the '\n' stuff here, nor in grskip()
	 *	above, but it probably doesn't cost that much to keep this
	 *	the same way as the other backends.
	 */
	(void) grskip(p,'\n');
	while(*p){
		if (q < &d->agr_mem[MAXGRP-1])
			*q++ = p;
		p = grskip(p,',');
	}
	*q = NULL;

	if (d->interpgp.gr_gid == -1) {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getgrent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	} else {
		*errp = __NSW_SUCCESS;
		return &d->interpgp;
	}
}
