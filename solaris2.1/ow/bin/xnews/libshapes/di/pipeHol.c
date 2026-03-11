#ident "@(#)pipeHol.c	23.7 91/07/07 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@   @@@@   @@@@@  @   @   @@@   @
 *	@   @    @    @   @  @      @   @  @   @  @
 *	@@@@     @    @@@@   @@@@   @@@@@  @   @  @
 *	@        @    @      @      @   @  @   @  @
 *	@       @@@   @      @@@@@  @   @   @@@   @@@@@
 *
 * 	Hollow Pipeline Path Render Functions
 * 
 ****/
#include <math.h>
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_PATH.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/fb_trans.h"
#include "di/pt_uns.h"

extern	PATH_POINT *sh_fb_curve_disp();

#ifdef NEWSHAPE
#undef fractf
#define fractf(x) (x)
#endif /* NEWSHAPE */

#define	CloseOnMove

/****
 *
 * FB_hol_move = coordinates of last move or starting pen position if no move
 *
 * FB_hol_close has following bits:
 *	HOL_ON           hollow pipeline selected
 * 	HOL_MV           A Move operation has been encountered 
 *
 * Rendering actions based on FB_hol_close:
 *
 * Oper   hol_close		 Action
 * --------------------------------------
 * Move	 HOL_ON		          set HOL_MV (Move encountered)
 * Move  HOL_ON | HOL_MV          no action
 * Close HOL_ON | *		  clear HOL_MV, Draw to FB_hol_move
 *
 ****/

/****
 *
 * sh_fb_hol_pipe_tr_b2d(ctx, pptr)
 * Render path as vectors: 2D fract, translate only
 *
 ****/
PATH_POINT *
sh_fb_hol_pipe_b2d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */

/*    --uses--			 */
FAST	fract	xorg, yorg;
	/*
	* FB_xorg and FB_yorg xorg and yorg  are integers for 
	* NeWSPlate #NEWSHAPE
	*/
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT_2H  p;

	xorg = FB_xorg;
	yorg = FB_yorg;

        Point_2D(&p, 0, 0); 
	fract_overflows = 0;			/* clear overflow flag */
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
#ifndef NEWSHAPE
           case PT_MOVE_B2D:			/* move absolute bin 2D */
	   p.x = pptr->b.x + xorg;
	   p.y = pptr->b.y + yorg;
	   goto moveabs;

	   case PT_MOVEREL_B2D:			/* move relative bin 2D */
	   p.x = pptr->b.x;
	   p.y = pptr->b.y;
	   goto moverel;

	   case PT_LINE_B2D:			/* line absolute bin 2D */
	   p.x = pptr->b.x + xorg;
	   p.y = pptr->b.y + yorg;
	   goto line;

	   case PT_LINEREL_B2D:			/* line relative bin 2D */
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

	      case ERR:				/* error */
	      return ((PATH_POINT *) NULL);

	      default:				/* render curve */
	      RenderCurve(ras, start_curve);
	      pptr = tmp - 1;
	     }
	  }
	   break;

           case PT_MOVE_F2D:			/* move absolute flt 2D */
	   p.x = fractf(pptr->f.x) + xorg;
	   p.y = fractf(pptr->f.y) + yorg;
moveabs:
	   CloseOnMove;
	   FB_pen.x = p.x;
	   FB_pen.y = p.y;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_MOVEREL_F2D:			/* move relative flt 2D */
	   p.x = fractf(pptr->f.x);
	   p.y = fractf(pptr->f.y);
moverel:
	   CloseOnMove;
           FB_pen.x += p.x;
           FB_pen.y += p.y;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_LINE_F2D:			/* line absolute flt 2D */
	   p.x = fractf(pptr->f.x) + xorg;
	   p.y = fractf(pptr->f.y) + yorg;
line:      RenderLine(ras, &p);
	   FB_pen.x = p.x;
	   FB_pen.y = p.y;
	   break;

	   case PT_LINEREL_F2D:			/* line relative flt 2D */
	   p.x = fractf(pptr->f.x) + FB_pen.x;
	   p.y = fractf(pptr->f.y) + FB_pen.y;
	   goto line;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   if ((FB_curve_form != ctx->ctx_curve_form) ||
	       (FB_curve_order != ctx->ctx_curve_order))
	      FB_curve_pipe = sh_fb_curve_disp;
	   break;

	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	   RenderLine(ras, &FB_hol_move);	/* draw closing line */
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
		"Render(sh_fb_hol_pipe_tr_b2d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	   return ((PATH_POINT *) NULL);
	  }
}
