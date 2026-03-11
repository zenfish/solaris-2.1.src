/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1BsplCrv.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/PrimData.h"
#include "xgli/NurbsData.h"
#include "nurbs/XglIf/Nurbs.h"
#include "SwpCtx3dDef.h" 

int XglSwpCtx3dDef::li1NurbsCurve(XglNurbsCurveData* data,
				  void*		  gcache,
			          Xgl_boolean	  do_retained)
{
    XglSwpNurbs nurbs(ctx, viewGrpItf, TRUE);

  if(!gcache) {
    if(data->curve->order == 1) {
	Xgl_pt_list plist;
        XglPrimData mdata;

	plist.pt_type = data->curve->ctrl_pts.pt_type;
	plist.num_pts = data->curve->ctrl_pts.num_pts;
	plist.bbox = NULL;
	if(plist.pt_type == XGL_PT_F3D)
	    plist.pts.f3d = data->curve->ctrl_pts.pts.f3d;
	else
	    plist.pts.f3h = data->curve->ctrl_pts.pts.f3h;

        mdata.setApiData(1, NULL, NULL, NULL, &plist, NULL);
        ctx->assignCurStrokeAsMarker();
        ((XglItfMgr3d*)(ctx->getItfMgr()))->li1MultiMarker(&mdata, FALSE,
								do_retained);
    }
    else {
        nurbs.setUsrData(data, XGL_GCACHE_NURBS_DYNAMIC, FALSE);
        ctx->assignCurStrokeAsLine();
        nurbs.tesselateCurv();
    }
    return(1);
  }
  else{
    nurbs.displayGcacheCurve(gcache);
    return(1);
  }
}

