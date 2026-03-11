/************************************************************************
 *
 * File: NuCtrlPhaseI.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Apr  3 09:54:13 1992 by Leon Shirman
 * Last Modified: Wed Sep 23 12:09:28 1992 by Srikanth Subramaniam
 *
 * Routines for static allocation of LC and CC control points for
 * curves and surfaces
 *
 ************************************************************************/

#ident	"@(#)NuCtrlPhaseI.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

#include "NuCtrlPhaseI.h"
#include "NuBasisUniBez.h"
#include "NuBasisBiBez.h"


//
// Set dimensions of the Phase I array.  Don't touch already allocated
// elements
//

void
XglNuCtrlP1Arr::set_curve_surf_dim (Xgl_boolean is_surf, int dim_i, int dim_j)
{
   // get the old dimension
   int old_dim = inq_dim();

   // reallocate space, if needed (and copy old info)
   XglArr::set_dim (sizeof (XglNuCtrlP1), dim_i, dim_j, TRUE);
   
   // Allocate extra elements
   if (old_dim < inq_dim()) {
      
      goto_elem (old_dim);
      for (int i = old_dim; i < inq_dim(); i++, goto_next()) {

	 if (is_surf) {
	    THIS().cc_ctrl = new XglNuBasisBiBez;
	    THIS().lc_ctrl = new XglNuBasisBiBez;
	 }
	 else {
	    THIS().cc_ctrl = new XglNuBasisUniBez;
	    THIS().lc_ctrl = new XglNuBasisUniBez;
	 }

      }
   }
}

XglNuCtrlP1Arr::~XglNuCtrlP1Arr()
{
   // Destroy all the elements of the array

   FOR_ARRAY (THIS)

       DELETE (THIS().cc_ctrl);
       DELETE (THIS().lc_ctrl);

   END_FOR_ARRAY
}
