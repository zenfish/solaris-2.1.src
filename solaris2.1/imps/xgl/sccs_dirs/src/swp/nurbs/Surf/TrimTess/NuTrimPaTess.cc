/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPaTess.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPaTess.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Jun  5 19:30:18 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  6 11:25:55 1992 by Srikanth Subramaniam
 *
 * Tessellate a TrimPatch.
 * 
 ************************************************************************/

#include "NuPatch.h"
#include "NuTrimPatch.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuOutPoint.h"
#include "NuTVRow.h"
#include "NuTVList.h"
#include "NuSegLin.h"



// 
// Tessellate a TrimPatch
// Set up for tessellation (compute derivatives, etc).
// Set up the two temporary rows that will be used.
// Then tessellate each TVregion.
//

void
XglNuTrimPatch::tessellate ()
{
   // Set up the control patch for tessellation
   parent->ctrl->init_tessellation (FALSE, FALSE);

   // Use these two rows for tessellated points
   
   STATIC_ARRAY (XglNuTVRow, row1);
   STATIC_ARRAY (XglNuTVRow, row2);
   
   int u_nsteps = parent->param->inq_u_nsteps();
   XglNuStickyLines *sticky = parent->param->inq_sticky();
   row1.set_param (u_nsteps, *sticky);
   row2.set_param (u_nsteps, *sticky);
   row1.set_new_patch (TRUE);
   row2.set_new_patch (TRUE);
   
   
   // Traverse each Vregion
   // First tessellate left/right trimming sides into linear segments in param
   // space (because they may consist of Bezier curves). Use temporary storage
   // for these segments.
   // Then tessellate (evaluate and triangulate) the XglNuVregion itself
   
   XglNuTVRow *bot_row = &row1;
   XglNuTVRow *top_row = &row2;

   FOR_ITEMLIST ((*tvregion_list)) {
      XglNuTVregion *tvregion = (*tvregion_list)();
      if (! tvregion->do_tessellate ())
	  continue;
      
      // If TVregion has degeneracies, then tell the OutPoint class that
      // the normal may be invalid (use facet normal if vertex normal is zero)
      if (tvregion->has_degeneracy())
	  XglNuOutPoint::set_degen (TRUE);

      // Tessellate trim sides in param space
      
      STATIC_ARRAY (XglNuSegLinArr, left_segments);
      STATIC_ARRAY (XglNuSegLinArr, right_segments);

      
      XglNuTVSide *left_side, *right_side;
      tvregion->inq_sides (left_side, right_side);
      left_side->tessellate (&left_segments, parent);
      right_side->tessellate (&right_segments, parent);

      // Tessellate the Vregion
      tvregion->tessellate (bot_row, top_row);

      // Reset patch degeneracy handling
      XglNuOutPoint::set_degen (FALSE );
   

   } END_FOR_ITEMLIST
       

} // tessellate
