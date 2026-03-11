#ident "@(#)xi_xpsutils.c	24.11 91/07/06 LIBXEXTENT SMI"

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

#define	 NEED_EVENTS
#ifdef XINPUT
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/XI.h>
#include <Xinput/XIproto.h>
#include <Xinput/Xr4.h>
#include <NeWS/PostScript.h>
#include <Core/obj_types.h>

extern DICT  *keyword_handlers_dict;
extern struct object defaulterrordict;
extern PostScript();

/*
		The functions for an operator that give PostScript
	back info kept by the extension, namely the focus canvas.

		{string} devicefocuscanvas
*/

extern InputInfo inputInfo;

/*
	When a device has been explicitly focused; return the canvas
	that focused it or else null; in the second case letting input follow the
	keyboard. Called from dials.ps as part of createevent.
	
*/

int
device_focus_canvas(ee)
    register struct execution_environment *ee;
{
    register struct object *dev_name;
    register struct object *button_num;
    int         which;
    REF         grabOrFocusWin, focusWin;
    char       *string;
    extern REF  get_currentinputfocus();
    DeviceIntPtr d,
                dev;

    /* button-num dev-name => return-code */

    check_ostackunderflow(2);

    dev_name = ee->ostack_ptr - 1;
    button_num = ee->ostack_ptr - 2;

    if (!is_string_type(dev_name->type)) {
	declare_error(typecheck);
    }
    if (button_num->type != integer_type) {
	declare_error(typecheck);
    }
    string = (char *)(corpus_of(*dev_name)->corpus.string.chars
	+ dev_name->value.substring.start);
    which = -1;
    for (d = inputInfo.devices; d; d = d->next) {
	if (!strncmp(string, d->name,
		     dev_name->value.substring.length)) {
	    which = d->id;
	    dev = d;
	}
    }
    /* illegal device id  or name didn't match */
    if ((which > inputInfo.numDevices) || (which == -1)) {
        set_integer_object(button_num, -2);
    	object_decref(dev_name);
	adj_ostack(-1);
	JUMP_OLD;
    }
    if (dev == NULL) {
	/* None signal PostScript to throw input away no event */
        set_integer_object(button_num, -2);
    	object_decref(dev_name);
	adj_ostack(-1);
	JUMP_OLD;
    }

    if (dev->grab) 
        grabOrFocusWin = dev->grab->window;
    else 
        grabOrFocusWin = dev->focus->win;

    if (grabOrFocusWin.type == null_type) {
	/* Follow Keyboard - get current input focus */
	focusWin = get_currentinputfocus();
	/*
	 * keyboard has been set to null - should have reverted already
	 */
	assert(focusWin.type != null_type);
        set_object_from_ref(button_num, focusWin);
	incref(focusWin);
    } else if (grabOrFocusWin.type == integer_type) {
	/* None signal PostScript to throw input away no event */
        set_integer_object(button_num, -2);
    } else {
	/* root window or focused window */
        set_object_from_ref(button_num, grabOrFocusWin);
	incref(grabOrFocusWin);
    }
    object_decref(dev_name);
    adj_ostack(-1);

    JUMP_OLD;
}
int
device_id(ee)
    register struct execution_environment *ee;
{

    register struct object *dev_name;
    int         which;
    char       *string;
    DeviceIntPtr d,
                dev;

    /* string => - */

    check_ostackunderflow(1);

    dev_name = ee->ostack_ptr - 1;

    if (!is_string_type(dev_name->type)) {
	declare_error(typecheck);
    }

    string = (char *)(corpus_of(*dev_name)->corpus.string.chars
	+ dev_name->value.substring.start);
    which = -1;
    for (d = inputInfo.devices; d; d = d->next) {
	if (!strncmp(string, d->name,
		     dev_name->value.substring.length)) {
	    which = d->id;
	    dev = d;
	    break;
	}
    }
    for (d = inputInfo.off_devices; d && (which == -1); d = d->next) {
	if (!strncmp(string, d->name,
		     dev_name->value.substring.length)) {
	    which = d->id;
	    dev = d;
	    break;
	}
    }
    /* illegal device id  or name didn't match */
    if ((which > inputInfo.numDevices) || (which == -1)) {
        decref(dev_name);
        set_integer_object(dev_name, -1);
        JUMP_OLD;
    }
    decref(dev_name);
    set_integer_object(dev_name, which);
    JUMP_OLD;
}
#endif /* XINPUT */
