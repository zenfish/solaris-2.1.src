/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransInvert.cc	1.13	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"


static  Xgli_matrix_d3x3     identity_d3x3 = {
				1.0, 0.0, 0.0,
				0.0, 1.0, 0.0,
				0.0, 0.0, 1.0 };

static  Xgli_matrix_d4x4     identity_d4x4 = {
				1.0, 0.0, 0.0, 0.0,
				0.0, 1.0, 0.0, 0.0,
				0.0, 0.0, 1.0, 0.0,
				0.0, 0.0, 0.0, 1.0 };


/****
 *
 * If the source transform has an inverse, this function calculates the
 * inverse and places it in the destination transform, which can be the
 * same as the source.  Assumes data type is always float.  Returns NULL
 * on error, or application's object handle to the destination transform
 * otherwise.
 *
 * References:
 *
 *    Press, Flannery, Teukolsky, Vetterling, 
 *    _Numerical_Recipes_in_C_, Cambridge University Press, 
 *    1988, pp 45-46.
 *
 *    Kevin Wu, "Fast Matrix Inversion", in Graphics Gems II,
 *    James Arvo, Editor, Academic Press, 1991, pp. 342-350.
 *
 ****/
XglTransform* XglTransform::invert(XglTransform* src)
{
    XglMsg msg;

    TRACE("XglTransform::invert");

    if (sysState->getErrorDetection()) {
        if (!src) {
	    XGLI_DI_ERROR(sysState, "di-112", XGL_TRANS, NULL, NULL);	    
	    return (XglTransform*) NULL;
	}
    }

    /* Check for read-only transform */
    if (flag & XGLI_TRANS_READ_ONLY) {
        XGLI_DI_ERROR(sysState, "di-120", XGL_TRANS, NULL, NULL);
	return (XglTransform*) NULL;
    }

    /* Check for mismatched dimensions */
    if (dimension != src->dimension) {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);	    
	return (XglTransform*) NULL;
    }

    /* Check for singular source transform */
    if (src->flag & XGLI_TRANS_SINGULAR) {
        XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);	    
	return (XglTransform*) NULL;
    }

    /* Is the source transform an identity? */
    if (src->memberRecord & XGL_TRANS_GROUP_IDENTITY) {

	/* Is destination transform not an identity? */
	if (!(memberRecord & XGL_TRANS_GROUP_IDENTITY)) {
	     identity();
	     /* No need to notify users in that case */
	}
	return (this);
    }

    msg.flag = XGLI_MSG_STANDARD;

    /* Allocate memory for inverse if necessary */
    getInverseDouble();
    src->getInverseDouble();

    /* Are both source and destination transforms 2D? */
    if (src->dimension == XGL_TRANS_2D) {

	/* Does the transform already contain a valid inverse? */
	if (src->flag & XGLI_TRANS_INVERSE_VALID) {

	    /* Inverse is already known; it's stored in src_trans */

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source is same as destination and inverse is known */
		Xgli_matrix_d3x3	temp;

		/* Save matrix of trans in temp */
		XGLI_MATRIX_COPY (temp, matrix, 3*3, double);

		/* Copy inverse of trans to its matrix */
		XGLI_MATRIX_COPY (matrix, inverseDouble, 3*3, double);

		/* Copy temp to inverse of trans */
		XGLI_MATRIX_COPY (inverseDouble, temp, 3*3, double);

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
                }
	        return (this);
	    }

	    else {
		/* Source is different than destination and inverse is known */

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 3*3, double);

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 3*3, double);

		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
                }
	        return (this);
	    }
	}

	/* Is the source a scale transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_SCALE) {

	    /* Inverse is trivial: take reciprocal of diagonal elements */
	    register  Xgli_matrix_d3x3	*src_mat;

	    /* Are any diagonal elements zero? */
	    src_mat = (Xgli_matrix_d3x3 *) src->matrix;
	    if ( ((*src_mat)[0][0] == 0.0) || 
		 ((*src_mat)[1][1] == 0.0) ) {

		/* Transform is singular */
		src->flag |= XGLI_TRANS_SINGULAR;
	        XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		return (XglTransform*) NULL;
	    }

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 3*3, double);

	    /* Is source same as destination? */
	    if (src == this) {
		/* Source scale transform is same as destination */

		/* Invert matrix of source */
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source scale transform is different than destination */

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d3x3 *) src->inverseDouble;
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 3*3, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 3*3, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
                }
		return (this);
	    }
	}

	/* Is the source a translation transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_TRANSLATION) {

	    /* Inverse is trivial: take negative of translation elements */
	    register  Xgli_matrix_d3x3	*src_mat;

	    src_mat = (Xgli_matrix_d3x3 *) src->matrix;

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 3*3, double);

	    /* Is source same as destination? */
	    if (src == this) {
		/* Source translation transform is same as destination */

		/* Invert matrix of source */
		(*src_mat)[2][0] = -(*src_mat)[2][0];
		(*src_mat)[2][1] = -(*src_mat)[2][1];

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source translation transform is different than destination */

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d3x3 *) src->inverseDouble;
		(*src_mat)[2][0] = -(*src_mat)[2][0];
		(*src_mat)[2][1] = -(*src_mat)[2][1];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 3*3, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 3*3, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a scale-translation transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_WINDOW) {

	    /* Inverse is trivial */
	    register  Xgli_matrix_d3x3	*src_mat;

	    /* Are any diagonal elements zero? */
	    src_mat = (Xgli_matrix_d3x3 *) src->matrix;
	    if ( ((*src_mat)[0][0] == 0.0) || 
		 ((*src_mat)[1][1] == 0.0) ) {

		/* Transform is singular */
		src->flag |= XGLI_TRANS_SINGULAR;
	        XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		return (XglTransform*) NULL;
	    }

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 3*3, double);

	    /* Is source same as destination? */
	    if (src == this) {
		/* Source scale-translation transform is same as destination */

		/* Invert matrix of source */
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];
		(*src_mat)[2][0] = - (*src_mat)[2][0] * (*src_mat)[0][0];
		(*src_mat)[2][1] = - (*src_mat)[2][1] * (*src_mat)[1][1];

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		// Source scale-translation transform is different than 
		// destination.

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d3x3 *) src->inverseDouble;
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];
		(*src_mat)[2][0] = - (*src_mat)[2][0] * (*src_mat)[0][0];
		(*src_mat)[2][1] = - (*src_mat)[2][1] * (*src_mat)[1][1];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 3*3, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 3*3, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a rotation transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_ROTATION) {

	    /* Inverse is trivial: take transpose of source */
	    register  Xgli_matrix_d3x3	*src_mat;

	    src_mat = (Xgli_matrix_d3x3 *) src->matrix;

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 3*3, double);

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source translation transform is same as destination */
		register  double	temp;

		/* Invert matrix of source */
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    temp = (*src_mat)[0][2];
		    (*src_mat)[0][2] = (*src_mat)[2][0];
		    (*src_mat)[2][0] = temp;
		    temp = (*src_mat)[1][2];
		    (*src_mat)[1][2] = (*src_mat)[2][1];
		    (*src_mat)[2][1] = temp;
		}

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source rotation transform is different than destination */
		register  double	temp;

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d3x3 *) src->inverseDouble;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		temp = (*src_mat)[0][2];
		    (*src_mat)[0][2] = (*src_mat)[2][0];
		    (*src_mat)[2][0] = temp;
		    temp = (*src_mat)[1][2];
		    (*src_mat)[1][2] = (*src_mat)[2][1];
		    (*src_mat)[2][1] = temp;
		}

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 3*3, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 3*3, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		isotropicScale = 1.0;
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Calculate inverse of general matrix */
	else {
	    Xgli_matrix_d3x3			temp1, temp2;

	    /* Copy matrix of source to temp1 */
	    XGLI_MATRIX_COPY (temp1, src->matrix, 3*3, double);

	    /* Is the transform affine? */
	    if (src->memberRecord & XGL_TRANS_GROUP_AFFINE) {

		/* Transform is affine: inverse is easy to calculate */
		register  Xgli_matrix_d3x3	*t1;
			  double 		ad, bc, relative_diff;

		t1 = (Xgli_matrix_d3x3 *) temp1;
		ad = (*t1)[0][0] * (*t1)[1][1];
		bc = (*t1)[0][1] * (*t1)[1][0];

		/* Is matrix singular? */
		relative_diff = (ad - bc)/ad;
		if (XGLI_FABS(relative_diff) < XGLI_FLOAT_PRECISION) {
		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
		    XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    /* Calculate inverse by adjoint over determinant */
		    register  double		det_1;
		    register  Xgli_matrix_d3x3	*t2;

		    t2 = (Xgli_matrix_d3x3 *) temp2;
		    det_1 = 1.0 / (ad - bc);
		    (*t2)[0][0] =  (*t1)[1][1] * det_1;
		    (*t2)[1][0] = -(*t1)[1][0] * det_1;
		    (*t2)[2][0] = ((*t1)[1][0] * (*t1)[2][1] -
				   (*t1)[1][1] * (*t1)[2][0]) * det_1;
		    (*t2)[0][1] = -(*t1)[0][1] * det_1;
		    (*t2)[1][1] =  (*t1)[0][0] * det_1;
		    (*t2)[2][1] = ((*t1)[0][1] * (*t1)[2][0] -
				   (*t1)[0][0] * (*t1)[2][1]) * det_1;
		    (*t2)[0][2] = (*t2)[1][2] = 0.0;
		    (*t2)[2][2] = 1.0;
		}
	    }

#ifdef XGLI_GENERAL_INVERSE_D3X3
	    /* Transform is 3x3 */
	    else {
		double		*tt1[3];
		Xgl_usgn32	row_perm[3];
		Xgl_sgn32	even_row_xchg;

		/* Use general LU decomposition and backsubstitution code */
		tt1[0] = temp1[0];
		tt1[1] = temp1[1];
		tt1[2] = temp1[2];

		/* Calculate LU decomposition: Is the matrix singular? */
		if (!xgli_LU_decomposition (tt1, 3, row_perm, &even_row_xchg)) {
		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
		    XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    /* Calculate inverse column by column */
		    double	col[3];
		    Xgl_usgn32	i, j;

		    for (j = 0; j < 3; j++) {
			for (i = 0; i < 3; i++) {
			    col[i] = identity_d3x3[i][j];
			}
			xgli_LU_backsubstitution (tt1, 3, row_perm, col);
			for (i = 0; i < 3; i++) {
			    temp2[i][j] = col[i];
			}
		    }
		}
	    }
#else
	    /* Transform is 3x3 */
	    else {
		Xgl_usgn32	row_perm[3];
		Xgl_sgn32	even_row_xchg;

		/*
		 * Use LU decomposition and backsubstitution code specifically
		 * for floating-point 3x3 matrices.
		 */

		/* Calculate LU decomposition: Is the matrix singular? */
		if (!luDecompositionD3x3(temp1, row_perm, 
					 &even_row_xchg)) {
		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
	            XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    XGLI_MATRIX_COPY (temp2, identity_d3x3, 3*3, double);
		    luBacksubstitutionD3x3 (temp1, row_perm, temp2);
		}
	    }
#endif
	    /* temp2 now contains the inverse */

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source is same as destination */

		/* Copy matrix of source to inverse of source */
		XGLI_MATRIX_COPY (inverseDouble, matrix, 3*3, double);

		/* Copy temp2 to matrix of source */
		XGLI_MATRIX_COPY (matrix, temp2, 3*3, double);

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source is different than destination */

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 3*3, double);

		/* Copy temp2 to inverse of source and matrix of destination */
		XGLI_MATRIX_COPY (src->inverseDouble, temp2, 3*3, double);
		XGLI_MATRIX_COPY (matrix, temp2, 3*3, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
                if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}
    }
    else {
	/* Both transforms are 3D */

	/* Does the transform already contain a valid inverse? */
	if (src->flag & XGLI_TRANS_INVERSE_VALID) {

	    /* Inverse is already known; it's stored in src_trans */

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source is same as destination and inverse is known */
		Xgli_matrix_d4x4	temp;

		/* Save matrix of trans in temp */
		XGLI_MATRIX_COPY (temp, matrix, 4*4, double);

		/* Copy inverse of trans to its matrix */
		XGLI_MATRIX_COPY (matrix, inverseDouble, 4*4, double);

		/* Copy temp to inverse of trans */
		XGLI_MATRIX_COPY (inverseDouble, temp, 4*4, double);

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
	        return (this);
	    }

	    else {
		/* Source is different than destination and inverse is known */

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
	        return (this);
	    }
	}

	/* Is the source a scale transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_SCALE) {

	    /* Inverse is trivial: take reciprocal of diagonal elements */
	    register  Xgli_matrix_d4x4	*src_mat;

	    /* Are any diagonal elements zero? */
	    src_mat = (Xgli_matrix_d4x4 *) src->matrix;
	    if ( ((*src_mat)[0][0] == 0.0) || 
		 ((*src_mat)[1][1] == 0.0) || 
		 ((*src_mat)[2][2] == 0.0) ) {

		/* Transform is singular */
		src->flag |= XGLI_TRANS_SINGULAR;
	        XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		return (XglTransform*) NULL;
	    }

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 4*4, double);

	    /* Is source same as destination? */
	    if (src == this) {
		/* Source scale transform is same as destination */

		/* Invert matrix of source */
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];
		(*src_mat)[2][2] = 1.0 / (*src_mat)[2][2];

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source scale transform is different than destination */

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d4x4 *) src->inverseDouble;
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];
		(*src_mat)[2][2] = 1.0 / (*src_mat)[2][2];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a translation transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_TRANSLATION) {

	    /* Inverse is trivial: take negative of translation elements */
	    register  Xgli_matrix_d4x4	*src_mat;

	    src_mat = (Xgli_matrix_d4x4 *) src->matrix;

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 4*4, double);

	    /* Is source same as destination? */
	    if (src == this) {
		/* Source translation transform is same as destination */

		/* Invert matrix of source */
		(*src_mat)[3][0] = -(*src_mat)[3][0];
		(*src_mat)[3][1] = -(*src_mat)[3][1];
		(*src_mat)[3][2] = -(*src_mat)[3][2];

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source translation transform is different than destination */

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d4x4 *) src->inverseDouble;
		(*src_mat)[3][0] = -(*src_mat)[3][0];
		(*src_mat)[3][1] = -(*src_mat)[3][1];
		(*src_mat)[3][2] = -(*src_mat)[3][2];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a scale-translation transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_WINDOW) {

	    /* Inverse is trivial */
	    register  Xgli_matrix_d4x4	*src_mat;

	    /* Are any diagonal elements zero? */
	    src_mat = (Xgli_matrix_d4x4 *) src->matrix;
	    if ( ((*src_mat)[0][0] == 0.0) || 
		 ((*src_mat)[1][1] == 0.0) || 
		 ((*src_mat)[2][2] == 0.0) ) {

		/* Transform is singular */
		src->flag |= XGLI_TRANS_SINGULAR;
	        XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		return (XglTransform*) NULL;
	    }

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 4*4, double);

	    /* Is source same as destination? */
	    if (src == this) {
		/* Source scale-translation transform is same as destination */

		/* Invert matrix of source */
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];
		(*src_mat)[2][2] = 1.0 / (*src_mat)[2][2];
		(*src_mat)[3][0] = - (*src_mat)[3][0] * (*src_mat)[0][0];
		(*src_mat)[3][1] = - (*src_mat)[3][1] * (*src_mat)[1][1];
		(*src_mat)[3][2] = - (*src_mat)[3][2] * (*src_mat)[2][2];

		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / isotropicScale;
		}
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		// Source scale-translation transform is different than 
		// destination.

		/* Invert inverse of source */
		src_mat = (Xgli_matrix_d4x4 *) src->inverseDouble;
		(*src_mat)[0][0] = 1.0 / (*src_mat)[0][0];
		(*src_mat)[1][1] = 1.0 / (*src_mat)[1][1];
		(*src_mat)[2][2] = 1.0 / (*src_mat)[2][2];
		(*src_mat)[3][0] = - (*src_mat)[3][0] * (*src_mat)[0][0];
		(*src_mat)[3][1] = - (*src_mat)[3][1] * (*src_mat)[1][1];
		(*src_mat)[3][2] = - (*src_mat)[3][2] * (*src_mat)[2][2];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {
		    isotropicScale = 1.0 / src->isotropicScale;
		}
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a rotation transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_ROTATION) {

	    /* Inverse is trivial: take transpose of source */
	    register  Xgli_matrix_d4x4	*src_mat;

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 4*4, double);

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source rotation transform is same as destination */
		register  double	temp;

		/* Invert matrix of source with transpose */
		src_mat = (Xgli_matrix_d4x4 *) matrix;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		temp = (*src_mat)[0][2];
		(*src_mat)[0][2] = (*src_mat)[2][0];
		(*src_mat)[2][0] = temp;
		temp = (*src_mat)[1][2];
		(*src_mat)[1][2] = (*src_mat)[2][1];
		(*src_mat)[2][1] = temp;

		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    temp = (*src_mat)[0][3];
		    (*src_mat)[0][3] = (*src_mat)[3][0];
		    (*src_mat)[3][0] = temp;
		    temp = (*src_mat)[1][3];
		    (*src_mat)[1][3] = (*src_mat)[3][1];
		    (*src_mat)[3][1] = temp;
		    temp = (*src_mat)[2][3];
		    (*src_mat)[2][3] = (*src_mat)[3][2];
		    (*src_mat)[3][2] = temp;
		}

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source rotation transform is different than destination */
		register  double	temp;

		/* Invert inverse of source with transpose */
		src_mat = (Xgli_matrix_d4x4 *) src->inverseDouble;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		temp = (*src_mat)[0][2];
		(*src_mat)[0][2] = (*src_mat)[2][0];
		(*src_mat)[2][0] = temp;
		temp = (*src_mat)[1][2];
		(*src_mat)[1][2] = (*src_mat)[2][1];
		(*src_mat)[2][1] = temp;

		if (!(memberRecord & XGL_TRANS_GROUP_AFFINE)) {
		    temp = (*src_mat)[0][3];
		    (*src_mat)[0][3] = (*src_mat)[3][0];
		    (*src_mat)[3][0] = temp;
		    temp = (*src_mat)[1][3];
		    (*src_mat)[1][3] = (*src_mat)[3][1];
		    (*src_mat)[3][1] = temp;
		    temp = (*src_mat)[2][3];
		    (*src_mat)[2][3] = (*src_mat)[3][2];
		    (*src_mat)[3][2] = temp;
		}

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		isotropicScale = 1.0;
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a length-preserving transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_LENGTH_PRESERV) {

	    /* Inverse is trivial:
	     *         --       --          --         --
	     *         |         | -1       |    T      |
	     *         | Q     0 |          |   Q     0 |
	     *   -1    |         |          |           |
	     *  M   =  |         |      =   |     T     |
	     *         | C     1 |          | -C Q    1 |
	     *         |         |          |           |
	     *         --       --          --         --
	     *
	     *   M is a 4x4 length-preserving matrix.
	     *   Q is the orthogonal upper left 3x3 submatrix of M.
	     *
	     */
	    register  Xgli_matrix_d4x4	*src_mat;

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 4*4, double);

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source length-preserving transform is same as destination */
		register  double	temp;
			  double	row[3];

		/* Invert 3x3 submatrix of source with transpose */
		src_mat = (Xgli_matrix_d4x4 *) matrix;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		temp = (*src_mat)[0][2];
		(*src_mat)[0][2] = (*src_mat)[2][0];
		(*src_mat)[2][0] = temp;
		temp = (*src_mat)[1][2];
		(*src_mat)[1][2] = (*src_mat)[2][1];
		(*src_mat)[2][1] = temp;

		/* Calculate last row */
		row[0] = - ( (*src_mat)[3][0] * (*src_mat)[0][0] +
			     (*src_mat)[3][1] * (*src_mat)[1][0] +
			     (*src_mat)[3][2] * (*src_mat)[2][0] );
		row[1] = - ( (*src_mat)[3][0] * (*src_mat)[0][1] +
			     (*src_mat)[3][1] * (*src_mat)[1][1] +
			     (*src_mat)[3][2] * (*src_mat)[2][1] );
		row[2] = - ( (*src_mat)[3][0] * (*src_mat)[0][2] +
			     (*src_mat)[3][1] * (*src_mat)[1][2] +
			     (*src_mat)[3][2] * (*src_mat)[2][2] );

		(*src_mat)[3][0] = row[0];
		(*src_mat)[3][1] = row[1];
		(*src_mat)[3][2] = row[2];

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source length-preserving transform is different than 
		 * destination.
		 */
		register  double	temp;
			  double	row[3];

		/* Invert inverse of source with transpose */
		src_mat = (Xgli_matrix_d4x4 *) src->inverseDouble;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		temp = (*src_mat)[0][2];
		(*src_mat)[0][2] = (*src_mat)[2][0];
		(*src_mat)[2][0] = temp;
		temp = (*src_mat)[1][2];
		(*src_mat)[1][2] = (*src_mat)[2][1];
		(*src_mat)[2][1] = temp;

		/* Calculate last row */
		row[0] = - ( (*src_mat)[3][0] * (*src_mat)[0][0] +
			     (*src_mat)[3][1] * (*src_mat)[1][0] +
			     (*src_mat)[3][2] * (*src_mat)[2][0] );
		row[1] = - ( (*src_mat)[3][0] * (*src_mat)[0][1] +
			     (*src_mat)[3][1] * (*src_mat)[1][1] +
			     (*src_mat)[3][2] * (*src_mat)[2][1] );
		row[2] = - ( (*src_mat)[3][0] * (*src_mat)[0][2] +
			     (*src_mat)[3][1] * (*src_mat)[1][2] +
			     (*src_mat)[3][2] * (*src_mat)[2][2] );

		(*src_mat)[3][0] = row[0];
		(*src_mat)[3][1] = row[1];
		(*src_mat)[3][2] = row[2];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		isotropicScale = 1.0;
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	/* Is the source a angle-preserving transform? */
	else if (src->memberRecord & XGL_TRANS_GROUP_ANGLE_PRESERV) {

	    /* Inverse is trivial:
	     *         --       --          --         --
	     *         |         | -1       |    -1     |
	     *         | A     0 |          |   A     0 |
	     *   -1    |         |          |           |
	     *  M   =  |         |      =   |     -1    |
	     *         | C     1 |          | -C A    1 |
	     *         |         |          |           |
	     *         --       --          --         --
	     *
	     *   M is a 4x4 angle-preserving matrix.
	     *   A is the orthogonal upper left 3x3 submatrix of M.
	     *
	     *   Let A = sQ, where s is the positive isotropic scale factor.
	     *   then
	     *           -1       -1    -1  -1    T  -1       T  -2    T  -2
	     *		A   = (sQ)   = Q   s   = Q  s   = (sQ)  s   = A  s
	     *
	     */
	    register  Xgli_matrix_d4x4	*src_mat;

	    /* Copy matrix of source to inverse of source */
	    XGLI_MATRIX_COPY (src->inverseDouble, src->matrix, 4*4, double);

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source translation transform is same as destination */
		register  double	temp;
		register  double	scale;
			  double	row[3];

		/* Invert 3x3 submatrix of source with transpose and scaling */
		src_mat = (Xgli_matrix_d4x4 *) matrix;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		temp = (*src_mat)[0][2];
		(*src_mat)[0][2] = (*src_mat)[2][0];
		(*src_mat)[2][0] = temp;
		temp = (*src_mat)[1][2];
		(*src_mat)[1][2] = (*src_mat)[2][1];
		(*src_mat)[2][1] = temp;

		scale = 1.0 / (isotropicScale * isotropicScale);
		(*src_mat)[0][0] *= scale;
		(*src_mat)[0][1] *= scale;
		(*src_mat)[0][2] *= scale;
		(*src_mat)[1][0] *= scale;
		(*src_mat)[1][1] *= scale;
		(*src_mat)[1][2] *= scale;
		(*src_mat)[2][0] *= scale;
		(*src_mat)[2][1] *= scale;
		(*src_mat)[2][2] *= scale;

		/* Calculate last row */
		row[0] = - ( (*src_mat)[3][0] * (*src_mat)[0][0] +
			     (*src_mat)[3][1] * (*src_mat)[1][0] +
			     (*src_mat)[3][2] * (*src_mat)[2][0] );
		row[1] = - ( (*src_mat)[3][0] * (*src_mat)[0][1] +
			     (*src_mat)[3][1] * (*src_mat)[1][1] +
			     (*src_mat)[3][2] * (*src_mat)[2][1] );
		row[2] = - ( (*src_mat)[3][0] * (*src_mat)[0][2] +
			     (*src_mat)[3][1] * (*src_mat)[1][2] +
			     (*src_mat)[3][2] * (*src_mat)[2][2] );

		(*src_mat)[3][0] = row[0];
		(*src_mat)[3][1] = row[1];
		(*src_mat)[3][2] = row[2];

		isotropicScale = 1.0 / isotropicScale;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source angle-preserving transform is different than 
		 * destination.
		 */
		register  double	temp;
		register  double	scale;
			  double	row[3];

		/* Invert inverse of source with transpose */
		src_mat = (Xgli_matrix_d4x4 *) src->inverseDouble;
		temp = (*src_mat)[0][1];
		(*src_mat)[0][1] = (*src_mat)[1][0];
		(*src_mat)[1][0] = temp;
		temp = (*src_mat)[0][2];
		(*src_mat)[0][2] = (*src_mat)[2][0];
		(*src_mat)[2][0] = temp;
		temp = (*src_mat)[1][2];
		(*src_mat)[1][2] = (*src_mat)[2][1];
		(*src_mat)[2][1] = temp;

		scale = 1.0 / (src->isotropicScale * src->isotropicScale);
		(*src_mat)[0][0] *= scale;
		(*src_mat)[0][1] *= scale;
		(*src_mat)[0][2] *= scale;
		(*src_mat)[1][0] *= scale;
		(*src_mat)[1][1] *= scale;
		(*src_mat)[1][2] *= scale;
		(*src_mat)[2][0] *= scale;
		(*src_mat)[2][1] *= scale;
		(*src_mat)[2][2] *= scale;

		/* Calculate last row */
		row[0] = - ( (*src_mat)[3][0] * (*src_mat)[0][0] +
			     (*src_mat)[3][1] * (*src_mat)[1][0] +
			     (*src_mat)[3][2] * (*src_mat)[2][0] );
		row[1] = - ( (*src_mat)[3][0] * (*src_mat)[0][1] +
			     (*src_mat)[3][1] * (*src_mat)[1][1] +
			     (*src_mat)[3][2] * (*src_mat)[2][1] );
		row[2] = - ( (*src_mat)[3][0] * (*src_mat)[0][2] +
			     (*src_mat)[3][1] * (*src_mat)[1][2] +
			     (*src_mat)[3][2] * (*src_mat)[2][2] );

		(*src_mat)[3][0] = row[0];
		(*src_mat)[3][1] = row[1];
		(*src_mat)[3][2] = row[2];

		/* Copy inverse of source to matrix of destination */
		XGLI_MATRIX_COPY (matrix, src->inverseDouble, 4*4, double);

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		isotropicScale = 1.0 / src->isotropicScale;
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}

	else {
	    Xgli_matrix_d4x4		temp1, temp2;

	    /* Is the transform affine? */

	    if (src->memberRecord & XGL_TRANS_GROUP_AFFINE) {
		/* Transform is affine: inverse can be calculated with a trick.
		 *
		 *         --       --          --         --
		 *         |         | -1       |    -1     |
		 *         | A     0 |          |   A     0 |
		 *   -1    |         |          |           |
		 *  M   =  |         |      =   |     -1    |
		 *         | C     1 |          | -C A    1 |
		 *         |         |          |           |
		 *         --       --          --         --
		 *
		 *   M is a 4x4 affine matrix.
		 *   A is the upper left 3x3 submatrix of M.
		 *
		 * This is a faster way of inverting an affine matrix than
		 * applying the general 4x4 inversion code.
		 */

#ifdef XGLI_SPECIAL_INVERSE_D3X3
		Xgli_matrix_d4x4	*m;
		Xgl_usgn32		row_perm[4];
		Xgl_sgn32		even_row_xchg;
		double			*row;

		/* Copy matrix of source to temp1 */
		XGLI_MATRIX_COPY (temp1, src->matrix, 4*4, double);

		/*
		 * Use LU decomposition and backsubstitution code specifically
		 * for floating-point 3x3 matrices stored in 4x4 arrays.
		 */

		/* Calculate LU decomposition: Is the matrix singular? */
		if (!xgli_LU_decomposition_spec_d3x3(temp1, row_perm, 
						     &even_row_xchg)) {
		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
	            XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    /* Calculate inverse of A by backsubstitution */
		    XGLI_MATRIX_COPY (temp2, identity_d4x4, 4*4, double);
		    xgli_LU_backsubstitution_spec_d3x3 (temp1, row_perm, temp2);

		    /* temp2 now contains the inverse of A */

		    /* Calculate -C inverse(A) */
		    row = (double *) &(temp1[3][0]);
		    m = (Xgli_matrix_d4x4 *) temp2;
		    (*m)[3][0] = - (row[0] * (*m)[0][0] +
				    row[1] * (*m)[1][0] +
				    row[2] * (*m)[2][0]);
		    (*m)[3][1] = - (row[0] * (*m)[0][1] +
				    row[1] * (*m)[1][1] +
				    row[2] * (*m)[2][1]);
		    (*m)[3][2] = - (row[0] * (*m)[0][2] +
				    row[1] * (*m)[1][2] +
				    row[2] * (*m)[2][2]);
		}
#else
		register  Xgli_matrix_d4x4	*m1;
		register  double		det_1;
			  double		pos, neg, dummy;

#define		ACCUMULATE_ON_SIGN		\
		    if (dummy >= 0.0)		\
			pos += dummy;		\
		    else			\
			neg += dummy;

		m1 = (Xgli_matrix_d4x4 *) src->matrix;

		/* Test precision of determinant */
		pos = neg = 0.0;
		dummy =  (*m1)[0][0] * (*m1)[1][1] * (*m1)[2][2];
		ACCUMULATE_ON_SIGN
		dummy =  (*m1)[0][1] * (*m1)[1][2] * (*m1)[2][0];
		ACCUMULATE_ON_SIGN
		dummy =  (*m1)[0][2] * (*m1)[1][0] * (*m1)[2][1];
		ACCUMULATE_ON_SIGN
		dummy = -(*m1)[0][2] * (*m1)[1][1] * (*m1)[2][0];
		ACCUMULATE_ON_SIGN
		dummy = -(*m1)[0][1] * (*m1)[1][0] * (*m1)[2][2];
		ACCUMULATE_ON_SIGN
		dummy = -(*m1)[0][0] * (*m1)[1][2] * (*m1)[2][1];
		ACCUMULATE_ON_SIGN

		det_1 = pos + neg;
		dummy = det_1 / (pos - neg);
		dummy = XGLI_FABS(dummy);

		/* Is the matrix singular? */
		if ((det_1 == 0.0) || (dummy < XGLI_FLOAT_PRECISION)) {

		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
	            XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    /* Calculate inverse(A) = adj(A) / det(A) */
		    register  Xgli_matrix_d4x4	*m2;

		    det_1 = 1.0 / det_1;

		    m2 = (Xgli_matrix_d4x4 *) temp2;
		    (*m2)[0][0] =   ( (*m1)[1][1] * (*m1)[2][2] -
				      (*m1)[1][2] * (*m1)[2][1] ) * det_1;
		    (*m2)[1][0] = - ( (*m1)[1][0] * (*m1)[2][2] -
				      (*m1)[1][2] * (*m1)[2][0] ) * det_1;
		    (*m2)[2][0] =   ( (*m1)[1][0] * (*m1)[2][1] -
				      (*m1)[1][1] * (*m1)[2][0] ) * det_1;
		    (*m2)[0][1] = - ( (*m1)[0][1] * (*m1)[2][2] -
				      (*m1)[0][2] * (*m1)[2][1] ) * det_1;
		    (*m2)[1][1] =   ( (*m1)[0][0] * (*m1)[2][2] -
				      (*m1)[0][2] * (*m1)[2][0] ) * det_1;
		    (*m2)[2][1] = - ( (*m1)[0][0] * (*m1)[2][1] -
				      (*m1)[0][1] * (*m1)[2][0] ) * det_1;
		    (*m2)[0][2] =   ( (*m1)[0][1] * (*m1)[1][2] -
				      (*m1)[0][2] * (*m1)[1][1] ) * det_1;
		    (*m2)[1][2] = - ( (*m1)[0][0] * (*m1)[1][2] -
				      (*m1)[0][2] * (*m1)[1][0] ) * det_1;
		    (*m2)[2][2] =   ( (*m1)[0][0] * (*m1)[1][1] -
				      (*m1)[0][1] * (*m1)[1][0] ) * det_1;

		    /* Calculate -C inverse(A) */
		    (*m2)[3][0] = - ( (*m1)[3][0] * (*m2)[0][0] +
				      (*m1)[3][1] * (*m2)[1][0] +
				      (*m1)[3][2] * (*m2)[2][0] );
		    (*m2)[3][1] = - ( (*m1)[3][0] * (*m2)[0][1] +
				      (*m1)[3][1] * (*m2)[1][1] +
				      (*m1)[3][2] * (*m2)[2][1] );
		    (*m2)[3][2] = - ( (*m1)[3][0] * (*m2)[0][2] +
				      (*m1)[3][1] * (*m2)[1][2] +
				      (*m1)[3][2] * (*m2)[2][2] );

		    /* Fill in last column */
		    (*m2)[0][3] = (*m2)[1][3] = (*m2)[2][3] = 0.0;
		    (*m2)[3][3] = 1.0;
		}
	    }
#endif

#ifdef XGLI_GENERAL_INVERSE_D4X4
	    /* Transform is 4x4 */
	    else {
		double		*tt1[4];
		Xgl_usgn32	row_perm[4];
		Xgl_sgn32	even_row_xchg;

		/* Copy matrix of source to temp1 */
		XGLI_MATRIX_COPY (temp1, src->matrix, 4*4, double);

		/* Use general LU decomposition and backsubstitution code */
		tt1[0] = temp1[0];
		tt1[1] = temp1[1];
		tt1[2] = temp1[2];
		tt1[3] = temp1[3];

		/* Calculate LU decomposition: Is the matrix singular? */
		if (!xgli_LU_decomposition (tt1, 4, row_perm, &even_row_xchg)) {
		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
	            XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    /* Calculate inverse column by column */
		    double	col[4];
		    Xgl_usgn32	i, j;

		    for (j = 0; j < 4; j++) {
			for (i = 0; i < 4; i++) {
			    col[i] = identity_d4x4[i][j];
			}
			xgli_LU_backsubstitution (tt1, 4, row_perm, col);
			for (i = 0; i < 4; i++) {
			    temp2[i][j] = col[i];
			}
		    }
		}
	    }
#else
	    /* Transform is 4x4 */
	    else {
		Xgl_usgn32	row_perm[4];
		Xgl_sgn32	even_row_xchg;

		/*
		 * Use LU decomposition and backsubstitution code specifically
		 * for floating-point 4x4 matrices.
		 */

		/* Copy matrix of source to temp1 */
		XGLI_MATRIX_COPY (temp1, src->matrix, 4*4, double);

		/* Calculate LU decomposition: Is the matrix singular? */
		if (!luDecompositionD4x4(temp1, row_perm, 
						&even_row_xchg)) {
		    /* Matrix has no inverse */
		    src->flag |= XGLI_TRANS_SINGULAR;
	            XGLI_DI_ERROR(sysState, "di-128", XGL_TRANS, NULL, NULL);
		    return (XglTransform*) NULL;
		}
		else {
		    XGLI_MATRIX_COPY (temp2, identity_d4x4, 4*4, double);
		    luBacksubstitutionD4x4 (temp1, row_perm, temp2);
		}
	    }
#endif
	    /* temp2 now contains the inverse */

	    /* Is source same as destination? */
	    if (src == this) {

		/* Source is same as destination */

		/* Copy matrix of source to inverse of source */
		XGLI_MATRIX_COPY (inverseDouble, matrix, 4*4, double);

		/* Copy temp2 to matrix of source */
		XGLI_MATRIX_COPY (matrix, temp2, 4*4, double);

		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	    else {
		/* Source is different than destination */

		/* Copy matrix of source to inverse of destination */
		XGLI_MATRIX_COPY (inverseDouble, src->matrix, 4*4, double);

		/* Copy temp2 to inverse of source and matrix of destination */
		XGLI_MATRIX_COPY (src->inverseDouble, temp2, 4*4, double);
		XGLI_MATRIX_COPY (matrix, temp2, 4*4, double);

		src->flag |= XGLI_TRANS_INVERSE_VALID;
		flag |= XGLI_TRANS_INVERSE_VALID;
		flag &= ~(XGLI_TRANS_SINGULAR | XGLI_TRANS_EXTERN_MATRIX_VALID |
			  XGLI_TRANS_MATRIX_NORM_VALID);
		memberRecord = src->memberRecord;
		if (flag & XGLI_TRANS_NOTIFY_USERS) {
		    send(msg);
		}
		return (this);
	    }
	}
    }
}
