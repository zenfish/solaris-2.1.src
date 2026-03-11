/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ModelClipTstrip.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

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

typedef unsigned int u_int;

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
 *	Date:	October 25, 1990
 *	Author:	Patrick-Gilles Maillot
 *
 *	Date:	July 31st, 1992
 *		ported to 3.0/C++ - dl
 * 
 *
 *	fb_3cc_mtscl.c:
 *		Model clipping of Triangle strips
 *		in Xgl.
 */

/*
 * Intersection macros
 */

#define XGLI_ENSURE_BUCKET_ARRAY					\
  if (clip_ctx->gpoints_bucket_index >= clip_ctx->gpoints_bucket_max) {	\
    if (clip_ctx->gpoints_bucket) {					\
      C = (char *)XGLI_REALLOC(clip_ctx->gpoints_bucket,		\
        (clip_ctx->gpoints_bucket_max + 128) * clip_ctx->bump_pointer);	\
    } else {								\
      C = (char *)malloc((u_int)((clip_ctx->gpoints_bucket_max + 128)		\
        * clip_ctx->bump_pointer));					\
    }									\
    if (C) {								\
      clip_ctx->gpoints_bucket_max += 128;				\
      clip_ctx->gpoints_bucket = C;					\
    } else {								\
      /* TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0); */ \
      out->num_pts = 0;							\
      return;								\
    }									\
  }



#define XGLI_POINT_COPY_FLAG_3D(P, S)					\
  XGLI_ENSURE_BUCKET_ARRAY						\
  memcpy(C, (char *)P, (u_int)clip_ctx->bump_pointer);				\
  if (clip_ctx->fg_offset) {						\
    *(Xgl_sgn32 *)(C + clip_ctx->fg_offset) = (S); 			\
  }									\
  cur_stage[n_cur_s] = C;                                               \
  n_cur_s += 1;                                                         \
  clip_ctx->gpoints_bucket_index += 1;                                  \
  C += clip_ctx->bump_pointer;

#define XGLI_POINT_COPY_3D(P)						\
  cur_stage[n_cur_s] = P;						\
  n_cur_s += 1;


static void xgli_point_inter_3d(
    Xgli_3d_mclip_ctx	*clip_ctx,
    Xgl_pt_type		pt_type,
    char		*C,
    void		*P,
    float		P_plan,
    void		*Q,
    float		Q_plan,
    Xgl_usgn32		S)
{
  double	lambda;

  lambda = P_plan / (P_plan - Q_plan);
  if (pt_type & XGL_FLT) { 
    *(float *)(C) = lambda * (*(float *)(Q) -
                              *(float *)(P))
                           + *(float *)(P); 
    *(float *)(C + sizeof(float)) =
      lambda * (*(float *)((char *)Q + sizeof(float)) -
                *(float *)((char *)P + sizeof(float)))
             + *(float *)((char *)P + sizeof(float)); 
    *(float *)(C + 2 * sizeof(float)) =
      lambda * (*(float *)((char *)Q + 2 * sizeof(float)) -
                *(float *)((char *)P + 2 * sizeof(float)))
             + *(float *)((char *)P + 2 * sizeof(float)); 
    if (pt_type & XGL__HOM) { 
      *(float *)(C + 3 * sizeof(float)) =
        lambda * (*(float *)((char *)Q + 3 * sizeof(float)) -
                  *(float *)((char *)P + 3 * sizeof(float)))
               + *(float *)((char *)P + 3 * sizeof(float)); 
    } 
  } else { 
    *(Xgl_sgn32 *)(C) = (Xgl_sgn32)(lambda * (*(Xgl_sgn32 *)(Q) -
                                              *(Xgl_sgn32 *)(P))
                                           + *(Xgl_sgn32 *)(P)); 
    *(Xgl_sgn32 *)(C + sizeof(Xgl_sgn32)) = (Xgl_sgn32)(lambda *
      (*(Xgl_sgn32 *)((char *)Q + sizeof(Xgl_sgn32)) -
       *(Xgl_sgn32 *)((char *)P + sizeof(Xgl_sgn32))) +
      *(Xgl_sgn32 *)((char *)P + sizeof(Xgl_sgn32))); 
    *(Xgl_sgn32 *)(C + 2 * sizeof(Xgl_sgn32)) = (Xgl_sgn32)(lambda *
      (*(Xgl_sgn32 *)((char *)Q + 2 * sizeof(Xgl_sgn32)) -
       *(Xgl_sgn32 *)((char *)P + 2 * sizeof(Xgl_sgn32))) +
      *(Xgl_sgn32 *)((char *)P + 2 * sizeof(Xgl_sgn32))); 
    if (pt_type & XGL__HOM) { 
      *(Xgl_sgn32 *)(C + 3 * sizeof(Xgl_sgn32)) = (Xgl_sgn32)(lambda *
        (*(Xgl_sgn32 *)((char *)Q + 3 * sizeof(Xgl_sgn32)) -
         *(Xgl_sgn32 *)((char *)P + 3 * sizeof(Xgl_sgn32))) +
        *(Xgl_sgn32 *)((char *)P + 3 * sizeof(Xgl_sgn32))); 
    } 
  } 
  if (clip_ctx->ic_offset) { 
    *(Xgl_sgn32 *)(C + clip_ctx->ic_offset) = lambda *
      (*(Xgl_sgn32 *)((char *)Q + clip_ctx->ic_offset) -
       *(Xgl_sgn32 *)((char *)P + clip_ctx->ic_offset)) +
      *(Xgl_sgn32 *)((char *)P + clip_ctx->ic_offset); 
  } 
  if (clip_ctx->tc_offset) { 
    *(float *)(C + clip_ctx->tc_offset) = lambda *
      (*(float *)((char *)Q + clip_ctx->tc_offset) -
       *(float *)((char *)P + clip_ctx->tc_offset)) +
      *(float *)((char *)P + clip_ctx->tc_offset); 
    *(float *)(C + clip_ctx->tc_offset + sizeof(float)) = lambda *
      (*(float *)((char *)Q + clip_ctx->tc_offset + sizeof(float)) -
       *(float *)((char *)P + clip_ctx->tc_offset + sizeof(float))) +
      *(float *)((char *)P + clip_ctx->tc_offset + sizeof(float)); 
    *(float *)(C + clip_ctx->tc_offset + 2 * sizeof(float)) = lambda *
      (*(float *)((char *)Q + clip_ctx->tc_offset + 2 * sizeof(float)) -
       *(float *)((char *)P + clip_ctx->tc_offset + 2 * sizeof(float))) +
      *(float *)((char *)P + clip_ctx->tc_offset + 2 * sizeof(float)); 
  } 
  if (clip_ctx->nm_offset) { 
    *(float *)(C + clip_ctx->nm_offset) = lambda *
      (*(float *)((char *)Q + clip_ctx->nm_offset) -
       *(float *)((char *)P + clip_ctx->nm_offset)) +
      *(float *)((char *)P + clip_ctx->nm_offset); 
    *(float *)(C + clip_ctx->nm_offset + sizeof(float)) = lambda *
      (*(float *)((char *)Q + clip_ctx->nm_offset + sizeof(float)) -
       *(float *)((char *)P + clip_ctx->nm_offset + sizeof(float))) +
      *(float *)((char *)P + clip_ctx->nm_offset + sizeof(float)); 
    *(float *)(C + clip_ctx->nm_offset + 2 * sizeof(float)) = lambda *
      (*(float *)((char *)Q + clip_ctx->nm_offset + 2 * sizeof(float)) -
       *(float *)((char *)P + clip_ctx->nm_offset + 2 * sizeof(float))) +
      *(float *)((char *)P + clip_ctx->nm_offset + 2 * sizeof(float)); 
  } 
  if (clip_ctx->fg_offset) { 
    *(Xgl_sgn32 *)(C + clip_ctx->fg_offset) = (S); 
  } 
}


/*
 *	xgli_mcl_strip:
 *		3D triangle strip clipper. A triangle strip is made of
 *		vertices logocally organized in triangles (...). The first
 *		triangle is composed of the vertices 0, 1, and 2. The second
 *		triangle is represented by the vertices 1, 2, and 3, and so
 *		on until the last vertex.
 *
 *		As presented in the algorithm, a triangle strip outputs only
 *		one triangle strip. This is possible if degenerate triangles
 *		are acceptable.
 *
 *		See Notes section at beginning of xgli_3d_triangle_strip_clip
 *		routine for explanation of f_ind and f_cur parameters.
 *
 * Notes:
 *      This is basically a Sutherland-Hodgman algorithm. But a non-recursive
 *      version. Some "shortcuts" have been employed in the intersection cal-
 *      culations in homogeneous coordinates.
 *
 *	This is not as fast as a triangle-specialized algorithm, but it can
 *	handle ANY size/complexity triangle-strip.
 *
 *      This program is also designed to handle correctly negative w's.
 *
 */

static void xgli_mcl_strip(
    Xgli_3d_mclip_ctx	*clip_ctx,
    Xgl_pt_type		pt_type,
    Xgl_pt_list*	in,
    Xgl_facet_list*	in_f,
    Xgl_pt_list*	out,
    Xgl_facet_list*	out_f)
{
    register void	**pre_stage, **cur_stage, **tmp_stage;
    register void	*P, *Q, *R;
    register char	*C;
    const    register   Xgli_plane	*plane;
    register Xgl_sgn32	*facet1, *facet2;
    register Xgl_sgn32	n_pre_s, n_cur_s, n_cur_max;
    register Xgl_sgn32	i, n;
    register Xgl_usgn8	clip_code;
    float		P_plan, Q_plan, R_plan;
    float		x, y, z, w;

 
/*
 * At init, set the previous stage point to the input points values.
 */

  n_cur_s = in->num_pts;
  if (clip_ctx->pointers_bucket_0_max < (n_cur_s + 64)) {
    if (pre_stage = (void **)malloc((u_int)(n_cur_s + 64) * sizeof(void *))) {
      if (clip_ctx->pointers_bucket_0)
        XGLI_FREE(clip_ctx->pointers_bucket_0);
      clip_ctx->pointers_bucket_0 = pre_stage;
      clip_ctx->pointers_bucket_0_max = n_cur_s + 64;
    } else {
      // TODO error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
      out->num_pts = 0;
      return;
    }
  }  
  if (clip_ctx->pointers_bucket_1_max < (n_cur_s + 64)) {
    if (pre_stage = (void **)malloc((u_int)(n_cur_s + 64) * sizeof(void *))) {
      if (clip_ctx->pointers_bucket_1)
        XGLI_FREE(clip_ctx->pointers_bucket_1);
      clip_ctx->pointers_bucket_1 = pre_stage;
      clip_ctx->pointers_bucket_1_max = n_cur_s + 64;
    } else {
      // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
      out->num_pts = 0;
      return;
    }
  }
  cur_stage = clip_ctx->pointers_bucket_0;
  Q = (void *)(in->pts.f3d);
  for (i = 0; i < n_cur_s; i++, XGLI_INCR(Q, void*, clip_ctx->bump_pointer)) {
    cur_stage[i] = (void *)(Q);
  }
  facet1 = (Xgl_sgn32 *)0;
  facet2 = (Xgl_sgn32 *)0;
  if (in_f) {
    facet2 = (Xgl_sgn32 *)(malloc((u_int)(n_cur_s) * sizeof(Xgl_sgn32)));
    if (!facet2) {
      // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
      out->num_pts = 0;
      return;
    }
    facet2[0] = facet2[1] = 0;
    for (i = 2; i < n_cur_s; i++) {
      facet2[i] = i - 2;
    }
  }

  C = clip_ctx->gpoints_bucket;
  clip_ctx->gpoints_bucket_index = 0;
/*
 * For each of the clipping plane, clip (if necessary).
 */
  if (clip_ctx->clip_w_flag & XGLI_W_NEGATIVE & 0) {
    plane = clip_ctx->Mclip_planes;
    for (i = 0; (i < clip_ctx->num_planes && n_cur_s > 2); i++, plane++) {
/*
 * switch memory between current and previous.
 */
      pre_stage = cur_stage;
      n_pre_s   = n_cur_s;
      if (in_f) {
        if (facet1)
          XGLI_FREE(facet1);
        facet1 = facet2;
        facet2 = (Xgl_sgn32 *)(malloc((u_int)n_pre_s * 2 * sizeof(Xgl_sgn32)));
        if (!facet2) {
	  // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
          out->num_pts = 0;
          return;
        }
      }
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
/*
 * Start clipping of the triangle strip from the "previous" stage
 * into the "current" stage, for the ith clip plane.
 *
 * Process the first point of the triangle strip.
 *
 * NOTE: Facet indices only have to be processed after first two points in
 *	 triangle strip have been taken care of.
 */
      clip_code = 0;
      n = 0;
      Q = pre_stage[n];
      XGLI_GET_XYZ(x, y, z, w, Q)
      Q_plan = (plane->p_dot_n * w);
      Q_plan -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      clip_code |= (((int)(Q_plan < 0.)) << 1);

/*
 * Now, process the second point of the triangle strip.
 */
      n = 1;
      R = pre_stage[n];
      XGLI_GET_XYZ(x, y, z, w, R)
      R_plan = (plane->p_dot_n * w);
      R_plan -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      clip_code |= (((int)(R_plan < 0.)) << 2);
/*
 * (Q, R) represents the first line segment of the first triangle of
 * the triangle strip (still following?). We need to clip it as a line
 * to ensure the first two points.
 */
      n = clip_code >> 1;
      switch (n) {
        case 0:		/* Q and R inside */
          XGLI_POINT_COPY_3D(Q)
          XGLI_POINT_COPY_3D(R)
          break;
        case 1:		/* Q outside, R inside */
          XGLI_ENSURE_BUCKET_ARRAY
          xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
          cur_stage[n_cur_s] = C;
          n_cur_s += 1;
          clip_ctx->gpoints_bucket_index += 1;
          C += clip_ctx->bump_pointer;
          XGLI_POINT_COPY_3D(R)
          break;
        case 2:		/* Q inside, R outside */
          XGLI_POINT_COPY_3D(Q)
          if (clip_ctx->fg_offset) {
            XGLI_ENSURE_BUCKET_ARRAY
            xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 
            (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
            cur_stage[n_cur_s] = C;
            n_cur_s += 1;
            clip_ctx->gpoints_bucket_index += 1;
            C += clip_ctx->bump_pointer;
          } else {
            XGLI_ENSURE_BUCKET_ARRAY
            xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
            cur_stage[n_cur_s] = C;
            n_cur_s += 1;
            clip_ctx->gpoints_bucket_index += 1;
            C += clip_ctx->bump_pointer;
          }
          break;
        case 3:		/* Q and R outside */
        default:
          break;
      }

/*   
 * Process each subsequent point of the triangle strip.
 * P, Q, R form the (n-2)ith triangle of the srtip. 
 */ 
      for (n = 2; n < n_pre_s; n++) {

        clip_code >>= 1;
        P = Q;
        Q = R;
        P_plan = Q_plan;
        Q_plan = R_plan;
        R = pre_stage[n];

        XGLI_GET_XYZ(x, y, z, w, R)
        R_plan = (plane->p_dot_n * w);
        R_plan -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        clip_code |= (((int)(R_plan < 0.)) << 2);
/*
 * We need to ensure that enough memory is available.
 */
        if (n_cur_max < n_cur_s + 3) {
          tmp_stage = (void **)XGLI_REALLOC(cur_stage,
				(u_int)(n_cur_max + 64) * sizeof (void *));
          if (tmp_stage) {
            if (cur_stage == clip_ctx->pointers_bucket_0) {
              clip_ctx->pointers_bucket_0_max += 64;
            } else {
              clip_ctx->pointers_bucket_1_max += 64;
            }
          } else {
	    // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            out->num_pts = 0;
            return;
          }
          cur_stage = tmp_stage;
          n_cur_max += 64;
        }
/*
 * clip_code has now 3 bits that represent the "position" of the triangle in
 * respect to the clip boundary. 8 different cases can occur.
 */
        switch (clip_code) {
          case 0:	/* all inside */
            if (in_f)
              facet2[n_cur_s] = facet1[n];
            XGLI_POINT_COPY_3D(R)
            break;
          case 1:	/* P outside, Q and R inside */
            if (in_f) {
              facet2[n_cur_s] = facet1[n];
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              facet2[n_cur_s] = facet1[n];
              XGLI_POINT_COPY_FLAG_3D(Q, 0);
              facet2[n_cur_s] = facet1[n];
              XGLI_POINT_COPY_3D(R)
            } else {
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              XGLI_POINT_COPY_FLAG_3D(Q, 0);
              XGLI_POINT_COPY_3D(R)
            }
            break;
          case 2:	/* P inside, Q outside and R inside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE))
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE))
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R, 0)
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R, 0)
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE))
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE))
              } else {
                XGLI_POINT_COPY_FLAG_3D(R, 0)
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(R, 0)
              }
            }
            break;
          case 3:	/* P and Q outside, R inside */
            if (in_f) {
              facet2[n_cur_s] = facet1[n];
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              if (n_cur_s > 1) {
                facet2[n_cur_s] = facet1[n];
                cur_stage[n_cur_s] = cur_stage[n_cur_s - 1];
                n_cur_s += 1;
              }
              facet2[n_cur_s] = facet1[n];
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              facet2[n_cur_s] = facet1[n];
              XGLI_POINT_COPY_3D(R)
            } else {
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              if (n_cur_s > 1) {
                cur_stage[n_cur_s] = cur_stage[n_cur_s - 1];
                n_cur_s += 1;
              }
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              XGLI_POINT_COPY_3D(R)
            }
            break;
          case 4:	/* P and Q inside, R outside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            }
            break;
          case 5:	/* P outside, Q inside, R outside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            }
            break;
          case 6:	/* P inside, Q and R outside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D((C-clip_ctx->bump_pointer), 0)
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_3D(C)
                C += clip_ctx->bump_pointer;
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D((C-clip_ctx->bump_pointer), 0)
              } else {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                XGLI_POINT_COPY_3D(C)
                C += clip_ctx->bump_pointer;
              }
            }
            break;
          case 7:	/* P, Q and R outside */
          default:
            break;
        }
      }
    }
  } else {
    plane = clip_ctx->Mclip_planes;
    for (i = 0; (i < clip_ctx->num_planes && n_cur_s > 2); i++, plane++) {
/*
 * switch memory between current and previous.
 */
      pre_stage = cur_stage;
      n_pre_s   = n_cur_s;
      if (in_f) {
        if (facet1)
          XGLI_FREE(facet1);
        facet1 = facet2;
        facet2 = (Xgl_sgn32 *)(malloc((u_int)n_pre_s * 2 * sizeof(Xgl_sgn32)));
        if (!facet2) {
	  // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
          out->num_pts = 0;
          return;
        }
      }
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
/*
 * Start clipping of the triangle strip from the "previous" stage
 * into the "current" stage, for the ith clip plane.
 *
 * Process the first point of the triangle strip.
 *
 * NOTE: Facet indices only have to be processed after first two points in
 *	 triangle strip have been taken care of.
 */
      clip_code = 0;
      n = 0;
      Q = pre_stage[n];
      XGLI_GET_XYZ(x, y, z, w, Q)
      Q_plan = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      Q_plan -= (plane->p_dot_n * w);
      clip_code |= (((int)(Q_plan < 0.)) << 1);

/*
 * Now, process the second point of the triangle strip.
 */
      n = 1;
      R = pre_stage[n];
      XGLI_GET_XYZ(x, y, z, w, R)
      R_plan = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      R_plan -= (plane->p_dot_n * w);
      clip_code |= (((int)(R_plan < 0.)) << 2);
/*
 * (Q, R) represents the first line segment of the first triangle of
 * the triangle strip (still following?). We need to clip it as a line
 * to ensure the first two points.
 */
      n = clip_code >> 1;
      switch (n) {
        case 0:		/* Q and R inside */
          XGLI_POINT_COPY_3D(Q)
          XGLI_POINT_COPY_3D(R)
          break;
        case 1:		/* Q outside, R inside */
          XGLI_ENSURE_BUCKET_ARRAY
          xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
          cur_stage[n_cur_s] = C;
          n_cur_s += 1;
          clip_ctx->gpoints_bucket_index += 1;
          C += clip_ctx->bump_pointer;
          XGLI_POINT_COPY_3D(R)
          break;
        case 2:		/* Q inside, R outside */
          XGLI_POINT_COPY_3D(Q)
          if (clip_ctx->fg_offset) {
            XGLI_ENSURE_BUCKET_ARRAY
            xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 
            (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
            cur_stage[n_cur_s] = C;
            n_cur_s += 1;
            clip_ctx->gpoints_bucket_index += 1;
            C += clip_ctx->bump_pointer;
          } else {
            XGLI_ENSURE_BUCKET_ARRAY
            xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
            cur_stage[n_cur_s] = C;
            n_cur_s += 1;
            clip_ctx->gpoints_bucket_index += 1;
            C += clip_ctx->bump_pointer;
          }
          break;
        case 3:		/* Q and R outside */
        default:
          break;
      }

/*   
 * Process each subsequent point of the triangle strip.
 * P, Q, R form the (n-2)ith triangle of the srtip. 
 */ 
      for (n = 2; n < n_pre_s; n++) {

        clip_code >>= 1;
        P = Q;
        Q = R;
        P_plan = Q_plan;
        Q_plan = R_plan;
        R = pre_stage[n];

        XGLI_GET_XYZ(x, y, z, w, R)
        R_plan = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        R_plan -= (plane->p_dot_n * w);
        clip_code |= (((int)(R_plan < 0.)) << 2);
/*
 * We need to ensure that enough memory is available.
 */
        if (n_cur_max < n_cur_s + 3) {
          tmp_stage = (void **)XGLI_REALLOC(cur_stage, (u_int)(n_cur_max + 64) * sizeof (void *));
          if (tmp_stage) {
            if (cur_stage == clip_ctx->pointers_bucket_0) {
              clip_ctx->pointers_bucket_0_max += 64;
            } else {
              clip_ctx->pointers_bucket_1_max += 64;
            }
          } else {
	    // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            out->num_pts = 0;
            return;
          }
          cur_stage = tmp_stage;
          n_cur_max += 64;
        }
/*
 * clip_code has now 3 bits that represent the "position" of the triangle in
 * respect to the clip boundary. 8 different cases can occur.
 */
        switch (clip_code) {
          case 0:	/* all inside */
            if (in_f)
              facet2[n_cur_s] = facet1[n];
            XGLI_POINT_COPY_3D(R)
            break;
          case 1:	/* P outside, Q and R inside */
            if (in_f) {
              facet2[n_cur_s] = facet1[n];
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              facet2[n_cur_s] = facet1[n];
              XGLI_POINT_COPY_FLAG_3D(Q, 0);
              facet2[n_cur_s] = facet1[n];
              XGLI_POINT_COPY_3D(R)
            } else {
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              XGLI_POINT_COPY_FLAG_3D(Q, 0);
              XGLI_POINT_COPY_3D(R)
            }
            break;
          case 2:	/* P inside, Q outside and R inside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE))
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE))
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R, 0)
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(R, 0)
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE))
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(R,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE))
              } else {
                XGLI_POINT_COPY_FLAG_3D(R, 0)
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(R, 0)
              }
            }
            break;
          case 3:	/* P and Q outside, R inside */
            if (in_f) {
              facet2[n_cur_s] = facet1[n];
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              if (n_cur_s > 1) {
                facet2[n_cur_s] = facet1[n];
                cur_stage[n_cur_s] = cur_stage[n_cur_s - 1];
                n_cur_s += 1;
              }
              facet2[n_cur_s] = facet1[n];
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              facet2[n_cur_s] = facet1[n];
              XGLI_POINT_COPY_3D(R)
            } else {
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              if (n_cur_s > 1) {
                cur_stage[n_cur_s] = cur_stage[n_cur_s - 1];
                n_cur_s += 1;
              }
              XGLI_ENSURE_BUCKET_ARRAY
              xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
              cur_stage[n_cur_s] = C;
              n_cur_s += 1;
              clip_ctx->gpoints_bucket_index += 1;
              C += clip_ctx->bump_pointer;
              XGLI_POINT_COPY_3D(R)
            }
            break;
          case 4:	/* P and Q inside, R outside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan,
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D(Q, 0)
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            }
            break;
          case 5:	/* P outside, Q inside, R outside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              } else {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, Q, Q_plan, R, R_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
              }
            }
            break;
          case 6:	/* P inside, Q and R outside */
            if (in_f) {
              if (clip_ctx->fg_offset) {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_FLAG_3D((C-clip_ctx->bump_pointer), 0)
              } else {
                facet2[n_cur_s] = facet1[n];
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                facet2[n_cur_s] = facet1[n];
                XGLI_POINT_COPY_3D(C)
                C += clip_ctx->bump_pointer;
              }
            } else {
              if (clip_ctx->fg_offset) {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 
                (*(Xgl_usgn32 *)((char *)R + clip_ctx->fg_offset) & XGLI_DRAW_PREV_PREV_EDGE));
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                C += clip_ctx->bump_pointer;
                XGLI_POINT_COPY_FLAG_3D((C-clip_ctx->bump_pointer), 0)
              } else {
                XGLI_ENSURE_BUCKET_ARRAY
                xgli_point_inter_3d(clip_ctx, pt_type, C, R, R_plan, P, P_plan, 0);
                cur_stage[n_cur_s] = C;
                n_cur_s += 1;
                clip_ctx->gpoints_bucket_index += 1;
                XGLI_POINT_COPY_3D(C)
                C += clip_ctx->bump_pointer;
              }
            }
            break;
          case 7:	/* P, Q and R outside */
          default:
            break;
        }
      }
    }
  }
/*
 * The triangle strip has been clipped against all (enabled) clipping planes.
 * "Copy" the result to the output.
 */
  if (n_cur_s > 2) {
    n = clip_ctx->bump_pointer;
    if (!(out->pts.f3d = (Xgl_pt_f3d*) malloc((u_int)(n * n_cur_s)))) {
      out->num_pts = 0;
      // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
      return;
    }   
    Q = (void *)(out->pts.f3d);
    for (i = 0; i < n_cur_s; i++, XGLI_INCR(Q, void*, n)) {
      memcpy((char *)Q, cur_stage[i], (u_int)n);
    }
    if (in_f) {
      switch(in_f->facet_type) {
        case XGL_FACET_COLOR:
          if (!(out_f->facets.color_facets =
                (Xgl_color_facet *)(malloc((u_int)(n_cur_s - 2) *
                                    sizeof(Xgl_color_facet))))) {
            out->num_pts = 0;
	    // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            return;
          }
          for (i = 2; i < n_cur_s; i++) {
            out_f->facets.color_facets[i - 2] =
              in_f->facets.color_facets[facet2[i]]; 
          }
          break;
        case XGL_FACET_NORMAL:
          if (!(out_f->facets.normal_facets =
                (Xgl_normal_facet *)(malloc((u_int)(n_cur_s - 2) *
                                    sizeof(Xgl_normal_facet))))) {
            out->num_pts = 0;
	    // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            return;
          }
          for (i = 2; i < n_cur_s; i++) {
            out_f->facets.normal_facets[i - 2] =
              in_f->facets.normal_facets[facet2[i]]; 
          }
          out_f->num_facets = n_cur_s - 2;
          break;
        case XGL_FACET_COLOR_NORMAL:
          if (!(out_f->facets.color_normal_facets =
                (Xgl_color_normal_facet *)(malloc((u_int)(n_cur_s - 2) *
                                    sizeof(Xgl_color_normal_facet))))) {
            out->num_pts = 0;
	    // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
            return;
          }
          for (i = 2; i < n_cur_s; i++) {
            out_f->facets.color_normal_facets[i - 2] =
              in_f->facets.color_normal_facets[facet2[i]]; 
          }
          out_f->num_facets = n_cur_s - 2;
          break;
        case XGL_FACET_NONE:
        default:
          out_f->num_facets = 0;
          break;
      }
    }
    out->num_pts  = n_cur_s;
  } else {
    out->num_pts = 0;
  }
  if (facet1)
    XGLI_FREE(facet1);
  if (facet2)
    XGLI_FREE(facet2);
  return;
}

/*
 *      xgli_mcl_tri_strip:
 *
 *      Xgl 3D triangle strip model clipping.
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
 */

Xgl_sgn32 XgliUtModelClipTstrip(
    XglContext3d*	ctx,
    XglViewGrp3dItf*    view_grp,
    Xgli_api_data*	data_in,
    Xgli_api_data*	data_out)
{
    register Xgl_pt_list*	in_pl = data_in->point_data.pt_lists;
    register Xgl_facet_list*	in_ft = data_in->facet_data.facet_list;
    register Xgl_pt_list**	out_pl = &data_out->point_data.pt_lists;
    register Xgl_facet_list**	out_ft = &data_out->facet_data.facet_list;
    register Xgl_pt_type	pt_type;
    register Xgl_pt_list	*pl_cl;
    register Xgl_facet_list	*ft_cl;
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
    pl_cl = (Xgl_pt_list *)(malloc(2 * sizeof(Xgl_pt_list)));
  } else {
    pl_cl = (Xgl_pt_list *)(malloc(sizeof(Xgl_pt_list)));
  }
  if (!(pl_cl)) {
    // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
    return(0);
  }
  *out_pl = pl_cl;
/*
 * If facets are provided, ensure memory for the new facets list(s).
 */
  if (in_ft) {
    if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
      ft_cl = (Xgl_facet_list *)(malloc(2 * sizeof(Xgl_facet_list)));
    } else {
      ft_cl = (Xgl_facet_list *)(malloc(sizeof(Xgl_facet_list)));
    }
    if (!(ft_cl)) {
      // TODO: error here: xgli_sys_error_report (XGL_ERR_NUM(-32), 0);
      return(0);
    }
  } else {
    ft_cl = (Xgl_facet_list *)0;
  }
  *out_ft = ft_cl;
/*
 * Perform clipping.
 */
  clip_ctx->clip_w_flag = XGLI_W_POSITIVE;
  xgli_mcl_strip(clip_ctx, pt_type, in_pl, in_ft, pl_cl, ft_cl);
  if (pl_cl->num_pts) {
    pl_cl->pt_type = pt_type;
    pl_cl->bbox = (Xgl_bbox *)0;
    pl_cl += 1;
    if (ft_cl) {
      ft_cl->facet_type = in_ft->facet_type;
      ft_cl += 1;
    }
  }
  if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
    clip_ctx->clip_w_flag = XGLI_W_NEGATIVE;
    xgli_mcl_strip(clip_ctx, pt_type, in_pl, in_ft, pl_cl, ft_cl);
    if (pl_cl->num_pts) {
      pl_cl->pt_type = pt_type;
      pl_cl->bbox = (Xgl_bbox *)0;
      pl_cl += 1;
      if (ft_cl) {
        ft_cl->facet_type = in_ft->facet_type;
        ft_cl += 1;
      }
    }
  }
  data_out->point_data.num_pt_lists = (Xgl_sgn32)(pl_cl - *out_pl);
  return (Xgl_sgn32)((pl_cl - *out_pl));
}
