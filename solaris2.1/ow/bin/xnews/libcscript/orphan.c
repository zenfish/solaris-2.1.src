#ident "@(#)orphan.c	24.12 92/07/06 LIBCSCRIPT SMI"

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
 * create canvases outside the scene hierarchy.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"
#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>
#include <graphics/sh_class.h>
#include <cscript/cs_transform.h>
#include <cscript/cs_cmapst.h>
#include <cscript/cs_canvas.h>
#include <X11/X.h>	

REF cv_create_canvas_from_raster();
REF cs_create_orphan_canvas();

/*
 * cv_create_canvas_from_raster()
 *
 *	Creates an orphan canvas whose retained part is the supplied raster.
 *	Returns a handle to the created canvas.
 *
 *	A reference is added to the supplied raster.
 */

REF
cv_create_canvas_from_raster (raster, visDepth)
  RASTER 	raster;
  int    	visDepth;
{
    int width, height, depth;
    REF cvref;
    extern REF create_empty_orphan_canvas ();

    /* Get the dimensions of the raster.  */
    width = Get_Raster(raster, RAS_WIDTH);
    height = Get_Raster(raster, RAS_HEIGHT);
    depth = Get_Raster(raster, RAS_DEPTH);

    /* Create an orphan canvas with the appropriate dimensions.
     * The returned canvas will have a reference count of 1.
     */

    cvref = create_empty_orphan_canvas(depth, visDepth, width, height, 
					cs_orphanscreen());

    /* Make the retained part of the canvas be the supplied raster. */
    canvas_set_retainedpart(ocanvas_of(cvref), raster);

    /* One more reference to the raster. */
    Use_Obj(raster);

    return cvref;
}

/*
 * cs_create_orphan_canvas()
 *
 *   Returns an orphan canvas of the requested dimensions.
 *   An appropriate raster is allocated.
 *   returns NULLREF if allocation failed.
 */

REF
cs_create_orphan_canvas (depth, visDepth, width, height, screen)
  int depth;
  int visDepth;
  int width, height;
  SCREENINFO screen;

{
    REF cvref;			/* The handle to the new canvas. */
    RASTER raster;		/* A new raster. */
    COORD_2D coord;
    extern REF create_empty_orphan_canvas();

   /* Test arguments. */

    badarg(width <= 0);
    badarg(height <= 0);
    badarg(depth <= 0);
    /* shapes cant deal with > 32k */
    if ( (width > 32767) || (width < -32768) ) return NULLREF;
    if ( (height > 32767) || (height < -32768) ) return NULLREF;
    if (depth > 32) return NULLREF;

    /* Get a raster for the canvas. */

    raster = Create_Raster(RAS_MEMORY, (unsigned char *)NULL);
    if (raster == NULL) {
      return NULLREF;
    }

    /* Set the raster's size, checking for VMerror after it is done. */

    (void) Get_Error(); /* clear any error state. */
    Set_Raster(raster, RAS_DEPTH, depth);
    if (screen->display)
        Set_Raster(raster, RAS_CACHE_SCR_RAS, screen->display); 
    Set_Raster(raster, RAS_DIM, Coord_2D(&coord, width, height));
    if (Get_Error()) {
	Destroy_Raster(raster);
	return NULLREF;
    }

    /* Make the canvas. */
    cvref = create_empty_orphan_canvas(depth, visDepth, width, height, screen);
    if (is_ref_zero(cvref)) {
	Destroy_Raster(raster);
	return NULLREF;
    }

    /* Attach the raster to the canvas */
    canvas_set_retainedpart(ocanvas_of(cvref), raster);

    return cvref;
}


#ifndef NEWS_ONLY
/*
 * cs_read_from_canvas()
 *
 * Read bits from the retained part of a canvas.
 *
 * See Shapes documentation on Read_Raster().
 */

void
cs_read_from_canvas (cv, format, data, planes)
  REF 		cv;
  RAS_data_type format;
  char		*data;
  int 		planes;
{
    RASTER raster;
    int oldPlanes;

    raster = canvas_get_retainedpart(ocanvas_of(cv));
    assert (raster != NULL);

    oldPlanes = Get_Raster (raster, RAS_PLANE_ENABLE);
    Set_Raster(raster, RAS_PLANE_ENABLE, planes);
    Read_Raster(raster, data, format);
    Set_Raster(raster, RAS_PLANE_ENABLE, oldPlanes);
}
#endif


void
cs_read_rect_from_canvas(cv, x, y, width, height, format, data, planes)
  REF 		cv;
  int 		x, y;
  int 		width, height;
  RAS_data_type format;
  char		*data;
  int 		planes;
{
    RASTER raster = canvas_get_retainedpart(ocanvas_of(cv));
    RASTER childRaster = Create_Raster(RAS_CHILD, (unsigned char *)raster);
    COORD_2D coord;

    Set_Raster(childRaster, RAS_DIM, Coord_2D(&coord, width, height));
    Set_Raster(childRaster, RAS_ORG, Coord_2D(&coord, x, y));
    Set_Raster(childRaster, RAS_PLANE_ENABLE, planes);

    Read_Raster(childRaster, data, format);
    Destroy_Raster(childRaster);
}

/*
 * cs_write_to_canvas()
 *
 * Write bits to the retained part of a canvas.
 *
 * See Shapes documentation on Write_Raster().
 */
void
cs_write_to_canvas (cv, format, data, planes)
  REF cv;
  RAS_data_type format;
  char* data;
  int planes;
{
    RASTER raster = canvas_get_retainedpart(ocanvas_of(cv));
    int oldPlanes = Get_Raster(raster, RAS_PLANE_ENABLE);

    Set_Raster(raster, RAS_PLANE_ENABLE, planes);
    Write_Raster(raster, data, format);
    Set_Raster(raster, RAS_PLANE_ENABLE, oldPlanes);
}


/*
 * cv_init_canvas_transform()
 *	Initialize an appropriate canvas transformation matrix.
 *
 *      Post: frmatrix is modified to be a default transform for a canvas
 *      of width x height dimensions.  The transform places the origin
 *      in the lower-left hand corner of the canvas.  Currently the
 *      'width' argument is ignored.
 */

/*ARGSUSED*/

void
cv_init_canvas_transform(matrix, width, height)
    RMATRIX matrix;
    int width, height;
{
    matrix[0][0] = 1;
    matrix[0][1] = 0;
    matrix[1][0] = 0;
    matrix[1][1] = -1;
    matrix[2][0] = 0;
    matrix[2][1] = height-1;
}

void
cv_init_Xcanvas_transform(matrix, width, height, bw)
    RMATRIX matrix;
    int width, height, bw;
{
    matrix[0][0] = 1;
    matrix[0][1] = 0;
    matrix[1][0] = 0;
    matrix[1][1] = 1;
    matrix[2][0] = bw;
    matrix[2][1] = bw;
}

/* --- P R I V A T E --- */


/*
 * create_empty_orphan_canvas ()
 *
 *	Create a canvas of the given depth, width, and height.
 *	Returns a ref to the canvas.
 *	returns NULLREF if allocation failed.
 */

static REF
create_empty_orphan_canvas(depth, visDepth, width, height, screen)
  int depth;
  int visDepth;
  int width, height;
  SCREENINFO screen;
{
    extern COLORMAP cs_default_orphan_cmap();
    extern void cv_init_canvas_transform(); 

    REF	    cvref;
    OCANVAS cv;			/* The new canvas. */

    /* Allocate a new canvas. */

    cvref = pnew(NO_POOL, orphan_canvas_type, 0);
    if (is_ref_zero(cvref)) {
      return NULLREF;
    }
    cv = ocanvas_of(cvref);

    /* Fill in canvas attributes.  */

    /* Build a rectangular shape for the canvas. */

    Static_Shape(&cv->outerclip, SHAPE_FIXSIZE, 0);
    Box_Shape(&cv->outerclip, 0, 0, width, height);

    cv_init_canvas_transform(canvas_get_transform(cv), width, height);
    canvas_set_width(cv, width);
    canvas_set_height(cv, height);
    canvas_set_depth(cv, depth);
    canvas_set_visDepth(cv, visDepth);

    canvas_set_retainedpart(cv, NULL);
    canvas_set_retainedclipnotempty(cv, 1);

#ifdef SHARECANVAS
    canvas_set_shared(cv, 0);
#endif

    /*
    ** Set colormap and visual based on whether this is a displayed
    ** screen or the orphan screen.
    **
    ** The NULL signifies that we wish to use the default colormap
    ** for that depth.  This will never fail.
    */
    cv->colormap = NULL;
    (void) (*screen->AttachCanvas)(cv, screen, NULL);

    return cvref;
}



