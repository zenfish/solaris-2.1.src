/*
 *	getrpcent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getrpcent.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getrpcbynumber = files_getrpcbynumber
#pragma weak _getrpcbyname = files_getrpcbyname
#pragma weak _getrpcent = files_getrpcent
#pragma weak _setrpcent = files_setrpcent
#pragma weak _endrpcent = files_endrpcent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getrpcbynumber files_getrpcbynumber
#define _getrpcbyname files_getrpcbyname
#define _getrpcent files_getrpcent
#define _setrpcent files_setrpcent
#define _endrpcent files_endrpcent

#include <stdio.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <rpc/rpcent.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct rpcdata {
	FILE	*rpcf;
	int	stayopen;
	char	*rpc_aliases[MAXALIASES];
	struct	rpcent rpc;
	char	line[BUFSIZ+1];
} *rpcdata, *_rpcdata();
static char *RPCDB = "/etc/rpc";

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
	}
	return (d);
}

struct rpcent *
_getrpcbynumber(errp, number)
	int *errp;
	register int number;
{
	register struct rpcent *p;

	_setrpcent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getrpcent(errp)) {
		if (p->r_number == number)
			break;
	}
	if (!rpcdata->stayopen)
		_endrpcent(errp);
	return (p);
}

struct rpcent *
_getrpcbyname(errp, name)
	int *errp;
	char *name;
{
	struct rpcent *rpc;
	char **rp;

	_setrpcent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while(rpc = _getrpcent(errp)) {
		if (strcmp(rpc->r_name, name) == 0) {
			if (!rpcdata->stayopen)
				_endrpcent();
			return (rpc);

		}
		for (rp = rpc->r_aliases; *rp != NULL; rp++) {
			if (strcmp(*rp, name) == 0) {
				if (!rpcdata->stayopen)
					_endrpcent();
				return (rpc);
			}
		}
	}
	if (!rpcdata->stayopen)
		_endrpcent(errp);
	return (NULL);
}

void
_setrpcent(errp, f)
	int *errp;
	int f;
{
	register struct rpcdata *d = _rpcdata();

	if (d == 0)
		return;
	if (d->rpcf == NULL)
		d->rpcf = fopen(RPCDB, "r");
	else
		rewind(d->rpcf);
	if (d->rpcf == NULL)
		*errp = __NSW_UNAVAIL;
	d->stayopen |= f;
	return;
}

void
_endrpcent(errp)
	int *errp;
{
	register struct rpcdata *d = _rpcdata();

	if (d == 0)
		return;
	if (d->rpcf) {
		fclose(d->rpcf);
		d->rpcf = NULL;
	}
	d->stayopen = 0;
	return;
}

struct rpcent *
_getrpcent(errp)
	int *errp;
{
	register struct rpcdata *d = _rpcdata();
	struct rpcent *rp;

	if (d == 0)
		return (0);
	if (d->rpcf == NULL && (d->rpcf = fopen(RPCDB, "r")) == NULL) {
		*errp = __NSW_UNAVAIL;
		return (NULL);
	}
	if (fgets(d->line, BUFSIZ, d->rpcf) == NULL) {
		*errp = __NSW_NOTFOUND;
		return (NULL);
	}
	rp = interpret(d->line, strlen(d->line));
	if (rp == NULL)
		*errp = __NSW_NOTFOUND;
	return(rp);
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
