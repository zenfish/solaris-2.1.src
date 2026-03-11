#ifndef lint
static char sccsid[] = "@(#)areaShade.c 23.3 91/03/13 Copyright 1988 Sun Micro";
#endif
/****
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *       @@@   @@@@   @@@@@   @@@   @@@  @   @  @@@  @@@@  @@@@@
 *      @   @  @   @  @      @   @ @     @   @ @   @ @   @ @
 *      @@@@@  @@@@   @@@@   @@@@@  @@@  @@@@@ @@@@@ @   @ @@@@
 *      @   @  @  @   @      @   @     @ @   @ @   @ @   @ @
 *      @   @  @   @  @@@@@  @   @  @@@  @   @ @   @ @@@@  @@@@@
 *
 *	Generate shape from edge table clipped to single rectangle
 *	then, if fillflag, solid fill resulting shape.
 *
 ****/
#include "di/shapes.h"
#include "sh_class.h"
#include "sh_SHAPE.h"
#include "sh_RAS.h"
#include "di/fb_render.h"

/*
 * STATICS
 */
extern	int	sh_shape_dbg;		/* debug flag */

#ifndef	SH_SMALL
#include "sh_LIGHTS.h"

/****
 *
 * A3DFis(ras, et, p)
 * Flat shade the given area using an indexed color model.
 * Clip to a shape.
 *
 ****/
static void
A3DFis(ras, et, p)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to draw into */
	POLY_EDGE *et;		/* -> polygon edge table data */
	POINT_F3D *p;		/* -> model space position of object */
{
/*    --calls--			 */
extern	SHAPE	sh_fb_Area_Shape();

/*    --uses--			 */
FAST	CONTEXT	ctx = FB_ctx;
FAST	fract	i;
FAST	Unsgn32	savecol;
extern	SHAPE	sh_shape_temp1;
	SHAPE 	areashape;

	if (!(areashape = sh_fb_Area_Shape(NULL, et, FB_area_style)))
	   return;
	if ((i = Apply_Light(FB_ctx->CTX_LIGHT, p)) >= 0)
	  {
	   savecol = FB_col;
	   FB_col -= (Get_Raster(ras, RAS_ZDIM) * (1 - floorfr(i)));
	   RenderShape(ras, FB_attrs, Intersect_Shape(areashape,
		       &(ras->ras_clip_shape), sh_shape_temp1));
	   FB_col = savecol;
	  }
	Destroy_Shape(areashape);
}

/****
 *
 * A3DFi(ras, et, p)
 * Flat shade the given area using an indexed color model.
 * Clip to a rectangle.
 *
 ****/
static void
A3DFi(ras, et, p)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to draw into */
	POLY_EDGE *et;		/* -> polygon edge table data */
	POINT_F3D *p;		/* -> model space position of object */
{
/*    --calls--			 */
extern	SHAPE	sh_fb_Area_Shape();

/*    --uses--			 */
FAST	fract  i;
FAST	Unsgn32 savecol;

	if ((i = Apply_Light(FB_ctx->CTX_LIGHT, p)) < 0)
	   return;
	savecol = FB_col;
	FB_col -= (Get_Raster(ras, RAS_ZDIM) * (1 - floorfr(i)));
	sh_fb_Area_Shape(ras, et);
	FB_col = savecol;
}


/****
 *
 * sh_fb_A3DF(ras, et, p)
 * Renders a flat-shaded curved area into a SHAPE object.
 *
 * sh_fb_A3DFs(ras, et, p)
 * Renders a flat-shaded curved area into a SHAPE object
 * and clips it against the raster clip area for the generic
 * frame buffer device.
 *
 * These functions work by installing the appropriate lighting
 * model and switching FB_rnd_pgon to point to a polygon
 * rendering routine that is color-model / rect:shape specific.
 * Thus, setup is only done once per path rather than for each area.
 *
 ****/
sh_fb_A3DF(ras, et, p)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to draw into */
	POLY_EDGE *et;		/* -> polygon edge table data */
	POINT_F3D *p;		/* -> model space position of object */
{
/*    --calls--			 */
extern	SHAPE	sh_fb_Area_Shape();

/*    --uses--			 */
FAST	LIGHT	lg = FB_ctx->CTX_LIGHT;

	if (lg)
	  {
	     {
	      Install_Light(lg, COL_INDEX);
	      FB_rnd_pgon = A3DFi;
	     }
	  }
	else FB_rnd_pgon = (RND_FUNC) sh_fb_Area_Shape;
	(*FB_rnd_pgon) (ras, et, p);
}

sh_fb_A3DFs(ras, et, p)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to draw into */
	POLY_EDGE *et;		/* -> polygon edge table data */
	POINT_F3D *p;		/* -> model space position of object */
{
/*    --calls--			 */
local	void	sh_fb_A2Ds();

/*    --uses--			 */
FAST	LIGHT	lg = FB_ctx->CTX_LIGHT;

	if (lg)
	  {
	     {
	      Install_Light(lg, COL_INDEX);
	      FB_rnd_pgon = A3DFis;
	     }
	  }
	else FB_rnd_pgon = sh_fb_A2Ds;
	(*FB_rnd_pgon) (ras, et, p);
}

/****
 *
 *
 * (void) sh_fb_Area_Shade(raster, et, zbuf)
 *
 * This routine will walk the edges of a polygon generating scanline
 * data for the linear shader and call the linear shader for each
 * scanline to render it.  If a Z buffer raster argument is supplied
 * then this routine will use a Z buffering algorithm, otherwise,
 * Z values are primarily ignored after initial setup.  The routine
 * supports clipping to a single rectangle (or hemicube).  If a Z buffer
 * argument is supplied, it expects that the raster clip shape bounding
 * box represent the intersection between the destination raster and
 * the Z buffer raster.
 *
 ****/

int
sh_fb_Area_Shade(raster, et, zbuf, area_style)
    RASTER      raster, zbuf;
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
	            dy,
		    dz,
		    dr,
		    dg,
		    db;
	Sgn32       ftmp;
	Unsgn32     ydir_changed = 0;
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
			    ydir_changed++;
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
			    ydir_changed++;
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

	    if (zbuf) {
		if ((dz = (p1->zend.i - p1->zstart.i)) >= 0) {
		    if (dy > dz)
			p1->edge.line_3d.zin1 = p1->edge.line_3d.zin2 = 0;
		    else {
			p1->edge.line_3d.zin1 =
			    p1->edge.line_3d.zin2 = (dz / dy);
			dz %= dy;
		    }
		    p1->edge.line_3d.zin2 += 1;
		    p1->edge.line_3d.zin3 = p1->edge.line_3d.zin4 =
			p1->edge.line_3d.zbreserr = dz;
		    p1->edge.line_3d.zbreserr -= 1;
		    p1->edge.line_3d.zin4 -= dy;
		} else {
		    dz = -dz;
		    if (dy > dz)
			p1->edge.line_3d.zin1 = p1->edge.line_3d.zin2 = 0;
		    else {
			p1->edge.line_3d.zin1 =
			    p1->edge.line_3d.zin2 = -(dz / dy);
			dz %= dy;
		    }
		    p1->edge.line_3d.zin2 -= 1;
		    p1->edge.line_3d.zin3 = dz;
		    p1->edge.line_3d.zin4 =
			p1->edge.line_3d.zbreserr = dz - dy;
		}
	    }
	    if (Get_Col_Type(p1->color_start) == COL_RGB) {
		if ((dg = (p1->color_end->c_rgb.g -
			p1->color_start->c_rgb.g)) >= 0) {
		    if (dy > dg)
			p1->edge.line_3d.gin1 = p1->edge.line_3d.gin2 = 0;
		    else {
			p1->edge.line_3d.gin1 =
			    p1->edge.line_3d.gin2 = (dg / dy);
			dg %= dy;
		    }
		    p1->edge.line_3d.gin2 += 1;
		    p1->edge.line_3d.gin3 = p1->edge.line_3d.gin4 =
			p1->edge.line_3d.gbreserr = dg;
		    p1->edge.line_3d.gbreserr -= 1;
		    p1->edge.line_3d.gin4 -= dy;
		} else {
		    dg = -dg;
		    if (dy > dg)
			p1->edge.line_3d.gin1 = p1->edge.line_3d.gin2 = 0;
		    else {
			p1->edge.line_3d.gin1 =
			    p1->edge.line_3d.gin2 = -(dg / dy);
			dg %= dy;
		    }
		    p1->edge.line_3d.gin2 -= 1;
		    p1->edge.line_3d.gin3 = dg;
		    p1->edge.line_3d.gin4 =
			p1->edge.line_3d.gbreserr = dg - dy;
		}
		if ((db = (p1->color_end->c_rgb.b -
			p1->color_start->c_rgb.b)) >= 0) {
		    if (dy > db)
			p1->edge.line_3d.bin1 = p1->edge.line_3d.bin2 = 0;
		    else {
			p1->edge.line_3d.bin1 =
			    p1->edge.line_3d.bin2 = (db / dy);
			db %= dy;
		    }
		    p1->edge.line_3d.bin2 += 1;
		    p1->edge.line_3d.bin3 = p1->edge.line_3d.bin4 =
			p1->edge.line_3d.bbreserr = db;
		    p1->edge.line_3d.bbreserr -= 1;
		    p1->edge.line_3d.bin4 -= dy;
		} else {
		    db = -db;
		    if (dy > db)
			p1->edge.line_3d.bin1 = p1->edge.line_3d.bin2 = 0;
		    else {
			p1->edge.line_3d.bin1 =
			    p1->edge.line_3d.bin2 = -(db / dy);
			db %= dy;
		    }
		    p1->edge.line_3d.bin2 -= 1;
		    p1->edge.line_3d.bin3 = db;
		    p1->edge.line_3d.bin4 =
			p1->edge.line_3d.bbreserr = db - dy;
		}
		dr = p1->color_end->c_rgb.r - p1->color_start->c_rgb.r;
	    } else
	    /* use red portion of rgb section for indexed color */
		dr = p1->color_end->c_index.i - p1->color_start->c_index.i;
	    if (dr >= 0) {
		if (dy > dr)
		    p1->edge.line_3d.rin1 = p1->edge.line_3d.rin2 = 0;
		else {
		    p1->edge.line_3d.rin1 =
			p1->edge.line_3d.rin2 = (dr / dy);
		    dr %= dy;
		}
		p1->edge.line_3d.rin2 += 1;
		p1->edge.line_3d.rin3 = p1->edge.line_3d.rin4 =
		    p1->edge.line_3d.rbreserr = dr;
		p1->edge.line_3d.rbreserr -= 1;
		p1->edge.line_3d.rin4 -= dy;
	    } else {
		dr = -dr;
		if (dy > dr)
		    p1->edge.line_3d.rin1 = p1->edge.line_3d.rin2 = 0;
		else {
		    p1->edge.line_3d.rin1 =
			p1->edge.line_3d.rin2 = -(dr / dy);
		    dr %= dy;
		}
		p1->edge.line_3d.rin2 -= 1;
		p1->edge.line_3d.rin3 = dr;
		p1->edge.line_3d.rin4 =
		    p1->edge.line_3d.rbreserr = dr - dy;
	    }
	    } else {		
		/******* have curved edge ******/
	    }
	    ydir_changed = 0;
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
	} else {		/* if producing a shape */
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
	    if (raster) {	/* if filling an area */
		RenderShape(raster, FB_attrs, shape);
		Clear_Et(FB_et);
		return(NULL);
	    } else {
		Clear_Et(FB_et);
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

	if (num_vert_edges == num_edges)
	    alloc_size = sizeof(ENTRY)*((3 + num_edges)*(num_edges - 1)+1);
	else
	    alloc_size = sizeof(ENTRY) * ((3 + num_edges) * ysize + 1);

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
	/* Get pointer to start of data area */
	sh_ptr = Get_Shape(shape, shape_data);

	/*
	 * Sort edge table on y, and on x within a y bucket. Bubble sort for
	 * now. p1 points to the edge list
	 */
	do {
	    temp = 0;
	    pet = et;
	    p1 = pet->nxt;
	    while (p1->nxt) {
		if (p1->ystart.i > p1->nxt->ystart.i) {
		    paet = p1->nxt;	/* Swap to sort y */
		    p1->nxt = p1->nxt->nxt;
		    paet->nxt = pet->nxt;
		    pet->nxt = paet;
		    temp = 1;
		} else if (p1->ystart.i == p1->nxt->ystart.i) {/*Sort on > x */
		    if (p1->xstart.i > p1->nxt->xstart.i) {
			paet = p1->nxt;	/* Swap to sort x */
			p1->nxt = p1->nxt->nxt;
			paet->nxt = pet->nxt;
			pet->nxt = paet;
			temp = 1;
		    }
		}
		pet = pet->nxt;
		p1 = pet->nxt;
	    }
	} while (temp);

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

		*sh_ptr++ = (Sgn16) cury;
		*sh_ptr++ = (Sgn16) next_y;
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
			    *sh_ptr++ = (Sgn16) lft_x;
			    *sh_ptr++ = (Sgn16) rht_x;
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
			    *sh_ptr++ = (Sgn16) lft_x;
			    *sh_ptr++ = (Sgn16) rht_x;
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
			    *sh_ptr++ = (Sgn16) cury;
			    *sh_ptr++ = (Sgn16) cury + 1;
			    *sh_ptr++ = (Sgn16) lft_x;
			    *sh_ptr++ = (Sgn16) rht_x;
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
redo:			    *sh_ptr++ = (Sgn16) cury;
			    *sh_ptr++ = (Sgn16) cury + 1;
			    *sh_ptr++ = (Sgn16) p1->xstart.i;
			    *sh_ptr++ = (Sgn16) p2->xstart.i;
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
		    *sh_ptr++ = (Sgn16) cury;
		    *sh_ptr++ = (Sgn16) cury + 1;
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
				*sh_ptr++ = (Sgn16) lft_x;
				*sh_ptr++ = (Sgn16) rht_x;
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
				*sh_ptr++ = (Sgn16) lft_x;
				*sh_ptr++ = (Sgn16) rht_x;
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
	    } else {
		Clear_Et(FB_et);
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

}				/* end of areaShape */

/****
 *
 * (void) sh_fb_Triangle_Shade(raster, et, zbuf)
 *
 * This routine will walk the edges of triangles generating scanline
 * data for the linear shader and call the linear shader for each
 * scanline to render it.  If a Z buffer raster argument is supplied
 * then this routine will use a Z buffering algorithm, otherwise,
 * Z values are primarily ignored after initial setup.  The routine
 * supports clipping to a single rectangle (or hemicube).  If a Z buffer
 * argument is supplied, it expects that the raster clip shape bounding
 * box represent the intersection between the destination raster and
 * the Z buffer raster.
 *
 * Generate unclipped triangle defined by 3 boundaries.
 * Pixels on the boundary are painted if at
 * the left edge but not painted if at the right edge.  Thus, areas fit
 * together with no overlap of pixels and no gaps between their edges.
 *
 ****/

int
sh_fb_Triangle_Shade(raster, et, zbuf)
    RASTER      raster, zbuf;
    POLY_EDGE  *et;
{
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

    {				/* Start of edge initialization code block */

    	FAST Sgn32  dx,
	            dy,
		    dz,
		    dr,
		    dg,
		    db;

	/* Initialize the edge values */
	p1 = et[0].nxt;
	p2 = et;

	while (p1) {	/* convert floats to ints, converts z's to fracts */
	    if (p1->edge_type & EDGE_TYPE_FLT) {
		p1->edge_type &= ~EDGE_TYPE_FLT;
		p1->xstart.i = p1->xstart.f;
		p1->ystart.i = p1->ystart.f;
		p1->zstart.i = fractf(p1->zstart.f);
		p1->xend.i = p1->xend.f;
		p1->yend.i = p1->yend.f;
		p1->zend.i = fractf(p1->zend.f);
	    } else {	/* convert fracts to integers except z's */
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
		swap_coord(p1->zstart.i, p1->zend.i, temp);
	      swap_coord((Unsgn32)p1->color_start,(Unsgn32)p1->color_end,temp);
	    }
	    p1->color = *p1->color_start;
	    if (p1->ystart.i < ymin)
		ymin = p1->ystart.i;
	    if (p1->yend.i > ymax)
		ymax = p1->yend.i;
	    if ((dx = (p1->xend.i - p1->xstart.i)) >= 0) {
		if (dy > dx)			/* octant 2 */
		    p1->edge.line_3d.in1 = p1->edge.line_3d.in2 = 0;
		else {				/* octant 1 */
		    p1->edge.line_3d.in1 =
			p1->edge.line_3d.in2 = (dx / dy);
		    dx %= dy;
		}
		p1->edge.line_3d.in2 += 1;
		p1->edge.line_3d.in3 = p1->edge.line_3d.in4 =
		    p1->edge.line_3d.breserr = dx;
		p1->edge.line_3d.breserr -= 1;
		p1->edge.line_3d.in4 -= dy;
	    } else {
		dx = -dx;
		if (dy > dx)			/* octant 3 */
		    p1->edge.line_3d.in1 = p1->edge.line_3d.in2 = 0;
		else {				/* octant 4 */
		    p1->edge.line_3d.in1 =
			p1->edge.line_3d.in2 = -(dx / dy);
		    dx %= dy;
		}
		p1->edge.line_3d.in2 -= 1;
		p1->edge.line_3d.in3 = dx;
		p1->edge.line_3d.in4 =
		    p1->edge.line_3d.breserr = dx - dy;
	    }
	    if (zbuf) {
		if ((dz = (p1->zend.i - p1->zstart.i)) >= 0) {
		    if (dy > dz)
			p1->edge.line_3d.zin1 = p1->edge.line_3d.zin2 = 0;
		    else {
			p1->edge.line_3d.zin1 =
			    p1->edge.line_3d.zin2 = (dz / dy);
			dz %= dy;
		    }
		    p1->edge.line_3d.zin2 += 1;
		    p1->edge.line_3d.zin3 = p1->edge.line_3d.zin4 =
			p1->edge.line_3d.zbreserr = dz;
		    p1->edge.line_3d.zbreserr -= 1;
		    p1->edge.line_3d.zin4 -= dy;
		} else {
		    dz = -dz;
		    if (dy > dz)
			p1->edge.line_3d.zin1 = p1->edge.line_3d.zin2 = 0;
		    else {
			p1->edge.line_3d.zin1 =
			    p1->edge.line_3d.zin2 = -(dz / dy);
			dz %= dy;
		    }
		    p1->edge.line_3d.zin2 -= 1;
		    p1->edge.line_3d.zin3 = dz;
		    p1->edge.line_3d.zin4 =
			p1->edge.line_3d.zbreserr = dz - dy;
		}
	    }
	    if (Get_Col_Type(p1->color_start) == COL_RGB) {
		if ((dg = (p1->color_end->c_rgb.g -
			p1->color_start->c_rgb.g)) >= 0) {
		    if (dy > dg)
			p1->edge.line_3d.gin1 = p1->edge.line_3d.gin2 = 0;
		    else {
			p1->edge.line_3d.gin1 =
			    p1->edge.line_3d.gin2 = (dg / dy);
			dg %= dy;
		    }
		    p1->edge.line_3d.gin2 += 1;
		    p1->edge.line_3d.gin3 = p1->edge.line_3d.gin4 =
			p1->edge.line_3d.gbreserr = dg;
		    p1->edge.line_3d.gbreserr -= 1;
		    p1->edge.line_3d.gin4 -= dy;
		} else {
		    dg = -dg;
		    if (dy > dg)
			p1->edge.line_3d.gin1 = p1->edge.line_3d.gin2 = 0;
		    else {
			p1->edge.line_3d.gin1 =
			    p1->edge.line_3d.gin2 = -(dg / dy);
			dg %= dy;
		    }
		    p1->edge.line_3d.gin2 -= 1;
		    p1->edge.line_3d.gin3 = dg;
		    p1->edge.line_3d.gin4 =
			p1->edge.line_3d.gbreserr = dg - dy;
		}
		if ((db = (p1->color_end->c_rgb.b -
			p1->color_start->c_rgb.b)) >= 0) {
		    if (dy > db)
			p1->edge.line_3d.bin1 = p1->edge.line_3d.bin2 = 0;
		    else {
			p1->edge.line_3d.bin1 =
			    p1->edge.line_3d.bin2 = (db / dy);
			db %= dy;
		    }
		    p1->edge.line_3d.bin2 += 1;
		    p1->edge.line_3d.bin3 = p1->edge.line_3d.bin4 =
			p1->edge.line_3d.bbreserr = db;
		    p1->edge.line_3d.bbreserr -= 1;
		    p1->edge.line_3d.bin4 -= dy;
		} else {
		    db = -db;
		    if (dy > db)
			p1->edge.line_3d.bin1 = p1->edge.line_3d.bin2 = 0;
		    else {
			p1->edge.line_3d.bin1 =
			    p1->edge.line_3d.bin2 = -(db / dy);
			db %= dy;
		    }
		    p1->edge.line_3d.bin2 -= 1;
		    p1->edge.line_3d.bin3 = db;
		    p1->edge.line_3d.bin4 =
			p1->edge.line_3d.bbreserr = db - dy;
		}
		dr = p1->color_end->c_rgb.r - p1->color_start->c_rgb.r;
	    } else
	    /* use red portion of rgb section for indexed color */
		dr = p1->color_end->c_index.i - p1->color_start->c_index.i;
	    if (dr >= 0) {
		if (dy > dr)
		    p1->edge.line_3d.rin1 = p1->edge.line_3d.rin2 = 0;
		else {
		    p1->edge.line_3d.rin1 =
			p1->edge.line_3d.rin2 = (dr / dy);
		    dr %= dy;
		}
		p1->edge.line_3d.rin2 += 1;
		p1->edge.line_3d.rin3 = p1->edge.line_3d.rin4 =
		    p1->edge.line_3d.rbreserr = dr;
		p1->edge.line_3d.rbreserr -= 1;
		p1->edge.line_3d.rin4 -= dy;
	    } else {
		dr = -dr;
		if (dy > dr)
		    p1->edge.line_3d.rin1 = p1->edge.line_3d.rin2 = 0;
		else {
		    p1->edge.line_3d.rin1 =
			p1->edge.line_3d.rin2 = -(dr / dy);
		    dr %= dy;
		}
		p1->edge.line_3d.rin2 -= 1;
		p1->edge.line_3d.rin3 = dr;
		p1->edge.line_3d.rin4 =
		    p1->edge.line_3d.rbreserr = dr - dy;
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
    }				/* End of edge initialization code block */


    {				/* Start of edge processing code block */
	FAST Sgn32  lft_x,
		    rht_x;
	     Sgn32  lft_clip,
	            rht_clip,
	            top_clip,
	            btm_clip;
	FAST Sgn32  cury;
	Unsgn32     x_clip_required = 0;	/* assume no clipping until
						 * set */

	/*
	 * Determine if clipping is required. Clipping is required when area
	 * is being filled and bounding box overlaps the raster clip shape
	 * rectangle. The area is rejected if the bounding box is found to lie
	 * totally outside of the raster clip rectangle and clipping overhead
	 * is disabled if the area bounding box lies homogeneously within the
	 * clip rectangle.
	 */

	top_clip = raster->ras_clip_shape.SHAPE_YMIN;
	btm_clip = raster->ras_clip_shape.SHAPE_YMAX;
	lft_clip = raster->ras_clip_shape.SHAPE_XMIN;
	rht_clip = raster->ras_clip_shape.SHAPE_XMAX;

	if ((xmin >= rht_clip) || (xmax < lft_clip)) {
	    Clear_Et(FB_et);
	    return (NULL);
	}
	if ((ymin >= btm_clip) || (ymax < top_clip)) {
	    Clear_Et(FB_et);
	    return (NULL);
	}
	if (xmin < lft_clip)
	    x_clip_required++;
	if (xmax > rht_clip)
	    x_clip_required++;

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

	if (zbuf) {
	    /*
	     * Two edge active scan conversion, x clip required
	     */
	    if (x_clip_required) {
		/*
		 * Two edge active scan conversion, x clip not required
		 */
		if (Get_Col_Type(p1->color_start) == COL_RGB) {
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
			    /* determine if clipping is necessary */
clipzredo:		    if (p1->xstart.i < p2->xstart.i) {
				/* skip if trivial reject */
				if ((p1->xstart.i < rht_clip)
				  && (p2->xstart.i >= lft_clip)) {
				    if ((p1->xstart.i < lft_clip)
				      || (p2->xstart.i > rht_clip)) 
			                sh_fb_Shade_ScanlineZ(raster, p1,
				           p2, cury, zbuf, lft_clip, rht_clip);
				    else 
				        sh_fb_Shade_ScanlineZ(raster, p1,
				           p2, cury, zbuf, 0, 0);
				}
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
				goto clipzredo;
			    }
			}
			/*
			 * Prepare for next scan line.   If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.zbreserr >= 0) {
				    p2->zstart.i += p2->edge.line_3d.zin2;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin4;
				} else {
				    p2->zstart.i += p2->edge.line_3d.zin1;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
				if (p2->edge.line_3d.gbreserr >= 0) {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin2;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin4;
				} else {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin1;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin3;
				}
				if (p2->edge.line_3d.bbreserr >= 0) {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin2;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin4;
				} else {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin1;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		} else {		/* if COL_INDEX */
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
clipzindredo:		    if (p1->xstart.i < p2->xstart.i) {
				/* skip if trivial reject */
				if ((p1->xstart.i < rht_clip)
				  && (p2->xstart.i >= lft_clip)) {
				    if ((p1->xstart.i < lft_clip)
				      || (p2->xstart.i > rht_clip)) 
			                sh_fb_Shade_ScanlineZ(raster, p1,
				           p2, cury, zbuf, lft_clip, rht_clip);
				    else 
				        sh_fb_Shade_ScanlineZ(raster, p1,
				           p2, cury, zbuf, 0, 0);
				}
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
				goto clipzindredo;
			    }
			}
			/*
			 * Prepare for next scan line.   If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.zbreserr >= 0) {
				    p2->zstart.i += p2->edge.line_3d.zin2;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin4;
				} else {
				    p2->zstart.i += p2->edge.line_3d.zin1;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		}			/* end if COL_RGB */
	    } else {		/* if x clip not required */
		/*
		 * Two edge active scan conversion, x clip not required
		 */
		if (Get_Col_Type(p1->color_start) == COL_RGB) {
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
			    if (p1->xstart.i < p2->xstart.i) {
zredo:			        sh_fb_Shade_ScanlineZ(raster, p1, p2,
				    cury, zbuf, 0, 0);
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
				goto zredo;
			    }
			}
			/*
			 * Prepare for next scan line.   If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.zbreserr >= 0) {
				    p2->zstart.i += p2->edge.line_3d.zin2;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin4;
				} else {
				    p2->zstart.i += p2->edge.line_3d.zin1;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
				if (p2->edge.line_3d.gbreserr >= 0) {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin2;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin4;
				} else {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin1;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin3;
				}
				if (p2->edge.line_3d.bbreserr >= 0) {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin2;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin4;
				} else {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin1;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		} else {		/* if COL_INDEX */
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
			    if (p1->xstart.i < p2->xstart.i) {
zindredo:		        sh_fb_Shade_ScanlineZ(raster, p1, p2,
				    cury, zbuf, 0, 0);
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
				goto zindredo;
			    }
			}
			/*
			 * Prepare for next scan line.   If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.zbreserr >= 0) {
				    p2->zstart.i += p2->edge.line_3d.zin2;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin4;
				} else {
				    p2->zstart.i += p2->edge.line_3d.zin1;
				    p2->edge.line_3d.zbreserr +=
					p2->edge.line_3d.zin3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		}			/* end if COL_RGB */
	    }			/* end if x clip not required */
	} else {		/* no zbuffering */
	    /*
	     * Two edge active scan conversion, x clip required
	     */
	    if (x_clip_required) {
		/*
		 * Two edge active scan conversion, x clip not required
		 */
		if (Get_Col_Type(p1->color_start) == COL_RGB) {
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
clipredo:		    if (p1->xstart.i < p2->xstart.i) {
				/* skip if trivial reject */
				if ((p1->xstart.i < rht_clip)
				  && (p2->xstart.i >= lft_clip)) {
				    if ((p1->xstart.i < lft_clip)
				      || (p2->xstart.i > rht_clip)) 
			                sh_fb_Shade_Scanline(raster, p1,
				           p2, cury, lft_clip, rht_clip);
				    else 
				        sh_fb_Shade_Scanline(raster, p1,
				           p2, cury, 0, 0);
				}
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
				goto clipredo;
			    }
			}
			/*
			 * Prepare for next scan line.   If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
				if (p2->edge.line_3d.gbreserr >= 0) {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin2;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin4;
				} else {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin1;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin3;
				}
				if (p2->edge.line_3d.bbreserr >= 0) {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin2;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin4;
				} else {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin1;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		} else {		/* if COL_INDEX */
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
clipindredo:		    if (p1->xstart.i < p2->xstart.i) {
				/* skip if trivial reject */
				if ((p1->xstart.i < rht_clip)
				  && (p2->xstart.i >= lft_clip)) {
				    if ((p1->xstart.i < lft_clip)
				      || (p2->xstart.i > rht_clip)) 
			                sh_fb_Shade_Scanline(raster, p1,
				           p2, cury, lft_clip, rht_clip);
				    else 
				        sh_fb_Shade_Scanline(raster, p1,
				           p2, cury, 0, 0);
				}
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
				goto clipindredo;
			    }
			}
			/*
			 * Prepare for next scan line.  If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		}			/* end if COL_RGB */
	    } else {		/* if x clip not required */
		/*
		 * Two edge active scan conversion, x clip not required
		 */
		if (Get_Col_Type(p1->color_start) == COL_RGB) {
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
			    if (p1->xstart.i < p2->xstart.i) {
redo:			        sh_fb_Shade_Scanline(raster, p1, p2,
				    cury, 0, 0);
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
			 * Prepare for next scan line.   If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_rgb.r += p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
				if (p2->edge.line_3d.gbreserr >= 0) {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin2;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin4;
				} else {
				    p2->color.c_rgb.g += p2->edge.line_3d.gin1;
				    p2->edge.line_3d.gbreserr +=
					p2->edge.line_3d.gin3;
				}
				if (p2->edge.line_3d.bbreserr >= 0) {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin2;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin4;
				} else {
				    p2->color.c_rgb.b += p2->edge.line_3d.bin1;
				    p2->edge.line_3d.bbreserr +=
					p2->edge.line_3d.bin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		} else {		/* if COL_INDEX */
		    do {		/* Repeat til aet & et are empty */
			p1 = paet->nxt;
			p2 = p1->nxt;

			if (cury >= top_clip) {
			    if (p1->xstart.i < p2->xstart.i) {
indredo:		        sh_fb_Shade_Scanline(raster, p1, p2,
				    cury, 0, 0);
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
				goto indredo;
			    }
			}
			/*
			 * Prepare for next scan line.  If the current Y runs
			 * off the bottom of the raster, then we are done.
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
				if (p2->edge.line_3d.breserr >= 0) {
				    p2->xstart.i += p2->edge.line_3d.in2;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in4;
				} else {
				    p2->xstart.i += p2->edge.line_3d.in1;
				    p2->edge.line_3d.breserr +=
					p2->edge.line_3d.in3;
				}
				if (p2->edge.line_3d.rbreserr >= 0) {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin2;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin4;
				} else {
				    p2->color.c_index.i +=
					p2->edge.line_3d.rin1;
				    p2->edge.line_3d.rbreserr +=
					p2->edge.line_3d.rin3;
				}
			    }
			    p2 = p1;
			    p1 = paet;
			}
		    } while (paet->nxt);
		}			/* end if COL_RGB */
	    }			/* end if x clip not required */
	}			/* end if zbuffered */
done: Clear_Et(FB_et);
      return (NULL);
    }				/* End of edge processing code block */
}				/* eof triangle shade */

#endif	/* SH_SMALL */
