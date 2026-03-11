/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisTrim.cc	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisTrim.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Feb 13 16:49:02 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 11:23:56 1992 by Srikanth Subramaniam
 *
 * Implementation of TrimBezBasis
 *
 ************************************************************************/


// includes
#include "NuBasisTrim.h"


XglNuBasisTrim::~XglNuBasisTrim()
{
}


// 
// To find intersections of the Bezier trim curve with U/V iso-lines
// using the Bezier root algorithm. Given an iso-line, and the index of
// ctrl point after which ctrl polygon cuts iso-line. ie: consider
// intersections only after this ctrl pt. (This is useful in finding
// mutiple intersections of the Bezier curve with the same iso-line).
//
// Return FALSE if no intersection.
// If TRUE, subdivide at xsection point.
//


Xgl_boolean
XglNuBasisTrim::split (Xgl_nu_uv_dir uv_dir,
			  int ctrl_ix,
			  float iso_line,
			  XglNuBasisTrim *& sub_basis1, // Out: sub-segs
			  XglNuBasisTrim *& sub_basis2) //    (if any)
{
   float root;
   STATIC_ARRAY (XglNuBasisTrim, iso_pts);

   // If ctrl polygon (starting from given ctrl pt) does not cross line,
   // there cannot be an intersection
   if (compare_iso (uv_dir, iso_line, ctrl_ix) != 0)
       return FALSE;
   
   // Get U values minus u_line into the upts array
   get_coord_values (uv_dir, iso_line, iso_pts);

   // Find the root using BEzier root-solver
   if (! iso_pts.find_root (ctrl_ix, root))
       return FALSE;

   // Subdivide at root

   sub_basis1 = new XglNuBasisTrim;
   sub_basis2 = new XglNuBasisTrim;

   decast_subdiv (root, sub_basis1, sub_basis2);

   // To avoid FP problems due to root-solver, force the iso- value of
   // intersection point to be U/V line. This ensures that when we further
   // split the second sub-segment, this same root is not found again!

   set_pt_dim_rat();
   
   if (uv_dir == XGL_NU_U_DIR) {
       sub_basis1->last_elem().set_x (iso_line);
       sub_basis2->first_elem().set_x (iso_line);
    }
   else {
       sub_basis1->last_elem().set_y (iso_line);
       sub_basis2->first_elem().set_y (iso_line);
    }

   return TRUE;
   
}




//
// Compare control polygon with iso-line, starting from given ctrl pt.
// Return -1, 0, 1 depending on
// whether it is left-of/intersects/right-of iso-line. If 0, also return
// the index of ctrl point just after which crossing occurs.
//

int
XglNuBasisTrim::compare_iso (Xgl_nu_uv_dir uv_dir, float iso_line,
				int& ctrl_ix)

{
   set_pt_dim_rat();

   Xgl_boolean curr_state = 0;

   // Take each ctrl pt, starting from given index, and find whether it is
   // <, =, or > the iso-line. If this comparison changed state,
   // then we know there is a crossing. Return the correct ctrl pt index.
   
   for (int i = ctrl_ix; i < inq_dim(); i++) {

      Xgl_pt_f2d ctrl_pt;
      THIS(i).dump_2d_point (ctrl_pt);

      float& coord = (uv_dir == XGL_NU_U_DIR) ? ctrl_pt.x : ctrl_pt.y;
      
      if (XGL_IS_LESSER (coord, iso_line)) {

	 if (curr_state == 1) {
	    ctrl_ix = i-1;
	    return 0;
	 }
	 else
	     curr_state = -1;
      }

      else if (XGL_IS_GREATER (coord, iso_line)) {
	 
	 if (curr_state == -1) {
	    ctrl_ix = i-1;
	    return 0;
	 }
	 else
	     curr_state = 1;
      }

      else { // if XGL_IS_EQUAL (coord, iso_line)

	 ctrl_ix = (i > 0) ? i-1 : 0;
	 return 0;
      }

      
   } // for each ctrl pt


   // Iso-line does not intersect ctrl polygon
   ctrl_ix = -1;
   return curr_state;
   
}





// 
// To find the first U/V extreme within the Bezier trim curve, and if
// there is one, subdivide at the extreme.  Given extreme ctrl pt, and
// whether it a U and/or V extreme		    
// 

Xgl_boolean
XglNuBasisTrim::find_extreme_within (int ctrl_ix,
				   Xgl_boolean is_u_extreme,
				   Xgl_boolean is_v_extreme,
				   XglNuBasisTrim *& sub_basis1,
				   XglNuBasisTrim *& sub_basis2)
{

   // Take the derivative
   STATIC_ARRAY (XglNuBasisTrim, deriv_basis);
   deriv (deriv_basis);

   // 1D derivative bases to find roots in U/V
   STATIC_ARRAY (XglNuBasisTrim, deriv_basis_u);
   STATIC_ARRAY (XglNuBasisTrim, deriv_basis_v);

   
   // Get U and/or V roots (if any) of derivative. Ignore roots at 0 and 1
   
   float u_extreme, v_extreme;
   if (is_u_extreme) {

       deriv_basis.get_coord_values (XGL_NU_U_DIR, 0., deriv_basis_u);

       int guess_ix = ctrl_ix-1;
       if (deriv_basis.compare_iso (XGL_NU_U_DIR, 0., guess_ix) == 0) {

	  is_u_extreme = deriv_basis_u.find_root (guess_ix, u_extreme);
	  if (is_u_extreme &&
	      (XGL_IS_EQUAL (u_extreme, 0.) || XGL_IS_EQUAL (u_extreme, 1.)))
	      is_u_extreme = FALSE;
       }
       else
	   is_u_extreme = FALSE;
       
    }

   if (is_v_extreme) {

       deriv_basis.get_coord_values (XGL_NU_V_DIR, 0., deriv_basis_v);

       int guess_ix = ctrl_ix-1;
       if (deriv_basis.compare_iso (XGL_NU_V_DIR, 0., guess_ix) == 0) {

	  is_v_extreme = deriv_basis_v.find_root (guess_ix, v_extreme);
	  if (is_v_extreme &&
	      (XGL_IS_EQUAL (v_extreme, 0.) || XGL_IS_EQUAL (v_extreme, 1.)))
	      is_v_extreme = FALSE;
       }
       else
	   is_v_extreme = FALSE;
    }

   
   // If derivative has both U and V roots, take the smaller of the two.

   float extreme;
   if (is_u_extreme && is_v_extreme) {
      if (XGL_IS_LESSER (u_extreme, v_extreme)) {
	 is_v_extreme = FALSE;
	 extreme = u_extreme;
      }
      else {
	 is_u_extreme = FALSE;
	 extreme = v_extreme;
      }
   }

   else if (is_u_extreme) 
       extreme = u_extreme;
   else if (is_v_extreme)
       extreme = v_extreme;
   else
       return FALSE;


   // Subdivide original curve at the root

   sub_basis1 = new XglNuBasisTrim;
   sub_basis2 = new XglNuBasisTrim;
   decast_subdiv (extreme, sub_basis1, sub_basis2);

   
   // To avoid FP problems due to root-solver, adjust the ctrl points so
   // that the slopes at the extreme pt are exactly zero.
   // This ensures that when we are finding extremes within the second
   // sub-basis, this same extreme is not found again!

   Xgl_pt_f2d extreme_pt;
   set_pt_dim_rat();
   (*sub_basis2)(0).dump_2d_point (extreme_pt);
   if (is_u_extreme) {
      (*sub_basis1)(sub_basis1->inq_dim()-2).set_x (extreme_pt.x);
      (*sub_basis2)(1).set_x (extreme_pt.x);
   }
   else if (is_v_extreme) {
      (*sub_basis1)(sub_basis1->inq_dim()-2).set_y (extreme_pt.y);
      (*sub_basis2)(1).set_y (extreme_pt.y);
   }       

   return TRUE;
   
} // find_extreme_within





//
// Get U or V coordinate values, substract the isoline from it,
// and store in a 1-dimensional array
//

void
XglNuBasisTrim::get_coord_values (Xgl_nu_uv_dir uv_dir,
				float isoline,
				XglNuBasisTrim& result)
{
   set_pt_dim_rat();
   result.set_order (inq_pt_dim() - 1, inq_rat(), order());

   int u_or_v = (uv_dir == XGL_NU_U_DIR) ? 0 : 1;

   result.goto_first();
   FOR_ARRAY (THIS) {

      float w;

      if (inq_rat() == XGL_NU_RATIONAL) {
	 w = (*this)().inq_weight();
	 result().set_coord (1, w);
      }
      else
	 w = 1.0;

      float c = (*this)().inq_coords()[u_or_v] - w * isoline;
      result().set_coord (0, c);

      result.goto_next();
      
   } END_FOR_ARRAY
       
}

