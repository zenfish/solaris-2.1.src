/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsGenTriStrip.cc	1.24	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h"
#include "NurbsGenTriStrip.h"
#include "xgli/ItfMgr3d.h"
#include "Nurbs.h"
#include "NurbsCtx.h"
#include "NuOutPoint.h"
#include "NuGlobal.h"
#include "Isqrt.h"
#include "NurbsTriGcache.h"

#include <math.h>

#define sqr(x)                          ((x)*(x))

Xgl_boolean XglSwpNurbsTlist::light_on = FALSE;
Xgl_surf_color_spline* XglSwpNurbsTlist::color_spline = NULL;
Xgl_surf_data_spline_list* XglSwpNurbsTlist::data_spline = NULL;

// Storage for facet normals. These should be made data members
static Xgl_facet_list flist;
static Xgl_normal_facet     *fnorm_buffer = NULL;
static int facet_count = 0;
static Xgl_boolean do_fnorms = TRUE;
static float *curr_AB_pt[2];


static void
XgliComputeFnorm (Xgl_boolean abc_cw,
	          Xgl_boolean light_on, 
		  float *a, float *b, float *c,
		  Xgl_pt_f3d *normal)

{
   
   Xgl_pt_f3d          a_b, a_c;
   
   XGL_VECTOR_COMPUTE (*(Xgl_pt_f3d *)a, *(Xgl_pt_f3d *)b, a_b);
   XGL_VECTOR_COMPUTE (*(Xgl_pt_f3d *)a, *(Xgl_pt_f3d *)c, a_c);
   
   if (abc_cw)
       XGL_CROSS_PRODUCT (a_c, a_b, *normal);
   else
       XGL_CROSS_PRODUCT (a_b, a_c, *normal);

  

   // Sometimes bcos the triangle may be too thin, the facet normal may
   // be near-zero. In that case, if it is possible, take the average
   // of the 3 vertex normals 

   if (light_on && XGL_VECTOR_IS_ZERO (*normal, 0.01)) {
    
      Xgl_pt_f3d *a_norm = (Xgl_pt_f3d *) (a + 3);
      Xgl_pt_f3d *b_norm = (Xgl_pt_f3d *) (b + 3);
      Xgl_pt_f3d *c_norm = (Xgl_pt_f3d *) (c + 3); 
      normal->x = a_norm->x + b_norm->x + c_norm->x;
      normal->y = a_norm->y + b_norm->y + c_norm->y;
      normal->z = a_norm->z + b_norm->z + c_norm->z;
   } 
        
   XglIsqrt::normalize (*normal);

} // XgliComputeFnorm



XglSwpNurbsTlist::XglSwpNurbsTlist()
{
    oview_flags = 0;
    overflow = FALSE;
    vertex_count = 0;
    send_count = 0;
    
    last_op = sec_last_op = XGL_NU_GTS_SEND_NEW;
    pts_buffer = new Xgl_pt_color_normal_flag_f3d [GTS_BUFFER_SIZE];

    // Facet info
    do_fnorms = TRUE;
    facet_count = 0;
    fnorm_buffer = new Xgl_normal_facet [GTS_BUFFER_SIZE];
    flist.facet_type = XGL_FACET_NORMAL;
    flist.num_facets = 0;
    flist.facets.normal_facets = fnorm_buffer;
    curr_AB_pt[0] = curr_AB_pt[1] = NULL;
}


XglSwpNurbsTlist::~XglSwpNurbsTlist()
{
    XGLI_DELETE_ARRAY(pts_buffer);
    XGLI_DELETE_ARRAY(fnorm_buffer);
}


void
XglSwpNurbsTlist::submit ()
{
    if(send_count < 3) vertex_count -= send_count;
    send_count = 0;
}


void
XglSwpNurbsTlist::flush()
{
    if (vertex_count < 3) return;
    plist.num_pts = vertex_count;
    if (do_fnorms)
	flist.num_facets = facet_count;
    
    if(!gcache) {
 
        tdata.setApiData(1, NULL, XGLI_RENDER_FLAG_USE_VTX_FLAGS,
			 (Xgl_bbox*)NULL, &plist,
			 (do_fnorms ? &flist : (Xgl_facet_list*)NULL) );

	// No need to process silhouette edges (already done)
        tdata.setProcessFlags(view_flags & ~XGLI_PROCESS_FLAG_SIL_EDGE);

        ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->pushCurCoordSys();
        ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_LC);

        (XglItfMgr3d*)(((XglContext3d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1TriangleList(&tdata);

        ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->popCurCoordSys();
    }
    else {
	((XglNurbsTriGcache*)gcache)->add_tess((int)(plist.num_pts), 
		plist.pt_type, plist.pts.f3d);
    }
  
    vertex_count = 0;
    facet_count = 0;
    send_count = 0;
}


void
XglSwpNurbsTlist::send (Xgl_nu_gts_op op,
                      	XglNuOutPoint& out_pt,
			Xgl_pt_f2d& uv_pt,
		      	Xgl_nu_edge_flag edge_flag,
		      	Xgl_nu_edge_flag other_edge_flag)
{
    vertex_flag = 0;
    if (vertex_count == GTS_BUFFER_SIZE) {
	overflow = TRUE;
        flush ();
        init (a_b_new_cw_flag);
    }

    if(edge_flag == XGL_NU_EDGE_EXTERNAL_ON) {
	if(last_op == op)
            	vertex_flag = XGL_DRAW_EDGE;
	else
            	vertex_flag = XGL_DRAW_PREV_EDGE;
    }
    else if(edge_flag == XGL_NU_EDGE_INTERNAL) {
	if(last_op == op)
                vertex_flag = XGL_EDGE_IS_INTERNAL;
	else
                vertex_flag |= XGL_PREV_EDGE_IS_INTERNAL;
    }

    if(other_edge_flag == XGL_NU_EDGE_EXTERNAL_ON) {
	if(last_op == op)
                vertex_flag |= XGL_DRAW_PREV_EDGE;
	else
                vertex_flag |= XGL_DRAW_EDGE;
    }
    else if(other_edge_flag == XGL_NU_EDGE_INTERNAL) {
	if(last_op == op)
                vertex_flag |= XGL_PREV_EDGE_IS_INTERNAL;
	else
                vertex_flag |= XGL_EDGE_IS_INTERNAL;
    }

    if(((XglSwpNurbsCtx*)CONTEXT)->showtess)
        vertex_flag |= XGL_DRAW_EDGE | XGL_DRAW_PREV_EDGE;

    if (send_count == 0)
        if ((a_b_new_cw_flag &&   op == XGL_NU_GTS_SEND_A) ||
            (! a_b_new_cw_flag && op == XGL_NU_GTS_SEND_B))
           vertex_flag |= XGL_FACE_IS_CCW;
      
           
    if(send_count > 2) {

	if(sec_last_op != last_op)
    	    vertex_flag |= XGL_TRIANGLE_STRIP;
        else
    	    vertex_flag |= XGL_TRIANGLE_STAR;

    }


    // Set the point (and normal/color)

    float *curr_pt;
    if(light_on) {
        Xgl_pt_f3d& tess_pt = out_pt.inq_tess_pt();
        Xgl_pt_f3d& vector = out_pt.inq_normal();
		
	if(color_spline) {
	   plist.pts.color_normal_flag_f3d[vertex_count].x = tess_pt.x;
	   plist.pts.color_normal_flag_f3d[vertex_count].y = tess_pt.y;
	   plist.pts.color_normal_flag_f3d[vertex_count].z = tess_pt.z;
           plist.pts.color_normal_flag_f3d[vertex_count].normal = vector;
           plist.pts.color_normal_flag_f3d[vertex_count].flag = vertex_flag;
	   evalColor(uv_pt, &(plist.pts.color_normal_flag_f3d[vertex_count].color));
	   curr_pt = & plist.pts.color_normal_flag_f3d[vertex_count].x;
	   
	}
	else if(data_spline) {
	}
	else {
	   plist.pts.normal_flag_f3d[vertex_count].x = tess_pt.x;
	   plist.pts.normal_flag_f3d[vertex_count].y = tess_pt.y;
	   plist.pts.normal_flag_f3d[vertex_count].z = tess_pt.z;
	   plist.pts.normal_flag_f3d[vertex_count].normal = vector;
	   plist.pts.normal_flag_f3d[vertex_count].flag = vertex_flag;
	   curr_pt = & plist.pts.normal_flag_f3d[vertex_count].x;
	}
    
    }
    else {
        Xgl_pt_f3d& tess_pt = out_pt.inq_tess_pt();

	if(color_spline) {
            plist.pts.color_flag_f3d[vertex_count].x = tess_pt.x;
            plist.pts.color_flag_f3d[vertex_count].y = tess_pt.y;
            plist.pts.color_flag_f3d[vertex_count].z = tess_pt.z;
	    plist.pts.color_flag_f3d[vertex_count].flag = vertex_flag;
	    evalColor(uv_pt, &(plist.pts.color_flag_f3d[vertex_count].color));
	   curr_pt = & plist.pts.color_flag_f3d[vertex_count].x;
	}
	else if(data_spline) {
	}
	else {
            plist.pts.flag_f3d[vertex_count].x = tess_pt.x;
            plist.pts.flag_f3d[vertex_count].y = tess_pt.y;
            plist.pts.flag_f3d[vertex_count].z = tess_pt.z;
	    plist.pts.flag_f3d[vertex_count].flag = vertex_flag;
	    curr_pt = & plist.pts.flag_f3d[vertex_count].x;
	}
    
    }

    
    // Compute facet normals if needed

    if (do_fnorms && send_count > 1) {

	XgliComputeFnorm (a_b_new_cw_flag,
                          light_on,
			  curr_AB_pt[XGL_NU_GTS_SEND_A],
			  curr_AB_pt[XGL_NU_GTS_SEND_B],
			  curr_pt,
			  & fnorm_buffer[facet_count].normal);
	facet_count++;
     }

    curr_AB_pt[op] = curr_pt;
			 
    vertex_count++;
    send_count ++;
    sec_last_op = last_op;
    last_op = op;

}



void
XglSwpNurbsTlist::init (Xgl_boolean a_b_new_cw_flag1)
{
   a_b_new_cw_flag = a_b_new_cw_flag1;


   if(light_on){
     if(color_spline) {
	if(overflow){
	    plist.pts.color_normal_flag_f3d[vertex_count].x = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-2].x;
	    plist.pts.color_normal_flag_f3d[vertex_count].y = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-2].y;
	    plist.pts.color_normal_flag_f3d[vertex_count].z = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-2].z;
	    plist.pts.color_normal_flag_f3d[vertex_count].color = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-2].color;
	    plist.pts.color_normal_flag_f3d[vertex_count].normal = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-2].normal;
	    plist.pts.color_normal_flag_f3d[vertex_count++].flag = 0;

	    plist.pts.color_normal_flag_f3d[vertex_count].x = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-1].x;
	    plist.pts.color_normal_flag_f3d[vertex_count].y = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-1].y;
	    plist.pts.color_normal_flag_f3d[vertex_count].z = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-1].z;
	    plist.pts.color_normal_flag_f3d[vertex_count].color = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-1].color;
	    plist.pts.color_normal_flag_f3d[vertex_count].normal = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-1].normal;
	    plist.pts.color_normal_flag_f3d[vertex_count++].flag = 
		plist.pts.color_normal_flag_f3d[GTS_BUFFER_SIZE-1].flag;

	    overflow = FALSE;
	}
        else if(vertex_count == 0) {
	    plist.pt_type = XGL_PT_COLOR_NORMAL_FLAG_F3D;
	    plist.pts.color_normal_flag_f3d = 
		(Xgl_pt_color_normal_flag_f3d*) pts_buffer;
	}
     }
     else if(data_spline) {
	plist.pt_type = XGL_PT_NORMAL_FLAG_DATA_F3D;
        // TODO: data mapping
     }
     else{
	if(overflow){
	    plist.pts.normal_flag_f3d[vertex_count].x = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-2].x;
	    plist.pts.normal_flag_f3d[vertex_count].y = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-2].y;
	    plist.pts.normal_flag_f3d[vertex_count].z = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-2].z;
	    plist.pts.normal_flag_f3d[vertex_count].normal = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-2].normal;
	    plist.pts.normal_flag_f3d[vertex_count++].flag = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-2].flag;

	    plist.pts.normal_flag_f3d[vertex_count].x = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-1].x;
	    plist.pts.normal_flag_f3d[vertex_count].y = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-1].y;
	    plist.pts.normal_flag_f3d[vertex_count].z = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-1].z;
	    plist.pts.normal_flag_f3d[vertex_count].normal = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-1].normal;
	    plist.pts.normal_flag_f3d[vertex_count++].flag = 
			plist.pts.normal_flag_f3d[GTS_BUFFER_SIZE-1].flag;

	    overflow = FALSE;
	}
        else if(vertex_count == 0) {
	    plist.pt_type = XGL_PT_NORMAL_FLAG_F3D;
	    plist.pts.normal_flag_f3d = (Xgl_pt_normal_flag_f3d*) pts_buffer;
	}
     }
   }
   else{
     if(color_spline) {
	if(overflow){
            plist.pts.color_flag_f3d[vertex_count].x = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-2].x;
            plist.pts.color_flag_f3d[vertex_count].y = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-2].y;
            plist.pts.color_flag_f3d[vertex_count].z = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-2].z;
            plist.pts.color_flag_f3d[vertex_count].color =
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-2].color;
            plist.pts.color_flag_f3d[vertex_count++].flag = 0;
            plist.pts.color_flag_f3d[vertex_count].x = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-1].x;
            plist.pts.color_flag_f3d[vertex_count].y = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-1].y;
            plist.pts.color_flag_f3d[vertex_count].z = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-1].z;
            plist.pts.color_flag_f3d[vertex_count].color =
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-1].color;
            plist.pts.color_flag_f3d[vertex_count++].flag = 
			plist.pts.color_flag_f3d[GTS_BUFFER_SIZE-1].flag;
	    overflow = FALSE;
	}
        else if(vertex_count == 0) {
	    plist.pt_type = XGL_PT_COLOR_FLAG_F3D;
	    plist.pts.color_flag_f3d = (Xgl_pt_color_flag_f3d*) pts_buffer;
	}
     }
     else if(data_spline) {
	plist.pt_type = XGL_PT_FLAG_DATA_F3D;
     }
     else {
	if(overflow){
            plist.pts.flag_f3d[vertex_count].x = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-2].x;
            plist.pts.flag_f3d[vertex_count].y = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-2].y;
            plist.pts.flag_f3d[vertex_count].z = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-2].z;
            plist.pts.flag_f3d[vertex_count++].flag = 0;
            plist.pts.flag_f3d[vertex_count].x = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-1].x;
            plist.pts.flag_f3d[vertex_count].y = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-1].y;
            plist.pts.flag_f3d[vertex_count].z = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-1].z;
            plist.pts.flag_f3d[vertex_count++].flag = 
			plist.pts.flag_f3d[GTS_BUFFER_SIZE-1].flag;
	    overflow = FALSE;
	}
        else if(vertex_count == 0) {
	    plist.pt_type = XGL_PT_FLAG_F3D;
	    plist.pts.flag_f3d = (Xgl_pt_flag_f3d*) pts_buffer;
	}
     }
   }
   if(oview_flags != view_flags) {
       flush ();
       oview_flags = view_flags;
   }

}


static float bspl (int, int, float, float*);

void XglSwpNurbsTlist::evalColor(Xgl_pt_f2d& uv_pt, Xgl_color* color)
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
    float denom, num = 0.0;
 
    if (order == 1) {
        if ((knots[i] <= u) && (u <= knots[i + 1]))
            return (1.0);
        else
            return (0.0);
    } else {
	if(u < knots[i] || u > knots[i + order]) {
	    return(0.0);
	}
	else {
            if ((denom = knots[i + order - 1] - knots[i]) != 0.0)
                num = (u - knots[i]) * bspl (i, order - 1, u, knots) / denom;
            if ((denom = knots[i + order] - knots[i + 1]) != 0.0)
                num += (knots[i + order] - u) * 
			bspl (i + 1, order - 1, u, knots) / denom;
            return (num);
	}
    }
} /* Bspl */
 
 
static float
ebspl (int i, int order, float u, float* knots)
{
    float               denom, num = 0.0;
 
    if (order == 1) {
        if ((knots[i] <= u) && (u <= knots[i + 1]))
            return (1.0);
        else
            return (0.0);
    } else {
        if ((denom = knots[i + order - 1] - knots[i]) != 0.0)
            num = (u - knots[i]) * ebspl (i, order - 1, u, knots) / denom;
        if ((denom = knots[i + order] - knots[i + 1]) != 0.0)
            num += (knots[i + order] - u) * ebspl (i + 1, order - 1, u, knots)/
		denom;
        return (num);
    }
} /* Ebspl */

XglNuTriGcache* XglSwpNurbsTlist::new_gcache (Xgl_boolean owner_tess)
{
    return (new XglNurbsTriGcache(owner_tess));
}
