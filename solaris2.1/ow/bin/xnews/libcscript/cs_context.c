#ident "@(#)cs_context.c	24.25 91/07/06 LIBCSCRIPT SMI"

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
 * cscript interface to the shapes context.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cscript.h>
#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>
#include <cscript/cs_transform.h>

#include "cv_common.h"

extern void cv_initclip();
extern void cv_setrgb8color();

extern RCANVAS GlobalRoot;

void
cv_closepath(gc)
    GRAPHICS_CONTEXT gc;
{
    /* if the path is not a shape
     * and not already closed
     * and not empty
     * then close it...
     */
    if (!gc_get_pathisshape(gc)
     && !gc_get_pathisclosed(gc)
     && !Get_Path(path_gc(gc), PATH_EMPTY)) {
	CloseSubpath(ctx_gc(gc));
	gc_set_pathisclosed(gc, 1);
    }
}


void
cv_newpath(gc)
    GRAPHICS_CONTEXT gc;
{
    if (gc_get_pathisshape(gc)) {
	assert(gc_get_pathshape(gc) != (SHAPE) 0);
	Destroy_Shape(gc_get_pathshape(gc));
#ifdef DEBUG
	gc_set_pathshape(gc, (SHAPE)0);
#endif
	gc_set_pathisshape(gc, 0);
    } else
	Clear_Path(path_gc(gc), PATH_RESET);

    gc_set_pathisclosed(gc, 1);
}


void
cv_setpath(gc, shape)
    GRAPHICS_CONTEXT gc;
    SHAPE shape;
{
    if (gc_get_pathisshape(gc)) {
	assert(gc_get_pathshape(gc) != (SHAPE) 0);
	Destroy_Shape(gc_get_pathshape(gc));
    } else
	Clear_Path(path_gc(gc), PATH_RESET);

    gc_set_pathisclosed(gc, 1);
    gc_set_pathisshape(gc, 1);
    gc_set_pathshape(gc, Copy_Shape(shape, NULL, 0, 0));
}


/*
 * cv_setcanvas - get here via the cs_setcanvas macro from above cscript; 
 *		  named with cv_ since also used within cscript
 *                If save_path is true, the current path will be saved.
 */
void
cv_setcanvas(gc, canvas, save_path)
  register GRAPHICS_CONTEXT gc;
  REF     	    canvas;
  register int save_path;
{
    REF old_canvas;

    old_canvas = gc_get_canvas(gc);

    /* 
     * We must incref/decref and reset the GC field, regardless of
     * whether or not the canvas changed.  It could be the same
     * canvas, but a different reference (i.e., soft bit changed).
     */
    if (!is_ref_zero(canvas))
	incref(canvas);
    if (!is_ref_zero(old_canvas))
	decref(old_canvas);
    gc_set_canvas(gc, canvas);

    /* recalculate foreground and background pixel in new color space */
    cs_gc_update_pixel(gc, 1);
    cs_gc_update_pixel(gc, 0);

    /* 
     * Initialize the graphics state.
     * We must reset some context fields if the new canvas is NULL.
     */
    if (is_ref_zero(canvas)) {
	Set_Context(gc_get_context(gc), CTX_RASTER, cv_theEmptyRaster);
	Set_Context(gc_get_context(gc), CTX_CLIP_AREA, NULL);
    }

    /* 
     * Be sure to clear the path first - otherwise changing the matrix
     * forces a path recalculation - could be *very* expensive. 
     */
    if (!save_path) {
	cv_newpath(gc);
    	cv_initmatrix(gc);
    	cv_initclip(gc);
    }
}


/*-
 * cv_convert_pathshape_to_geometry()
 * converts a given pathshape into the geometry which describes the
 * list of rectangles the shape is made up of...  Not generally useful, but
 * required for LaserPrep and other LaserPrinter prologs which set the clip
 * then say "clippath {} {} {} {} pathforall"...
 * (called exclusively from operators.h:pathforallvec_primitive)
 */

static
output_rect(x1, y1, x2, y2, ctx)
    int x1, y1, x2, y2;
    CONTEXT ctx;
{
    POINT_2D	user1;
    POINT_2D	user2;
    TRANSFORM	trans;

    trans = Get_Context(ctx, CTX_VIEW_TRANSFORM);

    Point_I2D(&user1, x1, y1);
    Point_I2D(&user2, x2, y2);

    InversePoint_Transform(trans, &user1);
    InversePoint_Transform(trans, &user2);

#ifndef NEWSHAPE
    Draw_B2D(ctx, PT_MOVE, user1.x, user2.y);
    Draw_B2D(ctx, PT_LINE, user1.x, user1.y);
    Draw_B2D(ctx, PT_LINE, user2.x, user1.y);
    Draw_B2D(ctx, PT_LINE, user2.x, user2.y);
#else
    Draw_F2D(ctx, PT_MOVE, user1.x, user2.y);
    Draw_F2D(ctx, PT_LINE, user1.x, user1.y);
    Draw_F2D(ctx, PT_LINE, user2.x, user1.y);
    Draw_F2D(ctx, PT_LINE, user2.x, user2.y);
#endif

    CloseSubpath(ctx);
}

void
cv_convert_pathshape_to_geometry(gc)
    GRAPHICS_CONTEXT gc;
{
    SHAPE       shape = gc_get_pathshape(gc);
    CONTEXT     ctx = gc_get_context(gc);
    extern void sh_scan_shape();

    Clear_Path(path_ctx(ctx), PATH_RESET);
    gc_set_pathshape(gc, (SHAPE) 0);
    gc_set_pathisshape(gc, 0);
    gc_set_pathisclosed(gc, 1);
    sh_scan_shape(shape, output_rect, ctx);
    Destroy_Shape(shape);
}


int
cs_initpathread(gcref, pathreader)
  REF 	       gcref;
  register PATHREADER **pathreader;
{
    register GRAPHICS_CONTEXT gc = gc_ref(gcref);

    if (gc_get_pathisshape(gc))
	cv_convert_pathshape_to_geometry(gc);

    if (!(*pathreader = (PATHREADER *) palloc(NO_POOL, sizeof(PATHREADER))))
	return -1;
    Read_Path(path_ref(gcref), *pathreader, PATH_READ_ALL);
    return 0;
}

void
cs_abortpathread(gcref, pathreader)
  REF gcref;
  register PATHREADER **pathreader;
{
    assert(gc_get_pathisshape(gc_ref(gcref)) == 0);

    Read_Path(path_ref(gcref), *pathreader, PATH_READ_ABORT);
    pfree(*pathreader);
}

REF
cv_newcontext(gcref, cvref)
    REF gcref;
    REF cvref;
{
    register GRAPHICS_CONTEXT realgc = gc_ref(gcref);
    register CONTEXT ctx;	  /* The new Shapes CONTEXT. */
    register RASTER raster;
    void initcontext();

    /*
     * If we are not given a canvas, use an empty raster (sigh).
     * Shapes cannot create a context without a raster.  I pity the
     * fool who tries to draw into this context ...
     * Otherwise, in order to create a context, we need to
     * have a base raster available.  If the canvas does have a
     * screen part, use it.  Otherwise, use the scene raster.
     */

    if (is_ref_zero(cvref))
	raster = cv_the_empty_raster();
    else {
	if (cvref.type == orphan_canvas_type) {
	    raster = canvas_get_retainedpart(ocanvas_of(cvref));
	    if (raster == NULL)
		raster = ocanvas_of(cvref)->screeninfo->display;
	} else {
	    raster = canvas_get_screenpart(rcanvas_of(cvref));
	    if (raster == NULL) {
	        raster = canvas_get_retainedpart(rcanvas_of(cvref));
	        if (raster == NULL)
		    raster = rcanvas_of(cvref)->screeninfo->display;
	    }
	}
    }

    ctx = gc_get_context(realgc);
    Static_Context(ctx, CTX_GENERIC, raster);

    /* Create a path object and use it as the current path. */
    Set_Context(ctx, CTX_PATH, Temp_Path(PATH_GENERIC, 0));

    /* Apply the view transformation at path construction time. */
    Set_Context(ctx, CTX_PIPELINE, (CTX_APPLY_CONSTRUCT | CTX_APPLY_VIEW));

    /* Initialize the new gc.   Shapes initialises some fields of the
     * CTX, we don't repeat those in initcontext();
     * If canvas is NULL, initcontext() will 
     * leave the canvas slot of the gc alone.  Otherwise, as a side effect
     * of initcontext(), the canvas slot will be set to canvas.
     */

    initcontext(realgc, cvref);

    return gcref;
}

/*
 * Returns NULL if the currentpoint cannot be calculated due to the
 * CTM being non-invertible.
 */
POINT *
gc_get_currentpoint(gc)
    GRAPHICS_CONTEXT gc;
{
    if (gc_get_pathisshape(gc)) {
	cv_convert_pathshape_to_geometry(gc);
    }

    return Get_Context(ctx_gc(gc), CTX_PATH_PEN);
}

int
cv_frcurrentpoint (gc, x, y)
    register GRAPHICS_CONTEXT gc;
    register fract *x, *y;
{       
    return( cv_cast_point_to_fracts(gc_get_currentpoint(gc), x, y) );
}       
        
int    
cv_flcurrentpoint (gc, x, y)
    register GRAPHICS_CONTEXT gc;
    register float *x, *y;
{       
    return( cv_cast_point_to_floats(gc_get_currentpoint(gc), x, y) );
}

/*
 * cv_setfont() - get here via cs_setfont macro from above cscript;
 *		  also called within cscript; pass in font as ref
 */
void
cv_setfont(gc, psfont)
  register GRAPHICS_CONTEXT gc;
  REF 		    psfont;
{
    if (!is_ref_zero(psfont))
	incref(psfont);

    if (!is_ref_zero(gc_get_font(gc)))
	decref(gc_get_font(gc));

    gc_set_font(gc, psfont);
}

#ifndef NEWS_ONLY
/*
 * cs_paintouter()
 * Set a bit in a context which allows this context to paint borders.
 * Should only call this when the GC references a rooted canvas.
 */
void
cs_paintouter(gc)
  REF gc;
{
    register GRAPHICS_CONTEXT realgc;
    REF cvref;

    realgc = (GRAPHICS_CONTEXT)(entity_addr(gc));
    cvref = gc_get_canvas(realgc);

    gc_set_paintouter(realgc, 1);
    if (!is_ref_zero(cvref) && cvref.type != orphan_canvas_type)
	cv_invalidate_clip(rcanvas_of(cvref), 1);
}
#endif

/*
 * cv_paintinner()
 * Set a bit in a context which forbids this context to paint borders.
 * Should only call this when the GC references a rooted canvas.
 */
void
cv_paintinner(gc)
  register GRAPHICS_CONTEXT gc;
{
    REF cvref;

    cvref = gc_get_canvas(gc);
    gc_set_paintouter(gc, 0);
    if (!is_ref_zero(cvref) && cvref.type != orphan_canvas_type) {
	RCANVAS cv = rcanvas_of(cvref);
	RCANVAS i;
	for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
	    cv_invalidate_clip(i, 1);
	if (canvas_get_validclips(cv) && cv->innerclip) {
	    if (canvas_get_screenpart(cv)) {
		SHAPE rasClip = Get_Raster(canvas_get_screenpart(cv),
				RAS_CLIP_AREA);
		SHAPE newRasClip = Copy_Shape(cv->innerclip, NULL,
		    canvas_get_screenposx(cv) - canvas_get_x(cv),
		    canvas_get_screenposy(cv) - canvas_get_y(cv));
		if (rasClip)
		    Intersect_Shape(newRasClip, rasClip, newRasClip);
		Set_Raster(canvas_get_screenpart(cv),
				RAS_CLIP_AREA, newRasClip);
		Destroy_Shape(newRasClip);
	    }
	    if (canvas_get_retainedpart(cv)) {
		SHAPE rasClip = Get_Raster(canvas_get_retainedpart(cv),
			RAS_CLIP_AREA);
		SHAPE newRasClip = Copy_Shape(cv->innerclip, NULL,
		    -canvas_get_x(cv), -canvas_get_y(cv));
		if (rasClip)
		    Intersect_Shape(newRasClip, rasClip, newRasClip);
		Set_Raster(canvas_get_retainedpart(cv),
				RAS_CLIP_AREA, newRasClip);
		Destroy_Shape(newRasClip);
	    }
	}
    }
}

#ifndef NEWS_ONLY
cs_paintthrough(gcref)
    REF gcref;
{
    (gc_ref(gcref))->drawthrough = 1;
}
#endif

/*
 * cv_dontpaintthrough
 */
void
cv_dontpaintthrough(gc)
    register GRAPHICS_CONTEXT gc;
{
    gc->drawthrough = 0;
}

/*
 * cv_setplanemask
 */
void
cv_setplanemask (gc, mask)
    register GRAPHICS_CONTEXT gc;
    unsigned long mask;
{
    Set_Context(gc_get_context(gc), CTX_PLANE_ENABLE, mask);
}

/*
 * cs_currentplanemask
 */
unsigned long
cs_currentplanemask(gc)
    REF gc;
{
    return Get_Context(
	 gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc))),
	 CTX_PLANE_ENABLE);
}


void
cs_flattenpath(gcref)
    REF gcref;
{
    register GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register CONTEXT ctx = ctx_gc(gc);
    register PATH path = path_ctx(ctx);

    if (gc_get_pathisshape(gc))
	return;

    Apply_Path(path, path, ctx, CTX_APPLY_FLATNESS);
}

void
cv_setflat(gc, flatness)
    GRAPHICS_CONTEXT gc;
    fract flatness;
{
    Set_Context(gc_get_context(gc), CTX_FLATNESS, frmul(flatness, flatness));
}

fract
cv_currentflat (gc)
  GRAPHICS_CONTEXT gc;
{
    return frsqrt(Get_Context(ctx_gc(gc), CTX_FLATNESS));
}

void
cs_strokepath(gcref)
    REF gcref;
{
    register GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register CONTEXT ctx = ctx_gc(gc);
    register PATH path = path_ctx(ctx);

    if (gc_get_pathisshape(gc))
	cv_convert_pathshape_to_geometry(gc);

    if (!Get_Context(ctx, CTX_EMPTY))
	Apply_Path(path, path, ctx, CTX_APPLY_LINE_SIZE|CTX_APPLY_LINE_STYLE);
}

void
cv_initgraphics(gc)
  register GRAPHICS_CONTEXT gc;
{

  /* Reset several values in graphics state to their default values */

  /* REMINDMMP -- this check should be done in initgraphics_prim */
  if (cs_isglobalroot(gc_get_canvas(gc)))
    return;
  
  /* Redbook specified initialisations ... */

  cv_newpath(gc);
  cv_initmatrix(gc);
  cv_initclip(gc);
  cv_setrgb8color(gc, 255, 255, 255, 1); /* background to white. */
  cv_setrgb8color(gc, 0, 0, 0, 0);       /* foreground to black. */
  Set_Context(gc_get_context(gc), CTX_LINE_SIZE, 1.0);
  Set_Context(gc_get_context(gc), CTX_LINE_CAP,
    (CTX_line_cap) cs_buttcap);
  Set_Context(gc_get_context(gc), CTX_LINE_JOIN,
    (CTX_line_join) cs_miterjoin);
  /* Reset the dash description, i.e, the line style, dash pattern & dash offset */
  Set_Context(gc_get_context(gc), CTX_LINE_STYLE, CTX_LINE_SOLID);
  Set_Context (gc_get_context(gc), CTX_LINE_PATTERN, NULL);

  Set_Context(gc_get_context(gc), CTX_MITER_LIMIT, 10.0);
  
  /* Canvas related initialisations ... */

  cv_dontpaintthrough(gc);
  cv_paintinner(gc);				/* Don't paint border */
  cv_setplanemask(gc, (unsigned int) ~(0L));	/* All Planes */
  gc_set_printermatch(gc, 1);     		/* Printer matching on. */
  
}

/*
 * cv_initcontext(gc, cvref)
 * Initialise the CTX and gc
 * Can be called at any time to re-initialise the gc and CTX
*/

void
cv_initcontext(gc, cvref)
    register GRAPHICS_CONTEXT gc;
    REF	cvref;
{
    void initcontext();

    initcontext(gc, cvref);
    cv_setplanemask(gc, (unsigned int) ~(0L));
    Set_Context(gc_get_context(gc), CTX_LINE_CAP,
      (CTX_line_cap) cs_buttcap);
    Set_Context(gc_get_context(gc), CTX_LINE_JOIN,
      (CTX_line_join) cs_miterjoin);
    Set_Context(gc_get_context(gc), CTX_LINE_STYLE, CTX_LINE_SOLID);
    Set_Context(gc_get_context(gc), CTX_MITER_LIMIT, 10.0);
}

/*
 * initcontext(gc, cvref)
 * A routine static to this file, used by cv_newcontext() and 
 * cv_initcontext() to initialise fields of the CTX and the gc
 * As a side effect, the canvas slot of the gc will be set to
 * cvref, if cvref is non-NULL
*/

static void
initcontext(gc, cvref)
    register GRAPHICS_CONTEXT gc;
    REF	cvref;
{
    if (!is_ref_zero(cvref))
	cv_setcanvas(gc, cvref, 0);

    /*
     * REMINDMMP -- is this check ever true ? Does this routine
     * ever get called on the GlobalRoot ?
    */
    if (cs_isglobalroot(gc_get_canvas(gc)))
	return;

    /* Initialize some context attributes. */

    gc_set_literalpixels(gc, 0);
    cv_dontpaintthrough(gc);
    cv_paintinner(gc);
    cv_setrgb8color(gc, 255, 255, 255, 1); /* background color to white. */
    cv_setrgb8color(gc, 0, 0, 0, 0);     /* Foreground color to black. */
    gc_set_printermatch(gc, 1);     /* Printer matching on. */

    Set_Context(gc_get_context(gc), CTX_LINE_SIZE, 1.0);

    cv_setflat(gc, fracti(1));
    cv_newpath(gc);
    cv_initmatrix(gc);
    cv_initclip(gc);
}

/*
 * Initialise a new X11 gc.
*/
void
cs_xnewcontext(gcref)
    REF gcref;
{
    register GRAPHICS_CONTEXT realgc = gc_ref(gcref);
    register CONTEXT ctx;	  
    register RASTER raster;

    raster = cv_the_empty_raster();

    ctx = gc_get_context(realgc);
    Static_Context(ctx, CTX_GENERIC, raster);

    /* Initialize some context attributes. */

    gc_set_literalpixels(realgc, 1);
    cv_dontpaintthrough(realgc);
    cv_paintinner(realgc);
    cv_setrgb8color(realgc, 255, 255, 255, 1); /* background color to white. */
    cv_setrgb8color(realgc, 0, 0, 0, 0);     /* Foreground color to black. */
    gc_set_printermatch(realgc, 1);     /* Printer matching on. */
    Set_Context(ctx, CTX_LINE_SIZE, 0.0);
    cv_setflat(realgc, fracti(1));
    gc_set_pathisclosed(realgc, 1);
}
