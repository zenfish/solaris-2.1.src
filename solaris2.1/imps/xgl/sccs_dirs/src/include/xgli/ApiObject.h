/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_APIOBJECT_H
#define _XGLI_APIOBJECT_H

#pragma ident	"@(#)ApiObject.h	1.12	92/10/23 SMI"

#include <xgl/xgl.h>
#include "xgli/DbgObject.h"



// Definition of a generic XGL object: all other XGL objects
// inherit the XglApiObject class.

class XglApiObject : public XglDbgObject {
public:
  //
  // Set and Get functions corresponding to Attributes
  //
    void*         getApplicationData() const;
    Xgl_obj_type  getObjType() const;

    void          setApplicationData(void* data);

protected:
  //
  // Constructors (abstract class: never instantiated)
  //
    XglApiObject();

  //
  // Cached Data and Attributes
  //
    void*         applicationData;
    Xgl_obj_type  objType;
};


inline void* XglApiObject::getApplicationData() const 
{ 
    return applicationData;
}


inline Xgl_obj_type XglApiObject::getObjType() const 
{ 
    return objType;
}


inline void XglApiObject::setApplicationData(void* data) 
{
    applicationData = data;
}


#endif  /* _XGLI_APIOBJECT_H */
