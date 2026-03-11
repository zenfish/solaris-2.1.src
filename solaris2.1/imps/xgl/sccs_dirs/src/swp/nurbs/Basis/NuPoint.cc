/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPoint.cc	1.12	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuPoint.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Aug 15 12:50:07 1992 by Zoran Popovic
 * Last Modified: Wed Sep 23 13:44:45 1992 by Srikanth Subramaniam
 *
 * Implementation of the XglNuPoint class
 *
 ************************************************************************/


// Includes

#include "NuPoint.h"
#include <math.h>



// Declarations for loop-unravellers (!)

AddEqualProc XglNuPoint::addequal_proc[XGL_NU_MAX_DIMENSION] = {

   XglNuPoint::addequal_1,
   XglNuPoint::addequal_2,
   XglNuPoint::addequal_3,
   XglNuPoint::addequal_4
};
   
AddMulProc XglNuPoint::addmul_proc[XGL_NU_MAX_DIMENSION] = {

   XglNuPoint::addmul_1,
   XglNuPoint::addmul_2,
   XglNuPoint::addmul_3,
   XglNuPoint::addmul_4
};

MulAddProc XglNuPoint::muladd_proc[XGL_NU_MAX_DIMENSION] = {

   XglNuPoint::muladd_1,
   XglNuPoint::muladd_2,
   XglNuPoint::muladd_3,
   XglNuPoint::muladd_4
};

MulEqualProc XglNuPoint::mulequal_proc[XGL_NU_MAX_DIMENSION] = {

   XglNuPoint::mulequal_1,
   XglNuPoint::mulequal_2,
   XglNuPoint::mulequal_3,
   XglNuPoint::mulequal_4
};


int XglNuPoint::dim = 4;
Xgl_nu_rat XglNuPoint::rat = XGL_NU_RATIONAL;



//
// Constructors
//

// Direct constructors - set coordinate values

XglNuPoint::XglNuPoint (float wx)
{
   coords[0] = wx;
}

XglNuPoint::XglNuPoint (float wx, float wy_or_w)
{
   coords[0] = wx;
   coords[1] = wy_or_w; 
}

XglNuPoint::XglNuPoint (float wx, float wy, float wz_or_w)
{
   coords[0] = wx;
   coords[1] = wy;
   coords[2] = wz_or_w;
   
}

XglNuPoint::XglNuPoint (float wx, float wy, float wz, float w)
{
   coords[0] = wx;
   coords[1] = wy;
   coords[2] = wz;
   coords[3] = w;
}



#ifdef XGL_DBG_NURBS

XglNuPoint::XglNuPoint (float first, float second, Xgl_nu_rat rat1) 
{
     if (rat1)
	 coords[0] = first * second;
     else
	 coords[0] = first;
     coords[1] = second;
}

XglNuPoint::XglNuPoint (float first, float second, float third, Xgl_nu_rat rat1)
{
     if (rat1) {
	 coords[0] = first * third;
	 coords[1] = second * third;
     }
     else {
	 coords[0] = first;
	 coords[1] = second;
     }
     coords[2] = third;
}


XglNuPoint::XglNuPoint(float first, float second, float third, float fourth, 
	      Xgl_nu_rat rat1)  
{
     if (rat1) {
	 coords[0] = first * fourth;
	 coords[1] = second * fourth;
	 coords[2] = third * fourth;
     }
     else {
	 coords[0] = first;
	 coords[1] = second;
	 coords[2] = third;
     }
     coords[3] = fourth;
}


#endif /* XGL_DBG_NURBS */



//
// Copy constructors
//

XglNuPoint::XglNuPoint(const XglNuPoint& point) 
{
   ARRCPY ( float, dim, coords, point.coords );
}

XglNuPoint&
XglNuPoint::operator= (const XglNuPoint& other)
{
    ARRCPY ( float, dim, coords, other.coords );
    return *this;
}



//
// Set the coordinates to 0
//

void 
XglNuPoint::clear ()
{
   memset ((char *) coords, 0, dim * sizeof (float));
}




// Inquire the weight

float
XglNuPoint::inq_weight()
{
   return (inq_rat()) ? coords[dim-1] : 1.;
}


//
// These functions get and set the non-rational and weight parts of 
// a rational point. These are used for derivative computations


void 
XglNuPoint::get_non_rat (XglNuPoint& pnt) // Get the non-rat part
{
     ARRCPY ( float, dim - 1, pnt.coords, coords );     
}



void 
XglNuPoint::set_non_rat (XglNuPoint& pnt) // Set the non-rat part of a point
{
     ARRCPY ( float, dim - 1, coords, pnt.coords );   
}


void
XglNuPoint::wdivide()	// Make the point non-rational
{
    int dim1 = dim - 1;
    float onebyw = 1.0 / coords[dim1];
    float *coord1 = coords;
    for (int i = 0; i < dim1; i++)
	 *coord1 = *coord1++ * onebyw;
}

    

//
// Arithmetic operations
//

void 
XglNuPoint::operator-= (XglNuPoint& other)
{

     register float *coords1 = coords;
     register float *coords2 = other.coords;

     for (register int i = 0; i < dim; i++)
	*coords1 = *coords1++ - *coords2++;

}




// 
// This macro is used by the different addequal_? routines. Rather than 
// use a function, we use this macro bcos the for loop can be unravelled.

#define ADDEQUAL(other,dim)						      \
{									      \
     register float *coords1 = coords;					      \
     register float *coords2 = other.coords;                                  \
									      \
     for (register int i = 0; i < dim; i++)				      \
	*coords1++ += *coords2++;                                             \
}									      


// 
// The addequal_? routines
// 

void
XglNuPoint::addequal_4 (XglNuPoint& other)
{
   ADDEQUAL (other, 4);
}

void
XglNuPoint::addequal_3 (XglNuPoint& other)
{
   ADDEQUAL (other, 3);
}

void
XglNuPoint::addequal_2 (XglNuPoint& other)
{
   ADDEQUAL (other, 2);
}

void
XglNuPoint::addequal_1 (XglNuPoint& other)
{
   ADDEQUAL (other, 1);
}





// 
// This macro is used by the different mulequal_? routines. Rather than 
// use a function, we use this macro bcos the for loop can be unravelled.

#define MULEQUAL(scalar,dim)						      \
{									      \
     register float *coords1 = coords;					      \
									      \
     for (register int i = 0; i < dim; i++)				      \
	*coords1++ *= scalar;						      \
}									      



// 
// The mulequal_? routines
// 

void
XglNuPoint::mulequal_4 (float scalar)
{
   MULEQUAL (scalar, 4);
}

void
XglNuPoint::mulequal_3 (float scalar)
{
   MULEQUAL (scalar, 3);
}

void
XglNuPoint::mulequal_2 (float scalar)
{
   MULEQUAL (scalar, 2);
}

void
XglNuPoint::mulequal_1 (float scalar)
{
   MULEQUAL (scalar, 1);
}


//
// Check if the points are equal
//
Xgl_boolean
XglNuPoint::is_equal (XglNuPoint& other, float eps)
{
     register float *coords1 = coords;
     register float *coords2 = other.coords;

     if (rat) {
	
	float invw1 = 1.0 / inq_weight();
	float invw2 = 1.0 / other.inq_weight();
	for (register int i = 0; i < dim - 1; i++) {
	   float diff = invw1 * *coords1 - invw2 * *coords2;
	   if (! XGL_IS_ZERO_EPS (diff, eps))
	      return FALSE;
	   coords1++;
	   coords2++;
	}
     }
     else {
     
	for (register int i = 0; i < dim; i++) {
	   if (! XGL_IS_ZERO_EPS (*coords1 - *coords2, eps))
	      return FALSE;
	   coords1++;
	   coords2++;
	}
     }
     
     return TRUE;
}



// 
// Add, subtract another point and put result in a third point
// 

void
XglNuPoint::add (XglNuPoint& other, XglNuPoint& result)
{
     register float *coords1 = coords;
     register float *coords2 = other.coords;
     register float *coords3 = result.coords;

     for (register int i = 0; i < dim; i++)
	*coords3++ = *coords1++ + *coords2++;

}


void 
XglNuPoint::sub (XglNuPoint& other, XglNuPoint& result)
{
     register float *coords1 = coords;
     register float *coords2 = other.coords;
     register float *coords3 = result.coords;


     for (register int i = 0; i < dim; i++)
	*coords3++ = *coords1++ - *coords2++;

}



// 
// Multiply a point with a scalar
// 

void
XglNuPoint::mul (float scalar, XglNuPoint& result) 	
{
     register float *coords1 = coords;
     register float *coords2 = result.coords;

     for (register int i = 0; i < dim; i++)
	*coords2++ = *coords1++ * scalar;

}



// 
// Multiply a point with another point (which is assumed to be 1D, and
// hence a scalar)
// 

void
XglNuPoint::mul (XglNuPoint& other, XglNuPoint& result)
{
    // Assumes that other point is 1-dimensional
    mul (other.coords[0], result);
}



//
// Compute the cross product: result = other x this
//

void
XglNuPoint::cross_mul (XglNuPoint& other, XglNuPoint& result)
{
    result.coords[0] = other.coords[1]*coords[2] - other.coords[2]*coords[1];
    result.coords[1] = other.coords[2]*coords[0] - other.coords[0] * coords[2];
    result.coords[2] = other.coords[0]*coords[1] - other.coords[1] * coords[0];
}
    

//
// point = point + (other * scalar)
//
// Use this macro to unravel loops
//

#define ADDMUL(other,scalar,dim)					      \
{									      \
     register float *coords1 = coords;					      \
     register float *coords2 = other.coords;				      \
									      \
     for (register int i = 0; i < dim; i++)				      \
	*coords1++ += (*coords2++ * scalar);				      \
}


void 
XglNuPoint::addmul_4 (XglNuPoint& other, float scalar)
{
   ADDMUL (other, scalar, 4);
}


void 
XglNuPoint::addmul_3 (XglNuPoint& other, float scalar)
{
   ADDMUL (other, scalar, 3);
}

void 
XglNuPoint::addmul_2 (XglNuPoint& other, float scalar)
{
   ADDMUL (other, scalar, 2);
}


void 
XglNuPoint::addmul_1 (XglNuPoint& other, float scalar)
{
   ADDMUL (other, scalar, 1);
}



//
// point = point * scalar + other
//
// Use this macro to unravel loops
//

#define MULADD(scalar,other,result,dim)					      \
{									      \
     register float *coords1 = coords;					      \
     register float *coords2 = other.coords;				      \
     register float *coords3 = result.coords;                                 \
									      \
     for (register int i = 0; i < dim; i++)		                      \
        (*coords3++) = (*coords1++) * scalar + (*coords2++);                  \
}


void 
XglNuPoint::muladd_4 (float scalar, XglNuPoint& other, XglNuPoint& result)
{
   MULADD (scalar, other, result, 4);
}


void 
XglNuPoint::muladd_3 (float scalar, XglNuPoint& other, XglNuPoint& result)
{
   MULADD (scalar, other, result, 3);
}

void 
XglNuPoint::muladd_2 (float scalar, XglNuPoint& other, XglNuPoint& result)
{
   MULADD (scalar, other, result, 2);
}


void 
XglNuPoint::muladd_1 (float scalar, XglNuPoint& other, XglNuPoint& result)
{
   MULADD (scalar, other, result, 1);
}



/////////////////////////

// These functions return PHIGS points

void 
XglNuPoint::dump_1d_point(float& pnt) 
{
     if (rat)
	 pnt = coords[0] / coords[1];
     else
	 pnt = coords[0];
}


void 
XglNuPoint::dump_2d_point(Xgl_pt_f2d& pnt) 
{
     register float *coord1 = coords;
     if (rat) {
	 float onebyw = 1. / coords[2];
	 pnt.x = *coord1++ * onebyw;
	 pnt.y = *coord1 * onebyw;
     }
     else {
	 pnt.x = *coord1++;
	 pnt.y = *coord1;
     }
}



void 
XglNuPoint::dump_3d_point(Xgl_pt_f3d& pnt) 
{
     register float *coord1 = coords;
     if (rat) {
	 float onebyw = 1. / coords[3];
	 pnt.x = *coord1++ * onebyw;
	 pnt.y = *coord1++ * onebyw;
	 pnt.z = *coord1 * onebyw;
     }
     else {
	 pnt.x = *coord1++;
	 pnt.y = *coord1++;
	 pnt.z = *coord1;
     }
}



//
// Get out the 4d point
//
void
XglNuPoint::dump_4d_point (float& x, float& y, float& z, float& w)
{
   register float *coord1 = coords;

   x = *coord1++;
   y = *coord1++;
   
   if (rat) {
      z = *coord1++;
      w = *coord1;
   }
   else {
      z = *coord1;
      w = 1.0;
   }
}



// Square of the distance of point from origin

float 
XglNuPoint::distance2() 
{
     register float sum = 0.0;
     register const float *coord1 = coords;

     if (rat) {
     
	for (register int i = 0; i < inq_pt_dim() - 1; i++) {
	   sum += *coord1 * *coord1;
	   coord1++;
	}
	float w = inq_weight();
	return (sum / (w * w));
     }
     else {

	for (register int i = 0; i < inq_pt_dim(); i++) {
	   sum += *coord1 * *coord1;
	   coord1++;
	}
	return (sum);
     }
}


// Distance of point from origin

float 
XglNuPoint::distance() 
{
     return (1.0 / ((float) sqrt (distance2())) );
}




// 
// Transform a param space point from global B-spline coordinates to 
// local patch coordinates
//

void
XglNuPoint::xform_param (float umin, float vmin, float urange, float vrange,
		    XglNuPoint& result)
{
   // Sanity check
#ifdef XGL_DBG_NURBS   
   int actual_pt_dim = inq_rat() ? inq_pt_dim()-1 : inq_pt_dim();
   if (actual_pt_dim != 2)
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuPoint::xform_param",
		     "XglNuNuPoint.has to be 2D");
#endif XGL_DBG_NURBS

   
   float weight = inq_weight();
   result.coords[0] = (coords[0] - umin * weight) / urange;
   result.coords[1] = (coords[1] - vmin * weight) / vrange;

   if (inq_rat())
       result.coords[2] = coords[2];
}




// 
// Transform a param space point from main patch to subdivided patch
// coordinates
//

void
XglNuPoint::xform_subdiv (int u_loc, int v_loc, XglNuPoint& result)
{
   
   // Sanity check
#ifdef XGL_DBG_NURBS
   int actual_pt_dim = inq_rat() ? inq_pt_dim()-1 : inq_pt_dim();
   if (actual_pt_dim != 2)
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuPoint::xform_subdiv",
		     "XglNuNuPoint.has to be 2D");
#endif XGL_DBG_NURBS
   
   float weight = inq_weight();
   
   if (u_loc < 0)
       result.coords[0] = 2.*coords[0];
   else
       result.coords[0] = 2.*coords[0] - weight;
   
   if (v_loc < 0)
       result.coords[1] = 2.*coords[1];
   else
       result.coords[1] = 2.*coords[1] - weight;

   if (inq_rat())
       result.coords[2] = coords[2];
   
}




#ifdef XGL_DBG_NURBS

// Output a point

ostream&
operator<< ( ostream& os, XglNuPoint& point )
{
   os << "\n( " 
      << "rat = " << (point.rat ? "RAT" : "NON-RAT")
      << "; dim = " << point.inq_pt_dim() 
      << "; coords =";
  
   for ( int i=0; i < point.dim; i++ )
      os << " " << point.coords[i];

   os << " )" << endl;

   return os;

}


// Dump the point to Sof file
void
XglNuPoint::sof_write (ofstream& outf)
{
    outf << "          (";

    outf << coords[0] << " " << coords[1] << " ";
    if (rat) {
	if (dim == 4)
	    outf << coords[2] << " " << inq_weight();
	else
	    // Trimcurve point -- output 0 z coordinate
	    outf << "0 " << inq_weight();
    }
    else {
	if (dim == 3)
	    outf << coords[2] << " 1";
	else
	    // Trimcurve point -- output 0 z coordinate
	    outf << "0 1";
    }
    
    outf << ")" << endl;
    
}
    


// External routine to be called from debugger

void
Point_p (XglNuPoint& pt)
{
   cout << pt;
}

#endif /* XGL_DBG_NURBS */



#ifdef POINT_TEST

main ()
{
   XglNuPoint a = XglNuPoint (1.,2.,3.,1.,XGL_NU_RATIONAL);
   XglNuPoint b = XglNuPoint (10., 20., 30., 1.,XGL_NU_RATIONAL);

   a += b;

   p (a);

}

#endif /*POINT_TEST*/
   



