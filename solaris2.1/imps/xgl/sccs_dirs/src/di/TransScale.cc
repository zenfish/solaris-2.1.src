/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransScale.cc	1.12	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"


extern	XglTransform*	Xgli_trans_temp_d2d;
extern	XglTransform*	Xgli_trans_temp_d3d;

static	Xgli_matrix_d3x3	scale_matrix_d3x3 = {
					1.0, 0.0, 0.0,
					0.0, 1.0, 0.0,
					0.0, 0.0, 1.0 };
static	Xgli_matrix_d4x4	scale_matrix_d4x4 = {
					1.0, 0.0, 0.0, 0.0,
					0.0, 1.0, 0.0, 0.0,
					0.0, 0.0, 1.0, 0.0,
					0.0, 0.0, 0.0, 1.0 };

/****
 *
 * Sets a transform to a scale transform.
 *
 ****/
void XglTransform::scale(const Xgl_pt*           scale_factors,
                         const Xgl_trans_update& update)
{
    double		fx, fy, fz;
    XglTransform*	scale_trans;

    TRACE("XglTransform::scale");

    if (sysState->getErrorDetection()) {
        if (!scale_factors || !scale_factors->pt.f3d) {
	    XGLI_DI_ERROR(sysState, "di-151", XGL_TRANS, NULL, NULL);
	    return;
	}
	if (update != XGL_TRANS_REPLACE &&
	    update != XGL_TRANS_PRECONCAT &&
	    update != XGL_TRANS_POSTCONCAT) {
	    XGLI_DI_ERROR(sysState, "di-150", XGL_TRANS, NULL, NULL);
	    return;
	}
    }

    // Check for read-only transform
    //
    if (flag & XGLI_TRANS_READ_ONLY) {
	XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return;
    }

    if (floatPoint (scale_factors, fx, fy, fz) == NULL) {
	XGLI_DI_ERROR(sysState, "di-147", XGL_TRANS, NULL, NULL);
	return;
    }

    if (dimension == XGL_TRANS_2D) {
	// 2D scale transform

	// Scale matrix
	//
	scale_matrix_d3x3[0][0] = fx;
	scale_matrix_d3x3[1][1] = fy;

	//
	// Put scale transform in destination for replace mode;
	// for preconcat or postconcat, put scale transform in
	// temporary transform object.
	//
	scale_trans = (update == XGL_TRANS_REPLACE)
				? this
				: Xgli_trans_temp_d2d;
	XGLI_MATRIX_COPY (scale_trans->matrix, scale_matrix_d3x3, 
			  3*3, double);
	scale_trans->memberRecord = XGL_TRANS_MEMBER_SCALE;
	if (XGLI_FABS(fx) == XGLI_FABS(fy)) {
	    scale_trans->memberRecord |= XGL_TRANS_GROUP_ANGLE_PRESERV;
	    scale_trans->isotropicScale = XGLI_FABS(fx);
	    if (XGLI_FABS(fx) == 1.0) {
		scale_trans->memberRecord |= XGL_TRANS_GROUP_LENGTH_PRESERV;
	    }
	}
	scale_trans->flag &= ~(XGLI_TRANS_INVERSE_VALID | 
				XGLI_TRANS_SINGULAR |
				XGLI_TRANS_EXTERN_MATRIX_VALID |
				XGLI_TRANS_MATRIX_NORM_VALID);

	switch (update) {
	    case XGL_TRANS_REPLACE:
		break;
	    case XGL_TRANS_PRECONCAT:
		multiply(Xgli_trans_temp_d2d, this);
		return;
	    case XGL_TRANS_POSTCONCAT:
		multiply(this, Xgli_trans_temp_d2d);
		return;
	    default:
		XGLI_DI_ERROR(sysState, "di-150", XGL_TRANS, NULL, NULL);
		return;
	}
    }
    else {
	// 3D scale transform

	// Scale matrix
	scale_matrix_d4x4[0][0] = fx;
	scale_matrix_d4x4[1][1] = fy;
	scale_matrix_d4x4[2][2] = fz;

	//
	// Put scale transform in destination for replace mode;
	// for preconcat or postconcat, put scale transform in
	// temporary transform object.
	//
	scale_trans = (update == XGL_TRANS_REPLACE)
				? this
				: Xgli_trans_temp_d3d;

	XGLI_MATRIX_COPY (scale_trans->matrix, scale_matrix_d4x4,
			  4*4, double);
	scale_trans->memberRecord = XGL_TRANS_MEMBER_SCALE;
	if ((XGLI_FABS(fx) == XGLI_FABS(fy)) && 
	    (XGLI_FABS(fx) == XGLI_FABS(fz))) {
	    scale_trans->memberRecord |= XGL_TRANS_GROUP_ANGLE_PRESERV;
	    scale_trans->isotropicScale = XGLI_FABS(fx);
	    if (XGLI_FABS(fx) == 1.0) {
		scale_trans->memberRecord |= XGL_TRANS_GROUP_LENGTH_PRESERV;
	    }
	}
	scale_trans->flag &= ~(XGLI_TRANS_INVERSE_VALID | 
				XGLI_TRANS_SINGULAR |
				XGLI_TRANS_EXTERN_MATRIX_VALID |
				XGLI_TRANS_MATRIX_NORM_VALID);

	switch (update) {
	    case XGL_TRANS_REPLACE:
		break;
	    case XGL_TRANS_PRECONCAT:
		multiply(Xgli_trans_temp_d3d, this);
		return;
	    case XGL_TRANS_POSTCONCAT:
		multiply(this, Xgli_trans_temp_d3d);
		return;
	    default:
		XGLI_DI_ERROR(sysState, "di-150", XGL_TRANS, NULL, NULL);
		return;
	}
    }

    if (scale_trans->flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}


