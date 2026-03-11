/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Raster.cc	1.34	92/10/23 SMI"

#include "xgli/Raster.h"
#include "xgli/RasterWin.h"
#include "xgli/SysState.h" 
#include "xgli/DpDevRaster.h"
#include "xgli/Drawable.h"

                                  
//
// Constructors
//

XglRaster::XglRaster(XglSysState* sys_state) : XglDevice(sys_state)
{
    // TODO: initialize accumBufferDepth
    sourceBuffer = XGL_BUFFER_SEL_DRAW;
    // The real default values of depth, height and width
    // are set in the subclasses
    depth  = 0;
    height = 0;
    width  = 0;
    rectList.num_irects = 0;
    rectList.rects = NULL;
    doPixelMapping = TRUE;
}


XglRaster::~XglRaster()
{
    XGLI_DELETE_ARRAY(rectList.rects);
}


//
// External Functions: Map to API
//



void XglRaster::getRectList(Xgl_irect rect_list[]) const
{
    //
    // to get the rectangle list; the user should first get the number
    // of rectangles using XGL_RAS_RECT_NUM and then allocate the
    // list of Xgl_irect and then get XGL_RAS_RECT_LIST
    //
    for (Xgl_usgn32 i=0; i<rectList.num_irects; i++) {
        rect_list[i] = rectList.rects[i];
    }
}

            
    
void XglRaster::setRectNum(Xgl_usgn32 rect_num)
{
    if (rect_num != rectList.num_irects) {
	//
        // If the new number of rectangles is different from the previous
	// number of rectangles then free the current rectangle list and
	// allocate enough memory for the new rectangle list BASED on the
	// assumption that the user will set the rectangle list next...
	//
        XGLI_DELETE_ARRAY(rectList.rects);
        if (rect_num) {
            rectList.rects = new Xgl_irect[rect_num];
        }
        // TODO: what to do with the -1 and 0 values (merge with WS clip list)
	rectList.num_irects = rect_num;
    
	// Call the dpDev and Drawable to let them know about the change
        drawable->setRectNum(rect_num);
	((XglDpDevRaster*)dpDev)->setRectNum(rect_num);
    
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);

        // pass the setting to the shadow device
        if (objType == XGL_WIN_RAS && 
            ((XglRasterWin*)this)->getShadowDevice())
            ((XglRasterWin*)this)->getShadowDevice()->setRectNum(rect_num);
    }
}


void XglRaster::setRectList(const Xgl_irect rect_list[])
{
    //
    // copy the user rectangle list into our list ASSUMING that
    // the RECT_NUM attribute has been set previously and thus
    // the memory necessary has been allocated
    //
    for (Xgl_usgn32 i=0; i<rectList.num_irects; i++) {
        rectList.rects[i] = rect_list[i];
    }

    // Call the dpDev to let him know about the change
    // TODO: is rect_list the right parameter???
    ((XglDpDevRaster*)dpDev)->setRectList(rect_list);

    // call Drawable.  NOTE: in the interest of avoiding unneeded
    // copies, we pass the local copy of the rect list and let the
    // drawable keep a pointer.  I'd recommend that the dpDev do the
    // same thing.
    drawable->setRectList(rectList.rects) ;

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);

    // pass the setting to the shadow device
    if (objType == XGL_WIN_RAS && 
        ((XglRasterWin*)this)->getShadowDevice())
        ((XglRasterWin*)this)->getShadowDevice()->setRectList(rect_list);
}


//
// Internal Functions
//

 
void XglRaster::syncRaster(XglRasterWin* win_ras)
{
    Xgl_usgn32 rect_num;
    Xgl_irect* rect_list;

    // NOTE: Do not sync dcOrientation!

    // sync up software Z buffer
    XglPixRectMem* buf = win_ras->getSwZBuffer();
    if (buf)            // software Z buffer
        ((XglDpDevRaster*)dpDev)->setSwZBuffer(buf);

    // sync up software accumulation buffer
    buf = win_ras->getSwAccumBuffer();
    if (buf)            // software accum buffer
        ((XglDpDevRaster*)dpDev)->setSwAccumBuffer(buf);

    // sync up device-dependent device
    ((XglDpDevRaster*)dpDev)->syncRtnDevice(win_ras); 

    // TODO: do we really need to do that?
    // TODO: what is a good number?
    const Xgl_usgn32 MAX_RECT_NUM = 10;         // avoid malloc if possible
    Xgl_irect tmp_rect_list[MAX_RECT_NUM];
 
    rect_num = win_ras->getRectNum();

    if (rect_num > 0) {
        if (rect_num > MAX_RECT_NUM)
            rect_list = new Xgl_irect[rect_num];
        else
            rect_list = tmp_rect_list;
     
        setRectNum(rect_num);
        win_ras->getRectList(rect_list);
        setRectList(rect_list);
     
        if (rect_num > MAX_RECT_NUM)
            delete [] rect_list;
    }
}
 
