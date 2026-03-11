/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisBiBez.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisBiBez.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon May 13 14:57:42 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 11:55:00 1992 by Srikanth Subramaniam
 *
 * Bivariate Bezier basis
 *
 ************************************************************************/

// includes
#include "NuBasisBiBez.h"
#include "NuBasisUniBez.h"
#include "ArrTp.h"
#include "Isqrt.h"
#include <math.h>




// 
// Dtr
// 

XglNuBasisBiBez::~XglNuBasisBiBez ()
{
}


//
// Function: Evaluate at isoparametric line u = const to get a univariate
//           basis
//

void
XglNuBasisBiBez::eval_u (float u, XglNuBasisUniBez& result)
{

     set_pt_dim_rat();

     STATIC_ARRAY (XglNuBasisUniBez, bezpts);

     bezpts.set_order (inq_pt_dim(), inq_rat(), u_order());
     result.set_order (inq_pt_dim(), inq_rat(), v_order());

     
     // Sigma (ij) bij * Bi * Bj = Sigma (j) [Sigma (i) bij * Bi] * Bj

     Xgl_boolean u_is_0 = XGL_IS_EQUAL (u, 0.);
     Xgl_boolean u_is_1 = XGL_IS_EQUAL (u, 1.);
     float one_minus_u = 1. - u;
     
     result.goto_first();
     for (register int j = 0; j < v_order(); j++, result.goto_next()) {   

	if (u_is_0) {
	    result() = THIS(0,j);
	}
	else if (u_is_1) {
	    result() = THIS(u_order()-1,j);
	}
	else {

	    // Set the first iteration by copying original ctrl points
	    FOR_ARRAY1 (bezpts, i)
		bezpts() = THIS(i,j);
	    END_FOR_ARRAY

	    for (int r = 1; r < u_order(); r++) {

	        bezpts.goto_first();
		for (int i = 0; i < u_order() - r; i++) {
		   
		    // bezpts(i) = (1.0 - u) * bezpts(i) + u * bezpts(i+1);
		   
		    XglNuPoint& temp = bezpts();
		    temp *= one_minus_u;
		    bezpts.goto_next();
		    temp.addmul (bezpts(), u);
		}
	    }
	    result() = bezpts(0);
	    
	} // if u is not 0 or 1
	
     } // for every j
     

} // eval_u




//
// Function: To evaluate at an isoparametric line v = const
//           to get a univariate basis
//

void
XglNuBasisBiBez::eval_v (float v, XglNuBasisUniBez& result)

{

     set_pt_dim_rat();

     STATIC_ARRAY (XglNuBasisUniBez, bezpts);
     bezpts.set_order (inq_pt_dim(), inq_rat(), v_order());
     result.set_order (inq_pt_dim(), inq_rat(), u_order());

     
     // Sigma (ij) bij * Bi * Bj = Sigma (i) [Sigma (j) bij * Bj] * Bi

     Xgl_boolean v_is_0 = XGL_IS_EQUAL (v, 0.);
     Xgl_boolean v_is_1 = XGL_IS_EQUAL (v, 1.);
     float one_minus_v = 1. - v;
     
     result.goto_first();
     for (register int i = 0; i < u_order(); i++, result.goto_next()) {   

	if (v_is_0) {
	    result() = THIS(i,0);
	}
	else if (v_is_1) {
	    result() = THIS(i, v_order()-1);
	}
	else {

	    // Set the first iteration by copying original ctrl points
	    bezpts.goto_first();
	    THIS.goto_elem (i,0);
	    bezpts.copy (THIS, v_order());

	    for (register int r = 1; r < v_order(); r++) {

	        bezpts.goto_first();
		for (register int j = 0; j < v_order() - r; j++) {
		   
		    // bezpts(j) = (1.0 - v) * bezpts(j) + v * bezpts(j+1);
		   
		    XglNuPoint& temp = bezpts();
		    temp *= one_minus_v;
		    bezpts.goto_next();
		    temp.addmul (bezpts(), v);
		}
	    }
	    result() = bezpts(0);
	    
	} // if v is not 0 or 1
	
     } // for every i


} // eval_v






//
// Evaluate the midpoint (0.5, 0.5) of the patch.
// This is done in Bezier basis only
//

void
XglNuBasisBiBez::eval_midpoint (int u_nsteps, int v_nsteps,
			   XglNuPoint& result)

{
   set_pt_dim_rat();

    // 1X1 patch: do bilinear interpolation
   
    if ((u_nsteps == 1) && (v_nsteps == 1)) {

        THIS.goto_first();
	THIS().add (THIS(0, v_order()-1), result);
	result += THIS(u_order()-1, 0);
	result += THIS(u_order()-1, v_order()-1);
	result *= 0.25;
	return;
    }

    
    register int i, j, r;
    STATIC_ARRAY (XglNuBasisUniBez, bezpts_u);
    STATIC_ARRAY (XglNuBasisUniBez, bezpts_v);
    
    bezpts_u.set_order (inq_pt_dim(), inq_rat(), u_order());
    bezpts_v.set_order (inq_pt_dim(), inq_rat(), v_order());

    // go in V direction first, resulting in u_order() crtl points
    // for v = 0.5
    
    bezpts_u.goto_first();
    for (i = 0; i < u_order(); i++, bezpts_u.goto_next()) {

	// need only boundary info if u_nsteps == 1
	if ((u_nsteps == 1) && (i > 0) && (i < u_order()-1))
	    continue;

	if (v_nsteps == 1) {
	   
	    // do the linear interpolation
	     THIS.goto_elem (i,0);
	     THIS().add (THIS(i,v_order()-1), bezpts_u());
	     bezpts_u() *= 0.5;
	}
	else {

	    // Copy the points array
	    bezpts_v.goto_first ();
	    THIS.goto_elem (i,0);
	    bezpts_v.copy (THIS, v_order());

	    for (r = 1; r < v_order(); r++) {

		bezpts_v.goto_first ();
		for (j = 0; j < v_order() - r; j++) {
		    XglNuPoint& temp = bezpts_v();
		    bezpts_v.goto_next();
		    temp += bezpts_v();
		    temp *= 0.5;
		}
	    }
	    bezpts_u() = bezpts_v(0);
	}
    }

    
    // Now go in U direction and evaluate at u = 0.5

    if (u_nsteps == 1) {
	
	// do the linear interpolation
        bezpts_u.goto_first();
	bezpts_u().add (bezpts_u(u_order()-1), result);
	result *= 0.5;
    }
    else {
	for (r = 1; r < u_order(); r++) {

	    bezpts_u.goto_first();
	    for (i = 0; i < u_order() - r; i++) {
		XglNuPoint& temp = bezpts_u();
		bezpts_u.goto_next();
		temp += bezpts_u();
		temp *= 0.5;
	    }
	}
	result = bezpts_u(0);
    }

    
} // eval_midpoint



void
XglNuBasisBiBez::eval_midpoint (int u_nsteps, int v_nsteps, Xgl_pt_f3d& midp)
{
   XglNuPoint middle;

   eval_midpoint (u_nsteps, v_nsteps, middle);
   middle.dump_3d_point (midp);
}



//
// Subdivide the basis at (0.5, 0.5)
//

void
XglNuBasisBiBez::subdivide (XglNuBasisBiBez *botleft, XglNuBasisBiBez *topleft,
                       XglNuBasisBiBez *topright, XglNuBasisBiBez *botright)
{
    set_pt_dim_rat();
    
    int i, j , r;

    STATIC_ARRAY (XglNuBasisBiBez, left);
    STATIC_ARRAY (XglNuBasisBiBez, right);
    
    left.set_order (THIS);
    right.set_order (THIS);
    botleft->set_order (THIS);
    topleft->set_order (THIS);
    topright->set_order (THIS);
    botright->set_order (THIS);

    STATIC_ARRAY (XglNuBasisUniBez, bezpts_u);
    bezpts_u.set_order (THIS);

    // First, split the patch into right and left parts
    for (j = 0; j < v_order(); j++) {

        left.goto_elem (0,j);
	right.goto_elem (u_order()-1,j);
	left() = THIS(0,j);
	right() = THIS(u_order()-1,j);

	for (i = 0; i < u_order(); i++)
	    bezpts_u(i) = THIS(i,j);

	for (r = 1; r < u_order(); r++) {
	    bezpts_u.goto_first();
	    for (i = 0; i < u_order() - r; i++) {
		XglNuPoint& temp = bezpts_u();
		bezpts_u.goto_next();
		temp += bezpts_u();
		temp *= 0.5;
	    }

	    left(r,j) = bezpts_u(0);
	    right(u_order()-r-1,j) = bezpts_u(u_order()-r-1);
	}
    }

    STATIC_ARRAY (XglNuBasisUniBez, bezpts_vl);
    STATIC_ARRAY (XglNuBasisUniBez, bezpts_vr);
    
    bezpts_vl.set_order (THIS);
    bezpts_vr.set_order (THIS);

    
    // Now, split left and right parts horizontally

    for (i = 0; i < u_order(); i++) {

        left.goto_elem (i,v_order()-1);
	right.goto_elem (i,v_order()-1);
	(*topleft)(i,v_order()-1) = left();
	(*topright)(i,v_order()-1) = right();
	
	left.goto_elem (i,0);
	right.goto_elem (i,0);
	(*botleft)(i,0) = left();
	(*botright)(i,0) = right();

	bezpts_vl.goto_first();
	bezpts_vr.goto_first();
	bezpts_vl.copy (left, v_order());
	bezpts_vr.copy (right, v_order());
	
	for (r = 1; r < v_order(); r++) {
	    bezpts_vl.goto_first();
	    bezpts_vr.goto_first();
	    for (j = 0; j < v_order() - r; j++) {

		XglNuPoint& templ = bezpts_vl();
		bezpts_vl.goto_next();
		templ += bezpts_vl();
		templ *= 0.5;

		XglNuPoint& tempr = bezpts_vr();
		bezpts_vr.goto_next();
		tempr += bezpts_vr();
		tempr *= 0.5;
	    }

	    (*botleft)(i,r) = bezpts_vl(0);
	    (*topleft)(i,v_order()-r-1) = bezpts_vl(v_order()-r-1);
	    (*botright)(i,r) = bezpts_vr(0);
	    (*topright)(i,v_order()-r-1) = bezpts_vr(v_order()-r-1);
	}
    }
}



//
//  Functions to determine cone of normals
//


//
// Compute the normal bunch for the basis
//

void
XglNuBasisBiBez::normal_bunch (XglNuBasisBiBez& normal_deriv_u,
		               XglNuBasisBiBez& normal_deriv_v,
			       XglNuBasisBiBez& normals)
{
   if (inq_rat()) {

       // N = (nu x nv) w + (p x nu) wv - (p x nv) wu

       STATIC_ARRAY (XglNuBasisBiBez, n1);
       STATIC_ARRAY (XglNuBasisBiBez, n2);
       STATIC_ARRAY (XglNuBasisBiBez, n3);
       STATIC_ARRAY (XglNuBasisBiBez, n4);
       STATIC_ARRAY (XglNuBasisBiBez, w);
       STATIC_ARRAY (XglNuBasisBiBez, wu);
       STATIC_ARRAY (XglNuBasisBiBez, wv);

       get_weight (w);
       normal_deriv_u.get_weight (wu);
       normal_deriv_v.get_weight (wv);

       // Make normal derivatives polynomial
       normal_deriv_u.make_polynomial (); 
       normal_deriv_v.make_polynomial ();

       normal_deriv_u.mul (normal_deriv_v, n1, TRUE);
       w.mul (n1, n2);

       mul (normal_deriv_u, n1, TRUE);
       wv.mul (n1, n3);

       mul (normal_deriv_v, n1, TRUE);
       wu.mul (n1, n4);

       n2.add (n3, n1);
       n1.sub (n4, normals);
   }
   else
       normal_deriv_u.mul (normal_deriv_v, normals, TRUE);
}



//
// Compute the average direction of the normal bunch and the maximum
// deviation angle from this direction
//

void
XglNuBasisBiBez::get_normal_cone (float extent, Xgl_pt_f3d& avedir,
				  float& angcos)
{
    set_pt_dim_rat();

    avedir.x = avedir.y = avedir.z = 0.0;
    angcos = 1.0;

    STATIC_ARRAY (XglNuPtF3dArr, norm_arr);
    
    norm_arr.set_dim (inq_dim_i(), inq_dim_j());

    // Cycle thru the normals and find the bounding box
    float xmin = 2.0, ymin = 2.0, zmin = 2.0;
    float xmax = -2.0, ymax = -2.0, zmax = -2.0;
    
    norm_arr.goto_first();
    FOR_ARRAY (THIS) {

	float eps = extent * 1e-5;
	
	THIS().dump_3d_point (norm_arr());
	
	// If one of the normals is zero, panic -- it can point in any
	// direction!
	if (XGL_VECTOR_IS_ZERO (norm_arr(), eps)) {
	    angcos = -1.0;
	    return;
	}
	
	XglIsqrt::normalize (norm_arr());
	
	float x = norm_arr().x;
	float y = norm_arr().y;
	float z = norm_arr().z;

	if (x < xmin) xmin = x;
	if (x > xmax) xmax = x;
	if (y < ymin) ymin = y;
	if (y > ymax) ymax = y;
	if (z < zmin) zmin = z;
	if (z > zmax) zmax = z;
	
	norm_arr.goto_next();
	
    } END_FOR_ARRAY

    avedir.x = xmin + xmax;
    avedir.y = ymin + ymax;
    avedir.z = zmin + zmax;

    if (XGL_VECTOR_IS_ZERO (avedir)) {

	// Cone covers whole space
	angcos = -1.0;
	return;
    }

    XglIsqrt::normalize_exact (avedir);

    // Now, find the maximum angle (or its minimum cosine)
    FOR_ARRAY (norm_arr) {

	float curcos = XGL_SCALAR_PRODUCT (norm_arr(), avedir);

	if (XGL_IS_LESSER (curcos, 0.0)) {
	    // Cone covers more than halfspace
	    angcos = -1.0;
	    return;
	}

	if (curcos < angcos)
	    angcos = curcos;

    } END_FOR_ARRAY
}



//
// Compute the position of apexes of front- and backfacing cones
// This is done as follows:
//
// 1. Find the bottom plane of the truncated cone.  This plane is
//    is orthogonal to cone axis and no ctrl points lie below this
//    plane.
// 2. Move the tip of the cone to the ctrl point on the bottom plane.
//    Project ctrl points to the above plane parallel to the cone side
//    if they are not already contained in the cone:
//
//        \          /    *       <----- project parallel cone side
//         \        /    /
//          \  *   /    /         <----- this point is inside the cone
//           \    /    /
//            \  /    /
//     ________\/____v__________  bottom plane
//
// 3. Construct the bounding box around the projected points, and find
//    its center.
// 4. Find the largest distance from the above center to a projected point;
//    it is the radius.
// 5. Move the cone parallel to its axis so that it intersects the bottom
//    plane in the circle with the above center and radius.
//

void
XglNuBasisBiBez::cone_apex (Xgl_pt_f3d& apex_front, Xgl_pt_f3d& apex_back,
		       Xgl_pt_f3d& avedir, float angcos)
{
   set_pt_dim_rat();
   
   float min_prod = 1e20;
   float max_prod = -1e20;
   
   STATIC_ARRAY (XglNuPtF3dArr, pt_arr);             // control points
   STATIC_ARRAY (XglNuPtF2dArr, plane_arr);          // projected points
   
   pt_arr.set_dim (inq_dim_i(), inq_dim_j());
   plane_arr.set_dim (inq_dim_i() * inq_dim_j());
   
   // First, find the bottom and the top of the cone
   // by taking scalar products with the average direction
   int bot_index;
   
   pt_arr.goto_first();
   FOR_ARRAY (THIS) {
      
      THIS().dump_3d_point (pt_arr());
      float scalprod = XGL_SCALAR_PRODUCT (pt_arr(), avedir);
      if (scalprod < min_prod) {
	 min_prod = scalprod;
	 bot_index = i;
      }
      if (scalprod > max_prod)
	  max_prod = scalprod;
      
      pt_arr.goto_next();
      
   } END_FOR_ARRAY
       
       
   // The bottom point lies on the plane of the base of the truncated cone
   Xgl_pt_f3d bot = pt_arr(bot_index);
   
   // Find a pair of orthogonal vectors in the above plane.
   // The plane normal is avedir = [x y z].  If x = y = 0, the
   // two vectors are [ 1 0 0 ], [ 0 1 0 ], else they are
   // [ -y x 0 ], [ -x*z, -y*z, x*x + y*y ]
   
   Xgl_pt_f3d axis1, axis2;

   if (XGL_IS_ZERO (avedir.x) && XGL_IS_ZERO (avedir.y)) {
      axis1.x = axis2.y = 1.0;
      axis1.y = axis1.z = axis2.x = axis2.z = 0.0;
   }
   else {
      axis1.x = -avedir.y;
      axis1.y = avedir.x;
      axis1.z = 0.0;
      axis2.x = - avedir.x * avedir.z;
      axis2.y = - avedir.y * avedir.z;
      axis2.z = avedir.x * avedir.x + avedir.y * avedir.y;
      XglIsqrt::normalize_exact (axis1);
      XglIsqrt::normalize_exact (axis2);
   }
   
   // Now, cycle thru all the points again.  Project the points
   // down to the cone bottom plane parallel to cone sides.  Find the
   // bounding box of this points in terms of axis1 and axis2.
   
   float min1 = 1e20, min2 = 1e20, max1 = -1e20, max2 = -1e20;
   
   // Tangent of the cone angle and its square
   float angtan = sqrt (1.0 - angcos * angcos) / angcos;
   float angtan2 = angtan * angtan;
   
   int num_pts = 0;                  // number of points projected
   
   plane_arr.goto_first();
   FOR_ARRAY (pt_arr) {
      
      Xgl_pt_f3d curvec;
      XGL_VECTOR_COMPUTE (bot, pt_arr(), curvec);
      
      // distance from the point to the bottom plane
      float height = XGL_SCALAR_PRODUCT (curvec, avedir);
      
      // If the point is inside cone with the tip at bot, ignore it.
      // This happens if the horizontal distance from the axis to the point
      // is greater than to the code side.
      float height2 = height * height;
      float horlen = XGL_SCALAR_PRODUCT (curvec, curvec) - height2;
      if (XGL_IS_LESSER_EQUAL (horlen, height2 * angtan2))
	  continue;
      
      // Now, find the vector from bot to the projection of the current point
      // to the bottom plane parallel to cone side
      Xgl_pt_f3d plane_dir;
      
      horlen = sqrt (horlen);
      float ratio = (horlen - height * angtan) / horlen;
      plane_dir.x = ratio * (curvec.x - height * avedir.x);
      plane_dir.y = ratio * (curvec.y - height * avedir.y);
      plane_dir.z = ratio * (curvec.z - height * avedir.z);
      
      // Get the position in axis1, axis2 coord system
      float pos1 = XGL_SCALAR_PRODUCT (plane_dir, axis1);
      float pos2 = XGL_SCALAR_PRODUCT (plane_dir, axis2);
      
      if (pos1 < min1)
	  min1 = pos1;
      if (pos1 > max1)
	  max1 = pos1;
      if (pos2 < min2)
	  min2 = pos2;
      if (pos2 > max2)
	  max2 = pos2;

      plane_arr().x = pos1;
      plane_arr().y = pos2;

      plane_arr.goto_next();
      num_pts++;
      
   } END_FOR_ARRAY
       
   // Get the center of the bounding box.  It is also the center
   // of the circle = intersection of the cone with the bottom plane
   float center1 = 0.5 * (max1 + min1);
   float center2 = 0.5 * (max2 + min2);
   
   Xgl_pt_f3d center;
   center.x = bot.x + center1 * axis1.x + center2 * axis2.x;
   center.y = bot.y + center1 * axis1.y + center2 * axis2.y;
   center.z = bot.z + center1 * axis1.z + center2 * axis2.z;

   // Get the radius of the above circle.  Cycle thru all the projected
   // points and find the maximum distance to the center.  Compute
   // the distance in 2D coord system of axis1, axis2
   
   float radius2 = (center1 - min1) * (center1 - min1) + 
		   (center2 - min2) * (center2 - min2);

   FOR_ARRAY_RANGE (plane_arr, 0, num_pts - 1) {

      Xgl_pt_f2d center_pt;

      center_pt.x = plane_arr().x - center1;
      center_pt.y = plane_arr().y - center2;

      float dist2 = center_pt.x * center_pt.x + center_pt.y * center_pt.y;
      if (dist2 > radius2)
	 radius2 = dist2;
   
   } END_FOR_ARRAY
   
   float radius = sqrt (radius2);
   
   // Now, the apex for backfacing cone
   apex_back.x = center.x - radius * angtan * avedir.x;
   apex_back.y = center.y - radius * angtan * avedir.y;
   apex_back.z = center.z - radius * angtan * avedir.z;
   
   // Apex for the frontfacing cone.  The length of the cone
   // is max_prod - min_prod
   float mult = max_prod - min_prod + 
       (radius + (max_prod - min_prod) * angtan) * angtan;
   apex_front.x = center.x + mult * avedir.x;
   apex_front.y = center.y + mult * avedir.y;
   apex_front.z = center.z + mult * avedir.z;
 
}








