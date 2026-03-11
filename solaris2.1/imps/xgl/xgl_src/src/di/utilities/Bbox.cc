/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)Bbox.cc 1.16 92/10/23 SMI"    /* SOURCE   */


#include "xgl/xgl.h"
#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include "xgli/ModelClip.h"

#include "xgli/ViewCache3d.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/Context3d.h"

#include "xgli/ViewCache2d.h"
#include "xgli/ViewGrp2dItf.h"
#include "xgli/Context2d.h"

#define XGLI_TWOBITS        0x80    /* this bit is for 2bits 2D codes */
#define	XGL_CLIP_WNEG	0x40	/* add another flag for 7 bit clip codes */

static int xgli_ut_3d_7bit_space_code(float v[4]);

static Xgl_geom_status xgli_ut_3d_xf_float_bbox(XglContext3d *ctx_inst, Xgl_bbox *bounds, float out[8][4]);

static Xgl_geom_status xgli_ut_3d_mclip_float_bbox(XglContext3d *ctx_inst, Xgl_bbox *bounds);

static float xgli_ut_3d_bound_float_bbox(XglContext3d *ctx_inst, float in[8][4]);

static void xgli_ut_2d_xf_float_bbox(XglContext2d *ctx_inst, float in[4][2], float out[4][2]);

static void xgli_ut_2d_xf_int_bbox(XglContext2d *ctx_inst, Xgl_sgn32 in[4][2], Xgl_sgn32 out[4][2]);

static int xgli_ut_2d_space_code_fl(XglContext2d *ctx_inst, float point[2]);

static int xgli_ut_2d_space_code_ii(XglContext2d *ctx_inst, Xgl_sgn32 point[2]);

// TODO: are the in/out arrays being copied or passed by reference??
// TODO: should we optimize 2D bbox calculations per 3D optimizations?

// General comments regarding bounding boxes --
//
// 	Model clipping in 2D is not supported
//
//	Model clip testing is done first in 3D, so if the bbox
//	is XGL_GEOM_STATUS_MODEL_REJECT, _none_ of the other flags
//	will be set (since they aren't checked for.) If the application
//	really wants the view clip status flags, it will have to turn
//	off model clipping.
//
//	Model clip testing is done first because it is a cheaper
//	operation than view clip testing
//
//	A way to reduce the effort in bbox calculation is to
//	take advantage of the linearity of the calculation.
//	For example, the model clip plane equation is (P-pt).normal
//	for P being the bbox vertices. This is equivalent to
//	P.normal - pt.normal. Now P is of the form (x,y,z) where
//	the coeffs are either min or max, e.g., (xmax,ymin,zmax).
//	We can write P = (x,y,z) = (x,0,0)+(0,y,0)+(0,0,z), and
//	P.normal = x*nx + y*ny + z*nz (3*2+), and (24*24+) for the
//	8 bbox vertices (We also have to subtract pt.normal). 
//	But we could also calculate xmin*nx, xmax*nx, etc. (6*) and
//	perform the additions separately. The following scheme
//		xn = xmin*nx - pt.normal
//		xx = xmax*nx - pt.normal
//		yn = ymin*ny
//		yx = ymax*ny
//		zn = zmin*nz
//		zx = zmax*nz
//		v1 = xn + yn + zn
//		...
//		v8 = xx + yx + zx
//	gives (6*18+) to calculate the 8 signs.
//
//	The model clip code is simply the sign of the expression;
//	thus, we can just copy over the fp sign:
//
//		vint = (*(int *)&v1)
//		and_flag &= vint		// initially -1
//		or_flag |= vint			// initially 0
//
//	Finally, the bbox status is set via
//		
//		bbox_status |= ((and_flag >> ..) & ..)
//		bbox_status |= ((~or_flag >> ..) & ..)
//
//	Completely branch-free code.
//
//	A method similar to the above can be used to reduce the cost of view
//	clipping the bbox; the cost is also reduced 50% there.


//
//
// 
// XgliUt2dCheckBbox:
//      This function performs a bounding box check against the
//      2D clip volume. Two points represent the bounding box. They
//      are transformed using the transformation of the context,
//      then they the coordinates are re-ordered in min-max order to
//      produce a new box.
//
// This new box is checked. It can be :
//      Rejected (outside the clipping volume):
//           return (XGL_GEOM_STATUS_VIEW_REJECT),
//      Totally accepted (inside the clipping volume):
//           return (XGL_GEOM_STATUS_VIEW_ACCEPT) or
//           return (XGL_GEOM_STATUS_VIEW_ACCEPT | XGL_GEOM_STATUS_VIEW_SMALL),
//      Partially accepted (clipped):
//           return (0)
//
//

Xgl_geom_status XgliUt2dCheckBbox(
    XglContext2d*      ctx_inst,
    Xgl_primitive_type prim_type,
    Xgl_bbox*          bounds)
{
Xgl_usgn32			A;
register Xgl_sgn32		i;
register Xgl_usgn8		B0_state, B1_state;


  //
  // Get the bounding box in a standard format.
  // Set the initial box points in Bi[i], and transform them to Bt[i].
  //
  switch (bounds->bbox_type) {
    case XGL_BBOX_I2D:
    { 
      Xgl_sgn32	IBi[4][2], IBt[4][2], IB0_t[2], IB1_t[2];
 
      IBi[0][0] = bounds->box.i2d.xmin;
      IBi[0][1] = bounds->box.i2d.ymin;
      IBi[1][0] = bounds->box.i2d.xmax;
      IBi[1][1] = bounds->box.i2d.ymin;
      IBi[2][0] = bounds->box.i2d.xmax;
      IBi[2][1] = bounds->box.i2d.ymax;
      IBi[3][0] = bounds->box.i2d.xmin;
      IBi[3][1] = bounds->box.i2d.ymax;

      xgli_ut_2d_xf_int_bbox(ctx_inst, IBi, IBt);

      IB0_t[0] = IB1_t[0] = IBt[0][0];
      IB0_t[1] = IB1_t[1] = IBt[0][1];
      for (i = 1; i < 4; i++) { 
        if (IBt[i][0] < IB0_t[0]) IB0_t[0] = IBt[i][0];
        if (IBt[i][0] > IB1_t[0]) IB1_t[0] = IBt[i][0];
        if (IBt[i][1] < IB0_t[1]) IB0_t[1] = IBt[i][1];
        if (IBt[i][1] > IB1_t[1]) IB1_t[1] = IBt[i][1];
      }  
      B0_state = xgli_ut_2d_space_code_ii(ctx_inst, IB0_t);
      B1_state = xgli_ut_2d_space_code_ii(ctx_inst, IB1_t);
      A = (Xgl_usgn32)((IB1_t[0] - IB0_t[0] + 1) * (IB1_t[1] - IB0_t[1] + 1));
    }
    break;
    case XGL_BBOX_F2D:
    case XGL_BBOX_D2D:
    {
      float	FBi[4][2], FBt[4][2], FB0_t[2], FB1_t[2];

      if (bounds->bbox_type == XGL_BBOX_F2D) {
        FBi[0][0] = bounds->box.f2d.xmin;
        FBi[0][1] = bounds->box.f2d.ymin;
        FBi[1][0] = bounds->box.f2d.xmax;
        FBi[1][1] = bounds->box.f2d.ymin;
        FBi[2][0] = bounds->box.f2d.xmax;
        FBi[2][1] = bounds->box.f2d.ymax;
        FBi[3][0] = bounds->box.f2d.xmin;
        FBi[3][1] = bounds->box.f2d.ymax;
      }
      else {
        FBi[0][0] = ((Xgl_bbox_d2d*) bounds)->box.d2d.xmin;
        FBi[0][1] = ((Xgl_bbox_d2d*) bounds)->box.d2d.ymin;
        FBi[1][0] = ((Xgl_bbox_d2d*) bounds)->box.d2d.xmax;
        FBi[1][1] = ((Xgl_bbox_d2d*) bounds)->box.d2d.ymin;
        FBi[2][0] = ((Xgl_bbox_d2d*) bounds)->box.d2d.xmax;
        FBi[2][1] = ((Xgl_bbox_d2d*) bounds)->box.d2d.ymax;
        FBi[3][0] = ((Xgl_bbox_d2d*) bounds)->box.d2d.xmin;
        FBi[3][1] = ((Xgl_bbox_d2d*) bounds)->box.d2d.ymax;
      }

      xgli_ut_2d_xf_float_bbox(ctx_inst, FBi, FBt);

      FB0_t[0] = FB1_t[0] = FBt[0][0];
      FB0_t[1] = FB1_t[1] = FBt[0][1];
      for (i = 1; i < 4; i++) {
        if (FBt[i][0] < FB0_t[0]) FB0_t[0] = FBt[i][0];
        if (FBt[i][0] > FB1_t[0]) FB1_t[0] = FBt[i][0];
        if (FBt[i][1] < FB0_t[1]) FB0_t[1] = FBt[i][1];
        if (FBt[i][1] > FB1_t[1]) FB1_t[1] = FBt[i][1];
      }
      B0_state = xgli_ut_2d_space_code_fl(ctx_inst, FB0_t);
      B1_state = xgli_ut_2d_space_code_fl(ctx_inst, FB1_t);
      A = (Xgl_usgn32)((FB1_t[0] - FB0_t[0] + 1) * (FB1_t[1] - FB0_t[1] + 1));
    }
    break;
    case XGL_BBOX_STATUS:
      return (((Xgl_bbox_status*) bounds)->box.status);
    default:
      return (0);
  }

  //
  // Upon the resulting codes, return the box test value.
  //
  if (!(B0_state | B1_state)) {

    //
    // This is to optimize the rendering of very small objects using
    // the bounding box.
    //
    const Xgl_threshold &threshold = ctx_inst->getThreshold();
    switch (prim_type) {
      default:
      case XGL_PRIM_MULTIMARKER:
      case XGL_PRIM_MULTIPOLYLINE:
      case XGL_PRIM_NURBS_CURVE:
      case XGL_PRIM_STROKE_TEXT:
      case XGL_PRIM_ANNOTATION_TEXT:
        if (A <= threshold.vectors)
          return (XGL_GEOM_STATUS_VIEW_ACCEPT | XGL_GEOM_STATUS_VIEW_SMALL);
        break;
      case XGL_PRIM_MULTIARC:
      case XGL_PRIM_MULTICIRCLE:
      case XGL_PRIM_ELLIPTICAL_ARC:
        if (A <= threshold.circles) 
          return (XGL_GEOM_STATUS_VIEW_ACCEPT | XGL_GEOM_STATUS_VIEW_SMALL); 
        break;
      case XGL_PRIM_MULTIRECTANGLE:
      case XGL_PRIM_POLYGON:
      case XGL_PRIM_MULTI_SIMPLE_POLYGON:
      case XGL_PRIM_TRIANGLE_LIST:
      case XGL_PRIM_TRIANGLE_STRIP:
      case XGL_PRIM_QUADRILATERAL_MESH:
        if (A <= threshold.polygons) 
          return (XGL_GEOM_STATUS_VIEW_ACCEPT | XGL_GEOM_STATUS_VIEW_SMALL); 
        break;
    }
    return (XGL_GEOM_STATUS_VIEW_ACCEPT);
  }
  if (B0_state & B1_state & 0xf) return (XGL_GEOM_STATUS_VIEW_REJECT);
  return (0);
}


//
//
// xgli_ut_2d_xf_float_bbox (ctx_inst, bbox_in, bbox_out)
//
// Transforms a 2D bounding box. Uses Mc_to_dc matrix.
// Assumes data type is always float.  Handles 3x2 matrices, but not 3x3
// because the bounding box does not have storage for w-coordinate.
//
//

static void
xgli_ut_2d_xf_float_bbox(
    register XglContext2d          *ctx_inst,
    register float                  in[4][2],
    register float                  out[4][2])
{
    register    const Xgli_matrix_f3x3 *matrix;
    register    Xgl_sgn32       i;

    XglViewCache2d *vc = ctx_inst->getViewCache();
    XglTransform *mcToDc = vc->getMcToDc();
    matrix = (const Xgli_matrix_f3x3 *) mcToDc->getMatrix();
    Xgl_trans_group group = mcToDc->getMemberRecord();

    if (group & XGL_TRANS_GROUP_IDENTITY) {
        for (i = 0; i < 4; i++) {
            out[i][0] = in[i][0];
            out[i][1] = in[i][1];
        }
    }
    else if (group & XGL_TRANS_GROUP_SCALE) {
        for (i = 0; i < 4; i++) {
            out[i][0] = in[i][0] * (*matrix)[0][0];
            out[i][1] = in[i][1] * (*matrix)[1][1];
        }
    }    
    else if (group & XGL_TRANS_GROUP_TRANSLATION) {
        for (i = 0; i < 4; i++) {
            out[i][0] = in[i][0] + (*matrix)[2][0];
            out[i][1] = in[i][1] + (*matrix)[2][1];
        }
    }    
    else if (group & XGL_TRANS_GROUP_ROTATION) {
        for (i = 0; i < 4; i++) {
            out[i][0] = in[i][0] * (*matrix)[0][0] +
                           in[i][1] * (*matrix)[1][0];
            out[i][1] = in[i][0] * (*matrix)[0][1] +
                           in[i][1] * (*matrix)[1][1];
        }
    }    
    else {
        for (i = 0; i < 4; i++) {
            out[i][0] = in[i][0] * (*matrix)[0][0] +
                           in[i][1] * (*matrix)[1][0] + (*matrix)[2][0];
            out[i][1] = in[i][0] * (*matrix)[0][1] +
                           in[i][1] * (*matrix)[1][1] + (*matrix)[2][1];
        }
    }    

}


//
//
// xgli_ut_2d_xf_int_bbox (ctx_inst, bbox_in, bbox_out)
//
// Transforms a 2D bounding box. Uses Mc_to_dc matrix.
// Assumes data type is always int.  Handles 3x2 matrices, but not 3x3
// because the bounding box does not have storage for w-coordinate.
//
//

static void
xgli_ut_2d_xf_int_bbox(
    register XglContext2d          *ctx_inst,
    register Xgl_sgn32              in[4][2],
    register Xgl_sgn32              out[4][2])
{
    register    Xgl_sgn32       i;

    XglViewCache2d *vc = ctx_inst->getViewCache();
    XglTransform *mcToDc = vc->getMcToDc();
    Xgl_trans_group group = mcToDc->getMemberRecord();
    Xgl_data_type type = mcToDc->getDataType();

    if (type == XGL_DATA_INT) {
        register    const Xgli_matrix_i3x3 *matrix;

        matrix = (const Xgli_matrix_i3x3 *) mcToDc->getMatrixInt();

        if (group & XGL_TRANS_GROUP_IDENTITY) {
            for (i = 0; i < 4; i++) {
                out[i][0] = in[i][0];
                out[i][1] = in[i][1];
            }
        }    
        else if (group & XGL_TRANS_GROUP_SCALE) {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][1] * (*matrix)[1][1] );
            }
        }    
        else if (group & XGL_TRANS_GROUP_TRANSLATION) {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] + (*matrix)[2][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][1] + (*matrix)[2][1] );
            }
        }    
        else if (group & XGL_TRANS_GROUP_ROTATION) {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][0] +
                                          in[i][1] * (*matrix)[1][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][1] +
                                          in[i][1] * (*matrix)[1][1] );
            }
        }    
        else {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][0] +
                                          in[i][1] * (*matrix)[1][0] +
                                                     (*matrix)[2][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][1] +
                                          in[i][1] * (*matrix)[1][1] +
                                                     (*matrix)[2][1] );
            }
        }    
    }    
    else {
        register    const Xgli_matrix_f3x3 *matrix;

        matrix = (const Xgli_matrix_f3x3 *) mcToDc->getMatrix();

        if (group & XGL_TRANS_GROUP_IDENTITY) {
            for (i = 0; i < 4; i++) {
                out[i][0] = in[i][0];
                out[i][1] = in[i][1];
            }
        }    
        else if (group & XGL_TRANS_GROUP_SCALE) {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][1] * (*matrix)[1][1] );
            }
        }    
        else if (group & XGL_TRANS_GROUP_TRANSLATION) {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] + (*matrix)[2][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][1] + (*matrix)[2][1] );
            }
        }    
        else if (group & XGL_TRANS_GROUP_ROTATION) {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][0] +
                                          in[i][1] * (*matrix)[1][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][1] +
                                          in[i][1] * (*matrix)[1][1] );
            }
        }    
        else {
            for (i = 0; i < 4; i++) {
                out[i][0] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][0] +
                                          in[i][1] * (*matrix)[1][0] +
                                                     (*matrix)[2][0] );
                out[i][1] = (Xgl_sgn32) ( in[i][0] * (*matrix)[0][1] +
                                          in[i][1] * (*matrix)[1][1] +
                                                     (*matrix)[2][1] );
            }
        }    
    }    
}


/*
 *
 *      Space coding function
 *
 *      Codes are defined as shown:
 *
 *                    |        |
 *             0110   |  0010  |   0011
 *             -------+--------+-------
 *             0100   |  0000  |   0001
 *             -------+--------+-------
 *             1100   |  1000  |   1001
 *                    |        |
 *
 * Notes:
 *
 *     In the macro below, PLANE is either bounds or (Xgl_sgn32) bounds.
 */

#define XGLI_SPACE_CODE(PLANE) \
  if (point[0] < PLANE.xmin) { \
    if (point[1] < PLANE.ymin) return (12 | XGLI_TWOBITS); \
    if (point[1] > PLANE.ymax) return (6 | XGLI_TWOBITS); \
    return (4); \
  } \
  if (point[0] > PLANE.xmax) { \
    if (point[1] < PLANE.ymin) return (9 | XGLI_TWOBITS); \
    if (point[1] > PLANE.ymax) return (3 | XGLI_TWOBITS); \
    return (1); \
  } \
  if (point[1] < PLANE.ymin) return (8); \
  if (point[1] > PLANE.ymax) return (2); \
  return (0);


static int
xgli_ut_2d_space_code_fl(
    XglContext2d                    *ctx_inst,
    float                            point[2])
{
    XglViewCache2d *vc = ctx_inst->getViewCache();
    register const Xgl_bounds_d2d& bounds = vc->getVclipBoundsDc();
    XGLI_SPACE_CODE(bounds)
}

static int
xgli_ut_2d_space_code_ii(
    XglContext2d                    *ctx_inst,
    Xgl_sgn32                        point[2])
{
    XglViewCache2d *vc = ctx_inst->getViewCache();
    register const Xgl_bounds_d2d& bounds = vc->getVclipBoundsDc();
    XGLI_SPACE_CODE((Xgl_sgn32) bounds)
}


//
//
// 
// XgliUt3dCheckBbox:
// 	This function performs a bounding box check against the
// 	3D clip volume.
//
//	If model clipping is enabled, and the box is trivially rejected
//	by the model clip tester, then no view clip testing is done.
//
//	If model clipping is disabled, the status will always have
//	XGL_GEOM_STATUS_MODEL_ACCEPT SET (TODO: Is this what the
//	pipelines expect??)
//
//	Thus the possible return values are:
//
//	0
//	VIEW_ACCEPT | VIEW_SMALL
//	VIEW_ACCEPT
//	MODEL_ACCEPT | VIEW_ACCEPT | VIEW_SMALL	
//	MODEL_ACCEPT | VIEW_ACCEPT
//	MODEL_ACCEPT | VIEW_REJECT
//	MODEL_REJECT
//

Xgl_geom_status XgliUt3dCheckBbox(
    XglContext3d*      ctx_inst,
    Xgl_primitive_type prim_type,
    Xgl_bbox*          bbox)
{
Xgl_usgn32		area;
Xgl_geom_status		status;

  switch (bbox->bbox_type) {
    case XGL_BBOX_F3D:
    case XGL_BBOX_D3D:
    {
      float	   FBt[8][4];
      Xgl_bbox*    bounds;
      Xgl_bbox_f3d bbox_f3d;

      if (bbox->bbox_type == XGL_BBOX_F3D)
        bounds = bbox;
      else {
        bbox_f3d.bbox_type= XGL_BBOX_F3D;
        bbox_f3d.box.f3d.xmin = ((Xgl_bbox_d3d*) bbox)->box.d3d.xmin;
        bbox_f3d.box.f3d.xmax = ((Xgl_bbox_d3d*) bbox)->box.d3d.xmax;
        bbox_f3d.box.f3d.ymin = ((Xgl_bbox_d3d*) bbox)->box.d3d.ymin;
        bbox_f3d.box.f3d.ymax = ((Xgl_bbox_d3d*) bbox)->box.d3d.ymax;
        bbox_f3d.box.f3d.zmin = ((Xgl_bbox_d3d*) bbox)->box.d3d.zmin;
        bbox_f3d.box.f3d.zmax = ((Xgl_bbox_d3d*) bbox)->box.d3d.zmax;
        bounds = (Xgl_bbox*) &bbox_f3d;
      }

      // Model clip bounds
      status = xgli_ut_3d_mclip_float_bbox(ctx_inst, bounds);

      // Return if model rejected
      if (status & XGL_GEOM_STATUS_MODEL_REJECT)
	return (status);

      // Transform bounds to CC & calculate clip status
      status |= xgli_ut_3d_xf_float_bbox(ctx_inst, bounds, FBt);

      // return if we don't need to calculate threshold
      if (!(status & XGL_GEOM_STATUS_VIEW_ACCEPT))
	return (status);

      // Transform bounds from CC to DC3, get 2d bbox, calc area
      area = (Xgl_usgn32) xgli_ut_3d_bound_float_bbox(ctx_inst, FBt);

      const Xgl_threshold &threshold = ctx_inst->getThreshold();
      switch (prim_type) {
          default:
	    return (status);

          case XGL_PRIM_MULTIMARKER:
          case XGL_PRIM_MULTIPOLYLINE:
          case XGL_PRIM_NURBS_CURVE:
          case XGL_PRIM_STROKE_TEXT:
          case XGL_PRIM_ANNOTATION_TEXT:
            if (area <= threshold.vectors)
              return (status | XGL_GEOM_STATUS_VIEW_SMALL);
	    else
	      return (status);

          case XGL_PRIM_MULTIARC:
          case XGL_PRIM_MULTICIRCLE:
          case XGL_PRIM_ELLIPTICAL_ARC:
            if (area <= threshold.circles) 
              return (status | XGL_GEOM_STATUS_VIEW_SMALL);
	    else
	      return (status);

          case XGL_PRIM_MULTIRECTANGLE:
          case XGL_PRIM_POLYGON:
          case XGL_PRIM_MULTI_SIMPLE_POLYGON:
          case XGL_PRIM_TRIANGLE_LIST:
          case XGL_PRIM_TRIANGLE_STRIP:
          case XGL_PRIM_QUADRILATERAL_MESH:
          case XGL_PRIM_NURBS_SURFACE:
            if (area <= threshold.polygons) 
              return (status | XGL_GEOM_STATUS_VIEW_SMALL);
	    else
	      return (status);
      }
    }
    case XGL_BBOX_STATUS:
      return (((Xgl_bbox_status*) bbox)->box.status);
    default:
      return (0);
  }
}


//
//
// xgli_ut_3d_mclip_float_bbox (ctx_inst, bounds)
//
// Model clips bbox against model clip planes, returns clip status
// Assumes data type is always float
//
//

static Xgl_geom_status 
xgli_ut_3d_mclip_float_bbox(
    XglContext3d 	*ctx_inst, 
    Xgl_bbox 		*bounds)
{
    Xgl_sgn32       i, and_flag, or_flag, vint;
    Xgl_usgn32	    n = ctx_inst->getModelClipPlaneNum();
    float	    v, xmin, xmax, ymin, ymax, zmin, zmax;

    // If no model clip planes, just return ACCEPT
    // TODO: should this be 0 instead?
    if (n <= 0)
	return (XGL_GEOM_STATUS_MODEL_ACCEPT);

    XglViewCache3d *vc = ctx_inst->getViewCache();
    const Xgli_plane* planes = vc->getMclipPlanesMc();

    // calculate clip codes

    // Take care in accumulating flags. XGL3.0's concept of
    // multiple model plane clipping says that an object is visible
    // if it is on the + side of all model clip planes. I.e., "inside"
    // is defined as + & + & + ... Other approaches are possible; e.g.,
    // allowing "inside" to be + | + allows one to cut a pie slice out
    // of a model.

    // Clip code algebra -- for future reference
    // We have two operators & | and three values ACCEPT REJECT CLIPPED
    // Here's how they combine:
    //				&		|
    //	ACCEPT ACCEPT		ACCEPT		ACCEPT
    //	ACCEPT CLIPPED		CLIPPED		CLIPPED
    //	ACCEPT REJECT		REJECT		ACCEPT
    //  CLIPPED CLIPPED		CLIPPED		CLIPPED
    //  CLIPPED REJECT		REJECT		CLIPPED
    //  REJECT REJECT		REJECT		REJECT

    // Since we are using the + & + ... model, we observe that
    // REJECT and CLIPPED are "sticky" states. So we can optimize
    // the checking by checking if rejected first. If not rejected,
    // we must check all planes for a clipped one; if none, we accept.
    // This can be done with just two flags, as below.

    // initialize flags for all planes
    or_flag = 0;

    // accumulate one plane at a time
    for (i = 0; i < n; ++i) {
	// initialize flags for this plane
	and_flag = -1;

	// calculate components
	xmin = bounds->box.f3d.xmin * planes[i].normal.x - planes[i].p_dot_n;
	xmax = bounds->box.f3d.xmax * planes[i].normal.x - planes[i].p_dot_n;
	ymin = bounds->box.f3d.ymin * planes[i].normal.y;
	ymax = bounds->box.f3d.ymax * planes[i].normal.y;
	zmin = bounds->box.f3d.zmin * planes[i].normal.z;
	zmax = bounds->box.f3d.zmax * planes[i].normal.z;

	// get signed value, grab sign bit and use it as clip code
	v = xmin + ymin + zmin; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmin + ymin + zmax; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmin + ymax + zmin; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmin + ymax + zmax; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmax + ymin + zmin; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmax + ymin + zmax; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmax + ymax + zmin; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	v = xmax + ymax + zmax; vint = *(Xgl_sgn32 *)&v;
	and_flag &= vint; or_flag |= vint;

	// Shortcut if trivial reject
	if (and_flag < 0)
		return (XGL_GEOM_STATUS_MODEL_REJECT);
    }

    if (or_flag < 0)
	return (0);
    else
	return (XGL_GEOM_STATUS_MODEL_ACCEPT);
}

//
//
// xgli_ut_3d_bound_float_bbox(ctx_inst, in)
//
// Transforms in from CC to DC3, gets 2D x/y bounds, and returns
// area of resulting box
//

static float 
xgli_ut_3d_bound_float_bbox(
	XglContext3d 	*ctx_inst, 
	float in[8][4])
{
    const Xgli_matrix_f4x4 *matrix;
    Xgl_sgn32       i;
    float	wrec, dc3_x, dc3_y;
    float	xmin, xmax, ymin, ymax;

    XglViewCache3d *vc = ctx_inst->getViewCache();
    XglTransform *ccToDc = vc->getCcToDc();
    matrix = (const Xgli_matrix_f4x4 *) ccToDc->getMatrix();

    // w divide to CC3 saves 2*. valid because bbox is inside
    // also, we only need dc3 x and y
    wrec = 1.0/in[0][3];
    xmax = xmin = wrec * in[0][0] * (*matrix)[0][0] + (*matrix)[3][0];
    ymax = ymin = wrec * in[0][1] * (*matrix)[1][1] + (*matrix)[3][1];

    for (i = 1; i < 8; ++i) {
	wrec = 1.0/in[i][3];
        dc3_x = wrec * in[i][0] * (*matrix)[0][0] + (*matrix)[3][0];
        dc3_y = wrec * in[i][1] * (*matrix)[1][1] + (*matrix)[3][1];

	// get max/min
	if (dc3_x < xmin) xmin = dc3_x;
	if (dc3_x > xmax) xmax = dc3_x;
	if (dc3_y < ymin) ymin = dc3_y;
	if (dc3_y > ymax) ymax = dc3_y;
    }

    // just return the area of the new bbox
    return ( (xmax-xmin) * (ymax-ymin) );
}


//
//
// xgli_ut_3d_xf_float_bbox (ctx_inst, bounds, bbox_out)
//
// Transforms & view clip checks a 3D bounding box. 
// Assumes data type is always float.
//
//

// TODO: do we need to make it const bounds to avoid reloading
// bounds from memory each time?

static Xgl_geom_status
xgli_ut_3d_xf_float_bbox(
    XglContext3d          *ctx_inst,
    Xgl_bbox	  	  *bounds,
    float                  out[8][4])
{
    const Xgli_matrix_f4x4 *matrix;
    Xgl_sgn32       i, code, and_flag, or_flag;
    float	xmin[4], xmax[4], ymin[4], ymax[4], zmin[4], zmax[4];

    XglViewCache3d *vc = ctx_inst->getViewCache();
    XglTransform *mcToCc = vc->getMcToCc();
    matrix = (const Xgli_matrix_f4x4 *) mcToCc->getMatrix();

    // transform (x,0,0,1), (0,y,0,0), and (0,0,z,0)
    for (i = 0; i < 4; ++i) {
	xmin[i] = bounds->box.f3d.xmin * (*matrix)[0][i] + (*matrix)[3][i];
	xmax[i] = bounds->box.f3d.xmax * (*matrix)[0][i] + (*matrix)[3][i];
	ymin[i] = bounds->box.f3d.ymin * (*matrix)[1][i];
	ymax[i] = bounds->box.f3d.ymax * (*matrix)[1][i];
	zmin[i] = bounds->box.f3d.zmin * (*matrix)[2][i];
	zmax[i] = bounds->box.f3d.zmax * (*matrix)[2][i];
    }

    // get the 8 output vertices
    for (i = 0; i < 4; ++i) {
	out[0][i] = xmin[i] + ymin[i] + zmin[i];
	out[1][i] = xmin[i] + ymin[i] + zmax[i];
	out[2][i] = xmin[i] + ymax[i] + zmin[i];
	out[3][i] = xmin[i] + ymax[i] + zmax[i];
	out[4][i] = xmax[i] + ymin[i] + zmin[i];
	out[5][i] = xmax[i] + ymin[i] + zmax[i];
	out[6][i] = xmax[i] + ymax[i] + zmin[i];
	out[7][i] = xmax[i] + ymax[i] + zmax[i];
    }

    // clipcheck each vertex (use 7 bit clip code)
    and_flag = -1;
    or_flag = 0;
    for (i = 0; i < 8; ++i) {
	code = xgli_ut_3d_7bit_space_code(out[i]);
	and_flag &= code;
	or_flag |= code;
    }

    // Check for single-pyramid clipping
    if (vc->getApiVclipPlusW()) {
	if (and_flag)
	    return (XGL_GEOM_STATUS_VIEW_REJECT);
    } else {
	// double-pyramid; accept negative w's
	if (and_flag & ~XGL_CLIP_WNEG)
	    return (XGL_GEOM_STATUS_VIEW_REJECT);
    }

    // Turn off z clipping if requested by user
    or_flag &= (int) vc->getVclipActivity();
    
    // This works for both single pyramid and double
    // pyramid clipping. we want trivial accept if inside
    // AND all w signs are the same. If we are here, we know that
    // and_flag is either 0 or XGL_CLIP_WNEG (if all pts were -w)
    // or_flag is 0 if all pts were +w and inside, or is XGL_CLIP_WNEG
    // if all pts were inside but -w. All other cases have or_flag !=
    // and_flag!
    if (or_flag == and_flag)
	return (XGL_GEOM_STATUS_VIEW_ACCEPT);

    return (0);
}

// TODO: optimize the following via branch-free code
// For now it's compares so the generated codes will match up with
// the XGL_CLIP codes

static int
xgli_ut_3d_7bit_space_code(float v[4])
{
int code, code1;
float x,y,z,w;

	w = v[3];
	if (w < 0) {
		code = XGL_CLIP_WNEG;
		w = -w;
	} else
		code = 0;

	x = v[0];
	if (x < 0) {
		x = -x;
		code1 = XGL_CLIP_XMIN;
	} else
		code1 = XGL_CLIP_XMAX;
	if (x > w)
		code |= code1;

	y = v[1];
	if (y < 0) {
		y = -y;
		code1 = XGL_CLIP_YMIN;
	} else
		code1 = XGL_CLIP_YMAX;
	if (y > w)
		code |= code1;

	z = v[2];
	if (z < 0) {
		z = -z;
		code1 = XGL_CLIP_ZMIN;
	} else
		code1 = XGL_CLIP_ZMAX;
	if (z > w)
		code |= code1;

	return (code);
}
