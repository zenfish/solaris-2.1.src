
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)Gt3dLi1Mpl.cc 1.15 92/10/23"

#include <xgli/PrimData.h>
#include <xgli/Context2d.h>
#include <xgli/Context3d.h>
#include <xgli/StrokeGroup3d.h>
#include <xgli/RasterWin.h>
#include <xgli/ItfMgr3d.h>
#include <xgli/Drawable.h>

#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx3dGt.h" 
#include "GtUtils.h" 
#include "GtCode.h" 

//
// Device-pipelines Dependent LI1 Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//

int XglDpCtx3dGt::li1MultiPolyline(XglPrimData* pd)
{
    INTRACE("XglDpCtx3dGt::li1MultiPolyline");

//OUTRACE("XglDpCtx3dGt::li1MultiPolyline Not handled");
//return FALSE;

	Xgl_usgn32 chBits, bits;
	XglContext2d *ctx2d = (XglContext2d*)(XglDpCtxShareGt::ctx);
	XglContext3d *ctx3d = (XglContext3d*)(XglDpCtxShareGt::ctx);

	const XglStrokeGroup   *curStroke   = ctx2d->getCurrentStroke();
	const XglStrokeGroup3d *curStroke3d = ctx3d->getCurrentStroke();


	chBits = udTable.getLineGroup();

    handleChanges (LineGroup, chBits, curStroke,
		&XglDpCtxShareGt::handleLineChanges);

    handle3dChanges (Line3dGroup, chBits, curStroke3d,
		&XglDpCtx3dGt::handle3dLineChanges);

	udTable.clearLineGroup (chBits);

	chBits = udTable.getGeneralGroup();

    handleChanges (GeneralGroup, chBits, curStroke,
		&XglDpCtxShareGt::handleGeneralChanges);

	handle3dChanges (General3dGroup, chBits, curStroke3d,
		&XglDpCtx3dGt::handle3dGeneralChanges);

	udTable.clearGeneralGroup (chBits);

	handleViewChanges ();

	hardware->curCtxID = id;


    Xgli_api_data *api_data = pd->getApiData();
    Xgli_api_point_data *p = &api_data->point_data;
    Xgl_pt_list *q = p->pt_lists;

	XglDrawable* drw = itfMgr->getDevice()->getDrawable();
	WIN_LOCK (drw);

    for (int i = 0; i < p->num_pt_lists; i++, q++) {
		if (q->num_pts > 0xFFFF) {
			// TODO:
			continue;
		}
        Xgl_usgn32 opCode = XGLI_DLX_OP_POLYLINE | q->num_pts;
        Xgl_boolean flag = i < (p->num_pt_lists - 1) ? FALSE : TRUE;
		Xgl_usgn32 format;
        switch (q->pt_type) {
            case XGL_PT_F3D:
            // format = q->num_pts < 16 ? HK_LINE_H_XYZ : HK_LINE_XYZ;
			format = HK_LINE_XYZ;
			UpdateState (line_geom_format, HK_LINE_GEOM_FORMAT, format);
            hardware->post3d (opCode, q->num_pts, q->pts.f3d, flag);
            break;

            case XGL_PT_COLOR_F3D:
            // format = q->num_pts<16 ? HK_LINE_H_XYZ_RGB : HK_LINE_XYZ_RGB;
			format = HK_LINE_XYZ_RGB;
			UpdateState (line_geom_format, HK_LINE_GEOM_FORMAT, format);
            hardware->post3d (opCode, q->num_pts, q->pts.color_f3d, flag);
            break;

            case XGL_PT_NORMAL_F3D:
            //format = q->num_pts < 16 ? HK_LINE_H_XYZ : HK_LINE_XYZ;
            format = HK_LINE_XYZ;
			UpdateState (line_geom_format, HK_LINE_GEOM_FORMAT, format);
            hardware->post3d (opCode, q->num_pts, q->pts.normal_f3d, flag);
            break;

            case XGL_PT_FLAG_F3D:
            case XGL_PT_COLOR_FLAG_F3D:
            case XGL_PT_F3H:
            case XGL_PT_DATA_F3D:
            case XGL_PT_COLOR_DATA_F3D:
            case XGL_PT_FLAG_DATA_F3D:
            case XGL_PT_COLOR_FLAG_DATA_F3D:
            case XGL_PT_D3D:
            case XGL_PT_COLOR_D3D:
            case XGL_PT_FLAG_D3D:
            case XGL_PT_COLOR_FLAG_D3D:
            case XGL_PT_D3H:
            case XGL_PT_DATA_D3D:
            case XGL_PT_COLOR_DATA_D3D:
            case XGL_PT_FLAG_DATA_D3D:
            case XGL_PT_COLOR_FLAG_DATA_D3D:
            default:
                OUTRACE("XglDpCtx3dGt::li1MultiPolyline Not handled");
                return FALSE;
        }
    }
	WIN_UNLOCK(drw);
    OUTRACE("XglDpCtx3dGt::li1MultiPolyline Done");
    return TRUE;
}

