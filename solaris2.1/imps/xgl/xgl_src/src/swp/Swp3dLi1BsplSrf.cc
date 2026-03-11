/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)SwpCtx3d.cc 1.6     92/01/31 SMI"
 
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/PrimData.h"
#include "xgli/NurbsData.h"
#include "nurbs/XglIf/Nurbs.h"
#include "SwpCtx3dDef.h"

int XglSwpCtx3dDef::li1NurbsSurf(XglNurbsSurfData* data,
				 void*		gcache,
			         Xgl_boolean	do_retained)
{
    XglSwpNurbs nurbs(ctx, viewGrpItf, TRUE);

  if(!gcache) {
    if(data->surface->order_u == 1 || data->surface->order_v == 1) {
        Xgl_pt_list plist;
        XglPrimData mdata;

        plist.pt_type = data->surface->ctrl_pts.pt_type;
        plist.num_pts = data->surface->ctrl_pts.num_pts;
        plist.bbox = NULL;
        if(plist.pt_type == XGL_PT_F3D)
            plist.pts.f3d = data->surface->ctrl_pts.pts.f3d;
        else
            plist.pts.f3h = data->surface->ctrl_pts.pts.f3h;

        mdata.setApiData(1, NULL, NULL, NULL, &plist, NULL);
        ctx->assignCurStrokeAsMarker();
        ((XglItfMgr3d*)(ctx->getItfMgr()))->li1MultiMarker(&mdata, FALSE,
							do_retained);
    }
    else {
        nurbs.setUsrData(data, XGL_GCACHE_NURBS_DYNAMIC, FALSE);
        nurbs.tesselateSurf();
    }
    return(1);
  }
  else{
    nurbs.displayGcacheSurf(gcache);
    return(1);
  }
}
