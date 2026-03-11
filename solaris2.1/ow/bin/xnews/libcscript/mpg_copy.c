#ident "@(#)mpg_copy.c	24.16 92/06/22 LIBCSCRIPT SMI"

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
 * routines to move windows with multiple planegroup support
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cs_canvas.h>
#include <graphics/sh_class.h>
#include <cscript/cs_context.h>
#include <cscript/cscript.h>
#include <palloc/qalloc.h>
#include <graphics/shapes.h>
#include <graphics/sh_mpg.h>
#include <graphics/sh_CTX.h>
#include <graphics/di/mpg.h>
#include "cv_common.h"

mpg_copy_tree(cv, oldvis, newvis, dx, dy)
    register RCANVAS cv;
    SHAPE oldvis, newvis;
    int 	dx, dy;
{
    RASTER raster;
    CONTEXT context;
    POINT_2D	pt;
    static SHAPE temp;
    int planes=0;	/* What planegroups to move */
    static SHAPE shapesplanes[MPG_MAX_PLANEGROUPS];
    struct mpg_info *mpg_info;
    int original_pg;
    int i;

    /* What we want to do here is copy every window in the subtree
     * outer clip shape that intersects with the area to be copied
     */
 
    context = cv->screeninfo->scratchgc;
    raster = Get_Context(context, CTX_RASTER);
    Set_Context(context, CTX_CLIP_AREA, newvis);
    Set_Context(context, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
    mpg_info = (struct mpg_info *)Get_Raster(raster, RAS_MPG_INFO);
    if (!mpg_info) {
	Display_Raster(raster, context, oldvis);
	return(0);
    }
    planes = mpg_compute_total_planes(cv, shapesplanes, 0);
    original_pg = Get_Raster(raster, RAS_PLNGRP);
    for(i=0; i < MPG_MAX_PLANEGROUPS && planes; i++) {
            if ((1<<i) & planes) { /* Found planegroup */
		planes &= ~(1<<i); /* AND it out */
		if (shapesplanes[i]) {
		    Translate_Shape(shapesplanes[i], -dx, -dy);
		    /* Is this(the intersect) necessary ? */
		    Intersect_Shape(oldvis, shapesplanes[i], shapesplanes[i]);
		    Set_Raster(raster, RAS_PLNGRP, i);
		    Display_Raster(raster, context, shapesplanes[i]);
		    Destroy_Shape(shapesplanes[i]);
		    shapesplanes[i] = NULL;
		}
	    }

    }
    Set_Raster(raster, RAS_PLNGRP, original_pg);
}


/*
 * computes a shape for each planegroup in the tree, returns total planes
 */

int
mpg_compute_total_planes(cv, shapesplanes, use_outer)
    register RCANVAS cv;
    SHAPE shapesplanes[MPG_MAX_PLANEGROUPS];
    int use_outer; /* Go by outer shape only */
{
    int all_planes=0, planes, i;
    struct mpg_info *mpg_info;
    RCANVAS child;
    SHAPE vis_shape;
#ifdef OWGX_OPTO_DAMAGE
    SHAPE clip_shape;
#endif
    extern SHAPE cv_figure_visible_part();

    if (!cv->mapped) {
	return;
    }
    
    if (!(mpg_info = (struct mpg_info *)Get_Raster(canvas_get_screenpart(cv),
	RAS_MPG_INFO))) {
	  if (shapesplanes)
		  shapesplanes[0] = cv_figure_visible_part(cv, 0, 0, 0);
	    return(1);
    }
    /* collect shapes for each plane group of children */
    for (child = rcanvas_of(cv->topchild); child; 
			child = rcanvas_of(child->prev)) {
		if (child->mapped || child->maprequested) {
			int old_m;
			old_m = child->mapped;
			child->mapped= 1; /* so recursion will work */
			all_planes |= mpg_compute_total_planes(child, shapesplanes, use_outer);
			child->mapped = old_m;
		}
    }
    if (cv->transparent) {
	return(all_planes);
    }
	
	if (shapesplanes) {
    
    planes = mpg_info->mpg_all_planes;
    vis_shape = cv_figure_visible_part(cv, 1, 0, 0);
    Translate_Shape(vis_shape, canvas_get_screenposx(cv),
				canvas_get_screenposy(cv));

#ifdef OWGX_OPTO_DAMAGE
    clip_shape = Create_Shape(SHAPE_GENERIC, 0);
    if (use_outer) {
	Copy_Shape(&cv->outerclip, clip_shape,
		   -canvas_get_x(cv), -canvas_get_y(cv));
	cv_trim_clip(cv, clip_shape);
    } else {
	cv_figure_clip_part(cv, 1, 0, clip_shape);
    }
    Translate_Shape(clip_shape, canvas_get_screenposx(cv),
				canvas_get_screenposy(cv));
#endif /* OWGX_OPTO_DAMAGE */

    for(i=0; i < MPG_MAX_PLANEGROUPS && planes; i++) {
            if ((1<<i) & planes) { /* Found planegroup */
                planes &= ~(1<<i); /* AND it out */
		if (!shapesplanes[i]) {
		    shapesplanes[i] = Create_Shape(SHAPE_GENERIC, 0);
		}

#ifdef  OWGX_OPTO_DAMAGE	
		if ((use_outer && ((1<<i) & mpg_info->mpg_all_planes)) ||
		    ((1<<i) & mpg_info->mpg_clipping_planes)) {
		    Union_Shape(clip_shape, shapesplanes[i], shapesplanes[i]);
		} else {
		    Union_Shape(vis_shape, shapesplanes[i], shapesplanes[i]);
		}
#else  /* OWGX_OPTO_DAMAGE */
		Union_Shape(vis_shape, shapesplanes[i], shapesplanes[i]);
#endif /* OWGX_OPTO_DAMAGE */

	    }
    }
    Destroy_Shape(vis_shape);
#ifdef OWGX_OPTO_DAMAGE
    Destroy_Shape(clip_shape);
#endif
	}
    return(all_planes | mpg_info->mpg_all_planes);
}

/* Copy all shapes use multiple destination shapes */
/* Note that oldshapes and newshapes are not destroyed as they
/* are used later */
mpg_copy_all_planegroups(cv, oldshapes, newshapes, planes, dx, dy)
    RCANVAS cv;
    SHAPE oldshapes[], newshapes[];
    int planes, dx, dy;
{
    CONTEXT context;
    RASTER raster;
    POINT_2D	pt;
    int i, opg;

    context = cv->screeninfo->scratchgc;
    raster = Get_Context(context, CTX_RASTER);
    opg = Get_Raster(raster, RAS_PLNGRP);
    Set_Context(context, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
    for(i=0; i < MPG_MAX_PLANEGROUPS && planes; i++, planes >>= 1) {
	if ( (planes & 1)&&(oldshapes[i] != NULL)&&(newshapes[i] != NULL)) {
	    Set_Context(context, CTX_CLIP_AREA, newshapes[i]);
	    Set_Raster(raster, RAS_PLNGRP, i);
	    Display_Raster(raster, context, oldshapes[i]);
	}
    }
    Set_Raster(raster, RAS_PLNGRP, opg);
}


/* Copy all of the shapes, but use only one shape on destination */
mpg_copy_visible_planegroups(cv, shapes, newvis, planes, dx, dy)
    RCANVAS cv;
    SHAPE shapes[], newvis;
    int planes, dx, dy;
{
    CONTEXT context;
    RASTER raster;
    POINT_2D	pt;
    int i, opg;

    context = cv->screeninfo->scratchgc;
    raster = Get_Context(context, CTX_RASTER);
    opg = Get_Raster(raster, RAS_PLNGRP);
    Set_Context(context, CTX_CLIP_AREA, newvis);
    Set_Context(context, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
    for(i=0; i < MPG_MAX_PLANEGROUPS && planes; i++, planes >>= 1) {
	if ( (planes & 1) && (shapes[i]) != NULL) {
	    Set_Raster(raster, RAS_PLNGRP, i);
	    Display_Raster(raster, context, shapes[i]);
	    Destroy_Shape(shapes[i]);
	    shapes[i] = NULL;
	}
    }
    Set_Raster(raster, RAS_PLNGRP, opg);
}
	
#ifdef DEBUG    
/* Flash a shape, used only for debugging */
blink_shape(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    COLOR color;
    CONTEXT ctx;
    CTX_rop oldrop;

    ctx = cv->screeninfo->scratchgc;
    oldrop = Get_Context(ctx, CTX_ROP);
    Set_Context(ctx, CTX_ROP, CTX_ROP_XOR);
    Set_Context(ctx, CTX_COLOR, Color_Index(&color, 0xFF));
    Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);

    Display_Shape(shape, ctx, SHAPE_NOCLIP);
    sleep(1);
    Display_Shape(shape, ctx, SHAPE_NOCLIP);
    Set_Context(ctx, CTX_ROP, oldrop);
}
#endif /* DEBUG */
