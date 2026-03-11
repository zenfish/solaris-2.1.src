/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransRead.cc	1.7	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"


/****
 *
 * Reads transform's data into the application's matrix..  The data type
 * of the matrix must be the same as the data type of the transform.
 * 2D matrices are 3x2 row-major ordered; 3D matrices are 4x4 row-major
 * ordered.
 *
 ***/
void XglTransform::read(void* dest_matrix)
{
    TRACE("XglTransform::read");

    if (sysState->getErrorDetection()) {
        if (!dest_matrix) {
	    XGLI_DI_ERROR(sysState, "di-148", XGL_TRANS, NULL, NULL);
	    return;
	}
    }

    if (dimension == XGL_TRANS_2D) {
	// 2D transform
	//
	switch (dataType) {
	    case (XGL_DATA_INT): {
		register const Xgl_sgn32	*src;
		register       Xgl_sgn32	*dest;

		src = getMatrixInt();
		dest = (Xgl_sgn32 *) dest_matrix;
		*(dest++) = *(src++);	/* dest[0][0] = src[0][0] */
		*(dest++) = *src;	/* dest[0][1] = src[0][1] */
		src += 2;
		*(dest++) = *(src++);	/* dest[1][0] = src[1][0] */
		*(dest++) = *src;	/* dest[1][1] = src[1][1] */
		src += 2;
		*(dest++) = *(src++);	/* dest[2][0] = src[2][0] */
		*dest = *src;		/* dest[2][1] = src[2][1] */
	        }
		break;
	    case (XGL_DATA_FLT): {
		register const float	*src;
		register       float	*dest;

		src = getMatrixFloat();
		dest = (float *) dest_matrix;
		*(dest++) = *(src++);	/* dest[0][0] = src[0][0] */
		*(dest++) = *src;	/* dest[0][1] = src[0][1] */
		src += 2;
		*(dest++) = *(src++);	/* dest[1][0] = src[1][0] */
		*(dest++) = *src;	/* dest[1][1] = src[1][1] */
		src += 2;
		*(dest++) = *(src++);	/* dest[2][0] = src[2][0] */
		*dest = *src;		/* dest[2][1] = src[2][1] */
		}
		break;
	    case (XGL_DATA_DBL): {
		register const double	*src;
		register       double	*dest;

		src = matrix;
		dest = (double *) dest_matrix;
		*(dest++) = *(src++);	/* dest[0][0] = src[0][0] */
		*(dest++) = *src;	/* dest[0][1] = src[0][1] */
		src += 2;
		*(dest++) = *(src++);	/* dest[1][0] = src[1][0] */
		*(dest++) = *src;	/* dest[1][1] = src[1][1] */
		src += 2;
		*(dest++) = *(src++);	/* dest[2][0] = src[2][0] */
		*dest = *src;		/* dest[2][1] = src[2][1] */
		}
		break;
	    default:
                XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS,
			      " XGL_TRANS_DATA_TYPE", NULL);
		break;
	}
    }
    else {
	// 3D transform
	switch (dataType) {
	    case (XGL_DATA_FLT):
		{
		    const float*  m = getMatrixFloat();
		    XGLI_MATRIX_COPY (dest_matrix, m, 4*4, float);
		}
		break;
	    case (XGL_DATA_DBL):
		{
		    const double*  m = getMatrixDouble();
		    XGLI_MATRIX_COPY (dest_matrix, m, 4*4, double);
		}
		break;
	    default:
                XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS,
			      " XGL_TRANS_DATA_TYPE", NULL);
		break;
	}
    }
}
