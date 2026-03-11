/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPcSpanConv.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPcSpanConv.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 20:27:56 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 17:19:03 1992 by Srikanth Subramaniam
 *
 * Method for converting from B-spline (defined by deBoor control points
 * and knot vector) to Bezier pieces (each defined by Bezier control points)
 *
 * The insert_knot routine is general, and may be used by the surface code
 * also.
 *
 ************************************************************************/

// includes
#include "NuPcSpan.h"
#include "NuSpan.h"
#include "NuPointArr.h"
#include "NuKnotArr.h"
#include "ArrTp.h"


//
// Function: To split a B-spline curve into Bezier pieces
//
// Given the deBoor control points and the knot sequence (in the form of
// breakpoints and thier multiplicities), we need to find the Bezier
// control points for the individual Bezier pieces.
//
// Xgl_nu_knot insertion is used. At each internal breakpoint, insert knots until
// the multiplicity is (order-1). Inserting at one breakpoint yields the
// control points for one Bezier piece. After that, the breakpoint is
// considered to be the first one for the next iteration of the algorithm
// which implies that the generated Bezier junction point is treated as the
// new first deBoor point. The process is repeated until the last
// breakpoint is reached. The algorithm takes advantage of the breakpoints
// which already have high multiplicities.
//
// Useful reference figure: Salim Abi-Ezzi's thesis. Pg 126, Fig 9.1
//

void
XglNuPcSpan::convert_to_pieces ()
{

   // In each iteration, knots are inserted at one breakpoint. This yields
   // one set of Bezier control points. The iteration also yields the first
   // few deBoor points for the next iteration. Hence we maintain two
   // Bezier arrays, bez1 and bez2. We pass the first (order) deBoor points 
   // bez1. The knot insertion puts the Bezier control points in bez1, and
   // in bez2, the first (order-mult) deBoor points for the next iteration.

   deboor->set_pt_dim_rat();
   
   STATIC_ARRAY (XglNuPointArr, bezstat1);
   STATIC_ARRAY (XglNuPointArr, bezstat2);
   
   bezstat1.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(), order);
   bezstat2.set_dim (deboor->inq_pt_dim(), deboor->inq_rat(), order);

   XglNuPointArr *bez1 = &bezstat1;
   XglNuPointArr *bez2 = &bezstat2;
   XglNuPointArr *temp;
   int i, j, mult, knot_ix, deb_ix;

   // fkstart is the index into the flat knot array of which first
   // knot to insert until of mult = order - 1.
   // kstart and kend are the indices into the unflattenned knot
   // array of the starting and ending interior knots that are
   // inserted.


   if ((mult = (*knots)(kstart-1).mult) >= (order - 1)) {
       deb_ix = fkstart;
       // Adjust for mult > order
       if (mult > order)
	   deb_ix += (mult - order);

       // Copy the first (order) deBoor points
       for (i=0; i < order; i++ )
	  (*bez1)(i) = (*deboor)(deb_ix++);
   }
   else {
       // If the first knot has multiplicity less than
       // of (order-1), insert extra knots at the endpoint

       // Select the proper last Bezier point 
       for (i=0; i < order; i++ ) {
	  deb_ix = fkstart + i - (order - 1);
	  if (deb_ix < 0) deb_ix = 0;
	  (*bez1)(i) = (*deboor)(deb_ix);
       }
       deb_ix++;


       // fkstart is the index of the knot to insert in the flat array
       mult = (*knots)(kstart-1).mult;
       insert_knot ( fkstart, *fknots, mult, order, *bez1, *bez2, TRUE);

       // now bez2 contains the first (order) deBoor points with
       // the first knot mult = order - 1
       temp = bez1; bez1 = bez2; bez2 = temp;

       for (i = order - mult; i < order; i++)
	    (*bez1)(i) = (*deboor)(deb_ix++);

   }
   knot_ix = fkstart + mult;


   // Now insert in each of the internal breakpoints

   for ( i = kstart; i <= kend; i++ ) {

      mult = (*knots)(i).mult;

      insert_knot ( knot_ix, *fknots, mult, order, *bez1, *bez2, FALSE );


      // Collect the Bezier control points of the piece

      pieces[i-kstart]->set_points ( *bez1 ); 

      
      // The insertion also yields the first (order-mult) deBoor 
      // points for the next iteration. Hence exchange the two arrays

      temp = bez1; bez1 = bez2; bez2 = temp;
      

      // Check if knot mult > order.  If so, adjust array pointers

      if (mult >= order) {
	  deb_ix += (mult - order);
	  j = 0;

	  // This segment is disjoint from the next
	  pieces[i-kstart]->set_disjoint ();
      }
      else
	  j = order - mult;

      // Copy rest of points from main deBoor array. We now have the 
      // (order) deBoor points for the next iteration

      for ( ; j < order; j++ )
	 (*bez1)(j) = (*deboor)(deb_ix++);

      knot_ix += mult;

   
   } // for every internal knot


   // Last Bezier piece: collect if the last knot mult = order-1
   // Otherwise, do one more iteration

   if ((*knots)(kend+1).mult < (order - 1)) {
       mult = (*knots)(kend+1).mult;
       insert_knot (knot_ix, *fknots, mult, order, *bez1, *bez2, FALSE);
   }

   pieces[kend-kstart+1]->set_points (*bez1);

   // Reset the first and the last piece according to tstart and tend
   if (! knot_start) 
       pieces[0]->reset_points ((tstart - (*knots)(kstart-1).val) / 
				((*knots)(kstart).val - (*knots)(kstart-1).val), FALSE);
   if (! knot_end) {
       if ((npieces == 1) && ! knot_start) 
	   // tstart and tend are on one piece
	   pieces[kend-kstart+1]->reset_points ((tend - tstart)
		      /	((*knots)(kend+1).val - tstart), TRUE);
       else
	   pieces[kend-kstart+1]->reset_points ((tend - (*knots)(kend).val)
		      / ((*knots)(kend+1).val - (*knots)(kend).val), TRUE);
   }
       

} // convert_to_pieces
   


//
// To insert knots at a given breakpoint until multiplicity
// is (order-1). This yields the Bezier control points for
// one span. 
//
// Reference figure: Salim Abi-Ezzi's thesis: Pg 126, Fig. 9.1
//
// This routine may also be used to convert a B-spline to Bezier pieces
//

void 
XglNuPcSpan::insert_knot ( 
	      int k,		 // index into flat knot array
	      XglFloatArr& fknots,// flat knot array
	      int mult,		 // current multiplicity of break point
	      int order,	 // order
	      XglNuPointArr& bez1,	 // Input: first (order) deBoor pts
			     	 // Output: (order) Bezier control pts
	      XglNuPointArr& bez2,  // Output: next set of deBoor pts
	      Xgl_boolean first	 // Is this the first knot?
	      )

{

   if (mult >= order)
       return;

   int m, j;
   float t;
   int deg = order - 1;

   int bez2_ix = order - mult - 1; 	// index into array for next
        				// iteration

   bez2 (bez2_ix--) = bez1 (deg);	// Copy last point



   // Need to insert until multiplicity is (order-1), ie: (deg)

   for ( m = 1; m <= deg - mult; m++ ) { // m'th knot insertion


      for ( j = deg; j > m; j-- ) {	 
	 
	 // j is index into Bezier pts

	 // Calculate the coefficient 

	 if (first) {
	     // If this is the first knot insertion for a B-spline
	     // with endpoint mult < order - 1, then we can't
	     // make the assumption that mult of all knots before
	     // is order - 1; we need to refer to the knot value
	     // explicitly

	     if ((j + k - deg - 1) < 0)
		 break;
	     else
		 t = ( fknots(j+k-m) - fknots(k) ) /
		     ( fknots(j+k-m) - fknots(j+k-deg-1) );
	 }
	 else
	     t = ( fknots(j+k-m) - fknots(k) ) /
		 ( fknots(j+k-m) - fknots(k-1) );

	 // Compute the new points in place by going backwards

	 // bez1(j) = t * bez1(j-1) + (1. - t) * bez1(j);
	 XglNuPoint *temp = &bez1(j);
	 *temp *= (1.0 - t);
	 temp->addmul (bez1(j-1), t);
         
      } // for


      // The last point in the set of new points computed,
      // is actually going to be one of the deBoor pts for the
      // knot insertion in the next breakpoint. Hence store it
      // in the other array.
      
      bez2 (bez2_ix--) = bez1 (deg);



   } // for the m'th knot insertion



} // insert_knot





