/************************************************************************
 *
 * File: NuTVTypes.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Aug 13 17:27:16 1992 by Leon Shirman
 * Last Modified: Wed Aug 19 12:04:57 1992 by Srikanth Subramaniam
 *
 * Virtual functions for some of the classes
 *
 ************************************************************************/

#pragma ident "@(#)NuTVTypes.cc	1.5 92/10/23 SMI"

// includes
#include "NuTVList.h"
#include "NuTVDecDec.h"
#include "NuTVIncInc.h"
#include "NuTVLinDiff.h"


//
// TVDecDec
//

Xgl_boolean
XglNuTVDecDec::side_get_first (Xgl_nu_side_state& state,
			       Xgl_nu_garey_pt& garey_pt)
{
   return XglNuTVLinSame::dec_side_get_first (state, garey_pt);
}

Xgl_boolean
XglNuTVDecDec::side_get_next (Xgl_nu_side_state& state,
			      Xgl_nu_garey_pt& garey_pt)
{
   return XglNuTVLinSame::dec_side_get_next (state, garey_pt);
}

//
// TVIncInc
//

Xgl_boolean
XglNuTVIncInc::side_get_first (Xgl_nu_side_state& state,
			       Xgl_nu_garey_pt& garey_pt)
{
   return XglNuTVLinSame::inc_side_get_first (state, garey_pt);
}

Xgl_boolean 
XglNuTVIncInc::side_get_next (Xgl_nu_side_state& state,
			      Xgl_nu_garey_pt& garey_pt)
{
   return XglNuTVLinSame::inc_side_get_next (state, garey_pt);
}

//
// TVLinDiff
//

void
XglNuTVLinDiff::doubly_trimmed_cells (int start_cell, int end_cell,
				      XglNuSegLin *& left_curr_seg,
				      XglNuSegLin *& right_curr_seg)
{
   simple_doubly_trimmed_cells (start_cell, end_cell,
				left_curr_seg, right_curr_seg);
}



// 
// TVList
// 

ITEMLIST_VIRTUAL_FUNCTIONS (XglNuTVList, XglNuTVregion);
