/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLRend.cc	1.23	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/PrimData.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h"
#include "xgli/Li3Structs2d.h"
#include "Swp2dLRend.h"

// Routines for rendering 2D LI2 wide lines and polygones.
// These routines are orginially developed by XConsortium.

static void
wideSegment(Xgli_span_list_2d*, int, int, int,
	int, int, int, LineFacePtr, LineFacePtr,
	int, Xgl_usgn32*, Xgl_usgn32*, Xgl_color*);

static void
lineArc (Xgli_span_list_2d*, LineFacePtr, LineFacePtr, double, double,
	Xgl_boolean, int, Xgl_usgn32*, Xgl_usgn32*, Xgl_color*);

static void
lineJoin(Xgli_span_list_2d*, LineFacePtr, LineFacePtr, int,
		Xgl_line_join, float, Xgl_usgn32*, Xgl_usgn32*, Xgl_color*);

static void
wideDashSegment (Xgli_span_list_2d*, const float*, int, Xgl_usgn32*,
	Xgl_usgn32*, int, int, int, int,
	Xgl_boolean, Xgl_boolean, LineFacePtr, LineFacePtr, int,
	Xgl_line_cap, Xgl_usgn32*, Xgl_usgn32*, Xgl_lpat_style,
	Xgli_span_list_2d*, Xgl_usgn32*, Xgl_usgn32*, Xgl_color*);

static void
roundJoinClip (LineFacePtr, LineFacePtr, PolyEdgePtr, PolyEdgePtr,
	int*, int*, int*, int*);

static int
roundCapClip (LineFacePtr, Xgl_boolean, PolyEdgePtr, int*);

static void
lineArcD ( Xgli_span_list_2d*, double, double, PolyEdgePtr, int,
	int, PolyEdgePtr, int, int, int, Xgl_usgn32*, Xgl_usgn32*, Xgl_color*);

static int
polyBuildPoly (PolyVertexPtr, PolySlopePtr, int, int,
	int, PolyEdgePtr, PolyEdgePtr, int*, int*,
	int*);

static void
fillPolyHelper (Xgli_span_list_2d*, int, PolyEdgePtr,
	PolyEdgePtr, int, int, Xgl_usgn32*, Xgl_usgn32*, Xgl_color*);

static int
polyBuildEdge ( double, double k, int, int, int,
	int, int left, PolyEdgePtr);

//
// Routines for 2d general polygon renderer
//

static Xgl_boolean
insertEdgeInET(EdgeTable*, EdgeTableEntry*, Xgl_sgn32, ScanLineListBlock**,
	int*);

static Xgl_boolean
createETandAET(Xgl_usgn32, const Xgli_point_list*, EdgeTable*, EdgeTableEntry*,
    EdgeTableEntry*, ScanLineListBlock*);

static void
loadAET(EdgeTableEntry*, EdgeTableEntry*);

static void
computeWAET(EdgeTableEntry*);

static int
insertionSort(EdgeTableEntry*);

static void
freeStorage(ScanLineListBlock*);

void
XgliWideLine(
    Xgli_lspan_group* spangrp,
    Xgli_point_list* pl,
    Xgl_usgn32 step,
    Xgl_usgn32 linewidth,
    Xgl_line_cap capstyle,
    Xgl_line_join joinstyle,
    float miterlimit, 
    Xgl_boolean closed,
    Xgl_boolean use_ctx_color,
    Xgl_usgn32 flagmask,
    Xgl_usgn32 expflag)
{
    register Xgl_usgn32  y1, y2, x1, x2;
    Xgl_usgn32		npts;
    Xgl_pt_i2d      	*tpts, *epts;
    int      	    	dy, dx;
    Xgl_boolean        	selfJoin, lastoff = FALSE;
    int            	projectLeft, projectRight;
    LineFaceRec     	leftFace, rightFace, prevRightFace;
    LineFaceRec     	firstFace;
    register int    	first;
    Xgl_boolean       	somethingDrawn = FALSE;
    Xgli_span_list_2d*  currsl;
    int			allocsize = (int)miterlimit * 2 + (int)linewidth * 2;
    Xgl_usgn32		pttype = pl->pt_type;
    Xgl_usgn32		cstep, fstep, *f = NULL;
    Xgl_color*		c = NULL;

    if((npts = pl->current_num_points) < 2) return;
    selfJoin = FALSE;
    first = TRUE;
    tpts = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
    epts = (Xgl_pt_i2d*)XGLI_OFFSET(tpts, step * (npts-1));
    if((tpts->x == epts->x && tpts->y == epts->y) || closed)
        selfJoin = TRUE;

    projectLeft = capstyle == XGL_CAP_SQUARE && !selfJoin;
    projectRight = FALSE;
    currsl = spangrp->curr_spanlist;
    if(pttype & XGL__FLG) {
	f = (Xgl_usgn32*)pl->flag_ptr.base_ptr;
	fstep = pl->flag_ptr.step_size;
    }
    else if(!use_ctx_color) {
        c = (Xgl_color*)pl->color_ptr.base_ptr; 
        cstep = pl->color_ptr.step_size; 
    }
    if(closed) npts++;

    while(--npts) {
	if(pttype & XGL__FLG) {
	    if(closed && npts == 1)
		f = (Xgl_usgn32*)pl->flag_ptr.base_ptr;
	    else
	        XGLI_INCR(f, Xgl_usgn32*, fstep);
	    if((*f & flagmask) != expflag) {
		if(npts > 1)
	            XGLI_INCR(tpts, Xgl_pt_i2d*, step);
		currsl->num_spans = 0;
		currsl->spans = NULL;
		currsl++;
		lastoff = TRUE;
		continue;
	    }
	}
	if(!use_ctx_color) {
	    if(closed && npts == 1)
        	c = (Xgl_color*)pl->color_ptr.base_ptr; 
	    else
	        XGLI_INCR(c, Xgl_color*, cstep);
	}
        x1 = tpts->x;
        y1 = tpts->y;
	if(closed && npts == 1)
	    tpts = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
	else
	    XGLI_INCR(tpts, Xgl_pt_i2d*, step);
        x2 = tpts->x;
        y2 = tpts->y;

	currsl->num_spans = 0;
        if(x1 == x2 && y1 == y2) {
	    currsl->spans = NULL;
	    currsl++;
	    continue;
	}

        somethingDrawn = TRUE;

	// The memory is freed in Swp2dSpanUtil.cc
        dx = _ABS((int)x2 - (int)x1);
        dy = _ABS((int)y2 - (int)y1);
	int len = (dx > dy)? dx : dy;

	currsl->spans = new Xgli_span_2d[len + allocsize];

        if (npts == 1 && capstyle == XGL_CAP_SQUARE && !selfJoin)
            projectRight = TRUE;

        wideSegment (currsl, (int)x1, (int)y1, (int)x2, (int)y2,
			projectLeft, projectRight, &leftFace, &rightFace,
			(int)linewidth, &(spangrp->ymin), &(spangrp->ymax), 
			c);
        if (first)
        {
            if (selfJoin)
                firstFace = leftFace;
            else if (capstyle == XGL_CAP_ROUND)
                lineArc (currsl, &leftFace, (LineFacePtr) NULL,
                           (double)0.0, (double)0.0,
                           TRUE, (int)linewidth, &(spangrp->ymin),
			   &(spangrp->ymax), c);
        }
        else
        {
	    if(!lastoff) {
                lineJoin (currsl, &leftFace, &prevRightFace,
		    (int)linewidth, joinstyle, miterlimit, &(spangrp->ymin),
		    &(spangrp->ymax), c);
	    }
	    else
		lastoff = FALSE;
        }
        if (npts == 1)
        {
            if (selfJoin)
                lineJoin (currsl, &firstFace, &rightFace,
			(int)linewidth, joinstyle, miterlimit,
			&(spangrp->ymin), &(spangrp->ymax), c);
            else if (capstyle == XGL_CAP_ROUND)
                lineArc (currsl, (LineFacePtr) NULL, &rightFace,
                           (double)0.0, (double)0.0, TRUE, (int)linewidth,
			   &(spangrp->ymin), &(spangrp->ymax), c);
        }
        prevRightFace = rightFace;
        first = FALSE;
        projectLeft = FALSE;
	currsl++;
     }
  /* handle crock where all points are coincedent */
  if (!somethingDrawn)
  {
        projectLeft = capstyle == XGL_CAP_SQUARE;
        wideSegment (currsl, (int)x2, (int)y2, (int)x2, (int)y2,
		projectLeft, projectLeft, &leftFace, &rightFace,
		(int)linewidth, &(spangrp->ymin), &(spangrp->ymax), c);

        if (capstyle == XGL_CAP_ROUND)
        {
            lineArc (currsl, &leftFace, (LineFacePtr) NULL,
                       (double)0.0, (double)0.0, TRUE, (int)linewidth,
			&(spangrp->ymin), &(spangrp->ymax), c);
            rightFace.dx = -1;  /* sleezy hack to make it work */
            lineArc (currsl, (LineFacePtr) NULL, &rightFace,
                       (double)0.0, (double)0.0, TRUE, (int)linewidth,
			&(spangrp->ymin), &(spangrp->ymax), c);
        }
  }
}

void
XgliWideDash(Xgli_lspan_group *spangrp, Xgli_point_list* pl, 
	Xgl_usgn32 step, const float* pat, int n, Xgl_usgn32 stdash, 
	Xgl_usgn32 stpix, Xgl_usgn32 linewidth, Xgl_line_cap capstyle, 
	Xgl_line_join joinstyle, float mlimit, Xgli_lspan_group* altspangrp, 
	Xgl_lpat_style lpatstyle, Xgl_usgn32 lastoffset, 
	Xgl_boolean closed, Xgl_boolean use_ctx_color, Xgl_usgn32 flagmask,
	Xgl_usgn32 expflag)
{
    Xgl_usgn32      prevDashIndex, dashOffset, dashIndex, npt;
    int      	    dy, dx;
    Xgl_boolean     first = TRUE, somethingDrawn = FALSE, lastoff = FALSE;
    Xgl_usgn32      x1, y1, x2, y2;
    Xgl_pt_i2d      *tpts, *epts;
    Xgl_boolean	    firstIsFg = FALSE, endIsFg = FALSE, startIsFg,
		    prevIsFg = FALSE;
    Xgl_boolean     projectLeft, projectRight, selfJoin = FALSE;
    LineFaceRec     leftFace, rightFace, prevRightFace, firstFace;
    Xgli_span_list_2d	    *currsl, *acurrsl;
    int		    patsize = 0;
    int		    len, allocsize = (int)mlimit * 2 + (int)linewidth * 2;
    Xgl_usgn32      pttype = pl->pt_type;
    Xgl_usgn32	    cstep, fstep, *f = NULL;
    Xgl_color*	    c = NULL;

    dashIndex = stdash;
    dashOffset = stpix;

    if((npt = pl->current_num_points) < 2) return;

    tpts = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
    first = TRUE;
    projectRight = FALSE;
    currsl = spangrp->curr_spanlist;
    if(altspangrp)
        acurrsl = altspangrp->curr_spanlist;
    epts = (Xgl_pt_i2d*)XGLI_OFFSET(tpts, step * (npt-1));
    if((tpts->x == epts->x && tpts->y == epts->y) || closed)
	selfJoin = TRUE;
    projectLeft = capstyle == XGL_CAP_SQUARE && !selfJoin;
    if(lpatstyle != XGL_LPAT_FIXED_OFFSET)
        for(int i = 0; i < n; i++)
	    patsize += (int)pat[i];

    if(pttype & XGL__FLG) {
        f = (Xgl_usgn32*)pl->flag_ptr.base_ptr;
        fstep = pl->flag_ptr.step_size;
    }
    else if(!use_ctx_color) {
        c = (Xgl_color*)pl->color_ptr.base_ptr;
        cstep = pl->color_ptr.step_size;
    }
    if(closed) npt++;

    while(--npt) {
        if(pttype & XGL__FLG) {
	    if(closed && npt == 1)
		f = (Xgl_usgn32*)pl->flag_ptr.base_ptr;
	    else 
        	XGLI_INCR(f, Xgl_usgn32*, fstep);
            if((*f & flagmask) != expflag) {
                if(npt > 1) 
                    XGLI_INCR(tpts, Xgl_pt_i2d*, step);
		currsl->num_spans = 0;
		currsl->spans = NULL;
		currsl++;
		lastoff = TRUE;
                continue;
            }
        }
	if(!use_ctx_color) {
	    if(closed && npt == 1)
        	c = (Xgl_color*)pl->color_ptr.base_ptr; 
	    else
	        XGLI_INCR(c, Xgl_color*, cstep);
	}
        x1 = tpts->x;
        y1 = tpts->y;
	if(closed && npt == 1)
	    tpts = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
	else
	    XGLI_INCR(tpts, Xgl_pt_i2d*, step);
        x2 = tpts->x;
        y2 = tpts->y;
	currsl->num_spans = 0;
        if (x1 == x2 && y1 == y2) {
	    currsl->spans = NULL;
	    currsl++;
	    continue;
	}

        dx = _ABS((int)x2 - (int)x1);
        dy = _ABS((int)y2 - (int)y1);

	len = (dx > dy)? dx : dy;
	// The memory is freed in Swp2dSpanUtil.cc
	currsl->spans = new Xgli_span_2d[len * allocsize];
	if(altspangrp) {
	    acurrsl->num_spans = 0;
	    acurrsl->spans = new Xgli_span_2d[len * allocsize];
	}
     if(x1 != x2 || y1 != y2) {
	somethingDrawn = TRUE;
        if (npt == 1 && capstyle == XGL_CAP_SQUARE && (!selfJoin || !firstIsFg))
            projectRight = TRUE;

        prevDashIndex = dashIndex;

	if(lpatstyle != XGL_LPAT_FIXED_OFFSET){
	    Xgl_usgn32 loffset;
	    if(npt == 1) {
	        loffset = lastoffset;
		for(int i = 0; loffset > (int)pat[i]; i++);
                    loffset -= (int)pat[i];
		dashIndex = i;
		dashOffset = loffset;
	    }
	    else {
		if(lpatstyle == XGL_LPAT_BAL_DASH_0)
	            XGLI_CALC_BAL_LPAT_OFFSET_NCLIP(loffset, x1, y1, x2, y2,
			patsize, (int)pat[0] >> 1);
		else
	            XGLI_CALC_BAL_LPAT_OFFSET_NCLIP(loffset, x1, y1, x2, y2,
			patsize, (int)pat[0] + (int)pat[1] >> 1);

                for(int i = 0; loffset > (int)pat[i]; i++)
                    loffset -= (int)pat[i];
                dashIndex = i;
                dashOffset = loffset;
	    }
	}

	if(altspangrp)
            wideDashSegment (currsl, pat, (int)n, &dashOffset,
		&dashIndex, (int)x1, (int)y1, (int)x2, (int)y2, projectLeft,
		projectRight, &leftFace, &rightFace,
                (int)linewidth, capstyle, &(spangrp->ymin), &(spangrp->ymax), 
		lpatstyle, acurrsl, &(altspangrp->ymin), &(altspangrp->ymax), c);
	else
            wideDashSegment (currsl, pat, (int)n, &dashOffset,
		&dashIndex, (int)x1, (int)y1, (int)x2, (int)y2,
                projectLeft, projectRight, &leftFace, &rightFace,
                (int)linewidth, capstyle, &(spangrp->ymin), &(spangrp->ymax), 
		lpatstyle, NULL, NULL, NULL, c);

	startIsFg = !(prevDashIndex & 1);
	if((dashIndex & 1) && (dashOffset))
        	endIsFg = TRUE;

        if (altspangrp || startIsFg)
        {
            if (first)
            {
		if (first && selfJoin)
		{
		    firstFace = leftFace;
		    firstIsFg = startIsFg;
		}
                else if (capstyle == XGL_CAP_ROUND) {
		  if(startIsFg)
                    lineArc (currsl, &leftFace, (LineFacePtr) NULL,
		 	(double)0.0, (double)0.0, TRUE, (int)linewidth, 
			&(spangrp->ymin), &(spangrp->ymax), c);
		  else
                    lineArc (acurrsl, &leftFace, (LineFacePtr) NULL,
		 	(double)0.0, (double)0.0, TRUE, (int)linewidth, 
			&(altspangrp->ymin), &(altspangrp->ymax), c);
		}
            }
            else
            {
		if(!lastoff) {
		    if(startIsFg)
                        lineJoin (currsl, &leftFace, &prevRightFace,
			    (int)linewidth, joinstyle, mlimit, &(spangrp->ymin), 
			    &(spangrp->ymax), c);
		    else
                        lineJoin (acurrsl, &leftFace, &prevRightFace,
			    (int)linewidth, joinstyle, mlimit, 
			    &(altspangrp->ymin), &(altspangrp->ymax), c);
		}
		else
		    lastoff = FALSE;
            }
        }
      prevRightFace = rightFace;
      prevIsFg = endIsFg;
      first = FALSE;
      projectLeft = FALSE;
      }
        if (npt == 1 && somethingDrawn)
        {
	    if(altspangrp || endIsFg)
	    {
		if(selfJoin && (altspangrp || firstIsFg)) {
		    if(endIsFg)
                        lineJoin (currsl, &firstFace, &rightFace,
			    (int)linewidth, joinstyle, mlimit, &(spangrp->ymin),
			    &(spangrp->ymax), c);
		    else if(altspangrp)
                        lineJoin (acurrsl, &firstFace, &rightFace,
			    (int)linewidth, joinstyle, mlimit, 
			    &(altspangrp->ymin), &(altspangrp->ymax), c);
		}
		else if(capstyle == XGL_CAP_ROUND) {
		    if(endIsFg)
                        lineArc (currsl, (LineFacePtr) NULL,
			    &rightFace, (double)0.0, (double)0.0, TRUE,
			    (int)linewidth, &(spangrp->ymin), &(spangrp->ymax), 
			    c);
		    else if(altspangrp)
                        lineArc (acurrsl, (LineFacePtr) NULL,
			    &rightFace, (double)0.0, (double)0.0, TRUE,
			    (int)linewidth, &(altspangrp->ymin), 
			    &(altspangrp->ymax), c);
		}
	    }
        }
	currsl++;
	if(altspangrp)
	    acurrsl++;
    }

}

static void
wideSegment(
    Xgli_span_list_2d *sl,
    int x1,
    int y1,
    int x2,
    int y2,
    int projectLeft,
    int projectRight,
    LineFacePtr leftFace,
    LineFacePtr rightFace,
    int lw,
    Xgl_usgn32* min,
    Xgl_usgn32* max,
    Xgl_color*  col)
{
    double      l, L, r;
    double      xa, ya;
    double      projectXoff, projectYoff;
    double      k;
    double      maxy;
    int   	x, y;
    int         dx, dy;
    PolyEdgeRec lefts[2], rights[2];
    int         finaly;
    PolyEdgePtr left, right;
    PolyEdgePtr top, bottom;
    int         lefty, righty, topy, bottomy;
    int         signdx;
    LineFacePtr tface;
    Xgl_boolean somethingDrawn = FALSE;

    /* draw top-to-bottom always */
    if (y2 < y1 || y2 == y1 && x2 < x1)
    {
        x = x1;
        x1 = x2;
        x2 = x;

        y = y1;
        y1 = y2;
        y2 = y;

        x = projectLeft;
        projectLeft = projectRight;
        projectRight = x;

        tface = leftFace;
        leftFace = rightFace;
        rightFace = tface;
    }

    dy = y2 - y1;
    signdx = 1;
    dx = x2 - x1;
    if (dx < 0)
        signdx = -1;

    leftFace->x = x1;
    leftFace->y = y1;
    leftFace->dx = dx;
    leftFace->dy = dy;

    rightFace->x = x2;
    rightFace->y = y2;
    rightFace->dx = -dx;
    rightFace->dy = -dy;

    if (dy == 0)
    {
        rightFace->xa = 0;
        rightFace->ya = (double) lw / 2.0;
        rightFace->k = -(double) (lw * dx) / 2.0;
        leftFace->xa = 0;
        leftFace->ya = -rightFace->ya;
        leftFace->k = rightFace->k;
        lefts[0].height = lw;
        lefts[0].x = x1;
        if (projectLeft)
            lefts[0].x -= (lw >> 1);
        lefts[0].stepx = 0;
        lefts[0].signdx = 1;
        lefts[0].e = -lw;
        lefts[0].dx = 0;
        lefts[0].dy = lw;
        rights[0].height = lw;
        rights[0].x = x2 - 1;
        if (projectRight)
            rights[0].x += (lw >> 1);
        rights[0].stepx = 0;
        rights[0].signdx = 1;
        rights[0].e = -lw;
        rights[0].dx = 0;
        rights[0].dy = lw;
        fillPolyHelper (sl, y1 - (lw >> 1), lefts, rights, 1, 1, min, max, col);
    }
    else if (dx == 0)
    {
        leftFace->xa =  (double) lw / 2.0;
        leftFace->ya = 0;
        leftFace->k = (double) (lw * dy) / 2.0;
        rightFace->xa = -leftFace->xa;
        rightFace->ya = 0;
        rightFace->k = leftFace->k;
        topy = y1;
        bottomy = y1 + dy;
        if (projectLeft)
            topy -= lw / 2;
        if (projectRight)
            bottomy += lw/2;
        lefts[0].height = bottomy - topy;
        lefts[0].x = x1 - (lw >> 1);
        lefts[0].stepx = 0;
        lefts[0].signdx = 1;
        lefts[0].e = -dy;
        lefts[0].dx = dx;
        lefts[0].dy = dy;

        rights[0].height = bottomy - topy;
        rights[0].x = lefts[0].x + (lw-1);
        rights[0].stepx = 0;
        rights[0].signdx = 1;
        rights[0].e = -dy;
        rights[0].dx = dx;
        rights[0].dy = dy;
        fillPolyHelper (sl, topy, lefts, rights, 1, 1, min,
			  max, col);
    }
    else
    {
        l = ((double) lw) / 2.0;
        L = hypot ((double) dx, (double) dy);

        if (dx < 0)
        {
            right = &rights[1];
            left = &lefts[0];
            top = &rights[0];
            bottom = &lefts[1];
        }
        else
        {
            right = &rights[0];
            left = &lefts[1];
            top = &lefts[0];
            bottom = &rights[1];
        }
        r = l / L;

        /* coord of upper bound at integral y */
        ya = -r * dx;
        xa = r * dy;

        if (projectLeft | projectRight)
        {
            projectXoff = -ya;
            projectYoff = xa;
        }

        /* xa * dy - ya * dx */
        k = l * L;

        leftFace->xa = xa;
        leftFace->ya = ya;
        leftFace->k = k;
        rightFace->xa = -xa;
        rightFace->ya = -ya;
        rightFace->k = k;

        if (projectLeft) {
            righty = polyBuildEdge (ya - projectYoff,
                                      k, dx, dy, x1, y1, 0, right);
        }
        else{
            righty = polyBuildEdge (ya, k, dx, dy, x1, y1, 0, right);
        }

        /* coord of lower bound at integral y */
        ya = -ya;
        xa = -xa;

        /* xa * dy - ya * dx */
        k = - k;

        if (projectLeft)
            lefty = polyBuildEdge (ya - projectYoff,
                                     k, dx, dy, x1, y1, 1, left);
        else
            lefty = polyBuildEdge (ya, k, dx, dy, x1, y1, 1, left);

        /* coord of top face at integral y */

        if (signdx > 0)
        {
            ya = -ya;
            xa = -xa;
        }

        if (projectLeft)
        {
            double xap = xa - projectXoff;
            double yap = ya - projectYoff;
            topy = polyBuildEdge (yap, xap * dx + yap * dy,
                                    -dy, dx, x1, y1, dx > 0, top);
        }
        else
            topy = polyBuildEdge (ya, 0.0, -dy, dx, x1, y1, dx > 0, top);

        /* coord of bottom face at integral y */

        if (projectRight)
        {
            double xap = xa + projectXoff;
            double yap = ya + projectYoff;
            bottomy = polyBuildEdge (yap, xap * dx + yap * dy,
                                       -dy, dx, x2, y2, dx < 0, bottom);
            maxy = -ya + projectYoff;
        }
        else
        {
            bottomy = polyBuildEdge (ya, 0.0, -dy, dx, x2, y2, dx < 0, bottom);
            maxy = -ya;
        }

        finaly = ICEIL (maxy) + y2;

        if (dx < 0)
        {
            left->height = bottomy - lefty;
            right->height = finaly - righty;
            top->height = righty - topy;
        }
        else
        {
            right->height =  bottomy - righty;
            left->height = finaly - lefty;
            top->height = lefty - topy;
        }
        bottom->height = finaly - bottomy;
        fillPolyHelper (sl, topy, lefts,
			rights, 2, 2, min, max, col);
    }
}

static void
wideDashSegment (Xgli_span_list_2d *sl, const float* dashPat, int n,
	   Xgl_usgn32* pDashOffset, Xgl_usgn32* pDashIndex,
	   int x1, int y1, int x2, int y2,
	   Xgl_boolean projectLeft, Xgl_boolean projectRight,
	   LineFacePtr leftFace, LineFacePtr rightFace, int linewidth,
	   Xgl_line_cap capstyle, Xgl_usgn32* min, Xgl_usgn32* max,
	   Xgl_lpat_style lpatstyle, Xgli_span_list_2d* altsl,
	   Xgl_usgn32* altmin, Xgl_usgn32* altmax, Xgl_color* col)
{
    int             dashIndex, dashRemain;
    double          L, l;
    double          k;
    PolyVertexRec   vertices[4];
    PolyVertexRec   saveRight, saveBottom;
    PolySlopeRec    slopes[4];
    PolyEdgeRec     left[2], right[2];
    LineFaceRec     lcapFace, rcapFace;
    int             nleft, nright;
    int             h;
    int             y;
    int             dy, dx;
    double          LRemain;
    double          r;
    double          rdx, rdy;
    double          dashDx, dashDy;
    double          saveK;
    Xgl_boolean     first = TRUE;
    double          lcenterx, lcentery, rcenterx, rcentery;

    dx = x2 - x1;
    dy = y2 - y1;
    dashIndex = (int)(*pDashIndex);
    dashRemain = (int)((Xgl_usgn32)(dashPat[dashIndex]) - *pDashOffset);
    l = ((double)linewidth) / 2.0;
    if (dx == 0)
    {
        L = dy;
        rdx = 0;
        rdy = l;
        if (dy < 0)
        {
            L = -dy;
            rdy = -l;
        }
    }
    else if (dy == 0)
    {
        L = dx;
        rdx = l;
        rdy = 0;
        if (dx < 0)
        {
            L = -dx;
            rdx = -l;
        }
    }
    else
    {
        L = hypot ((double) dx, (double) dy);
        r = l / L;

        rdx = r * dx;
        rdy = r * dy;
    }

    k = l * L;
    LRemain = L;
    /* All position comments are relative to a line with dx and dy > 0,
     * but the code does not depend on this */
    /* top */
    slopes[V_TOP].dx = dx;
    slopes[V_TOP].dy = dy;
    slopes[V_TOP].k = k;
    /* right */
    slopes[V_RIGHT].dx = -dy;
    slopes[V_RIGHT].dy = dx;
    slopes[V_RIGHT].k = 0;
    /* bottom */
    slopes[V_BOTTOM].dx = -dx;
    slopes[V_BOTTOM].dy = -dy;
    slopes[V_BOTTOM].k = k;
    /* left */
    slopes[V_LEFT].dx = dy;
    slopes[V_LEFT].dy = -dx;
    slopes[V_LEFT].k = 0;

    /* preload the start coordinates */
    vertices[V_RIGHT].x = vertices[V_TOP].x = rdy;
    vertices[V_RIGHT].y = vertices[V_TOP].y = -rdx;

    vertices[V_BOTTOM].x = vertices[V_LEFT].x = -rdy;
    vertices[V_BOTTOM].y = vertices[V_LEFT].y = rdx;
    if (projectLeft)
    {
        vertices[V_TOP].x -= rdx;
        vertices[V_TOP].y -= rdy;

        vertices[V_LEFT].x -= rdx;
        vertices[V_LEFT].y -= rdy;

        slopes[V_LEFT].k = rdx * dx + rdy * dy;
    }
    lcenterx = x1;
    lcentery = y1;
    if (capstyle == XGL_CAP_ROUND)
    {
        lcapFace.dx = dx;
        lcapFace.dy = dy;
        lcapFace.x = x1;
        lcapFace.y = y1;

        rcapFace.dx = -dx;
        rcapFace.dy = -dy;
        rcapFace.x = x1;
        rcapFace.y = y1;
    }
    while (LRemain > dashRemain)
    {
        dashDx = ((double)dashRemain * (double)dx) / L;
        dashDy = ((double)dashRemain * (double)dy) / L;

        rcenterx = lcenterx + dashDx;
        rcentery = lcentery + dashDy;

        vertices[V_RIGHT].x += dashDx;
        vertices[V_RIGHT].y += dashDy;

        vertices[V_BOTTOM].x += dashDx;
        vertices[V_BOTTOM].y += dashDy;

        slopes[V_RIGHT].k = vertices[V_RIGHT].x * dx + vertices[V_RIGHT].y * dy;
        if (!(dashIndex & 1) || altsl)
        {
            if (altsl == NULL &&  capstyle == XGL_CAP_SQUARE)
            {
                saveRight = vertices[V_RIGHT];
                saveBottom = vertices[V_BOTTOM];
                saveK = slopes[V_RIGHT].k;
            }
            y = polyBuildPoly (vertices, slopes, 4, x1, y1,
                                 left, right, &nleft, &nright, &h);
	    if(dashIndex & 1)
                fillPolyHelper (altsl, y, left, right, nleft, nright,
				altmin, altmax, NULL);
	    else
                fillPolyHelper (sl, y, left, right, nleft, nright,
				min, max, col);

        }
/* StepDash */
        LRemain -= dashRemain;
        ++dashIndex;
        if (dashIndex == n)
            dashIndex = 0;
        dashRemain = (int)(dashPat[dashIndex]);

        lcenterx = rcenterx;
        lcentery = rcentery;

        vertices[V_TOP] = vertices[V_RIGHT];
        vertices[V_LEFT] = vertices[V_BOTTOM];
        slopes[V_LEFT].k = -slopes[V_RIGHT].k;
        first = FALSE;
    }

    if (altsl || !(dashIndex & 1))
    {
        vertices[V_TOP].x -= dx;
        vertices[V_TOP].y -= dy;

        vertices[V_LEFT].x -= dx;
        vertices[V_LEFT].y -= dy;

        vertices[V_RIGHT].x = rdy;
        vertices[V_RIGHT].y = -rdx;

        vertices[V_BOTTOM].x = -rdy;
        vertices[V_BOTTOM].y = rdx;

        if (projectRight)
        {
            vertices[V_RIGHT].x += rdx;
            vertices[V_RIGHT].y += rdy;

            vertices[V_BOTTOM].x += rdx;
            vertices[V_BOTTOM].y += rdy;
            slopes[V_RIGHT].k = vertices[V_RIGHT].x *
                                slopes[V_RIGHT].dy -
                                vertices[V_RIGHT].y *
                                slopes[V_RIGHT].dx;
        }
        else
            slopes[V_RIGHT].k = 0;

        if (!first && capstyle == XGL_CAP_SQUARE && altsl == NULL)
        {
            vertices[V_TOP].x -= rdx;
            vertices[V_TOP].y -= rdy;

            vertices[V_LEFT].x -= rdx;
            vertices[V_LEFT].y -= rdy;
            slopes[V_LEFT].k = vertices[V_LEFT].x *
                               slopes[V_LEFT].dy -
                               vertices[V_LEFT].y *
                               slopes[V_LEFT].dx;
        }
        else
            slopes[V_LEFT].k += dx * dx + dy * dy;


        y = polyBuildPoly (vertices, slopes, 4, x2, y2,
                             left, right, &nleft, &nright, &h);

	if(dashIndex & 1)
            fillPolyHelper (altsl, y, left, right, nleft, nright,
				altmin, altmax, NULL);
	else
            fillPolyHelper (sl, y, left, right, nleft, nright, min, max, col);

        if (!first && capstyle == XGL_CAP_ROUND && altsl == NULL)
        {
            lcapFace.x = x2;
            lcapFace.y = y2;
            if (dx < 0)
            {
                lcapFace.xa = -vertices[V_LEFT].x;
                lcapFace.ya = -vertices[V_LEFT].y;
                lcapFace.k = slopes[V_LEFT].k;
            }
            else
            {
                lcapFace.xa = vertices[V_TOP].x;
                lcapFace.ya = vertices[V_TOP].y;
                lcapFace.k = -slopes[V_LEFT].k;
            }
        }
    }
    dashRemain = (int)(((double) dashRemain) - LRemain);
    if (dashRemain == 0)
    {
        dashIndex++;
        if (dashIndex == n)
            dashIndex = 0;
        dashRemain = (int)(dashPat[dashIndex]);
    }
    leftFace->x = x1;
    leftFace->y = y1;
    leftFace->dx = dx;
    leftFace->dy = dy;
    leftFace->xa = rdy;
    leftFace->ya = -rdx;
    leftFace->k = k;

    rightFace->x = x2;
    rightFace->y = y2;
    rightFace->dx = -dx;
    rightFace->dy = -dy;
    rightFace->xa = -rdy;
    rightFace->ya = rdx;
    rightFace->k = k;
    if(lpatstyle == XGL_LPAT_FIXED_OFFSET) {
        *pDashIndex = dashIndex;
        *pDashOffset = (Xgl_usgn32)(dashPat[dashIndex]) - dashRemain;
    }
}

static int
polyBuildEdge (
	double	    y0,
	double      k,  /* x0 * dy - y0 * dx */
	int dx,
	int dy,
	int         xi,
	int yi,
	int         left,
	PolyEdgePtr edge)
{
    int     x, y, e;
    int     xady;

    if (dy < 0)
    {
        dy = -dy;
        dx = -dx;
        k = -k;
    }
    y = ICEIL (y0);
    xady = ICEIL (k) + y * dx;

    if (xady <= 0)
        x = - (-xady / dy) - 1;
    else
        x = (xady - 1) / dy;

    e = xady - x * dy;

    if (dx >= 0)
    {
        edge->signdx = 1;
        edge->stepx = dx / dy;
        edge->dx = dx % dy;
    }
    else
    {
        edge->signdx = -1;
        edge->stepx = - (-dx / dy);
        edge->dx = -dx % dy;
        e = dy - e + 1;
    }
    edge->dy = dy;
    edge->x = x + left + xi;
    edge->e = e - dy;   /* bias to compare against 0 instead of dy */
    return y + yi;
}

static int
polyBuildPoly (
	PolyVertexPtr vertices,
	PolySlopePtr  slopes,
	int count,
	int xi,
	int yi,
	PolyEdgePtr left,
	PolyEdgePtr right,
	int* pnleft,
	int* pnright,
	int* h)
{
    int     top, bottom;
    double  miny, maxy;
    register int i;
    int     j;
    int     clockwise;
    int     slopeoff;
    register int s;
    register int nright, nleft;
    int     y, lasty = 0, bottomy, topy;

    /* find the top of the polygon */
    maxy = miny = vertices[0].y;
    bottom = top = 0;
    for (i = 1; i < count; i++)
    {
        if (vertices[i].y < miny)
        {
            top = i;
            miny = vertices[i].y;
        }
        if (vertices[i].y >= maxy)
        {
            bottom = i;
            maxy = vertices[i].y;
        }
    }
    clockwise = 1;
    slopeoff = 0;

    i = top;
    j = StepAround (top, -1, count);

    if (slopes[j].dy * slopes[i].dx > slopes[i].dy * slopes[j].dx)
    {
        clockwise = -1;
        slopeoff = -1;
    }

    bottomy = ICEIL (maxy) + yi;

    nright = 0;

    s = StepAround (top, slopeoff, count);
    i = top;
    while (i != bottom)
    {
        if (slopes[s].dy != 0)
        {
            y = polyBuildEdge (vertices[i].y,
                        slopes[s].k,
                        slopes[s].dx, slopes[s].dy,
                        xi, yi, 0,
                        &right[nright]);
            if (nright != 0)
                right[nright-1].height = y - lasty;
            else
                topy = y;
            nright++;
            lasty = y;
        }

        i = StepAround (i, clockwise, count);
        s = StepAround (s, clockwise, count);
    }
    if (nright != 0)
        right[nright-1].height = bottomy - lasty;

    if (slopeoff == 0)
        slopeoff = -1;
    else
        slopeoff = 0;

    nleft = 0;
    s = StepAround (top, slopeoff, count);
    i = top;
    while (i != bottom)
    {
        if (slopes[s].dy != 0)
        {
            y = polyBuildEdge (vertices[i].y,
                           slopes[s].k,
                           slopes[s].dx,  slopes[s].dy, xi, yi, 1,
                           &left[nleft]);

            if (nleft != 0)
                left[nleft-1].height = y - lasty;
            nleft++;
            lasty = y;
        }
        i = StepAround (i, -clockwise, count);
        s = StepAround (s, -clockwise, count);
    }
    if (nleft != 0)
        left[nleft-1].height = bottomy - lasty;
    *pnleft = nleft;
    *pnright = nright;
    *h = bottomy - topy;
    return topy;
}

static void
fillPolyHelper (
    Xgli_span_list_2d* sl,
    int y,
    PolyEdgePtr left,
    PolyEdgePtr right,
    int left_count,
    int right_count,
    Xgl_usgn32* min,
    Xgl_usgn32* max, 
    Xgl_color*  col)
{
    register int left_x, left_e;
    int left_stepx;
    int left_signdx;
    int left_dy, left_dx;

    register int right_x, right_e;
    int right_stepx;
    int right_signdx;
    int right_dy, right_dx;

    int height, left_height, right_height;


    left_height = 0;
    right_height = 0;

    while ((left_count || left_height) &&
           (right_count || right_height))
    {
        if (!left_height && left_count) {
            left_height = left->height;
            left_x = left->x;
            left_stepx = left->stepx;
            left_signdx = left->signdx;
            left_e = left->e;
            left_dy = left->dy;
            left_dx = left->dx;
            --left_count;
            ++left;
        }

        if (!right_height && right_count) {
            right_height = right->height;
            right_x = right->x;
            right_stepx = right->stepx;
            right_signdx = right->signdx;
            right_e = right->e;
            right_dy = right->dy;
            right_dx = right->dx;
            --right_count;
            ++right;
        }

        height = left_height;
        if (height > right_height)
            height = right_height;

        left_height -= height;
        right_height -= height;

        while (--height >= 0)
        {
            if (right_x >= left_x) {
		sl->spans[sl->num_spans].y_start = y;
		sl->spans[sl->num_spans].x_start = (Xgl_usgn32)left_x;
		sl->spans[sl->num_spans].num_x = (Xgl_usgn32)
							(right_x - left_x + 1);
		sl->spans[sl->num_spans].x_delta = 1;
		sl->spans[sl->num_spans].color = col;
		if(y > *max) *max = y;
		if(y < *min) *min = y;
		sl->num_spans++;
	    }
            y++;

            left_x += left_stepx;
            left_e += left_dx;
            if (left_e > 0)
            {
                left_x += left_signdx;
                left_e -= left_dy;
            }

            right_x += right_stepx;
            right_e += right_dx;
            if (right_e > 0)
            {
                right_x += right_signdx;
                right_e -= right_dy;
            }
        }
    }
}

static void
lineArc (
    Xgli_span_list_2d*     sl,
    LineFacePtr     leftFace,
    LineFacePtr     rightFace,
    double          xorg,
    double 	    yorg,
    Xgl_boolean     isInt,
    int             linewidth,
    Xgl_usgn32*     min,
    Xgl_usgn32*     max,
    Xgl_color*	    col)
{
    int         xorgi, yorgi;
    PolyEdgeRec edge1, edge2;
    int         edgey1, edgey2;
    int        edgeleft1, edgeleft2;

    xorgi = leftFace ? leftFace->x : rightFace->x;
    yorgi = leftFace ? leftFace->y : rightFace->y;
    edgey1 = 65536;
    edgey2 = 65536;
    edge1.dy = -1;
    edge2.dy = -1;
    edgeleft1 = FALSE;
    edgeleft2 = FALSE;
    xorg = (double) xorgi;
    yorg = (double) yorgi;
    if (leftFace && rightFace)
    {
            roundJoinClip (leftFace, rightFace, &edge1, &edge2,
                             &edgey1, &edgey2, &edgeleft1, &edgeleft2);
    }
    else if (leftFace)
    {
            edgey1 = roundCapClip (leftFace, isInt, &edge1, &edgeleft1);
    }
    else if (rightFace)
    {
            edgey2 = roundCapClip (rightFace, isInt, &edge2, &edgeleft2);
    }
    lineArcD(sl, xorg, yorg, &edge1, edgey1, edgeleft1,
                       &edge2, edgey2, edgeleft2, linewidth, min, max, col);

}

static void
lineArcD (
    Xgli_span_list_2d* sl,
    double xorg,
    double yorg,
    PolyEdgePtr edge1,
    int edgey1,
    int edgeleft1,
    PolyEdgePtr edge2,
    int edgey2,
    int edgeleft2,
    int linewidth,
    Xgl_usgn32* min,
    Xgl_usgn32* max,
    Xgl_color*  col)
{
    double radius, x0, y0, el, er, yk, xlk, xrk, k;
    int xbase, ybase, y, boty, xl, xr, xcl, xcr;
    int ymin, ymax;
    int edge1IsMin, edge2IsMin;
    int ymin1, ymin2;

    xbase = (int)(floor(xorg));
    x0 = xorg - xbase;
    ybase = ICEIL (yorg);
    y0 = yorg - ybase;
    xlk = x0 + x0 + 1.0;
    xrk = x0 + x0 - 1.0;
    yk = y0 + y0 - 1.0;
    radius = ((double)linewidth) / 2.0;
    y = (int)(floor(radius - y0 + 1.0));
    ybase -= y;
    ymin = ybase;
    ymax = 65536;
    edge1IsMin = FALSE;
    ymin1 = edgey1;
    if (edge1->dy >= 0)
    {
        if (!edge1->dy)
        {
            if (edgeleft1)
                edge1IsMin = TRUE;
            else
                ymax = edgey1;
            edgey1 = 65536;
        }
        else
        {
            if ((edge1->signdx < 0) == edgeleft1)
                edge1IsMin = TRUE;
        }
    }
    edge2IsMin = FALSE;
    ymin2 = edgey2;
    if (edge2->dy >= 0)
    {
        if (!edge2->dy)
        {
            if (edgeleft2)
                edge2IsMin = TRUE;
            else
                ymax = edgey2;
            edgey2 = 65536;
        }
        else
        {
            if ((edge2->signdx < 0) == edgeleft2)
                edge2IsMin = TRUE;
        }
    }
    if (edge1IsMin)
    {
        ymin = ymin1;
        if (edge2IsMin && ymin1 > ymin2)
            ymin = ymin2;
    } else if (edge2IsMin)
        ymin = ymin2;
    el = radius * radius - ((y + y0) * (y + y0)) - (x0 * x0);
    er = el + xrk;
    xl = 1;
    xr = 0;
    if (x0 < 0.5)
    {
        xl = 0;
        el -= xlk;
    }
    boty = 1;
    if (ybase + y - boty > ymax)
        boty = ymax - ybase - y;
    while (y > boty)
    {
        k = (y << 1) + yk;
        er += k;
        while (er > 0.0)
        {
            xr++;
            er += xrk - (xr << 1);
        }
        el += k;
        while (el >= 0.0)
        {
            xl--;
            el += (xl << 1) - xlk;
        }
        y--;
        ybase++;
        if (ybase < ymin)
            continue;
        xcl = xl + xbase;
        xcr = xr + xbase;
        CLIPSTEPEDGE(edgey1, edge1, edgeleft1);
        CLIPSTEPEDGE(edgey2, edge2, edgeleft2);
        if (xcr >= xcl)
        {
	    sl->spans[sl->num_spans].y_start = (Xgl_usgn32)ybase;
	    sl->spans[sl->num_spans].x_start = (Xgl_usgn32)xcl;
	    sl->spans[sl->num_spans].num_x = (Xgl_usgn32)(xcr - xcl + 1);
	    sl->spans[sl->num_spans].x_delta = 1;
	    sl->spans[sl->num_spans].color = col;
	    if(ybase > *max) *max = ybase;
	    if(ybase < *min) *min = ybase;
	    sl->num_spans++;
        }
    }
    er = xrk - (xr << 1) - er;
    el = (xl << 1) - xlk - el;
    boty = (int)(floor(-y0 - radius + 1.0));
    if (ybase + y - boty > ymax)
        boty = ymax - ybase - y;
    while (y > boty)
    {
        k = (y << 1) + yk;
        er -= k;
        while ((er >= 0.0) && (xr >= 0))
        {
            xr--;
            er += xrk - (xr << 1);
        }
        el -= k;
        while ((el > 0.0) && (xl <= 0))
        {
            xl++;
            el += (xl << 1) - xlk;
        }
        y--;
        ybase++;
        if (ybase < ymin)
            continue;
        xcl = xl + xbase;
        xcr = xr + xbase;
        CLIPSTEPEDGE(edgey1, edge1, edgeleft1);
        CLIPSTEPEDGE(edgey2, edge2, edgeleft2);
        if (xcr >= xcl)
        {
	    sl->spans[sl->num_spans].y_start = (Xgl_usgn32)ybase;
	    sl->spans[sl->num_spans].x_start = (Xgl_usgn32)xcl;
	    sl->spans[sl->num_spans].num_x = (Xgl_usgn32)(xcr - xcl + 1);
	    sl->spans[sl->num_spans].x_delta = 1;
	    sl->spans[sl->num_spans].color = col;
	    if(ybase > *max) *max = ybase;
	    if(ybase < *min) *min = ybase;
	    sl->num_spans++;
        }
    }
}

static void
lineJoin (
    Xgli_span_list_2d* sl,
    LineFacePtr pLeft,
    LineFacePtr pRight,
    int lw,
    Xgl_line_join joinstyle,
    float miterlimit,
    Xgl_usgn32* min,
    Xgl_usgn32* max,
    Xgl_color*  col)
{
    double          mx, my;
    int             denom;
    PolyVertexRec   vertices[4];
    PolySlopeRec    slopes[4];
    int             edgecount;
    PolyEdgeRec     left[4], right[4];
    int             nleft, nright;
    int             y, height;
    int             swapslopes;

    if (joinstyle == XGL_JOIN_ROUND)
    {
        lineArc(sl, pLeft, pRight, (double)0.0, (double)0.0, TRUE, lw, min,
		  max, col);
        return;
    }
    denom = - pLeft->dx * pRight->dy + pRight->dx * pLeft->dy;
    if (denom == 0)
        return; /* no join to draw */

    swapslopes = 0;
    if (denom > 0)
    {
        pLeft->xa = -pLeft->xa;
        pLeft->ya = -pLeft->ya;
        pLeft->dx = -pLeft->dx;
        pLeft->dy = -pLeft->dy;
    }
    else
    {
        swapslopes = 1;
        pRight->xa = -pRight->xa;
        pRight->ya = -pRight->ya;
        pRight->dx = -pRight->dx;
        pRight->dy = -pRight->dy;
    }

    vertices[0].x = pRight->xa;
    vertices[0].y = pRight->ya;
    slopes[0].dx = -pRight->dy;
    slopes[0].dy =  pRight->dx;
    slopes[0].k = 0;

    vertices[1].x = 0;
    vertices[1].y = 0;
    slopes[1].dx =  pLeft->dy;
    slopes[1].dy = -pLeft->dx;
    slopes[1].k = 0;
    vertices[2].x = pLeft->xa;
    vertices[2].y = pLeft->ya;

    if (joinstyle == XGL_JOIN_MITER)
    {
        my = (pLeft->dy  * (pRight->xa * pRight->dy - pRight->ya * pRight->dx) -
              pRight->dy * (pLeft->xa  * pLeft->dy  - pLeft->ya  * pLeft->dx ))
		 / (double) denom;
        if (pLeft->dy != 0)
        {
            mx = pLeft->xa + (my - pLeft->ya) *
                            (double) pLeft->dx / (double) pLeft->dy;
        }
        else
        {
            mx = pRight->xa + (my - pRight->ya) *
                            (double) pRight->dx / (double) pRight->dy;
        }
        /* check miter limit */
        if ((mx * mx + my * my) * 4 > miterlimit * miterlimit * lw * lw)
            joinstyle = XGL_JOIN_BEVEL;
    }

    if (joinstyle == XGL_JOIN_MITER)
    {
        slopes[2].dx = pLeft->dx;
        slopes[2].dy = pLeft->dy;
        slopes[2].k =  pLeft->k;
        if (swapslopes)
        {
            slopes[2].dx = -slopes[2].dx;
            slopes[2].dy = -slopes[2].dy;
            slopes[2].k  = -slopes[2].k;
        }
        vertices[3].x = mx;
        vertices[3].y = my;
        slopes[3].dx = pRight->dx;
        slopes[3].dy = pRight->dy;
        slopes[3].k  = pRight->k;
        if (swapslopes)
        {
            slopes[3].dx = -slopes[3].dx;
            slopes[3].dy = -slopes[3].dy;
            slopes[3].k  = -slopes[3].k;
        }
        edgecount = 4;
    }
    else
    {
        double  scale, dx, dy, adx, ady;

        adx = dx = pRight->xa - pLeft->xa;
        ady = dy = pRight->ya - pLeft->ya;
        if (adx < 0)
            adx = -adx;
        if (ady < 0)
            ady = -ady;
        scale = ady;
        if (adx > ady)
            scale = adx;
        slopes[2].dx = (int)((dx * 65536) / scale);
        slopes[2].dy = (int)((dy * 65536) / scale);
        slopes[2].k = pLeft->xa * slopes[2].dy - pLeft->ya * slopes[2].dx;
        edgecount = 3;
    }

    y = polyBuildPoly (vertices, slopes, edgecount, pLeft->x, pLeft->y,
                   left, right, &nleft, &nright, &height);
    fillPolyHelper (sl, y, left, right, nleft, nright, min, max, col);
}

static int
roundJoinFace (
    LineFacePtr face,
    PolyEdgePtr edge,
    int* leftEdge)
{
    int     y;
    int     dx, dy;
    double  xa, ya;
    int        left;

    dx = -face->dy;
    dy = face->dx;
    xa = face->xa;
    ya = face->ya;
    left = 1;
    if (ya > 0)
    {
        ya = 0.0;
        xa = 0.0;
    }
    if (dy < 0 || dy == 0 && dx > 0)
    {
        dx = -dx;
        dy = -dy;
        left = !left;
    }
    if (dx == 0 && dy == 0)
        dy = 1;
    if (dy == 0)
    {
        y = ICEIL (face->ya) + face->y;
        edge->x = -32767;
        edge->stepx = 0;
        edge->signdx = 0;
        edge->e = -1;
        edge->dy = 0;
        edge->dx = 0;
        edge->height = 0;
    }
    else
    {
        y = polyBuildEdge (ya, 0.0, dx, dy, face->x, face->y, !left, edge);
        edge->height = 32767;
    }
    *leftEdge = !left;
    return y;
}

static void
roundJoinClip (
    LineFacePtr pLeft,
    LineFacePtr pRight,
    PolyEdgePtr edge1,
    PolyEdgePtr edge2,
    int* y1,
    int* y2,
    int* left1,
    int* left2)
{
    int denom;

    denom = - pLeft->dx * pRight->dy + pRight->dx * pLeft->dy;

    if (denom >= 0)
    {
        pLeft->xa = -pLeft->xa;
        pLeft->ya = -pLeft->ya;
    }
    else
    {
        pRight->xa = -pRight->xa;
        pRight->ya = -pRight->ya;
    }
    *y1 = roundJoinFace (pLeft, edge1, left1);
    *y2 = roundJoinFace (pRight, edge2, left2);
}

static int
roundCapClip (
    LineFacePtr face,
    Xgl_boolean isInt,
    PolyEdgePtr edge,
    int* leftEdge)
{
    int     y;
    register int dx, dy;
    double  xa, ya, k;
    int        left;

    dx = -face->dy;
    dy = face->dx;
    xa = face->xa;
    ya = face->ya;
    k = 0.0;
    if (!isInt)
        k = face->k;
    left = 1;
    if (dy < 0 || dy == 0 && dx > 0)
    {
        dx = -dx;
        dy = -dy;
        xa = -xa;
        ya = -ya;
        left = !left;
    }
    if (dx == 0 && dy == 0)
        dy = 1;
    if (dy == 0)
    {
        y = ICEIL (face->ya) + face->y + 1;
        edge->x = -32767;
        edge->stepx = 0;
        edge->signdx = 0;
        edge->e = -1;
        edge->dy = 0;
        edge->dx = 0;
        edge->height = 0;
    }
    else
    {
        y = polyBuildEdge (ya, k, dx, dy, face->x, face->y, !left, edge);
        edge->height = 32767;
    }
    *leftEdge = !left;
    return y;
}


void
XglSwpCtx2dDef::renderGeneralPolygon(
    Xgl_usgn32			num_pt_lists,	// number of boundaries
    const Xgli_point_list*	in_pt_list,	// Input point lists
    const Xgl_color*		facet_color,	// Overriding facet color
    Xgl_boolean			do_retained)	// flag for itfMgr
{
    Xgl_usgn32			i;		// Loop counter
    Xgl_usgn32			num_edges;	// num_edges for all boundaries
    Xgli_span_list_2d*		sl = &spanList;
    const Xgli_point_list*	pl;		// Temp pointer

    TRACE("XglSwpCtx2dDef::renderGeneralPolygon");

    // Make one pass through the point lists to add up the number of edges
    num_edges = 0;
    for (i = 0, pl = in_pt_list; i < num_pt_lists; i++, pl++) {
        Xgl_usgn32	num_pts = pl->current_num_points;

	if (num_pts >= 3)
	    num_edges += num_pts;

    }

    register EdgeTableEntry *pAET;	// the Active Edge Table
    register Xgl_sgn32 y;		// the current scanline
    register Xgl_usgn32 nPts = 0;	// number of pts in buffer
    register EdgeTableEntry *pWETE;	// Winding Edge Table
    register ScanLineList *pSLL;	// Current ScanLineList
    EdgeTableEntry *pPrevAET;		// previous AET entry
    EdgeTable ET;			// Edge Table header node
    EdgeTableEntry AET;			// Active ET header node
    EdgeTableEntry *pETEs;		// Edge Table Entries buff
    ScanLineListBlock SLLBlock;		// header for ScanLineList
    int fixWAET = 0;

    if(!(pETEs = new EdgeTableEntry[num_edges]))
	return;

    if (!createETandAET(num_pt_lists, in_pt_list, &ET, &AET, pETEs, &SLLBlock))
    {
	delete [] pETEs;
	return;
    }
    pSLL = ET.scanlines.next;

    // Initialize number of spans
    sl->num_spans = 0;

    if (ctx->getSurfInteriorRule() == XGL_EVEN_ODD)
    {
        /*
         *  for each scanline
         */
	// NOTE: ymax is one past the last active scanline
        for (y = ET.ymin; y < ET.ymax; y++)
        {
            /*
             *  Add a new edge to the active edge table when we
             *  get to the next edge.
             */
            if (pSLL && y == pSLL->scanline)
            {
                loadAET(&AET, pSLL->edgelist);
                pSLL = pSLL->next;
            }
            pPrevAET = &AET;
            pAET = AET.next;

            /*
             *  for each active edge
             */
            while (pAET)
            {

		sl->spans[sl->num_spans].y_start = (Xgl_usgn32)y;
		sl->spans[sl->num_spans].x_start = (Xgl_usgn32)pAET->bres.minor;
		sl->spans[sl->num_spans].num_x = (Xgl_usgn32)
				(pAET->next->bres.minor - pAET->bres.minor);
		sl->spans[sl->num_spans].x_delta = 1;

		if (sl->spans[sl->num_spans].num_x > 0)
		    sl->num_spans++;

		if (sl->num_spans == SWP_MAX_SPAN) {
		    itfMgr->li3MultiSpan(sl, facet_color, do_retained);
		    sl->num_spans = 0;
		}

                EVALUATEEDGEEVENODD(pAET, pPrevAET, y)
                EVALUATEEDGEEVENODD(pAET, pPrevAET, y);
            }
            insertionSort(&AET);
        }
    }
    else      /* default to WindingNumber */
    {
        /*
         *  for each scanline
         */
	// NOTE: ymax is one past the last active scanline
        for (y = ET.ymin; y < ET.ymax; y++)
        {
            /*
             *  Add a new edge to the active edge table when we
             *  get to the next edge.
             */
            if (pSLL && y == pSLL->scanline)
            {
                loadAET(&AET, pSLL->edgelist);
                computeWAET(&AET);
                pSLL = pSLL->next;
            }
            pPrevAET = &AET;
            pAET = AET.next;
            pWETE = pAET;

            /*
             *  for each active edge
             */
            while (pAET)
            {
                /*
                 *  if the next edge in the active edge table is
                 *  also the next edge in the winding active edge
                 *  table.
                 */
                if (pWETE == pAET)
                {
		    sl->spans[sl->num_spans].y_start = (Xgl_usgn32)y;
		    sl->spans[sl->num_spans].x_start = (Xgl_usgn32)
							pAET->bres.minor;
		    sl->spans[sl->num_spans].num_x = (Xgl_usgn32)
				(pAET->nextWETE->bres.minor - pAET->bres.minor);
		    sl->spans[sl->num_spans].x_delta = 1;

		    if (sl->spans[sl->num_spans].num_x > 0)
			sl->num_spans++;

		    if (sl->num_spans == SWP_MAX_SPAN) {
			itfMgr->li3MultiSpan(sl, facet_color, do_retained);
			sl->num_spans = 0;
		    }

                    pWETE = pWETE->nextWETE;
                    while (pWETE != pAET)
                        EVALUATEEDGEWINDING(pAET, pPrevAET, y, fixWAET);
                    pWETE = pWETE->nextWETE;
                }
                EVALUATEEDGEWINDING(pAET, pPrevAET, y, fixWAET);
            }

            /*
             *  reevaluate the Winding active edge table if we
             *  just had to resort it or if we just exited an edge.
             */
            if (insertionSort(&AET) || fixWAET)
            {
                computeWAET(&AET);
                fixWAET = 0;
            }
        }
    }

    if (sl->num_spans > 0) {
	itfMgr->li3MultiSpan(sl, facet_color, do_retained);
	sl->num_spans = 0;
    }

    delete [] pETEs;
    freeStorage(SLLBlock.next);
}


#define MAXINT 0x7fffffff
#define MININT -MAXINT

/*
 *     InsertEdgeInET
 *
 *     Insert the given edge into the edge table.
 *     First we must find the correct bucket in the
 *     Edge table, then find the right slot in the
 *     bucket.  Finally, we can insert it.
 *
 */

static Xgl_boolean
insertEdgeInET(
    EdgeTable* ET,
    EdgeTableEntry* ETE,
    Xgl_sgn32 scanline,
    ScanLineListBlock** SLLBlock,
    int* iSLLBlock)
{
    register EdgeTableEntry *start, *prev;
    register ScanLineList *pSLL, *pPrevSLL;
    ScanLineListBlock *tmpSLLBlock;

    /*
     * find the right bucket to put the edge into
     */
    pPrevSLL = &ET->scanlines;
    pSLL = pPrevSLL->next;
    while (pSLL && (pSLL->scanline < scanline))
    {
        pPrevSLL = pSLL;
        pSLL = pSLL->next;
    }

    /*
     * reassign pSLL (pointer to ScanLineList) if necessary
     */
    if ((!pSLL) || (pSLL->scanline > scanline))
    {
        if (*iSLLBlock > SLLSPERBLOCK-1)
        {
            tmpSLLBlock = new ScanLineListBlock;
	    if (!tmpSLLBlock)
		return FALSE;
            (*SLLBlock)->next = tmpSLLBlock;
            tmpSLLBlock->next = NULL;
            *SLLBlock = tmpSLLBlock;
            *iSLLBlock = 0;
        }
        pSLL = &((*SLLBlock)->SLLs[(*iSLLBlock)++]);

        pSLL->next = pPrevSLL->next;
        pSLL->edgelist = NULL;
        pPrevSLL->next = pSLL;
    }
    pSLL->scanline = scanline;

    /*
     * now insert the edge in the right bucket
     */
    prev = NULL;
    start = pSLL->edgelist;
    while (start && (start->bres.minor < ETE->bres.minor))
    {
        prev = start;
        start = start->next;
    }
    ETE->next = start;

    if (prev)
        prev->next = ETE;
    else
        pSLL->edgelist = ETE;
    return TRUE;
}
/*
 *     CreateEdgeTable
 *
 *     This routine creates the edge table for
 *     scan converting polygons.
 *     The Edge Table (ET) looks like:
 *
 *    EdgeTable
 *     --------
 *    |  ymax  |        ScanLineLists
 *    |scanline|-->------------>-------------->...
 *     --------   |scanline|   |scanline|
 *                |edgelist|   |edgelist|
 *                ---------    ---------
 *                    |             |
 *                    |             |
 *                    V             V
 *              list of ETEs   list of ETEs
 *
 *     where ETE is an EdgeTableEntry data structure,
 *     and there is one ScanLineList per scanline at
 *     which an edge is initially entered.
 *
 */

static Xgl_boolean
createETandAET(
    Xgl_usgn32 num_pt_lists,
    const Xgli_point_list* ptl,
    EdgeTable* ET,
    EdgeTableEntry* AET,
    EdgeTableEntry* pETEs,
    ScanLineListBlock* pSLLBlock)
{
    register Xgl_pt_i2d *top, *bottom;
    register Xgl_pt_i2d *PrevPt, *CurrPt;
    int iSLLBlock = 0;
    Xgl_usgn32 npt;
    int        dy;

    /*
     *  initialize the Active Edge Table
     */
    AET->next = NULL;
    AET->back = NULL;
    AET->nextWETE = NULL;
    AET->bres.minor = MININT;

    /*
     *  initialize the Edge Table.
     */
    ET->scanlines.next = NULL;
    ET->ymax = MININT;
    ET->ymin = MAXINT;
    pSLLBlock->next = NULL;
    Xgl_usgn32 step = ptl->geom_ptr.step_size;

    for(int i = 0; i < num_pt_lists; i++, ptl++) {

	if((npt = ptl->current_num_points) < 3) continue;

	PrevPt = (Xgl_pt_i2d*)((char*)(ptl->geom_ptr.base_ptr)+step*(npt-1));
        CurrPt = (Xgl_pt_i2d*)(ptl->geom_ptr.base_ptr);

    /*
     *  for each vertex in the array of points.
     *  In this loop we are dealing with two vertices at
     *  a time -- these make up one edge of the polygon.
     */
	for(int j = 0; j < npt; j++) {

        /*
         *  find out which point is above and which is below.
         */
            if (PrevPt->y > CurrPt->y)
            {
                bottom = PrevPt, top = CurrPt;
                pETEs->ClockWise = 0;
            }
            else
            {
                bottom = CurrPt, top = PrevPt;
                pETEs->ClockWise = 1;
            }

        /*
         * don't add horizontal edges to the Edge table.
         */
            if (bottom->y != top->y)
            {
                pETEs->ymax = (Xgl_sgn32)(bottom->y-1);
				/* -1 so we don't get last scanline */

            /*
             *  initialize integer edge algorithm
             */
                dy = (int)(bottom->y - top->y);
                BRESINITPGONSTRUCT(dy, (int)top->x, (int)bottom->x, pETEs->bres);

                if (!insertEdgeInET(ET, pETEs, (Xgl_sgn32)top->y, &pSLLBlock,
								&iSLLBlock))
	        {
		    freeStorage(pSLLBlock->next);
		    return FALSE;
	        }

                ET->ymax = (Xgl_sgn32)(XGLI_MAX(ET->ymax, PrevPt->y));
                ET->ymin = (Xgl_sgn32)(XGLI_MIN(ET->ymin, PrevPt->y));
                pETEs++;
            }

	    PrevPt = CurrPt;
	    XGLI_INCR(CurrPt, Xgl_pt_i2d*, step);
	}
    }
    return TRUE;
}
/*
 *     loadAET
 *
 *     This routine moves EdgeTableEntries from the
 *     EdgeTable into the Active Edge Table,
 *     leaving them sorted by smaller x coordinate.
 *
 */

static void
loadAET(
    EdgeTableEntry* AET,
    EdgeTableEntry* ETEs)
{
    register EdgeTableEntry *pPrevAET;
    register EdgeTableEntry *tmp;

    pPrevAET = AET;
    AET = AET->next;
    while (ETEs)
    {
        while (AET && (AET->bres.minor < ETEs->bres.minor))
        {
            pPrevAET = AET;
            AET = AET->next;
        }
        tmp = ETEs->next;
        ETEs->next = AET;
        if (AET)
            AET->back = ETEs;
        ETEs->back = pPrevAET;
        pPrevAET->next = ETEs;
        pPrevAET = ETEs;

        ETEs = tmp;
    }
}
/*
 *     computeWAET
 *
 *     This routine links the AET by the
 *     nextWETE (winding EdgeTableEntry) link for
 *     use by the winding number rule.  The final
 *     Active Edge Table (AET) might look something
 *     like:
 *
 *     AET
 *     ----------  ---------   ---------
 *     |ymax    |  |ymax    |  |ymax    |
 *     | ...    |  |...     |  |...     |
 *     |next    |->|next    |->|next    |->...
 *     |nextWETE|  |nextWETE|  |nextWETE|
 *     ---------   ---------   ^--------
 *         |                   |       |
 *         V------------------->       V---> ...
 *
 */
static void
computeWAET(EdgeTableEntry* AET)
{
    register EdgeTableEntry *pWETE;
    register int inside = 1;
    register int isInside = 0;

    AET->nextWETE = NULL;
    pWETE = AET;
    AET = AET->next;
    while (AET)
    {
        if (AET->ClockWise)
            isInside++;
        else
            isInside--;

        if ((!inside && !isInside) ||
            ( inside &&  isInside))
        {
            pWETE->nextWETE = AET;
            pWETE = AET;
            inside = !inside;
        }
        AET = AET->next;
    }
    pWETE->nextWETE = NULL;
}
/*
 *     InsertionSort
 *
 *     Just a simple insertion sort using
 *     pointers and back pointers to sort the Active
 *     Edge Table.
 *
 */

static int
insertionSort(EdgeTableEntry* AET)
{
    register EdgeTableEntry *pETEchase;
    register EdgeTableEntry *pETEinsert;
    register EdgeTableEntry *pETEchaseBackTMP;
    register int changed = 0;

    AET = AET->next;
    while (AET)
    {
        pETEinsert = AET;
        pETEchase = AET;
        while (pETEchase->back->bres.minor > AET->bres.minor)
            pETEchase = pETEchase->back;

        AET = AET->next;
        if (pETEchase != pETEinsert)
        {
            pETEchaseBackTMP = pETEchase->back;
            pETEinsert->back->next = AET;
            if (AET)
                AET->back = pETEinsert->back;
            pETEinsert->next = pETEchase;
            pETEchase->back->next = pETEinsert;
            pETEchase->back = pETEinsert;
            pETEinsert->back = pETEchaseBackTMP;
            changed = 1;
        }
    }
    return(changed);
}
/*
 *     Clean up our act.
 */
static void
freeStorage(ScanLineListBlock* pSLLBlock)
{
    register ScanLineListBlock   *tmpSLLBlock;

    while (pSLLBlock)
    {
        tmpSLLBlock = pSLLBlock->next;
        delete pSLLBlock;
        pSLLBlock = tmpSLLBlock;
    }
}
