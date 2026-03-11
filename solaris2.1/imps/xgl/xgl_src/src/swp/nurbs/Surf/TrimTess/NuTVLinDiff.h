/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVLINDIFF_H
#define _XGLI_NUTVLINDIFF_H

#pragma ident	"@(#)NuTVLinDiff.h	1.6	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVLinDiff.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 11:25:32 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 12:56:39 1992 by Srikanth Subramaniam
 *
 *
 * XGL_NU_STATE_INC-XGL_NU_STATE_DEC or XGL_NU_STATE_DEC-XGL_NU_STATE_INC traversal Vregion.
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
 * In this case, doubly trimmed cells can only be simple.
 *
 ************************************************************************/

#include "NuTVLinLin.h"


class XglNuTVLinDiff : public XglNuTVLinLin {

 public:

 protected:

   virtual void doubly_trimmed_cells (int start_cell, int end_cell,
				      XglNuSegLin *& left_curr_seg,
				      XglNuSegLin *& right_curr_seg);

};
   
	  

#endif  /* _XGLI_NUTVLINDIFF_H */
