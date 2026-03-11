/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTRIMCOMPILE_H
#define _XGLI_NUTRIMCOMPILE_H

#pragma ident	"@(#)NuTrimCompile.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimCompile.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 10:46:19 1992 by Srikanth Subramaniam
 * Last Modified: Thu Feb 13 16:46:35 1992 by Srikanth Subramaniam
 *
 * Compilation component of Trimming component of Patch.
 *
 * This is entirely a compile-time class, and is destroyed after compilation.
 * The XglNuTrimPcPatch class processes trimming loops and distributes
 * information to each patch. This class handles the processing of this info.
 * The output is a list of TVregions that can be processed during traversal.
 *
 * Among other things, this class maintains a sorted list of extreme vertices
 * and monotones in the patch, that are used to generate Vregions.
 *
 ************************************************************************/

#include "NuVertex.h"
#include "NuMonotone.h"
#include "NuVregion.h"
#include "NuPatch.h"
class XglNuBorderGrid;
class XglNuTVList;
class XglNuVertExtreme;


class XglNuTrimCompile {

 public:

   // constructors
   XglNuTrimCompile (XglNuPatch *parent);
   virtual ~XglNuTrimCompile();

   // Compile information
   void compile (int patch_u_ix, int patch_v_ix,
		 XglNuBorderGrid *border_grid,
		 XglNuTVList *trav_vregion_list // output list
		 );

   // Insert into the list of vertices
   void insert_vertex (XglNuVertex *vertex);
   void insert_sort_vertex (XglNuVertExtreme *vertex);

   // Create a monotone 
   void create_monotone (Xgl_nu_trim_segment_ptr *segments,
			 int start_seg_ix, int end_seg_ix,
			 XglNuVertex *start_vertex, XglNuVertex *end_vertex);

   // XglArr of functions to process the 6 types of vertices
   // These are NOT open to public
   void process_one_a_vertex (XglNuVertExtreme *vertex);
   void process_one_b_vertex (XglNuVertExtreme *vertex);
   void process_two_a_vertex (XglNuVertExtreme *vertex);
   void process_two_b_vertex (XglNuVertExtreme *vertex);
   void process_three_a_vertex (XglNuVertExtreme *vertex);
   void process_three_b_vertex (XglNuVertExtreme *vertex);

   
 protected:

   void create_side_monotones (Xgl_nu_border_tp border);
   void start_active_vregions();
   void activate_vregion(XglNuVregion *vregion);
   void deactivate_vregion(XglNuVregion *vregion);
   void package_vregions ();
   
   void compile_stitching ();
   void compute_border_types (Xgl_nu_patch_tp border_type[4]);
   void compute_stitching_pts (class XglNuStitchHoriArr *bottom,
			       class XglNuStitchVertArr *sides[2]);
   
   void process_vertex (XglNuVertExtreme *vertex);
   void split_monotone (XglNuMonotone *, XglNuVertex *,
			XglNuMonotone *&, XglNuMonotone *&);

   XglNuPatch *parent;
   
   int patch_u_ix;                   // Index into global array of patches
   int patch_v_ix;
       
   XglNuBorderGrid *border_grid;     // Ptr to object that handles
                                     // patch border crossings
   
   XglNuVertexList sort_vertex_list; // Sorted list of vertices that are
                                     // not on the top or bottom
   
   XglNuVertexList vertex_list;      // List of vertices that are created
                                     // in the patch
   
   XglNuMonotoneList monotone_list;  // List of monotones that belong to
                                     // the patch
   
   XglNuVregionList active_vregion_list; // Contains currently active Vregions

   XglNuVregionList closed_vregion_list; // List of closed Vregions
   
   XglNuTVList *trav_vregion_list;       // Output list of TVregions
                                         // (packaged for traversal)
}; 


#endif  /* _XGLI_NUTRIMCOMPILE_H */
