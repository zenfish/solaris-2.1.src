#ident "@(#)transform.c	24.10 92/01/27 LIBCSCRIPT SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * CScript transform operators
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cs_context.h>
#include <cscript/cs_transform.h>
#include <math.h>
#include "cv_common.h"

/* --- Initialized data --- */

TRANSFORM cv_ScratchFloatTransform;
TRANSFORM cv_ScratchFloatTransform1;
TRANSFORM cv_ScratchFloatTransform2;
POINT_B2D frscratchpoint;
POINT_F2D flscratchpoint;

/****
 *
 * Write_3x2_Transform(trans, matarr, type)
 * Set transformation matrix from array.
 * matarr is 3x2;  this should someday be in the shapes library
 *
 * returns: transform object
 *
 ****/
void
Write_3x2_Transform(trans, matrix)
    register TRANSFORM trans;
    RMATRIX  matrix;
{

    MTX_FLT transdata;
    float *data = &transdata[0][0];

    (*data++) = matrix[0][0];
    (*data++) = matrix[0][1];
    (*data++) = 0;
    (*data++) = 0;

    (*data++) = matrix[1][0];
    (*data++) = matrix[1][1];
    (*data++) = 0;
    (*data++) = 0;

    (*data++) = 0;
    (*data++) = 0;
    (*data++) = 1.0;
    (*data++) = 0;

    (*data++) = matrix[2][0];
    (*data++) = matrix[2][1];
    (*data++) = 0;
    (*data) = 1.0;
    Write_Transform(trans, transdata, TRANS_FLT|TRANS_2D);
}

int
cv_equaltrans(trans1, trans2, xTrans, yTrans)
    TRANSFORM trans1, trans2;
    int * xTrans, * yTrans;
{
    MTX_FLT *data1 = (MTX_FLT *) trans1->trans_data;
    MTX_FLT *data2 = (MTX_FLT *) trans2->trans_data;
    int i, j, equal;

    equal = 1;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
	    if ((*data1)[i][j] != (*data2)[i][j] && 
		!(i == 3 && (j == 0 || j == 1)))
                return 0;
    *xTrans = irint((*data2)[3][0] - (*data1)[3][0]);
    *yTrans = irint((*data2)[3][1] - (*data1)[3][1]);
    return equal;
}

Read_3x2_Transform(trans, matrix)
  register RMATRIX matrix;
  register TRANSFORM trans;

{
    MTX_FLT *data = (MTX_FLT *) trans->trans_data;

    matrix[0][0] = (*data)[0][0];
    matrix[0][1] = (*data)[0][1];
    matrix[1][0] = (*data)[1][0];
    matrix[1][1] = (*data)[1][1];
    matrix[2][0] = (*data)[3][0];
    matrix[2][1] = (*data)[3][1];    
}


/*
 * cv_defaultmatrix (cv)
 *
 *   Takes pointer to an orphan canvas, because the transform information is
 *   contained there.  Since a rooted canvas imbeds an orphan canvas, this 
 *   works for all canvases.  Returns the default matrix of the canvas.
 *
 *   Return value is a pointer to a static array of fracts.
 */

RMATRIX *
cv_defaultmatrix (cv)
  register OCANVAS cv;
{
    static RMATRIX result;

    xnewscopy((char*) result, (char*) canvas_get_transform(cv), sizeof(RMATRIX));

    return (RMATRIX *) result;
}


/* Set default matrix for a canvas. */
void
cs_setdefaultmatrix(cv, matrix)
  REF 	cv;
  RMATRIX matrix;
{
    xnewscopy((char*) canvas_get_transform(ocanvas_of(cv)),
		  (char*) matrix, sizeof(RMATRIX));
}

/* premultiply the ctm by matrix. */
void
cs_concat (gc, matrix)
  REF 	gc;
  RMATRIX   matrix;
{
    register TRANSFORM ctm = gc_get_transform((GRAPHICS_CONTEXT)(entity_addr(gc)));
    Write_3x2_Transform(cv_ScratchFloatTransform, matrix);
    Mul_Transform (ctm, cv_ScratchFloatTransform, ctm);
}

/* product = m1 * m2 */

void
cs_concatmatrix (product, m1, m2)
  RMATRIX 	product;
  RMATRIX 	m1;
  RMATRIX 	m2;
{   
    Write_3x2_Transform(cv_ScratchFloatTransform1, m1);
    Write_3x2_Transform(cv_ScratchFloatTransform2, m2);
    Mul_Transform (cv_ScratchFloatTransform, 
	cv_ScratchFloatTransform1, cv_ScratchFloatTransform2);
    Read_3x2_Transform(cv_ScratchFloatTransform, product);
}

int
cs_invertmatrix (matrix, inverse)
  RMATRIX 	matrix;
  RMATRIX 	inverse;
{

    Write_3x2_Transform(cv_ScratchFloatTransform1, matrix);
    if (Invert_Transform (cv_ScratchFloatTransform, cv_ScratchFloatTransform1)){
	Read_3x2_Transform(cv_ScratchFloatTransform, inverse);
	return 1;
    } else
	return 0;
}

int
cv_itransform(transform, X, Y, xt, yt) 
  TRANSFORM transform;
  float     X, Y, *xt, *yt;
{ 
      Point_F2D (&flscratchpoint, (double)(X), (double)(Y));
      if( InversePoint_Transform (transform, &flscratchpoint) ) {
              /* Inversion Successful */
              *(xt) = flscratchpoint.x;
              *(yt) = flscratchpoint.y;
              return(1);
      }
      else {  /* Inversion Unsuccessful */
              return(0);
      }
}

int
cs_mitransform(matrix, x, y, xt, yt)
  RMATRIX matrix;
  float   x, y, *xt, *yt;
{
        Write_3x2_Transform( cv_ScratchFloatTransform, (matrix));
        return( cv_itransform(cv_ScratchFloatTransform, (x), (y), (xt), (yt)));
}


/*
 * Define some operations on simple fract matrices.
 */

void
cv_mtranslate(matrix, dx, dy)
    RMATRIX matrix;
    double dx, dy;
{
    /* There are a number of cases simple enough to handle without */
    /* converting the matrix to a transform object. */

    if (matrix[0][1] == 0 && matrix[1][0] == 0)
	if (matrix[0][0] == 1.0)
	    if (matrix[1][1] == 1.0) {
				/* unit case */
		matrix[2][0] += dx;
		matrix[2][1] += dy;
		return;
	    }
	    else if (matrix[1][1] == -1.0) {
				/* negative case */
		matrix[2][0] += dx;
		matrix[2][1] -= dy;
		return;
	    }
    
    /* Punt and call Shapes. */
    Write_3x2_Transform(cv_ScratchFloatTransform, matrix);
    cv_translate(cv_ScratchFloatTransform, dx, dy);
    Read_3x2_Transform(cv_ScratchFloatTransform, matrix);
}

/*
 * This code runs once as part of X11/NeWS initialization.
 */

void
initialize_5_transform ()
{
    /* Create one fract transform and three float transforms. */

    cv_ScratchFloatTransform = Create_Transform (TRANS_GENERIC, 0);
    errorif (cv_ScratchFloatTransform == NULL);
    cv_ScratchFloatTransform1 = Create_Transform (TRANS_GENERIC, 0);
    errorif (cv_ScratchFloatTransform1 == NULL);
    cv_ScratchFloatTransform2 = Create_Transform (TRANS_GENERIC, 0);
    errorif (cv_ScratchFloatTransform2 == NULL);
}
