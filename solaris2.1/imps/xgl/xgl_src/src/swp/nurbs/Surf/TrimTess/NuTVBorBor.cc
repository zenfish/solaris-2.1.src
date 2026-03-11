/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVBorBor.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVBorBor.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 14:16:32 1992 by Srikanth Subramaniam
 * Last Modified: Mon Oct  5 18:49:24 1992 by Srikanth Subramaniam
 *
 * Implementation of BorBorTVregion
 *
 ************************************************************************/

#include "NuTVBorBor.h"
#include "NuTVRow.h"
#include "NuTVSide.h"
#include "NuTVBase.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuStickyLines.h"



//
// Tessellate a border-border traversal Vregion
//
// This overrides the tessellate() method of the base class, TVregion. This is
// different in two ways:
//
// (1)If the top or bottom base of the XglNuVregion is of type KNOT (ie: it is
// a complete patch boundary), then an adjacency strip is used.
//
// (2) In order to be able to do adjacency strips, there should be no sticky
// lines. If there are, then the base class method is used. Hence this code
// need not bother about sticky lines
//


void
XglNuTVBorBor::tessellate (XglNuTVRow *& bot_row1, XglNuTVRow *& top_row1)

{

   // Use the general tessellation routine if there are sticky lines
   // (in that case, there will be no adjacency, and hence no special
   // code is required)
   
   XglNuParamPatch *param = patch->param;

   if (param->inq_sticky()->inq_exists())
      XglNuTVregion::tessellate (bot_row1, top_row1);

   
   bot_row = bot_row1;
   top_row = top_row1;

   // Set some data members, and initialize the V line generator
   init_tessellation ();

	
   // Doers adjacency exist in bottom and/or top ?
   
   int start_strip_ix = 0;
   Xgl_boolean bot_adj =
       (bot_base->inq_type() == XGL_NU_BASE_COMPLETE_BORDER &&
	param->inq_adj_exists(XGL_NU_BOTTOM));
   Xgl_boolean top_adj =
       (top_base->inq_type() == XGL_NU_BASE_COMPLETE_BORDER &&
	param->inq_adj_exists(XGL_NU_TOP));

   STATIC_ARRAY (XglNuTVRow, adj_row);
   adj_row.set_edge_flag (XGL_NU_EDGE_INTERNAL);
   
   if (bot_adj) {

      // Bottom adjcacency strip
      
      float dummy;
      param->inq_sticky()->get_next_v (dummy);
      
      (void) eval_row_points (bot_row);
      param->adjacency_strip (XGL_NU_BOTTOM, &adj_row, bot_row);
      start_strip_ix++;
   }
   
   else {
   
      // Evaluate the bottom row
      (void) eval_row_points (bot_row);
          
      // Process bottom GAP point (if any)
      if (bot_base->inq_type() == XGL_NU_BASE_GAP)
	  process_gap_pt (*bot_row, *(bot_base->inq_gap_pt()), FALSE);
   }


   
   // Process each strip one by one

   
   int end_strip_ix = param->inq_sticky()->inq_dynam_num_v () - 2;
   if (top_adj) end_strip_ix--;				       
   
   for (int strip_ix = start_strip_ix;
	strip_ix <= end_strip_ix; strip_ix++) {
      
      (void) eval_row_points (top_row, bot_row);
      
      // Send triangles
      process_strip ();

      SWAP (XglNuTVRow *, top_row, bot_row);
      
   } // for each strip
   
   

   // Top adjacency strip (if any)
   if (top_adj)
      param->adjacency_strip (XGL_NU_TOP, &adj_row, bot_row);

   // Bottom gap point
   else if (top_base->inq_type() == XGL_NU_BASE_GAP)
      process_gap_pt (*bot_row, *(top_base->inq_gap_pt()), TRUE);

   
   // Reset patch degeneracy handling
   XglNuOutPoint::set_degen (FALSE);
   
   // Set the correct rows for the next XglNuVregion (to perhaps enable
   // sharing the common row of points)
   bot_row1 = bot_row;
   top_row1 = top_row;
   
} // tessellate




// 
// Triangulate the strip - only untrimmed cells
// 

void
XglNuTVBorBor::process_strip ()
{
   XglNuTVregion::untrimmed_cells (0, top_row->inq_dim()-2);
}



