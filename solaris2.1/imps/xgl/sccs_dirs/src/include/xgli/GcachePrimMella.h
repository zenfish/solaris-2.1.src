/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMMELLA_H
#define _XGLI_GCACHEPRIMMELLA_H

#pragma ident	"@(#)GcachePrimMella.h	1.3	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrimFacetList.h"

class XglContext;


class XglGcachePrimMella : public XglGcachePrimFacetList {
  private:
    Xgl_curve_approx		saved_nurbs_curve_approx;
    float			saved_nurbs_curve_approx_value;
    Xgl_usgn32			saved_min_tess;
    Xgl_usgn32			saved_max_tess;
    Xgl_arc_fill_style		saved_arc_fill_style;

  public:
    XglGcachePrimMella(XglGcache* gc) : XglGcachePrimFacetList(gc) {};
    
    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);

    void    cache(XglContext* 		ctx,
		  Xgl_ell_list	    	*ell_list);


    // returns true if the object is this type or derived from it
    
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};

#endif  /* _XGLI_GCACHEPRIMMELLA_H */
