#ident "@(#)smcVc.c 1.11 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 * SPAM Vector specific rendering routines
 *
 ****/

#include "di/shapes.h" 
#include "di/fb_ctx.h"
#include "sh_win_grab.h"
#include "sh_CTX.h" 
#include "sh_RAS.h" 
#include "sh_CMAP.h" 
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "di/shape.h"
#include "di/fb_render.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "sh_mpg.h"

#include "smc_disp.h"
#include "smc_spam.h"
#include "smc_fb_render.h"
#include "smcVc.h"
/****
 *
 * Vectors_Raster(ras, ctx, vect_list, count, type, xoffset, yoffset);
 * Display_Vectors(ctx, vect_list, count, type, xoffset, yoffset);
 *
 * Display untransformed vectors on a spam raster.  
 * 
 * vect_list is a list of signed 16 bit x,y pairs.
 * count is the total number of vertices or segments.
 * types are: 0 = absolute polyline with first vertex assumed to be abs. move.
 *	      1 = relative polyline with first vertex assumed to be abs. move.
 *	      2 = absolute line segments (move, draw, move, draw, ...).
 * xoffset and yoffset are per vector offsets to adjust for X11 window borders.
 *
 ****/
void
smc_vectors_raster(ras, ctx, vect_list, count, type, xoffset, yoffset)
/*    --needs--		 */
	RASTER	ras;		/* raster */
	CONTEXT ctx;		/* context to display in */
	Sgn16	*vect_list;	/* vector list */
	Unsgn32	count;		/* total number of vertices or segments */
	Unsgn32	type;		/* type of vector list */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
    sl_spam     	*spam;
    sl_u8		*fb;
    sl_u32		lb;
    Sgn32		inc;
    Sgn32		clipminx,clipmaxx,clipminy,clipmaxy;
    Sgn32 		x, y;
    Sgn32 		x0,y0;	/* Keeps start point */
    Sgn32 		xoff,yoff;	
    Sgn32	 	rbx = ras->ras_base.x;
    Sgn32 		rby = ras->ras_base.y;
    sl_lsetup 		setup;

    Sgn32		i;
    ENTRY		*sptr;
    Unsgn32		low_level_dashing;
    RND_FUNC 		*rnd_func;
    void	 	(*func)(), (*cfunc)();
    sl_u32		(*cfunc_setup)();

    Lock_Cursor;		/* lock out cursor updates */
    wg_lock(ras);		/* lock if grabbed window */
    if (!Clip_Raster(ras, ctx)) goto exit; /* validate clip */

    /* Setup spam context */
    spam = screen_priv(ras->ras_screen)->spam;
    sl_ctx_set(spam);

    low_level_dashing = ctx->CTX_LINE_STYLE;

    FB_fill_style = ctx->CTX_FILL_STYLE;

    if ((ctx->CTX_LINE_SIZE > 0) ||
	(low_level_dashing && FB_fill_style)) { /* use paths */	
	FAST Sgn32 x, y;

	xoff = xoffset;
	yoff = yoffset;
	i = count;
	switch (type) {
	  case 0:		/* absolute polyline */
	    x = *vect_list++ + xoff;
	    y = *vect_list++ + yoff;
	    Draw_I2D(ctx, PT_MOVE, x, y);
	    while (--i > 0) {
		x = *vect_list++ + xoff;
		y = *vect_list++ + yoff;
		Draw_I2D(ctx, PT_LINE, x, y);
	    }
		
	    break;

	  case 1:		/* relative polyline */
	    x = *vect_list++ + xoff;
	    y = *vect_list++ + yoff;
	    Draw_I2D(ctx, PT_MOVE, x, y);
	    while (--i > 0) {
		x = *vect_list++;
		y = *vect_list++;
		Draw_I2D(ctx, PT_LINEREL, x, y);
	    }
		
	    break;

	  case 2:		/* absolute line segments */
	    while (i-- > 0) {
		x = *vect_list++ + xoff;
		y = *vect_list++ + yoff;
		Draw_I2D(ctx, PT_MOVE, x, y);
		x = *vect_list++ + xoff;
		y = *vect_list++ + yoff;
		Draw_I2D(ctx, PT_LINE, x, y);
	    }
	}
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_HOLLOW);
	Display_Context(ctx, CTX_RENDER_FLUSH);
	Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
	goto exit;
    }

    switch (ras->ras_depth_index) {
      case RAS_DEPTH_32:
	sl_ctx_pm_set(spam, ctx->CTX_PLANE_ENABLE &
		      ras->ras_screen->SCR_MAX_PLANE_MASK);
	sl_ctx_fg_set(spam, Get_Col_Index(&(ctx->CTX_COLOR)));

	break;
      case RAS_DEPTH_8:
	{
	    Unsgn32 repl;
	    /* The old Spam replicate trick */
	    smc_replicate(repl, ctx->CTX_PLANE_ENABLE &
				ras->ras_screen->SCR_MAX_PLANE_MASK);
	    sl_ctx_pm_set(spam, repl);
	    smc_replicate(repl, Get_Col_Index(&(ctx->CTX_COLOR)));
	    sl_ctx_fg_set(spam, repl);
	}
	break;
    }
    
    xoff = xoffset + ras->RAS_ORG.x - rbx;
    yoff = yoffset + ras->RAS_ORG.y - rby;

    if (FB_fill_style || low_level_dashing) {
	/*
	 * Textured or Dashed lines
	 */
	POINT_B2D  p;

	if (FB_fill_style) {
	    /* Set up attributes needed for non-solid fill */
	    FB_bcol = Get_Col_Index(&(ctx->CTX_BACK_COLOR));
	    FB_fill_style = ctx->CTX_FILL_STYLE & CTX_FILL_STIPPLED;
	    FB_fill_raster = ctx->CTX_FILL_RASTER;
	    FB_fill_origin = ctx->CTX_FILL_ORG;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_rop = ctx->CTX_ROP;
	    FB_xorg = fracti(ras->RAS_ORG.x);
	    FB_yorg = fracti(ras->RAS_ORG.y);
	    FB_area_style = ctx->CTX_AREA_STYLE;
	    FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	    FB_ctx = ctx;
	    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
	      Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
	    FB_rnd_line = ((RND_FUNC **) rnd_func)
	      [RND_Line][(Unsgn32) FB_fill_style];
	    /* Going to call memory code */
	    sl_spam_sync_s2c(spam);

	    CHK_CURSOR_FLAG(ras);

	    FB_ctx = ctx;
	    i = count;
	    switch (type) {
	      case 0:		/* absolute polyline */
		FB_pen.x = fracti(*vect_list++ + xoff);
		FB_pen.y = fracti(*vect_list++ + yoff);
		while (--i > 0) {
		    p.x = fracti(*vect_list++ + xoff);
		    p.y = fracti(*vect_list++ + yoff);
		    RenderLine(ras, &p);
		    FB_pen.x = p.x;
		    FB_pen.y = p.y;
		}
		break;

	      case 1:		/* relative polyline */
		FB_pen.x = fracti(*vect_list++ + xoff);
		FB_pen.y = fracti(*vect_list++ + yoff);
		while (--i > 0) {
		    p.x = FB_pen.x + fracti(*vect_list++);
		    p.y = FB_pen.y + fracti(*vect_list++);
		    RenderLine(ras, &p);
		    FB_pen.x = p.x;
		    FB_pen.y = p.y;
		}
		break;

	      case 2:		/* absolute line segments */
		while (i-- > 0) {
		    FB_pen.x = fracti(*vect_list++ + xoff);
		    FB_pen.y = fracti(*vect_list++ + yoff);
		    p.x = fracti(*vect_list++ + xoff);
		    p.y = fracti(*vect_list++ + yoff);
		    RenderLine(ras, &p);
		}
	    }
	    goto exit;

	} else {
	    /* Set up attributes needed for dashes */
	    sl_ctx_bg_set(spam, Get_Col_Index(&(ctx->CTX_BACK_COLOR)));
	    FB_dash_pat = (fract *)Get_Context(ctx, CTX_LINE_PATTERN);
	    if (Get_Pat(FB_dash_pat,PAT_BIT_LENGTH)==0)
	      smc_digitize_pat(FB_dash_pat);
	    SMC_FB_lpat.offset = (sl_u32)Get_Pat(FB_dash_pat, PAT_OFFSET);
	    SMC_FB_lpat.bits = Get_Pat(FB_dash_pat, PAT_BIT_DATA);
	    SMC_FB_lpat.length = Get_Pat(FB_dash_pat, PAT_BIT_LENGTH);
	    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
	      Get_Screen(ras->ras_screen, SCR_DASH_FUN);
	    if (ctx->CTX_ROP != CTX_ROP_SRC) {
		sl_ctx_rop_set(spam, spam_rop[ctx->CTX_ROP]);
	    } 
	    FB_rnd_line = ((RND_FUNC **) rnd_func)
		  [RND_Line][(SMC_FB_lpat.length<=SL_LINE_OPT_PAT_SIZE)*4 +
			     (ctx->CTX_ROP != CTX_ROP_SRC) * 2 +
			     low_level_dashing - 1];

	    CHK_CURSOR_FLAG(ras);

	    FB_ctx = ctx;
	    i = count;
	    switch (type) {
	      case 0:		/* absolute polyline */
		FB_pen.x = fracti(*vect_list++ + xoff);
		FB_pen.y = fracti(*vect_list++ + yoff);
		while (--i > 0) {
		    p.x = fracti(*vect_list++ + xoff);
		    p.y = fracti(*vect_list++ + yoff);
		    RenderLine(ras, &p);
		    FB_pen.x = p.x;
		    FB_pen.y = p.y;
		}
		break;

	      case 1:		/* relative polyline */
		FB_pen.x = fracti(*vect_list++ + xoff);
		FB_pen.y = fracti(*vect_list++ + yoff);
		while (--i > 0) {
		    p.x = FB_pen.x + fracti(*vect_list++);
		    p.y = FB_pen.y + fracti(*vect_list++);
		    RenderLine(ras, &p);
		    FB_pen.x = p.x;
		    FB_pen.y = p.y;
		}
		break;

	      case 2:		/* absolute line segments */
		while (i-- > 0) {
		    FB_pen.x = fracti(*vect_list++ + xoff);
		    FB_pen.y = fracti(*vect_list++ + yoff);
		    p.x = fracti(*vect_list++ + xoff);
		    p.y = fracti(*vect_list++ + yoff);
		    RenderLine(ras, &p);
		}
	    }
	    goto exit;
	}
    }

    /*
     * Let's do solid lines rop/norop in-line to save the function call
     */

    inc = Get_Context(ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;

    fb = Get_Raster(ras,RAS_SMC_MAPPING);
    lb = Get_Raster(ras,RAS_LINEBYTES);

    /* Must distinguis between 32 bit renderers and 8 bit renders */
    switch (ras->ras_depth_index) {
      case RAS_DEPTH_32:
	if (ctx->CTX_ROP == CTX_ROP_SRC) {
	    cfunc = sl_cline_fill_32;
	    cfunc_setup = sl_cline_fill_32_setup;
	    func = sl_line_fill_32;	    
	} else  {
	    sl_ctx_rop_set(spam, spam_rop[ctx->CTX_ROP]);
	    cfunc = sl_cline_fill_32_rop;
	    cfunc_setup = sl_cline_fill_32_rop_setup;
	    func = sl_line_fill_32_rop;
	}
	break;
      case RAS_DEPTH_8:
	if (ctx->CTX_ROP == CTX_ROP_SRC) {
	    cfunc = sl_cline_fill_8;
	    cfunc_setup = sl_cline_fill_8_setup;
	    func = sl_line_fill_8;	    
	} else  {
	    sl_ctx_rop_set(spam, spam_rop[ctx->CTX_ROP]);
	    cfunc = sl_cline_fill_8_rop;
	    cfunc_setup = sl_cline_fill_8_rop_setup;
	    func = sl_line_fill_8_rop;
	}
	break;
    }

    if (Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT)) {
	/* single rectangle clip */
	Sgn32 	p0cliptest, p1cliptest;

	/* clip coordinates converted into raster coordinates */
	clipminy = ras->ras_clip_shape.SHAPE_YMIN - rby;
	clipmaxy = ras->ras_clip_shape.SHAPE_YMAX - rby;
	clipminx =  ras->ras_clip_shape.SHAPE_XMIN - rbx;
	clipmaxx = ras->ras_clip_shape.SHAPE_XMAX - rbx;
	i = count;
	switch(type) {
	  case 0:		/* absolute polyline */
	    x0 =  *vect_list++ + xoff;
	    y0 =  *vect_list++ + yoff;
	    while (--i > 0) {
		x = *vect_list++ + xoff;
		y = *vect_list++ + yoff;
		p0cliptest = smc_cliptest(x0,y0,clipminx,clipminy,
					  clipmaxx,clipmaxy);
		p1cliptest = smc_cliptest(x,y,clipminx,clipminy,
					  clipmaxx,clipmaxy);
		if (p0cliptest | p1cliptest) {
		    /* Must perform clipping */
		    if (p0cliptest & p1cliptest)
		      /* Trivial reject */
		      continue;
		    (*cfunc_setup)(fb, lb, x0, y0, x, y,
				   inc, &setup);
		    (*cfunc)(clipminx, clipminy, clipmaxx, clipmaxy, &setup);
		} else
		  (*func)(fb, lb, x0, y0, x, y, inc);

		x0 = x;
		y0 = y;
	    }
	    break;

	  case 1:		/* relative polyline */
	    x0 =  *vect_list++ + xoff;
	    y0 =  *vect_list++ + yoff;
	    while (--i > 0) {
		x = x0 + *vect_list++;
		y = y0 + *vect_list++;
		p0cliptest = smc_cliptest(x0,y0,clipminx,clipminy,
					  clipmaxx,clipmaxy);
		p1cliptest = smc_cliptest(x,y,clipminx,clipminy,
					  clipmaxx,clipmaxy);
		if (p0cliptest | p1cliptest) {
		    /* Must perform clipping */
		    if (p0cliptest & p1cliptest)
		      /* Trivial reject */
		      continue;
		    (*cfunc_setup)(fb, lb, x0, y0, x, y, inc, &setup);
		    (*cfunc)(clipminx, clipminy, clipmaxx,clipmaxy, &setup);
		} else
		  (*func)(fb, lb, x0, y0, x, y, inc);
		x0 = x;
		y0 = y;
	    }
	    break;

	  case 2:		/* absolute line segments */
	    while (i-- > 0) {
		x0 =  *vect_list++ + xoff;
		y0 =  *vect_list++ + yoff;
		x = *vect_list++ + xoff;
		y = *vect_list++ + yoff;
		p0cliptest = smc_cliptest(x0,y0,clipminx,clipminy,
					  clipmaxx,clipmaxy);
		p1cliptest = smc_cliptest(x,y,clipminx,clipminy,
					  clipmaxx,clipmaxy);
		if (p0c    x = Get_Raster(dst_raster, RAS_XORG);
    y = Get_Raster(dst_raster, RAS_YORG);
    Point_B2D(&o, x + torg.x, y + torg.y);
    Point_B2D(&d, tdim.x, tdim.y);

    if (fill_raster) {
	fill_base_x = fill_raster->ras_base.x;
	fill_base_y = fill_raster->ras_base.y;
    }
    else {
        Fatal_Internal(SH_MEM_TEXGLYS_NULL_FILL_RAS,
		"\nTEXTURE_GLYPH_SHAPE: Context CTX_FILL_RASTER is NULL.");
        return(NULL);
    }

    fill_width = Get_Raster(fill_raster, RAS_WIDTH);
    fill_height = Get_Raster(fil i-- > 0) {
		  x = *vect_list++ + xoff;
		  y = *vect_list++ + yoff;
		  (*cfunc_setup)(fb, lb, x0, y0, x, y,
				 inc, &setup);

		  sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		  while (*sptr != Y_EOL) {
		      clipminy = *sptr++ - rby;
		      clipmaxy = *(sptr++) -  rby;
		      while (*sptr != X_EOL) {
			  clipminx = *sptr++ - rbx;
			  clipmaxx =  *(sptr++) -  rbx;
			  (*cfunc)(clipminx, clipminy, clipmaxx, clipmaxy,
				   &setup);
		      }
		      sptr++;
		  }
		  x0 = x;
		  y0 = y;
	      }
	      break;

	    case 1:		/* relative polyline */
	      x0 = *vect_list++ + xoff;
	      y0 = *vect_list++ + yoff;
	      --i;
	      while( i-- > 0) {
		  x = x0 + *vect_list++;
		  y = y0 + *vect_list++;
		  (*cfunc_setup)(fb, lb, x0, y0, x, y,
				 inc, &setup);

		  sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		  while (*sptr != Y_EOL) {
		      clipminy = *sptr++ - rby;
		      clipmaxy = *(sptr++) -  rby;
		      while (*sptr != X_EOL) {
			  clipminx = *sptr++ - rbx;
			  clipmaxx =  *(sptr++) - rbx;
			  (*cfunc)(clipminx, clipminy, clipmaxx, clipmaxy,
				   &setup);
		      }
		      sptr++;
		  }
	      }
	      break;

	    case 2:		/* absolute line segments */
	      while( i-- > 0) {
		  x0 = *vect_list++ + xoff;
		  y0 = *vect_list++ + yoff;
		  x = *vect_list++ + xoff;
		  y = *vect_list++ + yoff;
		  (*cfunc_setup)(fb, lb, x0, y0, x, y,
				 inc, &setup);

		  sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		  while (*sptr != Y_EOL) {
		      clipminy = *sptr++ - rby;
		      clipmaxy = *(sptr++) - rby;
		      while (*sptr != X_EOL) {
			  clipminx = *sptr++ - rbx;
			  clipmaxx =  *(sptr++) - rbx;
			  (*cfunc)(clipminx, clipminy, clipmaxx, clipmaxy,
				   &setup);
		      }
		      sptr++;
		  }
	      }
	      break;
	  }
    }

exit:
    wg_unlock(ras);
    Unlock_Cursor;
}

/****
 *
 * sh_smc_L2Dsg(ras, p)
 * Renders a vector into a SHAPE object and clips it against the
 * raster clip area. Assumes endpoints of the vector are in
 * FB_pen and p.
 * 
 *
 ****/
void
sh_smc_L2Dsg32(ras, p)
    RASTER ras;		/* raster to draw into */
    POINT_B2D *p;	/* vector endpoint */
{
    ENTRY      		*sptr;
    Sgn32		rbx = ras->ras_base.x;
    Sgn32		rby = ras->ras_base.y;
    Sgn32		y1,y2;
    sl_lsetup 		setup;
    int			inc;
    sl_u8		*fb;

    fb = Get_Raster(ras,RAS_SMC_MAPPING);
    inc = Get_Context(FB_ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;

    sl_cline_fill_32_setup(fb,Get_Raster(ras,RAS_LINEBYTES),
			   lfloorfr(FB_pen.x) - rbx,
			   lfloorfr(FB_pen.y) - rby,
			   lfloorfr(p->x) - rbx,
			   lfloorfr(p->y) - rby,
			   inc, &setup);
    
    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
    while (*sptr != Y_EOL) {
	y1 = *sptr++ - rby;
	y2 = *(sptr++) - 1 - rby;
	while (*sptr != X_EOL) {
	    sl_cline_fill_32(*(sptr++)-rbx, y1,
			     *(sptr++)-1-rbx,y2, &setup);
	}    
	sptr++;
    }
}

/****
 *
 * sh_lg_L2Drg32(ras, p)
 *
 * Draws a single vector within a rectangle.
 * If it lies entirely within the rectangle then fast rendering is used.
 * Otherwise the clipped line routines are used.
 *
 * This routine assumes the vector endpoints are in FB_pen and p.
 * It is called from the generic pipeline,
 *
 ****/
void
sh_smc_L2Drg32(ras, p)
    RASTER	ras;
    POINT_B2D 	*p;
{
    Sgn32		x0, y0, x, y;
    Sgn32		inc;
    Sgn32		clipminx,clipmaxx,clipminy,clipmaxy;
    Sgn32	 	p0cliptest, p1cliptest;
    sl_u8		*fb;
    sl_u32		lb;
    Sgn32	 	rbx = ras->ras_base.x;
    Sgn32 		rby = ras->ras_base.y;
    sl_lsetup 		setup;

    fb = Get_Raster(ras,RAS_SMC_MAPPING);
    lb = Get_Raster(ras,RAS_LINEBYTES);

    x0 = lfloorfr(FB_pen.x);
    y0 = lfloorfr(FB_pen.y);
    x = lfloorfr(p->x);
    y = lfloorfr(p->y);

    inc = Get_Context(FB_ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;

    clipminy = ras->ras_clip_shape.SHAPE_YMIN - rby;
    clipmaxy = ras->ras_clip_shape.SHAPE_YMAX - 1 - rby;
    clipminx =  ras->ras_clip_shape.SHAPE_XMIN - rbx;
    clipmaxx = ras->ras_clip_shape.SHAPE_XMAX - 1 - rbx;

    p0cliptest = smc_cliptest(x0,y0,clipminx,clipminy,clipmaxx,clipmaxy);
    p1cliptest = smc_cliptest(x,y,clipminx,clipminy,clipmaxx,clipmaxy);
    if (p0cliptest | p1cliptest) {
	/* Must perform clipping */
	if (p0cliptest & p1cliptest)
	  /* Trivial reject */
	  return;
	sl_cline_fill_32_setup(fb, lb, x0, y0, x, y, inc, &setup);
	sl_cline_fill_32_rop(clipminx, clipminy, clipmaxx, clipmaxy, &setup);
    } else
      sl_line_fill_32_rop(fb, lb, x0, y0, x, y, inc);
    return;
}


/****
 *
 * sh_smc_L2Dsg(ras, p)
 * Renders a vector into a SHAPE object and clips it against the
 * raster clip area. Assumes endpoints of the vector are in
 * FB_pen and p.
 * 
 *
 ****/
void
sh_smc_L2Dsg8(ras, p)
    RASTER ras;		/* raster to draw into */
    POINT_B2D *p;	/* vector endpoint */
{
    ENTRY      		*sptr;
    Sgn32		rbx = ras->ras_base.x;
    Sgn32		rby = ras->ras_base.y;
    Sgn32		y1,y2;
    sl_lsetup 		setup;
    int			inc;
    sl_u8		*fb;

    fb = Get_Raster(ras,RAS_SMC_MAPPING);
    inc = Get_Context(FB_ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;

    sl_cline_fill_8_setup(fb,Get_Raster(ras,RAS_LINEBYTES),
			   lfloorfr(FB_pen.x) - rbx,
			   lfloorfr(FB_pen.y) - rby,
			   lfloorfr(p->x) - rbx,
			   lfloorfr(p->y) - rby,
			   inc, &setup);
    
    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
    while (*sptr != Y_EOL) {
	y1 = *sptr++ - rby;
	y2 = *(sptr++) - 1 - rby;
	while (*sptr != X_EOL) {
	    sl_cline_fill_8(*(sptr++)-rbx, y1,
			     *(sptr++)-1-rbx,y2, &setup);
	}    
	sptr++;
    }
}

/****
 *
 * sh_lg_L2Drg(ras, p)
 *
 * Draws a single vector within a rectangle.
 * If it lies entirely within the rectangle then fast rendering is used.
 * Otherwise the clipped line routines are used.
 *
 * This routine assumes the vector endpoints are in FB_pen and p.
 * It is called from the generic pipeline,
 *
 ****/
void
sh_smc_L2Drg8(ras, p)
    RASTER	ras;
    POINT_B2D 	*p;
{
    Sgn32		x0, y0, x, y;
    Sgn32		inc;
    Sgn32		clipminx,clipmaxx,clipminy,clipmaxy;
    Sgn32	 	p0cliptest, p1cliptest;
    sl_u8		*fb;
    sl_u32		lb;
    Sgn32	 	rbx = ras->ras_base.x;
    Sgn32 		rby = ras->ras_base.y;
    sl_lsetup 		setup;

    fb = Get_Raster(ras,RAS_SMC_MAPPING);
    lb = Get_Raster(ras,RAS_LINEBYTES);

    x0 = lfloorfr(FB_pen.x);
    y0 = lfloorfr(FB_pen.y);
    x = lfloorfr(p->x);
    y = lfloorfr(p->y);

    inc = Get_Context(FB_ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;

    clipminy = ras->ras_clip_shape.SHAPE_YMIN - rby;
    clipmaxy = ras->ras_clip_shape.SHAPE_YMAX - 1 - rby;
    clipminx =  ras->ras_clip_shape.SHAPE_XMIN - rbx;
    clipmaxx = ras->ras_clip_shape.SHAPE_XMAX - 1 - rbx;

    p0cliptest = smc_cliptest(x0,y0,clipminx,clipminy,clipmaxx,clipmaxy);
    p1cliptest = smc_cliptest(x,y,clipminx,clipminy,clipmaxx,clipmaxy);
    if (p0cliptest | p1cliptest) {
	/* Must perform clipping */
	if (p0cliptest & p1cliptest)
	  /* Trivial reject */
	  return;
	sl_cline_fill_8_setup(fb, lb, x0, y0, x, y, inc, &setup);
	sl_cline_fill_8_rop(clipminx, clipminy, clipmaxx, clipmaxy, &setup);
    } else
      sl_line_fill_8_rop(fb, lb, x0, y0, x, y, inc);
    return;
}


