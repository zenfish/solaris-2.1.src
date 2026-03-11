/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Pgon.cc	1.14	92/10/23 SMI"

#include <malloc.h>
#include "xgli/Context2d.h"
#include "xgli/Device.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Transform.h"
#include "SwpCtx2dDef.h" 
#include "SwpUtils.h" 

#define XGLI_MALLOC(pl, type)	\
	(void*) malloc((int) (3*(pl)->current_num_points*sizeof(type)))
//
//  Forward declarations
//

//
//  Static buffer to hold special cases - small, single-bounded pgons.
//

#define XGLI_STATIC_LIMIT	10

static Xgl_pt_i2d      out_pts[XGLI_STATIC_LIMIT*3];
static Xgl_usgn32      out_flags[XGLI_STATIC_LIMIT*3];
static Xgl_color       out_cols[XGLI_STATIC_LIMIT*3];
static Xgl_color       out_col2;	// holder for lit facet color


int XglSwpCtx2dDef::li1Polygon(XglPrimData* pd,
                               Xgl_boolean  do_retained)
{
    Xgli_point_list*   ipl;
    Xgli_point_list*   ipl_base;
    Xgli_facet_list*   ifl;
    Xgli_point_list*   opl;
    Xgli_point_list*   opl_base;
    Xgli_facet_list*   ofl;
    XglLevel*          level0;
    XglLevel*          level1;
    Xgl_usgn32         nlists, i;
    Xgl_boolean        alloc_flag;
    int                status;
    int                (XglSwpCtx2dDef::*xform)(Xgli_point_list*,
							 Xgli_point_list*);

    TRACE("XglSwpCtx2dDef::li1Polygon");

    pd->saveLevel();

    //
    //  Set up input and output levels
    //
    level0 = pd->getCurrentLevelData();
    ipl = ipl_base = level0->getPointLists();
    ifl = level0->getFacetList();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    opl = opl_base = level1->getPointLists();
    ofl = level1->getFacetList();

    //
    //  Loop over all the bounds.
    //
    nlists = level0->getNumPointLists();

    //
    //  Check the input pgon.  If single bound, and <= 10 pts, then use
    //  static memory, otherwise malloc.
    //
    if (nlists == 1 && ipl->current_num_points <= XGLI_STATIC_LIMIT) {
	opl->geom_ptr.base_ptr = (void*) out_pts;
	opl->flag_ptr.base_ptr = (void*) out_flags;
	alloc_flag = FALSE;
    } else
	alloc_flag = TRUE;

    //
    //  Choose an apropriate transform routine, based on the point type.
    //
    if (ipl->pt_type & XGL_FLT)
	xform = XglSwpCtx2dDef::transformPgonF2d;
    else
	xform = XglSwpCtx2dDef::transformPgonI2d;

    for (i = 0; i < nlists; i++) {

	//
	//  Transform each bound and check the clip status.
	//
	opl->geom_ptr.step_size = sizeof(Xgl_pt_i2d);
        opl->flag_ptr.step_size = sizeof(Xgl_usgn32);
	if (alloc_flag) {
	    opl->geom_ptr.base_ptr = XGLI_MALLOC(ipl, Xgl_pt_i2d);
	    opl->flag_ptr.base_ptr = XGLI_MALLOC(ipl, Xgl_usgn32);
	}
	status = (this->*xform)(ipl, opl);
	if (status != XGLI_OUTSIDE) {
	    if (status == XGLI_CLIPPED)
		clipPolygon(ipl, opl);
	    if (opl->current_num_points) {
	        alloc_flag = TRUE;
	        opl++;
	    } else
		alloc_flag = FALSE;
	} else
	    alloc_flag = FALSE;
	ipl++;
    }

    //
    //  Draw the polygon.
    //
    nlists = (Xgl_usgn32) (opl - opl_base);
    if (nlists) {
        level1->setNumPointLists(nlists);
/*
        level1->setFaceAttrs((void*)surf_attrs);
*/
        if (ctx->getPickEnable())
           (void) pickPolygon (nlists, opl_base);
        else
           itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
    }

    //
    //  Free any malloc'ed data
    //
    if (opl_base->geom_ptr.base_ptr != out_pts) {
	opl = opl_base;

	//
	//  If the last point-list was outside, then we malloc'ed an
	//  extra list.
	//
	if (status == XGLI_OUTSIDE)
	    nlists++;

	for (i = 0; i < nlists; i++) {
	    (void) free((char*)opl->geom_ptr.base_ptr);
	    (void) free((char*)opl->flag_ptr.base_ptr);
	    opl++;
	}
    }

    pd->restoreLevel();
    return(1);
}



int XglSwpCtx2dDef::transformPgonF2d(
    Xgli_point_list*  ipl,
    Xgli_point_list*  opl)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    Xgl_pt_f2d*      sp = (Xgl_pt_f2d*) ipl->geom_ptr.base_ptr;
    Xgl_pt_i2d*      dp;
    Xgl_usgn32       step = ipl->geom_ptr.step_size;
    Xgl_usgn32       npts = ipl->current_num_points;
    Xgl_usgn32*      in_flag_ptr = (Xgl_usgn32*)ipl->flag_ptr.base_ptr;
    Xgl_usgn32       in_flag_step = ipl->flag_ptr.step_size;
    Xgl_usgn32*      out_flag_ptr;
    Xgl_usgn32       out_flag_step = opl->flag_ptr.step_size;
    float            m00, m01, m02;
    float            m10, m11, m12;			// mc to dc
    float            m20, m21, m22;
    float            xmin, xmax;
    float            ymin, ymax;
    float            x, y, w;
    int              i, cc, acc;
    Xgl_boolean      use_w = ipl->pt_type & XGL__HOM;
    Xgl_boolean      use_flag = ipl->pt_type & XGL__FLG;

    //
    //  Initialize the 3*2 mc_to_cc transform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);
    if (use_w) {
        m02 = (*m)[0][2];
        m12 = (*m)[1][2];
        m22 = (*m)[2][2];
    }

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
	acc = cc;
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)sp), x, y, w);
		XGLI_W_DIVIDE_F2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if ((acc &= cc) == 0)
		return(XGLI_CLIPPED);
	    XGLI_INCR(sp, Xgl_pt_f2d*, step);
	}
	return(XGLI_OUTSIDE);
    } else {

	//
	//  The 1st point was inside - save it.
	//
	dp = (Xgl_pt_i2d*) opl->geom_ptr.base_ptr;
	XGLI_SAVE_POINT(dp, x, y);
        if (use_flag) {
            out_flag_ptr = (Xgl_usgn32*)opl->flag_ptr.base_ptr;
            *out_flag_ptr = *in_flag_ptr;
             XGLI_INCR(in_flag_ptr, Xgl_usgn32*, in_flag_step);
             XGLI_INCR(out_flag_ptr, Xgl_usgn32*, out_flag_step);
        }
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)sp), x, y, w);
		XGLI_W_DIVIDE_F2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc)
		return(XGLI_CLIPPED);
            if (use_flag) {
                *out_flag_ptr = *in_flag_ptr;
                XGLI_INCR(in_flag_ptr, Xgl_usgn32*, in_flag_step);
                XGLI_INCR(out_flag_ptr, Xgl_usgn32*, out_flag_step);
            }
	    XGLI_SAVE_POINT(dp, x, y);
	    XGLI_INCR(sp, Xgl_pt_f2d*, step);
	}

	//
	//  Store the number of points written out.
	//
	opl->current_num_points = npts;
	return(XGLI_INSIDE);
    }
}



int XglSwpCtx2dDef::transformPgonI2d(
    Xgli_point_list*  ipl,
    Xgli_point_list*  opl)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    Xgl_pt_i2d*      sp = (Xgl_pt_i2d*) ipl->geom_ptr.base_ptr;
    Xgl_pt_i2d*      dp;
    Xgl_usgn32       step = ipl->geom_ptr.step_size;
    Xgl_usgn32       npts = ipl->current_num_points;
    Xgl_usgn32*      in_flag_ptr = (Xgl_usgn32*)ipl->flag_ptr.base_ptr;
    Xgl_usgn32       in_flag_step = ipl->flag_ptr.step_size;
    Xgl_usgn32*      out_flag_ptr;
    Xgl_usgn32       out_flag_step = opl->flag_ptr.step_size;
    float            m00, m01, m02;
    float            m10, m11, m12;			// mc to dc
    float            m20, m21, m22;
    int              xmin, xmax;
    int              ymin, ymax;
    int              x, y, w;
    int              i, cc, acc;
    Xgl_boolean      use_w = ipl->pt_type & XGL__HOM;
    Xgl_boolean      use_flag = ipl->pt_type & XGL__FLG;

    //
    //  Initialize the 3*2 mc_to_cc transform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);
    if (use_w) {
        m02 = (*m)[0][2];
        m12 = (*m)[1][2];
        m22 = (*m)[2][2];
    }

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
	acc = cc;
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_i2h*)sp), x, y, w);
		XGLI_W_DIVIDE_I2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if ((acc &= cc) == 0)
		return(XGLI_CLIPPED);
	    XGLI_INCR(sp, Xgl_pt_i2d*, step);
	}
	return(XGLI_OUTSIDE);
    } else {

	//
	//  The 1st point was inside - save it.
	//
	dp = (Xgl_pt_i2d*) opl->geom_ptr.base_ptr;
	XGLI_SAVE_POINT(dp, x, y);
        if (use_flag) {
             out_flag_ptr = (Xgl_usgn32*)opl->flag_ptr.base_ptr;
             *out_flag_ptr = *in_flag_ptr;
             XGLI_INCR(in_flag_ptr, Xgl_usgn32*, in_flag_step);
             XGLI_INCR(out_flag_ptr, Xgl_usgn32*, out_flag_step);
        }
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_i2h*)sp), x, y, w);
		XGLI_W_DIVIDE_I2H(x, y, w);
	    } else {
		XGLI_TRANSFORM_MC2_TO_DC(sp, x, y);
	    }
	    XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);
	    if (cc)
		return(XGLI_CLIPPED);
            if (use_flag) {
                *out_flag_ptr = *in_flag_ptr;
                XGLI_INCR(in_flag_ptr, Xgl_usgn32*, in_flag_step);
                XGLI_INCR(out_flag_ptr, Xgl_usgn32*, out_flag_step);
            }
	    XGLI_SAVE_POINT(dp, x, y);
	    XGLI_INCR(sp, Xgl_pt_i2d*, step);
	}

	//
	//  Store the number of points written out.
	//
	opl->current_num_points = npts;
	return(XGLI_INSIDE);
    }
}
