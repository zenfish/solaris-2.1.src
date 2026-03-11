/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIB_H
#define _XGLI_DPLIB_H

#pragma ident	"@(#)DpLib.h	1.7	92/10/23 SMI"

#include "xgl/xgl.h"
#include "xgli/PipeLib.h"

class XglDpMgr;
class XglDrawable;

//
// DpLib class:
//	Base class of derived DpLib classes in device pipelines.  No object
//	will be created directly from this class.  The objects created, by
//	a call to xgl_create_PipeLib() after loading of the pipeline shared
//	library through the GlobalState object, are instances of its derived 
//	classes defined in the device pipelines.
//
// Purpose:
//	1. represents a loaded device pipeline - unique in the XGL environment
//	   per device type;
//	2. used to allow more than one DpMgr objects, which represent physical
//	   frame buffers of the same type in the case of window raster, to 
//	   share hardware or software resources.  
// 
// Note:
//	Since the multiplicity of DpMgr objects is device-dependent - some 
//	XglDevice's like memory raster will have only one DpMgr, the managing
//	operation of the DpMgr object(s) is left to individual implementation
//	of the derived classes of DpLib by device pipelines.
//


class XglDpLib : public XglPipeLib {
public:
  // 
  // Device-pipelines Dependent Functions - Define in Device Pipelines 
  //
    virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);

    // Empty funciton: force virtual destruction and prevent static definition 
    virtual ~XglDpLib();
};
       

#endif  /* _XGLI_DPLIB_H */
