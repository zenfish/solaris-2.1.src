/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransRotate.cc	1.10	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include <math.h>


extern	XglTransform*	Xgli_trans_temp_d2d;
extern	XglTransform*	Xgli_trans_temp_d3d;


/****
 *
 * Sets a transform to a rotation transform.
 *
 ****/
void XglTransform::rotate(const double		  angle,
                          const Xgl_axis&	  axis,
                          const Xgl_trans_update& update)
{
    double		cosa, sina;
    XglTransform*	rotate_trans;

    TRACE("XglTransform::rotate");

    if (sysState->getErrorDetection()) {
        if (axis != XGL_AXIS_X &&
	    axis != XGL_AXIS_Y &&
	    axis != XGL_AXIS_Z) {
	    XGLI_DI_ERROR(sysState, "di-149", XGL_TRANS, NULL, NULL);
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

    cosa = cos(angle);
    sina = sin(angle);

    if (dimension == XGL_TRANS_3D) {
	// 3D rotate transform
	//
	register  Xgli_matrix_d4x4	*rot;
	register  double		temp;

	//
	// Put rotation transform in destination for replace mode;
	// for preconcat or postconcat, put rotation transform in
	// temporary transform object.
	//
	if (update == XGL_TRANS_REPLACE) {
	    rotate_trans = this;
	    rot = (Xgli_matrix_d4x4 *) matrix;
	}
	else {
	    rotate_trans = Xgli_trans_temp_d3d;
	    rot = (Xgli_matrix_d4x4 *) Xgli_trans_temp_d3d->matrix;
	}

	switch (axis) {
	    case XGL_AXIS_X:
		(*rot)[1][1] =  cosa;
		(*rot)[1][2] =  sina;
		(*rot)[2][1] = -sina;
		(*rot)[2][2] =  cosa;
		temp = 1.0;
		(*rot)[0][0] = (*rot)[3][3] = temp;
		temp = 0.0;
		(*rot)[0][1] = (*rot)[0][2] = (*rot)[0][3] = 
		(*rot)[1][0] = (*rot)[1][3] = 
		(*rot)[2][0] = (*rot)[2][3] = 
		(*rot)[3][0] = (*rot)[3][1] = (*rot)[3][2] = temp;
		break;
	    case XGL_AXIS_Y:
		(*rot)[0][0] =  cosa;
		(*rot)[0][2] = -sina;
		(*rot)[2][0] =  sina;
		(*rot)[2][2] =  cosa;
		temp = 1.0;
		(*rot)[1][1] = (*rot)[3][3] = temp;
		temp = 0.0;
		(*rot)[0][1] = (*rot)[0][3] = 
		(*rot)[1][0] = (*rot)[1][2] = (*rot)[1][3] = 
		(*rot)[2][1] = (*rot)[2][3] = 
		(*rot)[3][0] = (*rot)[3][1] = (*rot)[3][2] = temp;
		break;
	    case XGL_AXIS_Z:
		(*rot)[0][0] =  cosa;
		(*rot)[0][1] =  sina;
		(*rot)[1][0] = -sina;
		(*rot)[1][1] =  cosa;
		temp = 1.0;
		(*rot)[2][2] = (*rot)[3][3] = temp;
		temp = 0.0;
		(*rot)[0][2] = (*rot)[0][3] = 
		(*rot)[1][2] = (*rot)[1][3] = 
		(*rot)[2][0] = (*rot)[2][1] = (*rot)[2][3] = 
		(*rot)[3][0] = (*rot)[3][1] = (*rot)[3][2] = temp;
		break;
	    default:
		XGLI_DI_ERROR(sysState, "di-149", XGL_TRANS, NULL, NULL);
		return;
	}
	rotate_trans->memberRecord = XGL_TRANS_MEMBER_ROTATION;
	rotate_trans->flag &= ~(XGLI_TRANS_INVERSE_VALID | 
				XGLI_TRANS_SINGULAR |
				XGLI_TRANS_EXTERN_MATRIX_VALID |
				XGLI_TRANS_MATRIX_NORM_VALID);
	rotate_trans->isotropicScale = 1.0;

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
    else {
	// 2D rotate transform
	//
	register  Xgli_matrix_d3x3  *rot;

	//
	// Put rotation transform in destination for replace mode;
	// for preconcat or postconcat, put rotation transform in
	// temporary transform object.
	//
	if (update == XGL_TRANS_REPLACE) {
	    rotate_trans = this;
	    rot = (Xgli_matrix_d3x3 *) matrix;
	}
	else {
	    rotate_trans = Xgli_trans_temp_d2d;
	    rot = (Xgli_matrix_d3x3 *) Xgli_trans_temp_d2d->matrix;
	}

	(*rot)[0][0] =  cosa;
	(*rot)[0][1] =  sina;
	(*rot)[1][0] = -sina;
	(*rot)[1][1] =  cosa;
	(*rot)[0][2] = (*rot)[1][2] = (*rot)[2][0] = (*rot)[2][1] = 0.0;
	(*rot)[2][2] = 1.0;
	rotate_trans->memberRecord = XGL_TRANS_GROUP_ROTATION;
	rotate_trans->flag &= ~(XGLI_TRANS_INVERSE_VALID | 
				XGLI_TRANS_SINGULAR |
				XGLI_TRANS_EXTERN_MATRIX_VALID |
				XGLI_TRANS_MATRIX_NORM_VALID);
	rotate_trans->isotropicScale = 1.0;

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

    if (rotate_trans->flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}
