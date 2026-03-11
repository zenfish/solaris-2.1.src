#ifndef lint 
static char sccsid[] = "@(#)cg5PiHol.c	1.4 12/6/89	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif 
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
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
#include "gpx_misc.h"
extern	GPX	cg5_context;

#ifdef	NO_CLOSE_MOVE
#define	CloseOnMove

#else	/* NO_CLOSE_MOVE */
#define	CloseOnMove \
	   if (FB_hol_close == (HOL_CM | HOL_MV | HOL_ON))	\
	{							\
	      GPX_LINE_I2D(cg5_context)				\
	      GPX_LINE_MOVE_I2D(cg5_context,lfloorfr(FB_pen.x),lfloorfr(FB_pen.y))	\
	      GPX_LINE_DRAW_I2D(cg5_context,lfloorfr(FB_hol_move.x),lfloorfr(FB_hol_move.y))	\
	      GPX_LINE_END(cg5_context)				\
	}							\
	   FB_hol_close |= HOL_MV
#endif

#ifdef	NO_RTM
#define	HolPipe(routine, pen) \
	routine(pptr, NULL, pen, FB_xorg, FB_yorg)

#else	/* NO_RTM */
#define	HolPipe(routine, pen) \
	routine(pptr, ctx->ctx_trans_render, pen, FB_xorg, FB_yorg)

#endif	/* NO_RTM */

/****
 *
 * FB_hol_move = coordinates of last move or starting pen position if no move
 *
 * FB_hol_close has following bits:
 *	HOL_ON           hollow pipeline selected
 * 	HOL_MV           A Move operation has been encountered 
 *	HOL_CM           CTX_CLOSE_MOVE is set in the context
 *
 * Rendering actions based on FB_hol_close:
 *
 * Oper   hol_close		 Action
 * --------------------------------------
 * Move	 HOL_ON		          set HOL_MV (Move encountered)
 * Move  HOL_ON | HOL_MV          no action
 * Move	 HOL_ON | HOL_CM 	  set HOL_MV (Move encountered)
 * Move  HOL_ON | HOL_CM | HOL_MV Draw to FB_hol_move
 * Close HOL_ON | *		  clear HOL_MV, Draw to FB_hol_move
 *
 ****/

/****
 *
 * cg5_hol_pipe_tr_b2d(ctx, pptr)
 * Render path as vectors: 2D fract, translate only
 *
 ****/
PATH_POINT *
cg5_hol_pipe_tr_b2d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
local	PATH_POINT *cg5_hol_pipe_sc_f2d();		/* render 2D float path */
local	PATH_POINT *sh_cg5_hol_pipe_f3d();

/*    --uses--			 */
FAST	fract	xorg, yorg;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT_B3D p;

#ifndef NO_RTM 
FAST	MTX_BIN *matrix = (MTX_BIN *) Get_Transform(ctx->ctx_trans_render,trans_mtx_bin);

	xorg = (*matrix)[3][0] + FB_xorg;
	yorg = (*matrix)[3][1] + FB_yorg;

#else 
	xorg = FB_xorg;
	yorg = FB_yorg;
#endif  /* NO_RTM */

	p.t = PT_BIN2D;
	p.z = 0;
	fract_overflows = 0;			/* clear overflow flag */
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	  {
	   POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   tmp = (*FB_curve_pipe)(pptr, NULL, &FB_pen, xorg,yorg);
	   switch ((int) tmp)
	     {
	      case NULL:			/* 3D found */
#ifndef	SH_SMALL
	      if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	         return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	      goto bad;

	      case ERR:				/* error */
	      return ((PATH_POINT *) NULL);

	      default:				/* render curve */
	      sh_fb_render_curve_2d(ras, start_curve );
	      pptr = tmp - 1;
	     }
	  }
	   break;

	   case PT_MOVE_B3D:
	   case PT_MOVEREL_B3D:
	   case PT_LINE_B3D:
	   case PT_LINEREL_B3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:

	   case PT_MOVE_F3D:
	   case PT_MOVEREL_F3D:
	   case PT_LINE_F3D:
	   case PT_LINEREL_F3D:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
#ifndef	SH_SMALL
	   if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	      return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	   goto bad;

           case PT_MOVE_F2D:			/* move absolute flt 2D */
	   p.x = fractf(pptr->f.x) + xorg;
	   p.y = fractf(pptr->f.y) + yorg;
	   goto	moveabs;

           case PT_MOVE_B2D:			/* move absolute bin 2D */
	   p.x = pptr->b.x + xorg;
	   p.y = pptr->b.y + yorg;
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
	   goto moverel;

	   case PT_MOVEREL_B2D:			/* move relative bin 2D */
	   p.x = pptr->b.x;
	   p.y = pptr->b.y;

moverel:
	   CloseOnMove;
           FB_pen.x += p.x;
           FB_pen.y += p.y;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_LINE_F2D:			/* line absolute flt 2D */
	   case PT_LINE_B2D:			/* line absolute bin 2D */
	   case PT_LINEREL_F2D:			/* line relative flt 2D */
	   case PT_LINEREL_B2D:			/* line relative bin 2D */
	  GPX_LINE_I2D(cg5_context);
	  GPX_LINE_MOVE_I2D(cg5_context, lfloorfr(FB_pen.x), lfloorfr(FB_pen.y));
	  while (pptr->b.t == PT_LINE_F2D ||
		 pptr->b.t == PT_LINE_B2D ||
		 pptr->b.t == PT_LINEREL_F2D ||
		 pptr->b.t == PT_LINEREL_B2D)
	  {
		  switch (pptr->b.t)
		  {
			case PT_LINE_F2D:
			  p.x = fractf(pptr->f.x) + xorg;
			  p.y = fractf(pptr->f.y) + yorg;
			  break;
			  
			case PT_LINE_B2D:
			  p.x = pptr->b.x + xorg;
			  p.y = pptr->b.y + yorg;
			  break;

			case PT_LINEREL_F2D:
			  p.x = fractf(pptr->f.x) + FB_pen.x;
			  p.y = fractf(pptr->f.y) + FB_pen.y;
			  break;

			case PT_LINEREL_B2D:
			  p.x = pptr->b.x + FB_pen.x;
			  p.y = pptr->b.y + FB_pen.y;
			  break;
		  }
		  GPX_LINE_DRAW_I2D(cg5_context, lfloorfr(p.x), lfloorfr(p.y));
		  FB_pen.x = p.x;
		  FB_pen.y = p.y;
		  pptr++;
	  }
	  --pptr;
	  GPX_LINE_END(cg5_context);
	   break;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   break;

	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	      GPX_LINE_I2D(cg5_context);
	      GPX_LINE_MOVE_I2D(cg5_context,
				lfloorfr(FB_pen.x),
				lfloorfr(FB_pen.y));
	      GPX_LINE_DRAW_I2D(cg5_context,
				lfloorfr(FB_hol_move.x),
				lfloorfr(FB_hol_move.y));
	      GPX_LINE_END(cg5_context);
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
		"Render(cg5_hol_pipe_tr_b2d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	     GPX_FLUSH(cg5_context);
	   return ((PATH_POINT *) NULL);
	  }
}

#ifdef	NO_RTM

#define	cg5_hol_pipe_sc_b2d	cg5_hol_pipe_tr_b2d
#define	cg5_hol_pipe_xf_b2d	cg5_hol_pipe_tr_b2d
#define	cg5_hol_pipe_sc_f2d	cg5_hol_pipe_tr_b2d
#define	sh_cg5_hol_pipe_f2d	cg5_hol_pipe_tr_b2d
#define	sh_cg5_hol_pipe_f3d	cg5_hol_pipe_tr_b2d

#else	/* NO_RTM */
/****
 *
 * cg5_hol_pipe_xf_b2d(ctx, pptr)
 * Render path as vectors: 2D fract full transform
 *
 ****/
static PATH_POINT *
cg5_hol_pipe_xf_b2d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
extern	PATH_POINT *sh_fb_xform_conic_b2d();	/* process curve points */
extern	PATH_POINT *sh_fb_xform_cubic_b2d();
local	PATH_POINT *sh_cg5_hol_pipe_f2d();	/* render 2D float path */
local	PATH_POINT *sh_cg5_hol_pipe_f3d();

/*    --uses--			 */
FAST	MTX_BIN *matrix = (MTX_BIN *) Get_Transform(ctx->ctx_trans_render,trans_mtx_bin);
FAST	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT_B3D p;

	p.t = PT_BIN2D;
	p.z = 0;
	fract_overflows = 0;			/* clear overflow flag */
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	  {
	   POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   FB_curve_form = ctx->ctx_curve_form;
	   if ((FB_curve_order = ctx->ctx_curve_order) == 3)
	     tmp = HolPipe(sh_fb_xform_conic_b2d, &FB_pen);
	   else tmp = HolPipe(sh_fb_xform_cubic_b2d, &FB_pen);
	   switch ((int) tmp)
	     {
	      case NULL:			/* 3D found */
#ifndef	SH_SMALL
	      if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	         return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	      goto bad;

	      case ERR:				/* error */
	      return ((PATH_POINT *) NULL);

	      default:				/* render curve */
	      sh_fb_render_curve_2d(ras, start_curve);
	      pptr = tmp - 1;
	     }
	  }
	   break;

	   case PT_MOVE_F2D:
	   case PT_MOVEREL_F2D:
	   case PT_LINE_F2D:
	   case PT_LINEREL_F2D:
float_pipe:
	   return (sh_cg5_hol_pipe_f2d(ctx, pptr));

	   case PT_MOVE_B3D:
	   case PT_MOVEREL_B3D:
	   case PT_LINE_B3D:
	   case PT_LINEREL_B3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:

	   case PT_MOVE_F3D:
	   case PT_MOVEREL_F3D:
	   case PT_LINE_F3D:
	   case PT_LINEREL_F3D:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
#ifndef	SH_SMALL
	   if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	      return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	   goto bad;

           case PT_MOVE_B2D:			/* move absolute bin 2D */
	   CloseOnMove;
	   p.x = pptr->b.x;
	   p.y = pptr->b.y;
           XFORM_ABS_B2D(&p, matrix);
	   if (fract_overflows)
	     goto float_pipe;
	   FB_pen.x = p.x + FB_xorg;
	   FB_pen.y = p.y + FB_yorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_MOVEREL_B2D:			/* move relative bin 2D */
	   CloseOnMove;
	   p.x = pptr->b.x;
	   p.y = pptr->b.y;
           XFORM_REL_B2D(&p, matrix);
	   if (fract_overflows)
	     goto float_pipe;
           FB_pen.x += p.x;
           FB_pen.y += p.y;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	case PT_LINE_B2D:                    /* line absolute bin 2D */
	case PT_LINEREL_B2D:         /* line relative bin 2D */
	  GPX_LINE_I2D(cg5_context);
	  GPX_LINE_MOVE_I2D(cg5_context, lfloorfr(FB_pen.x), lfloorfr(FB_pen.y));
	  while (pptr->b.t == PT_LINE_B2D ||
		 pptr->b.t == PT_LINEREL_B2D)
	  {
		  switch(pptr->b.t)
		  {
			case PT_LINE_B2D:
			  p.x = pptr->b.x;
			  p.y = pptr->b.y;
			  XFORM_ABS_B2D(&p, matrix);
			  if (fract_overflows)
			  {
				  GPX_LINE_END(cg5_context);
				  return (sh_cg5_hol_pipe_f2d(ctx, pptr));
			  }
			  p.x += FB_xorg;
			  p.y += FB_yorg;
			  break;
			case PT_LINEREL_B2D: /* line relative bin 2D */
			  p.x = pptr->b.x;
			  p.y = pptr->b.y;
			  XFORM_REL_B2D(&p, matrix);
			  if (fract_overflows)
			  {
				  GPX_LINE_END(cg5_context);
				  return (sh_cg5_hol_pipe_f2d(ctx, pptr));
			  }
			  p.x += FB_pen.x;
			  p.y += FB_pen.y;
			  break;
			default:             /* error                */
			  break;
		  }
		  GPX_LINE_DRAW_I2D(cg5_context, lfloorfr(p.x), lfloorfr(p.y));
		  FB_pen.x = p.x;
		  FB_pen.y = p.y;
		  pptr++;
	  }
	  --pptr;                            /* back up pointer one  */
	  GPX_LINE_END(cg5_context);
	  break;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   break;

	   case PATH_CLOSE_SUB:
	   case PATH_CLOSE:
	      GPX_LINE_I2D(cg5_context);
	      GPX_LINE_MOVE_I2D(cg5_context,
				lfloorfr(FB_pen.x),
				lfloorfr(FB_pen.y));
	      GPX_LINE_DRAW_I2D(cg5_context,
				lfloorfr(FB_hol_move.x),
				lfloorfr(FB_hol_move.y));
	      GPX_LINE_END(cg5_context);
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
		"Render(cg5_hol_pipe_xf_b2d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	   return ((PATH_POINT *) NULL);
	  }
}

/****
 *
 * cg5_hol_pipe_sc_b2d(ctx, pptr)
 * Render path as vectors: 2D fract, scale and translate
 *
 ****/
static PATH_POINT *
cg5_hol_pipe_sc_b2d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
extern	PATH_POINT *sh_fb_xform_conic_b2d();	/* process curve points */
extern	PATH_POINT *sh_fb_xform_cubic_b2d();
local	PATH_POINT *cg5_hol_pipe_sc_f2d();		/* render 2D float path */
local	PATH_POINT *sh_cg5_hol_pipe_f3d();

/*    --uses--			 */
FAST	MTX_BIN *matrix = (MTX_BIN *) Get_Transform(ctx->ctx_trans_render,trans_mtx_bin);
FAST	fract	xorg, yorg;
FAST	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT_B3D p;

	xorg = FB_xorg + (*matrix)[3][0];
	yorg = FB_yorg + (*matrix)[3][1];
	p.t = PT_BIN2D;
	p.z = 0;
	fract_overflows = 0;			/* clear overflow flag */
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	  {
	   POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   FB_curve_form = ctx->ctx_curve_form;
	   if ((FB_curve_order = ctx->ctx_curve_order) == 3)
	     tmp = HolPipe(sh_fb_xform_conic_b2d, &FB_pen);
	   else tmp = HolPipe(sh_fb_xform_cubic_b2d, &FB_pen);
	   switch ((int) tmp)
	     {
	      case NULL:			/* 3D found */
#ifndef	SH_SMALL
	      if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	         return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	      goto bad;

	      case ERR:				/* error */
	      return ((PATH_POINT *) NULL);

	      default:				/* render curve */
	      sh_fb_render_curve_2d(ras, start_curve);
	      pptr = tmp - 1;
	     }
	  }
	   break;

	   case PT_MOVE_F2D:
	   case PT_MOVEREL_F2D:
	   case PT_LINE_F2D:
	   case PT_LINEREL_F2D:
float_pipe:
	   return (sh_cg5_hol_pipe_f2d(ctx, pptr));

	   case PT_MOVE_B3D:
	   case PT_MOVEREL_B3D:
	   case PT_LINE_B3D:
	   case PT_LINEREL_B3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:

	   case PT_MOVE_F3D:
	   case PT_MOVEREL_F3D:
	   case PT_LINE_F3D:
	   case PT_LINEREL_F3D:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
#ifndef	SH_SMALL
	   if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	      return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	   goto bad;

           case PT_MOVE_B2D:			/* move absolute bin 2D */
	   CloseOnMove;
	   p.x = pptr->b.x;
	   p.y = pptr->b.y;
           SCALE_REL_B2D(&p, matrix);
	   if (fract_overflows)
	     goto float_pipe;
	   FB_pen.x = p.x + xorg;
	   FB_pen.y = p.y + xorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_MOVEREL_B2D:			/* move relative bin 2D */
	   CloseOnMove;
	   p.x = pptr->b.x;
	   p.y = pptr->b.y;
           SCALE_REL_B2D(&p, matrix);
	   if (fract_overflows)
	     goto float_pipe;
           FB_pen.x += p.x;
           FB_pen.y += p.y;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	case PT_LINE_B2D:                    /* line absolute bin 2D */
	case PT_LINEREL_B2D:         /* line relative bin 2D */
	  GPX_LINE_I2D(cg5_context);
	  GPX_LINE_MOVE_I2D(cg5_context, lfloorfr(FB_pen.x), lfloorfr(FB_pen.y));
	  while (pptr->b.t == PT_LINE_B2D ||
		 pptr->b.t == PT_LINEREL_B2D)
	  {
		  switch(pptr->b.t)
		  {
			case PT_LINE_B2D:
			  p.x = pptr->b.x;
			  p.y = pptr->b.y;
			  SCALE_REL_B2D(&p, matrix);
			  if (fract_overflows)
			  {
				  GPX_LINE_END(cg5_context);
				  return (sh_cg5_hol_pipe_f2d(ctx, pptr));
			  }
			  p.x += xorg;
			  p.y += yorg;
			  break;
			case PT_LINEREL_B2D: /* line relative bin 2D */
			  p.x = pptr->b.x;
			  p.y = pptr->b.y;
			  SCALE_REL_B2D(&p, matrix);
			  if (fract_overflows)
			  {
				  GPX_LINE_END(cg5_context);
				  return (sh_cg5_hol_pipe_f2d(ctx, pptr));
			  }
			  p.x += FB_pen.x;
			  p.y += FB_pen.y;
			  break;
			default:             /* error                */
			  break;
		  }
		  GPX_LINE_DRAW_I2D(cg5_context, lfloorfr(p.x), lfloorfr(p.y));
		  FB_pen.x = p.x;
		  FB_pen.y = p.y;
		  pptr++;
	  }
	  --pptr;                            /* back up pointer one  */
	  GPX_LINE_END(cg5_context);
	  break;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   break;

	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	      GPX_LINE_I2D(cg5_context);
	      GPX_LINE_MOVE_I2D(cg5_context,
				lfloorfr(FB_pen.x),
				lfloorfr(FB_pen.y));
	      GPX_LINE_DRAW_I2D(cg5_context,
				lfloorfr(FB_hol_move.x),
				lfloorfr(FB_hol_move.y));
	      GPX_LINE_END(cg5_context);
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
		"Render(cg5_hol_pipe_sc_b2d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	   return ((PATH_POINT *) NULL);
	  }
}

/****
 *
 * sh_cg5_hol_pipe_f2d(ctx, pptr)
 * Render path as vectors: 2D float, full transform
 *
 ****/
PATH_POINT *
sh_cg5_hol_pipe_f2d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
extern	PATH_POINT *sh_fb_xform_conic_f2d();	/* process curve points */
extern	PATH_POINT *sh_fb_xform_cubic_f2d();
local	PATH_POINT *sh_cg5_hol_pipe_f3d();

FAST	MTX_FLT *matrix = (MTX_FLT *) Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT	p;

	p.f.t = PT_FLT2D;
	p.f.z = 0;
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	  {
	   POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   FB_curve_form = ctx->ctx_curve_form;
	   if ((FB_curve_order = ctx->ctx_curve_order) == 3)
	     tmp = HolPipe(sh_fb_xform_conic_f2d, &FB_pen);
	   else tmp = HolPipe(sh_fb_xform_cubic_f2d, &FB_pen);
	   switch ((int) tmp)
	     {
	      case NULL:			/* 3D found */
#ifndef	SH_SMALL
	      if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	         return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	      goto bad;

	      case ERR:				/* error */
	      return ((PATH_POINT *) NULL);

	      default:				/* render curve */
	      sh_fb_render_curve_2d(ras, start_curve);
	      pptr = tmp - 1;
	     }
	     }
	   break;

	   case PT_MOVE_B3D:
	   case PT_LINE_B3D:
	   case PT_MOVEREL_B3D:
	   case PT_LINEREL_B3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:

	   case PT_MOVE_F3D:
	   case PT_LINE_F3D:
	   case PT_MOVEREL_F3D:
	   case PT_LINEREL_F3D:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
#ifndef	SH_SMALL
	   if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	      return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	   goto bad;

	   case PT_MOVE_B2D:			/* move absolute bin 2D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   goto moveabs;

	   case PT_MOVE_F2D:			/* move absolute flt 2D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;

moveabs:
	   CloseOnMove;
	   XFORM_ABS_F2D(&p, matrix);
	   FB_pen.x = fractf(p.f.x) + FB_xorg;
	   FB_pen.y = fractf(p.f.y) + FB_yorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_MOVEREL_B2D:		/* move relative bin 2D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   goto moverel;

	   case PT_MOVEREL_F2D:		/* move relative flt 2D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;

moverel:
	   CloseOnMove;
	   XFORM_REL_F2D(&p, matrix);
	   FB_pen.x += fractf(p.f.x);
	   FB_pen.y += fractf(p.f.y);
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	case PT_LINE_F2D:            /* line absolute flt 2D */
	case PT_LINEREL_F2D:         /* line relative flt 2d */
	case PT_LINE_B2D:                    /* line absolute bin 2D */
	case PT_LINEREL_B2D:         /* line relative bin 2D */
	  GPX_LINE_I2D(cg5_context);
	  GPX_LINE_MOVE_I2D(cg5_context, lfloorfr(FB_pen.x), lfloorfr(FB_pen.y));
	  while (pptr->b.t == PT_LINE_B2D ||
		 pptr->b.t == PT_LINEREL_B2D ||
		 pptr->b.t == PT_LINE_F2D ||
		 pptr->b.t == PT_LINEREL_F2D)
	  {
		  switch(pptr->b.t)
		  {
			case PT_LINE_B2D:
			  p.f.x = floatfr(pptr->b.x);
			  p.f.y = floatfr(pptr->b.y);
			  XFORM_ABS_F2D(&p, matrix);
			  p.b.x = fracti(p.f.x) + FB_xorg;
			  p.b.y = fracti(p.f.y) + FB_yorg;
			  break;
			case PT_LINE_F2D:
			  p.f.x = pptr->f.x;
			  p.f.y = pptr->f.y;
			  XFORM_ABS_F2D(&p, matrix);
			  p.b.x = fracti(p.f.x) + FB_xorg;
			  p.b.y = fracti(p.f.y) + FB_yorg;
			  break;
			case PT_LINEREL_B2D:
			  p.f.x = floatfr(pptr->b.x);
			  p.f.y = floatfr(pptr->b.y);
			  XFORM_REL_F2D(&p, matrix);
			  p.b.x = FB_pen.x + fracti(p.f.x);
			  p.b.y = FB_pen.y + fracti(p.f.y);
			  break;
			case PT_LINEREL_F2D:
			  p.f.x = pptr->f.x;
			  p.f.y = pptr->f.y;
			  XFORM_REL_F2D(&p, matrix);
			  p.b.x = FB_pen.x + fracti(p.f.x);
			  p.b.y = FB_pen.y + fracti(p.f.y);
			  break;
			default:
			  break;
		  }
		  GPX_LINE_DRAW_I2D(cg5_context,
				    lfloorfr(p.b.x),
				    lfloorfr(p.b.y));
		  FB_pen.x = p.b.x;
		  FB_pen.y = p.b.y;
		  pptr++;
	  }
	  --pptr;                            /* back up pointer one  */
	  GPX_LINE_END(cg5_context);
	  break;
	  
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   break;

	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	      GPX_LINE_I2D(cg5_context);
	      GPX_LINE_MOVE_I2D(cg5_context,
				lfloorfr(FB_pen.x),
				lfloorfr(FB_pen.y));
	      GPX_LINE_DRAW_I2D(cg5_context,
				lfloorfr(FB_hol_move.x),
				lfloorfr(FB_hol_move.y));
	      GPX_LINE_END(cg5_context);
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
			"Render(cg5_hol_pipe_xf_f2d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	   return ((PATH_POINT *) NULL);
	  }
}

/****
 *
 * cg5_hol_pipe_sc_f2d(ctx, pptr)
 * Render path as vectors: 2D float, scaling and translation
 *
 ****/
static PATH_POINT *
cg5_hol_pipe_sc_f2d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
extern	PATH_POINT *sh_fb_xform_conic_f2d();	/* process curve points */
extern	PATH_POINT *sh_fb_xform_cubic_f2d();
local	PATH_POINT *sh_cg5_hol_pipe_f3d();

FAST	MTX_FLT *matrix = (MTX_FLT *) Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	POINT	p;

	p.f.t = PT_FLT2D;
	p.f.z = 0;
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	  {
	   POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   FB_curve_form = ctx->ctx_curve_form;
	   if ((FB_curve_order = ctx->ctx_curve_order) == 3)
	     tmp = HolPipe(sh_fb_xform_conic_f2d, &FB_pen);
	   else tmp = HolPipe(sh_fb_xform_cubic_f2d, &FB_pen);
	   switch ((int) tmp)
	     {
	      case NULL:			/* 3D found */
#ifndef	SH_SMALL
	      if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	         return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	      goto bad;

	      case ERR:				/* error */
	      return ((PATH_POINT *) NULL);

	      default:				/* render curve */
	      sh_fb_render_curve_2d(ras, start_curve);
	      pptr = tmp - 1;
	     }
	     }
	   break;

	   case PT_MOVE_B3D:
	   case PT_LINE_B3D:
	   case PT_MOVEREL_B3D:
	   case PT_LINEREL_B3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:

	   case PT_MOVE_F3D:
	   case PT_LINE_F3D:
	   case PT_MOVEREL_F3D:
	   case PT_LINEREL_F3D:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
#ifndef	SH_SMALL
	   if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	      return (sh_cg5_hol_pipe_f3d(ctx, pptr));
#endif
	   goto bad;

	   case PT_MOVE_B2D:			/* move absolute bin 2D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   goto moveabs;

	   case PT_MOVE_F2D:			/* move absolute flt 2D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;

moveabs:
	   CloseOnMove;
	   SCALE_ABS_F2D(&p, matrix);
	   FB_pen.x = fractf(p.f.x) + FB_xorg;
	   FB_pen.y = fractf(p.f.y) + FB_yorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_MOVEREL_B2D:		/* move relative bin 2D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   goto moverel;

	   case PT_MOVEREL_F2D:		/* move relative flt 2D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;

moverel:
	   CloseOnMove;
	   SCALE_REL_F2D(&p, matrix);
	   FB_pen.x += fractf(p.f.x) + FB_xorg;
	   FB_pen.y += fractf(p.f.y) + FB_yorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	case PT_LINE_F2D:            /* line absolute flt 2D */
	case PT_LINEREL_F2D:         /* line relative flt 2d */
	case PT_LINE_B2D:                    /* line absolute bin 2D */
	case PT_LINEREL_B2D:         /* line relative bin 2D */
	  GPX_LINE_I2D(cg5_context);
	  GPX_LINE_MOVE_I2D(cg5_context, lfloorfr(FB_pen.x), lfloorfr(FB_pen.y));
	  while (pptr->b.t == PT_LINE_B2D ||
		 pptr->b.t == PT_LINEREL_B2D ||
		 pptr->b.t == PT_LINE_F2D ||
		 pptr->b.t == PT_LINEREL_F2D)
	  {
		  switch(pptr->b.t)
		  {
			case PT_LINE_B2D:
			  p.f.x = floatfr(pptr->b.x);
			  p.f.y = floatfr(pptr->b.y);
			  SCALE_ABS_F2D(&p, matrix);
			  p.b.x = fracti(p.f.x) + FB_xorg;
			  p.b.y = fracti(p.f.y) + FB_yorg;
			  break;
			case PT_LINE_F2D:
			  p.f.x = pptr->f.x;
			  p.f.y = pptr->f.y;
			  SCALE_ABS_F2D(&p, matrix);
			  p.b.x = fracti(p.f.x) + FB_xorg;
			  p.b.y = fracti(p.f.y) + FB_yorg;
			  break;
			case PT_LINEREL_B2D:
			  p.f.x = floatfr(pptr->b.x);
			  p.f.y = floatfr(pptr->b.y);
			  SCALE_REL_F2D(&p, matrix);
			  p.b.x = FB_pen.x + fracti(p.f.x);
			  p.b.y = FB_pen.y + fracti(p.f.y);
			  break;
			case PT_LINEREL_F2D:
			  p.f.x = pptr->f.x;
			  p.f.y = pptr->f.y;
			  SCALE_REL_F2D(&p, matrix);
			  p.b.x = FB_pen.x + fracti(p.f.x);
			  p.b.y = FB_pen.y + fracti(p.f.y);
			  break;
			default:
			  break;
		  }
		  GPX_LINE_DRAW_I2D(cg5_context,
				    lfloorfr(p.b.x),
				    lfloorfr(p.b.y));
		  FB_pen.x = p.b.x;
		  FB_pen.y = p.b.y;
		  pptr++;
	  }
	  --pptr;                            /* back up pointer one  */
	  GPX_LINE_END(cg5_context);
	  break;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   break;

	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	      GPX_LINE_I2D(cg5_context);
	      GPX_LINE_MOVE_I2D(cg5_context,
				lfloorfr(FB_pen.x),
				lfloorfr(FB_pen.y));
	      GPX_LINE_DRAW_I2D(cg5_context,
				lfloorfr(FB_hol_move.x),
				lfloorfr(FB_hol_move.y));
	      GPX_LINE_END(cg5_context);
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
			"Render(cg5_hol_pipe_sc_f2d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	   return ((PATH_POINT *) NULL);
	  }
}


#ifdef	SH_SMALL
PATH_POINT *
sh_cg5_hol_pipe_f3d()
{
	Error_Internal(SH_RND_BAD_PATH,
		"Render(cg5_hol_pipe_xf_f3d): Illegal path item.");
}

#else
/****
 *
 * sh_cg5_hol_pipe_f3d(ctx, pptr)
 * Render path as vectors: 3D float, full transform
 *
 ****/
PATH_POINT *
sh_cg5_hol_pipe_f3d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--			 */
extern	PATH_POINT *sh_fb_xform_conic_f3d();	/* process curve points */
extern	PATH_POINT *sh_fb_xform_cubic_f3d();

/*    --uses--			 */
FAST	MTX_FLT *matrix = (MTX_FLT *) Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	RASTER	ras = Get_Context(ctx, CTX_RASTER);
FAST	int	trans_gen = Trans_General(ctx->ctx_trans_render);
FAST	float	z;
	POINT	p;

        p.f.t = PT_FLT3D;
        p.f.w = 1.0;
	z = 0.0;
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
	   {
	   POLY_EDGE *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   if (trans_gen)
	     {
	      /* 
	       * Pen position must be in rational coordinates
	       * for curve code. Recover the pen position in 
	       * rational vdc coords from FB_p, the result
	       * of the last transform prior to rational normalization.
               */
	      FB_pen.x = fractf(FB_p.f.x) + frmul(FB_xorg, fractf(FB_p.f.w));
	      FB_pen.y = fractf(FB_p.f.y) + frmul(FB_yorg, fractf(FB_p.f.w));
	      FB_pen.z = fractf(FB_p.f.z);
	      FB_pen.w = fractf(FB_p.f.w);
	     }
	   else FB_pen.w = fracti(1);

	   FB_curve_form = ctx->ctx_curve_form;
	   if ((FB_curve_order = ctx->ctx_curve_order) == 3)
	     tmp = HolPipe(sh_fb_xform_conic_f3d, &FB_pen);
	   else tmp = HolPipe(sh_fb_xform_cubic_f3d, &FB_pen);

	   switch( (Sgn32) tmp)
	     {
	      case ERR:
	      return ((PATH_POINT *)NULL);

	      default:
	      sh_fb_render_curve_2d(ras, start_curve);
	      pptr = tmp - 1;
	     }
	   /* 
	    * Insure the pen is no longer in rational space.
            */
	   if (FB_pen.w != fracti(1))
	     {
	      FB_pen.x = frdiv(FB_pen.x,FB_pen.w); 
	      FB_pen.y = frdiv(FB_pen.x,FB_pen.w);
	      FB_pen.z = frdiv(FB_pen.x,FB_pen.w);
	      FB_pen.w = fracti(1);
	     }
	   }
	   break;

	   case PT_MOVE_B3D:			/* move absolute bin 3D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   p.f.z = floatfr(pptr->b.z);
	   goto ma3;

	   case PT_MOVE_F3D:			/* move absolute flt 3D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;
	   p.f.z = pptr->f.z;
ma3:	   z = p.f.z;
	   CloseOnMove;
	   if (trans_gen) XFORM_ABS_F3D(&p, matrix);
	   else SCALE_ABS_F3D(&p, matrix);
	   FB_pen.z = fractf(p.f.z);
	   FB_hol_move.z = FB_pen.z;
	   goto ma;

	   case PT_MOVE_B2D:			/* move absolute bin 2D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   goto ma2;

	   case PT_MOVE_F2D:			/* move absolute flt 2D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;
ma2:	   z = p.f.z;
	   CloseOnMove;
	   if (trans_gen) XFORM_ABS_F3D(&p, matrix);
	   else SCALE_ABS_F3D(&p, matrix);
ma:	   FB_pen.x = fractf(p.f.x) + FB_xorg;
	   FB_pen.y = fractf(p.f.y) + FB_yorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	   case PT_MOVEREL_B3D:		/* move relative bin 3D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   p.f.z = floatfr(pptr->b.z);
	   goto mr3;

	   case PT_MOVEREL_F3D:		/* move relative flt 3D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;
	   p.f.z = pptr->f.z;
mr3:	   z = p.f.z;
	   CloseOnMove;
	   if (trans_gen) XFORM_REL_F3D(&p, matrix);
	   else SCALE_REL_F3D(&p, matrix);
	   FB_pen.z += fractf(p.f.z);
	   FB_hol_move.z = FB_pen.z;
	   goto mr;

	   case PT_MOVEREL_B2D:		/* move relative bin 2D */
	   p.f.x = floatfr(pptr->b.x);
	   p.f.y = floatfr(pptr->b.y);
	   goto mr2;

	   case PT_MOVEREL_F2D:		/* move relative flt 2D */
	   p.f.x = pptr->f.x;
	   p.f.y = pptr->f.y;
mr2:	   z = p.f.z;
	   CloseOnMove;
	   if (trans_gen) XFORM_REL_F3D(&p, matrix);
	   else SCALE_REL_F3D(&p, matrix);
mr:	   FB_pen.x += fractf(p.f.x) + FB_xorg;
	   FB_pen.y += fractf(p.f.y) + FB_yorg;
	   FB_hol_move.x = FB_pen.x;
	   FB_hol_move.y = FB_pen.y;
	   break;

	 case PT_LINE_F2D:		/* line absolute flt 2D */
	 case PT_LINEREL_F2D:		/* line relative flt 2d */
	 case PT_LINE_B2D:		/* line absolute bin 2D */
	 case PT_LINEREL_B2D:		/* line relative bin 2D */
	   GPX_LINE_I2D(cg5_context);
	   GPX_LINE_MOVE_I2D(cg5_context,
			     lfloorfr(FB_pen.x),
			     lfloorfr(FB_pen.y));
	   while (pptr->b.t == PT_LINE_B2D ||
		  pptr->b.t == PT_LINEREL_B2D ||
		  pptr->b.t == PT_LINE_F2D ||
		  pptr->b.t == PT_LINEREL_F2D)
	   {
		   p.f.z = z;		/* set default z value
					   to last value used.	*/
		   switch(pptr->b.t)
		   {
			 case PT_LINE_B2D:
			   p.f.x = floatfr(pptr->b.x);
			   p.f.y = floatfr(pptr->b.y);
			   if (trans_gen) XFORM_ABS_F3D(&p, matrix);
			   else SCALE_ABS_F3D(&p, matrix);
			   p.b.x = fracti(p.f.x) + FB_xorg;
			   p.b.y = fracti(p.f.y) + FB_yorg;
			   break;
			 case PT_LINE_F2D:
			   p.f.x = pptr->f.x;
			   p.f.y = pptr->f.y;
			   if (trans_gen) XFORM_ABS_F3D(&p, matrix);
			   else SCALE_ABS_F3D(&p, matrix);
			   p.b.x = fracti(p.f.x) + FB_xorg;
			   p.b.y = fracti(p.f.y) + FB_yorg;
			   break;
			 case PT_LINEREL_B2D:
			   p.f.x = floatfr(pptr->b.x);
			   p.f.y = floatfr(pptr->b.y);
			   if (trans_gen) XFORM_REL_F3D(&p, matrix);
			   else SCALE_REL_F3D(&p, matrix);
			   p.b.x = FB_pen.x + fracti(p.f.x);
			   p.b.y = FB_pen.y + fracti(p.f.y);
			   break;
			 case PT_LINEREL_F2D:
			   p.f.x = pptr->f.x;
			   p.f.y = pptr->f.y;
			   if (trans_gen) XFORM_REL_F3D(&p, matrix);
			   else SCALE_REL_F3D(&p, matrix);
			   p.b.x = FB_pen.x + fracti(p.f.x);
			   p.b.y = FB_pen.y + fracti(p.f.y);
			   break;
			 default:
			   break;
		   }
		   GPX_LINE_DRAW_I2D(cg5_context,
				     lfloorfr(p.b.x),
				     lfloorfr(p.b.y));
		   FB_pen.x = p.b.x;
		   FB_pen.y = p.b.y;
		   pptr++;
	   }
	   --pptr;				/* back up pointer one 	*/
	   GPX_LINE_END(cg5_context);
	   break;
	   
	 case PT_LINE_F3D:            /* line absolute flt 3D */
	 case PT_LINEREL_F3D:         /* line relative flt 3d */
	 case PT_LINE_B3D:                    /* line absolute bin 3D */
	 case PT_LINEREL_B3D:         /* line relative bin 3D */
	   GPX_LINE_I3D(cg5_context);
	   GPX_LINE_MOVE_I3D(cg5_context,
			     lfloorfr(FB_pen.x),
			     lfloorfr(FB_pen.y),
			     lfloorfr(FB_pen.z));
	   while (pptr->b.t == PT_LINE_B3D ||
		  pptr->b.t == PT_LINEREL_B3D ||
		  pptr->b.t == PT_LINE_F3D ||
		  pptr->b.t == PT_LINEREL_F3D)
	   {
		   switch(pptr->b.t)
		   {
			 case PT_LINE_B3D:
			   p.f.x = floatfr(pptr->b.x);
			   p.f.y = floatfr(pptr->b.y);
			   z = p.f.z = floatfr(pptr->b.z);
			   if (trans_gen) XFORM_ABS_F3D(&p, matrix);
			   else SCALE_ABS_F3D(&p, matrix);
			   p.b.x = fracti(p.f.x) + FB_xorg;
			   p.b.y = fracti(p.f.y) + FB_yorg;
			   p.b.z = fracti(p.f.z);
			   break;
			 case PT_LINE_F3D:
			   p.f.x = pptr->f.x;
			   p.f.y = pptr->f.y;
			   z = p.f.z = pptr->f.z;
			   if (trans_gen) XFORM_ABS_F3D(&p, matrix);
			   else SCALE_ABS_F3D(&p, matrix);
			   p.b.x = fracti(p.f.x) + FB_xorg;
			   p.b.y = fracti(p.f.y) + FB_yorg;
			   p.b.z = fracti(p.f.z);
			   break;
			 case PT_LINEREL_B3D:
			   p.f.x = floatfr(pptr->b.x);
			   p.f.y = floatfr(pptr->b.y);
			   z = p.f.z = floatfr(pptr->b.z);
			   if (trans_gen) XFORM_REL_F3D(&p, matrix);
			   else SCALE_REL_F3D(&p, matrix);
			   p.b.x = FB_pen.x + fracti(p.f.x);
			   p.b.y = FB_pen.y + fracti(p.f.y);
			   p.b.z = FB_pen.z + fracti(p.f.z);
			   break;
			 case PT_LINEREL_F3D:
			   p.f.x = pptr->f.x;
			   p.f.y = pptr->f.y;
			   z = p.f.z = pptr->f.z;
			   if (trans_gen) XFORM_REL_F3D(&p, matrix);
			   else SCALE_REL_F3D(&p, matrix);
			   p.b.x = FB_pen.x + fracti(p.f.x);
			   p.b.y = FB_pen.y + fracti(p.f.y);
			   p.b.z = FB_pen.z + fracti(p.f.z);
			   break;
			 default:
			   break;
		   }
		   GPX_LINE_DRAW_I3D(cg5_context,
				     lfloorfr(p.b.x),
				     lfloorfr(p.b.y),
				     lfloorfr(p.b.z));
		   FB_pen.x = p.b.x;
		   FB_pen.y = p.b.y;
		   FB_pen.z = p.b.z;
		   pptr++;
	   }
	   --pptr;                            /* back up pointer one  */
	   GPX_LINE_END(cg5_context);
	   break;

	   case PT_VTXNORM_B3D:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_B3D:
	   case PT_AREANORM_F3D:
	   break;

	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   Color_Raster(ras, pptr);
	   break;

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   break;

	   case PATH_CLOSE:
	   case PATH_CLOSE_SUB:
	      GPX_LINE_I3D(cg5_context);
	      GPX_LINE_MOVE_I3D(cg5_context,
				lfloorfr(FB_pen.x),
				lfloorfr(FB_pen.y),
				lfloorfr(FB_pen.z));
	      GPX_LINE_DRAW_I3D(cg5_context,
				lfloorfr(FB_hol_move.x),
				lfloorfr(FB_hol_move.y),
				lfloorfr(FB_hol_move.z));
	      GPX_LINE_END(cg5_context);
	   FB_pen.x = FB_hol_move.x;
	   FB_pen.y = FB_hol_move.y;
	   FB_pen.z = FB_hol_move.z;
	   FB_hol_close &= ~HOL_MV;		/* indicate no move */
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
			"Render(cg5_hol_pipe_xf_f3d): Illegal path item.");

	   case PATH_END:
	   CloseOnMove;
	   return ((PATH_POINT *) NULL);
	  }
}
#endif	/* SH_SMALL */

#endif	/* NO_RTM */

/****
 *
 * Hollow Vector Pipeline dispatch table.
 * The following ctx_pipe_disp flags are used for vector pipelines:
 *   FB_PIPE_3D		3D pipeline (float) (no 3D fract pipeline)
 *   FB_PIPE_FLT	2D pipeline (float) (default is fract)
 *   FB_PIPE_SCALE	transform matrix has scale/translate
 *   TRANS_ROTATE	transform matrix has scale/rotate/translate
 *   FB_PIPE_CLIP	view clipping enabled
 *
 ****/
#ifndef NO_VIEW_CLIP
extern PATH_POINT * sh_fb_clip_vec_pipe_f2d(),
		  * sh_fb_clip_vec_pipe_f3d();
#endif

	PATH_POINT	*((*sh_cg5_hol_fun[])()) = {
	cg5_hol_pipe_tr_b2d,	/* B2D, translation only */
	sh_cg5_hol_pipe_f3d,	/* B3D, translation only */
	cg5_hol_pipe_sc_f2d,	/* F2D, translation only */
	sh_cg5_hol_pipe_f3d,	/* F3D, translation only */
	cg5_hol_pipe_sc_b2d,	/* B2D, scaling & translation only */
	sh_cg5_hol_pipe_f3d,	/* B3D, scaling & translation only */
	cg5_hol_pipe_sc_f2d,	/* F2D, scaling & translation only */
	sh_cg5_hol_pipe_f3d,	/* F3D, scaling & translation only */
	cg5_hol_pipe_xf_b2d,	/* B2D, full transform */
	sh_cg5_hol_pipe_f3d,	/* B3D, full transform */
	sh_cg5_hol_pipe_f2d,	/* F2D, full transform */
	sh_cg5_hol_pipe_f3d,	/* F3D, full transform */
	cg5_hol_pipe_xf_b2d,	/* B2D, full transform */
	sh_cg5_hol_pipe_f3d,	/* B3D, full transform */
	sh_cg5_hol_pipe_f2d,	/* F2D, full transform */
	sh_cg5_hol_pipe_f3d,	/* F3D, full transform */

#ifndef NO_VIEW_CLIP
	sh_fb_clip_vec_pipe_f2d,   /* clip, B2D, translation only */
	sh_fb_clip_vec_pipe_f3d,   /* clip, B3D,  translation only */
	sh_fb_clip_vec_pipe_f2d,   /* clip, F2D, translation only */
	sh_fb_clip_vec_pipe_f3d,   /* clip, F3D, translation only */
	sh_fb_clip_vec_pipe_f2d,   /* clip, B2D, scaling & translation only */
	sh_fb_clip_vec_pipe_f3d,   /* clip, B3D, scaling & translation only */
	sh_fb_clip_vec_pipe_f2d,   /* clip, F2D, scaling & translation only */
	sh_fb_clip_vec_pipe_f3d,   /* clip, F3D, scaling & translation only */
	sh_fb_clip_vec_pipe_f2d,   /* clip, B2D, full transform */
	sh_fb_clip_vec_pipe_f3d,   /* clip, B3D, full transform */
	sh_fb_clip_vec_pipe_f2d,   /* clip, F2D, full transform */
	sh_fb_clip_vec_pipe_f3d,   /* clip, F3D, full transform */
	sh_fb_clip_vec_pipe_f2d,   /* clip, B2D, full transform */
	sh_fb_clip_vec_pipe_f3d,   /* clip, B3D, full transform */
	sh_fb_clip_vec_pipe_f2d,   /* clip, F2D, full transform */
	sh_fb_clip_vec_pipe_f3d,   /* clip, F3D, full transform */
#endif /* NO_VIEW_CLIP */
};
