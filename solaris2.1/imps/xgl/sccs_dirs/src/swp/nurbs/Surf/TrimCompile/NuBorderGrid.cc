/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBorderGrid.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBorderGrid.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 16:20:06 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 11:49:12 1992 by Srikanth Subramaniam
 *
 * This class contains information about the patch border crossings
 * of trimming curves in a B-spline. This information is generated
 * while traversing the loops, and is used by every patch to create
 * Vregions.
 *
 ************************************************************************/




// Includes

#include <new.h>
#include "NuBorderGrid.h"
#include "NuKnotArr.h"
#include "NuSegTrim.h"
#include "NuVertex.h"
#include "NuVertExtreme.h"


// Macros for array access

#define CORNERS(i,j)	corners [ (i) * (v_npatches+1) + (j) ]
#define UL_BORDERS(i,j)	ul_borders [ (i) * (v_npatches) + (j) ]
#define UR_BORDERS(i,j)	ur_borders [ (i) * (v_npatches) + (j) ]
#define V_BORDERS(i,j)  v_borders [ (i) * (v_npatches+1) + (j) ]






// 
// Constructors
// 

XglNuBorderGrid::XglNuBorderGrid (XglNuKnotArr *u_knots1,
				  XglNuKnotArr *v_knots1)
     : u_knots (u_knots1), v_knots (v_knots1),
       corners (NULL),
       ul_borders (NULL), ur_borders (NULL),
       v_borders (NULL)

{

   u_npatches = u_knots->inq_dim() - 1;
   v_npatches = v_knots->inq_dim() - 1;


   // Allocate the U and V borders

   ul_borders = new XglNuVertexList [ (u_npatches + 1) * (v_npatches) ];
   ur_borders = new XglNuVertexList [ (u_npatches + 1) * (v_npatches) ];
   v_borders  = new XglNuVertexList [ (u_npatches)     * (v_npatches + 1) ];


   // Allocate and set the corners to the knot intersections
   // Initialize each corner to OUT (of the significant region)

   corners = new XglNuVertCorner [ (u_npatches + 1) * (v_npatches + 1) ];

   for (int i=0; i < u_knots->inq_dim(); i++) {
      for (int j=0; j < v_knots->inq_dim(); j++) {

         Xgl_pt_f2d corner_pt;
         corner_pt.x = (*u_knots)(i).val;
         corner_pt.y = (*v_knots)(j).val;
	 XglNuVertCorner *corner =
	     new (&CORNERS(i,j)) XglNuVertCorner (corner_pt,
						    XGL_NU_CORNER_OUT);
      }
   }

       
} // XglNuBorderGrid 


// Removecorne vertices from a list of border vertices
static void
XgliBorderRemoveCorners (XglNuVertexList& list)
{
   if (! list.is_empty()) {

      if (list.first_item()->inq_type() == XGL_NU_VERT_CORNER)
	  list.remove (list.first_item(), FALSE);
      if (list.last_item()->inq_type() == XGL_NU_VERT_CORNER)
	  list.remove (list.last_item(), FALSE);
   }

}


XglNuBorderGrid::~XglNuBorderGrid ()
{

   // Delete the arrays of vertex lists and corners
   // Take care not to delete corner vertices that have been added to the
   // border lists. These are owned by the array of corners

   for (register int i=0; i < (u_npatches + 1)*(v_npatches); i++)
      XgliBorderRemoveCorners (ul_borders[i]);

   for (i=0; i < (u_npatches + 1)*(v_npatches); i++)
      XgliBorderRemoveCorners (ur_borders[i]);

   for (i=0; i < (u_npatches)*(v_npatches + 1); i++)
      XgliBorderRemoveCorners (v_borders[i]);
       

   DELETE_ARRAY (ul_borders);
   DELETE_ARRAY (ur_borders);
   DELETE_ARRAY (v_borders);
   DELETE_ARRAY (corners);
}




//
// Given the segments of a trimming loop, locate the starting patch
// If the starting point lies on a knot segment, cycle back starting from
// the last segment until a segment that does not lie on a knot segment.
// This ensures that the loop ends on this starting patch
//

void 
XglNuBorderGrid::find_start_patch (XglNuSegTrim ** segments,
				   int num_segments,
				   int& patch_u_ix,
				   int& patch_v_ix)
{
   

   // Find which interval "[)" the x and y values lie in
   // Also find whether the point lies on a knot line
   // XglNuKnotArr uses Bsearch for this purpose

   float start_u = segments[0]->inq_u();
   float start_v = segments[0]->inq_v();
   
   Xgl_boolean on_u_line = u_knots->find_interval (start_u, patch_u_ix);
   Xgl_boolean on_v_line = v_knots->find_interval (start_v, patch_v_ix);

   if (on_u_line) {

      // If left-most or rightmost patch, there is no ambiguity
      if (patch_u_ix == 0)
	  ;

      else if (patch_u_ix == u_knots->inq_dim()-1)
	  patch_u_ix--;

      else { // Lies on internal U knot line

	 for (int i=num_segments-1; i > 0; i--)
	     if (! XGL_IS_EQUAL (segments[i]->inq_u(), start_u))
	        break;

	 if (i == 0) {
	     ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
			   "XglNuBorderGrid::find_start_patch",
			   "Start patch U index ambiguity");
	     return;
	  }

	 if (XGL_IS_LESSER (segments[i]->inq_u(), start_u))
	     patch_u_ix--;
         		 
      } // Lies on internal U knot line

   } // if (on_u_line)


   if (on_v_line) {

      // If bottom-most or top-most patch, there is no ambiguity
      if (patch_v_ix == 0)
	  ;

      else if (patch_v_ix == v_knots->inq_dim()-1)
	  patch_v_ix--;

      else { // Lies on internal V knot line


	 for (int i=num_segments-1; i > 0; i--)
	     if (! XGL_IS_EQUAL (segments[i]->inq_v(), start_v))
	        break;

	 if (i == 0) {
	     ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
			   "XglNuBorderGrid::find_start_patch",
			   "Start patch V index ambiguity");
	     return;
	  }

	 if (XGL_IS_LESSER (segments[i]->inq_v(), start_v))
	     patch_v_ix--;
         		 
      } // Lies on internal V knot line

   } // if (on_v_line)



}





// 
// Given that there is a border crossing of a trimming loop, create two
// border vertices, one for each side.
// We are given the border and the two sub segments at the intersection
// Create the correct type of extreme vertices for either patch
// Also insert these in the appropriate sorted lists
// in the case of LEFT & RIGHT borders, two different vertices have to be
// created, bcos the extreme types are different for either patch. But for
// TOP or BOTTOM, it is enough to create one, bcos the extreme types are
// are same.
//

void
XglNuBorderGrid::create_border_vertices (Xgl_nu_border_tp border_type,
					                         // LEFT, etc
					 XglNuSegTrim *seg1,     // Segments
					 XglNuSegTrim *seg2,     //   at Xing
					 int patch_u_ix,	 // patch ix
					 int patch_v_ix,         // output Vs
					 XglNuVertExtreme *& vertex1,
					 XglNuVertExtreme *& vertex2)

{

   // Create new vertex. Ask it to take ownership of the Xgl_nu_trim_segment.
   // (By default, it creates a new copy of the XglNuSegTrim for itself)
   // Insert in the sorted list for the appropriate border piece.
   // The sorting is done by decreasing V

   switch (border_type) {


    // For BOTTOM and TOP, create only one vertex. Generate 1A or 1B extreme
    // type.

    case XGL_NU_BOTTOM:

      vertex1 = new XglNuVertExtreme (seg1, seg2, FALSE);
      vertex2 = vertex1;
      V_BORDERS (patch_u_ix, patch_v_ix).insert
	  (vertex1, XglNuVertExtreme::compare_u );
      break;

      
    case XGL_NU_TOP:

      vertex1 = new XglNuVertExtreme (seg1, seg2, FALSE);
      vertex2 = vertex1;
      V_BORDERS (patch_u_ix, patch_v_ix+1).insert
	  (vertex1, XglNuVertExtreme::compare_u );
      break;

      
   // For LEFT and RIGHT, create two extreme vertices, one for each patch.
      
   case XGL_NU_LEFT:

      vertex1 = new XglNuVertExtreme (XGL_NU_LEFT, seg1, seg2, TRUE);
      vertex2 = new XglNuVertExtreme (XGL_NU_RIGHT, seg1, seg2, FALSE);

      UL_BORDERS (patch_u_ix, patch_v_ix).insert
	  (vertex1, XglNuVertExtreme::compare_v );
      UR_BORDERS (patch_u_ix, patch_v_ix).insert
	  (vertex2, XglNuVertExtreme::compare_v );
      break;

   case XGL_NU_RIGHT:
   
      vertex1 = new XglNuVertExtreme (XGL_NU_RIGHT, seg1, seg2, TRUE);
      vertex2 = new XglNuVertExtreme (XGL_NU_LEFT, seg1, seg2, FALSE);

      UR_BORDERS (patch_u_ix+1, patch_v_ix).insert
	  (vertex1, XglNuVertExtreme::compare_v );
      UL_BORDERS (patch_u_ix+1, patch_v_ix).insert
	  (vertex2, XglNuVertExtreme::compare_v );
      break;


    case XGL_NU_NOT_BORDER:
    default:
      vertex1 = vertex2 = NULL;
      break;
      
    } // switch (border_type)        

   
}







//
// After all the trimming loops have been compiled, we need to
// know which corners are IN and which are OUT. THis is determined
// by the # of crossings of the V-line upto a corner (using the
// odd-winding rule). The IN corners are added to the respective
// list of border vertices
//


void 
XglNuBorderGrid::update_corners ()
{

   int i, j;

   // For every row of V-borders
   for (j = 0; j < v_npatches+1; j++) {

      // For every corner in the row
      // (The first & last corners in any row are always OUT bcos
      //  if there is any trimming at all, they will be outside)

      int sum_crossings = 0;
      for (i = 1; i < u_npatches; i++) {

         // If the sum of V-crossings from the left upto the corner is 
         // odd, then the corner is IN (due to odd-winding)

         sum_crossings += V_BORDERS(i-1, j).inq_size();

         if (sum_crossings % 2 == 1)
	     CORNERS(i,j).set_corner_type (XGL_NU_CORNER_IN);

      } // for every corner

   } // for every row            


   // Insert IN corners in border lists

   for (j = 0; j < v_npatches+1; j++)
      for (i = 1; i < u_npatches; i++)
         if (CORNERS(i,j).is_in ()) {

	    XglNuVertCorner *in_corner = & CORNERS (i,j);

	    
	    V_BORDERS (i-1,j).add_last (in_corner);
	    V_BORDERS (i,  j).add_first (in_corner);

	    UL_BORDERS(i,  j).add_last (in_corner);
	    UR_BORDERS(i,  j).add_last (in_corner);

	    if (j > 0) {
	       UL_BORDERS(i,j-1).add_first (in_corner);
	       UR_BORDERS(i,j-1).add_first (in_corner);
	    }

	 } // if IN corner


} // update_corners





//
// To find whether a given (untrimmed) patch is IN or OUT of
// the significant region. If the # of V-border crossings before
// the top-left corner is odd, then the patch is IN, due to the
// odd-winding rule. This IN/OUT info is computed during
// update_corners()
//

Xgl_boolean
XglNuBorderGrid::patch_is_in (int patch_u_ix, int patch_v_ix)
{
   return (CORNERS(patch_u_ix, patch_v_ix+1).is_in());
} 





//
// To inquire the border vertices for a given border of a given patch
//

XglNuVertexList *
XglNuBorderGrid::inq_border (int patch_u_ix, int patch_v_ix,// patch
			     Xgl_nu_border_tp side)         // LEFT,RIGHT,etc

{

   switch (side) {

    case XGL_NU_LEFT:
      return & UL_BORDERS (patch_u_ix, patch_v_ix);
    case XGL_NU_RIGHT:
      return & UR_BORDERS (patch_u_ix+1, patch_v_ix);
    case XGL_NU_BOTTOM:
      return & V_BORDERS (patch_u_ix, patch_v_ix);
    case XGL_NU_TOP:
      return & V_BORDERS (patch_u_ix, patch_v_ix+1);

    case XGL_NU_NOT_BORDER:
    default:
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		    "XglNuBorderGrid::inq_border");
      return NULL;
   }

   
} // inq_border




