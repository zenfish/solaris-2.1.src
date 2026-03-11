#ident "@(#)flconic.c	1.3 91/07/07 LIBSHAPES_DI SMI"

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
 *	 @@@   @@@   @   @  @@@   @@@@ 
 *	@     @   @  @@  @   @   @    
 *	@     @   @  @ @ @   @   @   
 *	@     @   @  @  @@   @   @   
 *	 @@@   @@@   @   @  @@@   @@@@
 *
 *	Load a list of carrays with the pixel description
 *	of a series of conic curves.
 *
 ****/
#include <math.h>
#include "di/shapes.h"
#include "di/fb_render.h"

typedef struct conic			/* Structure to store conic params */
  {
   Sgn32  Ax, Ay, Bx, By, Cx, Cy;       /* int conic control points */
   Sgn32  num, den;			/* numerator & denominator for sharpness */
					/* conic tracing differences */
  } CONIC;

typedef struct conic_coeff		/* Structure to store conic params */
  {
   Sgn32 F, Fx, Fy, Fx_err, Fxx, Fyy, Fxy;
  } CONIC_COEFF;

typedef struct fl_conic_coeff
  {
   double F, Fx, Fy, Fx_err, Fxx, Fyy, Fxy;
  } fl_CONIC_COEFF;



void	subdivide_conic();
#define BIG_CONIC 180
#define K4 11
#define K3 22
#define K2 44
#define K1 90 

/****
 *
 * sh_render_conic:  convert an edge table list of conic curve descriptions 
 *                   into shape pixel descriptions.
 *
 *                   Note that rational conic control points should
 *		     be in the form (x,y,w), NOT (xw, yw, w). If this
 *		     doesn't make sense; don't worry: you'll probably
 *		     do it right then anyways.
 *
 ****/
void
sh_render_conic(et)
/*    --needs--                  */
	POLY_EDGE *et;
{

/*     --calls--                 */
extern	SHAPE pitteway_tracing_conic(); 
extern	void	carvev();
extern	void	rationalize();

/*     --uses--                  */
FAST	POLY_EDGE 	*last_et, *next_et;	/* carray ptr */
	CONIC		conic;		/* Structure for intermediate params */
	Sgn32		ix, iy; 	/* increments each axis */
	Sgn32		null_terminated =1;

    /* Temporarily terminate edge table chain.  */
    if ((Get_Et(FB_et, ET_LAST))->nxt != NULL)  {
	   (Get_Et(FB_et, ET_LAST))->nxt = NULL;
	   null_terminated = 0;
    }
    do {
	/* For consistency w/ rest of Shape, floor endpoints before rendering */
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
	carvev(et);

	do {
	    Sgn32	begptx, begpty, endptx, endpty; /* start & end pixel */
	    Sgn32 	xcnt, ycnt, bitsoffract, n1, n2;

	    begptx = irint(et->xstart.f); 
	    begpty = irint(et->ystart.f);
	    endptx = irint(et->xend.f);
	    endpty = irint(et->yend.f);
	    xcnt = begptx - endptx;	if (xcnt<0) xcnt = -xcnt;
	    ycnt = begpty - endpty;	if (ycnt<0) ycnt = -ycnt;
	    n1 = xcnt>ycnt ? xcnt : ycnt;  /* max dimension */
	    if (n1 <= K4) bitsoffract = 4;
	    else if (n1 <= K3) bitsoffract = 3;
	    else if (n1 <= K2) bitsoffract = 2;
	    else if (n1 <= K1) bitsoffract = 1;
	    else bitsoffract = 0;

	    /* round conic into FIXEDPOINT with bitsoffract fractional bits */
	    n1 = 1 << bitsoffract; /* number fract bits to be truncated */
	    conic.Ax = irint( et->xstart.f * n1);
	    conic.Ay = irint( et->ystart.f * n1);	
	    conic.Cx = irint( et->xend.f * n1);
	    conic.Cy = irint( et->yend.f * n1);
	    conic.Bx = irint( et->edge.curve_2d.x[0].f * n1);
	    conic.By = irint( et->edge.curve_2d.y[0].f * n1);

	    /* Rationalize (get numerator/denominator) for the sharpness  */
	    rationalize(&conic, et->edge.curve_2d.w[0].f);

	    /* Set flags ix iy to remember movement direction */
	    iy = (et->yend.f < et->ystart.f) ? -1 : 1;

	    /* 
	     * for consistency with rest of Shapes, the edge
	     * table must match the integer start and end points 
	     */
	    et->xstart.f = begptx;
	    et->ystart.f = begpty;
	    et->xend.f = endptx;
	    et->yend.f = endpty; 
	    /* Sort so that conics are drawn top to bottom in the 1st quadrant*/
	    if (iy == -1) {	    
		register int tmp;	/* swap begpt, endpt and a & C points */
		tmp = begptx; begptx = endptx; endptx = tmp;
		tmp = begpty; begpty = endpty; endpty = tmp;
		tmp = conic.Ax; conic.Ax = conic.Cx; conic.Cx = tmp;
		tmp = conic.Ay; conic.Ay = conic.Cy; conic.Cy = tmp;
	    }

	    {
		Sgn32	dispx, dispy; /* start & end pixel */
		/* compute the displacement of begpt relative to conic.Ai */
		dispx = (begptx << bitsoffract) - conic.Ax;
		dispy = (begpty << bitsoffract) - conic.Ay;

		/* mirror x-coord when necessary, set flag ix=-1 */
		if (conic.Cx < conic.Ax) { 
		    conic.Ax = -conic.Ax;	conic.Bx = -conic.Bx; 
		    conic.Cx = -conic.Cx;	
		    ix = -1;			dispx = -dispx; /* reverse */
		} else ix = 1;

		    /* Compute coefficients of the 2nd order polynomial 
		     *  (alpha)*x*x + 2*(beta)*x*y + (gamma)*y*y +
		     *  2*(delta)*x + 2*(epsilon)*y + (zeta) = 0
		     *  and the tracing differences F, Fx, Fy, Fxx, Fxy, Fyy, Fx_err
		     *  Finally, compute Pixel array using Pitteway
		     *  If possible, merge successive shapes. Curves
		     *  curve can be used if the end pixel for the previous
		     *  is the same as the first pixel of the current curve
		     *  AND the y increment direction is the same for the two curves
		     */
		et->edge.curve_2d.shape = (SHAPE) pitteway_tracing_conic( 
				    &conic, dispx, dispy, bitsoffract, 
				    begptx, begpty, xcnt, ycnt, ix, iy);
	    }
	    /**** WHAT DO WE DO IF THERE IS AN ERROR ???? ****/
	    if (et->edge.curve_2d.shape == NULL) break;

	    et->edge_type = SHAPE_EDGE_TYPE;
	    last_et = et;
	    et = et->nxt;
	}   while ( et != next_et);
    } while ((et) && (et->edge_type & CONIC_EDGE_TYPE)); 

    /* If necessary, reset the last edge table entry next pointer 
     * to the end of the chain. */
    if (!null_terminated) {
	   last_et->nxt = Get_Et(FB_et, ET_CUR);
	   Set_Et(FB_et, ET_LAST, last_et);
    }
    return;
}

/****
 *
 *  carve*(carray)
 *   
 *  Carve source fract triangles into smaller triangles
 *  at vertical and horizontal tangents 
 *  and to make sure that abs(dx) and abs(dy) are <= 180
 *  and 1/5 < sharpness < 3.87.
 *   
 *       carvev - subdivide for vertical points of inflection 
 *	 carveh - subdivide for horizontal points of inflection 
 *	 carves - subdivide if curve has regions of high curvature
 *   
 ****/

static void
carvev(src)
/*    --needs--                  */
FAST 	POLY_EDGE	*src;
{

/*     --calls--                 */
extern	void		carveh();
extern	float		tangent_point();

/*     --uses--                  */
FAST	float		t;

	/* Test for vertical maximum */
	if (src->edge.curve_2d.x[0].f > src->xstart.f &&
	    src->edge.curve_2d.x[0].f > src->xend.f ||
	    src->edge.curve_2d.x[0].f < src->xstart.f &&
	    src->edge.curve_2d.x[0].f < src->xend.f) {
		/* subdivide at a vertical tangent */
	    t = tangent_point(src->xstart.f, src->edge.curve_2d.x[0].f, src->xend.f, 
		src->edge.curve_2d.w[0].f);
	    if (t == 0.0 || t == 1.0)
		goto whole;			/* A or C x lineup B */
	    subdivide_conic(src, t);		/* 2 arcs, cut at `t' */
	    carveh(src->nxt);			/* carve both */
	}
whole:	carveh(src);				/* carve only at horizontal tangent */
}

static void
carveh(src)
/*    --needs--                  */
FAST 	POLY_EDGE	*src;
{

/*     --calls--                 */
extern	float		tangent_point();
extern	void		carves();

/*     --uses--                  */
FAST	float		t;

	/* Test for horizontal maximum */
 	if (src->edge.curve_2d.y[0].f > src->ystart.f &&
	    src->edge.curve_2d.y[0].f > src->yend.f ||
	    src->edge.curve_2d.y[0].f < src->ystart.f &&
	    src->edge.curve_2d.y[0].f < src->yend.f) {
	    /* subdivide at a horizontal tangent  */
	    t = tangent_point(src->ystart.f, src->edge.curve_2d.y[0].f, src->yend.f, 
		src->edge.curve_2d.w[0].f);
	    if (t == 0.0 || t == 1.0)
		goto whole;
	    subdivide_conic(src, t);
	    carves(src->nxt);				/* carve both for sharpness*/
	}
whole:	carves(src);
}

static void
carves(src)		/* last pass, check dx, dy, sharpness */
/*    --needs--                  */
FAST	POLY_EDGE	*src;
{
	if (src->edge.curve_2d.w[0].f > 4.0 || src->edge.curve_2d.w[0].f < 0.2 
/*
	    || abs(src->xend.f - src->xstart.f) > BIG_CONIC 
	    || abs(src->yend.f - src->ystart.f) > BIG_CONIC 
*/
	   ) {
	     subdivide_conic(src, 0.5);
	     carves(src->nxt);
	     carves(src);
	} else { /* Check for bad curves introduced by mathematical inaccuarcies.  */  
		FAST float mn, mx;
		
		if (src->ystart.f > src->yend.f) 
		    mx = src->ystart.f, mn = src->yend.f; 
		else
		    mn = src->ystart.f, mx = src->yend.f;
		if ( src->edge.curve_2d.y[0].f > mx) 
		    src->edge.curve_2d.y[0].f = mx;
	 	else if (src->edge.curve_2d.y[0].f < mn) 
		    src->edge.curve_2d.y[0].f = mn;
		if (src->xstart.f> src->xend.f) 
		    mx = src->xstart.f, mn = src->xend.f;
		else
		    mn = src->xstart.f, mx = src->xend.f;
		if ( src->edge.curve_2d.x[0].f > mx) 
		    src->edge.curve_2d.x[0].f = mx;
	 	else if (src->edge.curve_2d.x[0].f < mn) 
		    src->edge.curve_2d.x[0].f = mn;
	}
}

/****
 *
 * tangent_point(a,b,c,s)
 * Compute half arc tangent of the triangle, assumes 0 <= r <= 1
 *   
 * Following Siggraph-85, last line of p.153, problem is to solve
 * S(A-B)(1-t)^2+(A-C)(1-t)t+S(B-C)t^2 = 0.  LHS/(S(1-t)^2) is
 * c + ((a+c)/S)l + al^2 where a = B-C, c = A-B, a+c = A-C, l = t/(1-t).
 * f |c|<=|a| set r = c/a and solve r + 2bl + l^2 = 0
 * where b = (1+r)/2S (and dually if c>a), thus:
 *     
 * Returns 0 if A lines up with B
 *	   1 if C lines up with B
 *	   slope if otherwise
 ****/
static float
tangent_point(A, B, C, S)
/*    --needs--                  */
	float	A, B, C;
	float	S;
{

/*     --uses--                  */
	float	a, b, c, r, p, t, twoS;

	if ((c = A-B) == 0)		return 0;
	if ((a = B-C) == 0)		return 1;
	if (S >= 1000)			return 0.5;	/* very sharp */
	twoS = 2*S;
	if (abs(c) <= abs(a))
	  {
	   if (S == 0.0 )		return 0;
	   if ((r = c/a) == 0.0)	return 0;
	   b = (1 + r)/ twoS;
	   p = (abs(r) < 1.0/256) ? -0.5 * r/b : sqrt(b*b - r) - b;
	   t = p/ (1 + p);
	  } else {
	   if (S == 0.0 )		return 1;
	   if ((r = a/c) == 0)		return 1;
	   b = (1 + r)/ twoS;
	   p = (abs(r) < 1.0/256) ? -0.5 * r/b : sqrt(b*b - r) - b;
	   t = 1 / (1 + p);
	  }
	return t;
}


/****
 * rationalize(carray)
 * Compute the numerator and denominator for a fraction
 ****/
static void
rationalize(src, sharpness)
/*    --needs--                  */
FAST	CONIC		*src;
FAST	float		sharpness;
{

/*     --uses--                  */
FAST	Sgn32   hn, ln, mn, hd, ld, md, hsd, lsd, msd;	
	Sgn32   delta, absdelta;	
	Sgn32   tol;			/* tolerance stopping condition for rational */
	Sgn32   sh;			/* sharpness square */

	/* compute sharpness square, round and convert sh to have 8 fract bits */
	sh = irint(sharpness*sharpness *(1<<8));	
	if (sh==0) { src->num = 0;	src->den = 1; return; }
	/* set tolerance to 2^ -5, the higher the sharpness, the smaller the error */; 
	/* therefore, if s^2 >12.0 increase tolerance to 2^ -4 */; 
	tol = (sh > 3072 ) ? 5 : 4; 	
	    /* search in the Farey sequence */
	    /* set hn and ln to contain 8 fract bits to minimize inner loop cost */ 
	mn = sh >> 8;				/* mn = the floor of sh */
	ln = mn << 8;				/* ln contains 8 fract bits */
	if (((sh - ln) << tol) < sh) { 		/* check tolerance of ln */
	    src->num = mn; src->den = 1;    return; 
	}
	hn= ln + 256;				/* hn = the ceiling of sh */
	if (((hn - sh ) << tol) < sh) {		/* check tolerance of hn */
	    src->num = mn+1; src->den = 1;   return;	
	}
	ld = hd = 1;
	lsd = hsd = sh;
	mn = hn + ln;		
	md = hd + ld;
	do {
	        msd = hsd + lsd;
	    	delta = (msd - mn);
		absdelta = (delta < 0) ? -delta : delta;
		if ( (absdelta << tol) < msd ) break;	    	    
	    	if ( delta <= 0 ) {		/* middle to low */
		    hn = mn; hd = md; hsd = msd;
		} else {			/* middle to high */
		    ln = mn; ld = md; lsd = msd;
		}
		mn = hn + ln;
		md = hd + ld;
	} while (1);
	    /* drop the fract bits, note: no error introduced */
	src->num = mn >> 8;
	src->den = md;
}

       /* Warning: This is turned into a macro to sync 
	* the integer and flt pitteway algorithm.
	*/
#define compute_alpha_beta_gamma_delta_epsilon(src)				\
{										\
	bx = src->Cy - src->Ay;							\
	by = src->Ax - src->Cx;			/* bx, by : [-150,150] */	\
	if (src->num == 0) { 	/* straight line:  special case */		\
straight:  	alpha = beta = gamma =0;					\
		delta = bx; epsilon = by;					\
	} else {								\
	nax = src->By - src->Cy;						\
	nay = src->Cx - src->Bx;		/* ax, ay : [-150,150] */	\
	nax *= src->num,  nay *= src->num;	/* nax, nay : [-2250,2250] */	\
	cx = src->Ay - src->By;							\
	cy = src->Bx - src->Ax;			/* cx, cy : [-150,150] */	\
	m1 = nax * cy,  m2 = nay * cx;		/* naxcy, ncxay : long */	\
	if (m1 == m2)  goto straight;						\
	dbx = src->den * bx; 			/* dbx : [-3750,3750] */	\
	dby = src->den * by; 			/* dby : [-3750,3750] */	\
	beta    =  dbx * by - 2 * ( m1 + m2 );					\
	alpha   =  dbx * bx - 4 * (nax * cx);					\
	gamma   =  dby * by - 4 * (nay * cy);					\
	az = by * cx - cy * bx;			/* -az : [-11250,11250] */	\
	delta = epsilon = 2 * src->num * az;	/* delta = -2 n cx az */	\
	delta   *=  cx;				/* epsilon = -2 n cy az */	\
	epsilon *=  cy; 			/* zeta    =  0; */		\
	if ((delta < 0) || (( delta -alpha*by + beta*bx ) < 0) ) {		\
		alpha = - alpha,   beta  = - beta;				\
		gamma = - gamma;						\
		delta = - delta;   epsilon = - epsilon;				\
	    }									\
	}									\
}


/****
 *
 * pitteway_tracing_conic(src, dispx, dispy, bitsoffract)
 * Compute 6 coefficients of the quadratic for the conic
 *   
 * Assures alpha >= 0 always
 * assume arc fits in box [-180,180]x[-180,180], s <= 3
 * Result is exact, essential to preserve exact semantics when modifying code.
 * Important: the implicitize computation is done by assuming shifting A to orgin 
 ****/
static SHAPE
pitteway_tracing_conic(src, dispx, dispy, bitsoffract,
		       begptx, begpty, xcnt, ycnt, ix, iy)
/*    --needs--                  */
FAST	CONIC		*src;
	Sgn32		dispx, dispy;	/* start pixel offset */
	int 		bitsoffract;
FAST	Sgn32		begptx, begpty;	/*  start pixel  */
FAST	Sgn32		xcnt, ycnt;	/*  delta pixel  */
FAST	Sgn32		ix, iy;		/*  move direction  */
{
/*     --uses--                  */
extern SHAPE pitteway_algorithm();
extern SHAPE flt_pitteway_tracing_conic();
FAST	Sgn16		nax, nay, az, bx, by, cx, cy, dbx, dby;
FAST	SHAPE		shape;
FAST	CONIC_COEFF	coe;
FAST	Sgn32		m1, m2;
	Sgn32     alpha, beta, gamma,    /* Implicit conic equation parameters */
		  delta, epsilon;	 /* zeta = 0 */

	/* Initialize carray header, If 0 height, return one pixel shape */
	if ( (xcnt + ycnt) <= 0) {
	     shape = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	     shape->SHAPE_XMIN = begptx++;
	     shape->SHAPE_YMIN = begpty++;
	     shape->SHAPE_XMAX = begptx;
	     shape->SHAPE_YMAX = begpty;
	     return (shape);
	}

	/* big conic, always bitsoffract ==0 */
	if (xcnt > BIG_CONIC || ycnt > BIG_CONIC) 
	return((SHAPE) flt_pitteway_tracing_conic(src, dispx, dispy, 
				    begptx, begpty, xcnt, ycnt, ix, iy));


       /* expand determinants for a,b,c to get a = ax*x+ay*y+az etc. 
	* expand d*b**2-n*4*a*c using inverse  
	* then compute the derivatives df/dx in a and c (at least one
	* must be non-zero and if both are non zero they must have
	* the same sign) and use them to normalize the signs of the
	* coefficients so that they produce non-negative derivatives
	* (alpha*Ax)+(beta*Ay)+delta) > 0 || (alpha*Cx)+(beta*Cy)+delta) > 0
	* after translation Ax=0, Ay=0, Cx=Cx-Ax, and Cy = Cy-Ay 
	*/

	compute_alpha_beta_gamma_delta_epsilon(src);

	/* COMPUTE the tracing differences of conic implicit equation :
		F = ((A*x+2*B*y+2D)*x)+((C*y+2E)*y)+F
		Fx = ((2*x+1)*A)+(2*B*y)+2D
		Fy = ((2*y+1)*C)+(2*B*x)+2E
		Fxx = 2*A	Fxy = 2*B	Fyy = 2*C
	 * Remind: the implicite form was computed with src->Ai at the origin
	 */
	if ( bitsoffract ) {
	    FAST Sgn32 x0, y0, half;
    	        /* Align all finite differences to have 3*bitsoffract bits
		 * of fraction. All differences are exact on that precision
		 * except F needs 4*bitsoffract bits. We discard fract bits 
		 * of F since F is only tested agains zero so that 
		 * (i) the result is aligned with 3 * bitsoffract and
		 * (ii) the results of tests with zero are unaffected.
		 */
    	    half = 	(1 << bitsoffract) >>1;  
    	    x0 = dispx + half;	/* x0 + 0.5 */
    	    y0 = dispy + half;	/* y0 + 0.5 */
	    coe.Fx_err = 	alpha << bitsoffract;  
	    coe.Fyy = 		gamma << bitsoffract;
		/* delicate arithmetic! F can overflow before the right shift */
	    m1 = x0 * alpha + 2 * y0* beta + 2 * delta;
	    m2 = y0 * gamma + 2 * epsilon;
	    coe.F   =  (x0 * m1 + y0 * m2) >> bitsoffract;
	    coe.Fx =  2 * (x0 * alpha + y0* beta + delta) + coe.Fx_err;
	    coe.Fy =  2 * (y0 * gamma + x0* beta + epsilon) + coe.Fyy;
	} else {  /* bitsoffract ==0 */
	    /* compute initial tracing differences at <x=0.5, y=0.5> */
	    coe.Fx_err = alpha;	    
	    coe.Fyy = gamma;
	    coe.Fx =  2 * (delta + alpha) + beta;
	    coe.Fy =  2 * (epsilon + gamma) + beta;
		/* compute F = ((A*x+2*B*y+2D)*x)+((C*y+2E)*y) */
	    coe.F   = delta + epsilon + ((alpha+gamma + 2*beta )>>2 );
	}
	coe.Fxx = 2 * coe.Fx_err;		/* 2 * alpha */
	coe.Fxy = 2 * (beta << bitsoffract); 	/* 2 * beta */
	coe.Fyy *= 2 ;				/* 2 * gamma */
	return( (SHAPE) pitteway_algorithm(&coe, begptx, begpty, xcnt, ycnt, ix, iy));
}

static SHAPE
flt_pitteway_tracing_conic(src, dispx, dispy, begptx, begpty, xcnt, ycnt, ix, iy)
/*    --needs--                  */
FAST	CONIC		*src;
	Sgn32		dispx, dispy;	/* start pixel offset */
FAST	Sgn32		begptx, begpty;	/*  start pixel  */
FAST	Sgn32		xcnt, ycnt;	/*  delta pixel  */
FAST	Sgn32		ix, iy;		/*  move direction  */
{
/*     --uses--                  */
extern SHAPE flt_pitteway_algorithm();
FAST	Sgn32		nax, nay, az, bx, by, cx, cy, dbx, dby;
FAST	fl_CONIC_COEFF	coe;
FAST	double		m1, m2;
	double  alpha,                /* Implicit conic equation parameters */
		beta,		      /* zeta = 0 */
		gamma,
		delta,
		epsilon;

	compute_alpha_beta_gamma_delta_epsilon(src);

	coe.Fx_err = alpha;	    
	coe.Fyy = gamma;
	coe.Fx =  2 * (delta + alpha) + beta;
	coe.Fy =  2 * (epsilon + gamma) + beta;
		/* compute F = ((A*x+2*B*y+2D)*x)+((C*y+2E)*y) */
	coe.F   = delta + epsilon + ((alpha+gamma + 2*beta )*0.25 );
	coe.Fxx = 2 * coe.Fx_err;		/* 2 * alpha */
	coe.Fxy = 2 * beta;			/* 2 * beta */
	coe.Fyy *= 2 ;				/* 2 * gamma */
	return( (SHAPE) flt_pitteway_algorithm(&coe, begptx, begpty, xcnt, ycnt, ix, iy));
}

#undef compute_alpha_beta_gamma_delta_epsilon()

/****
 *
 * pitteway_algorithm(src,px,py, ix, iy)
 *
 * Form the Pixel array for the conic from the quadratic
 * use Pitteway's algorithm
 * discretize implicit conic
 * assumes tracking is down and to the left, with Y major
 * returns pointer to next Pixel item free
 ****/
static SHAPE
pitteway_algorithm(src, px, py, xcnt, ycnt, ix, iy)
/*    --needs--                  */
FAST	CONIC_COEFF	*src;
FAST	Sgn32		px, py;		/*  start pixel  */
FAST	Sgn32		xcnt, ycnt;	/*  delta pixel  */
FAST	Sgn32		ix, iy;		/*  move direction  */
{	
/*     --uses--                  */
FAST	SHAPE		shape;
FAST	ENTRY  		*point_er;	/* for point_gen() */
FAST	Sgn32		nn;
	Sgn32		sx;

	/* Important: turn  <xcnt,ycnt> into the end point of the curve
	 * to eliminate the computation of --xcnt and --ycnt 
	 */
	nn = (ycnt+2) * 5 * sizeof(ENTRY) + sizeof(struct class_SHAPE);
	xcnt = ix>0 ? px + xcnt : px - xcnt;  
	ycnt = py + ycnt;

	shape = Temp_Shape(SHAPE_FIXSIZE, nn);
	shape->SHAPE_XMIN = ix > 0 ? px : xcnt;
	shape->SHAPE_XMAX = ix > 0 ? xcnt+1 : px+1; 
	shape->SHAPE_YMIN = py;
	shape->SHAPE_YMAX = ycnt+1;
	point_er = Get_Shape(shape, shape_data);
      {
	 FAST Sgn32 	Err, F, Fx, Fy, Fxx, Fyy, Fxy;

#define output_pixel() 								\
	{									\
	    *point_er++ = (py);	*point_er++ = (++py);				\
	    if (sx==px) { *point_er++ = (px); 	*point_er++ = (px)+1; }		\
	    else if ((sx) < (px)) { *point_er++ = (sx); *point_er++ = (px); }	\
	    else { *point_er++ = (px)+1; 	*point_er++ = (sx)+1; }		\
	    sx = px; 								\
	    *point_er++ = X_EOL;						\
	}

	F = src->F, Fx = src->Fx, Fy = src->Fy, Err = src->Fx_err;
	Fxx = src->Fxx, Fyy = src->Fyy, Fxy = src->Fxy;
	sx = px;			/* starting x now */
	if ( px==xcnt || py==ycnt ) goto end_curve;  	/* if conic is not a line */

	/* enter conic machine here */
	for (;;) {		
	    if (Err > 0) {		/* df/dx = 0 line is above conic segment */
		while (Err > Fx || F < 0) {
		    if ( (px+=ix) == xcnt) 		goto  end_curve;
		    F += Fx, Fx += Fxx, Fy += Fxy; 
		}
	    } else {			/* df/dx = 0 line is below conic segment */
		while (Err <= Fx && F < 0) {
		    if ( (px+=ix) == xcnt) 		goto  end_curve;
		    F += Fx, Fx += Fxx, Fy += Fxy; 
		}
	    }
	    output_pixel();
	    if (py == ycnt) 			goto  end_curve; 
	    F += Fy, Fx += Fxy, Fy += Fyy; 
	}
end_curve:
	if (px != xcnt) px = xcnt;
	++ycnt;		/* to match py incremented in output_pixel() */
	do { 
		output_pixel();
	} while (py != ycnt);
	*point_er++ = Y_EOL;
	shape = Close_Shape(shape, point_er);
	if (ShapeHasData(shape)) shape->shape_flags = SHAPE_SPECIAL;
	return shape;
    }
}

static SHAPE
flt_pitteway_algorithm(src, px, py, xcnt, ycnt, ix, iy)
/*    --needs--                  */
FAST	fl_CONIC_COEFF	*src;
FAST	Sgn32		px, py;		/*  start pixel  */
FAST	Sgn32		xcnt, ycnt;	/*  delta pixel  */
FAST	Sgn32		ix, iy;		/*  move direction  */
{	

/*     --uses--                  */
FAST	SHAPE		shape;
FAST	ENTRY  		*point_er;	/* for point_gen() */
FAST	Sgn32		nn;
	Sgn32		sx;

	if ( (xcnt + ycnt) <= 0) {
	     shape = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	     shape->SHAPE_XMIN = px++;
	     shape->SHAPE_YMIN = py++;
	     shape->SHAPE_XMAX = px;
	     shape->SHAPE_YMAX = py;
	     return (shape);
	}

	nn = (ycnt+2) * 5 * sizeof(ENTRY) + sizeof(struct class_SHAPE);

	xcnt = ix>0 ? px + xcnt : px - xcnt;  
	ycnt = py + ycnt;

	shape = Temp_Shape(SHAPE_FIXSIZE, nn);
	shape->SHAPE_XMIN = ix > 0 ? px : xcnt;
	shape->SHAPE_XMAX = ix > 0 ? xcnt+1 : px+1; 
	shape->SHAPE_YMIN = py;
	shape->SHAPE_YMAX = ycnt+1;
	point_er = Get_Shape(shape, shape_data);
      {
	 FAST double 	Err, F, Fx, Fy, Fxx, Fyy, Fxy;

#define output_pixel() 								\
	{									\
	    *point_er++ = (py);	*point_er++ = (++py);				\
	    if (sx==px) { *point_er++ = (px); 	*point_er++ = (px)+1; }		\
	    else if ((sx) < (px)) { *point_er++ = (sx); *point_er++ = (px); }	\
	    else { *point_er++ = (px)+1; 	*point_er++ = (sx)+1; }		\
	    sx = px; 								\
	    *point_er++ = X_EOL;						\
	}

	F = src->F, Fx = src->Fx, Fy = src->Fy, Err = src->Fx_err;
	Fxx = src->Fxx, Fyy = src->Fyy, Fxy = src->Fxy;
	sx = px;			/* starting x now */
	if ( px==xcnt || py==ycnt ) goto end_curve;  	/* if conic is not a line */

	/* enter conic machine here */
	for (;;) {		
	    if (Err > 0) {		/* df/dx = 0 line is above conic segment */
		while (Err > Fx || F < 0) {
		    if ( (px+=ix) == xcnt) 		goto  end_curve;
		    F += Fx, Fx += Fxx, Fy += Fxy; 
		}
	    } else {			/* df/dx = 0 line is below conic segment */
		while (Err <= Fx && F < 0) {
		    if ( (px+=ix) == xcnt) 		goto  end_curve;
		    F += Fx, Fx += Fxx, Fy += Fxy; 
		}
	    }
	    output_pixel();
	    if (py == ycnt) 			goto  end_curve; 
	    F += Fy, Fx += Fxy, Fy += Fyy; 
	}
end_curve:
	if (px != xcnt) px = xcnt;
	++ycnt;		/* to match py incremented in output_pixel() */
	do { 
		output_pixel();
	} while (py != ycnt);
	*point_er++ = Y_EOL;
	shape = Close_Shape(shape, point_er);
	if (ShapeHasData(shape)) shape->shape_flags = SHAPE_SPECIAL;
	return shape;
    }
}

/****
 *
 * subdivide_conic(carray, t)
 * Take an arc a and parameter t and form two arcs, a1 and a2
 *   
 * NOTE: that in 1/2 case roughly come out as follows (note that
 * the roughly is there because some of these values are scaled
 * by the sharpness such that the subdivision is performed in
 * rational space)
 *
 *                                 *B
 *                                / \
 *                               /   \
 *                              /  F  \
 *                            D*---*---*E
 *                            /         \
 *                           /           \
 *                         A*             *C
 *
 * Where the output conics are A-D-F and F-E-C
 ****/
static void
subdivide_conic(src, t)
/*    --needs--                  */
FAST	POLY_EDGE	*src;
	float		t;
{
/*     --uses--                  */
FAST	POLY_EDGE	*tmp_src;
	float		S, St, Vx, Vy, Dx, Dy, Dz, Ex, Ey, Ez, Fx, Fy, Fz;
	float		sqrtrFz;
	register float	org_x, org_y;

/*
 * Get pointer to next POLY_EDGE entry in edge table and adjust pointers
 */
	Insert_Et(FB_et, src, tmp_src);
	tmp_src->edge_type = CONIC_EDGE_TYPE;
	tmp_src->xend = src->xend;	/* copy end point before translation */
	tmp_src->yend = src->yend;
/*
 * make relative to Af to reduce numerical problems
 */
	org_x = src->xstart.f; 
	org_y = src->ystart.f;
	src->edge.curve_2d.x[0].f -= org_x;    
	src->edge.curve_2d.y[0].f -= org_y;
	src->xend.f -= org_x;  
	src->yend.f -= org_y;

	S = src->edge.curve_2d.w[0].f;
	Vx = S * src->edge.curve_2d.x[0].f; 
	Vy = S * src->edge.curve_2d.y[0].f;
	if (t == 0.5)		/* midpoint_subdivision, common special case */
	  {
	   St = 0.5 * S, Dx = 0.5 * Vx, Dy = 0.5 *Vy;
	   Ex = 0.5 * (Vx + src->xend.f), Ey = 0.5 * (Vy + src->yend.f);
	   Fx = 0.5 * (Dx + Ex), Fy = 0.5 * (Dy + Ey);
	   Dz = Ez = Fz = 0.5 + St;
	   src->edge.curve_2d.w[0].f = tmp_src->edge.curve_2d.w[0].f = sqrt((double) Fz);
	  }
	else
	  {
	   St = S * t;
	   Dx = t * Vx;
	   Dy = t * Vy;
	   Ex = Vx + t * (src->xend.f - Vx);
	   Ey = Vy + t * (src->yend.f - Vy);
	   Fx = Dx + t * (Ex - Dx);
	   Fy = Dy + t * (Ey - Dy);
	   Dz = 1.0 - t + St, Ez = S - St + t;
	   Fz = Dz + t * (Ez - Dz);
	   sqrtrFz = 1.0 / sqrt( (double) Fz );
	   src->edge.curve_2d.w[0].f  = Dz * sqrtrFz;
	   tmp_src->edge.curve_2d.w[0].f  = Ez * sqrtrFz;
	  }
	tmp_src->xstart.f = src->xend.f = (Fx/Fz + org_x);  
	tmp_src->ystart.f = src->yend.f = (Fy/Fz + org_y); 
	src->edge.curve_2d.x[0].f = Dx/Dz + org_x;
	src->edge.curve_2d.y[0].f = Dy/Dz + org_y;
	tmp_src->edge.curve_2d.x[0].f = Ex/Ez + org_x;
	tmp_src->edge.curve_2d.y[0].f = Ey/Ez + org_y; 
}
#endif	/* NEWSHAPE */
