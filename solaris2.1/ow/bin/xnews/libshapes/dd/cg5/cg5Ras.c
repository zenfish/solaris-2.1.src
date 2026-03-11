#ifndef lint
static char sccsid[] = "@(#)cg5Ras.c	23.2 10/5/90	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif 
/****
 *
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 *
 *	@@@@    @@@    @@@    @@@@   @@@@  @@@@@
 *	@   @  @   @  @      @      @      @
 *	@@@@   @@@@@   @@@   @      @  @@  @@@@
 *	@  @   @   @      @  @      @   @      @
 *	@   @  @   @   @@@    @@@@   @@@@  @@@@
 *
 *	CG5 Screen raster routines
 *
 ****/
#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_glyph.h"
#include "di/sh_SCR.h"

#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "di/path.h"
#include "di/cmap.h"
#include "gpx_misc.h"

#define NOT_VALID 		((RND_FUNC) NULL)
#define DISPATCH_CAST(a)	((RND_FUNC) a)

/*
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape 		table[rop, pe]
 *	stroke_line		table[fillstyle]
 *	stroke_curve		function
 *
 *	fill_shape 		table[fillstyle, rop, pe]
 *	fill_line		NULL
 *	fill_curve		function
 *	fill_pgon		table[shade]
 *
 *	copy_raster		function
 *
 *	glyph			table[fillstyle]
 */

/* a ROP x PE Table is:
 * 	4 bit table: 0--plane enable; 1-3--ROP {draw, paint, enable, xor,
 *						generic, NULL, NULL, NULL}
 * 	Last 6 possibilities never called, so not fleshed out in table.
 */

/* A Fillstyle Table is:
 *	2 bit table: {solid, texture, opaque_stippled, stippled}
 */
extern void sh_cg5_fill_shape();
extern void sh_386_fill_shape();
extern void sh_mem_TXRS_8_d();
extern void sh_mem_TXRS_8pd();
extern void sh_mem_TXRS_8_g();
extern void sh_mem_TXRS_8pg();
extern void sh_mem_STRS_8pd();
extern void sh_mem_STRS_8pg();

#ifndef	SH_NO_GLYPHS
extern void FILL_GLYPH_SHAPE();		/* solid filled glyph */
extern void STIPPLE_GLYPH_SHAPE();	/* stippled glyph */
extern void TEXTURE_GLYPH_SHAPE();	/* texture glyph */
#endif					/* SH_NO_GLYPHS */

extern void COPY_SHAPE();		/* copy screen to screen raster */

extern void sh_fb_T2Ds();
extern void sh_fb_Q2Ds();
extern void sh_fb_A2Ds();
extern void sh_fb_render_curve_2d();
extern void sh_fb_edge_curve_2d();
extern void sh_fb_L2Ds();
extern void sh_fb_Dash_Vect();
extern void sh_fb_Triangle_Shape();
extern void sh_fb_Quad_Shape();
extern void sh_fb_Area_Shape();
extern void sh_cg5_Vect();

#define	sh_cg5_DQVec	sh_cg5_Vect

GPX	cg5_context = GPX_NULL;
GPX_CUR	cg5_curs_context = GPX_NULL;

/*
 * Dispatch Tables
 */
static RND_FUNC cg5_vec_shape[] = {
    sh_cg5_Vect,		       /* solid vector		*/
    sh_fb_L2Ds,		       /* textured vector	*/
    sh_fb_L2Ds,		       /* opaque-stipple vector	*/
    sh_fb_L2Ds,		       /* stippled vector	*/
    
#ifndef SH_SMALL		       /* depth-cued vectors */
    sh_cg5_DQVec,
    sh_fb_L2Ds,
    sh_fb_L2Ds,
    sh_fb_L2Ds,
#endif
};

/*
 * Dashed vector dispatch table
 * sh_fb_Dash_Vect   dashed, thin vectors rendered individually to each
 *              rectangle in the clip shape
 * sh_fb_D2Ds   Textured, opaque stippled or stippled dashed vectors
 *              vector shape made and filled with texture
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * In this case, the actual fill style is ignored.
 */
static  RND_FUNC        cg5_dash_shape[] = {      /* fillstyle, shade */
    sh_fb_Dash_Vect,/* solid */
    sh_fb_L2Ds,     /* textured */
    sh_fb_L2Ds,     /* opaque stippled */
    sh_fb_L2Ds,     /* stippled */
    
#ifndef SH_SMALL
    sh_fb_L3DQ,     /* depth cueing */
    sh_fb_L3DQ,
    sh_fb_L3DQ,
    sh_fb_L3DQ,
#endif
};

/*
 * Area (polygon and curve-bounded region) dispatch table
 * sh_fb_Area_Shape     Fill area with color or texture and clip to a
 *                      single rectangle
 * sh_fb_A2Ds           Fill area with color or texture, intersect with
 *                      clip region (can be many rectangles)
 * sh_fb_A3DF           Flat shade area and clip to rectangle
 * sh_fb_A3DFs          Flat shade area and clip to complex region
 *                      Flat shading is done by setting the color of the
 *                      area and calling sh_fb_Area_Shape/sh_fb_A2Ds
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if shading is on.
 * In this case, the actual fill style is ignored.
 * This is a two level dispatch table. The first level of dispatching
 * is done in pathMac.h to select a polygon rendering routine based
 * on fill style and shading. The second level dispatching is done
 * right before the polygon is rendered to select a routine based
 * on the number of edges in the polygon.
 */
static RND_FUNC cg5_pgon_rect[] = {
    sh_fb_Triangle_Shape,	/* triangle */
    sh_fb_Quad_Shape,		/* quad */
    sh_fb_Area_Shape,		/* general polygon */
    sh_fb_Area_Shape,		/* general polygon */
};

static RND_FUNC cg5_pgon_shape[] = {
    sh_fb_T2Ds,	/* triangle */
    sh_fb_Q2Ds, /* quad */
    sh_fb_A2Ds, /* general polygon */
    sh_fb_A2Ds, /* general polygon */
};

#ifndef	SH_SMALL
extern 	void	sh_fb_A3DF();		/* flat shaded area, rect clip */
extern 	void	sh_fb_A3DFs();		/* flat shaded area, shape clip */

static	RND_FUNC	cg5_pgon_shade_rect[] = { /* <# of edges - 3> 0 - 3 */
    sh_fb_A3DF,	/* triangle */
    sh_fb_A3DF,	/* quad */
    sh_fb_A3DF,	/* general polygon */
    sh_fb_A3DF,	/* general polygon */
};

static	RND_FUNC	cg5_pgon_shade_shape[] = { /* <# of edges - 3> 0 - 3 */
    sh_fb_A3DFs,	/* triangle */
    sh_fb_A3DFs,	/* quad */
    sh_fb_A3DFs,	/* general polygon */
    sh_fb_A3DFs,	/* general polygon */
};
#endif

static	RND_FUNC	*cg5_area_rect[] = { /* fill style, shade dispatch */
    cg5_pgon_rect,		/* solid */
    cg5_pgon_rect,		/* texture */
    cg5_pgon_rect,		/* opaque stipple */
    cg5_pgon_rect,		/* stipple */
#ifndef SH_SMALL
    cg5_pgon_shade_rect,	/* shading */
    cg5_pgon_shade_rect,
    cg5_pgon_shade_rect,
    cg5_pgon_shade_rect,
#endif  
};

static	RND_FUNC	*cg5_area_shape[] = { /* fill style, shade dispatch */
    cg5_pgon_shape,		/* solid */
    cg5_pgon_shape,		/* texture */
    cg5_pgon_shape,		/* opaque stipple */
    cg5_pgon_shape,		/* stipple */
#ifndef SH_SMALL
    cg5_pgon_shade_shape,	/* shading */
    cg5_pgon_shade_shape,
    cg5_pgon_shade_shape,
    cg5_pgon_shade_shape,
#endif  
};

RND_FUNC fb_fill_shape[] = {
/* bja these are references for SOLID filled shapes and should be handled
 * properly with the sh_cg5_fill_shape routine. 
 */
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
    sh_386_fill_shape,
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
    NOT_VALID,
};

RND_FUNC cg5_fill_shape[] = {
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    sh_cg5_fill_shape,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID
    };

/****
 *
 * Path Traversal Function Table
 *
 ****/
#ifdef	NO_RTM
extern	PATH_POINT *cg5_vec_pipe_tr_b2d();
extern	PATH_POINT *cg5_hol_pipe_tr_b2d();
extern	PATH_POINT *sh_fb_area_pipe_b2d();

PATH_POINT      *((*sh_cg5_path_fun[])()) = {
    cg5_vec_pipe_tr_b2d, 	/* vector */
    sh_fb_area_pipe_b2d,	/* area */
    cg5_hol_pipe_tr_b2d, 	/* hollow */
};
#else
extern	CLASS_OPER	sh_cg5_vec_fun[];
extern	CLASS_OPER	sh_fb_area_fun[];
extern	CLASS_OPER	sh_cg5_hol_fun[];

CLASS_OPER	*sh_cg5_path_fun[] = {
    sh_cg5_vec_fun, 	/* vector */
    sh_fb_area_fun, 	/* area */
    sh_cg5_hol_fun, 	/* hollow */
};
#endif

extern	void	sh_fb_curve_disp();	/* curve dispatch setup */

static RND_FUNC cg5_stroke_fun[] = {
    DISPATCH_CAST(cg5_fill_shape), /* stroke clipped to rectangle */
    DISPATCH_CAST(cg5_vec_shape),
    DISPATCH_CAST(sh_fb_render_curve_2d),
    NOT_VALID,
    sh_fb_curve_disp,
    
    DISPATCH_CAST(cg5_fill_shape), /* stroke clipped to a shape */
    DISPATCH_CAST(cg5_vec_shape),
    DISPATCH_CAST(sh_fb_render_curve_2d),
    NOT_VALID,
    sh_fb_curve_disp
    };

static RND_FUNC        cg5_dash_fun[] = {
    DISPATCH_CAST(cg5_fill_shape),       /* dash clipped to rectangle */
    DISPATCH_CAST(cg5_dash_shape),
    DISPATCH_CAST(sh_fb_render_curve_2d),
    NOT_VALID,
    sh_fb_curve_disp,
    
    DISPATCH_CAST(cg5_fill_shape),       /* dash clipped to a shape */
    DISPATCH_CAST(cg5_dash_shape),
    DISPATCH_CAST(sh_fb_render_curve_2d),
    NOT_VALID,
    sh_fb_curve_disp };

static RND_FUNC cg5_fill_fun[] = {
    DISPATCH_CAST(cg5_fill_shape), /* area clipped to rectangle */
    NOT_VALID,
    NOT_VALID,
    DISPATCH_CAST(cg5_area_rect),
    sh_fb_curve_disp,
    
    DISPATCH_CAST(cg5_fill_shape), /* area clipped to shape */
    NOT_VALID,
    NOT_VALID,
    DISPATCH_CAST(cg5_area_shape),
    sh_fb_curve_disp
    };


extern	void	sh_mem_CPRS_8_d();
extern	void	sh_mem_CPRS_8pd();
extern	void	sh_mem_CPRS_8_g();
extern	void	sh_mem_CPRS_8pg();

RND_FUNC fb_copy_fun[] = { 
    sh_mem_CPRS_8_d,
    sh_mem_CPRS_8pd,
    sh_mem_CPRS_8_g,
    sh_mem_CPRS_8pg,
    sh_mem_CPRS_8_g,
    sh_mem_CPRS_8pg,
    sh_mem_CPRS_8_g,
    sh_mem_CPRS_8pg,
    sh_mem_CPRS_8_g,
    sh_mem_CPRS_8pg,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
};

static RND_FUNC cg5_copy_fun[] = { 
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    COPY_SHAPE,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
    NOT_VALID,
};


static RND_FUNC cg5_glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
    FILL_GLYPH_SHAPE,
    TEXTURE_GLYPH_SHAPE,
    TEXTURE_GLYPH_SHAPE,
    STIPPLE_GLYPH_SHAPE
};
#else				       /* SH_NO_GLYPHS */
NULL,
    NULL,
    NULL,
    NULL
};
#endif				       /* SH_NO_GLYPHS */

/****
 *
 * Clip_Raster(ras, ctx)
 * Computes the clip shape of a raster/context pair. This routine
 * assumes the raster/context clip is invalid.
 *
 * returns:
 *   NULL = clip shape empty - do not render
 *   else returns clip shape
 *
 * notes:
 * Because the raster/context clip is dependent on many other Shapes
 * objects, we cache the keys from those objects each time we compute
 * the raster/context clip. If the objects change, their keys will
 * change and our saved copies enable us to determine whether or not
 * we must recompute the clip. (Recomputing the clip area is a costly
 * operation).
 *   ctx_clip_key       changed if context clip path changes
 *   ras_clip_key       saved version of ctx_clip_key
 *                      changed if raster clip path changes
 *
 * If either the raster clip path (RAS_CLIP_PATH) or the context clip
 * path (CTX_CLIP_PATH) is changed, the corresponding key in the
 * raster or context is updated. If they are different, the raster/context
 * clip is recomputed.
 *
 ****/
SHAPE
    sh_cg5_clip_ras(ras, ctx)
/*    --needs--                  */
FAST    RASTER ras;
FAST    CONTEXT ctx;
{
    FAST    SHAPE   clip, shape;
    /*
     * bja - should return NULL set GPX clipping region to NULL also????
     */
    if (!(clip = Shape_Raster(ras))) return (NULL);
    /*
     * Validate raster/context clip shape
     * If context has clip path, clip path
     *      changed and has non-empty shape,
     *   Translate to screen coordiantes
     *   Intersect with raster clip shape
     *   Translate back to raster coordiantes
     */
    
    if (ctx->ctx_clip_area_set)
    {
	FAST Sgn16   x, y;
	
	shape = &(ctx->CTX_CLIP_AREA);
	x = Get_Raster(ras, RAS_XORG);       /* get raster origin */
	y = Get_Raster(ras, RAS_YORG);
	Translate_Shape(shape, x, y);        /* screen coordinates */
	Intersect_Shape(clip, shape, &(ras->ras_clip_shape));
	Translate_Shape(shape, -x, -y);      /* raster coordinates */
    }
    else
	Copy_Shape(clip, &(ras->ras_clip_shape), 0, 0); /* OOM OK - Assume data valid */
    
    /*
     * Determine if the clip shape (raster or raster/context) is empty
     * and if it is rectangular or not.
     */
    if (!clip || Get_Shape(clip, SHAPE_EMPTY))
	return (NULL);                       /* don't lock */
    /*
     * if a new raster is being used, invalidate the old clip region,
     * so as to force a reload of the ras_clip_shape if the previous
     * raster gets loaded again in the future.
     */
    if (ras != cg5_ras)
    {
	INVALIDATE_CLIP_KEY(cg5_ras);
	cg5_ras = ras;
    }
    sh_cg5_init_clip(clip);
    ras->ras_clip_key = ctx->ctx_clip_key;
    if ( Get_Shape( &(ras->ras_clip_shape), SHAPE_EMPTY))
	return (NULL);
    ras->ras_shape_clip = !Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT);
    INVALIDATE_PIPELINE(ctx,VDC);
    return (&(ras->ras_clip_shape));
}

/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on raster.
 *
 * options are:
 *   SHAPE_DEVICE	Shape is in device coordinates (default is
 *			raster coordinates which needs translation)
 *   SHAPE_NOCLIP	Do not clip to context/raster clip
 *   SHAPE_REPEAT	Repeat with same internal attributes as
 *			previous call - do not validate clip / attributes.
 *   SHAPE_RECTLIST	Shape is actually an X11 polyrectangle list.  List
 *			is assumed to be in raster coordinates.  
 *
 * xoffset and yoffset are offsets to adjust for X11 window borders.
 *
 *   SHAPE_RECT_CLIP    Internal flag indicating raster/context clip is a rect
 *
 ****/
static void
    sh_cg5_shape_ras(ras, shape, ctx, opt, count, xoffset, yoffset)
/*    --needs--		 */
FAST	RASTER	ras;		/* raster */
SHAPE	shape;		/* path to display */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Unsgn32	opt;		/* options */
Unsgn32	count;		/* if rectlist, rectangle count */
Sgn32	xoffset;	/* border offset */
Sgn32	yoffset;	/* border offset */
{
    extern	SHAPE	sh_shape_display_temp;
    FAST	ENTRY	x, y;
    static	int	save_opt;
    static	Static_Obj(temp_shape, static struct class_SHAPE);
    
    Lock_Cursor;				/* lock out cursor updates */
    wg_lock(ras);				/* lock if grabbed window */
    if (!(opt & SHAPE_REPEAT))		/* do validation? */
    {
	if (!(opt & SHAPE_NOCLIP))
	{
	    if (!Clip_Raster(ras, ctx))		/* validate clip */
	    {
		save_opt = -1;
		wg_unlock(ras);
		Unlock_Cursor;
		return;
	    }
	}
	save_opt = opt;
	if (!(save_opt & SHAPE_NOCLIP))
	    if (Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT))
		save_opt |= SHAPE_RECT_CLIP;
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	if ((FB_fill_style = ctx->CTX_FILL_STYLE) != CTX_FILL_SOLID)
	{
	    FB_fill_style &= CTX_FILL_STIPPLED;
	    FB_fill_raster = ctx->CTX_FILL_RASTER;
	    FB_fill_origin = ctx->CTX_FILL_ORG;
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	}
    }
    
    if (!(save_opt & SHAPE_NOCLIP))
	if (Get_Shape(&(ras->ras_clip_shape), SHAPE_EMPTY)) 
	{
	    wg_unlock(ras);
	    Unlock_Cursor;
	    return;
	}
    
    switch (save_opt)
    {
      case 0:
      case SHAPE_REPEAT:
      case SHAPE_RECT_CLIP:
      case SHAPE_RECT_CLIP | SHAPE_REPEAT:
	x = Get_Raster(ras, RAS_XORG);
	y = Get_Raster(ras, RAS_YORG);
	Translate_Shape(shape, x, y);
	Intersect_Shape(&(ras->ras_clip_shape),shape, sh_shape_display_temp);
	if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
	{
	    init_rnd_attrs_cg5(ras, ctx, FB_attrs,
			       GPX_ATTR_MASK | GPX_VP_SCREEN,
			       sh_shape_display_temp);
	    FB_rnd_shape =
		((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
				Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
		    [RND_Shape][ctx->ctx_draw_disp];
	    RenderShape(ras, FB_attrs, sh_shape_display_temp);
	}
	Translate_Shape(shape, -x, -y);
	break;
	
      case SHAPE_NOCLIP:
      case SHAPE_REPEAT | SHAPE_NOCLIP:
      case SHAPE_RECT_CLIP | SHAPE_NOCLIP:
      case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP:
	x = Get_Raster(ras, RAS_XORG);
	y = Get_Raster(ras, RAS_YORG);
	Translate_Shape(shape, x, y);
	init_rnd_attrs_cg5(ras, ctx, FB_attrs,
			   GPX_ATTR_MASK | GPX_VP_SCREEN,
			   shape);
	FB_rnd_shape =
	    ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
			    Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
		[RND_Shape][ctx->ctx_draw_disp];
	RenderShape(ras, FB_attrs, shape);
	Translate_Shape(shape, -x, -y);
	break;
	
      case SHAPE_RECTLIST | SHAPE_RECT_CLIP:
      case SHAPE_RECTLIST | SHAPE_RECT_CLIP | SHAPE_NOCLIP:	   
        {
	    FAST Sgn32 i = count;
	    FAST Sgn16 *rect_list = (Sgn16 *)shape;
	    FAST Sgn16 ulx, uly, lrx, lry;
	    FAST SHAPE clip = &(ras->ras_clip_shape);
	    
	    x = Get_Raster(ras, RAS_XORG) + xoffset;
	    y = Get_Raster(ras, RAS_YORG) + yoffset;
	    Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	    do 
	    {
		ulx = x + *rect_list++;
		uly = y + *rect_list++;
		lrx = ulx + *rect_list++;
		lry = uly + *rect_list++;
		if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		if ((lrx > ulx) && (lry > uly))
		{ 
		    Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		    init_rnd_attrs_cg5(ras, ctx, FB_attrs,
				       GPX_ATTR_MASK | GPX_VP_SCREEN,
				       &temp_shape);
    	    	    FB_rnd_shape =
			((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
			    Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
				[RND_Shape][ctx->ctx_draw_disp];
		    RenderShape(ras, FB_attrs, &temp_shape);
		}
	    }
	    while (--i > 0);
	}
	break;
	
      case SHAPE_RECTLIST:
      case SHAPE_RECTLIST | SHAPE_NOCLIP:	   
	{
	    FAST Sgn32 i = count;
	    FAST Sgn16 *rect_list = (Sgn16 *)shape;
	    FAST Sgn16 ulx, uly, lrx, lry;
	    FAST SHAPE clip = &(ras->ras_clip_shape);
		
	    x = Get_Raster(ras, RAS_XORG) + xoffset;
	    y = Get_Raster(ras, RAS_YORG) + yoffset;
	    Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	    do 
	    {
		ulx = x + *rect_list++;
		uly = y + *rect_list++;
		lrx = ulx + *rect_list++;
		lry = uly + *rect_list++;
		if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		if ((lrx > ulx) && (lry > uly))
		{ 
		    Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		    Intersect_Shape(clip, &temp_shape,
				    sh_shape_display_temp);
		    if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
		    {
			init_rnd_attrs_cg5(ras, ctx, FB_attrs,
					   GPX_ATTR_MASK | GPX_VP_SCREEN,
					   sh_shape_display_temp);
			FB_rnd_shape =
			    ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
				Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
				[RND_Shape][ctx->ctx_draw_disp];
			RenderShape(ras, FB_attrs, sh_shape_display_temp);
		    }
		}
	    }
	    while (--i > 0);
	}
	break;
	
      case SHAPE_RECT_CLIP | SHAPE_DEVICE:
      case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_DEVICE:
	{
	    FAST SHAPE clip = &(ras->ras_clip_shape);
	
	    if (!Get_Shape(shape, SHAPE_RECT) ||
		(shape->SHAPE_XMIN < clip->SHAPE_XMIN) ||
		(shape->SHAPE_YMIN < clip->SHAPE_YMIN) ||
		(shape->SHAPE_XMAX > clip->SHAPE_XMAX) ||
		(shape->SHAPE_YMAX > clip->SHAPE_YMAX))
	    {
		Intersect_Shape(&(ras->ras_clip_shape),shape,sh_shape_display_temp);
		if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
		{
		    init_rnd_attrs_cg5(ras, ctx, FB_attrs,
				       GPX_ATTR_MASK | GPX_VP_SCREEN,
				       sh_shape_display_temp);
		    FB_rnd_shape =
			((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
					Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
			    [RND_Shape][ctx->ctx_draw_disp];
		    RenderShape(ras, FB_attrs, sh_shape_display_temp);
		}
		break;
	    }
	}
	
      case SHAPE_NOCLIP | SHAPE_DEVICE:
      case SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
      case SHAPE_RECT_CLIP | SHAPE_NOCLIP | SHAPE_DEVICE:
      case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	init_rnd_attrs_cg5(ras, ctx, FB_attrs,
			   GPX_ATTR_MASK | GPX_VP_SCREEN,
			   shape);
	FB_rnd_shape =
	    ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
			    Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
		[RND_Shape][ctx->ctx_draw_disp];
	RenderShape(ras, FB_attrs, shape);
	break;
	
      case SHAPE_DEVICE:
      case SHAPE_REPEAT | SHAPE_DEVICE:
	Intersect_Shape(&(ras->ras_clip_shape),shape,sh_shape_display_temp);
	if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
	{
	    init_rnd_attrs_cg5(ras, ctx, FB_attrs,
			       GPX_ATTR_MASK | GPX_VP_SCREEN,
			       sh_shape_display_temp);
	    FB_rnd_shape =
		((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
				Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
		    [RND_Shape][ctx->ctx_draw_disp];
	    RenderShape(ras, FB_attrs, sh_shape_display_temp);
	}
	break;
    }
    wg_unlock(ras);
    Unlock_Cursor;
}

/****
 *
 * color_ras(ras, col)
 * Store color in device
 *
 ****/
static void
    sh_cg5_color_ras(ras, col)
/*    --needs--                  */
RASTER ras;
COLOR   *col;           /* color (device dependent format) */
{
    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, col);
    GPX_SET_COLOR(cg5_context, FB_col);
}

/****
 *
 * clear_ras(ctx)
 * Clears a CG5 raster.
 *
 ****/
static void
    sh_cg5_clear_ras(ras, ctx)
/*    --needs--                  */
FAST    RASTER  ras;
FAST    CONTEXT ctx;
{
    FAST    SHAPE   clip;
    
    Lock_Cursor;
    if (clip = Shape_Raster(ras))
    {
	/* bja
	   FAST PATH path = ctx->CTX_PATH;
	   if ((path->PATH_TYPE == PATH_IMMEDIATE) &&
	   !Get_Context(ctx, CTX_EMPTY))
	   Display_Path(path, ctx);
	   */
	FB_rop = CTX_ROP_DRAW;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	FB_fill_style = ctx->CTX_FILL_STYLE;
	FB_fill_raster = ctx->CTX_FILL_RASTER;
	init_rnd_attrs_cg5(ras, ctx, FB_attrs,
			   GPX_ROP | GPX_PLANES | GPX_COL | GPX_FSTYLE |
			   GPX_FRASTER | GPX_VP_SCREEN,
			   (SHAPE)NULL);
	FB_rnd_shape =
	    ((RND_FUNC **) Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];
	RenderShape(ras, FB_attrs, clip);
    }
    Unlock_Cursor;
}

extern	void	PathRaster();

/****
 *
 * Display_Raster(ras, ctx, shape)
 *
 ****/
static void
    sh_cg5_display_ras(src_ras, ctx, shape)
/*    --needs--			 */
RASTER src_ras;
FAST	CONTEXT ctx;
SHAPE shape;
{
    /*    --uses--			 */
    extern	SHAPE	sh_shape_temp, sh_shape_temp1;
    FAST	RASTER	dst_ras = ctx->CTX_RASTER;
    SHAPE	tshape, srcshape;
    FAST	Sgn32	x, y;
    
    Lock_Cursor;
    wg_lock(dst_ras);
    
    if (Clip_Raster(dst_ras, ctx))
    {
	wg_lock(src_ras);
	
	FB_col = APPLY_CMAP_8(dst_ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FB_bcol = APPLY_CMAP_8(dst_ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	FB_pen.x = ctx->CTX_RASTER_PEN.b.x + fracti(dst_ras->RAS_ORG.x);
	FB_pen.y = ctx->CTX_RASTER_PEN.b.y + fracti(dst_ras->RAS_ORG.y);
	x = lfloorfr(FB_pen.x); y = lfloorfr(FB_pen.y);
	/*
	 * Get the clip shape of the source raster.
	 * If a PATH is specified, it is the shape of the path.
	 * Otherwise, it is the bounding box of the source raster.
	 * Intersect the source and destination clip areas.
	 */
	FB_pen.x -= fracti(src_ras->RAS_ORG.x);	/* subtract src raster */
	FB_pen.y -= fracti(src_ras->RAS_ORG.y);
	if ((Sgn32)shape == -1)
	    tshape = &(dst_ras->ras_clip_shape);
	else
	{
	    if (!shape)
		{
		    if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
					       Get_Raster(src_ras, RAS_WIDTH),
					       Get_Raster(src_ras, RAS_HEIGHT))))
		    {
			Unlock_Cursor;
			return;
		    }
		    tshape = Intersect_Shape(srcshape,
					     &(dst_ras->ras_clip_shape),
					     sh_shape_temp1);
		}
		else
		{
		    Translate_Shape(shape, x, y);
		    tshape = Intersect_Shape(shape,
					     &(dst_ras->ras_clip_shape),
					     sh_shape_temp1);
		    Translate_Shape(shape, -x, -y);
		}
	}
	if (!tshape || Get_Shape(tshape, SHAPE_EMPTY))
	{
	    Unlock_Cursor;
	    return;
	}
	/*
	 * Copy the source raster into the destination, using the intersection
	 * of the two clip paths.
	 */
	init_rnd_attrs_cg5(dst_ras, ctx, FB_attrs,
			   GPX_ROP | GPX_PLANES | GPX_COL |
			   GPX_BCOL | GPX_VP_SCREEN, (SHAPE)NULL);
	FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dst_ras->ras_screen, SCR_COPY_FUN))
	    [FB_disp];
	RenderCopy(dst_ras, FB_attrs, tshape, src_ras, &FB_pen);
	
	wg_unlock(src_ras);
    }
    
    wg_unlock(dst_ras);
    Unlock_Cursor;
}


/****
 *
 * Dispatch_Raster(ras, attrs, func)
 * Depth 8 raster dispatching.
 * The function is chosen from the device-specific dispatch tables.
 * Functions are:
 *
 *      RND_Shape	fill shape with color or texture
 *	RND_copy	copy raster
 *	RND_Glyph	draw glyph list
 *
 * attributes:
 *   fill_style = fill style
 *   disp = further dispatch bits based on rop and plane enable
 *   col = device dependent foreground color
 *   bcol = device dependent background color
 *   rop = raster-op
 *   plane_enable = plane enable bits
 *
 *   FB_rnd_xxx = rendering function pointers
 *
 ****/

/* XXX - check this dispatching is correct, esp for glyph */
static void
    sh_cg5_dispatch_ras(ras, attrs, func)
/*    --needs--			 */
RASTER 	ras;
FAST	FBATTR	*attrs;
Sgn32	func;		/* which function to set up */
{
    switch (func)
    {
      case RND_Shape:
	FB_rnd_shape = ((RND_FUNC **)
			Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(attrs->fill_style << FB_STYLE_SHIFT) | attrs->disp];
	return;
	
      case RND_Copy:
	FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN));
	return;
	
      case RND_Glyph:
	FB_rnd_glyph = ((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_GLYPH_FUN))[attrs->fill_style];
	return;
    }
}
#ifndef	SH_NO_GLYPHS

/****
 *
 * Poly_Glyph(ras, ctx, gr, n, opt, org, dim)
 * Display glyph list within a context.
 *
 ****/
static void
    sh_cg5_glyph_ras(ras, ctx, gr, n, org, dim, opt)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;		/* context to display in */
GLYPH_REF *gr;		/* glyph reference list */
Unsgn16	n;		/* number of glyph references */
FAST	POINT_B2D *org;		/* upper left corner of bounding box */
FAST	POINT_B2D *dim;		/* pixel dimensions of bounding box */
Unsgn32	opt;		/* optimization flags */
{
    /*    --uses--			 */
    extern	SHAPE	sh_shape_temp, sh_shape_temp2;
    FAST	Sgn32	x, y;
    POINT_B2D o, d;
    SHAPE	clip = NULL;
    Unsgn8  fill_style,
    saved_fill_style = FB_fill_style;
    
    if (!n) return;
    wg_lock(ras);
#ifndef	NO_PATH_IMM
    if (Get_Path(ctx->CTX_PATH, PATH_TYPE) == PATH_IMMEDIATE)
	Display_Context(ctx, CTX_RENDER);
#endif
    /*
     * if display area is clipped stop now.
     */
    if (!Clip_Raster(ras, ctx))
    {
	wg_unlock(ras);
	return;
    }
    FB_ctx = ctx;
    
    /*
     * if cursor needs removing, do it
     */
    x = org->x + fracti(Get_Raster(ras, RAS_XORG));
    y = org->y + fracti(Get_Raster(ras, RAS_YORG));
    
    CHK_CURSOR_RAS(ras, y, y + dim->y, x, x + dim->x);
    
    /*
     * set this global here since it is use both in the if and after
     */
    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
    fill_style = ctx->CTX_FILL_STYLE;
    
    /*
     * The GXi can handle CTX_FILL_SOLID with and without GLYPH_OPT_CLEAR.
     * Other glyph fills style use the mem8 rendering routines. The GXi
     * will fill the bounding rectangle if the fill style is SOLID otherwise
     * it will produce transparent text.
     *
     * if X11 image text, first clear bounding box to background color
     */
    if ((fill_style != CTX_FILL_SOLID) && (opt & GLYPH_OPT_CLEAR))
    {
	x = Get_Raster(ras, RAS_XORG);
	y = Get_Raster(ras, RAS_YORG);
	Point_B2D(&o, x + lfloorfr(((POINT_B2D *)org)->x),
		  y + lfloorfr(((POINT_B2D *)org)->y));
	Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));
	
	switch (Inside_Shape(&(ras->ras_clip_shape), &o, &d))
	{
	  case SHAPE_INSIDE:
	    Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	    if (!Get_Shape(sh_shape_temp, SHAPE_EMPTY))
	    {
		/*
		 * display will occur, set globals
		 */
		FB_fill_style = (int) CTX_FILL_SOLID;
		FB_disp = 0;
		FB_rop = CTX_ROP_DRAW;
		FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		init_rnd_attrs_cg5(ras, ctx, FB_attrs,
				   GPX_ROP | GPX_PLANES |
				   GPX_COL | GPX_FSTYLE | GPX_VP_SCREEN,
				   sh_shape_temp);
		FB_rnd_shape = ((RND_FUNC **)
				Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];
		RenderShape(ras, FB_attrs, sh_shape_temp);
	    }
	    break;
	    
	  case SHAPE_TOUCH:
	    Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	    clip = Intersect_Shape(&(ras->ras_clip_shape), sh_shape_temp,
				   sh_shape_temp2);
	    if (clip && !Get_Shape(clip, SHAPE_EMPTY))
	    {
		/*
		 * display will occur, set globals
		 */
		FB_fill_style = (int) CTX_FILL_SOLID;
		FB_disp = 0;
		FB_rop = CTX_ROP_DRAW;
		FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		init_rnd_attrs_cg5(ras, ctx, FB_attrs,
				   GPX_ROP | GPX_PLANES | GPX_COL |
				   GPX_FSTYLE | GPX_VP_SCREEN, clip);
		FB_rnd_shape = ((RND_FUNC **)
				Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];
		RenderShape(ras, FB_attrs, clip);
	    }
	    break;
	    
	  case SHAPE_OUTSIDE:
	    wg_unlock(ras);
	    return;
	}
    }
    
    FB_fill_raster = ctx->CTX_FILL_RASTER;
    FB_fill_origin = ctx->CTX_FILL_ORG;
    FB_disp = ctx->ctx_draw_disp & (FB_DRAW_PLANES | FB_ROP_FIELD);
    FB_rop = ctx->CTX_ROP;
    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
    /*
     * if style is not solid which should it really be?
     */
    if (fill_style == CTX_FILL_SOLID) {
	FB_fill_style = (opt & GLYPH_OPT_CLEAR) ?
	    CTX_FILL_TEXTURED : CTX_FILL_STIPPLED;
    }
    else
	FB_fill_style = fill_style;
    
    /*
     * setup the GPX context for the destination raster
     */
    init_rnd_attrs_cg5(ras, ctx, FB_attrs,
		       GPX_ATTR_MASK | GPX_VP_SCREEN, clip);
    FB_rnd_glyph = ((RND_FUNC *)
		    Get_Screen(ras->ras_screen, SCR_GLYPH_FUN))[fill_style];
    RenderGlyph(ras, FB_attrs, gr,n,org,dim,opt,clip);
    
    /* restore fill style */
    FB_fill_style = saved_fill_style;
    wg_unlock(ras);
}

#endif	/* SH_NO_GLYPHS */

/****
 *
 * Destroy_Raster(ras)
 * Destroy raster and all storage associated with it.
 *
 ****/
void
    sh_cg5_destroy_ras(ras)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to destroy */
{
    Destroy_Obj(ras->RAS_CMAP);
    Destroy_Obj(ras->ras_screen);
    Destroy_Shape_Data( &(ras->ras_clip_shape));
    Destroy_Shape_Data( &(ras->RAS_CLIP_AREA));
    wg_set_grab(ras, 0);
}

static	CLASS_OPER sh_Ops_Ras_cg5[RAS_OPERS] = {
    (CLASS_OPER)        sh_cg5_destroy_ras,	/* destroy */
    NULL,					/* init */
    NULL,					/* get */
    NULL,					/* set */
    NULL,					/* print */
    NULL,					/* read */
    NULL,					/* write */
    (CLASS_OPER)	sh_cg5_display_ras,	/* display */
    NULL,					/* store */
    NULL,					/* attach */
    (CLASS_OPER)	PathRaster,		/* path */
    (CLASS_OPER)	sh_cg5_color_ras,	/* color */
    (CLASS_OPER)	sh_cg5_clear_ras,	/* clear */
    (CLASS_OPER)        sh_cg5_dispatch_ras,	/* dispatch */
#ifndef	SH_NO_GLYPHS
    (CLASS_OPER)	sh_cg5_glyph_ras,
#else	/* SH_NO_GLYPHS */
    NULL,					/* glyph */
#endif	/* SH_NO_GLYPHS */
    NULL,					/* image */
    NULL,					/* points */
    (CLASS_OPER)	sh_cg5_clip_ras,	/* clip */
    (CLASS_OPER) 	sh_cg5_shape_ras,	/* shape */
    NULL,					/* vectors_ras */
};

/*    --calls--                  */
extern  CLASS_OPER sh_Ops_Cmap_cg5[];
extern  CLASS_OPER sh_Ops_Cursor_cg5[];
extern  CLASS_OPER sh_Ops_Ctx_cg5[];

#define CG5_MAX_OVERRIDE 7 /* number of classes overridden */

/****
 *
 * sh_init_cg5(scr, mapofs)
 * Initialize CG5 device information
 * 1. Create CG5 Raster class (if necessary)
 * 2. Assign dispatch vectors for rendering pipelines
 * 3. Map in framebuffer memory memory
 *
 * notes:
 * It is assumed that the following fields of the SCREEN
 * object are already initialized:
 *	SCR_DEV_FD	file descriptor of open FB
 *	SCR_WIDTH	pixel width of FB
 *	SCR_HEIGHT	pixel height of FB
 *	SCR_DEPTH	depth
 *	SCR_CMAP_SIZE	color map size
 *
 ****/
SCREEN
    sh_init_cg5(scr, mapofs)
FAST SCREEN scr;		       /* INP SCREEN object to initialize */
Unsgn32 mapofs;			       /* INP memory map offset */
{
    /*    --uses--			 */
    static CLASS_DEF class_cg5[CLASS_LAST] =  {
    { 0, NULL },
{ 0, NULL },				/* SCREEN */
{ CLASS_SRAS, sh_Ops_Ras_cg5 },		/* RASTER */
{ CLASS_CMAP, sh_Ops_Cmap_cg5 },	/* CMAP */
{ CLASS_CURS, sh_Ops_Cursor_cg5 },	/* CURSOR */
{ 0, NULL },				/* TRANSFORM */
{ 0, sh_Ops_Ctx_cg5 },			/* CONTEXT */
};

int	err;

/*
 * check if this class already exists,
 *	or if we can use class "SCR_DEV_MEM8" as a template.
 */
if (sh_class_type[SCR_DEV_CG5] ||
    NewType_Class(SCR_DEV_CG5, SCR_DEV_MEM8, class_cg5, CG5_MAX_OVERRIDE))
{
    /*
     * if screen depth is 8,
     *	and frame buffer memory map succeeds,
     *	and GPX graphics context structure is created,
     *	and GPX cursor context structure is created,
     * then setup screen structure and dispatch tables.
     */
    if ((scr->SCR_DEPTH == 8) &&
	((scr->SCR_RAS_START=
	  (Unsgn8 *)GPX_INIT_SHMEM(scr->SCR_DEV_FD,&err)) != (Unsgn8 *)-1) &&
	((cg5_context =
	  GPX_CREATE(scr->SCR_DEV_FD,&err)) != GPX_NULL) &&
	((cg5_curs_context =
	  GPX_CURSOR_CREATE(scr->SCR_DEV_FD)) != GPX_NULL))
    {
	scr->SCR_PHYS_DEV = SCR_DEV_CG5;
	scr->SCR_VIRT_DEV = SCR_DEV_CG5;
	/*
	 * all CG5 line width = 2048
	 */
	scr->SCR_LINEBYTES = 2048;
	
	/*
	 * initialize function table with accelerator functions
	 */
	scr->SCR_PATH_FUN = sh_cg5_path_fun;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = cg5_stroke_fun;
	scr->SCR_DASH_FUN = cg5_dash_fun;
	scr->SCR_FILL_FUN = cg5_fill_fun;
	scr->SCR_COPY_FUN = cg5_copy_fun;
	scr->SCR_GLYPH_FUN = cg5_glyph_fun;
	return (scr);
    }
}
/*
 * an error occurred in the initialization of the frame buffer,
 * exit with a null screen pointer.
 */
close(scr->SCR_DEV_FD);
Destroy_Obj(scr);
return (NULL); /* OOM OK */
}
