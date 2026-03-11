#ident "@(#)smc_disp.h 1.14 91/07/08 LIBSHAPES_DD_SPAM SMI"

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


#ifndef _SMC_DISP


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
 *
 *
 *	spam_rop		Shapes rop code to SPAM rop mask table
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

extern	void	sh_smc_FLs_32();	/* filled shape */
extern	void	sh_smc_FLs_8();		/* filled shape */
extern	void	sh_smc_STs_32();	/* stippled shape */
extern	void	sh_smc_STs_8();		/* stippled shape */
extern	void	sh_smc_TXs_32();	/* textured shape */
extern	void	sh_smc_TXs_8();		/* textured shape */

extern	void	sh_smc_FLGLs_32(); 	/* filled glyph */
extern	void	sh_smc_FLGLs_8(); 	/* filled glyph */
extern	void	sh_smc_STGLs___(); 	/* stippled glyph */
extern	void	sh_smc_TXGLs_32(); 	/* texture glyph */
extern	void	sh_smc_TXGLs_8(); 	/* texture glyph */

extern  void    m32_cprs();

extern 	void	sh_fb_A2Ds();
extern 	void	sh_fb_T2Ds();
extern 	void	sh_fb_Q2Ds();
extern 	void	sh_fb_L2Ds();

extern  void	sh_fb_render_curve_2d();
extern  void	sh_fb_edge_curve_2d();
extern	PATH_POINT	*sh_fb_curve_disp();
extern 	void	sh_fb_Area_Shape();
extern 	void	sh_fb_Quad_Shape();
extern 	void	sh_fb_Triangle_Shape();
extern	void	sh_smc_CPs_32(); 	
extern	void	sh_smc_CPs_8(); 	
extern  void	sh_smc_L2Drg8();
extern  void	sh_smc_L2Dsg8();
extern  void	sh_smc_L2Drg32();
extern  void	sh_smc_L2Dsg32();
extern	void	sh_smc_L2R_lpatt_32();
extern	void	sh_smc_L2R_lpatt_32_rop();
extern	void	sh_smc_L2R_lsten_32();
extern	void	sh_smc_L2R_lsten_32_rop();
extern	void	sh_smc_L2R_lpatt_8();
extern	void	sh_smc_L2R_lpatt_8_rop();
extern	void	sh_smc_L2R_lsten_8();
extern	void	sh_smc_L2R_lsten_8_rop();
extern	void	sh_smc_L2S_lpatt_32();
extern	void	sh_smc_L2S_lpatt_32_rop();
extern	void	sh_smc_L2S_lsten_32();
extern	void	sh_smc_L2S_lsten_32_rop();
extern	void	sh_smc_L2S_lpatt_8();
extern	void	sh_smc_L2S_lpatt_8_rop();
extern	void	sh_smc_L2S_lsten_8();
extern	void	sh_smc_L2S_lsten_8_rop();
extern	void	sh_smc_L2R_lpatt_32_opt();
extern	void	sh_smc_L2R_lpatt_32_rop_opt();
extern	void	sh_smc_L2R_lsten_32_opt();
extern	void	sh_smc_L2R_lsten_32_rop_opt();
extern	void	sh_smc_L2R_lpatt_8_opt();
extern	void	sh_smc_L2R_lpatt_8_rop_opt();
extern	void	sh_smc_L2R_lsten_8_opt();
extern	void	sh_smc_L2R_lsten_8_rop_opt();
extern	void	sh_smc_L2S_lpatt_32_opt();
extern	void	sh_smc_L2S_lpatt_32_rop_opt();
extern	void	sh_smc_L2S_lsten_32_opt();
extern	void	sh_smc_L2S_lsten_32_rop_opt();
extern	void	sh_smc_L2S_lpatt_8_opt();
extern	void	sh_smc_L2S_lpatt_8_rop_opt();
extern	void	sh_smc_L2S_lsten_8_opt();
extern	void	sh_smc_L2S_lsten_8_rop_opt();
#define sh_fb_A3DF      sh_fb_Area_Shape 
#define sh_fb_A3DFs     sh_fb_A2Ds

/*
 * Dispatch Tables
 */

static	RND_FUNC	vec_rect8[] = {
	sh_smc_L2Drg8,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	};

static	RND_FUNC	vec_shape8[] = {
	sh_smc_L2Dsg8,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	};

static	RND_FUNC	vec_rect32[] = {
	sh_smc_L2Drg32,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	};

static	RND_FUNC	vec_shape32[] = {
	sh_smc_L2Dsg32,
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	sh_fb_L2Ds,		
	};

static	RND_FUNC	dash_rect32[] = {
   	sh_smc_L2R_lpatt_32,
	sh_smc_L2R_lsten_32,
	sh_smc_L2R_lpatt_32_rop,
	sh_smc_L2R_lsten_32_rop,
   	sh_smc_L2R_lpatt_32_opt,
	sh_smc_L2R_lsten_32_opt,
	sh_smc_L2R_lpatt_32_rop_opt,
	sh_smc_L2R_lsten_32_rop_opt };

static	RND_FUNC	dash_shape32[] = {
	sh_smc_L2S_lpatt_32,
	sh_smc_L2S_lsten_32,
	sh_smc_L2S_lpatt_32_rop,
	sh_smc_L2S_lsten_32_rop,
	sh_smc_L2S_lpatt_32_opt,
	sh_smc_L2S_lsten_32_opt,
	sh_smc_L2S_lpatt_32_rop_opt,
	sh_smc_L2S_lsten_32_rop_opt };

static	RND_FUNC	dash_rect8[] = {
	sh_smc_L2R_lpatt_8,
	sh_smc_L2R_lsten_8,
	sh_smc_L2R_lpatt_8_rop,
	sh_smc_L2R_lsten_8_rop,
	sh_smc_L2R_lpatt_8_opt,
	sh_smc_L2R_lsten_8_opt,
	sh_smc_L2R_lpatt_8_rop_opt,
	sh_smc_L2R_lsten_8_rop_opt };

static	RND_FUNC	dash_shape8[] = {
	sh_smc_L2S_lpatt_8,
	sh_smc_L2S_lsten_8,
	sh_smc_L2S_lpatt_8_rop,
	sh_smc_L2S_lsten_8_rop,
	sh_smc_L2S_lpatt_8_opt,
	sh_smc_L2S_lsten_8_opt,
	sh_smc_L2S_lpatt_8_rop_opt,
	sh_smc_L2S_lsten_8_rop_opt };


static	RND_FUNC	fill_shape32[] = {
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	sh_smc_FLs_32,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	sh_smc_TXs_32,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	sh_smc_STs_32,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID	};		

static	RND_FUNC	fill_shape8[] = {
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	sh_smc_FLs_8,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	sh_smc_TXs_8,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
	sh_smc_STs_8,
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

#ifndef	SH_SMALL
static	RND_FUNC	pgon_shade_rect[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_A3DF,	/* triangle */
	sh_fb_A3DF,	/* quad */
	sh_fb_A3DF,	/* general polygon */
	sh_fb_A3DF,	/* general polygon */
};

static	RND_FUNC	pgon_shade_shape[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_A3DFs,	/* triangle */
	sh_fb_A3DFs,	/* quad */
	sh_fb_A3DFs,	/* general polygon */
	sh_fb_A3DFs,	/* general polygon */
};
#endif

static	RND_FUNC	*area_rect[] = { /* fill style, shade dispatch */
	pgon_rect,		/* solid */
	pgon_rect,		/* texture */
	pgon_rect,		/* opaque stipple */
	pgon_rect,		/* stipple */
#ifndef SH_SMALL
	pgon_shade_rect,	/* shading */
	pgon_shade_rect,
	pgon_shade_rect,
	pgon_shade_rect,
#endif  
	};

static	RND_FUNC	*area_shape[] = { /* fill style, shade dispatch */
	pgon_shape,		/* solid */
	pgon_shape,		/* texture */
	pgon_shape,		/* opaque stipple */
	pgon_shape,		/* stipple */
#ifndef SH_SMALL
	pgon_shade_shape,	/* shading */
	pgon_shade_shape,
	pgon_shade_shape,
	pgon_shade_shape,
#endif  
	};
static	RND_FUNC	stroke_fun8[] = {
	DISPATCH_CAST(fill_shape8),    /* stroke clipped to rectangle */
	DISPATCH_CAST(vec_rect8),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp),

	DISPATCH_CAST(fill_shape8),    /* stroke clipped to a shape */
	DISPATCH_CAST(vec_shape8),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp) };

static	RND_FUNC	stroke_fun32[] = {
	DISPATCH_CAST(fill_shape32),    /* stroke clipped to rectangle */
	DISPATCH_CAST(vec_rect32),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp),

	DISPATCH_CAST(fill_shape32),    /* stroke clipped to a shape */
	DISPATCH_CAST(vec_shape32),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp) };

static	RND_FUNC	fill_fun8[] = {
	DISPATCH_CAST(fill_shape8),   /* area clipped to rectangle */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_rect),
	NOT_VALID,
	
	DISPATCH_CAST(fill_shape8),   /* area clipped to shape */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_shape),
	DISPATCH_CAST(sh_fb_curve_disp) };
	
static	RND_FUNC	fill_fun32[] = {
	DISPATCH_CAST(fill_shape32),   /* area clipped to rectangle */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_rect),
	NOT_VALID,
	
	DISPATCH_CAST(fill_shape32),   /* area clipped to shape */
	NOT_VALID,
	DISPATCH_CAST(sh_fb_edge_curve_2d),
	DISPATCH_CAST(area_shape),
	DISPATCH_CAST(sh_fb_curve_disp) };

static	RND_FUNC	dash_fun32[] = {
	DISPATCH_CAST(fill_shape32),    /* dash clipped to rectangle */
	DISPATCH_CAST(dash_rect32),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp),

	DISPATCH_CAST(fill_shape32),    /* dash clipped to a shape */
	DISPATCH_CAST(dash_shape32),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp) };

static	RND_FUNC	dash_fun8[] = {
	DISPATCH_CAST(fill_shape8),    /* dash clipped to rectangle */
	DISPATCH_CAST(dash_rect8),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp),

	DISPATCH_CAST(fill_shape8),    /* dash clipped to a shape */
	DISPATCH_CAST(dash_shape8),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	DISPATCH_CAST(sh_fb_curve_disp) };

/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching.
 */
static	RND_FUNC	copy_fun32[] = {
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
	sh_smc_CPs_32,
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
static	RND_FUNC	copy_fun8[] = { 
	sh_smc_CPs_8,
	sh_smc_CPs_8,
	sh_smc_CPs_8,
	sh_smc_CPs_8,	
	sh_smc_CPs_8,
	sh_smc_CPs_8,	
	sh_smc_CPs_8,
	sh_smc_CPs_8,	
	sh_smc_CPs_8,
	sh_smc_CPs_8,	
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID };

static	RND_FUNC	glyph_fun32[] = {
	sh_smc_FLGLs_32,
	sh_smc_TXGLs_32,		
	sh_smc_TXGLs_32,		
	sh_smc_STGLs___	};

static	RND_FUNC	glyph_fun8[] = {
	sh_smc_FLGLs_8,
	sh_smc_TXGLs_8,		
	sh_smc_TXGLs_8,		
	sh_smc_STGLs___ };

#define _SMC_DISP
#endif /* _SMC_DISP */
