#ifndef lint 
static char sccsid[] = "@(#)pipeClVec.c 23.3 91/02/26 Copyright 1988 Sun Micro";
#endif 
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	@@@@    @@@   @@@@   @@@@@   @@@  @     @   @  @@@@@   @@@
 *	@   @    @    @   @  @      @     @     @   @  @      @    
 *	@@@@     @    @@@@   @@@@   @     @     @   @  @@@@   @    
 *	@        @    @      @      @     @      @ @   @      @     
 *	@       @@@   @      @@@@@   @@@  @@@@@   @    @@@@@   @@@  
 *
 *	Pipeline Path Render Functions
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
#include "di/fb_ctx.h"
#include "di/path.h"
#include "di/fb_trans.h"
#include "di/pt_uns.h"
#include "di/clip.h"


#ifndef	NO_VIEW_CLIP
extern	PATH_POINT *sh_fb_curve_disp();

#ifdef  NO_RTM
#define ParseCurve(pen) (*FB_curve_pipe)(pptr, NULL, pen, 0, 0)

#else   /* NO_RTM */
#define ParseCurve(pen) (*FB_curve_pipe)(pptr, ctx->ctx_trans_render, pen, 0, 0)
#endif  /* NO_RTM */

#define RENDER_LINE(p1, p2, ctx, clip_func)	\
	if( clip_func(p1, p2, ctx) )		\
	  {					\
	   POINT_B2D r;				\
	   FB_pen.x = fracti(p1->x) + FB_xorg;	\
	   FB_pen.y = fracti(p1->y) + FB_yorg;	\
	   r.x = fracti(p2->x) + FB_xorg;	\
	   r.y = fracti(p2->y) + FB_yorg; 	\
	   RenderLine(ras, &r);			\
	  }


#ifdef NO_CLOSE_MOVE
#define CloseOnMove(clip_func)

#else

#define CloseOnMove(clip_func) 				\
	if (FB_hol_close == (HOL_CM | HOL_MV | HOL_ON)) \
	   RENDER_LINE(fpen, hp, ctx, clip_func)		\
	FB_hol_close |= HOL_MV

#endif /* NO_CLOSE_MOVE */


/*  
 * All the clip_vec_pipe_xxx() routines are in floating coordinates,
 * and the clipping done in Raster Space.  If the vector
 * visible, we add in the RASTER OFFSET just before calling the
 * Render Line routine to rende the line.
 */

/****
 *
 * sh_fb_clip_vec_pipe_f2d(ctx, pptr)
 * Stroke path as thin vectors, view clipped.
 * We use float coordinates throughout.
 * This same routine handles both vector and hollow cases.
 *
 ****/
PATH_POINT *
sh_fb_clip_vec_pipe_f2d(ctx, pptr)
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
local	PATH_POINT *sh_fb_clip_vec_pipe_f3d();	/* clip 3D float path */

#ifndef	NO_RTM
FAST	MTX_FLT	*matrix = (MTX_FLT *) 
		Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	Unsgn8	trans_gen = Trans_General(ctx->ctx_trans_render);
#endif

	POINT_F2D temp, float_pen, hol_move;
FAST	POINT_F2D *p = &temp;
FAST	POINT_F2D *fpen = &float_pen;   /* fpen is FB_pen in float */
FAST	POINT_F2D *hp = &hol_move;  	/* hol_fpen is FB_hol_move in float */
FAST    RASTER	ras = Get_Context(ctx, CTX_RASTER);
	
	fpen->t = PT_FLT2D;
	fpen->x = floatfr(FB_pen.x);
	fpen->y = floatfr(FB_pen.y);
	FB_clip_xminf = ctx->ctx_clip_min.f.x;
	FB_clip_yminf = ctx->ctx_clip_min.f.y;
	FB_clip_xmaxf = ctx->ctx_clip_max.f.x;
	FB_clip_ymaxf = ctx->ctx_clip_max.f.y;
	p->t = PT_FLT2D;
	--pptr;
	FOREVER switch ((++pptr)->b.t)
	{
	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	{
	 POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	 POLY_EDGE  *last_curve = Get_Et(FB_et, ET_LAST);
	 PATH_POINT *tmp;

	 tmp = ParseCurve(fpen);
	 switch ((Sgn32) tmp)
	   {
	    case NULL:			/* 3D found */
#ifndef SH_SMALL
            if (Set_Context(ctx, CTX_TYPE, CTX_3D))
	    return (sh_fb_clip_vec_pipe_f3d(ctx, pptr));
#endif
	    break;

	    case ERR:			/* error */
	    return ((PATH_POINT *) NULL);

	    default:		/* View Clip and render curves */
	    sh_clip_curve_2d(start_curve, last_curve, ctx);
	    RenderCurve(ras, last_curve->nxt);
	    pptr = tmp - 1;
	   }
	 break;
        }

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
	if (!Set_Context(ctx, CTX_TYPE, CTX_3D)) goto bad;
	return (sh_fb_clip_vec_pipe_f3d(ctx, pptr));
	break;
	
	case PT_MOVE_B2D:			/* move absolute bin 2D */
	CloseOnMove(sh_clip_vec_2d);
	fpen->x = floatfr(pptr->b.x);
	fpen->y = floatfr(pptr->b.y);
	goto moveabs;

	case PT_MOVE_F2D:			/* move absolute flt 2D */
	CloseOnMove(sh_clip_vec_2d);
	fpen->x = pptr->f.x;
	fpen->y = pptr->f.y;

moveabs:
#ifndef	NO_RTM
	if (trans_gen) XFORM_ABS_F2D(fpen, matrix);
	else SCALE_ABS_F2D(fpen, matrix);
#endif
	hp->x = fpen->x;
	hp->y = fpen->y;
	break;

	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	CloseOnMove(sh_clip_vec_2d);
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	goto moverel;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	CloseOnMove(sh_clip_vec_2d);
	p->x = pptr->f.x;
	p->y = pptr->f.y;

moverel:
#ifndef	NO_RTM
	if (trans_gen) XFORM_REL_F2D(p, matrix);
	else SCALE_REL_F2D(p, matrix);
#endif
	hp->x = (fpen->x += p->x);
	hp->y = (fpen->y += p->y);
	break;

	case PT_LINE_B2D:			/* line absolute bin 2D */
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	goto lineabs;

	case PT_LINE_F2D:			/* line absolute flt 2D */
	p->x = pptr->f.x;
	p->y = pptr->f.y;

lineabs:
#ifndef	NO_RTM
	if (trans_gen) XFORM_ABS_F2D(p, matrix);
	else SCALE_ABS_F2D(p, matrix);
#endif
line:	      
	{
/*
 * preserve pen before clip
 */
	POINT_F2D save;
	save.x = p->x;
	save.y = p->y;
	RENDER_LINE(fpen, p, ctx, sh_clip_vec_2d)
	fpen->x = save.x;
	fpen->y = save.y;
	}
	break;

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	goto linerel;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	p->x = pptr->f.x;
	p->y = pptr->f.y;

linerel:
#ifndef	NO_RTM
	if (trans_gen) XFORM_REL_F2D(p, matrix);
	else SCALE_REL_F2D(p, matrix);
#endif
	p->x += fpen->x;
	p->y += fpen->y;
	goto line;

#ifndef SH_SMALL
	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	FB_col = Apply_Cmap(ras->RAS_CMAP, (COLOR *) pptr);
	break;
#endif /*!SH_SMALL*/

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((ctx->ctx_curve_form != FB_curve_form) ||
	    (ctx->ctx_curve_order != FB_curve_order))
	   FB_curve_pipe = sh_fb_curve_disp;
	break;

	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	p->x = hp->x; p->y = hp->y;
	FB_hol_close &= ~HOL_MV;
	goto line;

	UNSUPPORTED_POINTS
	default:
bad:	Error_Internal(SH_RND_BAD_PATH,
		"Render(clip_vec_pipe_f2d): Illegal path item.");

	case PATH_END: return ((PATH_POINT *) NULL);
       }
}



/****
 *
 * sh_fb_clip_vec_pipe_f3d(ctx, pptr)
 * Stroke path as thin vectors, view clipped.
 * We use float coordinates throughout.
 * This same routine handles both vector and hollow cases.
 *
 ****/
PATH_POINT *
sh_fb_clip_vec_pipe_f3d(ctx, pptr)
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --calls--                  */
extern	Sgn32  sh_clip_vec_3d(), sh_clip_vec_3h();

#ifndef	NO_RTM
FAST	MTX_FLT	*matrix = (MTX_FLT *) 
		Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	Unsgn8	trans_gen = Trans_General(ctx->ctx_trans_render);
#endif

	POINT_F3H temp, float_pen, hol_move;
FAST	POINT_F3H *p = &temp;
FAST	POINT_F3H *fpen = &float_pen;   /* fpen is FB_pen in float */
FAST	POINT_F3H *hp = &hol_move;  	/* hol_fpen is FB_hol_move in float */
FAST    RASTER	ras = Get_Context(ctx, CTX_RASTER);
FAST	Sgn32 (*fp)();
	
	fpen->t = PT_FLT3D;
	fpen->x = floatfr(FB_pen.x);
	fpen->y = floatfr(FB_pen.y);
	fpen->z = floatfr(FB_pen.z);
	fpen->w = p->w = 1.0;
	/* For homogeneous, we will be clipping against 'W' instead
 	 * of the clipping plane, so, no need to update the FB_clip info
	 * here.
	 */
	if (! (ctx->ctx_clip_dim & CLIP_DIM_H))
	  {
	   fp = sh_clip_vec_3d;
	   FB_clip_xminf = ctx->ctx_clip_min.f.x;
	   FB_clip_yminf = ctx->ctx_clip_min.f.y;
	   FB_clip_zminf = ctx->ctx_clip_min.f.z;
	   FB_clip_xmaxf = ctx->ctx_clip_max.f.x;
	   FB_clip_ymaxf = ctx->ctx_clip_max.f.y;
	   FB_clip_zmaxf = ctx->ctx_clip_max.f.z;
	  }else
	   fp = sh_clip_vec_3h;

	p->t = PT_FLT3H;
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
	{
	 POLY_EDGE  *start_curve = Get_Et(FB_et, ET_CUR);
	 POLY_EDGE  *last_curve = Get_Et(FB_et, ET_LAST);
	 PATH_POINT *tmp;

	 if (trans_gen)
	   {
	    /* 
	     * Pen position must be in rational coordinates
	     * for curve code. Recover the pen position in 
	     * rational vdc coords from FB_p, the result
	     * of the last transform prior to rational normalization.
             */
/*	    fpen->x = FB_p.f.x;
	    fpen->y = FB_p.f.y;
	    fpen->z = FB_p.f.z;
	    fpen->w = FB_p.f.w;
*/	   }
	 else fpen->w = 1.0;
	 tmp = ParseCurve(fpen);
	 switch ((Sgn32) tmp)
	   {
	    case ERR:			/* error */
	    return ((PATH_POINT *) NULL);

	    default:		/* View Clip and render curves */
	    if (!(ctx->ctx_clip_dim & CLIP_DIM_H))
	      sh_clip_curve_3d(start_curve, last_curve, ctx);
	    else 
	      sh_clip_curve_3h(start_curve, last_curve, ctx);
	    RenderCurve(ras, last_curve->nxt);
	    pptr = tmp - 1;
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
	break;

	case PT_MOVE_B3D:			/* move absolute bin 3D */
	CloseOnMove(fp);
	fpen->x = floatfr(pptr->b.x);
	fpen->y = floatfr(pptr->b.y);
	fpen->z = floatfr(pptr->b.z);
	fpen->w = 1.0;
	goto ma;

	case PT_MOVE_B2D:			/* move absolute bin 2D */
	CloseOnMove(fp);
	fpen->x = floatfr(pptr->b.x);
	fpen->y = floatfr(pptr->b.y);
	fpen->w = 1.0;
	goto ma;

	case PT_MOVE_F3D:			/* move absolute flt 3D */
	CloseOnMove(fp);
	fpen->x = pptr->f.x;
	fpen->y = pptr->f.y;
	fpen->z = pptr->f.z;
	fpen->w = 1.0;
	goto ma;

	case PT_MOVE_F2D:			/* move absolute flt 2D */
	CloseOnMove(fp);
	fpen->x = pptr->f.x;
	fpen->y = pptr->f.y;
	fpen->w = 1.0;
ma:
/*#ifndef	NO_RTM
	if (trans_gen) XFORM_ABS_F3H(fpen, matrix);
	else SCALE_ABS_F3D(fpen, matrix);
#endif
*/	hp->x = fpen->x;
	hp->y = fpen->y;
	hp->z = fpen->z;
	hp->w = fpen->w;
	break;

	case PT_MOVEREL_B3D:		/* move relative bin 3D */
	CloseOnMove(fp);
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	p->z = floatfr(pptr->b.z);
	p->w = 0;
	goto mr;

	case PT_MOVEREL_B2D:		/* move relative bin 2D */
	CloseOnMove(fp);
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	p->w = 0;
	goto mr;

	case PT_MOVEREL_F3D:		/* move relative flt 3D */
	CloseOnMove(fp);
	p->x = pptr->f.x;
	p->y = pptr->f.y;
	p->z = pptr->f.z;
	p->w = 0;
	goto mr;

	case PT_MOVEREL_F2D:		/* move relative flt 2D */
	CloseOnMove(fp);
	p->x = pptr->f.x;
	p->y = pptr->f.y;
	p->w = 0;
mr:
#ifndef	NO_RTM
	if (trans_gen) XFORM_REL_F3H(p, matrix);
	else SCALE_REL_F3D(p, matrix);
#endif
	hp->x = (fpen->x += p->x);
	hp->y = (fpen->y += p->y);
	hp->z = (fpen->z += p->z);
	hp->w = fpen->w;
	break;


	case PT_LINE_B3D:			/* line absolute bin 3D */
	p->z = floatfr(pptr->b.z);

	case PT_LINE_B2D:			/* line absolute bin 2D */
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	p->w =  1.0;
	goto la;

	case PT_LINE_F3D:			/* line absolute flt 3D */
	p->z = pptr->f.z;

	case PT_LINE_F2D:			/* line absolute flt 2D */
	p->x = pptr->f.x;
	p->y = pptr->f.y;
	p->w =  1.0;

la:
/*#ifndef	NO_RTM
	if (trans_gen) XFORM_ABS_F3H(p, matrix);
	else SCALE_ABS_F3D(p, matrix);
#endif
*/
line:	      
	{
/*
 * preserve pen before clip
 */
	POINT_F3H save;
	save.x = p->x;
	save.y = p->y;
	save.z = p->z;
	save.w = p->w;
	RENDER_LINE(fpen, p, ctx, fp)
	fpen->x = save.x;
	fpen->y = save.y;
	fpen->z = save.z;
	fpen->w = save.w;
	}
	break;

	case PT_LINEREL_B3D:		/* line relative bin 3D */
	p->z = floatfr(pptr->b.z);

	case PT_LINEREL_B2D:		/* line relative bin 2D */
	p->x = floatfr(pptr->b.x);
	p->y = floatfr(pptr->b.y);
	p->w = 0;
	goto lr;


	case PT_LINEREL_F3D:		/* line relative flt 3D */
	p->z = pptr->f.z;

	case PT_LINEREL_F2D:		/* line relative flt 2D */
	p->x = pptr->f.x;
	p->y = pptr->f.y;
	p->w = 0;

lr:
#ifndef	NO_RTM
	if (trans_gen) XFORM_REL_F3H(p, matrix);
	else SCALE_REL_F3D(p, matrix);
#endif
	p->x += fpen->x;
	p->y += fpen->y;
	p->z += fpen->z;
	p->w = fpen->w;
	goto line;

	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	p->x = hp->x;  p->y = hp->y;  p->z = hp->z;  p->w = hp->w;
	FB_hol_close &= ~HOL_MV;
	goto line;

#ifndef SH_SMALL
	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
	FB_col = Apply_Cmap(ras->RAS_CMAP, (COLOR *) pptr);
	break;
#endif /*!SH_SMALL*/

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((ctx->ctx_curve_form != FB_curve_form) ||
	    (ctx->ctx_curve_order != FB_curve_order))
	   FB_curve_pipe = sh_fb_curve_disp;
	break;

	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	break;

	UNSUPPORTED_POINTS
	default:
bad:	Error_Internal(SH_RND_BAD_PATH,
		"Render(fb_clip_vec_pipe_f3d): Illegal path item.");

	case PATH_END: return ((PATH_POINT *) NULL);
       }
}

#endif	/* NO_VIEW_CLIP */
