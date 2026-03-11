/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuCtrlFlat.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuCtrlFlat.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jun  4 11:11:16 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 17:02:49 1992 by Srikanth Subramaniam
 *
 * Routines for detecting flat patches and checking whether the flat
 * patch boundaries are straight
 *
 ************************************************************************/

// includes

#include "NuCtrlCompile.h"
#include "NuBasisBiBez.h"
#include "Isqrt.h"
#include "NuSurfPrim.h"
#include <math.h>

//
// Check if the patch is flat, and set the flag accordingly
//

void
XglNuCtrlCompile::check_flatness (XglNuSurfPrim *& surf_prim)
{
   float eps = extent * 1e-4;

   // Set point dimensions
   mc_ctrl->set_pt_dim_rat();
   
   Xgl_pt_f3d corner, pt;
   Xgl_pt_f3d diff[3];		// 2 nonzero nonparallel vectors
   // and the current vector
   int index = 0;		// index to diff vectors
   int i1, i2, j1, j2;		// indices into the 2 ctrl points
   Xgl_pt_f3d mc_normal;          // Potential normal
   
   // dump the corner point
   (*mc_ctrl)(0,0).dump_3d_point (corner);
   
   // go in diagonal fashion: 01 10 02 11 20 03 12 21 30 etc...
   // looking for the nonzero difference
   
   for (int i = 1; i < (mc_ctrl->u_order() + mc_ctrl->v_order() - 1); i++) {
      for (int j = 0; j <= i; j++) {
	 
	 // check if the index is within ctrl array range
	 if ((j >= mc_ctrl->u_order()) || ((i-j) >= mc_ctrl->v_order()))
	     continue;
	 
	 (*mc_ctrl)(j,i-j).dump_3d_point (pt);
	 XGL_VECTOR_COMPUTE (corner, pt, diff[index]);
	 
	 if (index < 2) {
	    // still looking for the first 2 nonzero vectors
	    if (! XGL_VECTOR_IS_ZERO (diff[index], eps) ) {
	       if (index == 0) { 	// first vector
		  // set the index into control point array
		  i1 = j;
		  j1 = i-j;
		  index++;
		  // make the length reasonable
		  XGL_VECTOR_ADJUST_LENGTH (diff[0]);
	       }
	       else {		// check for collinearilty
		  XGL_CROSS_PRODUCT (diff[0], diff[1], mc_normal);
		  
		  if (! XGL_VECTOR_IS_ZERO (mc_normal, eps) ) {
		     // OK - found a possible normal
		     // set the index into control point array
		     i2 = j;
		     j2 = i-j;
		     index++;
		     // make the length reasonable
		     XGL_VECTOR_ADJUST_LENGTH (mc_normal);
		  }
	       }
	    }
	 }
	 else {
	    // check if the normal is perp. to the current vector
	    float scalar_pdt = XGL_SCALAR_PRODUCT (diff[2], mc_normal);
	    if (! XGL_IS_ZERO_EPS (scalar_pdt, eps)) {
	       // XglNuPatch not flat!
	       return;
	    }
	 }
      } // for j
   } // for i
   
   if (index < 2) {
       // Degenerate patch -- can't even compute its normal
#ifdef XGL_DBG_NURBS
       cout << "XglNuCtrlCompile::check_flatness: degenerate patch\n";
#endif XGL_DBG_NURBS
       return;
   }
   
   // Allocate storage for flat surface info
   surf_prim = new XglNuSurfFlat (TRUE);
   
   // Make sure the order of the indices create a normal with
   // proper orientation.  So, fake a cross product.
   
   if ((i1 * j2 - j1 * i2) < 0) {

      // flip the direction of the normal
      XGL_VECTOR_NEGATE (mc_normal);
   }
   ((XglNuSurfFlat *)surf_prim)->set_mc_normal (mc_normal);
}




//
// Check if the boundaries of a flat patch are straight
//
// 1  01--->----->---11   2
//    |	              |
//    ^               ^
//    |	              |
//    |               |
//    ^               ^
//    |               |
// 0  00--->----->---10   3
//
//

static void XgliNuGetArrIndex (int, int, int, int, int&, int&);

void
XglNuCtrlCompile::check_straight_bnd ()
{
   // Set point dimensions
   mc_ctrl->set_pt_dim_rat ();
   
   Xgl_pt_f3d corner[4];
   Xgl_pt_f3d edge[4];
   float sqlen[4];
   Xgl_boolean collapsed[4];
   Xgl_pt_f3d pt;
   Xgl_pt_f3d diff, cross;
   
   float eps = extent * 1e-4;
   
   (*mc_ctrl)(0,0).dump_3d_point (corner[0]);
   (*mc_ctrl)(0,mc_ctrl->v_order()-1).dump_3d_point (corner[1]);
   (*mc_ctrl)(mc_ctrl->u_order()-1,mc_ctrl->v_order()-1).dump_3d_point (corner[2]);
   (*mc_ctrl)(mc_ctrl->u_order()-1,0).dump_3d_point (corner[3]);
   
   XGL_VECTOR_COMPUTE (corner[0], corner[1], edge[0]);
   XGL_VECTOR_COMPUTE (corner[1], corner[2], edge[1]);
   XGL_VECTOR_COMPUTE (corner[3], corner[2], edge[2]);
   XGL_VECTOR_COMPUTE (corner[0], corner[3], edge[3]);
   
   for (int ctr = 0; ctr < 4; ctr++) {
      if (XGL_VECTOR_IS_ZERO (edge[ctr], eps)) {
	 collapsed[ctr] = TRUE;
	 sqlen[ctr] = 0.0;
      }
      else {
	 collapsed[ctr] = FALSE;
	 sqlen[ctr] = XGL_SCALAR_PRODUCT (edge[ctr], edge[ctr]);
	 XGL_VECTOR_ADJUST_LENGTH (edge[ctr]);
      }
   }
   
   // Compute the derivatives right away if patch is bilinear
   if ((mc_ctrl->u_order() == 2) && (mc_ctrl->v_order() == 2))
       goto set_derivs;
   
   // Check for straight edges by computing cross products 
   // between differences of boundary control points
   
   for (ctr = 0; ctr < 4; ctr++) {
      
      int order, ind_i, ind_j;
      if ((ctr == 0) || (ctr == 2))
	  order = mc_ctrl->v_order();
      else
	  order = mc_ctrl->u_order();
      
      for (int i = 1; i < order-1; i++) {
	 
	 XgliNuGetArrIndex (mc_ctrl->u_order(), mc_ctrl->v_order(),
			  ctr, i, ind_i, ind_j);
	 (*mc_ctrl)(ind_i,ind_j).dump_3d_point (pt);
	 
	 XGL_VECTOR_COMPUTE (corner[ctr], pt, diff);
	 
	 if (! XGL_VECTOR_IS_ZERO (diff, eps)) {
	    
	    if (collapsed[ctr]) {
		// boundary not straight
		compute_deriv_bounds ();
		return;
	    }
	    
	    XGL_VECTOR_ADJUST_LENGTH (diff);
	    XGL_CROSS_PRODUCT (edge[ctr], diff, cross);
	    if (! XGL_VECTOR_IS_ZERO (cross, eps)) {
		// boundary not straight
		compute_deriv_bounds ();
		return;
	    }
	 }
      }
   }
   
 set_derivs:
   
   // Compute the derivative bounds
   deriv_u_bound = (sqlen[1] > sqlen[3]) ? 
       sqrt (sqlen[1]) : sqrt (sqlen[3]);
   
   deriv_v_bound = (sqlen[0] > sqlen[2]) ? 
       sqrt (sqlen[0]) : sqrt (sqlen[2]);
   
   deriv_uu_bound = deriv_uv_bound = deriv_vv_bound = 0.0;
   
} // check_boundaries



static void
XgliNuGetArrIndex (int u_order, int v_order,
		 int edgenum, int edge_i,
		 int& ind_i, int& ind_j)

{

   switch (edgenum) {

    case 0:		// Edge 00 - 01
      ind_i = 0;
      ind_j = edge_i;
      break;

    case 1:		// Edge 01 - 11
      ind_i = edge_i;
      ind_j = v_order - 1;
      break;

    case 2:		// Edge 10 - 11
      ind_i = u_order - 1;
      ind_j = edge_i;
      break;

    case 3:		// Edge 00 - 10
      ind_i = edge_i;
      ind_j = 0;
      break;
   }
   
}   




