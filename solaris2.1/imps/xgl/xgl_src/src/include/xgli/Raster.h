/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_RASTER_H
#define _XGLI_RASTER_H

#pragma ident	"@(#)Raster.h	1.26	92/10/23 SMI"

#include "xgli/Device.h"

class XglSysState;
class XglRasterWin;


class XglRaster : public XglDevice {
public:
  //
  // External Functions: Map to API
  //
  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~


    // Accumulation buffer related get()
    Xgl_accum_depth     getAccumBufferDepth() const;
    Xgl_buffer_sel      getSourceBuffer() const;

    Xgl_usgn32          getDepth() const;
    Xgl_usgn32          getHeight() const;
    Xgl_usgn32          getWidth() const;
    Xgl_usgn32          getRectNum() const;
    void                getRectList(Xgl_irect[]) const;


    void                setRectNum(Xgl_usgn32 rect_num);
    void                setRectList(const Xgl_irect rect_list[]);


  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  //
  // Internal functions
    void		setDoPixelMapping(Xgl_boolean b) {doPixelMapping = b;}
    Xgl_boolean		getDoPixelMapping() const {return doPixelMapping;}
protected:
    XglRaster(XglSysState*);
    ~XglRaster();

  //
  // Attributes
  //
    Xgl_accum_depth     accumBufferDepth;  // gettable-only
    Xgl_buffer_sel      sourceBuffer;

    Xgl_usgn32          depth;       	   // gettable-only at this level
    Xgl_usgn32          height;      	   // gettable-only at this level
    Xgl_usgn32          width;       	   // gettable-only at this level
    Xgl_irect_list      rectList;

   //
     Xgl_boolean	doPixelMapping;	   // Should be True for Window Rasters
     					   // False for Mem Raster except for those
     					   // used as a backing store.
     					   
#ifdef XGL_CORE
  //
  // Internal Functions
  //
    void      syncRaster(XglRasterWin*);   // sync raster (for backing store)
#endif

private:
    // friend class that can call this function
    friend XglRasterWin;
    virtual void syncRtnDevice(XglRasterWin*) = 0;   // sync up with the base device
};


inline Xgl_accum_depth XglRaster::getAccumBufferDepth() const
{
    return accumBufferDepth;
}


inline Xgl_buffer_sel XglRaster:: getSourceBuffer() const
{
    return sourceBuffer;
}


inline Xgl_usgn32 XglRaster::getDepth() const
{
    return depth;
}


inline Xgl_usgn32 XglRaster::getHeight() const
{
    return height;
}


inline Xgl_usgn32 XglRaster::getWidth() const
{
    return width;
}


inline Xgl_usgn32 XglRaster::getRectNum() const
{
    return rectList.num_irects;
}


#endif  /* _XGLI_RASTER_H */
