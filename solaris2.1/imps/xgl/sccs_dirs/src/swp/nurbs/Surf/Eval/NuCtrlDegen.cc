/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuCtrlDegen.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuCtrlDegen.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jan 20 11:49:17 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 17:28:13 1992 by Srikanth Subramaniam
 *
 * Detects degeneracies in a patch at compile-time
 *
 ************************************************************************/

// includes
#include "NuCtrlCompile.h"
#include "NuCtrlDegen.h"
#include "NuBasisBiBez.h"



// 
// Ctr
// 

XglNuCtrlDegen::XglNuCtrlDegen ()
{
   for (int i=0; i < 4; i++) {

      corner[i] = FALSE;
      border[i] = FALSE;
   }
}




// 
// Check patch for degeneracies. Simply compute the MC normal at the four
// corners. If two adjacenct corners have zero normal, then that border is
// a degenerate border. If one corner has a zero normal, and its two adjacent
// corners do not, then that corner is labelled as degenerate
//


// static   
XglNuCtrlDegen *
XglNuCtrlDegen::check_degeneracy (XglNuBasisBiBez *mc_ctrl,
				  float extent)

{

   // Set the proper point dimensions
   mc_ctrl->set_pt_dim_rat ();
   
   // Get the epsilon for zero test comparisons:
   // Use a bigger EPSILON for testing coincident ctrl points
   // Use a smaller one for testing zero normal

   float eps_ctrl = extent * 5.E-3;
   float eps_norm = extent * 1.E-5;

   
   // Test for collapsed ctrl polygon, and zero normal at the four corners
   // If none exist, there is no degeneracy

   Xgl_boolean corner_norm[4];
   Xgl_boolean border_end[4][2];

   if (check_corners (mc_ctrl, corner_norm, border_end,
		      eps_ctrl, eps_norm)) {

      // Degeneracy exists. Given the corner info, figure the exact
      // border and corner degeracies, and initialize the instance
      
      XglNuCtrlDegen *degen_instance = new XglNuCtrlDegen;

      set_degeneracy (degen_instance, mc_ctrl, corner_norm, border_end,
		      eps_ctrl, eps_norm);

      return degen_instance;
   }      
   else
       return NULL;

   
} // check_degeneracy 
   
   


// 
// Test the four corners of the patch for
// 1. Collapsed control points (on either flank of the corner)
// 2. Ctrl pts not collapsed, but normal (cross-pdt of corner ctrl vectors)
//    is zero
//

// Helper: Get a corner and its adjacent ctrl points

static void
XgliNuGetCorner (XglNuBasisBiBez *mc_ctrl, Xgl_nu_corner_tp corner_tp,
		 XglNuPoint *& corner,
		 XglNuPoint *& adj1, XglNuPoint *& adj2)
{
   
   switch (corner_tp) {

    case XGL_NU_LEFT_BOTTOM:
      corner = &(*mc_ctrl)(0,0);
      adj1   = &(*mc_ctrl)(1,0);
      adj2   = &(*mc_ctrl)(0,1);
      break;
    case XGL_NU_LEFT_TOP:
      corner = &(*mc_ctrl)(0,mc_ctrl->v_order()-1);
      adj1   = &(*mc_ctrl)(0,mc_ctrl->v_order()-2);
      adj2   = &(*mc_ctrl)(1, mc_ctrl->v_order()-1);
      break;
    case XGL_NU_RIGHT_BOTTOM:
      corner = &(*mc_ctrl)(mc_ctrl->u_order()-1,0);
      adj1   = &(*mc_ctrl)(mc_ctrl->u_order()-1,1);
      adj2   = &(*mc_ctrl)(mc_ctrl->u_order()-2,0);
      break;
    case XGL_NU_RIGHT_TOP:
      corner = &(*mc_ctrl)(mc_ctrl->u_order()-1,mc_ctrl->v_order()-1);
      adj1   = &(*mc_ctrl)(mc_ctrl->u_order()-2,mc_ctrl->v_order()-1),
      adj2   = &(*mc_ctrl)(mc_ctrl->u_order()-1,mc_ctrl->v_order()-2);
      break;

   } // switch

}


   
// Helper: Given corner, and its adjacent ctrl pts, test if the vectors and
// their cross product (which is the normal at the corner) are zero

static Xgl_boolean
XgliNuTestCorner (XglNuBasisBiBez *mc_ctrl, Xgl_nu_corner_tp corner_tp,
		  float eps_ctrl, float eps_norm,
		  Xgl_boolean& degen_adj1, Xgl_boolean& degen_adj2)
{
   
   // Get the 3D MC points

   XglNuPoint *corner, *adj1, *adj2;
   XgliNuGetCorner (mc_ctrl, corner_tp, corner, adj1, adj2);

   Xgl_pt_f3d corner_pt, adj1_pt, adj2_pt;
   corner->dump_3d_point (corner_pt);
   adj1->dump_3d_point (adj1_pt);
   adj2->dump_3d_point (adj2_pt);

   
   // Compute vectors between corner and its adjacent points
   Xgl_pt_f3d corner_adj1, corner_adj2;
   XGL_VECTOR_COMPUTE (corner_pt, adj1_pt, corner_adj1);
   XGL_VECTOR_COMPUTE (corner_pt, adj2_pt, corner_adj2);

   // Test for "zero" vector lengths and cross product.

   degen_adj1 = XGL_VECTOR_IS_ZERO (corner_adj1, eps_ctrl);
   degen_adj2 = XGL_VECTOR_IS_ZERO (corner_adj2, eps_ctrl);

   Xgl_boolean degen_corner;
   
   if (degen_adj1 || degen_adj2)
       degen_corner = TRUE;

   else {
      Xgl_pt_f3d normal;
      XGL_CROSS_PRODUCT (corner_adj1, corner_adj2, normal);
      
      degen_corner = XGL_VECTOR_IS_ZERO (normal, eps_norm);
   }

   
   return degen_corner;
   
} // XgliNuTestCorner



// static 
Xgl_boolean
XglNuCtrlDegen::check_corners (XglNuBasisBiBez *mc_ctrl,     // ctrl pts
			       Xgl_boolean corner_norm[4],   // output
			       Xgl_boolean border_end[4][2], // output
			       float eps_ctrl,               // epsilons to
			       float eps_norm)               //  use
{
   
   corner_norm[XGL_NU_LEFT_BOTTOM] =
       XgliNuTestCorner (mc_ctrl, XGL_NU_LEFT_BOTTOM,
			 eps_ctrl, eps_norm,
			 border_end[XGL_NU_BOTTOM][0],
			 border_end[XGL_NU_LEFT][0]);

   corner_norm[XGL_NU_LEFT_TOP] =
       XgliNuTestCorner (mc_ctrl, XGL_NU_LEFT_TOP,
			 eps_ctrl, eps_norm,
			 border_end[XGL_NU_LEFT][1],
			 border_end[XGL_NU_TOP][0]);

   corner_norm[XGL_NU_RIGHT_BOTTOM] =
       XgliNuTestCorner (mc_ctrl, XGL_NU_RIGHT_BOTTOM,
			 eps_ctrl, eps_norm,
			 border_end[XGL_NU_RIGHT][0],
			 border_end[XGL_NU_BOTTOM][1]);

   corner_norm[XGL_NU_RIGHT_TOP] =
       XgliNuTestCorner (mc_ctrl, XGL_NU_RIGHT_TOP,
			 eps_ctrl, eps_norm,
			 border_end[XGL_NU_TOP][1],
			 border_end[XGL_NU_RIGHT][1]);

   
   return corner_norm[XGL_NU_LEFT_BOTTOM] || corner_norm[XGL_NU_LEFT_TOP]
       || corner_norm[XGL_NU_RIGHT_BOTTOM] || corner_norm[XGL_NU_RIGHT_TOP];

   
} // check_corners




// 
// Given the info about the four corners, and given that degeneracy exists,
// figure out the exact border and corner degeneracies for the patch.
// May have to look further at
// the intermediate ctrl points
//


// Helper: Test whether the line between two ctrl points is zero

static Xgl_boolean
XgliNuTestCtrlVector (XglNuPoint& ctrl1, XglNuPoint& ctrl2, float eps_ctrl)
{
   // Get the 3D MC points
   Xgl_pt_f3d pt1, pt2;
   ctrl1.dump_3d_point (pt1);
   ctrl2.dump_3d_point (pt2);

   // Compute vectors and test for zero

   Xgl_pt_f3d vec12;
   XGL_VECTOR_COMPUTE (pt1, pt2, vec12);

   return XGL_VECTOR_IS_ZERO (vec12, eps_ctrl);
}


//static
void
XglNuCtrlDegen::set_degeneracy (XglNuCtrlDegen *degen,        // Instance
				XglNuBasisBiBez *mc_ctrl,     // ctrl pts
				Xgl_boolean corner_norm[4],   // Corner
				Xgl_boolean border_end[4][2], //  info
				float eps_ctrl,               // epsilons
				float /*eps_norm*/)           //  to be used
{

   // Border degeneracies

   // If both ends of a border are collapsed, border is assumed to be degen
   // (ignore rare case of ends being collapsed, but not the middle)
   // 
   // OR, If at both ends of a border, the ctrl polygon is collapsed in the
   // other direction, test the ctrl points in between.
   // If they are also collapsed, we have two rows of ctrl points
   // that coincide. Label this border as degen

   for (int b = XGL_NU_LEFT; b <= XGL_NU_BOTTOM; b++)
       degen->border[b] = border_end[b][0] && border_end[b][1];

   if (! degen->border[XGL_NU_LEFT] &&
       border_end[XGL_NU_BOTTOM][0] && border_end[XGL_NU_TOP][0]) {

      degen->border[XGL_NU_LEFT] = TRUE;
      for (int j=1; j < mc_ctrl->v_order()-1; j++)
	 if (! XgliNuTestCtrlVector ((*mc_ctrl)(0,j), (*mc_ctrl)(1,j),
				     eps_ctrl)) {

	    degen->border[XGL_NU_LEFT] = FALSE;
	    break;
	 }
   }
   
   if (! degen->border[XGL_NU_RIGHT] &&
       border_end[XGL_NU_BOTTOM][1] && border_end[XGL_NU_TOP][1]) {

      degen->border[XGL_NU_RIGHT] = TRUE;
      for (int j=1; j < mc_ctrl->v_order()-1; j++)
	 if (! XgliNuTestCtrlVector ((*mc_ctrl)(mc_ctrl->u_order()-1,j),
				     (*mc_ctrl)(mc_ctrl->u_order()-2,j),
				     eps_ctrl)) {

	    degen->border[XGL_NU_RIGHT] = FALSE;
	    break;
	 }
   }
   
   if (! degen->border[XGL_NU_BOTTOM] &&
       border_end[XGL_NU_LEFT][0] && border_end[XGL_NU_RIGHT][0]) {

      degen->border[XGL_NU_BOTTOM] = TRUE;
      for (int i=1; i < mc_ctrl->u_order()-1; i++)
	 if (! XgliNuTestCtrlVector ((*mc_ctrl)(i,0), (*mc_ctrl)(i,1),
				     eps_ctrl)) {

	    degen->border[XGL_NU_BOTTOM] = FALSE;
	    break;
	 }
   }
   
   if (! degen->border[XGL_NU_TOP] &&
       border_end[XGL_NU_LEFT][1] && border_end[XGL_NU_RIGHT][1]) {

      degen->border[XGL_NU_TOP] = TRUE;
      for (int i=1; i < mc_ctrl->u_order()-1; i++)
	 if (! XgliNuTestCtrlVector ((*mc_ctrl)(i,mc_ctrl->v_order()-1),
				     (*mc_ctrl)(i,mc_ctrl->v_order()-2),
				     eps_ctrl)) {

	    degen->border[XGL_NU_TOP] = FALSE;
	    break;
	 }
   }
      

   // Corner degeneracies. Set a corner degeneracy if the corner normal is
   // zero and the flanking borders are not degenerate

   degen->corner[XGL_NU_LEFT_BOTTOM] = corner_norm[XGL_NU_LEFT_BOTTOM] &&
       ! degen->border[XGL_NU_LEFT] && ! degen->border[XGL_NU_BOTTOM];

   degen->corner[XGL_NU_LEFT_TOP] = corner_norm[XGL_NU_LEFT_TOP] &&
       ! degen->border[XGL_NU_LEFT] && ! degen->border[XGL_NU_TOP];

   degen->corner[XGL_NU_RIGHT_BOTTOM] = corner_norm[XGL_NU_RIGHT_BOTTOM] &&
       ! degen->border[XGL_NU_RIGHT] && ! degen->border[XGL_NU_BOTTOM];

   degen->corner[XGL_NU_RIGHT_TOP] = corner_norm[XGL_NU_RIGHT_TOP] &&
       ! degen->border[XGL_NU_RIGHT] && ! degen->border[XGL_NU_TOP];
   
                                       
} // set_degeneracy






// 
// While subdividing a patch with degeneracies,
// set degeneracies for its four sub-patches
// 
// All degeneracies of sub-patches have been set to FALSE in the ctr.
// Just set the relevant ones from the parent
//

void
XglNuCtrlDegen::subdivide (XglNuCtrlDegen *botleft,
			   XglNuCtrlDegen *topleft,
			   XglNuCtrlDegen *topright,
			   XglNuCtrlDegen *botright)
{

   // Transmit corners to corners of sub-patches
   
   botleft->corner[XGL_NU_LEFT_BOTTOM]   = corner[XGL_NU_LEFT_BOTTOM];
   topleft->corner[XGL_NU_LEFT_TOP]      = corner[XGL_NU_LEFT_TOP];
   topright->corner[XGL_NU_RIGHT_TOP]    = corner[XGL_NU_RIGHT_TOP];
   botright->corner[XGL_NU_RIGHT_BOTTOM] = corner[XGL_NU_RIGHT_BOTTOM];

   
   // Transmit each border to borders of the 2 sub-patches that it lies on

   botleft->border[XGL_NU_LEFT] = topleft->border[XGL_NU_LEFT]
       = border[XGL_NU_LEFT];
   botright->border[XGL_NU_RIGHT] = topright->border[XGL_NU_RIGHT]
       = border[XGL_NU_RIGHT];
   botleft->border[XGL_NU_BOTTOM] = botright->border[XGL_NU_BOTTOM]
       = border[XGL_NU_BOTTOM];
   topleft->border[XGL_NU_TOP] = topright->border[XGL_NU_TOP]
       = border[XGL_NU_TOP];

} // subdivide
   


// 
// Does a given U-V point lie on a degeneracy?
// 

Xgl_boolean
XglNuCtrlDegen::pt_is_degenerate (Xgl_pt_f2d& param_pt)
{

   // Check for border degeneracies

   if ((border[XGL_NU_LEFT]   && XGL_IS_EQUAL (param_pt.x, 0.)) ||
       (border[XGL_NU_RIGHT]  && XGL_IS_EQUAL (param_pt.x, 1.)) ||
       (border[XGL_NU_BOTTOM] && XGL_IS_EQUAL (param_pt.y, 0.)) ||
       (border[XGL_NU_TOP]    && XGL_IS_EQUAL (param_pt.y, 1.)))
       return TRUE;

   
   // Check for corner degeneracy

   static Xgl_pt_f2d corner_pt[4] = {{0., 0.}, {0., 1.},     // 4 corners
				     {1., 0.}, {1., 1.}};

   for (int c = XGL_NU_LEFT_BOTTOM; c <= XGL_NU_RIGHT_TOP; c++)
       if (corner[c] && XGL_IS_EQUAL_PT (param_pt, corner_pt[c]))
          return TRUE;
   

   // Point does not lie on a degeneracy
   return FALSE;
}
