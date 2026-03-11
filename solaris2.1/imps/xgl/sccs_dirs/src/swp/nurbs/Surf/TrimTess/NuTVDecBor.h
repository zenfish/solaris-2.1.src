/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DECBORTVREGION_H
#define _XGLI_DECBORTVREGION_H

#pragma ident	"@(#)NuTVDecBor.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVDecBor.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:30:20 1992 by Srikanth Subramaniam
 * Last Modified: Wed Dec 18 10:32:01 1992 by Srikanth Subramaniam
 *
 * Traversal XglNuVregion with
 * left side:  XGL_NU_STATE_DEC in U
 * right side: BORDER
 *
 *    XglNuTVregion ---> XglNuTVBorBor                     (Border-Border)
 * 
 *             ---> XglNuTVLinBor ---> XglNuTVDecBor (dec in U, Border)
 *                                 ---> IncBorTVregion
 * 
 *             ---> XglNuTVBorLin ---> BorDecTVregion
 * 				   ---> BorIncTVregion
 * 
 *             ---> XglNuTVLinLin ---> XglNuTVLinSame ---> DecDecTVregion
 * 						        ---> IncIncTVregion
 * 
 * 				   ---> XglNuTVLinDiff ---> DecIncTVregion
 * 						        ---> IncDecTVregion
 *
 *
 * The processing consists of left trimmed cells and untrimmed cells.
 *
 * Note: This class really does not do anything!
 *
 ************************************************************************/

#include "NuTVLinBor.h"


class XglNuTVDecBor : public XglNuTVLinBor {

 public:

 protected:
   
};


#endif  /* _XGLI_DECBORTVREGION_H */
