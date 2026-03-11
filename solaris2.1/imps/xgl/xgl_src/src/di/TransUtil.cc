/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransUtil.cc	1.17	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"


static inline Xgl_sgn32 XGLI_ROUND(double x)
{
    return (Xgl_sgn32) XGLI_FLOOR (x + 0.5);
}


/****
 *
 * Prints the cached data of a Transform object.
 *
 ***/
void XglTransform::print()
{
    TRACE("XglTransform::print");

#ifdef XGL_DBG
    fprintf(xgli_err, "Transform data:\n");
    fprintf(xgli_err, "  Dimension:       %dD\n", 
		(Xgl_sgn32) ((Xgl_sgn32)dimension + 2));
    fprintf(xgli_err, "  Type:            %s\n", 
	(dataType == XGL_DATA_FLT)
	    ? "single-precision floating-point"
	    : (dataType == XGL_DATA_INT)
		  ? "integer"
		  : "double-precision floating-point");
    fprintf(xgli_err, "  Flags:           0x%.2x\n", (Xgl_sgn32) flag);
    if (flag) {
	fprintf(xgli_err, "                   ");
	if (flag & XGLI_TRANS_NOTIFY_USERS)
	    fprintf(xgli_err, "notify-users ");
	if (flag & XGLI_TRANS_READ_ONLY)
	    fprintf(xgli_err, "read-only ");
	if (flag & XGLI_TRANS_INVERSE_VALID)
	    fprintf(xgli_err, "inverse-valid ");
	if (flag & XGLI_TRANS_SINGULAR)
	    fprintf(xgli_err, "singular ");
	if (flag & XGLI_TRANS_EXTERN_MATRIX_VALID)
	    fprintf(xgli_err, "extern-matrix-valid ");
	if (flag & XGLI_TRANS_MATRIX_NORM_VALID)
	    fprintf(xgli_err, "matrix-norm-valid ");
	fprintf(xgli_err, "\n");
    }

    fprintf(xgli_err, "  Memberships:     0x%.4x\n", (Xgl_sgn32) memberRecord);
    if (memberRecord) {
	fprintf(xgli_err, "                   ");
	if (memberRecord & XGL_TRANS_GROUP_IDENTITY)
	    fprintf(xgli_err, "identity ");
	if (memberRecord & XGL_TRANS_GROUP_TRANSLATION)
	    fprintf(xgli_err, "translation ");
	if (memberRecord & XGL_TRANS_GROUP_SCALE)
	    fprintf(xgli_err, "scale ");
	if (memberRecord & XGL_TRANS_GROUP_ROTATION)
	    fprintf(xgli_err, "rotation ");
	if (memberRecord & XGL_TRANS_GROUP_WINDOW)
	    fprintf(xgli_err, "window ");
	if (memberRecord & XGL_TRANS_GROUP_SHEAR_SCALE)
	    fprintf(xgli_err, "shear-and-scale ");
	fprintf(xgli_err, ">\n                   ");
	if (memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV)
	    fprintf(xgli_err, "length-preserving ");
	if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV)
	    fprintf(xgli_err, "angle-preserving ");
	if (memberRecord & XGL_TRANS_GROUP_AFFINE)
	    fprintf(xgli_err, (dimension == XGL_TRANS_3D) ? "affine:4x3 " 
						: "affine:3x2 ");
	if (memberRecord & XGL_TRANS_GROUP_LIM_PERSPECTIVE)
	    fprintf(xgli_err, "limited-perspective ");
	fprintf(xgli_err, "\n");
    }

    
    if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV)
	fprintf(xgli_err, "  Isotropic scale: %13.6e\n", isotropicScale);

    if (flag & XGLI_TRANS_MATRIX_NORM_VALID)
	fprintf(xgli_err, "  Matrix norm:     %13.6e\n", norm);

    if (dimension == XGL_TRANS_2D) {
	register  const Xgli_matrix_d3x3	*mat;

	mat = (const Xgli_matrix_d3x3 *) getMatrixDouble();
	fprintf(xgli_err, "\n  Matrix:          %13.6e %13.6e %13.6e\n",
		(*mat)[0][0], (*mat)[0][1], (*mat)[0][2]);
	fprintf(xgli_err, "                   %13.6e %13.6e %13.6e\n",
		(*mat)[1][0], (*mat)[1][1], (*mat)[1][2]);
	fprintf(xgli_err, "                   %13.6e %13.6e %13.6e\n",
		(*mat)[2][0], (*mat)[2][1], (*mat)[2][2]);

	if (flag & XGLI_TRANS_INVERSE_VALID) {
	    mat = (const Xgli_matrix_d3x3 *) getInverseDouble();
	    fprintf(xgli_err, "\n  Inverse:         %13.6e %13.6e %13.6e\n",
			(*mat)[0][0], (*mat)[0][1], (*mat)[0][2]);
	    fprintf(xgli_err, "                   %13.6e %13.6e %13.6e\n",
			(*mat)[1][0], (*mat)[1][1], (*mat)[1][2]);
	    fprintf(xgli_err, "                   %13.6e %13.6e %13.6e\n",
			(*mat)[2][0], (*mat)[2][1], (*mat)[2][2]);
	}
    }
    else {
	register  const Xgli_matrix_d4x4	*mat;

	mat = (const Xgli_matrix_d4x4 *) getMatrixDouble();
	fprintf(xgli_err, "\n  Matrix:          %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[0][0], (*mat)[0][1], (*mat)[0][2], (*mat)[0][3]);
	fprintf(xgli_err, "                   %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[1][0], (*mat)[1][1], (*mat)[1][2], (*mat)[1][3]);
	fprintf(xgli_err, "                   %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[2][0], (*mat)[2][1], (*mat)[2][2], (*mat)[2][3]);
	fprintf(xgli_err, "                   %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[3][0], (*mat)[3][1], (*mat)[3][2], (*mat)[3][3]);

	if (flag & XGLI_TRANS_INVERSE_VALID) {
	    mat = (const Xgli_matrix_d4x4 *) getInverseDouble();
	    fprintf(xgli_err, "\n  Inverse:         %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[0][0], (*mat)[0][1], (*mat)[0][2], (*mat)[0][3]);
	    fprintf(xgli_err, "                   %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[1][0], (*mat)[1][1], (*mat)[1][2], (*mat)[1][3]);
	    fprintf(xgli_err, "                   %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[2][0], (*mat)[2][1], (*mat)[2][2], (*mat)[2][3]);
	    fprintf(xgli_err, "                   %13.6e %13.6e %13.6e %13.6e\n",
		(*mat)[3][0], (*mat)[3][1], (*mat)[3][2], (*mat)[3][3]);
	}
    }

    if (dataType == XGL_DATA_INT) {
	if (dimension == XGL_TRANS_2D) {
	    register  const Xgli_matrix_i3x3	*mat;

	    mat = (const Xgli_matrix_i3x3 *) getMatrixInt();
	    fprintf(xgli_err, "\n  Matrix:          %10d %10d %10d\n",
		(*mat)[0][0], (*mat)[0][1], (*mat)[0][2]);
	    fprintf(xgli_err, "                   %10d %10d %10d\n",
		(*mat)[1][0], (*mat)[1][1], (*mat)[1][2]);
	    fprintf(xgli_err, "                   %10d %10d %10d\n",
		(*mat)[2][0], (*mat)[2][1], (*mat)[2][2]);
	}
	else {
	    register  const Xgli_matrix_i4x4	*mat;

	    mat = (const Xgli_matrix_i4x4 *) getMatrixInt();
	    fprintf(xgli_err, "\n  Matrix:          %10d %10d %10d %10d\n",
		(*mat)[0][0], (*mat)[0][1], (*mat)[0][2], (*mat)[0][3]);
	    fprintf(xgli_err, "                   %10d %10d %10d %10d\n",
		(*mat)[1][0], (*mat)[1][1], (*mat)[1][2], (*mat)[1][3]);
	    fprintf(xgli_err, "                   %10d %10d %10d %10d\n",
		(*mat)[2][0], (*mat)[2][1], (*mat)[2][2], (*mat)[2][3]);
	    fprintf(xgli_err, "                   %10d %10d %10d %10d\n",
		(*mat)[3][0], (*mat)[3][1], (*mat)[3][2], (*mat)[3][3]);
	}
    }
#endif
}


/****
 *
 * Copies and converts matrices in double-precision floating-point data
 * type to single-precision floating-point and 32-bit integer data types.
 *
 ***/
void XglTransform::copyConvert()
{
    TRACE("XglTransform::copyConvert");

    {
	register  Xgl_sgn32*	pi;
	register  float*	pf;
	register  double*	pd;
	register  Xgl_sgn32	i;

	pi = (Xgl_sgn32 *) matrixInt;
	pf = (float *) matrixFloat;
	pd = (double *) matrix;
	i = (dimension == XGL_TRANS_2D) ? 3*3 : 4*4;
	if (pi && (dataType == XGL_DATA_INT)) {
	    while (i--) {
		*(pi++) = XGLI_ROUND(*pd);
		*(pf++) = (float)(*(pd++));
	    }
	}
	else {
	    while (i--) {
		*(pf++) = (float)(*(pd++));
	    }
	}
	flag |= XGLI_TRANS_EXTERN_MATRIX_VALID;
    }
}


/****
 *
 * Converts point coordinates to floating-point format.  Returns NULL
 * for invalid point types, or pt_in otherwise.
 *
 ***/
const Xgl_pt* XglTransform::floatPoint(const Xgl_pt* pt_in, 
				       double& fx, double& fy, double& fz)
{
    TRACE("XglTransform::floatPoint");

    switch (pt_in->pt_type) {
	case XGL_PT_I2D:
	    fx = (double) (pt_in->pt.i2d->x);
	    fy = (double) (pt_in->pt.i2d->y);
	    fz = 0.0;
	    return pt_in;
	case XGL_PT_F2D:
	    fx = (double) (pt_in->pt.f2d->x);
	    fy = (double) (pt_in->pt.f2d->y);
	    fz = 0.0;
	    return pt_in;
	case XGL_PT_D2D:
	    fx = pt_in->pt.d2d->x;
	    fy = pt_in->pt.d2d->y;
	    fz = 0.0;
	    return pt_in;
	case XGL_PT_F3D:
	    fx = (double) (pt_in->pt.f3d->x);
	    fy = (double) (pt_in->pt.f3d->y);
	    fz = (double) (pt_in->pt.f3d->z);
	    return pt_in;
	case XGL_PT_D3D:
	    fx = pt_in->pt.d3d->x;
	    fy = pt_in->pt.d3d->y;
	    fz = pt_in->pt.d3d->z;
	    return pt_in;
	default:
	    /* Invalid point type */
	    return NULL;
    }

}


#include <math.h>

const double EPS_MODEL = 1e-4;

static double cubic_root(double a, double b, double c);


/****
 *
 * Evaluates the matrix norm.
 *
 ****/
double XglTransform::evalNorm()
{
    TRACE("XglTransform::evalNorm");

    if (memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV) {
	norm = 1.0;
    }
    else if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
	norm = isotropicScale;
    }
    else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	if (dimension == XGL_TRANS_2D) {
	    const Xgli_matrix_d3x3*  m;

	    m = (const Xgli_matrix_d3x3*) getMatrixDouble();
	    norm = XGLI_MAX (XGLI_FABS ((*m)[0][0]), XGLI_FABS ((*m)[1][1]));
	}
	else {
	    const Xgli_matrix_d4x4*  m;
	    double  temp;

	    m = (const Xgli_matrix_d4x4*) getMatrixDouble();
	    temp = XGLI_MAX (XGLI_FABS ((*m)[0][0]),
			     XGLI_FABS ((*m)[1][1]));
	    norm = XGLI_MAX (temp, XGLI_FABS ((*m)[2][2]));
	}
    }
    else {
	if (dimension == XGL_TRANS_2D) {
	    // Compute 
	    //     M*Mt = [e f]
	    //	          [f g]
	    const Xgli_matrix_d3x3*  m;

	    m = (const Xgli_matrix_d3x3*) getMatrixDouble();
	    double e = (*m)[0][0]*(*m)[0][0] + (*m)[1][0]*(*m)[1][0];
	    double f = (*m)[0][0]*(*m)[0][1] + (*m)[1][0]*(*m)[1][1];
	    double g = (*m)[0][1]*(*m)[0][1] + (*m)[1][1]*(*m)[1][1];

	    if (XGLI_EQUAL_ZERO(f, EPS_MODEL)) {
		norm = sqrt(XGLI_MAX(e,g));
	    }
	    else{
		double eg = e + g;

		norm = sqrt(0.5 * (eg + sqrt(eg*eg - 4.0 * (e*g - f*f))));
	    }
	}
	else {
	    // Construct the elements of the matrix M * M transpose
	    //            [a  b  c]
	    //     M*Mt = [b  d  e]
	    //            [c  e  f]
	    const Xgli_matrix_d4x4*  m;

	    m = (const Xgli_matrix_d4x4*) getMatrixDouble();
	    double a = (*m)[0][0]*(*m)[0][0] + (*m)[1][0]*(*m)[1][0] + 
		       (*m)[2][0]*(*m)[2][0];
	    double d = (*m)[0][1]*(*m)[0][1] + (*m)[1][1]*(*m)[1][1] + 
		       (*m)[2][1]*(*m)[2][1];
	    double f = (*m)[0][2]*(*m)[0][2] + (*m)[1][2]*(*m)[1][2] + 
		       (*m)[2][2]*(*m)[2][2];
	    double b = (*m)[0][0]*(*m)[0][1] + (*m)[1][0]*(*m)[1][1] + 
		       (*m)[2][0]*(*m)[2][1];
	    double c = (*m)[0][0]*(*m)[0][2] + (*m)[1][0]*(*m)[1][2] + 
		       (*m)[2][0]*(*m)[2][2];
	    double e = (*m)[0][1]*(*m)[0][2] + (*m)[1][1]*(*m)[1][2] + 
		       (*m)[2][1]*(*m)[2][2];

            double ave = 0.0;
   	    for (int i = 0; i < 3; i++) {
       	        for (int j = 0; j < 3; j++) {
                    ave += XGLI_FABS ((*m)[i][j]);
		}
	    }
   	    ave = 0.11 * ave;            // ave / 9
   	    double eps = ave * EPS_MODEL;

	    if (XGLI_EQUAL_ZERO(b, eps) && XGLI_EQUAL_ZERO(c, eps) && 
		XGLI_EQUAL_ZERO(e, eps)) {
		double  temp;

		temp = XGLI_MAX(a, d);
	        norm = sqrt(XGLI_MAX(temp, f));
	    }
	    else{
		// Construct coefficients of the characteristic polynomial
		// x^3 + a1x^2 + a2x + a3 = 0

	        double a1 = -(a + d + f);
	        double a2 = a*d + a*f + d*f - b*b - c*c - e*e;
	        double a3 = a*e*e + d*c*c + f*b*b - a*d*f - 2.0*b*c*e;
	        norm = sqrt(cubic_root(a1, a2, a3));
	    }
	}
    }

    if (norm == 0.0) {
	normInverse = XGLI_INFINITY();
    }
    else {
	normInverse = 1.0 / norm;
    }
    return norm;
}

static double cubic_root(double a, double b, double c)
{
   double r1, r2, r3;                   // roots

   double epsRt = XGLI_FABS(a + b + c) * 1.0e-8;       // eps for zero testing

   double a3 = a / 3.0;
   double p = - a3 * a + b;

   if (XGLI_EQUAL_ZERO (p, epsRt)) {
       // 3 equal roots = cubic root of -c
       return (XGLI_FABS((double) pow(-c, 0.333)));
   }

   // p has to be negative, since 3 real roots must exist
   if (p > 0.0) {
      TRACE("Positive p in cubic_root");
      return (1.0);
   }
   double q = 2.0 * a3 * a3 * a3 - a3 * b + c;

   double p3 = p / 3.0;
   double p3r = sqrt (-p3);
   double q2 = 0.5 * q;
   double det = p3 * p3 * p3 + q2 * q2;

   if (XGLI_EQUAL_ZERO (det, epsRt)) {
      // Two equal roots
      if (q > 0.0) {
         // 2 roots p3r and 1 root -2*p3r
         r1 = XGLI_FABS(p3r - a3);
         r2 = XGLI_FABS(-2.0 * p3r - a3);
      }
      else {
         // 2 roots -p3r and 1 root 2*p3r
         r1 = XGLI_FABS(-p3r - a3);
         r2 = XGLI_FABS(2.0 * p3r - a3);
      }
      return ((r1 > r2) ? r1 : r2);
   }
   else {
       if (det < 0.0) {
          double alpha3 = acos (0.5 * q / (p3 * p3r)) / 3.0;
          double coef = 2.0 * p3r;

          // Compute absolute values of the roots
          r1 = XGLI_FABS(coef * cos (alpha3) - a3);
          r2 = XGLI_FABS(coef * cos (alpha3 + (2.0 * M_PI / 3.0)) - a3);
          r3 = XGLI_FABS(coef * cos (alpha3 - (2.0 * M_PI / 3.0)) - a3);
          // Select the largest
          r1 = (r1 > r2) ? r1 : r2;
          r1 = (r1 > r3) ? r1 : r3;
          return (r1);
       }
       else {
          // det can't be positive, since 3 real roots must exist
          TRACE("Positive det in cubic_root");
          return (1.0);
      }
   }   
}
