/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsTriGcache.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h" 
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h" 
#include <malloc.h> 
#include "NuGlobal.h"
#include "NurbsTriGcache.h"
#include "NurbsCtx.h"

XglNurbsTriGcache::XglNurbsTriGcache(Xgl_boolean owner_tess)
  : XglNuTriGcache(owner_tess), count(0)
{
    plist.num_pts = 0;
    plist.bbox = NULL;
}

XglNurbsTriGcache::~XglNurbsTriGcache()
{
    if(count)
        XGLI_DELETE_ARRAY(plist.pts.f3d);
}

void XglNurbsTriGcache::init(int)
{
    if(count && owner_of_tess)
        XGLI_DELETE_ARRAY(plist.pts.f3d);
    plist.num_pts = 0;
    count = 0;
}

void XglNurbsTriGcache::add_gcache(XglNuTriGcache*)
{
}

void XglNurbsTriGcache::add_tess(int num_pts, Xgl_pt_type ptype, void* pts)
{
int i;
	plist.pt_type = ptype;
	switch (ptype){
	case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	{
	    if(count < (int)(plist.num_pts) + num_pts) {
	        count = (count + num_pts) * 2;
                plist.pts.color_normal_flag_f3d = 
		    (Xgl_pt_color_normal_flag_f3d*)realloc(
		    (char*)(plist.pts.color_normal_flag_f3d),
		    count * sizeof(Xgl_pt_color_normal_flag_f3d));
	    }
	    Xgl_pt_color_normal_flag_f3d* ptr = 
			&(plist.pts.color_normal_flag_f3d[plist.num_pts]);
	    Xgl_pt_color_normal_flag_f3d* pptr = 
			(Xgl_pt_color_normal_flag_f3d*) pts;
            for(i = 0; i < num_pts; i++, ptr++)
                *ptr = pptr[i];
	    plist.num_pts += num_pts;
	    break;
	}
    	case XGL_PT_NORMAL_FLAG_DATA_F3D:
	{
            if(count < (int)(plist.num_pts) + num_pts) { 
                count = (count + num_pts) * 2;
                plist.pts.normal_flag_data_f3d = 
		    (Xgl_pt_normal_flag_data_f3d*)realloc(
		    (char*)(plist.pts.normal_flag_data_f3d),
                    count * sizeof(Xgl_pt_normal_flag_data_f3d));
            }  
            Xgl_pt_normal_flag_data_f3d* ptr =
                        &(plist.pts.normal_flag_data_f3d[plist.num_pts]);
            Xgl_pt_normal_flag_data_f3d* pptr =
			(Xgl_pt_normal_flag_data_f3d*)pts;
            for(i = 0; i < num_pts; i++, ptr++)
                *ptr = pptr[i];
            plist.num_pts += num_pts;
            break;    
	}
    	case XGL_PT_NORMAL_FLAG_F3D:
	{
            if(count < (int)(plist.num_pts) + num_pts) { 
                count = (count + num_pts) * 2;
                plist.pts.normal_flag_f3d = 
		    (Xgl_pt_normal_flag_f3d*)realloc(
		    (char*)(plist.pts.normal_flag_f3d),
                    count * sizeof(Xgl_pt_normal_flag_f3d));
            }  
            Xgl_pt_normal_flag_f3d* ptr =
                        &(plist.pts.normal_flag_f3d[plist.num_pts]);
            Xgl_pt_normal_flag_f3d* pptr =
			(Xgl_pt_normal_flag_f3d*)pts;
            for(i = 0; i < num_pts; i++, ptr++)
                *ptr = pptr[i];
            plist.num_pts += num_pts;
            break;    
	}
    	case XGL_PT_COLOR_FLAG_F3D:
	{
            if(count < (int)(plist.num_pts) + num_pts) { 
                count = (count + num_pts) * 2;
                plist.pts.color_flag_f3d = 
		    (Xgl_pt_color_flag_f3d*)realloc(
		    (char*)(plist.pts.color_flag_f3d),
                    count * sizeof(Xgl_pt_color_flag_f3d));
            }  
            Xgl_pt_color_flag_f3d* ptr =
                        &(plist.pts.color_flag_f3d[plist.num_pts]);
            Xgl_pt_color_flag_f3d* pptr =
			(Xgl_pt_color_flag_f3d*)pts;
            for(i = 0; i < num_pts; i++, ptr++)
                *ptr = pptr[i];
            plist.num_pts += num_pts;
            break;    
	}
    	case XGL_PT_FLAG_DATA_F3D:
	{
            if(count < (int)(plist.num_pts) + num_pts) { 
                count = (count + num_pts) * 2;
                plist.pts.flag_data_f3d = 
		    (Xgl_pt_flag_data_f3d*)realloc(
		    (char*)(plist.pts.flag_data_f3d),
                    count * sizeof(Xgl_pt_flag_data_f3d));
            }  
            Xgl_pt_flag_data_f3d* ptr =
                        &(plist.pts.flag_data_f3d[plist.num_pts]);
            Xgl_pt_flag_data_f3d* pptr =
			(Xgl_pt_flag_data_f3d*)pts;
            for(i = 0; i < num_pts; i++, ptr++)
                *ptr = pptr[i];
            plist.num_pts += num_pts;
            break;    
	}
    	case XGL_PT_FLAG_F3D:
	{
            if(count < (int)(plist.num_pts) + num_pts) { 
                count = (count + num_pts) * 2;
                plist.pts.flag_f3d = (Xgl_pt_flag_f3d*)realloc(
		    (char*)(plist.pts.flag_f3d),
                    count * sizeof(Xgl_pt_flag_f3d));
            }  
            Xgl_pt_flag_f3d* ptr =
                        &(plist.pts.flag_f3d[plist.num_pts]);
            Xgl_pt_flag_f3d* pptr =
			(Xgl_pt_flag_f3d*)pts;
            for(i = 0; i < num_pts; i++, ptr++)
                *ptr = pptr[i];
            plist.num_pts += num_pts;
            break;    
	}
	}
}

void XglNurbsTriGcache::tessellate(int view_flags)
{
    if(plist.num_pts == 0) return;
    tdata.setApiData(1, NULL, XGLI_RENDER_FLAG_USE_VTX_FLAGS, (Xgl_bbox*)NULL, 
	&plist, (Xgl_facet_list*)NULL);
    
    // No need to process silh edges in case of COMBINED gcache (already done)
    if (CONTEXT->inq_gc_mode() == XGL_GCACHE_NURBS_COMBINED)
       tdata.setProcessFlags(view_flags & ~XGLI_PROCESS_FLAG_SIL_EDGE);
    else
       tdata.setProcessFlags(view_flags);
    
   (XglItfMgr3d*)(((XglContext3d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1TriangleList(&tdata);
}

void XglNurbsTriGcache::done()
{
    if(plist.num_pts > count){
        switch(plist.pt_type) {
	case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	    plist.pts.color_normal_flag_f3d = 
		(Xgl_pt_color_normal_flag_f3d*)realloc((char*)
		(plist.pts.color_normal_flag_f3d), (int)(plist.num_pts) * 
		sizeof(Xgl_pt_color_normal_flag_f3d));
	    break;
	case XGL_PT_NORMAL_FLAG_DATA_F3D:
	    plist.pts.normal_flag_data_f3d = 
		(Xgl_pt_normal_flag_data_f3d*)realloc((char*)
		(plist.pts.normal_flag_data_f3d), (int)(plist.num_pts) * 
		sizeof(Xgl_pt_normal_flag_data_f3d));
	    break;
	case XGL_PT_NORMAL_FLAG_F3D:
	    plist.pts.normal_flag_f3d = 
		(Xgl_pt_normal_flag_f3d*)realloc((char*)
		(plist.pts.normal_flag_f3d), (int)(plist.num_pts) * 
		sizeof(Xgl_pt_normal_flag_f3d));
	    break;
	case XGL_PT_COLOR_FLAG_F3D:
	    plist.pts.color_flag_f3d = 
		(Xgl_pt_color_flag_f3d*)realloc((char*)
		(plist.pts.color_flag_f3d), (int)(plist.num_pts) * 
		sizeof(Xgl_pt_color_flag_f3d));
	    break;
	case XGL_PT_FLAG_DATA_F3D:
	    plist.pts.flag_data_f3d = 
		(Xgl_pt_flag_data_f3d*)realloc((char*)
		(plist.pts.flag_data_f3d), (int)(plist.num_pts) * 
		sizeof(Xgl_pt_flag_data_f3d));
	    break;
	case XGL_PT_FLAG_F3D:
	    plist.pts.flag_f3d = 
		(Xgl_pt_flag_f3d*)realloc((char*)
		(plist.pts.flag_f3d), (int)(plist.num_pts) * 
		sizeof(Xgl_pt_flag_f3d));
	    break;
	}
    }
}
