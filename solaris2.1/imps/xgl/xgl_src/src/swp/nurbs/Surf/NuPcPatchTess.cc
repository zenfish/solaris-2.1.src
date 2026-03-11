/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPcPatchTess.cc	1.16	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPcPatchTess.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jun  4 11:53:14 1992 by Srikanth Subramaniam
 * Last Modified: Thu Oct 15 19:34:18 1992 by Srikanth Subramaniam
 *
 * XglNuPcPatch tessellation methods
 *
 ************************************************************************/

// includes

#include "NuPcPatch.h"
#include "NuInPcPatch.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuPatchArr.h"
#include "NuSubPatch.h"
#include "NuStickyLines.h"
#include "NuContext.h"
#include "NuSurfPrim.h"
#include "NuTessGcache.h"


// 
// Tessellate a PiecePatch.
// 

void
XglNuPcPatch::tessellate (Xgl_nu_gcache_mode /*gc_mode*/
			    /*= XGL_NU_GCACHE_DYNAMIC*/,
			  XglNuTessGcache *gcache /*= NULL*/)

{

   
   if (error_status == XGL_NE_NONRECOVERABLE) return;
   
   XglNuGlobal::init_tessellation (this);
   
   // Initialize tessellation caches
   if (gcache) gcache->init (patches->inq_dim());
   
   phase_I_traversal ();
   phase_II_traversal ();

   // Right-size tessellation caches
   if (gcache) gcache->done ();

   XglNuGlobal::finish_tessellation ();

}





// 
// Phase I: Perform step size determination, and compute adjacency/stitching
// 

void
XglNuPcPatch::phase_I_traversal ()
{

   pipeline();
   set_adj_stitching();
}




// 
// Compute step size per patch.
//
// Transform control points to LC, compute step size, and subdivide the patch
// if necessary
//

void
XglNuPcPatch::pipeline ()
{
   // Transform special surface info to LC
   if (surf_prim && surf_prim->use_optim())
      surf_prim->compute_lc_info ();

   FOR_ARRAY2 ((*patches), i, j) {
      XglNuPatch& patch = (*patches)();
      if (patch.inq_type() == XGL_NU_EMPTY)
	  continue;
      
      // Initialize the tess_changed flag
      patch.param->init_tess_changed();

      
      // Set the combined flag to FALSE
      patch.param->set_combined (FALSE);

      Xgl_nu_patch_tp ptype = patch.inq_type();
      if (ptype == XGL_NU_EMPTY) continue;

      // Tell the patch about its left and bottom neighbors (which have
      // already been processed for step size). This saves the patch from
      // transforming left and bottom control points
      
      XglNuCtrlPatch *left_ctrl = NULL;
      if (i > 0) {
	 XglNuPatch& left = (*patches)(i-1,j);
	 if (! left.inq_type() == XGL_NU_EMPTY &&
	     ! left.ctrl->ctrl_compile->inq_disjoint_u())
	     
	     left_ctrl = left.ctrl;
      }     
       
      XglNuCtrlPatch *bottom_ctrl = NULL;
      if (j > 0) {
	 XglNuPatch& bottom = (*patches)(i,j-1);
	 if (! bottom.inq_type() == XGL_NU_EMPTY &&
	     ! bottom.ctrl->ctrl_compile->inq_disjoint_v())
	     
	     bottom_ctrl = bottom.ctrl;
      }
      
      int u_nsteps, v_nsteps;
      float u_fsteps, v_fsteps;
      Xgl_boolean do_subdiv = FALSE;
      Xgl_boolean is_rejected =
	  patch.ctrl->pipeline (left_ctrl, bottom_ctrl,
				u_nsteps, v_nsteps,
				u_fsteps, v_fsteps,
				do_subdiv);

      patch.param->set_num_steps (u_nsteps, v_nsteps,
				  u_fsteps, v_fsteps, is_rejected);

      if (!is_rejected && do_subdiv) {

	  // Subdivide the patch
	  patch.subpatches->subdivide (&patch, 0);
      }

   } END_FOR_ARRAY // (patches)
       
}   






// 
// Set the adjacency and stitching info for all the patches, and perform
// patch combination
//

void
XglNuPcPatch::set_adj_stitching()
{
   
   FOR_ARRAY2 ((*patches), i, j) {
      XglNuPatch *patch = &(*patches)();

      if (patch->inq_type() == XGL_NU_EMPTY || patch->param->inq_rejected())
	  continue;

      // Combine rectangular blocks of patches if they are of
      // subpixel size

      if (! patch->param->inq_combined()) {
	  combine (i, j);
	  // reset the pointers to current patch
	  patches->goto_elem (i,j);

	  if (patch->param->inq_combined())
	     // no need to set adjacency
	     continue;
      }
      else
	  // There is no need to set adjacency or stitching
	  continue;
      
      // Tell the patch about its four neighbors.
      // Use the wraparound information.  Also, if the adjacent patches
      // are disjoint (due to high knot multiplicity), they shouldn't
      // know about each other.

      int u_last = patches->inq_dim_i() - 1;
      int v_last = patches->inq_dim_j() - 1;

      XglNuParamPatch *left_param = NULL;
      XglNuPatch *left;
      if (i == 0) {
	 if (u_wraparound) {
	    left = &(*patches)(u_last,j);
	    if (left->inq_type() != XGL_NU_EMPTY)
	       left_param = left->param;
	 }
      }
      else {
	 left = &(*patches)(i-1,j);
	 if ((left->inq_type() != XGL_NU_EMPTY) &&
             (! left->ctrl->ctrl_compile->inq_disjoint_u()))
	       
	    left_param = left->param;
      }
	 
      XglNuParamPatch *right_param = NULL;
      XglNuPatch *right;
      if (i == u_last) {
	 if (u_wraparound) {
	    right = &(*patches)(0,j);
	    if (right->inq_type() != XGL_NU_EMPTY)
	       right_param = right->param;
	 }
      }
      else {
	 right = &(*patches)(i+1,j);
	 if ((right->inq_type() != XGL_NU_EMPTY) &&
             (! right->ctrl->ctrl_compile->inq_disjoint_u()))
	       
	    right_param = right->param;
      }
      
      XglNuParamPatch *bottom_param = NULL;
      XglNuPatch *bottom = NULL;
      if (j == 0) {
	 if (v_wraparound) {
	    bottom = &(*patches)(i,v_last);
	    if (bottom->inq_type() != XGL_NU_EMPTY)
	       bottom_param = bottom->param;
	 }
      }
      else {
	 bottom = &(*patches)(i,j-1);
	 if ((bottom->inq_type() != XGL_NU_EMPTY) &&
             (! bottom->ctrl->ctrl_compile->inq_disjoint_u()))
	       
	    bottom_param = bottom->param;
      }
      
      XglNuParamPatch *top_param = NULL;
      XglNuPatch *top;
      if (j == v_last) {
	 if (v_wraparound) {
	    top = &(*patches)(i,0);
	    if (top->inq_type() != XGL_NU_EMPTY)
	       top_param = top->param;
	 }
      }
      else {
	 top = &(*patches)(i,j+1);
	 if ((top->inq_type() != XGL_NU_EMPTY) &&
             (! top->ctrl->ctrl_compile->inq_disjoint_u()))
	       
	    top_param = top->param;
      }

      // Set neighbor's # steps (and see if they changed)
      patch->param->set_neighbor_num_steps (left_param, right_param,
					    top_param, bottom_param);
      
      // Figure out the adjacency and stitching
      patch->param->set_adjacency (left_param, right_param,
				   top_param, bottom_param);
      patch->param->set_stitching (left_param, right_param,
				   top_param, bottom_param);

   } END_FOR_ARRAY // for patches

       
} // set_adj_stitching




// 
// Phase II traversal: simply tessellate every patch, since now every
// patch is independent
//

void
XglNuPcPatch::phase_II_traversal ()

{

   FOR_ARRAY ((*patches))
      (*patches)().tessellate();
   END_FOR_ARRAY

}

