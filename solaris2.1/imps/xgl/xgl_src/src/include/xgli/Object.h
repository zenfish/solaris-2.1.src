/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_OBJECT_H
#define _XGLI_OBJECT_H

#pragma ident	"@(#)Object.h	1.5	92/10/23 SMI"

#include <xgl/xgl.h>
#include "xgli/ApiObject.h"
#include "xgli/Msg.h"


class XglSysState;


//
// Definition of a generic XGL object: all other XGL objects
// inherit the XglObject class, except the System State.
//

class XglObject : public XglApiObject {

    // XglSysState is a friend because it should be the only
    // creator of XglObject.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    XglSysState*  getSysState() const;

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

  // Registration mechanism
    void 	  addUser(XglObject* obj, Xgl_boolean notify_interest = FALSE);
    void 	  removeUser(XglObject* obj);

#endif /* XGL_INTERNAL */

  // Message passing mechanism
    virtual void  receive(XglObject* obj, const XglMsg& msg);

#ifdef XGL_CC21
    void 	  destroy();	   // only XglSysState can call it
#endif
protected:

    // The creation of an XglDevice can be done only by the
    // friend XglSysState
    XglObject(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglObject();

    void          send(const XglMsg& msg);
    Xgl_boolean   exchange(XglObject* new_obj, XglObject** current_obj);

  //
  // Attributes
  // 
    XglSysState*  sysState; // gettable-only (set only at creation time)

  //
  // Cached Data
  //
#ifdef XGL_CORE
    // User list
    class XglUser {
        friend XglObject;
        friend XglDevice;
    private:
        XglUser(XglObject* obj, Xgl_boolean notify_interest) :
            object(obj), interest(notify_interest), refCount(1) {}
        XglObject*   object;
        Xgl_boolean  interest;
        int          refCount;
        XglUser*     next;
    };
#else
    class XglUser;
#endif

    // userList is in protected because XglDevice needs it ...
    XglUser* 	  userList;

private:

#ifndef XGL_CC21
    void 	  destroy();	   // only XglSysState can call it
#endif

    Xgl_boolean   destroyed;
};


inline XglSysState* XglObject::getSysState() const
{
    return sysState;
}

#endif  /* _XGLI_OBJECT_H */
