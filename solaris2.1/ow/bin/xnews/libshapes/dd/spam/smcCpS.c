#ident "@(#)smcCpS.c 1.10 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *	 @@@  @@@@   @   @   @@@ 
 *	@     @   @  @   @  @      
 *	@     @@@@    @ @    @@@
 *	@     @        @        @
 *	 @@@  @        @     @@@
 *
 *	Rendering routines for 2D raster copying.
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

#include "smc_spam.h"

/****
 *
 * COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
 *
 * Copy the specified source raster onto specified destination raster
 * clipped by the specified shape with an offset relative to the
 * origin of the destination raster.
 *
 * This file is compiled for both 32-bit and 8-bit copy functions:
 *
 *  The macro DEPTH is defined to be 32 or 8.
 *
 ****/

#if DEPTH == 32
void	sl_rect_copy_32();
void	sl_rect_copyrl_32();
void	sl_rect_patt_32();
void	sl_rect_copy_32_rop();
void	sl_rect_copyrl_32_rop();
void	sl_rect_patt_32_rop();
#else /* DEPTH == 8 */
void	sl_rect_copy_8();
void	sl_rect_copyrl_8();
void	sl_rect_patt_8();
void	sl_rect_copy_8_rop();
void	sl_rect_copyrl_8_rop();
void	sl_rect_patt_8_rop();
#endif


COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
    RASTER	dst_raster;	/* Destination raster */
    FBATTR	*attrs;         /* rendering attributes */ 
    SHAPE   	shape;		/* Destination clip shape */
    RASTER  	src_raster;	/* Source raster */
    POINT_B2D 	*offset;	/* Offset relative to dest raster */
{
    ENTRY	*sptr, *first_sptr, *last_x_sptr;
    ENTRY	first_y, last_y;
    Sgn32	dst_offset_x, dst_offset_y;
    Sgn32	src_offset_x, src_offset_y;
    Sgn32	dst_base_x = dst_raster->ras_base.x;
    Sgn32	dst_base_y = dst_raster->ras_base.y;
    Sgn32	src_base_x = src_raster->ras_base.x;
    Sgn32	src_base_y = src_raster->ras_base.y;
    Sgn32	srcx;
    Unsgn8  	*src_base, *dst_base;
    sl_spam     *spam;
    Sgn32	x0, x1, y0, y1, dx, dy = 0;
    Sgn32	prev_y = -32768;
    Unsgn32	sbit;
    Unsgn8	*src_adr, *src_y_adr;
    Unsgn8	*dst_adr, *dst_y_adr;
    Unsgn32	dlb = dst_raster->RAS_LINEBYTES;
    Unsgn32	slb = src_raster->RAS_LINEBYTES;
    void	(*lfuncp)();		/* n-bit copy; left to right */
    void	(*rfuncp)();		/* n-bit copy; right to left */
    void	(*pfuncp)();		/* 1-bit pattern copy */


    if (!shape || Get_Shape(shape, SHAPE_EMPTY))  return(~NULL);

    if (!attrs->plane_enable)  return(NULL);

#ifdef	DEBUG
    /* Check against clip boundaries */
    if (   (shape->SHAPE_YMIN < dst_base_y)
	|| (shape->SHAPE_YMAX >
	    (dst_raster->RAS_ORG.y + dst_raster->RAS_DIM.y))
	|| (shape->SHAPE_XMIN < dst_base_x)
	|| (shape->SHAPE_XMAX >
	    (dst_raster->RAS_ORG.x + dst_raster->RAS_DIM.x)))
      {
	  Fatal_Internal(SH_MEM_CPS_BAD_SHAPE,
			 "\nCOPY_SHAPE: Shape exceeds raster boundaries.");
	  return(NULL);
      }
#endif /* DEBUG */

    dst_offset_x = lfloorfr(offset->x);
    dst_offset_y = lfloorfr(offset->y);
    src_offset_x = dst_offset_x + src_base_x;
    src_offset_y = dst_offset_y + src_base_y;

/* if cursor needs to be removed, do it */

    CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
		   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

    CHK_CURSOR_DEV(src_raster, shape->SHAPE_YMIN - dst_offset_y,
		   shape->SHAPE_YMAX - dst_offset_y,
		   shape->SHAPE_XMIN - dst_offset_x,
		   shape->SHAPE_XMAX - dst_offset_x);

    sptr = Get_Shape(shape, shape_data);

/* set the SPAM rendering context */

    src_base = (Unsgn8 *)Get_Raster(src_raster, RAS_SMC_MAPPING);
    dst_base = (Unsgn8 *)Get_Raster(dst_raster, RAS_SMC_MAPPING);
    spam = (screen_priv(dst_raster->ras_screen))->spam;
    sl_ctx_set(spam);

#if DEPTH == 32
    sl_ctx_pm_set(spam, attrs->plane_enable & 
			dst_raster->ras_screen->SCR_MAX_PLANE_MASK);
    if (attrs->rop == CTX_ROP_DRAW) {
	lfuncp = sl_rect_copy_32;
	rfuncp = sl_rect_copyrl_32;
	pfuncp = sl_rect_patt_32;
    }
    else {
	sl_ctx_rop_set(spam, spam_rop[attrs->rop]);
	lfuncp = sl_rect_copy_32_rop;
	rfuncp = sl_rect_copyrl_32_rop;
	pfuncp = sl_rect_patt_32_rop;
    }
#else /*DEPTH*/
    {
	Unsgn32	  mask;

	smc_replicate(mask, attrs->plane_enable &
				dst_raster->ras_screen->SCR_MAX_PLANE_MASK);
	sl_ctx_pm_set(spam,mask);
        if (attrs->rop == CTX_ROP_DRAW) {
	    lfuncp = sl_rect_copy_8;
	    rfuncp = sl_rect_copyrl_8;
	    pfuncp = sl_rect_patt_8;
        }
        else {
	    sl_ctx_rop_set(spam, spam_rop[attrs->rop]);
	    lfuncp = sl_rect_copy_8_rop;
	    rfuncp = sl_rect_copyrl_8_rop;
	    pfuncp = sl_rect_patt_8_rop;
        }
    }
#endif /*DEPTH*/


/* copy 1-bit source to n-bit destination */

    if (src_raster->ras_depth_index == RAS_DEPTH_1) {
#if DEPTH == 32
	sl_ctx_fg_set(spam,attrs->col);
	sl_ctx_bg_set(spam,attrs->bcol);
#else	/* DEPTH */	
	{
	    Unsgn32	col;

	    smc_replicate(col, attrs->col);
	    sl_ctx_fg_set(spam,col);
	    smc_replicate(col, attrs->bcol);
	    sl_ctx_bg_set(spam,col);
	}
#endif	/* DEPTH */

	while ((y0 = *sptr++) != Y_EOL) {
	    if ((prev_y += dy) == y0) {
		if (dy == 1) {
		    dst_y_adr += dlb;
		    src_y_adr += slb;
	        }
	        else {
		    dst_y_adr += (dy * dlb);
		    src_y_adr += (dy * slb);
		}
	    }
	    else {
		dst_y_adr = dst_base + ((y0 - dst_base_y) * dlb);
		src_y_adr = src_base + ((y0 - src_offset_y) * slb);
		prev_y = y0;
	    }
	    dy = (y1 = *sptr++) - y0;

	    while ((x0 = *sptr++) != X_EOL) {
		dx = (x1 = *sptr++) - x0;
#if DEPTH == 32
		dst_adr = dst_y_adr + ((x0 - dst_base_x) * sizeof(sl_u32));
		srcx = x0 - src_offset_x;
		src_adr = src_y_adr + ((srcx >> 5) * sizeof(sl_u32));
		sbit = srcx & 0x1f;
#else
		dst_adr = dst_y_adr + ((x0 - dst_base_x) * sizeof(sl_u8));
		srcx = x0 - src_offset_x;
		src_adr = src_y_adr + ((srcx >> 5) * sizeof(sl_u8));
		sbit = srcx & 0x1f;
#endif
		(*pfuncp)(dst_adr, dlb, dx, dy,
			  src_adr, sbit, slb, dx, dy, 0, 0);
					    
	    }
	}
	return(NULL);
    }

/* copy n-bit source to n-bit destination */

    if (src_raster->ras_depth_index != dst_raster->ras_depth_index) {
	Fatal_Internal (SH_MEM_CPS_BAD_DEPTH,
		 "\nCOPY_SHAPE: Unsupported raster depth combination.");
	return(~NULL);
    }
    

    {
	Sgn32	copy_tblr = 1;
        Sgn32	size_x, size_y, abs_x, abs_y;

	if (src_raster->ras_screen == dst_raster->ras_screen) {
	    size_x = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
	    size_y = shape->SHAPE_YMAX - shape->SHAPE_YMIN;
	    abs_x = (dst_offset_x < 0) ? -dst_offset_x : dst_offset_x;
	    abs_y = (dst_offset_y < 0) ? -dst_offset_y : dst_offset_y;
	    if  (((size_y >= abs_y ) && (size_x >= abs_x)) &&
		 ((dst_offset_y > 0) ||
		  ((dst_offset_y == 0) && (dst_offset_x > 0))))
		copy_tblr = 0;
	}

	if (copy_tblr) {
	    /* For top to bottom, left to right copying */
	    while ((y0 = *sptr++) != Y_EOL) {
		if ((prev_y += dy) == y0) {
		    if (dy == 1) {
			dst_y_adr += dlb;
			src_y_adr += slb;
		    }
		    else {
			dst_y_adr += (dy * dlb);
			src_y_adr += (dy * slb);
		    }
		}
		else {
		    dst_y_adr = dst_base + ((y0 - dst_base_y) * dlb);
		    src_y_adr = src_base + ((y0 - src_offset_y) * slb);
		    prev_y = y0;
		}
		dy = (y1 = *sptr++) - y0;

		while ((x0 = *sptr++) != X_EOL) {
		    dx = (x1 = *sptr++) - x0;
#if DEPTH == 32
		    dst_adr = dst_y_adr + ((x0 - dst_base_x) * sizeof(sl_u32));
		    src_adr = src_y_adr + ((x0 - src_offset_x) * sizeof(sl_u32));
#else /*DEPTH*/
		    dst_adr = dst_y_adr + ((x0 - dst_base_x) * sizeof(sl_u8));
		    src_adr = src_y_adr + ((x0 - src_offset_x) * sizeof(sl_u8));
#endif /*DEPTH*/
		    (*lfuncp)(dst_adr, dlb, dx, dy, src_adr, slb);
					    
		}
	    }
	} else {
	    /* bottom to top right to left copying */
	    first_sptr = sptr;
	    while (*(++sptr) != Y_EOL) ; /* traverse entire clip shape */
	    last_x_sptr = sptr -= 2; /* point to last x1 before X_EOL */
	    while (sptr > first_sptr) {
		/* while > beginning of Y list */
		while ((--sptr >= first_sptr) && (*sptr != X_EOL)) ;
		y0 = *(++sptr);
		if ((prev_y -= dy) == y0) {
		    if (dy == 1) {
			dst_y_adr -= dlb;
			src_y_adr -= slb;
		    }
		    else {
			dst_y_adr -= (dy * dlb);
			src_y_adr -= (dy * slb);
		    }
		}
		else {
		    dst_y_adr = dst_base + ((y0 - dst_base_y) * dlb);
		    src_y_adr = src_base + ((y0 - src_offset_y) * slb);
		    prev_y = y0;
		}
		dy = (y1 = *(++sptr)) - y0;

		do {
		    x1 = *(last_x_sptr--);
		    dx = x1 - (x0 = *(last_x_sptr--));
#if DEPTH == 32
		    dst_adr = dst_y_adr + ((x0 - dst_base_x) * sizeof(sl_u32));
		    src_adr = src_y_adr + ((x0 - src_offset_x) * sizeof(sl_u32));
#else /*DEPTH*/
		    dst_adr = dst_y_adr + ((x0 - dst_base_x) * sizeof(sl_u8));
		    src_adr = src_y_adr + ((x0 - src_offset_x) * sizeof(sl_u8));
#endif /*DEPTH*/
		    (*rfuncp)(dst_adr, dlb, dx, dy, src_adr, slb);
		} while (last_x_sptr > sptr);

		last_x_sptr = (sptr -= 3); /* skip y1, y0, X_EOL */
	    }
	}
    }
    return(NULL);
}
