/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UNIPOWBASIS_H
#define _XGLI_UNIPOWBASIS_H

#ident	"@(#)NuBasisUniPow.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisUniPow.h	1.1	92/05/12 SMI"
//


/************************************************************************
 *
 * File: NuBasisUniPow.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 14:44:18 1992 by Srikanth Subramaniam
 * Last Modified: Wed Nov 20 10:47:03 1992 by Srikanth Subramaniam
 *
 * Univariate power basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> XglNuBasisUni ---> UniPowBasis
 *
 * Equation of curve is:
 *
 * C(t) = sigma [i=0,n] (b(i) * t^i)
 * where
 *      b(i) are the control points
 *
 * Points on the curve are evaluated using Horner's rule
 *
 ************************************************************************/

// includes
#include "NuBasisUni.h"
class XglNuBasisUniFd;


class XglNuBasisUniPow : public XglNuBasisUni {

 public:

   // constructors

   XglNuBasisUniPow() {};
   XglNuBasisUniPow (const int pt_dim, const Xgl_nu_rat pt_rat, const int order)
       { set_order (pt_dim, pt_rat, order); };
   XglNuBasisUniPow (XglNuPointArr& points)
       : XglNuBasisUni (points) {};

   virtual ~XglNuBasisUniPow () {};

   // All are Phase II operations

   // Derivatives
   void deriv (XglNuBasisUniPow&) {};
   void deriv2 (XglNuBasisUniPow&) {};

   // Evaluate
   inline virtual void eval (float u, Xgl_pt_f3d& pt);
   inline virtual void eval (float u, Xgl_pt_f2d& pt);
   
   // Evaluate an array of equally spaced points
   virtual void eval_array (int nsteps, XglNuPtF3dArr& points);
   virtual void eval_array (int nsteps, XglNuPtF2dArr& points);


   // Convert to FD basis
   void conv_fd_basis (int nsteps, XglNuBasisUniFd& fd_basis);

   
 protected:

   // Evaluate at a parameter value.
   XglNuPoint& eval_point (float u);

   // Derivative computation methods
   // (not implemented bcos we don't really need them)

   virtual void poly_deriv (XglNuBasisUniPow&) {};
   virtual void poly_deriv2 (XglNuBasisUniPow&) {};
   virtual void rat_deriv (Xgl_boolean, XglNuBasisUniPow&) {};
   virtual void rat_deriv2 (XglNuBasisUniPow&) {};

   // Subdivide a power basis: used to convert to FD basis
   void subdivide_basis (int nsteps);
   
}; // UniPowBasis




// 
// Evaluate at a parameter value
// 

inline void
XglNuBasisUniPow::eval (float u, Xgl_pt_f3d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_3d_point (pt);
}

inline void
XglNuBasisUniPow::eval (float u, Xgl_pt_f2d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_2d_point (pt);
}


#endif  /* _XGLI_UNIPOWBASIS_H */
