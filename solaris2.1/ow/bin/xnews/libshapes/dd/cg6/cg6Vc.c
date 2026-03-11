#ident "@(#)cg6Vc.c	23.10 92/07/24 SHAPES/CG6 SMI"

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
 *	@   @  @@@@@   @@@  @@@@@   @@@   @@@@
 *	@   @  @      @       @    @   @  @   @
 *      @   @  @@@@   @       @    @   @  @@@@
 * 	 @ @   @      @       @    @   @  @   @
 *	  @    @@@@@   @@@    @     @@@   @   @
 *
 * VECTOR - Lego specific vector rendering routines
 * Generic entry points (called from sh_fb_hol_xxx, sh_fb_vec_xxx)
 * (these assume the vector endpoints are in FB_pen and p)
 *	sh_lg_L2Drg(ras, p)	render vector clipped to rectangle
 *	sh_lg_L2Dg(ras, p)	render vector clipped to shape
 *	sh_lg_L2Dsg(ras, p)	make shape from vector, intersect with clip
 *	sh_lg_L2DQg(ras, p)	render depth cued vector to shape
 *
 * Lego entry points (called from sh_lg_hol_2G, sh_lg_hol_3G
 * (these assume the vector endpoints are in the FBC)
 *	sh_lg_L2D(ras)		render thin vector clipped to shape
 *	sh_lg_L2Ds(ras)		make shape from vector, intersect with clip
 *	sh_lg_L2DQ(ras, z)	render depth cued vector to shape
 *
 ****/
#include "di/shapes.h" 
#include "sh_win_grab.h"
#include "sh_CTX.h" 
#include "sh_RAS.h" 
#include "sh_CMAP.h" 
#include "sh_SHAPE.h"
#include "di/shape.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_trans.h"
#include "lg_SCR.h"
#include "ras.h"

/****
 *
 * sh_lg_L2Dsg(ras, p)
 * Renders a vector into a SHAPE object and clips it against the
 * raster clip area. Assumes endpoints of the vector are in
 * FB_pen and p. This routine is called from the generic (non-Lego)
 * pipeline, which uses software transformations.
 *
 ****/
void
sh_lg_L2Dsg(ras, p)
	RASTER ras;		/* raster to draw into */
	POINT_B2D *p;		/* vector endpoint */
{
FAST	ENTRY	*sptr;
FAST	FBC_PTR	fbc = SCR_FBC(ras->ras_screen);
FAST	Sgn32	status;
FAST	Sgn16	rbx = ras->ras_base.x;
FAST	Sgn16	rby = ras->ras_base.y;

	FBC_ST(fbc, fbc_ILINEABSY, lfloorfr(FB_pen.y) - rby);
	FBC_ST(fbc, fbc_ILINEABSX, lfloorfr(FB_pen.x) - rbx);
	FBC_ST(fbc, fbc_ILINEABSY, lfloorfr(p->y) - rby);
	FBC_ST(fbc, fbc_ILINEABSX, lfloorfr(p->x) - rbx);
        sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
	while (*sptr != Y_EOL)
	  {
	   FBC_ST(fbc, fbc_CLIPMINY, *sptr++ - rby);
	   FBC_ST(fbc, fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   while (*sptr != X_EOL)
	     {
	      FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
	      FBC_DRAWCHECK(fbc, out);
	      if (status & FBC_DRAW_VISIBLE) return;
	     }    
	   sptr++;
	  }
out:	return;
}


/****
 *
 * sh_lg_L2Drg(ras, p)
 * Draws a single vector to the FBC, clipped to the FBC clip window.
 * This routine assumes the vector endpoints are in FB_pen and p.
 * It is called from the generic (non-Lego) pipeline,
 * which uses software transformations.
 *
 * First, we attempt to draw the vector with the FBC directly.
 * If the vector can be drawn we return immediately.
 * If not, it invokes the pixel level software vector generator
 * which will draw the vector with fBC pixel assist. The FBC will
 * fail to render a vector if it requires raster clipping and lies
 * outside of the test rectangle containing the clip rectangle.
 *
 ****/
void
sh_lg_L2Drg(ras, p)
	RASTER	ras;
FAST	POINT_B2D *p;
{
FAST	FBC_PTR	fbc = SCR_FBC(ras->ras_screen);
FAST	Sgn32	status;
FAST 	Sgn32	x1, y1, x2, y2;

	x1 = lfloorfr(FB_pen.x);
	y1 = lfloorfr(FB_pen.y);
	x2 = lfloorfr(p->x);
	y2 = lfloorfr(p->y);
	if (Get_Context(FB_ctx, CTX_LINE_CAP) == CTX_CAP_NOTLAST)
	  {
	   if (x2 == x1 && y2 == y1) return;
	   if (x2 != x1) --x2;
	   if (y2 != y1) --y2;
	  }
	FBC_ST(fbc, fbc_ILINEABSY, y1);
	FBC_ST(fbc, fbc_ILINEABSX, x1);
	FBC_ST(fbc, fbc_ILINEABSY, y2);
	FBC_ST(fbc, fbc_ILINEABSX, x2);
	FBC_DRAWCHECK(fbc, done);
	return;
done:	sh_fb_L2Ds(ras, p);
}

/****
 *
 * sh_lg_L2Ds(ras, p)
 * Renders a vector into a SHAPE object and clips it against the
 * raster clip area. This routine assumes the endpoints of the
 * vector have already been loaded into the FBC. It reads them
 * into the pen position (FB_pen) and a temporary point to pass
 * them to the generic vector shape routine. It is called from the
 * Lego generic pipeline, which uses the TEC for transformations.
 *
 ****/
void
sh_lg_L2Ds(ras)
	RASTER ras;		/* raster to draw into */
{
FAST	FBC_PTR	fbc = SCR_FBC(ras->ras_screen);
FAST	int	ix;
	POINT_B2D p;		/* vector endpoint */

	ix = FBC_PEN_BACK(fbc, 2);
	FBC_RD_NEXT_PEN(fbc, &FB_pen, ix, ras->ras_base.x, ras->ras_base.y);
	FBC_RD_NEXT_PEN(fbc, &p, ix, ras->ras_base.x, ras->ras_base.y);
	sh_fb_L2Ds(ras, &p);
        FB_pen.x = p.x;
	FB_pen.y = p.y;
}

#if 0
/****
 *
 * sh_lg_L2D(ras)
 * Clips the vector in the FBC against the raster/context clip shape
 * by setting the FBC clip window and rendering the vector multiple times.
 * This routine assumes the endpoints of the vector have already
 * been loaded into the FBC. It is called from the Lego generic
 * pipeline, which uses the TEC for transformations.
 *
 ****/
void
sh_lg_L2D(ras)
	RASTER ras;		/* raster to draw into */
{
FAST	ENTRY	*sptr;
FAST	FBC_PTR	fbc = SCR_FBC(ras->ras_screen);
FAST	Sgn32	status;
FAST	Sgn16	rbx = ras->ras_base.x;
FAST	Sgn16	rby = ras->ras_base.y;

        sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
	while (*sptr != Y_EOL)
	  {
	   FBC_ST(fbc, fbc_CLIPMINY, *sptr++ - rby);
	   FBC_ST(fbc, fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   while (*sptr != X_EOL)
	     {
	      FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
	      FBC_DRAWCHECK(fbc, out);
	      if (status & FBC_DRAW_VISIBLE) return;
	     }    
	   sptr++;
	  }
out:	return;
}

#endif


#ifdef SH_USER

void
sh_cg6_polyline(ctx, vect_list, count, offset)
/*    --needs--		 */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Sgn16	*vect_list;	/* vector list */
	Unsgn32	count;		/* total number of vertices or segments */
	Sgn32	offset;		/* border offset */
{
extern  Unsgn32	sh_fbc_fcol_rop[];
FAST	RASTER	ras = ctx->CTX_RASTER;
FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);
FAST	Sgn32	i, status;
	RND_FUNC *rnd_func;
        SHAPE   clip = &ras->ras_clip_shape;
	Sgn16 	rbx = ras->ras_base.x;
	Sgn16 	rby = ras->ras_base.y;

	if (!Clip_Raster(ras, ctx))	/* validate clip */
	   return;

	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
        FB_xoff = ras->RAS_ORG.x - ras->ras_base.x;
	FB_yoff = ras->RAS_ORG.y - ras->ras_base.y;
	FBC_WAIT_WHILE_BUSY(fbc);
	FBC_SELECT_BUFFER(fbc, ras);
	FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
	FBC_ST_FCOLOR(fbc, FB_col);

	FBC_ST_ROP(fbc, FBC_ROP_REG_OVERLAP |
		sh_fbc_fcol_rop [(Unsgn32) ctx->CTX_ROP]);

      	FBC_ST_RASOFFXY(fbc, (FB_xoff + offset),
			     (FB_yoff + offset));

	FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
	FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
	FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
	FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
	i = count;


	/*2 at a time vectors works only for non dest dependent ROPs */
	if ((i >= 3) && (ctx->CTX_ROP == CTX_ROP_DRAW) &&
	    (((int)vect_list & 3L) == 0) &&
	    (SCR_fbc_version(ras->ras_screen) >= 9))
	  {
	    FAST Sgn32 x0, y0, x1, y1, status;
	    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    FAST Sgn32 *pointp = (Sgn32 *)&(fbc->fbc_IPOINTABSX);

	    y0 =  *(vect_list+1);
	    x0 =  *vect_list;
	    y1 =  *(vect_list+3);
	    x1 =  *(vect_list+2);
	    pointp[1] = y0;
	    pointp[0] = x0;
	    y0 = *(vect_list+5);
	    x0 = *(vect_list+4);
	    i -= 2;
	    vect_list += 6;
	    do
	      {
		do
		  {
		    pointp[17] = y1;
		    pointp[16] = x1;
		    pointp[49] = y0;
		    pointp[48] = x0;
	            y1 =  *(vect_list+1);
	            x1 =  *(vect_list);
		    y0 = *(vect_list+3);
		    x0 = *(vect_list+2);
		    vect_list += 4;
		    i -= 2;
		    status = *statp;
		  } while ((status | i) >= 0);
		while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		if (status < 0)
		  {
		    vect_list -= 10;
		    y0 =  *(vect_list+1);
		    x0 =  *vect_list;
		    y1 =  *(vect_list+3);
		    x1 =  *(vect_list+2);
		    pointp[1] = y0;
		    pointp[0] = x0;
		    pointp[17] = y1;
		    pointp[16] = x1;
		    status = *statp;
		    while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		    if (status < 0)
		      {
			Sgn32 xoff = offset + FB_xoff;
			Sgn32 yoff = offset + FB_yoff;
			Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
			POINT_B2D  p;

			FB_pen.x = fracti(x0 + xoff);
			FB_pen.y = fracti(y0 + yoff);
			p.x = fracti(x1 + xoff);
			p.y = fracti(y1 + yoff);
			FB_xorg = fracti(ras->RAS_ORG.x);
			FB_yorg = fracti(ras->RAS_ORG.y);
			rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			      Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
			FB_area_style = ctx->CTX_AREA_STYLE;
			FB_disp =
			  ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
			FB_ctx = ctx;
			FB_fill_style == CTX_FILL_SOLID;
			FB_rnd_line = ((RND_FUNC **) rnd_func)
			    [RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];
			FB_rnd_shape =
			   ((RND_FUNC **) rnd_func) [RND_Shape][FB_fill_style];
			FBC_WAIT_WHILE_BUSY(fbc);
			/* disable overlap */
			FBC_ST(fbc, fbc_RASTEROP,
			    ((saverop & 0xFCFFFFFF) | 0x02000000));
			sh_fb_L2Ds(ras, &p);
			FBC_ST(fbc, fbc_RASTEROP, saverop);
			FBC_ST_RASOFFXY(fbc, xoff, yoff);
			FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
			FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
			FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
			FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
		      }
		    y0 = *(vect_list+5);
		    x0 = *(vect_list+4);
		    y1 = *(vect_list+7);
		    x1 = *(vect_list+6);
		    pointp[1] = y0;
		    pointp[0] = x0;
		    pointp[17] = y1;
		    pointp[16] = x1;
		    status = *statp;
		    while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		    if (status < 0)
		      {
			Sgn32 xoff = offset + FB_xoff;
			Sgn32 yoff = offset + FB_yoff;
			Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
			POINT_B2D  p;

			FB_pen.x = fracti(x0 + xoff);
			FB_pen.y = fracti(y0 + yoff);
			p.x = fracti(x1 + xoff);
			p.y = fracti(y1 + yoff);
			FB_xorg = fracti(ras->RAS_ORG.x);
			FB_yorg = fracti(ras->RAS_ORG.y);
			rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			      Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
			FB_area_style = ctx->CTX_AREA_STYLE;
			FB_disp =
			  ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
			FB_ctx = ctx;
			FB_fill_style == CTX_FILL_SOLID;
			FB_rnd_line = ((RND_FUNC **) rnd_func)
			    [RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];
			FB_rnd_shape =
			   ((RND_FUNC **) rnd_func) [RND_Shape][FB_fill_style];
			FBC_WAIT_WHILE_BUSY(fbc);
			/* disable overlap */
			FBC_ST(fbc, fbc_RASTEROP,
			    ((saverop & 0xFCFFFFFF) | 0x02000000));
			sh_fb_L2Ds(ras, &p);
			FBC_ST(fbc, fbc_RASTEROP, saverop);
			FBC_ST_RASOFFXY(fbc, xoff, yoff);
			FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
			FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
			FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
			FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
		      }
		    vect_list += 6;
		    y0 = *(vect_list-1);
		    x0 = *(vect_list-2);
		    pointp[1] = y0;
		    pointp[0] = x0;
	            y1 =  *(vect_list+1);
	            x1 =  *(vect_list);
		    y0 = *(vect_list+3);
		    x0 = *(vect_list+2);
		    vect_list += 4;
		  }
	      }
	    while (i >= 0);

	    if ((count & 1) == 0) /* handle even count case */
	      {
		pointp[17] = y1;
		pointp[16] = x1;
		status = *statp;
		while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		if (status < 0)
		  {
		    Sgn32 xoff = offset + FB_xoff;
		    Sgn32 yoff = offset + FB_yoff;
		    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
		    POINT_B2D  p;

		    y0 = *(vect_list-1);
		    x0 = *(vect_list-2);
		    FB_pen.x = fracti(x0 + xoff);
		    FB_pen.y = fracti(y0 + yoff);
		    p.x = fracti(x1 + xoff);
		    p.y = fracti(y1 + yoff);
		    FB_xorg = fracti(ras->RAS_ORG.x);
		    FB_yorg = fracti(ras->RAS_ORG.y);
		    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			  Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
		    FB_area_style = ctx->CTX_AREA_STYLE;
		    FB_disp =
		      ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
		    FB_ctx = ctx;
		    FB_fill_style == CTX_FILL_SOLID;
		    FB_rnd_line = ((RND_FUNC **) rnd_func)
			[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];
		    FB_rnd_shape =
		       ((RND_FUNC **) rnd_func) [RND_Shape][FB_fill_style];
		    FBC_WAIT_WHILE_BUSY(fbc);
		    /* disable overlap */
		    FBC_ST(fbc, fbc_RASTEROP,
			((saverop & 0xFCFFFFFF) | 0x02000000));
		    sh_fb_L2Ds(ras, &p);
		    FBC_ST(fbc, fbc_RASTEROP, saverop);
		    FBC_ST_RASOFFXY(fbc, xoff, yoff);
		    FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
		    FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
		    FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
		    FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
		  }
	      }
	  }
	else
	  {			
	    FAST Sgn32 x, y, status;
	    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    FAST Sgn32 *linep = (Sgn32 *)&(fbc->fbc_ILINEABSX);

	    y =  *(vect_list+1);
	    x =  *vect_list;
	    i -= 2;
	    linep[1] = y;
	    vect_list += 2;
	    linep[0] = x;
	    do
	      {
		do
		  {
		    y = *(vect_list+1);
		    i--;
		    x = *vect_list;
		    vect_list += 2;
		    linep[1] = y;
		    linep[0] = x;
		    status = *statp;
		  } while ((status | i) >= 0);
		while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		if (status < 0)
		  {
		    Sgn32 xoff = offset + FB_xoff;
		    Sgn32 yoff = offset + FB_yoff;
		    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
		    POINT_B2D  p;

		    FB_pen.x = fracti(*(vect_list-4) + xoff);
		    FB_pen.y = fracti(*(vect_list-3) + yoff);
		    p.x = fracti(*(vect_list-2) + xoff);
		    p.y = fracti(*(vect_list-1) + yoff);
        	    FB_xorg = fracti(ras->RAS_ORG.x);
		    FB_yorg = fracti(ras->RAS_ORG.y);
		    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			  Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
		    FB_area_style = ctx->CTX_AREA_STYLE;
		    FB_disp =
			ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
		    FB_ctx = ctx;
		    FB_fill_style == CTX_FILL_SOLID;
		    FB_rnd_line = ((RND_FUNC **) rnd_func)
			[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];
		    FB_rnd_shape =
			((RND_FUNC **) rnd_func) [RND_Shape][FB_fill_style];
		    FBC_WAIT_WHILE_BUSY(fbc);
		    /* disable overlap */
		    FBC_ST(fbc, fbc_RASTEROP,
			((saverop & 0xFCFFFFFF) | 0x02000000));
		    sh_fb_L2Ds(ras, &p);
		    FBC_ST(fbc, fbc_RASTEROP, saverop);
		    FBC_ST_RASOFFXY(fbc, xoff, yoff);
    		    FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
		    FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
		    FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
		    FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
		    linep[1] = *(vect_list-1);
		    linep[0] = *(vect_list-2);			
		  }
	      }
	    while (i >= 0);
	  }
}


void
sh_cg6_polysegments(ctx, vect_list, count, offset)
/*    --needs--		 */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Sgn16	*vect_list;	/* vector list */
	Unsgn32	count;		/* total number of vertices or segments */
	Sgn32	offset;		/* border offset */
{
extern  Unsgn32	sh_fbc_fcol_rop[];
FAST	RASTER	ras = ctx->CTX_RASTER;
FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);
FAST	Sgn32	i, status;
	RND_FUNC *rnd_func;
        SHAPE   clip = &ras->ras_clip_shape;
	Sgn16 	rbx = ras->ras_base.x;
	Sgn16 	rby = ras->ras_base.y;

	if (!Clip_Raster(ras, ctx))	/* validate clip */
	   return;

	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
        FB_xoff = ras->RAS_ORG.x - ras->ras_base.x;
	FB_yoff = ras->RAS_ORG.y - ras->ras_base.y;
	FBC_WAIT_WHILE_BUSY(fbc);
	FBC_SELECT_BUFFER(fbc, ras);
	FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
	FBC_ST_FCOLOR(fbc, FB_col);

	FBC_ST_ROP(fbc, FBC_ROP_REG_OVERLAP |
		sh_fbc_fcol_rop [(Unsgn32) ctx->CTX_ROP]);

      	FBC_ST_RASOFFXY(fbc, (FB_xoff + offset),
			     (FB_yoff + offset));

	FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
	FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
	FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
	FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
	i = count;

	/*2 at a time vectors works only for non dest dependent ROPs */
	if ((i >= 2) && (ctx->CTX_ROP == CTX_ROP_DRAW) && 
	    (((int)vect_list & 3L) == 0) &&
	    (SCR_fbc_version(ras->ras_screen) >= 9))
	  {
	    FAST Sgn32 *pointp = (Sgn32 *)&(fbc->fbc_IPOINTABSX);
	    FAST Sgn32 *plist = (Sgn32 *)vect_list;
	    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    FAST Sgn32 status, x0, y0, p0, p1;

	    --i;
	    do
	      {
		do
		  {
		    p0 = *plist;
		    p1 = *(plist+1);
		    y0 = p0 << 16;
		    pointp[1] = y0 >> 16;
		    x0 = p0 >> 16;
		    pointp[0] = x0;
		    p0 = *(plist+2);
		    y0 = p1 << 16;
		    pointp[17] = y0 >> 16;
		    x0 = p1 >> 16;
		    pointp[16] = x0;
		    if (p1 == p0)
		      {
		        p1 = *(plist+3);
		        plist += 4;
		        i -= 2;
			y0 = p1 << 16;
			pointp[49] = y0 >> 16;
			x0 = p1 >> 16;
			pointp[48] = x0;
			status = *statp;
		      }
		    else
		      {
			status = *statp;
		        p1 = *(plist+3);
		        plist += 4;
		        i -= 2;
		        while (status & FBC_DRAW_STATUS_FULL) status = *statp;
/* TODO: Handle exception */
			y0 = p0 << 16;
			pointp[1] = y0 >> 16;
			x0 = p0 >> 16;
			pointp[0] = x0;
			y0 = p1 << 16;
			pointp[17] = y0 >> 16;
			x0 = p1 >> 16;
			pointp[16] = x0;
			status = *statp;
		      }
		  } while ((status | i) >= 0);
		while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		if (status < 0)
		  {
		    Sgn32 xoff = offset + FB_xoff;
		    Sgn32 yoff = offset + FB_yoff;
		    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
		    POINT_B2D  p;

		    FB_pen.x = fracti(*(vect_list-4) + xoff);
		    FB_pen.y = fracti(*(vect_list-3) + yoff);
		    p.x = fracti(*(vect_list-2) + xoff);
		    p.y = fracti(*(vect_list-1) + yoff);
		    FB_xorg = fracti(ras->RAS_ORG.x);
		    FB_yorg = fracti(ras->RAS_ORG.y);
		    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			  Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
		    FB_area_style = ctx->CTX_AREA_STYLE;
		    FB_disp =
		      ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
		    FB_ctx = ctx;
		    FB_fill_style == CTX_FILL_SOLID;
		    FB_rnd_line = ((RND_FUNC **) rnd_func)
			[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];
		    FB_rnd_shape =
			((RND_FUNC **)rnd_func) [RND_Shape][FB_fill_style];
		    FBC_WAIT_WHILE_BUSY(fbc);
		    /* disable overlap */
		    FBC_ST(fbc, fbc_RASTEROP,
			((saverop & 0xFCFFFFFF) | 0x02000000));
		    sh_fb_L2Ds(ras, &p);
		    FBC_ST(fbc, fbc_RASTEROP, saverop);
		    FBC_ST_RASOFFXY(fbc, xoff, yoff);
		    FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
		    FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
		    FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
		    FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
		  }
	      }
	    while (i >= 0);

	    if (count & 1) /* handle odd count case */
	      {
		p0 = *plist;
		p1 = *(plist+1);
		y0 = p0 << 16;
		pointp[1] = y0 >> 16;
		x0 = p0 >> 16;
		pointp[0] = x0;
		y0 = p1 << 16;
		pointp[17] = y0 >> 16;
		x0 = p1 >> 16;
		pointp[16] = x0;
		status = *statp;
		while (status & FBC_DRAW_STATUS_FULL) status = *statp;
	      }
	  }
	else
	  {
	    FAST Sgn32 x, y, status;
	    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    FAST Sgn32 *linep = (Sgn32 *)&(fbc->fbc_ILINEABSX);
	    --i;
	    do
	      {
		do
		  {
		    y =  *(vect_list+1);
		    x =  *vect_list;
		    linep[1] = y;
		    linep[0] = x;
		    vect_list += 2;
		    y = *(vect_list+1);
		    x = *vect_list;
		    linep[1] = y;
		    linep[0] = x;
		    status = *statp;
		    vect_list += 2;
		    i--;
		  } while ((status | i) >= 0);
		while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		if (status < 0)
		  {
		    Sgn32 xoff = offset + FB_xoff;
		    Sgn32 yoff = offset + FB_yoff;
		    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
		    POINT_B2D  p;

		    FB_pen.x = fracti(*(vect_list-4) + xoff);
		    FB_pen.y = fracti(*(vect_list-3) + yoff);
		    p.x = fracti(*(vect_list-2) + xoff);
		    p.y = fracti(*(vect_list-1) + yoff);
		    FB_xorg = fracti(ras->RAS_ORG.x);
		    FB_yorg = fracti(ras->RAS_ORG.y);
		    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			  Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
		    FB_area_style = ctx->CTX_AREA_STYLE;
		    FB_disp =
		      ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
		    FB_ctx = ctx;
		    FB_fill_style == CTX_FILL_SOLID;
		    FB_rnd_line = ((RND_FUNC **) rnd_func)
			[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];
		    FB_rnd_shape =
			((RND_FUNC **)rnd_func) [RND_Shape][FB_fill_style];
		    FBC_WAIT_WHILE_BUSY(fbc);
		    /* disable overlap */
		    FBC_ST(fbc, fbc_RASTEROP,
			((saverop & 0xFCFFFFFF) | 0x02000000));
		    sh_fb_L2Ds(ras, &p);
		    FBC_ST(fbc, fbc_RASTEROP, saverop);
		    FBC_ST_RASOFFXY(fbc, xoff, yoff);
		    FBC_ST(fbc, fbc_CLIPMINY, clip->SHAPE_YMIN - rby);
		    FBC_ST(fbc, fbc_CLIPMAXY, clip->SHAPE_YMAX - 1 - rby);
		    FBC_ST(fbc, fbc_CLIPMINX, clip->SHAPE_XMIN - rbx);
		    FBC_ST(fbc, fbc_CLIPMAXX, clip->SHAPE_XMAX - 1 - rbx);
		  }
	      }
	    while (i >= 0);
	  }
}


#endif /* SH_USER */




