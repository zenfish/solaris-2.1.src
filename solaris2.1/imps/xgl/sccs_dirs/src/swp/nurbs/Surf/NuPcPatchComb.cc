/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPcPatchComb.cc	1.21	92/10/23 SMI"	/* SOURCE	*/

#pragma ident "@(#)PiecePatchComb.cc	1.11 92/03/12 SMI"
 
/************************************************************************
 *
 * File: NuPcPatchComb.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun 20 17:01:42 1992 by Leon Shirman
 * Last Modified: Thu Mar 12 11:08:15 1992 by Srikanth Subramaniam
 *
 * Routines for patch combination (in case patches are very small)
 *
 ***********************************************************************/

// includes

#include "NuPcPatch.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuPatchArr.h"
#include "NuBasisBiBez.h"
#include "NuOutPoint.h"
#include "NuQuadMesh.h"
#include "NuGenTriStrip.h"
#include "NuWireFrame.h"
#include "NuContext.h"
#include "NuDebug.h"
// #include "NuSurfGcache.h"
#include "NuTessGcache.h"
#include "NuContext.h"


// Combine the patches if they cover less than this many pixels
// Thresholds are different from trimmed and untrimmed patches
const float XGL_NU_COMB_PIX_THRES_NOTRIM = 4.0;
const float XGL_NU_COMB_PIX_THRES_TRIM = 2.0;



//
// Combine subpixel patches
//

void
XglNuPcPatch::combine (int start_i, int start_j)
{
   
    // Don't combine patches if there are isolines
    if (iso_param)
	return;
    
    patches->goto_elem (start_i, start_j);

    // Don't combine if this patch is trimmed and edges are on
    Xgl_boolean do_edges = CONTEXT->do_edges();
    if (((*patches)().inq_type() == XGL_NU_TRIMMED) && do_edges)
       return;
    
    float u_size = (*patches)().param->inq_u_steplen();
    float v_size = (*patches)().param->inq_v_steplen();
    
    // Set threshold depending on trimming
    float pix_thres = is_trimmed ?
	  XGL_NU_COMB_PIX_THRES_TRIM : XGL_NU_COMB_PIX_THRES_NOTRIM;
   
    if (u_size > pix_thres || v_size > pix_thres)
	return;

    int end_i = start_i;
    int end_j = start_j;
    Xgl_boolean grow_row = (start_j < patches->inq_dim_j() - 1) ? TRUE : FALSE;
    Xgl_boolean grow_col = (start_i < patches->inq_dim_i() - 1) ? TRUE : FALSE;
    int i, j;
    float curlen, cursize, maxsize;

    // Starting patch

    do {
	if (grow_row) {

	    // Next row can be added to the block if:
	    // 1. The length of the row doesn't exceed the threshold
	    // 2. The sum of the block height and the maximum height
	    //    of a patch in the row doesn't exceed the threshold
	    // 3. None of the patches in the row are combined in
	    //    another block
	    // 4. The patches are not disjoint
	    // 5. Adjacent patch is not rejected and is not empty
	    // 6. Adjacent patch is not trimmed (if edges are on)
	     
	    curlen = maxsize = 0.0;
	    for (i = start_i; i <= end_i; i++) {

		XglNuPatch& curpatch = (*patches)(i, end_j + 1);
		curlen += curpatch.param->inq_u_steplen();
		cursize = curpatch.param->inq_v_steplen();
		if ((curlen > pix_thres) || 
		    (cursize + v_size > pix_thres) ||
		    curpatch.param->inq_combined() ||
		    curpatch.param->inq_rejected() ||
		    (curpatch.inq_type() == XGL_NU_EMPTY) ||
		    ((curpatch.inq_type() == XGL_NU_TRIMMED) && do_edges) ||
		    curpatch.ctrl->ctrl_compile->inq_disjoint_v() ) {
			grow_row = FALSE;
			break;
		}
		else {
		    if (maxsize < cursize)
			maxsize = cursize;
		}
	    } // for
	    if (grow_row) {
		// Adjust dimensions of the block
		end_j++;
		v_size += maxsize;

		// Don't grow beyond XglNuPcPatch dimensions
		if (end_j == patches->inq_dim_j() - 1)
		    grow_row = FALSE;
	    }
	} // if

	if (grow_col) {
	     
	    // Check if the column can be added to the block
	    // See the comments above

	    curlen = maxsize = 0.0;
	    patches->goto_elem (end_i + 1, start_j);
	    for (j = start_j; j <= end_j; j++) {

	        XglNuPatch& patch = (*patches)();
		
		curlen += patch.param->inq_v_steplen();
		cursize = patch.param->inq_u_steplen();
		if (curlen > pix_thres || 
		    cursize + u_size > pix_thres ||
		    patch.param->inq_combined() ||
		    patch.param->inq_rejected() ||
		    patch.inq_type() == XGL_NU_EMPTY ||
		    (patch.inq_type() == XGL_NU_TRIMMED && do_edges) ||
		    patch.ctrl->ctrl_compile->inq_disjoint_u()) {

			grow_col = FALSE;
			break;
		}
		else {
		    if (maxsize < cursize)
			maxsize = cursize;
		}
		
		patches->goto_next();
		
	    } // for
	    
	    if (grow_col) {
		// Adjust dimensions of the block
		end_i++;
		u_size += maxsize;
		if (end_i == patches->inq_dim_i() - 1)
		    grow_col = FALSE;
	    }
	} // if

    } while (grow_row || grow_col);

    // Now, if any patches were combined, mark them as such
    if ((start_i != end_i) || (start_j != end_j)) {

	for (i = start_i; i <= end_i; i++) {
	    patches->goto_elem (i, start_j);
	    for (j = start_j; j <= end_j; j++) {
		(*patches)().param->set_combined (TRUE);
		patches->goto_next();
	    }
	}

	// Set the current patch pointer to the first patch in the block.
	// In case gcache mode is COMBINED, triangles etc. will not be
	// stored and will be sent directly for rendering
//	XglNuSurfGcache::set_curr_patch (& (*patches)(start_i, start_j));

	// "Tessellate" the combined patches.  This has to be done
	// at Phase I because a patch has no knowledge of other
	// patches.
	tessellate_combined (start_i, start_j, end_i, end_j);
    }
}



//
// Display the corner points of the combined patch as 
// specified by the bottom left and upper right indices.
//

void
XglNuPcPatch::tessellate_combined (int start_i, int start_j,
				   int end_i, int end_j)
{
   XglNuOutPoint outpoints[4];
   XglNuPatch *corpatch[4];
   XglNuOutPoint *out_pt = outpoints;

   // bottom-left corner

   corpatch[0] = & (*patches)(start_i, start_j);
   XglNuOutPoint::set_patch (corpatch[0]);
   XglNuCtrlPatch *curpatch = corpatch[0]->ctrl;
   XglNuBasisBiBez *ctrl = curpatch->inq_comb_ctrl ();
   ctrl->set_pt_dim_rat();

   XglNuPoint *corner, *flank1, *flank2;
   
   out_pt->set_param (0., 0.);
   corner = &(*ctrl)(0,0);
   flank1 = &(*ctrl)(1,0);
   flank2 = &(*ctrl)(0,1);
   curpatch->eval_corner (*corner, *flank1, *flank2, *out_pt);
   out_pt++;

   
   // bottom-right corner

   corpatch[1] = & (*patches)(end_i, start_j);
   XglNuOutPoint::set_patch (corpatch[0]);
   curpatch = corpatch[1]->ctrl;
   ctrl = curpatch->inq_comb_ctrl ();

   out_pt->set_param (1., 0.);
   corner = &(*ctrl)(ctrl->u_order()-1,0);
   flank1 = &(*ctrl)(ctrl->u_order()-1,1);
   flank2 = &(*ctrl)(ctrl->u_order()-2,0);
   curpatch->eval_corner (*corner, *flank1, *flank2, *out_pt);
   out_pt++;

   
   // top-left corner

   corpatch[2] = & (*patches)(start_i, end_j);
   XglNuOutPoint::set_patch (corpatch[0]);
   curpatch = corpatch[2]->ctrl;
   ctrl = curpatch->inq_comb_ctrl ();

   out_pt->set_param (0., 1.);
   corner = &(*ctrl)(0,ctrl->v_order()-1);
   flank1 = &(*ctrl)(0,ctrl->v_order()-2);
   flank2 = &(*ctrl)(0,ctrl->v_order()-1);
   curpatch->eval_corner (*corner, *flank1, *flank2, *out_pt);
   out_pt++;
   

   // top-right corner

   corpatch[3] = & (*patches)(end_i, end_j);
   XglNuOutPoint::set_patch (corpatch[0]);
   curpatch = corpatch[3]->ctrl;
   ctrl = curpatch->inq_comb_ctrl ();

   out_pt->set_param (1., 1.);
   corner = &(*ctrl)(ctrl->u_order()-1, ctrl->v_order()-1);
   flank1 = &(*ctrl)(ctrl->u_order()-2, ctrl->v_order()-1);
   flank2 = &(*ctrl)(ctrl->u_order()-1, ctrl->v_order()-2);
   curpatch->eval_corner (*corner, *flank1, *flank2, *out_pt);


   // Send the 4 points as a quadmesh

   // If gcache mode is COMBINED, send directly to rendering
   if (CONTEXT->inq_gc_mode() == XGL_NU_GCACHE_COMBINED)
      XglNuTessGcache::set_curr_gcache (NULL);
   else
      XglNuTessGcache::set_curr_gcache (corpatch[0]->inq_gcache());
   
   // Set flags for whether quadmesh is on B-spline boundaries
   // Do not show edges if there is trimming -- it is ignored anyway!
   Xgl_nu_edge_flag border_edge[4];
   border_edge[XGL_NU_LEFT]   = (!is_trimmed && (start_i == 0)) ?
       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL;
   border_edge[XGL_NU_RIGHT]  = (!is_trimmed &&
				 (end_i == patches->inq_dim_i()-1)) ?
       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL;
   border_edge[XGL_NU_BOTTOM] = (!is_trimmed && (start_j == 0)) ?
       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL;
   border_edge[XGL_NU_TOP]    = (!is_trimmed &&
				 (end_j == patches->inq_dim_j()-1)) ?
       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL;
   
   // Set view flags to test everything
   QUADMESH->set_viewflags (XGLI_PROCESS_FLAG_ALL);
   GENTRISTRIP->set_viewflags (XGLI_PROCESS_FLAG_ALL);
   WIREFRAME->set_viewflags (XGLI_PROCESS_FLAG_ALL);
   
   QUADMESH->init_proc (2, 2, border_edge);
   
   for (int i=0; i < 4; i++) {
      XglNuOutPoint::set_patch (corpatch[i]);
      outpoints[i].send_quadmesh();
   }

#ifdef XGL_DBG_NURBS
   // Draw the combined regions
   XglNuPatch& bot_left = (*patches)(start_i, start_j);
   XglNuPatch& top_right = (*patches)(end_i, end_j);
   
   NURBSDEBUG->patch_combine_draw (bot_left.param, top_right.param);
#endif
   
} 



