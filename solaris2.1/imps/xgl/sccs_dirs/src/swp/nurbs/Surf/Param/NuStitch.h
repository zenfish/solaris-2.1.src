/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTITCH_H
#define _XGLI_NUSTITCH_H

#pragma ident	"@(#)NuStitch.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStitch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun 20 14:58:09 1992 by Srikanth Subramaniam
 * Last Modified: Sat Feb 22 18:48:07 1992 by Srikanth Subramaniam
 *
 * This class does stitching for a patch. The actual stitching is done by
 * its component class StitchArray. The XglNuStitch class maintains
 * StitchArrays for the left and the bottom boundaries, which are the
 * stitchingpoints generated at compile time. At traversal time, the
 * patch takes its stitching points and those of its neighbors, and
 * the step sizes, and generates the stitching points.
 * Zero-width triangles are generated using these points
 *
 * NuStitchArr.{h,cc}: handles actual stitching
 * NuStitchSub.cc:     handles stitching for subdivided patches
 *
 ************************************************************************/


// includes

#include "NuStitchArr.h"



class XglNuStitch {

 public:

   // constructors
   XglNuStitch();
   virtual ~XglNuStitch();
   
   // Stitching exists ?
   void set_exists (Xgl_boolean flag)
       { bottom_stitching_strip.set_exists (flag);
	 left_stitching_strip.set_exists (flag); };
   
   Xgl_boolean inq_exists()
       { return bottom_stitching_strip.inq_exists() |
	        left_stitching_strip.inq_exists(); };

   // Phase I: Given the compile-time stitching pts, create a strip
   // for Phase II traversal
   void create_left (XglNuStitch *neighbor_stitch,
		     XglNuStickyLines *sticky, XglNuStickyLines *neighbor_sticky,
		     int nsteps, int neighbor_nsteps)
       { left_stitching_strip.create
	     (left_stitching_pts,
	      neighbor_stitch->right_stitching_pts,
	      sticky, neighbor_sticky,
	      nsteps, neighbor_nsteps); };
   
   void create_bottom (XglNuStitch * /*neighbor_stitch*/,
		       XglNuStickyLines *sticky, XglNuStickyLines *neighbor_sticky,
		       int nsteps, int neighbor_nsteps)
       { bottom_stitching_strip.create
	     (bottom_stitching_pts,
	      sticky, neighbor_sticky,
	      nsteps, neighbor_nsteps); };
   
   void tessellate (XglNuPatch *patch)
       { if (bottom_stitching_strip.inq_exists())
	     bottom_stitching_strip.tessellate (patch);
	 if (left_stitching_strip.inq_exists())
	     left_stitching_strip.tessellate (patch); };

   void get_stitching_pts (XglNuStitchHoriArr *& bot,
			   XglNuStitchVertArr *& left,
			   XglNuStitchVertArr *& right)
       { bot = &bottom_stitching_pts;
	 left = &left_stitching_pts;
	 right = &right_stitching_pts; };

   XglNuStitchVertArr *inq_left_pts () { return &left_stitching_pts; };
   XglNuStitchVertArr *inq_right_pts () { return &right_stitching_pts; };
   XglNuStitchHoriArr *inq_bottom_pts () { return &bottom_stitching_pts; };
   XglNuStitchHoriArr *inq_top_pts () { return &top_stitching_pts; };

   void get_stitching_strips (XglNuStitchArr *& left, XglNuStitchArr *& bot)
       { left = & left_stitching_strip;
	 bot = & bottom_stitching_strip; }
   
   // Reset all the stitch arrays
   void reset ()
       { left_stitching_pts.reset(); 
         right_stitching_pts.reset(); 
	 bottom_stitching_pts.reset(); 
         top_stitching_pts.reset(); };

   // XglNuPatch subdivision stuff
   void build_hori_stitching (XglNuStitchHoriArr *qpts,
			      Xgl_nu_patch_tp side,
			      XglNuStickyLines *sticky,
			      int nsteps,
			      XglNuStitchHoriArr *result);
   void build_vert_stitching (XglNuStitchVertArr *qpts,
			      Xgl_nu_patch_tp side,
			      XglNuStickyLines *sticky,
			      int nsteps,
			      XglNuStitchVertArr *result);
   void create_hori_unif_pts (int nsteps,
			      XglNuStickyLines *sticky,
			      XglNuStitchHoriArr *result);
   void create_vert_unif_pts (int nsteps,
			      XglNuStickyLines *sticky,
			      XglNuStitchVertArr *result);
   void combine_subdiv_pts (XglNuPatch *bl, XglNuPatch *tl, XglNuPatch *tr, XglNuPatch *br);
   Xgl_boolean create_left_subdiv (XglNuPatch *curr, XglNuPatch *neighbor);
   Xgl_boolean create_bottom_subdiv (XglNuPatch *curr, XglNuPatch *neighbor);
   

 protected:
   
   // Created at compile time 
   XglNuStitchHoriArr bottom_stitching_pts;
   XglNuStitchVertArr left_stitching_pts;
   XglNuStitchVertArr right_stitching_pts;

   // Needed for patch subdivision only
   XglNuStitchHoriArr top_stitching_pts;
   
   // Created in Phase I, and passed on to Phase II
   XglNuStitchHoriArr bottom_stitching_strip;
   XglNuStitchVertArr left_stitching_strip;
   
};


#endif  /* _XGLI_NUSTITCH_H */
