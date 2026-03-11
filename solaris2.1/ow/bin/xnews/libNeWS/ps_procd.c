#ident "@(#)ps_procd.c	24.30 92/02/03 LIBNEWS SMI"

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


#define ix_BindOverride         0
#define ix_CurrentVM            1
#define ix_DictionaryStack      2
#define ix_DictStackLock        3
#define ix_ErrorDetailLevel     5
#define ix_EventQueue           6
#define ix_Execee               7
#define ix_ExecutionStack       8
#define ix_GraphicsState        9
#define ix_Interests            10
#define ix_OperandStack         11
#define ix_PackedArrays         12
#define ix_Priority             13
#define ix_PrivateVM            14
#define ix_ProcessGroup         15
#define ix_ProcessName          16
#define ix_SendContexts         17
#define ix_SendStack            18
#define ix_State                19
#define ix_Stderr               20
#define ix_Stdout               21
#define ix_dollarerror          22
#define ix_errordict            23
#define ix_userdict             24
#define ix_EStackEdit		25
#define ix_DStackEdit		26
#define ix_AutoBind             27
#define ix_PackageStack         28
#define ix_OverrideDict         29
#define ix_TerminalValue        30

extern char *process_state_name();
extern void extract_execee();
extern void get_packagestack_as_object();


static enum error_type
procaccess(ee, proc, which, value)
    register struct execution_environment *ee;
    register struct execution_environment *proc;
    register int which;
    register struct object *value;
{
    enum error_type err;

    switch (which) {

    case GET_MAGIC(ix_BindOverride):
        set_boolean_object(value, proc->bindoverride);
        break;

    case SET_MAGIC(ix_BindOverride):
	if (value->type != boolean_type)
	     return typecheck_error_code;

        proc->bindoverride = value->value.boolean;
        break;

    case GET_MAGIC(ix_CurrentVM):
	set_object_from_ref(value, proc->currentvm);
	object_incref(value);
	break;

    case SET_MAGIC(ix_CurrentVM):
	if (value->type != vm_type)
	    return typecheck_error_code;

	decref(proc->currentvm);
	proc->currentvm = getref(value);
	incref(proc->currentvm);

	if (proc == ee) {
	    current_vm = ee->currentvm; /* not a counted reference */
	    current_pool = corpus_of(ee->currentvm)->corpus.vm.vm_pool;
	    (void) pset_default_pool(current_pool);
	}
	break;

    case GET_MAGIC(ix_DictionaryStack):
        clear_object(value);
        get_dstack_as_object(proc, value);
        break;

    case SET_MAGIC(ix_DictionaryStack): 
        err = set_dstack_from_object(proc, value);

	if(err != no_error_code)
	  return err;
        break;

    case GET_MAGIC(ix_DictStackLock):
        clear_object(value);
        set_integer_object(value, proc->dstack_lock);
        break;

    case SET_MAGIC(ix_DictStackLock):
	if (value->type != integer_type)
	    return typecheck_error_code;

        if(value->value.integer < 1)
            return rangecheck_error_code;

        if (proc->dstack_ptr - proc->dstack_base < value->value.integer)
            return rangecheck_error_code;
         
	proc->dstack_lock = value->value.integer;
        break;

    case GET_MAGIC(ix_ErrorDetailLevel):
	set_integer_object(value, proc->detail_desired);
	break;

    case SET_MAGIC(ix_ErrorDetailLevel):
	if (value->type != integer_type)
	    return typecheck_error_code;

	proc->detail_desired = value->value.integer;
	break;

    case GET_MAGIC(ix_EventQueue): 
        clear_object(value);
        err = get_EventQueue_as_object(proc, value);

        if (err != no_error_code)
	  return err;
        break;

    case SET_MAGIC(ix_EventQueue):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Execee):
        extract_execee(proc, value);
        object_incref(value);
        break;

    case SET_MAGIC(ix_Execee):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_ExecutionStack):
        clear_object(value);
        get_estack_as_object(proc, value);
        break;

    case SET_MAGIC(ix_ExecutionStack):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_GraphicsState): {
           REF newGC;

	   if (proc->process_state != zombie_process) {
	     newGC = cs_create_copy_of_context(gc_ref(proc->gontext));

	     set_object_from_ref(value, newGC);
	   } else {
	     clear_object(value);
	   }
       }
       break;
    
    case SET_MAGIC(ix_GraphicsState): {
            GRAPHICS_CONTEXT gsaved;
            GRAPHICS_CONTEXT gc = gc_ref(proc->gontext);

	   if (proc->process_state == zombie_process) 
                return invalidaccess_error_code;

            if (value->type != cs_gc_type)
                return typecheck_error_code;

            gsaved = gc->gsaved;
            gc->gsaved = 0;

            cs_copy_context(getref(value), proc->gontext);

            gc_ref(proc->gontext)->gsaved = gsaved;
	  }
	break;

    case GET_MAGIC(ix_Interests): {
        REF int_il;
        register int int_n;
        register struct corpus *int_c;
        register struct object *int_dest;

        int_il = proc->interests;
        int_n = 0;
        while (corpus_of(int_il)) {
		int_il = corpus_of(int_il)->corpus.event.next;
		int_n++;
        }

        int_c = new_composite(current_pool, value,
            array_type, int_n, (char *) NULL);

        if (int_c == NULL)
            return VMerror_error_code;

        int_dest = int_c->corpus.array.objects;

        int_il = proc->interests;
        while (int_n-- > 0) {
            set_object_from_ref(int_dest, int_il);
            object_incref(int_dest);
            int_il = corpus_of(int_il)->corpus.event.next;
            int_dest++;
        }
        } break;

    case SET_MAGIC(ix_Interests):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_OverrideDict):
        set_object_from_ref(value, proc->override_dict);
        object_incref(value);
        break;

    case SET_MAGIC(ix_OverrideDict):
        if ((is_dict(value) == 0) && (value->type != null_type))
           return typecheck_error_code;

      	decref(proc->override_dict);
	proc->override_dict = getref(value);
	incref(proc->override_dict);

	if (proc == ee) {
          /* REMIND siegel: cleanup before decref? */
	  cleanup_bypass(ee);

	  if (is_dict(value))
	    setup_bypass(ee);
	}

        break;

    case GET_MAGIC(ix_OperandStack):
        clear_object(value);
        get_ostack_as_object(proc, value);
        break;

    case SET_MAGIC(ix_OperandStack): 
        {
            enum error_type err;
            err = set_ostack_from_object(proc, value);

            if(err != no_error_code)
                return err;
        }
        break;

    case GET_MAGIC(ix_PackedArrays):
        set_boolean_object(value, proc->packedarrays);
        break;

    case SET_MAGIC(ix_PackedArrays):
	if (value->type != boolean_type)
	    return typecheck_error_code;

        proc->packedarrays = value->value.boolean;
        break;

    case GET_MAGIC(ix_PackageStack):
        clear_object(value);
        get_packagestack_as_object(proc, value);
	break;

    case SET_MAGIC(ix_PackageStack):
	return invalidaccess_error_code;
	break;

    case GET_MAGIC(ix_Priority):
	set_integer_object(value, proc->priority);
	break;

    case SET_MAGIC(ix_Priority):
	if (value->type != integer_type)
	    return typecheck_error_code;

	proc->priority = value->value.integer;
	break;

    case GET_MAGIC(ix_PrivateVM):
	set_object_from_ref(value, proc->privatevm);
	object_incref(value);
	break;

    case SET_MAGIC(ix_PrivateVM):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_ProcessGroup): {
            enum error_type err;

            err = get_processgroup_as_object(proc,value);
            if (err != no_error_code)
                return err;
        }
        break;

    case SET_MAGIC(ix_ProcessGroup):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_ProcessName):
	*value = proc->process_name;
	object_incref(value);
	break;

    case SET_MAGIC(ix_ProcessName):
	if (!is_string_type(value->type))
	    return typecheck_error_code;

	object_decref(&proc->process_name);
	proc->process_name = *value;
	object_incref(&proc->process_name);
	break;

    case GET_MAGIC(ix_SendContexts):
    case GET_MAGIC(ix_SendStack):
	{
            extern int send_cont();
	    struct dstack_ent *dss;
	    struct corpus *arrayc;
	    register struct estack_ent *es;
	    register struct object *base;
	    int size;

	    if (proc->dstack_send > 0) {
	      size = 0;
	      for (es=proc->estack_ptr; es >= proc->estack_base; es--)
		if (es->p == send_cont)
		  size++;

	      arrayc = new_composite(current_pool, value, array_type,
				     size, (char *)NULL);
	      if (arrayc == NULL)
		return VMerror_error_code;
	      
	      base = arrayc->corpus.array.objects;
	      
	      for (es = proc->estack_ptr; es >= proc->estack_base; es--)
		if (es->p == send_cont && es->ob1.type == obptr_type) {
		  dss = es->ob1.value.obptr;
		  
		  set_object_from_ref(base, dss[es->ob3.value.integer-1]);
		  object_incref(base);
		  base++;
		}
	      set_object_from_ref(base, ee->dstack_base[ee->dstack_lock-1].dict);
	      object_incref(base);
	    } else {
	      if (new_composite(current_pool, value, array_type,
				0, (char *)NULL) == NULL)
		return VMerror_error_code;
	    }

	    /*
	     * SendContexts comes out opposite to the order of all the
	     * other process stacks.  SendStack reverses the order.
	     * Must do the SendContexts order, then reverse it, because
	     * of the peculiarity of the highest send_execution in the
	     * execution stack.
	     */
	    if (which == GET_MAGIC(ix_SendStack)) {
		struct object temp;
		int here;

		base = corpus_of(*value)->corpus.array.objects;

		for (here=0; here<(int)value->value.subarray.length/2; here++) {
		    temp = base[here];
		    base[here] = base[value->value.subarray.length-1-here];
		    base[value->value.subarray.length-1-here] = temp;
		}
	    }
	}
	break;

    case SET_MAGIC(ix_SendContexts):
        return invalidaccess_error_code;

    case SET_MAGIC(ix_SendStack):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_State):
        *value = new_name_from_str(process_state_name(proc));
	break;

    case SET_MAGIC(ix_State):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Stderr):
        set_object_from_ref(value, proc->psstderr);
        object_incref(value);
        value->executable = 0;
	break;

    case SET_MAGIC(ix_Stderr): {
	register struct corpus *stdo_file;

	if (!is_file_type(value->type))
	    return typecheck_error_code;

        stdo_file = corpus_of(*value);

        if (stdo_file->corpus.file.outbuf == NULL)
            return invalidfileaccess_error_code;

        decref(proc->psstderr);
        proc->psstderr = getref(value);
        incref(proc->psstderr);
	} break;

    case GET_MAGIC(ix_Stdout):
        set_object_from_ref(value, proc->psstdout);
        object_incref(value);
        value->executable = 0;
	break;

    case SET_MAGIC(ix_Stdout): {
	register struct corpus *stdo_file;

	if (!is_file_type(value->type))
	    return typecheck_error_code;

        stdo_file = corpus_of(*value);

        if (stdo_file->corpus.file.outbuf == NULL)
            return invalidfileaccess_error_code;

        decref(proc->psstdout);
        proc->psstdout = getref(value);
        incref(proc->psstdout);
	} break;

    case GET_MAGIC(ix_TerminalValue):
        *value = proc->terminal_value;
        object_incref(value);
        break;

    case SET_MAGIC(ix_TerminalValue):
        if (value->type != null_type)
	  return invalidaccess_error_code;

	if (proc->terminal_value.type != null_type) {
	  object_decref(&proc->terminal_value);
	  clear_object(&proc->terminal_value);
	}
	break;

    case GET_MAGIC(ix_dollarerror):
	set_object_from_ref(value, proc->dollar_error);
	object_incref(value);
	break;

    case SET_MAGIC(ix_dollarerror):
	if (value->type != dictionary_type)
	    return typecheck_error_code;

	decref(proc->dollar_error);
	proc->dollar_error = getref(value);
	incref(proc->dollar_error);
	break;

    case GET_MAGIC(ix_errordict):
	set_object_from_ref(value, proc->errordict);
	object_incref(value);
	break;

    case SET_MAGIC(ix_errordict):
	if (value->type != dictionary_type)
	    return typecheck_error_code;

	decref(proc->errordict);
	proc->errordict = getref(value);
	incref(proc->errordict);
	break;

    case GET_MAGIC(ix_userdict):
        /*
         * Is ee->dstack_userdict valid (in other words, is there
         * really a userdict)?
         */
        if (proc->dstack_ptr <= proc->dstack_userdict) {
            clear_object(value);
        } else {
            set_object_from_ref(value, proc->dstack_userdict->dict);
            object_incref(value);
        }
        break;

    case SET_MAGIC(ix_userdict):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_AutoBind):
        set_boolean_object(value, proc->autobind);
        break;

    case SET_MAGIC(ix_AutoBind):
	if (value->type != boolean_type)
	     return typecheck_error_code;

        proc->autobind = value->value.boolean;
        break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


enum error_type
estack_insert(ee, i, src)
    register struct execution_environment *ee;
    register int i;
    register struct object *src;
{
    struct estack_ent new;
    register struct estack_ent *p;

    /* CONVERT src INTO new */

    if (src->type != operator_type && !is_array_type(src->type)) {
        return typecheck_error_code;
    }

    if (is_array_type(src->type)) {
        register struct corpus *c;
        register struct object *o;
        register int l;

        c = corpus_of(*src);
        o = c->corpus.array.objects + src->value.subarray.start;
        l = src->value.subarray.length - 1;

        if (o[0].type != operator_type) {
            return typecheck_error_code;
        }

        if (l < 0 || l > 4) {
            return limitcheck_error_code;
        }

        new.p = o[0].value.def->function;
        new.cnt = l;
        switch (l) {
        case 4: new.ob4 = o[4];
        case 3: new.ob3 = o[3];
        case 2: new.ob2 = o[2];
        case 1: new.ob1 = o[1];
        case 0: break;
        }
    } else {
        new.p = src->value.def->function;
        new.cnt = 0;
    }

    /* INSERT new INTO estack AFTER POSITION i */

    p = ee->estack_base + i + 1;

    xnewscopy((char *) (p+1), (char *) p, ee->estack_ptr - p);
    ee->estack_ptr++;

    *p = new;

    switch (p->cnt) {
    case 4: object_incref(&p->ob4);
    case 3: object_incref(&p->ob3);
    case 2: object_incref(&p->ob2);
    case 1: object_incref(&p->ob1);
    case 0: break;
    }

    return no_error_code;
}


enum error_type
estack_delete(ee, i)
    register struct execution_environment *ee;
    register int i;
{
    register struct estack_ent *p;

    /* DELETE POSITION i FROM estack */

    p = ee->estack_base + i;

    if (unwind_one(ee, p)) {
        return invalidaccess_error_code;
    }

    xnewscopy((char *) p, (char *) (p+1), 
	    (ee->estack_ptr - (p + 1)) * sizeof(struct estack_ent));
    ee->estack_ptr--;

    return no_error_code;
}


enum error_type
dstack_insert(ee, i, src)
    register struct execution_environment *ee;
    register int i;
    register struct object *src;
{
    return unimplemented_error_code;
}


enum error_type
dstack_delete(ee, i)
    register struct execution_environment *ee;
    register int i;
{
    return unimplemented_error_code;
}


static enum error_type
estack_edit(ee, proc, which, value)
    register struct execution_environment *ee;
    register struct execution_environment *proc;
    register int which;
    register struct object *value;
{
    register struct corpus *c;
    register struct object *o;
    register int h;

    switch (which) {

    case GET_MAGIC(ix_EStackEdit):
        clear_object(value);
        return no_error_code;

    case SET_MAGIC(ix_EStackEdit):
        if (ee->is_debugger == FALSE) {
            return invalidaccess_error_code;
        }

        if (ee == proc) {
            return invalidaccess_error_code;
        }

        if (!is_array_type(value->type) && value->type != null_type) {
            return typecheck_error_code;
        }

        if (value->type == null_type || value->value.subarray.length < 1) {
            return no_error_code;
        }

        c = corpus_of(*value);
        o = c->corpus.array.objects + value->value.subarray.start;

        if (o[0].type != integer_type) {
            return typecheck_error_code;
        }

        h = proc->estack_ptr - proc->estack_base;

        switch (o[0].value.integer) {
        case 0: /* insert i [proto estack entry] */
            {
                register int i;
                register enum error_type err;

                if (value->value.subarray.length != 3) {
                    return rangecheck_error_code;
                }

                if (o[1].type != integer_type) {
                    return typecheck_error_code;
                }

                i = o[1].value.integer;

                if (i < 0 || i >= h) {
                    return rangecheck_error_code;
                }

                if (proc->estack_ptr >= proc->estack_limit
                        && grow_estack(proc, 1)) {
                    return VMerror_error_code;
                }

                err = estack_insert(proc, i, &o[2]);

                return err;
            }

        case 1: /* delete i */
            {
                register int i;
                register enum error_type err;

                if (value->value.subarray.length != 2) {
                    return rangecheck_error_code;
                }

                if (o[1].type != integer_type) {
                    return typecheck_error_code;
                }

                i = o[1].value.integer;

                if (i <= 0 || i >= h) {
                    return rangecheck_error_code;
                }

                err = estack_delete(proc, i);

                return err;
            }

        default:
            return invalidaccess_error_code;
        }

    default:
        return unregistered_error_code;
    }
}


static enum error_type
dstack_edit(ee, proc, which, value)
    register struct execution_environment *ee;
    register struct execution_environment *proc;
    register int which;
    register struct object *value;
{
    register struct corpus *c;
    register struct object *o;

    switch (which) {

    case GET_MAGIC(ix_DStackEdit):
        clear_object(value);
        return no_error_code;

    case SET_MAGIC(ix_DStackEdit):
        if (ee->is_debugger == FALSE) {
            return invalidaccess_error_code;
        }

        if (ee == proc) {
            return invalidaccess_error_code;
        }

        if (!is_array_type(value->type) && value->type != null_type) {
            return typecheck_error_code;
        }

        if (value->type == null_type || value->value.subarray.length < 1) {
            return no_error_code;
        }

        c = corpus_of(*value);
        o = c->corpus.array.objects + value->value.subarray.start;

        if (o[0].type != integer_type) {
            return typecheck_error_code;
        }

        switch (o[0].value.integer) {
        case 0: /* insert */
            {
                register int h;
                register int i;
                register enum error_type err;

                if (value->value.subarray.length != 3) {
                    return rangecheck_error_code;
                }

                if (o[1].type != integer_type) {
                    return typecheck_error_code;
                }

                i = o[1].value.integer;
                h = proc->dstack_ptr - proc->dstack_base;

                if (i < 0 || i > h) {
                    return rangecheck_error_code;
                }

                if (grow_dstack(proc, 1)) {
                    return VMerror_error_code;
                }

                err = dstack_insert(proc, i, &o[2]);

                return err;
            }

        case 1: /* delete */
            {
                register int h;
                register int i;
                register enum error_type err;

                if (value->value.subarray.length != 2) {
                    return rangecheck_error_code;
                }

                if (o[1].type != integer_type) {
                    return typecheck_error_code;
                }

                i = o[1].value.integer;
                h = proc->dstack_ptr - proc->dstack_base;

                if (i < 0 || i >= h) {
                    return rangecheck_error_code;
                }

                err = dstack_delete(proc, i);

                return err;
            }

        default:
            return invalidaccess_error_code;
        }

    default:
        return unregistered_error_code;
    }
}


void
initialize_ps_processdict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 30, (char *)NULL);

    magicdict_table[(int) process_type] = md;

    define_magic("AutoBind",            md, procaccess,  ix_AutoBind);
    define_magic("BindOverride",        md, procaccess,  ix_BindOverride);
    define_magic("CurrentVM",           md, procaccess,  ix_CurrentVM);
    define_magic("DStackEdit",          md, dstack_edit, ix_DStackEdit);
    define_magic("DictionaryStack",     md, procaccess,  ix_DictionaryStack);
    define_magic("DictionaryStackLock", md, procaccess,  ix_DictStackLock);
    define_magic("EStackEdit",          md, estack_edit, ix_EStackEdit);
    define_magic("ErrorDetailLevel",    md, procaccess,  ix_ErrorDetailLevel);
    define_magic("EventQueue",          md, procaccess,  ix_EventQueue);
    define_magic("Execee",              md, procaccess,  ix_Execee);
    define_magic("ExecutionStack",      md, procaccess,  ix_ExecutionStack);
    define_magic("GraphicsState",       md, procaccess,  ix_GraphicsState);
    define_magic("Interests",           md, procaccess,  ix_Interests);
    define_magic("OperandStack",        md, procaccess,  ix_OperandStack);
    define_magic("OverrideDict",        md, procaccess,  ix_OverrideDict);
    define_magic("PackedArrays",        md, procaccess,  ix_PackedArrays);
    define_magic("PackageStack",        md, procaccess,  ix_PackageStack);
    define_magic("Priority",            md, procaccess,  ix_Priority);
    define_magic("PrivateVM",           md, procaccess,  ix_PrivateVM);
    define_magic("ProcessGroup",        md, procaccess,  ix_ProcessGroup);
    define_magic("ProcessName",         md, procaccess,  ix_ProcessName);
    define_magic("SendContexts",        md, procaccess,  ix_SendContexts);
    define_magic("SendStack",           md, procaccess,  ix_SendStack);
    define_magic("State",               md, procaccess,  ix_State);
    define_magic("Stderr",              md, procaccess,  ix_Stderr);
    define_magic("Stdout",              md, procaccess,  ix_Stdout);
    define_magic("TerminalValue",       md, procaccess,  ix_TerminalValue);
    define_magic("$error",              md, procaccess,  ix_dollarerror);
    define_magic("errordict",           md, procaccess,  ix_errordict);
    define_magic("userdict",            md, procaccess,  ix_userdict);
}



dno_ps_procd(NeWSPackage)
    DICT *NeWSPackage;
{
    struct object o;

    set_integer_object(&o, 100);
    define_object(NeWSPackage, "SystemPriority", o);

    set_integer_object(&o, 0);
    define_object(NeWSPackage, "UserPriority", o);
}
