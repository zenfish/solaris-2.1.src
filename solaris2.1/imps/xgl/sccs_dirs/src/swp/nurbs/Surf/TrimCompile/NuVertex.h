/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUVERTEX_H
#define _XGLI_NUVERTEX_H

#pragma ident	"@(#)NuVertex.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuVertex.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 11:02:34 1992 by Srikanth Subramaniam
 * Last Modified: Thu Feb 13 16:39:50 1992 by Srikanth Subramaniam
 *
 * XglNuVertex ---> XglNuVertCorner
 *
 *             ---> XglNuVertExtreme
 *
 * XglItemList ---> XglSortItemList ---> XglNuVertexlist
 *
 * This is a compile-time class which is created as a result of breaking
 * up trimming loops into monotone pieces per patch, and due to splitting
 * trimmed patches into monotone regions (Vregionization).
 * It has a XglNuSegTrim (linear/Bezier) associated with it.
 * It also has pointers to the parent monotones. The derived types contain
 * more compile-time information.
 *
 * Corner vertices are vertices at knot intersections. These vertices
 * know whether they are in the significant region or not.
 *
 ************************************************************************/


// Includes
#include "NuGeomUtil.h"
#include "SortItemList.h"
class XglNuSegTrim;
class XglNuMonotone;
class XglNuPatch;


enum Xgl_nu_vert_tp {

   XGL_NU_VERT_ORDINARY,
   XGL_NU_VERT_CORNER,
   XGL_NU_VERT_EXTREME

};


class XglNuVertex {

   public:

      // Constructors
      XglNuVertex ();
      XglNuVertex (const Xgl_pt_f2d& pt);
      XglNuVertex (XglNuSegTrim *seg1,              // Trimming Segment
	      Xgl_boolean do_copy_seg = TRUE);      // Create own copy of
						    // segment?
      XglNuVertex (const XglNuVertex&);
      
      virtual ~XglNuVertex ();


      // Set and inquire the monotones to which the vertex belongs

      void set_monotone (XglNuMonotone *monotone);
      void unset_monotone (XglNuMonotone *monotone);
 
      void inq_monotone (XglNuPatch *patch, XglNuMonotone *& monotone);
      void inq_monotones (XglNuPatch *patch, 
			  XglNuMonotone *& monotone1,
			  XglNuMonotone *& monotone2);
      XglNuMonotone *inq_other_monotone (XglNuMonotone *monotone);

      // Create a new copy of the vertex
      virtual XglNuVertex *new_copy();

      // Comparison routines for inserting in sorted lists
      // Return -1, 0, 1 depending on whether key is < or = or >  the item
      static int compare_u (void *key, void *item);
      static int compare_v (void *key, void *item);

      
      XglNuSegTrim *inq_seg()             { return seg; };
      XglNuSegTrim **inq_seg_ptr()        { return &seg; };

      virtual Xgl_nu_vert_tp inq_type();
      
      
   protected:

      XglNuSegTrim *seg;		// The trimming segment
      XglNuMonotone *mono[4];	        // Each vertex may
					// upto 4 monotones
};





enum Xgl_nu_vert_corner_tp {
   
   XGL_NU_CORNER_IN, XGL_NU_CORNER_OUT
};


class XglNuVertCorner : public XglNuVertex {

   public :
      
   XglNuVertCorner ();
   XglNuVertCorner (const Xgl_pt_f2d& pt,
		    Xgl_nu_vert_corner_tp corner_type = XGL_NU_CORNER_OUT);
   XglNuVertCorner (const XglNuVertCorner&);
   virtual ~XglNuVertCorner ();

      
   Xgl_boolean is_in ()
       { return (corner_type == XGL_NU_CORNER_IN) ? TRUE : FALSE; };

   void set_corner_type (Xgl_nu_vert_corner_tp corner_type1)
       { corner_type = corner_type1; };

   virtual XglNuVertex *new_copy();

   virtual Xgl_nu_vert_tp inq_type();
   
   
 protected:
      
   Xgl_nu_vert_corner_tp corner_type;

};


//
// Defines a list of vertices
//

SORTITEMLIST (XglNuVertexList, XglNuVertex,);

#endif  /* _XGLI_NUVERTEX_H */
