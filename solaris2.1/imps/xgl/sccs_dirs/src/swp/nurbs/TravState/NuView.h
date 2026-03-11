/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUVIEW_H
#define _XGLI_NUVIEW_H

#pragma ident	"@(#)NuView.h	1.11	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuView.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Dec  3 14:04:13 1992 by Leon Shirman
 * Last Modified: Tue Mar 17 16:36:37 1992 by Leon Shirman
 *
 * < General description goes here > 
 *
 ************************************************************************/

#include "NuGeomUtil.h"

class XglNuBasis;
class XglIntArr;
class XglNuPoint;


class XglNuView {
   
 protected:
   
   float            inv_model_norm;	// 1 / norm of modeling xform
   
   float  	    prpz;               // Z coord of prp
   float  	    dist_prp_front;     // Distance from prp to front plane
   float  	    backz;              // Z coord of the back plane
   float	    scale_factor;	// for parallel views only
   float	    inv_comb_scale;	// for patch combination check
   float	    xy_max;	        // deviation from Z on Z=0 plane
   float	    backwin_min_size;	// Back plane window min size
   float	    sxy2, zp2, sz2;	// some auxiliary factors

 public:
   
   XglNuView ();
   ~XglNuView () {};

   // Check if the scale parameters have been computed
   void compute_view_model_params ();

   // Compute NURBS-related parameters
   void compute_view_params ();

   // Find out whether the patch/span is trivially accepted, rejected, or
   // properly clipped
   Xgl_boolean check_clip_vec (XglIntArr& clip_bitvec,
			   Xgl_boolean& do_it,
			   int totbit);
   
   // Do model clip testing.  Returns TRUE if rejected
   Xgl_boolean model_clip_test (XglNuBasis *mc_ctrl, Xgl_boolean& do_it);

   // View clip testing.  Returns TRUE if rejected
   Xgl_boolean view_clip_test (XglNuBasis *cc_ctrl,
			   XglIntArr *clip_bitvec,
			   Xgl_boolean& do_it,
			   Xgl_boolean& do_subdiv);
      
   // Same for 2D clip testing (2D NURBS curves only)
   Xgl_boolean view_clip_test2d (XglNuBasis *cc_ctrl,
			         XglIntArr *clip_bitvec,
			         Xgl_boolean& do_it);
   
   // Perform face culling.  Return TRUE if rejected (wrongfacing)
   Xgl_boolean normal_cone_test (Xgl_nu_normal_cone *normal_cone,
			         Xgl_boolean& do_it,
				 Xgl_boolean& do_silh,
				 int& face_flag);
   
   // Compute the scale factor from DC to WC for a given patch/span
   float mc_scale (XglNuBasis *lc_basis, 
		   XglIntArr *clipvec,
		   Xgl_boolean& do_subdiv);
   
   Xgl_boolean scale_1x1 (XglNuBasis *mc_ctrl, float patchsize,
		      float& factor, float& inv_comb_scale);
   
   void compute_scale (float zd, float hxy, float& factor);

   // Compute the view direction from the current point
   void compute_viewdir (Xgl_pt_f3d& curpt, Xgl_pt_f3d& viewdir);
   
   // Utility routines
   float mat_norm (float, float, float, float, float);

   int cone_faceness (Xgl_nu_normal_cone *normal_cone,
		      Xgl_pt_f3d& dir_front,
		      Xgl_pt_f3d& dir_back);
   
};

#endif  /* _XGLI_NUVIEW_H */
