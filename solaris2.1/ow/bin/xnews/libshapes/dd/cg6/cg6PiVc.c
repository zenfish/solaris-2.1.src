#ident "@(#)cg6PiVc.c	23.12 91/11/06 SHAPES/CG6 SMI"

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


/**********
 *
 *
 *	@@@@    @@@   @@@@   @@@@@  @   @  @@@@@   @@@@
 *	@   @    @    @   @  @      @   @  @      @
 *	@@@@     @    @@@@   @@@@   @   @  @@@@   @
 *	@        @    @      @       @ @   @      @
 *	@       @@@   @      @@@@@    @    @@@@@   @@@@
 *
 *	PIPEVEC - Lego Vector Pipeline
 *
 * Optimizations:
 * The code to render vectors directly to the TEC has been
 * optimized to do CPU operations during the TEC transformation time.
 * Things are kept in register whenever possible.
 * Currently, this code is optimized for the 68020 platform.
 *
 * The code to draw a polyline (consecutive PT_LINE_B2D opcodes)
 * loads the next coordinates into register variables X and Y while the
 * TEC is transforming the previous coordinates. Looping overhead and
 * checking the type of the next opcode is also somewhat overlapped 
 * with the TEC transformation:
 *
 * line: x = pptr->b.x; y = pptr->b.y;
 *	 *tec = y; *(tec - 1) = x; NEXT_POINT(pptr);
 *	 while (pptr->b.t == type)
 *	   {
 *	    x = pptr->b.x; y = pptr->b.y;
 *	    if (*statp < 0) goto stat;
 * load:    *tec = y; *(tec - 1) = x; NEXT_POINT(pptr);
 *	   }
 *
 **********/

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "sh_CMAP.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/shape.h"
#include "di/path.h"
#include "di/pt_uns.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ctx.h"
#include "ras.h"
#include "lg_trans.h"

/*
 *
 * NEXT_POINT(pptr)
 * Fast macro to get to the next point in a path. "path_point"
 * is a register variable that is loaded with the size of a
 * path item - sizeof(PATH_POINT). It is added to pptr to skip
 * to the next item. This generates faster code on the 68020
 * than the more straightforward "++pptr".
 *	addl path_point,pptr   vs.   lea PATH_POINT(pptr),pptr
 */
#define	NEXT_POINT(pptr) (pptr = (PATH_POINT *) ((char *) pptr + path_point))

extern	PATH_POINT *sh_lg_curve_vec_disp();
static	PATH_POINT *start;	/* start of path */
static  PATH_POINT *clipstart;  /* start of unclipped path */
static  ENTRY	*cliprect;	/* current clipping rectangle */

/****
 *
 * vec_2U(ctx, pptr, ret3d)
 * Render path as vectors. Assume:
 *	Unanalyzed path
 *	2D transform
 *	CTX_SHADE == CTX_SHADE_HOLLOW
 *	no CLOSE in path
 *	View clipping not enabled.
 *
 * The pen position is maintained in the TEC in raster coordinates.
 * The FBC_RASTEROFFSET register for the raster origin.
 *
 ****/
PATH_POINT *
sh_lg_vec_2U(ctx, pptr, ret3d)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT  *pptr;	/* -> current entry in path */
	Unsgn8 ret3d;		/* 1 = return on 3D, else call vec_3U */
{
/*    --calls--				 */
extern	PATH_POINT *sh_fb_vec_pipe_f2d();

/*    --uses--			 */
local	PATH_POINT *start;
FAST	Sgn32	*addr;
FAST	Sgn32	*statp;
FAST 	Sgn32	status, x, y;
FAST	Unsgn16	type;
FAST	Unsgn32	path_point = sizeof(PATH_POINT);
	Unsgn8	no_msg = 1;
	RASTER ras = Get_Context(ctx, CTX_RASTER);
FAST	FBC_PTR	tec = SCR_FBC(ras->ras_screen);

	statp = &(tec->fbc_DRAWSTATUS);
	if (!ret3d)			/* not called from vec_3U? */
	  {
           FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	   /* indicate ras ofs in use */
           SCR_ras_ofs_on(ras->ras_screen) = 1;
	   LEGO_AUTOLOAD_EN(tec);	/* enable autoload */
	   SET_PEN_2D(tec, &(ctx->CTX_RASTER_PEN));
	   clipstart = start = pptr;
	   cliprect  = Get_Shape(&(ras->ras_clip_shape), shape_data) + 4;
	  }
	else
	  {
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+3, fracti(1));
	  }
loop:	FOREVER switch (pptr->b.t)
       {
/*
 * Absolutes
 */
	case PT_LINE_B2D:			/* line absolute bin 2D */
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
	type = PT_LINE_B2D;
	goto line;

	case PT_MOVE_B2D:			/* move absolute bin 2D */
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
	type = PT_LINE_B2D;
move:	*addr = pptr->b.y; *(addr - 1) = pptr->b.x;
	NEXT_POINT(pptr);
	if (pptr->b.t != type) break;

line:	x = pptr->b.x; y = pptr->b.y;
	*addr = y; *(addr - 1) = x;
	NEXT_POINT(pptr);
	while (pptr->b.t == type)
	  {
	   x = pptr->b.x; y = pptr->b.y;
	   if (*statp < 0) goto stat;
load:	   *addr = y; *(addr - 1) = x;
	   NEXT_POINT(pptr);
	  }
	if (*statp < 0)
	  {
stat:	   while ((status = *statp) & FBC_DRAW_STATUS_FULL)
	      ;
	   if (status < 0) goto out;
	   if (pptr->b.t == type) goto load;
	  }
	if (pptr->b.t == (type & ~PT_LINE)) goto move;
	break;

	case PT_MOVE_F2D:			/* move absolute flt 2D */
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	type = PT_LINE_F2D;
	goto move;

	case PT_LINE_F2D:			/* line absolute flt 2D */
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	type = PT_LINE_F2D;
	goto line;
/*
 * Relatives
 */
	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	addr = (Sgn32 *) &(tec->tec_BLINERELY);
	type = PT_LINEREL_B2D;
	goto move;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	addr = (Sgn32 *) &(tec->tec_FLINERELY);
	type = PT_LINEREL_F2D;
	goto move;

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	addr = (Sgn32 *) &(tec->tec_BLINERELY);
	type = PT_LINEREL_B2D;
	goto line;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	addr = (Sgn32 *) &(tec->tec_FLINERELY);
	type = PT_LINEREL_F2D;
	goto line;

/*
 * Curve control points.
 * If there are rectangles left in the clip list, reprocess
 * the path to thoroughly clip the preceding vectors.
 * When all previous vectors have been clipped, draw the curve.
 * Reset pen position and start of unclipped vectors (clipstart).
 */
	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	addr = (Sgn32 *) tec;
	if (pptr > clipstart)
	  {
	   if ((status = *cliprect++) != X_EOL) goto clipx;
	   if ((status = *cliprect++) != Y_EOL) goto clipy;
	  }
	FB_pen.x = *SCR_trans_x(ras->ras_screen) + FB_xorg;
	FB_pen.y = *SCR_trans_y(ras->ras_screen) + FB_yorg;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	   CLEAR_EXCEPTION(tec);
	FBC_ST_RASOFFXY(tec, lfloorfr(FB_xorg), lfloorfr(FB_yorg));
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr)))
	  {
	    FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	    goto bad;
	  }
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	clipstart = pptr;
	ctx->CTX_RASTER_PEN.x = *SCR_trans_x(ras->ras_screen);
	ctx->CTX_RASTER_PEN.y = *SCR_trans_y(ras->ras_screen);
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	   CLEAR_EXCEPTION(tec);
       {
        FAST ENTRY *sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
	FBC_ST(addr, fbc_CLIPMINY, ((Sgn32)*sptr++ - ras->ras_base.y));
	FBC_ST(addr, fbc_CLIPMAXY, ((Sgn32)*sptr++ - 1 - ras->ras_base.y));
	FBC_ST(addr, fbc_CLIPMINX, ((Sgn32)*sptr++ - ras->ras_base.x));
	FBC_ST(addr, fbc_CLIPMAXX, ((Sgn32)*sptr++ - 1 - ras->ras_base.x));
	cliprect = sptr;
       }
	break;
/*
 * Colors: load to FBC
 */
	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, (COLOR *) pptr);
	FBC_ST_FCOLOR(tec, FB_col);

	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	NEXT_POINT(pptr);
	break;
/*
 * Curve: save curve parameters in context
 */
	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_vec_disp;
	NEXT_POINT(pptr);
	break;

	UNSUPPORTED_POINTS
	default:
bad:	Error_Internal(SH_RND_BAD_PATH,
			"Render(vec_2U): Illegal path item.");
	return (NULL);
/*
 * End of path.
 * If there are rectangles left in the clip list, store the next
 * clip rectangle in the FBC clip window and reprocess the path.
 * clipstart -> first path item which needs to be reclipped
 * CTX_RASTER_PEN = pen position at first unclipped item
 * When the path has been clipped to all rectangles,
 * restore pen position from TEC (raster coordinates) and return
 */
	case PATH_END: 
	addr = (Sgn32 *) tec;
	if ((status = *cliprect++) == X_EOL)	/* end of X list? */
	  {
	   if ((status = *cliprect++) == Y_EOL)	/* end of clip list? */
	     {
	      ctx->CTX_RASTER_PEN.x = *SCR_trans_x(ras->ras_screen);
	      ctx->CTX_RASTER_PEN.y = *SCR_trans_y(ras->ras_screen);
	      if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
		CLEAR_EXCEPTION(tec);
	      return (NULL);
	     }
clipy:	   FBC_ST(addr, fbc_CLIPMINY,((Sgn32)status - ras->ras_base.y));
	   FBC_ST(addr, fbc_CLIPMAXY,((Sgn32)*(cliprect++)-1-ras->ras_base.y));
	   status = *cliprect++;
	  }
clipx:	FBC_ST(addr, fbc_CLIPMINX, ((Sgn32)status - ras->ras_base.x));
	FBC_ST(addr, fbc_CLIPMAXX, ((Sgn32)*(cliprect++)-1-ras->ras_base.x));
	SET_PEN_2D(addr, &(ctx->CTX_RASTER_PEN));
	pptr = clipstart;			/* -> stuff to be reclipped */
	continue;				/* process path again */
       }
/*
 * LEGO exception handling
 * If we get a FBC_DRAW_SOFTWARE exception, draw the vector in
 * software and continue on. 
 */

out:	if (status & FBC_DRAW_SOFTWARE)
	  {
	   Unsgn32	saverop = FBC_RD(tec, fbc_RASTEROP);
	   /* disable overlap */
	   FBC_WAIT_WHILE_BUSY(tec);
	   FBC_ST(tec, fbc_RASTEROP, ((saverop & 0xFCFFFFFF) | 0x02000000));
	   sh_lg_L2Ds(ras);
	   CLEAR_EXCEPTION(tec);
	   FBC_ST(tec, fbc_RASTEROP, saverop);
           FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	   FBC_ST(tec, fbc_IPOINTABSX, (floorfr(FB_pen.x) - FB_xoff));
	   FBC_ST(tec, fbc_IPOINTABSY, (floorfr(FB_pen.y) - FB_yoff));
	   goto loop;
	  }
	EXCEPTION_MSG(tec, "Render(vec_2U): TEC exception occurs");
}


/****
 *
 * Vector dispatch tables
 * sh_lg_vec_disp      unanalyzed
 * sh_lg_vec_anal      analyzed
 *
 * Index format:
 *	bit 1	FB_PIPE_SHAPE	set for Clip Shape
 *	bit 2	FB_PIPE_CLIP	set for context view clipping
 *
 * The extra bits in the middle are so that these tables line up
 * with the generic dispatch index
 *
 ****/
extern	PATH_POINT *sh_lg_hol_2G();

#define	sh_lg_clip_vec_2A	sh_lg_vec_A
#define	sh_lg_clip_vec_2U	sh_lg_vec_2U
#define	sh_lg_clip_vec_2G	sh_lg_hol_2G

CLASS_OPER	sh_lg_vec_disp[] = {
	(CLASS_OPER) sh_lg_vec_2U,		/* 2D, rect */
	NULL,
	(CLASS_OPER) sh_lg_hol_2G,		/* 2D, shape */
	NULL,

	(CLASS_OPER) sh_lg_clip_vec_2U,		/* 2D, rect, clip */
	NULL,
	(CLASS_OPER) sh_lg_clip_vec_2G,		/* 2D, shape, clip */
	NULL,
};

