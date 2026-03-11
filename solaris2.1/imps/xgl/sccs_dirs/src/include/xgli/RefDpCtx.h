/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_REFDPCTX_H
#define _XGLI_REFDPCTX_H

#pragma ident	"@(#)RefDpCtx.h	1.14	92/10/23 SMI"	/* SOURCE	*/

class XglDevice;
class XglCmap;
class XglContext;
class XglRaster;

#include "xgl/xgl.h"
#include "xgli/PrimData.h"
#include "xgli/Drawable.h"
#include "xgli/Raster.h"
#include "xgli/PixRectMemAssigned.h"
#include "xgli/Li3Structs.h"

///
/// Utility class to help process line pattern info
//
enum XglLinePatternDirection {XGL_LPAT_FORWARD, XGL_LPAT_BACKWARD};

class  XglLinePatternProcessor {
  public:

    
  private:
    Xgl_sgn32		seg;		// current pattern segment
    Xgl_usgn32		segCount;	// # of pixels left in this segment
    Xgl_boolean		isVis;		// True if segment is an ON segment
    Xgl_sgn32		totalSeg;	// # of segments in pattern;
    const float*	pattern;	// pattern array
    XglLinePatternDirection	direction;	// direction to move along pattern

    void		init();		// intialize
    
  public:
    XglLinePatternProcessor::XglLinePatternProcessor();
    void		setPatternInfo(const float* 	patArray,
				       Xgl_usgn32	sizeOfPat);
    Xgl_boolean		isCurrentPixelVisible();
    void		advanceToOffset(Xgl_usgn32 	offset);
    void		setDirection(XglLinePatternDirection d);
};

    
// 
// Reference DpCtx implementation: simple LI1 functions and LI3 functions
//

class XglRefDpCtx {
  protected:    
    const XglRaster*    device;
    Xgl_boolean		deviceDoPixelMapping;
    Xgl_color_type	apiColorType;
    Xgl_color_type	deviceColorType;
	
    XglPixRect*		image;
    XglPixRectMem*	clipMask;
    Xgl_boolean		notClipped;		/* True if not window clipped:
						   all pixels are visible
						 */
     
    
    Xgl_boolean		doMaskAndRop;	// controls if the plane mask and rop are applied
    
    Xgl_usgn32		(*maskAndRop)(Xgl_usgn32 src,
				      Xgl_usgn32 dest,
				      Xgl_usgn32 pmask);

    XglCmap*		cmap;
    void		(*colorMapper)(Xgl_cmap 	cmap,
				       Xgl_color*	inColor,
				       Xgl_usgn32*	outPixel,
                                       Xgl_boolean);
    Xgl_usgn32		planeMask;
    
    XglLinePatternProcessor	lpatProcessor; // keeps state for line patterns

    XglPixRectMemAssigned	spanPatPr;

  protected:
    Xgl_boolean		doSpanPat; // TRUE means do a pattern fill
    
    void	checkSpanFill(Xgli_fill_style_info*  info);
    Xgl_color* 	doSpanPatFill(Xgl_usgn32			x,
			      Xgl_usgn32			y,
			      Xgli_fill_style_info*  		info,
			      Xgl_color*			fg_color,
			      Xgl_color*			bg_color,
			      Xgl_color*			pat_color);
    
    
  public:

    // Users for RefDpCtx will need to call:
    //		setImagePixRect
    //		setClipMaskPixRect (for window rasters)
    //
    // 3d version will need to set the Zbuffer PixRect; see RefDpCtx3d.h
    //
    
    XglRefDpCtx(const XglRaster*  dev);


    // The pointers to the Image and Clip Mask PixRects 
    // don't need to change when the window changes size or location.
    // But the contents of these PixRects need to be updated (by the
    // user of XglRef) to match the new window characteristics.
    //
    void	setImagePixRect(XglPixRect* i)   /* usually, this is only
						    called once; but if the
						    device is multi buffering
						    this method would be used
						    to change which buffer
						    is being rendered to.
						   */
	{image = i;}
    
    
    void	setClipMaskPixRect(XglPixRectMem* c,
				   Xgl_boolean no_need_to_clip)
                                                   /* This needs to be called
						      for Window Raster Devices.
						      The default is no clip list
						      and draw to the whole
						      image PixRect. This is OK
						      for Memory Rasters.

						      The no_need_to_clip flag should
						      be TRUE if the whole image
						      PixRect is exposed (i.e. 1
						      clip rect which is the whole
						      window...).
						      */
	{ clipMask = c; notClipped = no_need_to_clip;}

    void	syncClipMask()
	{
	    XglDrawable* dr = device->getDrawable();
	    setClipMaskPixRect(dr->getMergeClipMask(),
			       dr->windowIsFullyExposed());
	}

    // When the context changes, the update table is modified. The RefDp object
    // needs to be told of these changes to the context. There are two ways to do this
    //
    //	1) Call checkUpdate (see RefDpCtx[32]d.h] This has the side effect of
    //     modifying the update table (i.e. reseting the bits) . This may not be what 
    //     you want...
    //
    //  2) Call generalGroupChanged or cmapChanged. Call these functions when, in your
    //     Dp code, you notice that the general update group changes or the Device's
    //     color map object changes.
    //

    virtual void	cmapChanged();
    virtual void	generalGroupChanged() = 0;

    // Call this function to control if RefDpCtx does the 
    // plane mask and rop. Some devices, like Xlib,  can do this
    // more efficiently than RefDpCtx.
    //
    virtual void	SetDoMaskAndRop(Xgl_boolean);

    //
    // The following functions implement parts of the the Li inteface
    //
    
    void li1NewFrame(const Xgl_bounds_d2d* 		dcViewport,
			   Xgl_ctx_new_frame_action 	action,
			   Xgl_color*			bg_color);

    virtual void li1SetPixel(Xgl_pt_i2d* pt, Xgl_color* color);
    
    virtual Xgl_boolean	li1GetPixel(Xgl_pt_i2d* pt, Xgl_color* color);

    virtual void li1SetMultiPixel(Xgl_sgn32	count,
				  Xgl_pt_i2d* 	pt,
				  Xgl_color* 	color);

    virtual void li1SetPixelRow(Xgl_sgn32 stcol,
				Xgl_sgn32 row,
				Xgl_sgn32 count,
				Xgl_color* color);
    
    virtual void li1CopyBufferMemToFB(XglContext*		dest_ctx,
				      Xgl_bounds_i2d*		src_rect,
				      Xgl_pt_i2d*		dest_pos,
				      XglRaster*		src_ras);

};


#endif  /* _XGLI_REFDPCTX_H */
