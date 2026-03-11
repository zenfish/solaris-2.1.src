/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuParamPaTess.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuParamPaTess.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Jun  5 16:55:15 1992 by Srikanth Subramaniam
 * Last Modified: Mon Sep 28 16:41:11 1992 by Srikanth Subramaniam
 *
 * Main control method for tessellation of an untrimed patch
 *
 ************************************************************************/


// includes

#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuStickyLines.h"
#include "NuStitch.h"


// thershold to describe "small"ness of a patch
const int XGL_NU_SMALL_EVALNUM = 4;



// 
// Does adjacency exist in the patch?
// 

static inline Xgl_boolean
XglNuParamPatch::inq_adj_exists()
{
   return (adj_exists[XGL_NU_LEFT] || adj_exists[XGL_NU_RIGHT] ||
       adj_exists[XGL_NU_TOP] || adj_exists[XGL_NU_BOTTOM]);
}

static Xgl_boolean
XgliNuInqOneStripAdj (int u_nsteps, int v_nsteps, 
		   Xgl_boolean adj_exists[4], Xgl_boolean& u_aligned);


		   

// 
// Tessellate an untrimmed patch.
//
// First, the patch is classified as 1X1 (steps sizes are 1), or "small"
// (# steps are small).				  
// Depending on the case, special routiones are called for tessellation:
// 1. untrimmed patch with sticky lines
// 2. 1X1 patch		   
// 3. XglNuNuPatch.has step size 1 in one of U or V. Need to do special
//    adjacency
// 4. 		   
// A patch is classified as "small" if it has no sticky lines, the step
// sizes in U and V are both less than XGL_NU_SMALL_EVALNUM=4, and the number of
// steps for any adjacency strip is also less than XGL_NU_SMALL_EVALNUM. If the
// patch is small, then we do the evaluation in Bezier basis itself. We use
// midpoint subdivision to optimize the Bezier evaluation.
// 
// A patch is classified as "1X1" if both steps sizes are 1, and there are
// no adjacency strips or sticky lines. In this case, the corner control
// points are transformed to LC (remember that for 1X1 patches, the control
// points have not been transformed yet) and evaluated, and the patch is
// rendered as a quadrilateral.
// 
// If a patch has one of the step sizes 1, then it presents special
// problems for adjacency with the neighbors, because the general adjacency
// strip algorithm (described in the last chapter) can no longer be used.
// We do special handling in these cases.
//
// The normal case of tssellating untrimmed patches is one consisting of a
// regular reigon (rendered as a quadmesh) and upto four adjadcency strips
// for the neighbors
//

void
XglNuParamPatch::tessellate ()
{

   // Find out whether the patch is "1X1" or "small".
   // "1X1" implies that the # steps in U and V are 1, and there is no
   // stitching and adjacency.
   // "small" implies that the # steps in U and V of the patch and its
   // adjecency neighbors is less than a given number

   Xgl_boolean is_1X1 = inq_1X1();
   Xgl_boolean is_small = inq_small();

   // Set up the Ctrl patch for tessellation. Special things are done if
   // the patch is 1X1 or small
   parent->ctrl->init_tessellation (is_1X1, is_small);


   // Branch off according to the case

   Xgl_boolean u_aligned;
   
   // 1. Sticky lines are present. Need to adjust U and V lines
   if (sticky->inq_exists())
       tessellate_sticky();

   // 2. XglNuNuPatch.has step size 1 in U and V, and there are no sticky
   // lines or adj strip. Tessellation is very simple, so special case it.
   else if (is_1X1)
       tessellate_1X1();

   // 3. XglNuNuPatch.has step size 1 in one of U or V, and that
   // interferes with the adjacency strip.
   // Need to do special handling

   else if (u_nsteps == 1 || v_nsteps == 1) {

       // 3.a. Do as ONE strip if there isn't adjacency in both U and V
      if (inq_one_strip_adj (u_aligned))
	  tessellate_one_strip_adj (u_aligned);

       // 3.b. Adj in both U and V. Evaluate center point and do adj.
       else
	   tessellate_center_adj ();
   }

   
   // 4. The normal one. Adjacency and quadmesh

   else
       tessellate_adj();

	    
} // tessellate


	   



// 
// Inquire whether pathc is small
//
// A patch is classified as "1X1" if both steps sizes are 1, and there are
// no adjacency strips or sticky lines. In this case, the corner control
// points are transformed to LC (remember that for 1X1 patches, the control
// points have not been transformed yet) and evaluated, and the patch is
// rendered as a quadrilateral.
//

Xgl_boolean
XglNuParamPatch::inq_1X1 ()
{
   if (stitch->inq_exists() || sticky->inq_exists())
       return FALSE;
   
   return (u_nsteps == 1 && v_nsteps == 1 &&
	   ! inq_adj_exists());
}





// 
// Inquire whether patch is "small"
// 
// A patch is classified as "small" if it has no sticky lines, the step
// sizes in U and V are both less than XGL_NU_SMALL_EVALNUM=4, and the number of
// steps for any adjacency strip is also less than XGL_NU_SMALL_EVALNUM. If the
// patch is small, then we do the evaluation in Bezier basis itself. We use
// midpoint subdivision to optimize the Bezier evaluation.
//

Xgl_boolean
XglNuParamPatch::inq_small ()
{
   
   if (stitch->inq_exists() || sticky->inq_exists())
      return FALSE;

   if (u_nsteps > XGL_NU_SMALL_EVALNUM || v_nsteps > XGL_NU_SMALL_EVALNUM)
       return FALSE;

   if (u_nsteps + v_nsteps > 3)
       for (int i=0; i < 4; i++)
	   if (adj_exists[i] && (neighbor_nsteps[i] > XGL_NU_SMALL_EVALNUM))
	       return FALSE;

   return TRUE;   
}

	   


//
// Inquire whether one-strip adjacency can be performed. This can be done
// if one of the step sizes is 1, and there is no adjacency in THAT direction
//

Xgl_boolean
XglNuParamPatch::inq_one_strip_adj (Xgl_boolean& u_aligned)
{
   Xgl_boolean uu_adj_exists =
       (adj_exists[XGL_NU_TOP] || adj_exists[XGL_NU_BOTTOM]);
   Xgl_boolean vv_adj_exists =
       (adj_exists[XGL_NU_LEFT] || adj_exists[XGL_NU_RIGHT]);

   if (u_nsteps == 1 && !uu_adj_exists) {
      u_aligned = TRUE;
      return TRUE;
   }
   else if (v_nsteps == 1 && !vv_adj_exists) {
      u_aligned = FALSE;
      return TRUE;
   }
   else
       return FALSE;
}





