/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisBiBzD.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisBiBzD.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 15 18:36:31 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 10 17:59:02 1992 by Srikanth Subramaniam
 *
 * Derivatives of Bivariate Bezier Basis
 *
 * These are mostly used at compile-stage.
 *
 ************************************************************************/


#include "NuBasisBiBez.h"



// Xgl_nu_binomial coefficients form orders 3 thru 16
static Xgl_nu_binomial binomial = {
#  include "NuBinom.h"
};




// 
// Derivatives in U and V. 
// 

void
XglNuBasisBiBez::deriv_u ( XglNuBasisBiBez& deriv )
{
   if (inq_rat())
       rat_deriv (TRUE, FALSE, deriv);
   else
       poly_deriv_u (deriv);
}


void
XglNuBasisBiBez::deriv_v ( XglNuBasisBiBez& deriv )
{
   if (inq_rat())
       rat_deriv (FALSE, FALSE, deriv);
   else
       poly_deriv_v (deriv);
}



// 
// Second derivatives in U and V
// 

void
XglNuBasisBiBez::deriv_uu ( XglNuBasisBiBez& deriv )
{
   if (inq_rat())
       rat_deriv2 (TRUE, deriv);
   else
       poly_deriv_uu (deriv);
}


void
XglNuBasisBiBez::deriv_vv ( XglNuBasisBiBez& deriv )
{
   if (inq_rat())
       rat_deriv2 (FALSE, deriv);
   else
       poly_deriv_vv (deriv);
}



// 
// Deriv in UV
// 

void
XglNuBasisBiBez::deriv_uv ( XglNuBasisBiBez& deriv )
{
   if (inq_rat())
       rat_deriv_uv (deriv);
   else
       poly_deriv_uv (deriv);
}



// 
// Derivatives in U and V for normal computation. In case of rationals
// we ignore the denominator scale, bcos it is normalized anyway
//

void
XglNuBasisBiBez::norm_deriv_u (XglNuBasisBiBez& deriv)
{
   if (inq_rat())
       rat_deriv (TRUE, TRUE, deriv);
   else
       poly_deriv_u (deriv);
}


void
XglNuBasisBiBez::norm_deriv_v (XglNuBasisBiBez& deriv)
{
   if (inq_rat())
       rat_deriv (FALSE, TRUE, deriv);
   else
       poly_deriv_v (deriv);
}




//
// Functions: Derivatives of polynomial bases
//

void
XglNuBasisBiBez::poly_deriv_u (XglNuBasisBiBez& deriv)
{
   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order()-1, v_order() );

   float u_deg = float (u_order() - 1);

   // bij' = u_deg * delta10 (bij)

   deriv.goto_first();
   FOR_ARRAY2 (deriv, i, j) {
         
      // deriv(i,j) = u_deg * (THIS(i+1,j) - THIS(i,j));
	 
      THIS(i+1,j).sub (THIS(i,j), deriv());
      deriv() *= u_deg;
      
   } END_FOR_ARRAY

} // poly_deriv_u





void
XglNuBasisBiBez::poly_deriv_v ( XglNuBasisBiBez& deriv )
{

   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order(), v_order()-1 );

   float v_deg = float (v_order() - 1);

   // bij' = v_deg * delta01 (bij)

   FOR_ARRAY2 (deriv, i, j) {

      // deriv(i,j) = v_deg * (THIS(i,j+1) - THIS(i,j));
      THIS(i,j+1).sub (THIS(i,j), deriv());
      deriv() *= v_deg;
      
   } END_FOR_ARRAY

	

} // poly_deriv_v




void
XglNuBasisBiBez::poly_deriv_uu ( XglNuBasisBiBez& deriv )
{
   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order()-2, v_order() );

   float u_deg = float (u_order() - 1);

   // bij' = (u_deg)! / (u_deg -2)! * delta20 (bij)

   FOR_ARRAY2 (deriv, i, j) {
         
      // deriv(i,j) = u_deg * (u_deg-1) *
      //		 (THIS(i+2,j) - 2.*THIS(i+1,j) +
      //		  THIS(i,j));

      THIS(i+2,j).add (THIS(i,j), deriv());
      deriv().addmul (THIS(i+1,j), -2.0);
      deriv() *= (u_deg * (u_deg-1));

   } END_FOR_ARRAY
	

} // poly_deriv_uu




void
XglNuBasisBiBez::poly_deriv_vv ( XglNuBasisBiBez& deriv )
{

   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order(), v_order()-2 );

   float v_deg = float (v_order() - 1);

   // bij' = (v_deg)! / (v_deg -2)! * delta02 (bij)

   FOR_ARRAY2 (deriv, i, j) {
         
      // deriv(i,j) = v_deg * (v_deg-1) *
      //		      (THIS(i,j+2) - 2.*THIS(i,j+1) +
      //		       THIS(i,j));
	 
      THIS(i,j+2).add (THIS(i,j), deriv());
      deriv().addmul (THIS(i,j+1), -2.0);
      deriv() *= v_deg * (v_deg-1);

   } END_FOR_ARRAY
	

} // poly_deriv_vv




void
XglNuBasisBiBez::poly_deriv_uv ( XglNuBasisBiBez& deriv )
{
   set_pt_dim_rat();
   
   deriv.set_order ( inq_pt_dim(), inq_rat(), u_order()-1, v_order()-1 );
   
   float u_deg = float (u_order() - 1);
   float v_deg = float (v_order() - 1);


   // bij' = u_deg * v_deg * delta11 (bij)

   FOR_ARRAY2 (deriv, i, j) {

      // deriv(i,j) = u_deg * v_deg *
      //		 (THIS(i+1,j+1) 
      //		 - THIS(i+1,j) - THIS(i,j+1)
      //		 + THIS(i,j) );

      THIS(i+1,j+1).sub (THIS(i+1,j), deriv());
      deriv() -= THIS(i,j+1);
      deriv() += THIS(i,j);
      deriv() *= (u_deg * v_deg);

   } END_FOR_ARRAY


} // poly_deriv_uv


   
//
// Functions: Derivatives of rational bases
// In case the derivative is beign comouted for normal calculation,
// then ignore the denominator, bcos it is only a scale.
//

void
XglNuBasisBiBez::rat_deriv (Xgl_boolean u_flag, Xgl_boolean norm_flag,
		       XglNuBasisBiBez& deriv)
{
   // R = P / W. Get the polynomial and weight parts

   STATIC_ARRAY (XglNuBasisBiBez, p);
   STATIC_ARRAY (XglNuBasisBiBez, w);
   STATIC_ARRAY (XglNuBasisBiBez, pd);
   STATIC_ARRAY (XglNuBasisBiBez, wd);
   STATIC_ARRAY (XglNuBasisBiBez, ww);


   get_non_rat (p); 
   get_weight (w);

   if (norm_flag) {
       if ( u_flag ) {
	  p.poly_deriv_u (pd);
	  w.poly_deriv_u (wd);
	  deriv.set_order (inq_pt_dim(), inq_rat(),
			   2*u_order()-2, 2*v_order()-1 );
      }
      else {
	  p.poly_deriv_v (pd);
	  w.poly_deriv_v (wd);
	  deriv.set_order (inq_pt_dim(), inq_rat(),
			   2*u_order()-1, 2*v_order()-2 );
      }
   }
   else {
       if (u_flag) {
	  p.deriv_u_elev (pd);
	  w.deriv_u_elev (wd);
       }
       else {
	  p.deriv_v_elev (pd);
	  w.deriv_v_elev (wd);
       }
       deriv.set_order (inq_pt_dim(), inq_rat(),
			2*u_order()-1, 2*v_order()-1);
   }


   // R' = ( W*P' - W'*P ) / (W^2)
   // If computing normals, ignore denominator (since it is just a scale
   // and is irrelevant to normal computation)
   
   STATIC_ARRAY (XglNuBasisBiBez, w_pd);
   STATIC_ARRAY (XglNuBasisBiBez, wd_p);
   STATIC_ARRAY (XglNuBasisBiBez, num);

   w.mul ( pd, w_pd );
   wd.mul ( p, wd_p );

   if (norm_flag) {
      
      w_pd.sub ( wd_p, deriv );
   }
   else {

      w_pd.sub ( wd_p, num );
      deriv.set_non_rat ( num );
      
      w.mul ( w, ww );
      deriv.set_weight ( ww );
   }
   

} // rat_deriv



void
XglNuBasisBiBez::rat_deriv2 ( Xgl_boolean u_flag, XglNuBasisBiBez& deriv )
{
   deriv.set_order (inq_pt_dim(), inq_rat(), 3*u_order()-2, 3*v_order()-2);

   // R = P / W. Get the polyynomial and weight parts
   // Also get P', P'', W' and W'', al degree elevated

   STATIC_ARRAY (XglNuBasisBiBez, p);
   STATIC_ARRAY (XglNuBasisBiBez, pd);
   STATIC_ARRAY (XglNuBasisBiBez, pdd);
   STATIC_ARRAY (XglNuBasisBiBez, w);
   STATIC_ARRAY (XglNuBasisBiBez, wd);
   STATIC_ARRAY (XglNuBasisBiBez, wdd);
   
   get_non_rat (p);
   get_weight (w);

   if ( u_flag ) {
      p.deriv_u_elev (pd);
      pd.deriv_u_elev (pdd);
      w.deriv_u_elev (wd);
      wd.deriv_u_elev (wdd);
   }
   else {
      p.deriv_v_elev (pd);
      pd.deriv_v_elev (pdd);
      w.deriv_v_elev (wd);
      wd.deriv_v_elev (wdd);
   }



   // R = ( w * ( w * pdd - 2. * pd * wd ) + p * ( 2. * wd * wd - w * wdd ) )
   //   / ( w * w * w )

   STATIC_ARRAY (XglNuBasisBiBez, t1);
   STATIC_ARRAY (XglNuBasisBiBez, t2);
   STATIC_ARRAY (XglNuBasisBiBez, t3);
   STATIC_ARRAY (XglNuBasisBiBez, t4);
   STATIC_ARRAY (XglNuBasisBiBez, num);
   STATIC_ARRAY (XglNuBasisBiBez, www);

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
   t1.mul ( w, www );

   deriv.set_non_rat ( num );
   deriv.set_weight ( www );


} // rat_deriv_uu




void
XglNuBasisBiBez::rat_deriv_uv ( XglNuBasisBiBez& deriv )
{
   deriv.set_order (inq_pt_dim(), inq_rat(), 3*u_order()-2, 3*v_order()-2);

   // R = P / W. Get the ploynomial and weight parts
   // Also get Pu, Pv, Puv, Wu, Wv, Wuv, all degree-elevated

   STATIC_ARRAY (XglNuBasisBiBez, p);
   STATIC_ARRAY (XglNuBasisBiBez, pu);
   STATIC_ARRAY (XglNuBasisBiBez, pv);
   STATIC_ARRAY (XglNuBasisBiBez, puv);
   STATIC_ARRAY (XglNuBasisBiBez, w);
   STATIC_ARRAY (XglNuBasisBiBez, wu);
   STATIC_ARRAY (XglNuBasisBiBez, wv);
   STATIC_ARRAY (XglNuBasisBiBez, wuv);

   get_non_rat (p);
   get_weight (w);

   p.deriv_u_elev (pu);
   p.deriv_v_elev (pv);
   pu.deriv_v_elev (puv);

   w.deriv_u_elev (wu);
   w.deriv_v_elev (wv);
   wu.deriv_v_elev (wuv);


   // R = ( w * ( w * puv - (pu * wv + pv * wu)) +
   //     p * ( 2. * wu * wv - w * wuv ) )
   //     / ( w * w * w )

   STATIC_ARRAY (XglNuBasisBiBez, t1);
   STATIC_ARRAY (XglNuBasisBiBez, t2);
   STATIC_ARRAY (XglNuBasisBiBez, t3);
   STATIC_ARRAY (XglNuBasisBiBez, t4);
   STATIC_ARRAY (XglNuBasisBiBez, num);
   STATIC_ARRAY (XglNuBasisBiBez, denom);
   STATIC_ARRAY (XglNuBasisBiBez, www);

   w.mul ( puv, t1 );
   wv.mul ( pu, t2 );
   wu.mul ( pv, t3 );
   t2.add ( t3, t4 );
   t1.sub ( t4, t2 );
   w.mul ( t2, t3 );

   wu.mul ( wv, t1 );
   t1.mul_scalar ( 2., t2 );
   w.mul ( wuv, t4 );
   t2.sub ( t4, t1 );
   t1.mul ( p, t4 );

   t3.add ( t4, num );

   w.mul ( w, t1 );
   t1.mul ( w, www );
      
   deriv.set_non_rat ( num );
   deriv.set_weight ( www );


} // rat_deriv_uv




//
// To return the degree-elevated first derivatives (in U and V) 
// of a non-rational basis
//

void 
XglNuBasisBiBez::deriv_u_elev (XglNuBasisBiBez& delev)

{
   set_pt_dim_rat();
   
   // Take the derivative and degree-elevate it
   
   delev.set_order ( inq_pt_dim(), inq_rat(), u_order(), v_order() );
   int n = u_order() - 1;

   for ( int j=0; j < v_order(); j++ ) {

      // delev(0,j) = float (n) * (THIS(1,j) - THIS(0,j));
      XglNuPoint& temp = delev(0,j);
      THIS(1,j).sub (THIS(0,j), temp);
      temp *= n;

      for ( int i=1; i < n; i++ ) {

	 // delev(i,j) = - float (i) * THIS(i-1,j)
         // 		   + float (2*i - n) * THIS(i,j)
         //		   + float (n - i) * THIS(i+1,j);

	 XglNuPoint& delev_pt = delev(i,j);
	 THIS(i-1,j).mul (-i, delev_pt);
	 delev_pt.addmul (THIS(i,j), 2*i - n);
	 delev_pt.addmul (THIS(i+1,j), n - i);
	 
      } // for i

      // delev(n,j) = float (n) * (THIS(n,j) - THIS(n-1,j));
      XglNuPoint& temp1 = delev(n,j);
      THIS(n,j).sub (THIS(n-1,j), temp1);
      temp1 *= n;
      
   } // for j


} // deriv_u_elev



void 
XglNuBasisBiBez::deriv_v_elev (XglNuBasisBiBez& delev)
{

   // Take the derivative and degree-elevate it

   set_pt_dim_rat();
   delev.set_order ( inq_pt_dim(), inq_rat(), u_order(), v_order() );
   int n = v_order() - 1;

   delev.goto_first();
   for ( int i=0; i < u_order(); i++ ) {

      // delev(i,0) = float (n) * (THIS(i,1) - THIS(i,0));
      THIS(i,1).sub (THIS(i,0), delev());
      delev() *= n;
      delev.goto_next();

      for ( int j=1; j < n; j++, delev.goto_next()) {

	 // delev(i,j) = - float (j) * THIS(i,j-1)
	 //		 + float (2*j - n) * THIS(i,j)
	 //		 + float (n - j) * THIS(i,j+1);
	 
	 THIS(i,j-1).mul (-j, delev());
	 delev().addmul (THIS(i,j), 2*j - n);
	 delev().addmul (THIS(i,j+1), n - j);
	 
      } // for j

      // delev(i,n) = float (n) * (THIS(i,n) - THIS(i,n-1));
      THIS(i,n).sub (THIS(i,n-1), delev());
      delev() *= n;
      delev.goto_next();
      
   } // for i


} // deriv_v_elev






//
//  Degree elevate the basis to n times the original degree
//  Rather than performing usual
// degree-elevation n times, we achieve the same effect in one step by
// multiplying the patch with a Bezier one-dimensional function of the same
// degree, whose control points are all equal to 1.
//

void
XglNuBasisBiBez::degelev ( const int n, XglNuBasisBiBez& result )

{
   set_pt_dim_rat();

   int u_d2, v_d2;

   int u_d1 = u_order() - 1;
   if (u_d1 > 0)
       u_d2 = (n - 1) * u_d1;
   else
       // don't degree-elevate constant (deg = 0) polynomials
       u_d2 = 0;

   int u_d = u_d1 + u_d2;

   int v_d1 = v_order() - 1;
   if (v_d1 > 0)
       v_d2 = (n - 1) * v_d1;
   else
       // Don't degree-elevate constant (deg = 0) polynomials
       v_d2 = 0;

   int v_d = v_d1 + v_d2;


   // Result is of order, ( u_d1 + u_d2 + 1, v_d1 + v_d2 + 1 )

   result.set_order ( inq_pt_dim(), inq_rat(), u_d + 1, v_d + 1 );
   
   result.goto_first();
   for ( int i=0; i <= u_d; i++ ) {
      for ( int j=0; j <= v_d; j++, result.goto_next() ) {
      
	 float onebyBB = 1. / (binomial [u_d][i] * binomial [v_d][j]);

	 // Initialize the result (with correct rationaity and dimension)
	 result().clear ();

	 // Take terms of either bases whose exps add up to i and j

	 for ( int pi = XGL_MAX(0, i-u_d2); pi <= XGL_MIN(i, u_d1); pi++ ) {

	    int jstart = XGL_MAX(0, j - v_d2);
	    THIS.goto_elem(pi,jstart);
	    
	    for ( int pj = jstart; pj <= XGL_MIN(j, v_d1); pj++ ) {

		  /*
		      result.points(i,j) += 
			  onebyBB *
			  binomial[u_d1][pi] * binomial[u_d2][i-pi] *
			  binomial[v_d1][pj] * binomial[v_d2][j-pj] *
			  points(pi,pj);
		  */
		     
		  result().addmul
		      (THIS(), onebyBB *
		       binomial[u_d1][pi] * binomial[u_d2][i-pi] *
		       binomial[v_d1][pj] * binomial[v_d2][j-pj]);

	          THIS.goto_next();
               
	    } // for pj

	 } // for pi 

      
      } // for j

   } // for i

   
} // XglNuBasisBiBez::degelev





//
// Function: XglNuBasisBiBez-XglNuBasisBiBez multiplication
// Note that if we are not cross-multiplying,
// (this) points must be 1D !
// The result will be of dimension of other
//

void
XglNuBasisBiBez::mul (XglNuBasisBiBez& other, XglNuBasisBiBez& result, Xgl_boolean cross)
{
   if (! cross)
       if (inq_pt_dim() != 1) {
	  ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuBasisBiBez::mul",
			"THIS must have only 1D points");
       }
   

   other.set_pt_dim_rat();


   // Similar to XglNuBasisUniBez::*

   int u_d1 = u_order() - 1;
   int u_d2 = other.u_order() - 1;

   int u_d = u_d1 + u_d2;

   int v_d1 = v_order() - 1;
   int v_d2 = other.v_order() - 1;

   int v_d = v_d1 + v_d2;


   // Result is of order, ( u_d1 + u_d2 + 1, v_d1 + v_d2 + 1 )

   result.set_order ( other.inq_pt_dim(), other.inq_rat(), u_d + 1, v_d + 1 );

   // Select whether to do a cross product or not
   void (XglNuPoint::*mulfcn) (XglNuPoint&, XglNuPoint&);
   if (cross)
       mulfcn = &XglNuPoint::cross_mul;
   else
       mulfcn = &XglNuPoint::mul;
   
   result.goto_first();
   for ( int i=0; i <= u_d; i++ ) {
      for ( int j=0; j <= v_d; j++, result.goto_next() ) {

	 // Initialize result (with correct dimension and rationality)
	 result().clear ();
	 
	 float onebyBB = 1. / (binomial [u_d][i] * binomial [v_d][j]);


	 // Take terms of either bases whose exps add up to i and j

	 for ( int pi = XGL_MAX(0, i-u_d2); pi <= XGL_MIN(i, u_d1); pi++ ) {

	    int jstart = XGL_MAX(0, j - v_d2);
	    THIS.goto_elem(pi,jstart);
	    other.goto_elem(i-pi,j-jstart);
	       
	    for ( int pj = jstart; pj <= XGL_MIN(j, v_d1); pj++ ) {

		  /*
		      result(i,j) += 
			  onebyBB *
			  binomial[u_d1][pi] * binomial[u_d2][i-pi] *
			  binomial[v_d1][pj] * binomial[v_d2][j-pj] *
			  THIS(pi,pj) * other(i-pi,j-pj);
		  */
		     
		  XglNuPoint temp1;
		  (other().*mulfcn) (THIS(), temp1);
		  result().addmul
		      (temp1, onebyBB *
		       binomial[u_d1][pi] * binomial[u_d2][i-pi] *
		       binomial[v_d1][pj] * binomial[v_d2][j-pj]);

		  THIS.goto_next();
		  other.goto_prev();

	    } // for pj

	 } // for pi 

      
      } // for j

   } // for i

	       
} // mul

