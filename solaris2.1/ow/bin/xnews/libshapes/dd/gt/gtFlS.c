#ident "@(#)gtFlS.c 1.10 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT

/*
 * Rendering routine for 2D raster solid fill shape
 * GT Version
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/shape.h"
#include "di/mpg.h"
#include "gt.h"
#include "gtRas.h"
#include "ras_mac.h"

/****
 *
 * FILL_SHAPE(dst_raster, attrs, shape)
 *
 * Fill the given shape on the specified raster.
 *
 ****/
FILL_SHAPE(dst_raster, attrs, shape)
/*    --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;		/* rendering attributes */
	SHAPE	shape;		/* Clip shape */
{
	ENTRY	*sptr;
	Sgn32	dst_base_x = dst_raster->ras_base.x;
	Sgn32	dst_base_y = dst_raster->ras_base.y;
	int	x_min, y_min;
	int	width, height;


        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return(~NULL);

#ifdef	DEBUG
	{
	    /* Check against clip boundaries */
	    if (   (shape->SHAPE_YMIN < dst_base_y)
		|| (shape->SHAPE_YMAX >
		    (dst_raster->RAS_ORG.y+dst_raster->RAS_DIM.y))
		|| (shape->SHAPE_XMIN < dst_base_x)
		|| (shape->SHAPE_XMAX >
		    (dst_raster->RAS_ORG.x+dst_raster->RAS_DIM.x))) {
		Fatal_Internal(SH_CG2_FLS_BAD_SHAPE,
			    "\nFILL_SHAPE: Shape exceeds raster boundaries.");
		return(NULL);
	    }
	}
#endif	/* DEBUG */

	/*
	 * Check for collision with cursor.  Its a quick check.  If this 
	 * fill is not in a plane used by cursor, macro returns with no 
	 * overlap test required. 
	 */

	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
			    	   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

	Begin_Solid_Raster(dst_raster);

	sptr = Get_Shape(shape, shape_data);

	if (ShapeSpecial(shape)) {
	    while ((y_min = *sptr++) != Y_EOL) {
		height = *sptr++ - y_min;;
		x_min = *sptr++;
		width = *(sptr++) - x_min;;
		sptr++;
		Fill_Rectangle(x_min-dst_base_x, y_min-dst_base_y,
			width, height);
	    }
	} else {
	    while ((y_min = *sptr++) != Y_EOL) {
		height = *sptr++ - y_min;
		while ((x_min = *sptr++) != X_EOL) {
		    width = *(sptr++) - x_min;
		    Fill_Rectangle(x_min-dst_base_x, y_min-dst_base_y,
					width, height);
		}
	    }
	}

	End_Solid_Raster;

	return(~NULL);
}
#endif /* SH_NO_GT */
