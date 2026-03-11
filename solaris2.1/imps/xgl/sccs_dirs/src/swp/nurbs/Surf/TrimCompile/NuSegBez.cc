/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSegBez.cc	1.19	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuSegBez.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Feb  3 14:41:11 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  6 11:16:18 1992 by Srikanth Subramaniam
 *
 * Implementation of BezSegment
 *
 ************************************************************************/

// includes
#include <new.h>
#include "NuSegBez.h"
#include "NuSegLin.h"
#include "NuBasisTrim.h"
#include "NuStepTCurve.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuSubPatch.h"



// 
// Constructors
// 

// Dummy ctr

XglNuSegBez::XglNuSegBez ()
   : ctrl (NULL), cached_lin_segs (NULL),
     deriv_bound (0.), size_threshold (0.),
     start_slope (0.), end_slope (0.),
     do_pt_only (TRUE)
{
   ctrl = new XglNuBasisTrim;
   cached_lin_segs = new XglNuSegLinArr;
}


// We are only interested in param pt. No ctrl points

XglNuSegBez::XglNuSegBez (const Xgl_pt_f2d& pt)
   : ctrl (NULL), cached_lin_segs (NULL),
     deriv_bound (0.), size_threshold (0.),
     start_slope (0.), end_slope (0.),
     do_pt_only (TRUE)
{
   ctrl = new XglNuBasisTrim;
   cached_lin_segs = new XglNuSegLinArr;

   set_pt (pt.x, pt.y);
}


// Given ctrl points and edge flag

XglNuSegBez::XglNuSegBez (XglNuBasisUniBez *ctrl1,
			  float size_threshold1,
			  Xgl_nu_edge_flag edge_flag1
			     /*= XGL_NU_EDGE_INTERNAL*/,
			  Xgl_boolean handle_same_states /*= TRUE*/)
                                  // If U/V states are SAME, set them to 
                                  // INC/DEC based on orientation

   : ctrl(NULL), cached_lin_segs (NULL),
     size_threshold (size_threshold1),			  
     deriv_bound (0.),
     do_pt_only (FALSE)			  
{
   
   // Create the Trim Bezier basis
   ctrl = new XglNuBasisTrim;
   ctrl->set_points (*ctrl1);

   cached_lin_segs = new XglNuSegLinArr;

   
   // Compute start and end states by looking at ctrl polygon. Due to 
   // end-point interpolation property of Bezier curves, the slopes of these
   // lines equals slopes of the curve at the end-points.
   
   Xgl_nu_trim_state start_u_state, start_v_state;
   Xgl_boolean did_start_u_state, did_start_v_state;
   Xgl_boolean did_end_u_state, did_end_v_state;

   compute_start_states (start_u_state, start_v_state, start_slope,
			 did_start_u_state, did_start_v_state);
   compute_end_states (end_u_state, end_v_state, end_slope,
		       did_end_u_state, did_end_v_state);

   
   // Retain SAME states if flag says dont handle them

   if (! handle_same_states) {
      
      if (!did_start_u_state) start_u_state = XGL_NU_STATE_SAME; 
      if (!did_start_v_state) start_v_state = XGL_NU_STATE_SAME; 
      if (!did_end_u_state) end_u_state = XGL_NU_STATE_SAME; 
      if (!did_end_v_state) end_v_state = XGL_NU_STATE_SAME; 
   }

   
   Xgl_pt_f2d start_pt;
   (*ctrl)(0).dump_2d_point (start_pt);

   XglNuSegTrim::create (start_pt, edge_flag1,
			 start_u_state, start_v_state);

}


// Ctr due to subdividing a parent XglNuSegBez into two

XglNuSegBez::XglNuSegBez (XglNuSegBez& parent,
			  XglNuBasisTrim *sub_ctrl,
			  Xgl_boolean is_first_sub_seg)

   : ctrl (sub_ctrl), cached_lin_segs (NULL),
     deriv_bound (parent.deriv_bound),
     size_threshold (parent.size_threshold),
     do_pt_only (FALSE)			  
{
   
   cached_lin_segs = new XglNuSegLinArr;

   // Compute states by looking at ctrl polygon. Due to 
   // end-point interpolation property of Bezier curves, the slopes of these
   // lines equals slopes of the curve at the end-points.

   Xgl_boolean did_start_u_state, did_start_v_state;
   Xgl_boolean did_end_u_state, did_end_v_state;

   Xgl_nu_trim_state start_u_state, start_v_state;

   compute_start_states (start_u_state, start_v_state, start_slope,
			 did_start_u_state, did_start_v_state);
   compute_end_states (end_u_state, end_v_state, end_slope,
		       did_end_u_state, did_end_v_state);


   // If not able to compute start and end U/V states, 
   // Simply copy states from parent start or end states
   // (depending on whether this is the first or second sub-segment
   
   if (! did_start_u_state && ! did_end_u_state) {

      start_u_state = end_u_state = (is_first_sub_seg) ?
	  parent.inq_start_u_state() : parent.inq_end_u_state();
   }

   if (! did_start_v_state && ! did_end_v_state) {
      
      start_v_state = end_v_state = (is_first_sub_seg) ?
	  parent.inq_start_v_state() : parent.inq_end_v_state();
   }
	  

   // If not able to compute both U and V states, then all control points
   // are collapsed. Copy slopes also from parent
   
   if (! did_start_u_state && ! did_start_v_state &&
       ! did_end_u_state && ! did_end_v_state) {

      start_slope = end_slope = (is_first_sub_seg) ?
	  parent.inq_start_slope() : parent.inq_end_slope();
   }
   
      

   // Create the base class (which maintains start pt & U/V states)

   Xgl_pt_f2d start_pt;
   (*ctrl)(0).dump_2d_point (start_pt);
   XglNuSegTrim::create (start_pt, parent.inq_edge_flag(),
			 start_u_state, start_v_state);

}

  


// Copy Ctr

XglNuSegBez::XglNuSegBez (const XglNuSegBez& other)
   : XglNuSegTrim (other),
     end_u_state (other.end_u_state), end_v_state (other.end_v_state),
     end_slope (other.end_slope),
     deriv_bound (other.deriv_bound),
     size_threshold (other.size_threshold),
     do_pt_only (other.do_pt_only)
{
   ctrl = (do_pt_only ) ?
       new XglNuBasisTrim : new XglNuBasisTrim (*other.ctrl);

   cached_lin_segs = new XglNuSegLinArr;
}


XglNuSegTrim *
XglNuSegBez::new_copy ()
{
   return new XglNuSegBez (*this);
}


// Dtr

XglNuSegBez::~XglNuSegBez ()
{
   DELETE (ctrl);
   DELETE (cached_lin_segs);
}




// Utility: Given two points, return the slope of the line between them
static inline float
XGL_NU_GET_SLOPE (Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2)

{
   float du = pt2.x - pt1.x;
   float dv = pt2.y - pt1.y;

   if (XGL_IS_ZERO (du)) {
      return (pt2.y > pt1.y) ?
	  XGL_NU_INFINITY : -XGL_NU_INFINITY;
   }
   else
       return (dv / du);
   
}	   




// 
// Compute start U/V states of the XglNuSegBez by loking at the ctrl
// points. Use the end-point interpolation property. Eg: the state of the line
// joining first 2 ctrl points gives the start state of the Bezier curve.
// If the state is XGL_NU_STATE_SAME, look at next pair of ctrl points
// Return FALSE if not able to compute states
//

void
XglNuSegBez::compute_start_states (Xgl_nu_trim_state& u_state,
				   Xgl_nu_trim_state& v_state,
				   float& slope,
				   Xgl_boolean& did_u_state,
				   Xgl_boolean& did_v_state)

{
   // For each line in the control polygon, compute its U/Vstate.
   // If it is XGL_NU_STATE_SAME, move onto next line.
   
   Xgl_boolean same_u, same_v;
   Xgl_nu_trim_state first_u_state, first_v_state;
   Xgl_pt_f2d pt1, pt2;
   Xgl_pt_f2d *curr_pt = &pt1;
   Xgl_pt_f2d *next_pt = &pt2;

   did_u_state = FALSE;
   did_v_state = FALSE;


   ctrl->set_pt_dim_rat();
   (*ctrl)(0).dump_2d_point (*curr_pt);
   
   for (int i=1; i < ctrl->inq_dim(); i++) {

      (*ctrl)(i).dump_2d_point (*next_pt);
      
      // Compute U/V state of current line. Also find if U/V values are same
      Xgl_nu_trim_state curr_u_state, curr_v_state;
      XglNuSegTrim::compute_states (*curr_pt, *next_pt,
				    curr_u_state, curr_v_state,
				    same_u, same_v);

      // Save result of first line, in case we need it. Also compute slope.
      // It represents the starting slope of the curve
      if (i == 1) {
	 slope = XGL_NU_GET_SLOPE (*curr_pt, *next_pt);
	 first_u_state = curr_u_state;
	 first_v_state = curr_v_state;
      }

      // If U/V state is not XGL_NU_STATE_SAME, we are done with U/V resp.
      // If both U/V states have been computed successfully, return
      if (! did_u_state && ! same_u) {
	 u_state = curr_u_state;
	 did_u_state = TRUE;
      }
      if (! did_v_state && ! same_v) {
	 v_state = curr_v_state;
	 did_v_state = TRUE;
      }
	 
      if (did_u_state && did_v_state)
	  break;
      else // go to the next line in ctrl polygon
	  SWAP (Xgl_pt_f2d *, curr_pt, next_pt);
	  
   } // for every ctrl polygon line


   // Even after looking at all ctrl points, U/V states may not be computed.
   // Set the states by using left-handedness on the first line

   if (! did_u_state)
       u_state = first_u_state;
   if (! did_v_state)
       v_state = first_v_state;

   
} // compute_start_states





// 
// Compute end U/V states of the XglNuSegBez by loking at the ctrl
// points. Use the end-point interpolation property. Eg: the state of the line
// joining last 2 ctrl points gives the end state of the Bezier curve.
// If the state is XGL_NU_STATE_SAME, look at previous pair of ctrl points
// Return FALSE if not able to compute states
//

void
XglNuSegBez::compute_end_states (Xgl_nu_trim_state& u_state,
				 Xgl_nu_trim_state& v_state,
				 float& slope,
				 Xgl_boolean& did_u_state,
				 Xgl_boolean& did_v_state)

{
   // For each line in the control polygon (starting from last one),
   // compute its U/Vstate.
   // If it is XGL_NU_STATE_SAME, move onto previous line.

   Xgl_nu_trim_state last_u_state, last_v_state;
   Xgl_pt_f2d pt1, pt2;
   Xgl_pt_f2d *curr_pt = &pt1;
   Xgl_pt_f2d *next_pt = &pt2;

   did_u_state = FALSE;
   did_v_state = FALSE;
   
   ctrl->set_pt_dim_rat();
   (*ctrl)(ctrl->inq_dim()-1).dump_2d_point (*curr_pt);
   
   for (int i=ctrl->inq_dim()-2; i >= 0; i--) {

      (*ctrl)(i).dump_2d_point (*next_pt);

      // Compute U/V state of current line. Also find if U/V values are same
      Xgl_boolean same_u, same_v;
      Xgl_nu_trim_state curr_u_state, curr_v_state;
      XglNuSegTrim::compute_states (*next_pt, *curr_pt,
				    curr_u_state, curr_v_state,
				    same_u, same_v);

      // Save result of last line, in case we need it. Also compute slope.
      // I represents the ending slope of the curve
      if (i == ctrl->inq_dim()-2) {
	 slope = XGL_NU_GET_SLOPE (*next_pt, *curr_pt);
	 last_u_state = curr_u_state;
	 last_v_state = curr_v_state;
      }

      
      // If U/V state is not XGL_NU_STATE_SAME, we are done with U/V resp.
      // If both U/V states have been computed successfully, return
      if (! did_u_state && ! same_u) {
	 u_state = curr_u_state;
	 did_u_state = TRUE;
      }
      if (! did_v_state && ! same_v) {
	 v_state = curr_v_state;
	 did_v_state = TRUE;
      }

      if (did_u_state && did_v_state)
	  break;
      else // go to next line in ctrl polygon
	  SWAP (Xgl_pt_f2d *, curr_pt, next_pt);

   } // for every ctrl polygon line


   // Even after looking at all ctrl points, U/V states may not be computed.
   // Set the states by using left-handedness on the last line

   if (! did_u_state)
       u_state = last_u_state;
   if (! did_v_state)
       v_state = last_v_state;

   
} // compute_end_states



//
// Inquiries
//

Xgl_boolean
XglNuSegBez::is_linear ()
{
   return FALSE;
}

float
XglNuSegBez::inq_start_slope ()
{
   return start_slope;
}

float
XglNuSegBez::inq_end_slope ()
{
   return end_slope;
}

Xgl_nu_trim_state
XglNuSegBez::inq_end_u_state ()
{
   return end_u_state;
}

Xgl_nu_trim_state
XglNuSegBez::inq_end_v_state ()
{
   return end_v_state;
}

// 
// Given that the start/end slope is not enough to compute extreme type,
// get next slope by evaluating curve at a small incremental value so
// that a slope is found that can be used for extreme detection.
// (Obscure. Will be rarely called)
//

float
XglNuSegBez::inq_slope_again (Xgl_boolean is_start)
{

   float val1, val2;
   if (is_start) {
      val1 = 0.;
      val2 = XGL_NU_EPSILON_X_2;
   }
   else {
      val1 = 1.;
      val2 = 1. - XGL_NU_EPSILON_X_2;
   }

   Xgl_pt_f2d pt1, pt2;
   ctrl->eval (val1, pt1);
   ctrl->eval (val2, pt2);

   return XGL_NU_GET_SLOPE (pt1, pt2);
}




// 
// Set the start/end U/V states explicitly
// 

void
XglNuSegBez::set_states (Xgl_nu_trim_state u_state1,
			 Xgl_nu_trim_state v_state1)
{
   XglNuSegTrim::set_states (u_state1, v_state1);

   end_u_state = u_state1;
   end_v_state = v_state1;
}


       

// 
// Find if segment crosses given box. If so, find intersection, and split
// it into two sub-segments
//
// Take the line joining first ctrl pt to every other ctrl pt.
// If the latter is outside the patch, find intersections of the
// Bezier curve with the two possible borders the line could cross.
// If neither yields an intersection, go to next ctrl pt.
// Return NO if there is no border crossing at all.
//

Xgl_boolean
XglNuSegBez::find_border_crossing (XglNuSegTrim * /*next_seg*/,
				  float umin, float umax,
				  float vmin, float vmax,
				  XglNuSegTrim *& sub_seg1,
				  XglNuSegTrim *& sub_seg2,
				  Xgl_nu_border_tp& which_border)
{
   sub_seg1 = sub_seg2 = NULL;

   // Take the first ctrl point
   Xgl_pt_f2d first_pt;
   ctrl->set_pt_dim_rat();
   (*ctrl)(0).dump_2d_point (first_pt);


   // Take every subsequent ctrl point

   Xgl_nu_border_tp border1, border2;

   for (int i = 1; i < ctrl->inq_dim(); i++) {

      Xgl_pt_f2d curr_pt;
      (*ctrl)(i).dump_2d_point (curr_pt);

      // See if line joining first pt and curr pt, crossed a border
      XglNuSegLin curr_line (first_pt, curr_pt);
      if (! curr_line.check_border_crossing (curr_pt,
					     umin, umax, vmin, vmax,
					     border1, border2))
	  continue;


      // Apply the root-solving algorithm to compute exact intersection
      // with one of two borders

      which_border = border1;
      Xgl_boolean crossed_border =
	  compute_border_crossing (i-1, umin, umax, vmin, vmax,
				   which_border, sub_seg1, sub_seg2);

      if (! crossed_border) {
	 which_border = border2;
	 crossed_border =
	     compute_border_crossing (i-1, umin, umax, vmin, vmax,
				      which_border, sub_seg1, sub_seg2);
      }

      if (crossed_border)
	  return TRUE;
      
   } // for each subsequent ctrl point, while there is no border crossing

   
   return FALSE;

}




// 
// Given that ctrl polygon crossed patch boundary at a given border, compute
// the actual intersection using root-solving. Return NO if there is no
// intersection. Else create two sub- Bezeier segments, and return YES
//



Xgl_boolean
XglNuSegBez::compute_border_crossing (int ctrl_ix,  // Starting ctrl pt
				      float umin, float umax,  // box range
				      float vmin, float vmax,
				      Xgl_nu_border_tp border, // which border
				      XglNuSegTrim *& sub_seg1,// out: sub-
				      XglNuSegTrim *& sub_seg2)//   segments
{

   // Find intersection with the given border. 
   // Subdivide the Bezier curve at the given border.
   
   Xgl_boolean crossed_border;
   XglNuBasisTrim *sub_ctrl1 = NULL;
   XglNuBasisTrim *sub_ctrl2 = NULL;
   
   switch (border) {
    case XGL_NU_LEFT:
      crossed_border = ctrl->split (XGL_NU_U_DIR, ctrl_ix,
				    umin, sub_ctrl1, sub_ctrl2);
      break;
    case XGL_NU_RIGHT:
      crossed_border = ctrl->split (XGL_NU_U_DIR, ctrl_ix,
				    umax, sub_ctrl1, sub_ctrl2);
      break;
    case XGL_NU_TOP:
      crossed_border = ctrl->split (XGL_NU_V_DIR, ctrl_ix,
				    vmax, sub_ctrl1, sub_ctrl2);
      break; 
    case XGL_NU_BOTTOM:
      crossed_border = ctrl->split (XGL_NU_V_DIR, ctrl_ix,
				    vmin, sub_ctrl1, sub_ctrl2);
      break;
    case XGL_NU_NOT_BORDER:
      return FALSE;
   }
   

   // See if the intersection (if any) lies within the border range
   
   if (crossed_border) {

      Xgl_pt_f2d split_pt;
      (*sub_ctrl2)(0).dump_2d_point (split_pt);

      if (border == XGL_NU_LEFT || border == XGL_NU_RIGHT)
	  crossed_border = XGL_IS_IN_RANGE (split_pt.y, vmin, vmax);
      else
	  crossed_border = XGL_IS_IN_RANGE (split_pt.x, umin, umax);
   }


   // If border crossing, create sub- Bezier segments
   
   if (crossed_border) {
      sub_seg1 = new XglNuSegBez (*this, sub_ctrl1, TRUE);
      sub_seg2 = new XglNuSegBez (*this, sub_ctrl2, FALSE);
   }
   else {
      DELETE (sub_ctrl1);
      DELETE (sub_ctrl2);
      sub_seg1 = sub_seg2 = NULL;
   }


   return crossed_border;

}




//
// Check if the segment has extremes within (Never in case of linear)
// If there is one, subdivide at the extreme point
// As a coarse check, first find if the control polygon has U/V extremes.
// That is a necessary but not sufficient condition.
//

Xgl_boolean
XglNuSegBez::find_extreme_within (XglNuSegTrim *& sub_seg1,
				  XglNuSegTrim *& sub_seg2)
{


   // Check the control polygon. If there is an extremum, get the index
   // of extreme ctrl point, and find whether it is a U/V extreme

   int ctrl_ix;
   Xgl_boolean is_u_extreme, is_v_extreme;
   if (! check_extreme_within (ctrl_ix, is_u_extreme, is_v_extreme))
       return FALSE;

   // Find the first extreme within the Bezier curve using info generated
   // above. Sudivide at extreme.

   XglNuBasisTrim *sub_ctrl1, *sub_ctrl2;
   if (ctrl->find_extreme_within (ctrl_ix, is_u_extreme, is_v_extreme,
				  sub_ctrl1, sub_ctrl2)) {
      sub_seg1 = new XglNuSegBez (*this, sub_ctrl1, TRUE);
      sub_seg2 = new XglNuSegBez (*this, sub_ctrl2, FALSE);
      return TRUE;
   }
   else {
      sub_seg1 = sub_seg2 = NULL;
      return FALSE;
   }
   
}




// 
// To check whether the Bezier curve may have an extreme within. Do this
// by checking if the ctrl polygon has an extreme. If so, return the index of
// the extreme ctrl pt and whether it is extreme U and/or V.
//

Xgl_boolean
XglNuSegBez::check_extreme_within (int& ctrl_ix,
				  Xgl_boolean& is_u_extreme,
				  Xgl_boolean& is_v_extreme)
{

   if (ctrl->inq_dim() < 3)
       return FALSE;

   // Take the first two ctrl points. Find the U/V states (INC/DEC) of the
   // line between them.
   
   Xgl_pt_f2d pt1, pt2;
   Xgl_pt_f2d *curr_pt = &pt1;
   Xgl_pt_f2d *next_pt = &pt2;
   Xgl_nu_trim_state curr_u_state, curr_v_state;
   Xgl_nu_trim_state next_u_state, next_v_state;
   Xgl_boolean curr_same_u, curr_same_v;
   Xgl_boolean next_same_u, next_same_v;
   
   ctrl->set_pt_dim_rat();
   (*ctrl)(0).dump_2d_point (*curr_pt);
   (*ctrl)(1).dump_2d_point (*next_pt);
   XglNuSegTrim::compute_states (*curr_pt, *next_pt,
				 curr_u_state, curr_v_state,
				 curr_same_u, curr_same_v);
   SWAP (Xgl_pt_f2d *, curr_pt, next_pt);

   
   // For every consequent pair of ctrl points, see if the U/V states changed
   // since the previous line. If so there is a U and/or V extreme
   
   for (int i = 1; i < ctrl->inq_dim()-1; i++) {

      (*ctrl)(i+1).dump_2d_point (*next_pt);
      XglNuSegTrim::compute_states (*curr_pt, *next_pt,
				    next_u_state, next_v_state,
				    next_same_u, next_same_v);
      is_u_extreme = (! curr_same_u && curr_u_state != next_u_state);
      is_v_extreme = (! curr_same_v && curr_v_state != next_v_state);

      
      if (is_u_extreme || is_v_extreme) {
	 ctrl_ix = i;
	 return TRUE;
      }

      SWAP (Xgl_pt_f2d *, curr_pt, next_pt);
      curr_u_state = next_u_state;
      curr_v_state = next_v_state;
      curr_same_u = next_same_u;
      curr_same_v = next_same_v;

   }

  
   return FALSE;
   
}




// 
// To split the XglNuSegTrim into two sub-segments along a U/V line
// Also copy MC info into the two sub-segments

Xgl_boolean
XglNuSegBez::split_u (float u_line,
		     XglNuSegTrim *& sub_seg1, XglNuSegTrim *& sub_seg2)
{
   XglNuBasisTrim *sub_ctrl1, *sub_ctrl2;

   if (ctrl->split_u (u_line, sub_ctrl1, sub_ctrl2)) {

      sub_seg1 = new XglNuSegBez (*this, sub_ctrl1, TRUE);
      sub_seg2 = new XglNuSegBez (*this, sub_ctrl2, FALSE);

      // Copy MC info from parent
      sub_seg1->inq_out_pt() = inq_out_pt();
      return TRUE;
   }
   else {

      sub_seg1 = sub_seg2 = NULL;
      return FALSE;
   }

}



Xgl_boolean
XglNuSegBez::split_v (float v_line,
		     XglNuSegTrim *& sub_seg1, XglNuSegTrim *& sub_seg2)
{
   XglNuBasisTrim *sub_ctrl1, *sub_ctrl2;

   if (ctrl->split_v (v_line, sub_ctrl1, sub_ctrl2)) {

      sub_seg1 = new XglNuSegBez (*this, sub_ctrl1, TRUE);
      sub_seg2 = new XglNuSegBez (*this, sub_ctrl2, FALSE);

      // Copy MC info from parent
      sub_seg1->inq_out_pt() = inq_out_pt();
      return TRUE;
   }
   else {

      sub_seg1 = sub_seg2 = NULL;
      return FALSE;
   }

}


// 
// To split the XglNuSegTrim into two sub-segments along a V line given
// by a point. In case the segment is horizontal along the intersection,
// return the U value of the point as the intersection
// (This helps to solve cases where a trimming point touches a trimming
// loop at a single point)
//

Xgl_boolean
XglNuSegBez::split_v (Xgl_pt_f2d& pt, XglNuSegTrim *& sub_seg1,
		      XglNuSegTrim *& sub_seg2)
{

   // Split normally
   if (! split_v (pt.y, sub_seg1, sub_seg2))
       return FALSE;

   // If segment is horizontal at point of intersection, and the given
   // point lies on the segment, then reset the intersection point to the
   // given point.
   
   if (XGL_IS_ZERO (sub_seg2->inq_start_slope())) {

      XglNuSegTrim *u_sub_seg1, *u_sub_seg2;
      if (split_u (pt.x, u_sub_seg1, u_sub_seg2)) {

	 if (XGL_IS_EQUAL (pt.y, u_sub_seg2->inq_v())) {
	    DELETE (sub_seg1);
	    DELETE (sub_seg2);
	    sub_seg1 = u_sub_seg1;
	    sub_seg2 = u_sub_seg2;
	 }
      }
      
   }

   
   return TRUE;

} // split_v (given pt)



//
// Create a new XglNuSegTrim by
// transforming from global B-spline to patch coordinates
//

XglNuSegTrim *
XglNuSegBez::new_xform_param (Xgl_nu_trim_state v_state,
			     float umin, float vmin,
			     float urange, float vrange,
			     XglNuSegTrim *next_seg,
			     Xgl_boolean do_pt_only1 /*= FALSE*/)
{

   XglNuSegBez *result = new XglNuSegBez;
   result->do_pt_only = do_pt_only1;
   
   // Transform the Xgl_nu_trim_segment
   XglNuSegTrim::xform_param (v_state, umin, vmin, urange, vrange,
			     next_seg, result);
   if (result->do_pt_only) return result;

   result->end_v_state = XGL_NU_STATE_INC;

   result->deriv_bound = deriv_bound;
   result->size_threshold = size_threshold;

   
   // Transform control points. If original V state is DEC, take the
   // control points in opposite order, so that they are from bottom
   // to top

   ctrl->set_pt_dim_rat();
   XglNuBasisTrim *new_ctrl = result->ctrl;
   new_ctrl->set_order (*ctrl);

   if (v_state == XGL_NU_STATE_INC) {

      new_ctrl->goto_first();
      FOR_ARRAY ((*ctrl)) {
	 (*ctrl)().xform_param (umin, vmin, urange, vrange, (*new_ctrl)());
	 new_ctrl->goto_next();
      } END_FOR_ARRAY

   }
   
   else { // (v_state == XGL_NU_STATE_DEC)

      new_ctrl->goto_last();
      FOR_ARRAY ((*ctrl)) {
	 (*ctrl)().xform_param (umin, vmin, urange, vrange, (*new_ctrl)());
	 new_ctrl->goto_prev();
      } END_FOR_ARRAY

   } // v_state == XGL_NU_STATE_DEC


   return result;
   
} // new_param_xform

   



// 
// Compile: Evaluate MC info, so that it can be used during traversal
// (1) MC point and normal
// (2) derivative bound of ctrl points, which can be used for
//     step size determination for dynamic trimming
//

void
XglNuSegBez::mc_eval (XglNuPatch *patch)
{
   patch->ctrl->mc_eval (out_pt);
   if (! do_pt_only)
       compute_deriv_bound();
}





// 
// Compute derivative bound for the Bezier curve (in param space)
// This will be used during traversal to determine the dynamic step size
// (NOTE: look at XglNuSpanNurb::compute_deriv_bounds, which is very similar)
// 

void
XglNuSegBez::compute_deriv_bound ()
{
   
   STATIC_ARRAY (XglNuBasisUniBez, deriv);
   STATIC_ARRAY (XglNuBasisUniBez, deriv_elev);

   ctrl->set_pt_dim_rat();

   // Do different things for rational and polynomial

   if (ctrl->inq_rat()) {
      
      // Rational: Optimization for faster derivative computation
      if (ctrl->small_weights ()) {
	 
	 // Degree-elevate to 2 times original degree
	 ctrl->degelev (2, deriv_elev);
	 
	 // Divide everything by w and make the basis polynomial
	 deriv_elev.wdivide ();
	 
	 deriv_elev.deriv (deriv);
	 deriv_bound = deriv.bound ();

      } // if rational, small weights
      
      else { // Rational: compute the usual rational derivative
	 
	 ctrl->deriv (deriv);
	 deriv_bound = deriv.bound ();
      } // if rational, not small weights

      
   } // if rational
   
   else { // polynomial
      
      // degree-elevate poly derivatives to twice the degree
      // (if the order is not too large)

      if (ctrl->order() <= XGL_NU_MAX_DERIV_ELEV_ORD) {
	 
	 ctrl->deriv (deriv);
	 deriv.degelev (2, deriv_elev);
	 deriv_bound = deriv_elev.bound ();
      }
      else {
	 ctrl->deriv (deriv);
	 deriv_bound = deriv.bound ();
      }
      
   } // if polynomial
   
}





// 
// Transform the param space point due to patch subdivision, given
// which quadrant (-1/+1,-1/+1) sub-patch lies in
// 
// 

void
XglNuSegBez::xform_subdiv (int u_loc, int v_loc)

{
   // Transform the Xgl_nu_trim_segment
   XglNuSegTrim::xform_subdiv (u_loc, v_loc);
   if (do_pt_only) return;

   
   // Transform control points
   ctrl->set_pt_dim_rat();
   FOR_ARRAY ((*ctrl))
       (*ctrl)().xform_subdiv (u_loc, v_loc, (*ctrl)());
   END_FOR_ARRAY

   // Derivative bound and size threshold are now twice
   // (bcos the sice of curve remains same,
   // while the param space srhunk to half)
   deriv_bound *= 2.;
   size_threshold *= 2.;
   
}






// 
// Phase I: Get step size in param space for Bezier curve, by looking
// at the patch U/V step sizes

int
XglNuSegBez::get_nsteps (XglNuPatch *patch)
{
   if (do_pt_only)
       return 1;
   else
       return XglNuStepTCurve::get_nsteps_dynam (size_threshold,
						 deriv_bound,
						 patch->param->inq_u_step(),
						 patch->param->inq_v_step());
}




// 
// Tessellate Bezier curve in parameter space and create LinSegs
// 
// If we can use cached info, simply take the cached array of MC LinSegs
// and transform to LC.
// Else, evaluate in LC (first pt can be trasformed from MC out_pt).
// Then create reusable cache by transforming back to MC.
//

void
XglNuSegBez::tessellate (XglNuPatch * patch, int nsteps,
			 Xgl_boolean do_eval_from_mc,
			 Xgl_boolean do_eval_in_lc,
			 XglNuSegLin *& curr_lc_seg)
{

   // If can use cached linear segments in MC, use it.

   if (! patch->param->inq_tess_changed() && do_eval_from_mc) {
       tessellate_from_mc_cache (patch, nsteps, curr_lc_seg, do_eval_in_lc);
       return;
    }
   
			      
   // Tessellate Bezier Curve into 2D param space points
   // Create first LinSegment
  
   STATIC_ARRAY (XglNuPtF2dArr, tess_pts);
   XglNuSegLin *lc_lin_segs = curr_lc_seg;

   if (! do_pt_only) {
      ctrl->eval (nsteps, tess_pts);
      new (curr_lc_seg) XglNuSegLin (tess_pts(0), tess_pts (1),
				     edge_flag);
   }
   else
      new (curr_lc_seg) XglNuSegLin (inq_pt());
   
   
   // Evaluate first point from MC or LC

   if (do_eval_from_mc)
      patch->ctrl->eval_from_mc (out_pt, curr_lc_seg->inq_out_pt());
   else
       patch->ctrl->eval (curr_lc_seg->inq_out_pt());
   
   curr_lc_seg++;
			      
			      
   // Create subsequent LinSegments and evaluate in LC

   for (int j=1; j < nsteps; j++, curr_lc_seg++) {
      
      new (curr_lc_seg) XglNuSegLin (tess_pts(j), tess_pts(j+1),
					  edge_flag);
      patch->ctrl->eval (curr_lc_seg->inq_out_pt());
   }

   // Create the MC cache so that it may be used in subsequent tessellations
   // (don't create cache if current patch is a result of subdivision)
   
   if (patch->subpatches->is_toplevel() && do_eval_from_mc)
       create_mc_cache (patch, nsteps, lc_lin_segs);

   
   // If the result is desired in MC, get it from the MC cache
   if (! do_eval_in_lc)
       tessellate_from_mc_cache (patch, nsteps, lc_lin_segs,
				 do_eval_in_lc);
   
} // tessellate





// 
// Given that the Bezier curve has been tessellated into LC Linear segments,
// create a cache by converting these to MC, so that it can be used for
// subsequent tessellations
//

void
XglNuSegBez::create_mc_cache (XglNuPatch *patch,
			      int num_segs,
			      XglNuSegLin *& lc_lin_segs)
{

   // Init the cache array
   cached_lin_segs->set_dim (num_segs);
   cached_lin_segs->goto_first();

   XglNuSegLin *curr_lc_seg = lc_lin_segs;


   // The first LinSeg is already in MC in the out_pt
      
   curr_lc_seg->copy_param ((*cached_lin_segs)());
   (*cached_lin_segs)().inq_out_pt() = out_pt;
   curr_lc_seg++;
   cached_lin_segs->goto_next();
   
   
   // Transform the rest from LC to MC
      
   for (register int i=1; i < num_segs;
	i++, curr_lc_seg++, cached_lin_segs->goto_next()) {

      curr_lc_seg->copy_param ((*cached_lin_segs)());
      patch->ctrl->mc_eval_from_lc (curr_lc_seg->inq_out_pt(),
				    (*cached_lin_segs)().inq_out_pt());
	 
      }


} // create_mc_cache
      
   



// 
// Given that the cached MC info can be reused, tessellate from that
// Simply transform MC OutPoint to LC
//

void
XglNuSegBez::tessellate_from_mc_cache (XglNuPatch *patch,
				       int nsteps,
				       XglNuSegLin *& curr_lc_seg,
				       Xgl_boolean do_eval_in_lc)

{

   // Sanity check
   if (cached_lin_segs->inq_dim() != nsteps) {
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuSegBez::tessellate_from_mc_cache",
		     "cached array inconsistent with # steps");
       return;
   }


   // Cycle thru cached array, transforming from MC to LC

   if (do_eval_in_lc) {
      
      FOR_ARRAY ((*cached_lin_segs)) {

	 (*cached_lin_segs)().copy_param (*curr_lc_seg);
	 patch->ctrl->eval_from_mc ((*cached_lin_segs)().inq_out_pt(),
				    curr_lc_seg->inq_out_pt());
	 curr_lc_seg++;
	 
      } END_FOR_ARRAY
	  
   }

   else { // ! do_eval_in_lc

      FOR_ARRAY ((*cached_lin_segs)) {

	 curr_lc_seg->inq_out_pt() = (*cached_lin_segs)().inq_out_pt();
	 curr_lc_seg++;
	 
      } END_FOR_ARRAY

   }
      
   
      
} // tessellate_from_mc_cache				       

   


   

