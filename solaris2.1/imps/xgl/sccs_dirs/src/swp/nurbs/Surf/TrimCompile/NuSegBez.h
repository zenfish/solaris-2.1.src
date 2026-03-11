/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSEGBEZ_H
#define _XGLI_NUSEGBEZ_H

#pragma ident	"@(#)NuSegBez.h	1.15	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuSegBez.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Feb  3 12:37:15 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 11:57:25 1992 by Srikanth Subramaniam
 *
 * This class is a Bezier trimming segment. It consists of a Bezier
 * curve in parameter space.
 *
 * XglNuSegTrim ---> XglNuSegLin
 *              ---> XglNuSegBez
 *
 * The base class contained a param space point, and the U & V states.
 * The derived classes describes what lies between this param pt and
 * the next one.
 * In case of XglNuSegBez, it is a Bezier curve represented by control points.
 *
 * All-compile time operations and Phase I XglNuVregion splitting is done in
 * the Bezier form (This involves comuting intersections, extremes, etc of
 * Bezier curves, and subdivision). In Phase I, the Bezier curve is
 * tessellated into LinSegments. These LinSegments are cached in MC, and can
 * be used in subsequent tessellations
 *
 ************************************************************************/

// includes
#include "NuSegTrim.h"
class XglNuBasisTrim;
class XglNuBasisUniBez;
class XglNuSegLinArr;


class XglNuSegBez : public XglNuSegTrim {

 public:

   // Constructors

   XglNuSegBez ();

   // We are only interested in the param pt. No ctrl points
   XglNuSegBez (const Xgl_pt_f2d& pt);

   // Create, copying ctrl points
   XglNuSegBez (XglNuBasisUniBez *ctrl,
		float size_threshold,
		Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		Xgl_boolean handle_same_states = TRUE);
                                  // If U/V states are SAME, set them to 
                                  // INC/DEC based on orientation

   // Create, as a result of subdividing a parent XglNuSegBez into two
   XglNuSegBez (XglNuSegBez& parent, XglNuBasisTrim *sub_ctrl,
		Xgl_boolean is_first_sub_seg);
   
   // Copy ctr		
   XglNuSegBez (const XglNuSegBez& other);

   virtual ~XglNuSegBez();

   
   // These are overriden methods

   virtual XglNuSegTrim *new_copy();
   virtual Xgl_boolean is_linear();
   
   // These are used for computing extreme XglNuVertex types
   virtual float inq_start_slope();
   virtual float inq_end_slope();
   virtual float inq_slope_again (Xgl_boolean is_start);

   virtual Xgl_nu_trim_state inq_end_u_state();
   virtual Xgl_nu_trim_state inq_end_v_state();
   virtual void set_states (Xgl_nu_trim_state u_state,
			    Xgl_nu_trim_state v_state);
   
   
   // Check if there is a border crossing. If there is one, 
   // subdivide at the border
   virtual Xgl_boolean find_border_crossing
       (XglNuSegTrim *next_seg,   // Next seg
	float umin, float umax,   // box-
	float vmin, float vmax,   //  limits
	XglNuSegTrim *& sub_seg1, // sub-
	XglNuSegTrim *& sub_seg2, //  segments
	Xgl_nu_border_tp& which_border);

   // Check if the segment has extremes within
   // If there is one, subdivide at the extreme point
   virtual Xgl_boolean find_extreme_within (XglNuSegTrim *& sub_seg1,
					    XglNuSegTrim *& sub_seg2);
   
   
   // Split a segment into two at a V line. Return FALSE if no intersection
   virtual Xgl_boolean split_u (float u_line, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2);
   virtual Xgl_boolean  split_v (float v_line, XglNuSegTrim *& sub_seg1,
				 XglNuSegTrim *& sub_seg2);
   virtual Xgl_boolean split_v (Xgl_pt_f2d& pt, XglNuSegTrim *& sub_seg1,
				XglNuSegTrim *& sub_seg2);

   // Create a new XglNuSegTrim by
   // transforming from global B-spline to patch coordinates
   virtual XglNuSegTrim *new_xform_param (Xgl_nu_trim_state v_state,
					  float umin, float vmin,
					  float urange, float vrange,
					  XglNuSegTrim * next_seg,
					  Xgl_boolean do_pt_only = FALSE);


   // Evaluate segment in MC, so it can be used for traversal
   virtual void mc_eval (XglNuPatch *patch);
   
   // Transform the param space point due to patch subdivision, given
   // which quadrant (-1/+1,-1/+1) sub-patch lies in
   virtual void xform_subdiv (int u_loc, int v_loc);

   // Phase I: Get step size & tessellate in parameter space, given U/V step
   // sizes of patch
   virtual int get_nsteps (XglNuPatch *patch);
   virtual void tessellate (XglNuPatch *patch, int nsteps,
			    Xgl_boolean do_eval_from_mc,
			    Xgl_boolean do_eval_in_lc,
			    XglNuSegLin *& curr_lin_segment);

   
 protected:

   // Functions:

   // Compute start and end U/V states
   void compute_start_states (Xgl_nu_trim_state&, Xgl_nu_trim_state&,
			      float&, Xgl_boolean&, Xgl_boolean&);
   void compute_end_states (Xgl_nu_trim_state&, Xgl_nu_trim_state&,
			    float&, Xgl_boolean&, Xgl_boolean&);

   // Compute crossing with a given border
   Xgl_boolean compute_border_crossing (int, float, float, float, float,
					Xgl_nu_border_tp,
					XglNuSegTrim *&, XglNuSegTrim *&);
   
   // Check if there is an extreme within
   virtual Xgl_boolean check_extreme_within (int& ctrl_ix,
					     Xgl_boolean& is_u_extreme,
					     Xgl_boolean& is_v_extreme);

   void compute_deriv_bound();
   
   // Operations on cached MC info
   void create_mc_cache (XglNuPatch *, int, XglNuSegLin *&);
   void tessellate_from_mc_cache (XglNuPatch *, int,
				  XglNuSegLin *&, Xgl_boolean);

   
   // Data
   
   XglNuBasisTrim *ctrl;                   // Control points

   float deriv_bound;			   // derivative bound of curve
   float size_threshold;                   // approx threshold
                                           //  (both used for dynamic step)
   
   Xgl_nu_trim_state end_u_state;          // State (INC/DEC/SAME)
   Xgl_nu_trim_state end_v_state;	   // XglNuSegTrim maintains
                                           // start-state

   float start_slope;                      // Start and End slopes
   float end_slope;                        // (used only in compilation)
   
   XglNuSegLinArr *cached_lin_segs;        // Data cached across
					   // tessellations

   Xgl_boolean do_pt_only;                 // Only base class data is
                                           // valid
   
};

#endif  /* _XGLI_NUSEGBEZ_H */
