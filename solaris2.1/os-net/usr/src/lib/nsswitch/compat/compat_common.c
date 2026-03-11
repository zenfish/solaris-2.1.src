/*
 *	compat_common.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)compat_common.c	1.3	92/07/14 SMI"

#include "compat_common.h"
#include <malloc.h>
#include <string.h>

/*
 * Routines to manage list of "-" users for get{pw, sp, gr}ent().  Current
 *   implementation is completely moronic; we use a linked list.  But then
 *   that's what it's always done in 4.x...
 */

struct setofstrings {
	char			*name;
	struct setofstrings	*next;
	/*
	 * === Should get smart and malloc the string and pointer as one
	 *	object rather than two.
	 */
};

void
__strset_free(ssp)
	strset_t	*ssp;
{
	strset_t	cur, nxt;

	for (cur = *ssp;  cur != 0;  cur = nxt) {
		nxt = cur->next;
		free(cur->name);
		free(cur);
	}
	*ssp = 0;
}

boolean_t
__strset_add(ssp, nam)
	strset_t	*ssp;
	const char	*nam;
{
	strset_t	new;

	if (0 == (new = (strset_t) malloc(sizeof (*new)))) {
		return (B_FALSE);
	}
	if (0 == (new->name = malloc(strlen(nam) + 1))) {
		free(new);
		return (B_FALSE);
	}
	strcpy(new->name, nam);
	new->next = *ssp;
	*ssp = new;
	return (B_TRUE);
}

boolean_t
__strset_in(ssp, nam)
	const strset_t	*ssp;
	const char	*nam;
{
	strset_t	cur;

	for (cur = *ssp;  cur != 0;  cur = cur->next) {
		if (strcmp(cur->name, nam) == 0) {
			return (B_TRUE);
		}
	}
	return (B_FALSE);
}


/*
 * Lookup and enumeration routines for +@group and -@group.  In 4.x, "group"
 *   here meant "YP netgroup";  since we haven't yet (27-Jan-92) produced a
 *   NIS+ replacement, "group" still means just "YP netgroup" here.  This means
 *   you can configure nsswitch.conf till you're blue in the face and it'll
 *   still go to YP (if it's up) for +@group and -@group in "compat".  ====
 * Note that both passwd and shadow use these routines and affect the state;
 *   but they were doing that anyway, since they end up calling getnetgrent().
 *   Ugh.
 */

static char *yp_domain;

/*
 * Can't see any prototypes for these in .h files, so...
 */
extern int	innetgr(const char *, const char *,
			const char *, const char *);
extern		setnetgrent(const char *);
extern int	getnetgrent(char **, char **, char **);
extern		endnetgrent(void);

boolean_t
__ugroup_in(group, user)
	const char *group;
	const char *user;
{
	if (yp_domain == 0) {
		if (yp_get_default_domain(&yp_domain) != 0) {
			return (B_FALSE);	/* ==== Any better ideas? */
		}
	}
	return (innetgr(group, 0, user, yp_domain));
}

boolean_t
__ugroup_all_in(group)
	const char *group;
{
	/*
	 * 4.x does this;  ours not to reason why...
	 */
	return (__ugroup_in(group, "*"));
}

void
__ugroup_set_gr(group)
	const char *group;
{
	setnetgrent(group);
}

void
__ugroup_end_gr()
{
	/*
	 * ==== Would it be nicer to other users if we only did this in cases
	 *   where we'd actually done at least a setnetgrent()?  Maybe not.
	 */
	endnetgrent();
}

boolean_t
__ugroup_next_u(up)
	char **up;
{
	char *host, *domain;

	while (getnetgrent(&host, up, &domain)) {
		if (*up != 0) {
			return (B_TRUE);
		}
	}
	return (B_FALSE);
}
