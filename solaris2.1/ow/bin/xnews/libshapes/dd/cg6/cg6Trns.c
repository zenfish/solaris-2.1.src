#ident "@(#)cg6Trns.c	23.16 92/09/03 SHAPES/CG6 SMI"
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


/**********
 *
 *	LEGO_TRANSFORM - FB Specific Transformation
 *
 **********/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "di/fb_render.h"
#include "di/trans.h"		/* for CONVERT_MTX_FLT & IsTrans_Bin */
#include "di/fb_ctx.h"
#include "di/clip.h"
#include "di/sh_SCR.h"
#include "lg_trans.h"
#include "lg_SCR.h"
#include "ras.h"

typedef union b_f { fract bv; float fv; } BIN_FLT;

typedef BIN_FLT   MTX_BIN_FLT[4][4];  /* matrix data */

#define T_FRACT(_p)  ( (*(_p)).bv)
#define T_FLOAT(_p)  ( (*(_p)).fv)


#define RELOAD_TEC_DATA(tec, loc, v, err, exp){	\
	TEC_DATA_ST(tec, loc, T_FRACT(v));	\
	if (TEC_RD(tec, tec_CLIPCHKFMT) < 0){	\
	   CLEAR_EXCEPTION(tec);		\
	   frexp(T_FLOAT(v), &exp);		\
	   if (exp < 0)				/* underflow occured */ \
		TEC_DATA_ST(tec, loc, 0);	\
	   else					\
		err = -1;			\
	}					\
}


/****
 *
 * Mul_Transform(mdst, mat1, mat2)
 * Multiply TRANSFORMS mat1 and mat2 together and store in mdst.
 * If either mat1 or mat2 is TRANS_FLT the result is TRANS_FLT.
 *
 * We have to save a copy of the MV format and restore that after the
 * multiplication.
 *
 * returns:
 *    mdst = mat1 * mat2
 *
 ****/
static TRANSFORM
mul_transform(mdst, mat1, mat2)
/*    --needs--		*/
	TRANSFORM mdst, mat1, mat2;
{
/*    --uses--		 */
FAST	SCREEN scr = mdst->trans_screen;
FAST	FBC_PTR tecptr =  SCR_FBC(scr);
FAST	BIN_FLT *m1;
FAST	Unsgn8	i;
	MTX_BIN_FLT result;
	BIN_FLT	*rp = &result[0][0];
	BIN_FLT dum;
	Unsgn8	type;
	Unsgn32	mv_save;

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
	   return (Copy_Transform(mat2, mdst));
	if (Get_Transform(mat2, TRANS_TYPE) & TRANS_IDENTITY)
	   return (Copy_Transform(mat1, mdst));
	SCR_ident_valid(scr) = 0;
	mv_save = TEC_RD(tecptr, tec_MV_FORMAT);
	Update(mdst);
	NEW_KEY(mdst);

	m1 = (BIN_FLT *) & mat1->trans_data[0][0];
        type = mat1->TRANS_TYPE | mat2->TRANS_TYPE;
/*
 * For the following cases, loading A and reading C is in the same format, (both float)
 */
	sh_lego_load_trans_2d(mat2, scr, LEGO_B_LOC);
	LOAD_TYPE(mat1->TRANS_TYPE, tecptr, SCR_data_type(scr));
	T_FRACT(rp+2) = T_FRACT(rp+3) = T_FRACT(rp+6) = T_FRACT(rp+7) =
	T_FRACT(rp+8) = T_FRACT(rp+9) = T_FRACT(rp+11) =
	T_FRACT(rp+14) = 0;
	type |= TRANS_FLT | TRANS_2D;
	T_FLOAT(rp+10) = T_FLOAT(rp+15) = T_FLOAT(&dum) = 1.0;
	TEC_DATA_ST(tecptr, LEGO_A_LOC+2, 0);
	for (i = 0; i < 3; i++)
	  {
	   if (i == 2) i = 3;
	   TEC_DATA_ST(tecptr, LEGO_A_LOC, T_FRACT( m1+(i*4)));
	   TEC_DATA_ST(tecptr, LEGO_A_LOC+1, T_FRACT( m1+(i*4)+1));
	   if (i == 3) TEC_DATA_ST(tecptr, LEGO_A_LOC+2, T_FRACT(&dum));
	   TEC_ST(tecptr, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_B);
	   T_FRACT(rp+(i*4)) = TEC_DATA_RD(tecptr, LEGO_C_LOC);
	   T_FRACT(rp+(i*4)+1) = TEC_DATA_RD(tecptr, LEGO_C_LOC+1);
	  }
/*
 * Check for error
 */
error_check:
	if (TEC_RD(tecptr, tec_CLIPCHKFMT) < 0)
	  {
	   CLEAR_EXCEPTION(tecptr);
	   Call_Class(0, CLASS_TRANS, TRANS_OP_Mul)(mdst, mat1, mat2);
	  }
	else
	  {
	   mdst->TRANS_TYPE = type;
	   /*	   Write_Transform(mdst, result, mdst->TRANS_TYPE);  */
	   COPY_MTX(result, mdst->trans_data);
	  } 
	TEC_ST(tecptr, tec_MV_FORMAT, mv_save);
}


/****
 *
 * Point_Transform(trans, p)
 * Transform POINT p by given transform.
 * This routine will also correctly handle relative type points.
 *
 */
static void
point_transform(trans, p)
FAST	TRANSFORM trans;
FAST	POINT *p;		/* POINT to transform */
{
	FAST    TRANS_type      type = trans->TRANS_TYPE;
	FAST	BIN_FLT	dum;
	FAST	SCREEN scr = trans->trans_screen;
	FAST	FBC_PTR tec = SCR_FBC(scr);
	FAST	Unsgn32	temp = tec->tec_MV_FORMAT;

        if (type & TRANS_IDENTITY) return;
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
        if ((p->b.t >= PT_OP_MAX) && (!(p->b.t & 0x80)))
          {
           Error_Internal(SH_PNT_TYPE, "Point_Transform: Illegal point type.");
           return;
          }

	if ((SCR_ident_valid(scr) != 0) ||
	     (SCR_trans_key(scr) != Get_Obj(trans, OBJ_KEY)))
	     {
	       SCR_ident_valid(scr) = 0;
	       SCR_trans_key(scr) = Get_Obj(trans, OBJ_KEY);
	       sh_lego_load_trans_2d(trans, scr,  LEGO_B_LOC);
	       SCR_trans_fmt(scr) = tec->tec_MV_FORMAT;
	     }
	else tec->tec_MV_FORMAT = SCR_trans_fmt(scr);

	if (p->b.t & PT_REL)
	     {
               LOAD_FRACT(tec, SCR_data_type(scr));
	       if (p->b.t & PT_FLT2D)
                   LOAD_FLOAT(tec, SCR_data_type(scr));
	       dum.bv = 0;
	       TEC_DATA_ST(tec, LEGO_A_LOC, p->b.x);
	       TEC_DATA_ST(tec, LEGO_A_LOC+1, p->b.y);
	       TEC_DATA_ST(tec, LEGO_A_LOC+2, dum.bv);
	       TEC_ST(tec, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_B);
	       p->b.x = TEC_DATA_RD(tec, LEGO_C_LOC);
	       p->b.y = TEC_DATA_RD(tec, LEGO_C_LOC+1);
	       if (p->b.t & PT_BIN2H)
		  p->b.w = TEC_DATA_RD(tec, LEGO_C_LOC+2);
	     }
	else if (p->b.t & 0x80)	/* INT */
	     {
               LOAD_INT(tec, SCR_data_type(scr));
	       dum.bv = (p->b.t & PT_BIN2H) ? p->b.w :   1;
	       TEC_DATA_ST(tec, LEGO_A_LOC, p->b.x);
	       TEC_DATA_ST(tec, LEGO_A_LOC+1, p->b.y);
	       TEC_DATA_ST(tec, LEGO_A_LOC+2, dum.bv);
	       TEC_ST(tec, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_B);
	       p->b.x = TEC_DATA_RD(tec, LEGO_C_LOC);
	       p->b.y = TEC_DATA_RD(tec, LEGO_C_LOC+1);
	       if (p->b.t & PT_BIN2H)
		  p->b.w = TEC_DATA_RD(tec, LEGO_C_LOC+2);
	     }
	else if (p->b.t & PT_FLT2D)	/* FLOAT */
	     {
               LOAD_FLOAT(tec, SCR_data_type(scr));
	       dum.fv = (p->b.t & PT_BIN2H) ? p->f.w :   1.0;
	       TEC_DATA_ST(tec, LEGO_A_LOC, p->b.x);
	       TEC_DATA_ST(tec, LEGO_A_LOC+1, p->b.y);
	       TEC_DATA_ST(tec, LEGO_A_LOC+2, dum.bv);
	       TEC_ST(tec, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_B);
	       p->b.x = TEC_DATA_RD(tec, LEGO_C_LOC);
	       p->b.y = TEC_DATA_RD(tec, LEGO_C_LOC+1);
	       if (p->b.t & PT_BIN2H)
		  p->b.w = TEC_DATA_RD(tec, LEGO_C_LOC+2);
	     }
	else				/* FRACT */
	     {
               LOAD_FRACT(tec, SCR_data_type(scr));
	       dum.bv = (p->b.t & PT_BIN2H) ? p->b.w :   fracti(1.0);
	       TEC_DATA_ST(tec, LEGO_A_LOC, p->b.x);
	       TEC_DATA_ST(tec, LEGO_A_LOC+1, p->b.y);
	       TEC_DATA_ST(tec, LEGO_A_LOC+2, dum.bv);
	       TEC_ST(tec, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_B);
	       p->b.x = TEC_DATA_RD(tec, LEGO_C_LOC);
	       p->b.y = TEC_DATA_RD(tec, LEGO_C_LOC+1);
	       if (p->b.t & PT_BIN2H)
		  p->b.w = TEC_DATA_RD(tec, LEGO_C_LOC+2);
	     }
	if (TEC_RD(tec, tec_CLIPCHKFMT) < 0)
	  {
	   CLEAR_EXCEPTION(tec);
	  }
done:	tec->tec_MV_FORMAT = temp;	   
}
   


/****
 *
 * sh_lego_load_trans_2d(trans, scr, loc)
 * Load the matrix associated with the transform object into
 * the TEC Data register starting at the location specified.
 * The matrix is loaded into the hardware as 2D. It is assumed
 * the matrix is NOT MV or VDC.
 * This routine try to fix underflow, but will return -1 if
 * overflow occurs.
 *
 ****/
sh_lego_load_trans_2d(trans, scr, loc)
/*    --needs--			 */
	TRANSFORM trans;
	SCREEN	scr;
FAST	Sgn32	loc;
{
/*    --uses--			 */
FAST	FBC_PTR tec = SCR_FBC(scr);
FAST	BIN_FLT *mp;
FAST	Sgn32	i, j, exp;
	int err = 0;

	LOAD_TYPE(trans->TRANS_TYPE, tec, SCR_data_type(scr));
	LEGO_DIVIDE_DIS(tec);
	mp = (BIN_FLT *) & trans->trans_data[0][0];
	FBC_WAIT_WHILE_BUSY(tec);
	TEC_DATA_ST(tec, loc, T_FRACT(mp));
	TEC_DATA_ST(tec, loc+1, T_FRACT(mp+4));
	TEC_DATA_ST(tec, loc+2, T_FRACT(mp+12));
	TEC_DATA_ST(tec, loc+3, T_FRACT(mp+1));
	TEC_DATA_ST(tec, loc+4, T_FRACT(mp+5));
	TEC_DATA_ST(tec, loc+5, T_FRACT(mp+13));

	if (TEC_RD(tec, tec_CLIPCHKFMT) < 0)
	{
	    CLEAR_EXCEPTION(tec);
	    RELOAD_TEC_DATA(tec, loc, mp, err, exp);
	    RELOAD_TEC_DATA(tec, loc+1, (mp+4), err, exp);
	    RELOAD_TEC_DATA(tec, loc+2, (mp+12), err, exp);
	    RELOAD_TEC_DATA(tec, loc+3, (mp+1), err, exp);
	    RELOAD_TEC_DATA(tec, loc+4, (mp+5), err, exp);
	    RELOAD_TEC_DATA(tec, loc+5, (mp+13), err, exp);
	}
	return err;
}

/****
 *
 * sh_lg_load_ident(scr, loc)
 * Load an identity matrix in the same format as the MV matrix.
 *
 ****/
void
sh_lg_load_ident(scr, loc)
/*    --needs--			 */
	SCREEN	scr;
FAST	Unsgn8	loc;		/* identity location to load */
{
/*    --uses--			 */
FAST	FBC_PTR fbc =  SCR_FBC(scr);
FAST	Sgn32	i, j;
	BIN_FLT dum;



/*
 * Test if the loading format is in float or fract, and have to
 * use the same format when loading this identity matrix 
 */
	if( (TEC_RD(fbc, tec_VDC_FORMAT) & L_VDC_LD_MASK) == L_VDC_LD_FLT) 
		T_FLOAT(&dum) = 1.0;
	else	T_FRACT(&dum) = fracti(1);

/*
 * Routine only called with either LEGO_XREND_LOC or LEGO_IDENT_LOC
 * trans_key keeps track of what transform is being loaded in the MV_LOC,
 * for identity, it will be 0, otherwise, it is the OBJ_KEY of that transform.
 * currently, trans_key get updated EVERYTIME a new transform is loaded into
 * LEGO_XREND_LOC or LEGO_IDENT_LOC.  
 */
	if (loc == LEGO_XREND_LOC)
	   SCR_trans_key(scr) = 0;
	else
	   SCR_ident_valid(scr) = 1;
	
/*
 * Load in 2D identity matrix
 */
	if ((TEC_RD(fbc, tec_MV_FORMAT) & L_MV_MTX_MASK) == L_MV_MTX_3X2)
	  {
	   TEC_DATA_ST(fbc, loc, T_FRACT(&dum));
	   TEC_DATA_ST(fbc, loc+1, 0);
	   TEC_DATA_ST(fbc, loc+2, 0);
	   TEC_DATA_ST(fbc, loc+3, 0);
	   TEC_DATA_ST(fbc, loc+4, T_FRACT(&dum));
	   TEC_DATA_ST(fbc, loc+5, 0);
	   return;
	  }
/*
 * Here, we use the same format for 3D matrix, can be optimized so that
 * 4X2 is more efficient.  ie, we don't need to load in the last two
 * column.
 */
	for (i = 0; i < 4; i++)			/* 3D matrix */
	   for (j = 0; j < 4; j++){
	      if (i==j)
	           TEC_DATA_ST(fbc, loc + (i * 4) + j, T_FRACT(&dum));
	      else TEC_DATA_ST(fbc, loc + (i * 4) + j, 0);
	   }
}

		
/****
 *
 * lego_load_mv(trans, scr)
 * Load the matrix associated with the transform object into
 * the MV matrix (LEGO_XREND_LOC).
 * return -1 if TEC overflows.
 *
 * notes:
 * An identity matrix is maintained in the same format as the MV matrix.
 *
 ****/
static
lego_load_mv(trans, scr)
/*    --needs--			 */
	TRANSFORM trans;
	SCREEN	scr;
{
/*    --uses--			 */
FAST	FBC_PTR tec =  SCR_FBC(scr);
FAST	BIN_FLT *mp;
FAST	Sgn32	i, j;
	Sgn32	pflag, type = trans->TRANS_TYPE;
	int err = 0, exp;

	LOAD_TYPE(type, tec, SCR_data_type(scr));
	LEGO_DIVIDE_DIS(tec);
	mp = (BIN_FLT *) & trans->trans_data[0][0];
	FBC_WAIT_WHILE_BUSY(tec);
		
	TEC_DATA_ST(tec, LEGO_XREND_LOC, T_FRACT(mp));
	TEC_DATA_ST(tec, LEGO_XREND_LOC+1, T_FRACT(mp+4));
	TEC_DATA_ST(tec, LEGO_XREND_LOC+2, T_FRACT(mp+12));
	TEC_DATA_ST(tec, LEGO_XREND_LOC+3, T_FRACT(mp+1));
	TEC_DATA_ST(tec, LEGO_XREND_LOC+4, T_FRACT(mp+5));
	TEC_DATA_ST(tec, LEGO_XREND_LOC+5, T_FRACT(mp+13));

/* We test the tec exception bit to see if an exception occured.  If
 * it does, we reload the matrix and test for underflow.  If underflow
 * occurs, we load the tec with 0.  For overflows, not much can be done
 * and so returns error (-1).
 */
	if (TEC_RD(tec, tec_CLIPCHKFMT) < 0)
	{
	    CLEAR_EXCEPTION(tec);
	    RELOAD_TEC_DATA(tec, LEGO_XREND_LOC, mp, err, exp);
	    RELOAD_TEC_DATA(tec, LEGO_XREND_LOC+1, (mp+4), err, exp);
	    RELOAD_TEC_DATA(tec, LEGO_XREND_LOC+2, (mp+12), err, exp);
	    RELOAD_TEC_DATA(tec, LEGO_XREND_LOC+3, (mp+1), err, exp);
	    RELOAD_TEC_DATA(tec, LEGO_XREND_LOC+4, (mp+5), err, exp);
	    RELOAD_TEC_DATA(tec, LEGO_XREND_LOC+5, (mp+13), err, exp);
	 }
	TEC_ST(tec, tec_MV_FORMAT, (L_MV_MTX_3X2 | LEGO_XREND_LOC));
	sh_lg_load_ident(scr, LEGO_IDENT_LOC);
	SCR_trans_key(scr) = Get_Obj(trans, OBJ_KEY);
	return err;
}

/*
 * transform function dispatch table
 */
extern sh_cg6_Path_Transform();

CLASS_OPER sh_Ops_Trans_cg6[] = {
	(CLASS_OPER) NULL,		/* destroy */
	(CLASS_OPER) NULL,		/* init */
	(CLASS_OPER) NULL,		/* get */
	(CLASS_OPER) NULL,		/* set */
	(CLASS_OPER) NULL,		/* print */
	(CLASS_OPER) NULL,		/* scale */	
	(CLASS_OPER) NULL,		/* translate */
	(CLASS_OPER) NULL,		/* rotate */
	(CLASS_OPER) NULL,		/* identity */
	(CLASS_OPER) NULL,		/* copy */
	(CLASS_OPER) mul_transform,
	(CLASS_OPER) point_transform,
	(CLASS_OPER) NULL,		/* sh_Invert_Transform */
	(CLASS_OPER) NULL,		/* sh_Transpose_Transform */
	(CLASS_OPER) NULL,		/* read */
	(CLASS_OPER) NULL,		/* write */
	(CLASS_OPER) sh_cg6_Path_Transform,/* fb_Path_Transform */
	(CLASS_OPER) NULL,		/* InversePoint_Transform */
};

/* We need to clear the TEC's clip check register in the regular
 * val_xxx() routines in case the user switch from apply view clipping
 * to NOT apply view clipping.
 */

/****
 *
 * Validate_Transform(rtm)
 * Validate the pipeline for NULL
 *
 ****/
static void
val_nop(rtm)
/* --needs--			 */
FAST	TRANSFORM rtm;
{
FAST	CONTEXT	ctx = rtm->trans_ctx;
FAST	SCREEN  scr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR	tec = SCR_FBC(scr);


	if (ctx)
	  {
	    ctx->ctx_pipe_flags = 0;
	    if (Get_Obj(rtm, OBJ_CLASS_TYPE) !=
	        Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE))
	       {
	          Set_Obj(rtm, OBJ_CLASS_TYPE,
	    	      Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE));
	          Validate_Transform(rtm);
	          return;
	       }
	  }
	sh_lg_load_ident(scr, LEGO_XREND_LOC);
	LEGO_VDC_DIS(tec);
	LEGO_DIVIDE_DIS(tec);
	ASSIGN_TRANS_PT(scr, tec, LEGO_MV_RD_LOC);
}

/****
 *
 * Validate_Transform(rtm)
 * Validate the pipeline for CTX_VIEW_TRANSFORM or CTX_MODEL_TRANSFORM
 *
 ****/
static void
val_v(rtm)
/* --needs--			 */
FAST	TRANSFORM rtm;
{
FAST	CONTEXT ctx = rtm->trans_ctx;
FAST	SCREEN  scr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR	tec = SCR_FBC(scr);

	if (Get_Obj(rtm, OBJ_CLASS_TYPE) !=
	    Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE))
	   {
	      Set_Obj(rtm, OBJ_CLASS_TYPE,
		  Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE));
	      Validate_Transform(rtm);
	      return;
	   }
	ctx->ctx_pipe_flags = 0;
	lego_load_mv(rtm, ctx->CTX_RASTER->ras_screen);
	LEGO_VDC_DIS(tec);
	ASSIGN_TRANS_PT(scr, tec, LEGO_MV_RD_LOC);
}


#define	val_mv		val_v
#define	val_m_vdc	val_nop
#define	val_mv_vdc	val_v
#define	val_vdc		val_nop
#define val_v_vdc	val_v

/****
 *
 * Validate_Transform Dispatch Selector Table
 * The CTX_PIPELINE attribute selects validation functions.
 *
 ****/
void    ((*sh_cg6_rtm_fun[])()) = {

    /* Clipping disabled  */
    (RND_FUNC) val_nop,		/* null */
    (RND_FUNC) val_v,		/* model */
    (RND_FUNC) val_v,		/* view */
    (RND_FUNC) val_mv,		/* model, view */
    (RND_FUNC) val_vdc,		/* VDC */
    (RND_FUNC) val_m_vdc,	/* model, VDC */
    (RND_FUNC) val_v_vdc,	/* view, VDC */
    (RND_FUNC) val_mv_vdc,	/* model, view, VDC */
};
