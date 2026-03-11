/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_MARKER_H
#define _XGLI_MARKER_H

#pragma ident	"@(#)Marker.h	1.15	92/10/23 SMI"

//
//  The class XglMarker holds the device independent elements
//  -attributes and operators- of an XGL Marker.  This includes
//  the XGL object device independent elements found in the parent
//  class XglObject
//

#include "xgli/Object.h"
#include "xgli/PrimData.h"

#define XGLI_MARKER_MAX_POINTS 128

class XglMarker : public XglObject {

    // XglSysState is a friend because it should be the only
    // creator of a Marker.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    // Note: getDescription() doesn't follow the
    //       convention for the get() functions interface
    //       because the application is actually providing
    //       the input parameter (Xgl_pt_list_list)
    void            getDescription(Xgl_pt_list_list*) const;

    /////////////////////
    // Set() functions //
    /////////////////////

    void            setDescription(const Xgl_pt_list_list&);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    // This is a direct access to the internal description of a Marker
    // intended to be used by device pipeline writers
    const XglPrimData*    getActualDescription() const;
#endif /* XGL_INTERNAL */

private:
  //
  // Attributes
  //
    XglPrimData      description;

  //
  // Cached Data
  //
    Xgl_boolean       readOnly;

  //
  // Internal Functions
  //
    // The creation of a Marker can be done only by the
    // friend XglSysState
    XglMarker(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglMarker();

    void setReadOnly(Xgl_boolean); // only SysState is allowed
};


  ///////////////////////////////
  // Public Internal Functions //
  ///////////////////////////////

#ifdef XGL_INTERNAL

inline const XglPrimData* XglMarker::getActualDescription() const
{
    return &description;
}

#endif /* XGL_INTERNAL */


  ////////////////////////////////
  // Private Internal Functions //
  ////////////////////////////////

inline void XglMarker::setReadOnly(Xgl_boolean read_only)
{
    // Note: no test here; should we be confident in the SysState?
    readOnly = read_only;
}


#endif  /* _XGLI_MARKER_H */
