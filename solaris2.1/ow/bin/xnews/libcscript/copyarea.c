#ident "@(#)copyarea.c	24.28 92/10/08 LIBCSCRIPT SMI"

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

#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>
#include <cscript/cs_transform.h>
#include "cv_common.h"
#include <cscript/cscript.h>

extern SHAPE cv_currentpathwithrule();
#define inoutclip(cv) ((cv)->innerclip?(cv)->innerclip:&(cv)->outerclip)
#define cv_has_mpg(cv) ((Get_Raster((cv)->screenpart, RAS_MPG)))


#define rcv ((RCANVAS)cv)
#define rgccv ((RCANVAS)gccv)

#define cv_any_damage(cv) \
	(cv->graphicsDamage || (cv->type == xn_canvas_type? \
	(rcanvas_of(((RCANVAS)cv)->opaqueparent)->damage \
	|| rcanvas_of(((RCANVAS)cv)->opaqueparent)->graphicsDamage): \
		0))

extern void cv_extend_graphics_damage();
extern SHAPE cv_get_all_damage();
extern SHAPE cv_figure_visible_part();
extern int minimize_exposure;

int	smoothy_max;	/* Controls smooth scrolling option */

/*
 * cv_opaqueclipped - called from cv_shiftarea() and cs_xcopyarea().
 */
static SHAPE
cv_opaqueclipped(cv, p, clientShape)
    RCANVAS cv;
    SHAPE p;
    SHAPE clientShape;
{
    SHAPE temp = clientShape?clientShape:Create_Shape(SHAPE_GENERIC, 0);
    RCANVAS parent = rcanvas_of(cv->opaqueparent);
    RCANVAS i;
    int dx = 0;
    int dy = 0;
    for (i = cv; i && i != parent; i = rcanvas_of(i->parent)) {
        dx += canvas_get_x(i);
        dy += canvas_get_y(i);
    }
    Copy_Shape(&parent->outerclip, temp,
	-dx - canvas_get_x(parent), -dy - canvas_get_y(parent));
    Intersect_Shape(temp, p, temp);
    return temp;
}

int
cv_unobscured(cv, gc)
    RCANVAS cv;
    GRAPHICS_CONTEXT gc;
{
    static Static_Obj(vis, static struct class_SHAPE);
    static int init;

    if (init == 0) {
	Static_Shape(&vis, SHAPE_GENERIC, 0);
	init = 1;
    }

    if (canvas_get_validclips(cv)
	&& gc_get_drawthrough(gc) == 0
	&& canvas_get_drawthrough(cv) == 0
	&& !cv->retainedclipnotempty)
	    return 1;
    else
	(void)cv_figure_visible_part(cv, 0, 0, &vis);

    Translate_Shape(&vis, canvas_get_x(cv), canvas_get_y(cv));
    Differ_Shape(&cv->outerclip, &vis, &vis);

    return (Get_Shape(&vis, SHAPE_EMPTY));
}

#ifndef NEWS_ONLY
/*
 * This is called exclusively from X11/dix/xcsProcs.c:xcs_copyarea().
 */
int
cs_xshiftarea(gcref, dx, dy, x1, y1, x2, y2)
    REF gcref;
    int dx, dy, x1, y1, x2, y2;
{
    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    static Static_Obj(shape, static struct class_SHAPE);
    static int init;

    if (init == 0) {
	Static_Shape(&shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	init = 1;
    }

    if (x1 > 32766)
	x1 = 32766;
    if (y1 > 32766)
	y1 = 32766;
    if (x2 > 32766)
	x2 = 32766;
    if (y2 > 32766)
	y2 = 32766;
    Bound_Shape(&shape, x1, y1, x2, y2);

/* REMIND - this is unnecessary HACK except to make sure the shared
 * NeWS & X shiftarea does the right thing with the colors
 */
    gc_set_fgpixel(gc, Get_Col_Index(
		Get_Context(gc_get_context(gc), CTX_COLOR)));
    gc_set_bgpixel(gc, Get_Col_Index(
		Get_Context(gc_get_context(gc), CTX_BACK_COLOR)));
/* end of HACK */

    return cv_shiftarea(gc, (double) dx, (double) dy, 0, &shape);
}
#endif


/*
 * This is called exclusively by the NeWS operator 'copyarea'.
 * gr_misc.c:copyarea()->cs_common.h:cs_{eo,}frshiftarea()->here.
 */
int
cv_shiftareawithrule(gc, dx, dy, fillrule)
    GRAPHICS_CONTEXT gc;
    double 	dx, dy;
    CTX_area_style fillrule;
{
    SHAPE shape = cv_currentpathwithrule(gc, fillrule);
    int ret = cv_shiftarea(gc, dx, dy, 1, shape);
    Destroy_Shape(shape);
    cv_newpath(gc);
    return ret;
}

/*
 * cv_shiftarea
 *
 * Take the currentpath and shift it by dx and dy in gc's canvas.
 * this consumes the currentpath.
 * The following fields of the gc are used:
 *
 *	CTX_SHAPE
 *	CTX_CLIP_AREA
 *	CTX_BACK_COLOR
 *	CTX_COLOR
 *	CTX_ROP
 *	CTX_FILL_STYLE
 *	CTX_PLANE_ENABLE
 */
static int
cv_shiftarea(gc, dx, dy, damage, shape)
    GRAPHICS_CONTEXT gc;
    double 	dx, dy;
    int         damage;
    SHAPE	shape;
{
    int 	tdx, tdy, isDamage;
    POINT	pt;
    COORD_2D	coord;
    REF		cvref;
    OCANVAS	cv;

    CONTEXT ctx			= gc_get_context(gc);
    SHAPE clipshape		= Get_Context(ctx, CTX_CLIP_AREA);
    COLOR *ctxbackcolor		= Get_Context(ctx, CTX_BACK_COLOR);
    COLOR *ctxcolor		= Get_Context(ctx, CTX_COLOR);
    CTX_rop ctxrop		= Get_Context(ctx, CTX_ROP);
    CTX_fill_style ctxfillstyle	= Get_Context(ctx, CTX_FILL_STYLE);
    unsigned long ctxplanemask	= Get_Context(ctx, CTX_PLANE_ENABLE);

    static CONTEXT scratch;
    static RASTER tempRaster;
    static Static_Obj(oldVis, static struct class_SHAPE);
    static Static_Obj(newVis, static struct class_SHAPE);
    static Static_Obj(retVis, static struct class_SHAPE);
    static Static_Obj(retClipVis, static struct class_SHAPE);
    static Static_Obj(vis, static struct class_SHAPE);
    static Static_Obj(temp, static struct class_SHAPE);

    if (scratch == 0) {
        tempRaster = Create_Raster(RAS_MEMORY, 0);
        Set_Raster(tempRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
        Set_Raster(tempRaster, RAS_DEPTH, 1);
        scratch = Create_Context(CTX_GENERIC, tempRaster);
	Static_Shape(&oldVis, SHAPE_GENERIC, 0);
	Static_Shape(&newVis, SHAPE_GENERIC, 0);
	Static_Shape(&retVis, SHAPE_GENERIC, 0);
	Static_Shape(&retClipVis, SHAPE_GENERIC, 0);
	Static_Shape(&vis, SHAPE_GENERIC, 0);
	Static_Shape(&temp, SHAPE_GENERIC, 0);
    }

    cvref = gc_get_canvas(gc);
    cv = ocanvas_of(cvref);
    if (cv->type != orphan_canvas_type)
        cv_validate_clip(cv, gc->drawthrough, gc->paintouter, 0);
 
    if (cv->type == xn_canvas_type && rcv->retained && cv->retainedpart == 0)
        cv_create_memoryraster(cv);

    /* Flush the colors through... */
    if ((!gc_get_literalpixels(gc)) && canvas_get_depth(cv) == 1) {
	if (Set_Context(ctx, CTX_HALFTONE_PATTERN,
		    gray_pattern_index(gc_get_fgpixel(gc)) ) != NULL) {
	    cv_setcurfgpixel (gc, 0L);
	    cv_setcurbgpixel (gc, 1L);
	}
	else {
	    if (is_black_pixel(gc_get_fgpixel(gc)))
		cv_setcurfgpixel(gc, 0L);
	    else
		cv_setcurfgpixel(gc, 1L);
	}
    } else {
        cv_setcurfgpixel(gc, gc_get_fgpixel(gc));
	cv_setcurbgpixel(gc, gc_get_bgpixel(gc));
    }

    /* Figure out the amount to shift; */
    if (canvas_get_retainedpart(cv) == 0 &&
        (cv->type == orphan_canvas_type || rcv->mapped == 0))
        return 0;
    isDamage = 0;
    if (gc_get_transform(gc)) {
        cv_dtransform(gc_get_transform(gc), dx, dy, &tdx, &tdy);
    }
    else {
	tdx = dx; tdy = dy;
    }

    /* Remove overlays from the screen. */
    if (cv->type == xn_canvas_type && rcv->screenpart)
	cv_overlaysdown();
	/* check to see if the area to be copied is not in the retained
	canvas clip shape. The reason to do this is that drawing is not
	saved to the retained unless it is clipped by the clip shape.
	Thus the possibility exists that drawing will occur but the
	retained (incorrect image of the canvas) will be copied unless
	this is checked.  Also the possibility that the destination is
	obscured must be dealt with.
	*/ 
    if (rcv->retained && (canvas_get_retainedpart(cv) != 0)) {
	/* retVis has overlap of src */
	Intersect_Shape(shape, &cv->retainedpart->RAS_CLIP_AREA, &retVis);
	Translate_Shape(shape, tdx, tdy);
	/* newVis has overlap of dst */
	Intersect_Shape(shape, &cv->retainedpart->RAS_CLIP_AREA, &newVis);
	Translate_Shape(shape, -tdx, -tdy);
	Copy_Shape(&cv->retainedpart->RAS_CLIP_AREA, &retClipVis, 0, 0);
    } else {
	Destroy_Shape(&retVis);
	retVis.SHAPE_SIZE = 0;
	Destroy_Shape(&newVis);
	newVis.SHAPE_SIZE = 0;
	Destroy_Shape(&retClipVis);
	retClipVis.SHAPE_SIZE = 0;
    }

    /* if both src and dst are visible do just like other drawing
    primitives do - ignore the retained and wait for a canvas hierarchy
    change to update the retained bits */
	if ( !cv->retainedpart ||
    		((retVis.SHAPE_SIZE == 0) && (newVis.SHAPE_SIZE == 0)
		&& (cv->type == xn_canvas_type)) ||
		(cv->type == xn_canvas_type && rcv->mapped &&
         	(gc->drawthrough || is_ref_zero(rcv->topchild)) )
	 	&& cv_unobscured(rcv, gc)) {

        /* The source will be a screen raster for this rooted canvas */
	/* Get the old and new visible parts (in cv's coordinate system) */

#ifdef OWGX_OPTO_DAMAGE
	/* get the clip part, not just the visible part */
	if (cv_has_mpg(rcv) && minimize_exposure) {
	    cv_figure_clip_part(rcv,
		(gc->drawthrough)?0:1, (gc_get_paintouter(gc))?0:1, &vis);
	} else {
	    (void)cv_figure_visible_part(rcv,
		(gc->drawthrough)?0:1, (gc_get_paintouter(gc))?0:1, &vis);
	}
#else 
	(void)cv_figure_visible_part(rcv,
		(gc->drawthrough)?0:1, (gc_get_paintouter(gc))?0:1, &vis);
#endif /* OWGX_OPTO_DAMAGE */


	Intersect_Shape(&vis, shape, &oldVis);
	Copy_Shape(shape, &newVis, tdx, tdy);
	Intersect_Shape(&newVis, &vis, &newVis);
	if (clipshape)
	    Intersect_Shape(&newVis, clipshape, &newVis);

	/* Shift the old visible part, VP(old),
         * And set some scratch attributes 
         */
        Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
        Set_Context(scratch, CTX_COLOR, ctxcolor);
        Set_Context(scratch, CTX_ROP, ctxrop);
        Set_Context(scratch, CTX_FILL_STYLE, ctxfillstyle);
        Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);
        Set_Context(scratch, CTX_CLIP_AREA, &newVis);
        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, tdx, tdy));
        {
            int smooth = 0;
            RASTER rst = canvas_get_screenpart((RCANVAS)cv);
            if (smoothy_max != 0 && abs(tdy) <= smoothy_max) {
                smooth = 1;
                rst->RAS_SMOOTH_SCROLL = RAS_SMOOTH_SCROLL_ON;
            }
            Set_Context(scratch, CTX_RASTER, rst);
            Display_Raster(rst, scratch, &oldVis);
            if (smooth)
                rst->RAS_SMOOTH_SCROLL = RAS_SMOOTH_SCROLL_OFF;
            Set_Context(scratch, CTX_CLIP_AREA, 0);
        }
	/*    Damage the newly exposed parts
         *    of the area: VP(new) - Shift of VP(old),
	 *    as well as any copied damage: Shift of (prior damage)
	 */
	if (cv_any_damage(cv)) {
            static Static_Obj(extraDamage, static struct class_SHAPE);
	    static int init;

	    if (init == 0) {
		Static_Shape(&extraDamage, SHAPE_GENERIC, 0);
		init = 1;
	    }
            (void)cv_get_all_damage(rcv, &extraDamage);
	    if (!Get_Shape(&extraDamage, SHAPE_EMPTY)) {
	        isDamage++;
	        Translate_Shape(&extraDamage, tdx, tdy);
	        if (clipshape)
		    Intersect_Shape(&extraDamage, clipshape, &extraDamage);
		/* damage only the canvas cv */
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
		    canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&extraDamage, &cv->outerclip, &extraDamage);
    		if (rcv->transparent && damage)
                    cv_restore_sibs(rcv, rcanvas_of(rcv->prev), &extraDamage, 0, 1, 1);
		else if (damage)
		    cv_add_damage(rcv, &extraDamage, 0, 0);
		else {
		    if (cv->type == xn_canvas_type)
		        Translate_Shape(&extraDamage,
			    -canvas_get_x(rcv), -canvas_get_y(rcv));
		    cv_extend_graphics_damage(rcv, &extraDamage);
		}
	    }
	}
	Copy_Shape(&oldVis, &temp, tdx, tdy);
	Differ_Shape(&newVis, &temp, &temp);
	if (cv->type == xn_canvas_type)
	    Translate_Shape(&temp, canvas_get_x(rcv), canvas_get_y(rcv));
	Intersect_Shape(&temp, &cv->outerclip, &temp);
	if ((cv->type == xn_canvas_type) && !Get_Shape(&temp, SHAPE_EMPTY)) {
	    isDamage++;
	    /* damage only the canvas cv */
	    if (rcv->transparent && damage)
                cv_restore_sibs(rcv, rcanvas_of(rcv->prev), &temp, 0, 1, 1);
	    else if (damage)
	        cv_add_damage(rcv, &temp, 0, 0);
	    else {
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		cv_extend_graphics_damage(rcv, &temp);
	    }
	}
    } else if ((cv->type == xn_canvas_type) && (retVis.SHAPE_SIZE != 0)) { 
		/* retained src - use screen src and retained src both
		to retained src retained src to retained dst, then
		retained dst to screen dst*/
        RASTER retained = canvas_get_retainedpart(cv);
        SHAPE oldClip = Get_Raster(retained, RAS_CLIP_AREA);

        /* Blt the visible bits into the retained canvas */
        if (oldClip)
            Use_Obj(oldClip);
        if (!Get_Raster(retained, RAS_DOUBLE_BUFFERED))
	    Set_Raster(retained, RAS_CLIP_AREA, 0);
        if (cv->type == xn_canvas_type && rcv->mapped) {
            CONTEXT sgc = cv->screeninfo->scratchgc;
            RASTER rst = Get_Context(sgc, CTX_RASTER);

            (void)cv_figure_visible_part(cv, 1, 1, &temp);
            Set_Context(sgc, CTX_RASTER, retained);
	    Set_Context(sgc, CTX_RASTER_PEN, Point_I2D(&pt,0,0));
		Copy_Shape(shape, &newVis, tdx, tdy);
		Intersect_Shape(&newVis, &temp, &newVis);
	    Display_Raster(rcv->screenpart, sgc, &newVis);
            Set_Context(sgc, CTX_RASTER, rst);
            /* temp will be used later */
	}
	/* Set up retained visible */
	if (cv->type == xn_canvas_type) {
	    if (rcv->transparent) {
	        /* must clip against opaque parent */
		SHAPE tmp = Copy_Shape(inoutclip(rcv), NULL,
		-canvas_get_x(rcv), -canvas_get_y(rcv));
		(void)cv_opaqueclipped(rcv, tmp, &vis);
		Destroy_Shape(tmp);
	    } else
		Copy_Shape(inoutclip(rcv), &vis,
		-canvas_get_x(rcv), -canvas_get_y(rcv));
        } else /* no need to translate */
	    Copy_Shape(&cv->outerclip, &vis, 0, 0);

        /* Get the old and new visible shapes */
	Intersect_Shape(shape, &vis, &oldVis);
	Copy_Shape(shape, &retVis, tdx, tdy);
	Intersect_Shape(&retVis, &vis, &newVis);
	if (clipshape)
	    Intersect_Shape(&retVis, clipshape, &retVis);

	/* get the rest of the src bit on screen that are not correct
	in retained */

	{ CTX_rop     old_rop = Get_Context(scratch, CTX_ROP);

	Set_Context(scratch, CTX_ROP, CTX_ROP_DRAW);
	Differ_Shape(&oldVis, &retClipVis, &newVis);
	Set_Context(scratch, CTX_RASTER, retained);
	Set_Context(scratch, CTX_CLIP_AREA, 0);
	Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,0,0));
	Display_Raster(rcv->screenpart, scratch, &newVis);
	Set_Context(scratch, CTX_ROP, old_rop);
	}

	/* Set some scratch attributes */
	Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
	Set_Context(scratch, CTX_COLOR, ctxcolor);
	Set_Context(scratch, CTX_ROP, ctxrop);
	Set_Context(scratch, CTX_FILL_STYLE, ctxfillstyle);
	Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);

	/* Shift the bits in the retained part */
	Set_Context(scratch, CTX_RASTER, retained);
	Set_Context(scratch, CTX_CLIP_AREA, &retVis);
        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, tdx, tdy));
	Display_Raster(retained, scratch, &oldVis);
	Set_Context(scratch, CTX_CLIP_AREA, 0);
	Set_Context(scratch, CTX_RASTER, tempRaster);

	/* Blt the bits back from the retained raster */
	{
    	    if (cv->type == xn_canvas_type && rcv->mapped) {
                CONTEXT sgc = cv->screeninfo->scratchgc;
                RASTER rst = Get_Context(sgc, CTX_RASTER);
    	    
    	        Set_Context(sgc, CTX_RASTER, rcv->screenpart);
    	        Set_Context(sgc, CTX_RASTER_PEN, Point_I2D(&pt, 0, 0));
    	        Display_Raster(retained, sgc, &retVis);
    	        Set_Context(sgc, CTX_RASTER, rst);
    	    }
	} 
		
	Set_Raster(retained, RAS_CLIP_AREA, oldClip);
	if (oldClip)
	    Destroy_Shape(oldClip);

    } else if ((cv->type == xn_canvas_type) && (newVis.SHAPE_SIZE != 0)) { 
				/* retained dst not retained src - get
				bits from screen send them to screen
				dst and retained dst */
        RASTER retained = canvas_get_retainedpart(cv);
        SHAPE oldClip = Get_Raster(retained, RAS_CLIP_AREA);

        /* Blt the visible bits into the retained canvas */
        if (oldClip)
            Use_Obj(oldClip);
        if (!Get_Raster(retained, RAS_DOUBLE_BUFFERED))
	    Set_Raster(retained, RAS_CLIP_AREA, 0);
        if (cv->type == xn_canvas_type && rcv->mapped) {
            CONTEXT sgc = cv->screeninfo->scratchgc;
            RASTER rst = Get_Context(sgc, CTX_RASTER);

            (void)cv_figure_visible_part(cv, 1, 1, &temp);
            Set_Context(sgc, CTX_RASTER, retained);
	    Set_Context(sgc, CTX_RASTER_PEN, Point_I2D(&pt,0,0));
	    /* new */
		Copy_Shape(shape, &newVis, tdx, tdy);
		Intersect_Shape(&newVis, &temp, &newVis);
		/* new */
	    /* Display_Raster(rcv->screenpart, sgc, &temp); */
	    Display_Raster(rcv->screenpart, sgc, &newVis);
            Set_Context(sgc, CTX_RASTER, rst);
            /* temp will be used later */
	}
	/* Set up retained visible */
	if (cv->type == xn_canvas_type) {
	    if (rcv->transparent) {
	        /* must clip against opaque parent */
		SHAPE tmp = Copy_Shape(inoutclip(rcv), NULL,
		-canvas_get_x(rcv), -canvas_get_y(rcv));
		(void)cv_opaqueclipped(rcv, tmp, &vis);
		Destroy_Shape(tmp);
	    } else
		Copy_Shape(inoutclip(rcv), &vis,
		-canvas_get_x(rcv), -canvas_get_y(rcv));
        } else /* no need to translate */
	    Copy_Shape(&cv->outerclip, &vis, 0, 0);

        /* Get the old and new visible shapes */
	Intersect_Shape(shape, &vis, &oldVis);
	/* old Copy_Shape(shape, &newVis, tdx, tdy); */
	Copy_Shape(shape, &retVis, tdx, tdy);
	Intersect_Shape(&retVis, &vis, &newVis);
	if (clipshape)
	    Intersect_Shape(&retVis, clipshape, &retVis);

	/* Set some scratch attributes */
	Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
	Set_Context(scratch, CTX_COLOR, ctxcolor);
	Set_Context(scratch, CTX_ROP, ctxrop);
	Set_Context(scratch, CTX_FILL_STYLE, ctxfillstyle);
	Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);

	/* Shift the bits in the retained part */
	Set_Context(scratch, CTX_RASTER, rcv->screenpart);
	Set_Context(scratch, CTX_CLIP_AREA, &retVis);
        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, tdx, tdy));
	Display_Raster(rcv->screenpart, scratch, &oldVis);
	    Set_Context(scratch, CTX_RASTER, retained);
	    Display_Raster(rcv->screenpart, scratch, &oldVis);
	Set_Context(scratch, CTX_CLIP_AREA, 0);
	Set_Context(scratch, CTX_RASTER, tempRaster);

	/* Blt the bits back from the retained raster */
	if (cv->type == xn_canvas_type && rcv->mapped) {
            CONTEXT sgc = cv->screeninfo->scratchgc;
            RASTER rst = Get_Context(sgc, CTX_RASTER);
	    
	    Set_Context(sgc, CTX_RASTER, rcv->screenpart);
	    Set_Context(sgc, CTX_RASTER_PEN, Point_I2D(&pt, 0, 0));
	    /* Display_Raster(retained, sgc, &temp); */
	    Display_Raster(rcv->screenpart, sgc, &retVis);
	    Set_Context(sgc, CTX_RASTER, rst);
	}
	Set_Raster(retained, RAS_CLIP_AREA, oldClip);
	if (oldClip)
	    Destroy_Shape(oldClip);
    } else { /* retained to retained - no screen at all */
        RASTER retained = canvas_get_retainedpart(cv);
        SHAPE oldClip = Get_Raster(retained, RAS_CLIP_AREA);

        /* Blt the visible bits into the retained canvas */
        if (oldClip)
            Use_Obj(oldClip);
        if (!Get_Raster(retained, RAS_DOUBLE_BUFFERED))
	    Set_Raster(retained, RAS_CLIP_AREA, 0);
        if (cv->type == xn_canvas_type && rcv->mapped) {
            CONTEXT sgc = cv->screeninfo->scratchgc;
            RASTER rst = Get_Context(sgc, CTX_RASTER);

            (void)cv_figure_visible_part(cv, 1, 1, &temp);
            Set_Context(sgc, CTX_RASTER, retained);
	    Set_Context(sgc, CTX_RASTER_PEN, Point_I2D(&pt,0,0));
	    Copy_Shape(shape, &newVis, tdx, tdy);
	    Intersect_Shape(&newVis, &temp, &newVis);
	    Display_Raster(rcv->screenpart, sgc, &newVis);
            Set_Context(sgc, CTX_RASTER, rst);
            /* temp will be used later */
	}
	/* Set up retained visible */
	if (cv->type == xn_canvas_type) {
	    if (rcv->transparent) {
	        /* must clip against opaque parent */
		SHAPE tmp = Copy_Shape(inoutclip(rcv), NULL,
		-canvas_get_x(rcv), -canvas_get_y(rcv));
		(void)cv_opaqueclipped(rcv, tmp, &vis);
		Destroy_Shape(tmp);
	    } else
		Copy_Shape(inoutclip(rcv), &vis,
		-canvas_get_x(rcv), -canvas_get_y(rcv));
        } else /* no need to translate */
	    Copy_Shape(&cv->outerclip, &vis, 0, 0);

        /* Get the old and new visible shapes */
	Intersect_Shape(shape, &vis, &oldVis);
	/* old Copy_Shape(shape, &newVis, tdx, tdy); */
	Copy_Shape(shape, &retVis, tdx, tdy);
	Intersect_Shape(&retVis, &vis, &newVis);
	if (clipshape)
	    Intersect_Shape(&retVis, clipshape, &retVis);

	/* Set some scratch attributes */
	Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
	Set_Context(scratch, CTX_COLOR, ctxcolor);
	Set_Context(scratch, CTX_ROP, ctxrop);
	Set_Context(scratch, CTX_FILL_STYLE, ctxfillstyle);
	Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);

	/* Shift the bits in the retained part */
	Set_Context(scratch, CTX_RASTER, retained);
	/* whole thing to move */
	/* orig: Set_Context(scratch, CTX_CLIP_AREA, &retVis); */
	if (retClipVis.SHAPE_SIZE != 0)
	    Intersect_Shape(&oldVis, &retClipVis, &newVis);
	else 
	    Copy_Shape(&oldVis, &newVis, 0, 0);
	Translate_Shape(&newVis, tdx, tdy);
	Set_Context(scratch, CTX_CLIP_AREA, &newVis);
        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, tdx, tdy));
	Display_Raster(retained, scratch, &oldVis);
	if (cv->type == xn_canvas_type && rcv->mapped) {
		if (retClipVis.SHAPE_SIZE != 0)
		    Differ_Shape(&oldVis, &retClipVis, &newVis);
		else 
		    Copy_Shape(&oldVis, &newVis, 0, 0);
		Translate_Shape(&newVis, tdx, tdy);
		Set_Context(scratch, CTX_RASTER, rcv->screenpart);
		Set_Context(scratch, CTX_CLIP_AREA, &newVis);
		Translate_Shape(&oldVis, (int) (-cv->trans[0][0]), 
			(int) (-cv->trans[1][1]));
		Display_Raster(rcv->screenpart, scratch, &oldVis);
		Translate_Shape(&oldVis, (int) (cv->trans[0][0]), 
			(int) (cv->trans[1][1]));
		Set_Context(scratch, CTX_CLIP_AREA, 0);
		Set_Context(scratch, CTX_RASTER, tempRaster);
	}

	/* Blt the bits back from the retained raster */
	if (cv->type == xn_canvas_type && rcv->mapped) {
            CONTEXT sgc = cv->screeninfo->scratchgc;
            RASTER rst = Get_Context(sgc, CTX_RASTER);

	    Set_Raster(rcv->screenpart, RAS_CLIP_AREA, 0);
	    
	    if (retClipVis.SHAPE_SIZE != 0)
	    	Differ_Shape(&oldVis, &retClipVis, &newVis);
	    else
		Copy_Shape(&oldVis, &newVis, 0, 0);
	    Translate_Shape(&newVis, tdx, tdy);
	    Set_Context(sgc, CTX_RASTER, retained);
	    Set_Context(sgc, CTX_RASTER_PEN, Point_I2D(&pt, 0, 0));
	    /* Display_Raster(retained, sgc, &temp); */
	    /* Translate_Shape(&oldVis, (int) (-cv->trans[0][0]), 
		(int) (-cv->trans[1][1])); */
	    Set_Context(sgc, CTX_CLIP_AREA, &newVis);
	    Display_Raster(rcv->screenpart, sgc, &newVis);
	    /* Translate_Shape(&newVis, (int) (cv->trans[0][0]), 
		p((int) (cv->trans[1][1])); */
	    if (retClipVis.SHAPE_SIZE != 0)
	    	Intersect_Shape(&oldVis, &retClipVis, &newVis);
	    else
		Copy_Shape(&oldVis, &newVis, 0, 0);
	    Translate_Shape(&newVis, tdx, tdy);
	    Set_Context(sgc, CTX_RASTER, rcv->screenpart);
	    Set_Context(sgc, CTX_CLIP_AREA, &newVis);
	    Display_Raster(retained, sgc, &newVis);
	    Set_Context(sgc, CTX_RASTER, rst);
	}
	Set_Raster(retained, RAS_CLIP_AREA, oldClip);
	if (oldClip)
	    Destroy_Shape(oldClip);
    } 
    if (retClipVis.SHAPE_SIZE != 0)
    	Copy_Shape( &retClipVis, &cv->retainedpart->RAS_CLIP_AREA, 0, 0);
    return isDamage;
}

/*
 * cv_fillupretained -
 *	Take pointer to rooted canvas as arg since we need
 *	information other than just the retained raster.
 */
static void 
cv_fillupretained(cv, affected)
    RCANVAS cv;
    SHAPE affected;
{
    CONTEXT scratch = cv->screeninfo->scratchgc;
    POINT pt;
    RASTER raster = Get_Context(scratch, CTX_RASTER);
    RASTER retained = canvas_get_retainedpart(cv);
    static Static_Obj(temp, static struct class_SHAPE);
    static int init;

    if (init == 0) {
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	init = 1;
    }

    (void)cv_figure_visible_part(cv, 1, 1, &temp);
      Intersect_Shape(&temp, affected, &temp);
    Set_Context(scratch, CTX_RASTER, retained);
    Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,0,0));
    Display_Raster(canvas_get_screenpart(cv), scratch, &temp);
    Set_Context(scratch, CTX_RASTER, raster);
}


#ifndef NEWS_ONLY
/* Use
        cs_xcopyarea(gc, cv, x, y, x1, y1, x2, y2, 0, 0)
   for normal copyarea and
        cs_xcopyarea(gc, cv, x, y, x1, y1, x2, y2, 1, planes)
   for copyplane.
*/

int
cs_xcopyarea(gcref, cvref, x, y, x1, y1, x2, y2, planes)
    REF gcref,
     	cvref;
    int x, y, x1, y1, x2, y2;
    int planes;
{
    int		dx, dy, isDamage;
    unsigned long oldPlanes;
    POINT	pt;
    COORD_2D	coord;
    REF		gccvref;
    OCANVAS	gccv;

    GRAPHICS_CONTEXT gc		= gc_ref(gcref);
    CONTEXT ctx			= gc_get_context(gc);
    OCANVAS cv			= ocanvas_of(cvref);
    SHAPE clipshape		= Get_Context(ctx, CTX_CLIP_AREA);
    COLOR *ctxbackcolor		= Get_Context(ctx, CTX_BACK_COLOR);
    COLOR *ctxcolor		= Get_Context(ctx, CTX_COLOR);
    CTX_rop ctxrop		= Get_Context(ctx, CTX_ROP);
    CTX_fill_style ctxfillstyle	= Get_Context(ctx, CTX_FILL_STYLE);
    unsigned long ctxplanemask	= Get_Context(ctx, CTX_PLANE_ENABLE);

    static CONTEXT scratch;
    static RASTER tempRaster;
    static Static_Obj(oldVis, static struct class_SHAPE);
    static Static_Obj(newVis, static struct class_SHAPE);
    static Static_Obj(curshape, static struct class_SHAPE);
    static Static_Obj(temp, static struct class_SHAPE);

    if (scratch == 0) {
	Static_Shape(&oldVis, SHAPE_GENERIC, 0);
	Static_Shape(&newVis, SHAPE_GENERIC, 0);
	Static_Shape(&curshape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	Static_Shape(&temp, SHAPE_GENERIC, 0);
        tempRaster = Create_Raster(RAS_MEMORY, 0);
        Set_Raster(tempRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
        Set_Raster(tempRaster, RAS_DEPTH, 1);
        scratch = Create_Context(CTX_GENERIC, tempRaster);
    }

    gccvref = gc_get_canvas(gc);
    gccv = ocanvas_of(gccvref);

    if (cv->type == xn_canvas_type
	&& rcv->retained
	&& canvas_get_retainedpart(cv) == 0)
	    cv_create_memoryraster(cv);
    if (gccv->type == xn_canvas_type
	&& rgccv->retained
	&& canvas_get_retainedpart(gccv) == 0)
	    cv_create_memoryraster(gccv);

    if (canvas_get_retainedpart(cv) == 0 &&
        (cv->type == orphan_canvas_type || rcv->mapped == 0))
        return 0;

    isDamage = 0;
    if (x1 > 32766)
	x1 = 32766;
    if (y1 > 32766)
	y1 = 32766;
    if (x2 > 32766)
	x2 = 32766;
    if (y2 > 32766)
	y2 = 32766;
    Bound_Shape(&curshape, x1, y1, x2, y2);

    if (canvas_get_retainedpart(gccv)
	&& (gccv->type == orphan_canvas_type
	 || gc->drawthrough == 0
	 || rgccv->mapped == 0)) {
	/* Blt from retained source to either screen, memory, or screen
	 * and memory.  If the source is mapped and drawthrough is not
	 * true, fill up the retained part with the screen bits.
	 * If source is mapped and drawthrough is true, you would blt
	 * from the screen.
	 */
        int bltedToScreen = 0;
        assert(canvas_get_retainedpart(gccv));

        /* Spread copied damage, if any */
        if (cv_any_damage(gccv)) {
            static Static_Obj(extraDamage, static struct class_SHAPE);
	    static int init;

	    if (init == 0) {
		Static_Shape(&extraDamage, SHAPE_GENERIC, 0);
		init = 1;
	    }
            (void)cv_get_all_damage(rgccv, &extraDamage);
            if (!Get_Shape(&extraDamage, SHAPE_EMPTY)) {
                Translate_Shape(&extraDamage, x - x1, y - y1);
                if (clipshape)
                    Intersect_Shape(&extraDamage, clipshape, &extraDamage);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&extraDamage, &cv->outerclip, &extraDamage);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &extraDamage);
                isDamage++;
            }
        }

        /* get the source region (of the retained raster) */
        if (gccv->type == xn_canvas_type) {
	    if (rgccv->transparent) {
		SHAPE temp = Copy_Shape(inoutclip(rgccv), NULL,
		    -canvas_get_x(rgccv), -canvas_get_y(rgccv));
		(void)cv_opaqueclipped(rgccv, temp, &oldVis);
		Intersect_Shape(&oldVis, &curshape, &oldVis);
		Destroy_Shape(temp);
	    } else {
		Copy_Shape(inoutclip(rgccv), &oldVis,
		    -canvas_get_x(rgccv), -canvas_get_y(rgccv));
		Intersect_Shape(&oldVis, &curshape, &oldVis);
	    }
        } else /* no need to translate */
	    Intersect_Shape(&curshape, &gccv->outerclip, &oldVis);

        /* Start setting the context and source raster attributes */
        if (planes) {
	    Set_Context(scratch, CTX_FILL_RASTER,
			canvas_get_retainedpart(gccv));
	    Set_Context(scratch, CTX_FILL_STYLE, CTX_FILL_OPAQUE_STIPPLED);
	    oldPlanes = Get_Raster(canvas_get_retainedpart(gccv),
		RAS_PLANE_ENABLE);
	    Set_Raster(canvas_get_retainedpart(gccv),
		RAS_PLANE_ENABLE, planes);
        } else {
	    Set_Context(scratch, CTX_FILL_RASTER, 0);
	    Set_Context(scratch, CTX_FILL_STYLE, CTX_FILL_SOLID);
        }
        Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
        Set_Context(scratch, CTX_COLOR, ctxcolor);
        Set_Context(scratch, CTX_ROP, ctxrop);
	Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);

        /* if mapped, fill up the retained part; look at overlays */
        if (gccv->type == xn_canvas_type && rgccv->mapped) {
	    if (!Get_Raster(canvas_get_retainedpart(gccv),RAS_DOUBLE_BUFFERED))
                Set_Raster(canvas_get_retainedpart(gccv), RAS_CLIP_AREA, 0);
            cv_invalidate_clip(rgccv, 1);
            cv_fillupretained(rgccv, &oldVis);
            cv_overlaysdown();
        }

        if (cv->type == xn_canvas_type && rcv->mapped) {
	    RASTER      ras = canvas_get_screenpart(rcv);
	    static SHAPE oldrasclip;
	    POINT pt;

	    /* destination is the screen raster */
	    /* get the visible destination region (of the screen raster) */
	    bltedToScreen = 1;
	    cv_overlaysdown();

	    /* curshape in screen coords */
	/* 	if (gccv->type != orphan_canvas_type) */
	    Translate_Shape(&curshape, x - x1, y - y1);
#ifdef OWGX_OPTO_DAMAGE
	    if (cv_has_mpg(rcv) && minimize_exposure) {
		cv_figure_clip_part(rcv,
		   !gc_get_drawthrough(gc), !gc_get_paintouter(gc), &newVis);
	    } else {
		(void)cv_figure_visible_part(rcv,
		   !gc_get_drawthrough(gc), !gc_get_paintouter(gc), &newVis);
	    }
#else
	    (void)cv_figure_visible_part(rcv,
		   !gc_get_drawthrough(gc), !gc_get_paintouter(gc), &newVis);
#endif /*OWGX_OPTO_DAMAGE */
	    if (clipshape)
		Intersect_Shape(&newVis, clipshape, &newVis);
	    Intersect_Shape(&newVis, &curshape, &newVis);

	    /* figure out the "relative" amount to translate when copying */
	    dx = x - x1;
	    dy = y - y1;
	    Set_Context(scratch, CTX_CLIP_AREA, &newVis);
	    Set_Context(scratch, CTX_RASTER, ras);
	    Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
            Set_Context(scratch, CTX_FILL_ORG, Point_I2D(&pt, dx, dy));

	    /*
	     * disable the raster clipping if it is invalid
	     * we don't need it as we figured it out anyway
	     */

	    if ((!canvas_get_validclips(rcv)) &&
		(!Get_Raster(ras, RAS_DOUBLE_BUFFERED))) {
		    cv_validate_clip(cv, gc->drawthrough, gc->paintouter,
		    	0);
	   	/* Set_Raster(ras, RAS_CLIP_AREA, 0); */
	    }

	    if (planes) {
		Display_Shape(&curshape, scratch, 0);
	    }
	    else {
	        Display_Raster(canvas_get_retainedpart(gccv), scratch, &oldVis);
	    }
        }
        if (cv->retainedpart) {
            /* destination is the memory raster */
            /* get the visible destination region (of the memory raster) */
	    if (!bltedToScreen)
		Translate_Shape(&curshape, x - x1, y - y1);
            if (cv->type == xn_canvas_type) {
		if (rcv->transparent) {
		    SHAPE temp = Copy_Shape(inoutclip(rcv), NULL,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		    (void)cv_opaqueclipped(rcv, temp, &newVis);
		    Intersect_Shape(&newVis, &curshape, &newVis);
		    Destroy_Shape(temp);
		} else {
		    Copy_Shape(inoutclip(rcv), &newVis,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		    Intersect_Shape(&newVis, &curshape, &newVis);
		}
            } else /* no need to translate */
                Intersect_Shape(&curshape, &cv->outerclip, &newVis);
            if (clipshape)
                Intersect_Shape(&newVis, clipshape, &newVis);
	    if (!Get_Raster(canvas_get_retainedpart(cv), RAS_DOUBLE_BUFFERED))
                Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, 0);
            /* figure out the "relative" amount to translate when copying */
            dx = x - x1;
            dy = y - y1;
            Set_Context(scratch, CTX_CLIP_AREA, &newVis);
            Set_Context(scratch, CTX_RASTER, canvas_get_retainedpart(cv));
            Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
            Set_Context(scratch, CTX_FILL_ORG, Point_I2D(&pt, dx, dy));
	    if (planes) {
		Display_Shape(&curshape, scratch, 0);
	    }
	    else {
                Display_Raster(canvas_get_retainedpart(gccv), scratch, &oldVis);
	    }
        }
        Set_Context(scratch, CTX_RASTER, tempRaster);
        Set_Context(scratch, CTX_CLIP_AREA, 0);
	if (planes)
	    Set_Raster(canvas_get_retainedpart(gccv),
		RAS_PLANE_ENABLE, oldPlanes);
    } else if (cv->type == orphan_canvas_type
	&& rgccv->mapped
	&& (rgccv->retained == 0 || gc->drawthrough)) {
        /* Blt from screen to memory raster adjusting for orphan canvas
	 * peculiarities
         * Also exercise this option if source is mapped and retained, and
         * drawthrough is set.
	 */
        RASTER raster;
	POINT pt;
        int bltedToScreen = 0;

        cv_overlaysdown();
        
        /* Spread copied damage, if any */
        if (cv_any_damage(gccv)) {
            static Static_Obj(extraDamage, static struct class_SHAPE);
	    static int init;

	    if (init == 0) {
		Static_Shape(&extraDamage, SHAPE_GENERIC, 0);
		init = 1;
	    }
            (void)cv_get_all_damage(rgccv, &extraDamage);
            if (!Get_Shape(&extraDamage, SHAPE_EMPTY)) {
                Translate_Shape(&extraDamage, x - x1, y - y1);
                if (clipshape)
                    Intersect_Shape(&extraDamage, clipshape, &extraDamage);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&extraDamage, &cv->outerclip, &extraDamage);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &extraDamage);
                isDamage++;
            }
        }

        /* Get the source region (of the screen raster) */
#ifdef OWGX_OPTO_DAMAGE
	if (cv_has_mpg(rgccv) && minimize_exposure) {
	    cv_figure_clip_part(rgccv,
            ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &oldVis);
	} else {
	    (void)cv_figure_visible_part(rgccv,
            ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &oldVis);
	}
#else
        (void)cv_figure_visible_part(rgccv,
            ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &oldVis);
#endif /* OWGX_OPTO_DAMAGE */
        Intersect_Shape(&oldVis, &curshape, &oldVis);
        raster = canvas_get_screenpart((RCANVAS)rgccv);

        /* Start setting the context and source raster attributes */
        if (planes) {
            Set_Context(scratch,CTX_FILL_RASTER, raster);
            Set_Context(scratch, CTX_FILL_STYLE, CTX_FILL_OPAQUE_STIPPLED);
            oldPlanes = Get_Raster(raster, RAS_PLANE_ENABLE);
            Set_Raster(raster, RAS_PLANE_ENABLE, planes);
        } else {
            Set_Context(scratch, CTX_FILL_RASTER, 0);
            Set_Context(scratch, CTX_FILL_STYLE, CTX_FILL_SOLID);
        }
        Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
        Set_Context(scratch, CTX_COLOR, ctxcolor);
        Set_Context(scratch, CTX_ROP, ctxrop);
	Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);

        if (cv->type == xn_canvas_type && rcv->mapped) {
	    POINT pt;
            bltedToScreen = 1;
            cv_overlaysdown();
            Translate_Shape(&curshape, x - x1, y - y1);
#ifdef OWGX_OPTO_DAMAGE
	    if (cv_has_mpg(rcv) && minimize_exposure) {
	        cv_figure_clip_part(rcv,
                    ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &newVis);
	    } else {
                (void)cv_figure_visible_part(rcv,
                    ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &newVis);
	    }
#else
            (void)cv_figure_visible_part(rcv,
                ((gc->drawthrough)?0:1),
                ((gc_get_paintouter(gc))?0:1), &newVis);
#endif /* OWGX_OPTO_DAMAGE */
            if (clipshape)
                Intersect_Shape(&newVis, clipshape, &newVis);
            Intersect_Shape(&newVis, &curshape, &newVis);
            /* Damage the newly exposed parts of the area:
             *    VP(new) - Shift of VP(old)
	     */
            dx = x - x1;
            dy = y - y1;
            Copy_Shape(&oldVis, &temp, dx, dy);
            Differ_Shape(&newVis, &temp, &temp);
            if (!Get_Shape(&temp, SHAPE_EMPTY)) {
                isDamage++;
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&temp, &cv->outerclip, &temp);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &temp);
            }
	    newVis.SHAPE_SIZE = 0;
            Set_Context(scratch, CTX_CLIP_AREA, &cv->outerclip);
            Set_Context(scratch, CTX_RASTER, raster);
            Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
            Set_Context(scratch, CTX_FILL_ORG, Point_I2D(&pt, dx, dy));
	    if (planes) {
		Display_Shape(&curshape, scratch, 0);
	    }
	    else {
                Display_Raster(raster, scratch, &oldVis);
	    }
	}
        if (cv->retainedpart) {
            if (!bltedToScreen)
                Translate_Shape(&curshape,x - x1, y - y1);
            if (cv->type == xn_canvas_type) {
		if (rcv->transparent) {
		    SHAPE temp = Copy_Shape(inoutclip(rcv), NULL,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		    (void)cv_opaqueclipped(rcv, temp, &newVis);
		    Intersect_Shape(&newVis, &curshape, &newVis);
		    Destroy_Shape(temp);
		} else {
		    Copy_Shape(inoutclip(rcv), &newVis,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		    Intersect_Shape(&newVis, &curshape, &newVis);
		}
            } else /* no need to translate */
                Intersect_Shape(&curshape, &cv->outerclip, &newVis);
            if (clipshape)
                Intersect_Shape(&newVis, clipshape, &newVis);
	    if (!Get_Raster(canvas_get_retainedpart(cv), RAS_DOUBLE_BUFFERED))
                Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, 0);
	    /* Damage the newly exposed parts of the area:
	     *    VP(new) - Shift of VP(old)
	     */
            dx = x - x1;
            dy = y - y1;
            Copy_Shape(&oldVis, &temp, dx, dy);
            Differ_Shape(&newVis, &temp, &temp);
            if (!Get_Shape(&temp, SHAPE_EMPTY)) {
                isDamage++;
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&temp, &cv->outerclip, &temp);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &temp);
            }
            dx = x - x1;
            dy = y - y1;
	    newVis.SHAPE_SIZE = 0;
            Set_Context(scratch, CTX_CLIP_AREA, &cv->outerclip);
            Set_Context(scratch, CTX_RASTER, canvas_get_retainedpart(cv));
            Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
            Set_Context(scratch, CTX_FILL_ORG, Point_I2D(&pt, dx, dy));
	    if (planes) {
		Display_Shape(&curshape, scratch, 0);
	    }
	    else {
                Display_Raster(raster, scratch, &oldVis);
	    }
        }

        Set_Context(scratch, CTX_RASTER, tempRaster);
        Set_Context(scratch, CTX_CLIP_AREA, 0);
        if (planes)
	    Set_Raster(raster, RAS_PLANE_ENABLE, oldPlanes);
    } else if (gccv->type == xn_canvas_type
	&& rgccv->mapped
	&& (rgccv->retained == 0 || gc->drawthrough)) {
        /* Blt from screen to either screen raster, memory raster, or both.
         * Also exercise this option if source is mapped and retained, and
         * drawthrough is set.
	 */
        RASTER raster;
	POINT pt;
        int bltedToScreen = 0;

        cv_overlaysdown();
        
        /* Spread copied damage, if any */
        if (cv_any_damage(gccv)) {
            static Static_Obj(extraDamage, static struct class_SHAPE);
	    static int init;

	    if (init == 0) {
		Static_Shape(&extraDamage, SHAPE_GENERIC, 0);
		init = 1;
	    }
            (void)cv_get_all_damage(rgccv, &extraDamage);
            if (!Get_Shape(&extraDamage, SHAPE_EMPTY)) {
                Translate_Shape(&extraDamage, x - x1, y - y1);
                if (clipshape)
                    Intersect_Shape(&extraDamage, clipshape, &extraDamage);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&extraDamage, &cv->outerclip, &extraDamage);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&extraDamage,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &extraDamage);
                isDamage++;
            }
        }

        /* Get the source region (of the screen raster) */
#ifdef OWGX_OPTO_DAMAGE
	if (cv_has_mpg(rgccv) && minimize_exposure) {
	    cv_figure_clip_part(rgccv,
            ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &oldVis);
	} else {
	    (void)cv_figure_visible_part(rgccv,
            ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &oldVis);
	}
#else
        (void)cv_figure_visible_part(rgccv,
            ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &oldVis);
#endif /* OWGX_OPTO_DAMAGE */
        Intersect_Shape(&oldVis, &curshape, &oldVis);
        raster = canvas_get_screenpart((RCANVAS)rgccv);

        /* Start setting the context and source raster attributes */
        if (planes) {
            Set_Context(scratch,CTX_FILL_RASTER, raster);
            Set_Context(scratch, CTX_FILL_STYLE, CTX_FILL_OPAQUE_STIPPLED);
            oldPlanes = Get_Raster(raster, RAS_PLANE_ENABLE);
            Set_Raster(raster, RAS_PLANE_ENABLE, planes);
        } else {
            Set_Context(scratch, CTX_FILL_RASTER, 0);
            Set_Context(scratch, CTX_FILL_STYLE, CTX_FILL_SOLID);
        }
        Set_Context(scratch, CTX_BACK_COLOR, ctxbackcolor);
        Set_Context(scratch, CTX_COLOR, ctxcolor);
        Set_Context(scratch, CTX_ROP, ctxrop);
	Set_Context(scratch, CTX_PLANE_ENABLE, ctxplanemask);

        if (cv->type == xn_canvas_type && rcv->mapped) {
	    POINT pt;
            bltedToScreen = 1;
            cv_overlaysdown();
            Translate_Shape(&curshape, x - x1, y - y1);
#ifdef OWGX_OPTO_DAMAGE
	    if (cv_has_mpg(rcv) && minimize_exposure) {
	        cv_figure_clip_part(rcv,
                    ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &newVis);
	    } else {
                (void)cv_figure_visible_part(rcv,
                    ((gc->drawthrough)?0:1), ((gc_get_paintouter(gc))?0:1), &newVis);
	    }
#else
            (void)cv_figure_visible_part(rcv,
                ((gc->drawthrough)?0:1),
                ((gc_get_paintouter(gc))?0:1), &newVis);
#endif /* OWGX_OPTO_DAMAGE */
            if (clipshape)
                Intersect_Shape(&newVis, clipshape, &newVis);
            Intersect_Shape(&newVis, &curshape, &newVis);
            /* Damage the newly exposed parts of the area:
             *    VP(new) - Shift of VP(old)
	     */
            dx = x - x1;
            dy = y - y1;
            Copy_Shape(&oldVis, &temp, dx, dy);
            Differ_Shape(&newVis, &temp, &temp);
            if (!Get_Shape(&temp, SHAPE_EMPTY)) {
                isDamage++;
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&temp, &cv->outerclip, &temp);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &temp);
            }
            Set_Context(scratch, CTX_CLIP_AREA, &newVis);
            Set_Context(scratch, CTX_RASTER, raster);
            Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
            Set_Context(scratch, CTX_FILL_ORG, Point_I2D(&pt, dx, dy));
	    if (planes) {
		Display_Shape(&curshape, scratch, 0);
	    }
	    else {
                Display_Raster(raster, scratch, &oldVis);
	    }
	}
        if (cv->retainedpart) {
            if (!bltedToScreen)
                Translate_Shape(&curshape,x - x1, y - y1);
            if (cv->type == xn_canvas_type) {
		if (rcv->transparent) {
		    SHAPE temp = Copy_Shape(inoutclip(rcv), NULL,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		    (void)cv_opaqueclipped(rcv, temp, &newVis);
		    Intersect_Shape(&newVis, &curshape, &newVis);
		    Destroy_Shape(temp);
		} else {
		    Copy_Shape(inoutclip(rcv), &newVis,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
		    Intersect_Shape(&newVis, &curshape, &newVis);
		}
            } else /* no need to translate */
                Intersect_Shape(&curshape, &cv->outerclip, &newVis);
            if (clipshape)
                Intersect_Shape(&newVis, clipshape, &newVis);
	    if (!Get_Raster(canvas_get_retainedpart(cv), RAS_DOUBLE_BUFFERED))
                Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, 0);
	    /* Damage the newly exposed parts of the area:
	     *    VP(new) - Shift of VP(old)
	     */
            dx = x - x1;
            dy = y - y1;
            Copy_Shape(&oldVis, &temp, dx, dy);
            Differ_Shape(&newVis, &temp, &temp);
            if (!Get_Shape(&temp, SHAPE_EMPTY)) {
                isDamage++;
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			canvas_get_x(rcv), canvas_get_y(rcv));
		Intersect_Shape(&temp, &cv->outerclip, &temp);
		if (cv->type == xn_canvas_type)
		    Translate_Shape(&temp,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
                cv_extend_graphics_damage(rcv, &temp);
            }
            dx = x - x1;
            dy = y - y1;
            Set_Context(scratch, CTX_CLIP_AREA, &newVis);
            Set_Context(scratch, CTX_RASTER, canvas_get_retainedpart(cv));
            Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
            Set_Context(scratch, CTX_FILL_ORG, Point_I2D(&pt, dx, dy));
	    if (planes) {
		Display_Shape(&curshape, scratch, 0);
	    }
	    else {
                Display_Raster(raster, scratch, &oldVis);
	    }
        }

        Set_Context(scratch, CTX_RASTER, tempRaster);
        Set_Context(scratch, CTX_CLIP_AREA, 0);
        if (planes)
	    Set_Raster(raster, RAS_PLANE_ENABLE, oldPlanes);
    }
    /* don't need to clear the shape - X is the only one here, and
     * it will clear the shape itself anyways
     */
    return isDamage;
}
#endif
