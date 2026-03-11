/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVLINSAME_H
#define _XGLI_NUTVLINSAME_H

#pragma ident	"@(#)NuTVLinSame.h	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVLinSame.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 11:25:20 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:40:33 1992 by Srikanth Subramaniam
 *
 * INC-INC or DEC-DEC traversal Vregion.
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
 * In this case, doubly trimmed cells may either be simple or complex.
 * This class contains all the methods to process complex doubly trimmed
 * cells. The derived classes set the appropriate virtual methods.
 *
 * Complex triangulation uses a special stack-based triangulation method
 * due to XglNuGarey et al.
 *
 ************************************************************************/

#include "NuTVLinLin.h"
#include "NuGareyStack.h"
struct XglNuRowEnd;
class XglNuSegLin;
class XglNuTVSide;


// This structure is used to maintain the current state of a trim side,
// while the XglNuGarey triangulation collects points from it.

typedef struct Xgl_nu_side_state {
				      // Invariant info:
   Xgl_nu_border_tp side;             // XGL_NU_LEFT or XGL_NU_RIGHT
   XglNuRowEnd *top_end;	      // end xsect points of trim sides
   XglNuRowEnd *bot_end;	      // with current strip

   int dt_start_cell, dt_end_cell;    // limits of DT zone

				      // Variant info:
   int cell;			      // curent cell within zone
   
   XglNuSegLin *seg;		      // Current segment in trim side
   
   Xgl_boolean next_flag;	      // Has next point also been collected?
   Xgl_nu_garey_pt next_garey_pt;     // Next point
   
   Xgl_boolean cell_over;	      // Processing of current cell over?
   Xgl_boolean dt_over;		      // Processing of all cells over?

};




class XglNuTVLinSame : public XglNuTVLinLin {

 public:

   virtual Xgl_boolean may_involve_complex_dt ();

   
 protected:

   // Triangulation routines for complex doubly trimmed cells

   virtual void doubly_trimmed_cells (int start_cell, int end_cell,
				      XglNuSegLin *& left_curr_seg,
				      XglNuSegLin *& right_curr_seg);
   virtual void complex_doubly_trimmed_cells (int start_cell, int end_cell,
					      XglNuSegLin *& left_curr_seg,
					      XglNuSegLin *& right_curr_seg);

   // Get points on either trim side in a sorted maner
   
   virtual Xgl_boolean dec_side_get_first (Xgl_nu_side_state& side_state,
				       Xgl_nu_garey_pt& garey_pt);
   virtual Xgl_boolean inc_side_get_first (Xgl_nu_side_state& side_state,
				       Xgl_nu_garey_pt& garey_pt);
   virtual Xgl_boolean dec_side_get_next (Xgl_nu_side_state& side_state,
				      Xgl_nu_garey_pt& garey_pt);
   virtual Xgl_boolean inc_side_get_next (Xgl_nu_side_state& side_state,
				      Xgl_nu_garey_pt& garey_pt);
   
   void init_state (Xgl_nu_side_state&, Xgl_nu_border_tp, int, int);

   
   // These are assigned by the derived classes to one of the above 4

   virtual Xgl_boolean side_get_first (Xgl_nu_side_state&, Xgl_nu_garey_pt&) = 0;
   virtual Xgl_boolean side_get_next (Xgl_nu_side_state&, Xgl_nu_garey_pt&) = 0;
};


#endif  /* _XGLI_NUTVLINSAME_H */
