/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_BIBEZBASIS_H
#define _XGLI_BIBEZBASIS_H

#ident	"@(#)NuBasisBiBez.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisBiBez.h	1.2	92/07/15 SMI"
//


/************************************************************************
 *
 * File: NuBasisBiBez.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon May 13 14:57:56 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 10 11:51:38 1992 by Leon Shirman
 *
 * Bivariate Bezier basis (defined in U and V)
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasisBi ---> BiBezBasis
 *
 * The points are the Bezier control points of a surface, and hence have
 * its mathematical properties (eg: convex hull).
 *
 * Equation of the surface is:
 *
 *    S(u,v) = sum [i=0,nu] sum [j=0,nv]
 *                w(i,j) * b(i,j) * B(nu,i) * B(nv,j) /
 *             sum [i=0,nu] sum [j=0,nv]
 *                w(i,j) * B(nu,i) * B(nv,j)
 *    where
 *         b(i,j) are the control points
 *         w(i,j) are the weights
 *         B(n,i) = (n Choose i) * t^i * (1-t)^(n-i)
 *
 * (refer to Farin: Curves and Surfaces in CAGD for the mathematics)
 *
 * Points on the surface are evaluated using Decasteljau's algorithm
 * The evaluation is done by first evaluating the curve at the U or V value,
 * and then using the XglNuBasisUni code to evaluate the curve.
 *
 ************************************************************************/

// includes

#include "NuBasisBi.h"
class XglNuBasisUniBez;
class XglNuBasisBiPow;
class XglNuBasisBiPSym;


class XglNuBasisBiBez : public XglNuBasisBi {

 public:

   // Constructors
   XglNuBasisBiBez() {};
   XglNuBasisBiBez (const int pt_dim, const Xgl_nu_rat pt_rat,
	       const int u_order, const int v_order)
       { set_order (pt_dim, pt_rat, u_order, v_order); };
   XglNuBasisBiBez (XglNuPointArr& points)
       : XglNuBasisBi (points) {};

   virtual ~XglNuBasisBiBez() {};


   // Compile time operations
   
   // Derivatives for computing bounds for step-size determination
   virtual void deriv_u (XglNuBasisBiBez& deriv);
   virtual void deriv_v (XglNuBasisBiBez& deriv);
   virtual void deriv_uu (XglNuBasisBiBez& deriv);
   virtual void deriv_vv (XglNuBasisBiBez& deriv);
   virtual void deriv_uv (XglNuBasisBiBez& deriv);

   // These are needed for normal bunch computations
   virtual void poly_deriv_u (XglNuBasisBiBez& deriv);
   virtual void poly_deriv_v (XglNuBasisBiBez& deriv);

   // Compute the normals for normal cone computations
   void normal_bunch (XglNuBasisBiBez& normal_deriv_u,
                      XglNuBasisBiBez& normal_deriv_v,
                      XglNuBasisBiBez& normals);
   void get_normal_cone (float extent, Xgl_pt_f3d& avedir, float& angcos);
   void cone_apex (Xgl_pt_f3d& apex_front, Xgl_pt_f3d& apex_back,
		   Xgl_pt_f3d& avedir, float angcos);
    

   // Phase II operations:
   
   // Evaluate into a Univariate basis
   virtual void eval_u (float u, XglNuBasisUniBez& result);
   virtual void eval_v (float v, XglNuBasisUniBez& result);

   // Evaluate the middle point (.5, .5)
   void eval_midpoint (int u_nsteps, int v_nsteps, // # steps of patch
		       XglNuPoint& result);
   void eval_midpoint (int u_nsteps, int v_nsteps, Xgl_pt_f3d& midp);
   
   // Convert to power basis

   void conv_pow_basis (XglNuBasisBiPow& pow_basis)
       { XglNuBasisBi::conv_basis (XGL_NU_BEZPOW, (*this),
				   (XglNuBasisBi&) pow_basis); };

   void conv_sympow_basis (XglNuBasisBiPSym& sympow_basis)
       { XglNuBasisBi::conv_basis (XGL_NU_BEZSYMPOW, (*this),
				   (XglNuBasisBi&) sympow_basis); };


   // Derivatives for computing normals
   virtual void norm_deriv_u (XglNuBasisBiBez& deriv);
   virtual void norm_deriv_v (XglNuBasisBiBez& deriv);

   
   // Degree elevate n times
   void degelev (const int n, XglNuBasisBiBez& result);

   // Subdivide at (0.5, 0.5)
   void subdivide (XglNuBasisBiBez *botleft, XglNuBasisBiBez *topleft,
		   XglNuBasisBiBez *topright, XglNuBasisBiBez *botright);

   
   
 protected:

   // Compile-time operations
   
   // Derivative computation methods
   
   virtual void poly_deriv_uu (XglNuBasisBiBez& deriv);
   virtual void poly_deriv_vv (XglNuBasisBiBez& deriv);
   virtual void poly_deriv_uv (XglNuBasisBiBez& deriv);
   virtual void rat_deriv (Xgl_boolean u_flag, Xgl_boolean norm_flag,
			   XglNuBasisBiBez& deriv );
   virtual void rat_deriv2 (Xgl_boolean u_flag, XglNuBasisBiBez& deriv );
   virtual void rat_deriv_uv (XglNuBasisBiBez& deriv);
   
   // Degree-elevated first derivatives of non-rational. 
   // These are again used by the methods for rational derivatives.
   
   void deriv_u_elev (XglNuBasisBiBez& delev);
   void deriv_v_elev (XglNuBasisBiBez& delev);
   

   // Multiply by a XglNuBasisBi ("this" would be 1D!)
   void mul (XglNuBasisBiBez&, XglNuBasisBiBez&, Xgl_boolean cross = FALSE);
   
}; // BiBezBasis


#endif  /* _XGLI_BIBEZBASIS_H */
