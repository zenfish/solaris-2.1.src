/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuCtrlPatch.cc	1.10	92/08/26 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuCtrlPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 17:01:30 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep  2 11:26:25 1992 by Leon Shirman
 *
 * Implementation of CtrlPatch
 *
 * Construction and Phase I
 *
 ************************************************************************/

// includes

#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuParamPatch.h"
#include "NuBasisBiPSym.h"
#include "NuBasisBiBez.h"
#include "NuStepSurf.h"
#include "NuContext.h"
#include "NuSurfPrim.h"
#include "ArrTp.h"
#include "ArrTp.h"
#include "NuThresholds.h"
#include "NuCtrlDegen.h"
#include "NuSubPatch.h"


// Initialize static data members
XglIntArr *XglNuCtrlPatch::clip_bitvec = NULL;
XglNuBasisBiPSym *XglNuCtrlPatch::ctrl_pow = NULL;
XglNuBasisBiPSym *XglNuCtrlPatch::deriv_u_pow = NULL;
XglNuBasisBiPSym *XglNuCtrlPatch::deriv_v_pow = NULL;
XglNuBasisBiBez *XglNuCtrlPatch::deriv_u = NULL;
XglNuBasisBiBez *XglNuCtrlPatch::deriv_v = NULL;

//
// Constructors
//

XglNuCtrlPatch::XglNuCtrlPatch (XglNuPatch *parent1)
   : parent (parent1),
     is_lc_transformed (FALSE),
     is_cc_transformed (FALSE),
     eval_bezier (FALSE), deriv_bezier (FALSE), 
     is_1X1 (FALSE),
     do_normals_flag (FALSE),
     lc_ctrl (NULL), cc_ctrl (NULL), ctrl_compile (NULL),
     surf_prim (NULL), degen (NULL),
     view_flags (XGLI_PROCESS_FLAG_ALL)

{
   
   // Compile component
   ctrl_compile = new XglNuCtrlCompile;

   // Allocate the global bases used as temporary storage during traversal

   static Xgl_boolean first_time = TRUE;
   if (first_time) {
      first_time = FALSE;

      // Allocate bases
      STATIC_ARRAY (XglNuBasisBiPSym, ctrl_pow_stat);
      STATIC_ARRAY (XglNuBasisBiPSym, deriv_u_pow_stat)
      STATIC_ARRAY (XglNuBasisBiPSym, deriv_v_pow_stat);
      STATIC_ARRAY (XglNuBasisBiBez, deriv_u_stat);
      STATIC_ARRAY (XglNuBasisBiBez, deriv_v_stat);
      ctrl_pow = &ctrl_pow_stat;
      deriv_u_pow = &deriv_u_pow_stat;
      deriv_v_pow = &deriv_v_pow_stat;
      deriv_u = &deriv_u_stat;
      deriv_v = &deriv_v_stat;
      
      // Bit vector for clipped out control points
      STATIC_ARRAY (XglIntArr, clip_bitvec_stat);
      clip_bitvec = &clip_bitvec_stat;
   }

   // Allocate LC and CC points only if this is a subdivided patch
   if (! parent->subpatches->is_toplevel()) {
      lc_ctrl = new XglNuBasisBiBez;
      cc_ctrl = new XglNuBasisBiBez;
   }
   

} // XglNuCtrlPatch::XglNuCtrlPatch  





XglNuCtrlPatch::~XglNuCtrlPatch()
{
   DELETE (ctrl_compile);
   DELETE (degen);
   if (surf_prim && surf_prim->is_owned_by_patch())
      DELETE (surf_prim);
   if (! parent->subpatches->is_toplevel()) {
      DELETE (lc_ctrl);
      DELETE (cc_ctrl);
   }
}




// 
// Compile the control points. Delegate to CtrlPatchCompile
// 

void
XglNuCtrlPatch::compile ()
{
   ctrl_compile->compile (surf_prim, degen);
}


//
// Initialize the clip vector
//
void
XglNuCtrlPatch::init_clipvec (int dim)
{
   clip_bitvec->set_dim (dim);
   
   FOR_ARRAY ((*clip_bitvec))

      (*clip_bitvec)() = 0;
   
   END_FOR_ARRAY
}



// 
// Phase I: perform the pipeline on the Bezier patch
// We are given control points in MC. Transform them to LC (where necessary),
// and perform step sise determination
// If patch is potentially 1X1, do not transform all control points to LC.
// If neighbor patches have already transformed common control points, just
// copy them, instead of transforming again.
//
// Returns TRUE if the patch is trivially rejected
//

Xgl_boolean
XglNuCtrlPatch::pipeline (XglNuCtrlPatch *left_patch,         // neighbors
		          XglNuCtrlPatch *bottom_patch,
		          int& u_nsteps, int& v_nsteps,       // # steps
		          float& u_steplen, float& v_steplen, // step size
						              // (could be > 1)
		          Xgl_boolean& do_subdiv)             // Should it be
							      // subdivided?
{

   // Check if the patch is 1X1. Do this check on the WC points, so that
   // we can save on transforming all control points to LC

   u_nsteps = v_nsteps = -1;
   is_lc_transformed = is_cc_transformed = FALSE;

   Xgl_boolean valid = FALSE;	
   
   Xgl_boolean is_1X1 =
       CONTEXT->step_anal_surf->check_1X1 (this,
					   u_nsteps, v_nsteps,
					   u_steplen, v_steplen,
					   valid);

   if (is_1X1 && valid)
       return FALSE;

   // Initialize clip vector
   init_clipvec (ctrl_compile->inq_mc_ctrl()->inq_dim());
   
   Xgl_nu_gcache_mode gc_mode = CONTEXT->inq_gc_mode();

   // Set the clipping flags
   Xgl_boolean do_model_clipping = CONTEXT->inq_model_clipping();
   Xgl_boolean do_view_clipping = CONTEXT->inq_view_clipping();
   Xgl_boolean do_face_culling = CONTEXT->do_face_cull();
   Xgl_boolean do_face_disting = CONTEXT->do_face_disting();
   Xgl_boolean do_silh = CONTEXT->do_silh();

   int face_flag = XGLI_PROCESS_FLAG_FACE_DIST;   // patch front or backfacing?
   
   // Get the MC control points
   XglNuBasisBiBez *mc_ctrl = ctrl_compile->inq_mc_ctrl();
   
   // First, cull wrongfacing patches
   
   if (CONTEXT->is_isotropic() &&
       (gc_mode != XGL_NU_GCACHE_STATIC) &&
       (do_face_culling || do_face_disting || do_silh)) {
	    
	 if (CONTEXT->nurbsview->normal_cone_test (
					  ctrl_compile->inq_normal_cone(),
					  do_face_culling,
					  do_silh,
					  face_flag))
	     return TRUE;

   }

   // Model clip testing
   if (do_model_clipping) {
      if (CONTEXT->nurbsview->model_clip_test (mc_ctrl, do_model_clipping))
         return TRUE;
   }

   Xgl_boolean left_exists, bottom_exists;
   Xgl_boolean copy_pttype;
       
   // Now, do view clip testing
   if (do_view_clipping && (gc_mode != XGL_NU_GCACHE_STATIC)) {
      
      left_exists = (left_patch == NULL) ?
	  FALSE : left_patch->is_cc_transformed;
      bottom_exists = (bottom_patch == NULL) ?
	  FALSE : bottom_patch->is_cc_transformed;
	 
      // If V is perspective, the resulting CC points will be 4D even
      // if MC points are 3D.  Otherwise, CC points are the same as MC points
      if (CONTEXT->is_perspective()) {
	 cc_ctrl->set_order (4, XGL_NU_RATIONAL,
			     mc_ctrl->u_order(), mc_ctrl->v_order());
	 copy_pttype = FALSE;
      }
      else
	 copy_pttype = TRUE;
			     
      mc_ctrl->transform (CONTEXT->inq_CVM(), *cc_ctrl, copy_pttype,
			  left_exists ? left_patch->cc_ctrl : NULL,
			  bottom_exists ? bottom_patch->cc_ctrl : NULL);
      is_cc_transformed = TRUE;
      if (CONTEXT->nurbsview->view_clip_test (
		      cc_ctrl, clip_bitvec, do_view_clipping, do_subdiv))
	 return TRUE;
   }

   // Check if the neighbor patches have ctrl points in LC
   left_exists = (left_patch == NULL) ? FALSE : left_patch->is_lc_transformed;
   bottom_exists = (bottom_patch == NULL) ? FALSE :
					    bottom_patch->is_lc_transformed;

   // Transform control points to LC
   if (is_cc_transformed && CONTEXT->is_canonical()) {
      
      // If V is perspective, and MC points are 3D, then the LC points
      // are 3D even though CC points are 4D.  If V is parallel, LC
      // points are the same as CC points
      if (CONTEXT->is_perspective()) {
	 lc_ctrl->set_order (*mc_ctrl);
	 copy_pttype = FALSE;
      }
      else
	 copy_pttype = TRUE;
      
      cc_ctrl->transform (CONTEXT->inq_CGQ_inv(), *lc_ctrl, copy_pttype,
			  left_exists ? left_patch->lc_ctrl : NULL,
			  bottom_exists ? bottom_patch->lc_ctrl : NULL);
   }
   else
      mc_ctrl->transform (CONTEXT->inq_EM(), *lc_ctrl, TRUE,
		          left_exists ? left_patch->lc_ctrl : NULL,
		          bottom_exists ? bottom_patch->lc_ctrl : NULL);

   is_lc_transformed = TRUE;
       
   // Set the view flags hints
   view_flags = face_flag |
                (do_view_clipping ? XGLI_PROCESS_FLAG_VIEW_CLIP : 0) |
                (do_model_clipping ? XGLI_PROCESS_FLAG_VIEW_CLIP : 0) |
                (do_face_culling ? XGLI_PROCESS_FLAG_FACE_CULL : 0) |
		(do_silh ? XGLI_PROCESS_FLAG_SIL_EDGE : 0);

   if (valid) {
      // Number of steps already computed -- check if subdivision is needed
      if (do_subdiv &&
	  (u_nsteps * v_nsteps < XGL_NU_SUBDIV_PROD_STEPS))
	  do_subdiv = FALSE;
   }
   else
      // Get the number of steps in U and V directions
      CONTEXT->step_anal_surf->get_num (this, u_nsteps, v_nsteps, do_subdiv);

   // Copy MC points to LC if gcaching tessellation, because in this case
   // we need evaluated points in MC
   if ((gc_mode == XGL_NU_GCACHE_COMBINED) ||
       (gc_mode == XGL_NU_GCACHE_STATIC))
	  
	  *lc_ctrl = *(ctrl_compile->inq_mc_ctrl());

   return FALSE;         // patch is not rejected
}





// 
// Transform the control points from MC to LC. 
//

void
XglNuCtrlPatch::lc_transform ()
{
   XglNuBasisBiBez *mc_ctrl = ctrl_compile->inq_mc_ctrl();
   lc_ctrl->set_order (*mc_ctrl);
   
   lc_ctrl->goto_first();
   mc_ctrl->goto_first();
   CONTEXT->trans_ctrl_pt_arr_mc_to_lc (mc_ctrl->inq_dim(), *mc_ctrl,
					*lc_ctrl);
   is_lc_transformed = TRUE;
   
} // lc_transform





// 
// Phase I: Subdivide a patch into four. Generate control points for
// each sub-patch
//

void
XglNuCtrlPatch::subdivide (XglNuCtrlPatch *botleft, XglNuCtrlPatch *topleft,
                      XglNuCtrlPatch *topright, XglNuCtrlPatch *botright)
{

    // Subdivide compile-time info
    ctrl_compile->set_deriv_bounds (botleft->ctrl_compile);
    ctrl_compile->set_deriv_bounds (topleft->ctrl_compile);
    ctrl_compile->set_deriv_bounds (topright->ctrl_compile);
    ctrl_compile->set_deriv_bounds (botright->ctrl_compile);

    
    // Subdivide the CC ctrl points.  If these are not available,
    // use LC points (if both unavailable, we shouldn't be here!)
    if (is_cc_transformed) {
       cc_ctrl->subdivide (botleft->cc_ctrl, topleft->cc_ctrl,
			   topright->cc_ctrl, botright->cc_ctrl);
       botleft->is_cc_transformed = TRUE;
       topleft->is_cc_transformed = TRUE;
       topright->is_cc_transformed = TRUE;
       botright->is_cc_transformed = TRUE;
       
       // Set the proper point dimensions for LC basis
       botleft->lc_ctrl->set_order (*lc_ctrl);
       topleft->lc_ctrl->set_order (*lc_ctrl);
       topright->lc_ctrl->set_order (*lc_ctrl);
       botright->lc_ctrl->set_order (*lc_ctrl);
    }
    else if (is_lc_transformed) {
       lc_ctrl->subdivide (botleft->lc_ctrl, topleft->lc_ctrl,
			   topright->lc_ctrl, botright->lc_ctrl);
    }
    else {

       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuCtrlPatch::subdivide",
		     "No CC or LC points available");
       return;
    }
       
    // Ctrl points will be transformed to LC anyway
    botleft->is_lc_transformed = TRUE;
    topleft->is_lc_transformed = TRUE;
    topright->is_lc_transformed = TRUE;
    botright->is_lc_transformed = TRUE;

    
    // Now, copy the special surface info

    if (surf_prim && surf_prim->is_owned_by_patch()) {

       botleft->surf_prim = surf_prim->new_copy();
       topleft->surf_prim = surf_prim->new_copy();
       topright->surf_prim = surf_prim->new_copy();
       botright->surf_prim = surf_prim->new_copy();
    }
    else {
	botleft->surf_prim = topleft->surf_prim =
	topright->surf_prim = botright->surf_prim = surf_prim;
     }
    
    
    // Subdivide degeneracy component

    if (degen) {

       botleft->degen = new XglNuCtrlDegen;
       topleft->degen = new XglNuCtrlDegen;
       topright->degen = new XglNuCtrlDegen;
       botright->degen = new XglNuCtrlDegen;

       degen->subdivide (botleft->degen, topleft->degen,
			 topright->degen, botright->degen);
			 
    }
    else {
       botleft->degen = topleft->degen =
	   topright->degen = botright->degen = NULL;
    }
    
       
    // Set viewflags
    botleft->view_flags = topleft->view_flags =
    topright->view_flags = botright->view_flags = view_flags;

    
} // subdivide


