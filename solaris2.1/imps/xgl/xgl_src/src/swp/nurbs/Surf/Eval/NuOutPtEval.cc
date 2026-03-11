/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuOutPtEval.cc	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuOutPtEval.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 17 17:41:57 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 31 10:01:10 1992 by Srikanth Subramaniam
 *
 * Evaluation routines for XglNuOutPtArr, Row and Col.
 *
 ************************************************************************/

// includes
#include "NuOutPtArr.h"
#include "NuBasisBiBez.h"
#include "NuBasisBiPSym.h"
#include "NuBasisUniBez.h"
#include "NuBasisUniSym.h"
#include "NuSurfPrim.h"



// 
// Constructors
// 

XglNuOutPtArr::~XglNuOutPtArr ()
{
}

XglNuOutPtRowCol::XglNuOutPtRowCol ()
   : start (-1), end (-1), mid (-1), dim_is_odd (FALSE),
     step (0.), iso_val (0.),
     has_sticky (FALSE)
{
   set_dim (XGL_NU_MAX_OP_ARRAY_DIM);

   iso_pow_basis = new XglNuBasisUniSym;
   iso_pow_deriv_u = new XglNuBasisUniSym;
   iso_pow_deriv_v = new XglNuBasisUniSym;
}

XglNuOutPtRowCol::~XglNuOutPtRowCol ()
{
   DELETE (iso_pow_basis);
   DELETE (iso_pow_deriv_u);
   DELETE (iso_pow_deriv_v);
}

XglNuOutPtRow::~XglNuOutPtRow()
{
}

XglNuOutPtCol::~XglNuOutPtCol()
{
}



// 
// Power basis computations
// 



// 
// Evaluate object space points for column. Easy.
// 

void
XglNuOutPtCol::eval_pow (XglNuBasisBiPSym& pow_basis)
{
   if (start > end)
       return;
   
   pow_basis.eval_u (iso_val-.5, *iso_pow_basis);

   FOR_ARRAY_RANGE (THIS, start, end)
       iso_pow_basis->eval (THIS().inq_v(), THIS().tess_pt);
   END_FOR_ARRAY

}


// 
// Evaluate object space points for row. Very tricky.
// 

void
XglNuOutPtRow::eval_pow (XglNuBasisBiPSym& pow_basis)
{
   
   // compute the iso-curve
   pow_basis.eval_v (iso_val, *iso_pow_basis);

   // Compute row points
   eval_row();
}

void
XglNuOutPtRow::eval_row ()
{
   
   // Evaluate as ordinary power basis if there are sticky lines
   // or the entire range lies on one side of the mid-point

   if (has_sticky || start > mid || end < mid) {
       eval_range (start, end);
       return;
    }


   // Evaluate mid-point. Initialize counters going from the mid-point
   // going in opp. directions
   
   int sym_left, sym_right;
   float u;
   
   if (dim_is_odd) {
      iso_pow_basis->sym_eval_midpoint (THIS(mid).tess_pt);
      sym_left = mid-1;
      sym_right = mid+1;
      u = step;
   }
   else { // dim_is_even
      sym_left = mid-1;
      sym_right = mid;
      u = step * .5;
   }


   // March away from the mid-point, evaluating symmetric points.
   // Stop when one of the counters reaches a row limit.
   // Evaluate rest of points on other side ordinarily
   
   while (1) {

      if (sym_left < start) {
	 eval_range (sym_right, end);
	 return;
      }
      else if (sym_right > end) {
	 eval_range (start, sym_left);
	 return;
      }
      else {

	 iso_pow_basis->sym_eval (u, THIS(sym_right).tess_pt,
				     THIS(sym_left).tess_pt);
	 sym_left--;
	 sym_right++;
	 u += step;
      }
	  
   } // while processing symmetric points in a row

   
} // eval_row



// 
// Given that the iso-curve has been evaluated, use it to evaluate
// a range of points without using symm. property.
// ie: offset by -.5 and eval
//


void
XglNuOutPtRow::eval_point (XglNuOutPoint& out_pt)
{
   iso_pow_basis->eval (out_pt.inq_u() - .5, out_pt.tess_pt);
}

void
XglNuOutPtRow::eval_range (int range_start, int range_end)
{

   if (range_start > range_end)
       return;
   
   FOR_ARRAY_RANGE (THIS, range_start, range_end)
       iso_pow_basis->eval (THIS().inq_u() - .5, THIS().tess_pt);
   END_FOR_ARRAY
}   




			   

// 
// Compute normals for all points in a column. Easy.
// 

void
XglNuOutPtCol::compute_normals_pow (XglNuBasisBiPSym& deriv_u_pow,
				    XglNuBasisBiPSym& deriv_v_pow)
{

   if (start > end)
       return;
   
   deriv_u_pow.eval_u (iso_val-.5, *iso_pow_deriv_u);
   deriv_v_pow.eval_u (iso_val-.5, *iso_pow_deriv_v);

   FOR_ARRAY_RANGE (THIS, start, end) {

      Xgl_pt_f3d du_pt, dv_pt;
      iso_pow_deriv_u->eval (THIS().inq_v(), du_pt);
      iso_pow_deriv_v->eval (THIS().inq_v(), dv_pt);
      THIS().compute_normal (du_pt, dv_pt);

   } END_FOR_ARRAY

}




// 
// Compute normals for row. Very tricky.
// 

void
XglNuOutPtRow::compute_normals_pow (XglNuBasisBiPSym& deriv_u_pow,
				    XglNuBasisBiPSym& deriv_v_pow)
{

   // Compute the iso-curves for derivative surface at iso-value of row
   deriv_u_pow.eval_v (iso_val, *iso_pow_deriv_u);
   deriv_v_pow.eval_v (iso_val, *iso_pow_deriv_v);


   // Compute normals for row points using iso-curves
   compute_normals_row ();
}


void
XglNuOutPtRow::compute_normals_row ()
{
   
   // Evaluate as ordinary power basis if there are sticky lines
   // or the entire range lies on one side of the mid-point

   if (has_sticky || start > mid || end < mid) {
       compute_normals_range (start, end);
       return;
    }


   // Evaluate mid-point. Initialize counters going from the mid-point
   // going in opp. directions

   Xgl_pt_f3d du_pt, dv_pt;
   int sym_left, sym_right;
   if (dim_is_odd) {
       iso_pow_deriv_u->sym_eval_midpoint (du_pt);
       iso_pow_deriv_v->sym_eval_midpoint (dv_pt);
       THIS(mid).compute_normal (du_pt, dv_pt);
       
       sym_left = mid-1;
    }
   else
       sym_left = mid;

   sym_right = mid+1;


   // March away from the mid-point, evaluating symmetric points.
   // Stop when one of the counters reaches a row limit.
   // Evaluate rest of points on other side ordinarily
   
   float u = step;
   while (1) {

      if (sym_left < start) {
	 compute_normals_range (sym_right, end);
	 return;
      }
      else if (sym_right > end) {
	 compute_normals_range (start, sym_left);
	 return;
      }
      else {

	 Xgl_pt_f3d du_pt_left, du_pt_right, dv_pt_left, dv_pt_right;
	 iso_pow_deriv_u->sym_eval (u, du_pt_right, du_pt_left);
	 iso_pow_deriv_v->sym_eval (u, dv_pt_right, dv_pt_left);

	 THIS(sym_left).compute_normal (du_pt_left, dv_pt_left);
	 THIS(sym_right).compute_normal (du_pt_right, dv_pt_right);
	 
	 sym_left--;
	 sym_right++;

	 u += step;
      }
	  
   } // while processing symmetric points in a row
   
}



// 
// Compute normals for a row for a given range assuming iso-curve has
// been computed. Compute without using symmetry
// property. So offset each u by -.5

void
XglNuOutPtRow::compute_normal_point (XglNuOutPoint& out_pt)
{
   Xgl_pt_f3d du_pt, dv_pt;

   float u = out_pt.inq_u() - .5;
   iso_pow_deriv_u->eval (u, du_pt);
   iso_pow_deriv_v->eval (u, dv_pt);
   out_pt.compute_normal (du_pt, dv_pt);
}


void
XglNuOutPtRow::compute_normals_range (int range_start, int range_end)
{
   if (range_start > range_end)
       return;
   
   FOR_ARRAY_RANGE (THIS, range_start, range_end)
       compute_normal_point (THIS());
   END_FOR_ARRAY

}




// 
// Set normals to a pre-computed one.
// 

void
XglNuOutPtRowCol::set_normals (XglNuSurfPrim *surf_prim)
{
   FOR_ARRAY_RANGE (THIS, start, end)
       surf_prim->set_normal (THIS());
   END_FOR_ARRAY
}




// 
// Bezier basis computations
// 


// 
// Evaluate a row/column given the Bezier basis. If the # points in the row is
// 2,3 or 5, then apply a quick DeCateljau solution, taking advantage of
// the intermediate points generated during the iteration
//


void
XglNuOutPtRow::eval_bez (XglNuBasisBiBez& bez_basis)
{
   STATIC_ARRAY (XglNuBasisUniBez, iso_bez_basis);

   bez_basis.eval_v (iso_val, iso_bez_basis);
   
   if ((i_dim > 5) || (i_dim == 4)) {

      FOR_ARRAY_RANGE (THIS, start, end)
	  iso_bez_basis.eval (THIS().inq_u(), THIS().tess_pt);
      END_FOR_ARRAY
   }
   else 
       quick_decast (iso_bez_basis, i_dim - 1);
}




void
XglNuOutPtCol::eval_bez (XglNuBasisBiBez& bez_basis)
{
   STATIC_ARRAY (XglNuBasisUniBez, iso_bez_basis);
   
   bez_basis.eval_u (iso_val, iso_bez_basis);
   
   if ((i_dim > 5) || (i_dim == 4)) {
      FOR_ARRAY_RANGE (THIS, start, end)
	  iso_bez_basis.eval (THIS().inq_v(), THIS().tess_pt);
      END_FOR_ARRAY
   }
   else
       quick_decast (iso_bez_basis, i_dim - 1);
}




void
XglNuOutPtRow::compute_normals_bez (XglNuBasisBiBez& deriv_u_bez,
				    XglNuBasisBiBez& deriv_v_bez)
{

   STATIC_ARRAY (XglNuBasisUniBez, iso_bez_deriv_u);
   STATIC_ARRAY (XglNuBasisUniBez, iso_bez_deriv_v);

   deriv_u_bez.eval_v (iso_val, iso_bez_deriv_u);
   deriv_v_bez.eval_v (iso_val, iso_bez_deriv_v);

   if ((i_dim > 5) || (i_dim == 4)) {
      
       Xgl_pt_f3d du, dv;
       FOR_ARRAY_RANGE (THIS, start, end) {
	  iso_bez_deriv_u.eval (THIS().inq_u(), du);
	  iso_bez_deriv_v.eval (THIS().inq_u(), dv);
	  THIS().compute_normal (du, dv);
       } END_FOR_ARRAY

   }
   
   else {
       Xgl_pt_f3d du[5], dv[5];
       int numseg = i_dim - 1;

       iso_bez_deriv_u.quick_decast (numseg, du[0], du[numseg],
				 du[numseg / 2], du[1], du[3]);
       iso_bez_deriv_v.quick_decast (numseg, dv[0], dv[numseg],
				 dv[numseg / 2], dv[1], dv[3]);

       FOR_ARRAY_RANGE (THIS, start, end)
	  THIS().compute_normal (du[i], dv[i]);
       END_FOR_ARRAY
   }
}




void
XglNuOutPtCol::compute_normals_bez (XglNuBasisBiBez& deriv_u_bez,
				    XglNuBasisBiBez& deriv_v_bez)
{

   STATIC_ARRAY (XglNuBasisUniBez, iso_bez_deriv_u);
   STATIC_ARRAY (XglNuBasisUniBez, iso_bez_deriv_v);

   deriv_u_bez.eval_u (iso_val, iso_bez_deriv_u);
   deriv_v_bez.eval_u (iso_val, iso_bez_deriv_v);

   if ((i_dim > 5) || (i_dim == 4)) {
      
       static Xgl_pt_f3d du, dv;

       FOR_ARRAY_RANGE (THIS, start, end)
	  iso_bez_deriv_u.eval (THIS().inq_v(), du);
	  iso_bez_deriv_v.eval (THIS().inq_v(), dv);
	  THIS().compute_normal (du, dv);
       END_FOR_ARRAY

   }
   
   else {
      
       static Xgl_pt_f3d du[5], dv[5];
       int numseg = i_dim - 1;

       iso_bez_deriv_u.quick_decast (numseg, du[0], du[numseg],
				 du[numseg / 2], du[1], du[3]);
       iso_bez_deriv_v.quick_decast (numseg, dv[0], dv[numseg],
				 dv[numseg / 2], dv[1], dv[3]);

       FOR_ARRAY_RANGE (THIS, start, end)
	  THIS().compute_normal (du[i], dv[i]);
       END_FOR_ARRAY
   }
   
}




// 
// Given an iso-curve, evaluate a row or column of 2, 3 or 5 points.
// Evaluating a curve at u = .5 using the Decasteljau iterations
// uses some intermediate points, which are normally thrown away. However
// these points actually correspond to u = .25 and u = .75. Hence, in
// iteration, all 5 points can be computed!
//

void
XglNuOutPtRowCol::quick_decast (XglNuBasisUniBez& iso_bez_basis,
				int numsteps)

{
   Xgl_pt_f3d dummy;

   switch (numsteps) {
   case 1:
       iso_bez_basis.quick_decast (numsteps, 
	   THIS(0).tess_pt, THIS(1).tess_pt, dummy, dummy, dummy);
       break;
   case 2:
       iso_bez_basis.quick_decast (numsteps, 
	   THIS(0).tess_pt, THIS(2).tess_pt, THIS(1).tess_pt, 
	   dummy, dummy);
       break;
   case 4:
       iso_bez_basis.quick_decast (numsteps, 
	   THIS(0).tess_pt, THIS(4).tess_pt, THIS(2).tess_pt, 
	   THIS(1).tess_pt, THIS(3).tess_pt);
       break;
   default:
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuOutPtRowCol::quick_decast",
		     "Invalid # steps");
       break;

   } // switch (numsteps);

}



#ifdef XGL_DBG_NURBS

// 
// Printing for debugging
// 

ostream&
operator<< (ostream& os, XglNuOutPtRowCol& arr)
{
   os << "\nDim: " << arr.inq_dim() << "\n"
      << "OutPoints: \n";

   FOR_ARRAY_RANGE (arr, arr.start, arr.end )
       os << "[" << i << "]" << arr();
   END_FOR_ARRAY

   return os;       
}



void
OutPointRowCol_p (XglNuOutPtRowCol& arr)
{
   cout << arr;
}

void OutPointRowCol_pi (XglNuOutPtRowCol& arr, int i)
{
   cout << arr(i);
}

void
OutPointRowCol_pcurr (XglNuOutPtRowCol& arr)
{
   cout << arr();
}

#endif XGL_DGB_NURBS      
