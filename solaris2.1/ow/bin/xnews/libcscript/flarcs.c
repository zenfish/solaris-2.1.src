#ident "@(#)flarcs.c	24.12 92/09/21 LIBCSCRIPT SMI"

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

/* flarcs.c
 * functions for producing arcs
 * 	cs_flarc()	float point version
 *
 * round-cornered angles
 * 	cs_flarcto()	float point version
 */

#include <math.h>
#include <cscript/cs_context.h>
#include <cscript/cscript.h>
#include "cv_common.h"

#ifdef iscurpathempty
#undef iscurpathempty
#endif
#define iscurpathempty(ctx) ((ctx)->ctx_buf_top == (ctx)->ctx_buf_ptr)

/* Note on ARC_INCrement:
 * Each rational quadratic Bezier curve is capable of representing an
 * arc of <=120deg accurately. Nonetheless, we break the requested
 * arc into steps of 90deg, for the sake of the visual symmetry it
 * lends to full circles, or adjacent quadrants of circles.
 * (The same concern applies as well to ellipses.)
 */
#define ARC_INC			90.0
#define SIN_EPSILON		0.001
#define DEG_EPSILON		0.5
#define DISTANCE_EPSILON	1.0


/* flcubic_approx_to_conic
 * in: q0 q1 q2		quadratic rational ctl pts
 *
 * out: c0 c1 c2 c3	cubic euclidean ctl pts
 *
 * assumption:	q0.w = q2.w = 1. This is usual for conics.
 * references:  Mortenson "Geometric Modeling" pp 79-81.
 *		 (for endpoint derivatives in terms of s)
 *		siggraph 87 course 20 notes. p.27
 *		 (for s in terms of q1.w)
 */
flcubic_approx_to_conic(q0, q1, q2, c0, c1, c2, c3)
    struct dpoint2h *q0, *q1, *q2;
    struct dpoint   *c0, *c1, *c2, *c3;
{
    double s;
    c0->x = q0->x; c3->x = q2->x;
    c0->y = q0->y; c3->y = q2->y;

    s = q1->w / (1.0 + q1->w);
    s = s * 4.0 / 3.0;	 /* 1/3 = len(cubicbezieredge)/len(deriv) */

    c1->x = c0->x + s * (q1->x - q0->x);
    c1->y = c0->y + s * (q1->y - q0->y);
    c2->x = c3->x + s * (q1->x - q2->x);
    c2->y = c3->y + s * (q1->y - q2->y);
}

/* cs_flarc()
 *
 * in:	gc	GRAPHICS_CONTEXT
 *	x,y	center of arc
 *	rad	radius of arc
 *	ang1	start angle (in degrees)
 *	ang2	end angle
 *	direction	CLOCK_WISE or COUNTER_CLOCK
 *
 * out:	one or more rational quadratic Bezier curves (ie conics)
 *	    added to the current path in the ctx associated with
 *	    gc. The conics describe the requested arc.
 *	*pT1	1st tangent point
 *	*pT2	2nd tangent point
 */
void
cs_flarc(gcref, x, y, rad, origang1, origang2, pT1, pT2, direction)
    REF         gcref;
    double      x,
                y,
                rad,
                origang1,
                origang2;
    struct dpoint *pT1,
               *pT2;
    int         direction;
{
    register    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register    CONTEXT ctxobj = gc_get_context(gc);
    struct dpoint2h cp[3];
    int         first_arc;
    double      ang;
    double      ang1, ang2;
    double      sin_ang1, cos_ang1, sin_ang2, cos_ang2;
    double      arc_inc = (direction == COUNTER_CLOCK) ? ARC_INC : -ARC_INC;
    int         was_empty;
    int		big_enuf;
    int		circle = 0;
    int		dummystatus;

    if (gc_get_pathisshape(gc)) {
	cs_convert_pathshape_to_geometry(gcref);
	was_empty = 0;
    } else was_empty = iscurpathempty(ctxobj);
    gc_set_pathisclosed(gc, 0);


    if (origang1 == origang2) {  /* null arc */
	ang1 = fmod(origang1, 360.0); 
	cs_generate_pt(x, y, rad, ang1, &cp[0], &dummystatus, &sin_ang1,
		       &cos_ang1);

	if (was_empty)
	    Draw_F2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	else
	    Draw_F2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
 	pT1->x = pT2->x = cp[0].x;	
 	pT1->y = pT2->y = cp[0].y;	
	return;
      } /* null arc */

    ang1 = fmod(origang1, 360.0);
    ang2 = fmod(origang2, 360.0);
    if (fabs(origang2 - origang1) >= 360.0) {		/* full circle */
	ang1 = direction == COUNTER_CLOCK ? origang1 : origang2;
	ang2 = direction == COUNTER_CLOCK ? origang2 : origang1;
	ang = 360.0;
	circle = 1;
    } else {				/* arc */
	if (direction == COUNTER_CLOCK) {
	    cs_flnormalize_arc(ang1, ang2, &ang1, &ang2);
	    ang = ang2 - ang1;
	} else {
	    cs_flnormalize_arc(ang2, ang1, &ang2, &ang1);
	    ang = ang1 - ang2;
	}
    }

    first_arc = 1;
    Curve(ctxobj, PATH_CURVE_BEZIER, 3);	/* order 3 = degree 2 =
						 * quadratic */
    while (ang > ARC_INC) {
	cs_flarc_calc(x, y, rad, ang1, ang1 + arc_inc, arc_inc, cp, direction,
			 &big_enuf);
	if (first_arc) {
	    if (was_empty)
		Draw_F2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	    else
		Draw_F2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	    first_arc = 0;
	    pT1->x = cp[0].x;
	    pT1->y = cp[0].y;
	}
	Draw_F2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
	Draw_F2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);
	ang1 += arc_inc;
	cs_flangle_adj(&ang1);
	ang -= ARC_INC;
    }
	
    if (circle) { 
	cs_flarc_calc(x, y, rad, ang1, ang1 + arc_inc, ang, 
				 cp, direction, &big_enuf);
        Draw_F2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
        Draw_F2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);

	/* Now set the currentpoint - if needed  */

	if ( (fabs( ang2 - ang1)) > ARC_INC) { 
		cs_generate_pt(x, y, rad, ang2, &cp[2], &dummystatus,
			       &sin_ang1, &cos_ang1);
	    Draw_F2D(ctxobj, PT_MOVE, cp[2].x, cp[2].y);
	}
	pT1->x = cp[0].x; pT1->y = cp[0].y;
	pT2->x = cp[2].x; pT2->y = cp[2].y;
	return;
   } /* circle */
				


    if (fabs(ang) < DEG_EPSILON) {
	/* Might be degenerate. Test further.
	 * Move/Line to the begin point.
	 */
	sin_ang1 = sin(ang1 * M_PI/180.0);
	cos_ang1 = cos(ang1 * M_PI/180.0);
	cp[0].x = rad * cos_ang1 + x;
	cp[0].y = rad * sin_ang1 + y;
	if (was_empty)
	    Draw_F2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	else
	    Draw_F2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	/* Possible cases:
	 *   Full degeneracy - return
	 *   Degenerate to vector - line to end & return
	 */
	sin_ang2 = sin(ang2 * M_PI/180.0);
	cos_ang2 = cos(ang2 * M_PI/180.0);
	cp[2].x = rad * cos_ang2 + x;
	cp[2].y = rad * sin_ang2 + y;
	if ( (fabs(cp[2].x - cp[0].x)
	    + fabs(cp[2].y - cp[0].y)) > DISTANCE_EPSILON ) {
	        Draw_F2D(ctxobj, PT_LINE, cp[2].x, cp[2].y);
	}
	pT1->x = cp[0].x; pT1->y = cp[0].y;
	pT2->x = cp[2].x; pT2->y = cp[2].y;
	return;
    }

    cs_flarc_calc(x, y, rad, ang1, ang2, ang, cp, direction, &big_enuf);
    if (big_enuf) {
        if (first_arc) {
	    if (was_empty)
	        Draw_F2D(ctxobj, PT_MOVE, cp[0].x, cp[0].y);
	    else
	        Draw_F2D(ctxobj, PT_LINE, cp[0].x, cp[0].y);
	    pT1->x = cp[0].x;
	    pT1->y = cp[0].y;
        }
        Draw_F2H(ctxobj, PT_CURVE, cp[1].x, cp[1].y, cp[1].w);
        Draw_F2H(ctxobj, PT_CURVE, cp[2].x, cp[2].y, cp[2].w);
    }
    pT2->x = cp[2].x;
    pT2->y = cp[2].y;
}

#define real_close(a,b) (fabs(a-b) < DEG_EPSILON)

/*
 * cs_flarc_calc()
 *
 * in:	x, y	center
 *	r	radius
 *	a1	start angle (degrees) 
 *	a2	end angle   (degrees)
 *	ang	angle delta (degrees)
 *	direction	CLOCK_WISE or COUNTER_CLOCK
 *
 * out:	cp[0-2]		Rational Quadratic Bezier points defining the requested arc.
 */
cs_flarc_calc(cenx, ceny, rad, a1, a2, ang, cp, direction, big_enuf)
    double       cenx,
                 ceny;
    double       rad;
    double       a1;
    double       a2;
    double       ang;
    struct dpoint2h cp[];
    int          direction;
    int		*big_enuf;
{
    double       len;		/* length of derivative at either end of arc */
    double       sin_a1;		/* sin of start angle */
    double       cos_a1;		/* cos of start angle */
    double       sin_a2;		/* sin of end angle */
    double       cos_a2;		/* cos of end angle */
    double       sin_ang;	/* sin of subtended angle */
    double       cos_ang;	/* cos of subtended angle */
    int		 res1, res2;	/* result indicator for cs_generate_cp */

    *big_enuf = 1;
    ang = ang * 0.5;
    /*
     * Scale derivative according to subtended angle. (For a
     * derivation/explanation of this scale factor, cf Mortenson, "Geometric
     * Modelling". pp87-8. Since Mortenson uses Hermite curves, we scale his
     * deriv by 1/2 to get the quadratic Bezier length.)
     */
    sin_ang = sin(ang * M_PI/180.0);
    cos_ang = cos(ang * M_PI/180.0);

    sin_ang = fabs(sin_ang);
    cos_ang = fabs(cos_ang);

    if (sin_ang < SIN_EPSILON)
	len = 0.0;
    else
	len = (rad * sin_ang)/cos_ang;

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
	    cp[1].w = M_SQRT1_2;
	    break;

	case 1:		    /* a2 horizontal */
	    *big_enuf = 0;
#ifdef DEBUG
	    Printf("cs_flarc_calc: both angles horizontal\n");
#endif
	    break;

	case 0:		    /* a2 neither */
	    cp[1].x = (rad * cos_a2) - (-cp[1].y * sin_a2) + cenx;
	    cp[1].y = (rad * sin_a2) + (-cp[1].y * cos_a2) + ceny;
	    cp[1].w = cos_ang;
	}
	break;

    case -1:		/* a1 vertical  */
	switch (res2) {
	case 1:		    /* a2 horizontal */
	    cp[1].x = cp[2].x;
	    cp[1].y = cp[0].y;
	    cp[1].w = M_SQRT1_2;
	    break;

	case -1:	    /* a2 vertical */
	    *big_enuf = 0;
#ifdef DEBUG
	    Printf("cs_flarc_calc: both angles vertical\n");
#endif
	    break;

	case 0:		    /* a2 neither */
	    cp[1].x = (rad * cos_a2) - (-cp[1].y * sin_a2) + cenx;
	    cp[1].y = (rad * sin_a2) + (-cp[1].y * cos_a2) + ceny;
	    cp[1].w = cos_ang;
	}
	break;

    case 0:		/* a1 neither */
	    cp[1].x = (rad * cos_a1) - (cp[1].y * sin_a1) + cenx;
	    cp[1].y = (rad * sin_a1) + (cp[1].y * cos_a1) + ceny;
	    cp[1].w = cos_ang;
	break;
    }
}				/* end cs_flarc_calc */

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
    register	double	cenx, ceny, rad;
		double	ang;
		double	*sin_ang, *cos_ang;
    register	struct dpoint2h *cp;
    register 	int	*res;
{
    cs_flangle_adj(&ang);
    if ( (real_close(ang, 0.0)) || (real_close(ang, 360.0)) ) {
	cp->x = cenx + rad;
	cp->y = ceny;
	*res = 1;
    } else if ( real_close(ang, 180.0) ) {
	cp->x = cenx - rad;
	cp->y = ceny;
	*res = 1;
    } else if ( real_close(ang, 90.0) ) {
	cp->x = cenx;
	cp->y = ceny + rad;
	*res = -1;
    } else if ( real_close(ang, 270.0) ) {
	cp->x = cenx;
	cp->y = ceny - rad;
	*res = -1;
    } else {
	*sin_ang = sin( ang * M_PI/180.0);
	*cos_ang = cos( ang * M_PI/180.0);
	cp->x = rad * (*cos_ang) + cenx;
	cp->y = rad * (*sin_ang) + ceny;
	*res = 0;
    }
    cp->w = 1.0;
}

/*
 * cs_flnormalize_arc() 0 <= a1 < 360.0, a1 < a2 <= a2+360.0
 */
cs_flnormalize_arc(a1, a2, pa1, pa2)
    double a1, a2, *pa1, *pa2;
{
    double temp;
    register double ang1, ang2;

    ang1 = a1;			/* 0 <= a1 < 360 */
    while (ang1 < 0.0)
	ang1 += 360.0;
    while (ang1 >= 360.0)
	ang1 -= 360.0;

    temp = ang1 + 360.0;
    ang2 = a2;
    while (ang2 <= ang1)	/* a1 < a2 <= a1+360 */
	ang2 += 360.0;
    while (ang2 > temp)
	ang2 -= 360.0;

    *pa1 = ang1;
    *pa2 = ang2;
}

/*
 * cs_flangle_adj()	0 <= ang < 360
 */
cs_flangle_adj(angle)
    register double *angle;
{
    while (*angle < 0.0)
	*angle += 360.0;

    while (*angle >= 360.0)
	*angle -= 360.0;
}


/* cs_flarcto()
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
cs_flarcto(gcref, x1, y1, x2, y2, r, pT1x, pT1y, pT2x, pT2y)
    REF         gcref;
    float       x1,
                y1,
                x2,
                y2,
                r;
    float      *pT1x,
               *pT1y,
               *pT2x,
               *pT2y;
{
    register    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register    CONTEXT ctxobj = gc_get_context(gc);
    int         dir;
    double      dx0,
                dy0,
                dx1,
                dy1;
    double      ang1,
                ang2,
                subtended,
                ang_bisector,
                cos_bisector,
                sin_bisector;
    double      cenhypot,
                cenx,
                ceny;
    float	tempx, tempy;
    double      x0,
                y0;		/* current point */
    static
    TRANSFORM	trans;
    POINT_F2D	d_d0,d_d1;
    double      a1,
                a2;		/* angles for cs_flarc */
    struct dpoint t1,
                t2;

    if ( !cv_flcurrentpoint(gc, &tempx, &tempy) )
        return(0);

    x0 = /* (double) */ tempx;
    y0 = (double)tempy;

    trans = Get_Context(ctxobj,CTX_VIEW_TRANSFORM);
    /*
     * Check for valid distance between each pair of points
     */
    dx0 = x0 - x1;
    dy0 = y0 - y1;

    d_d0.x = dx0;
    d_d0.y = dy0;
    d_d0.t = d_d1.t = PT_FLT2D | PT_REL;

     if (trans)
	Point_Transform(trans,&d_d0);

    if (fabs(d_d0.x) + fabs(d_d0.y) < DISTANCE_EPSILON) {
	/* 1st edge degenerate. Just Return. */
	*pT1x = *pT2x = x1;
	*pT1y = *pT2y = y1;
	return(1);
    }
    dx1 = x2 - x1;
    dy1 = y2 - y1;

    d_d1.x = dx1;
    d_d1.y = dy1;

     if (trans)
	Point_Transform(trans,&d_d1);

    if (fabs(d_d1.x) + fabs(d_d1.y) < DISTANCE_EPSILON) {
	/* 2nd edge degenerate. Just line to p1. */
	Draw_F2D(ctxobj, PT_LINE, x1, y1);
	*pT1x = *pT2x = x1;
	*pT1y = *pT2y = y1;
	return(1);
    }
			/* vertical -> horizontal */
    if ( (x0 == x1) && (y2 == y1) ) {
/*   if ( (fabs(dx0) < DISTANCE_EPSILON) && (fabs(dy1) < DISTANCE_EPSILON) ) */
	if (dy0 < 0.0) {	/* upward */
	    ceny = y1 - r;
	    a2 = 90.0;
	    if (dx1 > 0.0) {		/* rightward */
		cenx = x1 + r;
		a1 = 180.0;
		dir = CLOCK_WISE;
	    } else {			/* leftward */
		cenx = x1 - r;
		a1 = 0.0;
		dir = COUNTER_CLOCK;
	    }
	} else {		/* downward */
	    ceny = y1 + r;
	    a2 = 270.0;
	    if (dx1 > 0) {		/* rightward */
		cenx = x1 + r;
		a1 = 180.0;
		dir = COUNTER_CLOCK;
	    } else {		 	/* leftward */
		cenx = x1 - r;
		a1 = 0.0;
		dir = CLOCK_WISE;
	    }
	} /* downward */
    }
			/* horizontal -> vertical */
    else if ( (y0 == y1) && (x2 == x1) ) {
/*  else if ( (fabs(dy0) < DISTANCE_EPSILON) && (fabs(dx1) < DISTANCE_EPSILON) ) */ 
	if (dx0 < 0.0) {	/* rightward */
	    cenx = x1 - r;
	    a2 = 0.0;
	    if (dy1 > 0) {	    /* upward */
		ceny = y1 + r;
		a1 = 270.0;
		dir = COUNTER_CLOCK;
	    } else {		    /* downward */
		ceny = y1 - r;
		a1 = 90.0;
		dir = CLOCK_WISE;
	    }
	} else {		/* leftward */
	    cenx = x1 + r;
	    a2 = 180.0;
	    if (dy1 > 0) {	    /* upward */
		ceny = y1 + r;
		a1 = 270.0;
		dir = CLOCK_WISE;
	    } else {		    /* downward */
		ceny = y1 - r;
		a1 = 90.0;
		dir = COUNTER_CLOCK;
	    }
	} /* leftward */
    } /* horiz -> vert */

    else { /* General case. Crunch those numbers. */
    /*
     * Calculate the angles of the two edges (ang1, ang2), and the angle they
     * subtend.
     */
    ang1 = atan2(dy0, dx0) * 180.0/M_PI;	/* -pi <= atan2 < pi */
    ang2 = atan2(dy1, dx1) * 180.0/M_PI;
    if (ang1 < 0.0) ang1 += 360.0;
    if (ang2 < 0.0) ang2 += 360.0;
    if (ang2 < ang1)		/* Assure consistency ...  */
	ang2 += 360.0;	/* ... of subtended angle. */

    subtended = ang1 - ang2;
    cs_flangle_adj(&subtended);

    /*
     * if the two line segments are nearly colinear, we have degenerated arc,
     * just draw to the vertex and return.
     */
    if ((fabs(subtended - 180.0) < DEG_EPSILON) ||
	    (fabs(subtended - 360.0) < DEG_EPSILON) ||
	    (fabs(subtended) < DEG_EPSILON)) {
	Draw_F2D(ctxobj, PT_LINE, x1, y1);
	*pT1x = *pT2x = x1;
	*pT1y = *pT2y = y1;
	return(1);
    }
    ang_bisector = (ang1 + ang2) * 0.5;
    if (subtended > 180.0) {
	dir = CLOCK_WISE;
	a1 = ang1 - 90.0;
	a2 = ang2 + 90.0;
    } else {
	dir = COUNTER_CLOCK;
	a1 = ang1 + 90.0;
	a2 = ang2 - 90.0;
	ang_bisector += 180.0;	/* use concave angle */
	cs_flangle_adj(&ang_bisector);
    }
    cs_flangle_adj(&a1);
    cs_flangle_adj(&a2);

    /*
     * Calculate the center point.
     */
    sin_bisector = sin(ang_bisector * M_PI/180.0);
    cos_bisector = cos(ang_bisector * M_PI/180.0);
    cenhypot = r / sin(subtended * 0.5 * M_PI/180.0);
/*    cenhypot = frdiv(r, frsind(subtended >> 1)); */
    cenx = x1 + cenhypot * cos_bisector;
    ceny = y1 + cenhypot * sin_bisector;
    } /* general case */

    cs_flarc(gcref, cenx, ceny, r, a1, a2, &t1, &t2, dir);
    *pT1x = t1.x;
    *pT1y = t1.y;
    *pT2x = t2.x;
    *pT2y = t2.y;

    return(1);
}
