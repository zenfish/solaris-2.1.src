/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuParamPaTiny.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuParamPaTiny.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 13:36:34 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 11:14:01 1992 by Srikanth Subramaniam
 *
 * Special methods for untrimmed patch tessellation.
 *
 * These include methods for 1X1, and special case adjacency.
 *
 ************************************************************************/

#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuOutPtArr.h"
#include "NuGenTriStrip.h"
#include "NuQuadMesh.h"




//
// Special case of 1x1 patch.
// A patch is classified as "1X1" if both steps sizes are 1, and there are
// no adjacency strips or sticky lines. In this case, the corner control
// points are transformed to LC (remember that for 1X1 patches, the control
// points have not been transformed yet) and evaluated, and the patch is
// rendered as a quadrilateral.
//
// The ctrl points of this patch were
// not transformed to LC; so that tessellation takes place in MC.
// The resulting points are the transformed to LC via E.
//

void
XglNuParamPatch::tessellate_1X1 ()
{

   XglNuOutPoint outpoints[4];

   // Evaluate the four corner points
   parent->ctrl->eval_1X1 (outpoints);

   // Send them as a quadmesh

   QUADMESH->init_proc (2, 2, border_edge);
   for (int i=0; i < 4; i++)
       outpoints[i].send_quadmesh();
   
}


//
// If a patch has one of the step sizes 1, then it presents special
// problems for adjacency with the neighbors, because the general adjacency
// strip algorithm can no longer be used.
// We do special handling in these cases:
// If the U step is 1, and there is adjacency in the left or right borders,
// or if the V step is 1, and there is adjacency in the top or bottom
// borders, render a quadmesh, or an adjacency strip (Figure b)
// that spans the whole patch.
//

void
XglNuParamPatch::tessellate_one_strip_adj (Xgl_boolean u_aligned)
{
   
    int nsteps1, nsteps2;
    STATIC_ARRAY (XglNuOutPtRow, row1);
    STATIC_ARRAY (XglNuOutPtRow, row2);
    XglNuOutPtRow *quad_row1 = &row1;
    XglNuOutPtRow *quad_row2 = &row2;
    
    
    if (u_aligned) {

        // Get the number of steps
        nsteps1 = (adj_exists[XGL_NU_LEFT]) ? neighbor_nsteps[XGL_NU_LEFT] : v_nsteps;
        nsteps2 = (adj_exists[XGL_NU_RIGHT]) ? neighbor_nsteps[XGL_NU_RIGHT] : v_nsteps;

	// # steps are equal: do quadmesh
	
	if (nsteps1 == nsteps2) {

	    QUADMESH->init_proc (2, nsteps1 + 1, border_edge);
	    quad_row1->set_param (1, 0.);
	    quad_row2->set_param (1, 0.);
	    
	    float v = 0.0;
	    v_step = 1.0 / nsteps1;
	    for (int i = 0; i <= nsteps1; i++, v += v_step) {
		quad_row1->set_v (v);
		parent->ctrl->eval (quad_row1);
		quad_row1->send_quadmesh();

		SWAP (XglNuOutPtRow *, quad_row1, quad_row2);
	    }

	}

	// # steps are not equal. Do adjacency strip

	else {	   

	   STATIC_ARRAY (XglNuOutPtCol, left_col);
	   STATIC_ARRAY (XglNuOutPtCol, right_col);
	   
	    if (nsteps1 > nsteps2) {
	       
	       right_col.set_param (nsteps2, 1.0);
	       parent->ctrl->eval (&right_col);
	       
	       adjacency_strip (XGL_NU_LEFT, &left_col, &right_col, TRUE);
	    }
	    
	    else {

	       left_col.set_param (nsteps1, 0.0);
	       parent->ctrl->eval (&left_col);

	       adjacency_strip (XGL_NU_RIGHT, &right_col, &left_col, TRUE);
	    }

	 }

     }

	
    else {		// v_aligned

        // Get the number of steps
        nsteps1 = (adj_exists[XGL_NU_BOTTOM]) ? neighbor_nsteps[XGL_NU_BOTTOM] : u_nsteps;
        nsteps2 = (adj_exists[XGL_NU_TOP]) ? neighbor_nsteps[XGL_NU_TOP] : u_nsteps;

	// # steps are equal. Do quadmesh
	
	if (nsteps1 == nsteps2) {

	    QUADMESH->init_proc (nsteps1 + 1, 2, border_edge);
	    quad_row1->set_param (nsteps1, 0.);
	    parent->ctrl->eval (quad_row1);
	    quad_row1->send_quadmesh();

	    quad_row2->set_param (nsteps1, 1.);
	    parent->ctrl->eval (quad_row2);
	    quad_row2->send_quadmesh();
	}

	// # steps not equal. Do adjacency strip
	
	else {
	   
	   STATIC_ARRAY (XglNuOutPtRow, bottom_row);
	   STATIC_ARRAY (XglNuOutPtRow, top_row);
	   
	   if (nsteps1 > nsteps2) {
	      
	      top_row.set_param (nsteps2, 1.0);
	      parent->ctrl->eval (&top_row);
	      adjacency_strip (XGL_NU_BOTTOM, &bottom_row, &top_row, TRUE);
	   }
	   
	   else {
	      bottom_row.set_param (nsteps1, 0.0);
	      parent->ctrl->eval (&bottom_row);
	      adjacency_strip (XGL_NU_TOP, &top_row, &bottom_row, TRUE);
	   }
	}

	
     } // v_aligned
	
}
  


// 
// If there is adjacency in both U and V, evaluate the patch in the center
// and connect it to all the required vertices in a star formation
//


void
XglNuParamPatch::tessellate_center_adj ()
{

   GENTRISTRIP->init_proc (TRUE);
   
   // Compute and send the midpoint
   XglNuOutPoint midp;
   parent->ctrl->eval_midpoint (u_nsteps, v_nsteps, midp);
   midp.send (XGL_NU_GTS_SEND_A);

   // Send points on 4 borders in a clockwise order
   STATIC_ARRAY (XglNuOutPtRow, outrow);
   STATIC_ARRAY (XglNuOutPtCol, outcol);
   
   int numsteps;
   
   // Evaluate the XGL_NU_LEFT column
   numsteps = (adj_exists[XGL_NU_LEFT]) ?
       neighbor_nsteps[XGL_NU_LEFT] : v_nsteps;
   outcol.set_param (numsteps, 0.0);
   parent->ctrl->eval (&outcol);
   
   // Send XGL_NU_LEFT column
   outcol.goto_first ();
   for (register int i = 0; i <= numsteps; i++, outcol.goto_next())
       outcol().send (XGL_NU_GTS_SEND_B, border_edge[XGL_NU_LEFT]);
   
   // Evaluate the XGL_NU_TOP row
   numsteps = (adj_exists[XGL_NU_TOP]) ?
       neighbor_nsteps[XGL_NU_TOP] : u_nsteps;
   outrow.set_param (numsteps, 1.0, 1, numsteps);
   parent->ctrl->eval (&outrow);
   
   // Send XGL_NU_TOP row
   outrow.goto_first ();
   outrow.goto_next();
   for (i = 1; i <= numsteps; i++, outrow.goto_next())
       outrow().send (XGL_NU_GTS_SEND_B, border_edge[XGL_NU_TOP]);
   
   // Evaluate the XGL_NU_RIGHT column
   numsteps = (adj_exists[XGL_NU_RIGHT]) ?
       neighbor_nsteps[XGL_NU_RIGHT] : v_nsteps;
   outcol.set_param (numsteps, 1., 0, numsteps - 1);
   parent->ctrl->eval (&outcol);

   
   // Send XGL_NU_RIGHT column
   outcol.goto_last();
   outcol.goto_prev();
   for (i = numsteps - 1; i >= 0; i--, outcol.goto_prev())
       outcol().send (XGL_NU_GTS_SEND_B, border_edge[XGL_NU_RIGHT]);
   
   // Evaluate the XGL_NU_BOTTOM row
   numsteps = (adj_exists[XGL_NU_BOTTOM]) ?
       neighbor_nsteps[XGL_NU_BOTTOM] : u_nsteps;
   outrow.set_param (numsteps, 0., 0, numsteps - 1);
   parent->ctrl->eval (&outrow);
   
   // Send XGL_NU_BOTTOM row
   outrow.goto_last();
   outrow.goto_prev();
   for (i = numsteps - 1; i >= 0; i--, outrow.goto_prev())
       outrow().send (XGL_NU_GTS_SEND_B, border_edge[XGL_NU_BOTTOM]);

   
   GENTRISTRIP->submit_proc ();
   
}



