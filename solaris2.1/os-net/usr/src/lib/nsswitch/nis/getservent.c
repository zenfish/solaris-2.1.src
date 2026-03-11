/*
 *	getservent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getservent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getservbyport = nis_getservbyport
#pragma weak _getservbyname = nis_getservbyname
#pragma weak _getservent = nis_getservent
#pragma weak _setservent = nis_setservent
#pragma weak _endservent = nis_endservent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getservbyport nis_getservbyport
#define _getservbyname nis_getservbyname
#define _getservent nis_getservent
#define _setservent nis_setservent
#define _endservent nis_endservent

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <rpcsvc/ypclnt.h>
#include <string.h>
#include <malloc.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct servdata {
	char	*current;
	int	currentlen;
	char	*serv_aliases[MAXALIASES];
	struct	servent serv;
	char	line[BUFSIZ+1];
	char	*domain;
} *servdata, *_servdata();

static struct servent *interpret();
struct servent *_getservent(), *_getservbyport(), *_getservbyname();
void _setservent(), _endservent();

static char *YPMAP = "services.byname";
static char *NEWYPMAP = "services.byservicename";
/* the new map exists using a NIS+ server in YP compat mode */

static struct servdata *
_servdata()
{
	register struct servdata *d = servdata;

	if (d == 0) {
		d = (struct servdata *)calloc(1, sizeof (struct servdata));
		servdata = d;
		(void) yp_get_default_domain(&d->domain);
	}
	return (d);
}

struct servent *
_getservbyport(errp, svc_port, proto)
	int *errp;
	int svc_port;
	char *proto;
{
	register struct servdata *d = _servdata();
	register struct servent *p = NULL;
	register u_short port = svc_port;
	register int status;
	char portstr[12];
	char *key, *val;
	int keylen, vallen;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}

	sprintf(portstr, "%d", ntohs(port));
	if (proto != 0) {
		keylen = strlen(portstr) + 1 + strlen(proto);
		key = malloc(keylen + 1);
		sprintf(key, "%s/%s", portstr, proto);
		if (!(status = yp_match(d->domain, YPMAP, key, keylen,
		    &val, &vallen))) {
			p = interpret(val, vallen);
			free(val);
			free(key);
			return(p);
		}
		*errp = switch_err(status);
		free(key);
		return(NULL);
	} else { /* try luck with both udp and tcp */
		keylen = strlen(portstr) + 4;
		key = malloc(keylen + 1);
		sprintf(key, "%s/%s", portstr, "udp");
		if (!(status = yp_match(d->domain, YPMAP, key, keylen,
		    &val, &vallen))) {
			p = interpret(val, vallen);
			free(val);
			free(key);
			return(p);
		}
		memset(key, 0, keylen);
		sprintf(key, "%s/%s", portstr, "tcp");
		if (!(status = yp_match(d->domain, YPMAP, key, keylen,
		    &val, &vallen))) {
			p = interpret(val, vallen);
			free(val);
			free(key);
			return(p);
		}
		*errp = switch_err(status);
		free(key);
	}
/* Shouldn't really proceed further, because we do not have any other proto */
	_setservent(errp, 0);
	while (p = _getservent(errp)) {
		if (p->s_port != port)
			continue;
		if (proto == 0 || strcmp(p->s_proto, proto) == 0)
			break;
	}
	_endservent(errp);
	return (p);
}

struct servent *
_getservbyname(errp, name, proto)
	int *errp;
	register char *name, *proto;
{
	register struct servdata *d = _servdata();
	register struct servent *p;
	register char **cp;
	int reason;
	char *key, *val;
	int keylen, vallen;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}

	/*
	 * The following call on "rpc.byname" will work only
	 * if the server is an NIS+ server running in YP-compat
	 * mode. The old servers do not support this map. Alas !
	 * We do the traditional thing of enumerating.
	 */
	keylen = strlen(name) + 1 + strlen(proto);
	key = malloc(keylen + 1);
	sprintf(key, "%s/%s", name, proto);
	if (!(reason = yp_match(d->domain, NEWYPMAP,
	    key, keylen, &val, &vallen))) {
		p = interpret(val, vallen);
		free(key);
		free(val);
		return (p);
	}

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
	_endservent(errp);
	return (p);
}

void
_setservent(errp, f)
	int *errp;
	int f;
{
	register struct servdata *d = _servdata();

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
_endservent(errp)
	int *errp;
{
	register struct servdata *d = _servdata();

	if (d == 0)
		return;
	if (d->current)
		free(d->current);
	d->current = NULL;
	return;
}

struct servent *
_getservent(errp)
	int *errp;
{
	register struct servdata *d = _servdata();
	int reason;
	char *key = NULL, *val = NULL;
	int keylen, vallen;
	struct servent *sp;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return NULL;
	}
	if (d->current == NULL) {
		if (reason =  yp_first(d->domain, YPMAP,
		    &key, &keylen, &val, &vallen)) {
			if (d->current)
				free(d->current);
			d->current = NULL;
			*errp = switch_err(reason);
			return NULL;
		}
	} else {
		if (reason = yp_next(d->domain, YPMAP,
		    d->current, d->currentlen, &key, &keylen, &val, &vallen)) {
			if (d->current)
				free(d->current);
			*errp = switch_err(reason);
			d->current = NULL;
			return NULL;
		}
	}
	if (d->current)
		free(d->current);
	d->current = key;
	d->currentlen = keylen;
	sp = interpret(val, vallen);
	free(val);
	if (sp == 0)
		*errp = __NSW_NOTFOUND;
	return (sp);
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
		return (_getservent());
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
