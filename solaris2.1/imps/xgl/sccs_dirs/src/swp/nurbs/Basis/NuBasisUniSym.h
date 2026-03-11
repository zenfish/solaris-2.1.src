
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUBASISUNISYM_H
#define _XGLI_NUBASISUNISYM_H

#pragma ident	"@(#)NuBasisUniSym.h	1.2	92/04/09 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisUniSym.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Created:       Mon May 11 14:12:01 1992 by Leon Shirman
 * Last Modified: Wed Nov 20 10:47:03 1991 by Srikanth Subramaniam
 *
 * Univariate symmetric power basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> XglNuBasisUni --->
 *             XglNuBasisUniPow ---> XglNuBasisUniSym
 *
 * Equation of curve is:
 *
 * C(t) = sigma [i=0,n] (b(i) * t^i)
 * where
 *      b(i) are the control points, t ranges from -0.5 to 0.5
 *
 * Points are evaluated symmetrically:
 * C(t) = E1(t*t) + t * E2(t*t), where
 *        E1 and E2 are polynomials in terms of t*t.  Thus,
 * C(-t) = E1(t*t) - t * E2(t*t)
 *
 ************************************************************************/

// includes
#include "NuBasisUniPow.h"


class XglNuBasisUniSym : public XglNuBasisUniPow {

 public:

   // constructors
   XglNuBasisUniSym() {};
   XglNuBasisUniSym (const int pt_dim, const Xgl_nu_rat pt_rat,
			const int order)
       : XglNuBasisUniPow (pt_dim, pt_rat, order) {};
   XglNuBasisUniSym (const XglNuBasisUniSym& points)
       : XglNuBasisUniPow (points) {};
   virtual ~XglNuBasisUniSym();

   
   // All are Phase II operations

   // Evaluate
   virtual void sym_eval (float u, Xgl_pt_f3d& pt1, Xgl_pt_f3d& pt2);
   virtual void sym_eval (float u, Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2);

   // Evaluate midpoint
   virtual void sym_eval_midpoint (Xgl_pt_f3d& pt);
   virtual void sym_eval_midpoint (Xgl_pt_f2d& pt);

   // Evaluate an array of equally spaced points
   virtual void eval_array (int nsteps, XglNuPtF3dArr& points);
   virtual void eval_array (int nsteps, XglNuPtF2dArr& points);

   
 protected:

   // Evaluate at a parameter value.
   void sym_eval_point (float u, XglNuPoint& pt1, XglNuPoint& pt2);

}; // SymUniPowBasis


#endif  /* _XGLI_NUBASISUNISYM_H */
