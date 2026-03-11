/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Qmesh.cc	1.16	92/10/23 SMI"
 
#include <malloc.h>
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "SwpCtx3dDef.h"
#include "SwpUtils.h"


#define XGLI_COPY_PT(dest, src, dest_info, src_info)	{	\
	\
    void	*tmpd = dest, *tmps = src;	\
	\
    if (src_info->pt_type & XGL__HOM)	\
	*((Xgl_pt_f3h*)tmpd) = *((Xgl_pt_f3h*)tmps);	\
    else	\
	*((Xgl_pt_f3d*)tmpd) = *((Xgl_pt_f3d*)tmps);	\
    if (src_info->pt_type & XGL__CLR) {	\
	tmpd = (void*) XGLI_OFFSET(dest, dest_info->color_offset);	\
	tmps = (void*) XGLI_OFFSET(src, src_info->color_offset);	\
	*((Xgl_color*)tmpd) = *((Xgl_color*)tmps);	\
    }	\
    if (src_info->pt_type & XGL__NOR) {	\
	tmpd = (void*) XGLI_OFFSET(dest, dest_info->normal_offset);	\
	tmps = (void*) XGLI_OFFSET(src, src_info->normal_offset);	\
	*((Xgl_pt_f3d*)tmpd) = *((Xgl_pt_f3d*)tmps);	\
    }	\
}

#define XGLI_SET_FLAG(dest, dest_info, flag)	{	\
	\
    Xgl_usgn32	*tmpd;	\
	\
    tmpd = (Xgl_usgn32*) XGLI_OFFSET(dest, dest_info->flag_offset);	\
    *tmpd = flag;	\
}

#define XGLI_COPY_FLAG(dest, src, dest_info, src_info) {	\
	\
    Xgl_usgn32	*tmpd, *tmps;	\
	\
    tmpd = (Xgl_usgn32*) XGLI_OFFSET(dest, dest_info->flag_offset);	\
    tmps = (Xgl_usgn32*) XGLI_OFFSET(src, src_info->flag_offset);	\
    *tmpd = (*tmps & ~XGL_DRAW_EDGE) | XGL_EDGE_IS_INTERNAL;	\
}


#define XGLI_COPY_FACET(dest, src, dest_info, src_normal_p) { \
	\
    void	*tmps = src, *tmpd = dest;	\
	\
    if (dest_info->facet_type & XGL_F__CLR)	\
	*((Xgl_color*) tmpd) = *((Xgl_color*) tmps);	\
    if (dest_info->facet_type & XGL_F__NOR) {	\
	tmpd = (void*) XGLI_OFFSET(dest, dest_info->normal_offset);	\
	*((Xgl_pt_f3d*) tmpd) = *src_normal_p;	\
    }	\
}


int XglSwpCtx3dDef::li1QuadrilateralMesh(
    Xgl_usgn32		row_dim,
    Xgl_usgn32		col_dim,
    XglPrimData*	pd,
    Xgl_boolean		do_retained)
{
    XglPrimData		new_pd;
    void		*src_p0, *src_p1, *dest_p, *src_facet_p;
    Xgl_pt_list		opl, *pt_lists;
    Xgl_facet_list	ofl;
    Xgli_api_point_data	*src_info, *dest_info;
    Xgli_api_facet_data	*src_facet_info, *dest_facet_info;
    Xgli_api_data*	api_data;
    Xgli_api_data*	new_api_data;
    Xgl_pt_f3d*		src_normal_p = NULL;
    Xgl_usgn32		npts, nfacets, src_normal_step;
    Xgl_usgn32		pt_size, facet_size;
    Xgl_usgn32		ipt_size, ifacet_size;
    Xgl_usgn32		i, j, num;

    //
    //  Read out pointers to the original data.
    //
    api_data = pd->getApiData();
    src_info = &api_data->point_data;
    src_facet_info = &api_data->facet_data;
    pt_lists = src_info->pt_lists;

    npts = 2*col_dim;
    opl.num_pts = npts;

    //
    //  Alloc space for the tristrip facet list - this is necessary (rather
    //  than simply reassigning a pointer) since there will be 2 * as many
    //  facets as in the original list.
    //
    nfacets = npts - 2;
    facet_size = src_facet_info->facet_size;
    ifacet_size = src_facet_info->facet_size;
    ipt_size = src_info->pt_size;
    ofl.facet_type = src_facet_info->facet_type;
    if (ofl.facet_type != XGL_FACET_NONE)
        ofl.facets.color_facets = (Xgl_color_facet*) malloc(nfacets*facet_size);
    else
	ofl.facets.color_facets = NULL;
    src_facet_p = (void*) src_facet_info->facet_list->facets.color_facets;

    src_normal_p = (Xgl_pt_f3d*)
		XGLI_OFFSET(src_facet_p, src_facet_info->normal_offset);
    src_normal_step = src_facet_info->facet_size;

    //
    //  At this stage we run into two possibilities - either flag data has
    //  been provided along with the q-mesh, in which case we have to xlate
    //  to tristrip format, or it hasn't in which case we need to allocate
    //  some space for flags to signal internal edges.
    //
    if (src_info->pt_type & XGL__FLG) {

	opl.pt_type = pt_lists->pt_type;
	pt_size = ipt_size;
	opl.pts.f3d = (Xgl_pt_f3d*) malloc(npts * pt_size);

	//
	//  The new api-data structure will be identical to the old one with
	//  the exception of a couple of pointers. (the num-pt-lists is 1 for
	//  a quad-mesh, as it is for a tstrip).
	//
	new_api_data = new_pd.getApiData();
	*new_api_data = *api_data;
	dest_info = &new_api_data->point_data;
	dest_facet_info = &new_api_data->facet_data;

	dest_info->pt_lists = &opl;
	dest_facet_info->facet_list = &ofl;

	//
	//  Set pointers to the beginning of the first two rows of pts.
	//
	src_p1 = (void*) pt_lists->pts.f3d;
	src_p0 = (void*) XGLI_OFFSET(src_p1, col_dim*ipt_size);

	//
	//  Loop through the columns of the quad mesh, generating a tri-
	//  strip for each one.
	//
	row_dim--;
	for (i = 0; i < row_dim; i++) {

	    //
	    //	Now go along each column generating pairs of triangles for
	    //	each quad.
	    //
	    dest_p = (void*) opl.pts.f3d;
	    for (j = 0; j < col_dim; j++) {

		//
		//  Since the source & destination pt types are the same,
		//  we can use a memcpy to transfer the data.
		//
		//  NB: the first flag has to be adjusted to remove the
		//  diagonal introduced by the tristrip - the second does
		//  not as it only controls horizontal and vertical edges
		//  and the format is the same as for tristrip.
		//
		memcpy(dest_p, src_p0, pt_size);
		XGLI_INCR(dest_p, void*, pt_size);

		memcpy(dest_p, src_p1, pt_size);
		XGLI_COPY_FLAG(dest_p, src_p1, dest_info, src_info);
		XGLI_INCR(dest_p, void*, pt_size);

		XGLI_INCR(src_p0, void*, ipt_size);
		XGLI_INCR(src_p1, void*, ipt_size);
	    }

	    if (dest_facet_info->facet_type != XGL_FACET_NONE) {
		dest_p = (void*) ofl.facets.color_facets;
		num = col_dim - 1;
		for (j = 0; j < num; j++) {
		    XGLI_COPY_FACET(dest_p, src_facet_p,
					    dest_facet_info, src_normal_p);
		    XGLI_INCR(dest_p, void*, facet_size);
		    XGLI_COPY_FACET(dest_p, src_facet_p,
					    dest_facet_info, src_normal_p);
		    XGLI_INCR(dest_p, void*, facet_size);

		    XGLI_INCR(src_facet_p, void*, ifacet_size);
		    XGLI_INCR(src_normal_p, Xgl_pt_f3d*, src_normal_step);
		}
	    }

	    itfMgr->li1TriangleStrip(&new_pd);
	}
    } else {

	//
	//  No flag data, so we have to alloc space for the extra word per
	//  point.
	//
	opl.pt_type = (Xgl_pt_type) (pt_lists->pt_type | XGL__FLG);
	pt_size = ipt_size + sizeof(Xgl_usgn32);
	opl.pts.f3d = (Xgl_pt_f3d*) malloc(npts * pt_size);

	//
	//  Now set the point and facet list into the new api-data.  The
	//  pd method will also re-adjust the offsets for us.
	//
	new_pd.setApiData(1, NULL, NULL, NULL, &opl, &ofl);
	new_api_data = new_pd.getApiData();
	dest_info = &new_api_data->point_data;
	dest_facet_info = &new_api_data->facet_data;

	//
	//  Set pointers to the beginning of the first two rows of pts.
	//
	src_p1 = (void*) pt_lists->pts.f3d;
	src_p0 = (void*) XGLI_OFFSET(src_p1, col_dim*ipt_size);

	//
	//  Loop through the columns of the quad mesh, generating a tri-
	//  strip for each one.
	//
	row_dim--;
	for (i = 0; i < row_dim; i++) {

	    //
	    //	Now go along each column generating pairs of triangles for
	    //	each quad.
	    //
	    dest_p = (void*) opl.pts.f3d;
	    for (j = 0; j < col_dim; j++) {
		XGLI_COPY_PT(dest_p, src_p0, dest_info, src_info);
		XGLI_SET_FLAG(dest_p, dest_info,
				XGL_DRAW_PREV_EDGE|XGL_EDGE_IS_INTERNAL);
		XGLI_INCR(dest_p, void*, pt_size);
		XGLI_COPY_PT(dest_p, src_p1, dest_info, src_info);
		XGLI_SET_FLAG(dest_p, dest_info, XGL_DRAW_BOTH_EDGES);
		XGLI_INCR(dest_p, void*, pt_size);

		XGLI_INCR(src_p0, void*, ipt_size);
		XGLI_INCR(src_p1, void*, ipt_size);
	    }

	    if (dest_facet_info->facet_type != XGL_FACET_NONE) {
		dest_p = (void*) ofl.facets.color_facets;
		num = col_dim - 1;
		for (j = 0; j < num; j++) {
		    XGLI_COPY_FACET(dest_p, src_facet_p,
					    dest_facet_info, src_normal_p);
		    XGLI_INCR(dest_p, void*, facet_size);
		    XGLI_COPY_FACET(dest_p, src_facet_p,
					    dest_facet_info, src_normal_p);
		    XGLI_INCR(dest_p, void*, facet_size);

		    XGLI_INCR(src_facet_p, void*, ifacet_size);
		    XGLI_INCR(src_normal_p, Xgl_pt_f3d*, src_normal_step);
		}
	    }

	    itfMgr->li1TriangleStrip(&new_pd);
	}
    }

    XGLI_FREE(opl.pts.f3d);
    if (ofl.facets.color_facets)
	XGLI_FREE(ofl.facets.color_facets);

    return(1);
}
