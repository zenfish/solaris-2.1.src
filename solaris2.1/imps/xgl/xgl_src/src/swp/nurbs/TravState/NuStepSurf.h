/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTEPSURF_H
#define _XGLI_NUSTEPSURF_H

#pragma ident	"@(#)NuStepSurf.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuStepSurf.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jun 10 13:41:21 1992 by Srikanth Subramaniam
 * Last Modified: Fri Mar 13 14:55:29 1992 by Leon Shirman
 *
 * Step Analysis class for surfaces
 *
 ************************************************************************/

#include "NuStepAnal.h"
class XglNuCtrlPatch;

// Don't subdivide if usteps * vsteps < than this number
const int XGL_NU_SUBDIV_PROD_STEPS = 500;


class XglNuStepSurf : public XglNuStepAnal {
   
 public:
   
   // constructors
   XglNuStepSurf();
   virtual ~XglNuStepSurf();
   
   // Check whether the patch is potentially 1X1 by looking only at
   // the WC points
   Xgl_boolean check_1X1 (XglNuCtrlPatch *ctrl_patch, 
		          int& u_nsteps, int& v_nsteps,
		          float& u_steplen, float& v_steplen,
		          Xgl_boolean& valid);
   
   // Get the # of steps
   void get_num (XglNuCtrlPatch *ctrl_patch, int& u_nsteps, int& v_nsteps,
		 Xgl_boolean& do_subdiv);
   
   // Get the # of steps by VDC method (for non-factorizable views)
   void vdc_get_num (XglNuCtrlPatch *ctrl_patch, int& u_nsteps, int& v_nsteps);
   
 protected:

   // Given the scale, return the # steps
   void compute_num (XglNuCtrlPatch *ctrl_patch,
		    int& u_nsteps, int& v_nsteps);
   
   // Given derivative bounds, and a scale factor, compute # steps
   // for both size and deviation criteria
   void compute_evals (float du, float dv, float duu, float dvv, float duv,
		       float& u_nsteps, float& v_nsteps);
   void compute_evals_dev (float duu, float dvv, float duv,
			   float dev_thres,
		           float& u_nsteps, float& v_nsteps);
   
   // Relative approx criteria maps to VDC
   float relative_map_size (float val);
   float relative_map_dev (float val);
};



#endif  /* _XGLI_NUSTEPSURF_H */
