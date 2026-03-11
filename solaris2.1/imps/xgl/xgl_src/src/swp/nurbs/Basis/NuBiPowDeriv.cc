/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBiPowDeriv.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBiPowDeriv.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 13:51:52 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 10 17:58:59 1992 by Srikanth Subramaniam
 *
 * Derivatives of bivariate power basis
 *
 ************************************************************************/


#include "NuBasisBiPow.h"



// 
// Compute the derivatives in U and V for normal computation. 
// 

void
XglNuBasisBiPow::norm_deriv_u ( XglNuBasisBiPow& deriv )
{
   if (inq_rat())
       rat_deriv (TRUE, deriv);
   else
       poly_deriv_u (deriv);
}


void
XglNuBasisBiPow::norm_deriv_v ( XglNuBasisBiPow& deriv )
{
   if (inq_rat())
       rat_deriv (FALSE, deriv);
   else
       poly_deriv_v (deriv);
}



//
// Functions: Derivatives of polynomial bases
//


void
XglNuBasisBiPow::poly_deriv_u ( XglNuBasisBiPow& deriv )
{
   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order()-1, v_order() );

   // bij' = (i + 1) * b(i+1)j

   FOR_ARRAY2 (deriv, i, j) {
      // deriv(i,j) = (i + 1) * THIS(i+1,j);
      THIS(i+1,j).mul (i + 1, deriv());
      
   } END_FOR_ARRAY
	

} // poly_deriv_u




void
XglNuBasisBiPow::poly_deriv_v ( XglNuBasisBiPow& deriv )
{

   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order(), v_order()-1 );

   // bij' = (j + 1) * bi(j+1)

   FOR_ARRAY2 (deriv, i, j) {
      // deriv(i,j) = (j + 1) * THIS(i,j+1);
      THIS(i,j+1).mul (j + 1, deriv());

   } END_FOR_ARRAY
	

} // poly_deriv_v




//
// Functions: Derivatives of rational bases
//

void
XglNuBasisBiPow::rat_deriv (Xgl_boolean u_flag, XglNuBasisBiPow& deriv)
{
   set_pt_dim_rat();
   
   // R = P / W. Get the polynomial and weight parts

   STATIC_ARRAY (XglNuBasisBiPow, p);
   STATIC_ARRAY (XglNuBasisBiPow, w);
   STATIC_ARRAY (XglNuBasisBiPow, pd);
   STATIC_ARRAY (XglNuBasisBiPow, wd);

   get_non_rat (p); 
   get_weight (w);

   if ( u_flag ) {
      p.poly_deriv_u (pd);
      w.poly_deriv_u (wd);
      deriv.set_order (inq_pt_dim(), inq_rat(),
		       2*u_order()-2, 2*v_order()-1);
   }
   else {
      p.poly_deriv_v (pd);
      w.poly_deriv_v (wd);
      deriv.set_order (inq_pt_dim(), inq_rat(),
		       2*u_order()-1, 2*v_order()-2);
   }


   // R' = ( W*P' - W'*P ) / (W^2)
   // However, for normal computation we ignore the denominator
   // because it is just a scale and is irrelevant

   STATIC_ARRAY (XglNuBasisBiPow, w_pd);
   STATIC_ARRAY (XglNuBasisBiPow, wd_p);

   w.mul ( pd, w_pd );
   wd.mul ( p, wd_p );

   w_pd.sub ( wd_p, deriv );
   

} // rat_deriv




//
// Functions: Arithmetic operators
// 
//



// 
// Multiply this basis of 1D points with another basis
// This is used for computing rational derivatives
//

void
XglNuBasisBiPow::mul ( XglNuBasisBiPow& other, XglNuBasisBiPow& result )
{
   if (inq_pt_dim() != 1) {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuBasisUniPow::mul",
		    "THIS must have only 1D points");
      return;
   }
   
   other.set_pt_dim_rat();

   // Similar to UniPowBasis

   int u_d1 = u_order() - 1;
   int u_d2 = other.u_order() - 1;

   int u_d = u_d1 + u_d2;

   int v_d1 = v_order() - 1;
   int v_d2 = other.v_order() - 1;

   int v_d = v_d1 + v_d2;


   // Result is of order, ( u_d1 + u_d2 + 1, v_d1 + v_d2 + 1 )

   result.set_order (other.inq_pt_dim(), other.inq_rat(), u_d + 1, v_d + 1);
   
   result.goto_first();
   for ( int i=0; i <= u_d; i++ ) {
      for ( int j=0; j <= v_d; j++, result.goto_next() ) {
      

	 // Initialize result (with correct dimension and rationality)
	 result().clear ();
	 
	 // Take terms of either bases whose exps add up to i and j

	 for ( int pi = XGL_MAX(0, i-u_d2); pi <= XGL_MIN(i, u_d1); pi++ ) {

	    int jstart = XGL_MAX(0, j - v_d2);
	    THIS.goto_elem(pi,jstart);
	    other.goto_elem(i-pi,j-jstart);
	    
	    for ( int pj = jstart; pj <= XGL_MIN(j, v_d1); pj++ ) {
                  
		  // result(i,j) += 
		  //   THIS(pi,pj) * other(i-pi,j-pj);

		  XglNuPoint temp;
		  other().mul (THIS(), temp);
		  result() += temp;
		     
		  THIS.goto_next();
		  other.goto_prev();
	       
	    } // for pj
			
	 } // for pi 

      
      } // for j

   } // for i

	       
} // mul

