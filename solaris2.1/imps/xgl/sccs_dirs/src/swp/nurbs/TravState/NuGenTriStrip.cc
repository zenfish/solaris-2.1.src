/************************************************************************
 *
 * File: NuGenTriStrip.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  7 18:53:51 1992 by Leon Shirman
 * Last Modified: Thu Aug 27 15:42:25 1992 by Srikanth Subramaniam
 *
 * Routines for special handling of silhouette edges in tristrip.
 * A tristrip is traversed until a triangle needs to be subdivided.
 * Then, accumulated portion of the strip is sent, subdivided triangle
 * is sent as one tristrip, and the new one is started.
 *
 ************************************************************************/

#ident "@(#)NuGenTriStrip.cc	1.16 92/10/23 SMI"

// includes
#include "NuGenTriStrip.h"
#include "NuContext.h"
#include "Isqrt.h"




// 
// Ctr
// 

XglNuGenTriStrip::XglNuGenTriStrip ()
   : a_b_new_cw_flag (TRUE), view_flags (XGLI_PROCESS_FLAG_ALL),
     do_silh (FALSE), prev_silh (FALSE),
     do_degen (FALSE)
{
}


XglNuGenTriStrip::~XglNuGenTriStrip ()
{
}



// 
// Initialize a strip. This calls the derived class::init
// 

void
XglNuGenTriStrip::init_proc (Xgl_boolean a_b_new_cw_flag1)
{
   a_b_new_cw_flag = a_b_new_cw_flag1;
   
   // Initialize degen
   do_degen = (CONTEXT->do_lighting() && XglNuOutPoint::inq_degen());

   // Initialize silhouettes
   
   if (CONTEXT->do_silh_edge() &&
       (CONTEXT->inq_gc_mode() != XGL_NU_GCACHE_STATIC) &&
       (view_flags & XGLI_PROCESS_FLAG_SIL_EDGE)) {

      do_silh = TRUE;
      prev_silh = TRUE;
   }
   else {
      do_silh = FALSE;
      init (a_b_new_cw_flag);
   }

   
   // Initialize if either degen or silhouettes
   
   if (do_silh || do_degen) {
      do_silh_or_degen = TRUE;
      count = 0;
      last_op[0] = XGL_NU_GTS_SEND_A;
      last_op[1] = XGL_NU_GTS_SEND_B;
   }
   else
       do_silh_or_degen = FALSE;
       
} // init_proc




// 
// Submit a strip
// 

void
XglNuGenTriStrip::submit_proc ()
{
   if (! prev_silh)
      submit ();
}




// 
// Send point by processing for invalid normals (due to patch degeneracies),
// or call send_proc (which will either process silhouettes and send, or send
// directly)
//

void
XglNuGenTriStrip::send_silh_or_degen (Xgl_nu_gts_op op,
				      XglNuOutPoint& out_pt,
				      Xgl_pt_f2d& uv_pt,
				      Xgl_nu_edge_flag edge_flag,
				      Xgl_nu_edge_flag other_edge_flag)
{

   if (do_degen)
       send_degen (op, out_pt, uv_pt, edge_flag, other_edge_flag);
   
   else if (do_silh)
       send_silh (op, out_pt, uv_pt, edge_flag, other_edge_flag);

   save_pt (op, out_pt, uv_pt, edge_flag, other_edge_flag);
   count++;

}




// 
// Store current point, so it can be used either for silhouette or degen
// processing
// 

void
XglNuGenTriStrip::save_pt (Xgl_nu_gts_op op,
			   XglNuOutPoint& out_pt,
			   Xgl_pt_f2d& uv_pt,
			   Xgl_nu_edge_flag /*edge_flag*/,
			   Xgl_nu_edge_flag other_edge_flag)

{
   int last_ix = (op == last_op[0]) ? 0 : 1;

   last_op[last_ix] = op;
   last_pt[last_ix] = out_pt;
   last_uv[last_ix] = uv_pt;
   
   last_a_b_edge = other_edge_flag;

}

   


// 
// Process a point for silhouette edges.
// 

void
XglNuGenTriStrip::send_silh (Xgl_nu_gts_op op,
			     XglNuOutPoint& out_pt,
			     Xgl_pt_f2d& uv_pt,
			     Xgl_nu_edge_flag edge_flag,
			     Xgl_nu_edge_flag other_edge_flag)
{
   if (count < 2) return;

   
   XglNuOutPoint *last_ptr[3];
   Xgl_pt_f2d *uv_ptr[3];
   

   // Store the current point and edge flags into arrays
   Xgl_boolean edge_on[3];
   
   edge_on[0] = (last_a_b_edge == XGL_NU_EDGE_EXTERNAL_ON) ?
       TRUE : FALSE;
   if (op == last_op[0]) {
      edge_on[1] = (other_edge_flag == XGL_NU_EDGE_EXTERNAL_ON) ?
          TRUE : FALSE;
      edge_on[2] = (edge_flag == XGL_NU_EDGE_EXTERNAL_ON) ?
          TRUE : FALSE;
   }
   else {
      edge_on[1] = (edge_flag == XGL_NU_EDGE_EXTERNAL_ON) ?
          TRUE : FALSE;
      edge_on[2] = (other_edge_flag == XGL_NU_EDGE_EXTERNAL_ON) ?
          TRUE : FALSE;
   }

   // Set up the pointer arrays
   last_ptr[0] = &last_pt[0];
   last_ptr[1] = &last_pt[1];
   last_ptr[2] = &out_pt;
   uv_ptr[0] = &last_uv[0];
   uv_ptr[1] = &last_uv[1];
   uv_ptr[2] = &uv_pt;

   // Test if silh crosses the edges

   if (count == 2) {
      sil_cross[0] = silh_interp (last_pt[0], last_pt[1], sil_pt[0],
				  last_uv[0], last_uv[1], sil_uv[0]);
   }
   
   sil_cross[1] = silh_interp (last_pt[1], out_pt, sil_pt[1],
			       last_uv[1], uv_pt, sil_uv[1]);
   sil_cross[2] = silh_interp (out_pt, last_pt[0], sil_pt[2],
			       uv_pt, last_uv[0], sil_uv[2]);
   
   Xgl_boolean triang_split = FALSE;
   if (sil_cross[0] || sil_cross[1] || sil_cross[2])
      triang_split = process_silh (last_ptr, uv_ptr, edge_on, last_op[0]);

   if (triang_split) {
      prev_silh = TRUE;
      count = 1;
   }
   else {
      
      if (count == 2) {
	 
	 // Send the first 2 points
	 init (a_b_new_cw_flag);
	 send (last_op[0], last_pt[0], last_uv[0]);
	 send (last_op[1], last_pt[1], last_uv[1],
	       XGL_NU_EDGE_INTERNAL, last_a_b_edge);
      }
      
      // Send the current point
      send (op, out_pt, uv_pt, edge_flag, other_edge_flag);
      
      prev_silh = FALSE;
   }

   
   // Store the current point -- replace the proper index

   if (op == last_op[0]) {
      if (sil_cross[0] = sil_cross[1]) {
	 sil_pt[0] = sil_pt[1];
	 sil_uv[0] = sil_uv[1];
      }
   }
   else {
      if (sil_cross[0] = sil_cross[2]) {
	 sil_pt[0] = sil_pt[2];
	 sil_uv[0] = sil_uv[2];
      }
   }

      
} // send_silh





// 
// Compute normals for points that have an invalid normal because of
// patch degeneracies.
//

void
XglNuGenTriStrip::send_degen (Xgl_nu_gts_op op,
			     XglNuOutPoint& out_pt,
			     Xgl_pt_f2d& uv_pt,
			     Xgl_nu_edge_flag edge_flag,
			     Xgl_nu_edge_flag other_edge_flag)
{

   if (count < 2) return;
   

   // Take the current 3 points. Find how many invalid normals
   int num_invalid_norms = 0;
   if (last_pt[0].inq_normal_invalid()) num_invalid_norms++;
   if (last_pt[1].inq_normal_invalid()) num_invalid_norms++;
   if (out_pt.inq_normal_invalid())     num_invalid_norms++;

   // If exactly one invalid vertex normal, set it to facet normal
   // If more than one invalid vertex normal,
   // then the triangle will be degenerate, bcos at least two points
   // lie on a degeneracy and will coincide.
   // In that case, set invalid normals to third vertex normal

   if (num_invalid_norms > 0) {

      Xgl_pt_f3d facet_norm;

      if (num_invalid_norms == 1)
	  compute_facet_normal (out_pt, facet_norm);

      else {
	 if (! last_pt[0].inq_normal_invalid())
	     facet_norm = last_pt[0].inq_normal();
	 else if (! last_pt[1].inq_normal_invalid())
	     facet_norm = last_pt[1].inq_normal();
	 else
	     facet_norm = out_pt.inq_normal();
      }
	 
      
      if (last_pt[0].inq_normal_invalid())
	  last_pt[0].set_invalid_normal (facet_norm, TRUE);
      else if (last_pt[1].inq_normal_invalid())
	  last_pt[1].set_invalid_normal (facet_norm, TRUE);
      else if (out_pt.inq_normal_invalid())
	  out_pt.set_invalid_normal (facet_norm, TRUE);

   } // if at least one invalid norm

      

   // Send the point(s). If silhouettes, do further processing for that
   
   if (do_silh) {
       send_silh (op, out_pt, uv_pt, edge_flag, other_edge_flag);
    }

   else {

      // Send first two points

      if (count == 2) {
	 send (last_op[0], last_pt[0], last_uv[0]);
	 send (last_op[1], last_pt[1], last_uv[1],
	       XGL_NU_EDGE_INTERNAL, last_a_b_edge);
      }
      
      // Send curr pt
      send (op, out_pt, uv_pt, edge_flag, other_edge_flag);
   }
   

   // If there are more than one invalid normals, it is a degen triangle.
   // Start a new strip, so that vertex normal will be computed correctly
   // next time

   if (num_invalid_norms > 1) {
      submit();
      init (a_b_new_cw_flag);
      count = 1;
   }

   
} // send_degen
      
       



// 
// Compute the facet normal
// 

Xgl_boolean   
XglNuGenTriStrip::compute_facet_normal (XglNuOutPoint& out_pt,
					Xgl_pt_f3d& facet_norm)
{

   // Compute vectors B-A and B-New

   int A_ix = (last_op[0] == XGL_NU_GTS_SEND_A) ? 0 : 1;
   int B_ix = 1 - A_ix;

   Xgl_pt_f3d B_to_A, B_to_New;
   XGL_VECTOR_COMPUTE (last_pt[B_ix].inq_tess_pt(),
		       last_pt[A_ix].inq_tess_pt(), B_to_A);
   XGL_VECTOR_COMPUTE (last_pt[B_ix].inq_tess_pt(),
		       out_pt.inq_tess_pt(), B_to_New);

   // Depending on the flag, take the triangle face given by A, B
   // and New in clockwise order, or take the back face
   if (a_b_new_cw_flag)
       XGL_CROSS_PRODUCT (B_to_A, B_to_New, facet_norm);
   else
       XGL_CROSS_PRODUCT (B_to_New, B_to_A, facet_norm);

   
   XglIsqrt::normalize (facet_norm);
   return TRUE;

}

