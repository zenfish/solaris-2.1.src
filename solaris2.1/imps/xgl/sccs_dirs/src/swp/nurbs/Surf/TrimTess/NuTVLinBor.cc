/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVLinBor.cc	1.4	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVLinBor.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 14:42:58 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 11:31:59 1992 by Srikanth Subramaniam
 *
 * Implementation of LinBorTVregion
 *
 ************************************************************************/


#include "NuTVLinBor.h"
#include "NuTVRow.h"
#include "NuTVSide.h"


// 
// Process a strip. Untrimmed cells (optional) and right trimmed cells
// 

void
XglNuTVLinBor::process_strip ()
{
   
   // Get the cell limits of the left trim edge

   int l_start, l_end;
   
   if (left_side->inq_type() == XGL_NU_SIDE_INC) {
      l_start = bot_row->inq_left_cell();
      l_end = top_row->inq_left_cell();
   }
   else {
      l_start = top_row->inq_left_cell();
      l_end = bot_row->inq_left_cell();
   }
   

   // Left trimmed cells
   
   XglNuSegLin *dummy;
   XglNuTVregion::left_trimmed_cells (l_start, l_end, dummy);
   
   // Untrimmed cells (if any)
   int last_cell = top_row->inq_dim()-2;
   if (l_end < last_cell)
      untrimmed_cells (l_end+1, last_cell);

}


