#ident "@(#)ps_control.c	24.51 91/12/16 LIBNEWS SMI"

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

#include "objectexec.h"
#include "nucleus/compile.h"


extern int quit_prim();
extern int run_cont();
extern struct object FontMatrix;


int
for_integer_cont(ee)        /* initial, increment, final, proc */
    register struct execution_environment *ee;
{
    register struct object *initial;
    register struct object *increment;
    register struct object *final;
    register struct object *proc;

    check_estackoverflow(2);

    initial = &estack_ob1;
    increment = &estack_ob2;
    final = &estack_ob3;
    proc = &estack_ob4;

    assert(estack_cnt == 4);
    assert(initial->type == integer_type);
    assert(increment->type == integer_type);
    assert(final->type == integer_type);

    if (increment->value.integer > 0) {
        if (initial->value.integer > final->value.integer) {
            object_decref(&estack_ob4);
            JUMP_OLD;
        }
    } else {
        if (initial->value.integer < final->value.integer) {
            object_decref(&estack_ob4);
            JUMP_OLD;
        }
    }

    check_ostackoverflow(1);
    ee->ostack_ptr[0] = *initial;
    adj_ostack(1);

    initial->value.integer += increment->value.integer;

    OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
}


int
for_real_cont(ee)        /* initial, increment, final, proc */
    register struct execution_environment *ee;
{
    register struct object *initial;
    register struct object *increment;
    register struct object *final;
    register struct object *proc;

    check_estackoverflow(2);

    initial = &estack_ob1;
    increment = &estack_ob2;
    final = &estack_ob3;
    proc = &estack_ob4;

    assert(estack_cnt == 4);
    assert(initial->type == real_type);
    assert(increment->type == real_type);
    assert(final->type == real_type);

    if (increment->value.real > 0) {
        if (initial->value.real > final->value.real) {
            object_decref(proc);
            JUMP_OLD;
        }
    } else {
        if (initial->value.real < final->value.real) {
            object_decref(proc);
            JUMP_OLD;
        }
    }

    check_ostackoverflow(1);
    ee->ostack_ptr[0] = *initial;
    adj_ostack(1);

    initial->value.real += increment->value.real;

    OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
}


int
repeat_cont(ee)            /* count, proc */
    register struct execution_environment *ee;
{
    register struct object *count;
    register struct object *proc;

    check_estackoverflow(2);

    count = &estack_ob1;
    proc = &estack_ob2;

    assert(estack_cnt == 2);
    assert(count->type == integer_type);

    if (count->value.integer <= 0) {
        object_decref(proc);
        JUMP_OLD;
    }

    count->value.integer--;

    OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
}


int
loop_cont(ee)            /* proc */
    register struct execution_environment *ee;
{
    register struct object *proc;

    check_estackoverflow(2);

    proc = &estack_ob1;

    assert(estack_cnt == 1);

    OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
}


int
stopped_cont(ee)        /* - */
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    set_boolean_object(ee->ostack_ptr, FALSE);
    adj_ostack(1);
    JUMP_OLD;
}


int
superstopped_cont(ee) /* error */
    register struct execution_environment *ee;
{
    STOP;
}


static int
exec_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *any;

    check_ostackunderflow(1);

    any = ee->ostack_ptr - 1;

    adj_ostack(-1);

    OBJECT_EXEC(any, TRUE, FALSE, FALSE);
}

static int
if_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *bool;
    register struct object *trueproc;

    check_ostackunderflow(2);

    trueproc = ee->ostack_ptr - 1;
    bool = trueproc - 1;

    if (bool->type != boolean_type) {
        declare_error(typecheck);
    }
    if (!is_array_type(trueproc->type) && !is_packedarray_type(trueproc->type)) {
        declare_error(typecheck);
    }

    adj_ostack(-2);

    if (bool->value.boolean) {
        OBJECT_EXEC(trueproc, TRUE, FALSE, FALSE);
    } else {
        object_decref(trueproc);
        JUMP_OLD;
    }
}


static int
ifelse_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *bool;
    register struct object *trueproc;
    register struct object *falseproc;

    check_ostackunderflow(3);

    falseproc = ee->ostack_ptr - 1;
    trueproc = falseproc - 1;
    bool = trueproc - 1;

    if (bool->type != boolean_type) {
        declare_error(typecheck);
    }
    if (!is_array_type(trueproc->type) && !is_packedarray_type(trueproc->type)) {
        declare_error(typecheck);
    }
    if (!is_array_type(falseproc->type) && !is_packedarray_type(falseproc->type)) {
        declare_error(typecheck);
    }

    adj_ostack(-3);

    if (bool->value.boolean) {
        object_decref(falseproc);
        OBJECT_EXEC(trueproc, TRUE, FALSE, FALSE);
    } else {
        object_decref(trueproc);
        OBJECT_EXEC(falseproc, TRUE, FALSE, FALSE);
    }
}


static int
for_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *initial;
    register struct object *increment;
    register struct object *final;
    register struct object *proc;

    check_ostackunderflow(4);

    proc = ee->ostack_ptr - 1;
    final = proc - 1;
    increment = final - 1;
    initial = increment - 1;

    if (!is_array_type(proc->type) && !is_packedarray_type(proc->type)) {
        declare_error(typecheck);
    }
    if ((  initial->type != real_type &&   initial->type != integer_type)  ||
	(increment->type != real_type && increment->type != integer_type)  ||
	(    final->type != real_type &&     final->type != integer_type)) 
    {
	declare_error(typecheck);
    }

    if (initial->type == integer_type
        && increment->type == integer_type
        && final->type == integer_type) {
        estack_p = for_integer_cont;
    } else {
      if (initial->type == integer_type) {
	initial->type = real_type;
	initial->value.real = (float) initial->value.integer;
      }

      if (increment->type == integer_type) {
	increment->type = real_type;
	increment->value.real = (float) increment->value.integer;
      }

      if (final->type == integer_type) {
	final->type = real_type;
	final->value.real = (float) final->value.integer;
      }

      estack_p = for_real_cont;
    }

    estack_cnt = 4;
    estack_ob1 = *initial;
    estack_ob2 = *increment;
    estack_ob3 = *final;
    estack_ob4 = *proc;

    adj_ostack(-4);

    JUMP_NEW;
}


static int
repeat_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *count;
    register struct object *proc;

    check_ostackunderflow(2);

    proc = ee->ostack_ptr - 1;
    count = proc - 1;

    if (count->type != integer_type) {
        declare_error(typecheck);
    }
    if (count->value.integer < 0) {
        declare_error(rangecheck);
    }
    if (!is_array_type(proc->type) && !is_packedarray_type(proc->type)) {
        declare_error(typecheck);
    }

    adj_ostack(-2);

    estack_p = repeat_cont;
    estack_cnt = 2;
    estack_ob1 = *count;
    estack_ob2 = *proc;

    JUMP_NEW;
}


static int
loop_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *proc;

    check_ostackunderflow(1);

    proc = ee->ostack_ptr - 1;

    if (!is_array_type(proc->type) && !is_packedarray_type(proc->type)) {
        declare_error(typecheck);
    }


    adj_ostack(-1);

    estack_p = loop_cont;
    estack_cnt = 1;
    estack_ob1 = *proc;

    JUMP_NEW;
}


int
stop_prim(ee)
    register struct execution_environment *ee;
{
    register struct estack_ent *es = ee->estack_ptr - 1;
    register struct estack_ent *eb = ee->estack_base;

    while (es >= eb) {
        if (es->p == stopped_cont) {
            check_ostackoverflow(1);
            set_boolean_object(ee->ostack_ptr, TRUE);
            adj_ostack(1);
            trim_estack(ee, es);
            JUMP_OLD;
        } else if (es->p == superstopped_cont) {
            trim_estack(ee, es);
            JUMP_NEW;
        } else if (es->p == end_exec) {
            estack_p = quit_prim;
            estack_cnt = 0;
            JUMP_NEW;
        }

        es--;
    }

    assert(/* stop: something is wrong with execution stack */ FALSE);
    declare_error(unregistered);
}


static int
stopped_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *any;

    check_estackoverflow(2);
    check_ostackunderflow(1);

    any = ee->ostack_ptr - 1;

    adj_ostack(-1);

    estack_p = stopped_cont;
    estack_cnt = 0;

    OBJECT_EXEC(any, TRUE, TRUE, FALSE);
}


static int
countexecstack_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    set_integer_object(ee->ostack_ptr, (ee->estack_ptr - ee->estack_base));
    adj_ostack(1);
    JUMP_OLD;
}


int
quit_prim(ee)
    register struct execution_environment *ee;
{
    trim_estack(ee, ee->estack_base);
    assert(estack_p == end_exec || estack_p == superstopped_cont);
    JUMP_NEW;
}

int 
forall_dict_cont(ee)        /* ob,proc,enumstate */
    register struct execution_environment *ee;
{
    register struct object *dict;
    struct object key;
    struct object value;
    register DictEnumState *es;
    struct object   *proc;

    es = (DictEnumState *)estack_ob3.value.obptr;

tryagain:
    if (DictEnumNext(&key, &value, es)) {

        check_estackoverflow(2);
        check_ostackoverflow(2);

	dict = &estack_ob1;
	proc = &estack_ob2;

	if (dict->type == psfont_type && equal_object(&key, &FontMatrix)) {
	    /*
	     * We are foralling the instancedict of a psfont.
	     * It's FontMatrix is wrong since the psfont contains
	     * the correct FontMatrix, so ignore it.
	     */
	    goto tryagain;
	}

        ee->ostack_ptr[0] = key;

        if (value.type == magic_variable_type) {
            register enum error_type err;
            register ENTITY *e;

            e = entity_addr(*dict);
            err = get_magic_variable(ee, e, &value, &ee->ostack_ptr[1]);

            if (err != no_error_code) {
                handle_error(ee, err);
                JUMP_NEW;
            }
        } else {
            ee->ostack_ptr[1] = value;
            object_incref(&value);
        }

        object_incref(&key);

        adj_ostack(2);

        adj_estack(1);
        estack_p = object_exec_type_table[proc->type];
        estack_cnt = 1;
        estack_ob1 = *proc;
        object_incref(proc);

        JUMP_NEW;
    } else {
	object_decref(&estack_ob1);
	object_decref(&estack_ob2);
	pfree((char *)es);
        JUMP_OLD;
    }
}

int 
forall_magicdict_cont(ee)        /* ob,proc,enumstate */
    register struct execution_environment *ee;
{
    register struct object *magicobj;
    struct object key;
    struct object value;
    register DictEnumState *es;
    struct object   *proc;

    es = (DictEnumState *)estack_ob3.value.obptr;

tryagain:
    if (DictEnumNext(&key, &value, es)) {	/* Enumerate magic part */
        register enum error_type err;
        register ENTITY *e;
	struct object mval;

	magicobj = &estack_ob1;

        e = entity_addr(*magicobj);

	assert(value.type == magic_variable_type);

	while ((err=get_magic_variable(ee,e,&value,&mval)) != no_error_code) {
	    /* no error or an invalid access error is ok */ 
	    assert(err == no_error_code || err == invalidaccess_error_code);
            if (DictEnumNext(&key, &value, es) == 0)
		goto tryagain;
	    assert(value.type == magic_variable_type);
	}

        check_ostackoverflow(2);
        check_estackoverflow(2);

	proc = &estack_ob2;

	ee->ostack_ptr[0] = key;
        ee->ostack_ptr[1] = mval;
        object_incref(&key);

        adj_ostack(2);

        adj_estack(1);
        estack_p = object_exec_type_table[proc->type];
        estack_cnt = 1;
        estack_ob1 = *proc;
        object_incref(proc);
        JUMP_NEW;
    } else {					/* Enumerate instance dict */
	register DICT *d;
	estack_p = forall_dict_cont;

	magicobj = &estack_ob1;
	proc = &estack_ob2;

	/* estack_cnt = 3; */
	/* estack_ob1 = magic object */
	/* estack_ob2 = proc */
	/* Reuse old enum state */
	if((d = instancedict_of(entity_addr(*magicobj))) != (DICT *)0) {
	    *es = DictEnumInit(d);		/* Enumerate instance dict */
	    /* estack_ob3.value.obptr = (void *)es; */
	    JUMP_NEW;
	}
	object_decref(magicobj);
	object_decref(proc);
	pfree((char *)es);
	JUMP_OLD;
    }
}


int 
forall_array_cont(ee)        /* array,proc */
    register struct execution_environment *ee;
{
    struct object   proc;

    if (estack_ob1.value.subarray.length > 0) {

        check_estackoverflow(2);

        check_ostackoverflow(1);

        ee->ostack_ptr[0] = corpus_of(estack_ob1)->corpus.array.objects[
                         estack_ob1.value.subarray.start
            ];
        object_incref(ee->ostack_ptr);
        adj_ostack(1);

        estack_ob1.value.subarray.start++;
        estack_ob1.value.subarray.length--;

        proc = estack_ob2;

        adj_estack(1);
        estack_p = object_exec_type_table[proc.type];
        estack_cnt = 1;
        estack_ob1 = proc;
        object_incref(&proc);

        JUMP_NEW;
    } else {
        object_decref(&estack_ob1);
        object_decref(&estack_ob2);
        JUMP_OLD;
    }
}


int 
forall_packedarray_cont(ee)        /* packedarray, proc */
    register struct execution_environment *ee;
{
    register unsigned char *ip;
    unpacked_addr addr;
    struct object proc;

    check_estackoverflow(2);
    check_ostackoverflow(1);

    ip = (unsigned char *) estack_ob3.value.obptr;

next_packedarray_item:

    switch (*ip) {
    case packed_terminator:
	object_decref(&estack_ob1);
	object_decref(&estack_ob2);
	JUMP_OLD;

    case packed_executable_name: /* token + addr */
	unpack_addr(&addr, &ip[1]);
	set_executable_name_from_address(&ee->ostack_ptr[0], addr);
	ip += (1 + sizeof_packed_addr);
	break;

    case packed_name: /* token + addr */
	unpack_addr(&addr, &ip[1]);
	set_name_from_address(&ee->ostack_ptr[0], addr);
	ip += (1 + sizeof_packed_addr);
	break;

    case unpacked_object: /* token + object */
	unpack_object(&ee->ostack_ptr[0], &ip[1]);
	ip += (1 + sizeof_packed_object);
	object_incref(&ee->ostack_ptr[0]);
	break;

    default: /* token */
	if (unpacked_objects[*ip].type == maximum_type) {
	    ip++;
	    goto next_packedarray_item;
	}
	ee->ostack_ptr[0] = unpacked_objects[*ip];
	ip++;
	/* claim is that this is not a refcounted object */
	break;
    }

    adj_ostack(1);

    estack_ob3.value.obptr = (void *)ip;

    proc = estack_ob2;

    adj_estack(1);
    estack_p = object_exec_type_table[proc.type];
    estack_cnt = 1;
    estack_ob1 = proc;
    object_incref(&proc);

    JUMP_NEW;
}


int 
forall_string_cont(ee)        /* string,proc */
    register struct execution_environment *ee;
{
    if (estack_ob1.value.substring.length > 0) {
        struct object proc;

        check_estackoverflow(2);

        check_ostackoverflow(1);
        set_integer_object(ee->ostack_ptr,
            corpus_of(estack_ob1)->
                corpus.string.chars[estack_ob1.value.substring.start]);
        adj_ostack(1);

        estack_ob1.value.substring.start++;
        estack_ob1.value.substring.length--;

        proc = estack_ob2;

        adj_estack(1);
        estack_p = object_exec_type_table[proc.type];
        estack_cnt = 1;
        estack_ob1 = proc;
        object_incref(&proc);

        JUMP_NEW;
    } else {
        object_decref(&estack_ob1);
        object_decref(&estack_ob2);
        JUMP_OLD;
    }
}

static int
forall_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *proc;
    register struct object *ob;
    register DICT *d;
    DictEnumState *es;

    check_ostackunderflow(2);

    proc = ee->ostack_ptr - 1;
    ob = proc - 1;

    if (!is_array_type(proc->type) && !is_packedarray_type(proc->type)) {
        declare_error(typecheck);
    }
    if (is_readable(proc) == 0 || is_readable(ob) == 0) {
        declare_error(invalidaccess);
    }

    /* Exec object format common to all forall*cont funcs */
    estack_ob1 = *ob;
    estack_ob2 = *proc;

    switch (ob->type) {
    CasePackedarrayType:
        estack_p = forall_packedarray_cont;
	estack_cnt = 3;
	clear_object(&estack_ob3);
	estack_ob3.type = obptr_type;
	estack_ob3.value.obptr = (void *) corpus_of(*ob)->corpus.array.objects;
	break;
    CaseArrayType:
        estack_p = forall_array_cont;
	estack_cnt = 2;
        break;
    CaseStringType:
        estack_p = forall_string_cont;
	estack_cnt = 2;
        break;
    case dictionary_type:
        estack_p = forall_dict_cont;
	estack_cnt = 3;
   	es = (void *) palloc(ee->private_pool, sizeof(DictEnumState));
	*es = DictEnumInit(dict_of(estack_ob1));
	clear_object(&estack_ob3);
	estack_ob3.type = obptr_type;
	estack_ob3.value.obptr = (void *)es;
        break;
    default:
        if ((d = magicdict_table_of(*ob)) == 0) {
            declare_error(typecheck);
        }
        assert( /* magic dicts have entities */ entity_addr(*ob) != 0);

	estack_p = forall_magicdict_cont;
	estack_cnt = 3;
   	es = (void *) palloc(ee->private_pool, sizeof(DictEnumState));
	*es = DictEnumInit(d);
	clear_object(&estack_ob3);
	estack_ob3.type = obptr_type;
	estack_ob3.value.obptr = (void *)es;
        break;
    }

    adj_ostack(-2);

    JUMP_NEW;
}

static int
exit_prim(ee)
    register struct execution_environment *ee;
{
    register struct estack_ent *es = ee->estack_ptr - 1;
    register struct estack_ent *eb = ee->estack_base;

    while (es >= eb) {
        if (
                es->p == for_integer_cont ||
                es->p == for_real_cont ||
                es->p == repeat_cont ||
                es->p == loop_cont ||
                es->p == forall_array_cont ||
                es->p == forall_packedarray_cont ||
                es->p == forall_string_cont ||
                es->p == forall_dict_cont ||
                es->p == forall_magicdict_cont ||
                es->p == pathforallvec_cont ||
                FALSE) {
            trim_estack(ee, es);
            JUMP_OLD;
        } else if (
               es->p == stopped_cont ||
               es->p == superstopped_cont ||
               es->p == run_cont ||
               es->p == end_exec ||
               FALSE) {
            declare_error(invalidexit);
        } else if (
               es->p == monitor_cont ||
               FALSE) {
            trim_estack(ee, es + 1);
            JUMP_OLD;
        }

        es--;
    }

    assert(/* exit: something is wrong with execution stack */ FALSE);
    declare_error(unregistered);
}



initialize_ps_control()
{
    define_operator("exec", exec_prim);    
    define_operator("if", if_prim);    
    define_operator("ifelse", ifelse_prim);    
    define_operator("for", for_prim);    
    define_operator("repeat", repeat_prim);    
    define_operator("loop", loop_prim);    
    define_operator("exit", exit_prim);    
    define_operator("stop", stop_prim);    
    define_operator("stopped", stopped_prim);    
    define_operator("countexecstack", countexecstack_prim);    
    /* execstack */
    define_operator("quit", quit_prim);    
    /* start */

    define_operator("forall", forall_prim);    

    define_debug_operator(".for_integer_cont", for_integer_cont);    
    define_debug_operator(".for_real_cont", for_real_cont);    
    define_debug_operator(".repeat_cont", repeat_cont);    
    define_debug_operator(".loop_cont", loop_cont);    
    define_debug_operator(".stopped_cont", stopped_cont);    
    define_debug_operator(".superstopped_cont", superstopped_cont);    

    define_debug_operator(".forall_array_cont",       forall_array_cont); 
    define_debug_operator(".forall_dict_cont",        forall_dict_cont); 
    define_debug_operator(".forall_magicdict_cont",   forall_magicdict_cont); 
    define_debug_operator(".forall_packedarray_cont", forall_packedarray_cont); 
    define_debug_operator(".forall_string_cont",      forall_string_cont); 
}
