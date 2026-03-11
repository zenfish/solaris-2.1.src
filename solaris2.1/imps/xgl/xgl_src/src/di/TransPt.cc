/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransPt.cc	1.7	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"


/****
 *
 * Transforms a single point in-place.  If point's data type does not
 * match the transform's data type, the transformation will take place
 * in double-precision floating-point arithmetic.  If a non-unity w
 * component results from the transformation, the other components 
 * will be scaled by 1/w.
 *
 ****/
void XglTransform::point (Xgl_pt* point)
{
    TRACE("XglTransform::point");

    if (sysState->getErrorDetection()) 
        if (!point || !point->pt.f3d) { 
	    XGLI_DI_ERROR(sysState, "di-139", XGL_TRANS, NULL, NULL);
	    return;
	}


    // Switch on point type
    //
    switch (point->pt_type) {

	// 2D integer point
	//
	case XGL_PT_I2D:
	    if (dimension == XGL_TRANS_2D) {
	        if (dataType == XGL_DATA_INT) {
		    // 2D integer matrix
		    register  Xgl_sgn32			ix, iy;
		    register  Xgl_pt_i2d		*pt_i2d;
		    register  const Xgli_matrix_i3x3	*m;

		    pt_i2d = point->pt.i2d;
		    m = (const Xgli_matrix_i3x3 *) getMatrixInt();
		    ix = pt_i2d->x;
		    iy = pt_i2d->y;
		    pt_i2d->x = ix * (*m)[0][0] + iy * (*m)[1][0] + (*m)[2][0];
		    pt_i2d->y = ix * (*m)[0][1] + iy * (*m)[1][1] + (*m)[2][1];
		    if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
			register  Xgl_sgn32  iw;
			iw = ix * (*m)[0][2] + iy * (*m)[1][2] + (*m)[2][2];
			pt_i2d->x /= iw;
			pt_i2d->y /= iw;
		    }
		}
		else {
		    // 2D non-integer matrix
		    register  double			fx, fy;
		    register  double			gx, gy;
		    register  Xgl_pt_i2d		*pt_i2d;
		    register  const Xgli_matrix_d3x3	*m;

		    pt_i2d = point->pt.i2d;
		    m = (const Xgli_matrix_d3x3 *) getMatrixDouble();
		    fx = (double) pt_i2d->x;
		    fy = (double) pt_i2d->y;
		    gx = fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0];
		    gy = fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1];
		    if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
			register  double  fw;
			fw = fx * (*m)[0][2] + fy * (*m)[1][2] + (*m)[2][2];
			gx /= fw;
			gy /= fw;
		    }
		    pt_i2d->x = (Xgl_sgn32) gx;
		    pt_i2d->y = (Xgl_sgn32) gy;
		}
	    }
	    else {
		// 3D matrix
	        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
	    }
	break;

	// 2D float point
	//
	case XGL_PT_F2D:
	    if (dimension == XGL_TRANS_2D) {
		register  float				fx, fy;
		register  Xgl_pt_f2d			*pt_f2d;
		register  const Xgli_matrix_f3x3	*m;

		pt_f2d = point->pt.f2d;
		m = (const Xgli_matrix_f3x3 *) getMatrixFloat();
		fx = pt_f2d->x;
		fy = pt_f2d->y;
		pt_f2d->x = (fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0]);
		pt_f2d->y = (fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1]);
		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    register  float  fw;
		    fw = fx * (*m)[0][2] + fy * (*m)[1][2] + (*m)[2][2];
		    pt_f2d->x /= fw;
		    pt_f2d->y /= fw;
		}
	    }
	    else {
		// 3D matrix
	        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
	    }
	break;

	/* 3D float point */
	case XGL_PT_F3D:
	    if (dimension == XGL_TRANS_3D) {
		/* 3D matrix */
		register  float				fx, fy, fz;
		register  Xgl_pt_f3d			*pt_f3d;
		register  const Xgli_matrix_f4x4	*m;

		pt_f3d = point->pt.f3d;
		m = (const Xgli_matrix_f4x4 *) getMatrixFloat();
		fx = pt_f3d->x;
		fy = pt_f3d->y;
		fz = pt_f3d->z;
		pt_f3d->x = (fx * (*m)[0][0] + fy * (*m)[1][0] + 
			     fz * (*m)[2][0] + (*m)[3][0]);
		pt_f3d->y = (fx * (*m)[0][1] + fy * (*m)[1][1] + 
			     fz * (*m)[2][1] + (*m)[3][1]);
		pt_f3d->z = (fx * (*m)[0][2] + fy * (*m)[1][2] + 
			     fz * (*m)[2][2] + (*m)[3][2]);
		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    register  float  fw;
		    fw = fx * (*m)[0][3] + fy * (*m)[1][3] + 
			 fz * (*m)[2][3] + (*m)[3][3];
		    pt_f3d->x /= fw;
		    pt_f3d->y /= fw;
		    pt_f3d->z /= fw;
		}
	    }
	    else {
		// 2D matrix
	        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
	    }
	break;

	// 2D double point
	//
	case XGL_PT_D2D:
	    if (dimension == XGL_TRANS_2D) {
		register  double			fx, fy;
		register  Xgl_pt_d2d			*pt_d2d;
		register  const Xgli_matrix_d3x3	*m;

		pt_d2d = point->pt.d2d;
		m = (const Xgli_matrix_d3x3 *) getMatrixDouble();
		fx = pt_d2d->x;
		fy = pt_d2d->y;
		pt_d2d->x = (fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0]);
		pt_d2d->y = (fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1]);
		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    register  double  fw;
		    fw = fx * (*m)[0][2] + fy * (*m)[1][2] + (*m)[2][2];
		    pt_d2d->x /= fw;
		    pt_d2d->y /= fw;
		}
	    }
	    else {
		// 3D matrix
	        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
	    }
	break;

	/* 3D double point */
	case XGL_PT_D3D:
	    if (dimension == XGL_TRANS_3D) {
		/* 3D matrix */
		register  double			fx, fy, fz;
		register  Xgl_pt_d3d			*pt_d3d;
		register  const Xgli_matrix_d4x4	*m;

		pt_d3d = point->pt.d3d;
		m = (const Xgli_matrix_d4x4 *) getMatrixDouble();
		fx = pt_d3d->x;
		fy = pt_d3d->y;
		fz = pt_d3d->z;
		pt_d3d->x = (fx * (*m)[0][0] + fy * (*m)[1][0] + 
			     fz * (*m)[2][0] + (*m)[3][0]);
		pt_d3d->y = (fx * (*m)[0][1] + fy * (*m)[1][1] + 
			     fz * (*m)[2][1] + (*m)[3][1]);
		pt_d3d->z = (fx * (*m)[0][2] + fy * (*m)[1][2] + 
			     fz * (*m)[2][2] + (*m)[3][2]);
		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    register  double  fw;
		    fw = fx * (*m)[0][3] + fy * (*m)[1][3] + 
			 fz * (*m)[2][3] + (*m)[3][3];
		    pt_d3d->x /= fw;
		    pt_d3d->y /= fw;
		    pt_d3d->z /= fw;
		}
	    }
	    else {
		// 2D matrix
	        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
	    }
	break;

	default:
	    XGLI_DI_ERROR(sysState, "di-218", XGL_TRANS, NULL, NULL);
	break;
    }
}
