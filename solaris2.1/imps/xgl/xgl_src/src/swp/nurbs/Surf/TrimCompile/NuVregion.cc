/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuVregion.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuVregion.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:24:48 1992 by Srikanth Subramaniam
 * Last Modified: Thu Sep 24 10:42:58 1992 by Srikanth Subramaniam
 *
 * Implementation of Vregion
 *
 ************************************************************************/

// includes
#include "NuVregion.h"
#include "NuVertex.h"
#include "NuMonotone.h"
#include "NuParamPatch.h"
#include "NuOutPtArr.h"
#include "NuTVregion.h"
#include "NuTVBase.h"
#include "NuTVSide.h"




// 
// Constructors
// 

XglNuVregion::XglNuVregion (XglNuMonotone *monotone1, 
			    XglNuMonotone *monotone2,
			    XglNuVregion *parent1 /*= NULL*/,
			    XglNuVregion *parent2 /*= NULL*/)

   : left_side (NULL), right_side (NULL),
     is_degenerate_flag (FALSE), is_zero_height_flag (FALSE)		  
{
   
   // Set left and right sides
   // Using left-handedness, the left side should be DEC and right side
   // should be INC

   if ( monotone1->inq_v_state() == XGL_NU_STATE_DEC &&
        monotone2->inq_v_state() == XGL_NU_STATE_INC ) {

      left_side = monotone1;
      right_side = monotone2;
   }

   else if ( monotone1->inq_v_state() == XGL_NU_STATE_INC &&
             monotone2->inq_v_state() == XGL_NU_STATE_DEC ) {

      left_side = monotone2;
      right_side = monotone1;
   }

   else {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuVregion::XglNuVregion",
		    "Monotones' v_states not opposite");
      return;
   }


   // Init base info
   top_base.gap_vertex = bot_base.gap_vertex = NULL;
   top_base.edge_flag = bot_base.edge_flag = XGL_NU_EDGE_INTERNAL;
   top_base.is_border = bot_base.is_border = FALSE;
   

   // Set parent and child information
   parent[0] = parent1;
   parent[1] = parent2;
   if (parent1) parent1->set_child (this);
   if (parent2) parent2->set_child (this);

   child[0] = child[1] = NULL;

}


XglNuVregion::~XglNuVregion ()
{
}


void
XglNuVregion::set_child (XglNuVregion *child_vregion)
{
   if (! child[0])
       child[0] = child_vregion;
   else if (! child[1])
       child[1] = child_vregion;

   else
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		    "XglNuVregion::set_child");
}


       
Xgl_boolean
XglNuVregion::has_vertex (XglNuVertex *vertex)
{
   if (right_side->has_vertex (vertex))
       return TRUE;
   else if (left_side->has_vertex (vertex))
       return TRUE;
   else
       return FALSE;
}



//
// Check whether the XglNuVregion is wrong
//

void
XglNuVregion::check_validity ()
{

   // Find if left bottom vertex is to the right of the right bottom vertex
   // If so, the Vregion is self-intersecting
   
   if (XglNuVertex::compare_u (left_side->inq_end_vertex(),
			  right_side->inq_start_vertex()) == 1) {
      
       ERROR->error (XGL_NE_TRIMCURVE_INTERSECT,
		     "XglNuVregion::check_validity");
       return;
    }
   
}





//
// Find whether a XglNuVregion encloses a vertex.
//      
 
Xgl_boolean 
XglNuVregion::encloses_vertex ( XglNuVertex *vertex )
{

   // Vertex is in if it is not to the left of the left side or
   // to the right of the right side
   
   float u = vertex->inq_seg()->inq_u();
   
   return (left_side->compare_u (u) != 1 &&
	   right_side->compare_u (u) != -1);
   
} // encloses_vertex





// 
// Test whether Vregion is degenerate. If it has a horizontal edge, that 
// needs to bundled with the child/parent Vregion. Then this Vregion can
// be thrown away
//

Xgl_boolean
XglNuVregion::test_degenerate ()

{

   // The Vregion is said to be of "zero height" if both sides are
   // zero-height and consist of only one line each.
   // Query the sides to see if they are of zero height, degenerate (start
   // and end vertices coincide), and one line (consist of 1 linear segment)

   Xgl_boolean left_is_zero_height, left_is_degenerate, left_is_one_line;
   Xgl_boolean right_is_zero_height, right_is_degenerate, right_is_one_line;
   
   left_side->inq_degenerate (left_is_zero_height,
			      left_is_degenerate, left_is_one_line);
   right_side->inq_degenerate (right_is_zero_height,
			       right_is_degenerate, right_is_one_line);


   is_zero_height_flag = left_is_zero_height && right_is_zero_height &&
                         left_is_one_line && right_is_one_line;

   
   // Vregion is degenerate only if
   // 1. It is of "zero-height", AND
   // 2. At least one side is degenerate
   // 2. Does not lie on top/bottom patch boundary, AND
   // 3. Does not have any gap vertices, AND
   //
   // 4. a. both sides are degenerate, OR
   //    b. the sides share a bottom vertex, and the Vregion above
   //       has no gap vertices, so it can merge with Vregion above, OR
   //    c. the sides share a top vertex, and the Vregion below
   //       has no gap vertices, so it can merge with Vregion below

   is_degenerate_flag = is_zero_height_flag &&
                        (left_is_degenerate || right_is_degenerate) &&
                        ! bot_base.is_border && ! top_base.is_border &&
                        bot_base.gap_vertex == NULL &&
                        top_base.gap_vertex == NULL;
   
   
   Xgl_boolean merge_with_above = FALSE;
   Xgl_boolean merge_with_below = FALSE;

   if (is_degenerate_flag) {
      merge_with_above =
	  left_side->inq_end_vertex() == right_side->inq_start_vertex() &&
	  parent[0] && parent[0]->bot_base.gap_vertex == NULL;
      merge_with_below =
	  left_side->inq_start_vertex() == right_side->inq_end_vertex() &&
	  child[0] && child[0]->top_base.gap_vertex == NULL;

      is_degenerate_flag = merge_with_above || merge_with_below ||
	                   (left_is_degenerate && right_is_degenerate);
   }
   

   // If it is degenerate, and need to merge with adjacent Vregion:
   // Get the edge flag of the non-degenerate sid, and pass it to
   // the bottom/top base of parent/child Vregion
   
   if (is_degenerate_flag &&
       (merge_with_above || merge_with_below)) {
      
      Xgl_nu_edge_flag edge_flag;
      
      if (left_is_degenerate && right_is_one_line)
	 edge_flag =
	     right_side->inq_start_vertex()->inq_seg()->inq_edge_flag();

      else if (right_is_degenerate && left_is_one_line)
	 edge_flag =
	     left_side->inq_start_vertex()->inq_seg()->inq_edge_flag();
	 
      else 
	  ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
			"XglNuVregion::test_degenerate",
			"Should not happen");

      if (merge_with_above)
	  parent[0]->set_bot_edge_flag (edge_flag);

      else // if (merge_with_below)
	  child[0]->set_top_edge_flag (edge_flag);

   } // is_degenerate

   
   return is_degenerate_flag;
   
} // test_degenerate




// 
// Package a compile-time Vregion into a traversal-time TVregion.
// 

XglNuTVregion *
XglNuVregion::create_tvregion ()
{
   
   // Check the XglNuVregion is wrong (eg: self-intersecting)
   check_validity ();
   if (ERROR->occured()) return NULL;
   

   // Create the XglNuTVregion sides first

   XglNuTVSide *tvregion_left = left_side->create_tvregion_side ();
   XglNuTVSide *tvregion_right = right_side->create_tvregion_side ();

   
   // Create the top and bottom bases
   // Find the type of top base and bottom base. If base is complete and
   // is a border of the patch, then it is of type KNOT (adjacency strip can
   // be performed during traversal)
   
   XglNuTVBase *tvregion_top, *tvregion_bot;

   Xgl_boolean both_sides_border = (left_side->is_border() &&
				right_side->is_border());

   
   if (top_base.gap_vertex)
       tvregion_top =
          new XglNuTVBase (XGL_NU_BASE_GAP, XGL_NU_EDGE_INTERNAL,
				 create_gap_pt (top_base.gap_vertex));

   else if (top_base.is_border) {

      tvregion_top = (both_sides_border) ?
	  new XglNuTVBase (XGL_NU_BASE_COMPLETE_BORDER) :
	  new XglNuTVBase (XGL_NU_BASE_TRIMMED_BORDER);
   }

   else
       tvregion_top =
          new XglNuTVBase (XGL_NU_BASE_REGULAR, top_base.edge_flag);

   
   if (bot_base.gap_vertex)
       tvregion_bot =
          new XglNuTVBase (XGL_NU_BASE_GAP, XGL_NU_EDGE_INTERNAL,
				 create_gap_pt (bot_base.gap_vertex));

   else if (bot_base.is_border) {

      tvregion_bot = (both_sides_border) ?
	  new XglNuTVBase (XGL_NU_BASE_COMPLETE_BORDER) :
          new XglNuTVBase (XGL_NU_BASE_TRIMMED_BORDER);
   }
				    
   else
       tvregion_bot =
          new XglNuTVBase (XGL_NU_BASE_REGULAR, bot_base.edge_flag);
   

   // Create misc information
   
   float top_v, bot_v;
   tvregion_left->inq_v_limits (bot_v, top_v);
   
   XglNuPatch *patch = left_side->inq_patch();

   
   // Construct the correct derived class of XglNuTVregion and initialize

   XglNuTVregion *tvregion =
       XglNuTVregion::new_instance (tvregion_left->inq_type(),
				    tvregion_right->inq_type());

   tvregion->init (tvregion_left, tvregion_right, tvregion_bot, tvregion_top,
		   FALSE, is_zero_height_flag, patch);
   
   return tvregion;

}



// 
// To package a gap vertex for traversal
// Simply transform it to the local coordinates of the patch
//   

XglNuOutPoint *
XglNuVregion::create_gap_pt (XglNuVertex *vertex)
{
   if (vertex == NULL)
       return NULL;
   else {

      XglNuOutPoint *gap_pt = new XglNuOutPoint;
      Xgl_pt_f2d param_pt;
      left_side->inq_patch()->param->xform_local (vertex->inq_seg()->inq_pt(),
						  param_pt);
      gap_pt->set_param (param_pt);

      return gap_pt;
   }
}
      


// 
// List of Vregions
// 

ITEMLIST_VIRTUAL_FUNCTIONS (XglNuVregionList, XglNuVregion);
