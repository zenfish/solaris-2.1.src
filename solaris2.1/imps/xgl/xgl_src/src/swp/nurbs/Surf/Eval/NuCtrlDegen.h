/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUCTRLDEGEN_H
#define _XGLI_NUCTRLDEGEN_H

#pragma ident	"@(#)NuCtrlDegen.h	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuCtrlDegen.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jan 14 14:50:03 1992 by Srikanth Subramaniam
 * Last Modified: Thu Mar 12 15:35:59 1992 by Srikanth Subramaniam
 *
 * Contains and handles degeneracies in a patch. Some common cases are:
 *
 * 1. An entire boundary of a patch is collapsed to a point
 * 2. Two adjacent boundaries are collinear
 * 3. Two adjacent rows of control points are the same
 *
 * Detection:
 * The above and other cases are handled by testing the ctrl polygon and normal
 * at the four corners of the patch. Two types of degeneracies are flagged:
 * a. Degenreacy along an entire border
 * b. Degneracy at a particular corner
 *
 * Isolation:
 * Degenerate areas of the patch are trimmed away. The Vregions lying within
 * the "degenerate zone" will be processed in a special way.
 *
 * Processing:
 *
 *
 ************************************************************************/

#include "NuGeomUtil.h"
class XglNuBasisBiBez;


class XglNuCtrlDegen {

 public:

   // constructors
   XglNuCtrlDegen();

   // Given control points and extent of patch, find if there is a degeneracy
   // If there is one, return an instance of this class
   static XglNuCtrlDegen *check_degeneracy (XglNuBasisBiBez *mc_ctrl,
					    float extent);

   // While subdividing a patch with degeneracies,
   // set degeneracies for its four sub-patches
   void subdivide (XglNuCtrlDegen *botleft, XglNuCtrlDegen *topleft,
		   XglNuCtrlDegen *topright, XglNuCtrlDegen *botright);
   
   
   // Are the borders and corners degenerate?
   Xgl_boolean inq_border (Xgl_nu_border_tp border_type)
       { return border[border_type]; }
   Xgl_boolean inq_corner (Xgl_nu_corner_tp corner_type)
       { return corner[corner_type]; }

   // Does a given U-V point lie on a degeneracy?
   Xgl_boolean pt_is_degenerate (Xgl_pt_f2d& param_pt);
   
 protected:

   // These are sub-functions of check_degeneracy
   static Xgl_boolean check_corners (XglNuBasisBiBez *mc_ctrl,    // ctrl pts
				     Xgl_boolean corner_norm[4],  // output
				     Xgl_boolean border_end[4][2],// output
				     float eps_ctrl,          // epsilons to
				     float eps_norm);         //  use

   static void set_degeneracy (XglNuCtrlDegen *degen,        // Instance
			       XglNuBasisBiBez *mc_ctrl,     // ctrl pts
			       Xgl_boolean corner_norm[4],   // Corner
			       Xgl_boolean border_end[4][2], //  info
			       float eps_ctrl,               // epsilons
			       float eps_norm);              //  to be used

   
   Xgl_boolean border[4];   // XGL_NU_LEFT, XGL_NU_RIGHT,
                            // XGL_NU_TOP, XGL_NU_BOTTOM


   Xgl_boolean corner[4];   // XGL_NU_LEFT_BOTTOM, XGL_NU_LEFT_TOP,
			    // XGL_NU_RIGHT_BOTTOM, XGL_NU_RIGHT_TOP

};


#endif  /* _XGLI_NUCTRLDEGEN_H */
