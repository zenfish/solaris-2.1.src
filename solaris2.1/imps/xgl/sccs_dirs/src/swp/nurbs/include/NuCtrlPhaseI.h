/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CTRLPHASEI_H
#define _XGLI_CTRLPHASEI_H

#ident	"@(#)NuCtrlPhaseI.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuCtrlPhaseI.h	1.1	92/05/12 SMI"
//


/************************************************************************
 *
 * File: NuCtrlPhaseI.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Apr  3 09:52:21 1992 by Leon Shirman
 * Last Modified: Mon May 11 15:23:44 1992 by Srikanth Subramaniam
 *
 * Classes for static allocation of LC and CC control points
 *
 ************************************************************************/


#include "Arr.h"
#include "NuBasis.h"


class XglNuCtrlP1 {

 public:
   XglNuCtrlP1 () {};
   ~XglNuCtrlP1 () {};

   XglNuBasis *lc_ctrl;
   XglNuBasis *cc_ctrl;
};


class XglNuCtrlP1Arr : public XglArr {

 public:

   XglNuCtrlP1Arr()
       : XglArr (sizeof (XglNuCtrlP1)) {};

   // Set dimensions for either curves or surfaces
   void set_curve_surf_dim (Xgl_boolean is_surf, int dim_i, int dim_j = 1);

   virtual ~XglNuCtrlP1Arr();

   // Other member functions are generic
   ARRAY_MEMBER_FUNCTIONS (XglNuCtrlP1Arr, XglNuCtrlP1)

};

#endif /* _XGLI_CTRLPHASEI_H */
