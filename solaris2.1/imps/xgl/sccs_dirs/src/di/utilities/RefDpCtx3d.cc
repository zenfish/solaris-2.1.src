// This may look like C code, but it is really -*- C++ -*-

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)RefDpCtx3d.cc 1.13     92/10/23 SMI"        /* SOURCE       */

#include "xgli/RefDpCtx3d.h"
#include "xgli/Utils3d.h"
#include "xgli/Raster.h"
#include "xgli/RasterMem.h"
#include "xgli/Context3d.h"
#include "xgli/PixRect.h"
#include "xgli/Cmap.h"
#include "xgli/CmapDrawable.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/UpdateTableMasks3d.h"
#include "xgli/PrimData.h"
#include "xgli/LinePattern.h"
#include "xgli/CopyBuffer.h"

#define	CLIP_NEEDED	(clipMask && !notClipped)
#define	NO_CLIP_NEEDED	(!CLIP_NEEDED)

#define	DEFAULT_RSIZE	6	/* Matches initialization in Cmap.cc */
#define	DEFAULT_GSIZE	9	/* Matches initialization in Cmap.cc */
#define	DEFAULT_BSIZE	4	/* Matches initialization in Cmap.cc */
#define	DEFAULT_RSIZE_SCALE	(DEFAULT_RSIZE - 1)
#define	DEFAULT_GSIZE_SCALE	(DEFAULT_GSIZE - 1)
#define	DEFAULT_BSIZE_SCALE	(DEFAULT_BSIZE - 1)

XglRefDpCtx3d::XglRefDpCtx3d(const XglRaster* 		dev,
			     XglContext3d*		cntx) :
			     XglRefDpCtx(dev)
{
    ctx = cntx;
    gen_bits = 0;
}


void
XglRefDpCtx3d::generalGroupChanged()
{
    planeMask = ctx->getRealPlaneMask();
    XgliUtGetMaskAndRopFunc(ctx->getRop(), &maskAndRop);
    XgliUtGetZCompFunc(ctx->getZBufferCompMethod(), &zCompare);
}


void
XglRefDpCtx3d::doUpdate(XglUpdateTable* udTable)
{
    Xgl_usgn32	bits;
    Xgl_usgn32	changed_bits;
    
    // Always get device info -- don't care if it hasn't
    // changed.
    cmapChanged();

    changed_bits = 0;
    bits = udTable->getGeneralGroup();
    if (bits & XGLI_PLANE_MASK_MASK) {
	changed_bits |= XGLI_PLANE_MASK_MASK;
    }
    
    if (bits & XGLI_ROP_MASK) {
	changed_bits |= XGLI_ROP_MASK;
    }
    
    if (bits & XGLI_3D_Z_BUFFER_COMP_METHOD_MASK) {
	changed_bits |= XGLI_3D_Z_BUFFER_COMP_METHOD_MASK;
    }
	
    if (changed_bits) {
	generalGroupChanged();
	udTable->clearGeneralGroup(changed_bits);
	gen_bits = udTable->getGeneralGroup();
    }


	
}

void XglRefDpCtx3d::li1NewFrame(const Xgl_bounds_d3d* 	dcViewport,
				Xgl_ctx_new_frame_action 	action,
				Xgl_color*			bg_color)
{
    Xgl_bounds_d2d	dc_vp_2d;
    
    syncClipMask();
    //
    // TODO: maybe should get the vp from the viewGrp
    //
    dc_vp_2d.xmin = dcViewport->xmin;
    dc_vp_2d.xmax = dcViewport->xmax;
    dc_vp_2d.ymin = dcViewport->ymin;
    dc_vp_2d.ymax = dcViewport->ymax;

    XglRefDpCtx::li1NewFrame(&dc_vp_2d, action, bg_color);

    if (action & XGL_CTX_NEW_FRAME_HLHSR_ACTION) {
	clearZBuffer(dcViewport);
    }
}
void
XglRefDpCtx3d::clearZBuffer(const Xgl_bounds_d3d* 	dcViewport)
{
    
    if (ctx->getHlhsrMode() != XGL_HLHSR_Z_BUFFER) {
	return;
    }
    
    Xgl_usgn32			zval;
    Xgl_hlhsr_data		data;
    register Xgl_usgn32		x,y;
    Xgl_usgn32			vis;

    syncClipMask();

    data = ctx->getHlhsrData();

    zval = (Xgl_usgn32) data.z_buffer.z_value;
	
    for (y = dcViewport->ymin; y <= dcViewport->ymax; y++) {
	for (x = dcViewport->xmin; x <= dcViewport->xmax; x++) {
	    if (CLIP_NEEDED)
		vis = clipMask->getValue(x, y);
	    else
		vis = 1;
	    if (vis) {
		zBuffer->setValue(x, y, zval);
	    }
	}
    }
}


void
XglRefDpCtx3d::li1CopyBufferMemToFB(XglContext*		dest_ctx,
				    Xgl_bounds_i2d*	src_rect,
				    Xgl_pt_i2d*		dest_pos,
				    XglRaster*		src_ras)
{
    Xgl_bounds_i2d	adjusted_rect;
    Xgl_pt_i2d		adjusted_pos;
    XglRasterMem*	src_mem_ras;
    XglPixRect*		src_pr;
    int			status;
    
    status = XgliUtAdjustRectPos(src_ras, src_rect, &adjusted_rect,
				 (XglRaster*)device, dest_pos, &adjusted_pos);
    if (status == 0)
	return;
    
    if (src_ras->getObjType() != XGL_MEM_RAS)
	return;
    
    src_mem_ras = (XglRasterMem*) src_ras;

    if (src_mem_ras->getSourceBuffer() == XGL_BUFFER_SEL_Z) {
	if (dest_ctx->getRenderBuffer() != XGL_RENDER_Z_BUFFER)
	    // incompatible operation
	    return;

	src_pr = src_mem_ras->getZBufferPixRect();
	(void) XgliUtCopyBuffer(zBuffer,
				&adjusted_pos, NULL, NULL,
				(notClipped ? NULL : clipMask),
				src_pr,
				&adjusted_rect, NULL,
				NULL, NULL, NULL);
	
    }
    else if (src_mem_ras->getSourceBuffer() == XGL_BUFFER_SEL_ACCUM) {
	if (dest_ctx->getRenderBuffer() != XGL_RENDER_ACCUM_BUFFER)
	    // incompatible operation
	    return;
	src_pr = src_mem_ras->getAccumBufferPixRect();
	(void) XgliUtCopyBuffer(accumBuffer,
				&adjusted_pos, NULL, NULL,
				(notClipped ? NULL : clipMask),
				src_pr,
				&adjusted_rect, NULL,
				NULL, NULL, NULL);
	
    }
    else if ((src_mem_ras->getSourceBuffer() >= XGL_BUFFER_SEL_DRAW) &&
	     (RENDER_BUFFER_IS_IMAGE(dest_ctx->getRenderBuffer()))) {
	
	XglRefDpCtx::li1CopyBufferMemToFB(dest_ctx, src_rect,
					  dest_pos, src_ras);
    }
    
}



void
XglRefDpCtx3d::li3SetVectorControl(const Xgli_vector_control_3d& c)
{
    vecCtrl = c;
    if (vecCtrl.line_style_info.line_style != XGL_LINE_SOLID) {
	const XglLinePattern*	lpat;

	lpat = vecCtrl.line_style_info.pattern;
	lpatProcessor.setPatternInfo(lpat->getActualData(),
				     lpat->getActualDataSize());

    }
}

void
XglRefDpCtx3d::li3SetSpanControl(const Xgli_span_control_3d& c)
{
    spanCtrl = c;
    checkSpanFill(&(spanCtrl.fill_style_info));
}

//
// Rendering()s
//

void
XglRefDpCtx3d::li3MultiDot(XglPrimData* 	pd,
			   const Xgl_color*   	color,
			   Xgl_boolean*		picked)
{
    Xgl_usgn32		i,j;
    Xgl_pt_f3d*         pt_ptr;
    Xgl_usgn32          pt_ptr_step;
    Xgl_color*	        color_ptr;
    Xgl_usgn32          color_ptr_step;
    Xgl_usgn32*		flag_ptr;
    Xgl_usgn32		flag_ptr_step;
    Xgl_usgn32		has_color;
    Xgl_usgn32		has_flag;
    const Xgl_color*	c;
    Ref_control_3d	control;
    XglLevel*		level = pd->getCurrentLevel();
    Xgli_point_list*    pl = level->getPointLists();
    Xgl_usgn32          n_pl = level->getNumPointLists();

    syncClipMask();

    control.check_for_screen_door = FALSE;
    control.do_blend = FALSE;
    
    // Pt type is the same for all the pt lists
    
    has_flag = pl->pt_type & XGL__FLG ;
    has_color = pl->pt_type & XGL__CLR ;

    for (i =0; i < n_pl; i++, pl++) {
	pt_ptr = (Xgl_pt_f3d*) pl->geom_ptr.base_ptr;
	pt_ptr_step = pl->geom_ptr.step_size;
	
	if (has_flag) {
	    flag_ptr = (Xgl_usgn32*) pl->flag_ptr.base_ptr;
    	    flag_ptr_step = pl->flag_ptr.step_size;
	}

	if (has_color) {
	    color_ptr = (Xgl_color*) pl->color_ptr.base_ptr;
    	    color_ptr_step = pl->color_ptr.step_size;
	}
	c = color;
	for (j = 0; j < pl->current_num_points; j++) {
	    if ((!has_flag) ||
		((has_flag) && (*flag_ptr & XGL_DRAW_EDGE))) {

		if (has_color) {
		    c = color_ptr;
		}

		drawPixel(&control,
			  (Xgl_usgn32)(pt_ptr->x + 0.5),
			  (Xgl_usgn32)(pt_ptr->y + 0.5),
			  (Xgl_usgn32)(pt_ptr->z + 0.5),
			  c,
			  NULL);
	    }
	    XGLI_INCR(pt_ptr, Xgl_pt_f3d*, pt_ptr_step);
	    if (has_flag)
		XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_ptr_step);
	    if (has_color)
		XGLI_INCR(color_ptr, Xgl_color*, color_ptr_step);
	}
    }
    // TODO: fix this
    *picked = FALSE;
}    
			     
Xgl_usgn32
XglRefDpCtx3d::li3Vector(const Xgli_vector_3d*		vec,
			 const Xgl_color*		color,
			 Xgl_boolean*			picked)
{
    Vector_span		vec_span;
    double		x,y,z;
    double		dx;
    double		dy;
    double		dx_dmajor;
    double		dy_dmajor;
    double		dz_dmajor;
    double		one_dmajor;
    double		dist_major_off;
    Xgl_pt_f3d*		pt1;
    Xgl_pt_f3d*		pt2;
    Xgl_color*		c1;
    Xgl_color*		c2;
    Xgl_color*		alt_c1;
    Xgl_color*		alt_c2;
    Ref_control_3d	control;
    Xgl_boolean		swapped;	// true if end pts swapped
    
    syncClipMask();

    dx = vec->p2->x - vec->p1->x;
    if (dx < 0)
	dx = -dx;
    dy = vec->p2->y - vec->p1->y;
    if (dy < 0)
	dy = -dy;

    if (dx > dy) {
	/* X major vector */

	/* always draw from pt1==xmin to pt2==xmax */
	if (vec->p1->x > vec->p2->x ) {
	    pt1 = vec->p2;
	    c1  = vec->p2_color;
	    alt_c1 = vec->p2_alt_color;
	    
	    pt2 = vec->p1;
	    c2  = vec->p1_color;;
	    alt_c2  = vec->p1_alt_color;
	    swapped = TRUE;
	}
	else {
	    pt1 = vec->p1;
	    c1  = vec->p1_color;
	    alt_c1 = vec->p1_alt_color;
	    
	    pt2 = vec->p2;
	    c2  = vec->p2_color;;
	    alt_c2  = vec->p2_alt_color;
	    swapped = FALSE;
	}

	dx = pt2->x - pt1->x;
	dy = pt2->y - pt1->y;

	one_dmajor = 1.0 / dx;
	
	dy_dmajor = dy * one_dmajor;
	dx_dmajor = 1.0;
	
	x = XGLI_FLOOR((double)pt1->x + 0.5);
	dist_major_off = x - (double)pt1->x;
	/* y = XGLI_FLOOR((double)pt1->y + dy_dmajor * dist_major_off) + 0.5;*/
	y = (double)pt1->y + dy_dmajor * dist_major_off + 0.5;
	
	vec_span.count = XGLI_FLOOR((double)pt2->x + 0.5) - x + 1.0;
	    
    }
    else {
	/* Y major vector */
	
	/* always draw from pt1==ymin to pt2==ymax */
	if (vec->p1->y > vec->p2->y ) {
	    pt1 = vec->p2;
	    c1  = vec->p2_color;
	    alt_c1 = vec->p2_alt_color;
	    
	    pt2 = vec->p1;
	    c2  = vec->p1_color;;
	    alt_c2  = vec->p1_alt_color;
	    swapped = TRUE;
	}
	else {
	    pt1 = vec->p1;
	    c1  = vec->p1_color;
	    alt_c1 = vec->p1_alt_color;
	    
	    pt2 = vec->p2;
	    c2  = vec->p2_color;;
	    alt_c2  = vec->p2_alt_color;
	    swapped = FALSE;
	}

	dx = pt2->x - pt1->x;
	dy = pt2->y - pt1->y;

	one_dmajor = 1.0 / dy;
	
	dy_dmajor = 1.0; 
	dx_dmajor = dx * one_dmajor;
	
	y = XGLI_FLOOR((double)pt1->y + 0.5);
	dist_major_off = y - (double)pt1->y;
	/* x = XGLI_FLOOR((double)pt1->x + dx_dmajor * dist_major_off) + 0.5;*/
	x = (double)pt1->x + dx_dmajor * dist_major_off + 0.5;
	
	vec_span.count = XGLI_FLOOR((double)pt2->y + 0.5) - y + 1.0;		
    }
    
    vec_span.x = XGLI_FLOAT_TO_FIX_XY(x);
    vec_span.dx_dmajor = XGLI_FLOAT_TO_FIX_XY(dx_dmajor);
    vec_span.y = XGLI_FLOAT_TO_FIX_XY(y);
    vec_span.dy_dmajor = XGLI_FLOAT_TO_FIX_XY(dy_dmajor);
    
    z = (double)pt1->z;
    dz_dmajor = ((double)pt2->z - z) * one_dmajor;
    z += dz_dmajor * dist_major_off;
    
    vec_span.z = XGLI_FLOAT_TO_FIX_Z(z);
    vec_span.dz_dmajor = XGLI_FLOAT_TO_FIX_Z(dz_dmajor);

    if (!color) {
	if (apiColorType == XGL_COLOR_RGB) {
	    vec_span.dc_dmajor.rgb.r =
		(c2->rgb.r - c1->rgb.r) * one_dmajor;
	    vec_span.c.rgb.r = c1->rgb.r +
		vec_span.dc_dmajor.rgb.r * dist_major_off;
	
	    vec_span.dc_dmajor.rgb.g =
		(c2->rgb.g - c1->rgb.g) * one_dmajor;
	    vec_span.c.rgb.g = c1->rgb.g +
		vec_span.dc_dmajor.rgb.g * dist_major_off;
	
	    vec_span.dc_dmajor.rgb.b =
		(c2->rgb.b - c1->rgb.b) * one_dmajor;
	    vec_span.c.rgb.b = c1->rgb.b +
		vec_span.dc_dmajor.rgb.b * dist_major_off;

	    if ((vecCtrl.line_style_info.line_style ==
		 XGL_LINE_ALT_PATTERNED)) {
		if ((alt_c1 != NULL) && (alt_c2 != NULL)) {
		    vec_span.alt_dc_dmajor.rgb.r =
			(alt_c2->rgb.r - alt_c1->rgb.r) * one_dmajor;
		    vec_span.alt_c.rgb.r = alt_c1->rgb.r +
			vec_span.alt_dc_dmajor.rgb.r * dist_major_off;
	
		    vec_span.alt_dc_dmajor.rgb.g =
			(alt_c2->rgb.g - alt_c1->rgb.g) * one_dmajor;
		    vec_span.c.rgb.g = alt_c1->rgb.g +
			vec_span.alt_dc_dmajor.rgb.g * dist_major_off;
	
		    vec_span.alt_dc_dmajor.rgb.b =
			(alt_c2->rgb.b - alt_c1->rgb.b) * one_dmajor;
		    vec_span.alt_c.rgb.b = alt_c1->rgb.b +
			vec_span.alt_dc_dmajor.rgb.b * dist_major_off;
		}
		else {
		    // workaround for bug 1104186 
		    vec_span.alt_c.rgb = vecCtrl.line_style_info.alt_color->rgb;
		    vec_span.alt_dc_dmajor.rgb.r = 0.0;
		    vec_span.alt_dc_dmajor.rgb.g = 0.0;
		    vec_span.alt_dc_dmajor.rgb.b = 0.0;
		}
	    }
	}
	else {
	    double	delta;
	    double 	start;
	    Xgl_sgn32	index;

	    /*		  (c2->index + 0.5) - (c1->index + 0.5)
	       delta = 	  --------------------------------------
	                        dmajor

	       start = c1->index + 0.5;

	       truncate each color value to get an index into the color table.
	     */
	    
	    /* problems with converting unsigned ints to doubles/floats.
	       so do it explicitly;
	     */
	    index = Xgl_sgn32(c2->index) - Xgl_sgn32(c1->index);
	    delta = double(index) * one_dmajor;

	    /* FYI: leave off subpixel adjustment on start; the starting
	       color index is always what is at c1->index + 0.5 which
	       gets truncated to c1->index
	     */
	    start = double(c1->index) + 0.5;

	    vec_span.c.index = XGLI_FLOAT_TO_FIX_XY(start);
	    vec_span.dc_dmajor.index = XGLI_FLOAT_TO_FIX_XY(delta);
	    
	    if ((vecCtrl.line_style_info.line_style ==
		 XGL_LINE_ALT_PATTERNED)) {
		if ((alt_c1 != NULL) && (alt_c2 != NULL)) {
		    index = Xgl_sgn32(alt_c2->index) -
			Xgl_sgn32(alt_c1->index);
		    delta = double(index) * one_dmajor;
		    start = double(alt_c1->index) + 0.5;
		    vec_span.alt_c.index = XGLI_FLOAT_TO_FIX_XY(start);
		    vec_span.alt_dc_dmajor.index = XGLI_FLOAT_TO_FIX_XY(delta);
		}
		else {
		    // workaround for bug 1104186
		    index = Xgl_sgn32(vecCtrl.line_style_info.alt_color->index);
		    vec_span.alt_c.index = XGLI_FLOAT_TO_FIX_XY(index);
		    vec_span.alt_dc_dmajor.index = XGLI_FLOAT_TO_FIX_XY(0.0);
		}
	    }
	}
    }

    control.check_for_screen_door = FALSE;
    control.do_blend = FALSE;

    if (vec_span.count > 0) {
	if (vecCtrl.line_style_info.line_style != XGL_LINE_SOLID) {
	    if (swapped) {
		lpatProcessor.advanceToOffset(vec->pat_offset + vec_span.count);
		lpatProcessor.setDirection(XGL_LPAT_BACKWARD);
	    }
	    else {
		lpatProcessor.advanceToOffset(vec->pat_offset);
		lpatProcessor.setDirection(XGL_LPAT_FORWARD);
	    }
	}
	if (vec->draw_last_pixel) 
	    vec_span.skip = SKIP_NONE;
	else 
	    vec_span.skip = (swapped) ? SKIP_FIRST : SKIP_LAST;
	
	walkVectorSpan(&control, &vec_span, color);
    }
    // TODO: fix this
    *picked = FALSE;
    if (vec->draw_last_pixel)
	return vec_span.count;
    else
	return vec_span.count - 1;
}

void
XglRefDpCtx3d::walkVectorSpan(const Ref_control_3d*	control,
			      Vector_span* 		vc,
			      const Xgl_color*		constant_color)

{
    register Xgl_usgn32		count = vc->count;
    register Xgli_fixed_xy	x = vc->x;
    register Xgli_fixed_xy	y = vc->y;
    register Xgli_fixed_xy	dx_dmajor = vc->dx_dmajor;
    register Xgli_fixed_xy	dy_dmajor = vc->dy_dmajor;
    register Xgli_fixed_z	z = vc->z;
    register Xgli_fixed_z	dz_dmajor = vc->dz_dmajor;
    register const Xgl_color*	c;
    Xgl_color			index_color;
    Xgl_usgn32			skip_count;

    if (vc->skip == SKIP_NONE)
	skip_count = count;
    else if (vc->skip == SKIP_FIRST)
	skip_count = count - 1;
    else if (vc->skip == SKIP_LAST)
	skip_count = 0;
    
    for (; count-- > 0; x += dx_dmajor, y += dy_dmajor, z += dz_dmajor) {
	if (constant_color) {
	    if (vecCtrl.line_style_info.line_style == XGL_LINE_SOLID)
		c = constant_color;
	    else {
		if (lpatProcessor.isCurrentPixelVisible())
		    c = constant_color;
		else if (vecCtrl.line_style_info.line_style ==
			 XGL_LINE_ALT_PATTERNED)
		    c = vecCtrl.line_style_info.alt_color;
		else
		    continue;
	    }
	}
	else {
	    if (apiColorType == XGL_COLOR_RGB) {
		if (vecCtrl.line_style_info.line_style == XGL_LINE_SOLID)
		    c = &(vc->c);
		else {
		    if (lpatProcessor.isCurrentPixelVisible())
			c = &(vc->c);
		    else if (vecCtrl.line_style_info.line_style ==
			     XGL_LINE_ALT_PATTERNED)
			c = &(vc->alt_c);
		    else
			continue;
		}
		vc->c.rgb.r += vc->dc_dmajor.rgb.r;
		vc->c.rgb.g += vc->dc_dmajor.rgb.g;
		vc->c.rgb.b += vc->dc_dmajor.rgb.b;
		if (vecCtrl.line_style_info.line_style ==
		    XGL_LINE_ALT_PATTERNED) {
		    vc->alt_c.rgb.r += vc->alt_dc_dmajor.rgb.r;
		    vc->alt_c.rgb.g += vc->alt_dc_dmajor.rgb.g;
		    vc->alt_c.rgb.b += vc->alt_dc_dmajor.rgb.b;
		}
	    } /* end RGB processing */
	    else {
		index_color.index = XGLI_FIX_TO_INT_XY(vc->c.index);
		if (vecCtrl.line_style_info.line_style == XGL_LINE_SOLID)
		    c = &(index_color);
		else {
		    if (lpatProcessor.isCurrentPixelVisible())
			c = &(index_color);
		    else if (vecCtrl.line_style_info.line_style ==
			     XGL_LINE_ALT_PATTERNED) {
			index_color.index =
			    XGLI_FIX_TO_INT_XY(vc->alt_c.index);
			c = &(index_color);
		    }
		    else
			continue;
		}
		vc->c.index += vc->dc_dmajor.index;
		if (vecCtrl.line_style_info.line_style ==
		    XGL_LINE_ALT_PATTERNED) {
		    vc->alt_c.index += vc->alt_dc_dmajor.index;
		}
	    } /* end index processing */
	} /* end interpolation processing */

	XGLI_ASSERT(c);	
	if (count != skip_count)
	    drawPixel(control,
		      XGLI_FIX_TO_INT_XY(x),
		      XGLI_FIX_TO_INT_XY(y),
		      XGLI_EXTRACT_Z(z),
		      c,
		      NULL);
    }
}
    
void
XglRefDpCtx3d::li3MultiSpan(const Xgli_span_list_3d*	span_list,
			    const Xgl_color*		color,
			    Xgl_boolean*		picked)
{
    int				s;	/* current span counter */
    Xgli_span_3d*		span;	/* current span */
    register Xgl_usgn32		x, y;
    register Xgl_sgn32		dx;
    register Xgl_usgn32		num_x;
    register Xgli_fixed_z	z, dz;
    Ref_control_3d		control;
    Xgl_color			c;
    Xgl_color			bg_color;
    Xgl_color			pat_color;
    Xgl_color*			pc;
    Xgl_color			index_color;
    
    syncClipMask();


    // Optimize common cases.
    extern void xgli_map_rgb_to_index(Xgl_cmap, Xgl_color*, Xgl_usgn32*,
					Xgl_boolean);
    if( !color && !doSpanPat && apiColorType == XGL_COLOR_RGB
	    && ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER && NO_CLIP_NEEDED
	    && !ctx->getPickEnable() && doMaskAndRop
	    && ctx->getRenderBuffer() != XGL_RENDER_NONE
	    && ctx->getZBufferCompMethod() == XGL_Z_COMP_LESS_THAN_OR_EQUAL
	    // && zBuffer->getDepth() == 32 isn't worth testing?
	    && ctx->getZBufferWriteMask() == ~0
	    // TODO: check for 8-bit image depth?
	    && (planeMask & 0xff) == 0xff /*&& deviceDoPixelMapping*/
	    && ctx->getRop() == XGL_ROP_COPY
	    && ((XglCmap*)cmap)->getCmapDrawable()
	    && colorMapper == &xgli_map_rgb_to_index
	    && ((XglCmap*)cmap)->getColorCubeRsize() == DEFAULT_RSIZE
	    && ((XglCmap*)cmap)->getColorCubeGsize() == DEFAULT_GSIZE
	    && ((XglCmap*)cmap)->getColorCubeBsize() == DEFAULT_BSIZE
	    && ((XglCmap*)cmap)->getDitherMaskN() == 8
	    && zBuffer->isMemory() && image->isMemory() ) {
	li3ShadeUnpatRGBSpans(span_list);
	*picked = FALSE;
	return;
    }

    control.check_for_screen_door = FALSE;
    control.do_blend = FALSE;

    if (spanCtrl.fill_style_info.fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) {
	bg_color = ctx->getBackgroundColor();
    }
    
    span = span_list->spans;
    for (s = 0 ; s < span_list->num_spans; s++, span++) {

	num_x = span->num_x;
	y = span->y_start;
	x = span->x_start;
	dx = span->x_delta;
	z = span->z_start;
	dz = span->z_delta;

	if (!color) {
	    c = span->color_start;
	}
	
	while (num_x-- > 0) {
	    if (color)
		pc = (Xgl_color*)color;
	    else if (apiColorType == XGL_COLOR_INDEX) {
		index_color.index = XGLI_FIX_TO_INT_XY(c.index);
		pc = &index_color;
	    }
	    else /* apiColorType == RGB*/
		pc = &c;
	    
	    if (doSpanPat) {
		pc = doSpanPatFill(x, y,
				   &(spanCtrl.fill_style_info),
				   pc,
				   &bg_color,
				   &pat_color);
	    }
	    if (pc) {
		drawPixel(&control, x , y,
			  XGLI_EXTRACT_Z(z),
			  pc, NULL);
	    }
		
	    if (!color) {
		/* interpolating */
		if (apiColorType == XGL_COLOR_RGB) {
		    c.rgb.r += span->color_delta.rgb.r;
		    c.rgb.g += span->color_delta.rgb.g;
		    c.rgb.b += span->color_delta.rgb.b;
		}
		else {
		    index_color.index = XGLI_FIX_TO_INT_XY(c.index);
		    c.index += span->color_delta.index;
		}
	    }

	    x += dx;
	    z += dz;
	}
    }
    // TODO: make this correct
    *picked = FALSE;
}
    
void
XglRefDpCtx3d::li3ShadeUnpatRGBSpans(const Xgli_span_list_3d*	span_list)
{
#ifdef undef
    XGLI_ASSERT(!doSpanPat);
    XGLI_ASSERT(apiColorType == XGL_COLOR_RGB);
    XGLI_ASSERT(NO_CLIP_NEEDED);
    XGLI_ASSERT(!ctx->getPickEnable());
    XGLI_ASSERT(ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER);
    XGLI_ASSERT(ctx->getRenderBuffer() != XGL_RENDER_NONE);
    XGLI_ASSERT(doMaskAndRop);
    XGLI_ASSERT(zBuffer->getDepth() == 32);
    XGLI_ASSERT(ctx->getZBufferCompMethod() == XGL_Z_COMP_LESS_THAN_OR_EQUAL);
    XGLI_ASSERT(ctx->getZBufferWriteMask() == ~0);
    XGLI_ASSERT(planeMask == ~0);
    XGLI_ASSERT(zBuffer->isMemory());
    XGLI_ASSERT(image->isMemory());
    XGLI_ASSERT( deviceDoPixelMapping );
    XGLI_ASSERT( ((XglCmap*)cmap)->getCmapDrawable() );
#endif
    extern void xgli_map_rgb_to_index(Xgl_cmap, Xgl_color*, Xgl_usgn32*,
				      Xgl_boolean);
    XGLI_ASSERT( colorMapper == &xgli_map_rgb_to_index );

    int				s;	/* current span counter */
    register Xgl_usgn32		num_x;
    XglCmap			*local_cmap = (XglCmap*)cmap;
    XglPixRectMem		*imageMem = (XglPixRectMem*)image;
    XglPixRectMem		*zBufferMem = (XglPixRectMem*)zBuffer;
    XGLI_ASSERT( local_cmap->getCmapDrawable() );
    XGLI_ASSERT( local_cmap->getCmapDrawable()->getPixelMapping() );
    XGLI_ASSERT( local_cmap->getColorCubeRsize() == DEFAULT_RSIZE );
    XGLI_ASSERT( local_cmap->getColorCubeGsize() == DEFAULT_GSIZE );
    XGLI_ASSERT( local_cmap->getColorCubeBsize() == DEFAULT_BSIZE );
    XGLI_ASSERT( local_cmap->getDitherMaskN() == 8 );
    
    Xgli_span_3d*	span = span_list->spans;// current span
    Xgl_usgn32		prev_x;		// not used before set
    Xgl_usgn32		prev_y;
    register Xgl_usgn32	x, y;

    for (s = 0; s < span_list->num_spans; s++, span++) {
	if ((num_x = span->num_x) <= 0)
	    continue;		// don't take prev_y if num_x == 0
	y = prev_y = span->y_start;	// y != prev_y + 1
	break;
    }

    for (; s < span_list->num_spans; s++, span++) {
	register Xgl_usgn32	*start_zbuf;	// not used before set
	register Xgl_usgn8	*start_pixel;	// not used before set

	if ((num_x = span->num_x) <= 0) {
	    if (y == prev_y + 1) {	// keep cache valid if possible
		start_pixel = start_pixel + imageMem->getLineBytes();
		start_zbuf = (Xgl_usgn32*)
			(((Xgl_usgn8*)start_zbuf) + zBufferMem->getLineBytes());
		prev_y = y;		// leave prev_x alone
	    }
	    continue;
	}
	y = span->y_start;
	x = span->x_start;
	if (y != prev_y + 1) {	// General case (and first time through)
	    start_pixel = (Xgl_usgn8*) imageMem->getMemoryAddress(x, y);
	    start_zbuf = (Xgl_usgn32*) zBufferMem->getMemoryAddress(x, y);
	} else {		// We can avoid a function call & multiply
	    start_pixel = start_pixel + imageMem->getLineBytes() + x - prev_x;
	    start_zbuf = (Xgl_usgn32*)
		    (((Xgl_usgn8*)start_zbuf) + zBufferMem->getLineBytes());
	    start_zbuf += x - prev_x;
	}
	prev_x = x; prev_y = y;

	register Xgl_usgn32	*zbuf = start_zbuf;
	register Xgl_usgn8	*pixel = start_pixel;
	register Xgl_sgn32	dx = span->x_delta;
	register Xgli_fixed_z	z = span->z_start;
	register Xgli_fixed_z	dz = span->z_delta;

	typedef Xgl_sgn32	Fract24;	// s7.24 fixed-point
	// signed 8-bit whole part can easily hold DEFAULT_RSIZE_SCALE * 1.0
#define	FRACT24_SHIFT		24
// consider rounding by adding sign(v)*((float)(1<<(FRACT24_SHIFT-1))) in, too
#define	INT_TO_FRACT24(i)	((Fract24)( (i) << FRACT24_SHIFT ))
#define	FLOAT_TO_FRACT24(fl)	((Fract24)( (fl) * (float)(1<<FRACT24_SHIFT) ))
#define	FRACT24_TO_FLOAT(fr)	( (float)(fr) / (float)(1<<FRACT24_SHIFT) )
#define	FRACT24_SCALED(scale,fl)	FLOAT_TO_FRACT24((scale) * (fl));
#define	FRACT24_TRUNC_TO_INT(f)	( ((Fract24)(f)) >> FRACT24_SHIFT )
#define	FRACT24_TRUNC(f)	( ((Fract24)(f)) & (~((1<<FRACT24_SHIFT)-1)) )
#define	FRACT24_FRACT(f)	( ((Fract24)(f)) & ((1<<FRACT24_SHIFT)-1) )
	struct FractRGB { Fract24 r,g,b; } crgb, drgb;	// color & delta
	crgb.r = FRACT24_SCALED(DEFAULT_RSIZE_SCALE, span->color_start.rgb.r);
	crgb.g = FRACT24_SCALED(DEFAULT_GSIZE_SCALE, span->color_start.rgb.g);
	crgb.b = FRACT24_SCALED(DEFAULT_BSIZE_SCALE, span->color_start.rgb.b);
	drgb.r = FRACT24_SCALED(DEFAULT_RSIZE_SCALE, span->color_delta.rgb.r);
	drgb.g = FRACT24_SCALED(DEFAULT_GSIZE_SCALE, span->color_delta.rgb.g);
	drgb.b = FRACT24_SCALED(DEFAULT_BSIZE_SCALE, span->color_delta.rgb.b);
struct FractRGB 	irgb;	// integral portion of crgb as Fract
	Xgl_usgn32		ir, ig, ib;	// same integral portion as int
	Xgl_usgn32		index;

	// num_x is now at least 0
	while (--num_x > 0) {
	    Xgl_usgn32 zval = XGLI_EXTRACT_Z(z);
	    if (zval <= *zbuf) {	// XGL_Z_COMP_LESS_THAN_OR_EQUAL
		*zbuf = zval;		/* pixel is visible, update Z buffer */
		/* update pixel value... */
		/*
		 * hardcoded color mapping: convert a color to a pixel value.
		 */
irgb.r = FRACT24_FRACT( crgb.r );	// fractional portion
irgb.g = FRACT24_FRACT( crgb.g );	// fractional portion
irgb.b = FRACT24_FRACT( crgb.b );	// fractional portion
//float	dither_value = (float) ((Xgl_usgn32)cmap->lookUpDitherValue(x, y));
		// dither_value is *int* between [0 and 256).
		// Fract24 dither = INT_TO_FRACT24(dither_value / 255);
		// HACK! Instead of the above, divide by 256 (by shifting).
		Fract24 dither = 
			(cmap->lookUpDitherValue(x, y) << (FRACT24_SHIFT - 8));
		XGLI_ASSERT( FRACT24_TO_FLOAT(dither) >= 0. );
		XGLI_ASSERT( FRACT24_TO_FLOAT(dither) <= 1. );
		Fract24 omdither = INT_TO_FRACT24(1) - dither - 1;
		XGLI_ASSERT( FRACT24_TO_FLOAT(omdither) >= 0. );
		XGLI_ASSERT( FRACT24_TO_FLOAT(omdither) <= 1. );

		//Logically, we're doing: if (irgb.r > dither) ir++;
		// crgb.r has a whole part, W, plus a fractional part, f.
		// omdither holds 1 minus a fractional dither, minus 1 fraction.
		// When f > dither, (f - dither - 1) > -1 [nonnegative].
		// So adding - dither - 1 to W+1+f will leave W+1 [an increment].
		// When f <= dither, (f - dither - 1) < 0 [will borrow from W+1].
		// So adding (- dither - 1) to W+1+f will remove the 1 leaving W.
		ir = FRACT24_TRUNC_TO_INT( crgb.r + omdither );
XGLI_ASSERT( (ir > FRACT24_TRUNC_TO_INT(crgb.r)) == (irgb.r > dither) );
		ig = FRACT24_TRUNC_TO_INT( crgb.g + omdither );
		ib = FRACT24_TRUNC_TO_INT( crgb.b + omdither );

		// consider scaling ig by DEFAULT_RSIZE (also) and
		// ib by DEFAULT_GSIZE * DEFAULT_RSIZE (also).
		index = (Xgl_usgn32) 
			( ir + (DEFAULT_RSIZE * (ig + DEFAULT_GSIZE * ib)) );

		// Entries all == index, but I don't know how to check/prove it.
		if(deviceDoPixelMapping)
		    index = local_cmap->getCmapDrawable()->getPixelMapping()[index];
		
		*pixel = (unsigned char)index;
	    }
			
	    x += dx;
	    crgb.r += drgb.r;
	    crgb.g += drgb.g;
	    crgb.b += drgb.b;
	    pixel += dx;
	    zbuf += dx;
	    z += dz;
	}
	XGLI_ASSERT( num_x == 0 );	// preincremented above, so do last time
	{
	    Xgl_usgn32 zval = XGLI_EXTRACT_Z(z);
	    if (zval <= *zbuf) {	// XGL_Z_COMP_LESS_THAN_OR_EQUAL
		*zbuf = zval;		// pixel is visible, so update
		irgb.r = FRACT24_FRACT( crgb.r );	// fractional portion
		irgb.g = FRACT24_FRACT( crgb.g );	// fractional portion
		irgb.b = FRACT24_FRACT( crgb.b );	// fractional portion
		Fract24 dither = 
			cmap->lookUpDitherValue(x, y) << (FRACT24_SHIFT - 8);
		Fract24 omdither = INT_TO_FRACT24(1) - dither - 1;

		ir = FRACT24_TRUNC_TO_INT( crgb.r + omdither );
		ig = FRACT24_TRUNC_TO_INT( crgb.g + omdither );
		ib = FRACT24_TRUNC_TO_INT( crgb.b + omdither );

		index = (Xgl_usgn32) 
			( ir + (DEFAULT_RSIZE * (ig + DEFAULT_GSIZE * ib)) );
		if(deviceDoPixelMapping)
		    index = local_cmap->getCmapDrawable()->getPixelMapping()[index];
		
		*pixel = (unsigned char)index;
	    }
	}
    }
}




int
XglRefDpCtx3d::drawPixel(const Ref_control_3d*		control,
			 Xgl_usgn32			x,
			 Xgl_usgn32			y,
			 Xgl_usgn32			z,
			 const Xgl_color*		color,
			 const Ref_data_info*		data_info)
{
    Xgl_boolean		z_vis;
    Xgl_usgn32		src_pixel;
    Xgl_usgn32		dest_pixel;
    Xgl_usgn32		vis;
    int			ret_val;

    ret_val = 0; /* not picked */
    
    if (CLIP_NEEDED)
	vis = clipMask->getValue(x, y);
    else
	vis = 1;
    
    if (!vis) 
	/* pixel not visible due to window clipping */
	return 0;

    
    /* pixels not visible via screen door transparency are not
       pickable or z bufferable.
     */
    
    if (control->check_for_screen_door &&
	(ctx->getSurfTranspMethod() == XGL_TRANSP_SCREEN_DOOR)) {
#ifdef NOTDEF
	//  TODO : screen door visible
	if (!screen_door_visible(x, y, tranparency_value))
	    return 0;
#endif
    }
    
    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
	Xgl_usgn32	old_z;


	old_z = zBuffer->getValue(x, y);

	z_vis = (*zCompare)(z, old_z);

	if (z_vis) {
	    if (ctx->getPickEnable() == TRUE) {
		// assume primitives have been clipped to pick aperture,
		// so if they pass the zbuffer comparison they are picked.
		ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());

		// picking has been added at the last minute. So, layers
		// above this may not deal with the return value.
		// TODO: probagate return value to calling layers...
		ret_val = 1;

		// no rendering with picking on..
		return ret_val;
	    }
	    if (!control->do_blend ||
		(control->do_blend && !ctx->getBlendFreezeZBuffer() )) {
		/* pixel is visible, update Z buffer */
		Xgl_usgn32	z_mask;
		Xgl_usgn32	z_val;	/* value to store in Zbuffer */

		z_mask = ctx->getZBufferWriteMask();
		    
		z_val = (z & z_mask) | (old_z & ~z_mask);
		zBuffer->setValue(x, y, z_val);
	    }
	}
	else {
	    /* pixel not visible due to Z buffer test */
	    return 0;
	}
    }
    else
	z_vis = TRUE;

    
    /* update pixel value... */

    if (z_vis && (ctx->getRenderBuffer() != XGL_RENDER_NONE)) {
	    
	if (data_info) {
#ifdef NOTDEF
	    // TODO ... data mapping
	    if (ctx->color_data_map) {
		color = ctx->color_data_map(x, y, z, color,
						color_map_data_value);

		color = shade_info.shade(color);
	    }

	    /* E&S says an intensity map modulates "some parts" of the
	       shading equation. For now, just modulate the result color
	       of the shading equation until we find out what the
	       "some parts" are.
	     */
	   
	    if (ctx->intensity_data_map)
		color = ctx->intensity_data_map(x, y, z, color,
					   intensity_map_data_value);
	
	    if (ctx->depth_cue == ON)    
		color = depth_cue(z, color);

#endif	    
	}
	
	/*
	 * color mapping: convert a color to a pixel value.
	 */
	if ((apiColorType == XGL_COLOR_RGB) &&
	    (deviceColorType == XGL_COLOR_INDEX)) {
	    // do dithering

	    //
	    // A new notes:
	    // The default dither matrix is 8x8 but has values between
	    // 0-255 -- rather than between 0-63 as you might expect.
	    //
	    // The alorithm is to compare the computed color value with
	    // the theoretical value. The difference between these two
	    // values is scaled to be between 0-255; this difference value
	    // is compared with the dither value. If it is greater than
	    // the dither value the pixel is given more color (i.e. more
	    // intensity).
	    // We compute an integer index which for each axis of the color
	    // cube. We compare this index with a floating point theoretical
	    // index and use their difference as the comparison for the
	    // dither value. Large differences mean the integer, computed color
	    // is far from the theoretical value and thus we should increase
	    // the chance that we increase the intensity.
	    
	    Xgl_usgn32	r_size = cmap->getColorCubeRsize();
	    Xgl_usgn32	g_size = cmap->getColorCubeGsize();
	    Xgl_usgn32	b_size = cmap->getColorCubeBsize();
	    float	r_scale = r_size - 1;
	    float	g_scale = g_size - 1;
	    float	b_scale = b_size - 1;
	    float	dither_value = (float) ((Xgl_sgn32)cmap->lookUpDitherValue(x, y));
	    Xgl_usgn32	index;
	    Xgl_usgn32	ir, ig, ib;
	    XglCmapDrawable*	cmap_drawable;

	    ir = color->rgb.r * r_scale;
	    ig = color->rgb.g * g_scale;
	    ib = color->rgb.b * b_scale;

	    if ((((color->rgb.r * r_scale) - ir) * 255) > dither_value)
		ir++;
	    if ((((color->rgb.g * g_scale) - ig) * 255) > dither_value)
		ig++;
	    if ((((color->rgb.b * b_scale) - ib) * 255) > dither_value)
		ib++;

	    index = ir + (r_size * (ig + g_size * ib));
	    
	    cmap_drawable = cmap->getCmapDrawable();
	    if (deviceDoPixelMapping && cmap_drawable)
		src_pixel = cmap_drawable->getPixelMapping()[index];
	    else
		src_pixel = index;
	}
	else 
	    (*colorMapper)(cmap, (Xgl_color*)color, &src_pixel, deviceDoPixelMapping);
	
	if (control->do_blend) {
#ifdef NOTDEF
	    float	src_weight;
	    float	dest_weight;
	    Xgl_color	bg_color;
	    
	    // TODO
	    if (geom->has_data && ctx->alpha_data_map)
		src_weight = ctx->alpha_data_map(x, y, z, src_alpha,
					   alpha_map_data_value);
	    else

		src_weight = control->alpha_value;

	    
	    bg_color.rgb.r = 0.0;
	    bg_color.rgb.g = 0.0;
	    bg_color.rgb.b = 0.0;
	    dest_weight = 1.0;
	    
	    if (control->blend_eq == ARBITRARY_BG)
		dest_weight = 1.0 - control->alpha_value;
	    else if (control->blend_eq == CONST_BG)
		bg_color = ctx->getBackgroundColor();


	    dest_color = image->get_value(x, y);

	    /* bg color is either 0 or the ctx_background */
	    color = (((color - bg_color) * src_weight) +
	                 (dest_color * dest_weight));

	    /* don't forget about clamping... */

	    // do plane mask here but not ROP
#endif
	}
	else {
	    //
	    // If not blending do ROP and Plane Mask
	    // (since they are in one function)
	    //

	    if (doMaskAndRop) {
		dest_pixel = image->getValue(x,y);
		src_pixel = (*maskAndRop)(src_pixel, dest_pixel, planeMask);
	    }
	}
       
	image->setValue(x,y, src_pixel);
    } /* endif Rendering */

    return  ret_val;
}

void
XglRefDpCtx3d::li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				   const Xgl_pt_i2d*		dest_pos,
				   Xgl_buffer_sel		sel,
				   XglPixRectMem*		buf)
{
    Xgli_cb_color_info		color_info;

    syncClipMask();

    switch (sel) {
      case XGL_BUFFER_SEL_Z:
	(void) XgliUtCopyBuffer((XglPixRect*)buf,
				dest_pos, NULL, NULL,
				NULL, 
				zBuffer, src_rect,
				(notClipped ? NULL : clipMask),
				NULL, NULL, NULL);
	break;
	
      case XGL_BUFFER_SEL_ACCUM:
	(void) XgliUtCopyBuffer((XglPixRect*)buf,
				dest_pos, NULL, NULL,
				NULL, 
				accumBuffer, src_rect,
				(notClipped ? NULL : clipMask),
				NULL, NULL, NULL);
	break;

      default:
	// User of RefDpC should set our image buffer pointer to point to the
	// correct buffer for this case.
	//
	
	color_info.src_cmap = cmap;
	color_info.src_color_type = apiColorType;
	color_info.src_do_pixel_mapping = deviceDoPixelMapping;

	color_info.dest_cmap = NULL;
	color_info.dest_color_type = apiColorType;
	color_info.dest_do_pixel_mapping = FALSE;

	(void) XgliUtCopyBuffer((XglPixRect*)buf,
				dest_pos, NULL, NULL,
				NULL,
				image, src_rect,
				(notClipped ? NULL : clipMask),
				&color_info, NULL, NULL);
    }
}


void
XglRefDpCtx3d::li3CopyToDpBuffer(const Xgl_bounds_i2d*		src_rect,
				 const Xgl_pt_i2d*		dest_pos,
				 Xgl_buffer_sel			sel,
				 const XglPixRectMem*		buf)
{
    Xgli_cb_color_info		color_info;
    Xgli_cb_mask_and_rop_info	rop_info;
    Xgli_cb_mask_and_rop_info*	rop_info_ptr;

    syncClipMask();

    switch (sel) {
      case XGL_BUFFER_SEL_Z:
	(void) XgliUtCopyBuffer(zBuffer,
				dest_pos, NULL, NULL,
				(notClipped ? NULL : clipMask),
				(XglPixRect*)buf, src_rect, NULL,
				NULL, NULL, NULL);
	break;
	
      case XGL_BUFFER_SEL_ACCUM:
	(void) XgliUtCopyBuffer(accumBuffer,
				dest_pos, NULL, NULL,
				(notClipped ? NULL : clipMask),
				(XglPixRect*)buf, src_rect, NULL,
				NULL, NULL, NULL);
	break;

      default:
	// User of RefDpC should set our image buffer pointer to point to the
	// correct buffer for this case.
	//
	
	if (doMaskAndRop) {
	    rop_info.dest_mask_and_rop = maskAndRop;
	    rop_info.dest_plane_mask = planeMask;
	    rop_info_ptr = &rop_info;
	}
	else
	    rop_info_ptr = NULL;

	color_info.dest_cmap = cmap;
	color_info.dest_color_type = apiColorType;
	color_info.dest_do_pixel_mapping = deviceDoPixelMapping;

	color_info.src_cmap = NULL;
	color_info.src_color_type = apiColorType;
	color_info.src_do_pixel_mapping = FALSE;

	(void) XgliUtCopyBuffer(image,
				dest_pos, NULL, NULL,
				(notClipped ? NULL : clipMask),
				(XglPixRect*)buf, src_rect, NULL,
				&color_info, rop_info_ptr, NULL);
    }
}

