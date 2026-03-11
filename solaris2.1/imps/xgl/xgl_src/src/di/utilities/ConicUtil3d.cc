/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)ConicUtil3d.cc 1.6 92/10/23 SMI"   /* SOURCE   */

//
// 3D circle/arc/ellipses utilities
//

#include <math.h>
#include <malloc.h>
#include "xgli/Utils3d.h"
#include "xgli/SysState.h"
#include "xgli/PrimData.h"
#include "xgli/Transform.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/Context3d.h"
#include "xgli/ConicData3d.h"

#define EPSILON 1e-4
#define TWO_PI  2.0 * M_PI


//
// XgliUtMellaToPline() tesselates the 3D multi-elliptical arcs stored in the
// parameter ell_data. The parameter outPrimData will hold the tesselated
// ellipses.
//
// The returned value of XgliUtMellaToPline() is:
//     1 if elliptical arcs have been successfully tesselated.
//     0 Otherwise.
//
Xgl_sgn32
XgliUtMellaToPline(XglContext3d    *ctx,
                   XglViewGrp3dItf *viewGrpItf,
                   XglConicData3d  *ell_data,
                   XglPrimData     *outPrimData)
{
register Xgl_sgn32              i, j, k, l;
register XglConicList3d         *ell_list;
XglSysState                     *sysState;
Xgl_sgn32                       n_steps, num_ells, step_size;
Xgl_facet_list                  *facet_list;
Xgl_pt_list                     *ells, *ell_pline;
Xgl_normal_facet                *facets, *facet;
Xgl_matrix_f3d                  *matrix, *matrix2;
float                           curve_approx_val, *x, w, d_angle;

  TRACE("XgliUtMellaToPline");

  ell_list = ell_data->getCurrentLevelData();
  if (ell_list->getNumConics() <= 0)
      return 0;

  sysState = ((XglObject*) ctx)->getSysState();

  if (ell_list->conicDataType == XGL_MULTIELLARC_F3D ||
      ell_list->conicDataType == XGL_MULTIELLARC_D3D) {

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
        n_steps = XgliUtVdcEllArcApprox(ctx, viewGrpItf, ell_list);
        break;
  
      case XGL_CURVE_METRIC_WC :
      case XGL_CURVE_CHORDAL_DEVIATION_WC :
        n_steps = XgliUtWcEllArcApprox(ctx, viewGrpItf, ell_list);
        break;
  
      case XGL_CURVE_METRIC_DC :
      case XGL_CURVE_CHORDAL_DEVIATION_DC :
        n_steps = XgliUtDcEllArcApprox(ctx, viewGrpItf, ell_list);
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
  
    num_ells = ell_list->getNumConics();
    if (ell_list->conicDataType == XGL_MULTIELLARC_F3D) {
      register Xgl_pt_flag_f3d        *m, *mlines;
      float    cosine, sine, s_angle, e_angle, r_angle;
  
      //
      // We'll need *some* memory!
      // The maximum number of points per ell is n_step. Chances are that we're
      // gonna use less than this.
      //
      if (!(mlines = new Xgl_pt_flag_f3d [num_ells * (n_steps + 3)])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        return 0;
      }
      if (!(facets = new Xgl_normal_facet [num_ells])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        return 0;
      }
      if (!(ells = new Xgl_pt_list [num_ells])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        return 0;
      }
      if (!(facet_list = new Xgl_facet_list)) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE_ARRAY(ells);
        return 0;
      }
      if (!(x = new float [4 * n_steps])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE_ARRAY(ells);
        XGLI_DELETE(facet_list);
        return 0;
      } 
  
      facet_list->facet_type = XGL_FACET_NORMAL;
      facet_list->num_facets = num_ells;
      facet_list->facets.normal_facets = facets;
  
      //
      // compute unit circle with the correct precision
      //
      d_angle  = TWO_PI / (n_steps - 1);
      XgliUtCalcDoubleCircle(x, n_steps, d_angle);
  
      //
      // Now, for each ell of the multiell primitive,
      // Project the unit ell onto the plane in MC, with the correct radius.
      //
      ell_pline = ells;
      facet      = facets;
      m          = mlines;
      j          = 0;
  
      ell_list->majorAxisPtr.current_ptr = ell_list->majorAxisPtr.base_ptr;
      ell_list->minorAxisPtr.current_ptr = ell_list->minorAxisPtr.base_ptr;
      ell_list->centerPtr.current_ptr = ell_list->centerPtr.base_ptr;
      ell_list->startAnglePtr.current_ptr = ell_list->startAnglePtr.base_ptr;
      ell_list->stopAnglePtr.current_ptr = ell_list->stopAnglePtr.base_ptr;
      ell_list->rotAnglePtr.current_ptr = ell_list->rotAnglePtr.base_ptr;
      ell_list->edgeFlagPtr.current_ptr = ell_list->edgeFlagPtr.base_ptr;
      ell_list->dirVector1Ptr.current_ptr = ell_list->dirVector1Ptr.base_ptr;
      ell_list->dirVector2Ptr.current_ptr = ell_list->dirVector2Ptr.base_ptr;
      ell_list->normVectorPtr.current_ptr = ell_list->normVectorPtr.base_ptr;
      ell_list->dirFlagPtr.current_ptr = ell_list->dirFlagPtr.base_ptr;
      ell_list->normFlagPtr.current_ptr = ell_list->normFlagPtr.base_ptr;
   
      while (num_ells--) {
        Xgl_pt_f3d                *dir;
        Xgl_pt_flag_f3d           center;
        Xgl_usgn32                flag, j_save;
        float                     ux, uy, uz, vx, vy, vz;
        float                     *x_pt, *y_pt, major_axis, minor_axis;
        float                     mac, mas, mic, mis;
   
        ell_pline->pt_type = XGL_PT_FLAG_F3D;
        ell_pline->bbox    = (Xgl_bbox *)0;
        ell_pline->pts.flag_f3d = &m[j];
        j_save = j;
   
        major_axis = *((float *) (ell_list->majorAxisPtr.current_ptr));
        minor_axis = *((float *) (ell_list->minorAxisPtr.current_ptr));
   
        dir = (Xgl_pt_f3d *) (ell_list->dirVector1Ptr.current_ptr);
        ux = dir->x; uy = dir->y; uz = dir->z;
   
        dir = (Xgl_pt_f3d *) (ell_list->dirVector2Ptr.current_ptr);
        vx = dir->x; vy = dir->y; vz = dir->z;
   
        if (!*((Xgl_boolean *) (ell_list->dirFlagPtr.current_ptr))) {
          register float          norm;
  
          if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
            XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
          ux /= norm; uy /= norm; uz /= norm;
          if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
            XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
          vx /= norm; vy /= norm; vz /= norm;
        }  
        if (!*((Xgl_boolean *) (ell_list->normFlagPtr.current_ptr))) {
          facet->normal.x = uy * vz - uz * vy;
          facet->normal.y = ux * vz - uz * vx;
          facet->normal.z = ux * vy - uy * vx;
        } else {
          dir = (Xgl_pt_f3d *) (ell_list->normVectorPtr.current_ptr);
          facet->normal.x = dir->x;
          facet->normal.y = dir->y;
          facet->normal.z = dir->z;
        }  
        center = *((Xgl_pt_flag_f3d *) (ell_list->centerPtr.current_ptr));
        flag = (ctx->getArcFillStyle() != XGL_ARC_OPEN) ?
               *((Xgl_usgn32 *) (ell_list->edgeFlagPtr.current_ptr)) : 1;
        r_angle = *((float *) (ell_list->rotAnglePtr.current_ptr));
        s_angle = *((float *) (ell_list->startAnglePtr.current_ptr));
        e_angle = *((float *) (ell_list->stopAnglePtr.current_ptr));
        while (s_angle < 0.0) {
          s_angle += TWO_PI;
          e_angle += TWO_PI;
        }  
        while (s_angle > TWO_PI) {
          s_angle -= TWO_PI;
          e_angle -= TWO_PI;
        }  
        if ((e_angle - s_angle) > TWO_PI)
            e_angle = s_angle + TWO_PI;
        k = (int) (s_angle / d_angle) + 1;
        l = (int) (e_angle / d_angle);
        if (e_angle <= s_angle)
            l += n_steps;
        if (ctx->getArcFillStyle() == XGL_ARC_SECTOR) {
            m[j].x = center.x;
            m[j].y = center.y;
            m[j].z = center.z;
            m[j].flag = flag;
            j += 1;
        }  
        mac = major_axis * cos(r_angle);
        mas = major_axis * sin(r_angle);
        mic = minor_axis * cos(r_angle);
        mis = minor_axis * sin(r_angle);
        cosine = cos(s_angle) * mac - sin(s_angle) * mis;
        sine = cos(s_angle) * mas + sin(s_angle) * mic;
        m[j].x = center.x + (ux * cosine + vx * sine);
        m[j].y = center.y + (uy * cosine + vy * sine);
        m[j].z = center.z + (uz * cosine + vz * sine);
        m[j].flag = flag;
        j += 1;
        if (k <= l) {
            register float  xx, yy;
  
            x_pt = &x[k];
            y_pt = &x[k + 2 * n_steps];
            l = l - k + 1;
            for (i = 0; i < l; i++, j++, x_pt++, y_pt++) {
                xx = *x_pt * mac - *y_pt * mis;
                yy = *x_pt * mas + *y_pt * mic;
                m[j].x = center.x + (ux * xx + vx * yy);
                m[j].y = center.y + (uy * xx + vy * yy);
                m[j].z = center.z + (uz * xx + vz * yy);
                m[j].flag = flag;
            }
        }    
        cosine = cos(e_angle) * mac - sin(e_angle) * mis;
        sine = cos(e_angle) * mas + sin(e_angle) * mic;
        m[j].x = center.x + (ux * cosine + vx * sine);
        m[j].y = center.y + (uy * cosine + vy * sine);
        m[j].z = center.z + (uz * cosine + vz * sine);
        m[j].flag = flag;
        j += 1;
        ell_pline->num_pts = j - j_save;
  
        facet++;
        ell_pline++;
  
        step_size = sizeof(Xgl_ell_f3d);
        XGLI_INCR(ell_list->majorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->minorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->centerPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->startAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->stopAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->rotAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->edgeFlagPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->dirVector1Ptr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->dirVector2Ptr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->normVectorPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->dirFlagPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->normFlagPtr.current_ptr, void*, step_size);
      }
  
      if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
        outPrimData->setApiData(ell_list->getNumConics(), NULL, NULL,
          ell_list->bbox, ells, (Xgl_facet_list*) NULL);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE(facet_list);
      }
      else {
        outPrimData->setApiData(ell_list->getNumConics(),
          XGL_FACET_FLAG_SHAPE_CONVEX, NULL, ell_list->bbox, ells, facet_list);
      }
  
      XGLI_DELETE_ARRAY(x);
    }
    else { // XGL_MULTIELLARC_D3D
      register Xgl_pt_flag_f3d *m, *mlines;
      double                   cosine, sine, s_angle, e_angle, r_angle;
  
      //
      // We'll need *some* memory!
      // The maximum number of points per ell is n_step. Chances are that we're
      // gonna use less than this.
      //
      if (!(mlines = new Xgl_pt_flag_f3d [num_ells * (n_steps + 3)])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        return 0;
      }
      if (!(facets = new Xgl_normal_facet [num_ells])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        return 0;
      }
      if (!(ells = new Xgl_pt_list [num_ells])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        return 0;
      }
      if (!(facet_list = new Xgl_facet_list)) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE_ARRAY(ells);
        return 0;
      }
      if (!(x = new float [4 * n_steps])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE_ARRAY(ells);
        XGLI_DELETE(facet_list);
        return 0;
      }
  
      facet_list->facet_type = XGL_FACET_NORMAL;
      facet_list->num_facets = num_ells;
      facet_list->facets.normal_facets = facets;
  
      //
      // compute unit circle with the correct precision
      //
      d_angle  = TWO_PI / (n_steps - 1);
      XgliUtCalcDoubleCircle(x, n_steps, d_angle);
  
      //
      // Now, for each ell of the multiell primitive,
      // Project the unit ell onto the plane in MC, with the correct radius.
      //
      ell_pline = ells;
      facet      = facets;
      m          = mlines;
      j          = 0;
  
      ell_list->majorAxisPtr.current_ptr = ell_list->majorAxisPtr.base_ptr;
      ell_list->minorAxisPtr.current_ptr = ell_list->minorAxisPtr.base_ptr;
      ell_list->centerPtr.current_ptr = ell_list->centerPtr.base_ptr;
      ell_list->startAnglePtr.current_ptr = ell_list->startAnglePtr.base_ptr;
      ell_list->stopAnglePtr.current_ptr = ell_list->stopAnglePtr.base_ptr;
      ell_list->rotAnglePtr.current_ptr = ell_list->rotAnglePtr.base_ptr;
      ell_list->edgeFlagPtr.current_ptr = ell_list->edgeFlagPtr.base_ptr;
      ell_list->dirVector1Ptr.current_ptr = ell_list->dirVector1Ptr.base_ptr;
      ell_list->dirVector2Ptr.current_ptr = ell_list->dirVector2Ptr.base_ptr;
      ell_list->normVectorPtr.current_ptr = ell_list->normVectorPtr.base_ptr;
      ell_list->dirFlagPtr.current_ptr = ell_list->dirFlagPtr.base_ptr;
      ell_list->normFlagPtr.current_ptr = ell_list->normFlagPtr.base_ptr;
  
      while (num_ells--) {
        Xgl_pt_d3d                *dir;
        Xgl_pt_flag_d3d           center;
        Xgl_usgn32                flag, j_save;
        float                     ux, uy, uz, vx, vy, vz;
        float                     *x_pt, *y_pt;
        double                    major_axis, minor_axis, mac, mas, mic, mis;
  
        ell_pline->pt_type = XGL_PT_FLAG_F3D;
        ell_pline->bbox    = (Xgl_bbox *)0;
        ell_pline->pts.flag_f3d = &m[j];
        j_save = j;
  
        major_axis = *((double *) (ell_list->majorAxisPtr.current_ptr));
        minor_axis = *((double *) (ell_list->minorAxisPtr.current_ptr));
  
        dir = (Xgl_pt_d3d *) (ell_list->dirVector1Ptr.current_ptr);
        ux = dir->x; uy = dir->y; uz = dir->z;
  
        dir = (Xgl_pt_d3d *) (ell_list->dirVector2Ptr.current_ptr);
        vx = dir->x; vy = dir->y; vz = dir->z;
  
        if (!*((Xgl_boolean *) (ell_list->dirFlagPtr.current_ptr))) {
          register float          norm;
  
          if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
            XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
          ux /= norm; uy /= norm; uz /= norm;
          if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
            XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
          vx /= norm; vy /= norm; vz /= norm;
        }  
        if (!*((Xgl_boolean *) (ell_list->normFlagPtr.current_ptr))) {
          facet->normal.x = uy * vz - uz * vy;
          facet->normal.y = ux * vz - uz * vx;
          facet->normal.z = ux * vy - uy * vx;
        } else {
          dir = (Xgl_pt_d3d *) (ell_list->normVectorPtr.current_ptr);
          facet->normal.x = dir->x;
          facet->normal.y = dir->y;
          facet->normal.z = dir->z;
        }  
        center = *((Xgl_pt_flag_d3d *) (ell_list->centerPtr.current_ptr));
        flag = (ctx->getArcFillStyle() != XGL_ARC_OPEN) ?
               *((Xgl_usgn32 *) (ell_list->edgeFlagPtr.current_ptr)) : 1;
        r_angle = *((double *) (ell_list->rotAnglePtr.current_ptr));
        s_angle = *((double *) (ell_list->startAnglePtr.current_ptr));
        e_angle = *((double *) (ell_list->stopAnglePtr.current_ptr));
        while (s_angle < 0.0) {
          s_angle += TWO_PI;
          e_angle += TWO_PI;
        }  
        while (s_angle > TWO_PI) {
          s_angle -= TWO_PI;
          e_angle -= TWO_PI;
        }  
        if ((e_angle - s_angle) > TWO_PI)
            e_angle = s_angle + TWO_PI;
        k = (int) (s_angle / d_angle) + 1;
        l = (int) (e_angle / d_angle);
        if (e_angle <= s_angle)
            l += n_steps;
        if (ctx->getArcFillStyle() == XGL_ARC_SECTOR) {
            m[j].x = center.x;
            m[j].y = center.y;
            m[j].z = center.z;
            m[j].flag = flag;
            j += 1;
        }
        mac = major_axis * cos(r_angle);
        mas = major_axis * sin(r_angle);
        mic = minor_axis * cos(r_angle);
        mis = minor_axis * sin(r_angle);
        cosine = cos(s_angle) * mac - sin(s_angle) * mis;
        sine = cos(s_angle) * mas + sin(s_angle) * mic;
        m[j].x = center.x + (ux * cosine + vx * sine);
        m[j].y = center.y + (uy * cosine + vy * sine);
        m[j].z = center.z + (uz * cosine + vz * sine);
        m[j].flag = flag;
        j += 1;
        if (k <= l) {
            register double  xx, yy;
  
            x_pt = &x[k];
            y_pt = &x[k + 2 * n_steps];
            l = l - k + 1;
            for (i = 0; i < l; i++, j++, x_pt++, y_pt++) {
                xx = *x_pt * mac - *y_pt * mis;
                yy = *x_pt * mas + *y_pt * mic;
                m[j].x = center.x + (ux * xx + vx * yy);
                m[j].y = center.y + (uy * xx + vy * yy);
                m[j].z = center.z + (uz * xx + vz * yy);
                m[j].flag = flag;
            }
        }    
        cosine = cos(e_angle) * mac - sin(e_angle) * mis;
        sine = cos(e_angle) * mas + sin(e_angle) * mic;
        m[j].x = center.x + (ux * cosine + vx * sine);
        m[j].y = center.y + (uy * cosine + vy * sine);
        m[j].z = center.z + (uz * cosine + vz * sine);
        m[j].flag = flag;
        j += 1;
        ell_pline->num_pts = j - j_save;
  
        facet++;
        ell_pline++;
  
        step_size = sizeof(Xgl_ell_d3d);
        XGLI_INCR(ell_list->majorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->minorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->centerPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->startAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->stopAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->rotAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->edgeFlagPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->dirVector1Ptr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->dirVector2Ptr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->normVectorPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->dirFlagPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->normFlagPtr.current_ptr, void*, step_size);
      }
  
      if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
        outPrimData->setApiData(ell_list->getNumConics(), NULL, NULL,
          ell_list->bbox, ells, (Xgl_facet_list*) NULL);
        XGLI_DELETE_ARRAY(facets); 
        XGLI_DELETE(facet_list);
      }  
      else {
        outPrimData->setApiData(ell_list->getNumConics(),
          XGL_FACET_FLAG_SHAPE_CONVEX, NULL, ell_list->bbox, ells, facet_list);      }  

      XGLI_DELETE_ARRAY(x);
    }
  }
  else { // XGL_MULTIELLARC_AF3D or XGL_MULTIELLARC_AD3D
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
        n_steps = XgliUtAnnEllArcApprox(ctx, ell_list);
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

    num_ells = ell_list->getNumConics();

    if (ell_list->conicDataType == XGL_MULTIELLARC_AF3D) {
      register Xgl_pt_flag_f3d        *m, *mlines;
      Xgl_pt_flag_f3d                 temp_pt;
      float                           s_angle, e_angle, r_angle;

      // 
      // We'll need *some* memory!
      // The maximum number of points per ell is n_step. Chances are that we're
      // gonna use less than this.
      //
      if (!(mlines = new Xgl_pt_flag_f3d [num_ells * (n_steps + 3)]) ||
          !(facets = new Xgl_normal_facet [num_ells]) ||
          !(ells = new Xgl_pt_list [num_ells]) ||
          !(facet_list = new Xgl_facet_list) ||
          !(x = new float [4 * n_steps])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE_ARRAY(ells);
        XGLI_DELETE(facet_list);
        return 0;
      }
  
      facet_list->facet_type = XGL_FACET_NORMAL;
      facet_list->num_facets = num_ells;
      facet_list->facets.normal_facets = facets;
 
      // 
      // compute unit circle with the correct precision
      // 
      d_angle  = TWO_PI / (n_steps - 1);
      XgliUtCalcDoubleCircle(x, n_steps, d_angle);
 
      ell_pline = ells;
      facet      = facets;
      m          = mlines;
      j          = 0;
 
      ell_list->majorAxisPtr.current_ptr = ell_list->majorAxisPtr.base_ptr;
      ell_list->minorAxisPtr.current_ptr = ell_list->minorAxisPtr.base_ptr;
      ell_list->centerPtr.current_ptr = ell_list->centerPtr.base_ptr;
      ell_list->startAnglePtr.current_ptr = ell_list->startAnglePtr.base_ptr;
      ell_list->stopAnglePtr.current_ptr = ell_list->stopAnglePtr.base_ptr;
      ell_list->rotAnglePtr.current_ptr = ell_list->rotAnglePtr.base_ptr;
      ell_list->edgeFlagPtr.current_ptr = ell_list->edgeFlagPtr.base_ptr;

      while (num_ells--) {
        Xgl_pt_flag_f3d           center;
        Xgl_usgn32                flag, j_save;
        float                     *xx, *yy, major_axis, minor_axis;
        float                     mac, mas, mic, mis;

        ell_pline->pt_type = XGL_PT_FLAG_F3D;
        ell_pline->bbox    = (Xgl_bbox *)0;
        ell_pline->pts.flag_f3d = &m[j];
        j_save = j;

        major_axis = *((float *) (ell_list->majorAxisPtr.current_ptr));
        minor_axis = *((float *) (ell_list->minorAxisPtr.current_ptr));

        facet->normal.x = 0.0;
        facet->normal.y = 0.0;

        if (ctx->getVdcOrientation() == XGL_Y_DOWN_Z_AWAY)
          facet->normal.z = -1.0;
        else
          facet->normal.z = 1.0;

        center = *((Xgl_pt_flag_f3d *) (ell_list->centerPtr.current_ptr));
        flag = (ctx->getArcFillStyle() != XGL_ARC_OPEN) ?
               *((Xgl_usgn32 *) (ell_list->edgeFlagPtr.current_ptr)) : 1;
        r_angle = *((float *) (ell_list->rotAnglePtr.current_ptr));
        s_angle = *((float *) (ell_list->startAnglePtr.current_ptr));
        e_angle = *((float *) (ell_list->stopAnglePtr.current_ptr));

        //
        // Transform the center pt. from MC to DC.
        //
        matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
        temp_pt = center;

        center.x = temp_pt.x * (*matrix)[0][0] +
                   temp_pt.y * (*matrix)[1][0] +
                   temp_pt.z * (*matrix)[2][0] + (*matrix)[3][0];

        center.y = temp_pt.x * (*matrix)[0][1] + 
                   temp_pt.y * (*matrix)[1][1] +
                   temp_pt.z * (*matrix)[2][1] + (*matrix)[3][1];

        center.z = temp_pt.x * (*matrix)[0][2] + 
                   temp_pt.y * (*matrix)[1][2] +
                   temp_pt.z * (*matrix)[2][2] + (*matrix)[3][2]; 

        w        = temp_pt.x * (*matrix)[0][3] +  
                   temp_pt.y * (*matrix)[1][3] + 
                   temp_pt.z * (*matrix)[2][3] + (*matrix)[3][3];

        //
        // Tessallate the arc in DC,
        // and transform the tessallated arc from DC to MC,
        // and store the tessallated arc in the array m[].
        //

        matrix = (Xgl_matrix_f3d *) viewGrpItf->getVdcToDc()->getMatrix();
        matrix2 = (Xgl_matrix_f3d *) viewGrpItf->getDcToMc()->getMatrix();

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
          m[j].x = center.x * (*matrix2)[0][0] +
                   center.y * (*matrix2)[1][0] +
                   center.z * (*matrix2)[2][0] +
                   w        * (*matrix2)[3][0];

          m[j].y = center.x * (*matrix2)[0][1] +
                   center.y * (*matrix2)[1][1] +
                   center.z * (*matrix2)[2][1] +
                   w        * (*matrix2)[3][1];

          m[j].z = center.x * (*matrix2)[0][2] +
                   center.y * (*matrix2)[1][2] +
                   center.z * (*matrix2)[2][2] +
                   w        * (*matrix2)[3][2];

          m[j].flag = flag;
          j += 1;
        }
  
        mic = major_axis * w * (*matrix)[0][0];
        mis = minor_axis * w * (*matrix)[1][1];
        mac = mic * cos(r_angle);
        mas = mic * sin(r_angle);
        mic = mis * cos(r_angle);
        mis = mis * sin(r_angle);
  
        temp_pt.x = center.x + mac * cos(s_angle) - mis * sin(s_angle);
        temp_pt.y = center.y + mas * cos(s_angle) + mic * sin(s_angle);
  
        m[j].x = temp_pt.x * (*matrix2)[0][0] +
                 temp_pt.y * (*matrix2)[1][0] +
                 center.z  * (*matrix2)[2][0] +
                 w         * (*matrix2)[3][0];

        m[j].y = temp_pt.x * (*matrix2)[0][1] +
                 temp_pt.y * (*matrix2)[1][1] +
                 center.z  * (*matrix2)[2][1] +
                 w         * (*matrix2)[3][1];

        m[j].z = temp_pt.x * (*matrix2)[0][2] +
                 temp_pt.y * (*matrix2)[1][2] +
                 center.z  * (*matrix2)[2][2] +
                 w         * (*matrix2)[3][2];
  
        m[j].flag = flag;
        j += 1;
  
        if (k <= l) {
          xx = &x[k];
          yy = &x[k + 2 * n_steps];
          l = l - k + 1;
          for (i= 0; i < l; i++, xx++, yy++) {
            temp_pt.x = center.x + *xx * mac - *yy * mis;
            temp_pt.y = center.y + *xx * mas + *yy * mic;

            m[j].x = temp_pt.x * (*matrix2)[0][0] +
                     temp_pt.y * (*matrix2)[1][0] +
                     center.z  * (*matrix2)[2][0] +
                     w         * (*matrix2)[3][0];
    
            m[j].y = temp_pt.x * (*matrix2)[0][1] +
                     temp_pt.y * (*matrix2)[1][1] +
                     center.z  * (*matrix2)[2][1] +
                     w         * (*matrix2)[3][1];
    
            m[j].z = temp_pt.x * (*matrix2)[0][2] +
                     temp_pt.y * (*matrix2)[1][2] +
                     center.z  * (*matrix2)[2][2] +
                     w         * (*matrix2)[3][2];
    
            m[j].flag = flag;
            j += 1;
          }
        }  
  
        temp_pt.x = center.x + mac * cos(e_angle) - mis * sin(e_angle);
        temp_pt.y = center.y + mas * cos(e_angle) + mic * sin(e_angle);

        m[j].x = temp_pt.x * (*matrix2)[0][0] +
                 temp_pt.y * (*matrix2)[1][0] +
                 center.z  * (*matrix2)[2][0] +
                 w         * (*matrix2)[3][0];

        m[j].y = temp_pt.x * (*matrix2)[0][1] +
                 temp_pt.y * (*matrix2)[1][1] +
                 center.z  * (*matrix2)[2][1] +
                 w         * (*matrix2)[3][1];

        m[j].z = temp_pt.x * (*matrix2)[0][2] +
                 temp_pt.y * (*matrix2)[1][2] +
                 center.z  * (*matrix2)[2][2] +
                 w         * (*matrix2)[3][2];

        m[j].flag = flag;
        j += 1;
        ell_pline->num_pts = j - j_save;
 
        facet++;
        ell_pline++;
 
        step_size = sizeof(Xgl_ell_af3d);
        XGLI_INCR(ell_list->majorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->minorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->centerPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->startAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->stopAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->rotAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->edgeFlagPtr.current_ptr, void*, step_size);
      }  
 
      if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
        outPrimData->setApiData(ell_list->getNumConics(), NULL, NULL,
          ell_list->bbox, ells, (Xgl_facet_list*) NULL);
        XGLI_DELETE_ARRAY(facets); 
        XGLI_DELETE(facet_list);
      }
      else {
        outPrimData->setApiData(ell_list->getNumConics(),
          XGL_FACET_FLAG_SHAPE_CONVEX, NULL, ell_list->bbox, ells, facet_list);
      }
 
      XGLI_DELETE_ARRAY(x);
    }
    else { // XGL_MULTIELLARC_AD3D
      register Xgl_pt_flag_f3d        *m, *mlines;
      Xgl_pt_flag_d3d                 temp_pt;
      double                          s_angle, e_angle, r_angle;

      // 
      // We'll need *some* memory!
      // The maximum number of points per ell is n_step. Chances are that we're
      // gonna use less than this.
      // 
      if (!(mlines = new Xgl_pt_flag_f3d [num_ells * (n_steps + 3)]) ||
          !(facets = new Xgl_normal_facet [num_ells]) ||
          !(ells = new Xgl_pt_list [num_ells]) ||
          !(facet_list = new Xgl_facet_list) ||
          !(x = new float [4 * n_steps])) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        XGLI_DELETE_ARRAY(mlines);
        XGLI_DELETE_ARRAY(facets);
        XGLI_DELETE_ARRAY(ells);
        XGLI_DELETE(facet_list);
        return 0;
      }  

      facet_list->facet_type = XGL_FACET_NORMAL;
      facet_list->num_facets = num_ells;
      facet_list->facets.normal_facets = facets;

      // 
      // compute unit circle with the correct precision
      // 
      d_angle  = TWO_PI / (n_steps - 1);
      XgliUtCalcDoubleCircle(x, n_steps, d_angle);

      ell_pline = ells;
      facet      = facets;
      m          = mlines;
      j          = 0;

      ell_list->majorAxisPtr.current_ptr = ell_list->majorAxisPtr.base_ptr;
      ell_list->minorAxisPtr.current_ptr = ell_list->minorAxisPtr.base_ptr;
      ell_list->centerPtr.current_ptr = ell_list->centerPtr.base_ptr;
      ell_list->startAnglePtr.current_ptr = ell_list->startAnglePtr.base_ptr;
      ell_list->stopAnglePtr.current_ptr = ell_list->stopAnglePtr.base_ptr;
      ell_list->rotAnglePtr.current_ptr = ell_list->rotAnglePtr.base_ptr;
      ell_list->edgeFlagPtr.current_ptr = ell_list->edgeFlagPtr.base_ptr;

      while (num_ells--) {
        Xgl_pt_flag_d3d           center;
        Xgl_usgn32                flag, j_save;
        float                     *xx, *yy;
        double                    major_axis, minor_axis, mac, mas, mic, mis;

        ell_pline->pt_type = XGL_PT_FLAG_F3D;
        ell_pline->bbox    = (Xgl_bbox *)0;
        ell_pline->pts.flag_f3d = &m[j];
        j_save = j;

        major_axis = *((double *) (ell_list->majorAxisPtr.current_ptr));
        minor_axis = *((double *) (ell_list->minorAxisPtr.current_ptr));

        facet->normal.x = 0.0;
        facet->normal.y = 0.0;

        if (ctx->getVdcOrientation() == XGL_Y_DOWN_Z_AWAY)
          facet->normal.z = -1.0;
        else
          facet->normal.z = 1.0;

        center = *((Xgl_pt_flag_d3d *) (ell_list->centerPtr.current_ptr));
        flag = (ctx->getArcFillStyle() != XGL_ARC_OPEN) ?
               *((Xgl_usgn32 *) (ell_list->edgeFlagPtr.current_ptr)) : 1;
        r_angle = *((double *) (ell_list->rotAnglePtr.current_ptr));
        s_angle = *((double *) (ell_list->startAnglePtr.current_ptr));
        e_angle = *((double *) (ell_list->stopAnglePtr.current_ptr));

        //
        // Transform the center pt. from MC to DC.
        //
        matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
        temp_pt = center;

        center.x = temp_pt.x * (*matrix)[0][0] +
                   temp_pt.y * (*matrix)[1][0] +
                   temp_pt.z * (*matrix)[2][0] + (*matrix)[3][0];

        center.y = temp_pt.x * (*matrix)[0][1] +
                   temp_pt.y * (*matrix)[1][1] +
                   temp_pt.z * (*matrix)[2][1] + (*matrix)[3][1];

        center.z = temp_pt.x * (*matrix)[0][2] +
                   temp_pt.y * (*matrix)[1][2] +
                   temp_pt.z * (*matrix)[2][2] + (*matrix)[3][2];

        w        = temp_pt.x * (*matrix)[0][3] +
                   temp_pt.y * (*matrix)[1][3] +
                   temp_pt.z * (*matrix)[2][3] + (*matrix)[3][3];

        //
        // Tessallate the arc in DC,
        // and transform the tessallated arc from DC to MC,
        // and store the tessallated arc in the array m[].
        //

        matrix = (Xgl_matrix_f3d *) viewGrpItf->getVdcToDc()->getMatrix();
        matrix2 = (Xgl_matrix_f3d *) viewGrpItf->getDcToMc()->getMatrix();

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
          m[j].x = center.x * (*matrix2)[0][0] +
                   center.y * (*matrix2)[1][0] +
                   center.z * (*matrix2)[2][0] +
                   w        * (*matrix2)[3][0];

          m[j].y = center.x * (*matrix2)[0][1] +
                   center.y * (*matrix2)[1][1] +
                   center.z * (*matrix2)[2][1] +
                   w        * (*matrix2)[3][1];

          m[j].z = center.x * (*matrix2)[0][2] +
                   center.y * (*matrix2)[1][2] +
                   center.z * (*matrix2)[2][2] +
                   w        * (*matrix2)[3][2];

          m[j].flag = flag;
          j += 1;
        }

        mic = major_axis * w * (*matrix)[0][0];
        mis = minor_axis * w * (*matrix)[1][1];
        mac = mic * cos(r_angle);
        mas = mic * sin(r_angle);
        mic = mis * cos(r_angle);
        mis = mis * sin(r_angle);

        temp_pt.x = center.x + mac * cos(s_angle) - mis * sin(s_angle);
        temp_pt.y = center.y + mas * cos(s_angle) + mic * sin(s_angle);

        m[j].x = temp_pt.x * (*matrix2)[0][0] +
                 temp_pt.y * (*matrix2)[1][0] +
                 center.z  * (*matrix2)[2][0] +
                 w         * (*matrix2)[3][0];

        m[j].y = temp_pt.x * (*matrix2)[0][1] +
                 temp_pt.y * (*matrix2)[1][1] +
                 center.z  * (*matrix2)[2][1] +
                 w         * (*matrix2)[3][1];

        m[j].z = temp_pt.x * (*matrix2)[0][2] +
                 temp_pt.y * (*matrix2)[1][2] +
                 center.z  * (*matrix2)[2][2] +
                 w         * (*matrix2)[3][2];

        m[j].flag = flag;
        j += 1;

        if (k <= l) {
          xx = &x[k];
          yy = &x[k + 2 * n_steps];
          l = l - k + 1;
          for (i= 0; i < l; i++, xx++, yy++) {
            temp_pt.x = center.x + *xx * mac - *yy * mis;
            temp_pt.y = center.y + *xx * mas + *yy * mic;

            m[j].x = temp_pt.x * (*matrix2)[0][0] +
                     temp_pt.y * (*matrix2)[1][0] +
                     center.z  * (*matrix2)[2][0] +
                     w         * (*matrix2)[3][0];

            m[j].y = temp_pt.x * (*matrix2)[0][1] +
                     temp_pt.y * (*matrix2)[1][1] +
                     center.z  * (*matrix2)[2][1] +
                     w         * (*matrix2)[3][1];

            m[j].z = temp_pt.x * (*matrix2)[0][2] +
                     temp_pt.y * (*matrix2)[1][2] +
                     center.z  * (*matrix2)[2][2] +
                     w         * (*matrix2)[3][2];

            m[j].flag = flag;
            j += 1;
          }
        }

        temp_pt.x = center.x + mac * cos(e_angle) - mis * sin(e_angle);
        temp_pt.y = center.y + mas * cos(e_angle) + mic * sin(e_angle);

        m[j].x = temp_pt.x * (*matrix2)[0][0] +
                 temp_pt.y * (*matrix2)[1][0] +
                 center.z  * (*matrix2)[2][0] +
                 w         * (*matrix2)[3][0];

        m[j].y = temp_pt.x * (*matrix2)[0][1] +
                 temp_pt.y * (*matrix2)[1][1] +
                 center.z  * (*matrix2)[2][1] +
                 w         * (*matrix2)[3][1];

        m[j].z = temp_pt.x * (*matrix2)[0][2] +
                 temp_pt.y * (*matrix2)[1][2] +
                 center.z  * (*matrix2)[2][2] +
                 w         * (*matrix2)[3][2];

        m[j].flag = flag;
        j += 1;
        ell_pline->num_pts = j - j_save;

        facet++;
        ell_pline++;

        step_size = sizeof(Xgl_ell_ad3d);
        XGLI_INCR(ell_list->majorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->minorAxisPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->centerPtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->startAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->stopAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->rotAnglePtr.current_ptr, void*, step_size);
        XGLI_INCR(ell_list->edgeFlagPtr.current_ptr, void*, step_size);
      }  

      if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
        outPrimData->setApiData(ell_list->getNumConics(), NULL, NULL,
          ell_list->bbox, ells, (Xgl_facet_list*) NULL);
        XGLI_DELETE_ARRAY(facets); 
        XGLI_DELETE(facet_list);
      }  
      else {
        outPrimData->setApiData(ell_list->getNumConics(),
          XGL_FACET_FLAG_SHAPE_CONVEX, NULL, ell_list->bbox, ells, facet_list);
      }  

      XGLI_DELETE_ARRAY(x);
    }
  }
  return 1;
}


//
// Compute a circle accordingly to a given precision.
//
void
XgliUtCalcSingleCircle(register float *mem, register Xgl_sgn32 n_steps)
{
register Xgl_sgn32	i, j;
register float		d_angle, cosine, sine;

  d_angle  = TWO_PI / (n_steps - 1);
  cosine = cos(d_angle);
  sine   = sin(d_angle);

  //
  // compute unit circle with the correct precision
  //
  mem[0]       = 1.0;
  mem[n_steps] = 0.0;
  for (i = 1, j = 0; i < n_steps; i++, j++) {
    mem[i]           = mem[j] * cosine - mem[j + n_steps] * sine;
    mem[i + n_steps] = mem[j] * sine + mem[j + n_steps] * cosine;
  }
}


//
// Compute a circle accordingly to a given precision. 
// 
void
XgliUtCalcDoubleCircle(register float     *mem,
                       register Xgl_sgn32 n_steps, 
                       register float	  d_angle) 
{ 
register Xgl_sgn32	i, j, k; 
register float		cosine, sine; 
 
  cosine = cos(d_angle); 
  sine   = sin(d_angle); 

  //     
  // compute unit circle with the correct precision 
  // 
  mem[0]           = mem[n_steps]     = 1.0;
  mem[2 * n_steps] = mem[3 * n_steps] = 0.0;
  for (i = 1, j = 0, k = 2 * n_steps + 1; i < n_steps; i++, j++, k++) {
    mem[i] = mem[i + n_steps] = mem[j] * cosine - mem[k - 1] * sine;
    mem[k] = mem[k + n_steps] = mem[j] * sine + mem[k - 1] * cosine;
  }
}


//
// The goal of this function is to evaluate the numbers of steps (or points)
// that have to be used in order to generate a "nice" circle. By nice, we
// mean a circle that corresponds to the approximation criteria of the
// application.
// In this case, the application asked for an approximation criteria that 
// specifies a maximum distance "dist" between two points in VDC.
// The number of points for 1 circle of radius R in VDC is:
//    n_steps = 2 * PI * R / dist
//
// For several circles, we want:
//    n_steps = max(i)[2 * PI * R(i) / dist]
//
// R(i) is expressed in MC, not VDC. We have to transform the radius to VDC
// first and because VDC is parallel to DC, we only take into account the x
// and y coordinates of the transformed radius. Also, instead of transforming
// to VDC all the radii of the circles, it's simpler to transform dist back
// to MC.
// So finally:
//    n_steps = max(i)(R(i) * [2 * PI / (min(c)dist(c))]
//
// with (c) dependent on x/y, and (i) on the number of circles of the multi
// primitive.
//
//
// Ellipses case:
//
// The same principles are used. We consider max(major, minor) instead of the
// radius.
//
//
Xgl_sgn32
XgliUtVdcCircleApprox(XglContext3d   *ctx,
                      XglViewGrp3dItf *viewGrpItf,
                      XglConicList3d *circle_list)
{
register Xgl_sgn32	n_steps, num_circles, i;
register float		m0, m1, dist, two_pi_on_dist;
register Xgli_pointer   *radius_ptr;


  //
  // Get the MC_to_VDC matrix.
  // 
  XglTransform *mcToVdc = (XglTransform *) viewGrpItf->getMcToVdc();
  const Xgli_matrix_f4x4 *matrix = (const Xgli_matrix_f4x4 *) mcToVdc->getMatrix();

  //
  // We are only interesetd in matrix[0][0], and matrix[1][1]
  //
  m0 = (*matrix)[0][0];
  m1 = (*matrix)[1][1];

  if (m0 < 0.0) m0 = -m0;
  if (m1 < 0.0) m1 = -m1;
  if (m0 > m1) {
    dist = ctx->getNurbsCurveApproxValue() / m1;
  } else {
    dist = ctx->getNurbsCurveApproxValue() / m0;
  }

  //
  // Now that we have the distance criteria in MC, check on the number of
  // circles.
  //
  num_circles = circle_list->getNumConics();
  radius_ptr = &(circle_list->radiusPtr);
  radius_ptr->current_ptr = radius_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (circle_list->conicDataType == XGL_MULTICIRCLE_F3D) {
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((float *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  } else { // XGL_MULTICIRCLE_D3D
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((double *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  }

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}

Xgl_sgn32
XgliUtVdcEllArcApprox(XglContext3d   *ctx,
                      XglViewGrp3dItf *viewGrpItf,
                      XglConicList3d *ell_list)
{
register Xgl_sgn32	n_steps, num_ells, i;
register float		m0, m1, dist, two_pi_on_dist;
register Xgli_pointer *major_axis_ptr;


  //
  // Get the MC_to_VDC matrix.
  //
  XglTransform *mcToVdc = (XglTransform *) viewGrpItf->getMcToVdc();
  const Xgli_matrix_f4x4 *matrix = (const Xgli_matrix_f4x4 *) mcToVdc->getMatrix();
 
  //
  // We are only interesetd in matrix[0][0], and matrix[1][1]
  //
  m0 = (*matrix)[0][0];
  m1 = (*matrix)[1][1];
 
  if (m0 < 0.0) m0 = -m0;
  if (m1 < 0.0) m1 = -m1;
  if (m0 > m1) {
    dist = ctx->getNurbsCurveApproxValue() / m1;
  } else {
    dist = ctx->getNurbsCurveApproxValue() / m0;
  }
    
  //
  // Now that we have the distance criteria in MC, check on the number of
  // ells.
  //
  num_ells = ell_list->getNumConics();
  major_axis_ptr = &(ell_list->majorAxisPtr);
  major_axis_ptr->current_ptr = major_axis_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (ell_list->conicDataType == XGL_MULTIELLARC_F3D) {
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((float *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i; 
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  } else { // XGL_MULTIELLARC_D3D
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((double *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  }

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}


//
// The goal of this function is to evaluate the numbers of steps (or points)
// that have to be used in order to generate a "nice" circle. By nice, we
// mean a circle that corresponds to the approximation criteria of the
// application.
// In this case, the application asked for an approximation criteria that
// specifies a maximum distance "dist" between two points in DC.
// The number of points for 1 circle of radius R in DC is:
//    n_steps = 2 * PI * R / dist
//
// For several circles, we want:
//    n_steps = max(i)[2 * PI * R(i) / dist]
//
// R(i) is expressed in MC, not DC. We have to transform the radius to DC
// first and we only take into account the x and y coordinates of the
// transformed radius. Also, instead of transforming to DC all the radii of
// the circles, it's simpler to transform dist back to MC.
// So finally:
//    n_steps = max(i)(R(i) * [2 * PI / (min(c)dist(c))]
//
// with (c) dependent on x/y, and (i) on the number of circles of the multi
// primitive.
//
//
// Ellipses case:
//
// The same principles are used. We consider max(major, minor) instead of the
// radius.
//
//
Xgl_sgn32
XgliUtDcCircleApprox(XglContext3d   *ctx,
                     XglViewGrp3dItf *viewGrpItf,
                     XglConicList3d *circle_list)
{
register Xgl_sgn32      n_steps, num_circles, i;
register float          m0, m1, dist, two_pi_on_dist;
register Xgli_pointer   *radius_ptr;


  //
  // Get the MC_to_DC matrix.
  //
  XglTransform *mcToDc = (XglTransform *) viewGrpItf->getMcToDc();
  const Xgli_matrix_f4x4 *matrix = (const Xgli_matrix_f4x4 *) mcToDc->getMatrix();

  //
  // We are only interesetd in matrix[0][0], and matrix[1][1]
  //
  m0 = (*matrix)[0][0];
  m1 = (*matrix)[1][1];

  if (m0 < 0.0) m0 = -m0;
  if (m1 < 0.0) m1 = -m1;
  if (m0 > m1) {
    dist = ctx->getNurbsCurveApproxValue() / m1;
  } else {
    dist = ctx->getNurbsCurveApproxValue() / m0;
  }

  //
  // Now that we have the distance criteria in MC, check on the number of
  // circles.
  //
  num_circles = circle_list->getNumConics();
  radius_ptr = &(circle_list->radiusPtr);
  radius_ptr->current_ptr = radius_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (circle_list->conicDataType == XGL_MULTICIRCLE_F3D) {
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((float *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  } else { // XGL_MULTICIRCLE_D3D
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((double *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  }  

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}

Xgl_sgn32
XgliUtDcEllArcApprox(XglContext3d   *ctx,
                     XglViewGrp3dItf *viewGrpItf,
                     XglConicList3d *ell_list)
{
register Xgl_sgn32      n_steps, num_ells, i;
register float          m0, m1, dist, two_pi_on_dist;
register Xgli_pointer *major_axis_ptr;


  //
  // Get the MC_to_DC matrix.
  //
  XglTransform *mcToDc = (XglTransform *) viewGrpItf->getMcToDc();
  const Xgli_matrix_f4x4 *matrix = (const Xgli_matrix_f4x4 *) mcToDc->getMatrix();

  //
  // We are only interesetd in matrix[0][0], and matrix[1][1]
  //
  m0 = (*matrix)[0][0];
  m1 = (*matrix)[1][1];

  if (m0 < 0.0) m0 = -m0;
  if (m1 < 0.0) m1 = -m1;
  if (m0 > m1) {
    dist = ctx->getNurbsCurveApproxValue() / m1;
  } else {
    dist = ctx->getNurbsCurveApproxValue() / m0;
  }

  //
  // Now that we have the distance criteria in MC, check on the number of
  // ells.
  //
  num_ells = ell_list->getNumConics();
  major_axis_ptr = &(ell_list->majorAxisPtr);
  major_axis_ptr->current_ptr = major_axis_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (ell_list->conicDataType == XGL_MULTIELLARC_F3D) {
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((float *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  } else { // XGL_MULTIELLARC_D3D
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((double *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  }  

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}


//
// The goal of this function is to evaluate the numbers of steps (or points)
// that have to be used in order to generate a "nice" circle. By nice, we
// mean a circle that corresponds to the approximation criteria of the
// application.
// In this case, the application asked for an approximation criteria that 
// specifies a maximum distance "dist" between two points in WC.
// The number of points for 1 circle of radius R in WC is:
//    n_steps = 2 * PI * R / dist
//
// For several circles, we want:
//    n_steps = max(i)[2 * PI * R(i) / dist]
//
// R(i) is expressed in MC, not WC. We have to transform the radius to WC
// first and because WC is not parallel to DC, we have to take into account all 
// the coordinates of the transformed radius. Also, instead of transforming
// to WC all the radii of the circles, it's simpler to transform dist back
// to MC.
// So finally:
//    n_steps = max(i)(R(i) * [2 * PI / (min(c)dist(c))]
//
// with (c) dependent on x/y/z, and (i) on the number of circles of the multi
// primitive.
//
//
// Ellipses case:
//
// The same principles are used. We consider max(major, minor) instead of the
// radius.
//
Xgl_sgn32
XgliUtWcCircleApprox(XglContext3d   *ctx,
                     XglViewGrp3dItf *viewGrpItf,
                     XglConicList3d *circle_list)
{
register Xgl_sgn32	n_steps, num_circles, i;
register float		m0, m1, m2, dist, two_pi_on_dist;
register Xgli_pointer *radius_ptr;


  //
  // Get the MC_to_WC matrix.
  //
  XglTransform *mcToWc = (XglTransform *) viewGrpItf->getMcToWc();
  const Xgli_matrix_f4x4 *matrix = (const Xgli_matrix_f4x4 *) mcToWc->getMatrix();

  //
  // We are only interesetd in matrix[0][0], matrix[1][1], and matrix[2][2]
  //
  m0 = (*matrix)[0][0];
  m1 = (*matrix)[1][1];
  m2 = (*matrix)[2][2];
 
  if (m0 < 0.0) m0 = -m0;
  if (m1 < 0.0) m1 = -m1;
  if (m2 < 0.0) m2 = -m2;
  if (m0 > m1) {
    if (m1 > m2) {
      dist = ctx->getNurbsCurveApproxValue() / m2;
    } else {
      dist = ctx->getNurbsCurveApproxValue() / m1;
    }
  } else {
    if (m0 > m2) {
      dist = ctx->getNurbsCurveApproxValue() / m2;
    } else {
      dist = ctx->getNurbsCurveApproxValue() / m0;
    }
  }

  //
  // Now that we have the distance criteria in MC, check on the number of
  // circles.
  //
  num_circles = circle_list->getNumConics();
  radius_ptr = &(circle_list->radiusPtr);
  radius_ptr->current_ptr = radius_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;
 
  if (circle_list->conicDataType == XGL_MULTICIRCLE_F3D) {
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((float *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  } else { // XGL_MULTICIRCLE_D3D
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((double *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  }   
    
  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}

Xgl_sgn32
XgliUtWcEllArcApprox(XglContext3d   *ctx,
                     XglViewGrp3dItf *viewGrpItf,
                     XglConicList3d *ell_list)
{
register Xgl_sgn32	n_steps, num_ells, i;
register float		m0, m1, m2, dist, two_pi_on_dist;
register Xgli_pointer   *major_axis_ptr;


  //
  // Get the MC_to_WC matrix.
  //
  XglTransform *mcToWc = (XglTransform *) viewGrpItf->getMcToWc();
  const Xgli_matrix_f4x4 *matrix = (const Xgli_matrix_f4x4 *) mcToWc->getMatrix();

  //
  // We are only interesetd in matrix[0][0], matrix[1][1], and matrix[2][2]
  //
  m0 = (*matrix)[0][0];
  m1 = (*matrix)[1][1];
  m2 = (*matrix)[2][2];

  if (m0 < 0.0) m0 = -m0;
  if (m1 < 0.0) m1 = -m1;
  if (m2 < 0.0) m2 = -m2;
  if (m0 > m1) {
    if (m1 > m2) {
      dist = ctx->getNurbsCurveApproxValue() / m2;
    } else {
      dist = ctx->getNurbsCurveApproxValue() / m1;
    }
  } else {
    if (m0 > m2) {
      dist = ctx->getNurbsCurveApproxValue() / m2;
    } else {
      dist = ctx->getNurbsCurveApproxValue() / m0;
    }
  }

  //
  // Now that we have the distance criteria in MC, check on the number of
  // ells.
  //
  num_ells = ell_list->getNumConics();
  major_axis_ptr = &(ell_list->majorAxisPtr);
  major_axis_ptr->current_ptr = major_axis_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (ell_list->conicDataType == XGL_MULTIELLARC_F3D) {
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((float *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  } else { // XGL_MULTIELLARC_D3D
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((double *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  }  

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}


//
// The goal of this function is to evaluate the numbers of steps (or points)
// that have to be used in order to generate a "nice" circle. By nice, we
// mean a circle that corresponds to the approximation criteria of the
// application.
// In this case, the application asked for an approximation criteria that
// specifies a maximum distance "dist" between two points in VDC.
// The number of points for 1 circle of radius R in VDC is:
//    n_steps = 2 * PI * R / dist
//
// For several circles, we want:
//    n_steps = max(i)[2 * PI * R(i) / dist]
//
// R(i) is expressed in VDC. Because VDC is parallel to DC, we only have to
// take into account the radius and the distance.
// So finally:
//    n_steps = max(i)(R(i) * [2 * PI / dist]
//
// with (i) dependent on the number of circles of the multiprimitive.
//
//
// Ellipses case:
//
// The same principles are used. We consider max(major, minor) instead of the
// radius.
//
//
Xgl_sgn32
XgliUtAnnCircleApprox(XglContext3d   *ctx,
                      XglConicList3d *circle_list)
{
register Xgl_sgn32      n_steps, num_circles, i;
register float          dist, two_pi_on_dist;
register Xgli_pointer   *radius_ptr;

  dist = ctx->getNurbsCurveApproxValue();

  num_circles = circle_list->getNumConics();
  radius_ptr = &(circle_list->radiusPtr);
  radius_ptr->current_ptr = radius_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (circle_list->conicDataType == XGL_MULTICIRCLE_AF3D) {
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((float *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  } else { // XGL_MULTICIRCLE_AD3D
    while (num_circles--) {
      i = (int) (two_pi_on_dist * *((double *) (radius_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(radius_ptr->current_ptr, void*, radius_ptr->step_size);
    }
  }  

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}

Xgl_sgn32
XgliUtAnnEllArcApprox(XglContext3d   *ctx,
                      XglConicList3d *ell_list)
{
register Xgl_sgn32      n_steps, num_ells, i;
register float          dist, two_pi_on_dist;
register Xgli_pointer *major_axis_ptr;

  dist = ctx->getNurbsCurveApproxValue();

  num_ells = ell_list->getNumConics();
  major_axis_ptr = &(ell_list->majorAxisPtr);
  major_axis_ptr->current_ptr = major_axis_ptr->base_ptr;
  two_pi_on_dist = TWO_PI / dist;
  n_steps = 0;

  if (ell_list->conicDataType == XGL_MULTIELLARC_AF3D) {
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((float *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  } else { // XGL_MULTIELLARC_AD3D
    while (num_ells--) {
      i = (int) (two_pi_on_dist * *((double *) (major_axis_ptr->current_ptr)));
      if (i > n_steps) n_steps = i;
      XGLI_INCR(major_axis_ptr->current_ptr, void*, major_axis_ptr->step_size);
    }
  }  

  if (n_steps > ctx->getMaxTessellation()) {
    n_steps = ctx->getMaxTessellation();
  } else if (n_steps < ctx->getMinTessellation()) {
    n_steps = ctx->getMinTessellation();
  }
  return n_steps;
}
