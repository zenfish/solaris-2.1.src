/*
 *	getpwnam.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getpwnam.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getpwnam = nisplus_getpwnam
#pragma weak _getpwuid = nisplus_getpwuid
#pragma weak _getpwent = nisplus_getpwent
#pragma weak _setpwent = nisplus_setpwent
#pragma weak _endpwent = nisplus_endpwent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getpwnam nisplus_getpwnam
#define _getpwuid nisplus_getpwuid
#define _getpwent nisplus_getpwent
#define _setpwent nisplus_setpwent
#define _endpwent nisplus_endpwent

#include <sys/types.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

static struct _pwjunk {
	nis_libcinfo ni;
	struct passwd _interppasswd;
	char _interpline[BUFSIZ+1];	/* BUFSIZ made more sense in the */
					/*   file-based version, but...  */
} *pwjunk, *_pwjunk();

static struct passwd *interpret_passwd();

void _setpwent();
void _endpwent();

static struct _pwjunk *
_pwjunk()
{
	struct _pwjunk *d = pwjunk;

	if (d == 0) {
		d = (struct _pwjunk *)calloc(1, sizeof (*d));
		if (d == 0) {
			return (0);
		}
		if (nis_libcinfo_init(&d->ni, NT_PW_RDN) == 0) {
			free(d);
			return 0;
		}
		pwjunk = d;
	}
	return d;
}

struct passwd *
_getpwnam(errp, name)
	int *errp;
	char *name;
{
	struct _pwjunk	*d = _pwjunk();
	struct	passwd	*e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setpwent(errp);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_PW_TAG_NAME, name, strlen(name) + 1);
	e = interpret_passwd(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== _endent(errp)? */
	return e;
}

struct passwd *
_getpwuid(errp, uid)
	int *errp;
	uid_t uid;
{
	struct _pwjunk	*d = _pwjunk();
	struct	passwd	*e;
	nis_result	*r;
	char	uidstr[20];

	(void) sprintf(uidstr, "%d", uid);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	
	_setpwent(errp);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_PW_TAG_UID, uidstr, strlen(uidstr) + 1);
	e = interpret_passwd(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== _endent(errp)? */
	return e;
}

void
_setpwent(errp)
	int *errp;
{
	struct _pwjunk	*d = _pwjunk();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endpwent(errp)
	int *errp;
{
	struct _pwjunk	*d = _pwjunk();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct passwd *
_getpwent(errp)
	int *errp;
{
	struct _pwjunk	*d = _pwjunk();
	struct passwd	*e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_passwd(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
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

static struct passwd *
interpret_passwd(errp, d, r)
	int		*errp;
	struct _pwjunk	*d;
	nis_result	*r;
{
	int		nobj;
	nis_object	*obj;
	struct entry_col *ecol;
	char 		*val;
	int		len;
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
	/* nobj > 1 would be pretty fishy too, but we'll just use one entry */

	p = d->_interpline;
	endbuf = p + sizeof(d->_interpline);

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

	if (obj->zo_data.zo_type != ENTRY_OBJ ||
	    /* ==== should check entry type? */
	    obj->EN_data.en_cols.en_cols_len < NT_PW_COL) {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getpwent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
	ecol = obj->EN_data.en_cols.en_cols_val;

	/* User: */
	EC_SET(ecol, NT_PW_NDX_NAME, len, val);
	d->_interppasswd.pw_name = copyit(len, val, &p, endbuf);
	
	EC_SET(ecol, NT_PW_NDX_UID, len, val);
	if (len == 0) {
		d->_interppasswd.pw_uid = -1;
	} else {
		char *endnum;
		val[len - 1] = 0;	/* Kiddie-proofing */
		d->_interppasswd.pw_uid = strtol(val, &endnum, 10);
		if (*endnum != 0) {
			d->_interppasswd.pw_uid = -1;
		}
	}

	EC_SET(ecol, NT_PW_NDX_PASSWD, len, val);
	d->_interppasswd.pw_passwd = copyit(len, val, &p, endbuf);

	EC_SET(ecol, NT_PW_NDX_GID, len, val);
	if (len == 0) {
		d->_interppasswd.pw_gid = -1;
	} else {
		char *endnum;
		val[len - 1] = 0;	/* Kiddie-proofing */
		d->_interppasswd.pw_gid = strtol(val, &endnum, 10);
		if (*endnum != 0) {
			d->_interppasswd.pw_gid = -1;
		}
	}

	d->_interppasswd.pw_age = "";	/* ===== should do something real? */
	d->_interppasswd.pw_comment = "";

	EC_SET(ecol, NT_PW_NDX_GCOS, len, val);
	d->_interppasswd.pw_gecos = copyit(len, val, &p, endbuf);
	
	EC_SET(ecol, NT_PW_NDX_HOME, len, val);
	d->_interppasswd.pw_dir = copyit(len, val, &p, endbuf);
	
	EC_SET(ecol, NT_PW_NDX_SHELL, len, val);
	d->_interppasswd.pw_shell = copyit(len, val, &p, endbuf);
	
	if (d->_interppasswd.pw_uid == -1 || d->_interppasswd.pw_gid == -1) {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getpwent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	} else {
		*errp = __NSW_SUCCESS;
		return &d->_interppasswd;
	}
}
