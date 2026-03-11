#ident "@(#)ps_math.c	24.32 92/02/06 LIBNEWS SMI"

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
#include <math.h>
#include "ps_math.h"


#if defined(__STDC__)
extern double aint(double); /* missing from <math.h> */
#endif


#define isnbit(x,n) \
    ((x) > 0 ? (x) < (1 << (n)) : ((x) < 0 ? (x) > (1 << (n)) : TRUE))


#ifndef object_to_double
#define object_to_double(p, d) {		\
    switch ((p)->type) {			\
    case integer_type:				\
        (d) = (p)->value.integer;		\
        break;					\
    case real_type:				\
        (d) = (p)->value.real;			\
        break;					\
    default:					\
        declare_error(typecheck);		\
    }						\
}
#endif /* object_to_double */


static int
add_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    double da;
    double db;

    /* num1 num2 => sum */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    /* Try integer add */

    if (a->type == integer_type && b->type == integer_type) {
        register int ia;
        register int ib;
        register int ic;

        ia = a->value.integer;
        ib = b->value.integer;
        ic = ia + ib;

        /* Check for overflow */

        if (ia > 0) {
            if (ib > 0 && ic < 0)
                goto do_double; /* overflow */
        } else if (ia < 0) {
            if (ib < 0 && ic >= 0)
                goto do_double; /* overflow */
        }

        set_integer_object(a, ic);
        adj_ostack(-1);
        JUMP_OLD;
    }

do_double:

    object_to_double(a, da)
    object_to_double(b, db)

    set_real_object(a, da + db);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
div_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    double da;
    double db;

    /* num1 num2 => quotient */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    object_to_double(a, da)
    object_to_double(b, db)

    if (db == 0.0) {
        declare_error(undefinedresult);
    }

    set_real_object(a, da / db);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
idiv_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;

    /* int1 int2 => quotient */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    if (a->type != integer_type || b->type != integer_type) {
	declare_error(typecheck);
    }

    /* Special cases: divide by zero and the single special case    */
    /* where dividing 2 valid integers will have a "real" result:   */
    /*      (MAX NEGATIVE INTEGER / -1)  >  MAX POSITIVE INTEGER    */

    if (b->value.integer == 0 ||
            (a->value.integer == 0x80000000 && b->value.integer == -1)) {
        declare_error(undefinedresult);
    }

    a->value.integer = a->value.integer / b->value.integer;

    adj_ostack(-1);
    JUMP_OLD;
}


static int
mod_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;

    /* int1 int2 => remainder */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    if (a->type != integer_type || b->type != integer_type) {
	declare_error(typecheck);
    }

    if (b->value.integer == 0) {
	declare_error(undefinedresult);
    }

    a->value.integer = a->value.integer % b->value.integer;

    adj_ostack(-1);
    JUMP_OLD;
}


static int
mul_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    register int wasint;
    double da;
    double db;
    double dc;

    /* num1 num2 => product */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];
    wasint = FALSE;

    /* Try integer mul */

    if (a->type == integer_type && b->type == integer_type) {
        register int ia;
        register int ib;

        ia = a->value.integer;
        ib = b->value.integer;
        wasint = TRUE;

        /* Can do int mul if answer will fit in 31 bits */

        if (isnbit(ia, 16) && isnbit(ib, 15)) {
            set_integer_object(a, ia * ib);
            adj_ostack(-1);
            JUMP_OLD;
        }
    }

    object_to_double(a, da)
    object_to_double(b, db)

    dc = da * db;

    /* Try to leave as int if both args were int */

    if (wasint) {
        register int ic;
        double dd;

        ic = dc;
        dd = ic;

        if (dd == dc) {
            set_integer_object(a, ic);
            adj_ostack(-1);
            JUMP_OLD;
        }
    }

    set_real_object(a, dc);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
sub_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    double da;
    double db;

    /* num1 num2 => difference */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    /* Try integer sub */

    if (a->type == integer_type && b->type == integer_type) {
        register int ia;
        register int ib;
        register int ic;

        ia = a->value.integer;
        ib = b->value.integer;
        ic = ia - ib;

        /* Check for overflow */

        if (ia > 0) {
            if (ib < 0 && ic < 0)
                goto do_double; /* overflow */
        } else if (ia < 0) {
            if (ib > 0 && ic >= 0)
                goto do_double; /* overflow */
        }

        set_integer_object(a, ic);
        adj_ostack(-1);
        JUMP_OLD;
    }

do_double:

    object_to_double(a, da)
    object_to_double(b, db)

    set_real_object(a, da - db);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
abs_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    /* num1 => num2 */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    switch (a->type) {
    case integer_type:
	if (a->value.integer < 0) {
	    if (a->value.integer == 0x80000000) {	/* Singularity */
		coerce_to_real(a);
	        a->value.real = -(a->value.real);
	    }
	    else {
	        a->value.integer = -(a->value.integer);
	    }
	}
	break;
    case real_type:
	if (a->value.real < 0)
	    a->value.real = -(a->value.real);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
neg_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    /* num1 => num2 */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    switch (a->type) {
    case integer_type:
	a->value.integer = -(a->value.integer);
	break;
    case real_type:
	a->value.real = -(a->value.real);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
ceiling_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    /* num1 => num2 */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    switch (a->type) {
    case integer_type:    /* nop */
	break;
    case real_type:
	a->value.real = ceil(a->value.real);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
floor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    /* num1 => num2 */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    switch (a->type) {
    case integer_type:    /* nop */
	break;
    case real_type:
	a->value.real = floor(a->value.real);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
round_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    /* num1 => num2 */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    switch (a->type) {
    case integer_type:    /* nop */
	break;
    case real_type:
	a->value.real = rint(a->value.real);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
truncate_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;

    /* num1 => num2 */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    switch (a->type) {
    case integer_type:    /* nop */
	break;
    case real_type:
	a->value.real = aint(a->value.real);
	break;
    default:
	declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
sqrt_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* num => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da);

    if (da < 0.0) {
        declare_error(rangecheck);
    }

    db = sqrt(da);

    set_real_object(a, db);

    JUMP_OLD;
}


static int
atan_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    double da;
    double db;
    double dc;

    /* num den => angle */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    object_to_double(a, da)
    object_to_double(b, db)

    if (da == 0.0 && db == 0.0) {
        declare_error(undefinedresult);
    }

    dc = atan2(da, db) * RAD_TO_DEG;

    /* Convert to range 0 to 360 */

    if (dc < 0.0)
        dc += 360.0;

    set_real_object(a, dc);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
cos_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* angle => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da)

    db = cos(da * DEG_TO_RAD);

    set_real_object(a, db);

    JUMP_OLD;
}


static int
sin_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* angle => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da)

    db = sin(da * DEG_TO_RAD);

    set_real_object(a, db);

    JUMP_OLD;
}


static int
exp_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register struct object *b;
    double da;
    double db;
    double dc;

    /* base exponent => real */

    check_ostackunderflow(2);

    a = &ee->ostack_ptr[-2];
    b = &ee->ostack_ptr[-1];

    object_to_double(a, da)
    object_to_double(b, db)

    /* base == 0 => exp positive */
    /* base < 0 => exp non-fractional */

    if ((da == 0.0 && db <= 0.0) || (da < 0.0 && floor(db) != db)) {
	declare_error(undefinedresult);
    }

    dc = pow(da, db);

    set_real_object(a, dc);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
ln_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* num => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da);

    if (da <= 0.0) {
        declare_error(rangecheck);
    }

    db = log(da);

    set_real_object(a, db);

    JUMP_OLD;
}


static int
log_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* num => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da);

    if (da <= 0.0) {
        declare_error(rangecheck);
    }

    db = log10(da);

    set_real_object(a, db);

    JUMP_OLD;
}


static int
arccos_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* num => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da);

    if (da < -1.0 || da > 1.0) {
	declare_error(undefinedresult);
    }

    db = acos(da) * RAD_TO_DEG;

    set_real_object(a, db);

    JUMP_OLD;
}


static int
arcsin_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* num => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da);

    if (da < -1.0 || da > 1.0) {
	declare_error(undefinedresult);
    }

    db = asin(da) * RAD_TO_DEG;

    set_real_object(a, db);

    JUMP_OLD;
}


static int
arctan_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    double da;
    double db;

    /* num => real */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    object_to_double(a, da);

    db = atan(da) * RAD_TO_DEG;

    set_real_object(a, db);

    JUMP_OLD;
}


static int
max_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    register int ret;

    /* a b => c */

    check_ostackunderflow(2);

    stack_ptr = ee->ostack_ptr;

    if ((ret = PerformCompare(stack_ptr - 2, stack_ptr - 1)) < 0) {
	declare_error(typecheck);
    }

    if ((ret & 1) == 0) {
	object_decref(stack_ptr - 2);
	stack_ptr[-2] = stack_ptr[-1];
    } else {
	object_decref(stack_ptr - 1);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
min_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    register int ret;

    /* a b => c */

    check_ostackunderflow(2);

    stack_ptr = ee->ostack_ptr;

    if ((ret = PerformCompare(stack_ptr - 2, stack_ptr - 1)) < 0) {
	declare_error(typecheck);
    }

    if ((ret & 1) != 0) {
	object_decref(stack_ptr - 2);
	stack_ptr[-2] = stack_ptr[-1];
    } else {
	object_decref(stack_ptr - 1);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
rand_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register int x;

    /* - => int */

    check_ostackoverflow(1);

    a = ee->ostack_ptr;
    x = nrand48(ee->random_seed);

    set_integer_object(a, x);

    adj_ostack(1);
    JUMP_OLD;
}


static int
srand_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register unsigned int x;

    /* int => - */

    check_ostackunderflow(1);

    a = &ee->ostack_ptr[-1];

    if (a->type != integer_type) {
	declare_error(typecheck);
    }

    x = a->value.integer;

    ee->random_seed[0] = x >> 16;
    ee->random_seed[1] = x;
    ee->random_seed[2] = a->entity;

    adj_ostack(-1);
    JUMP_OLD;
}


static int
rrand_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *a;
    register unsigned int x;

    /* - => int */

    check_ostackoverflow(1);

    a = ee->ostack_ptr;

    x = (ee->random_seed[0] << 16) | ee->random_seed[1];

    set_integer_object(a, x);
    a->entity = ee->random_seed[2];

    adj_ostack(1);
    JUMP_OLD;
}


void
initialize_ps_math()
{
    define_operator("add", add_prim);
    define_operator("div", div_prim);
    define_operator("idiv", idiv_prim);
    define_operator("mod", mod_prim);
    define_operator("mul", mul_prim);
    define_operator("sub", sub_prim);
    define_operator("abs", abs_prim);
    define_operator("neg", neg_prim);
    define_operator("ceiling", ceiling_prim);
    define_operator("floor", floor_prim);
    define_operator("round", round_prim);
    define_operator("truncate", truncate_prim);
    define_operator("sqrt", sqrt_prim);
    define_operator("atan", atan_prim);
    define_operator("cos", cos_prim);
    define_operator("sin", sin_prim);
    define_operator("exp", exp_prim);
    define_operator("ln", ln_prim);
    define_operator("log", log_prim);
    define_operator("rand", rand_prim);
    define_operator("srand", srand_prim);
    define_operator("rrand", rrand_prim);
}


dno_ps_math(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("arccos", arccos_prim, NeWSPackage);
    define_package_operator("arcsin", arcsin_prim, NeWSPackage);
    define_package_operator("arctan", arctan_prim, NeWSPackage);
    define_package_operator("max", max_prim, NeWSPackage);
    define_package_operator("min", min_prim, NeWSPackage);
}
