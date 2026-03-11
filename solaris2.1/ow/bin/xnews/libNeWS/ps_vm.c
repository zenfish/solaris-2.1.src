#ident "@(#)ps_vm.c	24.20 91/07/06 LIBNEWS SMI"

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
#include <NeWS/svrstr.h>
#include <nucleus/account.h>

static char shared_pool_name[] = "Shared VM";
static Pool *shared_pool;
static REF shared_vm;

static int 
save_prim(ee)
    register struct execution_environment *ee;
{
    register struct saveset *ss;

    /* - => save_obj */

    check_ostackoverflow(1);

    ss = (struct saveset *) palloc(ee->private_pool, sizeof(struct saveset));

    if (ss == NULL) {
        declare_error(VMerror);
    }

    /* BUG FIXED: save did not check for VMerror */

    MA_create(interpreter_family, save_set, sizeof(struct saveset));

    ss->used = 0;
    ss->level = gsave_level(ee);
    ss->next = ee->savelog;

    ee->savelog = ss;
    current_savelog = ss;

    set_typed_object(ee->ostack_ptr, save_type);
    ee->ostack_ptr->value.save.level = ss->level;

    ee->gontext = cs_gsave(ee->gontext);

    /* BUG NOT FIXED: cs_gsave crashes on VMerror */

    adj_ostack(1);

    JUMP_OLD;
}


static int 
restore_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *save;
    register int level;

    /*  save_obj => - */

    check_ostackunderflow(1);

    save = ee->ostack_ptr-1;

    if (save->type != save_type) {
        declare_error(typecheck);
    }

    /* REDBOOK COMPLIANCE: restore does not check for invalidrestore */
    /* REDBOOK COMPLIANCE: restore is not implemented as redbook requires */

    level = save->value.save.level;
    unwind_saveset(ee, level);

    assert(ee->savelog == NULL || ee->savelog->level < level);

    level = gsave_level(ee) - level;
    while (--level >= 0 && cs_grestoreable(ee->gontext)) {
        ee->gontext = cs_grestore(ee->gontext);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int 
vmstatus_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *r;
    int VMbreak;
    int assigned;
    int used;
    extern void palloc_status();

    /* - => assigned used VMbreak */

    check_ostackoverflow(3);

    r = ee->ostack_ptr;

    palloc_status(&VMbreak, &assigned, &used);

    set_integer_object(r,   assigned);
    set_integer_object(r+1, used);
    set_integer_object(r+2, VMbreak);

    adj_ostack(3);
    JUMP_OLD;
}


static int 
vm_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *name;
    register Pool *pool;
    REF tmpref;

    /* name => vm */

    check_ostackunderflow(1);

    name = ee->ostack_ptr-1;

    if (!is_string_type(name->type)) {
        declare_error(typecheck);
    }

    pool = new_pool((Pool *)NULL, 0, "New Pool");
    tmpref = pnew(pool, vm_type, corpus_size(vm));
    corpus_of(tmpref)->corpus.vm.vm_pool = pool;
    corpus_of(tmpref)->corpus.vm.vm_name = *name;

    name_pool(pool, name->value.substring.length,
              (corpus_of(*name)->corpus.string.chars +
               name->value.substring.start));

    set_object_from_ref(name, tmpref);

    JUMP_OLD;
}


static int 
renamevm_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *vmob;
    register struct object *name;
    register struct corpus *vm;

    /* vm name => vm */

    check_ostackunderflow(2);

    vmob = ee->ostack_ptr-2;
    name = ee->ostack_ptr-1;

    if (vmob->type != vm_type || !is_string_type(name->type)) {
        declare_error(typecheck);
    }

    vm = corpus_of(*vmob);

    object_decref(&vm->corpus.vm.vm_name);
    vm->corpus.vm.vm_name = *name;

    name_pool(vm->corpus.vm.vm_pool,
              vm->corpus.vm.vm_name.value.substring.length,
              (corpus_of(vm->corpus.vm.vm_name)->corpus.string.chars +
               vm->corpus.vm.vm_name.value.substring.start));

    /* BUG FIXED: renamevm decref'ed the vm object it returned */

    adj_ostack(-1);
    JUMP_OLD;
}

static int
setshared_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *bool;

    /* boolean => - */

    check_ostackunderflow(1);

    bool = ee->ostack_ptr-1;

    if (bool->type != boolean_type) {
        declare_error(typecheck);
    }

    decref(ee->currentvm);
    if (bool->value.boolean) {
	ee->currentvm = shared_vm;
    } else {
	ee->currentvm = ee->privatevm;
    }
    incref(ee->currentvm);

    current_vm = ee->currentvm; /* not a counted reference */
    current_pool = corpus_of(ee->currentvm)->corpus.vm.vm_pool;
    (void) pset_default_pool(current_pool);

    adj_ostack(-1);
    JUMP_OLD;
}

static int
currentshared_prim(ee)
    register struct execution_environment *ee;
{
    /* - => boolean */

    check_ostackoverflow(1);

    set_boolean_object(ee->ostack_ptr,
		       equal_ref(ee->currentvm, shared_vm) ? 1 : 0);

    adj_ostack(1);
    JUMP_OLD;
}

static int
soft_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *obj;
    register int soft;

    /* obj => boolean */

    check_ostackunderflow(1);

    obj = ee->ostack_ptr-1;
    soft = ref_is_soft(*obj);

    object_decref(obj);
    set_boolean_object(obj, soft);

    JUMP_OLD;
}


static int
soften_prim(ee)
    register struct execution_environment *ee;
{
    /* obj => soft_obj */
    check_ostackunderflow(1);
    soften(ee->ostack_ptr-1);
    JUMP_OLD;
}


static int
harden_prim(ee)
    register struct execution_environment *ee;
{
    /* obj => hard_obj */
    check_ostackunderflow(1);
    harden(ee->ostack_ptr-1);
    JUMP_OLD;
}


static int
refcnt_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *op;
    register int objrefcnt;
    register int objsoftrefcnt;

    /* obj => refcnt softrefcnt */

    check_ostackunderflow(1);
    check_ostackoverflow(1);

    op = ee->ostack_ptr-1;

    if (entity_has_refcount(*op)) {
        objrefcnt = entity_addr(*op)->refcount - 1;
        objsoftrefcnt = entity_addr(*op)->softcount;
        if (ref_is_soft(*op))
            --objsoftrefcnt;
    } else {
        objrefcnt = 0;
        objsoftrefcnt = 0;
    }

    object_decref(op);

    set_integer_object(op, objrefcnt);
    set_integer_object(op + 1, objsoftrefcnt);

    adj_ostack(1);

    JUMP_OLD;
}


static int
objectdump_prim(ee)
    register struct execution_environment *ee;
{
    register struct object	*ostack_ptr = ee->ostack_ptr;
    register PSFILE		*psf;
    register Family		*famptr;
    register unsigned		family, type, total_accounted = 0;
    unsigned			dummy, palloc_used;
    extern int			ALLOCATED;
    static char objformat[] = "  %9d bytes for %4d \"%s\" objects.\n";
    static char famformat[] = "\"%s\" family:\n";

    /* file => - */

    check_ostackunderflow(1);

    if (!is_file_type(ostack_ptr[-1].type)) {
	declare_error(typecheck);
    }

    if ((psf = corpus_of(ostack_ptr[-1])->corpus.file.outbuf) == NULL) {
	declare_error(invalidaccess);
    }

#ifndef NEWS_ONLY
    add_x_resources();
#endif

    for (family = 0; family < num_families; ++family) {
	famptr = &family_list[family];
	psio_fprintf(psf, famformat, famptr->family_name);
	for (type = 0; type < famptr->numtypes; ++type) {
	    if (famptr->type_name[type]) {
		psio_fprintf(psf, objformat,
			     famptr->memory[type],
			     famptr->number[type],
			     famptr->type_name[type]);
		total_accounted += famptr->memory[type];
	    }
	}
    }

    palloc_status(&dummy, &dummy, &palloc_used);

    psio_fprintf(psf, famformat, "Other");
    psio_fprintf(psf, objformat, psio_bufspace, psio_bufcount, "io buffer");
    total_accounted += psio_bufspace;
    psio_fprintf(psf, objformat, ALLOCATED, 0, "OpenFont overhead");
    total_accounted += ALLOCATED;
    psio_fprintf(psf, objformat,
		 palloc_used - total_accounted, 0, "UNACCOUNTED");

    object_decref(ostack_ptr-1);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
pooldump_prim(ee)
    register struct execution_environment *ee;
{
    register PSFILE *f;

    /* file int => - */

    check_ostackunderflow(2);

    if (!is_file_type(ee->ostack_ptr[-2].type)
	    || ee->ostack_ptr[-1].type != integer_type) {
	declare_error(typecheck);
    }

    if ((f = corpus_of(ee->ostack_ptr[-2])->corpus.file.outbuf) == 0) {
	declare_error(invalidaccess);
    }

    psio_setblockok(f);
    psio_flush(f);
    psio_clearblockok(f);

    if (psio_error(f)) {
	declare_error(ioerror);
    }

    dump_pages(psio_fileno(f), ee->ostack_ptr[-1].value.integer);

    object_decref(ee->ostack_ptr - 2);
    adj_ostack(-2);
    JUMP_OLD;
}


void
initialize_ps_vm()
{
    define_operator("save",     save_prim);     
    define_operator("restore",  restore_prim);  
    define_operator("vmstatus", vmstatus_prim); 
    define_operator("setshared", setshared_prim);
    define_operator("currentshared", currentshared_prim);

    define_debug_operator("refcnt",     refcnt_prim);   
    define_debug_operator("objectdump", objectdump_prim);   
    define_debug_operator("pooldump",   pooldump_prim);   

    shared_pool = new_pool((Pool *)NULL, 0, shared_pool_name);
    shared_vm = pnew(shared_pool, vm_type, 0);
    corpus_of(shared_vm)->corpus.vm.vm_pool = shared_pool;
    new_composite(shared_pool, &corpus_of(shared_vm)->corpus.vm.vm_name,
		  string_type, strlen(shared_pool_name), shared_pool_name);
}


dno_ps_vm(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("vm",       vm_prim, NeWSPackage);
    define_package_operator("renamevm", renamevm_prim, NeWSPackage);
    define_package_operator("soft",     soft_prim, NeWSPackage);
    define_package_operator("soften",   soften_prim, NeWSPackage);
    define_package_operator("harden",   harden_prim, NeWSPackage);
}
