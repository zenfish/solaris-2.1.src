/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVLinLin.cc	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVLinLin.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 14:53:24 1991 by Srikanth Subramaniam
 * Last Modified: Mon Oct  5 18:49:16 1992 by Srikanth Subramaniam
 *
 * Implementation of LinLinTVregion
 *
 ************************************************************************/

//includes
#include "NuTVLinLin.h"
#include "NuTVRow.h"
#include "NuTVSide.h"


// 
// Process a strip. left trimmed cells, untrimmed / doubly trimmed cells
// (optional), and right trimmed cells
//

void
XglNuTVLinLin::process_strip()
{
   
   // Get the cell limits

   int l_start, l_end, r_start, r_end;

   if (left_side->inq_type() == XGL_NU_SIDE_INC) {
      l_start = bot_row->inq_left_cell();
      l_end = top_row->inq_left_cell();
   }
   else {
      l_start = top_row->inq_left_cell();
      l_end = bot_row->inq_left_cell();
   }

   if (right_side->inq_type() == XGL_NU_SIDE_INC) {
      r_start = bot_row->inq_right_cell();
      r_end = top_row->inq_right_cell();
   }
   else {
      r_start = top_row->inq_right_cell();
      r_end = bot_row->inq_right_cell();
   }


   
   XglNuSegLin *left_curr_seg  = NULL;
   XglNuSegLin *right_curr_seg = NULL;
   
   // Doubly trimmed cells present
   
   if (r_start <= l_end) {

      // LEFT & RIGHT trimmed cells. Keep track of current segments, and
      // U intersection points, so that the DT cell processing can make
      // use of them
      
      if (l_start < r_start)
	  XglNuTVregion::left_trimmed_cells (l_start, r_start-1,
					     left_curr_seg);

      if (l_end < r_end)
	  XglNuTVregion::right_trimmed_cells (l_end+1, r_end,
					      right_curr_seg);

      
      // Doubly trimmed cells
      doubly_trimmed_cells (r_start, l_end,
			    left_curr_seg, right_curr_seg);
      
   } // doubly trimmed cells present


   // No doubly trimmed cells
   
   else {

      XglNuTVregion::left_trimmed_cells (l_start, l_end, left_curr_seg);
      XglNuTVregion::right_trimmed_cells (r_start, r_end, right_curr_seg);

      if (l_end < r_start-1)
	  XglNuTVregion::untrimmed_cells (l_end+1, r_start-1);
   }


} // process_strip
   




// 
// Will this involve complex DT cells?
// 

Xgl_boolean
XglNuTVLinLin::may_involve_complex_dt ()
{
   return FALSE;
}
