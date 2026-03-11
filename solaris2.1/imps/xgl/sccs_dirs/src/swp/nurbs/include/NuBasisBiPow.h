/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_BIPOWBASIS_H
#define _XGLI_BIPOWBASIS_H

#ident	"@(#)NuBasisBiPow.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisBiPow.h	1.1	92/05/12 SMI"
//

/************************************************************************
 *
 * File: NuBasisBiPow.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 13:05:58 1992 by Srikanth Subramaniam
 * Last Modified: Wed Nov 20 10:47:01 1992 by Srikanth Subramaniam
 *
 * Bivariate power basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> XglNuBasisBi ---> BiPowBasis
 *
 * Equation of surface is:
 *
 * S(t) = sigma [i=0,nu] sigma [j=0,nv] (b(i,j) * u^i * v^j)
 *
 * Points on the surface are evaluated using Horner's rule
 *
 ************************************************************************/

#include "NuBasisBi.h"
class XglNuBasisUniPow;


class XglNuBasisBiPow : public XglNuBasisBi {

 public:

   // Constructors
   XglNuBasisBiPow() {};
   XglNuBasisBiPow (const int pt_dim, const Xgl_nu_rat pt_rat,
	       const int u_order, const int v_order)
       { set_order (pt_dim, pt_rat, u_order, v_order); };
   XglNuBasisBiPow (XglNuPointArr& points)
       : XglNuBasisBi (points) {};

   virtual ~XglNuBasisBiPow() {};

   // All are Phase II operations
   
   // Evaluate into a univariate basis
   virtual void eval_u (float u, XglNuBasisUniPow& result);
   virtual void eval_v (float v, XglNuBasisUniPow& result);

   
   // Derivatives for computing normals
   virtual void norm_deriv_u (XglNuBasisBiPow& deriv);
   virtual void norm_deriv_v (XglNuBasisBiPow& deriv);
   

 protected:

   // Derivative computation methods
   
   virtual void poly_deriv_u (XglNuBasisBiPow& deriv);
   virtual void poly_deriv_v (XglNuBasisBiPow& deriv);

   virtual void rat_deriv (Xgl_boolean u_flag, XglNuBasisBiPow& deriv );

   // Multiply by another BiPowBasis. ("this" should be 1D!)
   void mul (XglNuBasisBiPow&, XglNuBasisBiPow&);
   
}; // BiPowBasis

   
#endif  /* _XGLI_BIPOWBASIS_H */
