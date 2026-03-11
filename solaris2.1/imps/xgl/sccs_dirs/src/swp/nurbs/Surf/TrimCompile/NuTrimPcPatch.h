/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTRIMPCPATCH_H
#define _XGLI_NUTRIMPCPATCH_H

#pragma ident	"@(#)NuTrimPcPatch.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTrimPcPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue May 28 15:55:38 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 19 19:00:02 1992 by Srikanth Subramaniam
 *
 * This is the trimming component of XglNuPcPatch, which represents a 
 * B-spline. This is a compile-time class that is destroyed after
 * compilation.
 *
 * It does the following:
 * (1) Call compilation of trimming loops into segments
 * (2) Split the trimming loop into U-V monotone arrays of segments, by
 *     identifying U/V extremes and patch border crossings.
 * (3) Call compilation of each individual trimmed patch (Vregionization)
 *
 * Files:
 * NuTrimPcPatch.cc:     implementation
 * NuTrimPcPaCmp.cc:      processing of trimming loops
 *
 ************************************************************************/

// includes

#include "NuGeomUtil.h"
class XglNuTrimLoopList;
class XglNuBorderGrid;
class XglNuSegLin;
class XglNuVertex;
class XglNuVertExtreme;
class XglNuKnotArr;
class XglNuPatchArr;
class XglNuTrimLoop;
class XglNuSegTrim;



class XglNuTrimPcPatch {

 public:
   
      // Constructors

      XglNuTrimPcPatch ();
      XglNuTrimPcPatch (XglNuTrimLoopList *trim_loops);
      virtual ~XglNuTrimPcPatch ();

      // Compile graphical information
      virtual void compile (XglNuKnotArr *u_knots, XglNuKnotArr *v_knots,
			    XglNuPatchArr *patches);

      // Are there trimming loops?
      Xgl_boolean is_trimmed() { return (trim_loops != NULL); }

#ifdef XGL_DBG_NURBS
      // Write the patch into a file
      void sof_write (ofstream& outfile);
#endif XGL_DBG_NURBS

      
   protected:

      // Functions

      void gen_monotones ();
      void process_loop ( XglNuTrimLoop& );
      void compile_patches (XglNuPatchArr *);
      XglNuVertExtreme *create_extreme_vertex (XglNuSegTrim *,
						 XglNuSegTrim *,
						 int, int, Xgl_boolean);
      void create_border_vertices (Xgl_nu_border_tp,
				   XglNuSegTrim *, XglNuSegTrim *, int&, int&,
				   XglNuVertExtreme *&,
				   XglNuVertExtreme *&);
      Xgl_boolean find_border_crossing (XglNuSegTrim *, XglNuSegTrim *,
					int, int,
					XglNuSegTrim *&, XglNuSegTrim *&,
					Xgl_nu_border_tp&);
      void create_monotones (XglNuSegTrim **, int, int,
			     XglNuVertex *, XglNuVertex *, int, int);
      void find_extremes_within (XglNuSegTrim **, int, XglNuVertex *&,
				 int&, int, int);
      

      // Data

      XglNuTrimLoopList *trim_loops; // Trimming information
      
      XglNuBorderGrid *border_grid;  // This object maintains info about
				     // patch border crossings. Used for
				     // creating Vregions for patches


      // These are handed down by the "parent". Used for compilation
      XglNuKnotArr *u_knots;
      XglNuKnotArr *v_knots;
      XglNuPatchArr *patches;
};



#endif  /* _XGLI_NUTRIMPCPATCH_H */
