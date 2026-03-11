/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTX2DCG4_H
#define _XGLI_DPCTX2DCG4_H

#pragma ident	"@(#)DpCtx2dCfb.h	1.8	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DpCtx2d.h"
#include "xgli/RefDpCtx2d.h"


class XglDpDevCfb;
class XglContext2d;
class XglDrawable;

class XglDpCtx2dCfb : public XglDpCtx2d {
  private:
    XglRefDpCtx2d	refDpCtx;
    XglDpDevCfb*	dpDev;
    XglDrawable*	dr;

    int			setUpLock();
    
  public:
    XglDpCtx2dCfb(XglDpDevCfb* dD, XglContext2d* c);
    ~XglDpCtx2dCfb();

    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
//    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
                               Xgl_usgn32 count, Xgl_color* colors);

    
    virtual void li3MultiDot(const XglPrimData* 	pd,
			     const Xgl_color*   	color);
    
    virtual const Xgli_vector_control_2d&	li3GetVectorControl() const;
    virtual void  li3SetVectorControl(const Xgli_vector_control_2d&);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_2d*	vector,
				 const Xgl_color*	color);


    virtual const Xgli_span_control_2d&		li3GetSpanControl() const;
    virtual void  li3SetSpanControl(const Xgli_span_control_2d&);
    virtual void li3MultiSpan(const Xgli_span_list_2d*	span_list,
			      const Xgl_color* 		color);

    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				   const Xgl_pt_i2d*		dest_pos,
				   Xgl_buffer_sel		sel,
				   const XglPixRectMem*		buf);

    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				     const Xgl_pt_i2d*		dest_pos,
				     Xgl_buffer_sel		sel,
				     XglPixRectMem*		buf);


};	

#endif  /* _XGLI_DPCTX2DCG4_H */
