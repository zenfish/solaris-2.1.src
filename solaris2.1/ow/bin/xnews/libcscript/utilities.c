#ident "@(#)utilities.c	24.6 91/07/06 LIBCSCRIPT SMI"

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
 * miscellaneous internal cscript utilites.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"
#include <cscript/cscript.h>

#ifdef NEWSHAPE
#define Real float
#else
#define Real fract
#endif /* NEWSHAPE */
/* --- Initialized data --- */

RASTER cv_theEmptyRaster = NULL;
CONTEXT cv_theScratchContext = NULL;


/* --- CScript private routines --- */


int
cv_pointinshape(shape, x, y)
    register SHAPE shape;
    register int x, y;
{
    if (Get_Shape(shape, SHAPE_EMPTY))
        return 0;
    return PointIn_Shape(shape, x, y);
}

/*
 * cv_cast_point_to_fracts()
 */

int
cv_cast_point_to_fracts (p, x, y)
  register POINT* p;
  register fract* x;
  register fract* y;
{
    if ( !p )
        return(0);

    switch (Point_Type (p)) {
      case PT_BIN2H:		/* Have fract, want fract. */
      case PT_BIN2D:		/* Have fract, want fract. */
	*x = p->i.x;
	*y = p->i.y;
	break;

      case PT_FLT2D:		/* Have float, want fract. */
	*x = fractf (p->f.x);
	*y = fractf (p->f.y);
	break;

      default:
	assert (Point_Type (p) == PT_BIN2D ||
		Point_Type (p) == PT_BIN2H ||
		Point_Type (p) == PT_FLT2D);
	break;
    }
    return(1);
}

/*
 * cv_cast_point_to_floats()
 */

int
cv_cast_point_to_floats (p, x, y)
  register POINT* p;
  register float* x;
  register float* y;
{
    if ( !p )
        return(0);

    switch (Point_Type (p)) {
      case PT_BIN2D:		/* Have fract, want float. */
      case PT_BIN2H:
	*x = floatfr (p->i.x);
	*y = floatfr (p->i.y);
	break;

      case PT_FLT2D:		/* Have float, want float. */
	*x = p->f.x;
	*y = p->f.y;
	break;

      default:
	assert (Point_Type (p) == PT_BIN2D ||
		Point_Type (p) == PT_BIN2H ||
		Point_Type (p) == PT_FLT2D);
	break;
    }
    return(1);
}



/*
 * Given a bounding box in device space, return a bounding box in user
 * space that bounds it.  All points had best be of type PT_BIN2D.
 */

void
cv_bbitransform(gc, dev_min, dev_max, user_min, user_max, dtrans)
    register GRAPHICS_CONTEXT gc;
    register POINT_2D *dev_min,
		      *dev_max;
    register POINT_2D *user_min,
		      *user_max;
    int         dtrans;
{
    POINT_2D   user[4];
    Real        minx,
                miny,
                maxx,
                maxy;
    TRANSFORM   ctm = gc_get_transform(gc);
    int         i;

#ifndef NEWSHAPE
    dtrans = (dtrans) ? PT_MOVEREL_B2D : PT_MOVE_B2D;
#else
    dtrans = (dtrans) ? PT_MOVEREL_F2D : PT_MOVE_F2D;
#endif
    /* Fill in the four corners of the rectangles.  These points are */
    /* not yet in user space--InversePoint_Transform will put them */
    /* there. */

    user[0].x = dev_min->x,  user[0].y = dev_min->y;
    user[1].x = dev_min->x,  user[1].y = dev_max->y;
    user[2].x = dev_max->x,  user[2].y = dev_min->y;
    user[3].x = dev_max->x,  user[3].y = dev_max->y;

    /* Transform the first corner into user space, and use it to seed */
    /* min and max. */

    user[0].t = dtrans;
    InversePoint_Transform(ctm, &user[0]);
    minx = maxx = user[0].x;
    miny = maxy = user[0].y;

    /* Transform the remaining points from raster space to user space, */
    /* and update the min's and max's. */

    for (i = 1; i < 4; i++) {
	user[i].t = dtrans;
	InversePoint_Transform(ctm, &user[i]);

	if (user[i].x < minx)
	    minx = user[i].x;
	else if (user[i].x > maxx)
	    maxx = user[i].x;
	if (user[i].y < miny)
	    miny = user[i].y;
	else if (user[i].y > maxy)
	    maxy = user[i].y;
    }

    /* Return the user space bounding box. */

    Point_2D(user_min, minx, miny);
    Point_2D(user_max, maxx, maxy);
}

/*
 * cs_theemptycanvas()
 *
 * Returns a reference to the empty canvas.
 * Use this canvas with care (since it is static.)
 *
 * REMIND: this routine is required because the server initialization
 * is so contorted.
 */

REF
cs_theemptycanvas()
{
    static REF the_empty_canvas;
    static int initialized = 0;
    extern REF cv_create_canvas_from_raster();

    if (initialized)
	return the_empty_canvas;

    the_empty_canvas = cv_create_canvas_from_raster(cv_theEmptyRaster, 1);
    initialized = 1;

    return the_empty_canvas;
}

/*
 * This routine is called once as part of X11/NeWS initialization.
 *
 * It is very important that this code run as the first CScript
 * initializer (Hence the level "4").  Shapes does a lot of once-only
 * initialization when you create the first raster.
 */

initialize_4_utilities ()
{
    COORD_2D coord;

    sh_init_shapes();

    cv_theEmptyRaster = Create_Raster(RAS_MEMORY, (unsigned char *)NULL);
    errorif(cv_theEmptyRaster == NULL);

    Set_Raster(cv_theEmptyRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
    Set_Raster(cv_theEmptyRaster, RAS_DEPTH, 1);
    Set_Raster(cv_theEmptyRaster, RAS_CLIP_AREA, (SHAPE) 0);

    cv_theScratchContext = Create_Context (CTX_GENERIC, cv_theEmptyRaster);
    errorif(cv_theScratchContext == NULL);
}

