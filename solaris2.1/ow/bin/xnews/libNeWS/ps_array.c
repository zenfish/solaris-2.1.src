#ident "@(#)ps_array.c	24.27 92/01/27 LIBNEWS SMI"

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
array_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *lenobj; 
    register unsigned desired_len;
    struct object newobj;

    lenobj = ee->ostack_ptr - 1;

    if (lenobj->type != integer_type) {
	declare_error(typecheck);
    }

    desired_len = lenobj->value.integer;
    if (desired_len > 65535) {
	declare_error(rangecheck);
    }

    if (new_composite(current_pool, &newobj,
		array_type, desired_len, (char *)NULL) == 0) {
	declare_error(VMerror);
    }

    ee->ostack_ptr[-1] = newobj;

    JUMP_OLD;
}


static int
createarray_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ostack; 
    struct object newobj;

    ostack = ee->ostack_ptr - 1;
    while (ostack >= ee->ostack_base && ostack->type != marker_type)
	--ostack;

    if (ostack < ee->ostack_base) {
        declare_error(unmatchedmark);
    }

    if (new_composite(current_pool, &newobj, array_type,
            ee->ostack_ptr - (ostack+1), (char *)(ostack+1)) == 0) {
	declare_error(VMerror);
    }

    ee->ostack_ptr = ostack;
    ee->ostack_ptr[0] = newobj;
    adj_ostack(1);

    JUMP_OLD;
}


static int
aload_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *array_corp;
    register struct object *obptr;
    register int len;
    struct object *old;
    struct object array_ob;
    int oldpacked_size;

    check_ostackunderflow(1);

    array_ob = ee->ostack_ptr[-1];	/* Save copy of array object */
    if (!is_array_type(array_ob.type) && !is_packedarray_type(array_ob.type)) {
	declare_error(typecheck);
    }

    if (!is_readable(&array_ob)) {
	declare_error(invalidaccess);
    }

    len = array_ob.value.subarray.length;
    check_ostackoverflow(len);

    array_corp = corpus_of(array_ob);

    oldpacked_size = 0;
    /* REMIND: still need ispacked_array_corpus? */
    if (ispacked_array_corpus(array_corp)) {
	oldpacked_size = array_corp->corpus.array.packed_size;
	old = unpack(array_corp, TRUE);
    }

    obptr = array_corp->corpus.array.objects + array_ob.value.subarray.start;

    adj_ostack(-1);

    while (--len >= 0) {
	object_incref(obptr);
	*ee->ostack_ptr++ = *obptr++;
    }

    *ee->ostack_ptr = array_ob;	/* Put array on stack at new position */
    adj_ostack(1);

    if (oldpacked_size) {
	/* Restore packed array */
	pfree(array_corp->corpus.array.objects);
	set_packed_array_size(array_corp, oldpacked_size);
	array_corp->corpus.array.objects = old;
    }

    JUMP_OLD;
}


static
int astore_prim(ee)
    register struct execution_environment *ee;
{

    register struct object *array_obp;
    register struct corpus *array_corp;
    register struct object *store_p;
    register astore_cnt;
    register array_len;
    int array_index = 0;
    IntBackPtr *has_backptr;
    struct object *array_start;
    struct object array_ob;

    check_ostackunderflow(1);

    array_obp = ee->ostack_ptr - 1;

    if (!is_array_type(array_obp->type)) {
        declare_error(typecheck);
    }

    if (!is_writeable(array_obp)) {
        declare_error(invalidaccess);
    }

    array_len = array_obp->value.subarray.length;

    check_ostackunderflow(array_len+1);

    array_ob = *array_obp;	/* Copy for later restoration */
    array_corp = corpus_of(*array_obp);

    adj_ostack(-(array_len+1));	/* Point at first element to be copied */

    store_p = array_start =
	array_corp->corpus.array.objects+array_ob.value.subarray.start;

    has_backptr = array_corp->corpus.array.interest_backptr;
    if (has_backptr) {
	/* BUG FIXED: deleteInterestObj called with null object */
	for (astore_cnt = array_len; --astore_cnt >= 0; ++store_p) {
	    if (ee->savelog) {
		struct object index;

		set_integer_object(&index, array_index);
		array_index++;
		add_saveset(current_process, &index, store_p, array_obp);
	    }
	    deleteInterestObj(has_backptr, store_p);
	    object_decref(store_p);
	}
     } else {
	for (astore_cnt = array_len; --astore_cnt >= 0; ++store_p) {
	    if (ee->savelog) {
		struct object index;

		set_integer_object(&index, array_index);
		array_index++;
		add_saveset(current_process, &index, store_p, array_obp);
	    }
	    object_decref(store_p);
	}
    }

    xnewscopy((char *)array_start,
	   (char *)ee->ostack_ptr, array_len*sizeof(struct object));

    if (has_backptr) {
        store_p = array_start;
	for (astore_cnt = array_len; --astore_cnt >= 0; ++store_p)
	    addInterestObj(has_backptr, store_p);
        refreshWinTree();
    }

    ee->ostack_ptr[0] = array_ob;	/* Restore array at top of stack */
    adj_ostack(1);

    JUMP_OLD;
}


static int
setpacking_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *packingmood;

    /* bool => - */

    check_ostackunderflow(1);

    packingmood = ee->ostack_ptr-1;

    if (packingmood->type != boolean_type) {
        declare_error(typecheck);
    }

    ee->packedarrays = packingmood->value.boolean;

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentpacking_prim(ee)
    register struct execution_environment *ee;
{
    /* - => bool */

    check_ostackoverflow(1);

    set_boolean_object(ee->ostack_ptr, ee->packedarrays);

    adj_ostack(1);

    JUMP_OLD;
}


initialize_ps_array()
{
    define_operator("array", array_prim);		
    /* '[' is in ps_stack.c */
    define_operator("]", createarray_prim);		
    /* length is in ps_poly.c */
    /* get is in ps_poly.c */
    /* put is in ps_poly.c */
    /* getinterval is in ps_poly.c */
    /* putinterval is in ps_poly.c */
    define_operator("aload", aload_prim);		
    define_operator("astore", astore_prim);		
    /* copy is in ps_poly.c */
    /* forall is in ps_control.c */
    define_operator("currentpacking", currentpacking_prim);
    define_operator("setpacking", setpacking_prim);
}
