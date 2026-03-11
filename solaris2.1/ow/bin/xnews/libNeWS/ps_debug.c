#ident "@(#)ps_debug.c	24.22 92/01/27 LIBNEWS SMI"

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

extern int array_exec_unbind_debug_cont();
extern int packedarray_exec_unbind_debug_cont();


struct proc_bkpt_data *proc_bkpts;
int proc_bkpts_allocated;
int proc_bkpts_used;

struct error_bkpt_data *error_bkpts;
int error_bkpts_allocated;
int error_bkpts_used;


static int
breakpoint_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    if (ee->refcount == 0) {
        declare_error(killprocess);
    }

    ee->process_state = suspended_process;
    STOP;
}


static int
verbose_prim(ee)
    register struct execution_environment *ee;
{
    /* boolean => - */

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type != boolean_type) {
        declare_error(typecheck);
    }

    verbose = ee->ostack_ptr[-1].value.boolean;

    adj_ostack(-1);
    JUMP_OLD;
}


static int
dbxstop_prim(ee)
    register struct execution_environment *ee;
{
    JUMP_OLD;
}


static int
reffinder_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *obj;
    register int hard;
    REF ref;
    PSFILE *psf;
    extern void do_reffinder();

    /* obj => - */
    /* obj bool => - */

    check_ostackunderflow(1);

    obj = &ee->ostack_ptr[-1];

    psf = (PSFILE *) corpus_of(ee->psstdout)->corpus.file.outbuf;

    if (obj->type == boolean_type) {
        check_ostackunderflow(2);
	hard = obj->value.boolean;
        obj = &ee->ostack_ptr[-2];
        adj_ostack(-1);
    } else {
	hard = FALSE;
    }

    /* NOTE: reffinder_prim prints messages rather than declaring errors */

    ref = getref(obj);

    if (entity_has_refcount(ref) == 0) {
        psio_fprintf(psf,
            "RF: Target object not a refcounted type - left on stack.  Good-bye.\n");
        JUMP_OLD;
    } 

    adj_ostack(-1);

    if (refcount_of(ref) == 1) {
	psio_fprintf(psf,
            "RF: No references to object - destroying it.  Good-bye.\n");
        decref(ref);
	JUMP_OLD;
    }

    decref(ref);

    do_reffinder(hard, ref, psf);

    JUMP_OLD;
}


static enum error_type
insert_proc_bkpt(process, proc, start, length, obj)
    register struct object *process;
    register struct object *proc;
    register int start;
    register int length;
    register struct object *obj;
{
    register struct proc_bkpt_data *bkpt;

    if (proc_bkpts_used >= proc_bkpts_allocated) {
        register struct proc_bkpt_data *temp;
        register int n;

        n = proc_bkpts_allocated + 5;

        if (proc_bkpts == NULL) {
            temp = (struct proc_bkpt_data *) palloc(server_pool,
                n * sizeof(struct proc_bkpt_data));
        } else {
            temp = (struct proc_bkpt_data *) prealloc(proc_bkpts,
                n * sizeof(struct proc_bkpt_data));
        }

        if (temp == NULL) {
            return VMerror_error_code;
        }

        proc_bkpts = temp;
        proc_bkpts_allocated = n;
    }

    bkpt = proc_bkpts + proc_bkpts_used;
    proc_bkpts_used++;

    bkpt->process = *process;
    bkpt->process.soft = TRUE;

    bkpt->proc = *proc;
    bkpt->proc.soft = TRUE;

    bkpt->start = start;

    bkpt->length = length;

    bkpt->obj = *obj;
    object_incref(obj);

    object_exec_type_table[array_type] = array_debug_exec;
    object_exec_type_table[array_readonly_type] = array_debug_exec;
    object_exec_type_table[packedarray_type] = packedarray_debug_exec;
    object_exec_type_table[packedarray_readonly_type] = packedarray_debug_exec;

    return no_error_code;
}


static struct proc_bkpt_data *
find_proc_bkpt(process, proc, start, length)
    register struct object *process;
    register struct object *proc;
    register int start;
    register int length;
{
    register struct proc_bkpt_data *bkpt;
    register struct proc_bkpt_data *bkpt_end;

    /*
     * Find a breakpoint that matches process and proc exactly,  
     * and intersects the span described by start and length.
     */

    bkpt = proc_bkpts;
    bkpt_end = bkpt + proc_bkpts_used;
    while (bkpt < bkpt_end) {
        if (equal_object(process, &bkpt->process)) {
            if (equal_object(proc, &bkpt->proc)) {
                if (start == bkpt->start) {
                    return bkpt;
                } else if (start < bkpt->start) {
                    if ((start + length) > bkpt->start) {
                        return bkpt;
                    }
                } else /* if (start > bkpt->start) */ { 
                    if (start < (bkpt->start + bkpt->length)) {
                        return bkpt;
                    }
                }
            }
        }

        bkpt++;
    }

    return NULL;
}


static void
delete_proc_bkpt(bkpt)
    register struct proc_bkpt_data *bkpt;
{
    assert((bkpt >= proc_bkpts)
        && (bkpt < (proc_bkpts + proc_bkpts_used)));

    object_decref(&bkpt->obj);

    xnewscopy((char *) bkpt,(char *) (bkpt+1),
        ((proc_bkpts + proc_bkpts_used) - (bkpt + 1))
            * sizeof(struct proc_bkpt_data));

    proc_bkpts_used--;
    if (proc_bkpts_used == 0) {
        object_exec_type_table[array_type] = array_exec;
        object_exec_type_table[array_readonly_type] = array_exec;
        object_exec_type_table[packedarray_type] = packedarray_exec;
        object_exec_type_table[packedarray_readonly_type] = packedarray_exec;
    }
}


static enum error_type
insert_error_bkpt(process, error, obj)
    register struct object *process;
    register struct object *error;
    register struct object *obj;
{
    register struct error_bkpt_data *bkpt;

    if (error_bkpts_used >= error_bkpts_allocated) {
        register struct error_bkpt_data *temp;
        register int n;

        n = error_bkpts_allocated + 5;

        if (error_bkpts == NULL) {
            temp = (struct error_bkpt_data *) palloc(server_pool,
                n * sizeof(struct error_bkpt_data));
        } else {
            temp = (struct error_bkpt_data *) prealloc(error_bkpts,
                n * sizeof(struct error_bkpt_data));
        }

        if (temp == NULL) {
            return VMerror_error_code;
        }

        error_bkpts = temp;
        error_bkpts_allocated = n;
    }

    bkpt = error_bkpts + error_bkpts_used;
    error_bkpts_used++;

    bkpt->process = *process;
    bkpt->process.soft = TRUE;

    bkpt->error = *error;
    bkpt->error.soft = FALSE;

    bkpt->obj = *obj;
    object_incref(obj);

    return no_error_code;
}


static struct error_bkpt_data *
find_error_bkpt(process, error)
    register struct object *process;
    register struct object *error;
{
    register struct error_bkpt_data *bkpt;
    register struct error_bkpt_data *bkpt_end;

    /*
     * Find a breakpoint that matches process and error exactly.  
     */

    bkpt = error_bkpts;
    bkpt_end = bkpt + error_bkpts_used;
    while (bkpt < bkpt_end) {
        if (equal_object(process, &bkpt->process)) {
            if (equal_object(error, &bkpt->error)) {
                return bkpt;
            }
        }

        bkpt++;
    }

    return NULL;
}


static void
delete_error_bkpt(bkpt)
    register struct error_bkpt_data *bkpt;
{
    assert((bkpt >= error_bkpts)
        && (bkpt < (error_bkpts + error_bkpts_used)));

    object_decref(&bkpt->obj);

    xnewscopy((char *) bkpt, (char *) (bkpt+1),
        ((error_bkpts + error_bkpts_used) - (bkpt + 1))
            * sizeof(struct error_bkpt_data));

    error_bkpts_used--;
}


static void
whack_proc_bkpt_into_process(ee, proc)
    register struct execution_environment *ee;
    register struct object *proc;
{
    register struct estack_ent *e;

    e = ee->estack_base;
    while (e < ee->estack_ptr && e->p != debug_cont) {
        if (is_array_exec_cont(e->p)) {
            if (proc->type == null_type || equal_object(proc, &e->ob1)) {
                e->p = array_exec_unbind_debug_cont;
            }
        } else if (is_packedarray_exec_cont(e->p)) {
            if (proc->type == null_type || equal_object(proc, &e->ob1)) {
                e->p = packedarray_exec_unbind_debug_cont;
            }
        }

        e++;
    }
}


static void
whack_proc_bkpt_into_server(process, proc)
    register struct object *process;
    register struct object *proc;
{
    register struct execution_environment *ee;

    if (process->type != null_type) {
        ee = (struct execution_environment *) entity_addr(*process);
        whack_proc_bkpt_into_process(ee, proc);
    } else {
        for (ee = pq_head(all_processes); ee; ee = pq_next(ee,allq)) {
            whack_proc_bkpt_into_process(ee, proc);
        }
    }
}


static enum error_type
set_proc_bkpt(process, proc, start, length, obj)
    register struct object *process;
    register struct object *proc;
    register int start;
    register int length;
    register struct object *obj;
{
    register struct proc_bkpt_data *bkpt;
    register enum error_type err;

    /* search for this breakpoint in the database */

    bkpt = find_proc_bkpt(process, proc, start, length);

    if (bkpt != NULL) {
        if (start == bkpt->start && length == bkpt->length) {
            object_decref(&bkpt->obj);
            bkpt->obj = *obj;
            object_incref(&bkpt->obj);
            return no_error_code;
        } else {
            return invalidaccess_error_code;
        }
    }

    err = insert_proc_bkpt(process, proc, start, length, obj);
    if (err != no_error_code) {
        return err;
    }

    whack_proc_bkpt_into_server(process, proc);

    return no_error_code;
}


static enum error_type
clr_proc_bkpt(process, proc, start, length)
    register struct object *process;
    register struct object *proc;
    register int start;
    register int length;
{
    register struct proc_bkpt_data *bkpt;
    register enum error_type err;

    /* search for this breakpoint in the database */

    bkpt = find_proc_bkpt(process, proc, start, length);

    if (bkpt != NULL) {
        if (start == bkpt->start && length == bkpt->length) {
            delete_proc_bkpt(bkpt);
            return no_error_code;
        } else {
            return invalidaccess_error_code;
        }
    }

    return no_error_code;
}


static enum error_type
get_proc_bkpt(bkpt, reply)
    register struct proc_bkpt_data *bkpt;
    register struct object *reply;
{
    register struct corpus *c;
    register struct object *p;

    c = new_composite(current_pool, reply, array_type, 5, NULL);

    if (c == NULL) {
        return VMerror_error_code;
    }

    p = c->corpus.array.objects;

    p[0] = bkpt->process;
    object_incref(p+0);

    p[1] = bkpt->proc;
    object_incref(p+1);

    if (bkpt->start >= 0) {
        set_integer_object(p+2, bkpt->start);
    }

    if (bkpt->length <= MAX_ARRAY_LENGTH) {
        set_integer_object(p+3, bkpt->length);
    }

    p[4] = bkpt->obj;
    object_incref(p+4);

    return no_error_code;
}


static enum error_type
get_proc_bkpts(reply)
    register struct object *reply;
{
    register struct corpus *c;
    register struct object *p;
    register struct proc_bkpt_data *bkpt;
    register struct proc_bkpt_data *bkpt_end;
    register enum error_type err;

    c = new_composite(current_pool, reply, array_type, proc_bkpts_used, NULL);

    if (c == NULL) {
        return VMerror_error_code;
    }

    p = c->corpus.array.objects;
    bkpt = proc_bkpts;
    bkpt_end = proc_bkpts + proc_bkpts_used;
    while (bkpt < bkpt_end) {
        err = get_proc_bkpt(bkpt, p);

        if (err != no_error_code) {
            object_decref(reply);
            clear_object(reply);
            return err;
        }

        p++;
        bkpt++;
    }

    return no_error_code;
}


int
has_proc_bkpt(ee, proc)
    register struct execution_environment *ee;
    register struct object *proc;
{
    struct object process;
    register int start;
    register int length;
    register struct proc_bkpt_data *bkpt;

    if (proc_bkpts_used == 0 || ee->debug_disable)
        return FALSE;

    set_typed_entity_object(&process, ee->type, ee);
    process.soft = TRUE;

    start = -1;
    length = proc->value.subarray.length + 1;

    bkpt = find_proc_bkpt(&process, proc, start, length);

    if (bkpt == NULL) {
        struct object null_obj;

        clear_object(&null_obj);

        bkpt = find_proc_bkpt(&process, &null_obj, start, length);

        if (bkpt == NULL) {

            bkpt = find_proc_bkpt(&null_obj, proc, start, length);

            if (bkpt == NULL) {
                bkpt = find_proc_bkpt(&null_obj, &null_obj, start, length);
            }
        }
    }

    if (bkpt != NULL) {
        return TRUE;
    }

    return FALSE;
}


int
match_proc_bkpt(ee, proc, pos, obj)
    register struct execution_environment *ee;
    register struct object *proc;
    register int pos;
    register struct object *obj;
{
    struct object process;
    register struct proc_bkpt_data *bkpt;

    if (proc_bkpts_used == 0 || ee->debug_disable) {
        return FALSE;
    }

    set_typed_entity_object(&process, ee->type, ee);
    process.soft = TRUE;

    bkpt = find_proc_bkpt(&process, proc, pos, 1);

    if (bkpt == NULL) {
        struct object null_obj;

        clear_object(&null_obj);

        bkpt = find_proc_bkpt(&process, &null_obj, pos, 1);

        if (bkpt == NULL) {

            bkpt = find_proc_bkpt(&null_obj, proc, pos, 1);

            if (bkpt == NULL) {
                bkpt = find_proc_bkpt(&null_obj, &null_obj, pos, 1);
            }
        }
    }

    if (bkpt != NULL && bkpt->obj.type != null_type) {
        *obj = bkpt->obj;
        return TRUE;
    }

    return FALSE;
}


static enum error_type
set_error_bkpt(process, error, obj)
    register struct object *process;
    register struct object *error;
    register struct object *obj;
{
    register struct error_bkpt_data *bkpt;
    register enum error_type err;

    /* search for this breakpoint in the database */

    bkpt = find_error_bkpt(process, error);

    if (bkpt != NULL) {
        object_decref(&bkpt->obj);
        bkpt->obj = *obj;
        object_incref(&bkpt->obj);
        return no_error_code;
    }

    err = insert_error_bkpt(process, error, obj);
    if (err != no_error_code) {
        return err;
    }

    return no_error_code;
}


static enum error_type
clr_error_bkpt(process, error)
    register struct object *process;
    register struct object *error;
{
    register struct error_bkpt_data *bkpt;
    register enum error_type err;

    /* search for this breakpoint in the database */

    bkpt = find_error_bkpt(process, error);

    if (bkpt != NULL) {
        delete_error_bkpt(bkpt);
        return no_error_code;
    }

    return no_error_code;
}


static enum error_type
get_error_bkpt(bkpt, reply)
    register struct error_bkpt_data *bkpt;
    register struct object *reply;
{
    register struct corpus *c;
    register struct object *p;

    c = new_composite(current_pool, reply, array_type, 3, NULL);

    if (c == NULL) {
        return VMerror_error_code;
    }

    p = c->corpus.array.objects;

    p[0] = bkpt->process;
    object_incref(p+0);

    p[1] = bkpt->error;

    p[2] = bkpt->obj;
    object_incref(p+2);

    return no_error_code;
}


static enum error_type
get_error_bkpts(reply)
    register struct object *reply;
{
    register struct corpus *c;
    register struct object *p;
    register struct error_bkpt_data *bkpt;
    register struct error_bkpt_data *bkpt_end;
    register enum error_type err;

    c = new_composite(current_pool, reply, array_type, error_bkpts_used, NULL);

    if (c == NULL) {
        return VMerror_error_code;
    }

    p = c->corpus.array.objects;
    bkpt = error_bkpts;
    bkpt_end = error_bkpts + error_bkpts_used;
    while (bkpt < bkpt_end) {
        err = get_error_bkpt(bkpt, p);

        if (err != no_error_code) {
            object_decref(reply);
            clear_object(reply);
            return err;
        }

        p++;
        bkpt++;
    }

    return no_error_code;
}


int
match_error_bkpt(ee, error, obj)
    register struct execution_environment *ee;
    register struct object *error;
    register struct object *obj;
{
    struct object process;
    register struct error_bkpt_data *bkpt;

    if (error_bkpts_used == 0 || ee->debug_disable) {
        return FALSE;
    }

    set_typed_entity_object(&process, ee->type, ee);
    process.soft = TRUE;

    bkpt = find_error_bkpt(&process, error);

    if (bkpt == NULL) {
        struct object null_obj;

        clear_object(&null_obj);

        bkpt = find_error_bkpt(&process, &null_obj);

        if (bkpt == NULL) {

            bkpt = find_error_bkpt(&null_obj, error);

            if (bkpt == NULL) {
                bkpt = find_error_bkpt(&null_obj, &null_obj);
            }
        }
    }

    if (bkpt != NULL && bkpt->obj.type != null_type) {
        *obj = bkpt->obj;
        return TRUE;
    }

    return FALSE;
}


void
disable_breakpoints(ee)
    register struct execution_environment *ee;
{
    ee->debug_disable = TRUE;
}


void
enable_breakpoints(ee)
    register struct execution_environment *ee;
{
    ee->debug_disable = FALSE;
}


void
copy_breakpoints(from_ee, to_ee)
    register struct execution_environment *from_ee;
    register struct execution_environment *to_ee;
{
    register int i;
    struct object to;
    struct object from;
    struct object proc;
    struct object error;
    struct object obj;
    register enum error_type err;

    set_typed_entity_object(&from, from_ee->type, from_ee);
    from.soft = TRUE;

    set_typed_entity_object(&to, to_ee->type, to_ee);
    to.soft = TRUE;

    /* copy proc breakpoints */

    for (i = 0; i < proc_bkpts_used; i++) {
        if (proc_bkpts[i].process.entity == from.entity) {
            proc = proc_bkpts[i].proc;
            obj = proc_bkpts[i].obj;

            err = insert_proc_bkpt(&to, &proc,
                proc_bkpts[i].start, proc_bkpts[i].length, &obj);

            if (err != no_error_code)
                break;
        }
    }

    /* copy error breakpoints */

    for (i = 0; i < error_bkpts_used; i++) {
        if (error_bkpts[i].process.entity == from.entity) {
            error = error_bkpts[i].error;
            obj = error_bkpts[i].obj;

            err = insert_error_bkpt(&to, &error, &obj);

            if (err != no_error_code)
                break;
        }
    }
}


void
clear_process_breakpoint(process)
    register struct object *process;
{
    register int i;

    /* clear proc breakpoints for this process */

    i = 0;
    while (i < proc_bkpts_used) {
        if (process->entity == proc_bkpts[i].process.entity) {
            delete_proc_bkpt(proc_bkpts + i);
            i = 0;
        } else {
            i++;
        }
    }

    /* clear error breakpoints for this process */

    i = 0;
    while (i < error_bkpts_used) {
        if (process->entity == error_bkpts[i].process.entity) {
            delete_error_bkpt(error_bkpts + i);
            i = 0;
        } else {
            i++;
        }
    }
}


void
clear_array_breakpoint(array)
    register struct object *array;
{
    register int i;

    /* clear proc breakpoints for any process */

    i = 0;
    while (i < proc_bkpts_used) {
        if (array->entity == proc_bkpts[i].proc.entity) {
            delete_proc_bkpt(proc_bkpts + i);
            i = 0;
        } else {
            i++;
        }
    }
}

static int
setbreakpoint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct object *proc;
    register struct object *start;
    register struct object *length;
    register struct object *obj;
    register enum error_type err;
    register int starti;
    register int lengthi;

    /* process proc start length obj => - */

    check_ostackunderflow(5);

    process = &ee->ostack_ptr[-5];
    proc = &ee->ostack_ptr[-4];
    start = &ee->ostack_ptr[-3];
    length = &ee->ostack_ptr[-2];
    obj = &ee->ostack_ptr[-1];

    if (process->type != process_type && process->type != null_type) {
        declare_error(typecheck);
    }

    if (!is_array_type(proc->type)
            && !is_packedarray_type(proc->type)
                && proc->type != null_type) {
        declare_error(typecheck);
    }

    if (start->type == integer_type) {
        starti = start->value.integer;
        if (starti < 0) {
            declare_error(rangecheck);
        }
    } else if (start->type == null_type) {
        starti = -1;
    } else {
        declare_error(typecheck);
    }

    if (length->type == integer_type) {
        lengthi = length->value.integer;
        if (lengthi < 1) {
            declare_error(rangecheck);
        }
    } else if (length->type == null_type) {
        lengthi = MAX_ARRAY_LENGTH + 1;
    } else {
        declare_error(typecheck);
    }

    err = set_proc_bkpt(process, proc, starti, lengthi, obj);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(process);
    object_decref(proc);
    object_decref(obj);
    adj_ostack(-5);
    JUMP_OLD;
}


static int
clearbreakpoint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct object *proc;
    register struct object *start;
    register struct object *length;
    register enum error_type err;
    register int starti;
    register int lengthi;

    /* process proc start length => - */

    check_ostackunderflow(4);

    process = &ee->ostack_ptr[-4];
    proc = &ee->ostack_ptr[-3];
    start = &ee->ostack_ptr[-2];
    length = &ee->ostack_ptr[-1];

    if (process->type != process_type && process->type != null_type) {
        declare_error(typecheck);
    }

    if (!is_array_type(proc->type)
            && !is_packedarray_type(proc->type)
                && proc->type != null_type) {
        declare_error(typecheck);
    }

    if (start->type == integer_type) {
        starti = start->value.integer;
        if (starti < 0) {
            declare_error(rangecheck);
        }
    } else if (start->type == null_type) {
        starti = -1;
    } else {
        declare_error(typecheck);
    }

    if (length->type == integer_type) {
        lengthi = length->value.integer;
        if (lengthi < 1) {
            declare_error(rangecheck);
        }
    } else if (length->type == null_type) {
        lengthi = MAX_ARRAY_LENGTH + 1;
    } else {
        declare_error(typecheck);
    }

    err = clr_proc_bkpt(process, proc, starti, lengthi);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(process);
    object_decref(proc);
    adj_ostack(-4);
    JUMP_OLD;
}


static int
getbreakpoints_prim(ee)
    register struct execution_environment *ee;
{
    register enum error_type err;

    /* - => [[breakpoint] ...] */

    check_ostackoverflow(1);

    err = get_proc_bkpts(ee->ostack_ptr);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
setdebugger_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *flag;

    /* boolean => - */

    check_ostackunderflow(1);

    flag = &ee->ostack_ptr[-1];

    if (flag->type != boolean_type) {
        declare_error(typecheck);
    }

    if (flag->value.boolean) {
        ee->is_debugger = TRUE;
    } else {
        ee->is_debugger = FALSE;
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
getdebugger_prim(ee)
    register struct execution_environment *ee;
{
    /* - => boolean */

    check_ostackoverflow(1);
    set_boolean_object(ee->ostack_ptr, ee->is_debugger);
    adj_ostack(1);
    JUMP_OLD;
}


static int
seterrorbreakpoint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct object *error;
    register struct object *object;
    register enum error_type err;

    /* process error object => - */

    check_ostackunderflow(3);

    process = &ee->ostack_ptr[-3];
    error = &ee->ostack_ptr[-2];
    object = &ee->ostack_ptr[-1];

    if (process->type != process_type && process->type != null_type) {
        declare_error(typecheck);
    }

    if (error->type != name_type && error->type != null_type) {
        declare_error(typecheck);
    }

    err = set_error_bkpt(process, error, object);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(process);
    object_decref(object);
    adj_ostack(-3);
    JUMP_OLD;
}


static int
clearerrorbreakpoint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct object *error;
    register enum error_type err;

    /* process error => - */

    check_ostackunderflow(2);

    process = &ee->ostack_ptr[-2];
    error = &ee->ostack_ptr[-1];

    if (process->type != process_type && process->type != null_type) {
        declare_error(typecheck);
    }

    if (error->type != name_type && error->type != null_type) {
        declare_error(typecheck);
    }

    err = clr_error_bkpt(process, error);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(process);
    adj_ostack(-2);
    JUMP_OLD;
}


static int
geterrorbreakpoints_prim(ee)
    register struct execution_environment *ee;
{
    register enum error_type err;

    /* - => [ ... ] */

    check_ostackoverflow(1);

    err = get_error_bkpts(ee->ostack_ptr);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    adj_ostack(1);
    JUMP_OLD;
}


int
debug_cont(ee) /* - */
    register struct execution_environment *ee;
{
    assert(estack_cnt == 1);

    ee->bindoverride = estack_ob1.value.boolean;

    enable_breakpoints(ee);

    JUMP_OLD;
}

bypass_handler(ee)
    register struct execution_environment *ee;
{
  check_estackoverflow(2);

  assert(estack_ob1.value.def->real_function != bypass_handler);

  if (ee->debug_disable == FALSE) {
    struct object execee;

    disable_breakpoints(ee);
    execee = estack_ob1.value.def->breakpoint_bypass;

    estack_p = debug_cont;
    set_boolean_object(&estack_ob1, ee->bindoverride);
    estack_cnt = 1;

    ee->bindoverride = FALSE;

    adj_estack(1);

    estack_p = object_exec;
    estack_ob1 = execee;
    object_incref(&execee);
    estack_cnt = 1;

  } else 
    estack_p = estack_ob1.value.def->real_function;

  JUMP_NEW;
}

void
setup_bypass(ee)
    register struct execution_environment *ee;
{
  DictEnumState *es;
  register DICT *d;
  struct object key, value;

  assert(ee->override_dict.type != null_type);

  es = (void *) palloc(ee->private_pool, sizeof(DictEnumState));
  *es = DictEnumInit(dict_of(ee->override_dict));

  while (DictEnumNext(&key, &value, es)) {
    if (key.type == operator_type) {
      assert (key.value.def->function != bypass_handler);
      key.value.def->real_function = key.value.def->function;
      key.value.def->function = bypass_handler;
      key.value.def->breakpoint_bypass = value;
      object_incref(&value);
    }
  }
  pfree(es);
}

void
cleanup_bypass(ee)
    register struct execution_environment *ee;
{
  extern struct operator_def operator_defs[];
  int i;

  for (i=0; i < MAX_OPERATOR_DEFS; i++) {
    if (operator_defs[i].breakpoint_bypass.type != null_type) {
      operator_defs[i].function = operator_defs[i].real_function;
      object_decref(&operator_defs[i].breakpoint_bypass);
      clear_object(&operator_defs[i].breakpoint_bypass);
    }
  }
}

void
initialize_ps_debug()
{
    define_debug_operator("verbose", verbose_prim);
    define_debug_operator("dbxstop", dbxstop_prim);

    define_debug_operator("reffinder", reffinder_prim);

    define_debug_operator("breakpoint", breakpoint_prim);

    define_debug_operator("setbreakpoint", setbreakpoint_prim);
    define_debug_operator("clearbreakpoint", clearbreakpoint_prim);
    define_debug_operator("getbreakpoints", getbreakpoints_prim);

    define_debug_operator("setdebugger", setdebugger_prim);
    define_debug_operator("getdebugger", getdebugger_prim);

    define_debug_operator("seterrorbreakpoint", seterrorbreakpoint_prim);
    define_debug_operator("clearerrorbreakpoint", clearerrorbreakpoint_prim);
    define_debug_operator("geterrorbreakpoints", geterrorbreakpoints_prim);

    define_debug_operator(".debug_cont", debug_cont);
    define_debug_operator(".bypass_handler", bypass_handler);

    proc_bkpts = NULL;
    proc_bkpts_allocated = 0;
    proc_bkpts_used = 0;

    error_bkpts = NULL;
    error_bkpts_allocated = 0;
    error_bkpts_used = 0;
}
