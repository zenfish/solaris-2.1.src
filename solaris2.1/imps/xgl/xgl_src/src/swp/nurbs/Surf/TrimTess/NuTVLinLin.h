/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVLINLIN_H
#define _XGLI_NUTVLINLIN_H

#pragma ident	"@(#)NuTVLinLin.h	1.8	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVLinLin.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 10:31:52 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:36:06 1992 by Srikanth Subramaniam
 *
 * Linear (INC/DEC) - Linear (INC/DEC) Traversal Vregion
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
 * Overrides processing of strip. Consists of left-trimmed cells,
 * untrimmed / doubly trimmed cells, and right-trimmed cells.
 * Also contains methods for handling simple
 * doubly trimmed cells.
 *
 ************************************************************************/


#include "NuTVregion.h"
class XglNuOutPoint;


class XglNuTVLinLin : public XglNuTVregion {

 public:

 protected:

   // Process the components of a strip
   virtual void process_strip();


   // This is set by the derived classes

   virtual void doubly_trimmed_cells (int start_cell, int end_cell,
				      XglNuSegLin *& left_curr_seg,
				      XglNuSegLin *& right_curr_seg) = 0;

   
   // Triangulation routines for simple doubly trimmed cells

   virtual void simple_doubly_trimmed_cells (int start_cell, int end_cell,
					     XglNuSegLin *& left_curr_seg,
					     XglNuSegLin *& right_curr_seg);

   Xgl_boolean left_doubly (int cell, XglNuSegLin *& left_curr_seg,
			    XglNuOutPoint *& out_pt,
			    XglNuOutPoint *& star_out_pt);
   void right_doubly (int cell, XglNuSegLin *& right_curr_seg,
		      XglNuOutPoint *& out_top_pt,
		      XglNuOutPoint *& out_bot_pt);

   
   virtual Xgl_boolean may_involve_complex_dt ();
   
};



#endif  /* _XGLI_NUTVLINLIN_H */
