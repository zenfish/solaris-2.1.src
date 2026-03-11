/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTRIMCURVE_H
#define _XGLI_NUTRIMCURVE_H

#pragma ident	"@(#)NuTrimCurve.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTrimCurve.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 09:34:45 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 19 20:32:59 1992 by Srikanth Subramaniam
 *
 * XglNuTrimCurve is a 2D B-spline curve specially for trimming. In addition
 * to general B-spline curve properties, it has trimming-specific
 * functionality.
 *
 * XglNuPcSpan ---> XglNuTrimCurve
 *
 * 
 ************************************************************************/


// Includes
#include "NuPcSpan.h"
class XglNuStepTCurve;
class XglNuSegTrim;
class XglNuStepTCurve;
typedef XglNuSegTrim *Xgl_nu_trim_segment_ptr;



class XglNuTrimCurve : public XglNuPcSpan {

 public:

   // constructors
   
   XglNuTrimCurve (const int order1, 	          // order
	      XglNuPointArr *deboor1,	          // deBoor pts
	      XglFloatArr *fknots1,                // Flat Xgl_nu_knot sequence
	      float tstart1 = 0.0,               // parameter range
	      float tend1 = 1.0,
	      Xgl_boolean edge_flag = FALSE,             // Edge visibility
	      XglNuStepTCurve *step_anal = NULL);   // approx criteria

   virtual ~XglNuTrimCurve();
      
   virtual void check_input ();
      
   // Compile information
   virtual void compile ();

   // Find the number of segments (Bezier curves / lines) in the curve
   int get_num_segments();
                                 
   // Generate segments
   void gen_segments (Xgl_nu_trim_segment_ptr *& curr_segment);

   // Check continuity with an adjoining trim curve. If not touching,
   // "join" them by generating a new order 2 trim curve between them
   Xgl_boolean check_discontinuity (XglNuTrimCurve *next_curve);

   
 protected:

   Xgl_boolean edge_flag;                  // Is the edge ON?
   XglNuStepTCurve *step_anal;           // Approximation criteria for curve
   
};


#endif  /* _XGLI_NUTRIMCURVE_H */
