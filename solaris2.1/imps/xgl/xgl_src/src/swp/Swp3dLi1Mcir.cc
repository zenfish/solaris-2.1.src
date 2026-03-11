/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Swp3dLi1Mcir.cc 1.14 92/10/23 SMI"   /* SOURCE   */

#include <math.h>
#include <malloc.h>
#include "xgli/Utils3d.h"
#include "xgli/SysState.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ConicData3d.h"
#include "xgli/Transform.h"
#include "xgli/CheckBbox.h"
#include "xgli/Device.h"
#include "SwpCtx3dDef.h"

#define EPSILON 1e-4
#define TWO_PI  2.0 * M_PI
#define iflags  orig_num_points         // unused field in prim-data.
#define COLORS_ALLOCATED 0x01

//
//  Forward declarations
//
void xgli_swp_depth_cue_ann_pgon(
    XglContext3d*,
    XglItfMgr3d*,
    XglViewGrp3dItf*,
    const Xgli_surf_attr_3d*,
    Xgl_usgn32,
    Xgli_point_list*,
    Xgli_facet_list*,
    Xgli_point_list*,
    Xgli_facet_list*);


int XglSwpCtx3dDef::li1MultiCircle(XglConicData3d* circle_data,
                                   Xgl_boolean     do_retained)
{
register Xgl_sgn32		i, j;
register XglConicList3d         *circle_list;
XglSysState                     *sysState;
Xgl_sgn32			n_steps, num_circles, msp_nsteps;
Xgl_facet_list			facet_list;
Xgl_pt_list			*circs, *circ_pline;
Xgl_normal_facet		*facets, *facet;
float				curve_approx_val, *x;

  TRACE("XglSwpCtx3dDef::li1MultiCircle");

  circle_list = circle_data->getCurrentLevelData();
  if (circle_list->getNumConics() <= 0)
      return 0;

  //
  // Check for annotation case
  //
  if (circle_list->conicDataType == XGL_MULTICIRCLE_AF3D ||
      circle_list->conicDataType == XGL_MULTICIRCLE_AD3D) {
    handleAnnotCircle(circle_data, do_retained);
    return 0;
  }

  //
  // Evaluate the number of points to compute from the context's attributes
  //
  switch (ctx->getNurbsCurveApprox()) {
    case XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS :
      n_steps = (int)(ctx->getNurbsCurveApproxValue());
      if (n_steps < ctx->getMinTessellation()) {
        n_steps = ctx->getMinTessellation();
      } else if (n_steps > ctx->getMaxTessellation()) {
        n_steps = ctx->getMaxTessellation();
      }
      break;

    case XGL_CURVE_METRIC_VDC :
    case XGL_CURVE_CHORDAL_DEVIATION_VDC :
      n_steps = XgliUtVdcCircleApprox(ctx, viewGrpItf, circle_list);
      break;

    case XGL_CURVE_METRIC_WC :
    case XGL_CURVE_CHORDAL_DEVIATION_WC :
      n_steps = XgliUtWcCircleApprox(ctx, viewGrpItf, circle_list);
      break;

    case XGL_CURVE_METRIC_DC :
    case XGL_CURVE_CHORDAL_DEVIATION_DC :
      n_steps = XgliUtDcCircleApprox(ctx, viewGrpItf, circle_list);
      break;

    case XGL_CURVE_RELATIVE_WC :
    case XGL_CURVE_RELATIVE_VDC :
    case XGL_CURVE_RELATIVE_DC :
      curve_approx_val = ctx->getNurbsCurveApproxValue();
      if (curve_approx_val > 1.0) curve_approx_val = 1.0;
      if (curve_approx_val < 0.0) curve_approx_val = 0.0;
      n_steps = ctx->getMinTessellation() +
                (int) ((ctx->getMaxTessellation() - ctx->getMinTessellation())
                       * curve_approx_val);
      break;
 
    default:
      n_steps = ctx->getMinTessellation();
      break;
  }

  sysState = ((XglObject*) ctx)->getSysState();

  num_circles = circle_list->getNumConics();
  if (circle_list->conicDataType == XGL_MULTICIRCLE_F3D) {
    register Xgl_pt_flag_f3d        *m, *mlines;

    //
    // We'll need *some* memory!
    //
    if (!(mlines = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_circles * n_steps * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return 0;   
    }
    if (!(facets = (Xgl_normal_facet *)malloc((unsigned int)(num_circles * sizeof(Xgl_normal_facet))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      return 0;   
    }
    if (!(circs = (Xgl_pt_list *)malloc((unsigned int)(num_circles * sizeof(Xgl_pt_list))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      return 0;   
    }
    if (!(x = (float *)malloc((unsigned int)(2 * n_steps * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      XGLI_FREE(circs);
      return 0;   
    }

    facet_list.facet_type = XGL_FACET_NORMAL;
    facet_list.num_facets = num_circles;
    facet_list.facets.normal_facets = facets;

    //
    // compute unit circle with the correct precision
    //
    XgliUtCalcSingleCircle(x, n_steps);

    //
    // Since we call the multi simple polygon, we don't
    // want to repeat the first point at the end
    //
    msp_nsteps = n_steps -1;

    //
    // Now, for each circle of the multicircle primitive,
    // Project the unit circle onto the plane in MC, with the correct radius.
    //
    circ_pline = circs;
    facet      = facets;
    m          = mlines;
    j          = 0;

    circle_list->radiusPtr.current_ptr = circle_list->radiusPtr.base_ptr;
    circle_list->centerPtr.current_ptr = circle_list->centerPtr.base_ptr;
    circle_list->edgeFlagPtr.current_ptr = circle_list->edgeFlagPtr.base_ptr;
    circle_list->dirVector1Ptr.current_ptr = circle_list->dirVector1Ptr.base_ptr;
    circle_list->dirVector2Ptr.current_ptr = circle_list->dirVector2Ptr.base_ptr;
    circle_list->normVectorPtr.current_ptr = circle_list->normVectorPtr.base_ptr;
    circle_list->dirFlagPtr.current_ptr = circle_list->dirFlagPtr.base_ptr;
    circle_list->normFlagPtr.current_ptr = circle_list->normFlagPtr.base_ptr;

    while (num_circles--) {
      Xgl_pt_f3d                *dir;
      Xgl_pt_flag_f3d           center;
      Xgl_usgn32		flag;
      float			ux, uy, uz, vx, vy, vz;
      float			*x_pt, *y_pt, radius;

      circ_pline->pt_type = XGL_PT_FLAG_F3D;
      circ_pline->bbox    = (Xgl_bbox *)0;
      circ_pline->num_pts = msp_nsteps;
      circ_pline->pts.flag_f3d = &m[j];

      radius = *((float *) (circle_list->radiusPtr.current_ptr));

      dir = (Xgl_pt_f3d *) (circle_list->dirVector1Ptr.current_ptr);
      ux = dir->x; uy = dir->y; uz = dir->z;

      dir = (Xgl_pt_f3d *) (circle_list->dirVector2Ptr.current_ptr);
      vx = dir->x; vy = dir->y; vz = dir->z;

      if (!*((Xgl_boolean *) (circle_list->dirFlagPtr.current_ptr))) {
        register float		norm;

        if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
        ux /= norm; uy /= norm; uz /= norm;
        if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
        vx /= norm; vy /= norm; vz /= norm;
      }
      if (!*((Xgl_boolean *) (circle_list->normFlagPtr.current_ptr))) {
        facet->normal.x = uy * vz - uz * vy;
        facet->normal.y = ux * vz - uz * vx;
        facet->normal.z = ux * vy - uy * vx;
      } else {
        dir = (Xgl_pt_f3d *) (circle_list->normVectorPtr.current_ptr);
        facet->normal.x = dir->x;
        facet->normal.y = dir->y;
        facet->normal.z = dir->z;
      }
      center = *((Xgl_pt_flag_f3d *) (circle_list->centerPtr.current_ptr));
      flag = *((Xgl_usgn32 *) (circle_list->edgeFlagPtr.current_ptr));
      x_pt = x;
      y_pt = &x[n_steps];
      for (i = 0; i < msp_nsteps; i++, j++, x_pt++, y_pt++) {
        m[j].x = center.x + radius * (ux * *x_pt + vx * *y_pt);
        m[j].y = center.y + radius * (uy * *x_pt + vy * *y_pt);
        m[j].z = center.z + radius * (uz * *x_pt + vz * *y_pt);
        m[j].flag = flag;
      }
      facet++;
      circ_pline++;
      XGLI_INCR(circle_list->radiusPtr.current_ptr, void*,
                circle_list->radiusPtr.step_size);
      XGLI_INCR(circle_list->centerPtr.current_ptr, void*,
                circle_list->centerPtr.step_size);
      XGLI_INCR(circle_list->edgeFlagPtr.current_ptr, void*,
                circle_list->edgeFlagPtr.step_size); 
      XGLI_INCR(circle_list->dirVector1Ptr.current_ptr, void*,
                circle_list->dirVector1Ptr.step_size);
      XGLI_INCR(circle_list->dirVector2Ptr.current_ptr, void*,
                circle_list->dirVector2Ptr.step_size); 
      XGLI_INCR(circle_list->normVectorPtr.current_ptr, void*,
                circle_list->normVectorPtr.step_size); 
      XGLI_INCR(circle_list->dirFlagPtr.current_ptr, void*, 
                circle_list->dirFlagPtr.step_size);  
      XGLI_INCR(circle_list->normFlagPtr.current_ptr, void*,
                circle_list->normFlagPtr.step_size);
    }

    circle_data->primData->setApiData(circle_list->getNumConics(),
      XGL_FACET_FLAG_SHAPE_CONVEX, NULL, circle_list->bbox, circs, &facet_list);
    itfMgr->li1MultiSimplePolygon(circle_data->primData, FALSE, do_retained);

    XGLI_FREE(mlines);
    XGLI_FREE(facets);
    XGLI_FREE(circs);
    XGLI_FREE(x);
  }
  else { // XGL_MULTICIRCLE_D3D
    register Xgl_pt_flag_f3d        *m, *mlines;

    //
    // We'll need *some* memory!
    //
    if (!(mlines = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_circles * n_steps * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return 0;
    }
    if (!(facets = (Xgl_normal_facet *)malloc((unsigned int)(num_circles * sizeof(Xgl_normal_facet))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      return 0;
    }
    if (!(circs = (Xgl_pt_list *)malloc((unsigned int)(num_circles * sizeof(Xgl_pt_list))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      return 0;
    }
    if (!(x = (float *)malloc((unsigned int)(2 * n_steps * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      XGLI_FREE(circs);
      return 0;
    }

    facet_list.facet_type = XGL_FACET_NORMAL;
    facet_list.num_facets = num_circles;
    facet_list.facets.normal_facets = facets;

    //
    // compute unit circle with the correct precision
    //
    XgliUtCalcSingleCircle(x, n_steps);

    //
    // Since we call the multi simple polygon, we don't
    // want to repeat the first point at the end
    //
    msp_nsteps = n_steps -1;

    //
    // Now, for each circle of the multicircle primitive,
    // Project the unit circle onto the plane in MC, with the correct radius.
    //
    circ_pline = circs;
    facet      = facets;
    m          = mlines;
    j          = 0;

    circle_list->radiusPtr.current_ptr = circle_list->radiusPtr.base_ptr;
    circle_list->centerPtr.current_ptr = circle_list->centerPtr.base_ptr;
    circle_list->edgeFlagPtr.current_ptr = circle_list->edgeFlagPtr.base_ptr;
    circle_list->dirVector1Ptr.current_ptr = circle_list->dirVector1Ptr.base_ptr;
    circle_list->dirVector2Ptr.current_ptr = circle_list->dirVector2Ptr.base_ptr;
    circle_list->normVectorPtr.current_ptr = circle_list->normVectorPtr.base_ptr;
    circle_list->dirFlagPtr.current_ptr = circle_list->dirFlagPtr.base_ptr;
    circle_list->normFlagPtr.current_ptr = circle_list->normFlagPtr.base_ptr;

    while (num_circles--) {
      Xgl_pt_d3d                *dir;
      Xgl_pt_flag_d3d           center;
      Xgl_usgn32                flag;
      float                     ux, uy, uz, vx, vy, vz;
      float                     *x_pt, *y_pt;
      double                    radius;

      circ_pline->pt_type = XGL_PT_FLAG_F3D;
      circ_pline->bbox    = (Xgl_bbox *)0;
      circ_pline->num_pts = msp_nsteps;
      circ_pline->pts.flag_f3d = &m[j];

      radius = *((double *) (circle_list->radiusPtr.current_ptr));

      dir = (Xgl_pt_d3d *) (circle_list->dirVector1Ptr.current_ptr);
      ux = dir->x; uy = dir->y; uz = dir->z;

      dir = (Xgl_pt_d3d *) (circle_list->dirVector2Ptr.current_ptr);
      vx = dir->x; vy = dir->y; vz = dir->z;

      if (!*((Xgl_boolean *) (circle_list->dirFlagPtr.current_ptr))) {
        register float          norm;

        if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
        ux /= norm; uy /= norm; uz /= norm;
        if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
        vx /= norm; vy /= norm; vz /= norm;
      }
      if (!*((Xgl_boolean *) (circle_list->normFlagPtr.current_ptr))) {
        facet->normal.x = uy * vz - uz * vy;
        facet->normal.y = ux * vz - uz * vx;
        facet->normal.z = ux * vy - uy * vx;
      } else {
        dir = (Xgl_pt_d3d *) (circle_list->normVectorPtr.current_ptr);
        facet->normal.x = dir->x;
        facet->normal.y = dir->y;
        facet->normal.z = dir->z;
      }
      center = *((Xgl_pt_flag_d3d *) (circle_list->centerPtr.current_ptr));
      flag = *((Xgl_usgn32 *) (circle_list->edgeFlagPtr.current_ptr));
      x_pt = x;
      y_pt = &x[n_steps];
      for (i = 0; i < msp_nsteps; i++, j++, x_pt++, y_pt++) {
        m[j].x = center.x + radius * (ux * *x_pt + vx * *y_pt);
        m[j].y = center.y + radius * (uy * *x_pt + vy * *y_pt);
        m[j].z = center.z + radius * (uz * *x_pt + vz * *y_pt);
        m[j].flag = flag;
      }
      facet++;
      circ_pline++;
      XGLI_INCR(circle_list->radiusPtr.current_ptr, void*,
                circle_list->radiusPtr.step_size);
      XGLI_INCR(circle_list->centerPtr.current_ptr, void*,
                circle_list->centerPtr.step_size);
      XGLI_INCR(circle_list->edgeFlagPtr.current_ptr, void*,
                circle_list->edgeFlagPtr.step_size);
      XGLI_INCR(circle_list->dirVector1Ptr.current_ptr, void*,
                circle_list->dirVector1Ptr.step_size);
      XGLI_INCR(circle_list->dirVector2Ptr.current_ptr, void*,
                circle_list->dirVector2Ptr.step_size);
      XGLI_INCR(circle_list->normVectorPtr.current_ptr, void*,
                circle_list->normVectorPtr.step_size);
      XGLI_INCR(circle_list->dirFlagPtr.current_ptr, void*,
                circle_list->dirFlagPtr.step_size);
      XGLI_INCR(circle_list->normFlagPtr.current_ptr, void*,
                circle_list->normFlagPtr.step_size);
    }

    circle_data->primData->setApiData(circle_list->getNumConics(),
      XGL_FACET_FLAG_SHAPE_CONVEX, NULL, circle_list->bbox, circs, &facet_list);
    itfMgr->li1MultiSimplePolygon(circle_data->primData, FALSE, do_retained);

    XGLI_FREE(mlines);
    XGLI_FREE(facets);
    XGLI_FREE(circs);
    XGLI_FREE(x);
  }
  return 0;
}


void XglSwpCtx3dDef::handleAnnotCircle(XglConicData3d*  circle_data,
                                       Xgl_boolean      do_retained)
{
const Xgli_surf_attr_3d         *front_attrs;
XglConicList3d                  *circle_list;
XglPrimData                     *pd;
XglSysState                     *sysState;
Xgl_pt_list                     center_list, temp_pt_list;
Xgli_api_data                   *api_data, temp_api_data1, temp_api_data2;
XglLevel                        *level0, *level1, *level2, *level3;
Xgli_point_list                 *pl, *pl2, *pl3, *pl3_base;
Xgli_facet_list                 *fl3;
Xgl_matrix_f3d                  *matrix, *matrix2;
Xgl_boolean                     picking_done;
Xgl_usgn32                      step, n_pts, n_lists, status, *flagp;
Xgl_sgn32                       i, j, n_steps, num_circles;
register float                  *xx, *yy;
float                           curve_approx_val, *x, *w;
float                           mr0, mr1;
void                            *temp_ptr;

  TRACE("XglSwpCtx3dDef::handleAnnotCircle");

  circle_list = circle_data->getCurrentLevelData();
  pd = circle_data->primData;

  //
  // Check if there is a bounding box provided for the entire
  // multicircle data.  If yes, calculate the geometry status.
  //
  if (!circle_list->bbox)
    status = 0;
  else if (circle_list->bbox->bbox_type == XGL_BBOX_STATUS)
    status = ((Xgl_bbox_status*) circle_list->bbox)->box.status;
  else
    status = XgliUt3dCheckBbox(ctx, XGL_PRIM_MULTICIRCLE, circle_list->bbox);

  if ((status & XGL_GEOM_STATUS_MODEL_REJECT) ||
      (status & XGL_GEOM_STATUS_VIEW_REJECT)) return;

  if (status & XGL_GEOM_STATUS_VIEW_SMALL)
    num_circles = 1;
  else
    num_circles = circle_list->getNumConics();

  //
  // Evaluate the number of points to compute from the context's attributes
  //
  switch (ctx->getNurbsCurveApprox()) {
    case XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS :
      n_steps = (int)(ctx->getNurbsCurveApproxValue());
      if (n_steps < ctx->getMinTessellation()) {
        n_steps = ctx->getMinTessellation();
      } else if (n_steps > ctx->getMaxTessellation()) {
        n_steps = ctx->getMaxTessellation();
      } 
      break;
       
    case XGL_CURVE_METRIC_VDC :
    case XGL_CURVE_CHORDAL_DEVIATION_VDC :
    case XGL_CURVE_METRIC_WC :
    case XGL_CURVE_CHORDAL_DEVIATION_WC :
    case XGL_CURVE_METRIC_DC :
    case XGL_CURVE_CHORDAL_DEVIATION_DC :
      n_steps = XgliUtAnnCircleApprox(ctx, circle_list);
      break;
 
    case XGL_CURVE_RELATIVE_WC :
    case XGL_CURVE_RELATIVE_VDC :
    case XGL_CURVE_RELATIVE_DC :
      curve_approx_val = ctx->getNurbsCurveApproxValue();
      if (curve_approx_val > 1.0) curve_approx_val = 1.0;
      if (curve_approx_val < 0.0) curve_approx_val = 0.0;
      n_steps = ctx->getMinTessellation() +
                (int) ((ctx->getMaxTessellation() - ctx->getMinTessellation())
                       * curve_approx_val);
      break;

    default:
      n_steps = ctx->getMinTessellation();
      break;
  }

  sysState = ((XglObject*) ctx)->getSysState();

  //
  // compute unit circle with the correct precision
  //
  if (!(x = (float *)malloc((unsigned int)(2 * n_steps * sizeof(float))))) {
    XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
    return;
  }
  XgliUtCalcSingleCircle(x, n_steps);

  if (circle_list->conicDataType == XGL_MULTICIRCLE_AF3D) {
    Xgl_pt_flag_f3d temp_pt, *sp;
    Xgl_pt_f3d      *dp;
    float           *radius_list, center_x, center_y, center_z, center_w;

    //
    // Malloc an array of points and copy the list of circle centers from
    // circle_list to this array.
    //
    center_list.pt_type = XGL_PT_FLAG_F3D;
    center_list.bbox    = circle_list->bbox;
    center_list.num_pts = num_circles;
    if (!(center_list.pts.flag_f3d = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_circles * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      return;
    }

    circle_list->centerPtr.current_ptr = circle_list->centerPtr.base_ptr;
    step = circle_list->centerPtr.step_size;
    for (i = 0; i < num_circles; i++) {
      center_list.pts.flag_f3d[i] = *((Xgl_pt_flag_f3d *)
                                      (circle_list->centerPtr.current_ptr));
      XGLI_INCR(circle_list->centerPtr.current_ptr, void*, step);
    }

    pd->setApiData(1, XGL_FACET_NONE, NULL, center_list.bbox, &center_list,
                   (Xgl_facet_list*) NULL);
    api_data = pd->getApiData();

    //
    // malloc an array of floats to store the lists of radius.
    //
    if (!(radius_list = (float *)malloc((unsigned int)
                                        (num_circles * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      return;
    }

    circle_list->radiusPtr.current_ptr = circle_list->radiusPtr.base_ptr;
    if (ctx->getModelClipPlaneNum() &&
        !(status & XGL_GEOM_STATUS_MODEL_ACCEPT)) {
      // 
      // set up a tempory Xgli_api_data structure to be used in calling
      // XgliUtModelClipMarker().
      //
      temp_pt_list.pt_type = XGL_PT_FLAG_F3D;
      temp_pt_list.pts.flag_f3d = &temp_pt;
      temp_pt_list.bbox = NULL;
      temp_pt_list.num_pts = 1;
  
      temp_api_data1.point_data = api_data->point_data;
      temp_api_data1.point_data.pt_lists = &temp_pt_list;
  
      for (i = 0, j = 0; i < num_circles; i++) {
        //
        // Model clip the centers of the multi-circles one by one.
        //
        temp_pt = center_list.pts.flag_f3d[i];
        if (XgliUtModelClipMarker(ctx, viewGrpItf, &temp_api_data1,
                                  &temp_api_data2)) {
          if (temp_api_data2.point_data.pt_lists->num_pts) {
            //
            // If this circle center pt. isn't clipped, then retain it in
            // center_list and do any necessary shifting of the center pt. in
            // the center_list array if needed.
            //
            if (i != j) center_list.pts.flag_f3d[j] = temp_pt;

            //
            // Save the corresponding radius.
            //
            radius_list[j++] = *((float *)
                                 (circle_list->radiusPtr.current_ptr));
          }
        } else {
          //
          // If an error ocurred in XgliUtModelClipMarker(), then free
          // all the malloc'ed memory and return.
          //
          if (temp_api_data2.point_data.pt_lists)
            XGLI_FREE(temp_api_data2.point_data.pt_lists);
          XGLI_FREE(x);
          XGLI_FREE(center_list.pts.flag_f3d);
          XGLI_FREE(radius_list);
          return;
        }
        XGLI_INCR(circle_list->radiusPtr.current_ptr, void*, step);
      }
      //
      // record the number of centers of the multi-circles that are within
      // the model clip volume.
      //
      center_list.num_pts = j;
      if (temp_api_data2.point_data.pt_lists)
        XGLI_FREE(temp_api_data2.point_data.pt_lists);

      if (!center_list.num_pts) {
        //
        // All circle center points are clipped, so free all the malloc'ed
        // memory and return.
        //
        XGLI_FREE(x);
        XGLI_FREE(center_list.pts.flag_f3d);
        XGLI_FREE(radius_list);
        return;
      }
    } else {
      //
      // Model clipping aren`t enabled, so copy all the radius
      // from circle_list to the radius array.
      //
      for (i = 0; i < num_circles; i++) {
        radius_list[i] = *((float *) (circle_list->radiusPtr.current_ptr));
        XGLI_INCR(circle_list->radiusPtr.current_ptr, void*, step);
      }
    }

    //
    // Create another PrimData level to store the list of
    // transformed center pts. of the multi-circles.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    pl = level1->getPointLists();

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    step = pl->geom_ptr.step_size;
    n_pts = pl->current_num_points;

    //
    // Malloc an array of floats to save the w components of the
    // transformed center pts.
    //
    if (!(w = (float *)malloc((unsigned int)(n_pts * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      return;
    }

    //
    // Transform the center pts. of the multi-circles from MC to DC.
    //
    for (i = 0; i < n_pts; i++) {
      temp_pt = *sp;
      sp->x = temp_pt.x * (*matrix)[0][0] +
              temp_pt.y * (*matrix)[1][0] +
              temp_pt.z * (*matrix)[2][0] + (*matrix)[3][0];

      sp->y = temp_pt.x * (*matrix)[0][1] +
              temp_pt.y * (*matrix)[1][1] +
              temp_pt.z * (*matrix)[2][1] + (*matrix)[3][1];

      sp->z = temp_pt.x * (*matrix)[0][2] +
              temp_pt.y * (*matrix)[1][2] +
              temp_pt.z * (*matrix)[2][2] + (*matrix)[3][2];
 
      w[i]  = temp_pt.x * (*matrix)[0][3] + 
              temp_pt.y * (*matrix)[1][3] + 
              temp_pt.z * (*matrix)[2][3] + (*matrix)[3][3];
      XGLI_INCR(sp, Xgl_pt_flag_f3d*, step);
    }

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getVdcToDc()->getMatrix();
    matrix2 = (Xgl_matrix_f3d *) viewGrpItf->getDcToMc()->getMatrix();

    //
    // Malloc an array of pts. to store the tessellated circle.
    //
    if (!(temp_ptr = (void *)malloc((unsigned int)
                                    (n_steps * sizeof(Xgl_pt_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      XGLI_FREE(w);
      return;
    }

    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    front_attrs = ctx->getSurfFrontAttr3d();

    //
    // From each of the center pts. of the multi-circles and the corresponding
    // radius, tessellate a circle in DC.
    // Then transform, clip, and draw the circle.
    //
    for (i = 0, picking_done = 0; i < n_pts && !picking_done; i++) {
      center_x = sp->x;
      center_y = sp->y;
      center_z = sp->z;
      center_w = w[i];

      mr1 = radius_list[i] * center_w;
      mr0 = mr1 * (*matrix)[0][0];
      mr1 = mr1 * (*matrix)[1][1];

      // 
      // Create a new level to store the tessellated circle.
      //
      pd->saveLevel();
      pd->newLevel(TRUE);
      level2 = pd->getCurrentLevelData();
      pl2 = level2->getPointLists();
      pl2->pt_type = XGL_PT_F3D;
      pl2->current_num_points = n_steps;
      pl2->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl2->geom_ptr.base_ptr = temp_ptr;


      //
      // Calculate each pt. of the tessellated circle,
      // and transform it from DC to MC,
      // and store it in level 2 of the PrimData.
      //

      dp = (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      for (j = 0, xx = x, yy = x + n_steps; j < n_steps; j++, xx++, yy++) {
        temp_pt.x = center_x + *xx * mr0;
        temp_pt.y = center_y + *yy * mr1;

        dp->x = temp_pt.x * (*matrix2)[0][0] +
                temp_pt.y * (*matrix2)[1][0] +
                center_z  * (*matrix2)[2][0] +
                center_w  * (*matrix2)[3][0];
    
        dp->y = temp_pt.x * (*matrix2)[0][1] +
                temp_pt.y * (*matrix2)[1][1] +
                center_z  * (*matrix2)[2][1] +
                center_w  * (*matrix2)[3][1];
     
        dp->z = temp_pt.x * (*matrix2)[0][2] +
                temp_pt.y * (*matrix2)[1][2] +
                center_z  * (*matrix2)[2][2] +
                center_w  * (*matrix2)[3][2];
     
        dp++;
      }

      pd->newLevel(TRUE);
      level3 = pd->getCurrentLevelData();
      pl3 = pl3_base = level3->getPointLists();
      fl3 = level3->getFacetList();

      //
      //  Transform the circle and check the clip status.
      //
      pl3->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl3->geom_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_pt_f3d)));

      pl3->flag_ptr.step_size = sizeof(Xgl_usgn32);
      pl3->flag_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_usgn32)));
      pl3->iflags = pl2->iflags = 0;
      
      //
      //  fill in the flag list.
      //
      flagp = (Xgl_usgn32*) pl3->flag_ptr.base_ptr;
      pl3->pt_type |= XGL__FLG;
      for (j = 0; j < pl2->current_num_points; j++)
        *flagp++ = sp->flag;

      status = transformPgon3d(pl2, pl3);
      if (status != XGLI_OUTSIDE) {
        if (status == XGLI_CLIPPED) clipPolygon(pl2, pl3);
        if (pl3->current_num_points) pl3++;
      }

      //
      //  Draw the polygon.
      //
      n_lists = (Xgl_usgn32) (pl3 - pl3_base);
      if (n_lists) {
        level3->setNumPointLists(n_lists);
        level3->setFaceAttrs((void*)front_attrs);

        if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
          xgli_swp_depth_cue_ann_pgon(ctx, itfMgr, viewGrpItf, front_attrs,
                                      n_lists, pl3_base, fl3, pl3_base, fl3);
        }

        if (ctx->getPickEnable()) {
          if (pickPolygon(front_attrs, n_lists, pl3_base)) picking_done = 1;
        }
        else
          itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
      }

      //
      //  Free the malloc'ed point lists in Level 3.
      //  If the last point-list was outside, then we malloc'ed an
      //  extra list.
      //
      if (status == XGLI_OUTSIDE) n_lists++;
      pl3 = pl3_base;

      for (j = 0; j < n_lists; j++) {
        XGLI_FREE(pl3->geom_ptr.base_ptr);
        XGLI_FREE(pl3->flag_ptr.base_ptr);
        if (pl3->iflags & COLORS_ALLOCATED)
          XGLI_FREE(pl3->color_ptr.base_ptr);
        pl3++;
      }

      pd->restoreLevel();
      sp++;
    }

    //
    // All the circles have been drawn.  So free all the malloc'ed memory
    // and return.
    //
    XGLI_FREE(x);
    XGLI_FREE(center_list.pts.flag_f3d);
    XGLI_FREE(radius_list);
    XGLI_FREE(w);
    XGLI_FREE(temp_ptr);
  }
  else { // XGL_MULTICIRCLE_AD3D
    Xgl_pt_flag_d3d *pt_flag_d3d;
    Xgl_pt_flag_f3d temp_pt, *sp;
    Xgl_pt_f3d      *dp;
    float           *radius_list, center_x, center_y, center_z, center_w;
 
    //
    // Malloc an array of points and copy the list of circle centers from
    // circle_list to this array.
    //
    center_list.pt_type = XGL_PT_FLAG_F3D;
    center_list.bbox    = circle_list->bbox;
    center_list.num_pts = num_circles;
    if (!(center_list.pts.flag_f3d = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_circles * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      return;
    }
 
    circle_list->centerPtr.current_ptr = circle_list->centerPtr.base_ptr;
    step = circle_list->centerPtr.step_size;
    for (i = 0; i < num_circles; i++) {
      pt_flag_d3d = (Xgl_pt_flag_d3d *) (circle_list->centerPtr.current_ptr);
      center_list.pts.flag_f3d[i].x = pt_flag_d3d->x;
      center_list.pts.flag_f3d[i].y = pt_flag_d3d->y;
      center_list.pts.flag_f3d[i].z = pt_flag_d3d->z;
      center_list.pts.flag_f3d[i].flag = pt_flag_d3d->flag;

      XGLI_INCR(circle_list->centerPtr.current_ptr, void*, step);
    }
 
    pd->setApiData(1, XGL_FACET_NONE, NULL, center_list.bbox, &center_list,
                   (Xgl_facet_list*) NULL);
    api_data = pd->getApiData();
 
    //
    // malloc an array of floats to store the lists of radius.
    //
    if (!(radius_list = (float *)malloc((unsigned int)
                                        (num_circles * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      return;
    }
 
    circle_list->radiusPtr.current_ptr = circle_list->radiusPtr.base_ptr;
    if (ctx->getModelClipPlaneNum() &&
        !(status & XGL_GEOM_STATUS_MODEL_ACCEPT)) {
      // 
      // set up a tempory Xgli_api_data structure to be used in calling
      // XgliUtModelClipMarker().
      //
      temp_pt_list.pt_type = XGL_PT_FLAG_F3D;
      temp_pt_list.pts.flag_f3d = &temp_pt;
      temp_pt_list.bbox = NULL;
      temp_pt_list.num_pts = 1;

      temp_api_data1.point_data = api_data->point_data;
      temp_api_data1.point_data.pt_lists = &temp_pt_list;

      for (i = 0, j = 0; i < num_circles; i++) {          
        //
        // Model clip the centers of the multi-circles one by one.
        //
        temp_pt = center_list.pts.flag_f3d[i];
        if (XgliUtModelClipMarker(ctx, viewGrpItf, &temp_api_data1,
                                  &temp_api_data2)) {
          if (temp_api_data2.point_data.pt_lists->num_pts) {
            //
            // If this circle center pt. isn't clipped, then retain it in
            // center_list and do any necessary shifting of the center pt. in
            // the center_list array if needed.
            //
            if (i != j) center_list.pts.flag_f3d[j] = temp_pt;

            //
            // Save the corresponding radius.
            //
            radius_list[j++] = *((double *)
                                 (circle_list->radiusPtr.current_ptr));
          }
        } else {
          //
          // If an error ocurred in XgliUtModelClipMarker(), then free
          // all the malloc'ed memory and return.
          //
          if (temp_api_data2.point_data.pt_lists)
            XGLI_FREE(temp_api_data2.point_data.pt_lists);
          XGLI_FREE(x);
          XGLI_FREE(center_list.pts.flag_f3d);
          XGLI_FREE(radius_list);
          return;
        }
        XGLI_INCR(circle_list->radiusPtr.current_ptr, void*, step);
      }
      //
      // record the number of centers of the multi-circles that are within
      // the model clip volume.
      //
      center_list.num_pts = j;

      if (temp_api_data2.point_data.pt_lists)
        XGLI_FREE(temp_api_data2.point_data.pt_lists);

      if (!center_list.num_pts) {
        //
        // All circle center points are clipped, so free all the malloc'ed
        // memory and return.
        //
        XGLI_FREE(x);
        XGLI_FREE(center_list.pts.flag_f3d);
        XGLI_FREE(radius_list);
        return;
      }
    } else {
      //
      // Model clipping aren`t enabled, so copy all the radius
      // from circle_list to the radius array.
      //
      for (i = 0; i < num_circles; i++) {
        radius_list[i] = *((double *) (circle_list->radiusPtr.current_ptr));
        XGLI_INCR(circle_list->radiusPtr.current_ptr, void*, step);
      }
    }  

    //
    // Create another PrimData level to store the list of
    // transformed center pts. of the multi-circles.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    pl = level1->getPointLists();

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    step = pl->geom_ptr.step_size;
    n_pts = pl->current_num_points;

    //
    // Malloc an array of floats to save the w components of the
    // transformed center pts.
    //
    if (!(w = (float *)malloc((unsigned int)(n_pts * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      return;
    }

    //
    // Transform the center pts. of the multi-circles from MC to DC.
    //
    for (i = 0; i < n_pts; i++) {
      temp_pt = *sp;
      sp->x = temp_pt.x * (*matrix)[0][0] +
              temp_pt.y * (*matrix)[1][0] +
              temp_pt.z * (*matrix)[2][0] + (*matrix)[3][0];

      sp->y = temp_pt.x * (*matrix)[0][1] +
              temp_pt.y * (*matrix)[1][1] +
              temp_pt.z * (*matrix)[2][1] + (*matrix)[3][1];

      sp->z = temp_pt.x * (*matrix)[0][2] +
              temp_pt.y * (*matrix)[1][2] +
              temp_pt.z * (*matrix)[2][2] + (*matrix)[3][2];

      w[i]  = temp_pt.x * (*matrix)[0][3] +
              temp_pt.y * (*matrix)[1][3] +
              temp_pt.z * (*matrix)[2][3] + (*matrix)[3][3];
      XGLI_INCR(sp, Xgl_pt_flag_f3d*, step);
    }

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getVdcToDc()->getMatrix();
    matrix2 = (Xgl_matrix_f3d *) viewGrpItf->getDcToMc()->getMatrix();

    //
    // Malloc an array of pts. to store the tessellated circle.
    //
    if (!(temp_ptr = (void *)malloc((unsigned int)
                                    (n_steps * sizeof(Xgl_pt_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      XGLI_FREE(w);
      return;
    }

    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    front_attrs = ctx->getSurfFrontAttr3d();

    //
    // From each of the center pts. of the multi-circles and the corresponding
    // radius, tessellate a circle in DC.
    // Then transform, clip, and draw the circle.
    //
    for (i = 0, picking_done = 0; i < n_pts && !picking_done; i++) {
      center_x = sp->x;
      center_y = sp->y;
      center_z = sp->z;
      center_w = w[i];

      mr1 = radius_list[i] * center_w;
      mr0 = mr1 * (*matrix)[0][0];
      mr1 = mr1 * (*matrix)[1][1];

      // 
      // Create a new level to store the tessellated circle.
      //
      pd->saveLevel();
      pd->newLevel(TRUE);
      level2 = pd->getCurrentLevelData();
      pl2 = level2->getPointLists();
      pl2->pt_type = XGL_PT_F3D;
      pl2->current_num_points = n_steps;
      pl2->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl2->geom_ptr.base_ptr = temp_ptr;


      //
      // Calculate each pt. of the tessellated circle,
      // and transform it from DC to MC,
      // and store it in level 2 of the PrimData.
      //

      dp = (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      for (j = 0, xx = x, yy = x + n_steps; j < n_steps; j++, xx++, yy++) {
        temp_pt.x = center_x + *xx * mr0;
        temp_pt.y = center_y + *yy * mr1;

        dp->x = temp_pt.x * (*matrix2)[0][0] +
                temp_pt.y * (*matrix2)[1][0] +
                center_z  * (*matrix2)[2][0] +
                center_w  * (*matrix2)[3][0];

        dp->y = temp_pt.x * (*matrix2)[0][1] +
                temp_pt.y * (*matrix2)[1][1] +
                center_z  * (*matrix2)[2][1] +
                center_w  * (*matrix2)[3][1];

        dp->z = temp_pt.x * (*matrix2)[0][2] +
                temp_pt.y * (*matrix2)[1][2] +
                center_z  * (*matrix2)[2][2] +
                center_w  * (*matrix2)[3][2];

        dp++;
      }

      pd->newLevel(TRUE);
      level3 = pd->getCurrentLevelData();
      pl3 = pl3_base = level3->getPointLists();
      fl3 = level3->getFacetList();

      //
      //  Transform the circle and check the clip status.
      //
      pl3->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl3->geom_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_pt_f3d)));

      pl3->flag_ptr.step_size = sizeof(Xgl_usgn32);
      pl3->flag_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_usgn32)));
      pl3->iflags = pl2->iflags = 0;

      //
      //  fill in the flag list.
      //
      flagp = (Xgl_usgn32*) pl3->flag_ptr.base_ptr;
      pl3->pt_type |= XGL__FLG;
      for (j = 0; j < pl2->current_num_points; j++)
        *flagp++ = sp->flag;

      status = transformPgon3d(pl2, pl3);
      if (status != XGLI_OUTSIDE) {
        if (status == XGLI_CLIPPED) clipPolygon(pl2, pl3);
        if (pl3->current_num_points) pl3++;
      }

      //
      //  Draw the polygon.
      //
      n_lists = (Xgl_usgn32) (pl3 - pl3_base);
      if (n_lists) {
        level3->setNumPointLists(n_lists);
        level3->setFaceAttrs((void*)front_attrs);

        if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
          xgli_swp_depth_cue_ann_pgon(ctx, itfMgr, viewGrpItf, front_attrs,
                                      n_lists, pl3_base, fl3, pl3_base, fl3);
        }

        if (ctx->getPickEnable()) {
          if (pickPolygon(front_attrs, n_lists, pl3_base)) picking_done = 1;
        }
        else
          itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
      }

      //
      //  Free the malloc'ed point lists in Level 3.
      //  If the last point-list was outside, then we malloc'ed an
      //  extra list.
      //
      if (status == XGLI_OUTSIDE) n_lists++;
      pl3 = pl3_base;

      for (j = 0; j < n_lists; j++) {
        XGLI_FREE(pl3->geom_ptr.base_ptr);
        XGLI_FREE(pl3->flag_ptr.base_ptr);
        if (pl3->iflags & COLORS_ALLOCATED)
          XGLI_FREE(pl3->color_ptr.base_ptr);
        pl3++;
      }

      pd->restoreLevel();
      sp++;
    }

    //
    // All the circles have been drawn.  So free all the malloc'ed memory
    // and return.
    //
    XGLI_FREE(x);
    XGLI_FREE(center_list.pts.flag_f3d);
    XGLI_FREE(radius_list);
    XGLI_FREE(w);
    XGLI_FREE(temp_ptr);
  }
}


#define USE_VERTEX_COLOR        0x01
#define USE_FACET_COLOR         0x02
#define USE_CONTEXT_COLOR       0x04
#define DEPTH_CUE_PER_VERTEX    0x08


void xgli_swp_depth_cue_ann_pgon(
    XglContext3d*       ctx,
    XglItfMgr3d*        itfMgr,
    XglViewGrp3dItf*    view_grp,
    const Xgli_surf_attr_3d*   surf,
    Xgl_usgn32          nlists,
    Xgli_point_list*    ipl,
    Xgli_facet_list*    ifl,
    Xgli_point_list*    opl,
    Xgli_facet_list*    ofl)
{
    Xgl_pt_f3d*          pts;
    Xgl_color*           color_in_ptr;
    Xgl_color*           color_out_ptr;
    Xgl_color            tmp_color;
    Xgl_usgn32           geom_step, color_in_step, i, j, npts;
    Xgl_usgn32           use_flags = 0;
    void                (*func)(XglContext3d*, XglViewGrp3dItf*,
                                Xgl_color*, float, Xgl_color*);

    //
    //  Choose an apropriate depth cueing routine.
    //
    if (itfMgr->getDevice()->getColorType() == XGL_COLOR_RGB)
        func = XgliUtCalcDcueRgb;
    else
        func = XgliUtCalcDcueIndex;

    //
    //  Derive what color to depth-cue from the data that's given.
    //  If pt_colors are provided, then the interpolate flag is
    //  ignored, and depth cueing is done per-vertex.
    //
    if (ipl->pt_type & XGL__CLR)
        use_flags |= USE_VERTEX_COLOR | DEPTH_CUE_PER_VERTEX;
    else {
        if (ctx->getDepthCueInterp())
            use_flags |= DEPTH_CUE_PER_VERTEX;
        if (ifl->facet_type & XGL_F__CLR)
            use_flags |= USE_FACET_COLOR;
        else
            use_flags |= USE_CONTEXT_COLOR;
    }

    pts = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;

    //
    //  If depth cueing per-vertex is required, then loop through
    //  all the point lists.
    //
    if (use_flags & DEPTH_CUE_PER_VERTEX) {
        for (i = 0; i < nlists; i++) {
            npts = ipl->current_num_points;

            //
            //  See if space has already been allocated for the output
            //  colors.  If so, we can do the depth cue in-place.
            //
            if (! (opl->iflags & COLORS_ALLOCATED)) {
                opl->color_ptr.base_ptr = (void*) new Xgl_color[npts];
                opl->color_ptr.step_size = sizeof(Xgl_color);
                opl->iflags |= COLORS_ALLOCATED;
                opl->pt_type |= XGL__CLR;
            }

            //
            //  Set up the input colors.
            //
            if (use_flags & USE_VERTEX_COLOR) {
                color_in_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
                color_in_step = ipl->color_ptr.step_size;
            } else if (use_flags & USE_FACET_COLOR)
                color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
            else
                color_in_ptr = &surf->surf_attrs->color;

            color_out_ptr = (Xgl_color*) opl->color_ptr.base_ptr;

            for (j = 0; j < npts; j++) {
                (*func)(ctx, view_grp, color_in_ptr, pts->z, &tmp_color);
                *color_out_ptr++ = tmp_color;
                XGLI_INCR(pts, Xgl_pt_f3d*, geom_step);
                if (use_flags & USE_VERTEX_COLOR)
                    XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
            }
            ipl++;
            opl++;
        }
    }    
}
