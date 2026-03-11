/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuVertExtreme.cc	1.12	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuVertExtreme.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:23:12 1992 by Srikanth Subramaniam
 * Last Modified: Wed Aug 19 16:11:56 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuVertExtreme and BorderVertex
 *
 ************************************************************************/

// Includes
#include "NuVertExtreme.h"
#include "NuMonotone.h"




// 
// ExtremeVertex
// 


// 
// Constructors
// 


XglNuVertExtreme::XglNuVertExtreme ()
   : extreme_type (XGL_NU_EXTREME_UNKNOWN),
     lies_on_border (FALSE)
{
}


XglNuVertExtreme::XglNuVertExtreme (XglNuSegTrim *curr_seg,
				    Xgl_nu_extreme_tp extreme_type1,
				    Xgl_boolean do_copy_seg /*= TRUE*/)
   : XglNuVertex (curr_seg, do_copy_seg),
     extreme_type (extreme_type1),
     lies_on_border (FALSE)
{
}   


XglNuVertExtreme::XglNuVertExtreme (const XglNuVertExtreme& other)
   : XglNuVertex (other),
     extreme_type (other.extreme_type),
     slope_in (other.slope_in), slope_out (other.slope_out),
     lies_on_border (other.lies_on_border)
{
}

XglNuVertex *
XglNuVertExtreme::new_copy ()
{
   return new XglNuVertExtreme (*this);
}

XglNuVertExtreme::~XglNuVertExtreme ()
{
}



// 
// Constructor: Given old segment, and current segment, compute extreme info
// 


XglNuVertExtreme::XglNuVertExtreme (XglNuSegTrim *old_seg,
				    XglNuSegTrim *curr_seg,
				    Xgl_boolean do_copy_seg /*= TRUE*/)

   : XglNuVertex (curr_seg, do_copy_seg),
     lies_on_border (FALSE)				    
{

   
   // We are given the old segment and the current segment. An extreme is
   // being created because one or both of the states are changing.

   compute_extreme_type (old_seg->inq_end_u_state(),
			 old_seg->inq_end_v_state(),
			 old_seg->inq_end_slope(),
			 curr_seg->inq_start_u_state(),
			 curr_seg->inq_start_v_state(),
			 curr_seg->inq_start_slope(),
			 old_seg, curr_seg);
   

} // ExtremeVertex


Xgl_nu_vert_tp
XglNuVertExtreme::inq_type ()
{
   return XGL_NU_VERT_EXTREME;
}


// 
// Constructor: given a border crossing, and the intersecting segment,
// compute extreme info
// If the border is TOP or BOTTOM, the slopes of previous and current
// segments will be the same, and the "extreme" type will be 1A or 1B
// If border is LEFT or RIGHT, compute an extreme by assuming the other
// segment to be on the border.
//

XglNuVertExtreme::XglNuVertExtreme (Xgl_nu_border_tp border,
				    XglNuSegTrim *seg1,
				    XglNuSegTrim *seg2,
				    Xgl_boolean seg_is_going_out
				       /*= TRUE*/)

   : XglNuVertex (seg2, seg_is_going_out),
     lies_on_border (TRUE)				    
{

   if (border == XGL_NU_TOP || border == XGL_NU_BOTTOM) {

      compute_extreme_type (seg1->inq_end_u_state(),
			    seg1->inq_end_v_state(),
			    seg1->inq_end_slope(),
			    seg2->inq_end_u_state(),
			    seg2->inq_end_v_state(),
			    seg2->inq_end_slope(),
			    seg1, seg2);
   } // TOP or BOTTOM

   else { // LEFT or RIGHT

      // Assume other segment to lie on border
      
      Xgl_nu_trim_state border_u_state, border_v_state;
      float border_slope;
      
      if (border == XGL_NU_LEFT) {
         border_u_state = XGL_NU_STATE_INC;
	 border_v_state = XGL_NU_STATE_DEC;
	 border_slope = -XGL_NU_INFINITY;
      }
      else {
         border_u_state = XGL_NU_STATE_DEC;
	 border_v_state = XGL_NU_STATE_INC;
	 border_slope = XGL_NU_INFINITY;
      }

      // Compute extreme types based on given seg and border "seg"

      if (seg_is_going_out) {
	 compute_extreme_type (seg1->inq_end_u_state(),
			       seg1->inq_end_v_state(),
			       seg1->inq_end_slope(),
			       border_u_state,
			       border_v_state,
			       border_slope,
			       seg1, NULL);
      }
      else {
	 compute_extreme_type (border_u_state,
			       border_v_state,
			       border_slope,
			       seg2->inq_start_u_state(),
			       seg2->inq_start_v_state(),
			       seg2->inq_start_slope(),
			       NULL, seg2);
      }
      
      
   } // LEFT or RIGHT
   
   
}





//
// Classify into one of the 6 types defined in the Fournier paper
// This classification will be useful when we process extreme vertices
// of a patch in order to create Vregions
//

// Helper fn: To compute correct incoming and outgoing slopes for an
// extreme vertex. If given slopes are not equal, fine. If they are
// equal, query the segments for slopes again.

void
XgliNuVertExtremeGetSlopes (float slope1, float slope2,             // input
			    XglNuSegTrim *seg1, XglNuSegTrim *seg2,
			    float& result1, float& result2)         // output
{

   result1 = slope1;
   result2 = slope2;   
   if (! XGL_IS_EQUAL (result1, result2)) return;

   static const Xgl_boolean IS_START = TRUE;
   if (seg1)
       result1 = ABS (seg1->inq_slope_again (! IS_START));
   if (seg2)
       result2 = ABS (seg2->inq_slope_again (IS_START));

   
   // TODO: change to trimming loop is self-intersecting?
   if (XGL_IS_EQUAL (result1, result2))
       ERROR->error (XGL_NE_TRIMCURVE_INTERSECT,
		     "XgliNuVertExtremeGetSlopes");

}


       
void
XglNuVertExtreme::compute_extreme_type (Xgl_nu_trim_state u1,
					Xgl_nu_trim_state v1,
					float slope1,
					Xgl_nu_trim_state u2,
					Xgl_nu_trim_state v2,
					float slope2,
					XglNuSegTrim *seg1,
					XglNuSegTrim *seg2)

{

   slope_in = ABS (slope1);
   slope_out = ABS (slope2);
   
   
   //      | #             #|
   //      v #              ^
   // [1A] *                * [1B]
   //       \#            #/
   //        \#          #/
   
   
   if (v1 == XGL_NU_STATE_DEC && v2 == XGL_NU_STATE_DEC) 
       extreme_type = XGL_NU_VERT_ONE_A;
   
   else if (v1 == XGL_NU_STATE_INC && v2 == XGL_NU_STATE_INC)
       extreme_type = XGL_NU_VERT_ONE_B;
   
   
   //      [2A]            [2B]
   //     # /\ #            /\   
   //    # ^  v #          v  ^
   //   # /    \ #        / ## \

   
   else if (v1 == XGL_NU_STATE_INC && v2 == XGL_NU_STATE_DEC) {

      if (u1 == XGL_NU_STATE_INC && u2 == XGL_NU_STATE_INC)
	  extreme_type = XGL_NU_VERT_TWO_A;

      else if (u1 == XGL_NU_STATE_DEC && u2 == XGL_NU_STATE_DEC)
	  extreme_type = XGL_NU_VERT_TWO_B;


      //         [2A]        [2B]      [2A]       [2B]
      //       # /| #        /|      # |\ #        |\ 
      //      # / / #       /#/       # \ \ #      \#\ 
      //     # ^ v #       v ^         # ^ v #      v ^
      //    # / / #       /#/           # \ \ #      \#\
      
      else { 

	 // Get correct incoming and outgoing slopes
	 float s1, s2;
	 XgliNuVertExtremeGetSlopes (slope_in, slope_out, seg1, seg2,
				     s1, s2);
	 
	 if (u1 == XGL_NU_STATE_INC && u2 == XGL_NU_STATE_DEC) {
	     extreme_type = (s1 < s2) ?
		 XGL_NU_VERT_TWO_A : XGL_NU_VERT_TWO_B;
	  }

	 if (u1 == XGL_NU_STATE_DEC && u2 == XGL_NU_STATE_INC) {
	    extreme_type = (s1 > s2) ?
		XGL_NU_VERT_TWO_A : XGL_NU_VERT_TWO_B;
	 }
	 
      } // 2A, 2B with u1 != u2

   
   } // 2A, 2B



   //    \ ## /         # \    / #
   //     v  ^           # ^  v #
   //      \/             # \/ #
   //     [3A]             [3B]
   

   else if (v1 == XGL_NU_STATE_DEC && v2 == XGL_NU_STATE_INC) {

      if (u1 == XGL_NU_STATE_INC && u2 == XGL_NU_STATE_INC)
	  extreme_type = XGL_NU_VERT_THREE_A;

      else if (u1 == XGL_NU_STATE_DEC && u2 == XGL_NU_STATE_DEC)
	  extreme_type = XGL_NU_VERT_THREE_B;


      
      //         /#/    # / / #    \#\      # \ \ #
      //        v ^    # ^ v #      v ^      # ^ v #
      //       /#/    # / / #        \#\      # \ \ #
      //       |/     # |/ #          \|       # \| #
      //      [3A]     [3B]          [3A]       [3B]
      
      else {

	 // Get correct incoming and outgoing slopes
	 float s1, s2;
	 XgliNuVertExtremeGetSlopes (slope_in, slope_out, seg1, seg2,
				     s1, s2);

         if (u1 == XGL_NU_STATE_DEC && u2 == XGL_NU_STATE_INC) {
	     extreme_type = (s1 > s2) ?
		 XGL_NU_VERT_THREE_A : XGL_NU_VERT_THREE_B;
	  }
	 
	 if (u1 == XGL_NU_STATE_INC && u2 == XGL_NU_STATE_DEC) {
	    extreme_type = (s1 < s2) ?
		XGL_NU_VERT_THREE_A : XGL_NU_VERT_THREE_B;
	 }

      } // 3A, 3B with u1 != u2


   } // 3A, 3B


   else
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "ExtremeVertex::compute_extreme_type",
		     "Cannot find extreme type");
   

} // compute_extreme_type







// 
// Comparison routines for Extreme vertices. First use the base class
// routines. If the two vertices are coincident, then we need to look at
// the extreme info given in this class
//

// 
// Compare two extreme vertices by V value. If they are not coincident, the
// base class (XglNuVertex) provides the comparison. If they are coincident,
// an extreme-type precendence table is used to return the "correct" value.
// In some cases, a further comparison of the slopes is required.
// See the NURBS document for a full explanation
//

// Helper fn: Float compare: return -1, 0, 1 for <, =, > resp.
static inline int
XGL_FLOAT_COMPARE (float key, float item)
{
   if ( XGL_IS_GREATER (key, item) )
      return 1;
   else if ( XGL_IS_LESSER (key, item) )
      return -1;
   else
      return 0;
}

		      

// Table for V precedences based on extreme types
// (See Nurbs document for geometric explanations)
// Codes:
//  0 = same (dont care)
// +1 = lower
// -1 = higher
// +2 = both extremes point downward. Need to look at angle
// -2 = both extremes point upward. Need to look at angle

static const int XGL_NU_VERTEX_EXTREME_COMPARE_V [6][6] = {

   /*            /#     #\      ####     /\     \##/    #\/#           */
   /*            \#     #/      #/\#    /##\     \/     ####           */
   /*                                                                  */
   /*            1A      1B      2A      2B      3A      3B            */

   /* 1A */       0,      0,     +1,     +1,     -1,     -1,     /* 1A */
   /* 1B */       0,      0,     +1,     +1,     -1,     -1,     /* 1B */
   /* 2A */      -1,     -1,     +2,     +2,     -1,     +1,     /* 2A */
   /* 2B */      -1,     -1,     +2,     +2,     +1,     -1,     /* 2B */
   /* 3A */      +1,     +1,     +1,     -1,     -2,     -2,     /* 3A */
   /* 3B */      +1,     +1,     -1,     +1,     -2,     -2      /* 3B */

}; // XGL_NU_VERTEX_EXTREME_COMPARE_V



// Helper fn: Given that a comparison of slopes is required, return
// the correct U state & slope (incoming/outgoing) to be compared.

void
XglNuVertExtreme::get_left_slope (Xgl_nu_trim_state& left_u_state,
				    float& left_slope)
{
   
   Xgl_nu_trim_state u_state = seg->inq_u_state();
   
   switch (extreme_type) {

    case XGL_NU_VERT_TWO_A:
      left_slope = slope_in;
      left_u_state = XGL_NU_OPP_LIN_STATE (u_state);
      break;
    case XGL_NU_VERT_TWO_B:
      left_slope = slope_out;
      left_u_state = u_state;
      break;
    case XGL_NU_VERT_THREE_A:
      left_slope = slope_in;
      left_u_state = XGL_NU_OPP_LIN_STATE (u_state);
      break;
    case XGL_NU_VERT_THREE_B:
      left_slope = slope_out;
      left_u_state = u_state;
      break;

    case XGL_NU_VERT_ONE_A: 
    case XGL_NU_VERT_ONE_B:
    case XGL_NU_EXTREME_UNKNOWN:
    default:
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		    "XglNuVertExtreme::get_left_slope",
		    "invalid vertex type");
      break;
   }
   
}   
	
		
int
XglNuVertExtreme::compare_v (void *key1, void *item1)
{


   XglNuVertExtreme *key = (XglNuVertExtreme *) key1;
   XglNuVertExtreme *item = (XglNuVertExtreme *) item1;


   // Step 1: Compare V values. TOP vertex comes first
   Xgl_pt_f2d& key_pt = key->seg->inq_pt();
   Xgl_pt_f2d& item_pt = item->seg->inq_pt();

   int compare = - XGL_FLOAT_COMPARE (key_pt.y, item_pt.y);
   if (compare != 0)
       return compare;

   
   // Step 2: V values are same, but U values are different.
   // a. If one of them is 2B, make it "higher".
   // b. If one is 3A, make it "lower"
   // c. Else, by convention, assume that the righter vertex is "higher"
   
   compare = - XGL_FLOAT_COMPARE (key_pt.x, item_pt.x);
   if (compare != 0) {

      if (key->extreme_type == XGL_NU_VERT_TWO_B ||
	  item->extreme_type == XGL_NU_VERT_THREE_A)
	  return -1;
      else if (key->extreme_type == XGL_NU_VERT_THREE_A ||
	       item->extreme_type == XGL_NU_VERT_TWO_B)
	  return +1;
      else
	  return compare;
   }
   

   // Step 3: Both U and V values are same!
   // Look at the precedence code and act accodingly.
   
   compare = XGL_NU_VERTEX_EXTREME_COMPARE_V [(int)key->extreme_type]
                                             [(int)item->extreme_type];

   switch (compare) {

    case 0:  // Return table code if it yields a proper comparison      
    case -1:
    case +1:
      return compare;

      
    case -2:
      // Both are 3A/3B. One with smaller angle upward is "higher"
      // Take the left segments of either vertex. Compare their
      // absolute slopes and U states (of line emerging from vertex)
      
      Xgl_nu_trim_state key_u_state, item_u_state;
      float key_slope, item_slope;
      key->get_left_slope (key_u_state, key_slope);
      item->get_left_slope (item_u_state, item_slope);

      if (key_u_state == XGL_NU_STATE_DEC) {
	 if (item_u_state == XGL_NU_STATE_INC)
	     return 1;
	 else
	     return - XGL_FLOAT_COMPARE (key_slope, item_slope);
      }
      else { // if (key_u_state == INC)
	  if (item_u_state == XGL_NU_STATE_DEC)
	      return -1;
	  else
	      return XGL_FLOAT_COMPARE (key_slope, item_slope);
       }


    case +2:
      // Both are 2A/2B. One with smaller angle downward is "lower"
      // Take the left segments of either vertex. Compare their
      // absolute slopes and U states (of line emerging from vertex)
      // (Note that this is a complement of the 3A/3B case).
      
      key->get_left_slope (key_u_state, key_slope);
      item->get_left_slope (item_u_state, item_slope);

      if (key_u_state == XGL_NU_STATE_DEC) {
	 if (item_u_state == XGL_NU_STATE_INC)
	     return -1;
	 else
	     return XGL_FLOAT_COMPARE (key_slope, item_slope);
      }
      else { // if (key_u_state == INC)
	  if (item_u_state == XGL_NU_STATE_DEC)
	      return 1;
	  else
	      return - XGL_FLOAT_COMPARE (key_slope, item_slope);
       }

      
    default:
      return 0;

   } // switch (compare)
      
      
} // compare_v





// 
// Compare two extreme vertices by U value. If they are not coincident, the
// base class (XglNuVertex) provides the comparison. If they are coincident,
// we need to look at the extreme types and slopes.
// We can only resolve the case of 1A-1A and 1B-1B. 1A-1B and 1B-1A
// should be resolved when the sorted list is actually used.
// See the NURBS document for a full explanation
//

int
XglNuVertExtreme::compare_u (void *key1, void *item1)
{
   
   XglNuVertExtreme *key = (XglNuVertExtreme *)key1;
   XglNuVertExtreme *item = (XglNuVertExtreme *)item1;

   // If they have different U values, the left one comes first
   float key_u = key->inq_seg()->inq_u();
   float item_u = item->inq_seg()->inq_u();
   int compare = XGL_FLOAT_COMPARE (key_u, item_u);

   if (compare != 0)
       return compare;

   
   // Extreme types have to be 1A or 1B (since this routine is called only
   // for inserting in sorted horizontal border lists)

   if ((key->extreme_type  != XGL_NU_VERT_ONE_A &&
	key->extreme_type  != XGL_NU_VERT_ONE_B) ||
       (item->extreme_type != XGL_NU_VERT_ONE_A &&
	item->extreme_type != XGL_NU_VERT_ONE_B)) {

       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuVertExtreme::compare_u", "Invalid type(s)");
       return 0;
    }

   
   // We can only resolve the case of 1A-1A and 1B-1B. 1A-1B and 1B-1A
   // should be resolved when the sorted list is actually used.
   // Look at the U states and incoming slope (which is same as outgoing slope)
   // The line that is going closer to the -Y axis is
   // assumed to be to the "left".
   // U-states:
   // INC-INC: one with larger slope is to the "left"
   // DEC-DEC: one with smaller slope
   // DEC-INC: one with DEC
   
   if ((key->extreme_type  == XGL_NU_VERT_ONE_A &&
	item->extreme_type == XGL_NU_VERT_ONE_A) ||
       (key->extreme_type  == XGL_NU_VERT_ONE_B &&
	item->extreme_type == XGL_NU_VERT_ONE_B)) {

      Xgl_nu_trim_state key_u_state = key->seg->inq_u_state();
      Xgl_nu_trim_state item_u_state = item->seg->inq_u_state();

      if (key_u_state  == XGL_NU_STATE_INC &&
	  item_u_state == XGL_NU_STATE_INC)

	  return - XGL_FLOAT_COMPARE (key->slope_out, item->slope_out);

      else if (key_u_state  == XGL_NU_STATE_DEC &&
	       item_u_state == XGL_NU_STATE_DEC)

	  return XGL_FLOAT_COMPARE (key->slope_out, item->slope_out);

      else if (key_u_state == XGL_NU_STATE_DEC &&
	       item_u_state == XGL_NU_STATE_INC)

	  return -1;

      else if (key_u_state == XGL_NU_STATE_DEC &&
	       item_u_state == XGL_NU_STATE_INC)

	  return 1;
   }


   // Still cannot resolve. (cases 1A-1B or 1B-1A coincident vertices)
   return 0;


} // compare_u


