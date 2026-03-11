/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSPANNURB_H
#define _XGLI_NUSPANNURB_H

#pragma ident	"@(#)NuSpanNurb.h	1.14	92/10/23 SMI"	/* SOURCE	*/

 
/************************************************************************
 *
 * File: NuSpanNurb.h
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 23 16:58:50 1991 by Leon Shirman
 * Last Modified: Thu Dec  5 18:03:59 1991 by Leon Shirman
 *
 * Bezier curve belonging to a NURBS curve
 *
 * XglNuSpan ---> XglNuSpanNurb
 *
 *
 ***********************************************************************/


// Includes
#include "NuSpan.h"
class XglNuBasisUniBez;
class XglIntArr;
class XglNuWireGcache;



class XglNuSpanNurb : public XglNuSpan {

   public:

      // Constructors & Destructors
      XglNuSpanNurb ();
      virtual ~XglNuSpanNurb ();

      // Compile graphical information
      virtual void compile ();

      // Perform the pipeline on the span (this includes getting # of steps)
      virtual Xgl_boolean pipeline (int& nsteps1,
				    XglNuSpanNurb *left_span = NULL,
				    Xgl_nu_gcache_mode gc_mode
				    = XGL_NU_GCACHE_DYNAMIC);
      virtual Xgl_boolean pipeline2d (int& nsteps1,
				      XglNuSpanNurb *left_span = NULL,
				      Xgl_nu_gcache_mode gc_mode
				      = XGL_NU_GCACHE_DYNAMIC);

      virtual void init_tess_changed ();
      virtual void set_num_steps (int nsteps1, Xgl_boolean is_rejected1);

      virtual void tessellate (Xgl_boolean is_3d = TRUE,
			       Xgl_nu_gcache_mode gc_mode
			       = XGL_NU_GCACHE_DYNAMIC);

      // Set the CC and LC storage
      void set_cc_lc_ctrl (XglNuBasisUniBez *cc_ctrl1,
			   XglNuBasisUniBez *lc_ctrl1)
	  { cc_ctrl = cc_ctrl1; lc_ctrl = lc_ctrl1; };

      // Inquire functions for step analysis
      void inq_deriv_bounds (float& deriv1_bound1, float& deriv2_bound1)
	  { deriv1_bound1 = deriv1_bound;
	    deriv2_bound1 = deriv2_bound; };
      
      XglNuBasisUniBez *inq_lc_ctrl() { return lc_ctrl; };
      XglIntArr *inq_clipvec()        { return clip_bitvec; };
      Xgl_boolean inq_rejected()      { return is_rejected; };
      
      // Transform to global B-spline coordinates
      void set_xform (float umin1, float umax1);
      void xform_global (float& local_pt, float& global_pt);

      // Initialize clip vector
      static void init_clipvec (int dim);

      // Set the gcache.
      void set_gcache (XglNuWireGcache *gcache1) { gcache = gcache1; }
      XglNuWireGcache *inq_gcache ()             { return gcache;    }

      
      
   protected:

      // Compute derivative bounds
      virtual void compute_deriv_bounds ();

      // 2D and 3D tessellation
      virtual void tessellate3d (Xgl_nu_gcache_mode gc_mode);
      virtual void tessellate2d (Xgl_nu_gcache_mode gc_mode);

      XglNuBasisUniBez *lc_ctrl;	      // LC control points
      XglNuBasisUniBez *cc_ctrl;           // CC control points

      // Bit vector saying which ctrl points are clipped out
      static XglIntArr *clip_bitvec;

      // Pointer to the wireframe gcache
      XglNuWireGcache *gcache;
      
      // Derivative bounds
      float deriv1_bound;
      float deriv2_bound;

      Xgl_boolean is_rejected;	// Is the span trivially clipped?
      Xgl_boolean tess_changed; // Has the tessellation changed?

      // View flags for performance
      unsigned int view_flags;

      float umin, urange;               // Position in global B-spline

   
   private:

}; // class XglNuSpanNurb


#endif  /* _XGLI_NUSPANNURB_H */
