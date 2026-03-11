#ident "@(#)texture.c	24.3 91/07/06 LIBCSCRIPT SMI"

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
 * interface to patterns and stipples
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"
#include <cscript/cs_context.h>

/*
 * cs_setfillcanvas()
 *
 *   Use the retained portion of a canvas as the raster for a fill
 *   pattern.  The operation will add a reference to the raster which
 *   is the retained part of the canvas.
 */

void
cs_setfillcanvas (gcref, cvref)
  REF gcref;
  REF cvref;
{
    CONTEXT ctx; 

    ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gcref)));

    /* If the canvas is null, nuke the fill pattern.  */

    if (is_ref_zero(cvref))
	Set_Context (ctx, CTX_FILL_RASTER, NULL);
    else {
	/* The canvas must be retained. */

	assert(cvref.type == orphan_canvas_type
		|| canvas_get_retained(rcanvas_of(cvref)) == 1);

	/* And for good measure ... */

	assert(canvas_get_retainedpart(ocanvas_of(cvref)) != NULL);

	Set_Context(ctx, CTX_FILL_RASTER, 
			canvas_get_retainedpart(ocanvas_of(cvref)));
    }
    return;
}
