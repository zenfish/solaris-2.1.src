/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UNIBEZBASIS_H
#define _XGLI_UNIBEZBASIS_H

#ident	"@(#)NuBasisUniBez.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisUniBez.h	1.1	92/05/12 SMI"
//


/************************************************************************
 *
 * File: NuBasisUniBez.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 14:31:36 1992 by Srikanth Subramaniam
 * Last Modified: Mon Feb 24 11:22:13 1992 by Leon Shirman
 *
 * Univariate Bezier basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasisUni ---> UniBezBasis
 *
 * The points are the Bezier control points of a curve, and hence have
 * its mathematical properties (eg: convex hull).
 *
 * Equation of a rational Bezier curve is:
 *
 *    C(t) = sum [i=0,n] (w(i) * b(i) * B(n,i)) /
             sum [i=0,n] (w(i) * B(n,i))
 *    where
 *         b(i) are the control points
 *         w(i) are the weights 
 *         B(n,i) = (n Choose i) * t^i * (1-t)^(n-i)
 *
 * (refer to Farin: Curves and Surfaces in CAGD for the mathematics)
 *
 * Points on the curve are evaluated using Decasteljau's algorithm
 *
 ************************************************************************/


#include "NuBasisUni.h"
class XglNuBasisUniPow;
class XglNuBasisUniSym;


class XglNuBasisUniBez : public XglNuBasisUni {

 public:

   // constructors
   
   XglNuBasisUniBez() {};
   XglNuBasisUniBez (const int pt_dim, const Xgl_nu_rat pt_rat,
		     const int order)
       { set_order (pt_dim, pt_rat, order); };
   XglNuBasisUniBez (XglNuPointArr& points)
       : XglNuBasisUni (points) {};

   virtual ~XglNuBasisUniBez () {};


   // Compile: Derivatives
   void deriv (XglNuBasisUniBez&);
   void deriv2 (XglNuBasisUniBez&);

   // Compile: Degree-elevate n times
   void degelev (const int n, XglNuBasisUniBez& result);


   // Phase II: Evaluate an array of points from 0 to 1 in given # steps
   // (perhaps by converting to a more
   // optimal basis such as power or forward differencing)
   virtual void eval (int nsteps, XglNuPtF3dArr& points);
   virtual void eval (int nsteps, XglNuPtF2dArr& points);

   // Phase II: Evaluate A point
   inline virtual void eval (float u, Xgl_pt_f3d& pt);
   inline virtual void eval (float u, Xgl_pt_f2d& pt);
   

   // Phase II: Quick deCasteljau evaluation by mid-point subdivision
   void quick_decast (int numseg, Xgl_pt_f3d& start, Xgl_pt_f3d& end,
		      Xgl_pt_f3d& mid, Xgl_pt_f3d& pt14, Xgl_pt_f3d& pt34);

   // Phase II: Evaluate an array
   virtual void eval_array (int nsteps, XglNuPtF3dArr& points);
   virtual void eval_array (int nsteps, XglNuPtF2dArr& points);

   
   // Phase II: Convert to power basis
   void conv_pow_basis (XglNuBasisUniPow& pow_basis)
       { XglNuBasisUni::conv_basis (XGL_NU_BEZPOW,
				    (*this), (XglNuBasisUni&) pow_basis); };
   void conv_sympow_basis (XglNuBasisUniSym& sympow_basis)
       { XglNuBasisUni::conv_basis (XGL_NU_BEZSYMPOW,
				    (*this), (XglNuBasisUni&) sympow_basis); };

   // Subdivide into left and right subsegments at the given value
   void decast_subdiv (float val,
		       XglNuBasisUniBez *left,
		       XglNuBasisUniBez *right);

   
 protected:

   // Phase II: Evaluate at a parameter value
   XglNuPoint& eval_point (float u);


   // Phase II: Depending on step size, convert into an optimal basis
   // (power, fd, or don't convert)
   XglNuBasisUni *get_optimal_basis (int nsteps);

   // Compile & Phase II: Derivative computation methods

   virtual void poly_deriv (XglNuBasisUniBez&);
   virtual void poly_deriv2 (XglNuBasisUniBez&);
   virtual void rat_deriv (XglNuBasisUniBez&);
   virtual void rat_deriv2 (XglNuBasisUniBez&);

   // Compile: Degree-elevated first derivative
   void deriv_elev (XglNuBasisUniBez& delev);

   // Compile: Multiply by a XglNuBasisUni ("this" should be 1D)
   void mul (XglNuBasisUniBez&, XglNuBasisUniBez&);

}; // UniBezBasis




//
// Phase II: Evaluate a univariate Bezier basis, returning a 2D or 3D point
//
//

inline void
XglNuBasisUniBez::eval (float u, Xgl_pt_f3d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_3d_point (pt);
}

inline void
XglNuBasisUniBez::eval (float u, Xgl_pt_f2d& pt)
{
   XglNuPoint& point = eval_point (u);
   point.dump_2d_point (pt);
}


#endif  /* _XGLI_UNIBEZBASIS_H */
