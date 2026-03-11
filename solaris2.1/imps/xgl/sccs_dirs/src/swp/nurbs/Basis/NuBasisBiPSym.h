/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUBASISBIPSYM_H
#define _XGLI_NUBASISBIPSYM_H

#pragma ident	"@(#)NuBasisBiPSym.h	1.1	92/05/12 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuBasisBiPSym.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 13:05:58 1992 by Srikanth Subramaniam
 * Last Modified: Wed Nov 20 10:47:01 1992 by Srikanth Subramaniam
 *
 * Bivariate basis - Power basis in V, Symmetric power basis in U
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> XglNuBasisBi -->
 *
 *        ---> XglNuBasisBiPow ---> XglNuBasisBiPSym
 *
 *
 * Equation of surface is:
 *
 * S(t) = sigma [j=0,nv] ((sigma [i=0,nu] (b(i,j) * u^i)) * v^j)
 *
 * where u is in [-.5, +.5], v is in [0,1].
 *
 * The inner loop points can be computed symmetrically:
 * C(u) = E1(u*u) + u * E2(u*u), where
 *        E1 and E2 are polynomials in terms of u*u.  Thus,
 * C(-u) = E1(u*u) - u * E2(u*u)
 *
 * The outer loop points are computed ordinarily using Horner's rule.
 *
 * This class is derived from XglNuBasisBiPow (ordinary power basis in
 * both U and V).
 *
 ************************************************************************/

// includes
#include "NuBasisBiPow.h"
class XglNuBasisUniSym;



class XglNuBasisBiPSym : public XglNuBasisBiPow {

 public:

   // Constructors
   XglNuBasisBiPSym() {};
   XglNuBasisBiPSym (const int pt_dim, const Xgl_nu_rat pt_rat,
		     const int u_order, const int v_order)
       : XglNuBasisBiPow (pt_dim, pt_rat, u_order, v_order) {};
   XglNuBasisBiPSym (const XglNuBasisBiPSym& points)
       : XglNuBasisBiPow (points) {};
   virtual ~XglNuBasisBiPSym();

 protected:

   
}; // NuBasisBiPSym


#endif /* XGLI_NUBASISBIPSYM_H */
