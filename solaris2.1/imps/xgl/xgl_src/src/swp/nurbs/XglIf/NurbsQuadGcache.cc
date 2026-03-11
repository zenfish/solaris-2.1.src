/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsQuadGcache.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "NuGlobal.h"
#include "NurbsQuadGcache.h"
#include "NurbsCtx.h"
#include <malloc.h>

XglNurbsQuadGcache::XglNurbsQuadGcache(Xgl_boolean owner_tess)
  : XglNuQuadGcache(owner_tess),
    count(0), plist(NULL), dim_i(NULL), dim_j(NULL)
{
}

XglNurbsQuadGcache::~XglNurbsQuadGcache()
{
    if(count) {
	for(int i = 0; i < count; i++)
	    XGLI_DELETE_ARRAY(plist[count].pts.f3d);
    }
    XGLI_DELETE_ARRAY(plist);
    XGLI_DELETE_ARRAY(dim_i);
    XGLI_DELETE_ARRAY(dim_j);
}

void XglNurbsQuadGcache::init(int num)
{
    if(num_quad && owner_of_tess){
	if(count)
	    for(int i = 0; i < count; i++)
	        XGLI_DELETE_ARRAY(plist[i].pts.f3d);
	XGLI_DELETE_ARRAY(plist);
	XGLI_DELETE_ARRAY(dim_i);
	XGLI_DELETE_ARRAY(dim_j);
    }
    num_quad = num;
    plist = new Xgl_pt_list[num_quad];
    dim_i = new int[num_quad];
    dim_j = new int[num_quad];
    count = 0;
}
 
void XglNurbsQuadGcache::add_gcache(XglNuQuadGcache*)
{
}

void XglNurbsQuadGcache::tessellate(int view_flags)
{
    if(count == 0) return;
    for(int i = 0; i < count; i++){
        qdata.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, &(plist[i]),
            (Xgl_facet_list*)NULL);
	qdata.setProcessFlags(view_flags);
        (XglItfMgr3d*)(((XglContext3d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1QuadrilateralMesh(dim_j[i], dim_i[i], &qdata);
    }
}

void XglNurbsQuadGcache::done()
{
    if(count < num_quad){
	plist = (Xgl_pt_list*)realloc((char*)plist, count * sizeof(Xgl_pt_list));
	dim_i = (int*)realloc((char*)dim_i, count * sizeof(int));
	dim_j = (int*)realloc((char*)dim_j, count * sizeof(int));
    }
}

void XglNurbsQuadGcache::add_tess(int dimi, int dimj, Xgl_pt_type ptype, 
								void* pts)
{
int i;
    plist[count].pt_type = ptype;
    plist[count].bbox = NULL;
    dim_i[count] = dimi;
    dim_j[count] = dimj;
    plist[count].num_pts = dimi * dimj;
    switch(ptype) {
	case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	{
	    Xgl_pt_color_normal_flag_f3d* ptr;
	    ptr = plist[count].pts.color_normal_flag_f3d = new 
			Xgl_pt_color_normal_flag_f3d[plist[count].num_pts];
            Xgl_pt_color_normal_flag_f3d* pptr =
                        (Xgl_pt_color_normal_flag_f3d*) pts;
	    for(i = 0; i < plist[count].num_pts; i++) 
		*ptr++ = *pptr++;
	    break;
	}
	case XGL_PT_NORMAL_FLAG_DATA_F3D:
	{
            Xgl_pt_normal_flag_data_f3d* ptr;
            ptr = plist[count].pts.normal_flag_data_f3d = new 
                        Xgl_pt_normal_flag_data_f3d[plist[count].num_pts];
            Xgl_pt_normal_flag_data_f3d* pptr = 
                        (Xgl_pt_normal_flag_data_f3d*) pts;
            for(i = 0; i < plist[count].num_pts; i++) 
                *ptr++ = *pptr++;
	    break;
	}
	case XGL_PT_NORMAL_FLAG_F3D:
	{
            Xgl_pt_normal_flag_f3d* ptr;
            ptr = plist[count].pts.normal_flag_f3d = new 
                        Xgl_pt_normal_flag_f3d[plist[count].num_pts];
            Xgl_pt_normal_flag_f3d* pptr = 
                        (Xgl_pt_normal_flag_f3d*) pts;
            for(i = 0; i < plist[count].num_pts; i++) 
                *ptr++ = *pptr++;
	    break;    
	}
	case XGL_PT_COLOR_FLAG_F3D:
	{
            Xgl_pt_color_flag_f3d* ptr;
            ptr = plist[count].pts.color_flag_f3d = new 
                        Xgl_pt_color_flag_f3d[plist[count].num_pts];
            Xgl_pt_color_flag_f3d* pptr = 
                        (Xgl_pt_color_flag_f3d*) pts;
            for(i = 0; i < plist[count].num_pts; i++) 
                *ptr++ = *pptr++;
	    break;    
	}
	case XGL_PT_FLAG_DATA_F3D:
	{
            Xgl_pt_flag_data_f3d* ptr;
            ptr = plist[count].pts.flag_data_f3d = new 
                        Xgl_pt_flag_data_f3d[plist[count].num_pts];
            Xgl_pt_flag_data_f3d* pptr = 
                        (Xgl_pt_flag_data_f3d*) pts;
            for(i = 0; i < plist[count].num_pts; i++) 
                *ptr++ = *pptr++;
            break;    
	}
	case XGL_PT_FLAG_F3D:
	{
            Xgl_pt_flag_f3d* ptr;
            ptr = plist[count].pts.flag_f3d = new 
                        Xgl_pt_flag_f3d[plist[count].num_pts];
            Xgl_pt_flag_f3d* pptr = 
                        (Xgl_pt_flag_f3d*) pts;
            for(i = 0; i < plist[count].num_pts; i++) 
                *ptr++ = *pptr++;
            break;    
	}
    }
    count++;
}
