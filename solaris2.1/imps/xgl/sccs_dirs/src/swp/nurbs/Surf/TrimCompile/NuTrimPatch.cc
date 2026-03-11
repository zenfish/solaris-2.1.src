/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPatch.cc	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 10:12:57 1992 by Srikanth Subramaniam
 * Last Modified: Fri Jun 12 17:07:28 1992 by Srikanth Subramaniam
 *
 * Implementation of TrimPatch. Compilation steps
 *
 ************************************************************************/

// includes
#include "NuTrimPatch.h"
#include "NuTrimCompile.h"
#include "NuTVList.h"
#include "NuCtrlPatch.h"
#include "NuOutPoint.h"


//
// Constructors
//
//

XglNuTrimPatch::XglNuTrimPatch (XglNuPatch *parent1)
   : parent (parent1), tvregion_list (NULL)
{
   trim_compile = new XglNuTrimCompile (parent);
   tvregion_list = new XglNuTVList;
}


XglNuTrimPatch::~XglNuTrimPatch ()
{
   DELETE (trim_compile);
   DELETE (tvregion_list);
}




//
// Compile the trimming information into a state that can be used for
// traversal
//
//

void
XglNuTrimPatch::compile (int patch_u_ix, int patch_v_ix,
		    XglNuBorderGrid *border_grid)
{
   // Compile input triming into TVregions
   trim_compile->compile (patch_u_ix, patch_v_ix,
			  border_grid, tvregion_list);

   // Further process TVregions
   compile_tvregions ();
}




// 
// Once TVregions, have been generated, process them further.
// (1) trim off generated areas of the patch
// (2) generate stitching Q points for the patch
// (3) evaluate MC trimming points and normals, and derivative bounds
//     of Bezier segments
//

void
XglNuTrimPatch::compile_tvregions ()
{
   // If patch has degeneracy, we need to trim away the degenerate areas.
   // This involves Vregion splitting
   if (parent->ctrl->has_degeneracy())
       degen_isolate (*parent->ctrl->inq_degen());

   // Evaluate MC trimming points and normals
   mc_eval();
   
   // Compile stitching info for patch
   compile_stitching ();
   
}




// 
// Since trimming points and normals are expensive to compute for every
// frame, and also since these points are invariant for any step size,
// evaluate trimming points and their normals in MC. At traversal time,
// these are transformed to LC
//

void
XglNuTrimPatch::mc_eval ()
{
   // Initialize MC ctrl points
   XglNuOutPoint::set_patch (parent);
   parent->ctrl->mc_init_tessellation ();

   // Evaluate each TVregion
   FOR_ITEMLIST ((*tvregion_list))
       (*tvregion_list)()->mc_eval();
   END_FOR_ITEMLIST
}
