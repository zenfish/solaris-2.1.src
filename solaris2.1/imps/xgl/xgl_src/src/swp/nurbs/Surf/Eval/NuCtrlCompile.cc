/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuCtrlCompile.cc	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuCtrlCompile.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 18:49:06 1992 by Srikanth Subramaniam
 * Last Modified: Thu Aug 27 15:42:27 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuCtrlCompile - compilation of control points
 * of a Bezier patch
 *
 ************************************************************************/

// includes

#include "NuCtrlCompile.h"
#include "NuCtrlDegen.h"
#include "NuBasisBiBez.h"
#include "NuSurfPrim.h"
#include "NuThresholds.h"
#include "NuContext.h"

XglNuBasisBiBez *XglNuCtrlCompile::normal_deriv_u = NULL;
XglNuBasisBiBez *XglNuCtrlCompile::normal_deriv_v = NULL;

//
// constructors
//

XglNuCtrlCompile::XglNuCtrlCompile()
   : is_disjoint_u (FALSE), is_disjoint_v (FALSE)
{
   STATIC_ARRAY (XglNuBasisBiBez, b1);
   STATIC_ARRAY (XglNuBasisBiBez, b2);
   
   static Xgl_boolean first_time = TRUE;
   if (first_time) {
       first_time = FALSE;

       normal_deriv_u = &b1;
       normal_deriv_v = &b2;
   }

   mc_ctrl = new XglNuBasisBiBez;
   normal_cone = new Xgl_nu_normal_cone;
}


XglNuCtrlCompile::~XglNuCtrlCompile()
{
   DELETE (mc_ctrl);
   DELETE (normal_cone);
}



//
// Set data members
//

void
XglNuCtrlCompile::set_order (int dim, Xgl_nu_rat rat, int u_order, int v_order)
{
   mc_ctrl->set_order (dim, rat, u_order, v_order);
}


void
XglNuCtrlCompile::set_point (const int u_index, const int v_index,
			     const XglNuPoint& point)
{
   (*mc_ctrl)(u_index, v_index) = point;
}




// 
// Compile control points. Check for flatness, compute derivative bounds,
// and compute the cone of normals
// 

void
XglNuCtrlCompile::compile (XglNuSurfPrim *& surf_prim,   // Special surfaces
			   XglNuCtrlDegen *& degen)     // degeneracies
{
   // Compute the patch extent (for zero comparisons)
   compute_extent ();

   if (surf_prim == NULL)
      check_flatness (surf_prim);
   
   if (surf_prim && surf_prim->is_flat())
      check_straight_bnd ();
   else
      compute_deriv_bounds ();
    
   compute_normal_cone (surf_prim);

   
   // Check for patch degeneracies if regular NURBS, or not conical
   // (cone may have a degeneracy at the tip)
   
   if (! degen &&
       ((! surf_prim) ||
	(surf_prim && surf_prim->inq_type() == XGL_SURF_CONICAL)))
       degen = XglNuCtrlDegen::check_degeneracy (mc_ctrl, extent);

}


//
// Compute the patch extent for zero comparisons
//

void
XglNuCtrlCompile::compute_extent ()
{
   const float XGL_NU_BIGNUM = 1e10;
   float xmin = XGL_NU_BIGNUM, ymin = XGL_NU_BIGNUM, zmin = XGL_NU_BIGNUM;
   float xmax = - XGL_NU_BIGNUM, ymax = - XGL_NU_BIGNUM, zmax = - XGL_NU_BIGNUM;
   Xgl_pt_f3d pt;
   
   FOR_ARRAY ((*mc_ctrl))

      (*mc_ctrl)().dump_3d_point (pt);
      
      if (pt.x > xmax) xmax = pt.x;
      if (pt.x < xmin) xmin = pt.x;
      if (pt.y > ymax) ymax = pt.y;
      if (pt.y < ymin) ymin = pt.y;
      if (pt.z > zmax) zmax = pt.z;
      if (pt.z < zmin) zmin = pt.z;

   END_FOR_ARRAY

   extent = XGL_MAX (xmax - xmin, ymax - ymin);
   extent = XGL_MAX (extent, zmax - zmin);
}


//
// Set the derivative bounds of the subdivided patches
//

void
XglNuCtrlCompile::set_deriv_bounds (XglNuCtrlCompile *other)
{
    other->deriv_u_bound = 0.5 * deriv_u_bound;
    other->deriv_v_bound = 0.5 * deriv_v_bound;
    other->deriv_uu_bound = 0.25 * deriv_uu_bound;
    other->deriv_vv_bound = 0.25 * deriv_vv_bound;
    other->deriv_uv_bound = 0.25 * deriv_uv_bound;

    // set the normal cone
    // other->normal_cone->avedir = normal_cone->avedir;
    // other->normal_cone->angcos = normal_cone->angcos;
}




// 
// Compute derivative bounds of control points. Find bounds on U, V, UU, VV
// and UV derivatives. These are used in step size determination.
//
// In the polynomial case, the basis is degree elevated to twice the degree,
// then the derivatives and their bounds are computed.
// In the rational case, if the weights are about same, the surface will
// "close" to the polynomial surface obtained by dividing by W. Hence,
// degree-elevate to 2 times the degree, divide by W, and compute derivatives
// and their bounds.
// If the weights are not close, then the costly step of computing rational
// derivatives must be performed.
// The degree-elevation is useful, because it produces tighter convex
// hulls. This leads to smaller derivative bounds, smaller number of steps,
// and, finally, to smaller number of rendered triangles.
//

void
XglNuCtrlCompile::compute_deriv_bounds()
{
   STATIC_ARRAY (XglNuBasisBiBez, deriv);
   STATIC_ARRAY (XglNuBasisBiBez, deriv_elev);

   XglNuBasisBiBez *ctrl;
   
   // find if the patch is polynomial for possible degree-elevation
   Xgl_nu_rat rat = mc_ctrl->inq_rat();

   if (rat) {

       // Get out if the degree is too high
       if ((mc_ctrl->u_order() > XGL_NU_MAX_SURF_RAT_DYN_ORD) ||
	   (mc_ctrl->v_order() > XGL_NU_MAX_SURF_RAT_DYN_ORD))
	     return;
       
       // Optimization for faster derivative computation
       if (mc_ctrl->small_weights ()) {

	   // Degree-elevate the basis to 3 times its orig. degree
	   mc_ctrl->degelev (2, deriv_elev);

	   // Divide everything by w and make the basis polynomial
	   deriv_elev.wdivide ();

	   ctrl = & deriv_elev;
	}
       else
	   ctrl = mc_ctrl;
       
       ctrl->deriv_u (deriv);
       deriv_u_bound = deriv.bound();
       
       ctrl->deriv_v (deriv);
       deriv_v_bound = deriv.bound();
       
       ctrl->deriv_uu (deriv);
       deriv_uu_bound = deriv.bound();
       
       ctrl->deriv_vv (deriv);
       deriv_vv_bound = deriv.bound();
       
       ctrl->deriv_uv (deriv);
       deriv_uv_bound = deriv.bound();
       
    } // if rat

   
    else { // non-rat
       
       // degree elevate non-rational derivatives to twice the degree
       // (if the order is not too large)
       
       if ((mc_ctrl->u_order() <= XGL_NU_MAX_DERIV_ELEV_ORD) &&
           (mc_ctrl->v_order() <= XGL_NU_MAX_DERIV_ELEV_ORD)) {
	  
	  mc_ctrl->deriv_u (*normal_deriv_u);
	  normal_deriv_u->degelev (2, deriv_elev);
	  deriv_u_bound = deriv_elev.bound();
	  
	  mc_ctrl->deriv_v (*normal_deriv_v);
	  normal_deriv_v->degelev (2, deriv_elev);
	  deriv_v_bound = deriv_elev.bound();
	  
	  mc_ctrl->deriv_uu (deriv);
	  deriv.degelev (2, deriv_elev);
	  deriv_uu_bound = deriv_elev.bound();
	  
	  mc_ctrl->deriv_vv (deriv);
	  deriv.degelev (2, deriv_elev);
	  deriv_vv_bound = deriv_elev.bound();
	  
	  mc_ctrl->deriv_uv (deriv);
	  deriv.degelev (2, deriv_elev);
	  deriv_uv_bound = deriv_elev.bound();
       }
       else {
	  mc_ctrl->deriv_u (*normal_deriv_u);
	  deriv_u_bound = normal_deriv_u->bound();
	  
	  mc_ctrl->deriv_v (*normal_deriv_v);
	  deriv_v_bound = normal_deriv_v->bound();
	  
	  mc_ctrl->deriv_uu (deriv);
	  deriv_uu_bound = deriv.bound();
	  
	  mc_ctrl->deriv_vv (deriv);
	  deriv_vv_bound = deriv.bound();
	  
	  mc_ctrl->deriv_uv (deriv);
	  deriv_uv_bound = deriv.bound();
       }
	  
    }

} // compute_deriv_bounds





// 
// Compute the cone of normals (ref. NURBS document for details)
// 

void
XglNuCtrlCompile::compute_normal_cone (XglNuSurfPrim *surf_prim)
{
    // Compute the cone only if doing DYNAMIC or COMBINED gcaching
    Xgl_nu_gcache_mode gc_mode = CONTEXT->inq_gc_mode();
    
    if ((gc_mode == XGL_NU_GCACHE_NONE) ||
	(gc_mode == XGL_NU_GCACHE_STATIC)) {
	  normal_cone->angsin2 = -1.0;
	  return;
    }
    
    // Get out if the degree is too high
    if (((mc_ctrl->inq_rat() == XGL_NU_NONRATIONAL) &&
        ((mc_ctrl->u_order() > XGL_NU_MAX_NORMAL_CONE_ORD) ||
         (mc_ctrl->v_order() > XGL_NU_MAX_NORMAL_CONE_ORD))) ||
        ((mc_ctrl->inq_rat() == XGL_NU_RATIONAL) &&
        ((mc_ctrl->u_order() > XGL_NU_MAX_SURF_RAT_DYN_ORD) ||
         (mc_ctrl->v_order() > XGL_NU_MAX_SURF_RAT_DYN_ORD)))) {

	    normal_cone->angsin2 = -1.0;
	    return;
    }
    
    STATIC_ARRAY (XglNuBasisBiBez, normals);
    float angcos;

    if (surf_prim && surf_prim->is_flat()) {
	((XglNuSurfFlat *)surf_prim)->get_mc_normal (normal_cone->avedir);
	angcos = 1.0;
    }
    else {
	if (mc_ctrl->inq_rat()) {

	    // Compute polynomial derivatives
	    mc_ctrl->poly_deriv_u (*normal_deriv_u);
	    mc_ctrl->poly_deriv_v (*normal_deriv_v);
	}

	mc_ctrl->normal_bunch (*normal_deriv_u, *normal_deriv_v, normals);
	normals.get_normal_cone (extent, normal_cone->avedir, angcos);
    }

    if (angcos <= 0.0) {		

	// Cone spans more than half-space
	normal_cone->angsin2 = -1.0;			// illegal value
	return;
    }

    // Get the position of apexes of back- and frontfacing cones
    mc_ctrl->cone_apex (normal_cone->apex_front, normal_cone->apex_back,
			normal_cone->avedir, angcos);

    normal_cone->angsin2 = 1 - angcos * angcos;
    
} // compute_normal_cone








