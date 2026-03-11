/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUBASIS_H
#define _XGLI_NUBASIS_H

#pragma ident	"@(#)NuBasis.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasis.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 10 17:35:46 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 12 16:27:36 1992 by Srikanth Subramaniam
 *
 * This class represents a general polynomial basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis
 *
 * A general polynomial basis is an array of points, which are the
 * coefficients of a polynomial basis. This basis could be univariate or
 * bivariate, and could be a Bezier, power or forward differncing basis.
 *
 * All operations on a basis which are independent of the dimension (uni/bi)
 * or nature of the basis, are performed by this general class
 *
 ************************************************************************/


// includes

#include "NuBasisTp.h"
#include "NuPointArr.h"
class XglNuBaseView;
class XglIntArr;


// Class

class XglNuBasis : public XglNuPointArr {

 public:

   // constructors
   XglNuBasis() {};
   XglNuBasis (const int pt_dim, const Xgl_nu_rat pt_rat, 
	       const int u_order, const int v_order = 1)
       { set_dim (pt_dim, pt_rat, u_order, v_order); };

   XglNuBasis (const XglNuBasis& points)
       : XglNuPointArr (points) {};

   virtual ~XglNuBasis ();

   // set and inquire

   int u_order() { return inq_dim_i(); };
   int v_order() { return inq_dim_j(); };
   int order()   { return inq_dim_i(); };
   void set_order (const int pt_dim, const Xgl_nu_rat pt_rat,
		   const int u_order, const int v_order = 1)
       { set_dim (pt_dim, pt_rat, u_order, v_order); };
   void set_order (XglNuBasis& other)
       { set_dim (other.inq_pt_dim(), other.inq_rat(),
		  other.u_order(), other.v_order()); }


   // Divide each point by w (convert from rational to non-rational
    void wdivide();
   
   // Make it polynomial (just ignore w)
   void make_polynomial();

   // Compile: Check if the weights are close to each other
   Xgl_boolean small_weights ();

   // Compile: Compute the bound
   // (distance of farthest ctrl point from origin)
   float bound ();
   
   // General arithmetic operations
   // Perform these operations on each point in the basis array
   
   void add (XglNuBasis& other, XglNuBasis& result);
   void sub (XglNuBasis& other, XglNuBasis& result);
   void mul_scalar (float scalar, XglNuBasis& result);

 protected:

   // Compile:
   // These functions operate on rational basis R = P / W.
   // They get and set the P and W parts of the rational.
   // They are used for rational derivative computations
   
   void get_non_rat (XglNuBasis& p);
   void get_weight (XglNuBasis& w);
   
   void set_non_rat (XglNuBasis& p );
   void set_weight (XglNuBasis& w );
   
}; // Basis



#endif  /* _XGLI_NUBASIS_H */
