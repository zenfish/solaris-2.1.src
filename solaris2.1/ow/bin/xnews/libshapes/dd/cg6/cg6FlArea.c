#ident "@(#)cg6FlArea.c	23.7 92/06/17 SHAPES/CG6 SMI"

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
 *       @@@   @@@@   @@@@@   @@@   
 *      @   @  @   @  @      @   @
 *      @@@@@  @@@@   @@@@   @@@@@
 *      @   @  @  @   @      @   @
 *      @   @  @   @  @@@@@  @   @
 *
 *	Fill area generated from edge table clipped to single rectangle
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/shape.h"
#include "di/sh_ET.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ras.h"
#include "rasRop.h"
#include "ras_mac.h"



/*
 *	Fill area generated from edge table clipped to single rectangle. The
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
 *	Other edge processing simplifications can be made (especially
 * if the hardware has quad fill capability) if it is know that the area
 * is "two edge active", i.e., there are never more than two active edges per
 * scanline.  In cases like this, there is no need to resort edges after
 * processing each scanline.  Also, since there is never more than one edge
 * pair per scanline, one of the inner edge processing loops can be removed.
 * If the hardware has quad fill capability and hardware rectangle clipping
 * support, software scan conversion can be completely eliminated in this
 * case also (when no curved edges exist).  A relatively simple test for the
 * two_edge_active case can be made during edge structure initialization which
 * takes advantage of the fact that edges are always presented to this routine
 * in a continuous manner, i.e., the end point of one edge is the starting
 * point of the next edge in the edge list (unless a subpath ends at the
 * current edge).  The test is designed to never give a false positive while
 * attempting to reasonably limit the false negatives without adversly
 * affecting edge initialization performance.  For example, if a discontinuity
 * in y is detected from one edge to the next, the two edge active test will
 * fail even though each of the subpaths may not intersect each other
 * vertically and may not each contain more than two active edges.
 */


sh_cg6_Area_Rect(raster, et)
 	RASTER	raster;
  	POLY_EDGE *et;
{
extern	SHAPE	sh_shape_temp2;
 	POLY_EDGE aet[1];	/* active edge table */

FAST 	POLY_EDGE	*p1, *p2;
	POLY_EDGE	*pet, *paet, *p1sav, *p2sav;
  	Sgn32	temp;
	Unsgn32	num_edges = 0;
	Unsgn32	num_vert_edges = 0;
	Unsgn32	num_horiz_edges = 0;
	Unsgn32	num_curved_edges = 0;
	Unsgn32	ydir_changes = 0;
	Sgn32	xmin = SH_XMAX,		/* total area bounding box */
		ymin = SH_YMAX,
		xmax = SH_XMIN,
		ymax = SH_YMIN;
	FBATTR	*attrs = FB_attrs;


    	if ((attrs->fill_style != CTX_FILL_SOLID) && (!SCR_fast_fill(raster->ras_screen)))
	    return(sh_fb_Area_Shape(raster,et));


    {	/* Start of edge initialization code block */

FAST 	Sgn32	dx, dy;
	Sgn32	ftmp;
	Unsgn32	ydir_changed = 0;
	Sgn32	prev_ydir = 0;


    	/* Initialize the edge values */
    	p1 = et[0].nxt;
    	p2 = et;

    	while (p1)
	  {
           if ((p1->edge_type == LINE_EDGE_TYPE) ||
               (p1->edge_type == LINE_EDGE_TYPE_FLT))
             {
	      /* convert floats to integers */
	      if (p1->edge_type & EDGE_TYPE_FLT)
	        {
		 p1->edge_type &= ~EDGE_TYPE_FLT;
		 p1->xstart.i = p1->xstart.f;
		 p1->ystart.i = p1->ystart.f;
		 p1->xend.i = p1->xend.f;
		 p1->yend.i = p1->yend.f;
	        }
	      else			/* convert fracts to integers */
	        {
		 p1->xstart.i = lfloorfr(p1->xstart.i);
		 p1->ystart.i = lfloorfr(p1->ystart.i);
		 p1->xend.i = lfloorfr(p1->xend.i);
		 p1->yend.i = lfloorfr(p1->yend.i);
	        }
	      if ((dy = (p1->yend.i - p1->ystart.i)) == 0)
	        {			/* discard horizontal edges */
	    	 num_horiz_edges++;
	    	 p1 = p2->nxt = p1->nxt;
	    	 continue;
       	        }

		/* For all edges y min must be lowest */
       	      if (dy < 0)		/* if edge decreases in y */
	        {
		 dy = -dy;
	    	 swap_coord (p1->xstart.i, p1->xend.i, temp);
	    	 swap_coord (p1->ystart.i, p1->yend.i, temp);
	    	 p1->direction = EDGE_DECREASES;
	    	 if (p1->direction != prev_ydir)
		   {			/* if there is a previous edge */
		    if (p2 != et)
		      {		
		    	ydir_changes++;
		    	ydir_changed++;
		      }
		    prev_ydir = p1->direction;
	    	   }
		 else 			/* if discontinuous in y */
		    if ((p2 != et) && (p1->yend.i != p2->ystart.i)) 
		      ydir_changes++;
       	        }
	      else			/* edge increases in y */
	        {
	    	 p1->direction = EDGE_INCREASES;
	    	 if (p1->direction != prev_ydir)
		   {			/* if there is a previous edge */
		    if (p2 != et)
		      {		
		    	ydir_changes++;
		    	ydir_changed++;
		      }
		    prev_ydir = p1->direction;
	    	   }
		 else 			/* if discontinuous in y */
		    if ((p2 != et) && (p1->ystart.i != p2->yend.i)) 
		      ydir_changes++;
	        }
	      if (p1->ystart.i < ymin) ymin = p1->ystart.i;
	      if (p1->yend.i > ymax) ymax = p1->yend.i;
	      if ((dx = (p1->xend.i - p1->xstart.i)) >= 0)
		   {
		     if (!dx) num_vert_edges++;
		     if (dy > dx) p1->edge.line_2d.in1 =
			p1->edge.line_2d.in2 = 0;  /* octant 2 */
		     else
		       {
			 p1->edge.line_2d.in1 =
			    p1->edge.line_2d.in2 = (dx / dy); /* octant 1 */
			 dx %= dy;
		       }
		     p1->edge.line_2d.in2 += 1;
		     p1->edge.line_2d.in3 = p1->edge.line_2d.in4 =
			p1->edge.line_2d.breserr = dx;
		     p1->edge.line_2d.breserr -= 1;
		     p1->edge.line_2d.in4 -= dy;
		   }
		 else
		   {
		     dx = -dx;
		     if (dy > dx) p1->edge.line_2d.in1 =
			p1->edge.line_2d.in2 = 0;  /* octant 3 */
		     else
		       {
			 p1->edge.line_2d.in1 =
			     p1->edge.line_2d.in2 = -(dx / dy); /* octant 4 */
			 dx %= dy;
		       }
		     p1->edge.line_2d.in2 -= 1;
		     p1->edge.line_2d.in3 = dx;
		     p1->edge.line_2d.in4 = p1->edge.line_2d.breserr = dx - dy;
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
	      }
	    else /* have curved edge */
	      {
		SHAPE shape;

		if (p1->edge_type & CURVE_EDGE_TYPE)
		  /* Create pixel description of curve */
		  sh_fb_edge_curve_2d(raster, p1);

		shape = p1->edge.curve_2d.shape;

		/* 
		 * Convert to integer for poly scan (middle 
		 * control points are no longer used) 
		 */
		p1->xstart.i = lfloorfr(p1->xstart.i);
		p1->ystart.i = lfloorfr(p1->ystart.i);
		p1->xend.i = lfloorfr(p1->xend.i);
		p1->yend.i = lfloorfr(p1->yend.i);

	        if ((dy = (p1->yend.i - p1->ystart.i)) == 0)
	          {				/* discard horizontal edges */
	    	   num_horiz_edges++;
		   if (shape) Destroy_Shape(shape);
	    	   p1 = p2->nxt = p1->nxt;
	    	   continue;
       	          }

		num_curved_edges++;
		if (dy < 0)		/* if edge decreases in y */
		  {
		   dy = -dy;
	    	   swap_coord (p1->xstart.i, p1->xend.i, temp);
	    	   swap_coord (p1->ystart.i, p1->yend.i, temp);
	    	   p1->direction = EDGE_DECREASES;
	    	   if (p1->direction != prev_ydir)
		     {			/* if there is a previous edge */
		      if (p2 != et)
		        {		
		    	 ydir_changes++;
		   	 ydir_changed++;
		        }
		      prev_ydir = p1->direction;
	    	     }
		   else 			/* if discontinuous in y */
		     if ((p2 != et) && 
			 (p1->yend.i != p2->ystart.i)) ydir_changes++;
		  }
		else
		  {
		   p1->direction = EDGE_INCREASES;
		   if (p1->direction != prev_ydir)
		    {			/* if there is a previous edge */
		     if (p2 != et)
		       {		
			ydir_changes++;
			ydir_changed++;
		       }
		     prev_ydir = p1->direction;
		    }
		   else 			/* if discontinuous in y */
		    if ((p2 != et) && 
			(p1->ystart.i != p2->yend.i)) ydir_changes++;
		  }

		/* Find X & Y extremes */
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
		p1->xstart.i = (*p1->edge.curve_2d.y_ptr +
				 *(p1->edge.curve_2d.y_ptr+1))/2;
		if ( *(p1->edge.curve_2d.y_ptr) <=
			*(p1->edge.curve_2d.y_ptr + 5)) 
		p1->xend.i = p1->xstart.i + 1;
		else p1->xend.i = p1->xstart.i - 1;
		p1->edge.curve_2d.y_ptr += 5;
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

    }	/* End of edge initialization code block */


    {	/* Start of edge processing code block */
FAST	Sgn32		lft_x, rht_x;
FAST	Sgn32		lft_clip, rht_clip;
	Sgn32		top_clip, btm_clip;
FAST 	Sgn32       	winding_num;
FAST 	Sgn32       	cury;
FAST	Sgn32		next_y;
  	Unsgn32       	fill_evenodd;
  	Unsgn32       	x_clip_required = 0; /* assume no clipping until set */
	Sgn32		ysize, alloc_size;
	SHAPE		shape;
	Unsgn32		two_edge_active = 0;


    	fill_evenodd = (Sgn32) FB_area_style & CTX_FILL_EVENODD;


       /*
   	* Determine if clipping is required. Clipping is required when area
   	* bounding box overlaps the raster clip shape rectangle. 
   	* The area is rejected if the bounding box is found to lie totally
   	* outside of the raster clip rectangle and clipping overhead is
	* disabled if the area bounding box lies homogeneously within
	* the clip rectangle.
   	*/

    	top_clip = raster->ras_clip_shape.SHAPE_YMIN;
    	btm_clip = raster->ras_clip_shape.SHAPE_YMAX;
    	lft_clip = raster->ras_clip_shape.SHAPE_XMIN;
    	rht_clip = raster->ras_clip_shape.SHAPE_XMAX;

    	if ((xmin >= rht_clip) || (xmax < lft_clip)) goto clean_up;
    	if ((ymin >= btm_clip) || (ymax < top_clip)) goto clean_up;
    	if (xmin < lft_clip) x_clip_required++;
    	if (xmax > rht_clip) x_clip_required++;

	/* if cursor needs to be removed, do it */
	CHK_CURSOR_DEV(raster, ymin, ymax, xmin, xmax);

	Begin_Area_Shape_Macros (raster);

    	/* check for single perfect rectangle */
    	if ((num_edges == 2) && (num_vert_edges == 2))
	  {
	    if (xmin < lft_clip) xmin = lft_clip;
	    if (xmax > rht_clip) xmax = rht_clip;
	    if (ymin < top_clip) ymin = top_clip;
	    if (ymax > btm_clip) ymax = btm_clip;

	    Shape_Fill_Rect (xmin, ymin, xmax, ymax);

	    goto done;
   	  }	


	/*
	 * if there was only one minimum y and one maximum y assume no
	 * scanline has more than one x span.
	 */

	two_edge_active = ydir_changes <= 2 && num_vert_edges != num_edges;

    	       /*
     		* Sort edge table on y, and on x within a y bucket.
                * Simply re-insert items that are out of order.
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
    

	       /* VERTICAL EDGES ONLY
 		* In this case we needn't worry about:
 		*    bresenham stepping
 		*    resorting edges in active edge table with each
 		* Still need to worry about
 		*    clipping
 		*    fill rules.
 		*/

    		/* Check for the vertical case again */
    	    if (num_vert_edges == num_edges)
      	      {
		do			/* Repeat til aet & et are empty */
		  {	
	  	       /*
	   		* Get current edges out of edge table (et)
			* and put in active edge table (aet).
	   		*/
	    	    p1 = paet;
	    	    while (pet && cury >= pet->ystart.i)
		      {
			while ((p1->nxt) && (p1->nxt->xstart.i<pet->xstart.i))
		    	    p1 = p1->nxt; 
			p2 = p1->nxt;
	    		p1->nxt = pet;
	    		pet = pet->nxt;
	    		p1->nxt->nxt = p2;
	    	      }
               /*
           	*  We can figure next cur_y for shapes by location
           	*  of either the next segment, or the minimum of the 
	   	*  currently active yend's.
           	*/
	  	    p1 = paet;
          	    next_y = (pet) ? pet->ystart.i : p1->nxt->yend.i;
	  	    while (p1->nxt)
		      {
	    	    	if (next_y > p1->nxt->yend.i) 
	      	    	    next_y = p1->nxt->yend.i;
	    		p1 = p1->nxt;
	  	      }
			
	       /*
	        * do set up for y clipping 
	        */
	            if (cury < top_clip)
	              {
	               if (next_y <= top_clip)  /* rect is all above */
	               	  {
	               	   goto next_vert_scan;
	               	  }
	               else
	                  if (next_y > btm_clip) /* rect spans top to bot */
	               	    {
	               	     cury = top_clip;
	               	     next_y = btm_clip;
	               	    }
	                  else	       /* rect straddles top border */         
	               	     cury = top_clip;
	              }
	            else  /* May straddle bottom; 
			   * we assume cury < btm_clip 
			   */
		       next_y = (next_y > btm_clip) ? btm_clip : next_y;


	       /*
		* Generate the current (active) scanline segments.
	   	* We are guaranteed that the edges come in pairs.
	   	* Don't include scanlines outside clipping bound
		* Note: this clipping is still insufficient for other
		* than a rectanular clip area.
	   	*/

	     		if (fill_evenodd)	/* use even-odd fill rule */
			  {
			    p1 = paet->nxt;
			    while (p1)
			      {
		   		p2 = p1->nxt;
		   		/* clip span against borders */
		   		lft_x = (p1->xstart.i > lft_clip)
				    ? p1->xstart.i : lft_clip;
		   		rht_x = (p2->xstart.i < rht_clip)
				    ? p2->xstart.i : rht_clip;
		   	       /*
		    		* don't include rightmost pixel of scanline
		    		* by convention
		    		*/
		   		if (lft_x < rht_x)
	    			    Shape_Fill_Rect(lft_x,cury,rht_x,next_y);
		   		p1 = p2->nxt;
			      }
	     		  } 
	     		else	/* non-zero winding # */
			  { 
			    p1 = p2 = paet->nxt;
			    while (p1)
			      {
		   		winding_num = p2->direction;
		   		while (p1->nxt && winding_num)
				  {
		      		    p1 = p1->nxt;
		      		    winding_num += p1->direction;
		   		  }
		   		/* clip span against borders */
		   		lft_x = (p2->xstart.i > lft_clip)
				    ? p2->xstart.i : lft_clip;
		   		rht_x = (p1->xstart.i < rht_clip)
		        	    ? p1->xstart.i : rht_clip;
		   	       /*
		    		* don't include rightmost pixel of scanline
		    		* by convention
		    		*/
		   		if (lft_x < rht_x)
	    			    Shape_Fill_Rect(lft_x,cury,rht_x,next_y);
		   		p1 = p2 = p1->nxt;
			      }
	     		  }  /* end of non-zero winding # */

		       /*
	   		* Prepare for next scan line.
			* If the current Y runs off
	   		* the bottom of the raster, then we are done.
	   		*/
next_vert_scan:
	  	    cury = next_y;
	  	    if (cury >= btm_clip) goto done;

	  		/* Remove active edges when cury >= ymax */
	  	    p1 = paet;
	  	    while (p1->nxt)
	  		if (cury >= p1->nxt->yend.i)
			  {
	     		    if (p1->nxt->edge_type == SHAPE_EDGE_TYPE)
				Destroy_Shape(p1->nxt->edge.curve_2d.shape);
	     		    p1->nxt = p1->nxt->nxt;
	  		  }
			else p1 = p1->nxt;

		  } while (paet->nxt || pet); /* end of loop thru edge table */
		goto done;
    	      }



	       /*
		*  TWO EDGE ACTIVE
		*  Optimized scan conversion for two edge active areas
		*/

    	    if (two_edge_active)
	      {
    	       /*
     		* Two edge active scan conversion, x clip required
     		*/
		if (x_clip_required)
		  {
	    	    do			/* Repeat til aet & et are empty */
		      {
	      	       /*
	       		* Get current edges out of edge table (et)
			* and put in active edge table (aet).
	       		*/
			p1 = paet;
			while (pet && cury >= pet->ystart.i)
			  {
		    	   while((p1->nxt)&&(p1->nxt->xstart.i<pet->xstart.i))
				p1 = p1->nxt;
		    	   if ((p1->nxt) && (p1->nxt->xstart.i==pet->xstart.i)
				&& (p1->nxt->xend.i < pet->xend.i))
				    p1 = p1->nxt;
		    	   p2 = p1->nxt;
		    	   p1->nxt = pet;
		    	   pet = pet->nxt;
		    	   p1->nxt->nxt = p2;
			  }

	      	       /*
	       		* Generate the current (active) scanline segments.
	       		* We are guaranteed that the edges come in pairs.
			* Don't include scanlines outside clipping bound
			* Note: this clipping is still insufficient for other
			* than a two edge active area.
	       		*/

			p1 = paet->nxt;
			p2 = p1->nxt;
		
			if (cury >= top_clip)
			  {
		    		/* clip span against borders */
redo_clipped:	    	    lft_x = (p1->xstart.i > lft_clip)
				? p1->xstart.i : lft_clip;
		    	    rht_x = (p2->xstart.i < rht_clip)
				? p2->xstart.i : rht_clip;
		    	       /*
		     		* don't include rightmost pixel of scanline
		     		* by convention
		     		*/
			    if (lft_x < rht_x)
		        	Shape_Fill_Rect(lft_x,cury,rht_x,(cury + 1));
			/*
			 * This resort is unfortunately necessary
			 * for triangles.
			 */
			    else if (p1->xstart.i > p2->xstart.i)
			      {
				paet->nxt = p2;
				p1->nxt = p2->nxt;
				p2 = p1;
				p1 = paet->nxt;
				p1->nxt = p2;
				goto redo_clipped;
			      }
			  }

		       /*
	       		* Prepare for next scan line.   If the current Y
			* runs off the bottom of the raster, then we are done.
	       		*/

			if (++cury >= btm_clip) goto done;

			/* remove active edges when cury >= ymax */
			/* update active edges in active edge table */
			while (p2 != paet)
			  {
		    	    if (p2->edge_type == LINE_EDGE_TYPE)
			      {
				if (cury >= p2->yend.i) p1->nxt = p2->nxt;
				else
				  {
			    	    if (p2->edge.line_2d.breserr >= 0)
				      {
					p2->xstart.i += p2->edge.line_2d.in2;
					p2->edge.line_2d.breserr +=
					    p2->edge.line_2d.in4;
			    	      }
				    else
				      {
					p2->xstart.i += p2->edge.line_2d.in1;
					p2->edge.line_2d.breserr +=
					    p2->edge.line_2d.in3;
			    	      }
				  }
		    	      }
			    else
			      {
				if (cury >= p2->yend.i)
				  {
			    	    Destroy_Shape(p2->edge.curve_2d.shape);
			    	    p1->nxt = p2->nxt;
				  }
				 else
				  {
				    p2->xstart.i =
					(*p2->edge.curve_2d.y_ptr +
					    *(p2->edge.curve_2d.y_ptr+1)) >> 1;
				    p2->edge.curve_2d.y_ptr += 5;
				  }
		    	      }
		    	    p2 = p1;
		    	    p1 = paet;
			  }
	    	      } while (paet->nxt || pet);
		  }
		else			/* if x clip not required */
		  {
		       /*
     			* Two edge active scan conversion, x clip not required
     			*/

	    		/* if no curved edges and no y clipping necessary */
	    	    if ((!num_curved_edges) && (ymin > top_clip)
			&& (ymax < btm_clip))
		      {
		       /* 
		 	* Extract all polygon edges into a decreasing y edge
			* list and an increasing y edge list.
		 	*/
			p1 = pet;
			p1sav = p1;
			pet = pet->nxt;
			p2 = pet;
			p2sav = p2;
			pet = pet->nxt;

			while (pet)
			  {
		    	    if (pet->direction == p1->direction)
			      {
				p1->nxt = pet;		    
				p1 = p1->nxt;
		    	      }
			    else
			      {
				p2->nxt = pet;
				p2 = p2->nxt;
		    	      }
		    	    pet = pet->nxt;
			  }

			/* terminate lists */
			p1->nxt = NULL;
			p2->nxt = NULL;

			/* reset to start of list */
			p1 = p1sav;
			p2 = p2sav;
		
			/* swap left and right edge lists if necessary */
			if ((p1->xstart.i > p2->xstart.i)
			    || ((p1->xstart.i == p2->xstart.i)
		    	    && (p1->xend.i > p2->xend.i)))
			  {
			    p1sav = p1;
			    p1 = p2;
			    p2 = p1sav;
			  }
		


		       /*
		 	* Note: lft_clip and rht_clip have already been set
			* above to the raster clip coordinates.
			* Old clip window was saved in Begin macro.
		 	*/
			FBC_ST(fbc,fbc_CLIPMINX,lft_clip - raster->ras_base.x);
			FBC_ST(fbc,fbc_CLIPMAXX,rht_clip - raster->ras_base.x);

			cury = p1->ystart.i;

			do
			  {
			   /*
		 	    * Render quads from top to bottom of edge list
		 	    * each with its top an bottom clipped by the
			    * hardware clipping rectangle so that no more
			    * than 4 edges ever exist during filling.
		 	    */
		    	    FBC_ST(fbc,fbc_CLIPMINY,cury - raster->ras_base.y);
		    	    if (p1->yend.i <= p2->yend.i)
			      {
		FBC_ST(fbc, fbc_CLIPMAXY, p1->yend.i - 1 - raster->ras_base.y);
				Shape_Fill_Quad(p1->xstart.i, p1->ystart.i,
						p2->xstart.i, p2->ystart.i,
						p2->xend.i, p2->yend.i,
						p1->xend.i, p1->yend.i);
				cury = p1->yend.i;
				if (p1->yend.i == p2->yend.i) p2 = p2->nxt;
				p1 = p1->nxt;
		    	      }
			    else
			      {
		FBC_ST(fbc, fbc_CLIPMAXY, p2->yend.i - 1 - raster->ras_base.y);
				Shape_Fill_Quad(p1->xstart.i, p1->ystart.i,
						p2->xstart.i, p2->ystart.i,
						p2->xend.i, p2->yend.i,
						p1->xend.i, p1->yend.i);
				cury = p2->yend.i;
				p2 = p2->nxt;
		    	      };
			  } while (p1);
	    	      }
		    else   	/* if curved edges or y needs clipped */
		      {
			do		/* Repeat til aet & et are empty */
			  {
			   /*
			    * Get current edges out of edge table (et)
			    * and put in active edge table (aet).
			    */
			    p1 = paet;
			    while (pet && cury >= pet->ystart.i)
			      {
				while ((p1->nxt) &&
				    (p1->nxt->xstart.i<pet->xstart.i))
				        p1 = p1->nxt;
				if ((p1->nxt) &&
				    (p1->nxt->xstart.i == pet->xstart.i)
				        && (p1->nxt->xend.i < pet->xend.i))
					    p1 = p1->nxt;
				p2 = p1->nxt;
				p1->nxt = pet;
				pet = pet->nxt;
				p1->nxt->nxt = p2;
			      }

			   /*
			    * Generate the current (active) scanline segments.
			    * We are guaranteed that the edges come in pairs.
			    * Don't include scanlines outside clipping bound
			    * Note: this clipping is still insufficient for
			    * other than a two edge active area.
			    */

			    p1 = paet->nxt;
			    p2 = p1->nxt;
			    if (cury >= top_clip)
			      {
redo:				if (p1->xstart.i < p2->xstart.i)
		        	    Shape_Fill_Rect(p1->xstart.i, cury,
						    p2->xstart.i, (cury + 1));
			    /*
			     * This resort is unfortunately necessary
			     * for triangles.
			     */
				else if (p1->xstart.i > p2->xstart.i)
				  {
				    paet->nxt = p2;
				    p1->nxt = p2->nxt;
				    p2 = p1;
				    p1 = paet->nxt;
				    p1->nxt = p2;
				    goto redo;
				  }
			      }

			   /*
			    * Prepare for next scan line.   If the current Y
			    * runs off the bottom of the raster, then we are
			    * done.
			    */

			    if (++cury >= btm_clip) goto done;

			    /* remove active edges when cury >= ymax */
			    /* update active edges in active edge table */
			    while (p2 != paet)
			      {
				if (p2->edge_type == LINE_EDGE_TYPE)
				  {
				    if (cury >= p2->yend.i) p1->nxt = p2->nxt;
				    else
				      {
					if (p2->edge.line_2d.breserr >= 0)
					  {
					    p2->xstart.i +=
						p2->edge.line_2d.in2;
					    p2->edge.line_2d.breserr +=
						p2->edge.line_2d.in4;
					  }
					else
					  {
					    p2->xstart.i +=
						p2->edge.line_2d.in1;
					    p2->edge.line_2d.breserr +=
						p2->edge.line_2d.in3;
					  }
				      }
				  }
				else
				  {
				    if (cury >= p2->yend.i)
				      {
					Destroy_Shape(p2->edge.curve_2d.shape);
					p1->nxt = p2->nxt;
				      }
				    else
				      {
				    	p2->xstart.i=
					    (*p2->edge.curve_2d.y_ptr +
					      *(p2->edge.curve_2d.y_ptr+1))>>1;
				    	p2->edge.curve_2d.y_ptr += 5;
				      }
				  }
				p2 = p1;
				p1 = paet;
			      }
			  } while (paet->nxt || pet);
		      }
		  }			/* end if x clip not required */
    	      }
	    else
	      {				/* if not two edge active */
    	       /*
     		* GENERIC SCAN CONVERSION
		* Always x clipped
     		*/
		do			/* Repeat til aet & et are empty */
		  {
	  	       /*
	   		* Get current edges out of edge table (et)
			* and put in active edge table (aet).
	   		*/
	   	    p1 = paet;
	    	    while (pet && cury >= pet->ystart.i)
		      {
			while ((p1->nxt)&&(p1->nxt->xstart.i < pet->xstart.i))
		    	    p1 = p1->nxt; 
			p2 = p1->nxt;
	    		p1->nxt = pet;
	    		pet = pet->nxt;
	    		p1->nxt->nxt = p2;
	    	      }

	  	       /*
	   		* Generate the current (active) scanline segments.
	   		* We are guaranteed that the edges come in pairs.
	   		* Don't include scanlines outside clipping bound
			* Note: this clipping is still insufficient for
			* other than a rectanular clip area.
	   		*/

	    	    if (cury >= top_clip)
		      {
			if (fill_evenodd)	/* use even-odd fill rule */
			  {
		    	    p1 = paet->nxt;
		   	    while (p1)
			      {
				p2 = p1->nxt;
				/* clip span against borders */
				lft_x = (p1->xstart.i > lft_clip)
			    	    ? p1->xstart.i : lft_clip;
				rht_x = (p2->xstart.i < rht_clip)
			    	    ? p2->xstart.i : rht_clip;
			       /*
			 	* don't include rightmost pixel of scanline
			 	* by convention
			 	*/
				if (lft_x < rht_x)
		        	  Shape_Fill_Rect(lft_x,cury,rht_x,(cury + 1));
				p1 = p2->nxt;
		   	      }
			  }
			else		/* use non-zero winding # */
			  { 
		    	    p1 = p2 = paet->nxt;
		    	    while (p1)
			      {
				winding_num = p2->direction;
				while (p1->nxt && winding_num)
				  {
			    	    p1 = p1->nxt;
			    	    winding_num += p1->direction;
				  }
				/* clip span against borders */
				lft_x = (p2->xstart.i > lft_clip)
			    	    ? p2->xstart.i : lft_clip;
				rht_x = (p1->xstart.i < rht_clip)
			    	    ? p1->xstart.i : rht_clip;
			       /*
			 	* don't include rightmost pixel of scanline
			 	* by convention
			 	*/
				if (lft_x < rht_x)
		        	  Shape_Fill_Rect(lft_x,cury,rht_x,(cury + 1));
				p1 = p2 = p1->nxt;
		    	      }
			  }
	    	      }

	  	       /*
	   		* Prepare for next scan line.   If the current Y
			* runs off the bottom of the raster, then we are done.
	   		*/

	    	    if (++cury >= btm_clip) goto done;

	    		/* Remove active edges when cury >= ymax */
	    	    p1 = paet;
	    	    while (p1->nxt)
	    		if (cury >= p1->nxt->yend.i)
			  {
			    if (p1->nxt->edge_type == SHAPE_EDGE_TYPE)
		    		Destroy_Shape(p1->nxt->edge.curve_2d.shape);
	        	    p1->nxt = p1->nxt->nxt;
	    		  }
			else p1 = p1->nxt;

	    		/* update active edges in active edge table */
	    	    p1 = paet;
	    	    while (p1->nxt)
		      {
			p1 = p1->nxt;
			if (p1->edge_type == LINE_EDGE_TYPE)
			  {
	  	    	    if (p1->edge.line_2d.breserr >= 0)
			      {
	    			p1->xstart.i += p1->edge.line_2d.in2;
	    			p1->edge.line_2d.breserr +=
				    p1->edge.line_2d.in4;
		    	      }
			    else
			      {
	    			p1->xstart.i += p1->edge.line_2d.in1;
	    			p1->edge.line_2d.breserr +=
				    p1->edge.line_2d.in3;
	  	    	      }
			  }
			else
			  {
	  	    	    p1->xstart.i = (*p1->edge.curve_2d.y_ptr +
				*(p1->edge.curve_2d.y_ptr+1))>>1;
	  	    	    p1->edge.curve_2d.y_ptr += 5;
			  }
	    	      }

      	    	       /*
			* Resort on > xstart.i since previous step may
			* have crossed edges.
			*/
      	    	    if (paet->nxt)
			do
			  {
	  	    	    p1 = paet;
	  	    	    p2 = p1->nxt;
	  	    	    temp = 0;
	  	    	    while (p2->nxt)
	    			if (p2->xstart.i > p2->nxt->xstart.i)
			      {
	      		    	p1->nxt = p2->nxt;
	      		    	p2->nxt = p2->nxt->nxt;
	      		    	p1->nxt->nxt = p2;
	      		    	p1 = p1->nxt;
	      		    	temp = 1;
	    		      }
			    else
			      {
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
	End_Area_Shape_Macros (raster);
	Clear_Et(FB_et);
      	return (~NULL);
    	}			/* End of edge processing code block */

clean_up:
    if (num_curved_edges)       /* destroy intermediate curve shapes */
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

  }  				/* eof areaShape */
