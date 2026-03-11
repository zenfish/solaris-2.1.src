/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMPTLIST_H
#define _XGLI_GCACHEPRIMPTLIST_H

#pragma ident	"@(#)GcachePrimPtList.h	1.3	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/GcachePrim.h"
#include "xgli/PlManager.h"
#include "xgli/PrimData.h"

class XglContext3d;

class XglGcachePrimPtList : public XglGcachePrim {

  protected:
    XglPlManager	plm;		    /* point-list list manager */
    Xgl_pt_list_list	appl_pll;	    /* space for holding application
					     * point list list.
					     */
    Xgl_pt_list_list	*display_pll;	    /* point list to display */

    XglPrimData		primData;
    
  public:
    XglGcachePrimPtList(XglGcache* gc);
    ~XglGcachePrimPtList();
    
    void		modelClipMpline(XglContext3d*);
    void		modelClipMarker(XglContext3d*);
    
    
    virtual void	display(XglContext*) = 0;
    virtual Xgl_boolean	validate(XglContext*) = 0;
    virtual void	deallocate();
    
    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);

    Xgl_pt_list_list *getDisplayPtListList()const {return display_pll;}

    void setupPrimData() {
	primData.setApiData(display_pll->num_pt_lists, NULL, NULL, NULL,
			    display_pll->pt_lists,
			    NULL);
    }
};

#endif  /* _XGLI_GCACHEPRIMPTLIST_H */
