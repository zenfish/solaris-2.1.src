#ifndef lint
static char sccsid[] = "@(#)miregion.c 24.1 90/08/06";
#endif

/*
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.
                        All Rights Reserved
*/


#include <server/server.h>
#include <portable/portable.h>

#include <palloc/palloc.h>
#include <X11server/miscstruct.h>
#include <X11server/regionstr.h>

/*
 * The functions in this file implement the Region abstraction used extensively
 * throughout the X11 sample server. A Region is simply an area, as the name
 * implies, and is implemented as a "y-x-banded" array of rectangles. To
 * explain: Each Region is made up of a certain number of rectangles sorted
 * by y coordinate first, and then by x coordinate.
 *
 * Furthermore, the rectangles are banded such that every rectangle with a
 * given upper-left y coordinate (y1) will have the same lower-right y
 * coordinate (y2) and vice versa. If a rectangle has scanlines in a band, it
 * will span the entire vertical distance of the band. This means that some
 * areas that could be merged into a taller rectangle will be represented as
 * several shorter rectangles to account for shorter rectangles to its left
 * or right but within its "vertical scope".
 *
 * An added constraint on the rectangles is that they must cover as much
 * horizontal area as possible. E.g. no two rectangles in a band are allowed
 * to touch.
 *
 * Whenever possible, bands will be merged together to cover a greater vertical
 * distance (and thus reduce the number of rectangles). Two bands can be merged
 * only if the bottom of one touches the top of the other and they have
 * rectangles in the same places (of the same width, of course). This maintains
 * the y-x-banding that's so nice to have...
 */

typedef BoxRec BOX;	/* this is to cut down on some gratuitous edits */

/*****************************************************************
 *   RegionCreate(rect, size)
 *     This routine does a simple malloc to make a structure of
 *     REGION of "size" number of rectangles.
 *****************************************************************/

RegionPtr
miRegionCreate(rect, size)
    register BOX *rect;
    register int size;
{
    register RegionPtr temp;       /*   new region  */

    size = max(1, size);
    temp = (RegionPtr ) palloc (NO_POOL, sizeof (RegionRec));
    temp->rects = (BOX *) palloc (NO_POOL, size * (sizeof(BOX)));
    if (rect == (BOX *)NULL) {
        temp->numRects = 0;
        temp->extents.x1 = 0;
        temp->extents.y1 = 0;
        temp->extents.x2 = 0;
        temp->extents.y2 = 0;
    }
    else {
        temp->extents = *rect;
        temp->rects[0] = *rect;
        temp->numRects = 1;
    }
    temp->size = size;
    return(temp);
}
