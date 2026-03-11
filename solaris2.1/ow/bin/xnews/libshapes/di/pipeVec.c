#ident "@(#)pipeVec.c	23.6 91/07/07 LIBSHAPES_DI SMI"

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
 *	  @@@@    @@@   @@@@   @@@@@  @   @  @@@@@   @@@
 *	  @   @    @    @   @  @      @   @  @      @    
 *	  @@@@     @    @@@@   @@@@   @   @  @@@@   @    
 *	  @        @    @      @       @ @   @      @    
 *	  @       @@@   @      @@@@@    @    @@@@@   @@@
 *
 *	Vector Pipeline Path Render Functions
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
#include "di/path.h"
#include "di/fb_trans.h"
#include "di/pt_uns.h"

#ifdef NEWSHAPE
#undef fractf
#define fractf(x) (x)
#endif
extern	PATH_POINT	*sh_fb_curve_disp();

#define	ParseCurve(pen) \
	(*FB_curve_pipe)(pptr, NULL, pen, FB_xorg, FB_yorg)

/****
 *
 * sh_fb_vec_pipe_tr_b2d(ctx, pptr)
 * Convert path to edge table with viewport mapping.
 * We try to use fract coordinates, but will convert to float if necessary.
 * The combined transform and viewport mapping is assumed to have only
 * translation components.
 *
 ****/
PATH_POINT *
sh_fb_vec_pipe_b2d(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
local	PATH_POINT *sh_fb_vec_pipe_f2d();

FAST    RND_FUNC lseg2d = FB_rnd_line;
FAST	fract	xorg, yorg;
	/*
	* FB_xorg and FB_yorg xorg and yorg  are integers for 
	* NeWSPlate #NEWSHAPE
	*/
    	RASTER ras = Get_Context(ctx, CTX_RASTER);
	POINT_2D p;

	xorg = FB_xorg;
	yorg = FB_yorg;

        Point_2D(&p, 0, 0);
	--pptr;
	FOREVER
	   switch ((++pptr)->b.t)
	     {
#ifndef NEWSHAPE
              case PT_MOVE_B2D:                 /* move absolute bin 2D */
	      FB_pen.x = pptr->b.x + xorg;
	      FB_pen.y = pptr->b.y + yorg;
	      break;

	      case PT_MOVEREL_B2D:		/* move relative bin 2D */
	      FB_pen.x += pptr->b.x;
	      FB_pen.y += pptr->b.y;
	      break;

	      case PT_LINE_B2D:			/* line absolute bin 2D */
	      p.x = pptr->b.x + xorg;
	      p.y = pptr->b.y + yorg;
	      goto line;

	      case PT_LINEREL_B2D:		/* line relative bin 2D */
	      p.x = pptr->b.x + FB_pen.x;
	      p.y = pptr->b.y + FB_pen.y;
	      goto line;

	      case PT_CURVE_B2D:
	      case PT_CURVE_B2H:
#endif /* NEWSHAPE */
	      case PT_CURVE_F2D:
	      case PT_CURVE_F2H:
	     {
	      POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	      PATH_POINT *tmp;

	      tmp = (*FB_curve_pipe)(pptr, NULL, &FB_pen, xorg, yorg);
	      switch ((int) tmp)
		{
		 case NULL:			/* 3D found */
	         goto bad;

		 case ERR:			/* error */
	         return ((PATH_POINT *) NULL);

		 default:			/* render curve */
	         RenderCurve(ras, start_curve);
		 pptr = tmp - 1;
		}
	     }
	      break;

              case PT_MOVE_F2D:                 /* move absolute flt 2D */
	      FB_pen.x = fractf(pptr->f.x) + xorg;
	      FB_pen.y = fractf(pptr->f.y) + yorg;
	      break;


	      case PT_MOVEREL_F2D:		/* move relative flt 2D */
	      FB_pen.x += fractf(pptr->f.x);
	      FB_pen.y += fractf(pptr->f.y);
	      break;


	      case PT_LINE_F2D:			/* line absolute flt 2D */
	      p.x = fractf(pptr->f.x) + xorg;
	      p.y = fractf(pptr->f.y) + yorg;
line:	      (*lseg2d)(ras, &p);
	      FB_pen.x = p.x;
	      FB_pen.y = p.y;
	      break;

	      case PT_LINEREL_F2D:		/* line relative flt 2D */
	      p.x = fractf(pptr->f.x) + FB_pen.x;
	      p.y = fractf(pptr->f.y) + FB_pen.y;
	      goto line;


	      case COL_INDEX:
	      case COL_RGB:
	      case COL_HSV:
	      *Get_Context(ctx, CTX_COLOR) = *((COLOR *) pptr);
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
	      case PATH_CLOSE_SUB:
	      break;

	      UNSUPPORTED_POINTS
	      default:
bad:	      Error_Internal(SH_RND_BAD_PATH,
			"Render(sh_fb_vec_pipe_tr_b2d): Illegal path item.");

	      case PATH_END: return ((PATH_POINT *) NULL);
	     }
}
