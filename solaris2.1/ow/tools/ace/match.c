#pragma ident "@(#)match.c	23.6 92/06/28	SMI"

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Routines to handle tree matching

	match.c, Sun May 15 07:46:19 1988

		James Gosling,
		Sun Microsystems
 */

#include "tree.h"
#include "const.h"
#include "print.h"
#include "match.h"
#include <stdio.h>
#include <string.h>

static struct node	*expand_replacement(struct node		*tree,
					    struct match_state	*state);
       struct node	*apply_rules(struct node *tree);
static struct node 	*perform_let(struct node *tree);

static int		 early;

static struct node *
suggest_replacement(int type, struct node *left, struct node *right) {
    struct match_state	 ms;
    struct template	*t;

#ifdef STATS
    int listlen = 0;
    n_tests[type]++;
#endif

    if (type == '(' && left->type == IDENT)
	for (t = templates['(']; t; t = t->next) {

#ifdef STATS
	    listlen++;
#endif

	    ms.mask = 0;
	    if (   left == t->left
		&& (!t->replaceafter || !early)
		&& try_match(right, t->right, &ms, 1))
	    {
		struct node *new;

#ifdef STATS
		if (listlen > n_maxlen[type])
		    n_maxlen[type] = listlen;
#endif

		new = expand_replacement(t->replacement, &ms);
		if (new && new->type == type
			&& new->u.bin.left == left
			&& new->u.bin.right == right)
		    return 0;
		return new;
	    }
	}
    else
	for (t = templates[type]; t; t = t->next) {

#ifdef STATS
	    listlen++;
#endif

	    if ((t->flags & FL_PROB) == 0
		&& (!t->replaceafter || !early)) {
		ms.mask = 0;
		if (try_match(left, t->left, &ms, 1)
			&& try_match(right, t->right, &ms, 1)) {
		    struct node *new;

#ifdef STATS
		    if (listlen > n_maxlen[type])
			n_maxlen[type] = listlen;
#endif

		    new = expand_replacement(t->replacement, &ms);
		    if (new && new->type == type
			    && new->u.bin.left == left
			    && new->u.bin.right == right)
			return 0;
		    return new;
		}
	    }
	}

#ifdef STATS
    if (listlen > n_maxlen[type])
	n_maxlen[type] = listlen;
    n_failures[type]++;
#endif

    return 0;
}


int
try_match(struct node		*tree,
	  struct node		*template,
	  struct match_state	*state,
	  int			 allow_meta)
{
    if (template == 0)
	return tree == 0;
    if (tree == 0)
	return 0;
    if ((template->flags & FL_METAVAR) && allow_meta) {
	if (tree->type == ARGLIST)
	    return 0;
	if ((state->mask&(1<<(template->flags & 0xFF))) == 0) {
	    if ((template->flags & FL_SEFF)
		    && !(tree->flags & FL_SEFF)
		    && !(tree->u.bin.left == concat_key
			 && tree->type == '('
			 && tree->u.bin.right
			 && (tree->u.bin.right->flags & FL_SEFF)))
		return 0;
	    if ((template->flags & FL_CONST)
		    && !(tree->flags & FL_CONST))
		return 0;
	    state->vars[template->flags & 0xFF] = tree;
	    state->mask |= 1<<(template->flags & 0xFF);
	    return 1;
	}
	else
	    return try_match(tree, state->vars[template->flags & 0xFF], 0, 0);
    }
    if (template == tree)
	return 1;
    return    (flags[template->type] & OP_BIN)
	   && template->type == tree->type
	   && try_match(tree->u.bin.left,  template->u.bin.left,  state,
	   		allow_meta)
	   && try_match(tree->u.bin.right, template->u.bin.right, state,
			allow_meta);
}


struct backthread {
   struct backthread *prev;
   struct node *n;
};


#ifdef undef
static void
check_dup(struct node *tree, struct backthread *target) {
    struct backthread *p;
    if (tree == 0) {
	return;
    }
    for (p = target; p; p = p->prev) {
	if (p->n == tree) {
	    fprintf(stderr, "Dup in tree");
	    abort(0);
	}
    }
    if (flags[tree->type] & OP_BIN) {
	struct backthread this;
	this.prev = target;
	this.n    = tree;
	check_dup(tree->u.bin.left,  &this);
	check_dup(tree->u.bin.right, &this);
    }
}
#endif

int max_expand_depth;


static struct node *
expand_replacement(struct node *tree, struct match_state *state) {
    struct node	*left,
		*right,
		*ret;
    static int	 expand_depth = 0;
    ret = tree;
    expand_depth++;
    if (expand_depth > max_expand_depth)
	max_expand_depth = expand_depth;
/*- if (expand_depth > 150)
	error(tree, "Runaway expansion");
    else */ if (tree != 0)
	if ((tree->flags & FL_METAVAR) && state) {
	    if (state->mask & (1 << (tree->flags & 0xFF)))
		ret = expand_replacement(state->vars[tree->flags & 0xFF], 0);
	}
	else if ((flags[tree->type] & OP_BIN) != 0) {
	    left = expand_replacement(tree->u.bin.left, state);
	    if (tree->type == '?' && is_const(left))
		ret = expand_replacement(get_const(left)
					 ? tree->u.bin.right->u.bin.left
					 : tree->u.bin.right->u.bin.right,
					 state);
	    else {
		right = expand_replacement(tree->u.bin.right, state);
		if (left != tree->u.bin.left || right != tree->u.bin.right)
		    ret = newbin(tree->type, left, right, tree->line);
	    }
	}
    expand_depth--;
    return ret;
}


struct node *
apply_rules(struct node *tree) {
    struct node	*left,
		*right,
		*ret;
retry:
    if (tree == 0)
	return 0;
    if ((flags[tree->type] & OP_BIN) == 0) {
	if (tree->type == IDENT && tree->u.name.templates) {
	    if (debug) {
		column = 0;
		printf("\nReplacing: ");
		PrintStatement(tree, 0);
		column = 0;
		printf("\nWith: ");
		PrintStatement(tree->u.name.templates->replacement, 0);
	    }
	    return tree->u.name.templates->replacement;
	}
	return tree;
    }
    if (tree->type == '(' && tree->u.bin.left == let_key)
	return perform_let(tree->u.bin.right);
    early++;
    ret = suggest_replacement(tree->type, tree->u.bin.left,
			      tree->u.bin.right);
    early--;
    if (ret && ret != tree) {
	if (debug) {
	    column = 0;
	    printf("\nReplacing: ");
	    PrintStatement(tree, 0);
	    column = 0;
	    printf("\nWith: ");
	    PrintStatement(ret, 0);
	}
	tree = ret;
	goto retry;
    }
    left = apply_rules(tree->u.bin.left);
    if (tree->type == '?' && is_const(left)) {
	tree = get_const(left)
	    ? tree->u.bin.right->u.bin.left
	    : tree->u.bin.right->u.bin.right;
	goto retry;
    }
    right = apply_rules(tree->u.bin.right);
    ret = suggest_replacement(tree->type, left, right);
    if (ret) {
	if (debug) {
	    column = 0;
	    printf("\nReplacing: ");
	    PrintStatement(tree, 0);
	    column = 0;
	    printf("\nWith: ");
	    PrintStatement(ret, 0);
	}
	tree = ret;
	goto retry;
    }
    if (left == tree->u.bin.left && right == tree->u.bin.right)
	return tree;
    return newbin(tree->type, left, right, tree->line);
}


void
addrule(template, replacement, replaceafter)
    struct node *template,
    		*replacement;
    int		 replaceafter;
{
    struct template	**pt,
			 *t;
    int			  probability = 0;
    if (debug) {
	column = 0;
	printf("\n$replace ");
	PrintStatement(template, 0);
	column = 0;
	printf("\n$with ");
	PrintStatement(replacement, 0);
    }
    if (template->type == '(' && template->u.bin.left == prob_key) {
	probability = 1;
	template = template->u.bin.right;
    }
    if (template->type == IDENT)
	pt = &template->u.name.templates;
    else {
	if ((flags[template->type] & OP_BIN) == 0)
	    return;
	pt = &templates[template->type];
	while (t = *pt)
	    pt = &t->next;
    }
    t = (struct template *) palloc(sizeof(struct template));
    memset(t, 0, sizeof *t);
    t->next     = *pt;
    *pt         = t;
    t->backlink = pt;
    if (thisruleset) {
	t->sameset = thisruleset->templates;
	thisruleset->templates = t;
    }
    t->left         = template->u.bin.left;
    t->right        = template->u.bin.right;
    t->replacement  = replacement;
    t->replaceafter = replaceafter;
    if (probability)
	t->flags |= FL_PROB;
}


static void
push_ruleset(struct ruleset *rs) {
    memset(rs, 0, sizeof *rs);
    rs->prev = thisruleset;
    thisruleset = rs;
}


static void
pop_ruleset(struct ruleset *rs) {
    struct template	*t,
			*next;
    thisruleset = rs->prev;
    for (t = rs->templates; t; t = next) {
	next = t->sameset;
	*t->backlink = t->next;
    }
}


static struct node *
extract_to_break(struct node *tree) {
    if (tree == 0)
	return 0;
    switch (tree->type) {
    case ';':{
	    struct node *left;
	    left = extract_to_break(tree->u.bin.left);
	    if (left)
		return newbin(';', left,
			      extract_to_break(tree->u.bin.right), -1);
	    else
		return 0;
	}
    case BREAK:
    case CONTINUE:
	return 0;
    case DEFAULT:
    case CASE:
	return extract_to_break(tree->u.bin.right);
    }
    return tree;
}


struct node *
switch_extract(int value, struct node *tree) {
    struct node *n;
    struct node *target_node = 0;
    for (n = tree; n;) {
	struct node *subn;
	struct node *thisn = n;
	if (n->type == ';')
	    subn = n->u.bin.left, n = n->u.bin.right;
	else
	    subn = n, n = 0;
	if (subn == 0)
	    continue;
	if (subn->type == DEFAULT)
	    target_node = thisn;
	if (subn->type == CASE && subn->u.bin.left->type == INTEGER
		&& subn->u.bin.left->u.integer == value) {
	    target_node = thisn;
	    break;
	}
    }
    return extract_to_break(target_node);
}


static struct node *
perform_let1(struct node *tree) {
    if (tree && tree->type == ARGLIST && tree->u.bin.right->type == ARGLIST) {
	struct node *left,
	           *right;
	left = apply_rules(tree->u.bin.left);
	right = apply_rules(tree->u.bin.right->u.bin.left);
	tree = perform_let1(tree->u.bin.right->u.bin.right);
	addrule(left, right);
    }
    return tree;
}


static struct node *
perform_let(struct node *tree) {
    struct ruleset rules;
    push_ruleset(&rules);
    tree = apply_rules(perform_let1(tree));
    pop_ruleset(&rules);
    return tree;
}


void
defprefix(struct node *keyword, struct node * proc) {
    keyword->type              = PREFIX;
    keyword->flags             = FL_KEYWORD;
    keyword->u.name.prefixproc = proc;
}


int
has_typedef(struct node *n) {
    if (n == typedef_key)
	return 1;
    if (n == 0)
	return 0;
    if (n->flags == (FL_TYPEDEF | T_TYPEDEF))
	return 0;
    if ((flags[n->type] & OP_BIN) == 0)
	return 0;
    return has_typedef(n->u.bin.left) || has_typedef(n->u.bin.right);
}


void
make_typekey(struct node *n) {
    if (n == 0)
	return;
    switch (n->type) {
    case IDENT:
	n->type = TYPE;
	n->flags = FL_TYPEDEF;
	break;
    case '(':
    case '[':
	make_typekey(n->u.bin.left);
	break;
    default:
	if (flags[n->type] & OP_BIN) {
	    make_typekey(n->u.bin.left);
	    make_typekey(n->u.bin.right);
	    break;
	}
    }
}
