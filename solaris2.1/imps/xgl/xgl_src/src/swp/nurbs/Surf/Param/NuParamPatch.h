/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPARAMPATCH_H
#define _XGLI_NUPARAMPATCH_H

#pragma ident	"@(#)NuParamPatch.h	1.11	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuParamPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Jun  5 10:16:52 1992 by Srikanth Subramaniam
 * Last Modified: Thu Mar 12 18:35:27 1992 by Srikanth Subramaniam
 *
 * This class is a component class of Patch. It handles the foll.:
 *   (1) Adjacency and stitching at patch boundaries
 *   (2) Traversal of untrimmed patches
 *   (3) Handling of sticky lines and generation of U and V lines
 *
 * The trimming processing reuses a lot of this code.
 *
 * The traversal involves generating the correct U,V values, asking CtrlPatch
 * to evaluate the surface at these values, and sending messages to
 * XglNuQuadMesh / XglNuGenTriStrip / XglNuWireFrame to render the surface.
 *
 * The XglNuStickyLines class handles sticky lines,
 * and the XglNuStitch class handles stitching.
 *
 * ParamPatch.cc:      Main methods for ParamPatch
 * ParamPatchTess.cc:  Main methods for untrimmed patch tessellation
 * ParamPatchAdj.cc:   Untrimmed patch tessellation generating adjacency strips
 *                     and a regular region (quadmesh)
 * ParamPatchSmall.cc: Methods for handling "small" untrimmed patches and
 *                     other special cases
 * ParamPatchSticky.cc: Tessellate an untrimmed patch with sticky lines
 * OutPointParam.cc:   Setting up the parameter space for a row or column
 *                     (these are actually methods of XglNuOutPtArr class)
 *
 ************************************************************************/

// includes

#include "NuGeomUtil.h"
#include "NuPatch.h"
class XglNuStickyLines;
class XglNuOutPtRowCol;
class XglNuStitch;


class XglNuParamPatch {

 public:

   // constructors
   XglNuParamPatch (XglNuPatch *parent);
   virtual ~XglNuParamPatch();

   // These functions are called in the given order ....
   
   // Compile: set border edge flags
   void set_border_edges (Xgl_nu_edge_flag l, Xgl_nu_edge_flag r,
			  Xgl_nu_edge_flag t, Xgl_nu_edge_flag b); 

   // Phase I:
   
   // Before pipeline: init tess_changed flag (from previous tessellation)
   virtual void init_tess_changed();
   
   // Pipeline: subdivide patch into four
   virtual void subdivide (XglNuParamPatch *botleft,
			   XglNuParamPatch *topleft,
			   XglNuParamPatch *topright,
			   XglNuParamPatch *botright);

   // Pipeline: Set the step size
   void set_num_steps (int u_nsteps, int v_nsteps, float u_steplen,
			       float v_steplen, Xgl_boolean is_rejected1);
   void set_neighbor_num_steps (XglNuParamPatch *l, XglNuParamPatch *r,
				XglNuParamPatch *t, XglNuParamPatch *b);

   // Phase I: Set the adjacency and stitching information
   virtual void set_adjacency (XglNuParamPatch *left, XglNuParamPatch *right,
			       XglNuParamPatch *top, XglNuParamPatch *bottom);
   virtual void set_stitching (XglNuParamPatch *left, XglNuParamPatch *right,
			       XglNuParamPatch *top, XglNuParamPatch *bottom);

   // Phase II: just do it
   virtual void tessellate();
   
   // Phase II: process an adjacency strip
   virtual void adjacency_strip (Xgl_nu_border_tp border,
				 XglNuOutPtRowCol *outer,
				 XglNuOutPtRowCol *inner,
				 Xgl_boolean is_one_strip = FALSE);

   // Phase II: do stitching (if exists)
   virtual void tessellate_stitch ();

   // Transform to and from global B-spline coordinates and
   // local patch coordiantes
   void set_xform (float umin, float umax, float vmin, float vmax);
   void inq_xform (float& umin, float& vmin,
		   float& urange, float& vrange);
   void xform_local (Xgl_pt_f2d& global_pt, Xgl_pt_f2d& local_pt);
   void xform_global (Xgl_pt_f2d& local_pt, Xgl_pt_f2d& global_pt);


   // Inquire and set

   Xgl_nu_patch_tp inq_type()          { return parent->inq_type(); }

   // Inquire (and set) boundary info
   
   Xgl_nu_patch_tp *get_border_types() { return border_type; };
   Xgl_nu_patch_tp inq_border_type (Xgl_nu_border_tp border)
                                       { return border_type[border]; };
   
   Xgl_boolean inq_adj_exists (Xgl_nu_border_tp border)
                                       { return adj_exists[border]; };
   Xgl_boolean *get_adj_exists()       { return adj_exists; }
   Xgl_boolean inq_adj_exists();

   int *get_neighbor_nsteps()          { return neighbor_nsteps; }
   Xgl_nu_edge_flag *get_border_edge() { return border_edge; }
   
   void get_borders (Xgl_nu_patch_tp *& border_type,
		     int *& neighbor_nsteps, Xgl_boolean *& adj_exists,
		     Xgl_nu_edge_flag *& border_edge);

   // Inquire step sizes
   int inq_u_nsteps ()                   { return u_nsteps; }
   int inq_v_nsteps ()                   { return v_nsteps; }
   float inq_u_step ()                   { return u_step; }
   float inq_v_step ()                   { return v_step; }
   float inq_u_steplen ()                { return u_steplen; }
   float inq_v_steplen ()                { return v_steplen; }

   void set_tess_changed (Xgl_boolean c) { tess_changed = c;    }
   Xgl_boolean inq_tess_changed ()       { return tess_changed; }

   Xgl_boolean inq_rejected()          { return is_rejected; }
   Xgl_boolean inq_combined()          { return is_combined; }
   void set_combined (Xgl_boolean is_combined1)
                                       { is_combined = is_combined1; };

   // Inquire component objects
   XglNuStickyLines *inq_sticky()      { return sticky; }
   XglNuStitch *inq_stitch()           { return stitch; }
   
   
 protected:

   // Subdivide sticky line information
   void sticky_subdiv (XglNuParamPatch *botleft, XglNuParamPatch *topleft,
		       XglNuParamPatch *topright, XglNuParamPatch *botright);

   // Data members

   // a. Compile-time data

   XglNuPatch *parent;                 // Patch of which this is a component

   Xgl_nu_edge_flag border_edge[4];    // Edge flag for patch boundaries
   Xgl_nu_patch_tp border_type[4];     // borders COMPLETE, TRIMMED, EMPTY ?
   
   float umin, vmin;              // These indicate position of patch in
   float urange, vrange;          // global B-spline coordinates.
                                  // Corner of patch, and its U/V extents.
   
   XglNuStitch *stitch;           // stitching points


   // b. Data cached across different tessellations

   XglNuStickyLines *sticky;       // Sticky lines

   int u_nsteps;                   // # steps in U and V
   int v_nsteps;
   float u_step;
   float v_step;

   float u_steplen;		   // Patch combination stuff
   float v_steplen;

   Xgl_boolean adj_exists[4];      // Adajdency strips with neighbors
   int neighbor_nsteps[4];         // Step sizes of neighbors

   Xgl_boolean is_combined;
   Xgl_boolean is_rejected;


   // c. Data for a single tessellation
   
   Xgl_boolean tess_changed;       // Did steps / sticky lines change since
                                   // the last tessellation?

   
   // protected functions

   virtual Xgl_boolean inq_1X1();
   virtual Xgl_boolean inq_small();

   // These are different tessellation routines
   virtual void tessellate_adj();
   virtual void tessellate_sticky();
   virtual void tessellate_one_strip_adj(Xgl_boolean u_aligned);
   virtual void tessellate_center_adj();
   virtual void tessellate_1X1();
   virtual Xgl_boolean inq_one_strip_adj (Xgl_boolean& u_aligned);

   
   friend class XglNuDevice;
   
};


#endif  /* _XGLI_NUPARAMPATCH_H */
