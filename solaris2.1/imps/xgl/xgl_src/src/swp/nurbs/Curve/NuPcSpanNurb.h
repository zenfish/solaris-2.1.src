/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPCSPANNURB_H
#define _XGLI_NUPCSPANNURB_H

#pragma ident	"@(#)NuPcSpanNurb.h	1.16	92/10/23 SMI"	/* SOURCE	*/

 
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
class XglNuWireGcache;



class XglNuPcSpanNurb : public XglNuPcSpan {

 public:

   // Constructors
 
   XglNuPcSpanNurb (Xgl_nu_gcache_mode gc_mode,  // Gcache mode
		    XglNuWireGcache *gcache,     // gcache (or NULL)
		    int order1, 		 // order
		    XglNuPointArr *deboor1,	 // deBoor pts
		    XglFloatArr *fknots1, 	 // Flat knot sequence
		    float tstart1 = 0.0,	 // Parameter range
		    float tend1 = 1.0);
      
   virtual ~XglNuPcSpanNurb ();

   virtual void check_input ();
   
	  
   // Compile the graphical information
   virtual void compile ();

   // Tessellate the PieceSpan
   virtual void tessellate (Xgl_nu_gcache_mode gc_mode,
			    XglNuWireGcache *gcache);

   
 protected:
   
   Xgl_boolean error_status;
   Xgl_nu_gcache_mode gc_mode;
   
   // Take the wire caches of each span, and create a combined cache
   // (for storage or for display)
   // void create_combined_gcache (XglNuWireGcache *combined_gcache);

   friend class XglNuDevice;
};


#endif  /* _XGLI_NUPCSPANNURB_H */
