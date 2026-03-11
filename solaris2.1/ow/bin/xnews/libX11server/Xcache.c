#ident "@(#)Xcache.c	24.9 91/07/06"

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


/*
 * Xcache.c:  this file contains all of the cached values that the X
 *	code uses.  Most notable is xcompat_private.
 */

/*========================================================================
 * Please try to keep this list in a neat format.  The object is to
 * be able to find the object that you need with minimal difficulty,
 * and having a jumble of decl's will discourage people from looking...
 *
 * Also, be careful as to which init routine you put the look-up call into.
 * initialize_x_cache() gets called before any PostScript files get loaded
 * and is suitable for Keyword initialization, &c.   init_x_cache gets
 * called from the xinit PostScript operator and is executed after all
 * PostScript intialization but before the X interpreter loop starts.
 *========================================================================*/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <Core/core.h>

/*
 * all decl's and access routines are in cache.h.  If you want to add
 * to this list, you will need to define the cached object in 
 * include/X11/cache.h   PLEASE use the macros to reference cached objects.
 */
#define UNDEF_EXTERN
#include <X11server/cache.h>
#undef UNDEF_EXTERN


safe_lookup(obj, str, dname) /* REMIND: safe_lookups should be collapsed */
    register struct object *obj;
    register char *str;
    register char *dname;
{
    if (obj == NULL) {
	osi_server_message(MESSAGE_ERROR, "A required PostScript file, \"%s\", is missing from the directory \"%s\"\n",
            str, dname); 
	shutdownserver(1);
    }
}

/*
 * This code is called by the xinit operator.  It should be done
 * after most of the PostScript initialization is done.
 */
void
init_x_cache()
{
    register struct object *obj;
    DICT *dict;
    int i;

    dict = (DICT *) new_composite(NO_POOL, 0, dictionary_type, 255, 0);
    for (i = 0; i <= 248; i++) {        /* X support 248 keys */
	struct object key, val;
	set_integer_object(&key, i + 0x6F00);
	set_integer_object(&val, i + 0x6F00);
	define_object_in_dictionary(key, val, dict, (ENTITY *) 0);
    }
    dict->access = full_access;
    put_cache(XKeyNamesDict, dict);
    assert(XKeyNamesDict);

    /* handle one-time init code */
    init_x_events();
    init_x_grabs();
    init_Xinput_data();
}


/*
 * this code is called at server startup.  do NOT put things here
 * that rely on PostScript initialization.
 */

void
initialize_x_cache()
{
    /* Names */
    put_cache(getselection_keyword, new_name_from_str("X11-GetSelectionOwner"));
    put_cache(setselection_keyword, new_name_from_str("X11-SetSelectionOwner"));
    put_cache(convertselection_keyword,
	new_name_from_str("X11-ConvertSelection"));
    put_cache(getfontpath_keyword, new_name_from_str("X11-GetFontPath"));
    put_cache(grabexitnotify_keyword, new_name_from_str("GrabExitNotify"));
    put_cache(grabenternotify_keyword, new_name_from_str("GrabEnterNotify"));
    put_cache(grabfocusoutnotify_keyword,
	new_name_from_str("GrabFocusOutNotify"));
    put_cache(grabfocusinnotify_keyword,
	new_name_from_str("GrabFocusInNotify"));
    put_cache(listhosts_keyword, new_name_from_str("XListHosts"));
    put_cache(reply_keyword, new_name_from_str("Reply"));
    put_cache(newvalue_keyword, new_name_from_str("NewValue"));
    put_cache(deleted_keyword, new_name_from_str("Deleted"));

    /* Keywords */
    put_cache(evmaskname_object, new_name_from_str("Eventmask"));
    put_cache(messagename_object, new_name_from_str("ClientMessage"));
    put_cache(configure_x_object, new_name_from_str("X"));
    put_cache(configure_y_object, new_name_from_str("Y"));
    put_cache(configure_width_object, new_name_from_str("Width"));
    put_cache(configure_height_object, new_name_from_str("Height"));
    put_cache(configure_border_object, new_name_from_str("Border"));
    put_cache(configure_detail_object, new_name_from_str("Detail"));
    put_cache(configure_mask_object, new_name_from_str("Mask"));
    put_cache(configure_window_object, new_name_from_str("Window"));
    put_cache(configure_sibling_object, new_name_from_str("Sibling"));
    put_cache(substruct_redirect_object,
	new_name_from_str("SubstructureRedirect"));
    put_cache(resize_redirect_object, new_name_from_str("ResizeRedirect"));
}
