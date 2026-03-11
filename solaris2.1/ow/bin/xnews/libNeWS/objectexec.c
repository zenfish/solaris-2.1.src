#ident "@(#)objectexec.c	24.19 91/07/06 LIBNEWS SMI"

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

psproc object_exec_type_table[maximum_type];


int
object_exec(ee) /* execee */
    register struct execution_environment *ee;
{
    struct object execee;
    execee = estack_ob1;

    OBJECT_EXEC(&execee, TRUE, FALSE, TRUE);
}


int
inputstream_exec(ee) /* execee */
    register struct execution_environment *ee;
{
    struct object execee;
    execee = estack_ob1;

    INPUTSTREAM_EXEC(&execee, TRUE, FALSE, FALSE, TRUE);
}


int
name_exec(ee) /* key */
    register struct execution_environment *ee;
{
    register struct object *key;
    register struct lookup_return *ret;
    struct lookup_return r;
    struct object execee;

    key = &estack_ob1;

    ret = find_obj_in_dictstack(ee, key, &r);

    if (ret == NULL) {
        declare_error(undefined);
    }

    if (ret->val->type == magic_variable_type) {
        register ENTITY *e;
        register enum error_type err;

        e = entity_addr(ret->dsent->dict);

        err = get_magic_variable(ee, e, ret->val, &execee);

        if (err != no_error_code) {
            handle_error(ee, err);
            JUMP_NEW;
        }
    } else {
        object_incref(ret->val);
        execee = *ret->val;
    }

    OBJECT_EXEC(&execee, TRUE, FALSE, TRUE);
}


void
initialize_objectexec()
{
    object_exec_type_table[array_type]       		 = array_exec;
    object_exec_type_table[array_readonly_type]       	 = array_exec;
    object_exec_type_table[array_executeonly_type]       = array_exec;
    object_exec_type_table[array_noaccess_type]       	 = array_exec;
    object_exec_type_table[file_type]        		 = file_exec;
    object_exec_type_table[file_readonly_type]        	 = file_exec;
    object_exec_type_table[file_executeonly_type]        = file_exec;
    object_exec_type_table[file_noaccess_type]        	 = file_exec;
    object_exec_type_table[name_type]        		 = name_exec;
    object_exec_type_table[packedarray_type] 		 = packedarray_exec;
    object_exec_type_table[packedarray_readonly_type]    = packedarray_exec;
    object_exec_type_table[packedarray_executeonly_type] = packedarray_exec;
    object_exec_type_table[packedarray_noaccess_type] 	 = packedarray_exec;
    object_exec_type_table[string_type]      		 = string_exec;
    object_exec_type_table[string_readonly_type]      	 = string_exec;
    object_exec_type_table[string_executeonly_type]      = string_exec;
    object_exec_type_table[string_noaccess_type]      	 = string_exec;

    define_debug_operator(".object_exec",           object_exec);
    define_debug_operator(".inputstream_exec",      inputstream_exec);
    define_debug_operator(".name_exec",             name_exec);

    /* REMIND: these should be moved somewhere else */

    define_debug_operator(".file_exec",             file_exec);
    define_debug_operator(".string_exec",           string_exec);

    define_debug_operator(".end_exec",              end_exec);
    define_debug_operator(".file_exec_done",        file_exec_done);
    define_debug_operator(".flush_stdfile",         flush_stdfile);
    define_debug_operator(".handle_error_cont",     handle_error_cont);
    define_debug_operator(".psparse_token",         psparse_token);
    define_debug_operator(".token_done",            token_done);
}
