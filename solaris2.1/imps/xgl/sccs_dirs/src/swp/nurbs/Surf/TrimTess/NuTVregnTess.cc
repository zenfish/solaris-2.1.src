/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVregnTess.cc	1.7	92/10/02 SMI"	/* SOURCE	*/



/************************************************************************
 *
 * File: NuTVregnTess.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Dec 13 11:53:13 1992 by Srikanth Subramaniam
 * Last Modified: Mon Mar 23 17:25:50 1992 by Srikanth Subramaniam
 *
 * Tessellate a TVregion. Also contains method for evaluating a row of points
 *
 ************************************************************************/


// includes
#include "NuTVregion.h"
#include "NuTVRow.h"
#include "NuTVSide.h"
#include "NuTVBase.h"
#include "NuPatch.h"
#include "NuParamPatch.h"
#include "NuTrimPatch.h"
#include "NuCtrlPatch.h"
#include "NuStickyLines.h"
#include "NuSegLin.h"
#include "NuGenTriStrip.h"
#include "NuDebug.h"
#include "NuContext.h"




// 
// Should we tessellate this TVregion? If the TVregion is of zero height,
// and it has no gap vertices, the only reason it exists is to draw the
// sides are edges. If edges are not turned on, there is no reason to draw
// it.

Xgl_boolean
XglNuTVregion::do_tessellate()
{
   if (is_zero_height() &&
       top_base->inq_type() != XGL_NU_BASE_GAP &&
       bot_base->inq_type() != XGL_NU_BASE_GAP &&
       ! CONTEXT->do_edges())
       
       return FALSE;

   else
       return TRUE;
       
}




//
// Set up for tessellating a traversal Vregion
//
// Set up ends of the rows. Initialize sticky lines.
//

void
XglNuTVregion::init_tessellation ()
{


   // Each strip consists of a row of cells.
   // Each strip has a row of points above and below. These points form the
   // the corners of the cells in the strip
   
   top_row->set_ends (left_side->inq_type() == XGL_NU_SIDE_BORDER,
		      right_side->inq_type() == XGL_NU_SIDE_BORDER);
   bot_row->set_ends (left_side->inq_type() == XGL_NU_SIDE_BORDER,
		      right_side->inq_type() == XGL_NU_SIDE_BORDER);
   

   // Set the sticky object to return correct V lines

   float bot_v, top_v;
   left_side->inq_v_limits (bot_v, top_v);
   patch->param->inq_sticky()->init_v (bot_v, top_v,
				       patch->param->inq_v_step());

}





// 
// Tessellate a TVregion. Go from bottom to top. Call derived class methods
// to evaluate the rows, and to process each strip.
//

void
XglNuTVregion::tessellate (XglNuTVRow *& bot_row1,
			   XglNuTVRow *& top_row1)

{

   bot_row = bot_row1;
   top_row = top_row1;

   
   // Set some data members, and initialize the V line generator
   init_tessellation ();
   
   // Evaluate the bottom row
   (void) eval_row_points (bot_row);

   // Process GAP point (if any)
   if (bot_base->inq_type() == XGL_NU_BASE_GAP)
       process_gap_pt (*bot_row, *(bot_base->inq_gap_pt()), FALSE);
   
   
   // Process each strip one by one

   Xgl_boolean do_wireframe = patch->param->inq_sticky()->inq_exists();
   
   if (bot_row->is_sticky())
       bot_row->send_wireframe_row ();
   
   
   while (eval_row_points (top_row, bot_row)) {
      
      // Send triangles
      process_strip ();
      
      // Send sticky lines and trim edges (if any)
      
      if (do_wireframe) {
	 if (top_row->is_sticky())
	     top_row->send_wireframe_row ();
	 bot_row->send_wireframe_col (top_row);
      }
      

      SWAP (XglNuTVRow *, top_row, bot_row);
      
   } // for each strip
   
   
   // Top gap point
   if (top_base->inq_type() == XGL_NU_BASE_GAP)
      process_gap_pt (*bot_row, *(top_base->inq_gap_pt()), TRUE);


   // Set the correct rows for the next XglNuVregion (to perhaps enable
   // sharing the common row of points)   
   bot_row1 = bot_row;
   top_row1 = top_row;
   
}




//
// Evaluate a stand-alone point in LC
//

void
XglNuTVregion::eval_point (Xgl_pt_f2d& param_pt, XglNuOutPoint& out_pt)
{
   out_pt.set_param (param_pt);
   patch->ctrl->eval (out_pt);
}



// 
// Evaluate a stand-alone point by transforming from MC to LC
// 

void
XglNuTVregion::eval_point_from_mc (XglNuOutPoint& mc_out_pt,
				   XglNuOutPoint& lc_out_pt)
{
   patch->ctrl->eval_from_mc (mc_out_pt, lc_out_pt);
}



//
// Evaluate a row of points.
// 1. Get the next V line.
// 2. Compute intersections with left and right trim sides
// 3. Evaluate the row points lying between the intersections
//

Xgl_boolean               // Return FALSE if no more rows, TRUE if successful
XglNuTVregion::eval_row_points (XglNuTVRow *new_row,
				XglNuTVRow *old_row /* = NULL */)

{
   
   // Get the next V line. Also see if it is the bottommost or topmost line

   float v_line;
   Xgl_boolean is_sticky_line;
   Xgl_boolean is_bot_line, is_top_line;
   
   is_bot_line = (old_row == NULL);
   if (! patch->param->inq_sticky()->get_next_v (v_line,
						 is_sticky_line,
						 is_top_line))
      return FALSE;
   

   // Set flags for row

   new_row->set_sticky (is_sticky_line);

   if (is_bot_line)
       new_row->set_edge_flag (bot_base->inq_edge_flag());
   else if (is_top_line)
       new_row->set_edge_flag (top_base->inq_edge_flag());
   else
      new_row->set_edge_flag (XGL_NU_EDGE_INTERNAL);

   
   // If bottommost row, try to share with previous XglNuVregion (if any)
   new_row->set_reuse (is_bot_line, v_line);

   
   // Consider previous intersections with left/right side

   int start, end;
   XglNuRowEnd *old_left_end, *old_right_end;
   if (old_row == NULL) {
      old_left_end = old_right_end = NULL;
   }
   else {
      old_left_end = old_row->inq_left_end();
      old_right_end = old_row->inq_right_end();
   }
   
   if (left_side->inq_type() == XGL_NU_SIDE_BORDER)
       start = 0;

   else {

      left_side->xsect (v_line, new_row->inq_left_end(), old_left_end,
			is_top_line);
      start = new_row->find_cell (*new_row->inq_left_end()) + 1;
   }


   // Compute intersections of current row with left/right sides.
   // Also find which cell these intersections lie in
   
   if (right_side->inq_type() == XGL_NU_SIDE_BORDER)
       end = new_row->inq_dim()-1;
   
   else {
      right_side->xsect (v_line, new_row->inq_right_end(), old_right_end,
			 is_top_line);
      end = new_row->find_cell (*new_row->inq_right_end());
   }

       
   // Set the grid point limits and the V line for the row
   new_row->set_limits (start, end);
   new_row->set_v (v_line);
   
   // Evaluate
   patch->ctrl->eval (new_row);

   return TRUE;

}





//
// Process gap vertex. These occur at trimming loop
// concavities (they are of type 3B or 2A), and can potentially cause a gap
// at traversal time. These vertices are packaged with the top or bottom
// bases of the vregions.
//
// At traversal time, a triangle are generated between the gap vertices and
// the vregion row points.
//
// In case of zero-width vregions, the presence of these gap vertices may be
// the only reason the vregion was not thrown out at compile-time.
//

void
XglNuTVregion::process_gap_pt (XglNuTVRow& iso_pts,
			       XglNuOutPoint& gap_pt,
			       Xgl_boolean is_top_row)
{
   
#ifdef XGL_DBG_NURBS
   NURBSDEBUG->set_param_stitch (PARAM_STITCH_HORIZONTAL);
#endif XGL_DBG_NURBS
   
   
   GENTRISTRIP->init_proc (is_top_row);
   
   XglNuRowEnd *l_end = iso_pts.inq_left_end();
   XglNuRowEnd *r_end = iso_pts.inq_right_end();
   
   // Find the cell in which it lies, and send left cell corner
   // (or trim intersection with row)
   
   int cell = iso_pts.find_cell(gap_pt.inq_u());
   
   if (left_side->inq_type() != XGL_NU_SIDE_BORDER && cell == l_end->cell)
       l_end->pt.send (XGL_NU_GTS_SEND_A);
   else
       iso_pts(cell).send (XGL_NU_GTS_SEND_A);
   
   
   // Evaluate (from compiled MC gap-point) and send gap vertex
   
   XglNuOutPoint lc_gap_pt;
   lc_gap_pt.set_param (gap_pt.inq_param_pt());
   eval_point_from_mc (gap_pt, lc_gap_pt);
   lc_gap_pt.send (XGL_NU_GTS_SEND_B);
   
   
   // Send right cell corner (or right trim intersection)
   
   if (right_side->inq_type() != XGL_NU_SIDE_BORDER && cell == r_end->cell)
       r_end->pt.send (XGL_NU_GTS_SEND_A);
   else
       iso_pts(cell+1).send (XGL_NU_GTS_SEND_A);
   
   
   GENTRISTRIP->submit_proc ();
   
   
#ifdef XGL_DBG_NURBS
   NURBSDEBUG->set_param_stitch (PARAM_STITCH_NO);
#endif XGL_DBG_NURBS
   
   
} // process_gap_points











