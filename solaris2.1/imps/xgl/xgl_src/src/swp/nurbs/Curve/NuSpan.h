/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSPAN_H
#define _XGLI_NUSPAN_H

#pragma ident	"@(#)NuSpan.h	1.9	92/10/23 SMI"	/* SOURCE	*/

 
/************************************************************************
 *
 * File: NuSpan.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 17:02:39 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 12 16:22:37 1992 by Srikanth Subramaniam
 *
 * A XglNuSpan is a single Bezier piece. This class is a general base class. The
 * object-space Bezier piece class is derived.
 *
 *   XglNuSpan ---> XglNuSpanNurb
 *
 * 
 ************************************************************************/

// Includes

#include "NuGeomUtil.h"
class XglNuBasisUniBez;
class XglNuPointArr;
class XglNuPoint;
class XglNuPtF2dArr;




class XglNuSpan {

   public:

      // Constructors & Destructors

      XglNuSpan (); 
      virtual ~XglNuSpan ();
     
      // Compile-time: Set the control points for an already allocated Span
      void set_order (const int dim, const Xgl_nu_rat rat, const int order);
      void set_points ( XglNuPointArr& ctrl1 );
      void set_point (int index, XglNuPoint& point);

      // Set the control points of first or second part of a
      // subdivided segment at some parametric value
      void reset_points (float val, Xgl_boolean first);

      // Compile graphical information
      virtual void compile ();

      float inq_trimrange () { return trimrange; };
      XglNuBasisUniBez *inq_mc_ctrl () { return ctrl; };
      XglNuBasisUniBez *inq_ctrl ()    { return ctrl; };
      
      
      // Set and inquire is_disjoint flag
      void set_disjoint ()    { is_disjoint = TRUE; };
      Xgl_boolean inq_disjoint () { return is_disjoint; };

      
   protected:

      XglNuBasisUniBez *ctrl;	// control points
      
      int nsteps;               // # steps
      float trimrange;		// ratio (tmax-tmin)
      
      Xgl_boolean is_disjoint;      // Is this segment disjoint from the next?

}; // class Span


#endif  /* _XGLI_NUSPAN_H */
