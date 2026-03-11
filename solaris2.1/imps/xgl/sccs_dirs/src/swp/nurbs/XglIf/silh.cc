/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)silh.cc	1.1	92/07/09 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Routines for handling silhouette edges
 *
 ************************************************************************/

//
// Compute where the silhouette line crosses the edge
//
static void
silh_interp (XglNuOutPoint& pt1, XglNuOutPoint& pt2, // first and second points
	     XglNuOutPoint& result)                  // result
{
   // Get the paramtric value of crossing with respect to [0,1]
   float scprod1 = ABS (pt1.inq_norm_dot_viewdir());
   float t = scprod1 / (scprod1 + ABS (pt2.inq_norm_dot_viewdir()));
   float ot = 1.0 - t;

   // Now interpolate U and V values
   float interp_u = t * pt1.inq_u() + ot * pt2.inq_u();
   float interp_v = t * pt1.inq_v() + ot * pt2.inq_v();
   result.set_param (interp_u, interp_v);

   // Evaluate the new point
   XglNuOutPoint::inq_patch()->ctrl->eval (result);

   /*
   // Interpolate the normal if it is invalid (due to degeneracy)
   if (pt1.inq_normal_invalid() && pt2.inq_normal_invalid) {
   
      Xgl_pt_f3d normal;
      Xgl_pt_f3d& normal1 = pt1.inq_normal();
      Xgl_pt_f3d& normal2 = pt2.inq_normal();
      
      normal.x = t * normal1.x + ot * normal2.x;
      normal.y = t * normal1.y + ot * normal2.y;
      normal.z = t * normal1.z + ot * normal2.z;
      XglIsqrt::normalize (normal);
      result.set_normal (normal);
   }
   */
}



//
// Process the triangle for silhouette edges and highlights.
//
void
silh_edge_pass (XglGenTriStrip *tristrip)
{
   // THINGS TO DO HERE:
   // Walk along the triangle strip
   // Get the current triangle and edge flags for it
   
   XglNuOutPoint cur_pt[3];
   Xgl_boolean edge_on[3];

   while (there are points in tristrip) {

      // Get the current triangle and edge flags for it into cur_pt
      // and edge_on

      if (process_silh (cur_pt, edge_on)) {

	 // send the accumulated portion of the tristrip
	 // (subtriangles are sent by process_silh)
      }
      else
	 // add the current triangle to the current tristrip
   }
}


//
// Process the silhouette edges.  Produce 1, 2, or 3 subtriangles
//
Xgl_boolean
process_silh (XglNuOutPoint *pt, Xgl_boolean *edge_on)
{
   float scprod[3];             // Dot product (normal, eye dir) at vertices
   Xgl_boolean is_on_silh[3];   // Is the vertex itlsef on the silh line?
   int ind[3];                  // Edge index if silh line crosses it
   int num_cross = 0;
   Xgl_pt_f3d eye;
   Xgl_projtype proj;
   XglNuOutPoint new_pt1, new_pt2;  // new evaluated points
   
   // Get the eye position/direction
   Shade::inq_eyepoint (proj, eye);

   // Compute the scalar products of the point normals and view direction
   for (int i = 0; i < 3; i++) {
   
      // Compute the dot product if hasn't been done before
      if (pt[i].inq_norm_dot_viewdir() < -1.5) {
      
	 if (proj == XGL_PARALLEL) {
	    scprod[i] = pt[i].compute_norm_dot_viewdir (eye);
	 }
	 else {
	    Xgl_pt_f3d dir;
	    XGL_VECTOR_COMPUTE (eye, pt[i].inq_test_pt()), dir);
	    XglIsqrt::normalize (dir);
	    scprod[i] = pt[i].compute_norm_dot_viewdir (dir);
	 }
	 is_on_silh[i] = XGL_IS_ZERO (scprod[i]);
      }
   }

   // Find where silhouette crosses the triangle edge
   if ((!is_on_silh[0]) && (!is_on_silh[1]) && (scprod[0] * scprod[1] < 0.0))
	 ind[num_cross++] = 0;
   if ((!is_on_silh[1]) && (!is_on_silh[2]) && (scprod[1] * scprod[2] < 0.0))
	 ind[num_cross++] = 1;
   if ((!is_on_silh[0]) && (!is_on_silh[2]) && (scprod[0] * scprod[2] < 0.0))
	 ind[num_cross++] = 2;

   int i0, i1, i2;

   switch (num_cross) {
    
    case 0:
      
      // No silhouette edge crossing
      // But first, check if triangle edges themselves are silhouettes
      if (is_on_silh[0]) {
	 if (is_on_silh[1])
	    edge_on[0] = TRUE;
	 if (is_on_silh[2])
	    edge_on[2] = TRUE;
      }
      if (is_on_silh[1] && is_on_silh[2])
	 edge_on[1] = TRUE;
	 
      // No new triangles
      return NO;
    
    case 1:
      // 1 crossing; output 2 triangles

      i0 = ind[0];
      i1 = (i0 + 1) % 3;
      i2 = (i0 + 2) % 3;

      silh_interp (pt[i0], pt[i1], new_pt1);
      
      // Output the tristar consisting of the two triangles with
      // center at pt[i2] and counterclockwise vertices pt[i0], new_pt1, pt[i1]

      // Turn on the edges of the tri star as follows:
      // pt[i2] - pt[i0] if edge_on[i2]
      // pt[i0] - new_pt1 if edge_on[i0]
      // new_pt1 - pt[i1] if edge_on[i0]
      // pt[i1] - pt[i2] if edge_on[i1]
      // new_pt1 - pt[i2] (silhouette edge)
      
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
   
      silh_interp (pt[i0], pt[i1], new_pt1);
      silh_interp (pt[i1], pt[i2], new_pt2);


      // Output the tristar consisting of the three triangles with
      // center at new_pt2 and counterclockwise vertices
      // pt[i2], pt[i0], new_pt1, pt[i1]
      
      // Turn on the edges of the tri star as follows:
      // new_pt2 - pt[i2] if edge_on[i1]
      // pt[i2] - pt[i0] if edge_on[i2]
      // pt[i0] - new_pt1 if edge_on[i0]
      // new_pt1 - pt[i1] if edge_on[i0]
      // pt[i1] - new_pt2 if edge_on[i1]
      // new_pt1 - new_pt2 (silhouette edge)
      
      break;
      
    default:
      break;
   }

   return YES;
}


   
