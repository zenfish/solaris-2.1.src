/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSpanNurb.cc	1.22	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuSpanNurb.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 23 16:58:41 1992 by Leon Shirman
 * Last Modified: Sun Oct 18 16:19:23 1992 by Leon Shirman
 *
 * Implementation of NurbSpan
 *
 ***********************************************************************/


// Includes

#include "NuSpanNurb.h"
#include "NuBasisUniBez.h"
#include "ArrTp.h"
#include "NuWireFrame.h"
#include "NuContext.h"
#include "NuStepCurve.h"
#include "NuThresholds.h"
#include "NuWireGcache.h"

XglIntArr *XglNuSpanNurb::clip_bitvec = NULL;



// Constructors

XglNuSpanNurb::XglNuSpanNurb ()
   : lc_ctrl (NULL), gcache (NULL),
     is_rejected (FALSE), tess_changed (TRUE)
{

   static Xgl_boolean first_time = TRUE;
   if (first_time) {
       first_time = FALSE;

       STATIC_ARRAY (XglIntArr, clip_bitvec_stat);
       clip_bitvec = &clip_bitvec_stat;
   }

   // Initialize #steps for proper check for tess_changed
   nsteps = -1;

}


XglNuSpanNurb::~XglNuSpanNurb ()
{
}



void
XglNuSpanNurb::compile()
{
   compute_deriv_bounds();
}


      

// 
// Compute derivative bounds of control points. Find bounds on U and UU
// derivatives. These are used in step size determination.
//
// In the polynomial case, the basis is degree elevated to twice the degree,
// then the derivatives and their bounds are computed.
// In the rational case, if the weights are about same, the surface will
// "close" to the polynomial surface obtained by dividing by W. Hence,
// degree-elevate to 2 times the degree, divide by W, and compute derivatives
// and their bounds.
// If the weights are not close, then the costly step of computing rational
// derivatives must be performed.
// The degree-elevation is useful, because it produces tighter convex
// hulls. This leads to smaller derivative bounds, smaller number of steps,
// and, finally, to smaller number of rendered polylines.
//

void
XglNuSpanNurb::compute_deriv_bounds ()
{
   STATIC_ARRAY (XglNuBasisUniBez, deriv);
   STATIC_ARRAY (XglNuBasisUniBez, deriv_elev);
   
   if (ctrl->inq_rat()) {
      
      // Get out if the degree is too high
      if (ctrl->order() > XGL_NU_MAX_CURV_RAT_DYN_ORD)
	 return;
      
      // Optimization for faster derivative computation
      if (ctrl->small_weights ()) {
	 
	 // Degree-elevate to 2 times original degree
	 ctrl->degelev (2, deriv_elev);
	 
	 // Divide everything by w and make the basis polynomial
	 deriv_elev.wdivide ();
	 
	 deriv_elev.deriv (deriv);
	 deriv1_bound = deriv.bound ();
	 
	 deriv_elev.deriv2 (deriv);
	 deriv2_bound = deriv.bound ();
	 
      } // if rational, small weights
      
      else {
	 // compute the usual rational derivatives
	 
	 ctrl->deriv (deriv);
	 deriv1_bound = deriv.bound ();
	 
	 ctrl->deriv2 (deriv);
	 deriv2_bound = deriv.bound ();
	 
      } // if rational, not small weights
	  
   } // if rational
   
   else { // polynomial
      
      // degree-elevate poly derivatives to twice the degree
      // (if the order is not too large)

      if (ctrl->order() <= XGL_NU_MAX_DERIV_ELEV_ORD) {
	 
	 ctrl->deriv (deriv);
	 deriv.degelev (2, deriv_elev);
	 deriv1_bound = deriv_elev.bound ();
      
	 ctrl->deriv2 (deriv);
	 deriv.degelev (2, deriv_elev);
	 deriv2_bound = deriv_elev.bound ();
      }
      else {
	 ctrl->deriv (deriv);
	 deriv1_bound = deriv.bound ();
      
	 ctrl->deriv2 (deriv);
	 deriv2_bound = deriv.bound ();
      }
      
   } // if polynomial
   
} // compute_deriv_bounds


//
// Initialize the clip vector
//
void
XglNuSpanNurb::init_clipvec (int dim)
{
   clip_bitvec->set_dim (dim);

   FOR_ARRAY ((*clip_bitvec)) 

      (*clip_bitvec)() = 0;
   
   END_FOR_ARRAY
}



//
// Perform the pipeline on the 3d span.  This also includes getting
// the number of steps.  See the 3D Pipeline document by W. Donovan
// and S. Abi-Ezzi.  Returns true if patch is rejected
//
Xgl_boolean
XglNuSpanNurb::pipeline (int& nsteps1,
			 XglNuSpanNurb *left_span,
			 Xgl_nu_gcache_mode gc_mode)
{
   
   // Set the clipping flags
   Xgl_boolean do_model_clipping = CONTEXT->inq_model_clipping();
   Xgl_boolean do_view_clipping = CONTEXT->inq_view_clipping();

   // Initialize the clip vector
   init_clipvec (ctrl->inq_dim());
   
   // First, do model clip testing
   if (do_model_clipping) {
      if (CONTEXT->nurbsview->model_clip_test (
	  ctrl, do_model_clipping))
	     return TRUE;
   }

   Xgl_boolean left_exists = (left_span == NULL) ?
       FALSE : (! left_span->is_rejected);

   Xgl_boolean copy_pttype;

   // Now, do view clip testing
   Xgl_boolean ctrl_in_cc = FALSE;
   if (do_view_clipping && (gc_mode != XGL_NU_GCACHE_STATIC)) {
      ctrl_in_cc = TRUE;

      // If V is perspective, the resulting CC points will be 4D even
      // if MC points are 3D.  Otherwise, CC points are the same as MC points
      if (CONTEXT->is_perspective()) {
	 cc_ctrl->set_order (4, XGL_NU_RATIONAL, ctrl->order());
	 copy_pttype = FALSE;
      }
      else
	 copy_pttype = TRUE;	
	 
      ctrl->transform (CONTEXT->inq_CVM(), *cc_ctrl, copy_pttype,
		       left_exists ? left_span->cc_ctrl : NULL);

      // no subdivision for curves (so don't check)
      Xgl_boolean dummy = TRUE;   
      if (CONTEXT->nurbsview->view_clip_test (cc_ctrl, clip_bitvec,
					      do_view_clipping, dummy))
	 return TRUE;
   }

   // Transform control points to LC
   if (ctrl_in_cc && CONTEXT->is_canonical()) {
   
      // If V is perspective, and MC points are 3D, then the LC points
      // are 3D even though CC points are 4D.  If V is parallel, LC
      // points are the same as CC points
      if (CONTEXT->is_perspective()) {
	 lc_ctrl->set_order (ctrl->inq_pt_dim(), ctrl->inq_rat(),
			     ctrl->order());
	 lc_ctrl->set_pt_dim_rat ();
	 copy_pttype = FALSE;
      }
      else
	 copy_pttype = TRUE;
	 
      cc_ctrl->transform (CONTEXT->inq_CGQ_inv(), *lc_ctrl, copy_pttype,
			  left_exists ? left_span->lc_ctrl : NULL);
   }
   else
      ctrl->transform (CONTEXT->inq_EM(), *lc_ctrl, TRUE,
		       left_exists ? left_span->lc_ctrl : NULL);
   
   // Get the # steps
   CONTEXT->step_anal_curve->get_num (this, nsteps1);

   // Set the view flags hints
   view_flags = (do_view_clipping ? XGLI_PROCESS_FLAG_VIEW_CLIP : 0) |
                (do_model_clipping ? XGLI_PROCESS_FLAG_MODEL_CLIP : 0);

   return FALSE;
}

//
// Perform the pipeline on the 2d span.  This also includes getting
// the number of steps.  2d curves are output in DC coordinate system.
//

Xgl_boolean
XglNuSpanNurb::pipeline2d (int& nsteps1,
			   XglNuSpanNurb *left_span,
			   Xgl_nu_gcache_mode gc_mode)
{
   
   // Set the clipping flags
   Xgl_boolean do_view_clipping = CONTEXT->inq_view_clipping();
   
   // Initialize the clip vector
   init_clipvec (ctrl->inq_dim());
   
   Xgl_boolean left_exists = (left_span == NULL) ?
       FALSE : (! left_span->is_rejected);

   // Now, do view clip testing
   if (do_view_clipping && (gc_mode != XGL_NU_GCACHE_STATIC)) {

      ctrl->transform (CONTEXT->inq_CVM(), *cc_ctrl, TRUE,
		       left_exists ? left_span->cc_ctrl : NULL);

      if (CONTEXT->nurbsview->view_clip_test2d (cc_ctrl, clip_bitvec,
						do_view_clipping))
	 return TRUE;
      else {
	 if ((gc_mode == XGL_NU_GCACHE_NONE) ||
	     (gc_mode == XGL_NU_GCACHE_DYNAMIC))
      
	    // Transform to DC
	    cc_ctrl->transform (CONTEXT->inq_DCinv(), *lc_ctrl, TRUE,
		             left_exists ? left_span->lc_ctrl : NULL);
      }
   }
   else {
      if ((gc_mode == XGL_NU_GCACHE_NONE) ||
	  (gc_mode == XGL_NU_GCACHE_DYNAMIC))
      
	 // Transform to DC
	 ctrl->transform (CONTEXT->inq_DVM(), *lc_ctrl, TRUE,
		       left_exists ? left_span->lc_ctrl : NULL);
   }
   
   // Get the # steps
   CONTEXT->step_anal_curve->get_num (this, nsteps1);

   // Set the view flags hints
   view_flags = do_view_clipping ? XGLI_PROCESS_FLAG_VIEW_CLIP : 0;

   return FALSE;

}


//
// Initialize the tess_chaged flag.  This is called before pipeline is
// applied.  We cannot use cached data if:
// - it is the first tessellation (#steps = -1) or
// - span was rejected previously
//

void
XglNuSpanNurb::init_tess_changed ()
{
   tess_changed = FALSE;

   tess_changed |= (nsteps == -1) || is_rejected;
}


//
// Set number of steps.  Check if tessellation changed
//
void
XglNuSpanNurb::set_num_steps (int nsteps1, Xgl_boolean is_rejected1)
{
   is_rejected = is_rejected1;

   if (! is_rejected) {

      tess_changed |= (nsteps1 != nsteps);
      nsteps = nsteps1;
   }
}

//
// Tessellate a 3d Span
//

void
XglNuSpanNurb::tessellate (Xgl_boolean is_3d,
			   Xgl_nu_gcache_mode gc_mode)
{

   if (is_rejected) return;

   // Send the view flags to the wireframe object
   WIREFRAME->set_viewflags (view_flags);

   // Tessellate in 3D or 2D
   if (is_3d)
       tessellate3d (gc_mode);
   else
       tessellate2d (gc_mode);
}



void
XglNuSpanNurb::tessellate3d (Xgl_nu_gcache_mode gc_mode)

{
   
   // Compute param space value for data mapping

   STATIC_ARRAY (XglFloatArr, u_vals_arr);
   float *u_vals;

   if (CONTEXT->do_mapping()) {

      u_vals_arr.set_dim (nsteps + 1);
      
      float step = 1.0 / nsteps;
      float u = 0.0;
   
      FOR_ARRAY (u_vals_arr) {
	 xform_global (u, u_vals_arr());
	 u += step;
      } END_FOR_ARRAY

      u_vals = u_vals_arr.dump();	  
   }

   else
       u_vals = NULL;
   

   // Array to hold evaluated points
   STATIC_ARRAY (XglNuPtF3dArr, points);

   switch (gc_mode) {
      
    case XGL_NU_GCACHE_NONE:
    case XGL_NU_GCACHE_DYNAMIC:

      lc_ctrl->eval (nsteps, points);
      break;
    
    case XGL_NU_GCACHE_COMBINED:

      // Tessellate only if necessary, and in MC space
      if (tess_changed) {
	 gcache->init (1);
	 inq_mc_ctrl()->eval (nsteps, points);
      }
      else {
	 gcache->tessellate (view_flags);
	 return;
      }
      break;

    case XGL_NU_GCACHE_STATIC:
      inq_mc_ctrl()->eval (nsteps, points);
      break;
      
    default:
      break;
   }


   // Draw (or store) curve
   WIREFRAME->send_array (nsteps+1, points.dump(), u_vals, gcache);
   
   // Draw the stored curve in case of COMBINED gcache
   if (gc_mode == XGL_NU_GCACHE_COMBINED)
      gcache->tessellate (view_flags);
      
} // tessellate3d



void
XglNuSpanNurb::tessellate2d (Xgl_nu_gcache_mode gc_mode)
{
   
   STATIC_ARRAY (XglNuPtF2dArr, points);

   switch (gc_mode) {
      
    case XGL_NU_GCACHE_NONE:
    case XGL_NU_GCACHE_DYNAMIC:

      lc_ctrl->eval (nsteps, points);
      break;
    
    case XGL_NU_GCACHE_COMBINED:

      // Tessellate only if necessary, and in MC space
      if (tess_changed) {
	 gcache->init (1);
	 inq_mc_ctrl()->eval (nsteps, points);
      }
      else {
	 gcache->tessellate (view_flags);
	 return;
      }
      break;

    case XGL_NU_GCACHE_STATIC:
      inq_mc_ctrl()->eval (nsteps, points);
      break;
      
    default:
      break;
   }

   // Draw (or store) curve
   WIREFRAME->send_array2d (nsteps+1, points.dump(),gcache);

   // Draw the stored curve in case of COMBINED gcache
   if (gc_mode == XGL_NU_GCACHE_COMBINED)
      gcache->tessellate (view_flags);
   
} // tessellate2d


//
//
// Transform to global B-spline coordinates
//

void
XglNuSpanNurb::set_xform (float umin1, float umax1)
{
   umin = umin1;
   urange = umax1 - umin1;
}

void
XglNuSpanNurb::xform_global (float& local_pt, float& global_pt)
{
   global_pt = local_pt * urange + umin;
}




