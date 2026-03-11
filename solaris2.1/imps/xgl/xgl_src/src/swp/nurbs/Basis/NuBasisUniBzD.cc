/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisUniBzD.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

 
/************************************************************************
 *
 * File: NuBasisUniBzD.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 24 11:54:49 1992 by Leon Shirman
 * Last Modified: Mon Aug 10 18:04:11 1992 by Srikanth Subramaniam
 *
 * Derivatives of Bezier basis. These routines are mostly used at compile
 * stage. However if the tessellation is being done in Bezier basis,
 * the polynomial derivative routines are used.
 *
 ***********************************************************************/

#include "NuBasisUniBez.h"


// Xgl_nu_binomial coefficients form orders 3 thru 16
static Xgl_nu_binomial binomial = {
#  include "NuBinom.h"
};



//
// Derivative computation
// Depending on rationality, call the appropriate method
//

// 
// First derivative
// 

void
XglNuBasisUniBez::deriv (XglNuBasisUniBez& basis)
{
   if (inq_rat())
       rat_deriv (basis);
   else
       poly_deriv (basis);
}



// 
// Second derivative
// 

void
XglNuBasisUniBez::deriv2 (XglNuBasisUniBez& basis) 
{
   if (inq_rat())
       rat_deriv2 (basis);
   else
       poly_deriv2 (basis);
}


//
// There are separate methods for derivatives of 
// rational and non-rational basis
//

// 
// Compile & Phase II: Polynomial derivatives
// 

void
XglNuBasisUniBez::poly_deriv (XglNuBasisUniBez& deriv)
{
   set_pt_dim_rat();

   deriv.set_order (inq_pt_dim(), inq_rat(), order() - 1);

   float deg = float (order() - 1);

   // P' = sigma ( n * delta(bi) )

   FOR_ARRAY1 (deriv, i) {

      // deriv(i) = deg * (THIS(i+1) - THIS(i) );
      THIS(i+1).sub (THIS(i), deriv());
      deriv() *= deg;

   } END_FOR_ARRAY

} // poly_deriv




void
XglNuBasisUniBez::poly_deriv2 (XglNuBasisUniBez& deriv)
{
   set_pt_dim_rat();

   deriv.set_order (inq_pt_dim(), inq_rat(), order() - 2);

   float deg = float (order() - 1);

   // P'' = sigma ( n * (n-1) * delta2(bi) )

   FOR_ARRAY1 (deriv, i) {
      // deriv(i) = deg * (deg-1) * 
      //		( THIS(i+2) - 2*THIS(i+1) + THIS(i) );

      THIS(i+2).add (THIS(i), deriv());
      deriv().addmul (THIS(i+1), -2.0);
      deriv() *= (deg * (deg-1));

   } END_FOR_ARRAY

} // poly_deriv2



// 
// Compile: Rational derivatives
// 

void 
XglNuBasisUniBez::rat_deriv (XglNuBasisUniBez& deriv)
{

   deriv.set_order (inq_pt_dim(), inq_rat(), 2*order() - 1);

   // R = P / W. Get the polynomial and weight parts

   STATIC_ARRAY (XglNuBasisUniBez, p);
   STATIC_ARRAY (XglNuBasisUniBez, w);
   STATIC_ARRAY (XglNuBasisUniBez, pd);
   STATIC_ARRAY (XglNuBasisUniBez, wd);

   get_non_rat (p);
   get_weight (w);


   // R' = ( W*P' - W'*P ) / (W^2)

   p.deriv_elev (pd);
   w.deriv_elev (wd);

   STATIC_ARRAY (XglNuBasisUniBez, w_pd);
   STATIC_ARRAY (XglNuBasisUniBez, wd_p);
   STATIC_ARRAY (XglNuBasisUniBez, num);
   STATIC_ARRAY (XglNuBasisUniBez, ww);

   w.mul ( pd, w_pd );
   wd.mul ( p, wd_p );

   w_pd.sub ( wd_p, num );
   w.mul ( w, ww );

   deriv.set_non_rat ( num );
   deriv.set_weight ( ww );

} // rat_deriv



void
XglNuBasisUniBez::rat_deriv2 (XglNuBasisUniBez& deriv)
{

   deriv.set_order (inq_pt_dim(), inq_rat(), 3*order() - 2);

   //  R = P / W. Get the polynomial and weight parts
   // Also get P', P'', W' and W'', all degree elevated.

   STATIC_ARRAY (XglNuBasisUniBez, p);
   STATIC_ARRAY (XglNuBasisUniBez, pd);
   STATIC_ARRAY (XglNuBasisUniBez, pdd);
   STATIC_ARRAY (XglNuBasisUniBez, w);
   STATIC_ARRAY (XglNuBasisUniBez, wd);
   STATIC_ARRAY (XglNuBasisUniBez, wdd);

   get_non_rat (p);
   get_weight (w);

   p.deriv_elev (pd);
   pd.deriv_elev (pdd);
   w.deriv_elev (wd);
   wd.deriv_elev (wdd);



   // R = ( w * ( w * pdd - 2. * pd * wd ) + p * ( 2. * wd * wd - w * wdd ) )
   //   / ( w * w * w )

   STATIC_ARRAY (XglNuBasisUniBez, t1);
   STATIC_ARRAY (XglNuBasisUniBez, t2);
   STATIC_ARRAY (XglNuBasisUniBez, t3);
   STATIC_ARRAY (XglNuBasisUniBez, t4);
   STATIC_ARRAY (XglNuBasisUniBez, num);
   STATIC_ARRAY (XglNuBasisUniBez, denom);
   STATIC_ARRAY (XglNuBasisUniBez, ww);


   w.mul ( pdd, t1 );
   wd.mul ( pd, t2 );
   t2.mul_scalar ( 2., t3 );
   t1.sub ( t3, t2 );
   w.mul ( t2, t3 );

   wd.mul ( wd, t1 );
   t1.mul_scalar ( 2., t2 );
   w.mul ( wdd, t4 );
   t2.sub ( t4, t1 );
   t1.mul ( p, t4 );

   t3.add ( t4, num );

   w.mul ( w, t1 );
   t1.mul ( w, denom );

   deriv.set_non_rat ( num );
   deriv.set_weight ( denom );


} // rat_deriv



//
// Return the degree-elevated derivative of a non-rational basis
//

void
XglNuBasisUniBez::deriv_elev (XglNuBasisUniBez& delev)
{
   set_pt_dim_rat();

   // Take the derivative and degree-elevate it

   // b'(j) = n * ( b(j+1) - b(j) )
   // So b'(elev)(j) = (j/n) * b'(j-1) + (1- j/n) * b'(j)
   //                = j * (b(j) - b(j-1)) + (n - j) * (b(j+1) - b(j))
   //                = -j * b(j-1) + (2*j - n)*b(j) + (n -j) * b(j+1)

   delev.set_order ( inq_pt_dim(), inq_rat(), order() );
   int n = order() - 1;
   delev.goto_first();

   // delev.points(0) = float (n) * (points(1) - points(0));
   THIS(1).sub (THIS(0), delev());
   delev() *= n;
   delev.goto_next();

   for (int i=1; i < n; i++, delev.goto_next()) {

      // delev(i) = - float (i) * THIS(i-1) 
      //	    + float (2*i - n) * THIS(i)
      //	    + float (n - i) * THIS(i+1);
      THIS(i-1).mul (-i, delev());
      delev().addmul (THIS(i), 2*i - n);
      delev().addmul (THIS(i+1), n - i);
   }

   // delev.points(n) = float (n) * (points(n) - points(n-1));

   THIS(n).sub (THIS(n-1), delev());
   delev() *= n;

} // deriv_elev





// 
// Degree elevate n times and put result in another basis
// 

void
XglNuBasisUniBez::degelev ( const int n, XglNuBasisUniBez& result )
{
   set_pt_dim_rat();

   int d1 = order() - 1;
   int d2;
   if (d1 > 0)
       d2 = (n - 1) * d1;
   else
       d2 = 0;

   int d = d1 + d2;


   // Result is of order, d1 + d2 + 1
   
   result.set_order ( inq_pt_dim(), inq_rat(), d + 1 );
   result.goto_first();
   
   for (int k=0; k <= d; k++, result.goto_next()) {
      
      result().clear ();
      float onebyB = 1. / binomial [d][k];	
      
      // Take terms of either basis whose exps add upto k
      
      int jstart = XGL_MAX(0, k - d2);
      THIS.goto_elem(jstart);
      
      for (int j = jstart; j <= XGL_MIN(k, d1);
	   j++, THIS.goto_next()) {

	  // result(k) += onebyB * 
	  // 		   binomial[d1][j] * binomial[d2][k-j] *
	  // 		   points(j);
	  result().addmul (THIS(), onebyB * 
			   binomial[d1][j] * binomial[d2][k-j]);

      } // for j      
      
   } // for k
   

} // degelev





// 
// Multiply one basis with another. Assume that this basis has only
// 1-D points (scalars). This operation is used to compute rational
// derivatives.
//

void
XglNuBasisUniBez::mul ( XglNuBasisUniBez& other, XglNuBasisUniBez& result )
{
   if (inq_pt_dim() != 1) {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuBasisUniBez::mul",
		    "THIS must have only 1D points");
      return;
   }
      
   other.set_pt_dim_rat();

   
   int d1 = order() - 1;
   int d2 = other.order() - 1;

   int d = d1 + d2;


   // Result is of order, d1 + d2 + 1

   result.set_order ( other.inq_pt_dim(), other.inq_rat(), d + 1 );
   result.goto_first();

   for (int k=0; k <= d; k++, result.goto_next()) {

      result().clear ();
      float onebyB = 1. / binomial [d][k];	

      // Take terms of either basis whose exps add upto k

      int jstart = XGL_MAX (0, k - d2);
      THIS.goto_elem(jstart);
      other.goto_elem(k-jstart);
      
      for (int j = jstart; j <= XGL_MIN(k, d1); j++) {

	    // result(k) += onebyB * 
	    // 		   binomial[d1][j] * binomial[d2][k-j] *
	    // 		   points(j) * other.points(k-j);
	    XglNuPoint temp;
	    other().mul (THIS(), temp);
	    result().addmul (temp, onebyB * 
		binomial[d1][j] * binomial[d2][k-j]);

	 THIS.goto_next();
	 other.goto_prev();
	 
      } // for j

   
   } // for k
   

} // mul




