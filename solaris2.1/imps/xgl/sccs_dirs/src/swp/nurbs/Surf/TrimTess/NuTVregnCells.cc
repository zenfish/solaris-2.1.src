/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVregnCells.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVregnCells.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Dec 17 21:47:04 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 14:49:59 1992 by Srikanth Subramaniam
 *
 * Methods for processing left/right XGL_NU_STATE_INC/XGL_NU_STATE_DEC trimmed cells. These are
 * are called by the different types of Vregions, depending on the types
 * of their sides.
 * We are given two rows of evauated grid points, and the left and right
 * trim sides, and we have to triangulate the strip. The
 * strip consists of upto three zones:
 *
 * Left trimmed cells: These cells have the left trim side going through
 * them. Note that if a cell has the right trim side also going through it,
 * then it is not part of this zone.
 *
 * a. Untrimmed cells: These cells do not have any trim sides going through
 * them.
 * b. Doubly trimmed cells: These cells have both the left and right
 * trimmed cells going through them.
 *
 * Right trimmed cells: These cells have only the right trim side going
 * through them.
 *
 * A strip may or may not have each of the above zones. For obvious
 * reasons, the strip cannot have both untrimmed and doubly trimmed cells.
 * For example, a vregion that has both sides of type BORDER has only
 * untrimmed cells. A vregion of type (XGL_NU_STATE_INC-BORDER) has only left trimmed
 * cells and perhaps, untrimmed cells.
 * 
 * A sequence of left trimmed cells is triangulated by using the bottom
 * right corners if the side is decreasing, and the top right corner if
 * the side is increasing. A sequence of right trimmed cells
 * is handled analogously, but using left corners instead of right corners.
 * The four routines for (XGL_NU_STATE_INC/XGL_NU_STATE_DEC left/right trimmed cells) are very similar.
 *
 * A sequence of untrimmed cells is handled just like regular strips in
 * the case of untrimmed patches (each cell is sent as two triangles).
 *
 * Doubly trimmed cells are handles by XglNuTVLinLin and its derived classes
 *
 ************************************************************************/

// includes

#include "NuTVregion.h"
#include "NuTVRow.h"
#include "NuTVSide.h"
#include "NuSegLin.h"
#include "NuGenTriStrip.h"



// 
// Process an untrimmed zone of a XglNuTVregion strip
// Send a triangle strip, by alternating sending bottom and top row points 
// as sendA and sendB respectively
//

void
XglNuTVregion::untrimmed_cells (int start, int end)

{

   GENTRISTRIP->init_proc (TRUE);

   
   // Send the bottom and top corners of every cell
   // Send edge flags for each one with point on other row, and point on
   // same row

   Xgl_nu_edge_flag bot_edge_flag = bot_row->inq_edge_flag();
   Xgl_nu_edge_flag top_edge_flag = top_row->inq_edge_flag();
   
   bot_row->goto_elem (start);
   top_row->goto_elem (start);

   for (register int i = start; i <= end + 1;
	i++, bot_row->goto_next(), top_row->goto_next()) {

      (*bot_row)().send (XGL_NU_GTS_SEND_A, bot_edge_flag,
			 XGL_NU_EDGE_INTERNAL);
      (*top_row)().send (XGL_NU_GTS_SEND_B, top_edge_flag,
			 XGL_NU_EDGE_INTERNAL);
   }


   GENTRISTRIP->submit_proc ();

} // untrimmed_cells





// 
// Left trimmed cells
//
// Travel left to right, from rowA to rowB
// For each cell, send rowA right corner, and then all the trim points
// in a star formation. When segment crosses current cell, send the
// intersection point, and go to the next cell.
// If segment crosses rowB, send the intersection point, and close off
// by sending the rowB right corner.
//

void
XglNuTVregion::left_trimmed_cells (int start_cell, int end_cell,
				   XglNuSegLin *& curr_seg)
				   
{

   
   // Set the rows A & B to top/bottom rows, depending on whether the
   // side is XGL_NU_STATE_INC or XGL_NU_STATE_DEC
   
   XglNuTVRow *rowA, *rowB;
   XglNuOutPoint *curr_pt;
   
   if (left_side->inq_type() == XGL_NU_SIDE_INC) {
      rowA = bot_row;
      rowB = top_row,

      curr_seg = rowA->inq_left_end()->seg;
      curr_pt = &(curr_seg+1)->inq_out_pt();

      GENTRISTRIP->init_proc (TRUE);
   }

   else {
      rowA = top_row;
      rowB = bot_row;

      curr_seg = rowA->inq_left_end()->seg;
      curr_pt = &(curr_seg)->inq_out_pt();

      GENTRISTRIP->init_proc (FALSE);
   }
   
   
   int curr_cell = start_cell;

   
   // For the first cell, send right corner as node of start,
   // and intersection point (which had been evaluated along
   // with the row points)
   
   (*rowA)(start_cell+1).send (XGL_NU_GTS_SEND_A);
   rowA->inq_left_end()->pt.send (XGL_NU_GTS_SEND_B,
				  XGL_NU_EDGE_INTERNAL, rowA->inq_edge_flag());

   
   // Traverse each cell from left to right
   // While the segment point lies within the strip
   
   Xgl_pt_f2d xsect_u;
   xsect_u.x = (*rowA)(curr_cell+1).inq_u();

   while (1) {

      
      // If the segment crossed current cell, find the intersection point

      if (curr_cell != rowB->inq_left_cell() &&
          XGL_IS_GREATER (curr_pt->inq_u(), xsect_u.x)) {

	 xsect_u.y = curr_seg->find_xsect_u ( xsect_u.x );

	 // Evaluate the intersection point, store it in rowB and send it
	 
	 eval_point (xsect_u, (*rowB)(curr_cell+1));
	 (*rowB)(curr_cell+1).send (XGL_NU_GTS_SEND_B,
				    curr_seg->inq_edge_flag());
	 
	 // Goto next cell. If the next cell is a doubly trimmed cell return
	 
	 curr_cell++;
	 if (curr_cell > end_cell)
	     break;

	 
	 // Send the bottom right corner of next cell as node of star
	 
	 (*rowA)(curr_cell+1).send (XGL_NU_GTS_SEND_A,
				    rowA->inq_edge_flag());
	 xsect_u.x = (*rowA)(curr_cell+1).inq_u();

	 
      } // If segment crossed current cell
      

      // Segment intersects rowB
      
      else if ( curr_seg == rowB->inq_left_end()->seg ) {

	 // Complete the tri-star for the last cell by sending the
	 // intersection point and the right corner
	 
	 rowB->inq_left_end()->pt.send (XGL_NU_GTS_SEND_B,
					curr_seg->inq_edge_flag());
	 (*rowB)(curr_cell+1).send (XGL_NU_GTS_SEND_B, rowB->inq_edge_flag());

	 break;
      }
      
      else {
	 
         // The point lies in the middle of a cell. It has already
	 // been evaluated. Just send it
	 curr_pt->send (XGL_NU_GTS_SEND_B, curr_seg->inq_edge_flag());

	 // Increment trim segment
	 
	 if (left_side->inq_type() == XGL_NU_SIDE_INC) {
	    curr_seg++;
	    curr_pt = &(curr_seg+1)->inq_out_pt();
	 }
	 else {
	    curr_seg--;
	    curr_pt = &(curr_seg)->inq_out_pt();
	 }
	 
      } // point in middle of cell

      
   } // while  (1)
	  

   GENTRISTRIP->submit_proc ();
   
} // left_trimmed_cells




// 
// Right trimmed cells
//
// Travel right to left, rowA to rowB
// For each cell, send rowA left corner, and then all the trim points
// in a star formation. When segment crosses current cell, send the
// intersection point, and go to the next cell.
// If segment crosses rowB, send the intersection point, and close off
// by sending the rowB right corner.
//

void
XglNuTVregion::right_trimmed_cells (int start_cell, int end_cell,
				    XglNuSegLin *& curr_seg)
{

   // Set the rows A & B to top/bottom rows, depending on whether the
   // side is XGL_NU_STATE_INC or XGL_NU_STATE_DEC
   
   XglNuTVRow *rowA, *rowB;
   XglNuOutPoint *curr_pt;
   
   if (right_side->inq_type() == XGL_NU_SIDE_INC) {
      rowA = top_row;
      rowB = bot_row;

      curr_seg = rowA->inq_right_end()->seg;
      curr_pt = &(curr_seg)->inq_out_pt();

      GENTRISTRIP->init_proc (TRUE);
   }

   else {
      rowA = bot_row;
      rowB = top_row;

      curr_seg = rowA->inq_right_end()->seg;
      curr_pt = &(curr_seg+1)->inq_out_pt();

      GENTRISTRIP->init_proc (FALSE);
   }
   
   
   int curr_cell = end_cell;

   
   // For the last cell, send left corner as node of start,
   // and intersection point (which had been evaluated along
   // with the row points)
   
   (*rowA)(end_cell).send (XGL_NU_GTS_SEND_A);
   rowA->inq_right_end()->pt.send (XGL_NU_GTS_SEND_B, XGL_NU_EDGE_INTERNAL,
				   rowA->inq_edge_flag());

   
   // Traverse each cell from left to right
   // While the segment point lies within the strip
   
   Xgl_pt_f2d xsect_u;
   xsect_u.x = (*rowA)(curr_cell).inq_u();

   while (1) {

      
      // If the segment crossed current cell, find the intersection point

      if (curr_cell != rowB->inq_right_cell() &&
          XGL_IS_LESSER_EQUAL (curr_pt->inq_u(), xsect_u.x)) {

	 xsect_u.y = curr_seg->find_xsect_u (xsect_u.x);

	 
	 // Evaluate the intersection point, store it in rowB and send it
	 
	 eval_point (xsect_u, (*rowB)(curr_cell));
	 (*rowB)(curr_cell).send (XGL_NU_GTS_SEND_B,
				  curr_seg->inq_edge_flag());
	 
	 // Goto next cell. If the next cell is a doubly trimmed cell return
	 
	 curr_cell--;
	 if (curr_cell < start_cell)
	     break;

	 
	 // Send the left corner of next cell as node of star
	 
	 (*rowA)(curr_cell).send (XGL_NU_GTS_SEND_A, rowA->inq_edge_flag());
	 xsect_u.x = (*rowA)(curr_cell).inq_u();

	 
      } // If segment crossed current cell
      

      // Segment intersects rowB
      
      else if ( curr_seg == rowB->inq_right_end()->seg ) {

	 // Complete the tri-star for the last cell by sending the
	 // intersection point and the right corner
	 
	 rowB->inq_right_end()->pt.send (XGL_NU_GTS_SEND_B,
					 curr_seg->inq_edge_flag());
	 (*rowB)(curr_cell).send (XGL_NU_GTS_SEND_B, rowB->inq_edge_flag());

	 break;
      }
      
      else {
	 
         // The point lies in the middle of a cell.
	 // It has already been evaluated. Just send it.
	 curr_pt->send (XGL_NU_GTS_SEND_B, curr_seg->inq_edge_flag());

	 // Increment trim segment
	 
	 if (right_side->inq_type() == XGL_NU_SIDE_INC) {
	    curr_seg--;
	    curr_pt = &(curr_seg)->inq_out_pt();
	 }
	 else {
	    curr_seg++;
	    curr_pt = &(curr_seg+1)->inq_out_pt();
	 }
	 
      } // point in middle of cell

      
   } // while  (1)
	  

   GENTRISTRIP->submit_proc ();
   
} // right_trimmed_cells


















