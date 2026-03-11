#ifndef _XGLI_NUCTRLPHASEI_H
#define _XGLI_NUCTRLPHASEI_H

/************************************************************************
 *
 * File: NuCtrlPhaseI.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Apr  3 09:52:21 1992 by Leon Shirman
 * Last Modified: Tue Sep 22 11:19:11 1992 by Leon Shirman
 *
 * Classes for static allocation of LC and CC control points
 *
 ************************************************************************/

#ident	"@(#)NuCtrlPhaseI.h	1.7	92/10/23 SMI"	/* SOURCE	*/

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

#endif /* _XGLI_NUCTRLPHASEI_H */
