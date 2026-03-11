/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_BIBASIS_H
#define _XGLI_BIBASIS_H

#ident	"@(#)NuBasisBi.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisBi.h	1.2	92/06/11 SMI"
//

/************************************************************************
 *
 * File: NuBasisBi.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 10 18:14:55 1992 by Srikanth Subramaniam
 * Last Modified: Fri Dec 20 10:39:55 1992 by Leon Shirman
 *
 * This class represents a general BiVariate polynomial basis
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> BiBasis
 *
 * This class performs some operations that are common to bivariate
 * bases
 *
 ************************************************************************/

#include "NuBasis.h"

class XglTransform;


class XglNuBasisBi : public XglNuBasis {

 public:

   // constructors

   XglNuBasisBi() {};
   XglNuBasisBi (const int pt_dim, const Xgl_nu_rat pt_rat,
	    const int u_order, const int v_order)
       : XglNuBasis (pt_dim, pt_rat, u_order, v_order) {};
   XglNuBasisBi (XglNuPointArr& points)
       : XglNuBasis (points) {};

   virtual ~XglNuBasisBi () {};

   // Phase I: transform control points by a matrix. Do not transform
   // bottom row and/or left column if flags are set
   // (these points may be copied from another (already transformed) basis
   void transform (XglTransform *matrix,             // matrix
		   XglNuBasisBi& result,            // output
		   Xgl_boolean copy_pttype = TRUE,  // should the point type be copied?
		   XglNuBasisBi *left = NULL,       // left neighbor
		   XglNuBasisBi *right = NULL);     // right neighbor

   
 protected:


   // Phase I & II: Convert from one basis to another
   void conv_basis (const Xgl_nu_basis_conv_tp fromto,
		    XglNuBasisBi& basis1, XglNuBasisBi& basis2);
   
}; // BiBasis



#endif  /* _XGLI_BIBASIS_H */
