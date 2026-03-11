/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransIdent.cc	1.13	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"


static	Xgli_matrix_d3x3	identity_d3x3 = {
				    1.0, 0.0, 0.0,
				    0.0, 1.0, 0.0,
				    0.0, 0.0, 1.0 };

static	Xgli_matrix_d4x4	identity_d4x4 = {
				    1.0, 0.0, 0.0, 0.0,
				    0.0, 1.0, 0.0, 0.0,
				    0.0, 0.0, 1.0, 0.0,
				    0.0, 0.0, 0.0, 1.0 };


/****
 *
 * Sets a transform to the Identity transform.
 *
 ****/
void XglTransform::identity()
{
    TRACE("XglTransform::identity");

    // Check for read-only transform
    //
    if (flag & XGLI_TRANS_READ_ONLY) {
        XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return;
    }

    if (dimension == XGL_TRANS_2D) {
	XGLI_MATRIX_COPY (matrix, identity_d3x3, 3*3, double);
    }
    else {
	XGLI_MATRIX_COPY (matrix, identity_d4x4, 4*4, double);
    }

    memberRecord = XGL_TRANS_MEMBER_IDENTITY;
    isotropicScale = 1.0;
    norm = 1.0;
    normInverse = 1.0;
    flag &= ~(XGLI_TRANS_INVERSE_VALID | XGLI_TRANS_SINGULAR |
	      XGLI_TRANS_EXTERN_MATRIX_VALID | XGLI_TRANS_MATRIX_NORM_VALID);

    if (flag & XGLI_TRANS_NOTIFY_USERS) {
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}
