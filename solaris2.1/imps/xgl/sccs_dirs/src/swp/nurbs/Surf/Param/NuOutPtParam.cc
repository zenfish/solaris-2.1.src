/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuOutPtParam.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuOutPtParam.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Feb 26 14:38:25 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 17:43:01 1992 by Srikanth Subramaniam
 *
 * Parameter space implementation of XglNuOutPtArr class and its derived
 * classes: XglNuOutPtRow and XglNuOutPtCol
 *
 * Each XglNuOutPoint stores the parameter space point, and the object space
 * point (and normal). In these routines, the paramter space points of the
 * OutPoints are set.
 *
 * The OutPointArr.h file is in Surf/Eval directory
 *
 ************************************************************************/

// includes

#include "NuWireFrame.h"
#include "NuOutPtArr.h"
#include "NuGenTriStrip.h"
#include "NuStickyLines.h"
#include "NuContext.h"



// 
// Return direction (U or V)
// 

Xgl_nu_uv_dir
XglNuOutPtRow::uv_dir()
{
   return XGL_NU_U_DIR;
}

Xgl_nu_uv_dir
XglNuOutPtCol::uv_dir()
{
   return XGL_NU_V_DIR;
}


// 
// Set the parameter points of a row/column,
// given the iso value, the # steps from
// 0 to 1, and the start and end row indices
//

void
XglNuOutPtRow::set_param (int nsteps, float iso_val1,
			  int start1 /* = -1 */, int end1 /* = -1 */)
			  
{

   set_dim (nsteps+1);
   mid = inq_dim() / 2;
   dim_is_odd = (inq_dim() % 2 != 0);

   iso_val = iso_val1;
   has_sticky = FALSE;
       
   if (start1 == -1) {
      start = 0;
      end = nsteps;
   }
   else {
      start = start1;
      end = end1;
   }
   
   step = 1./nsteps;
   float curr_val = start * step;

   FOR_ARRAY_RANGE (THIS, start, end) {
      
      THIS().param_pt.x = curr_val;
      THIS().param_pt.y = iso_val;
      curr_val += step;

   } END_FOR_ARRAY

} // Row::set_param





void
XglNuOutPtCol::set_param (int nsteps, float iso_val1, /* = 0. */
			int start1 /* = -1 */, int end1 /* = -1 */) 	  
{

   set_dim (nsteps+1);
   mid = inq_dim() / 2;
   dim_is_odd = (inq_dim() % 2 != 0);

   iso_val = iso_val1;
   has_sticky = FALSE;
   
   if (start1 == -1) {
      start = 0;
      end = nsteps;
   }
   else {
      start = start1;
      end = end1;
   }
   
   step = 1./nsteps;
   
   float curr_val = start * step;

   FOR_ARRAY_RANGE (THIS, start, end) {
      
      THIS().param_pt.x = iso_val;
      THIS().param_pt.y = curr_val;
      curr_val += step;
      
   } END_FOR_ARRAY

} // Col::set_param






// 
// Set the param values, given the iso value and the XglNuStickyLines object.
// The param values are set by querying the XglNuStickyLines object.
//

void
XglNuOutPtRow::set_param (int nsteps, XglNuStickyLines& sticky,
			  float iso_val1 /* = 0. */)
{

   if (! sticky.inq_exists()) {
      set_param (nsteps, iso_val);
      return;
   }

   has_sticky = TRUE;
   
   step = 1./nsteps;
   iso_val = iso_val1;
   
   sticky.init_u (0., 1., step);

   // Set an approximate dimension
   set_dim (sticky.inq_total_num_u());
   
   start = 0;
   
   float u;
   Xgl_boolean is_sticky_line, dummy;
   goto_elem (start);
   for (register int i = start;
	sticky.get_next_u (u, is_sticky_line, dummy) == TRUE;
	i++, goto_next()) {

      THIS().param_pt.x = u;
      THIS().param_pt.y = iso_val;
      THIS().is_sticky = is_sticky_line;
   }

   end = i-1;

   // Set the correct dimension
   set_dim (end+1);
}




// 
// Set the iso-value of a row.
// 

void
XglNuOutPtRow::set_v (float v)
{
   iso_val = v;

   FOR_ARRAY_RANGE (THIS, start, end)
      THIS().param_pt.y = v;

   END_FOR_ARRAY
}


//
// Set limits
//

void
XglNuOutPtRow::set_limits (int start1, int end1)
{
   start = start1;
   end = end1;
}




// 
// Perform adjacency strip triangulation. Assume that THIS is the outer row.
// The outer row has the smaller step size. The algorithm ensure that a
// "healthy" triangulation is done. The SendA/B mechanism is used by sending
// points on the outer row using sendA, and the points on the inner row
// using sendB
// Note that depending on the position of the adj strip (XGL_NU_TOP, XGL_NU_LEFT, etc), the
// calling routine has to pass the correct flag so that the triangles do not
// back face
//

void
XglNuOutPtRowCol::adjacency_strip (XglNuOutPtRowCol *inner,
				   Xgl_nu_uv_dir uv_dir,
				   Xgl_boolean a_b_new_cw_flag,
				   Xgl_nu_edge_flag start_edge,
				   Xgl_nu_edge_flag end_edge,
				   Xgl_nu_edge_flag outer_edge,
				   Xgl_nu_edge_flag inner_edge)

{
   
   XglNuOutPtRowCol *outer = this;

   // Outer row should have a smaller step size than the inner one
   if (outer->step > inner->step)
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR,
		    "XglNuOutPtRowCol::adjacency_strip",
		    "Step size should be smaller");
   
   
   // Set the direction for XglNuGenTriStrip so that there is no back-facing
   GENTRISTRIP->init_proc (a_b_new_cw_flag);

   
   // Limit at which TriStrip is done instead of Tristar
   float limit = (inner->step - outer->step) / 2. +
                  inner->start * inner->step;

   // Reset start and end edges to INTERNAL if inner row does not start/end
   // on left/right border
   if (inner->start > 0)
       start_edge = XGL_NU_EDGE_INTERNAL;
   if (inner->end < inner->inq_dim()-1)
       end_edge = XGL_NU_EDGE_INTERNAL;

   
   // Send first two points on either row
   
   int rowA_ix = outer->start, rowB_ix = inner->start;
   
   (*outer)(rowA_ix++).send (XGL_NU_GTS_SEND_A,
			     XGL_NU_EDGE_INTERNAL, XGL_NU_EDGE_INTERNAL);
   (*inner)(rowB_ix++).send (XGL_NU_GTS_SEND_B,
			     XGL_NU_EDGE_INTERNAL, start_edge);
   
   
   for ( ; rowA_ix <= outer->end-1; rowA_ix++ ) {

      // Send point on outer row
      (*outer)(rowA_ix).send (XGL_NU_GTS_SEND_A,
			      outer_edge, XGL_NU_EDGE_INTERNAL);

      float &curr_val = (uv_dir == XGL_NU_U_DIR) ?
	  (*outer)(rowA_ix).inq_u() : (*outer)(rowA_ix).inq_v();
      
      if (curr_val > limit) {
	 
	 // Tri-Strip: send a point on interior row (B)
	 if (rowB_ix <= inner->end)
	    (*inner)(rowB_ix++).send (XGL_NU_GTS_SEND_B,
				      inner_edge, XGL_NU_EDGE_INTERNAL);
	 
	 limit += inner->step;
	 
      } // if rowA's val > limit
      

   } // for each point in rowA
   
   // Send last point on outer row
   (*outer)(rowA_ix).send (XGL_NU_GTS_SEND_A, outer_edge, end_edge);

   
   GENTRISTRIP->submit_proc ();

   
} // adjacency strip




// 
// Send an entire row to a quadmesh
// 

void
XglNuOutPtRow::send_quadmesh ()
{
   FOR_ARRAY_RANGE (THIS, start, end)
      THIS().send_quadmesh ();
   END_FOR_ARRAY
}



// 
// Given another row, send a triangle strip by alternately sending points
// on either row
//

void
XglNuOutPtRow::send_tristrip (XglNuOutPtRow *bot_row)

{
   XglNuOutPtRow *top_row = this;

   GENTRISTRIP->init_proc (TRUE);

   top_row->goto_first();
   bot_row->goto_first();
   for (register int i = start; i <= end;
	i++, top_row->goto_next(), bot_row->goto_next()) {

      (*top_row)().send (XGL_NU_GTS_SEND_B);
      (*bot_row)().send (XGL_NU_GTS_SEND_A);
   }

   GENTRISTRIP->submit_proc ();
}




// 
// Draw an isoparametric line, by sending all points in the row to
// the XglNuWireFrame object
//

void
XglNuOutPtRow::send_wireframe_row ()
{

   WIREFRAME->init (end - start + 1);

   FOR_ARRAY_RANGE (THIS, start, end)
       WIREFRAME->send (THIS());
   END_FOR_ARRAY
   
}




// 
// Given two rows, draw all sticky columns between them.
// 

void
XglNuOutPtRow::send_wireframe_col_range(XglNuOutPtRow *other,
				      int wire_start, int wire_end)
{
   
   this->goto_elem (wire_start);
   other->goto_elem (wire_start);
   for (register int i = wire_start; i <= wire_end;
	i++, this->goto_next(), other->goto_next()) {

       if ((*this)().is_sticky) {
	  WIREFRAME->init (2);
	  WIREFRAME->send ((*this)());
	  WIREFRAME->send ((*other)());
       }
    }
			   
}


void
XglNuOutPtRow::send_wireframe_col (XglNuOutPtRow *other_row)
{
   send_wireframe_col_range (other_row, start, end);
}








