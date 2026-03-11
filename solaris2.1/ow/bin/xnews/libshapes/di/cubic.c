#ident  "@(#)cubic.c	23.7 91/12/10 LIBSHAPES_DI SMI"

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


#ifndef	NEWSHAPE
/****
 *
 *       @@@  @   @  @@@@   @@@   @@@@
 *      @     @   @  @   @   @   @
 *      @     @   @  @@@@    @   @
 *      @     @   @  @   @   @   @
 *       @@@   @@@   @@@@   @@@   @@@@
 *
 *      Load a list of shapes with the pixel description
 *      of a series of cubic curves.
 *
 ****/
#include "di/shapes.h"
#include "sh_PATH.h"
#include "di/fb_render.h"

#define	MAX_STEP	4096	/* # steps before precision problems */

#define New_Line(xx, sx, yy)		\
	{				\
         *data_pt++ = (yy);		\
         *data_pt++ = (yy)+1;		\
	 if ((sx) == (xx)) 		\
	   {				\
            *data_pt++ = (xx);		\
            *data_pt++ = (xx)+1;	\
	    single_flag = 1;		\
           }				\
	 else if (single_flag)		\
	   {				\
	    if ((sx) < (xx)) 		\
	      {				\
	       sx += 1;			\
	       if ((sx) == (xx))	\
		 {			\
		  *data_pt++ = (xx);	\
		  *data_pt++ = (xx)+1;	\
		  single_flag = 1;	\
		 }			\
	       else			\
		 {			\
		  *data_pt++ = (sx);	\
		  *data_pt++ = (xx);	\
		  single_flag = 0;	\
		 }			\
              }				\
	    else			\
	      {				\
	       sx -= 1;			\
	       if ((sx) == (xx))	\
		 {			\
		  *data_pt++ = (xx);	\
		  *data_pt++ = (xx)+1;	\
		  single_flag = 1;	\
		 }			\
	       else			\
		 {			\
		  *data_pt++ = (xx)+1;	\
		  *data_pt++ = (sx)+1;	\
		  single_flag = 0;	\
		 }			\
              }				\
	   }				\
	 else 				\
	   {				\
	    if ((sx) < (xx)) 		\
	      {				\
               *data_pt++ = (sx);	\
               *data_pt++ = (xx);	\
	       single_flag = 0;		\
              }				\
	    else			\
	      {				\
               *data_pt++ = (xx)+1;	\
               *data_pt++ = (sx)+1;	\
	       single_flag = 0;		\
              }				\
	   }				\
         *data_pt++ = X_EOL;		\
         (sx) = (xx);			\
	}

static Sgn32 shape_xmin, shape_xmax;

/****
 *
 * sh_render_cubic(start_et)
 *
 * Renders the pixel description of a linked list of
 * cubic bezier or bspline curves described by
 * control points in an edge table into shapes
 *
 ****/
void
sh_render_cubic(et)
/*    --needs--                  */
	POLY_EDGE *et;
{
/*    --calls--			 */
	POLY_EDGE	*afd_cubic_curve_2D();

/*    --uses--                   */
 	POLY_EDGE *last_et;
	Sgn32 basis = FB_curve_form;
	Sgn32 null_terminated;

/*
 * Temporarily terminate edge table chain.
 */
	if ((Get_Et(FB_et, ET_LAST))->nxt != NULL)
	  {
	   (Get_Et(FB_et, ET_LAST))->nxt = NULL;
	   null_terminated = 0;
	  }
	else null_terminated = 1;

/*
 * Convert each edge into a pixel representation
 */
	while ((et) && (et->edge_type & CUBIC_EDGE_TYPE)) 
	  {
	   last_et = afd_cubic_curve_2D(et, basis);
	   et = last_et->nxt;
          }
/*
 * If necessary, reset the last edge table entry next pointer 
 * to the end of the chain.
 */
	if (!null_terminated)
	  {
	   last_et->nxt = Get_Et(FB_et, ET_CUR);
	   Set_Et(FB_et, ET_LAST, last_et);
	  }

	return;
}

/****
 *
 * afd_cubic_curve_2D(et, basis)
 * Renders a cubic curve into a SHAPE.  We do this by computing
 * the maximum tesselation number.  If that number is > MAX_STEP then
 * subdivide and try again.  If we have enough precision to render
 * the curve we generate it into a linked list of SHAPE objects.
 * The breaks between objects is at the Y inflection points.
 * See: Rendering Cubic Curves and Surfaces with Integer Adaptive
 *      Forward Differencing, 1989 Siggraph Proceedings
 * 
 * Bezier:   | d0 | =  [ 1  0    0     0  ]  [  1  0  0  0 ]  | A |
 *	     | d1 | =  [ 0  d  d^2   d^3  ]  [ -3  3  0  0 ]  | B |
 *	     | d2 | =  [ 0  0 2d^2  6d^3  ]  [  3 -6  3  0 ]  | C |
 *	     | d3 | =  [ 0  0    0  6d^3  ]  [ -1  3 -3  1 ]  | D | 
 *
 * B_spline: | d0 | =  [ 1  0    0     0  ]  [  1  4  1  0 ]  | A |
 *	     | d1 | =  [ 0  d  d^2   d^3  ]  [ -3  0  3  0 ]  | B |
 *	     | d2 | =  [ 0  0 2d^2  6d^3  ]  [  3 -6  3  0 ]  | C |
 *	     | d3 | =  [ 0  0    0  6d^3  ]  [ -1  3 -3  1 ]  | D |
 *
 * d = initial scaling delta = 2 ^ -n 
 *
 ****/
static POLY_EDGE * 
afd_cubic_curve_2D(et, basis)
/*    --needs--                  */
	POLY_EDGE	*et;
	Sgn32		basis;
{
/*    --calls--	                 */
	void	end_shape();

/*    --uses--                   */
	Sgn32	tess;		/* 2^n = initial tesselation */
	Sgn32	xd1, yd1, xd2, yd2;
	Sgn32	xd0, yd0, xd3, yd3;
	Sgn32	x_monotonic;
	Sgn32	shape_size;	/* maximum dy in curve */

#ifdef	CUBIC_BSPLINE
	if (basis == PATH_CURVE_BSPLINE)
	  {
/*
 * Bpline initial velocity tess = max(0.5*abs(Cx-Ax),0.5*abs(Cy-Ay))
 * shape_xmin = min(Ax,Bx,Cx,Dx), shape_xmax = max(Ax,Bx,Cx,Dx)
 * d0,d1,d2,d3 = polynomial basis.
 */
	   FAST Sgn32	len;
	   FAST	Sgn32	max;
	   POINT_B2H 	A;
	   POINT_B2H 	B;
	   POINT_B2H 	C;
	   POINT_B2H 	D;

	   A.x = frfloor(et->xstart.i); A.y = frfloor(et->ystart.i);
	   B.x = frfloor(et->edge.curve_2d.x[0].i);     B.y = frfloor(et->edge.curve_2d.y[0].i);
	   C.x = frfloor(et->edge.curve_2d.x[1].i);     C.y = frfloor(et->edge.curve_2d.y[1].i);
	   D.x = frfloor(et->xend.i);   D.y = frfloor(et->yend.i);

/*
 * Get maximum dy from convex hull and compute maximum shape size
 * requirements.
 */
	   shape_size = (A.y < B.y) ? A.y : B.y;
	   shape_size = (shape_size < C.y) ? shape_size : C.y;
	   shape_size = (shape_size < D.y) ? shape_size : D.y;
	   max = (A.y > B.y) ? A.y : B.y;
	   max = (max > C.y) ? max : C.y;
	   max = (max > D.y) ? max : D.y;
	   shape_size = ( (floorfr(max - shape_size) + 1) * sizeof(ENTRY) * 6) 
			+ sizeof(struct class_SHAPE);

	   xd1 = B.x - A.x;			/* delta BxAx */
	   yd1 = B.y - A.y;			/* delta ByAy */
	   if (xd1 < 0)
	     {
	      max = -xd1;			/* max = length |AxBx| */
	      shape_xmin = B.x;			/* shape_xmin = min(Ax,Bx) */
	      shape_xmax = A.x;			/* shape_xmax = max(Ax,Bx) */
	     }
	   else
	     {
	      max = xd1;
	      shape_xmin = A.x;
	      shape_xmax = B.x;
	     }
	   len = (yd1 < 0) ? -yd1 : yd1;	/* len = length |AyBy| */
	   max = (len < max) ? max : len;	/* max = max(|AxBx|,|AyBy|) */
	   xd3 = C.x - B.x;			/* delta CxBx */
	   yd3 = C.y - B.y;			/* delta CyBy */
	   len = (xd3 < 0) ? -xd3 : xd3;
	   max = (len < max) ? max : len;	/* max = max(|CxBx|,max) */
	   len = (yd3 < 0) ? -yd3 : yd3;
	   max = (len < max) ? max : len;	/* max = max(|CyBy|,max) */
	   xd0 = xd3 - xd1;			/* d0 = (C-B)-(B-A) */
	   yd0 = yd3 - yd1;
	   xd0 = frdiv(xd0, fracti(6));		/* d0 = (A-2B+C)/6 */
	   yd0 = frdiv(yd0, fracti(6));
	   xd0 += B.x;				/* d0 = (A-2B+C)/6+6B/6 */
	   yd0 += B.y;				/* d0 = (A+4B+C)/6 */
	   len = D.x - C.x;			/* delta DxCx */
	   if (len < 0)
	     {
	      len = -len;			/* len = length |DxCx| */
	      if (xd1 <= 0 && xd3 <= 0)		/* Ax > Bx > Cx */
		{
		 x_monotonic = -1;		/* Ax > Bx > Cx > Dx */
		 shape_xmin = D.x;
		}
	      else
		{
		 x_monotonic = 0;		/* X changes direction */
		 if (D.x < shape_xmin) shape_xmin = D.x;
		 if (C.x > shape_xmax) shape_xmax = C.x;
	    	}
	     }
	   else					/* Cx < Dx */
	     {
	      if (xd1 >= 0 && xd3 >= 0)		/* Ax < Bx < Cx */
		{
		 x_monotonic = 1;		/* Ax < Bx < Cx < Dx */
		 shape_xmax = D.x;
		}
	      else
	       {
	        x_monotonic = 0;		/* X changes direction */
	        if (C.x < shape_xmin) shape_xmin = C.x;
	        if (D.x > shape_xmax) shape_xmax = D.x;
	       }
	     }
	   max = (len < max) ? max : len;	/* max = max(|CxDx|,max) */
	   len = D.y - C.y;			/* delta DyCy */
	   len = (len < 0) ? -len : len;
	   max = (len < max) ? max : len;	/* max = max(|CyDy|,max) */
	   if (max > fracti(MAX_STEP))
	     {
	      void	sh_subdivide_bin_bspline();

	      sh_subdivide_bin_bspline(et);
	      return(afd_cubic_curve_2D(et, basis));
	     }
	   xd2 = xd3 - xd1;			/* d2 = (C-B)-(B-A) */
	   yd2 = yd3 - yd1;
	   xd2 >>= 1;				/* d2 = (A-2B-C)/2 */
	   yd2 >>= 1;
	   xd1 += xd3;				/* d1 = (B-A)+(C-B) */
	   yd1 += yd3;
	   xd1 >>= 1;				/* d1 = (C-A)/2 */
	   yd1 >>= 1;
	   xd3 += xd3 << 1;			/* d3 = 3(C-B) */
	   yd3 += yd3 << 1;
	   xd3 = D.x - A.x - xd3;		/* d3 = (D-A)-3(C-B) */
	   yd3 = D.y - A.y - yd3;
	   xd3 = frdiv(xd3, fracti(6));		/* d3 = ((D-A)-3(C-B))/6 */
	   yd3 = frdiv(yd3, fracti(6));
	   max = (xd1 < 0) ? -xd1 : xd1;
	   len = (yd1 < 0) ? -yd1 : yd1;
	   max = (max < len) ? len : max;	/* tess = max(xd1,yd1) */
	   tess = floorfr(max);
	  }
	else
#endif	/* CUBIC_BSPLINE */
	  {
/*
 * Bezier initial velocity tess = max(3*abs(Ax-Bx),3*abs(Ay-By))
 * shape_xmin = min(Ax,Bx,Cx,Dx), shape_xmax = max(Ax,Bx,Cx,Dx)
 * d0,d1,d2,d3 = polynomial basis.
 */
	   FAST Sgn32	len;
	   FAST	Sgn32	max;
	   FAST	Sgn32	xxx;
	   POINT_B2H 	A;
	   POINT_B2H 	B;
	   POINT_B2H 	C;
	   POINT_B2H 	D;

	   A.x = frfloor(et->xstart.i); A.y = frfloor(et->ystart.i);
	   B.x = frfloor(et->edge.curve_2d.x[0].i);     B.y = frfloor(et->edge.curve_2d.y[0].i);
	   C.x = frfloor(et->edge.curve_2d.x[1].i);     C.y = frfloor(et->edge.curve_2d.y[1].i);
	   D.x = frfloor(et->xend.i);   D.y = frfloor(et->yend.i);

/*
 * Get maximum dy from convex hull and compute maximum shape size
 * requirements.
 */
	   shape_size = (A.y < B.y) ? A.y : B.y;
	   shape_size = (shape_size < C.y) ? shape_size : C.y;
	   shape_size = (shape_size < D.y) ? shape_size : D.y;
	   max = (A.y > B.y) ? A.y : B.y;
	   max = (max > C.y) ? max : C.y;
	   max = (max > D.y) ? max : D.y;
	   shape_size = ((floorfr(max - shape_size) + 1) * sizeof(ENTRY) * 6);

	   xd0 = A.x;				/* d0 = A */
	   yd0 = A.y;
	   xd1 = B.x - A.x;			/* delta AxBx */
	   yd1 = B.y - A.y;			/* delta AyBy */
	   xd1 += xd1 << 1;
	   yd1 += yd1 << 1;			/* d1 = 3(B-A) */
	   if (xd1 < 0)
	     {
	      max = -xd1;			/* max = length |AxBx| */
	      shape_xmin = B.x;			/* shape_xmin = min(Ax,Bx) */
	      shape_xmax = A.x;			/* shape_xmax = max(Ax,Bx) */
	     }
	   else
	     {
	      max = xd1;
	      shape_xmin = A.x;
	      shape_xmax = B.x;
	     }
	   len = (yd1 < 0) ? -yd1 : yd1;
	   max = (max < len) ? len : max;	/* tess = max(xd1,yd1) */
	   tess = floorfr(max);
	   xd2 = C.x - B.x;			/* delta CxBx */
	   yd2 = C.y - B.y;			/* delta CyBy */
	   xd2 += xd2 << 1;			/* d2 = 3(C-B) */
	   yd2 += yd2 << 1;
	   xd3 = D.x - C.x;			/* delta DxCx */
	   yd3 = D.y - C.y;			/* delta DyCy */
	   if ((len = xd3) < 0)			/* Cx > Dx */
	     {
	      len = -len; 			/* length |DxCx| */
	      if (xd1 <= 0 && xd2 <= 0)		/* Ax > Bx > Cx > Dx */
		{
		 x_monotonic = -1;
		 shape_xmin = D.x;
		}
	      else 
	        {
	         x_monotonic = 0;		/* X changes direction */
	         if (D.x < shape_xmin) shape_xmin = D.x;
	         if (C.x > shape_xmax) shape_xmax = C.x;
	        }
	     } 
	   else					/* Cx < Dx */
	     {
	      if (xd1 >= 0 && xd2 >= 0)		/* Ax < Bx < Cx < Dx */
		{
		 x_monotonic = 1;
		 shape_xmax = D.x;
		}
	      else 
		{
		 x_monotonic = 0;		/* X changes direction */
		 if (C.x < shape_xmin) shape_xmin = C.x;
		 if (D.x > shape_xmax) shape_xmax = D.x;
		}
	     }
	   len += len << 1;			/* 3*abs(Dx-Cx) */
	   max = (max < len) ? len : max;	/* max = max(|DxCx|,max) */
	   len = (yd3 < 0) ? -yd3 : yd3;
	   len += len << 1;			/* 3*abs(Dy-Cy) */
	   max = (max < len) ? len : max;	/* max(|DyCy|,max) */
	   len = (xd2 < 0) ? -xd2 : xd2;	/* abs(3(Cx-Bx)) */
	   xxx = (yd2 < 0) ? -yd2 : yd2;	/* abs(3(Cy-By)) */
	   len = (xxx < len) ? len : xxx;	/* max(|CxBx|,|CyBy|) */
	   max = (max < len) ? (len + max) >> 1 : max; /* ?????? */
	   if (max > fracti(MAX_STEP))		/* too many possible steps */
	     {
	      void	sh_subdivide_bin_bezier();

	      sh_subdivide_bin_bezier(et);
	      return(afd_cubic_curve_2D(et, basis));
	     }
	   xd3 = D.x - xd0 - xd2;		/* d3 = (D-A)-3(C-B) */
	   yd3 = D.y - yd0 - yd2;
	   xd2 -= xd1;
	   yd2 -= yd1;				/* d2 = 3(C-B)-3(B-A) */
	  }
/*
 * Initial tesselation, Binary search for power of two (n)
 * such that 2^(n-1) < tess < 2^n.
 */
	if (tess < 64)
	  {
	   if (tess < 8)
	     {
	      if (tess < 2) tess = 1;
	      else
		{
		 if (tess < 4) tess = 2;
		 else tess = 3;
		}
	     }
	   else
	     {
	      if (tess < 16) tess = 4;
	      else
		{
		 if (tess < 32) tess = 5;
		 else tess = 6;
		}
	     }
	  }
	else
	  {
	   if (tess < 512)
	     {
	      if (tess < 128) tess = 7;
	      else
		{
		 if (tess < 256) tess = 8;
		 else tess = 9;
		}
	     }
	   else
	     {
	      if (tess < 1024) tess = 10;
	      else
		{
		 if (tess < 2048) tess = 11;
		 else tess = 12;
		}
	     }
	  }
/*
 * Convert from polynomial basis to AFD basis
 */
	{
	FAST	ENTRY	*data_pt;
	FAST	Sgn32	step;
	FAST	Sgn32	dy;
		Sgn32	sx, px, py;
		Sgn32	single_flag = 0;
		POLY_EDGE *new_et;
		SHAPE	shape;

	xd1 += xd2 + (xd3 >> tess) >> tess;	/* E=d1, F=d2, G=d3 */
	yd1 += yd2 + (yd3 >> tess) >> tess;	/* d1 = Edt + Fdt^2 + Gdt^3 */ 
	dy = tess - 1;
	xd3 += xd3 << 1;
	xd3 >>= dy; 				/* d3 = 6*Gdt^3 */
	yd3 += yd3 << 1;
	yd3 >>= dy;
	xd2 = xd2 << 1;
	yd2 = yd2 << 1;				/* d2 = 2*F */
	xd2 += xd3;
	yd2 += yd3;				/* d2 = 2*Fdt^2 + 6*Gdt^3 */
/*
 * AFD pixel state machine
 */
	step = 1 << tess;			/* #steps = 2^tess */
	xd0 += fraction(1,2);
	yd0 += fraction(1,2);			/* offset by 0.5 */
	sx = px = floorfr(xd0);
	py = floorfr(yd0);
	shape = Temp_Shape(SHAPE_FIXSIZE, shape_size);
	shape->SHAPE_XMIN = px; shape->SHAPE_YMIN = py;
	et->edge_type = SHAPE_EDGE_TYPE;
	et->edge.curve_2d.shape = shape;
	data_pt = Get_Shape(shape, shape_data);
	yd0 += yd1 >> tess;
	dy = floorfr(yd0) - py;
	if (dy < 0)
	  {
	   shape->shape_flags = SHAPE_FLIP_Y;
	   goto decreasing;
	  }
/*
 * Loop on step until y direction starts decreasing
 */
increasing:
	while (step > 0)
	  {
	   if (dy > 2)
	     {
/*
 * Adjust down (2 < dy < +infinity)
 */
	      yd0 -= yd1 >> tess;
	      step <<= 1;			/* adjust down */
	      tess += 2;
	      xd3 >>= 1;			/* d3 = d3/2 */
	      yd3 >>= 1;
	      xd2 -= xd3;			/* d2 = d2 - (d3/2) */
	      yd2 -= yd3;
	      xd1 -= xd2 >> tess;		/* d1 = d1-(d2-d3/2)>>(n+2) */
	      yd1 -= yd2 >> tess;
	      tess -= 1;			/* tess += 1 */
	     }
	   else if (dy > 0)
	     {
/*
 * Forward step (0 < dy <= 2), if (1 < dy <= 2) interpolate point
 */
	      step -= 1;
	      px = floorfr(xd0);
	      New_Line(px, sx, py);		/* generate a point */
	      xd0 += xd1 >> tess;		/* d0 = d0 + (d1>>n) */
	      xd1 += xd2 >> tess;		/* d1 = d1 + (d2>>n) */
	      yd1 += yd2 >> tess;
	      xd2 += xd3;			/* d2 = d2 + d3 */
	      yd2 += yd3;
	      if (dy > 1)			/* interpolate point */
	        New_Line(((px + floorfr(xd0)) >> 1), sx, (py+1));
	      py = floorfr(yd0);
	     }
	   else if (dy < 0)
	     {
/*
 * Change direction (0 < dy < -infinity)
 * Close current edge entry and Shape, create new ones for rest of edge
 * if (-1 < dy < -infinity) force adjust down
 */
	      New_Line(floorfr(xd0), sx, py);	/* finish current direction */
	      end_shape(shape, data_pt, sx, py, x_monotonic);

	      shape = Temp_Shape(SHAPE_FIXSIZE, shape_size); /* Create new shape */
	      shape->SHAPE_XMIN = px; shape->SHAPE_YMIN = py;
	      shape->shape_flags = SHAPE_FLIP_Y;

	      Insert_Et(FB_et, et, new_et);	/* Get new edge entry */
	      new_et->edge_type = SHAPE_EDGE_TYPE;
	      new_et->edge.curve_2d.shape = shape;
	      new_et->xend.i = et->xend.i; 
	      new_et->yend.i = et->yend.i;
	      new_et->xstart.i = et->xend.i = xd0;
	      new_et->ystart.i = et->yend.i = fracti(py);
	      et = new_et;

	      data_pt = Get_Shape(shape, shape_data);
	      if (dy < -1)
		dy = -3;			/* force adjust down */
	      goto decreasing;
	     }
	    else
	     {
/*
 * Forward step (0 <= dy < 1), if (-4 < dx < 4) force adjust up
 */
	      step -= 1;			/* simple forward step */
	      xd0 += xd1 >> tess;
	      xd1 += xd2 >> tess;
	      yd1 += yd2 >> tess;
	      xd2 += xd3;
	      yd2 += yd3;
	      if ((step & 01) == 0)		/* avoid losing precision */
		{
		 dy = xd1 >> tess;		/* look ahead at xd1 */
		 if (dy < fracti(4) && dy > -fracti(4))
		   {
		    tess += 1;			/* simple adjust up */
		    xd1 += xd2 >> tess;		/* d1 = d1 + (d2>>(n+1)) */
		    yd1 += yd2 >> tess;
		    xd2 += xd3;			/* d2 = d2 + d3 */
		    yd2 += yd3;
		    xd3 <<= 1;			/* d3 = 2*d3 */
		    yd3 <<= 1;
		    tess -= 2;
		    step >>= 1;
		   }
	        }
	     }
	   yd0 += yd1 >> tess;			/* compute new dy */
	   dy = floorfr(yd0) - py;
	  }
	New_Line(floorfr(xd0), sx, py);
	end_shape(shape, data_pt, sx, py, x_monotonic);
	return(et);
/*
 * Loop on step until y directions starts increasing
 * Mirror image of increasing state machine
 */
decreasing:
	while (step > 0)
	  {
	   if (dy < -2)
	     { 
/*
 * Adjust down (-2 > dy > -infinity)
 */
	      yd0 -= yd1 >> tess;
	      step <<= 1;			/* adjust down */
	      tess += 2;
	      xd3 >>= 1;			/* d3 = d3/3 */
	      yd3 >>= 1;
	      xd2 -= xd3;			/* d2 = d2-(d3/2) */
	      yd2 -= yd3;
	      xd1 -= xd2 >> tess;		/* d1 = d1-(d2-d3/2)>>(n+2) */
	      yd1 -= yd2 >> tess;
	      tess -= 1;			/* restore tess to +1 */
	     }
	   else if (dy < 0)
	     {
/*
 * Forward step (0 > dy >= -2), if (-1 > dy >= -2) interpolate point
 */
	      step -= 1;			/* simple forward step */
	      px = floorfr(xd0);
	      New_Line(px, sx, py);
	      xd0 += xd1 >> tess;
	      xd1 += xd2 >> tess;
	      yd1 += yd2 >> tess;
	      xd2 += xd3;
	      yd2 += yd3;
	      if (dy < -1)			/* big step, interpolate */
		New_Line(((px + floorfr(xd0)) >> 1), sx, (py-1));
	      py = floorfr(yd0);
	     }
	   else if (dy > 0)
	     {
/*
 * Change direction (0 < dy < +infinity)
 * if (1 < dy < +infinity) force adjust down
 */
	      New_Line(floorfr(xd0), sx, py);	/* finish current point */
	      end_shape(shape, data_pt, sx, py, x_monotonic);

	      shape = Temp_Shape(SHAPE_FIXSIZE, shape_size);	/* Create new shape */
	      shape->SHAPE_XMIN = px; shape->SHAPE_YMIN = py;

	      Insert_Et(FB_et, et, new_et);	/* Get new edge entry */
	      new_et->edge_type = SHAPE_EDGE_TYPE;
	      new_et->edge.curve_2d.shape = shape;
	      new_et->xend.i = et->xend.i; 	/* set start and end in et */
	      new_et->yend.i = et->yend.i;
	      new_et->xstart.i = et->xend.i = xd0;
	      new_et->ystart.i = et->yend.i = fracti(py);
	      et = new_et;

	      data_pt = Get_Shape(shape, shape_data);
	      if (dy > 1)
		dy = 3;				/* force adjust down */
	      goto increasing;
	     }
	   else
	     {
/*
 * Forward step (0 <= dy < 1), if (-4 < dx < 4) force adjust up
 */
	      step -= 1;			/* simple forward step */
	      xd0 += xd1 >> tess;
	      xd1 += xd2 >> tess;
	      yd1 += yd2 >> tess;
	      xd2 += xd3;
	      yd2 += yd3;
	      if ((step & 01) == 0)		/* avoid precision problems */
		{
		 dy = xd1 >> tess;		/* keep dx within bounds */
		 if (dy < fracti(4) && dy > -fracti(4))
		   {
		    tess += 1;			/* adjust up */
		    xd1 += xd2 >> tess;		/* d1 = d1 + d2 >> (n+1) */
		    yd1 += yd2 >> tess;
		    xd2 += xd3;			/* d2 = d2 + d3 */
		    yd2 += yd3;
		    xd3 <<= 1;			/* d3 = 2*d3 */
		    yd3 <<= 1;
		    tess -= 2;			/* restore tess to -1 */
		    step >>= 1;			/* only shift on even # */
		   }
		}
	     }
	   yd0 += yd1 >> tess;  
	   dy = floorfr(yd0) - py;     
	  }
	New_Line(floorfr(xd0), sx, py);
	end_shape(shape, data_pt, sx, py, x_monotonic);
	return(et);
	}
}

/****
 *
 * end_shape(shape, data_pt, xe, ye, x_monotonic)
 * Completes initialization of a shape structure after
 * loading the data field with a curves description.
 *
 ****/
static void
end_shape(shape, data_pt, xe, ye, x_monotonic)
/*    --needs--                  */
	SHAPE shape;
	ENTRY *data_pt;
	Sgn32 xe, ye, x_monotonic;
{
/*    --calls--                  */
	void	flip_shape();

	if (x_monotonic == 1) 
	   shape->SHAPE_XMAX = xe + 1;
	else if (x_monotonic) 
	  {
	   shape->SHAPE_XMAX = floorfr(shape_xmax) + 1;
	   shape->SHAPE_XMIN = xe;
	   shape_xmax = fracti(xe);
	  } 
	else 
	  {
	   shape->SHAPE_XMAX = floorfr(shape_xmax) + 1; 
	   shape->SHAPE_XMIN = floorfr(shape_xmin);
	  }
	if (shape->SHAPE_YMIN > ye)
	  {
	   shape->SHAPE_YMAX = shape->SHAPE_YMIN + 1;
	   shape->SHAPE_YMIN = ye;
	  }
	else
	  shape->SHAPE_YMAX = ye + 1;
        *data_pt++ = Y_EOL;
	if (ShapeFlipY(shape))
	  flip_shape(shape, data_pt);
	if ((shape = Close_Shape(shape, data_pt)) &&
	    ShapeHasData(shape))
	   shape->shape_flags = SHAPE_SPECIAL;
}

/****
 *
 * flip_shape(shape)
 * Takes a shape structure that decreases in y and
 * flips it in place such that it now increases in y.
 *
 * end_ptr should point one ENTRY past the Y_EOL flag in
 * the data field of the shape (to be consistent with Close_Shape).
 *
 ****/
static void
flip_shape(shape, end_ptr)
/*    --needs--                  */
	SHAPE	shape;
FAST	ENTRY	*end_ptr;
{
/*    --uses--                   */
FAST	ENTRY	*top_ptr;
FAST	ENTRY	temp;
/* 
 * First flip order of start and end X flags 
 */
	shape->shape_flags = 0;
	top_ptr = Get_Shape(shape, shape_data);
	end_ptr -= 6;
/* 
 * Now flip order of pixel data in shape 
 */
	while (top_ptr < end_ptr)
	  {
	   temp = *top_ptr;		/* y start */
	   *(top_ptr++) = *end_ptr;
	   *(end_ptr++) = temp;
	   temp = *top_ptr;		/* y end */
	   *(top_ptr++) = *end_ptr;
	   *(end_ptr++) = temp;
	   temp = *top_ptr;		/* x start */
	   *(top_ptr++) = *end_ptr;
	   *(end_ptr++) = temp;
	   temp = *top_ptr;		/* x end */
	   *(top_ptr++) = *end_ptr;
	   *end_ptr = temp;
	   top_ptr++;
	   end_ptr -= 8;
	  }
}

#ifdef	CUBIC_BSPLINE
/****
 *
 * sh_subdivide_bin_bspline(A, cv1, cv2)
 * subdivides a cubic bspline.
 * 
 * A1=(A+B)/2, B1=A2=(A+6B+C)/8 
 * C1=B2=(C+B)/2, D1=C2=(B+6C+D)/8, 
 * D2=(C+D)/2
 *
 ****/
void
sh_subdivide_bin_bspline(et)
/*    --needs--                  */
FAST	POLY_EDGE *et;
{
/*    --uses--                   */
	POINT_B2D A;
	POINT_B2D B;
	POINT_B2D C;
	POINT_B2D D;
FAST	POLY_EDGE *new_et;

	A.x = et->xstart.i; A.y = et->ystart.i;
	B.x = et->edge.curve_2d.x[0].i;     B.y = et->edge.curve_2d.y[0].i;
	C.x = et->edge.curve_2d.x[1].i;     C.y = et->edge.curve_2d.y[1].i;
	D.x = et->xend.i;   D.y = et->yend.i;

	Insert_Et(FB_et, et, new_et);	/* Get new edge entry */
	new_et->edge_type = CUBIC_EDGE_TYPE;

	et->xstart.i = (A.x + B.x) >> 1;
	et->ystart.i = (A.y + B.y) >> 1;
	new_et->xstart=et->edge.curve_2d.x[0].i = (A.x + C.x >> 3) + (B.x >> 2) + (B.x >> 1);
	new_et->xstart=et->edge.curve_2d.y[0].i = (A.y + C.y >> 3) + (B.y >> 2) + (B.y >> 1);
	new_et->edge.curve_2d.x[0].i = et->edge.curve_2d.x[1].i = (C.x + B.x) >> 1;
	new_et->edge.curve_2d.y[0].i = et->edge.curve_2d.y[1].i = (C.y + B.y) >> 1;
	new_et->edge.curve_2d.x[1].i=et->xend.i = (B.x + D.x >> 3) + (C.x >> 2) + (C.x >> 1);
	new_et->edge.curve_2d.x[1].i=et->yend.i = (B.y + D.y >> 3) + (C.y >> 2) + (C.y >> 1);
	new_et->xend.i = (C.x + D.x) >> 1;
	new_et->xend.i = (C.y + D.y) >> 1;
}

#endif	/* CUBIC_BSPLINE */

/****
 *
 * sh_subdivide_bin_bezier(A, cv1, cv2)
 * subdivides a cubic bezier.
 *
 * A1 = A, B1 = (A+B)/2, C1 = ((A+B)/2 + (B+C)/2)/2
 * D1 = (((A+B)/2 + (B+C)/2)/2 + ((B+C)/2 + (C+D)/2)/2)/2 
 *
 ****/
void
sh_subdivide_bin_bezier(et)
/*    --needs--                  */
FAST	POLY_EDGE *et;
{
/*    --uses--                   */
	POINT_B2D A;
	POINT_B2D B;
	POINT_B2D C;
	POINT_B2D D;
	fract Ex, Ey;
FAST	POLY_EDGE *new_et;

	A.x = et->xstart.i; A.y = et->ystart.i;
	B.x = et->edge.curve_2d.x[0].i;     B.y = et->edge.curve_2d.y[0].i;
	C.x = et->edge.curve_2d.x[1].i;     C.y = et->edge.curve_2d.y[1].i;
	D.x = et->xend.i;   D.y = et->yend.i;

	Insert_Et(FB_et, et, new_et);	/* Get new edge entry */
	new_et->edge_type = CUBIC_EDGE_TYPE;

	new_et->xend.i = D.x; new_et->yend.i = D.y;		/* D2 */
	et->edge.curve_2d.x[0].i = (A.x + B.x) >> 1;				/* B1 */ 
	et->edge.curve_2d.y[0].i = (A.y + B.y) >> 1;
	new_et->edge.curve_2d.x[1].i = (C.x + D.x) >> 1;			/* C2 */ 
	new_et->edge.curve_2d.y[1].i = (C.y + D.y) >> 1;
	Ex = (C.x + B.x) >> 1; Ey = (C.y + B.y) >> 1;
	et->edge.curve_2d.x[1].i = (et->edge.curve_2d.x[0].i + Ex) >> 1;			/* C1 */ 
	et->edge.curve_2d.y[1].i = (et->edge.curve_2d.y[0].i + Ey) >> 1;
	new_et->edge.curve_2d.x[0].i = (new_et->edge.curve_2d.x[1].i + Ex) >> 1;		/* B2 */ 
	new_et->edge.curve_2d.y[0].i = (new_et->edge.curve_2d.y[1].i + Ey) >> 1;
	new_et->xstart.i=et->xend.i=(et->edge.curve_2d.x[1].i + new_et->edge.curve_2d.x[0].i) >> 1;/*D1&A2*/
	new_et->ystart.i=et->yend.i=(et->edge.curve_2d.y[1].i + new_et->edge.curve_2d.y[0].i) >> 1;
}
#endif	/* NEWSHAPE */
