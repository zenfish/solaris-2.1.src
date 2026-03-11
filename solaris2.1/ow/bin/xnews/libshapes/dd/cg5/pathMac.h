/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 * @(#)pathMac.h	1.14 1/9/90 Copyright 1988 Sun Micro
 *
 * PATH_MAC.H - Path Raster Macros
 *
 * Used to define the device-dependent parts of the
 * generic Path_Raster routine
 *
 ****/
#include "sh_CURSOR.h"
#include "gpx_misc.h"	/* MSM */

#define DeclareVars							\
	extern	PATH_POINT	*sh_fb_curve_disp();			
	Unsgn32	render_opt = GPX_VP_SCREEN;


/*
 * InitRenderAttrs
 * Initialize global rendering information, pen position in screen coords
 *
 * ctx_draw_disp accumulates CTX_ROP, CTX_PLANE_ENABLE and CTX_FILL_STYLE
 * attributes as a set of bits which can be used to index into the
 * rendering dispatch tables. (from the SCR_RND_FUN table in the SCREEN
 * object associated with the raster we are rendering into
 *
 * if foreground color and background color are identical
 * and opaque stippling is selected force fill style
 * to use solid fill.
 */
#ifndef NO_VIEW_CLIP
#define SET_CLIP_PLANE  FB_clip_planes = ctx->ctx_clip_planes  
#else 
#define SET_CLIP_PLANE 
#endif
extern  void    init_ras_cg5();
#define	InitRenderAttrs \
	/*								\
	 * if this is a new context, load everything			\
	 */								\
	if (cg5_ctx != ctx)						\
	    render_opt |= GPX_ATTR_MASK;				\
        FB_xorg = fracti(ras->RAS_ORG.x);				\
	FB_yorg = fracti(ras->RAS_ORG.y);				\
	FB_curve_pipe = sh_fb_curve_disp;				\
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);	\
	FB_rop = ctx->CTX_ROP;						\
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;		\
	FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));		\
	SET_CLIP_PLANE;                                                 \
	if ((FB_fill_style = ctx->CTX_FILL_STYLE & 0x3) != 		\
	    CTX_FILL_SOLID)						\
	{	/* only get bg and fill data if non-solid */		\
	    FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));\
	    if ((FB_col == FB_bcol) && 					\
		FB_fill_style == CTX_FILL_OPAQUE_STIPPLED)		\
	    {	/* opaque stipple with fg = bg is same as solid */	\
		FB_fill_style = CTX_FILL_SOLID;				\
		render_opt |= GPX_FSTYLE;				\
	    }								\
	    else							\
	    {	/* texture and stipple case */				\
		FB_fill_style = ctx->CTX_FILL_STYLE & 0x3;		\
		FB_fill_raster = ctx->CTX_FILL_RASTER;			\
		FB_fill_origin = ctx->CTX_FILL_ORG;			\
	    }								\
	}								\
	FB_pen.x = ctx->CTX_RASTER_PEN.b.x + FB_xorg;			\
	FB_pen.y = ctx->CTX_RASTER_PEN.b.y + FB_yorg;			\
	init_rnd_attrs_cg5(ras,ctx,FB_attrs, render_opt, (SHAPE)NULL);

/*
 * CheckFlush
 * Check for flush
 */
#define	CheckFlush

/*
 * ValidateCtx(ctx)
 * Valicate context, switch if necessary
 */
#define	ValidateCtx(ctx)	FB_ctx = ctx

/*
 * Vector Pipeline (thin, solid vectors and curves with CTX_SHADE_OFF closure)
 * Uses: RenderLine, RenderCurve, RenderShape
 *
 *		RECT/SHAPE
 * Shape	table[fillstyle,rop,pe]
 * Line		function[fillstyle,shade]
 * Curve	function
 *
 * Can render thin vectors clipped to an arbitrary shape
 * solid filled with a color (no line style, may not be dashed or thick)
 */
#ifdef SH_SMALL
#define	VecSetup \
	if (clip)							\
	    CHK_CURSOR_DEV(ras, clip->SHAPE_YMIN, clip->SHAPE_YMAX,	\
		clip->SHAPE_XMIN,clip->SHAPE_XMAX);			\
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
                Get_Screen(ras->ras_screen, SCR_STROKE_FUN);		\
	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	FB_rnd_line = ((RND_FUNC **) rnd_func) [RND_Line]		\
		[(int) ctx->CTX_FILL_STYLE]
#else
#define	VecSetup \
	if (clip)							\
	    CHK_CURSOR_DEV(ras, clip->SHAPE_YMIN, clip->SHAPE_YMAX,	\
		clip->SHAPE_XMIN,clip->SHAPE_XMAX);			\
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
                Get_Screen(ras->ras_screen, SCR_STROKE_FUN);		\
	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	FB_rnd_line = ((RND_FUNC **) rnd_func) [RND_Line]		\
		[(int) ctx->CTX_FILL_STYLE |				\
		 (ctx->CTX_SHADE == CTX_SHADE_DEPTH) << 2]
#endif

/*
 * Area Pipeline (filled area)
 * Uses: RenderPgon, RenderCurve, RenderShape
 *
 *		RECT/SHAPE
 * Initializes: polygon edge table
 * Shape	table[fillstyle,rop,pe]
 * Line		NULL
 * Curve	function
 * Pgon		table[fillstyle,shade]
 */
#define	AreaSetup \
        if (empty) goto exit;                                           \
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
                Get_Screen(ras->ras_screen, SCR_FILL_FUN);		\
	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	FB_rnd_pgon = ((RND_FUNC ***) rnd_func) [RND_Pgon]		\
		[(int) ctx->CTX_FILL_STYLE];

#ifdef	NO_RTM
/*
 * ValidateDisp
 * Validate pipeline dispatch based on transform
 *
 * disp is used to select one of several path rendering routines
 * from the SCR_RND_PATH dispatch tables in the screen object
 * associated with the raster we are rendering into
 */
#define	ValidateDisp

/*
 * OutlSetup
 * Set up for wide lines. If wide/dashed lines involve a render-time
 * transformation, this has been previously applied during the
 * widening/dashing step. Dispatch is set up to turn off transformations.
 */
#define	OutlSetup

/*
 * RenderPath
 * Call path rendering routine
 * Restore pen position
 */
#define	RenderPath \
	FB_pen.x = ctx->CTX_RASTER_PEN.b.x + FB_xorg;			\
	FB_pen.y = ctx->CTX_RASTER_PEN.b.y + FB_yorg;			\
	(*(((PATH_FUNC *) Get_Screen(ras->ras_screen, SCR_PATH_FUN))	\
	[(FB_pipe_type = pipe) >> 1])) (ctx, path->path_data);		\
	ctx->CTX_RASTER_PEN.b.x = FB_pen.x - FB_xorg;			\
	ctx->CTX_RASTER_PEN.b.y = FB_pen.y - FB_yorg;			\

#else	/* NO_RTM */
/*
 * ValidateDisp
 * Validate pipeline dispatch based on transform
 *
 * disp is used to select one of several path rendering routines
 * from the SCR_RND_PATH dispatch tables in the screen object
 * associated with the raster we are rendering into
 */
#define	ValidateDisp \
	disp = (Get_Transform(ctx->ctx_trans_render, TRANS_TYPE) &	\
		(TRANS_3D | TRANS_FLT | TRANS_ROTATE | TRANS_SCALE)) |	\
		((ctx->ctx_pipe_disp & (FB_PIPE_CLIP & FB_PIPE_3D)) << 2)

/*
 * OutlSetup
 * Set up for wide lines. If wide/dashed lines involve a render-time
 * transformation, this has been previously applied during the
 * widening/dashing step. Dispatch is set up to turn off transformations.
 */
#define	OutlSetup disp = 0

/*
 * RenderPath
 * Call path rendering routine
 * Restore pen position
 */
#define	RenderPath \
	FB_pen.x = ctx->CTX_RASTER_PEN.b.x + FB_xorg;			\
	FB_pen.y = ctx->CTX_RASTER_PEN.b.y + FB_yorg;			\
	FB_pipe_disp = disp;						\
	(*(((RND_FUNC **) Get_Screen(ras->ras_screen, SCR_PATH_FUN))	\
	[(FB_pipe_type = pipe) >> 1][disp])) (ctx, path->path_data);	\
	ctx->CTX_RASTER_PEN.b.x = FB_pen.x - FB_xorg;			\
	ctx->CTX_RASTER_PEN.b.y = FB_pen.y - FB_yorg;			\

#endif	/* NO_RTM */
