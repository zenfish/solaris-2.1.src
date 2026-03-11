#ident "@(#)ps_send.c	24.43 92/01/27 LIBNEWS SMI"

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

struct object ParentDictArray;
struct object ClassName;

#define the_dict(_obj) (((_obj)->type != dictionary_type) ? \
                        instancedict_of(entity_addr(*(_obj))) : \
                        dict_of(*(_obj)))


enum error_type
complete_send(ee)
    struct execution_environment *ee;
{
    struct dstack_ent *ptr;
    int len;
    int ctxlen;

    /* remove current send context */

    if (ee->dstack_send > 0) {
        ptr = ee->dstack_base + ee->dstack_send;

        while (ee->dstack_ptr > ptr) {
            adj_dstack(-1);
            decref(ee->dstack_ptr->dict);
        }

        ee->dstack_send = 0;
        ee->dstack_lock = ee->dstack_userdict - ee->dstack_base;
    }

    /* restore previous send context */

    if (estack_cnt == 3) {
        assert(estack_ob1.type == obptr_type);
        assert(estack_ob2.type == integer_type);
        assert(estack_ob3.type == integer_type);

        ptr = estack_ob1.value.obptr;
        len = estack_ob2.value.integer;
        ctxlen = estack_ob3.value.integer;
        estack_cnt = 0;

        if ((ee->dstack_ptr + len) > ee->dstack_limit) {
            if (grow_dstack(ee, len)) {
                pfree(ptr);
                return dictstackoverflow_error_code;
            }
        }

        xnewscopy(ee->dstack_ptr, ptr, len * sizeof(struct dstack_ent));
        pfree(ptr);

        ee->dstack_send = ee->dstack_ptr - ee->dstack_base;
        ee->dstack_lock = ee->dstack_send + ctxlen;
        adj_dstack(len);
    } else {
        assert(estack_cnt == 0);
    }

    return no_error_code;
}


int
send_cont(ee)
    struct execution_environment *ee;
{
    enum error_type err;

    err = complete_send(ee);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    JUMP_OLD;
}


enum error_type
calculate_send(target, bclass, others, lenothers)
    struct object *target;
    struct object **bclass;
    struct object **others;
    int *lenothers;
{
    DICT *d;
    struct object *pda;
    int len;
    struct object *ptr;

    *bclass = NULL;
    *others = NULL;
    *lenothers = 0;

    d = the_dict(target);
    if (d != NULL)
        pda = FindObjectInDict(ParentDictArray, d);
    else
        pda = NULL;

    if (pda != NULL) {
        if (is_dict(pda)) {
            if (!is_readable(pda)) {
                return invalidaccess_error_code;
            }

            *bclass = pda;

            d = the_dict(pda);
            if (d == NULL)
                return typecheck_error_code;

            pda = FindObjectInDict(ParentDictArray, d);
        }
    }

    if (pda != NULL) {
        if (!is_array_type(pda->type)) {
            return typecheck_error_code;
        }

        if (!is_readable(pda)) {
            return invalidaccess_error_code;
        }

        ptr = corpus_of(*pda)->corpus.array.objects
            + pda->value.subarray.start;

        len = pda->value.subarray.length;

        *others = ptr;
        *lenothers = len;

        while (len--) {
            if (!is_dict(ptr)) {
                return typecheck_error_code;
            }

            if (!is_readable(ptr)) {
                return invalidaccess_error_code;
            }

            ptr++;
        }
    }

    return no_error_code;
}


int
send_prim(ee)
    struct execution_environment *ee;
{
    struct object *target;
    struct object *method;
    struct object *bclass;
    struct object *others;
    int lenothers;
    int dstack_needed;
    struct dstack_ent *dptr;
    struct object *ptr;
    int len;
    enum error_type err;

    check_ostackunderflow(2);
    check_estackoverflow(2);

    target = ee->ostack_ptr - 1;
    method = ee->ostack_ptr - 2;

    if (!is_dict(target)) {
        declare_error(typecheck);
    }

    if (!is_readable(target)) {
        declare_error(invalidaccess);
    }

    /* We have to build a new send context */

    err = calculate_send(target, &bclass, &others, &lenothers);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    dstack_needed = 1;
    if (bclass != NULL)
        dstack_needed++;
    dstack_needed += lenothers;

    /* remove old send context */

    if (ee->dstack_send > 0) {
        len = (ee->dstack_ptr - ee->dstack_base) - ee->dstack_send;

        if (dstack_needed > len) {
            check_dstackoverflow(dstack_needed - len);
        }

        estack_ob1.type = obptr_type;
        estack_ob1.value.obptr =
            palloc(current_pool, len * sizeof(struct dstack_ent));

        if (estack_ob1.value.obptr == NULL) {
            declare_error(VMerror);
        }

        xnewscopy(estack_ob1.value.obptr, ee->dstack_base + ee->dstack_send,
            len * sizeof(struct dstack_ent));

        set_integer_object(&estack_ob2, len);
        set_integer_object(&estack_ob3, ee->dstack_lock - ee->dstack_send);

        adj_dstack(-len);

        estack_cnt = 3;
    } else {
        check_dstackoverflow(dstack_needed);
        ee->dstack_send = ee->dstack_ptr - ee->dstack_base;
        estack_cnt = 0;
    }

    estack_p = send_cont;

    if (others != NULL) {
        ptr = others;
        len = lenothers;

        while (len--) {
            ee->dstack_ptr->dict = getref(ptr);
            incref(ee->dstack_ptr->dict);
            ptr++;
            adj_dstack(1);
        }
    }

    if (bclass != NULL) {
        ee->dstack_ptr->dict = getref(bclass);
        incref(ee->dstack_ptr->dict);
        adj_dstack(1);
    }

    ee->dstack_ptr->dict = getref(target);
    /* incref(ee->dstack_ptr->dict); */ /* ref transferred from stack */
    adj_dstack(1);

    assert(ee->dstack_ptr <= ee->dstack_limit);

    ee->dstack_lock = ee->dstack_ptr - ee->dstack_base;

    /* The send context has been set up, now we execute method */

    adj_ostack(-2);
    method->executable = TRUE;

    OBJECT_EXEC(method, TRUE, TRUE, FALSE);
}


static int
self_prim(ee)
    struct execution_environment *ee;
{
    check_ostackoverflow(1);

    if (ee->dstack_send > 0) {
        set_object_from_ref(ee->ostack_ptr,
            ee->dstack_base[ee->dstack_lock-1].dict);
    } else {
        declare_error(undefinedresult);
    }

    object_incref(ee->ostack_ptr);
    adj_ostack(1);
  
    JUMP_OLD;
}


static int
supersend_prim(ee)
    struct execution_environment *ee;
{
    struct object *target;
    struct object *method;
    struct object *obj;
    struct dstack_ent *cur;
    struct dstack_ent *bottom;
    DICT *d;

    check_ostackunderflow(2);

    if (ee->dstack_send == 0) {
        declare_error(undefinedresult);
    }

    target = ee->ostack_ptr - 1;
    method = ee->ostack_ptr - 2;

    if (is_dict(target) == 0) {
        declare_error(typecheck);
    }

    if (method->type != name_type) {
        declare_error(typecheck);
    }

    /* locate target in the send context */

    cur = ee->dstack_base + ee->dstack_lock - 1;
    bottom = ee->dstack_base + ee->dstack_send;

    while (cur >= bottom) {
        if (equal_ref(cur->dict, getref(target)))
            break;
        cur--;
    }

    if (cur < bottom) {
        declare_error(typecheck);
    }

    cur--;

    /* locate the object to execute */

    obj = NULL;

    while (cur >= ee->dstack_base) {
        d = the_dict(&cur->dict);
        if (d != NULL) {
            obj = FindObjectInDict(method, d);
            if (obj != NULL)
                break;
        }
        cur--;
    }

    if (obj == NULL) {
        declare_error(undefined);
    }

    /* execute the object */

    object_decref(target);
    adj_ostack(-2);

    OBJECT_EXEC(obj, FALSE, 0, FALSE);
}


static int
clearsendcontexts_prim(ee)
    struct execution_environment *ee;
{
    struct dstack_ent *ptr;
    int len;
    struct estack_ent *old_es;
    struct estack_ent *new_es;
    struct estack_ent *top_es;

    if (ee->dstack_send == 0) {
        JUMP_OLD;
    }

    /* clean up dictstack */

    ptr = ee->dstack_base + ee->dstack_send;

    while (ee->dstack_ptr > ptr)  {
        adj_dstack(-1);
        decref(ee->dstack_ptr->dict);
    }

    ee->dstack_send = 0;
    ee->dstack_lock = ee->dstack_userdict - ee->dstack_base;

    /* clean up execstack */

    new_es = old_es = ee->estack_base;
    top_es = ee->estack_ptr;

    while (old_es <= top_es) {
        if (old_es->p == send_cont) {
            if (old_es->cnt == 3) {
                assert(old_es->ob1.type == obptr_type);
                assert(old_es->ob2.type == integer_type);
                assert(old_es->ob3.type == integer_type);

                ptr = old_es->ob1.value.obptr;
                len = old_es->ob2.value.integer;

                while (len-- > 0) {
                    decref(ptr->dict);
                    ptr++;
                }

                pfree(old_es->ob1.value.obptr);
                old_es->cnt = 0;
            }
        } else {
            *new_es = *old_es;
            new_es++;
        }

        old_es++;
    }

    ee->estack_ptr = new_es - 1;

    JUMP_OLD;
}


void
send_decode(src, dst)
    struct estack_ent *src;
    struct object *dst;
{
    assert(src->cnt == 3 || src->cnt == 0);

    if (src->cnt == 3) {
        int len;
        struct dstack_ent *dseptr;
        struct corpus *array_corp;
        struct object *objptr;

        assert(src->ob1.type == obptr_type);
        assert(src->ob2.type == integer_type);
        assert(src->ob3.type == integer_type);

        dseptr = src->ob1.value.obptr;
        len = src->ob2.value.integer;

        array_corp = new_composite(current_pool, &dst[1], 
            array_type, len, (char *)NULL);

        if (array_corp == NULL)
            return;

        objptr = array_corp->corpus.array.objects;

        while (len-- > 0) {
            set_object_from_ref(objptr, dseptr->dict);
            incref(dseptr->dict);
            dseptr++;
            objptr++;
        }
    }
}


void
initialize_ps_send()
{
    ParentDictArray = new_name_from_str("ParentDictArray");
    ClassName = new_name_from_str("ClassName");
}


void
dno_ps_send(NeWSPackage)
    DICT *NeWSPackage;
{

    define_package_operator("send", send_prim, NeWSPackage);
    define_package_operator("self", self_prim, NeWSPackage);
    define_package_operator("supersend", supersend_prim, NeWSPackage);
    define_package_operator("clearsendcontexts",
        clearsendcontexts_prim, NeWSPackage);

    define_debug_operator(".send_cont", send_cont);
}
