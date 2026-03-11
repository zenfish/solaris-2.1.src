

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVRow.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVRow.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Mar 12 14:02:12 1992 by Srikanth Subramaniam
 * Last Modified: Thu Apr  2 11:54:10 1992 by Srikanth Subramaniam
 *
 * Implementation of NuTVRow
 *
 ************************************************************************/

// includes
#include "NuTVRow.h"
#include "NuWireFrame.h"
#include "NuBasisBiPSym.h"
#include "NuBasisUniSym.h"
#include "NuSurfPrim.h"





// 
// Constructors
// 

XglNuTVRow::XglNuTVRow ()
   : is_sticky_flag (FALSE), edge_flag (XGL_NU_EDGE_INTERNAL),
     reuse_flag (FALSE), new_patch_flag (TRUE),
     can_reuse_iso_basis (FALSE), can_reuse_iso_derivs (FALSE),
     old_start (-1), old_end (-1)
{
}

XglNuTVRow::~XglNuTVRow ()
{
}

// 
// Set flags RowEnds, given whether left and right trim sides are borders
// 

void
XglNuTVRow::set_ends (Xgl_boolean left_is_border,
			    Xgl_boolean right_is_border)
{
   left_end.is_border = left_is_border;
   left_end.do_eval = ! left_is_border;

   right_end.is_border = right_is_border;
   right_end.do_eval = ! right_is_border;
}



// 
// Check if V line hasn't changed. Then grid points can be reused.
// This is used for sharing points between Vregions
//

Xgl_boolean 
XglNuTVRow::set_reuse (Xgl_boolean do_check, float new_v_line)
{
   if (! do_check)
      reuse_flag = FALSE;
   
   else if (new_patch_flag) {
      new_patch_flag = FALSE;
      reuse_flag = FALSE;
   }
   
   else if (XGL_IS_EQUAL (new_v_line, iso_val)) {

      old_start = start;
      old_end = end;

      reuse_flag = TRUE;
   }

   else 
       reuse_flag = FALSE;

   
   return reuse_flag;

}




       
// 
// Evaluate points in a row.
// Compute equation of curve. Evaluate points on the grid for the
// given range. Then compute the trim intersection points
//

void
XglNuTVRow::eval_pow (XglNuBasisBiPSym& pow_basis)
{

   // Don't even evaluate iso-curve if no points have to be evaluated
   if (start > end)
       if (! left_end.do_eval && ! right_end.do_eval) {
          can_reuse_iso_basis = FALSE;
	  return;
       }
   
   // Evaluate iso-curve if needed
   if ((! reuse_flag) ||
       (reuse_flag && ! can_reuse_iso_basis)) {
      pow_basis.eval_v (iso_val, *iso_pow_basis);
      can_reuse_iso_basis = TRUE;
   }

   
   // No reuse. Evaluate all iso-points - fall back to base class
   if (! reuse_flag)
       XglNuOutPtRow::eval_row ();

   
   // Reuse from previous Vregion.
   // Evaluate only iso-points that were not evaluated last time
   else {
      XglNuOutPtRow::eval_range (start, old_start-1);
      XglNuOutPtRow::eval_range (old_end+1, end);
   }


   // Evaluate end points (intersections with trim curves)
      
   if (left_end.do_eval)
       XglNuOutPtRow::eval_point (left_end.pt);
   if (right_end.do_eval)
       XglNuOutPtRow::eval_point (right_end.pt);
   
}





// 
// Given the bivariate derivative bases, compute normals for the row.
// First compute derivative equations of row. Compute normals for grid 
// points in row, by evaluating derivative curves, and taking the cross
// product. Also compute normals for tirm intersection points
//

void
XglNuTVRow::compute_normals_pow (XglNuBasisBiPSym& deriv_u_pow,
				 XglNuBasisBiPSym& deriv_v_pow)
{

   // Don't even evaluate iso-curves if no points have to be evaluated
   if (start > end)
       if (! left_end.do_eval && ! right_end.do_eval) {
          can_reuse_iso_derivs = FALSE;
	  return;
       }

   
   // Evaluate iso-curves if needed
   if ((! reuse_flag) ||
       (reuse_flag && ! can_reuse_iso_derivs)) {

      deriv_u_pow.eval_v (iso_val, *iso_pow_deriv_u);
      deriv_v_pow.eval_v (iso_val, *iso_pow_deriv_v);
      can_reuse_iso_derivs = TRUE;
   }

   
   // No reuse. Compute normals for all iso-points
   if (! reuse_flag)
       XglNuOutPtRow::compute_normals_row ();
   
   // Reuse from previous Vregion.
   // Evaluate only iso-points that were not evaluated last time
   else {
      XglNuOutPtRow::compute_normals_range (start, old_start-1);
      XglNuOutPtRow::compute_normals_range (old_end+1, end);
   }

  
   // Compute normals for end-points
   
   if (left_end.do_eval)
       XglNuOutPtRow::compute_normal_point (left_end.pt);
   if (right_end.do_eval)
       XglNuOutPtRow::compute_normal_point (right_end.pt);
      
}



// 
// Set normals to a pre-computed one. Set it for the grid points and
// the row ends
//

void
XglNuTVRow::set_normals (XglNuSurfPrim *surf_prim)
{
   
   // No reuse. Set normals for all iso-points

   if (! reuse_flag) {

      FOR_ARRAY_RANGE (THIS, start, end)
	  surf_prim->set_normal (THIS());
      END_FOR_ARRAY

   }
   
   // Reuse from previous Vregion.
   // Set normals for necessary points only.
   
   else { // if (reuse_flag)

      if (start < old_start) {
	 FOR_ARRAY_RANGE (THIS, start, old_start-1)
	  surf_prim->set_normal (THIS());
	 END_FOR_ARRAY
      }

      if (end > old_end) {
	 FOR_ARRAY_RANGE (THIS, old_end+1, end)
	     surf_prim->set_normal (THIS());
	 END_FOR_ARRAY
      }
	  
   } // if reuse_flag


   // Set normals of end-points
   
   if (left_end.do_eval)
       surf_prim->set_normal (left_end.pt);
   if (right_end.do_eval)
       surf_prim->set_normal (right_end.pt);
}





// 
// Given a U value of an intersection point, find which cell it is in.
// If there are sticky lines, start with an initial guess and increment
// till you hit the right cell
//

static inline int
XGL_NU_GET_XSECT_CELL (float xsect_x, float step)
{
   
   int xsect_cell = int ((xsect_x - XGL_NU_EPSILON_X_2) / step);
   return (xsect_cell < 0) ? 0 : xsect_cell;
}

int
XglNuTVRow::find_cell (float u)
{
   int cell = XGL_NU_GET_XSECT_CELL (u, step);

   while (XGL_IS_GREATER (u, THIS(cell+1).inq_u()))
       cell++;

   return cell;
}


int
XglNuTVRow::find_cell (XglNuRowEnd& row_end)
{
   row_end.cell = find_cell (row_end.pt.inq_u());
   return row_end.cell;
}


	  
			      
// 
// Send a sticky line
// 

void
XglNuTVRow::send_wireframe_row ()
{

   WIREFRAME->init (end - start + 1 +
		    !left_end.is_border + !right_end.is_border);
   
   if (! left_end.is_border) 
       WIREFRAME->send (left_end.pt);

   FOR_ARRAY_RANGE (THIS, start, end)
       WIREFRAME->send (THIS());
   END_FOR_ARRAY

   if (! right_end.is_border)
       WIREFRAME->send (right_end.pt);
   
} // send_wireframe_row



//
// Send wireframe columns
//

void
XglNuTVRow::send_wireframe_col (XglNuOutPtRow *other)
{
   XglNuTVRow *other_row = (XglNuTVRow *)other;
   
   XglNuOutPtRow::send_wireframe_col_range (other,
					  XGL_MIN (start, other_row->start),
					  XGL_MAX (end, other_row->end));
}


