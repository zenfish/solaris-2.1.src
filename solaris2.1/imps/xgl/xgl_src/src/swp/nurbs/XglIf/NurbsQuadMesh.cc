/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsQuadMesh.cc	1.15	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h"
#include "NurbsQuadMesh.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "NuContext.h"
#include "Nurbs.h"
#include "NurbsCtx.h"
#include "NuOutPoint.h"
#include "NurbsQuadGcache.h"

Xgl_boolean XglSwpNurbsQmesh::light_on = FALSE;
Xgl_surf_color_spline* XglSwpNurbsQmesh::color_spline = NULL;
Xgl_surf_data_spline_list* XglSwpNurbsQmesh::data_spline = NULL; 

XglSwpNurbsQmesh::XglSwpNurbsQmesh()
{
    dim_i = dim_j = 0;
    curr_v = 0;
    pts_buffer = new Xgl_pt_color_normal_flag_f3d[QUAD_BUFFER_SIZE];
    num_alloc_pts = QUAD_BUFFER_SIZE;
}
	
XglSwpNurbsQmesh::~XglSwpNurbsQmesh ()
{
    XGLI_DELETE_ARRAY(pts_buffer);
}

void
XglSwpNurbsQmesh::init (int i, int j, Xgl_nu_edge_flag border_edge[4])
{
    int num_pts = i * j;

    for (int k = 0; k < 4; k++)
        border[k] = border_edge[k];

    dim_i = i;
    dim_j = j;
    curr_i = 0;
    curr_j = 0;
    curr_v = 0;

    plist.num_pts = i * j;
    plist.bbox = NULL;

    if(light_on){
	if(color_spline) {
	    if(num_alloc_pts < num_pts) {
		pts_buffer = (Xgl_pt_color_normal_flag_f3d*)realloc((char*)
		    pts_buffer, num_pts * sizeof(Xgl_pt_color_normal_flag_f3d));
		num_alloc_pts = num_pts;
	    }
            plist.pt_type = XGL_PT_COLOR_NORMAL_FLAG_F3D;
            plist.pts.color_normal_flag_f3d = 
			(Xgl_pt_color_normal_flag_f3d*) pts_buffer;
	}
	else if(data_spline) {
	}
	else {
            if(num_alloc_pts < num_pts) { 
                pts_buffer = (Xgl_pt_color_normal_flag_f3d*)realloc((char*)
                    pts_buffer, num_pts * sizeof(Xgl_pt_color_normal_flag_f3d));
                num_alloc_pts = num_pts; 
            }
            plist.pt_type = XGL_PT_NORMAL_FLAG_F3D;
            plist.pts.normal_flag_f3d = (Xgl_pt_normal_flag_f3d*) pts_buffer;
	}
    }
    else{
	if(color_spline) {
            if(num_alloc_pts < num_pts) {  
                pts_buffer = (Xgl_pt_color_normal_flag_f3d*)realloc((char*) 
                    pts_buffer, num_pts * sizeof(Xgl_pt_color_normal_flag_f3d));                 num_alloc_pts = num_pts;  
            }
            plist.pt_type = XGL_PT_COLOR_FLAG_F3D;
            plist.pts.color_flag_f3d = (Xgl_pt_color_flag_f3d*) pts_buffer;
	}
	else if(data_spline) {
	}
	else {
            if(num_alloc_pts < num_pts) {  
                pts_buffer = (Xgl_pt_color_normal_flag_f3d*)realloc((char*) 
                    pts_buffer, num_pts * sizeof(Xgl_pt_color_normal_flag_f3d));                 num_alloc_pts = num_pts;  
            }
            plist.pt_type = XGL_PT_FLAG_F3D;
            plist.pts.flag_f3d = (Xgl_pt_flag_f3d*) pts_buffer;
	}
    }
}

void
XglSwpNurbsQmesh::send (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt)
{
    int edge_flag;

    if ((curr_i == (dim_i-1)) && (curr_j == (dim_j-1))) 
	    edge_flag = (border[1]? XGL_DRAW_EDGE:XGL_PREV_EDGE_IS_INTERNAL) | 
			(border[2]? XGL_DRAW_PREV_EDGE:XGL_EDGE_IS_INTERNAL);
    else if ((curr_j == 0 && border[3]) || 
		 (curr_j == (dim_j - 1) && curr_i != 0 && border[2]))
	    edge_flag = XGL_DRAW_PREV_EDGE | XGL_EDGE_IS_INTERNAL;
    else if ((curr_i == 0 && border[0]) || 
		 (curr_i == (dim_i - 1) && border[1]))
	    edge_flag = XGL_DRAW_EDGE | XGL_PREV_EDGE_IS_INTERNAL;
    else
	    edge_flag = XGL_EDGE_IS_INTERNAL | XGL_PREV_EDGE_IS_INTERNAL;

    if(((XglSwpNurbsCtx*)CONTEXT)->showtess)
	edge_flag |= XGL_DRAW_EDGE | XGL_DRAW_PREV_EDGE;

    if(light_on) {
        Xgl_pt_f3d& tess_pt = out_pt.inq_tess_pt();
        Xgl_pt_f3d& vector = out_pt.inq_normal();

	if(color_spline) {
            plist.pts.color_normal_flag_f3d[curr_v].x = tess_pt.x;
            plist.pts.color_normal_flag_f3d[curr_v].y = tess_pt.y;
            plist.pts.color_normal_flag_f3d[curr_v].z = tess_pt.z;
            plist.pts.color_normal_flag_f3d[curr_v].normal = vector;
            plist.pts.color_normal_flag_f3d[curr_v].flag = edge_flag;
	    evalColor(uv_pt, 
		    &(plist.pts.color_normal_flag_f3d[curr_v].color));
	}
	else if(data_spline) {
	}
	else {
            plist.pts.normal_flag_f3d[curr_v].x = tess_pt.x;
            plist.pts.normal_flag_f3d[curr_v].y = tess_pt.y;
            plist.pts.normal_flag_f3d[curr_v].z = tess_pt.z;
            plist.pts.normal_flag_f3d[curr_v].normal = vector;
            plist.pts.normal_flag_f3d[curr_v].flag = edge_flag;
	}
    }
    else {
        Xgl_pt_f3d& tess_pt = out_pt.inq_tess_pt();

	if(color_spline) {
            plist.pts.color_flag_f3d[curr_v].x = tess_pt.x;
            plist.pts.color_flag_f3d[curr_v].y = tess_pt.y;
            plist.pts.color_flag_f3d[curr_v].z = tess_pt.z;
            plist.pts.color_flag_f3d[curr_v].flag = edge_flag;
	    evalColor(uv_pt, &(plist.pts.color_flag_f3d[curr_v].color));
	}
	else if(data_spline) {
	}
	else {
            plist.pts.flag_f3d[curr_v].x = tess_pt.x;
            plist.pts.flag_f3d[curr_v].y = tess_pt.y;
            plist.pts.flag_f3d[curr_v].z = tess_pt.z;
            plist.pts.flag_f3d[curr_v].flag = edge_flag;
	}

    }
    curr_v++;
    if (curr_i++ == (dim_i-1)) {
        if(curr_j == (dim_j-1))
	    submit();
	else {
	    curr_j++;
	    curr_i = 0;
	}
    }
}

void
XglSwpNurbsQmesh::submit ()
{
   if (dim_i < 2 || dim_j < 2) return;
	
   if(!gcache) {
       qdata.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, &plist, (Xgl_facet_list*)NULL);
       qdata.setProcessFlags(view_flags);

       ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->pushCurCoordSys();
       ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_LC);

       (XglItfMgr3d*)(((XglContext3d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1QuadrilateralMesh(dim_j, dim_i, &qdata);

       ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->popCurCoordSys();
   }
   else {
	((XglNurbsQuadGcache*)gcache)->add_tess(dim_i, dim_j, plist.pt_type, 
							plist.pts.f3d);
   }
   dim_i = 0; dim_j = 0;
   curr_i = 0; curr_j = 0;
}

static float bspl (int, int, float, float*);

void XglSwpNurbsQmesh::evalColor(Xgl_pt_f2d& uv_pt, Xgl_color* color)
{
    float w = 0.0, ci, cj;
    Xgl_color_homogeneous *cptr;

    cptr = color_spline->colors;

    for(int i = 0; i < color_spline->num_knots_v - 
						color_spline->order_v; i++) {
        ci = bspl(i, (int)(color_spline->order_v), uv_pt.y, 
						color_spline->knot_vector_v);
        for(int j = 0; j < color_spline->num_knots_u - 
						color_spline->order_u; j++) {
            cj = bspl(j, (int)(color_spline->order_u), uv_pt.x, 
						color_spline->knot_vector_u);
            color->rgb.r += cptr->rgbw.r * cj;
            color->rgb.g += cptr->rgbw.g * cj;
            color->rgb.b += cptr->rgbw.b * cj;
            w += cptr++->rgbw.w * cj;
        }
        color->rgb.r += cptr->rgbw.r * ci;
        color->rgb.g += cptr->rgbw.g * ci; 
        color->rgb.b += cptr->rgbw.b * ci; 
        w += cptr++->rgbw.w * ci;
    }
    if(XGLI_EQUAL_ZERO(w, 1e-4)) {
	color->rgb.r = 1.0;
	color->rgb.g = 1.0;
	color->rgb.b = 1.0;
    }
    else {
        color->rgb.r /= w;
        color->rgb.g /= w;
        color->rgb.b /= w;
    }
}


static float 
bspl (int i, int order, float u, float* knots)
{
    float denum, num = 0.0;
 
    if (order == 1) {
        if ((knots[i] <= u) && (u <= knots[i + 1]))
            return (1.0);
        else
            return (0.0);
    } else {
	if(u < knots[i] || u > knots[i + order]) {
	    return (0.0);
	}
	else {
            if ((denum = knots[i + order - 1] - knots[i]) != 0.0)
                num = (u - knots[i]) * bspl (i, order - 1, u, knots) / denum;
            if ((denum = knots[i + order] - knots[i + 1]) != 0.0)
                num += (knots[i + order] - u) * 
			bspl (i + 1, order - 1, u, knots) / denum;
            return (num);
	}
    }
} /* Bspl */
 
 
static float
ebspl (int i, int order, float u, float* knots)
{
    float               denum, num = 0.0;
 
    if (order == 1) {
        if ((knots[i] <= u) && (u <= knots[i + 1]))
            return (1.0);
        else
            return (0.0);
    } else {
        if ((denum = knots[i + order - 1] - knots[i]) != 0.0)
            num = (u - knots[i]) * ebspl (i, order - 1, u, knots) / denum;
        if ((denum = knots[i + order] - knots[i + 1]) != 0.0)
            num += (knots[i + order] - u) * ebspl (i + 1, order - 1, u, knots)/
                denum;
        return (num);
    }
} /* Ebspl */

XglNuQuadGcache* XglSwpNurbsQmesh::new_gcache (Xgl_boolean owner_tess)
{
    return (new XglNurbsQuadGcache(owner_tess));
}
