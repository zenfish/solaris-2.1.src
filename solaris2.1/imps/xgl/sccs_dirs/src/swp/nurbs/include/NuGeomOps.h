/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GEOMOPS_H
#define _XGLI_GEOMOPS_H

#ident	"@(#)NuGeomOps.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuGeomOps.h	1.3	92/06/12 SMI"
//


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
XGL_MAX (int a, int b)
{
   return (a > b) ? a : b;
}

static inline int
XGL_MIN (int a, int b)
{
   return (a < b) ? a : b;
}

static inline float
XGL_MAX (float a, float b)
{
   return (a > b) ? a : b;
}

static inline float
XGL_MIN (float a, float b)
{
   return (a < b) ? a : b;
}

static inline int
XGL_CLAMP (int a, int max_val)
{
   return (a < max_val) ? a : max_val;
}


static inline Xgl_boolean
XGL_IS_ZERO (float val) 
{ 
   return ( ABS (val) < XGL_NU_EPSILON );
};

static inline Xgl_boolean
XGL_IS_ZERO (float val, float eps)
{ 
   return ( ABS (val) < eps );
};

static inline Xgl_boolean
XGL_IS_EQUAL ( float a, float b )
{
   return ( XGL_IS_ZERO ( a-b ) );
}

static inline Xgl_boolean
XGL_IS_LESSER ( float a, float b )
{
   return ( a < b - XGL_NU_EPSILON );
}

static inline Xgl_boolean
XGL_IS_GREATER ( float a, float b )
{
   return ( a > b + XGL_NU_EPSILON );
}


static inline Xgl_boolean
XGL_IS_GREATER_EQUAL ( float a, float b )
{
   return ( a > b - XGL_NU_EPSILON );
}

static inline Xgl_boolean
XGL_IS_LESSER_EQUAL ( float a, float b )
{
   return ( a < b + XGL_NU_EPSILON );
}

static inline Xgl_boolean
XGL_IS_INFINITE ( float a )
{
   return ( a >= XGL_NU_INFINITY || a <= -XGL_NU_INFINITY );
}


static inline Xgl_boolean
XGL_IS_IN_RANGE (float val, float min_val, float max_val)
{
   return (XGL_IS_GREATER_EQUAL (val, min_val) &&
	   XGL_IS_LESSER_EQUAL  (val, max_val));
}


// Clamping to [min, max]
// Return TRUE if val is definitely out of range

static inline Xgl_boolean
XGL_CLAMP_RANGE (float val, float& out_val,
		 float min_val = 0., float max_val = 1.,
		 float eps = XGL_NU_EPSILON)
{
   if (val < min_val) {
      out_val = min_val;
      return ! XGL_IS_ZERO (val-min_val, eps);
   }

   else if (val > max_val) {
      out_val = max_val;
      return ! XGL_IS_ZERO (val-max_val, eps);
   }

   else {
      out_val = val;
      return FALSE;
   }   
}



static inline int
XGL_NU_GET_NSTEPS (float range, float step)
{
   return int ((range - XGL_NU_EPSILON_X_2) / step) + 1;
}




// Some elementary operations on Xgl_pt_f2d, Xgl_pt_f3d 

static inline Xgl_boolean
XGL_IS_EQUAL_PT (Xgl_pt_f2d& pt1, Xgl_pt_f2d& pt2)
{
   return (XGL_IS_EQUAL (pt1.x, pt2.x) &&
	   XGL_IS_EQUAL (pt1.y, pt2.y));
}

static inline void 
XGL_VECTOR_COMPUTE (Xgl_pt_f3d& start, Xgl_pt_f3d& end, Xgl_pt_f3d& result)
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
XGL_VECTOR_IS_ZERO (Xgl_pt_f3d& vector, float eps = XGL_NU_EPSILON)
{
    return (XGL_IS_ZERO (vector.x, eps) &&
	    XGL_IS_ZERO (vector.y, eps) &&
	    XGL_IS_ZERO (vector.z, eps));
}

static inline void
XGL_VECTOR_AVERAGE (Xgl_pt_f3d& v1, Xgl_pt_f3d& v2, Xgl_pt_f3d& v3,
		Xgl_pt_f3d& result)
{
    result.x = (v1.x + v2.x + v3.x) / 3.;
    result.y = (v1.y + v2.y + v3.y) / 3.;
    result.z = (v1.z + v2.z + v3.z) / 3.;
}

static inline float
XGL_SCALAR_PRODUCT (Xgl_pt_f3d& v1, Xgl_pt_f3d& v2)
{
    return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
}

static inline void
XGL_CROSS_PRODUCT (Xgl_pt_f3d& v1, Xgl_pt_f3d& v2, Xgl_pt_f3d& result)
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


#endif  /* _XGLI_GEOMOPS_H */
