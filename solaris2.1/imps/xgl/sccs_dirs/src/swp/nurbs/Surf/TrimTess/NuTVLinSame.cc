/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVLinSame.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVLinSame.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 17:59:24 1992 by Srikanth Subramaniam
 * Last Modified: Wed Oct  7 22:51:49 1992 by Srikanth Subramaniam
 *
 * Methods to handle complex doubly trimmed cells.
 *
 ************************************************************************/

#include "NuTVLinSame.h"
#include "NuTVRow.h"
#include "NuTVSide.h"
#include "NuGarey.h"
#include "NuSegLin.h"




// 
// Does this Vregion potentially have complex DT cells?
//
// Simply check for overlap in U direction of left/right sides. This does
// not necessarily mean there WILL be complex DT cells, but is a necessary
// condition
// (Potentially this can be used to weed out complex cases that HW cannot
// handle)
//

Xgl_boolean
XglNuTVLinSame::may_involve_complex_dt ()
{
   // Get the extremes of the sides
   
   Xgl_pt_f2d left_bot, left_top;
   Xgl_pt_f2d right_bot, right_top;

   left_side->inq_limits (left_bot, left_top);
   right_side->inq_limits (right_bot, right_top);

   // See if there is an overlap in the U direction

   return (XGL_IS_GREATER (left_top.x, right_bot.x) ||
	   XGL_IS_GREATER (left_bot.x, right_top.x));
}




// 
// Doubly trimmed cells for Vregions of sides of same type (INC-INC / DEC-DEC).
// If the U extents of the left and right sides do not overlap, then the
// simple scheme can be used (splitting the cell into left and right parts,
// and processing them separately). Else the complex scheme has to be used.
//

void
XglNuTVLinSame::doubly_trimmed_cells (int start_cell, int end_cell,
				       XglNuSegLin *& left_curr_seg,
				       XglNuSegLin *& right_curr_seg)

{

   if (XGL_IS_GREATER (top_row->inq_left_u(), bot_row->inq_right_u()) ||
       XGL_IS_GREATER (bot_row->inq_left_u(), top_row->inq_right_u()))
      
       complex_doubly_trimmed_cells (start_cell, end_cell,
				     left_curr_seg, right_curr_seg);

   else
       simple_doubly_trimmed_cells (start_cell, end_cell,
				    left_curr_seg, right_curr_seg);

} // doubly_trimmed_cells




   


// 
// Complex doubly trimmed cells. UseGarey triangulation. For every doubly
// trimmed cell, send points from either side in strictly sorted order
// (top to bottom). Garey maintains a stack of points (and the sides they
// belong to), and uses the sendA/B mechanism to triangulate.
//
// To gather points from the left and right sides, maintain a side_state for
// each, and call the appropriate method to get the next point. This method
// traverses the trim segments, computing cell intersections, and so on.
//

void
XglNuTVLinSame::complex_doubly_trimmed_cells (int start_cell, int end_cell,
					      XglNuSegLin*& /*left_curr_seg*/,
					      XglNuSegLin*& /*right_curr_seg*/
					      )

{

   // We need to march down the left and right sides. Maintain a "current"
   // state for that
   
   Xgl_nu_side_state l_state, r_state;
   init_state (l_state, XGL_NU_LEFT, start_cell, end_cell);
   init_state (r_state, XGL_NU_RIGHT, start_cell, end_cell);

   
   XglNuGarey garey;
   garey.set_patch (patch);
   
   Xgl_nu_garey_pt l_garey_pt, r_garey_pt;
   l_garey_pt.side = XGL_NU_LEFT;
   r_garey_pt.side = XGL_NU_RIGHT;
   
   const Xgl_boolean first_time = TRUE;

   
   // Get the first points on left and right sides. 
   
   Xgl_boolean l_over = side_get_first (l_state, l_garey_pt);
   Xgl_boolean r_over = side_get_first (r_state, r_garey_pt);
   
   
   // Do for every doubly trimmed cell

   Xgl_boolean over = FALSE;
   while (! over) {

      garey.start();

      
      // Do for the current cell

      Xgl_boolean l_over = FALSE, r_over = FALSE;
      while (! (l_over && r_over)) {

	 // If left pt is higher, send him to XglNuGarey, the executor :-)
	 
	 if (r_over || (! l_over &&
			l_garey_pt.pt.inq_v() > r_garey_pt.pt.inq_v())) {

  	    garey.send (l_garey_pt);
	    l_over = side_get_next (l_state, l_garey_pt);
	 }

	 // Else send right point
	 
	 else {

	    garey.send (r_garey_pt);
	    r_over = side_get_next (r_state, r_garey_pt);
	 } 

      } // while ! (l_over && r_over)


      if (l_state.dt_over && r_state.dt_over)
	  over = TRUE;
      
   } // while !over
            
      
} // complex_doubly_trimmed_cells







// Set segment and row edges flags for a Garey pt. These are used during
// triangulation

static inline void
XGL_NU_GAREY_SET_EDGES (Xgl_nu_garey_pt& garey_pt,
			XglNuSegTrim *seg,
			XglNuTVRow *row = NULL,
			Xgl_nu_garey_pt_tp type = XGL_NU_GAREY_INTERNAL)
{
   garey_pt.edge_flag     = (seg) ?
       seg->inq_edge_flag() : XGL_NU_EDGE_INTERNAL;
   garey_pt.row_edge_flag = (row) ?
       row->inq_edge_flag() : XGL_NU_EDGE_INTERNAL;

   garey_pt.type = type;
}



// 
// Initialize a Xgl_nu_side_state. Set up some "global" information and
// initialize the current state (seg ix, etc)
//

void
XglNuTVLinSame::init_state (Xgl_nu_side_state& state, Xgl_nu_border_tp side,
			     int start_cell, int end_cell)

{
   state.top_end = top_row->inq_end (side);
   state.bot_end = bot_row->inq_end (side);

   state.side = side;
   state.next_garey_pt.side = side;

   state.dt_start_cell = start_cell;
   state.dt_end_cell = end_cell;

   state.cell_over = state.dt_over = FALSE;

   state.seg = state.top_end->seg;

   state.next_flag = FALSE;
   
}




// 
// Get first point (top-most point) on XGL_NU_STATE_INC left/right side.
// If the side intersects top row, get the intersection point, else get the
// top right corner, and save the intersection with right cell border as
// the next point to be sent
//

Xgl_boolean
XglNuTVLinSame::inc_side_get_first (Xgl_nu_side_state& state,
				     Xgl_nu_garey_pt& garey_pt)
{       

   state.cell = state.dt_end_cell;
   
   
   // If side intersects the current cell at the top border
   
   if (state.cell == state.top_end->cell) {
      
      // First point is simply the top xsection point
      
      garey_pt.pt = state.top_end->pt;
      XGL_NU_GAREY_SET_EDGES (garey_pt, NULL, top_row, XGL_NU_GAREY_TOP);
      return FALSE;
   }
   
   else { // XglNuPoint is on right border of cell
      
      // Return the upper right corner
      
      garey_pt.pt = (*top_row)(state.cell+1);
      XGL_NU_GAREY_SET_EDGES (garey_pt, NULL, top_row, XGL_NU_GAREY_TOP);

      // Update the segment index until current segment crosses right
      // border of current cell
      
      Xgl_pt_f2d xsect_u;
      xsect_u.x = (*bot_row)(state.cell+1).inq_u();
      while ( ! XGL_IS_LESSER (state.seg->inq_u(),
			   xsect_u.x) )
	  state.seg--;
      
      
      // The next point is the intersection with right border of cell

      xsect_u.y = state.seg->find_xsect_u (xsect_u.x);

      eval_point (xsect_u, state.next_garey_pt.pt);
      XGL_NU_GAREY_SET_EDGES (state.next_garey_pt, NULL);

      state.next_flag = TRUE;
      return FALSE;

   }

   
} // inc_side_get_first





// 
// Get next point (sorted top to bottom) on XGL_NU_STATE_INC left/right side.
// 

Xgl_boolean
XglNuTVLinSame::inc_side_get_next (Xgl_nu_side_state& state,  // In: state
				    Xgl_nu_garey_pt& garey_pt // output
				    )
{


   // If the routine had already computed the next point return it
   
   if (state.next_flag) {
      garey_pt = state.next_garey_pt;
      state.next_flag = FALSE;
      return FALSE;
   }

   
   // If no more points to be computed, return OVER
   
   if (state.cell_over == TRUE) {
      state.cell_over = FALSE;
      return TRUE;
   }


   // See if the next point is beyond left border of current cell

   Xgl_pt_f2d xsect_u;
   xsect_u.x = (*bot_row)(state.cell).inq_u();

   if (state.cell != state.bot_end->cell &&
       XGL_IS_LESSER (state.seg->inq_u(), xsect_u.x) ) {


      xsect_u.y = state.seg->find_xsect_u (xsect_u.x);

      eval_point (xsect_u, garey_pt.pt);
      XGL_NU_GAREY_SET_EDGES (garey_pt, state.seg);

      state.cell_over = TRUE;

      
      // If leftmost doubly trimmed cell,
      // the next point would be the bottom left corner
      
      if (state.cell == state.dt_start_cell) {

	 state.next_garey_pt.pt = (*bot_row)(state.cell);
	 XGL_NU_GAREY_SET_EDGES (state.next_garey_pt, NULL,
				 bot_row, XGL_NU_GAREY_BOTTOM);
	 state.next_flag = TRUE;

	 state.dt_over = TRUE;
      }
      else
	  state.cell--;
      
   } // if next point is beyond left border


   // If this is the last segment, send the bottom intersection point
   
   else if (state.seg == state.bot_end->seg) {

      garey_pt.pt = state.bot_end->pt;
      XGL_NU_GAREY_SET_EDGES (garey_pt, state.seg,
			      bot_row, XGL_NU_GAREY_BOTTOM);

      state.cell_over = TRUE;
      state.dt_over = TRUE;
   }

   

   // Point is in middle of cell. Point has already been evaluated

   else {

      garey_pt.pt = state.seg->inq_out_pt();
      XGL_NU_GAREY_SET_EDGES (garey_pt, state.seg);

      state.seg--;
   }


   return FALSE;
   
} // inc_side_get_next
   
				
				




// 
// Get first point (top-most point) on XGL_NU_STATE_DEC left/right side.
// If the side intersects top row, get the intersection point, else get the
// top left corner, and save the intersection with left cell border as
// the next point to be sent
//

Xgl_boolean
XglNuTVLinSame::dec_side_get_first (Xgl_nu_side_state& state,
				    Xgl_nu_garey_pt& garey_pt)
{
   
   state.cell = state.dt_start_cell;
   
   
   // If side intersects the current cell at the top border
   
   if (state.cell == state.top_end->cell) {
      
      // First point is simply the top xsection point
      
      garey_pt.pt = state.top_end->pt;
      XGL_NU_GAREY_SET_EDGES (garey_pt, NULL, top_row);

      return FALSE;
   }

   
   else { // XglNuPoint is on left border of cell
      
      // Return the upper left corner
      
      garey_pt.pt = (*top_row)(state.cell);
      XGL_NU_GAREY_SET_EDGES (garey_pt, NULL, top_row, XGL_NU_GAREY_TOP);

      // Update the segment index until current segment crosses left
      // border of current cell
      
      Xgl_pt_f2d xsect_u;
      xsect_u.x = (*bot_row)(state.cell).inq_u();
      while ( ! XGL_IS_GREATER (state.seg->inq_u(),
				xsect_u.x) )
	  state.seg--;
      
      
      // The next point is the intersection with left border of cell
      
      xsect_u.y = state.seg->find_xsect_u (xsect_u.x);

      eval_point (xsect_u, state.next_garey_pt.pt);
      XGL_NU_GAREY_SET_EDGES (state.next_garey_pt, NULL);

      state.next_flag = TRUE;
      return FALSE;

   }
   

} // dec_side_get_first






// 
// Get next point (sorted top to bottom) on XGL_NU_STATE_DEC left/right side.
// 

Xgl_boolean
XglNuTVLinSame::dec_side_get_next (Xgl_nu_side_state& state, // In: curr state
				   Xgl_nu_garey_pt& garey_pt)// Output
{


   // If the routine had already computed the next point return it
   
   if (state.next_flag) {
      garey_pt = state.next_garey_pt;
      state.next_flag = FALSE;
      return FALSE;
   }

   
   // If no more points to be computed, return OVER
   
   if (state.cell_over == TRUE) {
      state.cell_over = FALSE;
      return TRUE;
   }


   // See if the next point is beyond right border of current cell

   Xgl_pt_f2d xsect_u;
   xsect_u.x = (*bot_row)(state.cell+1).inq_u();
   if (state.cell != state.bot_end->cell &&
       XGL_IS_GREATER (state.seg->inq_u(), xsect_u.x) ) {

      xsect_u.y = state.seg->find_xsect_u (xsect_u.x);
      
      eval_point (xsect_u, garey_pt.pt);
      XGL_NU_GAREY_SET_EDGES (garey_pt, state.seg);
      
      state.cell_over = TRUE;

      
      // If rightmost doubly trimmed cell,
      // the next point would be the bottom right corner
      
      if (state.cell == state.dt_end_cell) {

	 state.next_garey_pt.pt = (*bot_row)(state.cell+1);
	 XGL_NU_GAREY_SET_EDGES (state.next_garey_pt, NULL,
				 bot_row, XGL_NU_GAREY_BOTTOM);
	 state.next_flag = TRUE;

	 state.dt_over = TRUE;
      }
      else
	  state.cell++;
      
   } // if next point is beyond left border


   // If this is the last segment, send the bottom intersection point
   
   else if (state.seg == state.bot_end->seg) {

      garey_pt.pt = state.bot_end->pt;

      XGL_NU_GAREY_SET_EDGES (garey_pt, state.seg,
			      bot_row, XGL_NU_GAREY_BOTTOM);

      state.cell_over = TRUE;
      state.dt_over = TRUE;
   }
 

   // Point is in middle of cell. It has already been evaluated.

   else {

      garey_pt.pt = state.seg->inq_out_pt();
      XGL_NU_GAREY_SET_EDGES (garey_pt, state.seg);

      state.seg--;
   }


   return FALSE;
   
} // dec_side_get_next


















