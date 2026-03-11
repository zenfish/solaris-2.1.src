/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMFACETLIST_H
#define _XGLI_GCACHEPRIMFACETLIST_H

#pragma ident	"@(#)GcachePrimFacetList.h	1.2	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/GcachePrimPtList.h"
#include "xgli/FlManager.h"

class XglGcachePrimFacetList : public XglGcachePrimPtList {

  protected:
    XglFlManager	flm;		    /* facet-list list manager */
    Xgl_facet_list	appl_fl;	    /* space for a facet list */
    Xgl_facet_list_list	appl_fll;	    /* space for holding application
					     * facet list list.
					     */
    Xgl_facet_list_list	*display_fll;	    /* point list to display */

    //
    // Note: not all of the members are used by all surface prims. However,
    // it makes porting XGL 2.0 code to XGL 3.0 simpler to put them all here
    // 
    
    Xgl_facet_flags	mspg_flags;	    /* Multi simple pgon facet flags */
    Xgl_facet_flags	orig_mspg_flags;    /* User's msg facet flags */
    int			mspg_cwccw_flag;    /* This should really be part of
					     * mspg_flags, but I didn't feel
					     * like changing the API.  Right
					     * now this is only used for GT
					     * code.  It specifies whether
					     * all polygons are clockwise,
					     * counter-clockwise or
					     * indeterminate (happens when
					     * facet_normal_consistent isn't
					     * TRUE). */
    XglPlManager	decomp_plm;	    /* point-list list manager for
					     * decomposed polygons
					     */    
    Xgl_facet		decomp_facet;	    /* facet info for decomp */
    Xgl_facet_type	decomp_facet_type;  /* facet type of the above */
    Xgl_facet_list	decomp_fl;	    /* facet list for display for
					       decomp pgon */
    Xgl_facet_list_list	decomp_fll_info;    /* facet list list for for
					       decomp pgon */
					     
    Xgl_facet		pgon_facet;	    /* space for facet info for polygon*/
    Xgl_facet		*pgon_facet_ptr;    /* pointer to facet info; either
					     * Application Xgl_facet or
					     * pgon_facet above */
    Xgl_facet_type	pgon_facet_type;    /* facet type of the above */
    Xgl_facet_list	pgon_fl;	    /* facet list for display for pgon */
    Xgl_facet_list_list	pgon_fll_info;	    /* facet list list for for pgon */
    Xgl_pt_list_list	*pgon_pll;	    /* point list list to display for
					       pgon */
    Xgl_boolean         pgon_convex;        /* If TRUE a polygon to be decomposed
                                             * was determined to be convex.
					     * Multi-simple polygon can be
					     * called with
                                             * CONVEX and FN_CONSISTENT flags
					     * set.
                                             */

    
    int		calculate_facet_normal(Xgl_pt_f3d	*normal,
				       Xgl_pt_list	*pl,
				       Xgl_geom_normal 	geom_normal_type,
				       Xgl_boolean	normal_flip);


  public:
    XglGcachePrimFacetList(XglGcache* gc);
    ~XglGcachePrimFacetList();
    
    virtual void	display(XglContext*) = 0;
    virtual Xgl_boolean	validate(XglContext*) = 0;
    virtual void	deallocate();
    
    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);

    Xgl_facet_list_list	*getDisplayFacetListList()const
	{return display_fll;}

    void setupPrimData() {
	primData.setApiData(display_pll->num_pt_lists, NULL, NULL, NULL,
			    display_pll->pt_lists,
			    display_fll->facet_lists);
    }
    
    void modelClipTstrip(XglContext3d* ctx);
    void modelClipPgon(XglContext3d* ctx);
    
};

#endif  /* _XGLI_GCACHEPRIMFACETLIST_H */
