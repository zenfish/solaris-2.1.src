/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)TransInvUtil.cc 1.9     92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/utils.h"


/*
 *
 * Given a square array "matrix0[0..dimen-1][0..dimen-1]", this
 * function replaces it with the LU decomposition of a row-wise
 * permutation of itself.  The input parameters are "matrix0" and 
 * "dimen".  The array "matrix0" is also an output parameter.  The
 * vector "row_perm[0..dimen-1]" is an output parameter that contains
 * the row permutations resulting from partial pivoting.  The output
 * parameter "even_row_xchg" is 1 when the number of row exchanges 
 * is even, or -1 otherwise.  Assumes data type is always double.  
 * "dimen" must be greater than 1 and no more than XGLI_MATRIX_MAX_DIMEN.
 *
 * Returns TRUE if the matrix is nonsingular, or FALSE otherwise.  
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 40-45.
 *
 */
Xgl_boolean XglTransform::luDecomposition (double**	matrix0, 
					   Xgl_usgn32	dimen, 
					   Xgl_usgn32	row_perm[],
					   Xgl_sgn32*	even_row_xchg)
{
    Xgl_usgn32	i, imax, j, k;
    double	big, sum, temp;
    double	row_scale [XGLI_MATRIX_MAX_DIMEN];

    /* No row exchanges yet */
    *even_row_xchg = 1;

    /* Determine implicit scaling information by looping over rows */
    for (i = 0; i < dimen; i++) {
	big = 0.0;
	for (j = 0; j < dimen; j++) {
	    if ((temp = XGLI_FABS(matrix0[i][j])) > big) {
		big = temp;
	    }
	}

	/* Is the matrix singular */
	if (big == 0.0) {
	    return FALSE;
	}
	row_scale[i] = 1.0 / big;
    }

    /* For all columns, execute Crout's method */
    for (j = 0; j < dimen; j++) {

	/* Determine elements of upper diagonal matrix U */
	for (i = 0; i < j; i++) {
	    sum = matrix0[i][j];
	    for (k = 0; k < i; k++) {
		sum -= matrix0[i][k] * matrix0[k][j];
	    }
	    matrix0[i][j] = sum;
	}

	/* Search for largest pivot element and calculate
	 * intermediate elements of lower diagonal matrix L.
	 */
	big = 0.0;
	for (i = j; i < dimen; i++) {
	    sum = matrix0[i][j];
	    for (k = 0; k < j; k++) {
		sum -= matrix0[i][k] * matrix0[k][j];
	    }
	    matrix0[i][j] = sum;

	    /* Is this the best pivot so far? */
	    if ((temp = row_scale[i] * XGLI_FABS(sum)) >= big) {
		big = temp;
		imax = i;
	    }
	}

	/* Is a row exchange necessary? */
	if (j != imax) {
	    /* Yes: exchange rows */
	    for (k = 0; k < dimen; k++) {
		temp = matrix0[imax][k];
		matrix0[imax][k] = matrix0[j][k];
		matrix0[j][k] = temp;
	    }
	    /* Row exchange parity has changed */
	    *even_row_xchg = -(*even_row_xchg);

	    /* Record change in scale factor */
	    row_scale[imax] = row_scale[j];
	}

	/* Record row permutation */
	row_perm[j] = imax;

	/* Is the matrix singular */
	if (matrix0[j][j] == 0.0) {
	    return FALSE;
	}

	/* Divide elements of lower diagonal matrix L by pivot */
	if (j != (dimen-1)) {
	    temp = 1.0 / (matrix0[j][j]);
	    for (i = j+1; i < dimen; i++) {
		matrix0[i][j] *= temp;
	    }
	}
    }
    return TRUE;

}


/*
 *
 * Solves a set of linear equations.  The input parameters "matrix0",
 * "dimen", and "row_perm" come from luDecompostion and do not change
 * here.  The input vector "col_vector" is the right-hand side of the
 * matrix equation Ax = LUx = b.  The solution vector replaces the
 * right-hand side.
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 44-45.
 *
 */
void XglTransform::luBacksubstitution (double**		matrix0,
				       Xgl_usgn32	dimen,
				       Xgl_usgn32	row_perm[],
				       double		col_vec[])
{
    Xgl_sgn32	i, ii=-1, ip, j;
    double	sum;

    /* Forward substitution */
    for (i = 0; i < dimen; i++) {
	ip = row_perm[i];
	sum = col_vec[ip];
	col_vec[ip] = col_vec[i];
	if (ii >= 0) {
	    for (j = ii; j <= i-1; j++) {
		sum -= matrix0[i][j] * col_vec [j];
	    }
	}
	else if (sum != 0.0) {
	    ii = i;
	}
	col_vec[i] = sum;
    }

    /* Backsubstitution */
    for (i = dimen-1; i >= 0; i--) {
	sum = col_vec[i];
	for (j = i+1; j < dimen; j++) {
	    sum -= matrix0[i][j] * col_vec[j];
	}
	col_vec[i] = sum / matrix0[i][i];
    }
}


#ifndef	XGLI_GENERAL_INVERSE_D4X4

/*
 *
 * Given a 4x4 array "matrix0", this function replaces it with the 
 * LU decomposition of a row-wise permutation of itself.  The input 
 * parameters are "matrix0" and "dimen".  The array "matrix0" is also 
 * an output parameter.  The vector "row_perm[4]" is an output 
 * parameter that contains the row permutations resulting from partial 
 * pivoting.  The output parameter "even_row_xchg" is 1 when the 
 * number of row exchanges is even, or -1 otherwise.  Assumes data 
 * type is always double.
 *
 * This function is similar to luDecomposition, except that it
 * is tuned specifically for 4x4 matrices.
 *
 * Returns TRUE if the matrix is nonsingular, or FALSE otherwise.  
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 40-45.
 *
 */
Xgl_boolean XglTransform::luDecompositionD4x4(Xgli_matrix_d4x4	matrix0, 
				  	      Xgl_usgn32	row_perm[4],
				  	      Xgl_sgn32*	even_row_xchg)
{
    double	row_scale[4];

    /* No row exchanges yet */
    *even_row_xchg = 1;

    /* Determine implicit scaling information by looping over rows */
    {
	register  Xgl_usgn32	i, j;
	register  double	*ptr, *rs;
	register  double	big, temp;

	ptr = (double *) matrix0[0];
	rs = row_scale;

	/* For each row ... */
	i = 4;
	while (i--) {
	    big = 0.0;

	    /* For each column, find the largest element in the row */
	    j = 4;
	    while (j--) {
		temp = *(ptr++);
		temp = XGLI_FABS(temp);
		if (temp > big) {
		    big = temp;
		}
	    }

	    /* Is the matrix singular */
	    if (big == 0.0) {
		return FALSE;
	    }
	    *(rs++) = 1.0 / big;
	}
    }

    {
	register  Xgl_usgn32	j;
	register  double	*mtx;

	mtx = (double *) matrix0[0];

	/* For all columns, execute Crout's method */
	for (j = 0; j < 4; j++) {
	    register  Xgl_usgn32	i, imax, k;
	    register  double		*target, *p1, *p2;
	    register  double		sum, big, temp;

	    /* Determine elements of upper diagonal matrix U */
	    for (i = 0; i < j; i++) {
		target = mtx + (4*i) + j;
		sum = *target;
		k = i;
		p1 = mtx + (4*i);
		p2 = mtx + j;
		while (k--) {
		    sum -= (*p1) * (*p2);
		    p1++;
		    p2 += 4;
		}
		*target = sum;
	    }

	    /* Search for largest pivot element and calculate
	     * intermediate elements of lower diagonal matrix L.
	     */
	    big = 0.0;
	    for (i = j; i < 4; i++) {
		target = mtx + (4*i) + j;
		sum = *target;
		k = j;
		p1 = mtx + (4*i);
		p2 = mtx + j;
		while (k--) {
		    sum -= (*p1) * (*p2);
		    p1++;
		    p2 += 4;
		}
		*target = sum;

		/* Is this the best pivot so far? */
		if ((temp = row_scale[i] * XGLI_FABS(sum)) >= big) {
		    big = temp;
		    imax = i;
		}
	    }

	    /* Is a row exchange necessary? */
	    if (j != imax) {
		/* Yes: exchange rows */
		k = 4;
		p1 = mtx + (4*imax);
		p2 = mtx + (4*j);
		while (k--) {
		    temp = *p1;
		    *(p1++) = *p2;
		    *(p2++) = temp;
		}
		/* Row exchange parity has changed */
		*even_row_xchg = -(*even_row_xchg);

		/* Record change in scale factor */
		row_scale[imax] = row_scale[j];
	    }

	    /* Record row permutation */
	    row_perm[j] = imax;

	    /* Is the matrix singular */
	    if (*(mtx + (4*j) + j) == 0.0) {
		return FALSE;
	    }

	    /* Divide elements of lower diagonal matrix L by pivot */
	    if (j != (4-1)) {
		temp = 1.0 / (*(mtx + (4*j) + j));
		target = mtx + (4*(j+1)) + j;
		i = 3 - j;
		while (i--) {
		    *target *= temp;
		    target += 4;
		}
	    }
	}
    }
    return TRUE;

}


/*
 *
 * Solves a set of linear equations.  The input parameters "matrix1",
 * and "row_perm" come from luDecompostionD4x4 and do not change
 * here.  The parameter "matrix2" is a set of column vectors assembled
 * into a 4x4 matrix of floating-point values.  The procedure takes each
 * column of "matrix2" in turn and treats it as the right-hand side of the
 * matrix equation Ax = LUx = b.  The solution vector replaces the
 * original column of the matrix.
 *
 * If "matrix2" is the identity matrix, the procedure replaces its contents
 * with the inverse of the matrix from which "matrix1" was originally
 * derived.
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 44-45.
 *
 */
void XglTransform::luBacksubstitutionD4x4 (Xgli_matrix_d4x4	matrix1,
					   Xgl_usgn32		row_perm[4],
					   Xgli_matrix_d4x4	matrix2)
{
    register  Xgl_sgn32		i, ii, ip, j, k;
    register  Xgl_usgn32	*rp;
    register  double		*col_vec, *row_vec;

    rp = row_perm;

    /* For each column vector of matrix2 ... */
    for (k = 0; k < 4; k++) {
	col_vec = &(matrix2[0][k]);
	ii = -1;

	/* Forward substitution */
	for (i = 0; i < 4; i++) {
	    register  double  sum;
	    ip = rp[i];
	    sum = col_vec[4*ip];
	    col_vec[4*ip] = col_vec[4*i];
	    if (ii >= 0) {
		row_vec = &(matrix1[i][0]);
		for (j = ii; j <= i-1; j++) {
		    sum -= row_vec[j] * col_vec [4*j];
		}
	    }
	    else if (sum != 0.0) {
		ii = i;
	    }
	    col_vec[4*i] = sum;
	}

	/* Backsubstitution */
	row_vec = &(matrix1[3][0]);
	col_vec[4*3] /= row_vec[3];
	row_vec -= 4;
	col_vec[4*2] = (col_vec[4*2] 
				- row_vec[3] * col_vec[4*3]) / row_vec[2];
	row_vec -= 4;
	col_vec[4*1] = (col_vec[4*1] 
				- row_vec[2] * col_vec[4*2] 
				- row_vec[3] * col_vec[4*3]) / row_vec[1];
	row_vec -= 4;
	col_vec[4*0] = (col_vec[4*0] 
				- row_vec[1] * col_vec[4*1] 
				- row_vec[2] * col_vec[4*2] 
				- row_vec[3] * col_vec[4*3]) / row_vec[0];
    }
}

#endif

#ifndef XGLI_GENERAL_INVERSE_D3X3

/*
 *
 * Given a 3x3 array "matrix0", this function replaces it with the 
 * LU decomposition of a row-wise permutation of itself.  The input 
 * parameters are "matrix0" and "dimen".  The array "matrix0" is also 
 * an output parameter.  The vector "row_perm[3]" is an output 
 * parameter that contains the row permutations resulting from partial 
 * pivoting.  The output parameter "even_row_xchg" is 1 when the 
 * number of row exchanges is even, or -1 otherwise.  Assumes data 
 * type is always double.
 *
 * This function is similar to luDecomposition, except that it
 * is tuned specifically for 3x3 matrices.
 *
 * Returns TRUE if the matrix is nonsingular, or FALSE otherwise.  
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 40-45.
 *
 */
Xgl_boolean XglTransform::luDecompositionD3x3 (Xgli_matrix_d3x3	matrix0, 
					       Xgl_usgn32	row_perm[3],
					       Xgl_sgn32*	even_row_xchg)
{
    double	row_scale[3];

    /* No row exchanges yet */
    *even_row_xchg = 1;

    /* Determine implicit scaling information by looping over rows */
    {
	register  Xgl_usgn32	i, j;
	register  double	*ptr, *rs;
	register  double	big, temp;

	ptr = (double *) matrix0[0];
	rs = row_scale;

	/* For each row ... */
	i = 3;
	while (i--) {
	    big = 0.0;

	    /* For each column, find the largest element in the row */
	    j = 3;
	    while (j--) {
		temp = *(ptr++);
		temp = XGLI_FABS(temp);
		if (temp > big) {
		    big = temp;
		}
	    }

	    /* Is the matrix singular */
	    if (big == 0.0) {
		return FALSE;
	    }
	    *(rs++) = 1.0 / big;
	}
    }

    {
	register  Xgl_usgn32	j;
	register  double	*mtx;

	mtx = (double *) matrix0[0];

	/* For all columns, execute Crout's method */
	for (j = 0; j < 3; j++) {
	    register  Xgl_usgn32	i, imax, k;
	    register  double		*target, *p1, *p2;
	    register  double		sum, big, temp;

	    /* Determine elements of upper diagonal matrix U */
	    for (i = 0; i < j; i++) {
		target = mtx + (3*i) + j;
		sum = *target;
		k = i;
		p1 = mtx + (3*i);
		p2 = mtx + j;
		while (k--) {
		    sum -= (*p1) * (*p2);
		    p1++;
		    p2 += 3;
		}
		*target = sum;
	    }

	    /* Search for largest pivot element and calculate
	     * intermediate elements of lower diagonal matrix L.
	     */
	    big = 0.0;
	    for (i = j; i < 3; i++) {
		target = mtx + (3*i) + j;
		sum = *target;
		k = j;
		p1 = mtx + (3*i);
		p2 = mtx + j;
		while (k--) {
		    sum -= (*p1) * (*p2);
		    p1++;
		    p2 += 3;
		}
		*target = sum;

		/* Is this the best pivot so far? */
		if ((temp = row_scale[i] * XGLI_FABS(sum)) >= big) {
		    big = temp;
		    imax = i;
		}
	    }

	    /* Is a row exchange necessary? */
	    if (j != imax) {
		/* Yes: exchange rows */
		k = 3;
		p1 = mtx + (3*imax);
		p2 = mtx + (3*j);
		while (k--) {
		    temp = *p1;
		    *(p1++) = *p2;
		    *(p2++) = temp;
		}
		/* Row exchange parity has changed */
		*even_row_xchg = -(*even_row_xchg);

		/* Record change in scale factor */
		row_scale[imax] = row_scale[j];
	    }

	    /* Record row permutation */
	    row_perm[j] = imax;

	    /* Is the matrix singular */
	    if (*(mtx + (3*j) + j) == 0.0) {
		return FALSE;
	    }

	    /* Divide elements of lower diagonal matrix L by pivot */
	    if (j != (3-1)) {
		temp = 1.0 / (*(mtx + (3*j) + j));
		target = mtx + (3*(j+1)) +j;
		i = 2 - j;
		while (i--) {
		    *target *= temp;
		    target += 3;
		}
	    }
	}
    }
    return TRUE;

}


/*
 *
 * Solves a set of linear equations.  The input parameters "matrix1",
 * and "row_perm" come from luDecompostionD3x3 and do not change
 * here.  The parameter "matrix2" is a set of column vectors assembled
 * into a 3x3 matrix of floating-point values.  The procedure takes each
 * column of "matrix2" in turn and treats it as the right-hand side of the
 * matrix equation Ax = LUx = b.  The solution vector replaces the
 * original column of the matrix.
 *
 * If "matrix2" is the identity matrix, the procedure replaces its contents
 * with the inverse of the matrix from which "matrix1" was originally
 * derived.
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 44-45.
 *
 */
void XglTransform::luBacksubstitutionD3x3 (Xgli_matrix_d3x3	matrix1,
					   Xgl_usgn32		row_perm[3],
					   Xgli_matrix_d3x3	matrix2)
{
    register  Xgl_sgn32		i, ii, ip, j, k;
    register  Xgl_usgn32	*rp;
    register  double		*col_vec, *row_vec;

    rp = row_perm;

    /* For each column vector of matrix2 ... */
    for (k = 0; k < 3; k++) {
	col_vec = &(matrix2[0][k]);
	ii = -1;

	/* Forward substitution */
	for (i = 0; i < 3; i++) {
	    register  double  sum;
	    ip = rp[i];
	    sum = col_vec[3*ip];
	    col_vec[3*ip] = col_vec[3*i];
	    if (ii >= 0) {
		row_vec = &(matrix1[i][0]);
		for (j = ii; j <= i-1; j++) {
		    sum -= row_vec[j] * col_vec [3*j];
		}
	    }
	    else if (sum != 0.0) {
		ii = i;
	    }
	    col_vec[3*i] = sum;
	}

	/* Backsubstitution */
	row_vec = &(matrix1[2][0]);
	col_vec[3*2] /= row_vec[2];
	row_vec -= 3;
	col_vec[3*1] = (col_vec[3*1] 
				- row_vec[2] * col_vec[3*2]) / row_vec[1];
	row_vec -= 3;
	col_vec[3*0] = (col_vec[3*0] 
				- row_vec[1] * col_vec[3*1] 
				- row_vec[2] * col_vec[3*2]) / row_vec[0];
    }
}

#endif

#ifdef	XGLI_SPECIAL_INVERSE_D3X3

#define	ARRAY_DIM	4
#define	MATRIX_DIM	3

#define	COMPARE_ROW_ELEMENTS						\
    temp = *(ptr++);							\
    temp = XGLI_FABS(temp);						\
    if (temp > big) {							\
	big = temp;							\
    }

#define	FIND_MAX_ROW_ELEMENT						\
    big = 0.0;								\
    COMPARE_ROW_ELEMENTS						\
    COMPARE_ROW_ELEMENTS						\
    COMPARE_ROW_ELEMENTS						\
    ptr++;								\
    if (big == 0.0) {							\
	return FALSE;							\
    }									\
    *(rs++) = 1.0 / big;

#define	EXCHANGE_ELEMENTS						\
    temp = *p1;								\
    *(p1++) = *p2;							\
    *(p2++) = temp;

#define	EXCHANGE_ROWS(COL)						\
    if ((COL) != imax) {						\
	p1 = mtx + (ARRAY_DIM * imax);					\
	p2 = mtx + (4 * (COL));						\
	EXCHANGE_ELEMENTS						\
	EXCHANGE_ELEMENTS						\
	EXCHANGE_ELEMENTS						\
	*even_row_xchg = -(*even_row_xchg);				\
	row_scale[imax] = row_scale[(COL)];				\
    }									\
    row_perm[(COL)] = imax;						\
    if (*(mtx + (ARRAY_DIM * (COL)) + (COL)) == 0.0) {			\
	return FALSE;							\
    }


#define	DIVIDE_BY_PIVOT							\
    *target /= temp;							\
    target += ARRAY_DIM;

#define	FIND_LARGEST_PIVOT_COLUMN_0(ROW)				\
    target = mtx + ARRAY_DIM * (ROW) + 0;				\
    sum = *target;							\
    if ((temp = row_scale[(ROW)] * XGLI_FABS(sum)) >= big) {		\
	big = temp;							\
	imax = (ROW);							\
    }

#define	FIND_LARGEST_PIVOT_COLUMN_1(ROW)				\
    target = mtx + (ARRAY_DIM * (ROW)) + 1;				\
    sum = *target;							\
    p1 = mtx + (ARRAY_DIM * (ROW));					\
    p2 = mtx + 1;							\
    sum -= (*p1) * (*p2);						\
    *target = sum;							\
    if ((temp = row_scale[(ROW)] * XGLI_FABS(sum)) >= big) {		\
	big = temp;							\
	imax = (ROW);							\
    }

#define	FIND_LARGEST_PIVOT_COLUMN_2(ROW)				\
    target = mtx + (ARRAY_DIM * (ROW)) + 2;				\
    sum = *target;							\
    p1 = mtx + (ARRAY_DIM * (ROW));					\
    p2 = mtx + 2;							\
    sum -= (*p1) * (*p2);						\
    p1++;								\
    p2 += ARRAY_DIM;							\
    sum -= (*p1) * (*p2);						\
    *target = sum;							\
    if ((temp = row_scale[(ROW)] * XGLI_FABS(sum)) >= big) {		\
	big = temp;							\
	imax = (ROW);							\
    }

/*
 *
 * Given a 4x4 array "matrix0", this function replaces the upper-left
 * 3x3 submatrix with the LU decomposition of a row-wise permutation 
 * of itself.  The input parameters are "matrix0" and "dimen".  The array 
 * "matrix0" is also an output parameter.  The vector "row_perm[4]" is 
 * an output parameter that contains the row permutations resulting 
 * from partial pivoting.  The output parameter "even_row_xchg" is 1 
 * when the number of row exchanges is even, or -1 otherwise.  Assumes 
 * data type is always double.
 *
 * This function is similar to luDecomposition, except that it
 * is tuned specifically for 3x3 matrices.
 *
 * Returns TRUE if the matrix is nonsingular, or FALSE otherwise.  
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 40-45.
 *
 */
Xgl_boolean
XglTransform::luDecompositionSpecD3x3 (Xgli_matrix_d4x4	matrix0,
				       Xgl_usgn32	row_perm[4],
				       Xgl_sgn32*	even_row_xchg)
{
    double	row_scale[4];

    /* No row exchanges yet */
    *even_row_xchg = 1;

    /* Determine implicit scaling information by looping over rows */
    {
	register  double	*ptr, *rs;
	register  double	big, temp;

	ptr = (double *) matrix0;
	rs = row_scale;

	FIND_MAX_ROW_ELEMENT
	FIND_MAX_ROW_ELEMENT
	FIND_MAX_ROW_ELEMENT
    }

    /* Execute Crout's method */
    {
	register  double	*mtx;
	register  Xgl_usgn32	imax;
	register  double	*target, *p1, *p2;
	register  double	sum, big, temp;

	mtx = (double *) matrix0;

	/* j = 0 */

	/* No changes needed to upper diagonal matrix U in column 0 */

	/* Calculate intermediate elements of lower diagonal matrix L
	 * in column 0.
	 */
	big = 0.0;
	FIND_LARGEST_PIVOT_COLUMN_0(0)
	FIND_LARGEST_PIVOT_COLUMN_0(1)
	FIND_LARGEST_PIVOT_COLUMN_0(2)

	/* Exchange rows if row 0 does not contain larges pivot */
	EXCHANGE_ROWS(0)

	/* Divided rows 1 and 2 by pivot */
	temp = (*(mtx + (ARRAY_DIM * 0) + 0));
	target = mtx + (ARRAY_DIM * (0+1)) + 0;
	DIVIDE_BY_PIVOT
	DIVIDE_BY_PIVOT

	/* j = 1 */

	/* No changes needed to upper diagonal matrix U in column 1 */

	/* Calculate intermediate elements of lower diagonal matrix L
	 * in column 1.
	 */
	big = 0.0;
	FIND_LARGEST_PIVOT_COLUMN_1(1)
	FIND_LARGEST_PIVOT_COLUMN_1(2)

	/* Exchange rows if row 1 does not contain larges pivot */
	EXCHANGE_ROWS(1)

	/* Divided row 2 by pivot */
	temp = (*(mtx + (ARRAY_DIM * 1) + 1));
	target = mtx + (ARRAY_DIM * (1+1)) + 1;
	DIVIDE_BY_PIVOT

	/* j = 2 */

	/* Calculate upper diagonal matrix U in column 2 */
	target = mtx + (ARRAY_DIM * 1) + 2;
	sum = *target;
	p1 = mtx + (ARRAY_DIM * 1);
	p2 = mtx + 2;
	sum -= (*p1) * (*p2);
	*target = sum;

	/* Calculate intermediate elements of lower diagonal matrix L
	 * in column 2.
	 */
	big = 0.0;
	FIND_LARGEST_PIVOT_COLUMN_2(2)

	/* Row 2 needs no exchange, but still need to record this fact */
	EXCHANGE_ROWS(2)

	/* No rows below row 2 so no need to divide by pivot */
    }
    return TRUE;

}


/*
 *
 * Solves a set of linear equations.  The input parameters "matrix1",
 * and "row_perm" come from luDecompostionSpecD3x3 and do not change
 * here.  The parameter "matrix2" is a set of column vectors assembled
 * into a 4x4 array of floating-point values.  The procedure takes each
 * column of "matrix2" in turn and treats it as the right-hand side of the
 * matrix equation Ax = LUx = b.  The solution vector replaces the
 * original column of the matrix.
 *
 * If "matrix2" is the identity matrix, the procedure replaces its contents
 * with the inverse of the matrix from which "matrix1" was originally
 * derived.
 *
 * Reference: Press, Flannery, Teukolsky, Vetterling, 
 *	      _Numerical_Recipes_in_C_, Cambridge University Press, 
 *	      1988, pp 44-45.
 *
 */
void luBacksubstitutionSpecD3x3 (Xgli_matrix_d4x4	matrix1,
				 Xgl_usgn32		row_perm[4],
				 Xgli_matrix_d4x4	matrix2)
{
    register  Xgl_sgn32		i, ii, ip, j, k;
    register  Xgl_usgn32	*rp;
    register  double		*col_vec, *row_vec;

    rp = row_perm;

    /* For each column vector of matrix2 ... */
    for (k = 0; k < 3; k++) {
	col_vec = &(matrix2[0][k]);
	ii = -1;

	/* Forward substitution */
	for (i = 0; i < 3; i++) {
	    register  double  sum;
	    ip = rp[i];
	    sum = col_vec[4*ip];
	    col_vec[4*ip] = col_vec[4*i];
	    if (ii >= 0) {
		row_vec = &(matrix1[i][0]);
		for (j = ii; j <= i-1; j++) {
		    sum -= row_vec[j] * col_vec [4*j];
		}
	    }
	    else if (sum != 0.0) {
		ii = i;
	    }
	    col_vec[4*i] = sum;
	}

	/* Backsubstitution */
	row_vec = &(matrix1[2][0]);
	col_vec[4*2] /= row_vec[2];
	row_vec -= 4;
	col_vec[4*1] = (col_vec[4*1] 
				- row_vec[2] * col_vec[4*2]) / row_vec[1];
	row_vec -= 4;
	col_vec[4*0] = (col_vec[4*0] 
				- row_vec[1] * col_vec[4*1] 
				- row_vec[2] * col_vec[4*2]) / row_vec[0];
    }
}

#endif
