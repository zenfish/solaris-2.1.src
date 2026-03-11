/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPaStit.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPaStit.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jan 14 15:33:18 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 11:37:33 1992 by Srikanth Subramaniam
 *
 * Compiling stitching points, given the list of TVregions.
 *
 * The compiled stitching info consists of:
 * (a) Types for the patch borders (COMPLETE, TRIMMED, EMPTY)
 * (b) bottom trim intersection points (sorted)
 * (c) left and right trim intersection points & Q points (sorted)
 *
 * These stitching points are later used in Phase I for generating the
 * stitching strip
 *
 ************************************************************************/

// includes
#include "NuTrimPatch.h"
#include "NuParamPatch.h"
#include "NuTVList.h"
#include "NuStitch.h"
#include "NuStitchArr.h"
#include "NuTVregion.h"
#include "NuTVSide.h"
#include "NuTVBase.h"
#include "ArrTp.h"



// 
// Compile stitching info: border types and stitching points
// 
void
XglNuTrimPatch::compile_stitching ()
{
   
   // Get stitching points, and border type for the LEFT, RIGHT and
   // BOTTOM boundaries by looking at the TVregions
   
   Xgl_nu_patch_tp *border_tp = parent->param->get_border_types ();

   XglNuStitchHoriArr *bot_stitching_pts;
   XglNuStitchVertArr *left_stitching_pts, *right_stitching_pts;
   parent->param->inq_stitch()->get_stitching_pts (bot_stitching_pts,
						   left_stitching_pts,
						   right_stitching_pts);
   

   compile_vert_stitching (XGL_NU_LEFT, border_tp[XGL_NU_LEFT],
			   *left_stitching_pts);
   compile_vert_stitching (XGL_NU_RIGHT, border_tp[XGL_NU_RIGHT],
			   *right_stitching_pts);

   compile_hori_stitching (XGL_NU_BOTTOM, border_tp[XGL_NU_BOTTOM],
			   *bot_stitching_pts);

   // For TOP, get only a border type (stitching is handled by adjacent
   // strip)
   XglNuStitchHoriArr top_stitching_pts;
   compile_hori_stitching (XGL_NU_TOP, border_tp[XGL_NU_TOP],
			   top_stitching_pts, TRUE);
   
}



//
// Compile stitching info in case of subdivision.  This routine is called
// only for the subpatches that are not subdivided further.  First,
// construct Q points on all 4 boundaries, then build stitching points
// using the step size
//

void
XglNuTrimPatch::compile_stitching_subdiv (int u_nsteps, int v_nsteps)
{
   XglNuStitchVertArr left_qpts, right_qpts;
   XglNuStitchHoriArr bottom_qpts, top_qpts;
   Xgl_nu_patch_tp left_bor, right_bor, bottom_bor, top_bor;

   // Get the Q points
   compile_vert_stitching (XGL_NU_LEFT, left_bor, left_qpts);
   compile_vert_stitching (XGL_NU_RIGHT, right_bor, right_qpts);
   compile_hori_stitching (XGL_NU_BOTTOM, bottom_bor, bottom_qpts);
   compile_hori_stitching (XGL_NU_TOP, top_bor, top_qpts);

   // Now construct the stitching points on all boundaries
   XglNuStitch *stitch = parent->param->inq_stitch();
   XglNuStickyLines *sticky = parent->param->inq_sticky();

   XglNuStitchVertArr *left_pts = stitch->inq_left_pts();
   XglNuStitchVertArr *right_pts = stitch->inq_right_pts();
   XglNuStitchHoriArr *bottom_pts = stitch->inq_bottom_pts();
   XglNuStitchHoriArr *top_pts = stitch->inq_top_pts();

   stitch->build_vert_stitching (&left_qpts, left_bor,
				 sticky, v_nsteps, left_pts);
   stitch->build_vert_stitching (&right_qpts, right_bor,
				 sticky, v_nsteps, right_pts);
   stitch->build_hori_stitching (&bottom_qpts, bottom_bor,
				 sticky, u_nsteps, bottom_pts);
   stitch->build_hori_stitching (&top_qpts, top_bor,
				 sticky, u_nsteps, top_pts);
}





// 
// Compile Stitching points on a vertical (LEFT/RIGHT) patch border by
// looking at the TVregions
//

void
XglNuTrimPatch::compile_vert_stitching (Xgl_nu_border_tp side,
				   Xgl_nu_patch_tp& border_tp,
				   XglNuStitchVertArr& stitching_pts)
{

   border_tp = XGL_NU_EMPTY;
   
   STATIC_ARRAY (XglFloatArr, border_pts);
   border_pts.set_dim (2 * tvregion_list->inq_size());

   
   // Look at every TVregion that has one of its sides on the given border
   // Simply put the bottom and top point of each border side in the
   // border_pts array
   
   int num_pts = 0;
   FOR_ITEMLIST ((*tvregion_list)) {
      XglNuTVregion *tvregion = (*tvregion_list)();

      XglNuTVSide *border_side, *other_side;
      if (side == XGL_NU_LEFT)
	  tvregion->inq_sides (border_side, other_side);
      else
	  tvregion->inq_sides (other_side, border_side);
      
      if (border_side->is_border()) {

	 float bot_v, top_v;
	 border_side->inq_v_limits (bot_v, top_v);

	 if (! XGL_IS_EQUAL (bot_v, top_v)) {

	    border_pts(num_pts++) = bot_v;
	    border_pts(num_pts++) = top_v;
	 }
      }
      
      
   } END_FOR_ITEMLIST // for each TVregion


   // Sort the array of floats.
   border_pts.set_dim (num_pts);
   border_pts.sort ();

   
   // Create stitching points, labelling single iso-values as STITCH_C,
   // and merging adjacent duplicate iso-values and labelling as STITCH_Q

   stitching_pts.set_dim (num_pts);
   stitching_pts.set_has_q_pts (FALSE);
   
   int num = 0;
   int i = 0;
   while (i < border_pts.inq_dim()) {

      stitching_pts(num).val = border_pts(i);
      stitching_pts(num++).type = XGL_NU_STITCH_C;
      i++;
      
      while (i < border_pts.inq_dim()-1) {

	 if (XGL_IS_EQUAL (border_pts(i), border_pts(i+1))) {
	    stitching_pts(num).val = border_pts(i);
	    stitching_pts(num++).type = XGL_NU_STITCH_Q;
	    stitching_pts.set_has_q_pts (TRUE);
	    i += 2;
	 }
	 else
	     break;
      }

      stitching_pts(num).val = border_pts(i);
      stitching_pts(num++).type = XGL_NU_STITCH_C;
      i++;
   }

   stitching_pts.set_dim (num);


   // Set the border type to EMPTY, or TRIMMED
   
   if (stitching_pts.inq_dim() == 0)
       border_tp = XGL_NU_EMPTY;

   else
       border_tp = XGL_NU_TRIMMED;
   
   
   
} // compile_vert_stitching








// 
// Compile stitching for horizontal border (TOP/BOTTOM) by looking at 
// Vregions. One option is to compute only a border type
//

void
XglNuTrimPatch::compile_hori_stitching (Xgl_nu_border_tp side,
					Xgl_nu_patch_tp& border_tp,
					XglNuStitchHoriArr& stitching_pts,
					Xgl_boolean do_border_tp_only
					  /* = FALSE */)
				   
{
   
   border_tp = XGL_NU_EMPTY;
   
   STATIC_ARRAY (XglFloatArr, border_pts);
   border_pts.set_dim (2 * tvregion_list->inq_size());

   // Look at every TVregion that starts or ends at TOP or BOTTOM resp.

   int num_pts = 0;
   FOR_ITEMLIST ((*tvregion_list)) {

      XglNuTVregion *tvregion = (*tvregion_list)();

      // Get the bottom and top points of either side of TVregion
      
      XglNuTVSide *left_side, *right_side;
      tvregion->inq_sides (left_side, right_side);
      XglNuTVBase *bot_base, *top_base;
      tvregion->inq_bases (bot_base, top_base);

      Xgl_pt_f2d left_bot_pt, left_top_pt;
      Xgl_pt_f2d right_bot_pt, right_top_pt;
      left_side->inq_limits (left_bot_pt, left_top_pt);
      right_side->inq_limits (right_bot_pt, right_top_pt);


      // See if TVregion touches given border (TOP/BOTTOM). In case TVregion 
      // is a result of Vregion splitting, ensure that it is on patch border
      
      if (side == XGL_NU_BOTTOM && bot_base->is_border()) {

	 if (bot_base->inq_type() == XGL_NU_BASE_COMPLETE_BORDER) {
	    
	     border_tp = XGL_NU_COMPLETE;
	     if (do_border_tp_only) return;
	  }

	 else if ((bot_base->inq_type() == XGL_NU_BASE_TRIMMED_BORDER) ||
		  (bot_base->inq_type() == XGL_NU_BASE_SPLIT_BORDER &&
		   XGL_IS_EQUAL (left_bot_pt.y, 0.))) {

	    border_tp = XGL_NU_TRIMMED;
	    if (do_border_tp_only) return;
	    
	    border_pts(num_pts++) = left_bot_pt.x;
	    border_pts(num_pts++) = right_bot_pt.x;
	 }

      }

      else if (side == XGL_NU_TOP && top_base->is_border()) {

	 if (top_base->inq_type() == XGL_NU_BASE_COMPLETE_BORDER) {

	     border_tp = XGL_NU_COMPLETE;
	     if (do_border_tp_only) return;
	  }

	 else if ((top_base->inq_type() == XGL_NU_BASE_TRIMMED_BORDER) ||
		  (top_base->inq_type() == XGL_NU_BASE_SPLIT_BORDER &&
		   XGL_IS_EQUAL (left_top_pt.y, 1.))) {

	    border_tp = XGL_NU_TRIMMED;
	    if (do_border_tp_only) return;
	    
	    border_pts(num_pts++) = left_top_pt.x;
	    border_pts(num_pts++) = right_top_pt.x;
	 }
	 
      }


   } END_FOR_ITEMLIST // for every TVregion


   
   // Set the array of stitching points (all are STITCH_C)

   if (border_tp == XGL_NU_TRIMMED) {

       border_pts.set_dim (num_pts);
       border_pts.sort ();
       
       stitching_pts.set_dim (num_pts);

       border_pts.goto_first();
       FOR_ARRAY (stitching_pts) {

	  stitching_pts().val = border_pts();
	  stitching_pts().type = XGL_NU_STITCH_C;

	  border_pts.goto_next();
       } END_FOR_ARRAY
       
    } // XGL_NU_TRIMMED

   else if (border_tp == XGL_NU_COMPLETE)
       stitching_pts.reset();

   
} // compile_hori_stitching
