#ident "@(#)cg6PthTrns.c	23.13 92/01/21 SHAPES/CG6 SMI"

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
 *
 *	PATH_TRANS - LEGO Path Transform Functions
 *
 *
 **********/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "di/path.h"
#include "di/pt_uns.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "upd_mac.h"

typedef union b_f { fract bv; float fv; } BIN_FLT;

local PATH_POINT *upd_2d_mv(), *upd_2d();

/****
 *
 * sh_cg6_Path_Transform(trans, path, offset)
 * Apply TRANSFORM to all or part of PATH. Assumes FB transform object.
 *
 * Notes: 
 * This function assumes it is going to be called from Update_Path 
 * or Transform_Path so that the path is guaranteed to end with 
 * a PATH_END opcode.
 *
 ****/
sh_cg6_Path_Transform(trans, path, offset)
/*    --needs--			 */
FAST	TRANSFORM trans;	/* INP transform to apply */
	PATH	path;		/* INP path to transform */
	Unsgn32	offset;		/* INP offset into path */
{
/*    --uses--			 */
FAST	Unsgn8	type;		/* transform type */
FAST    SCREEN scr;
FAST    FBC_PTR tec;
	PATH_POINT *tmp;
extern	CLASS_OPER sh_upd_fun[];


	if (trans->trans_ctx && trans->trans_ctx->CTX_RASTER)
	   scr = trans->trans_ctx->CTX_RASTER->ras_screen;
	else
	   scr = trans->trans_screen;
	if (!scr) return;

	if (trans->trans_ctx)
	  {
	    RASTER ras = trans->trans_ctx->CTX_RASTER;
	    if (ras && (Get_Obj(trans, OBJ_CLASS_TYPE) !=
		Get_Obj(ras, OBJ_CLASS_TYPE)))
	      {
		Set_Obj(trans, OBJ_CLASS_TYPE, Get_Obj(ras, OBJ_CLASS_TYPE));
	        Path_Transform(trans, path, offset);
		return;
	      }
	  }

	tec = SCR_FBC(scr);

	End_Path(path);
	sh_imm_status = 0;	/* force immediate mode to reinstall context */

/*
 * Is this the pipeline transform? (construct or render)
 * Validate the pipeline and use the MV matrix for transformation.
 * When we load the transform as the MV matrix, the MV format may be set to
 * 4X2 matrix format for 3D transform if the perspective is not on.
 * Using 4X2 for 3D transform is ok if the result will be rendered
 * to the screen, but in the case here, we need a full 4X4 matrix
 * in order to transform the 3D point correctly with the Z value.
 * Therefore, we have to set it here.
 */
	if (trans->trans_mode & CTM_PIPELINE)
	  {
	   FAST CONTEXT ctx = trans->trans_ctx;

	   if ( (SCR_ctx(scr) != ctx) || 
		(SCR_trans_key(scr) != Get_Obj(trans, OBJ_KEY)))
	     {
	      SCR_ctx(scr) = ctx;
              SCR_mv_rend(scr) = LEGO_IDENT_LOC;
	      INVALIDATE_PIPELINE(ctx,TRANS);
	     }
	   VALIDATE_PIPELINE(ctx);
	   type = (Unsgn8) Get_Transform(trans, TRANS_TYPE);
	   if (type & TRANS_FLT)
	        { LOAD_FLOAT(tec, SCR_data_type(scr)); }
	   else { LOAD_FRACT(tec, SCR_data_type(scr)); }
	   LEGO_LOAD_MV_LOC(LEGO_XREND_LOC, tec);
	   if (type & TRANS_IDENTITY) return;
	   tmp = upd_2d_mv(trans, Get_Path(path, path_start) + offset, scr);
	  }
/*
 * Not the pipeline transform. Save the current MV format and
 * temporarily establish a new MV matrix (using the identity matrix
 * location). Invalidate the identity matrix. The MV format will
 * be restored at the end.
 */
	else
	  {
	   Unsgn32 mv_save;

	   type = (Unsgn8) Get_Transform(trans, TRANS_TYPE);
	   if (type & TRANS_IDENTITY) return;
	   mv_save = TEC_RD(tec, tec_MV_FORMAT);
	   SCR_ident_valid(scr) = 0;		/* invalidate identity */
	   sh_lego_load_trans_2d(trans, scr, LEGO_IDENT_LOC);
	   LEGO_LOAD_MV_LOC(LEGO_IDENT_LOC, tec);
	   tmp = upd_2d_mv(trans, Get_Path(path, path_start) + offset, scr);
	   TEC_SET(tec, tec_MV_FORMAT, mv_save);/* restore MV format */
	   sh_lg_load_ident(scr, LEGO_IDENT_LOC); /* restore identity matrix */
	  }
/*
 * TEC exception. Call generic path transformation code to finish up.
 */
	if (tmp)
	  {
	   CLEAR_EXCEPTION(tec);
	   sh_upd_fun[type &
		     (TRANS_FLT | TRANS_ROTATE | TRANS_SCALE)]
		     (trans, tmp);
	  }
}

/****
 *
 * upd_2d_mv(trans, pptr, scr)
 * Apply 2D transform to path.  This routine uses the MV matrix in
 * Lego Hardware to do the transformation.  Relative mode will not
 * be handled in this routine, but will switch to another one that
 * uses the general Lego Transform commands.
 * Return 0 if it doesn't need to switch to software pipeline,
 * otherwise, return the -> to current entry in path.
 *
 * We try to avoid keep loading or reading data from TEC in different
 * format and have a local variable 'tofloat' to keep track of this.
 * If the Transform is in floating, the transformed point will be
 * in floating coord. also.
 *
 ****/
static PATH_POINT *
upd_2d_mv(trans, pptr, scr)
/*    --needs--			 */
FAST	TRANSFORM trans;	/* transform */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
FAST	SCREEN scr;
{
FAST	FBC_PTR tec = SCR_FBC(scr);
FAST	Unsgn8	tofloat;
	POINT_B2D p;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);

	if(tofloat = ( (trans->TRANS_TYPE & TRANS_FLT) ? 1 : 0))
	   LOAD_FLOAT(tec, SCR_data_type(scr));
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_F2H:
	   if (!tofloat)
	     {
	      LOAD_FLOAT(tec, SCR_data_type(scr));
	      tofloat = 1;
	     }
	   XFORM_ABS_F2D(pptr, pptr, tec, out, tx, ty);
	   break;

	   case PT_CURVE_F2D:
           case PT_MOVE_F2D:
	   case PT_LINE_F2D:
	   if (!tofloat)
	     {
	      LOAD_FLOAT(tec, SCR_data_type(scr));
	      tofloat = 1;
	     }
	   XFORM_ABS_F2D(pptr, pptr, tec, out, tx, ty);
	   break;

	   case PT_CURVE_B2H:
	   XFORM_ABS_B2D(pptr, pptr, tec, out, tx, ty);
	   if (tofloat)
	    {
	     pptr->b.t |= PT_FLT2D;
	     if( ((pptr+1)->b.t) == PT_W)
	       {
	        (pptr+1)->f.x = floatfr((pptr+1)->b.x);
	        pptr++;
	       }else
	       {
	        Error_Internal(SH_RND_BAD_PATH,
                  "Update(upd_pipe_xf_f2d): Illegal path item.");
               }
	    }
	   break;

	   case PT_CURVE_B2D:
           case PT_MOVE_B2D:
	   case PT_LINE_B2D:
	   XFORM_ABS_B2D(pptr, pptr, tec, out, tx, ty);
	   if (tofloat) pptr->b.t |= PT_FLT2D;
	   break;

	   case PT_MOVEREL_F2D:
	   case PT_LINEREL_F2D:
	   case PT_MOVEREL_B2D:
	   case PT_LINEREL_B2D:
	   return (upd_2d(trans, pptr, scr));

	   case PT_W:
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   case PATH_CURVE:
	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	   break;

	   UNSUPPORTED_POINTS
	   default:
	   eprintf("Update(upd_2d_mv): bad opcode 0X%X\n", pptr->b.t);

	   case PATH_END:
	   return (NULL);
	  }
out:	return (pptr);
}


/****
 *
 * upd_2d(trans, pptr, scr)
 * Apply 2D transform to path.  This routine assumes the transform
 * has been loaded into the hardware.  
 * Return 0 if it doesn't need to switch to software pipeline,
 * otherwise, return the -> to current entry in path.
 *
 * This routine is different from the upd_2d_mv() which loads the
 * transform as the MV matrix.  However, that scheme will not work
 * for relative mode.  So we switch to here if a RELATIVE is found.
 * 
 * We try to use the MV matrix if possible because we don't need
 * to load the COMMAND register -- loading x will trigger the
 * multiplication.   However, for RELATIVE, we have to use the
 * COMMAND register, but we don't need to reload the matrix to
 * another loaction since for 2D the general matrix is loaded in 
 * the same format as the MV matrix.
 *
 ****/
static PATH_POINT *
upd_2d(trans, pptr, scr)
/*    --needs--		 	*/
FAST	TRANSFORM trans;	/* transform */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
FAST	SCREEN scr;
{
FAST	FBC_PTR tec = SCR_FBC(scr);
FAST	POINT tp;
	BIN_FLT ft, bt;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);

	ft.fv = 1.0;
	bt.bv = fracti(1);
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_F2H:
	   LOAD_FLOAT(tec, SCR_data_type(scr));
           UPD_ABS_2D(pptr, pptr, tec, ft, out);
	   pptr++;
	   break;

	   case PT_CURVE_F2D:
           case PT_MOVE_F2D:
	   case PT_LINE_F2D:
	   LOAD_FLOAT(tec, SCR_data_type(scr));
           UPD_ABS_2D(pptr, pptr, tec, ft, out);
	   break;

	   case PT_CURVE_B2H:
	   LOAD_FRACT(tec, SCR_data_type(scr));
           UPD_ABS_2D(pptr, pptr, tec, bt, out);
	   pptr++;
	   break;

	   case PT_CURVE_B2D:
           case PT_MOVE_B2D:
	   case PT_LINE_B2D:
	   LOAD_FRACT(tec, SCR_data_type(scr));
           UPD_ABS_2D(pptr, pptr, tec, bt, out);
	   break;

	   case PT_MOVEREL_F2D:
	   case PT_LINEREL_F2D:
	   LOAD_FLOAT(tec, SCR_data_type(scr));
           UPD_REL_2D(pptr, pptr, tec, out);
	   break;

	   case PT_MOVEREL_B2D:
	   case PT_LINEREL_B2D:
	   LOAD_FRACT(tec, SCR_data_type(scr));
           UPD_REL_2D(pptr, pptr, tec, out);
	   break;

	   case PT_W:
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   case PATH_CURVE:
	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	   break;

	   UNSUPPORTED_POINTS
	   default:
	   eprintf("Update(upd_2d): bad opcode 0X%X\n", pptr->b.t);

	   case PATH_END: return 0;
	  }
out:	return (pptr);
}

