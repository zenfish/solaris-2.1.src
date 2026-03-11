/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSegTrim.cc	1.15	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuSegTrim.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jan 31 11:59:39 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 18:03:14 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuSegTrim
 *
 * XglNuSegTrim ---> XglNuSegLin
 *              ---> XglNuSegBez
 *
 ************************************************************************/

// includes
#include "NuSegTrim.h"


// Clamp a parameter space point to within the range [0,1]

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

XglNuSegTrim::XglNuSegTrim ()
   : u_state (XGL_NU_STATE_SAME), v_state (XGL_NU_STATE_SAME),
     edge_flag (XGL_NU_EDGE_INTERNAL)
{
}

XglNuSegTrim::~XglNuSegTrim ()
{
}


void
XglNuSegTrim::create (const Xgl_pt_f2d& pt1,
		      Xgl_nu_edge_flag edge_flag1 /*= XGL_NU_EDGE_INTERNAL*/,
		      Xgl_nu_trim_state u_state1 /*= XGL_NU_STATE_SAME*/,
		      Xgl_nu_trim_state v_state1 /*= XGL_NU_STATE_SAME*/)

{
   
   edge_flag = edge_flag1;
   u_state = u_state1;
   v_state = v_state1;
   
   // Set the coordinates. Clamp to [0,1]

   if (XGL_NU_PARAM_CLAMP_PT (pt1, inq_pt())) {

      ERROR->error (XGL_NE_TRIMCURVE_OUT_OF_01, "XglNuSegTrim::create");
      ERROR->recover (XGL_NE_TRIMCURVE_CLAMP_01);
   }
  
}


//
// Set states
//

void
XglNuSegTrim::set_states (Xgl_nu_trim_state u_state1,
			  Xgl_nu_trim_state v_state1)
{
   u_state = u_state1;
   v_state = v_state1;
}

// 
// Given a start point and another point, compute the U & V states of the
// segment in between. If using left-handedness property, "shift" line to
// the left to resolve zero-slope cases, else shift to right
//

void
XglNuSegTrim::compute_states (Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2,
			      Xgl_nu_trim_state& u_state,
			      Xgl_nu_trim_state& v_state,  // output
			      Xgl_boolean& same_u,
			      Xgl_boolean& same_v,         // output
			      Xgl_boolean handle_same_states /*=TRUE*/)
                                  // If U/V states are SAME, set them to 
                                  // INC/DEC based on orientation
			                       
{

   same_u = FALSE;
   same_v = FALSE;
   
   if (XGL_IS_LESSER (pt2.x, pt1.x)) u_state = XGL_NU_STATE_DEC;
   else
      if (XGL_IS_GREATER (pt2.x, pt1.x)) u_state = XGL_NU_STATE_INC;

   else {
      u_state = XGL_NU_STATE_SAME;
      same_u = TRUE;
   }
      

   if (XGL_IS_LESSER (pt2.y, pt1.y)) v_state = XGL_NU_STATE_DEC;
   else
      if (XGL_IS_GREATER (pt2.y, pt1.y)) v_state = XGL_NU_STATE_INC;

   else {
      v_state = XGL_NU_STATE_SAME;
      same_v = TRUE;
   }


   // Tilt horizontal and vertical lines to the left
   // So even though there is no change in U/V values,
   // we have an INC/DEC state.
   // This avoids having to handle equalities as special cases. 

   if (handle_same_states && ! (same_u && same_v)) {

      if (same_u)
	  u_state = XGL_NU_OPP_LIN_STATE (v_state);
      else if (same_v)
	  v_state = u_state;
   }

   
} // compute_states




       
// 
// Find if the U/V states changed between this XglNuSegTrim and the next
// 

Xgl_boolean
XglNuSegTrim::is_opposite (XglNuSegTrim& other)
{
   return (inq_end_u_state() != other.inq_start_u_state() ||
	   inq_end_v_state() != other.inq_start_v_state());
}






// 
// Transform from global B-spline coordinates to patch coordinates
// 

void
XglNuSegTrim::xform_param (Xgl_nu_trim_state v_state, // INC/DEC in V
			  float umin, float vmin,     // Lower corner of patch
			  float urange,               // umax - umin
			  float vrange,               // vmax - vmin
			  XglNuSegTrim *next_seg,     // Next segment
			  XglNuSegTrim *result)       // pre-allocated result

{

   // If V state is XGL_NU_STATE_DEC, take param point only from next seg.
   // If XGL_NU_STATE_INC, ignore next seg
   
   // Transform (u,v)
   Xgl_pt_f2d& param_pt = (v_state == XGL_NU_STATE_INC) ?
       inq_pt() : next_seg->inq_pt();
   
   result->set_pt ((param_pt.x - umin) / urange,
                   (param_pt.y - vmin) / vrange);

   // Set the U/V states (if original V state is DEC, then reverse U state)
   // The new V state is always INC
   result->u_state = (v_state == XGL_NU_STATE_INC) ?
       u_state : XGL_NU_OPP_LIN_STATE (u_state);
   result->v_state = XGL_NU_STATE_INC;

   result->edge_flag = edge_flag;

}




// 
// The following are external functions that are called by binary search
// and list insert routines.
// Each of these take two TrimSegments, and return -1, 0, or 1, depending
// on whether the first one is "lesser", "equal" or "greater" than the
// second one.
//


//
// Compare two trim segments for U value. This is used in
// Bsearching an array of linear segments. 
// Segments could be either increasing or decreasing in U direction
//
      
int
XglNuSegTrim::ptr_compare_u (void *seg1, void *seg2)
{
      
   XglNuSegTrim *s1 = *(Xgl_nu_trim_segment_ptr *) seg1;
   XglNuSegTrim *s2 = *(Xgl_nu_trim_segment_ptr *) seg2;

   if (XGL_IS_GREATER (s1->inq_u(), s2->inq_u()))

       return (s1->inq_u_state() == XGL_NU_STATE_INC) ?
          1 : -1;
   
   else if (XGL_IS_LESSER (s1->inq_u(), s2->inq_u()))

       return (s1->inq_u_state() == XGL_NU_STATE_INC) ?
	  -1 : 1;
	  
   else
      return 0;

} // ptr_compare_u




//
// Compare two Trimear segments for V value. This is used in
// Bsearching an array of Trimear segments. 
//
      
      
int
XglNuSegTrim::ptr_compare_v (void *seg1, void *seg2)
{
      
   XglNuSegTrim *s1 = *(Xgl_nu_trim_segment_ptr *) seg1;
   XglNuSegTrim *s2 = *(Xgl_nu_trim_segment_ptr *) seg2;

   if (XGL_IS_GREATER (s1->inq_v(), s2->inq_v()))

      return (s1->inq_v_state() == XGL_NU_STATE_INC) ?
         1 : -1;

   else if (XGL_IS_LESSER (s1->inq_v(), s2->inq_v()))

      return (s1->inq_v_state() == XGL_NU_STATE_INC) ?
         -1 : 1;

   else
      return 0;

} // ptr_compare_v





//
// Transform the param space point according to subdivision
//

void
XglNuSegTrim::xform_subdiv (int u_loc, int v_loc)
{
   // Transform the point
   xform_subdiv_point (inq_pt(), u_loc, v_loc);
}


//
// Transform the point.  The loc flag could be -1 or +1.  If -1, the point
// is in the left (bottom) half, else in the right (top) half.
//

void
XglNuSegTrim::xform_subdiv_point (Xgl_pt_f2d& point, int u_loc, int v_loc)
{
   if (u_loc < 0)
       point.x *= 2.;
   else
       point.x = 2.*point.x - 1.;
   
   if (v_loc < 0)
       point.y *= 2.;
   else
       point.y = 2.*point.y - 1.;
}

 
