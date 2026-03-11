/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransCopy.cc	1.10	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"


/****
 *
 * Copies contents of source transform to destination transform.
 *
 ****/
void XglTransform::copy(const XglTransform* src)
{
    TRACE("XglTransform::copy");

    if (sysState->getErrorDetection()) {
        if (!src) {
	    XGLI_DI_ERROR(sysState, "di-112", XGL_TRANS, NULL, NULL);
	    return;
	}
    }

    // Don't need to do anything if source is same as destination
    //
    if (src == this) {
	return;
    }

    // Check for read-only transform
    //
    if (flag & XGLI_TRANS_READ_ONLY) {
        XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return;
    }

    // Is the source transform 2D?
    //
    if (src->dimension == XGL_TRANS_2D) {

	// Is the destination transform 2D?
	//
	if (dimension == XGL_TRANS_2D) {

	    // Yes: both source and destination transforms are 2D.
	    // Copy source's matrix to destination's.
	    //
	    XGLI_MATRIX_COPY (matrix, src->matrix, 3*3, double);
	    memberRecord = src->memberRecord;
	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	    isotropicScale = src->isotropicScale;
	}
	else {
	    // No: source transform is 2D, destination transform is 3D.
	    //
	    register	Xgli_matrix_d3x3	*source;
	    register	Xgli_matrix_d4x4	*dest;

 	    // Copy source transform to destination, and extend 2D to 3D.
	    //
	    source = (Xgli_matrix_d3x3 *) src->matrix;
	    dest = (Xgli_matrix_d4x4 *) matrix;
	    (*dest)[0][0] = (*source)[0][0];
	    (*dest)[0][1] = (*source)[0][1];
	    (*dest)[0][3] = (*source)[0][2];
	    (*dest)[1][0] = (*source)[1][0];
	    (*dest)[1][1] = (*source)[1][1];
	    (*dest)[1][3] = (*source)[1][2];
	    (*dest)[3][0] = (*source)[2][0];
	    (*dest)[3][1] = (*source)[2][1];
	    (*dest)[3][3] = (*source)[2][2];
	    (*dest)[0][2] = (*dest)[1][2] = (*dest)[3][2] = (*dest)[2][0] 
			  = (*dest)[2][1] = (*dest)[2][3] = 0.0;
	    (*dest)[2][2] = 1.0;

	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	    memberRecord = src->memberRecord;
	    isotropicScale = src->isotropicScale;
	}
    }
    else {
	// No: source transform is 3D.

	// Is the destination transform 2D?
	//
	if (dimension == XGL_TRANS_2D) {
	    // Yes: source transform is 3D and destination transform is 2D.
	    //
	    register	Xgli_matrix_d4x4	*source;
	    register	Xgli_matrix_d3x3	*dest;

 	    // Copy source transform to destination, taking only the
	    // x,y,and w components.
	    //
	    source = (Xgli_matrix_d4x4 *) src->matrix;
	    dest = (Xgli_matrix_d3x3 *) matrix;
	    (*dest)[0][0] = (*source)[0][0];
	    (*dest)[0][1] = (*source)[0][1];
	    (*dest)[0][2] = (*source)[0][3];
	    (*dest)[1][0] = (*source)[1][0];
	    (*dest)[1][1] = (*source)[1][1];
	    (*dest)[1][2] = (*source)[1][3];
	    (*dest)[2][0] = (*source)[3][0];
	    (*dest)[2][1] = (*source)[3][1];
	    (*dest)[2][2] = (*source)[3][3];

	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	    memberRecord = src->memberRecord;
	    isotropicScale = src->isotropicScale;
	}
	else {
	    // No: both source and destination transforms are 3D.
 	    // Copy source's matrix to destination's.
	    //
	    XGLI_MATRIX_COPY (matrix, src->matrix, 4*4, double);
	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	    memberRecord = src->memberRecord;
	    isotropicScale = src->isotropicScale;
	}
    }

    if (flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}
