/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVBORLIN_H
#define _XGLI_NUTVBORLIN_H

#pragma ident	"@(#)NuTVBorLin.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVBorLin.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:27:43 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 09:40:34 1992 by Srikanth Subramaniam
 *
 * Border - Linear (XGL_NU_STATE_INC/XGL_NU_STATE_DEC) traversal vregion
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
 * Overrides processing of XglNuVregion strip (only untrimmed and right-trimmed
 * cells)
 *
 ************************************************************************/

#include "NuTVregion.h"


class XglNuTVBorLin : public XglNuTVregion {

 public:

 protected:

   // Process a strip (split up into its components and triangulate)
   virtual void process_strip ();

};


#endif  /* _XGLI_NUTVBORLIN_H */
