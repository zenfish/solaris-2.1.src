/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuGareyStack.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGareyStack.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Feb  8 16:25:55 1992 by Srikanth Subramaniam
 * Last Modified: Wed Aug 19 10:32:51 1992 by Srikanth Subramaniam
 *
 * Implementation of GareyStack
 *
 ************************************************************************/

// includes
#include "NuGareyStack.h"
#include "NuSegLin.h"



//
// Ctr
//

XglNuGareyStack::XglNuGareyStack ()
   : XglArr (sizeof (Xgl_nu_garey_pt))
{
   set_dim (XGL_NU_GAREY_STACK_SIZE);
}

XglNuGareyStack::~XglNuGareyStack ()
{
}



// 
// Push a point onto stack. (store in last element of array)
// 

void
XglNuGareyStack::push (Xgl_nu_garey_pt& garey_point)
{
   set_dim (inq_dim()+1);
   last_elem() = garey_point;
}



// 
// Find if three points g1, g2 and g3 form a convex angle. Pass a V-line
// thru g2. Compare U values of g2 and the intersection of the V-line with
// line g1-g3
//

Xgl_boolean
XglNuGareyStack::convex_angle (Xgl_nu_garey_pt& g1,
			  Xgl_nu_garey_pt& g2,
			  Xgl_nu_garey_pt& g3)
{
   Xgl_pt_f2d& g1_pt = g1.pt.inq_param_pt();
   Xgl_pt_f2d& g2_pt = g2.pt.inq_param_pt();
   Xgl_pt_f2d& g3_pt = g3.pt.inq_param_pt();
   
   XglNuSegLin line13 (g1_pt, g3_pt);

   float u = line13.find_xsect_v (g2_pt.y);

   return ((g2.side == XGL_NU_LEFT && XGL_IS_LESSER_EQUAL (g2_pt.x, u)) ||
	   (g2.side == XGL_NU_RIGHT && XGL_IS_GREATER_EQUAL (g2_pt.x, u)));
   
} // convex_angle
