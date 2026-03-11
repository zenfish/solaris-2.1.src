/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ModelClipMmk.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

//
//  Polyline model clipping utilities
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
#  define XGLI_FREE(p)		free((char*)(p))
#else
#  define XGLI_FREE(p)		free((void*)(p))
#endif

extern void XgliUtSetClipCtx(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_3d_mclip_ctx*,
    Xgli_api_point_data*
);

static Xgli_3d_mclip_ctx  mclip_ctx;


Xgl_sgn32 XgliUtModelClipMarker(
    XglContext3d*	ctx,
    XglViewGrp3dItf*    view_grp,
    Xgli_api_data*	data_in,
    Xgli_api_data*	data_out)
{
    register Xgl_pt_list*       pl_in = data_in->point_data.pt_lists;
    register Xgli_3d_mclip_ctx	*clip_ctx;
    register Xgl_pt_type	pt_type;
    register Xgl_pt_list	*pl_out, *pl_out_save;
    register char		*pts_out;
    register void		*Q;
    register const Xgli_plane	*plane;
    register float		x, y, z, w, dt;
    register Xgl_sgn32		i, j, num_points;
    Xgl_sgn32			num_planes;

/*
 * Set internal info in the model clipping cache.
 */
  clip_ctx = &mclip_ctx;
  pt_type = pl_in->pt_type;
  XgliUtSetClipCtx(ctx, view_grp, clip_ctx, &data_in->point_data);

  num_points = pl_in->num_pts;
  pts_out = (char *)(malloc(
		(unsigned int) (clip_ctx->bump_pointer * num_points)));
  if (!(pts_out)) {
    return(0);
  }
  pl_out = (Xgl_pt_list *)(malloc(sizeof(Xgl_pt_list)));
  if (!(pl_out)) {
    free(pts_out);
    return(0);
  }

  *data_out = *data_in;

  pl_out->pts.f3d = (Xgl_pt_f3d *)pts_out;
  pl_out->pt_type = pl_in->pt_type;
  pl_out->bbox    = pl_in->bbox;
  pl_out->num_pts = 0;
  pl_out_save     = pl_out;
/*
 * Model_clip the polymarker, on all model clipping planes.
 */
  Q = (void *)(pl_in->pts.f3d);
  num_planes = clip_ctx->num_planes;
  for (j = 0; j < num_points; j++,
			XGLI_INCR(Q, void*, clip_ctx->bump_pointer)) {
    XGLI_GET_XYZ(x, y, z, w, Q)
    plane = clip_ctx->Mclip_planes;
    clip_ctx->dt_Q = infinity();
    clip_ctx->Q_outside = FALSE;
    for (i = 0; i < num_planes; i++, plane++) {
      dt = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      clip_ctx->Q_outside |= (dt < (plane->p_dot_n * w));
    }
    if (!(clip_ctx->Q_outside)) {
      XGLI_STORE_POINT(Q);
    }
  }
  if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
    Q = (void *)(pl_in->pts.f3d);
    for (j = 0; j < num_points; j++,
			XGLI_INCR(Q, void*, clip_ctx->bump_pointer)) {
      XGLI_GET_XYZ(x, y, z, w, Q)
      plane = clip_ctx->Mclip_planes;
      clip_ctx->dt_Q = infinity();
      clip_ctx->Q_outside = FALSE;
      for (i = 0; i < num_planes; i++, plane++) {
        dt = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        clip_ctx->Q_outside |= (dt > (plane->p_dot_n * w));
      }
      if (!(clip_ctx->Q_outside)) {
        XGLI_STORE_POINT(Q);
      }
    }
  }
/*
 * The polymarker has completely be clipped;
 * give it back to the caller.
 */
  data_out->point_data.pt_lists = pl_out_save;
  return(1);
}



Xgl_boolean XgliUtModelClipPoint(
    XglContext3d*	ctx,
    XglViewGrp3dItf*    view_grp,
    Xgl_pt_f3d*		pt)
{
    register Xgli_3d_mclip_ctx	*clip_ctx;
    register void		*Q;
    register const Xgli_plane	*plane;
    register float		x, y, z, w, dt;
    register Xgl_sgn32		i;
    Xgl_sgn32			num_planes;
    Xgl_pt_type			pt_type;
    Xgl_boolean			rval = FALSE;

/*
 * Set internal info in the model clipping cache.
 */
  clip_ctx = &mclip_ctx;

  clip_ctx->clip_w_flag = ctx->getViewClipPlusWOnly();
  clip_ctx->num_planes = ctx->getModelClipPlaneNum();
  clip_ctx->Mclip_planes = view_grp->getMclipPlanesMc();
  pt_type = XGL_PT_F3D;

/*
 * Model_clip the point, on all model clipping planes.
 */
  Q = (void *) pt;
  num_planes = clip_ctx->num_planes;
  XGLI_GET_XYZ(x, y, z, w, Q)
  plane = clip_ctx->Mclip_planes;
  clip_ctx->dt_Q = infinity();
  clip_ctx->Q_outside = FALSE;
  for (i = 0; i < num_planes; i++, plane++) {
    dt = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
    clip_ctx->Q_outside |= (dt < (plane->p_dot_n * w));
  }
  if (!(clip_ctx->Q_outside)) {
    rval = TRUE;
  }

  if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
      Q = (void *) pt;
      XGLI_GET_XYZ(x, y, z, w, Q)
      plane = clip_ctx->Mclip_planes;
      clip_ctx->dt_Q = infinity();
      clip_ctx->Q_outside = FALSE;
      for (i = 0; i < num_planes; i++, plane++) {
        dt = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        clip_ctx->Q_outside |= (dt > (plane->p_dot_n * w));
      }
      if (!(clip_ctx->Q_outside)) {
        rval = TRUE;
      }
  }
  return(rval);
}
