#ident "@(#)frarcs.c	24.17 92/01/28 LIBCSCRIPT SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

/* frarcs.c
 * functions for producing arcs
 * 	cs_frarc()	fract version
 *
 * round-cornered angles
 * 	cs_frarcto()	fract version
 *
 * Utilities adapted from the Shapes library.
 * When the Shapes library is supported again, these functions may
 * go there.
 * 	cs_arc_calc()
 * 	cs_angle_adj()
 *
 */

#include <math.h>
#include <cscript/cs_context.h>
#include <cscript/cscript.h>
#include "cv_common.h"

/* REMIND: Intimate Shapes knowledge used here... */
#ifdef iscurpathempty
#undef iscurpathempty
#endif
#define iscurpathempty(ctx) Get_Context(ctx, CTX_EMPTY)
/* Note on ARC_INCrement:
 * Each rational quadratic Bezier curve is capable of representing an
 * arc of <=120deg accurately. Nonetheless, we break the requested
 * arc into steps of 90deg, for the sake of the visual symmetry it
 * lends to full circles, or adjacent quadrants of circles.
 * (The same concern applies as well to ellipses.)
 */
#define ARC_INC			fracti(90)
#define SIN_EPSILON		fractf(0.001)
#define DEG_EPSILON		FRHALF
#define DISTANCE_EPSILON	fracti(1)

#ifdef NEWSHAPE
#undef floatfr
#define floatfr(x) (((float) (x))*(1.0/(1<<16)))
#undef Draw_B2D
#define Draw_B2D(ctx, T, x, y) Draw_F2D(ctx, T, floatfr(x), floatfr(y))
#undef Draw_B2H
#define Draw_B2H(ctx, T, x, y, w) Draw_F2H(ctx, T, floatfr(x), floatfr(y), floatfr(w))
#endif

#define real_close(a,b) (abs(a-b) < DEG_EPSILON)

void cs_frarc();

struct fpoint2h {
    fract       x;
    fract       y;
    fract       w;
};

/* cubic_approx_to_conic
 * in: q0 q1 q2		quadratic rational ctl pts
 *
 * out: c0 c1 c2 c3	cubic euclidean ctl pts
 *
 * assumption:	q0.w = q2.w = 1. This is usual for conics.
 * references:  Mortenson "Geometric Modeling" pp 79-81.
 *		 (for endpoint derivatives in terms of s)
 *		Siggraph 87 course 20 notes. p.27
 *		 (for s in terms of q1.w)
 *		TOG April '89
 *		 (for virtually everything about conics)
 */
cubic_approx_to_conic(q0, q1, q2, c0, c1, c2, c3)
    struct fpoint2h *q0, *q1, *q2;
    struct fpoint *c0, *c1, *c2, *c3;
{
    fract s;
    c0->x = q0->x; c3->x = q2->x;
    c0->y = q0->y; c3->y = q2->y;

    s = frdiv( q1->w, (fracti(1) + q1->w));
    s = (s<<2) / 3;	 /* 1/3 = len(cubicbezieredge)/len(deriv) */

    c1->x = c0->x + frmul(s, (q1->x - q0->x));
    c1->y = c0->y + frmul(s, (q1->y - q0->y));
    c2->x = c3->x + frmul(s, (q1->x - q2->x));
    c2->y = c3->y + frmul(s, (q1->y - q2->y));
}

#ifndef NEWS_ONLY

/*
 * REMIND -- the following two routines probably want to be combined,
 * though the first seems to be a definite performance winner.
 */
cs_full_xellipse(gcref, x, y, w, h)
    REF         gcref;
    fract	x, y, w, h;
{
    register    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register	CONTEXT		 ctx= gc_get_context(gc);
    Curve(ctx, PATH_CURVE_BEZIER, 3);

    Draw_B2D(ctx, PT_MOVE, x+w, y+(h>>1));

    Draw_B2H(ctx, PT_CURVE, x+w, y+h, FRSQRT2>>1);
    Draw_B2H(ctx, PT_CURVE, x+(w>>1), y+h, fracti(1));	/* 1st quadrant */

    Draw_B2H(ctx, PT_CURVE, x, y+h, FRSQRT2>>1);
    Draw_B2H(ctx, PT_CURVE, x, y+(h>>1), fracti(1));	/* 2nd quadrant */

    Draw_B2H(ctx, PT_CURVE, x, y, FRSQRT2>>1);
    Draw_B2H(ctx, PT_CURVE, x+(w>>1), y, fracti(1));	/* 3rd quadrant */

    Draw_B2H(ctx, PT_CURVE, x+w, y, FRSQRT2>>1);
    Draw_B2H(ctx, PT_CURVE, x+w, y+(h>>1), fracti(1));	/* 4th quadrant */
}


/* xcs_ellipse()
 *
 * basically a direct copy of cs_frarc(), expect that the x coords
 * are all scaled to generate the appropriate ellipse
 */
void
xcs_ellipse(gcref, x, y, rad, scale, origang1, origang2, direction)
    REF         gcref;
    fract       x,
                y,
                rad,
		scale,
                origang1,
                origang2;
    int         direction;
{
    register    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register    CONTEXT ctxobj = gc_get_context(gc);
    struct fpoint2h cp[3];
    fract	cp_x, cp_y;
    int         first_arc;
    fract       ang;
    fract       ang1, ang2;
    fract	sin_ang1, cos_ang1, sin_ang2, cos_ang2;
    fract       arc_inc = (direction == COUNTER_CLOCK) ? ARC_INC : -ARC_INC;
    int		big_enuf;

    ang1 = origang1;
    ang2 = origang2;
    cs_angle_adj(&ang1);
    cs_angle_adj(&ang2);
    ang = (direction == COUNTER_CLOCK) ?
	ang2 - ang1 : ang1 - ang2;
	

    if (abs(origang2 - origang1) < DEG_EPSILON) {
	if (origang2 == origang1) 
	return; 			/* Full Degeneracy */
	frsincosd(ang1,&sin_ang1, &cos_ang1);   /* Partial Degenracy */
	cp[0].x = frmul(rad, cos_ang1) + x;
	cp[0].y = frmul(rad, sin_ang1) + y;
	Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	frsincosd(ang2,&sin_ang2, &cos_ang2);
	cp[2].x = frmul(rad, cos_ang2) + x;
	cp[2].y = frmul(rad, sin_ang2) + y;
	Draw_B2D(ctxobj, PT_LINE, cp[2].x, cp[2].y);
	return;
    }

    cs_angle_adj(&ang);

    first_arc = 1;
    Curve(ctxobj, PATH_CURVE_BEZIER, 3);	/* order 3 = degree 2 =
						 * quadratic */
    while (ang > ARC_INC) {
	cs_arc_calc(x, y, rad, ang1, ang1 + arc_inc, arc_inc, cp, direction,
			 &big_enuf);
	cp[0].x = frmul(cp[0].x, scale);
	cp[1].x = frmul(cp[1].x, scale);
	cp[2].x = frmul(cp[2].x, scale);
	if (first_arc) {
	    cv_cast_point_to_fracts(Get_Path(ctxobj, CTX_PATH_PEN), &cp_x, &cp_y);
	    /*
	     * if this arc starts where the last left off, don't do 
	     * a MOVE so line joins will come together
	     */
	    if (cp_x != cp[0].x || cp_y != cp[0].y)
		Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	    first_arc = 0;
	}
	Draw_B2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
	Draw_B2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);
	ang1 += arc_inc;
	cs_angle_adj(&ang1);
	ang -= ARC_INC;
    }

    cs_arc_calc(x, y, rad, ang1, ang2, ang, cp, direction, &big_enuf);
    cp[0].x = frmul(cp[0].x, scale);
    cp[1].x = frmul(cp[1].x, scale);
    cp[2].x = frmul(cp[2].x, scale);
    if (big_enuf) {
        if (first_arc) {
	    cv_cast_point_to_fracts(Get_Path(ctxobj, CTX_PATH_PEN), &cp_x, &cp_y);
	    /*
	     * if this arc starts where the last left off, don't do 
	     * a MOVE so line joins will come together
	     */
	    if (cp_x != cp[0].x || cp_y != cp[0].y)
		Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
        }
        Draw_B2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
        Draw_B2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);
    }
}

#endif


/* cs_frarc()
 *
 * in:	gc	GRAPHICS_CONTEXT
 *	x,y	center of arc
 *	rad	radius of arc
 *	ang1	start angle (in degrees)
 *	ang2	end angle
 *	direction	CLOCK_WISE or COUNTER_CLOCK
 *
 * out:	one or more rational quadratic Bezier curves added to current path
 *	    in the ctx associated with gc. The bezier curves describe the
 *	    requested arc.
 *	*pT1	1st tangent point
 *	*pT2	2nd tangent point
 */
void
cs_frarc(gcref, x, y, rad, origang1, origang2, pT1, pT2, direction)
    REF         gcref;
    fract       x,
                y,
                rad,
                origang1,
                origang2;
    struct fpoint *pT1,
               *pT2;
    int         direction;
{
    register    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register    CONTEXT ctxobj = gc_get_context(gc);
    struct fpoint2h cp[3];
    int         first_arc;
    fract       ang;
    fract       ang1, ang2;
    fract       sin_ang1, cos_ang1, sin_ang2, cos_ang2;
    fract       arc_inc = (direction == COUNTER_CLOCK) ? ARC_INC : -ARC_INC;
    int         was_empty;
    int		big_enuf;
    int		circle = 0;
    int		dummystatus;

    if (gc_get_pathisshape(gc)) {
	cs_convert_pathshape_to_geometry(gcref);
	was_empty = 0;
    } else was_empty = iscurpathempty(ctxobj);
    gc_set_pathisclosed(gc, 0);

    if (origang1 == origang2) {		/* null arc. Just update currentpoint */
	ang1 = origang1 % fracti(360);
	cs_generate_pt(x, y, rad, ang1, &cp[0], &dummystatus, &sin_ang1, &cos_ang1);
	if (was_empty)
	    Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	else
	    Draw_B2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	pT1->x = pT2->x = cp[0].x;
	pT1->y = pT2->y = cp[0].y;
	return;
    }

    ang1 = origang1 % fracti(360);
    ang2 = origang2 % fracti(360);
    if ( abs(origang2 -origang1) >= fracti(360)) {  /* full circle */
	if (direction == COUNTER_CLOCK) {
	    ang1 = origang1;
	    ang2 = origang2; 
	} else {
	    ang1 = origang2;
	    ang2 = origang1;
	}
	ang = fracti(360);
	circle = 1;
  }
    else {				/* arc */
	if (direction == COUNTER_CLOCK) {
	    cs_frnormalize_arc(ang1, ang2, &ang1, &ang2);
	    ang = ang2 - ang1;
	} else {
	    cs_frnormalize_arc(ang2, ang1, &ang2, &ang1);
	    ang = ang1 - ang2;
	}
    }

    first_arc = 1;
    Curve(ctxobj, PATH_CURVE_BEZIER, 3);	/* order 3 = degree 2 =
						 * quadratic */
    while (ang > ARC_INC) {
	cs_arc_calc(x, y, rad, ang1, ang1 + arc_inc, arc_inc, cp, direction,
			 &big_enuf);
	if (first_arc) {
	    if (was_empty)
		Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	    else
		Draw_B2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	    first_arc = 0;
	    pT1->x = cp[0].x;
	    pT1->y = cp[0].y;
	}
	Draw_B2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
	Draw_B2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);
	ang1 += arc_inc;
	cs_angle_adj(&ang1);
	ang -= ARC_INC;
    }

   if (circle) { 
   	     cs_arc_calc(x, y, rad, ang1, ang1 + arc_inc, ang,
			    cp, direction, &big_enuf); 
             Draw_B2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
             Draw_B2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);

	     /* Now set the currentpoint */
	if ( (abs(ang2 - ang1)) > ARC_INC) {
            cs_generate_pt(x, y, rad, ang2, &cp[2], &dummystatus, 
			   &sin_ang1, &cos_ang1);
	     Draw_B2D(ctxobj, PT_MOVE, cp[2].x, cp[2].y);
	}
	pT1->x = cp[0].x ; pT1->y = cp[0].y;
    	pT2->x = cp[2].x ; pT2->y = cp[2].y;
    	
	return;
    } /* circle */

	/* If remaining arc fragment is degenerate,
	 * deal with it here.
	 * Move/Line to the begin point.
	 */
    if (abs(ang) < DEG_EPSILON) {
	frsincosd(ang1, &sin_ang1, &cos_ang1);
	cp[0].x = frmul(rad, cos_ang1) + x;
	cp[0].y = frmul(rad, sin_ang1) + y;
      if (first_arc) {	
	if (was_empty)
	    Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	else
	    Draw_B2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	    }
	 /*
	  *   Full degeneracy => return
	  *   Degenerate to vector => line to endpt & return
	  */
	frsincosd(ang2, &sin_ang2, &cos_ang2);
	cp[2].x = frmul(rad, cos_ang2) + x;
	cp[2].y = frmul(rad, sin_ang2) + y;
	if ( (abs(cp[2].x - cp[0].x)
	    + abs(cp[2].y - cp[0].y)) > DISTANCE_EPSILON ) {
	        Draw_B2D(ctxobj, PT_LINE, cp[2].x, cp[2].y);
	}
	pT1->x = cp[0].x; pT1->y = cp[0].y;
	pT2->x = cp[2].x; pT2->y = cp[2].y;
	return;
    }

        cs_arc_calc(x, y, rad, ang1, ang2, ang, cp, direction, &big_enuf);
    if (big_enuf) {
        if (first_arc) {
	    if (was_empty)
	        Draw_B2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	    else
	        Draw_B2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	    pT1->x = cp[0].x;
	    pT1->y = cp[0].y;
        }
        Draw_B2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
        Draw_B2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);
    }
    pT2->x = cp[2].x;
    pT2->y = cp[2].y;
}


/*
 * cs_arc_calc()
 *
 * in:	x, y	center
 *	r	radius
 *	a1	start angle (degrees) (fract library uses degrees)
 *	a2	end angle   (degrees)
 *	ang	angle delta (degrees)
 *	direction	CLOCK_WISE or COUNTER_CLOCK
 *
 * out:	cp[0-2]		Rational Quadratic Bezier points defining the requested arc.
 */
cs_arc_calc(cenx, ceny, rad, a1, a2, ang, cp, direction, big_enuf)
    fract       cenx,
                ceny;
    fract       rad;
    fract       a1;
    fract       a2;
    fract       ang;
    struct fpoint2h cp[];
    int         direction;
    int		*big_enuf;
{
    fract       len;		/* length of derivative at either end of arc */
    fract       sin_a1;		/* sin of start angle */
    fract       cos_a1;		/* cos of start angle */
    fract       sin_a2;		/* sin of end angle */
    fract       cos_a2;		/* cos of end angle */
    fract       sin_ang;	/* sin of subtended angle */
    fract       cos_ang;	/* cos of subtended angle */
    int		res1, res2;	/* result indicator for cs_generate_cp */

    *big_enuf = 1;
    ang = ang >> 1;
    /*
     * Scale derivative according to subtended angle. (For a
     * derivation/explanation of this scale factor, cf Mortenson, "Geometric
     * Modelling". pp87-8. Since Mortenson uses Hermite curves, we scale his
     * deriv by 1/2 to get the quadratic Bezier length.)
     */
    frsincosd(ang, &sin_ang, &cos_ang);
    sin_ang = abs(sin_ang);
    cos_ang = abs(cos_ang);

    if (sin_ang < SIN_EPSILON) {
	len = fracti(0);
    } else {
	len = frdiv(frmul(rad, sin_ang), cos_ang);
    }

    /*
     * Assign initial points for the Bezier curve according to radius &
     * derivative. (Deriv is always at right angle to radius.) Then rotate
     * each end to the appropriate angle, and translate to the requested
     * center.
     */
    if (direction == CLOCK_WISE)
	cp[1].y = (-len);
    else
	cp[1].y = len;

    cs_generate_pt(cenx, ceny, rad, a1, &cp[0], &res1, &sin_a1, &cos_a1);
    cs_generate_pt(cenx, ceny, rad, a2, &cp[2], &res2, &sin_a2, &cos_a2);
    /*
     * For performance & precision
     *  - optimize vertical/horizontal cases.
     */
    switch (res1) {
    case 1:		/* a1 horizontal */
	switch (res2) {
	case -1:	    /* a2 vertical */
	    cp[1].x = cp[0].x;
	    cp[1].y = cp[2].y;
	    cp[1].w = FRSQRT2>>1;
	    break;

	case 1:		    /* a2 horizontal */
	    *big_enuf = 0;
#if 0
	    Printf("cs_arc_calc: both angles horizontal\n");
#endif
	    break;

	case 0:		    /* a2 neither */
	    cp[1].x = frmul(rad, cos_a2) - frmul(-cp[1].y, sin_a2) + cenx;
	    cp[1].y = frmul(rad, sin_a2) + frmul(-cp[1].y, cos_a2) + ceny;
	    cp[1].w = cos_ang;
	}
	break;

    case -1:		/* a1 vertical  */
	switch (res2) {
	case 1:		    /* a2 horizontal */
	    cp[1].x = cp[2].x;
	    cp[1].y = cp[0].y;
	    cp[1].w = FRSQRT2>>1;
	    break;

	case -1:	    /* a2 vertical */
	    *big_enuf = 0;
#if 0
	    Printf("cs_arc_calc: both angles vertical\n");
#endif
	    break;

	case 0:		    /* a2 neither */
	    cp[1].x = frmul(rad, cos_a2) - frmul(-cp[1].y, sin_a2) + cenx;
	    cp[1].y = frmul(rad, sin_a2) + frmul(-cp[1].y, cos_a2) + ceny;
	    cp[1].w = cos_ang;
	}
	break;

    case 0:		/* a1 neither */
	    cp[1].x = frmul(rad, cos_a1) - frmul(cp[1].y, sin_a1) + cenx;
	    cp[1].y = frmul(rad, sin_a1) + frmul(cp[1].y, cos_a1) + ceny;
	    cp[1].w = cos_ang;
	break;
    }
}				/* end cs_arc_calc */

/*
 * in:	ang	0 < ang <= 360
 *	cen
 *	rad
 *
 * out:	*cp	on circumference at angle and radius.
 *	*xc *yc 
 */
static
cs_generate_pt(cenx, ceny, rad, ang, cp, res, sin_ang, cos_ang)
    register	fract	cenx, ceny, rad;
		fract	ang;
		fract	*sin_ang, *cos_ang;
    register	struct fpoint2h *cp;
    register 	int	*res;
{
    cs_angle_adj(&ang);
    if ( (real_close(ang, fracti(0))) || (real_close(ang, fracti(360))) ) {
	cp->x = cenx + rad;
	cp->y = ceny;
	*res = 1;
    } else if ( real_close(ang, fracti(180)) ) {
	cp->x = cenx - rad;
	cp->y = ceny;
	*res = 1;
    } else if ( real_close(ang, fracti(90)) ) {
	cp->x = cenx;
	cp->y = ceny + rad;
	*res = -1;
    } else if ( real_close(ang, fracti(270)) ) {
	cp->x = cenx;
	cp->y = ceny - rad;
	*res = -1;
    } else {
	frsincosd(ang, sin_ang, cos_ang);
	cp->x = frmul(rad, *cos_ang) + cenx;
	cp->y = frmul(rad, *sin_ang) + ceny;
	*res = 0;
    }
    cp->w = fracti(1);
}

/*
 * cs_frnormalize_arc() 0 <= a1 < 360, a1 < a2 <= a2+360
 */
cs_frnormalize_arc(a1, a2, pa1, pa2)
    fract a1, a2, *pa1, *pa2;
{
    fract temp;
    register fract ang1, ang2;

    ang1 = a1;			/* 0 <= a1 < 360 */
    while (ang1 < 0)
	ang1 += fracti(360);
    while (ang1 >= fracti(360))
	ang1 -= fracti(360);

    temp = ang1 + fracti(360);
    ang2 = a2;
    while (ang2 <= ang1)	/* a1 < a2 <= a1+360 */
	ang2 += fracti(360);
    while (ang2 > temp)
	ang2 -= fracti(360);

    *pa1 = ang1;
    *pa2 = ang2;
}

/*
 * cs_angle_adj()	0 <= ang < 360
 */
cs_angle_adj(angle)
    register fract *angle;
{
    while (*angle <= fracti(0))
	*angle += fracti(360);

    while (*angle > fracti(360))
	*angle -= fracti(360);
}



/* cs_frarcto()
 *
 * in:	gc		GRAPHICS_CONTEXT
 *	x1, y1,
 *	x2, y2,		define angle with rounded corner
 *	r		radius of rounded corner
 *
 * out:	*pT1x, *pT1y, *pT2x, pT2y
 *			Tangent points where edges meet rounded corner
 *	ctxobj		1st edge and arc added to current path
 */
int
cs_frarcto(gcref, x1, y1, x2, y2, r, pT1x, pT1y, pT2x, pT2y)
    REF         gcref;
    fract       x1,
                y1,
                x2,
                y2,
                r;
    fract      *pT1x,
               *pT1y,
               *pT2x,
               *pT2y;
{
    register    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register    CONTEXT ctxobj = gc_get_context(gc);
    int         dir;
    fract       dx0,
                dy0,
                dx1,
                dy1;
    fract       ang1,
                ang2,
                subtended,
                ang_bisector,
                cos_bisector,
                sin_bisector;
    fract       cenhypot,
                cenx,
                ceny;
    fract       x0,
                y0;		/* current point */
    fract       a1,
                a2;		/* angles for cs_frarc */
    static 
    TRANSFORM  	trans;
    POINT_B2D   d_d0,d_d1;
    struct fpoint t1,
                t2;

    if ( !cv_frcurrentpoint(gc, &x0, &y0) )
        return(0);

    trans = Get_Context(ctxobj,CTX_VIEW_TRANSFORM);
    /*
     * Check for valid distance between each pair of points
     */
    dx0 = x0 - x1;
    dy0 = y0 - y1;
    
    /* Check for degenerate edges, but first warp to device space. 
     * Previously, dx0 and dy0 in user space were used now their device
     * space counterparts d_d0 d_d1 will be used. Cause of bugid#1054759
     */

    d_d0.x = dx0; 
    d_d0.y = dy0;
    d_d0.t = d_d1.t = PT_BIN2D | PT_REL;

     if (trans) 
	Point_Transform(trans,&d_d0);

    if (abs(d_d0.x) + abs(d_d0.y) < DISTANCE_EPSILON) {
	/* 1st edge degenerate. Just Return. */
	*pT1x = *pT2x = x1;
	*pT1y = *pT2y = y1;
	return(1);
    }
    dx1 = x2 - x1;
    dy1 = y2 - y1;

    /* transform to device coordinates */
    d_d1.x = dx1;
    d_d1.y = dy1;

     if (trans) 
	Point_Transform(trans,&d_d1);

    if (abs(d_d1.x) + abs(d_d1.y) < DISTANCE_EPSILON) {
	/* 2nd edge degenerate. Just line to p1. */
	Draw_B2D(ctxobj, PT_LINE, x1, y1);
	*pT1x = *pT2x = x1;
	*pT1y = *pT2y = y1;
	return(1);
    }
			/* vertical -> horizontal */
    if ( (x0 == x1) && (y2 == y1) ) {
/*  if ( (abs(d_d0.x) < DISTANCE_EPSILON) && (abs(d_d1.y) < DISTANCE_EPSILON)) */
	if (dy0 < fracti(0)) {	/* upward */
	    ceny = y1 - r;
	    a2 = fracti(90);
	    if (dx1 > 0) {		/* rightward */
		cenx = x1 + r;
		a1 = fracti(180);
		dir = CLOCK_WISE;
	    } else {			/* leftward */
		cenx = x1 - r;
		a1 = fracti(0);
		dir = COUNTER_CLOCK;
	    }
	} else {		/* downward */
	    ceny = y1 + r;
	    a2 = fracti(270);
	    if (dx1 > 0) {		/* rightward */
		cenx = x1 + r;
		a1 = fracti(180);
		dir = COUNTER_CLOCK;
	    } else {		 	/* leftward */
		cenx = x1 - r;
		a1 = fracti(0);
		dir = CLOCK_WISE;
	    }
	} /* downward */
    }
			/* horizontal -> vertical */
    else if ( (y0 == y1) && (x2 == x1) ) {
/* else if ( (abs(d_d0.y) < DISTANCE_EPSILON) && (abs(d_d1.x) < DISTANCE_EPSILON) ) { */
	if (dx0 < fracti(0)) {	/* rightward */
	    cenx = x1 - r;
	    a2 = fracti(0);
	    if (dy1 > 0) {	    /* upward */
		ceny = y1 + r;
		a1 = fracti(270);
		dir = COUNTER_CLOCK;
	    } else {		    /* downward */
		ceny = y1 - r;
		a1 = fracti(90);
		dir = CLOCK_WISE;
	    }
	} else {		/* leftward */
	    cenx = x1 + r;
	    a2 = fracti(180);
	    if (dy1 > 0) {	    /* upward */
		ceny = y1 + r;
		a1 = fracti(270);
		dir = CLOCK_WISE;
	    } else {		    /* downward */
		ceny = y1 - r;
		a1 = fracti(90);
		dir = COUNTER_CLOCK;
	    }
	} /* leftward */
    } /* horiz -> vert */

    else { /* General case. Crunch those numbers. */
    /*
     * Calculate the angles of the two edges (ang1, ang2), and the angle they
     * subtend.
     */
    ang1 = fratan2(dy0, dx0);	/* 0 <= fratan2 < 360 */
    ang2 = fratan2(dy1, dx1);
    if (ang2 < ang1)		/* Assure consistency ...  */
	ang2 += fracti(360);	/* ... of subtended angle. */

    subtended = ang1 - ang2;
    cs_angle_adj(&subtended);

    /*
     * if the two line segments are nearly colinear, we have degenerated arc,
     * just draw to the vertex and return.
     */
    if ((abs(subtended - fracti(180)) < DEG_EPSILON) ||
	    (abs(subtended - fracti(360)) < DEG_EPSILON) ||
	    (abs(subtended) < DEG_EPSILON)) {
	Draw_B2D(ctxobj, PT_LINE, x1, y1);
	*pT1x = *pT2x = x1;
	*pT1y = *pT2y = y1;
	return(1);
    }
    ang_bisector = (ang1 + ang2) >> 1;
    if (subtended > fracti(180)) {
	dir = CLOCK_WISE;
	a1 = ang1 - fracti(90);
	a2 = ang2 + fracti(90);
    } else {
	dir = COUNTER_CLOCK;
	a1 = ang1 + fracti(90);
	a2 = ang2 - fracti(90);
	ang_bisector += fracti(180);	/* use concave angle */
	cs_angle_adj(&ang_bisector);
    }
    cs_angle_adj(&a1);
    cs_angle_adj(&a2);

    /*
     * Calculate the center point.
     */
    frsincosd(ang_bisector, &sin_bisector, &cos_bisector);
    cenhypot = frdiv(r, frsind(subtended >> 1));
    cenx = x1 + frmul(cenhypot, cos_bisector);
    ceny = y1 + frmul(cenhypot, sin_bisector);
    } /* general case */

    cs_frarc(gcref, cenx, ceny, r, a1, a2, &t1, &t2, dir);
    *pT1x = t1.x;
    *pT1y = t1.y;
    *pT2x = t2.x;
    *pT2y = t2.y;

    return(1);
}
