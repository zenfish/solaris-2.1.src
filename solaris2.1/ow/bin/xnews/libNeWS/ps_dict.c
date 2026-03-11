#ident "@(#)ps_dict.c	24.37 91/07/09 LIBNEWS SMI"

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


void
activate_dict(ee, dict)
    register struct execution_environment *ee;
    register REF dict;
{
    /* nothing to do yet */
}


void
deactivate_dict(ee, dict)
    register struct execution_environment *ee;
    REF dict;
{
    register DICT *d = dict_of(dict);

    if (dict.type != dictionary_type)
        return;

    if (d->refcount > 1 &&
            ((((int)d->size * (100-TRIM_SLOP) / 100)
		> (int)d->used + TRIM_SLOP_CONST)
                || (((int)d->size * (DICT_MAX_USE_PERCENTAGE - TRIM_SLOP) / 100)
                    > (int)d->used + TRIM_SLOP_CONST))) {
        TrimDict(d);
    }
}


struct lookup_return *
find_obj_in_dictstack(ee, key, r)
    register struct execution_environment *ee;
    register struct object *key;
    register struct lookup_return *r;
{
    register struct dstack_ent *dsent;
    register struct object *ret;
    register DICT *d;
    register int hash;
    register int qhash;

    assert(ee != NULL);

    hash_object(hash, key);
    qhash = qdhash(hash);

    ret = NULL;
    dsent = ee->dstack_ptr;
    while (--dsent >= ee->dstack_base) {
        if (dsent->dict.type == dictionary_type) {
            d = dict_of(dsent->dict);
            if (isqdbit(d->qdhashtable, qhash) != 0) {
                ret = FindObjectInDict(*key, d);
            }
        } else {
            register ENTITY *e;

            d = magicdict_table_of(dsent->dict);

            assert(/* must be magic dict */ d != NULL);

            e = entity_addr(dsent->dict);

            assert(/* magic dicts have entities */ e != NULL);

            if (isqdbit(d->qdhashtable, qhash) != 0) {
                ret = FindObjectInDict(*key, d);
            }

            if (ret == NULL) {
                register DICT *id;

                id = instancedict_of(e);

                if (id != NULL) {
                    if (isqdbit(id->qdhashtable, qhash) != 0) {
                        ret = FindObjectInDict(*key, id);
                    }
                }
            }
        }

        if (ret != NULL) {
            r->dsent = dsent;
            r->val = ret;
            return r;
        }
    }

    return NULL;
}


static int
dict_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *size;
    register int n;
    register struct corpus *c;
    struct object newobj;

    check_ostackunderflow(1);

    size = ee->ostack_ptr-1;

    if (size->type != integer_type) {
        declare_error(typecheck);
    }

    n = size->value.integer;

    if (n < 0 || n > 65535) {
        declare_error(rangecheck);
    }

    c = new_composite(current_pool, &newobj, dictionary_type, n, (char *)NULL);

    /* BUG FIXED: dict did not check for VMerror */

    if (c == NULL) {
        declare_error(VMerror);
    }

    *size = newobj;

    JUMP_OLD;
}

static int
maxlength_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dict;
    register int maxl;

    check_ostackunderflow(1);

    dict = ee->ostack_ptr-1;

    if (dict->type == dictionary_type) {
    	if (!is_readable(dict)) {
		declare_error(invalidaccess);
    	}
        maxl = dict_of(*dict)->max_size;
    } else {
        register DICT *d;
        register ENTITY *e;
        register DICT *id;

        d = magicdict_table_of(*dict);

        if (d == NULL) {
            declare_error(typecheck);
        }

        e = entity_addr(*dict);

        assert(/* magic dicts have entities */ e != NULL);

        maxl = d->size;

        id = instancedict_of(e);

        if (id != NULL)
            maxl += id->max_size;
    }

    object_decref(dict);

    set_integer_object(dict, maxl);

    JUMP_OLD;
}


static int
begin_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dict;

    check_ostackunderflow(1);
    check_dstackoverflow(1);

    dict = ee->ostack_ptr-1;

    if (is_dict(dict) == 0) {
        declare_error(typecheck);
    }

    if (!is_readable(dict)) {
	declare_error(invalidaccess);
    }

    ee->dstack_ptr->dict = getref(dict);

    adj_dstack(1);
    adj_ostack(-1);

    activate_dict(ee, getref(dict));

    JUMP_OLD;
}


static int
end_prim(ee)
    register struct execution_environment *ee;
{
    check_dstackunderflow(1, 1);
    deactivate_dict(ee, ee->dstack_ptr[-1].dict);
    decref(ee->dstack_ptr[-1].dict);
    adj_dstack(-1);
    JUMP_OLD;
}


static int
def_prim(ee)
    register struct execution_environment *ee;
{
    register REF *dict;
    register struct object *key_stack_ptr;
    register struct object *key_ptr;	
    struct object key_as_name;		
    register struct object *val;
    register DICT *d;
    register ENTITY *e;
    register enum error_type err;

    check_ostackunderflow(2);
    check_dstackunderflow(1, 0);

    val = ee->ostack_ptr-1;
    key_stack_ptr = key_ptr = val-1;
    dict = &ee->dstack_ptr[-1].dict;

    if (is_writeable(dict) == 0) {
	if (!(ee->autoload && dict_of(*dict)->autoloading)) {
            declare_error(invalidaccess);
	}
    }

    if (is_string_type(key_stack_ptr->type)) {
	key_as_name = *key_stack_ptr;
	key_ptr = &key_as_name;
	/* convert_string_to_name decrefs the object! */
    	object_incref(key_ptr);
        /* REMIND: could convert_string_to_name fail? */
        convert_string_to_name(key_ptr);
    }

    if (dict->type == dictionary_type) {
        d = dict_of(*dict);
        e = NULL;
    } else {
        d = magicdict_table_of(*dict);
        e = entity_addr(*dict);
    }

    err = define_object_in_dictionary(*key_ptr, *val, d, e);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    /* ref was transferred to dict (or string became name) */ 
    object_decref(key_stack_ptr);

    adj_ostack(-2);

    JUMP_OLD;
}


static int
load_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    struct object key_as_name;
    struct lookup_return r;
    register struct lookup_return *ret;

    check_ostackunderflow(1);

    key_stack_ptr = key_ptr = ee->ostack_ptr-1;

    if (key_stack_ptr->type == null_type) {
	declare_error(typecheck);
    }

    if (is_string_type(key_stack_ptr->type)) {
	key_as_name = *key_stack_ptr;
	key_ptr = &key_as_name;
	/* convert_string_to_name decrefs the object! */
    	object_incref(key_ptr);
        /* REMIND: could convert_string_to_name fail? */
        convert_string_to_name(key_ptr);
    }


    ret = find_obj_in_dictstack(ee, key_ptr, &r);

    if (ret == NULL) {
        declare_error(undefined);
    }

    if (ret->val->type == magic_variable_type) {
        register ENTITY *e;
        register enum error_type err;
        struct object magic_value;

        e = entity_addr(ret->dsent->dict);
        /* pop off the 1 operand to load_primitive before calling  */
        /* magic function. This is to ensure that the op stack     */
        /* state is correct in case it is examined by the function */
        /* example /OperandStack key for currentprocess            */
        assert((ee->ostack_ptr - 1) >= ee->ostack_base);
        adj_ostack(-1);
        err = get_magic_variable(ee, e, ret->val, &magic_value);
        adj_ostack(1);

        if (err != no_error_code) {
            handle_error(ee, err);
            JUMP_NEW;
        }

        object_decref(key_stack_ptr);
        *key_stack_ptr = magic_value;
    } else {
        object_decref(key_stack_ptr);
        *key_stack_ptr = *ret->val;
        object_incref(key_stack_ptr);
    }

    JUMP_OLD;
}


static int
store_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    struct object key_as_name;
    register struct object *val;
    register struct dstack_ent *dsent;
    struct lookup_return r;
    register struct lookup_return *ret;
    register enum error_type err;
    register DICT *d;
    register ENTITY *e;

    check_ostackunderflow(2);

    val = ee->ostack_ptr-1;
    key_stack_ptr = key_ptr = val-1;

    if (is_string_type(key_stack_ptr->type)) {
        key_as_name = *key_stack_ptr;
        key_ptr = &key_as_name;
	/* convert_tring_to_name decrefs the object! */
	object_incref(key_ptr);
        /* REMIND: could convert_string_to_name fail? */
        convert_string_to_name(key_ptr);
    }

    ret = find_obj_in_dictstack(ee, key_ptr, &r);

    if (ret != NULL) {
        dsent = ret->dsent;
    } else {
        check_dstackunderflow(1, 0);
        dsent = ee->dstack_ptr-1;
    }

    if (is_writeable(&dsent->dict) == 0) {
	if (!(ee->autoload && dict_of(dsent->dict)->autoloading)) {
            declare_error(invalidaccess);
	}
    }

    if (dsent->dict.type == dictionary_type) {
        d = dict_of(dsent->dict);
        e = NULL;
    } else {
        d = magicdict_table_of(dsent->dict);
        e = entity_addr(dsent->dict);
    }

    err = define_object_in_dictionary(*key_ptr, *val, d, e);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    /* reference to val is transferred to dict */
    object_decref(key_stack_ptr);

    adj_ostack(-2);

    JUMP_OLD;
}


static int
known_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dict;
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    struct object key_as_name;
    register struct object *ret;
    register DICT *d;
    register int hash;
    register int qhash;

    check_ostackunderflow(2);

    key_stack_ptr = key_ptr = ee->ostack_ptr-1;
    dict = key_stack_ptr-1;

    if (key_stack_ptr->type == null_type) {
	declare_error(typecheck);
    }

    if (is_string_type(key_stack_ptr->type)) {
        key_as_name = *key_stack_ptr;
        key_ptr = &key_as_name;
        /* convert_string_to_name decrefs the object! */
        object_incref(key_ptr);
        /* REMIND: could convert_string_to_name fail? */
        convert_string_to_name(key_ptr);
    }

    hash_object(hash, key_ptr);
    qhash = qdhash(hash);

    ret = NULL;

    if (dict->type == dictionary_type) {
    	if (!is_readable(dict)) {
		declare_error(invalidaccess);
    	}
        d = dict_of(*dict);
        if (isqdbit(d->qdhashtable, qhash) != 0) {
            ret = FindObjectInDict(*key_ptr, d);
        }
    } else {
        register ENTITY *e;

        d = magicdict_table_of(*dict);

        if (d == NULL) {
            declare_error(typecheck);
        }

        e = entity_addr(*dict);

        assert(/* magic dicts have entities */ e != NULL);

        if (isqdbit(d->qdhashtable, qhash) != 0) {
            ret = FindObjectInDict(*key_ptr, d);
        }

        /* If not in fixed portion, try instance dict if there is one */

        if (ret == NULL) {
            register DICT *id;

            id = instancedict_of(e);

            if (id != NULL) {
                if (isqdbit(id->qdhashtable, qhash) != 0) {
                    ret = FindObjectInDict(*key_ptr, id);
                }
            }
        }
    }

    object_decref(dict);
    object_decref(key_stack_ptr);

    set_boolean_object(dict, ret != NULL);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
where_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    struct object key_as_name;
    register struct lookup_return *ret;
    struct lookup_return r;

    check_ostackunderflow(1);

    key_stack_ptr = key_ptr = ee->ostack_ptr-1;

    if (key_stack_ptr->type == null_type) {
	declare_error(typecheck);
    }

    if (is_string_type(key_stack_ptr->type)) {
        key_as_name = *key_stack_ptr;
        key_ptr = &key_as_name;
        /* convert_string_to_name decrefs the object! */
        object_incref(key_ptr);
        /* REMIND: could this fail? */
        convert_string_to_name(key_ptr);
    }

    ret = find_obj_in_dictstack(ee, key_ptr, &r);

    if (ret == NULL) {
        object_decref(ee->ostack_ptr - 1);
        set_boolean_object(ee->ostack_ptr - 1, FALSE);
        JUMP_OLD;
    }

    check_ostackoverflow(1);

    object_decref(ee->ostack_ptr - 1);
    set_object_from_ref(ee->ostack_ptr - 1, ret->dsent->dict);
    object_incref(ee->ostack_ptr - 1);

    set_boolean_object(ee->ostack_ptr, TRUE);

    adj_ostack(1);

    JUMP_OLD;
}

static int
currentdict_prim(ee)
    register struct execution_environment *ee;
{
    check_dstackunderflow(1, 0);
    check_ostackoverflow(1);
    set_object_from_ref(ee->ostack_ptr, ee->dstack_ptr[-1].dict);
    object_incref(ee->ostack_ptr);
    adj_ostack(1);
    JUMP_OLD;
}


static int
countdictstack_prim(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);
    set_integer_object(ee->ostack_ptr, (ee->dstack_ptr - ee->dstack_base));
    adj_ostack(1);
    JUMP_OLD;
}


static int
undef_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dict;
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    register struct object *ret;
    struct object key_as_name;
    register DICT *d;

    check_ostackunderflow(2);

    key_stack_ptr = key_ptr = ee->ostack_ptr-1;
    dict = key_stack_ptr-1;

    if (key_stack_ptr->type == null_type) {
	declare_error(typecheck);
    }

    if (is_writeable(dict) == 0) {
	if (!(ee->autoload && dict_of(*dict)->autoloading)) {
            declare_error(invalidaccess);
	}
    }

    if (is_string_type(key_stack_ptr->type)) {
        key_as_name = *key_stack_ptr;
        key_ptr = &key_as_name;
        /* convert_string_to_name decrefs the object! */
        object_incref(key_ptr);
        /* REMIND: could convert_string_to_name fail? */
        convert_string_to_name(key_ptr);
    } 

    if (dict->type == dictionary_type) {
        d = dict_of(*dict);
        assert(d != NULL);
    } else {
        register ENTITY *e;

        d = magicdict_table_of(*dict);

        if (d == NULL) {
            declare_error(typecheck);
        }

        e = entity_addr(*dict);

        assert(/* magic dicts have entities */ e != NULL);

	/* undef is not a valid option if the key is magic */
        ret = FindObjectInDict(key_stack_ptr, d);
        if ( (ret) && (ret->type == magic_variable_type) ) {
                declare_error(invalidaccess);
        }
 

        d = instancedict_of(e);
    }

    if (d != NULL) {
        DeleteObjectFromDict(*key_ptr, d);
    }

    object_decref(key_stack_ptr);
    object_decref(dict);

    adj_ostack(-2);

    JUMP_OLD;
}


/*
 * Clear all legally removable dictionaries from
 * the dictionary stack.
 */
static int
cleardictstack_prim(ee)
    register struct execution_environment *ee;
{
    int n;
    int pgstsize;

    /*
     * If the dictionary stack lock is set higher than userdict
     * because we are in the middle of a send context, for example,
     * then give an underflow error because that's what an attempt
     * to use the 'end' operator to clear the dict stack down to
     * userdict would do.
     */
    pgstsize = (ee->dstack_userdict - ee->dstack_base) - 1;
    if (ee->dstack_lock - pgstsize > 2) {
	declare_error(dictstackunderflow);
    }

    /*
     * Figure out how many dictionaries we need to
     * remove. Only remove dictionaries above userdict.
     */
    n = ee->dstack_ptr - ee->dstack_userdict - 1;
    while (n-- > 0) {
        deactivate_dict(ee, ee->dstack_ptr[-1].dict);
        decref(ee->dstack_ptr[-1].dict);
        adj_dstack(-1);
    }

    JUMP_OLD;
}



void
initialize_ps_dict()
{
    struct object o;

    define_operator("dict", dict_prim);                     
    /* length is in ps_poly.c */
    define_operator("maxlength", maxlength_prim);           
    define_operator("begin", begin_prim);                   
    define_operator("end", end_prim);                       
    define_operator("def", def_prim);                       
    define_operator("load", load_prim);                     
    define_operator("store", store_prim);                   
    /* get is in ps_poly.c */
    /* put is in ps_poly.c */
    define_operator("known", known_prim);                   
    define_operator("where", where_prim);                   
    /* copy is in ps_poly.c */
    /* forall is in ps_control.c */
    /* systemdict_prim replaced by a key in systemdict */
    /* userdict_prim replaced by a magic key in systemdict */
    /* $error is a magic key in systemdict */
    /* errordict is a magic key in systemdict */
    define_operator("currentdict", currentdict_prim);       
    define_operator("countdictstack", countdictstack_prim); 
    /* dictstack is not implemented */
    define_operator("undef", undef_prim);                   

    define_operator("cleardictstack", cleardictstack_prim);
}
