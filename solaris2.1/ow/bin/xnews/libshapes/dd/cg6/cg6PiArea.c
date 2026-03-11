#ident "@(#)cg6PiArea.c	23.12 92/01/29 SHAPES/CG6 SMI"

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
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "di/fb_render.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/pt_uns.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ctx.h"
#include "ras.h" /* for FBC_DRAW_STATUS_FULL */
#include "lg_trans.h"

typedef SHAPE (*SHAPE_FUNC)();

/*
 * FBCMovePen(fbc)
 * Store the pen position in all FBC locations. This is only called
 * if there is an open polygon with no moves and a line is encountered.
 * It simulates the missing move.
 */
#define	FBCMovePen(fbc)	if (nedges < 0) { \
	FBC_RD_PEN(fbc, &FB_pen);			\
        FBC_ST(fbc, fbc_IPOINTABSY, floorfr(FB_pen.y - FB_yorg));\
        FBC_ST(fbc, fbc_IPOINTABSX, floorfr(FB_pen.x - FB_xorg));\
	nedges = 0; }

/*
 * ClosePoly() Close open polgon
 *   nedges == -1	No polygon open, no move encountered
 *   nedges == 0	Polygon open, only move encountered
 *   nedges > 0		Polygon open, move and nedges lines encountered
 */
#define	ClosePoly if (nedges > 0) { FBC_DRAWCHECK(tec, out); }

/*
 * When we call Close_Bound, we have to check if the first point in 
 * th bound is in floating point or fract format.
 */

#define	CloseOnMoveG \
{								\
	if ((Get_Et(FB_et, ET_BOUND)->edge_type) & EDGE_TYPE_FLT)	\
	{							\
	  POINT_F2D fpen;					\
	  fpen.x = floatfr(FB_pen.x);				\
	  fpen.y = floatfr(FB_pen.y);				\
	  Close_Bound_Flt(FB_et, ep, &(fpen));			\
	}else							\
	  Close_Bound(FB_et, ep, &(FB_pen));			\
}

#define EDGE_READ_BACK 1

extern	PATH_POINT *sh_lg_curve_area_disp();
static	POINT_B2D  p;
static	PATH_POINT *moveptr;
static	PATH_POINT *start;
static	Unsgn8	   numedges;

/****
 *
 * area_close(ep, ras)
 * Close current area.
 * If the last vertex is not the same as the first vertex of the
 * current bound, we add another edge to close the polygon.
 *
 ****/
static POLY_EDGE *
area_close(ep, ras)
/*    --needs--			 */
FAST	POLY_EDGE *ep;		/* -> last edge */
	RASTER	ras;		/* -> raster */
{
FAST	ET	et = FB_et;
FAST	int	nedges;

        if (Empty_Et(et)) return (ep);          /* no edges? */
        assert(Get_Et(et, ET_CUR) > Get_Et(et, ET_START));
	if ((Get_Et(FB_et, ET_BOUND)->edge_type) & EDGE_TYPE_FLT)
	{
	  POINT_F2D fpen;
	  fpen.x = floatfr(FB_pen.x);
	  fpen.y = floatfr(FB_pen.y);
          Close_Pgon_Flt(et, ep, &fpen);	/* Verify polygon is closed */
	}else
          Close_Pgon(et, ep, &FB_pen);		/* Verify polygon is closed */
        End_Et(et);                             /* terminate edge table */
	nedges = Get_Et(et, ET_NEDGES) - 3;	/* get # edges */
        if ((nedges < 0 ) || (nedges > 3)) nedges = 3;	/* bound at 3 edges */
        (((SHAPE_FUNC *) FB_rnd_pgon)[nedges]) (ras, Get_Et(et, ET_START));
        return (ep = Get_Et(et, ET_CUR));
}

/****
 *
 * sh_lg_area_2GS(ctx, pptr, dev)
 * Convert path to edge table. Assume:
 *	Unanalyzed path
 *	2D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	View clipping not enabled
 *	All CTX_CLOSE_STYLE values supported
 *
 * notes:
 * 1. Transform coordinates with TEC, the transformed result will have
 *    raster offset added to it.
 * 2. Build edge table
 * 3. Render polygon from edge table, scan conversion
 *    accelerated by FBC
 *
 ****/
PATH_POINT *
sh_lg_area_2GS(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --uses--			 */
FAST	FBC_PTR	tec = SCR_FBC(ctx->CTX_RASTER->ras_screen);
FAST	POLY_EDGE *ep;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	Unsgn8  no_msg = 1;
FAST	Unsgn32 *tx = SCR_trans_x(ras->ras_screen);
FAST	Unsgn32 *ty = SCR_trans_y(ras->ras_screen);
	Unsgn8	exception_occured = 0;

	AddRasOfs(ras);			/* add raster ofs to matrix */
	LEGO_AUTOLOAD_DIS(tec);		/* disable autoload */
	ep = Get_Et(FB_et, ET_CUR);	/* store pen in first edge */
        TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
        TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	ep->xstart.i = FB_pen.x;
	ep->ystart.i = FB_pen.y;
	--pptr;

loop:
	if (exception_occured) return;
	FOREVER switch ((++pptr)->b.t)
       {
	case PT_MOVE_B2D:			/* move absolute bin 2D */
	XFORM_ABS_B2D(pptr, &p, tec, out, tx,ty); goto bound;

	case PT_MOVE_F2D:			/* move absolute flt 2D */
	XFORM_ABS_F2D(pptr, &p, tec, out, tx,ty); goto bound;

	case PT_MOVEREL_B2D:			/* move relative bin 2D */
	XFORM_REL_B2D(pptr, &p, tec, out, tx,ty); goto bound;

	case PT_MOVEREL_F2D:			/* move relative flt 2D */
	XFORM_REL_F2D(pptr, &p, tec, out, tx,ty);
/*
 * If AREA_STYLE set to CLOSE_MOVE, close the current polygon before
 * starting a new bound. (Polygons cannot have holes in this mode).
 */
bound:	CloseOnMoveG;
	FB_pen.x = p.x;
	FB_pen.y = p.y;
	break;

	case PT_LINEREL_F2D:			/* line relative flt 2D */
	XFORM_REL_F2D(pptr, &p, tec, out, tx,ty); goto edge;

	case PT_LINE_F2D:			/* line absolute flt 2D */
	XFORM_ABS_F2D(pptr, &p, tec, out, tx,ty); goto edge;

	case PT_LINEREL_B2D:			/* line relative bin 2D */
	XFORM_REL_B2D(pptr, &p, tec, out, tx, ty); goto edge;

	case PT_LINE_B2D:			/* line absolute bin 2D */
	XFORM_ABS_B2D(pptr, &p, tec, out, tx,ty);
edge:
	Point_Edge(ep, &(FB_pen), &p);
	break;

	case PATH_CLOSE_SUB:
        Close_Bound_Update(FB_et, ep, &(FB_pen));
	break;

	case PATH_CLOSE:
	if (!Empty_Et(FB_et)) ep = area_close(ep, ras);
	break;

	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr))) goto bad;
	--pptr;
	ep = Get_Et(FB_et, ET_CUR);	/* get current edge */
	LOAD_FRACT(tec, SCR_data_type(ras->ras_screen));
	break;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, (COLOR *) pptr);
	FBC_ST_FCOLOR(tec, FB_col);
	break;

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_area_disp;
	break;

	UNSUPPORTED_POINTS
	default:
bad:	SubRasOfs(ras);
err:	Error_Internal(SH_RND_BAD_PATH,
		"Render(area_2GS): Illegal path item.");
	return (NULL);

	case PATH_END:
	if (!Empty_Et(FB_et)) ep = area_close(ep, ras);
	SubRasOfs(ras);
	ctx->CTX_RASTER_PEN.x = *tx - FB_xorg;
	ctx->CTX_RASTER_PEN.y = *ty - FB_yorg;
        if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	return (NULL);
       }
out:	if (Get_Et(FB_et, ET_NEDGES)) Clear_Et(FB_et);
	exception_occured = 1;
	EXCEPTION_MSG(tec, "Render(area_2GS): TEC exception occurs");
}

/****
 *
 * area_2US(ctx, pptr, tec, ret3d)
 * Render unanalyzed path as polygons. Assume:
 *	Unanalyzed path
 *	3D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	View clipping not enabled.
 *
 * If a "too many edges" exception occurs:
 *   1. Copy points from FBC to edge table
 *   2. Set raster pen position from FBC
 *   3. Call pipeline sh_lg_area_2GS that builds up the edge table.
 * 
 * Since this pipeline does not Close On Move set, when there is
 * a MOVE encountered, it means we are processing a polygon with
 * multi-bounds, so we have to switch to another pipeline, that builds
 * up the edge table, to finish up the current polygon.
 *
 * Notes:  The transferred point does NOT have raster offset added
 *	to it.  In this routine, we are using the FBC's raster offset
 *	register to convert the point to screen coord.
 *
 ****/
PATH_POINT *
sh_lg_area_2US(ctx, pptr, ret3d)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
	Unsgn8	ret3d;		/* 1=return on 3D, else call sh_lg_area_3US */
{
/*    --calls--			 */
local	PATH_POINT *sh_lg_area_2GS();

/*    --uses--			 */
local	PATH_POINT *moveptr;
local	PATH_POINT *start;
FAST	SCREEN	scr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR	tec = SCR_FBC(scr);
FAST	Sgn32	status;
FAST	Sgn8	nedges;
	Unsgn8  no_msg = 1;
	Unsgn8  exception_occured = 0;

	if (!ret3d)			/* not called from area_3US? */
	  {
 	   /* indicate ras ofs in use */
           SCR_ras_ofs_on(scr) = 1;
           FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
           TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
           TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	   moveptr = 0;
	   start = pptr;
	   numedges = -1;
	 }
	nedges = numedges;
loop:
	if (exception_occured) return;
	LEGO_AUTOLOAD_EN(tec);
	FOREVER switch (pptr->b.t)
       {
	case PT_MOVE_F2D:		/* move absolute flt 2D */
	if (nedges > 0) goto genpoly;
	nedges = 0;
	PT_ABS_F2D_NC(pptr, tec);
	moveptr = pptr++;
	if (pptr->b.t == PT_LINE_F2D) goto lf;
	break;

	case PT_MOVE_B2D:		/* move absolute bin 2D */
	if (nedges > 0) goto genpoly;
	nedges = 0;
	PT_ABS_B2D_NC(pptr, tec);
	moveptr = pptr++;
	if (pptr->b.t == PT_LINE_B2D) goto lb;
	break;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	if (nedges > 0) goto genpoly;
	nedges = 0;
	PT_REL_F2D_NC(pptr, tec);
	moveptr = pptr++;
	if (pptr->b.t == PT_LINEREL_F2D) goto lrf;
	break;

	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	if (nedges > 0) goto genpoly;
	nedges = 0;
	PT_REL_B2D_NC(pptr, tec);
	moveptr = pptr++;
	if (pptr->b.t == PT_LINEREL_B2D) goto lrb;
	break;

	case PT_LINE_F2D: 		/* line absolute flt 2D */
	FBCMovePen(tec);
lf:	do
	  {
	   if (++nedges < 4)
	      { QUAD_ABS_F2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINE_F2D);
	break;

	case PT_LINE_B2D:		/* line absolute bin 2D */
	FBCMovePen(tec);
lb:	do
	  {
	   if (++nedges < 4) { QUAD_ABS_B2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINE_B2D);
	break;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	FBCMovePen(tec);
lrf:	do
	  {
	   if (++nedges < 4) { QUAD_REL_F2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINEREL_F2D);
	break;

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	FBCMovePen(tec);
lrb:	do
	  {
	   if (++nedges < 4) { QUAD_REL_B2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINEREL_B2D);
	break;

/*
 * Closure
 * PATH_CLOSE_SUB indicates a polygon with holes. Generic case.
 */
	case PATH_CLOSE_SUB:
	if (nedges > 0) goto genpoly;
	pptr++;
	break;

	case PATH_CLOSE:
	pptr++;
	ClosePoly;
	nedges = -1;
	break;
/*
 * Curve control points
 */
	case PT_CURVE_B2H:
	case PT_CURVE_B2D:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	if (nedges > 0) goto genpoly;	/* polygon started? */
	FB_pen.x = *SCR_trans_x(scr) + FB_xorg;
	FB_pen.y = *SCR_trans_y(scr) + FB_yorg;
	goto noedge;
/*
 * Colors 
 */
	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	FB_col = APPLY_CMAP_8(ctx->CTX_RASTER->RAS_CMAP, (COLOR *) pptr);
	FBC_ST_FCOLOR(tec, FB_col);
	++pptr;
	break;
/*
 * Curve
 */
	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_area_disp;
	++pptr;
	break;

	UNSUPPORTED_POINTS
	 default:
bad:	Error_Internal(SH_RND_BAD_PATH,
		"Render(sh_lg_area_2US): Illegal path item.");
	return (NULL);

	case PATH_END: 
	ClosePoly;
	ctx->CTX_RASTER_PEN.x = *SCR_trans_x(scr);
	ctx->CTX_RASTER_PEN.y = *SCR_trans_y(scr);
	return (NULL);
       }
/*
 * Drawing exception handler
 * Too many edges or illegal shape, polygon must be drawn in software.
 * Unload from LEGO and add to polygon edge table.
 */
exceed:	nedges--;
genpoly:
       {
	FAST	POLY_EDGE *ep;
		Unsgn32	  ix;
		Sgn32	  ox = ctx->CTX_RASTER->ras_base.x;
		Sgn32	  oy = ctx->CTX_RASTER->ras_base.y;
/*
 * find the starting Index Register where the first point is stored
 */
	TEC_CHECK(tec, err);
	ep = Get_Et(FB_et, ET_CUR);
	ix = FBC_PEN_BACK(tec, (nedges + 1));
	FBC_RD_NEXT_PEN(tec, &p, ix, ox, oy);
/*
 * Read next vertices from FBC into edge table.
 * Set TEC with correct pen position (screen coordinates).
 */
	while (nedges--)
	  {
	   FBC_RD_NEXT_PEN(tec, &FB_pen, ix, ox, oy);
	   Point_Edge(ep, &p, &FB_pen);
	   p.x = FB_pen.x, p.y = FB_pen.y;
	  }
noedge: TEC_CHECK(tec, err);
	ctx->CTX_RASTER_PEN.x = FB_pen.x;
	ctx->CTX_RASTER_PEN.y = FB_pen.y;
	return (sh_lg_area_2GS(ctx, pptr));
       }

out:	if (status & FBC_DRAW_SOFTWARE)
	  {
	   CLEAR_EXCEPTION(tec);
	   goto genpoly;
	  }
/* When a TEC expection occurs and gets here, it is either a math error,
 * ie, the exception happens during the transformation or it can be
 * convert-out error, ie, the floating number is too big to be read out
 * as fract.  Since we can't distinguis between this 2 case and the
 * starting pptr has been lost, we can't rebuilt an edge table, and,
 * instead of skipping to the next polygon, we choose to just return
 * without continuing with the path.
 */
err:	if (Get_Et(FB_et, ET_NEDGES)) Clear_Et(FB_et);
	exception_occured = 1;
	EXCEPTION_MSG(tec,  "Render(area_2US): TEC exception occurs");
}



/*
 * Area dispatch tables
 * sh_lg_area_disp	unanalyzed
 * sh_lg_area_anal	analyzed
 *
 * Index format:
 *	bit 1	FB_PIPE_SHAPE	set for non-rectangular clip
 *	bit 2	FB_PIPE_CLIP	set for view clipping
 *	bit 3	FB_PIPE_CM	set for close on move
 *
 ****/
#define	sh_lg_clip_area_2US	sh_lg_area_2US
#define	sh_lg_clip_area_2USM	sh_lg_area_2USM
#define	sh_lg_clip_area_2GS	sh_lg_area_2GS

#define	sh_lg_area_2USM	sh_lg_area_2US

        CLASS_OPER      sh_lg_area_disp[] = {
(CLASS_OPER)	sh_lg_area_2US,		/* 2D, rect, solid, no CM */
		NULL,
(CLASS_OPER)	sh_lg_area_2GS,		/* 2D, shape, solid, no CM */
		NULL,

(CLASS_OPER)	sh_lg_clip_area_2GS,	/* 2D, rect, solid, clip, no CM */
		NULL,
(CLASS_OPER)	sh_lg_clip_area_2GS,	/* 2D, shape, solid, clip, no CM */
		NULL,

(CLASS_OPER)	sh_lg_area_2USM,	/* 2D, rect, solid, CM */
		NULL,
(CLASS_OPER)	sh_lg_area_2GS,		/* 2D, shape, solid, CM */
		NULL,

(CLASS_OPER)	sh_lg_clip_area_2USM,	/* 2D, rect, solid, clip, CM */
		NULL,
(CLASS_OPER)	sh_lg_clip_area_2GS, 	/* 2D, shape, solid, clip, CM */
		NULL,
};

