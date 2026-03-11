/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)local_files.c	1.4	92/07/14 SMI"

/*
 * This is the C library "getXXXbyYYY" routines after they have been stripped
 * down to using just the file /etc/hosts and /etc/services. When linked with 
 * the internal name to address resolver routines for TCP/IP they provide 
 * the file based version of those routines.
 *
 * Copyright (c) 1989-1991 by Sun Microsystems, Inc.
 *
 * This file defines _nis_files_gethostbyname(). It is almost a copy
 * of tcpip/file_db.c. We need part of it, because the mergeaddr
 * needs to find out the IP address of the local host name.
 */

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netdir.h>
#include <netinet/in.h>

#define	MAXADDRSIZE	14

static struct hostdata {
	FILE	*hostf;
	char	*current;
	int	currentlen;
	int	stayopen;
	char	*host_aliases[MAXALIASES];
	char	hostaddr[MAXADDRSIZE][MAXADDRS];
	char	*addr_list[MAXADDRS+1];
	char	line[BUFSIZ+1];
	struct	hostent host;
} *hostdata, *_hostdata();

static struct hostent *_gethostent(), *he_interpret();
static char HOSTDB[] = "/etc/hosts";

char *malloc(), *calloc();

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

struct hostent *
_nis_files_gethostbyname(name)
	register char *name;
{
	register struct hostdata *d = _hostdata();
	register struct hostent *p;
	register char **cp;

	if (d == 0)
		return ((struct hostent*)NULL);

	if (((int)inet_addr(name)) != -1) { /* parse 1.2.3.4 case */
		sprintf(d->line, "%s %s\n", name, name);
		return(he_interpret());
	}

	if (strcmp(name, HOST_ANY) == 0) 
		return ((struct hostent *)NULL);

	sethostent(0);
	while (p = _gethostent()) {
		if (strcasecmp(p->h_name, name) == 0) {
			break;
		}
		for (cp = p->h_aliases; *cp != 0; cp++) 
			if (strcasecmp(*cp, name) == 0)
				break;
		if (*cp) 
			break;	/* We found it */
	}

	endhostent();
	return (p);
}

static int
sethostent(f)
	int f;
{
	register struct hostdata *d = _hostdata();

	if (d == 0)
		return;
	if (d->hostf == NULL)
		d->hostf = fopen(HOSTDB, "r");
	else
		rewind(d->hostf);
	if (d->current)
		free(d->current);
	d->current = NULL;
	d->stayopen |= f;
}

static int
endhostent()
{
	register struct hostdata *d = _hostdata();

	if (d == 0)
		return;
	if (d->current && !d->stayopen) {
		free(d->current);
		d->current = NULL;
	}
	if (d->hostf && !d->stayopen) {
		fclose(d->hostf);
		d->hostf = NULL;
	}
}

static struct hostent *
_gethostent()
{
	register struct hostdata *d = _hostdata();

	if (d->hostf == NULL && (d->hostf = fopen(HOSTDB, "r")) == NULL)
		return (NULL);
	if (fgets(d->line, BUFSIZ, d->hostf) == NULL)
		return (NULL);
	return (he_interpret());
}

/*
 * This routine interprets the current line. 
 */
static struct hostent *
he_interpret()
{
	register struct hostdata *d = _hostdata();
	char 			 *p;
	register char 		 *cp, **q;

	if (d == 0)
		return (0);

	p = d->line;
	/* Check for comment lines (start with # mark) */
	if (*p == '#')
		return (_gethostent());
	cp = strpbrk(p, "#\n");
	if (cp == NULL)
		return (_gethostent());
	*cp = '\0'; /* Null out any trailing comment */

	/* Now check for whitespace */
	cp = strpbrk(p, " \t");
	if (cp == NULL)
		return (_gethostent());
	*cp++ = '\0'; /* This breaks the line into name/address components */

	/* return one address */
	d->addr_list[0] = (d->hostaddr[0]);
	d->addr_list[1] = NULL;
	d->host.h_addr_list = d->addr_list;
	*((u_long *)d->host.h_addr) = inet_addr(p);
	d->host.h_length = sizeof (u_long);
	d->host.h_addrtype = AF_INET;

	/* skip whitespace between address and the name */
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
