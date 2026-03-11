#ifndef lint 
static char sccsid[] = "@(#)m8FlS-sun386.c 23.1 90/03/22 Copyright 1988 Sun Micro";
#endif 
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	@@@@@  @@@  @           @@@@@ @   @ @   @ @@@@   @@@  @
 *	@       @   @           @     @   @ @@  @     @ @   @ @
 *	@@@@    @   @      @@@  @@@@@ @   @ @ @ @ @@@@   @@@  @@@@@
 *	@       @   @               @ @	  @ @  @@     @ @   @ @   @
 *	@      @@@  @@@@@       @@@@@ @@@@@ @   @ @@@@   @@@  @@@@@
 *
 *	Rendering routine for 2D raster solid fill shape
 *
 ****/
#include "shapes.h"
#include <di/shapes.h>
#include <di/fb_ctx.h>
#include <di/fb_render.h>

/****
 *
 * FILL_SHAPE(dst_raster, attrs, shape)
 *
 * Fill the given shape on 8 bit deep 386 rasters.
 *
 ****/
sh_386_fill_shape(dst_raster, attrs, shape)
/*    --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;         /* rendering attributes */ 
	SHAPE	shape;		/* Clip shape */
{
        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) 
            return;

        /* if cursor needs to be removed, do it */
    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

        fillscans( Get_Shape(shape, shape_data),
		   (int)((attrs->plane_enable | attrs->plane_enable <<8)
		       |(attrs->plane_enable | attrs->plane_enable <<8) <<16),
		   (int)attrs->rop,
		   (int)((attrs->col | attrs->col <<8)
	               |(attrs->col | attrs->col <<8) <<16),
		   dst_raster->RAS_LINEBYTES,
		   dst_raster->ras_base.x,
		   dst_raster->ras_base.y,
		   (int)(dst_raster->RAS_DATA)
		   );
}
