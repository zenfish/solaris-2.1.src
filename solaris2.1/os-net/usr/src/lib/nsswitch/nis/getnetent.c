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
#pragma weak _getnetbyaddr = nis_getnetbyaddr
#pragma weak _getnetbyname = nis_getnetbyname
#pragma weak _getnetent = nis_getnetent
#pragma weak _setnetent = nis_setnetent
#pragma weak _endnetent = nis_endnetent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getnetbyaddr nis_getnetbyaddr
#define _getnetbyname nis_getnetbyname
#define _getnetent nis_getnetent
#define _setnetent nis_setnetent
#define _endnetent nis_endnetent

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <rpcsvc/ypclnt.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <nsswitch.h>

/*
 * Internet version.
 */
static struct netdata {
	char	*current;
	int	currentlen;
	char	*net_aliases[MAXALIASES];
	struct	netent net;
	char	line[BUFSIZ+1];
	char	*map;
	char	*domain;
	char	ntoabuf[16];
} *netdata, *_netdata();

struct netent *_getnetbyaddr(), *_getnetbyname(), *_getnetent();
void _setnetent(), _endnetent();

static struct netent *interpret();
static char *nettoa();

static struct netdata *
_netdata()
{
	register struct netdata *d = netdata;

	if (d == 0) {
		d = (struct netdata *)calloc(1, sizeof (struct netdata));
		netdata = d;
		(void) yp_get_default_domain(&d->domain);
	}
	return (d);
}

struct netent *
_getnetbyaddr(errp, anet, type)
	int *errp;
	int anet, type;
{
	register struct netdata *d = _netdata();
	register struct netent *p = NULL;
	char *adrstr, *val = NULL;
	int vallen;
	int reason;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	d->map = "networks.byaddr";
	_setnetent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	adrstr = nettoa(anet);
	if (!(reason = yp_match(d->domain, d->map,
	    adrstr, strlen(adrstr), &val, &vallen))) {
		p = interpret(val, vallen);
		free(val);
	}
	*errp = switch_err(reason);
	_endnetent(errp);
	return (p);
}

struct netent *
_getnetbyname(errp, name)
	int *errp;
	register char *name;
{
	register struct netdata *d = _netdata();
	register struct netent *p = NULL;
	register char **cp;
	char *val = NULL;
	int vallen;
	int reason;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	d->map = "networks.byname";
	_setnetent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	if (!(reason = yp_match(d->domain, d->map,
	    name, strlen(name), &val, &vallen))) {
		p = interpret(val, vallen);
		free(val);
	}
	*errp = switch_err(reason);
	_endnetent(errp);
	return (p);
}

void
_setnetent(errp, f)
	int *errp;
	int f;
{
	register struct netdata *d = _netdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	if (d->current)
		free(d->current);
	d->current = NULL;
}

void
_endnetent(errp)
int *errp;
{
	register struct netdata *d = _netdata();

	if (d == 0)
		return;
	if (d->current) {
		free(d->current);
		d->current = NULL;
	}
	return;
}

char	*BYADDR = "networks.byaddr";

struct netent *
_getnetent(errp)
int *errp;
{
	register struct netdata *d = _netdata();
	char *key = NULL, *val = NULL;
	int keylen, vallen;
	struct netent *np;
	int reason;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	d->map = "networks.byaddr";

	if (d->current == NULL) {
		if (reason = yp_first(d->domain, d->map,
		    &key, &keylen, &val, &vallen)) {
				*errp = switch_err(reason);
				return (NULL);
			}
	} else {
		if (reason=yp_next(d->domain, d->map,
		    d->current, d->currentlen, &key, &keylen, &val, &vallen)) {
				*errp = switch_err(reason);
				return (NULL);
			}
	}
	if (d->current)
		free(d->current);
	d->current = key;
	d->currentlen = keylen;
	np = interpret(val, vallen);
	free(val);
	if (np == NULL)
		*errp = __NSW_NOTFOUND;
	return (np);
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
 * Takes an unsigned integer in host order, and returns a printable
 * string for it as a network number.  To allow for the possibility of
 * naming subnets, only trailing dot-zeros are truncated.
 */
static
char *
nettoa(anet)
	int anet;
{
	register struct netdata *d = _netdata();
	char *p;
	struct in_addr in;
	int addr;

	if (d == 0)
		return (NULL);
	in = inet_makeaddr(anet, INADDR_ANY);
	addr = in.s_addr;
	(void) strcpy(d->ntoabuf, inet_ntoa(in));
	if ((IN_CLASSA_HOST & htonl(addr))==0) {
		p = strchr(d->ntoabuf, '.');
		if (p == NULL)
			return (NULL);
		*p = 0;
	} else if ((IN_CLASSB_HOST & htonl(addr))==0) {
		p = strchr(d->ntoabuf, '.');
		if (p == NULL)
			return (NULL);
		p = strchr(p+1, '.');
		if (p == NULL)
			return (NULL);
		*p = 0;
	} else if ((IN_CLASSC_HOST & htonl(addr))==0) {
		p = strrchr(d->ntoabuf, '.');
		if (p == NULL)
			return (NULL);
		*p = 0;
	}
	return (d->ntoabuf);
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


/*
 * Formulate an Internet address from network + host.  Used in
 * building addresses stored in the ifnet structure.
 */
static struct in_addr
inet_makeaddr(net, host)
	int net, host;
{
	u_long addr;

	if (net < 128)
		addr = (net << IN_CLASSA_NSHIFT) | (host & IN_CLASSA_HOST);
	else if (net < 65536)
		addr = (net << IN_CLASSB_NSHIFT) | (host & IN_CLASSB_HOST);
	else
		addr = (net << IN_CLASSC_NSHIFT) | (host & IN_CLASSC_HOST);
	addr = htonl(addr);
	return (*(struct in_addr *)&addr);
}

