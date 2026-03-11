#ident "@(#)coerce.c	24.4 91/01/09 LIBNUCLEUS SMI"


/*
 * Copyright (c) 1987-1990 by Sun Microsystems, Inc.
 */


/*
 * Numeric coersion functions.
 *
 * The routines in this file perform various forms of typechecking
 * and coercion of "struct object"'s to be of common types.  They
 * are used by PostScript and NeWS operators which take multiple
 * numeric arguments of various types and wish to operate on all
 * of the operands with the assumption that they are of a common
 * type.  The "to_numeric" and "to_nonint" functions return the
 * type to which all of the arguments were converted for easy
 * dispatch of the correct operator code in the calling function.
 * The "to_fract" functions return an error code indicating no_error
 * in converting all of the arguments to fract, typecheck if a
 * non-numeric is discovered among the arguments, or rangecheck
 * if a numeric cannot be converted to a fract.  The non-binary
 * functions may coerce a numeric argument to a different numeric
 * type before an error is discovered which breaks the PostScript
 * concept of not touching the arguments in case of an error.  The
 * binary functions do not adjust the type fields of the arguments
 * for performance reasons since most of the calling functions will
 * "eat" the arguments anyway.
 */

#include <server/server.h>
#include <portable/portable.h>

#include <NeWS/PostScript.h>

/* Determine if an integer value can be converted to a fract value. */
#define fractable(x)	(((long)x) == ((short)x))

/*
 * Coerce an arbitrary number of numeric "struct object"'s to all
 * be of the same numeric type (integer or real).  This
 * function takes a pointer to the first and last object to convert.
 * All of the objects are assumed to be contiguous between these two.
 * The new common type of the objects is returned.
 */
enum error_type
coerce_to_numeric(opstart, opend)
    register struct object	*opstart;
    register struct object	*opend;
{
    register struct object	*op;
    enum type			ret = integer_type;

    /*
     * Start with the most restrictive assumption about the arguments
     * (that they are all integers) and relax that assumption as it
     * proves itself wrong.  Thus, first assign the return value RET
     * to "integer_type".  When a real argument is discovered,
     * RET is changed to that type and the loop is restarted.
     */

    for (op = --opstart; ++op <= opend; ) {
	switch (op->type) {
	case null_type:	/* this is here to trick compilers into generating
			 * a full jump table */
	default:
	    return typecheck_error_code;
	case integer_type:
	    if (ret == integer_type)
		break;
	    op->value.real = op->value.integer;
	    op->type = real_type;
	    /* NO BREAK */
	case real_type:
	    if (ret != real_type) {
		ret = real_type;
		op = opstart;
	    }
	    break;
	}
    }

    return no_error_code;
}

/*
 * Coerce an arbitrary number of numeric "struct object"'s to all
 * be noninteger (real).  This function takes a pointer to
 * the first and last object to convert.  All of the objects are
 * assumed to be contiguous between these two.  The new common type
 * of the objects is returned.
 */
enum error_type
coerce_to_nonint(opstart, opend)
    register struct object	*opstart;
    register struct object	*opend;
{
    register struct object	*op;

    /* See comment in "coerce_to_numeric" for description of algorithm. */
    for (op = --opstart; ++op <= opend; ) {
	switch (op->type) {
	case null_type:	/* this is here to trick compilers into generating
			 * a full jump table */
	default:
	    return typecheck_error_code;
	case integer_type:
	    op->value.real = op->value.integer;
	    op->type = real_type;
	    break;
	case real_type:
	    break;
	}
    }

    return no_error_code;
}

/*
 * Coerce two "struct object"'s to both be of the same
 * numeric type (integer or real). 
 */
enum error_type
binary_coerce_to_numeric(x1, x2)
    register struct object *x1;
    register struct object *x2;
{
    if (is_numeric_pair(x1, x2) == 0)
      return typecheck_error_code;

    if (x1->type == integer_type && x2->type == integer_type) {
      return no_error_code;
    }

    if (x1->type==integer_type) 
      set_real_type(x1, x1->value.integer);

    if (x2->type==integer_type) 
      set_real_type(x2, x2->value.integer);

    return no_error_code;
}

/*
 * Coerce two  "struct object"'s to both be noninteger
 */

enum error_type
binary_coerce_to_nonint(x1, x2)
    register struct object *x1;
    register struct object *x2;
{
    if (is_numeric_pair(x1, x2) == 0)
	return typecheck_error_code;

    if (x1->type==integer_type) 
      set_real_type(x1, x1->value.integer);

    if (x2->type==integer_type) 
      set_real_type(x2, x2->value.integer);

    return no_error_code;
}


