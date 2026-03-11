/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimLoop.cc	1.12	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimLoop.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 09:45:48 1992 by Srikanth Subramaniam
 * Last Modified: Wed Aug 19 09:32:25 1992 by Srikanth Subramaniam
 *
 * Implementation of TrimLoop
 *
 ************************************************************************/

#include "NuTrimLoop.h"
#include "ArrTp.h"
#include "NuSegTrim.h"



// 
// TrimLoopList
// 

ITEMLIST_VIRTUAL_FUNCTIONS (XglNuTrimLoopList, XglNuTrimLoop);


//
// Function: Compile a list of trimming loops
//

void
XglNuTrimLoopList::compile ()
{
   FOR_ITEMLIST (THIS) {
      THIS()->compile();
      if (ERROR->occured()) return;
   } END_FOR_ITEMLIST
}




// 
// TrimLoop
// 


XglNuTrimLoop::XglNuTrimLoop ()
   : num_segments (0), segments (NULL)
{
}


XglNuTrimLoop::~XglNuTrimLoop ()
{
   empty (TRUE);
   for (int i=0; i < num_segments; i++)
       DELETE (segments[i]);

   DELETE_ARRAY (segments);
}

void
XglNuTrimLoop::delete_item (void *item)
{
   if (item) delete ((XglNuTrimLoop *) item);
   item = NULL;
}


//
// Compile the trimming loop into a contiguous array of Bezier/linear
// segments.
// The Trimloop is a list of B-splines. Extract Bezier pieces from each.
//

void 
XglNuTrimLoop::compile ()
{


   // Get # segments for each trimming curve in the loop

   num_segments = 0;
   FOR_ITEMLIST (THIS)
       num_segments += THIS()->get_num_segments ();
   END_FOR_ITEMLIST


   // Perform checks on input
   // Check the continuity fo the trim loop. Generate errors and tweak
   // curves so that loop is continuous
   check_discontinuity ();
   if (ERROR->occured ()) return;

   
   
   // Generate piecewise linear segments out of the tessellated points

   segments = new Xgl_nu_trim_segment_ptr [num_segments];
   
   Xgl_nu_trim_segment_ptr *curr_segment = segments;
   gen_segments ( curr_segment );       

   if (ERROR->occured ()) return;


   // Check whether there are trim segments with SAME U/V states,
   // and set the correct U/V states for them
   process_same_states ();
   
} // compile




//
// Check whether a trimming loop is continuous
// Take every pair of trimming curves. If there is a gap between the end of
// one curve, and start of the next, tweak the start of the next to coincide
// with the end of the current curve.
//

void
XglNuTrimLoop::check_discontinuity ()
{
   FOR_ITEMLIST (THIS) {

      XglNuTrimCurve *next_curve = (next()) ? next() : first_item();
      current()->check_discontinuity (next_curve);

   } END_FOR_ITEMLIST

} // check_continuity
      




// 
// Generate one contiguous array of TrimSegments.
// Keep track of current XglNuSegTrim, and ask the trim curves to fill in
// their pieces.
//

void
XglNuTrimLoop::gen_segments (Xgl_nu_trim_segment_ptr *& curr_segment)
{
   FOR_ITEMLIST (THIS) 
      THIS()->gen_segments (curr_segment);
   END_FOR_ITEMLIST
}




//
// Given a chain of trim segments that have U/V states as INC/DEC/SAME, set
// the SAME states to INC/DEC.
//
// Rule: If one of U OR V states is SAME, the "correct" state is computed by
//    "shifting" the line toward the significant region. Eg: a horizontal
//     trim line going to the right is assumed to go up. ie: U state is INC.
// 
// Processing segments: For a segment that has a U/V SAME state, take the
// line segments joining current point with subsequent points, until a
// segment with non-SAME state is reached, or the computed state is non-SAME.
// Then set the state for current and all in-between segments to that state
//


void
XglNuTrimLoop::process_same_states ()
{

   Xgl_boolean degen_seg_exists = FALSE;
   
   // For each segment that has a SAME U/V state
   
   for (int i=0; i < num_segments; i++) {

      XglNuSegTrim *curr_seg = segments[i];

      if (curr_seg->inq_u_state() != XGL_NU_STATE_SAME &&
	  curr_seg->inq_v_state() != XGL_NU_STATE_SAME)
	  continue;

      // Handle degenerate trim segments in another pass
      if (curr_seg->inq_u_state() == XGL_NU_STATE_SAME &&
	  curr_seg->inq_v_state() == XGL_NU_STATE_SAME) {

	 degen_seg_exists = TRUE;
	 continue;
      }
      
      // Find the next segment that has an INC/DEC (non-SAME) state
      // or will have a finite state with current pt
      
      Xgl_nu_uv_dir uv_dir = (curr_seg->inq_u_state() == XGL_NU_STATE_SAME) ?
	  XGL_NU_U_DIR : XGL_NU_V_DIR;
      
      int j = next_inc_dec_seg (uv_dir, i);
      if (j == -1) return;

      
      // Compute new states for curr seg using line joining curr pt and 
      // that next pt

      Xgl_nu_trim_state u_state, v_state;
      Xgl_boolean same_u, same_v;
      Xgl_pt_f2d& curr_pt = curr_seg->inq_pt();
      Xgl_pt_f2d& next_pt = segments[j]->inq_pt();
      XglNuSegTrim::compute_states (curr_pt, next_pt,
				    u_state, v_state, same_u, same_v);

      // Set the states of current and in-between segments

      int last = (j > i) ? j-1 : num_segments-1;
      for (int k=i; k <= last; k++)
	  segments[k]->set_states (u_state, v_state);
      

   } // for each segment that has a SAME U/V state


   
   // If there is at least one degenerate seg (both U & V states are SAME),
   // set those states correctly

   if (degen_seg_exists)
       process_degen_states ();
   
} // process_same_states
	      
   



// 
// Identify degenerate trim segments in the loop (segments that dont have
// a finite length) Their U/V states are currently undefined. Set them to
// those of the nearest subsequent non-degenerate trim segment
//

void
XglNuTrimLoop::process_degen_states ()

{
   
   // For each segment that has SAME U and V states
   
   for (int i=0; i < num_segments; i++)
       if (segments[i]->inq_u_state() == XGL_NU_STATE_SAME &&
	   segments[i]->inq_v_state() == XGL_NU_STATE_SAME) {
	  
	  // Find the next segment that has valid states

      	  int j = next_inc_dec_seg (XGL_NU_U_DIR, i);
	  if (j == -1) return;

	  // Set states of the degenerate seg
	  segments[i]->set_states (segments[j]->inq_u_state(),
				   segments[j]->inq_v_state());

       } // For each segment that has same U and V states

   
} // process_degen_states




// 
// Given a current segment, take every subsequent segment. Stop when that
// segment has a non-SAME U/V state. If not, take the line joining curr pt
// with that pt, and compute state. Stop if state is non-SAME.
// U or V state. Wrap-around the chain.
//
// If no seg is found, we have a degenerate loop. Delete all segments
//

int
XglNuTrimLoop::next_inc_dec_seg (Xgl_nu_uv_dir uv_dir, int i)
{

   int j;
   Xgl_nu_trim_state u_state, v_state;
   Xgl_boolean same_u, same_v;

   XglNuSegTrim *curr_seg = segments[i];
   
   if (uv_dir == XGL_NU_U_DIR) {
      
      for (j=i+1; j < num_segments; j++) {
	  if (segments[j]->inq_u_state() != XGL_NU_STATE_SAME) break;

	  Xgl_pt_f2d& curr_pt = curr_seg->inq_pt();
	  Xgl_pt_f2d& next_pt = segments[j]->inq_pt();
	  XglNuSegTrim::compute_states (curr_pt, next_pt,
					u_state, v_state, same_u, same_v);
	  if (! same_u) break;
       }

      if (j == num_segments)
	  for (j=0; j < i; j++) {
	     if (segments[j]->inq_u_state() != XGL_NU_STATE_SAME) break;
	     
	     XglNuSegTrim::compute_states (curr_seg->inq_pt(),
					   segments[j]->inq_pt(),
					   u_state, v_state, same_u, same_v);
	     if (! same_u) break;
	  }

   }

   else {

      for (j=i+1; j < num_segments; j++) {
	  if (segments[j]->inq_v_state() != XGL_NU_STATE_SAME) break;

	  Xgl_pt_f2d& curr_pt = curr_seg->inq_pt();
	  Xgl_pt_f2d& next_pt = segments[j]->inq_pt();
	  XglNuSegTrim::compute_states (curr_pt, next_pt,
					u_state, v_state, same_u, same_v);
	  if (! same_v) break;
       }

      if (j == num_segments)
	  for (j=0; j < i; j++) {
	     if (segments[j]->inq_v_state() != XGL_NU_STATE_SAME) break;

	     Xgl_pt_f2d& curr_pt = curr_seg->inq_pt();
	     Xgl_pt_f2d& next_pt = segments[j]->inq_pt();
	     XglNuSegTrim::compute_states (curr_pt, next_pt,
					   u_state, v_state, same_u, same_v);
	     if (! same_v) break;
	  }
      
   }
   
   
   // Error if all trim segments are degenerate: loop is degenerate
   // Recover by ignoring loop completely
   
   if (j == i) {
	     
      ERROR->error (XGL_NE_TRIMCURVE_LOOP_DEGEN,
		    "NuTrimLoop::check_invalid_states");
      ERROR->recover (XGL_NE_IGNORE_TRIMLOOP);
	 
      DELETE_ARRAY (segments);
      num_segments = 0;

      j = -1;
   }	
	  

   return j;
      
}




