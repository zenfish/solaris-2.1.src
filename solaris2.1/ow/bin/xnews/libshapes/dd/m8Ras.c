#ident "@(#)m8Ras.c	23.8 92/03/24 LIBSHAPES/DD SMI"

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
 *      @   @   @@@
 *      @@ @@  @   @
 *      @ @ @   @@@
 *      @   @  @   @
 *      @   @   @@@
 *
 *	Depth 8 memory raster routines
 *
 ****/

#ifndef	SH_NO_DEPTH8
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_CTX.h"
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"
#include "sh_CT.h"

#define NOT_VALID 		((RND_FUNC) NULL)
#define DISPATCH_CAST(a)	((RND_FUNC) a) 

/****
 *
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape 		table[fillstyle,rop,pe]
 *	stroke_line		table[fillstyle,shade]
 *	stroke_curve		function
 *	invalid
 *	pipe_curve		curve parsing pipeline
 *
 *	dash_shape 		table[fillstyle,rop,pe]
 *	dash_line		table[fillstyle,shade]
 *	dash_curve		function
 *	invalid
 *	pipe_curve		curve parsing pipeline
 *
 *	fill_shape 		table[fillstyle,rop,pe]
 *	fill_line		NULL
 *	invalid
 *	fill_pgon		table[fillstyle,shade][# edges - 3]
 *	pipe_curve		curve parsing pipeline
 *
 *	copy_raster		table[rop,pe]
 *
 *	glyph			table[fillstyle]
 *
 ****/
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

#ifdef i386
extern  void    sh_386_fill_shape();	/* solid filled shape */
#endif /* i386 */
extern	void	sh_mem_fill_shape();	/* solid filled shape */
extern	void	sh_mem_STRS_8pd(); 	/* stipple shape ROP_DRAW */
extern	void	sh_mem_STRS_8pg(); 	/* stipple shape ROP_GENERIC */
extern	void	sh_mem_TXRS_8_d(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_8_g(); 	/* texture/opaque stipple ROP_GENER */
extern	void	sh_mem_TXRS_8pd(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_8pg(); 	/* texture/opaque stipple ROP_GENER */

#ifndef	SH_NO_GLYPHS
extern	void	sh_mem8_FLGLs___(); 	/* solid filled glyph */
extern	void	sh_mem_STGLs___(); 	/* stippled glyph */
extern	void	sh_mem_TXGLs___(); 	/* texture glyph */
#endif	/* SH_NO_GLYPHS */

extern	void	sh_mem_CPRS_8_d();	/* copy raster ROP_DRAW */
extern	void	sh_mem_CPRS_8_g();	/* copy raster ROP_GENERIC */
extern	void	sh_mem_CPRS_8pd();	/* copy raster PLANE_ENABLE/ROP_DRAW */
extern	void	sh_mem_CPRS_8pg();	/* copy raster PLANE_ENABLE/ROP_GENER*/

extern	void	sh_fb_curve_disp();	/* curve dispatch setup */
extern  void	sh_fb_render_curve_2d(); /* stroked curve rendering */
extern 	void	sh_fb_Vect();		/* thin, solid vector */
extern 	void	sh_fb_Dash_Vect();	/* thin, dashed vector */
extern	void	sh_fb_L2Ds();		/* thin, textured vector */
extern 	void	sh_fb_Area_Shape();	/* area clipped to rectangle */
extern 	void	sh_fb_Quad_Shape();	/* quad clipped to rectangle */
extern 	void	sh_fb_Triangle_Shape();	/* triangle clipped to rectangle */
extern 	void	sh_fb_A2Ds();		/* area clipped to shape */
extern 	void	sh_fb_T2Ds();		/* triangle clipped to shape */
extern 	void	sh_fb_Q2Ds();		/* quad clipped to shape */


#ifdef i386
#define	sh_386_fb_DQVec	sh_386_fb_Vect	/* 386i vector routine */
extern  void    sh_386_fb_Vect();
#endif /* i386 */
 
/*
 * Solid vector dispatch table
 * sh_fb_Vect:	solid, thin vectors rendered individually to each
 *		rectangle in the clip shape (sh_386_fb_Vec is 386i version)
 * sh_fb_L2Ds	Textured, opaque stippled or stippled thin vectors
 *		vector shape made and filled with texture
 * sh_fb_L3DQ	solid, thin, depth-cued vectors rendered individually
 *		to each rectangle. Depth-cueing done by setting color of
 *		vector and then calling sh_fb_Vect (does not depth-cue
 *		at each pixel (sh_386_fb_L3DQ is 386i version)
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * In this case, the actual fill style is ignored.
 */
static	RND_FUNC	vec[] = { /* fill style, shade dispatch */
#ifdef i386
        sh_386_fb_Vect,	/* solid */
#else
	sh_fb_Vect,	/* solid */
#endif /* i386 */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */



};

/*
 * Solid vector dispatch table
 * sh_fb_Dash_Vect	dashed, thin vectors rendered individually to each
 *		rectangle in the clip shape
 * sh_fb_D2Ds	Textured, opaque stippled or stippled thin, dashed vectors
 *		vector shape made and filled with texture
 */
static	RND_FUNC	dash[] = { /* fill style, shade dispatch */
	sh_fb_Dash_Vect,/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

};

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

/*
 * fill_shape: fill a shape with color or texture
 * This table really only depends on fill style for dispatching
 * (all combinations of ROP,PE are the same). It is in this format
 * to be consistent with other fill_shape tables so that depth-independent
 * code can dispatch them the same.
 * sh_mem_fill_shape	Fill shape with solid color
 * sh_mem_TXRS_8xx	Fill shape with texture/opaque stipple(multiple colors)
 * sh_mem_STRS_8xx	Fill shape with stipple (fgnd only)
 */
static	RND_FUNC	fill_shape[] = {
#ifdef i386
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
#endif /* i386 */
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

static	RND_FUNC	stroke_fun[] = {
	DISPATCH_CAST(fill_shape),	    /* stroke clipped to rectangle */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),	    /* stroke clipped to a shape */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

static	RND_FUNC	fill_fun[] = {
	DISPATCH_CAST(fill_shape),	    /* area clipped to rectangle */
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_rect),
	sh_fb_curve_disp,
	
	DISPATCH_CAST(fill_shape),	     /* area clipped to shape */
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_shape),
	sh_fb_curve_disp };

static	RND_FUNC	dash_fun[] = {
	DISPATCH_CAST(fill_shape),	    /* dashed clipped to rectangle */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),	    /* dashed clipped to a shape */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

	
/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching.
 */
static	RND_FUNC	copy_fun[] = { 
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
	NOT_VALID };


static	RND_FUNC	glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
	sh_mem8_FLGLs___,
	sh_mem_TXGLs___,		
	sh_mem_TXGLs___,		
	sh_mem_STGLs___	};

#else	/* SH_NO_GLYPHS */
	NULL,
	NULL,		
	NULL,		
	NULL };
#endif	/* SH_NO_GLYPHS */ 

/*
 * Function dispatch tables
 */
local	void	color_ras();
local	void	shape_ras();
local	int	init_device_raster();

static	CLASS_OPER  ops_mem8[RAS_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* print */
		NULL,		/* read */
		NULL,		/* write */
		NULL,		/* display */
		NULL,		/* store */
		NULL,		/* attach */
		NULL,		/* path */
(CLASS_OPER)	color_ras,
		NULL,		/* clear */
		NULL,		/* dispatch */
		NULL,		/* glyph */
		NULL,		/* image */
		NULL,		/* points */
		NULL,		/* clip */
(CLASS_OPER) 	shape_ras,
  		NULL,			/* vectors_ras */
    		NULL, 			/* copy */
    		NULL,			/* op_grab */
(CLASS_OPER)	init_device_raster,	/* init device raster */
};



/****
 *
 * Init_Device_Raster(ras, uninstall)
 * Initialize the m8 raster devices.
 *
 * called on startup to clear the colormap to all black,
 * and on shutdown to clear the colormap to black on white

 ****/

static int
init_device_raster(ras, startup)
    RASTER ras;
    int startup;
{
    char blankmap[MAX_CMAP_SIZE], allocmap[MAX_CMAP_SIZE*3];
    SCREEN scr = ras->ras_screen;
    int i, k;
    int oldvi, oldhwcmap;
    COLOR color;
    int ci;
    CT ct;
    extern CONTEXT sh_curs_ctx;

    Set_Context(sh_curs_ctx, CTX_RASTER, ras);

    if ((ct = Create_Ct(ras, 0)) == NULL)
	return 0;

    memset(blankmap, 0, sizeof(blankmap));
    memset(allocmap, 1, sizeof(allocmap));

    if (! startup)
	blankmap[0] = -1;

    Set_Ct(ct, CT_FORCE_LOAD, 1);
    Load_Ct(ct, blankmap, blankmap, blankmap, allocmap);
    Install_Ct(ct);
    if (startup)
	Uninstall_Ct(ct);
    Destroy_Ct(ct);
    Clear_Context(sh_curs_ctx);
    return 1;
}

/****
 *
 * Color_Raster(ras, col)
 * Load color into raster
 *
 ****/
static void
color_ras(ras, col)
/*    --needs--			 */
	RASTER	ras;
FAST	COLOR	*col;
{
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, col);
}

/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on raster.
 *
 * options are:
 *   SHAPE_NOCLIP	Do not clip to context/raster clip
 *   SHAPE_DEVICE	Shape is in device coordinates (default is
 *			raster coordinates which needs translation)
 *   SHAPE_REPEAT	Repeat with same internal attributes as
 *			previous call - do not validate clip / attributes.
 *   SHAPE_RECTLIST	Shape is actually an X11 polyrectangle list.  List
 *			is assumed to be in raster coordinates.  
 *
 * xoffset and yoffset are offsets to adjust for X11 window borders.
 *
 ****/
static void
shape_ras(ras, shape, ctx, opt, count, xoffset, yoffset)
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
	int	i, minx, miny;
	Sgn16	*xp;


	/* deal with 16-bit overflow */
	if (opt & SHAPE_RECTLIST ) {
	    xp = (Sgn16 *)shape;
	    /* deal with 16-bit overflow */
	    for (i = count; i > 0; i--) {
		minx = Get_Raster(ras, RAS_XORG) + xoffset + *xp;
		if ((int)(minx + *((Unsgn16 *)(xp+2))) > 32767)
		    *((Unsgn16 *)(xp+2))  = 32767 - minx;
		miny = Get_Raster(ras, RAS_YORG) + yoffset + *(xp+1);
		if ((int)(miny + *((Unsgn16 *)(xp+3))) > 32767)
		    *((Unsgn16 *)(xp+3)) = 32767 - miny;
		xp += 4;
	    }
	}

	Lock_Cursor;				/* lock out cursor updates */
	wg_lock(ras);				/* lock if grabbed window */
	if (!(opt & SHAPE_REPEAT))		/* do validation? */
	  {
	   if (!(opt & SHAPE_NOCLIP))
	     {
		if (!Clip_Raster(ras, ctx))		/* validate clip */
		  {
		   save_opt = -1;
		   goto exit;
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
	   if (FB_fill_style = ctx->CTX_FILL_STYLE)
	     {
              FB_fill_style &= CTX_FILL_STIPPLED;
	      FB_fill_raster = ctx->CTX_FILL_RASTER;
	      FB_fill_origin = ctx->CTX_FILL_ORG;
	      FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	     }
	   FB_rnd_shape = ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
                Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
                [RND_Shape][ctx->ctx_draw_disp];
	  }

	if (!(save_opt & SHAPE_NOCLIP))
	   if (Get_Shape(&(ras->ras_clip_shape), SHAPE_EMPTY)) goto exit;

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
	      RenderShape(ras, FB_attrs, sh_shape_display_temp);
	   Translate_Shape(shape, -x, -y);
	   break;

	   case SHAPE_NOCLIP:
	   case SHAPE_REPEAT | SHAPE_NOCLIP:
	   case SHAPE_RECT_CLIP | SHAPE_NOCLIP:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP:
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);
	   RenderShape(ras, FB_attrs, shape);
	   Translate_Shape(shape, -x, -y);
	   break;

	   case SHAPE_RECTLIST | SHAPE_RECT_CLIP:
	   case SHAPE_RECTLIST | SHAPE_RECT_CLIP | SHAPE_NOCLIP:	   
	  {
	   FAST Sgn32 i = count;
/*
 *    NOTE - for polyrectangle list the coordinates are always in shorts
 *    and the shape here is really a list of 16 bit rectangle coordinates.
 */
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
/*
 *    NOTE - for polyrectangle list the coordinates are always in shorts
 *    and the shape here is really a list of 16 bit rectangle coordinates.
 */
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
		       RenderShape(ras, FB_attrs, sh_shape_display_temp);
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
	      goto devclip;
	  }

	   case SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	   RenderShape(ras, FB_attrs, shape);
	   break;

	   case SHAPE_DEVICE:
	   case SHAPE_REPEAT | SHAPE_DEVICE:
devclip:
	   Intersect_Shape(&(ras->ras_clip_shape),shape,sh_shape_display_temp);
	   if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
	      RenderShape(ras, FB_attrs, sh_shape_display_temp);
	   break;
	  }
exit:	wg_unlock(ras);
	Unlock_Cursor;
}



/****
 *
 * sh_scr_open_mem8
 * Memory framebuffer depth 8 open routine
 *
 ****/
SCREEN
sh_scr_open_mem8(name, scr)
/*    --needs--			 */
	char	*name;
FAST	SCREEN	scr;
{
extern	PATH_FUNC sh_fb_path_fun[];
extern	RND_FUNC sh_fb_rtm_fun[];
extern	CLASS_OPER sh_Ops_Cmap8[];
local	CLASS_OPER ops_mem8[];

static	CLASS_DEF class_mem8[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },		/* SCREEN */
	{ 0, ops_mem8 },	/* RASTER */
	{ 0, sh_Ops_Cmap8 },	/* CMAP */
};

	if (!NewType_Class(SCR_DEV_MEM8, 0, class_mem8, 4))
	  {
	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
	scr->SCR_PHYS_DEV = SCR_DEV_MEM8;
	scr->SCR_VIRT_DEV = SCR_DEV_MEM8;
	scr->SCR_DEPTH = 8;
	scr->scr_depth_index = RAS_DEPTH_8;
	scr->SCR_MAX_PLANE_MASK = 255;
	scr->SCR_DEV_FD = -1;
	scr->SCR_CMAP_SIZE = 256;
	scr->SCR_PATH_FUN =  sh_fb_path_fun;
	scr->SCR_TRANS_FUN =  sh_fb_rtm_fun;
	scr->SCR_STROKE_FUN = stroke_fun;
	scr->SCR_DASH_FUN = dash_fun;
	scr->SCR_FILL_FUN = fill_fun;
	scr->SCR_COPY_FUN = copy_fun;
	scr->SCR_GLYPH_FUN = glyph_fun;
	return (scr);
}
#endif	/* SH_NO_DEPTH8 */
