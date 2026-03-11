/*
 *	getservent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getservent.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getservbyport = files_getservbyport
#pragma weak _getservbyname = files_getservbyname
#pragma weak _getservent = files_getservent
#pragma weak _setservent = files_setservent
#pragma weak _endservent = files_endservent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getservbyport files_getservbyport
#define _getservbyname files_getservbyname
#define _getservent files_getservent
#define _setservent files_setservent
#define _endservent files_endservent

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct servdata {
	FILE	*servf;
	int	stayopen;
	char	*serv_aliases[MAXALIASES];
	struct	servent serv;
	char	line[BUFSIZ+1];
} *servdata, *_servdata();
static char *SERVDB = "/etc/services";

struct servent *_getservent();
struct servent *_getservbyport(), *_getservbyname();
void _setservent(), _endservent();

static struct servent *interpret();

static struct servdata *
_servdata()
{
	register struct servdata *d = servdata;

	if (d == 0) {
		d = (struct servdata *)calloc(1, sizeof (struct servdata));
		servdata = d;
	}
	return (d);
}

struct servent *
_getservbyport(errp, svc_port, proto)
	int *errp;
	int svc_port;
	char *proto;
{
	register struct servent *p = NULL;
	register u_short port = svc_port;

	_setservent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getservent(errp)) {
		if ((p->s_port == port) &&
			(proto == 0 || strcmp(p->s_proto, proto) == 0))
			break;
	}
	if (!servdata->stayopen)
		_endservent(errp);
	return (p);
}

struct servent *
_getservbyname(errp, name, proto)
	int *errp;
	register char *name, *proto;
{
	register struct servent *p;
	register char **cp;

	_setservent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getservent(errp)) {
		if (proto == 0 || strcmp(p->s_proto, proto) == 0) {
			if (strcmp(p->s_name, name) == 0)
				break;
			for (cp = p->s_aliases; *cp; cp++)
				if (strcmp(name, *cp) == 0)
					goto found;
		}
	}
found:
	if (!servdata->stayopen)
		_endservent(errp);
	return (p);
}

/*
 * POLICY: stayopen flag is set by serservent and reset by endservent.
 *         setservent always opens and rewinds the file.
 *         getservbyY call endservent only if stayopen is not set.
 */

void
_setservent(errp, f)
	int *errp;
	int f;
{
	register struct servdata *d = _servdata();

	if (d == 0)
		return;
	if (d->servf == NULL)
		d->servf = fopen(SERVDB, "r");
	else
		rewind(d->servf);
	if (d->servf == NULL)
		*errp = __NSW_UNAVAIL;
	d->stayopen |= f;
	return;
}

void
_endservent(errp)
	int *errp;
{
	register struct servdata *d = _servdata();

	if (d == 0)
		return;
	if (d->servf) { /* we must close it irrespective of stayopen */
		fclose(d->servf);
		d->servf = NULL;
	}
	d->stayopen = 0;
	return;
}

struct servent *
_getservent(errp)
	int *errp;
{
	register struct servdata *d = _servdata();
	struct servent *serv;

	if (d == 0)
		return NULL;
	if (d->servf == NULL && (d->servf = fopen(SERVDB, "r")) == NULL) {
		*errp = __NSW_UNAVAIL;
		return (NULL);
	}
	if (fgets(d->line, BUFSIZ, d->servf) == NULL) {
		*errp = __NSW_NOTFOUND;
		return (NULL);
	}
	serv = interpret(d->line, strlen(d->line));
	if (serv == NULL)
		*errp = __NSW_NOTFOUND;
	return(serv);
}

static struct servent *
interpret(val, len)
	char *val;
	int len;
{
	register struct servdata *d = _servdata();
	char *p;
	register char *cp, **q;
	int errp;

	if (d == 0)
		return (0);
	strncpy(d->line, val, len);
	p = d->line;
	d->line[len] = '\n';
	if ((*p == '#') || (*p == '\n'))
		return (_getservent(&errp));
	cp = strpbrk(p, "#\n");
	if (cp == NULL)
		return (_getservent(&errp));
	*cp = '\0';
	d->serv.s_name = p;
	p = strpbrk(p, " \t");
	if (p == NULL)
		return (_getservent(&errp));
	*p++ = '\0';
	while (*p == ' ' || *p == '\t')
		p++;
	cp = strpbrk(p, ",/");
	if (cp == NULL)
		return (_getservent(&errp));
	*cp++ = '\0';
	d->serv.s_port = htons((u_short)atoi(p));
	d->serv.s_proto = cp;
	q = d->serv.s_aliases = d->serv_aliases;
	cp = strpbrk(cp, " \t");
	if (cp != NULL)
		*cp++ = '\0';
	while (cp && *cp) {
		if (*cp == ' ' || *cp == '\t') {
			cp++;
			continue;
		}
		if (q < &(d->serv_aliases[MAXALIASES - 1]))
			*q++ = cp;
		cp = strpbrk(cp, " \t");
		if (cp != NULL)
			*cp++ = '\0';
	}
	*q = NULL;
	return (&d->serv);
}
