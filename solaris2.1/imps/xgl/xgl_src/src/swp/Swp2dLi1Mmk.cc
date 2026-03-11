/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Mmk.cc	1.12	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Transform.h"
#include "xgli/Marker.h"
#include "SwpCtx2dDef.h"
#include "SwpUtils.h"

#define XGLI_BLOCK_SIZE         64

#define XGLI_INCR_BASE(p, n) \
                        XGLI_INCR((p).base_ptr, void*, (p).step_size*(n))


static Xgl_pt_i2d  out_pts[XGLI_BLOCK_SIZE];
static Xgl_color   out_cols[XGLI_BLOCK_SIZE];


int XglSwpCtx2dDef::li1MultiMarker(XglPrimData* pd,
                                   Xgl_boolean  do_retained)
{
    Xgli_point_list*      ipl;
    Xgli_point_list*      opl;
    Xgli_point_list       in_pl, out_pl;
    Xgli_api_data*        api_data;
    Xgli_api_point_data*  pt_data;
    Xgl_pt_list*          pt_list;
    XglLevel*             level0;
    XglLevel*             level1;
    Xgl_usgn32            i, npts, pts_left;
    XglMarker*	 	  marker;
    int                   status;
    int                   (XglSwpCtx2dDef::*xform)(
                                   Xgli_point_list*, Xgli_point_list*);

    TRACE("SwpCtx2dDef::li1MultiMarker");

    pd->saveLevel();

    //
    //  Get a pointer to level0, but don't initialize the point list(s)
    //  Since we're only going to be dealing with one at a time we can
    //  use the api-data.
    //
    level0 = pd->getCurrentLevel();
    api_data = pd->getApiData();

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
    opl->geom_ptr.step_size = sizeof(Xgl_pt_i2d);
    level1->setNumPointLists(1);
    level1->setInitialized(TRUE);

    marker = ctx->getMarker();

    //
    //  Loop over the list of points, concentrating on a limited number
    //  at a time.
    //
    pt_list = pt_data->pt_lists;
    ipl->geom_ptr.base_ptr = (void*) pt_list->pts.f2d;
    ipl->color_ptr.base_ptr = (void*)
		 XGLI_OFFSET(pt_list->pts.f2d, pt_data->color_offset);

    //
    //  Pick an apropriate transform routine based on the pt type
    //  NB: If anyone copies/modifies this compare, you have to
    //      and with XGL_FLT.  XGL_INT == 0, so it won't work.
    //
    if (ipl->pt_type & XGL_FLT)
        xform = XglSwpCtx2dDef::transformMarkerF2d;
    else
        xform = XglSwpCtx2dDef::transformMarkerI2d;

    //
    //  Break up the point list up into managable pieces.
    //
    pts_left = pt_list->num_pts;
    for (;;) {

	Xgl_usgn32   nproc, np;

        npts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);
        ipl->current_num_points = npts;
	opl->geom_ptr.base_ptr = (void*) out_pts;
	opl->current_num_points = 0;
	if (ipl->pt_type & XGL__CLR)
	    opl->color_ptr = ipl->color_ptr;

	status = (this->*xform)(ipl, opl);
	nproc = npts - ipl->current_num_points;

	if (status != XGLI_OUTSIDE) {
	    if (opl->current_num_points) {
		//
		// TODO: check ctx->getRendering
		//
		if (ctx->getPickEnable()) {
		   if (pickMarker(opl)) {
		      pd->restoreLevel();
		      return 1;
		   }
		} else
		if (marker == (XglMarker*) xgl_marker_dot)
		    itfMgr->li2MultiDot(pd, FALSE, do_retained);
		else
		    renderMarkerPline(marker, pd, do_retained);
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

    pd->restoreLevel();
    return(1);
}


int  XglSwpCtx2dDef::transformMarkerF2d(
    Xgli_point_list*   pl0,
    Xgli_point_list*   pl1)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    Xgl_pt_f2d*      sp = (Xgl_pt_f2d*) pl0->geom_ptr.base_ptr;
    Xgl_pt_i2d*      dp;
    Xgl_usgn32       step = pl0->geom_ptr.step_size;
    Xgl_usgn32       npts = pl0->current_num_points;
    float            m00, m01, m02;
    float            m10, m11, m12;	// mc-to-dc
    float            m20, m21, m22;
    float            xmin, xmax;
    float            ymin, ymax;
    float            x, y, w;
    int              i, cc, flag;
    Xgl_boolean      use_w = pl0->pt_type & XGL__HOM;

    //
    //  Initialize the 3*3 mc_to_cc transform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);
    if (use_w) {
	m02 = (*m)[0][2];
	m12 = (*m)[1][2];
	m22 = (*m)[2][2];
    }

    //
    //  Likewise for the view bounds
    //
    xmin = bounds.xmin;
    xmax = bounds.xmax;
    ymin = bounds.ymin;
    ymax = bounds.ymax;

    //
    //  Check the first point and see if it's in or out.
    //
    if (use_w) {
        XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)sp), x, y, w);
	XGLI_W_DIVIDE_F2H(x, y, w);
    } else {
	XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
    }
    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
    XGLI_INCR(sp, Xgl_pt_f2d*, step);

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
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)sp), x, y, w);
		XGLI_W_DIVIDE_F2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc == 0) {
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_INCR(sp, Xgl_pt_f2d*, step);
	}
    } else {

	//
	//  The 1st point was inside - save it.
	//
	flag = XGLI_INSIDE;
	dp = (Xgl_pt_i2d*) pl1->geom_ptr.base_ptr;
	XGLI_SAVE_POINT(dp, x, y);
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)sp), x, y, w);
		XGLI_W_DIVIDE_F2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc) {
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_SAVE_POINT(dp, x, y);
	    XGLI_INCR(sp, Xgl_pt_f2d*, step);
	}

	//
	//  Store the number of points written out and update the pointer.
	//
	pl1->current_num_points = dp - (Xgl_pt_i2d*) pl1->geom_ptr.base_ptr;
	pl1->geom_ptr.current_ptr = (void*) dp;
    }

    //
    //  Update the number of pts in the src list.
    //
    pl0->current_num_points = npts - i;

    return(flag);
}


int  XglSwpCtx2dDef::transformMarkerI2d(
    Xgli_point_list*   pl0,
    Xgli_point_list*   pl1)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    Xgl_pt_i2d*      sp = (Xgl_pt_i2d*) pl0->geom_ptr.base_ptr;
    Xgl_pt_i2d*      dp;
    Xgl_usgn32       step = pl0->geom_ptr.step_size;
    Xgl_usgn32       npts = pl0->current_num_points;
    float            m00, m01, m02;
    float            m10, m11, m12;	// mc-to-dc
    float            m20, m21, m22;
    int              xmin, xmax;
    int              ymin, ymax;
    int              x, y, w;
    int              i, cc, flag;
    Xgl_boolean      use_w = pl0->pt_type & XGL__HOM;

    //
    //  Initialize the 3*3 mc_to_cc transform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);
    if (use_w) {
	m02 = (*m)[0][2];
	m12 = (*m)[1][2];
	m22 = (*m)[2][2];
    }

    //
    //  Likewise for the view bounds
    //
    xmin = bounds.xmin;
    xmax = bounds.xmax;
    ymin = bounds.ymin;
    ymax = bounds.ymax;

    //
    //  Check the first point and see if it's in or out.
    //
    if (use_w) {
	XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_i2h*)sp), x, y, w);
	XGLI_W_DIVIDE_I2H(x, y, w);
    } else {
	XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
    }
    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
    XGLI_INCR(sp, Xgl_pt_i2d*, step);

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
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_i2h*)sp), x, y, w);
		XGLI_W_DIVIDE_I2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc == 0) {
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_INCR(sp, Xgl_pt_i2d*, step);
	}
    } else {

	//
	//  The 1st point was inside - save it.
	//
	flag = XGLI_INSIDE;
	dp = (Xgl_pt_i2d*) pl1->geom_ptr.base_ptr;
	XGLI_SAVE_POINT(dp, x, y);
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_i2h*)sp), x, y, w);
		XGLI_W_DIVIDE_I2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc) {
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_SAVE_POINT(dp, x, y);
	    XGLI_INCR(sp, Xgl_pt_i2d*, step);
	}

	//
	//  Store the number of points written out and update the pointer.
	//
	pl1->current_num_points = dp - (Xgl_pt_i2d*) pl1->geom_ptr.base_ptr;
	pl1->geom_ptr.current_ptr = (void*) dp;
    }

    //
    //  Update the number of pts in the src list.
    //
    pl0->current_num_points = npts - i;

    return(flag);
}


int  XglSwpCtx2dDef::transformMarkerF2h(
    Xgli_point_list*,
    Xgli_point_list*)
{
    return(0);
}


int  XglSwpCtx2dDef::transformMarkerI2h(
    Xgli_point_list*,
    Xgli_point_list*)
{
    return(0);
}


void XglSwpCtx2dDef::renderMarkerPline(XglMarker*   marker,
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
    Xgl_pt_i2d*       cntr;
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

    cntr = (Xgl_pt_i2d*) ipl->geom_ptr.base_ptr;
    cntr_step = ipl->geom_ptr.step_size;

    scale = ctx->getMarkerScaleFactor();

    if (ipl->pt_type & XGL__CLR) {

	Xgl_pt_color_i2d*    pts;
	Xgl_pt_color_i2d*    p;
	Xgl_color*           pcolor;
	Xgl_usgn32           pcolor_step;

	pcolor = (Xgl_color*) ipl->color_ptr.base_ptr;
	pcolor_step = ipl->color_ptr.step_size;

	p = pts = new Xgl_pt_color_i2d[total_pts];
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

		pl->pt_type = XGL_PT_COLOR_I2D;
		pl->num_pts = mk_pl[j].num_pts;
		pl->pts.color_i2d = p;
		pl->bbox    = NULL;

		//
		//  For each point in each marker point list, scale &
		//  offset it and put it in the output.
		//
		mp = mk_pl[j].pts.f2d;
		for (k = 0; k < mk_pl[j].num_pts; k++, p++, mp++) {
		    p->x = (int)(mp->x * scale) + cntr->x;
		    p->y = (int)(mp->y * scale) + cntr->y;
		    p->color = *pcolor;
		}
	    }
	    XGLI_INCR(cntr, Xgl_pt_i2d*, cntr_step);
	    XGLI_INCR(pcolor, Xgl_color*, pcolor_step);
	}

	new_pd.setApiData(total_pt_lists, NULL, NULL, NULL, opl, NULL);

	viewGrpItf->pushCurCoordSys();
	viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_DC);
	ctx->assignCurStrokeAsMarker();
	itfMgr->li1MultiPolyline(&new_pd, FALSE, do_retained);
	viewGrpItf->popCurCoordSys();

	XGLI_DELETE_ARRAY(pts);
    } else {

	Xgl_pt_i2d*    pts;
	Xgl_pt_i2d*    p;

	p = pts = new Xgl_pt_i2d[total_pts];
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

		pl->pt_type = XGL_PT_I2D;
		pl->num_pts = mk_pl[j].num_pts;
		pl->pts.i2d = p;
		pl->bbox    = NULL;

		//
		//  For each point in each marker point list, scale &
		//  offset it and put it in the output.
		//
		mp = mk_pl[j].pts.f2d;
		for (k = 0; k < mk_pl[j].num_pts; k++, p++, mp++) {
		    p->x = (int)(mp->x * scale) + cntr->x;
		    p->y = (int)(mp->y * scale) + cntr->y;
		}
	    }
	    XGLI_INCR(cntr, Xgl_pt_i2d*, cntr_step);
	}

	new_pd.setApiData(total_pt_lists, NULL, NULL, NULL, opl, NULL);

	viewGrpItf->pushCurCoordSys();
	viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_DC);
	ctx->assignCurStrokeAsMarker();
	itfMgr->li1MultiPolyline(&new_pd, FALSE, do_retained);
	viewGrpItf->popCurCoordSys();

	XGLI_DELETE_ARRAY(pts);
    }

    XGLI_DELETE_ARRAY(opl);
}
