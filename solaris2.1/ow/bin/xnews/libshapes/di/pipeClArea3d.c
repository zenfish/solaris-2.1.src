#ifndef lint 
static char sccsid[] = "@(#)pipeClArea3d.c 23.3 91/02/26 Copyright 1988 Sun Micro";
#endif 
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	@@@@    @@@   @@@@   @@@@@   @@@   @@@@   @@@@@   @@@
 *	@   @    @    @   @  @      @   @  @   @  @      @   @
 *	@@@@     @    @@@@   @@@@   @@@@@  @@@@   @@@@   @@@@@
 *	@        @    @      @      @   @  @  @   @      @   @
 *	@       @@@   @      @@@@@  @   @  @   @  @@@@@  @   @
 *
 *	3D Area Pipeline Path Render with View Clipping Functions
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
#include "di/clip.h"


#ifndef NO_VIEW_CLIP
extern	PATH_POINT *sh_fb_curve_disp();

#ifdef	NO_CLOSE_MOVE
#define CloseOnMoveFlt_3H Close_Bound_Flt_3H(FB_et, et, fpen);
#define CloseOnMoveFlt_3D Close_Bound_Flt_3D(FB_et, et, fpen);

#else
#define CloseOnMoveFlt_3H	\
	if (close_move) 	\
	   et = area_close_flt(et, ras, fpen); \
	else			\
	   Close_Bound_Flt_3H(FB_et, et, fpen);

#define CloseOnMoveFlt_3D	\
	if (close_move) 	\
	   et = area_close_flt(et, ras, fpen); \
	else			\
	   Close_Bound_Flt_3D(FB_et, et, fpen);
#endif

#ifdef	NO_RTM
#define	ParseCurve(pen) \
	(*FB_curve_pipe)(pptr, NULL, pen, FB_xorg, FB_yorg)

#else	/* NO_RTM */
#define	ParseCurve(pen) \
	(*FB_curve_pipe)(pptr, ctx->ctx_trans_render, pen, FB_xorg, FB_yorg)

#endif	/* NO_RTM */


static POLY_EDGE *
area_close_flt(ep, ras, pen)
/*    --needs--		 */
FAST	POLY_EDGE 	*ep;	/* -> last edge */
FAST	RASTER		ras;	/* -> raster */
FAST	POINT		*pen;	/* -> f2d raster pen */
{
local	void vdc_xform();

	FAST ET	et = FB_et;

	if (Empty_Et(et)) return (ep);		/* no edges? */
	assert(Get_Et(et, ET_CUR) > Get_Et(et, ET_START));

	if (FB_ctx->ctx_clip_dim & CLIP_DIM_H)
	  {
	   Close_Pgon_Flt_3H(et, ep, pen);	/* Verify polygon is closed */
	   sh_fb_clip_area_f3h(et, FB_ctx);
	  }else
	  {
	   Close_Pgon_Flt_3D(et, ep, pen);	/* Verify polygon is closed */
	   sh_fb_clip_area_f3d(et, FB_ctx);
	  }
	if (! Empty_Et_List(et)) RenderPgon(ras, Get_Et(et, ET_START));
	Clear_Et(et);
	return (Get_Et(et, ET_CUR));
}



/****
 *
 * sh_fb_clip_area_pipe_f3d(ctx, pptr)
 * Convert path to edge table with transform and viewport mapping.
 * This pipeline is used for 3D with view clipping whether the TRANS_RENDER
 * matrix have perpective or not.  The variable clip3h will
 * be set if we are dealing with perspective.
 *
 *
 * For 3D cases, the edge table is built up with only 3D coordinates,
 * the 'W' will not be entered into the edge table.  The input
 * points will be transformed to SCREEN coordinates (with raster offset
 * added to it) before putting into the Edge table.  The edge table
 * then pass through the clipping routine and then being displayed on the
 * screen.
 *
 *                M * V * VDC
 *          P   -----------------> P'
 *
 *
 *                  VDC
 *     CLIP_VOL -----------------> CLIP_VOL'
 *
 * Clipping is done in raster space, p' will be clipped agains CLIP_VOL'
 * and the result will be displayed on screen.
 * We use float coordinates throughout.
 *
 *
 *
 * For 3D homogeneous case, (ie. the transformed points have perspective.)
 * Input points is mapped to a unit cube, clipping will be done
 * followed by perspective divide.  Then the clipped points will be
 * transformed through the VDC.
 *
 *		       
 *  		N * Inv(N) = Identity
 *
 *                     M*V*N
 *  step1:         P  --------> P'
 * 
 *  step2:	   P' will be clipped against the 'W', and then
 *                divided by perspective.
 *  step3:      
 *                     Inv(N) * VDC 
 *                 P' ---------------> P''
 *                        
 *
 * The 'W' will be stored into the Edge table also as it will be
 * used later on for clipping and division.
 *
 ****/

PATH_POINT *
sh_fb_clip_area_pipe_f3d(ctx, pptr)
/*    --needs--			 */
FAST	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT	*pptr;		/* -> current entry in path */
{
/*    --uses--			 */
	POINT_F3H float_pen, p;
FAST	RASTER	ras = Get_Context(ctx, CTX_RASTER);
FAST	POLY_EDGE *et;
FAST	POINT_F3H *fpen = &float_pen;	/* fpen is FB_pen in float */

FAST	char	close_move = FB_area_style & CTX_CLOSE_MOVE;
FAST	MTX_FLT *matrix = (MTX_FLT *)
		Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	float	xorg = floatfr(FB_xorg);
FAST	float	yorg = floatfr(FB_yorg);
FAST	Unsgn8	trans_gen = Trans_General(ctx->ctx_trans_render);
FAST	Unsgn8	clip3h;
	COLOR	save_color, *last_col, *cur_col;

	et = Get_Et(FB_et, ET_CUR);
	fpen->t = PT_FLT3H;
	fpen->x = et->xstart.f = floatfr (FB_pen.x);
	fpen->y = et->ystart.f = floatfr (FB_pen.y);
	fpen->z = et->zstart.f = floatfr (FB_pen.z);
	p.w = 1.0;

	/* Save initial color for shading purposes */
	save_color = *Get_Context(ctx, CTX_COLOR);
	cur_col = &save_color;
	last_col = 0;

	/* If we are clipping with 3D Homogeneous, we will be
	 * clipping against the W of each coordinates, and we
	 * don't need to record the clipping info into FB_clip_xxx
 	 */
	clip3h = (ctx->ctx_clip_dim & CLIP_DIM_H)? 1: 0;
	if (! clip3h)
	  {
	   FB_clip_xminf = ctx->ctx_clip_min.f.x + xorg;
	   FB_clip_yminf = ctx->ctx_clip_min.f.y + yorg;
	   FB_clip_zminf = ctx->ctx_clip_min.f.z;
	   FB_clip_xmaxf = ctx->ctx_clip_max.f.x + xorg;
	   FB_clip_ymaxf = ctx->ctx_clip_max.f.y + yorg;
	   FB_clip_zmaxf = ctx->ctx_clip_max.f.z;
	  }

	FOREVER
	{
	  switch (pptr->b.t)
	  {
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:
	   {
	   POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	   PATH_POINT *tmp;

	   FB_curve_form = ctx->ctx_curve_form;
	   if (trans_gen)
	     {
	      /* 
	       * Pen position must be in rational coordinates
	       * for curve code. Recover the pen position in 
	       * rational vdc coords from FB_p, the result
	       * of the last transform prior to rational normalization.
               */
/*	      fpen->x = FB_p.f.x + xorg * FB_p.f.w;
	      fpen->y = FB_p.f.y + yorg * FB_p.f.w;
	      fpen->z = FB_p.f.z;
	      fpen->w = FB_p.f.w;
*/	     }
	   else fpen->w = 1.0;
	   tmp = ParseCurve(fpen);
	   switch( (Sgn32) tmp)
	     {
	      case ERR:
	      return ((PATH_POINT *)NULL);

	      case NULL:	/* 3D found */
	      default:
	      pptr = tmp;
	      et = Get_Et(FB_et, ET_CUR);
	     }
	   /* 
	    * Insure the pen is no longer in rational space.
            */
	   if (fpen->w != 1.0)
	     {
	      fpen->x /= fpen->w; 
	      fpen->y /= fpen->w;
	      fpen->z /= fpen->w;
	      fpen->w = 1.0;
	     }
	   }
	   continue;

	   case PT_MOVE_B3D:
	   p.z = floatfr(pptr->b.z);
	
	   case PT_MOVE_B2D:			/* move absolute bin 2D */
	   p.x = floatfr(pptr->b.x);
	   p.y = floatfr(pptr->b.y);
	   p.w = 1.0;
	   goto ma;

	   case PT_MOVE_F3D:
	   p.z = pptr->f.z;

	   case PT_MOVE_F2D:			/* move absolute flt 2D */
	   p.x = pptr->f.x;
	   p.y = pptr->f.y;
	   p.w = 1.0;

ma:/*	   if(trans_gen) XFORM_ABS_F3H(&p, matrix);
	   else	SCALE_ABS_F3D(&p, matrix);
*/

/*
 * If AREA_STYLE set to CLOSE_MOVE, close the current polygon before
 * starting a new bound. (Polygons cannot have holes in this mode).
 */
bound:
	   if (clip3h)
	     {
	      CloseOnMoveFlt_3H;
	      fpen->x = p.x;
	      fpen->y = p.y;
	      fpen->z = p.z;
	      fpen->w = p.w;
	     }else
	     {
	      CloseOnMoveFlt_3D;
	      fpen->x = p.x + xorg;
	      fpen->y = p.y + yorg;
	      fpen->z = p.z;
	      fpen->w = p.w;
	     }
	   
	   cur_col = last_col;
	   break;
	   
	   case PT_MOVEREL_B3D:
	   p.z = floatfr(pptr->b.z);

	   case PT_MOVEREL_B2D:		/* move relative bin 2D */
	   p.x = floatfr(pptr->b.x);
	   p.y = floatfr(pptr->b.y);
	   p.w = 0;
	   goto mr;

	   case PT_MOVEREL_F3D:
	   p.z = pptr->f.z;

	   case PT_MOVEREL_F2D:		/* move relative flt 2D */
	   p.x = pptr->f.x;
	   p.y = pptr->f.y;
	   p.w = 0;

mr:/*	   if(trans_gen) XFORM_REL_F3H(&p, matrix);
	   else	SCALE_REL_F3D(&p, matrix);
*/	   /* For transforming a 3D relative point, the 'w' is left
	    * unchanged.
 	    */
	   p.x += fpen->x;
	   p.y += fpen->y;
	   p.z += fpen->z;
	   p.w = fpen->w;
	   goto bound;

	   case PT_LINE_B3D:
	   p.z = floatfr(pptr->b.z);

	   case PT_LINE_B2D:			/* line absolute bin 2D */
	   p.x = floatfr(pptr->b.x);
	   p.y = floatfr(pptr->b.y);
	   p.w = 1.0;
	   goto la;

	   case PT_LINE_F3D:
	   p.z = pptr->f.z;

	   case PT_LINE_F2D:			/* line absolute flt 2D */
	   p.x = pptr->f.x;
	   p.y = pptr->f.y;
	   p.w = 1.0;

la:/*	   if(trans_gen) XFORM_ABS_F3H(&p, matrix);
	   else SCALE_ABS_F3D(&p, matrix);
*/	   if (! clip3h)
	     {
	      p.x += xorg;
	      p.y += yorg;
	     }
edge:
	   /* macro updates fpen to p */
	   if (clip3h)
	      Point_Edge_Flt_3H(et, fpen, &p, last_col, cur_col)
	   else
	      Point_Edge_Flt_3D(et, fpen, &p, last_col, cur_col)
	   break;

	   case PT_LINEREL_B3D:
	   p.z = floatfr(pptr->b.z);

	   case PT_LINEREL_B2D:		/* line relative bin 2D */
	   p.x = floatfr(pptr->b.x);
	   p.y = floatfr(pptr->b.y);
	   p.w = 0;
	   goto lr;

	   case PT_LINEREL_F3D:
	   p.z = pptr->f.z;

	   case PT_LINEREL_F2D:		/* line relative flt 2D */
	   p.x = pptr->f.x;
	   p.y = pptr->f.y;
	   p.w = 0;

lr:/*	   if(trans_gen) XFORM_REL_F3H(&p, matrix);
	   else	SCALE_REL_F3D(&p, matrix);
*/	   p.x += fpen->x;
	   p.y += fpen->y;
	   p.z += fpen->z;
	   p.w = fpen->w;
	   goto edge;

	   case PATH_CLOSE:
	   et = area_close_flt(et, ras, fpen);	/* close polygon */
	   break;

	   case PATH_CLOSE_SUB:
	   if (clip3h)
	      Close_Bound_Update_Flt_3H(FB_et, et, fpen)
	   else
	      Close_Bound_Update_Flt_3D(FB_et, et, fpen)
	   break;

#ifndef SH_SMALL
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   FB_col = Apply_Cmap(ras->RAS_CMAP, (COLOR *) pptr);
	   *Get_Context(ctx, CTX_COLOR) = *((COLOR *) pptr);
	   last_col = cur_col;
	   cur_col = ((COLOR *) pptr);
	   break;
#endif /*!SH_SMALL*/

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *)pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *)pptr)->order;
	   if ((ctx->ctx_curve_form != FB_curve_form) ||
	       (ctx->ctx_curve_order != FB_curve_order))
	      FB_curve_pipe = sh_fb_curve_disp;
	   break;

	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   break;

	   UNSUPPORTED_POINTS
	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
	      "Render(sh_fb_clip_area_pipe_f3d): Illegal path item.");

	   case PATH_END:
	   area_close_flt(et, ras, fpen);	       /* close polygon */
	   return ((PATH_POINT *) NULL);
	 }
	  pptr++;
	}	/* forever */
}

#endif  /* NO_VIEW_CLIP */
