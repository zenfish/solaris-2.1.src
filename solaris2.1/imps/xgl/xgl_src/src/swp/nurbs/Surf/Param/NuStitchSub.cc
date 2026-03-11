/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStitchSub.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuStitchSub.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Jul 19 13:16:46 1992 by Leon Shirman
 * Last Modified: Fri Aug 21 15:31:56 1992 by Leon Shirman
 *
 * Routines for constructing stitching strips for subdivided patches
 *
 ***********************************************************************/


#include "NuStitch.h"
#include "NuStickyLines.h"
#include "NuPatch.h"
#include "NuParamPatch.h"
#include "NuSubPatch.h"
#include "NuTrimPatch.h"


XglNuStitch::XglNuStitch()
{
}

XglNuStitch::~XglNuStitch ()
{
}


//
// Combine the stitching strips from the subpatches
//

void
XglNuStitch::combine_subdiv_pts (XglNuPatch *botleft, XglNuPatch *topleft,
			    XglNuPatch *topright, XglNuPatch *botright)
{
    // Combine stitching points on the exteior boundaries

    XglNuStitch *bl = botleft->param->inq_stitch();
    XglNuStitch *tl = topleft->param->inq_stitch();
    XglNuStitch *tr = topright->param->inq_stitch();
    XglNuStitch *br = botright->param->inq_stitch();
    Xgl_boolean bl_isin = ! botleft->param->inq_rejected();
    Xgl_boolean tl_isin = ! topleft->param->inq_rejected();
    Xgl_boolean tr_isin = ! topright->param->inq_rejected();
    Xgl_boolean br_isin = ! botright->param->inq_rejected();

    bottom_stitching_pts.combine_pts 
	((XglNuStitchArr *) &bl->bottom_stitching_pts, 
	 (XglNuStitchArr *) &br->bottom_stitching_pts);
    top_stitching_pts.combine_pts 
	((XglNuStitchArr *) &tl->top_stitching_pts, 
         (XglNuStitchArr *) &tr->top_stitching_pts);
    left_stitching_pts.combine_pts 
	((XglNuStitchArr *) &bl->left_stitching_pts, 
	 (XglNuStitchArr *) &tl->left_stitching_pts);
    right_stitching_pts.combine_pts
	((XglNuStitchArr *) &br->right_stitching_pts, 
	 (XglNuStitchArr *) &tr->right_stitching_pts);

    // Now create stitching strips on the interior boundaries
    // unless patches are rejected out

    if (bl_isin && tl_isin)
	tl->bottom_stitching_strip.create_subdiv 
	    ((XglNuStitchArr *) &bl->top_stitching_pts,
	     (XglNuStitchArr *) &tl->bottom_stitching_pts);

    if (br_isin && tr_isin)
	tr->bottom_stitching_strip.create_subdiv 
	    ((XglNuStitchArr *) &br->top_stitching_pts,
	     (XglNuStitchArr *) &tr->bottom_stitching_pts);

    if (tr_isin && tl_isin)
	tr->left_stitching_strip.create_subdiv 
	    ((XglNuStitchArr *) &tr->left_stitching_pts,
	     (XglNuStitchArr *) &tl->right_stitching_pts);

    if (br_isin && bl_isin)
	br->left_stitching_strip.create_subdiv 
	    ((XglNuStitchArr *) &br->left_stitching_pts,
	     (XglNuStitchArr *) &bl->right_stitching_pts);
}



//
// Combine two sets of stitching points.  Both first and second array
// consist of pairs of C type points, with points of type A in between
// them (0 to 1, 2 to 3, 4 to 5, etc).  All points between C type points
// (1 to 2, 3 to 4, etc) will be ignored when stitching strip is built.
//
void
XglNuStitchArr::combine_pts (XglNuStitchArr *first, XglNuStitchArr *second)
{
   set_dim (first->inq_dim() + second->inq_dim());
   
   // Copy the appropriately scaled points of the first array

   goto_first();
   FOR_ARRAY ((*first)) {

      THIS().val = 0.5 * (*first)().val;
      THIS().type = (*first)().type;

      THIS.goto_next();

   } END_FOR_ARRAY

       
   // See if the last point of the 1st array and the first point of the
   // 2nd array are the same.  If so, don't duplicate it.  If, in
   // addition, both are of type C, this means that the region is
   // continuing -- so reset point type to A.  If exactly one of them is C,
   // then the region just started or finished -- so leave it C.
   
   int sec_start;
   
   first->goto_last();
   second->goto_first();
   if (XGL_IS_EQUAL ((*first)().val, 1.0) &&
       XGL_IS_EQUAL ((*second)().val, 0.0)) {
      
      Xgl_boolean firstC = ((*first)().type == XGL_NU_STITCH_C);
      Xgl_boolean secondC = ((*second)().type == XGL_NU_STITCH_C);

      this->goto_prev();
      
      if (firstC && secondC)
          (*this)().type = XGL_NU_STITCH_A;
      else if (firstC || secondC)
          (*this)().type = XGL_NU_STITCH_C;
      else
	  (*this)().type = (*second)().type;
	  
      this->goto_next();
      sec_start = 1;
      second->goto_next();
   }
   else
       sec_start = 0;
   
   // Copy the points from the second array
   
   for (int i = sec_start; i < second->inq_dim(); i++) {

      (*this)().val = 0.5 + 0.5 * (*second)().val;
      (*this)().type = (*second)().type;

      this->goto_next();
      second->goto_next();
   }
   
   if (sec_start != 0)
       set_dim (first->inq_dim() + second->inq_dim() - 1);
}


//
// Create stitching points on the smallest subdivision patch (leaf).
// The stitching points are uniformly spaced (except for sticky lines)
// Points are assigned type A just to distinguish from boundary points.
// Boundary points are assigned type C.
//

void
XglNuStitch::create_hori_unif_pts (int nsteps,
			      XglNuStickyLines *sticky,
			      XglNuStitchHoriArr *result)
{
   sticky->init_u (0.0, 1.0, 1.0/nsteps);
   result->set_dim (sticky->inq_total_num_u());
   
   int out_ix = 0;
   float val = 0.0;
   
   result->goto_first();
   Xgl_boolean not_over = sticky->get_next_u (val);
   while (not_over) {
      
      (*result)().val = val;
      (*result)().type = XGL_NU_STITCH_A;

      result->goto_next();
      out_ix++;
      not_over = sticky->get_next_u (val);
   }

   result->set_dim (out_ix);
   (*result)(0).type = (*result)(out_ix-1).type = XGL_NU_STITCH_C;
}


void
XglNuStitch::create_vert_unif_pts (int nsteps,
			      XglNuStickyLines *sticky,
			      XglNuStitchVertArr *result)
{
   sticky->init_v (0.0, 1.0, 1.0/nsteps);
   result->set_dim (sticky->inq_total_num_v());
   
   int out_ix = 0;
   float val = 0.0;
   
   result->goto_first();
   Xgl_boolean not_over = sticky->get_next_v (val);
   while (not_over) {
      
      (*result)().val = val;
      (*result)().type = XGL_NU_STITCH_A;

      result->goto_next();
      out_ix++;
      not_over = sticky->get_next_v (val);
   }
   result->set_dim (out_ix);
   (*result)(0).type = (*result)(out_ix-1).type = XGL_NU_STITCH_C;
}

//
// Construct the stitching points from Q points, sticky object, and #steps.
// The qpts array
// consists of pairs of C type points.  Interior points of type A are added
// in between first pairs of C points (0 to 1, 2 to 3, 4 to 5, etc).
// All points between second C type pairs (1 to 2, 3 to 4, etc) are ignored.
//

void
XglNuStitch::build_hori_stitching (XglNuStitchHoriArr *qpts,
                              Xgl_nu_patch_tp border_tp,
			      XglNuStickyLines *sticky,
			      int nsteps,
			      XglNuStitchHoriArr *result)
{
   if (border_tp == XGL_NU_EMPTY) {
      result->reset ();
      return;
   }
   
   sticky->init_u (0.0, 1.0, 1.0/nsteps);
   result->set_dim (sticky->inq_total_num_u() + qpts->inq_dim());
   int out_ix = 0;
   Xgl_boolean not_over = TRUE;

   int pt_ix = 0;
   result->goto_first();
   while (pt_ix < qpts->inq_dim() ) {

      float val1 = (*qpts)(pt_ix++).val;
      float val2 = (*qpts)(pt_ix++).val;
      float val = 0.0;

      (*result)().val = val1;
      (*result)().type = XGL_NU_STITCH_C;;

      result->goto_next();
      out_ix++;
      
      // Ignore all points before the first C (val1)

      while (not_over && (XGL_IS_LESSER_EQUAL (val, val1))) {
	 not_over = sticky->get_next_u (val);
      }

      // Get all interior points between val1 and val2
      while (not_over && (XGL_IS_LESSER (val, val2))) {
	 (*result)().val = val;
	 (*result)().type = XGL_NU_STITCH_A;

	 result->goto_next();
	 out_ix++;
	 sticky->get_next_u (val);
      }
      (*result)().val = val2;
      (*result)().type = XGL_NU_STITCH_C;;

      result->goto_next();
      out_ix++;
   }

   result->set_dim (out_ix);

}

void
XglNuStitch::build_vert_stitching (XglNuStitchVertArr *qpts,
                              Xgl_nu_patch_tp border_tp,
			      XglNuStickyLines *sticky,
			      int nsteps,
			      XglNuStitchVertArr *result)
{
   if (border_tp == XGL_NU_EMPTY) {
      result->reset ();
      return;
   }
      
   float step = 1.0 / nsteps;
   sticky->init_v (0.0, 1.0, step);

   // The Q points in the qpts array are added twice as the beg and end of
   // a region. Set the maximum dimension of the result to reflect this
   result->set_dim (sticky->inq_total_num_v() + 2 * qpts->inq_dim());
   
   qpts->init_v (sticky, step);
   int out_ix = 0;

   // Index of the points in the qpts array
   int old_ind = -1;
   
   float val = 0.0;
   Xgl_boolean is_over = qpts->get_next_v (sticky, val);
   result->goto_first();

   while (! is_over) {

      (*result)().val = val;
      
      // When the type of the current qpts array point is C, the previous
      // also must've been C, because the region between 2 C's is
      // trimmed away.  Set the types of the current and the previous
      // stitch array points accordingly
      
      int new_ind = qpts->inq_index();
      if (((*qpts)(new_ind).type == XGL_NU_STITCH_C) && (old_ind != new_ind)) {

	 old_ind = new_ind;
	 (*result)().type = XGL_NU_STITCH_C;
	 
	 if ((new_ind > 0) && (new_ind < (qpts->inq_dim() - 1))) {

	    result->goto_prev();
	    (*result)().type = XGL_NU_STITCH_C;
	    result->goto_next();
	 }
      }
      else
	 (*result)().type = XGL_NU_STITCH_A;

      result->goto_next();
      out_ix++;
      is_over = qpts->get_next_v (sticky, val);
   }

   result->set_dim (out_ix);
   
   // Set the last point type as C
   result->goto_last();
   (*result)().type = XGL_NU_STITCH_C;

}


//
// Create the stitching strip from the two arrays of points.
// Only the points that are between the pairs of C points in both arrays
// will be merged.
//
void
XglNuStitchArr::create_subdiv (XglNuStitchArr *first, XglNuStitchArr *second)
{
    set_dim (first->inq_dim() + second->inq_dim());
    exists = TRUE;

    int out_ix = 0;
    int first_ix = 0, second_ix = 0;

    goto_first();
    first->goto_first();
    second->goto_first();

    Xgl_boolean a_firstC = FALSE, b_firstC = FALSE;     // is this point after
                                              // the first C in pair?
    float a_firstC_val = 1.0;                 // Value of the first C in pair
    float b_firstC_val = 1.0;
    Xgl_boolean a_typeC, b_typeC;                 // is this point of type C?
    Xgl_boolean a_inc = TRUE, b_inc = TRUE;         // Has an array been incremented?

    // Merge the two stitch arrays.  Only the points that are between
    // pairs of XGL_NU_STITCH_C points are to be merged.  

    while ((first_ix < first->inq_dim()) && (second_ix < second->inq_dim())) {

	if (a_inc) {
	   if ((*first)().type == XGL_NU_STITCH_C) { 
	      a_firstC = ! a_firstC;
	      if (a_firstC)
		 a_firstC_val = (*first)().val;
	      a_typeC = TRUE;
	   }
	   else
	      a_typeC = FALSE;
	}
	   
	if (b_inc) {
	   if ((*second)().type == XGL_NU_STITCH_C)  {
	      b_firstC = ! b_firstC;
	      if (b_firstC)
		 b_firstC_val = (*second)().val;
	      b_typeC = TRUE;
	   }
	   else
	      b_typeC = FALSE;
	}
	   
	// XglNuPoint is added to the resulting strip only if:
	// 1. It is after the first C (?_firstC == TRUE) or it is
	//    type C itself (?_typeC == TRUE)  AND
	// 2. Its value is greater than the firstC value of the other array

	float a_val = (*first)().val;
	float b_val = (*second)().val;
	Xgl_boolean do_add = ((a_firstC || a_typeC) && (b_firstC || b_typeC) &&
			  XGL_IS_GREATER_EQUAL (a_val, b_firstC_val) &&
			  XGL_IS_GREATER_EQUAL (b_val, a_firstC_val));
	
	if (XGL_IS_EQUAL (a_val, b_val)) {
	    if (do_add) {
	       (*this)().val = a_val;
	       (*this)().type = XGL_NU_STITCH_C;
	    }
	    first->goto_next();
	    first_ix++;
	    second->goto_next();
	    second_ix++;
	    a_inc = b_inc = TRUE;
	}
	else if (XGL_IS_LESSER (a_val, b_val)) {
	    if (do_add) {
	       (*this)().val = a_val;
	       if (a_typeC)
		  (*this)().type = XGL_NU_STITCH_C;
	       else
		  (*this)().type = XGL_NU_STITCH_A;
	    }
	    first->goto_next();
	    first_ix++;
	    a_inc = TRUE;
	    b_inc = FALSE;
	}
	else {		// b_val < a_val
	    if (do_add) {
	       (*this)().val = b_val;
	       if (b_typeC)
		  (*this)().type = XGL_NU_STITCH_C;
	       else
		  (*this)().type = XGL_NU_STITCH_B;
	    }
	    second->goto_next();
	    second_ix++;
	    a_inc = FALSE;
	    b_inc = TRUE;
	}
	if (do_add) {
	   out_ix++;
	   this->goto_next();
	}

    }
    set_dim (out_ix);

    // Sanity check
    if (out_ix == 0)
       set_exists (FALSE);
}


//
// Create stitching strips on the outside of the subdivided
// patches
//
Xgl_boolean
XglNuStitch::create_left_subdiv (XglNuPatch *curr, XglNuPatch *neighbor)
{
    XglNuStitchVertArr other_stitching_pts;
    XglNuStitchVertArr *qpts;
    XglNuStitch *stitch;
    
    Xgl_boolean curr_subdiv = curr->subpatches->is_subdiv();
    Xgl_boolean neigh_subdiv = neighbor->subpatches->is_subdiv();

    // Don't do anything unless one of the patches is subdivided
    if (!curr_subdiv && !neigh_subdiv)
	return FALSE;

    if (curr_subdiv && neigh_subdiv) {
	left_stitching_strip.create_subdiv 
	 ((XglNuStitchArr *) &left_stitching_pts,
	  (XglNuStitchArr *) &neighbor->param->inq_stitch()->right_stitching_pts);
    }

    else if (curr_subdiv) {
	stitch = neighbor->param->inq_stitch();
	if (neighbor->inq_type() == XGL_NU_TRIMMED) {
	   
	   qpts = stitch->inq_right_pts();
	   stitch->build_vert_stitching (qpts,
					 neighbor->param->inq_border_type(XGL_NU_RIGHT),
					 neighbor->param->inq_sticky(),
					 neighbor->param->inq_v_nsteps(),
					 &other_stitching_pts);
	}
	else // XGL_NU_COMPLETE
	   stitch->create_vert_unif_pts (neighbor->param->inq_v_nsteps(),
					 neighbor->param->inq_sticky(),
					 &other_stitching_pts);
					 
	left_stitching_strip.create_subdiv
	    ((XglNuStitchArr *) &left_stitching_pts, &other_stitching_pts);
		     
    }

    else {
	stitch = curr->param->inq_stitch();
	if (curr->inq_type() == XGL_NU_TRIMMED) {
	   
	   qpts = stitch->inq_left_pts();
	   stitch->build_vert_stitching (qpts,
					 curr->param->inq_border_type(XGL_NU_LEFT),
					 curr->param->inq_sticky(),
					 curr->param->inq_v_nsteps(),
					 &other_stitching_pts);
	}
	else // XGL_NU_COMPLETE
	   stitch->create_vert_unif_pts (curr->param->inq_v_nsteps(),
					 curr->param->inq_sticky(),
					 &other_stitching_pts);

	left_stitching_strip.create_subdiv
	 (&other_stitching_pts,
	  (XglNuStitchArr *) &neighbor->param->inq_stitch()->right_stitching_pts);
    }

    return TRUE;
}


Xgl_boolean
XglNuStitch::create_bottom_subdiv (XglNuPatch *curr, XglNuPatch *neighbor)
{
    XglNuStitchHoriArr other_stitching_pts;
    XglNuStitchHoriArr *qpts;
    XglNuStitch *stitch;
    
    Xgl_boolean curr_subdiv = curr->subpatches->is_subdiv();
    Xgl_boolean neigh_subdiv = neighbor->subpatches->is_subdiv();

    // Don't do anything unless one of the patches is subdivided
    if (!curr_subdiv && !neigh_subdiv)
	return FALSE;

    if (curr_subdiv && neigh_subdiv) {
	bottom_stitching_strip.create_subdiv 
	    ((XglNuStitchArr *) &neighbor->param->inq_stitch()->top_stitching_pts,
	     (XglNuStitchArr *) &bottom_stitching_pts);
    }

    else if (curr_subdiv) {
	stitch = neighbor->param->inq_stitch();
	if (neighbor->inq_type() == XGL_NU_TRIMMED) {
	   
	   // Get the top Q points
	   qpts = stitch->inq_top_pts();
	   Xgl_nu_patch_tp border_tp;
	   neighbor->trim->compile_hori_stitching (XGL_NU_TOP, border_tp, *qpts);

	   neighbor->param->inq_stitch()->build_hori_stitching (qpts,
               border_tp,
	       neighbor->param->inq_sticky(), neighbor->param->inq_u_nsteps(),
	       &other_stitching_pts);
	}
	else // XGL_NU_COMPLETE
	   stitch->create_hori_unif_pts (neighbor->param->inq_u_nsteps(),
					 neighbor->param->inq_sticky(),
					 &other_stitching_pts);
	   
	bottom_stitching_strip.create_subdiv
	    (&other_stitching_pts, (XglNuStitchArr *) &bottom_stitching_pts);
    }

    else {
	if (curr->inq_type() == XGL_NU_TRIMMED) {
	   
	   stitch = curr->param->inq_stitch();
	   qpts = stitch->inq_bottom_pts();
	   stitch->build_hori_stitching (qpts,
					 curr->param->inq_border_type(XGL_NU_BOTTOM),
					 curr->param->inq_sticky(),
					 curr->param->inq_u_nsteps(),
					 &other_stitching_pts);
	}
	else // XGL_NU_COMPLETE
	   stitch->create_hori_unif_pts (curr->param->inq_u_nsteps(),
					 curr->param->inq_sticky(),
					 &other_stitching_pts);
	   
	bottom_stitching_strip.create_subdiv
	 ((XglNuStitchArr *) &neighbor->param->inq_stitch()->top_stitching_pts,
	  &other_stitching_pts);
    }

    return TRUE;
}
