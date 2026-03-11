#ident "@(#)processes.c	24.36 92/01/27 LIBNUCLEUS SMI"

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
#include <NeWS/input.h>
#include <nucleus/account.h>
#include <nucleus/canvas.h>

#define DEFAULT_TIMEOUT 15	/* seconds */

extern void pathforallvec_cleanup();
extern enum error_type complete_send();
extern void unblockinputqueue();
extern REF cs_theemptycanvas();

extern unsigned core_family;
extern char **environ;

struct pq_header all_processes;	/* all procs in the system */
int process_population;	/* count of all non-zombie procs in the system */

struct execution_environment
               *current_process; /* The currently executing process. */
Pool           *current_pool;    /* The current pool for all allocations. */
REF             current_vm;      /* The vm object for current_pool. */
struct saveset *current_savelog; /* The savelog if we have an active save */

static struct object ProcessDied_keyword;
struct object default_process_name;

/*
 * Some scribble bits. Make sure the nibble reflects the whole word version.
 */
#define SCRIBBLE	0xf6f6f6f6	/* Should produce invalid type */
#define NIBBLESCRIBBLE	0xf6		/* Should produce invalid type */

#ifdef DEBUG
    int		stackoverflow_debug_flag = 1;
#else
#define		stackoverflow_debug_flag 0
#endif


struct execution_environment *
create_process()
{
    register struct execution_environment *ee;
    REF gcref;
    REF tmp_ref;

    tmp_ref = pnew(NO_POOL, process_type, 0);
    ee = (struct execution_environment *) entity_addr(tmp_ref);

    ee->process_name = default_process_name;
    object_incref(&ee->process_name);

    /* clear_object(&ee->terminal_value); */

    assign_ref(ee->psstdout, stdout_file);
    incref(ee->psstdout);

    assign_ref(ee->psstderr, stderr_file);
    incref(ee->psstderr);
 
    ee->privatevm = ee->currentvm = current_vm;
    incref(ee->currentvm);
    incref(ee->privatevm);

    /* zero_ref(ee->errordict); */
    /* zero_ref(ee->dollar_error); */
    /* zero_ref(ee->override_dict); */

    gcref = pnew(NO_POOL, cs_gc_type, 0);
    if (is_ref_zero(gcref)) {
        /* REMIND: handle memory exhaustion */
        assert(FALSE);
        return NULL;
    }
    ee->gontext = cs_newcontext(gcref, cs_theemptycanvas());

    /* zero_ref(ee->interests); */
    /* zero_ref(ee->eq_head); */
    /* ee->eq_tail = NULL; */
    ee->private_pool = current_pool;
    /* ee->allq.next = NULL; */
    /* ee->allq.prev = NULL; */
    /* ee->nextq.next = NULL; */
    /* ee->nextq.prev = NULL; */
    ee->pgnext = ee;
    ee->pgprev = ee;
    /* pq_clear(ee->process_waitq); */
    /* ee->savelog = NULL; */
    /* ee->error_detail = NULL; */
    /* ee->ps = NULL; */

    /* Create Operand Stack */
    ee->ostack_base = (struct object *)
	palloc(NO_POOL, NEW_STACK_SIZE * sizeof(struct object));
    if (ee->ostack_base == NULL) {
        /* REMIND: handle memory exhaustion */
        assert(FALSE);
        return NULL;
    }
    MA_create(interpreter_family, ostack_data,
	      NEW_STACK_SIZE * sizeof(struct object));
    ee->ostack_ptr = ee->ostack_base;
    ee->ostack_limit = ee->ostack_base + NEW_STACK_SIZE;

    /* Create Execution Stack */
    ee->estack_base = (struct estack_ent *)
	palloc(NO_POOL, NEW_ESTACK_SIZE * sizeof(struct estack_ent));
    if (ee->estack_base == NULL) {
        /* REMIND: handle memory exhaustion */
        assert(FALSE);
        return NULL;
    }
    MA_create(interpreter_family, estack_data,
	      NEW_ESTACK_SIZE * sizeof (struct estack_ent));
    ee->estack_ptr = ee->estack_base;
    ee->estack_limit = ee->estack_base + NEW_ESTACK_SIZE;

    estack_p = end_exec;
    estack_cnt = 0;
    adj_estack(1);

    /* Create Dictionary Stack */
    ee->dstack_base = (struct dstack_ent *)
	palloc(NO_POOL, NEW_DSTACK_SIZE * sizeof(struct dstack_ent));
    if (ee->dstack_base == NULL) {
        /* REMIND: handle memory exhaustion */
        assert(FALSE);
        return NULL;
    }
    MA_create(interpreter_family, dstack_data,
	      NEW_DSTACK_SIZE * sizeof(struct dstack_ent));
    ee->dstack_userdict = ee->dstack_base + 1;
    ee->dstack_ptr = ee->dstack_base;
    ee->dstack_limit = ee->dstack_base + NEW_DSTACK_SIZE;

    assign_ref(ee->dstack_ptr->dict, system_dictionary);
    incref(ee->dstack_ptr->dict);
    adj_dstack(1);

    ee->dstack_lock = 1; /* cannot pop off the systemdict ever */
    /* ee->dstack_send = 0; */
    /* ee->supersend_end = 0; */

    ee->priority = user_priority;
    ee->process_state = suspended_process;
    /* ee->detail_desired = 0; */
    /* ee->autoload = 0; */
    ee->timeout = DEFAULT_TIMEOUT;
    ee->random_seed[0] = currentTime.fsec >> 16;
    ee->random_seed[1] = currentTime.fsec;
    ee->random_seed[2] = (int) ee;
    /* ee->xcid = 0; */

    /* ee->error_code = no_error_code; */

    /* ee->autobind = FALSE; */
    /* ee->bindoverride = FALSE; */
    /* ee->compat_input_dist = FALSE; */
    /* ee->debug_disable = FALSE; */
    /* ee->events_awaken_me = FALSE; */
    /* ee->is_debugger = FALSE; */
    /* ee->packedarrays = FALSE; */
    /* ee->timedout = FALSE; */

    if (verbose)
	osi_server_message(MESSAGE_INFO, "Created process %o\n", ee);

    pq_insert_tail(all_processes,ee,allq);
    process_population++;

    return ee;
}


int
grow_ostack(ee, n)
    register struct execution_environment *ee;
    register int n;
{
    register int old;
    register int top;
    register int new;
    register struct object *ns;

    assert(ee->ostack_base <= ee->ostack_ptr);
    assert(ee->ostack_ptr <= ee->ostack_limit);
    assert(0 <= n);
    assert(n <= MAX_STACK_SIZE);

    old = ee->ostack_limit - ee->ostack_base;
    top = ee->ostack_ptr - ee->ostack_base;
    new = top + n;

    if (new >= MAX_STACK_SIZE)
        return TRUE;

    new = (new * 3) >> 1;

    if (new > MAX_STACK_SIZE)
        new = MAX_STACK_SIZE;

    assert(0 <= top);
    assert(top <= old);
    assert(new <= MAX_STACK_SIZE);

    if (stackoverflow_debug_flag) {
        ns = (struct object *)
			palloc(ee->private_pool, new * sizeof(struct object));
	if (ns == NULL)
	    return TRUE;
	xnewscopy((char *)ns,(char *)ee->ostack_base, top * sizeof(struct object));
	memset((char *)ee->ostack_base,NIBBLESCRIBBLE,old*sizeof(struct object));
    } else {
        ns = (struct object *) prealloc(ee->ostack_base,
            new * sizeof(struct object));
        if (ns == NULL)
            return TRUE;
    }


    MA_adjust(interpreter_family, ostack_data,
        (new-old) * sizeof(struct object));

    ee->ostack_base = ns;
    ee->ostack_ptr = ns + top;
    ee->ostack_limit = ns + new;

    return FALSE;
}


int
grow_estack(ee, n)
    register struct execution_environment *ee;
    register int n;
{
    register int old;
    register int top;
    register int new;
    register struct estack_ent *ns;

    assert(ee->estack_base <= ee->estack_ptr);
    assert(ee->estack_ptr <= ee->estack_limit);
    assert(0 <= n);
    assert(n <= MAX_ESTACK_SIZE);

    old = ee->estack_limit - ee->estack_base;
    top = ee->estack_ptr - ee->estack_base;
    new = top + n;

    if (new >= MAX_ESTACK_SIZE)
        return TRUE;

    new = (new * 3) >> 1;

    if (new > MAX_ESTACK_SIZE)
        new = MAX_ESTACK_SIZE;

    assert(0 <= top);
    assert(top <= old);
    assert(new <= MAX_ESTACK_SIZE);

    if (stackoverflow_debug_flag) {
        ns = (struct estack_ent *)
		palloc(ee->private_pool, new * sizeof(struct estack_ent));
	if (ns == NULL)
	    return TRUE;
	xnewscopy((char *)ns, (char *)ee->estack_base,
				(top + 1) * sizeof(struct estack_ent));
	memset((char *)ee->estack_base,NIBBLESCRIBBLE,old*sizeof(struct estack_ent));
    } else {
        ns = (struct estack_ent *) prealloc(ee->estack_base,
            new * sizeof(struct estack_ent));
	if (ns == NULL)
	    return TRUE;
    }

    MA_adjust(interpreter_family,estack_data,
        (new-old) * sizeof(struct estack_ent));

    ee->estack_base = ns;
    ee->estack_ptr = ns + top;
    ee->estack_limit = ns + new;

    return FALSE;
}


int
grow_dstack(ee, n)
    register struct execution_environment *ee;
    register int n;
{
    register int old;
    register int top;
    register int new;
    register int userdict;
    register struct dstack_ent *ns;

    assert(ee->dstack_base <= ee->dstack_ptr);
    assert(ee->dstack_ptr <= ee->dstack_limit);
    assert(0 <= n);
    assert(n <= MAX_DSTACK_SIZE);

    old = ee->dstack_limit - ee->dstack_base;
    top = ee->dstack_ptr - ee->dstack_base;
    userdict = ee->dstack_userdict - ee->dstack_base;
    new = top + n;

    if (new >= MAX_DSTACK_SIZE)
        return TRUE;

    new = (new * 3) >> 1;

    if (new > MAX_DSTACK_SIZE)
        new = MAX_DSTACK_SIZE;

    assert(0 <= top);
    assert(top <= old);
    assert(new <= MAX_DSTACK_SIZE);

    if (stackoverflow_debug_flag) {
        ns = (struct dstack_ent *)
		palloc(ee->private_pool, new * sizeof(struct dstack_ent));
	if (ns == NULL)
	    return TRUE;
	xnewscopy((char *)ns, (char *)ee->dstack_base,
				top * sizeof(struct dstack_ent));
	memset((char *)ee->dstack_base,NIBBLESCRIBBLE,old*sizeof(struct dstack_ent));
    } else {
        ns = (struct dstack_ent *) prealloc(ee->dstack_base,
            new * sizeof(struct dstack_ent));
	if (ns == NULL)
	    return TRUE;
    }

    MA_adjust(interpreter_family,dstack_data,
        (new-old) * sizeof(struct dstack_ent));

    ee->dstack_base = ns;
    ee->dstack_ptr = ns + top;
    ee->dstack_limit = ns + new;
    ee->dstack_userdict = ns + userdict;

    return FALSE;
}


void
trim_ostack(ee, newtop)
    register struct execution_environment *ee;
    register struct object *newtop;
{
    while (ee->ostack_ptr > newtop) {
        adj_ostack(-1);
        object_decref(ee->ostack_ptr);
    }
}


int
unwind_one(ee, p)
    register struct execution_environment *ee;
    register struct estack_ent *p;
{
    register int top = (p == ee->estack_ptr);
    register enum error_type err;

    if (p->p == send_cont) {
        assert(top);
        err = complete_send(ee);
        assert(err == no_error_code);

    } else if (p->p == forall_dict_cont || p->p == forall_magicdict_cont) {
	assert(p->ob3.type == obptr_type);
	pfree((char *)p->ob3.value.obptr);	/* Dict enumeration state */

    } else if (p->p == monitor_cont) {
        notify_monitor_waiters(&p->ob1);

    } else if (p->p == pathforallvec_cont) {
        pathforallvec_cleanup(ee);

    } else if (p->p == superstopped_cont) {
        assert(top);
        assert(p->cnt == 1);
        assert(p->ob1.type == integer_type);
        p->ob1.value.integer = (int) killprocess_error_code;
        return TRUE;

    } else if (p->p == debug_cont) {
        assert(top);
        enable_breakpoints(ee);

    } else if (p->p == end_exec) {
        assert(top);
        return TRUE;
    }

    switch (p->cnt) {
    case 4:  object_decref(&p->ob4);
    case 3:  object_decref(&p->ob3);
    case 2:  object_decref(&p->ob2);
    case 1:  object_decref(&p->ob1);
    case 0:  break;
    default: assert( /* estack_cnt has wrong value */ FALSE);
    }

    p->p = NULL;
    p->cnt = -1;

    return FALSE;
}


void
trim_estack(ee, newtop)
    register struct execution_environment *ee;
    register struct estack_ent *newtop;
{
    /* Assume ee->estack_ptr is first available slot at top of
     * stack. This is normally true unless ee is running,
     * in which case ee->estack_ptr indicates current operator.
     * Entries in the execution stack are removed down to, and
     * including, newtop. The position at newtop can then be
     * reused, or the previous entry can be invoked with JUMP_OLD.
     * If unwind_one() returns true, it means that it didn't want
     * to remove that entry.
     */

    while (ee->estack_ptr > newtop) {
        ee->estack_ptr--;
        if (unwind_one(ee, ee->estack_ptr))
            break;
    }
}


void
trim_dstack(ee, newtop)
    register struct execution_environment *ee;
    register struct dstack_ent *newtop;
{
    while (ee->dstack_ptr > newtop) {
        adj_dstack(-1);
        decref(ee->dstack_ptr->dict);
    }
}


void
cleanoff_ostack(ee)
    register struct execution_environment *ee;
{
    trim_ostack(ee, ee->ostack_base);
}


void
cleanoff_estack(ee)
    register struct execution_environment *ee;
{
    trim_estack(ee, ee->estack_base);
}


void
cleanoff_dstack(ee)
    register struct execution_environment *ee;
{
    trim_dstack(ee, ee->dstack_base);

    /*
     * Reset to the default value.
     */
    ee->dstack_userdict = ee->dstack_base+1;
}


enum error_type
set_ostack_from_object(ee, objp)
    register struct execution_environment *ee;
    register struct object *objp;
{
    register struct corpus *c;
    register struct object *src;
    register int length;

    if(!is_array_type(objp->type))
        return typecheck_error_code;

    if(ee->process_state == dead_process || ee->process_state == zombie_process)
        return invalidaccess_error_code;

    c = corpus_of(*objp);

    /*
     * Free up the existing object stack
     */

    cleanoff_ostack(ee);

    /*
     * Put new array in
     */

    length = objp->value.subarray.length;
    if (ee->ostack_base + length > ee->ostack_limit) { /* handle overflow */
        if (grow_ostack(ee, length))
            return stackoverflow_error_code;
    }

    src = c->corpus.array.objects + objp->value.subarray.start;
    while(length) {
        *ee->ostack_ptr = *src;
        object_incref(ee->ostack_ptr);
        src++;
        ee->ostack_ptr++;
        length--;
    }

    return no_error_code;
}


void
get_ostack_as_object(ee, objp)
    register struct execution_environment *ee;
    register struct object *objp;
{
    register int length;
    register struct corpus *c;
    register struct object *src;
    register struct object *dst;
    register int n;

    if (ee->process_state == dead_process) {
      clear_object(objp);
      return;
    }

    length = ee->ostack_ptr - ee->ostack_base;

    if (objp->type == null_type) {
        c = new_composite(current_pool, objp,
            array_type, length, (char *) NULL);
        if (c == NULL) {
            clear_object(objp);
            return;
        }
    } else {
        c = corpus_of(*objp);
    }

    assert(is_array_type(objp->type));
    /* REMIND: add assert back once other access changes are in */
    /*
    assert c is writeable
    */

    if (length > (int)objp->value.subarray.length) {
        length = objp->value.subarray.length;
    } else if (length < (int)objp->value.subarray.length) {
        objp->value.subarray.length = length;
    }

    if (ee->savelog) {
        save_array_contents(ee, objp, 0, length);
    }

    if (c->corpus.array.interest_backptr) {
        remove_array_interest(ee, objp, 0, length);
    }    

    n = length;
    src = ee->ostack_base;
    dst = c->corpus.array.objects + objp->value.subarray.start;
    while (n > 0) {
        object_decref(dst);
        *dst = *src;
        object_incref(dst);
        src++;
        dst++;
        n--;
    }

    if (c->corpus.array.interest_backptr) {
        add_array_interest(ee, objp, 0, length);
        refreshWinTree();
    }    
}


void
get_estack_ent_as_object(ee, src, dst)
    register struct execution_environment *ee;
    register struct estack_ent *src;
    register struct object *dst;
{
    register int length;
    register struct corpus *c;
    register struct operator_def *od;
    struct object op;
    extern struct operator_def *operator_def_from_function();

    assert(src->cnt >= 0 && src->cnt <= 4);

    if (ee->process_state == dead_process) {
      clear_object(dst);
      return;
    }

    clear_object(&op);

    od = operator_def_from_function(src->p);

    if (od != NULL) {
        op.type = operator_type;
        op.executable = 1;
        op.value.def = od;
    }

    if (src->cnt == 0) {
        *dst = op;
        return;
    }

    if (is_array_exec_cont(src->p) || is_packedarray_exec_cont(src->p)) {
        length = 3;
    } else if (src->p == send_cont) {
        length = 2;
    } else {
        length = 1 + src->cnt;
    }

    c = new_composite(current_pool, dst, array_type, length, (char *) NULL);

    if (c == NULL) {
        return;
    }

    assert(is_array_type(dst->type));
    assert(is_writeable(dst));

    dst = c->corpus.array.objects;

    *dst = op;

    if (is_array_exec_cont(src->p)) {
        array_exec_decode(src, dst);
    } else if (is_packedarray_exec_cont(src->p)) {
        packedarray_exec_decode(src, dst);
    } else if (src->p == psparse_token) {
        psparse_token_decode(src, dst);
    } else if (src->p == send_cont) {
        send_decode(src, dst);
    } else {
        switch (src->cnt) {
        default:
        case 4:
            dst[4] = src->ob4;
            object_incref(dst+4);
        case 3:
            dst[3] = src->ob3;
            object_incref(dst+3);
        case 2:
            dst[2] = src->ob2;
            object_incref(dst+2);
        case 1:
            dst[1] = src->ob1;
            object_incref(dst+1);
        }
    }
}


void
get_estack_as_object(ee, objp)
    register struct execution_environment *ee;
    register struct object *objp;
{
    register int length;
    register struct corpus *c;
    register struct estack_ent *src;
    register struct object *dst;
    register int n;

    if (ee->process_state == dead_process) {
      clear_object(objp);
      return;
    }

    length = ee->estack_ptr - ee->estack_base;

    if (objp->type == null_type) {
        c = new_composite(current_pool, objp, array_type, length, (char *)NULL);
        if (c == NULL) {
            clear_object(objp);
            return;
        }
    } else {
        c = corpus_of(*objp);
    }

    assert(is_array_type(objp->type));
    assert(is_writeable(objp));

    if (length > (int)objp->value.subarray.length) {
        length = objp->value.subarray.length;
    } else if (length < (int)objp->value.subarray.length) {
        objp->value.subarray.length = length;
    }

    if (ee->savelog) {
        save_array_contents(ee, objp, 0, length);
    }

    if (c->corpus.array.interest_backptr) {
        remove_array_interest(ee, objp, 0, length);
    }    

    n = length;
    src = ee->estack_base;
    dst = c->corpus.array.objects + objp->value.subarray.start;
    while (n > 0) {
        object_decref(dst);
        clear_object(dst);
        get_estack_ent_as_object(ee, src, dst);
        src++;
        dst++;
        n--;
    }

    if (c->corpus.array.interest_backptr) {
        add_array_interest(ee, objp, 0, length);
        refreshWinTree();
    }    
}


enum error_type
get_processgroup_as_object(ee, value)
   register struct execution_environment *ee;
   register struct object *value;
{
    register struct object *proc;
    register struct execution_environment *pgrp;
    register int pg_size;
    register struct corpus *c;
    struct object newobj;
    register struct object *proc_ptr;

    /* Determine size of process group */

    pg_size = 0;
    pgrp = ee;
    while (pgrp) {
        pg_size++;
        if ((pgrp = pgrp->pgnext) == ee)
            break;
    }

    /* Create an array */
    c = new_composite(current_pool, value, array_type, pg_size, (char *)NULL);

    if (c == NULL) 
        return VMerror_error_code;

    /* Fill in the entries in the array */
    pgrp = ee;
    proc_ptr = c->corpus.array.objects;
    while (pgrp) {
        set_typed_entity_object(proc_ptr, process_type, pgrp);
        if (softcount_of(*proc_ptr) == refcount_of(*proc_ptr))
            proc_ptr->soft = TRUE;

        object_incref(proc_ptr);

        if ((pgrp = pgrp->pgnext) == ee)
            break;

        proc_ptr++;
    }

    return no_error_code;
}


enum error_type
set_estack_from_object(ee, objp)
    register struct execution_environment *ee;
    register struct object *objp;
{
    register int length;
    register struct corpus *c;
    register struct estack_ent *src;
    register struct object *dst;
    register int n;

    if (ee->process_state == dead_process) {
         return invalidaccess_error_code;
    }

    if (!is_array_type(objp->type)) {
        return typecheck_error_code;
    }

    if (corpus_of(*objp)->corpus.array.interest_backptr) {
         return invalidaccess_error_code;
    }

    length = objp->value.subarray.length;

    src = ee->estack_base;
    
    while (src < ee->estack_ptr) {
        if (src->p == superstopped_cont)
            return invalidaccess_error_code;
        src++;
    }
#ifdef nodef
    cleanoff_estack(ee);

    n = length;
    src = ee->estack_base;
    dst = c->corpus.array.objects + objp->value.subarray.start;
    while (n > 0) {
        object_decref(dst);
        clear_object(dst);
        get_estack_ent_as_object(ee, src, dst);
        src++;
        dst++;
        n--;
    }

    if (c->corpus.array.interest_backptr) {
        add_array_interest(ee, objp, 0, length);
        refreshWinTree();
    }    
#endif
}


enum error_type
set_dstack_from_object(ee, objp)
    register struct execution_environment *ee;
    register struct object *objp;
{
    register struct corpus *c;
    register struct object *src;
    register int length, n;

    if(!is_array_type(objp->type))
        return typecheck_error_code;

    if(ee->process_state == dead_process || ee->process_state == zombie_process)
        return invalidaccess_error_code;


    length = objp->value.subarray.length;

    if(length < 1)
        return rangecheck_error_code;

    /* 
     * Lets do a typecheck
     */

    n = length;

    c = corpus_of(*objp);
    src = c->corpus.array.objects + objp->value.subarray.start;

    while(n > 0) {
        if (is_dict(src) == 0)
            return typecheck_error_code;
        src++;
        n--;
    }

    if (ee->dstack_base + length > ee->dstack_limit) { /* handle overflow */
        if (grow_dstack(ee, length))
            return dictstackoverflow_error_code;
    }

    /*
     * Free up the existing object stack
     */

    cleanoff_dstack(ee);

    /*
     * Put new array in
     */

    if (ee->dstack_lock > length)
        ee->dstack_lock = length;

    src = c->corpus.array.objects + objp->value.subarray.start;

    while (length > 0) {
        DICT *dp;

        ee->dstack_ptr->dict = getref(src);

        /*
         * Userdict cannot be a package so as we copy the
         * dictionaries onto the dict stack keeping an eye out
         * for any packages under the default userdict location.
         * If the dictionary is a package then the real userdict must
         * be yet to come.
         */
        if (ee->dstack_ptr <= ee->dstack_userdict) {
            dp = dict_of(getref(src));
            if (dp->ispackage)
                ee->dstack_userdict++;
        }
        incref(ee->dstack_ptr->dict);
        src++;
        ee->dstack_ptr++;
        length--;
    }

    return no_error_code;
}


void
get_dstack_as_object(ee, objp)
    register struct execution_environment *ee;
    register struct object *objp;
{
    register int length;
    register struct corpus *c;
    register struct dstack_ent *src;
    register struct object *dst;
    register int n;

    if (ee->process_state == dead_process) {
      clear_object(objp);
      return;
    }

    length = ee->dstack_ptr - ee->dstack_base;

    if (objp->type == null_type) {
        c = new_composite(current_pool, objp, array_type, length, (char *)NULL);
        if (c == NULL) {
            clear_object(objp);
            return;
        }
    } else {
        c = corpus_of(*objp);
    }

    assert(is_array_type(objp->type));
    assert(is_writeable(objp));

    if (length > (int)objp->value.subarray.length) {
        length = objp->value.subarray.length;
    } else if (length < (int)objp->value.subarray.length) {
        objp->value.subarray.length = length;
    }

    if (ee->savelog) {
        save_array_contents(ee, objp, 0, length);
    }

    if (c->corpus.array.interest_backptr) {
        remove_array_interest(ee, objp, 0, length);
    }    

    n = length;
    src = ee->dstack_base;
    dst = c->corpus.array.objects + objp->value.subarray.start;
    while (n > 0) {
        object_decref(dst);
        set_object_from_ref(dst, src->dict);
        object_incref(dst);
        src++;
        dst++;
        n--;
    }

    if (c->corpus.array.interest_backptr) {
        add_array_interest(ee, objp, 0, length);
        refreshWinTree();
    }    
}

#ifdef DEBUG
#define MAX_STKHISTORY 10
static int os_index;
static int es_index;
static int ds_index;

static struct overflow_history {
    char *file;
    int   line;
    int   len;
    union {
	struct dstack_ent *dstack;
	struct estack_ent *estack;
	struct object     *ostack;
    } stack;
} ostackoverflow_history[MAX_STKHISTORY],
  estackoverflow_history[MAX_STKHISTORY],
  dstackoverflow_history[MAX_STKHISTORY];


overflowdump() {
	register PSFILE *f;
	register int i;
	char *msg = "\n\n  *** SOMEONE DIDDLED ON A FREED %s STACK!!! ***\n";

	f = psio_stdout;
	printoverflowdump(f, "\nOstack:",   os_index, ostackoverflow_history);
	for(i=0; i < MAX_STKHISTORY; ++i) {
            if(ostackoverflow_history[i].stack.ostack &&
	        scribblecmp((char*)ostackoverflow_history[i].stack.ostack,
			ostackoverflow_history[i].len *sizeof(struct object))){
	         		psio_fprintf(psio_stderr, msg, "ostack");
				psio_flush(psio_stderr);
	    }
	}
	printoverflowdump(f, "\n\nEstack:", es_index, estackoverflow_history);
	for(i=0; i < MAX_STKHISTORY; ++i) {
            if(estackoverflow_history[i].stack.estack &&
		 scribblecmp((char*)estackoverflow_history[i].stack.estack,
	              estackoverflow_history[i].len*sizeof(struct estack_ent))){
	         		psio_fprintf(psio_stderr, msg, "estack");
				psio_flush(psio_stderr);
	    }
	}
	printoverflowdump(f, "\n\nDstack:", ds_index, dstackoverflow_history);
	for(i=0; i < MAX_STKHISTORY; ++i) {
            if(dstackoverflow_history[i].stack.dstack &&
		 scribblecmp((char*)dstackoverflow_history[i].stack.dstack,
		      dstackoverflow_history[i].len*sizeof(struct dstack_ent))){
	         		psio_fprintf(psio_stderr, msg, "dstack");
				psio_flush(psio_stderr);
	    }
	}
	psio_fprintf(f, "\n");
	psio_flush(f);
}

printoverflowdump(f, s, index, history)
    register PSFILE *f;
    register char *s;
    register int index;
    register struct overflow_history *history;
{
    register int i;

    psio_fprintf(f, s);
    for(i=index; i < MAX_STKHISTORY; ++i) {
        if (history[i].file != 0) {
    	    psio_fprintf(f, " %s:%d", history[i].file, history[i].line);
        }
    }
    for(i=0; i < index; ++i) {
        if (history[i].file != 0) {
    	    psio_fprintf(f, "  %s:%d", history[i].file, history[i].line);
        }
    }
}


int
debug_handle_ostackoverflow(ee, count, file, line)
    register struct execution_environment *ee;
    register int count;
    register char *file;
    register int line;
{
    register int i;
    int ret;
    int len;
    struct object *oldstack;


    if (stackoverflow_debug_flag) {
	i = os_index;
        if (++os_index >= MAX_STKHISTORY)
	    os_index = 0;
	len = ostackoverflow_history[i].len * sizeof(struct object);
	if (ostackoverflow_history[i].stack.ostack) {
	    if(scribblecmp((char*)ostackoverflow_history[i].stack.ostack,len)) 
		assert(FALSE /* Illegal write */);
	    pfree(ostackoverflow_history[i].stack.ostack);
	}
	oldstack = ee->ostack_base;
	len = ee->ostack_limit - ee->ostack_base;
	if ((ret = handle_ostackoverflow(ee, count)) == FALSE) {
            ostackoverflow_history[i].stack.ostack = oldstack;
            ostackoverflow_history[i].len = len;
            ostackoverflow_history[i].file = file;
            ostackoverflow_history[i].line = line;
	}
	else {
            ostackoverflow_history[i].stack.ostack = 0;
	    ostackoverflow_history[i].file = "Ostack Growth Error Encountered";
	    ostackoverflow_history[i].line = -1;
	}
	return ret;
    } else if (ee->ostack_ptr+(count) > ee->ostack_limit) {
	return (handle_ostackoverflow(ee, count));
    }

    return 0;
}

int
debug_handle_estackoverflow(ee, count, file, line)
    register struct execution_environment *ee;
    register int count;
    register char *file;
    register int line;
{
    register int i;
    int ret;
    int len;
    struct estack_ent *oldstack;

    if (stackoverflow_debug_flag) {
	i = es_index;
        if (++es_index >= MAX_STKHISTORY)
	    es_index = 0;
        len = estackoverflow_history[i].len * sizeof(struct estack_ent);
	if (estackoverflow_history[i].stack.estack) {
	    if(scribblecmp((int *)estackoverflow_history[i].stack.estack, len))
		assert(FALSE /* Illegal write */);
	    pfree(estackoverflow_history[i].stack.estack);
	}
	oldstack = ee->estack_base;
	len = ee->estack_limit - ee->estack_base;
	if ((ret = handle_estackoverflow(ee, count)) == FALSE) {
            estackoverflow_history[i].stack.estack = oldstack;
            estackoverflow_history[i].len = len;
            estackoverflow_history[i].file = file;
            estackoverflow_history[i].line = line;
	}
	else {
            estackoverflow_history[i].stack.estack = 0;
	    estackoverflow_history[i].file = "Estack Growth error Encountered";
	    estackoverflow_history[i].line = -1;
	}
	return ret;
    } else if (ee->estack_ptr+(count) > ee->estack_limit) {
	return (handle_estackoverflow(ee, count)); 
    }
    return 0;
}

int
debug_handle_dstackoverflow(ee, count, file, line)
    register struct execution_environment *ee;
    register int count;
    register char *file;
    register int line;
{
    register int i;
    int ret;
    int len;
    struct dstack_ent *oldstack;

    if (stackoverflow_debug_flag) {
	i = ds_index;
        if (++ds_index >= MAX_STKHISTORY)
	    ds_index = 0;
	len = dstackoverflow_history[i].len * sizeof(struct dstack_ent);
	if (dstackoverflow_history[i].stack.dstack) {
	    if(scribblecmp((int *)dstackoverflow_history[i].stack.dstack,len))
		assert(FALSE /* illegal write */);
	    pfree(dstackoverflow_history[i].stack.dstack);
	}
	oldstack = ee->dstack_base;
	len = ee->dstack_limit-ee->dstack_base;
	if ((ret = handle_dstackoverflow(ee, count)) == FALSE) {
            dstackoverflow_history[i].stack.dstack = oldstack;
            dstackoverflow_history[i].len = len;
            dstackoverflow_history[i].file = file;
            dstackoverflow_history[i].line = line;
	}
	else {
            dstackoverflow_history[i].stack.dstack = 0;
	    dstackoverflow_history[i].file = "Dstack Growth Error Encountered";
	    dstackoverflow_history[i].line = -1;
	}
	return ret;
    } else if (ee->dstack_ptr+(count) > ee->dstack_limit) {
	return (handle_dstackoverflow(ee, count));
    }
    return 0;
}

scribblecmp(ip, len)
    register unsigned int *ip;
    register int len;
{
    register int i;

    len /= sizeof(int);
    for(i=0; i < len; ++i) {
        if (ip[i] != (unsigned int)SCRIBBLE)
	    return 1;
    }
    return 0;
}

/* stack debug flag is turned on/off in ps_proc.c */

#undef MAX_STKHISTORY
#endif	/* DEBUG */

int
handle_ostackoverflow(ee, count)
    register struct execution_environment *ee;
    register int count;
{
    if (grow_ostack(ee, count)) {
        struct object temp;

        clear_object(&temp);
        get_ostack_as_object(ee, &temp);

        trim_ostack(ee, ee->ostack_base);
        ee->ostack_ptr[0] = temp;
        adj_ostack(1);

        handle_error(ee, stackoverflow_error_code);
        return TRUE;
    }

    return FALSE;
}


int
handle_estackoverflow(ee, count)
    register struct execution_environment *ee;
    register int count;
{
    if (grow_estack(ee, count)) {
        register struct estack_ent *es;
        register struct estack_ent *es_keep;

	assert(ee->estack_ptr < ee->estack_limit);
        es_keep = ee->estack_ptr;

	/* don't smash offending primitive */
        es = ee->estack_ptr - 1;
        while (es > ee->estack_base
                && es->p != end_exec
                    && es->p != stopped_cont
                        && es->p != superstopped_cont) {
            es--;
        }

	/* don't smash estack stop context */
	es++;
        trim_estack(ee, es);

        assert(ee->estack_ptr >= ee->estack_base);
        assert(ee->estack_ptr+2 <= ee->estack_limit);

	/* push offending primitive back on */
	*ee->estack_ptr = *es_keep;

	/* handle_error will do this for us */
        /* adj_estack(1); */

        handle_error(ee, execstackoverflow_error_code);
        return TRUE;
    }

    return FALSE;
}


int
handle_dstackoverflow(ee, count)
    register struct execution_environment *ee;
    register int count;
{
    if (grow_dstack(ee, count)) {
        if (ee->ostack_ptr+1 > ee->ostack_limit) {
            if (handle_ostackoverflow(ee, 1)) {
                return TRUE;
            }
        }

        clear_object(ee->ostack_ptr);
        get_dstack_as_object(ee, ee->ostack_ptr);
        adj_ostack(1);

        if (ee->dstack_userdict < ee->dstack_ptr &&
            ee->dstack_userdict != ee->dstack_base + 1) {
            /*
             * Armageddon. Blast everything off of the
             * dictionary stack except for systemdict and userdict.
             */
            decref(ee->dstack_base[1].dict);
            ee->dstack_base[1] = *ee->dstack_userdict;

            /*
             * Do an incref() on userdict because trim_dstack() below
             * will decref() it when it frees it out of it's old
             * position.
             */
            incref(ee->dstack_base[1].dict);
        }

        trim_dstack(ee, ee->dstack_base+2); /* systemdict and userdict */

        handle_error(ee, dictstackoverflow_error_code);
        return TRUE;
    }

    return FALSE;
}


void
determine_fate(ee)
    register struct execution_environment *ee;
{
    REF tmp_ref;

    if (verbose)
	osi_server_message(MESSAGE_INFO, "Process %o died\n", ee);

    {
        struct object temp;
        set_typed_entity_object(&temp, process_type, ee);
        clear_process_breakpoint(&temp);
    }

    if (instancedict_of(ee)) {
	assign_ref(tmp_ref, instancedict_of(ee));
	decref(tmp_ref);
    }

    /*
     * clear the terminal value because no one is interested in it
     * Note: if the terminal value is "self", then it was already
     * decreffed below in free_process to avoid a reference loop.
     */
    if (ee->terminal_value.type != process_type
	    || corpus_of(ee->terminal_value) != (struct corpus *) ee)
	object_decref(&ee->terminal_value);
    object_decref(&ee->process_name);

    /* Destroy Operand Stack */
    MA_destroy(interpreter_family, ostack_data,
        ((char *) ee->ostack_limit) - ((char *) ee->ostack_base));
    pfree(ee->ostack_base);
    ee->ostack_base = NULL;

    /* Destroy Execution Stack */
    MA_destroy(interpreter_family, estack_data,
        ((char *) ee->estack_limit) - ((char *) ee->estack_base));
    pfree(ee->estack_base);
    ee->estack_base = NULL;

    /* Destroy Dictionary Stack */
    MA_destroy(interpreter_family, dstack_data,
        ((char *) ee->dstack_limit) - ((char *) ee->dstack_base));
    pfree(ee->dstack_base);
    ee->dstack_base = NULL;

    /* Destroy Parse Buffer */
    if (ee->ps != NULL) {
        int n = sizeof(struct parse_state) - INIT_PARSE_BUF_SIZE
            + ee->ps->p_bufsize;
        MA_destroy(interpreter_family, parse_buffer, n);
        pfree(ee->ps);
        ee->ps = NULL;
    }

    /* Remove the process from the global list of processes */
    pq_remove(all_processes,ee,allq);

    tmp_ref = ee->privatevm;

#ifdef DEBUG
    bzero((char *)ee, sizeof(struct execution_environment));
    ee->process_state = dead_process;
#endif
    pfree(ee);
    MA_destroy(core_family, process_type,
        sizeof(struct execution_environment));

    decref(tmp_ref);		/* destroy it's vm after it is freed */
}


void
free_process(ee)
    register struct execution_environment *ee; 
{
    if (ee->pgnext == NULL)
	return;

    if (ee->process_state == suspended_process) {
        (void) kill_one_process(ee);
        return;
    }

    ee->pgnext->pgprev = ee->pgprev;
    ee->pgprev->pgnext = ee->pgnext;
    ee->pgnext = NULL;
    ee->pgprev = NULL;

    parse_cleanup(ee);

    unwind_saveset(ee, 0);

    unhook_process(ee);
    ee->process_state = runnable_process;

    cleanoff_estack(ee);

    /* Set the terminal value */
    if (ee->ostack_ptr > ee->ostack_base) {
	ee->terminal_value = *--ee->ostack_ptr;
	if (ee->terminal_value.type == process_type
		&& corpus_of(ee->terminal_value) == (struct corpus *) ee)
	    object_decref(&ee->terminal_value);	/* becomes uncounted ref! */
    } else {
	clear_object(&ee->terminal_value);
    }

    cleanoff_ostack(ee);

    cleanoff_dstack(ee);

    {
	extern REF cs_grestoreall();
        ee->gontext = cs_grestoreall(ee->gontext);

	/* get rid of last context */
	/* REMIND - accounting bug requires this MA_create */
	MA_create(core_family, cs_gc_type, sizeof(struct graphics_context));
	decref(ee->gontext);
	zero_ref(ee->gontext);
    }

    decref(ee->dollar_error);
    zero_ref(ee->dollar_error);

    decref(ee->errordict);
    zero_ref(ee->errordict);

    decref(ee->psstdout);
    zero_ref(ee->psstdout);

    decref(ee->psstderr);
    zero_ref(ee->psstderr);

    {
	extern struct execution_environment *event_logger;
	if (ee == event_logger) {
	    REF logref;
	    assign_ref(logref, (ENTITY *) event_logger);
	    decref(logref);
	    event_logger = NULL;
	}
    }

    while (corpus_of(ee->interests)) {
	untangle_event(corpus_of(ee->interests));
    }

    free_event_queue(ee);

    decref(ee->currentvm);
    zero_ref(ee->currentvm);

    /*
     * if anyone is watching (referencing) this proc, send a ProcessDied
     * event, and don't clear the terminal value.
     */
    if (ee->refcount > 0) {
     	/* Create the ProcessDied event */
	REF ev;
	register struct corpus *b;

	if (verbose)
	    osi_server_message(MESSAGE_INFO, "Process %o in limbo\n", ee);
	ev = pnew(NO_POOL, event_type, 0);
	b = corpus_of(ev);
        b->corpus.event.name = ProcessDied_keyword;
	set_typed_entity_object(&b->corpus.event.action, process_type, ee);
	object_incref(&b->corpus.event.action);
	b->corpus.event.time = lastEventTime;
	enqueueEvent(ev, FALSE);

	ee->process_state = zombie_process;

        notify_process_waiters(ee);
    } else {
	determine_fate(ee);
    }

    if (--process_population <= 0) {
	shutdownserver(0);
    }
}


/*
 * Kill a process, regardless of what kind of interpreter it has,
 * or what interpreter it's being called from.
 */

void
x_kill_one_process(ee)
    register struct execution_environment *ee;
{
    /* Called from do_ProcKillClient */

    if (ee->process_state == zombie_process)
        return;

    assert(ee->process_state != dead_process);

    if (ee != current_process) {
        adj_estack(-1);
    }

    assert(ee->estack_base <= ee->estack_ptr);
    assert(ee->estack_ptr <= ee->estack_limit);

    handle_error(ee, killprocess_error_code);
    adj_estack(1);

    assert(ee->estack_base <= ee->estack_ptr);
    assert(ee->estack_ptr <= ee->estack_limit);

    if (ee->process_state != runnable_process) {
        assert(ee != current_process);
        unhook_process(ee);
        ee->process_state = runnable_process;
        enqueue_runnable(ee, TRUE);
    }
}


int
kill_one_process(ee)
    register struct execution_environment *ee;
{
    if (ee == current_process)
        return TRUE;

    if (ee->process_state == zombie_process)
        return FALSE;

    assert(ee->process_state != dead_process);

    assert(ee->estack_base <= ee->estack_ptr);
    assert(ee->estack_ptr <= ee->estack_limit);

    adj_estack(-1);
    handle_error(ee, killprocess_error_code);
    adj_estack(1);

    assert(ee->estack_base <= ee->estack_ptr);
    assert(ee->estack_ptr <= ee->estack_limit);

    if (ee->process_state != runnable_process) {
        unhook_process(ee);
        ee->process_state = runnable_process;
        enqueue_runnable(ee, TRUE);
    }

    return FALSE;
}


int
kill_process_group(ee)
    register struct execution_environment *ee;
{
    register struct execution_environment *p;
    register int sts;

    if (ee->process_state == zombie_process)
        return FALSE;

    assert(ee->process_state != dead_process);

    p = ee->pgnext;
    sts = FALSE;

    while (p != ee) {
        sts = sts | kill_one_process(p);
        p = p->pgnext;
    }

    sts = sts | kill_one_process(ee);

    return sts;
}


/* REMIND: save_array_contents does not belong here */

save_array_contents(ee, array, start, length)
    register struct execution_environment *ee;
    register struct object *array;
    register int start;
    register int length;
{
    register struct corpus *c;
    register struct object *dst;
    struct object index;

    c = corpus_of(*array);
    dst = c->corpus.array.objects + array->value.subarray.start + start;
    set_integer_object(&index, start);
    while (length-- > 0) {
        add_saveset(ee, &index, dst, array);
        index.value.integer++;
        dst++;
    }
}

/* REMIND: add_array_interest does not belong here */

add_array_interest(ee, array, start, length)
    register struct execution_environment *ee;
    register struct object *array;
    register int start;
    register int length;
{
    register struct corpus *c;
    register struct object *dst;
    register IntBackPtr *int_backptr;

    c = corpus_of(*array);
    int_backptr = c->corpus.array.interest_backptr;

    dst = c->corpus.array.objects + array->value.subarray.start + start;
    while (length-- > 0) {
        addInterestObj(int_backptr, dst);
        dst++;
    }
}

/* REMIND: remove_array_interest does not belong here */

remove_array_interest(ee, array, start, length)
    register struct execution_environment *ee;
    register struct object *array;
    register int start;
    register int length;
{
    register struct corpus *c;
    register struct object *dst;
    register IntBackPtr *int_backptr;

    c = corpus_of(*array);
    int_backptr = c->corpus.array.interest_backptr;

    dst = c->corpus.array.objects + array->value.subarray.start + start;
    while (length-- > 0) {
        deleteInterestObj(int_backptr, dst);
        dst++;
    }
}

void
initialize_processes()
{
    new_composite(NO_POOL, &default_process_name,
        	string_type, 15, "Unnamed process");

    ProcessDied_keyword = new_name_from_str("ProcessDied");
}
