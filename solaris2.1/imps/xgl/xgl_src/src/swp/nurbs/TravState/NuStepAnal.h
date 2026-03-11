/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTEPANAL_H
#define _XGLI_NUSTEPANAL_H

#pragma ident	"@(#)NuStepAnal.h	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuStepAnal.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jun  7 10:48:47 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb  5 14:53:57 1992 by Leon Shirman
 *
 * Type definitions for various approximation criteria
 *
 ************************************************************************/

#include "NuGeomUtil.h"
#include "NuSmallXgl.h"

// Bit masks for step criteria type
const int XGL_NU_CRIT_WC_MASK = 011;
const int XGL_NU_CRIT_DC_MASK = 044;
const int XGL_NU_CRIT_SIZE_MASK = 07;
const int XGL_NU_CRIT_DEV_MASK = 070;
const int XGL_NU_CRIT_REL_MASK = 0100;

// Default screen size for relative mapping computatations
const float XGL_NU_DEFAULT_SCREEN_SIZE = 500.0;


class XglNuStepAnal {

 public:

   // constructors
   XglNuStepAnal();
   virtual ~XglNuStepAnal();

   // Set parameters for tessellation
   void init (int min_tess1, int max_tess1,
	      float vdc_min, float dc_max,
	      Xgl_curve_approx type1, float appval, float appval2 = 10.0);
   
 protected:

   // Given the numbers due to size and deviation criteria, return one
   // optimal number
   int get_optimal_num (int num_steps);

   // Return the clamped number of steps (between XGL_MIN and XGL_MAX)
   int get_clamped_num (int num_steps);
   
   float approx_val;		// Approximation values
   float approx_val2;
   Xgl_curve_approx type;		// Type of the criteria
   int type_bitvec;		// Bit vector describing the type
   float vdc_size;              // Size of VDC window for relative VDC crit.
   float dc_ratio;	        // Ratio to multiply scale for DC criteria
   int min_tess;                // Min and XGL_MAX number of steps
   int max_tess;

   float scale;			// Scale factor from VDC to LC

};


#endif  /* _XGLI_NUSTEPANAL_H */
