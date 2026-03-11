#ident "@(#)line.c	1.5 91/07/06 LIBCSCRIPT SMI"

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
 * operators to add line elements to the current path
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cscript.h>

void
cs_moveto(gcref, x, y)
    REF gcref;
    double x, y;
{
    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    CONTEXT ctx;

    if (gc_get_pathisshape(gc))
	cv_convert_pathshape_to_geometry(gc);

    gc_set_pathisclosed(gc, 0);

    ctx = ctx_gc(gc);

#ifndef NEWSHAPE
    if (usefracts(x, y))
	Draw_B2D(ctx, PT_MOVE, fractf(x), fractf(y));
    else
#endif /* NEWSHAPE */
	Draw_F2D(ctx, PT_MOVE, x, y);
}

void
cs_rmoveto(gc, x, y)
    REF gc;
    double x, y;
{
#ifndef NEWSHAPE
    if (usefracts(x, y))
	Draw_B2D(ctx_ref(gc), PT_MOVEREL, fractf(x), fractf(y));
    else
#endif /* NEWSHAPE */
	Draw_F2D(ctx_ref(gc), PT_MOVEREL, (x), (y));
}

void
cs_lineto(gc, x, y)
    REF gc;
    double x, y;
{
#ifndef NEWSHAPE
    if (usefracts(x, y))
	Draw_B2D(ctx_ref(gc), PT_LINE, fractf(x), fractf(y));
    else
#endif /* NEWSHAPE */
	Draw_F2D(ctx_ref(gc), PT_LINE, x, y);
}

void
cs_rlineto(gc, x, y)
    REF gc;
    double x, y;
{
#ifndef NEWSHAPE
    if (usefracts(x, y))
	Draw_B2D(ctx_ref(gc), PT_LINEREL, fractf(x), fractf(y));
    else
#endif /* NEWSHAPE */
	Draw_F2D(ctx_ref(gc), PT_LINEREL, (x), (y));
}
