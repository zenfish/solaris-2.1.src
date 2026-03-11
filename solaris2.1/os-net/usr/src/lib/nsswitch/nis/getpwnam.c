/*
 *	getpwnam.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getpwnam.c	1.4	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getpwnam = nis_getpwnam
#pragma weak _getpwuid = nis_getpwuid
#pragma weak _getpwent = nis_getpwent
#pragma weak _setpwent = nis_setpwent
#pragma weak _endpwent = nis_endpwent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getpwnam nis_getpwnam
#define _getpwuid nis_getpwuid
#define _getpwent nis_getpwent
#define _setpwent nis_setpwent
#define _endpwent nis_endpwent

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/syslog.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <rpcsvc/ypclnt.h>
#include <nsswitch.h>

static char *EMPTY = "";

static struct _pwjunk {
	char *_oldyp;	
	int _oldyplen;
	struct passwd _interppasswd;
	char _interpline[BUFSIZ+1];
	char *_domain;
	char _errstring[200];
} *__pwjunk;

#define	oldyp (_pw->_oldyp)
#define	oldyplen (_pw->_oldyplen)
#define interppasswd (_pw->_interppasswd)
#define interpline (_pw->_interpline)
#define domain (_pw->_domain)
#define errstring (_pw->_errstring)

static struct passwd *interpret();
static char *pwskip();
static struct _pwjunk *_pwjunk();

void _setpwent(), _endpwent();
struct passwd *_getpwnam(), *_getpwuid(), *_getpwent();

struct passwd *
_getpwnam(errp, name)
int *errp;
register char *name;
{
	register	struct _pwjunk *_pw = _pwjunk();
	char	*errstr = 0;
	struct	passwd *pw;
	int	reason;
	char	*val;
	int	vallen;

	if (_pw == 0) {
		*errp = __NSW_UNAVAIL;
		return NULL;
	}
	reason = yp_match(domain, "passwd.byname", name, strlen(name),
		&val, &vallen);

	if (reason) {
#ifdef DEBUG
fprintf(stderr, "yp_match failed on %s(%d) in domain %s: %d\n", name,
		strlen(name), domain, reason);
#endif
		*errp = switch_err(reason);
		return NULL;
	} else {
		pw = interpret(val, vallen, errstr);
		free(val);
		if (pw == NULL) {
			*errp = __NSW_NOTFOUND;
			return NULL;
		}
		return pw;
	}
}

struct passwd *
_getpwuid(errp, uid)
int *errp;
register uid_t uid;
{
	register	struct _pwjunk *_pw = _pwjunk();
	char	*errstr = 0;
	struct	passwd *pw;
	int	reason;
	char	*val;
	int	vallen;
	char	uidstr[20];

	if (_pw == 0) {
		*errp = __NSW_UNAVAIL;
		return NULL;
	}
	
	(void) sprintf(uidstr, "%d", uid);
	reason = yp_match(domain, "passwd.byuid", uidstr, strlen(uidstr),
		&val, &vallen);

	if (reason) {
#ifdef DEBUG
fprintf(stderr, "reason yp_match failed is %d\n", reason);
#endif
		*errp = switch_err(reason);
		return NULL;
	} else {
		pw = interpret(val, vallen, errstr);
		free(val);
		if (pw == NULL) {
			*errp = __NSW_NOTFOUND;
			return NULL;
		}
		return pw;
	}
}

static struct _pwjunk *
_pwjunk()
{
	register struct _pwjunk *_pw = __pwjunk;

	if (_pw == 0) {
		_pw = (struct _pwjunk *)calloc(1, sizeof (*__pwjunk));
		if (_pw == 0)
			return (0);
		__pwjunk = _pw;
	}
	if (domain == NULL)
		(void) yp_get_default_domain(&domain );
	if (domain == NULL)
		return(NULL);
	return (__pwjunk);
}

void
_setpwent(errp)
int *errp;
{
	register struct _pwjunk *_pw = _pwjunk();

	if (_pw == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	if (oldyp)
		free(oldyp);
	oldyp = NULL;
}

struct passwd *
_getpwent(errp)
	int *errp;
{
	register struct _pwjunk *_pw = _pwjunk();
	register struct passwd *passwd;
	char *key = NULL, *val = NULL;
	char *errstr = 0;
	int keylen, vallen, reason;

	if (_pw == 0)
		return(0);
	if (domain == NULL) {
		(void) yp_get_default_domain(&domain );
	}
	if (oldyp == NULL) {
		reason =  yp_first(domain, "passwd.byname", &key, &keylen, &val, &vallen);
		if (reason) {
#ifdef DEBUG
fprintf(stderr, "reason yp_first failed is %d\n", reason);
#endif
			if (oldyp)
				free(oldyp);
			oldyp = NULL;
			*errp = switch_err(reason);
			return(NULL);
		}
	} else {
		reason = yp_next(domain, "passwd.byname", oldyp, oldyplen, &key,
			&keylen, &val, &vallen);
		if (reason) {
#ifdef DEBUG
fprintf(stderr, "reason yp_next failed is %d\n", reason);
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
	passwd = interpret(val, vallen, &errstr);
	if (passwd == NULL) {
		*errp = __NSW_NOTFOUND;
		 if (errstr) {
			syslog(LOG_INFO|LOG_AUTH, "getpwent: %s",  errstr);
			errstr = 0;
		}
	}
	free(val);
	return(passwd);
}

void
_endpwent(errp)
	int *errp;
{
	register struct _pwjunk *_pw = _pwjunk();

	if (_pw == 0)
		return;
	if (oldyp)
		free(oldyp);
	oldyp = NULL;
}

static char *
pwskip(p)
register char *p;
{
	while(*p && *p != ':' && *p != '\n')
		++p;
	if(*p == '\n')
		*p = '\0';
	else if(*p == ':')
		*p++ = '\0';
	return(p);
}

static struct passwd *
interpret(val, len, errstr)
	char *val;
	int len;
	char **errstr;
{
	register struct _pwjunk *_pw = _pwjunk();
	register char *p, *np;
	char *end, name[20], *errmsg = 0;
	long x;
	int nameok;

	if (_pw == 0)
		return (0);
	(void) strncpy(interpline, val, len);
	p = interpline;
	interpline[len] = '\n';
	interpline[len+1] = 0;

	/* Skip entries if name is white space (includes blank lines) */
	for (nameok = 0, np = p; *np && *np != ':'; np++) {
		if (!isspace(*np)) {
			nameok = 1;
			break;
		}
	}
	interppasswd.pw_name = p;
	if (nameok == 0) {
		(void) pwskip(p);
		errmsg = "invalid name field";
		goto invalid;
	}

	if (*(p = pwskip(p)) == '\n') {
		errmsg = "premature end of line after name";
		goto invalid;
	}

	/* p points to passwd */
	interppasswd.pw_passwd = p;
	if (*(p = pwskip(p)) == '\n') {
		errmsg = "premature end of line after passwd";
		goto invalid;
	}

	/* p points to uid */
	if (*p == ':') {
		/* check for non-null uid */
		errmsg = "null uid";
		goto invalid;
	}
	x = strtol(p, &end, 10);
	p = end;
	if (*p != ':') {
		/* check for numeric value - must have stopped on the colon */
		errmsg = "invalid uid";
		goto invalid;
	}
	if (*(p = pwskip(p)) == '\n') {
		errmsg = "premature end of line after uid";
		goto invalid;
	}
	interppasswd.pw_uid = x;

	/* p points to gid */
	if (*p == ':') {
		/* check for non-null gid */
		errmsg = "null gid";
		goto invalid;
	}
	x = strtol(p, &end, 10);	
	p = end;
	if (*p != ':') {
		/* check for numeric value - must have stopped on the colon */
		errmsg = "invalid gid";
		goto invalid;
	}
	if (*(p = pwskip(p)) == '\n') {
		errmsg = "premature end of line after gid";
		goto invalid;
	}
	interppasswd.pw_gid = x;
	interppasswd.pw_comment = EMPTY;

	interppasswd.pw_gecos = p;
	if (*(p = pwskip(p)) == '\n') {
		errmsg = "premature end of line after gecos";
		goto invalid;
	}

	/* p points to dir */
	interppasswd.pw_dir = p;
	if (strchr(p, ':') == NULL) {
		errmsg = "premature end of line after home directory";
		goto invalid;
	}
	p = pwskip(p);
	interppasswd.pw_shell = p;

	/* Skip up to newline */
	while (*p && *p != '\n')
		p++;
	if (*p)
		*p = '\0';

	p = interppasswd.pw_passwd;
	while(*p && *p != ',')
		p++;
	if(*p)
		*p++ = '\0';
	interppasswd.pw_age = p;
	return(&interppasswd);

invalid:
	if (errstr != NULL) {
		strncpy(name, interpline, sizeof(name));
		name[sizeof(name) - 1] = '\0';
		(void) pwskip(name);
		strncpy(errstring, errmsg, sizeof(errstring) - sizeof(name) - 5);
		strcat(errstring, ": \"");
		strncat(errstring, name, sizeof(name));
		strcat(errstring, "\"");
		*errstr = errstring;
	}
	return(NULL);
}
