/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUVREGION_H
#define _XGLI_NUVREGION_H

#pragma ident	"@(#)NuVregion.h	1.8	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuVregion.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:24:32 1992 by Srikanth Subramaniam
 * Last Modified: Fri Mar 20 17:43:37 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/

//
// Class: Defines a V-region. A V-region consists of an uper and lower limit
//        and is flanked by two U-V monotones. This is the output of the 
//        trapezoidation algorithm in the second of compilation for trimming
//


// Includes

#include "SortItemList.h"
#include "NuGeomUtil.h"
class XglNuVertex;
class XglNuMonotone;
class XglNuTVregion;
class XglNuOutPoint;



// 
// Top/bottom base of a Vregion
// 

struct VregionBase {

   XglNuVertex *gap_vertex;        // Gap vertex of type 2A or 3B
   Xgl_nu_edge_flag edge_flag;        // edge to be sent with triangles
   Xgl_boolean is_border;         // Is base a patch boundary?
};



class XglNuVregion {
   
 public:
   
   XglNuVregion (XglNuMonotone *left_side1, XglNuMonotone *right_side1,
	    XglNuVregion *parent1 = NULL, XglNuVregion *parent2 = NULL);
   virtual ~XglNuVregion ();
   
   
   // Inquire and set the left and right monotones
   XglNuMonotone *inq_left()               { return left_side; };
   XglNuMonotone *inq_right()              { return right_side; };
   void set_left (XglNuMonotone *left)     { left_side = left; };
   void set_right (XglNuMonotone *right)   { right_side = right; };
   
   
   // Does either of the side monotones have this vertex ?
   Xgl_boolean has_vertex (XglNuVertex *vertex);
   
   // Is a vertex "within" the XglNuVregion ?
   Xgl_boolean encloses_vertex (XglNuVertex *vertex);
   
   // Add and inquire XglNuVregion base components
   
   void add_bot_gap_vertex (XglNuVertex *vertex)
       { bot_base.gap_vertex = vertex; }
   void add_top_gap_vertex (XglNuVertex *vertex)
       { top_base.gap_vertex = vertex; }

   void set_bot_is_border (Xgl_boolean flag) { bot_base.is_border = flag; }
   void set_top_is_border (Xgl_boolean flag) { top_base.is_border = flag; }

   void set_bot_edge_flag (Xgl_nu_edge_flag flag)
       { bot_base.edge_flag = flag; }
   void set_top_edge_flag (Xgl_nu_edge_flag flag)
       { top_base.edge_flag = flag; }
   
   
   // Test if "closed" XglNuVregion is degenerate. If needed, "bundle" it
   // along with bottom/top base of parent/child Vregion
   Xgl_boolean test_degenerate ();
   Xgl_boolean is_degenerate() { return is_degenerate_flag; }

   // Package the XglNuVregion for traversal
   XglNuTVregion *create_tvregion ();
      
   
 protected:
   
   XglNuOutPoint *create_gap_pt (XglNuVertex *);
   void check_validity ();
   void set_child (XglNuVregion *);
   
   XglNuMonotone *left_side;
   XglNuMonotone *right_side;
   
   VregionBase top_base;
   VregionBase bot_base;
   
   XglNuVregion *parent[2];
   XglNuVregion *child[2];

   Xgl_boolean is_degenerate_flag;
   Xgl_boolean is_zero_height_flag;
   
};



//
// Defines a list of Vregions
//

SORTITEMLIST (XglNuVregionList, XglNuVregion,);


#endif  /* _XGLI_NUVREGION_H */
