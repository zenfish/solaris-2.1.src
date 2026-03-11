#ident "@(#)pathFlat.c	23.5 91/07/07 LIBSHAPES_DI SMI"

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


/****
 *
 *	@@@@    @@@   @@@@@  @   @  @@@@@  @      @@@   @@@@@
 *	@   @  @   @    @    @   @  @      @     @   @    @
 *	@@@@   @@@@@    @    @@@@@  @@@@   @     @@@@@    @
 *	@      @   @    @    @   @  @      @     @   @    @
 *	@      @   @    @    @   @  @      @@@@@ @   @    @
 *
 *	Routines to rewrite a path as a set of vectors
 *
 ****/
#include "di/shapes.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "sh_draw.h"
#include "di/sh_SCR.h"
#include "di/path.h"
#include "di/cmap.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "sh_PAT.h"

#ifndef NEWSHAPE
#define Real fract
#define	PT_LINE_2D PT_LINE_B2D
#else
#define Real float
#define	PT_LINE_2D PT_LINE_F2D
#undef fracti
#define fracti(x) (x)
#undef fractf
#define fractf(x) (x)
#undef vfrmul
#define vfrmul(a,b) ((a)*(b))
#undef frmul
#define frmul(a,b) ((a)*(b))
#undef frdiv
#define frdiv(a,b) ((a)/(b))
#endif /* NEWSHAPE */
#define FR2 ((fract)0x00020000)
struct fpoint {
    Real    x,
            y;
};

struct fpoint2h {
    Real  x,
          y,
          w;
};

#define max(a,b) (a >= b ? a : b)
void sh_flatten3_b2d();
void sh_flatten2_b2h();

#define MAX_SUBDIV_LEVEL 6
#define BUF_SIZE_DEFAULT (1<<MAX_SUBDIV_LEVEL)

/* sh_flatten_path
 *
 * in:	ctx		CONTEXT		Shapes context to receive flattened path
 *	trans		TRANSFORM
 *	srcpath		PATH		Must be terminated by PATH_END
 *
 * out: flattened path in ctx->CTX_PATH
 */

sh_flatten_path(ctx, trans, srcpath)
     CONTEXT	ctx;
     TRANSFORM	trans;
FAST PATH	srcpath;
{
    register	PATH_POINT	*pIn = srcpath->path_data;
		Sgn32 		rational, bad_pts, ix;
    struct	fpoint2h	cbuf[4];/* To assemble curves for flattening */
    		PATH_POINT	*pbuf;		/* Flattened curves */
		PATH_POINT	*newpIn;	/* after gathering a curve */
    register	PATH_POINT 	*pEcho;		/* debug readback */
    struct	fpoint		curpt;
		fract		flatsq = Get_Context(ctx, CTX_FLATNESS);
    		PATH_POINT	utilbuf[BUF_SIZE_DEFAULT];

if ( pIn == NULL ) return;

/* Initialize state for main loop */
    curpt.x = ((POINT_2D *)pIn)->x;
    curpt.y = ((POINT_2D *)pIn)->y;

pIn--;
/*
 * Main loop. Here to end of function.
 */
FOREVER {
    switch ((++pIn)->b.t) {
    case PATH_CURVE:
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *)pIn)->order;
	break;

    case PT_CURVE_F2H:
#ifndef NEWSHAPE
    case PT_CURVE_B2H:
#endif
	rational = 1;
	cbuf[0].x = curpt.x;
	cbuf[0].y = curpt.y;
	cbuf[0].w = fracti(1);	/* w-coord */
	goto got_curve;

    case PT_CURVE_F2D:
#ifndef NEWSHAPE
    case PT_CURVE_B2D:
#endif
	rational = 0;
	cbuf[0].x = curpt.x;
	cbuf[0].y = curpt.y;

    got_curve:
	sh_gathercurve(pIn, &cbuf[1], ctx->ctx_curve_order, &bad_pts, &newpIn);
	if (bad_pts == 0) {
	    pbuf = utilbuf;
	    pEcho = pbuf;		/* debug */
	    if (ctx->ctx_curve_order == 4) { /* Cubic curve */
		if (rational == 0) {
		    curpt.x = cbuf[3].x;
		    curpt.y = cbuf[3].y;
		    sh_flatten3_b2d(flatsq, cbuf[0].x, cbuf[0].y,
				 	    cbuf[1].x, cbuf[1].y,
				 	    cbuf[2].x, cbuf[2].y,
				 	    cbuf[3].x, cbuf[3].y,
				 	    &pbuf, &utilbuf[BUF_SIZE_DEFAULT]);
		} else { /* unimplemented: rational cubics */ }
	    } else {
		if (rational == 0) { /* unimplemented: non-ratnl quadratics */
		} else {	     /* rational quadratic */
		    PATH_POINT *ppt;
		    curpt.x = cbuf[2].x;
		    curpt.y = cbuf[2].y;
		    sh_flatten2_b2h(flatsq, cbuf[0].x, cbuf[0].y, cbuf[0].w,
				 	    cbuf[1].x, cbuf[1].y, cbuf[1].w,
				 	    cbuf[2].x, cbuf[2].y, cbuf[2].w,
				 	    &pbuf, &utilbuf[BUF_SIZE_DEFAULT]);
		}   /* end rational */
	    } /* end quadratic */
	    pIn = newpIn;
	    for (pEcho = utilbuf; pEcho < pbuf; pEcho++)
#ifndef NEWSHAPE
		Draw_B2D(ctx, PT_LINE, pEcho->b.x, pEcho->b.y);
#else
		Draw_F2D(ctx, PT_LINE, pEcho->f.x, pEcho->f.y);
#endif /* NEWSHAPE */
	} /* end no bad pts */
	break;

    case PT_MOVEREL_F2D:
	curpt.x += fractf(pIn->f.x);
	curpt.y += fractf(pIn->f.y);
	Draw_F2D(ctx, PT_MOVEREL, pIn->f.x, pIn->f.y);
	break;

    case PT_LINEREL_F2D:
	curpt.x += fractf(pIn->f.x);
	curpt.y += fractf(pIn->f.y);
	Draw_F2D(ctx, PT_LINEREL, pIn->f.x, pIn->f.y);
	break;

    case PATH_CLOSE:
    case PATH_CLOSE_SUB:
	CloseSubpath(ctx);
	break;

#ifndef NEWSHAPE
    case PT_MOVEREL_B2D:
	curpt.x += pIn->b.x;
	curpt.y += pIn->b.y;
	Draw_B2D(ctx, PT_MOVE, curpt.x, curpt.y);
	break;

    case PT_LINEREL_B2D:
	curpt.x += pIn->b.x;
	curpt.y += pIn->b.y;
	Draw_B2D(ctx, PT_LINE, curpt.x, curpt.y);
	break;
#endif /* NEWSHAPE */

    case PT_MOVE_F2D:
	curpt.x = fractf(pIn->f.x);
	curpt.y = fractf(pIn->f.y);
	Draw_F2D(ctx, PT_MOVE, pIn->f.x, pIn->f.y);
	break;

    case PT_LINE_F2D:
	curpt.x = fractf(pIn->f.x);
	curpt.y = fractf(pIn->f.y);
	Draw_F2D(ctx, PT_LINE, pIn->f.x, pIn->f.y);
	break;

#ifndef NEWSHAPE
    case PT_MOVE_B2D:
	curpt.x = pIn->b.x;
	curpt.y = pIn->b.y;
	Draw_B2D(ctx, PT_MOVE, curpt.x, curpt.y);
	break;

    case PT_LINE_B2D:
	curpt.x = pIn->b.x;
	curpt.y = pIn->b.y;
	Draw_B2D(ctx, PT_LINE, curpt.x, curpt.y);
	break;
#endif /* NEWSHAPE */

    case PATH_END:
	return;

    } /* end switch pIn->b.t */
} /* end of path */

} /* end sh_flatten_path */

/* ---------------------------------------------------
 * Flattening utilities.
 * These are called by the path dashing and widening functions,
 * as well as by the above flattenpath operator.
 */

static Sgn32 subdiv_level = 0;

#ifndef NEWSHAPE
static Sgn32
test_float(flatsq, bx0, by0, bx1, by1, bx2, by2, bx3, by3)
    fract flatsq, bx0, by0, bx1, by1, bx2, by2, bx3, by3;
{
    float fx0, fy0, fx1, fy1, fx2, fy2, fx3, fy3;
    register float e3x, e3y, e1x, e1y, e2x, e2y;
    register float testlen, floatflatsq, dist0, dist1;

    floatflatsq = floatfr(flatsq);

    e3x = floatfr(bx3 - bx0);
    e3y = floatfr(by3 - by0);
    testlen = (e3x*e3x + e3y*e3y) * floatflatsq;

    e1x = floatfr(bx1 - bx0);
    e1y = floatfr(by1 - by0);
    dist0 = e1x * e3y - e1y * e3x;
    if ((dist0 * dist0) <= testlen) {
	e2x = floatfr(bx2 - bx0);
	e2y = floatfr(by2 - by0);
	dist1 = e2x * e3y - e2y * e3x;
	if ( (dist1 * dist1) <= testlen) {
	    return 1;
	}
    }
    return 0;
}
#endif /* NEWSHAPE */

/*
 * sh_flatten3_b2d	Flatten a 2D cubic in fract coords.
 * in:	p0...p3		cubic bezier control polygon
 * 	*pOut		ptr to start of output buffer
 *	*pOutend	ptr to end of output buffer.
 *	flatsq		square of current flatness.
 *
 * out	**pOut++	polygon approximating the curve
 * 	*pOut		ptr to next location in output buffer
 * 			(may become pOut on next curve in path)
 */
void
sh_flatten3_b2d(flatsq, x0, y0, x1, y1, x2, y2, x3, y3, ppOut, pOutend)
    register fract flatsq;
    register Real x0, y0, x1, y1, x2, y2, x3, y3;
    PATH_POINT **ppOut, *pOutend;
{
    register Real e3x, e3y, e2x, e2y, e1x, e1y;
    register Real testlen, dist0, dist1;

    if (pOutend<=(*ppOut))
	return;

    if (subdiv_level > MAX_SUBDIV_LEVEL) {
	Point_2D(*ppOut, x3, y3);
	(*ppOut)->b.t = PT_LINE_2D;
	(*ppOut)++;
	return;
    }
    fract_overflows = 0;
    e3x = x3 - x0;
    e3y = y3 - y0;
#ifndef NEWSHAPE
    testlen = vfrmul( vfrmul(e3x, e3x) + vfrmul(e3y, e3y), flatsq);
#else
    testlen = (e3x*e3x + e3y*e3y) * floatfr(flatsq);
#endif /* NEWSHAPE */

    e2x = x2 - x0;
    e2y = y2 - y0;
    dist0 = vfrmul(e3x,e2y) - vfrmul(e3y,e2x);
    dist0 = vfrmul(dist0,dist0);

    e1x = x1 - x0;
    e1y = y1 - y0;
    dist1 = vfrmul(e3x,e1y) - vfrmul(e3y,e1x);
    dist1 = vfrmul(dist1,dist1);

#ifndef NEWSHAPE
    if (fract_overflows > 0) {
	if (test_float(flatsq, x0, y0, x1, y1, x2, y2, x3, y3)) {
	    Point_B2D(*ppOut, x3, y3);
	    (*ppOut)->b.t = PT_LINE_B2D;
	    (*ppOut)++;
    	    return;
	}
	else goto subdivide_curve;
    }
#endif /* NEWSHAPE */

    if ( abs(dist0) <= testlen ) {
        if ( abs(dist1) <= testlen ) {
	    Point_2D(*ppOut, x3, y3);
	    (*ppOut)->b.t = PT_LINE_2D;
	    (*ppOut)++;
    	    return;
        }
    }

subdivide_curve:
    {
	register Real       nx, ny;
	subdiv_level++;
	/*
	 * sum of shifts rather than shift of sums to cope with possible
	 * overflow
	 */

#ifndef NEWSHAPE
	nx = (x0 >> 3) + 3 * (x1 >> 3) + 3 * (x2 >> 3) + (x3 >> 3);
	ny = (y0 >> 3) + 3 * (y1 >> 3) + 3 * (y2 >> 3) + (y3 >> 3);
	sh_flatten3_b2d(flatsq, x0, y0,
		 (x0 >> 1) + (x1 >> 1), (y0 >> 1) + (y1 >> 1),
		 (x0 >> 2) + (x1 >> 1) + (x2 >> 2),
		 (y0 >> 2) + (y1 >> 1) + (y2 >> 2),
		 nx, ny, ppOut, pOutend);
	sh_flatten3_b2d(flatsq, nx, ny,
		 (x3 >> 2) + (x2 >> 1) + (x1 >> 2),
		 (y3 >> 2) + (y2 >> 1) + (y1 >> 2),
		 (x3 >> 1) + (x2 >> 1), (y3 >> 1) + (y2 >> 1),
		 x3, y3, ppOut, pOutend);
#else
	nx = (x0 + 3 * x1 + 3 * x2 + x3)/8;
	ny = (y0 + 3 * y1 + 3 * y2 + y3)/8;
	sh_flatten3_b2d(flatsq, x0, y0,
		 (x0 + x1) /2, (y0 + y1) /2,
		 x0/4 + x1/2 + x2/4,
		 y0/4 + y1/2 + y2/4,
		 nx, ny, ppOut, pOutend);
	sh_flatten3_b2d(flatsq, nx, ny,
		 x3/4 + x2/2 + x1/4,
		 y3/4 + y2/2 + y1/4,
		 (x3 + x2)/2 , (y3 + y2)/2,
		 x3, y3, ppOut, pOutend);
#endif /* NEWSHAPE */
	subdiv_level--;
    }
} /* end sh_flatten3_b2d */

#ifndef NEWSHAPE
static Sgn32
test2_float2h(flatsq, x0, y0, x1, y1, x2, y2)
    fract flatsq, x0, y0, x1, y1, x2, y2;
{
    float x0f, y0f, x1f, y1f, x2f, y2f;
    float testlen, e0x, e0y, e1x, e1y, e2x, e2y, dist0;

    x0f = floatfr(x0); y0f = floatfr(y0);
    x2f = floatfr(x2); y2f = floatfr(y2);
    x1f = floatfr(x1); y1f = floatfr(y1);
    e2x = x2f -x0f;
    e2y = y2f -y0f;
    testlen = (e2x * e2x + e2y * e2y) * floatfr(flatsq);

    e1x = x1f - x0f;
    e1y = y1f - y0f;
    dist0 = (e2x * e1y) - (e1x * e2y);
    if (dist0 * dist0 > testlen) {
	return(0);
    }
    else {
	return(1);
    }
} /* end test2_float2h */
#endif /* NEWSHAPE */


/*
 * sh_flatten2_b2h		Flatten a 2D rational quadratic in fract coords.
 * in:	p0...p2		rational quadratic bezier control polygon
 * 	*pOut		ptr to start of output buffer
 *	*pOutend	ptr to end of output buffer.
 *	flatsq		square of current flatness.
 * out	**pOut++	polygon approximating the curve
 * 	*pOut		ptr to next location in output buffer
 * 			(may become pOut on next curve in path)
 */
void
sh_flatten2_b2h(flatsq, x0, y0, w0, x1, y1, w1, x2, y2, w2, ppOut, pOutend)
    register Real x0, y0, w0, x1, y1, w1, x2, y2, w2;
    fract flatsq;
    PATH_POINT **ppOut, *pOutend;
{
    register Real e2x, e2y, e1x, e1y;
    register Real testlen, dist0;

    if (pOutend<=(*ppOut))
	return;

    if (subdiv_level > MAX_SUBDIV_LEVEL) {
	Point_2D(*ppOut, x2, y2);
	(*ppOut)->b.t = PT_LINE_2D;
	(*ppOut)++;
	return;
    }
    flatsq = max(flatsq, FR2);

    fract_overflows = 0;
    e2x = x2 - x0;
    e2y = y2 - y0;


#ifndef NEWSHAPE
    testlen = vfrmul( vfrmul(e2x, e2x) + vfrmul(e2y, e2y), flatsq);
#else
    testlen = (e2x*e2x + e2y*e2y) * floatfr(flatsq);
#endif /* NEWSHAPE */

    e1x = x1 - x0;
    e1y = y1 - y0;
    dist0 = vfrmul(e2x,e1y) - vfrmul(e2y,e1x);
    dist0 = vfrmul(dist0,dist0);

#ifndef NEWSHAPE
    if (fract_overflows >0) {
	if (test2_float2h(flatsq, x0, y0, x1, y1, x2, y2)) {
	    Point_B2D(*ppOut, x2, y2);
	    (*ppOut)->b.t = PT_LINE_B2D;
	    (*ppOut)++;
    	    return;
	}
	else goto subdivide_curve;
    }
#endif /* NEWSHAPE */

    if ( abs(dist0) <= testlen ) {
	    Point_2D(*ppOut, x2, y2);
	    (*ppOut)->b.t = PT_LINE_2D;
	    (*ppOut)++;
    	    return;
    }

subdivide_curve:
    {
	Real	wx0, wy0, wx1, wy1, wx2, wy2, wright, wleft;
	register Real       nx, ny, nw;
	subdiv_level++;

	wx0 = frmul(w0, x0); wx1 = frmul(w1, x1); wx2 = frmul(w2, x2);
	wy0 = frmul(w0, y0); wy1 = frmul(w1, y1); wy2 = frmul(w2, y2);
	/*
	 * sum of shifts rather than shift of sums to cope with possible
	 * overflow
	 */
#ifndef NEWSHAPE
	nw = ((w0 + w2)>>2) + (w1 >> 1);
	nx = frdiv( ((wx0 >> 2) + (wx1 >> 1) + (wx2 >> 2)), nw );
	ny = frdiv( ((wy0 >> 2) + (wy1 >> 1) + (wy2 >> 2)), nw );
	wleft = (w0 + w1) >> 1;		/* w won't overflow */
	wright = (w1 + w2) >> 1;
	sh_flatten2_b2h(flatsq, x0, y0, w0,
		frdiv( ((wx1 >> 1) + (wx0 >> 1)), wleft),
		frdiv( ((wy1 >> 1) + (wy0 >> 1)), wleft), wleft,
		nx, ny, nw, ppOut, pOutend);
	sh_flatten2_b2h(flatsq, nx, ny, nw,
		frdiv( ((wx1 >> 1) + (wx2 >> 1)), wright),
		frdiv( ((wy1 >> 1) + (wy2 >> 1)), wright), wright,
		x2, y2, w2, ppOut, pOutend);
#else
	nw = ((w0 + w2)/4 ) + (w1 /2);
	nx = frdiv( (wx0 /4 + wx1 /2 + wx2 /4), nw );
	ny = frdiv( (wy0 /4 + wy1 /2 + wy2 /4), nw );
	wleft = (w0 + w1) /2;		/* w won't overflow */
	wright = (w1 + w2) /2;
	sh_flatten2_b2h(flatsq, x0, y0, w0,
		frdiv( (wx1 + wx0)/2, wleft),
		frdiv( (wy1 + wy0)/2, wleft), wleft,
		nx, ny, nw, ppOut, pOutend);
	sh_flatten2_b2h(flatsq, nx, ny, nw,
		frdiv( (wx1 + wx2 )/2, wright),
		frdiv( (wy1 + wy2 )/2, wright), wright,
		x2, y2, w2, ppOut, pOutend);
#endif /* NEWSHAPE */
	subdiv_level--;
    }
} /* end sh_flatten2_b2h */
