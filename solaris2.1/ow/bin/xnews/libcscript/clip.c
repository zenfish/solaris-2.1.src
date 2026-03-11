#ident "@(#)clip.c	24.9 91/07/06 LIBCSCRIPT SMI"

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
 * canvas and context clipping
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cscript.h>
#include <cscript/cs_context.h>
#include <cscript/cs_transform.h>
#include "cv_common.h"

extern SHAPE cv_currentpathwithrule();
#ifdef NEWSHAPE
#define Real float
#undef floatfr
#define floatfr(x) (x)
#else
#define Real fract
#endif /* NEWSHAPE */

#ifndef NEWS_ONLY

void
cs_setclip(gc, cliparea)
  REF gc;
  SHAPE cliparea;
{
    Set_Context(ctx_ref(gc), CTX_CLIP_AREA, cliparea);
}

extern SHAPE sh_Mask_Shape();

void
cs_setclipfromcanvas(gcref, cvref, dx, dy, inverse)
    REF gcref;
    REF cvref;
    int dx, dy;
    int inverse;
{
    RASTER ras = canvas_get_retainedpart(ocanvas_of(cvref));
    SHAPE shape = sh_Mask_Shape(
	Get_Raster(ras, RAS_DATA),
	Get_Raster(ras, RAS_WIDTH),
	Get_Raster(ras, RAS_HEIGHT),
	Get_Raster(ras, RAS_LINEBYTES),
	Get_Raster(ras, RAS_DEPTH),
	inverse);

    if (dx != 0 || dy != 0)
	Translate_Shape(shape, dx, dy);

    Set_Context(ctx_ref(gcref), CTX_CLIP_AREA, shape);
    Destroy_Shape(shape);
}

/*
 * cs_translateclip - used by X11/dix/gc.c and X11/dix/xcsProcs.c
 */
void
cs_translateclip(gc, dx, dy)
  REF 	gc;
  register int 	dx, 
		dy;
{
    register CONTEXT ctx = ctx_ref(gc);
    register SHAPE clip = Get_Context(ctx, CTX_CLIP_AREA);

    if (clip && (dx != 0 || dy != 0)) {
	Translate_Shape(clip, dx, dy);

/* REMIND: reach into Shapes to mark context clip as changed. */

	ctx->ctx_clip_key = GET_KEY();
    }
}

SHAPE
cs_getclip(gc)
  REF gc;
{
    SHAPE ctx_clip = Get_Context(ctx_ref(gc), CTX_CLIP_AREA);

    if (ctx_clip) {
	return Copy_Shape(ctx_clip, NULL, 0, 0);
    } else
	return (SHAPE) 0;
}
#endif

/*
 * cv_clip_with_rule - the PostScript operators 'clip' and 'eoclip'.
 *
 *   Set the clip of `gc' to the currentpath of `gc' using `rule'.
 *   Leaves currentpath unchanged.
 */
void
cv_clip_with_rule(gc, fillrule)
  GRAPHICS_CONTEXT gc;
  CTX_area_style fillrule;
{
    CONTEXT ctx = gc_get_context(gc);
    SHAPE newclip = cv_currentpathwithrule(gc, fillrule);
    Intersect_Shape(newclip, Get_Context(ctx, CTX_CLIP_AREA), newclip);
    Set_Context(ctx, CTX_CLIP_AREA, newclip);
    Destroy_Shape(newclip);
}

/*
 * cv_clipcanvas_with_rule - the NeWS operators 'clipcanvas' and 'eoclipcanvas'.
 *
 * set gc->cv->opaqueparent->globalclip to a copy of the currentpath.
 * If that path is empty, gc->cv->opaqueparent->globalclip is set to
 * 0 and it is ignored in later clip calculations.
 * NOTE that only a rooted_canvas has a global clip path
 */
void
cv_clipcanvas_with_rule(gc, fillrule)
  GRAPHICS_CONTEXT gc;
  CTX_area_style fillrule;
{
    RCANVAS cv = rcanvas_of(gc_get_canvas(gc));
    SHAPE shape;
    register int dx = 0;
    register int dy = 0;
    register RCANVAS tcv;
    register RCANVAS opaqueparent;

    if (cv->type == orphan_canvas_type)
	return;
    opaqueparent = rcanvas_of(canvas_get_opaqueparent(cv));

    /* Find our position relative to our opaque parent (if we are our */
    /* opaque parent our relative position is (0, 0))  */

    for (tcv = cv;
	 tcv && tcv != opaqueparent;
	 tcv = rcanvas_of(canvas_get_parent(tcv))) {
	dx += canvas_get_x(tcv);
	dy += canvas_get_y(tcv);
    }

    shape = cv_currentpathwithrule(gc, fillrule);

    if (opaqueparent->globalclip)
	Destroy_Shape(opaqueparent->globalclip);

    opaqueparent->globalclip = Get_Shape(shape, SHAPE_EMPTY)
	? (SHAPE) 0
	: Copy_Shape(shape, NULL, dx, dy);

    cv_invalidate_clip(opaqueparent, 0);
    Destroy_Shape(shape);
}

/*
 * cv_initclip - PostScript operator 'initclip'.
 */
void
cv_initclip(gc)
  register GRAPHICS_CONTEXT gc;
{
    CONTEXT     ctx = gc_get_context(gc);
    REF ref;

    ref = gc_get_canvas(gc);

    if (!is_ref_zero(ref)) {
	if (ref.type == orphan_canvas_type) {
	    Set_Context(ctx, CTX_CLIP_AREA,
			canvas_get_outerclip(ocv_ref(ref)));
	} else {
	    register RCANVAS rcv = rcv_ref(ref);
	    SHAPE clip = Copy_Shape(canvas_get_innerclip(rcv)
					? canvas_get_innerclip(rcv)
					: canvas_get_outerclip(rcv),
				    NULL,
				    -canvas_get_x(rcv), -canvas_get_y(rcv));
	    Set_Context(ctx, CTX_CLIP_AREA, clip);
	    Destroy_Shape(clip);
	}
    }
}

#ifndef NEWS_ONLY
/*
 * cs_initouterclip - called exclusively from X11/dix/window.c
 */
void
cs_initouterclip(gcref)
  REF gcref;
{
    register GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT)(entity_addr(gcref));
    register CONTEXT ctx = gc_get_context(gc);
    register OCANVAS cv = ocanvas_of(gc_get_canvas(gc));

    if (cv->type == xn_canvas_type) {
	SHAPE clip = Copy_Shape(&cv->outerclip, NULL,
		-canvas_get_x((RCANVAS)cv),
		-canvas_get_y((RCANVAS)cv));
	Set_Context(ctx, CTX_CLIP_AREA, clip);
	Destroy_Shape(clip);
    } else
	Set_Context(ctx, CTX_CLIP_AREA, canvas_get_outerclip(cv));
}
#endif

/*
 * cs_clippath(gc) - the PostScript operator 'clippath'.
 *
 *   Sets the current path of `gc' to a copy of the clip path of `gc'.
 *
 */
void
cs_clippath(gcref)
  REF gcref;
{
    GRAPHICS_CONTEXT gc = gc_ref(gcref);

    cv_setpath(gc, Get_Context(gc_get_context(gc), CTX_CLIP_AREA));
}

/*
 * cv_clipcanvasshape - PostScript operator 'clipcanvaspath'.
 * sets the current context path to be the current canvas' outerclip.
 */
void
cv_clipcanvasshape(gc)
  register GRAPHICS_CONTEXT gc;
{
    RCANVAS cv = rcv_ref(gc_get_canvas(gc));
    SHAPE shape;

    if (cv->type == orphan_canvas_type) {
	shape = Copy_Shape(canvas_get_outerclip(cv), NULL, 0, 0);
    } else {
	RCANVAS opaqueparent = rcanvas_of(canvas_get_opaqueparent(cv));
	if (canvas_get_globalclip(opaqueparent)) {
	    RCANVAS tcv;
	    register int dx = 0;
	    register int dy = 0;

	    /* Find our position relative to our opaque parent.
	     * (if we are our opaqueparent, our relative position is (0, 0))
	     */

	    for (tcv = cv;
		 tcv && tcv != opaqueparent;
		 tcv = rcanvas_of(canvas_get_parent(tcv))) {
		dx += canvas_get_x(tcv);
		dy += canvas_get_y(tcv);
	    }

	    shape = Copy_Shape(canvas_get_globalclip(opaqueparent), NULL,
				canvas_get_x(cv) - dx, canvas_get_y(cv) - dy);
	    Intersect_Shape(shape, canvas_get_outerclip(cv), shape);
	    Translate_Shape(shape, -canvas_get_x(cv), -canvas_get_y(cv));
	} else {
	    shape = Copy_Shape(canvas_get_outerclip(cv), NULL,
			       -canvas_get_x(cv), -canvas_get_y(cv));
	}
    }
    cv_setpath(gc, shape);
    Destroy_Shape(shape);
}

/*
 * cs_pathbbox(gc, fminx, fminy, fmaxx, fmaxy)
 *
 *   Returns the bounding box of `gc's current path in user
 *   coordinates.  This is done by asking Shapes for the bounding box
 *   of the current path and transforming the two corner coordinates
 *   by the inverse of the CTM.
 *   If the CTM is not invertible, 0 is returned indicating failure.
 *
 *     	0      	       	       1
 *   	 +--------------------+
 *     	 | 		      |
 *	 |		      |
 *	 |		      |
 *	 |		      |
 *	 |      	      |
 *       +--------------------+
 *      2      	       	       3
 *
 *   TODO: this routine can be optimized quite a bit.  If there is no
 *   rotation in the CTM, then only two opposite corners of the bbox
 *   rectangle need to be transformed.
 */
int
cs_pathbbox(gcref, fminx, fminy, fmaxx, fmaxy)
    REF    gcref;			/* in */
    float *fminx;			/* out */
    float *fminy;			/* out */
    float *fmaxx;			/* out */
    float *fmaxy;			/* out */
{

    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    TRANSFORM ctm = gc_get_transform(gc);
    POINT_2D user[4];
    POINT_2D *p = user;
    Real minx, miny, maxx, maxy;
    int i;

    if (gc_get_pathisshape(gc)) {
	SHAPE s = gc_get_pathshape(gc);
	int xmin = Get_Shape(s, SHAPE_XMIN);
	int ymin = Get_Shape(s, SHAPE_YMIN);
	int xmax = Get_Shape(s, SHAPE_XMAX);
	int ymax = Get_Shape(s, SHAPE_YMAX);
	Point_I2D(&user[0], xmin, ymin);
	Point_I2D(&user[1], xmax, ymin);
	Point_I2D(&user[2], xmin, ymax);
	Point_I2D(&user[3], xmax, ymax);
    } else {
	POINT_2D org, dim;
	/*
	 * Get the origin and dimensions of the current path in raster space.
	 */
	Bound_Path(Get_Context(ctx_ref(gcref), CTX_PATH), &org, &dim);
	/*
	 * Fill in the four corners of the rectangle.
	 */
	Point_2D(&user[0], org.x, org.y);
	Point_2D(&user[1], org.x + dim.x, org.y);
	Point_2D(&user[2], org.x, org.y + dim.y);
	Point_2D(&user[3], org.x + dim.x, org.y + dim.y);
    }

   /*
    * Transform the first corner into user space, and use it to seed
    * min and max.
    */

    if ( !InversePoint_Transform(ctm, p) )
        return(0);       /* Indicate attempt to invert non-invertible matrix */
    minx = maxx = p->x;
    miny = maxy = p->y;
    p++;

    /* Transform the remaining points from raster space to user space,
     * and update the min's and max's.
     */

    for (i = 1; i < 4; i++, p++) {
	if ( !InversePoint_Transform(ctm, p) )
            return(0);  /* Indicate attempt to invert non-invertible matrix */
	if (p->x < minx)
	    minx = p->x;
	else if (p->x > maxx)
	    maxx = p->x;

	if (p->y < miny)
	    miny = p->y;
	else if (p->y > maxy)
	    maxy = p->y;
    }

    /* Return the min and max. */

    *fminx = floatfr(minx);
    *fmaxx = floatfr(maxx);
    *fminy = floatfr(miny);
    *fmaxy = floatfr(maxy);

    return(1);
}
