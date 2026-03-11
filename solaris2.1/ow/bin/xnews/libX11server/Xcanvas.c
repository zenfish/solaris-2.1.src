#ident "@(#)Xcanvas.c	24.6 91/07/06 LIBX11SERVER SMI"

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
#include <NeWS/input.h>

#include <cscript/cs_canvas.h>
#include <X11/X.h>
#include <X11server/windowstr.h>

extern struct object get_properties();

static enum error_type
canvas_override_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    assign_ref(cvref, cv);

    if (IS_SET_MAGIC(which)) {
        if (value->type != boolean_type)
            return typecheck_error_code;

	if (cv->type == orphan_canvas_type)
	    return invalidaccess_error_code;
	else if (xcs_x(cvref))
	    xcs_override(cvref) = value->value.boolean;
	else
	    return invalidaccess_error_code;
    } else {
	if (cv->type == orphan_canvas_type)
	    set_boolean_object(value, FALSE);
	else if (xcs_override(cvref))
	    set_boolean_object(value, TRUE);
	else
	    set_boolean_object(value, FALSE);
    }

    return no_error_code;
}


static enum error_type
canvas_border_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
	if (!IS_SET_MAGIC(which))
	    clear_object(value);
	else if (value->type != integer_type)
            return typecheck_error_code;
	return no_error_code;
    }

    assign_ref(cvref, cv);

    if (IS_SET_MAGIC(which)) {
	if (value->type != integer_type) {
	    return typecheck_error_code;
	}
	if (xcs_x(cvref)) {
	    xcs_borderwidth(cvref) = value->value.integer;
	}
    } else {
	if (xcs_x(cvref)) {
	    set_integer_object(value, xcs_borderwidth(cvref));
	} else {
	    clear_object(value);
	}
    }

    return no_error_code;
}


#ifdef OBSOLETE
static enum error_type
canvas_properties_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    if (cv->type == orphan_canvas_type) {
	if (! IS_SET_MAGIC(set)) {
	    clear_object(value);
	}
	return no_error_code;
    }

    assign_ref(cvref, cv);

    switch (set) {
    case SET_MAGIC(0):
	if (value->type != dictionary_type) {
	    return typecheck_error_code;
	}
	/*
	 * define_object_in_dictionary (which is calling us), will decref
	 * the value when we return.  We don't want it freed.
	 */
	object_incref(value);
	set_properties(cvref, value);
	break;

    case GET_MAGIC(0): {
        register DICT *dict_body;
        struct object dict;

        dict = get_properties(cvref);
        dict_body = dict_of(dict);

        if (dict_body == NULL || dict_body->size == 0) {
            clear_object(value);
        } else {
            *value = dict;
        }
	} break;

    default:
	return unregistered_error_code;
    }
}
#endif


static enum error_type
canvas_xid_magic(ee, cv, which, value)
    register struct execution_environment *ee;
    register XNCANVAS cv;
    register int which;
    register struct object *value;
{
    REF cvref;

    assert(cv != NULL);
    assert(cv->type == xn_canvas_type || cv->type == orphan_canvas_type);

    assign_ref(cvref, cv);

    if (IS_SET_MAGIC(which)) {
#ifdef NOTDEF	/* readonly for now */
	if (value->type != integer_type ) {
	    return typecheck_error_code;
	}
	xcs_wid(cvref) = value->value.integer;
#endif
	return invalidaccess_error_code;
    } else {
	set_integer_object(value, xcs_wid(cvref));
    }

    return no_error_code;
}


void
initialize_x_canvas ()
{
    register DICT *cd;

    cd = magicdict_table[(int) xn_canvas_type];
    assert(cd != NULL);

    define_magic("OverrideRedirect", cd, canvas_override_magic,   0); /* done */
    define_magic("BorderWidth",      cd, canvas_border_magic,     0); /* done */
    define_magic("XID",              cd, canvas_xid_magic,        0); /* done */

#ifdef OBSOLETE
    define_magic("UserProps",        cd, canvas_properties_magic, 0); /* done */
#endif
}
