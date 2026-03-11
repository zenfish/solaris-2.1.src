/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_TEXTURE_H
#define _XGLI_TEXTURE_H

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/Object.h"


class XglTexture:public XglObject {
public:
  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////


    Xgl_texture_type    getType() const { return type;}

protected:
  //
  // Internal Functions
  //
    // This object is a base class
     XglTexture(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglTexture();
    
    Xgl_texture_type    type;
private:



};

#endif  /* _XGLI_TEXTURE_H */
