/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsWireGcache.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/ItfMgr2d.h"
#include "NurbsCtx.h"
#include "NuContext.h"
#include "NurbsWireGcache.h"
#include <malloc.h>

XglNurbsWireGcache::XglNurbsWireGcache(Xgl_boolean owner_tess)
  : XglNuWireGcache (owner_tess), 
    count(0), num_plines(0), plist(NULL)
{
}

XglNurbsWireGcache::~XglNurbsWireGcache()
{
    if (owner_of_tess) {
 	if(count) {
	    if(plist[0].pt_type == XGL_PT_F2D) {
        	for (int i=0; i < count; i++)
          	    XGLI_DELETE_ARRAY(plist[i].pts.f2d);
	    }
	    else {
                for (int i=0; i < count; i++)
                    XGLI_DELETE_ARRAY(plist[i].pts.f3d);
	    }
	}
   }
 
   XGLI_DELETE_ARRAY(plist);
}

void XglNurbsWireGcache::init(int num)
{
    if (count && owner_of_tess) {
        if(plist[0].pt_type == XGL_PT_F2D) {
            for (int i=0; i < count; i++)
                XGLI_DELETE_ARRAY(plist[i].pts.f2d);
        }
        else {
            for (int i=0; i < count; i++)
                XGLI_DELETE_ARRAY(plist[i].pts.f3d);
        }
        XGLI_DELETE_ARRAY(plist);
    }
 
    num_plines = num;
    plist = new Xgl_pt_list[num_plines];

    count = 0;
}

void XglNurbsWireGcache::add_gcache(XglNuWireGcache* gcache)
{
    XglNurbsWireGcache *other = (XglNurbsWireGcache *)gcache;
 
    if(other->plist[0].pt_type == XGL_PT_F2D)
        for (int i=0; i < other->num_plines; i++)
            add_tess (other->plist[i].num_pts, other->plist[i].pts.f2d);
    else
        for (int i=0; i < other->num_plines; i++)
            add_tess (other->plist[i].num_pts, other->plist[i].pts.f3d, NULL);
}

void XglNurbsWireGcache::add_tess(Xgl_usgn32 num, Xgl_pt_f3d *pts, float*)
{
    if (owner_of_tess) {
	plist[count].pt_type = XGL_PT_F3D;
	plist[count].bbox = NULL;
	plist[count].num_pts = num;
        plist[count].pts.f3d = new Xgl_pt_f3d [num];
	for(int i = 0; i < num; i++)
	    plist[count].pts.f3d[i] = pts[i];
    }
    else {
        plist[count].pt_type = XGL_PT_F3D;
        plist[count].num_pts = num;
        plist[count].bbox = NULL;
        plist[count].pts.f3d = pts;
    }
 
    count++;
}

void XglNurbsWireGcache::add_tess(Xgl_usgn32 num, Xgl_pt_f2d *pts)
{
    if (owner_of_tess) {  
        plist[count].pt_type = XGL_PT_F2D; 
        plist[count].bbox = NULL;
        plist[count].num_pts = num; 
        plist[count].pts.f2d = new Xgl_pt_f2d [num];
        for(int i = 0; i < num; i++)
            plist[count].pts.f2d[i] = pts[i]; 
    }
    else {
        plist[count].pt_type = XGL_PT_F2D;
        plist[count].num_pts = num;
        plist[count].bbox = NULL;
        plist[count].pts.f2d = pts;
    }

    count++;
}

void XglNurbsWireGcache::done()
{
    if(num_plines > count) 
	plist = (Xgl_pt_list*)realloc((char*)plist, count * sizeof(Xgl_pt_list));
}

void XglNurbsWireGcache::tessellate(int view_flags)
{
    if(count == 0) return;
    ((XglContext3d*)((XglSwpNurbsCtx*)CONTEXT)->ctx)->assignCurStrokeAsLine();
    ldata.setApiData(count, NULL, NULL, (Xgl_bbox*)NULL, plist, (Xgl_facet_list*)NULL);
    ldata.setProcessFlags(view_flags);
    if(plist[0].pt_type == XGL_PT_F2D)
        (XglItfMgr2d*)(((XglContext2d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1MultiPolyline(&ldata);
    else
        (XglItfMgr3d*)(((XglContext3d*)(((XglSwpNurbsCtx*)CONTEXT)->ctx))->getItfMgr())->li1MultiPolyline(&ldata);
}
