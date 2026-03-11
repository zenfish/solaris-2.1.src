#ident "@(#)ps_proc.c	24.51 91/07/06 LIBNEWS SMI"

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

extern void RemoveAlarmHandler();
extern void package_push_beginpackage_procs();

static int 
fork_prim(ee)
    register struct execution_environment *ee;
{
    register struct execution_environment *ne;
    register struct object *stack_ptr;
    struct object newobj;
    struct object *proc;

    /* any => process */

    check_ostackunderflow(1);

    stack_ptr = ee->ostack_ptr;
    proc = stack_ptr - 1;

    /* Make sure you have a procedure to fork */
    if (!is_array_type(proc->type) && !is_packedarray_type(proc->type)) {
	declare_error(typecheck);
    }

    ne = create_process();

    if (ne == NULL) {
        declare_error(VMerror);
    }

    set_typed_entity_object(&newobj, process_type, ne);

    decref(ne->psstdout);
    ne->psstdout = ee->psstdout;
    incref(ne->psstdout);

    decref(ne->psstderr);
    ne->psstderr = ee->psstderr;
    incref(ne->psstderr);

    decref(ne->errordict);
    ne->errordict = ee->errordict;
    incref(ne->errordict);

    decref(ne->override_dict);
    ne->override_dict = ee->override_dict;
    incref(ne->override_dict);

    cs_copy_context(ee->gontext, ne->gontext);

    ne->pgnext = ee->pgnext;
    ne->pgprev = ee;
    ee->pgnext->pgprev = ne;
    ee->pgnext = ne;

    /* Copy the operand stack */

    {
        register struct object *cur;
        register int needed;

        needed = (stack_ptr - 1 - ee->ostack_base);    /* don't count proc */
        assert(needed >= 0);

        assert(ne->ostack_limit >= ne->ostack_base);
        assert(ne->ostack_ptr == ne->ostack_base);

        if (needed > 0
                && ne->ostack_ptr + needed > ne->ostack_limit
                    && grow_ostack(ne, needed)) {
            object_decref(&newobj);
            declare_error(VMerror);    /* ostack overflow in ne */
        }

        for (cur = ee->ostack_base; cur < stack_ptr - 1; cur++) {
            object_incref(cur);
            *ne->ostack_ptr++ = *cur;
        }

        assert(ne->ostack_ptr <= ne->ostack_limit);
    }

    /* Form the new execution stack */

    {
        register struct estack_ent *ses;
        register struct estack_ent *des;

        des = ne->estack_ptr;

        des->p = object_exec;
        des->cnt = 1;
        des->ob1 = stack_ptr[-1];
        object_incref(&des->ob1);
        des++;

        ne->estack_ptr = des;

        assert(ne->estack_ptr <= ne->estack_limit);
    }

    /* Copy the dictionary stack */

    {
        register struct dstack_ent *ds;
        register int n;

        assert(ne->dstack_base <= ne->dstack_ptr);
        assert(ne->dstack_ptr <= ne->dstack_limit);

        trim_dstack(ne, ne->dstack_base);
        assert(ne->dstack_ptr == ne->dstack_base);

        n = ee->dstack_ptr - ee->dstack_base;

        if (ne->dstack_ptr + n > ne->dstack_limit && grow_dstack(ne, n)) {
            object_decref(&newobj);
            declare_error(VMerror);    /* dstack overflow in ne */
        }

        for (ds = ee->dstack_base; ds < ee->dstack_ptr; ds++) {
            incref(ds->dict);
            *ne->dstack_ptr++ = *ds;
        }

        ne->dstack_userdict = ne->dstack_base +
            (ee->dstack_userdict - ee->dstack_base);
        assert(ne->dstack_base <= ne->dstack_ptr);
        assert(ne->dstack_ptr <= ne->dstack_limit);
    }

    ne->dstack_lock = ee->dstack_lock;
    ne->dstack_send = ee->dstack_send;
    /* REMIND siegel: supersend_end??? */
    ne->priority = ee->priority;
    ne->detail_desired = ee->detail_desired;
    ne->timeout = ee->timeout;
    ne->xcid = ee->xcid;

    ne->autobind = ee->autobind;
    ne->bindoverride = ee->bindoverride;
    ne->compat_input_dist = ee->compat_input_dist;
    ne->debug_disable = FALSE;
    ne->events_awaken_me = FALSE;
    ne->is_debugger = ee->is_debugger;
    ne->packedarrays = ee->packedarrays;
    ne->timedout = FALSE;

    copy_breakpoints(ee, ne);

    package_push_beginpackage_procs(ne);

    ne->process_state = runnable_process;
    enqueue_runnable(ne, TRUE);

    /*
     * the process was created with a refcount of one.  This reference is
     * transfered to the stack. So... no incref.
     */

    object_decref(&stack_ptr[-1]);

    stack_ptr[-1] = newobj;

    JUMP_OLD;
}


static int 
suspendprocess_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct execution_environment *ne;

    /* process => - */

    check_ostackunderflow(1);

    process = &ee->ostack_ptr[-1];

    if (process->type != process_type) {
        declare_error(typecheck);
    }

    ne = (struct execution_environment *) entity_addr(*process);

    assert(ne->process_state != dead_process);

    /* NOTE: the order of the following statements is very important */

    if (ne->process_state == zombie_process
            || ne->process_state == suspended_process) {
        object_decref(process);
        adj_ostack(-1);
        JUMP_OLD;
    }

    if (ne->refcount > 1) {
        object_decref(process);
        adj_ostack(-1);
        if (ne == ee) {
            ne->process_state = suspended_process;
            STOP;
        } else {
            unhook_process(ne);
            ne->process_state = suspended_process;
            JUMP_OLD;
        }
    } else {
        assert(ne->refcount == 1);
        if (ne == ee) {
            object_decref(process);
            adj_ostack(-1);
            declare_error(killprocess);
        } else {
            (void) kill_one_process(ne);
            object_decref(process);
            adj_ostack(-1);
            JUMP_OLD;
        }
    }
}


static int 
continueprocess_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct execution_environment *ne;

    /* process => - */

    check_ostackunderflow(1);

    process = &ee->ostack_ptr[-1];

    if (process->type != process_type) {
        declare_error(typecheck);
    }

    ne = (struct execution_environment *) entity_addr(*process);

    assert(ne->process_state != dead_process);

    /* NOTE: the order of the following statements is very important */

    if (ne->process_state != suspended_process) {
        object_decref(process);
        adj_ostack(-1);
        JUMP_OLD;
    }

    /*
     * If the process was in some other wait when it was suspended, all
     * the info needed to get it back where is was is ready and waiting
     * on its stacks. That is, any waiting process may be continued
     * without any harm, it will just recheck the conditions for its
     * original wait and continue waiting if appropriate.
     */

    ne->process_state = runnable_process;
    enqueue_runnable(ne, TRUE);

    object_decref(process);
    adj_ostack(-1);
    JUMP_OLD;
}


int
waitprocess_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct execution_environment *ne;

    /* process => any */

    check_ostackunderflow(1);

    process = &ee->ostack_ptr[-1];

    if (process->type != process_type) {
        declare_error(typecheck);
    }

    ne = (struct execution_environment *) entity_addr(*process);

    assert(ne->process_state != dead_process);

    /* NOTE: the order of the following statements is very important */

    if (ne == ee) {
        declare_error(invalidaccess);
    }

    if (ne->process_state == zombie_process) {
        struct object r;
        r = ne->terminal_value;
        object_incref(&r);
        object_decref(process);
        *process = r;
        JUMP_OLD;
    } else if (estack_cnt == 0 || estack_ob1.type == operator_type) {
        check_estackoverflow(2);

        estack_cnt = 1;
        clear_object(&estack_ob1);

        adj_estack(1);
        estack_p = flush_stdfile;
        estack_cnt = 1;
        set_object_from_ref(&estack_ob1, ee->psstdout);
        object_incref(&estack_ob1);

        JUMP_NEW;
    } else {
        adj_estack(1);
        ee->process_state = process_wait;
        STOP;
    }
}


static int 
killprocess_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct execution_environment *ne;
    register int isme;

    /* process => - */

    check_ostackunderflow(1);

    process = &ee->ostack_ptr[-1];

    if (process->type != process_type) {
        declare_error(typecheck);
    }

    ne = (struct execution_environment *) entity_addr(*process);

    assert(ne->process_state != dead_process);

    /* NOTE: the order of the following statements is very important */

    isme = kill_one_process(ne);

    object_decref(process);
    adj_ostack(-1);

    if (isme) {
        declare_error(killprocess);
    }

    JUMP_OLD;
}

static int 
currentprocess_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;

    /* - => process */

    check_ostackoverflow(1);

    process = ee->ostack_ptr;

    set_typed_entity_object(process, process_type, ee);
    if (softcount_of(*process) == refcount_of(*process))
        process->soft = TRUE;

    object_incref(process);
    adj_ostack(1);
    JUMP_OLD;
}


static int 
newprocessgroup_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    ee->pgnext->pgprev = ee->pgprev;
    ee->pgprev->pgnext = ee->pgnext;
    ee->pgnext = ee;
    ee->pgprev = ee;

    JUMP_OLD;
}


static int 
killprocessgroup_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct execution_environment *ne;
    register int metoo;

    /* process => - */

    check_ostackunderflow(1);

    process = &ee->ostack_ptr[-1];

    if (process->type != process_type) {
        declare_error(typecheck);
    }

    ne = (struct execution_environment *) entity_addr(*process);

    assert(ne->process_state != dead_process);

    /* NOTE: the order of the following statements is very important */

    metoo = kill_process_group(ne);

    object_decref(process);
    adj_ostack(-1);

    if (metoo) {
        declare_error(killprocess);
    }

    JUMP_OLD;
}


static int 
pause_prim(ee)
    register struct execution_environment *ee;
{
    extern int current_timeout;

    /* - => - */

    if (should_process_pause()) {
        register PSFILE *f;

        f = corpus_of(ee->psstdout)->corpus.file.outbuf;
        if (f != NULL && psio_availoutputbytes(f) > 0) {
            estack_p = flush_stdfile;
            estack_cnt = 1;
            set_object_from_ref(&estack_ob1, ee->psstdout);
            object_incref(&estack_ob1);
            JUMP_NEW;
        }

        STOP;
    }

    current_timeout = ee->timeout;
    ee->timedout = FALSE;
    JUMP_OLD;
}


/*
 * An implementation of the NeWS sleep primitive done with block and wakeup
 * handlers.
 */
/* ARGSUSED */
static void
msleep_AlarmHandler(ee, time)
    struct execution_environment *ee;
    unsigned long time;
{
    RemoveAlarmHandler(msleep_AlarmHandler, (char *) ee);
    ee->process_state = runnable_process;
    enqueue_runnable(ee, TRUE);
    return;
}


/*
 * If this processes sleep is interupted for some reason, and the alarm
 * needs to be removed, this routine can be called.  It is used for things
 * like cleaning up when a sleeping processes is killed, etc.
 */
void
timer_interupted(ee)
    struct execution_environment *ee;
{
    RemoveAlarmHandler(msleep_AlarmHandler, (char *) ee);
    return;
}


static int
sleep_prim(ee)
    struct execution_environment *ee;
{
    register struct object *timeobj;
    register enum error_type err;
    TimeStamp t;

    /* interval (same as return of currenttime) => - */

    check_ostackunderflow(1);

    timeobj = &ee->ostack_ptr[-1];

    err = ValidateTimeObj(timeobj, FALSE);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }
    
    t = TimeObjToTimeStamp(timeobj);
    RegisterAlarmHandler(msleep_AlarmHandler, (char *) ee, t, time_0);

    ee->process_state = time_wait;

    object_decref(timeobj);
    adj_ostack(-1);

    estack_p = flush_stdfile;
    estack_cnt = 1;
    set_object_from_ref(&estack_ob1, ee->psstdout);
    object_incref(&estack_ob1);

    JUMP_NEW;
}


#ifdef notdef


static int 
setautobind_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *boolean;

    /* boolean => - */

    check_ostackunderflow(1);

    boolean = &ee->ostack_ptr[-1];

    if (boolean->type != boolean_type) {
        declare_error(typecheck);
    }

    ee->autobind = (boolean->value.boolean ? 1 : 0);

    adj_ostack(-1);
    JUMP_OLD;
}


static int 
currentautobind_prim(ee)
    register struct execution_environment *ee;
{
    /* - => boolean */

    check_ostackoverflow(1);

    set_boolean_object(ee->ostack_ptr, ee->autobind);

    adj_ostack(1);
    JUMP_OLD;
}


#endif /* notdef */


static int
getprocesses_prim(ee)
    struct execution_environment *ee;
{
    register struct execution_environment  *pgrp, *pnext, *pee, *pzombie;
    register struct object		   *proc_ptr, *oproc_ptr, *pg_ptr;
    struct corpus	*all_procs, *all_pgs;
    struct object	all_proc_array, all_pg_array;
    register int	num_pgs, num_live_procs, num_zombies, num_procs;
    register int	num_procs_in_pg, proc_count;

    /* - => array_of_procs */

    check_ostackoverflow(1);

    /* Figure out how many processes are actually out there */
 
    num_procs = 0;
    pee = pq_head(all_processes);
    while (pee != NULL) {
        num_procs++;
        pee = pq_next(pee,allq);
    }

    /*
     * First, put all of the active processes into a single
     * array collated by process groups.  Active processes
     * are identified by the pgnext field (next process in
     * process group) being non-zero.  Also, create a linked
     * list of all of the zombie processes for later insertion.
     */

    all_procs = new_composite(current_pool, &all_proc_array,
			      array_type, num_procs, (char *)NULL);
    if (all_procs == NULL) {
	declare_error(VMerror);
    }

    proc_ptr = all_procs->corpus.array.objects;
    pzombie = 0;
    num_live_procs = 0;
    num_pgs = 0;
    num_zombies = 0;

    for (pee = pq_head(all_processes); pee; pee = pq_next(pee,allq)) {
	if (pee->pgnext) {
	    pgrp   = pee;
	    oproc_ptr = proc_ptr;
	    do {
		assert(num_live_procs < num_procs);
		set_typed_entity_object(proc_ptr, process_type, pgrp);
		if (pgrp->refcount == pgrp->softcount)
		    proc_ptr->soft = TRUE;
		object_incref(proc_ptr);
		++num_live_procs;
		++proc_ptr;

		/* zero pgnext so we think this process is dead */
		pnext = pgrp->pgnext;
		pgrp->pgnext = 0;
		pgrp = pnext;
	    } while (pgrp != pee);

	    /*
	     * Increment number of process groups and store
	     * the size of this one for future reference.
	     */
	    ++num_pgs;
	    oproc_ptr->value.integer = proc_ptr - oproc_ptr;
	} else if (pee->process_state == zombie_process) {
	    pee->pgnext = pzombie;
	    pzombie = pee;
	    ++num_zombies;
	} /* else the process is part of a process group already collected. */
    }
    assert(num_live_procs + num_zombies == num_procs);

    /* Restore the pgnext fields of all of the "live" processes. */

    for (pee = pq_head(all_processes); pee; pee = pq_next(pee,allq)) {
	if (pee->pgprev && !pee->pgnext) {
	    pgrp = pee;
	    do {
		pgrp->pgprev->pgnext = pgrp;
		pgrp = pgrp->pgprev;
	    } while (pgrp != pee);
	}
    }

    /*
     * Now all of our processes are collected, create an array
     * of subarrays pointing at each process group in the main array.
     */
    all_pgs = new_composite(current_pool, &all_pg_array, array_type,
			    num_pgs + num_zombies, (char *)NULL);
    if (all_pgs == NULL) {
	while (num_zombies > 0) {
	    pnext = pzombie->pgnext;
	    pzombie->pgnext = 0;
	    pzombie = pnext;
	}
	object_decref(&all_proc_array);
	declare_error(VMerror);
    }

    pg_ptr = all_pgs->corpus.array.objects;

    proc_ptr = all_procs->corpus.array.objects;

    /* First put all of the live process groups in the array. */

    proc_count = num_live_procs;
    while (proc_count > 0) {
	/* First find the size of the process group. */
	num_procs_in_pg = proc_ptr->value.integer;
	proc_ptr->value.integer = 0;

	/* Next assign the subarray. */
	*pg_ptr = all_proc_array;
	pg_ptr->value.subarray.start =
	    proc_ptr - all_procs->corpus.array.objects;
	pg_ptr->value.subarray.length = num_procs_in_pg;
	object_incref(pg_ptr);
	++pg_ptr;

	/*
	 * Then move to the next process group and restore the
	 * value field of the previous array entry.
	 */
	proc_ptr += num_procs_in_pg;
	proc_count -= num_procs_in_pg;
    }
    assert(proc_count == 0);
    assert(pg_ptr == all_pgs->corpus.array.objects + num_pgs);
    assert(proc_ptr == all_procs->corpus.array.objects + num_live_procs);

    /* Next put all of the zombies in as single process groups. */

    proc_count = num_zombies;
    while (proc_count > 0) {
	/* First assign the zombie. */
	set_typed_entity_object(proc_ptr, process_type, pzombie);
	if (pzombie->refcount == pzombie->softcount)
	    proc_ptr->soft = TRUE;
	object_incref(proc_ptr);

	/* Next assign the subarray. */
	*pg_ptr = all_proc_array;
	pg_ptr->value.subarray.start =
	    proc_ptr - all_procs->corpus.array.objects;
	pg_ptr->value.subarray.length = 1;
	object_incref(pg_ptr);
	++pg_ptr;

	/*
	 * Then move to the next zombie and restore the
	 * pgnext field of the current zombie.
	 */
	pnext = pzombie->pgnext;
	pzombie->pgnext = 0;
	pzombie = pnext;
	proc_ptr++;
	proc_count--;
    }
    assert(proc_count == 0);
    assert(pg_ptr == all_pgs->corpus.array.objects
		   + all_pg_array.value.subarray.length);
    assert(proc_ptr == all_procs->corpus.array.objects
		     + all_proc_array.value.subarray.length);
    object_decref(&all_proc_array);

    *ee->ostack_ptr = all_pg_array;

    adj_ostack(1);
    JUMP_OLD;
}


static int 
getprocessgroup_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    register struct execution_environment *ne;
    register enum error_type err;
    struct object newobj;

    /* process => array_of_processes */

    check_ostackunderflow(1);

    process = &ee->ostack_ptr[-1];

    if (process->type != process_type) {
        declare_error(typecheck);
    }

    ne = (struct execution_environment *) entity_addr(*process);

    assert(ne->process_state != dead_process);

    err = get_processgroup_as_object(ne, &newobj);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(process);
    *process = newobj;
    JUMP_OLD;
}

#ifdef DEBUG
static
movestacks_prim(ee)
    register struct execution_environment *ee;
{
    extern int stackoverflow_debug_flag;
    check_ostackunderflow(1);

    stackoverflow_debug_flag = ee->ostack_ptr[-1].value.boolean;

    adj_ostack(-1);
    JUMP_OLD;
}
#endif


void
initialize_ps_process()
{
#ifdef DEBUG
    define_operator("movestacks", movestacks_prim);
#endif

#ifdef notdef
    define_operator("setautobind", setautobind_prim);
    define_operator("currentautobind", currentautobind_prim);
#endif /* notdef */

    define_debug_operator("getprocesses", getprocesses_prim);
    define_debug_operator("getprocessgroup", getprocessgroup_prim);
}



dno_ps_proc(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("fork", fork_prim, NeWSPackage);
    define_package_operator("suspendprocess", suspendprocess_prim, NeWSPackage);
    define_package_operator("continueprocess", continueprocess_prim,
	NeWSPackage);
    define_package_operator("waitprocess", waitprocess_prim, NeWSPackage);
    define_package_operator("killprocess", killprocess_prim, NeWSPackage);

    define_package_operator("currentprocess", currentprocess_prim, NeWSPackage);

    define_package_operator("newprocessgroup", newprocessgroup_prim,
	NeWSPackage);
    define_package_operator("killprocessgroup", killprocessgroup_prim,
	NeWSPackage);

    define_package_operator("pause", pause_prim, NeWSPackage);
    define_package_operator("sleep", sleep_prim, NeWSPackage);
}
