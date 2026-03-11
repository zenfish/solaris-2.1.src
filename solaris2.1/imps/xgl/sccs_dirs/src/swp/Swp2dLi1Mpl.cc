/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Mpl.cc	1.12	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Transform.h"
#include "SwpCtx2dDef.h"
#include "SwpUtils.h"

#define XGLI_BLOCK_SIZE         64

#define XGLI_INCR_BASE(p, n) \
                        XGLI_INCR((p).base_ptr, void*, (p).step_size*(n))


static Xgl_pt_i2d  out_pts[XGLI_BLOCK_SIZE];
static Xgl_color   out_cols[XGLI_BLOCK_SIZE];


clip_test()
{
}


int XglSwpCtx2dDef::li1MultiPolyline(XglPrimData* pd,
                                     Xgl_boolean  do_retained)
{
    Xgli_point_list*      ipl;
    Xgli_point_list*      opl;
    Xgli_point_list       cpl;
    Xgli_point_list       in_pl, out_pl;
    Xgli_api_data*        api_data;
    Xgli_api_point_data*  pt_data;
    Xgl_pt_list*          pt_list;
    XglLevel*             level0;
    XglLevel*             level1;
    Xgl_usgn32            i, npts, pts_left;
    int                   status;
    int                   (XglSwpCtx2dDef::*xform)(
				   Xgli_point_list*, Xgli_point_list*);

    TRACE("XglSwpCtx2dDef::li1MultiPolyline");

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
    ipl->flag_ptr.step_size = pt_data->pt_size;
    cpl.current_num_points = 2;
    cpl.pt_type = ipl->pt_type;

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
    *opl = *ipl;
    opl->pt_type = pt_data->pt_type;
    opl->geom_ptr.base_ptr = (void*) out_pts;
    opl->geom_ptr.step_size = sizeof(Xgl_pt_i2d);
    level1->setNumPointLists(1);
    level1->setInitialized(TRUE);

    //
    //  Pick an apropriate transform routine based on the pt type
    //  NB: If anyone copies/modifies this compare, you have to
    //      and with XGL_FLT.  XGL_INT == 0, so it won't work.
    //
    if (ipl->pt_type & XGL_FLT)
	xform = XglSwpCtx2dDef::transformPlineF2d;
    else
	xform = XglSwpCtx2dDef::transformPlineI2d;

    //
    //  Loop over all the point lists;
    //
    pt_list = pt_data->pt_lists;
    for (i = 0; i < pt_data->num_pt_lists; i++, pt_list++) {

	//
	//  Point the input ptrs at each pt-list.
	//
	ipl->geom_ptr.base_ptr = (void*) pt_list->pts.f2d;
	ipl->color_ptr.base_ptr = (void*)
		 XGLI_OFFSET(pt_list->pts.f2d, pt_data->color_offset);
	ipl->flag_ptr.base_ptr = (void*)
		 XGLI_OFFSET(pt_list->pts.f2d, pt_data->flag_offset);

	//
	//  Break each point list up into managable pieces.
	//
	pts_left = pt_list->num_pts;
	for (;;) {
	    npts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);
	    pts_left -= npts;
	    ipl->current_num_points = npts;

	    do {

		Xgl_usgn32   nproc;

		opl->current_num_points = 0;
		if (ipl->pt_type & XGL__CLR)
		    opl->color_ptr = ipl->color_ptr;
		if (ipl->pt_type & XGL__FLG)
		    opl->flag_ptr = ipl->flag_ptr;
		status = (this->*xform)(ipl, opl);
		if (opl->current_num_points) {
                    // TODO: check getRendering
                    if (ctx->getPickEnable()) {
                       if (pickPolyline (opl, FALSE))
                          return 1;
                    } else
		       itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
		}

		if (status == XGLI_CLIPPED) {

		    //
		    //  The line needs clipping.  Move the base ptrs to point
		    //  at the first endpoint.
		    //
		    nproc = npts - ipl->current_num_points;
		    XGLI_INCR_BASE(ipl->geom_ptr, nproc);
		    XGLI_INCR_BASE(ipl->color_ptr, nproc);
		    XGLI_INCR_BASE(ipl->flag_ptr, nproc);
		    cpl.geom_ptr = ipl->geom_ptr;
		    if (ipl->pt_type & XGL__CLR) {
		        cpl.color_ptr = ipl->color_ptr;
		        opl->color_ptr.base_ptr = out_cols;
			opl->color_ptr.step_size = sizeof(Xgl_color);
		    }
		    clipPline(&cpl, opl);

		    if (opl->current_num_points) {
                        // TODO: check getRendering
                        if (ctx->getPickEnable()) {
                            if (pickPolyline (opl, FALSE))
                                return 1;
                        } else
		           itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
		    }

		    //
		    //  Quit if this was the last segment.
		    //
		    ipl->current_num_points--;
		    npts = ipl->current_num_points;

		    if (ipl->current_num_points > 1) {
			XGLI_INCR_BASE(ipl->geom_ptr, 1);
			XGLI_INCR_BASE(ipl->color_ptr, 1);
			XGLI_INCR_BASE(ipl->flag_ptr, 1);
		    } else
			status = XGLI_INSIDE;
		}

	    } while (status == XGLI_CLIPPED);

	    if (pts_left) {
		npts--;
		XGLI_INCR_BASE(ipl->geom_ptr, npts);
		XGLI_INCR_BASE(ipl->color_ptr, npts);
		XGLI_INCR_BASE(ipl->flag_ptr, npts);
		pts_left++;
	    } else
		break;
	}
    }

    pd->restoreLevel();
    return(1);
}


int  XglSwpCtx2dDef::transformPlineF2d(
    Xgli_point_list*   pl0,
    Xgli_point_list*   pl1)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    Xgl_pt_f2d*      sp = (Xgl_pt_f2d*) pl0->geom_ptr.base_ptr;
    Xgl_pt_i2d*      dp;
    Xgl_usgn32       step = pl0->geom_ptr.step_size;
    Xgl_usgn32       npts = pl0->current_num_points;
    float            m00, m01;
    float            m10, m11;	//  mc to dc
    float            m20, m21;
    float            xmin, xmax;
    float            ymin, ymax;
    double           x, y;
    int              i, cc, acc, flag;

    TRACE("xgli_swp_transform_pline_f2d");

    //
    //  Initialize the 3*2 mc_to_cc transform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);

    //
    //  Set the clip bounds.
    //
    xmin = bounds.xmin;
    xmax = bounds.xmax;
    ymin = bounds.ymin;
    ymax = bounds.ymax;

    //
    //  Check the first point and see if it's in or out.
    //
    XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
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
	acc = cc;
	for (i = 1; i < npts; i++) {
	    XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if ((acc &= cc) == 0) {

		//
		//  We have to back up a point so that the clipper can
		//  clip this segment.
		//
		i--;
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
	    XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc) {

		//
		//  This is a clipped case.  Back up the output by one
		//  point to set up the clipper.
		//
		i--;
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
    pl0->current_num_points  = npts - i;

    return(flag);
}


int  XglSwpCtx2dDef::transformPlineI2d(
    Xgli_point_list*   pl0,
    Xgli_point_list*   pl1)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    Xgl_pt_i2d*      sp = (Xgl_pt_i2d*) pl0->geom_ptr.base_ptr;
    Xgl_pt_i2d*      dp;
    Xgl_usgn32       step = pl0->geom_ptr.step_size;
    Xgl_usgn32       npts = pl0->current_num_points;
    float            m00, m01;
    float            m10, m11;	//  mc to dc
    float            m20, m21;
    int              xmin, xmax;
    int              ymin, ymax;
    int              x, y;
    int              i, cc, acc, flag;

    TRACE("xgli_swp_transform_pline_i2d");

    //
    //  Initialize the 3*2 mc_to_cc transform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);

    //
    //  Set the clip bounds.
    //
    xmin = (int) bounds.xmin;
    xmax = (int) bounds.xmax;
    ymin = (int) bounds.ymin;
    ymax = (int) bounds.ymax;

    //
    //  Check the first point and see if it's in or out.
    //
    XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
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
	acc = cc;
	for (i = 1; i < npts; i++) {
	    XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if ((acc &= cc) == 0) {

		//
		//  We have to back up a point so that the clipper can
		//  clip this segment.
		//
		i--;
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
	    XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc) {

		//
		//  This is a clipped case.  Back up the output by one
		//  point to set up the clipper.
		//
		i--;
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
    pl0->current_num_points  = npts - i;

    return(flag);
}
