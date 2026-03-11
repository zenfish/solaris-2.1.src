#ident "@(#)cvutils.c	24.9 91/07/06 LIBCSCRIPT SMI"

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
 * some random canvas utilities
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <math.h>
#include <cscript/cs_context.h>
#include <cscript/cs_transform.h>
#include <cscript/cscript.h>
#include "cv_common.h"


/*
 * cv_getcanvasorigin(cv, x, y)
 *
 *	Return (in x and y) the origin of canvas 'cv'.
 *	The position is in device space relative to the raster origin
 *	of the canvas (the upper left corner).
 */

static void
cv_getcanvasorigin(cv, x, y)
    FAST OCANVAS cv;
    FAST float *x, *y;
{
    FAST RMATRIX *matrix;
    matrix = (RMATRIX *) canvas_get_transform(cv);
    *x = (*matrix)[2][0];
    *y = (*matrix)[2][1];
}


extern void cv_insertcanvasabove();

/*
 * cv_usercanvaslocation (cv, gc, x, y)
 *
 *	Returns the location of CANVAS cv relative to the current
 *	canvas (from GRAPHICS_CONTEXT gc).
 *	This should only be called for a GC that references a
 *	rooted canvas.
 */

void
cv_usercanvaslocation(cv, gc, x, y)
    FAST RCANVAS cv;
    FAST GRAPHICS_CONTEXT gc;
    FAST float *x;		/* Out. */
    FAST float *y;		/* Out. */
{
    FAST RCANVAS rcv;		/* pointer to current canvas struct */
    int         cv_pos_x,
                cv_pos_y;
    int         rcv_pos_x,
                rcv_pos_y;
    float       cv_dx,
                cv_dy,
    		rcv_dx,
                rcv_dy;

    extern void cv_abscanvaslocation();

    /* We will calculate location relative to the current canvas. */

    rcv = rcanvas_of(gc_get_canvas(gc));

    /* Use the default matrix to locate the canvas origin. */

    cv_getcanvasorigin((OCANVAS) cv, &cv_dx, &cv_dy);

    /* Do the same for the other canvas. */

    cv_getcanvasorigin((OCANVAS) rcv, &rcv_dx, &rcv_dy);

    /* Get the absolute position of both canvases. */

    cv_abscanvaslocation(cv, &cv_pos_x, &cv_pos_y);
    cv_abscanvaslocation(rcv, &rcv_pos_x, &rcv_pos_y);

    cv_pos_x -= rcv_pos_x;

    cv_pos_y = (cv_pos_y - rcv_pos_y)	/* - canvas_get_height((rcv)) +
	    canvas_get_height((cv)) */ ;

    cv_pos_x += irint(cv_dx - rcv_dx);
    cv_pos_y += irint(cv_dy - rcv_dy);

    cv_idtransform(gc_get_transform(gc), cv_pos_x, cv_pos_y, x, y);
    return;
}



/*
 * REMIND: make these macros in cscript.h
 */

void cv_movecanvas();
void cv_placecanvas();

void
cs_movecanvas(cvref, destcvref, gcref, x, y)
    REF cvref, destcvref, gcref;
    double x, y;
{
    float xt, yt,
    origin_x, origin_y;
    RCANVAS cv = rcanvas_of(cvref),
    destcv = rcanvas_of(destcvref);
    GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) entity_addr(gcref);
    int isRoot = cv_isroot(cv);

    cs_fldtransform(gcref, x, y, &xt, &yt);
    cv_getcanvasorigin((OCANVAS)cv, &origin_x, &origin_y);

    cv_movecanvas(cv, destcv, xt - origin_x, yt - origin_y);

    if (isRoot) {
        cv_initmatrix(gc);
        cv_initclip(gc);
    }
}

void
cs_placecanvas(cvref, gcref, x, y)
    REF cvref, gcref;
    double x, y;
{
    float xt, yt;
    RCANVAS cv = rcanvas_of(cvref);
    GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) entity_addr(gcref);
    RCANVAS gccv = rcanvas_of(gc_get_canvas(gc));
    int isRoot = cv_isroot(cv);

    cs_fltransform(gcref, x, y, &xt, &yt);
    cv_placecanvas(cv, gc, xt, yt);

    if (isRoot && (cv == gccv)) {
        cv_initmatrix(gc);
        cv_initclip(gc);
    }
}
    
/*
 * end of REMIND
 */

/*
 * cv_movecanvas (cv, destcv, gc, x, y)
 *
 *	Moves the CANVAS 'cv' to (x, y) relative to its parent.
 *	(x, y) is the transformed delta vector.
 *	This should only be called for a GC that references a
 *	rooted canvas. cv is above destcv.
 */

void
cv_movecanvas(cv, destcv, x, y)
    RCANVAS cv, destcv;
    float  x, y;
{
    RCANVAS parent;
    int dx = 0, dy = 0;
    float parent_dx, parent_dy;
    int isRoot = cv_isroot(cv);

    parent = rcanvas_of(canvas_get_parent(cv));
    assert(parent);

    cv_getcanvasorigin((OCANVAS)parent, &parent_dx, &parent_dy);
 
    if (isRoot)
        if (cv->tmpDam) {
            dx = Get_Shape(cv->tmpDam, SHAPE_XMIN) - canvas_get_x(cv);
            dy = Get_Shape(cv->tmpDam, SHAPE_YMIN) - canvas_get_y(cv);
        }
 
    /* Move the canvas -- inserting a canvas after itself means move */
    /* the canvas while retaining its relations in the canvas hierarchy */
    
    cv_insertcanvasabove(cv, destcv,
    (int)(floor(parent_dx) + rint(x)) + dx,
    (int)(floor(parent_dy) + rint(y)) + dy);

    if (isRoot)
	set_neighbors();
}

/*
 * cv_placecanvas(cv, gc, x, y)
 *
 *	Place the origin of canvas 'cv' at position (x, y).
 *	X and Y represent a device space point relative to the current
 *	canvas.
 */

static void
cv_placecanvas(cv, gc, x, y)
    RCANVAS cv;
    GRAPHICS_CONTEXT gc;
    float  x, y;
{
    int new_x, new_y;
    int cur_x, cur_y;
    float  origin_x, origin_y;
    int isRoot = cv_isroot(cv);
    int cx = canvas_get_x(cv), cy = canvas_get_y(cv);
    FAST RCANVAS gccv = rcanvas_of(gc_get_canvas(gc));

    /* (new_x, new_y) is the desired screen position for the origin */
    /* of the canvas after it is moved. */

    cv_abscanvaslocation(gccv, &new_x, &new_y);
    new_x += (int)x;
    new_y += (int)y;

    /* (cur_x, cur_y) is current position. */

    cv_getcanvasorigin((OCANVAS)cv, &origin_x, &origin_y);
    cv_abscanvaslocation(cv, &cur_x, &cur_y);
    cur_x += (int)origin_x;
    cur_y += (int)origin_y;

    if (isRoot)
        if (cv->tmpDam) {
            cx = Get_Shape(cv->tmpDam, SHAPE_XMIN);
            cy = Get_Shape(cv->tmpDam, SHAPE_YMIN);
        }

    cv_insertcanvasabove(cv, cv,
    cx + new_x - cur_x,
    cy + new_y - cur_y);

    if (isRoot)
	set_neighbors();
}

void
cs_canvasbbox(gcref, cvref, user_min, user_max)
    REF gcref;
    REF cvref;
    POINT  *user_min;
    POINT  *user_max;
{
    GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) entity_addr(gcref);
    REF cur_cvref;
    OCANVAS cv;
    POINT_2D dev_min, dev_max;

    cur_cvref = gc_get_canvas(gc);

    if (cvref.type == orphan_canvas_type) {
	Point_I2D(&dev_min, 0, 0);
    } else if (cur_cvref.type != orphan_canvas_type) {
	RCANVAS cur_cv = rcanvas_of(cur_cvref);
	RCANVAS rcv = rcanvas_of(cvref);

	Point_I2D(&dev_min,
		  canvas_get_screenposx(rcv) - canvas_get_screenposx(cur_cv),
		  canvas_get_screenposy(rcv) - canvas_get_screenposy(cur_cv));
    } else {
	RCANVAS rcv = rcanvas_of(cvref);

	Point_I2D(&dev_min,
		  canvas_get_screenposx(rcv), canvas_get_screenposy(rcv));
    }

    cv = ocanvas_of(cvref);

    Point_I2D(&dev_max, canvas_get_width(cv), canvas_get_height(cv));
    dev_max.x += dev_min.x;
    dev_max.y += dev_min.y;

    cv_bbitransform(gc, &dev_min, &dev_max, user_min, user_max,
		    BB_ITRANSFORM);
}
