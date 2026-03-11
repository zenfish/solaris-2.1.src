/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMMPLINE_H
#define _XGLI_GCACHEPRIMMPLINE_H

#pragma ident	"@(#)GcachePrimMpline.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrimPtList.h"

class XglContext;


class XglGcachePrimMpline : public XglGcachePrimPtList {
  private:


  public:
    XglGcachePrimMpline(XglGcache* gc) : XglGcachePrimPtList(gc) {};
    
    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);

    void    cache(XglContext* ctx,
		  Xgl_bbox	*bbox,
		  Xgl_usgn32	n_pls,
		  Xgl_pt_list	*pls);

    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};

#endif  /* _XGLI_GCACHEPRIMMPLINE_H */
