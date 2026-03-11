#ident "@(#)ps_sysdict.c	24.6 91/07/26 LIBNEWS SMI"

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


#define ix_dollarerror		0
#define ix_errordict		1
#define ix_userdict		2
#define ix_systemdict		3


static enum error_type
sysdict_magic(ee, nothing, which, value)
    register struct execution_environment *ee;
    register void *nothing;
    register int which;
    register struct object *value;
{
    switch (which) {

    case GET_MAGIC(ix_dollarerror):
        set_object_from_ref(value, ee->dollar_error);
        object_incref(value);
        break;

    case SET_MAGIC(ix_dollarerror):
        if (value->type != dictionary_type)
            return typecheck_error_code;

        decref(ee->dollar_error);
        ee->dollar_error = getref(value);
        incref(ee->dollar_error);
        break;

    case GET_MAGIC(ix_errordict):
        set_object_from_ref(value, ee->errordict);
        object_incref(value);
        break;

    case SET_MAGIC(ix_errordict):
        if (value->type != dictionary_type)
            return typecheck_error_code;

        decref(ee->errordict);
        ee->errordict = getref(value);
        incref(ee->errordict);
        break;

    case GET_MAGIC(ix_userdict):
	/*
	 * Is ee->dstack_userdict valid (in other words, is there
	 * really a userdict)?
	 */
	if (ee->dstack_ptr <= ee->dstack_userdict)
	    return dictstackunderflow_error_code;

        set_object_from_ref(value, ee->dstack_userdict->dict);
        object_incref(value);
        break;

    case SET_MAGIC(ix_userdict):
        decref(ee->dstack_userdict->dict);
        ee->dstack_userdict->dict = getref(value);
        incref(ee->dstack_userdict->dict);
        break;

    case GET_MAGIC(ix_systemdict):
        set_object_from_ref(value, ee->dstack_base->dict);
        object_incref(value);
        break;

    case SET_MAGIC(ix_systemdict):
        decref(ee->dstack_base->dict);
        ee->dstack_base->dict = getref(value);
        incref(ee->dstack_base->dict);
        break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


void
initialize_ps_sysdict()
{
    define_magic("$error", system_dictionary, sysdict_magic, ix_dollarerror); 
    define_magic("errordict", system_dictionary, sysdict_magic, ix_errordict); 
    define_magic("userdict", system_dictionary, sysdict_magic, ix_userdict); 
    define_magic("systemdict", system_dictionary, sysdict_magic, ix_systemdict); 
}
