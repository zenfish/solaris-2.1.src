#ident "@(#)flcubic.c	1.2 91/07/07 LIBSHAPES_DI SMI"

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


#ifdef	NEWSHAPE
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
#include <math.h>
#include "di/shapes.h"
#include "sh_PATH.h"
#include "di/fb_render.h"

#define	BIG_BEZIER 1200	/* # steps before precision problems */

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
	void render_cubic_curve();

/*    --uses--                   */
 	POLY_EDGE *last_et, *next_et;
	/* Sgn32 basis = FB_curve_form; */
	Sgn32 null_terminated =1;

/*
 * Temporarily terminate edge table chain.
 */
	if ((Get_Et(FB_et, ET_LAST))->nxt != NULL) {
	   (Get_Et(FB_et, ET_LAST))->nxt = NULL;
	   null_terminated = 0;
	}

/*
 * Convert each edge into a pixel representation
 */
	do {
	    /* Consistent w/ rest of Shape, floor endpoints before rendering */
	    et->xstart.f = floor(et->xstart.f);
	    et->ystart.f = floor(et->ystart.f);
	    et->xend.f = floor(et->xend.f);
	    et->yend.f = floor(et->yend.f);
	    /*  
	     * Carve et into separate triangles,
	     * Based on horizontal and vertical tangents,
	     * diagonals, and whether abs(dx) and abs(dx) <= 180
	     */
	    next_et = et->nxt;
	    render_cubic_curve(et);
	    do {
		last_et = et;
		et = last_et->nxt;
	    }   while ( et != next_et);
        } while ((et) && (et->edge_type & CUBIC_EDGE_TYPE));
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

static int power_of_2(tess)
{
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
    return(tess);    
}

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

/****
 *
 * afd_cubic_curve_2D(et, ABx, ABy, BCx, BCy, CDx, CDy, flip_y)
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
 * d = initial scaling delta = 2 ^ -n 
 *
 ****/
static void
afd_cubic_curve_2D(et, ABx, ABy, BCx, BCy, CDx, CDy, flip_y)
FAST	POLY_EDGE	*et;
FAST	float 	ABx, ABy, BCx, BCy, CDx, CDy;
{
	Sgn32	tess;		/* 2^n = initial tesselation */
	FAST Sgn32	xd1, yd1, xd2, yd2;
	FAST Sgn32	xd0, yd0, xd3, yd3;
	Sgn32	shape_size;	/* maximum dy in curve */
	Sgn32   single_flag = 0;
	float 	max, min;
	Sgn32   shape_xmin, shape_xmax;

	/* y is guaranteed to be monotonic,
	 * maximum dy from convex hull and compute maximum shape size
	 */
	   shape_size = ceil( abs(et->ystart.f - et->yend.f));
	   shape_size = (shape_size + 1) * sizeof(ENTRY) * 6;

	 /* shape_xmin = min(Ax,Bx,Cx,Dx), shape_xmax = max(Ax,Bx,Cx,Dx) */
	   max = min = 	et->xstart.f;
	   if ( et->edge.curve_2d.x[0].f > max) max = et->edge.curve_2d.x[0].f;
	   else if  ( et->edge.curve_2d.x[0].f < min ) min = et->edge.curve_2d.x[0].f;
	   if ( et->edge.curve_2d.x[1].f > max) max = et->edge.curve_2d.x[1].f;
	   else if  ( et->edge.curve_2d.x[1].f < min ) min = et->edge.curve_2d.x[1].f;
	   if ( et->xend.f > max) max = et->xend.f;
	   else if ( et->xend.f < min) min = et->xend.f;
	   shape_xmin = min; shape_xmax = max;

	/*
	 * Bezier initial velocity tess = max(3*abs(Ax-Bx),3*abs(Ay-By))
	 * d0,d1,d2,d3 = polynomial basis.
	 */
	   max = abs(ABx); 
	   min = abs(ABy); if (min > max) max = min;
	   tess = 3*max;	    /* initial tesselation */
	   tess = power_of_2(tess);

	   xd1 = fractf(ABx);			/* delta AxBx */
	   yd1 = fractf(ABy);			/* delta AyBy */
	   xd2 = fractf(BCx);			/* delta CxBx */
	   yd2 = fractf(BCy);			/* delta CyBy */
	   xd3 = fractf(CDx);			/* delta DxCx */
	   yd3 = fractf(CDy);			/* delta DyCy */
	   xd3 = xd3 + xd1 - (xd2 <<1);		/* d3 = (D-A)-3(C-B) */
	   yd3 = yd3 + yd1 - (yd2 <<1);		/*    = (D-C)+(B-A)-2(C-B) */
	   xd1 += xd1 << 1;
	   yd1 += yd1 << 1;			/* d1 = 3(B-A) */
	   xd2 += (xd2 << 1) - xd1;		
	   yd2 += (yd2 << 1) - yd1;		/* d2 = 3(C-B)-3(B-A) */

	/* Convert from polynomial basis to AFD basis */
	    xd1 += xd2 + (xd3 >> tess) >> tess;	/* E=d1, F=d2, G=d3 */
	    yd1 += yd2 + (yd3 >> tess) >> tess;	/* d1 = Edt + Fdt^2 + Gdt^3 */ 
	    xd3 += xd3 << 1;
	    xd3 >>= (tess-1); 			/* d3 = 6*Gdt^3 */
	    yd3 += yd3 << 1;
	    yd3 >>= (tess-1);
	    xd2 = xd2 << 1;
	    yd2 = yd2 << 1;			/* d2 = 2*F */
	    xd2 += xd3;
	    yd2 += yd3;				/* d2 = 2*Fdt^2 + 6*Gdt^3 */

	{   /* AFD pixel state machine */
	FAST	ENTRY	*data_pt;
	FAST	Sgn32	step;
	FAST	Sgn32	dy, sx, px, py;
		POLY_EDGE *new_et;
		SHAPE	shape;

	shape = Temp_Shape(SHAPE_FIXSIZE, shape_size);
	et->edge_type = SHAPE_EDGE_TYPE;
	et->edge.curve_2d.shape = shape;
	data_pt = Get_Shape(shape, shape_data);
	step = 1 << tess;			/* #steps = 2^tess */
	xd0 = fraction(1,2);			/* offset by 0.5 */
	yd0 = fraction(1,2);			/* assuming endpoints are rounded */
	sx = py = 0;
	yd0 += yd1 >> tess;
	dy = floorfr(yd0);

	while (step > 0) {
	   assert( dy>=0 );	/* y must be monotonically increasing */
	   if (dy > 2) {	/* Adjust down if dy >2 */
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
	   } else if (dy > 0) {
	    /* Forward step if 0 < dy <= 2, if (1 < dy <= 2) interpolate point */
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
	   } else {
	    /* Forward step (0 <= dy < 1), if (-4 < dx < 4) force adjust up */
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
	} /* while */
	px = floorfr(xd0);
	New_Line(px, sx, py);
	*data_pt++ = Y_EOL;
	{
	    FAST	ENTRY	*data;
	    FAST	Sgn32	x_offset, y_offset;

	    if (flip_y){	/* initialize starting point */
		x_offset = et->xend.f;		
		y_offset = et->yend.f;
	    } else {
		x_offset = et->xstart.f;
		y_offset = et->ystart.f;	
	    }
	    data = (ENTRY *) Get_Shape(shape, shape_data);
	    while (*data != Y_EOL) {
		*data += y_offset;  data ++;	/* ymin */
		*data += y_offset;  data ++;	/* ymax */
		*data += x_offset;  data ++;	/* xmin */
		*data += x_offset;  data ++;	/* xmax */
	    	data ++;				/* XEOL */
	    }
	    shape->SHAPE_YMIN = y_offset;
	    shape->SHAPE_YMAX = y_offset + py + 1;
	    shape->SHAPE_XMAX = shape_xmax + 1; 
	    shape->SHAPE_XMIN = shape_xmin;
	}
	if ((shape = Close_Shape(shape, data_pt)) && ShapeHasData(shape))
		shape->shape_flags = SHAPE_SPECIAL;
	}
}

/*	Takes a bezier curve, splits it up into at most segments at 
 *	vertical tangents so each segment has monotonic y control points.
 */

static void 
render_cubic_curve(et)
	FAST	POLY_EDGE   *et;
{
	float		t[3];
	Sgn32		count;
	local void	carves();
	local void	subdivide_bezier();
	if (count  = ComputeBezierHorizontalTangent(et, t)) {
	    if (count == 1) 
		subdivide_bezier(et, t[0]);
	    else {
		subdivide_bezier(et, t[1]);
		carves(et->nxt);
		/* continue to split the first segment, update the parameter t[0]*/
		subdivide_bezier(et, t[0]/t[1]);		
	    }
	    carves(et->nxt);
	}	
	carves(et);
}

static void
carves(et)		/* last pass, check dx, dy, sharpness */
/*    --needs--                  */
FAST	POLY_EDGE	*et;
{
	register float	
	ABx = et->edge.curve_2d.x[0].f - et->xstart.f,
	ABy = et->edge.curve_2d.y[0].f - et->ystart.f,
	BCx = et->edge.curve_2d.x[1].f - et->edge.curve_2d.x[0].f,
	BCy = et->edge.curve_2d.y[1].f - et->edge.curve_2d.y[0].f,
	CDx = et->xend.f - et->edge.curve_2d.x[1].f,
	CDy = et->yend.f - et->edge.curve_2d.y[1].f;

	if (abs (ABx) > BIG_BEZIER || abs (ABy) > BIG_BEZIER ||
	    abs (BCx) > BIG_BEZIER || abs (BCy) > BIG_BEZIER ||
	    abs (CDx) > BIG_BEZIER || abs (CDy) > BIG_BEZIER) 
	{
	     local void subdivide_bezier();
	     subdivide_bezier(et, 0.5);
	     carves(et->nxt);
	     carves(et);
	} else { 
	    if (et->ystart.f < et->yend.f) 
		afd_cubic_curve_2D(et, ABx, ABy, BCx, BCy, CDx, CDy, 0);
	    else
		afd_cubic_curve_2D(et, -CDx, -CDy, -BCx, -BCy, -ABx, -ABy, 1);
	}
}

#define linear_interpolate(p1, p2, t) (p1+ t*(p2-p1))

/****
 *
 * subdivide_bezier(et)
 * subdivides a cubic bezier.
 *
 * A1 = A, B1 = (A+B)/2, C1 = ((A+B)/2 + (B+C)/2)/2
 * D1 = (((A+B)/2 + (B+C)/2)/2 + ((B+C)/2 + (C+D)/2)/2)/2 
 *
 ****/
static void
subdivide_bezier(et, t)
/*    --needs--                  */
FAST	POLY_EDGE *et;
FAST	float t;
{
/*    --uses--                   */
	register float Ex, Ey, tmp;
FAST	POLY_EDGE *new_et;

	Insert_Et(FB_et, et, new_et);	/* Get new edge entry */
	new_et->edge_type = CUBIC_EDGE_TYPE;

	new_et->xend.f = et->xend.f; new_et->yend.f = et->yend.f;	/* D2 */
	Ex = linear_interpolate(
	    et->edge.curve_2d.x[0].f, et->edge.curve_2d.x[1].f, t);     /* (B+C)/2 */
	Ey = linear_interpolate(
	    et->edge.curve_2d.y[0].f, et->edge.curve_2d.y[1].f, t);
	et->edge.curve_2d.x[0].f = linear_interpolate(
	    et->xstart.f, et->edge.curve_2d.x[0].f, t);			/* B1 */ 
	et->edge.curve_2d.y[0].f = linear_interpolate(
	    et->ystart.f, et->edge.curve_2d.y[0].f, t);
	new_et->edge.curve_2d.x[1].f = linear_interpolate(
	    et->edge.curve_2d.x[1].f, et->xend.f, t);			/* C2 */ 
	new_et->edge.curve_2d.y[1].f = linear_interpolate(
	    et->edge.curve_2d.y[1].f, et->yend.f, t);
	et->edge.curve_2d.x[1].f = 
	    linear_interpolate(et->edge.curve_2d.x[0].f, Ex, t);	/* C1 */ 
	et->edge.curve_2d.y[1].f = 
	    linear_interpolate(et->edge.curve_2d.y[0].f, Ey, t);
	new_et->edge.curve_2d.x[0].f = 
	    linear_interpolate(Ex, new_et->edge.curve_2d.x[1].f, t);	/* B2 */ 
	new_et->edge.curve_2d.y[0].f = 
	    linear_interpolate(Ey, new_et->edge.curve_2d.y[1].f, t);

	tmp = linear_interpolate( 
	    et->edge.curve_2d.x[1].f, new_et->edge.curve_2d.x[0].f, t); /*D1 & A2*/
	/* warning : rint(tmp) is done for shapes to round end point to int */
	et->xend.f = new_et->xstart.f = rint(tmp);
	tmp = linear_interpolate(
	    et->edge.curve_2d.y[1].f, new_et->edge.curve_2d.y[0].f, t);
	et->yend.f = new_et->ystart.f = rint(tmp);

}

#define	MINT				0.00001		    /* lower bound for param t */
#define	MAXT				(1 - MINT)	    /* upper bound for t */
#define	ZEROBOUND			(1.0e-8)

/*
 *	Computes the parameter t at the horizontal tangents of a Bezier curve
 *	to split a curve into monotonic in y direction.
 *	T must be between 0 and 1; and at most 2 horizontal tangents. 
 *	T is calculated where the derivative with respect to t is zero.	
 *	The function used is:
 *	f(t) = t*t*t(-A + 3B -3C + D) + t*t(3A - 6B + 3C) + t(-3A + 3B) + A
 *	f'(t) = 0 gives:	t = (-(A -2B + C) +- 
 *	    sqrt( (A - B)(D - C) + sq(B - C) )) / (-A + 3B -3C + D) 
 *	The parameters outside  0 <= t <= 1  are discarded. 
 *	The function also returns a count of how many t values are found. 
 */

static 
ComputeBezierHorizontalTangent(et, tptr)
FAST	POLY_EDGE   *et;
	float	    *tptr;
{
	register double	A, B, C, D, aa, bb;
	double		help, sqroot, t, t1;	/* t: to hold each solution */
	int		count =0;

	A = et->ystart.f;
	B = et->edge.curve_2d.y[0].f;
	C = et->edge.curve_2d.y[1].f;
	D = et->yend.f;
	help = ( ((A - B)*(D - C)) + ((B - C)*(B - C)) );
	if ( abs(help) < ZEROBOUND )
		sqroot = 0.0;
	else {
		if (help > ZEROBOUND)
			sqroot = sqrt((double) help);
		else return(count);
	}
	aa = (-A) + 3*(B-C) + D;
	if (abs(aa) < ZEROBOUND) {		/* symmetrical, so linear */
		t = ( (A - B) / (2*(A - 2*B + C)) );
		if ( (t >= MINT) && (t <= MAXT) ) {
			*tptr ++  = t; count++;
		}
	} else {
		bb = (-A) + (2*B) - C;
		t1 = ( (bb + sqroot) / aa);
		if ( (t1 >= MINT) && (t1 <= MAXT) ) {
			*tptr ++ = t1;	count++;
		}
		t = ( (bb - sqroot) / aa);
		if ( (t >= MINT) && (t <= MAXT) ) {
			if (count && t < t1){ /* sort t if necessary */
			    *(tptr-1) = t;
			    *tptr ++ = t1;
			} else 
			    *tptr ++ = t;
			count++;
		}
	}
	return(count);
}
#endif	/* NEWSHAPE */
