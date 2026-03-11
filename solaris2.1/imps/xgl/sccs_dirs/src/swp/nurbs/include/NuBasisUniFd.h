/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UNIFDBASIS_H
#define _XGLI_UNIFDBASIS_H

#ident	"@(#)NuBasisUniFd.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisUniFd.h	1.1	92/05/12 SMI"
//


/************************************************************************
 *
 * File: NuBasisUniFd.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon May 20 14:04:07 1992 by Srikanth Subramaniam
 * Last Modified: Wed Nov 20 10:47:10 1992 by Srikanth Subramaniam
 *
 * Univariate forward differencing basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> XglNuBasisUni ---> UniFdBasis
 *
 * This basis is very efficient for forward marching while evaluating a
 * unifmrly spaced row of points on a curve. Forward marching uses only
 * addition and no multiplication operations for evaluation.
 *
 * Refer to Salim Abi-Ezzi: The Graphical Processing of B-splines
 * (PhD thesis) for the mathematics of the FD basis.
 * 
 ************************************************************************/

#include "NuBasisUni.h"


class XglNuBasisUniFd : public XglNuBasisUni {

 public:

   // constructors

   XglNuBasisUniFd() {};
   XglNuBasisUniFd (const int pt_dim, const Xgl_nu_rat pt_rat, const int order)
       { set_order (pt_dim, pt_rat, order); };
   XglNuBasisUniFd (XglNuPointArr& points)
       : XglNuBasisUni (points) {};

   virtual ~XglNuBasisUniFd() {};


   // Phase II: Evaluate

   virtual void eval_array (int nsteps, XglNuPtF3dArr& points);
   virtual void eval_array (int nsteps, XglNuPtF2dArr& points);
   
   
 protected:

   // Go to the next iteration
   void fd_march();
   
}; // UniFdBasis



#endif  /* _XGLI_UNIFDBASIS_H */
