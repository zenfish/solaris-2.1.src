#ident "@(#)arc_bezier.c	23.5 91/07/06 LIBFOLIO SMI"

/* from arc_bezier.c 1.3 90/02/16 */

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

#include	<stdio.h>
#include	<folio/cdefs.h>
#include	<folio.private/common.h>
#include	<folio.private/arc.h>
#include	<folio.private/rmbuffer.h>

#define arc_MAXBEZIERDIMENSION 1000
#define	MINT				0.00001		    /* lower bound for param t */
#define	MAXT				(1 - MINT)	    /* upper bound for t */
#define	ZEROBOUND			(1.0e-8)
/*-----------------------------------------------
   Given p1 and p2, calculates their midpoint p */
#define arc_BezierMidPoint(p, p1, p2)	{			\
	p.x = fradd(p1.x, p2.x) >> 1;				\
	p.y = fradd(p1.y, p2.y) >> 1;				\
}

#define arc_BezierPointInterpolation(p, p1,p2,s,t)  {		\
	p.x = fradd((frmul(p1.x,s)),(frmul(p2.x,t)));		\
	p.y = fradd((frmul(p1.y,s)),(frmul(p2.y,t)));		\
}

/*---------------------------------------------------------------------
	Divides the bezier curve b into two beziers b1 and b2 at 
	an arbitrary point t (0.0<=t<=1.0), or at the midpoint t=0.5
*/

static void arc_BezierSplitInHalf(arc, bez1, bez2)
	arc_frSegment	*arc, *bez1, *bez2;
{
	pair_frXY	tmp;
	*bez1 = *bez2 = *arc;
	arc_BezierMidPoint(bez1->b,	arc->a,    arc->b);
	arc_BezierMidPoint(tmp,		arc->b,    arc->c);
	arc_BezierMidPoint(bez1->c,	bez1->b,   tmp);
	arc_BezierMidPoint(bez2->c,	arc->c,    arc->d);
	arc_BezierMidPoint(bez2->b,	tmp,	   bez2->c);
	arc_BezierMidPoint(bez1->d,	bez1->c,   bez2->b);
	bez2->a = bez1->d;
	arc_GetArcBbox(bez1); 	arc_GetArcBbox(bez2);
}

static void arc_BezierSplitAtTangent(arc, bez1, bez2, tt)
	arc_frSegment	*arc, *bez1, *bez2;
	FLOAT		tt;
{
	pair_frXY	tmp;
	fract		s, t;

	t = math_iRound(fractf(tt));
	s = frsub(FRONE,t);
	*bez1 = *bez2 = *arc;
	arc_BezierPointInterpolation(bez1->b,	arc->a,    arc->b,    s,t);
	arc_BezierPointInterpolation(tmp,	arc->b,    arc->c,    s,t);
	arc_BezierPointInterpolation(bez1->c,	bez1->b,   tmp,	      s,t);
	arc_BezierPointInterpolation(bez2->c,	arc->c,    arc->d,    s,t);
	arc_BezierPointInterpolation(bez2->b,	tmp,	   bez2->c,   s,t);
	arc_BezierPointInterpolation(bez1->d,	bez1->c,   bez2->b,   s,t);
	bez2->a = bez1->d;
	arc_GetArcBbox(bez1); 	arc_GetArcBbox(bez2);
}

		
/*---------------------------------------------------------------------
	Given a bezier curve, computes the parameter t at the horizontal tangents.
	The values must be between 0 and 1; and at most 2 horizontal tangents. 
	This is all done in order to split a curve into monotonic in y direction.
	Given the values A,B,C,D of a bezier curve, this function 
	calculates the t where the derivative with respect to t is zero.	
	The function used is:
	f(t) = t*t*t(-A + 3B -3C + D) + t*t(3A - 6B + 3C) + t(-3A + 3B) + A
	f'(t) = 0 gives:	t = (-(A -2B + C) +- 
	    sqrt( (A - B)(D - C) + sq(B - C) )) / (-A + 3B -3C + D) 
	The parameters outside  0 <= t <= 1  are discarded. 
	The function also returns a count of how many t values are found. 
*/

static int32	arc_BezierComputeHorizontalTangent(bez, tptr)
	arc_frSegment	*bez;
	FLOAT		*tptr;
{
	register FLOAT	A, B, C, D, aa, bb;
	FLOAT		help, sqroot, t, t1;	/* t: to hold each solution */
	Rint32		count;

	A = (FLOAT) floatfr(bez->a.y); B = (FLOAT) floatfr(bez->b.y); 
	C = (FLOAT) floatfr(bez->c.y); D = (FLOAT) floatfr(bez->d.y);
	help = ( ((A - B)*(D - C)) + ((B - C)*(B - C)) );
	count = 0;
	if ( math_Abs(help) < ZEROBOUND )
		sqroot = 0.0;
	else {
		if (help > ZEROBOUND)
			sqroot = sqrt((double) help);
		else return(count);
	}
	aa = (-A) + 3*(B-C) + D;
	if (math_Abs(aa) < ZEROBOUND) {		/* symmetrical, so linear */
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

/*------------------------------------------------------------------
 * Bezier:   | d0 | =  [ 1  0    0     0  ]  [  1  0  0  0 ]  | A |
 *	     | d1 | =  [ 0  d  d^2   d^3  ]  [ -3  3  0  0 ]  | B |
 *	     | d2 | =  [ 0  0 2d^2  6d^3  ]  [  3 -6  3  0 ]  | C |
 *	     | d3 | =  [ 0  0    0  6d^3  ]  [ -1  3 -3  1 ]  | D | 
*/
static void arc_TraceBezier(arc)
	arc_frSegment	*arc;
{
	rm_bufferHandle	bhdl;
	Rbyte		*movesp;		/* rook moves pointer*/
	pair_iXY	bept, endpt, cpt;		/* end points in integers */
	register pair_iXY	*begpt, *pt;	
	Rint32		xd1, yd1, xd2, yd2;
	Rint32		xd0, yd0, xd3, yd3;
	Rint32		tess, cnt;	/* 2^n = initial tesselation */
	int32		xN, nextX, xmove_dir, ymove_dir;
	fract		tmp, x, y;
	fract		Ax,Bx,Cx,Dx,Ay,By,Cy,Dy;	/* end points in integers */

	/* round endpoints to integer pixel coordinates */
	begpt = &bept;
	pair_RoundFixedToInt(begpt, &arc->a);
	pair_RoundFixedToInt(&endpt, &arc->d);	    /* endpt of the bezier curve */
	tmp = FRHALF;			    /* offset the x coord by +0.5 */
	Ax = arc->a.x + tmp;    Bx = arc->b.x + tmp;
	Cx = arc->c.x + tmp;    Dx = arc->d.x + tmp;
	if (arc->d.y >= arc->a.y) {	    /* offset the origin to begpt + 0.5 */
	    tmp = (begpt->y << 16) + tmp;
	    Ay = arc->a.y - tmp;    By = arc->b.y - tmp;
	    Cy = arc->c.y - tmp;    Dy = arc->d.y - tmp;
	    ymove_dir = 1;
	} else {			    /* offset to begpt -0.5 and then flip */
	    tmp = (begpt->y << 16) - tmp;
	    Ay = tmp - arc->a.y;    By = tmp - arc->b.y;
	    Cy = tmp - arc->c.y;    Dy = tmp - arc->d.y;
	    ymove_dir = -1;
	}
	/* Convert from bezier basis to polynomial basis*/
	xd0 = Ax;		    yd0 = Ay;		/* d0 = A */
	xd1 = Bx - Ax;		    yd1 = By - Ay;	/* delta AyBy */
	xd1 += xd1 << 1;	    yd1 += yd1 << 1;	/* d1 = 3(B-A) */
	xd2 = Cx - Bx;		    yd2 = Cy - By;	/* delta CyBy */
	xd2 += xd2 << 1;	    yd2 += yd2 << 1;	/* d2 = 3(C-B) */
	xd3 = Dx - Cx;		    yd3 = Dy - Cy;	/* delta DyCy */
	xd3 = Dx -xd0 -xd2;	    yd3 = Dy-yd0-yd2;	/* d3 = (D-A)-3(C-B) */
	xd2 -= xd1;		    yd2 -= yd1;		/* d2 = 3(C-B)-3(B-A) */

	/*  Initial tesselation, search for n such that 2^(n-1) < tess < 2^n. 
	    2^13 is the max step size int32 OFD can process a bezier curve
	    if curve is too big, it will run out of precision
	*/
	cnt = arc->dim; /* dim is measured as 3 times of the longest edge */
	tess = 1;	 /* to constraint the step size to be less than 1/4 pixel */
	while( cnt) { ++tess; cnt >>= 1;}
	/* Convert from polynomial basis to forward difference basis */
	xd1 += xd2 + (xd3 >> tess) >> tess;		/* E=d1, F=d2, G=d3 */
	yd1 += yd2 + (yd3 >> tess) >> tess;		/* d1 = Edt + Fdt^2 + Gdt^3 */ 
	xd3 += xd3 << 1;    	xd3 >>= (tess-1);	/* d3 = 6*Gdt^3 */
	yd3 += yd3 << 1;	yd3 >>= (tess-1);
	xd2 = xd2 << 1;		yd2 = yd2 << 1;		/* d2 = 2*F */
	xd2 += xd3;		yd2 += yd3;		/* d2 = 2*Fdt^2 + 6*Gdt^3 */

	/* Forward step  */
	bhdl = rm_AllocateBuffer( 2*arc->dim );
    	movesp = rm_InitMovesp(bhdl);	/* initializing the rook move buffer */
	cnt = 1 << tess;		/* total steps to forward difference */
	xmove_dir =0;
	pt = &cpt;		   *pt = *begpt;
	x = xd0;		    y=yd0;
	while(cnt--){
	    /* d0 = d0 + (d1>>n), d1 = d1 + (d2>>n), d2 = d2 + d3 */
	    xd0 += (xd1 >> tess);   xd1 += xd2 >> tess;	    xd2 += xd3;
	    yd0 += (yd1 >> tess);   yd1 += yd2 >> tess;	    yd2 += yd3;
	    if (yd0 > 0){
		nextX = floorfr(x);		    /* integer floor */
		xN   = nextX << 16;		    /* fract floor */
		/* check if vector cross next pixel by testing 
		   which side the center of the pixel lies */
		if (xd0 < xN) {			    
		    tmp = frmul((xd0-xN), y) - frmul((x-xN),yd0);	
		    if (tmp >0) -- nextX;   /* rook move between nextX-1 and nextX */
		} else if (xd0 > (xN += FRONE)) {
		    tmp = frmul((xd0-xN), y) - frmul((x-xN),yd0);	
		    if (tmp < 0) ++ nextX;  /* rook move between nextX+1 and nextX+2 */
		}
		if (pt->x < nextX){
		    if (xmove_dir < 0){
			*(movesp) = rm_FINISHED;
			tile_MarkTile(bhdl, begpt, pt, arc->bbox.lox, arc->bbox.loy);
			movesp = rm_InitMovesp(bhdl);
			*begpt = *pt;
		    }
		    while (nextX > pt->x) {
			++pt->x;    *(movesp) ++ = rm_XMOVE; 
		    }
		    xmove_dir =1;
		} else if (pt->x > nextX){
		    if (xmove_dir > 0) {
			*(movesp) = rm_FINISHED;
			tile_MarkTile(bhdl, begpt, pt, arc->bbox.lox, arc->bbox.loy);
			movesp = rm_InitMovesp(bhdl);
			*begpt = *pt;
		    }
		    while (nextX < pt->x) {
			--pt->x;    *(movesp) ++ = rm_XMOVE; 
		    }
		    xmove_dir = -1;
		}
		*(movesp) ++ = rm_YMOVE;
		pt->y += ymove_dir;
		yd0 -= FRONE;		/* offset yd0 by one */
	    } 
	    x = xd0;	    y = yd0;
	}
	*(movesp) = rm_FINISHED;
	tile_MarkTile(bhdl, begpt, pt, arc->bbox.lox, arc->bbox.loy);
	*begpt = *pt;	pt = &endpt;
	if ( begpt->x != pt->x || begpt->y != pt->y) {
	    movesp = rm_InitMovesp(bhdl);
	    cnt = begpt->x - pt->x; if (cnt<0) cnt= -cnt;
	    while (cnt--) *(movesp) ++ = rm_XMOVE;
	    cnt = begpt->y - pt->y; if (cnt<0) cnt= -cnt;
	    while (cnt--) *(movesp) ++ = rm_YMOVE;
	    *(movesp) = rm_FINISHED;
	    tile_MarkTile( bhdl, begpt, pt, arc->bbox.lox, arc->bbox.loy);
	}
}

/*---------------------------------------------------------------------
	Recursively Split a bezier curve into two segments at mid point
	until the dimension is small enough to be traced
*/

static void arc_ProcessSimpleBezier(arc)
	arc_frSegment	*arc;
{
	arc_frSegment	newc1, newc2;

        if ( arc->dim >= arc_MAXBEZIERDIMENSION ) {
	    arc_BezierSplitInHalf(arc, &newc1, &newc2);
	    arc_ProcessSimpleBezier(&newc1);
	    arc_ProcessSimpleBezier(&newc2);
	} else {
		/* enforce the y monotonicity for numerical accuracy reason */
	    if (arc->d.y>arc->a.y){
		    if (arc->c.y > arc->d.y) arc->c.y = arc->d.y;
		    if (arc->b.y < arc->a.y) arc->b.y = arc->a.y;
	    } else {
		    if (arc->b.y > arc->a.y) arc->b.y = arc->a.y;
		    if (arc->c.y < arc->d.y) arc->c.y = arc->d.y;
	    }
	    arc_TraceBezier(arc);
	}
}

/*---------------------------------------------------------------------
	Takes a bezier curve, splits it up into at most segments at 
	vertical tangents so each segment has monotonic y control points.
*/
void arc_ProcessBezier(arc)
	arc_frSegment	*arc;		/* a bezier arc */
{
	arc_frSegment	newc1, newc2, newc3;
	FLOAT		t[3];
	Rint32		count;

	if (count  = arc_BezierComputeHorizontalTangent(arc, t)) {
	    arc_BezierSplitAtTangent(arc, &newc1, &newc2, t[0]);
	    arc_ProcessSimpleBezier(&newc1);    
	    arc = &newc2;
	    if (count>1) {			/* continue to split the second curve */
		t[1] = (t[1]-t[0])/(1.0-t[0]);	/* update the parameter */
		arc_BezierSplitAtTangent(arc, &newc1, &newc3, t[1]);
		arc_ProcessSimpleBezier(&newc1);    
		arc = &newc3;
	    } 
	}	
	/* process the last segment of curve left */
	arc_ProcessSimpleBezier(arc);    
}
