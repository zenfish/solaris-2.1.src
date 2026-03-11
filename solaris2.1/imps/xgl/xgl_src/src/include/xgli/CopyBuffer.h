/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_COPYBUFFER_H
#define _XGLI_COPYBUFFER_H

#pragma ident	"@(#)CopyBuffer.h	1.4	92/10/23 SMI"	/* SOURCE	*/

#define RENDER_BUFFER_IS_IMAGE(b) \
    (((b) == XGL_RENDER_DISPLAY_BUFFER) || ((b) == XGL_RENDER_DRAW_BUFFER))



typedef struct {
    // dest or src cmap can be NULL when copying between RGB to RGB or
    // Index to Index. The format of the data which the cmap is assumed to be
    // in the Memory Raster format.
    // dest_cmap is used for stippling, 1-bit -> N-bit.
    //
    XglCmap*		dest_cmap;
    Xgl_color_type	dest_color_type;
    Xgl_boolean		dest_do_pixel_mapping;
    XglCmap*		src_cmap;
    Xgl_color_type	src_color_type;
    Xgl_boolean		src_do_pixel_mapping;
} Xgli_cb_color_info;

typedef struct {
    Xgl_usgn32		(*dest_mask_and_rop)(Xgl_usgn32 src,
					     Xgl_usgn32 dest,
					     Xgl_usgn32 pmask);
    Xgl_usgn32		dest_plane_mask;
} Xgli_cb_mask_and_rop_info;

typedef struct {
    Xgl_raster_fill_style	dest_fill_style;
    XglPixRectMem*		dest_stipple_pr;
    const Xgl_pt_i2d*		dest_stipple_pos;
    const Xgl_color*		dest_stipple_color;
} Xgli_cb_fill_info;


//
// Compute the adjusted rect and pos based upon
// the device sizes.
//
// Return 0 if too small; 1 if OK.

extern int
XgliUtAdjustRectPos(XglRaster*		src_dev,
		    Xgl_bounds_i2d*	src_rect,
		    Xgl_bounds_i2d*	adj_src_rect,
		    XglRaster*		dest_dev,
		    Xgl_pt_i2d* 	dest_pos,
		    Xgl_pt_i2d*		adj_dest_pos);



// Return 1 if OK, 0 if an error
extern int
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
		 Xgli_cb_fill_info*		fill_info);


int
XgliUtFbToMemCopyBuffer(XglContext*   dest_ctx,	// context associated
			                        // with dst mem_ras
			Xgl_bounds_i2d*	rect,	// Rectangle
			Xgl_pt_i2d* 	pos,	// Position
			XglRaster*	src_dev,
			XglPixRect*	src_image_pr, 
			XglPixRect*	src_zbuffer_pr, 
			XglPixRectMem*  src_clip_mask);
		 
		 
#endif  /* _XGLI_COPYBUFFER_H */
