/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ModelClipMpl.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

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
#define XGLI_REALLOC(p, s)     realloc((malloc_t)(p), (unsigned int)(s))
#define XGLI_FREE(p)           free((char*) (p))
#else
#define XGLI_REALLOC(p, s)     realloc((void*)(p), (unsigned int)(s))
#define XGLI_FREE(p)           free((void*) (p))
#endif


/*
 * Model clipping in XGL.
 *
 * Model clipping is based on the most restrictive intersection of a line and
 * a set of planes.
 * Each plane is defined as a point and a normal vector to the plane.
 * The line is defined by two points, in 3D homogeneous coordinates.
 *
 * The equation for the intersection is:
 *
 *  r = lq + (1-l)p; l in [0..1], p, q the line segment, r a point of the
 *                                line also on the plane.
 * The equation of the plane is:
 * 
 *  s . N = k; s a point of the plane, N the unit vector normal to the plane,
 *				  k is a constant.
 *
 *
 * We can compute l (called lambda in this program) with the following:
 *
 *  l = P.N / (P.N - Q.N); P is the vector s->p, and Q is the vector s->q.
 *
 *  l is of interest only when one point is on one side of a half plane and
 *  the other point is on the other side.
 */

void  XgliUtSetClipCtx(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_3d_mclip_ctx*,
    Xgli_api_point_data*
);

/*
 *	xgli_mcl_pline
 *
 *	Xgl polyline model_clipping. 
 *
 *
 */


static Xgl_sgn32 xgliMclPline(
    register Xgli_3d_mclip_ctx*	 clip_ctx,
    register Xgl_pt_list*	 pl,
    register Xgl_pt_type	 pt_type,
    register Xgl_pt_list**	 pl_x)
{
    register Xgl_pt_list  *pl_out, *pl_out_save;
    register char	*pts_out;
    register void	*P, *Q;
    const    register Xgli_plane	*plane;
    register float	x, y, z, w, dt;
    register Xgl_sgn32	i, j, num_points;
    Xgl_sgn32		num_pline;
    Xgl_sgn32		num_planes;

    pl_out = (Xgl_pt_list *)(malloc(sizeof(Xgl_pt_list)));
    if (!(pl_out)) {
        return(0);
    }
  
    if (pl->num_pts <= 0) {
      pl_out->num_pts = 0;
      pl_out->pts.f3d = (Xgl_pt_f3d *)NULL;
      pl_out->pt_type = pt_type;
      pl_out->bbox    = NULL;
      *pl_x = pl_out;
      return(1);
    }
  
  num_points = pl->num_pts;
  pts_out = (char *)(malloc(
			(unsigned int) (clip_ctx->bump_pointer * num_points)));
  if (!(pts_out)) {
    return(0);
  }
  num_pline = 1;
  pl_out->pts.f3d = (Xgl_pt_f3d *)pts_out;
  pl_out->pt_type = pt_type;
  pl_out->bbox    = pl->bbox;
  pl_out->num_pts = 0;
  pl_out_save     = pl_out;
/*
 * Model_clip the polyline, on all model clipping planes.
 */
  P = (void *)(pl->pts.f3d);
  XGLI_GET_XYZ(x, y, z, w, P);
  plane = clip_ctx->Mclip_planes;
  num_planes = clip_ctx->num_planes;
  clip_ctx->dt_P = infinity();
  clip_ctx->P_outside = FALSE;
  if (clip_ctx->clip_w_flag & XGLI_W_NEGATIVE & 0) {
    for (i = 0; i < num_planes; i++, plane++) {
      dt = (plane->p_dot_n * w);
      dt -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      if (dt < clip_ctx->dt_P) clip_ctx->dt_P = dt;
      clip_ctx->P_outside |= (clip_ctx->dt_P < 0.0);
    }
    if (!(clip_ctx->P_outside)) {
      XGLI_STORE_POINT(P);
    }
    Q = (char *)P + clip_ctx->bump_pointer;
    for (j = num_points - 1; j > 0; j--,
			XGLI_INCR(Q, void*, clip_ctx->bump_pointer)) {
      XGLI_GET_XYZ(x, y, z, w, Q);
      plane = clip_ctx->Mclip_planes;
      clip_ctx->dt_Q = infinity();
      clip_ctx->Q_outside = FALSE;;
      for (i = 0; i < num_planes; i++, plane++) {
        dt = (plane->p_dot_n * w);
        dt -= x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        if (dt < clip_ctx->dt_Q) 
	  clip_ctx->dt_Q = dt;
        clip_ctx->Q_outside |= (clip_ctx->dt_Q < 0.0);
      }
      if (clip_ctx->P_outside ^ clip_ctx->Q_outside) {
        double	lambda;
  
        lambda = clip_ctx->dt_P / (clip_ctx->dt_P - clip_ctx->dt_Q);
        XGLI_COMPUTE_INTERSECTION(pts_out, clip_ctx->Q_outside);
        pts_out += clip_ctx->bump_pointer;
        pl_out->num_pts += 1;
      }
      if (clip_ctx->Q_outside) {
        if (pl_out->num_pts) {
  /* 
   * Create a new polyline! The last one has been clipped
   */
          num_pline += 1;
          pl_out = (Xgl_pt_list *)(XGLI_REALLOC(pl_out_save,
					 num_pline * sizeof(Xgl_pt_list)));
          if (!(pl_out)) {
            XGLI_FREE(pts_out);
            return(0);
          }
          pts_out = (char*) malloc((unsigned int) (j * clip_ctx->bump_pointer));
          if (!(pts_out)) {
            XGLI_FREE(pl_out);
            return (0);
          }
          pl_out_save = pl_out;
          pl_out = &(pl_out_save[num_pline - 1]);
          pl_out->pts.f3d = (Xgl_pt_f3d *)pts_out;
          pl_out->bbox    = pl->bbox;
          pl_out->pt_type = pt_type;
          pl_out->num_pts = 0;
        }
      } else {
        XGLI_STORE_POINT(Q);
      }
      P = Q;
      clip_ctx->P_outside = clip_ctx->Q_outside;
      clip_ctx->dt_P = clip_ctx->dt_Q;
    }
  } else {
    for (i = 0; i < num_planes; i++, plane++) {
      dt = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
      dt -= (plane->p_dot_n * w);
      if (dt < clip_ctx->dt_P) clip_ctx->dt_P = dt;
      clip_ctx->P_outside |= (clip_ctx->dt_P < 0.0);
    }
    if (!(clip_ctx->P_outside)) {
      XGLI_STORE_POINT(P);
    }
    Q = (char *)P + clip_ctx->bump_pointer;
    for (j = num_points - 1; j > 0; j--,
			XGLI_INCR(Q, void*, clip_ctx->bump_pointer)) {
      XGLI_GET_XYZ(x, y, z, w, Q);
      plane = clip_ctx->Mclip_planes;
      clip_ctx->dt_Q = infinity();
      clip_ctx->Q_outside = FALSE;;
      for (i = 0; i < num_planes; i++, plane++) {
        dt = x * plane->normal.x + y * plane->normal.y + z * plane->normal.z;
        dt -= (plane->p_dot_n * w);
        if (dt < clip_ctx->dt_Q) clip_ctx->dt_Q = dt;
        clip_ctx->Q_outside |= (clip_ctx->dt_Q < 0.0);
      }
      if (clip_ctx->P_outside ^ clip_ctx->Q_outside) {
        double	lambda;
  
        lambda = clip_ctx->dt_P / (clip_ctx->dt_P - clip_ctx->dt_Q);
        XGLI_COMPUTE_INTERSECTION(pts_out, clip_ctx->Q_outside);
        pts_out += clip_ctx->bump_pointer;
        pl_out->num_pts += 1;
      }
      if (clip_ctx->Q_outside) {
        if (pl_out->num_pts) {
  /* 
   * Create a new polyline! The last one has been clipped
   */
          num_pline += 1;
  	pl_out = (Xgl_pt_list *)(XGLI_REALLOC(pl_out_save,
			 		num_pline * sizeof(Xgl_pt_list)));
          if (!(pl_out)) {
            XGLI_FREE(pts_out);
            return(0);
          }
          pts_out = (char*) malloc((unsigned int) (j * clip_ctx->bump_pointer));
          if (!(pts_out)) {
            XGLI_FREE(pl_out);
            return (0);
          }
          pl_out_save = pl_out;
          pl_out = &(pl_out_save[num_pline - 1]);
          pl_out->pts.f3d = (Xgl_pt_f3d *)pts_out;
          pl_out->bbox    = pl->bbox;
          pl_out->num_pts = 0;
          pl_out->pt_type = pt_type;
        }
      } else {
        XGLI_STORE_POINT(Q);
      }
      P = Q;
      clip_ctx->P_outside = clip_ctx->Q_outside;
      clip_ctx->dt_P = clip_ctx->dt_Q;
    }
  }
/*
 * The polyline has completely be clipped;
 * give it pback to the caller.
 */
  *pl_x = pl_out_save;
  return(num_pline);
}


/*
 * Multi_polyline clipping.
 *
 * Each polyline is clipped, one at a time.
 */
Xgl_sgn32 XgliUtModelClipMpline(
    XglContext3d*               ctx,
    XglViewGrp3dItf*		view_itf,
    Xgli_api_data*              data_in,
    Xgli_api_data*              data_out)
{
    register Xgl_pt_list*       pl_in = data_in->point_data.pt_lists;
    register Xgl_usgn32         num_plines = data_in->point_data.num_pt_lists;
    register Xgl_pt_list*	pl_inc;
    register Xgli_3d_mclip_ctx*	clip_ctx;
    register Xgl_pt_list*	pl;
    register Xgl_sgn32		i, j, k;
    register Xgl_pt_type	pt_type;
    Xgl_sgn32			max_pl, npl_out;

/*
 * Set internal info in the model clipping cache.
 */
  clip_ctx = new Xgli_3d_mclip_ctx;
  pt_type = pl_in->pt_type;
  XgliUtSetClipCtx(ctx, view_itf, clip_ctx, &data_in->point_data);

/*
 * Allocate memory for the clipped data. Arbitrary assume twice the size.
 */

  //
  //  All the data in the new api-data is the same as the old one, except
  //  for the num-pt-lists, and point-lists themselves.  Facet info and
  //  the offsets should all be the same.
  //
  *data_out = *data_in;

  max_pl = num_plines * 2;
  pl = (Xgl_pt_list *)(malloc((unsigned int) max_pl * sizeof(Xgl_pt_list)));
  if (!(pl)) {
    return(0);
  }

/*
 * Start model-clip the multi_polyline. One polyline at a time.
 */
  npl_out = 0;
  pl_inc = pl_in;
  clip_ctx->clip_w_flag = XGLI_W_POSITIVE;
  for (i = 0; i < num_plines; i++, pl_inc++) {
    Xgl_pt_list		*pl_clip;

    if (k = xgliMclPline(clip_ctx, pl_inc, pt_type, &pl_clip)) {
      if (npl_out + k > max_pl) {
/*
 * Need to reallocate memory for the clipped data;
 */
        max_pl = max_pl + k + 2 * (num_plines - i);
        pl = (Xgl_pt_list *)(XGLI_REALLOC(pl, max_pl * sizeof(Xgl_pt_list)));
        if (!(pl)) {
          return (0);
        }
      }
      for (j = 0; j < k; j++) {
        pl[npl_out] = pl_clip[j];
        npl_out++;
      }
      XGLI_FREE(pl_clip);
    } else {
      return (0);
    }
  }
/* 
 * Need to clip on negative W's?
 */
  if (clip_ctx->w_flag & XGLI_W_NEGATIVE & 0) {
    clip_ctx->clip_w_flag = XGLI_W_NEGATIVE;
    pl_inc = pl_in;
    for (i = 0; i < num_plines; i++, pl_inc++) {
      Xgl_pt_list		*pl_clip;
  
      if (k = xgliMclPline(clip_ctx, pl_inc, pt_type, &pl_clip)) {
        if (npl_out + k > max_pl) {
  /*
   * Need to reallocate memory for the clipped data;
   */
          max_pl = max_pl + k + 2 * (num_plines - i);
          pl = (Xgl_pt_list *)(XGLI_REALLOC(pl, max_pl * sizeof(Xgl_pt_list)));
          if (!(pl)) {
            return (0);
          }
        }
        for (j = 0; j < k; j++) {
          pl[npl_out] = pl_clip[j];
          npl_out++;
        }
        XGLI_FREE(pl_clip);
      } else {
        return (0);
      }
    }
  }
  data_out->point_data.pt_lists = pl;
  data_out->point_data.num_pt_lists = npl_out;

  return (npl_out);
}


void  XgliUtSetClipCtx(
    XglContext3d*         ctx,
    XglViewGrp3dItf*      view_itf,
    Xgli_3d_mclip_ctx*    clip_ctx,
    Xgli_api_point_data*  pd)
{
    clip_ctx->bump_pointer = pd->pt_size;

    if (pd->pt_type & XGL__CLR) {
	if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB) {
	    clip_ctx->tc_offset = pd->color_offset;
	    clip_ctx->ic_offset = 0;
	} else {
	    clip_ctx->tc_offset = 0;
	    clip_ctx->ic_offset = pd->color_offset;
	}
    } else
	clip_ctx->ic_offset = clip_ctx->tc_offset = 0;

    if (pd->pt_type & XGL__NOR)
	clip_ctx->nm_offset = pd->normal_offset;
    else
	clip_ctx->nm_offset = 0;

    if (pd->pt_type & XGL__FLG)
	clip_ctx->fg_offset = pd->flag_offset;
    else
	clip_ctx->fg_offset = 0;

    clip_ctx->clip_w_flag = ctx->getViewClipPlusWOnly();

    clip_ctx->num_planes = ctx->getModelClipPlaneNum();
    clip_ctx->Mclip_planes = view_itf->getMclipPlanesMc();
}
