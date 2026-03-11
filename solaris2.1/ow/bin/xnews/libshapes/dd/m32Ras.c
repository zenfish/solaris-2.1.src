#ident "@(#)m32Ras.c	23.6 91/07/07 LIBSHAPES/DD SMI"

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
 *      @   @  @@@   @@@
 *      @@ @@     @     @
 *      @ @ @  @@@   @@@
 *      @   @     @ @
 *      @   @  @@@  @@@@
 *
 *	Depth 32 memory raster routines
 *
 ****/

#ifndef	SH_NO_DEPTH32
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"

#define NOT_VALID 		((RND_FUNC) NULL)
#define DISPATCH_CAST(a)	((RND_FUNC) a) 

/*
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape 		table[rop, pe]
 *	stroke_line		table[fillstyle]
 *	stroke_curve		function
 *	invalid
 *	pipe_curve		curve parsing pipeline
 *
 *	fill_shape 		table[fillstyle, rop, pe]
 *	fill_line		NULL
 *	fill_curve		function
 *	fill_pgon		table[shade][# edges - 3]
 *	pipe_curve		curve parsing pipeline
 *
 *	copy_raster		table[rop,pe]
 *
 *	glyph			table[fillstyle]
 */


/*
 * A Fillstyle Table is:
 *      2 bit table: {solid, texture, opaque_stippled, stippled}
 *      use Get_Context(ctx, CTX_FILL_STYLE) (masks off shade/depth bit) 
 *
 * A Fillstyle+Shape Table is:
 *      3 bit table: {solid, texture, opaque_stippled, stippled,
 *                    shade, shade,   shade,           shade    }
 *      bit 2 set to indicate shading or depth cueing
 *      use ctx->CTX_FILL_STYLE (includes shade/depth bit) 
 *
 * A Fillstyle+ROP+PE Table is:
 *      6 bit table: bit 0 = plane enable, bits 1-2 = ROP, bits 3-4 = fillstyle
 *      use ctx->ctx_draw_disp (fillstyle,ROP,PE in above format)
 */

extern	void	sh_mem_fill_shape();
extern	void	sh_mem_STRS_32pd(); 	/* stipple shape ROP_DRAW */
extern	void	sh_mem_STRS_32pg(); 	/* stipple shape ROP_GENERIC */
extern	void	sh_mem_TXRS_32_d(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_32_g(); 	/* texture/opaque stipple ROP_GENER */
extern	void	sh_mem_TXRS_32pd(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_32pg(); 	/* texture/opaque stipple ROP_GENER */

#ifndef	SH_NO_GLYPHS
extern	void	sh_mem_FLGLs___(); 	/* solid filled glyph */
extern	void	sh_mem_STGLs___(); 	/* stippled glyph */
extern	void	sh_mem_TXGLs___(); 	/* texture glyph */
#endif	/* SH_NO_GLYPHS */

extern	void	sh_mem_CPRS_32_d();	/* copy raster ROP_DRAW */
extern	void	sh_mem_CPRS_32_g();	/* copy raster ROP_GENERIC */
extern	void	sh_mem_CPRS_32pd();	/* copy raster PLANE_ENABLE/ROP_DRAW */
extern	void	sh_mem_CPRS_32pg();	/* copy raster PLANE_ENABLE/ROP_GENER*/

extern 	void	sh_fb_A2Ds();
extern 	void	sh_fb_T2Ds();
extern 	void	sh_fb_Q2Ds();
extern  void	sh_fb_render_curve_2d();
extern  void	sh_fb_edge_curve_2d();
extern 	void	sh_fb_Vect();
extern 	void	sh_fb_Dash_Vect();
extern 	void	sh_fb_L2Ds();
extern 	void	sh_fb_Area_Shape();
extern 	void	sh_fb_Quad_Shape();
extern 	void	sh_fb_Triangle_Shape();
extern	void	sh_fb_curve_disp();

#define sh_fb_A3DF      sh_fb_Area_Shape 
#define sh_fb_A3DFs     sh_fb_A2Ds


/*
 * Dispatch Tables
 */

static	RND_FUNC	vec[] = {
	sh_fb_Vect,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,	};

static	RND_FUNC	dash[] = {
	sh_fb_Dash_Vect,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,	};

static	RND_FUNC	fill_shape[] = {
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	sh_mem_fill_shape,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_TXRS_32_d,
	sh_mem_TXRS_32pd,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_TXRS_32_d,
	sh_mem_TXRS_32pd,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	sh_mem_TXRS_32_g,
	sh_mem_TXRS_32pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_STRS_32pd,
	sh_mem_STRS_32pd,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	sh_mem_STRS_32pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID	};		


/*
 * Area (polygon and curve-bounded region) dispatch table
 * sh_fb_Area_Shape	Fill area with color or texture and clip to a
 *			single rectangle
 * sh_fb_A2Ds		Fill area with color or texture, intersect with
 *			clip region (can be many rectangles)
 * sh_fb_A3DF		Flat shade area and clip to rectangle
 * sh_fb_A3DFs		Flat shade area and clip to complex region
 *			Flat shading is done by setting the color of the
 *			area and calling sh_fb_Area_Shape/sh_fb_A2Ds
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if shading is on.
 * In this case, the actual fill style is ignored.
 * This is a two level dispatch table. The first level of dispatching
 * is done in pathMac.h to select a polygon rendering routine based
 * on fill style and shading. The second level dispatching is done
 * right before the polygon is rendered to select a routine based
 * on the number of edges in the polygon.
 */
static	RND_FUNC	pgon_rect[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_Triangle_Shape,	/* triangle */
	sh_fb_Quad_Shape,	/* quad */
	sh_fb_Area_Shape,	/* general polygon */
	sh_fb_Area_Shape,	/* general polygon */
};

static	RND_FUNC	pgon_shape[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_T2Ds,	/* triangle */
	sh_fb_Q2Ds,	/* quad */
	sh_fb_A2Ds,	/* general polygon */
	sh_fb_A2Ds,	/* general polygon */
};


static	RND_FUNC	*area_rect[] = { /* fill style, shade dispatch */
	pgon_rect,		/* solid */
	pgon_rect,		/* texture */
	pgon_rect,		/* opaque stipple */
	pgon_rect,		/* stipple */
	};

static	RND_FUNC	*area_shape[] = { /* fill style, shade dispatch */
	pgon_shape,		/* solid */
	pgon_shape,		/* texture */
	pgon_shape,		/* opaque stipple */
	pgon_shape,		/* stipple */
	};

static	RND_FUNC	stroke_fun[] = {
	DISPATCH_CAST(fill_shape),    /* stroke clipped to rectangle */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),    /* stroke clipped to a shape */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

	
static	RND_FUNC	fill_fun[] = {
	DISPATCH_CAST(fill_shape),   /* area clipped to rectangle */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_rect),
	NOT_VALID,
	
	DISPATCH_CAST(fill_shape),   /* area clipped to shape */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_shape),
	sh_fb_curve_disp };

static	RND_FUNC	dash_fun[] = {
	DISPATCH_CAST(fill_shape),    /* dash clipped to rectangle */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),    /* dash clipped to a shape */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching.
 */
static	RND_FUNC	copy_fun[] = {
	sh_mem_CPRS_32_d,
	sh_mem_CPRS_32pd,
	sh_mem_CPRS_32_g,
	sh_mem_CPRS_32pg,
	sh_mem_CPRS_32_g,
	sh_mem_CPRS_32pg,
	sh_mem_CPRS_32_g,
	sh_mem_CPRS_32pg,
	sh_mem_CPRS_32_g,
	sh_mem_CPRS_32pg,
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID };


static	RND_FUNC	glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
	sh_mem_FLGLs___,
	sh_mem_TXGLs___,		
	sh_mem_TXGLs___,		
	sh_mem_STGLs___	};
#else	/* SH_NO_GLYPHS */
	NULL,
	NULL,		
	NULL,		
	NULL };
#endif	/* SH_NO_GLYPHS */

/****
 *
 * sh_scr_open_mem32
 * Memory framebuffer depth 32 open routine
 *
 ****/
SCREEN
sh_scr_open_mem32(name, scr)
/*    --needs--			 */
	char	*name;
FAST	SCREEN	scr;
{
extern	PATH_FUNC sh_fb_path_fun[];
extern	RND_FUNC sh_fb_rtm_fun[];
extern	CLASS_OPER sh_Ops_Cmap32[];

static	CLASS_DEF class_mem32[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },		/* SCREEN */
	{ 0, NULL },		/* RASTER */
	{ 0, sh_Ops_Cmap32 },	/* CMAP */
};

	if (!NewType_Class(SCR_DEV_MEM32, 0, class_mem32, 4))
	  {
	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
	scr->SCR_PHYS_DEV = SCR_DEV_MEM32;
	scr->SCR_VIRT_DEV = SCR_DEV_MEM32;
	scr->SCR_DEPTH = 32;
	scr->scr_depth_index = RAS_DEPTH_32;
	scr->SCR_MAX_PLANE_MASK = 16777215;
	scr->SCR_DEV_FD = -1;
	scr->SCR_CMAP_SIZE = 256;
	scr->SCR_PATH_FUN = sh_fb_path_fun;
	scr->SCR_TRANS_FUN = sh_fb_rtm_fun;
	scr->SCR_STROKE_FUN = stroke_fun;
	scr->SCR_DASH_FUN = dash_fun;
	scr->SCR_FILL_FUN = fill_fun;
	scr->SCR_COPY_FUN = copy_fun;
	scr->SCR_GLYPH_FUN = glyph_fun;
	return (scr);
}
#endif	/* SH_NO_DEPTH32 */
