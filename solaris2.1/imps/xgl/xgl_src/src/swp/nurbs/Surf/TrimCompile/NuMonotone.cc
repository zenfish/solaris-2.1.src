/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuMonotone.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuMonotone.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:24:01 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 18:14:59 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuMonotone, XglNuMonotoneBor and TrimMonotone
 *
 ************************************************************************/

// Includes
#include "NuMonotone.h"
#include "NuBsearch.h"
#include "NuVertex.h"
#include "NuSegTrim.h"





// 
// Base class: Monotone
// 


// 
// Constructors
// 

XglNuMonotone::XglNuMonotone ()
   : start_vertex (NULL), end_vertex (NULL)
{
}


XglNuMonotone::XglNuMonotone (XglNuVertex *start_vertex1, 
                    XglNuVertex *end_vertex1,
		    Xgl_nu_trim_state v_state1,
                    XglNuPatch *patch1)
   : start_vertex (start_vertex1), end_vertex (end_vertex1),
     patch (patch1), v_state (v_state1)
{

   // Set the vertices to point to monotone
   start_vertex->set_monotone (this);
   end_vertex->set_monotone (this);
}


XglNuMonotone::~XglNuMonotone ()
{
}


// 
// Inquire some characteristics to detect degenerate Vregions
// 

void
XglNuMonotone::inq_degenerate (Xgl_boolean& is_zero_height,
			  Xgl_boolean& is_degenerate,
			  Xgl_boolean& is_one_line)
{

   Xgl_pt_f2d& start_pt = start_vertex->inq_seg()->inq_pt();
   Xgl_pt_f2d& end_pt = end_vertex->inq_seg()->inq_pt();

   is_zero_height = XGL_IS_EQUAL (start_pt.y, end_pt.y);

   is_degenerate = is_zero_height && XGL_IS_EQUAL (start_pt.x, end_pt.x);
   
   // Provided by derived class
   is_one_line = is_degenerate || inq_is_one_line();
   
}




// 
// Border Monotone
// 


// 
// Constructors
// 

XglNuMonotoneBor::XglNuMonotoneBor (XglNuVertex *top_vertex,
				    XglNuVertex *bot_vertex,
				    XglNuPatch *patch, 
				    Xgl_nu_border_tp side1)

   : XglNuMonotone ((side1 == XGL_NU_LEFT) ? top_vertex : bot_vertex,
		    (side1 == XGL_NU_LEFT) ? bot_vertex : top_vertex,
		    (side1 == XGL_NU_LEFT) ?
		       XGL_NU_STATE_DEC : XGL_NU_STATE_INC,
		    patch),
     side (side1)	     
{   	     
}


XglNuMonotoneBor::~XglNuMonotoneBor ()
{
}



//
// Some trivial inquiries
//
Xgl_boolean
XglNuMonotoneBor::inq_is_one_line ()
{
   return TRUE;
}

Xgl_boolean
XglNuMonotoneBor::is_border ()
{
   return TRUE;
}



// 
// Is the monotone to-the-left or intersects or to-the-right of U line?
// Return -1, 0, 1 respectively

int
XglNuMonotoneBor::compare_u (float u_line)
{
   float u_border = start_vertex->inq_seg()->inq_u();

   if (XGL_IS_LESSER (u_border, u_line))
       return -1;
   else if (XGL_IS_GREATER (u_border, u_line))
       return +1;
   else
       return 0;
}


//
// Split a border monotone at a V value. Since we know it is a
// vertical line, no computation is required for the intersection
//

XglNuVertex *
XglNuMonotoneBor::split_v (XglNuVertex *vertex,
			 XglNuMonotone *& upper, 
			 XglNuMonotone *& lower)
{

   
   // Set the intersection point. Don't have to compute
   // Make sure point lies within the V range of the monotone. Otherwise,
   // FP problems may result
   Xgl_pt_f2d pt;
   pt.x = start_vertex->inq_seg()->inq_u();
   pt.y = vertex->inq_seg()->inq_v();

   float start_v = start_vertex->inq_seg()->inq_v();
   float end_v = end_vertex->inq_seg()->inq_v();
   if (v_state == XGL_NU_STATE_DEC)
       XGL_CLAMP_RANGE (pt.y, pt.y, end_v, start_v);
   else
       XGL_CLAMP_RANGE (pt.y, pt.y, start_v, end_v);

   
   // The start and end vertices should now point to the new monotones

   start_vertex->unset_monotone (this);
   end_vertex->unset_monotone (this);


   // Create a new vertex at the intersection and create two new monotones
   // above and below

   XglNuVertex *new_vertex = new XglNuVertex (pt);

   if (v_state == XGL_NU_STATE_DEC) {

      upper = new XglNuMonotoneBor (start_vertex, new_vertex, patch, side);
      lower = new XglNuMonotoneBor (new_vertex, end_vertex, patch, side);
    }
    else {
   
      upper = new XglNuMonotoneBor (end_vertex, new_vertex, patch, side);
      lower = new XglNuMonotoneBor (new_vertex, start_vertex, patch, side);
   }


   return new_vertex;
         
} // split_v






// 
// TrimMonotone
// 

XglNuMonotoneTrim::XglNuMonotoneTrim (Xgl_nu_trim_segment_ptr *segments1,
				                         // contiguous array
				      int start_seg_ix1, // indexes into
				      int end_seg_ix1,   //  array of segs
				      XglNuVertex *start_vertex1,// start, end
				      XglNuVertex *end_vertex1,  //  vertices
				      XglNuPatch *patch1)        // Patch

   : XglNuMonotone (start_vertex1, end_vertex1,
	       start_vertex1->inq_seg()->inq_v_state(),
	       patch1)
{

   // Store a pointer to the start of segment array, and # segments
   
   if (start_seg_ix1 > end_seg_ix1) {
      segments = NULL;
      num_segments = 0;
   }
   else {

      segments = segments1 + start_seg_ix1;
      num_segments = end_seg_ix1 - start_seg_ix1 + 1;
   }

}


XglNuMonotoneTrim::~XglNuMonotoneTrim ()
{
}


Xgl_boolean
XglNuMonotoneTrim::is_border()
{
   return FALSE;
}


// 
// Does side consist of ONE linear segment?
// 

Xgl_boolean
XglNuMonotoneTrim::inq_is_one_line()
{
   return (num_segments == 0 && start_vertex->inq_seg()->is_linear());
}



// 
// Is the monotone to-the-left or intersects or to-the-right of U line?
// Return -1, 0, 1 respectively
//

int
XglNuMonotoneTrim::compare_u (float u_line)
{
   float start_u = start_vertex->inq_seg()->inq_u();
   float end_u = end_vertex->inq_seg()->inq_u();
   
   float u_min = XGL_MIN (start_u, end_u);
   float u_max = XGL_MAX (start_u, end_u);

   if (XGL_IS_LESSER (u_max, u_line))
       return -1;
   else if (XGL_IS_GREATER (u_min, u_line))
       return +1;
   else
       return 0;
	    
}



//
// Function: Split a Linear monotone at a V line given by a vertex
//

XglNuVertex *
XglNuMonotoneTrim::split_v (XglNuVertex *vertex,
                       XglNuMonotone *& upper, XglNuMonotone *& lower)

{

   // Cast a V line from the vertex. Adjust V line so that it lies within
   // the monotone (otherwise, FP problems may result)

   Xgl_pt_f2d v_pt = vertex->inq_seg()->inq_pt();

   float start_v = start_vertex->inq_seg()->inq_v();
   float end_v = end_vertex->inq_seg()->inq_v();
   if (v_state == XGL_NU_STATE_DEC)
       XGL_CLAMP_RANGE (v_pt.y, v_pt.y, end_v, start_v);
   else
       XGL_CLAMP_RANGE (v_pt.y, v_pt.y, start_v, end_v);

   
   // Find the index of the segment that is intersected by the V line
   // and the resulting intersection segment

   Xgl_nu_trim_segment_ptr *xsect_seg;
   int seg_ix = find_xsect_seg_v (v_pt.y, xsect_seg);

   XglNuSegTrim *sub_seg1, *sub_seg2;
   if (! (*xsect_seg)->split_v (v_pt, sub_seg1, sub_seg2)) {
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuMonotoneTrim::split_v",
		     "V line out of range");
       return NULL;
    }


   // Create a new vertex at the intersection point
   XglNuVertex *new_vertex = new XglNuVertex (sub_seg2);

   // Replace whole intersected segment by first sub-segment
   DELETE (*xsect_seg);
   (*xsect_seg) = sub_seg1;

	   
   // Split the montone at this vertex, by splitting the contiguous
   // array into two and inserting the vertex in between

   start_vertex->unset_monotone (this);
   end_vertex->unset_monotone (this);

   XglNuMonotone *monotone1 = new XglNuMonotoneTrim (segments,
						     0, seg_ix,
						     start_vertex, new_vertex,
						     patch);

   XglNuMonotone *monotone2 = new XglNuMonotoneTrim (segments,
						     seg_ix+1, num_segments-1,
						     new_vertex, end_vertex,
						     patch);


   if (v_state == XGL_NU_STATE_INC) {
      lower = monotone1;
      upper = monotone2;
   }
   else {
      upper = monotone1;
      lower = monotone2;
   }


   return new_vertex;   

} // split_v   






//
// For a linear monotone, use Bsearch to find which trimming segment
// a V line intersects
//

int
XglNuMonotoneTrim::find_xsect_seg_v (float v_line,
				     Xgl_nu_trim_segment_ptr *& xsect_seg )
{

   // Set up a key XglNuSegLin to search for

   XglNuSegLin key;
   Xgl_pt_f2d pt;
   pt.x = 0.;
   pt.y = v_line;
   key.create (pt, XGL_NU_EDGE_INTERNAL,
	       XGL_NU_STATE_SAME, start_vertex->inq_seg()->inq_v_state());
   Xgl_nu_trim_segment_ptr key_ptr = &key;
   

   // Use binary search to find a line segment in the array,
   //  which it intersects
   
   xsect_seg = (Xgl_nu_trim_segment_ptr *)
      XgliNuBsearchRange ((void *) &key_ptr, (void *) segments,
                      num_segments, sizeof (Xgl_nu_trim_segment_ptr),
		      XglNuSegTrim::ptr_compare_v);


   // If it doesn't intersect any segment in the array, it is assumed to 
   // intersect the start segment

   int seg_ix;

   if (xsect_seg == NULL) {
      xsect_seg = start_vertex->inq_seg_ptr();
      seg_ix = -1;
   }
   else
      seg_ix = (int) (xsect_seg - segments);


  return seg_ix;


} // find_xsect_v




// 
// List of monotones
// 

ITEMLIST_VIRTUAL_FUNCTIONS (XglNuMonotoneList, XglNuMonotone);	  
		   

   
   
   
