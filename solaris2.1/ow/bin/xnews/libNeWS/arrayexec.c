#ident "@(#)arrayexec.c	24.21 91/07/06 LIBNEWS SMI"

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
#include <NeWS/debug.h>
#include "objectexec.h"

extern int array_exec_cont( /* ee */ );
extern int array_exec_unbind_cont( /* ee */ );
extern int array_exec_unbind_debug_cont( /* ee */ );

extern int is_array_exec_cont(/* p */);


#define CHOOSE_ARRAY_EXEC_CONT(proc,ee,array,debug)		\
{								\
    register int do_unbind;					\
    register int do_debug;					\
								\
    do_unbind = ee->bindoverride;				\
								\
    do_debug = debug && has_proc_bkpt(ee, array);		\
								\
    if (do_unbind == FALSE && do_debug == FALSE) {		\
        proc = array_exec_cont;					\
    } else if (do_unbind && do_debug == FALSE) {		\
        proc = array_exec_unbind_cont;				\
    } else /* (do_unbind || do_debug) */ {			\
        proc = array_exec_unbind_debug_cont;			\
    }								\
}


int
array_exec(ee) /* array */
    register struct execution_environment *ee;
{
    register struct object *array;
    register struct corpus *c;
    register struct object *next;
    register struct object *end;

    CHECK_FOR_TIMEOUT;

    array = &estack_ob1;

    if (is_executable(array) == FALSE) {
        declare_error(invalidaccess);
    }

    /* Doing the estackoverflow check here for array_*_cont operators */

    check_estackoverflow(2);
    array = &estack_ob1;

    c = corpus_of(*array);

    next = c->corpus.array.objects +
                array->value.subarray.start;
    end = next + array->value.subarray.length;

    CHOOSE_ARRAY_EXEC_CONT(estack_p, ee, array, FALSE);

    estack_cnt = 3;

    /* estack_ob1 = array; */

    clear_object(&estack_ob2);
    estack_ob2.type = obptr_type;
    estack_ob2.value.obptr = (void *) next;

    clear_object(&estack_ob3);
    estack_ob3.type = obptr_type;
    estack_ob3.value.obptr = (void *) end;

    JUMP_NEW;
}


int
array_debug_exec(ee) /* array */
    register struct execution_environment *ee;
{
    register struct object *array;
    register struct corpus *c;
    register struct object *next;
    register struct object *end;

    array = &estack_ob1;

    CHECK_FOR_TIMEOUT;

    if (is_executable(array) == FALSE) {
        declare_error(invalidaccess);
    }

    /* Doing the estackoverflow check here for array_*_cont operators */

    check_estackoverflow(2);
    array = &estack_ob1;

    c = corpus_of(*array);

    next = c->corpus.array.objects +
                array->value.subarray.start;
    end = next + array->value.subarray.length;

    CHOOSE_ARRAY_EXEC_CONT(estack_p, ee, array, TRUE);

    estack_cnt = 3;

    /* estack_ob1 = array; */

    clear_object(&estack_ob2);
    estack_ob2.type = obptr_type;
    estack_ob2.value.obptr = (void *) next;

    clear_object(&estack_ob3);
    estack_ob3.type = obptr_type;
    estack_ob3.value.obptr = (void *) end;

    JUMP_NEW;
}


int
array_exec_cont(ee) /* array, next, end */
    register struct execution_environment *ee;
{
    register struct object *next;
    register struct object *end;

    assert(estack_cnt == 3);
    assert(is_array_type(estack_ob1.type));
    assert(estack_ob2.type == obptr_type);
    assert(estack_ob3.type == obptr_type);

    next = (struct object *) estack_ob2.value.obptr;
    end = (struct object *) estack_ob3.value.obptr;

    if (next < end) {
        /* check_estackoverflow(2);  (moved to array_exec) */

        /* estack_p = array_exec_cont; */
        /* estack_cnt = 3; */
        /* estack_ob1 = array; */
        /* estack_ob2.type = obptr_type; */
        estack_ob2.value.obptr = (char *) (next + 1);
        /* estack_ob3.type = obptr_type; */
        /* estack_ob3.value.obptr = end; */

        INPUTSTREAM_EXEC(next, FALSE, TRUE, TRUE, TRUE);
    } else {
        object_decref(&estack_ob1);
        JUMP_OLD;
    }
}


int
array_exec_unbind_cont(ee) /* array, next, end */
    register struct execution_environment *ee;
{
    register struct object *next;
    register struct object *end;

    assert(estack_cnt == 3);
    assert(is_array_type(estack_ob1.type));
    assert(estack_ob2.type == obptr_type);
    assert(estack_ob3.type == obptr_type);

    next = (struct object *) estack_ob2.value.obptr;
    end = (struct object *) estack_ob3.value.obptr;

    if (next < end) {
        /* check_estackoverflow(2);  (moved to array_exec) */

        /* estack_p = array_exec_unbind_cont; */
        /* estack_cnt = 3; */
        /* estack_ob1 = array; */
        /* estack_ob2.type = obptr_type; */
        estack_ob2.value.obptr = (char *) (next + 1);
        /* estack_ob3.type = obptr_type; */
        /* estack_ob3.value.obptr = end; */

        INPUTSTREAM_EXEC(next, FALSE, TRUE, FALSE, TRUE);
    } else {
        object_decref(&estack_ob1);
        JUMP_OLD;
    }
}


int
array_exec_unbind_debug_cont(ee) /* array, index, state */
    register struct execution_environment *ee;
{
    register struct corpus *c;
    register int index;
    register int end;
    register int bkpt;
    struct object bkptobj;

    /*
     * A normal or unbind array execution continuation may be promoted
     * into a debugging one at any moment, so we have code here to change from
     * a normal or unbind continuation to a debugging continuation. It never
     * goes the other way.
     */

    assert(estack_cnt == 3);
    assert(is_array_type(estack_ob1.type));
    assert(estack_ob2.type == obptr_type || estack_ob2.type == integer_type);
    assert(estack_ob3.type == obptr_type || estack_ob3.type == integer_type);

    if (estack_ob2.type == obptr_type) {
        index = get_array_index_from_estack(ee->estack_ptr);
        set_integer_object(&estack_ob2, index);
        set_integer_object(&estack_ob3, 0); /* state of breakpoints */
    }

    c = corpus_of(estack_ob1);
    index = estack_ob2.value.integer;
    end = estack_ob1.value.subarray.length;

    if (index < end) {
        register struct object *this;

        this = c->corpus.array.objects
            + estack_ob1.value.subarray.start
                + index;

        bkpt = match_proc_bkpt(ee, &estack_ob1, index, &bkptobj);

        if (bkpt) {
            check_estackoverflow(4);
        } else {
	    /* check_estackoverflow(2);  (moved to array_exec) */
        }

        estack_ob2.value.integer = (index + 1);
	estack_ob3.value.integer = 1;

        adj_estack(1);
        estack_p = inputstream_exec;
        estack_cnt = 1;
        estack_ob1 = *this;
        object_incref(this);

        if (bkpt) {
            adj_estack(1);
            estack_p = debug_cont;
	    set_boolean_object(&estack_ob1, ee->bindoverride);
            estack_cnt = 1;
	    ee->bindoverride = FALSE;

            adj_estack(1);
            estack_p = object_exec;
            estack_cnt = 1;
            estack_ob1 = bkptobj;
            object_incref(&bkptobj);

            disable_breakpoints(ee);
        }

        JUMP_NEW;
    }

    if (estack_ob3.value.integer == 0) {
	/* no initial breakpoint checked */

        bkpt = match_proc_bkpt(ee, &estack_ob1, 0, &bkptobj);

        if (bkpt) {
            check_estackoverflow(3);
        }

        estack_ob3.value.integer = 1;

        if (bkpt) {
            adj_estack(1);
            estack_p = debug_cont;
	    set_boolean_object(&estack_ob1, ee->bindoverride);
            estack_cnt = 1;
	    ee->bindoverride = FALSE;

            adj_estack(1);
            estack_p = object_exec;
            estack_cnt = 1;
            estack_ob1 = bkptobj;
            object_incref(&bkptobj);

            disable_breakpoints(ee);

            JUMP_NEW;
        }
    }

    if (estack_ob3.value.integer == 1) {
        /* no final breakpoint checked */

        bkpt = match_proc_bkpt(ee, &estack_ob1, -1, &bkptobj);

        if (bkpt) {
            check_estackoverflow(3);
        }

        estack_ob3.value.integer = 2;

        if (bkpt) {
            adj_estack(1);
            estack_p = debug_cont;
	    set_boolean_object(&estack_ob1, ee->bindoverride);
            estack_cnt = 1;
	    ee->bindoverride = FALSE;

            adj_estack(1);
            estack_p = object_exec;
            estack_cnt = 1;
            estack_ob1 = bkptobj;
            object_incref(&bkptobj);

            disable_breakpoints(ee);

            JUMP_NEW;
        }
    }

    object_decref(&estack_ob1);
    JUMP_OLD;
}


int
is_array_exec_cont(p)
    register psproc p;
{
    return p == array_exec_cont
        || p == array_exec_unbind_cont
        || p == array_exec_unbind_debug_cont
    ;
}


int
get_array_index_from_estack(src)
    register struct estack_ent *src;
{
    register struct corpus *c;
    register int index;

    c = corpus_of(src->ob1);

    assert(is_array_exec_cont(src->p));
    assert(src->cnt >= 2);
    assert(is_array_type(src->ob1.type));
    assert(src->ob2.type == obptr_type || src->ob2.type == integer_type);

    if (src->ob2.type == obptr_type) {
        register struct object *first;

        first = c->corpus.array.objects + src->ob1.value.subarray.start;

        index = ((struct object *) src->ob2.value.obptr) - first;
    } else {
        index = src->ob2.value.integer;
    }

    return index;
}


void
array_exec_decode(src, dst)
    register struct estack_ent *src;
    register struct object *dst;
{
    register struct corpus *c;
    register int index;

    c = corpus_of(src->ob1);

    assert(is_array_exec_cont(src->p));
    assert(src->cnt >= 2);
    assert(is_array_type(src->ob1.type));
    assert(src->ob2.type == obptr_type || src->ob2.type == integer_type);

    dst[1] = src->ob1;
    object_incref(dst+1);

    if (src->ob2.type == obptr_type) {
        register struct object *first;

        first = c->corpus.array.objects + src->ob1.value.subarray.start;

        index = ((struct object *) src->ob2.value.obptr) - first;
    } else {
        index = src->ob2.value.integer;
    }

    set_integer_object(dst+2, index);
}

void
initialize_arrayexec()
{
    define_debug_operator(".array_exec",                   array_exec);
    define_debug_operator(".array_debug_exec",             array_debug_exec);

    define_debug_operator(".array_exec_cont",              array_exec_cont);
    define_debug_operator(".array_exec_unbind_cont",       array_exec_unbind_cont);
    define_debug_operator(".array_exec_unbind_debug_cont", array_exec_unbind_debug_cont);
}
