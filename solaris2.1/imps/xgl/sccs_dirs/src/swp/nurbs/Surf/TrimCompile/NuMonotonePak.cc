/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuMonotonePak.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuMonotonePak.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:24:01 1992 by Srikanth Subramaniam
 * Last Modified: Thu May 28 17:22:39 1992 by Srikanth Subramaniam
 *
 * Packaging XglNuMonotoneBor and XglNuMonotoneTrim into one of three derived
 * classes of XglNuTVSide, which is a traversal-time class
 *
 ************************************************************************/

// Includes
#include <new.h>
#include "NuMonotone.h"
#include "NuVertex.h"
#include "NuSegTrim.h"
#include "NuParamPatch.h"
#include "NuTVSideBor.h"
#include "NuTVSideLin.h"



// XglNuMonotoneBor:
// Create a side of a traversal Vregion. This is a packed version
// of the monotone that is used during traversal
//

XglNuTVSide *
XglNuMonotoneBor::create_tvregion_side ()

{
   // Transform points to "local coordinates" of patch
   Xgl_pt_f2d start_pt, end_pt;
   patch->param->xform_local (start_vertex->inq_seg()->inq_pt(),
			      start_pt);
   patch->param->xform_local (end_vertex->inq_seg()->inq_pt(),
			      end_pt);


   return (v_state == XGL_NU_STATE_INC) ?
       new XglNuTVSideBor (start_pt, end_pt) :
       new XglNuTVSideBor (end_pt, start_pt);
}




// 
// Craete a XglNuTVSide out of a TrimMonotone.
// If all segments are linear, then directly create an array of LinSegments.
// Else create an array of pointers to TrimSegments (which may be Lin/Bezier).
// In Phase I, these TrimSegments are tessellated into an array of
// LinSegments.
// Either way, Phase II will receive an array of LinSegments.
//

XglNuTVSide *
XglNuMonotoneTrim::create_tvregion_side ()

{
   
   int num_segs = num_segments + 2;
   Xgl_nu_trim_segment_ptr *segs = new Xgl_nu_trim_segment_ptr [num_segs];

   // If the monotone is increasing in V, then copy monotone as such
   // Copy the start vertex, the segments in between and the end vertex

   float umin, vmin, urange, vrange;
   patch->param->inq_xform (umin, vmin, urange, vrange);
   
   Xgl_nu_trim_segment_ptr *curr_seg = segs;
   
   if (v_state == XGL_NU_STATE_INC) {

      *curr_seg++ =
	  start_vertex->inq_seg()->new_xform_param (XGL_NU_STATE_INC,
						    umin, vmin,
						    urange, vrange, NULL);
      for (int i=0; i < num_segments; i++)
	  *curr_seg++ =
	  segments[i]->new_xform_param (XGL_NU_STATE_INC, umin, vmin,
					urange, vrange, NULL);
      *curr_seg =
	  end_vertex->inq_seg()->new_xform_param
	     (XGL_NU_STATE_INC, umin, vmin, urange, vrange, NULL, TRUE);

   } // inc V


   else {   // If the monotone is XGL_NU_STATE_DEC, reverse the points

      XglNuSegTrim *mono_seg = (num_segments == 0) ?
	  start_vertex->inq_seg() : segments[num_segments-1];
      
      *curr_seg++ = mono_seg->new_xform_param (XGL_NU_STATE_DEC,
					       umin, vmin, urange, vrange,
					       end_vertex->inq_seg());

      if (num_segments > 0) {

         for (int i=num_segments-1; i > 0; i--)
	     *curr_seg++ =
	        segments[i-1]->new_xform_param (XGL_NU_STATE_DEC,
						umin, vmin, urange, vrange,
						segments[i]);

         *curr_seg++ = start_vertex->inq_seg()->new_xform_param 
	     (XGL_NU_STATE_DEC, umin, vmin, urange, vrange, segments[0]);
      }


      *curr_seg = start_vertex->inq_seg()->new_xform_param
	  (XGL_NU_STATE_DEC, umin, vmin, urange, vrange,
	   start_vertex->inq_seg(), TRUE);

   } // dec V



   // Set the U state for the TVregion side

   Xgl_nu_trim_state u_state = segs[0]->inq_u_state();

#ifdef XGL_DBG_NURBS   
   // Check that all U states are the same

   for (int i = 1; i < num_segs-1; i++) {

      if (segs[i]->inq_u_state() != u_state)
	  ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
			"XglNuMonotone::create_tvregion_side"
			"U states are not same for all segments");
   }
#endif XGL_DBG_NURBS
   
   Xgl_nu_tv_side_tp side_type = (u_state == XGL_NU_STATE_DEC) ?
       XGL_NU_SIDE_DEC : XGL_NU_SIDE_INC;
   
   
   // Create a new Bezier traversal XglNuVregion side
   return new XglNuTVSideLin (num_segs, segs, side_type);

}
   




