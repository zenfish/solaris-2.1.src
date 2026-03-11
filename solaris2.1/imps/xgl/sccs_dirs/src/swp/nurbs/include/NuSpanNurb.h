/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSPAN_H
#define _XGLI_NURBSPAN_H

#ident	"@(#)NuSpanNurb.h 1.1	92/08/03 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuSpanNurb.h	1.2	92/07/17 SMI"
//

 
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



class XglNuSpanNurb : public XglNuSpan {

   public:

      // Constructors & Destructors
      XglNuSpanNurb (); 
      virtual ~XglNuSpanNurb ();

      // Compile graphical information
      void compile ();

      // Perform the pipeline on the span (this includes getting # of steps)
      void pipeline (XglNuSpanNurb *left_span = NULL);
      void pipeline2d (XglNuSpanNurb *left_span = NULL);

      void tessellate ();
      void tessellate2d ();

      // Set the CC and LC storage
      void set_cc_lc_ctrl (XglNuBasisUniBez *cc_ctrl1,
			   XglNuBasisUniBez *lc_ctrl1)
	  { cc_ctrl = cc_ctrl1; lc_ctrl = lc_ctrl1; };

      // Inquire functions for step analysis
      void inq_deriv_bounds (float& deriv1_bound1, float& deriv2_bound1)
	  { deriv1_bound1 = deriv1_bound;
	    deriv2_bound1 = deriv2_bound; };
      
      XglNuBasisUniBez *inq_lc_ctrl () { return lc_ctrl; };
      XglIntArr *inq_clipvec () { return clip_bitvec; };

      // Transform to global B-spline coordinates
      void set_xform (float umin1, float umax1);
      void xform_global (float& local_pt, float& global_pt);
	  
      
   protected:

      // Compute derivative bounds
      void compute_deriv_bounds ();
      
      XglNuBasisUniBez *lc_ctrl;	      // LC control points
      XglNuBasisUniBez *cc_ctrl;           // CC control points

      // Bit vector saying which ctrl points are clipped out
      static XglIntArr *clip_bitvec;
      
      // Derivative bounds
      float deriv1_bound;
      float deriv2_bound;

      Xgl_boolean is_rejected;	// Is the span trivially clipped?

      // View flags for performance
      unsigned int view_flags;

      float umin, urange;               // Position in global B-spline

   
   private:

}; // class XglNuSpanNurb


#endif  /* _XGLI_NURBSPAN_H */
