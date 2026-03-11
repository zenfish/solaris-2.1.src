/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Mmk.cc	1.15	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "xgli/Marker.h"
#include "xgli/Utils3d.h"
#include "SwpCtx3dDef.h"
#include "SwpUtils.h"

#define XGLI_BLOCK_SIZE         64

#define XGLI_INCR_BASE(p, n) \
                        XGLI_INCR((p).base_ptr, void*, (p).step_size*(n))

class XglViewGrp3dItf;

extern void xgli_swp_depth_cue_points(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_point_list*);

static Xgl_pt_f3d  out_pts[XGLI_BLOCK_SIZE];
static Xgl_color   out_cols[XGLI_BLOCK_SIZE];


int XglSwpCtx3dDef::li1MultiMarker(XglPrimData* pd,
                                   Xgl_boolean  do_retained)
{
    Xgli_point_list*      ipl;
    Xgli_point_list*      opl;
    Xgli_point_list       in_pl, out_pl;
    Xgli_api_data*        api_data;
    Xgli_api_data         new_api_data;
    Xgli_api_point_data*  pt_data;
    Xgl_pt_list*          pt_list;
    XglLevel*             level0;
    XglLevel*             level1;
    Xgl_usgn32            i, npts, pts_left;
    XglMarker*	 	  marker;
    Xgl_boolean		  depth_cueing;
    int                   status;

    TRACE("Swp::li1MultiMarker");

    //
    //  What about model clipping? If it's enabled, then go ahead and
    //  model clip the mpline, then read the api_data from the new struct
    //  that it fills in.
    //
    api_data = pd->getApiData();
    if (ctx->getModelClipPlaneNum()) {
        if (XgliUtModelClipMarker(ctx, viewGrpItf, api_data, &new_api_data))
	    api_data = &new_api_data;
	else
	    return(0);
    }

    pd->saveLevel();

    //
    //  Get a pointer to level0, but don't initialize the point list(s)
    //  Since we're only going to be dealing with one at a time we can
    //  use the api-data.
    //
    level0 = pd->getCurrentLevel();

    pt_data = &api_data->point_data;
    if (level0->getNumAllocated())
	ipl = level0->getPointLists();
    else {
	ipl = &in_pl;
        level0->setPointLists(ipl);
    }
    level0->setNumPointLists(1);

    //
    //  Set up some constants.
    //
    ipl->pt_type = pt_data->pt_type;
    ipl->geom_ptr.step_size = pt_data->pt_size;
    ipl->color_ptr.step_size = pt_data->pt_size;

    //
    //  Set up output lists
    //
    pd->newLevel(FALSE);
    level1 = pd->getCurrentLevel();
    if (level1->getNumAllocated())
	opl = level1->getPointLists();
    else {
	opl = &out_pl;
        level1->setPointLists(opl);
    }
    opl->pt_type = pt_data->pt_type;
    opl->geom_ptr.base_ptr = (void*) out_pts;
    opl->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
    level1->setNumPointLists(1);
    level1->setInitialized(TRUE);

    marker = ctx->getMarker();

    depth_cueing = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;

    //
    //  Loop over the list of points, concentrating on a limited number
    //  at a time.
    //
    pt_list = pt_data->pt_lists;
    ipl->geom_ptr.base_ptr = (void*) pt_list->pts.f3d;
    ipl->color_ptr.base_ptr = (void*)
		 XGLI_OFFSET(pt_list->pts.f3d, pt_data->color_offset);

    //
    //  Break up the point list up into managable pieces.
    //
    pts_left = pt_list->num_pts;
    for (;;) {

	Xgl_usgn32   nproc, np;

        npts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);
        ipl->current_num_points = npts;
	opl->current_num_points = 0;
	if (ipl->pt_type & XGL__CLR)
	    opl->color_ptr = ipl->color_ptr;
	status = transformMarker3d(ipl, opl);
	nproc = npts - ipl->current_num_points;

	if (status != XGLI_OUTSIDE) {
	    if (opl->current_num_points) {

		//
		// TODO: since there isn't any ctx->getRendering() yet,
		//	we'll just hard-code pick/no-render.
		//
		if (ctx->getPickEnable()) {
		    if (pickMarker(opl)) {
			pd->restoreLevel();
			return(1);
		    }
		} else {
		    if (marker == (XglMarker*) xgl_marker_dot) {
			if (depth_cueing) {
			    opl->color_ptr.base_ptr = out_cols;
			    opl->color_ptr.step_size = sizeof(Xgl_color);
			    xgli_swp_depth_cue_points(ctx, viewGrpItf, opl);
			    opl->pt_type |= XGL__CLR;
			}
		        itfMgr->li2MultiDot(pd, do_retained);
		    } else
		        renderMarkerPline(marker, pd, do_retained);
		}
	    }

	    //
	    //  status == CLIPPED means that a point was outside of the
	    //	viewport.  In this case we'll bump the pointers to one
	    //  past the clipped point, and loop-back to call transform
	    //  again.
	    //
	    if (status == XGLI_CLIPPED) {
		if (opl->current_num_points)
		    nproc++;
		npts = nproc;
	    }
	}

	pts_left -= npts;

	if (pts_left) {
	    XGLI_INCR_BASE(ipl->geom_ptr, npts);
	    XGLI_INCR_BASE(ipl->color_ptr, npts);
	} else
	    break;
    }

    //
    //  Free any data malloc'ed during model clipping
    //
    if (ctx->getModelClipPlaneNum()) {
        pt_list = new_api_data.point_data.pt_lists;
        XGLI_FREE(pt_list->pts.f3d);
        XGLI_FREE(new_api_data.point_data.pt_lists);
    }

    pd->restoreLevel();
    return(1);
}


int  XglSwpCtx3dDef::transformMarker3d(
    Xgli_point_list*   pl0,
    Xgli_point_list*   pl1)
{
    Xgl_matrix_f3d*  m;
    Xgl_pt_f3d*      sp = (Xgl_pt_f3d*) pl0->geom_ptr.base_ptr;
    Xgl_pt_f3d*      dp;
    Xgl_usgn32       step = pl0->geom_ptr.step_size;
    Xgl_usgn32       npts = pl0->current_num_points;
    float            m00, m01, m02, m03;
    float            m10, m11, m12, m13;	// mc to cc
    float            m20, m21, m22, m23;
    float            m30, m31, m32, m33;
    float            xs, ys, zs;		// cc to dc
    float            xf, yf, zf;
    float            x, y, z, w;		// temp point
    int              i, cc, flag;
    Xgl_clip_planes  cplanes = viewGrpItf->getVclipActivity(); 
    Xgl_boolean      use_w = pl0->pt_type & XGL__HOM;
    Xgl_boolean      clip_neg_w = ! ctx->getViewClipPlusWOnly();

    //
    //  Initialize the 4*4 mc_to_cc transform
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getMcToCc()->getMatrix();
    XGLI_LOAD_MC_TO_CC(m);

    //
    //  Likewise for the cc_to_dc
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getCcToDc()->getMatrix();
    XGLI_LOAD_CC_TO_DC(m);

    //
    //  Check the first point and see if it's in or out.
    //
    if (use_w) {
	XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x, y, z, w);
    } else {
        XGLI_TRANSFORM_MC3_TO_CC(sp, x, y, z, w);
    }
    if (clip_neg_w) {
	XGLI_CALCULATE_7BIT_CLIP_CODE(cc, x, y, z, w);
    } else {
	XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
    }
    XGLI_INCR(sp, Xgl_pt_f3d*, step);

    //
    //  Now do the rest of the list, using the result of the 1st point as
    //  a clue as to its nature.
    //
    if (cc) {

	//
	//  The 1st point was outside
	//
	flag = XGLI_OUTSIDE;
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x, y, z, w);
	    } else {
		XGLI_TRANSFORM_MC3_TO_CC(sp, x, y, z, w);
	    }
	    if (clip_neg_w) {
		XGLI_CALCULATE_7BIT_CLIP_CODE(cc, x, y, z, w);
	    } else {
		XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
	    }
	    if (cc == 0) {
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}
    } else {

	//
	//  The 1st point was inside - save it.
	//
	flag = XGLI_INSIDE;
	dp = (Xgl_pt_f3d*) pl1->geom_ptr.base_ptr;
	XGLI_TRANSFORM_CC_TO_DC(dp, x, y, z, w);
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x, y, z, w);
	    } else {
		XGLI_TRANSFORM_MC3_TO_CC(sp, x, y, z, w);
	    }
	    if (clip_neg_w) {
		XGLI_CALCULATE_7BIT_CLIP_CODE(cc, x, y, z, w);
	        if (cc && (cc ^ XGLI_CLIP_WNEG)) {
		    flag = XGLI_CLIPPED;
		    break;
	        }
	    } else {
		XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
	        if (cc) {
		    flag = XGLI_CLIPPED;
		    break;
	        }
	    }
	    XGLI_TRANSFORM_CC_TO_DC(dp, x, y, z, w);
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}

	//
	//  Store the number of points written out and update the pointer.
	//
	pl1->current_num_points = dp - (Xgl_pt_f3d*) pl1->geom_ptr.base_ptr;
	pl1->geom_ptr.current_ptr = (void*) dp;
    }

    //
    //  Update the number of pts in the src list.
    //
    pl0->current_num_points = npts - i;

    return(flag);
}



void XglSwpCtx3dDef::renderMarkerPline(XglMarker*   marker,
                                       XglPrimData* pd,
                                       Xgl_boolean  do_retained)
{
    XglPrimData       new_pd;
    const Xgli_api_data*    marker_desc;
    Xgli_point_list*  ipl;
    XglLevel*         level0;
    Xgl_pt_list*      mk_pl;
    Xgl_pt_list*      pl;
    Xgl_pt_list*      opl;
    Xgl_pt_f3d*       cntr;
    Xgl_pt_f2d*       mp;
    Xgl_usgn32        cntr_step;
    Xgl_usgn32        num_markers;
    Xgl_usgn32        total_pts, total_pt_lists;
    Xgl_usgn32        i, j, k;
    float             scale;

    //
    //  Scope out the input point-list - this is the list of positions at
    //  which the markers are going to be rendered.
    //
    level0 = pd->getCurrentLevel();
    ipl = level0->getPointLists();
    num_markers = ipl->current_num_points;

    //
    //  Grab pointers to the marker description.
    //
    marker_desc = marker->getActualDescription()->getConstApiData();
    total_pt_lists = num_markers * marker_desc->point_data.num_pt_lists;
    total_pts = num_markers * marker_desc->point_data.total_pts;

    //
    //  Set up an output point list
    //
    pl = opl = new Xgl_pt_list[total_pt_lists];
    if (pl == NULL) {
	// TODO: error message here.
	return;
    }

    cntr = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    cntr_step = ipl->geom_ptr.step_size;

    scale = ctx->getMarkerScaleFactor();

    if (ipl->pt_type & XGL__CLR) {

	Xgl_pt_color_f3d*    pts;
	Xgl_pt_color_f3d*    p;
	Xgl_color*           pcolor;
	Xgl_usgn32           pcolor_step;

	pcolor = (Xgl_color*) ipl->color_ptr.base_ptr;
	pcolor_step = ipl->color_ptr.step_size;

	p = pts = new Xgl_pt_color_f3d[total_pts];
	if (p == NULL) {
	    // TODO: error here.
	    XGLI_DELETE_ARRAY(opl);
	    return;
	}

        //
        //  Loop over the number of markers.
        //
        for (i = 0; i < num_markers; i++) {

	    //
	    //  Loop over number of pt-lists in each marker.
	    //
	    mk_pl = marker_desc->point_data.pt_lists;
	    for (j = 0; j < marker_desc->point_data.num_pt_lists; j++, pl++) {

		pl->pt_type = XGL_PT_COLOR_F3D;
		pl->num_pts = mk_pl[j].num_pts;
		pl->pts.color_f3d = p;
		pl->bbox    = NULL;

		//
		//  For each point in each marker point list, scale &
		//  offset it and put it in the output.
		//
		mp = mk_pl[j].pts.f2d;
		for (k = 0; k < mk_pl[j].num_pts; k++, p++, mp++) {
		    p->x = mp->x * scale + cntr->x;
		    p->y = mp->y * scale + cntr->y;
		    p->z = cntr->z;
		    p->color = *pcolor;
		}
	    }
	    XGLI_INCR(cntr, Xgl_pt_f3d*, cntr_step);
	    XGLI_INCR(pcolor, Xgl_color*, pcolor_step);
	}

	new_pd.setApiData(total_pt_lists, NULL, NULL, NULL, opl, NULL);

	viewGrpItf->pushCurCoordSys();
	viewGrpItf->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_DC);
	ctx->assignCurStrokeAsMarker();
	itfMgr->li1MultiPolyline(&new_pd, do_retained);
	viewGrpItf->popCurCoordSys();

	XGLI_DELETE_ARRAY(pts);
    } else {

	Xgl_pt_f3d*    pts;
	Xgl_pt_f3d*    p;

	p = pts = new Xgl_pt_f3d[total_pts];
	if (p == NULL) {
	    // TODO: error here.
	    XGLI_DELETE_ARRAY(opl);
	    return;
	}

        //
        //  Loop over the number of markers.
        //
        for (i = 0; i < num_markers; i++) {

	    //
	    //  Loop over number of pt-lists in each marker.
	    //
	    mk_pl = marker_desc->point_data.pt_lists;
	    for (j = 0; j < marker_desc->point_data.num_pt_lists; j++, pl++) {

		pl->pt_type = XGL_PT_F3D;
		pl->num_pts = mk_pl[j].num_pts;
		pl->pts.f3d = p;
		pl->bbox    = NULL;

		//
		//  For each point in each marker point list, scale &
		//  offset it and put it in the output.
		//
		mp = mk_pl[j].pts.f2d;
		for (k = 0; k < mk_pl[j].num_pts; k++, p++, mp++) {
		    p->x = mp->x * scale + cntr->x;
		    p->y = mp->y * scale + cntr->y;
		    p->z = cntr->z;
		}
	    }
	    XGLI_INCR(cntr, Xgl_pt_f3d*, cntr_step);
	}

	new_pd.setApiData(total_pt_lists, NULL, NULL, NULL, opl, NULL);

	viewGrpItf->pushCurCoordSys();
	viewGrpItf->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_DC);
	ctx->assignCurStrokeAsMarker();
	itfMgr->li1MultiPolyline(&new_pd, do_retained);
	viewGrpItf->popCurCoordSys();

	XGLI_DELETE_ARRAY(pts);
    }

    XGLI_DELETE_ARRAY(opl);
}
