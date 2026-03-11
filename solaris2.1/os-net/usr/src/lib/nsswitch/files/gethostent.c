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
#pragma weak _gethostbyname = files_gethostbyname
#pragma weak _gethostbyaddr = files_gethostbyaddr
#pragma weak _gethostent = files_gethostent
#pragma weak _sethostent = files_sethostent
#pragma weak _endhostent = files_endhostent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _gethostbyname files_gethostbyname
#define _gethostbyaddr files_gethostbyaddr
#define _gethostent files_gethostent
#define _sethostent files_sethostent
#define _endhostent files_endhostent

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <string.h>
#include <nsswitch.h>

/*
 * "file" naming service specific host access routines.
 * Will be called by the "real" front-end gethost*()
 * routines. h_errno declared in the front-end.
 * The front will set h_errno according to the switch
 * error we return in errp.
 */

struct hostent *_gethostent(), *_gethostbyname(), *_gethostbyaddr();
void _sethostent(), _endhostent();
extern int strcasecmp();

static struct hostdata {
	FILE	*hostf;
	int	stayopen;
	char	*host_aliases[MAXALIASES];
#define	HOSTADDRSIZE	4	/* assumed == sizeof u_long */
	char	hostaddr[MAXADDRS][HOSTADDRSIZE];
	char	*addr_list[MAXADDRS+1];
	char	line[BUFSIZ+1];
	struct	hostent host;
} *hostdata, *_hostdata();

static	char *HOSTDB = "/etc/hosts";
static	struct hostent *interpret();
static u_long inet_addr();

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
	}
	return (d);
}

/*
 * FILE only implementation.
 */

struct hostent *
_gethostbyaddr(errp, addr, len, type)
	register int *errp;
	char *addr;
	register int len, type;
{
	register struct hostent *p;
	char *adrstr, *val = NULL;
	int vallen;
	int stat;

	*errp = __NSW_NOTFOUND;

	_sethostent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _gethostent(errp)) {
		if (p->h_addrtype != type || p->h_length != len)
			continue;
		if (memcmp(p->h_addr_list[0], addr, len) == 0) {	
			*errp = __NSW_SUCCESS;
			break;
		}
	}
	if (!hostdata->stayopen)
		_endhostent(errp);
	return (p);
}

struct hostent *
_gethostbyname(errp, name)
	int *errp;
	register char *name;
{
	register struct hostent *p;
	register char **cp;
	register char *name2;
	char *val = NULL;
	int vallen,stat;

	*errp = __NSW_NOTFOUND;

	_sethostent(errp, 0);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);
	while (p = _gethostent(errp)) {
		if (strcasecmp(p->h_name, name) == 0) {
			*errp = __NSW_SUCCESS;
			break;
		}
		for (cp = p->h_aliases; *cp != 0; cp++)
			if (strcasecmp(*cp, name) == 0)	{
				*errp = __NSW_SUCCESS;
				goto found;
			}
	}

found:
	if (!hostdata->stayopen)
		_endhostent(errp);
	return (p);
}

void
_sethostent(errp, f)
int *errp;
int f;
{
	register struct hostdata *d = _hostdata();

	if (d == 0)
		return;
	if (d->hostf == NULL)
		d->hostf = fopen(HOSTDB, "r");
	else
		rewind(d->hostf); /*if it's open rewind it*/
	if (!d->hostf)
		*errp = __NSW_UNAVAIL;
	d->stayopen |= f;
	return;
}

void
_endhostent(errp)
int *errp;
{
	register struct hostdata *d = _hostdata();

	if (d == 0)
		return;
	if (d->hostf) { /* We must close it irrespective of stayopen */
		(void) fclose(d->hostf);
		d->hostf = NULL;
	}
	d->stayopen = 0;
	return;
}

struct hostent *
_gethostent(errp)
	int *errp;
{
	register struct hostdata *d = _hostdata();
	struct hostent *hp;

	if (d == 0)
		return ((struct hostent*)NULL);
	if (d->hostf == NULL && (d->hostf = fopen(HOSTDB, "r")) == NULL)
		return (NULL);
	if (fgets(d->line, BUFSIZ, d->hostf) == NULL) {
		*errp = __NSW_NOTFOUND;
		return (NULL);
	}
	hp = interpret(d->line, strlen(d->line));
	if (hp == NULL)
		*errp = __NSW_NOTFOUND;
	return(hp);
}

/*
 * Take the line read from /etc/hosts and parse it into a hostent structure.  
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
	int errp;

	if (d == 0)
		return (0);
	(void) strncpy(d->line, val, len);
	p = d->line;
	d->line[len] = '\n';
	d->line[len+1] = '\0';
	/*
	 * Note that these are recursive calls, and thus should only
	 * happen when reading /etc/hosts.
	 */
	if ((*p == '#') || (*p == '\n')) /* Check for special cases */
		return (_gethostent(&errp));
	cp = strpbrk(p, "#\n");
	if (cp == NULL)
		return (_gethostent(&errp));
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
	return (&d->host);
}

/*
 * Internet address interpretation routine.
 * All the network library routines call this
 * routine to interpret entries in the data bases
 * which are expected to be an address.
 * The value returned is in network order.
 *
 * Duplicated here to avoid dependecy on libnsl.
 */
static u_long
inet_addr(cp)
	register char *cp;
{
	register u_long val, base, n;
	register char c;
	u_long parts[4], *pp = parts;

again:
	/*
	 * Collect number up to ``.''.
	 * Values are specified as for C:
	 * 0x=hex, 0=octal, other=decimal.
	 */
	val = 0; base = 10;
	if (*cp == '0') {
		if (*++cp == 'x' || *cp == 'X')
			base = 16, cp++;
		else
			base = 8;
	}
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
		/*
		 * Internet format:
		 *	a.b.c.d
		 *	a.b.c	(with c treated as 16-bits)
		 *	a.b	(with b treated as 24 bits)
		 */
		if (pp >= parts + 4)
			return (-1);
		*pp++ = val, cp++;
		goto again;
	}
	/*
	 * Check for trailing characters.
	 */
	if (*cp && !isspace(*cp))
		return (-1);
	*pp++ = val;
	/*
	 * Concoct the address according to
	 * the number of parts specified.
	 */
	n = pp - parts;
	switch (n) {

	case 1:				/* a -- 32 bits */
		val = parts[0];
		break;

	case 2:				/* a.b -- 8.24 bits */
		val = (parts[0] << 24) | (parts[1] & 0xffffff);
		break;

	case 3:				/* a.b.c -- 8.8.16 bits */
		val = (parts[0] << 24) | ((parts[1] & 0xff) << 16) |
			(parts[2] & 0xffff);
		break;

	case 4:				/* a.b.c.d -- 8.8.8.8 bits */
		val = (parts[0] << 24) | ((parts[1] & 0xff) << 16) |
		      ((parts[2] & 0xff) << 8) | (parts[3] & 0xff);
		break;

	default:
		return (-1);
	}
	val = htonl(val);
	return (val);
}
