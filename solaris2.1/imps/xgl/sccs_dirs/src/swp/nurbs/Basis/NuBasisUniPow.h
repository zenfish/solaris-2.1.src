/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUBASISUNIPOW_H
#define _XGLI_NUBASISUNIPOW_H

#pragma ident	"@(#)NuBasisUniPow.h	1.8	92/10/23 SMI"	/* SOURCE	*/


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
 * XglArr ---> XglNuPointArr ---> XglNuBasis --->
 *             XglNuBasisUni ---> XglNuBasisUniPow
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
   XglNuBasisUniPow (const int pt_dim, const Xgl_nu_rat pt_rat,
		     const int order)
       : XglNuBasisUni (pt_dim, pt_rat, order) {};
   XglNuBasisUniPow (const XglNuBasisUniPow& points)
       : XglNuBasisUni (points) {};
   virtual ~XglNuBasisUniPow ();

   
   // All are Phase II operations

   // Evaluate
   virtual void eval (float u, Xgl_pt_f3d& pt);
   virtual void eval (float u, Xgl_pt_f2d& pt);
   
   // Evaluate an array of equally spaced points
   virtual void eval_array (int nsteps, XglNuPtF3dArr& points);
   virtual void eval_array (int nsteps, XglNuPtF2dArr& points);


   // Convert to FD basis
   void conv_fd_basis (int nsteps, XglNuBasisUniFd& fd_basis);

   
 protected:

   // Evaluate at a parameter value.
   XglNuPoint& eval_point (float u);

   // Subdivide a power basis: used to convert to FD basis
   void subdivide_basis (int nsteps);
   
}; // UniPowBasis





#endif  /* _XGLI_NUBASISUNIPOW_H */
