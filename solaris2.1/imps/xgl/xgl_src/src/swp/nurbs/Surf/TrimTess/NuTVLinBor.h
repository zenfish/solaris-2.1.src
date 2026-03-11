/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVLINBOR_H
#define _XGLI_NUTVLINBOR_H

#pragma ident	"@(#)NuTVLinBor.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVLinBor.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:26:29 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 09:40:32 1992 by Srikanth Subramaniam
 *
 * Linear (XGL_NU_STATE_INC or XGL_NU_STATE_DEC) - Border traversal vregion
 *
 *    XglNuTVregion ---> XglNuTVBorBor                     (Border-Border)
 * 
 *             ---> XglNuTVLinBor ---> XglNuTVDecBor (dec in U, Border)
 *                                 ---> XglNuTVIncBor
 * 
 *             ---> XglNuTVBorLin ---> XglNuTVBorDec
 * 				   ---> XglNuTVBorInc
 * 
 *             ---> XglNuTVLinLin ---> XglNuTVLinSame ---> XglNuTVDecDec
 * 						        ---> XglNuTVIncInc
 * 
 * 				   ---> XglNuTVLinDiff ---> XglNuTVDecInc
 * 						        ---> XglNuTVIncDec
 *
 * Overrides processing of strip (only left-trimmed and untrimmed cells)
 *
 ************************************************************************/

#include "NuTVregion.h"


class XglNuTVLinBor : public XglNuTVregion {

 public:

 protected:

   // Process a strip (split up into its components and triangulate)
   virtual void process_strip ();

};

#endif  /* _XGLI_NUTVLINBOR_H */
