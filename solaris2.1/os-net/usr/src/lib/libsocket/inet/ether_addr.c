/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ether_addr.c	1.7	92/07/14 SMI"	/* SVr4.0 1.1	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 * 
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 * 
 * 
 * 
 * 		Copyright Notice 
 * 
 * Notice of copyright on this source code product does not indicate 
 * publication.
 * 
 * 	(c) 1986-1991  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 * 	          All rights reserved.
 *  
 */


/*
 * All routines necessary to deal the "ethers" database.  The file
 * contains mappings from 48 bit ethernet addresses to their corresponding
 * hosts name.  The addresses have an ascii representation of the form
 * "x:x:x:x:x:x" where x is a hex number between 0x00 and 0xff;  the
 * bytes are always in network order.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <net/if_arp.h>
#include <netinet/if_ether.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <string.h>
#include <errno.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>
#include <syslog.h>

static struct translator {
	int (*hton)();
	int (*ntoh)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
};

/* default policy is the same as in SunOS 4.1 */
static struct __nsw_lookup lkp2 = { "files", {1, 1, 1, 1}, NULL, NULL};
static struct __nsw_lookup lkp1 = { "nis", {1, 1, 0, 0}, NULL, &lkp2};
static struct __nsw_switchconfig ethers_default = { 0, "ethers", 2, &lkp1 };

static struct translator *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;

static struct translator *load_xlate();

/*
 * Parses a line from "ethers" database into its components.  The line has
 * the form 8:0:20:1:17:c8	krypton
 * where the first part is a 48 bit ethernet addrerss and the second is
 * the corresponding hosts name.
 * Returns zero if successful, non-zero otherwise.
 */
ether_line(s, e, hostname)
	char *s;		/* the string to be parsed */
	ether_addr_t e;	/* ethernet address struct to be filled in */
	char *hostname;		/* hosts name to be set */
{
	register int i;
	unsigned int t[6];
	
	i = sscanf(s, " %x:%x:%x:%x:%x:%x %s",
	    &t[0], &t[1], &t[2], &t[3], &t[4], &t[5], hostname);
	if (i != 7) {
		return (7 - i);
	}
	for (i = 0; i < 6; i++)
		e[i] = (u_char) t[i];
	return (0);
}

/*
 * Converts a 48 bit ethernet number to its string representation.
 */
char *
ether_ntoa(e)
	ether_addr_t e;
{
	static char *s;

	if (s == 0) {
		s = (char *)malloc((unsigned) 18);
		if (s == 0)
			return (0);
	}
	s[0] = 0;
	(void) sprintf(s, "%x:%x:%x:%x:%x:%x",
		e[0], e[1], e[2], e[3], e[4], e[5]);
	return (s);
}

/*
 * Converts a ethernet address representation back into its 48 bits.
 */
ether_addr_t *
ether_aton(s)
	char *s;
{
	static ether_addr_t e;
	register int i;
	unsigned int t[6];
	
	i = sscanf(s, " %x:%x:%x:%x:%x:%x",
	    &t[0], &t[1], &t[2], &t[3], &t[4], &t[5]);
	if (i != 6)
	    return ((ether_addr_t *)NULL);
	for (i = 0; i < 6; i++)
		e[i] = (u_char) t[i];
	return (&e);
}

/*
 * Given a host's name, this routine returns its 48 bit ethernet address.
 * Returns zero if successful, non-zero otherwise.
 */
ether_hostton(host, e)
	char *host;		/* function input */
	ether_addr_t e;	/* function output */
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	int reason;
	enum	__nsw_parse_err pserr;
	int	nserr;
#ifdef DEBUG
	char *dl;
#endif

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_ETHERS_DB, &pserr)) == NULL)
		conf = &ethers_default;
	for (lkp = conf->lookups; reason = -1, lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
#ifdef DEBUG
		syslog(LOG_DEBUG, "ether_hostton: in %s for %s\t", xlate->module_name, host);
#endif
		if (!(xlate->hton))
			nserr = __NSW_UNAVAIL;
		else
			reason = (*(xlate->hton))(&nserr, host, e);
#ifdef DEBUG
		if (!reason)
			syslog(LOG_DEBUG, "succeeds\n");
		else
			syslog(LOG_DEBUG, "fails !\n");
	dl = dlerror();
	if (dl)
		syslog(LOG_ALERT, "ether_hostton: backend %s\n", dl);
#endif
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	return(reason);
}

/*
 * Given a 48 bit ethernet address, this routine return its host name.
 * Returns zero if successful, non-zero otherwise.
 */
ether_ntohost(host, e)
	char *host;		/* function output */
	ether_addr_t e;	/* function input */
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	int reason;
	enum	__nsw_parse_err pserr;
	int	nserr;
#ifdef DEBUG
	char *dl;
#endif

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_ETHERS_DB, &pserr)) == NULL)
		conf = &ethers_default;
	for (lkp = conf->lookups; reason = -1, lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
#ifdef DEBUG
		syslog(LOG_DEBUG, "ether_ntohost: in %s \t", xlate->module_name);
#endif
		if (!(xlate->ntoh))
			nserr = __NSW_UNAVAIL;
		else
			reason = (*(xlate->ntoh))(&nserr, host, e);
#ifdef DEBUG
		if (!reason)
			syslog(LOG_DEBUG, "succeeds\n");
		else
			syslog(LOG_DEBUG, "fails !\n");
	dl = dlerror();
	if (dl)
		syslog(LOG_ALERT, "ether_hostton: backend %s\n", dl);
#endif
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	return(reason);
}

static struct translator *
load_xlate(nserr, module_name)
	int *nserr;
	char *module_name;
{
	struct  translator   *xlate;
	char    full_mod_name[_POSIX_PATH_MAX];
	char    *mp = full_mod_name;
	void    *mod_handle;

	for (xlate = xlate_list; xlate; xlate = xlate->next)
		if (strcmp(module_name, xlate->module_name) == 0)
			return(xlate);
	memset(mp, 0, _POSIX_PATH_MAX);
	sprintf(mp, "%s%s%s", __NSW_LIB, module_name, ".so");
	mod_handle = dlopen(mp, RTLD_LAZY);
	if (mod_handle == NULL) {
		*nserr = __NSW_UNAVAIL;
#ifdef DEBUG
		syslog(LOG_ALERT, "%s\n", dlerror());
#endif	
		return(NULL);
	}
	xlate = (struct translator *)malloc(sizeof(struct translator));
	if (xlate == NULL) {
		*nserr = __NSW_UNAVAIL; /* XXX: really means something else ! */
		return(NULL);
	}
	xlate->next = xlate_list;
	xlate_list = xlate;
	xlate->module_handle = mod_handle;
	strcpy(xlate->module_name, module_name);
	xlate->hton = (int (*)())dlsym(mod_handle, "_ether_hostton");
	xlate->ntoh = (int (*)())dlsym(mod_handle, "_ether_ntohost");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}
