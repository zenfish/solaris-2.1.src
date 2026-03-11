/*
 *	getrpcent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getrpcent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getrpcbynumber = nis_getrpcbynumber
#pragma weak _getrpcbyname = nis_getrpcbyname
#pragma weak _getrpcent = nis_getrpcent
#pragma weak _setrpcent = nis_setrpcent
#pragma weak _endrpcent = nis_endrpcent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getrpcbynumber nis_getrpcbynumber
#define _getrpcbyname nis_getrpcbyname
#define _getrpcent nis_getrpcent
#define _setrpcent nis_setrpcent
#define _endrpcent nis_endrpcent

#include <stdio.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <rpcsvc/ypclnt.h>
#include <rpc/rpcent.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct rpcdata {
	char	*current;
	int	currentlen;
	char	*rpc_aliases[MAXALIASES];
	struct	rpcent rpc;
	char	line[BUFSIZ+1];
	char	*domain;
} *rpcdata, *_rpcdata();
static char *YPMAP = "rpc.bynumber";
static char *NEWYPMAP = "rpc.byname";
/* the new map exists using a NIS+ server in YP compat mode */

struct rpcent *_getrpcbynumber(), *_getrpcbyname(), *_getrpcent();
void _setrpcent(), _endrpcent();

static	struct rpcent *interpret();

static struct rpcdata *
_rpcdata()
{
	register struct rpcdata *d = rpcdata;

	if (d == 0) {
		d = (struct rpcdata *)calloc(1, sizeof (struct rpcdata));
		rpcdata = d;
		(void) yp_get_default_domain(&d->domain);
	}
	return (d);
}

struct rpcent *
_getrpcbynumber(errp, number)
	int *errp;
	register int number;
{
	register struct rpcdata *d = _rpcdata();
	register struct rpcent *p = NULL;
	int reason;
	char adrstr[16], *val = NULL;
	int vallen;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	_setrpcent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	sprintf(adrstr, "%d", number);
	if (!(reason = yp_match(d->domain, YPMAP,
	    adrstr, strlen(adrstr), &val, &vallen))) {
		p = interpret(val, vallen);
		free(val);
	}
	*errp = switch_err(reason);
	_endrpcent(errp);
	return (p);
}

struct rpcent *
_getrpcbyname(errp, name)
	int *errp;
	char *name;
{
	register struct rpcdata *d = _rpcdata();
	struct rpcent *rpc;
	char **rp;
	int reason;
	char *val = NULL;
	int vallen;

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
	if (!(reason = yp_match(d->domain, NEWYPMAP,
	    name, strlen(name), &val, &vallen))) {
		rpc = interpret(val, vallen);
		free(val);
		return (rpc);
	}

	_setrpcent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);


	while(rpc = _getrpcent(errp)) {
		if (strcmp(rpc->r_name, name) == 0) {
			_endrpcent(errp);
			return (rpc);

		}
		for (rp = rpc->r_aliases; *rp != NULL; rp++) {
			if (strcmp(*rp, name) == 0) {
				_endrpcent(errp);
				return (rpc);
			}
		}
	}
	_endrpcent(errp);
	return (NULL);
}

void
_setrpcent(errp, f)
	int *errp;
	int f;
{
	register struct rpcdata *d = _rpcdata();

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
_endrpcent(errp)
	int *errp;
{
	register struct rpcdata *d = _rpcdata();

	if (d == 0)
		return;
	if (d->current) {
		free(d->current);
		d->current = NULL;
	}
	return;
}

struct rpcent *
_getrpcent(errp)
	int *errp;
{
	struct rpcent *hp;
	int reason;
	char *key = NULL, *val = NULL;
	int keylen, vallen;
	register struct rpcdata *d = _rpcdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	if (d->current == NULL) {
		if (reason =  yp_first(d->domain, YPMAP,
		    &key, &keylen, &val, &vallen)) {
				*errp = switch_err(reason);
				return NULL;
		}
	} else {
		if (reason = yp_next(d->domain, YPMAP,
		    d->current, d->currentlen, &key, &keylen, &val, &vallen)) {
				*errp = switch_err(reason);
				return NULL;
		}
	}
	if (d->current)
		free(d->current);
	d->current = key;
	d->currentlen = keylen;
	hp = interpret(val, vallen);
	free(val);
	if (hp == NULL)
		*errp = __NSW_NOTFOUND;
	return (hp);
}

static struct rpcent *
interpret(val, len)
	char *val;
	int len;
{
	register struct rpcdata *d = _rpcdata();
	char *p;
	register char *cp, **q;
	int errp;

	if (d == 0)
		return (0);
	strncpy(d->line, val, len);
	p = d->line;
	d->line[len] = '\n';
	if (*p == '#')
		return (_getrpcent(&errp));
	cp = strpbrk(p, "#\n");
	if (cp == NULL)
		return (_getrpcent(&errp));
	*cp = '\0';
	cp = strpbrk(p, " \t");
	if (cp == NULL)
		return (_getrpcent(&errp));
	*cp++ = '\0';
	/* THIS STUFF IS INTERNET SPECIFIC */
	d->rpc.r_name = d->line;
	while (*cp == ' ' || *cp == '\t')
		cp++;
	d->rpc.r_number = atoi(cp);
	q = d->rpc.r_aliases = d->rpc_aliases;
	cp = strpbrk(cp, " \t");
	if (cp != NULL) 
		*cp++ = '\0';
	while (cp && *cp) {
		if (*cp == ' ' || *cp == '\t') {
			cp++;
			continue;
		}
		if (q < &(d->rpc_aliases[MAXALIASES - 1]))
			*q++ = cp;
		cp = strpbrk(cp, " \t");
		if (cp != NULL)
			*cp++ = '\0';
	}
	*q = NULL;
	return (&d->rpc);
}
