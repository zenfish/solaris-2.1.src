/*
 *	innetgr.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)innetgr.c	1.6	92/08/21 SMI"

/*
 * nsswitch/nis/innetgr.c -- perform membership tests in YP netgroups
 */

/*
 * Return values:
 *
 *	*errp		res	Case
 *	-----		---	----
 *	__NSW_SUCCESS	1	Got a match
 *	__NSW_SUCCESS	0	Found at least the top-level netgroup,
 *				didn't get a match (i.e. don't go to
 *				the next source, just return "no").
 *	__NSW_NOTFOUND	0	Didn't find the top-level netgroup
 *	__NSW_TRYAGAIN	0	Got YP_BUSY (may or may not have
 *				found any netgroups, but no match
 *				before the YP_BUSY occurred)
 *	__NSW_UNAVAIL	0	All other YP errors than YP_BUSY
 *				and the "not found" errors.
 *
 * If ngroup >= 2, substitute "a nonempty subset of the top-level netgroups"
 * for "the top-level netgroup".
 *
 * The reason for "__NSW_SUCCESS and 0" is consistency, after a
 * fashion, with the results observed by setnetgrent().  Both
 * innetgr() and {set, get, end}netgrent() really consist of a
 * fictional getnetgroupbyname() -- a normal getXXXbyYYY operation,
 * which should follow the normal switch rules -- followed by some
 * grovelling in the data returned by getnetgroupbyname().  Thus,
 * if we found the netgroup, even though we didn't get a match, we
 * don't want to go looking for the netgroup in more sources.
 */

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _multi_innetgr = nis_multi_innetgr
#endif

/*
 * All internal bindings must be to within this file.
 */
#define	_multi_innetgr nis_multi_innetgr

#include <stdio.h>
#include <ctype.h>
#include <syslog.h>
#include <rpcsvc/ypclnt.h>
#include <string.h>
#include <malloc.h>
#include <nsswitch.h>
#include "innetgr_args.h"

/*
 * inlist() -- return 1 if at least one item from the "what" list
 *   is in the comma-separated, newline-terminated "list"
 */
static const char comma = ',';	/* Don't let 'cfix' near this */

static int
inlist(nwhat, pwhat, list)
	__innetgr_argc	nwhat;
	__innetgr_argv	pwhat;
	char		*list;
{
	char		*p;
	__innetgr_argc	nw;
	__innetgr_argv	pw;

	while (*list != 0) {
		while (*list == comma || isspace(*list))
			list++;
		for (p = list;  *p != 0 && *p != comma && !isspace(*list);  )
			p++;
		if (p != list) {
			if (*p != 0)
				*p++ = 0;
			for (pw = pwhat, nw = nwhat;  nw != 0;  pw++, nw--) {
				if (strcmp(list, *pw) == 0)
					return (1);
			}
			list = p;
		}
	}
	return (0);
}

/*
 * Generate a key for a netgroup.byXXXX NIS map
 */
static void
makekey(key, name, domain)
	register char *key;
	register char *name;
	register char *domain;
{
	while (*key++ = *name++)
		;
	*(key-1) = '.';
	while (*key++ = *domain++)
		;
}

/*
 * easy_way() --  try to use netgroup.byuser and netgroup.byhost maps to
 *		  get answers more efficiently than by recursive search.
 *
 * If more than one name (username or hostname) is specified, this approach
 * becomes less attractive;  at some point it's probably cheaper to do the
 * recursive search.  We don't know what the threshold is (among other things
 * it may depend on the site-specific struucture of netgroup information),
 * so here's a guesstimate.
 */

#define	NNAME_THRESHOLD	5

static int
easy_way(errp, ia, thisdomain, argp, map, res)
	int		*errp;
	__innetgr_args	*ia;
	char		*thisdomain;
	__innetgr_arg	*argp;
	char		*map;
	int		*res;
{
	__innetgr_argc	nname = argp->argc;
	__innetgr_argv	pname = argp->argv;
	const char	*domain = ia->domains.argv[0];
	const char	*wild = "*";
	int		yperr;
	char		*val;
	int		vallen;
	char		key[256];
	int		i;

	/* Our caller guaranteed that nname >= 1 */
	while (nname > 1) {
		__innetgr_arg	just_one;

		if (nname > NNAME_THRESHOLD) {
			return (0);	/* May be cheaper to use 'netgroup' */
		}

		just_one.argc = 1;
		just_one.argv = pname;

		*res = 0;
		if (easy_way(errp, ia, thisdomain, &just_one, map, res) &&
			*res == 1) {
			return (1);
		}
		++pname;
		--nname;
		/* Fall through and do the last one inline */
	}

	for (i = 0; i < 4; i++) {
		switch (i) {
		case 0: makekey(key, *pname, domain); break;
		case 1: makekey(key, wild, domain); break;
		case 2: makekey(key, *pname, wild); break;
		case 3: makekey(key, wild, wild); break;
		}
		yperr  = yp_match(thisdomain, map,
				key, strlen(key), &val, &vallen);
		if (yperr == 0) {
			val[vallen] = 0; /* Nuke the \n that yp_match added */
			*res = inlist(ia->groups.argc, ia->groups.argv, val);
			free(val);
			if (*res) {
				*errp = __NSW_SUCCESS;
				return (1);
			}
		} else {
#ifdef DEBUG
			syslog(LOG_WARNING,
			"innetgr: yp_match(%s, %s) failed: %s",
			map, key, yperr_string(yperr));
#endif
			if (yperr != YPERR_KEY)  {
				*errp = switch_err(yperr);
				*res = 0;
				return (0);
			}
		}
	}
	/*
	 * ====
	 * We should really return (__NSW_SUCCESS, 0) if all of the given
	 *   netgroups exist, and (__NSW_NOTFOUND) otherwise, but it takes
	 *   extra YP operations to determine this;  we'll punt and return
	 *   NOTFOUND.
	 */
	*errp = __NSW_NOTFOUND;	/* Yup, three different flavours of status  */
	*res = 0;		/*   information, so-called.  Silly, innit? */
	return (1);
}

/*
 * If the easy way doesn't pan out, recursively search the 'netgroup' map.
 * In order to do this, we:
 *
 *    -	remember all the netgroup names we've seen during this search,
 *	whether or not we've expanded them yet (we want fast insertion
 *	with duplicate-detection, so use yet another chained hash table),
 *
 *    -	keep a list of all the netgroups we haven't expanded yet (we just
 *	want fast insertion and pop-first, so a linked list will do fine).
 *	If we insert at the head, we get a depth-first search;  insertion
 *	at the tail gives breadth-first (?), which seems preferable (?).
 *
 * A netgrnam struct contains pointers for both the hash-table and the list.
 * It also contains the netgroup name;  note that we embed the name at the
 * end of the structure rather than holding a pointer to yet another
 * malloc()ed region.
 *
 * A netgrtab structure contains the hash-chain heads and the head/tail
 * pointers for the expansion list.
 *
 * Most of this code is common to at least the NIS and NIS+ backends;  it
 * should be generalized and, presumably, moved into the frontend.
 */

struct netgrnam {
	struct netgrnam	*hash_chain;
	struct netgrnam	*expand_next;
	char		name[1];	/* Really [strlen(name) + 1] */
};

#define	HASHMOD	113

struct netgrtab {
	struct netgrnam	*expand_first;
	struct netgrnam	**expand_lastp;
	struct netgrnam	*hash_heads[HASHMOD];
};

static void
ngt_init(ngt)
	struct netgrtab	*ngt;
{
	memset((void *)ngt, 0, sizeof (*ngt));
	ngt->expand_lastp = &ngt->expand_first;
}

#define	dummy ((struct netgrnam *)0)

static void
ngt_insert(ngt, name, namelen)
	struct netgrtab	*ngt;
	const char	*name;
	size_t		namelen;
{
	unsigned	hashval;
	size_t		i;
	struct netgrnam	*cur;
	struct netgrnam	**head;

	for (hashval = 0, i = 0;  i < namelen;  i++) {
		hashval = (hashval << 2) + hashval +
			((const unsigned char *)name)[i];
	}
	head = &ngt->hash_heads[hashval % HASHMOD];
	for (cur = *head;  cur != 0;  cur = cur->hash_chain) {
		if (strncmp(cur->name, name, namelen) == 0 &&
		    cur->name[namelen] == 0) {
			return;		/* Already in table, do nothing */
		}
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
	cur->hash_chain = *head;
	*head = cur;

	/* Insert in expansion list (insert at end for breadth-first search */
	cur->expand_next = 0;
	*ngt->expand_lastp = cur;
	ngt->expand_lastp = &cur->expand_next;
}

static const char *
ngt_next(ngt)
	struct netgrtab	*ngt;
{
	struct netgrnam	*first;

	if ((first = ngt->expand_first) == 0) {
		return (0);
	}
	if ((ngt->expand_first = first->expand_next) == 0) {
		ngt->expand_lastp = &ngt->expand_first;
	}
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
		for (cur = ngt->hash_heads[i];  cur != 0; ) {
			next = cur->hash_chain;
			free(cur);
			cur = next;
		}
	}
	/* Don't bother zeroing pointers;  must do init if we want to reuse */
}

static int
hard_way(errp, ia, thisdomain)
	int		*errp;
	__innetgr_args	*ia;
	char		*thisdomain;
{
	__innetgr_argc	ngroup = ia->groups.argc;
	__innetgr_argv	pgroup = ia->groups.argv;
	struct netgrtab	ngt;
	const char	*group;
	int		nfound;
	int		res; /* -1 == "Still looking", 0 == "no", 1 == "yes" */

	ngt_init(&ngt);

	do {
		ngt_insert(&ngt, *pgroup, strlen(*pgroup));
		pgroup++;
		ngroup--;
	} while (ngroup != 0);

	nfound = 0;	/* Number of successful netgroup yp_match calls	   */
	res = -1;

	while (res < 0 && (group = ngt_next(&ngt)) != 0) {
		char		*val;
		int		vallen;
		char		*p;
		int		yperr;

		yperr = yp_match(thisdomain, "netgroup",
				    (char *)group, strlen(group),
				    &val, &vallen);
		if (yperr != 0) {
			int swerr = switch_err(yperr);
			if (swerr == __NSW_NOTFOUND) {
#ifdef	DEBUG
				syslog(LOG_WARNING,
				"innetgr: no such netgroup as %s",
					group);
#endif	DEBUG
				continue;  /* Better luck with next group */
			} else {
#ifdef	DEBUG
				syslog(LOG_WARNING,
				"innetgr: yp_match returned [%s]",
				yperr_string(yperr));
#endif	DEBUG
				*errp = swerr;
				res = 0;	/* Give up, return status */
			}
			continue;
		}

		nfound++;

		if ((p = strpbrk(val, "#\n")) != 0) {
			*p = 0;
		}
		p = val;

		while (isspace(*p))
			p++;
		while (res < 0 && *p != 0) {
			if (*p == '(') {
				enum { OK, NOMATCH, SYNTAX } match = OK;
				p++;

#define	CHECK_NAME(terminators, name)					\
		/* terminators[0] is special */				\
/* do */ {								\
	char	*start;							\
	char	*limit;							\
									\
	while (isspace(*p))						\
		p++;							\
	start = p;							\
	limit = strpbrk(start, terminators);				\
	if (limit == 0) {						\
		match = SYNTAX;						\
	} else {							\
		p = limit;						\
		while (isspace(*p))					\
			p++;						\
		if (*p == terminators[0]) {				\
			/* Successfully parsed this name and the   */	\
			/*   separator after it (comma or right	   */	\
			/*   paren); leave p ready for next parse. */	\
			p++;						\
		} else {						\
			match = SYNTAX;					\
		}							\
	}								\
									\
	if (match == OK && start != limit && name.argc != 0) {		\
		__innetgr_argc	argc = name.argc;			\
		__innetgr_argv	argv = name.argv;			\
									\
		*limit = 0;						\
		do {							\
			if (strcmp(start, *argv) == 0) {		\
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

				CHECK_NAME(",) \t", ia->hosts);
				CHECK_NAME(",) \t", ia->users);
				CHECK_NAME( ") \t", ia->domains);

				switch (match) {
				    case OK:
					res = 1;    /* Break out of all	   */
					continue;   /* loops, return "yes" */
				    case SYNTAX:
					syslog(LOG_ERR,
			"innetgr: syntax entry in NIS netgroup \"%s\"",
			group);
					*p = 0;	    /* Break out of loop   */
					continue;   /* for this YP entry   */
				    case NOMATCH:
					/* Keep looking */
					break;
				}
			} else {
				/* Doesn't look like the start of a triple, */
				/*   so assume it's a recursive netgroup.   */
				char *start = p;
				p = strpbrk(start, " \t");
				if (p == 0) {
					/* Point p at the final '\0' */
					p = start + strlen(start);
				}
				ngt_insert(&ngt, start, p - start);
			}
			while (isspace(*p))
				p++;
		}
		/* End of inner loop (res < 0 && *p != 0) */
		free(val);
	}
	/* End of outer loop (res < 0 && ngt_first(&ngt) != 0) */
	ngt_destroy(&ngt);

	if (nfound > 0) {
		/* ==== ? Should only do this if all the top-level groups */
		/*	  exist in YP?					  */
		*errp = __NSW_SUCCESS;
	}
	return (res);
}


int
_multi_innetgr(errp, ia)
	int		*errp;
	__innetgr_args	*ia;
{
	static char	*thisdomain;
	int		res;

	if (ia->safety != __INNETGR_SAFETY) {
		syslog(LOG_ERR,
		"innetgr version mismatch: NIS source knows %x, got %x",
		__INNETGR_SAFETY, ia->safety);
		*errp = __NSW_UNAVAIL;
		return (0);
	}

	if (thisdomain == 0) {
		(void) yp_get_default_domain(&thisdomain);
		if (thisdomain == 0 || thisdomain[0] == 0) {
			*errp = __NSW_UNAVAIL;
			return (0);
		}
	}

	/* Can we use netgroup.byhost or netgroup.byuser to speed things up? */

	if (ia->domains.argc == 1) {
		if (ia->hosts.argc == 0 && ia->users.argc != 0) {
			if (easy_way(errp, ia, thisdomain,
				    &ia->users, "netgroup.byuser", &res)) {
				return (res);
			}
		} else if (ia->users.argc == 0 && ia->hosts.argc != 0) {
			if (easy_way(errp, ia, thisdomain,
				    &ia->hosts, "netgroup.byhost", &res)) {
				return (res);
			}
		}
	}

	/* Nope */

	return (hard_way(errp, ia, thisdomain));
}
