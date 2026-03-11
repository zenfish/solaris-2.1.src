/*
 *	getgrent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getgrent.c	1.4	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getgrgid = files_getgrgid
#pragma weak _getgrnam = files_getgrnam
#pragma weak _getgrent = files_getgrent
#pragma weak _setgrent = files_setgrent
#pragma weak _endgrent = files_endgrent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getgrgid files_getgrgid
#define _getgrnam files_getgrnam
#define _getgrent files_getgrent
#define _setgrent files_setgrent
#define _endgrent files_endgrent

#include <stdio.h>
#include <grp.h>
#include <nsswitch.h>

#define	MAXGRP	200
static struct grdata {
	FILE	*_grf;
	char	*_agr_mem[MAXGRP];
	struct	group _interpgp;
	char	_interpline[BUFSIZ+1];
} *grdata, *_setgrdata();

#define	grf	(_gr->_grf)
#define	agr_mem	(_gr->_agr_mem)
#define	interpgp (_gr->_interpgp)
#define	interpline (_gr->_interpline)

static char *GROUP = "/etc/group";
static struct group *interpret();
static struct grdata *_setgrdata();

struct group *_getgrgid(), *_getgrnam(), *_getgrent(), *files_fgetgrent();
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
	return(grdata);
}

struct group *
_getgrgid(errp, gid)
int *errp;
register gid;
{
	struct group *gp;

	_setgrent(errp);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while ((gp = _getgrent(errp)) != NULL) {
		if (gp->gr_gid == gid) {
			_endgrent(errp);
			return gp;
		}
	}
	_endgrent(errp);
	return NULL;
}

struct group *
_getgrnam(errp, name)
register int *errp;
register char *name;
{
	struct group *gp;

	_setgrent(errp);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while ((gp = _getgrent(errp)) != NULL) {
		if (strcmp(gp->gr_name, name) == 0) {
			_endgrent(errp);
			return gp;
		}
	}
	_endgrent(errp);
	return NULL;
}

void
_setgrent(errp)
int *errp;
{
	register struct grdata *_gr = _setgrdata();

	if (_gr == 0)
		return;
	if(!grf)
		grf = fopen(GROUP, "r");
	else
		rewind(grf);
	if (!grf)
		*errp = __NSW_UNAVAIL;
}

void
_endgrent(errp)
int *errp;
{
	register struct grdata *_gr = _setgrdata();

	if (_gr == 0)
		return;
	if(grf) {
		(void) fclose(grf);
		grf = NULL;
	}
}

struct group *
files_fgetgrent(f)
	FILE *f;
{
	char line1[BUFSIZ+1];

	if(fgets(line1, BUFSIZ, f) == NULL)
		return(NULL);
	return (interpret(line1, strlen(line1)));
}

struct group *
_getgrent(errp)
int *errp;
{
	register struct grdata *_gr = _setgrdata();
	struct group *gp;

	if ((_gr == NULL) || (grf == NULL && (grf = fopen(GROUP, "r")) == NULL)) {
		*errp = __NSW_UNAVAIL;
		return(NULL);
	}
	gp = files_fgetgrent(grf);
	if (gp == NULL)
		*errp = __NSW_NOTFOUND;
	return(gp);
}

static char *
grskip(p, c)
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
	p = grskip(p, ':');
	interpgp.gr_passwd = p;
	p = grskip(p, ':');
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
	(void) grskip(p, '\n');
	q = agr_mem;
	while(*p){
		if (q < &agr_mem[MAXGRP-1])
			*q++ = p;
		p = grskip(p, ',');
	}
	*q = NULL;
	return(&interpgp);
}
