/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONTEXT2DINLINE_H
#define _XGLI_CONTEXT2DINLINE_H

#pragma ident	"@(#)Context2dInline.h	1.9	92/10/23 SMI"	/* SOURCE	*/

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

    /////////////////////
    // Get() functions //
    /////////////////////

inline const Xgl_bounds_d2d& XglContext2d::getPickAperture() const
{
    return pickAperture;
}

inline const Xgl_bounds_d2d& XglContext2d::getVdcWindow() const
{
    return vdcWindow;
}

inline const Xgl_bounds_d2d& XglContext2d::getViewClipBounds() const
{
    return viewClipBounds;
}
   
#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

inline const XglStrokeGroup* XglContext2d::getCurrentStroke() const   
{ 
    return (XglStrokeGroup*) currentStroke;
}

inline XglItfMgr2d* XglContext2d::getItfMgr() const        
{ 
    return itfMgr; 
}

inline XglSwpCtx2d* XglContext2d::getSwp() const           
{ 
    return swp; 
}

inline void XglContext2d::assignCurStrokeAsEdge() 
{
    currentStroke =  edgeStrokeGroup;
}

inline void XglContext2d::assignCurStrokeAsLine()
{ 
    currentStroke = lineStrokeGroup;
}

inline void XglContext2d::assignCurStrokeAsMarker() 
{
    currentStroke =  markerStrokeGroup;
}

inline void XglContext2d::assignCurStrokeAsSurfFront() 
{
    currentStroke = surfFrontStrokeGroup;
}

inline void XglContext2d::assignCurStrokeAsText()
{ 
    currentStroke = textStrokeGroup;
}

inline XglViewCache2d* XglContext2d::getViewCache() const
{ 
    return (XglViewCache2d*) viewCache; 
}

inline XglViewGrp2dItf* XglContext2d::getViewGrp() const
{ 
    return (XglViewGrp2dItf*) viewGrp; 
}

#endif XGL_INTERNAL

#ifdef XGL_CORE

inline XglUpdateTable* XglContext2d::getUpdateTable() const   
{ 
    return (XglUpdateTable*) updateTable;
}

inline XglStrokeGroup* XglContext2d::getContextStroke() const   
{ 
    return (XglStrokeGroup*) currentStroke;
}

#endif XGL_CORE


#endif  /* _XGLI_CONTEXT2DINLINE_H */
