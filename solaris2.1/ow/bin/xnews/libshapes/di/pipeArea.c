#ident "@(#)pipeArea.c	23.8 91/07/07 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@   @@@@   @@@@@   @@@   @@@@   @@@@@   @@@
 *	@   @    @    @   @  @      @   @  @   @  @      @   @
 *	@@@@     @    @@@@   @@@@   @@@@@  @@@@   @@@@   @@@@@
 *	@        @    @      @      @   @  @  @   @      @   @
 *	@       @@@   @      @@@@@  @   @  @   @  @@@@@  @   @
 *
 *	Area Pipeline Path Render Functions
 *
 ****/
#include <math.h>
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "di/fb_render.h"
#include "di/sh_ET.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/fb_trans.h"
#include "di/pt_uns.h"

typedef	SHAPE	(*SHAPE_FUNC)();
extern	PATH_POINT *sh_fb_curve_disp();

#ifdef NEWSHAPE
#undef fractf
#define fractf(x) (x)
#endif /* NEWSHAPE */

static Sgn32 rop_table[] = { 
1, 0, 0, 0,		/* 1: rop indep. of dest data */
0, 0, 0, 0,		/* 0: rop not indep of dest data */
0, 0, 1, 0,
1, 0, 0, 1
};

/****
 *
 * Area_Close(etab, new, ras)
 * Close current area.
 * If the last vertex is not the same as the first vertex of the
 * current bound, we add another edge to close the polygon.
 *
 ****/
#define	Area_Close(etab, new, ras) if (!Empty_Et(etab)) {	\
	FAST int nedges;					\
	Close_Pgon(etab, new, &FB_pen);				\
	nedges = Get_Et(etab, ET_NEDGES) - 3;			\
	if ((nedges < 0)||(nedges > 3)) nedges = 3;		\
	End_Et(etab);						\
	(((SHAPE_FUNC *) FB_rnd_pgon)[nedges])			\
		(ras, Get_Et(etab, ET_START));			\
	}


#define	CloseOnMove(etab, ep) Close_Bound(etab, ep, &(FB_pen))

#define	ParseCurve(pen) \
	(*FB_curve_pipe)(pptr, NULL, pen, FB_xorg, FB_yorg)

/****
 *
 * sh_fb_area_pipe_tr_b2d(ctx, pptr)
 * Convert path to edge table with viewport mapping.
 * Raster coordinates assumed, floats are converted to fract.
 *
 ****/
PATH_POINT *

sh_fb_area_pipe_b2d(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --uses--			 */
FAST	POLY_EDGE *ep;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT_2D   p;
FAST	fract	xorg, yorg;
static  Sgn32   closecode;
	/*
	* FB_xorg and FB_yorg xorg and yorg  are integers for 
	* NeWSPlate #NEWSHAPE
	*/
	xorg = FB_xorg;
	yorg = FB_yorg;

	ep = Get_Et(FB_et, ET_CUR);
	closecode = rop_table[Get_Context(ctx,CTX_ROP)];
#ifndef NEWSHAPE
        p.t = PT_BIN2D;
	ep->xstart.i = FB_pen.x;
	ep->ystart.i = FB_pen.y;
#else
        p.t = PT_FLT2D;
	ep->xstart.f = FB_pen.x;
	ep->ystart.f = FB_pen.y;
#endif
	--pptr;
	FOREVER switch ((++pptr)->b.t)
       {
#ifndef NEWSHAPE
        case PT_MOVE_B2D:                 /* move absolute bin 2D */
	p.x = pptr->b.x + xorg;
	p.y = pptr->b.y + yorg;
        goto bound;

	case PT_MOVEREL_B2D:		/* move relative bin 2D */
        p.x = pptr->b.x;
        p.y = pptr->b.y;
	goto bound_rel;

	case PT_LINE_B2D:		/* line absolute bin 2D */
	p.x = pptr->b.x + xorg;
	p.y = pptr->b.y + yorg;
	goto edge;

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	p.x = pptr->b.x + FB_pen.x;
	p.y = pptr->b.y + FB_pen.y;
	goto edge;

	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
#endif /* NEWSHAPE */
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
       {
	POLY_EDGE *start_curve = Get_Et(FB_et, ET_CUR);
	PATH_POINT *tmp;

	tmp = ParseCurve(&FB_pen);
	switch ((int) tmp)
	  {
	   case NULL:
	   goto bad;

	   case ERR:
	   return ((PATH_POINT *) NULL);

	   default:
	   pptr = tmp - 1;
	   ep = Get_Et(FB_et, ET_CUR);
	  }
	  }
	break;
	
	case PT_MOVE_F2D:		/* move absolute flt 2D */
	p.x = fractf(pptr->f.x) + xorg;
	p.y = fractf(pptr->f.y) + yorg;

/*
 * If AREA_STYLE set to CLOSE_MOVE, close the current polygon before
 * starting a new bound. (Polygons cannot have holes in this mode).
 */
bound:
	CloseOnMove(FB_et, ep);
	FB_pen.x = p.x;
	FB_pen.y = p.y;
	break;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
        p.x = fractf(pptr->f.x);
        p.y = fractf(pptr->f.y);
bound_rel:
	CloseOnMove(FB_et, ep);
	FB_pen.x += p.x;
	FB_pen.y += p.y;
	break;
	
	case PT_LINE_F2D:		/* line absolute bin 2D */
	p.x = fractf(pptr->f.x) + xorg;
	p.y = fractf(pptr->f.y) + yorg;
edge:
	Point_Edge(ep, &(FB_pen), &p);
	break;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	p.x = fractf(pptr->f.x) + FB_pen.x;
	p.y = fractf(pptr->f.y) + FB_pen.y;
	goto edge;


	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	if (!closecode) {
	Area_Close(FB_et,ep,ras);
	ep = Get_Et(FB_et,ET_CUR);
	}
	ctx->CTX_COLOR = *((COLOR *) pptr);
	Color_Raster(ras, pptr);
	break;

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((ctx->ctx_curve_form != FB_curve_form) ||
	    (ctx->ctx_curve_order != FB_curve_order))
	   FB_curve_pipe = sh_fb_curve_disp;
	break;

	case PATH_CLOSE:
	Area_Close(FB_et, ep, ras);
	ep = Get_Et(FB_et, ET_CUR);
	break;

	case PATH_CLOSE_SUB:
	Close_Bound_Update(FB_et, ep, &(FB_pen));
	break;

	UNSUPPORTED_POINTS
	default:
bad:	Error_Internal(SH_RND_BAD_PATH,
		"Render(sh_fb_area_pipe_tr_b2d): Illegal path item.");

	case PATH_END:
	Area_Close(FB_et, ep, ras);
	return ((PATH_POINT *) NULL);
       }
}
