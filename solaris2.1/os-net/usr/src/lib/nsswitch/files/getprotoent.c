/*
 *	getprotoent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getprotoent.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getprotobyname = files_getprotobyname
#pragma weak _getprotobynumber = files_getprotobynumber
#pragma weak _getprotoent = files_getprotoent
#pragma weak _setprotoent = files_setprotoent
#pragma weak _endprotoent = files_endprotoent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getprotobyname files_getprotobyname
#define _getprotobynumber files_getprotobynumber
#define _getprotoent files_getprotoent
#define _setprotoent files_setprotoent
#define _endprotoent files_endprotoent

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct protodata {
	FILE	*protof;
	int	stayopen;
	char	*proto_aliases[MAXALIASES];
	struct	protoent proto;
	char	line[BUFSIZ];
} *protodata, *_protodata();
static	char *PROTODB = "/etc/protocols";

struct protoent *_getprotobyname(), *_getprotobynumber(), *_getprotoent();
void _setprotoent(), _endprotoent();

static	struct protoent *interpret();

static struct protodata *
_protodata()
{
	register struct protodata *d = protodata;

	if (d == 0) {
		d = (struct protodata *)calloc(1, sizeof (struct protodata));
		protodata = d;
	}
	return (d);
}

struct protoent *
_getprotobynumber(errp, proto)
	int *errp;
	int proto;
{
	register struct protoent *p;

	_setprotoent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getprotoent(errp)) {
		if (p->p_proto == proto)
			break;
	}
	if (!protodata->stayopen)
		_endprotoent(errp);
	return (p);
}

struct protoent *
_getprotobyname(errp, name)
	int *errp;
	register char *name;
{
	register struct protoent *p;
	register char **cp;

	_setprotoent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getprotoent(errp)) {
		if (strcmp(p->p_name, name) == 0)
			break;
		for (cp = p->p_aliases; *cp != 0; cp++)
			if (strcmp(*cp, name) == 0)
				goto found;
	}
found:
	if (!protodata->stayopen)
		_endprotoent(errp);
	return (p);
}

void
_setprotoent(errp, f)
	int *errp;
	int f;
{
	register struct protodata *d = _protodata();
	
	if (d == 0)
		return;
	if (d->protof == NULL)
		d->protof = fopen(PROTODB, "r");
	else
		rewind(d->protof);
	if (d->protof == NULL)
		*errp = __NSW_UNAVAIL;
	d->stayopen |= f;
	return;
}

void
_endprotoent(errp)
	int *errp;
{
	register struct protodata *d = _protodata();

	if (d == 0)
		return;
	if (d->protof) {
		fclose(d->protof);
		d->protof = NULL;
	}
	d->stayopen = 0;
	return;
}

struct protoent *
_getprotoent(errp)
	int *errp;
{
	register struct protodata *d = _protodata();
	struct protoent *pr;

	if (d == 0)
		return (0);
	if (d->protof == NULL && (d->protof = fopen(PROTODB, "r")) == NULL)
		return (NULL);
	if (fgets(d->line, BUFSIZ, d->protof) == NULL) {
		*errp = __NSW_NOTFOUND;
		return (NULL);
	}
	pr = interpret(d->line, strlen(d->line));
	if (pr == NULL)
		*errp = __NSW_NOTFOUND;
	return(pr);
}

static struct protoent *
interpret(val, len)
	char *val;
	int len;
{
	register struct protodata *d = _protodata();
	char *p;
	register char *cp, **q;
	int errp;

	if (d == NULL)
		return (0);
	strncpy(d->line, val, len);
	p = d->line;
	d->line[len] = '\n';
	if (*p == '#')
		return (_getprotoent(&errp));
	cp = strpbrk(p, "#\n");
	if (cp == NULL)
		return (_getprotoent(&errp));
	*cp = '\0';
	d->proto.p_name = p;
	cp = strpbrk(p, " \t");
	if (cp == NULL)
		return (_getprotoent(&errp));
	*cp++ = '\0';
	while (*cp == ' ' || *cp == '\t')
		cp++;
	p = strpbrk(cp, " \t");
	if (p != NULL)
		*p++ = '\0';
	d->proto.p_proto = atoi(cp);
	q = d->proto.p_aliases = d->proto_aliases;
	if (p != NULL) {
		cp = p;
		while (cp && *cp) {
			if (*cp == ' ' || *cp == '\t') {
				cp++;
				continue;
			}
			if (q < &(d->proto_aliases[MAXALIASES - 1]))
				*q++ = cp;
			cp = strpbrk(cp, " \t");
			if (cp != NULL)
				*cp++ = '\0';
		}
	}
	*q = NULL;
	return (&d->proto);
}
