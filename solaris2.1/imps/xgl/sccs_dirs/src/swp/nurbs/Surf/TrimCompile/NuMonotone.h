/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUMONOTONE_H
#define _XGLI_NUMONOTONE_H

#pragma ident	"@(#)NuMonotone.h	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuMonotone.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:23:34 1992 by Srikanth Subramaniam
 * Last Modified: Mon Mar 23 14:55:33 1992 by Srikanth Subramaniam
 *
 * Thse are compile-time classes that represents a sequence of trimming
 * segments that are U-V monotone.
 * They consists of:
 *   (a) a start vertex (which also contains the starting trimming segment)
 *   (b) an array of trimming segments in between
 *   (c) an end vertex
 *
 * XglNuMonotone ---> XglNuMonotoneTrim (consists of trimming segments)
 *               ---> XglNuMonotoneBor (lies on the border of a patch, and only
 *                                      consists of a start and end vertex)
 *
 * XglItemList --->XglSortItemList ---> XglNuMonotoneList
 *
 * A monotone is created while processing a trimming loop, and identifying
 * extreme points and border crossings. Then when each individual patch is
 * "Vregionized", monotones may be split into two.
 *
 * Files:
 * Monotone.cc:     implementation of XglNuMonotone and derived classes
 * MonotonePack.cc: Package monotones into TVregionSides
 *
 ************************************************************************/

// includes
#include "NuSegLin.h"
#include "SortItemList.h"
class XglNuTVSide;
class XglNuVertex;
class XglNuPatch;
class XglNuSegTrim;
typedef XglNuSegTrim *Xgl_nu_trim_segment_ptr;



class XglNuMonotone {
   
 public:
   
   // Constructors
   XglNuMonotone ();      
   XglNuMonotone (XglNuVertex *start_vertex1, 
	     XglNuVertex *end_vertex1,
	     Xgl_nu_trim_state v_state1,
	     XglNuPatch *patch1);
   
   virtual ~XglNuMonotone ();
   
   
   // Inquire data fields
   Xgl_boolean has_vertex (XglNuVertex *vertex)
       { return (vertex == start_vertex || vertex == end_vertex); }
   
   XglNuVertex *inq_start_vertex ()   { return start_vertex; };
   XglNuVertex *inq_end_vertex ()     { return end_vertex; };
   Xgl_nu_trim_state inq_v_state ()       { return v_state; };
   XglNuPatch *inq_patch()            { return patch; };
   
   
   // Inquire some characteristics to detect degenerate Vregions
   void inq_degenerate (Xgl_boolean& is_zero_height,
			Xgl_boolean& is_degenerate,
			Xgl_boolean& is_one_line);
   virtual Xgl_boolean inq_is_one_line() = 0;

   virtual Xgl_boolean is_border() = 0;
   
   // Is side to-left/intersecting/to-right of U line. Return -1, 0, 1
   virtual int compare_u (float u_line) = 0;
   
   // Split a monotone into two at a V line of a given vertex.
   virtual XglNuVertex *split_v (XglNuVertex *vertex,
			    XglNuMonotone *& upper,
			    XglNuMonotone *& lower ) = 0;
   
   
   // Create a traversal XglNuVregion side. This is a packed version of
   // the monotone, and is always from top to bottom
   virtual XglNuTVSide *create_tvregion_side () = 0;
   
   
 protected:
   
   XglNuVertex *start_vertex;                   // start and end vertices
   XglNuVertex *end_vertex;
   
   Xgl_nu_trim_state v_state;                   // INC/DEC/SAME in V
   
   XglNuPatch *patch;                           // Patch to which it belongs
   
}; // class monotone





class XglNuMonotoneBor : public XglNuMonotone {
   
 public:
   
   XglNuMonotoneBor (XglNuVertex *top_vertex, 
		   XglNuVertex *bot_vertex,
		   XglNuPatch *patch1, 
		   Xgl_nu_border_tp side);         // LEFT or RIGHT

   virtual ~XglNuMonotoneBor();
   
   
   virtual Xgl_boolean inq_is_one_line();
   virtual Xgl_boolean is_border();
   
   // Is side to-left/intersecting/to-right of U line. Return -1, 0, 1
   virtual int compare_u (float u_line);
   
   // Split the monotone into two, at a V line given by a vertex
   virtual XglNuVertex *split_v (XglNuVertex *vertex,
			    XglNuMonotone *& upper, XglNuMonotone *& lower );
   
   
   // Create a traversal XglNuVregion side. This is a packed version of
   // the monotone, and is always from top to bottom
   virtual XglNuTVSide *create_tvregion_side();
   
   
   // XGL_NU_LEFT or XGL_NU_RIGHT border ?
   Xgl_nu_border_tp inq_side ()       { return side; };
   
   
 protected:
   
   Xgl_nu_border_tp side;             // XGL_NU_LEFT or XGL_NU_RIGHT
   
};





class XglNuMonotoneTrim : public XglNuMonotone {
   
 public:
   
   XglNuMonotoneTrim (XglNuSegTrim **segments1,   // global array of segments
		 int start_seg_ix1,               // start and end indices
		 int end_seg_ix1,                 //   into array
		 XglNuVertex *start_vertex1,      // start and end vertices
		 XglNuVertex *end_vertex1,
		 XglNuPatch *patch1);             // which patch ?
   
   virtual ~XglNuMonotoneTrim();
   
   virtual Xgl_boolean inq_is_one_line();
   virtual Xgl_boolean is_border();
   
   
   // Is side to-left/intersecting/to-right of U line. Return -1, 0, 1
   virtual int compare_u (float u_line);
   
   // Split a monotone at a V line given by a vertex
   virtual XglNuVertex *split_v (XglNuVertex *vertex, XglNuMonotone *& upper,
				 XglNuMonotone *& lower );
   
   
   // Create a traversal XglNuVregion side. This is a packed version of
   // the monotone, and is always from top to bottom
   virtual XglNuTVSide *create_tvregion_side();
   
   
 protected:
   
   // Functions
   int find_xsect_seg_v (float, XglNuSegTrim **&);
   
   // Data
   Xgl_nu_trim_segment_ptr *segments;    // Ptr into contiguous array of segs
   int num_segments;
   
};




// 
// Sorted list of monotones
// 

SORTITEMLIST (XglNuMonotoneList, XglNuMonotone,);

#endif  /* _XGLI_NUMONOTONE_H */
