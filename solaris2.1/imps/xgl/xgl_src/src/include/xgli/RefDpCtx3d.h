/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_REFDPCTX3D_H
#define _XGLI_REFDPCTX3D_H

#pragma ident	"@(#)RefDpCtx3d.h	1.14	92/10/23 SMI"	/* SOURCE	*/

class XglContext3d;
class XglUpdateTable3d;

#include "xgli/RefDpCtx.h"
#include "xgli/Li3Structs3d.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/UpdateTableMasks3d.h"

class XglRefDpCtx3d : public XglRefDpCtx {
  private:
    typedef struct {
	Xgl_boolean		check_for_screen_door;
	Xgl_boolean		do_blend;
	float			alpha_value;
	// TODO
	//Xgl_blend_eq		blend_eq;
	
    } Ref_control_3d;

    enum SkipPixel {SKIP_NONE, SKIP_FIRST, SKIP_LAST};
    typedef struct {
	Xgl_usgn32		count;
	SkipPixel		skip;
	Xgli_fixed_xy		x;
	Xgli_fixed_xy		y;
	Xgli_fixed_xy		dx_dmajor;
	Xgli_fixed_xy		dy_dmajor;
	Xgli_fixed_z		z;
	Xgli_fixed_z		dz_dmajor;
    
	Xgl_color		c;		/* color */
	Xgl_color		dc_dmajor;
	Xgl_color		alt_c;		/* alt color */
	Xgl_color		alt_dc_dmajor;
    } Vector_span;

    typedef struct {
	int	foo;
    } Ref_data_info;

    XglContext3d* ctx;
    XglPixRect*		zBuffer;
    XglPixRect*		accumBuffer;

    // bits for update table
    Xgl_usgn32		gen_bits;
    void		doUpdate(XglUpdateTable* udTable);
    
    
    Xgli_dot_control_3d		dotCtrl;
    Xgli_vector_control_3d	vecCtrl;
    Xgli_span_control_3d	spanCtrl;

    Xgl_boolean		(*zCompare)(Xgl_usgn32 new_z, Xgl_usgn32 cur_z);
    
    int			drawPixel(const Ref_control_3d*	cntrl,
				  Xgl_usgn32	 		x,
				  Xgl_usgn32			y,
				  Xgl_usgn32			z,
				  const Xgl_color*		color,
				  const Ref_data_info*	data_info);

    void		walkVectorSpan(const Ref_control_3d*, Vector_span*,
				       const Xgl_color*);
    void		li3ShadeUnpatRGBSpans(const Xgli_span_list_3d* span_list);

  public:
    XglRefDpCtx3d(const XglRaster* 	dev,
		  XglContext3d* 	context);
    
    void	setZbufferPixRect(XglPixRect* z) { zBuffer = z; }
    void	setAccumBufferPixRect(XglPixRect* a) { accumBuffer = a; }

    virtual void	generalGroupChanged();

    //
    // This routine checks to see if any state has changed that Ref
    // is interested in and then updates
    // internal properties of this object. It resets the bits it cares about.
    //
    void	checkUpdate(XglUpdateTable* ut)
	{
	    if (device->getCmap() != cmap) {
		cmapChanged();
	    }
	    if (ut->getGeneralGroup() != gen_bits) {
		doUpdate(ut);
	    }
	}

    //
    // Call this if you only want RefDpCtx3d to clear the Z buffer.
    // E.g. Your Dp does most of New Frame, but you want RefCtx3d to
    // clear the Zbuffer.
    //
    //     if (action & XGL_CTX_NEW_FRAME_HLHSR_ACTION)
    //		RefDpCtx3d.clearZBuffer(dcVp);
    //

    void clearZBuffer(const Xgl_bounds_d3d* 	dcViewport);

    //
    // Full implmentation of newframe
    //
    virtual  void li1NewFrame(const Xgl_bounds_d3d* 	dcViewport,
			     Xgl_ctx_new_frame_action 	action,
			     Xgl_color*			bg_color);

    virtual void li1CopyBufferMemToFB(XglContext*		dest_ctx,
				      Xgl_bounds_i2d*		src_rect,
				      Xgl_pt_i2d*		dest_pos,
				      XglRaster*		src_ras);
    //
    // Implementation of LI-3
    //

    //
    // Get()s
    //
    const Xgli_dot_control_3d&		li3GetDotControl() const
	{ return dotCtrl; }
    
    const Xgli_vector_control_3d&	li3GetVectorControl() const
	{ return vecCtrl; }
    
    const Xgli_span_control_3d&		li3GetSpanControl() const
	{ return spanCtrl; }

    //
    // Set()s
    //
    void	li3SetDotControl(const Xgli_dot_control_3d& c)
	{dotCtrl = c; }
    
    void	li3SetVectorControl(const Xgli_vector_control_3d& c);
    
    void	li3SetSpanControl(const Xgli_span_control_3d& c);
    

    //
    // Rendering()s
    //
    void 	li3MultiDot(XglPrimData* 	pd,
			    const Xgl_color*   	color,
			    Xgl_boolean*		picked);    
    Xgl_usgn32	li3Vector(const Xgli_vector_3d*	vector,
			  const Xgl_color*		color,
			  Xgl_boolean*		picked);

    void	li3MultiSpan(const Xgli_span_list_3d*	span_list,
			     const Xgl_color*		color,
			     Xgl_boolean*		picked);
    
    void 	li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				    const Xgl_pt_i2d*		dest_pos,
				    Xgl_buffer_sel		sel,
				    XglPixRectMem*		buf);

    void	li3CopyToDpBuffer(const Xgl_bounds_i2d*		src_rect,
				  const Xgl_pt_i2d*		dest_pos,
				  Xgl_buffer_sel		sel,
				  const XglPixRectMem*		buf);

};

#endif  /* _XGLI_REFDPCTX3D_H */
