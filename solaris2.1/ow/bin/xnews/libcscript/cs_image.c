#ident "@(#)cs_image.c	24.26 92/07/06 LIBCSCRIPT SMI"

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

#include <X11/X.h>
#include <X11/Xproto.h>
#include <graphics/sh_clrlst.h>
#include <cscript/cscript.h>
#include <cscript/cs_cmapst.h>
#include <cscript/cs_context.h>
#include <cscript/cs_transform.h>
#include <NeWS/psio.h>
#include "cv_common.h"
#include "rasterfile.h"


extern SHAPE cv_currentpathwithrule();
static TRANSFORM scratchImageTransform = 0;


int
depthsOK(src, dest)
    register RASTER src,
                dest;
{
    int         src_depth;
    int         dest_depth;

    if (src == 0 || dest == 0)
	return 0;
    src_depth = Get_Raster(src, RAS_DEPTH);
    dest_depth = Get_Raster(dest, RAS_DEPTH);

    return src_depth == 1 || (src_depth == dest_depth);
}

/*
 * cs_imagecanvas -
 * Takes as args a REF that references a gc, a REF that references
 * an RCANVAS, and an int.
 */
int
cs_imagecanvas(gcref, cvref, imagekind)
    REF         gcref;
    REF         cvref;
    int         imagekind;
{
    extern SHAPE cv_figure_visible_part();
    extern int  cv_equaltrans();
    register GRAPHICS_CONTEXT gc;
    register OCANVAS cv,
                gccv;
    REF         gccvref;
    POINT_2D    p;
    CONTEXT     ctx,
                newctx;
    RASTER      src_raster,
                screenRaster,
                retainedRaster,
		src_memraster;
    TRANSFORM   srctrans,
                dsttrans;
    SHAPE	screensrcshape;
    COLORLIST  *srcColorlist,
               *dstColorlist,
                srconebitlist;
    int         xTrans,
                yTrans;
    COLORMAP	src_cmap,
		dst_cmap;
    int         colormaps_equal;
    Color_cube	*cc;
    Pixel       *red_inv = NULL;
    Pixel       *green_inv = NULL;
    Pixel       *blue_inv = NULL;
    Pixel       *gray_inv = NULL;
    Pixel	local_gray_inv[256];
    char	local_gray_used[256];
#ifdef NEWSPLATE 
    short       recordmode = 0;
#endif /* NEWSPLATE */

    src_memraster = 0;
    srctrans = scratchImageTransform;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    ctx = gc_get_context(gc);
    gccvref = gc_get_canvas(gc);
    gccv = ocanvas_of(gccvref);
    cv = ocanvas_of(cvref);

    if (canvas_get_width(cv) == 0 || canvas_get_height(cv) == 0)
	return(1);

    if (cv->type == xn_canvas_type && ((RCANVAS) cv)->retained &&
	    canvas_get_retainedpart(cv) == 0)
	cv_create_memoryraster(cv);
    if (gccv->type == xn_canvas_type && ((RCANVAS) gccv)->retained &&
	    canvas_get_retainedpart(gccv) == 0)
	cv_create_memoryraster(gccv);

    if (is_ref_zero(cvref) || canvas_get_retainedpart(cv) == 0 &&
	    (cvref.type == orphan_canvas_type || ((RCANVAS) cv)->mapped == 0))
	return(1);
    cv_overlaysdown();
    if (cvref.type == xn_canvas_type && ((RCANVAS) cv)->mapped &&
	    ((RCANVAS) cv)->retained && !((RCANVAS) cv)->complete &&
	    !((RCANVAS) cv)->transparent) {	/* fill retained */
	/*
	 * REMIND, this code should be the same as that used in
	 * cs_writeimage() - {see below} which one is better?
	 */
	CONTEXT     scratch;
	RASTER      raster;
	SHAPE       vis;
	SHAPE       tempclip;
	int opg;

	scratch = cv->screeninfo->scratchgc;
	raster = Get_Context(scratch, CTX_RASTER);
	/* For MPG devices, set planegroup to match cv's */
	opg = Get_Raster(raster, RAS_PLNGRP);
	Set_Raster(raster, RAS_PLNGRP,
		   Get_Raster(canvas_get_screenpart((RCANVAS)cv),RAS_PLNGRP));
	vis = cv_figure_visible_part((RCANVAS) cv, 1, 0, (SHAPE) 0);
	Translate_Shape(vis,
		((RCANVAS) cv)->screenpos.x, ((RCANVAS) cv)->screenpos.y);
	if (tempclip = Get_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA))
	    Use_Obj(tempclip);
	Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, 0);
	Set_Context(scratch, CTX_RASTER, canvas_get_retainedpart(cv));
	Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&p,
		-((RCANVAS) cv)->screenpos.x, -((RCANVAS) cv)->screenpos.y));
	Display_Raster(raster, scratch, vis);
	Set_Context(scratch, CTX_RASTER, raster);
	Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, tempclip);
	Set_Raster(raster, RAS_PLNGRP, opg);
	if (tempclip)
	    Destroy_Obj(tempclip);
	Destroy_Shape(vis);
    }
    screensrcshape = 0;
    if ((!cv->retainedpart) ||
	    (cvref.type == xn_canvas_type && cv->retainedpart &&
	     ((RCANVAS) cv)->transparent && ((RCANVAS) cv)->mapped)) {
	SHAPE dif;
	src_raster = ((RCANVAS) cv)->screenpart;
	screensrcshape = cv_figure_visible_part((RCANVAS) cv, 0, 0, (SHAPE) 0);
	dif = Differ_Shape(&cv->outerclip, screensrcshape, NULL);
	if (Get_Shape(dif, SHAPE_EMPTY))
	    Destroy_Shape(dif); /* Leave the src_raster alone */
	else {  /* create a memory raster and put the bits into it */
	    POINT pt;
	    COORD_2D coord;
	    CONTEXT ctx;
	    CONTEXT scratch;
	    RASTER raster;
	    int opg;

	    Destroy_Shape(dif);
	    src_memraster = Create_Raster(RAS_MEMORY, (unsigned char *)0);
	    Set_Raster(src_memraster, RAS_DEPTH, canvas_get_depth(cv));
	    Set_Raster(src_memraster, RAS_CACHE_SCR_RAS, src_raster);
	    Set_Raster(src_memraster, RAS_DIM, Coord_2D(&coord,
			canvas_get_width(cv), canvas_get_height(cv)));
	    ctx = Create_Context(CTX_GENERIC, src_memraster);
	    Clear_Context(ctx);
	    Destroy_Context(ctx);
	    scratch = cv->screeninfo->scratchgc;
	    raster = Get_Context(scratch, CTX_RASTER);
	    /* For MPG devices, the scratch raster may be in another
	      planegroup */
	    opg = Get_Raster(raster, RAS_PLNGRP);
	    Set_Raster(raster, RAS_PLNGRP,
			    Get_Raster(src_raster, RAS_PLNGRP));
	    Translate_Shape(screensrcshape,
		((RCANVAS) cv)->screenpos.x, ((RCANVAS) cv)->screenpos.y);
	    Set_Context(scratch, CTX_RASTER, src_memraster);
	    Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,
		-((RCANVAS) cv)->screenpos.x, -((RCANVAS) cv)->screenpos.y));
	    Display_Raster(raster, scratch, screensrcshape);
	    Translate_Shape(screensrcshape,
		-((RCANVAS) cv)->screenpos.x, -((RCANVAS) cv)->screenpos.y);
	    Set_Raster(raster, RAS_PLNGRP, opg);	
	    Set_Context(scratch, CTX_RASTER, raster);
	    src_raster = src_memraster;
	}
    } else
	src_raster = canvas_get_retainedpart(cv);

    if (gccvref.type != orphan_canvas_type)
	cv_validate_clip((RCANVAS) gccv, gc->drawthrough, gc->paintouter, 0);

    cv_setcurfgpixel(gc, gc_get_fgpixel(gc));
    cv_setcurbgpixel(gc, gc_get_bgpixel(gc));

    if (gccvref.type == xn_canvas_type) {
	screenRaster = ((RCANVAS) gccv)->screenpart;
#ifdef NEWSPLATE 
	recordmode = (screenRaster && 
		      Get_Raster(screenRaster,RAS_TYPE)==RAS_RECORD);
#endif /* NEWSPLATE */
    } else
	screenRaster = 0;
    retainedRaster = canvas_get_retainedpart(gccv);

    Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&p, 0, 0));

    (void) Write_3x2_Transform(srctrans, canvas_get_transform(cv));
    dsttrans = Get_Context(ctx, CTX_VIEW_TRANSFORM);

    /* image{mask}canvas to/from canvas with null colormap is a no-op */
    src_cmap = canvas_get_colormap(cv);
    dst_cmap = canvas_get_colormap(gccv);
    if (!src_cmap || !dst_cmap)
        return(1);

    if (CMAP_IS_ZOMBIE(src_cmap) ||
	CMAP_IS_ZOMBIE(dst_cmap))
	    return(0);

    colormaps_equal = (*src_cmap->pScreen->EqualsColormap)(src_cmap, dst_cmap);

    if (cv_equaltrans(srctrans, dsttrans, &xTrans, &yTrans) &&
	    (depthsOK(src_raster, screenRaster) ||
	     depthsOK(src_raster, retainedRaster)) &&
	    (colormaps_equal || (cv->depth == 1 && gccv->depth == 8)) &&
	    imagekind == 0 && is_ref_zero(gc->transfers)) {
	if (screenRaster && depthsOK(src_raster, screenRaster)) {
	    Set_Context(ctx, CTX_RASTER, screenRaster);
	    Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&p, xTrans, yTrans));
	    Display_Raster(src_raster, ctx, (SHAPE) screensrcshape);
	}
	if (retainedRaster && depthsOK(src_raster, retainedRaster)) {
	    Set_Context(ctx, CTX_RASTER, retainedRaster);
	    Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&p, xTrans, yTrans));
	    Display_Raster(src_raster, ctx, (SHAPE) screensrcshape);
	}
    } else {

	dstColorlist = cs_cmap_get_colorlist(dst_cmap);
	assert(dstColorlist);

	if (imagekind == 1 || imagekind == -1) {
	    if (Get_Raster(src_raster, RAS_DEPTH) == 1) {
	        if (gccv->depth == 32) {	
		    Pixel pixels[2];
		    xrgb  rgb[2];

		    /*
		    ** need to go indirect through the cmap to handle DirectColor 
		    ** as well as TrueColor 
		    */
		    pixels[0] = gc->bgpixel;
		    pixels[1] = gc->fgpixel;
		    QueryColors(dst_cmap, 2, pixels, rgb);

		    srconebitlist.length = 2;
		    srcColorlist = &srconebitlist;

		    srconebitlist.color[0].red   = color_16to8(rgb[0].red);
		    srconebitlist.color[0].green = color_16to8(rgb[0].green);
		    srconebitlist.color[0].blue  = color_16to8(rgb[0].blue);

		    srconebitlist.color[1].red   = color_16to8(rgb[1].red);
		    srconebitlist.color[1].green = color_16to8(rgb[1].green);
		    srconebitlist.color[1].blue  = color_16to8(rgb[1].blue);

		} else if (gccv->depth == 8) {	
		    srconebitlist.length = 2;
		    srconebitlist.color[0] =
			dstColorlist->color[gc->bgpixel];
		    srconebitlist.color[1] =
			dstColorlist->color[gc->fgpixel];
		    srcColorlist = &srconebitlist;
		} else {	/* both are 1 */
		    /* just look at foreground pixel; assign all "non-white" */
		    /* values to black; gray values are rendered with the */
		    /* fill pattern */
		    srconebitlist.length = 2;
		    if (is_white_tornado_pixel(gc->fgpixel)) {
			srconebitlist.color[0].red = 255;
			srconebitlist.color[0].green = 255;
			srconebitlist.color[0].blue = 255;
			srconebitlist.color[1].red = 0;
			srconebitlist.color[1].green = 0;
			srconebitlist.color[1].blue = 0;
		    } else {
			srconebitlist.color[0].red = 0;
			srconebitlist.color[0].green = 0;
			srconebitlist.color[0].blue = 0;
			srconebitlist.color[1].red = 255;
			srconebitlist.color[1].green = 255;
			srconebitlist.color[1].blue = 255;
		    }
		    srcColorlist = &srconebitlist;
		}
	    } else if (src_cmap) {
	    		if (colormaps_equal) {
				/*
				 * this assignment is to fix bug 1076451, in
				 * which imagescale translates colors from one
				 * colormap to the color cube even if the
				 * contents of the two color maps are
				 * identical, because it only compares the
				 * pointers, not the contents
				 */
	    			srcColorlist = dstColorlist;
			}
	    		else
	    			srcColorlist = cs_cmap_get_colorlist(src_cmap);
	    } else		/* can't construct src colormap; use
				 * destination colormap */
		srcColorlist = dstColorlist;

	} else {
	    if (colormaps_equal) {
		/*
		 * this assignment is to fix bug 1076451, in which imagescale
		 * translates colors from one colormap to the color cube even
		 * if the contents of the two color maps are identical,
		 * because it only compares the pointers, not the contents
		 */
	    	srcColorlist = dstColorlist;
		}
	    else
	    	srcColorlist = cs_cmap_get_colorlist(src_cmap);
	}
#ifdef NEWSPLATE
	if (recordmode) {
	    cv_setcurfgpixel(gc, gray_pattern_index(gc_get_fgpixel(gc)));
	    cv_setcurbgpixel(gc, gray_pattern_index(gc_get_bgpixel(gc)));
	}
	if (Get_Raster(src_raster, RAS_DEPTH) == 1 &&
		gccv->depth == 1 && (imagekind == 1 || imagekind == -1) &&
		gc->fgpixel != 255 && gc->fgpixel != 254 && !recordmode) {
#else /* NEWSPLATE */
	if (Get_Raster(src_raster, RAS_DEPTH) == 1 &&
		gccv->depth == 1 && (imagekind == 1 || imagekind == -1) &&
		gc->fgpixel != 255 && gc->fgpixel != 254) {
#endif /* NEWSPLATE */
		Set_Context(ctx, CTX_HALFTONE_PATTERN,
		    gray_pattern_index(gc_get_fgpixel(gc)) );
	    }

        
        if (cc = cs_cmap_colcube(dst_cmap)) {
            red_inv   = cc->red_inv;
            green_inv = cc->green_inv;
            blue_inv  = cc->blue_inv;
            gray_inv  = cc->gray_inv;
	}
	if (gray_visual(dst_cmap->pVisual) && gray_inv == 0) {
	    /* We're imaging into a dynamic gray visual.
	       Compute an inverse grey map.  It's a little complicated:
	       this O(n) algorithm is somewhat messier than the more
	       obvious O(n**2) one */
	    register i;
	    memset(local_gray_used, 0, sizeof local_gray_used);
	    memset(local_gray_inv, 0, sizeof local_gray_inv);
	    for (i = dstColorlist->length; --i >= 0; ) {
		register pix = dstColorlist->color[i].red;
		local_gray_inv[pix] = i;
		local_gray_used[pix] = 1;
	    }
	    for (i = 1; i<256; i++)
		if (!local_gray_used[i])
		    local_gray_inv[i] = local_gray_inv[i-1];
	    for (i = 0; i<256 && !local_gray_used[i]; i++) ;
	    while (--i >= 0) local_gray_inv[i] = local_gray_inv[i+1];
	    for (i = 255; --i>=0; ) {
		register diff0 = dstColorlist->color[local_gray_inv[i]].red - i;
		register diff1 = dstColorlist->color[local_gray_inv[i+1]].red - i;
		if (diff0 < 0) diff0 = -diff0;
		if (diff1 < 0) diff1 = -diff1;
		if (diff1 < diff0)
		    local_gray_inv[i] = local_gray_inv[i+1];
	    }
	    gray_inv = local_gray_inv;
	}
	if (screenRaster) {
	    Image_Raster(screenRaster, src_raster, ctx,
			       Get_Raster(screenRaster, RAS_DEPTH),
			       dsttrans,
			       srctrans,
			       srcColorlist,
			       dstColorlist, imagekind,
			       (TRANSFERS) entity_addr(gc->transfers),
			       0,
			       red_inv, green_inv, blue_inv, gray_inv
	    );

	    /* screensrcshape */
	}
	if (retainedRaster) {
	    Image_Raster(retainedRaster, src_raster, ctx,
			       Get_Raster(retainedRaster, RAS_DEPTH),
			       dsttrans,
			       srctrans,
			       srcColorlist,
			       dstColorlist, imagekind,
			       (TRANSFERS) entity_addr(gc->transfers),
			       0,
			       red_inv, green_inv, blue_inv, gray_inv
         );
	    /* screensrcshape */
	}
    }
    if (src_memraster)
	Destroy_Raster(src_memraster);
    if (screensrcshape)
	Destroy_Shape(screensrcshape);

    return(1);
}

/* ARGSUSED */

int
cs_writeimage(gcref, f, mask, canvasonly)
    REF         gcref;
    PSFILE     *f;
    int         mask;
    int         canvasonly;
{
    extern SHAPE cv_figure_visible_part();
    extern void cv_save_to_retained();
    CTX_area_style fillrule;
    register GRAPHICS_CONTEXT gc;
    register OCANVAS cv;
    RASTER      ras = 0;
    COLORLIST  *map = 0;
    extern int  ras_dump();
    int sourceismemory;
    CTX_area_style oldRule;
    CONTEXT ctx;
    SHAPE clip;

    if (f == 0)
	return -1;

    if (mask == -1)
	fillrule = CTX_FILL_NONZERO;
    else
	fillrule = CTX_FILL_EVENODD;
    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    cv = ocanvas_of(gc_get_canvas(gc));
    sourceismemory = 1;
    if (((RCANVAS)cv)->retained && ((RCANVAS)cv)->retainedpart == 0)
	cv_create_memoryraster(cv);
    if (canvasonly) {
	if (cs_cursor_is_around())
	    cv_cursorout();
	if (cv->type == xn_canvas_type) {
	    if (((RCANVAS) cv)->retained) {
		if (((RCANVAS) cv)->mapped && !((RCANVAS) cv)->complete) {
		    SHAPE        shape;
		    shape = cv_figure_visible_part(cv, 1, 0, (SHAPE) 0);
		    Translate_Shape(shape,
			canvas_get_x((RCANVAS)cv),
			canvas_get_y((RCANVAS)cv));
		    cv_save_to_retained(cv, shape);
		    ((RCANVAS) cv)->complete = 1;
		    Destroy_Shape(shape);
		}
		ras = canvas_get_retainedpart(cv);
	    } else {		/* non-retained */
		if (((RCANVAS) cv)->mapped == 0)
		    return -1;
		sourceismemory = 0;
		ras = canvas_get_screenpart((RCANVAS) (cv));
	    }
	} else			/* orphan */
	    ras = canvas_get_retainedpart(cv);
    } else {
	if (cs_cursor_is_around())
	    cv_cursorin();
	if (cv->type == orphan_canvas_type)
	    return -1;
	if (((RCANVAS) cv)->mapped == 0)
	    return -1;
	ras = canvas_get_screenpart((RCANVAS) (cv));
	sourceismemory = 0;
    }

    if (cv->colormap) {
	map = cs_cmap_get_colorlist(cv->colormap);
    }

    ctx = gc_get_context(gc);
    clip = cv_currentpathwithrule(gc, fillrule);
    Translate_Shape(clip,
	canvas_get_x((RCANVAS)cv),
	canvas_get_y((RCANVAS)cv));
    Intersect_Shape(clip, &cv->outerclip, clip);
    Translate_Shape(clip,
	-canvas_get_x((RCANVAS)cv),
	-canvas_get_y((RCANVAS)cv));

    if (!Get_Shape(clip, SHAPE_EMPTY) || (!sourceismemory && !cv_isroot(cv))) {
	POINT pt;
	COORD_2D coord;
	CONTEXT scratch;
	RASTER raster, src_memraster;
	int value;
	int clipx1, clipy1, clipx2, clipy2;

	if (Get_Shape(clip, SHAPE_EMPTY)) {
	    clipx1 = 0;
	    clipy1 = 0;
	    clipx2 = canvas_get_width(cv);
	    clipy2 = canvas_get_height(cv);
	} else {
	    clipx1 = Get_Shape(clip, SHAPE_XMIN);
	    clipy1 = Get_Shape(clip, SHAPE_YMIN);
	    clipx2 = Get_Shape(clip, SHAPE_XMAX);
	    clipy2 = Get_Shape(clip, SHAPE_YMAX);
	}
	(void) Get_Error();

	src_memraster = Create_Raster(RAS_MEMORY, 0);
	Set_Raster(src_memraster, RAS_DEPTH, canvas_get_depth(cv));
	Set_Raster(src_memraster, RAS_CACHE_SCR_RAS,
	    canvas_get_screenpart((RCANVAS)cv));
	Set_Raster(src_memraster, RAS_DIM, Coord_2D(&coord,
		   clipx2 - clipx1, clipy2 - clipy1));
	if (Get_Error()) {
	    Destroy_Raster(src_memraster);
	    Destroy_Shape(clip);
	    Destroy_Context(ctx);
	    return -2;
	}
	ctx = Create_Context(CTX_GENERIC, src_memraster);
	Clear_Context(ctx);

	if (Get_Shape(clip, SHAPE_EMPTY)) {
	    int dx, dy;
	    if (cv->type == xn_canvas_type) {
		dx = -canvas_get_x((RCANVAS)cv);
		dy = -canvas_get_y((RCANVAS)cv);
	    } else {
		dx = dy = 0;
	    }
	    Copy_Shape(&cv->outerclip, clip, dx, dy);
	}
	if (sourceismemory) {
	    Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&pt, -clipx1, -clipy1));
	    Display_Raster(ras, ctx, clip);
	} else {
	    int opg;
	    scratch = cv->screeninfo->scratchgc;
	    raster = Get_Context(scratch, CTX_RASTER);
	    opg = Get_Raster(raster, RAS_PLNGRP);
	    Set_Raster(raster, RAS_PLNGRP,
		       Get_Raster(canvas_get_screenpart((RCANVAS)cv), RAS_PLNGRP));
	    Set_Context(scratch, CTX_RASTER, src_memraster);
	    if (canvasonly) {
		SHAPE vp;
		vp = cv_figure_visible_part(cv, 0, 0, 0);
		Intersect_Shape(clip, vp, clip);
		Destroy_Shape(vp);
	    } else {
		Translate_Shape(clip, canvas_get_x((RCANVAS)cv), canvas_get_y((RCANVAS)cv));
		Intersect_Shape(clip, &cv->outerclip, clip);
		Translate_Shape(clip, -canvas_get_x((RCANVAS)cv), -canvas_get_y((RCANVAS)cv));
	    }
	    Translate_Shape(clip,
		((RCANVAS) cv)->screenpos.x,
		((RCANVAS) cv)->screenpos.y);
	    if (canvasonly == 0) /* must clip against root */ {
		RCANVAS screen;
		screen = rcanvas_of(cv->screeninfo->canvases);
		Translate_Shape(clip, canvas_get_x(screen), canvas_get_y(screen));
		Intersect_Shape(clip, &screen->outerclip, clip);
		Translate_Shape(clip, -canvas_get_x(screen), -canvas_get_y(screen));
	    }
	    Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,
		-((RCANVAS) cv)->screenpos.x - clipx1,
		-((RCANVAS) cv)->screenpos.y - clipy1));
	    Display_Raster(raster, scratch, clip);
	    Set_Context(scratch, CTX_RASTER, raster);
	    Set_Raster(raster, RAS_PLNGRP, opg); /* restore planegroup */
	}
	ras = src_memraster;
	value = ras_dump(ras, f, map);
	Destroy_Raster(src_memraster);
	Destroy_Shape(clip);
	Destroy_Context(ctx);
	return value;
    }
    Destroy_Shape(clip);
    return ras_dump(ras, f, map);;
}

/* ARGSUSED */

/*
 * cs_readimage()
 * Returns a REF that references the canvas the image is in.
 * Note that all the canvas fields needed here are orphan fields.
 * The REF's type is maximum_type if we ran out of swap reading the image.
 */
REF
cs_readimage(f)
    PSFILE     *f;
{
    COLORLIST  *map;
    register RASTER ras;
    extern RASTER ras_load();
    extern REF  cv_create_canvas_from_raster();
    REF         cvref;
    register	vdepth;

    if (f == 0)
	return NULLREF;
    ras = ras_load(f, &map);
    if (ras == (RASTER) 1) {
	cvref = NULLREF;
	cvref.type = maximum_type;	/* caller takes this as VMerror */
	cvref.entity = 1;
	return cvref;
    } else if (ras == (RASTER) 0) {
	return NULLREF;
    }
    /* 
    ** This binds the canvas to the orphan screen and temporarily gives it
    ** the default colormap for the canvas depth.  The real colormap will
    ** be attached below.
    **
    ** REMINDDDJ: this still does not support devices for which visual depth
    ** doesn't equal raster depth (e.g. 4 bits in 8).  For now, the
    ** raster depth is assumed to equal the visual depth.  Deep canvases
    ** are assumed to have a "visual depth" of 8.
    */
    vdepth = Get_Raster(ras, RAS_DEPTH);
    if (vdepth > 8)
	vdepth = 24;
    cvref = cv_create_canvas_from_raster(ras, vdepth);

    if (!is_ref_zero(cvref)) {
	OCANVAS     cv;
	RMATRIX     *matrix;

	matrix = (RMATRIX *) canvas_get_transform( (cv = ocanvas_of(cvref)) );
	(*matrix)[0][0] = canvas_get_width(cv);
	(*matrix)[0][1] = 0;
	(*matrix)[1][0] = 0;
	(*matrix)[1][1] = -canvas_get_height(cv);
	(*matrix)[2][0] = 0;
	(*matrix)[2][1] = canvas_get_height(cv);

	/* Toss the default map and replace with the loaded colormap */
	{ SCREENINFO	pScreen = canvas_get_screeninfo(cv);
	  if (!((pScreen->AttachCanvas)(cv, pScreen, map))) {
		decref(cvref);
		if (map != 0)
		    pfree(map);
		return NULLREF;
	  }
	}
    }
    return cvref;
}

initialize_5_image()
{
    scratchImageTransform = Create_Transform(TRANS_GENERIC, 0);
}
