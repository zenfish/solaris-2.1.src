/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Definitions having to do with pattern matching

	match.h, Sun May 15 07:40:09 1988

		James Gosling,
		Sun Microsystems
 */

#ifndef _MATCH_H
#define _MATCH_H

#pragma ident "@(#)match.h	23.7 92/06/28	SMI"

#ifndef _TREE_H
#include "tree.h"
#endif

struct template {
    struct node		*left,
    			*right;
    struct node		*replacement;
    struct template    **backlink;
    struct template	*sameset;
    struct template	*next;
    int			 flags;
    char		 replaceafter;
};

struct ruleset {
    struct template *templates;
    struct ruleset  *prev;
};

struct ruleset		*thisruleset;

struct template		*templates[N_OPS];

struct match_state {
    int		 mask;
    struct node	*vars[10];
};

extern int		 max_expand_depth;

/* Remove comments from prototypes if bad calls to this function are fixed. */
extern void		 addrule(/*	struct node *template,
					struct node *replacement,
					int	    replaceafter
				  */);
extern struct node	*apply_rules( struct node *tree);
extern void		 defprefix(struct node *keyword, struct node *proc);
extern int		 has_typedef( struct node *n);
extern void		 make_typekey(struct node *n);
extern int		 try_match(   struct node		*tree,
				      struct node		*template,
				      struct match_state	*state,
				      int			 allow_meta);

#endif /* _MATCH_H */
