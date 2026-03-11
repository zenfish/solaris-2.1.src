#ident "@(#)ps_stack.c	24.16 92/01/27 LIBNEWS SMI"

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


static int
pop_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackunderflow(1);
    object_decref(ee->ostack_ptr-1);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
exch_prim(ee)
    register struct execution_environment *ee;
{
    struct object temp;
    check_ostackunderflow(2);
    temp = ee->ostack_ptr[-1];
    ee->ostack_ptr[-1] = ee->ostack_ptr[-2];
    ee->ostack_ptr[-2] = temp;
    JUMP_OLD;
}


static int
dup_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackunderflow(1);
    check_ostackoverflow(1);
    ee->ostack_ptr[0] = ee->ostack_ptr[-1];
    object_incref(ee->ostack_ptr);
    adj_ostack(1);
    JUMP_OLD;
}


static int
index_prim(ee)
    register struct execution_environment *ee;
{
    register int n;
    register struct object *src;

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type != integer_type) {
        declare_error(typecheck);
    }

    n = ee->ostack_ptr[-1].value.integer;
    src = ee->ostack_ptr - 2 - n;

    if (n < 0 || src < ee->ostack_base) {
        declare_error(rangecheck);
    }

    ee->ostack_ptr[-1] = *src;
    object_incref(ee->ostack_ptr-1);
    JUMP_OLD;
}


static int
roll_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *j_ob;
    register struct object *n_ob;
    register int j;
    register int n;
    register int i;
    register struct object *tmp;
    register struct object *osp;

    /* n j => - */

    check_ostackunderflow(2);

    j_ob = &ee->ostack_ptr[-1];
    n_ob = &ee->ostack_ptr[-2];

    if (j_ob->type != integer_type && n_ob->type != integer_type) {
        declare_error(typecheck);
    }

    j = j_ob->value.integer;
    n = n_ob->value.integer;

    if (n < 0 || n_ob < ee->ostack_base+n) {
        declare_error(rangecheck);
    }

    if (n <= 1) {
        adj_ostack(-2);
        JUMP_OLD;
    }

    while (j >= n) {
        j -= n;
    }

    while (j < 0) {
        j += n;
    }

    if (j == 0) {
        adj_ostack(-2);
        JUMP_OLD;
    }

    i = n - j;

    /*
     * The upper part of ostack is partitioned into two
     * segments, one at 0 for i, the other at i for j.
     * All we have to do is exchange them.
     */

    tmp = (struct object *) ALLOCATE_LOCAL(j * sizeof(struct object));
    if (tmp == NULL) {
        /* REMIND: Could just do it the stupid way, one object at a time */
        declare_error(VMerror);
    }

    adj_ostack(-2);
    osp = ee->ostack_ptr - n;
    xnewscopy((char *) tmp, (char *) (osp+i), j * sizeof(struct object));
    xnewscopy((char *) (osp + j), (char *) osp, i * sizeof(struct object));
    xnewscopy((char *) osp, (char *) tmp, j * sizeof(struct object));

    DEALLOCATE_LOCAL(tmp);

    JUMP_OLD;
}


static int
clear_prim(ee)
    register struct execution_environment *ee;
{
    cleanoff_ostack(ee);
    JUMP_OLD;
}


static int
count_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    set_integer_object(ee->ostack_ptr, (ee->ostack_ptr-ee->ostack_base));
    adj_ostack(1);
    JUMP_OLD;
}


static int
mark_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    clear_object(ee->ostack_ptr);
    ee->ostack_ptr->type = marker_type;
    adj_ostack(1);
    JUMP_OLD;
}


static int
cleartomark_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *b;
    register struct object *p;
    register int n;

    b = ee->ostack_base;

    p = ee->ostack_ptr-1;
    n = 0;
    while (p >= b) {
        if (p->type == marker_type) {
            p = ee->ostack_ptr-1;

            while (--n >= 0) {
                object_decref(p);
                p--;
            }

            ee->ostack_ptr = p;

            JUMP_OLD;
        }

        p--;
        n++;
    }

    declare_error(unmatchedmark);
}


static int
counttomark_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *b;
    register struct object *p;
    register int n;

    b = ee->ostack_base;

    p = ee->ostack_ptr-1;
    n = 0;
    while (p >= b) {
        if (p->type == marker_type) {
            check_ostackoverflow(1);
            set_integer_object(ee->ostack_ptr, n);
            adj_ostack(1);
            JUMP_OLD;
        }

        p--;
        n++;
    }

    declare_error(unmatchedmark);
}


initialize_ps_stack()
{
    define_operator("pop", pop_prim); 
    define_operator("exch", exch_prim); 
    define_operator("dup", dup_prim); 
    /* copy_prim is in ps_poly.c */
    define_operator("index", index_prim); 
    define_operator("roll", roll_prim); 
    define_operator("clear", clear_prim); 
    define_operator("count", count_prim); 
    define_operator("mark", mark_prim); 
    define_operator("cleartomark", cleartomark_prim); 
    define_operator("counttomark", counttomark_prim); 
    define_operator("[", mark_prim); 
}
