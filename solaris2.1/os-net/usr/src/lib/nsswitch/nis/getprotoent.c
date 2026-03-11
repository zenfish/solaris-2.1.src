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
#pragma weak _getprotobyname = nis_getprotobyname
#pragma weak _getprotobynumber = nis_getprotobynumber
#pragma weak _getprotoent = nis_getprotoent
#pragma weak _setprotoent = nis_setprotoent
#pragma weak _endprotoent = nis_endprotoent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getprotobyname nis_getprotobyname
#define _getprotobynumber nis_getprotobynumber
#define _getprotoent nis_getprotoent
#define _setprotoent nis_setprotoent
#define _endprotoent nis_endprotoent

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <rpcsvc/ypclnt.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct protodata {
	char	*current;
	int	currentlen;
	char	*proto_aliases[MAXALIASES];
	struct	protoent proto;
	char	line[BUFSIZ];
	char	*domain;
	char	*map;
} *protodata, *_protodata();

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
		(void) yp_get_default_domain(&d->domain);
	}
	return (d);
}

struct protoent *
_getprotobynumber(errp, proto)
	int *errp;
{
	register struct protodata *d = _protodata();
	register struct protoent *p = NULL;
	int reason;
	char adrstr[12], *val = NULL;
	int vallen;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	d->map = "protocols.bynumber";
	_setprotoent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	sprintf(adrstr, "%d", proto);
	if (!(reason = yp_match(d->domain, d->map,
	    adrstr, strlen(adrstr), &val, &vallen))) {
			p = interpret(val, vallen);
			free(val);
	}
	*errp = switch_err(reason);
	_endprotoent(errp);
	return (p);
}

struct protoent *
_getprotobyname(errp, name)
	int *errp;
	register char *name;
{
	register struct protodata *d = _protodata();
	register struct protoent *p = NULL;
	register char **cp;
	int reason;
	char *val = NULL;
	int vallen;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	d->map = "protocols.byname";
	_setprotoent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	if (!(reason = yp_match(d->domain, d->map,
	    name, strlen(name), &val, &vallen))) {
			p = interpret(val, vallen);
			free(val);
	}
	*errp = switch_err(reason);
	_endprotoent(errp);
	return (p);
}

void
_setprotoent(errp, f)
	int *errp;
	int f;
{
	register struct protodata *d = _protodata();
	
	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	if (d->current)
		free(d->current);
	d->current = NULL;
	return;
}

void
_endprotoent(errp)
	int *errp;
{
	register struct protodata *d = _protodata();

	if (d == 0)
		return;
	if (d->current) {
		free(d->current);
		d->current = NULL;
	}
	return;
}

struct protoent *
_getprotoent(errp)
	int *errp;
{
	register struct protodata *d = _protodata();
	int reason;
	char *key = NULL, *val = NULL;
	int keylen, vallen;
	struct protoent *pp;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	d->map = "protocols.bynumber";
	if (d->current == NULL) {
		if (reason =  yp_first(d->domain, d->map,
		    &key, &keylen, &val, &vallen)) {
			if (d->current)
				free(d->current);
			d->current = NULL;
			*errp = switch_err(reason);
			return NULL;
		}
	} else {
		if (reason = yp_next(d->domain, d->map,
		    d->current, d->currentlen, &key, &keylen, &val, &vallen)) {
			if (d->current)
				free(d->current);
			d->current = NULL;
			*errp = switch_err(reason);
			return NULL;
		}
	}
	if (d->current)
		free(d->current);
	d->current = key;
	d->currentlen = keylen;
	pp = interpret(val, vallen);
	free(val);
	if (pp == NULL)
		*errp = __NSW_NOTFOUND;
	return (pp);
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
