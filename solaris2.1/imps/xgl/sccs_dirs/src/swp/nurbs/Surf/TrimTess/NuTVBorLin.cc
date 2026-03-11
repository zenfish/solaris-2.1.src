/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVBorLin.cc	1.4	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVBorLin.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 14:31:39 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:33:40 1992 by Srikanth Subramaniam
 *
 * Implementation of BorLinTVregion
 *
 ************************************************************************/

#include "NuTVBorLin.h"
#include "NuTVRow.h"
#include "NuTVSide.h"


// 
// Process a strip. Untrimmed cells (optional) and right trimmed cells
// 

void
XglNuTVBorLin::process_strip ()
{
   
   // Get the cell limits of the right trim edge

   int r_start, r_end;
   
   if (right_side->inq_type() == XGL_NU_SIDE_INC) {
      r_start = bot_row->inq_right_cell();
      r_end = top_row->inq_right_cell();
   }
   else {
      r_start = top_row->inq_right_cell();
      r_end = bot_row->inq_right_cell();
   }
   

   // Untrimmed cells (if any)
   if (r_start > 0)
      untrimmed_cells (0, r_start-1);

   // Right trimmed cells
   
   XglNuSegLin *dummy = NULL;
   XglNuTVregion::right_trimmed_cells (r_start, r_end, dummy);

}









