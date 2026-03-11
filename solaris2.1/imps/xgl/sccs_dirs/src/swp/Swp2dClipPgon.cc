/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)Swp2dClipPgon.cc 1.12     92/10/23 SMI"


#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Transform.h"
#include "xgli/Device.h"
#include "SwpCtx2dDef.h"
#include "SwpUtils.h"
#include "SwpClipUtils.h"



static void xgli_swp_clip_boundary(
    Xgli_2d_clip_ctx	*clip_ctx,
    Xgli_2d_clip_pt_list	*in,
    Xgli_point_list	*out)
{
    Xgli_2d_clip_pt	**pre_stage, **cur_stage, **tmp_stage;
    Xgli_2d_clip_pt	*P, *Q, *R;
    Xgl_sgn32		 n_pre_s, n_cur_s, n_cur_max;
    Xgl_sgn32		 i, j, c;
    Xgl_usgn8		 P_code, Q_code, close_requested;
    double		 t;
    float		 P_plan, Q_plan;

    n_cur_s = in->num_pts;

    //
    //  Make sure that there is enough memory available for the buffers
    //
    if (clip_ctx->pointers_bucket_0_max < (n_cur_s + 64)) {
	if (pre_stage = new Xgli_2d_clip_pt* [n_cur_s + 64]) {
	    if (clip_ctx->pointers_bucket_0)
		XGLI_DELETE_ARRAY(clip_ctx->pointers_bucket_0);
	    clip_ctx->pointers_bucket_0 = pre_stage;
	    clip_ctx->pointers_bucket_0_max = n_cur_s + 64;
	} else {
	    // TODO: error here (malloc failed)
	    out->current_num_points = 0;
	    return;
	}
    }
    if (clip_ctx->pointers_bucket_1_max < (n_cur_s + 64)) {
	if (pre_stage = new Xgli_2d_clip_pt* [n_cur_s + 64]) {
	    if (clip_ctx->pointers_bucket_1)
		XGLI_DELETE_ARRAY(clip_ctx->pointers_bucket_1);
	    clip_ctx->pointers_bucket_1 = pre_stage;
	    clip_ctx->pointers_bucket_1_max = n_cur_s + 64;
	} else {
	    // TODO: error here (malloc failed)
	    out->current_num_points = 0;
	    return;
	}
    }

    cur_stage = clip_ctx->pointers_bucket_0;
    for (i = 0; i < n_cur_s; i++)
	cur_stage[i] = &in->pts[i];

    close_requested = 1;
    R = clip_ctx->pts_bucket;
    clip_ctx->pts_bucket_index = 0;

    //
    //  Loop through the 6 clipping planes, clipping to each if necessary.
    //
    for (i = 0; (i < 4) && (n_cur_s > 2); i++) {

	//
	//  Close, if requested.
	//
	if (close_requested) {
	    cur_stage[n_cur_s] = cur_stage[0];
	    n_cur_s++;
	    close_requested = 0;
	}
	if ((clip_ctx->mask >> i) & 0x01) {
	    c = i >> 1;

	    //
	    //	Switch memory between current and previous buffers.
	    //
	    pre_stage = cur_stage;
	    n_pre_s = n_cur_s;
	    if (cur_stage == clip_ctx->pointers_bucket_0) {
		cur_stage = clip_ctx->pointers_bucket_1;
		n_cur_max = clip_ctx->pointers_bucket_1_max;
	    } else {
		cur_stage = clip_ctx->pointers_bucket_0;
		n_cur_max = clip_ctx->pointers_bucket_0_max;
	    }
	    n_cur_s = 0;

	    //
	    //  Start clipping the previous stage for the i'th clipping plane.
	    //

	    Q = pre_stage[0];
	    Q_plan = ((float*)Q)[c] - clip_ctx->plane[i];
	    if (i & 0x01)
		Q_code = (Xgl_usgn8)(Q_plan > 0.0);
	    else
		Q_code = (Xgl_usgn8)(Q_plan < 0.0);

	    //
	    //  If the first vertex is completely outside, then close the
	    //	next stage of the polygon on the first inside point.
	    //
	    if (! Q_code) {
		cur_stage[0] = Q;
		n_cur_s = 1;
		close_requested = 0;
	    } else {
		n_cur_s = 0;
		close_requested = 1;
	    }

	    //
	    //	Scan all the subsequent points of the previous stage and
	    //	compute the intersection with the i'th clip plane.
	    //
	    for (j = 1; j < n_pre_s; j++) {
		P = Q;
		Q = pre_stage[j];
		P_code = Q_code;
		P_plan = Q_plan;
		Q_plan = ((float*)Q)[c] - clip_ctx->plane[i];
		if (i & 0x01)
		    Q_code = (Xgl_usgn8)(Q_plan > 0.0);
		else
		    Q_code = (Xgl_usgn8)(Q_plan < 0.0);

		//
		//  If one code == 0 while the other is non-0, then there is
		//  an intersection.
		//
		if (n_cur_max < n_cur_s + 3) {
#ifdef _SOLARIS1
		    tmp_stage = (Xgli_2d_clip_pt**)
					      realloc((malloc_t) cur_stage,
#else
		    tmp_stage = (Xgli_2d_clip_pt**) realloc((void*) cur_stage,
#endif
		      (unsigned int)(n_cur_max + 64) * sizeof(Xgli_2d_clip_pt));
		    if (tmp_stage) {
			if (cur_stage == clip_ctx->pointers_bucket_0)
			    clip_ctx->pointers_bucket_0_max += 64;
			else
			    clip_ctx->pointers_bucket_1_max += 64;
		    } else {
			//  TODO: error here - realloc failed
			out->current_num_points = 0;
			return;
		    }
		    cur_stage = tmp_stage;
		    n_cur_max += 64;
		}

		if (P_code ^ Q_code) {
		    t = P_plan / (P_plan - Q_plan);

		    //
		    //	See if there's enough room in our output buffer.
		    //
		    if (clip_ctx->pts_bucket_index >=
						 clip_ctx->pts_bucket_max) {
			if (clip_ctx->pts_bucket)
			    R = (Xgli_2d_clip_pt*) realloc(
#ifdef _SOLARIS1
				(malloc_t) clip_ctx->pts_bucket,
#else
				(void*) clip_ctx->pts_bucket,
#endif
				(unsigned int) (
				    clip_ctx->pts_bucket_max + 128
				) * sizeof(Xgli_2d_clip_pt));
			else
			    R = new Xgli_2d_clip_pt[
					clip_ctx->pts_bucket_max + 128];
			if (R) {
			    clip_ctx->pts_bucket_max += 128;
			    clip_ctx->pts_bucket = R;
			} else {
			    //  TODO: error here - malloc failed
			    out->current_num_points = 0;
			    return;
			}
		    }

		    //
		    //	Interpolate the point and, maybe, color.
		    //	
		    R->x = P->x + t * ((double) Q->x - P->x);
		    R->y = P->y + t * ((double) Q->y - P->y);

		    if (P_code)
			R->flag = XGL_EDGE_IS_INTERNAL;
		    else
			R->flag = Q->flag;

		    cur_stage[n_cur_s] = R;
		    n_cur_s++;
		    clip_ctx->pts_bucket_index++;
		    R++;
		}

		//
		//  If the end point is inside, then copy to the current
		//  stage buffer.
		//
		if (! Q_code) {
		    cur_stage[n_cur_s] = Q;
		    n_cur_s++;
		}
	    }
	}
    }

    //
    //  Finally, copy the clipped polygon into the output.
    //
    if (n_cur_s > 2) {

	Xgl_pt_i2d*	out_geom_ptr;
	Xgl_usgn32*	out_flag_ptr;

	if (! close_requested)
	    n_cur_s--;

	out_geom_ptr = (Xgl_pt_i2d*) out->geom_ptr.base_ptr;
	out_flag_ptr = (Xgl_usgn32*) out->flag_ptr.base_ptr;

	for (i = 0; i < n_cur_s; i++) {
	    out_geom_ptr->x = cur_stage[i]->x;
	    out_geom_ptr->y = cur_stage[i]->y;
	    XGLI_INCR(out_geom_ptr, Xgl_pt_i2d*, out->geom_ptr.step_size);
	    *out_flag_ptr = cur_stage[i]->flag;
	    XGLI_INCR(out_flag_ptr, Xgl_usgn32*, out->flag_ptr.step_size);
	}
	out->current_num_points = n_cur_s;
    } else
	out->current_num_points = 0;
}


//
//  clipPgon()
//
//	Front end for polygon clipper - this routine takes a polygon
//	and transforms it to DC2, saving the results in a pt_color_flag_f3d
//	array.
//

void XglSwpCtx2dDef::clipPolygon(
    Xgli_point_list*   ipl,
    Xgli_point_list*   opl)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*	m;
    Xgli_2d_clip_pt_list	pt_list;
    Xgli_2d_clip_pt*	pts;
    Xgli_2d_clip_pt*	p;
    Xgl_usgn32		num_pts;
    Xgl_usgn32*		flag_ptr;
    Xgl_usgn32		geom_step;
    Xgl_usgn32		flag_step;
    Xgl_usgn32		pt_type, i;
    Xgl_boolean		use_w = ipl->pt_type & XGL__HOM;
    float		m00, m01, m02;
    float		m10, m11, m12;
    float		m20, m21, m22;
    float		x, y, w;

    //
    //  Allocate space for the transformed boundary.
    //
    num_pts = ipl->current_num_points;
    pts = new Xgli_2d_clip_pt[num_pts];
    if (! pts)
	return;
    pt_list.pts = pts;
    pt_list.num_pts = num_pts;

    //
    //  Load in the mc-to-dc transform.
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);
    if (use_w) {
        m02 = (*m)[0][2];
        m12 = (*m)[1][2];
        m22 = (*m)[2][2];
    }

    //
    //  Set up the clip context.
    //
    clip_ctx.pt_type = pt_type = ipl->pt_type;
    clip_ctx.mask = viewGrpItf->getVclipActivity();

    clip_ctx.plane[0] = bounds.xmin;
    clip_ctx.plane[1] = bounds.xmax;
    clip_ctx.plane[2] = bounds.ymin;
    clip_ctx.plane[3] = bounds.ymax;

    flag_ptr = (Xgl_usgn32*) ipl->flag_ptr.base_ptr;
    flag_step = ipl->flag_ptr.step_size;
    geom_step = ipl->geom_ptr.step_size;

    //
    //  Loop through the points, transforming each to DC
    //
    if (pt_type & XGL_FLT) {

	Xgl_pt_f2d*	geom_ptr = (Xgl_pt_f2d*) ipl->geom_ptr.base_ptr;

	for (i = 0, p = pts; i < num_pts; i++, p++) {
	    if (pt_type & XGL__HOM) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)geom_ptr), x, y, w);
		XGLI_W_DIVIDE_F2H(x, y, w);
	    } else {
	        XGLI_TRANSFORM_MC2_TO_DC(geom_ptr, x, y);
	    }
	    p->x = x;
	    p->y = y;
	    XGLI_INCR(geom_ptr, Xgl_pt_f2d*, geom_step);
	    if (pt_type & XGL__FLG) {
	        p->flag = *flag_ptr;
	        XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
	    } else
		p->flag = 1;
        }
    } else {

	Xgl_pt_i2d*	geom_ptr = (Xgl_pt_i2d*) ipl->geom_ptr.base_ptr;

	for (i = 0, p = pts; i < num_pts; i++, p++) {
	    if (pt_type & XGL__HOM) {
		XGLI_TRANSFORM_MC2W_TO_DC(((Xgl_pt_f2h*)geom_ptr), x, y, w);
		XGLI_W_DIVIDE_I2H(x, y, w);
	    } else {
	        XGLI_TRANSFORM_MC2_TO_DC(geom_ptr, x, y);
	    }
	    p->x = x;
	    p->y = y;
	    XGLI_INCR(geom_ptr, Xgl_pt_i2d*, geom_step);
	    if (pt_type & XGL__FLG) {
	        p->flag = *flag_ptr;
	        XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
	    } else
	        p->flag = 1;
        }
    }

    xgli_swp_clip_boundary(&clip_ctx, &pt_list, opl);

    XGLI_DELETE_ARRAY(pts);
}
