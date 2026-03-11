/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTEPTCURVE_H
#define _XGLI_NUSTEPTCURVE_H

#pragma ident	"@(#)NuStepTCurve.h	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuStepTCurve.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jan 31 17:40:16 1992 by Srikanth Subramaniam
 * Last Modified: Mon Mar  9 14:46:11 1992 by Srikanth Subramaniam
 *
 * This class handles specification and computation of step size for
 * the Bezier pieces of a trimming curve. For each trimming curve, there
 * is an instance.
 *
 * There are basically two approximation criteria for trim curves:
 * (1) STATIC (constant parametric subdivision between knots)
 * (2) DYNAMIC (computed based on dynamic steps sizes of the patch)
 *
 * In case of STATIC, the user specifies a fixed number of steps
 * In case of DYNAMIC, the user specifies a RELATIVE value between 0 and 1,
 * which is mapped to size threshold in parameter space. The greater of the
 * # steps computed this way, and by considering patch step sizes, is used.
 *
 ************************************************************************/

#include "NuGeomUtil.h"
#include "NuThresholds.h"
class XglNuSegBez;


class XglNuStepTCurve {

 public:

   // Constructors
   XglNuStepTCurve ();
   XglNuStepTCurve (Xgl_trim_curve_approx type1,  // Type
		    float val1);                  // static # steps, or
                                                  // dynamic RELATIVE val
   virtual ~XglNuStepTCurve();

   
   // Inquire
   Xgl_boolean is_dynamic()
       { return (type == XGL_TRIM_CURVE_VIEW_DEPENDENT); }
   Xgl_boolean is_static()
       { return (type == XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS); }

   // Compute step size based on a static criteria, and given parameter
   // range for the Bezier trim curve
   int get_nsteps_static (float trimrange);

   // Compute a threshold in param space based on a user-supplied RELATIVE
   // approx value
   float get_size_threshold ();
       
   // Compute step size based on curve geometry, and step sizes of patch
   // Return the greater of this and the step size based
   // on user-supplied RELATIVE value.
   static int get_nsteps_dynam (float size_threshold, // based on RELATIVE
				float deriv_bound,    // derivative bound
				float surf_step_u,    // patch
				float surf_step_v);   //  step sizes

   
 protected:
   
   Xgl_trim_curve_approx type;               // Approx type

   float val;			             // static # steps, or
                                             // dynamic RELATIVE val
   
};


#endif  /* _XGLI_NUSTEPTCURVE_H */
