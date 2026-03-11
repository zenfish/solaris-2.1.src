#ident "@(#)arc.c	23.4 91/07/06 LIBFOLIO SMI"

/* from arc.c 2.5 90/01/31 */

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
#include	<folio.private/segment.h>

#define arc_MAXLINEDIMENSION 500
#define arc_MAXCONICDIMENSION 160
#define	MINT				0.00001		/* lower bound for param t */
#define	MAXT				(1 - MINT) 		/* upper bound for t */
#define	ZEROBOUND			(1.0e-8)

#define get_min_max(a, b, minn, maxx) {		\
	if ( a < b) { minn = a; maxx = b; }	\
	else 	    { minn = b; maxx = a; }	\
}

/*-------        Splits a line at mid point ----------------*/

void	arc_LineSplitInHalf(line,l1,l2)
	arc_frSegment	*line,*l1,*l2;
{
	pair_frXY	splitpt;

	*l1 = *line;	*l2 = *line;	
	pair_frAdd(&splitpt, &line->a, &line->b);
	pair_frShiftRight(&splitpt, &splitpt, 1);
	l1->b = l2->a = splitpt; 
	arc_GetArcBbox(l1); 
	arc_GetArcBbox(l2);
}

/*---------------------------------------------------------------------
	General arc functions.
 *---------------------------------------------------------------------
	Given an arc (line, conic2D or Bezier) in local fract representation , 
	this function returns its bounding box rounded to integers. 
	The bounding box includes the displacement applied to the arc.
	Adjusts the shift in the arc to be as small as possible. 
*/

static int32 arc_GetBezierDim(arc)
	arc_frSegment	*arc;
{	
	Rint32 dim, tmp;

	dim = arc->a.x - arc->b.x;  if (dim<0) dim = -dim;
	tmp = arc->a.y - arc->b.y;  if (tmp<0) tmp = -tmp;  if (dim < tmp) dim = tmp;
	tmp = arc->b.x - arc->c.x;  if (tmp<0) tmp = -tmp;  if (dim < tmp) dim = tmp;
	tmp = arc->b.y - arc->c.y;  if (tmp<0) tmp = -tmp;  if (dim < tmp) dim = tmp;
	tmp = arc->c.x - arc->d.x;  if (tmp<0) tmp = -tmp;  if (dim < tmp) dim = tmp;
	tmp = arc->c.y - arc->d.y;  if (tmp<0) tmp = -tmp;  if (dim < tmp) dim = tmp;
	dim += (dim << 1);	/* 3 times of the maximun polygon edge */
	return(dim);
}

void arc_GetArcBbox(arc)
	arc_frSegment	*arc;
{
	int32	    fr_bits;
	fract	    lox, hix, loy, hiy;
	fract	    limit,maxnum;
	int32	    factor, cnt;
	pair_frXY   disp;

	lox = min(arc->a.x, arc->b.x);    loy = min(arc->a.y, arc->b.y);
	hix = max(arc->a.x, arc->b.x);    hiy = max(arc->a.y, arc->b.y);
	switch (arc->type) {
	      case arc_BEZIERTYPE:
		lox = min(lox, arc->d.x);    loy = min(loy, arc->d.y);
		hix = max(hix, arc->d.x);    hiy = max(hiy, arc->d.y);    
	      case arc_CONICTYPE:
		lox = min(lox, arc->c.x);    loy = min(loy, arc->c.y);
		hix = max(hix, arc->c.x);    hiy = max(hiy, arc->c.y);	    
	}
	fr_bits = 16 - arc->shift;		/* number of fract bits */
	hix = ceilingfr_shifted( hix, fr_bits);	/* integer upper corner */
	hiy = ceilingfr_shifted( hiy, fr_bits);
	lox = floorfr_shifted( lox, fr_bits);	/* integer lower corner */
	loy = floorfr_shifted( loy, fr_bits);
	if (arc->type == arc_BEZIERTYPE) {
	    cnt = arc_GetBezierDim(arc);	/* cnt is in var fract */
	    arc->dim = ceilingfr_shifted( cnt, fr_bits); /* fract -> integer */
	} else {
	    arc->dim = hix - lox ;  cnt = hiy - loy; 
	    if (cnt> arc->dim) arc->dim = cnt; 
	}
	arc->bbox.hix = hix + arc->bbox.lox;	arc->bbox.hiy = hiy + arc->bbox.loy;
	arc->bbox.lox += lox;			arc->bbox.loy += loy;
	disp.x = lox << fr_bits;		disp.y = loy << fr_bits;
	/* adjust the location of the control points by disp */
	pair_frSubtract( &arc->a, &arc->a, &disp);
	pair_frSubtract( &arc->b, &arc->b, &disp);
	switch (arc->type) {
	      case arc_BEZIERTYPE :
		pair_frSubtract( &arc->d, &arc->d, &disp);
	      case arc_CONICTYPE :
		pair_frSubtract( &arc->c, &arc->c, &disp);
	}
	if (arc->shift==0) return;  /* no shift needed */
	/* recheck the shift if object gets smaller, the arc->shift might be reduced */
	maxnum = arc->dim << fr_bits;	    /* with fr_bits of fractional bits */
	limit = frrsh(FRHUGE,2);	/* allow a little room for arithmetic */
	cnt = 0;
	while (maxnum < limit) {
		cnt++;
		limit = frrsh(limit,1);
	}
	factor = min(arc->shift,cnt);
	if (factor > 0) {
		arc->shift -= factor;
		pair_frShiftLeft(&arc->a, &arc->a, factor);
		pair_frShiftLeft(&arc->b, &arc->b, factor);
		if (arc->type == arc_LINETYPE) return;
		pair_frShiftLeft(&arc->c, &arc->c,factor);
		if (arc->type == arc_CONICTYPE || arc->type == arc_CONIC3DTYPE) return;
		pair_frShiftLeft(&arc->d, &arc->d,factor);
	}
}


static void arc_UpdateConic3DBbox(arc)
	arc_frSegment	*arc;
{
	Rint32	    fr_bits;
	register fract	    lox, hix, loy, hiy;

	lox = min(arc->a.x, arc->c.x);    loy = min(arc->a.y, arc->c.y);
	hix = max(arc->a.x, arc->c.x);    hiy = max(arc->a.y, arc->c.y);
	fr_bits = 16 - arc->shift;		/* number of fract bits */
	hix = ceilingfr_shifted( hix, fr_bits);	/* integer upper corner */
	hiy = ceilingfr_shifted( hiy, fr_bits);
	lox = floorfr_shifted( lox, fr_bits);	/* integer lower corner */
	loy = floorfr_shifted( loy, fr_bits);
	/* update the size of the bounding box */
	hix = hix - lox; hiy = hiy - loy;
	arc->dim = max(hix, hiy);
}

static void BbetweenAandC(a, b, c)
    fract a, *b, c;
{
    fract maxp, minp;
    maxp = max(a, c);    minp = min(a, c);
    if (*b >maxp) *b = maxp;
    else if (*b < minp) *b = minp;    
}

/*---------------------------------------------------------------------
	The following are all the routines that manipulate conics.
 *--------------------------------------------------------------------
	Converts a 2D conic into a 3D arc of parabola.
	Scale b control point by the sharpness sh, however, this can cause the
	result to go out of bound. To avoid overflow, we need to right shift 
	the scaled coordinate by the magnitude of sh, and update the 
	arc->shift correspondingly
*/

static void arc_Conic2DTo3D(arc)
	arc_frSegment	*arc;
{
	Rint32 tmp;
	Rint8 shbits=0;

	tmp = ceilingfr(arc->sh);	/* integer version of sharpness */
	while(tmp) {
	    ++shbits;			/* compute magnitude of sharpness */
	    tmp >>= 1; 
	}
	tmp = max(math_Abs(arc->b.x), math_Abs(arc->b.y));
	if (tmp > (1 << (30-shbits))) { /* possible overflow */
	    pair_frShiftRight(&arc->a, &arc->a, shbits);
	    pair_frShiftRight(&arc->b, &arc->b, shbits);
	    pair_frShiftRight(&arc->c, &arc->c, shbits);
	    arc->shift += shbits;
	}
	arc->b.x = frmul(arc->b.x, arc->sh);  
	arc->b.y = frmul(arc->b.y, arc->sh); 
	arc->type = arc_CONIC3DTYPE;
}

/*---------------------------------------------------------------------
    Splits a 3D parabolic arc into two 3D parabolic arcs, c1 and c2, at t=0.5 
*/

static void arc_ConicSplitInHalf(arc, c1, c2)
	arc_frSegment	*arc, *c1, *c2;		/* arc == Conic3D */
{
	fract	root,root_times_2;		
	fract	one_BZ,two_one_BZ;		
	
	if (arc->type != arc_CONIC3DTYPE) 
	    arc_Conic2DTo3D(arc);	/* convert into 3D before split */
	*c1 = *arc;	*c2 = *arc;
	one_BZ = fradd(FRONE, arc->sh);			    /* (1+Bz) */
	two_one_BZ = frmul(FR2,one_BZ);			    /* 2*(1+Bz) */
	root = frsqrt(one_BZ);				    /* sqrt(1+Bz) */
	root_times_2 = frmul(FRSQRT2,root);		    /* 1.0/sqrt(2*(1+bz)) */
	root_times_2 = frdiv(root_times_2, two_one_BZ);    
	/* split into two 3D conics */
	c1->b.x = frmul(fradd(arc->a.x,arc->b.x),root_times_2);
	c1->b.y = frmul(fradd(arc->a.y,arc->b.y),root_times_2);
	c1->sh = c2->sh = frdiv(root, FRSQRT2);
	c1->c.x = frdiv(fradd(fradd(arc->a.x,arc->c.x),
		    frmul(FR2,arc->b.x)),two_one_BZ);
	c1->c.y = frdiv(fradd(fradd(arc->a.y,arc->c.y),
		    frmul(FR2,arc->b.y)),two_one_BZ);
	c2->a = c1->c;
	c2->b.x = frmul(fradd(arc->b.x,arc->c.x),root_times_2);
	c2->b.y = frmul(fradd(arc->b.y,arc->c.y),root_times_2);
}

/*---------------------------------------------------------------------
	Input values are ax, bx, cx, sh in a 3D conic, where bx = B. sh
	Given the values for A,B,C in a 2D conic, this function will calculate  
	the parameter t at the points where the derivative with respect to
	t is zero. It can be passed either the x co-ords or the y co-ords
	for a curve. The solution presented in Vaughan Pratt's paper is used. 
	The solution for horizontal and vertical tangents is when
		sh(A - B)ss + (A - C)st + sh(B - C)tt = 0
	for A, B, C either x or y values, s+t = 1, and sh is the sharpness.
	There can be only one value for t; since a conic cannot have more 
	than one horizontal and one vertical tangent. Solutions for t that do
	not satisfy  0 <= t <= 1  will be discarded. The function returns 
	the number of solutions of t that it found.
*/

static bool arc_ConicGetTangentParameter(ax,bx,cx,sh,t)
	fract	ax,bx,cx,sh,*t;
{
	FLOAT	A,B,C,S;
	FLOAT	help, a, b, c, sqroot, tempt;
	int32	count;
	
	A = (FLOAT)(floatfr(ax));	B = (FLOAT)(floatfr(bx));
	C = (FLOAT)(floatfr(cx));	S = (FLOAT)(floatfr(sh));
	count = 0;
	a = (1 - S) * (C - A);
	b = A*(1 - 2*S) + 2*B - C;
	c = S*A - B;
	if ( math_Abs(a) < ZEROBOUND ) {	    /* symmetrical, so linear */
		if ( math_Abs(b) < ZEROBOUND )	    /* no solutions */
			return(FALSE);
		tempt = ( (-c) / b );
		if ( (tempt >= MINT) && (tempt <= MAXT) ) {
			(*t) = math_iRound(fractf(tempt));
			return(TRUE);
		}
	} else {
		help = ( (b*b) - (4*a*c) );
		if ( math_Abs(help) < ZEROBOUND )
			sqroot = 0.0;
		else {
			if (help > ZEROBOUND)
				sqroot = sqrt((double)help);
			else
				return(FALSE);
		}
		tempt = ( ((-b) + sqroot) / (2*a) );
		if ( (tempt >= MINT) && (tempt <= MAXT) ) {
			(*t) = math_iRound(fractf(tempt));
			return(TRUE);
		}
		tempt = ( ((-b) - sqroot) / (2*a) );
		if ( (tempt >= MINT) && (tempt <= MAXT) ) {
			(*t) = math_iRound(fractf(tempt));
			count = 1;
		}
	}
	return(count ? TRUE : FALSE);
}	


/* -----------------------------------------------------------------------------
   splitting a conic3D into two conic3D c1 and c2 at certain parametric point 
*/
#define interpolate(a,b, t) ((a) + frmul(t, (b)-(a)))

static arc_ConicSplitAtPoint(arc, c1, c2, t)
	arc_frSegment	*arc, *c1, *c2;
	fract		t;
{
	fract	St, Dx, Dy, Dz, Ex, Ey, Ez, Fx, Fy, Fz;
	fract	sqrtrFz;

	*c1 = * arc; *c2=*arc;
	St = frmul(arc->sh, t);
	Dx = interpolate(arc->a.x, arc->b.x, t);
	Dy = interpolate(arc->a.y, arc->b.y, t);
	Dz = FRONE - t + St; 
	Ex = interpolate(arc->b.x, arc->c.x, t);
	Ey = interpolate(arc->b.y, arc->c.y, t);
	Ez = arc->sh - St + t;
	Fx = interpolate(Dx, Ex, t);
	Fy = interpolate(Dy, Ey, t);
	Fz = interpolate(Dz, Ez, t);
	sqrtrFz = frsqrt( frdiv(FRONE, Fz) );
	c1->sh  = frmul(Dz, sqrtrFz);		    /* c1 sharpness */
	/* in 2D space : c1->b.x = frdiv(Dx, Dz), in 3H : c1->b.x *= c1->sh */
	c1->b.x  = frmul(Dx, sqrtrFz);
	c1->b.y  = frmul(Dy, sqrtrFz);	
	c1->c.x = frdiv(Fx, Fz);
	c1->c.y = frdiv(Fy, Fz);
	c2->a = c1->c;
	c2->sh = frmul(Ez, sqrtrFz);		    /* c2 sharpness */
	/* in 2D space : c2->b.x = frdiv(Ex, Ez), in 3H : c2->b.x *= c2->sh */
	c2->b.x  = frmul(Ex, sqrtrFz);
	c2->b.y  = frmul(Ey, sqrtrFz);	
}

	/* input arc can be a conic2D or a conic 3D */
static void arc_ProcessSimpleConic(arc)
	arc_frSegment	*arc;
{
	arc_frSegment   newc1, newc2;

	if (arc->type == arc_CONIC3DTYPE) 
	    arc_UpdateConic3DBbox(arc);
	if ( arc->dim >= arc_MAXCONICDIMENSION ||
		arc->sh >= fracti(4) || arc->sh < (FRHALF>>1)) {
	    arc_ConicSplitInHalf(arc, &newc1, &newc2);
	    arc_ProcessSimpleConic(&newc1);
	    arc_ProcessSimpleConic(&newc2);
	} else {
	    /* convert conic3D -> conic2D */
	    if (arc->type == arc_CONIC3DTYPE) {	
		arc->b.x = frdiv(arc->b.x, arc->sh);
		arc->b.y = frdiv(arc->b.y, arc->sh);
		/* Numerical accuracy: Ensures that B's value is between A and C. */
		BbetweenAandC(arc->a.x, &(arc->b.x), arc->c.x);  
		BbetweenAandC(arc->a.y, &(arc->b.y), arc->c.y);      
		arc->type = arc_CONICTYPE;
		arc_GetArcBbox(arc);
	    } 
	    seg_TraceConic(arc);
	}
}

/*---------------------------------------------------------------------
	Input can be a 2D or 3D arc, splits it up into possibly two 3D conic segments.
	The curve is traversed correctly if the segments are processed orderly.
	Conic has to be converted into a 3D in order to split up.
*/ 

static void arc_ConicSplitAtVerticalTangent(arc) 
	arc_frSegment	*arc;
{
	arc_frSegment	newc1,  newc2;
	register fract	maxx, minn;
	fract		t;
	
	get_min_max(arc->a.x, arc->c.x, minn, maxx);
	if (arc->type == arc_CONIC3DTYPE) {
	    minn = frmul(minn, arc->sh); 
	    maxx = frmul(maxx, arc->sh);	    
	} 
	if (arc->b.x > maxx || arc->b.x < minn) {
	    if (arc->type != arc_CONIC3DTYPE) 
		arc_Conic2DTo3D(arc);	/* convert into 3D before split */
	    /* compute the parameter t at the vertical tangent */
	    if ( arc_ConicGetTangentParameter(arc->a.x, arc->b.x, 
		   arc->c.x, arc->sh, &t)) {
		arc_ConicSplitAtPoint(arc, &newc1, &newc2, t);
		arc_ProcessSimpleConic(&newc1);			
		arc_ProcessSimpleConic(&newc2);			
		return;
	    }
	} 
	arc_ProcessSimpleConic(arc);
}

/*---------------------------------------------------------------------
    Input is a 2D arc, splits it up into possibly two 3D conic segments.
*/ 

static void arc_ConicSplitAtHorizontalTangent(arc)
	arc_frSegment	*arc;			    /* 2D conic */
{
	fract		t;
	arc_frSegment	newc1,  newc2;
	arc_Conic2DTo3D(arc);	/* convert into 3D before split */
		/* compute parameter t at the horizontal tangent */
	if (arc_ConicGetTangentParameter(arc->a.y, arc->b.y, arc->c.y,arc->sh, &t)) {
		/* split the arc at horizontal at parameter t */
		arc_ConicSplitAtPoint(arc, &newc1, &newc2, t);
		/* split both pieces at vertical tangent */
		arc_ConicSplitAtVerticalTangent(&newc1);
		arc = &newc2;
	}
	arc_ConicSplitAtVerticalTangent(arc);
}

/* ------------------------------------------------------------------------------*/

void arc_ProcessLine(arc)
	arc_frSegment	*arc;
{
	arc_frSegment	newarc1, newarc2;
        if ( arc->dim >= arc_MAXLINEDIMENSION ) {
	    arc_LineSplitInHalf(arc, &newarc1, &newarc2);    
	    arc_ProcessLine(&newarc1);
	    arc_ProcessLine(&newarc2);
	} else 
	    seg_TraceLine(arc);
}

void arc_ProcessConic(arc)
	arc_frSegment	*arc;
{
	register fract	maxx, minn;
	get_min_max(arc->a.y, arc->c.y, minn, maxx);
	if (arc->b.y > maxx || arc->b.y < minn) 
	    arc_ConicSplitAtHorizontalTangent(arc);
	else {
	    get_min_max(arc->a.x, arc->c.x, minn, maxx);
	    if (arc->b.x > maxx || arc->b.x < minn) 
		arc_ConicSplitAtVerticalTangent(arc);
	    else 
		arc_ProcessSimpleConic(arc);
	}
}

#ifdef	notdef
/* for testing arc_bezier.c code */
void ProcessConic(arc)
	arc_frSegment	*arc;
{
	register fract	maxx, minn;
	arc->d = arc->c;
	arc->c.x = (arc->b.x + arc->c.x) >>1;
	arc->c.y = (arc->b.y + arc->c.y) >>1;
	arc->b.x = (arc->b.x + arc->a.x) >>1;
	arc->b.y = (arc->b.y + arc->a.y) >>1;
	arc->type = arc_BEZIERTYPE;
	arc_ProcessBezier(arc);
}
#endif	/*notdef*/
