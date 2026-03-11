/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTEPCURVE_H
#define _XGLI_NUSTEPCURVE_H

#pragma ident	"@(#)NuStepCurve.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStepCurve.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jun  7 10:36:30 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jun 18 18:14:14 1992 by Leon Shirman
 *
 * Step Analysis class for curves
 *
 ************************************************************************/

#include "NuStepAnal.h"
class XglNuSpanNurb;

class XglNuStepCurve : public XglNuStepAnal {
   
 public:
   
   // constructors
   XglNuStepCurve() {};
   virtual ~XglNuStepCurve();
   
   // Get the # of steps
   void get_num (XglNuSpanNurb *nspan, int& nsteps);
   
   // Get the # of steps using VDC method (for non-canonical views)
   void vdc_get_num (XglNuSpanNurb *nspan, int& nsteps);
   
 protected:

   // Given derivative bounds, and a scale factor, compute # steps
   // for both size and deviation criteria
   void compute_evals (float d1, float d2, int& nsteps);

   // Relative approx criteria maps to VDC
   float relative_map_size (float val);
   float relative_map_dev (float val);
};


#endif  /* _XGLI_NUSTEPCURVE_H */
