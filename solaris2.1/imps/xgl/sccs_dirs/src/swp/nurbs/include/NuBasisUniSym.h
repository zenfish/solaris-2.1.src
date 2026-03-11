
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UNISYMPOWBASIS_H
#define _XGLI_UNISYMPOWBASIS_H

#ident	"@(#)NuBasisUniSym.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisUniSym.h	1.2	92/04/09 SMI"
//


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

   XglNuBasisUniSym () {};
   XglNuBasisUniSym (const int pt_dim, const Xgl_nu_rat pt_rat,
			const int order)
       { set_order (pt_dim, pt_rat, order); };
   XglNuBasisUniSym (XglNuPointArr& points)
       : XglNuBasisUniPow (points) {};

   virtual ~XglNuBasisUniSym () {};

   // All are Phase II operations

   // Evaluate
   inline virtual void sym_eval (float u, Xgl_pt_f3d& pt1, Xgl_pt_f3d& pt2);
   inline virtual void sym_eval (float u, Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2);

   // Evaluate midpoint
   inline virtual void sym_eval_midpoint (Xgl_pt_f3d& pt);
   inline virtual void sym_eval_midpoint (Xgl_pt_f2d& pt);

   // Evaluate an array of equally spaced points
   virtual void eval_array (int nsteps, XglNuPtF3dArr& points);
   virtual void eval_array (int nsteps, XglNuPtF2dArr& points);

   
 protected:

   // Evaluate at a parameter value.
   void sym_eval_point (float u, XglNuPoint& pt1, XglNuPoint& pt2);

}; // SymUniPowBasis


//
// Evaluate at a parameter value
//

inline void
XglNuBasisUniSym::sym_eval (float u, Xgl_pt_f3d& pt1, Xgl_pt_f3d& pt2)
{
   XglNuPoint point1, point2;

   sym_eval_point (u, point1, point2);
   point1.dump_3d_point (pt1);
   point2.dump_3d_point (pt2);
}


inline void
XglNuBasisUniSym::sym_eval (float u, Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2)
{
   XglNuPoint point1, point2;

   sym_eval_point (u, point1, point2);
   point1.dump_2d_point (pt1);
   point2.dump_2d_point (pt2);
}


//
// Evaluate midpoint -- this is just the value of the first coefficient
//

inline void
XglNuBasisUniSym::sym_eval_midpoint (Xgl_pt_f3d& pt)
{
   first_elem().dump_3d_point (pt);
}

inline void
XglNuBasisUniSym::sym_eval_midpoint (Xgl_pt_f2d& pt)
{
   first_elem().dump_2d_point (pt);
}


#endif  /* _XGLI_UNISYMPOWBASIS_H */
