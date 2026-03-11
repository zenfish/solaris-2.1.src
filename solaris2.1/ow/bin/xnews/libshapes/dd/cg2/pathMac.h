#ident "@(#)pathMac.h	23.7 91/11/15 LIBSHAPES_DD_CG2 SMI"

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
 * CG2 Path Raster Macros
 * Used to define the device-dependent parts of the
 * generic Path_Raster routine
 *
 */

#include "di/cmap.h"
#include <sys/types.h>
#ifdef SYSV
#include <sys/memreg.h> 
#include <sys/cg2reg.h>
#else
#include <pixrect/memreg.h> 
#include <pixrect/cg2reg.h>
#endif
#include "ras.h"
#include "sh_CURSOR.h"

#define	PathRaster	sh_cg2_Path_Raster
#define	DeclareVars	extern PATH_POINT *sh_fb_curve_disp();

/*
 * InitRenderAttrs
 * Initialize global rendering information, pen position in screen coords
 *
 * ctx_draw_disp accumulates CTX_ROP, CTX_PLANE_ENABLE and CTX_FILL_STYLE
 * attributes as a set of bits which can be used to index into the
 * rendering dispatch tables. (from the SCR_RND_FUN table in the SCREEN
 * object associated with the raster we are rendering into
 *
 * Texture/Stippled/Opaque Stippled setup:
 * if foreground color and background color are identical
 * and opaque stippling is selected force fill style
 * to use solid fill.
 * if foreground color is 0 and we are either
 * opaque stippling or stippling then reverse source rop
 */

#define	InitRenderAttrs \
	FB_rop = ctx->CTX_ROP;						\
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;		\
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));	\
        FB_xorg = fracti(ras->RAS_ORG.x);				\
	FB_yorg = fracti(ras->RAS_ORG.y);				\
	FB_curve_pipe = sh_fb_curve_disp;				\
        FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES); \
        FB_area_style = ctx->CTX_AREA_STYLE;				\
	if (FB_fill_style = ctx->CTX_FILL_STYLE)			\
	  {								\
           FB_fill_style &= CTX_FILL_STIPPLED;				\
	   FB_fill_raster = ctx->CTX_FILL_RASTER;			\
	   FB_fill_origin = ctx->CTX_FILL_ORG;				\
	   FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));\
	  }

/* 
 * CheckFlush 
 * Check for flush 
 */ 
#define CheckFlush

/*
 * ValidateCtx(ctx)
 * Valicate context, switch if necessary
 */
#define ValidateCtx(ctx) FB_ctx = ctx
 
/*
 * Vector Pipeline (thin, solid vectors and curves with CTX_SHADE_OFF closure)
 * Uses: RenderLine, RenderCurve, RenderShape
 *
 *		RECT/SHAPE
 * Shape	table[fillstyle,rop,pe]
 * Line		table[fillstyle,shade]
 * Curve	function
 * Pgon		NULL
 *
 * Can render thin vectors clipped to an arbitrary shape
 * solid filled with a color (no line style, may not be dashed or thick)
 */
#define	VecSetup							\
	if (clip)							\
	    CHK_CURSOR_DEV(ras,clip->SHAPE_YMIN,clip->SHAPE_YMAX,	\
			   clip->SHAPE_XMIN,clip->SHAPE_XMAX);		\
	Init_CG2_for_Pixels(ras, FB_attrs);				\
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
		Get_Screen(ras->ras_screen, SCR_STROKE_FUN);		\
	if (ctx->CTX_LINE_STYLE)					\
	  {								\
	   FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));\
	   if (ctx->CTX_LINE_PATTERN->PAT_SPACE != PAT_SPACE_USER) {	\
	      rnd_func = (ras->ras_shape_clip * RND_OPERS) +		\
		     Get_Screen(ras->ras_screen, SCR_DASH_FUN);		\
              {								\
                PATTERN     tDashPat;					\
                int         tDashOff;					\
  	        tDashPat = Get_Context(ctx, CTX_LINE_PATTERN);		\
  	        tDashOff = (int)Get_Pat(tDashPat, PAT_OFFSET);		\
  	        FB_dash_offset = tDashOff;				\
  	        FB_dash_pat = (fract *)Get_Pat(tDashPat, PAT_DATA);	\
	      }								\
 	      FB_dash_idx = 0;						\
 	   }								\
	  }								\
	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	FB_rnd_line = ((RND_FUNC **) rnd_func) [RND_Line]		\
		[(int) ctx->CTX_FILL_STYLE]

/*
 * Area Pipeline (filled area)
 * Uses: RenderPgon, RenderCurve, RenderShape
 * Initializes: polygon edge table
 *
 *		RECT/SHAPE
 * Shape	table[fillstyle,rop,pe]
 * Line		NULL
 * Curve	function
 * Pgon		table[fillstyle,shade][# edges - 3]
 */
#define	AreaSetup \
	rnd_func = (ras->ras_shape_clip * RND_OPERS) +			\
		Get_Screen(ras->ras_screen, SCR_FILL_FUN);		\
	FB_rnd_pgon = ((RND_FUNC **) rnd_func)[RND_Pgon]		\
		[(int) ctx->CTX_FILL_STYLE];				\
	FB_rnd_shape = ((RND_FUNC **) rnd_func)				\
		[RND_Shape] [ctx->ctx_draw_disp];			\
	if (empty)							\
	  {								\
	   wg_unlock(ras);						\
	   Unlock_Cursor;						\
	   return;							\
	  }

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
 * RenderPath
 * Call path rendering routine
 * Restore pen position
 */
#define	RenderPath \
	FB_pen.x = ctx->CTX_RASTER_PEN.x + FB_xorg;			\
	FB_pen.y = ctx->CTX_RASTER_PEN.y + FB_yorg;			\
	(*(((PATH_FUNC *) Get_Screen(ras->ras_screen, SCR_PATH_FUN))	\
	[(FB_pipe_type = pipe) >> 1])) (ctx, path->path_data);		\
	ctx->CTX_RASTER_PEN.x = FB_pen.x - FB_xorg;			\
	ctx->CTX_RASTER_PEN.y = FB_pen.y - FB_yorg;			\
	CG2_Ctrl_Reg(ras->RAS_DATA)->ppmask.reg = 255

/*
 * OutlSetup
 * Set up for wide lines. If wide/dashed lines involve a render-time
 * transformation, this has been previously applied during the
 * widening/dashing step. Dispatch is set up to turn off transformations.
 */
#define OutlSetup
