#ident "@(#)ps_monitor.c	24.9 91/07/06 LIBNEWS SMI"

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


static int
createmonitor_prim(ee)
    register struct execution_environment *ee;
{
    REF             mon;

    /* - => monitor */

    check_ostackoverflow(1);

    mon = pnew(current_pool, monitor_type, 0);

    if (is_ref_zero(mon)) {
        declare_error(VMerror);
    }
    set_object_from_ref(ee->ostack_ptr, mon);

    adj_ostack(1);

    JUMP_OLD;
}

int
monitor_cont(ee)        /* mon */
    register struct execution_environment *ee;
{
    register struct object *mon;

    mon = &estack_ob1;

    notify_monitor_waiters(mon);

    object_decref(mon);

    JUMP_OLD;
}

static int
monitor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *proc;
    register struct object *mon;
    register struct corpus *c;

    /* monitor proc => - */

    check_ostackunderflow(2);

    proc = ee->ostack_ptr - 1;
    mon = proc - 1;

    if ((!is_array_type(proc->type) && !is_packedarray_type(proc->type)) ||
        mon->type != monitor_type) {
        declare_error(typecheck);
    }
    c = corpus_of(*mon);

    if (c->corpus.monitor.holder == 0 || c->corpus.monitor.holder == ee) {
        check_estackoverflow(2);

        adj_ostack(-2);

        c->corpus.monitor.holder = ee;
        c->corpus.monitor.reentry_depth++;

        estack_p = monitor_cont;
        estack_cnt = 1;
        estack_ob1 = *mon;

        adj_estack(1);
        estack_p = object_exec_type_table[proc->type];
        estack_cnt = 1;
        estack_ob1 = *proc;

        JUMP_NEW;
    } else {        /* monitor is held by some other process... */
        ee->process_state = monitor_wait;
        adj_estack(1);
        STOP;
    }
}


static int
monitorlocked_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *mon;
    register struct corpus *c;
    register int locked;

    /* monitor => boolean */

    check_ostackunderflow(1);

    mon = ee->ostack_ptr - 1;

    if (mon->type != monitor_type) {
        declare_error(typecheck);
    }

    c = corpus_of(*mon);

    locked = c->corpus.monitor.holder != NULL;

    object_decref(mon);

    set_boolean_object(mon, locked);

    JUMP_OLD;
}


void
initialize_ps_monitor()
{
    define_debug_operator(".monitor_cont", monitor_cont);
}


dno_ps_monitor(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("createmonitor", createmonitor_prim, NeWSPackage);
    define_package_operator("monitor", monitor_prim, NeWSPackage);
    define_package_operator("monitorlocked", monitorlocked_prim, NeWSPackage);
}

