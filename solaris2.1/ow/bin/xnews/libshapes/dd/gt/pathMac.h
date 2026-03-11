#ident "@(#)pathMac.h 1.11 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_PATHMAC_H
#define _LIBSHAPES_DD_GT_PATHMAC_H

/*
 * PATH_MAC.H - Path Raster Macros
 *
 * Used to define the GT dependant parts of the
 * Path_Raster routine, based on dd/pathMac.h
 */


#include "sh_CURSOR.h"

#define	PathRaster	sh_gt_Path_Raster
#define DeclareVars	extern PATH_POINT *sh_fb_curve_disp()

#define SET_CLIP_PLANE


#ifndef SH_NO_GT
extern void Init_GT_for_Rendering();
#else
#define Init_GT_for_Rendering(a1,a2)
#endif

/*
 * InitRenderAttrs
 * Initialize global rendering information, pen position in screen coords
 *
 * ctx_draw_disp accumulates CTX_ROP, CTX_PLANE_ENABLE and CTX_FILL_STYLE
 * attributes as a set of bits which can be used to index into the
 * rendering dispatch tables. (from the SCR_RND_FUN table in the SCREEN
 * object associated with the raster we are rendering into
 *
 */
#define	InitRenderAttrs \
	FB_rop = ctx->CTX_ROP;						\
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE &		\
		       Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK); \
	FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));		\
        FB_xorg = fracti(ras->RAS_ORG.x);				\
	FB_yorg = fracti(ras->RAS_ORG.y);				\
	FB_curve_pipe = sh_fb_curve_disp;				\
	FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;			\
	FB_area_style = ctx->CTX_AREA_STYLE;				\
	SET_CLIP_PLANE;							\
	if (FB_fill_style = ctx->CTX_FILL_STYLE)			\
	  {								\
           FB_fill_style &= CTX_FILL_STIPPLED;				\
	   FB_fill_raster = ctx->CTX_FILL_RASTER;			\
	   FB_fill_origin = ctx->CTX_FILL_ORG;				\
	   FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));	\
	  }

/*
 * CheckFlush
 * Check for flush
 */
#define	CheckFlush

/*
 * ValidateCtx(ctx)
 * Validate context, switch if necessary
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
#define	VecSetup \
	if (clip)							\
	    CHK_CURSOR_DEV(ras, clip->SHAPE_YMIN, clip->SHAPE_YMAX,	\
		clip->SHAPE_XMIN,clip->SHAPE_XMAX);			\
	Init_GT_for_Rendering(ras, FB_attrs);				\
	/* Rop is now loaded in Hardware, let generic code just draw */	\
	FB_rop = CTX_ROP_SRC;						\
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
                Get_Screen(ras->ras_screen, SCR_STROKE_FUN);		\
	if (ctx->CTX_LINE_STYLE)                                        \
	  {                                                             \
	   FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP,&(ctx->CTX_BACK_COLOR));\
	   if (ctx->CTX_LINE_PATTERN->PAT_SPACE != PAT_SPACE_USER)      \
	      rnd_func = (ras->ras_shape_clip * RND_OPERS) +            \
		     Get_Screen(ras->ras_screen, SCR_DASH_FUN);         \
              {								\
                PATTERN     tDashPat;					\
                int         tDashOff;					\
  	        tDashPat = Get_Context(ctx, CTX_LINE_PATTERN);		\
  	        tDashOff = (int)Get_Pat(tDashPat, PAT_OFFSET);		\
  	        FB_dash_offset = tDashOff;				\
  	        FB_dash_pat = (fract *)Get_Pat(tDashPat, PAT_DATA);	\
	      }								\
  	      FB_dash_idx = 0;						\
	  }                                                             \
 	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	FB_rnd_line = ((RND_FUNC **) rnd_func) [RND_Line]		\
		[(int) ctx->CTX_FILL_STYLE]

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
	if (empty) goto exit;						\
	Init_GT_for_Rendering(ras, FB_attrs);				\
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
                Get_Screen(ras->ras_screen, SCR_FILL_FUN);		\
	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	FB_rnd_pgon = ((RND_FUNC **) rnd_func) [RND_Pgon]		\
		[(int) ctx->CTX_FILL_STYLE];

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
#ifndef	SH_MONITOR
#define	RenderPath \
	FB_pen.x = ctx->CTX_RASTER_PEN.x + FB_xorg;			\
	FB_pen.y = ctx->CTX_RASTER_PEN.y + FB_yorg;			\
	(*(((PATH_FUNC *) Get_Screen(ras->ras_screen, SCR_PATH_FUN))	\
	[(FB_pipe_type = pipe) >> 1])) (ctx, path->path_data);		\
	ctx->CTX_RASTER_PEN.x = FB_pen.x - FB_xorg;			\
	ctx->CTX_RASTER_PEN.y = FB_pen.y - FB_yorg			\

#else	/* SH_MONITOR */
#define	RenderPath \
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	    "\nRenderPath c=%X t=%X p=%X pd=%X ",ctx,ctx->ctx_ctm,	\
		path,path->path_data);					\
	fprintf(sh_monitor_file,					\
	    "\n        r=%X pd=%2d rd=%X c=%X cd=%X ",ras,ras->RAS_DEPTH,\
		ras->RAS_DATA,ras->RAS_CMAP,ras->RAS_CMAP->cmap_data);	\
      }									\
	FB_pen.x = ctx->CTX_RASTER_PEN.x + FB_xorg;			\
	FB_pen.y = ctx->CTX_RASTER_PEN.y + FB_yorg;			\
	(*(((RND_FUNC *) Get_Screen(ras->ras_screen, SCR_PATH_FUN))	\
	[(FB_pipe_type = pipe) >> 1]) (ctx, path->path_data);		\
	ctx->CTX_RASTER_PEN.x = FB_pen.x - FB_xorg;			\
	ctx->CTX_RASTER_PEN.y = FB_pen.y - FB_yorg;			\
	ctx->CTX_RASTER_PEN.y = FB_pen.y - FB_yorg;			\
  }
#endif	/* SH_MONITOR */


#endif /* _LIBSHAPES_DD_GT_PATHMAC_H */
