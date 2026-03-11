/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVSideBor.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVSideBor.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Dec 13 14:33:08 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  6 11:16:34 1992 by Srikanth Subramaniam
 *
 * Implementation of BorTVregionSide
 *
 ************************************************************************/


// includes

#include "NuTVSideBor.h"
#include "NuSegLin.h"
#include "NuRowEnd.h"



// 
// Constructors
// 

XglNuTVSide::~XglNuTVSide()
{
}

XglNuTVSideBor::XglNuTVSideBor ()
{
}

XglNuTVSideBor::XglNuTVSideBor (Xgl_pt_f2d& bot_pt1, Xgl_pt_f2d& top_pt1)
   : XglNuTVSide (XGL_NU_SIDE_BORDER),
     bot_pt (bot_pt1), top_pt (top_pt1)
{
}

XglNuTVSide *
XglNuTVSideBor::new_copy ()
{
   return new XglNuTVSideBor (*this);
}

XglNuTVSideBor::~XglNuTVSideBor ()
{
}



// 
// Dummy functions. Provided base class is a pure virtual
// 

void
XglNuTVSideBor::xsect (float, XglNuRowEnd *, XglNuRowEnd *, Xgl_boolean)
{
}

void
XglNuTVSideBor::mc_eval (XglNuPatch *)
{
}

void
XglNuTVSideBor::tessellate (XglNuSegLinArr *, XglNuPatch *,
			    Xgl_boolean)
{
}



//
// Is it a border?
//

Xgl_boolean
XglNuTVSideBor::is_border ()
{
   return TRUE;
}

//
// Is it a complete border?
//

Xgl_boolean
XglNuTVSideBor::is_complete (Xgl_nu_edge_flag& edge_flag)
{

   edge_flag = XGL_NU_EDGE_INTERNAL;
   
   float bot_v, top_v;
   inq_v_limits (bot_v, top_v);

   return (XGL_IS_EQUAL (bot_v, 0.) && XGL_IS_EQUAL (top_v, 1.));
}


   
   
// Inquire limits

void
XglNuTVSideBor::inq_limits (Xgl_pt_f2d& bot_pt1, Xgl_pt_f2d& top_pt1)
{
   bot_pt1 = bot_pt;
   top_pt1 = top_pt;
}

void XglNuTVSideBor::inq_v_limits (float& bot_v, float& top_v)
{
   bot_v = bot_pt.y;
   top_v = top_pt.y;
}


// Inquire whether TVregionSide is to left, intersects, or is
// to the right of isoline. Return -1, 0, 1 respectively.

int
XglNuTVSideBor::compare_u (float u_line)
{
   // If U line coincides with side, shift it to the left
   
   if (XGL_IS_LESSER_EQUAL (top_pt.x, u_line))
       return -1;
   else
       return 1;
}


// Inquire whether TVregionSide is below, intersects, or is
// above the isoline. Return -1, 0, 1 respectively.
// If iso-line passes thru bottom point, assume it intersects
// If iso-line passes thru top point, assume it is above
//

int
XglNuTVSideBor::compare_v (float v_line)
{
   float bot_v, top_v;
   inq_v_limits (bot_v, top_v);

   if (XGL_IS_LESSER (top_v, v_line))
       return -1;
   else if (XGL_IS_GREATER_EQUAL (bot_v, v_line))
       return 1;
   else
       return 0;
}



// 
// Split into two based on a U line. Should NOT occur!!!
// 

Xgl_boolean
XglNuTVSideBor::split_u (float /*u_line*/,
			  XglNuTVSide *& /*bot_side*/,
			  XglNuTVSide *& /*top_side*/,
			  Xgl_pt_f2d& /*xsect_pt*/)
{
   ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuTVSideBor::split_u",
		 "This routine should not have been called!!!");
   return TRUE;
}



// 
// Split into two based on a V line.
// 

Xgl_boolean
XglNuTVSideBor::split_v (float v_line,
			  XglNuTVSide *& bot_side,
			  XglNuTVSide *& top_side,
			  Xgl_pt_f2d& xsect_pt)
{
   if (XGL_IS_LESSER (v_line, bot_pt.y) ||
       XGL_IS_GREATER (v_line, top_pt.y)) {
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuTVSideBor::split_v");
      return FALSE;
   }
   

   xsect_pt.x = top_pt.x;
   xsect_pt.y = v_line;

   bot_side = new XglNuTVSideBor (bot_pt, xsect_pt);
   top_side = new XglNuTVSideBor (xsect_pt, top_pt);

   return TRUE;
}




//
// Transform the param space points according to subdivision
//
void
XglNuTVSideBor::xform_subdiv (int u_loc, int v_loc)
{
   XglNuSegLin::xform_subdiv_point (bot_pt, u_loc, v_loc);
   XglNuSegLin::xform_subdiv_point (top_pt, u_loc, v_loc);
}
