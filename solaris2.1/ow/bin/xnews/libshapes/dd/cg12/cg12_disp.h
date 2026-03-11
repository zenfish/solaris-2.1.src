#ident "@(#)cg12_disp.h	1.13 91/07/09 SHAPES/CG12 SMI"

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


#ifndef	SH_NO_DEPTH32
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
extern	void	sh_mem_STRS_8pd(); 	/* stipple shape ROP_DRAW */
extern	void	sh_mem_STRS_8pg(); 	/* stipple shape ROP_GENERIC */
extern	void	sh_mem_TXRS_8_d(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_8_g(); 	/* texture/opaque stipple ROP_GENER */
extern	void	sh_mem_TXRS_8pd(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_8pg(); 	/* texture/opaque stipple ROP_GENER */


#ifndef	SH_NO_GLYPHS
extern	void	sh_mem_FLGLs___(); 	/* solid filled glyph */
extern	void	sh_mem_STGLs___(); 	/* stippled glyph */
extern	void	sh_mem_TXGLs___(); 	/* texture glyph */
#endif	/* SH_NO_GLYPHS */
#ifdef EGRET_GLYPH_ACCELERATION
extern  void    sh_cg12_fillglyph();
#endif

extern  void    m32_cprs();

extern 	void	sh_fb_A2Ds();
extern 	void	sh_fb_T2Ds();
extern 	void	sh_fb_Q2Ds();
extern  void	sh_fb_render_curve_2d();
extern  void	sh_fb_edge_curve_2d();
extern 	void	sh_fb_Vect();
extern 	void	sh_fb_Dash_Vect();
extern 	void	sh_fb_L2Ds();
extern	void	sh_fb_curve_disp();
extern 	void	sh_fb_Area_Shape();
extern 	void	sh_fb_Quad_Shape();
extern 	void	sh_fb_Triangle_Shape();
#ifdef EGRET_ACCELERATION
extern  void    sh_cg12_L2Ds();
extern  void    sh_cg12_fillpgon();
extern  void    sh_cg12_FLRS();
extern  void    sh_cg12_STRS();
extern	void	sh_cg12_CPRS();    /* copy raster ROP_DRAW */
extern	void	sh_cg12_CPRS();    /* copy raster ROP_GENERIC */
extern	void	sh_cg12_CPRS();    /* copy raster PLANE_ENABLE/ROP_DRAW */
extern	void	sh_cg12_CPRS();    /* copy raster PLANE_ENABLE/ROP_GENER*/
extern  void    sh_cg12_CPRS();
extern  void    sh_cg12_CPRS();
extern  void    sh_cg12_CPRS();
#else
extern	void	sh_mem_CPRS_8_d(); 	
extern	void	sh_mem_CPRS_8_g(); 	
extern	void	sh_mem_CPRS_8pd(); 	
extern	void	sh_mem_CPRS_8pg(); 	
#endif
extern  void    sh_cg12_ZBUF_CPRS();
#define sh_fb_A3DF      sh_fb_Area_Shape 
#define sh_fb_A3DFs     sh_fb_A2Ds

/*
 * Dispatch Tables
 */

static	RND_FUNC	vec[] = {
#ifdef EGRET_ACCELERATION_LINES
	sh_cg12_L2Ds,
#else
	sh_fb_Vect,
#endif
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,	};

static	RND_FUNC	dash[] = {
	sh_fb_Dash_Vect,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,	};

static	RND_FUNC	fill_shape[] = {
#ifdef	EGRET_ACCELERATION
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
#else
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
#endif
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

static	RND_FUNC	m8_fill_shape[] = {
#ifdef	EGRET_ACCELERATION
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
	sh_cg12_FLRS,
#else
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
#endif
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_TXRS_8_d,
	sh_mem_TXRS_8pd,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_TXRS_8_d,
	sh_mem_TXRS_8pd,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	sh_mem_TXRS_8_g,
	sh_mem_TXRS_8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_STRS_8pd,
	sh_mem_STRS_8pd,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
	sh_mem_STRS_8pg,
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
#ifdef EGRET_ACCELERATION
static	RND_FUNC	m8_stroke_fun[] = {
	DISPATCH_CAST(m8_fill_shape),    /* stroke clipped to rectangle */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(m8_fill_shape),    /* stroke clipped to a shape */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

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

static	RND_FUNC	m8_fill_fun[] = {
	DISPATCH_CAST(m8_fill_shape),   /* area clipped to rectangle */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_rect),
	NOT_VALID,
	
	DISPATCH_CAST(m8_fill_shape),   /* area clipped to shape */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_shape),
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
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID };


/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching.
 */
static	RND_FUNC	m8_copy_fun[] = { 
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,
	sh_cg12_CPRS,	
	sh_cg12_CPRS,
	sh_cg12_CPRS,	
	sh_cg12_CPRS,
	sh_cg12_CPRS,	
	sh_cg12_CPRS,
	sh_cg12_CPRS,	
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID };

#endif
static	RND_FUNC	zbuf_copy_fun[] = {
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	sh_cg12_ZBUF_CPRS,
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID,	
	NOT_VALID };

static	RND_FUNC	glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
#ifdef EGRET_GLYPH_ACCELERATION
	sh_cg12_fillglyph,
#else
	sh_mem_FLGLs___,
#endif
	sh_mem_TXGLs___,		
	sh_mem_TXGLs___,		
	sh_mem_STGLs___,
#else	/* SH_NO_GLYPHS */
  	NOT_VALID,
#endif	/* SH_NO_GLYPHS */
	};
#endif	/* SH_NO_DEPTH32 */
