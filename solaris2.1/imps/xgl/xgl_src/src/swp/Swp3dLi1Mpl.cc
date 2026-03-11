/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Mpl.cc	1.33	92/10/23 SMI"

#include <malloc.h>
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "xgli/Utils3d.h"
#include "SwpCtx3dDef.h"
#include "SwpUtils.h"

#ifdef _SOLARIS1
#  define XGLI_FREE(p)		free((char*)(p))
#else
#  define XGLI_FREE(p)		free((void*)(p))
#endif

#define XGLI_BLOCK_SIZE         64

#define XGLI_INCR_BASE(p, n) \
                        XGLI_INCR((p).base_ptr, void*, (p).step_size*(n))


static Xgl_pt_f3d  out_pts[XGLI_BLOCK_SIZE];
static Xgl_color   out_cols[XGLI_BLOCK_SIZE];
static Xgl_color   dc_out_cols[XGLI_BLOCK_SIZE];

void xgli_swp_depth_cue_points(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_point_list*);

void   print_pts(XglLevel*);


int XglSwpCtx3dDef::li1MultiPolyline(XglPrimData* pd,
                                     Xgl_boolean  do_retained)
{
    Xgli_point_list*      ipl;
    Xgli_point_list*      opl;
    Xgli_point_list       cpl;
    Xgli_point_list       out_pl;
    Xgli_api_data*        api_data;
    Xgli_api_data         new_api_data;
    Xgli_api_point_data*  pt_data;
    Xgl_pt_list*          pt_list;
    XglLevel*             level0;
    XglLevel*             level1;
    Xgl_usgn32            i, npts, nlists, pts_left;
    Xgl_boolean		  depth_cueing;
    int                   status;

    TRACE("XglSwpCtx3dDef::li1MultiPolyline");

    //
    //  What about model clipping? If it's enabled, then go ahead and
    //  model clip the mpline, then read the api_data from the new struct
    //  that it fills in.
    //
    if (ctx->getModelClipPlaneNum()) {
	api_data = pd->getApiData();
	if (XgliUtModelClipMpline(ctx, viewGrpItf, api_data, &new_api_data)) {
	    api_data->point_data.pt_lists = new_api_data.point_data.pt_lists;
	    api_data->point_data.num_pt_lists =
			 		new_api_data.point_data.num_pt_lists;
	}
    }

    pd->saveLevel();

    //
    //  Set up input level
    //
    level0 = pd->getCurrentLevelData();
    ipl = level0->getPointLists();
    pd->newLevel(FALSE);

    //
    //  Set up some constants.
    //
    cpl.current_num_points = 2;
    cpl.pt_type = ipl->pt_type;

    //
    //  Set up output list
    //
    pd->newLevel(FALSE);
    level1 = pd->getCurrentLevel();
    if (level1->getNumAllocated())
	opl = level1->getPointLists();
    else {
	opl = &out_pl;
        level1->setPointLists(opl);
    }
    opl->geom_ptr.base_ptr = (void*) out_pts;
    opl->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
    level1->setNumPointLists(1);
    level1->setInitialized(TRUE);

    depth_cueing = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;

    //
    //  Loop over all the point lists;
    //
    nlists = level0->getNumPointLists();
    for (i = 0; i < nlists; i++, ipl++) {

	//
	//  Break each point list up into managable pieces.
	//
	pts_left = ipl->current_num_points;
	for (;;) {
	    npts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);
	    pts_left -= npts;
	    ipl->current_num_points = npts;

	    do {

		Xgl_usgn32   nproc;

		opl->pt_type = ipl->pt_type;
		opl->current_num_points = 0;
		opl->geom_ptr.base_ptr = (void*) out_pts;
		if (ipl->pt_type & XGL__CLR)
		    opl->color_ptr = ipl->color_ptr;
		if (ipl->pt_type & XGL__FLG)
		    opl->flag_ptr = ipl->flag_ptr;
		status = transformPline3d(ipl, opl);
		if (opl->current_num_points) {
		    if (ctx->getPickEnable()) {
			if (pickPolyline(opl, FALSE))
			    goto done;
		    } else {
			if (depth_cueing)
			    xgli_swp_depth_cue_points(ctx, viewGrpItf, opl);
		        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
		    }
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
		    opl->geom_ptr.base_ptr = (void*) out_pts;
		    if (ipl->pt_type & XGL__CLR) {
		        cpl.color_ptr = ipl->color_ptr;
		        opl->color_ptr.base_ptr = out_cols;
			opl->color_ptr.step_size = sizeof(Xgl_color);
		    }
		    clipPline(&cpl, opl, FALSE);
		    if (opl->current_num_points) {
		        if (ctx->getPickEnable()) {
		    	    if (pickPolyline(opl, FALSE))
			        goto done;
			} else {
			    if (depth_cueing)
			        xgli_swp_depth_cue_points(ctx, viewGrpItf, opl);
			    itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
			}
		    }

		    if (! ctx->getViewClipPlusWOnly()) {
			clipPline(&cpl, opl, TRUE);
			if (opl->current_num_points) {
			    if (ctx->getPickEnable()) {
		    	        if (pickPolyline(opl, FALSE))
			            goto done;
			    } else {
			        if (depth_cueing)
			            xgli_swp_depth_cue_points(ctx,
							viewGrpItf, opl);
			        itfMgr->li2MultiPolyline(pd,
							FALSE, do_retained);
			    }
			}
		    }

		    //
		    //  Quit if this was the last segment.
		    //
		    ipl->current_num_points--;
		    npts = ipl->current_num_points;

		    if (ipl->current_num_points > 1) {
			XGLI_INCR_BASE(ipl->geom_ptr, 1);
			XGLI_INCR_BASE(ipl->color_ptr, 1);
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

done:
    // 
    //  Free any data malloc'ed during model clipping
    //
    if (ctx->getModelClipPlaneNum()) {
	pt_list = new_api_data.point_data.pt_lists;
	for (i = 0; i < nlists; i++, pt_list++)
	    XGLI_FREE(pt_list->pts.f3d);
	XGLI_FREE(new_api_data.point_data.pt_lists);
    }

    pd->restoreLevel();
    return(1);
}


int  XglSwpCtx3dDef::transformPline3d(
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
    double           x, y, z, w;		// temp point
    int              i, cc, acc, flag;
    Xgl_clip_planes  cplanes = viewGrpItf->getVclipActivity();
    Xgl_boolean      use_w = pl0->pt_type & XGL__HOM;
    Xgl_boolean      clip_neg_w = ! (ctx->getViewClipPlusWOnly());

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
	acc = cc;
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
	    if ((acc &= cc) == 0) {

		//
		//  We have to back up a point so that the clipper can
		//  clip this segment.
		//
		i--;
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

		    //
		    //  This is a clipped case.  Back up the output by one
		    //  point to set up the clipper.
		    //
		    i--;
		    flag = XGLI_CLIPPED;
		    break;
	        }
	    } else {
		XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
		if (cc) {

		    //
		    //  This is a clipped case.  Back up the output by one
		    //  point to set up the clipper.
		    //
		    i--;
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
    pl0->current_num_points  = npts - i;

    return(flag);
}


void print_pts(XglLevel*  level)
{
    Xgli_point_list*     pl = level->getPointLists();
    Xgl_usgn32           npl = level->getNumPointLists();
    Xgl_usgn32           npts;
    Xgl_usgn32           step = pl->geom_ptr.step_size;
    Xgl_usgn32           cstep = pl->color_ptr.step_size;
    Xgl_pt_f3d*          p;
    Xgl_color*           cp;
    Xgl_usgn32           pt_type = pl->pt_type;

    printf("===============================================\n");
    while (npl--) {
	npts = pl->current_num_points;
	p = (Xgl_pt_f3d*) pl->geom_ptr.base_ptr;
	cp = (Xgl_color*) pl->color_ptr.base_ptr;
	while (npts--) {
	    printf("x = %4.2f, y = %4.2f, z = %4.2f", p->x, p->y, p->z);
	    XGLI_INCR(p, Xgl_pt_f3d*, step);
	    if (pt_type & XGL__CLR) {
	        printf("; r = %0.3f, g = %0.3f, b = %0.3f",
				 	cp->rgb.r, cp->rgb.g, cp->rgb.b);
	        XGLI_INCR(cp, Xgl_color*, cstep);
	    }
	    putchar('\n');
	}
	if (npl)
	    printf("-----------------------------------------------\n");
	pl++;
    }
}


void xgli_swp_depth_cue_points(
    XglContext3d*	ctx,
    XglViewGrp3dItf*	view_grp,
    Xgli_point_list*	pl)
{
    Xgl_color*		color_in_ptr;
    Xgl_color*		color_out_ptr;
    const  Xgl_color&   lc = ctx->getCurrentStroke()->getColor();
    Xgl_color		temp_color;
    Xgl_pt_f3d*		pts;
    Xgl_usgn32		color_in_step, geom_step;
    Xgl_usgn32		i;
    void		(*func)(XglContext3d*, XglViewGrp3dItf*,
				Xgl_color*, float, Xgl_color*);

    //
    //  Choose an apropriate depth cueing routine.
    //
    if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB)
	func = XgliUtCalcDcueRgb;
    else
	func = XgliUtCalcDcueIndex;

    //
    //  Does this line alreadsy have colors at the vertices.
    //
    if (pl->pt_type & XGL__CLR) {
	color_in_ptr = (Xgl_color*) pl->color_ptr.base_ptr;
	color_in_step = pl->color_ptr.step_size;
    } else {
	temp_color = lc;
	color_in_ptr = &temp_color;
	color_in_step = 0;
    }

    pts = (Xgl_pt_f3d*) pl->geom_ptr.base_ptr;
    geom_step = pl->geom_ptr.step_size;

    color_out_ptr = dc_out_cols;
    pl->color_ptr.base_ptr = (void*) color_out_ptr;
    pl->color_ptr.step_size = sizeof(Xgl_color);
    pl->pt_type |= XGL__CLR;

    for (i = 0; i < pl->current_num_points; i++) {
	(*func)(ctx, view_grp, color_in_ptr, pts->z, color_out_ptr);
	if (color_in_step)
	    XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
	XGLI_INCR(pts, Xgl_pt_f3d*, geom_step);
	color_out_ptr++;
    }
}
