/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBPIECESPAN_H
#define _XGLI_NURBPIECESPAN_H

#ident	"@(#)NuPcSpanNurb.h 1.1	92/08/03 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuPcSpanNurb.h	1.2	92/06/12 SMI"
//

 
/************************************************************************
 *
 * File: NuPcSpanNurb.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 17:02:36 1990 by Subramaniam Srikanth
 * Last Modified: Mon Sep 30 15:28:55 1991 by Srikanth Subramaniam
 *
 * This class represents a non-uniform rational B-spline curve in object
 * space.
 *
 * XglNuPcSpan ---> XglNuPcSpanNurb
 *
 * The base class has code common to this and param-space curves.
 * 
 ************************************************************************/

// Includes
#include "NuPcSpan.h"


class XglNuPcSpanNurb : public XglNuPcSpan {

 public:

   // Constructors
 
   XglNuPcSpanNurb (const int order1, 		// order
		    XglNuPointArr *deboor1,	// deBoor pts
		    XglFloatArr *fknots1, 	// Flat knot sequence
		    float tstart1 = 0.0,	// Parameter range
		    float tend1 = 1.0);
      
   virtual ~XglNuPcSpanNurb () {};

   virtual void check_input ();
   
	  
   // Compile the graphical information
   virtual void compile ();

   // Tessellate the PieceSpan
   virtual void tessellate ();


 protected:
   
   Xgl_boolean error_status;
   
};


#endif  /* _XGLI_NURBPIECESPAN_H */
