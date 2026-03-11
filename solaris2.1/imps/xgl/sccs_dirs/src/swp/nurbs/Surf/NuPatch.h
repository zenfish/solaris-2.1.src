/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPATCH_H
#define _XGLI_NUPATCH_H

#pragma ident	"@(#)NuPatch.h	1.12	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 09:47:36 1992 by Srikanth Subramaniam
 * Last Modified: Mon Feb 24 18:22:04 1992 by Srikanth Subramaniam
 *
 * This represents a Bezier patch.
 *
 * The patch functionality is delegated to the following components:
 *    (1) XglNuCtrlPatch - handles control points and operations on ctrl points
 *    (2) XglNuParamPatch - handles traversal of parameter space
 *    (3) XglNuTrimPatch - Handles compilation and traversal of trimmed
 *                    parameter space
 *
 * XglNuParamPatch and XglNuTrimPatch traverse the param space of the patch,
 * and request XglNuCtrlPatch to do object space computations
 *
 * XglNuPatch subdivision is done by the XglNuSubPatch class
 *
 *
 ************************************************************************/

// includes

#include "NuGeomUtil.h"
class XglNuCtrlPatch;
class XglNuParamPatch;
class XglNuTrimPatch;
class XglNuSubPatch;
class XglNuTessGcache;


class XglNuPatch {

 public:

   // constructors

   XglNuPatch ();
   XglNuPatch (XglNuPatch *orig);
   virtual ~XglNuPatch();

   // Set patch to a certain type
   void set_type (Xgl_nu_patch_tp type1);
   Xgl_nu_patch_tp inq_type ()
       { return type; };

   // Convert a trimmed patch to complete, and vice-versa
   void make_complete (Xgl_nu_edge_flag l_edge, Xgl_nu_edge_flag r_edge,
		       Xgl_nu_edge_flag t_edge, Xgl_nu_edge_flag b_edge);
   void make_trimmed  (Xgl_nu_edge_flag l_edge, Xgl_nu_edge_flag r_edge,
		       Xgl_nu_edge_flag t_edge, Xgl_nu_edge_flag b_edge);

   
   // Compile: Release unnecesary memory
   void compile_free ();

   // Compile: set/inquire tessellation gcache. Patch owns it
   void set_gcache (XglNuTessGcache *gcache1) { gcache = gcache1; }
   XglNuTessGcache *inq_gcache ()             { return gcache;    }
   
   // Phase I: Perform step size determination
   void get_num_steps (XglNuPatch *left_patch, XglNuPatch *bottom_patch);

   // Phase II: traverse the patch
   void tessellate ();

   
   // Functional components of patch

   XglNuCtrlPatch *ctrl;          // Control points (3D space calculations)
   XglNuParamPatch *param;        // Parameter space computations
   XglNuTrimPatch *trim;          // trimming computations
   XglNuSubPatch *subpatches;	  // List of subdivision patches

   XglNuTessGcache *gcache;       // Tessellation gcache
   
 protected:

   Xgl_nu_patch_tp type;          // EMPTY, TRIMMED or COMPLETE

   friend class XglNuDevice;
   
};

#endif  /* _XGLI_NUPATCH_H */
