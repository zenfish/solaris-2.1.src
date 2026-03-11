/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPCPATCH_H
#define _XGLI_NUPCPATCH_H

#pragma ident	"@(#)NuPcPatch.h	1.15	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuPcPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 09:38:50 1992 by Srikanth Subramaniam
 * Last Modified: Mon Jan 20 17:55:50 1992 by Srikanth Subramaniam
 *
 * This class represents a B-spline. The input to a B-spline are:
 *    (1) The DeBoor control points
 *    (2) Xgl_nu_knot sequences in U and V
 *    (3) trimming loops
 *
 * The compilation step is delegated to two public components
 *    (1) trim - does the tirmming compilation
 *    (2) input - compiles the control point information
 *
 * The result of compilation is stored in array of Bezier patches
 *
 * PiecePatch.cc implements compilation and other misc functions
 * PiecePatchTess.cc implements traversal Phase I
 * PiecePatchComb.cc implements patch combination
 *
 ************************************************************************/

// includes

#include "NuGeomUtil.h"
#include "NuIsoParam.h"
class XglNuPointArr;
class XglNuKnotArr;
class XglFloatArr;
class XglNuTrimLoopList;
class XglNuInPcPatch;
class XglNuTrimPcPatch;
class XglNuPatchArr;
class XglNuPatch;	
class XglNuSurfPrim;
class XglNuTessGcache;
class ofstream;


class XglNuPcPatch {

 public:

   // constructors

   XglNuPcPatch (Xgl_nu_gcache_mode gc_mode,           // gcache
		 XglNuTessGcache *gcache,
		 int u_order, int v_order,             // orders
		 XglNuPointArr *deboor,                // DeBoor ctrl points
		 XglFloatArr *u_fknots,                // knot vectors in U,V
		 XglFloatArr *v_fknots,
		 XglNuTrimLoopList *trim_loops = NULL, // List of trim loops
		 XglNuSurfPrim *surf_prim1 = NULL);    // Special surface info
   
   virtual ~XglNuPcPatch();
   

   // These are the public components
   XglNuInPcPatch *input;
   XglNuTrimPcPatch *trim;
  
   // Compile the three components
   virtual void compile ();
   
   // Tessellate (traverse) the surface: perform Phase I and II
   virtual void tessellate (Xgl_nu_gcache_mode gc_mode = XGL_NU_GCACHE_DYNAMIC,
			    XglNuTessGcache *gcache = NULL);

   // Set isoparametric characteristics
   virtual void set_iso_param (Xgl_nu_iso_param *isoparam_data);

   
   // Check whether the surface wraps around
   void check_wraparound ();
   
   
#ifdef XGL_DBG_NURBS
   // Test functions ...
   
   // Return statistics on PiecePatch
   void inq_stats (Xgl_boolean& is_trimmed1,
		   int& npatches);

   XglNuPatch *get_patch (int patchnum);


   // Write out to file
   void sof_write (ofstream& outfile, int trim);
#endif /* XGL_DBG_NURBS */

   
 protected:

   XglNuKnotArr *u_knots;             // Xgl_nu_knot sequences
   XglNuKnotArr *v_knots;
   
   XglNuPatchArr *patches;            // XglArr of patches

   Xgl_boolean is_trimmed;
   Xgl_nu_gcache_mode gc_mode;
   
   Xgl_nu_error_status error_status;  // What's the status of the
                                      // compiled B-spline?

   Xgl_nu_iso_param *iso_param;       // Iso-curve info from last rendering
                                      // NULL if no sticky lines

   XglNuSurfPrim *surf_prim;          // Special surface info

   Xgl_boolean u_wraparound;            // Does the surface wrap around
   Xgl_boolean v_wraparound;            // in U or V directions?

   
   // Functions

   // Compile complete patches
   void compile_complete (Xgl_boolean is_trimmed);
   
   // Phase I
   void phase_I_traversal();
   void pipeline();
   void set_adj_stitching();

   // Phase II
   void phase_II_traversal();
   
   // Combine subpixel patches
   void combine (int ind_i, int ind_j);

   // Tessellate the combined patches
   void tessellate_combined (int start_i, int start_j, int end_i, int end_j);

   friend class XglNuDevice;

}; // XglNuPcPatch


#endif  /* _XGLI_NUPCPATCH_H */
