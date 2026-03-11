/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuView.cc	1.18	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuView.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Dec  3 14:24:26 1992 by Leon Shirman
 * Last Modified: Mon Oct 19 16:17:11 1992 by Leon Shirman
 *
 * Nurbs-related view operations
 *
 ************************************************************************/

#include "NuView.h"
#include "NuBasis.h"
#include "ArrTp.h"
#include "NuContext.h"
#include "NuGeomUtil.h"
#include "Isqrt.h"
#include <math.h>


const float XGL_NU_SHEAR_THRES = 0.25;	// Ignore small shear for
                                        // parallel xforms

const float XGL_NU_CLIP_GUARD = 1.75;   // If CC ctrl point is outside,
                                        // patch may need subdivision

XglNuView::XglNuView () :
   inv_model_norm (1.0)
{
}


//
// Recompute view and model parameters
//
void
XglNuView::compute_view_model_params ()
{
   if (CONTEXT->is_view_changed()) {
      compute_view_params();
      CONTEXT->reset_view_changed();
   }
   inv_model_norm = CONTEXT->inq_M_norm_inv ();
}
      
//
// Compute various parameters needed for the threshold scaling
//
void
XglNuView::compute_view_params ()
{
   if (!CONTEXT->is_3d()) {
   
      scale_factor = CONTEXT->inq_V_norm_inv ();
      return;
   }
   
   // Get the necessary scale factors
   float sx, sy, sz;
   CONTEXT->inq_Gsc (sx, sy, sz);
      
   if (! CONTEXT->is_perspective()) {
   
      float hx, hy;
      CONTEXT->inq_Qelems (hx, hy);

      /*
      // Take into consideration the size of the VDC window
      float dx = xmax - xmin;
      float dy = ymax - ymin;
      float dz = zmax - zmin;

      sx *= dx; sy *= dy; sz *= dz;
      */
      
      // First, check, if hx and hy are small enough.  If so, just choose 
      // the largest of sx, sy, sz.

      if (XGL_IS_ZERO_EPS (hx, XGL_NU_SHEAR_THRES) &&
          XGL_IS_ZERO_EPS (hy, XGL_NU_SHEAR_THRES)) {

	 float sc = XGL_MAX (ABS(sx), ABS(sy));
	 sc = XGL_MAX (ABS(sz), sc);
	 scale_factor = 1.0 / sc;
      }
      
      else {
	 // If hx = hy and sx = sy, then solve a quadratic equation
	 if ((XGL_IS_EQUAL (hx, hy)) && (XGL_IS_EQUAL (sx, sy))) {
	    
	    // hx *= dx;
	    float b = sx*sx + 2.0*sx*sx*hx*hx + sz*sz;
	    float root = sqrt (0.5 * (b + sqrt(b*b - 4.0*sx*sx*sz*sz)));
	    if (root > ABS(sx))
		scale_factor = 1.0 / root;
	    else
		scale_factor = 1.0 / ABS(sx);
	 }	   
	 else {
	    // float norm = mat_norm (sx*dx, sy*dy, sz*dz, hx*dx, hy*dy);
	    float norm = mat_norm (sx, sy, sz, hx, hy);
	    scale_factor = 1.0 / sqrt (norm);
	 }
	 
      }
      
      // Ignore the Z scale component for patch combination check
      inv_comb_scale = XGL_MAX (sx, sy);
   }
   
   else {		// Perspective transform
	 
      float xmin, xmax, ymin, ymax, zmin, zmax;
      CONTEXT->inq_vdc_window (xmin, xmax, ymin, ymax, zmin, zmax);
   
      float invsx = 1.0 / sx;
      float invsy = 1.0 / sy;
      
      float tx, ty;
      CONTEXT->inq_Gtr (tx, ty);
      
      // Get the window on Z=0 plane
      xmax = invsx * (1.0 - tx);
      xmin = - invsx * tx;
      ymax = invsy * (1.0 - ty);
      ymin = - invsy * ty;
      
      float hx = (ABS(xmax) > ABS(xmin)) ? ABS(xmax) : ABS(xmin);
      float hy = (ABS(ymax) > ABS(ymin)) ? ABS(ymax) : ABS(ymin);
      xy_max = (hx > hy) ? hx : hy;
      float xy_min_size = (ABS(xmax - xmin) < ABS(ymax - ymin)) ?
		           ABS(xmax - xmin) : ABS(ymax - ymin);
      
      // Select the largest scale factor of G in x and y
      float sxy = (ABS(sx) > ABS(sy)) ? ABS(sx) : ABS(sy);
      
      // Compute some constants needed for threshold mapping
      float q, invq;
      CONTEXT->inq_Qelems (q, invq);
      invq = 1.0 / q;
      
      sxy2 = sxy * sxy;
      zp2 = invq * invq;
      sz2 = sz * sz;
      
      // Set the z coordinates of the prp
      prpz = -invq;

      // Map VDC window's zmax and zmin to LC via (GQ)_inv
      float frontz = zmax / (sz - zmax * q);
      backz = zmin / (sz - zmin * q);

      // Make front plane to be the closest to prp
      if (ABS (backz - prpz) < ABS (frontz - prpz)) {

	 float tmp = frontz;
	 frontz = backz;
	 backz = tmp;
      }

      // Distance from front plane to prp
      dist_prp_front = ABS (frontz - prpz);

      // Map the xy_min_size to back window
      backwin_min_size = xy_min_size * ABS ((backz - prpz) / prpz);
      
   }
}


//
// Finds the norm of the matrix MtM, where M = SH for parallel transforms
//
//          [sx^2      0          hx sx^2                      ]
//   MtM =  [0         sy^2       hy sy^2                      ]
//          [hx sx^2   hy sy^2    sz^2 + hy^2 sy^2 + hx^2 sx^2 ]
//

float
XglNuView::mat_norm (float sx, float sy, float sz, float hx, float hy)
{
   // Set up the coefficients of the characteristic polynomial of
   // the MtM matrix:  det | MtM - lambda I | = 0

   float sxx = sx*sx;
   float syy = sy*sy;
   float szz = sz*sz;
   float hxx = hx*hx;
   float hyy = hy*hy;
   float a = - (sxx*(1.0+hxx) + syy*(1.0+hyy) + szz);
   float b = (sxx*syy*(1.0+hxx+hyy) + szz*(sxx+syy));
   float c = - sxx*syy*szz;

   return (CONTEXT->cubic_root (a, b, c));
}




//
// Perform the model clip testing.  If the patch/span is trivially
// accepted, clear the do_it flag.  If it is trivially rejected,
// return TRUE, else return FALSE.
//
// This function is only called when the number of model clip planes > 0
//
Xgl_boolean
XglNuView::model_clip_test (XglNuBasis *mc_ctrl, Xgl_boolean& do_it)
{
   Xgl_pt_f3d pt;                       // 3d point in MC
   Xgl_pt_f3d dir;                      // direction from model plane to point
   XglIntArr clip_vec;                  // clip vector for ctrl points
   int k;

   mc_ctrl->set_pt_dim_rat();
   clip_vec.set_dim (mc_ctrl->u_order() * mc_ctrl->v_order());

   int num_planes;
   Xgl_plane *planes;
   
   CONTEXT->inq_model_planes (num_planes, planes);
      
   clip_vec.goto_first ();
   FOR_ARRAY ((*mc_ctrl)) 

      int curbit = 0;
      
      // Get the 3d point in MC
      (*mc_ctrl)().dump_3d_point (pt);
      
      for (k = 0; k < num_planes; k++) {
      
	 // Get the direction from the model clip plane to the current point
	 XGL_VECTOR_COMPUTE (planes[k].pt, pt, dir);

	 if (XGL_SCALAR_PRODUCT (dir, planes[k].normal) < 0.0) {

	    // point is outside
	    curbit |= (1 << k);
	 }
      }
      clip_vec() = curbit;
      clip_vec.goto_next();

   END_FOR_ARRAY

   // Construct the bit vector consisting of #planes 1's
   int totbit = 0;
   for (k = 0; k < num_planes; k++)
       totbit |= (1 << k);
   
   return (check_clip_vec (clip_vec, do_it, totbit));
}
      
//
// Find out whether the patch/span is trivially accepted, trivially rejected,
// or properly clipped.  Function returns TRUE if rejected, FALSE otherwise.
// The do_it flag is set to FALSE, if accepted, TRUE otherwise
//
Xgl_boolean
XglNuView::check_clip_vec (XglIntArr& clip_bitvec, Xgl_boolean& do_it, int totbit)
{
    // Check if all ctrl points are accepted.  This happens if
    // all clip vectors are 0.

    do_it = FALSE;
    FOR_ARRAY (clip_bitvec)
       if ((totbit & clip_bitvec()) != 0) {
	  do_it = TRUE;
          break;
       }
    END_FOR_ARRAY

    if (!do_it)                  // trivially accepted
       return FALSE;
    
    // Check if all ctrl points lie to one side of some
    // clipping plane.  This happens if the AND (&) of all bit
    // vectors is non-zero

    FOR_ARRAY (clip_bitvec)
	totbit = totbit & clip_bitvec();
	if (totbit == 0) {
	   // properly clipped
	   // do_it is already set to TRUE
	   return FALSE;
	}
    END_FOR_ARRAY
	
    return TRUE;                 // trivially rejected
}


//
// Perform the view clip testing.  If the patch/span is trivially
// accepted, clear the do_it flag.  If it is trivially rejected,
// return TRUE, else return FALSE.
//
Xgl_boolean
XglNuView::view_clip_test (XglNuBasis *cc_ctrl,
			   XglIntArr *clip_bitvec,
			   Xgl_boolean& do_it,
			   Xgl_boolean& do_subdiv)
{
    cc_ctrl->set_pt_dim_rat();
    clip_bitvec->goto_first ();

    FOR_ARRAY ((*cc_ctrl))

       int curbit = 0;
       float x, y, z, w;
    
       (*cc_ctrl)().dump_4d_point (x, y, z, w);

       float aw = ABS(w);

       if (ABS(x) > aw) {
	  if (x < 0.0)
	      curbit |= 01;
	  else
	      curbit |= 02;
       }
       if (ABS(y) > aw) {
	  if (y < 0.0)
	      curbit |= 04;
	  else
	      curbit |= 010;
       }
       if (ABS(z) > aw) {
	  if (z < 0.0)
	      curbit |= 020;
	  else
	      curbit |= 040;
       }

       // Check for possible patch subdivision
       float w_guard = w * XGL_NU_CLIP_GUARD;

       if (!do_subdiv && ((x > w_guard) || (x < -w_guard) ||
			  (y > w_guard) || (y < -w_guard) ||
			  (z > w_guard) || (z < -w_guard)))
	   do_subdiv = TRUE;

       (*clip_bitvec)() = curbit;
       clip_bitvec->goto_next();

    END_FOR_ARRAY

    // Don't subdivide if the view is not canonical
    if (! CONTEXT->is_canonical())
       do_subdiv = FALSE;

    // Use the given clip flags
    return (check_clip_vec (*clip_bitvec, do_it, CONTEXT->inq_clip_flags()));
}
	    
//
// Perform the 2d view clip testing (for 2d NURBS curves only).
// If the span is trivially
// accepted, clear the do_it flag.  If it is trivially rejected,
// return TRUE, else return FALSE.
//
Xgl_boolean
XglNuView::view_clip_test2d (XglNuBasis *cc_ctrl,
			     XglIntArr *clip_bitvec,
			     Xgl_boolean& do_it)
{
    cc_ctrl->set_pt_dim_rat();
    clip_bitvec->goto_first ();

    FOR_ARRAY ((*cc_ctrl))

       int curbit = 0;
       Xgl_pt_f2d pnt;
    
       (*cc_ctrl)().dump_2d_point (pnt);

       if (pnt.x < -1.0)
	   curbit |= 01;
       else if (pnt.x > 1.0)
	   curbit |= 02;
       
       if (pnt.y < -1.0)
	   curbit |= 04;
       else if (pnt.y > 1.0)
	   curbit |= 010;
       
       (*clip_bitvec)() = curbit;
       clip_bitvec->goto_next();

    END_FOR_ARRAY

    // Use the given clip flags
    return (check_clip_vec (*clip_bitvec, do_it, CONTEXT->inq_clip_flags()));
}

//
// Check if the patch is wrongfacing.  If so, return TRUE, else return FALSE.
// If the whole patch is rightfacing, clear the do_it flag.
//
Xgl_boolean
XglNuView::normal_cone_test (Xgl_nu_normal_cone *normal_cone,
			     Xgl_boolean& do_it,
			     Xgl_boolean& do_silh,
			     int& face_flag)
{
    Xgl_pt_f3d viewdir_front, viewdir_back;
    Xgl_pt_f3d mc_eye;

    if (XGL_IS_LESSER(normal_cone->angsin2, 0.0))
	// normal cone spans more than a half-space
	return FALSE;

    // TODO: turn off the lights if they have no influence on the patch
    // For each light:
    //   Find the direction to front and back apexes
    //   face_flag = cone_faceness (normal_cone, dir_front, dir_back);
    //   if (((cull_mode == XGL_CULL_FRONT) && (face_flag == 1)) ||
    //       ((cull_mode == XGL_CULL_BACK) && (face_flag == -1)))
    //          turn off this light
    // endfor

    // Find the view direction (to the eye point)
    
       
    // get MC eyepoint (or direction) from context
    CONTEXT->inq_mc_eyepoint (mc_eye);

    if (CONTEXT->is_perspective()) {
	  
       XGL_VECTOR_COMPUTE (normal_cone->apex_front, mc_eye, viewdir_front);
       XGL_VECTOR_COMPUTE (normal_cone->apex_back, mc_eye, viewdir_back);
	  
       face_flag = cone_faceness (normal_cone, viewdir_front, viewdir_back);
    }
    else {     // parallel transform
	 
       // Need direction from the object to the eyepoint
       viewdir_front.x = -mc_eye.x;
       viewdir_front.y = -mc_eye.y;
       viewdir_front.z = -mc_eye.z;
	  
       face_flag = cone_faceness (normal_cone, viewdir_front, viewdir_front);
    }
    
    // Clear SILHOUETTE EDGE flag if in either areas
    if (face_flag != XGLI_PROCESS_FLAG_FACE_DIST)
       do_silh = FALSE;
    
    // Now determine how patch is facing
    Xgl_surf_cull_mode cull_mode = CONTEXT->inq_face_cull();

    if (cull_mode == XGL_CULL_FRONT) {

       if (face_flag == XGLI_PROCESS_FLAG_FRONT_FACING)
          // wrongfacing
	  return TRUE;
       else if (face_flag == XGLI_PROCESS_FLAG_BACK_FACING) {
	  // rightfacing
	  do_it = FALSE;
	  return FALSE;
       }
       else
	  // unknown
	  return FALSE;
    }

    else if (cull_mode == XGL_CULL_BACK) {

       if (face_flag == XGLI_PROCESS_FLAG_BACK_FACING)
          // wrongfacing
	  return TRUE;
       else if (face_flag == XGLI_PROCESS_FLAG_FRONT_FACING) {
	  // rightfacing
	  do_it = FALSE;
	  return FALSE;
       }
       else
	  // unknown
	  return FALSE;
    }

    else 
       // no culling
       return FALSE;
    
}

//
// Return the position of the vector to the front and back area apexes
// in relationship to the cone.
//
int
XglNuView::cone_faceness (Xgl_nu_normal_cone *normal_cone,
			  Xgl_pt_f3d& dir_front,
			  Xgl_pt_f3d& dir_back)
{
   float scalprod, scalprod2, dirlen2;
   
   // angsin2 is the square of the sine of the seminagle of the normal cone,
   // which is equal to the square of the cosine of the semiangle of front and
   // backfacing cones.  View direction is inside the front/back area
   // if the angle between
   // the cone axis and view direction is smaller than the semiangle,
   // i.e. the square of the cosine of this angle is greater than angsin2.
   
   // Test for front-facing area first
   
   scalprod = XGL_SCALAR_PRODUCT (dir_front, normal_cone->avedir);
   if (XGL_IS_GREATER (scalprod, 0.0)) {
	 
      scalprod2 = scalprod * scalprod;
      dirlen2 = XGL_SCALAR_PRODUCT (dir_front, dir_front);
      if (XGL_IS_GREATER (scalprod2, dirlen2 * normal_cone->angsin2))
	  return XGLI_PROCESS_FLAG_FRONT_FACING;
   }

   // Now test for backfacing area
      
   scalprod = XGL_SCALAR_PRODUCT (dir_back, normal_cone->avedir);
   if (XGL_IS_LESSER (scalprod, 0.0)) {
	 
      scalprod2 = scalprod * scalprod;
      dirlen2 = XGL_SCALAR_PRODUCT (dir_back, dir_back);
      if (XGL_IS_GREATER (scalprod2, dirlen2 * normal_cone->angsin2))
	  return XGLI_PROCESS_FLAG_BACK_FACING;
   }

   // Neither of the areas
   return XGLI_PROCESS_FLAG_FACE_DIST;
}

//
// Return the normalized view direction from the current point
//
void
XglNuView::compute_viewdir (Xgl_pt_f3d& curpt, Xgl_pt_f3d& viewdir)
{
   // get WC eyepoint (or direction) from context
   Xgl_pt_f3d eyepoint;
   CONTEXT->inq_lc_eyepoint (eyepoint);

   if (CONTEXT->is_perspective()) {

      XGL_VECTOR_COMPUTE (curpt, eyepoint, viewdir);
      XglIsqrt::normalize (viewdir);
   }

   else {     // parallel transform

      // Need direction from the object to the eyepoint
      viewdir.x = -eyepoint.x;
      viewdir.y = -eyepoint.y;
      viewdir.z = -eyepoint.z;
   }
}


