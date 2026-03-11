#ident "@(#)pathTrans.c	23.8 91/07/07 LIBSHAPES_DI SMI"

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


/****
 *
 *	@@@@    @@@   @@@@@  @   @  @@@@@  @@@@    @@@   @   @   @@@
 *	@   @  @   @    @    @   @    @    @   @  @   @  @@  @  @
 *	@@@@   @@@@@    @    @@@@@    @    @@@@   @@@@@  @ @ @   @@@
 *	@      @   @    @    @   @    @    @  @   @   @  @  @@      @
 *	@      @   @    @    @   @    @    @   @  @   @  @   @   @@@
 *
 *	Path Transform Functions
 *
 ****/
#include "di/shapes.h"
#include "sh_TRANS.h"
#include "sh_CTX.h"
#include "sh_PATH.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/fb_trans.h"
#include "di/pt_uns.h"

/****
 *
 * sh_fb_Path_Transform(trans, path, offset)
 * Apply TRANSFORM to all or part of PATH. Assumes FB transform object.
 *
 * Notes:
 * This function assumes it is going to be called from Update_Path
 * or Transform_Path so that the path is guaranteed to end with
 * a PATH_END opcode.
 *
 ****/
PATH
sh_fb_Path_Transform(trans, path, offset)
/*    --needs--			 */
FAST	TRANSFORM trans;	/* INP transform to apply */
FAST	PATH	path;		/* INP path to transform */
	Unsgn16	offset;		/* INP offset into path */
{
/*    --uses--			 */
local	void	(*sh_upd_fun[])();
FAST	TRANS_type type;		/* transform type */

	if (trans->trans_ctx)
	  {
	    RASTER ras = trans->trans_ctx->CTX_RASTER;
	    if (ras && (Get_Obj(trans, OBJ_CLASS_TYPE) !=
		Get_Obj(ras, OBJ_CLASS_TYPE)))
	      {
		Set_Obj(trans, OBJ_CLASS_TYPE, Get_Obj(ras, OBJ_CLASS_TYPE));
	        return(Path_Transform(trans, path, offset));
	      }
	  }
	if (trans->trans_mode & CTM_PIPELINE)
	   VALIDATE_PIPELINE(trans->trans_ctx);
	if ((type = Get_Transform(trans, TRANS_TYPE)) & TRANS_IDENTITY)
	   return;
	End_Path(path);
	sh_upd_fun[type & (TRANS_ROTATE | TRANS_SCALE)]
		(trans, Get_Path(path, path_start) + offset);
	return (path);
}

/****
 *
 * upd_pipe_xf_f2d(trans, pptr)
 * Apply FLOAT transform to path.
 *
 ****/
static void
upd_pipe_xf_f2d(trans, pptr)
/*    --needs--			 */
	TRANSFORM trans;	/* transform to apply */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
FAST	MTX_FLT *matrix = (MTX_FLT *) Get_Transform(trans, trans_data);

	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
/*
 * 2D absolute
 */
#ifndef NEWSHAPE
	   case PT_CURVE_B2H:
	   if ((pptr+1)->b.t == PT_W)
	     {
	      (pptr+1)->f.x = floatfr((pptr+1)->b.x);
	     }
	   else
	     {
	      Error_Internal(SH_RND_BAD_PATH,
		"Update(upd_pipe_xf_f2d): Illegal path item.");
	     }
	   case PT_CURVE_B2D:
	   case PT_MOVE_B2D:
	   case PT_LINE_B2D:
	   MakeFlt(pptr->f.t);
	   Coord_F2D(pptr, floatfr(pptr->b.x), floatfr(pptr->b.y));
#endif /* NEWSHAPE */

	   case PT_CURVE_F2H:
	   case PT_CURVE_F2D:
	   case PT_MOVE_F2D:
	   case PT_LINE_F2D:
	   XFORM_ABS_F2D(pptr, matrix);
	   break;

/*
 * 2D absolute
 */
#ifndef NEWSHAPE
	   case PT_MOVEREL_B2D:
	   case PT_LINEREL_B2D:
	   MakeFlt(pptr->b.t);
	   Coord_F2D(pptr, floatfr(pptr->b.x), floatfr(pptr->b.y));
#endif /* NEWSHAPE */

	   case PT_MOVEREL_F2D:
	   case PT_LINEREL_F2D:
	   XFORM_REL_F2D(pptr, matrix);
	   break;

	   case PT_W:
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   case PATH_CURVE:
	   case PATH_CLOSE_SUB:
	   case PATH_CLOSE:
	   break;

	   UNSUPPORTED_POINTS
	   default:
	   Error_Internal(SH_RND_BAD_PATH,
		"Update(upd_pipe_xf_f2d): Illegal path item.");

	   case PATH_END: return;
	  }
}

/****
 *
 * upd_pipe_sc_f2d(trans, pptr)
 * Apply FLOAT transform to path. Assume only scaling components.
 *
 ****/
static void
upd_pipe_sc_f2d(trans, pptr)
/*    --needs--			 */
	TRANSFORM trans;	/* transform to apply */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
FAST	MTX_FLT *matrix = (MTX_FLT *) Get_Transform(trans, trans_data);

	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
/*
 * 2D absolute
 */
#ifndef NEWSHAPE
	   case PT_CURVE_B2H:
	   if ((pptr+1)->b.t == PT_W)
	     {
	      (pptr+1)->f.x = floatfr((pptr+1)->b.x);
	     }
	   else
	     {
	      Error_Internal(SH_RND_BAD_PATH,
		"Update(upd_pipe_sc_f2d): Illegal path item.");
	     }
	   case PT_CURVE_B2D:
	   case PT_MOVE_B2D:
	   case PT_LINE_B2D:
	   MakeFlt(pptr->b.t);
	   Coord_F2D(pptr, floatfr(pptr->b.x), floatfr(pptr->b.y));
#endif /* NEWSHAPE */

	   case PT_MOVE_F2D:
	   case PT_LINE_F2D:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   SCALE_ABS_F2D(pptr, matrix);
	   break;

/*
 * 2D absolute
 */
#ifndef NEWSHAPE
	   case PT_MOVEREL_B2D:
	   case PT_LINEREL_B2D:
	   MakeFlt(pptr->b.t);
	   Coord_F2D(pptr, floatfr(pptr->b.x), floatfr(pptr->b.y));
#endif /* NEWSHAPE */

	   case PT_MOVEREL_F2D:
	   case PT_LINEREL_F2D:
	   SCALE_REL_F2D(pptr, matrix);
	   break;

	   case PT_W:
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   case PATH_CURVE:
	   case PATH_CLOSE_SUB:
	   case PATH_CLOSE:
	   break;

	   UNSUPPORTED_POINTS
	   default:
	   Error_Internal(SH_RND_BAD_PATH,
		"Update(upd_pipe_sc_f2d): Illegal path item.");

	   case PATH_END: return;
	  }
}

/****
 *
 * Pipeline dispatch table.
 * The following trans_type flags are used for update pipelines:
 *   TRANS_FLT		2D pipeline (float) (default is fract)
 *   TRANS_SCALE	transform matrix has scale/translate
 *   TRANS_ROTATE	transform matrix has scale/rotate/translate
 *
 ****/
	void	(*sh_upd_fun[])() = {
	upd_pipe_sc_f2d,	/* F2D, translation only */
	upd_pipe_sc_f2d,	/* F2D, scaling & translation only */
	upd_pipe_xf_f2d,	/* F2D, full transform rotate */
	upd_pipe_xf_f2d,	/* F2D, full transform */
};
