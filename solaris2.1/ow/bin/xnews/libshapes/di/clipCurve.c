#ifndef lint
static char sccsid[] = "@(#)clipCurve.c 1.8 89/04/18 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	 @@@  @      @@@  @@@@   @@@@@  @   @  @@@@  @   @  @@@@@
 *	@     @       @   @   @  @      @   @  @  @  @   @  @
 *	@     @       @   @@@@   @      @   @  @@@@   @ @   @@@@
 *	@     @       @   @      @      @   @  @ @    @ @   @
 *	 @@@  @@@@@  @@@  @      @@@@@  @@@@@  @  @    @    @@@@@
 *
 * Curve clipping to context view volume/area. 2D context view
 * area clipping is based on the Cohen - Sutherland vector clip
 * algorithm
 *
 ****/

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_TRANS.h"
#include "di/fb_render.h"
#include "di/clip.h"

#define CLIP_BORDER	10
#define CLIP_BORDER_H	0.05

#ifndef	NO_VIEW_CLIP
/****
 *
 *  sh_clip_curve_2d(et, last_et, ctx)
 *
 *  Clip a list of curves pointed contained in a list
 *  of edge table entries. The curves are clipped against
 *  a rectangular area specified by the global values
 *  FB_clip_{xmin,ymin,xmax,ymax}f
 *
 ****/
void
sh_clip_curve_2d (et, last_et, ctx)
/*    --needs--                  */
FAST	POLY_EDGE *et;
        POLY_EDGE *last_et;		/* Edge preceeding start edge */
	CONTEXT	ctx;			/* rendering context */
{
/*     --calls--                  */
	Sgn32	clip_curve_3d();

/*     --uses--                  */
	CTX_clip_planes	cp = FB_clip_planes & ~(CLIP_BACK | CLIP_FRONT);
	POINT_F2D p1, p2;
	Sgn32	oc;
/*
 * Terminate edge table chain. 
 */
	(Get_Et(FB_et, ET_LAST))->nxt = NULL;

/*
 * View clip a list of curves.
 * The maxima and minima of the control points for each 
 * curve are compared against the bounding volume of the
 * view cilp region. The curve is either accepted, rejected
 * or subdivided according to whether the control points
 * are completly within, outside or straddling the view
 * clipping boundary.
 */
	while (et && (et->edge_type & CURVE_EDGE_TYPE))
	  {
	   switch (oc = clip_curve_3d(et, cp))
	    {
	     case CLIP_ACCEPT:
/*
 * Convert to fract for rendering. 
 * Add raster offset to convert to screen coordinates.
 * Proceed to next edge 
 */
	       et->xstart.i = fracti(et->xstart.f) + FB_xorg;
	       et->ystart.i = fracti(et->ystart.f) + FB_yorg;
	       et->edge.curve_2d.x[0].i = fracti(et->edge.curve_2d.x[0].f) + FB_xorg; 
	       et->edge.curve_2d.y[0].i = fracti(et->edge.curve_2d.y[0].f) + FB_yorg;
	       if (et->edge_type & CONIC_EDGE_TYPE)
		 {
		  et->edge.curve_2d.w[0].i = fracti(et->edge.curve_2d.w[0].f);
		 }
	       else
		 {
		  et->edge.curve_2d.x[1].i = fracti(et->edge.curve_2d.x[1].f) + FB_xorg; 
		  et->edge.curve_2d.y[1].i = fracti(et->edge.curve_2d.y[1].f) + FB_yorg;
		 }
	       et->xend.i = fracti(et->xend.f) + FB_xorg;
	       et->yend.i = fracti(et->yend.f) + FB_yorg;
	       et->edge_type &= ~EDGE_TYPE_FLT;

	       last_et = et;
	       et = et->nxt;
	       break;

	     case CLIP_REJECT:
		/* Remove edge from linked list and proceed to next edge */
	       last_et->nxt = et->nxt;
	       et = last_et->nxt;
	       break;

	     default:
		/* Convert curve to vectors and clip vectors */
		p1.t = PT_FLT2D;
		p1.x = et->xstart.f;	p1.y = et->ystart.f;
		p2.t = PT_FLT2D;
		p2.x = et->xend.f;	p2.y = et->yend.f;
		sh_clip_vec_2d(&p1, &p2, ctx);
		et->edge_type = LINE_EDGE_TYPE | EDGE_TYPE_FLT;
		et->xstart.f = p1.x + floatfr(FB_xorg);
		et->ystart.f = p1.y + floatfr(FB_yorg);
		et->xend.f = p2.x + floatfr(FB_xorg);
		et->yend.f = p2.y + floatfr(FB_yorg);
		last_et = et;
		et = et->nxt;
		break;
	    }
	  }

/*
 * Reset the last edge table entry next pointer to the end of the chain.
 */
	(Get_Et(FB_et, ET_LAST))->nxt = Get_Et(FB_et, ET_CUR);

}

/****
 *
 *  sh_edge_clip_curve_2d(et, last_et, ctx)
 *
 *  Clip a list of curves pointed contained in a list
 *  of edge table entries. Clipped edges are connected
 *  to preserve a closed boundary for polygon filling.
 *
 *  The curves are clipped against
 *  a rectangular area specified by the global values
 *  FB_clip_{xmin,ymin,xmax,ymax}f
 *
 * NOTE: returns the edge PRIOR to the last clipped edge.
 *
 ****/
POLY_EDGE *
sh_edge_clip_curve_2d (et, last_et, ctx)
/*    --needs--                  */
FAST	POLY_EDGE *et;			/* Pointer to start of curve list */
        POLY_EDGE *last_et;		/* Edge preceeding start edge */
	CONTEXT ctx;			/* rendering context */
{
/*     --calls--                  */
	Sgn32	clip_curve_3d();

/*     --uses--                  */
	CTX_clip_planes	cp = FB_clip_planes & ~(CLIP_BACK | CLIP_FRONT);
	POINT_F2D p1, p2;
	Sgn32	oc;

/*
 * View clip a list of curves.
 * The maxima and minima of the control points for each 
 * curve are compared against the bounding volume of the
 * view clip region. The curve is either accepted, rejected
 * or subdivided according to whether the control points
 * are completly within, outside or straddling the view
 * clipping boundary.
 */
	while (et && (et->edge_type & CURVE_EDGE_TYPE))
	  {
	   switch (oc = clip_curve_3d(et, cp))
	    {
	     case CLIP_ACCEPT:
		/* Proceed to next edge */
	       last_et = et;
	       et = et->nxt;
	       break;

	     case CLIP_REJECT:
		/* Remove edge from linked list and proceed to next edge */
	       last_et->nxt = et->nxt;
	       et = last_et->nxt;
	       break;

	     default:
		/* Return on clipped edge to line clipper */
		et->edge_type = LINE_EDGE_TYPE | EDGE_TYPE_FLT;
		break;
	    }
	  }

	return(et);
}

/****
 *
 *  sh_clip_curve_3d(et, last_et, ctx)
 *
 *  Clip a list of curves pointed contained in a list
 *  of edge table entries. The curves are clipped against
 *  a rectangular area specified by the global values
 *  FB_clip_{xmin,ymin,xmax,ymax}f
 *
 ****/
void
sh_clip_curve_3d (et, last_et, ctx)
/*    --needs--                  */
FAST	POLY_EDGE *et;
        POLY_EDGE *last_et;		/* Edge preceeding start edge */
	CONTEXT	ctx;			/* rendering context */
{
/*     --calls--                  */
	Sgn32	clip_curve_3d();
	double	sqrt();

/*     --uses--                  */
	CTX_clip_planes	cp = FB_clip_planes;
	Sgn32	oc;
	POINT_F3D p1, p2;
/*
 * Terminate edge table chain. 
 */
	(Get_Et(FB_et, ET_LAST))->nxt = NULL;

/*
 * View clip a list of curves.
 * The maxima and minima of the control points for each 
 * curve are compared against the bounding volume of the
 * view cilp region. The curve is either accepted, rejected
 * or subdivided according to whether the control points
 * are completly within, outside or straddling the view
 * clipping boundary.
 */
	while (et && (et->edge_type & CURVE_EDGE_TYPE))
	  {
	   switch (oc = clip_curve_3d(et, cp))
	    {
	     case CLIP_ACCEPT:
/*
 * Convert to fract for rendering. 
 * Add raster offset to convert to screen coordinates.
 * Note that z's are ignored since they are not used during rendering.
 * Proceed to next edge 
 */
	       if (et->edge_type & EDGE_TYPE_RATIONAL)
		 {
		  if (et->edge_type & CONIC_EDGE_TYPE)
                    {
		     if ((et->wstart.f == 1.0) && (et->wend.f == 1.0))
                      {
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                      }
                     else
                      {
                       et->xstart.f /= et->wstart.f;
                       et->ystart.f /= et->wstart.f;
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.w[0].f = et->edge.curve_3d.w[0].f/sqrt(et->wstart.f * et->wend.f);
                       et->xend.f /= et->wend.f;
                       et->yend.f /= et->wend.f;
                      }
                    }
		  else
                    {
		     if (et->wstart.f != 1.0)
                      {
                       et->xstart.f /= et->wstart.f;
                       et->ystart.f /= et->wstart.f;
                      }
		     if (et->edge.curve_3d.w[0].f != 1.0)
                      {
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                      }
		     if (et->edge.curve_3d.w[1].f != 1.0)
                      {
                       et->edge.curve_3d.x[1].f /= et->edge.curve_3d.w[1].f;
                       et->edge.curve_3d.y[1].f /= et->edge.curve_3d.w[1].f;
                      }
		     if (et->wend.f != 1.0)
                      {
                       et->xend.f /= et->wend.f;
                       et->yend.f /= et->wend.f;
                      }
                    }
                   et->edge_type &= ~EDGE_TYPE_RATIONAL;
                 }

	       et->xstart.i = fracti(et->xstart.f) + FB_xorg;
	       et->ystart.i = fracti(et->ystart.f) + FB_yorg;
	       et->edge.curve_3d.x[0].i = fracti(et->edge.curve_3d.x[0].f) + FB_xorg; 
	       et->edge.curve_3d.y[0].i = fracti(et->edge.curve_3d.y[0].f) + FB_yorg;
	       if (et->edge_type & CONIC_EDGE_TYPE)
		 {
		  et->edge.curve_3d.w[0].i = fracti(et->edge.curve_3d.w[0].f);
		 }
	       else
		 {
		  et->edge.curve_3d.x[1].i = fracti(et->edge.curve_3d.x[1].f) + FB_xorg; 
		  et->edge.curve_3d.y[1].i = fracti(et->edge.curve_3d.y[1].f) + FB_yorg;
		 }
	       et->xend.i = fracti(et->xend.f) + FB_xorg;
	       et->yend.i = fracti(et->yend.f) + FB_yorg;
	       et->edge_type &= ~EDGE_TYPE_FLT;

	       last_et = et;
	       et = et->nxt;
	       break;

	     case CLIP_REJECT:
		/* Remove edge from linked list and proceed to next edge */
	       last_et->nxt = et->nxt;
	       et = last_et->nxt;
	       break;

	     default:
		/* Convert curve to vectors and clip vectors */
		p1.t = PT_FLT3D;
		p2.t = PT_FLT3D;
		if (et->edge_type & EDGE_TYPE_RATIONAL)
		 {
		  if (et->wstart.f == 1.0)
                    {
		     p1.x = et->xstart.f;
		     p1.y = et->ystart.f;
		     p1.z = et->zstart.f;
                    }
                  else
                    {
		     p1.x = et->xstart.f/et->wstart.f;
		     p1.y = et->ystart.f/et->wstart.f;
		     p1.z = et->zstart.f/et->wstart.f;
                    }
		  if (et->wend.f == 1.0)
                    {
		     p2.x = et->xend.f;
		     p2.y = et->yend.f;
		     p2.z = et->zend.f;
                    }
                  else
                    {
		     p2.x = et->xend.f/et->wend.f;
		     p2.y = et->yend.f/et->wend.f;
		     p2.z = et->zend.f/et->wend.f;
                    }
		 }
		else
		 {
		  p1.x = et->xstart.f; p1.y = et->ystart.f; p1.z = et->zstart.f;
		  p2.x = et->xend.f;   p2.y = et->yend.f;   p2.z = et->zend.f;
		 }
		sh_clip_vec_3d(&p1, &p2, ctx);
		et->edge_type = LINE_EDGE_TYPE | EDGE_TYPE_FLT;
		et->xstart.f = p1.x + floatfr(FB_xorg);
		et->ystart.f = p1.y + floatfr(FB_yorg);
		et->zstart.f = p1.z;
		et->xend.f = p2.x + floatfr(FB_xorg);
		et->yend.f = p2.y + floatfr(FB_yorg);
		et->zend.f = p2.z;
		last_et = et;
		et = et->nxt;
		break;
	    }
	  }

/*
 * Reset the last edge table entry next pointer to the end of the chain.
 */
	(Get_Et(FB_et, ET_LAST))->nxt = Get_Et(FB_et, ET_CUR);

}

/****
 *
 *  sh_edge_clip_curve_3d(et, last_et, ctx)
 *
 *  Clip a list of curves pointed contained in a list
 *  of edge table entries. Clipped edges are connected
 *  to preserve a closed boundary for polygon filling.
 *
 *  The curves are clipped against
 *  a rectangular area specified by the global values
 *  FB_clip_{xmin,ymin,xmax,ymax}f
 *
 * NOTE: returns the edge PRIOR to the last clipped edge.
 *
 ****/
POLY_EDGE *
sh_edge_clip_curve_3d (et, last_et, ctx)
/*    --needs--                  */
FAST	POLY_EDGE *et;			/* Pointer to start of curve list */
        POLY_EDGE *last_et;		/* Edge preceeding start edge */
	CONTEXT ctx;			/* rendering context */
{
/*     --calls--                  */
	Sgn32	clip_curve_3d();
	double	sqrt();

/*     --uses--                  */
	CTX_clip_planes	cp = FB_clip_planes;
	Sgn32	oc;
	POINT_F2D p1, p2;

/*
 * View clip a list of curves.
 * The maxima and minima of the control points for each 
 * curve are compared against the bounding volume of the
 * view clip region. The curve is either accepted, rejected
 * or subdivided according to whether the control points
 * are completly within, outside or straddling the view
 * clipping boundary.
 */
	while (et && (et->edge_type & CURVE_EDGE_TYPE))
	  {
	   switch (oc = clip_curve_3d(et, cp))
	    {
	     case CLIP_ACCEPT:
/*
 * Convert from homogeneous space to geometric space.
 * Note that z's are ignored since they are not used during rendering.
 * Proceed to next edge 
 */
	       if (et->edge_type & EDGE_TYPE_RATIONAL)
		 {
		  if (et->edge_type & CONIC_EDGE_TYPE)
                    {
		     if ((et->wstart.f == 1.0) && (et->wend.f == 1.0))
                      {
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                      }
                     else
                      {
                       et->xstart.f /= et->wstart.f;
                       et->ystart.f /= et->wstart.f;
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.w[0].f = et->edge.curve_3d.w[0].f/sqrt(et->wstart.f * et->wend.f);
                       et->xend.f /= et->wend.f;
                       et->yend.f /= et->wend.f;
                      }
                    }
		  else
                    {
		     if (et->wstart.f != 1.0)
                      {
                       et->xstart.f /= et->wstart.f;
                       et->ystart.f /= et->wstart.f;
                      }
		     if (et->edge.curve_3d.w[0].f != 1.0)
                      {
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                      }
		     if (et->edge.curve_3d.w[1].f != 1.0)
                      {
                       et->edge.curve_3d.x[1].f /= et->edge.curve_3d.w[1].f;
                       et->edge.curve_3d.y[1].f /= et->edge.curve_3d.w[1].f;
                      }
		     if (et->wend.f != 1.0)
                      {
                       et->xend.f /= et->wend.f;
                       et->yend.f /= et->wend.f;
                      }
                    }
                   et->edge_type &= ~EDGE_TYPE_RATIONAL;
                 }
	       last_et = et;
	       et = et->nxt;
	       break;

	     case CLIP_REJECT:
		/* Remove edge from linked list and proceed to next edge */
	       last_et->nxt = et->nxt;
	       et = last_et->nxt;
	       break;

	     default:
		/* Return on clipped edge to line clipper */
		if (et->edge_type & EDGE_TYPE_RATIONAL)
		 {
		  if (et->wstart.f != 1.0)
                    {
		     et->xstart.f /= et->wstart.f;
		     et->ystart.f /= et->wstart.f;
		     et->zstart.f /= et->wstart.f;
                    }
		  if (et->wend.f != 1.0)
                    {
		     et->xend.f /= et->wend.f;
		     et->yend.f /= et->wend.f;
		     et->zend.f /= et->wend.f;
                    }
		 }
		et->edge_type = LINE_EDGE_TYPE | EDGE_TYPE_FLT;
		break;
	    }
	  }

	return(et);
}

/****
 *
 *  sh_clip_curve_3h(et, last_et, ctx)
 *
 *  Clip a list of curves pointed contained in a list
 *  of edge table entries. The curves are clipped against
 *  a rectangular area specified by the global values
 *  FB_clip_{xmin,ymin,xmax,ymax}f
 *
 ****/
void
sh_clip_curve_3h (et, last_et, ctx)
/*    --needs--                  */
FAST	POLY_EDGE *et;
        POLY_EDGE *last_et;		/* Edge preceeding start edge */
	CONTEXT	ctx;			/* rendering context */
{
/*     --calls--                  */
	Sgn32	clip_curve_3h();
	double	sqrt();

/*     --uses--                  */
	CTX_clip_planes	cp = FB_clip_planes;
	float *mp = (float *) Get_Transform(ctx->ctx_Ncat,trans_mtx_flt);
	float fxorg = floatfr(FB_xorg),
	      fyorg = floatfr(FB_yorg);
	Sgn32	oc;
	POINT_F3H p1, p2;
/*
 * Terminate edge table chain. 
 */
	(Get_Et(FB_et, ET_LAST))->nxt = NULL;

/*
 * View clip a list of curves.
 * The maxima and minima of the control points for each 
 * curve are compared against the bounding volume of the
 * view cilp region. The curve is either accepted, rejected
 * or subdivided according to whether the control points
 * are completly within, outside or straddling the view
 * clipping boundary.
 */
	while (et && (et->edge_type & CURVE_EDGE_TYPE))
	  {
	   switch (oc = clip_curve_3h(et, cp))
	    {
	     case CLIP_ACCEPT:
/*
 * Apply the perspective divide and make the point goes
 * through Inverse of the Normalize transform and the VDC transform.
 * The product of these two transform is stored in ctx->ctx_Ncat.
 */
	       et->xstart.f = et->xstart.f * mp[0] + et->ystart.f * mp[4] +
			et->zstart.f * mp[8] + et->wstart.f * mp[12] +
			et->wstart.f * fxorg;
	       et->ystart.f = et->xstart.f * mp[1] + et->ystart.f * mp[5] +
			et->zstart.f * mp[9] + et->wstart.f * mp[13] +
			et->wstart.f * fyorg;
	       et->zstart.f = et->xstart.f * mp[2] + et->ystart.f * mp[6] +
			et->zstart.f * mp[10] + et->wstart.f * mp[14];
	       et->wstart.f = et->xstart.f * mp[3] + et->ystart.f * mp[7] +
			et->zstart.f * mp[11] + et->wstart.f * mp[15];
	    
	       et->edge.curve_3d.x[0].f = et->edge.curve_3d.x[0].f * mp[0] + et->edge.curve_3d.y[0].f * mp[4] +
			  et->edge.curve_3d.z[0].f * mp[8] + et->edge.curve_3d.w[0].f * mp[12] +
			  et->edge.curve_3d.w[0].f * fxorg;
	       et->edge.curve_3d.y[0].f = et->edge.curve_3d.x[0].f * mp[1] + et->edge.curve_3d.y[0].f * mp[5] +
			  et->edge.curve_3d.z[0].f * mp[9] + et->edge.curve_3d.w[0].f * mp[13] +
			  et->edge.curve_3d.w[0].f * fyorg;
	       et->edge.curve_3d.z[0].f = et->edge.curve_3d.x[0].f * mp[2] + et->edge.curve_3d.y[0].f * mp[6] +
			  et->edge.curve_3d.z[0].f * mp[10] + et->edge.curve_3d.w[0].f * mp[14];
	       et->edge.curve_3d.w[0].f = et->edge.curve_3d.x[0].f * mp[3] + et->edge.curve_3d.y[0].f * mp[7] +
			  et->edge.curve_3d.z[0].f * mp[11] + et->edge.curve_3d.w[0].f * mp[15];

	       if (et->edge_type & CUBIC_EDGE_TYPE) 
		 {
		 et->edge.curve_3d.x[1].f = et->edge.curve_3d.x[1].f * mp[0] + et->edge.curve_3d.y[1].f * mp[4] +
			  et->edge.curve_3d.z[1].f * mp[8] + et->edge.curve_3d.w[1].f * mp[12] +
			  et->edge.curve_3d.w[1].f * fxorg;
		 et->edge.curve_3d.y[1].f = et->edge.curve_3d.x[1].f * mp[1] + et->edge.curve_3d.y[1].f * mp[5] +
			  et->edge.curve_3d.z[1].f * mp[9] + et->edge.curve_3d.w[1].f * mp[13] +
			  et->edge.curve_3d.w[1].f * fyorg;
		 et->edge.curve_3d.z[1].f = et->edge.curve_3d.x[1].f * mp[2] + et->edge.curve_3d.y[1].f * mp[6] +
			  et->edge.curve_3d.z[1].f * mp[10] + et->edge.curve_3d.w[1].f * mp[14];
		 et->edge.curve_3d.w[1].f = et->edge.curve_3d.x[1].f * mp[3] + et->edge.curve_3d.y[1].f * mp[7] +
			  et->edge.curve_3d.z[1].f * mp[11] + et->edge.curve_3d.w[1].f * mp[15];
		 }

	       et->xend.f = et->xend.f * mp[0] + et->yend.f * mp[4] +
		      et->zend.f * mp[8] + et->wend.f * mp[12] +
		      et->wend.f * fxorg;
	       et->yend.f = et->xend.f * mp[1] + et->yend.f * mp[5] +
		      et->zend.f * mp[9] + et->wend.f * mp[13] +
		      et->wend.f * fyorg;
	       et->zend.f = et->xend.f * mp[2] + et->yend.f * mp[6] +
		      et->zend.f * mp[10] + et->wend.f * mp[14];
	       et->wend.f = et->xend.f * mp[3] + et->yend.f * mp[7] +
		      et->zend.f * mp[11] + et->wend.f * mp[15];
	    
	       last_et = et;
	       et = et->nxt;
	       break;

	     case CLIP_REJECT:
		/* Remove edge from linked list and proceed to next edge */
	       last_et->nxt = et->nxt;
	       et = last_et->nxt;
	       break;

	     default:
		/* Convert curve to vectors and clip vectors */
		p1.t = PT_FLT3D;
		p1.x = et->xstart.f; p1.y = et->ystart.f; 
		p1.z = et->zstart.f; p1.w = et->wstart.f;
		p2.t = PT_FLT3D;
		p2.x = et->xend.f;   p2.y = et->yend.f;   
		p2.z = et->zend.f;   p2.w = et->wend.f;
		sh_clip_vec_3h(&p1, &p2, ctx);
		et->edge_type = LINE_EDGE_TYPE | EDGE_TYPE_FLT;
		et->xstart.f = p1.x + fxorg;
		et->ystart.f = p1.y + fyorg;
		et->zstart.f = p1.z;
		et->wstart.f = p1.w;
		et->xend.f = p2.x + fxorg;
		et->yend.f = p2.y + fyorg;
		et->zend.f = p2.z;
		et->wend.f = p2.w;
		last_et = et;
		et = et->nxt;
		break;
	    }
	  }

/*
 * Reset the last edge table entry next pointer to the end of the chain.
 */
	(Get_Et(FB_et, ET_LAST))->nxt = Get_Et(FB_et, ET_CUR);

}

/****
 *
 *  sh_edge_clip_curve_3h(et, last_et, ctx)
 *
 *  Clip a list of curves pointed contained in a list
 *  of edge table entries. Clipped edges are connected
 *  to preserve a closed boundary for polygon filling.
 *
 *  The curves are clipped against
 *  a rectangular area specified by the global values
 *  FB_clip_{xmin,ymin,xmax,ymax}f
 *
 * NOTE: returns the edge PRIOR to the last clipped edge.
 *
 ****/
POLY_EDGE *
sh_edge_clip_curve_3h (et, last_et, ctx)
/*    --needs--                  */
FAST	POLY_EDGE *et;			/* Pointer to start of curve list */
        POLY_EDGE *last_et;		/* Edge preceeding start edge */
	CONTEXT ctx;			/* rendering context */
{
/*     --calls--                  */
	Sgn32	clip_curve_3h();
	double	sqrt();

/*     --uses--                  */
	CTX_clip_planes	cp = FB_clip_planes;
	Sgn32	oc;
	POINT_F2D p1, p2;

/*
 * View clip a list of curves.
 * The maxima and minima of the control points for each 
 * curve are compared against the bounding volume of the
 * view clip region. The curve is either accepted, rejected
 * or subdivided according to whether the control points
 * are completly within, outside or straddling the view
 * clipping boundary.
 */
	while (et && (et->edge_type & CURVE_EDGE_TYPE))
	  {
	   switch (oc = clip_curve_3h(et, cp))
	    {
	     case CLIP_ACCEPT:
/*
 * Convert from homogeneous space to geometric space.
 * Note that z's are ignored since they are not used during rendering.
 * Proceed to next edge 
 */
	       if (et->edge_type & EDGE_TYPE_RATIONAL)
		 {
		  if (et->edge_type & CONIC_EDGE_TYPE)
                    {
		     if ((et->wstart.f == 1.0) && (et->wend.f == 1.0))
                      {
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                      }
                     else
                      {
                       et->xstart.f /= et->wstart.f;
                       et->ystart.f /= et->wstart.f;
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.w[0].f = et->edge.curve_3d.w[0].f/sqrt(et->wstart.f * et->wend.f);
                       et->xend.f /= et->wend.f;
                       et->yend.f /= et->wend.f;
                      }
                    }
		  else
                    {
		     if (et->wstart.f != 1.0)
                      {
                       et->xstart.f /= et->wstart.f;
                       et->ystart.f /= et->wstart.f;
                      }
		     if (et->edge.curve_3d.w[0].f != 1.0)
                      {
                       et->edge.curve_3d.x[0].f /= et->edge.curve_3d.w[0].f;
                       et->edge.curve_3d.y[0].f /= et->edge.curve_3d.w[0].f;
                      }
		     if (et->edge.curve_3d.w[1].f != 1.0)
                      {
                       et->edge.curve_3d.x[1].f /= et->edge.curve_3d.w[1].f;
                       et->edge.curve_3d.y[1].f /= et->edge.curve_3d.w[1].f;
                      }
		     if (et->wend.f != 1.0)
                      {
                       et->xend.f /= et->wend.f;
                       et->yend.f /= et->wend.f;
                      }
                    }
                   et->edge_type &= ~EDGE_TYPE_RATIONAL;
                 }
	       last_et = et;
	       et = et->nxt;
	       break;

	     case CLIP_REJECT:
		/* Remove edge from linked list and proceed to next edge */
	       last_et->nxt = et->nxt;
	       et = last_et->nxt;
	       break;

	     default:
		/* Return on clipped edge to line clipper */
		if (et->edge_type & EDGE_TYPE_RATIONAL)
		 {
		  if (et->wstart.f != 1.0)
                    {
		     et->xstart.f /= et->wstart.f;
		     et->ystart.f /= et->wstart.f;
		     et->zstart.f /= et->wstart.f;
                    }
		  if (et->wend.f != 1.0)
                    {
		     et->xend.f /= et->wend.f;
		     et->yend.f /= et->wend.f;
		     et->zend.f /= et->wend.f;
                    }
		 }
		et->edge_type = LINE_EDGE_TYPE | EDGE_TYPE_FLT;
		break;
	    }
	  }

	return(et);
}

/****
 *
 *  clip_curve_3d(et, cp)
 *
 *  Clip a curves contained in an edge table entry.
 *  
 *  The convex hull of a curve is compared against the
 *  view clipping boundaries. The curve is first either
 *  trivially accepted (completly within the the view
 *  clip boundaries), or rejected (completly outside
 *  the boundary). 
 *
 *  If the curve is found to cross the view clip boundaries,
 *  the the size of the curve is evaluated to determine
 *  whether the curve should be subdivided, or simply
 *  converted to vectors for analytic clipping by the
 *  vector clip code.
 *
 ****/
static Sgn32
clip_curve_3d(et, cp)
/*    --needs--                  */
FAST    POLY_EDGE *et;			/* Start of curve list */
	CTX_clip_planes	cp;		/* clip planes enabled/disabled */
{
/*     --uses--                  */
	float	Cx0, Cy0, Cz0,
		Cx1, Cy1, Cz1,
		Cx2, Cy2, Cz2,
		Cx3, Cy3, Cz3;
	float	xmin, xmax, ymin, ymax, zmin, zmax;
	Sgn32	oc;


        oc = CLIP_ALL;
        while (oc & CLIP_ALL)
          {
/*
 * First insure that have float edge.
 */
	   if (!(et->edge_type & EDGE_TYPE_FLT))
	     {
	      et->xstart.f = floatfr(et->xstart.i);
	      et->ystart.f = floatfr(et->ystart.i);
	      et->edge.curve_3d.x[0].f = floatfr(et->edge.curve_3d.x[0].i);
	      et->edge.curve_3d.y[0].f = floatfr(et->edge.curve_3d.y[0].i);
	      if (et->edge_type & CONIC_EDGE_TYPE)
		{
		  et->edge.curve_3d.w[0].f = floatfr(et->edge.curve_3d.w[0].i);
		}
	       else
		{
		 et->edge.curve_3d.x[1].f = floatfr(et->edge.curve_3d.x[1].i);
		 et->edge.curve_3d.y[1].f = floatfr(et->edge.curve_3d.y[1].i);
		}
	      et->xend.f = floatfr(et->xend.i);
	      et->yend.f = floatfr(et->yend.i);
	      et->edge_type |= EDGE_TYPE_FLT;
	     }
/*
 * load local variables with control points - convert
 * points from rational space if necessary (xw, yw, zw, w) -> (x, y, z, w)
 */
	   if (et->edge_type & EDGE_TYPE_RATIONAL)
	     {
	      if (et->wstart.f != 1.0)
                {
                 Cx0 = et->xstart.f/et->wstart.f;
                 Cy0 = et->ystart.f/et->wstart.f;
	         if (et->edge_type & EDGE_TYPE_3D)
                   Cz0 = et->zstart.f/et->wstart.f;
                }
	      else
                {
                 Cx0 = et->xstart.f;
                 Cy0 = et->ystart.f;
                 Cz0 = et->zstart.f;
                }
	      if (et->edge.curve_3d.w[0].f != 1.0)
                {
                 Cx1 = et->edge.curve_3d.x[0].f/et->edge.curve_3d.w[0].f;
                 Cy1 = et->edge.curve_3d.y[0].f/et->edge.curve_3d.w[0].f;
	         if (et->edge_type & EDGE_TYPE_3D)
                   Cz1 = et->edge.curve_3d.z[0].f/et->edge.curve_3d.w[0].f;
                }
	      else
                {
                 Cx1 = et->edge.curve_3d.x[0].f;
                 Cy1 = et->edge.curve_3d.y[0].f;
                 Cz1 = et->edge.curve_3d.z[0].f;
                }
	      if ((et->edge_type & CUBIC_EDGE_TYPE) &&
		  (et->edge.curve_3d.w[1].f != 1.0))
                {
                 Cx2 = et->edge.curve_3d.x[1].f/et->edge.curve_3d.w[1].f;
                 Cy2 = et->edge.curve_3d.y[1].f/et->edge.curve_3d.w[1].f;
	         if (et->edge_type & EDGE_TYPE_3D)
                   Cz2 = et->edge.curve_3d.z[1].f/et->edge.curve_3d.w[1].f;
                }
	      else
                {
                 Cx2 = et->edge.curve_3d.x[1].f;
                 Cy2 = et->edge.curve_3d.y[1].f;
                 Cz2 = et->edge.curve_3d.z[1].f;
                }
	      if (et->wend.f != 1.0)
                {
                 Cx3 = et->xend.f/et->wend.f;
                 Cy3 = et->yend.f/et->wend.f;
	         if (et->edge_type & EDGE_TYPE_3D)
                   Cz3 = et->zend.f/et->wend.f;
                }
	      else
                {
                 Cx3 = et->xend.f;
                 Cy3 = et->yend.f;
                 Cz3 = et->zend.f;
                }
             }
	   else
	     {
              Cx0 = et->xstart.f;
              Cy0 = et->ystart.f;
              Cz0 = et->zstart.f;

              Cx1 = et->edge.curve_3d.x[0].f;
              Cy1 = et->edge.curve_3d.y[0].f;
              Cz1 = et->edge.curve_3d.z[0].f;

	      if (et->edge_type & CUBIC_EDGE_TYPE)
                {
                 Cx2 = et->edge.curve_3d.x[1].f;
                 Cy2 = et->edge.curve_3d.y[1].f;
                 Cz2 = et->edge.curve_3d.z[1].f;
                }

              Cx3 = et->xend.f;
              Cy3 = et->yend.f;
              Cz3 = et->zend.f;
             }
/*
 * Compute X min and max of control points.
 */
	   if (Cx0 < Cx1)
	     if (Cx0 < Cx3) 
	       {
		xmin = Cx0;
		xmax = (Cx1 > Cx3) ? Cx1 : Cx3;
	       }
	     else 
	       {
		xmin = Cx3;
		xmax = Cx1;
	       }
	   else if (Cx1 < Cx3)
	       {
		xmin = Cx1;
	        xmax = (Cx0 > Cx3) ? Cx0 : Cx3;
	       }
	     else 
	       {
		xmin = Cx3;
		xmax = Cx0;
	       }

	   if (et->edge_type & CUBIC_EDGE_TYPE)
	     {
	      if (Cx2 < xmin) xmin = Cx2;
	      if (Cx2 > xmax) xmax = Cx2;
	     }
/*
 * Compute Y min and max of control points.
 */
	   if (Cy0 < Cy1)
	     if (Cy0 < Cy3) 
	       {
		ymin = Cy0;
		ymax = (Cy1 > Cy3) ? Cy1 : Cy3;
	       }
	     else 
	       {
		ymin = Cy3;
		ymax = Cy1;
	       }
	   else if (Cy1 < Cy3)
	       {
		ymin = Cy1;
	        ymax = (Cy0 > Cy3) ? Cy0 : Cy3;
	       }
	     else 
	       {
		ymin = Cy3;
		ymax = Cy0;
	       }

	   if (et->edge_type & CUBIC_EDGE_TYPE)
	     {
	      if (Cy2 < ymin) ymin = Cy2;
	      if (Cy2 > ymax) ymax = Cy2;
	     }

/*
 * Compute z min's and max's
 */
	   if (Cz0 < Cz1)
	     if (Cz0 < Cz3) 
	       {
		zmin = Cz0;
		zmax = (Cz1 > Cz3) ? Cz1 : Cz3;
	       }
	     else 
	       {
		zmin = Cz3;
		zmax = Cz1;
	       }
	   else if (Cz1 < Cz3)
	       {
		zmin = Cz1;
	        zmax = (Cz0 > Cz3) ? Cz0 : Cz3;
	       }
	     else 
	       {
		zmin = Cz3;
		zmax = Cz0;
	       }

	   if (et->edge_type & CUBIC_EDGE_TYPE)
	     {
	      if (Cz2 < zmin) zmin = Cz2;
	      if (Cz2 > zmax) zmax = Cz2;
	     }
/*
 * Now test curve control points against the
 * view clipping boundaries to determine
 * clip code of curve.
 */
	   oc = CLIP_ACCEPT; 
	   if ((cp & CLIP_LEFT) && (xmin < FB_clip_xminf))
	     {
	      if (xmax < FB_clip_xminf) 
		{
		 return(CLIP_REJECT);
		}
	      else oc |= CLIP_LEFT;
	     }

	   if ((cp & CLIP_RIGHT) && (xmax > FB_clip_xmaxf))
	     {
	      if (xmin > FB_clip_xmaxf)
		{
		 return(CLIP_REJECT);
		}
	      else oc |= CLIP_RIGHT;
	     }

	   if ((cp & CLIP_TOP) && (ymin < FB_clip_yminf))
	     {
	      if (ymax < FB_clip_yminf)
		{
		 return(CLIP_REJECT);
		}
	      else oc |= CLIP_TOP;
	     }

	   if ((cp & CLIP_BOTTOM) && (ymax > FB_clip_ymaxf))
	     {
	      if (ymin > FB_clip_ymaxf)
		{
		 return(CLIP_REJECT);
		}
	      else oc |= CLIP_BOTTOM;
	     }

	   if ((cp & CLIP_FRONT) && (zmin < FB_clip_zminf))
	     {
	      if (zmax < FB_clip_zminf)
		{
		 return(CLIP_REJECT);
		}
	      else oc |= CLIP_FRONT;
	     }

	   if ((cp & CLIP_BACK) && (zmax > FB_clip_zmaxf))
	     {
	      if (zmin > FB_clip_zmaxf)
		{
		 return(CLIP_REJECT);
		}
	      else oc |= CLIP_BACK;
	     }

	   if (oc == CLIP_ACCEPT) return(CLIP_ACCEPT);

/*
 * Now check that curve extends outside of clip boundaries.
 * Only subdivide the curve if it both straddles the view
 * clip boundary and extends beyond the clip border surrounding
 * the view clip window.
 */
	   if (!(et->edge_type & EDGE_TYPE_3D))
	     {
	      if (((xmax-xmin) < CLIP_BORDER) && ((ymax-ymin) < CLIP_BORDER))
	        {
	         et->edge_type &= ~CURVE_EDGE_TYPE;
	         et->edge_type |= LINE_EDGE_TYPE_FLT;
	         return(oc);
	        }
	      else
	        {
		 if (et->edge_type & CONIC_EDGE_TYPE)
		   sh_subdivide_float_conic(et, 0.5);
		 else sh_subdivide_float_bezier(et);
		}
	     }
	   else
	     {
	      if (((xmax-xmin) < CLIP_BORDER) && 
		  ((ymax-ymin) < CLIP_BORDER) &&
		  ((zmax-zmin) < CLIP_BORDER))
	        {
	         et->edge_type &= ~CURVE_EDGE_TYPE;
	         et->edge_type |= LINE_EDGE_TYPE_FLT;
	         return(oc);
	        }
	      else
		{
		 if (et->edge_type & CONIC_EDGE_TYPE)
		   sh_subdivide_float_conic_3h(et, 0.5);
		 else sh_subdivide_float_bezier_3h(et);
		}
	     }
          }
}

/****
 *
 *  clip_curve_3h(et, cp)
 *
 *  Clip a curves contained in an edge table entry.
 *  
 *  The convex hull of a curve is compared against the
 *  view clipping boundaries. Unlike the 3d clip code
 *  above, the clip boundary is defined as -w <= (x,y,z) <= +w.
 *  The control points must thus be transformed into VDC space
 *  prior to calling this routine.
 *
 *  The curve is first either
 *  trivially accepted (completly within the the view
 *  clip boundaries), or rejected (completly outside
 *  the boundary). 
 *
 *  If the curve is found to cross the view clip boundaries,
 *  the the size of the curve is evaluated to determine
 *  whether the curve should be subdivided, or simply
 *  converted to vectors for analytic clipping by the
 *  vector clip code.
 *
 * The algorithm used here is based on the 'Window-Edge Coordinates',
 * Section 23-1 of the book 'Principles of Interactive Computer
 * Graphics' by Newman & Sproull.
 *
 ****/
static Sgn32
clip_curve_3h(et, cp)
/*    --needs--                  */
FAST    POLY_EDGE *et;			/* Start of curve list */
	CTX_clip_planes	cp;		/* clip planes enabled/disabled */
{
/*     --uses--                  */
	float   min, max;
	Sgn32	oc;
	Sgn32	count;

/*
 * First insure that have float edge.
 */
	if (!(et->edge_type & EDGE_TYPE_FLT))
	  {
	   et->xstart.f = floatfr(et->xstart.i);
	   et->ystart.f = floatfr(et->ystart.i);
	   et->edge.curve_3d.x[0].f = floatfr(et->edge.curve_3d.x[0].i);
	   et->edge.curve_3d.y[0].f = floatfr(et->edge.curve_3d.y[0].i);
	   if (et->edge_type & CONIC_EDGE_TYPE)
	     {
	      et->edge.curve_3d.w[0].f = floatfr(et->edge.curve_3d.w[0].i);
	     }
	   else
	     {
	      et->edge.curve_3d.x[1].f = floatfr(et->edge.curve_3d.x[1].i);
	      et->edge.curve_3d.y[1].f = floatfr(et->edge.curve_3d.y[1].i);
	     }
	   et->xend.f = floatfr(et->xend.i);
	   et->yend.f = floatfr(et->yend.i);
	   et->edge_type |= EDGE_TYPE_FLT;
	  }

        oc = CLIP_ALL;
/*
 * Clip control points against w. Each control point
 * is clipped individually.
 * Each control point is compared against each edge in succession.
 */
        while (oc & CLIP_ALL)
          {
	   oc = CLIP_ACCEPT;
/*
 * Test against left boundary
 */
	   count = 0;
           if ((-et->wstart.f - et->xstart.f) > 0) count++;
           if ((-et->edge.curve_3d.w[0].f - et->edge.curve_3d.x[0].f) > 0) count++;
	   if ((et->edge_type & CUBIC_EDGE_TYPE) && 
	       ((-et->edge.curve_3d.w[1].f - et->edge.curve_3d.x[1].f) > 0)) count++;
           if ((-et->wend.f - et->xend.f) > 0) count++;

	   if (count)
	     {
	      if ((et->edge_type & CONIC_EDGE_TYPE) && (count == 3))
	        return(CLIP_REJECT);
	      else if ((et->edge_type & CUBIC_EDGE_TYPE) && (count == 4))
	        return(CLIP_REJECT);
	      else oc |= CLIP_LEFT;
	     }

/*
 * Test against right boundary
 */
	   count = 0;
           if ((et->xstart.f - et->wstart.f) > 0) count++;
           if ((et->edge.curve_3d.x[0].f - et->edge.curve_3d.w[0].f) > 0) count++;
	   if ((et->edge_type & CUBIC_EDGE_TYPE) &&
               ((et->edge.curve_3d.x[1].f - et->edge.curve_3d.w[1].f) > 0)) count++;
           if ((et->xend.f - et->wend.f) > 0) count++;

	   if (count)
	     {
	      if ((et->edge_type & CONIC_EDGE_TYPE) && (count == 3))
	        return(CLIP_REJECT);
	      else if ((et->edge_type & CUBIC_EDGE_TYPE) && (count == 4))
	        return(CLIP_REJECT);
	      else oc |= CLIP_RIGHT;
	     }

/*
 * Test against bottom boundary
 */
	   count = 0;
           if ((-et->wstart.f - et->ystart.f) > 0) count++;
           if ((-et->edge.curve_3d.w[0].f - et->edge.curve_3d.y[0].f) > 0) count++;
	   if ((et->edge_type & CUBIC_EDGE_TYPE) &&
               ((-et->edge.curve_3d.w[1].f - et->edge.curve_3d.y[1].f) > 0)) count++;
           if ((-et->wend.f - et->yend.f) > 0) count++;

	   if (count)
	     {
	      if ((et->edge_type & CONIC_EDGE_TYPE) && (count == 3))
	        return(CLIP_REJECT);
	      else if ((et->edge_type & CUBIC_EDGE_TYPE) && (count == 4))
	        return(CLIP_REJECT);
	      else oc |= CLIP_BOTTOM;
	     }

/*
 * Test against top boundary
 */
	   count = 0;
           if ((et->ystart.f - et->wstart.f) > 0) count++;
           if ((et->edge.curve_3d.y[0].f - et->edge.curve_3d.w[0].f) > 0) count++;
	   if ((et->edge_type & CUBIC_EDGE_TYPE) &&
               ((et->edge.curve_3d.y[1].f - et->edge.curve_3d.w[1].f) > 0)) count++;
           if ((et->yend.f - et->wend.f) > 0) count++;

	   if (count)
	     {
	      if ((et->edge_type & CONIC_EDGE_TYPE) && (count == 3))
	        return(CLIP_REJECT);
	      else if ((et->edge_type & CUBIC_EDGE_TYPE) && (count == 4))
	        return(CLIP_REJECT);
	      else oc |= CLIP_TOP;
	     }

/*
 * Test against front boundary
 */
	   count = 0;
           if ((-et->wstart.f - et->zstart.f) > 0) count++;
           if ((-et->edge.curve_3d.w[0].f - et->edge.curve_3d.z[0].f) > 0) count++;
	   if ((et->edge_type & CUBIC_EDGE_TYPE) &&
               ((-et->edge.curve_3d.w[1].f - et->edge.curve_3d.z[1].f) > 0)) count++;
           if ((-et->wend.f - et->zend.f) > 0) count++;

	   if (count)
	     {
	      if ((et->edge_type & CONIC_EDGE_TYPE) && (count == 3))
	        return(CLIP_REJECT);
	      else if ((et->edge_type & CUBIC_EDGE_TYPE) && (count == 4))
	        return(CLIP_REJECT);
	      else oc |= CLIP_FRONT;
	     }

/*
 * Test against back boundary
 */
	   count = 0;
           if ((et->zstart.f - et->wstart.f) > 0) count++;
           if ((et->edge.curve_3d.z[0].f - et->edge.curve_3d.w[0].f) > 0) count++;
	   if ((et->edge_type & CUBIC_EDGE_TYPE) &&
               ((et->edge.curve_3d.z[1].f - et->edge.curve_3d.w[1].f) > 0)) count++;
           if ((et->zend.f - et->wend.f) > 0) count++;

	   if (count)
	     {
	      if ((et->edge_type & CONIC_EDGE_TYPE) && (count == 3))
	        return(CLIP_REJECT);
	      else if ((et->edge_type & CUBIC_EDGE_TYPE) && (count == 4))
	        return(CLIP_REJECT);
	      else oc |= CLIP_BACK;
	     }

	   if (oc == CLIP_ACCEPT) return(CLIP_ACCEPT);

/*
 * The Curve straddles the cip boundary. Compute
 * the max's and min's to determine a maximum size for
 * the curve.
 *
 * first compute X min and max of control points.
 */
	   if (et->xstart.f < et->edge.curve_3d.x[0].f)
	     if (et->xstart.f < et->xend.f) 
	       {
		min = et->xstart.f;
		max = (et->edge.curve_3d.x[0].f > et->xend.f) ? et->edge.curve_3d.x[0].f : et->xend.f;
	       }
	     else 
	       {
		min = et->xend.f;
		max = et->edge.curve_3d.x[0].f;
	       }
	   else if (et->edge.curve_3d.x[0].f < et->xend.f)
	       {
		min = et->edge.curve_3d.x[0].f;
	        max = (et->xstart.f > et->xend.f) ? et->xstart.f : et->xend.f;
	       }
	     else 
	       {
		min = et->xend.f;
		max = et->xstart.f;
	       }

	   if (et->edge_type & CUBIC_EDGE_TYPE)
	     {
	      if (et->edge.curve_3d.x[1].f < min) min = et->edge.curve_3d.x[1].f;
	      if (et->edge.curve_3d.x[1].f > max) max = et->edge.curve_3d.x[1].f;
	     }

	   if (max-min > CLIP_BORDER_H) goto subdivide;

/*
 * Compute Y min and max of control points.
 */
	   if (et->ystart.f < et->edge.curve_3d.y[0].f)
	     if (et->ystart.f < et->yend.f) 
	       {
		min = et->ystart.f;
		max = (et->edge.curve_3d.y[0].f > et->yend.f) ? et->edge.curve_3d.y[0].f : et->yend.f;
	       }
	     else 
	       {
		min = et->yend.f;
		max = et->edge.curve_3d.y[0].f;
	       }
	   else if (et->edge.curve_3d.y[0].f < et->yend.f)
	       {
		min = et->edge.curve_3d.y[0].f;
	        max = (et->ystart.f > et->yend.f) ? et->ystart.f : et->yend.f;
	       }
	     else 
	       {
		min = et->yend.f;
		max = et->ystart.f;
	       }

	   if (et->edge_type & CUBIC_EDGE_TYPE)
	     {
	      if (et->edge.curve_3d.y[1].f < min) min = et->edge.curve_3d.y[1].f;
	      if (et->edge.curve_3d.y[1].f > max) max = et->edge.curve_3d.y[1].f;
	     }

	   if (max-min > CLIP_BORDER_H) goto subdivide;

/*
 * Compute z min's and max's
 */
	   if (et->zstart.f < et->edge.curve_3d.z[0].f)
	     if (et->zstart.f < et->zend.f) 
	       {
		min = et->zstart.f;
		max = (et->edge.curve_3d.z[0].f > et->zend.f) ? et->edge.curve_3d.z[0].f : et->zend.f;
	       }
	     else 
	       {
		min = et->zend.f;
		max = et->edge.curve_3d.z[0].f;
	       }
	   else if (et->edge.curve_3d.z[0].f < et->zend.f)
	       {
		min = et->edge.curve_3d.z[0].f;
	        max = (et->zstart.f > et->zend.f) ? et->zstart.f : et->zend.f;
	       }
	     else 
	       {
		min = et->zend.f;
		max = et->zstart.f;
	       }

	   if (et->edge_type & CUBIC_EDGE_TYPE)
	     {
	      if (et->edge.curve_3d.z[1].f < min) min = et->edge.curve_3d.z[1].f;
	      if (et->edge.curve_3d.z[1].f > max) max = et->edge.curve_3d.z[1].f;
	     }

	   if (max-min > CLIP_BORDER_H) goto subdivide;

/*
 * If here, then curve straddles clip boundary, but is
 * too small to bother subdividing any further. Approximate
 * the bugger with a line and get on with the show!
 */
	   et->edge_type &= ~CURVE_EDGE_TYPE;
	   et->edge_type |= LINE_EDGE_TYPE_FLT;
	   return(oc);

subdivide:
/*
 * If here, then the curve is still large and
 * straddles the clip boundary. Subdivide the curve
 * and resume clipping.
 */
	   if (et->edge_type & CONIC_EDGE_TYPE)
	     sh_subdivide_float_conic_3h(et, 0.5);
	   else sh_subdivide_float_bezier_3h(et);

          }
}

#endif	/* NO_VIEW_CLIP */
