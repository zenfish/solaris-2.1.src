/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVBORINC_H
#define _XGLI_NUTVBORINC_H

#pragma ident	"@(#)NuTVBorInc.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVBorInc.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:34:35 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 09:40:37 1992 by Srikanth Subramaniam
 *
 * Traversal XglNuVregion with
 * left side:  BORDER
 * right side: XGL_NU_STATE_INC in U
 *
 *    XglNuTVregion ---> XglNuTVBorBor                     (Border-Border)
 * 
 *             ---> XglNuTVLinBor ---> XglNuTVDecBor (dec in U, Border)
 *                                 ---> XglNuTVIncBorTVregion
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


class XglNuTVBorInc : public XglNuTVBorLin {

 public:

 protected:

};

#endif  /* _XGLI_NUTVBORINC_H */
