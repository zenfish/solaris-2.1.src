/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStepAnal.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStepAnal.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jun  7 10:54:27 1992 by Srikanth Subramaniam
 * Last Modified: Mon Oct 12 14:30:40 1992 by Leon Shirman
 *
 * Initialization routines for Step Analysis class
 *
 ************************************************************************/

// includes
#include "NuStepAnal.h"
#include "NuThresholds.h"



// Static variables

const int XGL_NU_EVAL_NUM_SIZE = 67;	    // array size for #evals mapping
typedef int	Xgl_nu_eval_num [XGL_NU_EVAL_NUM_SIZE];
static Xgl_nu_eval_num evaltable = {        // Mapping for eval numbers
#include "NuEvalNum.h"
};


XglNuStepAnal::XglNuStepAnal ()
{
   init (1, 64, 1., 500., XGL_CURVE_RELATIVE_DC, 0.5, 10.);
}

XglNuStepAnal::~XglNuStepAnal ()
{
}


void
XglNuStepAnal::init (int min_tess1, int max_tess1,
		     float vdc_min, float dc_max,
		     Xgl_curve_approx type1, float appval, float appval2)
{
   approx_val = appval;
   approx_val2 = appval2;
   type = type1;
   min_tess = min_tess1;
   max_tess = max_tess1;
   vdc_size = vdc_min;
   dc_ratio = vdc_min / dc_max;

   // Construct the bit vector describing the type
   switch (type) {
   case XGL_CURVE_METRIC_WC:
       type_bitvec = 01;
       break;
   case XGL_CURVE_METRIC_VDC:
       type_bitvec = 02;
       break;
   case XGL_CURVE_METRIC_DC:
       type_bitvec = 04;
       break;
   case XGL_CURVE_CHORDAL_DEVIATION_WC:
       type_bitvec = 010;
       break;
   case XGL_CURVE_CHORDAL_DEVIATION_VDC:
       type_bitvec = 020;
       break;
   case XGL_CURVE_CHORDAL_DEVIATION_DC:
       type_bitvec = 040;
       break;
   // Treat all relative criteria as if in VDC 
   case XGL_CURVE_RELATIVE_WC:
   case XGL_CURVE_RELATIVE_VDC:
   case XGL_CURVE_RELATIVE_DC:
       type_bitvec = 0100;
       break;
   case XGL_CURVE_UNUSED:
   case XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS:
   default:
       type_bitvec = 0;
       break;
   }
}

//
// Get the optimal numbet of steps from the corresponding entry in the
// evaltable array.  Make sure this number doesn't exceed the maximum
//
int
XglNuStepAnal::get_optimal_num (int num_steps)
{
   if (num_steps < XGL_NU_EVAL_NUM_SIZE)
       num_steps = evaltable[num_steps];

   return get_clamped_num (num_steps);
}

//
// Return the number between XGL_MIN and XGL_MAX number of steps
//
int
XglNuStepAnal::get_clamped_num (int num_steps)
{
   if (num_steps < min_tess)
       return min_tess;
   if (num_steps > max_tess)
       return max_tess;

   return num_steps;
}
       
