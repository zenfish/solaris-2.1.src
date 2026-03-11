#ident "@(#)pathDash.c	23.15 92/10/09 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@   @@@@@  @   @  @@@@    @@@    @@@   @   @
 *	@   @  @   @    @    @   @  @   @  @   @  @      @   @
 *	@@@@   @@@@@    @    @@@@@  @   @  @@@@@   @@@   @@@@@
 *	@      @   @    @    @   @  @   @  @   @      @  @   @
 *	@      @   @    @    @   @  @@@@   @   @   @@@   @   @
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
#define hypo(x, y) frhypotenuse(x,y)
#define ONEHALF FRHALF
#define TINY	(fract) 655 	/* 0.01 */
#else
#include <math.h>
#define Real float
#define hypo(x, y) sqrt((x)*(x) + (y)*(y))
#define ONEHALF 0.5
#define TINY	0.01
#undef fractf
#define fractf(x) (x)
#undef Draw_B2D
#define Draw_B2D Draw_F2D
#undef vfrdiv
#define vfrdiv(a, b) ((a) / (b))
#undef frdiv
#define frdiv(a, b) ((a) / (b))
#undef frmul
#define frmul(a, b) (a*b)
#endif

struct fpoint {
    Real    x,
            y;
};

struct fpoint2h {
    Real x,
         y,
         w;
};

extern void sh_flatten3_b2d();
extern void sh_flatten2_b2h();
extern PATH sh_path_temp;
#define BUF_SIZE_INIT 250
static Sgn32 dashpath_level = 0;

/****
 *
 * sh_dash_path(ctx, trans, srcpath)
 * Dash a path using the attributes of the given context.
 * The dashed path is put into the current path of the context.
 *
 ****/
#ifndef NEWSHAPE
sh_dash_path(ctx, trans, srcpath)
    CONTEXT	ctx;
    TRANSFORM	trans;
FAST PATH	srcpath;
{
FAST PATH	dstpath = ctx->CTX_PATH;
    Sgn8	restore_ctx = 1;
    Sgn32	offi=0;
    Sgn32	dashon=1;
    PATTERN	patobj = Get_Context(ctx, CTX_LINE_PATTERN);
    fract   	patoffset;
    PATH_POINT	*dash_top;
    PATH_POINT	*dash_ptr;
    PATH_POINT	*dash_end;
    fract	*frpattern, scaledpattern[100];
    float	ctm[4][4];
    Sgn32	scale_dash = 0;
    Sgn32	ix;

    patoffset = fractf(Get_Pat(patobj, PAT_OFFSET));
    frpattern = Get_Pat(patobj, PAT_DATA);
/*
 * Decide what scaling, if any, we need to do in the course of dashing.
 */
    if (trans)
       {
	Read_Transform(trans, ctm, TRANS_FLT);
	if (Get_Transform(trans, TRANS_TYPE) & TRANS_ROTATE)
	    scale_dash = 1;			/* Assume the worst. */
	else if (fabs(ctm[0][0]) != fabs(ctm[1][1]))/* Non-uniform scaling.*/
	    scale_dash = 1;			/* Calculate per edge. */
	else if (fabs(ctm[0][0]) != 1.0)
	   {			/* Uniform scaling. Scale pattern array. */
	    for (ix=0; ((frpattern[ix] > 0) && (ix < 100)); ix++)
		scaledpattern[ix] = frpattern[ix] * ctm[0][0];
	    scaledpattern[ix] = fracti(-1);
	    frpattern = scaledpattern;
	   }
       }
    Clear_Path(dstpath, PATH_INIT);	/* OOM OK - Assume data present */
    sh_frdashpath(ctx, trans, Get_Path(srcpath, path_start),
		frpattern, &patoffset, &offi, &dashon, scale_dash);
}
#else
sh_dash_path(ctx, trans, srcpath)
    CONTEXT	ctx;
    TRANSFORM	trans;
FAST PATH	srcpath;
{
    Sgn32	offi=0;
    Sgn32	dashon=1;
    PATTERN	patobj = Get_Context(ctx, CTX_LINE_PATTERN);
    float   	patoffset;
    fract	*frpattern;
    float	scaledpattern[100];
    MTX_FLT	*ctm;
    Sgn32	scale_dash=0;
    Sgn32	ix;

    patoffset = Get_Pat(patobj, PAT_OFFSET);
    frpattern = Get_Pat(patobj, PAT_DATA);
/*
 * Decide what scaling, if any, we need to do in the course of dashing.
 */
    if (trans)
       {
	ctm = Get_Transform(trans, trans_data);
	if ( (*ctm)[0][1] != 0.0 || (*ctm)[1][0] != 0.0 ||
	     (fabs((*ctm)[0][0]) != fabs((*ctm)[1][1]))) {
	    scale_dash = 1;		    /* Non-uniform scaling.*/
	    for (ix=0; ((frpattern[ix] > 0) && (ix < 100)); ix++)
		scaledpattern[ix] = floatfr(frpattern[ix]);
	} else if (fabs((*ctm)[0][0]) != 1.0) {
				/* Uniform scaling. Scale pattern array. */
	    for (ix=0; ((frpattern[ix] > 0) && (ix < 100)); ix++)
		scaledpattern[ix] = floatfr(frpattern[ix]) * (*ctm)[0][0];
       } else {
	    for (ix=0; ((frpattern[ix] > 0) && (ix < 100)); ix++)
		scaledpattern[ix] = floatfr(frpattern[ix]);
       }
      }
    scaledpattern[ix] = -1;
    Clear_Path(ctx->CTX_PATH, PATH_INIT);	/* OOM OK - Assume data present */
    sh_frdashpath(ctx, trans, Get_Path(srcpath, path_start),
		scaledpattern, &patoffset, &offi, &dashon, scale_dash);
}
#endif /* NEWSHAPE */

#ifdef DEBUG
/* namecode
 * Generate a case in the main switch statement of decode_ptname
 */
#define namecode(code) \
    case code: \
	*name = "code"; \
	break; \

/* decode_ptname
 * in:	pPt		ptr to PATH_POINT
 * out: name		string
 */

static void
decode_ptname(name, ppt)
    Sgn8 **name;
    register PATH_POINT	*ppt;
{
    switch (ppt->b.t) {
	namecode(PT_CURVE_B2D);
	namecode(PT_CURVE_B2H);
	namecode(PATH_CURVE);
	namecode(PT_MOVE_B2D);
	namecode(PT_MOVEREL_B2D);
	namecode(PT_LINE_B2D);
	namecode(PT_LINEREL_B2D);
	namecode(PATH_END);
	namecode(PT_W);
	namecode(PT_MOVE_F2D);
	namecode(PT_LINE_F2D);
	namecode(PT_MOVEREL_F2D);
	namecode(PT_LINEREL_F2D);
	namecode(PATH_CLOSE);
	namecode(PATH_CLOSE_SUB);
    default:
	*name = "PT_109";
    };
}

void
sh_print_pathpoint(msg, ppt)
    Sgn8 *msg;
    PATH_POINT *ppt;
{
    Sgn8 *ptname;
    printf("%s", msg);
    decode_ptname(&ptname, ppt);

#ifndef NEWSHAPE
    printf(" %s, %g, %g\n", ptname, floatfr(ppt->b.x), floatfr(ppt->b.y));
#else
    printf(" %s, %g, %g\n", ptname, ppt->f.x, ppt->f.y);
#endif
}

#endif /* DEBUG */

sh_gathercurve(pIn, pOut, order, pErr, newpIn)
    register PATH_POINT *pIn, **newpIn;
    register struct fpoint2h *pOut;
    Sgn32 order;
    Sgn32 *pErr;
{
    Sgn32 ix;

    /* Note: order = degree+1 */
    for (ix=1; ix < order; ix++) {
	switch (pIn->b.t) {

#ifndef NEWSHAPE
	case PT_CURVE_B2D:
	    pOut->x = pIn->b.x;
	    pOut->y = pIn->b.y;
	    pOut->w = fracti(1);
	    break;

	case PT_CURVE_B2H:
	    pOut->x = pIn->b.x;
	    pOut->y = pIn->b.y;
	    pOut->w = (++pIn)->b.x;
	    break;
#endif /* NEWSHAPE */

	case PT_CURVE_F2D:
	    pOut->x = fractf(pIn->f.x);
	    pOut->y = fractf(pIn->f.y);
	    pOut->w = fractf(1.0);
	    break;

	case PT_CURVE_F2H:
	    pOut->x = fractf(pIn->f.x);
	    pOut->y = fractf(pIn->f.y);
	    pOut->w = fractf((++pIn)->f.x);
	    break;


	default:
	    *pErr = 1;
	    *newpIn = pIn-1;
	    return;
	} /* end switch */
	pIn++;
	pOut++;
    } /* end loop */
    *newpIn = pIn-1;
    *pErr = 0;
} /* end sh_gathercurve */

#define real_close(a,b) ((abs(a-b)) < TINY)

/* sh_frdashpath
 *
 * in:	ctx		CONTEXT		Shapes context. For curve_{order,form}
 * 	*in_top		PATH_POINT	ptr to an array of PATH_POINTS.
 *					MUST be terminated by pIn->b.t == PATH_END
 *	pattern 	fract[]		Array of fracts, terminated by zero.
 *
 *	These three are used on recursive calls to ourself.
 *	*pOffset	fract		initial offset into pattern.
 *	*pOffi		int		initial index into pattern array.
 *	*pOn		int		initial dash parity. 1=>on, 0=>off.
 *					it for curve order/form.
 *	scale_dash	boolean		Non-uniform scaling in effect.

 * out: ctx		Current path is dashed version of source path.
 *			The new path contains moves and lines
 *			to represent the original path,
 *			rendered in the specified pattern.
 *
 *	These three are used on recursive calls to ourself.
 *	*pOffset	fract		Offset on return.
 *	*pOffi		int		Index into pattern array on return.
 *	*pOn		int		Dash parity on return.
 *
 * loc:	startofdash	struct fpoint	start x,y of cur dash
 *	endofdash	struct fpoint	end x,y of same
 *	offset		fract		current distance into dash (user coords)
 *	offi		int		index into pattern array
 *	endofedge	struct fpoint	end x,y of cur edge
 */
#define max(a,b) ( (a>=b) ? a : b )
#define BUF_SIZE_DEFAULT 100
static PATH_POINT utilbuf[BUF_SIZE_DEFAULT];

sh_frdashpath(ctx, trans, in_top, pattern, pOffset, pOffi, pOn, scale_dash)
    		CONTEXT		ctx;
		TRANSFORM	trans;
    		PATH_POINT 	*in_top;
    register	Real		*pattern;
		Real		*pOffset;
		Sgn32		*pOn, *pOffi;
		Sgn32		scale_dash;
{
    register	PATH_POINT	*pIn = in_top;
    struct	fpoint		startofdash;	/* start of cur dash (devcoords) */
    struct	fpoint		endofdash;	/* end of cur dash (devcoords) */
    struct	fpoint		endofedge;	/* end of cur edge (devcoords) */
    struct	fpoint		subpathstart;
    		Real		offset = *pOffset;    /* user coords */
    		Sgn32		offi = *pOffi;
    		Sgn32		on = *pOn;
    struct	fpoint2h	cbuf[4];   	/* Assemble curve ctl pts */
		PATH_POINT	*pbuf;		/* Flattened curves */
		PATH_POINT	*newpIn;	/* after gathering a curve */
		Sgn32 		rational, bad_pts, ix;
		PATH_POINT 	*pEcho;		      /* debug readback */
    		Real		xdashlen, ydashlen;   /* dash len (dev coords) */
		Real 		dashlen;
    		Real		xdashuser, ydashuser; /* dash len (user coords) */
		Real		dashscale;	      /* dashlen/dashuser */
                POINT_2D        usredgevec;           /* edge vector user coords */
                Real            usredgelen;
    struct      fpoint          devedgevec;           /* ditto device coords */
                Real            devedgelen;
    struct	fpoint		curPos;		/* current position */
		fract		flatsq = Get_Context(ctx, CTX_FLATNESS);
		COLOR		*fgcolor = Get_Context(ctx, CTX_COLOR);
		COLOR		*bgcolor = Get_Context(ctx, CTX_BACK_COLOR);
		int		doubledash = 0;
		int		tmpi=0;

if ( !pIn ) return;
dashpath_level++;

if (Get_Context(ctx, CTX_LINE_STYLE) == CTX_LINE_DOUBLE_DASHED)
    doubledash = 1;


/* Initialize state for main loop */
#ifndef NEWSHAPE
    startofdash.x = pIn->b.x;
    startofdash.y = pIn->b.y;
#else
    startofdash.x = pIn->f.x;
    startofdash.y = pIn->f.y;
#endif /* NEWSHAPE */

/* Deal with negative offset by tranforming it to a positive offset */
    if (offset < 0 ){
       while (pattern[tmpi] > 0)  
	    offset += pattern[tmpi++];
	    }
	    
    while (offset > pattern[offi]) {
	offset -= pattern[offi];
	on = 1 - on;
	if (pattern[++offi] < 0)
	    offi = 0;
    }

pIn--;
/*
 * Main loop. Here to end of function.
 */
FOREVER {
    pIn++;
    switch ((pIn)->b.t) {
    case PATH_CURVE:
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *)pIn)->order;
	break;

    case PT_CURVE_F2H:
    case PT_CURVE_B2H:
	rational = 1;
	goto got_curve;

    case PT_CURVE_F2D:
    case PT_CURVE_B2D:
	rational = 0;

    got_curve:
	cbuf[0].x = curPos.x;
	cbuf[0].y = curPos.y;
	cbuf[0].w = fractf(1);
	sh_gathercurve(pIn, &cbuf[1], ctx->ctx_curve_order, &bad_pts, &newpIn);
	if (bad_pts == 0) {
	    pbuf = utilbuf;
	    Point_2D(pbuf, cbuf[0].x, cbuf[0].y);
	    pbuf++;
	    if (ctx->ctx_curve_order == 4) { /* Cubic curve */
		if (rational == 0) {
		    curPos.x = startofdash.x = cbuf[3].x;/* Where to resume on ...*/
		    curPos.y = startofdash.y = cbuf[3].y;/* return from self (below) */
		    sh_flatten3_b2d(flatsq, cbuf[0].x, cbuf[0].y,
				    	    cbuf[1].x, cbuf[1].y,
				    	    cbuf[2].x, cbuf[2].y,
				    	    cbuf[3].x, cbuf[3].y,
				    	    &pbuf, &utilbuf[BUF_SIZE_DEFAULT]);
		} else {
		    /* unimplemented: rational cubics */
		}
	    } else {
		if (rational == 0) {
		    /* unimplemented: non-ratnl quadratics */
		} else {
		    /* rational quadratic */
		    PATH_POINT *ppt;
		    curPos.x = startofdash.x = cbuf[2].x;/* Where to resume on ...*/
		    curPos.y = startofdash.y = cbuf[2].y;/* return from self (below) */
		    sh_flatten2_b2h(flatsq, cbuf[0].x, cbuf[0].y, cbuf[0].w,
				    	    cbuf[1].x, cbuf[1].y, cbuf[1].w,
				    	    cbuf[2].x, cbuf[2].y, cbuf[2].w,
				    	    &pbuf, &utilbuf[BUF_SIZE_DEFAULT]);
		}   /* end rational */
	    } /* end quadratic */
	    pbuf->b.t = PATH_END;
	    sh_frdashpath(ctx, trans, utilbuf, pattern, &offset, &offi, &on,
				scale_dash);
	    pIn = newpIn;
	} /* end no bad pts */
	break;

    case PT_MOVE_F2D:
        subpathstart.x = startofdash.x = fractf(pIn->f.x);
	subpathstart.y = startofdash.y = fractf(pIn->f.y);
	Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
	curPos = startofdash;
	break;

    case PT_LINE_F2D:
	endofedge.x = fractf(pIn->f.x);
	endofedge.y = fractf(pIn->f.y);
	goto lineb2d;

    case PT_MOVEREL_F2D:
        subpathstart.x = startofdash.x = fractf(pIn->f.x) + startofdash.x;
	subpathstart.y = startofdash.y = fractf(pIn->f.y) + startofdash.y;
	Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
	curPos = startofdash;
	break;

    case PT_LINEREL_F2D:
	endofedge.x = fractf(pIn->f.x) + startofdash.x;
	endofedge.y = fractf(pIn->f.y) + startofdash.y;
	goto lineb2d;

    case PATH_CLOSE:
    case PATH_CLOSE_SUB:
	endofedge = subpathstart;
	goto lineb2d;
	break;

#ifndef NEWSHAPE
    case PT_MOVEREL_B2D:
        subpathstart.x = startofdash.x = pIn->b.x + startofdash.x;
	subpathstart.y = startofdash.y = pIn->b.y + startofdash.y;
	Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
	curPos = startofdash;
	break;

    case PT_MOVE_B2D:
        subpathstart.x = startofdash.x = pIn->b.x;
	subpathstart.y = startofdash.y = pIn->b.y;
	Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
	curPos = startofdash;
	break;

    case PT_LINEREL_B2D:
	endofedge.x = pIn->b.x + startofdash.x;
	endofedge.y = pIn->b.y + startofdash.y;
	goto lineb2d;


   case PT_LINE_B2D:
	endofedge.x = pIn->b.x;
	endofedge.y = pIn->b.y;
#endif /* NEWSHAPE */

    lineb2d:
	if ( (real_close(startofdash.x, endofedge.x))
	  && (real_close(startofdash.y, endofedge.y)) 
	  && !( (startofdash.x == endofedge.x)
	  && (startofdash.y ==  endofedge.y) )) {
            Draw_B2D(ctx, PT_LINE, endofedge.x, endofedge.y);
            curPos =  startofdash = endofedge;
	    break;
	    }
	/* Get x/y scale for this edge.
	 * Invert edge back to model coords.
	 * Calculate scale.
	 */
	if (scale_dash) {
    	    devedgevec.x = endofedge.x - startofdash.x; /* edge vector dev coord */
	    devedgevec.y = endofedge.y - startofdash.y; 
#ifndef NEWSHAPE
	    usredgevec.t = PT_LINEREL_B2D;	        /* edge vector usr coord */
#else
	    usredgevec.t = PT_LINEREL_F2D;	        /* edge vector usr coord */
#endif
	    usredgevec.x = devedgevec.x;
	    usredgevec.y = devedgevec.y;
	    if (trans) InversePoint_Transform(trans, &usredgevec);
	    devedgelen = hypo(devedgevec.x, devedgevec.y);
	    usredgelen = hypo(usredgevec.x, usredgevec.y);
	    fract_overflows = 0;
	    dashscale = vfrdiv(devedgelen, usredgelen);
	    if (fract_overflows > 0)
		break;
	}

	if ( real_close(startofdash.x, endofedge.x) ) {
	    /*
	     * vertical edge
	     */
	    if (startofdash.y <= endofedge.y) {	/* y-increasing */
	        while (startofdash.y < endofedge.y) { /* Still on same edge */
		    ydashuser = pattern[offi] -offset;
 		    ydashlen = scale_dash ? frmul(ydashuser, dashscale) : ydashuser;
		    if (startofdash.y + ydashlen >= endofedge.y) {
		        /* line to end of edge */
		        endofdash.x = endofedge.x;
		        endofdash.y = endofedge.y;
		        ydashlen = endofdash.y - startofdash.y;
		        ydashuser = scale_dash ? frdiv(ydashlen, dashscale)
					       : ydashlen;
		    } else {
		        /* line to end of dash */
		        endofdash.x = startofdash.x;
		        endofdash.y = startofdash.y + ydashlen;
		    }

		    if (on) {
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			if (doubledash != 0)
			    Color(ctx, fgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end on */
		    else if (doubledash) { /* dash in bg color */
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			Color(ctx, bgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end bg dash */

		    startofdash = endofdash;
		    if ( (offset += ydashuser) >= pattern[offi]) {
		        /* end of this dash */
		        offset -= pattern[offi];
		        if (pattern[++offi] < 0)
			    offi = 0;
		        on = 1 - on;
		    } else
		        break;	/* dash goes around corner. Go get new edge. */
		} /* end same edge */
	    } /* end y-increasing */

	    else { /* vertical edge, y-decreasing */
		while (startofdash.y > endofedge.y) { /* Still on same edge */
 		    ydashuser = pattern[offi] - offset;
 		    ydashlen = scale_dash ? frmul(ydashuser, dashscale) : ydashuser;
		    if (startofdash.y - ydashlen <= endofedge.y) {
		        /* line to end of edge */
		        endofdash.x = endofedge.x;
		        endofdash.y = endofedge.y;
		        ydashlen = startofdash.y - endofdash.y;
		        ydashuser = scale_dash ? frdiv(ydashlen, dashscale)
					       : ydashlen;
		    } else {
		        /* line to end of dash */
		        endofdash.x = startofdash.x;
		        endofdash.y = startofdash.y - ydashlen;
		    }
		    if (on) {
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			if (doubledash != 0)
			    Color(ctx, fgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end on */
		    else if (doubledash) { /* dash in bg color */
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			Color(ctx, bgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end bg dash */

		    startofdash = endofdash;
		    if ( (offset += ydashuser) >= pattern[offi]) {
		        /* end of this dash */
		        offset -= pattern[offi];
 		        if (pattern[++offi] < 0)
			    offi = 0;
		        on = 1 - on;
		    } else
		         break;	/* dash goes around corner. Go get new edge. */
	        } /* end same edge */
	    } /* end y-decreasing */
        } /* end vertical edge */


    else if ( real_close(startofdash.y, endofedge.y) ) {
	    /*
	     * horizontal edge
	     */
	    if (startofdash.x <= endofedge.x) {	/* x-increasing */
	        while (startofdash.x < endofedge.x) { /* while still on same edge */
 		    xdashuser = pattern[offi] - offset;
		    xdashlen = scale_dash ? frmul(xdashuser, dashscale) : xdashuser;
		    if (startofdash.x + xdashlen >= endofedge.x) {
		        /* line to end of edge */
		        endofdash.x = endofedge.x;
		        endofdash.y = endofedge.y;
		        xdashlen = endofdash.x - startofdash.x;
			xdashuser = scale_dash ? frdiv(xdashlen, dashscale)
					       : xdashlen;
		    } else {
		        /* line to end of dash */
		        endofdash.x = startofdash.x + xdashlen;
		        endofdash.y = startofdash.y;
		    }
		    if (on) {
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			if (doubledash != 0)
			    Color(ctx, fgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end on */
		    else if (doubledash) { /* dash in bg color */
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			Color(ctx, bgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end bg dash */

		    startofdash = endofdash;
		    if ( (offset += xdashuser) >= pattern[offi]) {
		        /* end of this dash */
		        offset -= pattern[offi];
		        if (pattern[++offi] < 0)
			    offi = 0;
		        on = 1 - on;
		    } else
		        break;	/* dash goes around corner. Go get new edge. */
		} /* end same edge */
	    } /* end x-increasing */

	    else { /* horizontal edge, x-decreasing */
		while (startofdash.x > endofedge.x) { /* while still on same edge */
 		    xdashuser = pattern[offi] - offset;
		    xdashlen = scale_dash ? frmul(xdashuser, dashscale) : xdashuser;
		    if (startofdash.x - xdashlen <= endofedge.x) {
		        /* line to end of edge */
		        endofdash.x = endofedge.x;
		        endofdash.y = endofedge.y;
		        xdashlen = startofdash.x - endofdash.x;
			xdashuser = scale_dash ? frdiv(xdashlen, dashscale)
					       : xdashlen;
		    } else {
		        /* line to end of dash */
		        endofdash.x = startofdash.x - xdashlen;
		        endofdash.y = startofdash.y;
		    }
		    if (on) {
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			if (doubledash != 0)
			    Color(ctx, fgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end on */
		    else if (doubledash) { /* dash in bg color */
		        if ((curPos.x != startofdash.x)
			 || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		        else
			if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
			Color(ctx, bgcolor);
			Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
			curPos = endofdash;
		    } /* end bg dash */

		    startofdash = endofdash;
		    if ( (offset += xdashuser) >= pattern[offi]) {
		        /* end of this dash */
		        offset -= pattern[offi];
 		        if (pattern[++offi] < 0)
			    offi = 0;
		        on = 1 - on;
		    } else
		        break;	/* dash goes around corner. Go get new edge. */
	        } /* end same edge */
	    } /* end x-decreasing */
        } /* end horizontal edge */

	else {
	    /*
	     * general case: neither vert nor horizontal.
	     */
	    register struct fpoint unitVec;/* unit vector, direction of edge */
	    register Real hypot = hypo(endofedge.x - startofdash.x,
						 endofedge.y - startofdash.y);
	    unitVec.x = frdiv(endofedge.x - startofdash.x, hypot);
	    unitVec.y = frdiv(endofedge.y - startofdash.y, hypot);

	    /* x-increasing */
	if (startofdash.x <= endofedge.x) {
	    while (startofdash.x < endofedge.x) { /* while still on same edge */
		register Real dashuser = pattern[offi] - offset;
		dashlen = scale_dash ? frmul(dashuser, dashscale) : dashuser;
		xdashlen = frmul(dashlen, unitVec.x);
		ydashlen = frmul(dashlen, unitVec.y);
		if (startofdash.x + xdashlen >= endofedge.x) {
		    /* line to end of edge */
		    endofdash.x = endofedge.x;
		    endofdash.y = endofedge.y;
		    dashlen = frdiv(endofdash.x - startofdash.x, unitVec.x);
		    dashuser = scale_dash ? frdiv(dashlen, dashscale) : dashlen;
		} else {
		    /* line to end of dash */
		    endofdash.x = startofdash.x + xdashlen;
		    endofdash.y = startofdash.y + ydashlen;
		}
		if (on) {
		    if ((curPos.x != startofdash.x)
		     || (curPos.y != startofdash.y))  /* We've moved. */
			Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    else
		    if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    if (doubledash != 0)
			Color(ctx, fgcolor);
		    Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
		    curPos = endofdash;
		} /* end on */
		else if (doubledash) { /* dash in bg color */
		    if ((curPos.x != startofdash.x)
		     || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    else
		    if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    Color(ctx, bgcolor);
		    Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
		    curPos = endofdash;
		} /* end bg dash */

		startofdash = endofdash;
		if ( (offset += dashuser) >= pattern[offi]) {
		    /* end of this dash */
		    offset -= pattern[offi];
		    if (pattern[++offi] < 0)
			offi = 0;
		    on = 1 - on;
		} else
		     break;	/* dash goes around corner. Go get new edge. */
	    } /* end same edge */
	} /* x-increasing */

	else {	/* not vert or horiz, x-decreasing */
	    while (startofdash.x > endofedge.x) { /* while still on same edge */
		register Real dashuser = pattern[offi] - offset;
		dashlen = scale_dash ? frmul(dashuser, dashscale) : dashuser;
		xdashlen = frmul(dashlen, unitVec.x);
		ydashlen = frmul(dashlen, unitVec.y);
		if (startofdash.x + xdashlen <= endofedge.x) {
		    /* line to end of edge */
		    endofdash.x = endofedge.x;
		    endofdash.y = endofedge.y;
		    dashlen = frdiv(endofdash.x - startofdash.x, unitVec.x);
		    dashuser = scale_dash ? frdiv(dashlen, dashscale) : dashlen;
		} else {
		    /* line to end of dash */
		    endofdash.x = startofdash.x + xdashlen;
		    endofdash.y = startofdash.y + ydashlen;
		}
		if (on) {
		    if ((curPos.x != startofdash.x)
		     || (curPos.y != startofdash.y))  /* We've moved. */
			Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    else
		    if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    if (doubledash != 0)
			Color(ctx, fgcolor);
		    Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
		    curPos = endofdash;
		} /* end on */
		else if (doubledash) { /* dash in bg color */
		    if ((curPos.x != startofdash.x)
		     || (curPos.y != startofdash.y))  /* We've moved. */
			    Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    else
		    if (Get_Context(ctx, CTX_EMPTY)) /* No current point. */
			Draw_B2D(ctx, PT_MOVE, startofdash.x, startofdash.y);
		    Color(ctx, bgcolor);
		    Draw_B2D(ctx, PT_LINE, endofdash.x, endofdash.y);
		    curPos = endofdash;
		} /* end bg dash */

		startofdash = endofdash;
		if ( (offset += dashuser) >= pattern[offi]) {
		    /* end of this dash */
		    offset -= pattern[offi];
		    if (pattern[++offi] < 0)
			offi = 0;
		    on = 1 - on;
		} else
		     break;	/* dash goes around corner. Go get new edge. */
	    } /* end same edge */
	} /* end x-decreasing */
	} /* not vert or horiz */
	break;				/*  end linear edge  */

    case COL_INDEX:
    case COL_RGB:
    case COL_HSV:
	if (doubledash)
	    fgcolor = (COLOR *)pIn;
	else
	    Draw(ctx, pIn);
	break;

    case PATH_END:
	if (doubledash != 0)
	    Color(ctx, fgcolor);
	*pOffset = offset;
	*pOffi = offi;
	*pOn = on;
	dashpath_level--;
	return;
    } /* end switch pIn->b.t */
  } /* end of forever */
} /* end sh_frdashpath */
