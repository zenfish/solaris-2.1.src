/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStitchArr.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStitchArr.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Jan 23 10:42:13 1992 by Srikanth Subramaniam
 * Last Modified: Wed Aug 19 11:53:19 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuStitchArr class
 *
 * These are Phase I methods for creating stitching strip points from the
 * compile-time stitching points. In case of horizontal stitch array, the
 * compile-time stitching points are the crossing points of trim curves,
 * or, just (0,1). In the vertical case, there may be additional Q-points
 * generated due to the Vregionization algorithm.
 *
 * In either case, we take two arrays of compile-time stitching points, the
 * step sizes and sticky lines of either patch, and generate ONE array of
 * floats and stitch-types (A, B or C).
 *
 ************************************************************************/

// includes
#include "NuStitch.h"
#include "NuStickyLines.h"




// 
// Ctr
// 

XglNuStitchArr::XglNuStitchArr ()
   : XglArr (sizeof (Xgl_nu_stitch_pt)),
     exists (FALSE)
{
   reset ();
}

XglNuStitchArr::~XglNuStitchArr ()
{
}



// 
// Untrimmed border: set the default stitching points to corners.
// 

void
XglNuStitchArr::reset ()
{
   set_dim (2);

   THIS(0).val = 0.;
   THIS(0).type = XGL_NU_STITCH_E;
   THIS(1).val = 1.;
   THIS(1).type = XGL_NU_STITCH_E;
}


XglNuStitchHoriArr::~XglNuStitchHoriArr ()
{
}


XglNuStitchVertArr::~XglNuStitchVertArr ()
{
}



// 
// Create a horizontal stitching strip, given the stitching points, step size,
// and sticky info of this patch and the neighbor's
//

void
XglNuStitchHoriArr::create (XglNuStitchHoriArr& stitch_pts,
			 XglNuStickyLines *sticky,
			 XglNuStickyLines *neighbor_sticky,
			 int nsteps,
			 int neighbor_nsteps)
{


   // If the step sizes are equal, then there is no need for stitching
   
   if (nsteps == neighbor_nsteps) {
      exists = FALSE;
      return;
   }
   else 
       exists = TRUE;

   
   // Set up the Sticky objects to get U lines from either side

   sticky->init_u (0., 1., 1./nsteps);
   neighbor_sticky->init_u (0., 1., 1./neighbor_nsteps);

   float valA, valB;
   Xgl_boolean b_sticky_over = ! sticky->get_next_u (valB);
   Xgl_boolean a_sticky_over = ! neighbor_sticky->get_next_u (valA);

   
   // Allocate an initial dimension

   set_dim (sticky->inq_total_num_u() + neighbor_sticky->inq_total_num_u()
	    + stitch_pts.inq_dim() + 1);
   int out_ix = 0;

   
   // Take the border vertices in pairs
   
   int pt_ix = 0;
   while ( pt_ix < stitch_pts.inq_dim() ) {

      float& val1 = stitch_pts(pt_ix++).val;
      float& val2 = stitch_pts(pt_ix++).val;
            
      // The neighbor points are sendA, own points are sendB
      // (Bcos the stitching is at the bottom of the patch)

      while (! b_sticky_over && XGL_IS_LESSER_EQUAL (valB, val1))
	 b_sticky_over = ! sticky->get_next_u (valB);

      while (! a_sticky_over && XGL_IS_LESSER_EQUAL (valA, val1))
	 a_sticky_over = ! neighbor_sticky->get_next_u (valA);

      
      // Send the first point in pair
      THIS(out_ix).val = val1;
      THIS(out_ix++).type = XGL_NU_STITCH_C;

      
      // Get points from either patch, and put them in sorted order
      // in the stitching array
      
      Xgl_boolean a_over = FALSE, b_over = FALSE;

      while (1) {

	 // Find if current point is beyond current pair 
	 if ( ! a_over ) 
	     if (XGL_IS_GREATER_EQUAL (valA, val2)) 
		 a_over = TRUE;
	 
	 if ( ! b_over ) 
	     if (XGL_IS_GREATER_EQUAL (valB, val2))
		 b_over = TRUE;

	 if (a_over && b_over) break;

	 if (XGL_IS_EQUAL (valA, valB)) {

	    THIS(out_ix).val = valA;
	    THIS(out_ix++).type = XGL_NU_STITCH_C;
	    	    	       
	    b_sticky_over = ! sticky->get_next_u (valB);
	    a_sticky_over = ! neighbor_sticky->get_next_u (valA);
	 }

	 // Stitching point of type A
	 
	 else if (b_over || (!a_over && XGL_IS_LESSER (valA, valB))) {

	    THIS(out_ix).val = valA;
	    THIS(out_ix++).type = XGL_NU_STITCH_A;

	    a_sticky_over = ! neighbor_sticky->get_next_u (valA);
	 }

	 // Stitching point of type B
	 
	 else {

	    THIS(out_ix).val = valB;
	    THIS(out_ix++).type = XGL_NU_STITCH_B;
	    
	    b_sticky_over = ! sticky->get_next_u (valB);
	 }


      } // while (! a_over && ! b_over)


      THIS(out_ix).val = val2;
      THIS(out_ix++).type = XGL_NU_STITCH_C;
      
	
   } // for every pair of border vertices
   

   // The array now contains a sorted list of points on the boundary for
   // which stitching needs to be done in object space.

   set_dim (out_ix);
  
   
} // create




// 
// Create a vertical stitching strip, given the stitching points, step size,
// and sticky info of this patch and the neighbor's
// In the vertical case, the stitching points on either side consist of the
// crossings of trim curves, plus "Q-points" generated due to Vregionization
// of the patches. Hence the gathering of stitching strip points is more
// complicated
//

void
XglNuStitchVertArr::create (XglNuStitchVertArr& stitch_pts,
			 XglNuStitchVertArr& neighbor_stitch_pts,
			 XglNuStickyLines *sticky,
			 XglNuStickyLines *neighbor_sticky,
			 int nsteps,
			 int neighbor_nsteps)
{
   // No stitching needed?

   if (! stitch_pts.inq_has_q_pts() &&
       ! neighbor_stitch_pts.inq_has_q_pts() &&
       nsteps == neighbor_nsteps) {

      exists = FALSE;
      return;
   }

   
   // Set the approximate dimensions of stitch strip array

   float step = 1. / nsteps;
   float neighbor_step = 1. / neighbor_nsteps;
   
   sticky->init_v (0., 1., step);
   neighbor_sticky->init_v (0., 1., neighbor_step);
   set_dim (sticky->inq_total_num_v() + neighbor_sticky->inq_total_num_v() +
	    stitch_pts.inq_dim() + neighbor_stitch_pts.inq_dim() + 1);

   exists = TRUE;
   int out_ix = 0;

   
   // Initialize the stitch input array to start returning V values
   
   neighbor_stitch_pts.init_v (neighbor_sticky, neighbor_step);
   stitch_pts.init_v (sticky, step);

   // Points on this patch are sendA, and points on neighbor are sendB
   // (bcos we are going from bottom to top on the left border)
   
   float valA, valB;
   valA = valB = 0.;

   // Get the first points
   
   Xgl_boolean a_over =
       stitch_pts.get_next_v (sticky, valA);
   Xgl_boolean b_over =
       neighbor_stitch_pts.get_next_v (neighbor_sticky, valB);

   
   while (1) {
      
      
      // If the points on either patch coincide, generate a stitching
      // point of type C
      
      if (! (a_over && b_over) && XGL_IS_EQUAL (valA, valB)) {
	 
	 THIS(out_ix).val = valA;
	 THIS(out_ix++).type = XGL_NU_STITCH_C;

	 a_over = stitch_pts.get_next_v (sticky, valA);
	 b_over = neighbor_stitch_pts.get_next_v (neighbor_sticky, valB);

	 if (a_over || b_over) break;
      }

      
      // Stitching point of type A
      
      else if (XGL_IS_LESSER (valA, valB)) {
	 
	 THIS(out_ix).val = valA;
	 THIS(out_ix++).type = XGL_NU_STITCH_A;
	 
	 a_over = stitch_pts.get_next_v (sticky, valA);
      }
      
      // Stitching point of type B
      
      else {
	 
	 THIS(out_ix).val = valB;
	 THIS(out_ix++).type = XGL_NU_STITCH_B;

	 b_over = neighbor_stitch_pts.get_next_v (neighbor_sticky, valB);
      }
      
      
   } // while (there are stitching pts)
   

   set_dim (out_ix);

} // create






// 
// These two functions are used iteratively, for generation of the vertical
// stitching strip points on ONE patch.
// In order to generate points, we need to consider the compile-time 
// stitching-points (the trimming curve border crossings and the Q-points),
// the sticky lines info for the patch, and the dynamic step size.
//


// 
// Start the iteration. Initialize sticky to region defined by first two
// stitching points
//

void
XglNuStitchVertArr::init_v (XglNuStickyLines *sticky, float step1)
{

   if (inq_dim() == 0)
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuStitchVertArr::init_v",
		    "XglArr empty");
   
   step = step1;
   stitch_ix = 0;
   
   sticky->init_v (THIS(stitch_ix).val, THIS(stitch_ix+1).val,
		  step);
}




// 
// Get the next stitching strip point for this patch by querying StickyLines.
//

Xgl_boolean
XglNuStitchVertArr::get_next_v (XglNuStickyLines *sticky, float& v)
{

   if (stitch_ix == inq_dim()-1)
       return TRUE;

   Xgl_boolean not_over = sticky->get_next_v (v);

   // Current region over. Take next two stitching points and 
   // initialize StickyLines
   
   if (! not_over) {
	 
      stitch_ix++;	 
      if (stitch_ix == inq_dim()-1) {
	 return TRUE;
      }

      // Ignore region between two non-Q stitching points. Bcos that
      // region is trimmed out
      
      if (THIS(stitch_ix).type == XGL_NU_STITCH_C)
	  stitch_ix++;
      
      sticky->init_v (THIS(stitch_ix).val, THIS(stitch_ix+1).val,
		     step);
      (void) sticky->get_next_v (v);
   }


   return FALSE;
   
}





