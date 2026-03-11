/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVSideTrim.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVSideTrim.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Mar  5 12:12:22 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  6 11:16:33 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuTvSideTrim
 *
 ************************************************************************/


// includes
#include "NuTVSideTrim.h"
#include "NuSegLin.h"
#include "NuCtrlPatch.h"
#include "NuBsearch.h"



// 
// Constructors
// 

XglNuTVSideTrim::XglNuTVSideTrim ()
  : num_trim_segments (0), trim_segments (NULL),
    zero_height_flag (FALSE),
    is_border_flag (FALSE),
    mc_eval_flag (FALSE)
{
}


XglNuTVSideTrim::XglNuTVSideTrim (int num_trim_segments1,
				  Xgl_nu_trim_segment_ptr *trim_segments1,
				  Xgl_nu_tv_side_tp type1)
  : XglNuTVSide (type1),
    num_trim_segments (num_trim_segments1),
    trim_segments (trim_segments1),
    is_border_flag (FALSE),
    mc_eval_flag (FALSE)
{
   float bot_v, top_v;
   inq_v_limits (bot_v, top_v);
   zero_height_flag = XGL_IS_EQUAL (bot_v, top_v);
}



XglNuTVSideTrim::XglNuTVSideTrim (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt,
				  Xgl_nu_tv_side_tp type1,
				  Xgl_nu_edge_flag edge_flag
				    /*= XGL_NU_EDGE_INTERNAL*/)
   : XglNuTVSide (type1),
     trim_segments (NULL),
     mc_eval_flag (FALSE)				  
				  
{
   num_trim_segments = 2;
   trim_segments = new Xgl_nu_trim_segment_ptr [2];

   trim_segments[0] = new XglNuSegLin (bot_pt, top_pt, edge_flag);
   trim_segments[1] = new XglNuSegLin (top_pt);

   // It lies on border if U value is 0 or 1 or .5 (the last one occurs
   // when a patch is subdivided. Assume that U is not .5 for degeneracy
   // isolation.
   
   is_border_flag = XGL_IS_EQUAL (bot_pt.x, top_pt.x) &&
       (XGL_IS_EQUAL (bot_pt.x, 0.) ||
	XGL_IS_EQUAL (bot_pt.x, 1.) ||
	XGL_IS_EQUAL (bot_pt.x, .5));
   
   zero_height_flag = XGL_IS_EQUAL (bot_pt.y, top_pt.y);
}



XglNuTVSideTrim::XglNuTVSideTrim (const XglNuTVSideTrim& other)
   : XglNuTVSide (other),
     zero_height_flag (other.zero_height_flag),
     is_border_flag (other.is_border_flag),
     mc_eval_flag (other.mc_eval_flag),
     num_trim_segments (other.num_trim_segments),
     trim_segments (NULL)
{
   trim_segments = new Xgl_nu_trim_segment_ptr [num_trim_segments];

   for (int i=0; i < num_trim_segments; i++)
       trim_segments[i] = other.trim_segments[i]->new_copy();
}


XglNuTVSideTrim::~XglNuTVSideTrim ()
{
   DELETE_ARRAY (trim_segments);
}


//
// Is it a border?
//
Xgl_boolean
XglNuTVSideTrim::is_border ()
{
   return is_border_flag;
}


// 
// Inquire limits
// 


// 
// Inquire whether the side is "complete". A side is said to be complete
// if it has one linear segment spanning the whole border.
// This function is called to see if a patch
// can be made untrimmed when all trimming lies all along the boundary
//

Xgl_boolean
XglNuTVSideTrim::is_complete (Xgl_nu_edge_flag& edge_flag)
{
   
   edge_flag = trim_segments[0]->inq_edge_flag();

   Xgl_boolean it_is_complete = FALSE;

   if (num_trim_segments == 2 &&
       trim_segments[0]->is_linear()) {

      Xgl_pt_f2d bot_pt, top_pt;
      inq_limits (bot_pt, top_pt);

      if (XGL_IS_EQUAL (bot_pt.x, top_pt.x) &&
	  (XGL_IS_EQUAL (bot_pt.x, 0.) ||
	   XGL_IS_EQUAL (bot_pt.x, 1.)))
	  
	  it_is_complete = (XGL_IS_EQUAL (bot_pt.y, 0.) &&
			    XGL_IS_EQUAL (top_pt.y, 1.));
   }

   return it_is_complete;
   
} // is_complete




void
XglNuTVSideTrim::inq_limits (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt)
{
   bot_pt = trim_segments[0]->inq_pt();
   top_pt = trim_segments[num_trim_segments-1]->inq_pt();
}

void
XglNuTVSideTrim::inq_v_limits (float& bot_v, float& top_v)
{
   bot_v = trim_segments[0]->inq_v();
   top_v = trim_segments[num_trim_segments-1]->inq_v();
}   



// Inquire whether TVregionSide is to left, intersects, or is
// to the right of isoline. Return -1, 0, 1 respectively.
// If iso-line passes thru end-points, "push it out" of the side.

int
XglNuTVSideTrim::compare_u (float u_line)
{

   float u_min, u_max;
   if (type == XGL_NU_SIDE_INC) {
      u_min = trim_segments[0]->inq_u();
      u_max = trim_segments[num_trim_segments-1]->inq_u();
   }
   else {
      u_max = trim_segments[0]->inq_u();
      u_min = trim_segments[num_trim_segments-1]->inq_u();
   }

   
   if (XGL_IS_LESSER_EQUAL (u_max, u_line))
       return -1;
   else if (XGL_IS_GREATER_EQUAL (u_min, u_line))
       return 1;
   else
       return 0;
   
}


// Inquire whether TVregionSide is below, intersects, or is
// above the isoline. Return -1, 0, 1 respectively.
// If iso-line passes thru bottom point, assume it intersects
// If iso-line passes thru top point, assume it is above
//

int
XglNuTVSideTrim::compare_v (float v_line)
{
   if (XGL_IS_LESSER (trim_segments[num_trim_segments-1]->inq_v(), v_line))
       return -1;
   else if (XGL_IS_GREATER_EQUAL (trim_segments[0]->inq_v(), v_line))
       return 1;
   else
       return 0;
}





// 
// Split along a U or V iso-line. Use binary search to locate the
// intersecting segment, and intersect.
//


Xgl_boolean
XglNuTVSideTrim::split_u (float u_line,
			  XglNuTVSide *& bot_side,
			  XglNuTVSide *& top_side,
			  Xgl_pt_f2d& xsect_pt)
{
   // Set up the key XglNuSegLin to search for
   XglNuSegLin key;
   Xgl_pt_f2d pt;
   pt.x = u_line;
   pt.y = 0.;
   key.create (pt, XGL_NU_EDGE_INTERNAL,
               trim_segments[0]->inq_u_state(), XGL_NU_STATE_SAME);
   Xgl_nu_trim_segment_ptr key_ptr = &key;
   
   Xgl_nu_trim_segment_ptr *xsect_seg = (Xgl_nu_trim_segment_ptr *)
       XgliNuBsearchRange ((char *) &key_ptr, (char *) trim_segments,
			   num_trim_segments-1,
			   sizeof (Xgl_nu_trim_segment_ptr),
			   XglNuSegTrim::ptr_compare_u);

   if (xsect_seg == NULL) {
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuTVSideTrim::split_u",
		     "u_line out of range");
       return FALSE;
    }

   
   // Subdivide intersecting segment
   // Split segments into two parts at the intersection point

   XglNuSegTrim *sub_seg1, *sub_seg2;
   if ((*xsect_seg)->split_u (u_line, sub_seg1, sub_seg2)) {
      split_segments (xsect_seg, sub_seg1, sub_seg2,
		      bot_side, top_side);

      xsect_pt = sub_seg2->inq_pt();
      return TRUE;
   }
   else
       return FALSE;
   
}



Xgl_boolean
XglNuTVSideTrim::split_v (float v_line,
			  XglNuTVSide *& bot_side,
			  XglNuTVSide *& top_side,
			  Xgl_pt_f2d& xsect_pt)
{
   // Set up the key XglNuSegLin to search for
   XglNuSegLin key;
   Xgl_pt_f2d pt;
   pt.x = 0.;
   pt.y = v_line;
   key.create (pt, XGL_NU_EDGE_INTERNAL,
               XGL_NU_STATE_SAME, trim_segments[0]->inq_v_state());
   Xgl_nu_trim_segment_ptr key_ptr = &key;
   
   
   // Get the intersecting segment using binary search
   
   Xgl_nu_trim_segment_ptr *xsect_seg = (Xgl_nu_trim_segment_ptr *)
       XgliNuBsearchRange ((char *) &key_ptr, (char *) trim_segments,
		      num_trim_segments-1, sizeof (Xgl_nu_trim_segment_ptr),
		      XglNuSegTrim::ptr_compare_v);

   if (xsect_seg == NULL) {
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuTVSideTrim::split_v",
		     "v_line out of range");
       return FALSE;
    }


   // Subdivide intersecting segment
   // Split segments into two parts at the intersection point

   XglNuSegTrim *sub_seg1, *sub_seg2;
   if ((*xsect_seg)->split_v (v_line, sub_seg1, sub_seg2)) {
      split_segments (xsect_seg, sub_seg1, sub_seg2,
		      bot_side, top_side);

      xsect_pt = sub_seg2->inq_pt();
      return TRUE;
   }
   else
       return FALSE;
   
}




// 
// Create two new TrimTVregionSides by splitting the segments at the given
// segment
//

void
XglNuTVSideTrim::split_segments (Xgl_nu_trim_segment_ptr *xsect_seg,
				                           // xsecting seg
				  XglNuSegTrim *sub_seg1,  // split xsect seg 
				  XglNuSegTrim *sub_seg2,
				  XglNuTVSide *& bot_side, // output
				  XglNuTVSide *& top_side) 
{
   int xsect_seg_ix = xsect_seg - trim_segments;

   // Bottom segments go from 0 to the one below the intersecting segment.
   // Then add the two sub-segments. Note that for the last one, we are
   // interested only in the point, not ctrl pts. So create a
   // "do_pt_only" LinSeg
   
   int bot_num_trim_segments = xsect_seg_ix + 2;
   Xgl_nu_trim_segment_ptr *bot_trim_segments =
       new Xgl_nu_trim_segment_ptr [bot_num_trim_segments];

   for (int i=0; i < bot_num_trim_segments-2; i++)
       bot_trim_segments[i] = trim_segments[i]->new_copy();

   bot_trim_segments[bot_num_trim_segments-2] = sub_seg1;
   bot_trim_segments[bot_num_trim_segments-1] =
       new XglNuSegLin (sub_seg2->inq_pt(),
			sub_seg2->inq_edge_flag(),
			sub_seg2->inq_u_state(), sub_seg2->inq_v_state());
   

   bot_side = new_instance (bot_num_trim_segments,
			    bot_trim_segments, type);


   // Top segments start with the top sub-segment, then go from the next
   // segment to the topmost segment.

   int top_num_trim_segments = num_trim_segments - xsect_seg_ix;
   Xgl_nu_trim_segment_ptr *top_trim_segments =
       new Xgl_nu_trim_segment_ptr [top_num_trim_segments];

   top_trim_segments[0] = sub_seg2;

   for (i = 1; i < top_num_trim_segments; i++)
       top_trim_segments[i] = trim_segments[xsect_seg_ix+i]->new_copy();

   top_side = new_instance (top_num_trim_segments,
			    top_trim_segments, type);


   // Set flags
   
   ((XglNuTVSideTrim *)bot_side)->is_border_flag = 
       ((XglNuTVSideTrim *)top_side)->is_border_flag = is_border_flag;  

   ((XglNuTVSideTrim *)bot_side)->mc_eval_flag = FALSE;
   ((XglNuTVSideTrim *)top_side)->mc_eval_flag = FALSE;
   
} // split_segments   






// 
// Evaluate trimming points (and normals in MC)
// 

void
XglNuTVSideTrim::mc_eval (XglNuPatch *patch)
{
   for (int i=0; i < num_trim_segments; i++)
       trim_segments[i]->mc_eval (patch);

   mc_eval_flag = TRUE;
}



//
// Transform the param space points according to subdivision
//

void
XglNuTVSideTrim::xform_subdiv (int u_loc, int v_loc)
{

   // Transform all segments.
   for (int i = 0; i < num_trim_segments; i++) 
       trim_segments[i]->xform_subdiv (u_loc, v_loc);

}


void
XglNuTVSideTrim::tessellate (XglNuSegLinArr *, XglNuPatch *,
			     Xgl_boolean)
{
}




