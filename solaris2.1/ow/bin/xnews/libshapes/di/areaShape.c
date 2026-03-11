#ident	"@(#)areaShape.c	23.7 91/08/19 LIBSHAPES_DI SMI"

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


#ifndef	NEWSHAPE
/****
 *
 *       @@@   @@@@   @@@@@   @@@   @@@  @   @  @@@  @@@@   @@@@@
 *      @   @  @   @  @      @   @ @     @   @ @   @ @   @  @
 *      @@@@@  @@@@   @@@@   @@@@@  @@@  @@@@@ @@@@@ @@@@   @@@@
 *      @   @  @  @   @      @   @     @ @   @ @   @ @      @
 *      @   @  @   @  @@@@@  @   @  @@@  @   @ @   @ @      @@@@@
 *
 *	Generate shape from edge table clipped to single rectangle
 *
 *	The following routines are found in this file:
 *
 *	sh_fb_A2Ds - create, clip and render a filled region.
 *	sh_fb_Area_Shape - create or render a complex region from
 *			   an edge table description.
 *	sh_fb_Quad_Shape - create or render a quadrilateral from
 *			   an edge table description.
 *	sh_fb_Triangle_Shape - create or render a triangle from
 *			   an edge table description.
 *
 ****/
#include "di/shapes.h"
#include "sh_class.h"
#include "sh_SHAPE.h"
#include "sh_RAS.h"
#include "di/fb_render.h"

typedef	SHAPE	(*SHAPE_FUNC)();

/*
 * STATICS
 */
extern	int	sh_shape_dbg;		/* debug flag */

/****
 *
 * sh_fb_A2Ds(ras, et)
 * Renders a curved area into a SHAPE object and clips it against the
 * raster clip area for the generic frame buffer device.
 *
 ****/
void
sh_fb_A2Ds(ras, et)
/*    --needs--			 */
    FAST RASTER ras;		/* raster to draw into */
    POLY_EDGE  *et;
{
/*    --calls--			 */
    local SHAPE sh_fb_Area_Shape();

/*    --uses--			 */
    extern SHAPE sh_shape_temp1;
    SHAPE       areashape;


    if (!(areashape = sh_fb_Area_Shape(NULL, et, FB_area_style)))
	return;
    RenderShape(ras, FB_attrs, Intersect_Shape(areashape,
			  &(ras->ras_clip_shape), sh_shape_temp1));
    Destroy_Shape(areashape);
}

/****
 *
 * sh_fb_Q2Ds(ras, et)
 * Renders a quadrilateral area into a SHAPE object and clips it against the
 * raster clip area for the generic frame buffer device.
 *
 ****/
void
sh_fb_Q2Ds(ras, et)
/*    --needs--			 */
    FAST RASTER ras;		/* raster to draw into */
    POLY_EDGE  *et;
{
/*    --calls--			 */
    local SHAPE sh_fb_Quad_Shape();

/*    --uses--			 */
    extern SHAPE sh_shape_temp1;
    SHAPE       areashape;


    if (!(areashape = sh_fb_Quad_Shape(NULL, et, FB_area_style)))
	return;
    RenderShape(ras, FB_attrs, Intersect_Shape(areashape,
			   &(ras->ras_clip_shape), sh_shape_temp1));
    Destroy_Shape(areashape);
}

/****
 *
 * sh_fb_T2Ds(ras, et)
 * Renders a triangular area into a SHAPE object and clips it against the
 * raster clip area for the generic frame buffer device.
 *
 ****/
void
sh_fb_T2Ds(ras, et)
/*    --needs--			 */
    FAST RASTER ras;		/* raster to draw into */
    POLY_EDGE  *et;
{
/*    --calls--			 */
    local SHAPE sh_fb_Triangle_Shape();

/*    --uses--			 */
    extern SHAPE sh_shape_temp1;
    SHAPE       areashape;


    if (!(areashape = sh_fb_Triangle_Shape(NULL, et, FB_area_style)))
	return;
    RenderShape(ras, FB_attrs, Intersect_Shape(areashape,
			  &(ras->ras_clip_shape), sh_shape_temp1));
    Destroy_Shape(areashape);
}

/****
 *
 * (void) sh_fb_Area_Shape(raster, et)
 * (SHAPE) sh_fb_Area_Shape(NULL, et, area_style)
 *
 * Two calling conventions: the first will generate the shape, render it,
 * destroy it and return. The second will use the "area_style" argument
 * to determine how to construct the shape. It returns the SHAPE object;
 * no rendering is done.
 *
 * Generate shape from edge table clipped to single rectangle. The shape/
 * area is defined by nbnds boundaries.  Each boundary is a list of 2-D
 * points, where npts[i] is the number of points in the ith boundary.  This
 * routine joins the last point and the first point to close each boundary.
 * See Foley and Van Dam "Fundamentals Of Interactive Computer Graphics" pg
 * 459 for algorithm description.  Pixels on the boundary are painted if at
 * the left edge but not painted if at the right edge.  Thus areas fit
 * together with no overlap of pixels and no gaps between their edges.
 *
 * Note: Very thin areas and zero width bridges will disappear, since we are
 * not doing any antialiasing.
 *
 * Unrotated rectangles are special cased.  All triangles, slightly rotated
 * rectangles, and things like circles, unrotated ellipses, and many other
 * two edge active areas with single x-spans are also special cased.
 *
 * Polygons are scanned downwards.  Edge stepping code is designed to match
 * code used in vector drawing.  Unlike vector code, it is not necessary for
 * special bresenham error balancing if edge is clipped since clipping occurs
 * in the code which paints scanlines.
 *
 * Octants are the four octants below horizontal and are numbered clockwise.
 *
 * If raster is set the area is clipped against the raster clip shape
 * which is expected to be a single rectangle and then filled, otherwise
 * the area is clipped against the maximum and minimum limits of shapes and
 * the resulting shape is compressed and returned without filling.
 *
 * Optimizations
 *
 * 	As the polygon edge structure is initialized for each edge in the
 * area, information is accumulated which can later be used for performance
 * gains during edge processing.
 *
 * 	The simplest form of information obtained is just a count of edge
 * types.  Counts are accumulated for the number of horizontal edges, the
 * number of vertical edges, the number of curved edges, and the total number
 * of edges (not including horizontal edges).  When edge processing begins
 * if the number of vertical edges is equal to the total number of edges then
 * the edge processing code need not scan convert each scanline, it can instead
 * assume the area is made up of 1 or more rectangles and can easily calculate
 * where old edges end and new edges begin along the y axis and skip the
 * scanlines between those.  It is also easy to special case the single
 * rectangle case if the number of vertical edges is equal to the total
 * number of edges and the total number of edges is 2.
 *
 *	Other edge processing simplifications can be made if it is know that
 * the area is "two edge active", i.e., there are never more than two active
 * edges per scanline.
 *
 ****/
SHAPE
sh_fb_Area_Shape(raster, et, area_style)
    RASTER      raster;
    POLY_EDGE  *et;
    CTX_area_style area_style;
{
    extern SHAPE sh_shape_temp2;
    POLY_EDGE   aet[1];		/* active edge table */
    FAST POLY_EDGE *p1,
               *p2,
               *pet,
               *paet;
    Sgn32       temp;
    Unsgn32     num_edges = 0;
    Unsgn32     num_vert_edges = 0;
    Unsgn32     num_horiz_edges = 0;
    Unsgn32     num_curved_edges = 0;
    Unsgn32     ydir_changes = 0;
    Sgn32       xmin = SH_XMAX,	/* total area bounding box */
                ymin = SH_YMAX,
                xmax = SH_XMIN,
                ymax = SH_YMIN;


    {				/* Start of edge initialization code block */

	FAST Sgn32  dx,
	            dy;
	Sgn32       ftmp;

	Sgn32       prev_ydir = 0;

	/* Initialize the edge values */
	p1 = et[0].nxt;
	p2 = et;

	while (p1) {		/* convert floats to integers */
	    if ((p1->edge_type == LINE_EDGE_TYPE) ||
		    (p1->edge_type == LINE_EDGE_TYPE_FLT)) {

		if (p1->edge_type & EDGE_TYPE_FLT) {
		    p1->edge_type &= ~EDGE_TYPE_FLT;
		    p1->xstart.i = p1->xstart.f;
		    p1->ystart.i = p1->ystart.f;
		    p1->xend.i = p1->xend.f;
		    p1->yend.i = p1->yend.f;
		} else {	/* convert fracts to integers */
		    p1->xstart.i = lfloorfr(p1->xstart.i);
		    p1->ystart.i = lfloorfr(p1->ystart.i);
		    p1->xend.i = lfloorfr(p1->xend.i);
		    p1->yend.i = lfloorfr(p1->yend.i);
		}

		/* discard horizontal edges */
		if ((dy = (p1->yend.i - p1->ystart.i)) == 0) {
		    num_horiz_edges++;
		    p1 = p2->nxt = p1->nxt;
		    continue;
		}
		/* For all edges y min must be lowest */
		if (dy < 0) {	/* if edge decreases in y */
		    dy = -dy;
		    swap_coord(p1->xstart.i, p1->xend.i, temp);
		    swap_coord(p1->ystart.i, p1->yend.i, temp);
		    p1->direction = EDGE_DECREASES;
		    if (p1->direction != prev_ydir) {	/* if there is a
							 * previous edge */
			if (p2 != et) {
			    ydir_changes++;

			}
			prev_ydir = p1->direction;
		    } else /* if discontinuous in y */
			if ((p2 != et) && (p1->yend.i != p2->ystart.i))
			    ydir_changes++;
		} else {
		    p1->direction = EDGE_INCREASES;
		    if (p1->direction != prev_ydir) {	/* if there is a
							 * previous edge */
			if (p2 != et) {
			    ydir_changes++;

			}
			prev_ydir = p1->direction;
		    } else /* if discontinuous in y */
			if ((p2 != et) && (p1->ystart.i != p2->yend.i))
			    ydir_changes++;
		}
		if (p1->ystart.i < ymin)
		    ymin = p1->ystart.i;
		if (p1->yend.i > ymax)
		    ymax = p1->yend.i;
		if ((dx = (p1->xend.i - p1->xstart.i)) >= 0) {
		    if (dx == 0)
			num_vert_edges++;
		    if (dy > dx)			/* octant 2 */
			p1->edge.line_2d.in1 = p1->edge.line_2d.in2 = 0;
		    else {				/* octant 1 */
			p1->edge.line_2d.in1 =
			    p1->edge.line_2d.in2 = (dx / dy);
			dx %= dy;
		    }
		    p1->edge.line_2d.in2 += 1;
		    p1->edge.line_2d.in3 = p1->edge.line_2d.in4 =
			p1->edge.line_2d.breserr = dx;
		    p1->edge.line_2d.breserr -= 1;
		    p1->edge.line_2d.in4 -= dy;
		} else {
		    dx = -dx;
		    if (dy > dx)			/* octant 3 */
			p1->edge.line_2d.in1 = p1->edge.line_2d.in2 = 0;
		    else {				/* octant 4 */
			p1->edge.line_2d.in1 =
			    p1->edge.line_2d.in2 = -(dx / dy);
			dx %= dy;
		    }
		    p1->edge.line_2d.in2 -= 1;
		    p1->edge.line_2d.in3 = dx;
		    p1->edge.line_2d.in4 =
			p1->edge.line_2d.breserr = dx - dy;
		}
		/*
		 * Find x extremes for line edges
		 */
		if (p1->xstart.i < xmin)
		  xmin = p1->xstart.i;
		if (p1->xend.i > xmax)
		  xmax = p1->xend.i;
		if (p1->xend.i < xmin)
		  xmin = p1->xend.i;
		if (p1->xstart.i > xmax)
		  xmax = p1->xstart.i;
	    } else {		/* have curved edge */
		SHAPE       shape;

		if (p1->edge_type & CURVE_EDGE_TYPE)
		    /* Create pixel description of curve */
		    sh_fb_edge_curve_2d(raster, p1);

		shape = p1->edge.curve_2d.shape;

		/*
		 * Convert to integer for poly scan (middle control points are
		 * no longer used)
		 */
		p1->xstart.i = lfloorfr(p1->xstart.i);
		p1->ystart.i = lfloorfr(p1->ystart.i);
		p1->xend.i = lfloorfr(p1->xend.i);
		p1->yend.i = lfloorfr(p1->yend.i);

		/* discard horizontal edges */
		if ((dy = (p1->yend.i - p1->ystart.i)) == 0) {
		    num_horiz_edges++;
		    if (shape)
			Destroy_Shape(shape);
		    p1 = p2->nxt = p1->nxt;
		    continue;
		}
		num_curved_edges++;
		if (dy < 0) {	/* if edge decreases in y */
		    dy = -dy;
		    swap_coord(p1->xstart.i, p1->xend.i, temp);
		    swap_coord(p1->ystart.i, p1->yend.i, temp);
		    p1->direction = EDGE_DECREASES;
		    if (p1->direction != prev_ydir) {	/* if there is a
							 * previous edge */
			if (p2 != et) {
			    ydir_changes++;

			}
			prev_ydir = p1->direction;
		    } else
			 /* if discontinuous in y */ 
			if ((p2 != et) && (p1->yend.i != p2->ystart.i))
			  ydir_changes++;
		} else {	/* edge increases in y */
		    p1->direction = EDGE_INCREASES;
		    if (p1->direction != prev_ydir) {	/* if there is a
							 * previous edge */
			if (p2 != et) {
			    ydir_changes++;

			}
			prev_ydir = p1->direction;
		    } else
			 /* if discontinuous in y */ 
			if ((p2 != et) && (p1->ystart.i != p2->yend.i))
			  ydir_changes++;
		}

		/* Find X & Y extremas */
		if ((ftmp = shape->SHAPE_XMIN) < xmin)
		  xmin = ftmp;
		if ((ftmp = shape->SHAPE_XMAX) > xmax)
		  xmax = ftmp;
		if ((ftmp = shape->SHAPE_YMIN) < ymin)
		  ymin = ftmp;
		if ((ftmp = shape->SHAPE_YMAX) > ymax)
		  ymax = ftmp;

		/* y_ptr points to currently active scanline */
		p1->edge.curve_2d.y_ptr = Get_Shape(shape, shape_data) + 2;
		p1->xstart.i =
	      (*p1->edge.curve_2d.y_ptr + *(p1->edge.curve_2d.y_ptr + 1)) >> 1;
		if (*(p1->edge.curve_2d.y_ptr) <= *(p1->edge.curve_2d.y_ptr+5))
		    p1->xend.i = p1->xstart.i + 1;
		else
		    p1->xend.i = p1->xstart.i - 1;
		p1->edge.curve_2d.y_ptr += 5;
	    }

	    num_edges++;
	    p2 = p1;
	    p1 = p1->nxt;
	}


	/* If edge list is empty, area disappears: signal no edges left */
	if (!(et[0].nxt)) {
	    Clear_Et(FB_et);
	    return (NULL);
	}
    }				/* End of edge initialization code block */


    {				/* Start of edge processing code block */
	FAST ENTRY *sh_ptr,
	           *mark_sh_ptr;
	FAST Sgn32  lft_x,
	            rht_x;
	FAST Sgn32  lft_clip,
	            rht_clip;
	Sgn32       top_clip,
	            btm_clip;
	FAST Sgn32  winding_num;
	FAST Sgn32  cury;
	FAST Sgn32  next_y;
	Unsgn32     fill_evenodd;
	Unsgn32     x_clip_required = 0;	/* assume no clipping until
						 * set */
	Sgn32       ysize,
	            alloc_size;
	SHAPE       shape;
	Unsgn32     two_edge_active = 0;

	if (raster)
	    fill_evenodd = (Sgn32) FB_area_style & CTX_FILL_EVENODD;
	else
	    fill_evenodd = area_style;

	/*
	 * Determine if clipping is required. Clipping is required when area
	 * is being filled and bounding box overlaps the raster clip shape
	 * rectangle. The area is rejected if the bounding box is found to lie
	 * totally outside of the raster clip rectangle and clipping overhead
	 * is disabled if the area bounding box lies homogeneously within the
	 * clip rectangle.
	 */

	if (raster) {		/* if filling an area */
	    top_clip = raster->ras_clip_shape.SHAPE_YMIN;
	    btm_clip = raster->ras_clip_shape.SHAPE_YMAX;
	    lft_clip = raster->ras_clip_shape.SHAPE_XMIN;
	    rht_clip = raster->ras_clip_shape.SHAPE_XMAX;

	    if ((xmin >= rht_clip) || (xmax < lft_clip))
		goto clean_up;
	    if ((ymin >= btm_clip) || (ymax < top_clip))
		goto clean_up;
	    if (xmin < lft_clip)
		x_clip_required++;
	    if (xmax > rht_clip)
		x_clip_required++;
	} else {		/* if producing a shape *//* if producing a
				 * shape */
	    top_clip = SH_YMIN;
	    btm_clip = SH_YMAX;
	    lft_clip = SH_XMIN;
	    rht_clip = SH_XMAX;
	}

	/* check for single perfect rectangle */
	if ((num_edges == 2) && (num_vert_edges == 2)) {
	    if (xmin < lft_clip)
		xmin = lft_clip;
	    if (xmax > rht_clip)
		xmax = rht_clip;
	    if (ymin < top_clip)
		ymin = top_clip;
	    if (ymax > btm_clip)
		ymax = btm_clip;
	    /* do not fill last scanline, reject if 1 scanline high */
	    if (!(ymax - ymin)) {
		Clear_Et(FB_et);
		return(NULL);
	    }
	    /* do not fill rightmost pixel, reject if 1 pixel wide */
	    if (!(xmax - xmin))
		goto clean_up;
	    if (raster) {	/* if filling an area */
		if (!Size_Shape(sh_shape_temp2, SHAPE_RECT_SIZE))
		    goto clean_up;	/* OOM OK */
		shape = sh_shape_temp2;
	    } else {		/* if generating a shape */
		if (!(shape = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)))
		    goto clean_up;	/* not enough memory */ /* OOM OK */
	    }
	    shape->SHAPE_XMIN = xmin;	/* X min */
	    shape->SHAPE_YMIN = ymin;	/* Y min */
	    shape->SHAPE_XMAX = xmax;	/* X max */
	    shape->SHAPE_YMAX = ymax;	/* Y max */
	    shape->shape_flags = 0;
	    if (raster) {	/* if filling an area */
		RenderShape(raster, FB_attrs, shape);
		Clear_Et(FB_et);
		return(NULL);
	    } else {
		Clear_Et(FB_et);
		return (shape);
	    }
	}
	/*
	 * if there was only one minimum y and one maximum y assume no
	 * scanline has more than one x span.
	 */

	two_edge_active = ydir_changes <= 2 && num_vert_edges != num_edges;

	/*
	 * Initialize the header block for the shape to be built. Initialize
	 * the shape to the maximum possible size for Y range and number of
	 * edges unless only vertical edges.
	 */

	if ((ysize = ymax - ymin) > (btm_clip - top_clip))
	    ysize = btm_clip - top_clip;

#ifdef	NEWSPLATE
	alloc_size = sizeof(ENTRY) * ((3 + 1 + ydir_changes) * ysize + 1);
#else
	if (num_vert_edges == num_edges)
	    alloc_size = sizeof(ENTRY)*((3 + num_edges)*(num_edges - 1)+1);
	else
	    alloc_size = sizeof(ENTRY) * ((3 + num_edges) * ysize + 1);
#endif	/* NEWSPLATE */

	if (raster) {		/* if filling an area */
	    if (!Size_Shape(sh_shape_temp2, alloc_size))
		goto clean_up;	/* not enough memory */ /* OOM OK */
	    shape = sh_shape_temp2;
	} else {		/* if producing a shape */
	    if (!(shape = Temp_Shape(SHAPE_FIXSIZE, alloc_size)))
		goto clean_up;	/* not enough memory */ /* OOM OK */
	}

	shape->SHAPE_XMIN = (xmin >= lft_clip) ? xmin : lft_clip;
	shape->SHAPE_YMIN = (ymin >= top_clip) ? ymin : top_clip;
	shape->SHAPE_XMAX = (xmax <= rht_clip) ? xmax : rht_clip;
	shape->SHAPE_YMAX = (ymax <= btm_clip) ? ymax : btm_clip;
	shape->shape_flags = 0;
	/* Get pointer to start of data area */
	sh_ptr = Get_Shape(shape, shape_data);
	/*
	 * Sort edge table on y, and on x within a y bucket. 
	 * Simply re-insert items that are out of order.
	 * 
	 */
	{
	    POLY_EDGE **hptr, *head, *cp, *tmp, *prev;
	    hptr = &et->nxt; /* First entry is a dummy */
	    head = *hptr;
	    if (head && head->nxt) { /* Need at least two items to sort */
		prev = head; 
		cp = head->nxt;
		while (cp) { /* Travese list */
		    if ((cp->ystart.i < prev->ystart.i) ||
			((cp->ystart.i == prev->ystart.i) &&
			(cp->xstart.i < prev->xstart.i))) {
			/* Re-insert cp starting at beginning of list. */
			for (hptr=&(et->nxt);
			     ((cp->ystart.i > (*hptr)->ystart.i) ||
			     ((cp->ystart.i == (*hptr)->ystart.i) &&
			     (cp->xstart.i >= (*hptr)->xstart.i)));
			     hptr = &((*hptr)->nxt)) {
			    ; /* Just traverse to insertion point */
			}
			tmp = *hptr;
			*hptr = cp;
			prev->nxt = cp->nxt; /* remove from old position */
			cp->nxt = tmp;
			cp = prev->nxt;
		    } else {    /* In order already */
			prev = cp;
			cp = cp->nxt;
		    }
		}
	    }
	}

	/* ready to scan convert */
	pet = et[0].nxt;	/* pet points to first active edge */
	paet = aet;		/* paet points to Active Edge Table */
	paet->nxt = NULL;	/* Init aet to empty */
	cury = pet->ystart.i;	/* Initialize starting y */


	/*
	 * VERTICAL EDGES ONLY In this case we needn't worry about: bresenham
	 * stepping resorting edges in active edge table with each Still need
	 * to worry about clipping fill rules.
	 */

	/* Check for the vertical case again */
	if (num_vert_edges == num_edges) {
	    do {		/* Repeat til aet & et are empty */
		/*
		 * Get current edges out of edge table (et) and put in active
		 * edge table (aet).
		 */
		p1 = paet;
		while (pet && cury >= pet->ystart.i) {
		    while ((p1->nxt)
			    && (p1->nxt->xstart.i < pet->xstart.i))
			p1 = p1->nxt;
		    p2 = p1->nxt;
		    p1->nxt = pet;
		    pet = pet->nxt;
		    p1->nxt->nxt = p2;
		}
		/*
		 * We can figure next cur_y for shapes by location of either
		 * the next segment, or the minimum of the currently active
		 * yend's.
		 */
		p1 = paet;
		next_y = (pet) ? pet->ystart.i : p1->nxt->yend.i;
		while (p1->nxt) {
		    if (next_y > p1->nxt->yend.i)
			next_y = p1->nxt->yend.i;
		    p1 = p1->nxt;
		}

		/*
		 * do set up for y clipping
		 */
		if (cury < top_clip) {
		    if (next_y <= top_clip) {	/* rect is all above */
			goto next_vert_scan;
		    } else if (next_y > btm_clip) { /* rect spans top to bot */
			cury = top_clip;
			next_y = btm_clip;
		    } else	/* rect straddles top border */
			cury = top_clip;
		} else		/* May straddle bottom; we assume cury <
				 * btm_clip */
		    next_y = (next_y > btm_clip) ? btm_clip : next_y;


		/*
		 * Generate the current (active) scanline segments. We are
		 * guaranteed that the edges come in pairs. Don't include
		 * scanlines outside clipping bound Note: this clipping is
		 * still insufficient for other than a rectanular clip area.
		 */

		*sh_ptr++ = (ENTRY) cury;
		*sh_ptr++ = (ENTRY) next_y;
		mark_sh_ptr = sh_ptr;
		if (fill_evenodd) {	/* use even-odd fill rule */
		    p1 = paet->nxt;
		    while (p1) {
			p2 = p1->nxt;
			/* clip span against borders */
			lft_x = (p1->xstart.i > lft_clip)
			    ? p1->xstart.i : lft_clip;
			rht_x = (p2->xstart.i < rht_clip)
			    ? p2->xstart.i : rht_clip;
			/*
			 * don't include rightmost pixel of scanline by
			 * convention
			 */
			if (lft_x < rht_x) {
			    *sh_ptr++ = (ENTRY) lft_x;
			    *sh_ptr++ = (ENTRY) rht_x;
			}
			p1 = p2->nxt;
		    }
		    if (sh_ptr == mark_sh_ptr)
			sh_ptr -= 2;
		    else
			*sh_ptr++ = X_EOL;
		} else {	/* non-zero winding # */
		    p1 = p2 = paet->nxt;
		    while (p1) {
			winding_num = p2->direction;
			while (p1->nxt && winding_num) {
			    p1 = p1->nxt;
			    winding_num += p1->direction;
			}
			/* clip span against borders */
			lft_x = (p2->xstart.i > lft_clip)
			    ? p2->xstart.i : lft_clip;
			rht_x = (p1->xstart.i < rht_clip)
			    ? p1->xstart.i : rht_clip;
			/*
			 * don't include rightmost pixel of scanline by
			 * convention
			 */
			if (lft_x < rht_x) {
			    *sh_ptr++ = (ENTRY) lft_x;
			    *sh_ptr++ = (ENTRY) rht_x;
			}
			p1 = p2 = p1->nxt;
		    }
		    if (sh_ptr == mark_sh_ptr)
			sh_ptr -= 2;
		    else
			*sh_ptr++ = X_EOL;
		}		/* end of non-zero winding # */

		/*
		 * Prepare for next scan line. If the current Y runs off the
		 * bottom of the raster, then we are done.
		 */
next_vert_scan:
		cury = next_y;
		if (cury >= btm_clip)
		    goto done;

		/* Remove active edges when cury >= ymax */
		p1 = paet;
		while (p1->nxt)
		    if (cury >= p1->nxt->yend.i) {
			if (p1->nxt->edge_type == SHAPE_EDGE_TYPE)
			    Destroy_Shape(p1->nxt->edge.curve_2d.shape);
			p1->nxt = p1->nxt->nxt;
		    } else
			p1 = p1->nxt;

	    } while (paet->nxt || pet);	/* end of loop thru edge table */

	    goto done;

	}
	/*
	 * TWO EDGE ACTIVE Optimized scan conversion for two edge active areas
	 */

	if (two_edge_active) {
	    /*
	     * Two edge active scan conversion, x clip required
	     */
	    if (x_clip_required) {
		do {		/* Repeat til aet & et are empty */
		    /*
		     * Get current edges out of edge table (et) and put in
		     * active edge table (aet).
		     */
		    p1 = paet;
		    while (pet && cury >= pet->ystart.i) {
			while ((p1->nxt)
				&& (p1->nxt->xstart.i < pet->xstart.i))
			    p1 = p1->nxt;
			if ((p1->nxt)
				&& (p1->nxt->xstart.i == pet->xstart.i)
				&& (p1->nxt->xend.i < pet->xend.i))
			    p1 = p1->nxt;
			p2 = p1->nxt;
			p1->nxt = pet;
			pet = pet->nxt;
			p1->nxt->nxt = p2;
		    }

		    /*
		     * Generate the current (active) scanline segments. We are
		     * guaranteed that the edges come in pairs. Don't include
		     * scanlines outside clipping bound Note: this clipping is
		     * still insufficient for other than a two edge active
		     * area.
		     */

		    p1 = paet->nxt;
		    p2 = p1->nxt;

		    if (cury >= top_clip) {
			/* clip span against borders */
redo_clipped:		lft_x = (p1->xstart.i > lft_clip)
			    ? p1->xstart.i : lft_clip;
			rht_x = (p2->xstart.i < rht_clip)
			    ? p2->xstart.i : rht_clip;
			/*
			 * don't include rightmost pixel of scanline by
			 * convention
			 */
			if (lft_x < rht_x) {
			    *sh_ptr++ = (ENTRY) cury;
			    *sh_ptr++ = (ENTRY) cury + 1;
			    *sh_ptr++ = (ENTRY) lft_x;
			    *sh_ptr++ = (ENTRY) rht_x;
			    *sh_ptr++ = X_EOL;
			}
			/*
			 * This resort is unfortunately necessary for
			 * triangles.
			 */
			else if (p1->xstart.i > p2->xstart.i) {
			    paet->nxt = p2;
			    p1->nxt = p2->nxt;
			    p2 = p1;
			    p1 = paet->nxt;
			    p1->nxt = p2;
			    goto redo_clipped;
			}
		    }
		    /*
		     * Prepare for next scan line.   If the current Y runs off
		     * the bottom of the raster, then we are done.
		     */

		    if (++cury >= btm_clip)
			goto done;

		    /* remove active edges when cury >= ymax */
		    /* update active edges in active edge table */
		    while (p2 != paet) {
			if (p2->edge_type == LINE_EDGE_TYPE) {
			    if (cury >= p2->yend.i)
				p1->nxt = p2->nxt;
			    else {
				if (p2->edge.line_2d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_2d.in2;
				    p2->edge.line_2d.breserr +=
					p2->edge.line_2d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_2d.in1;
				    p2->edge.line_2d.breserr +=
					p2->edge.line_2d.in3;
				}
			    }
			} else {
			    if (cury >= p2->yend.i) {
				Destroy_Shape(p2->edge.curve_2d.shape);
				p1->nxt = p2->nxt;
			    } else {
				p2->xstart.i =
				    (*p2->edge.curve_2d.y_ptr +
				        *(p2->edge.curve_2d.y_ptr + 1)) >> 1;
				p2->edge.curve_2d.y_ptr += 5;
			    }
			}
			p2 = p1;
			p1 = paet;
		    }
		} while (paet->nxt || pet);
	    } else {		/* if x clip not required */
		/*
		 * Two edge active scan conversion, x clip not required
		 */
		do {		/* Repeat til aet & et are empty */
		    /*
		     * Get current edges out of edge table (et) and put in
		     * active edge table (aet).
		     */
		    p1 = paet;
		    while (pet && cury >= pet->ystart.i) {
			while ((p1->nxt)
				&& (p1->nxt->xstart.i < pet->xstart.i))
			    p1 = p1->nxt;
			if ((p1->nxt)
				&& (p1->nxt->xstart.i == pet->xstart.i)
				&& (p1->nxt->xend.i < pet->xend.i))
			    p1 = p1->nxt;
			p2 = p1->nxt;
			p1->nxt = pet;
			pet = pet->nxt;
			p1->nxt->nxt = p2;
		    }

		    /*
		     * Generate the current (active) scanline segments. We are
		     * guaranteed that the edges come in pairs. Don't include
		     * scanlines outside clipping bound Note: this clipping is
		     * still insufficient for other than a two edge active
		     * area.
		     */

		    p1 = paet->nxt;
		    p2 = p1->nxt;

		    if (cury >= top_clip) {
			if (p1->xstart.i < p2->xstart.i) {
redo:			    *sh_ptr++ = (ENTRY) cury;
			    *sh_ptr++ = (ENTRY) cury + 1;
			    *sh_ptr++ = (ENTRY) p1->xstart.i;
			    *sh_ptr++ = (ENTRY) p2->xstart.i;
			    *sh_ptr++ = X_EOL;
			}
			/*
			 * This resort is unfortunately necessary for
			 * triangles.
			 */
			else if (p1->xstart.i > p2->xstart.i) {
			    paet->nxt = p2;
			    p1->nxt = p2->nxt;
			    p2 = p1;
			    p1 = paet->nxt;
			    p1->nxt = p2;
			    goto redo;
			}
		    }
		    /*
		     * Prepare for next scan line.   If the current Y runs off
		     * the bottom of the raster, then we are done.
		     */

		    if (++cury >= btm_clip)
			goto done;

		    /*
		     * remove active edges when cury >= ymax update active
		     * edges in active edge table
		     */
		    while (p2 != paet) {
			if (p2->edge_type == LINE_EDGE_TYPE) {
			    if (cury >= p2->yend.i)
				p1->nxt = p2->nxt;
			    else {
				if (p2->edge.line_2d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_2d.in2;
				    p2->edge.line_2d.breserr +=
				        p2->edge.line_2d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_2d.in1;
				    p2->edge.line_2d.breserr +=
					p2->edge.line_2d.in3;
				}
			    }
			} else {
			    if (cury >= p2->yend.i) {
				Destroy_Shape(p2->edge.curve_2d.shape);
				p1->nxt = p2->nxt;
			    } else {
				p2->xstart.i =
				    (*p2->edge.curve_2d.y_ptr +
					*(p2->edge.curve_2d.y_ptr + 1)) >> 1;
				p2->edge.curve_2d.y_ptr += 5;
			    }
			}
			p2 = p1;
			p1 = paet;
		    }
		} while (paet->nxt || pet);
	    }			/* end if x clip not required */
	} else {		/* if not two edge active */
	    /*
	     * GENERIC SCAN CONVERSION Always x clipped
	     */
	    do {		/* Repeat til aet & et are empty */
		/*
		 * Get current edges out of edge table (et) and put in active
		 * edge table (aet).
		 */
		p1 = paet;
		while (pet && cury >= pet->ystart.i) {
		    while ((p1->nxt)
			    && (p1->nxt->xstart.i < pet->xstart.i))
			p1 = p1->nxt;
		    p2 = p1->nxt;
		    p1->nxt = pet;
		    pet = pet->nxt;
		    p1->nxt->nxt = p2;
		}

		/*
		 * Generate the current (active) scanline segments. We are
		 * guaranteed that the edges come in pairs. Don't include
		 * scanlines outside clipping bound Note: this clipping is
		 * still insufficient for other than a rectanular clip area.
		 */

		if (cury >= top_clip) {
		    *sh_ptr++ = (ENTRY) cury;
		    *sh_ptr++ = (ENTRY) cury + 1;
		    mark_sh_ptr = sh_ptr;
		    if (fill_evenodd) {	/* use even-odd fill rule */
			p1 = paet->nxt;
			while (p1) {
			    p2 = p1->nxt;
			    /* clip span against borders */
			    lft_x = (p1->xstart.i > lft_clip)
				? p1->xstart.i : lft_clip;
			    rht_x = (p2->xstart.i < rht_clip)
				? p2->xstart.i : rht_clip;
			    /*
			     * don't include rightmost pixel of scanline by
			     * convention
			     */
			    if (lft_x < rht_x) {
				*sh_ptr++ = (ENTRY) lft_x;
				*sh_ptr++ = (ENTRY) rht_x;
			    }
			    p1 = p2->nxt;
			}
			if (sh_ptr == mark_sh_ptr)
			    sh_ptr -= 2;
			else
			    *sh_ptr++ = X_EOL;
		    } else {	/* use non-zero winding # */
			p1 = p2 = paet->nxt;
			while (p1) {
			    winding_num = p2->direction;
			    while (p1->nxt && winding_num) {
				p1 = p1->nxt;
				winding_num += p1->direction;
			    }
			    /* clip span against borders */
			    lft_x = (p2->xstart.i > lft_clip)
				? p2->xstart.i : lft_clip;
			    rht_x = (p1->xstart.i < rht_clip)
				? p1->xstart.i : rht_clip;
			    /*
			     * don't include rightmost pixel of scanline by
			     * convention
			     */
			    if (lft_x < rht_x) {
				*sh_ptr++ = (ENTRY) lft_x;
				*sh_ptr++ = (ENTRY) rht_x;
			    }
			    p1 = p2 = p1->nxt;
			}
			if (sh_ptr == mark_sh_ptr)
			    sh_ptr -= 2;
			else
			    *sh_ptr++ = X_EOL;
		    }
		}
		/*
		 * Prepare for next scan line.   If the current Y runs off the
		 * bottom of the raster, then we are done.
		 */

		if (++cury >= btm_clip)
		    goto done;

		/* Remove active edges when cury >= ymax */
		p1 = paet;
		while (p1->nxt)
		    if (cury >= p1->nxt->yend.i) {
			if (p1->nxt->edge_type == SHAPE_EDGE_TYPE)
			    Destroy_Shape(p1->nxt->edge.curve_2d.shape);
			p1->nxt = p1->nxt->nxt;
		    } else
			p1 = p1->nxt;

		/* update active edges in active edge table */
		p1 = paet;
		while (p1->nxt) {
		    p1 = p1->nxt;
		    if (p1->edge_type == LINE_EDGE_TYPE) {
			if (p1->edge.line_2d.breserr >= 0) {
			    p1->xstart.i += p1->edge.line_2d.in2;
			    p1->edge.line_2d.breserr += p1->edge.line_2d.in4;
			} else {
			    p1->xstart.i += p1->edge.line_2d.in1;
			    p1->edge.line_2d.breserr += p1->edge.line_2d.in3;
			}
		    } else {
			p1->xstart.i = (*p1->edge.curve_2d.y_ptr +
					 *(p1->edge.curve_2d.y_ptr + 1)) >> 1;
			p1->edge.curve_2d.y_ptr += 5;
		    }
		}

		/*
		 * Resort on > xstart.i since previous step may have crossed
		 * edges.
		 */
		if (paet->nxt)
		    do {
			p1 = paet;
			p2 = p1->nxt;
			temp = 0;
			while (p2->nxt)
			    if (p2->xstart.i > p2->nxt->xstart.i) {
				p1->nxt = p2->nxt;
				p2->nxt = p2->nxt->nxt;
				p1->nxt->nxt = p2;
				p1 = p1->nxt;
				temp = 1;
			    } else {
				p1 = p1->nxt;
				p2 = p1->nxt;
			    }
		    } while (temp);
	    } while (paet->nxt || pet);
	}

done:	if (num_curved_edges)	/* destroy intermediate curve shapes */
	  {
	    p1 = pet;
	    while (p1)
	      {
		if ((p1->edge_type == SHAPE_EDGE_TYPE)
		    && (p1->edge.curve_2d.shape))
		        Destroy_Shape(p1->edge.curve_2d.shape);
		p1 = p1->nxt;
	      }	    
	    p1 = paet->nxt;
	    while (p1)
	      {
		if ((p1->edge_type == SHAPE_EDGE_TYPE)
		    && (p1->edge.curve_2d.shape))
		        Destroy_Shape(p1->edge.curve_2d.shape);
		p1 = p1->nxt;
	      }	    
	  } 

	if (sh_ptr == Get_Shape(shape, shape_data))
	  {
	    Destroy_Shape(shape);
	    Clear_Et(FB_et);
	    return (NULL);
	  }
	else {
	    *sh_ptr++ = Y_EOL;	/* Indicate end of shape */
#ifdef  DEBUG
	    if (sh_shape_dbg)
	      eprintf("sh_fb_Area_Shape(0X%X)\n", shape);
	    if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif  /* DEBUG */
	    if (raster) {	/* if filling an area */
		if (two_edge_active)
		    shape->shape_flags = SHAPE_SPECIAL;
		RenderShape(raster, FB_attrs, shape);
		Clear_Et(FB_et);
		return (NULL);
	    } else if (num_vert_edges == num_edges) {
		Clear_Et(FB_et);
		return (shape);
	    } else {
		Clear_Et(FB_et);
		return ((SHAPE) Compress_Shape(shape));
	    }
	}
    }				/* End of edge processing code block */

clean_up:	
    if (num_curved_edges)	/* destroy intermediate curve shapes */
	{
	 p1 = et->nxt;
	 while (p1)
	   {
	    if ((p1->edge_type == SHAPE_EDGE_TYPE)&&(p1->edge.curve_2d.shape))
	    Destroy_Shape(p1->edge.curve_2d.shape);
	    p1 = p1->nxt;
	   }	    
	}
    Clear_Et(FB_et);	
    return (NULL);

}				/* eof areaShape */

/****
 *
 * (void) sh_fb_Quad_Shape(raster, et, area_style)
 * (SHAPE) sh_fb_Quad_Shape(NULL, et, area_style)
 *
 * Two calling conventions: the first will generate the shape, render it,
 * destroy it and return. The second will use the "area_style" argument
 * to determine how to construct the shape. It returns the SHAPE object;
 * no rendering is done.
 *
 * Generate a shape from an edge table description clipped to a single
 * rectangle. The edge table must include ONLY 4 straight edges - this routine
 * is optimized to render rectangles, followed by two-edge active
 * quads. Furthermore note, the edges MUST be all straight edges: curved
 * edges will not be correctly parsed. All other shapes should call 
 * the Area_Shape routines.
 *
 * This routine works as follows: first, it verifies that it has 
 * a two edge active quad. This is guaranteed if the edges form 
 * a continuous edge (they are connected rather than in random order),
 * and the edges connecting vertices 1->2 do not intersect the edge
 * connecting vertices 3->4 and the edge connecting vertices 2->3 does
 * not intersect the edge connecting vertices 4->1. If this test fails,
 * then the polygon is passed to the generic polygon routine Area_Shape.
 * if this test passes, then the polygon is seperated into a rectangle
 * or a quad. Rectangles are special cased, while other quads are filled
 * in a manner similar to that in Area_Shape.
 *
 ****/

SHAPE
sh_fb_Quad_Shape(raster, et, area_style)
    RASTER      raster;
    POLY_EDGE  *et;
    CTX_area_style area_style;
{
extern	SHAPE sh_shape_temp2;
extern  SHAPE sh_fb_Area_Shape();
extern	SHAPE sh_Shape_Ellipse();

FAST	POLY_EDGE   *p1, *p2, *p3, *p4;
	Sgn32	    tmp;
	Sgn32	    vert = 0,
		    horiz = 0;
	Sgn32       xmin = SH_XMAX,	/* total area bounding box */
		    ymin = SH_YMAX,
		    xmax = SH_XMIN,
		    ymax = SH_YMIN;
	Sgn32	    lft_clip,
	            rht_clip;
	Sgn32       top_clip,
	            btm_clip;
	SHAPE       shape = NULL;
	ENTRY	    *sh_ptr;
	FAST Sgn32  cury;
	FAST Sgn32  lft_x,
	            rht_x;

	/* Initialize the edge values */
	p1 = et[0].nxt;
	p2 = p1 + 1;
	p3 = p2 + 1;
	p4 = p3 + 1;

	/* check for circles */
	if ( (p1->edge_type & CURVE_EDGE_TYPE) ||
	     (p2->edge_type & CURVE_EDGE_TYPE) ||
	     (p3->edge_type & CURVE_EDGE_TYPE) ||
	     (p4->edge_type & CURVE_EDGE_TYPE) ) 
	  {
	   shape = sh_Shape_Ellipse(raster, et);
	   switch ((int) shape)
	   {
	    case NULL:
		goto area_shape;
	    case ERR:
		return(NULL);
	    default:
		if (raster) return(NULL);
		else return(shape);
	   }

	  }

	/* Convert to fract if floating edges */
	if (p1->edge_type & EDGE_TYPE_FLT) {
          p1->edge_type &= ~EDGE_TYPE_FLT;
          p1->xstart.i = fractf(p1->xstart.f);
          p1->ystart.i = fractf(p1->ystart.f);
          p1->xend.i = fractf(p1->xend.f);
          p1->yend.i = fractf(p1->yend.f);
	}

	if (p2->edge_type & EDGE_TYPE_FLT) {
          p2->edge_type &= ~EDGE_TYPE_FLT;
          p2->xstart.i = fractf(p2->xstart.f);
          p2->ystart.i = fractf(p2->ystart.f);
          p2->xend.i = fractf(p2->xend.f);
          p2->yend.i = fractf(p2->yend.f);
	}

	if (p3->edge_type & EDGE_TYPE_FLT) {
          p3->edge_type &= ~EDGE_TYPE_FLT;
          p3->xstart.i = fractf(p3->xstart.f);
          p3->ystart.i = fractf(p3->ystart.f);
          p3->xend.i = fractf(p3->xend.f);
          p3->yend.i = fractf(p3->yend.f);
	}

	if (p4->edge_type & EDGE_TYPE_FLT) {
          p4->edge_type &= ~EDGE_TYPE_FLT;
          p4->xstart.i = fractf(p4->xstart.f);
          p4->ystart.i = fractf(p4->ystart.f);
          p4->xend.i = fractf(p4->xend.f);
          p4->yend.i = fractf(p4->yend.f);
	}

	/* Check for horizontal and vertical edges */
	if (p2->xstart.i == p2->xend.i) vert |= 2;
	if (p4->xstart.i == p4->xend.i) vert |= 8;
	if (p1->ystart.i == p1->yend.i) horiz |= 1;
	if (p3->ystart.i == p3->yend.i) horiz |= 4;

	/* Check for rectangle */
	if ((vert == 10) && (horiz == 5) )
	  {
	   if (p2->xstart.i < p4->xstart.i)
	     {
	      xmin = lfloorfr(p2->xstart.i);
	      xmax = lfloorfr(p4->xstart.i);
	     }
	   else
	     {
	      xmin = lfloorfr(p4->xstart.i);
	      xmax = lfloorfr(p2->xstart.i);
	     }
	   if (p1->ystart.i < p3->ystart.i)
	     {
	      ymin = lfloorfr(p1->ystart.i);
	      ymax = lfloorfr(p3->ystart.i);
	     }
	   else
	     {
	      ymin = lfloorfr(p3->ystart.i);
	      ymax = lfloorfr(p1->ystart.i);
	     }
	   goto rect;
	  }

	if (p1->xstart.i == p1->xend.i) vert |= 1;
	if (p3->xstart.i == p3->xend.i) vert |= 4;
	if (p2->ystart.i == p2->yend.i) horiz |= 2;
	if (p4->ystart.i == p4->yend.i) horiz |= 8;

	/* Check for rectangle */
	if ((vert == 5) && (horiz == 10) )
	  {
	   if (p1->xstart.i < p3->xstart.i)
	     {
	      xmin = lfloorfr(p1->xstart.i);
	      xmax = lfloorfr(p3->xstart.i);
	     }
	   else
	     {
	      xmin = lfloorfr(p3->xstart.i);
	      xmax = lfloorfr(p1->xstart.i);
	     }
	   if (p2->ystart.i < p4->ystart.i)
	     {
	      ymin = lfloorfr(p2->ystart.i);
	      ymax = lfloorfr(p4->ystart.i);
	     }
	   else
	     {
	      ymin = lfloorfr(p4->ystart.i);
	      ymax = lfloorfr(p2->ystart.i);
	     }
	   goto rect;
	  }

	/* Check for trapezon (horizontal top & bottom) */
	if (horiz == 5)
	  {
	   if (p1->ystart.i < p3->ystart.i)
	     {
	      ymin = lfloorfr(p1->ystart.i);
	      ymax = lfloorfr(p3->ystart.i);
	     }
	   else
	     {
	      ymin = lfloorfr(p3->ystart.i);
	      ymax = lfloorfr(p1->ystart.i);
	     }
	   if (p2->xstart.i < p4->xstart.i)
	     {
	      if (p2->xstart.i < p4->xend.i)
		{
		 if (p2->xstart.i < p2->xend.i)
		   xmin = lfloorfr(p2->xstart.i);
		 else xmin = lfloorfr(p2->xend.i); 
		}
	      else
		{
		 if (p4->xend.i < p2->xend.i)
		   xmin = lfloorfr(p4->xend.i);
		 else xmin = lfloorfr(p2->xend.i); 
		}
	      if (p4->xstart.i > p4->xend.i)
		{
		 if (p4->xstart.i > p2->xend.i)
		   xmax = lfloorfr(p4->xstart.i);
		 else xmax = lfloorfr(p2->xend.i); 
		}
	      else
		{
		 if (p4->xend.i > p2->xend.i)
		   xmax = lfloorfr(p4->xend.i);
		 else xmax = lfloorfr(p2->xend.i); 
		}
	      /* In trapezon routine, P1 is left edge, P2 the right edge */
	      p1 = p2;
	      p2 = p4;
	     }
	   else
	     {
	      if (p4->xstart.i < p4->xend.i)
		{
		 if (p4->xstart.i < p2->xend.i)
		   xmin = lfloorfr(p4->xstart.i);
		 else xmin = lfloorfr(p2->xend.i); 
		}
	      else
		{
		 if (p4->xend.i < p2->xend.i)
		   xmin = lfloorfr(p4->xend.i);
		 else xmin = lfloorfr(p2->xend.i); 
		}
	      if (p2->xstart.i > p4->xend.i)
		{
		 if (p2->xstart.i > p2->xend.i)
		   xmax = lfloorfr(p2->xstart.i);
		 else xmax = lfloorfr(p2->xend.i); 
		}
	      else
		{
		 if (p4->xend.i > p2->xend.i)
		   xmax = lfloorfr(p4->xend.i);
		 else xmax = lfloorfr(p2->xend.i); 
		}
	      /* In trapezon routine, P1 is left edge, P2 the right edge */
	      p1 = p4;
	      /* p2 = p2; */
	     }
	   goto trap;
	  }

	/* Check for trapezon (horizontal top & bottom) */
	if (horiz == 10)
	  {
	   if (p2->ystart.i < p4->ystart.i)
	     {
	      ymin = lfloorfr(p2->ystart.i);
	      ymax = lfloorfr(p4->ystart.i);
	     }
	   else
	     {
	      ymin = lfloorfr(p4->ystart.i);
	      ymax = lfloorfr(p2->ystart.i);
	     }
	   if (p1->xstart.i < p3->xstart.i)
	     {
	      if (p1->xstart.i < p3->xend.i)
		{
		 if (p1->xstart.i < p1->xend.i)
		   xmin = lfloorfr(p1->xstart.i);
		 else xmin = lfloorfr(p1->xend.i); 
		}
	      else
		{
		 if (p3->xend.i < p1->xend.i)
		   xmin = lfloorfr(p3->xend.i);
		 else xmin = lfloorfr(p1->xend.i); 
		}
	      if (p3->xstart.i > p3->xend.i)
		{
		 if (p3->xstart.i > p1->xend.i)
		   xmax = lfloorfr(p3->xstart.i);
		 else xmax = lfloorfr(p1->xend.i); 
		}
	      else
		{
		 if (p3->xend.i > p1->xend.i)
		   xmax = lfloorfr(p3->xend.i);
		 else xmax = lfloorfr(p1->xend.i); 
		}
	      /* In trapezon routine, P1 is left edge, P1 the right edge */
	      /* p1 = p1; */
	      p2 = p3;
	     }
	   else
	     {
	      if (p3->xstart.i < p3->xend.i)
		{
		 if (p3->xstart.i < p1->xend.i)
		   xmin = lfloorfr(p3->xstart.i);
		 else xmin = lfloorfr(p1->xend.i); 
		}
	      else
		{
		 if (p3->xend.i < p1->xend.i)
		   xmin = lfloorfr(p3->xend.i);
		 else xmin = lfloorfr(p1->xend.i); 
		}
	      if (p1->xstart.i > p3->xend.i)
		{
		 if (p1->xstart.i > p1->xend.i)
		   xmax = lfloorfr(p1->xstart.i);
		 else xmax = lfloorfr(p1->xend.i); 
		}
	      else
		{
		 if (p3->xend.i > p1->xend.i)
		   xmax = lfloorfr(p3->xend.i);
		 else xmax = lfloorfr(p1->xend.i); 
		}
	      /* In trapezon routine, P1 is left edge, P2 the right edge */
	      p2 = p1;
	      p1 = p3;
	     }
	   goto trap;
	  }

	/* Generic quad - for now call generic code */
area_shape:
	return sh_fb_Area_Shape(raster, et, area_style);

/*
 *
 * rect: this section of the routine creates
 * a single rectangle shape description and either
 * fills the rectangle or returns the shape description
 * depending on the value or "raster".
 *
 */
rect:
     { 
	if (raster) {		/* if filling an area */
	    if (!Size_Shape(sh_shape_temp2, SHAPE_RECT_SIZE))
		    goto clean_up;	/* OOM OK */
	    shape = sh_shape_temp2;
	    top_clip = raster->ras_clip_shape.SHAPE_YMIN;
	    btm_clip = raster->ras_clip_shape.SHAPE_YMAX;
	    lft_clip = raster->ras_clip_shape.SHAPE_XMIN;
	    rht_clip = raster->ras_clip_shape.SHAPE_XMAX;

	    if ((xmin >= rht_clip) || (xmax < lft_clip))
		goto clean_up;
	    if ((ymin >= btm_clip) || (ymax < top_clip))
		goto clean_up;
	    if (xmin < lft_clip)
		xmin = lft_clip;
	    if (xmax > rht_clip)
		xmax = rht_clip;
	    if (ymin < top_clip)
		ymin = top_clip;
	    if (ymax > btm_clip)
		ymax = btm_clip;
	} else {		/* if producing a shape */
	    if (!(shape = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)))
		goto clean_up;	/* not enough memory */ /* OOM OK */
	    top_clip = SH_YMIN;
	    btm_clip = SH_YMAX;
	    lft_clip = SH_XMIN;
	    rht_clip = SH_XMAX;
	}

	/* do not fill last scanline, reject if 1 scanline high */
	if (!(ymax - ymin))
		goto clean_up;

	/* do not fill rightmost pixel, reject if 1 pixel wide */
	if (!(xmax - xmin))
		goto clean_up;

	/* Build rectangle shape description */
	shape->SHAPE_XMIN = xmin;	/* X min */
	shape->SHAPE_YMIN = ymin;	/* Y min */
	shape->SHAPE_XMAX = xmax;	/* X max */
	shape->SHAPE_YMAX = ymax;	/* Y max */
	shape->shape_flags = 0;

	if (raster) {			/* if filling an area */
	    RenderShape(raster, FB_attrs, shape);
	    Clear_Et(FB_et);
	    return(NULL);
	} else {
	    Clear_Et(FB_et);
	    return (shape);
	}
     } 

/*
 *
 * trap: this section of the routine creates
 * a shape description of a trapezon (quad w/ 
 * horizontal top & bottom) description and either
 * fills the shape or returns the shape description
 * depending on the value of "raster".
 *
 */
trap:
     { 
	Sgn32 i, dx, dy;
	int emptyShape = 1;

	/*
	 * Set up bresenham terms for each edge 
	 */
	p3 = p1;
	for (i = 1; i <= 2; i++) {

	   p3->xstart.i = lfloorfr(p3->xstart.i);
	   p3->ystart.i = lfloorfr(p3->ystart.i);
	   p3->xend.i = lfloorfr(p3->xend.i);
	   p3->yend.i = lfloorfr(p3->yend.i);

	   /* edge must increase in y */
	   if ((dy = (p3->yend.i - p3->ystart.i)) < 0) {
	     dy = -dy;
	     swap_coord(p3->xstart.i, p3->xend.i, tmp);
	     swap_coord(p3->ystart.i, p3->yend.i, tmp);
	   }

	   if ((dx = (p3->xend.i - p3->xstart.i)) >= 0) {

	     if (dy > dx)			/* octant 2 */
	       p3->edge.line_2d.in1 = p3->edge.line_2d.in2 = 0;
	     else {				/* octant 1 */
	       p3->edge.line_2d.in1 = p3->edge.line_2d.in2 = (dx / dy);
	       dx %= dy;
	     }
	     p3->edge.line_2d.in2 += 1;
	     p3->edge.line_2d.in3 = p3->edge.line_2d.in4 =
	     p3->edge.line_2d.breserr = dx;
	     p3->edge.line_2d.breserr -= 1;
	     p3->edge.line_2d.in4 -= dy;

	   } else {
	     dx = -dx;
	     if (dy > dx)			/* octant 3 */
	       p3->edge.line_2d.in1 = p3->edge.line_2d.in2 = 0;
	     else {				/* octant 4 */
	       p3->edge.line_2d.in1 = p3->edge.line_2d.in2 = -(dx / dy);
	       dx %= dy;
	     }
	     p3->edge.line_2d.in2 -= 1;
	     p3->edge.line_2d.in3 = dx;
	     p3->edge.line_2d.in4 = p3->edge.line_2d.breserr = dx - dy;

	   }

	   p3 = p2;
	}

	if (raster) {		/* if filling an area */
	    if (!Size_Shape(sh_shape_temp2, (dy+1) * 5 * sizeof(ENTRY) + 1))
		    goto clean_up;	/* OOM OK */
	    shape = sh_shape_temp2;
	    top_clip = raster->ras_clip_shape.SHAPE_YMIN;
	    btm_clip = raster->ras_clip_shape.SHAPE_YMAX;
	    lft_clip = raster->ras_clip_shape.SHAPE_XMIN;
	    rht_clip = raster->ras_clip_shape.SHAPE_XMAX;

	    if ((xmin >= rht_clip) || (xmax < lft_clip))
		goto clean_up;
	    if ((ymin >= btm_clip) || (ymax < top_clip))
		goto clean_up;
	    if (xmin < lft_clip)
		xmin = lft_clip;
	    if (xmax > rht_clip)
		xmax = rht_clip;
	    if (ymin < top_clip)
		ymin = top_clip;
	    if (ymax > btm_clip)
		ymax = btm_clip;
	} else {		/* if producing a shape */
	    if (!(shape = Temp_Shape(SHAPE_FIXSIZE,
				(dy+1) * 5 * sizeof(ENTRY) + 1)))
		goto clean_up;	/* not enough memory */ /* OOM OK */
	    top_clip = SH_YMIN;
	    btm_clip = SH_YMAX;
	    lft_clip = SH_XMIN;
	    rht_clip = SH_XMAX;
	}

	/* do not fill last scanline, reject if 1 scanline high */
	if (!(ymax - ymin))
		goto clean_up;

	/* do not fill rightmost pixel, reject if 1 pixel wide */
	if (!(xmax - xmin))
		goto clean_up;

	/* Build shape description */
	shape->SHAPE_XMIN = xmin;		/* X min */
	cury = shape->SHAPE_YMIN = ymin;	/* Y min */
	shape->SHAPE_XMAX = xmax;		/* X max */
	shape->SHAPE_YMAX = ymax;		/* Y max */
	shape->shape_flags = SHAPE_SPECIAL;
	sh_ptr = Get_Shape(shape, shape_data);

	while (1) {

	  /*
	   * Generate the current (active) scanline segments. 
	   * Don't include scanlines outside clipping bound.
	   */

	  if (cury >= top_clip) {

	    /* clip span against borders */
redo_clipped:
	    lft_x = (p1->xstart.i > lft_clip) ? p1->xstart.i : lft_clip;
	    rht_x = (p2->xstart.i < rht_clip) ? p2->xstart.i : rht_clip;

	    /*
	     * don't include rightmost pixel of scanline by
	     * convention
	     */
	    if (lft_x < rht_x) 
	      {
	       emptyShape = 0;
	       *sh_ptr++ = (ENTRY) cury;
	       *sh_ptr++ = (ENTRY) cury + 1;
	       *sh_ptr++ = (ENTRY) lft_x;
	       *sh_ptr++ = (ENTRY) rht_x;
	       *sh_ptr++ = X_EOL;
	      }

	  else if (p1->xstart.i > p2->xstart.i) {
	         /*
	          * Resort in case of intersecting edges 
	          */
		 p3 = p1;
		 p1 = p2;
		 p2 = p3;
		 goto redo_clipped;
		}
	  }

	  /*
	   * Prepare for next scan line.   If the current Y runs off
	   * the bottom of the raster, then we are done.
	   */
	
	  if (++cury >= ymax) goto done;
	
	  /*
	   * Increment down each edge
	   */
	  if (p1->edge.line_2d.breserr >= 0) {
	    p1->xstart.i += p1->edge.line_2d.in2;
	    p1->edge.line_2d.breserr += p1->edge.line_2d.in4;
	  } else {
	    p1->xstart.i += p1->edge.line_2d.in1;
	    p1->edge.line_2d.breserr += p1->edge.line_2d.in3;
	  }
	
	  if (p2->edge.line_2d.breserr >= 0) {
	    p2->xstart.i += p2->edge.line_2d.in2;
	    p2->edge.line_2d.breserr += p2->edge.line_2d.in4;
	  } else {
	    p2->xstart.i += p2->edge.line_2d.in1;
	    p2->edge.line_2d.breserr += p2->edge.line_2d.in3;
	  }

	} 
done:
	if (emptyShape)
	    goto clean_up;

	*sh_ptr = Y_EOL;		/* end of y spans */
	if (raster) {			/* if filling an area */
	    RenderShape(raster, FB_attrs, shape);
	    Clear_Et(FB_et);
	    return(NULL);
	} else {
	    Clear_Et(FB_et);
	    return (shape);
	}
     } 

clean_up:
    if (shape)
	Destroy_Shape(shape);
    Clear_Et(FB_et);	
    return (NULL);

}				/* end of quadShape */

/****
 *
 * (SHAPE) sh_fb_Triangle_Shape(raster, et, area_style)
 *
 * This routine will generate the triangle shape, render it,
 * destroy it and return.
 *
 * Generate triangle shape from edge table clipped to single rectangle. The
 * triangle is defined by 3 boundaries.  Each boundary is a list of 2-D
 * points, where npts[i] is the number of points in the ith boundary.  This
 * routine joins the last point and the first point to close each boundary.
 * See Foley and Van Dam "Fundamentals Of Interactive Computer Graphics" pg
 * 459 for algorithm description.  Pixels on the boundary are painted if at
 * the left edge but not painted if at the right edge.  Thus areas fit
 * together with no overlap of pixels and no gaps between their edges.
 *
 ****/
SHAPE
sh_fb_Triangle_Shape(raster, et, area_style)
    RASTER      raster;
    POLY_EDGE  *et;
    CTX_area_style area_style;
{
/*    --calls--			 */
    local SHAPE sh_fb_Area_Shape();

/*    --uses--			 */
    extern SHAPE sh_shape_temp2;
    POLY_EDGE   aet[1];		/* active edge table */
    FAST POLY_EDGE *p1,
               *p2,
               *pet,
               *paet;
    Sgn32       temp;
    Sgn32       xmin = SH_XMAX,	/* total area bounding box */
                ymin = SH_YMAX,
                xmax = SH_XMIN,
                ymax = SH_YMIN;

    /* Initialize the edge values */
    p1 = et[0].nxt;
    p2 = et;

    /* Punt on curves */
    if ((p1->edge_type & CURVE_EDGE_TYPE) ||
        ((p1+1)->edge_type & CURVE_EDGE_TYPE) ||
        ((p1+2)->edge_type & CURVE_EDGE_TYPE)) 
      return(sh_fb_Area_Shape(raster, et, area_style));

    {				/* Start of edge initialization code block */

	FAST Sgn32  dx,
	            dy;

	while (p1) {		/* convert floats to integers */
	    if (p1->edge_type & EDGE_TYPE_FLT) {
		p1->edge_type &= ~EDGE_TYPE_FLT;
		p1->xstart.i = p1->xstart.f;
		p1->ystart.i = p1->ystart.f;
		p1->xend.i = p1->xend.f;
		p1->yend.i = p1->yend.f;
	    } else {	/* convert fracts to integers */
		p1->xstart.i = lfloorfr(p1->xstart.i);
		p1->ystart.i = lfloorfr(p1->ystart.i);
		p1->xend.i = lfloorfr(p1->xend.i);
		p1->yend.i = lfloorfr(p1->yend.i);
	    }

		/* discard horizontal edges */
	    if ((dy = (p1->yend.i - p1->ystart.i)) == 0) {
		p1 = p2->nxt = p1->nxt;
		continue;
	    }

	    /* For all edges y min must be lowest */
	    if (dy < 0) {	/* if edge decreases in y */
		dy = -dy;
		swap_coord(p1->xstart.i, p1->xend.i, temp);
		swap_coord(p1->ystart.i, p1->yend.i, temp);
	    }
	    if (p1->ystart.i < ymin)
		ymin = p1->ystart.i;
	    if (p1->yend.i > ymax)
		ymax = p1->yend.i;
	    if ((dx = (p1->xend.i - p1->xstart.i)) >= 0) {
		if (dy > dx)			/* octant 2 */
		    p1->edge.line_2d.in1 = p1->edge.line_2d.in2 = 0;
		else {				/* octant 1 */
		    p1->edge.line_2d.in1 =
			p1->edge.line_2d.in2 = (dx / dy);
		    dx %= dy;
		}
		p1->edge.line_2d.in2 += 1;
		p1->edge.line_2d.in3 = p1->edge.line_2d.in4 =
		    p1->edge.line_2d.breserr = dx;
		p1->edge.line_2d.breserr -= 1;
		p1->edge.line_2d.in4 -= dy;
	    } else {
		dx = -dx;
		if (dy > dx)			/* octant 3 */
		    p1->edge.line_2d.in1 = p1->edge.line_2d.in2 = 0;
		else {				/* octant 4 */
		    p1->edge.line_2d.in1 =
			p1->edge.line_2d.in2 = -(dx / dy);
		    dx %= dy;
		}
		p1->edge.line_2d.in2 -= 1;
		p1->edge.line_2d.in3 = dx;
		p1->edge.line_2d.in4 = p1->edge.line_2d.breserr = dx - dy;
	    }
	    if (p1->xstart.i < xmin)
		xmin = p1->xstart.i;
	    if (p1->xend.i > xmax)
		xmax = p1->xend.i;
	    if (p1->xend.i < xmin)
		xmin = p1->xend.i;
	    if (p1->xstart.i > xmax)
		xmax = p1->xstart.i;
	    p2 = p1;
	    p1 = p1->nxt;
	}

	/* If edge list is empty, area disappears: signal no edges left */
	if (!(et[0].nxt)) {
	    Clear_Et(FB_et);
	    return (NULL);
	}
    }				/* End of edge initialization code block */


    {				/* Start of edge processing code block */
	FAST ENTRY *sh_ptr;
	FAST Sgn32  lft_x,
	            rht_x;
	FAST Sgn32  lft_clip,
	            rht_clip;
	Sgn32       top_clip,
	            btm_clip;
	FAST Sgn32  cury;
	Unsgn32     x_clip_required = 0;	/* assume no clipping until
						 * set */
	Sgn32       ysize,
	            alloc_size;
	SHAPE       shape;

	/*
	 * Determine if clipping is required. Clipping is required when area
	 * is being filled and bounding box overlaps the raster clip shape
	 * rectangle. The area is rejected if the bounding box is found to lie
	 * totally outside of the raster clip rectangle and clipping overhead
	 * is disabled if the area bounding box lies homogeneously within the
	 * clip rectangle.
	 */
	if (raster) {		/* if filling an area */

	    top_clip = raster->ras_clip_shape.SHAPE_YMIN;
	    btm_clip = raster->ras_clip_shape.SHAPE_YMAX;
	    lft_clip = raster->ras_clip_shape.SHAPE_XMIN;
	    rht_clip = raster->ras_clip_shape.SHAPE_XMAX;

	    if ((xmin >= rht_clip) || (xmax < lft_clip))
		goto clean_up;
	    if ((ymin >= btm_clip) || (ymax < top_clip))
		goto clean_up;
	    if (xmin < lft_clip) {
		xmin = lft_clip;
		x_clip_required++;
	    }
	    if (xmax > rht_clip) {
		xmax = rht_clip;
	        x_clip_required++;
	    }
	    if (ymin < top_clip)
		ymin = top_clip;
	    if (ymax > btm_clip)
		ymax = btm_clip;

	    if (!Size_Shape(sh_shape_temp2,
			((ymax-ymin)+1) * 5 * sizeof(ENTRY) + 1))
		    goto clean_up;	/* not enough memory */ /* OOM OK */
	    shape = sh_shape_temp2;
	} else {		/* if producing a shape */
	    if (!(shape = Temp_Shape(SHAPE_FIXSIZE,
				((ymax-ymin)+1) * 5 * sizeof(ENTRY) + 1)))
		goto clean_up;	/* not enough memory */ /* OOM OK */
	    top_clip = SH_YMIN;
	    btm_clip = SH_YMAX;
	    lft_clip = SH_XMIN;
	    rht_clip = SH_XMAX;
	}

	if (xmin < lft_clip)
	    x_clip_required++;
	if (xmax > rht_clip)
	    x_clip_required++;

	/*
	 * Initialize the header block for the shape to be built. 
	 */
	shape->SHAPE_XMIN = xmin;
	shape->SHAPE_YMIN = ymin;
	shape->SHAPE_XMAX = xmax;
	shape->SHAPE_YMAX = ymax;
	shape->shape_flags = 0;
	/* Get pointer to start of data area */
	sh_ptr = Get_Shape(shape, shape_data);

	/*
	 * Sort edge table on y, and on x within a y bucket. 
	 * p1 points to the edge list
	 */
	p1 = et[0].nxt;
	p2 = p1->nxt;
	if (p2->nxt)
	  {
	    if ((p2->ystart.i < p1->ystart.i)
		|| ((p2->ystart.i == p1->ystart.i)
		    && (p2->xstart.i < p1->xstart.i)))
	      {
		p1->nxt = p2->nxt;
		p2->nxt = p1;
		p1 = p2;
		p2 = p1->nxt;
	      }
	    paet = p2->nxt;
	    if ((paet->ystart.i < p2->ystart.i)
		|| ((paet->ystart.i == p2->ystart.i)
		    && (paet->xstart.i < p2->xstart.i)))
	      {
		p2->nxt = paet->nxt;
		paet->nxt = p2;
		p1->nxt = paet;
		p2 = p1->nxt;
		paet = p2->nxt;
	      }
	    if ((p2->ystart.i < p1->ystart.i)
		|| ((p2->ystart.i == p1->ystart.i)
		    && (p2->xstart.i < p1->xstart.i)))
	      {
		p1->nxt = p2->nxt;
		p2->nxt = p1;
		p1 = p2;
		p2 = p1->nxt;
	      }
	  }
	else if (p2->xstart.i < p1->xstart.i)
	  {
	    p1->nxt = p2->nxt;
	    p2->nxt = p1;
	    p1 = p2;
	    p2 = p1->nxt;
	  }

	/* ready to scan convert */
	paet = aet;
	paet->nxt = p1;		/* Init aet to p1 */
	cury = p1->ystart.i;	/* Initialize starting y */

	/*
	 * Two edge active scan conversion, x clip required
	 */
	if (x_clip_required) {
	    do {		/* Repeat til aet & et are empty */
		p1 = paet->nxt;
		p2 = p1->nxt;

		if (cury >= top_clip) {
		    /* clip span against borders */
redo_clipped:		lft_x = (p1->xstart.i > lft_clip)
			? p1->xstart.i : lft_clip;
		    rht_x = (p2->xstart.i < rht_clip)
			? p2->xstart.i : rht_clip;
		    /*
		     * don't include rightmost pixel of scanline by
		     * convention
		     */
		    if (lft_x < rht_x) {
			*sh_ptr++ = (ENTRY) cury;
			*sh_ptr++ = (ENTRY) cury + 1;
			*sh_ptr++ = (ENTRY) lft_x;
			*sh_ptr++ = (ENTRY) rht_x;
			*sh_ptr++ = X_EOL;
		    }
		    /*
		     * This resort is unfortunately necessary for
		     * triangles.
		     */
		    else if (p1->xstart.i > p2->xstart.i) {
			paet->nxt = p2;
			p1->nxt = p2->nxt;
			p2 = p1;
			p1 = paet->nxt;
			p1->nxt = p2;
			goto redo_clipped;
		    }
		}
		/*
		 * Prepare for next scan line.   If the current Y runs off
		 * the bottom of the raster, then we are done.
		 */

		if (++cury >= btm_clip)
		    goto done;

		/* remove active edges when cury >= ymax */
		/* update active edges in active edge table */
		while (p2 != paet) {
		    if (cury >= p2->yend.i)
			    p1->nxt = p2->nxt;
		    else {
			    if (p2->edge.line_2d.breserr >= 0) {
				p2->xstart.i += p2->edge.line_2d.in2;
				p2->edge.line_2d.breserr +=
				    p2->edge.line_2d.in4;
			    } else {
				p2->xstart.i += p2->edge.line_2d.in1;
				p2->edge.line_2d.breserr +=
				    p2->edge.line_2d.in3;
			    }
			}
		    p2 = p1;
		    p1 = paet;
		}
	    } while (paet->nxt);
	} else {		/* if x clip not required */
	    /*
	     * Two edge active scan conversion, x clip not required
	     */
	    do {		/* Repeat til aet & et are empty */
		p1 = paet->nxt;
		p2 = p1->nxt;

		if (cury >= top_clip) {
		    if (p1->xstart.i < p2->xstart.i) {
redo:			*sh_ptr++ = (ENTRY) cury;
			*sh_ptr++ = (ENTRY) cury + 1;
			*sh_ptr++ = (ENTRY) p1->xstart.i;
			*sh_ptr++ = (ENTRY) p2->xstart.i;
			*sh_ptr++ = X_EOL;
		    }
		    /*
		     * This resort is unfortunately necessary for
		     * triangles.
		     */
		    else if (p1->xstart.i > p2->xstart.i) {
			paet->nxt = p2;
			p1->nxt = p2->nxt;
			p2 = p1;
			p1 = paet->nxt;
			p1->nxt = p2;
			goto redo;
		    }
		}
		/*
		 * Prepare for next scan line.   If the current Y runs off
		 * the bottom of the raster, then we are done.
		 */

		if (++cury >= btm_clip)
		    goto done;

		/*
		 * remove active edges when cury >= ymax update active
		 * edges in active edge table
		 */
		while (p2 != paet) {
		    if (cury >= p2->yend.i)
			p1->nxt = p2->nxt;
		    else {
			if (p2->edge.line_2d.breserr >= 0) {
			    p2->xstart.i += p2->edge.line_2d.in2;
			    p2->edge.line_2d.breserr += p2->edge.line_2d.in4;
			} else {
			    p2->xstart.i += p2->edge.line_2d.in1;
			    p2->edge.line_2d.breserr += p2->edge.line_2d.in3;
			}
		    }
		    p2 = p1;
		    p1 = paet;
		}
	    } while (paet->nxt);
	}			/* end if x clip not required */

done:	if (sh_ptr == Get_Shape(shape, shape_data))
	  {
	    Destroy_Shape(shape);
	    Clear_Et(FB_et);
	    return (NULL);
	  }
	else {
	    *sh_ptr++ = Y_EOL;	/* Indicate end of shape */
	    if (raster) {	/* if filling an area */
		shape->shape_flags = SHAPE_SPECIAL;
		RenderShape(raster, FB_attrs, shape);
		Clear_Et(FB_et);
		return (NULL);
	    } else {
		Clear_Et(FB_et);
		return ((SHAPE) Compress_Shape(shape));
	    }
	}
    }				/* End of edge processing code block */

clean_up:
    Clear_Et(FB_et);	
    return (NULL);
}				/* eof triangle shape */
#endif	/* NEWSHAPE */
