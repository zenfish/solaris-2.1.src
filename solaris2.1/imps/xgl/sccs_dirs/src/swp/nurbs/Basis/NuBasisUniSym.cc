/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisUniSym.cc	1.3	92/04/09 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisUniSym.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Created:       Mon May 11 14:12:01 1992 by Leon Shirman
 * Last Modified: Wed Sep 23 13:42:14 1992 by Srikanth Subramaniam
 *
 * Symmetric Univariate power basis
 *
 ************************************************************************/

#include "NuBasisUniSym.h"


XglNuBasisUniSym::~XglNuBasisUniSym()
{
}


//
// Evaluate a whole array of of points
//

#define EVAL_ARRAY2(nsteps,points) {                                          \
									      \
   points.set_dim (nsteps+1);						      \
                                                                              \
   int halfsteps = (nsteps+1) / 2;                                            \
   float step = 1./nsteps;						      \
									      \
   float u = -0.5;							      \
   for (int i = 0; i < halfsteps; i++) {                                      \
                                                                              \
       sym_eval (u, points(i), points(nsteps-i));                             \
       u += step;							      \
   }                                                                          \
   if (nsteps % 2 == 0)                                                       \
      sym_eval_midpoint (points(halfsteps));                                  \
 }									      


void
XglNuBasisUniSym::eval_array (int nsteps, XglNuPtF3dArr& points)
{
   EVAL_ARRAY2 (nsteps, points);
}

void
XglNuBasisUniSym::eval_array (int nsteps, XglNuPtF2dArr& points)
{
   EVAL_ARRAY2 (nsteps, points);
}



//
// Evaluate a symmetric univariate power basis. 
// Represent C(t) = E1(t*t) + t * E2(t*t), where E1 and E2 are polynomials
// in terms of t*t.  Then C(-t) = E1(t*t) - t * E2(t*t)
//

void
XglNuBasisUniSym::sym_eval_point (float u, XglNuPoint& pt1, XglNuPoint& pt2)
{
   
   set_pt_dim_rat ();

   XglNuPoint e1, e2;
   register int k;

   // result = result * u + THIS(k)

   // Compute polynomials E1 and E2.  Note that we don't know yet which
   // one should be multiplied with u.

   
   // Optimize for orders 1 and 2
   
   if (order() <= 2) {
      
      if (order() == 1) {
	 pt1 = first_elem();
	 pt2 = pt1;
      }

      else { // if order() == 2), pt1 = P1 * u + P0; pt2 = - P1 * u + P0

	 last_elem().muladd (u, first_elem(), pt1);
	 last_elem().muladd (-u, first_elem(), pt2);
      }

      return;
   }
   

   // Order now > 2
   
   float u2 = u * u;
   
   goto_last();
   e1 = THIS();

   for (k = order() - 3; k >= 0;  k -= 2) {
	 
      goto_prev();
      goto_prev();

      e1.muladd (u2, THIS(), e1);
   }
   
   // now compute E2
   goto_elem (order() - 2);
   e2 = THIS();
      
   for (k = order() - 4; k >= 0;  k -= 2) {
      
      goto_prev();
      goto_prev();

      e2.muladd (u2, THIS(), e2);
   }
      

   // Compute a pair of symmetric points
   if (order() % 2 == 0) {
      e1 *= u;
      e2.add (e1, pt1);
      e2.sub (e1, pt2);
   }
   else {
      e2 *= u;
      e1.add (e2, pt1);
      e1.sub (e2, pt2);
   }
      
   
} // sym_eval_point
   

//
// Evaluate at a parameter value
//

void
XglNuBasisUniSym::sym_eval (float u, Xgl_pt_f3d& pt1, Xgl_pt_f3d& pt2)
{
   XglNuPoint point1, point2;

   sym_eval_point (u, point1, point2);
   point1.dump_3d_point (pt1);
   point2.dump_3d_point (pt2);
}


void
XglNuBasisUniSym::sym_eval (float u, Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2)
{
   XglNuPoint point1, point2;

   sym_eval_point (u, point1, point2);
   point1.dump_2d_point (pt1);
   point2.dump_2d_point (pt2);
}


//
// Evaluate midpoint -- this is just the value of the first coefficient
//

void
XglNuBasisUniSym::sym_eval_midpoint (Xgl_pt_f3d& pt)
{
   first_elem().dump_3d_point (pt);
}

void
XglNuBasisUniSym::sym_eval_midpoint (Xgl_pt_f2d& pt)
{
   first_elem().dump_2d_point (pt);
}
