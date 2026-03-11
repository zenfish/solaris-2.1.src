#pragma ident "@(#)allocation.c	23.9 92/07/16	SMI"

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Routines to allocate objects

	allocation.c, Fri May 13 14:11:56 1988

		James Gosling,
		Sun Microsystems
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tree.h"
#include "allocation.h"
#include "match.h"

static      costoverruns;
static      nodesalloced;

#define HASHSIZE 1023
static struct node *strhash[HASHSIZE];
static struct node *inthash[HASHSIZE];

#define NHASHSIZE (1<<13)
static struct node *nhash[NHASHSIZE];


struct node *
find_string(char *string, int length, int type) {
    unsigned hash = 0;
    {
	char *sp = string + length;
	while (--sp >= string) {
	    hash = (hash << 6) - hash + *sp;
	}
    }
    {
	struct node **np = &strhash[hash % HASHSIZE];
	struct node  *n;
	while (n = *np) {
	    if (   (n->hash == hash)
		&& (strncmp(n->u.name.str, string, length) == 0))
	    {
		/*		return n->u.name.templates
		 *		? n->u.name.templates->replacement
		 *		: n;
		 */
		return n;
	    }
	    np = &n->next;
	}
	n = (struct node *)malloc(length + (int)((struct node *)0)->u.name.str);
	memset(n, 0, (int)((struct node *)0)->u.name.str);
	*np       = n;
	n->type   = type;
	n->line   = lineno;
	n->file   = thisfile;
	n->flags  = FL_SEFF;
	n->reused = 1;
	if (type == STRING) {
	    n->flags |= FL_CONST;
	}
	n->hash          = hash;
	n->u.name.length = length;
	memcpy(n->u.name.str, string, length);
	return n;
    }
}


struct node *
find_integer(int i) {
    {
	struct node **np = &inthash[((unsigned) i) % HASHSIZE];
	struct node  *n;
	while (n = *np) {
	    if (n->u.integer == i) {
		return n;
	    }
	    np = &n->next;
	}
	n               = (struct node *)malloc(sizeof(struct node));
	*np             = n;
	n->type		= INTEGER;
	n->line		= lineno;
	n->file		= thisfile;
	n->flags	= FL_SEFF | FL_CONST;
	n->hash		= i;
	n->reused	= 1;
	n->next		= 0;
	n->u.integer	= i;
	n->comment	= 0;
	return n;
    }
}


struct node *
find_real(double r) {
    {
	struct node **np = &inthash[((unsigned) (r * 10)) % HASHSIZE];
	struct node  *n;
	while (n = *np) {
	    if (n->u.real == r) {
		return n;
	    }
	    np = &n->next;
	}
	n          = (struct node *)malloc(sizeof(struct node));
	*np        = n;
	n->type    = REAL;
	n->line    = lineno;
	n->file    = thisfile;
	n->flags   = FL_SEFF | FL_CONST;
	n->hash    = 0;
	n->reused  = 1;
	n->next    = 0;
	n->u.real  = r;
	n->comment = 0;
	return n;
    }
}


struct node *
NEWBIN(int type, struct node *left, struct node *right, int lineno) {
    struct node	*n;
    int		 hash;
    if (type == ';') {
	if ( (left == 0) || (left->flags & FL_SEFF) ) {
	    return right;
	} else if ( (right == 0) || (right->flags & FL_SEFF) ) {
	    return left;
	}
	if ( (left->type == ';') && (left->u.bin.left->type != DECLARE) ) {
	    return argappend(left, right, ';');
	}
    }
    if (   (flags[type] & OP_COLLAPSE1)
	&& (   (left       == 0)
	    || (left->type == INTEGER)
	    || (left->type == REAL)
	   )
       )
    {
	int	val = ( (left == 0)
		       ? 0
		       : ( (left->type == INTEGER)
		          ? left->u.integer
			  : (left->u.real != 0)
			 )
		      );

	switch (type) {
	case '?':
	    return val ? right->u.bin.left : right->u.bin.right;
	case WHILE:
	    if (val == 0) {
		return 0;
	    }
	    break;
	case DO:
	    if (val == 0) {
		return right;
	    }
	    break;
	case SWITCH:
	    if (left && (left->type == REAL)) {
		break;
	    }
	    return switch_extract(val, right);
	}
    }
    if (   (flags[type] & OP_COLLAPSE)
	&& ((left  == 0) || (left->type  == INTEGER) || (left->type  == REAL))
	&& ((right == 0) || (right->type == INTEGER) || (right->type == REAL))
       )
    {
	int         real = 0;
	long        li,
	            ri;
	double      lr,
	            rr;
	if (left == 0) {
	    li = 0;
	    lr = 0;
	} else if (left->type == INTEGER) {
	    if (right && right->type == REAL) {
		lr = left->u.integer, real++;
	    } else {
		li = left->u.integer;
	    }
	} else {
	    lr = left->u.real;
	    real++;
	}
	if (right == 0) {
	    ri = 0;
	    rr = 0;
	} else if (right->type == REAL) {
	    rr = right->u.real;
	} else if (real) {
	    rr = right->u.integer;
	} else {
	    ri = right->u.integer;
	}
	if (real) {
	    switch (type) {
	    case '+':
		return find_real(lr +     rr);
	    case '-':
		return find_real(lr -     rr);
	    case '!':
		return find_real(        !rr);
	    case '*':
		return find_real(lr *     rr);
	    case '/':
		return find_real(lr /     rr);
	    case '>':
		return find_integer(lr >  rr);
	    case '<':
		return find_integer(lr <  rr);
	    case EQ:
		return find_integer(lr == rr);
	    case LE:
		return find_integer(lr <= rr);
	    case GE:
		return find_integer(lr >= rr);
	    case NE:
		return find_integer(lr != rr);
	    case OROR:
		return find_integer(lr || rr);
	    case ANDAND:
		return find_integer(lr && rr);
	    }
	} else {
	    switch (type) {
	    case '+':
		return find_integer(li +  ri);
	    case '-':
		return find_integer(li -  ri);
	    case '!':
		return find_integer(     !ri);
	    case '%':
		return find_integer(li %  ri);
	    case '^':
		return find_integer(li ^  ri);
	    case '&':
		return find_integer(li &  ri);
	    case '*':
		return find_integer(li *  ri);
	    case '|':
		return find_integer(li |  ri);
	    case '~':
		return find_integer(     ~ri);
	    case '/':
		return find_integer(li /  ri);
	    case '>':
		return find_integer(li >  ri);
	    case '<':
		return find_integer(li <  ri);
	    case EQ:
		return find_integer(li == ri);
	    case LE:
		return find_integer(li <= ri);
	    case GE:
		return find_integer(li >= ri);
	    case NE:
		return find_integer(li != ri);
	    case OROR:
		return find_integer(li || ri);
	    case ANDAND:
		return find_integer(li && ri);
	    case SHLEFT:
		return find_integer(li << ri);
	    case SHRIGHT:
		return find_integer(li >> ri);
	    }
	}
    }
    if (type == ';') {
	hash = (int) left;
    } else {
	hash = (((int) left) >> 2) + (((int) right) >> 2) + (type << 7) - type;
    }
    for (n = nhash[hash & (NHASHSIZE - 1)]; n; n = n->next) {
	if (   (n->hash        == hash)
	    && (n->u.bin.left  == left)
	    && (n->u.bin.right == right)
	    && (n->type        == type)
	   )
	{
	    n->reused = 1;
	    return n;
	}
    }
    n = (struct node *)palloc((int)&((struct node *)0)->u.bin
                               + sizeof n->u.bin);
    nodesalloced++;
    n->type        = type;
    n->line        = lineno;
    n->file        = thisfile;
    n->flags       = 0;
    n->reused      = (type != ';');
    n->hash        = hash;
    n->u.bin.left  = left;
    n->u.bin.right = right;
    n->next        = nhash[hash & (NHASHSIZE - 1)];
    nhash[hash & (NHASHSIZE - 1)] = n;
    n->comment     = lastcomment;
    lastcomment    = 0;
    if (   (   (type == CAST)
            || (   (flags[type] & OP_SEFF)
	        && ( (left == 0) || (left->flags & FL_SEFF) )
	       )
	   )
	&& ( (right == 0) || (right->flags & FL_SEFF))
       )
    {
	n->flags |= FL_SEFF;
    }
    if (type == DECLARE && has_typedef(left)) {
	make_typekey(right);
    }
    return n;
}


static int	nappends,
		neasyappends;

struct node *
argappend(struct node *arglist,  struct node *newarg, int joiner) {
    if (newarg == 0) {
	return arglist;
    }
    if (arglist == 0) {
	return newarg;
    }
    if (arglist->type == joiner) {
	struct node *rest = argappend(arglist->u.bin.right, newarg, joiner);
	nappends++;
	if (arglist->reused) {
	    return newbin(joiner, arglist->u.bin.left, rest, arglist->line);
	} else {
	    neasyappends++;
	    arglist->u.bin.right = rest;
	    return arglist;
	}
    }
    return newbin(joiner, arglist, newarg, arglist->line);
}


static int		maxaddr;
static struct  poolptr {
    struct pool *pool;
    int          left;
}			currentpool, firstpool;

void *
palloc(int size) {
    if (currentpool.left >= size) {
	currentpool.left -= size;
	return (void *) (currentpool.pool->space + (BLOCKSIZE - currentpool.left
						    - size));
    }
    if (size > BLOCKSIZE) {
	return malloc(size);
    }
    if (currentpool.pool != 0 && currentpool.pool->next) {
	currentpool.pool = currentpool.pool->next;
    } else {
	struct pool *new;
	new       = (struct pool *)malloc(sizeof *new);
	new->next = 0;
	if (currentpool.pool) {
	    currentpool.pool->next = new;
	}
	currentpool.pool = new;
    }
    currentpool.left = BLOCKSIZE - size;
    if ((int) currentpool.pool >= maxaddr) {
	maxaddr = (int) (currentpool.pool + 1);
    }
    return (void *) currentpool.pool->space;
}


void
resetstorage(void) {
    if (firstpool.pool) {
	currentpool    = firstpool;
	firstpool.pool = 0;
    }
}


void
markstorage(void) {
/*    if (firstpool.pool == 0) {
 *	firstpool = currentpool;
 *    }
 */
}


void
protectstorage(void) {
    firstpool.pool = 0;
}


void
DumpMemStats(void) {
    double      used;
    char        units;

    if (maxaddr >= 1024 * 1024) {
	used  = maxaddr / (1024.0 * 1024.0);
	units = 'M';
    } else {
	used  = maxaddr / 1024.0;
	units = 'K';
    }
    fprintf(stderr, "%6.2f %cb memory used; %d nodes.\n", used, units,
    		nodesalloced);
    if (costoverruns) {
	fprintf(stderr, "%6d cost overruns (%d%%)\n", costoverruns,
		costoverruns * 100 / nodesalloced);
    }
    /*  max_expand_depth comes from match.c via match.h */
    if (max_expand_depth > 0) {
	fprintf(stderr, "%6d max expansion depth\n", max_expand_depth);
    }
    if (nappends > 0) {
	fprintf(stderr, "%6.2f%% easy appends\n", neasyappends*100.0/nappends);
    }
}
