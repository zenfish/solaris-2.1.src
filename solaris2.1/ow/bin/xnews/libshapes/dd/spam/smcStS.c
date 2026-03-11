#ident "@(#)smcStS.c 1.14 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *	 @@@  @@@@@ @@@@    @@@
 *	@       @   @   @  @
 *	 @@@    @   @@@@    @@@
 *	    @   @   @          @
 *	 @@@    @   @       @@@
 *
 *	Rendering routines for 2D raster stippling shape.
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
/*
#include "mem/rop_all.h"
*/
#include "smc_spam.h"


/****
 *
 * STIPPLE_SHAPE(dst_raster, attrs, shape)
 *
 * Render the given stipple mask on the specified destination raster
 * clipped by the specified shape with CTX_FILL_ORG relative to the
 * origin of the destination raster.
 *
 * This file produces the functions:
 *
 * sh_smc_STRS_[32,8]_[d,g] based on the value of the macro STIPPLE_SHAPE
 *
 * the macro DEPTH is [32,8]
 *
 ****/
STIPPLE_SHAPE(dst_raster, attrs, shape)
/*    --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;         /* rendering attributes */ 
	SHAPE	shape;		/* Clip shape */
{
	RASTER		fill_raster = attrs->fill_raster;
	POINT_B2D 	*fill_origin = (POINT_B2D *) (&attrs->fill_origin);
	ENTRY		*sptr;
	POINT_B2D 	fill_map, fill, fill_strt;
	Sgn32		x0, x1, y0, y1, dx, dy = 0;
	Sgn32		fill_height, fill_width;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		fill_base_x;
	Sgn32		fill_base_y;
	Sgn32		min_x, max_x, min_y, max_y;
	Sgn32           ropcode = attrs->rop;
	sl_u8           *base;
	sl_spam         *spam;
	Unsgn32		dlb = dst_raster->RAS_LINEBYTES;
	Unsgn32		slb;
	Unsgn8		*dst_y_adr, *dst_strt_y_adr;
	Unsgn8		*fill_y_adr, *fill_strt_y_adr;
	Sgn32   	prev_y = -32768;
FAST	void		(*rfuncp)();    /* sl_rect_xxx function */
FAST	void		(*sfuncp)();    /* sl_span_xxx function */


	if (fill_raster) {
	    if (fill_raster->ras_depth_index == RAS_DEPTH_1)
	        fill_y_adr = (Unsgn8 *)fill_raster->RAS_DATA;
	    else 
		return(NULL);
	}
	else {
            Fatal_Internal(SH_MEM_STPLS_NULL_FILL_RAS,
			"\nSTIPPLE_SHAPE: Context CTX_FILL_RASTER is NULL.");
           return(NULL);
        }

	fill_base_x = fill_raster->RAS_ORG.x - fill_raster->ras_base.x;
	fill_base_y = fill_raster->RAS_ORG.y - fill_raster->ras_base.y;
	slb = fill_raster->RAS_LINEBYTES;

	assert((dlb & 3) == 0);
	assert((slb & 3) == 0);

        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return(~NULL);

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < dst_base_y)
	    || (shape->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y + dst_raster->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < dst_base_x)
	    || (shape->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x + dst_raster->RAS_DIM.x)))
 	  {
	    Fatal_Internal(SH_MEM_STPLS_BAD_SHAPE,
			"\nSTIPPLE_SHAPE: Shape exceeds raster boundaries.");
            return(NULL);
	  }
#endif	/* DEBUG */

	fill_width = Get_Raster(fill_raster, RAS_WIDTH);
	fill_height = Get_Raster(fill_raster, RAS_HEIGHT);

	/* determine true base offset of texture raster and */
	/* clip if necessary to only use existing raster image */
	switch (fill_raster->ras_type_index) {
	case RAS_CHLD_SCR:
	case RAS_SCR:
	    x0 = Get_Raster(fill_raster, RAS_XORG);
	    y0 = Get_Raster(fill_raster, RAS_YORG);
	    x1 = Get_Screen(fill_raster->ras_screen, SCR_WIDTH) - 1;
	    y1 = Get_Screen(fill_raster->ras_screen, SCR_ACCESSABLE_HEIGHT) - 1;
	    if (x0 > 0)  fill_base_x = x0;
	    if (y0 > 0)  fill_base_y = y0;
	    if (fill_base_x + fill_width > x1)
		    fill_width = x1 - fill_base_x;
	    if (fill_base_y + fill_height > y1)
		    fill_height = y1 - fill_base_y;
	    break;

	case RAS_CHLD_MEM:
	case RAS_MEM:
	    fill_base_x = fill_base_y = 0;
	    break;
	}

	if ((fill_width <= 0) || (fill_height <= 0))
	  {
	    Fatal_Internal(SH_MEM_STPLS_RAS_UNUSABLE,
	    "\nSTIPPLE_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
	    return(NULL);
	  }


    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);
	CHK_CURSOR_FLAG(fill_raster);

	/* map texture raster origin relative to destination raster origin */

	fill_map.x = lfloorfr(fill_origin->x);
	fill_map.y = lfloorfr(fill_origin->y);
	if (fill_map.x < 0)
	    fill_map.x = -fill_map.x % fill_width;
	else if (fill_map.x > 0)
	    fill_map.x = fill_width - (fill_map.x % fill_width);
	if (fill_map.y < 0)
	    fill_map.y = -fill_map.y % fill_height;
	else if (fill_map.y > 0)
	    fill_map.y = fill_height - (fill_map.y % fill_height);

	sptr = Get_Shape(shape, shape_data);

    /* set the SPAM rendering context */
     
	spam = screen_priv(dst_raster->ras_screen)->spam;
	base = Get_Raster(dst_raster,RAS_SMC_MAPPING);

	sl_ctx_set(spam);
#if DEPTH == 32
	sl_ctx_pm_set(spam, attrs->plane_enable &
		      dst_raster->ras_screen->SCR_MAX_PLANE_MASK);
	sl_ctx_fg_set(spam, attrs->col);
	if (ropcode != CTX_ROP_DRAW) {
	    sl_ctx_rop_set(spam, spam_rop[ropcode]);
	    rfuncp = sl_rect_sten_32_rop;
	    sfuncp = sl_span_sten_32_rop;
	} else {
	    rfuncp = sl_rect_sten_32;
	    sfuncp = sl_span_sten_32;
	}
#else /*DEPTH*/
	{
	    Unsgn32		repl;
	    /* The old Spam replicate trick */
	    smc_replicate(repl, attrs->plane_enable &
		    		dst_raster->ras_screen->SCR_MAX_PLANE_MASK);
	    sl_ctx_pm_set(spam, repl);
	    smc_replicate(repl, attrs->col);
	    sl_ctx_fg_set(spam, repl);

	    if (ropcode != CTX_ROP_DRAW) {
	        sl_ctx_rop_set(spam, spam_rop[ropcode]);
	        rfuncp = sl_rect_sten_8_rop;
	        sfuncp = sl_span_sten_8_rop;
	    } else {
	        rfuncp = sl_rect_sten_8;
	        sfuncp = sl_span_sten_8;
	    }
	}
#endif /*DEPTH*/	

	while ((y0 = *sptr++) != Y_EOL) {
	    if ((prev_y += dy) == y0) {
		if (dy == 1)
	    	    dst_y_adr += dlb;
		else
	    	    dst_y_adr += dy * dlb;
	    }
	    else {
	    	dst_y_adr = base + ((y0 - dst_base_y) * dlb);
	    	prev_y = y0;
	    }
	    dy = (y1 = *sptr++) - y0;
	    fill.y = (fill_map.y + y0 -
			Get_Raster(dst_raster, RAS_YORG)) % fill_height;

	    while ((x0 = *sptr++) != X_EOL) {
	      	if ((dx = (x1 = *sptr++) - x0) > 0) {

		    fill.x = (fill_map.x + x0 -
			    Get_Raster(dst_raster, RAS_XORG)) % fill_width;
#if DEPTH == 32
		    dst_strt_y_adr = dst_y_adr +
				    ((x0 - dst_base_x) * sizeof(sl_u32));
#else
		    dst_strt_y_adr = dst_y_adr +
				    ((x0 - dst_base_x) * sizeof(sl_u8));
#endif

		    if (dy > 1)
		        (*rfuncp)(dst_strt_y_adr, dlb, dx, dy,
			        fill_y_adr, 0, slb,
			        fill_width, fill_height, fill.x, fill.y);
		    else 
		        (*sfuncp)(dst_strt_y_adr, dx,
			        fill_y_adr + (fill.y * slb), 0,
			        fill_width, fill.x);
		}
	    }
	}
}

/* end of file -- smcStS.c */
