#ident "@(#)canvasdict.c	24.5 91/07/07 LIBNUCLEUS SMI"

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

#include <sys/types.h>
#include <unistd.h>
#include <sys/file.h>
#include <NeWS/PostScript.h>
#include <NeWS/input.h>

#include <cscript/cs_canvas.h>
#include <cscript/cs_cmapst.h>
#include <nucleus/canvas.h>

#ifndef NEWS_ONLY
#include <X11/X.h>
#include <X11server/windowstr.h>
#endif


#ifdef REFCOUNT_CHECK
extern REF  ref_root;
#endif


struct object
    all_events_keyword,
    matched_events_keyword,
    no_events_keyword;

int retainthreshold;	/* By default, canvases which are deeper than
			 * retainthreshold will not be retained */

RCANVAS GlobalRoot;


enum error_type
createframebuffer(obj, name)
    register struct object *obj;
    register char *name;
{
    REF scp;
    extern int cs_init_screen_canvas();

    scp = pnew(NO_POOL, xn_canvas_type, 0);

    if (is_ref_zero(scp) || !cs_init_screen_canvas(scp, name)) {
        /* BUG: createframebuffer returns silly error codes */
	return VMerror_error_code;
    }

    /*
     * Make sure we override init_xn_canvas_type()
     * in nuke_init.c. Actually since everyone seems
     * override the default and make it MatchedEvents
     * we should really go back and change init_xn_canvas_type().
     * This has to be MatchedEvents so that the focus_interest
     * on the global root that we use to implement X PointerRoot
     * semantics won't get blocked during event distribution
     * by the device canvases.
     */

    xncv_seteventsconsumed(scp, MatchedEvents);

    set_object_from_ref(obj, scp);

#ifdef REFCOUNT_CHECK
    ref_root = scp;
#endif

    return no_error_code;
}


static void
createglobalroot()
{
   REF scp;
   extern int  cs_init_globalroot();

   scp = pnew(NO_POOL, xn_canvas_type, 0);
   if (is_ref_zero(scp) || !cs_init_globalroot(scp)) {
	abort();
   }

   GlobalRoot = (RCANVAS)(entity_addr(scp));

#ifdef REFCOUNT_CHECK
   ref_root = scp;
#endif
}


void
initialize_canvas()
{
    retainthreshold = 1;

    all_events_keyword = new_name_from_str("AllEvents");
    matched_events_keyword = new_name_from_str("MatchedEvents");
    no_events_keyword = new_name_from_str("NoEvents");

    createglobalroot();
}
