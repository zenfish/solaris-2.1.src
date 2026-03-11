/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVBase.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVBase.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Sun Jan 12 14:34:32 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 11:37:44 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuTVBase: base of a traversal Vregion
 *
 ************************************************************************/

// includes
#include "NuTVBase.h"
#include "NuOutPoint.h"
#include "NuSegLin.h"
#include "NuCtrlPatch.h"



// 
// Constructors
// 

XglNuTVBase::XglNuTVBase ()
   : type (XGL_NU_BASE_UNKNOWN), gap_pt (NULL),
     edge_flag (XGL_NU_EDGE_INTERNAL)
{
}

XglNuTVBase::XglNuTVBase (Xgl_nu_tv_base_tp type1,
			  Xgl_nu_edge_flag edge_flag1
			  /*= XGL_NU_EDGE_INTERNAL*/,
			  XglNuOutPoint *gap_pt1 /*= NULL*/)

   : type (type1), gap_pt (gap_pt1), edge_flag (edge_flag1)
			    
{
}


XglNuTVBase::XglNuTVBase (const XglNuTVBase& other)
   : type (other.type), gap_pt (NULL), edge_flag (other.edge_flag)
{
   if (type == XGL_NU_BASE_GAP)
      gap_pt = new XglNuOutPoint (*other.gap_pt);
}


XglNuTVBase::~XglNuTVBase ()
{
   if (type == XGL_NU_BASE_GAP)
       DELETE (gap_pt);
}




// 
// Split a base along a U line (distribute gap vertices, if any)
// 

void
XglNuTVBase::split (float u_line,
			  XglNuTVBase *& left_base,
			  XglNuTVBase *& right_base)
{


   
   if (type != XGL_NU_BASE_GAP) {

      Xgl_nu_tv_base_tp new_type = (type == XGL_NU_BASE_COMPLETE_BORDER) ?
	  XGL_NU_BASE_TRIMMED_BORDER : type;
      
      left_base = new XglNuTVBase (new_type, edge_flag);
      right_base = new XglNuTVBase (new_type, edge_flag);
   }

   else {

      // Need to split gap (concave) vertex along the U line
      // into one or the other sub-base

      XglNuOutPoint *new_gap_pt = new XglNuOutPoint (*gap_pt);

      if (XGL_IS_LESSER_EQUAL (gap_pt->inq_u(), u_line)) {
	 left_base = new XglNuTVBase (XGL_NU_BASE_GAP, edge_flag,
					    new_gap_pt);
	 right_base = new XglNuTVBase (XGL_NU_BASE_REGULAR, edge_flag);
      }
      else {
	 left_base = new XglNuTVBase (XGL_NU_BASE_REGULAR, edge_flag);
	 right_base = new XglNuTVBase (XGL_NU_BASE_GAP, edge_flag,
					     new_gap_pt);
      }

   } // XGL_NU_BASE_GAP

}





// 
// Evaluate gap point (if any) and normal
// 

void
XglNuTVBase::mc_eval (XglNuPatch *patch)
{
   if (type == XGL_NU_BASE_GAP)
       patch->ctrl->mc_eval (*gap_pt);
}



//
// Transform the param space points according to subdivision
//

void
XglNuTVBase::xform_subdiv (int u_loc, int v_loc)
{
   if (type == XGL_NU_BASE_GAP)
       XglNuSegTrim::xform_subdiv_point (gap_pt->inq_param_pt(),
					 u_loc, v_loc);
}



// 
// Introduce a gap point in a base and make it of type XGL_NU_BASE_GAP
// 

void
XglNuTVBase::add_gap_point (Xgl_pt_f2d& param_pt)
{
   // The base cannot already be of type GAP

   if (type == XGL_NU_BASE_GAP)
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		     "XglNuTVBase::add_gap_point");

   type = XGL_NU_BASE_GAP;
   gap_pt = new XglNuOutPoint;
   gap_pt->set_param (param_pt);
}





