/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuSurfPrim.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuSurfPrim.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jan 13 13:31:41 1992 by Leon Shirman
 * Last Modified: Tue Aug 18 17:24:45 1992 by Srikanth Subramaniam
 *
 * Routines for fast computation of normals for spheres, cones, cylinders
 *
 ************************************************************************/

#include "NuOutPoint.h"
#include "NuSurfPrim.h"
#include "NuContext.h"
#include "Isqrt.h"

const float XGL_NU_SP_EPS = 1e-5;

//
// Constructors
//

XglNuSurfPrim::XglNuSurfPrim ()
   : type (XGL_SURF_NURBS), owned_by_patch_flag (FALSE)
{
}

XglNuSurfPrim::XglNuSurfPrim (Xgl_nurbs_surf_type type1,
			      Xgl_boolean owned_by_patch_flag1 /*= FALSE*/)
   : type (type1), owned_by_patch_flag (owned_by_patch_flag1)
{
}

//
// Generic functions
//

XglNuSurfPrim *
XglNuSurfPrim::new_copy ()
{
   return new XglNuSurfPrim (*this);
}

void
XglNuSurfPrim::compute_lc_info ()
{
}

void
XglNuSurfPrim::set_normal (XglNuOutPoint&)
{
}

Xgl_boolean
XglNuSurfPrim::is_valid ()
{
   return TRUE;
}

void
XglNuSurfPrim::inq_data (Xgl_nurbs_surf_type& tp, float &,
			 Xgl_pt_f3d *&,
			 Xgl_pt_f3d *&,
			 Xgl_boolean&)
{
   tp = type;
}


//
// Primitive-specific functions
//

XglNuSurfFlat::XglNuSurfFlat (Xgl_boolean owned_by_patch_flag1 /*= FALSE*/)
   : XglNuSurfPrim (XGL_SURF_PLANAR, owned_by_patch_flag1)
{
}


XglNuSurfFlat::XglNuSurfFlat (Xgl_pt_f3d normal1)
   : XglNuSurfPrim (XGL_SURF_PLANAR), normal (normal1)
{
}

XglNuSurfPrim *
XglNuSurfFlat::new_copy ()
{
   return new XglNuSurfFlat (*this);
}

XglNuSurfSphere::XglNuSurfSphere (Xgl_pt_f3d center1, float radius1, 
			Xgl_boolean norm_in1)
   : XglNuSurfPrim (XGL_SURF_SPHERICAL),
     center (center1), radius (radius1), norm_in (norm_in1)
{
}

XglNuSurfPrim *
XglNuSurfSphere::new_copy ()
{
   return new XglNuSurfSphere (*this);
}

XglNuSurfCyl::XglNuSurfCyl (Xgl_pt_f3d axis_pt1, Xgl_pt_f3d axis1,
			    float radius1,
			    Xgl_boolean norm_in1)
   : XglNuSurfPrim (XGL_SURF_CYLINDRICAL),
     axis_pt (axis_pt1), axis (axis1), radius (radius1), norm_in (norm_in1)
{
}

XglNuSurfPrim *
XglNuSurfCyl::new_copy ()
{
   return new XglNuSurfCyl (*this);
}


XglNuSurfPrim *
XglNuSurfCone::new_copy ()
{
   return new XglNuSurfCone (*this);
}

XglNuSurfCone::XglNuSurfCone (Xgl_pt_f3d apex1, Xgl_pt_f3d axis1,
			      float angle1, Xgl_boolean norm_in1)
   : XglNuSurfPrim (XGL_SURF_CONICAL),
     apex (apex1), axis (axis1), angle (angle1), norm_in (norm_in1)
{
}



//
// The optimizations for normal computation can only be used if the
// surface is flat or if the modeling transform is isotropic.
//
Xgl_boolean
XglNuSurfPrim::use_optim () 
{
   return (is_flat() || CONTEXT->is_isotropic());
} 



//
// Error checking - check if the special surface info makes sense.
// For flat surfaces, the normal should be non-zero.
// For spheres, radius should be positive.
// For cylinders, axis should be non-zero and radius positive.
// For cones, axis should be non-zero and angle less than PI/2.
//

Xgl_boolean
XglNuSurfFlat::is_valid ()
{
   if (XGL_VECTOR_IS_ZERO (normal)) {
      ERROR->error (XGL_NE_SURF_INVALID_FLAT_SURF, "XglNuSurfFlat::is_valid");
      ERROR->recover (XGL_NE_IGNORE_SPEC_SURF);
      return FALSE;
   }
   else
      return TRUE;
}

Xgl_boolean
XglNuSurfSphere::is_valid ()
{
   if (radius <= 0.0) {
      ERROR->error (XGL_NE_SURF_INVALID_SPHERE_SURF, "XglNuSurfSphere::is_valid");
      ERROR->recover (XGL_NE_IGNORE_SPEC_SURF);
      return FALSE;
   }
   else
      return TRUE;
}

Xgl_boolean
XglNuSurfCyl::is_valid ()
{
   if ((XGL_VECTOR_IS_ZERO (axis)) || (radius <= 0.0)) {
      ERROR->error (XGL_NE_SURF_INVALID_CYL_SURF, "XglNuSurfCyl::is_valid");
      ERROR->recover (XGL_NE_IGNORE_SPEC_SURF);
      return FALSE;
   }
   else
      return TRUE;
}

#define PI_2 1.570796

Xgl_boolean
XglNuSurfCone::is_valid ()
{
   if ((XGL_VECTOR_IS_ZERO (axis)) || (angle >= PI_2)) {
      ERROR->error (XGL_NE_SURF_INVALID_CONE_SURF, "XglNuSurfCone::is_valid");
      ERROR->recover (XGL_NE_IGNORE_SPEC_SURF);
      return FALSE;
   }
   else
      return TRUE;
}

//
// Transform the necessary information into LC.  Points are transformed
// via EM, directions via EM_inv.
//

void
XglNuSurfFlat::compute_lc_info ()
{
   CONTEXT->trans_vector_mc_to_lc (normal, lc_normal);
   XglIsqrt::normalize_exact (lc_normal);
}

void
XglNuSurfSphere::compute_lc_info ()
{
   CONTEXT->trans_point_mc_to_lc (center, lc_center);
}

void
XglNuSurfCyl::compute_lc_info ()
{
   CONTEXT->trans_point_mc_to_lc (axis_pt, lc_axis_pt);
   CONTEXT->trans_vector_mc_to_lc (axis, lc_axis);
   XglIsqrt::normalize_exact (lc_axis);
}

void
XglNuSurfCone::compute_lc_info ()
{
   CONTEXT->trans_point_mc_to_lc (apex, lc_apex);
   CONTEXT->trans_vector_mc_to_lc (axis, lc_axis);
   XglIsqrt::normalize_exact (lc_axis);
}

//
// Set the normal for flat surfaces
//
void
XglNuSurfFlat::set_normal (XglNuOutPoint& outp)
{
   outp.set_normal (lc_normal);
}

//
// For spherical surfaces, the normal is defined by the ray from the center
// to the evaluated point
//
void
XglNuSurfSphere::set_normal (XglNuOutPoint& outp)
{
   Xgl_pt_f3d norm;
   
   if (norm_in)
       XGL_VECTOR_COMPUTE (outp.inq_tess_pt(), lc_center, norm);
   else
       XGL_VECTOR_COMPUTE (lc_center, outp.inq_tess_pt(), norm);

   XglIsqrt::normalize (norm);
   outp.set_normal (norm);
}

//
// For cylindrical surfaces, project the point to the cylinder axis.  The
// normal is defined by direction from the projected point to the evaluated
// point.
//
void
XglNuSurfCyl::set_normal (XglNuOutPoint& outp)
{
   Xgl_pt_f3d proj_pt;
   Xgl_pt_f3d vect;
   Xgl_pt_f3d norm;
   
   // Get the projected point
   XGL_VECTOR_COMPUTE (lc_axis_pt, outp.inq_tess_pt(), vect);
   float t = XGL_SCALAR_PRODUCT (vect, lc_axis);
   proj_pt.x = lc_axis_pt.x + t * lc_axis.x;
   proj_pt.y = lc_axis_pt.y + t * lc_axis.y;
   proj_pt.z = lc_axis_pt.z + t * lc_axis.z;

   // Now get the normal
   if (norm_in)
       XGL_VECTOR_COMPUTE (outp.inq_tess_pt(), proj_pt, norm);
   else
       XGL_VECTOR_COMPUTE (proj_pt, outp.inq_tess_pt(), norm);

   XglIsqrt::normalize (norm);
   outp.set_normal (norm);
}

//
// For conical surfaces, draw the perpendicular from the point to the cone
// side until the intersection with the axis.  The
// normal is defined by direction from the intersection point to the evaluated
// point.
//
void
XglNuSurfCone::set_normal (XglNuOutPoint& outp)
{
   // Get the intersection point
   Xgl_pt_f3d int_pt;
   Xgl_pt_f3d vect;
   Xgl_pt_f3d norm;
   
   XGL_VECTOR_COMPUTE (lc_apex, outp.inq_tess_pt(), vect);

   // Get approx length of vect for zero comparison test
   float vect_len = 0.33 * (ABS(vect.x) + ABS(vect.y) + ABS(vect.z));
   
   float scprod = XGL_SCALAR_PRODUCT (vect, lc_axis);
   if (XGL_IS_ZERO_EPS (scprod, vect_len * 1e-8)) {
       norm = lc_axis;
       outp.set_normal (norm);
       return;
   }
   
   float t = XGL_SCALAR_PRODUCT (vect, vect) / scprod;
   int_pt.x = lc_apex.x + t * lc_axis.x;
   int_pt.y = lc_apex.y + t * lc_axis.y;
   int_pt.z = lc_apex.z + t * lc_axis.z;

   // Now get the normal
   if (norm_in)
       XGL_VECTOR_COMPUTE (outp.inq_tess_pt(), int_pt, norm);
   else
       XGL_VECTOR_COMPUTE (int_pt, outp.inq_tess_pt(), norm);

   XglIsqrt::normalize (norm);
   outp.set_normal (norm);
}




// 
// Inquire the data contained in the special surface primitives classes
//

void
XglNuSurfFlat::inq_data (Xgl_nurbs_surf_type& tp, float& /*scalar*/,
		    Xgl_pt_f3d *& /*pt*/, Xgl_pt_f3d *& dir,
		    Xgl_boolean& /*norm_in*/)
{
   tp = type;
   dir = &lc_normal;
}


void
XglNuSurfSphere::inq_data (Xgl_nurbs_surf_type& tp, float& scalar,
		      Xgl_pt_f3d *& pt, Xgl_pt_f3d *& /*dir*/,
		      Xgl_boolean& /*norm_in*/)
{
   tp = type;
   scalar = radius;
   pt = &lc_center;
}


void
XglNuSurfCyl::inq_data (Xgl_nurbs_surf_type& tp, float& scalar,
		   Xgl_pt_f3d *& pt, Xgl_pt_f3d *& dir,
		   Xgl_boolean& norm_in1)
{
   tp = type;
   scalar = radius;
   pt = &lc_axis_pt;
   dir = &lc_axis;
   norm_in1 = norm_in;
}


void
XglNuSurfCone::inq_data (Xgl_nurbs_surf_type& tp, float& scalar,
		    Xgl_pt_f3d *& pt, Xgl_pt_f3d *& dir,
		    Xgl_boolean& norm_in1)
{
   tp = type;
   scalar = angle;
   pt = &lc_apex;
   dir = &lc_axis;
   norm_in = norm_in1;
}




