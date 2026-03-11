#pragma ident "@(#)tradeoff.c	23.3 92/06/26	SMI"

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Routines for dealing with probabilities

	probabilities.c, Sat Jun  4 10:55:12 1988

		James Gosling,
		Sun Microsystems
 */

#include <stdio.h>
#include <string.h>
#include "match.h"
#include "yylex.h"

#define DEFAULTTRIPS 10

struct costs {
    long        space;
    double      time;
};


/* return the probability of node n evaluating true.  -1 means can't guess. */
static double
P(struct node *n) {
    struct template	*t;
    struct match_state	 ms;

    if (n == 0)
	return 0;
    switch (n->type) {
    case INTEGER:
	return n->u.integer != 0;
    case REAL:
	return n->u.real != 0;
    }
    if ((flags[n->type] & OP_BIN) == 0)
	return -1;
    for (t = templates[n->type]; t; t = t->next)
	if (t->flags & FL_PROB) {
	    memset(&ms, 0, sizeof ms);
	    if (try_match(n->u.bin.left, t->left, &ms, 1)
		    && try_match(n->u.bin.right, t->right, &ms, 1)) {
		if (t->replacement->type == REAL)
		    return t->replacement->u.real;
		if (t->replacement->type == INTEGER)
		    return t->replacement->u.integer;
		break;
	    }
	}
    if (invertop[n->type])
	if (n->type == '!') {
	    double      p = P(n->u.bin.right);
	    return p < 0 ? p : 1 - p;
	}
	else
	    for (t = templates[invertop[n->type]]; t; t = t->next)
		if (t->flags & FL_PROB) {
		    memset(&ms, 0, sizeof ms);
		    if (try_match(n->u.bin.left, t->left, &ms, 1)
			    && try_match(n->u.bin.right, t->right, &ms, 1)) {
			if (t->replacement->type == REAL)
			    return 1.0 - t->replacement->u.real;
			if (t->replacement->type == INTEGER)
			    return 1.0 - t->replacement->u.integer;
			break;
		    }
		}
    if (n->type == ANDAND) {
	double      pl = P(n->u.bin.left);
	double      pr;
	if (pl == 0)
	    return 0;
	pr = P(n->u.bin.right);
	if (pr == 0)
	    return 0;
	if (pl < 0 || pr < 0)
	    return -1;
	return pl * pr;
    }
    if (n->type == OROR) {
	double      pl = P(n->u.bin.left);
	double      pr;
	if (pl == 1.0)
	    return 1.0;
	pr = P(n->u.bin.right);
	if (pr == 1.0)
	    return 1.0;
	if (pl < 0 || pr < 0)
	    return -1;
	return pl + pr - pl * pr;
    }
    return -1;
}


static struct node *
tradeoff(struct node *n, struct costs *c, double prob) {
    struct costs	 lcost,
			 rcost;
    struct node		*left,
			*right;

    if (n == 0) {
	c->space = 0;
	c->time  = 0;
	return n;
    }
    if (   ((flags[n->type] & OP_BIN) == 0)
        || (n->type == SIZEOF)
	|| (   (n->u.bin.left == concat_key)
	    && (n->type == '('))
       )
    {
	c->space = 1;
	c->time  = prob;
	return n;
    }
    if ( (n->u.bin.left == tradeoff_key) && (n->type == '(') ) {
	if ( (n->u.bin.right == 0) || (n->u.bin.right->type != ARGLIST) ) {
	    error(n, "$tradeoff takes two parameters");
	} else {
	    int    takeleft;
	    left  = tradeoff(n->u.bin.right->u.bin.left,  &lcost, prob);
	    right = tradeoff(n->u.bin.right->u.bin.right, &rcost, prob);
	    takeleft = prob >= pthresh ? lcost.time < rcost.time
		: lcost.space < rcost.space;
	    if (  (takeleft ? (lcost.time/rcost.time) : (rcost.time/lcost.time))
	        > mingain)
	    {
		takeleft = lcost.space < rcost.space;
	    }
	    if (takeleft) {
		if (verbose)
		    fprintf(stderr, "%7.3ft %7.2fs\n",
			    lcost.time  / rcost.time,
			    lcost.space / (float) rcost.space);
		*c = lcost;
		return left;
	    } else {
		if (verbose)
		    fprintf(stderr, "%7.3ft %7.2fs\n",
			    rcost.time  / lcost.time,
			    rcost.space / (float) lcost.space);
		*c = rcost;
		return right;
	    }
	}
    }
    if ( (n->u.bin.left == trips_key) && (n->type == '(') ) {
	if ( (n->u.bin.right == 0) || (n->u.bin.right->type != ARGLIST) ) {
	    error(n, "$trips takes two parameters");
	} else {
	    left  = n->u.bin.right->u.bin.left;
	    right = tradeoff(n->u.bin.right->u.bin.right, &rcost, prob);
	    *c = rcost;
	    if (left->type == INTEGER) {
		c->time = c->time * left->u.integer / DEFAULTTRIPS;
	    } else if (left->type == REAL) {
		c->time = c->time * left->u.real    / DEFAULTTRIPS;
	    }
	    return right;
	}
    }
    switch (n->type) {
    case '?':{
	    double      p = P(n->u.bin.left);
	    if (p < 0) {
		p = 0.5;
	    }
	    left  = tradeoff(n->u.bin.right->u.bin.left,  &lcost, prob * p);
	    right = tradeoff(n->u.bin.right->u.bin.right, &rcost, prob * (1-p));
	    rcost.space += lcost.space;
	    rcost.time  += lcost.time;
	    if (   (left  != n->u.bin.right->u.bin.left)
		|| (right != n->u.bin.right->u.bin.right))
	    {
		n->u.bin.right = newbin(n->u.bin.right->type, left, right,
					n->line);
	    }
	    right = n->u.bin.right;
	    left  = tradeoff(n->u.bin.left, &lcost, prob);
	}
	break;
    default:
	left  = tradeoff(n->u.bin.left,  &lcost, prob);
	right = tradeoff(n->u.bin.right, &rcost, prob);
	break;
    }
    c->space = scost[n->type] + lcost.space + rcost.space;
    c->time  = tcost[n->type] * prob + lcost.time + rcost.time;
    switch (n->type) {
    case FOR:
    case WHILE:
    case DO:
	c->time *= DEFAULTTRIPS;
	break;
    case CAST:
	*c = rcost;
	break;
    case DECLARE:
	c->time  = 0;
	c->space = 0;
	break;
    }
    return ( (left != n->u.bin.left) || (right != n->u.bin.right) )
	? newbin(n->type, left, right, n->line)
	: n;
}

struct node *
do_tradeoffs(struct node *n) {
    struct costs	c;
    return tradeoff(apply_rules(n), &c, 1.0);
}
