#ident "@(#)cg6TxS.c	23.6 91/07/24 SHAPES/CG6 SMI"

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
 *	@@@@@ @@@@@ @   @ @@@@   @@@   @@@   @@@  @   @
 *	  @   @      @ @  @   @ @   @ @     @     @   @
 *	  @   @@@@    @   @@@@  @@@@@  @@@   @@@  @@@@@
 *	  @   @      @ @  @  @  @   @     @     @ @   @
 *	  @   @@@@@ @   @ @   @ @   @  @@@   @@@  @   @
 *
 *	Rendering routines for 2D raster texturing shape.
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "sh_win_grab.h"
#include "di/sh_SCR.h"
#include "di/shape.h"
#include "di/fb_render.h"
#include "lg_SCR.h"
#include "ras.h"
#include "rasRop.h"
#include "ras_mac.h"

/****
 *
 * TEXTURE_SHAPE(dst_raster, attrs, shape)
 *
 * Render the given texture on the specified destination raster
 * clipped by the specified shape with CTX_FILL_ORG relative to the
 * origin of the destination raster.  This follows the X11 spec. and
 * implies that textures will change as shapes move relative to the
 * destination region.  This routine is used for all raster texturing,
 * opaque stippling, and stippling hardware support on LEGO since the
 * only difference between them is a minor difference in hardware setup. 
 *
 ****/
TEXTURE_SHAPE(dst_raster, attrs, shape)
/*    --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;		/* rendering attributes */
	SHAPE	shape;		/* Clip shape */
  {
	RASTER		fill_raster = attrs->fill_raster;
	POINT_B2D 	*fill_origin = (POINT_B2D *) (&attrs->fill_origin);
	ENTRY		*sptr, y_max;
	POINT_B2D 	dst_left, dst_right, fill_map, fill, fill_strt;
	Sgn32		fill_height, fill_width;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		fill_base_x;
	Sgn32		fill_base_y;
	Sgn32		min_x, max_x, min_y, max_y;


	if (fill_raster)
	  {
	    fill_base_x = fill_raster->RAS_ORG.x - fill_raster->ras_base.x;
	    fill_base_y = fill_raster->RAS_ORG.y - fill_raster->ras_base.y;
	    /* if 'copy plane' was requested, use memory implementation */
	    if ((fill_raster->ras_depth_index == RAS_DEPTH_8)
		&& ((attrs)->fill_style == CTX_FILL_OPAQUE_STIPPLED))
		    return(sh_mem_TXRS_8pg(dst_raster, attrs, shape));

	  }
	else
	  {
            Fatal_Internal(SH_CG2_TEXS_NULL_FILL_RAS,
			"\nTEXTURE_SHAPE: Context CTX_FILL_RASTER is NULL.");
            return(NULL);
          }

        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return(~NULL);
	sptr = (ENTRY *) shape;

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (((SHAPE) sptr)->SHAPE_YMIN < dst_base_y)
	    || (((SHAPE) sptr)->SHAPE_YMIN < 0)
	    || (((SHAPE) sptr)->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y + dst_raster->RAS_DIM.y))
	    || (((SHAPE) sptr)->SHAPE_XMIN < dst_base_x)
	    || (((SHAPE) sptr)->SHAPE_XMIN < 0)
	    || (((SHAPE) sptr)->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x + dst_raster->RAS_DIM.x)))
	  {
	     Fatal_Internal(SH_CG2_TEXS_BAD_SHAPE,
			"\nTEXTURE_SHAPE: Shape exceeds raster boundaries.");
             return(NULL);
	  }
#endif	/* DEBUG */

	fill_width = Get_Raster(fill_raster, RAS_WIDTH);
	fill_height = Get_Raster(fill_raster, RAS_HEIGHT);

	/* determine true base offset of texture raster and */
	/* clip if necessary to only use existing raster image */
	switch (fill_raster->ras_type_index)
	  {
	    case RAS_CHLD_SCR:
	    case RAS_SCR:
		min_x = Get_Raster(fill_raster, RAS_XORG);
		min_y = Get_Raster(fill_raster, RAS_YORG);
		max_x = Get_Screen(fill_raster->ras_screen, SCR_WIDTH) - 1;
		max_y = 
		   Get_Screen(fill_raster->ras_screen,SCR_ACCESSABLE_HEIGHT)-1;
		if (min_x > 0) fill_base_x = min_x;
		if (min_y > 0) fill_base_y = min_y;
		if (fill_base_x + fill_width > max_x)
		    fill_width = max_x - fill_base_x;
		if (fill_base_y + fill_height > max_y)
		    fill_height = max_y - fill_base_y;
	    break;

	    case RAS_CHLD_MEM:
	    case RAS_MEM:
		fill_base_x = fill_base_y = 0;
	    break;
	  }

	if ((fill_width <= 0) || (fill_height <= 0))
	  {
	    Fatal_Internal(SH_CG2_TEXS_RAS_UNUSABLE,
	    "\nTEXTURE_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
	    return(NULL);
	  }


	/* if cursor needs removed, do it */
    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);
	CHK_CURSOR_FLAG(fill_raster);

	/* map texture raster origin relative to destination raster origin */

	fill_map.x = lfloorfr(fill_origin->x);
	if (fill_map.x <= 0) fill_map.x = -fill_map.x % fill_width;
	else fill_map.x = fill_width - (fill_map.x % fill_width);
	fill_map.y = lfloorfr(fill_origin->y);
	if (fill_map.y <= 0) fill_map.y = -fill_map.y % fill_height;
	else fill_map.y = fill_height - (fill_map.y % fill_height);

	Begin_Fill_Shape_Macros(dst_raster, fill_raster);
	Begin_Fill_Shape_Macros_Cont(dst_raster, fill_raster);

	Select_Tex_Raster_Func(dst_raster,fill_raster);

	sptr = Get_Shape(shape, shape_data);

	switch((dst_raster->ras_depth_index << RAS_DEPTH_FLD_WDTH)
		| fill_raster->ras_depth_index)
	  {
	    case (RAS_DEPTH_8 << RAS_DEPTH_FLD_WDTH) | RAS_DEPTH_1:
	      {

	        if (isopt)
		  {
		    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		      {
		        dst_left.y -= dst_base_y;
		        dst_right.y -= dst_base_y;
			y_max = *sptr++ - dst_base_y;
			--y_max;
			while ((dst_left.x = *sptr++) != X_EOL)
			  {
			    dst_left.x -= dst_base_x;
			    dst_right.x = *(sptr++) - 1 - dst_base_x;
		            Shape_Fill_Rect(dst_left.x, dst_left.y,
					    dst_right.x, y_max);
			  }
		      }
		  }
		else
		  {
		    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		      {
		        dst_right.y -= dst_base_y;
			y_max = *sptr++ - dst_base_y;
			fill.y = (fill_map.y + dst_left.y -
			    Get_Raster(dst_raster, RAS_YORG)) % fill_height;
			fill_strt.y = fill_base_y + fill.y;
		        dst_left.y -= dst_base_y;
			Setup_Fill_Raster_Shape_Y;
			while ((dst_left.x = *sptr++) != X_EOL)
			  {
			    dst_right.x = *(sptr++) - 1 - dst_base_x;
			    fill.x = (fill_map.x + dst_left.x -
				Get_Raster(dst_raster, RAS_XORG)) % fill_width;
			    fill_strt.x = fill_base_x + fill.x;
			    dst_left.x -= dst_base_x;
			    Setup_Fill_Raster_Shape_1_8;
			    Tex_Raster;
			  }
		      }
		  }
	      }
	    break;

	    case (RAS_DEPTH_8 << RAS_DEPTH_FLD_WDTH) | RAS_DEPTH_8:
	      {
		while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		  {
		    dst_right.y -= dst_base_y;
		    y_max = *sptr++ - dst_base_y;
		    fill.y = (fill_map.y + dst_left.y -
			Get_Raster(dst_raster, RAS_YORG)) % fill_height;
		    fill_strt.y = fill_base_y + fill.y;
		    dst_left.y -= dst_base_y;
		    Setup_Fill_Raster_Shape_Y;
	   	    while ((dst_left.x = *sptr++) != X_EOL)
		      {
	      		dst_right.x = *(sptr++) - 1 - dst_base_x;
			fill.x = (fill_map.x + dst_left.x -
				Get_Raster(dst_raster, RAS_XORG)) % fill_width;
			fill_strt.x = fill_base_x + fill.x;
			dst_left.x -= dst_base_x;
			Setup_Fill_Raster_Shape_8_8;
			Tex_Raster;
		      }
	  	  }
	      }
	    break;

	    default:
	    Fatal_Internal(SH_CG2_TEXS_BAD_DEPTH,
		"\nTEXTURE_SHAPE: Unsupported raster depth combination.");
	    return(NULL);
 
          } /* End switch statement */

	End_Fill_Shape_Macros(dst_raster, fill_raster);

	return(~NULL);
  }
