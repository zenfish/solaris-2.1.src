/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Swp3dLi1Marc.cc 1.17 92/10/23 SMI"   /* SOURCE   */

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
#define XGLI_BLOCK_SIZE  64
#define iflags           orig_num_points         // unused field in prim-data.
#define COLORS_ALLOCATED 0x01

#define XGLI_INCR_BASE(p, n) \
                        XGLI_INCR((p).base_ptr, void*, (p).step_size*(n))

static Xgl_pt_f3d  out_pts[XGLI_BLOCK_SIZE];
static Xgl_color   dc_out_cols[XGLI_BLOCK_SIZE];

//
//  Forward declarations
//
extern void xgli_swp_depth_cue_ann_pgon(
    XglContext3d*,
    XglItfMgr3d*,
    XglViewGrp3dItf*,
    const Xgli_surf_attr_3d*,
    Xgl_usgn32,
    Xgli_point_list*,
    Xgli_facet_list*,
    Xgli_point_list*,
    Xgli_facet_list*);

void xgli_swp_depth_cue_ann_points(
    XglContext3d*,
    XglItfMgr3d*,
    XglViewGrp3dItf*,
    Xgli_point_list*);


int XglSwpCtx3dDef::li1MultiArc(XglConicData3d* arc_data,
                                Xgl_boolean     do_retained)
{
register Xgl_sgn32		i, j, k, l;
register XglConicList3d         *arc_list;
Xgl_sgn32			n_steps, num_arcs, step_size;
Xgl_facet_list			facet_list;
Xgl_pt_list			*arcs, *arc_pline;
Xgl_normal_facet		*facets, *facet;
XglSysState                     *sysState;
float				curve_approx_val, *x, d_angle;

  TRACE("XglSwpCtx3dDef::li1MultiArc");

  arc_list = arc_data->getCurrentLevelData();
  if (arc_list->getNumConics() <= 0)
      return 0;

  //
  // Check for annotation case
  //
  if (arc_list->conicDataType == XGL_MULTIARC_AF3D ||
      arc_list->conicDataType == XGL_MULTIARC_AD3D) {
    handleAnnotArc(arc_data, do_retained);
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
      n_steps = XgliUtVdcCircleApprox(ctx, viewGrpItf, arc_list);
      break;

    case XGL_CURVE_METRIC_WC :
    case XGL_CURVE_CHORDAL_DEVIATION_WC :
      n_steps = XgliUtWcCircleApprox(ctx, viewGrpItf, arc_list);
      break;

    case XGL_CURVE_METRIC_DC :
    case XGL_CURVE_CHORDAL_DEVIATION_DC :
      n_steps = XgliUtDcCircleApprox(ctx, viewGrpItf, arc_list);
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
  num_arcs = arc_list->getNumConics();

  if (arc_list->conicDataType == XGL_MULTIARC_F3D) {
    register Xgl_pt_flag_f3d *m, *mlines;
    float                    cosine, sine, s_angle, e_angle;

    //
    // We'll need *some* memory!
    // The maximum number of points per arc is n_step. Chances are that we're
    // gonna use less than this.
    //
    if (!(mlines = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_arcs * (n_steps + 3) * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return 0;   
    }
    if (!(facets = (Xgl_normal_facet *)malloc((unsigned int)(num_arcs * sizeof(Xgl_normal_facet))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      return 0;   
    }
    if (!(arcs = (Xgl_pt_list *)malloc((unsigned int)(num_arcs * sizeof(Xgl_pt_list))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      return 0;   
    }
    if (!(x = (float *)malloc((unsigned int)(4 * n_steps * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      XGLI_FREE(arcs);
      return 0;   
    }

    facet_list.facet_type = XGL_FACET_NORMAL;
    facet_list.num_facets = num_arcs;
    facet_list.facets.normal_facets = facets;

    //
    // compute unit circle with the correct precision
    //
    d_angle  = TWO_PI / (n_steps - 1);
    XgliUtCalcDoubleCircle(x, n_steps, d_angle);

    //
    // Now, for each arc of the multiarc primitive,
    // Project the unit arc onto the plane in MC, with the correct radius.
    //
    arc_pline = arcs;
    facet      = facets;
    m          = mlines;
    j          = 0;

    arc_list->radiusPtr.current_ptr = arc_list->radiusPtr.base_ptr;
    arc_list->centerPtr.current_ptr = arc_list->centerPtr.base_ptr;
    arc_list->startAnglePtr.current_ptr = arc_list->startAnglePtr.base_ptr;
    arc_list->stopAnglePtr.current_ptr = arc_list->stopAnglePtr.base_ptr;
    arc_list->edgeFlagPtr.current_ptr = arc_list->edgeFlagPtr.base_ptr;
    arc_list->dirVector1Ptr.current_ptr = arc_list->dirVector1Ptr.base_ptr;
    arc_list->dirVector2Ptr.current_ptr = arc_list->dirVector2Ptr.base_ptr;
    arc_list->normVectorPtr.current_ptr = arc_list->normVectorPtr.base_ptr;
    arc_list->dirFlagPtr.current_ptr = arc_list->dirFlagPtr.base_ptr;
    arc_list->normFlagPtr.current_ptr = arc_list->normFlagPtr.base_ptr;

    while (num_arcs--) {
      Xgl_pt_f3d                *dir;
      Xgl_pt_flag_f3d           center;
      Xgl_usgn32		flag, j_save;
      float			ux, uy, uz, vx, vy, vz;
      float			*x_pt, *y_pt, radius;

      arc_pline->pt_type = XGL_PT_FLAG_F3D;
      arc_pline->bbox    = (Xgl_bbox *)0;
      arc_pline->pts.flag_f3d = &m[j];
      j_save = j;

      radius = *((float *) (arc_list->radiusPtr.current_ptr));

      dir = (Xgl_pt_f3d *) (arc_list->dirVector1Ptr.current_ptr);
      ux = dir->x; uy = dir->y; uz = dir->z;

      dir = (Xgl_pt_f3d *) (arc_list->dirVector2Ptr.current_ptr);
      vx = dir->x; vy = dir->y; vz = dir->z;

      if (!*((Xgl_boolean *) (arc_list->dirFlagPtr.current_ptr))) {
        register float		norm;

        if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
        ux /= norm; uy /= norm; uz /= norm;
        if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
        vx /= norm; vy /= norm; vz /= norm;
      }
      if (!*((Xgl_boolean *) (arc_list->normFlagPtr.current_ptr))) {
        facet->normal.x = uy * vz - uz * vy;
        facet->normal.y = ux * vz - uz * vx;
        facet->normal.z = ux * vy - uy * vx;
      } else {
        dir = (Xgl_pt_f3d *) (arc_list->normVectorPtr.current_ptr);
        facet->normal.x = dir->x;
        facet->normal.y = dir->y;
        facet->normal.z = dir->z;
      }
      center = *((Xgl_pt_flag_f3d *) (arc_list->centerPtr.current_ptr));
      flag = (ctx->getArcFillStyle() != XGL_ARC_OPEN) ?
             *((Xgl_usgn32 *) (arc_list->edgeFlagPtr.current_ptr)) : 1;
      s_angle = *((float *) (arc_list->startAnglePtr.current_ptr));
      e_angle = *((float *) (arc_list->stopAnglePtr.current_ptr));

      while (s_angle < 0.0) {
        s_angle += TWO_PI;
        e_angle += TWO_PI;
      }
      while (s_angle > TWO_PI) {
        s_angle -= TWO_PI;
        e_angle -= TWO_PI;
      }
      k = (int)(s_angle / d_angle) + 1;
      if ((e_angle - s_angle) > TWO_PI)
        e_angle = s_angle + TWO_PI;
      l = (int)(e_angle / d_angle);
      if (e_angle <= s_angle) l += n_steps;
      if (ctx->getArcFillStyle() == XGL_ARC_SECTOR) {
        m[j].x = center.x;
        m[j].y = center.y;
        m[j].z = center.z;
        m[j].flag = flag;
        j += 1;
      }
      cosine = cos(s_angle);
      sine   = sin(s_angle);
      m[j].x = center.x + radius * (ux * cosine + vx * sine);
      m[j].y = center.y + radius * (uy * cosine + vy * sine);
      m[j].z = center.z + radius * (uz * cosine + vz * sine);
      m[j].flag = flag;
      j += 1;
      if (k <= l) {
        x_pt = &x[k];
        y_pt = &x[k + 2 * n_steps];
        l = l - k + 1;
        for (i = 0; i < l; i++, j++, x_pt++, y_pt++) {
          m[j].x = center.x + radius * (ux * *x_pt + vx * *y_pt);
          m[j].y = center.y + radius * (uy * *x_pt + vy * *y_pt);
          m[j].z = center.z + radius * (uz * *x_pt + vz * *y_pt);
          m[j].flag = flag;
        }
      }  
      cosine = cos(e_angle);
      sine   = sin(e_angle);
      m[j].x = center.x + radius * (ux * cosine + vx * sine);
      m[j].y = center.y + radius * (uy * cosine + vy * sine);
      m[j].z = center.z + radius * (uz * cosine + vz * sine);
      m[j].flag = flag;
      j += 1;
      arc_pline->num_pts = j - j_save;

      facet++;
      arc_pline++;

      step_size = sizeof(Xgl_arc_f3d);
      XGLI_INCR(arc_list->radiusPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->centerPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->startAnglePtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->stopAnglePtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->edgeFlagPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->dirVector1Ptr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->dirVector2Ptr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->normVectorPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->dirFlagPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->normFlagPtr.current_ptr, void*, step_size);
    }

    if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
      // set current operator in System State
      sysState->setCurOp(XGL_OP_XGL_MULTIPOLYLINE);

      arc_data->primData->setApiData(arc_list->getNumConics(), NULL, NULL,
        arc_list->bbox, arcs, (Xgl_facet_list*) NULL);
      itfMgr->li1MultiPolyline(arc_data->primData, FALSE, do_retained);
    }
    else {
      arc_data->primData->setApiData(arc_list->getNumConics(),
        XGL_FACET_FLAG_SHAPE_CONVEX, NULL, arc_list->bbox, arcs, &facet_list);
      itfMgr->li1MultiSimplePolygon(arc_data->primData, FALSE, do_retained);
    }

    XGLI_FREE(mlines);
    XGLI_FREE(facets);
    XGLI_FREE(arcs);
    XGLI_FREE(x);
  }
  else { // XGL_MULTIARC_D3D
    register Xgl_pt_flag_f3d *m, *mlines;
    double                   cosine, sine, s_angle, e_angle;

    //
    // We'll need *some* memory!
    // The maximum number of points per arc is n_step. Chances are that we're
    // gonna use less than this.
    //
    if (!(mlines = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_arcs * (n_steps + 3) * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return 0;
    }
    if (!(facets = (Xgl_normal_facet *)malloc((unsigned int)(num_arcs * sizeof(Xgl_normal_facet))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      return 0;
    }
    if (!(arcs = (Xgl_pt_list *)malloc((unsigned int)(num_arcs * sizeof(Xgl_pt_list))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      return 0;
    }
    if (!(x = (float *)malloc((unsigned int)(4 * n_steps * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      XGLI_FREE(arcs);
      return 0;
    }

    facet_list.facet_type = XGL_FACET_NORMAL;
    facet_list.num_facets = num_arcs;
    facet_list.facets.normal_facets = facets;

    //
    // compute unit circle with the correct precision
    //
    d_angle  = TWO_PI / (n_steps - 1);
    XgliUtCalcDoubleCircle(x, n_steps, d_angle);

    //
    // Now, for each arc of the multiarc primitive,
    // Project the unit arc onto the plane in MC, with the correct radius.
    //
    arc_pline = arcs;
    facet      = facets;
    m          = mlines;
    j          = 0;

    arc_list->radiusPtr.current_ptr = arc_list->radiusPtr.base_ptr;
    arc_list->centerPtr.current_ptr = arc_list->centerPtr.base_ptr;
    arc_list->startAnglePtr.current_ptr = arc_list->startAnglePtr.base_ptr;
    arc_list->stopAnglePtr.current_ptr = arc_list->stopAnglePtr.base_ptr;
    arc_list->edgeFlagPtr.current_ptr = arc_list->edgeFlagPtr.base_ptr;
    arc_list->dirVector1Ptr.current_ptr = arc_list->dirVector1Ptr.base_ptr;
    arc_list->dirVector2Ptr.current_ptr = arc_list->dirVector2Ptr.base_ptr;
    arc_list->normVectorPtr.current_ptr = arc_list->normVectorPtr.base_ptr;
    arc_list->dirFlagPtr.current_ptr = arc_list->dirFlagPtr.base_ptr;
    arc_list->normFlagPtr.current_ptr = arc_list->normFlagPtr.base_ptr;

    while (num_arcs--) {
      Xgl_pt_d3d                *dir;
      Xgl_pt_flag_d3d           center;
      Xgl_usgn32                flag, j_save;
      float                     ux, uy, uz, vx, vy, vz;
      float                     *x_pt, *y_pt;
      double                    radius;

      arc_pline->pt_type = XGL_PT_FLAG_F3D;
      arc_pline->bbox    = (Xgl_bbox *)0;
      arc_pline->pts.flag_f3d = &m[j];
      j_save = j;

      radius = *((double *) (arc_list->radiusPtr.current_ptr));

      dir = (Xgl_pt_d3d *) (arc_list->dirVector1Ptr.current_ptr);
      ux = dir->x; uy = dir->y; uz = dir->z;

      dir = (Xgl_pt_d3d *) (arc_list->dirVector2Ptr.current_ptr);
      vx = dir->x; vy = dir->y; vz = dir->z;

      if (!*((Xgl_boolean *) (arc_list->dirFlagPtr.current_ptr))) {
        register float          norm;

        if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
        ux /= norm; uy /= norm; uz /= norm;
        if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
        vx /= norm; vy /= norm; vz /= norm;
      }
      if (!*((Xgl_boolean *) (arc_list->normFlagPtr.current_ptr))) {
        facet->normal.x = uy * vz - uz * vy;
        facet->normal.y = ux * vz - uz * vx;
        facet->normal.z = ux * vy - uy * vx;
      } else {
        dir = (Xgl_pt_d3d *) (arc_list->normVectorPtr.current_ptr);
        facet->normal.x = dir->x;
        facet->normal.y = dir->y;
        facet->normal.z = dir->z;
      }
      center = *((Xgl_pt_flag_d3d *) (arc_list->centerPtr.current_ptr));
      flag = (ctx->getArcFillStyle() != XGL_ARC_OPEN) ?
             *((Xgl_usgn32 *) (arc_list->edgeFlagPtr.current_ptr)) : 1;
      s_angle = *((double *) (arc_list->startAnglePtr.current_ptr));
      e_angle = *((double *) (arc_list->stopAnglePtr.current_ptr));

      while (s_angle < 0.0) {
        s_angle += TWO_PI;
        e_angle += TWO_PI;
      } 
      while (s_angle > TWO_PI) {
        s_angle -= TWO_PI;
        e_angle -= TWO_PI;
      } 
      k = (int)(s_angle / d_angle) + 1;
      if ((e_angle - s_angle) > TWO_PI)
        e_angle = s_angle + TWO_PI;
      l = (int)(e_angle / d_angle);
      if (e_angle <= s_angle) l += n_steps;
      if (ctx->getArcFillStyle() == XGL_ARC_SECTOR) {
        m[j].x = center.x;
        m[j].y = center.y;
        m[j].z = center.z;
        m[j].flag = flag;
        j += 1;
      }
      cosine = cos(s_angle);
      sine   = sin(s_angle);
      m[j].x = center.x + radius * (ux * cosine + vx * sine);
      m[j].y = center.y + radius * (uy * cosine + vy * sine);
      m[j].z = center.z + radius * (uz * cosine + vz * sine);
      m[j].flag = flag;
      j += 1;
      if (k <= l) {
        x_pt = &x[k];
        y_pt = &x[k + 2 * n_steps];
        l = l - k + 1;
        for (i = 0; i < l; i++, j++, x_pt++, y_pt++) {
          m[j].x = center.x + radius * (ux * *x_pt + vx * *y_pt);
          m[j].y = center.y + radius * (uy * *x_pt + vy * *y_pt);
          m[j].z = center.z + radius * (uz * *x_pt + vz * *y_pt);
          m[j].flag = flag;
        }
      }  
      cosine = cos(e_angle);
      sine   = sin(e_angle);
      m[j].x = center.x + radius * (ux * cosine + vx * sine);
      m[j].y = center.y + radius * (uy * cosine + vy * sine);
      m[j].z = center.z + radius * (uz * cosine + vz * sine);
      m[j].flag = flag;
      j += 1;
      arc_pline->num_pts = j - j_save;

      facet++;
      arc_pline++;

      step_size = sizeof(Xgl_arc_d3d);
      XGLI_INCR(arc_list->radiusPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->centerPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->startAnglePtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->stopAnglePtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->edgeFlagPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->dirVector1Ptr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->dirVector2Ptr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->normVectorPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->dirFlagPtr.current_ptr, void*, step_size);
      XGLI_INCR(arc_list->normFlagPtr.current_ptr, void*, step_size);
    }

    if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
      // set current operator in System State
      sysState->setCurOp(XGL_OP_XGL_MULTIPOLYLINE);

      arc_data->primData->setApiData(arc_list->getNumConics(), NULL, NULL,
        arc_list->bbox, arcs, (Xgl_facet_list*) NULL);
      itfMgr->li1MultiPolyline(arc_data->primData, FALSE, do_retained);
    }
    else {
      arc_data->primData->setApiData(arc_list->getNumConics(),
        XGL_FACET_FLAG_SHAPE_CONVEX, NULL, arc_list->bbox, arcs, &facet_list);
      itfMgr->li1MultiSimplePolygon(arc_data->primData, FALSE, do_retained);
    }

    XGLI_FREE(mlines);
    XGLI_FREE(facets);
    XGLI_FREE(arcs);
    XGLI_FREE(x);
  }
  return 0;
}


void XglSwpCtx3dDef::handleAnnotArc(XglConicData3d*  arc_data,
                                    Xgl_boolean      do_retained)
{
const Xgli_surf_attr_3d         *front_attrs;
XglConicList3d                  *arc_list;
XglPrimData                     *pd;
XglSysState                     *sysState;
Xgl_pt_list                     center_list, temp_pt_list;
Xgli_api_data                   *api_data, temp_api_data1, temp_api_data2;
XglLevel                        *level0, *level1, *level2, *level3;
Xgli_point_list                 *pl, *pl2, *pl3, *pl3_base, cpl, out_pl;
Xgli_facet_list                 *fl3;
Xgl_matrix_f3d                  *matrix, *matrix2;
Xgl_boolean                     picking_done;
Xgl_usgn32                      step, n_pts, n_lists, status, pts_left, *flagp;
Xgl_sgn32                       i, j, k, l, n_steps, num_arcs;
register float                  *xx, *yy;
float                           curve_approx_val, *x, *w, d_angle;
float                           mr0, mr1;
void                            *temp_ptr;

  TRACE("XglSwpCtx3dDef::handleAnnotArc");

  arc_list = arc_data->getCurrentLevelData();
  pd = arc_data->primData;

  //
  // Check if there is a bounding box provided for the entire
  // multiarc data.  If yes, calculate the geometry status.
  //
  if (!arc_list->bbox)
    status = 0;
  else if (arc_list->bbox->bbox_type == XGL_BBOX_STATUS)
    status = ((Xgl_bbox_status*) arc_list->bbox)->box.status;
  else
    status = XgliUt3dCheckBbox(ctx, XGL_PRIM_MULTIARC, arc_list->bbox);

  if ((status & XGL_GEOM_STATUS_MODEL_REJECT) ||
      (status & XGL_GEOM_STATUS_VIEW_REJECT)) return;

  if (status & XGL_GEOM_STATUS_VIEW_SMALL)
    num_arcs = 1;
  else
    num_arcs = arc_list->getNumConics();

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
      n_steps = XgliUtAnnCircleApprox(ctx, arc_list);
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
  // compute unit arc with the correct precision
  //
  if (!(x = (float *)malloc((unsigned int)(4 * n_steps * sizeof(float))))) {
    XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
    return;
  }
  d_angle  = TWO_PI / (n_steps - 1);
  XgliUtCalcDoubleCircle(x, n_steps, d_angle);

  if (arc_list->conicDataType == XGL_MULTIARC_AF3D) {
    Xgl_pt_flag_f3d temp_pt, *sp;
    Xgl_pt_f3d      *dp;
    float           *radius_list, *start_angle_list, *stop_angle_list;
    float           center_x, center_y, center_z, center_w;
    float           s_angle, e_angle;

    //
    // Malloc an array of points and copy the list of arc centers from
    // arc_list to this array.
    //
    center_list.pt_type = XGL_PT_FLAG_F3D;
    center_list.bbox    = arc_list->bbox;
    center_list.num_pts = num_arcs;
    if (!(center_list.pts.flag_f3d = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_arcs * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      return;
    }

    arc_list->centerPtr.current_ptr = arc_list->centerPtr.base_ptr;
    step = arc_list->centerPtr.step_size;
    for (i = 0; i < num_arcs; i++) {
      center_list.pts.flag_f3d[i] = *((Xgl_pt_flag_f3d *)
                                      (arc_list->centerPtr.current_ptr));
      XGLI_INCR(arc_list->centerPtr.current_ptr, void*, step);
    }

    pd->setApiData(1, XGL_FACET_NONE, NULL, center_list.bbox, &center_list,
                   (Xgl_facet_list*) NULL);
    api_data = pd->getApiData();

    //
    // malloc several arrays of floats to store the lists of radius,
    // start angles, and stop angles.
    //
    if (!(radius_list = (float *)malloc((unsigned int)
                                        (num_arcs * sizeof(float)))) ||
        !(start_angle_list = (float *)malloc((unsigned int)
                                             (num_arcs * sizeof(float)))) ||
        !(stop_angle_list = (float *)malloc((unsigned int)
                                             (num_arcs * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      if (radius_list) XGLI_FREE(radius_list);
      if (start_angle_list) XGLI_FREE(start_angle_list);
      return;
    }

    arc_list->radiusPtr.current_ptr = arc_list->radiusPtr.base_ptr;
    arc_list->startAnglePtr.current_ptr = arc_list->startAnglePtr.base_ptr;
    arc_list->stopAnglePtr.current_ptr = arc_list->stopAnglePtr.base_ptr;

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

      for (i = 0, j = 0; i < num_arcs; i++) {
        //
        // Model clip the centers of the multi-arcs one by one.
        //
        temp_pt = center_list.pts.flag_f3d[i];
        if (XgliUtModelClipMarker(ctx, viewGrpItf, &temp_api_data1,
                                  &temp_api_data2)) {
          if (temp_api_data2.point_data.pt_lists->num_pts) {
            //
            // If this arc center pt. isn't clipped, then retain it in
            // center_list and do any necessary shifting of the center pt. in
            // the center_list array if needed.
            //
            if (i != j) center_list.pts.flag_f3d[j] = temp_pt;

            //
            // Save the corresponding radius, start angle, and stop angle.
            //
            radius_list[j++] = *((float *)
                                 (arc_list->radiusPtr.current_ptr));
            start_angle_list[j++] = *((float *)
                                      (arc_list->startAnglePtr.current_ptr));
            stop_angle_list[j++] = *((float *) 
                                     (arc_list->stopAnglePtr.current_ptr));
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
          XGLI_FREE(start_angle_list);
          XGLI_FREE(stop_angle_list);
          return;
        }
        XGLI_INCR(arc_list->radiusPtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->startAnglePtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->stopAnglePtr.current_ptr, void*, step);
      }
      //
      // record the number of centers of the multi-arcs that are within
      // the model clip volume.
      //
      center_list.num_pts = j;

      if (temp_api_data2.point_data.pt_lists)
        XGLI_FREE(temp_api_data2.point_data.pt_lists);

      if (!center_list.num_pts) {
        //
        // All arc center points are clipped, so free all the malloc'ed
        // memory and return.
        //
        XGLI_FREE(x);
        XGLI_FREE(center_list.pts.flag_f3d);
        XGLI_FREE(radius_list);
        XGLI_FREE(start_angle_list);
        XGLI_FREE(stop_angle_list);
        return;
      }
    } else {
      //
      // Model clipping aren`t enabled, so copy all the radius, start
      // angles, and stop angles from arc_list to the corresponding
      // arrays.
      //
      for (i = 0; i < num_arcs; i++) {
        radius_list[i] = *((float *) (arc_list->radiusPtr.current_ptr));
        start_angle_list[i] = *((float *)
                                (arc_list->startAnglePtr.current_ptr));
        stop_angle_list[i] = *((float *)
                               (arc_list->stopAnglePtr.current_ptr));

        XGLI_INCR(arc_list->startAnglePtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->stopAnglePtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->radiusPtr.current_ptr, void*, step);
      }
    }  

    //
    // Create another PrimData level to store the list of
    // transformed center pts. of the multi-arcs.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    pl = level1->getPointLists();

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    step = pl->geom_ptr.step_size;

    //
    // Malloc an array of floats to save the w components of the
    // transformed center pts.
    //
    if (!(w = (float *)malloc((unsigned int)(pl->current_num_points * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      XGLI_FREE(start_angle_list);
      XGLI_FREE(stop_angle_list);
      return;
    }

    //
    // Transform the center pts. of the multi-arcs from MC to DC.
    //
    for (i = 0; i < pl->current_num_points; i++) {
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
    // Malloc an array of pts. to store the tessellated arc.
    //
    if (!(temp_ptr = (void *)malloc((unsigned int)
                                    ((n_steps + 3) * sizeof(Xgl_pt_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      XGLI_FREE(start_angle_list);
      XGLI_FREE(stop_angle_list);
      XGLI_FREE(w);
      return;
    }

    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    front_attrs = ctx->getSurfFrontAttr3d();

    //
    // From each of the center pts. of the multi-arcs and the corresponding
    // radius, start angle, and stop angle, tessellate an arc in DC.
    // Then transform, clip, and draw the arc.
    //
    for (i = 0, picking_done = 0; i < pl->current_num_points && !picking_done;
         i++) {
      center_x = sp->x;
      center_y = sp->y;
      center_z = sp->z;
      center_w = w[i];

      mr1 = radius_list[i] * center_w;
      mr0 = mr1 * (*matrix)[0][0];
      mr1 = mr1 * (*matrix)[1][1];

      s_angle = start_angle_list[i];
      e_angle = stop_angle_list[i];
      while (s_angle < 0.0) {
        s_angle += TWO_PI;
        e_angle += TWO_PI;
      }
      while (s_angle > TWO_PI) {
        s_angle -= TWO_PI;
        e_angle -= TWO_PI;
      }
      k = (int)(s_angle / d_angle) + 1;
      if ((e_angle - s_angle) > TWO_PI)
        e_angle = s_angle + TWO_PI;
      l = (int)(e_angle / d_angle);
      if (e_angle <= s_angle) l += n_steps;

      //
      // Create a new level to store the tessellated arc.
      //
      pd->saveLevel();
      pd->newLevel(TRUE);
      level2 = pd->getCurrentLevelData();
      pl2 = level2->getPointLists();
      pl2->pt_type = XGL_PT_F3D;
      pl2->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl2->geom_ptr.base_ptr = temp_ptr;


      // 
      // Calculate each tessellate pt., and transform it from DC to MC,
      // and store it in level 2 of the PrimData.
      //

      dp = (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      if (ctx->getArcFillStyle() == XGL_ARC_SECTOR) {
        temp_pt.x = center_x;
        temp_pt.y = center_y;
  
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

      temp_pt.x = center_x + mr0 * cos(s_angle);
      temp_pt.y = center_y + mr1 * sin(s_angle);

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

      if (k <= l) {
        xx = &x[k];
        yy = &x[k + 2 * n_steps];
        l = l - k + 1;
        for (j= 0; j < l; j++, xx++, yy++) {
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
      }

      temp_pt.x = center_x + mr0 * cos(e_angle);
      temp_pt.y = center_y + mr1 * sin(e_angle);
 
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
      pl2->current_num_points = dp - (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      if (ctx->getArcFillStyle() != XGL_ARC_OPEN) {
        pd->newLevel(TRUE);
        level3 = pd->getCurrentLevelData();
        pl3 = pl3_base = level3->getPointLists();
        fl3 = level3->getFacetList();
  
        //
        //  Transform the arc and check the clip status.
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
        //  Draw the arc.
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
      }
      else { // XGL_ARC_OPEN

        //
        //  Set up some constants.
        //
        cpl.current_num_points = 2;
        cpl.pt_type = pl2->pt_type;
    
        //
        //  Set up output list
        //
        pd->newLevel(FALSE);
        level3 = pd->getCurrentLevel();
        if (level3->getNumAllocated())
            pl3 = level3->getPointLists();
        else {
            pl3 = &out_pl;
            level3->setPointLists(pl3);
        }
        pl3->pt_type = pl2->pt_type;
        pl3->geom_ptr.base_ptr = (void*) out_pts;
        pl3->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
        level3->setNumPointLists(1);
        level3->setInitialized(TRUE);
     
        //
        //  Break the point list up into managable pieces.
        //
        pts_left = pl2->current_num_points;
        for (;;) {
            n_pts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);
            pts_left -= n_pts;
            pl2->current_num_points = n_pts;

            do {

                Xgl_usgn32   nproc;

                pl3->pt_type = pl2->pt_type;
                pl3->current_num_points = 0;
                status = transformPline3d(pl2, pl3);
                if (pl3->current_num_points) {
                    if (ctx->getPickEnable()) {
                        if (pickPolyline(pl3, FALSE)) {
                            picking_done = 1;
                            goto done;
                        }
                    } else {
                        if (ctx->getDepthCueMode() !=XGL_DEPTH_CUE_OFF)
                            xgli_swp_depth_cue_ann_points(ctx, itfMgr,
                                                          viewGrpItf, pl3);
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                    }
                }

                if (status == XGLI_CLIPPED) {

                    //
                    //  The line needs clipping.  Move the base ptrs to point
                    //  at the first endpoint.
                    //
                    nproc = n_pts - pl2->current_num_points;
                    XGLI_INCR_BASE(pl2->geom_ptr, nproc);
                    cpl.geom_ptr = pl2->geom_ptr;
                    clipPline(&cpl, pl3);
                    if (pl3->current_num_points) {
                        if (ctx->getPickEnable()) {
                            if (pickPolyline(pl3, FALSE)) {
                                picking_done = 1;
                                goto done;
                            }
                        } else {
                            if (ctx->getDepthCueMode() !=XGL_DEPTH_CUE_OFF)
                                xgli_swp_depth_cue_ann_points(ctx, itfMgr,
                                                              viewGrpItf, pl3);
                            itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                        }
                    }

                    //
                    //  Quit if this was the last segment.
                    //
                    pl2->current_num_points--;
                    n_pts = pl2->current_num_points;

                    if (pl2->current_num_points > 1) {
                        XGLI_INCR_BASE(pl2->geom_ptr, 1);
                    } else
                        status = XGLI_INSIDE;
                }
            } while (status == XGLI_CLIPPED);

            if (pts_left) {
                n_pts--;
                XGLI_INCR_BASE(pl2->geom_ptr, n_pts);
                pts_left++;
            } else
                break;
        }
      }

done:
      pd->restoreLevel();
      sp++;
    }

    //
    // All the arcs have been drawn.  So free all the malloc'ed memory
    // and return.
    //
    XGLI_FREE(x);
    XGLI_FREE(center_list.pts.flag_f3d);
    XGLI_FREE(radius_list);
    XGLI_FREE(start_angle_list);
    XGLI_FREE(stop_angle_list);
    XGLI_FREE(w);
    XGLI_FREE(temp_ptr);
  }
  else { // XGL_MULTIARC_AD3D
    Xgl_pt_flag_d3d *pt_flag_d3d;
    Xgl_pt_flag_f3d temp_pt, *sp;
    Xgl_pt_f3d      *dp;
    float           *radius_list, *start_angle_list, *stop_angle_list;
    float           center_x, center_y, center_z, center_w;
    float           s_angle, e_angle;

    //
    // Malloc an array of points and copy the list of arc centers from
    // arc_list to this array.
    //
    center_list.pt_type = XGL_PT_FLAG_F3D;
    center_list.bbox    = arc_list->bbox;
    center_list.num_pts = num_arcs;
    if (!(center_list.pts.flag_f3d = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_arcs * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      return;
    }

    arc_list->centerPtr.current_ptr = arc_list->centerPtr.base_ptr;
    step = arc_list->centerPtr.step_size;
    for (i = 0; i < num_arcs; i++) {
      pt_flag_d3d = (Xgl_pt_flag_d3d *) (arc_list->centerPtr.current_ptr);
      center_list.pts.flag_f3d[i].x = pt_flag_d3d->x;
      center_list.pts.flag_f3d[i].y = pt_flag_d3d->y;
      center_list.pts.flag_f3d[i].z = pt_flag_d3d->z;
      center_list.pts.flag_f3d[i].flag = pt_flag_d3d->flag;

      XGLI_INCR(arc_list->centerPtr.current_ptr, void*, step);
    }

    pd->setApiData(1, XGL_FACET_NONE, NULL, center_list.bbox, &center_list,
                   (Xgl_facet_list*) NULL);
    api_data = pd->getApiData();

    //
    // malloc several arrays of floats to store the lists of radius,
    // start angles, and stop angles.
    //
    if (!(radius_list = (float *)malloc((unsigned int)
                                        (num_arcs * sizeof(float)))) ||
        !(start_angle_list = (float *)malloc((unsigned int)
                                             (num_arcs * sizeof(float)))) ||
        !(stop_angle_list = (float *)malloc((unsigned int)
                                             (num_arcs * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      if (radius_list) XGLI_FREE(radius_list);
      if (start_angle_list) XGLI_FREE(start_angle_list);
      return;
    }

    arc_list->radiusPtr.current_ptr = arc_list->radiusPtr.base_ptr;
    arc_list->startAnglePtr.current_ptr = arc_list->startAnglePtr.base_ptr;
    arc_list->stopAnglePtr.current_ptr = arc_list->stopAnglePtr.base_ptr;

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

      for (i = 0, j = 0; i < num_arcs; i++) {
        //
        // Model clip the centers of the multi-arcs one by one.
        //
        temp_pt = center_list.pts.flag_f3d[i];
        if (XgliUtModelClipMarker(ctx, viewGrpItf, &temp_api_data1,
                                  &temp_api_data2)) {
          if (temp_api_data2.point_data.pt_lists->num_pts) {
            //
            // If this arc center pt. isn't clipped, then retain it in
            // center_list and do any necessary shifting of the center pt. in
            // the center_list array if needed.
            //
            if (i != j) center_list.pts.flag_f3d[j] = temp_pt;

            //
            // Save the corresponding radius, start angle, and stop angle.
            //
            radius_list[j++] = *((double *)
                                 (arc_list->radiusPtr.current_ptr));
            start_angle_list[j++] = *((double *)
                                      (arc_list->startAnglePtr.current_ptr));
            stop_angle_list[j++] = *((double *)
                                     (arc_list->stopAnglePtr.current_ptr));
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
          XGLI_FREE(start_angle_list);
          XGLI_FREE(stop_angle_list);
          return;
        }
        XGLI_INCR(arc_list->radiusPtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->startAnglePtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->stopAnglePtr.current_ptr, void*, step);
      }
      //
      // record the number of centers of the multi-arcs that are within
      // the model clip volume.
      //
      center_list.num_pts = j;
      if (temp_api_data2.point_data.pt_lists)
        XGLI_FREE(temp_api_data2.point_data.pt_lists);

      if (!center_list.num_pts) {
        //
        // All arc center points are clipped, so free all the malloc'ed
        // memory and return.
        //
        XGLI_FREE(x);
        XGLI_FREE(center_list.pts.flag_f3d);
        XGLI_FREE(radius_list);
        XGLI_FREE(start_angle_list);
        XGLI_FREE(stop_angle_list);
        return;
      }
    } else {
      //
      // Model clipping aren`t enabled, so copy all the radius, start
      // angles, and stop angles from arc_list to the corresponding
      // arrays.
      //
      for (i = 0; i < num_arcs; i++) {
        radius_list[i] = *((double *) (arc_list->radiusPtr.current_ptr));
        start_angle_list[i] = *((double *)
                                (arc_list->startAnglePtr.current_ptr));
        stop_angle_list[i] = *((double *)
                               (arc_list->stopAnglePtr.current_ptr));

        XGLI_INCR(arc_list->startAnglePtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->stopAnglePtr.current_ptr, void*, step);
        XGLI_INCR(arc_list->radiusPtr.current_ptr, void*, step);
      }
    }  

    //
    // Create another PrimData level to store the list of
    // transformed center pts. of the multi-arcs.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    pl = level1->getPointLists();

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    step = pl->geom_ptr.step_size;

    //
    // Malloc an array of floats to save the w components of the
    // transformed center pts.
    //
    if (!(w = (float *)malloc((unsigned int)(pl->current_num_points * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      XGLI_FREE(start_angle_list);
      XGLI_FREE(stop_angle_list);
      return;
    }

    //
    // Transform the center pts. of the multi-arcs from MC to DC.
    //
    for (i = 0; i < pl->current_num_points; i++) {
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
    // Malloc an array of pts. to store the tessellated arc.
    //
    if (!(temp_ptr = (void *)malloc((unsigned int)
                                    ((n_steps + 3) * sizeof(Xgl_pt_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(x);
      XGLI_FREE(center_list.pts.flag_f3d);
      XGLI_FREE(radius_list);
      XGLI_FREE(start_angle_list);
      XGLI_FREE(stop_angle_list);
      XGLI_FREE(w);
      return;
    }

    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    front_attrs = ctx->getSurfFrontAttr3d();

    //
    // From each of the center pts. of the multi-arcs and the corresponding
    // radius, start angle, and stop angle, tessellate an arc in DC.
    // Then transform, clip, and draw the arc.
    //
    for (i = 0, picking_done = 0; i < pl->current_num_points && !picking_done;
         i++) {
      center_x = sp->x;
      center_y = sp->y;
      center_z = sp->z;
      center_w = w[i];

      mr1 = radius_list[i] * center_w;
      mr0 = mr1 * (*matrix)[0][0];
      mr1 = mr1 * (*matrix)[1][1];

      s_angle = start_angle_list[i];
      e_angle = stop_angle_list[i];
      while (s_angle < 0.0) {
        s_angle += TWO_PI;
        e_angle += TWO_PI;
      }
      while (s_angle > TWO_PI) {
        s_angle -= TWO_PI;
        e_angle -= TWO_PI;
      }
      k = (int)(s_angle / d_angle) + 1;
      if ((e_angle - s_angle) > TWO_PI)
        e_angle = s_angle + TWO_PI;
      l = (int)(e_angle / d_angle);
      if (e_angle <= s_angle) l += n_steps;

      // 
      // Create a new level to store the tessellated arc.
      //
      pd->saveLevel();
      pd->newLevel(TRUE);
      level2 = pd->getCurrentLevelData();
      pl2 = level2->getPointLists();
      pl2->pt_type = XGL_PT_F3D;
      pl2->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl2->geom_ptr.base_ptr = temp_ptr;


      //
      // Calculate each tessellate pt., and transform it from DC to MC,
      // and store it in level 2 of the PrimData.
      //

      dp = (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      if (ctx->getArcFillStyle() == XGL_ARC_SECTOR) {
        temp_pt.x = center_x;
        temp_pt.y = center_y;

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

      temp_pt.x = center_x + mr0 * cos(s_angle);
      temp_pt.y = center_y + mr1 * sin(s_angle);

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

      if (k <= l) {
        xx = &x[k];
        yy = &x[k + 2 * n_steps];
        l = l - k + 1;
        for (j= 0; j < l; j++, xx++, yy++) {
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
      }  

      temp_pt.x = center_x + mr0 * cos(e_angle);
      temp_pt.y = center_y + mr1 * sin(e_angle);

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
      pl2->current_num_points = dp - (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      if (ctx->getArcFillStyle() != XGL_ARC_OPEN) {
        pd->newLevel(TRUE);
        level3 = pd->getCurrentLevelData();
        pl3 = pl3_base = level3->getPointLists();
        fl3 = level3->getFacetList();

        //
        //  Transform the arc and check the clip status.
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
        //  Draw the arc.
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
      }  
      else { // XGL_ARC_OPEN

        //
        //  Set up some constants.
        //
        cpl.current_num_points = 2;
        cpl.pt_type = pl2->pt_type;

        //
        //  Set up output list
        //
        pd->newLevel(FALSE);
        level3 = pd->getCurrentLevel();
        if (level3->getNumAllocated())
            pl3 = level3->getPointLists();
        else {
            pl3 = &out_pl;
            level3->setPointLists(pl3);
        }
        pl3->pt_type = pl2->pt_type;
        pl3->geom_ptr.base_ptr = (void*) out_pts;
        pl3->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
        level3->setNumPointLists(1);
        level3->setInitialized(TRUE);

        //
        //  Break the point list up into managable pieces.
        //
        pts_left = pl2->current_num_points;
        for (;;) {
            n_pts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);
            pts_left -= n_pts;
            pl2->current_num_points = n_pts;

            do {

                Xgl_usgn32   nproc;

                pl3->pt_type = pl2->pt_type;
                pl3->current_num_points = 0;
                status = transformPline3d(pl2, pl3);
                if (pl3->current_num_points) {
                    if (ctx->getPickEnable()) {
                        if (pickPolyline(pl3, FALSE)) {
                            picking_done = 1;
                            goto done2;
                        }
                    } else {
                        if (ctx->getDepthCueMode() !=XGL_DEPTH_CUE_OFF)
                            xgli_swp_depth_cue_ann_points(ctx, itfMgr,
                                                          viewGrpItf, pl3);
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                    }
                }

                if (status == XGLI_CLIPPED) {

                    //
                    //  The line needs clipping.  Move the base ptrs to point
                    //  at the first endpoint.
                    //
                    nproc = n_pts - pl2->current_num_points;
                    XGLI_INCR_BASE(pl2->geom_ptr, nproc);
                    cpl.geom_ptr = pl2->geom_ptr;
                    clipPline(&cpl, pl3);
                    if (pl3->current_num_points) {
                        if (ctx->getPickEnable()) {
                            if (pickPolyline(pl3, FALSE)) {
                                picking_done = 1;
                                goto done2;
                            }
                        } else {
                            if (ctx->getDepthCueMode() !=XGL_DEPTH_CUE_OFF) 
                                xgli_swp_depth_cue_ann_points(ctx, itfMgr, 
                                                              viewGrpItf, pl3);
                            itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                        }
                    }

                    //
                    //  Quit if this was the last segment.
                    //
                    pl2->current_num_points--;
                    n_pts = pl2->current_num_points;

                    if (pl2->current_num_points > 1) {
                        XGLI_INCR_BASE(pl2->geom_ptr, 1);
                    } else
                        status = XGLI_INSIDE;
                }
            } while (status == XGLI_CLIPPED);

            if (pts_left) {
                n_pts--;
                XGLI_INCR_BASE(pl2->geom_ptr, n_pts);
                pts_left++;
            } else
                break;
        }
      }  

done2:
      pd->restoreLevel();
      sp++;
    }

    //
    // All the arcs have been drawn.  So free all the malloc'ed memory
    // and return.
    //
    XGLI_FREE(x);
    XGLI_FREE(center_list.pts.flag_f3d);
    XGLI_FREE(radius_list);
    XGLI_FREE(start_angle_list);
    XGLI_FREE(stop_angle_list);
    XGLI_FREE(w);
    XGLI_FREE(temp_ptr);
  }
}


void xgli_swp_depth_cue_ann_points(
    XglContext3d*       ctx,
    XglItfMgr3d*        itfMgr,
    XglViewGrp3dItf*    view_grp,
    Xgli_point_list*    pl)
{
    Xgl_color*          color_in_ptr;
    Xgl_color*          color_out_ptr;
    const  Xgl_color&   lc = ctx->getCurrentStroke()->getColor();
    Xgl_color           temp_color;
    Xgl_pt_f3d*         pts;
    Xgl_usgn32          color_in_step, geom_step;
    Xgl_usgn32          i;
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
