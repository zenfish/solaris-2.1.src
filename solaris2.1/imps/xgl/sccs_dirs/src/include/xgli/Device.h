/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DEVICE_H
#define _XGLI_DEVICE_H

#pragma ident	"@(#)Device.h 1.42     92/10/23 SMI"

//
// The class XglDevice holds the device independent elements -attributes
// and operators- of an XGL Device. This includes the XGL object elements
// found in the parent class XglObject.
//

#include "xgli/Object.h"

class XglCmap;
class XglContext;
class XglContext2d;
class XglInterfaceMgr;
class XglDpDev;
class XglSysState;
class XglDrawable;


class XglDevice : public XglObject {

    // XglSysState is a friend because it must be able to call
    // some private internal functions.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    XglCmap*           getCmap() const;
    Xgl_color_type     getColorType() const;
    Xgl_color_type     getRealColorType() const;
    Xgl_usgn32         getContextNum() const;
    void               getContexts(XglContext*[]) const;
    const Xgl_pt_d3d&  getMaximumCoordinates() const;
    Xgl_usgn32         getPickBufferSize() const;

    /////////////////////
    // Set() functions //
    /////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    Xgl_vdc_orientation  getDcOrientation() const { return dcOrientation;}
    XglDpDev*	         getDpDev() const { return dpDev;}
    XglDrawable*         getDrawable() const { return drawable;}

    void                 setReadOnlyColorType();

#endif /* XGL_INTERNAL */

#ifdef XGL_CORE

    //change: *any* device can be tested for retained windows, but only
    //WIN_RAS devices can actually return TRUE
    Xgl_boolean       getDoRetained() const   { return doRetained; }

    // This function is called to process the copyBuffer from a non-memory
    // device to a memory device (associated with the context)
    void              copyBuffer(XglContext*, Xgl_bounds_i2d*, Xgl_pt_i2d*);

    // called during context association and deassociation
    void              removeItfMgr(XglContext*);
    XglInterfaceMgr*  retriItfMgr(XglContext*);
    XglInterfaceMgr*  searchItfMgr(XglContext*);

    // use to set shadowDevice's drawable
    void     setDrawable(XglDrawable* drw) { drawable = drw; }

#endif

protected:
    // The creation of an XglDevice can be done only by the
    // friend XglSysState
    XglDevice(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglDevice();

  //
  // Attributes
  //
    XglCmap*           cmap;
    Xgl_color_type     colorType;            // set once
    Xgl_color_type     realColorType;        // gettable-only
    Xgl_pt_d3d         maximumCoordinates;   // gettable-only
    Xgl_usgn32         pickBufferSize;       // gettable-only
    Xgl_boolean        doRetained;         // internal mode for context calls
                                          // to deferentiate xlib type dp device

  //
  // Cached Data
  //
    Xgl_vdc_orientation dcOrientation;
    XglDpDev*           dpDev;            // Device-dependent part of the device
    XglDrawable*        drawable ;        // gettable-only
    Xgl_boolean         readOnlyColorType;// to manage the set-once colorType

    // Default objects handles that will get destroyed during
    // context destruction

    XglCmap*            defaultCmap;

  //
  // Internal class structure
  //
#ifdef XGL_CORE
    class XglItfMgrList {
        friend XglDevice;
        friend XglRasterWin;
    private:
        inline           XglItfMgrList(XglContext*, XglInterfaceMgr*);
        ~XglItfMgrList();
        XglContext*      ctx;
        XglInterfaceMgr* itfMgr;
        XglItfMgrList*   next;
    };
#else
    class XglItfMgrList;
#endif

  //
  // Internal Data
  //
    // List of Interface Manager with associating DpCtx
    // created by device-dependent code
    XglItfMgrList*    itfMgrList;
};


//
// External Functions: Map to API
//


inline XglCmap* XglDevice::getCmap() const
{ 
    return cmap;
}


inline Xgl_color_type XglDevice::getColorType() const
{ 
    return colorType;
}


inline Xgl_color_type XglDevice::getRealColorType() const
{ 
    return realColorType;
}


inline const Xgl_pt_d3d&  XglDevice::getMaximumCoordinates() const 
{ 
    return maximumCoordinates;
}


inline Xgl_usgn32 XglDevice::getPickBufferSize() const 
{ 
    return pickBufferSize;
}


#ifdef XGL_CORE

//
// Internal Function
//

#ifdef XGL_CC21
typedef XglDevice::XglItfMgrList XglListInDevice;

XglListInDevice::XglItfMgrList(XglContext* context, XglInterfaceMgr* itf_mgr)
#else
XglDevice::XglItfMgrList::XglItfMgrList(XglContext* context, XglInterfaceMgr* itf_mgr)
#endif
{
    TRACE("XglDevice::XglItfMgrList::XglItfMgrList");

    ctx = context;
    itfMgr = itf_mgr;
#ifdef XGL_CC21
    next = (XglListInDevice*)NULL;
#else
    next = (XglItfMgrList*)NULL;
#endif
}     


#endif



#endif  /* _XGLI_DEVICE_H */
