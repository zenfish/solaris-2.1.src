/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)RefDpCtx2d.cc	1.16	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/RefDpCtx2d.h"
#include "xgli/utils.h"
#include "xgli/Raster.h"
#include "xgli/Context2d.h"
#include "xgli/Cmap.h"
#include "xgli/PixRect.h"
#include "xgli/UpdateTable.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/PrimData.h"
#include "xgli/LinePattern.h"
#include "xgli/CopyBuffer.h"

XglRefDpCtx2d::XglRefDpCtx2d(const XglRaster* 		dev,
				   const XglContext2d*	cntx) :
				   XglRefDpCtx(dev)
{
    ctx = cntx;
    gen_bits = 0;
    
}

void
XglRefDpCtx2d::generalGroupChanged()
{
    planeMask = ctx->getRealPlaneMask();
    XgliUtGetMaskAndRopFunc(ctx->getRop(), &maskAndRop);
    
}

void
XglRefDpCtx2d::doUpdate(XglUpdateTable* udTable)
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
    if (changed_bits) {
	generalGroupChanged();
	udTable->clearGeneralGroup(changed_bits);
	gen_bits = udTable->getGeneralGroup();
    }
}

void
XglRefDpCtx2d::li3SetVectorControl(const Xgli_vector_control_2d& c)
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
XglRefDpCtx2d::li3SetSpanControl(const Xgli_span_control_2d& c)
{
    spanCtrl = c;
    checkSpanFill(&(spanCtrl.fill_style_info));
}


//
// Rendering()s
//

void
XglRefDpCtx2d::li3MultiDot(XglPrimData* 	pd,
			      const Xgl_color*   	color)
{
    Xgl_usgn32		i,j;
    Xgl_pt_i2d*         pt_ptr;
    Xgl_usgn32          pt_ptr_step;
    Xgl_color*	        color_ptr;
    Xgl_usgn32          color_ptr_step;
    Xgl_usgn32*		flag_ptr;
    Xgl_usgn32		flag_ptr_step;
    Xgl_usgn32		src_pixel;
    Xgl_usgn32		has_color;
    Xgl_usgn32		has_flag;
    XglLevel*		level = pd->getCurrentLevel();
    Xgli_point_list*    pl = level->getPointLists();
    Xgl_usgn32          n_pl = level->getNumPointLists();

    syncClipMask();
    
    // Pt type is the same for all the pt lists
    
    has_flag = pl->pt_type & XGL__FLG ;
    has_color = pl->pt_type & XGL__CLR ;
    
    if (!has_color)
	    (*colorMapper)(cmap,
                (Xgl_color*)color, &src_pixel, deviceDoPixelMapping);
	    
    for (i =0; i < n_pl; i++, pl++) {
	pt_ptr = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
	pt_ptr_step = pl->geom_ptr.step_size;
	
	if (has_flag) {
	    flag_ptr = (Xgl_usgn32*) pl->flag_ptr.base_ptr;
    	    flag_ptr_step = pl->flag_ptr.step_size;
	}

	if (has_color) {
	    color_ptr = (Xgl_color*) pl->color_ptr.base_ptr;
    	    color_ptr_step = pl->color_ptr.step_size;
	}

	for (j = 0; j < pl->current_num_points; j++) {
	    if ((!has_flag) ||
		((has_flag) && (*flag_ptr & XGL_DRAW_EDGE))) {

		if (has_color) {
		    (*colorMapper)(cmap,
                        color_ptr, &src_pixel, deviceDoPixelMapping);
		}

		drawPixel(pt_ptr->x, pt_ptr->y, src_pixel);
	    }
	    XGLI_INCR(pt_ptr, Xgl_pt_i2d*, pt_ptr_step);
	    if (has_flag)
		XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_ptr_step);
	    if (has_color)
		XGLI_INCR(color_ptr, Xgl_color*, color_ptr_step);
	}
    }
}
			     
Xgl_usgn32
XglRefDpCtx2d::li3Vector(const Xgli_vector_2d*	vec,
			    const Xgl_color*		color)
{
    XglAxis	axis;
    Xgl_sgn32	incrX;
    Xgl_sgn32	incrY;
    Xgl_sgn32	d; 
    Xgl_sgn32	incrMajor;
    Xgl_sgn32	incrMinor;
    Xgl_sgn32	len;
    Xgl_sgn32	adx, ady;

    syncClipMask();
    
    if (vec->p1->x == vec->p2->x ) {
	incrX = 0;
	axis = Y_AXIS;
	len = vec->p2->y - vec->p1->y;
	if (len < 0) {
	    len = -len;
	    incrY = -1;
	}
	else {
	    incrY = 1;
	}
	len++;
	d = -1;
	incrMajor = 0;
	incrMinor = 0;
    }
    else if (vec->p1->y == vec->p2->y ) {
	incrY = 0;
	axis = X_AXIS;
	len = vec->p2->x - vec->p1->x;
	if (len < 0) {
	    len = -len;
	    incrX = -1;
	}
	else {
	    incrX = 1;
	}
	len++;
	d = -1;
	incrMajor = 0;
	incrMinor = 0;
    }
    else {
	incrX = 1;
	adx = vec->p2->x - vec->p1->x;
	if (adx < 0) {
	    incrX = -1;
	    adx = -adx;
	}

	incrY = 1;
	ady = vec->p2->y - vec->p1->y;
	if (ady < 0) {
	    incrY = -1;
	    ady = -ady;
	}
	if (adx > ady) {
	    axis = X_AXIS;
	    incrMajor = ady << 1;
	    incrMinor = incrMajor - (adx << 1);
	    d = incrMajor - adx;
	    len = adx + 1;
	}
	else {
	    axis = Y_AXIS;
	    incrMajor = adx << 1;
	    incrMinor = incrMajor - (ady << 1);
	    d = incrMajor - ady;
	    len = ady + 1;
	}
    }

    if (vec->draw_last_pixel) {
	if (len == 0)
	    len = 1;
    }
    else {
	len--;
    }
    if (len > 0) {
	if (vecCtrl.line_style_info.line_style != XGL_LINE_SOLID)
	    lpatProcessor.advanceToOffset(vec->pat_offset);
	
	vectorScanConvert(axis, incrX, incrY, d, incrMajor, incrMinor,
			  vec->p1->x,
			  vec->p1->y,
			  len, color);
    }
    
    return len;
}


void
XglRefDpCtx2d::vectorScanConvert(XglAxis	axis,
				    Xgl_sgn32	incrX,
				    Xgl_sgn32	incrY,
				    Xgl_sgn32	d, 
				    Xgl_sgn32	incrMajor,
				    Xgl_sgn32	incrMinor,
				    Xgl_sgn32	x1,
				    Xgl_sgn32	y1,
				    Xgl_usgn32	len,
				    const Xgl_color*	color)
{
    Xgl_usgn32	src_pixel;
    Xgl_usgn32	alt_src_pixel;
	 
    (*colorMapper)(cmap,
        (Xgl_color*)color, &src_pixel, deviceDoPixelMapping);
    
    if (vecCtrl.line_style_info.line_style == XGL_LINE_ALT_PATTERNED)
	(*colorMapper)(cmap,
            (Xgl_color*)vecCtrl.line_style_info.alt_color,
            &alt_src_pixel,
            deviceDoPixelMapping);
    
    if (axis == X_AXIS) {
	while(len--) {
	    if (vecCtrl.line_style_info.line_style == XGL_LINE_SOLID)
		    drawPixel(x1, y1, src_pixel);
	    else {
		if (lpatProcessor.isCurrentPixelVisible())
		    drawPixel(x1, y1, src_pixel);
		else if (vecCtrl.line_style_info.line_style ==
			 XGL_LINE_ALT_PATTERNED)
		    drawPixel(x1, y1, alt_src_pixel);
	    }
	    x1 += incrX;
	    if (d >= 0) {
		d += incrMinor;
		y1 += incrY;
	    }
	    else {
		d += incrMajor;
	    }
	}
    }
    else { /* Y_AXIS */
	while(len--) {
	    if (vecCtrl.line_style_info.line_style == XGL_LINE_SOLID)
		    drawPixel(x1, y1, src_pixel);
	    else {
		if (lpatProcessor.isCurrentPixelVisible())
		    drawPixel(x1, y1, src_pixel);
		else if (vecCtrl.line_style_info.line_style ==
			 XGL_LINE_ALT_PATTERNED)
		    drawPixel(x1, y1, alt_src_pixel);
	    }
	    y1 += incrY;
	    if (d >= 0) {
		d += incrMinor;
		x1 += incrX;
	    }
	    else {
		d += incrMajor;
	    }
	}
    }
}

void
XglRefDpCtx2d::li3MultiSpan(const Xgli_span_list_2d*	span_list,
			       const Xgl_color*		color)

{
    int			s;	/* current span counter */
    Xgli_span_2d*	span;	/* current span */
    register Xgl_usgn32	x,y;
    register Xgl_sgn32	dx;
    register Xgl_usgn32	num_x;
    Xgl_usgn32		src_pixel;
    Xgl_usgn32		pat_pixel;
    Xgl_color		pat_color;
    Xgl_color		bg_color;
    Xgl_color*		c;
    
    syncClipMask();

    if (color)
	(*colorMapper)(cmap,
            (Xgl_color*)color, &src_pixel, deviceDoPixelMapping);
    
    if (spanCtrl.fill_style_info.fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) {
	bg_color = ctx->getBackgroundColor();
    }

    span = span_list->spans;
    for (s = 0 ; s < span_list->num_spans; s++, span++) {
	num_x = span->num_x;
	y = span->y_start;
	x = span->x_start;
	dx = span->x_delta;

	if (!color)
	    (*colorMapper)(cmap,
                span->color, &src_pixel, deviceDoPixelMapping);
	
	while (num_x-- > 0) {
	    if (doSpanPat) {
		c = doSpanPatFill(x, y,
				  &(spanCtrl.fill_style_info),
				  (Xgl_color*)color,
				  &bg_color,
				  &pat_color);
		if (c) {
		    (*colorMapper)(cmap,
                        (Xgl_color*)c, &pat_pixel, deviceDoPixelMapping);
		    drawPixel(x, y, pat_pixel);
		}
	    }
	    else
		drawPixel(x , y,  src_pixel);
	    x += dx;
	}
    }

}





void
XglRefDpCtx2d::drawPixel(Xgl_usgn32		x,
			    Xgl_usgn32		y,
			    Xgl_usgn32		src_pixel)
{
    Xgl_usgn32		dest_pixel;
    Xgl_usgn32	vis;
    
    if (clipMask && !notClipped)
	vis = clipMask->getValue(x, y);
    else
	vis = 1;

    if (vis) {
	if (doMaskAndRop) {
	    dest_pixel = image->getValue(x,y);
	    src_pixel = (*maskAndRop)(src_pixel, dest_pixel, planeMask);
	}
	image->setValue(x, y, src_pixel);
    }
    
}




void
XglRefDpCtx2d::li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				   const Xgl_pt_i2d*		dest_pos,
				   Xgl_buffer_sel		sel,
				   XglPixRectMem*		buf)
{
    Xgli_cb_color_info		color_info;

    syncClipMask();

    if (sel >= XGL_BUFFER_SEL_DRAW) {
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
XglRefDpCtx2d::li3CopyToDpBuffer(const Xgl_bounds_i2d*		src_rect,
				 const Xgl_pt_i2d*		dest_pos,
				 Xgl_buffer_sel			sel,
				 const XglPixRectMem*		buf)
{
    Xgli_cb_color_info		color_info;
    Xgli_cb_mask_and_rop_info	rop_info;
    Xgli_cb_mask_and_rop_info*	rop_info_ptr;

    syncClipMask();

    if (sel >= XGL_BUFFER_SEL_DRAW) {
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

