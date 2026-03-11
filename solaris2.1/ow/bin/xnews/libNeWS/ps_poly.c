#ident "@(#)ps_poly.c	24.41 92/01/27 LIBNEWS SMI"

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


extern enum error_type event_copy();
extern enum error_type calculate_send();
extern int send_prim();


static enum error_type
known_dict(struct object* dict, struct object* key)
{
    DICT* d;
    ENTITY* e;
    DICT* id;
    struct object* ret;

    if (dict->type == dictionary_type) {
        d = dict_of(*dict);
        ret = FindObjectInDict(*key, d);
    } else {
        d = magicdict_table_of(*dict);
        if (d == NULL) {
            return typecheck_error_code;
        }
        e = entity_addr(*dict);
        assert(e != NULL);
        id = instancedict_of(e);
        ret = FindObjectInDict(*key, d);
        if (ret == NULL && id != NULL) {
            ret = FindObjectInDict(*key, id);
        }
    }

    if (ret == NULL)
        return undefined_error_code;

    return no_error_code;
}


static int
length_prim(ee)
    register struct execution_environment *ee;
{

    register struct object *obp;
    register DICT  *dict;
    register int    length;
    int             magic_dict;

    /* dict => int */

    check_ostackunderflow(1);

    obp = ee->ostack_ptr - 1;

    switch (obp->type) {
    case name_type:
        length = ((struct name_data *) entity_addr(*obp))->namelen;
        break;

    CasePackedarrayType:
    CaseArrayType:
    CaseStringType:
	if (!is_readable(obp)) {
		declare_error(invalidaccess);
	}
        length = obp->value.substring.length;
        break;

    default:
        if (obp->type == dictionary_type) {
	    if (!is_readable(obp)) {
		declare_error(invalidaccess);
	    }
            dict = dict_of(getref(obp));
            magic_dict = 0;
        } else {
            dict = magicdict_table_of(getref(obp));;
            magic_dict = 1;
        }

        if (dict == (DICT *) 0) {
            declare_error(typecheck);
        }
        length = dict->used;

        /* add instance dict if present */
        if (magic_dict && (dict = instancedict_of(entity_addr(getref(obp)))))
            length += dict->used;

    }            /* switch */

    object_decref(obp);
    set_integer_object(obp, length);
    JUMP_OLD;
}


static int
get_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    struct object key_as_name;
    struct object   value;

    /* dict key => any */

    check_ostackunderflow(2);

    key_stack_ptr = key_ptr = ee->ostack_ptr - 1;
    ob = ee->ostack_ptr - 2;

    switch (ob->type) {
    CaseArrayType:
    CasePackedarrayType:{
            register struct corpus *c;
            register int    index;

            if (key_stack_ptr->type != integer_type) {
                declare_error(typecheck);
            }
	    if (!is_readable(ob)) {
		declare_error(invalidaccess);
	    }
            index = key_stack_ptr->value.integer;

            if (index < 0 || index >= (int)ob->value.subarray.length) {
                declare_error(rangecheck);
            }
            c = corpus_of(*ob);

            if (ispacked_array_corpus(c)) {
                value = get_packedarray_object(ob, index);
            } else {
                value = c->corpus.array.objects[ob->value.subarray.start + index];
            }

            object_incref(&value);
        } break;
    CaseStringType:{
            register struct corpus *c;
            register int    index;

            if (key_stack_ptr->type != integer_type) {
                declare_error(typecheck);
            }
	    if (!is_readable(ob)) {
		declare_error(invalidaccess);
	    }
            index = key_stack_ptr->value.integer;

            if (index < 0 || index >= (int)ob->value.substring.length) {
                declare_error(rangecheck);
            }
            c = corpus_of(*ob);

            set_integer_object(&value,
                       c->corpus.string.chars[ob->value.substring.start + index]);
        } break;
    case dictionary_type:{
            register DICT  *d;
            register struct object *ret;

	    if (key_stack_ptr->type == null_type) {
		declare_error(typecheck);
	    }
	    if (!is_readable(ob)) {
		declare_error(invalidaccess);
	    }
            if (is_string_type(key_stack_ptr->type)) {
                key_as_name = *key_stack_ptr;
                key_ptr = &key_as_name;
                /* convert_string_to_name decrefs the object! */
                object_incref(key_ptr);
                /* REMIND: could convert_string_to_name fail? */
                convert_string_to_name(key_ptr);
            } 

            d = dict_of(*ob);
            ret = FindObjectInDict(*key_ptr, d);

            if (ret == NULL) {
                declare_error(undefined);
            }
            if (ret->type == magic_variable_type) {
                register enum error_type err;

                err = get_magic_variable(ee, NULL, ret, &value);

                if (err != no_error_code) {
                    handle_error(ee, err);
                    JUMP_NEW;
                }
            } else {
                object_incref(ret);
                value = *ret;
            }

            object_decref(key_stack_ptr);
        } break;
    default: {
            register DICT  *d;
            register ENTITY *e;
            register struct object *ret;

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
            } else if (key_stack_ptr->type == null_type) {
                declare_error(typecheck);
            }

            d = magicdict_table_of(*ob);

            if (d == NULL) {
                declare_error(typecheck);
            }

            e = entity_addr(*ob);

            assert(e != NULL);

            ret = FindObjectInDict(*key_ptr, d);

            if (ret == NULL) {
                register DICT  *id;

                id = instancedict_of(e);

                if (id != NULL) {
                    ret = FindObjectInDict(*key_ptr, id);
                }
            }

            if (ret == NULL) {
                declare_error(undefined);
            }

            if (ret->type == magic_variable_type) {
                register enum error_type err;

		/* pop off the 2 operands to get_primitive before calling  */
		/* magic function. This is to ensure that the op stack     */
		/* state is correct in case it is examined by the function */
		/* example /OperandStack key for currentprocess            */
		assert((ee->ostack_ptr -2) >= ee->ostack_base);
		adj_ostack(-2);
                err = get_magic_variable(ee, e, ret, &value);
		adj_ostack(2);

                if (err != no_error_code) {
                    handle_error(ee, err);
                    JUMP_NEW;
                }
            } else {
                object_incref(ret);
                value = *ret;
            }

            object_decref(key_stack_ptr);
        } break;
    }

    object_decref(ob);

    *ob = value;

    adj_ostack(-1);

    JUMP_OLD;
}


static int
put_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    register struct object *key_stack_ptr;
    register struct object *key_ptr;
    struct object key_as_name;
    register struct object *val;

    /* dict key value => - */

    check_ostackunderflow(3);

    val = ee->ostack_ptr - 1;
    key_stack_ptr = key_ptr = ee->ostack_ptr - 2;
    ob = ee->ostack_ptr - 3;

    if (is_writeable(ob) == 0) {
	if (!(ob->type == dictionary_type && ee->autoload &&
	    dict_of(getref(ob))->autoloading)) {
            declare_error(invalidaccess);
	}
    }

    switch (ob->type) {
    CaseArrayType: {
        register struct object *a_dst;
        register struct corpus *a_c;
        register int a_i;
        register IntBackPtr *int_backptr;

        if (key_stack_ptr->type != integer_type) {
            declare_error(typecheck);
        }

        a_i = key_stack_ptr->value.integer;

        if (a_i < 0 || a_i >= (int)ob->value.subarray.length) {
            declare_error(rangecheck);
        }

        a_c = corpus_of(*ob);
        int_backptr = a_c->corpus.array.interest_backptr;

        a_dst = a_c->corpus.array.objects + ob->value.subarray.start + a_i;

        if (ee->savelog) {
            add_saveset(ee, key_stack_ptr, a_dst, ob);
        }

        if (int_backptr) {
            deleteInterestObj(int_backptr, a_dst);
        }

        object_decref(a_dst);
        *a_dst = *val;

        if (int_backptr) {
            addInterestObj(int_backptr, a_dst);
            refreshWinTree();
        }
        } break;
    CasePackedarrayType:
        declare_error(invalidaccess);
    CaseStringType: {
        register struct corpus *s_c;
        register int s_i;
        register unsigned char *s_dst;

        if (key_stack_ptr->type != integer_type || val->type != integer_type) {
            declare_error(typecheck);
        }

        s_i = key_stack_ptr->value.integer;

        if (s_i < 0 || s_i >= (int)ob->value.substring.length) {
            declare_error(rangecheck);
        }

        s_c = corpus_of(*ob);

        s_dst = s_c->corpus.string.chars + ob->value.substring.start + s_i;

        *s_dst = val->value.integer;
        } break;
    case dictionary_type: {
        register DICT *d_d;
        register enum error_type d_err;

        d_d = dict_of(*ob);

        if (is_string_type(key_stack_ptr->type)) {
            key_as_name = *key_stack_ptr;
            key_ptr = &key_as_name;
            /* convert_string_to_name decrefs the object! */
            object_incref(key_ptr);
            /* REMIND: could convert_string_to_name fail? */
            convert_string_to_name(key_ptr);
        }

        /* REDBOOK COMPLIANCE: put accepts null key when dict */

        d_err = define_object_in_dictionary(*key_ptr,*val, d_d,(ENTITY *)NULL);

        if (d_err != no_error_code) {
            handle_error(ee, d_err);
            JUMP_NEW;
        }

        object_decref(key_stack_ptr);
        } break;
    default: {
        register DICT *m_d;
        register ENTITY *m_e;
        register enum error_type m_err;

        m_d = magicdict_table_of(*ob);

        if (m_d == NULL) {
            declare_error(typecheck);
        }

        m_e = entity_addr(*ob);

        assert(m_e != NULL);

        if (is_string_type(key_stack_ptr->type)) {
            key_as_name = *key_stack_ptr;
            key_ptr = &key_as_name;
            /* convert_string_to_name decrefs the object! */
            object_incref(key_ptr);
            /* REMIND: could convert_string_to_name fail? */
            convert_string_to_name(key_ptr);
        }

        /* REDBOOK COMPLIANCE: put accepts null key when dict */

        m_err = define_object_in_dictionary(*key_ptr, *val, m_d, m_e);

        if (m_err != no_error_code) {
            handle_error(ee, m_err);
            JUMP_NEW;
        }

        object_decref(key_stack_ptr);
        } break;
    }

    object_decref(ob);

    adj_ostack(-3);

    JUMP_OLD;
}


static int
getinterval_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    register struct object *count;
    register struct object *index;
    register struct object *ob;
    register int    i;
    register int    c;

    /* string index count => substring */

    check_ostackunderflow(3);

    stack_ptr = ee->ostack_ptr;
    count = stack_ptr - 1;
    index = stack_ptr - 2;
    ob = stack_ptr - 3;

    if (is_readable(ob) == 0) {
        declare_error(invalidaccess);
    }

    if ((index->type != integer_type || count->type != integer_type)) {
        declare_error(typecheck);
    }

    i = index->value.integer;

    c = count->value.integer;

    if (i < 0 || c < 0) {
        declare_error(rangecheck);
    }

    switch (ob->type) {
    CaseArrayType:
    CasePackedarrayType:
        if (i + c > (int)ob->value.subarray.length) {
            declare_error(rangecheck);
        }
        if (ispacked_array_corpus(corpus_of(*ob))) {
            struct object   new;
            new = get_packedarray_interval(ob, i, c);
            object_decref(ob);
            *ob = new;
        } else {
            ob->value.subarray.start += i;
            ob->value.subarray.length = c;
        }
        break;
    CaseStringType:
        if (i + c > (int)ob->value.substring.length) {
            declare_error(rangecheck);
        }
        ob->value.substring.start += i;
        ob->value.substring.length = c;
        break;
    default:
        declare_error(typecheck);
    }

    adj_ostack(-2);
    JUMP_OLD;
}


static int
putinterval_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string1;
    register struct object *the_index;
    register struct object *string2;
    int             err;

    /* string1 index string2 => - */

    check_ostackunderflow(3);

    string2 = ee->ostack_ptr - 1;
    the_index = ee->ostack_ptr - 2;
    string1 = ee->ostack_ptr - 3;

    if (the_index->type != integer_type) {
        declare_error(typecheck);
    }

    if (is_array_type(string1->type)) {
      if (!is_array_type(string2->type) && !is_packedarray_type(string2->type)) {
	declare_error(typecheck);
      }
    } else 
      if (!is_string_type(string1->type) || !is_string_type(string2->type)) {
        declare_error(typecheck);
      }

    if (!is_writeable(string1) || !is_readable(string2)) {
        declare_error(invalidaccess);
    }

    err = array_copy(string1, the_index->value.integer, string2);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(string2);
    object_decref(string1);
    adj_ostack(-3);
    JUMP_OLD;
}


static int
copy_prim(ee)
    register struct execution_environment *ee;
{
    /* any1...any2 int => any1...any2 any1...any2 */
    /* array1 array2 => subarray2 */
    /* dict1 dict2 => dict2 */
    /* string1 string2 => substring2 */
    /* packedarray1 array2 => subarray2 */

    check_ostackunderflow(1);

    switch (ee->ostack_ptr[-1].type) {
    case integer_type:{
            register struct object *src;
            register struct object *dst;
            register int    n;

            n = ee->ostack_ptr[-1].value.integer;

            if (n < 0) {
                declare_error(rangecheck);
            }

            if (n == 0) {
                adj_ostack(-1);
                JUMP_OLD;
            }

            check_ostackunderflow(n + 1);

            check_ostackoverflow(n - 1);

            dst = ee->ostack_ptr - 1;
            src = dst - n;

            while (--n >= 0) {
                object_incref(src);
                *dst++ = *src++;
            }

            ee->ostack_ptr = dst;
        } break;
    CaseArrayType:
    case dictionary_type:
    case event_type:
    CaseStringType:{
            register struct object *src;
            register struct object *dst;
            register enum error_type err;

            check_ostackunderflow(2);

            dst = ee->ostack_ptr - 1;
            src = dst - 1;

            if (is_packedarray_type(src->type)) {
		if (!is_array_type(dst->type)) {
                    declare_error(typecheck);
		}
	    }
            else if (get_type(src) != get_type(dst)) {
                declare_error(typecheck);
            }
            if (is_readable(src) == 0 || is_writeable(dst) == 0) {
                declare_error(invalidaccess);
            }
            if (equal_object(src, dst) == 0)
                switch (src->type) {
                CasePackedarrayType:
                CaseArrayType:
                    err = array_copy(dst, 0, src);
                    if (err != no_error_code) {
                        handle_error(ee, err);
                        JUMP_NEW;
                    }
                    dst->value.subarray.length = src->value.subarray.length;
                    break;
                CaseStringType:
                    err = array_copy(dst, 0, src);
                    if (err != no_error_code) {
                        handle_error(ee, err);
                        JUMP_NEW;
                    }
                    dst->value.substring.length = src->value.substring.length;
                    break;
                case dictionary_type:
                    err = dict_corpus_copy(dict_of(*dst), dict_of(*src));
                    if (err != no_error_code) {
                        handle_error(ee, err);
                        JUMP_NEW;
                    }
                    break;
                case event_type:
                    err = event_copy((REF *) dst, (REF *) src);
                    if (err != no_error_code) {
                        handle_error(ee, err);
                        JUMP_NEW;
                    }
                    break;
                }

            object_decref(src);

            *src = *dst;

            ee->ostack_ptr = dst;
        } break;
    default:
        declare_error(typecheck);
    }

    JUMP_OLD;
}

/*

%
% Append arrays, strings, and dicts:  obj1 obj2    =>    obj3
%
/append {       % obj1 obj2  =>  obj3 (concatinates arrays, strings, and dicts)
                % Dicts: second dict over-rides common keys
    1 index length 1 index length add   % obj1 obj2 totalsize
    1 index dup type /dicttype eq {
        pop dict begin
            exch {def}forall {def}forall
            currentdict
        end
    } {
        isarray? {array} {string} ifelse        % a1 a2 A
        dup 4 -1 roll 1 index copy length       % a2 A A l1
        4 -1 roll putinterval
    } ifelse
} ?def


*/


static int
append_prim(ee)
    register struct execution_environment *ee;
{
    /* string1 string2 => string3 */
    /* array1 array2 => array3 */
    /* dict1 dict2 => dict3 */

    register struct object *obj1, *obj2;
    struct object obj3;
    register enum error_type err;
    int len;

    check_ostackunderflow(2);

    obj1 = &ee->ostack_ptr[-2];
    obj2 = &ee->ostack_ptr[-1];

    if (is_readable(obj1) == 0 || is_readable(obj2) == 0) {
	declare_error(invalidaccess);
    }

    switch (obj1->type) {
    CaseStringType: {
	    struct corpus *s1, *s2, *newstring;
	    int len1;

	    if (!is_string_type(obj2->type)) {
		declare_error(typecheck);
	    }

	    len1 = obj1->value.substring.length;
	    len = obj2->value.substring.length + len1;

	    if (new_composite(current_pool, &obj3,
			string_type, len, (char *)NULL) == 0) {
		declare_error(VMerror);
	    }
	    s1 = corpus_of(*obj1);
	    s2 = corpus_of(*obj2);
	    newstring = corpus_of(obj3);

	    xnewscopy((char *)&newstring->corpus.string.chars[0],
		&s1->corpus.string.chars[obj1->value.substring.start],
		len1);
	    xnewscopy((char *)&newstring->corpus.string.chars[len1],
		&s2->corpus.string.chars[obj2->value.substring.start],
		obj2->value.substring.length);

	    obj3.value.substring.length = len;
	} break;

    CasePackedarrayType:
    CaseArrayType: {

	    if (!is_packedarray_type(obj2->type) && !is_array_type(obj2->type)) {
		declare_error(typecheck);
	    }

	    len = obj1->value.subarray.length + obj2->value.subarray.length;

	    if (new_composite(current_pool, &obj3,
			array_type, len, (char *)NULL) == 0) {
		declare_error(VMerror);
	    }

            err = array_copy(&obj3, 0, obj1);
            if (err != no_error_code) {
		object_decref(&obj3);
                handle_error(ee, err);
                JUMP_NEW;
            }

            err = array_copy(&obj3, obj1->value.subarray.length, obj2);
            if (err != no_error_code) {
		object_decref(&obj3);
                handle_error(ee, err);
                JUMP_NEW;
            }
	    obj3.value.subarray.length = len;
	} break;

    case dictionary_type: {
	    DICT *dict1, *dict2, *newdict;
	    struct object key;
	    struct object value;
	    DictEnumState es;

	    if (obj2->type != dictionary_type) {
		declare_error(typecheck);
	    }

	    dict1 = dict_of(*obj1);
	    dict2 = dict_of(*obj2);
	    len = dict1->used + dict2->used;

	    if (new_composite(current_pool, &obj3,
			dictionary_type, len, (char *)NULL) == 0) {
		declare_error(VMerror);
	    }
	    newdict = dict_of(obj3);

	    /*
	     * copy obj1 dictionary onto obj3
	     */
	    err = dict_corpus_copy(newdict, dict1);
	    if (err != no_error_code) {
		object_decref(&obj3);
		handle_error(ee, err);
		JUMP_NEW;
	    }

	    /*
	     * Now iterate all objects in obj2, defining them in obj3
	     */
	    es = DictEnumInit(dict2);
	    while(DictEnumNext(&key, &value, &es)) {
		err=define_object_in_dictionary(key,value,newdict,(ENTITY *)0);
	        if (err != no_error_code) {
		    object_decref(&obj3);
		    handle_error(ee, err);
		    JUMP_NEW;
	        }
		object_incref(&value);
	    }
	} break;

    default:
	declare_error(typecheck);
    }

    object_decref(obj1);
    object_decref(obj2);
    adj_ostack(-1);
    ee->ostack_ptr[-1] = obj3;

    JUMP_OLD;
}


static int
linkedget_prim(ee)
    register struct execution_environment *ee;
{
    struct object *inst;
    struct object *link;
    struct object *key;
    struct object tmp_ob;
    struct object *tmp;
    int link_count;
    struct object *ret;
    DICT *d;
    ENTITY *e;
    DICT *id;
    enum error_type err;
    struct object value;

    /* inst link key => value */

    check_ostackunderflow(3);

    inst = &ee->ostack_ptr[-3];
    link = &ee->ostack_ptr[-2];
    key = &ee->ostack_ptr[-1];

    if (link->type != name_type) {
        declare_error(typecheck);
    }

    if (key->type != name_type) {
        declare_error(typecheck);
    }

    tmp_ob = *inst;
    tmp = &tmp_ob;
    object_incref(tmp);

    link_count = 1000;
    ret = NULL;

    while (link_count-- > 0) {
	if (!is_readable(tmp)) {
            object_decref(tmp);
            declare_error(invalidaccess);
	}

        if (tmp->type == dictionary_type) {
            d = dict_of(*tmp);
            e = NULL;
            id = NULL;
            ret = FindObjectInDict(*key, d);
            if (ret != NULL)
                break;
            ret = FindObjectInDict(*link, d);
        } else {
            if (tmp->type == null_type)
                break;
            d = magicdict_table_of(*tmp);
            if (d == NULL) {
                object_decref(tmp);
                declare_error(typecheck);
            }
            e = entity_addr(*tmp);
            assert(e != NULL);
            id = instancedict_of(e);
            ret = FindObjectInDict(*key, d);
            if (ret == NULL && id != NULL) {
                ret = FindObjectInDict(*key, id);
            }
            if (ret != NULL)
                break;
            ret = FindObjectInDict(*link, d);
            if (ret == NULL && id != NULL) {
                ret = FindObjectInDict(*link, id);
            }
        }

        /* we get here if key wasn't found (ret points to the link) */

        if (ret == NULL) {
            object_decref(tmp);
            declare_error(undefined);
        }

        /* Running a magic variable gives you a counted reference */
        /* that must be decref'd when you are finished with it. */

        if (ret->type == magic_variable_type) {
            err = get_magic_variable(ee, e, ret, &value);
            if (err != no_error_code) {
                object_decref(tmp);
                handle_error(ee, err);
                JUMP_NEW;
            }
            object_decref(tmp);
            *tmp = value;
        } else {
            object_decref(tmp);
            *tmp = *ret;
            object_incref(tmp);
        }

        ret = NULL;
    }

    if (ret == NULL) {
        object_decref(tmp);
        declare_error(undefined);
    }

    if (ret->type == magic_variable_type) {
        err = get_magic_variable(ee, e, ret, &value);
        if (err != no_error_code) {
            object_decref(tmp);
            handle_error(ee, err);
            JUMP_NEW;
        }
    } else {
        object_incref(ret);
        value = *ret;
    }

    object_decref(inst);
    object_decref(tmp);

    adj_ostack(-2);
    ee->ostack_ptr[-1] = value;

    JUMP_OLD;
}


static int
linkedwhere_prim(ee)
    register struct execution_environment *ee;
{
    struct object *inst;
    struct object *link;
    struct object *key;
    struct object tmp_ob;
    struct object *tmp;
    int link_count;
    struct object *ret;
    DICT *d;
    ENTITY *e;
    DICT *id;
    enum error_type err;
    struct object value;

    /* inst link key => inst true */
    /* inst link key => false */

    check_ostackunderflow(3);

    inst = &ee->ostack_ptr[-3];
    link = &ee->ostack_ptr[-2];
    key = &ee->ostack_ptr[-1];

    if (link->type != name_type) {
        declare_error(typecheck);
    }

    if (key->type != name_type) {
        declare_error(typecheck);
    }

    tmp_ob = *inst;
    tmp = &tmp_ob;
    object_incref(tmp);

    link_count = 1000;
    ret = NULL;

    while (link_count-- > 0) {
	if (!is_readable(tmp)) {
            object_decref(tmp);
            declare_error(invalidaccess);
	}

        if (tmp->type == dictionary_type) {
            d = dict_of(*tmp);
            e = NULL;
            id = NULL;
            ret = FindObjectInDict(*key, d);
            if (ret != NULL)
                break;
            ret = FindObjectInDict(*link, d);
        } else {
            if (tmp->type == null_type)
                break;
            d = magicdict_table_of(*tmp);
            if (d == NULL) {
                object_decref(tmp);
                declare_error(typecheck);
            }
            e = entity_addr(*tmp);
            assert(e != NULL);
            id = instancedict_of(e);
            ret = FindObjectInDict(*key, d);
            if (ret == NULL && id != NULL) {
                ret = FindObjectInDict(*key, id);
            }
            if (ret != NULL)
                break;
            ret = FindObjectInDict(*link, d);
            if (ret == NULL && id != NULL) {
                ret = FindObjectInDict(*link, id);
            }
        }

        /* we get here if key wasn't found (ret points to the link) */

        if (ret == NULL) {
            break;
        }

        /* Running a magic variable gives you a counted reference */
        /* that must be decref'd when you are finished with it. */

        if (ret->type == magic_variable_type) {
            err = get_magic_variable(ee, e, ret, &value);
            if (err != no_error_code) {
                object_decref(tmp);
                handle_error(ee, err);
                JUMP_NEW;
            }
            object_decref(tmp);
            *tmp = value;
        } else {
            object_decref(tmp);
            *tmp = *ret;
            object_incref(tmp);
        }

        ret = NULL;
    }

    object_decref(inst);
    if (ret == NULL) {
        object_decref(tmp);
        set_boolean_object(inst, FALSE);
        adj_ostack(-2);
    } else {
        *inst = *tmp;
        set_boolean_object(link, TRUE);
        adj_ostack(-1);
    }

    JUMP_OLD;
}


static int
linkedsend_prim(ee)
    register struct execution_environment *ee;
{
    struct object* key;
    struct object* inst;
    struct object* link;
    struct object tmp_ob;
    struct object* tmp;
    int link_count;
    enum error_type err;
    struct object* bclass;
    struct object* others;
    int lenothers;
    struct object *ret;
    DICT *d;
    ENTITY *e;
    DICT *id;
    struct object value;

    /* key inst link => - */

    check_ostackunderflow(3);

    key = &ee->ostack_ptr[-3];
    inst = &ee->ostack_ptr[-2];
    link = &ee->ostack_ptr[-1];

    if (key->type != name_type) {
        declare_error(typecheck);
    }

    if (link->type != name_type) {
        declare_error(typecheck);
    }

    tmp_ob = *inst;
    tmp = &tmp_ob;
    object_incref(tmp);

    link_count = 1000;
    while (link_count-- > 0) {
        if (!is_dict(tmp)) {
            object_decref(tmp);
            declare_error(typecheck);
        }

	if (!is_readable(tmp)) {
            object_decref(tmp);
            declare_error(invalidaccess);
	}

        err = calculate_send(tmp, &bclass, &others, &lenothers);
        if (err != no_error_code) {
            object_decref(tmp);
            handle_error(ee, err);
            JUMP_NEW;
        }

        /* search for a method */

        err = known_dict(tmp, key);
        if (err != no_error_code && bclass != NULL) {
            err = known_dict(bclass, key);
        }
        while (err != no_error_code && lenothers > 0) {
            err = known_dict(others, key);
            others++;
            lenothers--;
        }

        if (err == no_error_code) {
            adj_ostack(-1);
            object_decref(inst);
            *inst = *tmp;
            estack_p = send_prim;
            estack_cnt = 0;
            JUMP_NEW;
        }

        /* follow the link */

        if (tmp->type == dictionary_type) {
            d = dict_of(*tmp);
            e = NULL;
            id = NULL;
            ret = FindObjectInDict(*link, d);
        } else {
            d = magicdict_table_of(*tmp);
            if (d == NULL) {
                object_decref(tmp);
                declare_error(typecheck);
            }
            e = entity_addr(*tmp);
            assert(e != NULL);
            id = instancedict_of(e);
            ret = FindObjectInDict(*link, d);
            if (ret == NULL && id != NULL) {
                ret = FindObjectInDict(*link, id);
            }
        }

        if (ret == NULL || ret->type == null_type) {
            break;
        }

        /* Running a magic variable gives you a counted reference */
        /* that must be decref'd when you are finished with it. */

        if (ret->type == magic_variable_type) {
            err = get_magic_variable(ee, e, ret, &value);
            if (err != no_error_code) {
                object_decref(tmp);
                handle_error(ee, err);
                JUMP_NEW;
            }
            object_decref(tmp);
            *tmp = value;
        } else {
            object_decref(tmp);
            *tmp = *ret;
            object_incref(tmp);
        }
    }

    object_decref(tmp);
    declare_error(undefined);
}


void
initialize_ps_poly()
{
    define_operator("length", length_prim);    
    define_operator("get", get_prim);    
    define_operator("put", put_prim);    
    define_operator("getinterval", getinterval_prim); 
    define_operator("putinterval", putinterval_prim); 
    define_operator("copy", copy_prim); 
}


void
dno_ps_poly(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("append", append_prim, NeWSPackage); 
    define_package_operator("linkedget", linkedget_prim, NeWSPackage);
    define_package_operator("linkedwhere", linkedwhere_prim, NeWSPackage);
    define_package_operator("linkedsend", linkedsend_prim, NeWSPackage);
}
