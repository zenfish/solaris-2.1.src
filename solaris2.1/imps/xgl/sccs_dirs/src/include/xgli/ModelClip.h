/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_MODELCLIP_H
#define _XGLI_MODELCLIP_H

#pragma ident	"@(#)ModelClip.h	1.8	92/10/23 SMI"	/* SOURCE	*/

#include <string.h>

//
//  Define model clip structures and macros as closely as possible
//  to 2.0
//

#define XGLI_W_POSITIVE			0x01
#define XGLI_W_NEGATIVE			0x02
#define XGLI_DRAW_PREV_EDGE		0x01
#define XGLI_DRAW_PREV_PREV_EDGE	0x02

#define XGLI_GET_XYZ(x, y, z, w, Q) \
  if (pt_type & XGL_FLT) { \
    x = *((float *)(Q)); \
    y = *((float *)((char *)Q + sizeof(float))); \
    z = *((float *)((char *)Q + 2 * sizeof(float))); \
    if (pt_type & XGL__HOM) \
      w = *((float *)((char *)Q + 3 * sizeof(float))); \
    else \
      w = 1.0; \
  } else { \
    x = (float)(*((Xgl_sgn32 *)(Q))); \
    y = (float)(*((Xgl_sgn32 *)((char *)Q + sizeof(Xgl_sgn32)))); \
    z = (float)(*((Xgl_sgn32 *)((char *)Q + 2 * sizeof(Xgl_sgn32)))); \
    if (pt_type & XGL__HOM) \
      w = (float)(*((Xgl_sgn32 *)((char *)Q + 3 * sizeof(float)))); \
    else \
      w = 1.0; \
  }


#define XGLI_STORE_POINT(R) \
  memcpy(pts_out, (R), (unsigned int) clip_ctx->bump_pointer); \
  pts_out += clip_ctx->bump_pointer; \
  pl_out->num_pts += 1;

/*
 * The following one is a nice one. It computes the intersection point from
 * two pointers and a value "lamdba". As we need to support ALL the point
 * types at the API level for 3D data, the pointers are voids. Fun stuff.
 * I hate this macro, but I just don't know how else to do.
 */

#define XGLI_COMPUTE_INTERSECTION(pts_out, Q_OUT_P_IN) \
  if (pt_type & XGL_FLT) { \
    *(float *)(pts_out) = lambda * (*(float *)(Q) - *(float *)(P)) + *(float *)(P); \
    *(float *)(pts_out + sizeof(float)) = lambda * (*(float *)((char *)Q + sizeof(float)) - *(float *)((char *)P + sizeof(float))) + *(float *)((char *)P + sizeof(float)); \
    *(float *)(pts_out + 2 * sizeof(float)) = lambda * (*(float *)((char *)Q + 2 * sizeof(float)) - *(float *)((char *)P + 2 * sizeof(float))) + *(float *)((char *)P + 2 * sizeof(float)); \
    if (pt_type & XGL__HOM) { \
      *(float *)(pts_out + 3 * sizeof(float)) = lambda * (*(float *)((char *)Q + 3 * sizeof(float)) - *(float *)((char *)P + 3 * sizeof(float))) + *(float *)((char *)P + 3 * sizeof(float)); \
    } \
  } else { \
    *(Xgl_sgn32 *)(pts_out) = (Xgl_sgn32)(lambda * (*(Xgl_sgn32 *)(Q) - *(Xgl_sgn32 *)(P)) + *(Xgl_sgn32 *)(P)); \
    *(Xgl_sgn32 *)(pts_out + sizeof(Xgl_sgn32)) = (Xgl_sgn32)(lambda * (*(Xgl_sgn32 *)((char *)Q + sizeof(Xgl_sgn32)) - *(Xgl_sgn32 *)((char *)P + sizeof(Xgl_sgn32))) + *(Xgl_sgn32 *)((char *)P + sizeof(Xgl_sgn32))); \
    *(Xgl_sgn32 *)(pts_out + 2 * sizeof(Xgl_sgn32)) = (Xgl_sgn32)(lambda * (*(Xgl_sgn32 *)((char *)Q + 2 * sizeof(Xgl_sgn32)) - *(Xgl_sgn32 *)((char *)P + 2 * sizeof(Xgl_sgn32))) + *(Xgl_sgn32 *)((char *)P + 2 * sizeof(Xgl_sgn32))); \
    if (pt_type & XGL__HOM) { \
      *(Xgl_sgn32 *)(pts_out + 3 * sizeof(Xgl_sgn32)) = (Xgl_sgn32)(lambda * (*(Xgl_sgn32 *)((char *)Q + 3 * sizeof(Xgl_sgn32)) - *(Xgl_sgn32 *)((char *)P + 3 * sizeof(Xgl_sgn32))) + *(Xgl_sgn32 *)((char *)P + 3 * sizeof(Xgl_sgn32))); \
    } \
  } \
  if (clip_ctx->ic_offset) { \
    *(Xgl_sgn32 *)(pts_out + clip_ctx->ic_offset) = lambda * (*(Xgl_sgn32 *)((char *)Q + clip_ctx->ic_offset) - *(Xgl_sgn32 *)((char *)P + clip_ctx->ic_offset)) + *(Xgl_sgn32 *)((char *)P + clip_ctx->ic_offset); \
  } \
  if (clip_ctx->tc_offset) { \
    *(float *)(pts_out + clip_ctx->tc_offset) = lambda * (*(float *)((char *)Q + clip_ctx->tc_offset) - *(float *)((char *)P + clip_ctx->tc_offset)) + *(float *)((char *)P + clip_ctx->tc_offset); \
    *(float *)(pts_out + clip_ctx->tc_offset + sizeof(float)) = lambda * (*(float *)((char *)Q + clip_ctx->tc_offset + sizeof(float)) - *(float *)((char *)P + clip_ctx->tc_offset + sizeof(float))) + *(float *)((char *)P + clip_ctx->tc_offset + sizeof(float)); \
    *(float *)(pts_out + clip_ctx->tc_offset + 2 * sizeof(float)) = lambda * (*(float *)((char *)Q + clip_ctx->tc_offset + 2 * sizeof(float)) - *(float *)((char *)P + clip_ctx->tc_offset + 2 * sizeof(float))) + *(float *)((char *)P + clip_ctx->tc_offset + 2 * sizeof(float)); \
  } \
  if (clip_ctx->nm_offset) { \
    *(float *)(pts_out + clip_ctx->nm_offset) = lambda * (*(float *)((char *)Q + clip_ctx->nm_offset) - *(float *)((char *)P + clip_ctx->nm_offset)) + *(float *)((char *)P + clip_ctx->nm_offset); \
    *(float *)(pts_out + clip_ctx->nm_offset + sizeof(float)) = lambda * (*(float *)((char *)Q + clip_ctx->nm_offset + sizeof(float)) - *(float *)((char *)P + clip_ctx->nm_offset + sizeof(float))) + *(float *)((char *)P + clip_ctx->nm_offset + sizeof(float)); \
    *(float *)(pts_out + clip_ctx->nm_offset + 2 * sizeof(float)) = lambda * (*(float *)((char *)Q + clip_ctx->nm_offset + 2 * sizeof(float)) - *(float *)((char *)P + clip_ctx->nm_offset + 2 * sizeof(float))) + *(float *)((char *)P + clip_ctx->nm_offset + 2 * sizeof(float)); \
  } \
  if (clip_ctx->fg_offset) { \
    if ((Q_OUT_P_IN)) { \
      *(Xgl_sgn32 *)(pts_out + clip_ctx->fg_offset) = *(Xgl_sgn32 *)((char *)Q + clip_ctx->fg_offset); \
    } else { \
      *(Xgl_sgn32 *)(pts_out + clip_ctx->fg_offset) = 0; \
    } \
  }

// Internal model clip plane structure.
//
struct Xgli_plane {
  Xgl_pt_d3d	pt;
  Xgl_pt_d3d	normal;
  double	p_dot_n;
};


struct Xgli_3d_mclip_ctx {
    Xgl_sgn32     bump_pointer;
    Xgl_sgn32     ic_offset;
    Xgl_sgn32     tc_offset;
    Xgl_sgn32     nm_offset;
    Xgl_sgn32     fg_offset;
    Xgl_boolean   P_outside;
    Xgl_boolean   Q_outside;
    Xgl_usgn8     w_flag;
    Xgl_usgn8     clip_w_flag;
    Xgl_sgn32     num_planes;
    const         Xgli_plane    *Mclip_planes;
    float         dt_P, dt_Q;
    void          **pointers_bucket_0;    // Used in the 3D model
    Xgl_sgn32     pointers_bucket_0_max;  // clipper. These arrays
    void          **pointers_bucket_1;    // and max values are used
    Xgl_sgn32     pointers_bucket_1_max;  // to store intermediate
    char          *gpoints_bucket;        // points computed by the
    Xgl_sgn32     gpoints_bucket_max;     // clipper. the first 2
    Xgl_sgn32     gpoints_bucket_index;   // are used in flip-flop.
};

#endif  /* _XGLI_MODELCLIP_H */
