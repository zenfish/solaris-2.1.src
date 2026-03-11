#ident "@(#)cg2Ras.c	23.18 92/03/24 LIBSHAPES_DD_CG2 SMI"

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
 * CG2 memory framebuffer raster operations
 *
 */

#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_glyph.h"
#include "sh_draw.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"
#include "di/path.h"
#include "di/fb_ctx.h"

#include <sys/types.h>
#ifdef SYSV
#include <sys/memreg.h>
#include <sys/cg2reg.h>
#else
#include <pixrect/memreg.h>
#include <pixrect/cg2reg.h>
#endif
#include "ras.h"
#include <sys/ioctl.h>
#include <sys/ioccom.h>
#ifdef SYSV
#include <sys/fbio.h>
#include <sys/unistd.h>
#else
#include <sun/fbio.h>
#endif

/****
 * The only files Shapes needs below are cms.h and win_ioctl.h.  All the
 * others are needed for those two files to have all their needs defined.
 ****/
#ifndef NO_SUNVIEW
#include <sys/time.h>
#ifdef SYSV
#include <sys/rect.h>
#include <sys/rectlist.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#else /* SYSV */
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>
#endif /* SYSV */
#endif /* NO_SUNVIEW */

#ifdef WGAUXDEV
#include "sh_win_grab.h"
#endif WGAUXDEV
/* Round value up to specified granularity -- gran must be a power of two */
#define	roundup(val, gran) ((val) + (gran) - 1 & ~((gran) - 1))

/****
 *
 * sh_ROP_to_CG2_{MODE,OP}[] are translation vectors that map
 * Shapes context/raster ROPS to CG2 modes and operations,
 * respectively. Mapping via sh_ROP_to_CG2_MODE yields the
 * mode corresponding to ROP which may or may not require a
 * hidden destination read (see cg2 prog. ref. man. 1.6, 2.5).
 * Rather than do the time consuming preread read for all ROPS
 * we use the ROP as an index into this vector to get the
 * appropriate mode. Similarly, mapping via sh_ROP_to_CG2_OP
 * translates ROPs into the corresponding CG2 function bit
 * patterns (see cg2 programmer's reference manual 2.6.2).
 *
 * Notes: Requires of ras_cg235_int.h to compile correctly.
 *
 ****/
Unsgn8	sh_ROP_to_CG2_PIX_MODE [] = {
	SRWPIX, SWWPIX,	SWWPIX,	SWWPIX,	
	SWWPIX,	SWWPIX,	SWWPIX,	SWWPIX,	
	SWWPIX,	SWWPIX,	SRWPIX,	SWWPIX,	
	SRWPIX,	SWWPIX,	SWWPIX,	SRWPIX
};

Unsgn8	sh_ROP_to_CG2_FUNC [] = {
	0x00,   /* clear */     0x11,   /* nor */       0x22,   /* erase */
	0x33,   /* draw inv */  0x44,   /* erase rev */ 0x55,   /* invert */
	0x66,   /* xor */       0x77,   /* nand */      0x88,   /* and */
	0x99,   /* equiv */     0xaa,   /* no op */     0xbb,   /* paint inv*/
	0xcc,   /* draw */      0xdd,   /* paint rev */ 0xee,   /* paint */
	0xff,   /* set */
};

/***
 *  sh_{l,r}mask[] is a set of scanline boundry masks indexed
 *  by the low 4 bits of a cg2 pixel pointer. The mask is posted
 *  in the cg2 ropc mask registers when operating in parallel 
 *  pixel mode to ensure that scanline boundries which are rounded
 *  to the nearest short word do not effect neighboring pixels.
 *
 *  Note: 0 bits of mask allow corresponding source pixel bit to
 *  be blended with destination and pattern, while 1's cause 
 *  destination bits to blend with pattern while ignoring source
 *  (See cg2 programmer's ref. man. sec. 2.6.4).
 ***/
Unsgn16	sh_cg2_lmask[] = { 
	 0x0000, 0x8000, 0xc000, 0xe000, 0xf000, 0xf800, 0xfc00, 0xfe00, 
	 0xff00, 0xff80, 0xffc0, 0xffe0, 0xfff0, 0xfff8, 0xfffc, 0xfffe,
};

Unsgn16	sh_cg2_rmask[] = {
	 0x7fff, 0x3fff, 0x1fff, 0x0fff, 0x07ff, 0x03ff, 0x01ff, 0x00ff,
	 0x007f, 0x003f, 0x001f, 0x000f, 0x0007, 0x0003, 0x0001, 0x0000,
};

#define NOT_VALID               ((RND_FUNC) NULL)
#define DISPATCH_CAST(a)        ((RND_FUNC) a)

/*
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape		table[fillstyle,rop,pe]
 *	stroke_line		function
 *	stroke_curve		function
 *	invalid
 *	pipe_curve		curve pipeline
 *
 *	fill_shape 		table[fillstyle,rop,pe]
 *	fill_line		NULL
 *	invalid
 *	fill_pgon		table[fillstyle,shade][# edges - 3]
 *	pipe_curve		curve pipeline
 *
 *	raster_copy		table[rop,pe]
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
 * A Fillstyle+ROP+PE table is dispatched with:
 *	fill style, ROP and plane enable
 *	use ctx_draw_disp, masking off appropriate bits
 */
extern	void	sh_cg2_FLRSs8pd(); 	/* fill raster, rop=draw */
extern	void	sh_cg2_FLRSs8pg(); 	/* fill raster, generic rop */
extern	void	sh_cg2_TXRSsx8pg(); 

extern	void	sh_cg2_CPRS_8pg();	/* copy raster */

extern	void	sh_fb_Area_Shape();	/* area clipped to rectangle */
extern	void	sh_fb_Quad_Shape();	/* quad clipped to rectangle */
extern	void	sh_fb_Triangle_Shape();	/* triangle clipped to rectangle */
extern	void	sh_fb_A2Ds();		/* area clipped to shape */
extern	void	sh_fb_Q2Ds();		/* quad clipped to shape */
extern	void	sh_fb_T2Ds();		/* triangle clipped to shape */
extern	void	sh_fb_curve_disp();	/* curve dispatch setup */
extern  void	sh_fb_render_curve_2d(); /* stroked curve rendering */
extern	void	sh_fb_Vect();		/* thin, solid vector */
extern	void	sh_fb_Dash_Vect();	/* thin, dashed vector */
extern	void	sh_fb_L2Ds();		/* thin, textured vector */
extern	void	sh_cg2_FLGLs___();	/* filled glyphs */
extern	void	sh_cg2_TXGLs___();	/* textured glyphs */
extern	void	sh_cg2_STGLs___();	/* stippled glyphs */

/*
 * Dispatch Tables
 * note: These are global because rasGP.c also uses them
 */

/*
 * Solid vector dispatch table
 * sh_fb_Vect   solid, thin vectors rendered individually to each
 *              rectangle in the clip shape
 * sh_fb_L2Ds   Textured, opaque stippled or stippled thin vectors
 *              vector shape made and filled with texture
 */
static	RND_FUNC	vec[] = {	/* fillstyle, shade */
	sh_fb_Vect,	/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */
	};

/*
 * Dashed vector dispatch table
 * sh_fb_Dash_Vect   dashed, thin vectors rendered individually to each
 *              rectangle in the clip shape
 * sh_fb_D2Ds   Textured, opaque stippled or stippled dashed vectors
 *              vector shape made and filled with texture
 */
static	RND_FUNC	dash[] = {	/* fillstyle, shade */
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

static	RND_FUNC	*area_rect[] = { /* fill style dispatch */
	pgon_rect,		/* solid */
	pgon_rect,		/* texture */
	pgon_rect,		/* opaque stipple */
	pgon_rect,		/* stipple */
};

static	RND_FUNC	*area_shape[] = { /* fill style dispatch */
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
 * sh_cg2_FLRSs8pd	Fill shape with solid color, ROP draw
 * sh_cg2_FLRSs8pg	Fill shape with solid color, generic ROP
 * sh_cg2_TXRSsx8pg	Fill shape with texture or stipple
 */
static	RND_FUNC	fill_shape[] = { /* fillstyle, rop, pe */
	sh_cg2_FLRSs8pd,
	sh_cg2_FLRSs8pd,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	sh_cg2_FLRSs8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	sh_cg2_TXRSsx8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID
};


RND_FUNC	sh_cg2_stroke_fun[] = {
	DISPATCH_CAST(fill_shape),	 /* stroke clipped to rectangle */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),	 /* stroke clipped to a shape */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp
};


RND_FUNC	sh_cg2_dash_fun[] = {
	DISPATCH_CAST(fill_shape),	 /* dash clipped to rectangle */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),	 /* dash clipped to a shape */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp
};

RND_FUNC	sh_cg2_fill_fun[] = {
	DISPATCH_CAST(fill_shape),
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_rect),	/* area clipped to rectangle */
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_shape),	/* area clipped to shape */
	sh_fb_curve_disp
};


/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching, both are used just
 * for consistency with the generic frame buffer dispatching code.
 */
RND_FUNC	sh_cg2_copy_fun[] = {
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		sh_cg2_CPRS_8pg,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID
};


RND_FUNC	sh_cg2_glyph_fun[] = {	/* fillstyle */
	sh_cg2_FLGLs___,
	sh_cg2_TXGLs___,		
	sh_cg2_TXGLs___,		
	sh_cg2_STGLs___
};


/****
 *
 * Get_Raster(ras, attr)
 * Get device specific raster attribute.
 *
 * Set_Raster(ras, attr, val)
 * Set device specific raster attribute.
 *
 ****/
static int
get_raster(ras, attr)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
{
	if (attr == RAS_ANTI_ALIAS_SCALE) return RAS_AA_SCALE;
	return(0);
}


static void
set_raster(ras, attr, val)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
FAST	int	val;
{
#ifdef WGAUXDEV
    if (attr == RAS_SERVER_ONLY)
      CheckAuxDevs(ras, val);
#endif WGAUXDEV
	return;
}


/*
 * Function dispatch tables
 */
static	OBJID	null_func() { };
local	void	sh_cg2_Path_Raster();
local	void	color_ras();
local	void	clear_ras();
local	void	shape_ras();
local	void	vectors_ras();
local	void	dispatch_ras();
local	void	display_ras();
local	int	write_ras();
local	void	store_ras();

local	void	glyph_ras();

static	CLASS_OPER  ops_ras_cg2[RAS_OPERS] = {
(CLASS_OPER)	null_func,	/* destroy */
		NULL,		/* init */
(CLASS_OPER)	get_raster,
(CLASS_OPER)	set_raster,
		NULL,		/* print */
		NULL,		/* read */
(CLASS_OPER)	write_ras,
(CLASS_OPER)	display_ras,
(CLASS_OPER)	store_ras,
		NULL,		/* attach */
(CLASS_OPER)	sh_cg2_Path_Raster,
(CLASS_OPER)	color_ras,
(CLASS_OPER)	clear_ras,
(CLASS_OPER)	dispatch_ras,
(CLASS_OPER)	glyph_ras,
		NULL,		/* image */
		NULL,		/* points */
		NULL,		/* clip */
(CLASS_OPER)	shape_ras,
(CLASS_OPER)	vectors_ras,
};


/****
 *
 * Color_Raster(ras, col)
 * Load color into CG2 registers
 *
 ****/
static void
color_ras(ras, col)
/*    --needs--			 */
FAST	RASTER	ras;
FAST	COLOR	*col;
{
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, col);
	cg2_primesrc1(CG2_Ctrl_Reg(ras->RAS_DATA), CG2_ALLROP, FB_col);
}

/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on CG2 raster.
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
	      if (Get_Shape( &(ras->ras_clip_shape), SHAPE_RECT))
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
	   Intersect_Shape(&(ras->ras_clip_shape), shape, sh_shape_display_temp);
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

	   if ((shape->SHAPE_XMIN < clip->SHAPE_XMIN) ||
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
	CG2_Ctrl_Reg(ras->RAS_DATA)->ppmask.reg = 255;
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
 * xoff and yoff are per vector offsets to adjust for X11 window borders.
 *
 ****/
static void
vectors_ras(ras, ctx, pts, count, type, xoff, yoff)
/* --needs-- */
	FAST RASTER ras;	/* raster */
	FAST CONTEXT ctx;	/* context to display in */
	FAST Sgn16 *pts;	/* vector list */
	Sgn32 count;		/* total number of vertices or segments */
	Unsgn32 type;		/* type of vector list */
	Sgn32 xoff;		/* border offset */
	Sgn32 yoff;		/* border offset */
{
	void sh_fb_Vectors_Raster();

	Lock_Cursor;		/* lock out cursor updates */
	wg_lock(ras);		/* lock if grabbed window */

	/* validate clip */
	if (!Clip_Raster(ras, ctx))
		goto exit;

	CHK_CURSOR_DEV(ras, ras->ras_clip_shape.SHAPE_YMIN,
		ras->ras_clip_shape.SHAPE_YMAX,
		ras->ras_clip_shape.SHAPE_XMIN,
		ras->ras_clip_shape.SHAPE_XMAX);

	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_rop = CTX_ROP_DRAW;

	Init_CG2_for_Pixels(ras, FB_attrs);

	sh_fb_Vectors_Raster(ras, ctx, pts, count, type,
		xoff, yoff);

exit:	wg_unlock(ras);
	CG2_Ctrl_Reg(ras->RAS_DATA)->ppmask.reg = 255;
	Unlock_Cursor;
}


/****
 *
 * clear_ras(ras, ctx)
 * Clears a raster
 *
 ****/
static void
clear_ras(ras, ctx)
/*    --needs--			 */
FAST	RASTER	ras;
FAST	CONTEXT ctx;
{
	Lock_Cursor;
	wg_lock(ras);
	if (Shape_Raster(ras))
	  {
	   FB_rop = CTX_ROP_DRAW;
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	   FB_rnd_shape = ((RND_FUNC **)
	   	Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape] [0];
	   RenderShape(ras, FB_attrs, &(ras->RAS_CLIP_AREA));
	  }
	wg_unlock(ras);
	Unlock_Cursor;
}

/****
 *
 * Display_Raster(srcras, ctx, shape)
 *
 * If shape == -1 assumes context clip area has been completely
 * precalculated and requires no further intersection with source raster.
 *
 ****/
static void
display_ras(srcras, ctx, shape)
/*    --needs--			 */
FAST	RASTER srcras;
FAST	CONTEXT ctx;
	SHAPE	shape;
{
extern	SHAPE	sh_shape_temp, sh_shape_temp1;
FAST	RASTER	dstras = ctx->CTX_RASTER;
	SHAPE	tshape, srcshape;
FAST	Sgn32	x, y;

	Lock_Cursor;
	wg_lock(dstras);
	if (Clip_Raster(dstras, ctx))
	  {
	    wg_lock(srcras);
	    FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_col = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
            FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(dstras->RAS_ORG.x);
            FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(dstras->RAS_ORG.y);
	    x = lfloorfr(FB_pen.x); y = lfloorfr(FB_pen.y);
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
		      wg_unlock(srcras);
		      wg_unlock(dstras);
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
	      	wg_unlock(srcras);
		wg_unlock(dstras);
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
	    RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);
	    wg_unlock(srcras);
	  }
	wg_unlock(dstras);
	Unlock_Cursor;
}

/****
 *
 * Dispatch_Raster(ras, attrs, func)
 * Depth 1 raster dispatching.
 * The function is chosen from the device-specific dispatch tables.
 * Functions are:
 *
 *      RND_Shape	fill shape with color or texture
 *	RND_Copy	copy raster
 *	RND_Glyph	draw glyph list
 *
 * This function can also be called when the cg2 is a source raster
 * to enable all planes for reading by passing it 0 as the func parameter.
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
static void
dispatch_ras(ras, attrs, func)
/*    --needs--			 */
	RASTER 	ras;
FAST	FBATTR	*attrs;
	Unsgn8	func;		/* which function to set up */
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
		Get_Screen(ras->ras_screen, SCR_COPY_FUN))
		[attrs->disp];
	   return;

	   case RND_Glyph:
	   FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN))
		[attrs->fill_style];
	   return;

	   default:
	   CG2_Ctrl_Reg(ras->RAS_DATA)->ppmask.reg = 255;
	  }
}

/****
 *
 * Write_Raster(ras, data, type)
 * Write the user's image data into the specified raster.
 *
 ****/
static int
write_ras(ras, data, type)
/*    --needs--                  */
FAST    RASTER  	ras;        	/* RASTER object */
FAST    Unsgn8	 	*data;		/* -> data area */
FAST    RAS_data_type 	type;
{
        RASTER  	temp_ras;
	Unsgn8		*save_ptr;
	POINT		*dim;
	POINT_B2D	org;
	Unsgn32		width;

        if (!data) return;
	Lock_Cursor;
	wg_lock(ras);
	if (Shape_Raster(ras))
	  {
	    FB_col = 1;
	    FB_bcol = 0;
	    FB_plane_enable = 255;
	    FB_disp = 0;
	    FB_rop = CTX_ROP_DRAW;
	    if (!(temp_ras = Create_Raster(RAS_MEMORY, NULL))) return(NULL);
	    Set_Raster(temp_ras, RAS_DEPTH, 8);
	    if (ras->ras_depth_index != RAS_DEPTH_8)
	      {
		Destroy_Obj(temp_ras);
	   	Error_Internal(SH_RAS_UNS_COMB,
		    "Write_Raster: Unsupported raster depth combination.");
		wg_unlock(ras);
		Unlock_Cursor;
		return;
	      }
	    Set_Raster(temp_ras, RAS_DIM, Get_Raster(ras, RAS_DIM));
	    org.x = fracti(Get_Raster(ras, RAS_XORG));
	    org.y = fracti(Get_Raster(ras, RAS_YORG));
            save_ptr = temp_ras->RAS_DATA;
            temp_ras->RAS_DATA = data;

	    width = Get_Raster(ras, RAS_WIDTH);
	    temp_ras->RAS_LINEBYTES = ((type & RAS_ALIGN_8) ?  width :
                		((type & RAS_ALIGN_16) ? (width + 1) & ~1 :
                                (width + 3) & ~3));
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[0];
	    RenderCopy(ras, FB_attrs, &(ras->RAS_CLIP_AREA), temp_ras, &org);
            temp_ras->RAS_DATA = save_ptr;
            Destroy_Obj(temp_ras);
	  }
	wg_unlock(ras);
	Unlock_Cursor;
	return(1);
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
FAST	RASTER	srcras;
FAST	Sgn32	x, y;
	SHAPE	shape, srcshape;

	Lock_Cursor;
	wg_lock(ctx->CTX_RASTER);
	if (Clip_Raster(ctx->CTX_RASTER, ctx) && Shape_Raster(ras))
	  {
	    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    FB_plane_enable = 255;
	    FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	    FB_rop = ctx->CTX_ROP;
	    srcras = Get_Context(ctx, CTX_RASTER);
	    shape = &(ras->RAS_CLIP_AREA);
	    x = ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	    y = ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen space).
 * This is just the bounding box of the raster (not the clip path).
 */
            FB_pen.x = x = fracti(ras->RAS_ORG.x) - x;
            FB_pen.y = y = fracti(ras->RAS_ORG.y) - y;
	    x = floorfr(x);
	    y = floorfr(y);
	    srcshape = &(srcras->ras_clip_shape);
	    Translate_Shape(srcshape, x, y);
	    shape = Intersect_Shape(srcshape, shape, sh_shape_temp);
	    Translate_Shape(srcshape, -x, -y);
/*
 * Copy the source raster into the destination, using the intersection
 * of the two clip paths
 */
	    FB_rnd_copy = *((RND_FUNC *)
	       	Get_Screen(ras->ras_screen, SCR_COPY_FUN))
		[FB_disp];
	    RenderCopy(ras, FB_attrs, shape, srcras, &FB_pen);
	  }
	wg_unlock(ctx->CTX_RASTER);
	Unlock_Cursor;
}


/****
 *
 * Poly_Glyph(ras, ctx, gr, n, opt, org, dim)
 * Display glyph list within a context.
 *
 ****/
static void
glyph_ras(ras, ctx, gr, n, org, dim, opt)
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
FAST	Sgn32	x,y ;
	SHAPE	clip = 0;
	POINT_B2D  o, d;

	if (!n) return;
	Lock_Cursor;
	wg_lock(ras);
	if (!Clip_Raster(ras, ctx))
	  {
	   wg_unlock(ras);
	   Unlock_Cursor;
  	   return;
	  }
	FB_ctx = ctx;
/*
 * if cursor needs removed, do it
 */
	x = org->x + fracti(Get_Raster(ras, RAS_XORG));
	y = org->y + fracti(Get_Raster(ras, RAS_YORG));

	CHK_CURSOR_RAS(ras, y, y + dim->y, x, x + dim->x);

/*
 * if X11 image text, first clear bounding box to background color
 */
	if (opt & GLYPH_OPT_CLEAR)
	  {
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Point_B2D(&o, x + lfloorfr(((POINT_B2D *)org)->x),
		         y + lfloorfr(((POINT_B2D *)org)->y));
	   Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));
	   FB_fill_style = (int) CTX_FILL_SOLID;
	   FB_disp = 0;
	   FB_rop = CTX_ROP_DRAW;
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   FB_rnd_shape = ((RND_FUNC **) 
	   	Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];

	   switch ((int)Inside_Shape( &(ras->ras_clip_shape), &o, &d))
	     {
	      case SHAPE_INSIDE:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      if (!Get_Shape(sh_shape_temp, SHAPE_EMPTY))
		 RenderShape(ras, FB_attrs, sh_shape_temp);
	      break;

	      case SHAPE_TOUCH:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      clip = Intersect_Shape(&(ras->ras_clip_shape), sh_shape_temp,
				 sh_shape_temp2);
	      if (clip && !Get_Shape(clip, SHAPE_EMPTY))
		 RenderShape(ras, FB_attrs, clip);
	      break;

	      case SHAPE_OUTSIDE:
	      wg_unlock(ras);
	      Unlock_Cursor;
	      return;
	     }
	  }
	FB_fill_style = Get_Context(ctx, CTX_FILL_STYLE);
	FB_fill_raster = ctx->CTX_FILL_RASTER;
	FB_fill_origin = ctx->CTX_FILL_ORG;
	FB_disp = ctx->ctx_draw_disp & (FB_DRAW_PLANES | FB_ROP_FIELD);
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN)) [FB_fill_style];
	RenderGlyph(ras, FB_attrs, gr,n,org,dim,opt,clip);
	wg_unlock(ras);
	Unlock_Cursor;
}

/****
 *
 * install_cmap(cmap)
 * Install color map. For COL_INDEX, the color map data is in
 * the cmap_data field. For COL_RGB, the color map is in static
 * array sh_red_map, sh_blue_map, sh_green_map
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
static int
install_cmap(cmap)
/*    --needs--			 */
	CMAP	cmap;
{
/*    --uses--			 */
static  char	*cmapname[] =
	{ NULL, "shapes1", "shapes2", "shapes3", "shapes4",
	"shapes5", "shapes6", "shapes7", "shapes8" };
FAST	Unsgn16	n, offset, count, real_size;
FAST	Unsgn16	*out;
FAST	Unsgn8	*red, *green, *blue;
FAST	struct	cg2fb	*cg2ctl;
FAST    SCREEN	scr;
#ifndef NO_SUNVIEW
	struct	cmschange	cmschange;
#endif
	char	*name;
	int	rtrnval;

        scr = cmap->cmap_screen;
	   n = cmap->CMAP_SIZE;
	   real_size = 1 << cmap->cmap_depth;
	   red = cmap->cmap_data;
	   green = red + real_size;
	   blue = green + real_size;
	   name = cmapname[cmap->cmap_depth];
#ifndef NO_SUNVIEW
/*
 * If Sunview is not also running on this frame buffer load
 * color map non-cooperatively assuming color map management
 * is being handled elsewhere.
 */

	if (Get_Screen(scr, SCR_WIN_FD) == -1)
#endif
	  {
           cg2ctl = CG2_Ctrl_Reg(Get_Screen(scr, SCR_RAS_START));
/*
 * make sure shadow colormap is accessible
 */
	   cg2ctl->status.reg.update_cmap = 0;
	   offset = (256 - n) << 1;
	   out = &cg2ctl->redmap[0];
	   count = n;
	   while (count-- > 0) *out++ = *red++;
	   out = (Unsgn16 *) ((char *) out + offset);
	   count = n;
	   while (count-- > 0) *out++ = *green++;
	   out = (Unsgn16 *) ((char *) out + offset);
	   count = n;
	   while (count-- > 0) *out++ = *blue++;
/*
 * copy shadow colormap to active colormap
 */
	    cg2ctl->status.reg.update_cmap = 1;
	    return(1);
	}
	
#ifndef NO_SUNVIEW
/*
 * else assume color map must be loaded cooperatively with
 * an existing Sunview color map which we don't know about.
 */

	else
	  {
	   cmschange.cc_map.cm_red = NULL;		/* get existing cmap */
	   cmschange.cc_map.cm_green = NULL;
	   cmschange.cc_map.cm_blue = NULL;
	   ioctl(Get_Screen(scr, SCR_WIN_FD), WINGETCMS, &cmschange);
	   cmschange.cc_cms.cms_addr = 0;
	   if (cmschange.cc_cms.cms_name[0] == 0)	/* is no name? */
	      strcpy(cmschange.cc_cms.cms_name, name);	/* give it one */
	   cmschange.cc_cms.cms_size = real_size;
	   cmschange.cc_map.cm_red = red;
	   cmschange.cc_map.cm_green = green;
	   cmschange.cc_map.cm_blue = blue;
	   sh_adjustcmapseg (&cmschange);
	   rtrnval = ioctl(Get_Screen(scr, SCR_WIN_FD), WINSETCMS, &cmschange);
	   return (rtrnval);
	  }
#endif /* NO_SUNVIEW */
}

/****
 *
 * Dispatch functions for CMAP operations
 *
 ****/
static	CLASS_OPER ops_cmap_cg2[CMAP_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* print */
(CLASS_OPER)	install_cmap,
};

/****
 *
 * sh_init_cg2(scr)
 * Initialize CG2 device information
 * 1. Create CG2 Raster class (if necessary)
 * 3. Create CG2 Cmap Class
 * 4. Assign dispatch vectors for rendering pipelines
 * 5. Map in framebuffer cg2ory cg2ory
 *
 * notes:
 * It is assumed that the following fields of the SCREEN
 * object are already initialized:
 *	SCR_DEV_FD	file descriptor of open FB
 *	SCR_WIDTH	pixel width of FB
 *	SCR_HEIGHT	pixel height of FB
 *	SCR_DEPTH	depth
 *
 ****/
	CLASS_DEF sh_class_cg2[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },			/* SCREEN */
	{ CLASS_SRAS, ops_ras_cg2 },	/* RASTER */
	{ 0, ops_cmap_cg2 },		/* CMAP */
};

SCREEN
sh_init_cg2(scr)
FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
{
/*    --calls--                  */
extern  unsigned char *sh_fb_mmap();  /* cg2ory map framebuffer */ 
/*    --uses--			 */
	Unsgn32	bytes, pagesize;

	if (!sh_class_type[SCR_DEV_CG2] &&
	    !NewType_Class(SCR_DEV_CG2, SCR_DEV_MEM8, sh_class_cg2, 4))
          {
bad:	   close(scr->SCR_DEV_FD);
	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
        pagesize = getpagesize();
#endif
	if (scr->SCR_DEPTH != 8) goto bad;
	scr->SCR_MAX_PLANE_MASK = 255;
	scr->scr_depth_index = RAS_DEPTH_8;
	scr->SCR_PHYS_DEV = SCR_DEV_CG2;
	scr->SCR_VIRT_DEV = SCR_DEV_CG2;
	scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = sh_cg2_stroke_fun;
	scr->SCR_DASH_FUN = sh_cg2_dash_fun;
	scr->SCR_FILL_FUN = sh_cg2_fill_fun;
	scr->SCR_COPY_FUN = sh_cg2_copy_fun;
	scr->SCR_GLYPH_FUN = sh_cg2_glyph_fun;
	scr->SCR_LINEBYTES = scr->SCR_WIDTH;
/****
 * The cg2 address space is 4 megs total: 1 meg pixel addressable, 1 meg
 * bitplane addressable, 1 meg ropio pixel addressable with 1 meg of
 * control registers immediately following. We need the ropio and 
 * ctrl regs mapped in. Together these have a size of "struct cg2fb". 
 * Use the mmap() offset to skip by the first two megs of this device.
 ****/
	bytes = roundup(sizeof(struct cg2fb) + sizeof(union byteplane),
		pagesize);
	if ((scr->SCR_RAS_START = sh_fb_mmap(bytes, scr->SCR_DEV_FD,
	    (8 * sizeof(union bitplane)))) == NULL)
	   goto bad;	/* OOM OK */
	CG2_Ctrl_Reg(scr->SCR_RAS_START)->status.reg.video_enab = 1;
	return (scr);
}
