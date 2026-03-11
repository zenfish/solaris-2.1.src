/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ModelClipPgon.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

//
//  Polygon model clipping utilities
//

#include <math.h>
#include <malloc.h>
#include "xgli/Device.h"
#include "xgli/Context3d.h"
#include "xgli/ModelClip.h"
#include "xgli/PrimData.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/utils.h"

#ifdef _SOLARIS1
#  define XGLI_REALLOC(p, s)     realloc((malloc_t)(p), (unsigned int)(s))
#  define XGLI_FREE(p)           free((char*) (p))
#else
#  define XGLI_REALLOC(p, s)     realloc((void*)(p), (unsigned int)(s))
#  define XGLI_FREE(p)           free((void*) (p))
#endif

void  XgliUtSetClipCtx(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_3d_mclip_ctx*,
    Xgli_api_point_data*
);

static Xgli_3d_mclip_ctx    mclip_ctx;

/*
 *	Sun Microsystems, inc.
 *
 *	Date: Oct 22th, 1990
 *	Author: Patrick-Gilles Maillot
 *
 * 
 *
 *	fb_3cc_mpgcl.c:
 *		Collection of 3D model clipping algorithms for Polygons
 *		in Xgl.
 */

/*
 *	xgli_mcl_boundary:
 *
 *	This function handles one boundary_polygon clipping.
 *
 *	The polygon is represented in input as one boundary composed
 *	of a list_of_points (user geometry format). The output
 *	is also one boundary composed of a list_of_points (user
 *	geometry format).
 *
 *	Input and output memory spaces are allocated by the caller.
 *
 *	The input polygon (<in>) is clipped against the modelling clipping
 *	planes of the context C.
 *
 *	The clipping is done plane by plane on the entire polygon,
 *	generating a new polygon at each step.
 *
 *	At each step of the clipping, a scalar (lambda) is computed to
 *	provide the parametric value needed for the correct interpo-
 *	lation of coordinates, light components, normals...
 *
 *	When all the clipping planes are scanned, the final polygon
 *	is copied in the output polygon.
 *
 * Notes:
 *      This is basically a Sutherland-Hodgman algorithm. But a non-recursive
 *      version. Some "shortcuts" have been employed in the intersection cal-
 *      culations in homogeneous coordinates.
 *
 *      This program is also designed to handle correctly negative w's.
 *
 */

static void xgli_mcl_boundary(
    register Xgli_3d_mclip_ctx*  clip_ctx,
    register Xgl_pt_type	 pt_type,
    register Xgl_pt_list*        in,
    register Xgl_pt_list*        out)
{
 
  register void		**pre_stage, **cur_stage, **tmp_stage;
  register void		*P, *Q;
  register char		*R;
  const    register Xgli_plane	*plane;
  register Xgl_sgn32	n_pre_s, n_cur_s, n_cur_max;
  register Xgl_sgn32	i, j;
  register Xgl_usgn8	P_code, Q_code, close_requested;
  register float	x, y, z, w;
  double		lambda;
  float			P_plan, Q_plan;
 
 
/*
 * At init, set the previous stage to point to the input points values.
 */
  n_cur_s = in->num_pts;
  if (clip_ctx->pointers_bucket_0_max < (n_cur_s + 64)) {
    if (pre_stage = (void **)malloc(
			(unsigned int) (n_cur_s + 64) * sizeof(void *))) {
      if (clip_ctx->pointers_bucket_0)
        XGLI_FREE(clip_ctx->pointers_bucket_0);
      clip_ctx->pointers_bucket_0 = (void **)pre_stage;
      clip_ctx->pointers_bucket_0_max = n_cur_s + 64;
    } else {
      // TODO: error message here.
      out->num_pts = 0;
      return;
    }
  }
  if (clip_ctx->pointers_bucket_1_max < (n_cur_s + 64)) {
    if (pre_stage = (void **)malloc(
			(unsigned int) (n_cur_s + 64) * sizeof(void *))) {
      if (clip_ctx->pointers_bucket_1)
        XGLI_FREE(clip_ctx->pointers_bucket_1);
      clip_ctx->pointers_bucket_1 = pre_stage;
      clip_ctx->pointers_bucket_1_max = n_cur_s + 64;
    } else {
      // TODO: real error message here (malloc fail)
      out->num_pts = 0;
      return;
    }
  }
  cur_stage = clip_ctx->pointers_bucket_0;
  Q = (void *)(in->pts.f3d);
  for (i = 0; i < n_cur_s; i++, XGLI_INCR(Q, void*, clip_ctx->bump_pointer))
    cur_stage[i] = (void *)(Q);
/*
 * be sure that the polygon is closed
 */
  close_requested = 1;
  R = clip_ctx->gpoints_bucket;
  clip_ctx->gpoints_bucket_index = 0;
 
/*
 * For each of the clipping plane, clip (if necessary).
 */
  if (clip_ctx->clip_w_flag & XGLI_W_NEGATIVE & 0) {
    plane = clip_ctx->Mclip_planes;
    for (i = 0; (i < clip_ctx->num_planes && n_cur_s > 2); i++, plane++) {
/*
 * Close the input polygon if requested.
 */
      if (close_requested) {
        cur_stage[n_cur_s] = cur_stage[0];
        n_cur_s += 1;
        close_requested = 0;
      }
/*
 * switch memory between current and previous.
 */
      pre_stage = cur_stage;
      n_pre_s   = n_cur_s;
      if (cur_stage == clip_ctx->pointers_bucket_0) {
        cur_stage = clip_ctx->pointers_bucket_1;
        n_cur_max = clip_ctx->pointers_bucket_1_max;
      } else {
        cur_stage = clip_ctx->pointers_bucket_0;
        n_cur_max = clip_ctx->pointers_bucket_0_max;
      }
      n_cur_s   = 0; 
/*
 * Start clipping of the previous stage, for the ith clip plane.
 * Output points go in the current_stage memory.
 */
      Q = pre_stage[0];
      XGLI_GET_XYZ(x, y, z, w, Q)
      Q_plan = (plane->p_dot_n * w);
      Q_plan -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      Q_code = (Q_plan < 0.);
/*
 * Special case: If the first vertex of the polygon is completely outside,
 *               then we will have to close the next stage of the polygon
 *               on the first inside point of the polygon.
 */
      if (!Q_code) {
        cur_stage[0] = Q;
        n_cur_s = 1;
        close_requested = 0;
      } else {
        n_cur_s = 0;
        close_requested = 1;
      }
/*
 * Now scan all the subsequent points of the previous stage,
 * compute the intersection with the ith clipping plane.
 */
      for (j = 1; j < n_pre_s; j++) {
        P = Q;
        Q = pre_stage[j];
        P_code = Q_code;
        P_plan = Q_plan;
        XGLI_GET_XYZ(x, y, z, w, Q)
        Q_plan = (plane->p_dot_n * w);
        Q_plan -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        Q_code = (Q_plan < 0.);
/*
 * There is an intersection if one point is "inside" (x_code = 0) and
 * the other one is "outside" (x_code = 1).
 * In this case, compute the interpolated components.
 *
 * We need to ensure that enough memory is available.
 */
        if (n_cur_max < n_cur_s + 3) {
          tmp_stage = (void **)XGLI_REALLOC(
				cur_stage, (n_cur_max + 64) * sizeof (void *));
          if (tmp_stage) {
            if (cur_stage == clip_ctx->pointers_bucket_0) {
              clip_ctx->pointers_bucket_0_max += 64;
            } else {
              clip_ctx->pointers_bucket_1_max += 64;
            }
          } else {
	    // TODO: error here; xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            out->num_pts = 0;
            return;
          }
          cur_stage = tmp_stage;
          n_cur_max += 64;
        }
        if (P_code ^ Q_code) {
          lambda = P_plan / (P_plan - Q_plan);
          if (clip_ctx->gpoints_bucket_index >= clip_ctx->gpoints_bucket_max) {
            if (clip_ctx->gpoints_bucket) {
              R = (char*) XGLI_REALLOC(clip_ctx->gpoints_bucket,
                         (clip_ctx->gpoints_bucket_max + 128) *
                          clip_ctx->bump_pointer);
            } else {
              R = (char*) malloc((unsigned int)
	      ((clip_ctx->gpoints_bucket_max + 128) * clip_ctx->bump_pointer));
            }
            if (R) {
              clip_ctx->gpoints_bucket_max += 128;
              clip_ctx->gpoints_bucket = R;
            } else {
	      // TODO: error here; xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
              out->num_pts = 0;
              return;
            }
          }
/*
 * Compute intersecction in the location pointed to by R;
 */
          XGLI_COMPUTE_INTERSECTION(R, Q_code);
          cur_stage[n_cur_s] = (void *)(R);
          n_cur_s += 1;
          clip_ctx->gpoints_bucket_index += 1;
          R += clip_ctx->bump_pointer;
        }
/*
 * If the "end_point" is "inside", then copy the pointer to the current
 * stage buffer.
 */
        if (!Q_code) {
          cur_stage[n_cur_s] = Q;
          n_cur_s += 1;
        }
      }
    }
  } else {
    plane = clip_ctx->Mclip_planes;
    for (i = 0; (i < clip_ctx->num_planes && n_cur_s > 2); i++, plane++) {
/*
 * Close the input polygon if requested.
 */
      if (close_requested) {
        cur_stage[n_cur_s] = cur_stage[0];
        n_cur_s += 1;
        close_requested = 0;
      }
/*
 * switch memory between current and previous.
 */
      pre_stage = cur_stage;
      n_pre_s   = n_cur_s;
      if (cur_stage == clip_ctx->pointers_bucket_0) {
        cur_stage = clip_ctx->pointers_bucket_1;
        n_cur_max = clip_ctx->pointers_bucket_1_max;
      } else {
        cur_stage = clip_ctx->pointers_bucket_0;
        n_cur_max = clip_ctx->pointers_bucket_0_max;
      }
      n_cur_s   = 0; 
/*
 * Start clipping of the previous stage, for the ith clip plane.
 * Output points go in the current_stage memory.
 */
      Q = pre_stage[0];
      XGLI_GET_XYZ(x, y, z, w, Q)
      Q_plan = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      Q_plan -= (plane->p_dot_n * w);
      Q_code = (Q_plan < 0.);
/*
 * Special case: If the first vertex of the polygon is completely outside,
 *               then we will have to close the next stage of the polygon
 *               on the first inside point of the polygon.
 */
      if (!Q_code) {
        cur_stage[0] = Q;
        n_cur_s = 1;
        close_requested = 0;
      } else {
        n_cur_s = 0;
        close_requested = 1;
      }
/*
 * Now scan all the subsequent points of the previous stage,
 * compute the intersection with the ith clipping plane.
 */
      for (j = 1; j < n_pre_s; j++) {
        P = Q;
        Q = pre_stage[j];
        P_code = Q_code;
        P_plan = Q_plan;
        XGLI_GET_XYZ(x, y, z, w, Q)
        Q_plan = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        Q_plan -= (plane->p_dot_n * w);
        Q_code = (Q_plan < 0.);
/*
 * There is an intersection if one point is "inside" (x_code = 0) and
 * the other one is "outside" (x_code = 1).
 * In this case, compute the interpolated components.
 *
 * We need to ensure that enough memory is available.
 */
        if (n_cur_max < n_cur_s + 3) {
          tmp_stage = (void **)XGLI_REALLOC(
			cur_stage, (n_cur_max + 64) * sizeof (void *));
          if (tmp_stage) {
            if (cur_stage == clip_ctx->pointers_bucket_0) {
              clip_ctx->pointers_bucket_0_max += 64;
            } else {
              clip_ctx->pointers_bucket_1_max += 64;
            }
          } else {
	    // TODO: error here; xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            out->num_pts = 0;
            return;
          }
          cur_stage = tmp_stage;
          n_cur_max += 64;
        }
        if (P_code ^ Q_code) {
          lambda = P_plan / (P_plan - Q_plan);
          if (clip_ctx->gpoints_bucket_index >= clip_ctx->gpoints_bucket_max) {
            if (clip_ctx->gpoints_bucket) {
              R = (char*) XGLI_REALLOC(clip_ctx->gpoints_bucket,
                         (clip_ctx->gpoints_bucket_max + 128) *
                          clip_ctx->bump_pointer);
            } else {
              R = (char*) malloc((unsigned int)
	      ((clip_ctx->gpoints_bucket_max + 128) * clip_ctx->bump_pointer));
            }
            if (R) {
              clip_ctx->gpoints_bucket_max += 128;
              clip_ctx->gpoints_bucket = R;
            } else {
	      // TODO: error here; xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
              out->num_pts = 0;
              return;
            }
          }
/*
 * Compute intersecction in the location pointed to by R;
 */
          XGLI_COMPUTE_INTERSECTION(R, Q_code);
          cur_stage[n_cur_s] = (void *)(R);
          n_cur_s += 1;
          clip_ctx->gpoints_bucket_index += 1;
          R += clip_ctx->bump_pointer;
        }
/*
 * If the "end_point" is "inside", then copy the pointer to the current
 * stage buffer.
 */
        if (!Q_code) {
          cur_stage[n_cur_s] = Q;
          n_cur_s += 1;
        }
      }
    }
  }
/*  
 * The polygon has been clipped against all (enabled) clipping planes.
 * "Copy" the result to the output.
 */
  if (n_cur_s > 2) {
    if (!(close_requested)) n_cur_s -= 1;
    j = clip_ctx->bump_pointer;
    if (!(out->pts.f3d = (Xgl_pt_f3d*) malloc((unsigned int) (j * n_cur_s)))) {
      out->num_pts = 0;
      // TODO: error here; xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
      return;
    }
    Q = (void *)(out->pts.f3d);
    for (i = 0; i < n_cur_s; i++, XGLI_INCR(Q, void*, j)) {
      memcpy((char *)Q, cur_stage[i], (unsigned int) j);
    }
    out->num_pts  = n_cur_s;
  } else {
    out->num_pts = 0;
  }
  return;
}



/*
 *	XgliUtModelClipPgon:
 *
 *	Xgl 3D polygon model clipping. 
 *
 * Notes:
 * We also handle the cases where w (the homogeneous component) is
 * negative. W can be negative for all the points of the boundary. In this
 * case, The context flag CLIP_PLUS_W_ONLY specifies if the complete
 * boundary has to be rejected or not. If, for a specified boundary, some
 * w are positive and some other negatives, then the boundary is "normally"
 * clipped, but is the CLIP_PLUS_W_ONLY flag is set to FALSE, authorizing
 * negative w in the primitive, then the boundary is inverted (coordinates
 * multiplied by -1.0) and clipped again.
 *
 * For a polygon, (n boundaries, m points; m = sigma(m))
 *                                              1     i
 * the worst case is to be clipped at each vertex, so each vertex can
 * give a new boundary of 2 vertices.
 *
 * This gives (m - 1) boundaries, 3m points... or something like this.
 *
 *
 */

Xgl_sgn32 XgliUtModelClipPgon(
    XglContext3d*	ctx,
    XglViewGrp3dItf*	view_grp,
    Xgli_api_data*	data_in,
    Xgli_api_data*	data_out)
{
    register Xgl_pt_list*	in_pl = data_in->point_data.pt_lists;
    register Xgl_pt_list**	out_pl = &data_out->point_data.pt_lists;
    register Xgl_sgn32		num_pl = data_in->point_data.num_pt_lists;
    register Xgl_sgn32		i, j;
    register Xgl_pt_type	pt_type;
    register Xgl_pt_list	*pl_in, *pl_cl;
    register Xgli_3d_mclip_ctx	*clip_ctx;

/*
 * Set internal info in the model clipping cache.
 */
  clip_ctx = &mclip_ctx;
  pt_type = in_pl->pt_type;
  XgliUtSetClipCtx(ctx, view_grp, clip_ctx, &data_in->point_data);

  *data_out = *data_in;

/*
 * Ensure memory ...
 */
  if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
    pl_cl = (Xgl_pt_list *)(malloc(
			(unsigned int) num_pl * 2 * sizeof(Xgl_pt_list)));
  } else {
    pl_cl = (Xgl_pt_list *)(malloc(
			(unsigned int) num_pl * sizeof(Xgl_pt_list)));
  }
  if (!(pl_cl)) {
    // TODO: error here; xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
    return(0);
  }
  *out_pl = pl_cl;
/*
 * Now clip (or not if not needed) the 'level' data into the 'level1'
 */
  clip_ctx->clip_w_flag = XGLI_W_POSITIVE;
  pl_in = in_pl;
  j = 0;
  for (i = 0; i < num_pl; i++, pl_in++) {
    xgli_mcl_boundary(clip_ctx, pt_type, pl_in, pl_cl);
    if (pl_cl->num_pts > 0) {
      pl_cl->pt_type = pt_type;
      pl_cl->bbox = (Xgl_bbox *)0;
      pl_cl += 1;
      j += 1;
    }
  }
  if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
    clip_ctx->clip_w_flag = XGLI_W_NEGATIVE;
    pl_in = in_pl;
    for (i = 0; i < num_pl; i++, pl_in++) {
      xgli_mcl_boundary(clip_ctx, pt_type, pl_in, pl_cl);
      if (pl_cl->num_pts > 0) {
        pl_cl->pt_type = pt_type;
        pl_cl->bbox = (Xgl_bbox *)0;
        pl_cl += 1;
        j += 1;
      }
    } 
  }

  data_out->point_data.num_pt_lists = j;
  return (j);
}
