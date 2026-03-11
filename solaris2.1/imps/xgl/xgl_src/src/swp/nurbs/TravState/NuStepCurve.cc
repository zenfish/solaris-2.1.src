/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStepCurve.cc	1.1	92/05/12 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStepCurve.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jun  7 10:42:19 1992 by Srikanth Subramaniam
 * Last Modified: Mon Oct 12 18:34:21 1992 by Leon Shirman
 *
 * Routines for step size determination for curves
 *
 ************************************************************************/

#include "NuStepCurve.h"
#include "NuSpanNurb.h"
#include "NuContext.h"
#include "NuBasisUniBez.h"
#include "NuThresholds.h"
#include <math.h>


// 
// These are the constants for mapping relative criteria approx
// value to the VDC space.  The A, B, C samples correspond to 
// 0, 0.5, and 1 values.
//
static const float XGL_NU_QA_SIZE = 0.25;
static const float XGL_NU_QB_SIZE = 0.04;
static const float XGL_NU_QC_SIZE = 0.005;
static const float XGL_NU_QA_DEV = 0.025;
static const float XGL_NU_QB_DEV = 0.0015;
static const float XGL_NU_QC_DEV = 0.0001;



//
// Constant to multiply number of steps for relative criteria
// if the span is very small
//
static const float XGL_NU_RC_MULT = 2.0;
static const float XGL_NU_RC_START = 0.2;     // ratio to start using rescaling
static const float XGL_NU_RC_INV_START = 5.0; // its inverse


XglNuStepCurve::~XglNuStepCurve ()
{
}


void
XglNuStepCurve::get_num (XglNuSpanNurb *nspan, int& nsteps)
{
   if (type == XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS) {

       // Adjust the number of steps for curve parameter range
       float adj_approx_val = nspan->inq_trimrange() * approx_val;
       nsteps = (adj_approx_val < 1.0) ? 1 : (int) (adj_approx_val + 0.9);
       nsteps = get_clamped_num (nsteps);
       return;
   }

   // Check if the order of the rational is too high
   XglNuBasisUniBez *lc_ctrl = nspan->inq_lc_ctrl();
   if (((lc_ctrl->inq_rat() == XGL_NU_RATIONAL) &&
        (lc_ctrl->order() > XGL_NU_MAX_CURV_RAT_DYN_ORD)) ||
       ((lc_ctrl->inq_rat() == XGL_NU_NONRATIONAL) &&
        (lc_ctrl->order() > XGL_NU_MAX_CURV_POLY_DYN_ORD))) {

      ERROR->error (XGL_NE_CURV_ORDER_HIGH_FOR_DYNAM_CRIT,
		    "XglNuStepCurve::get_num");
      ERROR->recover (XGL_NE_CURV_USE_CONST_CRIT);

      nsteps = XGL_NU_DEF_NUM_STEPS;
      return;
   }

   if ((type_bitvec & XGL_NU_CRIT_WC_MASK) == 0) {

       if (CONTEXT->is_canonical() == 0) {
	   // view can't be factorized: use VDC derivatives method
	   vdc_get_num (nspan, nsteps);
	   return;
       }

       // Compute the scale for the threshold
       Xgl_boolean do_subdiv = FALSE;	// not used here
       scale = CONTEXT->nurbsview->mc_scale ((XglNuBasis *)lc_ctrl,
	   nspan->inq_clipvec(), do_subdiv);
       
       // Divide the scale by screen size if needed
       if (type_bitvec & XGL_NU_CRIT_DC_MASK)
	   scale *= dc_ratio;
   }
   else
       scale = 1.0;


   // Compute the step size based on scale and derivative bounds
   float deriv1_bound, deriv2_bound;
   nspan->inq_deriv_bounds (deriv1_bound, deriv2_bound);
   
   int num_steps;
   compute_evals (deriv1_bound, deriv2_bound, num_steps);

   
   // Get an optimal # steps based on type of criteria
   nsteps = get_optimal_num (num_steps);

}



void
XglNuStepCurve::compute_evals (float d1, float d2, int& num_steps)
{
   float eps = scale * 1e-5;
   
   if (type_bitvec & XGL_NU_CRIT_SIZE_MASK)
       num_steps = (int) (d1 / (scale * approx_val));

   else if (type_bitvec & XGL_NU_CRIT_DEV_MASK) {
       if (XGL_IS_ZERO_EPS (d2, eps))
	   num_steps = 0;
       else
	   num_steps = (int) sqrt (0.125 * d2 / (scale * approx_val));
   }

   else { 		// Relative type
       // Map the approx value to deviation and size in VDC
       float num_steps_size, num_steps_dev;

       if (type == XGL_CURVE_RELATIVE_DC) {
	   // The VDC scale is computed for default screen size,
	   // so readjust the scale to the actual screen size
	   scale *= (XGL_NU_DEFAULT_SCREEN_SIZE * dc_ratio);
       }
       else {  // relative in VDC, WC
	  // Multiply scale by the size of VDC window
	  scale *= vdc_size;
       }

       // Find the ratio of the size of the patch to the screen size
       float ratio = d1 / scale;
       num_steps_size = ratio / relative_map_size (approx_val);

       // Interpolate the ratio between 1 and XGL_NU_RC_MULT
       if (ratio >= XGL_NU_RC_START)
	   ratio = 1.0;
       else
	   ratio = XGL_NU_RC_MULT -
	           XGL_NU_RC_INV_START * (XGL_NU_RC_MULT - 1.0) * ratio;

       if (XGL_IS_ZERO_EPS (d2, eps))
	   num_steps = (int) (num_steps_size * ratio);
       else {
	   num_steps_dev = sqrt (0.125 * d2 /
				 (scale * relative_map_dev (approx_val)));
	   num_steps = (int) (XGL_MAX (num_steps_size, num_steps_dev) * ratio);
       }
   }

} // compute_evals
   


void
XglNuStepCurve::vdc_get_num (XglNuSpanNurb *nspan, int& nsteps)
{
    XglNuBasisUniBez *mc_basis = nspan->inq_mc_ctrl ();
    STATIC_ARRAY (XglNuBasisUniBez, vdc_basis);
    STATIC_ARRAY (XglNuBasisUniBez, temp_basis);
    STATIC_ARRAY (XglNuBasisUniBez, deriv_elev);
    
    // Set proper point dimensions
    vdc_basis.set_order (4, XGL_NU_RATIONAL, mc_basis->order());
    mc_basis->set_pt_dim_rat ();
    
    // Transform the ctrl points to VDC 
    mc_basis->transform (CONTEXT->inq_VM(), vdc_basis, FALSE);

    // VDC basis is always rational
    XglNuBasisUniBez *vdc_ctrl = &vdc_basis;
    if (vdc_ctrl->small_weights()) {

       // Optimization for faster derivative computation
       vdc_ctrl->degelev (2, deriv_elev);
       deriv_elev.wdivide ();
       vdc_ctrl = &deriv_elev;
    }

    vdc_ctrl->deriv (temp_basis);
    float d1 = temp_basis.bound();

    vdc_ctrl->deriv2 (temp_basis);
    float d2 = temp_basis.bound();

    if (type_bitvec & XGL_NU_CRIT_DC_MASK) {

	// Multiply derivatives in VDC by screen size
	d1 = d1 / dc_ratio;
	d2 = d2 / dc_ratio;
    }

    int num_steps;
    scale = 1.0;
    compute_evals (d1, d2, num_steps);

    // Get an optimal # steps based on type of criteria
    nsteps = get_optimal_num (num_steps);
}

//
// These functions map the 'quality' number (0 to 1) to size
// or deviation threshold in VDC.  The function is two linear
// pieces between (0,A) and (0.5,B) and (0.5,B) and (1,C)
//
float
XglNuStepCurve::relative_map_size (float val)
{
    if (val < 0.5)
	return (2.0 * (XGL_NU_QB_SIZE - XGL_NU_QA_SIZE) * val + XGL_NU_QA_SIZE);
    else
	return (2.0 * (XGL_NU_QC_SIZE - XGL_NU_QB_SIZE) * val + 2.0 * XGL_NU_QB_SIZE - XGL_NU_QC_SIZE);
}

float
XglNuStepCurve::relative_map_dev (float val)
{
    if (val < 0.5)
	return (2.0 * (XGL_NU_QB_DEV - XGL_NU_QA_DEV) * val + XGL_NU_QA_DEV);
    else
	return (2.0 * (XGL_NU_QC_DEV - XGL_NU_QB_DEV) * val + 2.0 * XGL_NU_QB_DEV - XGL_NU_QC_DEV);
}
