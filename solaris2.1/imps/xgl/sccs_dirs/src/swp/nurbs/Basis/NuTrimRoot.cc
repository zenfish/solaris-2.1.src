/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimRoot.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimRoot.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Feb 21 07:54:55 1992 by Srikanth Subramaniam
 * Last Modified: Sun Oct 11 12:09:07 1992 by Leon Shirman
 *
 * Find the root of a Bezier curve
 *
 ************************************************************************/


#include "NuBasisTrim.h"


//
// Finds the first root of the univariate Bezier curve in the interval
// (0,1).  If no root exists, returns FALSE.
//

Xgl_boolean
XglNuBasisTrim::find_root (int ctrl_ix, // 0-crossing bet. this ctrl pt & next
			 float& root) // first root
{
   
   STATIC_ARRAY (XglNuBasisUniBez, left);
   STATIC_ARRAY (XglNuBasisUniBez, right);
   left = (*this);

   const float XGL_NU_ESTIM_TOL = 0.01;      // special estimate
   const int XGL_NU_NUM_ITER_LIM = 15;       // don't exceed this number of iterations

   Xgl_boolean onleft = TRUE;              
   int ind = ctrl_ix;                 // index of 0 crossing
   int num_iter = 0;

   float curroot = 1.0;               // root in the current subinterval
   float actroot = 1.0;               // root in the coords of original curve
   float scale_left = 1.0,            // scales of left and right portions
         scale_right = 0.0;
	 
   float est;
   float val1, val2;                  // values that are interpolated

   set_pt_dim_rat();
   
   int numpts = inq_dim ();
   float invnum = 1.0 / numpts;
   right.set_order (*this);

   // First, check if the first control point is zero
   if (ctrl_ix == 0) {
      left(0).dump_1d_point (val1);
      if (XGL_IS_ZERO (val1)) {
	 root = 0.0;
	 return TRUE;
      }
   }

   while (1) {

      if (onleft) {                   // root may be in the left half

	 // Get the points above above and below zero line

	 left(ind).dump_1d_point (val1);
	 left(ind+1).dump_1d_point (val2);

	 if (XGL_IS_EQUAL (val1, val2))
	     est = XGL_NU_ESTIM_TOL;
	 else {
	    est = invnum * val1 / (val1 - val2);
	    if (XGL_IS_LESSER (est, XGL_NU_ESTIM_TOL))
		est = XGL_NU_ESTIM_TOL;
	 }

	 curroot = est + ind * invnum;

	 
	 // do decast on left, resulting in new left and right
	 left.decast_subdiv (curroot, &left, &right);

	 // Adjust the position of the root in the original curve
	 actroot = actroot - scale_left * (1.0 - curroot);
	 scale_right = scale_left * (1.0 - curroot);
	 scale_left = scale_left * curroot;
      }

      else {                            // root may be in the right half

	 // Get the points above above and below zero line
	 right(ind).dump_1d_point (val1);
	 right(ind+1).dump_1d_point (val2);
	 
	 if (XGL_IS_EQUAL (val1, val2))
	     est = XGL_NU_ESTIM_TOL;
	 else {
	    est = invnum * val1 / (val1 - val2);
	    if (XGL_IS_LESSER (est, XGL_NU_ESTIM_TOL))
		est = XGL_NU_ESTIM_TOL;
	 }

	 curroot = est + ind * invnum;

	 // do decast on right, resulting in new left and right
	 right.decast_subdiv (curroot, &left, &right);
	 
	 // Adjust the position of the root in the original curve
	 actroot = actroot + scale_right * curroot;
	 scale_left = scale_right * curroot;
	 scale_right = scale_right * (1.0 - curroot);
      }

      // Check if we have found the root
      right(0).dump_1d_point (val1);
      if ((XGL_IS_ZERO_EPS (val1, XGL_NU_ROOT_TOL)) ||
	  (num_iter > XGL_NU_NUM_ITER_LIM)) {

	 root = actroot;
	 return TRUE;
      }

      // Find crossing in the left array
      for (int i = 0; i < numpts - 1; i++) {

	 left(i).dump_1d_point (val1);
	 if ((i == 0) && (XGL_IS_ZERO (val1))) {
	    // first control point is 0
	    root = actroot - scale_left;
	    if (! XGL_IS_ZERO (root))         // we are looking for root != 0
	       return TRUE;
	 }
	 left(i+1).dump_1d_point (val2);
	 
	 if (val1 * val2  <= 0.0) {
	    ind = i;
	    onleft = TRUE;
	    break;
	 }
      }

      if (i >= numpts - 1) {

	 // Find crossing in the right array
	 for (i = 0; i < numpts - 1; i++) {
	 
	    right(i+1).dump_1d_point (val2);
	    if ((i == numpts - 2) && (XGL_IS_ZERO (val2))) {
	       // last control point is 0
	       root = actroot + scale_right;
	       return TRUE;
	    }
	    right(i).dump_1d_point (val1);
	 
	    if (val1 * val2 <= 0.0) {
	       ind = i;
	       onleft = FALSE;
	       break;
	    }
	 }

	 if (i >= numpts - 1)                // no root!
	    return FALSE;

      }
      num_iter++;
   }
}



