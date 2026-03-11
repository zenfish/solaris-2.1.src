/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)RefDpCtx.cc 1.14     92/10/23 SMI"        /* SOURCE       */

#include "xgli/RefDpCtx.h"
#include "xgli/utils.h"
#include "xgli/Device.h"
#include "xgli/Cmap.h"
#include "xgli/PixRect.h"
#include "xgli/Drawable.h"
#include "xgli/RasterMem.h"
#include "xgli/CmapDrawable.h"
#include "xgli/Raster.h"
#include "xgli/Context.h"
#include "xgli/CopyBuffer.h"


XglRefDpCtx::XglRefDpCtx(const XglRaster*	dev)
{
    device = dev;
    deviceDoPixelMapping = dev->getDoPixelMapping();
    apiColorType = dev->getColorType();
    deviceColorType = dev->getRealColorType();
    
    image = NULL;
    /* clipping defaults are setup for Memory Raster */
    clipMask = NULL;
    notClipped = TRUE;
    doMaskAndRop = TRUE;
    doSpanPat = FALSE;
}


void
XglRefDpCtx::cmapChanged()
{
    cmap = device->getCmap();
    colorMapper	= cmap->getColorMapper();
}


void
XglRefDpCtx::SetDoMaskAndRop(Xgl_boolean b)
{
    doMaskAndRop = b;
}



void	XglRefDpCtx::li1NewFrame(const Xgl_bounds_d2d* 		dcViewport,
				 Xgl_ctx_new_frame_action 	action,
				 Xgl_color*			bgColor)
{

    XglDrawable* drawable = device->getDrawable();
    Xgl_usgn32 width = drawable->getWindowWidth();
    Xgl_usgn32 height = drawable->getWindowHeight();
    Xgl_bounds_d2d clipViewport;

    syncClipMask();
    
    clipViewport.xmin = dcViewport-> xmin;
    clipViewport.ymin = dcViewport-> ymin;
    clipViewport.xmax = min(dcViewport->xmax, width);
    clipViewport.ymax = min(dcViewport->ymax, height);

    if (action & XGL_CTX_NEW_FRAME_CLEAR) {
	Xgl_usgn32		src_pixel;
	Xgl_usgn32		dest_pixel;
	register Xgl_usgn32	x,y;
	Xgl_usgn32		vis;
	Xgl_usgn32              nf_plane_mask = planeMask;

        (*colorMapper)(cmap, bgColor, &src_pixel, deviceDoPixelMapping);
        if (deviceColorType == XGL_COLOR_INDEX) {
            Xgl_usgn32 cmap_size = cmap->getColorTableSize();
            nf_plane_mask |= ~(cmap_size -1);
        }
        
	for (y = clipViewport.ymin; y <= clipViewport.ymax; y++) {
	    for (x = clipViewport.xmin; x <= clipViewport.xmax; x++) {
		
		if (clipMask && !notClipped)
		    vis = clipMask->getValue(x, y);
		else
		    vis = 1;
		
		if (vis) {
		    dest_pixel = image->getValue(x,y);

		    src_pixel = ((src_pixel & nf_plane_mask) |
				 (dest_pixel & ~nf_plane_mask));
		    image->setValue(x,y, src_pixel);
		}
	    }
	}
    }
}

Xgl_boolean	XglRefDpCtx::li1GetPixel(Xgl_pt_i2d* pt, Xgl_color* color)
{
    Xgl_usgn32	vis;

    syncClipMask();

    if (clipMask && !notClipped)
	vis = clipMask->getValue(pt->x, pt->y);
    else
	vis = 1;

    if (vis) {
	Xgl_usgn32	dest_pixel;
	
	dest_pixel = image->getValue(pt->x, pt->y);	
	cmap->getInverseColorMapper()(cmap,
            color, &dest_pixel, deviceDoPixelMapping);
    }
    return (!((Xgl_boolean)vis));
}


void	XglRefDpCtx::li1SetPixel(Xgl_pt_i2d* pt, Xgl_color* color)
{
    Xgl_usgn32		src_pixel;
    Xgl_usgn32		dest_pixel;
    Xgl_usgn32		vis;
    
    syncClipMask();
    if (clipMask && !notClipped)
	vis = clipMask->getValue(pt->x, pt->y);
    else
	vis = 1;
		
    if (vis) {
	(*colorMapper)(cmap, color, &src_pixel, deviceDoPixelMapping);

	if (doMaskAndRop) {
	    dest_pixel = image->getValue(pt->x, pt->y);
	    src_pixel = (*maskAndRop)(src_pixel, dest_pixel, planeMask);
	}
	image->setValue(pt->x, pt->y, src_pixel);
    }
}

    

    
void	XglRefDpCtx::li1SetMultiPixel(Xgl_sgn32		count,
				      Xgl_pt_i2d* 	pt,
				      Xgl_color* 	color)
{
    register Xgl_usgn32		i;

    syncClipMask();
    for (i = 0; i < count; i++, pt++, color++) {
	li1SetPixel(pt, color);
    }
}

void	XglRefDpCtx::li1SetPixelRow(Xgl_sgn32 stcol,
				    Xgl_sgn32 row,
				    Xgl_sgn32 count,
				    Xgl_color* color)
{
    register Xgl_usgn32	i;
    Xgl_pt_i2d		pt;

    syncClipMask();
    pt.y = row;
    pt.x = stcol;
    for (i = 0; i < count; i++, color++) {
	li1SetPixel(&pt, color);
	pt.x++;
    }
}



void	XglRefDpCtx::li1CopyBufferMemToFB(XglContext*		dest_ctx,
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
	return;

    }
    else if (src_mem_ras->getSourceBuffer() == XGL_BUFFER_SEL_ACCUM) {
	return;
	
    }
    else if ((src_mem_ras->getSourceBuffer() >= XGL_BUFFER_SEL_DRAW) &&
	     (RENDER_BUFFER_IS_IMAGE(dest_ctx->getRenderBuffer()))) {

	XglRasterMem*			stipple_ras;
	Xgli_cb_color_info		color_info;
	Xgli_cb_mask_and_rop_info	rop_info;
	Xgli_cb_mask_and_rop_info*	rop_info_ptr;
	Xgli_cb_fill_info		fill_info;
	Xgli_cb_fill_info*		fill_info_ptr;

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

	color_info.src_cmap = src_mem_ras->getCmap();
	color_info.src_color_type = src_mem_ras->getColorType();
	color_info.src_do_pixel_mapping = src_mem_ras->getDoPixelMapping();

	if (dest_ctx->getRasterFillStyle() != XGL_RAS_FILL_COPY) {
	    fill_info.dest_fill_style = dest_ctx->getRasterFillStyle();
	    stipple_ras = dest_ctx->getRasterFpat();
	    if (stipple_ras)
		fill_info.dest_stipple_pr = stipple_ras->getImageBufferPixRect();
	    else
		fill_info.dest_stipple_pr = NULL;
	    fill_info.dest_stipple_pos =
		&(dest_ctx->getRasterFpatPosition());
	    fill_info.dest_stipple_color =
		&(dest_ctx->getRasterStippleColor());
	
	    fill_info_ptr = &fill_info;
	}
	else
	    fill_info_ptr = NULL;

	src_pr = src_mem_ras->getImageBufferPixRect();
	
	(void)XgliUtCopyBuffer(image,
			       &adjusted_pos,
			       &(dest_ctx->getSurfFrontColor()),
			       &(dest_ctx->getBackgroundColor()),
			       (notClipped ? NULL : clipMask),
			       src_pr,
			       &adjusted_rect,
			       NULL,
			       &color_info, rop_info_ptr, fill_info_ptr);
    }
    
}


// Line Pattern Processor implementation
XglLinePatternProcessor::XglLinePatternProcessor()
{
    direction = XGL_LPAT_FORWARD;
}

void
XglLinePatternProcessor::init()
{
    seg = 0;
    segCount = (Xgl_usgn32) pattern[seg];
    isVis = TRUE;
    direction = XGL_LPAT_FORWARD;
}

void
XglLinePatternProcessor::setDirection(XglLinePatternDirection d)
{
    if (direction == d)
	return;

    segCount = (Xgl_usgn32)pattern[seg] - segCount;
    direction = d;
}

void
XglLinePatternProcessor::setPatternInfo(const float* 	patArray,
					Xgl_usgn32	sizeOfPat)
{
    pattern = patArray;
    totalSeg = (Xgl_sgn32)sizeOfPat;
    init();
}
Xgl_boolean
XglLinePatternProcessor::isCurrentPixelVisible()
{
    register	Xgl_sgn32	c;

    c = 0;
    while (c < totalSeg) {
	if (segCount > 0) {
	    segCount--;
	    return isVis;
	}
	
	if (direction == XGL_LPAT_FORWARD)
	    seg++;
	else
	    seg--;
	
	if (seg >= totalSeg) {
	    init();
	}
	else if (seg < 0) {
	    seg = totalSeg - 1;
	    segCount = (Xgl_usgn32) pattern[seg];
	    // odd number of segments means last segment is visible;
	    isVis = (totalSeg & 0x1) == 1;
	}
	else {
	    segCount  = (Xgl_usgn32) pattern[seg];
	    isVis = !isVis;
	}
	c++;
    }
    // if we get here, it means the pattern is all zeros...
    return FALSE;
}

void
XglLinePatternProcessor::advanceToOffset(Xgl_usgn32 	offset)
{
    init();
    if (offset == 0)
	return;
    while (offset--) {
	(void)isCurrentPixelVisible();
    }
}

void
XglRefDpCtx::checkSpanFill(Xgli_fill_style_info*  info)
{
    if ((info->fill_style == XGL_SURF_FILL_SOLID) ||
	(info->fill_style == XGL_SURF_FILL_HOLLOW)) {
	doSpanPat = FALSE;
    }
    else if ((info->fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) ||
	     (info->fill_style == XGL_SURF_FILL_STIPPLE) ||
	     (info->fill_style == XGL_SURF_FILL_PATTERN)) {
	XglPixRectMem* 	pr;
	pr = info->fill_raster->getImageBufferPixRect();
	spanPatPr.reassign(pr->getMemoryAddress(0,0),
			   pr->getWidth(),
			   pr->getHeight(),
			   pr->getDepth(),
			   pr->getLineBytes());
			   
	doSpanPat = TRUE;
	// verify depths of pattern
	// TODO should we generate errors?
	if (info->fill_style == XGL_SURF_FILL_PATTERN) {
	    if ((device->getRealColorType() == XGL_COLOR_RGB) &&
		(spanPatPr.getDepth() != 32))
		doSpanPat = FALSE;
	    else if ((device->getRealColorType() == XGL_COLOR_INDEX) &&
	    	     (spanPatPr.getDepth() != 8))
		doSpanPat = FALSE;
	}
	else {
	    if (spanPatPr.getDepth() != 1)
		doSpanPat = FALSE;
	}
	if (doSpanPat) {
	    spanPatPr.setWrapOriginX(info->offset.x);
	    spanPatPr.setWrapOriginY(info->offset.y);
	}
    }
}



Xgl_color*
XglRefDpCtx::doSpanPatFill(Xgl_usgn32			x,
			   Xgl_usgn32			y,
			   Xgli_fill_style_info*  	info,
			   Xgl_color*			fg_color,
			   Xgl_color*			bg_color,
			   Xgl_color*			pat_color)
{
    Xgl_usgn32	pat_pixel;
    
    if (!doSpanPat) {
	return fg_color;
    }
    else {
	pat_pixel = spanPatPr.getWrappedValue(x,y);
	
	if (info->fill_style == XGL_SURF_FILL_PATTERN) {
	    if (device->getRealColorType() == XGL_COLOR_RGB) {
		pat_color->rgb.r = ((float)(pat_pixel         & 0xff)) / 255.0;
		pat_color->rgb.g = ((float)((pat_pixel >>  8) & 0xff)) / 255.0;
		pat_color->rgb.b = ((float)((pat_pixel >> 16) & 0xff)) / 255.0;
	    }
	    else { /* index color */
		pat_color->index = pat_pixel;
	    }
	    return pat_color;
	}
	else { /* stipple pattern */
	    if (pat_pixel == 1)
		return fg_color;
	    else if (info->fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE)
		return bg_color;
	    else
		return NULL;
	}
    }
}
