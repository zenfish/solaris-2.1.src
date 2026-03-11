/************************************************************************
 *
 * File: NuQuadMesh.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  7 14:34:56 1992 by Leon Shirman
 * Last Modified: Wed Aug 19 11:53:27 1992 by Srikanth Subramaniam
 *
 * Routines for special handling of silhouette edges in quadmesh.
 * Basically, each quadmesh row is converted to a triangular strip,
 * which does actual silhouette processing
 *
 ************************************************************************/

#ident "@(#)NuQuadMesh.cc	1.11 92/10/23 SMI"

#include "NuQuadMesh.h"
#include "NuGenTriStrip.h"
#include "NuContext.h"


XglNuQuadMesh::XglNuQuadMesh ()
  : view_flags (XGLI_PROCESS_FLAG_ALL)
{
}

XglNuQuadMesh::~XglNuQuadMesh ()
{
}


void
XglNuQuadMesh::init_proc (int num_u1, int num_v1,
			  Xgl_nu_edge_flag border_edge1[4])
{
   if (CONTEXT->do_silh_edge() && (view_flags & XGLI_PROCESS_FLAG_SIL_EDGE)) {
   
      do_silh = TRUE;

      // Initialize temporary variables
      num_u = num_u1;
      num_v = num_v1;
      for (int i = 0; i < 4; i++)
	 border_edge[i] = border_edge1[i];
      count = 0;
      row_count = 0;
      row_pts.set_dim (num_u);
      uv_pts.set_dim (num_u);
   
   }
   else {
      do_silh = FALSE;
      init (num_u1, num_v1, border_edge1);
   }
}


void
XglNuQuadMesh::send_silh (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt)
{
   if (count < num_u) {

      if (row_count == 0) {

	 // Store current point into the array
	 row_pts (count) = out_pt;
	 uv_pts (count) = uv_pt;

	 count++;
	 return;
      }
   }
   
   else {     // count == num_u

      if (row_count == 0)

	 GENTRISTRIP->init_proc (TRUE);
      
      else if (row_count < num_v - 1) {

	 GENTRISTRIP->submit_proc ();
	 GENTRISTRIP->init_proc (TRUE);
      }

      else {  // last row
	  
	 GENTRISTRIP->submit_proc ();
	 return;
      }

      count = 0;
      row_count++;
   }      
   
   Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL;
   Xgl_nu_edge_flag other_edge_flag;
   
   if (row_count == 1)
       edge_flag = border_edge[XGL_NU_BOTTOM];
   
   GENTRISTRIP->send_proc (XGL_NU_GTS_SEND_A,
			   row_pts (count), uv_pts (count),
			   edge_flag, XGL_NU_EDGE_INTERNAL);
   
   edge_flag = other_edge_flag = XGL_NU_EDGE_INTERNAL;
   
   if (row_count == num_v - 1)
       edge_flag = border_edge[XGL_NU_TOP];
   
   if (count == 0)
       other_edge_flag = border_edge[XGL_NU_LEFT];
   else if (count == num_u - 1)
       other_edge_flag = border_edge[XGL_NU_RIGHT];
   
   GENTRISTRIP->send_proc (XGL_NU_GTS_SEND_B,
			   out_pt, uv_pt,
			   edge_flag, other_edge_flag);
   
   if (row_count < num_v - 1) {
      
      // Copy current point to the array
      row_pts (count) = out_pt;
      uv_pts (count) = uv_pt;
   }
   
   count++;


}
				 
