#ident "@(#)packedexec.c	24.32 92/01/27 LIBNEWS SMI"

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
#include <nucleus/compile.h>
#include "ps_math.h"

extern int packedarray_exec_cont( /* ee */ );
extern int packedarray_exec_unbind_cont( /* ee */ );
extern int packedarray_exec_unbind_debug_cont( /* ee */ );

extern int is_packedarray_exec_cont(/* p */);


#define CHOOSE_PACKEDARRAY_EXEC_CONT(proc,ee,array,debug)	\
{								\
    register int do_unbind;					\
    register int do_debug;					\
								\
    do_unbind = ee->bindoverride || 				\
        (ee->override_dict.type != null_type);			\
								\
    do_debug = debug && has_proc_bkpt(ee, array);		\
								\
    if (do_unbind == FALSE && do_debug == FALSE) {		\
	proc = packedarray_exec_cont;				\
    } else if (do_unbind && do_debug == FALSE) {		\
	proc = packedarray_exec_unbind_cont;			\
    } else /* (do_unbind || do_debug) */ {			\
	proc = packedarray_exec_unbind_debug_cont;		\
    }								\
}


#define pa_object_to_double(p, d) {		\
    switch ((p)->type) {			\
    case integer_type:				\
        (d) = (p)->value.integer;		\
        break;					\
    case real_type:				\
        (d) = (p)->value.real;			\
        break;					\
    default:					\
        goto operator_error;			\
    }						\
}


int
packedarray_exec(ee) /* packedarray */
    register struct execution_environment *ee;
{
    register struct object *array;
    register struct corpus *c;
    register unsigned char *next;

    array = &estack_ob1;

    CHECK_FOR_TIMEOUT;

    if (is_executable(array) == FALSE) {
	declare_error(invalidaccess);
    }

    /* Doing the estackoverflow check here for packedarray_*_cont operators */

    check_estackoverflow(2);
    array = &estack_ob1;

    c = corpus_of(*array);

    assert(ispacked_array_corpus(c));
    assert(array->value.subarray.start == 0);

    next = (unsigned char *) c->corpus.array.objects;

    CHOOSE_PACKEDARRAY_EXEC_CONT(estack_p, ee, array, FALSE);

    estack_cnt = 2;

    /* estack_ob1 = packedarray; */

    clear_object(&estack_ob2);
    estack_ob2.type = obptr_type;
    estack_ob2.value.obptr = (void *) next;

    JUMP_NEW;
}


int
packedarray_debug_exec(ee) /* packedarray */
    register struct execution_environment *ee;
{
    register struct object *array;
    register struct corpus *c;
    register unsigned char *next;

    array = &estack_ob1;

    CHECK_FOR_TIMEOUT;

    if (is_executable(array) == FALSE) {
	declare_error(invalidaccess);
    }

    /* Doing the estackoverflow check here for packedarray_*_cont operators */

    check_estackoverflow(2);
    array = &estack_ob1;

    c = corpus_of(*array);

    assert(ispacked_array_corpus(c));
    assert(array->value.subarray.start == 0);

    next = (unsigned char *) c->corpus.array.objects;

    CHOOSE_PACKEDARRAY_EXEC_CONT(estack_p, ee, array, TRUE);

    estack_cnt = 2;

    /* estack_ob1 = packedarray; */

    clear_object(&estack_ob2);
    estack_ob2.type = obptr_type;
    estack_ob2.value.obptr = (void *) next;

    JUMP_NEW;
}


/*
 * What follows is the big wad of stuff that are the packedarray executors.
 * All the packed operators have inline code, and when that code changes
 * elsewhere it must be updated here. Also, this code is very touchy about
 * its environment. Some process state items are cached locally (optop). There
 * are macros to help abstract some of this, they assume a whole awful lot
 * about what is going on. Basically, be very careful what you do here.
 */


#define ostackoverflow(count)   (optop + (count) > ee->ostack_limit)
#define ostackunderflow(count)	(optop - (count) < ee->ostack_base)
#define estackoverflow(count)	(ee->estack_ptr+(count) > ee->estack_limit)

/*
 * The instruction pointer should always be pointing
 * at the optimized token when retryerror is invoked.
 */

#define retryerror {						\
	++ip;							\
	goto next_packed_array_item;				\
}

/*
 * The instruction pointer should always be pointing at the
 * next optimized token to execute when packedarray_save_execstate
 * is invoked.
 */

#define packedarray_save_execstate {				\
	ee->ostack_ptr = optop;					\
	estack_ob2.value.obptr = ip;				\
}

/*
 * The instruction pointer should always be pointing at the
 * optimized token when packedarray_check_ostackoverflow
 * is invoked.
 */

#define packedarray_check_ostackoverflow(count)			\
    if (ostackoverflow(count)) {				\
	packedarray_save_execstate;				\
	if (handle_ostackoverflow(ee, count)) {			\
	    JUMP_NEW;						\
	}							\
	optop = ee->ostack_ptr;					\
    }

/*
 * The instruction pointer should always be pointing at the
 * optimized token when packedarray_check_estackoverflow is
 * invoked.
 */

#define packedarray_check_estackoverflow(count) 		\
    if (estackoverflow(count)) { 				\
	packedarray_save_execstate;				\
	if (handle_estackoverflow(ee, count)) { 		\
	    JUMP_NEW; 						\
	}							\
    }


int
packedarray_exec_cont(ee) /* array, next */
    register struct execution_environment *ee;
{
    register struct object *optop;
    register unsigned char *ip;
    register unsigned char *p;
    register int i;
    register int j;
    register int n;
    unpacked_addr addr;
    struct object o;
    double da;
    double db;

    assert(estack_cnt == 2);
    assert(is_packedarray_type(estack_ob1.type));
    assert(estack_ob2.type == obptr_type);

    /* Cache these important state variables */

    optop = ee->ostack_ptr;
    ip = (unsigned char *) estack_ob2.value.obptr;

next_packed_array_item:

    switch (*ip) {

    case packed_terminator: /* token */
	ee->ostack_ptr = optop;
	object_decref(&estack_ob1);
	JUMP_OLD;

    case packed_executable_name: /* token + addr */
	/* packedarray_check_estackoverflow(2); (moved to packedarray_exec) */
	unpack_addr(&addr, &ip[1]);
	ip += (1 + sizeof_packed_addr);
	packedarray_save_execstate;
	assert(estackoverflow(2) == FALSE);
	adj_estack(1);
	estack_p = name_exec;
	estack_cnt = 1;
	set_executable_name_from_address(&estack_ob1, addr);
	JUMP_NEW;

   case packed_name: /* token + addr */
	packedarray_check_ostackoverflow(1);
	unpack_addr(&addr, &ip[1]);
	ip += (1 + sizeof_packed_addr);
	set_name_from_address(optop, addr);
	optop++;
	goto next_packed_array_item;

    case packed_neg_one:
    case packed_zero:
    case packed_one:
    case packed_two:
    case packed_three:
    case packed_four:
    case packed_five: /* token */
	packedarray_check_ostackoverflow(1);
	*optop++ = unpacked_objects[*ip];
	ip += 1;
	goto next_packed_array_item;

   case unpacked_object: /* token + object */
	unpack_object(&o, &ip[1]);

	/* Have to follow the same rules as inputstream_exec */

	if (o.executable) switch (o.type) {

	case operator_type:
	    /* packedarray_check_estackoverflow(2); (moved to packedarray_exec) */
	    ip += (1 + sizeof_packed_object);
	    packedarray_save_execstate;
	    assert(estackoverflow(2) == FALSE);
	    adj_estack(1);
	    estack_p = o.value.def->function;
	    estack_ob1 = o;
	    estack_cnt = 1;
	    JUMP_NEW;

	CaseStringType:
	CaseFileType:
	    /* packedarray_check_estackoverflow(2); (moved to packedarray_exec) */
	    ip += (1 + sizeof_packed_object);
	    packedarray_save_execstate;
	    assert(estackoverflow(2) == FALSE);
	    adj_estack(1);
	    estack_p = object_exec_type_table[o.type];
	    estack_cnt = 1;
	    estack_ob1 = o;
	    object_incref(&o);
	    JUMP_NEW;

	case null_type:
	    ip += (1 + sizeof_packed_object);
	    goto next_packed_array_item;

	default:
	    assert(o.type != name_type);
	    break;
	}

	packedarray_check_ostackoverflow(1);
	*optop++ = o;
	object_incref(&o);

	ip += (1 + sizeof_packed_object);
	goto next_packed_array_item;

    case optimized_n_n_roll: /* token + n + j + packed_roll */
	n = ptoi(ip[1]);
	j = ptoi(ip[2]);

	assert(n > 1);

	if (ostackunderflow(n)) {
	    retryerror;
	}

	while (j >= n)
	    j -= n;

	while (j < 0)
	    j += n;

	if (j > 0) {
	    register struct object *tmp;
	    register struct object *osp;
	    register struct object *from;
	    register struct object *to;
	    register int k;

	    i = n - j;

	    tmp = (struct object *) ALLOCATE_LOCAL(j * sizeof(struct object));
	    if (tmp == NULL) {
		retryerror;
	    }

	    osp = optop - n;

	    /* xnewscopy(tmp, osp+i, j * sizeof(struct object)); */
	    to = tmp;
	    from = osp+i;
	    k = j;
	    while (k--)
		*to++ = *from++;

	    /* xnewscopy(osp+j, osp, i * sizeof(struct object)); */
	    to = osp+j+i-1;
	    from = osp+i-1;
	    k = i;
	    while (k--)
		*to-- = *from--;

	    /* xnewscopy(osp, tmp, j * sizeof(struct object)); */
	    to = osp;
	    from = tmp;
	    k = j;
	    while (k--)
		*to++ = *from++;

	    DEALLOCATE_LOCAL(tmp);
	}

	ip += (1 + 1 + 1 + 1);
	goto next_packed_array_item;

    case optimized_dup_type_k_eq: /* token + packed_dup + packed_type
					+ packed_name + addr + packed_eq */
	if (ostackunderflow(1) || ostackoverflow(1)) {
	    retryerror;
	}
	unpack_addr(&addr, &ip[4]);
	if (type_table[optop[-1].type].entity == addr) {
	    set_boolean_object(optop, TRUE);
	} else {
	    set_boolean_object(optop, FALSE);
	}
	++optop;
	ip += (1 + 1 + 1 + 1 + sizeof_packed_addr + 1);
	goto next_packed_array_item;

    case optimized_k_eq: /* token + packed_name + addr + packed_eq */
	if (ostackunderflow(1)) {
	    retryerror;
	}
	if (optop[-1].type == name_type) {
	    unpack_addr(&addr, &ip[2]);
	    if (optop[-1].entity == addr) {
		set_boolean_object(&optop[-1], TRUE);
	    } else {
		set_boolean_object(&optop[-1], FALSE);
	    }
	} else {
	    object_decref(&optop[-1]);
	    set_boolean_object(&optop[-1], FALSE);
	}
	ip += (1 + 1 + sizeof_packed_addr + 1);
	goto next_packed_array_item;

    case optimized_if: /* token + unpacked_object + object + packed_if */
	if (ostackunderflow(1) || optop[-1].type != boolean_type) {
	    retryerror;
	}
	if (optop[-1].value.boolean) {
	    unpack_object(&o, &ip[2]);
	    --optop;
	    ip += (1 + 1 + sizeof_packed_object + 1);
	    packedarray_save_execstate;
	    assert(estackoverflow(2) == FALSE);
	    adj_estack(1);
	    estack_p = object_exec_type_table[o.type];
	    estack_cnt = 1;
	    estack_ob1 = o;
	    object_incref(&o);
	    JUMP_NEW;
	}
	--optop;
	ip += (1 + 1 + sizeof_packed_object + 1);
	goto next_packed_array_item;

    case optimized_ifelse: /* token + unpacked_object + object
				+ unpacked_object + object + packed_ifelse */
	if (ostackunderflow(1) || optop[-1].type != boolean_type) {
	    retryerror;
	}
	if (optop[-1].value.boolean) {
	    p = ip + 1 + 1;
	} else {
	    p = ip + 1 + 1 + sizeof_packed_object + 1;
	}
	unpack_object(&o, p);
	--optop;
	ip += (1 + 1 + sizeof_packed_object + 1 + sizeof_packed_object + 1);
	packedarray_save_execstate;
	assert(estackoverflow(2) == FALSE);
	adj_estack(1);
	estack_p = object_exec_type_table[o.type];
	estack_cnt = 1;
	estack_ob1 = o;
	object_incref(&o);
	JUMP_NEW;

    case optimized_n_index: /* token + i + packed_index */
	i = 1 + ptoi(ip[1]);
	if (ostackunderflow(i) || ostackoverflow(1)) {
	    retryerror;
	}
	*optop = optop[-i];
	object_incref(optop);
	++optop;
	ip += (1 + 1 + 1);
	goto next_packed_array_item;

    case optimized_pop2: /* token + packed_pop + packed_pop */
	if (ostackunderflow(2)) {
	    retryerror;
	}
	object_decref(&optop[-1]);
	object_decref(&optop[-2]);
	optop -= 2;
	ip += (1 + 1 + 1);
	goto next_packed_array_item;

    case inline_add:
	if (ostackunderflow(2))
	    goto operator_error;

	/* Try integer add */

	if (optop[-2].type == integer_type && optop[-1].type == integer_type) {
	    register int ia;
	    register int ib;
	    register int ic;

	    ia = optop[-2].value.integer;
	    ib = optop[-1].value.integer;
	    ic = ia + ib;

	    /* Check for overflow */

	    if (ia > 0) {
		if (ib > 0 && ic < 0)
		    goto inline_add_do_double; /* overflow */
	    } else if (ia < 0) {
		if (ib < 0 && ic >= 0)
		    goto inline_add_do_double; /* overflow */
	    }

	    set_integer_object(&optop[-2], ic);
	    --optop;
	    ++ip;
	    goto next_packed_array_item;
	}

inline_add_do_double:

	pa_object_to_double(&optop[-2], da);
	pa_object_to_double(&optop[-1], db);

	set_real_object(&optop[-2], da + db);

	--optop;
	++ip;
	goto next_packed_array_item;

    case inline_eq: /* token */
	if (ostackunderflow(2))
	    goto operator_error;
	i = (equal_object(&optop[-2], &optop[-1]) || 
		(PerformCompare(&optop[-2], &optop[-1]) == 2)) ? TRUE : FALSE;
	object_decref(&optop[-2]);
	object_decref(&optop[-1]);
	set_boolean_object(&optop[-2], i);
	--optop;
	++ip;
	goto next_packed_array_item;

    case inline_dup: /* token */
	if (ostackunderflow(1) || ostackoverflow(1))
	    goto operator_error;
	optop[0] = optop[-1];
	object_incref(optop);
	optop++;
	++ip;
	goto next_packed_array_item;

    case inline_exch: /* token */
	if (ostackunderflow(2))
	    goto operator_error;
	o = optop[-2];
	optop[-2] = optop[-1];
	optop[-1] = o;
	++ip;
	goto next_packed_array_item;

    case inline_pop: /* token */
	if (ostackunderflow(1))
	    goto operator_error;
	++ip;
	--optop;
	object_decref(optop);
	goto next_packed_array_item;

    case inline_rlineto: /* token */
	if (ostackunderflow(2) || cs_nocurrentpoint(ee->gontext))
	    goto operator_error;

	pa_object_to_double(&optop[-2], da);
	pa_object_to_double(&optop[-1], db);

	cs_rlineto(ee->gontext, da, db);

	optop -= 2;
	++ip;
	goto next_packed_array_item;

    case inline_lineto: /* token */
	if (ostackunderflow(2) || cs_nocurrentpoint(ee->gontext))
	    goto operator_error;

	pa_object_to_double(&optop[-2], da);
	pa_object_to_double(&optop[-1], db);

	cs_lineto(ee->gontext, da, db);

	optop -= 2;
	++ip;
	goto next_packed_array_item;

    default:  /* token */

operator_error:

	/* Packed operators (and failed inline operators) */

	/* packedarray_check_estackoverflow(2); (moved to packedarray_exec) */
	i = *ip;
	assert(unpacked_objects[i].type == operator_type);
	++ip;
	packedarray_save_execstate;
	assert(estackoverflow(2) == FALSE);
	adj_estack(1);
	estack_p = unpacked_objects[i].value.def->function;
	estack_ob1 = unpacked_objects[i];
	estack_cnt = 1;
	JUMP_NEW;
    }
}


int
packedarray_exec_unbind_cont(ee) /* array, next */
    register struct execution_environment *ee;
{
    register unsigned char *ip;
    struct object o;
    unpacked_addr addr;

    assert(estack_cnt == 2);
    assert(is_packedarray_type(estack_ob1.type));
    assert(estack_ob2.type == obptr_type);

    /* Find an object to execute */

    ip = (unsigned char *) estack_ob2.value.obptr;

try_again:

    switch (*ip) {

    case packed_terminator: /* token */
	object_decref(&estack_ob1);
	JUMP_OLD;

    case packed_executable_name: /* token + addr */
	unpack_addr(&addr, &ip[1]);
	set_executable_name_from_address(&o, addr);
	ip += (1 + sizeof_packed_addr);
	break;

   case packed_name: /* token + addr */
	unpack_addr(&addr, &ip[1]);
	set_name_from_address(&o, addr);
	ip += (1 + sizeof_packed_addr);
	break;

   case unpacked_object: /* token + object */
	unpack_object(&o, &ip[1]);
	ip += (1 + sizeof_packed_object);
	break;

    default:  /* token */
	if (unpacked_objects[*ip].type == maximum_type) {
	    ip += 1;
	    goto try_again;
	}

	o = unpacked_objects[*ip];
	ip += 1;
	break;
    }

    /* Got an object, execute it */

    estack_ob2.value.obptr = (void *) ip;

    INPUTSTREAM_EXEC(&o, FALSE, TRUE, FALSE, TRUE);
}


int
packedarray_exec_unbind_debug_cont(ee) /* array, next, index, state */
    register struct execution_environment *ee;
{
    register unsigned char *ip;
    register int index;
    struct object o;
    unpacked_addr addr;
    register int bkpt;
    struct object bkptobj;

    /*
     * A normal or unbind packed array execution continuation may be promoted
     * into a debugging one at any moment, so we have code here to change from
     * a normal or unbind continuation to a debugging continuation. It never
     * goes the other way.
     */

    /* Add our private stuff to the estack */

    if (estack_cnt == 2) {
	assert(is_packedarray_type(estack_ob1.type));
	assert(estack_ob2.type == obptr_type);
	index = get_packedarray_index_from_estack(ee->estack_ptr);
	estack_cnt = 4;
	set_integer_object(&estack_ob3, index);
	set_integer_object(&estack_ob4, 0); /* state of breakpoints */
    }

    assert(estack_cnt == 4);
    assert(is_packedarray_type(estack_ob1.type));
    assert(estack_ob2.type == obptr_type);
    assert(estack_ob3.type == integer_type);
    assert(estack_ob4.type == integer_type);

    /* Find an object to execute */

    ip = (unsigned char *) estack_ob2.value.obptr;
    index = estack_ob3.value.integer;

try_again:

    switch (*ip) {

    case packed_terminator: /* token */
	if (estack_ob4.value.integer == 0) {
	    /* no initial breakpoint checked */

	    bkpt = match_proc_bkpt(ee, &estack_ob1, 0, &bkptobj);

	    if (bkpt) {
		check_estackoverflow(3);
	    }

	    estack_ob4.value.integer = 1;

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

	if (estack_ob4.value.integer == 1) {
	    /* no final breakpoint checked */

	    bkpt = match_proc_bkpt(ee, &estack_ob1, -1, &bkptobj);

	    if (bkpt) {
		check_estackoverflow(3);
	    }

	    estack_ob4.value.integer = 2;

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

    case packed_executable_name: /* token + addr */
	unpack_addr(&addr, &ip[1]);
	set_executable_name_from_address(&o, addr);
	ip += (1 + sizeof_packed_addr);
	break;

   case packed_name: /* token + addr */
	unpack_addr(&addr, &ip[1]);
	set_name_from_address(&o, addr);
	ip += (1 + sizeof_packed_addr);
	break;

   case unpacked_object: /* token + object */
	unpack_object(&o, &ip[1]);
	ip += (1 + sizeof_packed_object);
	break;

    default:  /* token */
	if (unpacked_objects[*ip].type == maximum_type) {
	    ip += 1;
	    goto try_again;
	}

	o = unpacked_objects[*ip];
	ip += 1;
	break;
    }

    /* Got an object, look for a breakpoint */

    bkpt = match_proc_bkpt(ee, &estack_ob1, index, &bkptobj);

    if (bkpt) {
	check_estackoverflow(4);
    } else {
	/* check_estackoverflow(2);  (moved to packedarray_exec) */
    }

    /* save our state and execute the object and any breakpoint */

    estack_ob2.value.obptr = (void *) ip;
    estack_ob3.value.integer = index + 1;
    estack_ob4.value.integer = 1;

    adj_estack(1);
    estack_p = inputstream_exec;
    estack_cnt = 1;
    estack_ob1 = o;
    object_incref(&o);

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


int
is_packedarray_exec_cont(p)
    register psproc p;
{
    return p == packedarray_exec_cont
	|| p == packedarray_exec_unbind_cont
	|| p == packedarray_exec_unbind_debug_cont
    ;
}


int
get_packedarray_index_from_estack(src)
    register struct estack_ent *src;
{
    register struct corpus *c;
    register unsigned char *base;
    register unsigned char *ip;
    register int index;

    c = corpus_of(src->ob1);

    assert(is_packedarray_exec_cont(src->p));
    assert(src->cnt >= 2);
    assert(is_packedarray_type(src->ob1.type) && ispacked_array_corpus(c));
    assert(src->ob2.type == obptr_type);

    if (src->cnt > 2) {
	assert(src->ob3.type == integer_type);
	index = src->ob3.value.integer;
    } else {
	base = (unsigned char *) c->corpus.array.objects;
	ip = (unsigned char *) src->ob2.value.obptr;
	index = get_packedarray_index(ip, base);
    }

    return index;
}


packedarray_exec_decode(src, dst)
    register struct estack_ent *src;
    register struct object *dst;
{
    register struct corpus *c;
    register unsigned char *base;
    register unsigned char *ip;
    register int index;

    c = corpus_of(src->ob1);

    assert(is_packedarray_exec_cont(src->p));
    assert(src->cnt >= 2);
    assert(is_packedarray_type(src->ob1.type) && ispacked_array_corpus(c));
    assert(src->ob2.type == obptr_type);

    if (src->cnt > 2) {
	assert(src->ob3.type == integer_type);
	index = src->ob3.value.integer;
    } else {
	base = (unsigned char *) c->corpus.array.objects;
	ip = (unsigned char *) src->ob2.value.obptr;
	index = get_packedarray_index(ip, base);
    }

    dst[1] = src->ob1;
    object_incref(dst+1);

    set_integer_object(dst+2, index);
}


void
initialize_packedexec()
{
    define_debug_operator(".packedarray_exec",       packedarray_exec);
    define_debug_operator(".packedarray_debug_exec", packedarray_debug_exec);

    define_debug_operator(".packedarray_exec_cont",
	packedarray_exec_cont);
    define_debug_operator(".packedarray_exec_unbind_cont",
	packedarray_exec_unbind_cont);
    define_debug_operator(".packedarray_exec_unbind_debug_cont",
	packedarray_exec_unbind_debug_cont);
}
