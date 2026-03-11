/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTRIMPATCH_H
#define _XGLI_NUTRIMPATCH_H

#pragma ident	"@(#)NuTrimPatch.h	1.11	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTrimPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 10:05:23 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 11 18:43:36 1992 by Srikanth Subramaniam
 *
 * This class is a component class of XglNuPatch class. It contains all the 
 * trimming information for a Bezier patch.
 *
 * It has a XglNuTrimCompile component that compiles trimming loop
 * segments into a set of traversal Vregions (TVregions). These TVregions are
 * tessellated at traversal time.
 *
 * This class also handles the splitting away of degenerate areas of a
 * trimmed / untrimmed patch. The Vregions that lie in the degenerate area
 * will be trated separately.
 *
 * Files:
 * NuTrimPatch.cc:        General implementation
 * NuTrimPaStit.cc:       Given Vregions, generate compile-time sitching info
 * NuTrimPaDegen.cc:      Isolate degenerate areas of the patch.
 *
 * In TrimTess directory:
 * NuTrimPaTess.cc:       Prepare and tessellate TVregions
 * NuTrimPaSub.cc:        Subdivision of a trimmed patch.
 *
 ************************************************************************/

// includes

#include "NuPatch.h"
#include "NuGeomUtil.h"
#include "NuCtrlDegen.h"
class XglNuTrimCompile;
class XglNuBorderGrid;
class XglNuTVregion;
class XglNuTVList;
class XglNuStitchVertArr;
class XglNuStitchHoriArr;



class XglNuTrimPatch {

 public:

   // constructors
   XglNuTrimPatch (XglNuPatch *parent);
   virtual ~XglNuTrimPatch();
   
   // Compile: Compile the trimming information into TVregions
   virtual void compile (int patch_u_ix, int patch_v_ix,
			 XglNuBorderGrid *border_grid);

   // Given that the patch has degeneracies, trim away the degenerate
   // area(s) of the patch.

   // Create XglNuTVregion out of a complete patch
   virtual void create_complete_tvregion (Xgl_nu_edge_flag l_edge,
					  Xgl_nu_edge_flag r_edge,
					  Xgl_nu_edge_flag t_edge,
					  Xgl_nu_edge_flag b_edge);
   
   // Inquire whether patch consists of only one complete TVregion
   // If so, get the border edges (inverse of previous function)
   virtual Xgl_boolean is_complete_tvregion (Xgl_nu_edge_flag& l_edge,
					     Xgl_nu_edge_flag& r_edge,
					     Xgl_nu_edge_flag& t_edge,
					     Xgl_nu_edge_flag& b_edge);
   

   // After compiling into TVregions, process them further
   virtual void compile_tvregions ();
   
   // Compile & Phase I:
   // Given the TVregions, compile stitching info for patch boundaries
   virtual void compile_stitching ();

   // Subdivision stuff
   virtual void compile_stitching_subdiv (int u_nsteps, int v_nsteps);
   virtual void subdivide (XglNuTrimPatch *botleft, XglNuTrimPatch *topleft,
			   XglNuTrimPatch *topright, XglNuTrimPatch *botright);
   
   // Phase II: Tessellate
   virtual void tessellate();
   
   // Compile stitching info
   virtual void compile_vert_stitching (Xgl_nu_border_tp side,
					Xgl_nu_patch_tp& border_tp,
					XglNuStitchVertArr& stitching_pts);
   virtual void compile_hori_stitching (Xgl_nu_border_tp side,
					Xgl_nu_patch_tp& border_tp,
					XglNuStitchHoriArr& stitching_pts,
					Xgl_boolean do_border_tp_only = FALSE);

   XglNuTVList *inq_tvregion_list()
       { return tvregion_list; }

   
   // Compile-time class
   XglNuTrimCompile *trim_compile;

   
 protected:

   // Isolating degenerate areas of the trimmed patch
   void degen_isolate (XglNuCtrlDegen& degen);
   void degen_isolate_border (Xgl_nu_border_tp side);
   void degen_isolate_corner (Xgl_nu_corner_tp corner);
   void degen_split_tvregion (XglNuTVregion *tvregion, Xgl_nu_uv_dir split_dir,
			      Xgl_boolean is_left_bottom, float iso_line);
   

   // Evalute trimming points in MC
   virtual void mc_eval();

   // Ptr to the parent patch class
   XglNuPatch *parent;

   // List of traversal Vregions
   // (Output of trimming compilation, input to traversal)
   XglNuTVList *tvregion_list;

   friend class XglNuDevice;
};


#endif  /* _XGLI_NUTRIMPATCH_H */
