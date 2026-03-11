/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UNIBASIS_H
#define _XGLI_UNIBASIS_H

#ident	"@(#)NuBasisUni.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisUni.h	1.2	92/06/11 SMI"
//


/************************************************************************
 *
 * File: NuBasisUni.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 14:15:30 1992 by Srikanth Subramaniam
 * Last Modified: Fri Dec 20 10:39:54 1992 by Leon Shirman
 *
 * This class represents a univariate basis.
 *
 * XglArr ---> XglNuPointArr ---> XglNuBasis ---> UniBasis
 *
 * This class performs some operations common to all types of univariate
 * bases.
 *
 ************************************************************************/


#include "NuBasis.h"
#include "ArrTp.h"

class XglTransform;


class XglNuBasisUni : public XglNuBasis {

 public:

   // constructors

   XglNuBasisUni() {};
   XglNuBasisUni (const int pt_dim, const Xgl_nu_rat pt_rat, const int order)
       : XglNuBasis (pt_dim, pt_rat, order) {};
   XglNuBasisUni (XglNuPointArr& points)
       : XglNuBasis (points) {};

   virtual ~XglNuBasisUni() {};

   
   // Phase I: Transform all points of basis by a matrix
   // (maybe omitting the first point, which is copied from
   //  another basis)
   void transform (XglTransform *matrix, XglNuBasisUni& result,
		   Xgl_boolean copy_pttype = TRUE,
		                               // should the pt type be copied?
		   XglNuBasisUni *left = NULL);// adjacent left basis


   // Phase II: Evaluate (overloaded by derived classes)
   virtual void eval (float, Xgl_pt_f3d&) {};
   virtual void eval (float, Xgl_pt_f2d&) {};

   // Phase II: Evaluate an array
   virtual void eval_array (int, XglNuPtF3dArr&) {};
   virtual void eval_array (int, XglNuPtF2dArr&) {};

	       
 protected:

   // Phase I & II: Convert from one basis to another
   void conv_basis (const Xgl_nu_basis_conv_tp fromto,
		    XglNuBasisUni& basis1, XglNuBasisUni& basis2);
   
}; // UniBasis


#endif  /* _XGLI_UNIBASIS_H */
