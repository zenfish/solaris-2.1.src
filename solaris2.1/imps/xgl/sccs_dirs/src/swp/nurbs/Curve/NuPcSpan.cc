/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPcSpan.cc	1.17	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
*
 * File: NuPcSpan.cc
*
* Copyright (c) 1992 by Sun Microsystems, Inc.
*
* Created:       Wed Oct  3 17:02:34 1992 by Srikanth Subramaniam
* Last Modified: Mon Sep 21 15:31:04 1992 by Srikanth Subramaniam
*
* Implementation of XglNuPcSpan class
*
************************************************************************/



// Includes

#include "NuPcSpan.h"
#include "NuSpanNurb.h"
#include "NuKnotArr.h"
#include "ArrTp.h"
#include "NuPointArr.h"


/*
 * Function: Constructor.
 */


XglNuPcSpan::XglNuPcSpan (const int order1, 	// order
		      XglNuPointArr *deboor1,	// deBoor control points
		      XglFloatArr *fknots1, 	// knot sequence
		      float tstart1,		// parameter range
		      float tend1
		      )

   : order (order1), deboor (deboor1), tstart (tstart1), tend (tend1)

{

   // Collapse flat knot sequence into a KnotArray
   // Create a flat knot sequence
   knots = new XglNuKnotArr (fknots1);
   fknots = new XglFloatArr;
   knots->flat_sequence (*fknots);

   
#ifdef XGL_DBG_NURBS
   // Need to copy deboor points (bcos, may have to write out to SOF)
   deboor = new XglNuPointArr (*deboor1);
#endif

}




// 
// Set up for the Bezier pieces
// (called by derived class constructors)
//

void
XglNuPcSpan::set_up_pieces ()
{

   // Find starting and ending indices

   knot_start = knots->find_interval (tstart, kstart);
   fkstart = 0;
   for (int i = 0; i < kstart; i++)
      fkstart += (*knots)(i).mult;
   kstart++;

   if (knot_end = knots->find_interval (tend, kend))
       // tend coincided with the knot
       kend--;

   else {
      // if tend coincided with the last knot, then knot_end must be TRUE

      float last_knot = (*knots)(kend).val;
      if (XGL_IS_EQUAL (last_knot, tend))
	  knot_end = TRUE;
   }


   // Create pointers to the pieces

   npieces = kend - kstart + 2;
   pieces = new Xgl_nu_span_ptr [npieces];
   for (i=0; i < npieces; i++)
       pieces[i] = NULL;
   
} // set_up_pieces





XglNuPcSpan::~XglNuPcSpan ()
{
   for (int i = 0; i < npieces; i++)
       DELETE (pieces [i]);

   DELETE (pieces);

   DELETE (knots);
   DELETE (fknots);
   
#ifdef XGL_DBG_NURBS
   DELETE (deboor);
#endif
   
}




// 
// Methods for Input checking
// 



//
// This is a useful general checking routine, that is used for Nurbs curves,
// and for trimming curves
//
//

void
XglNuPcSpan::check_order (int order, int ndeboor, int nknots,
			     Xgl_nu_error_enum err1,
			     Xgl_nu_error_enum err2)
{
   // Insufficient number of control points
   if (ndeboor < order)
      ERROR->error (err1, "XglNuPcSpan::check_order");

   // order is inconsistent with nknots and ndeboor
   
   if (nknots != ndeboor + order - 2)
      ERROR->error (err2, "XglNuPcSpan::check_order");

} // check_order




// 
// Check whether the XGL_MIN and XGL_MAX param range are valid
// 

void
XglNuPcSpan::check_param_range (Xgl_nu_error_enum errno)
{

   float first_knot = (*fknots)(order-2);
   float last_knot = (*fknots)(deboor->inq_dim()-1);
			       
   if ((tstart > tend) ||
       XGL_IS_LESSER (tstart, first_knot) || 
       XGL_IS_GREATER (tend, last_knot)) {

      ERROR->error (errno, "XglNuPcSpan::check_input");
      return;
   }

}



#ifdef XGL_DBG_NURBS
//
// Write a NURBS Curve to a file
//

void
XglNuPcSpan::sof_write (ofstream& outf)
{
    outf << "      {nurbcurve" << endl;

    outf << "        {order " << order << "}" << endl;
    outf << "        {tstart "<< tstart << "}" << endl;
    outf << "        {tend " << tend << "}" << endl;

    if (deboor->inq_rat() == XGL_NU_NONRATIONAL)
	outf << "        {non-rational}" << endl;
    else
	outf << "        {rational}" << endl;

    // Write out the knot vector
    outf << "        {knotvector" << endl;
    knots->sof_write (outf);
    outf << "        }" << endl;

    // Write out the deboor points
    outf << "        {cpts" << endl;
    deboor->sof_write (outf);
    outf << "        }" << endl;

    outf << "      }" << endl;

}
#endif /* XGL_DBG_NURBS */




//
// Compile a B-spline. Convert to Bezier pieces
//
//

void
XglNuPcSpan::compile ()
{


   for (int i=0; i < npieces; i++ ) 
      pieces[i]->set_order (deboor->inq_pt_dim(), deboor->inq_rat(), order);
   
   convert_to_pieces();
   if (ERROR->occured()) return;

   // We don't need the floating knot sequence any more
#ifndef XGL_DBG_NURBS
   DELETE (fknots);
#endif

   
} // compile









