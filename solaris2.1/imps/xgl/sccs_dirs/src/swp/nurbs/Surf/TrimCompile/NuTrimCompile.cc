/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimCompile.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimCompile.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 10:51:18 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 16:07:31 1992 by Srikanth Subramaniam
 *
 * Implementation of TrimPatchCompile
 *
 ************************************************************************/

// includes
#include "NuTrimCompile.h"
#include "NuVregion.h"
#include "NuBorderGrid.h"
#include "NuTVList.h"
#include "NuDebug.h"
#include "NuVertExtreme.h"




// 
// Constructors
// 

XglNuTrimCompile::XglNuTrimCompile (XglNuPatch *parent1)
   : border_grid (NULL), trav_vregion_list (NULL),
     parent (parent1)
{
}

XglNuTrimCompile::~XglNuTrimCompile()
{
   // The class owns these lists. So destroy the items also
   
   vertex_list.empty (TRUE);
   monotone_list.empty (TRUE);
   active_vregion_list.empty (TRUE);
   closed_vregion_list.empty (TRUE);
   
   // Items are owned by other lists

   sort_vertex_list.empty (FALSE);

}



//
// To insert a vertex into a patch, ie: Make a patch responsible
// for its destruction
//

void
XglNuTrimCompile::insert_vertex (XglNuVertex *vertex)
{
   vertex_list.add (vertex);
}



//
// To insert a vertex into the sorted list for the patch. This is
// a list of interior and side vertices in order of decreasing V
//

void
XglNuTrimCompile::insert_sort_vertex (XglNuVertExtreme *vertex)
{
   sort_vertex_list.insert (vertex,
			    XglNuVertExtreme::compare_v);
}







//
// Compile a Trimmed patch. This is the second phase of compilation
// for trimming.
//
// We have 1. a list of monotones that belong to the patch
//         2. a list of vertices sorted by V value
//         3. a list of starting vertices at the top border
//
// The algorithm will trapezoidize the patch in U-V space. The result
// is a list of "Vregions" each of which consists of two horizontal
// V-lines and is flanked by U-V monotones on either side.
// The algorithm is the one given in Fournier and Montuno
//

  
void
XglNuTrimCompile::compile (int patch_u_ix1, int patch_v_ix1,
			   XglNuBorderGrid *border_grid1,
			   XglNuTVList *trav_vregion_list1)

{
   // Set data members

   patch_u_ix = patch_u_ix1;
   patch_v_ix = patch_v_ix1;
   border_grid = border_grid1;
   trav_vregion_list = trav_vregion_list1;
      
      
   
   // Take each of the side border vertices (including IN corners) in pairs
   // and create monotones

   create_side_monotones (XGL_NU_LEFT);
   create_side_monotones (XGL_NU_RIGHT);
   if (ERROR->occured()) return;

   // Take the vertices on the top border and create starting Vregions

   start_active_vregions ();
   if (ERROR->occured()) return;


   // Process each vertex in the sorted list one by one
   // This sorted list had been created while processing the trimming loops
   // during the first phase of compilation, ie: the global compilation

   FOR_ITEMLIST (sort_vertex_list)
       process_vertex ((XglNuVertExtreme *)sort_vertex_list());
   END_FOR_ITEMLIST


   // Transfer remaining active vregion list
   // Cycle thru active Vregion list. Don't increment, bcos the current
   // Vregion is getting removed form the list.
   // (kinda like a jogging machine)
       
   for (active_vregion_list.goto_first();
	active_vregion_list() != NULL; ) {

      active_vregion_list()->set_bot_is_border (TRUE);
      deactivate_vregion (active_vregion_list());
   }


   // Package the closed Vregions for traversal

   package_vregions ();
   if (ERROR->occured()) return;
   
} // compile









//
// The vertices on the XGL_NU_LEFT and XGL_NU_RIGHT borders are maintained by
// a global border_grid, not by the patch. Get these vertices,
// and create monotones by taking these in pairs. These monotones
// will be part of Vregions
//

void
XglNuTrimCompile::create_side_monotones (Xgl_nu_border_tp side) // LEFT/RIGHT
{

   XglNuVertex *vertex1, *vertex2;
   XglNuVertexList& side_list =
       *(border_grid->inq_border (patch_u_ix, patch_v_ix, side));
					     
   FOR_ITEMLIST (side_list) {

      vertex1 = side_list();
      side_list.goto_next();

      vertex2 = side_list();
      if (vertex2 == NULL) {
	 ERROR->error (XGL_NE_INTERNAL_ERROR,
		       "XglNuTrimPatch::create_side_monotones",
		       "# vertices must be even");
	 return;
      }


      // Create a border monotone (with no segments in between)
      XglNuMonotone *monotone;
      monotone = new XglNuMonotoneBor (vertex1, vertex2, parent, side);
      monotone_list.add (monotone);

   } END_FOR_ITEMLIST // side_list: for each vertex pair
         
   
} // create_side_monotones




//
// Start active Vregions for a patch. Take the vertices on the XGL_NU_TOP
// border of the patch, in pairs of extreme types 1A and 1B,
// and create vregions. Put these Vregions in an "active" list
//


void
XglNuTrimCompile::start_active_vregions ()
{

   // Get the top border vertices. Make a second copy of the list, so that
   // 1A and 1B vertices can be got separately. This takes care of very
   // special cases where 1A and 1B border vertices coincide, and the
   // sorting comparison routine could not resolve the precedence.
   
   XglNuVertexList& top_1A_list = 
       *(border_grid->inq_border (patch_u_ix, patch_v_ix, XGL_NU_TOP));

   XglNuVertexList top_1B_list;
   top_1B_list.copy (top_1A_list);
   
   top_1A_list.goto_first();
   top_1B_list.goto_first();

   
   // Traverse "both" lists, getting 1A vertices from one, and 1B from the
   // other. A consecutive 1A-1B vertex pair constitutes the start of an
   // active Vregion
   
   while (1) {

      for (; top_1A_list() != NULL; top_1A_list.goto_next()) {

	  if (top_1A_list()->inq_type() == XGL_NU_VERT_EXTREME) {
	      if (((XglNuVertExtreme *)top_1A_list())->inq_extreme_type()
	             == XGL_NU_VERT_ONE_A)
	         break;
	   }
	      
          else if (top_1A_list()->inq_type() == XGL_NU_VERT_CORNER) {
	     top_1B_list.goto_next();
	     break;
	  }
       }

      XglNuVertex *vertex_1A = top_1A_list();


      for (; top_1B_list() != NULL; top_1B_list.goto_next()) {

	  if (top_1B_list()->inq_type() == XGL_NU_VERT_EXTREME) {
	      if (((XglNuVertExtreme *)top_1B_list())->inq_extreme_type()
	             == XGL_NU_VERT_ONE_B)
	         break;
	   }
          else if (top_1B_list()->inq_type() == XGL_NU_VERT_CORNER) {
	     top_1A_list.goto_next();
	     break;
	  }
       }

      XglNuVertex *vertex_1B = top_1B_list();
      

      // exhausted all pairs ?
      if (vertex_1A == NULL && vertex_1B == NULL)
	  break; // .. out of loop of getting pairs

      else if (vertex_1A == NULL || vertex_1B == NULL) {
	 ERROR->error (XGL_NE_INTERNAL_ERROR,
		       "XglNuTrimPatch::start_active_vregions",
		       "top vertices dont pair up");
	 return;
      }

      else {
	 top_1A_list.goto_next();
	 top_1B_list.goto_next();

      }

      
      // Get the left and right monotones and create a new Vregion

      XglNuMonotone *monotone1, *monotone2;
      vertex_1A->inq_monotone (parent, monotone1);
      vertex_1B->inq_monotone (parent, monotone2);

      XglNuVregion *vregion = new XglNuVregion (monotone1, monotone2);
      vregion->set_top_is_border (TRUE);

      activate_vregion (vregion);

   } // while getting pairs of 1A-1A border vertices


   // Clean up temp storage
   top_1B_list.empty (FALSE);
   
} // start_active_vregions 






//
// Activate a Vregion
//

void
XglNuTrimCompile::activate_vregion (XglNuVregion *vregion)

{
   active_vregion_list.add (vregion);
}





//
// Deactivate a Vregion. A XglNuVregion is removed from the active list
// and put in the list of closed Vregions (add at beginning, bcos we want them
// "sorted" from bottom to top, rather than top to bottom).
//

      
void
XglNuTrimCompile::deactivate_vregion (XglNuVregion *vregion)

{
      
   active_vregion_list.remove (vregion);
   closed_vregion_list.add_first (vregion);

#ifdef XGL_DBG_NURBS
   NURBSDEBUG->vregion_draw (vregion);
#endif XGL_DBG_NURBS
   
}


				   

//
// Function: Package all the closed Vregions for traversal.
//

void
XglNuTrimCompile::package_vregions ()

{

   // Bundle "degenerate" Vregions as bottom/top base edges of
   // another Vregion
   
   FOR_ITEMLIST (closed_vregion_list)
       closed_vregion_list()->test_degenerate();
   END_FOR_ITEMLIST

       
   // Package all non-degenerate Vregions into traversal-time TVregions
       
   FOR_ITEMLIST (closed_vregion_list) {
      
      if (! closed_vregion_list()->is_degenerate ()) {
	 XglNuTVregion *tvregion = closed_vregion_list()->create_tvregion ();
	 trav_vregion_list->add_last (tvregion);
      }
						     
   } END_FOR_ITEMLIST // for every closed vregion

       
} // package_vregions





