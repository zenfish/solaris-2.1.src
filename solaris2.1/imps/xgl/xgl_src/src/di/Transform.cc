/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Transform.cc	1.27	92/10/23 SMI"

#include "xgli/SysState.h"
#include "xgli/Transform.h"
#include "xgli/utils.h"


/****
 *
 *      @@@@@  @@@@    @@@   @   @   @@@   @@@@@   @@@   @@@@   @   @
 *        @    @   @  @   @  @@  @  @      @      @   @  @   @  @@ @@
 *        @    @@@@   @@@@@  @ @ @   @@@   @@@@   @   @  @@@@   @ @ @
 *        @    @  @   @   @  @  @@      @  @      @   @  @  @   @   @
 *        @    @   @  @   @  @   @   @@@   @       @@@   @   @  @   @
 *
 ****/


//
// Constructors
//

XglTransform::XglTransform(XglSysState* sys_state) : XglObject(sys_state)
{
    TRACE("XglTransform::XglTransform");

    //
    // Initialize objType
    //
    objType = XGL_TRANS;

    //
    // Initialization of Attributes
    //
    dataType = XGL_DATA_FLT;
    dimension = XGL_TRANS_3D;

    //
    // Initialization of Cached Data
    //
    flag = 0;

    matrix = (double *) new Xgli_matrix_d4x4;
    if (!matrix) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_TRANS, NULL, NULL);
	return;
    }

    matrixFloat = (float *) new Xgli_matrix_f4x4;
    if (!matrixFloat) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_TRANS, NULL, NULL);
	XGLI_DELETE(matrix);
	return;
    }

    inverseDouble = NULL;
    matrixInt = NULL;

    // Initialize transform to identity
    identity();

    // From now on, notify to users any transform change
    flag |= XGLI_TRANS_NOTIFY_USERS;
}


//
// Destructor
//

XglTransform::~XglTransform()
{
    TRACE("XglTransform::~XglTransform");

    if (matrix) {
	XGLI_DELETE (matrix);
    }
    if (inverseDouble) {
	XGLI_DELETE (inverseDouble);
    }
    if (matrixFloat) {
	XGLI_DELETE (matrixFloat);
    }
    if (matrixInt) {
	XGLI_DELETE (matrixInt);
    }
}


//
// External Functions: Map to API
//
void XglTransform::setDataType(const Xgl_data_type data_type)
{
    TRACE("XglTransform::setDataType");

    // Check for read-only transform
    //
    if (flag & XGLI_TRANS_READ_ONLY) {
	XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return;
    }

    if (dataType != data_type) {
	dataType = data_type;

	if (dataType != XGL_DATA_INT) {

	    // Data type is either float or double.  Internally, there
	    // is no difference between the two.  Matrix-matrix 
	    // multiplications and matrix inversions are done with
	    // double precision.  Both always have a single precision
	    // matrix allocated.  The superficial difference is at the 
	    // API level: writeSpecific() expects a matrix in the data 
	    // type of the destination transform.
	    //
	    if (matrixInt) {
		XGLI_DELETE (matrixInt);
	    }
	}
	else {

	    // Data type is integer.  Internally, the calculations are
	    // the same as float and double.  However, this type requires 
	    // allocation of an integer matrix.  writeSpecific() expects
	    // a matrix of type int.
	    //
	    if (dimension == XGL_TRANS_2D) {
		matrixInt = (Xgl_sgn32 *) new Xgli_matrix_i3x3;
		flag &= ~XGLI_TRANS_EXTERN_MATRIX_VALID;
	    }
	    else {
		// integer 3D not supported
	        XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS, 
			      "XGL_TRANS_DATA_TYPE", NULL);
		return;
	    }
	    if (!matrixInt) {
		XGLI_DI_ERROR(sysState, "di-1", XGL_TRANS, NULL, NULL);
		return;
	    }
	}

	if (flag & XGLI_TRANS_NOTIFY_USERS) {
	    XglMsg msg;
	    msg.flag = XGLI_MSG_STANDARD;
	    send(msg);
	}
    }
}


void XglTransform::setDimension(const Xgl_trans_dimension dim)
{
    TRACE("XglTransform::setDimension");

    // Check for read-only transform
    //
    if (flag & XGLI_TRANS_READ_ONLY) {
	XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return;
    }

    if (dim != dimension) {
	double*		mat;
	double*		inv;
	float*		mat_float;
	Xgl_sgn32*	mat_int;

	if (dim == XGL_TRANS_2D) {
	    mat = (double *) new Xgli_matrix_d3x3;
	    inv = NULL;
	    mat_float = (float *) new Xgli_matrix_f3x3;
	    if (dataType == XGL_DATA_INT) {
		mat_int = (Xgl_sgn32 *) new Xgli_matrix_i3x3;
	    }
	    else {
		mat_int = NULL;
	    }
	}
	else if (dim == XGL_TRANS_3D) {
	    mat = (double *) new Xgli_matrix_d4x4;
	    inv = NULL;
	    mat_float = (float *) new Xgli_matrix_f4x4;
	    if (dataType == XGL_DATA_INT) {
	        //  integer 3D not supported
	        XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS, 
			      "XGL_TRANS_DIMENSION", NULL);
		return;
	    }
	    else {
		mat_int = NULL;
	    }
	}
	else {
	    XGLI_DI_ERROR(sysState, "di-145", XGL_TRANS, 
			  " XGL_TRANS_DIMENSION", NULL);
	}
	if ((!mat) || (!mat_float) ||
	    ((dataType == XGL_DATA_INT) && (!mat_int))) {
	    //
	    // Couldn't allocate one or more of the required matrices.
	    // Report error, clean up, and exit.
	    //

	    XGLI_DI_ERROR(sysState, "di-1", XGL_TRANS, NULL, NULL);

	    if (mat) {
		XGLI_DELETE (mat);
	    }
	    if (mat_float) {
		XGLI_DELETE (mat_float);
	    }
	    if (mat_int) {
		XGLI_DELETE (mat_int);
	    }
	}
	else {
	    if (matrix) {
		XGLI_DELETE (matrix);
	    }
	    if (inverseDouble) {
		XGLI_DELETE (inverseDouble);
	    }
	    if (matrixFloat) {
		XGLI_DELETE (matrixFloat);
	    }
	    if (matrixInt) {
		XGLI_DELETE (matrixInt);
	    }
	    dimension = dim;
	    matrix = mat;
	    inverseDouble = inv;
	    matrixFloat = mat_float;
	    matrixInt = mat_int;
	    identity();
	}
    }
}
