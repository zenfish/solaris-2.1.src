/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuGarey.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGarey.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Feb  8 09:59:25 1992 by Srikanth Subramaniam
 * Last Modified: Fri Aug 14 13:50:12 1992 by Leon Shirman
 *
 * Implementation of XglNuGarey algorithm for triangulating complex doubly trimmed
 * cells.
 *
 ************************************************************************/

#include "NuGarey.h"
#include "NuGenTriStrip.h"




// 
// constructor
// 

XglNuGarey::XglNuGarey ()
   : patch (NULL)
{
   stack.set_dim (0);
}


XglNuGarey::~XglNuGarey ()
{
}



// 
// Start XglNuGarey triangulation - reset stack
// 

void
XglNuGarey::start()
{
   stack.set_dim(0);
}




// 
// Send a point to Garey.
//

void
XglNuGarey::send (Xgl_nu_garey_pt& garey_pt)

{

   // The first two points are merely pused on stack
   
   if (stack.inq_dim() < 2)
      stack.push (garey_pt);

   
   // XglNuPoint is adjacent to stack top (xi)
   
   else if (garey_pt.side == stack.last_elem().side)
      send_adj_top (garey_pt);

   
   // XglNuPoint is adjacent to stack bottom (x1)
   
   else
       send_adj_bottom (garey_pt);
	  
} // send






// 
// Send a point that is adjacent to (same side as) point on bottom of stack
// 

void
XglNuGarey::send_adj_bottom (Xgl_nu_garey_pt& garey_pt)

{

   // SendA current point. SendB all stack points on other side.
   // Finally sendA/sendB bottom of stack depending on whether it lies
   // on this side or the other
   
   GENTRISTRIP->init_proc (garey_pt.side == XGL_NU_RIGHT);

   // Send current point
   garey_pt.pt.send (XGL_NU_GTS_SEND_A);

   int i = stack.inq_dim()-1;

   // Send top of stack.
   // Set edge flag between current point and top of stack if both lie on
   // a XglNuVregion row with EXTERNAL edge flag.

   Xgl_nu_edge_flag row_edge_flag;

   row_edge_flag = (garey_pt.type == XGL_NU_GAREY_BOTTOM &&
		    stack(1).type == XGL_NU_GAREY_BOTTOM) ?
		    garey_pt.row_edge_flag : XGL_NU_EDGE_INTERNAL;

   stack(i--).pt.send (XGL_NU_GTS_SEND_B,
		       XGL_NU_EDGE_INTERNAL, row_edge_flag);

   
   // Send intermediate points on stack.
   
   for (; i > 0; i--)
      stack(i).pt.send (XGL_NU_GTS_SEND_B,
			stack(i+1).edge_flag, XGL_NU_EDGE_INTERNAL);

   
   // Send stack bottom. Send the right edge flags depending on whether
   // it lies on same side or other side of current point


   if (stack(0).side == garey_pt.side) {

      row_edge_flag = (stack(0).type == XGL_NU_GAREY_TOP &&
		       stack(1).type == XGL_NU_GAREY_TOP) ?
		       stack(0).row_edge_flag : XGL_NU_EDGE_INTERNAL;
      
      stack(0).pt.send (XGL_NU_GTS_SEND_A,
			garey_pt.edge_flag, row_edge_flag);
   }
   
   else {
      stack(0).pt.send (XGL_NU_GTS_SEND_B,
			stack(1).edge_flag, XGL_NU_EDGE_INTERNAL); 
    }
			 


   // Push last two points onto stack
   
   Xgl_nu_garey_pt last_pt = stack.last_elem();

   stack.set_dim(0);
   stack.push (last_pt);
   stack.push (garey_pt);

   GENTRISTRIP->submit_proc ();

   
} // send_adj_bottom




// 
// Send a point that is adjacent to (same side as) point on top of stack
// 

void
XglNuGarey::send_adj_top (Xgl_nu_garey_pt& garey_pt)

{

   // Send current point, and then send points starting from stack top,
   // until the angle is concave
   
   GENTRISTRIP->init_proc (garey_pt.side == XGL_NU_LEFT);
   
   garey_pt.pt.send (XGL_NU_GTS_SEND_A);

   register int i = stack.inq_dim()-1;
   
   stack(i--).pt.send (XGL_NU_GTS_SEND_B, XGL_NU_EDGE_INTERNAL,
		       garey_pt.edge_flag);
     
   for (; i >= 0; i-- ) {

      if (! XglNuGareyStack::convex_angle (stack(i), stack(i+1), garey_pt))
	  break;

      if (i > 0) 
	  stack(i).pt.send (XGL_NU_GTS_SEND_B, stack(i+1).edge_flag);
      
      else {

	 Xgl_nu_edge_flag row_edge_flag =
	     (stack(0).type == XGL_NU_GAREY_TOP &&
	      stack(1).type == XGL_NU_GAREY_TOP) ?
	      stack(0).row_edge_flag : XGL_NU_EDGE_INTERNAL;

	 stack(0).pt.send (XGL_NU_GTS_SEND_B, row_edge_flag);
      }
	     
   }
      
   stack.set_dim(i+2);
   stack.push (garey_pt); 
   

   GENTRISTRIP->submit_proc ();
   
}




