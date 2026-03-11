/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuCtrlPaTess.cc	1.17	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuCtrlPaTess.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jun 11 14:36:41 1992 by Srikanth Subramaniam
 * Last Modified: Thu Oct  1 19:53:50 1992 by Srikanth Subramaniam
 *
 * Phase II operations on control points.
 *
 ************************************************************************/

// includes

#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuBasisBiBez.h"
#include "NuBasisBiPSym.h"
#include "NuContext.h"
#include "Isqrt.h"
#include "NuOutPtArr.h"
#include "NuSurfPrim.h"
#include "NuThresholds.h"
#include "NuGenTriStrip.h"
#include "NuQuadMesh.h"
#include "NuWireFrame.h"






// 
// Phase I: Inquire control points (for patch combination)
// 

XglNuBasisBiBez *
XglNuCtrlPatch::inq_comb_ctrl ()
{
   // For special surfaces, get ready to compute normals
   if (surf_prim && surf_prim->use_optim())
       surf_prim->compute_lc_info ();
   
   return (is_lc_transformed ? lc_ctrl : ctrl_compile->inq_mc_ctrl());
}



//
// Phase II:
// Before tessellating a patch, do some set up. Figure out whether to use
// Bezier evaluation or power evaluation. Transform points to LC (if needed).
//

void
XglNuCtrlPatch::init_tessellation (Xgl_boolean is_1X1_p,
				   Xgl_boolean is_small_p,
				   Xgl_boolean init_norm_also /*=TRUE*/)
{

   int uorder, vorder;
   Xgl_nu_rat rat;


   // Send the view flags to the output objects
   GENTRISTRIP->set_viewflags (view_flags);
   QUADMESH->set_viewflags (view_flags);
   WIREFRAME->set_viewflags (view_flags);

   // Figure out which basis to use based on the degree
   // Try to use lc_ctrl for order; else use mc_ctrl.
   // This is needed for subdivision, which has lc_ctrl, but no mc_ctrl

   XglNuBasisBiBez *ctrl = (is_lc_transformed) ?
       lc_ctrl : ctrl_compile->inq_mc_ctrl();
   
   uorder = ctrl->u_order();
   vorder = ctrl->v_order();
   rat = ctrl->inq_rat();
      
   // See if the control points need to be transformed to LC
   is_1X1 = is_1X1_p;
   if (! is_1X1 && ! is_lc_transformed)
       lc_transform();

   
   // Find out optimal basis for evaluation and derivative evaluation

   do_normals_flag = CONTEXT->do_normals();

   if (!is_small_p &&
       (uorder <= XGL_NU_MAX_HORNER_ORD) &&
       (vorder <= XGL_NU_MAX_HORNER_ORD))
       eval_bezier = FALSE;
   else
       eval_bezier = TRUE;

   if (do_normals_flag && rat == XGL_NU_RATIONAL) {
   
      // Unless order is large, convert non-1x1 patches to power basis
      if (!is_1X1 && (uorder <= XGL_NU_MAX_SURF_RAT_DYN_ORD) &&
	             (vorder <= XGL_NU_MAX_SURF_RAT_DYN_ORD)) {
	  
	 eval_bezier = FALSE;
	 deriv_bezier = FALSE;
      }
      else
	 deriv_bezier = TRUE;
   }
   else
       deriv_bezier = eval_bezier;


   // Convert ctrl to optimal basis
   if (!eval_bezier)
       lc_ctrl->conv_sympow_basis (*ctrl_pow);

   // Set-up for normal computation: Compute derivatives if needed
   if (do_normals_flag && init_norm_also)
       init_tessellation_norm (is_1X1_p, is_small_p);

   
} // init_tessellation




// 
// Phase II: before actual tessellation. Compute derivative functions,
// in the appropriate basis (Bezier or Symm. Power)
// NOTE: init_tessellation () should have been called before calling this
// one
//

void
XglNuCtrlPatch::init_tessellation_norm (Xgl_boolean is_1X1_p,
					Xgl_boolean /*is_small_p*/)
{

   if (! do_normals_flag)
       return;
   
   // Compute LC information for special surfaces
   // (do it for detected flat surfs only; others are handled by
   // PiecePatch

   if (surf_prim && surf_prim->use_optim()) {
      if (surf_prim->is_owned_by_patch())
	 surf_prim->compute_lc_info ();
   }
   
   else if (! is_1X1_p) {

      // Find the derivative surfaces
   
      if (deriv_bezier) {
	 lc_ctrl->norm_deriv_u (*deriv_u);
	 lc_ctrl->norm_deriv_v (*deriv_v);
      }
      
      else {
	 ctrl_pow->norm_deriv_u (*deriv_u_pow);
	 ctrl_pow->norm_deriv_v (*deriv_v_pow);
      }
   }

}



// 
// Compile-time tessellation of trim points. Initialize patch ctrl pts
// Take MC Bezier ctrl points. Convert to power basis amd find
// derivatives
//

void
XglNuCtrlPatch::mc_init_tessellation ()
{
    
   // Convert MC ctrl points to power basis
   ctrl_compile->inq_mc_ctrl()->conv_sympow_basis (*ctrl_pow);

   // Compute derivatives if not special surface (in which case, it is
   // better to compute normals directly in LC)
   if (! surf_prim) {
      ctrl_pow->norm_deriv_u (*deriv_u_pow);
      ctrl_pow->norm_deriv_v (*deriv_v_pow);
   }

}


   
// 
// The actual evaluation.
// Evaluate a row or column of OutPoints.
// Evaluate the surface (compute normals) using the apropriate basis
//

void
XglNuCtrlPatch::eval (XglNuOutPtRowCol *outpoints)
{
   if (eval_bezier)
       outpoints->eval_bez (*lc_ctrl);
   else
       outpoints->eval_pow (*ctrl_pow);
   
   if (do_normals()) {
      
      if (surf_prim && surf_prim->use_optim())
	  outpoints->set_normals (surf_prim);
      else {
	 if (deriv_bezier)
	     outpoints->compute_normals_bez (*deriv_u, *deriv_v);
	 else
	     outpoints->compute_normals_pow (*deriv_u_pow, *deriv_v_pow);
      }
      
   }
   
} // eval






// 
// Evaluate a single OutPoint
// Evaluate the surface (compute normals) using the apropriate basis
//

void
XglNuCtrlPatch::eval (XglNuOutPoint& outpoint)

{
   
   if (eval_bezier)
       outpoint.eval (*lc_ctrl);
   else
       outpoint.eval (*ctrl_pow);
   
   if (do_normals()) {
      
      if (surf_prim && surf_prim->use_optim())
	  surf_prim->set_normal (outpoint);
      else {
	 if (deriv_bezier)
	     outpoint.compute_normal (*deriv_u, *deriv_v);
	 else
	     outpoint.compute_normal (*deriv_u_pow, *deriv_v_pow);
      }
   }
   
}



// 
// Evaluate a single point on a row. The eqn of row has already been
// computed. This should ONLY BE CALLED WHEN POWER BASIS IS USED
//

void
XglNuCtrlPatch::eval (XglNuOutPtRow *row, XglNuOutPoint& out_pt)
{

   row->eval_point (out_pt);
   
   if (do_normals()) {
      
      if (surf_prim && surf_prim->use_optim())
	  surf_prim->set_normal (out_pt);
      else
	  row->compute_normal_point (out_pt);
   }
}




//
// Evaluate a single point, but don't evaluate normals.
//
void
XglNuCtrlPatch::eval_pt_only (XglNuOutPoint& outpoint)
{
   if (eval_bezier)
       outpoint.eval (*lc_ctrl);
   else
       outpoint.eval (*ctrl_pow);
}


// 
// Compile time: evaluate a single point in MC. If not special surface,
// compute normal also.
// This is used for compile-time computation of trimming points
//

void
XglNuCtrlPatch::mc_eval (XglNuOutPoint& outpoint)
{
   outpoint.eval (*ctrl_pow);

   if (! (surf_prim && (surf_prim->inq_type() == XGL_SURF_PLANAR ||
			surf_prim->inq_type() == XGL_SURF_SPHERICAL)))
       outpoint.compute_normal (*deriv_u_pow, *deriv_v_pow);
   
}



// 
// Phase II: Given an OutPoint in MC, transform to LC. Either transform
// normal, or compute it (in case of some special surfaces)
//

void
XglNuCtrlPatch::eval_from_mc (XglNuOutPoint& mc_out_pt,
			      XglNuOutPoint& lc_out_pt)
{

   // LC point
   CONTEXT->trans_point_mc_to_lc (mc_out_pt.inq_tess_pt(),
				  lc_out_pt.inq_tess_pt());

   // LC normal

   if (do_normals()) {
      
      if (surf_prim && surf_prim->use_optim() &&
	  (surf_prim->inq_type() == XGL_SURF_PLANAR ||
	   surf_prim->inq_type() == XGL_SURF_SPHERICAL))

	  surf_prim->set_normal (lc_out_pt);

      else {

	 Xgl_pt_f3d lc_normal;
	 CONTEXT->trans_vector_mc_to_lc  (mc_out_pt.inq_normal(),
					  lc_normal);
	 lc_out_pt.set_normal (lc_normal);
      }
      
      
   } // if do_normals
   
   
}




// 
// Transform LC point back to MC. This is used when Phase I results are
// cached across tessellations
//

void
XglNuCtrlPatch::mc_eval_from_lc (XglNuOutPoint& lc_out_pt,
				 XglNuOutPoint& mc_out_pt)
{

   // MC point
   CONTEXT->trans_point_lc_to_mc (lc_out_pt.inq_tess_pt(),
				  mc_out_pt.inq_tess_pt());

   // MC normal

   if (do_normals()) {
      
      if (surf_prim && surf_prim->use_optim() &&
	  (surf_prim->inq_type() == XGL_SURF_PLANAR ||
	   surf_prim->inq_type() == XGL_SURF_SPHERICAL))

	  ; // No need to calculate certain special surface MC normal

      else {

	 Xgl_pt_f3d mc_normal;
	 CONTEXT->trans_vector_lc_to_mc (lc_out_pt.inq_normal(),
					 mc_normal);
	 mc_out_pt.set_normal (mc_normal);
      }

   } // if do_normals
   
}



// 
// Evaluate the mid-point of a patch. Use mid-point subdivision
// 

void
XglNuCtrlPatch::eval_midpoint (int u_nsteps, int v_nsteps,
			       XglNuOutPoint& midp)
{

   // Compute the midpoint tessellation point
   lc_ctrl->eval_midpoint (u_nsteps, v_nsteps, midp.inq_tess_pt());
   midp.set_param (.5, .5);

   // Compute the midpoint normal
   
   if (do_normals()) {

      if (surf_prim && surf_prim->use_optim())
	  surf_prim->set_normal (midp);
      else {

	 Xgl_pt_f3d du_pt, dv_pt;

	 if (deriv_bezier) {
	     // Evaluate the Bezier derivatives
	     deriv_u->eval_midpoint (u_nsteps, v_nsteps, du_pt);
	     deriv_v->eval_midpoint (u_nsteps, v_nsteps, dv_pt);
	     midp.compute_normal (du_pt, dv_pt);
	 }
	 else
	     midp.compute_normal (*deriv_u_pow, *deriv_v_pow);

      }
   }

} // eval_midpoint
	 




//
// Special case of 1x1 patch.  The ctrl points of this patch were
// not transformed to LC; so that tessellation takes place in MC.
// The resulting points are the transformed to LC via E.
//

void
XglNuCtrlPatch::eval_1X1 (XglNuOutPoint *outpoints)
{

   XglNuOutPoint *out_pt = outpoints;
   XglNuBasisBiBez *ctrl = is_lc_transformed ? 
		      lc_ctrl : ctrl_compile->inq_mc_ctrl();

   ctrl->set_pt_dim_rat();
   
   // bottom-left corner

   out_pt->set_param (0., 0.);
   eval_corner ((*ctrl)(0,0), (*ctrl)(1,0), (*ctrl)(0,1), *out_pt);
   out_pt++;

   // bottom-right corner

   out_pt->set_param (1., 0.);
   eval_corner ((*ctrl)(ctrl->u_order()-1,0),
		(*ctrl)(ctrl->u_order()-1,1),
		(*ctrl)(ctrl->u_order()-2,0),
		*out_pt);
   out_pt++;

   
   // top-left corner

   out_pt->set_param (0., 1.);
   eval_corner ((*ctrl)(0,ctrl->v_order()-1),
		(*ctrl)(0,ctrl->v_order()-2),
		(*ctrl)(1,ctrl->v_order()-1),
		*out_pt);
   out_pt++;
   

   // top-right corner

   out_pt->set_param (1., 1.);
   eval_corner ((*ctrl)(ctrl->u_order()-1,ctrl->v_order()-1),
		(*ctrl)(ctrl->u_order()-2,ctrl->v_order()-1),
		(*ctrl)(ctrl->u_order()-1,ctrl->v_order()-2),
		*out_pt);

} // eval_1X1





//
// Given a corner ctrl point, and its adjoining ctrl points, compute the
// tessellated point and its normal
//

void
XglNuCtrlPatch::eval_corner (XglNuPoint& corner,
			     XglNuPoint& pt1, XglNuPoint& pt2, 
			     XglNuOutPoint& outp)
{

   if (is_lc_transformed)
       corner.dump_3d_point (outp.inq_tess_pt());
   else {
       // Transform the corner ctrl point to LC
       XglNuPoint lc_corner;
      
       CONTEXT->trans_ctrl_pt_mc_to_lc (corner, lc_corner);
       lc_corner.dump_3d_point (outp.inq_tess_pt());
   }

   // Compute normal

   if (do_normals()) {
      
      if (surf_prim && surf_prim->use_optim()) {
	  surf_prim->set_normal (outp);
	  return;
      }
	  
      // Get the 3D points for the ctrl points
      Xgl_pt_f3d corner_pt, pt1_pt, pt2_pt;
      
      corner.dump_3d_point (corner_pt);
      pt1.dump_3d_point (pt1_pt);
      pt2.dump_3d_point (pt2_pt);
      
      // Compute the normal taking the cross-product of the vectors
      Xgl_pt_f3d vec1, vec2;
      XGL_VECTOR_COMPUTE (corner_pt, pt1_pt, vec1);
      XGL_VECTOR_COMPUTE (corner_pt, pt2_pt, vec2);
      Xgl_pt_f3d normal;
      XGL_CROSS_PRODUCT (vec1, vec2, normal);
      
      if (is_lc_transformed) {
	  XglIsqrt::normalize (normal);
	  outp.set_normal (normal);
      }
      else {
	  // Transform the vector to LC and normalize
	  Xgl_pt_f3d lc_normal;
	  CONTEXT->trans_vector_mc_to_lc (normal, lc_normal);
	  XglIsqrt::normalize (lc_normal);
	  outp.set_normal (lc_normal);
      }

   } // compute normal
   
} // eval_corner


