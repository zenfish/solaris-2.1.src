#ident "@(#)cg6Ctx.c	23.15 92/01/27 SHAPES/CG6 SMI"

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
 *	 @@@   @@@  @   @ @@@@@ @@@@@ @   @ @@@@@
 *	@     @   @ @@  @   @   @      @ @    @
 *	@     @   @ @ @ @   @   @@@@    @     @
 *	@     @   @ @  @@   @   @      @ @    @
 *	 @@@   @@@  @   @   @   @@@@@ @   @   @
 *
 *	Lego CONTEXT operators
 *
 ****/
#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/path.h"
#include "di/trans.h"
#include "di/fb_render.h"
#include "di/cmap.h"
#include "lg_SCR.h"
#include "ras.h"
#include "ctx.h"
#include "lg_trans.h" 

#include "pathMac.h"


#define	PATH_DISP_VEC	FB_PIPE_VEC
#define	PATH_DISP_AREA	FB_PIPE_AREA
#define	PATH_DISP_OUTL	FB_PIPE_OUTL

/****
 *
 * Copy_Context(src, dst)
 * Creates and copies a context as efficiently as possible.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
#define CLONE_TRANSFORM(dst,src,ctx)	do {	\
	FAST TRANSFORM t1;			\
	t1 = (TRANSFORM) Copy_Obj(src, 0);	\
	Use_Obj(t1);				\
	t1->trans_ctx = ctx;			\
	dst = t1;				\
} while(0)
#else
#define CLONE_TRANSFORM(dst,src,ctx)	do {	\
	FAST TRANSFORM t1;			\
	t1 = (TRANSFORM) Copy_Obj(src, 0);	\
	if (!t1) return(NULL);			\
	Use_Obj(t1);				\
	t1->trans_ctx = ctx;			\
	dst = t1;				\
} while(0)
#endif	ADD_OOM_CHECKS
	
static CONTEXT
copy_context(srcctx, dstctx)
	CONTEXT srcctx;
FAST	CONTEXT	dstctx;
{
extern	TRANSFORM sh_identity_trans;
FAST	PATH	dstpath, srcpath;

	if (srcctx == dstctx) return (dstctx);
	if (dstctx)
	  {
	   assert(Get_Obj(dstctx, OBJ_BASE) == CLASS_CTX);
	   sh_fb_Destroy_Context(dstctx);
	   xnewscopy(dstctx, srcctx, Get_Obj(srcctx, OBJ_SIZE));
	  }
	else if (dstctx = (CONTEXT) Copy_Obj(srcctx, 0))
	   Use_Obj(dstctx);
	else return (NULL);	/* OOM OK */
/*
 * First, a little ad hoc ref count adjustment
 */
	Set_Obj(dstctx, OBJ_CLASS_TYPE, Get_Obj(srcctx, OBJ_CLASS_TYPE));
	Use_Obj(dstctx->CTX_RASTER);
	if (dstctx->CTX_LINE_PATTERN)
	   Use_Obj(dstctx->CTX_LINE_PATTERN);
	if (dstctx->CTX_FILL_RASTER)
	   Use_Obj(dstctx->CTX_FILL_RASTER);
	if (ShapeHasData( &(dstctx->CTX_CLIP_AREA)))
	   Use_Obj(dstctx->CTX_CLIP_AREA.shape_obj);
/*
 * copy over the path
 */
	if (srcpath = srcctx->CTX_PATH)
#ifndef	ADD_OOM_CHECKS
	   Clone_Path(srcpath, dstctx);
#else
	   { if (!(Clone_Path(srcpath, dstctx))) return(NULL); }
#endif	ADD_OOM_CHECKS
	else dstctx->CTX_PATH = NULL;
/*
 * For transforms, we need to clone
 */
	if (dstctx->CTX_VIEW_TRANSFORM)
	  {
	   CLONE_TRANSFORM(dstctx->CTX_VIEW_TRANSFORM,
			   srcctx->CTX_VIEW_TRANSFORM, dstctx);
	   CTX_INVAL_TRANS(dstctx);
	  }

/*
 * How do we set transforms?
 */
	switch (srcctx->CTX_PIPELINE &
	   (CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC))
       {
	default:
	case CTX_APPLY_MODEL | CTX_APPLY_VIEW:
	case CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC:
	case CTX_APPLY_VIEW | CTX_APPLY_VDC:
	case CTX_APPLY_VIEW:
	dstctx->ctx_ctm = dstctx->CTX_VIEW_TRANSFORM;
	break;


       }
	return (dstctx);
}

/****
 *
 * Pipeline_Context(ctx, trans)
 * Internal operation that establishes the viewing pipeline
 * transformation for the given context based on CTX_PIPELINE attribute.
 *
 * notes:
 * All transforms which are involved in the viewing pipeline will
 * have their trans_mode bits set to either CTM_CONSTRUCT or CTM_RENDER
 * (depending on whether we are doing CTX_APPLY_CONSTRUCT or CTX_APPLY_RENDER).
 *
 * The transform which represents the viewing pipeline will have CTM_PIPELINE
 * set. Lego transform pipeline has separate MV and VDC transforms.
 * If clipping is involved or if the model & view are concatenated,
 * ctx_trans_mv is used as the pipeline transform. It will contain the
 * concatenated product. If not, the model, view or VDC is selected as
 * the pipeline transform.
 *
 ****/
static void
pipeline_context(ctx, trans)
/*    --needs--			 */
FAST	CONTEXT	ctx;
FAST	TRANSFORM trans;
{
/*    --uses--                   */
extern	TRANSFORM sh_identity_trans;
FAST	CTX_pipeline val = Get_Context(ctx, CTX_PIPELINE);
FAST	int	mode;
FAST	SCREEN	lgscr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR	fbc = SCR_FBC(lgscr);


	if (Get_Obj(ctx, OBJ_CLASS_TYPE) !=
	    Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE))
	   {
	      Set_Obj(ctx, OBJ_CLASS_TYPE,
	    	  Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE));
	      Pipeline_Context(ctx, trans);
	      return;
	   }
	mode = CTM_CONSTRUCT;
/*
 * If we are selecting a particular transform and it is part of the
 * pipeline, set its mode appropriately
 * We need to set SCR_ctx here because SCR_mv_rend gets changed.
 * When we render the path, we depend on this value.
 */
	SCR_ctx(lgscr) = ctx;
	if (trans)
	  {
	   trans->trans_ctx = ctx;
	   if (Get_Obj(trans, OBJ_CLASS_TYPE) != Get_Obj(ctx, OBJ_CLASS_TYPE))
	      Set_Obj(trans, OBJ_CLASS_TYPE, Get_Obj(ctx, OBJ_CLASS_TYPE));
	   if (!(trans->trans_select & val))	/* not part of pipeline */
	      return;
	   Update_Path(ctx->CTX_PATH, ctx);
	   trans->trans_val_func = ((RND_FUNC *)
		Get_Screen(lgscr, SCR_TRANS_FUN))[val &
		(CTX_APPLY_MODEL | CTX_APPLY_VIEW |
		 CTX_APPLY_VDC | CTX_APPLY_CLIP)];
	   INVALIDATE_PIPELINE(ctx,TRANS);	/* force validation */
	   INVALIDATE_PIPELINE(ctx,CLIP);	/* force validation */
	   trans->trans_mode |= CTM_CONSTRUCT;	/* mark for construction */
	   return;
	  }

/*
 * No transforms selected for construct or render.
 * Use identity transform for both. 
 */
	INVALIDATE_PIPELINE(ctx,TRANS);		/* force validation */
/*
 * No transform selected - reset entire pipeline
 */
/*
 * Simple code for view transform only case (no view clipping, model or vdc)
 */
	if (ctx->CTX_VIEW_TRANSFORM)
	   if (val & CTX_APPLY_VIEW)
	     {
	      Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, mode);
	      trans = ctx->CTX_VIEW_TRANSFORM;
	     }
	   else
	     {
	      Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, 0);
	      ctx->ctx_ctm = sh_identity_trans;
	      return;
	     }
	else
	  {
           ctx->ctx_ctm = sh_identity_trans;
	   LEGO_VDC_DIS(fbc);
	   ASSIGN_TRANS_PT(lgscr, fbc, LEGO_MV_RD_LOC);
	   sh_lg_load_ident(lgscr, LEGO_XREND_LOC);
	   return;
	  }
/*
 * Mark the pipeline transform by setting the validation funtion and mode.
 */
	trans->trans_val_func = ((RND_FUNC *)
		Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_TRANS_FUN))
		[ctx->CTX_PIPELINE &
		(CTX_APPLY_MODEL | CTX_APPLY_VIEW |
		 CTX_APPLY_VDC | CTX_APPLY_CLIP)];
	ctx->ctx_ctm = trans;
	trans->trans_ctx = ctx;
	trans->trans_mode |= CTM_PIPELINE;
}


/****
 *
 * Install_Context(ctx)
 * Internal operation that establishes how immediate mode macros will
 * render using any immediate mode context.  The contents of this routine
 * are a superset of sh_lg_Path_Raster except that the rendering pipeline
 * is never called.  The routine should be kept in sync with changes to
 * sh_lg_Path_Raster.
 *
 ****/
static void
install_context(ctx)
/*    --needs--			 */
FAST	CONTEXT	ctx;
{
	RASTER	ras = ctx->CTX_RASTER;
	Unsgn8	how = CTX_RENDER_FLUSH | PATH_DISP_CUR;
FAST	RND_FUNC *rnd_func;
FAST	Unsgn16	disp, pipe;
	Unsgn8	empty = 0, pathfg = 0;
	SHAPE	clip;
	int	mark;
	int	pathofs;
	DeclareVars;

	if (!Get_Context(ctx, CTX_EMPTY))
	    Display_Context(ctx, CTX_RENDER_FLUSH);

	if (Get_Obj(ctx, OBJ_CLASS_TYPE) != Get_Obj(ras, OBJ_CLASS_TYPE))
	  {
	    Set_Obj(ctx, OBJ_CLASS_TYPE, Get_Obj(ras, OBJ_CLASS_TYPE));
	    Install_Context(ctx);
            return;
	  }

	Lock_Cursor;				/* lock out cursor updates */
	wg_lock(ras);				/* lock if grabbed window */
	ValidateCtx(ctx);			/* switch context if needed */
	clip = Clip_Raster(ras, ctx);		/* validate clip */
	sh_imm_status = USE_PATH;		/* default to paths */
	sh_imm_ctx = ctx;
	sh_imm_ras = ras;
	sh_imm_tec = (Sgn32 *)fbc;

	if (clip && !Get_Shape(clip, SHAPE_RECT))
	  {
	    sh_imm_status = USE_PATH;
	    goto exit;
	  }	    
	pipe = ctx->ctx_pipe_type;		/* which pipeline? */
	InitRenderAttrs;			/* init basic attrs */
	switch (PATH_DISP_IMM | pipe | how & (PATH_DISP_CUR | CTX_RENDER))
       {
/*
 * No rendering, just validate and exit
 */
	default:
	VALIDATE_RENDER(ctx);
	goto exit;

/*
 * Immediate mode vectors
 */
	case CTX_RENDER | PATH_DISP_VEC | PATH_DISP_IMM:
	case CTX_RENDER | PATH_DISP_VEC | PATH_DISP_IMM | PATH_DISP_CUR:
	VALIDATE_RENDER(ctx);			/* validate RTM */
	if (!clip) goto exit;			/* nothing visible? */
	sh_imm_status = USE_TEC;
	goto vec;
/*
 * Immediate mode areas
 */
	case CTX_RENDER | PATH_DISP_AREA | PATH_DISP_IMM:
	case CTX_RENDER | PATH_DISP_AREA | PATH_DISP_IMM | PATH_DISP_CUR:
	VALIDATE_RENDER(ctx);			/* validate RTM */
	if (!clip) goto exit;			/* nothing visible? */
	sh_imm_status = USE_TEC;
	goto area;
/*
 * Immediate mode outlines
 */
	case CTX_RENDER | PATH_DISP_OUTL | PATH_DISP_IMM:
	case CTX_RENDER | PATH_DISP_OUTL | PATH_DISP_IMM | PATH_DISP_CUR:
	VALIDATE_RENDER(ctx);			/* validate RTM */
	if (!clip) goto exit;			/* nothing visible? */
	sh_imm_status = USE_PATH;
	goto outl;
/*
 * Vector Pipeline (thin, solid vectors and curves)
 * Initializes: FB_hol_close, FB_hol_move
 * If the path does not contain PATH_CLOSE or PATH_CLOSE_SUB, 
 * an optimized vector pipeline is used that does not check for closure.
 */
vec:	ValidateDisp;
	VecSetup;
	break;
/*
 * Current path, render as area
 * If we are applying the pipeline at path construction time,
 * transform any points that may have been added since the path was
 * last updated. path_mark is the offset of the last transformed point.
 */

/*
 * Area Pipeline (filled area)
 */
area:	ValidateDisp;
	AreaSetup;
	break;
/*
 * Current path, render as outline
 * If we are applying the pipeline at path construction time,
 * transform any points that may have been added since the path was
 * last updated. path_mark is the offset of the last transformed point.
 */
outl:
	ValidateDisp;
	goto vec;
       }
/*
 * Complete Lego Setup
 */
	LEGO_LOAD_MV_LOC(SCR_mv_rend(lgscr), fbc);
	SCR_ras_ofs_on(lgscr) = 1;
	FBC_ST_RASOFFXY(fbc, FB_xoff, FB_yoff);
	LEGO_AUTOLOAD_EN(fbc);
exit:
	wg_unlock(ras);			/* unlock grabbed window */
	Unlock_Cursor;			/* unlock cursor updates */
	Set_Context_Error(ctx); {}

}



/****
 *
 * LEGO Function Dispatch Tables
 *
 ****/
	CLASS_OPER sh_Ops_Ctx_cg6[CTX_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set_i */
		NULL,		/* set_f */
		NULL,		/* print */
(CLASS_OPER)	copy_context,
		NULL,		/* extend */
		NULL,		/* winview */
(CLASS_OPER)	pipeline_context,
(CLASS_OPER)	install_context,

};

