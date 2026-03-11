/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisBiPow.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisBiPow.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 13:39:50 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 15:46:42 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/

// includes

#include "NuBasisBiPow.h"
#include "NuBasisUniPow.h"
#include "NuBasisBiPSym.h"


XglNuBasisBiPow::~XglNuBasisBiPow ()
{
}



//
// To evaluate an isoparametric line u = const
// resulting in a curve in the V direction
//

void
XglNuBasisBiPow::eval_u (float u, XglNuBasisUniPow& result)

{

   set_pt_dim_rat();
   result.set_order (inq_pt_dim(), inq_rat(), v_order());
   result.goto_first();

   
   // Sigma (ij) aij*u^i*v^j = Sigma (j) (Sigma (i) aij*u^i) * v^j

   if (XGL_IS_EQUAL (u, 0.) || u_order() == 1) {

      THIS.goto_first();
      result.copy (THIS, v_order());
   }
   
   else if (XGL_IS_EQUAL (u, 1.)) {

      FOR_ARRAY1 (result, j) {

	 result() = THIS(u_order()-1,j);
	 for (register int i = u_order()-2; i >= 0; i--)
	     result() += THIS(i,j);
	 
      } END_FOR_ARRAY
      
   } // if u == 1

   
   else { // Use Horner's rule

      FOR_ARRAY1 (result, j) {
      
	 // result(j) =  Sigma (i) aij*u^i
         // Iterate: result(j) = result(j) * u + THIS(i,j);

	 XglNuPoint& last_pt = THIS(u_order()-1,j);
	 last_pt.muladd (u, THIS(u_order()-2,j), result());
	 
	 for (register int i = u_order()-3; i >= 0; i-- )
	     result().muladd (u, THIS(i,j), result());

      } END_FOR_ARRAY

      
   } // Horner's rule
   

} // eval_u




//
// To evaluate an isoparametric line v = const
// resulting in a curve in the U direction
//

void
XglNuBasisBiPow::eval_v ( float v, XglNuBasisUniPow& result)
{

   set_pt_dim_rat();
   result.set_order (inq_pt_dim(), inq_rat(), u_order());
   result.goto_first();

   // Sigma (ij) aij*u^i*v^j = Sigma (i) (Sigma (j) aij*v^j) * u^i

   if (XGL_IS_EQUAL (v, 0.) || v_order() == 1) {
      FOR_ARRAY1 (result, i)
	  result() = THIS(i,0);
      END_FOR_ARRAY
   }
   
   else if (XGL_IS_EQUAL (v, 1.)) {

      FOR_ARRAY1 (result, i) {
	 
	 goto_elem (i,v_order()-1);
	 result() = THIS();
	 goto_prev();
	 for (register int j = v_order()-2; j >= 0; j--, goto_prev())
	     result() += THIS();
      
      } END_FOR_ARRAY
	  
   } // if v = 1
   
   
   else { // Use Horner's rule

      FOR_ARRAY1 (result, i) {
	 
	 // result(i) =  Sigma (j) aij*v^j
	 // Iterate: result(i) = result(i) * v + THIS(i,j);
	 
	 goto_elem (i, v_order()-1);
	 XglNuPoint& last_pt = THIS();
	 goto_prev();
	 
	 last_pt.muladd (v, THIS(), result());
	 goto_prev();
	 
	 for (register int j = v_order()-3; j >= 0; j--, goto_prev())
	     result().muladd (v, THIS(), result()); 	   
	 
      } END_FOR_ARRAY
      
   }
   
   
} // eval_v


// Dummy dtr

XglNuBasisBiPSym::~XglNuBasisBiPSym()
{
}
