/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVSideLin.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVSideLin.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Sun Jan 12 15:32:49 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  6 11:16:29 1992 by Srikanth Subramaniam
 *
 * Implementation of LinTVregionSide
 *
 ************************************************************************/

// includes
#include <new.h>
#include "ArrTp.h"
#include "NuTVSideLin.h"
#include "NuSegLin.h"
#include "NuRowEnd.h"
#include "NuBsearch.h"


// 
// constructors
// 

XglNuTVSideLin::XglNuTVSideLin ()
   : num_lin_segments (0), lin_segments (NULL)
{
}


XglNuTVSideLin::XglNuTVSideLin (int num_trim_segments,
				  Xgl_nu_trim_segment_ptr *trim_segments,
				  Xgl_nu_tv_side_tp type)
  : XglNuTVSideTrim (num_trim_segments, trim_segments, type),
    num_lin_segments (0), lin_segments (NULL)
{
}


XglNuTVSideLin::XglNuTVSideLin (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt,
				Xgl_nu_tv_side_tp type,
				Xgl_nu_edge_flag edge_flag
				   /*= XGL_NU_EDGE_INTERNAL*/)
   : XglNuTVSideTrim (bot_pt, top_pt, type, edge_flag),
     num_lin_segments (0), lin_segments (NULL)
{
}


XglNuTVSideLin::XglNuTVSideLin (const XglNuTVSideLin& other)
   : XglNuTVSideTrim (other), lin_segments (NULL), num_lin_segments (0)
{
}
   
XglNuTVSide *
XglNuTVSideLin::new_copy ()
{
   return new XglNuTVSideLin (*this);
}
   
XglNuTVSide *
XglNuTVSideLin::new_instance (int num_trim_segments,
			      Xgl_nu_trim_segment_ptr *trim_segments,
			      Xgl_nu_tv_side_tp type)
{
   return new XglNuTVSideLin (num_trim_segments, trim_segments, type);
}

XglNuTVSideLin::~XglNuTVSideLin ()
{
}

//
// Inquire segments
//

void
XglNuTVSideLin::inq_segments (int& num_segments, XglNuSegLin *& segments)
{
   num_segments = num_lin_segments;
   segments = lin_segments;
}



// 
// Tessellate the array of TrimSegments (which may be linear/Bezier) into a
// contiguous array of LinSegments, that is used for Traversal Phase II
// The Bezier curves are tessellated according to a step size dependent on
// the patch step size

void
XglNuTVSideLin::tessellate (XglNuSegLinArr *lin_segment_array,
			    XglNuPatch *patch,
			    Xgl_boolean do_eval_in_lc)
{
   // First get the number of LinSegments to be generated from all the
   // TrimSegments (Bezier/linear). Allocate a suitable temp array for
   // the LinSegments
   
   num_lin_segments = 0;
   STATIC_ARRAY (XglIntArr, nsteps_array);
   nsteps_array.set_dim (num_trim_segments);

   FOR_ARRAY1 (nsteps_array, i) {

       nsteps_array() = trim_segments[i]->get_nsteps (patch);
       num_lin_segments += nsteps_array();
    } END_FOR_ARRAY

   lin_segment_array->set_dim (num_lin_segments);
   lin_segments = & lin_segment_array->first_elem();


   // Tessellate each XglNuSegTrim into LinSegs and put these LinSegs
   // into the contiguous array

   XglNuSegLin *curr_lin_segment = lin_segments;
   FOR_ARRAY1 (nsteps_array, i) {

      // If this is a sub-patch, the segment might not have a valid MC
      // evaluation, bcos it was created during traversal
      
      Xgl_boolean do_eval_from_mc = TRUE;
      if (! mc_eval_flag && (i == 0 || i == num_trim_segments-1))
	     do_eval_from_mc = FALSE;

      trim_segments[i]->tessellate (patch, nsteps_array(),
				    do_eval_from_mc, do_eval_in_lc,
				    curr_lin_segment);

   } END_FOR_ARRAY
   
   
}




//
// Phase II: 
// Intersect with a V iso-line, given previous intersection.
// Start from segment involved in previous intersection. Go up segments until
// you reach the intersecting segment. Find intersection point
//

void
XglNuTVSideLin::xsect (float v_line,
		       XglNuRowEnd *row_end,
		       XglNuRowEnd *old_row_end,
		       Xgl_boolean is_top_line)

{

   XglNuSegLin *curr_seg;


   // Bottom line. Take evaluated point from bottommost segment
   if (old_row_end == NULL) {
      row_end->seg = lin_segments;
      row_end->pt = lin_segments->inq_out_pt();
      row_end->do_eval = FALSE;
   }

   // Top line. Take evaluated point from topmost segment. Set
   // intersecting segment to last-but-one segment

   else if (is_top_line) {
      row_end->seg = lin_segments + num_lin_segments - 2;
      row_end->pt = (lin_segments + num_lin_segments - 1)->inq_out_pt();
      row_end->do_eval = FALSE;
   }

   // Intermediate line.
   // Get the segment that intersects with the V line. Start with the
   // segment that intersected previous V line. If the V line passes thru
   // the point of next segment, it is assumed to intersect this segment
   
   else {

      for (curr_seg = old_row_end->seg;
	   curr_seg < lin_segments + num_lin_segments - 1; curr_seg++) 
	  
	  if (XGL_IS_GREATER_EQUAL ((curr_seg+1)->inq_v(), v_line))
	  break;

      if (curr_seg == lin_segments + num_lin_segments - 1)
	  ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
			"XglNuTVSideLin::xsect",
			"v_line out of range of side");

      // Given the intersecting segment,
      // compute intersection with segment and set the row end

      float u = curr_seg->find_xsect_v (v_line);
      
      row_end->pt.set_param (u, v_line);
      row_end->seg = curr_seg;
      row_end->do_eval = TRUE;
   }


   
} // xsect

      


