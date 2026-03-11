#ifndef lint
static char sccsid[] = "@(#)arcs.c 24.1 90/08/06";
#endif

/*
 * REMIND - This file is obsolete after Shapes Version 2.
 *
 * arcs.c
 * functions for producing arcs
 *
 * clockwise arcs
 *	cs_arc()	integer version
 * 	cs_flarc()	float version
 * 	cs_frarc()	fract version	Moved to frarcs.c
 *
 * counterclockwise arcs
 *	cs_arcn()	integer version
 * 	cs_flarcn()	float version
 * 	cs_frarcn()	fract version	Combined with cs_frarc
 *
 * round-cornered angles
 *	cs_arcto()	integer version
 * 	cs_flarcto()	float version
 * 	cs_frarcto()	fract version	Moved to frarcs.c
 *
 * Utilities adapted from the Shapes library.
 * When the Shapes library is supported again, these functions may
 * go there.
 * 	sh_arc_path()
 * 	sh_arcn_path()
 * 	sh_arcto_path()
 * 	sh_arc_calc()
 * 	sh_angle_adj()
 *
 */


#include <cscript/cs_context.h>
#include <math.h>
#include "cv_common.h"

#if sh_version < 2

#define CLOCK_WISE      0
#define COUNTER_CLOCK   1

#define	Arc	sh_arc_path
#define	Arcn	sh_arcn_path
#define	Arcto	sh_arcto_path

extern void cv_flcurrentpoint();

/*
 * Arc and Arcn functions
 */
	/* float version
	 */
void
cs_flarc(gc, x, y, r, a1, a2)
	REF   gc;
	float x, y, r, a1, a2;
{
	POINT cen, dummy1, dummy2;
	CONTEXT ctx;

	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	Point_F2D(&cen, x, y);
	sh_arc_path(ctx, &cen, r, a1, a2, &dummy1, &dummy2);
}


void
cs_flarcn(gc, x, y, r, a1, a2)
	REF   gc;
	float x, y, r, a1, a2;
{
	POINT cen, dummy1, dummy2;
	CONTEXT ctx;

   	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	Point_F2D(&cen, x, y);
	sh_arcn_path(ctx, &cen, r, a1, a2, &dummy1, &dummy2);
}

	/* fract version
	 */
void
cs_frarc(gc, x, y, r, a1, a2)
	REF   gc;
	fract x, y, r, a1, a2;
{
	POINT cen, dummy1, dummy2;
	float ang1, ang2, rad;
	CONTEXT ctx;
	register float flx = floatfr(x);
	register float fly = floatfr(y);

     	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	ang1 = floatfr(a1);
	ang2 = floatfr(a2);
	rad = floatfr(r);
	Point_F2D(&cen, flx, fly);
	sh_arc_path(ctx, &cen, rad, ang1, ang2, &dummy1, &dummy2);
}

void
cs_frarcn(gc, x, y, r, a1, a2)
	REF   gc;
	fract x, y, r, a1, a2;
{
	POINT cen, dummy1, dummy2;
	float ang1, ang2, rad;
	CONTEXT ctx;
	register float flx = floatfr(x);
	register float fly = floatfr(y);

  	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	ang1 = floatfr(a1);
	ang2 = floatfr(a2);
	rad = floatfr(r);
	Point_F2D(&cen, flx, fly);
	sh_arcn_path(ctx, &cen, rad, ang1, ang2, &dummy1, &dummy2);
}

	/* integer version
	 */
void
cs_arc(gc, x, y, r, a1, a2)
	REF gc;
	int x, y, r, a1, a2;
{
	POINT cen, dummy1, dummy2;
	float ang1, ang2, rad;
	CONTEXT ctx;

   	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	ang1 = a1;
	ang2 = a2;
	rad = r;
	Point_F2D(&cen, x, y);
	sh_arc_path(ctx, &cen, rad, ang1, ang2, &dummy1, &dummy2);
}

void
cs_arcn(gc, x, y, r, a1, a2)
	REF gc;
	int x, y, r, a1, a2;
{
	POINT cen, dummy1, dummy2;
	float ang1, ang2, rad;
	CONTEXT ctx;

	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	ang1 = a1;
	ang2 = a2;
	rad = r;
	Point_F2D(&cen, x, y);
	sh_arcn_path(ctx, &cen, rad, ang1, ang2, &dummy1, &dummy2);
}


void
cs_frarcto(gc, x1, y1, x2, y2, r, pXt1, pYt1, pXt2, pYt2)
	REF   gc;
	fract x1, y1, x2, y2, r, *pXt1, *pYt1, *pXt2, *pYt2;
{
	POINT	p0, p1, p2, t1, t2;
	float rad;
	float x0, y0;
	CONTEXT ctx;
	float flx, fly;

	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	cv_flcurrentpoint((GRAPHICS_CONTEXT)(entity_addr(gc)), &x0, &y0);
	Point_F2D(&p0, x0, y0);

	flx = floatfr(x1); fly = floatfr(y1);
	Point_F2D(&p1, flx, fly);

	flx = floatfr(x2); fly = floatfr(y2);
	Point_F2D(&p2, flx, fly);
	rad = floatfr(r);
	sh_arcto_path(ctx, &p0, &p1, &p2, rad, &t1, &t2);
 	cv_cast_point_to_fracts (&t1, pXt1, pYt1);
	cv_cast_point_to_fracts (&t2, pXt2, pYt2);
}


void
cs_flarcto(gc, x1, y1, x2, y2, r, pXt1, pYt1, pXt2, pYt2)
	REF   gc;
	float x1, y1, x2, y2, r, *pXt1, *pYt1, *pXt2, *pYt2;
{
	POINT	p0, p1, p2, t1, t2;
	float x0, y0;
	float t1x, t1y, t2x, t2y;
	CONTEXT ctx;

	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	cv_flcurrentpoint((GRAPHICS_CONTEXT)(entity_addr(gc)), &x0, &y0);
	Point_F2D(&p0, x0, y0);
	Point_F2D(&p1, x1, y1);
	Point_F2D(&p2, x2, y2);
	sh_arcto_path(ctx, &p0, &p1, &p2, r, &t1, &t2);
	cv_cast_point_to_floats (&t1, &t1x, &t1y);
	cv_cast_point_to_floats (&t2, &t2x, &t2y);
	*pXt1 = t1x; *pYt1 = t1y;
	*pXt2 = t2x; *pYt2 = t2y;
}



void
cs_arcto(gc, x1, y1, x2, y2, r, pXt1, pYt1, pXt2, pYt2)
	REF gc;
	int x1, y1, x2, y2, r, *pXt1, *pYt1, *pXt2, *pYt2;
{
	POINT	p0, p1, p2, t1, t2;
	float x0, y0;
	register float rad;
	CONTEXT ctx;

	ctx = gc_get_context((GRAPHICS_CONTEXT)(entity_addr(gc)));

	cv_flcurrentpoint((GRAPHICS_CONTEXT)(entity_addr(gc)), &x0, &y0);
	Point_F2D(&p0, x0, y0);
	Point_F2D(&p1, x1, y1);
	Point_F2D(&p2, x2, y2);
	rad = r;
	sh_arcto_path(ctx, &p0, &p1, &p2, rad, &t1, &t2);
	cv_cast_point_to_ints (&t1, pXt1, pYt1);
	cv_cast_point_to_ints (&t2, pXt2, pYt2);
}

/*
 * sh_arc.c: arc routines
 *
 * The following functions are no longer supported by Shapes.
 * They have been moved here for x/news.
 * Some code has been changed, and many comments added.
 *
 * A thing of beauty: ek's rotate-and-translate construction of
 * cubic bezier points to simulate an arc in sh_arc_calc.
 *
 * sh_angle_adj almost certainly needs some sophistication.
 *
 * sh_arc_path()
 * sh_arcn_path()
 * sh_arcto_path()
 * sh_arc_calc()
 * sh_angle_adj()
 *
 * Created Nov 03, 1987 (ek)
 * Modified for X/NeWS 25feb88 (jdb)
 */

/* Note on ARC_INCrement:
 * Reducing ARC_INC reduces the max deviation of the Cubic approximation
 * from a true arc. This reduction is achieved at the expense of performance,
 * since it means generating more cubics for each arc.
 * We use ARC_INC = 60 deg for which
 *		1E-6 < max deviation < 1E-5
 * This stepsize also produces 8-way symmetry in the control points
 * for full circles.
 * For discussion and a graph of the relationship betweem ARC_INC and max
 * deviation, see Mortenson, "Geometric Modeling" p90.
 */
#define ARC_INC			45.0
#define SIN_EPSILON		0.001
#define DEG_EPSILON		0.5
#define DISTANCE_EPSILON	1.0

/*
 * sh_arcn_path()
 *
 * in:	ctxobj	CONTEXT (not GRAPHICS_CONTEXT)
 *	cen	center of arc
 *	r	radius of arc
 *	a1	start angle (degrees?!)
 *	a2	end angle
 *	norm	normal vector to plane of arc	(unused at present)
 *	planept	point in plane of arc		(unused at present)
 *
 * out:	one or more cubic bezier curves added to current path in ctxobj.
 *		The bezier curves approximate the requested arc.
 *	*pT1	1st tangent point
 *	*pT2	2nd tangent point
 */
sh_arcn_path(ctxobj, cen, r, a1dbl, a2dbl, pT1, pT2)
	CONTEXT	ctxobj;
	POINT   *cen;
	float  r;
	float  a1dbl;
	float  a2dbl;
	POINT	*pT1;
	POINT	*pT2;
{
	float	ang;
	float	a1 = (float) a1dbl;
	float	a2 = (float) a2dbl;
	POINT	cp[4];
	int	first_arc;

	sh_angle_adj(&a1);
	sh_angle_adj(&a2);
	ang = a1 - a2;
	sh_angle_adj(&ang);
	if(ang == 0.0)
		ang = 360.0;

	first_arc = 1;

	while(ang > ARC_INC) {
		sh_arc_calc(cen, r, a1, a1-ARC_INC, ARC_INC, cp, COUNTER_CLOCK);
		if(first_arc) {
		        if (iscurpathempty (ctxobj))
			    Draw_F2D(ctxobj, PT_MOVE, cp[0].f.x, cp[0].f.y);
			else
			    Draw_F2D(ctxobj, PT_LINE, cp[0].f.x, cp[0].f.y);

			first_arc = 0;
			*pT1 = cp[0];
		}

		Draw_F2D(ctxobj, PT_CURVE, cp[1].f.x, cp[1].f.y);
		Draw_F2D(ctxobj, PT_CURVE, cp[2].f.x, cp[2].f.y);
		Draw_F2D(ctxobj, PT_CURVE, cp[3].f.x, cp[3].f.y);
		a1 -= ARC_INC;
		sh_angle_adj(&a1);
		ang -= ARC_INC;
	}

	sh_arc_calc(cen, r, a1, a2, ang, cp, COUNTER_CLOCK);
	if(first_arc) {
	        if (iscurpathempty (ctxobj))
			Draw_F2D(ctxobj, PT_MOVE, cp[0].f.x, cp[0].f.y);
		else
			Draw_F2D(ctxobj, PT_LINE, cp[0].f.x, cp[0].f.y);
	}
	Draw_F2D(ctxobj, PT_CURVE, cp[1].f.x, cp[1].f.y);
	Draw_F2D(ctxobj, PT_CURVE, cp[2].f.x, cp[2].f.y);
	Draw_F2D(ctxobj, PT_CURVE, cp[3].f.x, cp[3].f.y);
	*pT2 = cp[3];
}

/*
 * sh_arc_path.c: arcs
 *
 */
/* REMIND: norm and planept is NOT used in this routine. */
sh_arc_path(ctxobj, cen, r, a1dbl, a2dbl, pT1, pT2)
	CONTEXT	ctxobj;
	POINT	*cen;
	float	r;
	float	a1dbl;
	float	a2dbl;
	POINT	*pT1;
	POINT	*pT2;
{
	float	ang;
	float	a1 = (float) a1dbl;
	float	a2 = (float) a2dbl;
	POINT	cp[4];
	int	first_arc;

	sh_angle_adj(&a1);
	sh_angle_adj(&a2);
	ang = a2 - a1;
	sh_angle_adj(&ang);
	if(ang == 0.0)
		ang = 360.0;

	first_arc = 1;

	while(ang > ARC_INC) {
		sh_arc_calc(cen, r, a1, a1+ARC_INC, ARC_INC, cp, CLOCK_WISE);
		if(first_arc) {
		        if (iscurpathempty (ctxobj))
			    Draw_F2D(ctxobj, PT_MOVE, cp[0].f.x, cp[0].f.y);
			else
			    Draw_F2D(ctxobj, PT_LINE, cp[0].f.x, cp[0].f.y);
			first_arc = 0;
			*pT1 = cp[0];
		}

		Draw_F2D(ctxobj, PT_CURVE, cp[1].f.x, cp[1].f.y);
		Draw_F2D(ctxobj, PT_CURVE, cp[2].f.x, cp[2].f.y);
		Draw_F2D(ctxobj, PT_CURVE, cp[3].f.x, cp[3].f.y);
		a1 += ARC_INC;
		sh_angle_adj(&a1);
		ang -= ARC_INC;
	}

	sh_arc_calc(cen, r, a1, a2, ang, cp, CLOCK_WISE);
	if(first_arc) {
	        if (iscurpathempty (ctxobj))
		    Draw_F2D(ctxobj, PT_MOVE, cp[0].f.x, cp[0].f.y);
		else
		    Draw_F2D(ctxobj, PT_LINE, cp[0].f.x, cp[0].f.y);
	}
	Draw_F2D(ctxobj, PT_CURVE, cp[1].f.x, cp[1].f.y);
	Draw_F2D(ctxobj, PT_CURVE, cp[2].f.x, cp[2].f.y);
	Draw_F2D(ctxobj, PT_CURVE, cp[3].f.x, cp[3].f.y);
	*pT2 = cp[3];
}

/* sh_arcto_path()
 *
 * in:	ctxobj		CONTEXT (not GRAPHICS_CONTEXT)
 *	p0, p1, p2	define angle with rounded corner
 *	r		radius of rounded corner
 *
 * out:	pT1, pT2	Tangent points where edges meet rounded corner
 *	ctxobj		1st edge and arc added to current path
 */
sh_arcto_path(ctxobj, p0, p1, p2, r, pT1, pT2)
	CONTEXT	ctxobj;
	POINT	*p0;
	POINT	*p1;
	POINT	*p2;
	POINT	*pT1;
	POINT	*pT2;
	float	r;
{
	extern POINT *cv_float_point();

	POINT	pp0;
	POINT	pp1;
	POINT	pp2;

	float	dx0, dy0, dx1, dy1;
	float	ang1,ang2,del;
	float	a1,a2;
	float	angle;
	float	len;
	int	dir;
	POINT	center;

	(void)cv_float_point(p0, &pp0, 0.0);
	(void)cv_float_point(p1, &pp1, 0.0);
	(void)cv_float_point(p2, &pp2, 0.0);

	/* 
	 * Check for valid distance between each pair of points
	 */
	dx0 = pp0.f.x - pp1.f.x;
	dy0 = pp0.f.y - pp1.f.y;
	if ( fabs(dx0) + fabs(dy0) < DISTANCE_EPSILON ) {
		/*  1st edge degenerate. Just Return. */
		*pT1 = *p1;
		*pT2 = *p1;
		return;
	}

	dx1 = pp2.f.x - pp1.f.x;
	dy1 = pp2.f.y - pp1.f.y;
	if ( fabs(dx1) + fabs(dy1) < DISTANCE_EPSILON ) {
		/*  2nd edge degenerate. Just line to p1. */
	        Draw_F2D(ctxobj, PT_LINE, pp1.f.x, pp1.f.y);
		*pT1 = *p1;
		*pT2 = *p1;
		return;
	}

	/*
	 * calculate angles for the two lines
	 */
	ang1 = atan2(dy0,dx0)*180.0/M_PI;
	sh_angle_adj(&ang1);

	ang2 = atan2(dy1,dx1)*180.0/M_PI;
	sh_angle_adj(&ang2);

	/*
	 * if the two line segments are nearly colinear,
	 * we have degenerated arc, just draw to the vertex and return.
	 */
	del = ang2 - ang1;
	sh_angle_adj(&del);
	if ( (fabs(del - 180.0) < DEG_EPSILON) || (fabs(del) < DEG_EPSILON)
		|| (fabs(del-360.0) < DEG_EPSILON) ) { 
	        Draw_F2D(ctxobj, PT_LINE, pp1.f.x, pp1.f.y);
		*pT1 = *p1;
		*pT2 = *p1;
		return;
	}

	/*
	 * Find the center of the arc
	 */
	if(del <= 180.0) {
		dir = CLOCK_WISE;
		angle = ang1 + del / 2.0;
	}
	else {
		dir = COUNTER_CLOCK;
		del = 360.0 - del;
		angle = ang1 - del / 2.0;
	}
	sh_angle_adj(&angle);

	len = r / sin((double) ((del/2.0)*M_PI/180.0));
	Point_F2D(&center, len*cos((double)(angle*M_PI/180.0))+pp1.f.x,
	                   len*sin((double)(angle*M_PI/180.0))+pp1.f.y);

	if(dir == CLOCK_WISE) {
		a1 = ang1 - 90.0;
		a2 = ang2 + 90.0;
		Arcn(ctxobj, &center, r, a1, a2, pT1, pT2);
	}
	else {
		a1 = ang1 + 90.0;
		a2 = ang2 - 90.0;
		Arc(ctxobj, &center, r, a1, a2, pT1, pT2);
	}
}


/*
 * sh_arc_calc()
 *
 * in:	p1	center
 *	r	radius
 *	a1	start angle (degrees) (gimme a break!)
 *	a2	end angle   (degrees)
 *	ang	angle delta (degrees)
 *	direction	CLOCK_WISE or COUNTER_CLOCK
 *
 * out:	cp[0-3]		Cubic Bezier points approximating the requested arc.
 */
sh_arc_calc(p1, r, a1, a2, ang, cp, direction)
	POINT	*p1;
	float	r;
	float	a1;
	float	a2;
	float	ang;
	POINT	cp[];
	int	direction;
{
	POINT		center;
	TRANSFORM	rot_mat;
	TRANSFORM	trans_mat;
	float	len;		/* length of derivative at either end of arc */
	float	sin_ang;	/* sin of subtended angle */
	float	cos_ang;	/* cos of subtended angle */

	(void)cv_float_point(p1, &center, 0.0);
	a1 *= (M_PI/180.0);
	a2 *= (M_PI/180.0);
	ang *= (M_PI/180.0);
	ang /= 2.0;

	/*
	 * Scale derivative according to subtended angle.
	 * (For a derivation/explanation of this scale factor,
	 * cf Mortenson, "Geometric Modelling". pp87-8.
	 * Since Mortenson uses Hermite curves, we scale his deriv by
	 * 1/3 to get the Bezier length.)
	 */
	sin_ang = fabs(sin((float)ang));
	cos_ang = fabs(cos((float)ang));
	if(sin_ang < SIN_EPSILON) {
		len = (4.0/3.0) * r * ang;
	}
	else {
		len = (4.0/3.0) * r * (1.0 - cos_ang) / sin_ang;
	}

	/*
	 * Assign initial points for the Bezier curve according to radius
	 * & derivative. (Deriv is always at right angle to radius.)
	 * Then rotate each end to the appropriate angle, and translate
	 * to the requested center.
	 */
	if(direction == CLOCK_WISE) {
		Point_F2D(&cp[0], r, 0);
		Point_F2D(&cp[1], r, len);
		Point_F2D(&cp[2], r, -len);
		Point_F2D(&cp[3], r, 0);
	}
	else {
		Point_F2D(&cp[0], r, 0);
		Point_F2D(&cp[1], r, -len);
		Point_F2D(&cp[2], r, len);
		Point_F2D(&cp[3], r, 0);
	}

	/*
	 * construct the matrix to rotate ang and translate center
	 */
	if((rot_mat = Temp_Transform(TRANS_FLT | TRANS_2D, 0)) == NULL)
		return;
	if((trans_mat = Temp_Transform(TRANS_FLT | TRANS_2D, 0)) == NULL)
		return;

	Translate_Transform(trans_mat, &center);

	/*
	 * rotate a1 and tranlate center
	 */
	Rotate_Transform(rot_mat, a1, TRANS_AXIS_Z);
	Point_Transform(rot_mat, &cp[0]);
	Point_Transform(trans_mat, &cp[0]);

	Point_Transform(rot_mat, &cp[1]);
	Point_Transform(trans_mat, &cp[1]);

	/*
	 * rotate a2 and tranlate center
	 */
	Identity_Transform(rot_mat);
	Rotate_Transform(rot_mat, a2, TRANS_AXIS_Z);

	Point_Transform(rot_mat, &cp[2]);
	Point_Transform(trans_mat, &cp[2]);

	Point_Transform(rot_mat, &cp[3]);
	Point_Transform(trans_mat, &cp[3]);

        /*
         * deallocate space
         */
        Destroy_Transform(rot_mat);
        Destroy_Transform(trans_mat);
}

/*
 * sh_angle_adj()
 */
sh_angle_adj(angle)
	float	*angle;
{
	while(*angle < 0.0)
		*angle += 360.0;

	while(*angle >= 360.0)
		*angle -= 360.0;
}
#endif /* sh_version < 2 */
