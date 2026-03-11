/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPaDegen.cc	1.13	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPaDegen.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jan 17 10:36:17 1992 by Srikanth Subramaniam
 * Last Modified: Thu Sep 24 11:04:35 1992 by Srikanth Subramaniam
 *
 * Isolate degeneracies in a trimmed/untrimmed patch.
 *
 * Degeneracy detection yielded the following result:
 * a. 1 or 2 (diagonally opp.) degenerate corners
 * b. 1 to 4 degenerate edges
 *
 * Accordingly we trim away minimum areas of the patch, that contain these
 * degenerate edges or corners. The Vregions lying in these areas are
 * treated specially so that the normals come out right.
 *
 * Isolating a corner is done by snipping off the corner box.
 * Isolating an edge is done by cutting a line across the patch.
 * In case of an untrimmed patch, we cut up the rectangular patch.
 * In case of a trimmed patch, we split existing Vregions, and generate
 * new Vregions.
 *
 ************************************************************************/

// includes
#include "NuTrimPatch.h"
#include "NuTVList.h"
#include "NuTVSideLin.h"
#include "NuTVBase.h"
#include "NuCtrlDegen.h"
#include "NuThresholds.h"



// Offset for isolating the degenerate area in a patch
// #define DEGEN_OFFSET .2 // for debugging

#define DEGEN_OFFSET (1./XGL_NU_MAX_EVAL_NUM)



// 
// Create a XglNuTVregion out of a XGL_NU_COMPLETE patch. 
//
//

void
XglNuTrimPatch::create_complete_tvregion (Xgl_nu_edge_flag l_edge,
					  Xgl_nu_edge_flag r_edge,
					  Xgl_nu_edge_flag t_edge,
					  Xgl_nu_edge_flag b_edge)

{

   // Four corners of patch
   static Xgl_pt_f2d corner[4] = {{0., 0.}, {0., 1.},
				  {1., 0.}, {1., 1.}};

   // Create a XglNuTVregion covering entire area of patch.
   // Pass the right edge flags for left and right sides,
   // and for top and bottom bases
   
   XglNuTVregion *main_tvregion =
       XglNuTVregion::new_instance (XGL_NU_SIDE_DEC, XGL_NU_SIDE_DEC);

   main_tvregion->init
       (new XglNuTVSideLin (corner[XGL_NU_LEFT_BOTTOM],
			    corner[XGL_NU_LEFT_TOP],
			    XGL_NU_SIDE_DEC, l_edge),
	new XglNuTVSideLin (corner[XGL_NU_RIGHT_BOTTOM],
			    corner[XGL_NU_RIGHT_TOP],
			    XGL_NU_SIDE_DEC, r_edge),
	new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER, b_edge),
	new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER, t_edge),
	FALSE, FALSE, parent);
   
   tvregion_list->add (main_tvregion);
   
} // create_complete_tvregion




// 
// Inquire whether patch consist of only 1 TVregion that spans the entire
// area of the patch. If so, return the appropriate border edghes by looking
// at the side and base edges of the TVregion.
// This function is the inverse of create_complete_tvregion, and is also used
// to achieve the opposite effect: make a trimed patch untrimmed.
//

Xgl_boolean
XglNuTrimPatch::is_complete_tvregion (Xgl_nu_edge_flag& l_edge,
				      Xgl_nu_edge_flag& r_edge,
				      Xgl_nu_edge_flag& t_edge,
				      Xgl_nu_edge_flag& b_edge)
{
   // There has to be only one TVregion
   if (tvregion_list->inq_size() != 1)
       return FALSE;


   // Both sides have to be complete
   XglNuTVSide *left_side, *right_side;
   tvregion_list->first_item()->inq_sides (left_side, right_side);

   if (! left_side->is_complete (l_edge) ||
       ! right_side->is_complete (r_edge))
       return FALSE;

   XglNuTVBase *bot_base, *top_base;
   tvregion_list->first_item()->inq_bases (bot_base, top_base);

   t_edge = top_base->inq_edge_flag();
   b_edge = bot_base->inq_edge_flag();

   
   return TRUE;
   
}

   
   
   
   


// 
// Isolate degenerate areas of a trimmed patch.
// We may have to snip off one or more corners and/or borders. Take every
// TVregion in the trimmed patch. If it does not get cut, put it in either
// the "degenerate" list of Vregions or the normal list. If it has to be cut,
// split it into subTVregions, and label some of these sub-Vregions as
// degenerate
//
// Input:   List of original TVregions
// Output:  List of degenerate, and non-degenerate TVregions
//

void
XglNuTrimPatch::degen_isolate (XglNuCtrlDegen& degen)

{

   // Isolate border degeneracies

   for (int side = XGL_NU_LEFT; side <= XGL_NU_BOTTOM; side++) {

      if (degen.inq_border ((Xgl_nu_border_tp)side))
	  degen_isolate_border ((Xgl_nu_border_tp)side);
   }

	  
   // Isolate corner degeneracies

   for (int corner = XGL_NU_LEFT_BOTTOM;
	corner <= XGL_NU_RIGHT_TOP; corner++) {

      if (degen.inq_corner ((Xgl_nu_corner_tp)corner))
	  degen_isolate_corner ((Xgl_nu_corner_tp)corner);
   }

   
} // degen_isolate

   
   



// 
// Isolate border degeneracy along a border. Simply slice the
// patch along an iso-line very close to the border. TVregions between this
// line and the border are classified as degenerate
//

void
XglNuTrimPatch::degen_isolate_border (Xgl_nu_border_tp side)

{

   Xgl_boolean is_left_bottom =
       (side == XGL_NU_LEFT || side == XGL_NU_BOTTOM);
   Xgl_nu_uv_dir split_dir = (side == XGL_NU_BOTTOM || side == XGL_NU_TOP) ?
       XGL_NU_V_DIR : XGL_NU_U_DIR;
   
   float iso_line = (is_left_bottom) ? DEGEN_OFFSET : 1. - DEGEN_OFFSET;

   
   // We have an input list of TVregions. We need to generate a new set of
   // TVregions labelled as degenerate or non-degenerate

   tvregion_list->goto_first();
   while ((*tvregion_list)()) {

      XglNuTVregion *tvregion = (*tvregion_list)();
      tvregion_list->goto_next();


      // If a TVregion lies completely between border and cutting line, it
      // is a degenerate Vregion

      int compare_iso = (split_dir == XGL_NU_V_DIR) ?
	  tvregion->compare_v (iso_line) :
          tvregion->compare_u (iso_line);

      if ((compare_iso == -1 && is_left_bottom) ||
	  (compare_iso == 1 && !is_left_bottom))
	  
	 tvregion->set_has_degeneracy (TRUE);

      
      // If cutting line cuts TVregion, split TVregion into two sets, each
      // set having 1 or 2 TVregions. One set is labelled as degenerate
      
      else if (compare_iso == 0)
	  degen_split_tvregion (tvregion, split_dir, is_left_bottom,
				iso_line);
      
   } // for each input TVregion

   
} // degen_isolate_border





// 
// Isolate a corner degeneracy. Take a box at the given corner. Label 
// Vregions as degenerate or not, according to whether they lie inside
// or outside the box. If they intersect the box, cut them up into
// degenerate and non-degenerate Vregions
//

void
XglNuTrimPatch::degen_isolate_corner (Xgl_nu_corner_tp corner)

{
   // Corners of the corner boxes that lie inside the patch
   static Xgl_pt_f2d corner_offset_pt[4] =
       {{DEGEN_OFFSET, DEGEN_OFFSET},
	{DEGEN_OFFSET, 1.-DEGEN_OFFSET},
	{1.-DEGEN_OFFSET, DEGEN_OFFSET},
	{1.-DEGEN_OFFSET, 1.-DEGEN_OFFSET}};

   // Comparison values for point to be inside corner box
   static int corner_box_compare_u[4] = { -1, -1, 1, 1 };
   static int corner_box_compare_v[4] = { -1, 1, -1, 1 };

   // Process each TVregion. The TVegion may lie entirely outside, 
   // entirely inside, or intersect the corner box
   
   tvregion_list->goto_first();
   while ((*tvregion_list)()) {

      XglNuTVregion *tvregion = (*tvregion_list)();
      tvregion_list->goto_next();
      
      int compare_u = tvregion->compare_u (corner_offset_pt[corner].x);
      int compare_v = tvregion->compare_v (corner_offset_pt[corner].y);

      // If XglNuTVregion does not intersect corner box
      
      if (compare_u != 0 && compare_v != 0) {

	 // If it lies inside the corner box, label it as degenerate
      
	 if (compare_u == corner_box_compare_u[corner] &&
	     compare_v == corner_box_compare_v[corner])
	     tvregion->set_has_degeneracy (TRUE);

	 continue;
      }
	 

      // XglNuTVregion intersects box. Split it up in U and V directions.
      // Those sub-vregions that lie within the box are degenerate

      // If necessary, split in V direction into 2. Replace current TVregion
      // by the sub-Vregions. One of the sub-Vregions is non-degenerate
      // Take the other sub-XglNuVregion for further processing

      if (compare_v == 0) {
	 
	 XglNuTVregion *bot_tvregion = NULL, *top_tvregion = NULL;
	 tvregion->split_v (corner_offset_pt[corner].y,
			    bot_tvregion, top_tvregion);

	 tvregion_list->remove (tvregion, TRUE);
	 tvregion_list->add_first (top_tvregion);
	 tvregion_list->add_first (bot_tvregion);

	 // If XglNuTVregion intersects both U and V, then the corner pt will
	 // have to be added as a "gap" point on the other Vregion (the one
	 // that is not being processed further)

	 XglNuTVBase *gap_base, *other_base;
	 
	 if (corner == XGL_NU_LEFT_BOTTOM || corner == XGL_NU_RIGHT_BOTTOM) {
	    tvregion = bot_tvregion;
	    top_tvregion->inq_bases (gap_base, other_base);
	 }
	 
	 else {
	    tvregion = top_tvregion;
	    bot_tvregion->inq_bases (other_base, gap_base);
	 }

	 if (compare_u == 0)
	     gap_base->add_gap_point (corner_offset_pt[corner]);
	 

      } // split in V direction (if needed)


      // If necessary, split current TVregion in U direction, into (upto) 4
      // sub-Vregions. Label them as degenerate if they are within the box.
      // Replace XglNuTVregion by sub-Vregions in list
      
      if (compare_u == 0)
	  degen_split_tvregion (tvregion, XGL_NU_U_DIR,
				(corner == XGL_NU_LEFT_BOTTOM ||
				 corner == XGL_NU_LEFT_TOP),
				corner_offset_pt[corner].x);

      
   } // for each TVregion

   
} // degen_isolate_corner






// 
// Given that a TVregion needs to be cut by a U or V iso-line, split it
// into (upto) 4 sub-Vregions. Replace current TVregion by the sub-TVregions
// in the list of TVregions for the TrimPatch


void
XglNuTrimPatch::degen_split_tvregion (XglNuTVregion *tvregion,
				      Xgl_nu_uv_dir split_dir,
				      Xgl_boolean is_left_bottom,
				      float iso_line)
{

   // Upto 4 new sub-TVregions possible (only 2 possible when splitting in V)
   XglNuTVregion *new_tvregion[4];
   for (int i=0; i < 4; i++)
       new_tvregion[i] = NULL;


   // Split in U or V
   if (split_dir == XGL_NU_V_DIR)
       tvregion->split_v (iso_line, new_tvregion[0], new_tvregion[2]);
   else
       tvregion->split_u (iso_line, new_tvregion[0], new_tvregion[1],
			  new_tvregion[2], new_tvregion[3]);

   // Label those sub-TVregions that lie between the iso-line and the border,
   // as degenerate
   
   if (is_left_bottom) {
      if (new_tvregion[0])
	  new_tvregion[0]->set_has_degeneracy (TRUE);
      if (new_tvregion[1])
	  new_tvregion[1]->set_has_degeneracy (TRUE);
   }
   else {
      if (new_tvregion[2])
	  new_tvregion[2]->set_has_degeneracy (TRUE);
      if (new_tvregion[3])
	  new_tvregion[3]->set_has_degeneracy (TRUE);
   }
   
   
   // Delete the original TVregion, and replace it by the new
   // sub-TVregions
   
   tvregion_list->remove (tvregion, TRUE);
   
   for (i=3; i >= 0; i--)
       if (new_tvregion[i])
          tvregion_list->add_first (new_tvregion[i]);

   
} // degen_split_tvregion







