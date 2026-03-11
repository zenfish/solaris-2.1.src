/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPATCHARR_H
#define _XGLI_NUPATCHARR_H

#pragma ident	"@(#)NuPatchArr.h	1.8	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuPatchArr.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 11:20:04 1992 by Srikanth Subramaniam
 * Last Modified: Wed Nov 20 15:23:21 1992 by Srikanth Subramaniam
 *
 * Defines an array of patches
 *
 ************************************************************************/

// includes
#include "Arr.h"
#include "NuPatch.h"


class XglNuPatchArr : public XglArr {
   
 public:
   
   XglNuPatchArr()
       : XglArr (sizeof(XglNuPatch)) {};

   // set_dim and destructor need to call XglNuPatch ctr and dtr respectively

   void set_dim (int dim_i, int dim_j = 1);
   virtual ~XglNuPatchArr();

   // Other member functions are same as generic
   ARRAY_MEMBER_FUNCTIONS (XglNuPatchArr, XglNuPatch)
   
};


#endif  /* _XGLI_NUPATCHARR_H */
