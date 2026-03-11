#ident "@(#)curve.c	24.8 91/07/06 LIBCSCRIPT SMI"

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
 * operators to add curve elements to the current path
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cscript.h>
#include "cv_common.h"

void
cs_curveto (gcref, x1, y1, x2, y2, x3, y3)
  REF gcref;
  double x1, y1, x2, y2, x3, y3;
{
    GRAPHICS_CONTEXT gc;
    CONTEXT ctx;

    gc = (GRAPHICS_CONTEXT)(entity_addr(gcref));

    if (gc_get_pathisshape(gc)) {
	cv_convert_pathshape_to_geometry(gc);
    }

    ctx = gc_get_context(gc);

    /* order 4 = degree 3 = cubic */
    Curve(ctx, PATH_CURVE_BEZIER, 4);

#ifndef NEWSHAPE
    if (usefracts(x1, y1) && usefracts(x2, y2) && usefracts(x3, y3)) {
        Draw_B2D (ctx, PT_CURVE, fractf(x1), fractf(y1));
        Draw_B2D (ctx, PT_CURVE, fractf(x2), fractf(y2));
        Draw_B2D (ctx, PT_CURVE, fractf(x3), fractf(y3));
    } else 
#endif /* NEWSHAPE */
    {
        Draw_F2D (ctx, PT_CURVE, x1, y1);
        Draw_F2D (ctx, PT_CURVE, x2, y2);
        Draw_F2D (ctx, PT_CURVE, x3, y3);
    }
}

void
cs_rcurveto (gcref, x1, y1, x2, y2, x3, y3)
  REF    gcref;
  double x1, y1, x2, y2, x3, y3;
{
    GRAPHICS_CONTEXT gc;
    CONTEXT ctx;
    float cx, cy;

    gc = gc_ref(gcref);

    if (gc_get_pathisshape(gc)) {
	cv_convert_pathshape_to_geometry(gc);
    }

    ctx = ctx_gc(gc);

    assert (cv_hascurrentpoint(gc));
    cv_flcurrentpoint(gc, &cx, &cy);

    /* order 4 = degree 3 = cubic */
    Curve(ctx, PATH_CURVE_BEZIER, 4);

    x1 += cx; y1 += cy;
    x2 += cx; y2 += cy;
    x3 += cx; y3 += cy;

#ifndef NEWSHAPE
    if (usefracts(x1, y1) && usefracts(x2, y2) && usefracts(x3, y3)) {
        Draw_B2D (ctx, PT_CURVE, fractf(x1), fractf(y1));
        Draw_B2D (ctx, PT_CURVE, fractf(x2), fractf(y2));
        Draw_B2D (ctx, PT_CURVE, fractf(x3), fractf(y3));
    } else 
#endif /* NEWSHAPE */
    {
        Draw_F2D (ctx, PT_CURVE, x1, y1);
        Draw_F2D (ctx, PT_CURVE, x2, y2);
        Draw_F2D (ctx, PT_CURVE, x3, y3);
    }
    assert (cv_hascurrentpoint (gc));
}
