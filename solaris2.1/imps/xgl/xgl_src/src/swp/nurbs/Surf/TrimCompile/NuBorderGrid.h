/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUBORDERGRID_H
#define _XGLI_NUBORDERGRID_H

#pragma ident	"@(#)NuBorderGrid.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuBorderGrid.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 16:19:37 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 19 19:00:00 1992 by Srikanth Subramaniam
 *
 * This class contains information about the patch border crossings
 * of tirmming curves in a B-spline. This information is generated
 * while traversing the loops, and is used by every patch to create
 * Vregions. The information is stored in several arrays: an array
 * of horizontal borders, array of vertical borders, and an array of
 * corner vertices.
 *
 ************************************************************************/


// Includes

#include "NuGeomUtil.h"
class XglNuVertExtreme;
class XglNuVertexList;
class XglNuVertCorner;
class XglNuKnotArr;
class XglNuSegTrim;



class XglNuBorderGrid {

   public:

      // Constructors
      XglNuBorderGrid () {};
      XglNuBorderGrid (XglNuKnotArr *u_knots1, 	// Xgl_nu_knot sequences
                   XglNuKnotArr *v_knots1);

      virtual ~XglNuBorderGrid ();

      
      // Given that there is a border crossing of a trimming loop, create
      // two border vertices, one for each side.
      void create_border_vertices (Xgl_nu_border_tp border_type,// LEFT, etc
				   XglNuSegTrim *seg1,          // Segments
				   XglNuSegTrim *seg2,          //   at Xing
				   int patch_u_ix,	        // patch ix
				   int patch_v_ix,
				   XglNuVertExtreme *& vertex1, // output
				   XglNuVertExtreme *& vertex2);//  vertices
      

      // Find the patch in which a trimming loop starts
      void find_start_patch (XglNuSegTrim **segments, int num_segments,
			     int& patch_u_ix, int& patch_v_ix);
      

      // Find out which corners are IN the significant region and 
      // insert them into the apropriate lists of border vertices
      void update_corners ();

      // Find out whether an untrimmed patch is IN the significant region by
      // using the odd-winding rule    
      Xgl_boolean patch_is_in (int patch_u_ix, int patch_v_ix);


      // Provide a list of border points (and IN corners) for a 
      // patch. 
      XglNuVertexList *inq_border (int patch_u_ix, int patch_v_ix,
				                           // which patch ?
				   Xgl_nu_border_tp side); // LEFT, RIGHT, etc
      
      
   protected:

      int u_npatches, v_npatches;         // count
      XglNuKnotArr *u_knots, *v_knots;    // knot vectors (the "grid")

      XglNuVertCorner *corners;	       // (nu+1 X nv+1) corner vertices
      XglNuVertexList *ul_borders;	       // ( nu+1 X nv ) U borders
      XglNuVertexList *ur_borders;
      
      XglNuVertexList *v_borders; 	       // ( nu X nv+1 ) V borders

};


#endif  /* _XGLI_NUBORDERGRID_H */
