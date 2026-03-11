/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIXRECT_H
#define _XGLI_PIXRECT_H

#pragma ident	"@(#)PixRect.h	1.7	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"

// Structure for a 48-bit pixel

typedef struct {
#ifdef sparc
    Xgl_usgn16		r;
    Xgl_usgn16		g;
    Xgl_usgn16		b;
#else
need to define layout for other CPUs
#endif 
} Xgli_packed_rgb48;

typedef Xgli_packed_rgb48 Xgli_usgn48;


//
// Abstract class definition for a PixRect, which is a rectangular
// array of "pixels" whose values are unsigned and upto 32-bits in depth.
//
// Allowable depths are: 1, 8, 16, 32 and 48 bits.
//

class XglPixRect {
  private:
    // "wrapping" allows application to specify (X,Y) past the
    // size of the PixRect and have the wrap around into valid
    // locations in the PixRect
    Xgl_usgn32		wrapOriginX, wrapOriginY;

   

  protected:
    // Subclasses should set these member data to the correct values.
    Xgl_usgn32		width, height;	// dimensions of Raster in pixels 
    Xgl_usgn32		depth;		// depth in bits per pixel
    Xgl_boolean		isMemoryFlag;	// TRUE if pixels are accessible
                                        // as memory
    

  public:
    XglPixRect();
    ~XglPixRect();
    
    inline Xgl_usgn32	getWidth() const {return width;}
    
    inline Xgl_usgn32	getHeight() const {return height;}
    
    inline Xgl_usgn32	getDepth() const {return depth;}

    //
    // If this is TRUE, then a pointer to this object can be cast
    // to a pointer to a XglRasArrayU32Mem object.
    //
    inline Xgl_boolean	isMemory() {return isMemoryFlag;}

    // These methods are only valid for PixRects of depth 32 or less
    
    // set get wrap origns
    inline	Xgl_usgn32	getWrapOriginX() const {return wrapOriginX;}
    inline	Xgl_usgn32	getWrapOriginY() const {return wrapOriginY;}
    
    inline 	void		setWrapOriginX(Xgl_usgn32 x)
	{wrapOriginX = x; };
    inline	void		setWrapOriginY(Xgl_usgn32 y)
	{wrapOriginY = y; };

    inline	Xgl_usgn32	getWrappedValue(Xgl_usgn32 x, Xgl_usgn32 y)const
	{
	    Xgl_sgn32 		new_x, new_y;
	    
	    new_x = (x - wrapOriginX) % width;
	    if (new_x < 0)
		new_x += width;
	    new_y = (y - wrapOriginY) % height;
	    if (new_y < 0)
		new_y += height;
	    
	    return getValue(new_x, new_y);
	};
		 
    //
    // These methods must be supplied by subclasses.
    // They get and set a value at a given (X,Y) location.
    //
    // Note: it is undefined what happens if the (X,Y) location
    // is greater than the size of the PixRect or if the pixel
    // at that location is not visible (i.e. obscured).
    // This should be taken care of at a higher level.
    //
    virtual Xgl_usgn32	getValue (Xgl_usgn32 x, Xgl_usgn32 y) const = 0;
    virtual void	setValue(Xgl_usgn32 x, Xgl_usgn32 y, Xgl_usgn32 v) = 0;

    // 
    // This method fills a rectangle with the given value.
    // The rectangle is defined by (xmin,ymin) (xmax,ymax).
    // The region filled is from xmin to xmax-1 and ymin to ymax-1.
    //
    virtual void	fillRectangle(Xgl_usgn32 xmin,
				      Xgl_usgn32 xmax,
				      Xgl_usgn32 ymin,
				      Xgl_usgn32 ymax,
				      Xgl_usgn32 value);

    //
    // These methods take pointers to structures for the pixel values.
    // They can be used to access PixRects of depth which are > 32 bits;
    // The preceeding methods only work on depths of 32 or less.
    //
    // The types for the pointers are void; it is up to the application to
    // know the depth of the PixRect, allocate the appropriate structure,
    // and pass a pointer to it.
    //
    // Depth	Pointer
    //	1	  Xgl_usgn32*
    //  8	  Xgl_usgn8*
    // 16	  Xgl_usgn16*
    // 32	  Xgl_usgn32* or Xgl_packed_rgb* (lurking in xgl.h)
    // 48	  Xgli_usgn48* or Xgl_usgn16[3] or Xgli_packed_rgb48*

    virtual void getValueByPointer(Xgl_usgn32 x, Xgl_usgn32 y, void* p) = 0;
    virtual void setValueByPointer(Xgl_usgn32 x, Xgl_usgn32 y, const void* p) = 0;

};

#endif  /* _XGLI_PIXRECT_H */
