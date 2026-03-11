/************************************************************************
 *
 * File: NuProcSilh.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jul  9 13:05:32 1992 by Leon Shirman
 * Last Modified: Fri Aug 21 13:03:51 1992 by Leon Shirman
 *
 * Silhouette edge processing in GenTriStrip
 *
 ************************************************************************/

#ident "@(#)NuProcSilh.cc	1.9 92/10/23 SMI"

#include "NuOutPoint.h"
#include "NuGenTriStrip.h"
#include "Isqrt.h"
#include "NuCtrlPatch.h"
#include "NuParamPatch.h"
#include "NuContext.h"

// Epsilon to check scalar products
static const float SIL_EPS = 0.001;

//
// Compute where the silhouette line crosses the edge.  Returns
// FALSE if no crossing, TRUE otherwise
//
Xgl_boolean
XglNuGenTriStrip::silh_interp (XglNuOutPoint& out_pt1,   // first point
			       XglNuOutPoint& out_pt2,   // second point
			       XglNuOutPoint& result,    // result
			       Xgl_pt_f2d& uv_pt1,       // same for uv
			       Xgl_pt_f2d& uv_pt2,
			       Xgl_pt_f2d& uv_res)
{
   Xgl_pt_f3d viewdir;
   
   // Compute the scalar products of point normals and view direction
   float scprod1 = out_pt1.inq_norm_dot_viewdir();
   if (scprod1 < -1.5) {

      CONTEXT->nurbsview->compute_viewdir (out_pt1.inq_tess_pt(), viewdir);
      scprod1 = out_pt1.compute_norm_dot_viewdir (viewdir);
   }
   
   float scprod2 = out_pt2.inq_norm_dot_viewdir();
   if (scprod2 < -1.5) {

      CONTEXT->nurbsview->compute_viewdir (out_pt2.inq_tess_pt(), viewdir);
      scprod2 = out_pt2.compute_norm_dot_viewdir (viewdir);
   }

   // Test if product is strictly greater than 0
   if ((scprod1 * scprod2 >= 0.0) &&
       (! XGL_IS_ZERO_EPS (scprod1, SIL_EPS)) &&
       (! XGL_IS_ZERO_EPS (scprod2, SIL_EPS))) {

      // No intersection
      return FALSE;
   }
   
   // Get the paramtric value of crossing with respect to [0,1]
   scprod1 = ABS (scprod1);
   scprod2 = ABS (scprod2);
   float t = scprod2 / (scprod1 + scprod2);
   float ot = 1.0 - t;

   // If this is from 1x1 or combined patches, just interpolate, else
   // compute the result
   XglNuPatch *patch = XglNuOutPoint::inq_patch();

   if (!patch->ctrl->inq_lc_transformed() || patch->param->inq_combined()) {

      Xgl_pt_f3d res_pt;
      Xgl_pt_f3d& tess_pt1 = out_pt1.inq_tess_pt();
      Xgl_pt_f3d& tess_pt2 = out_pt2.inq_tess_pt();
      
      res_pt.x = t * tess_pt1.x + ot * tess_pt2.x;
      res_pt.y = t * tess_pt1.y + ot * tess_pt2.y;
      res_pt.z = t * tess_pt1.z + ot * tess_pt2.z;
      result.set_tess (res_pt);
   }
   else {
      // Interpolate U and V values
      float interp_u = t * out_pt1.inq_u() + ot * out_pt2.inq_u();
      float interp_v = t * out_pt1.inq_v() + ot * out_pt2.inq_v();
      result.set_param (interp_u, interp_v);

      // Evaluate the new point.  Don't evaluate the normal.
      XglNuOutPoint::inq_patch()->ctrl->eval_pt_only (result);
   }

   // Interpolate the normal
   Xgl_pt_f3d normal;
   Xgl_pt_f3d& normal1 = out_pt1.inq_normal();
   Xgl_pt_f3d& normal2 = out_pt2.inq_normal();
      
   normal.x = t * normal1.x + ot * normal2.x;
   normal.y = t * normal1.y + ot * normal2.y;
   normal.z = t * normal1.z + ot * normal2.z;

   XglIsqrt::normalize (normal);
   result.set_normal (normal);

   // Finally, interpolate uv points
#ifndef XGL_DBG_NURBS
   if (CONTEXT->do_mapping())
#endif
   {
      uv_res.x = t * uv_pt1.x + ot * uv_pt2.x;
      uv_res.y = t * uv_pt1.y + ot * uv_pt2.y;
   }

   return TRUE;
}


//
// Process the silhouette edges.  Produce 1, 2, or 3 subtriangles
// Returns TRUE if subdivision takes place
//
Xgl_boolean
XglNuGenTriStrip::process_silh (XglNuOutPoint *pt[3],         // points
                                Xgl_pt_f2d *uv_pt[3],         // uv points
				Xgl_boolean edge_on[3],       // edge info
				Xgl_nu_gts_op first_op)       
{
   /*
   // Return if no crossings
   if ((sil_cross[0] == FALSE) && (sil_cross[1] == FALSE) &&
       (sil_cross[2] == FALSE))
      
      return FALSE;
   */
      
   Xgl_boolean is_on_silh[3];   // Is the vertex itlsef on the silh line?
   int ind[3];                  // Edge index if silh line crosses it
   int num_cross = 0;           // Number of crossings
   
   // Get the dot products of the point normals and view direction
   for (int i = 0; i < 3; i++) 
       is_on_silh[i] = XGL_IS_ZERO_EPS (pt[i]->inq_norm_dot_viewdir(),
					SIL_EPS);

   // Find if silhouette crosses triangle edges
   if ((!is_on_silh[0]) && (!is_on_silh[1]) && (sil_cross[0] != FALSE))
	 ind[num_cross++] = 0;
   if ((!is_on_silh[1]) && (!is_on_silh[2]) && (sil_cross[1] != FALSE))
	 ind[num_cross++] = 1;
   if ((!is_on_silh[0]) && (!is_on_silh[2]) && (sil_cross[2] != FALSE))
	 ind[num_cross++] = 2;

   Xgl_boolean silh_edge_on[3];
   silh_edge_on[0] = silh_edge_on[1] = silh_edge_on[2] = FALSE;

   // Xgl_boolean do_silh_edge = CONTEXT->do_silh_edge();
      
   if (num_cross == 0) {

      /*
      // No silhouette edge crossing
      if (!do_silh_edge)
         return FALSE;
      */
      
      // Check if triangle edges themselves are silhouettes
      if (is_on_silh[0]) {
	 if (is_on_silh[1])
	    silh_edge_on[0] = TRUE;
	 if (is_on_silh[2])
	    silh_edge_on[2] = TRUE;
      }
      if (is_on_silh[1] && is_on_silh[2])
	 silh_edge_on[1] = TRUE;
	 
      // No new triangles and no new edges
      if (! (silh_edge_on[0] || silh_edge_on[1] || silh_edge_on[2]))
	 return FALSE;
   }

   // Submit the accumulated points, if needed
   if (!prev_silh)
      submit ();

   // Initialize
   init (a_b_new_cw_flag);

   Xgl_nu_gts_op other_op = (first_op == XGL_NU_GTS_SEND_A) ?
       XGL_NU_GTS_SEND_B : XGL_NU_GTS_SEND_A;
      
   int i0, i1, i2;

   switch (num_cross) {
    
    case 0:
      // Send the current triangle with edges
      send (first_op, *pt[0], *uv_pt[0]);
      send (other_op, *pt[1], *uv_pt[1],
	    XGL_NU_EDGE_INTERNAL,
	    (edge_on[0] || silh_edge_on[0]) ?
	       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
      send (other_op, *pt[2], *uv_pt[2],
	    (edge_on[1] || silh_edge_on[1]) ?
	       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL,
	    (edge_on[2] || silh_edge_on[2]) ?
	       XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
      break;
      
    case 1:
      // 1 crossing; output 2 triangles

      i0 = ind[0];
      i1 = (i0 + 1) % 3;
      i2 = (i0 + 2) % 3;

      // Output the tristar consisting of the two triangles with
      // center at pt[i2] and vertices pt[i0], sil_pt[i0], pt[i1]

      // Turn on the edges of the tri star as follows:
      // pt[i2] - pt[i0] if edge_on[i2]
      // pt[i0] - sil_pt[i0] if edge_on[i0]
      // sil_pt[i0] - pt[i1] if edge_on[i0]
      // pt[i1] - pt[i2] if edge_on[i1]
      // sil_pt[i0] - pt[i2] (silhouette edge)

      send (first_op, *pt[i2], *uv_pt[i2]);
      send (other_op, *pt[i0], *uv_pt[i0], XGL_NU_EDGE_INTERNAL,
	    edge_on[i2] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
      send (other_op, sil_pt[i0], sil_uv[i0], 
	    edge_on[i0] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL,
	    // do_silh_edge ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
	    XGL_NU_EDGE_EXTERNAL_ON);
      send (other_op, *pt[i1], *uv_pt[i1], 
	    edge_on[i0] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL,
	    edge_on[i1] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
	    
      break;

    case 2:
      // 2 crossings; output 3 triangles

      if (ind[0] == 0) {
	 if (ind[1] == 1)
	    i0 = 0;
	 else
	    i0 = 2;
      }
      else
	 i0 = 1;

      i1 = (i0 + 1) % 3;
      i2 = (i0 + 2) % 3;
   
      // Output the tristar consisting of the three triangles with
      // center at sil_pt[i1] and vertices pt[i2], pt[i0],
      // sil_pt[i0], pt[i1]
      
      // Turn on the edges of the tri star as follows:
      // new_pt2 - pt[i2] if edge_on[i1]
      // pt[i2] - pt[i0] if edge_on[i2]
      // pt[i0] - sil_pt[i0] if edge_on[i0]
      // sil_pt[i0] - pt[i1] if edge_on[i0]
      // pt[i1] - sil_pt[i1] if edge_on[i1]
      // sil_pt[i0] - sil_pt[i1] (silhouette edge)
      
      send (first_op, sil_pt[i1], sil_uv[i1]);
      send (other_op, *pt[i2], *uv_pt[i2], XGL_NU_EDGE_INTERNAL,
	    edge_on[i1] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
      send (other_op, *pt[i0], *uv_pt[i0],
	    edge_on[i2] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL,
	    XGL_NU_EDGE_INTERNAL);
      send (other_op, sil_pt[i0], sil_uv[i0],
	    edge_on[i0] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL,
	    // do_silh_edge ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
	    XGL_NU_EDGE_EXTERNAL_ON);
      send (other_op, *pt[i1], *uv_pt[i1],
	    edge_on[i0] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL,
	    edge_on[i1] ? XGL_NU_EDGE_EXTERNAL_ON : XGL_NU_EDGE_INTERNAL);
      
      break;
      
    default:
      break;
   }

   // Submit the stuff
   submit ();

   return TRUE;
}

