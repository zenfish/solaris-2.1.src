/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuParamPaAdj.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuParamPaAdj.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 12:47:54 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jul 14 10:52:01 1992 by Srikanth Subramaniam
 *
 * A non-trimmed patch consists of a regular rectangular region and upto
 * four adjacency strips with the neighbors.
 * 
 * If there is an adjacency strip at the bottom, evaluate and generate
 * it.  In this case, the bottom row will be evaluated using the
 * neighbor's step size.  Evaluate the regular region one row at a time.
 * For each row, store the extreme point(s) if needed, so that they can
 * be used in the inner column for generation of the XGL_NU_LEFT or XGL_NU_RIGHT
 * adjacency strips. The regular region can be rendered as a quadmesh, or
 * as triangle strips.  If there is a top adjacency strip, evaluate and
 * generate it.  If there are XGL_NU_LEFT or XGL_NU_RIGHT adjacency strips, evaluate
 * the outer column and generate the strip.  In a firmware implementation
 * (such as Leo), the maximum temporary storage required is four arrays
 * of points.
 *
 ************************************************************************/


// includes
#include "NuParamPatch.h"
#include "NuOutPtArr.h"
#include "NuQuadMesh.h"
#include "NuCtrlPatch.h"




// 
// Tessellation of general untrimmed patch
// 

void
XglNuParamPatch::tessellate_adj ()
{

   
   // Find out the extent of the regular region

   int nu_start = 0 + adj_exists[XGL_NU_LEFT];
   int nu_end = u_nsteps - adj_exists[XGL_NU_RIGHT];
   int nv_start = 0 + adj_exists[XGL_NU_BOTTOM];
   int nv_end = v_nsteps - adj_exists[XGL_NU_TOP];

   // Check whether the quadmesh is degenerate
   Xgl_boolean not_degen = ((nu_start < nu_end) && (nv_start < nv_end));


   // We need to maintain a few OutPointArrays.

   STATIC_ARRAY (XglNuOutPtRow, row1);
   STATIC_ARRAY (XglNuOutPtRow, row2);
   XglNuOutPtRow *quad_row1 = &row1;
   XglNuOutPtRow *quad_row2 = &row2;
   
   STATIC_ARRAY (XglNuOutPtRow, adj_row);
   STATIC_ARRAY (XglNuOutPtCol, left_inner_col);
   STATIC_ARRAY (XglNuOutPtCol, right_inner_col);
   STATIC_ARRAY (XglNuOutPtCol, adj_col);
      
   left_inner_col.set_param  (v_nsteps, 0., nv_start, nv_end);
   right_inner_col.set_param (v_nsteps, 0., nv_start, nv_end);

   
   // March in V direction from bottom to the top of the regular
   // region

   int left_inner_ix = nv_start,
       right_inner_ix = nv_start;


   // Evaluate the first row, and send adjacency strip (if any)
   
   float v = (adj_exists[XGL_NU_BOTTOM]) ? v_step : 0.;

   quad_row1->set_param (u_nsteps, v, nu_start, nu_end);
   quad_row2->set_param (u_nsteps, v, nu_start, nu_end);
   parent->ctrl->eval (quad_row1);
   
   if (adj_exists[XGL_NU_BOTTOM])
      adjacency_strip (XGL_NU_BOTTOM, &adj_row, quad_row1);


   // Send the quadmesh points, storing end points into the side
   // adjacency rows (if any)
   // Make sure we don't send degenerate quadmeshes
   
   Xgl_nu_edge_flag quad_edge[4];
   ARRCPY (Xgl_nu_edge_flag, 4, quad_edge, border_edge);
   for (int i=0; i < 4; i++)
       if (adj_exists[i]) quad_edge[i] = XGL_NU_EDGE_INTERNAL;
   
   if (not_degen)
      QUADMESH->init_proc (nu_end - nu_start + 1, nv_end - nv_start + 1,
		           quad_edge);


   int nv = nv_start;
   while (1) {

      // March in U direction and evaluate a row
      // If LEFT / RIGHT adjacencies exist, insert first / last points
      // of regular quadmesh into the internal point list for the adj strip
      
      // Send the whole row to the Quadmesh
      
      if (not_degen)
	  quad_row1->send_quadmesh();
	  
      if (adj_exists[XGL_NU_LEFT])
	  left_inner_col(left_inner_ix++) = (*quad_row1)(nu_start);
      if (adj_exists[XGL_NU_RIGHT])
	  right_inner_col(right_inner_ix++) = (*quad_row1)(nu_end);

      if (nv == nv_end) break;
      else {
	  nv++;
	  v += v_step;

	  SWAP (XglNuOutPtRow *, quad_row1, quad_row2);
	  quad_row1->set_v (v);
	  parent->ctrl->eval (quad_row1);
       }
      
   } // for every row in regular quad mesh

   
   // If top strip is an adjacency strip, compute the top row
   // according to the neighbor's step size.
   // Triangulate and send the top adjacency strip

   if (adj_exists[XGL_NU_TOP]) 
      adjacency_strip (XGL_NU_TOP, &adj_row, quad_row1);

   
   // Triangulate the LEFT and RIGHT adjacency strips if they exist. 
   // Compute the external row based on neighbor's step size. The internal
   // row is a by-product of evaluating the quadmesh

   if (adj_exists[XGL_NU_LEFT])
       adjacency_strip (XGL_NU_LEFT, &adj_col, &left_inner_col);
   if (adj_exists[XGL_NU_RIGHT]) 
       adjacency_strip (XGL_NU_RIGHT, &adj_col, &right_inner_col);

} // tessellate_adj






// 
// Generate an adjacency strip. Set up for the particular type of
// adjacency strip (XGL_NU_TOP, XGL_NU_BOTTOM, ..), evaluate the outer row
// and call the general adj strip method
//

void
XglNuParamPatch::adjacency_strip (Xgl_nu_border_tp border,
				  XglNuOutPtRowCol *outer,
				  XglNuOutPtRowCol *inner,
				  Xgl_boolean is_one_strip /* = FALSE */)

{

   // Standard info for the 4 borders:
   //    XGL_NU_LEFT    XGL_NU_RIGHT   XGL_NU_TOP     XGL_NU_BOTTOM

   static Xgl_nu_uv_dir uv_dir[4] =
       { XGL_NU_V_DIR,  XGL_NU_V_DIR,  XGL_NU_U_DIR,  XGL_NU_U_DIR };

   static float iso_val[4] =
       { 0.,            1.,            1.,            0.    };

   static Xgl_boolean a_b_new_cw_flag[4] =
       { FALSE,         TRUE,          FALSE,         TRUE   };

   static Xgl_nu_border_tp start_side[4] =
       { XGL_NU_BOTTOM, XGL_NU_BOTTOM, XGL_NU_LEFT,   XGL_NU_LEFT  };

   static Xgl_nu_border_tp end_side[4] =
       { XGL_NU_TOP,    XGL_NU_TOP,    XGL_NU_RIGHT,  XGL_NU_RIGHT };

   static Xgl_nu_border_tp XGL_NU_OPP_SIDE[4] =
       { XGL_NU_RIGHT,  XGL_NU_LEFT,   XGL_NU_BOTTOM, XGL_NU_TOP   };
   
   
   // Compute the outer row (or column)
   outer->set_param (neighbor_nsteps[border], iso_val[border]);
   parent->ctrl->eval (outer);


   // Create the adjacency strip. Given it edge flags for the four sides
   // of the adj strip (in case the adj strip is on the boundar(ies) of
   // an untrimmed B-spline)

   Xgl_nu_edge_flag start_edge = border_edge [start_side[border]];
   Xgl_nu_edge_flag end_edge   = border_edge [end_side[border]];
   Xgl_nu_edge_flag outer_edge = border_edge [border];
   Xgl_nu_edge_flag inner_edge = (is_one_strip) ?
       border_edge[XGL_NU_OPP_SIDE[border]] : XGL_NU_EDGE_INTERNAL;
   
   outer->adjacency_strip (inner, uv_dir[border], a_b_new_cw_flag[border],
			   start_edge, end_edge, outer_edge, inner_edge);

}

