/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVINCDEC_H
#define _XGLI_NUTVINCDEC_H

#pragma ident	"@(#)NuTVIncDec.h	1.5	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVIncDec.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 18:17:12 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:13:33 1992 by Srikanth Subramaniam
 *
 * XGL_NU_STATE_INC-XGL_NU_STATE_DEC traversal Vregion.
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
 * In this case, doubly trimmed cells can only be simple.
 *
 * Note: This class really does nothing!
 *
 ************************************************************************/

#include "NuTVLinDiff.h"



class XglNuTVIncDec : public XglNuTVLinDiff {

 public:

 protected:

};


#endif  /* _XGLI_NUTVINCDEC_H */
