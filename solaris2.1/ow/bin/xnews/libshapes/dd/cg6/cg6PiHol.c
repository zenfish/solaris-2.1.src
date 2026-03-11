#ident "@(#)cg6PiHol.c	23.13 91/11/06 SHAPES/CG6 SMI"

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



#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "sh_CMAP.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/shape.h"
#include "di/sh_ET.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/pt_uns.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ctx.h"
#include "ras.h" /* for FBC_DRAW_STATUS_FULL */
#include "lg_trans.h"

extern	PATH_POINT *sh_lg_curve_vec_disp();
static	PATH_POINT *start;	/* start of path */
static	PATH_POINT *clipstart;	/* start of unclipped path */
static  ENTRY *cliprect;	/* current clipping rectangle */

/****
 *
 * CloseOnMoveG
 * Handles generic close-on-move. Calls vector routine. Pen
 * position includes raster offset, is in screen coordinates.
 *
 * CloseOnMoveU
 * Handles unanalyzed close-on-move. Uses FBC to draw line.
 * Pen position includes raster offset.
 * (see di/fb_ctx.h for explanation of HOL_xx codes)
 *
 * CloseHollow(fbc, out)
 * Close the current outline, drawing a line from the current
 * pen position to the most recent MOVE. FB_hol_move is in FRACT
 * and must be converted to INT first before passing to the FBC.
 *
 ****/
#define CloseHollow(fbc, out) { 				\
	FBC_ST(fbc, fbc_ILINEABSY, lfloorfr(FB_hol_move.y));	\
	FBC_ST(fbc, fbc_ILINEABSX, lfloorfr(FB_hol_move.x));	\
	FBC_DRAWCHECK(fbc, out); }

#define	CloseOnMoveU(fbc)
#define	CloseOnMoveG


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

/*
 * TEC_OFS(o)
 * Computes the offset of the given TEC structure field from 
 * the top of the TEC, return the number of longwords
 */
#define	TEC_OFS(o) ((Sgn32) &(((FBC_PTR) 0)->o) / sizeof(Sgn32))

/****
 *
 * hol_2U(ctx, pptr)
 * Render path as hollow vectors. Assume:
 *	Unanalyzed path
 *	3D transform
 *	CTX_SHADE == CTX_SHADE_OFF
 *	View clipping not enabled
 *
 * The pen position is maintained in the TEC in raster coordinates.
 * The FBC_RASTEROFFSET register for the raster origin.
 *
 * This routine handles both rectangular and non-rectangular clips regions.
 * Runs of vectors are clipped to a single rectangle repeatedly.
 * Curves use the generic code and clip to a SHAPE.
 *
 ****/
PATH_POINT *
sh_lg_hol_2U(ctx, pptr, ret3d)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
	Unsgn8	ret3d;		/* 1 = return on 3D, else call hol_3U */
{
/*    --uses--			 */
local	PATH_POINT *start;
	RASTER ras = Get_Context(ctx, CTX_RASTER);
FAST	Sgn32	*addr;
FAST	Sgn32	*statp = &((SCR_FBC(ras->ras_screen))->fbc_DRAWSTATUS);
FAST	Sgn32	status, x, y;
FAST	Sgn16	type;
FAST    Unsgn32 path_point = sizeof(PATH_POINT);
FAST	FBC_PTR	tec = SCR_FBC(ras->ras_screen);
	POINT_B2D move;
	Unsgn8  no_msg = 1;
	Unsgn32	*tx = SCR_trans_x(ras->ras_screen);
	Unsgn32	*ty = SCR_trans_y(ras->ras_screen);

	if (!ret3d)			/* not called from hol_3U? */
	  {
           FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
           SCR_ras_ofs_on(ras->ras_screen) = 1;	/* indicate ras ofs in use */
	   LEGO_AUTOLOAD_EN(tec);	/* enable autoload */
	   SET_PEN_2D(tec, &(ctx->CTX_RASTER_PEN));
	   move.x = FB_hol_move.x;
	   move.y = FB_hol_move.y;
	   start = clipstart = pptr;
 	   cliprect = Get_Shape(&(ras->ras_clip_shape), shape_data) + 4 ;
	  }
loop:
	FOREVER switch (pptr->b.t)
       {
/*
 * Absolutes
 */
	case PT_MOVE_B2D:			/* move absolute bin 2D */
	addr = (Sgn32 *) tec;
	CloseOnMoveU(addr);
	TEC_ST(addr, tec_BPOINTABSY, pptr->b.y);
	TEC_ST(addr, tec_BPOINTABSX, pptr->b.x);
	++pptr;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(addr);
	if (pptr->b.t != PT_LINE_B2D) break;
	addr += TEC_OFS(tec_BLINEABSY);
	type = PT_LINE_B2D;
	goto line;

	case PT_LINE_B2D:			/* line absolute bin 2D */
	type = PT_LINE_B2D;
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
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
	break;

	case PT_MOVE_F2D:			/* move absolute flt 2D */
	addr = (Sgn32 *) tec;
	CloseOnMoveU(addr);
	TEC_ST(addr, tec_FPOINTABSY, pptr->f.y);
	TEC_ST(addr, tec_FPOINTABSX, pptr->f.x);
	++pptr;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(addr);
	if (pptr->b.t != PT_LINE_F2D) break;
	type = PT_LINE_F2D;
	addr += TEC_OFS(tec_FLINEABSY);
	goto line;

	case PT_LINE_F2D:		/* line absolute flt 2D */
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	type = PT_LINE_F2D;
	goto line;
/*
 * Relatives
 */
	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	addr = (Sgn32 *) tec;
	CloseOnMoveU(addr);
	TEC_ST(addr, tec_BPOINTRELY, pptr->b.y);
	TEC_ST(addr, tec_BPOINTRELX, pptr->b.x);
	++pptr;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(addr);
	if (pptr->b.t != PT_LINEREL_B2D) break;
	addr += TEC_OFS(tec_BLINERELY);
	type = PT_LINEREL_B2D;
	goto line;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	addr = (Sgn32 *) tec;
	CloseOnMoveU(addr);
	TEC_ST(addr, tec_FPOINTRELY, pptr->f.y);
	TEC_ST(addr, tec_FPOINTRELX, pptr->f.x);
	++pptr;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(addr);
	if (pptr->b.t != PT_LINEREL_F2D) break;
	addr += TEC_OFS(tec_FLINERELY);
	type = PT_LINEREL_F2D;
	goto line;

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
	FB_pen.x = *tx + FB_xorg;
	FB_pen.y = *ty + FB_yorg;
	if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(addr);
	FBC_ST_RASOFFXY(tec, lfloorfr(FB_xorg), lfloorfr(FB_yorg));
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr)))
	  {
	    FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	    goto bad;
	  }
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	clipstart = pptr;
	ctx->CTX_RASTER_PEN.x = *tx;
	ctx->CTX_RASTER_PEN.y = *ty;
	if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(addr);
	move.x = FB_hol_move.x;
	move.y = FB_hol_move.y;
       {
	FAST ENTRY *sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
	FBC_ST(addr, fbc_CLIPMINY, ((Sgn32) *sptr++ - ras->ras_base.y));
	FBC_ST(addr, fbc_CLIPMAXY, ((Sgn32) *sptr++ - 1 - ras->ras_base.y));
	FBC_ST(addr, fbc_CLIPMINX, ((Sgn32) *sptr++ - ras->ras_base.x));
	FBC_ST(addr, fbc_CLIPMAXX, ((Sgn32) *sptr++ - 1 - ras->ras_base.x));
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
	NEXT_POINT(pptr);
	break;
/*
 * Curve: set context curve parameters
 */
	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_vec_disp;
	NEXT_POINT(pptr);
	break;
/*
 * Closure: draw closing line with FBC, save pen position in TEC
 * (pen does not include raster offset)
 */
	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	addr = (Sgn32 *) tec;
	NEXT_POINT(pptr);
	CloseHollow(addr, out);
	*tx = FB_hol_move.x;
	*ty = FB_hol_move.y;
	FB_hol_close &= ~HOL_MV;
	break;

	UNSUPPORTED_POINTS
	default:
bad:	Error_Internal(SH_RND_BAD_PATH,
			"Render(sh_lg_hol_2U): Illegal path item.");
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
	      ctx->CTX_RASTER_PEN.x = *tx;
	      ctx->CTX_RASTER_PEN.y = *ty;
	      if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	          CLEAR_EXCEPTION(addr);
	      return (NULL);
	     }
clipy:	   FBC_ST(addr, fbc_CLIPMINY,((Sgn32)status - ras->ras_base.y));
	   FBC_ST(addr, fbc_CLIPMAXY,((Sgn32)*(cliprect++)-1-ras->ras_base.y));
	   status = *cliprect++;
	  }
clipx:	FBC_ST(addr, fbc_CLIPMINX, ((Sgn32)status - ras->ras_base.x));
	FBC_ST(addr, fbc_CLIPMAXX, ((Sgn32) *(cliprect++)-1-ras->ras_base.x));
	SET_PEN_2D(addr, &(ctx->CTX_RASTER_PEN));
	pptr = clipstart;			/* -> stuff to be reclipped */
	FB_hol_move.x = move.x;			/* restore move position */
	FB_hol_move.y = move.y;
	FB_hol_close &= ~HOL_MV;
	continue;				/* process path again */
       }
/*
 * LEGO exception handling
 * If we get a FBC_DRAW_SOFTWARE exception, draw the vector in
 * software and continue on.
 */

out:    if (status & FBC_DRAW_SOFTWARE)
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
	EXCEPTION_MSG(tec,  "Render(hol_2U): TEC exception occurs");
}

/****
 *
 * sh_lg_hol_2G(ctx, pptr)
 * Render path as hollow vectors.
 *
 * 1. Transform coordinates with TEC. The transformed point has
 *    Raster Origin added to it already.
 * 2. Clip check in software
 * 3. Render vectors with FBC assist
 *
 * The pen position is maintained in FB_pen in screen coordinates.
 * The raster origin is added to the transformation matrix.
 *
 ****/
PATH_POINT *
sh_lg_hol_2G(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --uses--			 */
FAST    RASTER ras = Get_Context(ctx, CTX_RASTER);
FAST	FBC_PTR tec = SCR_FBC(ras->ras_screen);
	POINT_B2D p;
	Unsgn8 no_msg=1;
FAST	Unsgn32	*tx = SCR_trans_x(ras->ras_screen);
FAST	Unsgn32	*ty = SCR_trans_y(ras->ras_screen);

	AddRasOfs(ras);			/* add ras ofs to matrix */
	LEGO_AUTOLOAD_DIS(tec);		/* disable autoload */
	FB_pen.x = ctx->CTX_RASTER_PEN.x;
	FB_pen.y = ctx->CTX_RASTER_PEN.y;
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, FB_pen.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, FB_pen.y);
	FB_pen.x += FB_xorg, FB_pen.y += FB_yorg;
	FBC_ST(tec, fbc_IPOINTABSX, floorfr(FB_pen.x));
	FBC_ST(tec, fbc_IPOINTABSY, floorfr(FB_pen.y));
	--pptr;
loop:
	FOREVER switch ((++pptr)->b.t)
	  {

/*
 * Curve control points
 */
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   if (!(pptr = (*FB_curve_pipe)(ctx, pptr))) goto bad;
	   --pptr;
	   break;
/*
 * Moves
 */
	   case PT_MOVE_F2D:			/* move absolute flt 2D */
	   CloseOnMoveG;
	   XFORM_ABS_F2D(pptr, &FB_pen, tec, out, tx, ty);
mv:	   Coord_B2D(&FB_hol_move, FB_pen.x, FB_pen.y);
	   break;

	   case PT_MOVEREL_F2D:		/* move relative flt 2D */
	   CloseOnMoveG;
	   XFORM_REL_F2D(pptr, &FB_pen, tec, out, tx, ty);
	   goto mv;

	   case PT_MOVE_B2D:		/* move absolute bin 2D */
	   CloseOnMoveG;
	   XFORM_ABS_B2D(pptr, &FB_pen, tec, out, tx, ty);
	   goto mv;

	   case PT_MOVEREL_B2D:		/* move relative bin 2D */
	   CloseOnMoveG;
	   XFORM_REL_B2D(pptr, &FB_pen, tec, out, tx, ty);
	   goto mv;
/*
 * Lines
 */
	   case PT_LINE_F2D:		/* line absolute flt 2D */
	   XFORM_ABS_F2D(pptr, &p, tec, out, tx, ty);
line:	   RenderLine(ras, &p);
	   FB_pen.x = p.x;
	   FB_pen.y = p.y;
	   break;

	   case PT_LINEREL_F2D:		/* line relative flt 2D */
	   XFORM_REL_F2D(pptr, &p, tec, out, tx, ty);
	   goto line;

	   case PT_LINE_B2D:		/* line absolute bin 2D */
	   XFORM_ABS_B2D(pptr, &p, tec, out, tx, ty);
	   goto line;

	   case PT_LINEREL_B2D:		/* line relative bin 2D */
	   XFORM_REL_B2D(pptr, &p, tec, out, tx, ty);
	   goto line;
/*
 * Colors: load to FBC
 */
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, (COLOR *) pptr);
	   FBC_ST_FCOLOR(tec, FB_col);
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
	   break;
/*
 * Closure: draw closing line, save pen position (screen coords)
 */
	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	   RenderLine(ras, &FB_hol_move);	/* draw closing line */
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   FB_pen.x = FB_hol_move.x;		/* update pen */
	   FB_pen.y = FB_hol_move.y;
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   SubRasOfs(ras);			/* ras ofs out of matrix */
err:
	   Error_Internal(SH_RND_BAD_PATH,
			"Render(sh_lg_hol_2G): Illegal path item.");
	   return (NULL);
/*
 * End: remove raster offset from matrix, restore pen position
 * (screen coords of FB_pen -> raster coords of CTX_RASTER_PEN)
 */
	   case PATH_END: 
	   SubRasOfs(ras);			/* ras ofs out of matrix */
	   ctx->CTX_RASTER_PEN.x = FB_pen.x - FB_xorg;
	   ctx->CTX_RASTER_PEN.y = FB_pen.y - FB_yorg;
	   return (NULL);
	  }
out:
	EXCEPTION_MSG(tec,  "Render(hol_2G): TEC exception occurs");
}


/****
 *
 * Hollow dispatch tables
 * sh_lg_hol_disp      unanalyzed
 * sh_lg_hol_anal      analyzed

 * Index format:
 *	bit 1	FB_PIPE_SHAPE	set for Clip Shape
 *	bit 2	FB_PIPE_CLIP	set for context view clipping
 *      bit 3   LG_PIPE_VEC_CLIP   set for NO_RTM or RTM is an identity
 *
 * The extra bits in the middle are so that these tables line up
 * with the generic dispatch index
 *
 ****/
extern	PATH_POINT *sh_lg_hol_2G();

#define	sh_lg_clip_hol_2A	sh_lg_hol_A
#define	sh_lg_clip_hol_2U	sh_lg_hol_2U
#define	sh_lg_clip_hol_2G	sh_lg_hol_2G


CLASS_OPER	sh_lg_hol_disp[] = {
	(CLASS_OPER) sh_lg_hol_2U,	/* 2D, rect */
	NULL,
	(CLASS_OPER) sh_lg_hol_2G,	/* 2D, shape */
	NULL,

	(CLASS_OPER) sh_lg_clip_hol_2U,	/* 2D, rect, view clip */
	NULL,
	(CLASS_OPER) sh_lg_clip_hol_2G,	/* 2D, shape, view clip */
	NULL,
};

