/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMMARKER_H
#define _XGLI_GCACHEPRIMMARKER_H

#pragma ident	"@(#)GcachePrimMarker.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrimPtList.h"

class XglContext;


class XglGcachePrimMarker : public XglGcachePrimPtList {
  private:


  public:
    XglGcachePrimMarker(XglGcache* gc) : XglGcachePrimPtList(gc) {};
    
    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);

    void    cache(XglContext* ctx,
		  Xgl_pt_list	*pl);

    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};

#endif  /* _XGLI_GCACHEPRIMMARKER_H */
