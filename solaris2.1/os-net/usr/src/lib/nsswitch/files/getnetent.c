/*
 *	getnetent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getnetent.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getnetbyaddr = files_getnetbyaddr
#pragma weak _getnetbyname = files_getnetbyname
#pragma weak _getnetent = files_getnetent
#pragma weak _setnetent = files_setnetent
#pragma weak _endnetent = files_endnetent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getnetbyaddr files_getnetbyaddr
#define _getnetbyname files_getnetbyname
#define _getnetent files_getnetent
#define _setnetent files_setnetent
#define _endnetent files_endnetent

#include <stdio.h>
#include <sys/types.h>
#include <ctype.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct netdata {
	FILE	*netf;
	int	stayopen;
	char	*net_aliases[MAXALIASES];
	struct	netent net;
	char	line[BUFSIZ+1];
	char	ntoabuf[16];
} *netdata, *_netdata();
static	char *NETWORKS = "/etc/networks";

struct netent *_getnetbyaddr(), *_getnetbyname(), *_getnetent();
void _setnetent(), _endnetent();

static	struct netent *interpret();

static struct netdata *
_netdata()
{
	register struct netdata *d = netdata;

	if (d == 0) {
		d = (struct netdata *)calloc(1, sizeof (struct netdata));
		netdata = d;
	}
	return (d);
}

struct netent *
_getnetbyaddr(errp, anet, type)
	int *errp;
	int anet, type;
{
	register struct netent *p;

	_setnetent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getnetent(errp)) {
		if (p->n_addrtype == type && p->n_net == anet)
			break;
	}
	if (!netdata->stayopen)
		_endnetent(errp);
	return (p);
}

struct netent *
_getnetbyname(errp, name)
	int *errp;
	register char *name;
{
	register struct netent *p;
	register char **cp;

	_setnetent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _getnetent(errp)) {
		if (strcasecmp(p->n_name, name) == 0)
			break;
		for (cp = p->n_aliases; *cp != 0; cp++)
			if (strcasecmp(*cp, name) == 0)
				goto found;
	}
found:
	if (!netdata->stayopen)
		_endnetent(errp);
	return (p);
}

void
_setnetent(errp, f)
	int *errp;
	int f;
{
	register struct netdata *d = _netdata();

	if (d == 0)
		return;
	if (d->netf == NULL)
		d->netf = fopen(NETWORKS, "r");
	else
		rewind(d->netf);
	if (!d->netf)
		*errp = __NSW_UNAVAIL;
	d->stayopen |= f;
}

void
_endnetent()
{
	register struct netdata *d = _netdata();

	if (d == 0)
		return;
	if (d->netf) {
		(void) fclose(d->netf);
		d->netf = NULL;
	}
	d->stayopen = 0;
	return;
}

struct netent *
_getnetent(errp)
	int *errp;
{
	register struct netdata *d = _netdata();
	struct netent *net;

	if (d == 0)
		return (0);
	if (d->netf == NULL && (d->netf = fopen(NETWORKS, "r")) == NULL)
		return (NULL);
	if (fgets(d->line, BUFSIZ, d->netf) == NULL) {
		*errp = __NSW_NOTFOUND;
		return (NULL);
	}
	net = interpret(d->line, strlen(d->line));
	if (net == NULL)
		*errp = __NSW_NOTFOUND;
	return(net);
}

static struct netent *
interpret(val, len)
	char *val;
{
	register struct netdata *d = _netdata();
	char *p;
	register char *cp, **q;
	int errp;

	if (d == 0)
		return (0);
	(void) strncpy(d->line, val, len);
	p = d->line;
	d->line[len] = '\n';
	if (*p == '#')
		return (_getnetent(&errp));
	cp = strpbrk(p, "#\n");
	if (cp == NULL)
		return (_getnetent(&errp));
	*cp = '\0';
	d->net.n_name = p;
	cp = strpbrk(p, " \t");
	if (cp == NULL)
		return (_getnetent(&errp));
	*cp++ = '\0';
	while (*cp == ' ' || *cp == '\t')
		cp++;
	p = strpbrk(cp, " \t");
	if (p != NULL)
		*p++ = '\0';
	d->net.n_net = inet_network(cp);
	d->net.n_addrtype = AF_INET;
	q = d->net.n_aliases = d->net_aliases;
	if (p != NULL) 
		cp = p;
	while (cp && *cp) {
		if (*cp == ' ' || *cp == '\t') {
			cp++;
			continue;
		}
		if (q < &d->net_aliases[MAXALIASES - 1])
			*q++ = cp;
		cp = strpbrk(cp, " \t");
		if (cp != NULL)
			*cp++ = '\0';
	}
	*q = NULL;
	return (&d->net);
}

/*
 * Internet network address interpretation routine.
 * The library routines call this routine to interpret
 * network numbers.
 */
static u_long
inet_network(cp)
	register char *cp;
{
	register u_long val, base, n;
	register char c;
	u_long parts[4], *pp = parts;
	register int i;

again:
	val = 0; base = 10;
	if (*cp == '0')
		base = 8, cp++;
	if (*cp == 'x' || *cp == 'X')
		base = 16, cp++;
	while (c = *cp) {
		if (isdigit(c)) {
			if ((c - '0') >= base)
			    break;
			val = (val * base) + (c - '0');
			cp++;
			continue;
		}
		if (base == 16 && isxdigit(c)) {
			val = (val << 4) + (c + 10 - (islower(c) ? 'a' : 'A'));
			cp++;
			continue;
		}
		break;
	}
	if (*cp == '.') {
		if (pp >= parts + 4)
			return (-1);
		*pp++ = val, cp++;
		goto again;
	}
	if (*cp && !isspace(*cp))
		return (-1);
	*pp++ = val;
	n = pp - parts;
	if (n > 4)
		return (-1);
	for (val = 0, i = 0; i < n; i++) {
		val <<= 8;
		val |= parts[i] & 0xff;
	}
	return (val);
}
