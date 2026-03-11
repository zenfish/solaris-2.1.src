/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSpan.cc	1.8	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuSpan.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 17:02:37 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 17:12:51 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuSpan class
 *
 ***********************************************************************/


// Includes

#include "NuSpan.h"
#include "NuBasisUniBez.h"

const int XGL_NU_TRIM_NUM_STEPS = 10;


// Constructors

XglNuSpan::XglNuSpan ()
   : trimrange (1.0), ctrl (NULL), is_disjoint (FALSE)
{
   ctrl = new XglNuBasisUniBez;
}


XglNuSpan::~XglNuSpan()
{
   DELETE (ctrl);
}

   

//
// Set the control points of an already allocated Span
//

void
XglNuSpan::set_order (const int dim, const Xgl_nu_rat rat, const int order )
{
   ctrl->set_order (dim, rat, order);
}

void
XglNuSpan::set_points (XglNuPointArr& parr)
{
   ctrl->set_points (parr);
}

void
XglNuSpan::set_point (int index, XglNuPoint& point )
{
   (*ctrl)(index) = point;
}


void
XglNuSpan::compile ()
{
}


//
// Subdivide a Bezier span at specified value
// Reset the span's control points to either first or 
// second half.  It is assumed that val != 0 or 1.
//
// This is used when a [XGL_MIN,XGL_MAX] param range is specified for the B-spline.
// The control points of the Bezier pieces are adjusted so that each piece has
// a [0,1] param range.
//

void
XglNuSpan::reset_points (float val, Xgl_boolean first)
{

   ctrl->set_pt_dim_rat ();

   int order = ctrl->order();
   STATIC_ARRAY (XglNuPointArr, bezpts);
   bezpts = (*ctrl);
   
   if (first) {
      (*ctrl)(0) = bezpts(0);
      trimrange *= val;
   }
   else {
      (*ctrl)(order-1) = bezpts(order-1);
      trimrange *= (1.0 - val);
   }
   
   for (int r = 1; r < order; r++) {
      for (int i = 0; i < order - r; i++) {
	 // bezpts(i) = (1.0 - val) * bezpts(i) + val * bezpts(i+1);
	 XglNuPoint *temp = &bezpts(i);
	 *temp *= (1.0 - val);
	 temp->addmul (bezpts(i+1), val);
      }
      
      if (first)
	  (*ctrl)(r) = bezpts(0);
      else
	  (*ctrl)(order-r-1) = bezpts(order-r-1);
   }

} // reset_points






