#ident "@(#)flpathWiden.c	1.9 92/07/24 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@   @@@@@  @   @  @   @  @@@   @@@@   @@@@@  @   @
 *	@   @  @   @    @    @   @  @   @   @    @   @  @      @@  @
 *	@@@@   @@@@@    @    @@@@@  @ @ @   @    @   @  @@@@   @ @ @
 *	@      @   @    @    @   @  @ @ @   @    @   @  @      @  @@
 *	@      @   @    @    @   @   @ @   @@@   @@@@   @@@@@  @   @
 *
 *	Turn a path into a wide path
 *
 ****/
#include <stdio.h>
#include <math.h>

#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "sh_draw.h"
#include "di/fb_trans.h"
#include "di/path.h"
#include "di/pt_uns.h"
#include "di/fb_render.h"

#define true 1
#define false 0
#define max(a,b)  ( a >= b ? a: b )
#define hypo(x, y) hypotenuse(x,y) 

typedef struct {
    POINT_2D   up;		/* unit parallel */
    POINT_2D   sp;		/* scaled parallel */
    POINT_2D   uo;		/* unit orthogonal */
    POINT_2D   so;		/* scaled orthogonal */
}           DELTA;

static DELTA firstdel,
            lastdel;

static PATH_POINT firstpoint,
            lastpoint;

#define STP_NULL	0
#define STP_ARC 	-1
#define STP_LINE	1
static int prvstep;
static int curstep;

#define JOI_NULL	0
#define JOI_PATCH	1
#define JOI_DBLPATCH	2
#define JOI_MODIFY	3
static int curjoin;
static int prvjoin;


static Sgn32 lineopen,
            first,
            closecode;

static float currentlinewidth;

static PATH inpath;

static COLOR  *((*dqcol)());	/* depth cueing color computation */

static TRANSFORM trans;

static Sgn32 rop_table[] = {	/* 1: rop indep. of dest data */
    1, 0, 0, 0,			/* 0: rop not indep. of dest data */
    0, 0, 0, 0,
    0, 0, 1, 0,
    1, 0, 0, 1
};

#define	SQRT2_2	0.7071075439453125 

#define OutCurve(ctx, x, y, x1, y1, w) \
    Draw_F2H(ctx, PT_CURVE, x , y, w); \
    Draw_F2H(ctx, PT_CURVE, x1 , y1 , 1.0)

#define OutPoint(ctx, t, x, y) Draw_F2D(ctx, t, x , y)

static void
capButt(ctx, p, d)
    FAST CONTEXT ctx;
    FAST PATH_POINT *p;
    FAST DELTA *d;
{
}

static void
capRound(ctx, p, d)
    FAST CONTEXT ctx;
    FAST PATH_POINT *p;
    FAST DELTA *d;
{
    Curve(ctx, PATH_CURVE_BEZIER, 3);
    OutPoint(ctx, PT_MOVE, p->f.x - d->sp.x, p->f.y - d->sp.y);
    OutCurve(ctx, p->f.x - d->so.x - d->sp.x, p->f.y - d->so.y - d->sp.y,
	     p->f.x - d->so.x, p->f.y - d->so.y, SQRT2_2);
    OutCurve(ctx, p->f.x - d->so.x + d->sp.x, p->f.y - d->so.y + d->sp.y,
	     p->f.x + d->sp.x, p->f.y + d->sp.y, SQRT2_2);
    OutCurve(ctx, p->f.x + d->so.x + d->sp.x, p->f.y + d->so.y + d->sp.y,
	     p->f.x + d->so.x, p->f.y + d->so.y, SQRT2_2);
    OutCurve(ctx, p->f.x + d->so.x - d->sp.x, p->f.y + d->so.y - d->sp.y,
	     p->f.x - d->sp.x, p->f.y - d->sp.y, SQRT2_2);
    if (closecode)
	Close(ctx);
    else
	CloseSubpath(ctx);
}

static void
capSquare(ctx, p, d)
    FAST CONTEXT ctx;
    FAST PATH_POINT *p;
    FAST DELTA *d;
{
    OutPoint(ctx, PT_MOVE, p->f.x - d->so.x - d->sp.x,
	     p->f.y - d->so.y - d->sp.y);
    OutPoint(ctx, PT_LINE, p->f.x - d->so.x + d->sp.x,
	     p->f.y - d->so.y + d->sp.y);
    OutPoint(ctx, PT_LINE, p->f.x + d->so.x + d->sp.x,
	     p->f.y + d->so.y + d->sp.y);
    OutPoint(ctx, PT_LINE, p->f.x + d->so.x - d->sp.x,
	     p->f.y + d->so.y - d->sp.y);
    if (closecode)
	Close(ctx);
    else
	CloseSubpath(ctx);
}

static void (*lineCap[4]) () = {
    capButt, capRound, capSquare, capButt
};


int
sign(arg)
    int arg;
{
    if (arg == 0) return(0);
    else if (arg > 0) return(1);
    else return(-1);
}

#define DET(a, b, c, d) (a * d - b * c)

static void
calc_ip(d1, d2, ip)
    FAST DELTA *d1,
               *d2;
    FAST PATH_POINT *ip;
{
    float       D1 = -d1->up.y * d1->so.x + d1->up.x * d1->so.y;
    float       D2 = -d2->up.y * d2->so.x + d2->up.x * d2->so.y;
    float       denom = DET(d1->up.y, d2->up.y, -d1->up.x, -d2->up.x);

    if (denom == 0)
	ip->f.x = ip->f.y = 0;
    else {
	denom = 1.0/denom;
	ip->f.x = DET(-d1->up.x, -d2->up.x, D1, D2) * denom;
	ip->f.y = DET(D1, D2, d1->up.y, d2->up.y) * denom;
    }
}

/*
 * Normalize delta pair
 * in:	d1, d2		deltas for two consecutive line segments.
 *			Each delta consists of 4 points:
 *			uo	unit orthogonal (ie unit normal)
 *			so	scaled orthogonal (len = linewidth/2)
 *			up	unit parallel
 *			sp	scaled parallel (len = linewidth/2)
 *				note: len(sp) should logically be the
 *				length of the line segment. Some code
 *				will change shen we do that someday.
 *
 * out: nd1, nd2	normalized so that the normals point toward the
 *			convex (outward) side of the join.
 *	benddirection	<0 => left, 0 => colinear, >0 => right.
 *			Note: left and right are arbitrary terms. They
 *			can change with the choice of coordinate system.
 *			This flag is used to signal colinearity.
 */
static void
normalize_delta_pair(d1, d2, nd1, nd2, benddirection)
    FAST DELTA	*d1, *d2, *nd1, *nd2;
    int		*benddirection;
{
    float det, det2, det3;
    nd1->up = d1->up;
    nd1->sp = d1->sp;
    nd2->up = d2->up;
    nd2->sp = d2->sp;
	/* Determinant of unit d1 and scaled d2 = len(d2) x sin(angle)
	 *	= (signed) deviation of d2 from line of d1.
	 */
    det = d1->up.x * d2->sp.y - d1->up.y * d2->sp.x;
    if (abs(det) > 0.5) {		/* if d1, d2 not colinear */
	det2 = d1->up.x * d1->so.y - d1->so.x * d1->up.y;
	if (sign(det) == sign(det2)) {
	    nd1->uo.x = -d1->uo.x;
	    nd1->so.x = -d1->so.x;
	    nd1->uo.y = -d1->uo.y;
	    nd1->so.y = -d1->so.y;
	}
	else {
	    nd1->uo = d1->uo;
	    nd1->so = d1->so;
	}
	det3 = d2->uo.x * d2->sp.y - d2->sp.x * d2->uo.y;
	if (sign(det) == sign(det3)) {
	    nd2->uo = d2->uo;
	    nd2->so = d2->so;
	} else {
	    nd2->uo.x = -d2->uo.x;
	    nd2->so.x = -d2->so.x;
	    nd2->uo.y = -d2->uo.y;
	    nd2->so.y = -d2->so.y;
	}
	*benddirection = 1;
    }
    else {	/* They are parallel. Return something consistent. */
	nd2->uo = nd1->uo = d1->uo;
	nd2->so = nd1->so = d1->so;
	*benddirection = 0;
    }
}


/*
 * do_bevel
 * in:	ctx	shapes ctx
 *	pt	join point of two line segments
 *	d1	normalized delta of the incoming segment
 *	d2	normalized delta of the outgoing segment
 * out: A quad drawn in the ctx
 */
do_bevel(ctx, pt, d1, d2)
    FAST CONTEXT ctx;
    FAST PATH_POINT *pt;
    FAST DELTA *d1,
               *d2;
{
    OutPoint(ctx, PT_MOVE,
	pt->f.x + d1->so.x, pt->f.y + d1->so.y);
    OutPoint(ctx, PT_LINE,
	pt->f.x + d2->so.x, pt->f.y + d2->so.y);
    OutPoint(ctx, PT_LINE,
	pt->f.x + 2.0 * (d2->up.x - d2->uo.x),
	pt->f.y + 2.0 * (d2->up.y - d2->uo.y));
    OutPoint(ctx, PT_LINE,
	pt->f.x - 2.0 * (d1->up.x - d1->uo.x),
	pt->f.y - 2.0 * (d1->up.y - d1->uo.y));
    if (closecode)
        Close(ctx);
    else
        CloseSubpath(ctx);
}

static void
joinBevel(ctx, pt, d1, d2)
    FAST CONTEXT ctx;
    FAST PATH_POINT *pt;
    FAST DELTA *d1,
               *d2;
{
  	DELTA 	nd1, nd2;
    	int	dir;

    curjoin = JOI_PATCH;
    normalize_delta_pair(d1, d2, &nd1, &nd2, &dir);
    if (dir != 0)
	do_bevel(ctx, pt, &nd1, &nd2);

}
/* joinMiter
 * If the last two items in the input path were both lineto's
 * we want to extend their convex corners to the miter point.
 * This means messing ex post facto with the output path. Sigh!
 * Looking at the output path from path_cur, the last two line
 * segments look like this.
 *
 *	-10	moveto
 *	-9	lineto			
 *	-8	lineto			
 *	-7	lineto
 *	-6	closesubpath
 *	-5	moveto			
 *	-4	lineto
 *	-3	lineto
 *	-2	lineto
 *	-1	closesubpath
 *	
 *	
 *	Think minus signs on the numbers in this diagram.
 *	Their physical presence would clutter the diagram.
 *	
 *	                  5      1      2
 *	           7 *    *-------------*
 *	            /  \  |             |
 *	         6 /     \|             | cur
 *	          /       |\            |
 *	         /        |  * 8        |
 *	     10 *         *-/-----------*
 *	          \       4/            3
 *	      prev  \     /
 *	              \  /
 *	                * 9
 *
 * The last gotch is that if the CTM is X11-style, the point
 * order is even-odd reversed so that points 7 & 8 are interchanged,
 * as are 4 & 5 etc. This necessitates the dirty test below.
 */
static void
joinMiter(ctx, pt, d1, d2)
    FAST CONTEXT ctx;
    FAST PATH_POINT *pt;
    FAST DELTA *d1,
               *d2;
{
    DELTA 	nd1, nd2;
    int		dir;
    PATH_POINT  ip;		/* intersection point */

    normalize_delta_pair(d1, d2, &nd1, &nd2, &dir);
    if (dir != 0) {		/* if not colinear */
	calc_ip(&nd1, &nd2, &ip);
	if ( abs(hypo(ip.f.x, ip.f.y)/hypo(d2->so.x, d2->so.y)) >
	   Get_Context(ctx, CTX_MITER_LIMIT)) {
	    curjoin = JOI_PATCH;
	    do_bevel(ctx, pt, &nd1, &nd2);
	}
	else {
		curjoin = JOI_PATCH;
		OutPoint(ctx, PT_MOVE,
		    pt->f.x + nd1.so.x - (nd1.up.x),
		    pt->f.y + nd1.so.y - (nd1.up.y));
		OutPoint(ctx, PT_LINE,
		    pt->f.x + ip.f.x, pt->f.y + ip.f.y);
		OutPoint(ctx, PT_LINE,
		    pt->f.x + nd2.so.x + (nd2.up.x),
		    pt->f.y + nd2.so.y + (nd2.up.y));
		OutPoint(ctx, PT_LINE,
		    pt->f.x - nd2.so.x, pt->f.y - nd2.so.y);

		if (closecode)
        	    Close(ctx);
		else
        	    CloseSubpath(ctx);
/*	    } /* not both lines */
	} /* within miter limit */
    } /* not colinear */
}

patchMiter(ctx, pt, d1, d2)
    FAST CONTEXT ctx;
    FAST PATH_POINT *pt;
    FAST DELTA *d1,
               *d2;
{
    DELTA 	nd1, nd2;
    int		dir;

    PATH_POINT  ip;		/* intersection point */
    curjoin = JOI_DBLPATCH;
    normalize_delta_pair(d1, d2, &nd1, &nd2, &dir);
    if (dir != 0) {		/* if not colinear */
	do_bevel(ctx, pt, &nd1, &nd2);
	calc_ip(&nd1, &nd2, &ip);
	if ( abs(hypo(ip.f.x, ip.f.y)/hypo(d2->so.x, d2->so.y)) <=
	   Get_Context(ctx, CTX_MITER_LIMIT)) {
	    /* generate trianglular patch */
	    OutPoint(ctx, PT_MOVE,
		pt->f.x + nd1.so.x, pt->f.y + nd1.so.y);
	    OutPoint(ctx, PT_LINE,
		pt->f.x + nd2.so.x, pt->f.y + nd2.so.y);
	    OutPoint(ctx, PT_LINE,
		pt->f.x + ip.f.x, pt->f.y + ip.f.y);
	    if (closecode)
	        Close(ctx);
	    else
	        CloseSubpath(ctx);
	} /* within miter limit */
    } /* not colinear */
}

static void
joinRound(ctx, p, d1, d2)
    CONTEXT     ctx;
    PATH_POINT *p;
    DELTA      *d1,
               *d2;
{
    capRound(ctx, p, d2);
}

static void (*lineJoin[3]) () = {
    joinMiter, joinRound, joinBevel
};


#define join(ctx, p, d1, d2) \
	lineJoin[Get_Context(ctx, CTX_LINE_JOIN)](ctx, p, d1, d2)

#ifdef NOTYET			/* work in progress (Patrick) */
#define join(ctx, p, d1, d2) \
	if ((abs((d1)->so.x) != abs((d2)->so.x)) \
	 || (abs((d1)->so.y) != abs((d2)->so.y))) \
	lineJoin[Get_Context(ctx, CTX_LINE_JOIN)](ctx, p, d1, d2)
#endif

static float
adjust_width(width)
float width;
{
    fract new, w = fractf(width);
    if (w > 0 )
    new = frfloor(w) +
    (fractionalpart(w)   ? (fractionalpart(w) > FRHALF) ? fracti(1) : FRHALF: 0);
    else
    new = frfloor(w) + ( fractionalpart(w) ? (fractionalpart(w) >= FRHALF && 
	  fractionalpart(w) < fracti(1)) ? FRHALF : 0 : 0 ) ; 
    return(floatfr(new));
}

/* calcdelta -
 * convention: u_ => user-space, d_ => device-space.
 */
static void
calcdelta(point, lastpoint, delta)
    PATH_POINT *point,
               *lastpoint;
    FAST DELTA *delta;
{
    float	u_halfwidth, u_lendel, u_normscale, d_lennorm, d_lendel;
    POINT_2D	d_del, u_del;
    u_halfwidth = currentlinewidth * 0.5 ;
    d_del.x = point->f.x - lastpoint->f.x;
    d_del.y = point->f.y - lastpoint->f.y;
    d_del.t = delta->so.t = delta->sp.t = PT_FLT2D | PT_REL;

    /* Calculate normal & parallel vectors in user space.
     * |norm| = |parallel| = width/2
     */
    u_del = d_del;
    if (trans)
	InversePoint_Transform(trans, &u_del);
    if ((u_lendel = hypo(u_del.x, u_del.y)) == 0.0)
	u_normscale = 0.0;
    else
	u_normscale = u_halfwidth /u_lendel;

    delta->sp.x = u_del.x * u_normscale;
    delta->sp.y = u_del.y * u_normscale;
    delta->so.x = -delta->sp.y;
    delta->so.y = delta->sp.x;

    /* Warp normal & parallel vectors to device space. */
    if (trans) {
	Point_Transform(trans, &delta->so);		/* so */
	Point_Transform(trans, &delta->sp);		/* sp */
    }

    /* Calculate unit vectors in device */
    d_lennorm = hypo(delta->so.x, delta->so.y);
    delta->uo.x = delta->so.x / d_lennorm;	/* uo */
    delta->uo.y = delta->so.y / d_lennorm;

    d_lendel = hypo(d_del.x, d_del.y);
    if (d_lendel != 0) {
	delta->up.x = d_del.x / d_lendel;		/* up */
	delta->up.y = d_del.y / d_lendel;	
    } else {
	delta->up.x = 0;
	delta->up.y = 1;
    }


/*
* To fix bug id#1040959. The line width for even and odd numbers was same 
* i.e. 2 == 3 and 4 == 5. The problem arose because the delta calculated 
* here is not multiples of 0.5 i.e. 1.5 is 1.49999.....   . If we round off
* the delta right here we won't have to hack elsewhere.
*/

/*
* To fix bug id# 1027407. The line width drawn for same width specified was 
* different depending upon the length of the line. The problem arose because 
* the delta calculated is negative and the above fix would not take care of it. 
*/
    delta->so.x = adjust_width(delta->so.x);
    delta->so.y = adjust_width(delta->so.y);
    delta->sp.x = adjust_width(delta->sp.x);
    delta->sp.y = adjust_width(delta->sp.y);
}


static void
arc(ctx, p1, p2, curvature)
    FAST CONTEXT ctx;
    FAST PATH_POINT *p1,
               *p2;
    float       curvature;
{
    PATH_POINT  ip;
    DELTA       d1, d2,
		nd1, nd2;
    int		dir;
    curstep = STP_ARC;
    calcdelta(p1, &lastpoint, &d1);

    calcdelta(p2, p1, &d2);
    normalize_delta_pair(&d1, &d2, &nd1, &nd2, &dir);
    calc_ip(&nd1, &nd2, &ip);

    Curve(ctx, PATH_CURVE_BEZIER, 3);
    OutPoint(ctx, PT_MOVE, p2->f.x + nd2.so.x, p2->f.y + nd2.so.y);
    OutCurve(ctx, p1->f.x + ip.f.x, p1->f.y + ip.f.y,
	     lastpoint.f.x + nd1.so.x, lastpoint.f.y + nd1.so.y,
	     curvature);
    OutPoint(ctx, PT_LINE, lastpoint.f.x - nd1.so.x, lastpoint.f.y - nd1.so.y);
    OutCurve(ctx, p1->f.x - ip.f.x, p1->f.y - ip.f.y,
	     p2->f.x - nd2.so.x, p2->f.y - nd2.so.y,
	     curvature);
    if (closecode)
	Close(ctx);
    else
	CloseSubpath(ctx);

    if (first) {
	first = false;
	firstdel = d1;
    } else {
	join(ctx, &lastpoint, &lastdel, &d1);
    }

    lastpoint = *p2;
    lastdel = d2;
}


static void
lineto(ctx, p, doubledash)
    FAST CONTEXT ctx;
    FAST PATH_POINT *p;
    int *doubledash;
{
    DELTA       d;

    if (abs(p->f.x - lastpoint.f.x)
      + abs(p->f.y - lastpoint.f.y) < 0.5) {
	lastpoint = *p ;
	return;
    }
    curstep = STP_LINE;
    calcdelta(p, &lastpoint, &d);

    OutPoint(ctx, PT_MOVE, lastpoint.f.x + d.so.x, lastpoint.f.y + d.so.y);
    OutPoint(ctx, PT_LINE, lastpoint.f.x - d.so.x, lastpoint.f.y - d.so.y);
    OutPoint(ctx, PT_LINE, p->f.x - d.so.x, p->f.y - d.so.y);
    OutPoint(ctx, PT_LINE, p->f.x + d.so.x, p->f.y + d.so.y);
    if (closecode)
	Close(ctx);
    else
	CloseSubpath(ctx);

    if (first) {
	first = false;
	firstdel = d;
    }
    else if (!(*doubledash))
	join(ctx, &lastpoint, &lastdel, &d);

    lastpoint = *p;
    lastdel = d;
}

static void
handleopenline(ctx)
    FAST CONTEXT ctx;
{
DELTA	d;

    if (abs(firstpoint.f.x - lastpoint.f.x)
      + abs(firstpoint.f.y - lastpoint.f.y) < 0.01) {
   	d.sp.x = currentlinewidth * 0.5; d.sp.y = 0.0;
    	d.so.x = -d.sp.y; d.so.y = d.sp.x;
    	d.so.t = d.sp.t = PT_FLT2D | PT_REL;

	/* Transform into device space */

	if (trans){
		Point_Transform(trans,&d.so);
		Point_Transform(trans,&d.sp);
	}
    	lineCap[Get_Context(ctx, CTX_LINE_CAP)] (ctx, &lastpoint, &d);
    }

    else {
    lineCap[Get_Context(ctx, CTX_LINE_CAP)] (ctx, &lastpoint, &lastdel);
    lineCap[Get_Context(ctx, CTX_LINE_CAP)] (ctx, &firstpoint, &firstdel);
    }

    lineopen = false;
}

/*****
 *
 * sh_widen_path(ctx, ctm, srcpath)
 * Widen the input path using the attributes of the context.
 * The widened path is stored in the current path of the context.
 * The line width is expressed in user space and is affected by the
 * path construction transform. It is NOT affected by rendering
 * transforms.
 *
 ****/
void
sh_widen_path(ctx, ctm, srcpath)
FAST CONTEXT    ctx;			/* input context */
    TRANSFORM	ctm;			/* transform to apply */
    PATH        srcpath;		/* input path */
{
FAST PATH_POINT *intop;
     PATH_POINT  temppoint;
    POINT	cp[3];			/* accumulated curve control points */
    int		cpi = 0;		/* control point array index */
    int		degree = ctx->ctx_curve_order - 1;
    int		doubledash = 0;

    currentlinewidth = Get_Context(ctx, CTX_LINE_SIZE);
    closecode = rop_table[Get_Context(ctx, CTX_ROP)];
    if (closecode) FB_area_style |= CTX_FILL_EVENODD;
    else FB_area_style &= ~CTX_FILL_EVENODD;
    Clear_Path(ctx->CTX_PATH, PATH_INIT); /* OOM OK - Assume data present */
    intop = Get_Path(srcpath, path_start);
    curstep = prvstep = STP_NULL;
    curjoin = prvjoin = JOI_NULL;
/*
 * If the transformation used on the line size is an identity matrix
 * or a translation-only matrix, disable transformations. Line size
 * is in raster coordinate units.
 */
    if ((trans = ctm) &&
        ((ctm->TRANS_TYPE & TRANS_IDENTITY) ||	/* identity or translate? */
	 (ctm->TRANS_TYPE == TRANS_SCALE)))
	trans = NULL;				/* device space line size */
    lineopen = false;				/* no line open */
/*
 * If depth cueing is enabled, set up a pointer to a function which
 * will compute the vector color based on the depth and put it in
 * the path. There are different functions for indexed and direct
 * color models.
 */
    dqcol = NULL;				/* no depth cueing */

    FOREVER {
	temppoint = *intop++;
	prvstep = curstep;
	prvjoin = curjoin;
	switch (temppoint.f.t) {
	case PT_MOVEREL_F2D:
	    temppoint.f.x += lastpoint.f.x;
	    temppoint.f.y += lastpoint.f.y;
	    /* FALLSTHROUGH */
	case PT_MOVE_F2D:
    move:  if (lineopen)
		handleopenline(ctx);
	    first = true;
	    firstpoint = lastpoint = temppoint;
	    curjoin = JOI_NULL;
	    curstep = STP_NULL;
	    break;

	case PT_LINEREL_F2D:
	    temppoint.f.x += lastpoint.f.x;
	    temppoint.f.y += lastpoint.f.y;
	    lineto(ctx, &temppoint, &doubledash);
		lineopen = true;
	    break;

	case PT_LINE_F2D:
	    lineto(ctx, &temppoint, &doubledash);
		lineopen = true;
	    break;
/*
 * Curves
 * Control points for the curve are put into an array. When we
 * have accumulated (order - 1) control points, we can render the curve.
 * Order 3 curves (conic) are rendered by "arc", order 4 curves (cubic)
 * are flattened and rendered as line segments.
 *
 * POINT cp[4]	array of accumulated control points (fract)
 * cpi		index into cp, offset of last control point added
 * degree	degree of curve (order - 1)
 */
	case PT_CURVE_F2H:
	    cp[cpi].f.w = intop++->f.x;
	    /* FALLSTHROUGH */
	case PT_CURVE_F2D:
    curve:
	    Point_2D(&cp[cpi], temppoint.f.x, temppoint.f.y);
	     if (++cpi < degree)
		break;		/* complete curve? */
	    cpi = 0;		/* render it & start over */
	    switch (degree) {
	    case 2:		/* conic */
		arc(ctx, &cp[0], &cp[1], cp[0].f.w);
		break;
	    case 3:		/* cubic */
		{
		    fract	flatsq ; 
		    PATH_POINT  pbuf[64];
		    PATH_POINT *p,
		               *ppt = pbuf;

	            flatsq = Get_Context(ctx,CTX_FLATNESS) ; 	
		    if( currentlinewidth >= 50 )
		      flatsq = fracti(5) ; 
		    else
		      flatsq = max(flatsq,fracti(2) ) ; 
		    sh_flatten3_b2d(flatsq,
				    lastpoint.f.x, lastpoint.f.y,
				    cp[0].f.x, cp[0].f.y,
				    cp[1].f.x, cp[1].f.y,
				    cp[2].f.x, cp[2].f.y,
				    &ppt, &pbuf[64]);
		    lineto(ctx, pbuf, &doubledash);
		    prvstep = curstep; /* won't change in loop */
		    for (p = pbuf+1; p < ppt; p++) {
			prvjoin = curjoin;
			lineto(ctx, p, &doubledash);
		    }
		    break;
		}
	    }
	    lineopen = true;
	    break;

	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	    if (!first) {
		lineto(ctx, &firstpoint, &doubledash);
		    join(ctx, &firstpoint, &lastdel, &firstdel);
		    first = true;
		lineopen = false;
	    } /* !first */
	    /* make sure the close gets in there */
	    if (temppoint.f.t == PATH_CLOSE)
		Close(ctx);
	    break;

	case PATH_CURVE:
	    degree = ((PATH_ITEM_CURVE *) & temppoint)->order - 1;
	    break;

	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	    Draw(ctx, &temppoint);
	    break;

	case PATH_END:
	    if (lineopen)
		handleopenline(ctx);
	    Draw_F2D(ctx, PT_MOVE, lastpoint.f.x, lastpoint.f.y);
	    return;

	    UNSUPPORTED_POINTS
	default:
	    printf("sh_widen_path: unknown path item: %d\n", temppoint.f.t);
	    break;
	}
    }
}
#endif	/* NEWSHAPE */
