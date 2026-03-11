#pragma ident "@(#)const.c	23.2 92/06/26	SMI"

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Routines for dealing with constant expressions

	const.c, Sun May 15 08:55:59 1988

		James Gosling,
		Sun Microsystems
 */

#include "tree.h"
#include "const.h"


short
is_const(struct node *tree) {
    return tree->type == INTEGER;
}


long
get_const(struct node *tree) {
    return tree->u.integer;
}
