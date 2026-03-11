#ident "@(#)m1Ras.c	23.14 92/03/24 LIBSHAPES/DD SMI"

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
 *      @   @   @
 *      @@ @@  @@
 *      @ @ @   @
 *      @   @   @
 *      @   @  @@@
 *
 *	Depth 1 memory raster routines
 *
 ****/
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_win_grab.h"
#include "di/path.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"

#ifdef NEWSHAPE
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(x)  ((int)(x))
#endif /* NEWSHAPE */

extern	Unsgn32	sh_FB_ROP_TRANS[];
extern	Unsgn8	sh_reverse_src_rop[];

#define NOT_VALID 		((RND_FUNC) NULL)
#define DISPATCH_CAST(a)	((RND_FUNC) a) 

/*
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape 		table[fillstyle, rop, PE]
 *	stroke_line		table[fillstyle, shade]
 *	stroke_rnd_curve	function
 *	invalid
 *	parse_curve		function
 *
 *	fill_shape 		table[fillstyle, rop, PE]
 *	fill_line		NULL
 *	invalid
 *	fill_pgon		table[# edges - 3][shade]
 *	parse_curve		function
 *
 *	copy_raster		table[rop, PE]
 *
 *	glyph			table[fillstyle]
 */

/*
 * A Fillstyle Table is:
 *      2 bit table: {solid, texture, opaque_stippled, stippled}
 *	use Get_Context(ctx, CTX_FILL_STYLE) (masks off shade/depth bit)
 *
 * A Fillstyle+Shape Table is:
 *      3 bit table: {solid, texture, opaque_stippled, stippled,
 *                    shade, shade,   shade,           shade    }
 *      bit 2 set to indicate shading or depth cueing
 *	use ctx->CTX_FILL_STYLE (includes shade/depth bit)
 *
 * A Fillstyle+ROP+PE Table is:
 *	6 bit table: bit 0 = plane enable, bits 1-2 = ROP, bits 3-4 = fillstyle
 *	use ctx->ctx_draw_disp (fillstyle,ROP,PE in above format)
 */
extern	void	sh_mem_fill_shape();	/* solid filled shape */
extern	void	sh_mem_STRS_1_d(); 	/* stipple shape ROP_DRAW */
extern	void	sh_mem_STRS_1_g(); 	/* stipple shape ROP_GENERIC */
extern	void	sh_mem_TXRS_1_d(); 	/* texture/opaque stipple ROP_DRAW */
extern	void	sh_mem_TXRS_1_g(); 	/* texture/opaque stipple ROP_GENER */

#ifndef	SH_NO_GLYPHS
extern	void	sh_mem1_FLGLs___(); 	/* solid filled glyph */
extern	void	sh_mem_STGLs___(); 	/* stippled glyph */
extern	void	sh_mem_TXGLs___(); 	/* texture glyph */
#endif	/* SH_NO_GLYPHS */

extern	void	sh_mem_CPRS_1_d();	/* copy raster ROP_DRAW */
extern	void	sh_mem_CPRS_1_g();	/* copy raster ROP_GENERIC */

extern  void	sh_fb_render_curve_2d(); /* stroked curve rendering */
extern	void	sh_fb_Vect();		/* thin, solid vector */
extern	void	sh_fb_Dash_Vect();	/* thin, dashed vector */
extern 	void	sh_fb_L2Ds();		/* thin, textured vector */
extern 	void	sh_fb_Area_Shape();	/* area clipped to rectangle */
extern 	void	sh_fb_Quad_Shape();	/* quad clipped to rectangle */
extern 	void	sh_fb_Triangle_Shape();	/* triangle clipped to rectangle */
extern 	void	sh_fb_A2Ds();		/* area clipped to shape */
extern 	void	sh_fb_Q2Ds();		/* area clipped to shape */
extern 	void	sh_fb_T2Ds();		/* area clipped to shape */
extern	void	sh_fb_curve_disp();	/* curve dispatch setup */

/*
 * fill_shape: fill a shape with color or texture
 * This table really only depends on fill style for dispatching
 * (all combinations of ROP,PE are the same). It is in this format
 * to be consistent with other fill_shape tables so that depth-independent
 * code can dispatch them the same.
 * sh_mem_fill_shape    Fill shape with solid color
 * sh_mem_TeXs___       Fill shape with texture (multiple colors)
 * sh_mem_OSTs___       Fill shape with opaque stipple (fgnd,bkgnd)
 * sh_mem_STPLs___      Fill shape with stipple (fgnd only)
 */
static	RND_FUNC	fill_shape[] = { /* fillstyle, rop, pe */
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

	sh_mem_TXRS_1_d,
	sh_mem_TXRS_1_d,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_TXRS_1_d,
	sh_mem_TXRS_1_d,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	sh_mem_TXRS_1_g,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_mem_STRS_1_d,
	sh_mem_STRS_1_d,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	sh_mem_STRS_1_g,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID	};		

/*
 * Solid vector dispatch table
 * sh_fb_Vect   solid, thin vectors rendered individually to each
 *              rectangle in the clip shape (sh_386_fb_Vec is 386i version)
 * sh_fb_L2Ds   Textured, opaque stippled or stippled thin vectors
 *              vector shape made and filled with texture
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * Depth-cueing is ignored in monochrome (same as solid, thin vectors)
 */
static	RND_FUNC	vec[] = { /* fillstyle + shade */
	sh_fb_Vect,		/* solid */
	sh_fb_L2Ds,		/* texture */
	sh_fb_L2Ds,		/* opaque stipple */
	sh_fb_L2Ds,		/* stipple */

	};		

/*
 * Dashed vector dispatch table
 * sh_fb_Dash_Vect   dashed, thin vectors rendered individually to each
 *              rectangle in the clip shape
 * sh_fb_D2Ds   Textured, opaque stippled or stippled thin, dashed vectors
 *              vector shape made and filled with texture
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * Depth-cueing is ignored in monochrome (same as solid, thin vectors)
 */
static	RND_FUNC	dash[] = { /* fillstyle + shade */
	sh_fb_Dash_Vect,	/* solid */
	sh_fb_L2Ds,		/* texture */
	sh_fb_L2Ds,		/* opaque stipple */
	sh_fb_L2Ds,		/* stipple */

	};		

/*
 * Polygon dispatch table
 */
static	RND_FUNC	pgon_rect[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_Triangle_Shape,	/* triangle */
	sh_fb_Quad_Shape,	/* quad */
	sh_fb_Area_Shape,	/* general polygon */
	sh_fb_Area_Shape,	/* general polygon */
};

	
static	RND_FUNC	*area_rect[] = { /* fill style, shade dispatch */
	pgon_rect,		/* solid */
	pgon_rect,		/* texture */
	pgon_rect,		/* opaque stipple */
	pgon_rect,		/* stipple */
	};

static	RND_FUNC	pgon_shape[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_T2Ds,	/* triangle */
	sh_fb_Q2Ds,	/* quad */
	sh_fb_A2Ds,	/* general polygon */
	sh_fb_A2Ds,	/* general polygon */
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

	DISPATCH_CAST(fill_shape),	   /* stroke clipped to a shape */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,
};

static	RND_FUNC	fill_fun[] = {
	DISPATCH_CAST(fill_shape),	/* area clipped to rectangle */
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_rect),
	sh_fb_curve_disp,
	
	DISPATCH_CAST(fill_shape),	/* area clipped to shape */
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_shape),
	sh_fb_curve_disp,
};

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
 * This table depends on ROP and PE for dispatching, PE is included
 * for consistency with other pixel depths.
 */
static	RND_FUNC	copy_fun[] = {	/* ROP, PE */
	sh_mem_CPRS_1_d,
	sh_mem_CPRS_1_d,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	sh_mem_CPRS_1_g,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID };


static	RND_FUNC	glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
	sh_mem1_FLGLs___,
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
extern	void	sh_mem1_Path_Raster();
local	void	write_ras();
local	void	display_ras();
local	void	store_ras();
local	void	color_ras();
local	void	shape_ras();
local	void	vectors_ras();

static	CLASS_OPER  ops_mem1[RAS_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* print */
		NULL,		/* read */
(CLASS_OPER)	write_ras,
(CLASS_OPER)	display_ras,
(CLASS_OPER)	store_ras,

		NULL,		/* attach */
(CLASS_OPER)	sh_mem1_Path_Raster,
(CLASS_OPER)	color_ras,
		NULL,		/* clear */
		NULL,		/* dispatch */
		NULL,		/* glyph */
		NULL,		/* image */
		NULL,		/* points */
		NULL,		/* clip */
(CLASS_OPER) 	shape_ras,
(CLASS_OPER) 	vectors_ras,
};


#if 0
static	Unsgn8	sh_reverse_dst_rop [16] = {
	15, 13, 14, 12,
	 7,  5,  6,  4,
	11,  9, 10,  8,
	 3,  1,  2,  0
};
#endif

	Unsgn8	sh_reverse_src_rop [16] = {
	 0,  4,  8, 12,
	 1,  5,  9, 13,
	 2,  6, 10, 14,
	 3,  7, 11, 15
};


/****
 *
 * Display_Raster(srcras, ctx, shape)
 *
 * If shape == -1 assumes that context clip path has been completely
 * precalculated and needs no further intersection with source raster.
 *
 ****/
static void
display_ras(srcras, ctx, shape)
/*    --needs--			 */
FAST	RASTER srcras;
FAST	CONTEXT ctx;
	SHAPE	shape;
{
/*    --uses--			 */
extern	Unsgn32	sh_FB_ROP_TRANS[];
extern	SHAPE	sh_shape_temp, sh_shape_temp1;
FAST	RASTER	dstras = ctx->CTX_RASTER;
	SHAPE	tshape, srcshape;
FAST	Sgn32	x, y;

	Lock_Cursor;
	if (Clip_Raster(dstras, ctx))
	  {
	    FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_col = APPLY_CMAP_1(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_fill_style = (int) CTX_FILL_SOLID;
	    if (ctx->CTX_FILL_STYLE == CTX_FILL_OPAQUE_STIPPLED)
	      {
/*
 * if foreground color and background color are identical
 * and opaque stippling is selected force fill style
 * to use solid fill and switch to the area fill pipeline
 */
	       if ((FB_bcol =
		    APPLY_CMAP_1(dstras->RAS_CMAP,
				 &(ctx->CTX_BACK_COLOR))) == FB_col)
		 {
		  Dispatch_Raster(dstras, FB_attrs, RND_Shape);
		  RenderShape(dstras, FB_attrs, &(dstras->ras_clip_shape));
		  Unlock_Cursor;
		  return;
		 }
/*
 * if foreground color is 0 and we are either
 * opaque stippling or stippling then reverse source rop
 */
	      if (!FB_col)
		{
		 FB_rop = sh_reverse_src_rop[FB_rop];
		 FB_disp = sh_FB_ROP_TRANS [FB_rop] << FB_ROP_SHIFT;
		}
	      }
            FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(dstras->RAS_ORG.x);
            FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(dstras->RAS_ORG.y);
	    x = floorfr(FB_pen.x); y = floorfr(FB_pen.y);
/*
 * Get the clip shape of the source raster.
 * If a SHAPE is specified, it will be used.
 * Otherwise, it is the bounding box of the source raster.
 * Intersect the source and destination clip areas.
 */
	    FB_pen.x -= fracti(srcras->RAS_ORG.x); /* subtract src raster */
	    FB_pen.y -= fracti(srcras->RAS_ORG.y);
	    if ((Sgn32)shape == -1) tshape = &(dstras->ras_clip_shape);
	    else
	      {
	        if (!shape)
	          {
	            if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
			    Get_Raster(srcras, RAS_WIDTH),
			    Get_Raster(srcras, RAS_HEIGHT))))
		      {
		        Unlock_Cursor;
		        return;
		      }
	            tshape = Intersect_Shape(srcshape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	          }
	        else
	          {
	           Translate_Shape(shape, x, y);
	           tshape = Intersect_Shape(shape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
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
 * of the two clip area.
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dstras->ras_screen, SCR_COPY_FUN))
			[FB_disp];
	    Dispatch_Raster(srcras,0,-1);
	    RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);
	  }
	Unlock_Cursor;
}

/****
 *
 * Write_Raster(ras, data, type)
 * Write the user's image data into the specified raster.
 * Special cases unaligned source rasters.
 *
 ****/
static void
write_ras(ras, data, type)
/*    --needs--                  */
FAST    RASTER  	ras;		/* RASTER object */
FAST    Unsgn8		*data;		/* -> data area */
FAST    RAS_data_type 	type;
{
	RASTER          temp_ras;
	Unsgn8		*save_ptr;
	POINT_2D        org;

        if (!data) return;
	Lock_Cursor;
	if (Shape_Raster(ras))
	  {
	    FB_col = 1;
	    FB_bcol = 0;
	    FB_disp = 0;
	    FB_rop = CTX_ROP_DRAW;
#ifndef	ADD_OOM_CHECKS
	    temp_ras = Create_Raster(RAS_MEMORY, NULL);
#else
	    if (!(temp_ras = Create_Raster(RAS_MEMORY, NULL))) return;
#endif	ADD_OOM_CHECKS
	    Set_Raster(temp_ras, RAS_DEPTH, 1);
	    if (ras->ras_depth_index != RAS_DEPTH_1)
	      {
		Destroy_Obj(temp_ras);
		Error_Internal(SH_RAS_UNS_COMB,
		    "Write_Raster: Unsupported raster depth combination.");
		Unlock_Cursor;
		return;
	      }
	    Set_Raster(temp_ras, RAS_DIM, Get_Raster(ras, RAS_DIM));
	    org.x = fracti(Get_Raster(ras, RAS_XORG));
	    org.y = fracti(Get_Raster(ras, RAS_YORG));
	    save_ptr = temp_ras->RAS_DATA;
	    temp_ras->RAS_DATA = data;

	    temp_ras->RAS_LINEBYTES = (Get_Raster(ras, RAS_WIDTH) + 7) / 8;
	    temp_ras->RAS_LINEBYTES =
		((type & RAS_ALIGN_8) ? temp_ras->RAS_LINEBYTES :
		((type & RAS_ALIGN_16) ? (temp_ras->RAS_LINEBYTES + 1) & ~1 :
		(temp_ras->RAS_LINEBYTES + 3) & ~3));
	    if (type & RAS_ALIGN_32)
	      {
	        FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[0];
	        RenderCopy(ras, FB_attrs, &(ras->RAS_CLIP_AREA),temp_ras,&org);
	      }
	    else
		sh_mem_CPRS_1(ras,FB_attrs,&(ras->RAS_CLIP_AREA),temp_ras,&org);

	    temp_ras->RAS_DATA = save_ptr;
	    Destroy_Obj(temp_ras);
	  }
	Unlock_Cursor;
}


/****
 *
 * Store_Raster(ras, ctx)
 * Store screen area of context into raster.
 *
 ****/
static void
store_ras(ras, ctx)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;
{
extern	SHAPE	sh_shape_temp;
	SHAPE	shape, srcshape;
FAST	RASTER	srcras;
FAST	Sgn32	x, y;

	Lock_Cursor;
	if ( Clip_Raster(ctx->CTX_RASTER, ctx) && Shape_Raster(ras) )
	  {
	    FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	    FB_rop = ctx->CTX_ROP;
	    srcras = Get_Context(ctx, CTX_RASTER);
	    shape = &(ras->RAS_CLIP_AREA);
	    FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	    FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen
 * space). This is just the bounding box of the raster (not
 * the clip path).
 */
	    FB_pen.x = fracti(ras->RAS_ORG.x) - FB_pen.x;
	    FB_pen.y = fracti(ras->RAS_ORG.y) - FB_pen.y;
	    x = floorfr(FB_pen.x);
	    y = floorfr(FB_pen.y);
	    srcshape = &(srcras->ras_clip_shape);
	    Translate_Shape(srcshape, x, y);
	    shape = Intersect_Shape(srcshape, shape, sh_shape_temp);
	    Translate_Shape(srcshape, -x, -y);
/*
 * Copy the source raster into the destination, using the
 * intersection of the two clip paths
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[FB_disp];
	    RenderCopy(ras, FB_attrs, shape, srcras, &FB_pen);
	  }
	Unlock_Cursor;
}


/****
 *
 * Color_Raster(ras, col)
 * Load color into raster. This can possible change the
 * dispatching for shape filling routines. FB_disp may
 * need to be re-set.
 *
 ****/
static void
color_ras(ras, col)
/*    --needs--			 */
	RASTER	ras;
FAST	COLOR	*col;
{
FAST	CMAP	cmap = ras->RAS_CMAP;
	int	draw_disp = FB_ctx->ctx_draw_disp & FB_ROP_FIELD;

	FB_col = APPLY_CMAP_1(cmap, col);
	if (FB_fill_style == CTX_FILL_SOLID) return;
	if (FB_fill_style == CTX_FILL_STIPPLED)
	  {
           if (!FB_col && draw_disp)
             {
              FB_rop = sh_reverse_src_rop[FB_rop];
              draw_disp = sh_FB_ROP_TRANS[FB_rop] << FB_ROP_SHIFT;
             }
          }
	FB_disp = draw_disp;
}

/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on depth 1 raster.
 *
 * options are:
 *   SHAPE_NOCLIP	Do not clip to context/raster clip
 *   SHAPE_DEVICE	Shape is in device coordinates (default is
 *			raster coordinates which needs translation)
 *   SHAPE_REPEAT	Repeat with same internal attributes as
 *			previous call - do not validate clip / attributes.
 *   SHAPE_RECTLIST	Shape is actually an X11 polyrectangle list.  List
 *			is assumed to be in raster coordinates.  
 *    NOTE - for polyrectangle list the coordinates are still in shorts
 *    although the shape data may be stored in longs.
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
static	int	save_opt;
FAST	ENTRY	x, y;
	int	i, minx, miny;
	Sgn16	*xp;
static	Static_Obj(temp_shape, static struct class_SHAPE);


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
	   FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	   FB_disp = sh_FB_ROP_TRANS[FB_rop] << FB_ROP_SHIFT;
	   if (FB_fill_style = ctx->CTX_FILL_STYLE)
	      {
	       FAST int draw_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
               FB_fill_style &= CTX_FILL_STIPPLED;
	       FB_fill_raster = ctx->CTX_FILL_RASTER;
	       FB_fill_origin = ctx->CTX_FILL_ORG;
	       FB_bcol = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
               switch (FB_fill_style)
	         {
                  case CTX_FILL_OPAQUE_STIPPLED:
                  if (FB_col == FB_bcol) FB_fill_style = CTX_FILL_SOLID;
              	  if (!FB_col && FB_fill_style)
                    {
                     FB_rop = sh_reverse_src_rop[FB_rop];
                     draw_disp = sh_FB_ROP_TRANS[FB_rop] << FB_ROP_SHIFT;
                    }
		  break;
                  case CTX_FILL_STIPPLED:
                  if (!FB_col && (FB_rop != CTX_ROP_DRAW))
                    {
                     FB_rop = sh_reverse_src_rop[FB_rop];
                     draw_disp = sh_FB_ROP_TRANS[FB_rop] << FB_ROP_SHIFT;
                    }
                 }
               FB_disp = draw_disp;
	      }
	   FB_rnd_shape = ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
                Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
                [RND_Shape][(FB_fill_style << FB_STYLE_SHIFT) | FB_disp];
	  }

        if (!(save_opt & SHAPE_NOCLIP))
	   if (Get_Shape( &(ras->ras_clip_shape), SHAPE_EMPTY)) goto exit;

	switch (save_opt)
	  {
	   case 0:
	   case SHAPE_REPEAT:
	   case SHAPE_RECT_CLIP:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT:
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);
	   Intersect_Shape(&(ras->ras_clip_shape),shape,sh_shape_display_temp);
#ifdef NEWSPLATE
	   /* for newsplate recording must have the FB_ctx set  */
           if ( ras && Get_Raster(ras,RAS_TYPE)==RAS_RECORD) {
	       FB_ctx = ctx;
	   }
#endif /* NEWSPLATE */		       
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
 * Vectors_Raster(ras, ctx, pts, count, type, xoff, yoff);
 * Display_Vectors(ctx, pts, count, type, xoff, yoff);
 *
 * Display untransformed vectors on raster.  
 * 
 * pts is a list of signed 16 bit x,y pairs.
 * count is the total number of vertices or segments.
 * types are: 0 = absolute polyline with first vertex assumed to be abs. move.
 *	      1 = relative polyline with first vertex assumed to be abs. move.
 *	      2 = absolute line segments (move, draw, move, draw, ...).
 *    NOTE - for pts the coordinates are always in shorts
 *    regardless of the size of a shape ENTRY
 * xoff and yoff are per vector offsets to adjust for X11 window borders.
 *
 ****/
static void
vectors_ras(ras, ctx, pts, count, type, xoff, yoff)
/*    --needs--		 */
	FAST RASTER ras;	/* raster */
	FAST CONTEXT ctx;	/* context to display in */
	FAST Sgn16 *pts;	/* vector list  => ALWAYS 16 bit. */
	Unsgn32 count;		/* total number of vertices or segments */
	Unsgn32 type;		/* type of vector list */
	Sgn32 xoff;		/* border offset */
	Sgn32 yoff;		/* border offset */
{
	extern Unsgn32 sh_FB_ROP_TRANS[];
	extern Unsgn8 sh_reverse_src_rop[];
	RND_FUNC *rnd_func;
	void sh_fb_Vectors_Path();
	void sh_fb_Vectors_RenderLine();

	Lock_Cursor;		/* lock out cursor updates */
	wg_lock(ras);		/* lock if grabbed window */
	if (!Clip_Raster(ras, ctx))
		goto exit;	/* validate clip */

	FB_fill_style = ctx->CTX_FILL_STYLE;

	/* use paths */
	if ((ctx->CTX_LINE_SIZE > 0) ||
		(ctx->CTX_LINE_STYLE && FB_fill_style)) {
		sh_fb_Vectors_Path(ctx, pts, count, type, xoff, yoff);
		goto exit;
	}

	CHK_CURSOR_DEV(ras, ras->ras_clip_shape.SHAPE_YMIN,
		ras->ras_clip_shape.SHAPE_YMAX,
		ras->ras_clip_shape.SHAPE_XMIN,
		ras->ras_clip_shape.SHAPE_XMAX);

	xoff += ras->RAS_ORG.x;
	yoff += ras->RAS_ORG.y;

	FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_COLOR));

	FB_plane_enable = ~0;
	FB_rop = ctx->CTX_ROP;
	FB_xorg = fracti(ras->RAS_ORG.x);
	FB_yorg = fracti(ras->RAS_ORG.y);
	FB_area_style = ctx->CTX_AREA_STYLE;
	FB_disp = sh_FB_ROP_TRANS[FB_rop] << FB_ROP_SHIFT;
	FB_ctx = ctx;

	if (ctx->CTX_LINE_STYLE) {
		FB_bcol = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		{
		    PATTERN     tDashPat;
		    int         tDashOff;
		    tDashPat = Get_Context(ctx, CTX_LINE_PATTERN);
		    tDashOff = (int)Get_Pat(tDashPat, PAT_OFFSET);
		    FB_dash_offset = tDashOff;
		    FB_dash_pat = (fract *)Get_Pat(tDashPat, PAT_DATA);
		}
		FB_dash_idx = 0;

		rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			Get_Screen(ras->ras_screen, SCR_DASH_FUN);
	}
	else {
		rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
	}

	FB_rnd_line = ((RND_FUNC **) rnd_func)
		[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];

	if (FB_fill_style) {
		FAST int draw_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;

		FB_fill_style &= CTX_FILL_STIPPLED;
		FB_fill_raster = ctx->CTX_FILL_RASTER;
		FB_fill_origin = ctx->CTX_FILL_ORG;
		FB_bcol = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		switch (FB_fill_style) {
		case CTX_FILL_OPAQUE_STIPPLED:
			if (FB_col == FB_bcol)
				FB_fill_style = CTX_FILL_SOLID;
			if (!FB_col && FB_fill_style) {
				FB_rop = sh_reverse_src_rop[FB_rop];
				draw_disp =
					sh_FB_ROP_TRANS[FB_rop] <<
					FB_ROP_SHIFT;
			}
			break;

		case CTX_FILL_STIPPLED:
			if (!FB_col && (FB_rop != CTX_ROP_DRAW)) {
				FB_rop = sh_reverse_src_rop[FB_rop];
				draw_disp =
					sh_FB_ROP_TRANS[FB_rop] <<
					FB_ROP_SHIFT;
			}
			break;
		}
		FB_disp = draw_disp;
	}

#if sparc
	/* solid, zero width... */
	if (!ctx->CTX_LINE_STYLE && !FB_fill_style) {
#ifndef NEWSHAPE
		(void) sh_fb_DC_Vectors(ras, pts, count, type, xoff, yoff);
#else
	    int npts,i;
	    ENTRY *longpts;
	/* sh_fb_DC_Vectors will be using ENTRY for pts - which is 32 bits */
	        npts = ((type==2) ? (count*4) : (count*2));
	        longpts = (ENTRY *)palloc(0, npts*sizeof(ENTRY));
		for ( i=0; i<npts; i++) {
		    *(longpts+i) = *(pts+i);
		}
		(void) sh_fb_DC_Vectors(ras,longpts, count, type, xoff, yoff);
#endif /* NEWSHAPE */
		goto exit;
	}
#endif

	FB_rnd_shape = ((RND_FUNC **) rnd_func)
		[RND_Shape][(FB_fill_style << FB_STYLE_SHIFT) | FB_disp];

	/* do it line by line */
	sh_fb_Vectors_RenderLine(ras, pts, count, type, xoff, yoff);

exit:
	wg_unlock(ras);
	Unlock_Cursor;
}


#ifndef SH_NO_CURSOR
/****
 *
 * Updatecolors_Cursor(curs)
 * This function recalculates and sets the device representation of the 
 * cursor colors based on the current 24-bit foreground and background 
 * colors.
 *
 * For MEM1, the colors are converted to pixel values of 0 and 1.
 * The 24-bit RGB color is first converted to a gray level using
 * the NTSC conversion formula.  The value is then thresholded
 * to get either black or white.  In this threshold, a level < 127 is 
 * black, and greater is white.  
 *
 * The final step of the conversion is to assign pixel 1 to black and
 * pixel 0 to white.   This mapping is specific to most of Sun's monochrome
 * frame buffers and plane groups (e.g. BW2).
 *
 * PORTING NOTE: if your device has a different black/white-to-pixel mapping,
 * you should make a copy of this routine and specialize it.
 *
 * CURS_UPDATE_IMAGE is returned if the device-dependent color representation
 * has changed and the screen image needs to be manually redrawn in order for 
 * this change to be visible.  If the device-dependent color representation
 * hasn't changed, CURS_NO_UPDATE_IMAGE is returned.  Since this routine
 * supports the indexed monochrome cursor case (in which the cursor has actual
 * display memory bits devoted to it), it can return either value, depending
 * on whether the foreground or background bit value has changed.
 ****/
int
sh_mem1_updatecolors_cursor(curs)
/*    --needs--			 */
    FAST CURSER curs;
{
    /* --uses--			 */
    Unsgn32	gray;
    Unsgn32	pixel;
    int		status = CURS_NO_UPDATE_IMAGE;

    /* calculate best foreground pixel */
    gray = NTSCgray(curs->CURS_COLOR.c_rgb.r, curs->CURS_COLOR.c_rgb.g,
			curs->CURS_COLOR.c_rgb.g);
    pixel = (gray < SH_COLOR_WHITE_THRESHOLD) ? 1 : 0;

    /* change device representation if different from current */
    if (Get_Col_Index(&curs->curs_color_frgd) != pixel) {
	Color_Index(&curs->curs_color_frgd, pixel);
	status = CURS_UPDATE_IMAGE;
    }

    /* calculate best background pixel */
    gray = NTSCgray(curs->CURS_BACK_COLOR.c_rgb.r, curs->CURS_BACK_COLOR.c_rgb.g,
			curs->CURS_BACK_COLOR.c_rgb.g);
    pixel = (gray < SH_COLOR_WHITE_THRESHOLD) ? 1 : 0;

    /* change device representation if different from current */
    if (Get_Col_Index(&curs->curs_color_bkgd) != pixel) {
	Color_Index(&curs->curs_color_bkgd, pixel);
	status = CURS_UPDATE_IMAGE;
    }

    return status;
}
#endif /*SH_NO_CURSOR*/


/****
 *
 * Dispatch functions for MEM1 CURSOR operations
 * 
 * Everything is inherited from GENERIC except Updatecolors_Cursor().
 *
 ****/
static CLASS_OPER sh_Ops_Cursor1[CURS_OPERS] = {
    NULL,			/* destroy */
    NULL,			/* init */
    NULL,			/* get */
    NULL,			/* set */

#ifndef	SH_NO_CURSOR
    NULL,			/* install */
    NULL,			/* remove */
    NULL,			/* display */
    (CLASS_OPER) sh_mem1_updatecolors_cursor,
#endif /*SH_NO_CURSOR*/
};


/****
 *
 * sh_scr_open_mem1
 * Memory framebuffer depth 1 open routine
 *
 ****/
SCREEN
sh_scr_open_mem1(name, scr)
/*    --needs--			 */
	char	*name;
FAST	SCREEN	scr;
{
extern	PATH_FUNC   sh_fb_path_fun[];
extern	RND_FUNC   sh_fb_rtm_fun[];
extern	CLASS_OPER sh_Ops_Cmap1[];

static	CLASS_DEF class_mem1[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },		/* SCREEN */
	{ 0, ops_mem1 },	/* RASTER */
	{ 0, sh_Ops_Cmap1 },	/* CMAP */
#ifndef SH_NO_CURSOR
        { 0, sh_Ops_Cursor1 },	/* CURSOR */
#endif /*SH_NO_CURSOR*/
};

#ifndef SH_NO_CURSOR
	if (!NewType_Class(SCR_DEV_MEM1, 0, class_mem1, 5))
#else
	if (!NewType_Class(SCR_DEV_MEM1, 0, class_mem1, 4))
#endif /*SH_NO_CURSOR*/
	  {
	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
	scr->SCR_PHYS_DEV = SCR_DEV_MEM1;
	scr->SCR_VIRT_DEV = SCR_DEV_MEM1;
	scr->SCR_DEPTH = 1;
	scr->scr_depth_index = RAS_DEPTH_1;
	scr->SCR_MAX_PLANE_MASK = 1;
	scr->SCR_DEV_FD = -1;
	scr->SCR_CMAP_SIZE = 2;
	scr->SCR_PATH_FUN = sh_fb_path_fun;
	scr->SCR_TRANS_FUN = sh_fb_rtm_fun;
	scr->SCR_STROKE_FUN = stroke_fun;
	scr->SCR_DASH_FUN = dash_fun;
	scr->SCR_FILL_FUN = fill_fun;
	scr->SCR_COPY_FUN = copy_fun;
	scr->SCR_GLYPH_FUN = glyph_fun;
	return (scr);
}


