/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPaSub.cc	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPaSub.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jan 21 16:56:42 1992 by Leon Shirman
 * Last Modified: Wed Jul  8 12:55:34 1992 by Leon Shirman
 *
 * Routines for subdividing trimmed patches
 *
 ************************************************************************/

// includes
#include "NuTrimPatch.h"
#include "NuTVList.h"
#include "NuParamPatch.h"
#include "NuStitch.h"



//
// Subdivide each XglNuTVregion in the list and construct new lists
// for each of the subpatches
//

void
XglNuTrimPatch::subdivide (XglNuTrimPatch *botleft, XglNuTrimPatch *topleft,
		      XglNuTrimPatch *topright, XglNuTrimPatch *botright)
{
   
   XglNuTVregion *new_tvregion[10];
   int loc_u[8], loc_v[8];
   
   // Initialize all patches to be empty
   botleft->parent->set_type (XGL_NU_EMPTY);
   topleft->parent->set_type (XGL_NU_EMPTY);
   topright->parent->set_type (XGL_NU_EMPTY);
   botright->parent->set_type (XGL_NU_EMPTY);

   FOR_ITEMLIST ((*tvregion_list)) {

      XglNuTVregion *tvregion = (*tvregion_list)();

      for (int i = 0; i < 10; i++)
	 new_tvregion[i] = NULL;
	 
      int compare_u = tvregion->compare_u (0.5);
      int compare_v = tvregion->compare_v (0.5);

      if ((compare_u != 0) && (compare_v != 0)) {
	 
	 // region does not intersect isolines
	 // So, just transform the region into the appropriate subpatch
	 new_tvregion[0] = tvregion->new_copy ();
	 loc_u[0] = compare_u;
	 loc_v[0] = compare_v;
	 
      }
      else {

         // region intersects U or V isoline
	 
	 if ((compare_u != 0) && (compare_v == 0)) {

	    // split in horizontal direction
	    tvregion->split_v (0.5, new_tvregion[0], new_tvregion[1]);

	    loc_u[0] = loc_u[1] = compare_u;
	    loc_v[0] = -1;
	    loc_v[1] = 1;
	    
	 }
	 else if ((compare_u == 0) && (compare_v != 0)) {

	    // split in vertical direction
	    tvregion->split_u (0.5, new_tvregion[0], new_tvregion[1],
			            new_tvregion[2], new_tvregion[3]);

	    loc_u[0] = loc_u[1] = -1;
	    loc_u[2] = loc_u[3] = 1;
	    loc_v[0] = loc_v[1] = loc_v[2] = loc_v[3] = compare_v;
	 }
	 else {

	    // split in both directions; first do it in V
	    tvregion->split_v (0.5, new_tvregion[8], new_tvregion[9]);
	    
	    if (new_tvregion[8] != NULL) {
	       
	       // compare with U isoline again
	       compare_u = new_tvregion[8]->compare_u (0.5);
	       if (compare_u < 0)
		  new_tvregion[0] = new_tvregion[8];
	       else if (compare_u > 0)
		  new_tvregion[2] = new_tvregion[8];
	       
	       else {
		  // split in U direction
		  new_tvregion[8]->split_u (0.5,
					    new_tvregion[0], new_tvregion[1],
					    new_tvregion[2], new_tvregion[3]);
		  DELETE (new_tvregion[8]);
	       }
	    }
	    
	    if (new_tvregion[9] != NULL) {
	       
	       // compare with U isoline again
	       compare_u = new_tvregion[9]->compare_u (0.5);
	       if (compare_u < 0)
		  new_tvregion[4] = new_tvregion[9];
	       else if (compare_u > 0)
		  new_tvregion[6] = new_tvregion[9];
	       
	       else {
		  // split in U direction
		  new_tvregion[9]->split_u (0.5,
					    new_tvregion[4], new_tvregion[5],
					    new_tvregion[6], new_tvregion[7]);
		  DELETE (new_tvregion[9]);
	       }
	    }
	    
	    loc_u[0] = loc_u[1] = loc_u[4] = loc_u[5] = -1;
	    loc_u[2] = loc_u[3] = loc_u[6] = loc_u[7] = 1;
	    loc_v[0] = loc_v[1] = loc_v[2] = loc_v[3] = -1;
	    loc_v[4] = loc_v[5] = loc_v[6] = loc_v[7] = 1;
	 }
      }

      // xform the regions into appropriate coord system
      for (i = 0; i < 8; i++) {
	 if (new_tvregion[i] != NULL) {
	       
	    XglNuTrimPatch *subpatch;
	    if (loc_u[i] < 0) {
	       if (loc_v[i] < 0) 
		  subpatch = botleft;
	       else 
		  subpatch = topleft;
	    }
	    else {
	       if (loc_v[i] < 0) 
		  subpatch = botright;
	       else 
		  subpatch = topright;
	    }
	    new_tvregion[i]->xform_subdiv (loc_u[i], loc_v[i],
					   subpatch->parent); 
	    subpatch->tvregion_list->add (new_tvregion[i]);
	    subpatch->parent->set_type (XGL_NU_TRIMMED);
	 }
      
      } // for

      
   } END_FOR_ITEMLIST // ((*tvregion_list))
       
   
   /*
   // For empty patches, set dimensions of all stitching points to 0
   if (botleft->parent->param->inq_type () == XGL_NU_EMPTY) {
      botleft->parent->param->inq_stitch()->reset();
   }
   if (topleft->parent->param->inq_type () == XGL_NU_EMPTY) {
      topleft->parent->param->inq_stitch()->reset();
   }
   if (topright->parent->param->inq_type () == XGL_NU_EMPTY) {
      topright->parent->param->inq_stitch()->reset();
   }
   if (botright->parent->param->inq_type () == XGL_NU_EMPTY) {
      botright->parent->param->inq_stitch()->reset();
   }
   */
   
} // tvregion_subdiv
	       



