/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimFacetList.cc	1.2	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/GcachePrimFacetList.h"
#include "xgli/Context3d.h"
#include "xgli/Utils3d.h"

typedef union {
    char	*cp;
    float	*fp;
} Float_or_char;

XglGcachePrimFacetList::XglGcachePrimFacetList(XglGcache* gc)
       : XglGcachePrimPtList(gc)
{
}

XglGcachePrimFacetList::~XglGcachePrimFacetList()
{
}

Xgl_boolean
XglGcachePrimFacetList::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_FACET_LIST)
	return TRUE;
    else
	return XglGcachePrimPtList::isA(t);
}

void
XglGcachePrimFacetList::deallocate()
{
    flm.free_lists();
    decomp_plm.free_lists();
}

int
XglGcachePrimFacetList::calculate_facet_normal(Xgl_pt_f3d	*normal,
					       Xgl_pt_list	*pl,
					       Xgl_geom_normal
					                  geom_normal_type,
					       Xgl_boolean	normal_flip)

{
    Xgl_sgn32       displcmnt;
    Xgl_usgn32      size_pt;
    Float_or_char   A, B, S;
    float           vx1, vy1, vz1;
    float           vx2, vy2, vz2;
    float           norm;
    float           lambda_x, lambda_y, lambda_z;
    Xgl_boolean     identical, colinear;
    
    /* Initialization */

    size_pt = xgl_util_compute_size_of_pt(pl->pt_type);
    
    A.fp = &(pl->pts.f3d->x);	/* first point */

    if (geom_normal_type == XGL_GEOM_NORMAL_FIRST_POINTS) {
	displcmnt = size_pt;
    }
    else {
	displcmnt = -size_pt;
	A.cp += (pl->num_pts - 1) * size_pt;	/* last point */
    }
    
    B.cp = A.cp + displcmnt;
    S.cp = A.cp + pl->num_pts * displcmnt;

    /* Find the second non-identical point */
    do {
	vx1 = *B.fp - *A.fp;
	vy1 = *(B.fp + 1) - *(A.fp + 1);
	vz1 = *(B.fp + 2) - *(A.fp + 2);
	identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);
	B.cp += displcmnt;
	if (B.cp == S.cp)
	    break;
    } while (identical);

    /* Find the third non-colinear point */
    do {
	if (B.cp == S.cp)
	    break;
	vx2 = *B.fp - *A.fp;
	vy2 = *(B.fp + 1) - *(A.fp + 1);
	vz2 = *(B.fp + 2) - *(A.fp + 2);
	lambda_x = (vx2 != 0.0) ? vx1 / vx2 : infinity();
	lambda_y = (vy2 != 0.0) ? vy1 / vy2 : infinity();
	lambda_z = (vz2 != 0.0) ? vz1 / vz2 : infinity();
	colinear = (lambda_x == lambda_y && lambda_x == lambda_z);
	B.cp += displcmnt;
    } while (colinear);

    if (identical || colinear) {
	// TODO: Error reporting
	/*
        if (xgli_error_detection)
	  xgli_error_report(XGL_ERR_NUM(81), XGL_GCACHE, 0);
	*/
	normal->x = 1.0;
	normal->y = 0.0;
	normal->z = 0.0;
	return 0;
    }

    /* Compute the facet normal */
    lambda_x = (vy1 * vz2 - vy2 * vz1);
    lambda_y = (vx2 * vz1 - vx1 * vz2);
    lambda_z = (vx1 * vy2 - vx2 * vy1);
    norm = (float) sqrt((double) (lambda_x * lambda_x +
			     lambda_y * lambda_y + lambda_z * lambda_z));

    if (normal_flip)
	norm = -norm;

    normal->x = lambda_x / norm;
    normal->y = lambda_y / norm;
    normal->z = lambda_z / norm;

    return 1;
}


void
XglGcachePrimFacetList::modelClipTstrip(XglContext3d* ctx)
{
    Xgli_api_data	out_api_data;
    XglViewGrp3dItf*	viewGrp = ctx->getViewGrp();

    setupPrimData();
    
    XgliUtModelClipTstrip(ctx, viewGrp, primData.getApiData(),
			  &out_api_data);

    plm.use_pt_lists(NULL,
		     out_api_data.point_data.num_pt_lists,
		     out_api_data.point_data.pt_lists);
    display_pll = plm.get_pll();
    

    flm.use_facet_lists(1, out_api_data.facet_data.facet_list);
    
    display_fll = flm.get_fll();
}


void
XglGcachePrimFacetList::modelClipPgon(XglContext3d* ctx)
{
    Xgli_api_data	out_api_data;
    XglViewGrp3dItf*	viewGrp = ctx->getViewGrp();

    setupPrimData();
    
    XgliUtModelClipPgon(ctx, viewGrp, primData.getApiData(),
			&out_api_data);

    plm.use_pt_lists(NULL,
		     out_api_data.point_data.num_pt_lists,
		     out_api_data.point_data.pt_lists);
    display_pll = plm.get_pll();
    

    flm.use_facet_lists(1, out_api_data.facet_data.facet_list);
    
    display_fll = flm.get_fll();
}



