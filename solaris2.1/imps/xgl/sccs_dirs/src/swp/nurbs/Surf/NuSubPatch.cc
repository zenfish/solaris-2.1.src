/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSubPatch.cc	1.13	92/10/23 SMI"	/* SOURCE	*/

 
/************************************************************************
 *
 * File: NuSubPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jun 25 16:46:43 1992 by Leon Shirman
 * Last Modified: Wed Sep  2 12:29:14 1992 by Leon Shirman
 *
 * Implements the XglNuSubPatch class
 *
 ***********************************************************************/

// includes

#include "NuSubPatch.h"
#include "NuPatch.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuBasisBiBez.h"
#include "NuContext.h"
#include "NuStepSurf.h"
#include "NuStitch.h"
#include "NuTrimPatch.h"
#include "NuDebug.h"

const int XGL_NU_MAX_SUBDIV_LEVEL = 5;



// 
// Constructors: contruct a subPatch, given the parent patch
// 

XglNuSubPatch::XglNuSubPatch (XglNuPatch *parent1, Xgl_boolean top_level1) 
    : botleft (NULL), topleft (NULL), topright (NULL), botright (NULL),
      parent (parent1), top_level (top_level1),
      is_subdiv_flag (FALSE)
{
}


XglNuSubPatch::~XglNuSubPatch ()
{
    DELETE(botleft);
    DELETE(topleft);
    DELETE(topright);
    DELETE(botright);
}



//
// Same as delete, but doesn't deallocate the object itself
// With PatchAlloc, this should just set all 4 subpatch pointers = NULL
//

void
XglNuSubPatch::reset ()
{
    DELETE(botleft);
    DELETE(topleft);
    DELETE(topright);
    DELETE(botright);

    // If the patch is the original top-level patch, recompile stitching
    if (top_level) {
       if (parent->inq_type() == XGL_NU_COMPLETE)
	  parent->param->inq_stitch()->reset();
       else
	  parent->trim->compile_stitching();

       // reset the is_subdiv flag
       set_is_subdiv (FALSE);
    }
}



//
// Create a list of subdivided patches
//

void
XglNuSubPatch::set_subpatches (XglNuPatch *orig, int level)
{
   
    set_is_subdiv (TRUE);

    // This should be handled by PatchAlloc
    botleft = new XglNuPatch (orig);
    topleft = new XglNuPatch (orig);
    topright = new XglNuPatch (orig);
    botright = new XglNuPatch (orig);

    // Subdivide the CtrlPatch
    orig->ctrl->subdivide (botleft->ctrl, topleft->ctrl, 
			   topright->ctrl, botright->ctrl);

    // Subdivide the ParamPatch
    orig->param->subdivide (botleft->param, topleft->param,
			    topright->param, botright->param);
    
    // Subdivide the TrimPatch
    if (orig->trim != NULL)
       orig->trim->subdivide (botleft->trim, topleft->trim,
			      topright->trim, botright->trim);

    // Subdivide the patches
    botleft->subpatches->subdivide (botleft, level);
    topleft->subpatches->subdivide (topleft, level);
    topright->subpatches->subdivide (topright, level);
    botright->subpatches->subdivide (botright, level);

    // Create the stitching strips
    orig->param->inq_stitch()->combine_subdiv_pts (botleft, topleft, 
		topright, botright);
}




// 
// Recursively subdivide a patch
// 

void
XglNuSubPatch::subdivide (XglNuPatch *curpatch, int level)
{
   
   
    if (level == 0) {
	set_subpatches (curpatch, 1);
    }

    else {

	int u_nsteps, v_nsteps;
	Xgl_boolean do_view_clipping = CONTEXT->inq_view_clipping();
	Xgl_boolean do_subdiv = FALSE;
	Xgl_boolean is_rejected = FALSE;
	Xgl_boolean copy_pttype;
	XglNuCtrlPatch *cctrl = curpatch->ctrl;
	XglNuBasisBiBez *lc_ctrl = cctrl->inq_lc_ctrl();
	XglNuBasisBiBez *cc_ctrl = cctrl->inq_cc_ctrl();
	Xgl_nu_gcache_mode gc_mode = CONTEXT->inq_gc_mode();

	// Initialize clip vector
	if (cctrl->inq_cc_transformed())
	   cctrl->init_clipvec (cc_ctrl->inq_dim());
	else
	   cctrl->init_clipvec (lc_ctrl->inq_dim());
	
	if (do_view_clipping && (gc_mode != XGL_NU_GCACHE_STATIC)) {
	   
	   // The control points are already in CC
	   is_rejected = CONTEXT->nurbsview->view_clip_test (
	       cc_ctrl, cctrl->inq_clipvec(), do_view_clipping, do_subdiv);
	}

	// Reset view clipping flag
	if (do_view_clipping)
	   cctrl->set_viewflags
	           (cctrl->inq_viewflags() | XGLI_PROCESS_FLAG_VIEW_CLIP);
	else
	   cctrl->set_viewflags
	           (cctrl->inq_viewflags() & ~XGLI_PROCESS_FLAG_VIEW_CLIP);

	if (is_rejected || (curpatch->inq_type() == XGL_NU_EMPTY)) {
	    curpatch->param->set_num_steps (-1, -1, 100.0, 100.0, TRUE);
	}
	else { 

	   if (cctrl->inq_cc_transformed()) {
	      
	      // Transform control points to LC
	      // If V is perspective, and MC points are 3D, then the LC points
	      // are 3D even though CC points are 4D.  If V is parallel, LC
	      // points are the same as CC points
	      if (CONTEXT->is_perspective()) {
		 // dimensions of LC points have already been set
		 lc_ctrl->set_pt_dim_rat ();
		 copy_pttype = FALSE;
	      }
	      else
		 copy_pttype = TRUE;

	      if  ((gc_mode == XGL_NU_GCACHE_DYNAMIC) ||
		   (gc_mode == XGL_NU_GCACHE_NONE))
		 // Transform to LC
		 cc_ctrl->transform (CONTEXT->inq_CGQ_inv(),
				     *lc_ctrl, copy_pttype);
	      else
		 // In case of combined or static gcache, xform to MC.
	         cc_ctrl->transform (CONTEXT->inq_CVM_inv(),
		                     *lc_ctrl, copy_pttype);
	   }
	   // There is no "else", because in this case, ctrl points are
	   // already in LC (or MC, in case of static gcaching)
	    
	   CONTEXT->step_anal_surf->get_num (cctrl, u_nsteps, v_nsteps,
					     do_subdiv);

	   if (do_subdiv && (level < XGL_NU_MAX_SUBDIV_LEVEL)) {

	      // subdivide further
	      set_subpatches (curpatch, level + 1);
	   }

	   else {
	      // add to the list
	      curpatch->param->set_num_steps (u_nsteps, v_nsteps,
					      100.0, 100.0, is_rejected);
	      
	      // create the stitching points on all 4 boundaries
	      if (curpatch->inq_type() == XGL_NU_TRIMMED)
		 curpatch->trim->compile_stitching_subdiv (u_nsteps, v_nsteps);
	      else {
		 // Create uniformly spaced points on all boundaries
		 XglNuStitch *stitch = curpatch->param->inq_stitch();
		 stitch->create_vert_unif_pts (v_nsteps,
		     curpatch->param->inq_sticky(), stitch->inq_left_pts());
		 stitch->create_vert_unif_pts (v_nsteps,
		     curpatch->param->inq_sticky(), stitch->inq_right_pts());
		 stitch->create_hori_unif_pts (u_nsteps,
		     curpatch->param->inq_sticky(), stitch->inq_bottom_pts());
		 stitch->create_hori_unif_pts (u_nsteps,
		     curpatch->param->inq_sticky(), stitch->inq_top_pts());
	      }
	   }
	}
    }
}



    
//
// Tessellate subdivision patches
//

void
XglNuSubPatch::tessellate ()
{
    botleft->tessellate ();
    topleft->tessellate ();
    topright->tessellate ();
    botright->tessellate ();

    // Set surf_prim part of all subpatches to NULL so that it
    // is not deleted (this is taken care by the original patch)
    botleft->ctrl->set_surf_prim (NULL);
    topleft->ctrl->set_surf_prim (NULL);
    topright->ctrl->set_surf_prim (NULL);
    botright->ctrl->set_surf_prim (NULL);

#ifdef XGL_DBG_NURBS
    // Draw the yellow lines in the middle of subdivided patch
    NURBSDEBUG->patch_subdiv_draw (parent->param);
#endif

}




