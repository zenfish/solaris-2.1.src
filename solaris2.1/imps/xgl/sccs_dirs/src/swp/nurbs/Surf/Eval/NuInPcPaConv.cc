/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuInPcPaConv.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuInPcPaConv.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 17:30:35 1992 by Srikanth Subramaniam
 * Last Modified: Mon May 11 16:30:23 1992 by Srikanth Subramaniam
 *
 * Xgl_nu_basis_conv from B-spline to Bezier pieces
 *
 ************************************************************************/

// includes

#include "NuInPcPatch.h"
#include "NuPatchArr.h"
#include "NuKnotArr.h"
#include "NuBasisBiBez.h"
#include "NuPcSpan.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"


//
// To split a B-spline surface into Bezier pieces
//
// Given the deBoor control points and the knot sequences (in the form of
// breakpoints and thier multiplicities), we need to find the Bezier
// control points for the individual Bezier pieces.
//
// Xgl_nu_knot insertion is used to find the Bezier control points, given the
// deBoor points of a single curve. 
// At each internal breakpoint, insert knots until
// the multiplicity is (order-1). Inserting at one breakpoint yields the
// control points for one Bezier piece in one direction. 
// After that, the breakpoint is considered to be the first one for the 
// next iteration of the algorithm which implies that the generated 
// Bezier junction point is treated as the new first deBoor point. 
// The process is repeated until the last
// breakpoint is reached. The algorithm takes advantage of the breakpoints
// which already have high multiplicities.
//
// First, knot insertion is used to find the rows of Bezier points for the 
// deBoor points in the V direction. Then each column in the U direction is
// taken, and the actual Bezier points are computed, again using knot
// insertion.
// 
// Useful reference figure: Salim Abi-Ezzi's thesis. Pg 126, Fig 9.1
//



void
XglNuInPcPatch::convert_to_pieces (XglNuPatchArr *patches)
{

   // Temporary array for holding results of knot insertion in one direction
   // The temporary array holds, for each U column of deBoor pts,
   // the Bezier control pts for each V "span"

   STATIC_ARRAY (XglNuPointArr, deb_temp);
   
#define DEB_TEMP(i,j,k) 	deb_temp ( (i), (j) * v_order + (k) )

   deboor->set_pt_dim_rat();
   deb_temp.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(),
		     deboor->inq_dim_i(), (*patches).inq_dim_j() * v_order );


   // For each U column of deBoor points, compute the intermediate "Bezier"
   // points. Store this intermediate set of points in a temporary array

   get_v_pieces (deb_temp, patches);

   
   // For each V row in this intermediate set of "deBoor" points,
   // apply knot insertion to get the actual Bezier points of the pieces

   get_u_pieces (deb_temp, patches);

}



#define PATCHES(i,j) (*(*patches)(i,j).ctrl->ctrl_compile)



//
// Given a grid of deBoor points, apply knot insertion at each
// internal knot in each V row. This yields a set of "Bezier"
// control points which is stored in a temporary array
//
// This function is called by convert_to_pieces ()
//

void
XglNuInPcPatch::get_v_pieces (XglNuPointArr& deb_temp, XglNuPatchArr *patches)
{
 
   // Xgl_nu_knot insertion:
   // In each iteration, knots are inserted at one breakpoint. This yields
   // one set of Bezier control points. The iteration also yields the first
   // few deBoor points for the next iteration. Hence we maintain two
   // Bezier arrays, bez1 and bez2. We pass the first (order) deBoor points 
   // bez1. The knot insertion puts the Bezier control points in bez1, and
   // in bez2, the first (order-mult) deBoor points for the next iteration.

   STATIC_ARRAY (XglNuPointArr, bezstat1);
   STATIC_ARRAY (XglNuPointArr, bezstat2);
   
   bezstat1.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(), v_order);
   bezstat2.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(), v_order);

   XglNuPointArr *bez1 = &bezstat1;
   XglNuPointArr *bez2 = &bezstat2;
   XglNuPointArr *temp;
   int j, l, mult, knot_ix, deb_ix;

   
   // Do Xgl_nu_knot insertion for each U row of deBoor pts
   
   for ( int i = 0; i < deboor->inq_dim_i(); i++ ) {
   

   if ((mult = (*v_knots)(0).mult) >= (v_order - 1)) {
       knot_ix = mult;

       // Copy the first (order) deBoor points
       deb_ix = mult - v_order + 1;
       for (l=0; l < v_order; l++ )
	  (*bez1)(l) = (*deboor)(i,deb_ix++);
   }
   else {

       // If the first knot has multiplicity less than
       // of (v_order-1), insert extra knots at the endpoint

       // Select the proper last Bezier point 
       for (l=0; l < v_order; l++ ) {
	  j = v_fkstart + l - (v_order - 1);
	  if (j < 0) j = 0;
	  (*bez1)(l) = (*deboor)(i,j);
       }

       // fkstart is the index of the knot to insert in the flat array
       mult = (*v_knots)(v_kstart-1).mult;
       XglNuPcSpan::insert_knot ( v_fkstart, *v_fknots, mult, v_order,
			       *bez1, *bez2, TRUE);

       // now bez2 contains the first (order) deBoor points with
       // the first knot mult = order - 1
       temp = bez1; bez1 = bez2; bez2 = temp;

       for (deb_ix = v_order - mult; deb_ix < v_order; deb_ix++)
	    (*bez1)(deb_ix) = (*deboor)(i,deb_ix);

       knot_ix = v_fkstart + mult;
   }


   // Now insert in each of the internal breakpoints

   for ( j = v_kstart; j <= v_kend; j++ ) {

      mult = (*v_knots)(j).mult;

      XglNuPcSpan::insert_knot ( knot_ix, *v_fknots, mult, v_order,
			      *bez1, *bez2, FALSE );


      // Collect the Bezier control points of the piece in the temp array

      for ( int pj = 0; pj < v_order; pj++ )
	 DEB_TEMP (i, j-v_kstart, pj ) = (*bez1) (pj);
      
      
      // The insertion also yields the first (order-mult) deBoor 
      // points for the next iteration. Hence exchange the two arrays

      temp = bez1; bez1 = bez2; bez2 = temp;
      

      // Check if knot mult > order

      if (mult >= v_order) {
	  deb_ix += (mult - v_order);
	  pj = 0;

	  // Set the V disjoint flag in the row of patches
	  // It is enough to do it only once (there is only 1 V knot vector)
	  if (i == 0) {
	     for (int ii = 0; ii < patches->inq_dim_i(); ii++)
		 PATCHES(ii,j-v_kstart).set_disjoint_v ();
	  }
      }
      else
	  pj = v_order - mult;

      // Copy rest of points from main deBoor array. We now have the 
      // (order) deBoor points for the next iteration

      for ( ; pj < v_order; pj++ )
	 (*bez1)(pj) = (*deboor)(i,deb_ix++);
      
      knot_ix += mult;

   
   } // for every internal knot

   // Last Bezier piece: collect if the last knot mult = order-1
   // Otherwise, do one more iteration

   if ((*v_knots)(v_kend+1).mult < v_order - 1) {
       mult = (*v_knots)(v_kend+1).mult;
       XglNuPcSpan::insert_knot (knot_ix, *v_fknots, mult, v_order, *bez1,
			       *bez2, FALSE);
   }
   for ( int pj = 0; pj < v_order; pj++ )
      DEB_TEMP (i, v_kend - v_kstart + 1, pj ) = (*bez1) (pj);

   
   } // for i, every row of deBoor points


} // get_v_pieces






//
// This is the second stage of the process of extracting
// Bezier control points for a B-spline surface. Rows of "Bezier"
// control points have been created for the each row of deBoor
// points. THis function takes each column of these intermediate
// points and interprets it as a B-spline polygon on which knot
// insertion is applied to get the actual Bezier points.
//

void
XglNuInPcPatch::get_u_pieces (XglNuPointArr& deb_temp, XglNuPatchArr *patches)
{

   // Xgl_nu_knot insertion:
   // In each iteration, knots are inserted at one breakpoint. This yields
   // one set of Bezier control points. The iteration also yields the first
   // few deBoor points for the next iteration. Hence we maintain two
   // Bezier arrays, bez1 and bez2. We pass the first (order) deBoor points 
   // bez1. The knot insertion puts the Bezier control points in bez1, and
   // in bez2, the first (order-mult) deBoor points for the next iteration.

   STATIC_ARRAY (XglNuPointArr, bezstat1);
   STATIC_ARRAY (XglNuPointArr, bezstat2);
   
   bezstat1.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(), u_order);
   bezstat2.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(), u_order);

   XglNuPointArr *bez1 = &bezstat1;
   XglNuPointArr *bez2 = &bezstat2;
   XglNuPointArr *temp;
   int i, l, mult, deb_ix, knot_ix;


   // DO Xgl_nu_knot insertion for every set of span "pieces" in V, 
   // and every column of the pieces.

   for ( int j = 0;
	 j < patches->inq_dim_j(); j++ ) { // for the j'th piece in V
   
   for ( int pj = 0; pj < v_order; pj++ ) { // for the pj'th column in piece j


   // In each iteration, knots are inserted at one breakpoint. This yields
   // one set of Bezier control points. The iteration also yields the first
   // few deBoor points for the next iteration. Hence we maintain two
   // Bezier arrays, bez1 and bez2. We pass the first (order) deBoor points 
   // bez1. The knot insertion puts the Bezier control points in bez1, and
   // in bez2, the first (order-mult) deBoor points for the next iteration.

   if ((mult = (*u_knots)(0).mult) >= (u_order - 1)) {
       knot_ix = mult;

       // Copy the first (order) deBoor points
       deb_ix = mult - u_order + 1;
       for (l = 0; l < u_order; l++ ) 
	  (*bez1)(l) = DEB_TEMP (deb_ix++, j, pj);
   }
   else {

       // Select the proper last Bezier point 
       for (l=0; l < u_order; l++ ) {
	  i = u_fkstart + l - (u_order - 1);
	  if (i < 0) i = 0;
	  (*bez1)(l) = DEB_TEMP (i, j, pj);
       }

       // fkstart is the index of the knot to insert in the flat array
       mult = (*u_knots)(u_kstart-1).mult;
       XglNuPcSpan::insert_knot (u_fkstart, *u_fknots, mult,
			       u_order, *bez1, *bez2, TRUE);

       // now bez2 contains the first (order) deBoor points with
       // the first knot mult = order - 1
       temp = bez1; bez1 = bez2; bez2 = temp;

       for (deb_ix = u_order - mult; deb_ix < u_order; deb_ix++)
	    (*bez1)(deb_ix) = DEB_TEMP (deb_ix, j, pj);

       knot_ix = u_fkstart + mult;
   }
   

   // Insert in each of the internal breakpoints

   for ( i = u_kstart; i <= u_kend; i++ ) {

      mult = (*u_knots)(i).mult;

      XglNuPcSpan::insert_knot (knot_ix, *u_fknots, mult,
			      u_order, *bez1, *bez2, FALSE );


      // Collect one column of Bezier control points of a single piece

      for ( int pi = 0; pi < u_order; pi++ )
         PATCHES(i-u_kstart,j).set_point ( pi, pj, (*bez1)(pi) );  

      
      // The insertion also yields the first (order-mult) deBoor 
      // points for the next iteration. Hence exchange the two arrays

      temp = bez1; bez1 = bez2; bez2 = temp;

      // Check if knot mult > order

      if (mult >= u_order) {
	  deb_ix += (mult - u_order);
	  pi = 0;
	  
	  // Set the U disjoint flag in the column of patches
	  // It is enough to do it only once (there is only 1 U knot vector)
	  if ((j == 0) && (pj == 0)) {
	     for (int jj = 0; jj < patches->inq_dim_j(); jj++)
		 PATCHES(i-u_kstart,jj).set_disjoint_u ();
	  }
      }
      else
	  pi = u_order - mult;
      

      // Copy rest of points from main deBoor array. We now have the 
      // (order) deBoor points for the next iteration

      for ( ; pi < u_order; pi++ )
	 (*bez1)(pi) = DEB_TEMP ( deb_ix++, j, pj );
      
      knot_ix += mult;

   
   } // for every internal knot


   // Last Bezier piece: collect if the last knot mult = order-1
   // Otherwise, do one more iteration


   if ((*u_knots)(u_kend+1).mult < u_order - 1) {
       mult = (*u_knots)(u_kend+1).mult;
       XglNuPcSpan::insert_knot (knot_ix, *u_fknots, mult, u_order,
			       *bez1, *bez2, FALSE);
   }
   for (i = 0; i < u_order; i++ )
      PATCHES(u_kend-u_kstart+1,j).set_point ( i, pj, (*bez1)(i) );  

   
   } // for pj, every column in piece j in V

   } // for j, every piece in V



} // get_u_pieces
   























