/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPCSPAN_H
#define _XGLI_NUPCSPAN_H

#pragma ident	"@(#)NuPcSpan.h	1.15	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuPcSpan.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 17:02:36 1992 by Srikanth Subramaniam
 * Last Modified: Mon Dec  9 14:33:55 1992 by Srikanth Subramaniam
 *
 * A XglNuPcSpan in a B-sline curve represented as a collection of Bezier
 * pieces. It is specified by a set of deBoor control points and a 
 * knot sequence represented by a vector of break points and their
 * multiplicities
 *
 * A XglNuPcSpan is a base class, from which trimming curves, and object-space
 * NURBS curves are derived. 
 *
 *    XglNuPcSpan ---> XglNuPcSpanNurb
 *                ---> XglNuTrimCurve
 *
 * PieceSpan.cc:     general methods
 * PieceSpanConv.cc: conversion from B-spline to Bezier pieces
 *
 ***********************************************************************/


// Includes
#include "NuGeomUtil.h"
#include "NuKnotArr.h"
#include "NuError.h"
class XglNuPointArr;
class XglNuPoint;
class XglFloatArr;
class XglNuBasisUni;
class XglNuSpan;
class XglNuWireGcache;

typedef XglNuSpan *Xgl_nu_span_ptr;



class XglNuPcSpan {
   
 public:
   
   // Constructors
   
   XglNuPcSpan ( const int order1, 		// order
	      XglNuPointArr *deboor1,		// deBoor pts
	      XglFloatArr *fknots1, 	        // Flat knot sequence
	      float tstart1 = 0.0,		// Parameter range
	      float tend1 = 1.0
	      );
   
   virtual ~XglNuPcSpan ();
   
   
   // Compile the graphical information
   virtual void compile ();
   

   // Function used by surface also
   // Insert a knot as one iteration in the extraction of Bezier pieces
   static void
       insert_knot (int knot_ix,       // index into flat knot array
		    XglFloatArr& fknots,// flat knot array
		    int mult,          // multiplicity of breakpoint
		    int order,         // order
		    XglNuPointArr& bez1,  // Input: first (order) deBoor pts
		                       // Output: Bezier control pts
		    XglNuPointArr& bez2,  // Output: next set of deBoor pts
		    Xgl_boolean first     // Is this the first knot?
		    );
   
#ifdef XGL_DBG_NURBS
   // Write the span to a file 
   void sof_write (ofstream&);
#endif /* XGL_DBG_NURBS */
   
   
 protected:
   
   // Functions
   
   // Input checking
   virtual void check_input () = 0;
   virtual void check_order (int order, int ndeboor, int nknots,
			     Xgl_nu_error_enum err1, Xgl_nu_error_enum err2);
   virtual void check_param_range (Xgl_nu_error_enum errno);
      
   // B-spline -> Bezier conversion
   virtual void set_up_pieces ();
   virtual void convert_to_pieces ();
   
   // Data members
   
   int order;
   
   XglNuPointArr *deboor; 	              	// The deBoor control points
   
   XglNuKnotArr *knots;	                // The knot vector
   XglFloatArr *fknots;			// Flattened knot array
   
   float tstart, tend;			// Parameter range
   Xgl_boolean knot_start, knot_end;	// True if tstart/tend
                                        // coincides with a knot
   
   int kstart, kend;			// First and the last knots
                                        // to insert
   int fkstart;				// Index of the first knot
                                        // to insert in flat array
   
   int npieces;
   Xgl_nu_span_ptr *pieces;		       	// Bezier pieces
   
};


#endif  /* _XGLI_NUPCSPAN_H */
