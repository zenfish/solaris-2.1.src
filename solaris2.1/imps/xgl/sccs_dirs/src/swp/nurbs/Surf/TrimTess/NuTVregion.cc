/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVregion.cc	1.8	92/10/23 SMI"	/* SOURCE	*/



/************************************************************************
 *
 * File: NuTVregion.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Dec 13 11:53:13 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 20:07:43 1992 by Srikanth Subramaniam
 *
 * Implementaiton of XglNuTVregion (Traversal XglNuVregion)
 *
 * General methods
 *
 ************************************************************************/

// includes

#include "NuTVregion.h"
#include "NuTVDecDec.h"
#include "NuTVDecInc.h"
#include "NuTVDecBor.h"
#include "NuTVIncDec.h"
#include "NuTVIncInc.h"
#include "NuTVIncBor.h"
#include "NuTVBorDec.h"
#include "NuTVBorInc.h"
#include "NuTVBorBor.h"

#include "NuTVRow.h"
#include "NuTVSide.h"
#include "NuTVBase.h"

XglNuTVRow *XglNuTVregion::bot_row = NULL;
XglNuTVRow *XglNuTVregion::top_row = NULL;


//
// Constructors
//

XglNuTVregion::XglNuTVregion ()
   :left_side (NULL), right_side (NULL),
    top_base (NULL), bot_base (NULL),
    has_degeneracy_flag (FALSE),
    is_zero_height_flag (FALSE),
    patch (NULL)
{
}


XglNuTVregion::~XglNuTVregion ()
{
   DELETE (left_side);
   DELETE (right_side);
   DELETE (top_base);
   DELETE (bot_base);
}


void
XglNuTVregion::init (XglNuTVSide *left_side1,
		     XglNuTVSide *right_side1,
		     XglNuTVBase *bot_base1,
		     XglNuTVBase *top_base1,
		     Xgl_boolean has_degeneracy_flag1,
		     Xgl_boolean is_zero_height_flag1,
		     XglNuPatch *patch1)
{
   left_side = left_side1;
   right_side = right_side1;
   bot_base = bot_base1;
   top_base = top_base1;
   has_degeneracy_flag = has_degeneracy_flag1;
   is_zero_height_flag = is_zero_height_flag1;
   patch = patch1;
}




// 
// Return a new derived instance of XglNuTVregion, based on the type of the
// left and right sides
//

XglNuTVregion *
XglNuTVregion::new_instance (Xgl_nu_tv_side_tp left_type,
			     Xgl_nu_tv_side_tp right_type)
{

   switch (left_type) {

    case XGL_NU_SIDE_DEC:

      switch (right_type) {

       case XGL_NU_SIDE_DEC:
	 return new XglNuTVDecDec;
       case XGL_NU_SIDE_INC:
	 return new XglNuTVDecInc;
       case XGL_NU_SIDE_BORDER:
	 return new XglNuTVDecBor;
       case XGL_NU_SIDE_UNKNOWN:
       default:
	 break;
      }
      
    case XGL_NU_SIDE_INC:

      switch (right_type) {

       case XGL_NU_SIDE_DEC:
	 return new XglNuTVIncDec;
       case XGL_NU_SIDE_INC:
	 return new XglNuTVIncInc;
       case XGL_NU_SIDE_BORDER:
	 return new XglNuTVIncBor;
       case XGL_NU_SIDE_UNKNOWN:
       default:
	 break;
      }
      
    case XGL_NU_SIDE_BORDER:
      
      switch (right_type) {

       case XGL_NU_SIDE_DEC:
	 return new XglNuTVBorDec;
       case XGL_NU_SIDE_INC:
	 return new XglNuTVBorInc;
       case XGL_NU_SIDE_BORDER:
	 return new XglNuTVBorBor;
       case XGL_NU_SIDE_UNKNOWN:
       default:
	 break;
      }

    case XGL_NU_SIDE_UNKNOWN:
    default:
      break;
      
   } // switch left_type

   
   ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuTVregion::new_instance",
		 "Unknown side type(s)");
   return NULL;
   
} // new_instance




// 
// Create a new derived instance, and initialize with this TVregion
// 

XglNuTVregion *
XglNuTVregion::new_instance (XglNuTVSide *left_side1, XglNuTVSide *right_side1,
			XglNuTVBase *bot_base1, XglNuTVBase *top_base1)
{
   XglNuTVregion *new_tvregion = XglNuTVregion::new_instance
                               (left_side1->inq_type(),
				right_side1->inq_type());
   
   new_tvregion->init (left_side1, right_side1, bot_base1, top_base1,
		       has_degeneracy_flag, is_zero_height_flag, patch);

   return new_tvregion;
}




// 
// Create an identical copy of the current TVregion
// 

XglNuTVregion *
XglNuTVregion::new_copy ()
{
   return new_instance (left_side->new_copy(),
			right_side->new_copy(),
			new XglNuTVBase (*bot_base),
			new XglNuTVBase (*top_base));
}



// 
// Evaluate trimming points and normals in MC. Delegate to components
// 

void
XglNuTVregion::mc_eval ()
{
   // If TVregion has degeneracies, tell NuOutPoint to check for
   // invalid normals
   if (has_degeneracy()) 
       XglNuOutPoint::set_degen (TRUE);
   
   left_side->mc_eval (patch);
   right_side->mc_eval(patch);
   bot_base->mc_eval (patch);
   top_base->mc_eval (patch);

   // Reset degeneracy handling
   XglNuOutPoint::set_degen (FALSE);
   
}



//
// Transform the data in the region according to the subdivision
// Delegate to components
//

void
XglNuTVregion::xform_subdiv (int u_loc, int v_loc, XglNuPatch *parent)
{

   left_side->xform_subdiv (u_loc, v_loc);
   right_side->xform_subdiv (u_loc, v_loc);
   top_base->xform_subdiv (u_loc, v_loc);
   bot_base->xform_subdiv (u_loc, v_loc);

   patch = parent;
}



// 
// Will the tessellation potentialy involve complex doubly trimmed cells?
// 

Xgl_boolean
XglNuTVregion::may_involve_complex_dt ()
{
   return FALSE;
}
