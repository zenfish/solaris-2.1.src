/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransTransl.cc	1.12	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"


extern	XglTransform*	Xgli_trans_temp_d2d;
extern	XglTransform*	Xgli_trans_temp_d3d;

static	Xgli_matrix_d3x3	translate_matrix_d3x3 = {
					1.0, 0.0, 0.0,
					0.0, 1.0, 0.0,
					0.0, 0.0, 1.0 };
static	Xgli_matrix_d4x4	translate_matrix_d4x4 = {
					1.0, 0.0, 0.0, 0.0,
					0.0, 1.0, 0.0, 0.0,
					0.0, 0.0, 1.0, 0.0,
					0.0, 0.0, 0.0, 1.0 };

/****
 *
 * Sets a transform to a translation transform.
 *
 ****/
void XglTransform::translate(const Xgl_pt*           offset,
                             const Xgl_trans_update& update)
{
    double		fx, fy, fz;
    XglTransform*	translate_trans;

    TRACE("XglTransform::translate");

    if (sysState->getErrorDetection()) {
        if (!offset || !offset->pt.f3d) {
	    XGLI_DI_ERROR(sysState, "di-152", XGL_TRANS, NULL, NULL);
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

    if (floatPoint (offset, fx, fy, fz) == NULL) {
	XGLI_DI_ERROR(sysState, "di-147", XGL_TRANS, NULL, NULL);
	return;
    }

    if (dimension == XGL_TRANS_2D) {
	// 2D translation transform

	// Translation matrix
	//
	translate_matrix_d3x3[2][0] = fx;
	translate_matrix_d3x3[2][1] = fy;

	//
	// Put translation transform in destination for replace mode;
	// for preconcat or postconcat, put translation transform in
	// temporary transform object.
	//
	translate_trans = (update == XGL_TRANS_REPLACE)
					? this
					: Xgli_trans_temp_d2d;
	XGLI_MATRIX_COPY (translate_trans->matrix, translate_matrix_d3x3, 
			  3*3, double);
	translate_trans->memberRecord = XGL_TRANS_MEMBER_TRANSLATION;
	translate_trans->flag &= ~(XGLI_TRANS_INVERSE_VALID | 
				   XGLI_TRANS_SINGULAR |
				   XGLI_TRANS_EXTERN_MATRIX_VALID |
				   XGLI_TRANS_MATRIX_NORM_VALID);
	translate_trans->isotropicScale = 1.0;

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
	// 3D translate transform

	// Translation matrix
	//
	translate_matrix_d4x4[3][0] = fx;
	translate_matrix_d4x4[3][1] = fy;
	translate_matrix_d4x4[3][2] = fz;

	//
	// Put translation transform in destination for replace mode;
	// for preconcat or postconcat, put translation transform in
	// temporary transform object.
	//
	translate_trans = (update == XGL_TRANS_REPLACE)
					? this
					: Xgli_trans_temp_d3d;

	XGLI_MATRIX_COPY (translate_trans->matrix, translate_matrix_d4x4, 
			  4*4, double);
	translate_trans->memberRecord = XGL_TRANS_MEMBER_TRANSLATION;
	translate_trans->flag &= ~(XGLI_TRANS_INVERSE_VALID |
				   XGLI_TRANS_SINGULAR |
				   XGLI_TRANS_EXTERN_MATRIX_VALID |
				   XGLI_TRANS_MATRIX_NORM_VALID);
	translate_trans->isotropicScale = 1.0;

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

    if (flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}
