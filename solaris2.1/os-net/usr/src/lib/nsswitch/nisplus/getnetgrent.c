/*
 *	getnetgrent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getnetgrent.c	1.3	92/07/14 SMI"

/*
 * nsswitch/nisplus/getnetgrent.c:
 *
 *	NIS+ backend for {set,get,end}netgrent().
 *
 * The amount of duplicate code, both intra- and inter-file, is pretty
 * outrageous;  a little generalization would be a wonderful thing.
 * See also ../{nis,nisplus}/innetgr.c
 *
 * There are definitely better ways to implement this:
 *    -	use a hash-table or similar, in which we insert but don't delete
 *	during the doit() phase, instead of the current stack (linked list),
 *    -	maybe do lazy-eval, driven by getnetgrent(), rather than the current
 *	full expansion on setnetgrent().
 */

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _setnetgrent = nisplus_setnetgrent
#pragma weak _endnetgrent = nisplus_endnetgrent
#pragma weak _getnetgrent = nisplus_getnetgrent
#endif

/*
 * Any internal bindings must be to within this file.
 */
#define _setnetgrent nisplus_setnetgrent
#define _endnetgrent nisplus_endnetgrent
#define _getnetgrent nisplus_getnetgrent

#include <rpcsvc/nis.h>
#include <malloc.h>
#include <syslog.h>
#include <nsswitch.h>
#include "boundary.h"
#include "nisplus_common.h"
#include "nisplus_tables.h"

static struct ngjunk {
	nis_libcinfo ni;
} *ngjunk;

static struct ngjunk *
_ngjunk()
	
{
	struct ngjunk *nj = ngjunk;

	if (nj == 0) {
		nj = (struct ngjunk *)calloc(1, sizeof (*nj));
		if (nj == 0) {
			return (0);
		}
		if (nis_libcinfo_init(&nj->ni, NT_NETGR_RDN) == 0) {
			free(nj);
			return (0);
		}
		ngjunk = nj;
	}
	return (nj);
}

static struct grouplist {		/* also used by pwlib */
	char	*gl_machine;
	char	*gl_name;
	char	*gl_domain;
	struct	grouplist *gl_nxt;
} *grouplist, *grlist;

static struct list {			/* list of names to check for loops */
	char *name;
	struct list *nxt;
};

static	void doit();
static	char *oldgrp;

void _setnetgrent(), _endnetgrent();
int _getnetgrent();

void
_setnetgrent(errp, grp)
	int *errp;
	char *grp;
{
	
	if (oldgrp == NULL)
		oldgrp = (char *)calloc(1,256);
	if (strcmp(oldgrp, grp) == 0)
		grlist = grouplist;
	else {
		struct ngjunk *nj = _ngjunk();
		if (grouplist != NULL)
			_endnetgrent(errp);
		if (nj == NULL)
			return;	/* Not much we can do */
		*errp = __NSW_NOTFOUND;
		doit(grp, (struct list *) NULL, nj, errp);
		grlist = grouplist;
		(void) strcpy(oldgrp, grp);
	}
	if (grlist != NULL)
		*errp = __NSW_SUCCESS;
}

void
_endnetgrent(errp)
	int *errp;
{
	register struct grouplist *gl;
	
	for (gl = grouplist; gl != NULL; gl = gl->gl_nxt) {
		if (gl->gl_name)
			free(gl->gl_name);
		if (gl->gl_domain)
			free(gl->gl_domain);
		if (gl->gl_machine)
			free(gl->gl_machine);
		free((char *) gl);
	}
	grouplist = NULL;
	grlist = NULL;
	if (oldgrp) {
		free(oldgrp);
		oldgrp = 0;
	}
}

int
_getnetgrent(errp, machinep, namep, domainp)
	int *errp;
	char **machinep, **namep, **domainp;
{

	if (grlist == 0) {
		*errp = __NSW_NOTFOUND;
		return (0);
	}
	*machinep = grlist->gl_machine;
	*namep = grlist->gl_name;
	*domainp = grlist->gl_domain;
	grlist = grlist->gl_nxt;
	return (1);
}

/*
 * recursive function to find the members of netgroup "group". "list" is
 * the path followed through the netgroups so far, to check for cycles.
 */
static void
doit(group,list,nj,errp)
	char *group;
	struct list *list;
	struct ngjunk *nj;
	int *errp;
{
	register struct list *ls;
	struct list this_group;
	struct grouplist *gpls;
	char		search_crit[NIS_MAXNAMELEN];
	nis_result	*r;
	int		swerr;
	int		i;
 
	/*
	 * check for cycles
	 */
	for (ls = list; ls != NULL; ls = ls->nxt)
		if (strcmp(ls->name, group) == 0) {
			syslog(LOG_WARNING,
			       "Cycle involving \"%s\" in netgroup.org_dir",
			       group);
			return;
		}
 
	ls = &this_group;
	ls->name = group;
	ls->nxt = list;
	list = ls;
    
	sprintf(search_crit, "[name=%s],%s", group, nj->ni.table_name);
	r = nis_list(search_crit, FOLLOW_LINKS | FOLLOW_PATH, 0, 0);

	swerr = (r == 0) ? __NSW_UNAVAIL :
		table_error_to_switch(NIS_RES_STATUS(r));
	if (swerr != __NSW_SUCCESS) {
		if (swerr == __NSW_NOTFOUND) {
#ifdef	DEBUG
			syslog(LOG_WARNING,
			       "setnetgrent: no such NIS+ netgroup as %s",
			       group);
#endif	DEBUG
		} else {
#ifdef	DEBUG
			syslog(LOG_WARNING,
			       "setnetgrent: nis_list returned [%s]",
			       (r == 0) ? "A null pointer !?" :
			       nis_sperrno(NIS_RES_STATUS(r)));
#endif	DEBUG
			*errp = swerr;
		}
		return;
	}

	for (i = 0;  i < NIS_RES_NUMOBJ(r);  i++) {
		nis_object	*obj = NIS_RES_OBJECT(r) + i;
		char		*val;
		unsigned	len;

		if (__type_of(obj) != ENTRY_OBJ ||
		    obj->EN_data.en_cols.en_cols_len <
		    NT_NETGR_COL) {
			/* Not a netgroup entry !? */
			continue;
		}
		
		len = ENTRY_LEN(obj, NT_NETGR_NDX_GROUP);
		val = ENTRY_VAL(obj, NT_NETGR_NDX_GROUP);
		if (len != 0 && val[0] != '\0') {
			/* Recursive member, not triple */
			doit(val, list, nj, errp);
		} else {
			gpls = (struct grouplist *)
			    malloc(sizeof(struct grouplist));
			gpls->gl_machine = ENTRY_VAL(obj, NT_NETGR_NDX_HOST);
			gpls->gl_name	 = ENTRY_VAL(obj, NT_NETGR_NDX_USER);
			gpls->gl_domain	 = ENTRY_VAL(obj, NT_NETGR_NDX_DOMAIN);
			/* Steal the strings from XDR */
			ENTRY_LEN(obj, NT_NETGR_NDX_HOST)	= 0;
			ENTRY_LEN(obj, NT_NETGR_NDX_USER)	= 0;
			ENTRY_LEN(obj, NT_NETGR_NDX_DOMAIN)	= 0;
			/* Just for safety, null the pointers too */
			ENTRY_VAL(obj, NT_NETGR_NDX_HOST)	= 0;
			ENTRY_VAL(obj, NT_NETGR_NDX_USER)	= 0;
			ENTRY_VAL(obj, NT_NETGR_NDX_DOMAIN)	= 0;
			gpls->gl_nxt = grouplist;
			grouplist = gpls;
		}
	}
	nis_freeresult(r);
}
