/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuViewScale.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuViewScale.cc
 *
 * Created:       Tue Feb 12 18:29:09 1992 by Leon Shirman
 * Last Modified: Wed Oct 14 12:45:25 1992 by Leon Shirman
 *
 * Functions for threshold scaling for perspective and parallel xforms
 *
 ************************************************************************/

//
// Functions for threshold scaling from DC to MC for
// parallel and perspective transformations
//


#include "NuView.h"
#include "NuBasis.h"
#include "ArrTp.h"
#include "NuContext.h"
#include "NuGeomUtil.h"
#include <math.h>

// Ratio to determine if patch is potentially 1x1
const float XGL_NU_SIZE_1X1 = 0.05;		

// Ratio to determine if patch needs to be subdivided
const float XGL_NU_PT_NEAR_PRP_THRES = 0.1;	


//
// Function:  Compute the smallest scaling factor DC to MC
//    This is done by:
//    1) Transforming the points to lighting coordinates (LC)
//    2) Finding the largest scale from LC to DC 
//    3) From the above, finding the smallest scale from DC to LC
//

float
XglNuView::mc_scale (XglNuBasis *lc_basis, 
		     XglIntArr *clipvec, 
		     Xgl_boolean& do_subdiv)
{

   // Check if the scale factors have been computed; if not, recompute
   compute_view_model_params ();
   
   float factor;
   
   if ( ! CONTEXT->is_perspective()) {
    
       factor = scale_factor * inv_model_norm;
   }

   else {		// Perspective transform
      
      // Find the maximum Z coord of the control points in the LC.
      // Also, find the maximum tangent between
      // the prp-control point line and the -Z axis for ensclosing the
      // patch in a conical volume
      
      float zd = 1e10;	        // Smallest distance from ctrl point to prp
      Xgl_pt_f3d pnt;
      float tmax = 0.0;		// Maximum tangent

      lc_basis->set_pt_dim_rat();
      
      // Patch control points have already been trasformed from MC to LC
      clipvec->goto_first ();
      FOR_ARRAY ((*lc_basis)) {
	 
	 (*lc_basis)().dump_3d_point (pnt);
	 
	 // The point should be in front of the front plane
	 float dist = ABS (pnt.z - prpz);
	 if (dist > dist_prp_front) {
	    
	    if ((*clipvec)() == 0) {
	       
	       // point is inside the clip volume
	       float tg = (pnt.x * pnt.x + pnt.y * pnt.y) / (dist * dist);
	       if (tg > tmax)
		   tmax = tg;
	    }
	    if (dist < zd)
		zd = dist;
	 }
	 clipvec->goto_next();
	 
      } END_FOR_ARRAY // lc_basis


      // Compute the point with the maximum scale.  Its height above the
      // Z axis is equal to its distance from prp times the XGL_MAX tangent
      if (zd < dist_prp_front)
	 zd = dist_prp_front;
      float hxy = zd * zd * tmax;

      // XglNuPatch may need to be subdivided if one ctrl point is close
      // to prp
      if (!do_subdiv && (ABS (zd / prpz) < XGL_NU_PT_NEAR_PRP_THRES))
	  do_subdiv = TRUE;
      
      compute_scale (zd, hxy, factor);

   } // if perspective
   

   return factor;
}



//
// Sets the scale factor for one of the control points
// Returns TRUE if the patch is potentially 1x1.
//

Xgl_boolean 
XglNuView::scale_1x1 (XglNuBasis *mc_ctrl, float patchsize,
		      float& factor, float& inv_comb_factor)
{
   // Check if the scale factors have been computed; if not, recompute
   compute_view_model_params();
   
   if (! CONTEXT->is_perspective()) {
    
       factor = scale_factor * inv_model_norm;
       inv_comb_factor = inv_comb_scale;
       return TRUE;
   }

   else {		// Perspective transform

   mc_ctrl->set_pt_dim_rat();

   float relsize = patchsize / backwin_min_size;
   if (relsize > XGL_NU_SIZE_1X1)
       // patch is not small
       return FALSE;

   XglNuPoint lc_point;
   Xgl_pt_f3d pnt;

   // Transform the control point to LC
   CONTEXT->trans_ctrl_pt_mc_to_lc ((*mc_ctrl)(0,0), lc_point);
   lc_point.dump_3d_point (pnt);

   // The point should be far enough from the PRP
   // To be sure, add the patchsize to the z component 
   
   if (ABS (pnt.z - prpz) <= patchsize)
      return FALSE;
   
   float pntz;
   if (pnt.z < prpz)
      pntz = pnt.z + patchsize;
   else
      pntz = pnt.z - patchsize;
   
   // Map the patch size to the back window
   if (relsize * ABS ((backz - prpz) / (pntz - prpz)) > XGL_NU_SIZE_1X1)
      return FALSE;

   float zd = ABS (pntz - prpz);
   float hxy = pnt.x * pnt.x + pnt.y * pnt.y;

   compute_scale (zd, hxy, factor);
   inv_comb_factor = 1.0 / factor;
   return TRUE;

   }
}

void
XglNuView::compute_scale (float zd, float hxy, float& factor)
{

   // Scale backwin_max from the Z=0 plane to zd -- the closest point to prp
   float hwin = xy_max * zd / prpz;
   hwin = hwin * hwin;

   // Choose the minumum of hmax and scaled window limit
   float h2 = (hxy < hwin) ? hxy : hwin;

   /* Use the new maximum LC->NPC scaling approach
    * This approach involves solution of a quadratic equation to find
    * the extemum value in terms of the angle from the horizontal 
    * direction in LC.  
    * The maximum scale is (see the submitted paper):
    *
    * (1/sc)^2 = prpz^2 * ((zd^2 + h^2)*s^2 + prpz^2*sz^2 + sqrt(det)) /
    *            (2 * zd^4)
    */

   // These are some auxiliary coefficients
   float zd2 = zd * zd;

   // Use the explicit formula for the NPC -> LC scale
   // float b = (h2 - zd2) * sxy2 + zp2 * sz2;
   // float det = sqrt (b * b + 4.0 * h2 * zd2 * sxy2 * sxy2);

   // float factor1 = ABS (inv_model_norm * zd2 / 
   //    (prpz * sqrt (0.5 * ((zd2 + h2) * sxy2 + zp2 * sz2 + det))));

   // Use average factor instead
   factor = ABS (inv_model_norm * zd2 /
       (prpz * sqrt (0.5 * ((zd2 + h2) * sxy2 + zp2 * sz2))));
}

