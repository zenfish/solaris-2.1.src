/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSegLin.cc	1.17	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuSegLin.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:21:26 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  6 11:16:22 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuSegLin
 *
 * XglNuSegTrim ---> XglNuSegLin
 *              ---> XglNuSegBez
 *
 ************************************************************************/

// includes
#include "NuSegLin.h"
#include "NuCtrlPatch.h"


static const float XGL_NU_PARAM_CLAMP_EPS = 1.E-3;


// 
// Constructors
// 


XglNuSegLin::XglNuSegLin ()
   : a(0.), b (0.), c(0.), d(0.),
     do_pt_only (TRUE)
{
}

XglNuSegLin::XglNuSegLin (const Xgl_pt_f2d& pt1,
			  Xgl_nu_edge_flag edge_flag1
			                            /*= XGL_NU_EDGE_INTERNAL*/,
			  Xgl_nu_trim_state u_state /* = XGL_NU_STATE_SAME */,
			  Xgl_nu_trim_state v_state /* = XGL_NU_STATE_SAME */)
			
   : a(0.), b(0.), c(0.), d(0.),
     do_pt_only (TRUE)
{
   XglNuSegTrim::create (pt1, edge_flag1, u_state, v_state);
}



XglNuSegLin::XglNuSegLin (Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2,
			  Xgl_nu_edge_flag edge_flag1
			     /*=XGL_NU_EDGE_INTERNAL*/,
			  Xgl_boolean handle_same_states /*=TRUE*/)

   : do_pt_only (FALSE)			  
{
   XglNuSegTrim::create (pt1, edge_flag1);
   compute_slopes (pt2, handle_same_states);
}


XglNuSegTrim *
XglNuSegLin::new_copy()
{
   return new XglNuSegLin (*this);
}


XglNuSegLin::~XglNuSegLin ()
{
}



//
// Inquiries
//

Xgl_boolean
XglNuSegLin::is_linear ()
{
   return TRUE;
}

float
XglNuSegLin::inq_start_slope ()
{
   return b;
}

float
XglNuSegLin::inq_end_slope ()
{
   return b;
}

float
XglNuSegLin::inq_slope_again (Xgl_boolean)
{
   return b;
}

Xgl_nu_trim_state
XglNuSegLin::inq_end_u_state ()
{
   return u_state;
}

Xgl_nu_trim_state
XglNuSegLin::inq_end_v_state ()
{
   return v_state;
}

Xgl_boolean
XglNuSegLin::find_extreme_within (XglNuSegTrim *&, XglNuSegTrim *&)
{
   return FALSE;
}

// 
// Given the ending param point of the segment, compute the U/V states
// (INC/DEC/SAME), and compute the line equations.
//

void
XglNuSegLin::compute_slopes (Xgl_pt_f2d& pt2,
			     Xgl_boolean handle_same_states /*= TRUE*/)

{
   Xgl_pt_f2d& pt = inq_pt();
   
   // Compute the U & V "states"
   Xgl_boolean same_u, same_v;
   XglNuSegTrim::compute_states (pt, pt2, u_state, v_state, same_u, same_v,
				 handle_same_states);
   
   // Compute the line equations. Take into account zero or inf. slopes
   // u = a * v + c
   // v = b * u + d
   // Let du = u2 - u1; dv = v2 - v1
   // a = du/dv
   // c = u1 - a * v1
   // b = dv/du
   // d = v1 - b * u1

   float du = pt2.x - pt.x;
   float dv = pt2.y - pt.y;

   if (same_u) {
      b = (v_state == XGL_NU_STATE_INC) ? XGL_NU_INFINITY : -XGL_NU_INFINITY;
      d = pt.y;
   }
   else {
      b = dv / du;
      d = pt.y - b * pt.x;
   }

   if (same_v) {
      a = (u_state == XGL_NU_STATE_INC) ? XGL_NU_INFINITY : -XGL_NU_INFINITY;
      c = pt.x;
   }
   else {
      a = 1./b;
      c = pt.x - a * pt.y;
   }


} // compute_slopes








// Find if segment crosses given box. If so, find intersection, and split
// it into two sub-segments
//

Xgl_boolean
XglNuSegLin::find_border_crossing (XglNuSegTrim *next_seg,
				   float umin, float umax,
				   float vmin, float vmax,
				   XglNuSegTrim *& sub_seg1,
				   XglNuSegTrim *& sub_seg2,
				   Xgl_nu_border_tp& which_border)
{

   // Find if the current segment may cross border, and if so which border
   // This is a necessary but not sufficient test for border crossing

   Xgl_nu_border_tp dummy;
   if (! check_border_crossing (next_seg->inq_pt(), umin, umax, vmin, vmax,
				which_border, dummy))
       return FALSE;


   // Subdivide into two at border crossing (provided by derived class)

   Xgl_boolean crosses_border;
   
   switch (which_border) {
    case XGL_NU_LEFT:
      crosses_border = split_u (umin, sub_seg1, sub_seg2);
      break;
    case XGL_NU_RIGHT:
      crosses_border = split_u (umax, sub_seg1, sub_seg2);
      break;
    case XGL_NU_BOTTOM:
      crosses_border = split_v (vmin, sub_seg1, sub_seg2);
      break;
    case XGL_NU_TOP:
      crosses_border = split_v (vmax, sub_seg1, sub_seg2);
      break;
    case XGL_NU_NOT_BORDER:
    default:
      break;
   }

   return crosses_border;

}



// 
// Find if segment crosses given box. Based on the U/V state, figure out
// which two borders it may cross. Intersect to find out which of the two
// it actualy crosses. Return both borders
//

Xgl_boolean
XglNuSegLin::check_border_crossing (Xgl_pt_f2d& end_pt,
				    float umin, float umax,
				    float vmin, float vmax,
				    Xgl_nu_border_tp& which_border,
				    Xgl_nu_border_tp& which_other_border)

{

   // Return if end of segment is in the box (does not cross border)
   Xgl_boolean u_is_in = XGL_IS_IN_RANGE (end_pt.x, umin, umax);
   Xgl_boolean v_is_in = XGL_IS_IN_RANGE (end_pt.y, vmin, vmax);
   if (u_is_in && v_is_in)
       return FALSE;


   // Looking at the direction of U-V changes, we know it intersects one of
   // two borders. For example if both U and V are INC, it intersects with the
   // TOP or RIGHT borders. Intersect with one of them, and find out which
   // border.
   
   // If the line passes thru a corner, shift it to the left
   // The EPSILON factor for float comparisons takes care of that.

   if (u_state == XGL_NU_STATE_INC && v_state == XGL_NU_STATE_INC) {
       
       if (is_horizontal() ||
	   XGL_IS_GREATER (find_xsect_v (vmax), umax)) {
	  which_border = XGL_NU_RIGHT;
	  which_other_border = XGL_NU_TOP;
       }
       else {
	  which_border = XGL_NU_TOP;
	  which_other_border = XGL_NU_RIGHT;
       }
    }

   else if (u_state == XGL_NU_STATE_DEC && v_state == XGL_NU_STATE_INC) {

       if (is_vertical() ||
	   XGL_IS_GREATER (find_xsect_u (umin), vmax)) {
	  which_border = XGL_NU_TOP;
	  which_other_border = XGL_NU_LEFT;
       }
       else {
	  which_border = XGL_NU_LEFT;
	  which_other_border = XGL_NU_TOP;
       }
    }
       
   else if (u_state == XGL_NU_STATE_DEC && v_state == XGL_NU_STATE_DEC) {

      if (is_horizontal() ||
	  XGL_IS_LESSER (find_xsect_v (vmin), umin)) {
	 which_border = XGL_NU_LEFT;
	 which_other_border = XGL_NU_BOTTOM;
      }
      else {
	 which_border = XGL_NU_BOTTOM;
	 which_other_border = XGL_NU_LEFT;
      }
   }
   
   else if (u_state == XGL_NU_STATE_INC && v_state == XGL_NU_STATE_DEC) {

      if (is_vertical() ||
	  XGL_IS_LESSER (find_xsect_u (umax), vmin)) {
	 which_border = XGL_NU_BOTTOM;
	 which_other_border = XGL_NU_RIGHT;
      }
      else {
	 which_border = XGL_NU_RIGHT;
	 which_other_border = XGL_NU_BOTTOM;
      }
   }


   return TRUE;
      
} // check_border_crossing





// 
// Split a segment into two at a U/V line, generating two new sub-segments
// 

Xgl_boolean
XglNuSegLin::split_u (float u,
		      XglNuSegTrim *& sub_seg1,
		      XglNuSegTrim *& sub_seg2)
{
   sub_seg1 = new XglNuSegLin (*this);
   sub_seg2 = new XglNuSegLin (*this);

   float v = find_xsect_u (u);
   XGL_CLAMP_RANGE (v, v, 0., 1., XGL_NU_PARAM_CLAMP_EPS);
   
   sub_seg2->set_pt (u, v);

   return TRUE;
}


Xgl_boolean
XglNuSegLin::split_v (float v,
		      XglNuSegTrim *& sub_seg1,
		      XglNuSegTrim *& sub_seg2)
{
   sub_seg1 = new XglNuSegLin (*this);
   sub_seg2 = new XglNuSegLin (*this);

   float u = find_xsect_v (v);
   XGL_CLAMP_RANGE (u, u, 0., 1., XGL_NU_PARAM_CLAMP_EPS);
   
   sub_seg2->set_pt (u, v);

   return TRUE;
}



// 
// To split the XglNuSegTrim into two sub-segments along a V line given
// by a point. In case the segment is horizontal along the intersection,
// return the U value of the point as the intersection
// (This helps to solve cases where a trimming point touches a trimming
// loop at a single point)
//

Xgl_boolean
XglNuSegLin::split_v (Xgl_pt_f2d& pt, XglNuSegTrim *& sub_seg1,
		      XglNuSegTrim *& sub_seg2)
{
   // Split normally
   split_v (pt.y, sub_seg1, sub_seg2);

   // If line is horizontal, and given pt lies on line segment,
   // set the intersecting point to the given point, instead of
   // the segment start.
   
   if (is_horizontal() &&
       (inq_start_u_state() == XGL_NU_STATE_DEC &&
	XGL_IS_LESSER  (pt.x, inq_u()) ||
	inq_start_u_state() == XGL_NU_STATE_INC &&
	XGL_IS_GREATER (pt.x, inq_u())))

       sub_seg2->set_pt (pt.x, pt.y);

   
   return TRUE;
}




   
// 
// Given a U/V line, find intersection with segment using the pre-computed
// line equations:
//    u = a * v + c
//    v = b * u + d
//

float
XglNuSegLin::find_xsect_u (float u)
{

   // It is quite common for an itnersection line to pass thru the
   // linsegment point. So special case that.
  
   if (XGL_IS_EQUAL (u, inq_u()))
       return inq_v();

   // Use the equation, v = b * u + d

   else 
      return b * u + d;

} // find_xsect_u 




float
XglNuSegLin::find_xsect_v (float v)
{
   
   // It is quite common for an intersection line to pass thru the
   // linsegment point. So special case that.
  
   if (XGL_IS_EQUAL (v, inq_v()))
       return inq_u();

   // Use the equation, u = a * v + c

   else
       return a * v + c;
   
} // find_xsect_v 
  
   


// 
// Given a XglNuSegLin in global B-spline coordinates, transform it to 
// the local patch coordinates, given the location of the patch in the
// B-spline.
//

XglNuSegTrim *
XglNuSegLin::new_xform_param (Xgl_nu_trim_state v_state,
			      float umin, float vmin,  // Lower corner of patch
			      float urange,            // umax - umin
			      float vrange,            // vmax - vmin
			      XglNuSegTrim *next_seg,
			      Xgl_boolean do_pt_only1 /*= FALSE*/)
{

   XglNuSegLin *result = new XglNuSegLin;
   result->do_pt_only = do_pt_only1;

   
   // Transform the Xgl_nu_trim_segment
   XglNuSegTrim::xform_param (v_state, umin, vmin, urange, vrange,
			      next_seg, result);
   
   if (result->do_pt_only) return result;

   
   // Transform the line equations:
   // u = a * v + c
   // v = b * u + d
   // Let du = u2 - u1; dv = v2 - v1
   // a = du/dv
   // c = u1 - a * v1
   // b = dv/du
   // d = v1 - b * u1

   // a' = (du/urange) / (dv/vrange) = a * vrange / urange
   // Derive b', c', d' from u1', v1', a'

   result->a = a * vrange / urange;
   
   result->b = 1./result->a;
   result->c = result->inq_u() - result->a * result->inq_v();
   result->d = result->inq_v() - result->b * result->inq_u();

   
   return result;
   
} // xform_param




// 
// Transform segment due to patch subdivision, given which quadrant
// (-1/+1,-1/+1) the sub-patch lies in
//

void
XglNuSegLin::xform_subdiv (int u_loc, int v_loc)

{
   
   // Transform the Xgl_nu_trim_segment
   XglNuSegTrim::xform_subdiv (u_loc, v_loc);
   if (do_pt_only) return;
   
   // Transform the line equations:
   // u = a * v + c
   // v = b * u + d
   // Let du = u2 - u1; dv = v2 - v1
   // a = du/dv
   // c = u1 - a * v1
   // b = dv/du
   // d = v1 - b * u1

   // a' = a, b' = b (slopes do not change)
   // Derive c', d' from u1', v1', and a'

   c = inq_u() - a * inq_v();
   d = inq_v() - b * inq_u();
   
} // xform_subdiv




// 
// Compile: evaluate LinSeg in MC, so that it can be used for traversal
// 

void
XglNuSegLin::mc_eval (XglNuPatch *patch)
{
   patch->ctrl->mc_eval (out_pt);
}



// 
// Copy all param space info into the other XglNuSegLin
// 

void
XglNuSegLin::copy_param (XglNuSegLin& other)
{

   other.u_state = u_state;
   other.v_state = v_state;
   other.edge_flag = edge_flag;
   other.set_pt (out_pt.inq_u(), out_pt.inq_v());

   other.do_pt_only = do_pt_only;
   if (!do_pt_only) {
      other.a = a;
      other.b = b;
      other.c = c;
      other.d = d;
   }
   
}


// 
// Phase I: Get step size & tessellate in parameter space, given U/V step
// sizes of patch (In this case, step size = 1)
// This segment is in MC. The tessellated result will be in LC.
//
// NOTE: remember to update this function if a new data member is added to
// XglNuSegTrim or XglNuSegLin
//

int
XglNuSegLin::get_nsteps (XglNuPatch * /*patch*/)
{
   return 1;
}

void
XglNuSegLin::tessellate (XglNuPatch *patch, int /*nsteps*/,
			 Xgl_boolean do_eval_from_mc,
			 Xgl_boolean do_eval_in_lc,
			 XglNuSegLin *& curr_lin_segment)
{
   
   // Copy param space info
   copy_param (*curr_lin_segment);


   // If final result has to be in LC,
   // Transform out_pt from MC to LC (or evaluate directly in LC)
   // If final result is desired in MC, simply copy if MC point is there.
   // Else, eval in LC and transform back to MC

   if (do_eval_from_mc) {

      if (do_eval_in_lc) 
	  patch->ctrl->eval_from_mc (out_pt,
				     curr_lin_segment->inq_out_pt());
      else
	  curr_lin_segment->inq_out_pt() = out_pt;
   }

   else { // ! do_eval_from_mc

      if (do_eval_in_lc)
	  patch->ctrl->eval (curr_lin_segment->inq_out_pt());

      else {
	  
	 // Eval in LC, and transform back to MC
	 XglNuOutPoint lc_out_pt;
	 XglNuOutPoint& mc_out_pt = curr_lin_segment->inq_out_pt ();
	 lc_out_pt.set_param (mc_out_pt.inq_param_pt());
	 patch->ctrl->eval (lc_out_pt);
	 patch->ctrl->mc_eval_from_lc (lc_out_pt, mc_out_pt);
      }

   }


   curr_lin_segment++;
   
}



// 
// Array of linear segments
// 

XglNuSegLinArr::~XglNuSegLinArr ()
{
}
