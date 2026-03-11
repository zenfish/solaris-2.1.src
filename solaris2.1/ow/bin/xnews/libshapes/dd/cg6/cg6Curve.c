#ident "@(#)cg6Curve.c	23.11 91/11/15 SHAPES/CG6 SMI"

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
 *	 @@@@  @   @  @@@@   @   @  @@@@@
 *	@      @   @  @   @  @   @  @
 *	@      @   @  @@@@   @   @  @@@@
 *	@      @   @  @   @   @ @   @
 *	 @@@@   @@@   @   @    @    @@@@@
 *
 *
 *	LEGO_CURVE - LEGO specific curve rendering routines
 *
 *	curve_2U(ctx, pptr)	 	render fract 2D curve autoload
 *	curve_2G(ctx, pptr)	 	render fract 2D curve generic
 *	curve_2C(ctx, pptr)	 	render fract 2D curve view clip
 *
 *
 **********/
#include <stdio.h>
#include <math.h>
#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "lg_SCR.h"
#include "lg_trans.h"
#include "clipTrans.h"
#include "di/clip.h"
#include "ras.h"

#define CLEAR_EXCEPTION_BIT(tec) TEC_CLR(tec, tec_CLIPCHKFMT, ((unsigned)1 << 31))

extern	Unsgn32	sh_fbc_fcol_rop[];

/*
 * Curve transform pointer
 */
static	int	(*curve_xform_func)();

/****
 *
 * curve_2U(ctx, pptr)
 * Process 2D curve control points in path.
 * Computations done in fract.
 *
 * returns:
 *   NULL = error condition (missing control points)
 *   -> after last control point in path
 *
 * Notes:
 * This routine assumes FB_pen has already been set up with
 * the screen coordinates of the pen position (first control point).
 *
 * FBC has raster offset, TEC in raster coords
 * FB_pen = screen coordinates of last control point
 * FBC[0-3] = screen coordinates
 * SCR_trans_[x,y] = raster coordinates
 * FBC raster offset is xorg, yorg, autoload enabled
 *
 ****/
static PATH_POINT *
curve_2U(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
	PATH_POINT *pptr;	/* path pointers */
{
/*     --uses--			 */
FAST	SCREEN scr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR	tec = SCR_FBC(scr);  	/* -> LEGO tec */
FAST	Sgn16	maxtype;	/* Maximum point type from transform */
	POLY_EDGE *ep = Get_Et(FB_et, ET_CUR);
	Sgn32	rop;		/* raster op save area */

	assert(SCR_ras_ofs_on(scr));
	rop = FBC_RD(tec, fbc_RASTEROP);
	maxtype = (*curve_xform_func)(scr, &pptr);
	switch (maxtype)
	  {
	   case NULL:
	   pptr = NULL;
	   break;
/*
 * Render the curve.
 * If the FBC contains a raster offset, disable it for the rendering
 * (in case the FBC is used below) and re-enable it afterwards.
 * In this case, the pen position FB_pen is in screen coordinates and
 * the TEC pen is in raster coordinates (because the transform does
 * not have the raster offset embedded).
 */
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   FBC_WAIT_WHILE_BUSY(tec);
	   FBC_ST_RASOFFXY(tec, 0, 0);
	   if (FB_rnd_curve)
	      {
		FBC_ST_ROP(tec, FBC_ROP_REG_NO_OVERLAP |
		    sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	   	RenderCurve(ctx->CTX_RASTER, ep);
	   	FBC_ST_ROP(tec, FBC_ROP_REG_OVERLAP |
		    sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	      }
      FBC_ST_RASOFFXY(tec,FB_xoff-lfloorfr(FB_xorg),FB_yoff-lfloorfr(FB_yorg));
	   FBC_ST(tec, fbc_IPOINTABSY, lfloorfr(FB_pen.y));
	   FBC_ST(tec, fbc_IPOINTABSX, lfloorfr(FB_pen.x));
	   FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	   break;

	  }
	FBC_ST(tec, fbc_RASTEROP, rop);
	return (pptr);
}

/****
 *
 * curve_2G(ctx, pptr)
 * Process 2D curve control points in path. Computations done in fract.
 *
 * returns:
 *   NULL = error condition (missing control points)
 *   -> after last control point in path
 *
 * Notes:
 * This routine assumes FB_pen has already been set up with
 * the screen coordinates of the pen position (first control point).
 *
 * SCR_ras_ofs_on clear: TEC in screen coords
 * FB_pen = screen coordinates of last control point
 * FBC[0-3] = screen coordinates
 * SCR_trans_[x,y] = screen coordinates
 * FBC raster offset 0, 0, autoload disabled
 *
 ****/
static PATH_POINT *
curve_2G(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
	PATH_POINT *pptr;	/* path pointers */
{
/*     --uses--			 */
FAST	SCREEN	scr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR	tec = SCR_FBC(scr);  /* -> LEGO tec */
FAST	Sgn16	maxtype;	/* Maximum point type from transform */
	POLY_EDGE *ep = Get_Et(FB_et, ET_CUR);
	Sgn32	rop;		/* raster op save area */

	assert(SCR_ras_ofs_on(scr) == 0);
	rop = FBC_RD(tec, fbc_RASTEROP);
	maxtype = (*curve_xform_func)(scr, &pptr);
	switch (maxtype)
	  {
	   case NULL:
	   pptr = NULL;
	   break;
/*
 * Render the curve.
 * If the FBC contains a raster offset, disable it for the rendering
 * (in case the FBC is used below) and re-enable it afterwards.
 * In this case, the pen position FB_pen is in screen coordinates and
 * the TEC pen is in raster coordinates (because the transform does
 * not have the raster offset embedded).
 */
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   FBC_WAIT_WHILE_BUSY(tec);
	   if (FB_rnd_curve)
	      {
		FBC_ST_ROP(tec, FBC_ROP_REG_NO_OVERLAP |
		    sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	   	RenderCurve(ctx->CTX_RASTER, ep);
	   	FBC_ST_ROP(tec, FBC_ROP_REG_OVERLAP |
		    sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	      }
	   FBC_ST(tec, fbc_IPOINTABSY, lfloorfr(FB_pen.y));
	   FBC_ST(tec, fbc_IPOINTABSX, lfloorfr(FB_pen.x));
	   break;

	  }
	FBC_ST(tec, fbc_RASTEROP, rop);
	return (pptr);
}

/****
 *
 *
 * xform_conic(scr, ppaddr)
 * Collect and transform a group of 2D curve control points
 * describing a conic bezier curve.
 *
 * returns:
 *   ERR = 0 = error condition (not enough control points)
 *   else type of control points (PT_CURVE_B2H)
 *
 * notes:
 * This routine assumes FB_pen has already been set up with
 * the screen coordinates of the pen position (first control point).
 *
 * Control points are processed in groups of COUNT (the curve order).
 * All control points within a group are coerced to the largest
 * floating point type. 
 *
 ****/
static
xform_conic(scr, ppaddr)
/*    --needs--			 */
FAST	LGSCR scr; 
	PATH_POINT **ppaddr;    /* -> path pointer */
{
/*    --uses--			 */
FAST	FBC_PTR	tec = SCR_FBC(scr);
FAST	PATH_POINT *pptr = *ppaddr;	/* path pointer */
FAST	POLY_EDGE *ep;
FAST	Sgn16	maxtype;	/* Maximum point type from transform */
	Sgn32   mvfmt;

	mvfmt = TEC_RD(tec, tec_MV_FORMAT);
	LOAD_FRACT(tec, SCR_data_type(scr));
	LEGO_AUTOLOAD_EN(tec);
	ep = Get_Et(FB_et, ET_CUR);
	do
	  {
/*
 * Create next edge table entry for list
 */
	   ep->xstart.i = FB_pen.x;
	   ep->ystart.i = FB_pen.y;
	   ep->edge_type = CONIC_EDGE_TYPE;
/* 
 * Process second control point. Sharpness in rational 
 * coordinate from second control point 
 */
           maxtype = Path_Item_Type(pptr);
	   ep->edge.curve_2d.w[0].i = fracti(1);
	   switch (Path_Item_Type(pptr))
	     {
	      case PT_CURVE_B2H:
	      ep->edge.curve_2d.w[0].i = (pptr + 1)->b.x;

	      case PT_CURVE_B2D:
              PT_ABS_B2D_NC(pptr, tec);
	      goto b2;

	      case PT_CURVE_F2H:
	      ep->edge.curve_2d.w[0].i = fractf((pptr + 1)->f.x);

	      case PT_CURVE_F2D:
              PT_ABS_F2D_NC(pptr, tec);
b2:	      ep->edge.curve_2d.x[0].i = fracti(FBC_RD(tec, fbc_X0));
	      ep->edge.curve_2d.y[0].i = fracti(FBC_RD(tec, fbc_Y0));
	      break;

	      default:
	      goto conic_error;
	     }
/*
 * Process third control point. Note that although this
 * code will accept a rational point for the third control
 * point, the actual rational value is ignored.
 */
	   if (Path_Item_Type(++pptr) == PT_W) ++pptr;
           maxtype |= Path_Item_Type(pptr);
	   switch (Path_Item_Type(pptr))
	     {
	      case PT_CURVE_B2D:
	      case PT_CURVE_B2H:
              PT_ABS_B2D_NC(pptr, tec);
	      goto b3;

	      case PT_CURVE_F2D:
	      case PT_CURVE_F2H:
              PT_ABS_F2D_NC(pptr, tec);
b3:	      ep->xend.i = fracti(FBC_RD(tec, fbc_X0));
	      ep->yend.i = fracti(FBC_RD(tec, fbc_Y0));
	      break;

	      default:
	      goto conic_error;
	     }
	   if (Path_Item_Type(++pptr) == PT_W) ++pptr;
	   FB_pen.x = ep->xend.i;
	   FB_pen.y = ep->yend.i;
	   Get_Et(FB_et, ET_NEDGES) += 1;
	   Next_Et(FB_et, ep); /* OOM OK - Non fatal */
	  }
	while (Point_Op(pptr) == PT_CURVE);
	*ppaddr = pptr;
	TEC_ST(tec, tec_MV_FORMAT, mvfmt);
	/* In case an exception occurs, we just clear the exception
	 * bit so that the rendering of the curve will not be affected.
	 * We are not switching to the generic pipeline for curve
	 * overflow or underflow.
	 */
	CLEAR_EXCEPTION_BIT(tec);
	return (maxtype); 

conic_error:
	*ppaddr = pptr;
	Error_Internal(SH_CURVE_MISSING, 
		       "Curve: Missing curve control points.");
	TEC_ST(tec, tec_MV_FORMAT, mvfmt);
	return (NULL);
}

/****
 *
 *
 * xform_cubic(scr, ppaddr)
 * Collect and transform a group of 2D curve control points 
 * describing a cubic bezier curve.
 *
 * returns:
 *   ERR = 0 = error condition (not enough control points)
 *   else type of control points (PT_CURVE_B2H)
 *
 * notes:
 * This routine assumes FB_pen has already been set up with
 * the screen coordinates of the pen position (first control point).
 *
 * Control points are processed in groups of three (the curve order).
 * All control points within a group are coerced to the largest
 * floating point type.
 *
 ****/
static
xform_cubic(scr, ppaddr)
/*    --needs--			 */
FAST	LGSCR scr; 
	PATH_POINT **ppaddr;    /* -> path pointer */
{
/*    --uses--			 */
FAST	FBC_PTR	tec = SCR_FBC(scr);
FAST	PATH_POINT *pptr = *ppaddr;	/* path pointer */
FAST	POLY_EDGE *ep;
FAST	Sgn16	maxtype;	/* Maximum point type from transform */
	Sgn32   mvfmt;

	maxtype = PT_CURVE_B2D;
	mvfmt = TEC_RD(tec, tec_MV_FORMAT);
	LOAD_FRACT(tec, SCR_data_type(scr));
	LEGO_AUTOLOAD_EN(tec);
	ep = Get_Et(FB_et, ET_CUR);
	do
	  {
/*
 * Create next edge table entry for list
 */
	   ep->edge_type = CUBIC_EDGE_TYPE;
	   ep->xstart.i = FB_pen.x;
	   ep->ystart.i = FB_pen.y;
/* 
 * Process second control point. 
 */
	   ep->edge.curve_2d.w[0].i = fracti(1);
	   maxtype = Path_Item_Type(pptr);
	   switch (Path_Item_Type(pptr))
	     {
	      case PT_CURVE_B2H:
	      ep->edge.curve_2d.w[0].i = (pptr + 1)->b.x;

	      case PT_CURVE_B2D:
              PT_ABS_B2D_NC(pptr, tec);
	      goto b2;

	      case PT_CURVE_F2H:
	      ep->edge.curve_2d.w[0].i = fractf((pptr + 1)->f.x);

	      case PT_CURVE_F2D:
              PT_ABS_F2D_NC(pptr, tec);
b2:	      ep->edge.curve_2d.x[0].i = fracti(FBC_RD(tec, fbc_X0));
	      ep->edge.curve_2d.y[0].i = fracti(FBC_RD(tec, fbc_Y0));
	      break;

	      default:
	      goto cubic_error;
	     }
/* 
 * Process third control point. 
 */
	   if (Path_Item_Type(++pptr) == PT_W) pptr++;
	   maxtype |= Path_Item_Type(pptr);
	   ep->edge.curve_2d.w[1].i = fracti(1);
	   switch (Path_Item_Type(pptr))
	     {
	      case PT_CURVE_B2H:
	      ep->edge.curve_2d.w[1].i = (pptr + 1)->b.x;

	      case PT_CURVE_B2D:
              PT_ABS_B2D_NC(pptr, tec);
	      goto b3;

	      case PT_CURVE_F2H:
	      ep->edge.curve_2d.w[1].i = fractf((pptr + 1)->f.x);

	      case PT_CURVE_F2D:
              PT_ABS_F2D_NC(pptr, tec);
b3:	      ep->edge.curve_2d.x[1].i = fracti(FBC_RD(tec, fbc_X0));
	      ep->edge.curve_2d.y[1].i = fracti(FBC_RD(tec, fbc_Y0));
	      break;

	      default:
	      goto cubic_error;
	     }
/*
 * Process fourth control point. 
 */
	   if (Path_Item_Type(++pptr) == PT_W) pptr++;
	   maxtype |= Path_Item_Type(pptr);
	   switch (Path_Item_Type(pptr))
	     {
	      case PT_CURVE_B2D:
	      case PT_CURVE_B2H:
              PT_ABS_B2D_NC(pptr, tec);
	      goto b4;

	      case PT_CURVE_F2D:
	      case PT_CURVE_F2H:
              PT_ABS_F2D_NC(pptr, tec);
b4:	      ep->xend.i = fracti(FBC_RD(tec, fbc_X0));
	      ep->yend.i = fracti(FBC_RD(tec, fbc_Y0));
	      break;

	      default:
	      goto cubic_error;
	     }
	   FB_pen.x = ep->xend.i;
	   FB_pen.y = ep->yend.i;
	   Get_Et(FB_et, ET_NEDGES) += 1;
	   Next_Et(FB_et, ep); /* OOM OK - Non fatal */
	   if (Path_Item_Type(++pptr) == PT_W) ++pptr;
	  }
	while (Point_Op(pptr) == PT_CURVE);
	*ppaddr = pptr;
	TEC_ST(tec, tec_MV_FORMAT, mvfmt);
	/* In case an exception occurs, we just clear the exception
	 * bit so that the rendering of the curve will not be affected.
	 * We are not switching to the generic pipeline for curve
	 * overflow or underflow.
	 */
	CLEAR_EXCEPTION_BIT(tec);
	return (maxtype); 

cubic_error:
	*ppaddr = pptr;
	Error_Internal(SH_CURVE_MISSING, 
		       "Curve: Missing curve control points.");
	TEC_ST(tec, tec_MV_FORMAT, mvfmt);
	return (NULL);

}



/****
 *
 * sh_lg_curve_pipe[] - Curve pipeline dispatch table
 *
 * curve_2U(ctx, pptr)	 	2D curve, autoload
 * curve_2G(ctx, pptr)	 	2D curve, no autoload
 * curve_2C(ctx, pptr, pen)	view clip 2D curve
 *
 * 2 1 0    curve dispatch index
 * - - - -
 * | | |___ 2D (always)		
 * | |_____ autoload		SCR_ras_ofs_on
 * |_______ view clip		FB_PIPE_CLIP (vector only)
 *
 * 2 1 0    curve transform dispatch index
 * - - - -
 * | | |___ 2D (always)		
 * | |_____ conic/cubic		FB_curve_order
 * |_______ view clip		FB_PIPE_CLIP (vector only)
 *
 ****/
static	PATH_POINT      *((*curve_pipe[])()) = {
	curve_2G,		/* Bezier 2D shape */
	NULL,
	curve_2U,		/* Bezier 2D rect */
};

static	int	     ((*curve_xform[])()) = {
	xform_conic,		/* 2D Conic Bezier */
	NULL,
	xform_cubic,		/* 2D Cubic Bezier */
};

/****
 *
 * sh_lg_curve_XXX_disp(ctx, pptr)
 * Select the curve pipeline function based on the context parameters.
 * When a path is started, all curve pipelines dispatch to here.
 * The appropriate pipeline is selected and used for the rest of the
 * curves in that path.
 *
 ****/
PATH_POINT *
sh_lg_curve_area_disp(ctx, pptr)
/*    --needs--		     */
FAST	CONTEXT	ctx;
	PATH_POINT *pptr;
{
FAST	int	disp;
FAST	RND_FUNC func;

	FB_curve_form = ctx->ctx_curve_form;
	FB_curve_order = ctx->ctx_curve_order;
	FB_rnd_curve = NULL;
	disp = FB_pipe_disp & FB_PIPE_CLIP;
	if (SCR_ras_ofs_on(ctx->CTX_RASTER->ras_screen)) disp |= 2;
	FB_curve_pipe = curve_pipe[disp & ~FB_PIPE_CLIP];
	if (FB_curve_order > 3) disp |= 2;
	else disp &= ~2;
	curve_xform_func = curve_xform[disp];
	return ((*FB_curve_pipe)(ctx, pptr));
}

PATH_POINT *
sh_lg_curve_vec_disp(ctx, pptr)
/*    --needs--		     */
FAST	CONTEXT	ctx;
	PATH_POINT *pptr;
{
FAST	int	disp;
FAST	RND_FUNC func;

	FB_curve_form = ctx->ctx_curve_form;
	FB_curve_order = ctx->ctx_curve_order;
	FB_rnd_curve =
		Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_STROKE_FUN)
		[RND_Curve];
	disp = FB_pipe_disp & FB_PIPE_CLIP;
	if (SCR_ras_ofs_on(ctx->CTX_RASTER->ras_screen)) disp |= 2;
	FB_curve_pipe = curve_pipe[disp];
	if (FB_curve_order > 3) disp |= 2;
	else disp &= ~2;
	curve_xform_func = curve_xform[disp];
	return ((*FB_curve_pipe)(ctx, pptr));
}

