#ident "@(#)cg2FlS.c	23.5 91/11/15 LIBSHAPES_DD_CG2 SMI"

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
 * CG2 rendering routines for solid fill shape.
 *
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/shape.h"
#include <sys/types.h>
#ifdef SYSV
#include <sys/memreg.h>
#include <sys/cg2reg.h>
#else
#include <pixrect/memreg.h>
#include <pixrect/cg2reg.h>
#endif
#include "ras.h"
#include "rasRop.h"
#include "ras_typ.h"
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
	ENTRY	*sptr, y_max;
	POINT_B2D dst_left, dst_right;
	Sgn32	dst_base_x = dst_raster->ras_base.x;
	Sgn32	dst_base_y = dst_raster->ras_base.y;


        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return(~NULL);

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < dst_base_y)
	    || (shape->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y+dst_raster->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < dst_base_x)
	    || (shape->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x+dst_raster->RAS_DIM.x)))
 	  {
	    Fatal_Internal(SH_CG2_FLS_BAD_SHAPE,
			"\nFILL_SHAPE: Shape exceeds raster boundaries.");
            return(NULL);
	  }
#endif	/* DEBUG */

    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
			    	   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

	Begin_Solid_Raster(dst_raster);

	Select_Solid_Raster_Func(dst_raster);

	sptr = Get_Shape(shape, shape_data);

	if (ShapeSpecial(shape))
	  {
	    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
	      {
		y_max = *sptr++;
		Setup_Solid_Raster_Shape_Y;
		dst_left.x = *sptr++;
		dst_right.x = *(sptr++)-1;
		sptr++;
		Setup_Solid_Raster_Shape_8;
		Fill_Special_Raster;
	      }
	  }
	else
	  {
	    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
	      {
		y_max = *sptr++;
		Setup_Solid_Raster_Shape_Y;
		while ((dst_left.x = *sptr++) != X_EOL)
		  {
		    dst_right.x = *(sptr++)-1;
		    Setup_Solid_Raster_Shape_8;
		    Fill_Raster;
		  }
	      }
	  }

	End_Solid_Raster;

	return(~NULL);
}
