/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUGEOMOPS_H
#define _XGLI_NUGEOMOPS_H

#pragma ident	"@(#)NuGeomOps.h	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGeomOps.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun 13 09:36:47 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb  5 17:02:38 1992 by Leon Shirman
 *
 * Geometry inline functions that are used in the NURBS code
 *
 ************************************************************************/

#include "NuSmallXgl.h"


// constants
const float XGL_NU_EPSILON        = 1.E-4;
const float XGL_NU_EPSILON_X_2    = 2.E-4;
const float XGL_NU_INFINITY       = 1E20;



#define ABS(x)  ( (x > 0.) ? (x) : -(x) )

static inline int
XGL_MAX (const int a, const int b)
{
   return (a > b) ? a : b;
}

static inline int
XGL_MIN (const int a, const int b)
{
   return (a < b) ? a : b;
}

static inline float
XGL_MAX (const float a, const float b)
{
   return (a > b) ? a : b;
}

static inline float
XGL_MIN (const float a, const float b)
{
   return (a < b) ? a : b;
}

static inline int
XGL_CLAMP (const int a, const int max_val)
{
   return (a < max_val) ? a : max_val;
}

// Define as macro bcos stupid compiler can't
// inline two or more of these in one expression
// Revert to (commented) inlines when compiler can do that.

#define XGL_IS_ZERO_EPS(val,eps)  (ABS (val) < (eps))
#define XGL_IS_ZERO(val)          (XGL_IS_ZERO_EPS (val, XGL_NU_EPSILON))

#define XGL_IS_EQUAL(a,b)         (XGL_IS_ZERO (a-b))
#define XGL_IS_LESSER(a,b)        (a < b - XGL_NU_EPSILON)
#define XGL_IS_GREATER(a,b)       (a > b + XGL_NU_EPSILON)
#define XGL_IS_GREATER_EQUAL(a,b) (a > b - XGL_NU_EPSILON)
#define XGL_IS_LESSER_EQUAL(a,b)  (a < b + XGL_NU_EPSILON)


// static inline Xgl_boolean
// XGL_IS_ZERO (const float val, const float eps)
// { 
//    return (val > -eps && val < eps);
// };
// 
// static inline Xgl_boolean
// XGL_IS_ZERO (const float val)
// { 
//    return (val > -XGL_NU_EPSILON && val < XGL_NU_EPSILON);
// };
// 
// 
// static inline Xgl_boolean
// XGL_IS_EQUAL (const float a, const float b)
// {
//    float val = a-b;
//    return (XGL_IS_ZERO (a-b));
//}
// 
// 				   
// static inline Xgl_boolean
// XGL_IS_LESSER (const float a,  const float b)
// {
//    return (a < b - XGL_NU_EPSILON);
// }
// 
// static inline Xgl_boolean
// XGL_IS_GREATER (const float a, const float b)
// {
//    return (a > b + XGL_NU_EPSILON);
// }
// 
// 
// static inline Xgl_boolean
// XGL_IS_GREATER_EQUAL (const float a, const float b)
// {
//    return (a > b - XGL_NU_EPSILON);
// }
// 
// static inline Xgl_boolean
// XGL_IS_LESSER_EQUAL (const float a, const float b)
// {
//    return ( a < b + XGL_NU_EPSILON );
// }



static inline Xgl_boolean
XGL_IS_INFINITE (const float a)
{
   return ( a >= XGL_NU_INFINITY || a <= -XGL_NU_INFINITY );
}


static inline Xgl_boolean
XGL_IS_IN_RANGE (const float val,
		 const float min_val, const float max_val)
{
   return (XGL_IS_GREATER_EQUAL (val, min_val) &&
	   XGL_IS_LESSER_EQUAL  (val, max_val));
}


// Clamping to [min, max]
// Return TRUE if val is definitely out of range

static inline Xgl_boolean
XGL_CLAMP_RANGE (const float val, float& out_val,
		 const float min_val = 0., const float max_val = 1.,
		 const float eps = XGL_NU_EPSILON)
{
   if (val < min_val) {
      out_val = min_val;
      return ! XGL_IS_ZERO_EPS (val-min_val, eps);
   }

   else if (val > max_val) {
      out_val = max_val;
      return ! XGL_IS_ZERO_EPS (val-max_val, eps);
   }

   else {
      out_val = val;
      return FALSE;
   }   
}



static inline int
XGL_NU_GET_NSTEPS (const float range, const float step)
{
   return int ((range - XGL_NU_EPSILON_X_2) / step) + 1;
}




// Some elementary operations on Xgl_pt_f2d, Xgl_pt_f3d 

static inline Xgl_boolean
XGL_IS_EQUAL_PT (const Xgl_pt_f2d& pt1, const Xgl_pt_f2d& pt2)
{
   return (XGL_IS_EQUAL (pt1.x, pt2.x) &&
	   XGL_IS_EQUAL (pt1.y, pt2.y));
}

static inline void 
XGL_VECTOR_COMPUTE (const Xgl_pt_f3d& start, const Xgl_pt_f3d& end,
		    Xgl_pt_f3d& result)
{
    result.x = end.x - start.x;
    result.y = end.y - start.y;
    result.z = end.z - start.z;
}

static inline void
XGL_VECTOR_NEGATE (Xgl_pt_f3d& vector)
{
   vector.x = - vector.x;
   vector.y = - vector.y;
   vector.z = - vector.z;
}

static inline Xgl_boolean
XGL_VECTOR_IS_ZERO (const Xgl_pt_f3d& vector,
		    const float eps = XGL_NU_EPSILON)
{
    return (ABS (vector.x) < eps &&
	    ABS (vector.y) < eps &&
	    ABS (vector.z) < eps);
}

static inline void
XGL_VECTOR_AVERAGE (const Xgl_pt_f3d& v1,
		    const Xgl_pt_f3d& v2,
		    const Xgl_pt_f3d& v3,
		    Xgl_pt_f3d& result)
{
    result.x = (v1.x + v2.x + v3.x) / 3.;
    result.y = (v1.y + v2.y + v3.y) / 3.;
    result.z = (v1.z + v2.z + v3.z) / 3.;
}

static inline const float
XGL_SCALAR_PRODUCT (const Xgl_pt_f3d& v1, const Xgl_pt_f3d& v2)
{
    return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
}

static inline void
XGL_CROSS_PRODUCT (const Xgl_pt_f3d& v1, const Xgl_pt_f3d& v2,
		   Xgl_pt_f3d& result)
{
    result.x = v1.y * v2.z - v1.z * v2.y;
    result.y = v1.z * v2.x - v1.x * v2.z;
    result.z = v1.x * v2.y - v1.y * v2.x;
}

//
// Make the length of vect close to 1.  Assumes that vect is non-zero
//
static inline void
XGL_VECTOR_ADJUST_LENGTH (Xgl_pt_f3d& vect)
{
     float invlen = 1.0 / (ABS(vect.x) + ABS(vect.y) + ABS(vect.z));
     vect.x *= invlen;
     vect.y *= invlen;
     vect.z *= invlen;
}


#endif  /* _XGLI_NUGEOMOPS_H */
