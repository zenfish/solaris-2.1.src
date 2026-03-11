/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisUniPow.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisUniPow.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 14:51:28 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 15:46:41 1992 by Srikanth Subramaniam
 *
 * Univariate power basis
 *
 ************************************************************************/

#include "NuBasisUniPow.h"



XglNuBasisUniPow::~XglNuBasisUniPow ()
{
}



// 
// Evaluate at a parameter value
// 

void
XglNuBasisUniPow::eval (float u, Xgl_pt_f3d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_3d_point (pt);
}

void
XglNuBasisUniPow::eval (float u, Xgl_pt_f2d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_2d_point (pt);
}


//
// Evaluate a whole array of of points
//

#define EVAL_ARRAY1(nsteps,points) {                                          \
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
XglNuBasisUniPow::eval_array (int nsteps, XglNuPtF3dArr& points)
{
   EVAL_ARRAY1 (nsteps, points);
}

void
XglNuBasisUniPow::eval_array (int nsteps, XglNuPtF2dArr& points)
{
   EVAL_ARRAY1 (nsteps, points);
}



//
// Evaluate a univariate power basis. Return a homogeneous point
// Use Horner's rule
//

XglNuPoint&
XglNuBasisUniPow::eval_point (float u)
{
   set_pt_dim_rat ();

   static XglNuPoint result;

   if (XGL_IS_EQUAL (u, 0.) || order() == 1)
       return this->first_elem();

   
   else if (XGL_IS_EQUAL (u, 1.)) {

      // Simply add all elements
      
      goto_last();
      result = THIS();
      goto_prev();
      for (register int k = order()-2; k >=0; k--, goto_prev())
	  result += THIS();

      return result;
   }
   
       
   else {

      // Iterate: result = result * u + THIS(k)

      goto_last();
      goto_prev();

      last_elem().muladd (u, THIS(), result);
      goto_prev();
      
      for (register int k = order() - 3; k >= 0; k--, goto_prev())
	 result.muladd (u, THIS(), result);

      return result;

   }

   
} // eval_point
   



//
// Given the number of steps to be evaluated, convert to forward differencing
// basis. First subdivide the power basis by n. Then use the lookup table
// to convert to FD basis
//

void
XglNuBasisUniPow::conv_fd_basis (int nsteps, XglNuBasisUniFd& fd_basis)
{
   subdivide_basis (nsteps);
   conv_basis (XGL_NU_POWFD, THIS, (XglNuBasisUni&) fd_basis);
}



//
// Recursive subdivision on a univariate power basis.
//

void
XglNuBasisUniPow::subdivide_basis (int nsteps)
{
   set_pt_dim_rat();

   float one_over_n = 1./ float (nsteps);

   // Multiply by the diagonal matrix 1/N, 1/N^2, 1/N^3

   float mult = 1.;
   FOR_ARRAY (THIS)
      THIS() *= mult;
      mult *= one_over_n;
   END_FOR_ARRAY 

} // subdivide_basis
