#ident "@(#)smcFlS.c 1.12 91/07/08 SMI"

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
 *	@@@@@ @      @@@
 *	@     @     @
 *	@@@@  @      @@@
 *	@     @         @
 *	@     @@@@@  @@@
 *
 *	Rendering routines for 2D raster fill shape.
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
 * sh_smc_fill_shape(ras, attrs, shape)
 *
 * Fill the given shape on the specified memory raster.
 *
 * Either compiles to be sh_smc_fill_shape32 or sh_smc_fill_shape8
 * The macro DEPTH is either 32 or 8
 * The differences are in the addressing computation for the pixels 
 *
 ****/
FILL_SHAPE(ras, attrs, shape)
	RASTER	ras;		/* Destination raster */
	FBATTR	*attrs;         /* rendering attributes */ 
	SHAPE	shape;		/* Clip shape */
{
	ENTRY		*sptr;
	Sgn32		x0, x1, y0, y1, dx, dy = 0;
	Sgn32		prevy = -1000;
	sl_u8		*dst0, *dst;
	Sgn32		dlb = ras->RAS_LINEBYTES;
	Sgn32		ras_base_x = ras->ras_base.x;
	Sgn32		ras_base_y = ras->ras_base.y;
	Sgn32		min_x, max_x, min_y, max_y;
	Sgn32		ropcode = attrs->rop;
	sl_u8		*base;
	sl_spam		*spam;
	void	 	(*funcr)(), (*funcs)();


        if (!shape || Get_Shape(shape, SHAPE_EMPTY))  return(~NULL);

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < ras_base_y)
	    || (shape->SHAPE_YMAX >
		(ras->RAS_ORG.y + ras->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < ras_base_x)
	    || (shape->SHAPE_XMAX >
		(ras->RAS_ORG.x + ras->RAS_DIM.x)))
 	  {
	    Fatal_Internal(SH_MEM_FLS_BAD_SHAPE,
			"\nFILL_SHAPE: Shape exceeds raster boundaries.");
            return(NULL);
	  }
#endif	/* DEBUG */

    	CHK_CURSOR_DEV(ras, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

	sptr = Get_Shape(shape, shape_data);

    /* set the SPAM rendering context */

	spam = screen_priv(ras->ras_screen)->spam;
	base = Get_Raster(ras,RAS_SMC_MAPPING);

	sl_ctx_set(spam);
	
	if (ropcode != CTX_ROP_DRAW)
	    sl_ctx_rop_set(spam, spam_rop[ropcode]);

#if DEPTH == 32
	sl_ctx_pm_set(spam, attrs->plane_enable &
		      ras->ras_screen->SCR_MAX_PLANE_MASK);
	sl_ctx_fg_set(spam, attrs->col);
	if (ropcode == CTX_ROP_DRAW) {
	    funcr = sl_rect_fill_32;
	    funcs = sl_span_fill_32;
	} else {
	    funcr = sl_rect_fill_32_rop;
	    funcs = sl_span_fill_32_rop;
	}
#else /*DEPTH*/
	{
	    Unsgn32	repl;
	    /* The old Spam replicate trick */
	    smc_replicate(repl, attrs->plane_enable &
	    			ras->ras_screen->SCR_MAX_PLANE_MASK);
	    sl_ctx_pm_set(spam, repl);
	    smc_replicate(repl, attrs->col);
	    sl_ctx_fg_set(spam, repl);
	}
	if (ropcode == CTX_ROP_DRAW) {
	    funcr = sl_rect_fill_8;
	    funcs = sl_span_fill_8;
	} else {
	    funcr = sl_rect_fill_8_rop;
	    funcs = sl_span_fill_8_rop;
	}
#endif /*DEPTH*/	
	while ((y0 = *sptr++) != Y_EOL) {
	    if ((prevy += dy) == y0) {
		if (dy == 1)
		    dst0 += dlb;
		else
		    dst0 += (dy * dlb);
	    }
	    else {
		dst0 = base + (y0 - ras_base_y) * dlb;
		prevy = y0;
	    }
	    dy = (y1 = *sptr++) - y0;

	    while ((x0 = *sptr++) != X_EOL) {
		if ((dx = (x1 = *sptr++) - x0) > 0) {

#if DEPTH == 32
		    dst = dst0 + ((x0 - ras_base_x) * sizeof(sl_u32));
#else
		    dst = dst0 + ((x0 - ras_base_x) * sizeof(sl_u8));
#endif

		    if (dy > 1)
		        (*funcr)(dst, dlb, dx, dy);
		    else
		        (*funcs)(dst, dx);
		}
	    }
	}
}

/* end of file smcFlS.c */
