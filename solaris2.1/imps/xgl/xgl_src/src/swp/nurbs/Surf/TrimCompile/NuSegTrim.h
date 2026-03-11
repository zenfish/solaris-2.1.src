/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSEGTRIM_H
#define _XGLI_NUSEGTRIM_H

#pragma ident	"@(#)NuSegTrim.h	1.15	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuSegTrim.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jan 30 17:49:02 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 11:57:25 1992 by Srikanth Subramaniam
 *
 * This class is a base class for a segment of a trimming loop.
 *
 * XglNuSegTrim ---> XglNuSegLin
 *              ---> XglNuSegBez
 *
 * A trimming loop is split into several U-V monotone pieces, each of which
 * consists of segments. These segments may be straight lines (if the
 * trimming lop were piecewise linear to start with) or Bezier curves.
 *
 * This abstract class performs the general functions performed on both
 * linear and Bezier segments, and plays a key role in the splitting of
 * trimming loops, as well as Vregionization of patches.
 *
 ************************************************************************/

// includes
#include "NuOutPoint.h"
class XglNuPatch;
class XglNuSegLin;


// State of a Trim segment
enum Xgl_nu_trim_state {
   XGL_NU_STATE_DEC = 0, XGL_NU_STATE_INC = 1, XGL_NU_STATE_SAME = 2
};


	       
// Pointer to XglNuSegTrim (each monotone piece contains an array of these
// pointers)
class XglNuSegTrim;
typedef XglNuSegTrim *Xgl_nu_trim_segment_ptr;


class XglNuSegTrim {

 public:

   // Constructors
   
   XglNuSegTrim ();
   virtual ~XglNuSegTrim();
   
   // Set the point and edge_flag
   void create (const Xgl_pt_f2d& pt1,
		Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		Xgl_nu_trim_state u_state = XGL_NU_STATE_SAME,
		Xgl_nu_trim_state v_state = XGL_NU_STATE_SAME);

   // Compute the U and V states, given a start point and next point
   static void compute_states (Xgl_pt_f2d& pt1,            // start point
			       Xgl_pt_f2d& pt2,            // next point
			       Xgl_nu_trim_state& u_state, // outputs
			       Xgl_nu_trim_state& v_state,
			       Xgl_boolean& same_u, Xgl_boolean& same_v,
			       Xgl_boolean handle_same_states = TRUE);
                                  // If U/V states are SAME, set them to 
                                  // INC/DEC based on orientation

   
   // Inquire and set fields

   XglNuOutPoint& inq_out_pt()          { return out_pt; }
   Xgl_pt_f2d& inq_pt ()                { return out_pt.inq_param_pt(); }
   float& inq_u()                       { return inq_pt().x; }
   float& inq_v()                       { return inq_pt().y; }
   void set_pt (float u, float v)       { out_pt.set_param (u, v); }
   
   Xgl_nu_trim_state inq_u_state ()               { return u_state; }
   Xgl_nu_trim_state inq_v_state ()               { return v_state; }
   Xgl_nu_trim_state inq_start_u_state ()         { return u_state; }
   Xgl_nu_trim_state inq_start_v_state ()         { return v_state; }
   virtual void set_states (Xgl_nu_trim_state u_state1,
			    Xgl_nu_trim_state v_state1);

   Xgl_nu_edge_flag inq_edge_flag ()              { return edge_flag; }

   Xgl_boolean is_opposite (XglNuSegTrim& other);
   
      
   // These are all provided by the derived classes

   virtual XglNuSegTrim *new_copy() = 0;
   virtual Xgl_boolean is_linear() = 0;

   // These are used for computing extreme XglNuVertex types
   virtual float inq_start_slope() = 0;
   virtual float inq_end_slope()   = 0;
   virtual Xgl_nu_trim_state inq_end_u_state() = 0;
   virtual Xgl_nu_trim_state inq_end_v_state() = 0;
   virtual float inq_slope_again (Xgl_boolean is_start) = 0;
   
   // Check if there is a border crossing. If there is one, 
   // subdivide at the border
   virtual Xgl_boolean find_border_crossing
       (XglNuSegTrim *next_seg,   // Next seg
	float umin, float umax,   // box-
	float vmin, float vmax,   //  limits
	XglNuSegTrim *& sub_seg1, // sub-
	XglNuSegTrim *& sub_seg2, //  segments
	Xgl_nu_border_tp& which_border) = 0;

   // Check if the segment has extremes within (Never in case of linear)
   // If there is one, subdivide at the extreme point
   virtual Xgl_boolean find_extreme_within (XglNuSegTrim *& sub_seg1,
					    XglNuSegTrim *& sub_seg2) = 0;
   

   // Split a segment into two at a U/V line. Return FALSE if no intersection
   virtual Xgl_boolean split_u (float u_line, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2) = 0;
   virtual Xgl_boolean split_v (float v_line, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2) = 0;
   virtual Xgl_boolean split_v (Xgl_pt_f2d& pt, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2) = 0;

   
   // Create a new XglNuSegTrim by
   // transforming from global B-spline to patch coordinates
   virtual XglNuSegTrim *new_xform_param (Xgl_nu_trim_state v_state,
					  float umin, float vmin,
					  float urange, float vrange,
					  XglNuSegTrim *next_seg,
					  Xgl_boolean do_pt_only = FALSE) = 0;

   // Evaluate segment in MC, so it can be used for traversal
   virtual void mc_eval (XglNuPatch *patch) = 0;
   
   // Transform the param space point due to patch subdivision, given
   // which quadrant (-1/+1,-1/+1) sub-patch lies in
   static void xform_subdiv_point (Xgl_pt_f2d& pt, int u_loc, int v_loc);
   virtual void xform_subdiv (int u_loc, int v_loc);
   
   
   // Phase I: Get step size & tessellate in parameter space, given U/V step
   // sizes of patch
   virtual int get_nsteps (XglNuPatch *patch) = 0;
   virtual void tessellate (XglNuPatch *patch, int nsteps,
			    Xgl_boolean do_eval_from_mc,
			    Xgl_boolean do_eval_in_lc,
			    XglNuSegLin *& curr_lin_segment) = 0;
   
   
   // Comparison routines for Bsearching in an array of TrimSegmentPtrs
   // Return -1, 0, 1 for seg1 <, =, > seg2 respectively
   static int ptr_compare_u ( void *seg1, void *seg2 );
   static int ptr_compare_v ( void *seg1, void *seg2 );


 protected:

   // Functions

   // Transforming from global B-spline to patch coordinates
   virtual void xform_param (Xgl_nu_trim_state v_state,
			     float umin, float vmin,
			     float urange, float vrange,
			     XglNuSegTrim *next_seg, XglNuSegTrim *result);

   // Data
   
   XglNuOutPoint out_pt;                     // OutPoint       
   
   Xgl_nu_trim_state u_state;                // Represent states of the line
   Xgl_nu_trim_state v_state;                // (whether they are
                                             // INC/DEC/SAME in U/V)
   
   Xgl_nu_edge_flag edge_flag;               // Is this seg visible as an edge?

};


// Convenient function to get opposite state
static inline Xgl_nu_trim_state
XGL_NU_OPP_LIN_STATE (Xgl_nu_trim_state& state)
{
   if (state == XGL_NU_STATE_INC)
       return XGL_NU_STATE_DEC;
   else if (state == XGL_NU_STATE_DEC)
       return XGL_NU_STATE_INC;
   else
       return XGL_NU_STATE_SAME;
}

       
#endif  /* _XGLI_NUSEGTRIM_H */
