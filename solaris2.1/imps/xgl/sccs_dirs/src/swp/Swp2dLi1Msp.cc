/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Msp.cc	1.11	92/10/23 SMI"

 
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h" 

//
//  li1MultiSimplePolygon:
//	Call li1Polygon repeatedly.
//
//	(TODO: should use optimized pipeline a la 3d msp)
//

int XglSwpCtx2dDef::li1MultiSimplePolygon(
    XglPrimData*	pd,
    Xgl_boolean		do_retained)
{
    XglPrimData		new_pd;
    Xgli_api_data*	orig_api_data;
    Xgli_api_data*	new_api_data;
    Xgl_pt_list*	pl;
    Xgl_facet_list*	fl;
    Xgl_usgn32		num_pgons, i;
    Xgl_color_facet*	fcolor;
    Xgl_usgn32		fsize;
    Xgl_facet_list      new_fl;

    //
    //  Get handles for the original, and new api-data structs.
    //
    orig_api_data = pd->getApiData();
    new_api_data = new_pd.getApiData();

    //
    //  Offsets, etc. for the new structure are the same as the original.
    //
    *new_api_data = *orig_api_data;

    //
    //  Handle one boundary at a time.
    //
    new_api_data->point_data.num_pt_lists = 1;

    //
    //  Loop through all the polygons.
    //
    num_pgons = orig_api_data->point_data.num_pt_lists;
    pl = orig_api_data->point_data.pt_lists;
    fl = orig_api_data->facet_data.facet_list;

    fcolor = fl->facets.color_facets;
    fsize = orig_api_data->facet_data.facet_size;

    new_fl = *fl;
    new_api_data->facet_data.facet_list = &new_fl;

    for (i = 0; i < num_pgons; i++) {

	//
	//  Set pointers to points/facet.
	//
	new_api_data->point_data.pt_lists = pl;

	new_fl.facets.color_facets = fcolor;

	//
	//  Draw the polygon.
	//
	li1Polygon(&new_pd);

	if (fl->facet_type & XGL_F__CLR)
	    XGLI_INCR(fcolor, Xgl_color_facet*, fsize);
	pl++;
    }

    return(1);
}
