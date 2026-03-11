/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransWrite.cc	1.14	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"
#include <math.h>


/****
 *
 * Writes the contents of a matrix into a transform.  The data type of 
 * the matrix must be the same as the data type of transform.  2D matrices 
 * are 3x2 row-major ordered; they get extended to 3x3 internally.  3D 
 * matrices are 4x4 row-major ordered; they get transferred directly.
 *
 * The memberships to transform groups can be specified for optimal
 * execution of multiplications and inversions.  No checking is done
 * to ensure that the matrix actually is a member of the specified
 * transform groups.
 *
 ****/
void XglTransform::writeSpecific(const void*            src_matrix, 
				 const Xgl_trans_member memberships)
{
    TRACE("XglTransform::writeSpecific");

    if (sysState->getErrorDetection()) {
        if (!src_matrix) {
	    XGLI_DI_ERROR(sysState, "di-148", XGL_TRANS, NULL, NULL);
	    return ;
	}
    }

    // Check for read-only transform.
    //
    if (flag & XGLI_TRANS_READ_ONLY) {
        XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return;
    }

    if (dimension == XGL_TRANS_2D) {
	// 2D transform
	//
	switch (dataType) {
	    case (XGL_DATA_INT): {
		register const Xgl_sgn32	*src;
		register double			*dest;

		src = (const Xgl_sgn32 *) src_matrix;
		dest = matrix;
		*(dest++) = (double) (*(src++));  // dest[0][0] = src[0][0]
		*(dest++) = (double) (*(src++));  // dest[0][1] = src[0][1]
		*(dest++) = 0.0;		  // dest[0][2] = 0
		*(dest++) = (double) (*(src++));  // dest[1][0] = src[1][0]
		*(dest++) = (double) (*(src++));  // dest[1][1] = src[1][1]
		*(dest++) = 0.0;		  // dest[1][2] = 0
		*(dest++) = (double) (*(src++));  // dest[2][0] = src[2][0]
		*(dest++) = (double) (*src);      // dest[2][1] = src[2][1]
		*dest = 1.0;			  // dest[2][2] = 1
	      }
	      break;
	    case (XGL_DATA_FLT): {
		register const float	*src;
		register double		*dest;

		src = (const float *) src_matrix;
		dest = matrix;
		*(dest++) = (double) (*(src++));  // dest[0][0] = src[0][0]
		*(dest++) = (double) (*(src++));  // dest[0][1] = src[0][1]
		*(dest++) = 0.0;		  // dest[0][2] = 0.0
		*(dest++) = (double) (*(src++));  // dest[1][0] = src[1][0]
		*(dest++) = (double) (*(src++));  // dest[1][1] = src[1][1]
		*(dest++) = 0.0;		  // dest[1][2] = 0.0
		*(dest++) = (double) (*(src++));  // dest[2][0] = src[2][0]
		*(dest++) = (double) (*src);	  // dest[2][1] = src[2][1]
		*dest = 1.0;			  // dest[2][2] = 1.0
	      }
	      break;
	    case (XGL_DATA_DBL): {
		register const double	*src;
		register double		*dest;

		src = (const double *) src_matrix;
		dest = matrix;
		*(dest++) = *(src++);		  // dest[0][0] = src[0][0]
		*(dest++) = *(src++);		  // dest[0][1] = src[0][1]
		*(dest++) = 0.0;		  // dest[0][2] = 0.0
		*(dest++) = *(src++);		  // dest[1][0] = src[1][0]
		*(dest++) = *(src++);		  // dest[1][1] = src[1][1]
		*(dest++) = 0.0;		  // dest[1][2] = 0.0
		*(dest++) = *(src++);		  // dest[2][0] = src[2][0]
		*(dest++) = *src;		  // dest[2][1] = src[2][1]
		*dest = 1.0;			  // dest[2][2] = 1.0
	      }
	      break;
	    default:
		XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS, 
			      "XGL_TRANS_DATA_TYPE", NULL);
		return;
	}

	if (memberships) {
	    memberRecord = memberships;
	    if (memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV) {
		isotropicScale = 1.0;
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
	 	//
		// The matrix preserves angles so the upper-left 2x2
		// matrix is orthogonal scaled by a constant.  This
	 	// scalar is the isotropic scale.  All rows and columns
	 	// of the 2x2 have the same length so choose the first
		// row.
		//
		register  Xgli_matrix_d3x3  *m;
		m = (Xgli_matrix_d3x3 *) matrix;
		isotropicScale = sqrt((*m)[0][0] * (*m)[0][0] +
				      (*m)[0][1] * (*m)[0][1]);
	    }
	    else {
		// Matrix does not preserve angles so isotropic scale
		// is undefined.  Reset to 1.0.
		//
		isotropicScale = 1.0;
	    }
	}
	else {
	    memberRecord = XGL_TRANS_GROUP_AFFINE;
	}
	flag &= ~(XGLI_TRANS_INVERSE_VALID | 
		  XGLI_TRANS_SINGULAR |
		  XGLI_TRANS_EXTERN_MATRIX_VALID |
		  XGLI_TRANS_MATRIX_NORM_VALID);
    }
    else {
	// 3D transform
	//
	switch (dataType) {
	    case (XGL_DATA_FLT): {
		register const float	*src;
		register double		*dest;
		register Xgl_sgn32	i;

		src = (const float *) src_matrix;
		dest = matrix;
		i = 4*4;
		while (i--) {
		    *(dest++) = (double) *(src++);
		}
	      }
	      break;
	    case (XGL_DATA_DBL): {
		register const double	*src;
		register double		*dest;
		register Xgl_sgn32	i;

		src = (const double *) src_matrix;
		dest = matrix;
		i = 4*4;
		while (i--) {
		    *(dest++) = *(src++);
		}
	      }
	      break;
	    default:
		XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS, 
			      "XGL_TRANS_DATA_TYPE", NULL);
		return;
	}

	if (memberships) {
	    memberRecord = memberships;
	    if (memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV) {
		isotropicScale = 1.0;
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		//
		// The matrix preserves angles so the upper-left 3x3
		// matrix is orthogonal scaled by a constant.  This
	 	// scalar is the isotropic scale.  All rows and columns
	 	// of the 3x3 have the same length so choose the first
		// row.
		//
		register  Xgli_matrix_d4x4  *m;
		m = (Xgli_matrix_d4x4 *) matrix;
		isotropicScale = sqrt((*m)[0][0] * (*m)[0][0] +
				      (*m)[0][1] * (*m)[0][1] +
				      (*m)[0][2] * (*m)[0][2]);
	    }
	    else {
		// Matrix does not preserve angles so isotropic scale
		// is undefined.  Reset to 1.0.
		//
		isotropicScale = 1.0;
	    }
	} 
	else {
	    register  Xgli_matrix_d4x4  *m;
	    memberRecord = 0;
	    m = (Xgli_matrix_d4x4 *) matrix;
	    if ( XGLI_EQUAL_ZERO((*m)[0][3], XGLI_FLOAT_PRECISION) && 
		 XGLI_EQUAL_ZERO((*m)[1][3], XGLI_FLOAT_PRECISION) &&
		 XGLI_EQUAL_ZERO((*m)[2][3], XGLI_FLOAT_PRECISION) && 
		 XGLI_EQUAL_ZERO((*m)[3][3] - 1.0, XGLI_FLOAT_PRECISION) ) {
		memberRecord = XGL_TRANS_GROUP_AFFINE;
	    }
	}
	flag &= ~(XGLI_TRANS_INVERSE_VALID | 
		  XGLI_TRANS_SINGULAR |
		  XGLI_TRANS_EXTERN_MATRIX_VALID |
		  XGLI_TRANS_MATRIX_NORM_VALID);
    }

    if (flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}
