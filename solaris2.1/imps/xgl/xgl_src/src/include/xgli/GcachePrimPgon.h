/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMPGON_H
#define _XGLI_GCACHEPRIMPGON_H

#pragma ident	"@(#)GcachePrimPgon.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrimFacetList.h"

class XglContext;


class XglGcachePrimPgon : public XglGcachePrimFacetList {
  private:


  public:
    XglGcachePrimPgon(XglGcache* gc) : XglGcachePrimFacetList(gc) {};
    
    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);

    void    cache(XglContext* 		ctx,
		  Xgl_facet_type	facet_type,
		  Xgl_facet	    	*facet,
		  Xgl_bbox	    	*bbox,
		  Xgl_usgn32	    	num_pl,
		  Xgl_pt_list	    	*pl);


    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};

#endif  /* _XGLI_GCACHEPRIMPGON_H */
