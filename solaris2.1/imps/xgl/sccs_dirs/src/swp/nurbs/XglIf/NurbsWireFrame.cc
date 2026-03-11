/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsWireFrame.cc 1.14	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h"
#include "NurbsWireFrame.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/ItfMgr2d.h"
#include "NuContext.h"
#include "NurbsCtx.h"
#include "NuOutPoint.h"
#include "NurbsWireGcache.h"
#include <malloc.h>

Xgl_curve_color_spline* XglSwpNurbsMpl::color_spline = NULL;

XglSwpNurbsMpl::XglSwpNurbsMpl()
{
    dim = 0;
    vertex_count = 0;
    plist_count = 0;
    ldata = NULL;
    buffer = (char*)new Xgl_pt_color_f3d[PTS_BUFFER_SIZE];
    plist = new Xgl_pt_list[PLIST_SIZE];
    ldata = new XglPrimData;
    oview_flags = 0;
}

XglSwpNurbsMpl::~XglSwpNurbsMpl()
{
    XGLI_DELETE_ARRAY(buffer);
    XGLI_DELETE(ldata);
    XGLI_DELETE_ARRAY(plist);
}


void
XglSwpNurbsMpl::init (int num)
{
    if(!gcache) {
        if(view_flags != oview_flags || ((vertex_count + num) > 
		PTS_BUFFER_SIZE) || ((plist_count+1) > PLIST_SIZE)) {
	    flush();
            oview_flags = view_flags;
        }
        plist[plist_count].pt_type = XGL_PT_F3D;
        plist[plist_count].num_pts = num;
        plist[plist_count].pts.f3d = &(((Xgl_pt_f3d*) buffer)[vertex_count]);
        dim = 0;
    }
    else {
	XglNurbsWireGcache* gc = (XglNurbsWireGcache*)gcache;
	if(gc->count >= gc->num_plines) {
	    gc->num_plines *= 2;
	    gc->plist = (Xgl_pt_list*)realloc((char*)(gc->plist), 
				gc->num_plines * sizeof(Xgl_pt_list));
	}
	count = gc->count;
	gc->plist[count].pt_type = XGL_PT_F3D;
	gc->plist[count].num_pts = 0;
	gc->plist[count].bbox = NULL;
	gc->plist[count].pts.f3d = new Xgl_pt_f3d[num];
	gc->count++;
    }
}


void
XglSwpNurbsMpl::send (XglNuOutPoint& out_pt)
{

    if(!gcache) {
        ((Xgl_pt_f3d*) buffer)[vertex_count] = out_pt.inq_tess_pt();
        vertex_count++;
	dim++;

        if(plist[plist_count].num_pts == dim) 
	    plist_count++;
    }
    else {
	XglNurbsWireGcache* gc = (XglNurbsWireGcache*)gcache;
	gc->plist[count].pts.f3d[gc->plist[count].num_pts] = 
							out_pt.inq_tess_pt();
	gc->plist[count].num_pts++;
    }
}
   
   
void
XglSwpNurbsMpl::send_array (int num, Xgl_pt_f3d* array, float* uval, 
			    XglNuWireGcache* gcache)
{

    if(!gcache) {
      if(color_spline){
        if(view_flags != oview_flags ||
	   ((vertex_count + num) > PTS_BUFFER_SIZE) || 
	   (plist_count > PLIST_SIZE)) {
	    flush();
	    oview_flags = view_flags;
	}
    	plist[plist_count].pt_type = XGL_PT_COLOR_F3D;
    	plist[plist_count].num_pts = num;
    	plist[plist_count].bbox = NULL;
	plist[plist_count].pts.color_f3d = 
				&(((Xgl_pt_color_f3d*)buffer)[vertex_count]);
        for(int i = 0; i < num; i++) {
	    ((Xgl_pt_color_f3d*)buffer)[vertex_count].x = array[i].x;
	    ((Xgl_pt_color_f3d*)buffer)[vertex_count].y = array[i].y;
	    ((Xgl_pt_color_f3d*)buffer)[vertex_count].z = array[i].z;
	    vertex_count++;
        }
	evalColor(num, uval, plist[plist_count].pts.color_f3d);
      }
      else {
        if(view_flags != oview_flags ||
           (vertex_count + num) > PTS_BUFFER_SIZE*2 ||
	   plist_count > PLIST_SIZE) {
	    flush();
	    oview_flags = view_flags;
	}
    	plist[plist_count].pt_type = XGL_PT_F3D;
    	plist[plist_count].num_pts = num;
    	plist[plist_count].bbox = NULL;
    	plist[plist_count].pts.f3d = &(((Xgl_pt_f3d*)buffer)[vertex_count]);
        for(int i = 0; i < num; i++) {
            ((Xgl_pt_f3d*)buffer)[vertex_count].x = array[i].x;
            ((Xgl_pt_f3d*)buffer)[vertex_count].y = array[i].y;
            ((Xgl_pt_f3d*)buffer)[vertex_count].z = array[i].z;
            vertex_count++; 
        }
      }
      plist_count++;
    }
    else {
	((XglNurbsWireGcache*)gcache)->add_tess((Xgl_usgn32)num, array, uval);
    }

}

void
XglSwpNurbsMpl::send_array2d (int num, Xgl_pt_f2d* array, 
			      XglNuWireGcache* gcache)
{
  if(!gcache) {
    if(view_flags != oview_flags ||
      (vertex_count + num) > PTS_BUFFER_SIZE*3 ||
      plist_count > PLIST_SIZE) {
        flush();
	oview_flags = view_flags;
    }
    plist[plist_count].pt_type = XGL_PT_F2D;
    plist[plist_count].num_pts = num;
    plist[plist_count].bbox = NULL;
    plist[plist_count].pts.f2d = &(((Xgl_pt_f2d*)buffer)[vertex_count]);

    for(int i = 0; i < num; i++) {
        ((Xgl_pt_f2d*)buffer)[vertex_count].x = array[i].x;
        ((Xgl_pt_f2d*)buffer)[vertex_count].y = array[i].y;
        vertex_count++;
    }
    plist_count++;
  }
  else {
      ((XglNurbsWireGcache *) gcache)->add_tess ((Xgl_usgn32)num, array);
  }
}

void 
XglSwpNurbsMpl::flush()
{
    if(vertex_count < 2) return;

    ((XglContext3d*)((XglSwpNurbsCtx*)CONTEXT)->ctx)->assignCurStrokeAsLine();

    ldata->setApiData(plist_count, NULL, NULL, (Xgl_bbox*)NULL, plist, (Xgl_facet_list*)NULL);
    ldata->setProcessFlags(view_flags);

    if(plist[0].pt_type == XGL_PT_F2D) {
        ((XglViewGrp2dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->pushCurCoordSys();
        ((XglViewGrp2dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_DC);
 
        (XglItfMgr2d*)(((XglContext2d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1MultiPolyline(ldata);
 
        ((XglViewGrp2dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->popCurCoordSys();
    }
    else {
        ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->pushCurCoordSys();
        ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_LC);
 
        (XglItfMgr3d*)(((XglContext3d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1MultiPolyline(ldata);
 
        ((XglViewGrp3dItf*)((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf)->popCurCoordSys();
    }
    vertex_count = 0;
    plist_count = 0;
}

float bspl(int, int, float, float*);

void
XglSwpNurbsMpl::evalColor(int num, float* uval, Xgl_pt_color_f3d* cpt)
{
    float w = 0.0, ct;
    Xgl_color color;
    Xgl_color_homogeneous *cptr;

    for (int i = 0; i < num; i++) {
        color.rgb.r = color.rgb.g = color.rgb.b = 0.0; w = 0.0;
        cptr = color_spline->colors;
	for(int j = 0; j < color_spline->num_knots - color_spline->order; j++) {
	    ct = bspl(j, (int)color_spline->order, uval[i], color_spline->knot_vector);
	    color.rgb.r += cptr->rgbw.r * ct;
	    color.rgb.g += cptr->rgbw.g * ct;
	    color.rgb.b += cptr->rgbw.b * ct;
	    w += cptr++->rgbw.w * ct;
	}
	if(XGLI_EQUAL_ZERO(w, 1e-4)) {
	    color.rgb.r = 1.0;
	    color.rgb.g = 1.0;
	    color.rgb.b = 1.0;
	}
	else {
	    color.rgb.r /= w;
	    color.rgb.g /= w;
	    color.rgb.b /= w;
	}
	cpt[i].color = color;
    }
}


float
bspl(int i, int order, float u, float* knots)
{
    float denom, num = 0.0;

    if(order == 1) {
	if((knots[i] <= u) && (u <= knots[i+1]))
	    return (1.0);
	else
	    return (0.0);
    }
    else {
	if(u < knots[i] || u > knots[i+order]) {
		return (0.0);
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
}

XglNuWireGcache* XglSwpNurbsMpl::new_gcache (Xgl_boolean owner_tess)
{
	return (new XglNurbsWireGcache(owner_tess));
}
