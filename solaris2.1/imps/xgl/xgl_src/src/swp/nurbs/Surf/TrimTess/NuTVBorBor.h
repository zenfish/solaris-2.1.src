/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVBORBOR_H
#define _XGLI_NUTVBORBOR_H

#pragma ident	"@(#)NuTVBorBor.h	1.6	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVBorBor.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:29:24 1992 by Srikanth Subramaniam
 * Last Modified: Wed Jan 29 17:20:28 1992 by Srikanth Subramaniam
 *
 * Border-Border traversal Vregion.
 *
 * The left and right sides are both patch boundaries.
 * 
 *    XglNuTVregion ---> XglNuTVBorBor                     (Border-Border)
 * 
 *             ---> XglNuTVLinBor ---> XglNuTVDecBor (dec in U, Border)
 *                                ---> XglNuTVIncBor
 * 
 *             ---> XglNuTVBorLin ---> XglNuTVBorDec
 * 				  ---> XglNuTVBorInc
 * 
 *             ---> XglNuTVLinLin ---> XglNuTVLinSame ---> XglNuTVDecDec
 * 						      ---> XglNuTVIncInc
 * 
 * 				  ---> XglNuTVLinDiff ---> XglNuTVDecInc
 * 						      ---> XglNUTVIncDec
 *
 * The processing consists only of untrimmed cells.
 *
 * If the top or bottom base is of type KNOT (ie: it is a complete patch
 * boundary), then an adjacency strip is used. Hence this class overrides
 * the general tessellate() method
 *
 ************************************************************************/

#include "NuTVregion.h"


class XglNuTVBorBor : public XglNuTVregion {

 public:

 protected:

   // Has special tessellation code (to handle adjacency strip)
   virtual void tessellate (XglNuTVRow *& bot_row, XglNuTVRow *& top_row);

   // Process a XglNuVregion strip (only untrimmed cells)
   virtual void process_strip ();

};

#endif  /* _XGLI_NUTVBORBOR_H */
