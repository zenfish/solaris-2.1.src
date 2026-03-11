#ident "@(#)pipeCurve.c	23.10 91/11/15 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@   @@@@   @@@@@   @@@   @   @  @@@@   @   @  @@@@@
 *	@   @    @    @   @  @      @      @   @  @   @  @   @  @
 *	@@@@     @    @@@@   @@@@   @      @   @  @@@@   @   @  @@@@
 *	@        @    @      @      @      @   @  @  @    @ @   @
 *	@       @@@   @      @@@@@   @@@    @@@   @   @    @    @@@@@
 *
 *	FB specific curve pipelines and rendering routines
 *
 * 	The following routines are found in this file:
 *
 *	sh_fb_render_curve_2d	render a list of curves from an edge table
 *	sh_fb_edge_curve_2d	create the pixel descriptions for a
 *				list of edge table curve entries.
 *
 *	conic_tr_b2d		parse conics from a path and create
 *				fract edge table entries.
 *	conic_b2d		parse conics from a path, transform the
 *				points and create fract edge table entries.
 *	cubic_tr_b2d	 	parse cubic beziers from a path
 *				and create fract edge table entries.
 *	cubic_b2d		parse cubic beziers from a path, transform 
 *				points and create fract edge table entries.
 *	cubic_bspline_b2d	parse cubic bsplines from a path, 
 *				transform the points and create fract 
 *				edge table entries.
 *	conic_f2d		parse conics from a path, transform the
 *				points and create float edge table entries.
 *	cubic_f2d		parse conics from a path, transform the
 *				points and create fract edge table entries
 *	cubic_bspline_f2d	parse conics from a path, 
 *				transform the points and create float 
 *				edge table entries.
 *
 ****/
#include <math.h>
#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "di/fb_render.h"
#include "di/fb_trans.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"

#ifdef NEWSHAPE
#undef fractf
#define fractf(x) (x)
#undef frfloor
#define frfloor(x) (floor(x))

#endif /* NEWSHAPE */

/****
 *
 * sh_fb_render_curve_2d(ras, et)
 * Render curve specified in global edge table
 *
 ****/
void
sh_fb_render_curve_2d(ras, et)
/*    --needs--			 */
	RASTER	ras;		/* destination raster */
	POLY_EDGE *et;		/* Start of curve control points */
{
/*     --calls--		 */
extern	SHAPE	sh_Edge_Ellipse();
/*     --uses--			 */
extern	SHAPE	sh_shape_temp1;
	POLY_EDGE *next;
	POINT_2H save_pen;
	CTX_line_cap save_cap;

/*
 * Convert curve control points into pixel description. 
 * Although the Curve rendering code will accept a linked 
 * list of curves, this loop only passes a single
 * curve at a time to the rendering code. Tests have
 * shown that the paging overhead associated with 
 * rendering many curves and thus allocating many
 * shapes's is greater than the subroutine
 * overhead incurred by this approach. 
 */
	save_cap = Get_Context(FB_ctx, CTX_LINE_CAP);
	Set_Context(FB_ctx, CTX_LINE_CAP, CTX_CAP_NOTLAST);
	save_pen = FB_pen;

	End_Et(FB_et);

	/* check for circles */
	if ((Get_Et(FB_et, ET_NEDGES) == 4) &&
	    (et->edge_type == CONIC_EDGE_TYPE) && 
	    ((et+1)->edge_type == CONIC_EDGE_TYPE) &&
	    ((et+2)->edge_type == CONIC_EDGE_TYPE) &&
	    ((et+3)->edge_type == CONIC_EDGE_TYPE)) 
	  {
	   SHAPE shape;
	   shape = sh_Edge_Ellipse(NULL, Get_Et(FB_et, ET_START));
	   switch ((int) shape)
	   {
	    default:
	       {
		SHAPE clip_shape = Get_Raster(ras, ras_clip_shape);
		if (Get_Shape(shape, SHAPE_EMPTY))
			goto cleanup;
        	if (Get_Shape(clip_shape, SHAPE_RECT) &&
		    Get_Shape(clip_shape,SHAPE_XMIN) <=
		    Get_Shape(shape,SHAPE_XMIN) &&
		    Get_Shape(clip_shape,SHAPE_XMAX) >=
		    Get_Shape(shape,SHAPE_XMAX) &&
		    Get_Shape(clip_shape,SHAPE_YMIN) <=
		    Get_Shape(shape,SHAPE_YMIN) &&
		    Get_Shape(clip_shape,SHAPE_YMAX) >=
		    Get_Shape(shape,SHAPE_YMAX) )
		   RenderShape(ras, FB_attrs, shape); 
		else
		   RenderShape(ras, FB_attrs, 
			   Intersect_Shape(shape, clip_shape, sh_shape_temp1));
		   Destroy_Shape(shape);
	       }
	    case ERR:
		goto cleanup;
	    case NULL:
		break;
	   }
	  }

	while (et)
	  {
/* 
 * Break chain to prevent rendering code 
 * from rendering entire chain.
 */
	   next = et->nxt;
	   et->nxt = NULL;
	   Set_Et(FB_et, ET_LAST, et);
	   if (et->edge_type & CURVE_EDGE_TYPE)
	     {
	      if (et->edge_type & CONIC_EDGE_TYPE) sh_render_conic(et, 0);
	      else sh_render_cubic(et);
	     }
/*
 * Terminate ET sub-chain
 */
	      End_Et(FB_et);
/* 
 * Now render curve outline
 */
	   while (et)
	     {
	      if (et->edge_type & SHAPE_EDGE_TYPE)
	        {
	         if (et->edge.curve_2d.shape) 
		   {
		    SHAPE clip_shape = Get_Raster(ras, ras_clip_shape);
		    if (Get_Shape(et->edge.curve_2d.shape, SHAPE_EMPTY))
			continue;
        	    if (Get_Shape(clip_shape, SHAPE_RECT) &&
			Get_Shape(clip_shape,SHAPE_XMIN) <=
			Get_Shape(et->edge.curve_2d.shape,SHAPE_XMIN) &&
			Get_Shape(clip_shape,SHAPE_XMAX) >=
			Get_Shape(et->edge.curve_2d.shape,SHAPE_XMAX) &&
			Get_Shape(clip_shape,SHAPE_YMIN) <=
			Get_Shape(et->edge.curve_2d.shape,SHAPE_YMIN) &&
			Get_Shape(clip_shape,SHAPE_YMAX) >=
			Get_Shape(et->edge.curve_2d.shape,SHAPE_YMAX) )
		       RenderShape(ras, FB_attrs, et->edge.curve_2d.shape); 
		    else
		       RenderShape(ras, FB_attrs, 
			   Intersect_Shape(et->edge.curve_2d.shape,
				       clip_shape, sh_shape_temp1));
		    Destroy_Shape(et->edge.curve_2d.shape);
		   }
	        }
	      else
	        {
	         POINT_2D r;

	         assert((et->edge_type & EDGE_TYPE_FLT)==NULL);
		 FB_pen.x = et->xstart.i;
		 FB_pen.y = et->ystart.i;
		 r.x = et->xend.i;
		 r.y = et->yend.i;
	         RenderLine(ras, &r);
	        }
	      et = et->nxt;
	     }
	   et = next;
	  }

/*
 * A little cleanup action
 */
cleanup:
	FB_pen = save_pen;
	Set_Context(FB_ctx, CTX_LINE_CAP, save_cap);
	Clear_Et(FB_et);

}

/****
 *
 * sh_fb_edge_curve_2d(ras, et)
 * Render curve specified in global edge table
 *
 ****/
void
sh_fb_edge_curve_2d(ras, et)
/*    --needs--			 */
	RASTER	ras;		/* destination raster */
	POLY_EDGE *et;		/* Start of curve control points */
{

/*
 * Convert curve control points into pixel description. 
 */
	if (et->edge_type & CONIC_EDGE_TYPE) sh_render_conic(et, 0);
	else sh_render_cubic(et);
}

/****
 *
 * conic_tr_b2d(ppaddr, trans, pen, xorg, yorg)
 *
 * Process control points for conic curves from
 * a path. Translation only.
 *
 * returns:
 *   ERR = error condition (not enough control points)
 *   1   = last complete control point set
 *
 ****/
static PATH_POINT *
conic_tr_b2d(ppaddr, trans, pen, xorg, yorg)
/*    --needs--			 */
	PATH_POINT *ppaddr; /* -> path pointer */
	TRANSFORM trans;    /* transform - not used; for compatibility only */
	POINT_2H *pen;	    /* current pen position */
	/*
	* FB_xorg and FB_yorg xorg and yorg  are integers for 
	* NeWSPlate #NEWSHAPE
	*/
	fract xorg, yorg;   /* raster base offset */
{

/*    --uses--			 */
FAST	PATH_POINT *pptr = ppaddr;	/* path pointer */
FAST	POLY_EDGE *et;

	et = Get_Et(FB_et, ET_CUR);
	do
	  {
/*
 * Create next edge table entry for list
 */
	   et->xstart.i = frfloor(pen->x);
	   et->ystart.i = frfloor(pen->y);
	   et->edge_type = CONIC_EDGE_TYPE;

/* 
 * Process second control point. Sharpness in rational 
 * coordinate from second control point 
 */
#ifndef NEWSHAPE
	   if (Path_Item_Type(pptr) ==  PT_CURVE_B2H)
	     {
	      et->edge.curve_2d.x[0].i = frfloor(pptr->b.x + xorg);
	      et->edge.curve_2d.y[0].i = frfloor(pptr->b.y + yorg);
	      et->edge.curve_2d.w[0].i = (pptr+1)->b.x;
	     }
	   else 
#endif /* NEWSHAPE */
	     if (Path_Item_Type(pptr) ==  PT_CURVE_F2H)
	     {
	      et->edge.curve_2d.x[0].i = fractf(pptr->f.x) + xorg;
	      et->edge.curve_2d.y[0].i = fractf(pptr->f.y) + yorg;
	      et->edge.curve_2d.w[0].i = fractf((pptr+1)->f.x);
	     }
	   else goto conic_error;
	   pptr+=2;

/*
 * Process third control point. Note that although this
 * code will accept a rational point for the third control
 * point, the actual rational value is ignored.
 */
#ifndef NEWSHAPE
	   if (Path_Item_Type(pptr) ==  PT_CURVE_B2D)
	     {
	      pen->x = et->xend.i = frfloor(pptr->b.x + xorg);
	      pen->y = et->yend.i = frfloor(pptr->b.y + yorg);
	     }
	   else if (Path_Item_Type(pptr) ==  PT_CURVE_B2H)
	     {
	      pen->x = et->xend.i = frfloor(pptr->b.x + xorg);
	      pen->y = et->yend.i = frfloor(pptr->b.y + yorg);
	      pptr++;
	     }
	   else 
#endif /* NEWSHAPE */
	     if (Path_Item_Type(pptr) ==  PT_CURVE_F2D)
	     {
	      pen->x = et->xend.i = fractf(pptr->f.x) + xorg;
	      pen->y = et->yend.i = fractf(pptr->f.y) + yorg;
	     }
	   else if (Path_Item_Type(pptr) ==  PT_CURVE_F2H)
	     {
	      pen->x = et->xend.i = fractf(pptr->f.x) + xorg;
	      pen->y = et->yend.i = fractf(pptr->f.y) + yorg;
	      pptr++;
	     }
	   else goto conic_error;
	   Get_Et(FB_et, ET_NEDGES) += 1;
	   Next_Et(FB_et, et);

	  }
	while (Point_Op(++pptr) == PT_CURVE);

	ppaddr = pptr;
	return (ppaddr);

conic_error:
	ppaddr = pptr;
	Error_Internal(SH_CURVE_MISSING, 
		       "Curve: Missing curve control points.");
	return ((PATH_POINT *)ERR);

}

/****
 *
 * cubic_tr_b2d(ctx, ppaddr, pen, xorg, yorg)
 *
 * Process control points for cubic bezier curves from
 * a path. Translation only.
 *
 * returns:
 *   ERR = error condition (not enough control points)
 *   1   = last complete control point set
 *
 ****/
static PATH_POINT *
cubic_tr_b2d(ppaddr, trans, pen, xorg, yorg)
/*    --needs--			 */
	PATH_POINT *ppaddr; /* -> path pointer */
	TRANSFORM trans;    /* transform - not used; for compatibility only */
	POINT_2H *pen;	    /* current pen position */
	/*
	* FB_xorg and FB_yorg xorg and yorg  are integers for 
	* NeWSPlate #NEWSHAPE
	*/
	fract xorg, yorg;   /* raster base offset */
{

/*    --uses--			 */
FAST	PATH_POINT *pptr = ppaddr;	/* path pointer */
FAST	POLY_EDGE *et;

	et = Get_Et(FB_et, ET_CUR);
	do
	  {
/*
 * Create next edge table entry
 */
	   et->xstart.i = pen->x;
	   et->ystart.i = pen->y;
	   et->edge_type = CUBIC_EDGE_TYPE;

/* 
 * Process second control point. 
 */
#ifndef NEWSHAPE
	   if (Path_Item_Type(pptr) ==  PT_CURVE_B2D)
	     {
	      et->edge.curve_2d.x[0].i = pptr->b.x + xorg;
	      et->edge.curve_2d.y[0].i = pptr->b.y + yorg;
	     }
	   else 
#endif /* NEWSHAPE */
	     if (Path_Item_Type(pptr) ==  PT_CURVE_F2D)
	     {
	      et->edge.curve_2d.x[0].i = fractf(pptr->f.x) + xorg;
	      et->edge.curve_2d.y[0].i = fractf(pptr->f.y) + yorg;
	     }
	   else goto cubic_error;
	   pptr++;

/* 
 * Process third control point. 
 */
#ifndef NEWSHAPE
	   if (Path_Item_Type(pptr) ==  PT_CURVE_B2D)
	     {
	      et->edge.curve_2d.x[1].i = pptr->b.x + xorg;
	      et->edge.curve_2d.y[1].i = pptr->b.y + yorg;
	     }
	   else 
#endif /* NEWSHAPE */
	     if (Path_Item_Type(pptr) ==  PT_CURVE_F2D)
	     {
	      et->edge.curve_2d.x[1].i = fractf(pptr->f.x) + xorg;
	      et->edge.curve_2d.y[1].i = fractf(pptr->f.y) + yorg;
	     }
	   else goto cubic_error;
	   pptr++;

/*
 * Process fourth control point.
 */
#ifndef NEWSHAPE
	   if (Path_Item_Type(pptr) ==  PT_CURVE_B2D)
	     {
	      pen->x = et->xend.i = pptr->b.x + xorg;
	      pen->y = et->yend.i = pptr->b.y + yorg;
	     }
	   else 
#endif /* NEWSHAPE */
	     if (Path_Item_Type(pptr) ==  PT_CURVE_F2D)
	     {
	      pen->x = et->xend.i = fractf(pptr->f.x) + xorg;
	      pen->y = et->yend.i = fractf(pptr->f.y) + yorg;
	     }
	   else goto cubic_error;
	   Get_Et(FB_et, ET_NEDGES) += 1;
	   Next_Et(FB_et, et);

	  }
	while (Point_Op(++pptr) == PT_CURVE);

	ppaddr = pptr;
	return (ppaddr);

cubic_error:
	ppaddr = pptr;
	Error_Internal(SH_CURVE_MISSING, 
		       "Curve: Missing curve control points.");
	return ((PATH_POINT *)ERR);

}

/****
 *
 * sh_fb_curve_disp(ppaddr, trans, pen, xorg, yorg)
 * Select the curve pipeline function based on the context and
 * transform parameters. When a path is started, all curve pipelines
 * dispatch to here. The appropriate pipeline is selected and used
 * for the rest of the curves in that path.
 *
 ****/
PATH_POINT *
sh_fb_curve_disp(ppaddr, trans, pen, xorg, yorg)
/*    --needs--		     */
	PATH_POINT *ppaddr; /* -> path pointer */
	TRANSFORM trans;    /* transform - not used; for compatibility only */
	POINT_2H *pen;	    /* current pen position */
	/*
	* FB_xorg and FB_yorg xorg and yorg  are integers for 
	* NeWSPlate #NEWSHAPE
	*/
	fract xorg, yorg;   /* raster base offset */
{
FAST	CONTEXT	ctx;

	if (ctx = FB_ctx)
	  {
	   FAST RND_FUNC *func;

	   FB_curve_form = ctx->ctx_curve_form;
	   FB_curve_order = ctx->ctx_curve_order;
	   func = Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_STROKE_FUN);
	   FB_rnd_curve = ((RND_FUNC *) func) [RND_Curve];
	  }
	if (FB_curve_order > 3) FB_curve_pipe = cubic_tr_b2d;
	else FB_curve_pipe = conic_tr_b2d;
	return ((*FB_curve_pipe)(ppaddr, trans, pen, xorg, yorg));
}
