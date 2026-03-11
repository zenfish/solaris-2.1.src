/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVBORDEC_H
#define _XGLI_NUTVBORDEC_H

#pragma ident	"@(#)NuTVBorDec.h	1.5	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVBorDec.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:33:46 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 09:40:39 1992 by Srikanth Subramaniam
 *
 * Traversal XglNuVregion with
 * left side:  BORDER
 * right side: XGL_NU_STATE_DEC in U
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
 *
 * The processing consists of untrimmed cells and right trimmed cells.
 *
 * Note: This class really does not do anything!
 *
 ************************************************************************/


#include "NuTVBorLin.h"



class XglNuTVBorDec : public XglNuTVBorLin {

 public:

 protected:

};

#endif  /* _XGLI_NUTVBORDEC_H */
