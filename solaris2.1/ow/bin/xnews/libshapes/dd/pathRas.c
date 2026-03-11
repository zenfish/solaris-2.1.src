#ident "@(#)pathRas.c	23.8 91/07/07 LIBSHAPES/DD SMI"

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
 *	@@@@    @@@   @@@@@  @   @  @@@@    @@@    @@@@
 *	@   @  @   @    @    @   @  @   @  @   @  @
 *	@@@@   @@@@@    @    @@@@@  @@@@   @@@@@   @@@
 *	@      @   @    @    @   @  @  @   @   @      @
 *	@      @   @    @    @   @  @   @  @   @  @@@@
 *
 *	Template for framebuffer Path_Raster routine
 *
 ****/
#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/path.h"
#include "di/cmap.h"
#include "di/fb_ctx.h"
#include "pathMac.h"

#define	PATH_DISP_VEC	FB_PIPE_VEC
#define	PATH_DISP_AREA	FB_PIPE_AREA
#define	PATH_DISP_OUTL	FB_PIPE_OUTL

/* This file is used to generate others - and these others may use */
/* fracti */
#ifdef NEWSHAPE
#undef fraction                /* to avoid fracti() being disabled */
#define fraction(num, denom)  ((num<<16)/denom)
#undef fracti
#define fracti(x) (x)
#endif

/****
 *
 * Path_Raster(ras, path, ctx, how)
 * Generic template for routine to display path on raster.
 *
 * Calling conventions:
 *   how has following bits:
 *	CTX_RENDER	render path
 *	CTX_FLUSH	flush internal buffers
 *	PATH_DISP_CUR	current path of given context
 *   path->path_disp has following bits:
 *	PATH_DISP_IMM	immediate mode
 *	PATH_DISP_FROZ	frozen path
 *
 * Display_Context calls as follows:
 *	Path_Raster(ctx->CTX_RASTER, ctx->CTX_PATH, ctx, how | PATH_DISP_CUR)
 * Display_Path calls as follows:
 *	Path_Raster(ctx->CTX_RASTER, path, ctx, how)
 *
 * Steps in rendering path:
 * 1. Process path (check for empty, immediate mode, etc.)
 * 2. Validate clip shape, transform
 * 3. Initialize rendering attributes
 * 4. Select raster drawing set routines needed by pipeline
 * 5. Display path
 *
 * The raster drawing set is chosen based on pipeline and
 * clip shape. Pipelines are:
 *
 *      FB_CLIP_SHAPE	clip to non-rectangular region
 *	FB_PIPE_VEC	vector drawing set
 *	FB_PIPE_AREA	area drawing set
 *	FB_PIPE_OUTL	outline drawing set
 *
 * Each pipeline selects the particular raster drawing functions it
 * intends to call based on the context and raster attributes.
 * Only pointers to those functions called by the specific pipeline
 * are validated. The setup code in Path_Raster MUST correspond to
 * the raster drawing set table organization for the screen that
 * the raster belongs to. This code is for generic framebuffers.
 *
 * A set of macros are defined to customize this template for
 * a particular device.
 *
 *	PathRaster		External name of the routine
 *	DeclareVars		Declare device-specific variables
 *	ValidateCtx		Validate context attributes
 *	ValidateDisp		Validate path render dispatch
 *	InitRenderAttrs		Initialize rendering attributes
 *	VecSetup		Set up for thin vector pipeline
 *	AreaSetup		Set up for area pipeline
 *	OutlSetup		Set up for outlines (fat/dashed)
 *	RenderPath		call path traversal pipeline
 *
 ****/
extern PATH sh_path_temp;

PathRaster(ras, path, ctx, how)
/*    --needs--		 */
	RASTER	ras;	/* INP raster */
FAST	PATH	path;	/* INP path to display */
FAST	CONTEXT ctx;	/* INP context to display in */
	Unsgn8	how;	/* INP current path, render and/or flush? */
{
FAST	RND_FUNC *rnd_func;
FAST	Unsgn16	disp, pipe;
	Unsgn8	empty = 0, pathfg;
	SHAPE	clip;
	int	mark;
	int	pathofs;
	DeclareVars;

#ifdef	DEBUG
	if (sh_dbg > 1) Print_Path(path);
#endif
	Lock_Cursor;				/* lock out cursor updates */
	wg_lock(ras);				/* lock if grabbed window */
	pathfg = path->path_flags;		/* save flags */
	ValidateCtx(ctx);			/* switch context if needed */
	clip = Clip_Raster(ras, ctx);		/* validate clip */
	pipe = ctx->ctx_pipe_type;		/* which pipeline? */
	InitRenderAttrs;			/* init basic attrs */
	switch (path->path_disp | pipe | (how & (PATH_DISP_CUR | CTX_RENDER)))
       {
/*
 * No rendering, just validate and exit
 */
	default:
	VALIDATE_RENDER(ctx);
	goto exit;

/*
 * If the path is a frozen copy, unfreeze it before smashing in
 * the PATH_END opcode (possibly blasting some data in another
 * copy of the path). A frozen path cannot be empty.
 */
	case CTX_RENDER | PATH_DISP_VEC | PATH_DISP_FROZ:
	case CTX_RENDER | PATH_DISP_VEC | PATH_DISP_FROZ | PATH_DISP_CUR:
	if ((Get_Path(path, path_start) + path->path_cur)->b.t != PATH_END)
#ifndef	ADD_OOM_CHECKS
	   Extend_Path(path, 0);
#else
	   if(!(Extend_Path(path, 0))) goto exit;
#endif	ADD_OOM_CHECKS
	goto dp_vec;

	case CTX_RENDER | PATH_DISP_AREA | PATH_DISP_FROZ:
	case CTX_RENDER | PATH_DISP_AREA | PATH_DISP_FROZ | PATH_DISP_CUR:
	if ((Get_Path(path, path_start) + path->path_cur)->b.t != PATH_END)
#ifndef	ADD_OOM_CHECKS
	   Extend_Path(path, 0);
#else
	   if (!(Extend_Path(path, 0))) goto exit;
#endif	ADD_OOM_CHECKS
	goto dp_area;

	case CTX_RENDER | PATH_DISP_OUTL | PATH_DISP_FROZ:
	case CTX_RENDER | PATH_DISP_OUTL | PATH_DISP_FROZ | PATH_DISP_CUR:
	if ((Get_Path(path, path_start) + path->path_cur)->b.t != PATH_END)
#ifndef	ADD_OOM_CHECKS
	   Extend_Path(path, 0);
#else
	   if (!(Extend_Path(path, 0))) goto exit;
#endif	ADD_OOM_CHECKS
	goto dp_outl;
/*
 * Called from Display_Path; several cases:
 *  1. The display context has immediate mode path (which cannot be the
 *     displayed path). It is flushed.
 *  2. Displayed path is the current path. Just treat it as if it
 *     came from Display_Context (go to cur_xxx).
 *  3. Displayed path is current path of some context (not the
 *     display context). Transform the untransformed coordinates
 *     if necessary.
 */
	case CTX_RENDER | PATH_DISP_VEC:
	if (path->path_ctx)
	  {
	   ctx = path->path_ctx;
	   goto cur_vec;
	  }
dp_vec:	VALIDATE_RENDER(ctx);
	goto rnd_vec;

	case CTX_RENDER | PATH_DISP_AREA:
	if (path->path_ctx)
	  {
	   ctx = path->path_ctx;
	   goto cur_area;
	  }
dp_area:VALIDATE_RENDER(ctx);
	goto rnd_area;

	case CTX_RENDER | PATH_DISP_OUTL:
	if (path->path_ctx)
	  {
	   ctx = path->path_ctx;
	   goto cur_outl;
	  }
dp_outl:VALIDATE_RENDER(ctx);
	goto rnd_outl;
/*
 * Current path, render as vectors
 * If we are applying the pipeline at path construction time,
 * transform any points that may have been added since the path was
 * last updated. path_mark is the offset of the last transformed point.
 */
	case CTX_RENDER | PATH_DISP_VEC | PATH_DISP_CUR:
cur_vec:
	VALIDATE_PIPELINE(ctx);
	if ((path->path_cur = Get_Context(ctx, ctx_path_size)) >
	     path->path_mark)
	  {
	   mark = path->path_mark;
	   path->path_mark = path->path_cur;
	   Path_Transform(ctx->ctx_ctm, path, mark);
	  }
	ctx = FB_ctx;
rnd_vec:
	if (!clip || (path->path_cur == 0)) goto exit;
/*
 * Vector Pipeline (thin, solid vectors and curves)
 * Initializes: FB_hol_close, FB_hol_move
 * If the path does not contain PATH_CLOSE or PATH_CLOSE_SUB, 
 * an optimized vector pipeline is used that does not check for closure.
 */
vec:	ValidateDisp;
	VecSetup;
	if (pathfg & PATH_HAS_CLOSE)
	  {
	   pipe |= FB_PIPE_HOL;			/* use hollow pipeline */
	   FB_hol_close = HOL_ON;		/* initial state */
	   *((PATH_POINT *) &FB_hol_move) = *((PATH_POINT *) &FB_pen);
	  }
	break;
/*
 * Current path, render as area
 * If we are applying the pipeline at path construction time,
 * transform any points that may have been added since the path was
 * last updated. path_mark is the offset of the last transformed point.
 */
	case CTX_RENDER | PATH_DISP_AREA | PATH_DISP_CUR:
cur_area:
	VALIDATE_PIPELINE(ctx);
	if ((path->path_cur = Get_Context(ctx, ctx_path_size)) >
	     path->path_mark)
	  {
	   mark = path->path_mark;
	   path->path_mark = path->path_cur;
	   Path_Transform(ctx->ctx_ctm, path, mark);
	  }
	ctx = FB_ctx;
rnd_area:
	if (!clip) goto exit;
	if (path->path_cur == 0) empty = 1;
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
	case CTX_RENDER | PATH_DISP_OUTL | PATH_DISP_CUR:
cur_outl:
	VALIDATE_PIPELINE(ctx);
	if ((path->path_cur = Get_Context(ctx, ctx_path_size)) >
	     path->path_mark)
	  {
	   mark = path->path_mark;
	   path->path_mark = path->path_cur;
	   Path_Transform(ctx->ctx_ctm, path, mark);
	  }
	ctx = FB_ctx;
rnd_outl:
       {
/* POINT_B2D is sufficient, since CTX_LINE_SIZE will never be too large */
	POINT_B2D width;
	int	  apply;

	if (!clip || (path->path_cur == 0)) goto exit;
outl:
	ValidateDisp;
	End_Path(path);
	apply = 0;
	pipe &= ~FB_PIPE_OUTL;
/*
 * Outline Pipeline (thick, patterned vectors and curves)
 * For thin, dashed outlines the path is rewritten in terms
 * of thin vectors and rendered via the vector pipeline FB_PIPE_VEC.
 * For thick outlines, the path is rewritten in terms of polygons
 * and rendered via the area pipeline FB_PIPE_AREA.  The decision on
 * whether an outline is thick or thin is made by transforming the
 * vector (1, 1) * line width into device space, and then examining the
 * length of the x and y projections.  If either are greater than 1.5,
 * then the outline is considered to be thick.  This is potentially
 * buggy, but seems to work for most transforms.
 */
	if (ctx->CTX_LINE_SIZE > 0)		/* outline is thick? */
	  {
	   sh_path_temp->path_ctx = NULL;	/* clear temp path */
	   width.t = PT_BIN2D | PT_REL;
	   width.x = width.y = ctx->CTX_LINE_SIZE;
	   if (ctx->ctx_ctm) Point_Transform(ctx->ctx_ctm, &width);
	   if (abs(width.x) < fraction(3, 2) &&
	       abs(width.y) < fraction(3, 2)) {
	      goto vec_apply;
	   }
	   apply = CTX_APPLY_LINE_STYLE | CTX_APPLY_LINE_SIZE;
	   pipe |= FB_PIPE_AREA;
	   if (path = Apply_Path(path, sh_path_temp, ctx, apply))
	      { OutlSetup; }
	   goto area;
	  }
vec_apply:
	if ( (ctx->CTX_LINE_STYLE != CTX_LINE_SOLID) &&
	     (ctx->CTX_LINE_PATTERN != NULL) ) {
	    apply = CTX_APPLY_LINE_STYLE;
	    if ( (ctx->CTX_LINE_PATTERN->PAT_SPACE != PAT_SPACE_USER)
	        && PathHasArcs(path) )
		apply |= CTX_APPLY_FLATNESS;
	}
	if (path = Apply_Path(path, sh_path_temp, ctx, apply))
	  { OutlSetup; }
	goto vec;
       }
       }
/*
 * Render the path and update the pen position
 */
	End_Path(path);
	RenderPath;
exit:
	CheckFlush;			/* check for flush */
	wg_unlock(ras);			/* unlock grabbed window */
	Unlock_Cursor;			/* unlock cursor updates */
#ifndef	ADD_OOM_CHECKS
	Set_Context_Error(ctx); {} }
#else
	Set_Context_Error(ctx); {} 
return(1);
}
#endif	ADD_OOM_CHECKS

