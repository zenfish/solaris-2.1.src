#ident "@(#)transform.c	23.17 91/11/14 LIBSHAPES_DI SMI"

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
 * 2D transform code.
 */

#include <math.h>
#include <varargs.h>
#include "di/shapes.h"
#include "sh_fract.h"
#include "sh_point.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "di/trans.h"
#include "di/sh_SCR.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"

extern TRANSFORM sh_trans_temp;

Unsgn8	sh_trans_dbg;

/*
 * Matrices used by Scale, PreScale, Translate, PreTranslate,
 * Rotate and PreRotate
 */

static	MTX_FLT	sh_identity_matrix = {
	1.0,	0.0,	0.0,	0.0,
	0.0,	1.0,	0.0,	0.0,
	0.0,	0.0,	1.0,	0.0,
	0.0,	0.0,	0.0,	1.0 };

static	MTX_FLT	rot_flt = {
	0.0,	0.0,	0.0,	0.0,
	0.0,	0.0,	0.0,	0.0,
	0.0,	0.0,	0.0,	0.0,
	0.0,	0.0,	0.0,	1.0 };

/****
 *
 * Create_Transform(type, root)
 * Creates, initializes and references a TRANSFORM object.
 *
 * Temp_Transform(type, root)
 * Creates and initializes a TRANSFORM object.
 *
 * returns:
 *   TRANSFORM object ID or NULL on error.
 *
 * notes:
 * The implementation of a TRANSFORM object depends on the RASTER
 * it is associated with. After creating the TRANSFORM, we change
 * the OBJ_CLASS_TYPE field of the TRANSFORM to be the same as it's
 * root raster. If that raster does not use the generic TRANSFORM
 * implementation (the one in this module), a non-generic TRANSFORM
 * initialization routine will be invoked by Init_Obj.
 *
 ****/
TRANSFORM
sh_Create_Transform(type, root)
	TRANS_type type;
	RASTER	root;
{
FAST    TRANSFORM trans;

        if (!(trans = (TRANSFORM) New_Obj(CLASS_TRANS, 0)))
	   return (NULL);	/* OOM OK */
	if (root)
	   Set_Obj(trans, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	if (trans = (TRANSFORM) Init_Obj(trans, type, root))
	   Use_Obj(trans);
	return (trans); /* OOM OK - Returns NULL from Init... */
}

/****
 *
 * Init_Obj(ctx, type, raster)
 * Generic TRANSFORM initialization routine.
 *
 * returns:
 *   TRANSFORM object handle (successful initialization)
 *   NULL (unsuccessful initialization, TRANSFORM object freed)
 *
 ****/
static TRANSFORM
init_transform(trans, type, root)
/*    --needs--			 */
FAST	TRANSFORM trans;
	TRANS_type type;
	OBJID	root;
{
extern	void	sh_val_nop();

	assert(Get_Obj(trans, OBJ_BASE) == CLASS_TRANS);
	trans->trans_ctx = NULL;
	trans->trans_select = 0;
	trans->trans_mode = 0;
	trans->trans_val_func = sh_val_nop;
	trans->TRANS_TYPE = TRANS_GENERIC;
	if (root)
	   trans->trans_screen = ((RASTER)root)->ras_screen;
	else
	   trans->trans_screen = NULL;
	return (Identity_Transform(trans));
}


/****
 *
 * Identity_Transform(trans)
 * Load the identity matrix into TRANSFORM trans.
 * The type of the TRANSFORM (BIN|FLT) is used to
 * determine the type of the identity that is set in trans.
 *
 * returns:
 *   the identity transform
 *
 ****/
static TRANSFORM
identity_transform(trans)
/*    --needs--			 */
FAST	TRANSFORM trans;
{
/*    --uses--			 */
FAST    MTX_FLT *m = (MTX_FLT *) trans->trans_data;
FAST    TRANS_type t;

#ifdef	DEBUG
	if (sh_trans_dbg) eprintf("Identity_Transform(0x%x)\n", trans);
#endif

        t = Get_Transform(trans, TRANS_TYPE);
	if (t & TRANS_IDENTITY) return (trans);
        Write_Transform(trans, sh_identity_matrix, (t & ~TRANS_ALL) | TRANS_IDENTITY);
	return (trans);
}

/****
 *
 * Get_Transform(trans, attr)
 * Get transform attribute.
 *
 ****/
static int
get_transform(trans, attr) { }

/****
 *
 * Set_Transform(trans, attr, val)
 * Set transform attribute.
 *
 ****/
static void
set_transform(trans, attr, val) {}

/****
 *
 * Scale_Transform(trans, p)
 * Computes a scaling matrix and pre-concatenates it onto trans.
 * The X, Y, Z scale factors are contained in the POINT P.
 * The type of POINT p (BIN|FLT) is used to determine
 * the type of trans.
 *
 * returns:
 *   destination matrix
 *
 ****/
static TRANSFORM
scale_transform(trans, p)
/*    --needs--			 */
FAST	TRANSFORM trans;
FAST	POINT	*p;		/* INP -> scale factors */
{
/*    --uses--			 */
FAST	float x, y;
MTX_FLT *m = (MTX_FLT *) trans->trans_data;

#ifdef	DEBUG
	if (sh_trans_dbg) eprintf("Scale_Transform(0x%x)\n", trans);
#endif

	switch (Point_Type(p))
	  {
	   case PT_BIN2D:
		x = floatfr(p->b.x);
		y = floatfr(p->b.y);
		break;
	   case PT_FLT2D:
		x = p->f.x;
		y = p->f.y;
		break;
	   default:
		Error_Internal(SH_PNT_TYPE, "Scale_Transform: Illegal point type.");
		return (NULL);
	  }

	Update(trans);
	if (trans->TRANS_TYPE & TRANS_IDENTITY) {
		(*m)[0][0] = x; (*m)[1][1] = y;
		trans->TRANS_TYPE = TRANS_SCALE | TRANS_GENERIC;
		trans->trans_flags &= ~TRANS_FLAG_IVAL;
	} else {
		trans->TRANS_TYPE |= TRANS_SCALE;
		(*m)[0][0] *= x; (*m)[0][1] *= x;
		(*m)[1][0] *= y; (*m)[1][1] *= y;
	}
	NEW_KEY(trans);
	return (trans);
}

/****
 *
 * Translate_Transform(trans, p)
 * Computes a translation matrix and pre-concatenates it onto trans.
 * The X, Y, Z translation factors are contained in the POINT P.
 * The type of POINT p (BIN|FLT) is used to determine
 * the type of trans.
 *
 * returns:
 *   destination matrix
 *
 ****/
static TRANSFORM
translate_transform(trans, p)
/*    --needs--			 */
FAST	TRANSFORM trans;
FAST	POINT	*p;		/* INP -> translation factors */
{
/*    --uses--			 */
FAST	float x, y;
MTX_FLT *m = (MTX_FLT *) trans->trans_data;

#ifdef	DEBUG
	if (sh_trans_dbg) eprintf("Translate_Transform(0x%x)\n", trans);
#endif

	switch (Point_Type(p))
	  {
	   case PT_BIN2D:
		x = floatfr(p->b.x);
		y = floatfr(p->b.y);
		break;
	   case PT_FLT2D:
		x = p->f.x;
		y = p->f.y;
		break;
	   default:
		Error_Internal(SH_PNT_TYPE, "Scale_Transform: Illegal point type.");
		return (NULL);
	  }

	Update(trans);
	if (trans->TRANS_TYPE & TRANS_IDENTITY ||
	    trans->TRANS_TYPE == (TRANS_TRANSLATE | TRANS_GENERIC)) {
		(*m)[3][0] += x; (*m)[3][1] += y;
		trans->TRANS_TYPE = TRANS_TRANSLATE | TRANS_GENERIC;
		trans->trans_flags &= ~TRANS_FLAG_IVAL;
	} else {
		trans->TRANS_TYPE |= TRANS_TRANSLATE;
		(*m)[3][0] += (*m)[0][0] *x + (*m)[1][0] * y;
		(*m)[3][1] += (*m)[0][1] *x + (*m)[1][1] * y;
	}
	NEW_KEY(trans);
	return (trans);
}

/****
 *
 * Rotate_Transform(trans, axis, angle)
 * Computes a Z axis rotation matrix and pre-concatenates
 * it onto trans. The type of trans (BIN|FLT) stays the same.
 *
 * AXIS argument options:
 *	TRANS_AXIS_X, TRANS_AXIS_Y, TRANS_AXIS_Z selects which axis
 *	TRANS_ANGLE_DEGREES angle is in degrees, default is radians
 *	TRANS_ANGLE_FRACT angle is fract, default is float
 *
 * returns:
 *   destination matrix
 *
 ****/
static TRANSFORM
rotate_transform(va_alist)
/*    --needs--			 */
	va_dcl
{
/*    --uses--			 */
FAST	TRANSFORM trans;
FAST	va_list	ap;
FAST	TRANS_type t;
	TRANS_axis axis;
	FAST	double	a, sina, cosa;
	FAST MTX_FLT *m;

#ifdef	DEBUG
	if (sh_trans_dbg) eprintf("Rotate_Transform(0x%x)\n", trans);
#endif
	va_start(ap);
	trans = va_arg(ap, TRANSFORM);
	axis = va_arg(ap, int);



	a = (axis & TRANS_ANGLE_FRACT) ?
		floatfr(va_arg(ap, fract)) : va_arg(ap, double);
	if (axis & TRANS_ANGLE_DEGREES)
	      a *= M_PI / 180.;
	sina = sin(a); cosa = cos(a);
	if (trans->TRANS_TYPE & TRANS_IDENTITY)
	     {
	      m = (MTX_FLT *) trans->trans_data;
	      Update(trans);
	}
	else m = (MTX_FLT *) rot_flt;
	switch (axis & (TRANS_AXIS_X | TRANS_AXIS_Y | TRANS_AXIS_Z))
	{
	      case TRANS_AXIS_Z:
	      (*m)[0][0] = cosa;
	      (*m)[0][1] = sina;
	      (*m)[0][2] = 0;
	      (*m)[1][0] = -sina;
	      (*m)[1][1] = cosa;
	      (*m)[1][2] = 0;
	      (*m)[2][0] = 0;
	      (*m)[2][1] = 0;
	      (*m)[2][2] = 1.0;
	      break;

	      default:
	      Error_Internal(SH_TRANS_AXIS,
	   	"Rotate_Transform: Illegal rotation axis.");
	      return (NULL);
	     }
	   t = TRANS_ROTATE | TRANS_GENERIC;
	   if (trans->TRANS_TYPE & TRANS_IDENTITY)
	     {
	      trans->TRANS_TYPE = t;
	      trans->trans_flags = 0;
	     }
	   else
	     {
	      COPY_MTX(rot_flt, sh_trans_temp->trans_data);
	      sh_trans_temp->TRANS_TYPE = t;
	      sh_trans_temp->trans_flags = 0;
              Mul_Transform(trans, sh_trans_temp, trans);
	}
	va_end(ap);
	return (trans);
}

/****
 *
 * Copy_Transform(ms, md)
 * Copy transform data from MS to MD
 *
 * returns: MD
 *
 ****/
static TRANSFORM
copy_transform(ms, md)
/*    --needs--			 */
FAST	TRANSFORM md, ms;		/* transform objects */
{
extern	void	sh_val_nop();
#ifdef	DEBUG
	if (sh_trans_dbg)
	   eprintf("Copy_Transform(src = 0x%x, dst = 0x%x)\n", ms, md);
#endif
	if (ms == md) return (md);
	if (!md)
	  {
	   if (md = (TRANSFORM) New_Obj(CLASS_TRANS, 0))
	     {
	      md->trans_mode = 0;
	      md->trans_select = 0;
	      md->trans_val_func = sh_val_nop;
	     }
	   else return (NULL);	/* OOM OK */
	  }
	   else
	  {
	   assert(Get_Obj(md, OBJ_BASE) == CLASS_TRANS);
	   Update(md);
	   NEW_KEY(md);
	  }
	md->TRANS_TYPE = ms->TRANS_TYPE;
	md->trans_flags = ms->trans_flags;
	COPY_MTX_FLT(ms->trans_data, md->trans_data);
#ifdef	DEBUG
	if (sh_trans_dbg)
	  {
	   eprintf("Copy_Transform:\n");
	   Print_Transform(ms);
	  }
#endif
	return (md);
}

/****
 *
 * Destroy_Transform(trans)
 * Destroys the given transform object.
 * (Transform does not have any allocated data so do nothing.)
 *
 ****/
static void
destroy_transform(trans) { }

/****
 *
 * Write_Transform(trans, matarr, type)
 * Set transformation matrix from array.
 *
 * returns: transform object
 *
 ****/
static TRANSFORM
write_transform(trans, matarr, type)
/*    --needs--			 */
FAST	TRANSFORM trans;	/* transform object */
	MTX_FLT	matarr;
FAST	TRANS_type type;
{
	Update(trans);
	assert(matarr);
	NEW_KEY(trans);

	trans->TRANS_TYPE = type | TRANS_ALL;
	trans->trans_flags &= ~TRANS_FLAG_IVAL;
	COPY_MTX(matarr, trans->trans_data);
#ifdef	DEBUG
	if (sh_trans_dbg)
	  {
	   eprintf("Write_Transform:\n");
	   Print_Transform(trans);
	  }
#endif
}

/****
 *
 * Read_Transform(trans, matarr, type)
 * Read transformation matrix from array. The type argument specifies
 * what type the resulting data should have.
 *
 * returns: (TRANS_type) type of original transform
 *
 ****/
static int
read_transform(trans, matarr, type)
/*    --needs--			 */
FAST	TRANSFORM trans;	/* transform object */
	MTX_FLT	matarr;
	TRANS_type type;
{
	assert(matarr);
	COPY_MTX_FLT(trans->trans_data, matarr);

#ifdef	DEBUG
	if (sh_trans_dbg)
	  {
	   eprintf("Read_Transform:\n");
	   Print_Transform(trans);
	  }
#endif
	return (trans->TRANS_TYPE);
}

#ifdef	DEBUG
/****
 *
 * Print_Transform(trans)
 * Prints the transform object data.
 *
 ****/
static void
print_transform(trans)
/*    --needs--			 */
FAST	TRANSFORM trans;		/* transform object */
{
/*    --uses--			 */
FAST	float	*mptr;		/* -> matrix entry */
FAST	Unsgn8	i;

/*
 * Give a description of the trans->TRANS_TYPE
 */
    	assert( (trans->TRANS_TYPE & TRANS_FLT) != NULL);
	printf("float");
	if (trans->TRANS_TYPE & TRANS_IDENTITY) printf(", identity");
	if (trans->TRANS_TYPE & TRANS_TRANSLATE) printf(", translated");
	if (trans->TRANS_TYPE & TRANS_SCALE) printf(", scaled");
	if (trans->TRANS_TYPE & TRANS_ROTATE) printf(", rotated");
	printf("\n");

	mptr = &(trans->trans_data[0][0]);
	i = 0;
	while (++i <= 4) {
	   eprintf("\t%f\t%f\t%f\t%f\n", mptr[0], mptr[1], mptr[2], mptr[3]);
	   mptr += 4;
	}
}

#else	/* DEBUG */
static void print_transform() {}
#endif	/* DEBUG */

/****
 *
 * Transpose_Transform(tdst, tsrc)
 * Transpose the row and columns of TRANSFORM tsrc and store in tdst.
 * The transposition is done in place with the minimum amount of
 * work. The transpose of an identity or scale matrix is itself.
 *
 ****/
static TRANSFORM
transpose_transform(tdst, tsrc)
/*    --needs--			 */
	TRANSFORM tsrc, tdst;
{
#ifdef	DEBUG
	if (sh_trans_dbg)
	   eprintf("Transpose_Transform(0x%x, src = 0x%x)\n", tdst, tsrc);
#endif
	assert(Get_Obj(tsrc, OBJ_BASE) == CLASS_TRANS);

	if (tsrc->TRANS_TYPE & TRANS_IDENTITY || 
	    tsrc->TRANS_TYPE == (TRANS_SCALE | TRANS_GENERIC))
	   return (Copy_Transform(tsrc, tdst));	/* OOM OK - Ret NULL fr Cpy */
	if (tsrc->TRANS_TYPE & TRANS_TRANSLATE) {
	  Error_Internal(SH_TRANS_TRANSPOSE,
		"Transpose_Transform: Cannot compute transpose.");
	} else 	{
	    FAST int j , k;
	    NEW_KEY(tdst);
	    for (j=0; j<4; j++)
		for (k=0; k<4; k++)
		    tdst->trans_data[j][k] = tsrc->trans_data[k][j];
	}
	return (tdst);
}

/****
 *
 * Invert_Transform(tdst, tsrc)
 * Invert TRANSFORM tsrc and store the result in tdst.
 *
 * returns:
 *   tdst or NULL if inversion is not possible
 *
 * notes:
 * If TRANS_FLAG_IVAL is set, the inverse has already been computed
 * and we just copy it into the new matrix. For a rotation matrix,
 * the inverse is just the transpose of the matrix.
 *
 ****/
static TRANSFORM
invert_transform(tdst, tsrc)
/*    --needs--			 */
	TRANSFORM tsrc, tdst;
{
/*    --uses--			 */
	MTX_FLT		inv;

#ifdef	DEBUG
	if (sh_trans_dbg)
	   eprintf("Invert_Transform(0x%x, src = 0x%x)\n", tdst, tsrc);
#endif
	assert(Get_Obj(tsrc, OBJ_BASE) == CLASS_TRANS);
	assert( (tsrc->TRANS_TYPE & TRANS_FLT) != NULL);

	NEW_KEY(tdst);
	if (tsrc->TRANS_TYPE & TRANS_IDENTITY)
	    Copy_Transform(tsrc, tdst);
	else {
	    FAST	float	det_mtx, temp;	
	    Read_Transform(tsrc, inv, tsrc->TRANS_TYPE);
	    det_mtx = inv[0][0]*inv[1][1] - inv[0][1]*inv[1][0]; 
	    if (!det_mtx) {
		Error_Internal(SH_TRANS_INV, "Cannot compute inverse."); 
		return (0);	
	    }			
	    temp = inv[3][0];	
	    inv[3][0]=(inv[1][0]*inv[3][1]-inv[1][1]*inv[3][0])/det_mtx; 
	    inv[3][1]=(inv[0][1]*temp-inv[0][0]*inv[3][1])/det_mtx; 
	    temp = inv[1][1];				
	    inv[1][1] = inv[0][0] / det_mtx;		
	    inv[0][0] = temp /  det_mtx;			
	    inv[0][1] = -inv[0][1] / det_mtx;		
	    inv[1][0] = -inv[1][0] / det_mtx;		
	    Write_Transform(tdst, inv, tsrc->TRANS_TYPE);
	}
	return (tdst);
}



/****
 *
 * Mul_Transform(mdst, mat1, mat2)
 * Multiply TRANSFORMS mat1 and mat2 together and store in mdst.
 * If either mat1 or mat2 is TRANS_FLT the result is TRANS_FLT.
 *
 * returns:
 *    mdst = mat1 * mat2
 ****/
static TRANSFORM
mul_transform(mdst, mat1, mat2)
/*    --needs--			 */
	TRANSFORM mdst, mat1, mat2;
{
/*    --uses--			*/
static	MTX_FLT	mul_tmp;	/* =  temporary matrix */
FAST	Unsgn8	row;		/* =  current matrix row */
FAST	Unsgn8	col;		/* =  current matrix row */
FAST float *m = (float *) &(mat1->trans_data[0][0]);
FAST float *n = (float *) &(mat2->trans_data[0][0]);
FAST float *mul_flt = &mul_tmp[0][0];
FAST float f;

	assert(Get_Obj(mat1, OBJ_BASE) == CLASS_TRANS);
	assert(Get_Obj(mat2, OBJ_BASE) == CLASS_TRANS);
	assert( (mat1->TRANS_TYPE & TRANS_FLT) != NULL);
	assert( (mat2->TRANS_TYPE & TRANS_FLT) != NULL);

	if (mdst->trans_ctx)
	  {
	    RASTER ras = mdst->trans_ctx->CTX_RASTER;
	    if (ras && (Get_Obj(mdst, OBJ_CLASS_TYPE) !=
		Get_Obj(ras, OBJ_CLASS_TYPE)))
	      {
		Set_Obj(mdst, OBJ_CLASS_TYPE, Get_Obj(ras, OBJ_CLASS_TYPE));
	        return(Mul_Transform(mdst, mat1, mat2));
	      }
	  }
	if (Get_Transform(mat1, TRANS_TYPE) & TRANS_IDENTITY)
	   return (Copy_Transform(mat2, mdst)); /* OOM OK - Ret NULL fr Cpy */
	if (Get_Transform(mat2, TRANS_TYPE) & TRANS_IDENTITY)
	   return (Copy_Transform(mat1, mdst)); /* OOM OK - Ret NULL fr Cpy */
	Update(mdst);
	NEW_KEY(mdst);
	mdst->trans_flags &= ~TRANS_FLAG_IVAL;
/*
 * BEGIN MULTIPLY SPECIAL CASING, We special case on:
 *    Full transform vs Not General && Not Rotate
 */
	      if((mat1->TRANS_TYPE & TRANS_ROTATE) || 
		 (mat2->TRANS_TYPE & TRANS_ROTATE) ) 
		 goto FLT_2D_FULL;
FLT_2D_TS:
	{
	*mul_flt++  = *m * *n;		/* [0][0] =  m[0][0]*n[0][0] */
	*mul_flt++ = 0.0;		/* mul_flt[0][1] = 0 */
	*mul_flt++ = 0.0;		/* mul_flt[0][2] = 0 */
	*mul_flt++ = 0.0;		/* mul_flt[0][3] = 0 */
	*mul_flt++ = 0.0;	        /* mul_flt[1][0] = 0 */
	   m += (4+1); n += (4+1);
	*mul_flt++ = *m * *n;		/* [1][1] =  m[1][1]*n[1][1] */
	*mul_flt++ = 0.0;		/* mul_flt[1][2] = 0 */
	*mul_flt++ = 0.0;		/* mul_flt[1][3] = 0 */
	*mul_flt++ = 0.0;		/* mul_flt[2][0] = 0 */
	*mul_flt++ = 0.0;		/* mul_flt[2][1] = 0 */
	*mul_flt++ = 1.0;		/* mul_flt[2][2] = 1 */
	*mul_flt++ = 0.0;		/* mul_flt[2][3] = 0 */
	   m += (4+3); n -= (4+1);
	   f = *m * *n;		        /*   m[3][0]*n[0][0] */
   	   n += (12);
	   f += *n;			/*   +  n[3][0] */
	*mul_flt++ = f;                 /* mul_flt[3][0] = f */
	   m++;  n -= (4+3);
	   f = *m * *n;		        /* m[3][1]*n[1][1] */
	   n += 8;
	   f += *n;			/*     + n[3][1] */
	*mul_flt++ = f;			/* mul_flt[3][1] = f */
	*mul_flt++ = 0.0;		/* mul_flt[3][2] = 0 */
	*mul_flt++ = 1.0;		/* mul_flt[3][3] = 1 */
	}
	goto MUL_END;

FLT_2D_FULL:
	{
	f  = *m++ * *n;				/*  m[0][0]*n[0][0] */
	   n += 4;
	f += *m   * *n;				/*  m[0][1]*n[1][0] */
	*mul_flt++ = f;
	   m -= (4 - 3); n -= (12 - 9);		/* mul_flt[0][0] = f */
	f  = *m++ * *n;				/*  m[0][0]*n[0][1] */
	   n += 4;
	f += *m   * *n;				/*  m[0][1]*n[1][1] */
	*mul_flt++ = f;				/* mul_flt[0][1] = f */
	*mul_flt++ = 0;				/* mul_flt[0][2] = 0 */
	*mul_flt++ = 0;				/* mul_flt[0][3] = 0 */
	   m += (4 - 1); n -= (12 - 7);
	f  = *m++ * *n;				/*  m[1][0]*n[0][0] */
	   n += 4;
	f += *m   * *n;				/*  m[1][1]*n[1][0] */
	*mul_flt++ = f;
	   m -= (4 - 3); n -= (12 - 9);		/* mul_flt[1][0] = f */
	f  = *m++ * *n;				/*  m[1][0]*n[0][1] */
	   n += 4;
	f += *m   * *n;				/*  m[1][1]*n[1][1] */
	*mul_flt++ = f;				/* mul_flt[1][1] = f */
	*mul_flt++ = 0;				/* mul_flt[1][2] = 0 */
	*mul_flt++ = 0;				/* mul_flt[1][3] = 0 */
	   m += (4 - 1); n -= (12 - 7);
	*mul_flt++ = 0;				/* mul_flt[2][0] = 0 */
	*mul_flt++ = 0;				/* mul_flt[2][1] = 0 */
	*mul_flt++ = 1;				/* mul_flt[2][2] = 1 */
	*mul_flt++ = 0;				/* mul_flt[2][3] = 0 */
	   m += (4 + 0); n -= (12 - 12);
	f  = *m++ * *n;				/*  m[3][0]*n[0][0] */
	   n += 4;
	f += *m   * *n;				/*  m[3][1]*n[1][0] */
	   n += 8;
	f += *n;				/*    1.0  *n[3][0] */
	*mul_flt++ = f;
	   m -= (4 - 3); n -= (12 - 1);		/* mul_flt[3][0] = f */
	f  = *m++ * *n;				/*  m[3][0]*n[0][1] */
	   n += 4;
	f += *m   * *n;				/*  m[3][1]*n[1][1] */
	   n += 8;
	f += *n;				/*    1.0  *n[3][1] */
	*mul_flt++ = f;				/* mul_flt[3][1] = f */
	*mul_flt++ = 0;				/* mul_flt[3][2] = 0 */
	*mul_flt++ = 1;				/* mul_flt[3][3] = 1 */
	}

MUL_END:
	mdst->TRANS_TYPE = mat1->TRANS_TYPE | mat2->TRANS_TYPE;
	COPY_MTX(mul_tmp, &(mdst->trans_data[0][0]));
#ifdef	DEBUG
	if (sh_trans_dbg)
	  {
	   eprintf("Mul_Transform(0x%x, 0x%x, 0x%x)\n", mdst, mat1, mat2);
	   print_transform(mdst);
	  }
#endif
	return (mdst);
}

sh_trans_mul_f2d(p, matrix)
	MTX_FLT	matrix;
	PATH_POINT *p;
{
FAST	float	*m;		/* -> input matrix */
FAST	float	x, y;		/* =  intermediate results */
FAST	POINT_F2D pp;

    m = &matrix[0][0];
    if (p->b.t & PT_FLT2D)
	pp.x = p->f.x, pp.y = p->f.y;
    else
	pp.x = floatfr(p->b.x),  pp.y = floatfr(p->b.y);

    x  = pp.x * *m;			/* p[0] * m[0][0] + */
    m += 4;
    x += pp.y * *m;			/* p[1] * m[1][0] + */
    if (!(p->f.t & PT_REL))
	x += *(m+8);			/* m[3][0] */
    m = &matrix[0][1];
    y  = pp.x * *m;			/* p[0] * m[0][1] + */
    m += 4;
    y += pp.y * *m;			/* p[1] * m[1][1] + */
    if (!(p->f.t & PT_REL))
	y += *(m+8);			/* m[3][1] */
    if (p->b.t & PT_FLT2D)
	p->f.x = x, p->f.y = y;  
    else
	p->b.x = fractf(x),  p->b.y = fractf(y);
}

/****
 *
 * Point_Transform(trans, p)
 * Transform POINT p by given transform. If necessary, the type of
 * the transform is temporarily cast to the type of the point.
 * This routine will also correctly handle relative points.
 *
 * Notes:
 * WARNING: This code assumes that:
 *   1) The bit ordering in the point and transform type is as described
 *   2) the combined index is 6 bits, composed of bits from the
 *	transform type and point type as follows.
 * Using these assumptions greatly reduces the size of trans_mul.
 * This code won't work if we ever install a "perspective" bit in the
 * or if the bit order is changed in point or transform types.
 *
 * Point bits                          Transform bits
 * 5 4 3 2 1 0                             0 1 2 3 4
 * |  |  | | |_ 2D         *    scale     _| | | | |
 * |  |  | |___ homogeneous*   *rotate    ___| | | |
 * |  |  |_____ float      *    2D        _____| | |
 * |  |________ M,L,C op       *float     _______| |
 * |___________ rel/abs    *    translate _________|
 *
 * trans_mul index bits (composed of starred bits from above)
 * 5 4 3 2 1 0
 * | | | | | |_ 2D          (point)
 * | | | | |___ homogeneous (point)
 * | | | |_____ fract/float (point)
 * | | |_______ fract/float (transform)
 * | |_________ rotate      (transform)
 * |___________ rel/abs     (point)
 *
 ****/
static void
point_transform(trans, p)
/*    --needs--			 */
FAST	TRANSFORM trans;
FAST	PATH_POINT *p;		/* POINT to transform */
{
#ifdef	DEBUG
	if (sh_trans_dbg) eprintf("Point_Transform(0x%x)\n", trans);
#endif
	assert( (trans->TRANS_TYPE & TRANS_FLT) != NULL);

	if (trans->TRANS_TYPE & TRANS_IDENTITY) return;
	if (trans->trans_ctx)
	  {
	    RASTER ras = trans->trans_ctx->CTX_RASTER;
	    if (ras && (Get_Obj(trans, OBJ_CLASS_TYPE) !=
		Get_Obj(ras, OBJ_CLASS_TYPE)))
	      {
		Set_Obj(trans, OBJ_CLASS_TYPE, Get_Obj(ras, OBJ_CLASS_TYPE));
	        Point_Transform(trans, p);
		return;
	      }
	  }
	if (p->b.t >= (unsigned short)PT_OP_MAX)
	  {
	   Error_Internal(SH_PNT_TYPE, "Point_Transform: Illegal point type.");
	   return;
	  }
	sh_trans_mul_f2d(p, Get_Transform(trans, trans_data));
}

/****
 *
 * InversePoint_Transform(trans, p)
 * Transform POINT p by the inverse of transform.
 *
 ****/
static int
inversepoint_transform(trans, p)
/*    --needs--			 */
FAST	TRANSFORM trans;
FAST	PATH_POINT *p;		/* POINT to transform */
{

FAST	double	x_numerator, y_numerator, denominator;
FAST	MTX_FLT *mtx;

#ifdef	DEBUG
	if (sh_trans_dbg) eprintf("InversePoint_Transform(0x%x)\n", trans);
#endif
	assert( (trans->TRANS_TYPE & TRANS_FLT) != NULL);
	if (trans->TRANS_TYPE & TRANS_IDENTITY) return(1);
	if (p->f.t >= (unsigned short)PT_OP_MAX)
	  {
	   Error_Internal(SH_PNT_TYPE, "Point_Transform: Illegal point type.");
	   return(1);
	  }
/*
 * WARNING: This code makes assumptions about the order of the bits
 * in the point type and the transform type. For details, see the
 * comments in point_transform.
 */

	mtx = (MTX_FLT *) Get_Transform(trans, trans_data);
	denominator = (*mtx)[1][0]*(*mtx)[0][1] - (*mtx)[1][1]*(*mtx)[0][0];
	if (denominator == 0) {
	    x_numerator = y_numerator = 0.0;
            return(0);  /* The matrix is not invertible */
        }
	else {
	    POINT_F2D pp;
	    if (p->f.t & PT_FLT2D)
		pp.x = p->f.x, pp.y = p->f.y;
	    else 
		pp.x = floatfr(p->b.x),  pp.y = floatfr(p->b.y);
	    if ( !(p->b.t & PT_REL)) 
		pp.x -= (*mtx)[3][0],	pp.y -= (*mtx)[3][1];
	    denominator = 1.0 / denominator;
	    x_numerator = ((*mtx)[1][0] * pp.y - (*mtx)[1][1] * pp.x) * denominator;
	    y_numerator = ((*mtx)[0][1] * pp.x - (*mtx)[0][0] * pp.y) * denominator;
	}
	if (p->b.t & PT_FLT2D)
	    p->f.x = x_numerator, p->f.y = y_numerator;
	else 
	    p->b.x = fractf(x_numerator),   p->b.y = fractf(y_numerator);

        return(1);
}

/****
 *
 * sh_Ops_Transform
 * Dispatch vector table for transforms.
 * 
 ****/
extern	void	sh_fb_Path_Transform();

	CLASS_OPER sh_Ops_Transform[TRANS_OPERS] = {
	(CLASS_OPER)	destroy_transform,
	(CLASS_OPER)	init_transform,
	(CLASS_OPER)	get_transform,
	(CLASS_OPER)	set_transform,
	(CLASS_OPER)	print_transform,
	(CLASS_OPER)	scale_transform,
	(CLASS_OPER)	translate_transform,
	(CLASS_OPER)	rotate_transform,
	(CLASS_OPER)	identity_transform,
        (CLASS_OPER)	copy_transform,
        (CLASS_OPER)	mul_transform,
	(CLASS_OPER)	point_transform,
	(CLASS_OPER)	invert_transform,
	(CLASS_OPER)	transpose_transform,
	(CLASS_OPER)	read_transform,
	(CLASS_OPER)	write_transform,
	(CLASS_OPER)	sh_fb_Path_Transform,
	(CLASS_OPER)	inversepoint_transform,
};
