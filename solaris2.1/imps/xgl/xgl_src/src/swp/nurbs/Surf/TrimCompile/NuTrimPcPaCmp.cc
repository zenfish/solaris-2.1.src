/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPcPaCmp.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPcPaCmp.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue May 28 16:23:01 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 19:18:05 1992 by Srikanth Subramaniam
 *
 * 
 *
 ************************************************************************/


// Includes

#include "NuKnotArr.h"
#include "NuTrimPcPatch.h"
#include "NuTrimCompile.h"
#include "NuTrimLoop.h"
#include "NuBorderGrid.h"
#include "NuPatchArr.h"
#include "NuTrimPatch.h"
#include "NuVertExtreme.h"
#include "NuSegTrim.h"



//
// Compile a trimmed Piecewise B-spline surface.
// Much of the complexity of trimming is absorbed at compilation
// phase. The compilation phase for trimming does a number of things:
// 1. Compile each trimming loop into a series of
//    piecewise linear segments.
// 2. Traverse each loop and identify extremes and border crossings
// 3. Split up each patch into "Vregions" flanked by U-V monotones.
//


#define PATCHES(i,j) (*(*patches)(i,j).trim->trim_compile)


void
XglNuTrimPcPatch::compile (XglNuKnotArr *u_knots1, XglNuKnotArr *v_knots1,
			 XglNuPatchArr *patches1)
{
   
   // Set data members
   u_knots = u_knots1;
   v_knots = v_knots1;
   patches = patches1;


   // If no trimming loops are given as input, assume that the entire
   // surface is significant
   
   if (trim_loops == NULL) {
       FOR_ARRAY ((*patches))
	   (*patches)().set_type (XGL_NU_COMPLETE);
       END_FOR_ARRAY

       return;
   }

   
   // Create a grid of patch borders

   border_grid = new XglNuBorderGrid (u_knots, v_knots);
   if (ERROR->occured ()) return;

   
   // a. Compile each trimming loop. In the present version, compilation
   // also tessellates the trimming curves. For each loop, a contiguous array
   // of linear segments and their line eqns are computed so that later
   // operations are speeded up.

   trim_loops->compile ();
   if (ERROR->occured()) return;


   // b. Generate a list of U-V monotones (for now, each of
   //    these is piecewise linear) by identifying extremes
   //    in the U and V directions and split the information into
   //    each patch.

   gen_monotones ();
   if (ERROR->occured()) return;


   // Compile the patches. Classify as TRIMMED, COMPLETE or TRIMMED.
   // In case of XGL_NU_TRIMMED generate Vregions
   compile_patches (patches);
   if (ERROR->occured()) return;
   
} // compile




// 
// Compile the patches. Classify as TRIMMED, COMPLETE or TRIMMED.
// In case of TRIMMED generate Vregions
// 

void
XglNuTrimPcPatch::compile_patches (XglNuPatchArr *patches)
{

   // Trimmed patches -- generate Vregions
   // Untrimmed patches -- label as complete if upper-right corner is IN
   // the sginificant region

   FOR_ARRAY2 ((*patches), i, j) {

      if ((*patches)().inq_type() == XGL_NU_TRIMMED) {

	  // Compile the patch. If error occured, treat it as an
	  // untrimmed patch
	  (*patches)().trim->compile (i, j, border_grid);
	  if (ERROR->occured()) return;
       }
      
      else if (border_grid->patch_is_in (i, j))
	  (*patches)().set_type (XGL_NU_COMPLETE);

      else
	  (*patches)().set_type (XGL_NU_EMPTY);

      
   } END_FOR_ARRAY

}




//
// Function: We are given a B-spline and a set of trimming loops each 
//           consisting of a B-spline curves. 
//           This function traverses each trimming curve
//           and gets split according to patch boundaries. Also, U & V 
//           extremes are identified, and the curves split at the extremes.
//           The result is that each patch gets a set of U-V monotones that
//           cross it. Patches are classified as TRIMMED, COMPLETE, or EMPTY
//          
//

void
XglNuTrimPcPatch::gen_monotones ()

{

   
   // Process each trimming loop
   FOR_ITEMLIST ((*trim_loops))
      process_loop (*(*trim_loops)());
   END_FOR_ITEMLIST

   
   // Find out which corners are IN and insert them in the border lists
   // for the patches
   border_grid->update_corners ();
   

} // gen_monotones






//
// Function: To process a B-spline surface for trimming due to one loop
//

void
XglNuTrimPcPatch::process_loop (XglNuTrimLoop& loop)
{

   // Get the contiguous array of segments for the loop
   Xgl_nu_trim_segment_ptr *segments;
   int num_segments;
   loop.inq_segments (num_segments, segments);

   
   // Find the patch in which the first point lies and set it as TRIMMED
   int patch_u_ix, patch_v_ix;
   border_grid->find_start_patch (segments, num_segments,
				  patch_u_ix, patch_v_ix);
   (*patches)(patch_u_ix,patch_v_ix).set_type (XGL_NU_TRIMMED);
   

   // Make the first point an extreme (tho it may not be one)
   // and insert it into the sorted list for the current patch
   // Also start up the "current" UV monotone

   XglNuVertex *first_vertex =
       create_extreme_vertex (segments[num_segments-1], segments[0],
			      patch_u_ix, patch_v_ix, TRUE);

   XglNuVertex *start_vertex = first_vertex;
   int start_seg_ix = 1;
   

   // Take each segment in the contiguous array

   for (int seg_ix = 0; seg_ix < num_segments; seg_ix++) {
      
      Xgl_nu_trim_segment_ptr *curr_seg = (seg_ix < start_seg_ix) ?
	  start_vertex->inq_seg_ptr() : segments + seg_ix;
      Xgl_nu_trim_segment_ptr *next_seg = (seg_ix < num_segments-1) ?
	  segments + seg_ix + 1 : segments;


      // 1. Check for border crossing(s) of current segment. Keep on
      // subdividing until the last sub-segment does not cross any border

      XglNuSegTrim *sub_seg1, *sub_seg2;
      Xgl_nu_border_tp which_border;
      while (find_border_crossing (*curr_seg, *next_seg,
				   patch_u_ix, patch_v_ix,
				   sub_seg1, sub_seg2, which_border)) {

	 
	 // Create a border XglNuVertex out of the second sub-segment

	 int old_patch_u_ix = patch_u_ix;
	 int old_patch_v_ix = patch_v_ix;
	 
	 XglNuVertExtreme *bor_vertex1, *bor_vertex2;
	 create_border_vertices (which_border, sub_seg1, sub_seg2,
				 patch_u_ix, patch_v_ix,
				 bor_vertex1, bor_vertex2);
	 
	 // Replace whole segment by the first sub-segment, then
	 // set current segment to second sub-segment
	 // (which is now owned by new starting vertex)
	 
	 DELETE (*curr_seg);
	 (*curr_seg) = sub_seg1;
	 curr_seg = bor_vertex2->inq_seg_ptr();
	 
	 
	 // Close off current monotone and start a new one
	 create_monotones (segments, start_seg_ix, seg_ix,
			   start_vertex, bor_vertex1,
			   old_patch_u_ix, old_patch_v_ix);
	 
	 start_vertex = bor_vertex2;
	 start_seg_ix = seg_ix+1;
	 

      } // while the current segment is crossing borders
      
   
      // 2. If the state of adjacent segments are opposite, then we have an
      // extreme. Close off current monotone, and start a new one.

      if (seg_ix < num_segments-1)
          if ((**curr_seg).is_opposite (**next_seg)) {

	  XglNuVertExtreme *extreme_vertex = create_extreme_vertex
	      (*curr_seg, *next_seg, patch_u_ix, patch_v_ix, TRUE);

	  create_monotones (segments, start_seg_ix, seg_ix,
			    start_vertex, extreme_vertex,
			    patch_u_ix, patch_v_ix);

	  start_vertex = extreme_vertex;
	  start_seg_ix = seg_ix+2;
       }
      
	  
   } // for every segments          



   // Close off last monotone by ending it at the beginning vertex

   create_monotones (segments, start_seg_ix, num_segments-1,
		     start_vertex, first_vertex,
		     patch_u_ix, patch_v_ix);
    
} // process_loop



   
// 
// Create an extreme XglNuVertex, and add it to the patch
// Also close off current monotone and start a new one. 
// If first time, get the patch to which the starting segment belongs, and
// start off a new monotone
//

XglNuVertExtreme *
XglNuTrimPcPatch::create_extreme_vertex (XglNuSegTrim *seg1,
					 XglNuSegTrim *seg2,
					 int patch_u_ix, int patch_v_ix,
					 Xgl_boolean do_copy_seg)
				       
{

   // Create an Extreme XglNuVertex out of seg2
   XglNuVertExtreme *vertex = new XglNuVertExtreme (seg1, seg2,
							do_copy_seg);
   
   // Add vertex to patch
   
   XglNuTrimCompile& patch = PATCHES(patch_u_ix, patch_v_ix);
   patch.insert_vertex (vertex);
   patch.insert_sort_vertex (vertex);
   
   return vertex;
}





// 
// Given that there is a border crossing, create border crossings on either
// patch, and return the second one.
//

void
XglNuTrimPcPatch::create_border_vertices (Xgl_nu_border_tp border,
					  XglNuSegTrim *seg1,
					  XglNuSegTrim *seg2,
					  int& patch_u_ix, int& patch_v_ix,
					  XglNuVertExtreme *& vertex1,
					  XglNuVertExtreme *& vertex2)

{

   // Create border vertices (one for each patch)
   border_grid->create_border_vertices (border, seg1, seg2,
					patch_u_ix, patch_v_ix,
					vertex1, vertex2);
						       

   // Insert first one into the sorted list for the current patch, if it lies
   // on the XGL_NU_LEFT or XGL_NU_RIGHT borders
   if (border == XGL_NU_LEFT || border == XGL_NU_RIGHT)   
      PATCHES(patch_u_ix, patch_v_ix).insert_sort_vertex (vertex1);

   
   // Update current patch (bcos of the border crossing) and set to TRIMMED

   switch (border) {
    case XGL_NU_LEFT:
      patch_u_ix--; break;
    case XGL_NU_RIGHT:
      patch_u_ix++; break;
    case XGL_NU_BOTTOM:
      patch_v_ix--; break;
    case XGL_NU_TOP:
      patch_v_ix++; break;
    case XGL_NU_NOT_BORDER:
    default:
      break;			  
   }
   
   (*patches)(patch_u_ix,patch_v_ix).set_type (XGL_NU_TRIMMED);
   

   // Insert second vertex into the sorted list for that patch

   if (border == XGL_NU_LEFT || border == XGL_NU_RIGHT)
       PATCHES(patch_u_ix, patch_v_ix).insert_sort_vertex (vertex2);

}





// 
// Find if curent segment crossed the boundary of the current patch
// If it did, ask it to subdivide itself at the border, and return 
// the sub-segments and which border
//

Xgl_boolean
XglNuTrimPcPatch::find_border_crossing (XglNuSegTrim *curr_seg,
					XglNuSegTrim *next_seg,
					int patch_u_ix, int patch_v_ix,
					XglNuSegTrim *& sub_seg1,
					XglNuSegTrim *& sub_seg2,
					Xgl_nu_border_tp& which_border)

{
   float umin = (*u_knots)(patch_u_ix).val;
   float umax = (*u_knots)(patch_u_ix+1).val;
   float vmin = (*v_knots)(patch_v_ix).val;
   float vmax = (*v_knots)(patch_v_ix+1).val;
   Xgl_boolean crossed_border =
       curr_seg->find_border_crossing (next_seg,
				       umin, umax, vmin, vmax,
				       sub_seg1, sub_seg2, which_border);

   
   // Do a check to see that the trim segment does not cross into a
   // non-existant. This may occur either due to wrong input data, or
   // due to FP problems

   Xgl_boolean should_not_cross = FALSE;
   if (crossed_border) {

      switch (which_border) {
       case XGL_NU_LEFT:
	 should_not_cross = (patch_u_ix == 0); break;
       case XGL_NU_RIGHT:
	 should_not_cross = (patch_u_ix == patches->inq_dim_i()-1); break;
       case XGL_NU_TOP:
	 should_not_cross = (patch_v_ix == patches->inq_dim_j()-1); break;
       case XGL_NU_BOTTOM:
	 should_not_cross = (patch_v_ix == 0); break;
       case XGL_NU_NOT_BORDER:
	 break;
      }

      if (should_not_cross) {

// 	 ERROR->error (XGL_NE_DUMMY_ERROR,
// 		       "XglNuTrimPcPatch::find_border_crossing",
// 		       "Trim curve should not cross patch. FP problem");
// 	 ERROR->recover (XGL_NE_DUMMY_WARNING);
		       
	 DELETE (sub_seg1);
	 DELETE (sub_seg2);
	 crossed_border = FALSE;
      }
      
   } // if (crossed_border)


   return crossed_border;
   
} // find_border_crossing






// 
// Given a start and end vertices (border/extreme), and an array of 
// Trimsegments in between, create monotones.
// These vertex segments and
// TrimSegments may have extremes *within* them if they are Bezier segments.
// Identify these extremes, and subdivide repeatedly (as in border crossing)
// until there are no more extremes within. At the same time, keep creating
// U-V monotones.
//

void
XglNuTrimPcPatch::create_monotones (Xgl_nu_trim_segment_ptr *segments,
				    int start_seg_ix,
				    int end_seg_ix,
				    XglNuVertex *start_vertex,
				    XglNuVertex *end_vertex,
				    int patch_u_ix, int patch_v_ix)
{


   // Keep a current segment. Start with the start_vertex.
   // As long as the current segment has an extreme within, subdivide at
   // the extreme, and consider the second sub-segment.
   // As each segment gets subdivided at extremes, create new monotones.
   // For the current monotone, maintain a starting vertex, the first
   // XglNuSegTrim, and the current segment being processed. If an extreme is
   // found, this current monotone is closed off.
   
   XglNuVertex *curr_start_vertex = start_vertex;
   int curr_start_seg_ix = start_seg_ix;
   int curr_seg_ix = start_seg_ix-1;

   find_extremes_within (segments, curr_seg_ix,
			 curr_start_vertex, curr_start_seg_ix,
			 patch_u_ix, patch_v_ix);


   for (curr_seg_ix = start_seg_ix; curr_seg_ix <= end_seg_ix;
	curr_seg_ix++)
       find_extremes_within (segments, curr_seg_ix,
			     curr_start_vertex, curr_start_seg_ix,
			     patch_u_ix, patch_v_ix);

   
   // Close off last monotone (really the only one, if all pieces were
   // linear to start with)

   PATCHES(patch_u_ix, patch_v_ix).create_monotone
       (segments, curr_start_seg_ix, end_seg_ix,
	curr_start_vertex, end_vertex);
}





// 
// Given a current XglNuSegTrim, and a current monotone that has been
// started, find extremes in this Xgl_nu_trim_segment. If there is an extreme,
// subdivide, close off current monotone, and start a new one. Take the
// second sub-segment, and do the same, until the "current" Xgl_nu_trim_segment
// has no more extremes.
//

void
XglNuTrimPcPatch::find_extremes_within (Xgl_nu_trim_segment_ptr *segments,
				      int curr_seg_ix,
				      XglNuVertex *& curr_start_vertex,
				      int& curr_start_seg_ix,
				      int patch_u_ix, int patch_v_ix)
{

   Xgl_nu_trim_segment_ptr *curr_seg = (curr_seg_ix < curr_start_seg_ix) ?
       curr_start_vertex->inq_seg_ptr() : segments + curr_seg_ix;
   
   XglNuSegTrim *sub_seg1, *sub_seg2;
   while ((*curr_seg)->find_extreme_within (sub_seg1, sub_seg2)) {

      // Create a new Extreme XglNuVertex (and don't copy segment to create it)
      XglNuVertex *new_vertex = create_extreme_vertex (sub_seg1, sub_seg2,
						       patch_u_ix, patch_v_ix,
						       FALSE);

      // Replace whole segment by the first sub-segment, then
      // set current segment to second sub-segment
      // (which is now owned by new vertex)

      DELETE (*curr_seg);
      (*curr_seg) = sub_seg1;      
      curr_seg = new_vertex->inq_seg_ptr();


      // Create a monotone and start a new one
      
      PATCHES(patch_u_ix, patch_v_ix).create_monotone
	  (segments, curr_start_seg_ix, curr_seg_ix,
	   curr_start_vertex, new_vertex);

      curr_start_vertex = new_vertex;
      curr_start_seg_ix = curr_seg_ix+1;
      
   } // while current segment has extremes


} // find_extremes_within
