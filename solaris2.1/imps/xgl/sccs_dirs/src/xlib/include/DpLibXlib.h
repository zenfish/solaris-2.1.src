/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIBXLIB_H
#define _XGLI_DPLIBXLIB_H

#pragma ident	"@(#)DpLibXlib.h	1.10	92/10/23 SMI"

#include "X11/Xlib.h"
#include "xgl/xgl.h"
#include "xgli/DpLib.h"
#include "DpMgrXlib.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();

// number of XGL ROP 
const unsigned int XGL_ROP_NUM = 16;


class XglDpLibXlib : public XglDpLib {
    friend XglPipeLib* xgl_create_PipeLib();
    friend XglDpCtxXlib;	// to allow access to xRop
    friend XglPixRectXlib;	// to allow access to xRop
private:
    XglDpLibXlib();
    ~XglDpLibXlib();

  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
     virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);

  //
  // Internal Functions
  //
     void           initXRop();		// initialize xRop mapping

     XglDpMgrXlib   dpMgr;     		// I only have one dpMgr
     static int     xRop[XGL_ROP_NUM];	// mapping from xgl_rop to x GC f
};


// initialize xRop mapping from XGL Rop to X GC Function
// Only need to be called once by the unique DpLib object
inline
void XglDpLibXlib::initXRop() 
{
    xRop[XGL_ROP_CLEAR] = GXclear;
    xRop[XGL_ROP_AND] = GXand;
    xRop[XGL_ROP_AND_REVERSE] = GXandReverse;
    xRop[XGL_ROP_COPY] = GXcopy;
    xRop[XGL_ROP_AND_INVERTED] = GXandInverted;
    xRop[XGL_ROP_NOOP] = GXnoop;
    xRop[XGL_ROP_XOR] = GXxor;
    xRop[XGL_ROP_OR] = GXor;
    xRop[XGL_ROP_NOR] = GXnor;
    xRop[XGL_ROP_EQUIV] = GXequiv;
    xRop[XGL_ROP_INVERT] = GXinvert;
    xRop[XGL_ROP_OR_REVERSE] = GXorReverse;
    xRop[XGL_ROP_COPY_INVERTED] = GXcopyInverted;
    xRop[XGL_ROP_OR_INVERTED] = GXorInverted;
    xRop[XGL_ROP_NAND] = GXnand;
    xRop[XGL_ROP_SET] = GXset;
}


#endif  /* _XGLI_DPLIBXLIB_H */
