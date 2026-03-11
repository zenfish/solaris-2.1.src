/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_REFDPCTX2D_H
#define _XGLI_REFDPCTX2D_H

#pragma ident	"@(#)RefDpCtx2d.h	1.10	92/10/23 SMI"	/* SOURCE	*/

class XglContext2d;
class XglUpdateTable;

#include "xgli/RefDpCtx.h"
#include "xgli/Li3Structs2d.h"
#include "xgli/UpdateTable.h"
#include "xgli/UpdateTableMasks.h"

typedef enum { X_AXIS, Y_AXIS } XglAxis;

class XglRefDpCtx2d : public XglRefDpCtx {
  private:
    const XglContext2d* 	ctx;
    
    Xgli_vector_control_2d	vecCtrl;
    Xgli_span_control_2d	spanCtrl;

    // Update bits and routine
    Xgl_usgn32			gen_bits;
    void			doUpdate(XglUpdateTable* udTable);

	
    void drawPixel(Xgl_usgn32		x,
		   Xgl_usgn32		y,
		   Xgl_usgn32		src_pixel_value);


    
    void vectorScanConvert(XglAxis	axis,
			   Xgl_sgn32	incrX,
			   Xgl_sgn32	incrY,
			   Xgl_sgn32	d, 
			   Xgl_sgn32	incrMajor,
			   Xgl_sgn32	incrMinor,
			   Xgl_sgn32	x1,
			   Xgl_sgn32	y1,
			   Xgl_usgn32	len,
			   const Xgl_color*	color);
    
  public:
    XglRefDpCtx2d(const XglRaster*	dev,
		  const XglContext2d*	cntx);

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
    // Implementation of LI-3
    //

    //
    // Get()s
    //
    const Xgli_vector_control_2d&	li3GetVectorControl() const
    	{ return vecCtrl; };

    const Xgli_span_control_2d&		li3GetSpanControl() const
	{ return spanCtrl; };

    //
    // Set()s
    //
    void	li3SetVectorControl(const Xgli_vector_control_2d& c);

    void       	li3SetSpanControl(const Xgli_span_control_2d& c);
    

    //
    // Rendering()s
    //
    void 	li3MultiDot(XglPrimData* 	pd,
			    const Xgl_color*   	color);
    
    Xgl_usgn32	li3Vector(const Xgli_vector_2d*	vector,
			  const Xgl_color*		color);
    
    void	li3MultiSpan(const Xgli_span_list_2d*	span_list,
			    const Xgl_color* 		color);

    void 	li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				    const Xgl_pt_i2d*		dest_pos,
				    Xgl_buffer_sel		sel,
				    XglPixRectMem*		buf);

    void	li3CopyToDpBuffer(const Xgl_bounds_i2d*		src_rect,
				  const Xgl_pt_i2d*		dest_pos,
				  Xgl_buffer_sel		sel,
				  const XglPixRectMem*		buf);


};


#endif  /* _XGLI_REFDPCTX2D_H */





