#ident  "@(#)conic.c	23.8 92/09/21 LIBSHAPES_DI SMI"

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
#include "di/shapes.h"
#include "di/fb_render.h"

#define FREPSILON	0x00000001		/* smallest possilbe fract */
#define frabs(x)        abs(x)
#define fFUZZ (1.0/50.0)
#define fclose(a,b) ((abs(a-b+fFUZZ))<2*fFUZZ)

typedef struct conic		/* Structure to store conic params */
  {
   POINT_B2D  Ai, Bi, Ci;       /* int conic control points */
   Sgn32  num, den;             /* numerator & denominator for sharpness */
   fract  sh;                   /* fract sharpeness parameter */
				/* conic tracing differences */
   Sgn32 F, Fx, Fy, Fx_err, Fxx, Fyy, Fxy;
  } CONIC;

#define sh_adj(x)	fraction(6,(x)*10)	/* sharpness correction */
static
fract	shadjust[20] = {
	    0,      sh_adj( 1), sh_adj( 2), sh_adj( 3), sh_adj( 4),
	sh_adj( 5), sh_adj( 6), sh_adj( 7), sh_adj( 8), sh_adj( 9),
	sh_adj(10), sh_adj(11), sh_adj(12), sh_adj(13), sh_adj(14),
	sh_adj(15), sh_adj(16), sh_adj(17), sh_adj(18), sh_adj(19)
};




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
sh_render_conic(start_et)
/*    --needs--                  */
	POLY_EDGE *start_et;
{

/*     --calls--                 */
extern	SHAPE	sh_pitteway();
extern	void	carvev();
extern	void	rationalize();
extern	void	implicitize_and_tracing_differences();

/*     --uses--                  */
FAST	POLY_EDGE 	*cur_et, *last_et, *next_et;	/* carray ptr */
	CONIC		conic;		/* Structure for intermediate params */
	Sgn32		ix, iy; 	/* increments each axis */
	Sgn32		null_terminated =1;

    /* Temporarily terminate edge table chain.  */
    if ((Get_Et(FB_et, ET_LAST))->nxt != NULL)  {
	   (Get_Et(FB_et, ET_LAST))->nxt = NULL;
	   null_terminated = 0;
    }
    cur_et = start_et;

    do {

	       {
		/* For consistency w/ rest of Shape, floor endpoints */
	        cur_et->xstart.i = frfloor(cur_et->xstart.i);
	        cur_et->ystart.i = frfloor(cur_et->ystart.i);
	        cur_et->xend.i = frfloor(cur_et->xend.i);
	        cur_et->yend.i = frfloor(cur_et->yend.i);
	       }

	/*  
	 * Carve cur_et into separate triangles,
	 * Based on horizontal and vertical tangents,
	 * diagonals, and whether abs(dx) and abs(dx) <= 180
	 */
	     next_et = cur_et->nxt;
	     carvev(cur_et);

	do {
	    POINT_B2D	begpt, endpt, disp; /* start & end pixel */
	    Sgn32 	xcnt, ycnt, bitsoffract, n1, n2;
	    FAST Sgn32	Ax, Ay, Cx, Cy;

# define roundfrTovarFix(a) ((a+ n2)>> n1)

	    /* Sort so that conics are drawn top to bottom in the 1st quadrant*/
	    /* Set flags ix iy to remember movement direction */
	    if (cur_et->yend.i < cur_et->ystart.i)  {	/* swap A,C points */
		iy = -1;
		Cx = cur_et->xstart.i;	Cy = cur_et->ystart.i;
		Ax = cur_et->xend.i;	Ay = cur_et->yend.i;
	    } else {
		iy = 1;
		Ax = cur_et->xstart.i;	Ay = cur_et->ystart.i;
		Cx = cur_et->xend.i;	Cy = cur_et->yend.i;
	    }

	    /* 
	     * for consistency with rest of Shapes, the edge
	     * table must match the integer start and end points 
	     */
	    cur_et->xstart.i = frround(cur_et->xstart.i);
	    cur_et->ystart.i = frround(cur_et->ystart.i);
	    cur_et->xend.i = frround(cur_et->xend.i);
	    cur_et->yend.i = frround(cur_et->yend.i);

	    begpt.x = roundfr(Ax);	    begpt.y = roundfr(Ay);
	    endpt.x = roundfr(Cx);	    endpt.y = roundfr(Cy);
	    xcnt = endpt.x - begpt.x; if (xcnt<0) xcnt = -xcnt;
	    ycnt = endpt.y - begpt.y; 
	    n1 = xcnt>ycnt ? xcnt : ycnt;  /* max dimension */
	    if (n1 <= K4) bitsoffract = 4;
	    else if (n1 <= K3) bitsoffract = 3;
	    else if (n1 <= K2) bitsoffract = 2;
	    else if (n1 <= K1) bitsoffract = 1;
	    else bitsoffract = 0;
	    /* round conic into FIXEDPOINT with bitsoffract fractional bits */
	    if ( bitsoffract >0 ) {
	       n2 = 1 << (15 - bitsoffract);  /* 0.5 in variable fract */
	       n1 = 16 - bitsoffract;	/* number fract bits to be truncated */
	       conic.Ai.x = roundfrTovarFix( Ax );
	       conic.Ai.y = roundfrTovarFix( Ay );
	       conic.Ci.x = roundfrTovarFix( Cx );
	       conic.Ci.y = roundfrTovarFix( Cy );
	       conic.Bi.x = roundfrTovarFix( cur_et->edge.curve_2d.x[0].i);
	       conic.Bi.y = roundfrTovarFix( cur_et->edge.curve_2d.y[0].i);
		/* compute the displacement of begpt relative to conic.Ai */
	       disp.x = (begpt.x << bitsoffract) - conic.Ai.x;
	       disp.y = (begpt.y << bitsoffract) - conic.Ai.y;
	    } else {
		conic.Ai = begpt;	conic.Ci = endpt;	
		conic.Bi.x = roundfr( cur_et->edge.curve_2d.x[0].i);
		conic.Bi.y = roundfr( cur_et->edge.curve_2d.y[0].i);
	    }
	    conic.sh = cur_et->edge.curve_2d.w[0].i; /* 16.16 sharpeness */

	    /* Rationalize (get numerator/denominator) for the sharpness  */
	    rationalize(&conic);

	    /* mirror against y-axis when necessary, set flag ix=-1 */
	    if (conic.Ci.x < conic.Ai.x) { 
		conic.Ai.x = -conic.Ai.x;	conic.Bi.x = -conic.Bi.x; 
		conic.Ci.x = -conic.Ci.x;	
		ix = -1;			disp.x = -disp.x; /* reverse */
	    } else ix = 1;

	    /* Compute coefficients of the 2nd order polynomial 
	     *  (alpha)*x*x + 2*(beta)*x*y + (gamma)*y*y +
	     *  2*(delta)*x + 2*(epsilon)*y + (zeta) = 0
	     *  and the tracing differences F, Fx, Fy, Fxx, Fxy, Fyy, Fx_err
	     */
	    implicitize_and_tracing_differences(&conic, &disp, bitsoffract);

	    /*  Finally, compute Pixel array using Pitteway
	     *  If possible, merge successive shapes. Curves
	     *  curve can be used if the end pixel for the previous
	     *  is the same as the first pixel of the current curve
	     *  AND the y increment direction is the same for the two curves
	     */
	    cur_et->edge.curve_2d.shape = 
		(SHAPE)sh_pitteway(&conic, begpt.x, begpt.y, xcnt, ycnt, ix, iy);
		/**** WHAT DO WE DO IF THERE IS AN ERROR ???? ****/
	    if (cur_et->edge.curve_2d.shape == NULL) break;

	    cur_et->edge_type = SHAPE_EDGE_TYPE;
	    last_et = cur_et;
	    cur_et = cur_et->nxt;
	}   while ( cur_et != next_et);
    } while ((cur_et) && (cur_et->edge_type & CONIC_EDGE_TYPE)); 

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
extern	void		sh_subdivide_bin_conic();
extern	fract		turn();

/*     --uses--                  */
FAST	fract		t;

	/* Test for vertical maximum */
	if (src->edge.curve_2d.x[0].i > src->xstart.i &&
	    src->edge.curve_2d.x[0].i > src->xend.i ||
	    src->edge.curve_2d.x[0].i < src->xstart.i &&
	    src->edge.curve_2d.x[0].i < src->xend.i) {
		/* subdivide at a vertical tangent */
	    t = turn(src->xstart.i, src->edge.curve_2d.x[0].i, src->xend.i, 
		src->edge.curve_2d.w[0].i);
	    if (t == fracti(0) || t == fracti(1))
		goto whole;			/* A or C x lineup B */
	    sh_subdivide_bin_conic(src, t);	/* 2 arcs, cut at `t' */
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
extern	fract		turn();
extern	void		carves();
extern	void		sh_subdivide_bin_conic();

/*     --uses--                  */
FAST	fract		t;

	/* Test for horizontal maximum */
 	if (src->edge.curve_2d.y[0].i > src->ystart.i &&
	    src->edge.curve_2d.y[0].i > src->yend.i ||
	    src->edge.curve_2d.y[0].i < src->ystart.i &&
	    src->edge.curve_2d.y[0].i < src->yend.i) {
	    /* subdivide at a horizontal tangent  */
	    t = turn(src->ystart.i, src->edge.curve_2d.y[0].i, src->yend.i, 
		src->edge.curve_2d.w[0].i);
	    if (t == fracti(0) || t == fracti(1))
		goto whole;
	    sh_subdivide_bin_conic(src, t);
	    carves(src->nxt);				/* carve both for sharpness*/
	}
whole:	carves(src);
}

static void
carves(src)		/* last pass, check dx, dy, sharpness */
/*    --needs--                  */
FAST	POLY_EDGE	*src;
{
/*     --calls--                 */
	extern  void	sh_subdivide_bin_conic();
	
	if (src->edge.curve_2d.w[0].i != 0 &&
	   (frabs(src->xend.i - src->xstart.i) > fracti(180) ||
	    frabs(src->yend.i - src->ystart.i) > fracti(180) ||
	     src->edge.curve_2d.w[0].i > fraction(4,1) ||
	     src->edge.curve_2d.w[0].i < fraction(1,5)))
	{
	     sh_subdivide_bin_conic(src, fraction(1,2));
	     carves(src->nxt);
	     carves(src);
	} else {
		FAST fract mn, mx;
		/* Check for bad curves introduced by mathematical inaccuarcies.  */
		if (src->ystart.i> src->yend.i) 
		    { mx = src->ystart.i; mn = src->yend.i; }
		else
		    { mn = src->ystart.i; mx = src->yend.i; }
		if ( src->edge.curve_2d.y[0].i > mx) src->edge.curve_2d.y[0].i = mx;
	 	else if (src->edge.curve_2d.y[0].i < mn) src->edge.curve_2d.y[0].i = mn;

		if (src->xstart.i> src->xend.i) 
		    { mx = src->xstart.i; mn = src->xend.i; }
		else
		    { mn = src->xstart.i; mx = src->xend.i; }
		if ( src->edge.curve_2d.x[0].i > mx) src->edge.curve_2d.x[0].i = mx;
	 	else if (src->edge.curve_2d.x[0].i < mn) src->edge.curve_2d.x[0].i = mn;
	}
}

/****
 *
 * turn(a,b,c,s)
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
static fract
turn(A, B, C, S)
/*    --needs--                  */
	fract	A, B, C;
	fract	S;
{

/*     --uses--                  */
	fract	a, b, c, r, l, t, twoS;

	if ((c = A-B) == 0) 	return fracti(0);
	if ((a = B-C) == 0) 	return fracti(1);
	if (S >= fracti(1000))	return fraction(1, 2);	/* very sharp */
	twoS = frlsh(S, 1);
	if (frabs(c) <= frabs(a))
	  {
	   if (S == fracti(0) ) return fracti(0);
	   if ((r = frdiv(c,a)) == 0) return FREPSILON;
	   b = frdiv(fracti(1) + r, twoS);
	   l = (frabs(r) < fraction(1,256)) ? -frdiv(r, frlsh(b, 1)) :
					      frsqrt(frmul(b,b) - r) - b;
	   t = frdiv(l, fracti(1) + l);
	  }
	else
	  {
	   if (S == fracti(0) ) return fracti(1);
	   if ((r = frdiv(a,c)) == 0) return (fracti(1) - FREPSILON);
	   b = frdiv(fracti(1) + r, twoS);
	   l = (frabs(r) < fraction(1,256)) ? -frdiv(r, frlsh(b, 1)) :
					      frsqrt(frmul(b,b) - r) - b;
	   t = frdiv(fracti(1), fracti(1) + l);
	  }
	return t;
}


/****
 * rationalize(carray)
 * Compute the numerator and denominator for a fraction
 ****/
static void
rationalize(src)
/*    --needs--                  */
FAST	CONIC		*src;
{

/*     --uses--                  */
FAST	Sgn32   hn, ln, mn, hd, ld, md, hsd, lsd, msd;	
	Sgn32   delta, absdelta;	
	Sgn32   tol;			/* tolerance stopping condition for rational */
	Sgn32   sh;			/* sharpness square */


	if (src->sh==0) { src->num = 0;	src->den = 1; return; }
	sh = frmul(src->sh , src->sh);	/* sharpness square */
	sh += (1<<7); sh >>= 8; /* round and convert sh from 16.16 fixed point to 24.8 */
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

/****
 *
 * implicitize_and_tracing_differences(src, begpt, bitsoffract)
 * Compute 6 coefficients of the quadratic for the conic
 *   
 * Assures alpha >= 0 always
 * assume arc fits in box [-180,180]x[-180,180], s <= 3
 * Result is exact, essential to preserve exact semantics when modifying code.
 * Important: the implicitize computation is done by assuming shifting A to orgin 
 ****/
static void
implicitize_and_tracing_differences(src, begpt, bitsoffract)
/*    --needs--                  */
FAST	CONIC		*src;
	POINT_B2D 	*begpt;			/* start pixel */
	int 		bitsoffract;
{

/*     --uses--                  */
FAST	Sgn16		nax, nay, az, bx, by, cx, cy, dbx, dby;
FAST	Sgn32		m1, m2;

   Sgn32  alpha,                /* Implicit conic equation parameters */
          beta,			/* zeta = 0 */
          gamma,
          delta,
          epsilon;

	bx = src->Ci.y - src->Ai.y,
	by = src->Ai.x - src->Ci.x;			/* bx, by : [-150,150] */
	if (src->num == 0) { 	/* straight line:  special case */
straight:  	alpha = beta = gamma =0;
		delta = bx; epsilon = by;
	} else {
	    /* expand determinants for a,b,c to get a = ax*x+ay*y+az etc. */
	    /* expand d*b**2-n*4*a*c using inverse  */
	    nax = src->Bi.y - src->Ci.y,
	    nay = src->Ci.x - src->Bi.x;		/* ax, ay : [-150,150] */
	    nax *= src->num,  nay *= src->num;		/* nax, nay : [-2250,2250] */
	    cx = src->Ai.y - src->Bi.y,
	    cy = src->Bi.x - src->Ai.x;			/* cx, cy : [-150,150] */
	    m1 = nax * cy,  m2 = nay * cx;		/* naxcy, ncxay : long */
	    if (m1 == m2)  goto straight;
	    dbx = src->den * bx; 			/* dbx : [-3750,3750] */
	    dby = src->den * by; 			/* dby : [-3750,3750] */
	    beta    =  dbx * by - 2 * ( m1 + m2 ); 
	    alpha   =  dbx * bx - 4 * (nax * cx);
	    gamma   =  dby * by - 4 * (nay * cy);
	    az = by * cx - cy * bx;			/* -az : [-11250,11250] */
	    delta = epsilon = 2 * src->num * az;	/* delta = -2 n cx az */
	    delta   *=  cx;				/* epsilon = -2 n cy az */
	    epsilon *=  cy; 				/* zeta    =  0; */

	    /* Now compute the derivatives df/dx in a and c (at least one
	     * must be non-zero and if both are non zero they must have
	     * the same sign) and use them to normalize the signs of the
	     * coefficients so that they produce non-negative derivatives
	     * (alpha*Ax)+(beta*Ay)+delta) > 0 || (alpha*Cx)+(beta*Cy)+delta) > 0
	     * after translation Ax=0, Ay=0, Cx=Cx-Ax, and Cy = Cy-Ay 
	     */
	    if ((delta < 0) || (( delta -alpha*by + beta*bx ) < 0) ) {
		alpha = - alpha,   beta  = - beta;	gamma = - gamma,   
		delta = - delta;   epsilon = - epsilon;
	    }
	}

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
    	    x0 = begpt->x + half;	/* x0 + 0.5 */
    	    y0 = begpt->y + half;	/* y0 + 0.5 */
	    src->Fx_err = 	alpha << bitsoffract;  
	    src->Fyy = 		gamma << bitsoffract;
		/* delicate arithmetic! F can overflow before the right shift */
	    m1 = x0 * alpha + 2 * y0* beta + 2 * delta;
	    m2 = y0 * gamma + 2 * epsilon;
	    src->F   =  (x0 * m1 + y0 * m2) >> bitsoffract;
	    src->Fx =  2 * (x0 * alpha + y0* beta + delta) + src->Fx_err;
	    src->Fy =  2 * (y0 * gamma + x0* beta + epsilon) + src->Fyy;
	} else {  /* bitsoffract ==0 */
	    /* compute initial tracing differences at <x=0.5, y=0.5> */
	    src->Fx_err = alpha;	    src->Fyy = gamma;
	    src->Fx =  2 * (delta + alpha) + beta;
	    src->Fy =  2 * (epsilon + gamma) + beta;
		/* compute F = ((A*x+2*B*y+2D)*x)+((C*y+2E)*y) */
	    src->F   = delta + epsilon + ((alpha+gamma + 2*beta )>>2 );
	}
	src->Fxx = 2 * src->Fx_err;		/* 2 * alpha */
	src->Fxy = 2 * (beta << bitsoffract); 	/* 2 * beta */
	src->Fyy *= 2 ;				/* 2 * gamma */
}

/****
 *
 * sh_pitteway(src,px,py, ix, iy)
 *
 * Form the Pixel array for the conic from the quadratic
 * use Pitteway's algorithm
 * discretize implicit conic
 * assumes tracking is down and to the left, with Y major
 * returns pointer to next Pixel item free
 ****/
static SHAPE
sh_pitteway(src, px, py, xcnt, ycnt, ix, iy)
/*    --needs--                  */
FAST	CONIC		*src;
FAST	Sgn32		px, py;		/*  start pixel  */
FAST	Sgn32		xcnt, ycnt;	/*  delta pixel  */
FAST	Sgn32		ix, iy;		/*  move direction  */
{	

/*     --uses--                  */
FAST	SHAPE		shape;
FAST	ENTRY  		*point_er;	/* for point_gen() */
FAST	Sgn32		nn;
	Sgn32		sx;

	/* Initialize carray header
	 * If 0 height, add one pixel to existing shape 
	 * or return one pixel shape
	*/
	if ( (xcnt + ycnt) <= 0) {
	     shape = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	     shape->SHAPE_XMIN = px++;
	     shape->SHAPE_YMIN = py++;
	     shape->SHAPE_XMAX = px;
	     shape->SHAPE_YMAX = py;
	     return (shape);
	}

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

/****
 *
 * sh_subdivide_*_conic(carray, t)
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
 *
 *	sh_subdivide_bin_conic(carray, t) - performs fract subdivision
 *	sh_subdivide_float_conic(carray, t) - performs float subdivision
 ****/
void
sh_subdivide_bin_conic(src, t)
/*    --needs--                  */
FAST	POLY_EDGE	*src;
	fract		t;
{

/*     --uses--                  */
FAST	POLY_EDGE	*tmp_src;
	fract		S, St, Vx, Vy, Dx, Dy, Dz, Ex, Ey, Ez, Fx, Fy, Fz;
	fract		sqrtrFz;
	int 		flag;

/*
 * Get pointer to next POLY_EDGE entry in edge table and adjust pointers
 */
	Insert_Et(FB_et, src, tmp_src);
	tmp_src->edge_type = CONIC_EDGE_TYPE;
	tmp_src->xend = src->xend;	/* copy end point before translation */
	tmp_src->yend = src->yend;

	/* translate A point to origin to reduce numerical problems */
	src->edge.curve_2d.x[0].i -= src->xstart.i; 
	src->edge.curve_2d.y[0].i -= src->ystart.i;
	src->xend.i -= src->xstart.i;  
	src->yend.i -= src->ystart.i;
	S = src->edge.curve_2d.w[0].i;
	Vx = frmul(S, src->edge.curve_2d.x[0].i);
	Vy = frmul(S, src->edge.curve_2d.y[0].i);
	if (t==fraction(1,2))
	{		/* midpoint_subdivision, common special case */
	   St = frrsh(S, 1);
	   Dx = frrsh(Vx, 1);
 	   Dy = frrsh(Vy, 1);
	   Ex = Dx + frrsh(src->xend.i, 1);
 	   Ey = Dy + frrsh(src->yend.i, 1);
	   Fx = frrsh(Dx + Ex, 1);
 	   Fy = frrsh(Dy + Ey, 1);
	   Dz = Ez = Fz = fraction(1,2) + St;
	   src->edge.curve_2d.w[0].i = 
		tmp_src->edge.curve_2d.w[0].i = frsqrt(Fz);
	}  else {
	   St = frmul(S, t);
	   Dx = frmul(t, Vx);
	   Dy = frmul(t, Vy);
	   Ex = Vx + frmul(t, src->xend.i - Vx);
	   Ey = Vy + frmul(t, src->yend.i - Vy);
	   Fx = Dx + frmul(t, Ex - Dx);
	   Fy = Dy + frmul(t, Ey - Dy);
	   Dz = fracti(1) - t + St, Ez = S - St + t;
	   Fz = Dz + frmul(t, Ez-Dz);
	   sqrtrFz = frsqrt( frdiv(fracti(1), Fz) );
	   src->edge.curve_2d.w[0].i  = frmul(Dz, sqrtrFz);
	   tmp_src->edge.curve_2d.w[0].i  = frmul(Ez, sqrtrFz);
	}
	tmp_src->xstart.i = frdiv(Fx, Fz)+ src->xstart.i;
	tmp_src->ystart.i = frdiv(Fy, Fz)+ src->ystart.i;
	src->edge.curve_2d.x[0].i = frdiv(Dx, Dz)+ src->xstart.i;
	src->edge.curve_2d.y[0].i = frdiv(Dy, Dz)+ src->ystart.i;
	tmp_src->edge.curve_2d.x[0].i = frdiv(Ex, Ez) + src->xstart.i;
	tmp_src->edge.curve_2d.y[0].i = frdiv(Ey, Ez)+ src->ystart.i;
	src->xend.i = tmp_src->xstart.i;
	src->yend.i = tmp_src->ystart.i;
}
#endif	/* NEWSHAPE */
