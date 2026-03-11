/*
 *	getgrent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getgrent.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getgrgid = nis_getgrgid
#pragma weak _getgrnam = nis_getgrnam
#pragma weak _getgrent = nis_getgrent
#pragma weak _getbymember = nis_getbymember
#pragma weak _setgrent = nis_setgrent
#pragma weak _endgrent = nis_endgrent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getgrgid nis_getgrgid
#define _getgrnam nis_getgrnam
#define _getgrent nis_getgrent
#define _getbymember nis_getbymember
#define _setgrent nis_setgrent
#define _endgrent nis_endgrent

#include <stdio.h>
#include <string.h>
#include <grp.h>
#include <rpcsvc/ypclnt.h>
#include <rpcsvc/yp_prot.h>
#include <nsswitch.h>

#define	MAXGRP	200

static struct grdata {
	char	*_domain;
	struct	group _NULLGP;
	char	*_oldyp;
	int	_oldyplen;
	char	*_agr_mem[MAXGRP];
	struct	group _interpgp;
	char	_interpline[BUFSIZ+1];
} *grdata, *_setgrdata();

#define	domain	(_gr->_domain)
#define	NULLGP	(_gr->_NULLGP)
#define	oldyp	(_gr->_oldyp)
#define	oldyplen (_gr->_oldyplen)
#define	agr_mem	(_gr->_agr_mem)
#define	interpgp (_gr->_interpgp)
#define	interpline (_gr->_interpline)

static struct group *interpret();

struct group *_getgrgid(), *_getgrnam(), *_getgrent();
void _setgrent(), _endgrent();

static struct grdata *
_setgrdata()
{
	register struct grdata *_gr = grdata;

	if (_gr == 0) { 
		_gr = (struct grdata *)calloc(1, sizeof (struct grdata));
		if (_gr == 0)
			return (0);
		grdata = _gr;
	}
	if (domain == NULL)
		(void) yp_get_default_domain(&domain);
	return(grdata);
}

struct group *
_getgrgid(errp, gid)
int *errp;
register gid;
{
	register struct grdata *_gr = _setgrdata();
	struct group *gp;
	char line[BUFSIZ+1], gidstr[20];
	int reason;
	char *val;
	int vallen;

	_setgrent(errp);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	sprintf(gidstr, "%d", gid);
	if (reason = yp_match(domain, "group.bygid",
	    gidstr, strlen(gidstr), &val, &vallen)) {
		*errp = switch_err(reason);
#ifdef DEBUG
fprintf(stderr, "getgrgid: reason yp_match failed is %d\n", reason);
#endif
		return NULL;
	}
	gp = interpret(val, vallen);
	free(val);
	if (gp == NULL) {
		*errp = __NSW_NOTFOUND;
		return(NULL);
	}
	_endgrent(errp);
	return gp;
}

struct group *
_getgrnam(errp, name)
int *errp;
register char *name;
{
	register struct grdata *_gr = _setgrdata();
	struct group *gp;
	char line[BUFSIZ+1], *val = NULL;
	int reason, vallen;

	_setgrent(errp);
	if (*errp == __NSW_UNAVAIL)
		return NULL;
	if (reason = yp_match(domain, "group.byname",
	    name, strlen(name), &val, &vallen)) {
#ifdef DEBUG
fprintf(stderr, "getgrnam: reason yp_match failed is %d\n", reason);
#endif
		*errp = switch_err(reason);
		return NULL;
	}
	gp = interpret(val, vallen);
	free(val);
	if (gp == NULL) {
		*errp = __NSW_NOTFOUND;
		return NULL;
	}
	_endgrent(errp);
	return gp;
}

void
_setgrent(errp)
int *errp;
{
	register struct grdata *_gr = _setgrdata();

	if (_gr == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	if (domain == NULL) {
		(void) yp_get_default_domain(&domain);
	}
	if (oldyp)
		free(oldyp);
	oldyp = NULL;
}

struct group *
_getgrent(errp)
int *errp;
{
	register struct grdata *_gr = _setgrdata();
	struct group *gp;
	char *key = NULL, *val = NULL;
	int keylen, vallen, reason;

	if (_gr == 0) {
		*errp = __NSW_UNAVAIL;
		return NULL;
	}
	if (domain == NULL)
		(void) yp_get_default_domain(&domain);
	if (oldyp == NULL) {
		if (reason =  yp_first(domain, "group.byname",
	   		&key, &keylen, &val, &vallen)) {
#ifdef DEBUG
fprintf(stderr, "getgrent: reason yp_first failed is %d\n", reason);
#endif
			if (oldyp)
				free(oldyp);
			oldyp = NULL;
			*errp = switch_err(reason);
			return(NULL);
		}
	} else {
		if (reason = yp_next(domain, "group.byname",
			oldyp, oldyplen, &key, &keylen,
			&val, &vallen)) {
#ifdef DEBUG
fprintf(stderr, "getgrent: reason yp_next failed is %d\n", reason);
#endif
			if (oldyp)
				free(oldyp);
			oldyp = NULL;
			*errp = switch_err(reason);
			return(NULL);
		}
	}
	if (oldyp)
		free(oldyp);
	oldyp = key;
	oldyplen = keylen;
	gp = interpret(val, vallen);
	free(val);
	if (gp == NULL)
		*errp = __NSW_NOTFOUND;
	return(gp);
}

void
_endgrent(errp)
int *errp;
{
	register struct grdata *_gr = _setgrdata();

	if (_gr == 0)
		return;
	if (oldyp)
		free(oldyp);
	oldyp = NULL;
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
gr_cback(instatus, inkey, inkeylen, inval, invallen, g)
	int		instatus;
	char		*inkey;
	int		inkeylen;
	char		*inval;
	int		invallen;
	struct memdata	*g;
{
	char		*p;
	char		*endp;
	int		i;
	gid_t		gid;
	char		buf[YPMAXRECORD + 1];

	if (instatus != YP_TRUE) {
		if (instatus != YP_NOMORE) {
			/*
			 * We've found one bad entry, so throw up our hands
			 *   and say that we don't like any of the entries (?!)
			 */
			g->nsw_err = __NSW_NOTFOUND;
		}
		return (DONE);
	}
	if (invallen == 0) {
		return (NEXT);
	}
	memcpy(buf, inval, invallen);
	buf[invallen] = '\0';

	p = buf;
	/* Skip gr_name */
	p = strchr(p, ':');
	if (p == 0) {
		return (NEXT);	/* Actually pretty curdled, but not enough */
				/*   for us to abort the callback sequence */
	}
	/* Skip gr_passwd */
	p = strchr(p + 1, ':');
	if (p == 0) {
		return (NEXT);	/* Again, somewhat curdled */
	}
	gid = strtol(p + 1, &endp, 10);
	if (*endp != ':') {
		return (NEXT);	/* Again, somewhat curdled */
	}
	for (p = endp + 1;  (p = strstr(p, g->uname)) != 0;  p++) {
		if ((p[-1] == ',' || p[-1] == ':') &&
		    (p[g->unamelen] == ',' || p[g->unamelen] == '\0')) {
			/* Found uname */
			break;
		}
	}
	if (p == 0) {
		return (NEXT);	/* Normal case -- user not in this group */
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
	struct grdata	*_gr = _setgrdata();
	int		yperr;
	struct memdata	grdata;
	struct ypall_callback	cback;

#define	BAD	-1

	/*
	 * ==== Hack-attack version, should be rewritten ====
	 *
	 * Eventually we should speed things up by using the gidlist from
	 *   netid.byname, the way the SunOS 4.x code did.
	 *
	 * For now, we'll do a yp_all that brings back all the bits in
	 * a rather large reply.
	 */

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

	if (_gr == 0 || _gr->_domain == 0 || _gr->_domain[0] == '\0') {
		*errp = __NSW_UNAVAIL;
		return (BAD);
	}
	
	grdata.nsw_err	= __NSW_SUCCESS;
	grdata.uname	= uname;
	grdata.unamelen	= strlen(uname);
	grdata.gid_array= gid_array;
	grdata.numgids	= numgids;
	grdata.maxgids	= maxgids;
	
	cback.foreach	= gr_cback;
	cback.data	= (char *)&grdata;

	yperr = yp_all(_gr->_domain, "group.byname", &cback);
	if (yperr != 0) {
		*errp = switch_err(yperr);
		return (BAD);
	}
	*errp = grdata.nsw_err;
	return (*errp == __NSW_SUCCESS ? grdata.numgids : BAD);
}

static char *
grskip(p,c)
	register char *p;
	register c;
{
	while(*p && *p != c && *p != '\n') ++p;
	if (*p == '\n')
		*p = '\0';
	else if (*p != '\0')
		*p++ = '\0';
	return(p);
}

static struct group *
interpret(val, len)
	char *val;
{
	register struct grdata *_gr = grdata;
	register char *p, **q;
	char *end;
	long x;

	if (_gr == 0)
		return (0);
	strncpy(interpline, val, len);
	p = interpline;
	interpline[len] = '\n';
	interpline[len+1] = 0;

	interpgp.gr_name = p;
	p = grskip(p,':');
	interpgp.gr_passwd = p;
	p = grskip(p,':');
	if (*p == ':')
		/* check for non-null gid */
		return (NULL);
	x = strtol(p, &end, 10);	
	p = end;
	if (*p++ != ':')
		/* check for numeric value - must have stopped on the colon */
		return (NULL);
	interpgp.gr_gid = x;
	interpgp.gr_mem = agr_mem;
	(void) grskip(p,'\n');
	q = agr_mem;
	while(*p){
		if (q < &agr_mem[MAXGRP-1])
			*q++ = p;
		p = grskip(p,',');
	}
	*q = NULL;
	return(&interpgp);
}
