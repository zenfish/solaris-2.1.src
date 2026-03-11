/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStepSurf.cc	1.14	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStepSurf.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jun 10 13:44:13 1992 by Srikanth Subramaniam
 * Last Modified: Mon Oct 12 18:34:19 1992 by Leon Shirman
 *
 * Routines for step size determination for surfaces
 *
 ************************************************************************/

#include "NuStepSurf.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuBasisBiBez.h"
#include "NuContext.h"
#include "NuThresholds.h"
#include <math.h>


//
// These are the constants for mapping relative criteria approx
// value to the VDC space.  The A, B, C samples correspond to
// 0, 0.5, and 1 values.
//
static const float XGL_NU_QA_SIZE = 0.25;
static const float XGL_NU_QB_SIZE = 0.07;
static const float XGL_NU_QC_SIZE = 0.01;
static const float XGL_NU_QA_DEV = 0.05;
static const float XGL_NU_QB_DEV = 0.007;
static const float XGL_NU_QC_DEV = 0.0002;

//
// Constant to multiply number of steps for relative criteria
// if the patch is very small
//
static const float XGL_NU_RC_MULT = 1.5;
static const float XGL_NU_RC_START = 0.2;     // ratio to start using rescaling
static const float XGL_NU_RC_INV_START = 5.0; // its inverse

// Ratio to increase tessellation for silhouette edges
static const float XGL_NU_SIL_INCR_TESS_RATIO = 1.5;


XglNuStepSurf::XglNuStepSurf ()
{
}

XglNuStepSurf::~XglNuStepSurf ()
{
}


//
// Perform step size determination using MC points. Transform only one ctrl
// point to LC, and check whether the result is 1X1.
// If the patch is not 1X1, the step size determination may still be valid
// for parallel projection.
//

Xgl_boolean XglNuStepSurf::check_1X1 (XglNuCtrlPatch *ctrl_patch,
				      int& u_nsteps, int& v_nsteps,
				      float& u_steplen, float& v_steplen,
				      Xgl_boolean& valid)
{
   u_steplen = v_steplen = 500.0;	// just set to some big bogus value 
   
   if (type == XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS) {
      u_nsteps = (approx_val < 1.0) ? 1 : (int) (approx_val + 0.9);
      v_nsteps = (approx_val2 < 1.0) ? 1 : (int) (approx_val2 + 0.9);
      u_nsteps = get_clamped_num (u_nsteps);
      v_nsteps = get_clamped_num (v_nsteps);
      valid = TRUE;
      return (u_nsteps == 1 && v_nsteps == 1);
   }

   if (CONTEXT->is_canonical() == FALSE) {
      
      // view non-canonical, so don't bother checking
      valid = FALSE;
      return FALSE;
   }

   float inv_comb_scale;
   XglNuCtrlCompile *ctrl_compile = ctrl_patch->ctrl_compile;
   XglNuBasisBiBez *mc_ctrl = ctrl_compile->inq_mc_ctrl();
   if (CONTEXT->nurbsview->scale_1x1 ((XglNuBasis *)mc_ctrl,
				      ctrl_compile->inq_extent(),
				      scale, inv_comb_scale)) {
      
      // Potentially 1x1.  Get the estimated # steps
      if (type_bitvec & XGL_NU_CRIT_WC_MASK) {
	 scale = 1.0;
	 compute_num (ctrl_patch, u_nsteps, v_nsteps);
	 valid = TRUE;
	 return (u_nsteps == 1 && v_nsteps == 1);
      }
      else if (type_bitvec & XGL_NU_CRIT_DC_MASK)
	 scale *= dc_ratio;
      
      compute_num (ctrl_patch, u_nsteps, v_nsteps);
      
      float du, dv;
      ctrl_compile->inq_deriv_bounds (du, dv);
      
      // Compute length of step for patch combination check
      inv_comb_scale = inv_comb_scale / dc_ratio;
      u_steplen = du * inv_comb_scale;
      v_steplen = dv * inv_comb_scale;
      
      if (u_nsteps == 1 && v_nsteps == 1) {
	 valid = TRUE;
	 return TRUE;
      }
      else {
	 if (! CONTEXT->is_perspective())
	     valid = TRUE;
	 else
	     // will have to redo step determination
	     valid = FALSE;
	 return FALSE;
      }
      
   } // if potentially 1X1
   
   else {
      valid = FALSE;
      return FALSE;
   }
   
}



void
XglNuStepSurf::get_num (XglNuCtrlPatch *ctrl_patch,
			int& u_nsteps, int& v_nsteps,
		        Xgl_boolean& do_subdiv)
{
   if (type == XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS) {
       u_nsteps = (approx_val < 1.0) ? 1 : (int) (approx_val + 0.9);
       v_nsteps = (approx_val2 < 1.0) ? 1 : (int) (approx_val2 + 0.9);
       u_nsteps = get_clamped_num (u_nsteps);
       v_nsteps = get_clamped_num (v_nsteps);
       return;
   }

   // Check if the order of the rational is too high
   XglNuBasisBiBez *lc_ctrl = ctrl_patch->inq_lc_ctrl();
   if (((lc_ctrl->inq_rat() == XGL_NU_RATIONAL) &&
       ((lc_ctrl->u_order() > XGL_NU_MAX_SURF_RAT_DYN_ORD) ||
        (lc_ctrl->v_order() > XGL_NU_MAX_SURF_RAT_DYN_ORD))) ||
       ((lc_ctrl->inq_rat() == XGL_NU_NONRATIONAL) &&
       ((lc_ctrl->u_order() > XGL_NU_MAX_SURF_POLY_DYN_ORD) ||
        (lc_ctrl->v_order() > XGL_NU_MAX_SURF_POLY_DYN_ORD)))) {

      ERROR->error (XGL_NE_SURF_ORDER_HIGH_FOR_DYNAM_CRIT,
		    "XglNuStepSurf::get_num");
      ERROR->recover (XGL_NE_SURF_USE_CONST_CRIT);
      
      u_nsteps = v_nsteps = XGL_NU_DEF_NUM_STEPS;
      return;
   }

   // Compute the scale for the threshold
   if ((type_bitvec & XGL_NU_CRIT_WC_MASK) == 0) {

      if (CONTEXT->is_canonical() == FALSE) {
	  // view can't be factorized: use VDC derivatives method
	  vdc_get_num (ctrl_patch, u_nsteps, v_nsteps);
	  return;
       }

       scale = CONTEXT->nurbsview->mc_scale (
			      (XglNuBasis *)lc_ctrl,
			      ctrl_patch->inq_clipvec(), 
			      do_subdiv);
      
       if (type_bitvec & XGL_NU_CRIT_DC_MASK)
	   scale *= dc_ratio;
   }
   else
       scale = 1.0;

   // Compute the step size based on scale and derivative bounds

   compute_num (ctrl_patch, u_nsteps, v_nsteps);

   // Make sure subdivision is done only if #steps is big enough
   if (do_subdiv && (u_nsteps * v_nsteps < XGL_NU_SUBDIV_PROD_STEPS))
       do_subdiv = FALSE;
}
void
XglNuStepSurf::compute_num (XglNuCtrlPatch *ctrl_patch,
			   int& u_nsteps, int& v_nsteps)
{
   
   // Find the # steps according to size and deviation criteria
   float du, dv, duu, dvv, duv;
   ctrl_patch->ctrl_compile->inq_deriv_bounds (du, dv, duu, dvv, duv);
   
   float u_numsteps, v_numsteps;
   compute_evals (du, dv, duu, dvv, duv, u_numsteps, v_numsteps);

   // Increase the tessellation for silhoutte edges, if needed
   if (CONTEXT->incr_silh_tess() &&
       (ctrl_patch->inq_viewflags() & XGLI_PROCESS_FLAG_SIL_EDGE)) {

      u_numsteps *= XGL_NU_SIL_INCR_TESS_RATIO;
      v_numsteps *= XGL_NU_SIL_INCR_TESS_RATIO;
   }

   // Get an optimal # steps based on type of criteria
   u_nsteps = get_optimal_num ((int) u_numsteps);
   v_nsteps = get_optimal_num ((int) v_numsteps);

   if (u_nsteps <= 1)
       u_nsteps = (v_nsteps > 2) ? 2 : 1;
   if (v_nsteps <= 1)
       v_nsteps = (u_nsteps > 2) ? 2 : 1;

} // compute_num



void
XglNuStepSurf::compute_evals (float du, float dv,
			     float duu, float dvv, float duv,
			     float& u_numsteps, float& v_numsteps)
{
   float Td_size_u, Td_size_v, Td_dev;
   float u_numsteps_size, v_numsteps_size;
   float u_numsteps_dev, v_numsteps_dev;
   
   if (type_bitvec & XGL_NU_CRIT_SIZE_MASK) {
       Td_size_u = scale * approx_val;
       Td_size_v = scale * approx_val2;
       u_numsteps = du / Td_size_u;
       v_numsteps = dv / Td_size_v;
   }

   else if (type_bitvec & XGL_NU_CRIT_DEV_MASK) {

       Td_dev = scale * approx_val;
       
       compute_evals_dev (duu, dvv, duv, Td_dev,
			  u_numsteps, v_numsteps);
       
   }

   else {		// Relative type

       if (type == XGL_CURVE_RELATIVE_DC) {
	  // The VDC scale is computed for default screen size,
	  // so readjust the scale to the actual screen size
	  scale *= (XGL_NU_DEFAULT_SCREEN_SIZE * dc_ratio);
       }
       else {  // relative in VDC, WC
	  // Multiply scale by the size of VDC window
	  scale *= vdc_size;
       }

       float Td_size = scale * relative_map_size (approx_val);
       u_numsteps_size = du / Td_size;
       v_numsteps_size = dv / Td_size;

       Td_dev = scale * relative_map_dev (approx_val);
       compute_evals_dev (duu, dvv, duv, Td_dev,
			  u_numsteps_dev, v_numsteps_dev);

       // Find the ratio of the size of the patch to the screen size
       float ratio = XGL_MIN (du / scale, dv / scale);

       // Interpolate the ratio between 1 and XGL_NU_RC_MULT
       if (ratio >= XGL_NU_RC_START)
	   ratio = 1.0;
       else
	   ratio = XGL_NU_RC_MULT - XGL_NU_RC_INV_START * (XGL_NU_RC_MULT - 1.0) * ratio;
	   
       u_numsteps = XGL_MAX (u_numsteps_size, u_numsteps_dev) * ratio;
       v_numsteps = XGL_MAX (v_numsteps_size, v_numsteps_dev) * ratio;
   }
   
} // compute_evals
   
void
XglNuStepSurf::compute_evals_dev (float duu, float dvv, float duv,
				 float Td_dev,
				 float& u_numsteps, float& v_numsteps)
{
   float eps = scale * 1e-3;
   Xgl_boolean uuzero = XGL_IS_ZERO_EPS (duu, eps);
   Xgl_boolean vvzero = XGL_IS_ZERO_EPS (dvv, eps);
   
   if (uuzero && vvzero) {
       u_numsteps = v_numsteps = 0;
   }
   else {

       float k, onebyk;

       if ( !uuzero && !vvzero) {
	   onebyk = sqrt (duu / dvv);
	   k = 1.0 / onebyk;
       }
   
       float term = 0.5 / sqrt (Td_dev);
       if (uuzero || vvzero || 
	   XGL_IS_ZERO_EPS ( ((k < onebyk) ? k : onebyk), 1.e-2 )) {
	       u_numsteps = term * sqrt (duu);
	       v_numsteps = term * sqrt (dvv);
       }
       else {
	   u_numsteps = term * sqrt (duu + duv * k);
	   v_numsteps = term * sqrt (dvv + duv * onebyk);
       }
    }
}

void
XglNuStepSurf::vdc_get_num (XglNuCtrlPatch *ctrl_patch, int& u_nsteps, int& v_nsteps)
{
    XglNuBasisBiBez *mc_basis = ctrl_patch->ctrl_compile->inq_mc_ctrl ();

    STATIC_ARRAY (XglNuBasisBiBez, vdc_basis);
    STATIC_ARRAY (XglNuBasisBiBez, temp_basis);
    STATIC_ARRAY (XglNuBasisBiBez, deriv_elev);

    // Set proper point dimensions
    vdc_basis.set_order (4, XGL_NU_RATIONAL, mc_basis->u_order(), mc_basis->v_order());
    mc_basis->set_pt_dim_rat ();
    
    // Transform the ctrl points to VDC 
    mc_basis->transform (CONTEXT->inq_VM(), vdc_basis, FALSE);

    // Optimization for faster derivative computation
    // VDC basis is always rational
    XglNuBasisBiBez *vdc_ctrl = &vdc_basis;
    
    if (vdc_ctrl->small_weights()) {

       // Optimization for faster derivative computation
       vdc_ctrl->degelev (2, deriv_elev);
       deriv_elev.wdivide ();
       vdc_ctrl = &deriv_elev;
    }

    vdc_ctrl->deriv_u (temp_basis);
    float du = temp_basis.bound();

    vdc_ctrl->deriv_v (temp_basis);
    float dv = temp_basis.bound();

    vdc_ctrl->deriv_uu (temp_basis);
    float duu = temp_basis.bound();

    vdc_ctrl->deriv_vv (temp_basis);
    float dvv = temp_basis.bound();

    vdc_ctrl->deriv_uv (temp_basis);
    float duv = temp_basis.bound();

    if (type_bitvec & XGL_NU_CRIT_DC_MASK) {

	// Multiply derivatives in VDC by screen size
	du = du / dc_ratio;
	dv = dv / dc_ratio;
	duu = duu / dc_ratio;
	dvv = dvv / dc_ratio;
	duv = duv / dc_ratio;
    }

    float u_numsteps, v_numsteps;
    scale = 1.0;
    compute_evals (du, dv, duu, dvv, duv, u_numsteps, v_numsteps);

    // Get an optimal # steps 
    u_nsteps = get_optimal_num ((int) u_numsteps);
    v_nsteps = get_optimal_num ((int) v_numsteps);

    if (u_nsteps <= 1)
       u_nsteps = (v_nsteps > 2) ? 2 : 1;
    if (v_nsteps <= 1)
       v_nsteps = (u_nsteps > 2) ? 2 : 1;

}


//
// These functions map the 'quality' number (0 to 1) to size
// or deviation threshold in VDC.  The function is two linear
// pieces between (0,A) and (0.5,B) and (0.5,B) and (1,C)
//
float
XglNuStepSurf::relative_map_size (float val)
{
    if (val < 0.5)
	return (2.0 * (XGL_NU_QB_SIZE - XGL_NU_QA_SIZE) * val + XGL_NU_QA_SIZE);
    else
	return (2.0 * (XGL_NU_QC_SIZE - XGL_NU_QB_SIZE) * val + 2.0 * XGL_NU_QB_SIZE - XGL_NU_QC_SIZE);
    }

float
XglNuStepSurf::relative_map_dev (float val)
{
    if (val < 0.5)
	return (2.0 * (XGL_NU_QB_DEV - XGL_NU_QA_DEV) * val + XGL_NU_QA_DEV);
    else
	return (2.0 * (XGL_NU_QC_DEV - XGL_NU_QB_DEV) * val + 2.0 * XGL_NU_QB_DEV - XGL_NU_QC_DEV);
}

