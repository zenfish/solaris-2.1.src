/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMTSTRIP_H
#define _XGLI_GCACHEPRIMTSTRIP_H

#pragma ident	"@(#)GcachePrimTstrip.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrimFacetList.h"

class XglContext;


class XglGcachePrimTstrip : public XglGcachePrimFacetList {
  private:


  public:
    XglGcachePrimTstrip(XglGcache* gc) : XglGcachePrimFacetList(gc) {};
    
    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);

    void    cache(XglContext* 		ctx,
		  Xgl_facet_list*	fl,
		  Xgl_pt_list*		pl);

    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};

#endif  /* _XGLI_GCACHEPRIMTSTRIP_H */
