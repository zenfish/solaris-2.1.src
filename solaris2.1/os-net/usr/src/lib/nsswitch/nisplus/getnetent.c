/*
 *	getnetent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getnetent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getnetbyname = nisplus_getnetbyname
#pragma weak _getnetbyaddr = nisplus_getnetbyaddr
#pragma weak _getnetent    = nisplus_getnetent
#pragma weak _setnetent    = nisplus_setnetent
#pragma weak _endnetent    = nisplus_endnetent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getnetbyname nisplus_getnetbyname
#define _getnetbyaddr nisplus_getnetbyaddr
#define _getnetent    nisplus_getnetent
#define _setnetent    nisplus_setnetent
#define _endnetent    nisplus_endnetent

#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <nsswitch.h>
#include "nisplus_common.h"
#include "nisplus_tables.h"

static struct netent *interpret_net();

#define USE_LOCAL_INET_ROUTINES

void _setnetent();
void _endnetent();

static struct netdata {
	int	stayopen;
	nis_libcinfo	ni;
	char	*net_aliases[MAXALIASES+1];
	char	namebuf[BUFSIZ];	/* BUFSIZ made more sense in the */
					/*   file-based version, but...  */
	struct	netent net;
#ifdef USE_LOCAL_INET_ROUTINES
	char	ntoabuf[16];
#endif USE_LOCAL_INET_ROUTINES
} *netdata, *_netdata();

static struct netdata *
_netdata()
{
	register struct netdata *d = netdata;

	if (d == 0) {
		d = (struct netdata *)calloc(1, sizeof (struct netdata));
		if (d == 0) {
			return 0;
		}
		if (nis_libcinfo_init(&d->ni, NT_NET_RDN) == 0) {
			free(d);
			return 0;
		}
		netdata = d;
	}
	return d;
}

#ifdef  USE_LOCAL_INET_ROUTINES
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
#endif USE_LOCAL_INET_ROUTINES

struct netent *
_getnetbyaddr(errp, anet, type)
	int *errp;
	int anet;
	int type;
{
	struct netdata *d = _netdata();
	struct netent  *e = 0;
	nis_result	*r;
	char		*astr;

	astr = nettoa(anet);

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setnetent(errp, 0);		/* ==== Sure? */
	if (*errp == __NSW_UNAVAIL) {	/* ==== or any non-SUCCESS */
		return 0;
	}

	r = nisplus_match(&d->ni, NT_NET_TAG_ADDR, astr, strlen(astr) + 1);
	e = interpret_net(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

struct netent *
_getnetbyname(errp, name)
	int *errp;
	char *name;
{
	struct netdata *d = _netdata();
	struct netent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	_setnetent(errp, 0);
	if (*errp == __NSW_UNAVAIL) {	/* ==== see getnetbyaddr above */
		return 0;
	}
	r = nisplus_match(&d->ni, NT_NET_TAG_NAME, name, strlen(name) + 1);
	e = interpret_net(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	/* ==== if (!d->stayopen) _endent(errp)? */
	return e;
}

void
_setnetent(errp, stayopen)
	int *errp;
	int stayopen;
{
	/* the stayopen arg is not really used here */
	struct netdata *d = _netdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen |= stayopen;
	nis_cursor_set_first(&d->ni.cursor);
	return;
}

void
_endnetent(errp)
	int *errp;
{
	struct netdata *d = _netdata();

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	d->stayopen = 0;
	nis_cursor_free(&d->ni.cursor);
	return;
}

struct netent *
_getnetent(errp)
	int *errp;
{
	struct netdata *d = _netdata();
	struct netent  *e = 0;
	nis_result	*r;

	if (d == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	r = nis_cursor_getXXXent(&d->ni.cursor, d->ni.table_name);
	e = interpret_net(errp, d, r);
	if (r != 0) {
		nis_freeresult(r);
	}
	return e;
}

static struct netent *
interpret_net(errp, d, r)
	int		*errp;
	struct netdata *d;
	nis_result	*r;
{
	nis_object	*obj;
	int		nobj;
	int		nnames;
	char		*p;
	char		*endbuf;

	if (d == 0 || r == 0) {
		*errp = __NSW_UNAVAIL;
		return 0;
	}
	*errp = table_error_to_switch(NIS_RES_STATUS(r));
	if (*errp != __NSW_SUCCESS) {
		return 0;
	}

	obj  = NIS_RES_OBJECT(r);
	nobj = NIS_RES_NUMOBJ(r);

	if (nobj == 0) {
		/* NIS+ must be curdled, no? */
		*errp = __NSW_UNAVAIL;
		return 0;
	}

	nnames = 0;
	d->net.n_name = 0;
	d->net.n_net  = (u_long)-1;
	p = d->namebuf;
	endbuf = p + sizeof(d->namebuf);
	
	for ( ; nobj > 0 ; obj++, nobj-- ) {
		struct entry_col *ecol;
		char *val;
		int   len;

#define EC_LEN(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_len)
#define EC_VAL(ecp,ndx)		((ecp)[ndx].ec_value.ec_value_val)
#define EC_SET(ecp,ndx,l,v)	((l) = EC_LEN(ecp,ndx), (v) = EC_VAL(ecp,ndx))

		if (obj->zo_data.zo_type != ENTRY_OBJ ||
		    /* ==== should check entry type? */
		    obj->EN_data.en_cols.en_cols_len < NT_NET_COL) {
			/* ==== ?? namespace is curdled, should do UNAVAIL ??*/
			continue;
		}
		ecol = obj->EN_data.en_cols.en_cols_val;

		/* Canonical name: */
		EC_SET(ecol, NT_NET_NDX_CNAME, len, val);
		if (d->net.n_name == 0) {
			if (len > 1 && p + len <= endbuf) {
				d->net.n_name = p;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* ==== else cname is bogus; should complain? */
		}
		/*
		 * ... else could check that all cnames are the same, but what
		 *     would we do if they were not?
		 */

		/* Netname aliases: */
		EC_SET(ecol, NT_NET_NDX_NAME, len, val);
		if (nnames < MAXALIASES &&
		    p + len <= endbuf &&
		    (d->net.n_name==0 || strcmp(d->net.n_name, val) != 0)) {
			int i;
			for (i = 0; i < nnames; i++) {
				if (strcmp(d->net_aliases[i], val) == 0) {
					break;
				}
			}
			if (i >= nnames) {
				d->net_aliases[nnames] = p;
				++nnames;
				memcpy(p, val, len);
				p += len;
				p[-1] = 0; /* Should be there, but make sure */
			} /* else we've already seen this alias */
		}

		/* Network number: */
		EC_SET(ecol, NT_NET_NDX_ADDR, len, val);
		if (len > 0) {
			u_long anet;
			val[len - 1] = 0;	/* Kiddie-proofing */
			if ( (anet = inet_network(val)) != (u_long)-1 ) {
				d->net.n_net = anet;
			}
		}
	}
	d->net_aliases[nnames] = 0;

	d->net.n_aliases  = d->net_aliases;
	d->net.n_addrtype = AF_INET;

	if (d->net.n_name != 0 && d->net.n_net != (u_long)-1) {
	/*  ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ ==== reasonable? */
		*errp = __NSW_SUCCESS;
		return &d->net;
	} else {
		/*
		 * Data in entry is bad; return NOTFOUND.
		 * ==== If we're doing getnetent()s it might be better to try
		 *	the next entry, but we'll settle for this now.
		 */
		*errp = __NSW_NOTFOUND;
		return 0;
	}
}
