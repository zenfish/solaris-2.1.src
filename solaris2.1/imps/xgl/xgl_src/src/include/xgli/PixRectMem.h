/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIXRECTMEM_H
#define _XGLI_PIXRECTMEM_H

#pragma ident	"@(#)PixRectMem.h 1.7 92/10/23 SMI"	/* SOURCE */

#include "xgli/PixRect.h"

//
// A class for memory-based Raster Arrays. Given an address
// of a pixel at (X,Y) an application can access other pixels directly.
// Pixels in memory-based Rasters should be packed (all channels of data
// in the pixel value) and contiguous: pixel (X,y) is followed by (X+1,y).
//

class XglPixRectMem : public XglPixRect {

  protected:
    // Subclasses should set these member data;
    Xgl_usgn32	lineBytes;	// distance in bytes from (x,Y) to (x, Y+1)
    void*	baseAddress;	// address of pixel (0,0)
    
    
  public:
    XglPixRectMem();
    
    inline Xgl_usgn32	getLineBytes() const {return lineBytes; }
    
    // Returns the address of the pixel at the (X,Y) location.
    // (0,0) is the baseAddress of the Pix Rect. For 1-bit deep
    // Pix Rects, this should return the byte which includes 
    // the pixel.
    //
    void*		getMemoryAddress(Xgl_usgn32 x, Xgl_usgn32 y) const;
    
    virtual Xgl_usgn32	getValue(Xgl_usgn32 x, Xgl_usgn32 y) const;
    virtual void	setValue(Xgl_usgn32 x, Xgl_usgn32 y, Xgl_usgn32 v);
    
    void getValueByPointer(Xgl_usgn32 x, Xgl_usgn32 y, void* p);
    void setValueByPointer(Xgl_usgn32 x, Xgl_usgn32 y, const void* p);

    // this is a fast fillRectangle() for depths of 32 bits
    // if the depth isn't 32, it falls back to XglPixRect::fillRectangle()
    void	fillRectangle(Xgl_usgn32 xmin,
			      Xgl_usgn32 xmax,
			      Xgl_usgn32 ymin,
			      Xgl_usgn32 ymax,
			      Xgl_usgn32 value);
};


#endif  /* _XGLI_PIXRECTMEM_H */
