/*
 *	gethostent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)gethostent.c	1.4	92/07/14 SMI"

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <string.h>
#include <arpa/nameser.h>
#include <resolv.h>
#include <nsswitch.h>

/*
 * "file" naming service specific host access routines.
 * Will be called by the "real" front-end gethost*()
 * routines. h_errno declared in the front-end.
 * The front will set h_errno according to the switch
 * error we return in errp.
 */

#ifdef PIC
#pragma weak _gethostbyname = dns_gethostbyname
#pragma weak _gethostbyaddr = dns_gethostbyaddr
#pragma weak _gethostent = dns_gethostent
#pragma weak _sethostent = dns_sethostent
#pragma weak _endhostent = dns_endhostent
#endif

#define _gethostbyname dns_gethostbyname
#define _gethostbyaddr dns_gethostbyaddr
#define _gethostent dns_gethostent
#define _sethostent dns_sethostent
#define _endhostent dns_endhostent

struct hostent *_gethostent(), *_gethostbyname(), *_gethostbyaddr();
void _sethostent(), _endhostent();
extern int strcasecmp();

int h_errno;
extern errno;

#if PACKETSZ > 1024
#define MAXPACKET PACKETSZ
#else
#define MAXPACKET 1024
#endif

static struct hostdata {
	int	stayopen;
	char	*host_aliases[MAXALIASES];
#define	HOSTADDRSIZE	4	/* assumed == sizeof u_long */
	char	hostaddr[MAXADDRS][HOSTADDRSIZE];
	char	*addr_list[MAXADDRS+1];
	char	line[BUFSIZ+1];
	struct	hostent host;
} *hostdata, *_hostdata();

static struct hostent host;

typedef union {
    HEADER hdr;
    u_char buf[MAXPACKET];
} querybuf;

typedef union {
    long al;
    char ac;
} align;

static u_long inet_addr();
static struct in_addr host_addr;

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
		if (res_init() == -1)
			return ((struct hostdata *)-1);
	}
	return (d);
}

static struct hostent *
getanswer(answer, anslen, iquery)
	querybuf *answer;
	int anslen;
	int iquery;
{
	register HEADER *hp;
	register u_char *cp;
	register int n;
	u_char *eom;
	char *bp, **ap;
	int type, class, buflen, ancount, qdcount;
	int haveanswer, getclass = C_ANY;
	char **hap;
	struct hostdata *d = _hostdata();

	eom = answer->buf + anslen;
	/*
	 * find first satisfactory answer
	 */
	hp = &answer->hdr;
	ancount = ntohs(hp->ancount);
	qdcount = ntohs(hp->qdcount);
	bp = d->line;
	buflen = BUFSIZ;
	cp = answer->buf + sizeof(HEADER);
	if (qdcount) {
		if (iquery) {
			if ((n = dn_expand((char *)answer->buf, eom,
			     cp, bp, buflen)) < 0) {
				h_errno = NO_RECOVERY;
				return ((struct hostent *) NULL);
			}
			cp += n + QFIXEDSZ;
			host.h_name = bp;
			n = strlen(bp) + 1;
			bp += n;
			buflen -= n;
		} else
			cp += dn_skipname(cp, eom) + QFIXEDSZ;
		while (--qdcount > 0)
			cp += dn_skipname(cp, eom) + QFIXEDSZ;
	} else if (iquery) {
		if (hp->aa)
			h_errno = HOST_NOT_FOUND;
		else
			h_errno = TRY_AGAIN;
		return ((struct hostent *) NULL);
	}
	ap = d->host_aliases;
	*ap = NULL;
	host.h_aliases = d->host_aliases;
	hap = d->addr_list;
	*hap = NULL;
#if BSD >= 43 || defined(h_addr)	/* new-style hostent structure */
	host.h_addr_list = d->addr_list;
#endif
	haveanswer = 0;
	while (--ancount >= 0 && cp < eom) {
		if ((n = dn_expand((char *)answer->buf, eom, cp, bp, buflen)) < 0)
			break;
		cp += n;
		type = _getshort(cp);
 		cp += sizeof(u_short);
		class = _getshort(cp);
 		cp += sizeof(u_short) + sizeof(u_long);
		n = _getshort(cp);
		cp += sizeof(u_short);
		if (type == T_CNAME) {
			cp += n;
			if (ap >= &(d->host_aliases[MAXALIASES-1]))
				continue;
			*ap++ = bp;
			n = strlen(bp) + 1;
			bp += n;
			buflen -= n;
			continue;
		}
		if (iquery && type == T_PTR) {
			if ((n = dn_expand((char *)answer->buf, eom,
			    cp, bp, buflen)) < 0) {
				cp += n;
				continue;
			}
			cp += n;
			host.h_name = bp;
			return(&host);
		}
		if (iquery || type != T_A)  {
#ifdef DEBUG
			if (_res.options & RES_DEBUG)
				printf("unexpected answer type %d, size %d\n",
					type, n);
#endif
			cp += n;
			continue;
		}
		if (haveanswer) {
			if (n != host.h_length) {
				cp += n;
				continue;
			}
			if (class != getclass) {
				cp += n;
				continue;
			}
		} else {
			host.h_length = n;
			getclass = class;
			host.h_addrtype = (class == C_IN) ? AF_INET : AF_UNSPEC;
			if (!iquery) {
				host.h_name = bp;
				bp += strlen(bp) + 1;
			}
		}

		bp += sizeof(align) - ((u_long)bp % sizeof(align));

		if (bp + n >= &d->line[BUFSIZ]) {
#ifdef DEBUG
			if (_res.options & RES_DEBUG)
				printf("size (%d) too big\n", n);
#endif
			break;
		}
#ifdef SYSV
		memcpy(*hap++ = bp, cp, n);
#else
		bcopy(cp, *hap++ = bp, n);
#endif
		bp +=n;
		cp += n;
		haveanswer++;
	}
	if (haveanswer) {
		*ap = NULL;
#if BSD >= 43 || defined(h_addr)	/* new-style hostent structure */
		*hap = NULL;
#else
		host.h_addr = d->addr_list[0];
#endif
		return (&host);
	} else {
		h_errno = TRY_AGAIN;
		return ((struct hostent *) NULL);
	}
}

/*
 * Internet Name Domain Server (DNS) only implementation.
 */
struct hostent *
_gethostbyaddr(errp, addr, len, type)
	register int *errp;
	char *addr;
	int len, type;
{
	struct hostdata *d = _hostdata();
	int n;
	querybuf buf;
	register struct hostent *hp;
	char qbuf[MAXDNAME];

	*errp = __NSW_NOTFOUND;

	if ((d == (struct hostdata *)-1) || (d == (struct hostdata *)0)) {
		*errp = __NSW_UNAVAIL;
                return ((struct hostent *) NULL);
	}

	if (type != AF_INET) {
		*errp = __NSW_UNAVAIL;
                return ((struct hostent *) NULL);
	}
	if (len != 4) {	/* Internet address are only 4 octets (not bytes, */
		*errp = __NSW_UNAVAIL;/* octets some bytes aren't 8 bits) */
                return ((struct hostent *) NULL);
	}
	(void)sprintf(qbuf, "%u.%u.%u.%u.in-addr.arpa",
		((unsigned)addr[3] & 0xff),
		((unsigned)addr[2] & 0xff),
		((unsigned)addr[1] & 0xff),
		((unsigned)addr[0] & 0xff));
	n = res_query(qbuf, C_IN, T_PTR, (char *)&buf, sizeof(buf));
	if (n < 0) {
#ifdef DEBUG
		if (_res.options & RES_DEBUG)
			printf("res_query failed\n");
#endif
		switch (h_errno) {
			case HOST_NOT_FOUND:
					*errp = __NSW_NOTFOUND;
					break;
			case TRY_AGAIN:
					*errp = __NSW_TRYAGAIN;
					break;
			case NO_RECOVERY:
					*errp = __NSW_UNAVAIL;
					break;
			case NO_DATA:
					*errp = __NSW_NODATA;
					break;
		}
		return ((struct hostent *) NULL);
	}
	hp = getanswer(&buf, n, 1);
	if (hp == NULL)
		return ((struct hostent *) NULL);
	hp->h_addrtype = type;
	hp->h_length = len;
	d->addr_list[0] = (char *)&host_addr;
	d->addr_list[1] = (char *)0;
	host_addr = *(struct in_addr *)addr;
#if BSD < 43 && !defined(h_addr)	/* new-style hostent structure */
	hp->h_addr = d->addr_list[0];
#endif
	*errp = __NSW_SUCCESS;
	return(hp);
}

struct hostent *
_gethostbyname(errp, name)
	int *errp;
	register char *name;
{
	register struct hostent *hp;
	struct hostdata *d = _hostdata();
	querybuf buf;
	register char *cp;
	int n;

	*errp = __NSW_NOTFOUND;

	if ((d == (struct hostdata *)-1) || (d == (struct hostdata *)0)) {
		*errp = __NSW_UNAVAIL;
                return ((struct hostent *) NULL);
	}

	/*
	 * disallow names consisting only of digits/dots, unless
	 * they end in a dot.
	 */
	if (isdigit(name[0]))
		for (cp = name;; ++cp) {
			if (!*cp) {
				if (*--cp == '.')
					break;
				/*
				 * All-numeric, no dot at the end.
				 * Fake up a hostent as if we'd actually
				 * done a lookup.  What if someone types
				 * 255.255.255.255?  The test below will
				 * succeed spuriously... ???
				 */
				if ((host_addr.s_addr = inet_addr(name)) == -1) {
					h_errno = HOST_NOT_FOUND;
					return((struct hostent *) NULL);
				}
				host.h_name = name;
				host.h_aliases = d->host_aliases;
				d->host_aliases[0] = NULL;
				host.h_addrtype = AF_INET;
				host.h_length = sizeof(u_long);
				d->addr_list[0] = (char *)&host_addr;
				d->addr_list[1] = (char *)0;
#if BSD >= 43 || defined(h_addr)	/* new-style hostent structure */
				host.h_addr_list = d->addr_list;
#else
				host.h_addr = d->addr_list[0];
#endif
				return (&host);
			}
			if (!isdigit(*cp) && *cp != '.') 
				break;
		}

	if ((n = res_search(name, C_IN, T_A, buf.buf, sizeof(buf))) < 0) {
#ifdef DEBUG
		if (_res.options & RES_DEBUG)
			printf("res_search failed\n");
#endif
		switch (h_errno) {
			case HOST_NOT_FOUND:
					*errp = __NSW_NOTFOUND;
					break;
			case TRY_AGAIN:
					*errp = __NSW_TRYAGAIN;
					break;
			case NO_RECOVERY:
					*errp = __NSW_UNAVAIL;
					break;
			case NO_DATA:
					*errp = __NSW_NODATA;
					break;
		}
		return ((struct hostent *) NULL);
	}
	hp = getanswer(&buf, n, 0);
	if (hp == NULL)
		return ((struct hostent *) NULL);

	*errp = __NSW_SUCCESS;
	return(hp);
}

void
_sethostent(errp, stayopen)
int *errp;
int stayopen;
{
	register struct hostdata *d = _hostdata();

	if ((d == (struct hostdata *)-1) || (d == (struct hostdata *)0)) {
		*errp = __NSW_UNAVAIL;
                return;
	}
/*
	if (stayopen)
		_res.options |= RES_STAYOPEN | RES_USEVC;
*/
	*errp = __NSW_SUCCESS;
	return;
}

void
_endhostent(errp)
int *errp;
{
	register struct hostdata *d = _hostdata();

	if ((d == (struct hostdata *)-1) || (d == (struct hostdata *)0)) {
		*errp = __NSW_UNAVAIL;
                return;
	}
/*
	_res.options &= ~(RES_STAYOPEN | RES_USEVC);
*/
	_res_close();
	*errp = __NSW_SUCCESS;
	return;
}

void
_sethostfile(errp, name)
int *errp;
char *name;
{
#ifdef lint
name = name;
#endif
	*errp = __NSW_SUCCESS;
	return;
}

struct hostent *
_gethostent(errp)
	int *errp;
{
	*errp = __NSW_UNAVAIL;
	return ((struct hostent*)NULL);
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
