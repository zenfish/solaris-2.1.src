/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_KNOT_H
#define _XGLI_KNOT_H

#ident	"@(#)NuKnotArr.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuKnotArr.h	1.1	92/05/12 SMI"
//

/************************************************************************
 *
 * File: NuKnotArr.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Oct 16 10:21:42 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 12 15:35:12 1992 by Srikanth Subramaniam
 *
 * Defines a knot, and a knot sequence.
 *
 * The knot is represented as a breakpoint and its multiplicity. This
 * representation is useful in converting a B-spline into Bezier pieces.
 *
 * A knot vector is represented as an array of knots.
 * 
 * XglArr ---> KnotArray
 *
 * The class can also dump out a flat knot sequence, collapse a flat sequence.
 *
 * When a XglNuKnotArr is constructed from a flat sequence, we assume that the
 * end knots of the flat sequence have multiplicity (order). But for our
 * purposes, the XglNuKnotArr has end multiplicities (order-1).
 *
 ************************************************************************/


// Includes

#include "NuGeomUtil.h"
#include "ArrTp.h"


// Single knot

typedef struct {

   float val;	// Xgl_nu_knot value
   int mult;	// Xgl_nu_knot multiplicity

} Xgl_nu_knot;



// These are used only for SurfTool interface
const int XGL_NU_MAX_KNOTS = 100;
typedef Xgl_nu_knot Xgl_nu_knot_arr[XGL_NU_MAX_KNOTS];


// Xgl_nu_knot vector

class XglNuKnotArr : public XglArr {

 public:

      ARRAY_MEMBERS (XglNuKnotArr, Xgl_nu_knot)

      /* Collapse flat float array into a knot array */
      XglNuKnotArr ( XglFloatArr& flat);

      /* Find whether a flat knot sequence is non-decreasing */
      static void check_non_dec (XglFloatArr& flat, Xgl_nu_error_enum err);
       
      /* Write out the breakpoints into a flat knot sequence */
      void flat_sequence ( XglFloatArr& fknots );

      /* Return the sum of multiplicities of breakpoints */
      int sum_multiplicities ();

      /* Find the interval "[)" in which a particular knot value lies */
      Xgl_boolean find_interval ( float val, int& interval );

      /* Compare two knot values */       
      static int compare_val (void *knot1, void *knot2);
       
#ifdef XGL_DBG_NURBS
      /* write out knots in sof format */
      void sof_write (ofstream&);
#endif

};



#endif  /* _XGLI_KNOT_H */
