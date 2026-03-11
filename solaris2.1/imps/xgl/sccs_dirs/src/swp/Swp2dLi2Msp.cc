/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi2Msp.cc	1.15	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h" 
#include "Swp2dLRend.h"

static Xgl_boolean
fillConvexPoly(Xgli_span_list_2d*, Xgl_usgn32, Xgl_pt_i2d*, XglItfMgr2d*, 
	       const Xgl_color*, Xgl_boolean);

int XglSwpCtx2dDef::li2MultiSimplePolygon(XglPrimData* pd,
                                          Xgl_boolean  do_retained)
{
    XglLevel* level = pd->getCurrentLevelData();

    Xgli_point_list*     pl = level->getPointLists();
    Xgli_facet_list*     fl = level->getFacetList();
    Xgl_usgn32           npl = level->getNumPointLists();
    Xgl_usgn32           npts;
    Xgl_usgn32           step = pl->geom_ptr.step_size;
    Xgl_pt_i2d*          p;
    Xgl_surf_fill_style  fstyle;
    Xgl_surf_color_sel   cs;

    if (npl == 0)
        return(1);
 
    fstyle = ctx->getSurfFrontFillStyle();
    if(fstyle == XGL_SURF_FILL_HOLLOW) {
        Xgl_surf_color_sel cs = ctx->getSurfFrontColorSelector();

        pd->setProcessFlags(XGLI_CLOSE_FLAG);
        if((cs == XGL_SURF_COLOR_FACET || cs == XGL_SURF_COLOR_VERTEX_ILLUM_DEP)
			&& fl && (fl->facet_type & XGL_F__CLR)) {
            const Xgl_color front_color = ctx->getSurfFrontColor();
            Xgl_color* facet_color = (Xgl_color*) fl->color_ptr.base_ptr;
            Xgl_usgn32  cstep = fl->color_ptr.step_size;
	    Xgli_point_list*  base_pl = pl;

	    // set Surf Front color to facet color, process one facet at a time
            pd->saveLevel();
            level->setNumPointLists(1);
	    for(Xgl_usgn32 i = 0; i < npl; i++) { 
                ctx->setSurfFrontColor(*facet_color);
                ctx->assignCurStrokeAsSurfFront();
                level->setPointLists(base_pl+i);
                itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
		XGLI_INCR(facet_color, Xgl_color*, cstep);
            }
            ctx->setSurfFrontColor(front_color);
            level->setNumPointLists(npl);
            level->setPointLists(base_pl);
            pd->restoreLevel();
        }
	else {
            ctx->assignCurStrokeAsSurfFront();
            itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
	}
	pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
    }
    else if (fstyle == XGL_SURF_FILL_EMPTY) {}
    else {
	Xgli_api_data* api = pd->getApiData();

	if(api->flags & XGL_FACET_FLAG_SHAPE_CONVEX) {

            Xgli_span_control_2d span_control;
            Xgl_interior_rule fr = ctx->getSurfInteriorRule();
 
            span_control.fill_style_info.fill_style = fstyle;
	    if(fstyle != XGL_SURF_FILL_SOLID) {
                span_control.fill_style_info.fill_raster = 
						ctx->getSurfFrontFpat();
                span_control.fill_style_info.offset = 
						ctx->getSurfFrontFpatPosition();
	    }
 
            itfMgr->li3SetSpanControl(span_control);
 
            // setting the correct color according to the color selector
	    const Xgl_color *spancolor; 
            if((cs=ctx->getSurfFrontColorSelector()) == XGL_SURF_COLOR_CONTEXT)
	    {
		spancolor = &(ctx->getSurfFrontColor());
            }
            else if((cs == XGL_SURF_COLOR_FACET || 
		     cs == XGL_SURF_COLOR_VERTEX_ILLUM_DEP) &&
                     fl && (fl->facet_type & XGL_F__CLR)) {
		spancolor = (const Xgl_color*)fl->color_ptr.base_ptr;
            }
            else if(pl->pt_type & XGL__CLR) {
		spancolor =  (const Xgl_color*)pl->color_ptr.base_ptr;
            }
	    else 
		spancolor = &(ctx->getSurfFrontColor());

	    for(int i = 0; i < npl; i++, pl++) {
	        p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
		npts = pl->current_num_points;
		spanList.num_spans = 0;
                fillConvexPoly(&spanList, npts, p, itfMgr, spancolor, 
			       do_retained);
	    }
	}
	else {
	    if(npl == 1)
	        li2GeneralPolygon(pd, do_retained);
	    else {
		Xgli_point_list*         base_pl     = pl;

		pd->saveLevel();

		level->setNumPointLists(1);
                if((cs == XGL_SURF_COLOR_FACET || 
		    cs == XGL_SURF_COLOR_VERTEX_ILLUM_DEP) && 
                    fl && (fl->facet_type & XGL_F__CLR)) {
		    Xgl_usgn32  cstep = fl->color_ptr.step_size; 
		    char*	cbase = (char*)fl->color_ptr.base_ptr;
		    for(Xgl_usgn32 i = 0; i < npl; i++) {
			level->setPointLists(base_pl+i);
			fl->color_ptr.base_ptr = (void*)(cbase + i * cstep);
	                li2GeneralPolygon(pd, do_retained);
		    }
		    fl->color_ptr.base_ptr = cbase;
		}
		else {
		    for(Xgl_usgn32 i = 0; i < npl; i++) {
			level->setPointLists(base_pl+i);
	                li2GeneralPolygon(pd, do_retained);
		    }
		}
		level->setNumPointLists(npl);
		level->setPointLists(base_pl);
		pd->restoreLevel();
	    }
	}
    }

    // handle edges if edge is on
    if(ctx->getSurfEdgeFlag()) {
        ctx->assignCurStrokeAsEdge();
	pd->setProcessFlags(XGLI_CLOSE_FLAG);
        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
	pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
    }

    return(1);
}

/*
 *     Find the index of the point with the smallest y.
 */
static int
getPolyYBounds(Xgl_pt_i2d* pts, Xgl_usgn32 n, Xgl_usgn32* by, Xgl_usgn32* ty)
{
    register Xgl_pt_i2d* ptMin;
    Xgl_usgn32 ymin, ymax;
    Xgl_pt_i2d* ptsStart = pts;

    ptMin = pts;
    ymin = ymax = (pts++)->y;

    while (--n > 0) {
        if (pts->y < ymin)
        {
            ptMin = pts;
            ymin = pts->y;
        }
        if(pts->y > ymax)
            ymax = pts->y;

        pts++;
    }

    *by = ymin;
    *ty = ymax;
    return(ptMin-ptsStart);
}

static Xgl_boolean
fillConvexPoly(Xgli_span_list_2d* sl, Xgl_usgn32 count, Xgl_pt_i2d* ptsIn,
	       XglItfMgr2d* itfMgr, const Xgl_color* scolor, 
	       Xgl_boolean do_retained)
{
    register int xl, xr;        /* x vals of left and right edges */
    register int dl, dr;        /* decision variables             */
    register int ml, m1l;       /* left edge slope and slope+1    */
    int mr, m1r;                /* right edge slope and slope+1   */
    int incr1l, incr2l;         /* left edge error increments     */
    int incr1r, incr2r;         /* right edge error increments    */
    int dy;                     /* delta y                        */
    int left, right;            /* indices to first endpoints     */
    int nextleft, nextright;    /* indices to second endpoints    */
    int imin;                   /* index of smallest vertex (in y) */
    Xgl_usgn32 i;               /* loop counter                   */
    Xgl_usgn32 y;               /* current scanline               */
    Xgl_usgn32 ymin;            /* y-extents of polygon            */
    Xgl_usgn32 ymax;

    /*
     *  find leftx, bottomy, rightx, topy, and the index
     *  of bottomy. Also translate the points.
     */
    imin = getPolyYBounds(ptsIn, count, &ymin, &ymax);

    dy = (int)(ymax - ymin + 1);
    if ((count < 3) || (dy < 0))
        return(TRUE);

    nextleft = nextright = imin;
    y = ptsIn[nextleft].y;

    /*
     *  loop through all edges of the polygon
     */
    do {
        /*
         *  add a left edge if we need to
         */
        if (ptsIn[nextleft].y == y) {
            left = nextleft;

            /*
             *  find the next edge, considering the end
             *  conditions of the array.
             */
            nextleft++;
            if (nextleft >= count)
                nextleft = 0;

            /*
             *  now compute all of the random information
             *  needed to run the iterative algorithm.
             */
            BRESINITPGON((int)(ptsIn[nextleft].y)-(int)(ptsIn[left].y),
                         (int)(ptsIn[left].x),(int)(ptsIn[nextleft].x),
                         xl, dl, ml, m1l, incr1l, incr2l);
        }

        /*
         *  add a right edge if we need to
         */
        if (ptsIn[nextright].y == y) {
            right = nextright;

            /*
             *  find the next edge, considering the end
             *  conditions of the array.
             */
            nextright--;
            if (nextright < 0)
                nextright = (int)count-1;

            /*
             *  now compute all of the random information
             *  needed to run the iterative algorithm.
             */
            BRESINITPGON((int)(ptsIn[nextright].y)-(int)(ptsIn[right].y),
                         (int)(ptsIn[right].x),(int)(ptsIn[nextright].x),
                         xr, dr, mr, m1r, incr1r, incr2r);
        }

        /*
         *  generate scans to fill while we still have
         *  a right edge as well as a left edge.
         */
        i = XGLI_MIN(ptsIn[nextleft].y, ptsIn[nextright].y) - y;
        /* in case we're called with non-convex polygon */
	if(sl->num_spans >= SWP_MAX_SPAN - i) {
            itfMgr->li3MultiSpan(sl, scolor, do_retained);
            sl->num_spans = 0;
	}

	if(i < SWP_MAX_SPAN)
            while (i-- > 0) {
	        sl->spans[sl->num_spans].y_start = y;
	        sl->spans[sl->num_spans].x_start = xl;
	        sl->spans[sl->num_spans].num_x = (xl < xr)?(xr - xl):(xl - xr);
	        sl->spans[sl->num_spans].x_delta = 1;
	        sl->num_spans++;
                y++;

                /* increment down the edges */
                BRESINCRPGON(dl, xl, ml, m1l, incr1l, incr2l);
                BRESINCRPGON(dr, xr, mr, m1r, incr1r, incr2r);
            }
	else
            while (i-- > 0) {
        	if(sl->num_spans == SWP_MAX_SPAN) {
            	    itfMgr->li3MultiSpan(sl, scolor, do_retained);
            	    sl->num_spans = 0;
        	}
                sl->spans[sl->num_spans].y_start = y;
                sl->spans[sl->num_spans].x_start = xl;
                sl->spans[sl->num_spans].num_x = (xl < xr)?(xr - xl):(xl - xr);
                sl->spans[sl->num_spans].x_delta = 1;
                sl->num_spans++;
                y++;
 
                /* increment down the edges */
                BRESINCRPGON(dl, xl, ml, m1l, incr1l, incr2l);
                BRESINCRPGON(dr, xr, mr, m1r, incr1r, incr2r);
            }  
    }  while (y != ymax);

    if(sl->num_spans > 0) {
            itfMgr->li3MultiSpan(sl, scolor, do_retained);
            sl->num_spans = 0;
    }

    return(TRUE);
}

