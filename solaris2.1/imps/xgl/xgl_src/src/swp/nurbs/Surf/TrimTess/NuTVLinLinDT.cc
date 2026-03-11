/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVLinLinDT.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVLinLinDT.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 22 17:51:31 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 14:49:59 1992 by Srikanth Subramaniam
 *
 * Case of simple doubly trimmed cells. 
 *
 * This happens when the U extents of the two sides have opposite orientation.
 * In this case, we vertically split the cell into left and right parts.
 * The left and right parts are triangulated using a scheme very similar to
 * ordinary left/right trimmed cells. We have to send a near-degenerate
 * triangle tp plug the gap creatged by splitting the cell.
 *
 ************************************************************************/

// includes

#include "NuCtrlPatch.h"
#include "NuTVLinLin.h"
#include "NuTVRow.h"
#include "NuTVSide.h"
#include "NuSegLin.h"
#include "NuGenTriStrip.h"
#include "NuDebug.h"



// 
// Simple doubly trimmed cell. Call the appropriate method for processing
// the left and right trim sides. Then send the degenerate triangle to
// plug the gap
//

void
XglNuTVLinLin::simple_doubly_trimmed_cells (int start_cell,
					    int end_cell,
					    XglNuSegLin*& left_curr_seg,
					    XglNuSegLin*& right_curr_seg)
{

   
   if (start_cell != end_cell) 
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		    "XglNuTVreygionLinLin::simple_doubly_trimmed_cells",
		    "> 1 doubly trimmed cell");
   
   
   // Triangulate in a star fashion, sweeping from left to right
   // Send all bottom row points using XGL_NU_GTS_SEND_A, and top row points
   // using XGL_NU_GTS_SEND_B
   
   XglNuOutPoint *left_out_pt, *right_out_top_pt, *right_out_bot_pt;
   XglNuOutPoint star_pt;
   XglNuOutPoint *star_out_pt = & star_pt;

   GENTRISTRIP->init_proc (TRUE);
   
   Xgl_boolean do_degen_triang = left_doubly (start_cell, left_curr_seg,
					      left_out_pt, star_out_pt);

   right_doubly (start_cell, right_curr_seg,
		 right_out_top_pt, right_out_bot_pt);

   GENTRISTRIP->submit_proc ();

   
   // Output the degenerate triangle (if needed)

   if (do_degen_triang) {

      XglNuOutPoint *right_out_pt;
      Xgl_boolean is_degen_top;
      Xgl_nu_edge_flag degen_edge_flag;
      
      if (left_side->inq_type() == XGL_NU_SIDE_DEC) {
	 is_degen_top = TRUE;
	 right_out_pt = right_out_top_pt;
	 degen_edge_flag = top_row->inq_edge_flag();
      }
      else {
	 is_degen_top = FALSE;
	 right_out_pt = right_out_bot_pt;
	 degen_edge_flag = bot_row->inq_edge_flag();
      }
   

#ifdef XGL_DBG_NURBS
      NURBSDEBUG->set_param_stitch (PARAM_STITCH_HORIZONTAL);
#endif XGL_DBG_NURBS
   
      GENTRISTRIP->init_proc (is_degen_top);
   
      left_out_pt->send (XGL_NU_GTS_SEND_A);
      star_out_pt->send (XGL_NU_GTS_SEND_B);
      right_out_pt->send (XGL_NU_GTS_SEND_A, degen_edge_flag);
   
      GENTRISTRIP->submit_proc ();

#ifdef XGL_DBG_NURBS
   NURBSDEBUG->set_param_stitch (PARAM_STITCH_NO);
#endif XGL_DBG_NURBS

   } // if (do_degen_triang)

   
}




// 
// Process left trim side for doubly trimmed cell
// Vertically split the cell into two by dropping a perpedicular. Process
// the left trim segments starting from where left-trimmed cells finished.
// Send all bottom row points using XGL_NU_GTS_SEND_A, and top row points
// using XGL_NU_GTS_SEND_B
//

Xgl_boolean                                               // do degen triang?
XglNuTVLinLin::left_doubly (int cell,
			    XglNuSegLin *& left_curr_seg, 
			    XglNuOutPoint *& left_out_pt,
			    XglNuOutPoint *& star_out_pt
			    )
{

   // Set row1/row2 to rowA or rowB depending on whether the trim side is
   // INC/DEC. row1 is the row that contains the star point

   XglNuTVRow *row1, *row2;
   Xgl_nu_gts_op gts_op1, gts_op2;
   
   if (left_side->inq_type() == XGL_NU_SIDE_INC) {
      row1 = bot_row;
      row2 = top_row;
      gts_op1 = XGL_NU_GTS_SEND_A;
      gts_op2 = XGL_NU_GTS_SEND_B;
   }
   else {
      row1 = top_row;
      row2 = bot_row;
      gts_op1 = XGL_NU_GTS_SEND_B;
      gts_op2 = XGL_NU_GTS_SEND_A;
   }

   
   // Drop a perpendicular from row2 point to row1
   // If left side is perpendicular itself, use row1 end, and dont have to
   // send degen triangle
   // Reuse row1 iso-equations if possible to compute the star pt
   
   Xgl_boolean do_degen_triang;

   if (XGL_IS_EQUAL (row1->inq_left_u(), row2->inq_left_u())) {
      *star_out_pt = row1->inq_left_end()->pt;
      do_degen_triang = FALSE;
   }
   else {
      star_out_pt->set_param (row2->inq_left_end()->pt.inq_u(),
			      row1->inq_left_end()->pt.inq_v());

      if (row1->can_reuse_iso())
	  patch->ctrl->eval (row1, *star_out_pt);
      else
	  patch->ctrl->eval (*star_out_pt);

      do_degen_triang = TRUE;
   }
   
   
   // Start a tri-star with star point
   star_out_pt->send (gts_op1);


   // If row1 intersection is in current cell, send it, else send
   // row1 left corner, and the left intersection point (obtained from
   // processing left trimmed cells, and store in top row)

   XglNuSegLin *curr_seg;
   
   if (cell == row1->inq_left_cell()) {
	 
      left_out_pt = &row1->inq_left_end()->pt;
      left_out_pt->send (gts_op2);

      curr_seg = row1->inq_left_end()->seg;
   }
   else {

      left_out_pt = & (*row1)(cell);
      left_out_pt->send (gts_op2);

      (*row2)(cell).send (gts_op2);

      curr_seg = left_curr_seg;
   }


   // Simply traverse the trim segments from row1 to row2, evaluating
   // points within the cell (which have already been evaluated) and sending
   // them

   if (left_side->inq_type() == XGL_NU_SIDE_INC) {
      
      for ( ; curr_seg < row2->inq_left_end()->seg; curr_seg++ )
	 (curr_seg+1)->inq_out_pt().send (gts_op2, curr_seg->inq_edge_flag());
   }
   
   else {
      for ( ; curr_seg > bot_row->inq_left_end()->seg; curr_seg-- )
	 (curr_seg)->inq_out_pt().send (gts_op2, curr_seg->inq_edge_flag());
   }

   
   // Send the row2 intersection point
   row2->inq_left_end()->pt.send (gts_op2,
				  curr_seg->inq_edge_flag());


   return do_degen_triang;
   
} // left_doubly




// 
// Processing right trim side for doubly trimmed cell
// Continue triangulating in a star fashion, going from left to right.
//

void
XglNuTVLinLin::right_doubly (int cell,
			     XglNuSegLin *& right_curr_seg,
			     XglNuOutPoint *& right_top_pt,
			     XglNuOutPoint *& right_bot_pt)

{
   // Set row1/row2 to rowA or rowB depending on whether the trim side is
   // INC/DEC. row1 is the row that contains the star point

   XglNuTVRow *row1, *row2;
   Xgl_nu_gts_op gts_op2;
   XglNuOutPoint **right_row1_pt, **right_row2_pt;
   
   if (right_side->inq_type() == XGL_NU_SIDE_DEC) {
      row1 = bot_row;
      row2 = top_row;
      gts_op2 = XGL_NU_GTS_SEND_B;
      
      right_row1_pt = & right_bot_pt;
      right_row2_pt = & right_top_pt;
   }
   else {
      row1 = top_row;
      row2 = bot_row;
      gts_op2 = XGL_NU_GTS_SEND_A;
      
      right_row1_pt = & right_top_pt;
      right_row2_pt = & right_bot_pt;
   }


   // The GTS has already been started in the left_doubly routine,
   // So send the row2 intersection point

   (*right_row2_pt) = & row2->inq_right_end()->pt;
   (*right_row2_pt)->send (gts_op2, row2->inq_edge_flag());


   // Traverse the right trim segments until it intersects row1 or the
   // right border
   
   XglNuSegLin *curr_seg = row2->inq_right_end()->seg;
   
   while (1) {

      // Intersects right border. Send intersection point (obtained from
      // processing right-trimmed cells, and stored in row1), and
      // top right corner
      
      if (curr_seg == right_curr_seg) {

	 (*row2)(cell+1).send (gts_op2, curr_seg->inq_edge_flag());

	 (*right_row1_pt) = &(*row1)(cell+1);
	 (*right_row1_pt)->send (gts_op2, XGL_NU_EDGE_INTERNAL,
				 row1->inq_edge_flag());
         break;
      }

      // Intersects row1. Send row end intersection point

      else if (curr_seg == row1->inq_right_end()->seg) {

	 (*right_row1_pt) = & row1->inq_right_end()->pt;
	 (*right_row1_pt)->send (gts_op2, curr_seg->inq_edge_flag(),
				 row1->inq_edge_flag());
         break;
      }

      // Internal point. It has already been evaluated.
      // Send it and go to next segment

      else {

	 if (right_side->inq_type() == XGL_NU_SIDE_INC) {
	    (curr_seg+1)->inq_out_pt().send (gts_op2,
					     curr_seg->inq_edge_flag());
	    curr_seg++;
	 }
	 else {
	    (curr_seg)->inq_out_pt().send (gts_op2,
					   curr_seg->inq_edge_flag());
	    curr_seg--;
	 }

      } // internal point


   } // while processing right trim segments
      
	
} // right_doubly



