/*
 *	innetgr.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)innetgr.c	1.4	92/07/14 SMI"

/*
 * nsswitch/nisplus/innetgr.c:
 *
 *	NIS+ backend for _multi_innetgr().
 *
 * The amount of duplicate code, both intra- and inter-file, is pretty
 * outrageous;  a little generalization would be a wonderful thing.
 * See also ./getnetgrent.c and especially ../nis/innetgr.c
 */

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _multi_innetgr = nisplus_multi_innetgr
#endif

/*
 * Any internal bindings must be to within this file.
 * (There aren't any, but let's play safe).
 */
#define _multi_innetgr nisplus_multi_innetgr

#include <rpcsvc/nis.h>
#include <syslog.h>
#include <nsswitch.h>
#include "boundary.h"
#include "nisplus_common.h"
#include "nisplus_tables.h"
#include "innetgr_args.h"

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

struct netgrnam {
	struct netgrnam	*hash_chain;
	struct netgrnam	*expand_next;
	char		name[1];	/* Really [strlen(name) + 1] */
};

#define HASHMOD	113

struct netgrtab {
	struct netgrnam	*expand_first;
	struct netgrnam	**expand_lastp;
	int		n_new;
	int		n_total;
	struct netgrnam	*hash_heads[HASHMOD];
};

static void
ngt_init(ngt)
	struct netgrtab	*ngt;
{
	memset((void *)ngt, 0, sizeof *ngt);
	ngt->expand_lastp = &ngt->expand_first;
}

#define dummy ((struct netgrnam *)0)

static struct netgrnam **
ngt_prevp(ngt, name, namelen)
	struct netgrtab	*ngt;
	const char	*name;
	size_t		namelen;
{
	unsigned	hashval;
	size_t		i;
	struct netgrnam	*cur;
	struct netgrnam	**prevp;

	for (hashval = 0, i = 0;  i < namelen;  i++) {
		hashval = (hashval << 2) + hashval +
			((const unsigned char *)name)[i];
	}
	for (prevp = &ngt->hash_heads[hashval % HASHMOD];
	     (cur = *prevp) != 0;
	     prevp = &cur->hash_chain) {
		if (strncmp(cur->name, name, namelen) == 0 &&
		    cur->name[namelen] == 0) {
			/* Found it */
			break;
		}
	}
	return (prevp);
}

#define ngt_found(ngt, name, namelen)	(*ngt_prevp(ngt, name, namelen) != 0)

static void
ngt_insert(ngt, name, namelen, breadth_first)
	struct netgrtab	*ngt;
	const char	*name;
	size_t		namelen;
	int		breadth_first;
{
	struct netgrnam	*cur;
	struct netgrnam	**prevp = ngt_prevp(ngt, name, namelen);

	if (*prevp != 0) {		/* Already in table, do nothing */
		return;
	}
	
	/* Create new netgrnam struct */
	cur = (struct netgrnam *)
		malloc(namelen + 1 + (char *)&dummy->name[0] - (char *)dummy);
	if (cur == 0) {
		return;			/* Out of memory, too bad */
	}
	memcpy(cur->name, name, namelen);
	cur->name[namelen] = 0;

	/* Insert in hash table */
	cur->hash_chain = *prevp;
	*prevp = cur;

	/* Insert in expansion list, at start (depth-first) or end (breadth) */
	if (breadth_first || ngt->expand_first == 0) {
		cur->expand_next = 0;
		*ngt->expand_lastp = cur;
		ngt->expand_lastp = &cur->expand_next;
	} else {
		cur->expand_next = ngt->expand_first;
		ngt->expand_first = cur;
	}
	ngt->n_new++;
	ngt->n_total++;
}

static const char *
ngt_next(ngt)
	struct netgrtab	*ngt;
{
	struct netgrnam	*first;

	if ( (first = ngt->expand_first) == 0 ) {
		return (0);
	}
	if ( (ngt->expand_first = first->expand_next) == 0 ) {
		ngt->expand_lastp = &ngt->expand_first;
	}
	ngt->n_new--;
	return (first->name);
}

static void
ngt_destroy(ngt)
	struct netgrtab	*ngt;
{
	struct netgrnam	*cur;
	struct netgrnam *next;
	int		i;

	for (i = 0;  i < HASHMOD;  i++) {
		for (cur = ngt->hash_heads[i];  cur != 0;  ) {
			next = cur->hash_chain;
			free(cur);
			cur = next;
		}
	}
	/* Don't bother zeroing pointers;  must do init if we want to reuse */
}

static int
domcmp(n1, n2)
        nis_name        n1, n2; /* See if n1 is n2 or an ancestor of it     */
				/* (in string terms, n1 is a suffix of n2)  */
				/* Returns ZERO for success, -1 for failure */
{
#define	PASS	0
#define	FAIL	-1

        size_t          l1, l2;
        name_pos        result;
 
        if ((n1 == NULL) || (n2 == NULL))
                return (-1);
 
        l1 = strlen(n1);
        l2 = strlen(n2);
 
	/* Turn a blind eye to the presence or absence of trailing periods */
        if (l1 != 0 && n1[l1 - 1] == '.') {
                --l1;
        }
        if (l2 != 0 && n2[l2 - 1] == '.') {
                --l2;
        }
        if (l1 > l2) {		/* Can't be a suffix */
		return (FAIL);
	} else if (l1 == 0) {	/* Trivially a suffix (do we want this case?)*/
		return (PASS);
	}
	/* So 0 < l1 <= l2 */
	if (l1 < l2 && n2[l2 - l1 - 1] != '.') {
		return (FAIL);
	}
	if (strncasecmp(n1, &n2[l2 - l1], l1) == 0) {
		return (PASS);
	} else {
		return (FAIL);
	}
}


/*
 * top_down() -- do innetgr() search down from netgroups toward triples.
 *
 * For times when we think that searching from the bottom will perform badly
 * (e.g. both 'hosts' and 'users' are wildcarded),
 *
 * This code is hacked from the code in ../nis/innetgr.c.  There should of
 * course be one piece of source, not two.
 */

static int
top_down(errp, ia, nj)
	int		*errp;
	__innetgr_args	*ia;
	struct ngjunk	*nj;
{
	__innetgr_argc	ngroup = ia->groups.argc;
	__innetgr_argv	pgroup = ia->groups.argv;
	struct netgrtab	ngt;
	const char	*group;
	int		nfound;
	int		res; /* -1 == "Still looking", 0 == "no", 1 == "yes" */
	int		i;

	ngt_init(&ngt);

	do {
		ngt_insert(&ngt, *pgroup, strlen(*pgroup), 0);
		pgroup++;
		ngroup--;
	} while (ngroup != 0);

	nfound = 0;	/* Number of successful netgroup nis_list calls	   */
	res = -1;

	while ( res < 0 && (group = ngt_next(&ngt)) != 0 ) {
		char		search_crit[NIS_MAXNAMELEN];
		nis_result	*r;
		int		swerr;

		sprintf(search_crit, "[name=%s],%s", group, nj->ni.table_name);
		r = nis_list(search_crit, FOLLOW_LINKS | FOLLOW_PATH, 0, 0);

		swerr = (r == 0) ? __NSW_UNAVAIL :
			table_error_to_switch(NIS_RES_STATUS(r));
		if (swerr != __NSW_SUCCESS) {
			if (swerr == __NSW_NOTFOUND) {
#ifdef	DEBUG
				syslog(LOG_WARNING,
				       "innetgr: no such NIS+ netgroup as %s",
					group);
#endif	DEBUG
				continue;  /* Better luck with next group */
			} else {
#ifdef	DEBUG
				syslog(LOG_WARNING,
				       "innetgr: nis_list returned [%s]",
				       (r == 0) ? "A null pointer !?" :
				       nis_sperrno(NIS_RES_STATUS(r)));
#endif	DEBUG
				*errp = swerr;
				res = 0;	/* Give up, return status */
			}
			continue;			
		}

		nfound++;

		for (i = 0;  res < 0 && i < NIS_RES_NUMOBJ(r);  i++) {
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
				ngt_insert(&ngt, val, len - 1, 0);
			} else {
				enum { OK, NOMATCH } match = OK;

#define CHECK_NAME(index, name, compare)				\
/* do */ {								\
	len = ENTRY_LEN(obj, index);					\
	val = ENTRY_VAL(obj, index);					\
	if (match == OK &&						\
	    len != 0 && val[0] != '\0' && name.argc != 0) {		\
		__innetgr_argc	argc = name.argc;			\
		__innetgr_argv	argv = name.argv;			\
									\
		do {							\
			if (compare(val, *argv) == 0) {			\
				break;	/* Got a match */		\
			}						\
			++argv;						\
			--argc;						\
		} while (argc != 0);					\
		if (argc == 0) {					\
			match = NOMATCH;				\
		}							\
	}								\
} /* while (0) */

				CHECK_NAME(NT_NETGR_NDX_HOST,	ia->hosts,
					   strcasecmp);
				CHECK_NAME(NT_NETGR_NDX_USER,	ia->users,
					   strcmp);
				CHECK_NAME(NT_NETGR_NDX_DOMAIN,	ia->domains,
					   domcmp);

				switch (match) {
				    case OK:
					res = 1;    /* Break out of all	   */
					continue;   /* loops, return "yes" */
				    case NOMATCH:
					/* Keep looking */
					break;
				}
			}
		}
		/* End of inner loop (res < 0 && i < NIS_RES_NUMOBJ) */
		nis_freeresult(r);
	}
	/* End of outer loop (res < 0 && ngt_first(&ngt) != 0) */
	ngt_destroy(&ngt);
	
	if (nfound > 0) {
		/* ==== ? Should only do this if all the top-level groups */
		/*	  exist in NIS+?				  */
		*errp = __NSW_SUCCESS;
	}
	return (res);
}

/*
 * every_which_way() -- assumes that at least one of 'hosts' and 'users' is
 *	NOT wildcarded.  This makes it reasonable to start searching from
 *	the bottom (i.e. from triples up to groups).  It's easy enough to
 *	search from top and bottom toward the middle, but for now we just
 *	search bottom-up.  One reason for doing this is that mountd hands us
 *	long lists of putative netgroups, most of which are in fact hosts;
 *	it would be a shame to pay for a NIS+ lookup on each bogus netgroup.
 */

#undef	SEARCH_DOWN_TOO

static int
every_which_way(errp, ia, nj)
	int		*errp;
	__innetgr_args	*ia;
	struct ngjunk	*nj;
{
	struct netgrtab	top;	/* Search down from netgroup names	     */
	struct netgrtab	bottom;	/* Search up from (host,user,domain) triples */
	__innetgr_argc	ngroups, nhosts, nusers, ndomains;
	__innetgr_argv	pgroups, phosts, pusers, pdomains;
	char			 *hosts, *users;
	char		search_crit[NIS_MAXNAMELEN];
	nis_result	*r;
	int		i;
	int		res = 1;	/* Optimist... */

/* Copy NIS+ search value; ==== Should really do NIS+ quoting */
#define	catquoted(to, from)	strcat(to, from)

/*
==== remember to set errp in all cases
==== getting NOTFOUND vs SUCCESS/0 right may be expensive
==== should do negative caching of group-names
 */

	ngt_init(&top);

	ngroups = ia->groups.argc;	/* Guaranteed >= 1 */
	pgroups = ia->groups.argv;
	do {
		/* ==== ?? check validity ?? */
		ngt_insert(&top, *pgroups, strlen(*pgroups), 1);
		pgroups++;
		ngroups--;
	} while (ngroups != 0);
	/* ==== if none valid, bag it */

	/*
	 * For users and hosts:
	 *	if (argc == 0) {
	 *		wild-card (i.e. don't specify search criterion)
	 *	} else {
	 *		argc:	try argv[0]
	 *		argc-1:	try argv[1]
	 *		...
	 *		1:	try argv[argc - 1]
	 *		0:	try the null string (wildcard in the table)
	 *	}
	 * For domains we want the same logical behaviour, but do it
	 * differently:  since the odds are that every entry in the
	 * netgroup table has domain set to either the null string or one
	 * value, we eschew search criteria and do the filtering at our end.
	 *
	 * Similarly, we don't use search criteria to check that the 'group'
	 * column is null;  we check it on the client side.
	 */

	ngt_init(&bottom);

	search_crit[0] = '\0';

	users  = search_crit;
	nusers = ia->users.argc;	/* 0 ==> wildcard */
	pusers = nusers ? ia->users.argv : 0;
	do {
		if (pusers != 0) {
			strcpy(users, ",user=");
			if (nusers != 0) {
				catquoted(users, *pusers);
				pusers++;
			} /* Else look for null strings (wildcards) in table */
		} /* Else accept any value */

		hosts  = users + strlen(users);
		nhosts = ia->hosts.argc;
		phosts = nhosts ? ia->hosts.argv : 0;
		do {
			if (phosts != 0) {
				strcpy(hosts, ",host=");
				if (nhosts != 0) {
					catquoted(hosts, *phosts);
					phosts++;
				}
			}

			search_crit[0] = '[';	/* Was temporarily a comma */
			strcat(search_crit, "],");
			strcat(search_crit, nj->ni.table_name);
			r = nis_list(search_crit,
				     FOLLOW_LINKS | FOLLOW_PATH, 0, 0);
			if (r == 0) {
				goto out_to_lunch;
			}
			switch (table_error_to_switch(NIS_RES_STATUS(r))) {
			    case __NSW_SUCCESS:
				break;
			    case __NSW_NOTFOUND:
				nis_freeresult(r);
				continue;
			    default:
				nis_freeresult(r);
				goto out_to_lunch;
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
					continue;
				}

				ndomains = ia->domains.argc;
				pdomains = ia->domains.argv;
				len = ENTRY_LEN(obj, NT_NETGR_NDX_DOMAIN);
				val = ENTRY_VAL(obj, NT_NETGR_NDX_DOMAIN);

				if (ndomains != 0 &&
				    len != 0 && val[0] != '\0') {
					do {
						if (domcmp(val, *pdomains++)
						    == 0) {
							/* Got a match */
							break;
						}
					} while (--ndomains != 0);
					if (ndomains == 0) {
						/* better luck with next obj */
						continue;
					}
				}
				/*
				 * Got one, either by wildcarding (one of the
				 *   "...!= 0" tests failed) or by a match
				 *   in the domain list.
				 */
				len = ENTRY_LEN(obj, NT_NETGR_NDX_NAME);
				val = ENTRY_VAL(obj, NT_NETGR_NDX_NAME);
				if (ngt_found(&top, val, len - 1)) {
					/* Good day to buy a lottery ticket */
					nis_freeresult(r);
					goto yea_verily;
				}
				ngt_insert(&bottom, val, len - 1, 1);
			}
			nis_freeresult(r);
		} while (nhosts-- != 0);	/* decrements unsigned just */
	} while (nusers-- != 0);		/* past zero; sleazy but OK */
				
	while (top.n_new != 0 && bottom.n_new != 0) {
		const char *group;

#ifdef	SEARCH_DOWN_TOO
		if (top.n_total < bottom.n_total /* and a fudge factor? */) {
			group = ngt_next(&top);
			sprintf(search_crit, "[name=%s],%s",
				group, nj->ni.table_name);
			r = nis_list(search_crit, FOLLOW_LINKS | FOLLOW_PATH,
				     0, 0);
			if (r == 0) {
				goto out_to_lunch;
			}
			switch (table_error_to_switch(NIS_RES_STATUS(r))) {
			    case __NSW_NOTFOUND:
				/* sysadmin SNAFU?  This group doesn't exist */
				continue;
			    case __NSW_SUCCESS:
				break;
			    default:
				nis_freeresult(r);
				goto out_to_lunch;
			}

			for (i = 0;  i < NIS_RES_NUMOBJ(r);  i++) {
				nis_object	*obj = NIS_RES_OBJECT(r) + i;
				char		*val;
				unsigned	len;

				if (__type_of(obj) != ENTRY_OBJ ||
				    obj->EN_data.en_cols.en_cols_len
				    < NT_NETGR_COL) {
					/* Not a netgroup entry? */
					continue;
				}
				len = ENTRY_LEN(obj, NT_NETGR_NDX_GROUP);
				val = ENTRY_VAL(obj, NT_NETGR_NDX_GROUP);
				if (len == 0 || val[0] == '\0') {
					/* Triple, not recursive netgroup */
					continue;
				}
				if (ngt_found(&bottom, val, len - 1)) {
					/* Eureka */
					nis_freeresult(r);
					goto yea_verily;
				}
				ngt_insert(&top, val, len - 1, 1);
			}
		} else {
#endif	SEARCH_DOWN_TOO
			group = ngt_next(&bottom);
			sprintf(search_crit, "[group=%s],%s",
				group, nj->ni.table_name);
			r = nis_list(search_crit, FOLLOW_LINKS | FOLLOW_PATH,
				     0, 0);
			if (r == 0) {
				goto out_to_lunch;
			}
			switch (table_error_to_switch(NIS_RES_STATUS(r))) {
			    case __NSW_NOTFOUND:
				/* This group isn't included in any others */
				continue;
			    case __NSW_SUCCESS:
				break;
			    default:
				nis_freeresult(r);
				goto out_to_lunch;
			}

			for (i = 0;  i < NIS_RES_NUMOBJ(r);  i++) {
				nis_object	*obj = NIS_RES_OBJECT(r) + i;
				char		*val;
				unsigned	len;

				if (__type_of(obj) != ENTRY_OBJ ||
				    obj->EN_data.en_cols.en_cols_len
				    < NT_NETGR_COL) {
					/* Not a netgroup entry !? */
					continue;
				}
				len = ENTRY_LEN(obj, NT_NETGR_NDX_NAME);
				val = ENTRY_VAL(obj, NT_NETGR_NDX_NAME);
				if (ngt_found(&top, val, len - 1)) {
					/* Eureka */
					nis_freeresult(r);
					goto yea_verily;
				}
				ngt_insert(&bottom, val, len - 1, 0);
			}
			nis_freeresult(r);
#ifdef	SEARCH_DOWN_TOO
		}
#endif	SEARCH_DOWN_TOO
	}

out_to_lunch:
	/* ==== mung *errp */
	res = 0;

yea_verily:
	if (res) {
		*errp = __NSW_SUCCESS;
	}

	ngt_destroy(&top);
	ngt_destroy(&bottom);
	return (res);
}

int
_multi_innetgr(errp, ia)
	int		*errp;
	__innetgr_args	*ia;
{
	struct ngjunk	*nj = _ngjunk();
	int		res;

	if (ia->safety != __INNETGR_SAFETY) {
		syslog(LOG_ERR,
		       "innetgr version error: NIS+ source knows %x, got %x",
		       __INNETGR_SAFETY, ia->safety);
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	if (nj == 0) {
		*errp = __NSW_UNAVAIL;
	}

	if (ia->hosts.argc == 0 && ia->users.argv == 0) {
		return (top_down(errp, ia, nj));
	} else {
		return (every_which_way(errp, ia, nj));
	}
}
