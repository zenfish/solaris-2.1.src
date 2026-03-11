/*
 *	getspent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getspent.c	1.5	92/07/14 SMI"

/*
 * nisplus/getspent.c: implementations of getspnam(), getspent(), setspent(),
 *   endspent() for NIS+.  We keep the shadow information in a column
 *   ("shadow") of the same table that stores vanilla passwd information.
 */

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getspnam = nisplus_getspnam
#pragma weak _getspent = nisplus_getspent
#pragma weak _setspent = nisplus_setspent
#pragma weak _endspent = nisplus_endspent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getspnam nisplus_getspnam
#define _getspent nisplus_getspent
#define _setspent nisplus_setspent
#define _endspent nisplus_endspent

#include <shadow.h>
#include <nsswitch.h>
#include "boundary.h"
#include "nisplus_common.h"
#include "nisplus_tables.h"

struct _spjunk {
	nis_libcinfo ni;
	struct spwd interpshadow;
	char interpline[BUFSIZ+1];
} *__spjunk;

static struct spwd *interpret_shadow();

void _setspent();
void _endspent();

static struct _spjunk *
_spjunk()
{
	struct _spjunk	*d = __spjunk;

	if (d == 0) {
		d = (struct _spjunk *)calloc(1, sizeof (*__spjunk));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_PW_RDN) == 0) {
			free(d);
			return 0;
		}
		__spjunk = d;
	}
	return d;
}

static struct spwd *
match_with_euid(errp, d, func, funcarg)
	int		*errp;
	struct _spjunk	*d;
	bool_t		(*func)(int *errp, struct _spjunk *,
				void *funcarg, uid_t *uidp, struct spwd **);
	void		*funcarg;
{
	struct spwd	*res = 0;
	uid_t		uid;
	uid_t		save_euid;

	save_euid = geteuid();
	if ((*func)(errp, d, funcarg, &uid, &res) && res != 0 &&
	    res->sp_pwdp != 0 && strcmp(res->sp_pwdp, "*NP*") == 0 &&
	    uid != (save_euid = geteuid())) {
		/*
		 * passwd.org_dir may have its access rights set up so that
		 *   the passwd field can only be read by the user whom
		 *   the entry describes, so we temporarily become that user.
		 */
		struct spwd	*res2 = 0;
		uid_t		uid2;
		extern seteuid(uid_t);

		(void) seteuid(uid);	/* If it doesn't work, tough */
		if ((*func)(errp, d, funcarg, &uid2, &res2)) {
			res = res2;
		} /* Else hope piously that *res wasn't clobbered */
		(void) seteuid(save_euid);
	}
	return (res);
}

static bool_t
getbyname(errp, d, arg, uidp, respp)
	int		*errp;
	struct _spjunk	*d;
	void		*arg;
	uid_t		*uidp;
	struct spwd	**respp;
{
	char	 	*name = (char *)arg;
	struct spwd	*e;
	nis_result	*r;
	nis_object	*obj;
	struct entry_col *ecol;
	char		*val;
	int		len;
	char		*endnum;
	
	*errp = __NSW_NOTFOUND;
	r = nisplus_match(&d->ni, NT_PW_TAG_NAME, name, strlen(name) + 1);
	if (r == 0 ||
	    (NIS_RES_STATUS(r) != NIS_SUCCESS &&
	     NIS_RES_STATUS(r) != NIS_S_SUCCESS) ||
	    NIS_RES_NUMOBJ(r) != 1) {
		return (FALSE);
	}
	obj = NIS_RES_OBJECT(r);
	if (obj->zo_data.zo_type != ENTRY_OBJ ||
	    obj->EN_data.en_cols.en_cols_len < NT_PW_COL) {
		nis_freeresult(r);
		return (FALSE);
	}

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

	ecol = obj->EN_data.en_cols.en_cols_val;

	EC_SET(ecol, NT_PW_NDX_UID, len, val);
	if (len == 0) {
		nis_freeresult(r);
		return (FALSE);
	}
	val[len - 1] = 0;	/* Kiddie-proofing */
	*uidp = strtol(val, &endnum, 10);
	if (*endnum != 0) {
		nis_freeresult(r);
		return (FALSE);
	}
	e = interpret_shadow(errp, d, r);
	if (e == 0) {
		nis_freeresult(r);
		return (FALSE);
	}
	*errp = __NSW_SUCCESS;
	*respp = e;
	nis_freeresult(r);
	return (TRUE);
}

struct spwd *
_getspnam(errp, name)
	int *errp;
	char *name;
{
	struct _spjunk	*d = _spjunk();
	struct	spwd	*e;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setspent(errp);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	e = match_with_euid(errp, d, getbyname, name);
	/* ==== _endent(errp)? */
	return e;
}

void
_setspent(errp)
	int *errp;
{
	struct _spjunk	*d = _spjunk();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endspent(errp)
	int *errp;
{
	struct _spjunk *d = _spjunk();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct spwd *
_getspent(errp)
	int *errp;
{
	struct _spjunk	*d = _spjunk();
	struct spwd	*e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_shadow(errp, d, r);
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

static struct spwd *
interpret_shadow(errp, d, r)
	int		*errp;
	struct _spjunk	*d;
	nis_result	*r;
{
	int		nobj;
	nis_object	*obj;
	struct entry_col *ecol;

	char 		*val;
	int		len;
	char		*p;
	char		*endbuf;
	char		*end;
	long		x;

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
	    obj->EN_data.en_cols.en_cols_len < NT_PW_COL) {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getspent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
	ecol = obj->EN_data.en_cols.en_cols_val;

	/* User: */
	EC_SET(ecol, NT_PW_NDX_NAME, len, val);
	d->interpshadow.sp_namp = copyit(len, val, &p, endbuf);
	
	EC_SET(ecol, NT_PW_NDX_PASSWD, len, val);
	d->interpshadow.sp_pwdp = copyit(len, val, &p, endbuf);
	
	EC_SET(ecol, NT_PW_NDX_SHADOW, len, val);
	p = val;

	/* Default values: */
	d->interpshadow.sp_lstchg = -1;
	d->interpshadow.sp_min = -1;
	d->interpshadow.sp_max = -1;
	d->interpshadow.sp_warn = -1;
	d->interpshadow.sp_inact = -1;
	d->interpshadow.sp_expire = -1;
	d->interpshadow.sp_flag = 0;

	if (len == 0 || *p == '\0') {
		*errp = __NSW_SUCCESS;
		return (&d->interpshadow);
	}

	*errp = __NSW_NOTFOUND;		/* ==== ? */

	x = strtol(p, &end, 10);
	if (*end != ':') {
		/* check for extraneous characters */
		return (NULL);		/* === Overly severe? */
	}
	if (end != p) {
		d->interpshadow.sp_lstchg = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		d->interpshadow.sp_min = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':' && *end != '\0') {
		return (NULL);
	}
	if (end != p) {
		d->interpshadow.sp_max = x;
	}
	/* allow the same old formats that the /etc/shadow code does */
	if (*end == '\0') {
		*errp = __NSW_SUCCESS;
		return (&d->interpshadow);
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		d->interpshadow.sp_warn = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		d->interpshadow.sp_inact = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		d->interpshadow.sp_expire = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != '\0' && *end != ':') {
		/* ====     ^^^^^^^^^^^ Is this leniency worthwhile? */
		return (NULL);
	}
	if (end != p) {
		d->interpshadow.sp_flag = x;
	}

	*errp = __NSW_SUCCESS;
	return (&d->interpshadow);
}
