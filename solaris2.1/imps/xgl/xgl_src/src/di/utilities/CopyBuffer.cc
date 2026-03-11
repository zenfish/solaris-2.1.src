
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)CopyBuffer.cc 1.11     92/10/23 SMI"        /* SOURCE       */

#include <stdio.h>
#include <math.h>
#include "xgl/xgl.h"
#include "xgli/utils.h"
#include "xgli/PixRectMem.h"
#include "xgli/Cmap.h"
#include "xgli/Raster.h"
#include "xgli/RasterMem.h"
#include "xgli/Context.h"
#include "xgli/Drawable.h"
#include "xgli/CopyBuffer.h"


//
// Compute the adjusted rect based upon
// the device sizes and pos.
//
// Return 0 if too small; 1 if OK.

int
XgliUtAdjustRectPos(XglRaster*		src_dev,
		    Xgl_bounds_i2d*	src_rect,
		    Xgl_bounds_i2d*	adj_src_rect,
		    XglRaster*		dest_dev,
		    Xgl_pt_i2d* 	dest_pos,
		    Xgl_pt_i2d*		adj_dest_pos)
{
    Xgl_sgn32	xoff, yoff; //offset to get from min to max border
    
    //find source rectangle boundaries (find src rect width, height)

    if(src_rect) { //source rectangle not null

	//TODO: handle these cases?
	if((src_rect->xmin < 0) || //reject any negative coordinates
	   (src_rect->xmax < 0) ||
	   (src_rect->ymin < 0) ||
	   (src_rect->ymax < 0) ||
	   (src_rect->xmin > src_rect->xmax) || //reject inverted rect
	   (src_rect->ymin > src_rect->ymax))
	    return 0; //reject bad src rect
	   
	xoff = src_rect->xmax - src_rect->xmin;
	yoff = src_rect->ymax - src_rect->ymin;

	adj_src_rect->xmin = src_rect->xmin; //initial value for new rect
	adj_src_rect->xmax = src_rect->xmax;
	adj_src_rect->ymin = src_rect->ymin;
	adj_src_rect->ymax = src_rect->ymax;
    } else { //source rectangle *is* null; use source pixrect boundaries
	xoff = src_dev->getWidth() - 1;
	yoff = src_dev->getHeight() - 1;

	adj_src_rect->xmin = 0; //initial value for new rect
	adj_src_rect->xmax = xoff;
	adj_src_rect->ymin = 0;
	adj_src_rect->ymax = yoff;
    }

    //clip src rect to destination device boundaries

    if(dest_pos) { //destination position not null
	if((dest_pos->x > dest_dev->getWidth() - 1) ||
	   (dest_pos->y > dest_dev->getHeight() - 1))
	    return 0; //destination position is off screen (x, y too big)

	adj_src_rect->xmin -= XGLI_MIN(dest_pos->x, 0);
	adj_src_rect->ymin -= XGLI_MIN(dest_pos->y, 0);

	adj_src_rect->xmax -= (XGLI_MAX((dest_pos->x + xoff), 
					(dest_dev->getWidth() - 1)) -
			       dest_dev->getWidth() + 1);

	adj_src_rect->ymax -= (XGLI_MAX((dest_pos->y + yoff),
					(dest_dev->getHeight() - 1)) -
			       dest_dev->getHeight() + 1);
	adj_dest_pos->x = XGLI_MAX(dest_pos->x, 0); //compensate for < 0
	adj_dest_pos->y = XGLI_MAX(dest_pos->y, 0); //x or y
    } else { //destination position *is* null, clip to destination pixrect
	adj_src_rect->xmax = XGLI_MIN(adj_src_rect->xmax, 
				      (dest_dev->getWidth() - 1));
	adj_src_rect->ymax = XGLI_MIN(adj_src_rect->ymax, 
				      (dest_dev->getHeight() - 1));

	adj_dest_pos->x = 0; //default source position
	adj_dest_pos->y = 0;
    }

    //now, clip source rect to source boundaries

    adj_src_rect->xmin = XGLI_MAX(adj_src_rect->xmin, 0);
    adj_src_rect->ymin = XGLI_MAX(adj_src_rect->ymin, 0);

    adj_src_rect->xmax = XGLI_MIN(adj_src_rect->xmax, 
				  (src_dev->getWidth() - 1));
    adj_src_rect->ymax = XGLI_MIN(adj_src_rect->ymax, 
				  (src_dev->getHeight() - 1));

    //now see if there is anything left after clipping

    if((adj_src_rect->xmin >= adj_src_rect->xmax) ||
       (adj_src_rect->ymin >= adj_src_rect->ymax))
	return 0; //one or both of the rect dimensions is zero or less; reject

    return 1; //useable clipped rectangle is in adj_src_rect
}
		    


//
// Assumes the src device is locked
//
int
XgliUtFbToMemCopyBuffer(XglContext* dest_ctx,	// context associated
			                        // with dst mem_ras
			Xgl_bounds_i2d* rect,	// Rectangle
			Xgl_pt_i2d* 	pos,	// Position
			XglRaster*	src_ras,
			XglPixRect*	src_image_pr, 
			XglPixRect*	src_zbuffer_pr, 
			XglPixRectMem*  src_clip_mask)
{	
    Xgl_usgn32		(*dest_mask_and_rop)(Xgl_usgn32 src,
					     Xgl_usgn32 dest,
					     Xgl_usgn32 pmask) ;
    Xgl_bounds_i2d		adjusted_rect ;
    Xgl_pt_i2d			adjusted_pos;
    XglRasterMem*		dest_mem_ras;
    XglPixRectMem*		dest_pr;
    int				status;

    dest_mem_ras = (XglRasterMem*)dest_ctx->getDevice() ;
    
    if( dest_mem_ras->getObjType() != XGL_MEM_RAS )
	return 0 ;

    
    status = XgliUtAdjustRectPos(src_ras, rect, &adjusted_rect,
				 dest_mem_ras, pos, &adjusted_pos);
    if (status == 0)
	return 0;
    
    if (src_ras->getSourceBuffer() == XGL_BUFFER_SEL_Z) {
	if (dest_ctx->getRenderBuffer() != XGL_RENDER_Z_BUFFER)
	    // incompatible operation
	    return 0;

	dest_pr = dest_mem_ras->getZBufferPixRect();
	(void) XgliUtCopyBuffer(dest_pr,
				pos, NULL, NULL,
			        dest_mem_ras->getDrawable()->getMergeClipMask(),
				src_zbuffer_pr,
				&adjusted_rect, src_clip_mask,
				NULL, NULL, NULL);
	
    }
    else if ((src_ras->getSourceBuffer() >= XGL_BUFFER_SEL_DRAW) &&
	     (RENDER_BUFFER_IS_IMAGE(dest_ctx->getRenderBuffer()))) {

	XglRasterMem*			stipple_ras;
	Xgli_cb_color_info		color_info;
	Xgli_cb_mask_and_rop_info	rop_info;
	Xgli_cb_fill_info		fill_info;
	Xgli_cb_fill_info*		fill_info_ptr;
	
	XgliUtGetMaskAndRopFunc(dest_ctx->getRop(), &dest_mask_and_rop) ;
	rop_info.dest_mask_and_rop = dest_mask_and_rop;
	rop_info.dest_plane_mask = dest_ctx->getRealPlaneMask();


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


	color_info.dest_cmap = dest_mem_ras->getCmap();
	color_info.dest_color_type = dest_mem_ras->getColorType();
	color_info.dest_do_pixel_mapping = 1 ; // TODO
    
	color_info.src_cmap = src_ras->getCmap();
	color_info.src_color_type = src_ras->getColorType();
	color_info.src_do_pixel_mapping = 1 ; // TODO

	dest_pr = dest_mem_ras->getImageBufferPixRect();
	status = XgliUtCopyBuffer(dest_pr,
				  pos,
				  &(dest_ctx->getSurfFrontColor()),
				  &(dest_ctx->getBackgroundColor()),
				  dest_mem_ras->getDrawable()->getMergeClipMask(),
				  src_image_pr,
				  &adjusted_rect,
				  src_clip_mask,
				  &color_info,
				  &rop_info,
				  fill_info_ptr);
    }

    return status;
}


enum Color_mapping_type {
    CMAPPING_NONE,
    CMAPPING_NONE_48_BIT,
    CMAPPING_1_BIT_SRC_TO_DEST,
    CMAPPING_SRC_TO_1_BIT_DEST,
    CMAPPING_SRC_INDEX_TO_DEST_INDEX,
    CMAPPING_SRC_INDEX_TO_DEST_RGB,
    CMAPPING_SRC_RGB_TO_DEST_INDEX,
    CMAPPING_SRC_RGB_TO_DEST_RGB,
};



// Return 1 if OK, 0 if an error
int
XgliUtCopyBuffer(XglPixRect*			dest_pr,
		 const Xgl_pt_i2d*		dest_pos,		 
		 const Xgl_color*		dest_fg_color,
		 const Xgl_color*		dest_bg_color,
		 XglPixRectMem*			dest_clip_mask,
		 XglPixRect*			src_pr,
		 const Xgl_bounds_i2d*		src_rect,
		 XglPixRectMem*			src_clip_mask,
		 Xgli_cb_color_info*		color_info,
		 Xgli_cb_mask_and_rop_info*	rop_info,
		 Xgli_cb_fill_info*		fill_info)
		 
{
    Color_mapping_type	color_mapping;
    Xgl_usgn32		src_x, src_y;
    Xgl_usgn32		dest_x, dest_y;
    Xgl_color		src_color;
    Xgl_color		dest_color;
    Xgl_usgn32		src_pixel_value;
    Xgl_usgn32		dest_pixel_value;
    Xgl_usgn32		dest_fg_pixel_value;
    Xgl_usgn32		dest_bg_pixel_value;
    Xgl_usgn32		dest_stipple_pixel_value;
    Xgl_usgn32		dest_max_index;
    XglCmap*		dest_cmap;
    XglCmap*		src_cmap;
    Xgl_color_type	src_color_type;
    Xgl_color_type	dest_color_type;
    void		(*dest_color_mapper)(Xgl_cmap,
					     Xgl_color*,
					     Xgl_usgn32*,
                                             Xgl_boolean);
    void		(*src_inv_color_mapper)(Xgl_cmap,
					        Xgl_color*,
					        Xgl_usgn32*,
                                                Xgl_boolean);
    Xgl_boolean		src_pm; 	/* do pixel mapping */
    Xgl_boolean		dest_pm; 	/* do pixel mapping */
    
    if (color_info) {
	src_cmap =		color_info->src_cmap;
	if (src_cmap) {
	    src_inv_color_mapper =  src_cmap->getInverseColorMapper();
	}
	src_pm = 		color_info->src_do_pixel_mapping;
	src_color_type = 	color_info->src_color_type;

	dest_cmap = 		color_info->dest_cmap;
	if (dest_cmap) {
	    dest_color_mapper =     dest_cmap->getColorMapper();
	}
	dest_pm = 		color_info->dest_do_pixel_mapping;
	dest_color_type =	color_info->dest_color_type;

	if (fill_info && dest_cmap) {
	    if (fill_info->dest_fill_style == XGL_RAS_FILL_OPAQUE_STIPPLE) {
		dest_color_mapper(dest_cmap,
				  (Xgl_color*)fill_info->dest_stipple_color,
				  &dest_stipple_pixel_value, dest_pm);
	    }
	    if ((fill_info->dest_fill_style == XGL_RAS_FILL_OPAQUE_STIPPLE) ||
		(fill_info->dest_fill_style == XGL_RAS_FILL_STIPPLE)) {
		fill_info->dest_stipple_pr->
		    setWrapOriginX(fill_info->dest_stipple_pos->x);
		fill_info->dest_stipple_pr->
		    setWrapOriginY(fill_info->dest_stipple_pos->y);
	    }
	}
    
	if (src_pr->getDepth() == 1) {
	    color_mapping = CMAPPING_1_BIT_SRC_TO_DEST;
	    dest_color_mapper(dest_cmap, (Xgl_color*)dest_fg_color,
			      &dest_fg_pixel_value, dest_pm);
	    dest_color_mapper(dest_cmap, (Xgl_color*)dest_bg_color,
			      &dest_bg_pixel_value, dest_pm);
	}
	else if (dest_pr->getDepth() == 1) {
	    color_mapping = CMAPPING_SRC_TO_1_BIT_DEST;
	    // TODO this is not supported at this time!
	    return 0;
	}
	else if ((src_color_type  == XGL_COLOR_INDEX) &&
	     (dest_color_type == XGL_COLOR_INDEX)) {
	    color_mapping = CMAPPING_SRC_INDEX_TO_DEST_INDEX;
	    dest_max_index = dest_cmap->getColorTableSize() - 1;
	}
	else if ((src_color_type  == XGL_COLOR_INDEX) &&
		 (dest_color_type == XGL_COLOR_RGB))
	    color_mapping = CMAPPING_SRC_INDEX_TO_DEST_RGB;
    
	else if ((src_color_type  == XGL_COLOR_RGB) &&
		 (dest_color_type == XGL_COLOR_INDEX))
	    color_mapping = CMAPPING_SRC_RGB_TO_DEST_INDEX;
    
	else if ((src_color_type  == XGL_COLOR_RGB) &&
		 (dest_color_type == XGL_COLOR_RGB))
	    color_mapping = CMAPPING_SRC_RGB_TO_DEST_RGB;
    } /* end if(color_info) */
    else {
	if ((dest_pr->getDepth() == 48) &&
	    (src_pr->getDepth() == 48))
	    color_mapping = CMAPPING_NONE_48_BIT;
	else
	    color_mapping = CMAPPING_NONE;
    }
    
    for (src_y = src_rect->ymin, dest_y = dest_pos->y;
	 src_y <= src_rect->ymax;
	 src_y++, dest_y++) {
	for (src_x = src_rect->xmin, dest_x = dest_pos->x;
	     src_x <= src_rect->xmax;
	     src_x++, dest_x++) {
	    
	    
	    if ((dest_clip_mask) &&
		(dest_clip_mask->getValue(dest_x, dest_y) == 0))
		continue;
	    
	    if ((src_clip_mask) &&
		(src_clip_mask->getValue(src_x, src_y) == 0))
		continue;

	    if (color_mapping != CMAPPING_NONE_48_BIT)
		src_pixel_value = src_pr->getValue(src_x, src_y);
	    
	    switch (color_mapping) {
	      case CMAPPING_NONE:
		dest_pixel_value = src_pixel_value;
		break;
		
	      case CMAPPING_NONE_48_BIT:
		{
		    Xgli_packed_rgb48	pix_val;
		    
		    src_pr->getValueByPointer(src_x, src_y, &pix_val);
		    dest_pr->setValueByPointer(dest_x, dest_y, &pix_val);
		}
		break;
		
	      case CMAPPING_1_BIT_SRC_TO_DEST:
		if (src_pixel_value == 1)
		    dest_pixel_value = dest_fg_pixel_value;
		else
		    dest_pixel_value = dest_bg_pixel_value;
		break;
		
	      case CMAPPING_SRC_TO_1_BIT_DEST:
		// TODO not implemented; report error;
		break;
		
	      case CMAPPING_SRC_INDEX_TO_DEST_INDEX:
		if (src_cmap)
		    src_inv_color_mapper(src_cmap,
					 &src_color,
					 &src_pixel_value,
                                         src_pm);
		else
		    src_color.index = src_pixel_value;

		if (dest_cmap) {
		    if (src_color.index > dest_max_index)
			src_color.index = dest_max_index;
		
		    dest_color_mapper(dest_cmap,
				      &src_color,
				      &dest_pixel_value,
                                      dest_pm);
		}
		else
		    dest_pixel_value = src_color.index;
		
		break;
		
	      case CMAPPING_SRC_INDEX_TO_DEST_RGB:
		src_inv_color_mapper(src_cmap,
				     &src_color,
				     &src_pixel_value,
                                     src_pm);
		dest_color = src_cmap->getColorTable()[src_color.index];
		
		dest_color_mapper(dest_cmap,
				  &dest_color,
				  &dest_pixel_value,
                                  dest_pm);
		break;
		
	      case CMAPPING_SRC_RGB_TO_DEST_INDEX:
		src_inv_color_mapper(src_cmap,
				     &src_color,
				     &src_pixel_value,
                                     src_pm);
		/*
		  TODO:
		  Are we sure we want to do this? Can't dither because
		  dest_cmap is setup to map index to real color type.
		  */
		/*
		  dest_color.index =
		  find_closest_index_from_rgb(dest_cmap, src_color);
		  */
		dest_color.index = 1; /* a stopgap value */
		dest_color_mapper(dest_cmap,
				  &dest_color,
				  &dest_pixel_value,
                                  dest_pm);		
		break;
		
	      case CMAPPING_SRC_RGB_TO_DEST_RGB:
		if (src_cmap)
		    src_inv_color_mapper(src_cmap,
					 &src_color,
					 &src_pixel_value,
                                         src_pm);
		else {
		    src_color.rgb.r   =
			 (float) ( src_pixel_value        & 0xff) / 255.0;
		    src_color.rgb.g =
			 (float) ((src_pixel_value >> 8)  & 0xff) / 255.0;
		    src_color.rgb.b =
			(float) ((src_pixel_value >> 16) & 0xff) / 255.0;
		}

		if (dest_cmap)
		    dest_color_mapper(dest_cmap,
				      &src_color,
				      &dest_pixel_value,
                                      dest_pm);
		else {
		    dest_pixel_value  =   (Xgl_usgn32)(src_color.rgb.r * 255.0);
		    dest_pixel_value |= (((Xgl_usgn32)(src_color.rgb.g * 255.0)) << 8);
		    dest_pixel_value |= (((Xgl_usgn32)(src_color.rgb.b * 255.0)) << 16);
		}
		break;
	    }

	    if (fill_info) {
		if ((fill_info->dest_fill_style == XGL_RAS_FILL_STIPPLE) ||
		    (fill_info->dest_fill_style == XGL_RAS_FILL_OPAQUE_STIPPLE)) {
		    if (fill_info->dest_stipple_pr->getWrappedValue(dest_x, dest_y) == 0) {
			if (fill_info->dest_fill_style == XGL_RAS_FILL_OPAQUE_STIPPLE)
			    dest_pixel_value = dest_stipple_pixel_value;
			else
			    continue;	/* don't write this pixel */
		    }
		}
	    }
	    if (rop_info) {
		Xgl_usgn32	cur_pixel_value;
		cur_pixel_value = dest_pr->getValue(dest_x, dest_y);
		dest_pixel_value =
		    rop_info->dest_mask_and_rop(dest_pixel_value,
						cur_pixel_value,
						rop_info->dest_plane_mask);
	    }
	    if (color_mapping != CMAPPING_NONE_48_BIT)
		dest_pr->setValue(dest_x, dest_y, dest_pixel_value);
	    
	} /* end foreach x */
    } /* end foreach y */

    return 1;
}
