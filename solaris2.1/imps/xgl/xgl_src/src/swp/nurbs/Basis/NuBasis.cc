/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasis.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuBasis.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 10 17:49:01 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 17 18:10:13 1992 by Srikanth Subramaniam
 *
 * Implementation of General polynomial basis
 *
 ************************************************************************/

// includes
#include "NuBasis.h"
#include "Isqrt.h"
#include <math.h>


// Max weight ratio for calling simpified derivative functions
const float WT_RATIO = 2.5;		


XglNuBasis::~XglNuBasis ()
{
}
   
//
// Functions: Low level routines caled by rational derivative methods
//            These functions operate on rational basis R = P / W.
//            These functions get and set the P and W parts
//


void
XglNuBasis::get_non_rat (XglNuBasis& p)
{

   set_pt_dim_rat();

   p.set_order (inq_pt_dim() - 1, XGL_NU_NONRATIONAL, u_order(), v_order());

   p.goto_first();
   FOR_ARRAY (THIS)
      THIS().get_non_rat (p());
      p.goto_next();
   END_FOR_ARRAY

   
} // get_non_rat



void
XglNuBasis::get_weight (XglNuBasis& w)
{

   set_pt_dim_rat();

   w.set_order (1, XGL_NU_NONRATIONAL, u_order(), v_order());

   w.goto_first();
   FOR_ARRAY (THIS)
      THIS().get_weight (w());
      w.goto_next();
   END_FOR_ARRAY
  
} // get_weight




void
XglNuBasis::set_non_rat (XglNuBasis& p)
{
   set_pt_dim_rat();

   p.goto_first();

   FOR_ARRAY (THIS)
      THIS().set_non_rat (p());
      p.goto_next();
   END_FOR_ARRAY
   
} // set_non_rat




void
XglNuBasis::set_weight (XglNuBasis& w)
{
   set_pt_dim_rat();

   w.goto_first();
   
   FOR_ARRAY (THIS)
      THIS().set_weight (w());
      w.goto_next();
   END_FOR_ARRAY
  
} // set_weight




//
// Divide coordinates by W (convert rational to non-rational)
//
			    
void
XglNuBasis::wdivide ()
{
   set_pt_dim_rat();
   
   set_pt_dim (inq_pt_dim() - 1);
   set_rat (XGL_NU_NONRATIONAL);

   FOR_ARRAY (THIS)
      THIS().wdivide ();
   END_FOR_ARRAY
   
} // wdivide



// 
// Make the basis polynomial (just ignore w)
//

void
XglNuBasis::make_polynomial ()
{
    set_pt_dim (inq_pt_dim() - 1);
    set_rat (XGL_NU_NONRATIONAL);
}





// 
// Check if the weights are close to each other
// 

Xgl_boolean
XglNuBasis::small_weights ()
{
    set_pt_dim_rat();

    float wmax = -1.0;
    float wmin = 1000.0;

    FOR_ARRAY (THIS) {

	float w = THIS().inq_weight ();

	if (w < wmin)
	    wmin = w;
	if (w > wmax)
	    wmax = w;
	
    } END_FOR_ARRAY

	
    // Make sure XGL_MAX weight ratio is smaller than WT_RATIO (= 2.5)
    if (wmax / wmin < WT_RATIO)
        return (TRUE);
    else
        return (FALSE);
}




//
// Arithmetic operations
//
//

void
XglNuBasis::add (XglNuBasis& other, XglNuBasis& result)
{

   set_pt_dim_rat();

   result.set_order (THIS);

   result.goto_first();
   other.goto_first();
   
   FOR_ARRAY (THIS) {
      THIS().add (other(), result());

      other.goto_next();
      result.goto_next();
   } END_FOR_ARRAY


} // add

   

void
XglNuBasis::sub (XglNuBasis& other, XglNuBasis& result)
{

   set_pt_dim_rat();

   result.set_order (THIS);

   result.goto_first();
   other.goto_first();
   
   FOR_ARRAY (THIS) {
      THIS().sub (other(), result());

      other.goto_next();
      result.goto_next();
   } END_FOR_ARRAY

} // sub




//
// Functions: XglNuBasis-scalar multiplication
//
//

void
XglNuBasis::mul_scalar ( float scalar, XglNuBasis& result )
{

   set_pt_dim_rat();

   result.set_order (THIS);

   result.goto_first();
   FOR_ARRAY (THIS)
      THIS().mul (scalar, result());
      result.goto_next();
   END_FOR_ARRAY


} // mul 




//
// Function: Compute the bound of the basis. Find the distance of the
//           farthest control point from the origin
//

float 
XglNuBasis::bound ()
{
   
   set_pt_dim_rat();

   float dist, maxdist = 0.;

   // For every point in the control grid, compute the distance
   // from the origin, and take the maximum of these distances.

   FOR_ARRAY (THIS)
      dist = THIS().distance2();
      if ( dist > maxdist )
	 maxdist = dist;
   END_FOR_ARRAY

   // Have to use exact sqrt here for accuracy
   return ((float) sqrt(maxdist));

} // bound


