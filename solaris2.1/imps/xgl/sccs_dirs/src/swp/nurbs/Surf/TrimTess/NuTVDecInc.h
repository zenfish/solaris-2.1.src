/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_TVDECINC_H
#define _XGLI_TVDECINC_H

#pragma ident	"@(#)NuTVDecInc.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVDecInc.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 18:11:59 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:13:33 1992 by Srikanth Subramaniam
 *
 * Traversal XglNuVregion with
 * left side:  XGL_NU_STATE_DEC in U
 * right side: XGL_NU_STATE_INC in U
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
 * The processing consists of left trimmed cells, doubly trimmed / untrimmed
 * cells, and right trimmed cells.
 *
 * Note: This class really does nothing!
 *
 ************************************************************************/

#include "NuTVLinDiff.h"


class XglNuTVDecInc : public XglNuTVLinDiff {

 public:

 protected:

};


#endif  /* _XGLI_TVDECINC_H */
