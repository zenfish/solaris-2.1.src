#ident "@(#)m1StS.c	23.3 91/07/07 LIBSHAPES_DD_MEM1 SMI"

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
#include "mem/rop_all.h"

#ifdef	i386
#define	Pack_Nibble(nibble)						\
	nibble &= 0x3;							\
	nibble |= nibble << 2;
#define	Pack_Byte(byte)							\
	byte &= 0xF;							\
	byte |= byte << 4;
#else	/* i386 */
#define	Pack_Nibble(nibble)						\
	nibble &= 0xC0;							\
	nibble |= nibble >> 2;
#define	Pack_Byte(byte)							\
	byte &= 0xF0;							\
	byte |= byte >> 4;
#endif	/* i386 */

#ifdef NEWSHAPE
#undef lfloorfr
#define lfloorfr(x) ((int)(x))
#endif

/****
 *
 * STIPPLE_SHAPE(dst_raster, attrs, shape)
 *
 * Render the given stipple mask on the specified destination raster
 * clipped by the specified shape with CTX_FILL_ORG relative to the
 * origin of the destination raster.
 *
 ****/
STIPPLE_SHAPE(dst_raster, attrs, shape)
/*    --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;         /* rendering attributes */ 
	SHAPE	shape;		/* Clip shape */
  {
	RASTER		fill_raster = attrs->fill_raster;
	POINT_BI2D 	*fill_origin = (POINT_BI2D *) (&attrs->fill_origin);
	ENTRY		*sptr, y_max;
	POINT_BI2D 	dst_left, dst_right, fill_map, fill, fill_strt;
	Sgn32		fill_height, fill_width;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		fill_base_x;
	Sgn32		fill_base_y;
	Sgn32		min_x, max_x, min_y, max_y;


	if (fill_raster)
	  {
	    if (fill_raster->ras_depth_index > dst_raster->ras_depth_index)
		return(NULL);
	    fill_base_x = fill_raster->ras_base.x;
	    fill_base_y = fill_raster->ras_base.y;
	  }
	else
	  {
            Fatal_Internal(SH_MEM_STPLS_NULL_FILL_RAS,
			"\nSTIPPLE_SHAPE: Context CTX_FILL_RASTER is NULL.");
           return(NULL);
          }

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
	switch (fill_raster->ras_type_index)
	  {
	    case RAS_CHLD_SCR:
	    case RAS_SCR:
		if ((fill_base_x = Get_Raster(fill_raster, RAS_XORG)) < 0)
		    fill_base_x = 0;
		if ((fill_base_y = Get_Raster(fill_raster, RAS_YORG)) < 0)
		    fill_base_y = 0;
		max_x = Get_Screen(fill_raster->ras_screen, SCR_WIDTH) - 1;
		max_y = Get_Screen(fill_raster->ras_screen, SCR_HEIGHT) - 1;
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
	    Fatal_Internal(SH_MEM_STPLS_RAS_UNUSABLE,
	    "\nSTIPPLE_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
	    return(NULL);
	  }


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

	sptr = Get_Shape(shape, shape_data);

	  {
FAST	    Unsgn32 	*dst_lft, *fill_lft_int;
FAST	    Unsgn32	dst_pxls, dst_mask;
FAST	    Sgn32	fill_shft;
#ifdef	sparc
FAST	    Sgn32	dst_count;
FAST	    Sgn32	n;
#else	/* sparc */
FAST	    Sgn16	dst_count;
FAST	    Sgn16	n;
#endif	/* sparc */
FAST	    Sgn32	cur_fill_y;
	    Unsgn32 	fill_data[33]; /* fill raster data replication area */
	    Unsgn32 	*repl_data, *repl_start;
	    Unsgn8 	*orig_data;
	    Unsgn32 	isopt = 0;
	    Unsgn8	*dst_y_adr;
	    Unsgn8	*dst_lft_adr, *dst_rht_adr;
	    Unsgn8	*fill_lft_adr, *fill_strt_adr, *fill_strt_y_adr;
	    Unsgn8	*fill_base_y_adr = fill_raster->RAS_DATA;
	    Unsgn32	dst_lft_skew, dst_rht_skew;
	    Unsgn32	fill_strt_width;
	    Sgn32   	dst_frst_y = -32768;
	    Sgn32	fill_prev_y = -32768;
	    Unsgn32	rop = attrs->rop;
	    Unsgn32	dst_linebytes = dst_raster->RAS_LINEBYTES;
	    Unsgn32	fill_linebytes = fill_raster->RAS_LINEBYTES;

    	    assert((dst_linebytes & 3) == 0);
    	    assert((fill_linebytes & 3) == 0);

	    repl_start = repl_data = (Unsgn32 *) ((Unsgn32)&fill_data[1] & ~3);
	    if (fill_height <= 32)
	      {
	    	orig_data = fill_base_y_adr;
		switch (fill_width)
		  {
		    FAST    Unsgn32	new_data;
			    Unsgn32	i;
		    case 2:
			isopt = ~0;
			for (i = 0; i < fill_height; i++)
			  {
			    new_data = *orig_data;
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data
					    + fill_linebytes;
			    Pack_Nibble(new_data);
			    Pack_Byte(new_data);
			    new_data |= (new_data << 8);
			    new_data |= (new_data << 16);
			    *repl_data++ = new_data;
			  }
		    break;

		    case 4:
			isopt = ~0;
			for (i = 0; i < fill_height; i++)
			  {
			    new_data = *orig_data;
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data
					    + fill_linebytes;
			    Pack_Byte(new_data);
			    new_data |= (new_data << 8);
			    new_data |= (new_data << 16);
			    *repl_data++ = new_data;
			  }
		    break;

		    case 8:
			isopt = ~0;
			for (i = 0; i < fill_height; i++)
			  {
			    new_data = *orig_data;
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data
					    + fill_linebytes;
			    new_data |= (new_data << 8);
			    new_data |= (new_data << 16);
			    *repl_data++ = new_data;
			  }
		    break;

		    case 16:
			isopt = ~0;
			for (i = 0; i < fill_height; i++)
			  {
			    new_data = *(Unsgn16 *)orig_data;
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data
					    + fill_linebytes;
			    new_data |= (new_data << 16);
			    *repl_data++ = new_data;
			  }
		    break;

		    case 32:
		    if (fill_height <= 32) isopt = ~0;
		    break;

		    default:
		    break;
		  }
		if (repl_data > repl_start)
		  {
		    fill_linebytes = 4;
		    fill_width = 32;
		    fill_base_y_adr = (Unsgn8 *)repl_start;
		  }
	      }

	    if (fill_base_y > 0) 
		fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_base_y_adr
			+ (Unsgn32) ((Unsgn16) fill_base_y
			* (Unsgn16) fill_linebytes));

	    if (isopt)	/* optimal width fill raster */
	      {
FAST	    	Unsgn32	dli = dst_linebytes >> 2;
		Unsgn32	i, max;
		Sgn32	count;
		Unsgn32	lft_mask, rht_mask, dst_skew, fill_skew;
		Unsgn32	*fill_top_int;
		Unsgn32	fill_tbl[32];

#ifdef	ROP_DRAW
		if (!attrs->col)	/* color == 0 */
		  {
		    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		      {
			y_max = *sptr++;
			fill.y = (fill_map.y + dst_left.y -
			    Get_Raster(dst_raster, RAS_YORG)) % fill_height;
			fill_strt.y = fill_base_y + fill.y;
			if (++dst_frst_y == dst_left.y)
			    dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+  dst_linebytes);
			else
			  {
			    dst_frst_y = dst_left.y;
			    dst_y_adr =
				(Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16) (dst_left.y - dst_base_y)
				* (Unsgn16) dst_linebytes));
			  }
			if (++fill_prev_y == fill_strt.y)
			  {
			    fill_strt_y_adr =
				(Unsgn8 *)((Unsgn32)fill_strt_y_adr
					+  fill_linebytes);
			  }
			else
			  {
			    fill_prev_y = fill_strt.y;
			    if (fill.y == 0) fill_strt_y_adr = fill_base_y_adr;
			    else fill_strt_y_adr =
					  (Unsgn8 *)((Unsgn32) fill_base_y_adr
					  + (Unsgn32) ((Unsgn16) fill.y
					  * (Unsgn16) fill_linebytes));
			  }
			while ((dst_left.x = *sptr++) != X_EOL)
			  {
			    dst_right.x = *(sptr++)-1;
			    fill.x = (fill_map.x + dst_left.x
					- Get_Raster(dst_raster, RAS_XORG))
					& (fill_width - 1);
			    fill_strt.x = fill_base_x + fill.x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_left.x - dst_base_x) >> 3));
			    dst_lft = (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_right.x - dst_base_x) >> 3));
			    fill_top_int =
					(Unsgn32 *)(((Unsgn32) fill_base_y_adr
						  + (fill_base_x >> 3)) & ~3L);
			    fill_lft_int =
					(Unsgn32 *)(((Unsgn32) fill_strt_y_adr
						  + (fill_base_x >> 3)) & ~3L);
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
						  + (fill_strt.x >> 3));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = ((Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L))
					    - dst_lft;
#ifdef	i386
			    dst_lft_skew = ((dst_left.x - dst_base_x) & 0x07);
			    dst_skew = (((Unsgn32) dst_lft_adr & 3L) << 3)
					    + dst_lft_skew;
			    dst_mask = 1 << dst_skew;
			    lft_mask = -dst_mask;
			    dst_rht_skew = ((dst_right.x - dst_base_x) & 0x07);
			    rht_mask = (Unsgn32) (1 << dst_rht_skew)
					<< (((Unsgn32) dst_rht_adr & 3L) << 3);
			    rht_mask |= (rht_mask - 1);
			    fill_skew = (((Unsgn32) fill_strt_adr & 3L) << 3)
					    + (fill_strt.x & 0x07);
#else	/* i386 */
			    dst_lft_skew =
				7 - ((dst_left.x - dst_base_x) & 0x07);
			    dst_skew =
				((3 - ((Unsgn32) dst_lft_adr & 3L)) << 3)
					    + dst_lft_skew;
			    dst_mask = 1 << dst_skew;
			    lft_mask = dst_mask | (dst_mask - 1);
			    dst_rht_skew =
				7 - ((dst_right.x - dst_base_x) & 0x07);
			    rht_mask = -((Unsgn32) (1 << dst_rht_skew)
				<< ((3 - ((Unsgn32) dst_rht_adr & 3L)) << 3));
			    fill_skew =
				((3 - ((Unsgn32) fill_strt_adr & 3L)) << 3)
					    + (7 - (fill_strt.x & 0x07));
#endif	/* i386 */
			    fill_shft = dst_skew - fill_skew;
			    max = n > fill_height ? fill_height : n; 
			    
			    if (!fill_shft)
				for (i = max; i > 0; i--)
			      	  {
				    fill_tbl[cur_fill_y++] = ~*fill_lft_int++;
				    if (cur_fill_y >= fill_height)
				      {
					cur_fill_y = 0;
					fill_lft_int = fill_top_int;
				      }
				  }
			    else if (fill_shft > 0)
				for (i = max; i > 0; i--)
			      	  {
				    dst_pxls = ~*fill_lft_int++;
				    fill_tbl[cur_fill_y++] =
					(dst_pxls << fill_shft)
					| (dst_pxls >> (32 - fill_shft));
				    if (cur_fill_y >= fill_height)
				      {
					cur_fill_y = 0;
					fill_lft_int = fill_top_int;
				      }
				  }
			    else
				for (i = max; i > 0; i--)
			      	  {
				    dst_pxls = ~*fill_lft_int++;
				    fill_tbl[cur_fill_y++] =
					(dst_pxls >> -fill_shft)
					| (dst_pxls << (32 + fill_shft));
				    if (cur_fill_y >= fill_height)
				      {
					cur_fill_y = 0;
					fill_lft_int = fill_top_int;
				      }
				  }

			    cur_fill_y = fill.y;

			    if (!count)
			      {
				dst_lft =
				    (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
				while (--n >= 0)
				  {
				    dst_pxls = fill_tbl[cur_fill_y++];
				    if (cur_fill_y >= fill_height)
					cur_fill_y = 0;
				    dst_mask = 
					dst_pxls | ~lft_mask | ~rht_mask;
				    *dst_lft &= dst_mask;
				    dst_lft += dli;
				  }
			      }
			    else	/* count > 0 */
			      {
				while (--n >= 0)
				  {
				    dst_lft =
				      (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
				    dst_pxls = fill_tbl[cur_fill_y++];
				    if (cur_fill_y >= fill_height)
					cur_fill_y = 0;
				    dst_count = count - 1;
				    dst_mask = dst_pxls | ~lft_mask;
				    *dst_lft++ &= dst_mask;

				    while (dst_count >= 4)
				      {
					*dst_lft++ &= dst_pxls;
					*dst_lft++ &= dst_pxls;
					*dst_lft++ &= dst_pxls;
					*dst_lft++ &= dst_pxls;
					dst_count -= 4;
				      }

				    switch (dst_count)
				      {
					case 3:
					*dst_lft++ &= dst_pxls;
					case 2:
					*dst_lft++ &= dst_pxls;
					case 1:
					*dst_lft++ &= dst_pxls;
					case 0:
					dst_count = 0;
				      }

				    if (dst_count == 0)
				      { 
					dst_mask = dst_pxls | ~rht_mask;
					*dst_lft &= dst_mask;
				      }

				    dst_lft_adr += dst_linebytes;
				  }
			      }
			  }
		      }
		  }
		else			/* color == 1 */
		  {
#endif	/* ROP_DRAW */
		    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		      {
			y_max = *sptr++;
			fill.y = (fill_map.y + dst_left.y -
			    Get_Raster(dst_raster, RAS_YORG)) % fill_height;
			fill_strt.y = fill_base_y + fill.y;
			if (++dst_frst_y == dst_left.y)
			    dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+  dst_linebytes);
			else
			  {
			    dst_frst_y = dst_left.y;
			    dst_y_adr =
				(Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16) (dst_left.y - dst_base_y)
				* (Unsgn16) dst_linebytes));
			  }
			if (++fill_prev_y == fill_strt.y)
			  {
			    fill_strt_y_adr =
				(Unsgn8 *)((Unsgn32)fill_strt_y_adr
					+  fill_linebytes);
			  }
			else
			  {
			    fill_prev_y = fill_strt.y;
			    if (fill.y == 0) fill_strt_y_adr = fill_base_y_adr;
			    else fill_strt_y_adr =
					  (Unsgn8 *)((Unsgn32) fill_base_y_adr
					  + (Unsgn32) ((Unsgn16) fill.y
					  * (Unsgn16) fill_linebytes));
			  }
			while ((dst_left.x = *sptr++) != X_EOL)
			  {
			    dst_right.x = *(sptr++)-1;
			    fill.x = (fill_map.x + dst_left.x
					- Get_Raster(dst_raster, RAS_XORG))
					& (fill_width - 1);
			    fill_strt.x = fill_base_x + fill.x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_left.x - dst_base_x) >> 3));
			    dst_lft = (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_right.x - dst_base_x) >> 3));
			    fill_top_int =
					(Unsgn32 *)(((Unsgn32) fill_base_y_adr
						  + (fill_base_x >> 3)) & ~3L);
			    fill_lft_int =
					(Unsgn32 *)(((Unsgn32) fill_strt_y_adr
						  + (fill_base_x >> 3)) & ~3L);
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
						  + (fill_strt.x >> 3));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = ((Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L))
					    - dst_lft;
#ifdef	i386
			    dst_lft_skew = ((dst_left.x - dst_base_x) & 0x07);
			    dst_skew = (((Unsgn32) dst_lft_adr & 3L) << 3)
					    + dst_lft_skew;
			    dst_mask = 1 << dst_skew;
			    lft_mask = -dst_mask;
			    dst_rht_skew = ((dst_right.x - dst_base_x) & 0x07);
			    rht_mask = (Unsgn32) (1 << dst_rht_skew)
					<< (((Unsgn32) dst_rht_adr & 3L) << 3);
			    rht_mask |= (rht_mask - 1);
			    fill_skew = (((Unsgn32) fill_strt_adr & 3L) << 3)
					    + (fill_strt.x & 0x07);
#else	/* i386 */
			    dst_lft_skew =
				7 - ((dst_left.x - dst_base_x) & 0x07);
			    dst_skew =
				((3 - ((Unsgn32) dst_lft_adr & 3L)) << 3)
					    + dst_lft_skew;
			    dst_mask = 1 << dst_skew;
			    lft_mask = dst_mask | (dst_mask - 1);
			    dst_rht_skew =
				7 - ((dst_right.x - dst_base_x) & 0x07);
			    rht_mask = -((Unsgn32) (1 << dst_rht_skew)
				<< ((3 - ((Unsgn32) dst_rht_adr & 3L)) << 3));
			    fill_skew =
				((3 - ((Unsgn32) fill_strt_adr & 3L)) << 3)
					    + (7 - (fill_strt.x & 0x07));
#endif	/* i386 */
			    fill_shft = dst_skew - fill_skew;
			    max = n > fill_height ? fill_height : n; 

			    if (!fill_shft)
				for (i = max; i > 0; i--)
			      	  {
				    fill_tbl[cur_fill_y++] = *fill_lft_int++;
				    if (cur_fill_y >= fill_height)
				      {
					cur_fill_y = 0;
					fill_lft_int = fill_top_int;
				      }
				  }
			    else if (fill_shft > 0)
				for (i = max; i > 0; i--)
			      	  {
				    dst_pxls = *fill_lft_int++;
				    fill_tbl[cur_fill_y++] =
					(dst_pxls << fill_shft)
					| (dst_pxls >> (32 - fill_shft));
				    if (cur_fill_y >= fill_height)
				      {
					cur_fill_y = 0;
					fill_lft_int = fill_top_int;
				      }
				  }
			    else
				for (i = max; i > 0; i--)
			      	  {
				    dst_pxls = *fill_lft_int++;
				    fill_tbl[cur_fill_y++] =
					(dst_pxls >> -fill_shft)
					| (dst_pxls << (32 + fill_shft));
				    if (cur_fill_y >= fill_height)
				      {
					cur_fill_y = 0;
					fill_lft_int = fill_top_int;
				      }
				  }

			    cur_fill_y = fill.y;

			    if (!count)
			      {
				dst_lft =
				    (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
				while (--n >= 0)
				  {
				    dst_pxls = fill_tbl[cur_fill_y++];
				    if (cur_fill_y >= fill_height)
					cur_fill_y = 0;
#ifdef	ROP_DRAW
				    dst_mask = dst_pxls & lft_mask & rht_mask;
				    *dst_lft |= dst_mask;
				    dst_lft += dli;
#else	/* ROP_DRAW */
				    dst_mask = dst_pxls & lft_mask & rht_mask;
				    Set_Word(dst_pxls,dst_lft,dst_mask,rop);
				    dst_lft += dli;
#endif	/* ROP_DRAW */
				  }
			      }
			    else	/* count > 0 */
			      {
				while (--n >= 0)
				  {
				    dst_lft =
				      (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
				    dst_pxls = fill_tbl[cur_fill_y++];
				    if (cur_fill_y >= fill_height)
					cur_fill_y = 0;
#ifdef	ROP_DRAW
				    dst_count = count - 1;
				    dst_mask = dst_pxls & lft_mask;
				    *dst_lft++ |= dst_mask;

				    while (dst_count >= 4)
				      {
					*dst_lft++ |= dst_pxls;
					*dst_lft++ |= dst_pxls;
					*dst_lft++ |= dst_pxls;
					*dst_lft++ |= dst_pxls;
					dst_count -= 4;
				      }

				    switch (dst_count)
				      {
					case 3:
					*dst_lft++ |= dst_pxls;
					case 2:
					*dst_lft++ |= dst_pxls;
					case 1:
					*dst_lft++ |= dst_pxls;
					case 0:
					dst_count = 0;
				      }

				    if (dst_count == 0)
				      { 
					dst_mask = dst_pxls & rht_mask;
					*dst_lft |= dst_mask;
				      }
#else	/* ROP_DRAW */
				    dst_count = count - 1;
				    dst_mask = dst_pxls & lft_mask;
				    Set_Word(dst_pxls,dst_lft,dst_mask,rop);
				    dst_lft++;

				    while (dst_count > 0)
				      { 
					dst_count--;
					Set_Word(dst_pxls,dst_lft,
								dst_pxls,rop);
					dst_lft++;
				      }

				    if (dst_count == 0)
				      { 
					dst_mask = dst_pxls & rht_mask;
					Set_Word(dst_pxls,dst_lft,
								dst_mask,rop);
				      }
#endif	/* ROP_DRAW */
				    dst_lft_adr += dst_linebytes;
				  }
			      }
			  }
		      }
#ifdef	ROP_DRAW
		  }
#endif	/* ROP_DRAW */
	      }
	    else	/* non optimal width fill raster */
	      {
		FAST	Unsgn32	*fill_int;
		FAST	Unsgn32	fill_pxls;
		FAST	Sgn32	fill_count;
		FAST	Unsgn32	fill_skew, dst_skew;
			Unsgn32	fill_strt_skew, dst_strt_skew;
			Unsgn32	lft_mask, rht_mask, fill_mask, done;
			Sgn32	count;
			Unsgn32	fill_lft_skew;

		while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		  {
	   	    y_max = *sptr++;
		    fill.y = (fill_map.y + dst_left.y -
			Get_Raster(dst_raster, RAS_YORG)) % fill_height;
		    fill_strt.y = fill_base_y + fill.y;
		    if (++dst_frst_y == dst_left.y)
	    		dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
			    +  dst_linebytes);
		    else
	  	      {
	    		dst_frst_y = dst_left.y;
	    		dst_y_adr = (Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)
			    + (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)
			    * (Unsgn16) dst_linebytes));
	  	      }
		    if (++fill_prev_y == fill_strt.y)
		      {
			fill_strt_y_adr = (Unsgn8 *)((Unsgn32)fill_strt_y_adr
				    +  fill_linebytes);
		      }
		    else
		      {
			fill_prev_y = fill_strt.y;
			if (fill.y == 0) fill_strt_y_adr = fill_base_y_adr;
			else fill_strt_y_adr =
				      (Unsgn8 *)((Unsgn32) fill_base_y_adr
				      + (Unsgn32) ((Unsgn16) fill.y
				      * (Unsgn16) fill_linebytes));
		      }
	   	    while ((dst_left.x = *sptr++) != X_EOL)
	     	      {
	      		dst_right.x = *(sptr++)-1;
			fill.x = (fill_map.x + dst_left.x -
				Get_Raster(dst_raster, RAS_XORG)) % fill_width;
			fill_strt.x = fill_base_x + fill.x;
			dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					+ ((dst_left.x - dst_base_x) >> 3));
			dst_lft = (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
			dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					+ ((dst_right.x  - dst_base_x) >> 3));
			fill_lft_adr = (Unsgn8 *)((Unsgn32) fill_strt_y_adr
					+ (fill_base_x >> 3));
			fill_strt_adr = (Unsgn8 *)((Unsgn32) fill_strt_y_adr
					+ (fill_strt.x >> 3));
			cur_fill_y = fill.y;
			n = y_max - dst_frst_y;
	    		count = ((Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L))
					- dst_lft;
#ifdef	i386
        		dst_lft_skew = ((dst_left.x - dst_base_x) & 0x07);
			dst_strt_skew = (((Unsgn32) dst_lft_adr & 3L) << 3)
					+ dst_lft_skew;
			dst_mask = 1 << dst_strt_skew;
			lft_mask = -dst_mask;
        		dst_rht_skew = ((dst_right.x - dst_base_x) & 0x07);
			rht_mask = (Unsgn32) (1 << dst_rht_skew)
					<< (((Unsgn32) dst_rht_adr & 3L) << 3);
			rht_mask |= (rht_mask - 1);
			fill_strt_skew = (((Unsgn32) fill_strt_adr & 3L) << 3)
					+ (fill_strt.x & 0x07);
	    		fill_lft_skew = (((Unsgn32) fill_lft_adr & 3L) << 3)
			    		+ (fill_base_x & 0x07);
#else	/* i386 */
        		dst_lft_skew = 7 - ((dst_left.x - dst_base_x) & 0x07);
			dst_strt_skew = ((3-((Unsgn32)dst_lft_adr & 3L)) << 3)
					+ dst_lft_skew;
			dst_mask = 1 << dst_strt_skew;
			lft_mask = dst_mask | (dst_mask - 1);
        		dst_rht_skew = 7 - ((dst_right.x - dst_base_x) & 0x07);
			rht_mask = -((Unsgn32) (1 << dst_rht_skew)
				<< ((3 - ((Unsgn32) dst_rht_adr & 3L)) << 3));
			fill_strt_skew =
				    ((3 - ((Unsgn32) fill_strt_adr & 3L)) << 3)
					+ (7 - (fill_strt.x & 0x07));
	    		fill_lft_skew = ((3-((Unsgn32)fill_lft_adr & 3L)) << 3)
			    		+ (7 - (fill_base_x & 0x07));
#endif	/* i386 */
			fill_strt_width = fill_width - fill.x;
			while (--n >= 0)
			  {
			    dst_lft = (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
			    fill_int = 
				(Unsgn32 *)((Unsgn32) fill_strt_adr & ~3L);
			    fill_lft_int =
				(Unsgn32 *)((Unsgn32) fill_lft_adr & ~3L);
			    fill_pxls = *fill_int++;
			    fill_count = fill_strt_width;
			    dst_count = count;
			    fill_skew = fill_strt_skew;
			    dst_skew = dst_strt_skew;
			    dst_mask = lft_mask;
			    if (!dst_count) rht_mask &= lft_mask;
			    while (--dst_count >= 0)			
			      {
#ifdef	i386
				dst_pxls = 0;
				done = 0;
				while (!done)
				  {
				    fill_shft = fill_skew - dst_skew;
				    fill_pxls &= -(1 << fill_skew);
				    if (fill_shft > 0)
				      {
					dst_pxls |= (fill_pxls >> fill_shft);
					if ((fill_count -=
						(32 - fill_skew)) > 0)
					  {
					    dst_skew += (32 - fill_skew);
					    fill_pxls = *fill_int++;
					    fill_skew = 0;    
					  }
					else
					  {
					    dst_skew +=
						(32 - fill_skew + fill_count);
					    dst_pxls &= ((1 << dst_skew) - 1);
					  }
				      }
				    else	/* if fill_shft <= 0 */
				      {
					fill_shft = -fill_shft;
					dst_pxls |= (fill_pxls << fill_shft);
					if ((fill_count -=
					    (32 - fill_skew - fill_shft)) >= 0)
					  {
					    if (fill_shft)
						fill_skew = 32 - fill_shft;
					    else
					      {
						fill_pxls = *fill_int++;
						fill_skew = 0;    
					      }
					    dst_skew = 0;
					    done = ~0;
					  }
					else
					  {
					    dst_skew = 32 + fill_count;
					    dst_pxls &= ((1 << dst_skew) - 1);
					  }
				      }
				    if (fill_count <= 0)
				      {
					fill_int = fill_lft_int;
					fill_count = fill_width;
					fill_skew = fill_lft_skew;
					fill_pxls = *fill_int++ 
							& -(1 << fill_skew);
				      }
				  }			
#else	/* i386 */
				dst_pxls = 0;
				done = 0;
				while (!done)
				  {
				    fill_shft = dst_skew - fill_skew;
				    if (fill_shft > 0)
				      {
					dst_pxls |= (fill_pxls << fill_shft);
					dst_skew -= (fill_skew + 1);
					if ((fill_count -=
							(fill_skew + 1)) > 0)
					  {
					    fill_pxls = *fill_int++;
					    fill_skew = 31;    
					  }
					else
					  {
					    dst_skew =
						(-fill_count + fill_shft - 1);
					    dst_pxls &= -(2 << dst_skew);
					  }
				      }
				    else	/* if fill_shft <= 0 */
				      {
					fill_shft = -fill_shft;
					fill_mask = 1 << fill_skew;
					fill_pxls &=
						(fill_mask | (fill_mask - 1));
					dst_pxls |= (fill_pxls >> fill_shft);
					if ((fill_count -=
					    (fill_skew + 1 - fill_shft)) >= 0)
					  {
					    if (fill_shft)
						fill_skew = fill_shft - 1;
					    else
					      {
						fill_pxls = *fill_int++;
						fill_skew = 31;    
					      }
					    dst_skew = 31;
					    done = ~0;
					  }
					else
					  {
					    dst_skew = -fill_count - 1;
					    dst_pxls &= -(2 << dst_skew);
					  }
				      }
				    if (fill_count <= 0)
				      {
					fill_int = fill_lft_int;
					fill_count = fill_width;
					fill_skew = fill_lft_skew;
					fill_mask = 1 << fill_skew;
					fill_pxls = *fill_int++ &
						 (fill_mask | (fill_mask - 1));
				      }
				  }			
#endif	/* i386 */

#ifdef	ROP_DRAW
				if (attrs->col)
				  {
					dst_pxls &= dst_mask;
					*dst_lft |= dst_pxls;
				  }
				else
				  {
					dst_pxls = ~dst_pxls | ~dst_mask;
					*dst_lft &= dst_pxls;

				  }
#else	/* ROP_DRAW */
				dst_pxls &= dst_mask;
				Set_Word(dst_pxls,dst_lft,dst_pxls,rop);
#endif	/* ROP_DRAW */
				++dst_lft;
				dst_mask = ~0;
			      }
#ifdef	i386
			    dst_pxls = 0;
			    done = 0;
			    while (!done)
			      {
				fill_shft = fill_skew - dst_skew;
				fill_pxls &= -(1 << fill_skew);
				if (fill_shft > 0)
				  {
				    dst_pxls |= (fill_pxls >> fill_shft);
				    if ((fill_count -= (32 - fill_skew)) > 0)
				      {
					dst_skew += (32 - fill_skew);
					fill_pxls = *fill_int++;
					fill_skew = 0;    
				      }
				    else
				      {
					dst_skew +=
						(32 - fill_skew + fill_count);
					dst_pxls &= ((1 << dst_skew) - 1);
				      }
				  }
				else	/* if fill_shft <= 0 */
				  {
				    fill_shft = -fill_shft;
				    dst_pxls |= (fill_pxls << fill_shft);
				    if ((fill_count -=
					(32 - fill_skew - fill_shft)) >= 0)
				      {
					if (fill_shft)
					    fill_skew = 32 - fill_shft;
					else
					  {
					    fill_pxls = *fill_int++;
					    fill_skew = 0;    
					  }
					dst_skew = 0;
					done = ~0;
				      }
				    else
				      {
					dst_skew = 32 + fill_count;
					dst_pxls &= ((1 << dst_skew) - 1);
				      }
				  }
				if (fill_count <= 0)
				  {
				    fill_int = fill_lft_int;
				    fill_count = fill_width;
				    fill_skew = fill_lft_skew;
				    fill_pxls = *fill_int++
							& -(1 << fill_skew);
				  }
			      }			
#else	/* i386 */
			    dst_pxls = 0;
			    done = 0;
			    while (!done)
			      {
				fill_shft = dst_skew - fill_skew;
				if (fill_shft > 0)
				  {
				    dst_pxls |= (fill_pxls << fill_shft);
				    dst_skew -= (fill_skew + 1);
				    if ((fill_count -= (fill_skew + 1)) > 0)
				      {
					fill_pxls = *fill_int++;
					fill_skew = 31;    
				      }
				    else
				      {
					dst_skew =
						(-fill_count + fill_shft - 1);
					dst_pxls &= -(2 << dst_skew);
				      }
				  }
				else	/* if fill_shft <= 0 */
				  {
				    fill_shft = -fill_shft;
				    fill_mask = 1 << fill_skew;
				    fill_pxls &= (fill_mask | (fill_mask - 1));
				    dst_pxls |= (fill_pxls >> fill_shft);
				    if ((fill_count -=
					(fill_skew + 1 - fill_shft)) >= 0)
				      {
					if (fill_shft)
					    fill_skew = fill_shft - 1;
					else
					{
					    fill_pxls = *fill_int++;
					    fill_skew = 31;    
					}
					dst_skew = 31;
					done = ~0;
				      }
				    else
				      {
					dst_skew = -fill_count - 1;
					dst_pxls &= -(2 << dst_skew);
				      }
				  }
				if (fill_count <= 0)
				  {
				    fill_int = fill_lft_int;
				    fill_count = fill_width;
				    fill_skew = fill_lft_skew;
				    fill_mask = 1 << fill_skew;
				    fill_pxls = *fill_int++
					    & (fill_mask | (fill_mask - 1));
				  }
			      }			
#endif	/* i386 */

#ifdef	ROP_DRAW
			    if (attrs->col)
			      {
				    dst_pxls &= rht_mask;
				    *dst_lft |= dst_pxls;
			      }
			    else
			      {
				    dst_pxls = ~dst_pxls | ~rht_mask;
				    *dst_lft &= dst_pxls;

			      }
#else	/* ROP_DRAW */
			    dst_pxls &= rht_mask;
			    Set_Word(dst_pxls,dst_lft,dst_pxls,rop);
#endif	/* ROP_DRAW */
			    if (++cur_fill_y >= fill_height)
			      {
				cur_fill_y = 0;
				fill_lft_adr =
				    (Unsgn8 *) ((Unsgn32) fill_base_y_adr
						    + (fill_base_x >> 3));
				fill_strt_adr =
				    (Unsgn8 *) ((Unsgn32) fill_base_y_adr
						    + (fill_strt.x >> 3));
			      }
			    else
			      {
				fill_strt_adr += fill_linebytes;
				fill_lft_adr += fill_linebytes;
			      }
			    dst_lft_adr += dst_linebytes;
			  }  	
		      }
	  	  }
	      }
	  }
  }
