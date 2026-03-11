#ident "@(#)testband.c	23.2 91/07/07 LIBSHAPES/DI SMI"  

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


/*
	Clip test routines
 */


#ifdef REF
#include <ref/config.h>
#endif

#include <sys/types.h>
#include "shapes.h"
#include "di/shapes.h"
#include "sh_SHAPE.h"
#include "di/shape.h"

/*-
 * Scans the given shape for the band in the Y range [top,bottom). It returns
 * an array of 4 X values that break the band into 5 rectangles: outside to
 * the left, left possibly touching, inside, right possibly touching, outside
 * to the right.
 *
 *  top    ----------+------------+----------+------------+----------
 *          Outside  |  Touching  |  Inside  |  Touching  |  Outside
 *  bottom ----------+------------+----------+------------+----------
 *		     ^spans[0]    ^spans[1]  ^spans[2]    ^spans[3]
 */
ENTRY      *
sh_testband(shape, ymin, ymax, spans)
    SHAPE       shape;
    FAST int    ymin,
                ymax;
    FAST int    spans[4];
{
    FAST ENTRY *sptr = Get_Shape(shape, shape_data);
    FAST ENTRY *rectangle_above_band;
    FAST short  x0,
                y0,
                x1,
                y1;
    short       ylast;
    short       gray = 0;
    if (ymax <= shape->SHAPE_YMIN || ymin >= shape->SHAPE_YMAX ||
	Get_Shape(shape, SHAPE_EMPTY)) {
	spans[0] = 0;
	spans[1] = 0;
	spans[2] = 0;
	spans[3] = 0;
	return sptr;
    }
    if (ymin < shape->SHAPE_YMIN || ymax > shape->SHAPE_YMAX) {
	spans[0] = shape->SHAPE_XMIN;
	spans[1] = shape->SHAPE_XMIN;
	spans[2] = shape->SHAPE_XMIN;
	spans[3] = shape->SHAPE_XMAX;
	return sptr;
    }
    if (Get_Shape(shape, SHAPE_RECT)) {
	spans[0] = spans[1] = shape->SHAPE_XMIN;
	spans[2] = spans[3] = shape->SHAPE_XMAX;
	return sptr;
    }
    spans[0] = shape->SHAPE_XMAX;
    spans[1] = shape->SHAPE_XMIN;
    spans[2] = shape->SHAPE_XMAX;
    spans[3] = shape->SHAPE_XMIN;
    /* fast down to the topmost rectangle that intersects the band */
    while (*sptr != Y_EOL) {
	if (sptr[1] > ymin)
	    break;
	do
	    sptr += 2;
	while (*sptr != X_EOL);
	sptr++;
    }
    rectangle_above_band = sptr;
    ylast = *sptr;
    if (ymin < sptr[0])
	gray = 1;
    while (*sptr != Y_EOL) {
	y0 = *sptr++;
	y1 = *sptr++;
	if (y0 >= ymax) {	/* Off the bottom */
	    if (y0 != ylast && ymax > ylast)	/* If we're missing a band, */
		gray = 1;	/* everywhere could be touching. */
	    break;
	}
	if (y0 != ylast)	/* If we're missing a band, */
	    gray = 1;		/* everywhere could be touching. */
	ylast = y1;
	if (*sptr != X_EOL) {
	    x0 = *sptr++;
	    x1 = *sptr++;
	    if (y1 > ymin) {
		while (*sptr != X_EOL) {	/* Only consider the leftmost
						 * box */
		    if (sptr[1] > spans[3])
			spans[3] = sptr[1];
		    sptr += 2;
		}
		if (x0 < spans[0])
		    spans[0] = x0;
		if (x0 > spans[1])
		    spans[1] = x0;
		if (x1 < spans[2])
		    spans[2] = x1;
		if (x1 > spans[3])
		    spans[3] = x1;
	    } else
		while (*sptr != X_EOL)
		    sptr += 2;
	} else
	    gray = 1;		/* everywhere could be touching. */
	sptr++;
    }
    if (gray)
	spans[1] = spans[2];
    return rectangle_above_band;
}
