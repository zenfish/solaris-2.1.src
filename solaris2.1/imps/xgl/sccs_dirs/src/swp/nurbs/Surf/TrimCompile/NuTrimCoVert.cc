/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimCoVert.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimCoVert.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 11:18:44 1992 by Srikanth Subramaniam
 * Last Modified: Wed May  6 16:08:58 1992 by Srikanth Subramaniam
 *
 * Processing of vertices (sorted from top to bottom) and creating
 * Vregions in the process
 *
 ************************************************************************/

// includes
#include "NuTrimCompile.h"
#include "NuVregion.h"
#include "NuVertExtreme.h"


typedef void (XglNuTrimCompile::*ProcessVertexProc) (XglNuVertExtreme *);

static ProcessVertexProc process_vertex_proc[6] = {

   XglNuTrimCompile::process_one_a_vertex,
   XglNuTrimCompile::process_one_b_vertex,
   XglNuTrimCompile::process_two_a_vertex,
   XglNuTrimCompile::process_two_b_vertex,
   XglNuTrimCompile::process_three_a_vertex,
   XglNuTrimCompile::process_three_b_vertex
};



//
// This function represents an iteration of the trapezoidation
// algorithm. All vertices of the patch (except those in the XGL_NU_TOP
// and XGL_NU_BOTTOM) have been classified as 1A, 1B, etc and sorted.
// This function is called to process each such vertex. Depending
// on the type of the vertex, currently active Vregions may be
// closed, and new ones may be generated.
//


void
XglNuTrimCompile::process_vertex (XglNuVertExtreme *vertex)
{
   Xgl_nu_extreme_tp type = vertex->inq_extreme_type();

   if (type < XGL_NU_VERT_ONE_A || type > XGL_NU_VERT_THREE_B) {
      ERROR->error (XGL_NE_INTERNAL_ERROR,
		    "XglNuTrimCompile::process_vertex",
		    "Unknown vertex type");
      return;
   }

   (this->*process_vertex_proc[type]) (vertex);
}


       

//                                  /           /
// Process a ONE_A vertex:         *---------- /
//                                  \         /


void
XglNuTrimCompile::process_one_a_vertex (XglNuVertExtreme *vertex)
{

   // Find the active XglNuVregion that contains the vertex in its left 
   // monotone and take it off the active list

   FOR_ITEMLIST (active_vregion_list) 
      if (active_vregion_list()->inq_left()->has_vertex (vertex))
         break;
   END_FOR_ITEMLIST

   XglNuVregion *vregion = active_vregion_list();
   if (vregion == NULL) {
      ERROR->error (XGL_NE_INTERNAL_ERROR,
		    "XglNuTrimCompile::process_one_a_vertex",
		    "XglNuVregion not found");
      return;
   }

   
   // Split the right monotone by the V value of the vertex

   XglNuMonotone *upper_right = NULL, *lower_right = NULL;
   split_monotone ( vregion->inq_right(), vertex, 
                    upper_right, lower_right );


   // Close off the current Vregion
   vregion->set_right (upper_right);


   // Start a new active XglNuVregion starting at the vertex

   XglNuMonotone *left = vertex->inq_other_monotone (vregion->inq_left());

   XglNuVregion *new_vregion = new XglNuVregion (left, lower_right, vregion);
   activate_vregion (new_vregion);

   deactivate_vregion (vregion);
   
} // process_one_a_vertex




//                               /          \
// Process a ONE_B vertex:      /------------*
//                             /             /


void
XglNuTrimCompile::process_one_b_vertex (XglNuVertExtreme *vertex)
{

   // Find the active XglNuVregion that contains the vertex in its right
   // monotone and take it off the active list

   FOR_ITEMLIST (active_vregion_list) 
       if (active_vregion_list()->inq_right()->has_vertex (vertex))
         break;
   END_FOR_ITEMLIST

   XglNuVregion *vregion = active_vregion_list();
   if (vregion == NULL) {
      ERROR->error (XGL_NE_INTERNAL_ERROR,
		    "XglNuTrimCompile::process_one_b_vertex",
		    "XglNuVregion not found");
      return;
   }

   
   // Split the left monotone by the V value of the vertex

   XglNuMonotone *upper_left = NULL, *lower_left = NULL;
   split_monotone ( vregion->inq_left(), vertex,
                    upper_left, lower_left );


   // Close off the current Vregion
   vregion->set_left (upper_left);


   // Start a new active XglNuVregion starting at the vertex

   XglNuMonotone *right = vertex->inq_other_monotone (vregion->inq_right());

   XglNuVregion *new_vregion = new XglNuVregion (lower_left, right, vregion);
   activate_vregion (new_vregion);

   deactivate_vregion (vregion);

} // process_one_b_vertex





//                                   /     \ /    \         
// Process a TWO_A vertex           /-------*------\
//                                 /                \


void
XglNuTrimCompile::process_two_a_vertex (XglNuVertExtreme *vertex)
{

   // Find the active region that "encloses" the vertex
   // and deactivate it

   FOR_ITEMLIST (active_vregion_list)
      if (active_vregion_list()->encloses_vertex (vertex))
         break;
   END_FOR_ITEMLIST

   XglNuVregion *vregion = active_vregion_list();       
   if (vregion == NULL) {
      ERROR->error (XGL_NE_INTERNAL_ERROR,
		    "XglNuTrimCompile::process_two_a_vertex",
		    "XglNuVregion not found");
      return;
   }
   


   // Split the left and right monotones at the vertex V value

   XglNuMonotone *upper_left = NULL, *lower_left = NULL, 
            *upper_right = NULL, *lower_right = NULL;

   split_monotone ( vregion->inq_left(), vertex,
                    upper_left, lower_left );
   split_monotone ( vregion->inq_right(), vertex,
                    upper_right, lower_right );

   
   // Cut off the vregion at this V value

   vregion->set_left (upper_left);
   vregion->set_right (upper_right);

   
   // Start two new Vregions starting at vertex

   XglNuMonotone *monotone1 = NULL, *monotone2 = NULL;
   vertex->inq_monotones (parent, monotone1, monotone2);
   if (monotone1->inq_v_state() == XGL_NU_STATE_DEC)
       SWAP (XglNuMonotone *, monotone1, monotone2);

   XglNuVregion *vregion1 = new XglNuVregion (lower_left, monotone1, vregion);
   XglNuVregion *vregion2 = new XglNuVregion (monotone2, lower_right, vregion);

   
   // Activate the two new Vregions. Add the vertex to one of them, as a gap
   // vertex
   
   activate_vregion (vregion1);
   activate_vregion (vregion2);


   // Deactivate the old XglNuVregion 

   vregion->add_bot_gap_vertex (vertex);
   deactivate_vregion (vregion);

   
} // process_two_a_vertex




//                                    *
// Process a TWO_B vertex            / \
//                                  /   \


void
XglNuTrimCompile::process_two_b_vertex (XglNuVertExtreme *vertex)
{

   // Start a new active XglNuVregion starting at the vertex

   XglNuMonotone *monotone1 = NULL, *monotone2 = NULL;
   vertex->inq_monotones (parent, monotone1, monotone2);
   if (monotone1->inq_v_state() == XGL_NU_STATE_INC) 
      SWAP (XglNuMonotone *, monotone1, monotone2);

   XglNuVregion *new_vregion = new XglNuVregion (monotone1, monotone2);
   activate_vregion (new_vregion);
   
} // process_two_b_vertex





//                                \   /
// Process a THREE_A vertex        \ /
//                                  *


void
XglNuTrimCompile::process_three_a_vertex (XglNuVertExtreme *vertex)
{
   // Find the active XglNuVregion that contains the vertex in its left 
   // monotone

   FOR_ITEMLIST (active_vregion_list) 
      if (active_vregion_list()->has_vertex (vertex))
         break;
   END_FOR_ITEMLIST

   XglNuVregion *vregion = active_vregion_list();       
   if (vregion == NULL) {
      ERROR->error (XGL_NE_INTERNAL_ERROR,
		    "XglNuTrimCompile::process_three_a_vertex",
		    "XglNuVregion not found");
      return;
   }


   // Close off that Vregion. 
   deactivate_vregion (vregion);


} // process_three_a_vertex





//                                   /    \ /    \
// Process a THREE_B vertex         /------*------\
//                                 /               \


void
XglNuTrimCompile::process_three_b_vertex (XglNuVertExtreme *vertex)
{

   // Find the Vregions for two monotones that end in the vertex
   // Remove both from the active list and add them to final list

   FOR_ITEMLIST (active_vregion_list) 
      if (active_vregion_list()->inq_right()->has_vertex (vertex))
         break;
   END_FOR_ITEMLIST

   XglNuVregion *left_vregion = active_vregion_list();

   FOR_ITEMLIST (active_vregion_list) 
      if (active_vregion_list()->inq_left()->has_vertex (vertex))
         break;
   END_FOR_ITEMLIST

   XglNuVregion *right_vregion = active_vregion_list();       

   if (left_vregion == NULL || right_vregion == NULL ||
       left_vregion == right_vregion) {
      ERROR->error
	  (XGL_NE_INTERNAL_ERROR, "XglNuTrimCompile::process_three_b_vertex",
	   "XglNuVregion not found");
      return;
   }




   // Split the left and right Vregions at the V-value of the vertex


   XglNuMonotone *upper_left = NULL, *lower_left = NULL,
            *upper_right = NULL, *lower_right = NULL;
   
   split_monotone ( left_vregion->inq_left(), vertex,
                    upper_left, lower_left );
   split_monotone ( right_vregion->inq_right(), vertex, 
                    upper_right, lower_right );

   left_vregion->set_left (upper_left);
   right_vregion->set_right (upper_right);

   
   // Start a new active XglNuVregion starting at the vertex. Add the vertex as
   // a gap vertex.

   XglNuVregion *new_vregion = new XglNuVregion (lower_left, lower_right,
				       left_vregion, right_vregion);

   activate_vregion (new_vregion);
   new_vregion->add_top_gap_vertex (vertex);
   

   // Deactivate the current Vregions 
   
   deactivate_vregion (left_vregion);
   deactivate_vregion (right_vregion);  

   
} // process_three_b_vertex



					  
					  



//
// Create a monotone and attach it to the Patch
//

void
XglNuTrimCompile::create_monotone (Xgl_nu_trim_segment_ptr *segments,
				     int start_seg_ix, int end_seg_ix,
				     XglNuVertex *start_vertex,
				     XglNuVertex *end_vertex)

{

   XglNuMonotone *monotone = new XglNuMonotoneTrim (segments, 
                                          start_seg_ix, end_seg_ix,
				          start_vertex, end_vertex, 
 					  parent);
   monotone_list.add (monotone);

}
     



//
// Split a monotone and attach the new vertex and monotones to the
// patch. 
//

void
XglNuTrimCompile::split_monotone (XglNuMonotone *monotone,
				    XglNuVertex *vertex,
				    XglNuMonotone *& upper,
				    XglNuMonotone *& lower )
{

   // Split the monotone, and create a a new vertex

   XglNuVertex *new_vertex = monotone->split_v (vertex, upper, lower);


   // Make the patch the owner of the new vertex and monotones

   vertex_list.add (new_vertex);

   monotone_list.add (upper);
   monotone_list.add (lower);

}
