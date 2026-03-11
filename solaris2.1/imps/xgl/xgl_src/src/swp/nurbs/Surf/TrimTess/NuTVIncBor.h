/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVINCBOR_H
#define _XGLI_NUTVINCBOR_H

#pragma ident	"@(#)NuTVIncBor.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVIncBor.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:31:48 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 09:40:29 1992 by Srikanth Subramaniam
 *
 * Traversal XglNuVregion with
 * left side:  XGL_NU_STATE_INC in U
 * right side: BORDER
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
 * The processing consists of left trimmed cells and untrimmed cells.
 *
 * Note: This class really does not do anything!
 *
 ************************************************************************/

#include "NuTVLinBor.h"



class XglNuTVIncBor : public XglNuTVLinBor {

 public:

 protected:

};

#endif  /* _XGLI_NUTVINCBOR_H */
