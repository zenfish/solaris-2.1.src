/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSEGLIN_H
#define _XGLI_NUSEGLIN_H

#pragma ident	"@(#)NuSegLin.h	1.15	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuSegLin.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:21:04 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 11:57:26 1992 by Srikanth Subramaniam
 *
 * This is a linear segment.
 *
 * XglNuSegTrim ---> XglNuSegLin
 *              ---> XglNuSegBez
 *
 * The base class contained a param space point, and the U & V states.
 * The derived classes describes what lies between this param pt and
 * the next one.
 * In case of XglNuSegLin, it is a straight line represented by its line
 * equations.
 *
 * This is a very useful class. It is capable of intersections, range
 * checking, exteme detection, etc. The usefulness is that the 
 * numerical computations are encapsulated in this class, and are not
 * spread over all the trimming code.
 *
 * The LinSegmentSrray class is used to provide temp storage for linear
 * segments for dynamic trim curves
 *
 * XglArr ---> XglNuSegLinArr
 *
 ************************************************************************/

// Includes
#include "NuSegTrim.h"
#include "Arr.h"


class XglNuSegLin : public XglNuSegTrim {
   
   
 public:
   
   // Constructors
   
   XglNuSegLin ();
   XglNuSegLin (const Xgl_pt_f2d& pt1,
		Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		Xgl_nu_trim_state u_state = XGL_NU_STATE_SAME,
		Xgl_nu_trim_state v_state = XGL_NU_STATE_SAME);

   XglNuSegLin (Xgl_pt_f2d& pt1,  // Segment point
		Xgl_pt_f2d& pt2,  // next point
		Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		Xgl_boolean handle_same_states = TRUE);
                                  // If U/V states are SAME, set them to 
                                  // INC/DEC based on orientation
   virtual ~XglNuSegLin ();
   
   
   // Copy everything except the out_pt, into the other LinSeg
   void copy_param (XglNuSegLin& other);
       
   // These are overriden methods

   virtual XglNuSegTrim *new_copy();
   virtual Xgl_boolean is_linear();
   
   // These are used for computing extreme XglNuVertex types

   virtual float inq_start_slope();
   virtual float inq_end_slope();
   virtual float inq_slope_again (Xgl_boolean /*is_start*/);
   
   virtual Xgl_nu_trim_state inq_end_u_state();
   virtual Xgl_nu_trim_state inq_end_v_state();

   
   // Check if the segment has extremes within (Never in case of linear)
   // If there is one, subdivide at the extreme point
   virtual Xgl_boolean find_extreme_within (XglNuSegTrim *& /*sub_seg1*/,
					    XglNuSegTrim *& /*sub_seg2*/);
   
   // Check if there is a border crossing. If there is one, 
   // subdivide at the border
   virtual Xgl_boolean find_border_crossing
     (XglNuSegTrim *next_seg,   // Next seg
      float umin, float umax,   // box-
      float vmin, float vmax,   //  limits
      XglNuSegTrim *& sub_seg1, // sub-
      XglNuSegTrim *& sub_seg2, //  segments
      Xgl_nu_border_tp& which_border);

   // Split a segment into two at a U/V line. Return TRUE always
   virtual Xgl_boolean split_u (float u_line, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2);
   virtual Xgl_boolean split_v (float v_line, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2);
   virtual Xgl_boolean split_v (Xgl_pt_f2d& pt, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2);
					
   // Create a new XglNuSegTrim by
   // transforming from global B-spline to patch coordinates
   virtual XglNuSegTrim *new_xform_param (Xgl_nu_trim_state v_state,
					  float umin, float vmin,
					  float urange, float vrange,
					  XglNuSegTrim *next_seg,
					  Xgl_boolean do_pt_only = FALSE);

   // Evaluate segment in MC, so it can be used for traversal
   virtual void mc_eval (XglNuPatch *patch);

   // Transform the param space point due to patch subdivision, given
   // which quadrant (-1/+1,-1/+1) sub-patch lies in
   virtual void xform_subdiv (int u_loc, int v_loc);
					
   // Check if there is a border crossing.
   Xgl_boolean check_border_crossing (Xgl_pt_f2d& end_pt,      // Next seg
				      float umin, float umax,  // box-
				      float vmin, float vmax,  //  limits
				      Xgl_nu_border_tp& which_border,
				      Xgl_nu_border_tp& which_other_border);
					    
   // Simple line intersections					
   float find_xsect_u (float u);
   float find_xsect_v (float v);
   
   Xgl_boolean is_horizontal() { return XGL_IS_INFINITE (a); }
   Xgl_boolean is_vertical()   { return XGL_IS_INFINITE (b); }

   // Comparison routines for Bsearching in an array of LinSegments
   static int compare_u (void *seg1, void *seg2)
       { return XglNuSegTrim::ptr_compare_u (&seg1, &seg2); }
   static int compare_v (void *seg1, void *seg2)
       { return XglNuSegTrim::ptr_compare_v (&seg1, &seg2); }

   // Phase I: Get step size & tessellate in parameter space, given U/V step
   // sizes of patch (In this case, step size = 1)
   virtual int get_nsteps (XglNuPatch *patch);
   virtual void tessellate (XglNuPatch *patch, int nsteps,
			    Xgl_boolean do_eval_from_mc,
			    Xgl_boolean do_eval_in_lc,
			    XglNuSegLin *& curr_lin_segment);
   
   
 protected:
   
   // Given the start and end point, and states, compute slopes
   void compute_slopes (Xgl_pt_f2d& pt2,
			Xgl_boolean handle_same_states = TRUE);

   // Data
					
   float a, c;	                   // Eqn: u = a * v + c
   float b, d;                     // Eqn: v = b * u + d   

   Xgl_boolean do_pt_only;    	   // Only base class data is valid
					    
};


   
//
// Array of LinSegs
//

ARRAY (XglNuSegLinArr, XglNuSegLin,);
       
#endif  /* _XGLI_NUSEGLIN_H */
