/*
 *	gethostent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)gethostent.c	1.5	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _gethostbyname = nis_gethostbyname
#pragma weak _gethostbyaddr = nis_gethostbyaddr
#pragma weak _gethostent = nis_gethostent
#pragma weak _sethostent = nis_sethostent
#pragma weak _endhostent = nis_endhostent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _gethostbyname nis_gethostbyname
#define _gethostbyaddr nis_gethostbyaddr
#define _gethostent nis_gethostent
#define _sethostent nis_sethostent
#define _endhostent nis_endhostent

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <rpcsvc/ypclnt.h>
#include <string.h>
#include <nsswitch.h>

/*
 * "nis" naming service specific host access routines.
 * These are called by the real front-end ones.
 * h_errno not defined in here. the front end
 * will derive (and set it) from the error
 * code we pass back.
 */

struct	hostent *_gethostent();
struct	hostent *_gethostbyname();
struct	hostent *_gethostbyaddr();

static struct hostdata {
	char	*current;
	int	currentlen;
	char	*host_aliases[MAXALIASES];
#define	HOSTADDRSIZE	4	/* assumed == sizeof u_long */
	char	hostaddr[MAXADDRS][HOSTADDRSIZE];
	char	*addr_list[MAXADDRS+1];
	char	line[BUFSIZ+1];
	struct	hostent host;
	char	*domain;
	char	*map;
} *hostdata, *_hostdata();
static	char *HOSTDB = "/etc/hosts";

extern char *inet_ntoa();

static	struct hostent *interpret();

/*
 * Internal routine to allocate hostdata on heap, instead of
 * putting lots of stuff into the data segment.
 */
static struct hostdata *
_hostdata()
{
	register struct hostdata *d = hostdata;

	if (d == 0) {
		d = (struct hostdata *)calloc(1, sizeof (struct hostdata));
		hostdata = d;
		(void) yp_get_default_domain(&d->domain);
	}
	return (d);
}

/*
 * NIS only implementation.
 */

struct hostent *
_gethostbyaddr(errp, addr, len, type)
	int *errp;
	char *addr;
	register int len, type;
{
	register struct hostdata *d = _hostdata();
	register struct hostent *p;
	char *adrstr, *val = NULL;
	int vallen;
	int stat;

	*errp = __NSW_NOTFOUND;
	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return ((struct hostent*)NULL);
	}
	d->map = "hosts.byaddr";

	_sethostent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return (NULL);
	/*try to yp_match it*/
	adrstr = inet_ntoa(*(struct in_addr *)addr);
	stat = yp_match(d->domain, d->map, adrstr, strlen(adrstr), 
				&val, &vallen);
	switch (stat) {
	    case 0:
		p = interpret(val, vallen);
		free(val);
		*errp = __NSW_SUCCESS;
		return(p);

		default:
		*errp = switch_err(stat);
		return(NULL);
	}
}

struct hostent *
_gethostbyname(errp, name)
	int *errp;
	register char *name;
{
	register struct hostdata *d = _hostdata();
	register struct hostent *p;
	register char *name2;
	char *val = NULL;
	int vallen, stat;

	*errp = __NSW_NOTFOUND;
	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return ((struct hostent*)NULL);
	}
	d->map = "hosts.byname";

	_sethostent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return (NULL);
	name2 = name;
	for (val=d->line; *name2; name2++)
		*val++ = isupper((unsigned char)*name2) ? tolower(*name2) : *name2;
	*val = '\0';
	stat = yp_match(d->domain, d->map,
		    d->line, val - d->line, &val, &vallen);
	switch (stat) {
	    case 0:
		*errp = __NSW_SUCCESS;
		p = interpret(val, vallen);
		free(val);
		return(p);

		default:
		*errp = switch_err(stat);
		return(NULL);
	}
}

_sethostent(errp, f)
int *errp;
int f;
{
	/* the stayopen arg is not really used here */
	register struct hostdata *d = _hostdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->current = NULL;
}

_endhostent(errp)
int *errp;
{
	register struct hostdata *d = _hostdata();

	if (d == 0)
		return;
	if (d->current)
		free(d->current);
	d->current = NULL;
	return;
}

struct hostent *
_gethostent(errp)
int *errp;
{
	register struct hostdata *d = _hostdata();
	struct hostent *hp;
	char *key = NULL, *val = NULL;
	int keylen, vallen, stat;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return ((struct hostent*)NULL);
	}
	d->map = "hosts.byaddr";

	if (d->current == NULL) {
		stat = yp_first(d->domain, d->map, &key, &keylen, 
				&val, &vallen);
	} else {
		stat = yp_next(d->domain, d->map,
		    d->current, d->currentlen, &key, &keylen, 
		    		&val, &vallen);
	}
	switch (stat) {
	    case YPERR_NOMORE:
		*errp = switch_err(stat);
		return(NULL);

	    case YPERR_KEY:
		*errp = switch_err(stat);
	    return(NULL); /* first might return this*/

	    case 0:
		if (d->current)
			free(d->current);
		d->current = key;
		d->currentlen = keylen;
		hp = interpret(val, vallen);
		free(val);
		return (hp);

		default:
		*errp = switch_err(stat);
		return(NULL);
	}
}

/*
 * Take the line read from /etc/hosts or from the NIS map, and parse it
 * into a hostent structure.  Multiple lines are used to encode multiple
 * addresses for the same name.  This should only happen when NIS talks to
 * the Domain Name Service, or our ypserv is really an NIS-plus server in
 * in disguise.
 */
static struct hostent *
interpret(val, len)
char	*val;
int	len;
{
	register struct hostdata *d = _hostdata();
	char *p, *z;
	register char *cp, **q;
	int i;

	if (d == 0)
		return (0);
	(void) strncpy(d->line, val, len);
	p = d->line;
	d->line[len] = '\n';
	d->line[len+1] = '\0';
	cp = strpbrk(p, "#\n");
	z = cp;
	if (*z == '#')
		z = strpbrk(cp, "\n");
	*cp = '\0';
	/* 
	 * This is what causes the blank line bug, we find the \n but no
	 * whitespace after it and return NULL. fixed by special casing the
	 * blank lines above.
	 */
	cp = strpbrk(p, " \t");
	if (cp == NULL)
		return (NULL);
	*cp++ = '\0';

	/* THIS STUFF IS INTERNET SPECIFIC */
	d->addr_list[0] = d->hostaddr[0];
	d->addr_list[1] = NULL;
	d->host.h_addr_list = d->addr_list;
	*((u_long *)d->hostaddr[0]) = inet_addr(p);
	d->host.h_length = HOSTADDRSIZE;
	d->host.h_addrtype = AF_INET;
	while (*cp == ' ' || *cp == '\t')
		cp++;
	d->host.h_name = cp;
	q = d->host.h_aliases = d->host_aliases;
	cp = strpbrk(cp, " \t");
	if (cp != NULL) 
		*cp++ = '\0';
	while (cp && *cp) {
		if (*cp == ' ' || *cp == '\t') {
			cp++;
			continue;
		}
		if (q < &(d->host_aliases[MAXALIASES - 1]))
			*q++ = cp;
		cp = strpbrk(cp, " \t");
		if (cp != NULL)
			*cp++ = '\0';
	}
	*q = NULL;
	
	/*
	 * Reached end of the line -- see if there are any more lines.
	 * At this point, z points to the END of the first line (\n character),
	 * i is the index of addr_list[]. (We only look at the addresses)
	 */
	i = 1;
	while (z) {
		cp = z+1;
		if (*cp == '\0')
			break;
		while (*cp == '\n' || *cp == ' ' || *cp == '\t')
			cp++;
		p = cp;
		cp = strpbrk(cp, " \t\n");
		if (cp == NULL)
			break;
		z = cp;
		if (*cp != '\n')
			z = strpbrk(cp, "\n");
		*cp = '\0';
		/*
		 * At this point p points to the start of the address,
		 * past any white space, cp points to the end, and
		 * z points to the end of the current line.
		 */
		d->addr_list[i] = d->hostaddr[i];
		*((u_long *)d->hostaddr[i]) = inet_addr(p);
		i++;
		d->addr_list[i] = NULL;
	}
	return (&d->host);
}
