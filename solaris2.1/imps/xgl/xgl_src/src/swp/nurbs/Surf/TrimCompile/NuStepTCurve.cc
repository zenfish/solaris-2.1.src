/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStepTCurve.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStepTCurve.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jan 31 17:54:11 1992 by Srikanth Subramaniam
 * Last Modified: Fri Aug 14 10:43:09 1992 by Leon Shirman
 *
 * Implementation of TrimCurveStep.
 *
 ************************************************************************/

// includes
#include "NuStepTCurve.h"
#include "NuBasisTrim.h"
#include "Isqrt.h"

static const float XGL_STEP_TCURVE_SCALE = 1.5;
static const float XGL_NU_QA_SIZE = 0.5;
static const float XGL_NU_QB_SIZE = 0.10;
static const float XGL_NU_QC_SIZE = 0.01;



// 
// Constructors
// 

XglNuStepTCurve::XglNuStepTCurve ()
   : type (XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS),
     val (0.)
{
}
   
XglNuStepTCurve::XglNuStepTCurve (Xgl_trim_curve_approx type1,
				  float val1)
   : type (type1), val (val1)
{
}

XglNuStepTCurve::~XglNuStepTCurve ()
{
}



// 
// Compute a static step size based on the static criteria, and a parameter
// range for a Bezier trim curve 

int
XglNuStepTCurve::get_nsteps_static (float trimrange)
{
   if (type != XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS)
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuTrimCurve::get_nsteps_static");

   return (int) (val * trimrange + .5);
}




// 
// Compute a threshold in param space based on a user-supplied RELATIVE
// approx value
// As in the case of NURBS curves (XglNuStepCurve), this function is two
// linear pieces [0,.5], [.5,1.].
//

float
XglNuStepTCurve::get_size_threshold ()
{
    if (val < 0.5)
	return (2.0 * (XGL_NU_QB_SIZE - XGL_NU_QA_SIZE) * val +
		XGL_NU_QA_SIZE);
    else
	return (2.0 * (XGL_NU_QC_SIZE - XGL_NU_QB_SIZE) * val +
		2.0 * XGL_NU_QB_SIZE - XGL_NU_QC_SIZE);
 }



// 
// Compute dynamic step size for a Bezier span of a trim curve, given the
// step sizes of the patch to which it belongs, and the Bezier control points
// We apply the size criteria in param space and set size threshold to 
// length of diagonal of a cell. Compare this with step size obtained using
// user's approx val. Take the finer of the two
//
// N1 = some_K * deriv_bound / t1  [result due to size criteria]
// t1 = sqrt (Su*Su + Sv*Sv)                
//
// N2 = deriv_bound / t2
// t2 = size threshold obtained from user
//
// N = max (N1, N2)
//

int 
XglNuStepTCurve::get_nsteps_dynam (float size_threshold,
				   float deriv_bound,
				   float surf_step_u, float surf_step_v)
{

   float f_nsteps = XGL_STEP_TCURVE_SCALE * deriv_bound *
                    (XglIsqrt::isqrt (surf_step_u * surf_step_u +
				      surf_step_v * surf_step_v));
   int nsteps1 = (int) f_nsteps + 1;

   int nsteps2 = (int) (deriv_bound / size_threshold) + 1;

   return XGL_MAX (nsteps1, nsteps2);
}

