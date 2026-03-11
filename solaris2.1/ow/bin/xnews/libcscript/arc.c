#ident "@(#)arc.c	1.6 91/07/06 LIBCSCRIPT SMI"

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

void
cs_arc(gcref, x, y, r, ang1, ang2, pT1, pT2, direction)
    REF gcref;
    double x, y, r, ang1, ang2;
    struct dpoint *pT1, *pT2;
    int direction;
{
#ifndef NEWSHAPE
    if (usefracts(x, y) && usefracts(x + r, y + r) &&
	    usefracts(x - r, y - r) && usefracts(ang1, ang2)) {
	struct fpoint frT1, frT2;

	cs_frarc(gcref, fractf(x), fractf(y), fractf(r),
		fractf(ang1), fractf(ang2), &frT1, &frT2, direction);
	pT1->x = floatfr(frT1.x);
	pT1->y = floatfr(frT1.y);
	pT2->x = floatfr(frT2.x);
	pT2->y = floatfr(frT2.y);
    }
    else 
#endif /* NEWSHAPE */
	cs_flarc(gcref, x, y, r, ang1, ang2, pT1, pT2, direction);
}

int
cs_arcto(gcref, x1, y1, x2, y2, r, pT1x, pT1y, pT2x, pT2y)
    REF gcref;
    double x1, y1, x2, y2, r;
    float *pT1x, *pT1y, *pT2x, *pT2y;
{
#ifndef NEWSHAPE
    if (usefracts(x1, y1) && usefracts(x2, y2) && isfractable(r)) {
	fract frT1x, frT1y, frT2x, frT2y;

	if ( !cs_frarcto(gcref, fractf(x1), fractf(y1), fractf(x2), fractf(y2),
	    fractf(r), &frT1x, &frT1y, &frT2x, &frT2y) )
            return(0);

	*pT1x = floatfr(frT1x);
	*pT1y = floatfr(frT1y);
	*pT2x = floatfr(frT2x);
	*pT2y = floatfr(frT2y);
    }
    else 
#endif /* NEWSHAPE */
	return( cs_flarcto(gcref, x1, y1, x2, y2, r, pT1x, pT1y, pT2x, pT2y) );

}

void
cs_conicto(gcref, x1, y1, w, x2, y2)
    REF gcref;
    double x1, y1, w, x2, y2;
{
    register    CONTEXT ctxobj = gc_get_context(gc_ref(gcref));

    Curve(ctxobj, PATH_CURVE_BEZIER, 3);
#ifndef NEWSHAPE
    if (usefracts(x1, y1) && usefracts(x2, y2) && isfractable(w)) {
	Draw_B2H(ctxobj, PT_CURVE, fractf(x1), fractf(y1), fractf(w));
	Draw_B2H(ctxobj, PT_CURVE, fractf(x2), fractf(y2), fracti(1));
    }
    else 
#endif /* NEWSHAPE */
    {
	Draw_F2H(ctxobj, PT_CURVE, x1, y1, w);
	Draw_F2H(ctxobj, PT_CURVE, x2, y2, 1.0);
    }
}

void
cs_rconicto(gcref, x1, y1, w, x2, y2)
    REF gcref;
    double x1, y1, w, x2, y2;
{
    register	GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register    CONTEXT ctxobj = gc_get_context(gc);
    float	cx, cy;

    cv_flcurrentpoint(gc, &cx, &cy);
    x1 += cx;
    y1 += cy;
    x2 += cx;
    y2 += cy;

    Curve(ctxobj, PATH_CURVE_BEZIER, 3);
#ifndef NEWSHAPE
    if (usefracts(x1, y1) && usefracts(x2, y2) && isfractable(w)) {
	Draw_B2H(ctxobj, PT_CURVE, fractf(x1), fractf(y1), fractf(w));
	Draw_B2H(ctxobj, PT_CURVE, fractf(x2), fractf(y2), fracti(1));
    }
    else 
#endif /* NEWSHAPE */
    {
	Draw_F2H(ctxobj, PT_CURVE, x1, y1, w);
	Draw_F2H(ctxobj, PT_CURVE, x2, y2, 1.0);
    }
}



