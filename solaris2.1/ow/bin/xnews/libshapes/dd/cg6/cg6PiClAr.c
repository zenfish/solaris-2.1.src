#ifndef lint 
static char sccsid[] = "@(#)cg6PiClAr.c 23.8 91/04/02 Copyright 1988 Sun Micro";
#endif 

#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "di/fb_render.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/pt_uns.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ctx.h"
#include "ras.h"
#include "lg_trans.h"
#include "clipTrans.h"
#include "di/clip.h"

#ifndef NO_VIEW_CLIP

extern	PATH_POINT *sh_lg_curve_area_disp();
static Sgn32 (*clip_func)();

/****
 *
 * area_close(et, ras)
 * Close current area.
 * If the last vertex is not the same as the first vertex of the
 * current bound, we add another edge to close the polygon.
 *
 ****/
static POLY_EDGE *
lg_area_close(ep, ras, pen, fbc)
/* --needs--			 */
FAST	POLY_EDGE *ep;		/* -> last edge */
FAST	RASTER	ras;		/* -> raster */
FAST	POINT	*pen;
FAST	FBC_PTR	fbc;
{
FAST	ET	et = FB_et;

	if (Empty_Et(et)) return (ep);		/* no edges? */
	assert(Get_Et(et, ET_CUR) > Get_Et(et, ET_START));
	if (FB_ctx->ctx_clip_dim & CLIP_DIM_3D)
	  { 
	   if (FB_ctx->ctx_clip_dim & CLIP_DIM_H)
	       Close_Pgon_Flt_3H(et, ep, pen)
	   else
	       Close_Pgon_Flt_3D(et, ep, pen)
	  } else
	   { Close_Pgon_Flt(et, ep, pen); }
	End_Et(et);		/* terminate edge table */
	clip_func(et, FB_ctx);
	if (!Empty_Et_List(et))
	   RenderPgon(ras, Get_Et(et, ET_START));
	CLEAR_EXCEPTION(fbc);
	FBC_ST(fbc, fbc_CLIPCHECK, 0); /* clear clip residue */	
	Clear_Et(et);
	return (ep = Get_Et(et, ET_CUR));
}

/****
 *
 * sh_lg_clip_area_2GS(ctx, pptr)
 * Convert path to edge table. Assume:
 *	Unanalyzed path
 *	2D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	View clipping enabled
 *	All CTX_CLOSE_STYLE values supported
 *
 * notes:
 * 1. Transform coordinates with TEC, the transformed result will have
 *    raster offset added to it.
 * 2. Build edge table
 * 3. Render polygon from edge table, scan conversion
 *    accelerated by FBC
 *
 * Return NULL on error or if finished by the generic pipeline.
 *
 ****/
PATH_POINT *
sh_lg_clip_area_2GS(ctx, pptr)
/*	--needs--		 */
	CONTEXT	   ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*	--calls--			 */
extern	PATH_POINT *sh_lg_clip_area_3GS();
extern	Sgn32	sh_fb_clip_area_f2d();

/*	--uses--			 */
FAST    FBC_PTR tec;
FAST	POLY_EDGE *ep;
FAST	Unsgn8	close_move;
	RASTER 	ras = Get_Context(ctx, CTX_RASTER);
	POINT	float_pen, tp;
FAST	POINT   *fpen = &float_pen, *p=&tp;
FAST	SCREEN	scr = ras->ras_screen;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);

	tec = SCR_FBC(scr);
	FB_clip_xminf = ctx->ctx_clip_min.f.x + floatfr(FB_xorg);
	FB_clip_yminf = ctx->ctx_clip_min.f.y + floatfr(FB_yorg);
	FB_clip_xmaxf = ctx->ctx_clip_max.f.x + floatfr(FB_xorg);
	FB_clip_ymaxf = ctx->ctx_clip_max.f.y + floatfr(FB_yorg);
	clip_func = sh_fb_clip_area_f2d;
	AddRasOfs(ras);
	LOAD_FRACT(tec, SCR_data_type(scr));
	LEGO_AUTOLOAD_DIS(tec);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	Point_F2D(fpen,
		floatfr(ctx->CTX_RASTER_PEN.x + FB_xorg),
		floatfr(ctx->CTX_RASTER_PEN.y + FB_yorg));
	LOAD_FLOAT(tec, SCR_data_type(scr));
	ep = Get_Et(FB_et, ET_CUR);
	close_move = FB_area_style & CTX_CLOSE_MOVE;

	--pptr;
	FOREVER switch ( (++pptr)->b.t)
       {
	case PT_CURVE_B2H:
	case PT_CURVE_F2H:
	case PT_CURVE_B2D:
	case PT_CURVE_F2D:
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr, 0))) goto bad;
	ep = Get_Et(FB_et, ET_CUR);
	pptr--;
	break;

	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:

	case PT_MOVE_B3D:
	case PT_MOVE_F3D:
	case PT_MOVEREL_B3D:
	case PT_MOVEREL_F3D:

	case PT_LINE_B3D:
	case PT_LINE_F3D:
	case PT_LINEREL_B3D:
	case PT_LINEREL_F3D:
	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
	SubRasOfs(ras);                         /* restore raster offset */
#ifdef	SH_SMALL
	goto err;
#else
	if (!Set_Context(ctx, CTX_TYPE, CTX_3D))
	   goto err;
	if (!(pptr = sh_lg_clip_area_3GS(ctx, pptr)))
	   return (pptr);
	break;
#endif	/* SH_SMALL */

	case PT_MOVE_B2D:		/* move absolute bin 2D */
	XFORM_ABS_B2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVE_F2D:		/* move absolute flt 2D */
	XFORM_ABS_F2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	XFORM_REL_B2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	XFORM_REL_F2D(pptr, p, tec, out, tx, ty);
/*
 * If AREA_STYLE set to CLOSE_MOVE, close the current polygon before
 * starting a new bound. (Polygons cannot have holes in this mode).
 */
bound:
#ifndef NO_CLOSE_MOVE
	if (close_move) ep = lg_area_close(ep, ras, fpen, tec);
	else
#endif
	Close_Bound_Flt (FB_et, ep, fpen);
	fpen->f.x = p->f.x;
	fpen->f.y = p->f.y;
	break;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	XFORM_REL_F2D(pptr, p, tec, out, tx, ty);
	Point_Edge_Flt(ep, fpen, p);	/* vdc <-- p */
	break;

	case PT_LINE_F2D:		/* line absolute flt 2D */
	XFORM_ABS_F2D(pptr, p, tec, out, tx, ty);
	Point_Edge_Flt(ep, fpen, p);	/* vdc <-- p */
	break;

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	XFORM_REL_B2D(pptr, p, tec, out, tx, ty);
	Point_Edge_Flt(ep, fpen, p);	/* vdc <-- p */
	break;

	case PT_LINE_B2D:		/* line absolute bin 2D */
	XFORM_ABS_B2D(pptr, p, tec, out, tx, ty);
	Point_Edge_Flt(ep, fpen, p);	/* vdc <-- p */
	break;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	Color_Raster(ras, pptr);
	ctx->CTX_COLOR = *((COLOR *) pptr);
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
	break;

	case PATH_CLOSE_SUB:
	Close_Bound_Update_Flt(FB_et, ep, fpen);
	break;

	case PATH_CLOSE:
	if (!Empty_Et(FB_et)) ep = lg_area_close(ep, ras, fpen, tec);
	break;

	UNSUPPORTED_POINTS
	default:
	CLEAR_EXCEPTION(tec);
bad:	SubRasOfs(ras);                         /* restore raster offset */
err:	Error_Internal(SH_RND_BAD_PATH,
		"Render(sh_lg_clip_area_2GS): Illegal path item.");
	return (NULL);

	case PATH_END:
	if (!Empty_Et(FB_et)) ep = lg_area_close(ep, ras, fpen, tec);
	SubRasOfs(ras);                         /* restore raster offset */
	LOAD_FRACT(tec, SCR_data_type(scr));
	ctx->CTX_RASTER_PEN.x = *tx - FB_xorg;
	ctx->CTX_RASTER_PEN.y = *ty - FB_yorg;
	return (NULL);
       }

/*
 * LEGO exception handling.
 * Why are we calling this here???? (ND)
 */
out:	
	SubRasOfs(ras);                         /* restore raster offset */
	FB_pen.x = fracti(fpen->f.x);
	FB_pen.y = fracti(fpen->f.y);
/*	TecExcAbs(ctx, pptr, sh_fb_area_pipe_f2d); */
	return (NULL);
}

/****
 *
 * sh_lg_clip_area_2USM(ctx, pptr)
 * Render unanalyzed path as polygons. Assume:
 *	Unanalyzed path
 *	2D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	CTX_AREA_STYLE has CTX_CLOSE_MOVE set
 *	View clipping enabled.
 *
 * If a "too many edges" exception occurs:
 *   1. Copy points from FBC to edge table
 *   2. Set raster pen position from FBC
 *   3. Call generic close on move pipeline clip_area_2GSM
 *
 * Notes:  The transferred point does NOT have raster offset added
 *      to it.  In this routine, we are using the FBC's raster offset
 *      register to convert the point to screen coord.
 *
 * Return NULL on error or if finished by the generic floating
 * pipeline.
 *       
 *
 ****/
PATH_POINT *
sh_lg_clip_area_2USM(ctx, pptr, ret3d)
/*	--needs--		 */
	CONTEXT	   ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
	Unsgn8	   ret3d;	/* 1 = return on 3D, else call area_3USM */
{
/*	--uses--		 */
local   PATH_POINT *clip_area_2GSM();
extern  PATH_POINT *sh_lg_clip_area_3USM();
FAST    FBC_PTR tec;
FAST	Unsgn8	   nedges = 0;
FAST	PATH_POINT *moveptr = pptr;
	RASTER	   ras = Get_Context(ctx, CTX_RASTER);
	PATH_POINT *start = pptr;
FAST	SCREEN	scr = ras->ras_screen;
	Sgn32	status;

	tec = SCR_FBC(scr);
	SCR_ras_ofs_on(scr) = 1;   /* indicate ras ofs in use */
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);

	LOAD_FRACT(tec, SCR_data_type(scr));
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);

	FB_clip_xminf = ctx->ctx_clip_min.f.x + floatfr(FB_xorg);
	FB_clip_yminf = ctx->ctx_clip_min.f.y + floatfr(FB_yorg);
	FB_clip_xmaxf = ctx->ctx_clip_max.f.x + floatfr(FB_xorg);
	FB_clip_ymaxf = ctx->ctx_clip_max.f.y + floatfr(FB_yorg);

loop:
	LEGO_AUTOLOAD_EN(tec);
	FOREVER switch (pptr->b.t) {
	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	case PT_MOVE_B3D:	/* move absolute bin 3D */
	case PT_LINE_B3D:	/* line absolute bin 3D */
	case PT_MOVEREL_B3D:	/* move relative bin 3D */
	case PT_MOVEREL_F3D:	/* move relative flt 3D */
	case PT_LINEREL_F3D:	/* line relative flt 3D */
	case PT_LINEREL_B3D:	/* line relative bin 3D */
	case PT_LINE_F3D:	/* line absolute flt 3D */
	case PT_MOVE_F3D:	/* move absolute flt 3D */
	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
#ifdef	SH_SMALL
	goto bad;
#else
	if (ret3d) return (pptr);
	if (!Set_Context(ctx, CTX_TYPE, CTX_3D)) goto bad;
	if (!(pptr = sh_lg_clip_area_3USM(ctx, pptr, 1)))
	   return (pptr);
	break;
#endif	/* SH_SMALL */

	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	goto genpoly;

	case PT_MOVE_F2D:	/* move absolute flt 2D */
	if (nedges)
	  {
	   LEGO_DRAWCHECK_CLIP(tec, out, clip);
	   nedges = 0;
	  }
	moveptr = pptr;
	PT_ABS_F2D_NC(pptr, tec);
	pptr++;
	break;


	case PT_MOVE_B2D:	/* move absolute bin 2D */
	if (nedges)
	  {
	   LEGO_DRAWCHECK_CLIP(tec, out, clip);
	   nedges = 0;
	  }
	moveptr = pptr;
	PT_ABS_B2D_NC(pptr, tec);
	pptr++;
	break;

	case PT_LINE_F2D:	/* line absolute flt 2D */
	do
	  {
	   if (++nedges < 4)
	      { QUAD_ABS_F2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINE_F2D);
	break;

	case PT_LINE_B2D:	/* line absolute bin 2D */
	do
	  {
	   if (++nedges < 4)
	     { QUAD_ABS_B2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINE_B2D);
	break;

	case PT_MOVEREL_B2D:	/* move relative bin 2D */
	if (nedges)
	  {
	   LEGO_DRAWCHECK_CLIP(tec, out, clip);
	   nedges = 0;
	  }
	moveptr = pptr;
	PT_REL_B2D_NC(pptr, tec);
	pptr++;
	break;

	case PT_MOVEREL_F2D:	/* move relative flt 2D */
	if (nedges)
	  {
	   LEGO_DRAWCHECK_CLIP(tec, out, clip);
	   nedges = 0;
	  }
	moveptr = pptr;
	PT_REL_F2D_NC(pptr, tec);
	pptr++;
	break;

	case PT_LINEREL_F2D:	/* line relative flt 2D */
	do
	  {
	   if (++nedges < 4)
	      { QUAD_REL_F2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINEREL_F2D);
	break;

	case PT_LINEREL_B2D:	/* line relative bin 2D */
	do
	  {
	   if (++nedges < 4)
	     { QUAD_REL_B2D(pptr, tec); }
	   else goto exceed;
	  }
	while ((++pptr)->b.t == PT_LINEREL_B2D);
	break;


	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	Color_Raster(ras, pptr);


	case PATH_CLOSE_SUB:
	case PATH_CLOSE:
	if (nedges)
	  {
	   LEGO_DRAWCHECK_CLIP(tec, out, clip);
	   nedges = 0;
	  }
	pptr++;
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
		"Render(sh_lg_area_3USM): Illegal path item.");
	return (NULL);

	case PATH_END:
	LOAD_FRACT(tec, SCR_data_type(scr));
	ctx->CTX_RASTER_PEN.x = *SCR_trans_x(scr);
	ctx->CTX_RASTER_PEN.y = *SCR_trans_y(scr);
	return (NULL);
       }

/* For the case where there are too many edges or
 * one of the edge needs to be clipped,  or
 * polygons has more than 2 active edges,
 * we change to the pipeline that build up
 * the edge table and finishing up with that polygon before coming
 * back.  We don't read the transformed edges from the FBC but
 * start building the entire edge table from the moveptr.  One of
 * the reason is that FBC only stores integer and is not precise
 * for clipping.
 */
genpoly:
exceed:
clip:	/* an edge is clip intersect or clip hidden "  "    "   "     "     */
       {
	FAST	POLY_EDGE *ep;
	     
	ep = Get_Et(FB_et, ET_CUR);
	FB_pen.x = *SCR_trans_x(scr) + FB_xorg;
	FB_pen.y = *SCR_trans_y(scr) + FB_yorg;
	FBC_ST_RASOFFXY(tec, 0, 0);
	LEGO_AUTOLOAD_DIS(tec);
	if (!(pptr = clip_area_2GSM(ctx, moveptr, ep)))
	   return (pptr);
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	LOAD_FRACT(tec, SCR_data_type(scr));
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, FB_pen.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, FB_pen.y);
	nedges = 0;
	goto loop;
       }

/*
 * TEC overflow handling
 */
out:    if (status & FBC_DRAW_SOFTWARE)
	  {
	   CLEAR_EXCEPTION(tec);
	   goto genpoly;
	  }
/*	if (moveptr->b.t & PT_REL)
	   TecExcRel(ctx, start, moveptr, sh_fb_area_pipe_f2d);
	else TecExcAbs(ctx, moveptr, sh_fb_area_pipe_f2d);
*/	return (NULL);
}

/****
 *
 * clip_area_2GSM(ctx, pptr, ep)
 * Convert polygon in path to edge table. Assume:
 *	Unanalyzed path
 *	2D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	View clipping enabled
 *	CTX_CLOSE_STYLE set to CTX_CLOSE_MOVE
 *	Edge table has been partially initialized
 *
 * notes:
 * 1. Transform coordinates with TEC
 * 2. Build edge table
 * 3. Render polygon from edge table, scan conversion
 *    accelerated by FBC
 * 4. Return to sh_lg_clip_area_2USM pipeline
 *
 * return NULL on error or end of path.
 *       pptr if path rendering is to be continued.
 * Notes:
 *	The tranformed result is in raster coord, and have
 *	to add in the raster offset after the transform.
 * 
 ****/
static
PATH_POINT *
clip_area_2GSM(ctx, pptr, ep)
	CONTEXT	   ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
FAST	POLY_EDGE   *ep;
{
extern PATH_POINT *clip_area_3GSM();

extern	Sgn32	sh_fb_clip_area_f2d();
FAST    FBC_PTR tec;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT	float_pen, tp;
FAST	POINT  *fpen = &float_pen, *p = &tp;
	PATH_POINT *saveptr = pptr;
FAST	float	xorg = floatfr(FB_xorg);
FAST	float	yorg = floatfr(FB_yorg);
	SCREEN	scr = ras->ras_screen;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);

	tec = SCR_FBC(scr);
	clip_func = sh_fb_clip_area_f2d;
	LEGO_AUTOLOAD_DIS(tec);
	LOAD_FLOAT(tec, SCR_data_type(scr));
	fpen->f.t = p->f.t = PT_FLT2D;
	
	pptr--;
	FOREVER switch ((++pptr)->b.t)
       {
	case PT_CURVE_B2H:
	case PT_CURVE_F2H:
	case PT_CURVE_B2D:
	case PT_CURVE_F2D:
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr, 0))) goto bad;
	ep = Get_Et(FB_et, ET_CUR);
	pptr--;
	break;

	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	case PT_MOVE_F3D:
	case PT_MOVE_B3D:
	case PT_LINE_F3D:
	case PT_LINE_B3D:
	case PT_MOVEREL_F3D:
	case PT_MOVEREL_B3D:
	case PT_LINEREL_F3D:
	case PT_LINEREL_B3D:
	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
#ifndef	SH_SMALL
	if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	    return clip_area_3GSM(ctx, pptr, ep);
#endif
	goto bad;

	case PT_MOVE_B2D:		/* move absolute bin 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_ABS_B2D(pptr, fpen, tec, out, tx, ty);
	fpen->f.x += xorg; fpen->f.y += yorg;
	break;

	case PT_MOVE_F2D:		/* move absolute flt 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_ABS_F2D(pptr, fpen, tec, out, tx, ty);
	fpen->f.x += xorg; fpen->f.y += yorg;
	break;

	case PT_MOVEREL_B2D:	/* move relative bin 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_REL_B2D(pptr, fpen, tec, out, tx, ty);
	fpen->f.x += xorg; fpen->f.y += yorg;
	break;

	case PT_MOVEREL_F2D:	/* move relative flt 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_REL_F2D(pptr, fpen, tec, out, tx, ty);
	fpen->f.x += xorg; fpen->f.y += yorg;
	break;


	case PT_LINEREL_F2D:		/* line relative flt 2D */
	XFORM_REL_F2D(pptr, p, tec, out, tx, ty);
	p->f.x += xorg; p->f.y += yorg;
	Point_Edge_Flt(ep, fpen, p);
	break;

	case PT_LINE_F2D:		/* line absolute flt 2D */
	XFORM_ABS_F2D(pptr, p, tec, out, tx, ty);
	p->f.x += xorg; p->f.y += yorg;
	Point_Edge_Flt(ep, fpen, p);
	break;

	case PT_LINEREL_B2D:	/* line relative bin 2D */
	XFORM_REL_B2D(pptr, p, tec, out, tx, ty);
	p->f.x += xorg; p->f.y += yorg;
	Point_Edge_Flt(ep, fpen, p);
	break;

	case PT_LINE_B2D:		/* line absolute bin 2D */
	XFORM_ABS_B2D(pptr, p, tec, out, tx, ty);
	p->f.x += xorg; p->f.y += yorg;
	Point_Edge_Flt(ep, fpen, p);
	break;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	Color_Raster(ras, pptr);
	break;

	case PATH_CLOSE_SUB:
	if (Bound_Et(FB_et)) Close_Bound_Flt(FB_et, ep, fpen);
	break;

	case PATH_CLOSE:
	pptr++;
exit:
  	lg_area_close(ep, ras, fpen, tec);
	FB_pen.x = fracti(fpen->f.x);
	FB_pen.y = fracti(fpen->f.y);
	return (pptr);
/*
 * Curve
 */
	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_area_disp;
	break;
	

	UNSUPPORTED_POINTS
	default:
	Error_Internal(SH_RND_BAD_PATH,
		       "Render(clip_area_2GSM): Illegal path item.");
	return (NULL);

	case PATH_END:
bad:
	if (!Empty_Et(FB_et)) lg_area_close(ep, ras, fpen, tec);
	LOAD_FRACT(tec, SCR_data_type(scr));
	ctx->CTX_RASTER_PEN.x = *tx;
	ctx->CTX_RASTER_PEN.y = *ty;
	return 0;
       }
/*
 * Lego exception handling.
 */
out:
/*	TecExcAbs(ctx, saveptr, sh_fb_area_pipe_f2d); */
	return (NULL);
}


#ifndef SH_SMALL


#define ClosePoly;	\
  start=0;		\
  if (nedges) { LEGO_DRAWCHECK_CLIP(tec, out, clip); nedges = 0; } 

#define SET_R_PEN(ctx, start) {				\
	start = 0;					\
	if(ctx->ctx_clip_dim & CLIP_DIM_H){		\
	   POINT temp;					\
	   temp = ctx->CTX_RASTER_PEN;			\
	   InversePoint_Transform(ctx->ctx_Ncat, &temp);\
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC, temp.b.x);	\
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, temp.b.y);\
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+2, temp.b.z);\
	}else {						\
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x); \
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y); \
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+2, ctx->CTX_RASTER_PEN.z); \
           TEC_DATA_ST(tec, LEGO_MV_RD_LOC+3, fracti(1));\
	} \
}

/****
 *
 * sh_lg_clip_area_3USM(ctx, pptr)
 * Render unanalyzed path as polygons. Assume:
 *	Unanalyzed path
 *	3D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	CTX_AREA_STYLE has CTX_CLOSE_MOVE set
 *	View clipping enabled.
 *
 * Notes:  The transferred point does NOT have raster offset added
 *      to it.  In this routine, we are using the FBC's raster offset
 *      register to convert the point to screen coord.
 *
 * Return NULL on error or if finished by the generic floating
 * pipeline.
 *       
 *
 ****/
PATH_POINT *
sh_lg_clip_area_3USM(ctx, pptr, ret3d)
/*	--needs--		 */
	CONTEXT	   ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
	Unsgn8	   ret3d;	/* 1 = return on 3D, else call area_3USM */
{
/*	--uses--		 */
local   PATH_POINT *clip_area_3GSM();
FAST    FBC_PTR tec;
FAST	Unsgn8	   nedges = 0;
	PATH_POINT *moveptr = 0;
FAST	RASTER	   ras = Get_Context(ctx, CTX_RASTER);
	PATH_POINT *startptr = pptr;
	POINT	   savepen;
FAST	Unsgn8	   start=1;
FAST	SCREEN	scr=ras->ras_screen;
	Sgn32	status;


	tec = SCR_FBC(scr);
	LOAD_FRACT(tec, SCR_data_type(scr));
	SCR_ras_ofs_on(scr) = 1;   /* indicate ras ofs in use */
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);

	if (! (ctx->ctx_clip_dim & CLIP_DIM_H))
	  {
	   FB_clip_xminf = ctx->ctx_clip_min.f.x + floatfr(FB_xorg);
	   FB_clip_yminf = ctx->ctx_clip_min.f.y + floatfr(FB_yorg);
	   FB_clip_zminf = ctx->ctx_clip_min.f.z;
	   FB_clip_xmaxf = ctx->ctx_clip_max.f.x + floatfr(FB_xorg);
	   FB_clip_ymaxf = ctx->ctx_clip_max.f.y + floatfr(FB_yorg);
	   FB_clip_zmaxf = ctx->ctx_clip_max.f.z;
	  }
loop:
	LEGO_AUTOLOAD_EN(tec);
	FOREVER switch (pptr->b.t) {

	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	case PT_CURVE_B2D:
	case PT_CURVE_F2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2H:
	goto genpoly;

	case PT_MOVE_B2D:	/* move absolute bin 3D */
	ClosePoly;
	PT_ABS_B2D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVE_B3D:	/* move absolute bin 2D */
	ClosePoly;
	PT_ABS_B3D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVE_F2D:	/* move absolute flt 2D */
	ClosePoly;
	PT_ABS_F2D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVE_F3D:	/* move absolute flt 3D */
	ClosePoly;
	PT_ABS_F3D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVEREL_B2D:	/* move relative bin 2D */
	if(start) SET_R_PEN(ctx, start)
	else ClosePoly;
	savepen.b.x = TEC_DATA_RD(tec, LEGO_MV_RD_LOC);
	savepen.b.y = TEC_DATA_RD(tec, LEGO_MV_RD_LOC+1);
	PT_REL_B2D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVEREL_B3D:	/* move relative bin 3D */
	if(start) SET_R_PEN(ctx, start)
	else ClosePoly;
	savepen.b.x = TEC_DATA_RD(tec, LEGO_MV_RD_LOC);
	savepen.b.y = TEC_DATA_RD(tec, LEGO_MV_RD_LOC+1);
	savepen.b.z = TEC_DATA_RD(tec, LEGO_MV_RD_LOC+2);
	PT_REL_B3D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVEREL_F2D:	/* move relative flt 2D */
	if(start) SET_R_PEN(ctx, start)
	else ClosePoly;
	savepen.b.x = TEC_DATA_RD(tec, LEGO_MV_RD_LOC);
	savepen.b.y = TEC_DATA_RD(tec, LEGO_MV_RD_LOC+1);
	PT_REL_F2D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_MOVEREL_F3D:	/* move relative flt 3D */
	if(start) SET_R_PEN(ctx, start)
	else ClosePoly;
	savepen.b.x = TEC_DATA_RD(tec, LEGO_MV_RD_LOC);
	savepen.b.y = TEC_DATA_RD(tec, LEGO_MV_RD_LOC+1);
	savepen.b.z = TEC_DATA_RD(tec, LEGO_MV_RD_LOC+2);
	PT_REL_F3D_NC(pptr, tec);
	moveptr = pptr++;
	break;

	case PT_LINE_B2D:	/* line absolute bin 2D */
	do {
	   if (++nedges < 4) { QUAD_ABS_B2D(pptr, tec); }
	   else goto exceed;
	} while ((++pptr)->b.t == PT_LINE_B2D);
	break;

	case PT_LINE_B3D:	/* line absolute bin 2D */
	do {
	   if (++nedges < 4) { QUAD_ABS_B3D(pptr, tec); }
	   else goto exceed;
	} while ((++pptr)->b.t == PT_LINE_B3D);
	break;

	case PT_LINE_F2D:	/* line absolute flt 2D */
	do {
	   if (++nedges < 4) { QUAD_ABS_F2D(pptr, tec); }
	   else goto exceed;
	} while ((++pptr)->b.t == PT_LINE_F2D);
	break;

	case PT_LINE_F3D:	/* line absolute flt 2D */
	do {
	   if (++nedges < 4) { QUAD_ABS_F3D(pptr, tec); }
	   else goto exceed;
	} while ((++pptr)->b.t == PT_LINE_F3D);
	break;

	case PT_LINEREL_B2D:	/* line relative bin 2D */
	if(start) SET_R_PEN(ctx, start)
	do {
	   if (++nedges < 4) { QUAD_REL_B2D(pptr, tec); }
	   else goto exceed;
	  } while ((++pptr)->b.t == PT_LINEREL_B2D);
	break;

	case PT_LINEREL_B3D:	/* line relative bin 2D */
	if(start) SET_R_PEN(ctx, start)
	do {
	   if (++nedges < 4) { QUAD_REL_B3D(pptr, tec); }
	   else goto exceed;
	  } while ((++pptr)->b.t == PT_LINEREL_B3D);
	break;

	case PT_LINEREL_F2D:	/* line relative flt 2D */
	if(start) SET_R_PEN(ctx, start)
	do {
	   if (++nedges < 4) { QUAD_REL_F2D(pptr, tec); }
	   else goto exceed;
	} while ((++pptr)->b.t == PT_LINEREL_F2D);
	break;

	case PT_LINEREL_F3D:	/* line relative flt 2D */
	if(start) SET_R_PEN(ctx, start)
	do {
	   if (++nedges < 4) { QUAD_REL_F3D(pptr, tec); }
	   else goto exceed;
	} while ((++pptr)->b.t == PT_LINEREL_F3D);
	break;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	Color_Raster(ras, pptr);

	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
	pptr++;
	break;

	case PATH_CLOSE_SUB:
	case PATH_CLOSE:
	ClosePoly;
	pptr++;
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
		"Render(sh_lg_clip_area_3USM): Illegal path item.");
	return (NULL);

	case PATH_END:
	if (nedges) LEGO_DRAWCHECK_CLIP(tec, out, clip);
	ctx->CTX_RASTER_PEN.x = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC);
	ctx->CTX_RASTER_PEN.y = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC+1);
	ctx->CTX_RASTER_PEN.z = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC+2);
	return (NULL);
       }

/* For the case where there are too many edges or
 * one of the edge needs to be clipped,  or
 * more than 2 active edges in the polygon, 
 * we change to the pipeline that build up
 * the edge table and finishing up with that polygon before coming
 * back.  We don't read the transformed edges from the FBC but
 * start building the entire edge table from the moveptr.  One of
 * the reason is that FBC only stores integer and is not precise
 * for clipping.
 */
genpoly:
exceed:
clip:	/* an edge is clip intersect or clip hidden "  "    "   "     "     */
       {
	FAST	POLY_EDGE *ep;
	     
	Clear_Et(FB_et);
	ep = Get_Et(FB_et, ET_CUR);
	FBC_ST_RASOFFXY(tec, 0, 0);
	LEGO_AUTOLOAD_DIS(tec);
	if (moveptr->b.t & PT_REL){
	    TEC_DATA_ST(tec, LEGO_MV_RD_LOC, savepen.b.x);
	    TEC_DATA_ST(tec, LEGO_MV_RD_LOC, savepen.b.y);
	    TEC_DATA_ST(tec, LEGO_MV_RD_LOC, savepen.b.z);
	}
	if (!(pptr = clip_area_3GSM(ctx, moveptr, ep)))
	   return (pptr);
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	LOAD_FRACT(tec, SCR_data_type(scr));
	nedges = 0;
	goto loop;
       }

/*
 * TEC overflow handling
 */
out:    if (status & FBC_DRAW_SOFTWARE)
	  {
	   CLEAR_EXCEPTION(tec);
	   goto genpoly;
	  }
	if (moveptr->b.t & PT_REL)
	   TecExcRel(ctx, startptr, moveptr, sh_fb_clip_area_pipe_f3d);
	else TecExcAbs(ctx, moveptr, sh_fb_clip_area_pipe_f3d);
	return (NULL);
}

static
PATH_POINT *
clip_area_3GSM(ctx, pptr, ep)
	CONTEXT	   ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
FAST	POLY_EDGE   *ep;
{
extern	Sgn32	sh_fb_clip_area_f3d(), sh_fb_clip_area_f3h();

FAST    FBC_PTR tec;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	SCREEN	scr = ras->ras_screen;
	POINT	float_pen, tp;
FAST	POINT  	*fpen = &float_pen, *p = &tp;
	PATH_POINT *saveptr = pptr;
FAST	Unsgn8	flag3h;
FAST	float	xorg = floatfr(FB_xorg);
FAST	float	yorg = floatfr(FB_yorg);
	COLOR	*last_col, *cur_col;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);
FAST	Unsgn32 *tz = SCR_trans_z(scr);
FAST	Unsgn32 *tw = SCR_trans_w(scr);

	tec = SCR_FBC(scr);
	LEGO_AUTOLOAD_DIS(tec);
	LOAD_FLOAT(tec, SCR_data_type(scr));
	if (ctx->ctx_clip_dim & CLIP_DIM_H)
	  {
	   flag3h=1;
	   fpen->f.t = p->f.t = PT_FLT3H;
	   ASSIGN_TRANS_PT(scr, tec, LEGO_MV_RD_LOC);
	   clip_func = sh_fb_clip_area_f3h;
	  }else
	  {
	   flag3h=0;
	   fpen->f.t = p->f.t = PT_FLT3D;
	   clip_func = sh_fb_clip_area_f3d;
	  }
	--pptr;
	FOREVER switch ((++pptr)->b.t)
       {
	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr, 0))) goto exit1;
	ep = Get_Et(FB_et, ET_CUR);
	LOAD_FLOAT(tec, SCR_data_type(scr));
	--pptr;
	break;

	case PT_MOVE_B2D:		/* move absolute bin 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_ABS_B2D(pptr, fpen, tec, out, tx, ty);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	break;

	case PT_MOVE_B3D:		/* move absolute bin 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_ABS_B3D(pptr, fpen, tec, out, tx, ty, tz);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	else { fpen->b.w = *tw; }
	break;

	case PT_MOVE_F2D:		/* move absolute flt 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_ABS_F2D(pptr, fpen, tec, out, tx, ty);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	break;

	case PT_MOVE_F3D:		/* move absolute flt 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_ABS_F3D(pptr, fpen, tec, out, tx, ty, tz);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	else { fpen->b.w = *tw; }
	break;

	case PT_MOVEREL_B2D:	/* move relative bin 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_REL_B2D(pptr, fpen, tec, out, tx, ty);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	break;

	case PT_MOVEREL_B3D:	/* move relative bin 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_REL_B3D(pptr, fpen, tec, out, tx, ty, tz);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	else { fpen->b.w = *tw; }
	break;

	case PT_MOVEREL_F2D:	/* move relative flt 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_REL_F2D(pptr, fpen, tec, out, tx, ty);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	break;

	case PT_MOVEREL_F3D:	/* move relative flt 2D */
	if (!Empty_Et(FB_et)) goto exit;
	XFORM_REL_F3D(pptr, fpen, tec, out, tx, ty, tz);
	if (!flag3h) { fpen->f.x += xorg; fpen->f.y += yorg; }
	else { fpen->b.w = *tw; }
	break;

	case PT_LINE_B2D:		/* line absolute bin 2D */
	XFORM_ABS_B2D(pptr, p, tec, out, tx, ty);
edge:
	if (flag3h)
	  {
	   p->b.w = *tw;
	   Point_Edge_Flt_3H(ep, fpen, p, last_col, cur_col);
	  }
	 else
	  {
	   p->f.x += xorg; p->f.y += yorg;
	   Point_Edge_Flt_3D(ep, fpen, p, last_col, cur_col);
	  }
	break;

	case PT_LINE_B3D:		/* line absolute bin 2D */
	XFORM_ABS_B3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case PT_LINE_F2D:		/* line absolute flt 2D */
	XFORM_ABS_F2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINE_F3D:		/* line absolute flt 2D */
	XFORM_ABS_F3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case PT_LINEREL_B2D:	/* line relative bin 2D */
	XFORM_REL_B2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINEREL_B3D:	/* line relative bin 2D */
	XFORM_REL_B3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	XFORM_REL_F2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINEREL_F3D:		/* line relative flt 2D */
	XFORM_REL_F3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	Color_Raster(ras, pptr);

	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
	break;

	case PATH_CLOSE_SUB:
	if (Bound_Et(FB_et)) {
	   if (flag3h)
	      Close_Bound_Flt_3H(FB_et, ep, fpen)
	   else
	      Close_Bound_Flt_3D(FB_et, ep, fpen)
	}
	break;

	case PATH_CLOSE:
	pptr++;
exit:
	lg_area_close(ep, ras, fpen, tec);
	return pptr;
/*
 * Curve
 */
	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_area_disp;
	break;

	UNSUPPORTED_POINTS
	default:
	Error_Internal(SH_RND_BAD_PATH,
		       "Render(clip_area_3GSM): Illegal path item.");
	return (NULL);

	case PATH_END:
	if (!Empty_Et(FB_et)) lg_area_close(ep, ras, fpen, tec);
exit1:
	LOAD_FRACT(tec, SCR_data_type(scr));
	ctx->CTX_RASTER_PEN.x = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC);
	ctx->CTX_RASTER_PEN.y = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC+1);
	ctx->CTX_RASTER_PEN.z = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC+2);
        return 0;

	}
/*
 * Lego exception handling.
 */
out:
	TecExcAbs(ctx, saveptr, sh_fb_clip_area_pipe_f3d);
	return (NULL);
}


/****
 *
 * sh_lg_clip_area_3GS(ctx, pptr)
 * Convert path to edge table. Assume:
 *	Unanalyzed path
 *	3D transform
 *	CTX_SHADE == CTX_SHADE_SOLID
 *	View clipping enabled
 *	All CTX_CLOSE_STYLE values supported
 *
 * notes:
 * 1. Transform coordinates with TEC, the transformed result will have
 *    raster offset added to it.
 * 2. Build edge table
 * 3. Render polygon from edge table, scan conversion
 *    accelerated by FBC
 *
 * Return NULL on error or if finished by the generic pipeline.
 *
 ****/
PATH_POINT *
sh_lg_clip_area_3GS(ctx, pptr, ret2d)
/*	--needs--		 */
	CONTEXT	   ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
	Sgn32	   ret2d;
{
/*	--calls--			 */
extern	Sgn32	sh_fb_clip_area_f3d(), sh_fb_clip_area_f3h();

/*	--uses--			 */
FAST    FBC_PTR tec;
FAST	POLY_EDGE *ep;
FAST	Unsgn8	close_move;
	RASTER 	ras = Get_Context(ctx, CTX_RASTER);
	POINT	float_pen, tp;
FAST	POINT   *fpen = &float_pen, *p=&tp;
FAST	Unsgn8	flag3h = 0;
	COLOR	*last_col, *cur_col;
	SCREEN	scr = ras->ras_screen;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);
FAST	Unsgn32 *tz = SCR_trans_z(scr);
FAST	Unsgn32 *tw = SCR_trans_w(scr);

	tec = SCR_FBC(scr);
	LEGO_AUTOLOAD_DIS(tec);
	LOAD_FRACT(tec, SCR_data_type(scr));
	AddRasOfs(ras);
	if (ctx->ctx_clip_dim & CLIP_DIM_H)
	  {
	   POINT temp = ctx->CTX_RASTER_PEN;

	   InversePoint_Transform(ctx->ctx_Ncat, &temp);
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC, temp.b.x);
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, temp.b.y);
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+2, temp.b.z);
	   flag3h = 1;
	   p->f.t = PT_FLT3H;
	   ASSIGN_TRANS_PT(scr, tec, LEGO_MV_RD_LOC);
	   clip_func = sh_fb_clip_area_f3h;
	   LOAD_FLOAT(tec, SCR_data_type(scr));
	   fpen->b.x = *tx;
	   fpen->b.y = *ty;
	   fpen->b.z = *tz;
	   fpen->f.w = 1.0;
	  }
	else
	  {
	   p->f.t = PT_FLT3D;
	   clip_func = sh_fb_clip_area_f3d;
	   FB_clip_xminf = ctx->ctx_clip_min.f.x + floatfr(FB_xorg);
	   FB_clip_yminf = ctx->ctx_clip_min.f.y + floatfr(FB_yorg);
	   FB_clip_zminf = ctx->ctx_clip_min.f.z;
	   FB_clip_xmaxf = ctx->ctx_clip_max.f.x + floatfr(FB_xorg);
	   FB_clip_ymaxf = ctx->ctx_clip_max.f.y + floatfr(FB_yorg);
	   FB_clip_zmaxf = ctx->ctx_clip_max.f.z;
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	   TEC_DATA_ST(tec, LEGO_MV_RD_LOC+2, ctx->CTX_RASTER_PEN.z);
           TEC_DATA_ST(tec, LEGO_MV_RD_LOC+3, fracti(1));
	   Point_F3D(fpen,
		floatfr(ctx->CTX_RASTER_PEN.x + FB_xorg),
		floatfr(ctx->CTX_RASTER_PEN.y + FB_yorg),
		floatfr(ctx->CTX_RASTER_PEN.z));
	   LOAD_FLOAT(tec, SCR_data_type(scr));
	  }
	ep = Get_Et(FB_et, ET_CUR);
	close_move = FB_area_style & CTX_CLOSE_MOVE;
	--pptr;
	FOREVER switch ((++pptr)->b.t)
       {
	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	case PT_CURVE_B2D:
	case PT_CURVE_F2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2H:
	if (!(pptr = (*FB_curve_pipe)(ctx, pptr, 0))) goto bad;
	ep = Get_Et(FB_et, ET_CUR);
	LOAD_FLOAT(tec, SCR_data_type(scr));
	pptr--;
	break;

	case PT_MOVE_B2D:		/* move absolute bin 2D */
	XFORM_ABS_B2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVE_B3D:
	XFORM_ABS_B3D(pptr, p, tec, out, tx, ty, tz);
	goto bound;

	case PT_MOVE_F2D:		/* move absolute flt 2D */
	XFORM_ABS_F2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVE_F3D:		/* move absolute flt 2D */
	XFORM_ABS_F3D(pptr, p, tec, out, tx, ty, tz);
	goto bound;

	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	XFORM_REL_B2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVEREL_B3D:		/* move relative bin 2D */
	XFORM_REL_B3D(pptr, p, tec, out, tx, ty, tz);
	goto bound;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	XFORM_REL_F2D(pptr, p, tec, out, tx, ty);
	goto bound;

	case PT_MOVEREL_F3D:		/* move relative flt 2D */
	XFORM_REL_F3D(pptr, p, tec, out, tx, ty, tz);
/*
 * If AREA_STYLE set to CLOSE_MOVE, close the current polygon before
 * starting a new bound. (Polygons cannot have holes in this mode).
 */
bound:
#ifndef NO_CLOSE_MOVE
	if (close_move) ep = lg_area_close(ep, ras, fpen, tec);
#endif
	if (flag3h)
	  {
	   Close_Bound_Flt_3H(FB_et, ep, fpen);
	   fpen->b.w = p->b.w = *tw;
	  }
	  else
	   Close_Bound_Flt_3D(FB_et, ep, fpen);
	fpen->f.x = p->f.x;
	fpen->f.y = p->f.y;
	fpen->f.z = p->f.z;
	break;

	case PT_LINE_F2D:		/* line relative flt 2D */
	XFORM_ABS_F2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINE_F3D:		/* line relative flt 2D */
	XFORM_ABS_F3D(pptr, p, tec, out, tx, ty, tz);
edge:
	if (flag3h)
	  {
	   p->b.w = *tw;
	   Point_Edge_Flt_3H(ep, fpen, p, last_col, cur_col);	/* vdc <-- p */
	  }else
	  {
	   Point_Edge_Flt_3D(ep, fpen, p, last_col, cur_col);	/* vdc <-- p */
	  }
	break;

	case PT_LINE_B2D:		/* line relative flt 2D */
	XFORM_ABS_B2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINE_B3D:		/* line relative flt 2D */
	XFORM_ABS_B3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	XFORM_REL_B2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINEREL_B3D:		/* line relative bin 2D */
	XFORM_REL_B3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case PT_LINEREL_F2D:		/* line relative bin 2D */
	XFORM_REL_F2D(pptr, p, tec, out, tx, ty);
	goto edge;

	case PT_LINEREL_F3D:		/* line relative bin 2D */
	XFORM_REL_F3D(pptr, p, tec, out, tx, ty, tz);
	goto edge;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	Color_Raster(ras, pptr);
	ctx->CTX_COLOR = *((COLOR *) pptr);

	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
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
	break;

	case PATH_CLOSE_SUB:
	if (flag3h)
	   Close_Bound_Update_Flt_3D(FB_et, ep, fpen)
	else
	   Close_Bound_Update_Flt_3H(FB_et, ep, fpen)
	break;

	case PATH_CLOSE:
	if (!Empty_Et(FB_et)) ep = lg_area_close(ep, ras, fpen, tec);
	break;

	UNSUPPORTED_POINTS
	default:
bad:	SubRasOfs(ras);                         /* restore raster offset */
err:	Error_Internal(SH_RND_BAD_PATH,
		"Render(sh_lg_clip_area_2GS): Illegal path item.");
	return (NULL);

	case PATH_END:
	if (!Empty_Et(FB_et)) ep = lg_area_close(ep, ras, fpen, tec);
	SubRasOfs(ras);                         /* restore raster offset */
	LOAD_FRACT(tec, SCR_data_type(scr));
	ctx->CTX_RASTER_PEN.x = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC)
				- FB_xorg;
	ctx->CTX_RASTER_PEN.y = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC+1)
				- FB_yorg;
	ctx->CTX_RASTER_PEN.z = TEC_DATA_RD(tec, LEGO_MV_V_RD_LOC+2);
	return (NULL);
       }

/*
 * LEGO exception handling.
 */
out:	
	SubRasOfs(ras);                         /* restore raster offset */
/*	TecExcAbs(ctx, pptr, sh_fb_area_pipe_f2d); */
	return (NULL);
}

#endif /* SH_SMALL */

#endif /* NO_VIEW_CLIP */
