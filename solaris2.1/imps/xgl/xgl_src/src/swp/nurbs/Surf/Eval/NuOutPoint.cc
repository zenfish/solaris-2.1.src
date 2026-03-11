/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuOutPoint.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuOutPoint.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Sat Dec 15 16:47:05 1992 by Srikanth Subramaniam
 * Last Modified: Wed Aug 12 14:17:55 1992 by Srikanth Subramaniam
 *
 * Implementation of Output point
 *
 ************************************************************************/

// includes

#include "NuOutPoint.h"
#include "Isqrt.h"
#include "NuGenTriStrip.h"
#include "NuQuadMesh.h"
#include "NuContext.h"
#include "NuBasisUniBez.h"
#include "NuBasisBiBez.h"
#include "NuBasisUniSym.h"
#include "NuBasisBiPSym.h"
#include "NuCtrlPatch.h"
#include "NuCtrlDegen.h"
#include "NuParamPatch.h"
#include "NuDebug.h"


// Static variables
Xgl_boolean XglNuOutPoint::degen_flag = FALSE;
XglNuPatch *XglNuOutPoint::patch = NULL;




// 
// Constructor
// 

XglNuOutPoint::XglNuOutPoint ()
{
}

XglNuOutPoint::XglNuOutPoint (Xgl_pt_f2d& param_pt1, Xgl_pt_f3d& tess_pt1,
			      Xgl_pt_f3d& normal1,
			      Xgl_boolean normal_is_invalid1 /*= FALSE*/,
			      float norm_dot_viewdir1 /* = -10.0 */)
   : param_pt (param_pt1), tess_pt (tess_pt1), normal (normal1),
     normal_is_invalid (normal_is_invalid1),
     norm_dot_viewdir (norm_dot_viewdir1)
{
}


// 
// Exact evaluation of XglNuOutPoint in Bezier basis
// 

void
XglNuOutPoint::eval (XglNuBasisBiBez& basis)
{
   STATIC_ARRAY (XglNuBasisUniBez, iso_basis);

   basis.eval_v (param_pt.y, iso_basis);
   iso_basis.eval (param_pt.x, tess_pt);
}




// 
// Exact normal computation of XglNuOutPoint in Bezier basis
// Evaluate the U and V derivative surfaces. Take normalized
// cross product vector
// 

void
XglNuOutPoint::compute_normal (XglNuBasisBiBez& deriv_u,
			       XglNuBasisBiBez& deriv_v)
{
  
   STATIC_ARRAY (XglNuBasisUniBez, iso_deriv_u);
   STATIC_ARRAY (XglNuBasisUniBez, iso_deriv_v);

   deriv_u.eval_v (param_pt.y, iso_deriv_u);
   deriv_v.eval_v (param_pt.y, iso_deriv_v);

   Xgl_pt_f3d du_pt, dv_pt;
      
   iso_deriv_u.eval (param_pt.x, du_pt);
   iso_deriv_v.eval (param_pt.x, dv_pt);
   compute_normal (du_pt, dv_pt);
   
}





// 
// Exact evaluation of XglNuOutPoint in power basis
// 

void
XglNuOutPoint::eval (XglNuBasisBiPSym& basis)
{
   STATIC_ARRAY (XglNuBasisUniSym, iso_basis);

   basis.eval_v (param_pt.y, iso_basis);
   iso_basis.eval (param_pt.x - .5, tess_pt);
}



// 
// Exact normal computation of XglNuOutPoint in power basis
// Evaluate the U and V derivative surfaces. Take normalized
// cross product vector
// 

void
XglNuOutPoint::compute_normal (XglNuBasisBiPSym& deriv_u_pow,
			       XglNuBasisBiPSym& deriv_v_pow)
{
  
   STATIC_ARRAY (XglNuBasisUniSym, iso_deriv_u);
   STATIC_ARRAY (XglNuBasisUniSym, iso_deriv_v);

   deriv_u_pow.eval_v (param_pt.y, iso_deriv_u);
   deriv_v_pow.eval_v (param_pt.y, iso_deriv_v);

   Xgl_pt_f3d du_pt, dv_pt;

   float x = param_pt.x - .5;
   
   iso_deriv_u.eval (x, du_pt);
   iso_deriv_v.eval (x, dv_pt);
   compute_normal (du_pt, dv_pt);
   
}




// 
// Compute normal, given the evaluated derivatives at the given point
// Take cross-product and normalize it.
//
// But first see if there are patch degeneracies. If so, then query to see if
// THIS point lies on the degeneracy. If so, computed normal will be invalid.
// (XglNuGenTriStrip will then set it to facet normal)
//

void
XglNuOutPoint::compute_normal (Xgl_pt_f3d& du_pt, Xgl_pt_f3d& dv_pt)
{
   if (degen_flag &&
       patch->ctrl->inq_degen()->pt_is_degenerate (param_pt))
       normal_is_invalid = TRUE;

   else {
      
      XGL_CROSS_PRODUCT(du_pt, dv_pt, normal);
      XglIsqrt::normalize(normal);
      normal_is_invalid = FALSE;
   }

   // Set to the bogus value
   norm_dot_viewdir = -10.0;
}




// 
// In case the normal has been pre-computed (as in the case of flat patches),
// then just set the normal
//

void
XglNuOutPoint::set_normal (Xgl_pt_f3d& normal1)
{
   if (degen_flag &&
       patch->ctrl->inq_degen()->pt_is_degenerate (param_pt))
       normal_is_invalid = TRUE;

   else {
      normal = normal1;
      normal_is_invalid = FALSE;
   }
   
   // Set to the bogus value
   norm_dot_viewdir = -10.0;
}


void
XglNuOutPoint::set_invalid_normal (Xgl_pt_f3d& normal1,
				   Xgl_boolean normal_is_invalid1)  
{
   normal = normal1;
   normal_is_invalid = normal_is_invalid1;

   // Set to the bogus value
   norm_dot_viewdir = -10.0;
}


//
// Compute the dot product of the normal and view direction.  This is
// needed for silhouette edge processing.  View direction is assumed to
// be normalized
//

float
XglNuOutPoint::compute_norm_dot_viewdir (Xgl_pt_f3d& viewdir)
{
   norm_dot_viewdir = XGL_SCALAR_PRODUCT (normal, viewdir);
   
   return norm_dot_viewdir;
}



// 
// Routines for doing interpolation
//
// 


// 
// Given a value lying in a range, find out its fraction in [0,1].
// 

static inline float
XGL_LERP_FRACTION (float val, float start, float end)
{
   float range = end - start;
   return (XGL_IS_ZERO (range)) ? 1. : (val - start) / range;
}


// 
// Macro for linear interpolation of (x,y,z)
//
// R = (1-t) * a + t * b
//

#define LERP(result,t,a,b)              				      \
{                                       				      \
   result.x = (1. - t) * a.x + t * b.x; 				      \
   result.y = (1. - t) * a.y + t * b.y; 				      \
   result.z = (1. - t) * a.z + t * b.z; 				      \
}									      



// 
// Linear interpolation. Interpolate surface point. Interpolate normal
// (and normalize it)
//

inline void
XglNuOutPoint::linear_interp (float t,
			      XglNuOutPoint& out0, XglNuOutPoint& out1)
{

   LERP (tess_pt, t, out0.tess_pt, out1.tess_pt);

   if (CONTEXT->do_normals()) {
      LERP (normal, t, out0.normal, out1.normal);
      XglIsqrt::normalize (normal);
   }

} // linear_interp





// 
// Linear interpolation based on U coordinate
// 

void
XglNuOutPoint::linear_interp_u (Xgl_pt_f2d& param_pt1,
				XglNuOutPoint& out0, XglNuOutPoint& out1)
{
   param_pt = param_pt1;

   float t = XGL_LERP_FRACTION (param_pt.x, out0.param_pt.x, out1.param_pt.x);

   linear_interp (t, out0, out1);
}





// 
// Linear interpolation based on V coordinate
// 

void
XglNuOutPoint::linear_interp_v ( Xgl_pt_f2d& param_pt1,
				XglNuOutPoint& out0, XglNuOutPoint& out1)
{
   param_pt = param_pt1;

   float t = XGL_LERP_FRACTION (param_pt.y,
				out0.param_pt.y, out1.param_pt.y);

   linear_interp (t, out0, out1);

} // linear_interp_v





// 
// Macro for bilinear interpolation.
// 
// R = (1-u)*(1-v) * a00 + (u)*(1-v) * a10
//   + (1-u)*(v)   * a01 + (u)*(v)   * a11
//

#define BILERP(result,tu,tv,a00,a01,a10,a11) 				      \
   {  									      \
      float tu1 = 1. - tu; 						      \
      float tv1 = 1. - tv; 						      \
       									      \
      result.x = tu1 * tv1 * a00.x + tu * tv1 * a10.x + 		      \
	         tu1 * tv * a01.x + tu * tv * a11.x; 			      \
       									      \
      result.y = tu1 * tv1 * a00.y + tu * tv1 * a10.y + 		      \
	         tu1 * tv * a01.y + tu * tv * a11.y; 			      \
       									      \
      result.z = tu1 * tv1 * a00.z + tu * tv1 * a10.z + 		      \
	         tu1 * tv * a01.z + tu * tv * a11.z; 			      \
         								      \
   }									      

   




// 
// Bilinear interpolation fo point and normal. Normalize normal.
// 

void
XglNuOutPoint::bilinear_interp (Xgl_pt_f2d& param_pt1,
				XglNuOutPoint& out00, XglNuOutPoint& out01,
				XglNuOutPoint& out10, XglNuOutPoint& out11)
{

   param_pt = param_pt1;

   float tu = XGL_LERP_FRACTION (param_pt.x,
				 out00.param_pt.x, out10.param_pt.x);
   float tv = XGL_LERP_FRACTION (param_pt.y,
				 out00.param_pt.y, out01.param_pt.y);

   BILERP (tess_pt, tu, tv, out00.tess_pt, out01.tess_pt,
	                    out10.tess_pt, out11.tess_pt);

   
   if (CONTEXT->do_normals()) {

      BILERP(normal, tu, tv, out00.normal, out01.normal,
	     out10.normal, out11.normal);
      XglIsqrt::normalize(normal);
   } 

   
} // bilinear_interp





// 
// Send for triangulation. Given an opcode (sendA or sendB). Also given an
// edge flag between this point, and the one it is replacing in the
// triangulation (ie: the most recent point sent with the same opcode, and
// an edge flag between this point, and the one it is NOT replacing.
// If these flags are not specified, (default: INTERNAL), then the edge
// is assumed to be internal.
// See NuNuGenTriStrip.h for a specification of the mechanism.
//

void
XglNuOutPoint::send (Xgl_nu_gts_op gts_op,
		     Xgl_nu_edge_flag edge_flag      /*=XGL_NU_EDGE_INTERNAL*/,
		     Xgl_nu_edge_flag other_edge_flag/*=XGL_NU_EDGE_INTERNAL*/)
{

   // Compute texture coordinates
   Xgl_pt_f2d uv_pt;
#ifndef XGL_DBG_NURBS
   if (CONTEXT->do_mapping())
#endif XGL_DBG_NURBS       
       patch->param->xform_global (param_pt, uv_pt);
   
   // Send the point & normal, texture coordinates, and edge flags
   GENTRISTRIP->send_proc (gts_op, *this, uv_pt,
		           edge_flag, other_edge_flag);
   
} // send




// 
// Send a point to a quadmesh. This quadmesh has been initialized to a certain
// dimension, and is collecting points to render
//

void
XglNuOutPoint::send_quadmesh ()
{
   // Compute texture coordinates
   Xgl_pt_f2d uv_pt;
#ifndef XGL_DBG_NURBS
   if (CONTEXT->do_mapping())
#endif XGL_DBG_NURBS       
       patch->param->xform_global (param_pt, uv_pt);

   QUADMESH->send_proc (*this, uv_pt);
}





#ifdef XGL_DBG_NURBS

// 
// Debugging print out
// 

ostream&
operator<< (ostream& os, XglNuOutPoint& out_pt)
{
   os << "\n"
      << "Param: ("
      << out_pt.param_pt.x << ", " << out_pt.param_pt.y << ")\n"
      << "Tess: ("
      << out_pt.tess_pt.x << ", " << out_pt.tess_pt.y << ", "
      << out_pt.tess_pt.z << ")\n"
      << "Normal: ("
      << out_pt.normal.x << ", " << out_pt.normal.y << ", "
      << out_pt.normal.z << ")\n"
      << flush;

   return os;
}

#endif XGL_DBG_NURBS
