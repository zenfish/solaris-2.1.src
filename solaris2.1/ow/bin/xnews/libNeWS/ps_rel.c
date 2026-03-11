#ident "@(#)ps_rel.c	24.22 91/07/06 LIBNEWS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <NeWS/PostScript.h>


/* Results from PerformCompare(a,b) are */

#define GT 1		/* a > b */
#define EQ 2		/* a == b */
#define LT 4		/* a < b */


static int
eq_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int eq;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    if (is_string_type(a->type) && !is_readable(a)) {
	declare_error(invalidaccess);
    }
    if (is_string_type(b->type) && !is_readable(b)) {
	declare_error(invalidaccess);
    }
    eq = (equal_object(a, b) || PerformCompare(a, b) == EQ);

    object_decref(a);
    object_decref(b);
    set_boolean_object(a, eq);
    adj_ostack(-1);

    JUMP_OLD;
}


static int
ne_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int ne;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    if (is_string_type(a->type) && !is_readable(a)) {
	declare_error(invalidaccess);
    }
    if (is_string_type(b->type) && !is_readable(b)) {
	declare_error(invalidaccess);
    }
    ne = !(equal_object(a, b) || PerformCompare(a, b) == EQ); 

    object_decref(a);
    object_decref(b);
    set_boolean_object(a, ne);
    adj_ostack(-1);
    JUMP_OLD;
}

 
/* compare_primative(r,a,op,b) is equivalent to: r = a op b */

#define compare_primitive(result, a, op, b) \
    result = PerformCompare(a,b); \
    if (result < 0) { declare_error(typecheck); } \
    result &= (op)


static int
ge_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int ge;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    switch(a->type) {
        case boolean_type:
        case color_type: 
            declare_error(typecheck);
	    break;
	CaseStringType:
	    if (!is_readable(a)) {
	       declare_error(invalidaccess);
	    }
	    break;
        default:
            break;
    }
    if (is_string_type(b->type) && !is_readable(b)) {
	declare_error(invalidaccess);
    }

    compare_primitive(ge, a, GT | EQ, b);

    object_decref(a);
    object_decref(b);
    set_boolean_object(a, ge);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
gt_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int gt;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    switch(a->type) {
        case boolean_type:
        case color_type:
            declare_error(typecheck);
	    break;
	CaseStringType:
	    if (!is_readable(a)) {
	       declare_error(invalidaccess);
	    }
	    break;
        default:
            break;
    }
    if (is_string_type(b->type) && !is_readable(b)) {
	declare_error(invalidaccess);
    }

    compare_primitive(gt, a, GT, b);

    object_decref(a);
    object_decref(b);
    set_boolean_object(a, gt);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
le_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int le;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    switch(a->type) {
        case boolean_type:
        case color_type:
            declare_error(typecheck);
	    break;
	CaseStringType:
	    if (!is_readable(a)) {
	       declare_error(invalidaccess);
	    }
	    break;
        default:
            break;
    }
    if (is_string_type(b->type) && !is_readable(b)) {
	declare_error(invalidaccess);
    }

    compare_primitive(le, a, LT | EQ, b);

    object_decref(a);
    object_decref(b);
    set_boolean_object(a, le);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
lt_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int lt;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    switch(a->type) {
        case boolean_type:
        case color_type:
            declare_error(typecheck);
	    break;
	CaseStringType:
	    if (!is_readable(a)) {
	       declare_error(invalidaccess);
	    }
	    break;
        default:
            break;
    }
    if (is_string_type(b->type) && !is_readable(b)) {
	declare_error(invalidaccess);
    }

    compare_primitive(lt, a, LT, b);

    object_decref(a);
    object_decref(b);
    set_boolean_object(a, lt);
    adj_ostack(-1);
    JUMP_OLD;
}


/* boolean_binary_primitive(r,a,op,b) is equivalent to: r = a op b */

#define boolean_binary_primitive(result, a, op, b) {                  	\
    if (a->type != b->type) { declare_error(typecheck); }		\
    switch (a->type) {                                          	\
    case integer_type:                                          	\
	result->value.integer = (a->value.integer op b->value.integer);	\
	break;								\
    case boolean_type:                                          	\
        result->value.boolean = ((a->value.boolean ? 1 : 0) op (b->value.boolean ? 1 : 0));	\
	break;								\
    default:                                                    	\
        declare_error(typecheck);                               	\
	break;								\
    }                                                           	\
}


static int
and_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    boolean_binary_primitive(a, a, &, b);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
not_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    check_ostackunderflow(1);

    a = ee->ostack_ptr-1;

    switch (a->type) {
    case integer_type:
	set_integer_object(a, ~ a->value.integer);
	break;
    case boolean_type:
	set_boolean_object(a, ! a->value.boolean);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
or_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    boolean_binary_primitive(a, a, |, b);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
xor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;

    check_ostackunderflow(2);

    b = ee->ostack_ptr-1;
    a = ee->ostack_ptr-2;

    boolean_binary_primitive(a, a, ^, b);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
true_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    set_boolean_object(ee->ostack_ptr, TRUE);
    adj_ostack(1);
    JUMP_OLD;
}


static int
false_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    set_boolean_object(ee->ostack_ptr, FALSE);
    adj_ostack(1);
    JUMP_OLD;
}


static int
bitshift_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *shift;
    register struct object *int1;

    check_ostackunderflow(2);

    shift = ee->ostack_ptr-1;
    int1 = shift-1;

    if (shift->type != integer_type || int1->type != integer_type) {
	declare_error(typecheck);
    }

    /*  If shift is negative then a right shift by (-shift) bits is
     *  performed.
     */

    int1->value.integer = shift->value.integer >= 0
			  ?
			  int1->value.integer <<  (shift->value.integer)
			  :
			  int1->value.integer >> -(shift->value.integer);

    adj_ostack(-1);

    JUMP_OLD;
}


initialize_ps_relational()
{
    define_operator("eq", eq_prim); 
    define_operator("ne", ne_prim); 
    define_operator("ge", ge_prim); 
    define_operator("gt", gt_prim); 
    define_operator("le", le_prim); 
    define_operator("lt", lt_prim); 
    define_operator("and", and_prim); 
    define_operator("not", not_prim); 
    define_operator("or", or_prim); 
    define_operator("xor", xor_prim); 
    define_operator("true", true_prim); 
    define_operator("false", false_prim); 
    define_operator("bitshift", bitshift_prim); 
}
