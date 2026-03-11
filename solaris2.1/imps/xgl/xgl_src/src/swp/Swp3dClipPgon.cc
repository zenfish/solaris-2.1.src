/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)Swp3dClipPgon.cc 1.18     92/10/23 SMI"


#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "xgli/Device.h"
#include "SwpCtx3dDef.h"
#include "SwpUtils.h"
#include "SwpClipUtils.h"


#define XGLI_LOAD_MC3_TO_DC(m)	XGLI_LOAD_MC_TO_CC(m)

#define XGLI_TRANSFORM_MC3_TO_DC(p, x, y, z, w)	\
    				XGLI_TRANSFORM_MC3_TO_CC(p, x, y, z, w)
#define XGLI_TRANSFORM_MC4_TO_DC(p, x, y, z, w)	\
    				XGLI_TRANSFORM_MC4_TO_CC(p, x, y, z, w)

#define XGLI_CCODE              0x004   // bit 2 set means a clipper vertex
#define XGLI_CMASK              0x078
#define XGLI_EDGE_IS_INTERNAL   0x400



static void xgli_swp_clip_boundary(
    Xgli_3d_clip_ctx	*clip_ctx,
    Xgli_3d_clip_pt_list	*in,
    Xgli_point_list	*out)
{
    Xgli_3d_clip_pt	**pre_stage, **cur_stage, **tmp_stage;
    Xgli_3d_clip_pt	*P, *Q, *R;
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
	if (pre_stage = new Xgli_3d_clip_pt* [n_cur_s + 64]) {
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
	if (pre_stage = new Xgli_3d_clip_pt* [n_cur_s + 64]) {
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
    for (i = 0; (i < 6) && (n_cur_s > 2); i++) {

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
	    Q_plan = ((float*)Q)[c] - clip_ctx->plane[i] * Q->w;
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
		Q_plan = ((float*)Q)[c] - clip_ctx->plane[i] * Q->w;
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
		    tmp_stage = (Xgli_3d_clip_pt**)
						 realloc((malloc_t) cur_stage,
#else
		    tmp_stage = (Xgli_3d_clip_pt**) realloc((void*) cur_stage,
#endif
		      (unsigned int)(n_cur_max + 64) * sizeof(Xgli_3d_clip_pt));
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
#ifdef _SOLARIS1
			    R = (Xgli_3d_clip_pt*) realloc(
				(malloc_t) clip_ctx->pts_bucket,
				(unsigned int) (
				    clip_ctx->pts_bucket_max + 128
				) * sizeof(Xgli_3d_clip_pt));
#else
			    R = (Xgli_3d_clip_pt*) realloc(
				(void*) clip_ctx->pts_bucket,
				(unsigned int) (
				    clip_ctx->pts_bucket_max + 128
				) * sizeof(Xgli_3d_clip_pt));
#endif
			else
			    R = new Xgli_3d_clip_pt[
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
		    R->z = P->z + t * ((double) Q->z - P->z);
		    R->w = P->w + t * ((double) Q->w - P->w);

		    if (clip_ctx->pt_type & XGL__CLR) {
			if (clip_ctx->rgb_color) {
			    R->color.rgb.r = P->color.rgb.r +
					t * (Q->color.rgb.r - P->color.rgb.r);
			    R->color.rgb.g = P->color.rgb.g + 
					t * (Q->color.rgb.g - P->color.rgb.g);
			    R->color.rgb.b = P->color.rgb.b +
					t * (Q->color.rgb.b - P->color.rgb.b);
			} else
			    R->color.index = P->color.index +
				(int)(t * ((int)Q->color.index -
					 	(int)P->color.index));
		    }

		    if (P_code)
/*
			R->flag = (XGLI_CMASK | XGLI_CCODE)
					      | XGL_EDGE_IS_INTERNAL;
*/
			R->flag = XGL_EDGE_IS_INTERNAL;
		    else
/*
			R->flag = Q->flag | XGLI_CMASK;
*/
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

	Xgl_pt_f3d*	out_geom_ptr;
	Xgl_usgn32*	out_flag_ptr;
	Xgl_color*	out_color_ptr;
	float		w;

	if (! close_requested)
	    n_cur_s--;

	out_geom_ptr = (Xgl_pt_f3d*) out->geom_ptr.base_ptr;
	out_flag_ptr = (Xgl_usgn32*) out->flag_ptr.base_ptr;
	out_color_ptr = (Xgl_color*) out->color_ptr.base_ptr;

	for (i = 0; i < n_cur_s; i++) {
	    w = cur_stage[i]->w;
	    out_geom_ptr->x = cur_stage[i]->x / w;
	    out_geom_ptr->y = cur_stage[i]->y / w;
	    out_geom_ptr->z = cur_stage[i]->z / w;
	    XGLI_INCR(out_geom_ptr, Xgl_pt_f3d*, out->geom_ptr.step_size);
	    *out_flag_ptr = cur_stage[i]->flag;
	    XGLI_INCR(out_flag_ptr, Xgl_usgn32*, out->flag_ptr.step_size);
	    if (clip_ctx->pt_type & XGL__CLR) {
		*out_color_ptr = cur_stage[i]->color;
		XGLI_INCR(out_color_ptr, Xgl_color*, out->color_ptr.step_size);
	    }
	}
	out->current_num_points = n_cur_s;
    } else
	out->current_num_points = 0;
}


//
//  clipPgon()
//
//	Front end for polygon clipper - this routine takes a polygon
//	and transforms it to DC4, saving the results in a pt_color_flag_f3d
//	array.  If the clip-negative-w flag is set, then each point is
//	first negated.
//

void XglSwpCtx3dDef::clipPolygon(
    Xgli_point_list*	ipl,
    Xgli_point_list*	opl,
    Xgl_boolean		xform_flag,
    Xgl_boolean		clip_neg_w)
{
    const Xgl_bounds_d3d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgl_matrix_f3d*	m;
    Xgli_3d_clip_pt_list	pt_list;
    Xgli_3d_clip_pt*	pts;
    Xgli_3d_clip_pt*	p;
    Xgl_usgn32		num_pts;
    Xgl_pt_f3d*		geom_ptr;
    Xgl_color*		color_ptr;
    Xgl_usgn32*		flag_ptr;
    Xgl_usgn32		geom_step;
    Xgl_usgn32		color_step;
    Xgl_usgn32		flag_step;
    Xgl_usgn32		pt_type, i;
    float		m00, m01, m02, m03;
    float		m10, m11, m12, m13;
    float		m20, m21, m22, m23;
    float		m30, m31, m32, m33;
    float		x, y, z, w;

    //
    //  Allocate space for the transformed boundary.
    //
    num_pts = ipl->current_num_points;
    pts = new Xgli_3d_clip_pt[num_pts];
    if (! pts)
	return;
    pt_list.pts = pts;
    pt_list.num_pts = num_pts;

    //
    //  Load in the mc-to-dc transform.
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC3_TO_DC(m);

    //
    //  Set up the clip context.
    //
    clip_ctx.pt_type = pt_type = ipl->pt_type;
    clip_ctx.mask = viewGrpItf->getVclipActivity();
    clip_ctx.rgb_color = (ctx->getDevice()->getColorType() == XGL_COLOR_RGB);

    clip_ctx.plane[0] = bounds.xmin;
    clip_ctx.plane[1] = bounds.xmax;
    clip_ctx.plane[2] = bounds.ymin;
    clip_ctx.plane[3] = bounds.ymax;
    clip_ctx.plane[4] = bounds.zmin;
    clip_ctx.plane[5] = bounds.zmax;

    geom_ptr = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;
    color_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
    color_step = ipl->color_ptr.step_size;
    flag_ptr = (Xgl_usgn32*) ipl->flag_ptr.base_ptr;
    flag_step = ipl->flag_ptr.step_size;

    //
    //  Loop through the points, transforming each to DC
    //
    if (xform_flag) {
        for (i = 0, p = pts; i < num_pts; i++, p++) {
	    if (pt_type & XGL__HOM) {
	        XGLI_TRANSFORM_MC4_TO_DC(((Xgl_pt_f3h*)geom_ptr), x, y, z, w);
	    } else {
	        XGLI_TRANSFORM_MC3_TO_DC(geom_ptr, x, y, z, w);
	    }
	    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
	    if (clip_neg_w) {
	        p->x = -x;
	        p->y = -y;
	        p->z = -z;
	        p->w = -w;
	    } else {
	        p->x = x;
	        p->y = y;
	        p->z = z;
	        p->w = w;
	    }
	    if (pt_type & XGL__CLR) {
	        p->color = *color_ptr;
	        XGLI_INCR(color_ptr, Xgl_color*, color_step);
	    }
	    if (pt_type & XGL__FLG)
	        p->flag = *flag_ptr;
	    else
	        p->flag = 1;
	    XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
        }
    } else {
        for (i = 0, p = pts; i < num_pts; i++, p++) {
	    p->x = geom_ptr->x;
	    p->y = geom_ptr->y;
	    p->z = geom_ptr->z;
	    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
	    if (pt_type & XGL__HOM)
		p->w = ((Xgl_pt_f3h*) geom_ptr)->w;
	    else
		p->w = 1.0;
	    if (pt_type & XGL__CLR) {
	        p->color = *color_ptr;
	        XGLI_INCR(color_ptr, Xgl_color*, color_step);
	    }
	    if (pt_type & XGL__FLG)
	        p->flag = *flag_ptr;
	    else
	        p->flag = 1;
	    XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
	}
    }

    xgli_swp_clip_boundary(&clip_ctx, &pt_list, opl);

    XGLI_DELETE_ARRAY(pts);
}


//
//  clip_clip_tstar()
//
//      Front end for polygon clipper - this routine takes a polygon
//      and transforms it to DC4, saving the results in a pt_color_flag_f3d
//      array.  If the clip-negative-w flag is set, then each point is
//      first negated.
//
 
void XglSwpCtx3dDef::clipTstar(
    Xgli_point_list*    ipl,
    Xgli_point_list*    saved_pl,
    Xgli_point_list*    opl,
    Xgl_boolean         xform_flag,
    Xgl_boolean         clip_neg_w)
{
    const Xgl_bounds_d3d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgl_matrix_f3d*     m;
    Xgli_3d_clip_pt_list        pt_list;
    Xgli_3d_clip_pt*    pts;
    Xgli_3d_clip_pt*    p;
    Xgl_usgn32          num_pts;
    Xgl_pt_f3d*         geom_ptr;
    Xgl_pt_f3d*         first_geom_ptr;
    Xgl_color*          color_ptr;
    Xgl_color*          first_color_ptr;
    Xgl_usgn32*         flag_ptr;
    Xgl_usgn32*         first_flag_ptr;
    Xgl_usgn32          geom_step;
    Xgl_usgn32          color_step;
    Xgl_usgn32          flag_step;
    Xgl_usgn32          pt_type, i;
    float               m00, m01, m02, m03;
    float               m10, m11, m12, m13;
    float               m20, m21, m22, m23;
    float               m30, m31, m32, m33;
    float               x, y, z, w;
 
    //
    //  Allocate space for the transformed boundary.
    //
    num_pts = 3;        // always 3
    pts = new Xgli_3d_clip_pt[num_pts];
    if (! pts)
        return;
    else
	p = pts;
    pt_list.pts = pts;
    pt_list.num_pts = num_pts;
 
    //
    //  Load in the mc-to-dc transform.
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC3_TO_DC(m);
 
    //
    //  Set up the clip context.
    //
    clip_ctx.pt_type = pt_type = ipl->pt_type;
    clip_ctx.mask = viewGrpItf->getVclipActivity();
    clip_ctx.rgb_color = (ctx->getDevice()->getColorType() == XGL_COLOR_RGB);
 
    clip_ctx.plane[0] = bounds.xmin;
    clip_ctx.plane[1] = bounds.xmax;
    clip_ctx.plane[2] = bounds.ymin;
    clip_ctx.plane[3] = bounds.ymax;
    clip_ctx.plane[4] = bounds.zmin;
    clip_ctx.plane[5] = bounds.zmax;
 
    first_geom_ptr = (Xgl_pt_f3d*) saved_pl->geom_ptr.base_ptr;
    geom_ptr = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;
    first_color_ptr = (Xgl_color*) saved_pl->color_ptr.base_ptr;
    color_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
    color_step = ipl->color_ptr.step_size;
    first_flag_ptr = (Xgl_usgn32*) saved_pl->flag_ptr.base_ptr;
    flag_ptr = (Xgl_usgn32*) ipl->flag_ptr.base_ptr;
    flag_step = ipl->flag_ptr.step_size;
 
    //
    //  Transform first point to DC
    //
    if (xform_flag) {
        if (pt_type & XGL__HOM) {
            XGLI_TRANSFORM_MC4_TO_DC(((Xgl_pt_f3h*)first_geom_ptr), x, y, z, w);        } else {
            XGLI_TRANSFORM_MC3_TO_DC(first_geom_ptr, x, y, z, w);
        }
        XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
        if (clip_neg_w) {
            p->x = -x;
            p->y = -y;
            p->z = -z;
            p->w = -w;
        } else {
            p->x = x;
            p->y = y;
            p->z = z;
            p->w = w;
        }
        if (pt_type & XGL__CLR) {
            p->color = *color_ptr;
            XGLI_INCR(color_ptr, Xgl_color*, color_step);
        }
        if (pt_type & XGL__FLG)
            p->flag = *flag_ptr;
        else
            p->flag = 1;
        XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
    } else {
        p->x = first_geom_ptr->x;
        p->y = first_geom_ptr->y;
        p->z = first_geom_ptr->z;
        if (pt_type & XGL__HOM)
            p->w = ((Xgl_pt_f3h*) first_geom_ptr)->w;
        else
            p->w = 1.0;
        if (pt_type & XGL__CLR) {
            p->color = *color_ptr;
            XGLI_INCR(color_ptr, Xgl_color*, color_step);
        }
        if (pt_type & XGL__FLG)
            p->flag = *flag_ptr;
        else
            p->flag = 1;
        XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
    }
 
    //
    //  Loop through other two points transforming each to DC
    //
    p++;
    if (xform_flag) {
        for (i = 1;  i < num_pts; i++, p++) {
            if (pt_type & XGL__HOM) {
                XGLI_TRANSFORM_MC4_TO_DC(((Xgl_pt_f3h*)geom_ptr), x, y, z, w);
            } else {
                XGLI_TRANSFORM_MC3_TO_DC(geom_ptr, x, y, z, w);
            }
            XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
            if (clip_neg_w) {
                p->x = -x;
                p->y = -y;
                p->z = -z;
                p->w = -w;
            } else {
                p->x = x;
                p->y = y;
                p->z = z;
                p->w = w;
            }
            if (pt_type & XGL__CLR) {
                p->color = *color_ptr;
                XGLI_INCR(color_ptr, Xgl_color*, color_step);
            }
            if (pt_type & XGL__FLG)
                p->flag = *flag_ptr;
            else
                p->flag = 1;
            XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
        }
    } else {
        for (i = 1, p = pts; i < num_pts; i++, p++) {
            p->x = geom_ptr->x;
            p->y = geom_ptr->y;
            p->z = geom_ptr->z;
            if (pt_type & XGL__HOM)
                p->w = ((Xgl_pt_f3h*) geom_ptr)->w;
            else
                p->w = 1.0;
            if (pt_type & XGL__CLR) {
                p->color = *color_ptr;
                XGLI_INCR(color_ptr, Xgl_color*, color_step);
            }
            if (pt_type & XGL__FLG)
                p->flag = *flag_ptr;
            else
                p->flag = 1;
            XGLI_INCR(flag_ptr, Xgl_usgn32*, flag_step);
        }
    }
     
    xgli_swp_clip_boundary(&clip_ctx, &pt_list, opl);
 
    XGLI_DELETE_ARRAY(pts);
}
