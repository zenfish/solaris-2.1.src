/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTX3DMEM_H
#define _XGLI_DPCTX3DMEM_H

#pragma ident	"@(#)DpCtx3dMem.h	1.7	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DpCtx3d.h"
#include "xgli/RefDpCtx3d.h"
#include "xgli/Drawable.h"


class XglDpDevMem;
class XglContext3d;


class XglDpCtx3dMem : public XglDpCtx3d {
  private:
    XglRefDpCtx3d	refDpCtx;
    XglDpDevMem*	dpDev;
    XglDrawable*	dr;
    
    int			setUpLock();
    
  public:
    XglDpCtx3dMem(XglDpDevMem* dD, XglContext3d* c);
    ~XglDpCtx3dMem();
    
    //    Raster Operations
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
//   virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
                               Xgl_usgn32 count, Xgl_color* colors);

    // LI3 only defined here; not inherited from PipeCtx
    virtual void li3MultiDot(const XglPrimData* 	pd,
			     const Xgl_color*   	color,
			     Xgl_boolean*	picked);
    
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_3d*	vector,
				 const Xgl_color*	color,
				 Xgl_boolean*		picked);

    virtual void li3MultiSpan(const Xgli_span_list_3d*	span_list,
			      const Xgl_color*		color,
			      Xgl_boolean*		picked);

    virtual const Xgli_dot_control_3d&		li3GetDotControl() const;
    virtual const Xgli_vector_control_3d&	li3GetVectorControl() const;
    virtual const Xgli_span_control_3d&		li3GetSpanControl() const;
    virtual void li3SetDotControl(const Xgli_dot_control_3d&);
    virtual void li3SetVectorControl(const Xgli_vector_control_3d&);
    virtual void li3SetSpanControl(const Xgli_span_control_3d&);

    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				   const Xgl_pt_i2d*		dest_pos,
				   Xgl_buffer_sel		sel,
				   const XglPixRectMem*		buf);

    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				     const Xgl_pt_i2d*		dest_pos,
				     Xgl_buffer_sel		sel,
				     XglPixRectMem*		buf);


};

#endif  /* _XGLI_DPCTX3DMEM_H */
