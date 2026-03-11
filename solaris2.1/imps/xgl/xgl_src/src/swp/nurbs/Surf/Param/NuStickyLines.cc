/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStickyLines.cc	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStickyLines.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Apr  4 15:48:04 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 18:24:37 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuStickyLines class
 *
 ************************************************************************/

// includes
#include "NuStickyLines.h"
#include "ArrTp.h"


XglNuStickyLines::~XglNuStickyLines ()
{
}


// 
// Phase I: set existance of sticky lines
// 

void
XglNuStickyLines::set_exists (Xgl_boolean flag)
{
   u_state.exists = v_state.exists = flag;

   if (! flag) {
      u_state.step = v_state.step = 1.;
   }
}




// 
// Phase I: Set the data for sticky lines running thru the patch. For each
// of U and V, set the first sticky lines and the interval between sticky
// lines
// 

void   
XglNuStickyLines::set_data (float u_step, float u_first,
		       float v_step, float v_first)
{

   if (XGL_IS_GREATER (u_first, 1.)) {
      u_state.exists = FALSE;
      u_state.step = 1.;
   }
   else {
      u_state.exists = TRUE;
      u_state.step = u_step;
      u_state.first = u_first;
   }
   

   if (XGL_IS_GREATER (v_first, 1.)) {
      v_state.exists = FALSE;
      v_state.step = 1.;
   }
   else {
      v_state.exists = TRUE;
      v_state.step = v_step;
      v_state.first = v_first;
   }
   

} // set_data


void
XglNuStickyLines::inq_data (float& u_step, float& u_first,
		       float& v_step, float& v_first)
{
   u_step = u_state.step;
   u_first = u_state.first;
   v_step = v_state.step;
   v_first = v_state.first;
}



// 
// Given a zone free of sticky lines compute a dynamic step size for that
// zone depending on the overall step size
// 

inline float
get_curr_step (float line1, float line2, float step)
{
   float width = line2 - line1;
   return width / XGL_NU_GET_NSTEPS (width, step);
}




//
// Start an iteration to get lines from first line to last line
// in a region. Each region is divided into "zones" by sticky lines.
// For each "zone", the iso-line are equally spaced by an interval
// computed from the dynamic step size
// 

void
XglNuStickyLines::init (Xgl_nu_sticky_state& s,         // U or V state
			float start, float end,	        // bounds of region
			float dynam_step)		// dynamic step size

{

   
   // Current line is first line
   
   s.start = start;
   s.end = end;
   s.dynam_step = dynam_step;
   
   // Set the current end sticky line. It is greater than or equal to the
   // the current line

   s.curr = start;

   if (! s.exists)
      s.curr_end = end;

   else {
      s.curr_end = s.first;
      
      while (XGL_IS_LESSER (s.curr_end, s.curr))
	  s.curr_end += s.step;
      if (XGL_IS_GREATER (s.curr_end, s.end))
	  s.curr_end = s.end;
   }

   
   // Given current line and current end sticky line, compute a step
   // size based on the dynamic step size of the patch.

   s.curr_step = get_curr_step (s.curr, s.curr_end, s.dynam_step);

   s.zero_height = XGL_IS_EQUAL (s.start, s.end);
   
   s.over = FALSE;
   s.end_is_sticky = XGL_IS_EQUAL (s.first, s.end);

}





//
// Get the next iso line. Return FALSE if no more line in the region.
//

Xgl_boolean
XglNuStickyLines::get_next (Xgl_nu_sticky_state& s,
		       float& iso,              // output: Iso line
		       Xgl_boolean& is_sticky_line, // output: is this line
		                                // a sticky line?
		       Xgl_boolean& is_last_one
		      )
{

   // Over. Return last values again

   if (s.over) {
      iso = s.end;
      is_sticky_line = s.end_is_sticky;
      is_last_one = TRUE;
      return FALSE;
   }

   // Initialize return values
   is_sticky_line = FALSE;
   is_last_one = FALSE;
   
   
   // If zero height, need to send the same iso-line twice

   if (s.zero_height) {
      iso = s.curr;
      s.zero_height = FALSE;
   }

   
   // If the line lies before current end sticky line, return the line
   // and increment by current V step.
   
   else if (XGL_IS_LESSER (s.curr, s.curr_end)) {

      iso = s.curr;
      s.curr += s.curr_step;
   }


   // Else, we have reached a sticky line (or the end of region)
   
   else {
      
      // Get the next sticky line. If no more sticky lines, set the current
      // end line to the end line of the region.
      // Compute the new V step size based on patch dynamic step size.
     
      if (XGL_IS_LESSER (s.curr_end, s.end)) {

	 iso = s.curr_end;
	 is_sticky_line = TRUE;
	 
	 s.curr = s.curr_end;
	 s.curr_end += s.step;
	 if (XGL_IS_GREATER_EQUAL (s.curr_end, s.end)) {
	    s.end_is_sticky = XGL_IS_EQUAL (s.curr_end, s.end);
	    s.curr_end = s.end;
	 }

	 s.curr_step = get_curr_step (s.curr, s.curr_end, s.dynam_step);
	 s.curr += s.curr_step;
	 
      } // next sticky line

      
      // If end line, this is the last line. Next time, no line.

      else { // if (XGL_IS_EQUAL (s.curr_end, s.end)) {
	 
	 iso = s.end;
	 is_sticky_line = s.end_is_sticky;

	 s.over = TRUE;
	 is_last_one = TRUE;
      }


     
   } // if new sticky line
   
   
   return TRUE;
   
} // get_next






// 
// Return number of iso-lines
// 


// 
// Return # iso-lines in region assuming no sticky lines
// 

int
XglNuStickyLines::inq_dynam_num (Xgl_nu_sticky_state& s)
{
   return XGL_NU_GET_NSTEPS (s.end - s.start, s.dynam_step) + 1;
}



// 
// Return (estimated) total # iso-lines including sticky lines
// 

int
XglNuStickyLines::inq_total_num (Xgl_nu_sticky_state& s)
{
   int num_sticky_lines = (s.exists == FALSE) ? 0 :
      XGL_NU_GET_NSTEPS (s.end - s.start, s.step) + 1;
   
   return num_sticky_lines + inq_dynam_num (s);
}

       
   

// 
// Having initialized the Xgl_nu_sticky_state, get the whole array of iso-lines
// and their sticky bits
//

void
XglNuStickyLines::get_array (Xgl_nu_sticky_state& s,
			XglFloatArr& iso,
			XglBooleanArr& is_sticky)
{
   // Allocate initial (over)estimate of # iso-lines
   int estimated_num = inq_total_num(s);
   iso.set_dim (estimated_num);
   is_sticky.set_dim (estimated_num);

   // Get successive iso-lines and whether they are sticky
   Xgl_boolean dummy;
   iso.goto_first();
   is_sticky.goto_first();
   for (register int j = 0; j < estimated_num;
	j++, iso.goto_next(), is_sticky.goto_next()) {
      if (! get_next (s, iso(), is_sticky(), dummy))
	 break;
   }

   // Set correct dimensions
   iso.set_dim (j);
   is_sticky.set_dim (j);

}



