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
#pragma weak _getpwnam = files_getpwnam
#pragma weak _getpwuid = files_getpwuid
#pragma weak _getpwent = files_getpwent
#pragma weak _setpwent = files_setpwent
#pragma weak _endpwent = files_endpwent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getpwnam files_getpwnam
#define _getpwuid files_getpwuid
#define _getpwent files_getpwent
#define _setpwent files_setpwent
#define _endpwent files_endpwent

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
#include <nsswitch.h>

static char *EMPTY = "";
static struct pwdata {
	FILE *_pwf;	/* pointer into /etc/passwd */
	struct passwd _interppasswd;
	char _interpline[BUFSIZ+1];
	char _errstring[200];
	char *_PASSWD;
} *pwdata;

#define pwf (_pw->_pwf)
#define interppasswd (_pw->_interppasswd)
#define interpline (_pw->_interpline)
#define errstring (_pw->_errstring)
#define PASSWD (_pw->_PASSWD)

static struct passwd *interpret();
static char *pwskip();

void _setpwent(), _endpwent();
struct passwd *_getpwnam(), *_getpwuid(), *_getpwent(), *files_fgetpwent();
int files_setpwfile();

static struct pwdata *
_pwdata()
{
	register struct pwdata *_pw = pwdata;

	if (_pw == 0) {
		_pw = (struct pwdata *)calloc(1, sizeof (*pwdata));
		if (_pw == 0)
			return (0);
		PASSWD = "/etc/passwd";
		pwdata = _pw;
	}
	return (pwdata);
}

struct passwd *
_getpwuid(errp, uid)
int *errp;
register uid;
{
	struct passwd *pw;

	_setpwent(errp);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while ((pw = _getpwent(errp)) != NULL) {
		if (pw->pw_uid == uid) {
			_endpwent(errp);
			return(pw);
		}
	}
	_endpwent(errp);
	return NULL;
}

struct passwd *
_getpwnam(errp, name)
int *errp;
register char *name;
{
	struct passwd *pw;

	_setpwent(errp);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while ((pw = _getpwent(errp)) != NULL) {
		if (strcmp(pw->pw_name, name) == 0) {
			_endpwent(errp);
			return(pw);
		}
	}
	_endpwent(errp);
	return NULL;
}

int
files_setpwfile(errp, file)
int *errp;
char *file;
{
	register struct pwdata *_pw = _pwdata();

	if (_pw == 0) {
		*errp = __NSW_UNAVAIL;
		return(0);
	}
	PASSWD = file;
	return (1);
}

void
_setpwent(errp)
	int *errp;
{
	register struct pwdata *_pw = _pwdata();

	if (_pw == 0)
		return;
	if (pwf == NULL)
		pwf = fopen(PASSWD, "r");
	else
		rewind(pwf);
	if (pwf == NULL)
		*errp = __NSW_UNAVAIL;
}

void
_endpwent(errp)
	int *errp;
{
	register struct pwdata *_pw = _pwdata();

	if (_pw == 0)
		return;
	if(pwf != NULL) {
		(void) fclose(pwf);
		pwf = NULL;
	}
}

static char *
pwskip(p)
register char *p;
{
	while(*p && *p != ':' && *p != '\n')
		++p;
	if(*p == '\n')
		*p = '\0';
	else if (*p == ':')
		*p++ = '\0';
	return(p);
}

struct passwd *
_getpwent(errp)
	int *errp;
{
	register struct pwdata *_pw = _pwdata();
	struct passwd *pass;

	if ((_pw == NULL) || (pwf == NULL && (pwf = fopen(PASSWD, "r")) == NULL)) {
		*errp = __NSW_UNAVAIL;
		return(NULL);
	}
	pass = files_fgetpwent(pwf);
	if (pass == NULL)
		*errp = __NSW_NOTFOUND;
	return(pass);
}

struct passwd *
files_fgetpwent(f)
	FILE *f;
{
	char line1[BUFSIZ+1], name[20], *errstr = 0;
	struct passwd *pw;

	for (;;) {
		if (fgets(line1, BUFSIZ, f) == NULL)
			return(NULL);
		/*
		 * If line is too long, consider it invalid and skip over.
		 */
		if (strchr(line1, '\n') == NULL) {
			strncpy(name, line1, sizeof(name));
			name[sizeof(name) - 1] = '\0';
			(void) pwskip(name);
			syslog(LOG_INFO|LOG_AUTH,
			       "fgetpwent: passwd entry exceeds %d characters:  \"%s\"",
			       BUFSIZ, name);
			while (strchr(line1, '\n') == NULL) {
				if (fgets(line1, BUFSIZ, f) == NULL) {
					break;
				}
			}
			continue;
		}
		if ((pw = interpret(line1, strlen(line1), &errstr)) == NULL) {
			syslog(LOG_INFO|LOG_AUTH, "fgetpwent: %s", errstr);
			errstr = 0;
			continue;
		} else {
			return(pw);
		}
	}
}

static struct passwd *
interpret(val, len, errstr)
	char *val;
	char **errstr;
{
	register struct pwdata *_pw = pwdata;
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
