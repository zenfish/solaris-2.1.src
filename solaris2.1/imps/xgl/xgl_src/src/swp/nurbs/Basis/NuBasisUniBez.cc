/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisUniBez.cc	1.1	92/05/12 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisUniBez.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 16:32:59 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 17 18:52:56 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/


#include "NuBasisUniBez.h"
#include "NuBasisUniSym.h"
#include "NuThresholds.h"


// constant thresholds for evaluation methods

const int XGL_NU_DECAST_THRES = 4; 
const int XGL_NU_HORNER_THRES = 8;


XglNuBasisUniBez::~XglNuBasisUniBez ()
{
}


// 
// Evaluate an array of points, between 0 and 1 for given # steps
// If the Bezier basis is not optimal, convert to a more optimal
// basis
//

void
XglNuBasisUniBez::eval (int nsteps, XglNuPtF3dArr& points)
{
   XglNuBasisUni *optimal_basis = get_optimal_basis (nsteps);
   optimal_basis->eval_array (nsteps, points);
}


void
XglNuBasisUniBez::eval (int nsteps, XglNuPtF2dArr& points)
{
   XglNuBasisUni *optimal_basis = get_optimal_basis (nsteps);
   optimal_basis->eval_array (nsteps, points);
}



//
// Convert into an optimal basis for the given # steps
//

XglNuBasisUni *
XglNuBasisUniBez::get_optimal_basis (int nsteps)
{
   

   // Bezier basis
   
   if (nsteps <= XGL_NU_DECAST_THRES || order() > XGL_NU_MAX_HORNER_ORD)
       return this;

   
   if (nsteps <= XGL_NU_HORNER_THRES || order() == 2) {

      // Power basis
      STATIC_ARRAY (XglNuBasisUniPow, pow_basis);
      this->conv_pow_basis (pow_basis);
      return &pow_basis;
   }

   else {

      // Symmetric power basis
      STATIC_ARRAY (XglNuBasisUniSym, sympow_basis);
      this->conv_sympow_basis (sympow_basis);
      return &sympow_basis;
   }
   

}




//
// Evaluate a whole array of of points
// given the number of steps from 0 to 1
//

#define EVAL_ARRAY(nsteps,points) {					      \
									      \
   points.set_dim (nsteps+1);						      \
   float step = 1./nsteps;						      \
									      \
   float u = 0.;							      \
   FOR_ARRAY (points) {							      \
      									      \
       eval (u, points());						      \
       u += step;							      \
    } END_FOR_ARRAY							      \
									      \
}									      



void
XglNuBasisUniBez::eval_array (int nsteps, XglNuPtF3dArr& points)
{
   EVAL_ARRAY (nsteps, points);
}

void
XglNuBasisUniBez::eval_array (int nsteps, XglNuPtF2dArr& points)
{
   EVAL_ARRAY (nsteps, points);
}


      
   
//
// Function: Evaluate a univariate Bezier basis 
// Use the DeCasteljau algorithm
//

XglNuPoint& 
XglNuBasisUniBez::eval_point ( float u )
{

    STATIC_ARRAY (XglNuBasisUniBez, bezpts);
    
    set_pt_dim_rat();

    if ( XGL_IS_EQUAL (u, 0.0) )
	return first_elem();
    
    else if (XGL_IS_EQUAL (u, 1.0))
	return last_elem();
    
    else {
       
       bezpts = THIS;
       float one_minus_u = 1. - u;
       
	for (register int r = 1; r < order(); r++) {

	    bezpts.goto_first();
	    for (register int i = 0; i < order() - r; i++) {
	       
		// bezpts(i) = (1.0 - u) * bezpts(i) + u * bezpts(i+1);
	       
		XglNuPoint& temp = bezpts();
		temp *= one_minus_u;

		bezpts.goto_next();
		temp.addmul (bezpts(), u);
	    }
	}
	
	return bezpts.first_elem();
     }

    
} // eval_point




//
// We are given a row of points ot evaluate
// Given that the number of steps is 2 or 4, we can use mid-point
// subdivision to do a quick DeCasteljou evaluation of all the points
// We take advantage of the fact that the intermediate points generated
// while evaluating the mid-point yields are the other two points!
//

void
XglNuBasisUniBez::quick_decast (int numseg, Xgl_pt_f3d& start, Xgl_pt_f3d& end,
			   Xgl_pt_f3d& mid, Xgl_pt_f3d& pt14, Xgl_pt_f3d& pt34)
{
    set_pt_dim_rat();

    STATIC_ARRAY (XglNuBasisUniBez, bezpts);
    STATIC_ARRAY (XglNuBasisUniBez, left);
    STATIC_ARRAY (XglNuBasisUniBez, right);

    if (numseg > 2) {
	left.set_order (THIS);
	right.set_order (THIS);
    }

    first_elem().dump_3d_point (start);
    last_elem().dump_3d_point (end);

    if (numseg > 1) {
       
	// Do the first midpoint subdivision

        bezpts = THIS;

	for (int r = 1; r < order(); r++) {

	    bezpts.goto_first();
	    for (register int i = 0; i < order() - r; i++) {
	       
		// bezpts(i) = 0.5 * (bezpts(i) + bezpts(i+1));
	       
		XglNuPoint& temp = bezpts();
		bezpts.goto_next();
		temp += bezpts();
		temp *= .5;
	    }
	    
	    if (numseg > 2) {
	        left(r) = bezpts(0);
		int r1 = u_order()-r-1;
		right(r1) = bezpts(r1);
	    }
	}
	bezpts(0).dump_3d_point (mid);
    }

   
    if (numseg > 2) {
       
	// Do the remaining 2 midpoint subdivisions
       
	left.first_elem() = first_elem();
	right.last_elem() = last_elem();

	for (int r = 1; r < u_order(); r++) {

	   left.goto_first();
	   right.goto_first();
	   for (int i = 0; i < u_order() - r; i++) {

	      // left(i) = .5 * (left(i) + left(i+1))
	      
	      XglNuPoint& ltemp = left();
	      left.goto_next();
	      ltemp += left();
	      ltemp *= .5;

	      XglNuPoint& rtemp = right();
	      right.goto_next();
	      rtemp += right();
	      rtemp *= .5;
	    }
	}
	
	left(0).dump_3d_point (pt14);
	right(0).dump_3d_point (pt34);
    }
     
} // quick_decast


//
// Subdivide the segment at the given value, resulting in left
// and right subsegments
//
void
XglNuBasisUniBez::decast_subdiv (float val,
			    XglNuBasisUniBez *left,
			    XglNuBasisUniBez *right)
{
   set_pt_dim_rat ();

   int ord = order();
   STATIC_ARRAY (XglNuPointArr, bezpts);
   bezpts = (*this);

   left->set_order (*this);
   right->set_order (*this);
   
   (*left)(0) = bezpts(0);
   (*right)(ord-1) = bezpts(ord-1);
   
   for (int r = 1; r < ord; r++) {
      for (int i = 0; i < ord - r; i++) {
	 // bezpts(i) = (1.0 - val) * bezpts(i) + val * bezpts(i+1);
	 XglNuPoint *temp = &bezpts(i);
	 *temp *= (1.0 - val);
	 temp->addmul (bezpts(i+1), val);
      }
      
      (*left)(r) = bezpts(0);
      (*right)(ord-r-1) = bezpts(ord-r-1);
   }

} // decast_subdiv


//
// Phase II: Evaluate a univariate Bezier basis, returning a 2D or 3D point
//
//

void
XglNuBasisUniBez::eval (float u, Xgl_pt_f3d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_3d_point (pt);
}

void
XglNuBasisUniBez::eval (float u, Xgl_pt_f2d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_2d_point (pt);
}
