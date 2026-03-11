/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPOINT_H
#define _XGLI_NUPOINT_H

#pragma ident	"@(#)NuPoint.h	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPoint.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Aug 15 12:50:07 1992 by Zoran Popovic
 * Last Modified: Tue Mar 17 19:29:57 1992 by Srikanth Subramaniam
 *
 * This class represents a general control point of a polynomial basis.
 * 
 * The only things stored in the class are float values of the coordinates.
 * The dimension and rationality of the XglNuPoint are "static" (global). This
 * enables an array of Points to optimize on storage by allocating the
 * minimum number of floats, and casting them as Points.
 * Before every operation on a XglNuPoint, the global dimension and
 * rationality must be set.
 * (Look at XglNuPointArr to see how this is done).
 *
 * The XglNuPoint class has operations for addition, subtraction, etc which
 * perform the operation for each coordinate. It also transforms itself,
 * and performs operations pertaining to rational points (wdivide, getting
 * and setting weights, etc)
 *
 * This class  may look a little "non-object-oriented", because the code has
 * been optimized heavily.
 *
 ************************************************************************/


// Includes

#include "NuGeomUtil.h"


// Constants

const int XGL_NU_MAX_DIMENSION = 4;


// Types

class XglNuPoint;
typedef void (XglNuPoint::*AddMulProc) (XglNuPoint&, float);
typedef void (XglNuPoint::*MulAddProc) (float, XglNuPoint&, XglNuPoint&);
typedef void (XglNuPoint::*MulEqualProc) (float);
typedef void (XglNuPoint::*AddEqualProc) (XglNuPoint&);


// Class

class XglNuPoint {

   public:

     // Constructors

     XglNuPoint() {};
     XglNuPoint(float x);
     XglNuPoint(float wx, float wy_or_w);
     XglNuPoint(float wx, float wy, float wz_or_w);
     XglNuPoint(float wx, float wy, float wz, float w);

     XglNuPoint(const XglNuPoint& pnt);		// Copy creator
     XglNuPoint& operator= (const XglNuPoint& other);

   
#ifdef XGL_DBG_NURBS
     // These are used by SurfTool only
   
     XglNuPoint(float first, float second, Xgl_nu_rat rat1);
     XglNuPoint(float first, float second, float third, Xgl_nu_rat rat1);
     XglNuPoint(float xx, float yy,float zz, float ww, Xgl_nu_rat rat1);
#endif /* XGL_DBG_NURBS */


     // Set coords to 0
     void clear();

     // Set & inquire X, Y, Z, W values.

     float *inq_coords()                  { return coords; }
     void set_coord(int ix, float val)    { coords[ix] = val; }
   
     void set_x (float x)                 { set_coord (0, x * inq_weight()); }
     void set_y (float y)                 { set_coord (1, y * inq_weight()); }
     void set_z (float z)                 { set_coord (2, z * inq_weight()); }
     
     void set_weight(float w) { coords[dim-1] = w; };
     float inq_weight();

   
     // Dump to real point
     void dump_3d_point (Xgl_pt_f3d& pnt);
     void dump_2d_point (Xgl_pt_f2d& pnt);
     void dump_1d_point (float& pnt);

     // Get out the 4d point
     void dump_4d_point (float& x, float& y, float& z, float& w);

     // Distance of point from origin
     float distance();

     // Square of the distance -- for speed up only
     float distance2();


     // Compile: Get and set the non-rational and weight parts. R
     // (Used for derivatives of rationals R = P/W)

     void get_non_rat(XglNuPoint& pnt);
     void set_non_rat(XglNuPoint& pnt);

     void set_weight(XglNuPoint& pnt)
	{ coords[dim-1] = pnt.coords[0]; };
     void get_weight(XglNuPoint& pnt)
	{ pnt.coords[0] = coords[dim-1]; };

     // divide everything by w and make the point non-rational
     void wdivide();

			      
     // Is the point equal to the other?
     Xgl_boolean is_equal (XglNuPoint& other, float eps);
   
     // XglNuPoint-point and XglNuPoint-scalar arithmetic

     void add (XglNuPoint& other, XglNuPoint& result);
     void sub (XglNuPoint& other, XglNuPoint& result);
     void mul (float scalar, XglNuPoint& result);
     void mul (XglNuPoint& other, XglNuPoint& result);

     void cross_mul (XglNuPoint& other, XglNuPoint& result);

     void operator-= (XglNuPoint& other);

     // The following three operators call diff fns depending on dimension
     // This is to optimize by loop unravelling (we need it!)

     // Add in place
     void operator+= (XglNuPoint& other)
	 { (this->*addequal_proc[dim-1])(other); }

     // this += other * scalar
     void addmul (XglNuPoint& other, float scalar)
	 { (this->*addmul_proc[dim-1])(other, scalar); };

     // this = this * scalar + other
     void muladd (float scalar, XglNuPoint& other, XglNuPoint& result)
	 { (this->*muladd_proc[dim-1])(scalar, other, result); };

     // Multiply with scalar in-place
     void operator*= (float scalar)
	 { (this->*mulequal_proc[dim-1]) (scalar); };

     // Transform a param space ctrl point
     // 1. from global B-spline to local patch coords
     void xform_param (float umin, float vmin,
		       float urange, float vrange, XglNuPoint& result);
     // 2. Transform from main patch to subdivided patch coordinates
     void xform_subdiv (int u_loc, int v_loc, XglNuPoint& result);

   
   
     // Static inquire and set rationality and dimension
     static int inq_pt_dim ()     { return dim; };
     static Xgl_nu_rat inq_rat () { return rat; };
     static void set_pt_dim_rat (int dim1, Xgl_nu_rat rat1)
	 { dim = dim1; rat = rat1; };
     static void set_pt_dim (int dim1) { dim = dim1; };
     static void set_rat (Xgl_nu_rat rat1) { rat = rat1; };

#ifdef XGL_DBG_NURBS
     // write point in sof format
     void sof_write (ofstream&);
     
     // output operator
     friend ostream& operator<< ( ostream&, XglNuPoint& );

#endif /* XGL_DBG_NURBS */

     
   
   protected:

     float coords[XGL_NU_MAX_DIMENSION]; // If rat, w is in last coord

     static int dim;                     // global dimension and
     static Xgl_nu_rat rat;              // rationality

     static AddMulProc addmul_proc[XGL_NU_MAX_DIMENSION];
     static MulAddProc muladd_proc[XGL_NU_MAX_DIMENSION];
     static MulEqualProc mulequal_proc[XGL_NU_MAX_DIMENSION];
     static AddEqualProc addequal_proc[XGL_NU_MAX_DIMENSION];
   
     // These are operators specific to particular point dimensions
     // (Facilitates loop unravelling)
     
     void addequal_1 (XglNuPoint& other);
     void addequal_2 (XglNuPoint& other);
     void addequal_3 (XglNuPoint& other);
     void addequal_4 (XglNuPoint& other);

     void addmul_1 (XglNuPoint& other, float scalar);
     void addmul_2 (XglNuPoint& other, float scalar);
     void addmul_3 (XglNuPoint& other, float scalar);
     void addmul_4 (XglNuPoint& other, float scalar);

     void muladd_1 (float scalar, XglNuPoint& other, XglNuPoint& result);
     void muladd_2 (float scalar, XglNuPoint& other, XglNuPoint& result);
     void muladd_3 (float scalar, XglNuPoint& other, XglNuPoint& result);
     void muladd_4 (float scalar, XglNuPoint& other, XglNuPoint& result);

     void mulequal_1 (float scalar);
     void mulequal_2 (float scalar);
     void mulequal_3 (float scalar);
     void mulequal_4 (float scalar);


   private:


};


#endif  /* _XGLI_NUPOINT_H */
