/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimCurve.cc	1.14	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimCurve.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 09:45:48 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 18:03:15 1992 by Srikanth Subramaniam
 *
 * Implementation of TrimCurve.cc
 *
 ************************************************************************/

// includes
#include "NuBasisUniBez.h"
#include "NuSpan.h"
#include "NuTrimCurve.h"
#include "ArrTp.h"
#include "NuSegLin.h"
#include "NuSegBez.h"
#include "NuStepTCurve.h"
#include "NuThresholds.h"
#include "ArrTp.h"


static const float XGL_NU_PARAM_CLAMP_EPS = 1.E-3;

static inline Xgl_boolean
XGL_NU_PARAM_CLAMP_PT (const Xgl_pt_f2d& in_pt,
		       Xgl_pt_f2d& out_pt)
{
   Xgl_boolean x_is_clamped = XGL_CLAMP_RANGE (in_pt.x, out_pt.x, 0., 1.,
					      XGL_NU_PARAM_CLAMP_EPS);
   Xgl_boolean y_is_clamped = XGL_CLAMP_RANGE (in_pt.y, out_pt.y, 0., 1.,
					       XGL_NU_PARAM_CLAMP_EPS);

   return x_is_clamped || y_is_clamped;
}



// 
// Constructors
// 

XglNuTrimCurve::XglNuTrimCurve (const int order1, 	 // order
				XglNuPointArr *deboor1,  // deBoor pts
				XglFloatArr *fknots1,     // Flat knot sequence
				float tstart1 /*= 0.0*/, // parameter range
				float tend1   /*= 1.0*/,
				Xgl_boolean edge_flag1      /*= FALSE*/,
				XglNuStepTCurve *step_anal1 /*=NULL*/)
				                         // Approx criteria
		      
   : XglNuPcSpan (order1, deboor1, fknots1, tstart1, tend1),
     edge_flag (edge_flag1),
     step_anal (NULL)

{

   // Check whether knot sequence is non-decreasing
   XglNuKnotArr::check_non_dec (*fknots1, XGL_NE_TRIMCURVE_KNOT_DEC);
   
   // Create approx criteria
   if (step_anal1)
       step_anal = new XglNuStepTCurve (*step_anal1);
   else 
       step_anal =
       new XglNuStepTCurve (XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,
			    (order == 2) ? 1. : (float) XGL_NU_DEF_NUM_STEPS);

   // Check the input
   check_input ();
   if (ERROR->occured ()) return;

   
   // Set up the Bezier pieces
   XglNuPcSpan::set_up_pieces ();
   for (int i=0; i < npieces; i++)
       pieces[i] = new XglNuSpan;

   // Compile the information for traversal
   compile ();
   if (ERROR->occured()) return;

}


XglNuTrimCurve::~XglNuTrimCurve ()
{
   DELETE (step_anal);
}




// 
// Check the input (basically the same as in a general B-spline),
// except for error messages.
// 

void
XglNuTrimCurve::check_input ()
{
   
   // Check if order is consistent with  # ctrl points and knots

   check_order (order, deboor->inq_dim(),
		knots->sum_multiplicities(),
		XGL_NE_TRIMCURVE_NCTRL,
		XGL_NE_TRIMCURVE_ORDER_INCONSISTENT);


   // Check the validity of parameter range
   check_param_range (XGL_NE_TRIMCURVE_PARAM_INCONSISTENT);

   // Check whether all rational weights have proper sign
   deboor->check_sign_weights (XGL_NE_TRIMCURVE_SIGN_WEIGHTS);

   // Check the minimum order
   if (order < 2)
       ERROR->error (XGL_NE_TRIMCURVE_ORDER_LT_2,
		     "XglNuTrimCurve::check_input");

   // Check the maximum order
   if (deboor->inq_rat()) {

      if (order > XGL_NU_MAX_TRIMCURVE_RAT_ORD)
	 ERROR->error (XGL_NE_TRIMCURVE_MAX_RAT_ORDER_EXCEEDED,
		       "XglNuTrimCurve::check_input");
   }
   else {

      if (order > XGL_NU_MAX_TRIMCURVE_POLY_ORD)
	 ERROR->error (XGL_NE_TRIMCURVE_MAX_POLY_ORDER_EXCEEDED,
		       "XglNuPTrimCurve::check_input");
   }

   
   // Check if order is too high for dynamic trimming. If so, set the
   // step criteria to static
   if (step_anal->is_dynamic()) {

      int max_dyn_order = (deboor->inq_rat()) ?
	  XGL_NU_MAX_TRIMCURVE_RAT_DYN_ORD :
          XGL_NU_MAX_TRIMCURVE_POLY_DYN_ORD;

      if (order > max_dyn_order) {

	 ERROR->error (XGL_NE_TRIMCURVE_ORDER_HIGH_FOR_DYNAM_CRIT,
		       "XglNuTrimCurve::check_input");
	 ERROR->recover (XGL_NE_TRIMCURVE_USE_CONST_CRIT);
	 
	 DELETE (step_anal);
	 step_anal = new XglNuStepTCurve
	     (XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,
	      (order == 2) ? 1. : (float)XGL_NU_DEF_NUM_STEPS);
      }

   } // if step criteria is dynamic, check order


   
} // check_input





// 
// Compile a trimming B-spline.
// 

void
XglNuTrimCurve::compile ()
{
   // General compile
   XglNuPcSpan::compile ();
   if (ERROR->occured()) return;

   
}






// 
// Given a XglNuTrimCurve, and the next one in the TrimLoop, find if there is
// a gap. If so, tweak the start of the next curve to coincide with the
// end of the first
//

Xgl_boolean
XglNuTrimCurve::check_discontinuity (XglNuTrimCurve *next_curve)
{
   
   // Get the ctrl points in question
   XglNuBasisUni *this_basis = pieces[npieces-1]->inq_ctrl();
   XglNuBasisUni *next_basis = next_curve->pieces[0]->inq_ctrl();

   // Get the end points that are supposed to touch
   Xgl_pt_f2d this_pt, next_pt;
   this_basis->eval (1., this_pt);
   next_basis->eval (0., next_pt);

   
   // See if first point is out of parameter range [0,1]. If so, clamp

   if (XGL_NU_PARAM_CLAMP_PT (this_pt, this_pt)) {

      ERROR->error (XGL_NE_TRIMCURVE_OUT_OF_01,
		    "XglNuTrimCurve::check_discontinuity");
      ERROR->recover (XGL_NE_TRIMCURVE_CLAMP_01);

      this_basis->set_pt_dim_rat();
      this_basis->last_elem().set_x (this_pt.x);
      this_basis->last_elem().set_y (this_pt.y);
   }
   
      
   // If the points are not touching, tweak the start of the next basis to
   // coincide with the end of the first
   
   if (XGL_IS_EQUAL_PT (this_pt, next_pt))
       return FALSE;

   else {

      ERROR->error (XGL_NE_TRIMCURVE_LOOP_NOT_CONT,
		    "XglNuTrimCurve::check_discontinuity");
      ERROR->recover (XGL_NE_ADJUST_TRIM_CURVE);

      next_basis->set_pt_dim_rat();
      next_basis->first_elem().set_x (this_pt.x);
      next_basis->first_elem().set_y (this_pt.y);

      return TRUE;
   }
   
} // check_discontinuity




//
// Given two Points, generate a XglNuTrimCurve (of order 2) between them
//
// 
// static XglNuTrimCurve *
// XgliNewTrimLine (Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2)
// 
// {
//    // DeBoor points
//    XglNuPointArr *deb = new XglNuPointArr;
//    deb->set_dim (2, XGL_NU_NONRATIONAL, 2);
//    
//    (*deb)(0) = XglNuPoint (pt1.x, pt1.y, XGL_NU_NONRATIONAL);
//    (*deb)(1) = XglNuPoint (pt2.x, pt2.y, XGL_NU_NONRATIONAL);
// 
//    // Knots
//    XglFloatArr *knots = new XglFloatArr;
//    knots->set_dim (4);
//    (*knots)(0) = (*knots)(1) = 0.;
//    (*knots)(2) = (*knots)(3) = 1.;
// 
//    // Approx criteria
//    XglNuStepTCurve *step_anal =
//        new XglNuStepTCurve (XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,
// 			    2);
//    
//    // Construct a trim curve
//    XglNuTrimCurve *new_curve = new XglNuTrimCurve (2, deb, knots, 
// 						   0., 1., TRUE,
// 						   step_anal);
// 					 
// 
//    // Cleanup
//    DELETE (deb);
//    DELETE (knots);
//    DELETE (step_anal);
// 
//    return new_curve;
// }




//
// For a trimming B-spline curve, get the total number of 
// Bezier/linear segments
//

int
XglNuTrimCurve::get_num_segments ()
{
   // If the trimming approx criterion is dynamic, of if the
   // curve is piecewise linear, # segments = # Bezier pieces
   // Else use the static approx criteria

   if (order == 2 || step_anal->is_dynamic())
       return npieces;

   else if (step_anal->is_static()) {
      
      int num_segments = 0;
      for (int i=0; i < npieces; i++)
	  num_segments +=
	     step_anal->get_nsteps_static (pieces[i]->inq_trimrange());
      return num_segments;
   }
   
   else
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuTrimCurve::get_num_segments");

}

       


// 
// Generate TrimSegments (linear/Bezier) for this curve. These TrimSegments
// will form part of a contiguous array for a trimming loop.
// 1. If order is 2, generate LinSegments out of the Bezier pieces
// 2. If criterion is STATIC, tessellate each Bezier piece, and
//    generate LinSegments
// 3. If criterion is DYNAMIC, generate BezSegments, one for each Bezier piece
//

void
XglNuTrimCurve::gen_segments (Xgl_nu_trim_segment_ptr *& curr_segment)

{

   deboor->set_pt_dim_rat();

   Xgl_nu_edge_flag trim_edge_flag = (edge_flag) ?
       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_EXTERNAL_OFF;
   
   // Create LinSegments if piecewise-linear to start with, or if approx
   // criterion is static
   
   if (order == 2 || step_anal->is_static()) {

      // Tessellate each Bezier piece, and create LinSegments.
      // If U/V states of these LinSegments are SAME, keep them as is.
      
      for (int i=0; i < npieces; i++) {

	 int nsteps = (order == 2) ?
	     1 : step_anal->get_nsteps_static (pieces[i]->inq_trimrange());

	 STATIC_ARRAY (XglNuPtF2dArr, tess_pts);
	 pieces[i]->inq_ctrl()->eval (nsteps, tess_pts);

	 for (int j=0; j < nsteps; j++) {
	    *curr_segment = new XglNuSegLin (tess_pts(j), tess_pts(j+1),
					     trim_edge_flag, FALSE);
	    curr_segment++;
	 }
	 
      } // for each Bezier piece
      
   } // create LinSegments
   

   // Else create BezSegments, one for each Bezier piece in TrimCurve
   // If U/V states of these BezSegments are SAME, keep them as is.
   
   else { 

      float size_threshold = step_anal->get_size_threshold();
      for (int i=0; i < npieces; i++)
	  *curr_segment++ = new XglNuSegBez (pieces[i]->inq_ctrl(),
					     size_threshold,
					     trim_edge_flag, FALSE);
      
   } // create BezSegments

   
}






