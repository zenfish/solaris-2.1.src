#ifndef lint 
static char sccsid[] = "@(#)cg5FlS.c	1.5 2/5/90	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif 
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	Rendering routine for 2D raster solid fill shape
 *
 ****/
#include "shapes.h"
#include <di/shapes.h>
#include <di/fb_ctx.h>
#include <di/fb_render.h>
#include "gpx_misc.h"

extern	GPX	cg5_context;

/****
 *
 * FILL_SHAPE(dst_raster, attrs, shape)
 *
 * Fill the given shape on 8 bit deep 386 rasters.
 *
 ****/
sh_cg5_fill_shape(dst_raster, attrs, shape)
/*    --needs--			 */
RASTER	dst_raster;	/* Destination raster */
FBATTR	*attrs;         /* rendering attributes */ 
SHAPE	shape;		/* Clip shape */
{
    FAST ENTRY *sptr = Get_Shape(shape, shape_data);
    short x0, y0, x1, y1;
    
#ifdef BJA
fprintf(stderr,"-----------------------------------render shape\n");
#endif
    if (!shape || Get_Shape(shape, SHAPE_EMPTY)) 
	return(~NULL);
    
    /* if cursor needs to be removed, do it */
    CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
		   shape->SHAPE_XMIN, shape->SHAPE_XMAX);
    
    GPX_SHAPE_BEGIN(cg5_context);
    while (*sptr != Y_EOL)
    {
	y0 = *sptr++;
	y1 = *sptr++;
	while (*sptr != X_EOL)
	{
	    x0 = *sptr++;
	    x1 = *sptr++;
	    GPX_SHAPE_RECT(cg5_context, x0, y0, x1-1, y1-1);
	}
	sptr++;
    }
    GPX_SHAPE_END(cg5_context);
    /*
     * flush buffer to device
     */
    GPX_FLUSH(cg5_context);
}
