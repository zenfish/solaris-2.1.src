/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransTransp.cc	1.10	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"


/****
 *
 * Sets destination transform to the transpose of the source transform.
 *
 ****/
void XglTransform::transpose(const XglTransform* src)
{
    TRACE("XglTransform::transpose");

//
// TODO: error detection.
//
//    if (xgli_error_detection) {
//      if (!dest_trans_obj) {
//        xgli_error_report(XGL_ERR_NUM(11), XGL_TRANS, NULL);
//        return;
//      }
//      if (!src_trans_obj) {
//        xgli_error_report(XGL_ERR_NUM(12), XGL_TRANS, NULL);
//        return;
//      }
//    }

    if (sysState->getErrorDetection()) {
        if (!src) {
	    XGLI_DI_ERROR(sysState, "di-112", XGL_TRANS, NULL, NULL);
	    return;
	}
    }
        
    // Check for read-only transform.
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
	    //
	    register	Xgli_matrix_d3x3	*m1;
	    register	Xgli_matrix_d3x3	*m2;

 	    // Put transpose of source in destination transform. 
	    m1 = (Xgli_matrix_d3x3 *) src->matrix;
	    m2 = (Xgli_matrix_d3x3 *) matrix;

	    if (m1 == m2) {
		// Destination is same as source.
		//
		register  double	 temp;

		temp = (*m1)[0][1];
		(*m1)[0][1] = (*m1)[1][0];
		(*m1)[1][0] = temp;
		temp = (*m1)[0][2];
		(*m1)[0][2] = (*m1)[2][0];
		(*m1)[2][0] = temp;
		temp = (*m1)[1][2];
		(*m1)[1][2] = (*m1)[2][1];
		(*m1)[2][1] = temp;
	    }
	    else {
		// Destination is different from source.
		//
		register  Xgl_usgn32	i, j;

		for (i = 0; i < 3; i++) {
		    for (j = 0; j < 3; j++) {
			(*m2)[j][i] = (*m1)[i][j];
		    }
		}
	    }

	    // If the source transform is a scale, rotation, or identity
	    // matrix, then so is its transpose (the destination).
	    //
	    memberRecord = (src->memberRecord & (XGL_TRANS_GROUP_SCALE | 
						 XGL_TRANS_GROUP_ROTATION | 
						 XGL_TRANS_GROUP_IDENTITY))
				? src->memberRecord
				: NULL;
	    if (XGLI_EQUAL_ZERO((*m2)[0][2], XGLI_FLOAT_PRECISION) && 
		XGLI_EQUAL_ZERO((*m2)[1][2], XGLI_FLOAT_PRECISION) &&
		XGLI_EQUAL_ZERO((*m2)[2][2] - 1.0, XGLI_FLOAT_PRECISION)) {
		memberRecord |= XGL_TRANS_MEMBER_AFFINE;
	    }
	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	}
	else {
	    // No: source transform is 2D, destination transform is 3D.
	    //
	    register	Xgli_matrix_d3x3	*m1;
	    register	Xgli_matrix_d4x4	*m2;

 	    // Put transpose of source in destination transform,
	    // and extend 2D to 3D.
	    //
	    m1 = (Xgli_matrix_d3x3 *) src->matrix;
	    m2 = (Xgli_matrix_d4x4 *) matrix;
	    (*m2)[0][0] = (*m1)[0][0];
	    (*m2)[1][0] = (*m1)[0][1];
	    (*m2)[3][0] = (*m1)[0][2];
	    (*m2)[0][1] = (*m1)[1][0];
	    (*m2)[1][1] = (*m1)[1][1];
	    (*m2)[3][1] = (*m1)[1][2];
	    (*m2)[0][3] = (*m1)[2][0];
	    (*m2)[1][3] = (*m1)[2][1];
	    (*m2)[3][3] = (*m1)[2][2];
	    (*m2)[0][2] = (*m2)[1][2] = (*m2)[3][2] = (*m2)[2][0] 
			= (*m2)[2][1] = (*m2)[2][3] = 0.0;
	    (*m2)[2][2] = 1.0;

	    // If the source transform is a scale, rotation, or identity
	    // matrix, then so is its transpose (the destination).
	    //
	    memberRecord = (src->memberRecord & (XGL_TRANS_GROUP_SCALE | 
						 XGL_TRANS_GROUP_ROTATION | 
						 XGL_TRANS_GROUP_IDENTITY))
				? src->memberRecord
				: NULL;
	    if (XGLI_EQUAL_ZERO((*m2)[0][3], XGLI_FLOAT_PRECISION) && 
		XGLI_EQUAL_ZERO((*m2)[1][3], XGLI_FLOAT_PRECISION) &&
		XGLI_EQUAL_ZERO((*m2)[2][3], XGLI_FLOAT_PRECISION) && 
		XGLI_EQUAL_ZERO((*m2)[3][3] - 1.0, XGLI_FLOAT_PRECISION)) {
		memberRecord |= XGL_TRANS_GROUP_AFFINE;
	    }
	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	}
    }
    else {
	// No: source transform is 3D.

	// Is the destination transform 2D?
	//
	if (dimension == XGL_TRANS_2D) {
	    // Yes: source transform is 3D and destination transform is 2D.
	    //
	    register	Xgli_matrix_d4x4	*m1;
	    register	Xgli_matrix_d3x3	*m2;

	    m1 = (Xgli_matrix_d4x4 *) src->matrix;
	    m2 = (Xgli_matrix_d3x3 *) matrix;
	    (*m2)[0][0] = (*m1)[0][0];
	    (*m2)[1][0] = (*m1)[0][1];
	    (*m2)[2][0] = (*m1)[0][3];
	    (*m2)[0][1] = (*m1)[1][0];
	    (*m2)[1][1] = (*m1)[1][1];
	    (*m2)[2][1] = (*m1)[1][3];
	    (*m2)[0][2] = (*m1)[3][0];
	    (*m2)[1][2] = (*m1)[3][1];
	    (*m2)[2][2] = (*m1)[3][3];

	    // If the source transform is a scale, rotation, or identity
	    // matrix, then so is its transpose (the destination).
	    //
	    memberRecord = (src->memberRecord & (XGL_TRANS_GROUP_SCALE | 
						 XGL_TRANS_GROUP_ROTATION | 
						 XGL_TRANS_GROUP_IDENTITY))
				? src->memberRecord
				: NULL;
	    if (XGLI_EQUAL_ZERO((*m2)[0][2], XGLI_FLOAT_PRECISION) && 
		XGLI_EQUAL_ZERO((*m2)[1][2], XGLI_FLOAT_PRECISION) &&
		XGLI_EQUAL_ZERO((*m2)[2][2] - 1.0, XGLI_FLOAT_PRECISION)) {
		memberRecord |= XGL_TRANS_GROUP_AFFINE;
	    }
	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	}
	else {
	    // No: both source and destination transforms are 3D.
	    //
	    register	Xgli_matrix_d4x4	*m1;
	    register	Xgli_matrix_d4x4	*m2;

 	    // Put transpose of source in destination transform. 
	    //
	    m1 = (Xgli_matrix_d4x4 *) src->matrix;
	    m2 = (Xgli_matrix_d4x4 *) matrix;

	    if (m1 == m2) {
		// Destination is same as source.
		//
		register  double	temp;
		register  Xgl_usgn32	i, j;

		for (i = 0; i < 3; i++) {
		    for (j = i+1; j < 4; j++) {
			temp = (*m1)[i][j];
			(*m1)[i][j] = (*m1)[j][i];
			(*m1)[j][i] = temp;
		    }
		}
	    }
	    else {
		// Destination is different from source.
		//
		register  Xgl_usgn32	i, j;

		for (i = 0; i < 4; i++) {
		    for (j = 0; j < 4; j++) {
			(*m2)[j][i] = (*m1)[i][j];
		    }
		}
	    }

	    // If the source transform is a scale, rotation, or identity
	    // matrix, then so is its transpose (the destination).
	    //
	    memberRecord = (src->memberRecord & (XGL_TRANS_GROUP_SCALE | 
						 XGL_TRANS_GROUP_ROTATION | 
						 XGL_TRANS_GROUP_IDENTITY))
				? src->memberRecord
				: NULL;
	    if (XGLI_EQUAL_ZERO((*m2)[0][3], XGLI_FLOAT_PRECISION) && 
		XGLI_EQUAL_ZERO((*m2)[1][3], XGLI_FLOAT_PRECISION) &&
		XGLI_EQUAL_ZERO((*m2)[2][3], XGLI_FLOAT_PRECISION) && 
		XGLI_EQUAL_ZERO((*m2)[3][3] - 1.0, XGLI_FLOAT_PRECISION)) {
		memberRecord |= XGL_TRANS_GROUP_AFFINE;
	    }
	    flag &= ~(XGLI_TRANS_INVERSE_VALID | 
			XGLI_TRANS_SINGULAR |
			XGLI_TRANS_EXTERN_MATRIX_VALID |
			XGLI_TRANS_MATRIX_NORM_VALID);
	}
    }

    if (flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}
