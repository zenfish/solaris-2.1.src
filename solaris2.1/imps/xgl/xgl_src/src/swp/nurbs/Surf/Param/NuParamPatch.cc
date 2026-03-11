/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuParamPatch.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuParamPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Jun  5 10:50:05 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 16:44:47 1992 by Srikanth Subramaniam
 *
 * Main methods for XglNuParamPatch class
 *
 ************************************************************************/

// includes

#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuStickyLines.h"
#include "NuSubPatch.h"
#include "NuStitch.h"
#include "NuContext.h"


//
// Constructors
//

XglNuParamPatch::XglNuParamPatch (XglNuPatch *parent1)
   : parent (parent1), u_nsteps (-1), v_nsteps (-1), 
     is_rejected (FALSE), is_combined (FALSE),
     tess_changed (TRUE)

{
   // Set the border characteristics

   for (int i=0; i < 4; i++) {
      adj_exists[i] = FALSE;
      neighbor_nsteps[i] = -1;
      border_type[i] = XGL_NU_COMPLETE;
      border_edge[i] = XGL_NU_EDGE_INTERNAL;
   }

   // Allocate an object to handle sticky lines
   sticky = new XglNuStickyLines;

   // Allocate an object to do stitching
   stitch = new XglNuStitch;
}



XglNuParamPatch::~XglNuParamPatch ()
{
   DELETE (sticky);
   DELETE (stitch);
}




// 
// Inquire border data
// 

void
XglNuParamPatch::get_borders (Xgl_nu_patch_tp *& border_type1,
			      int *& neighbor_nsteps1,
			      Xgl_boolean *& adj_exists1,
			      Xgl_nu_edge_flag *& border_edge1)
{
   border_type1 = border_type;
   neighbor_nsteps1 = neighbor_nsteps;
   adj_exists1 = adj_exists;
   border_edge1 = border_edge;
}




// 
// Initialize the tess_changed flag by looking at the current status.
// This is called before the pipeline is applied.
// We cannot use cached data at all if:
// 0. If sticky lines changed (this is detected while checking isoparam)
//    [That's when tess_changed is initialized]
// 1. It is the first tessellation 
// 2. If normals were not computed before, and need to be computed now.
// 3. the patch were subdivided, combined or rejected in the previous
// tessellation, or if it
//

void
XglNuParamPatch::init_tess_changed ()
{

   // tess_changed should be initialized by XglNuPcPatch::set_iso_param
   
   // See if it is first tessellation. # steps is init to -1. After the
   // first tessellation, it can never be -1
   tess_changed |= (u_nsteps == -1);

   // See if normals need to be computed only this time
   tess_changed |= (CONTEXT->do_normals() && ! parent->ctrl->do_normals());

   // Combine, rejected, or subdivided, or has sticky lines
   tess_changed |= is_combined || is_rejected ||
                   parent->subpatches->is_subdiv();
}



// 
// Set the step sizes. These have been computed by CtrlPatch.
//

void
XglNuParamPatch::set_num_steps (int u_nsteps1, int v_nsteps1, 
				float u_steplen1, float v_steplen1,
				Xgl_boolean is_rejected1)
{
   is_rejected = is_rejected1;

   if (! is_rejected) {

      tess_changed |= (u_nsteps1 != u_nsteps || v_nsteps1 != v_nsteps);
      
      u_nsteps = u_nsteps1;
      v_nsteps = v_nsteps1;
      
      u_step = 1./u_nsteps;
      v_step = 1./v_nsteps;

      u_steplen = u_steplen1;
      v_steplen = v_steplen1;
   }
   
}



// 
// Set the step sizes of the neighbors, and see if that changed too
// 

static inline int
PATCH_U_NSTEPS (XglNuParamPatch *patch)
{
   return (patch) ? patch->inq_u_nsteps() : -1;
}

static inline int
PATCH_V_NSTEPS (XglNuParamPatch *patch)
{
   return (patch) ? patch->inq_v_nsteps() : -1;
}

void
XglNuParamPatch::set_neighbor_num_steps (XglNuParamPatch *left_patch,
					 XglNuParamPatch *right_patch,
					 XglNuParamPatch *top_patch,
					 XglNuParamPatch *bottom_patch)
{
   
   if (PATCH_V_NSTEPS (left_patch)   != neighbor_nsteps[XGL_NU_LEFT]  ||
       PATCH_V_NSTEPS (right_patch)  != neighbor_nsteps[XGL_NU_RIGHT] ||
       PATCH_U_NSTEPS (top_patch)    != neighbor_nsteps[XGL_NU_TOP]   ||
       PATCH_U_NSTEPS (bottom_patch) != neighbor_nsteps[XGL_NU_BOTTOM])

       tess_changed = TRUE;

   
   neighbor_nsteps[XGL_NU_LEFT]   = PATCH_V_NSTEPS (left_patch);
   neighbor_nsteps[XGL_NU_RIGHT]  = PATCH_V_NSTEPS (right_patch);
   neighbor_nsteps[XGL_NU_TOP]    = PATCH_U_NSTEPS (top_patch);
   neighbor_nsteps[XGL_NU_BOTTOM] = PATCH_U_NSTEPS (bottom_patch);
   
}




// 
// Set the adjacency information by looking at the (upto) four neighbors
//
// If two given patches are both untrimmed, do not have any constant sticky
// lines going through them, are not subdivided, are not rejected or culled
// out, and if they have different step sizes, then the patch with the
// larger step size generates an adjacency strip to avoid gaps with its
// neighbor. In case of trimmed patches, an adjacency strip can still be
// used if the TOP or BOTTOM base is a complete knot segment.
// 
// In traversal Phase I, the patch is told about its neighbor's step size and
// boundary type (XGL_NU_TOP, XGL_NU_BOTTOM, XGL_NU_RIGHT, XGL_NU_LEFT)
// so that the patch can be processed independently of its neighbor.


void
XglNuParamPatch::set_adjacency (XglNuParamPatch *left_patch,
				XglNuParamPatch *right_patch,
				XglNuParamPatch *top_patch,
				XglNuParamPatch *bottom_patch)
{
   
   // Reuse old info if tess did not change
   if (! tess_changed)
       return;

   // Init to no adjacency
   for (int i=0; i < 4; i++)
      adj_exists[i] = FALSE;
   
   // There should be no sticky lines in the patch and the patch
   // shouldn't be subdivided
   if (sticky->inq_exists() || parent->subpatches->is_subdiv())
       return;

   
   // LEFT and RIGHT neighbors: For an adjacency strip to exist:
   // 1. Both patches must be complete (untrimmed)
   // 2. Neighbor must not be trivially rejected out
   // 3. # steps of this must be less than # steps of neighbor

   // LEFT neighbor

   if (left_patch)
       if (this->inq_type() == XGL_NU_COMPLETE &&
	   left_patch->inq_type() == XGL_NU_COMPLETE &&
	   ! left_patch->inq_rejected() &&
	   ! left_patch->parent->subpatches->is_subdiv() &&
	   this->inq_v_nsteps() < left_patch->inq_v_nsteps()) {

	  adj_exists[XGL_NU_LEFT] = TRUE;
       }


   
    // RIGHT neighbor

   if (right_patch)
       if (this->inq_type() == XGL_NU_COMPLETE &&
	   right_patch->inq_type() == XGL_NU_COMPLETE &&
	   ! right_patch->inq_rejected() &&
	   ! right_patch->parent->subpatches->is_subdiv() &&
	   this->inq_v_nsteps() < right_patch->inq_v_nsteps()) {

	  adj_exists[XGL_NU_RIGHT] = TRUE;
       }


   // TOP and BOTTOM: For adjacency to exist:
   // 1. The border should be complete (no trim curves pass thru it)
   // 2. Neighbor should be rejected out
   // 3. # steps less than's neighbor's

   // BOTTOM neighbor

   if (bottom_patch)
       if (inq_border_type (XGL_NU_BOTTOM) == XGL_NU_COMPLETE &&
	   ! bottom_patch->inq_rejected() &&
	   ! bottom_patch->parent->subpatches->is_subdiv() &&
	   this->inq_u_nsteps() < bottom_patch->inq_u_nsteps()) {
	  
	  adj_exists[XGL_NU_BOTTOM] = TRUE;
       }

   
   // TOP neighbor

   if (top_patch)
       if (top_patch->inq_border_type (XGL_NU_BOTTOM) == XGL_NU_COMPLETE &&
	   ! top_patch->inq_rejected() &&
	   ! top_patch->parent->subpatches->is_subdiv() &&
	   this->inq_u_nsteps() < top_patch->inq_u_nsteps()) {
	  
	  adj_exists[XGL_NU_TOP] = TRUE;
       }

}   




// 
// Set the stitching information, given the (upto) four neighbors
// Since we follow a convention that a patch will do stitching only on its 
// left and bottom patches, we need only those neighbors
//
// A stitching strip is a more general mechanism to plug gaps between two
// patches of different step sizes. It is used when an adjacency strip
// cannot be used.  A stitching strip has a zero width in parameter space,
// and hence consists of near degenerate triangles in modeling space.
//
// The description of a stitching strip is generated in Phase I and is made
// use of in Phase II. This description is based on intercept vertices of
// the boundary, the vregion intercepts on both sides of the boundary, and
// the step sizes n_a and n_b of both patches along the boundary. Based on
// this information we generate two sequences of scalars for each adjacency
// boundary, one for patch A and another for patch B. A sequence of scalars
// for a patch includes the parametric values where patch boundary sample
// points occur, in increasing order. The two sequences of scalars are then
// merger into one sequence where duplicates are removed, accompanied with
// a sequence of labels whose entries correspond to the scalars in the
// first sequence. A label can be "A", "B", or "C", to
// indicate if the scalar came from the sequence of patch A, the sequence
// of patch B, or from both (a duplicate), respectively. This sequence of
// scalars and labels (called the "stitching points") is sufficient for the
// generation of the stitching strip in Phase II.
//

void
XglNuParamPatch::set_stitching (XglNuParamPatch *left_patch,
				XglNuParamPatch * /*right_patch*/,
				XglNuParamPatch * /*top_patch*/,
				XglNuParamPatch *bottom_patch)
{
   
   // Reuse stitching strip if tess did not change!
   if (! tess_changed)
       return;

   
   stitch->set_exists (FALSE);

   // LEFT stitching strip
   
   if (left_patch)
       if (! (left_patch->inq_rejected() ||
	      (left_patch->inq_type() == XGL_NU_EMPTY))) {

	   // If this patch or the left patch is subdivided, use
	   // special handling
	   Xgl_boolean is_subdiv = stitch->create_left_subdiv 
	       (parent, left_patch->parent);
	   Xgl_nu_patch_tp left_border_tp = inq_border_type (XGL_NU_LEFT);
	   
	   if (!is_subdiv && 
	       ((left_border_tp == XGL_NU_COMPLETE && sticky->inq_exists()) ||
		(left_border_tp == XGL_NU_TRIMMED) ||
		(left_patch->inq_border_type(XGL_NU_RIGHT) == XGL_NU_TRIMMED)))

	       stitch->create_left (left_patch->inq_stitch(),
				    sticky, left_patch->inq_sticky(),
				    v_nsteps, left_patch->inq_v_nsteps());
	}


   
   // BOTTOM stitching strip
   
   if (bottom_patch)
       if (! (bottom_patch->inq_rejected() ||
	      (bottom_patch->inq_type() == XGL_NU_EMPTY))) {

	   // If this patch or the bottom patch is subdivided, use
	   // special handling
	   Xgl_boolean is_subdiv = stitch->create_bottom_subdiv 
	       (parent, bottom_patch->parent);
	   Xgl_nu_patch_tp bot_border_tp = inq_border_type (XGL_NU_BOTTOM);
	   
	   if (!is_subdiv &&
	       ((bot_border_tp == XGL_NU_COMPLETE && sticky->inq_exists()) ||
		(bot_border_tp == XGL_NU_TRIMMED)))
	       
	       stitch->create_bottom (bottom_patch->inq_stitch(),
				      sticky, bottom_patch->inq_sticky(),
				      u_nsteps,
				      bottom_patch->inq_u_nsteps());
	}
   

} // set_stitching





// 
// Trianguate stitching strip. Delegate to stitch object
// 

void
XglNuParamPatch::tessellate_stitch ()
{
   stitch->tessellate (parent);
}



// 
// Set flags indicating whether the patch on the B-spline boundary.
// This is useful in generating edges for untrimmed B-splines
//

void
XglNuParamPatch::set_border_edges (Xgl_nu_edge_flag l, Xgl_nu_edge_flag r,
			      Xgl_nu_edge_flag t, Xgl_nu_edge_flag b)

{
   border_edge[XGL_NU_LEFT] = l;
   border_edge[XGL_NU_RIGHT] = r;
   border_edge[XGL_NU_TOP] = t;
   border_edge[XGL_NU_BOTTOM] = b;
}






// 
//  Transform from and to between global B-spline coordinates and
//  local patch coordinates
//

void
XglNuParamPatch::set_xform (float umin1, float umax1,
		       float vmin1, float vmax1)
{
   umin = umin1;
   vmin = vmin1;
   urange = umax1 - umin1;
   vrange = vmax1 - vmin1;
}

void
XglNuParamPatch::inq_xform (float& umin1, float& vmin1,
		       float& urange1, float& vrange1)
{
   umin1 = umin;
   vmin1 = vmin;
   urange1 = urange;
   vrange1 = vrange;
}

void
XglNuParamPatch::xform_local (Xgl_pt_f2d& global_pt, Xgl_pt_f2d& local_pt)
{
   local_pt.x = (global_pt.x - umin) / urange;
   local_pt.y = (global_pt.y - vmin) / vrange;
}

void
XglNuParamPatch::xform_global (Xgl_pt_f2d& local_pt, Xgl_pt_f2d& global_pt)
{
   global_pt.x = local_pt.x * urange + umin;
   global_pt.y = local_pt.y * vrange + vmin;
}   




// 
// Subdivide into four patches
// Subdivide param limits of main patch, and sticky lines
//

void
XglNuParamPatch::subdivide (XglNuParamPatch *botleft,
			    XglNuParamPatch *topleft,
			    XglNuParamPatch *topright,
			    XglNuParamPatch *botright)

{
   // Subdivide sticky lines
   sticky_subdiv (botleft, topleft, topright, botright);

   // Tell each subpatch about its position in global B-spline

   float sub_urange = urange * .5;
   float sub_vrange = vrange * .5;
   
   botleft->umin = umin;
   botleft->vmin = vmin;

   topleft->umin = umin;
   topleft->vmin = vmin + sub_vrange;

   topright->umin = umin + sub_urange;
   topright->vmin = vmin + sub_vrange;

   botright->umin = umin + sub_urange;
   botright->vmin = vmin;

   botleft->urange = topleft->urange = topright->urange = botright->urange
       = sub_urange;
   botleft->vrange = topleft->vrange = topright->vrange = botright->vrange
       = sub_vrange;

}

   
