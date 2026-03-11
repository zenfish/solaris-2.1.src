/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVDECDEC_H
#define _XGLI_NUTVDECDEC_H

#pragma ident	"@(#)NuTVDecDec.h	1.6	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVDecDec.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 12:05:29 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:13:34 1992 by Srikanth Subramaniam
 *
 * Traversal XglNuVregion with
 * left side:  XGL_NU_STATE_DEC in U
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
 * The processing consists of left trimmed cells, doubly trimmed / untrimmed
 * cells, and right trimmed cells.
 * The class specifies which methods are to be called for processing
 * doubly trimmed cells.
 *
 ************************************************************************/

#include "NuTVLinSame.h"


class XglNuTVDecDec : public XglNuTVLinSame {

 public:

 protected:

   // Simply set virtual functions, so that the correct methods get called
   // by the methods for doubly trimmed cells

   virtual Xgl_boolean side_get_first (Xgl_nu_side_state& state,
				       Xgl_nu_garey_pt& garey_pt);

   virtual Xgl_boolean side_get_next (Xgl_nu_side_state& state,
				      Xgl_nu_garey_pt& garey_pt);
   
};


#endif  /* _XGLI_NUTVDECDEC_H */
