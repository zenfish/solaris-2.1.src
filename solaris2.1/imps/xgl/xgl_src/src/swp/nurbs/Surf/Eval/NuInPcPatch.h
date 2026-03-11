/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUINPCPATCH_H
#define _XGLI_NUINPCPATCH_H

#pragma ident	"@(#)NuInPcPatch.h	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuInPcPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 15:17:33 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb  5 11:48:40 1992 by Leon Shirman
 *
 * This compile-time class is responsible for collecting the
 * De Boor points of the B-spline and compiling them into an array of
 * Bezier control points. It is a component class of PiecePatch.
 *
 ************************************************************************/

// includes

#include "NuGeomUtil.h"
#include "NuKnotArr.h"
class XglNuPatchArr;
class XglNuPointArr;
class XglNuKnotArr;
class XglFloatArr;
class XglNuPoint;
class XglNuSurfPrim;



class XglNuInPcPatch {

 public:

   // constructors
   
   XglNuInPcPatch (int u_order, int v_order,       // U and V orders
		    XglNuPointArr *deboor,             // De Boor points
		    XglNuKnotArr *u_knots,             // U & V knot vectors
		    XglNuKnotArr *v_knots,
		    XglNuSurfPrim *surf_prim);         // Special surface info

   virtual ~XglNuInPcPatch();


   // Compile into a set of Bezier patches
   void compile (XglNuPatchArr *patches);

#ifdef XGL_DBG_NURBS   
   // Inquire
   XglNuKnotArr *inq_u_knots() { return u_knots; };
   XglNuKnotArr *inq_v_knots() { return v_knots; };
   
   // SOF interface
   void sof_write (ofstream& outfile);

#endif /* XGL_DBG_NURBS */

   
 protected:

   // functions

   // Check validity of input
   void check_input();

   // Compile the knots sequences, and return # of patches
   void compile_knots(int& u_npatches, int& v_npatches);

   // Convert deBoor points to Bezier control points
   void convert_to_pieces (XglNuPatchArr *patches);

   // These are used in the conversion from B-spline to Bezier
   void get_v_pieces (XglNuPointArr& deb_temp, XglNuPatchArr *patches);
   void get_u_pieces (XglNuPointArr& deb_temp, XglNuPatchArr *patches);

   
   // Data members

   int u_order;				// orders
   int v_order;
   
   XglNuPointArr *deboor;			// deBoor pts
   
   XglNuKnotArr *u_knots;
   XglNuKnotArr *v_knots;			// Xgl_nu_knot vectors
   
   XglFloatArr *u_fknots;
   XglFloatArr *v_fknots;	        // Flat knot vectors
   
   int u_kstart, u_kend;		// First and last knots
   int v_kstart, v_kend;		// to insert
   int u_fkstart, v_fkstart;		// Index of the first knot
					// to insert in flat array

   XglNuSurfPrim *surf_prim;            // Pointer to special surface info
};


#endif  /* _XGLI_NUINPCPATCH_H */
