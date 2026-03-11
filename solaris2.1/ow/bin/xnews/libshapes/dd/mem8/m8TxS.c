#ident "@(#)m8TxS.c	23.8 92/03/25 LIBSHAPES_DD_MEM8 SMI"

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
 *	@@@@@ @@@@@ @   @  @@@
 *	  @   @      @ @  @   
 *	  @   @@@@    @    @@@
 *	  @   @      @ @      @
 *	  @   @@@@@ @   @  @@@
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
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "mem/rop_all.h"

#ifdef	i386
#define	Pack_Nibble(nibble)						\
	nibble &= 3;							\
	nibble |= nibble << 2;
#define	Pack_Byte(byte)							\
	byte &= 15;							\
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
 * TEXTURE_SHAPE(dst_raster, attrs, shape)
 *
 * Render the given texture on the specified destination raster
 * clipped by the specified shape with CTX_FILL_ORG relative to the
 * origin of the destination raster.
 *
 ****/
TEXTURE_SHAPE(dst_raster, attrs, shape)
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
	    fill_base_x = fill_raster->RAS_ORG.x - fill_raster->ras_base.x;
	    fill_base_y = fill_raster->RAS_ORG.y - fill_raster->ras_base.y;
	  }
	else
	  {
            Fatal_Internal(SH_MEM_TEXS_NULL_FILL_RAS,
			"\nTEXTURE_SHAPE: Context CTX_FILL_RASTER is NULL.");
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
	    Fatal_Internal(SH_MEM_TEXS_BAD_SHAPE,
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
		   Get_Screen(fill_raster->ras_screen,SCR_HEIGHT)-1;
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
	    Fatal_Internal(SH_MEM_TEXS_RAS_UNUSABLE,
	    "\nTEXTURE_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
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
#ifdef	sparc
FAST	    Sgn32	dst_count;
FAST	    Sgn32	n;
#else	/* sparc */
FAST	    Sgn16	dst_count;
FAST	    Sgn16	n;
#endif	/* sparc */
	    Sgn32	cur_fill_y;
	    Unsgn32 	fill_data[33]; /* fill raster data replication area */
	    Unsgn32 	*repl_data, *repl_start;
	    Unsgn8 	*orig_data;
	    Unsgn32 	isopt = 0;
	    Unsgn8	*dst_y_adr;
	    Unsgn8	*dst_lft_adr, *dst_rht_adr;
	    Unsgn8	*fill_lft_adr, *fill_strt_adr, *fill_strt_y_adr;
	    Unsgn8	*fill_base_y_adr = fill_raster->RAS_DATA;
	    Unsgn32	dst_lft_skew;
	    Unsgn32	fill_strt_width;
	    Sgn32   	dst_frst_y = -32768;
	    Sgn32	fill_prev_y = -32768;
	    Unsgn32	rop = attrs->rop;
	    Unsgn32	dst_linebytes = dst_raster->RAS_LINEBYTES;
	    Unsgn32	fill_linebytes = fill_raster->RAS_LINEBYTES;
#ifdef	BIT_PLANE
FAST	    Unsgn32	mask = attrs->plane_enable & 
			       dst_raster->ras_screen->SCR_MAX_PLANE_MASK;

	    mask |= mask << 8;
	    mask |= mask << 16;
#else	/* BIT_PLANE */
	    Unsgn32	mask = ~0;
#endif	/* BIT_PLANE */ 

    	    assert((dst_linebytes & 3) == 0);
    	    assert((fill_linebytes & 3) == 0);

	    if (fill_raster->ras_depth_index == RAS_DEPTH_1)
	      {
FAST	    	Unsgn32	dst_pxls, dst_mask;
FAST	    	Sgn32	fill_shft;
		extern Unsgn32 sh_pxl_masks[];
		Sgn32 i;
		Unsgn32 pxl_colors[16];
	    	Unsgn32	fg_clr = attrs->col;
	    	Unsgn32	bk_clr = attrs->bcol;

		fg_clr |= fg_clr << 8;
		fg_clr |= fg_clr << 16;
		bk_clr |= bk_clr << 8;
		bk_clr |= bk_clr << 16;

            	for (i = 15; i >= 0; i--)
                    pxl_colors[i] = ((fg_clr & sh_pxl_masks[i])
                            		| (bk_clr & sh_pxl_masks[15-i]));

		if (fill_base_y > 0) 
		    fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_base_y_adr
			    + (Unsgn32) ((Unsgn16) fill_base_y
			    * (Unsgn16) fill_linebytes));

		repl_start = repl_data =
				    (Unsgn32 *) ((Unsgn32)&fill_data[1] & ~3);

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
			isopt = ~0;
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

		if (isopt)	/* optimal width fill raster */
		  {
FAST		    Unsgn32	*colors = pxl_colors;
FAST		    Unsgn32	four_pxls;
		    Unsgn32	*fill_top_int;
		    Unsgn32	fill_pxls;
		    Sgn32	count, by8count;
		    Unsgn32	lft_mask, rht_mask;
		    Unsgn32	dst_skew, fill_skew;
		    Unsgn32	*dst_save;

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
				+ (Unsgn32) ((Unsgn16)(dst_left.y - dst_base_y)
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
					    + (dst_left.x - dst_base_x));
			    dst_lft = (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_right.x - dst_base_x));
			    fill_top_int =
					(Unsgn32 *)(((Unsgn32)fill_base_y_adr
					    + (fill_base_x >> 3)) & ~3L);
			    fill_lft_adr = (Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_base_x >> 3));
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32)fill_strt_y_adr
					    + (fill_strt.x >> 3));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = ((Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L))
					    - dst_lft;
#ifdef	i386
			    fill_skew = (((Unsgn32) fill_strt_adr & 3L) << 3)
					    + (fill_strt.x & 0x07);
			    dst_skew = dst_lft_skew =
					    ((Unsgn32)dst_lft_adr & 0x1F);
			    dst_mask = (Unsgn32)dst_lft_adr & 3L;
			    if (dst_mask == 1) lft_mask = 0xFFFFFF00;
			    else if (dst_mask == 2) lft_mask = 0xFFFF0000;
			    else if (dst_mask == 3) lft_mask = 0xFF000000;
			    else lft_mask = ~0;
			    dst_mask = (Unsgn32)dst_rht_adr & 3L;
			    if (dst_mask == 0) rht_mask = 0x000000FF;
			    else if (dst_mask == 1) rht_mask = 0x0000FFFF;
			    else if (dst_mask == 2) rht_mask = 0x00FFFFFF;
			    else rht_mask = ~0;
#else	/* i386 */
			    fill_skew =
				    ((3 - ((Unsgn32) fill_strt_adr & 3L)) << 3)
					    + (7 - (fill_strt.x & 0x07));
			    dst_skew = dst_lft_skew =
					    31 - ((Unsgn32)dst_lft_adr & 0x1F);
			    dst_mask = (Unsgn32)dst_lft_adr & 3L;
			    if (dst_mask == 1) lft_mask = 0x00FFFFFF;
			    else if (dst_mask == 2) lft_mask = 0x0000FFFF;
			    else if (dst_mask == 3) lft_mask = 0x000000FF;
			    else lft_mask = ~0;
			    dst_mask = (Unsgn32)dst_rht_adr & 3L;
			    if (dst_mask == 0) rht_mask = 0xFF000000;
			    else if (dst_mask == 1) rht_mask = 0xFFFF0000;
			    else if (dst_mask == 2) rht_mask = 0xFFFFFF00;
			    else rht_mask = ~0;
#endif	/* i386 */
			    if (count > 1)
			      {
				if (rht_mask == ~0)
				     by8count = (count - 1) >> 3;
				else by8count = (count - 2) >> 3;
			      }
			    else by8count = 0;

			    while (--n >= 0)
			      {
				dst_lft =
				    (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
				fill_pxls =
				    *(Unsgn32 *)((Unsgn32)fill_lft_adr & ~3L);
				dst_count = count;
				dst_mask = mask & lft_mask;
				if (!dst_count) dst_mask &= rht_mask;
				fill_shft = dst_skew - fill_skew;
				if (fill_shft != 0)
				  {
#ifdef	i386
				    if (fill_shft > 0)
				      {
					dst_pxls = fill_pxls << fill_shft;
					dst_pxls |=
					    fill_pxls >> (32 - fill_shft);
				      }
				    else
				      {
					dst_pxls = fill_pxls >> -fill_shft;
					dst_pxls |=
					    (fill_pxls << (32 + fill_shft));
				      }
#else	/* i386 */
				    if (fill_shft > 0)
				      {
					dst_pxls = fill_pxls << fill_shft;
					dst_pxls |=
					    (fill_pxls >> (32 - fill_shft));
				      }
				    else
				      {
					dst_pxls = fill_pxls >> -fill_shft;
					dst_pxls |=
					    (fill_pxls << (32 + fill_shft));
				      }
#endif	/* i386 */
				  }
				else dst_pxls = fill_pxls;

#ifdef	i386
				fill_shft = dst_lft_skew & 0xFC;
				dst_count--;
				four_pxls = *(colors +
					((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
				Set_Pixel(four_pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				Set_Masked_Pixel(four_pxls,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
				if (fill_shft == 28) fill_shft = 0;
				else fill_shft += 4;
				dst_save = dst_lft;
				dst_mask = mask;

				if (by8count > 0)
				  {
				    FAST	Unsgn32 nbl_count = 8;
				    do
				      {
					dst_count = by8count;
					dst_lft = ++dst_save;		
					four_pxls = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
					do
					  {
					    Set_Pixel(four_pxls,dst_lft,
								dst_mask,rop);
					    dst_lft += 8;
					  }
					while (--dst_count > 0);
					if (fill_shft == 28) fill_shft = 0;
					else fill_shft += 4;
				      }
				    while (--nbl_count > 0);
				    dst_lft -= 7;
				    dst_count = count - 1 - (by8count << 3);
				  }		    
				else dst_lft++;

				while (dst_count > 0)
				  { 
				    dst_count--;
				    four_pxls = *(colors +
					((dst_pxls >> fill_shft) & 0xF));
				    Set_Pixel(four_pxls,dst_lft,dst_mask,rop);
				    if ((fill_shft += 4) == 32) fill_shft = 0;
				    dst_lft++;
				  }

				if (dst_count == 0)
				  { 
				    dst_mask &= rht_mask;
				    four_pxls = *(colors +
					((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
				    Set_Pixel(four_pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(four_pxls,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
				  }

#else	/* i386 */
				fill_shft = dst_lft_skew & 0xFC;
				dst_count--;
				four_pxls = *(colors +
					((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
				Set_Pixel(four_pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				Set_Masked_Pixel(four_pxls,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
				if (fill_shft == 0) fill_shft = 28;
				else fill_shft -= 4;
				dst_save = dst_lft;
				dst_mask = mask;

				if (by8count > 0)
				  {
				    FAST	Unsgn32 nbl_count = 8;
				    do
				      {
					dst_count = by8count;
					dst_lft = ++dst_save;		
					four_pxls = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
					do
					  {
					    Set_Pixel(four_pxls,dst_lft,
								dst_mask,rop);
					    dst_lft += 8;
					  }
					while (--dst_count > 0);
					if (fill_shft == 0) fill_shft = 28;
					else fill_shft -= 4;
				      }
				    while (--nbl_count > 0);
				    dst_lft -= 7;
				    dst_count = count - 1 - (by8count << 3);
				  }		    
				else dst_lft++;

				while (dst_count > 0)
				  { 
				    dst_count--;
				    four_pxls = *(colors +
					((dst_pxls >> fill_shft) & 0xF));
				    Set_Pixel(four_pxls,dst_lft,dst_mask,rop);
				    if ((fill_shft -= 4) < 0) fill_shft = 28;
				    dst_lft++;
				  }

				if (dst_count == 0)
				  { 
				    dst_mask &= rht_mask;
				    four_pxls = *(colors +
					((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
				    Set_Pixel(four_pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(four_pxls,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
				  }

#endif	/* i386 */
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr = (Unsgn8 *) fill_top_int;
				  }
				else fill_lft_adr += fill_linebytes;
				dst_lft_adr += dst_linebytes;
			      }  	
			  }
		      }
		  }
		else	/* non optimal width fill raster */
		  {
FAST 		    Unsgn32	*fill_int;
FAST		    Unsgn32	*colors = pxl_colors;
FAST 		    Unsgn32	fill_pxls;
FAST 		    Sgn32	fill_count;
FAST 		    Unsgn32	fill_skew, dst_skew;
		    Unsgn32	fill_strt_skew, dst_strt_skew;
		    Unsgn32	lft_mask, rht_mask, fill_mask;
		    Unsgn32	fill_lft_skew, first, done;
		    Sgn32	count;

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
				+ (Unsgn32) ((Unsgn16)(dst_left.y - dst_base_y)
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
			    fill.x = (fill_map.x + dst_left.x -
				 Get_Raster(dst_raster, RAS_XORG)) % fill_width;
			    fill_strt.x = fill_base_x + fill.x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_left.x - dst_base_x));
			    dst_lft = (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_right.x  - dst_base_x));
			    fill_lft_adr = (Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_base_x >> 3));
			    fill_strt_adr =
					   (Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_strt.x >> 3));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = ((Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L))
					    - dst_lft;
#ifdef	i386
			    fill_strt_skew =
					   (((Unsgn32)fill_strt_adr & 3L) << 3)
					    + (fill_strt.x & 0x07);
			    fill_lft_skew = (((Unsgn32)fill_lft_adr & 3L) << 3)
					    + (fill_base_x & 0x07);
			    dst_strt_skew = dst_lft_skew =
					    ((Unsgn32) dst_lft_adr & 0x1F);
			    dst_mask = (Unsgn32)dst_lft_adr & 3L;
			    if (dst_mask == 1) lft_mask = 0xFFFFFF00;
			    else if (dst_mask == 2) lft_mask = 0xFFFF0000;
			    else if (dst_mask == 3) lft_mask = 0xFF000000;
			    else lft_mask = ~0;
			    dst_mask = (Unsgn32)dst_rht_adr & 3L;
			    if (dst_mask == 0) rht_mask = 0x000000FF;
			    else if (dst_mask == 1) rht_mask = 0x0000FFFF;
			    else if (dst_mask == 2) rht_mask = 0x00FFFFFF;
			    else rht_mask = ~0;
#else	/* i386 */
			    fill_strt_skew =
				    ((3 - ((Unsgn32) fill_strt_adr & 3L)) << 3)
					    + (7 - (fill_strt.x & 0x07));
			    fill_lft_skew =
				    ((3-((Unsgn32)fill_lft_adr & 3L)) << 3)
					    + (7 - (fill_base_x & 0x07));
			    dst_strt_skew = dst_lft_skew =
				    31 - ((Unsgn32) dst_lft_adr & 0x1F);
			    dst_mask = (Unsgn32)dst_lft_adr & 3L;
			    if (dst_mask == 1) lft_mask = 0x00FFFFFF;
			    else if (dst_mask == 2) lft_mask = 0x0000FFFF;
			    else if (dst_mask == 3) lft_mask = 0x000000FF;
			    else lft_mask = ~0;
			    dst_mask = (Unsgn32)dst_rht_adr & 3L;
			    if (dst_mask == 0) rht_mask = 0xFF000000;
			    else if (dst_mask == 1) rht_mask = 0xFFFF0000;
			    else if (dst_mask == 2) rht_mask = 0xFFFFFF00;
			    else rht_mask = ~0;
#endif	/* i386 */							
			    fill_strt_width = fill_width - fill.x;

			    while (--n >= 0)
			      {
				dst_lft =
				    (Unsgn32 *)((Unsgn32) dst_lft_adr & ~3L);
				fill_int =
				    (Unsgn32 *)((Unsgn32) fill_strt_adr & ~3L);
				fill_pxls = *fill_int++;
				fill_lft_int =
				    (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);
				fill_count = fill_strt_width;
				dst_count = count;
				fill_skew = fill_strt_skew;
				dst_skew = dst_strt_skew;

				first = ~0;
				dst_mask = mask & lft_mask;
				if (!dst_count) dst_mask &= rht_mask;

				while (dst_count >= 0)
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
					    dst_pxls |=
						(fill_pxls >> fill_shft);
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
						dst_pxls &=
							((1 << dst_skew) - 1);
					      }
					  }
					else	/* if fill_shft <= 0 */
					  {
					    fill_shft = -fill_shft;
					    dst_pxls |=
						(fill_pxls << fill_shft);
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
						done = ~0;
					      }
					    else
					      {
						dst_skew = 32 + fill_count;
						dst_pxls &=
							((1 << dst_skew) - 1);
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
/* 	
 * use fill_shft for shifting and dst_skew to hold result since they are
 * temporarily available register variables
 */
				    if (first)
				      {
					fill_shft = dst_lft_skew & 0xFC;
					first = 0;
					dst_count--;
					dst_skew = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
					Set_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#else	/* BIT_PLANE */
					Set_Masked_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
					fill_shft += 4;
					dst_lft++;
					dst_mask = mask;
				      }
				    else fill_shft = 0;

#ifdef	ROP_DRAW
				    if (dst_count >= 8)
				      {
					switch(fill_shft)
					  {
					    case 0:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 4:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 4) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 8:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 8) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 12:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 12) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 16:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 16) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 20:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 20) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 24:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 24) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 28:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 28) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
						fill_shft = 32;
					  }
				      }
				    else
#endif	/* ROP_DRAW */
				    while ((fill_shft <= 28)
						&& (dst_count > 0))
				      { 
					dst_count--;
					dst_skew = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
					Set_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
					fill_shft += 4;
					dst_lft++;
				      }

				    if ((dst_count == 0) && (fill_shft <= 28))
				      { 
					dst_count--;
					dst_mask &= rht_mask;
					dst_skew = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
					Set_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#else	/* BIT_PLANE */
					Set_Masked_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
					fill_shft += 4;
					dst_lft++;
				      }
				    dst_skew = 0;
				  }							

#else	/* i386 */
				    dst_pxls = 0;
				    done = 0;
				    while (!done)
				      {
					fill_shft = dst_skew - fill_skew;
					if (fill_shft > 0)
					  {
					    dst_pxls |=
						(fill_pxls << fill_shft);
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
					    dst_pxls |=
						(fill_pxls >> fill_shft);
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
/* 	
 * use fill_shft for shifting and dst_skew to hold result since they are
 * temporarily available register variables
 */

				    if (first)
				      {
					fill_shft = dst_lft_skew & 0xFC;
					first = 0;
					dst_count--;
					dst_skew = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
					Set_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#else	/* BIT_PLANE */
					Set_Masked_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
					fill_shft -= 4;
					dst_lft++;
					dst_mask = mask;
				      }
				    else fill_shft = 28;

#ifdef	ROP_DRAW
				    if (dst_count >= 8)
				      {
					switch(fill_shft)
					  {
					    case 28:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 28) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 24:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 24) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 20:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 20) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 16:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 16) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 12:
						dst_count--;
						Set_Pixel(*(colors +
						     ((dst_pxls >> 12) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 8:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 8) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 4:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls >> 4) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
					    case 0:
						dst_count--;
						Set_Pixel(*(colors +
						    ((dst_pxls) & 0xF)),
							dst_lft,dst_mask,rop);
						dst_lft++;
						fill_shft =- 4;
					  }
				      }
				    else
#endif	/* ROP_DRAW */
				    while ((fill_shft >= 0) && (dst_count > 0))
				      { 
					dst_count--;
					dst_skew = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
					Set_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
					fill_shft -= 4;
					dst_lft++;
				      }

				    if ((dst_count == 0) && (fill_shft >= 0))
				      { 
					dst_count--;
					dst_mask &= rht_mask;
					dst_skew = *(colors +
					    ((dst_pxls >> fill_shft) & 0xF));
#ifdef	BIT_PLANE
					Set_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#else	/* BIT_PLANE */
					Set_Masked_Pixel(dst_skew,dst_lft,
								dst_mask,rop);
#endif	/* BIT_PLANE */
					fill_shft -= 4;
					dst_lft++;
				      }
				    dst_skew = 31;
				  }
#endif	/* i386 */
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr =
					   (Unsgn8 *)((Unsgn32) fill_base_y_adr
							+ (fill_base_x >> 3));
				    fill_strt_adr =
					   (Unsgn8 *)((Unsgn32) fill_base_y_adr
							+ (fill_strt.x >> 3));
				  }
				else
				  {
				    fill_strt_adr += fill_linebytes;
				    fill_lft_adr += fill_linebytes;
				  }
				dst_lft_adr += dst_linebytes;
				dst_rht_adr += dst_linebytes;
			      }  	
			  }
		      }
		  }
	      }
	    else	/* fill raster->ras_depth_index == RAS_DEPTH_8 */
	      {
		if (fill_base_y > 0) 
		    fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_base_y_adr
			    + (Unsgn32) ((Unsgn16) fill_base_y
			    * (Unsgn16) fill_linebytes));

		repl_start = repl_data =
				    (Unsgn32 *) ((Unsgn32)&fill_data[1] & ~3);
		if (fill_height <= 16)
		  {
		    orig_data = fill_base_y_adr + fill_base_x;
		    switch (fill_width)
		      {
FAST    		Unsgn32	new_data;
			Unsgn32	i;

			case 2:
			if (fill_height <=16)
			  {
			    isopt = ~0;
			    for (i = 0; i < fill_height; i++)
			      {
				new_data = *(Unsgn16 *)orig_data;
				orig_data = (Unsgn8 *) (Unsgn32) orig_data
						+ fill_linebytes;
				new_data |= (new_data << 16);
				*repl_data++ = new_data;
			      }
			    fill_linebytes = 4;
			    fill_width = 4;
			    fill_base_y_adr = (Unsgn8 *)repl_start;
			  }
			break;

			case 4:
			if (fill_height <=16) isopt = ~0;
			break;

			default:
			break;
		      }
		  }

/*
 * if X11 copy plane
 */
		if (attrs->fill_style == CTX_FILL_OPAQUE_STIPPLED)
		  {
FAST		    Sgn32	fill_count;
FAST		    Unsgn32	dst_pxls;
FAST		    Unsgn8	*dst_char,*fill_char;
FAST		    Unsgn8	fg_clr = attrs->col;
FAST		    Unsgn8	bk_clr = attrs->bcol;
FAST		    Sgn32	pxl;
		    Unsgn8	fill_plane_mask =
					fill_raster->RAS_PLANE_ENABLE & 
	 			        fill_raster->ras_screen->SCR_MAX_PLANE_MASK;
		    Unsgn8	*fill_top_adr;
		    Unsgn32	count;
#ifdef	i386
		    Unsgn32	upr_fg_clr = fg_clr << 24;
		    Unsgn32	upr_bk_clr = bk_clr << 24;
#endif	/* i386 */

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
					% fill_width;
			    fill_strt.x = fill_base_x + fill.x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_left.x - dst_base_x));
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_right.x - dst_base_x));
			    fill_top_adr =
					(Unsgn8 *)((Unsgn32)fill_base_y_adr
					    + fill_base_x);
			    fill_lft_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + fill_base_x);
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + fill_strt.x);
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = dst_right.x - dst_left.x + 1;

			    while (--n >= 0)
			      {
				dst_count = count;
				fill_count = fill_width - fill.x;
				fill_char = fill_strt_adr;
				dst_char = dst_lft_adr;

				while (((Unsgn32) dst_char & 3L)
							&& (dst_count > 0))
				  {
				    if (fill_count <= 0)		
				      {
					fill_count = fill_width;
					fill_char = fill_lft_adr;
				      }
				    if (*fill_char++ & fill_plane_mask)
				      {
					Set_Pixel(fg_clr,dst_char,
							(Unsgn8)mask,rop);
				      }
				    else
				      {
					Set_Pixel(bk_clr,dst_char,
							(Unsgn8)mask,rop);
				      }
				    ++dst_char;
				    --dst_count;
				    --fill_count;
				  }
				while (dst_count > 3)			
				  {
				    if (fill_count <= 0)		
				      {
					fill_count = fill_width;
					fill_char = fill_lft_adr;
				      }
				    if (fill_count > 3)			
				      {
					for (pxl = 3; pxl >= 0; --pxl)
					  {
#ifdef	i386
					    dst_pxls >>= 8;
					    if (*fill_char++ & fill_plane_mask)
						dst_pxls |= upr_fg_clr;
					    else dst_pxls |= upr_bk_clr;
#else	/* i386 */
					    dst_pxls <<= 8;
					    if (*fill_char++ & fill_plane_mask)
						dst_pxls |= fg_clr;
					    else dst_pxls |= bk_clr;
#endif	/* i386 */
					  }
					fill_count -= 4;
				      }
				    else
				      {
					for (pxl = 3; pxl >= 0; --pxl)
					  {
#ifdef	i386
					    dst_pxls >>= 8;
					    if (*fill_char++ & fill_plane_mask)
						dst_pxls |= upr_fg_clr;
					    else dst_pxls |= upr_bk_clr;
#else	/* i386 */
					    dst_pxls <<= 8;
					    if (*fill_char++ & fill_plane_mask)
						dst_pxls |= fg_clr;
					    else dst_pxls |= bk_clr;
#endif	/* i386 */
					    if (--fill_count <= 0)	
					      {
						fill_count = fill_width;
						fill_char = fill_lft_adr;
					      }
					  }
				      }
				    Set_Pixel(dst_pxls,((Unsgn32 *)dst_char),
								    mask,rop);
				    dst_char =
					(Unsgn8 *)((Unsgn32) dst_char + 4);
				    dst_count -= 4;
				  }
				while (--dst_count >= 0)		
				  {
				    if (fill_count <= 0)		
				      {
					fill_count = fill_width;
					fill_char = fill_lft_adr;
				      }
				    if (*fill_char++ & fill_plane_mask)
				      {
					Set_Pixel(fg_clr,dst_char,
							(Unsgn8)mask,rop);
				      }
				    else
				      {
					Set_Pixel(bk_clr,dst_char,
							(Unsgn8)mask,rop);
				      }
				    ++dst_char;
				    --fill_count;
				  }
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr = fill_top_adr;
				    fill_strt_adr =
					(Unsgn8 *)((Unsgn32)fill_lft_adr
						+ fill_strt.x);
				  }
				else
				  {
				    fill_strt_adr += fill_linebytes;
				    fill_lft_adr += fill_linebytes;
				  }
				dst_lft_adr += dst_linebytes;
				dst_rht_adr += dst_linebytes;
			      }  	
			  }
		      }
		    return;
		  }

		if (isopt)	/* optimal width fill raster */
		  {
FAST		    Unsgn32	fill_int;
FAST		    Unsgn8	*fill_adr;
		    Sgn32	count, i;
		    Unsgn32	lft_mask, rht_mask;
		    Unsgn8	*fill_top_adr;
		    Sgn32	fill_count;
		    union
		      {
			Unsgn32	pxls;
			Unsgn8	pxl[4];
		      } fill_tbl[16];
		    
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
					    + (dst_left.x - dst_base_x));
			    dst_lft = (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_right.x - dst_base_x));
			    fill_top_adr =
					(Unsgn8 *)((Unsgn32)fill_base_y_adr
					    + fill_base_x);
			    fill_lft_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + fill_base_x);
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + fill_strt.x);
			    n = y_max - dst_frst_y;
			    count = ((Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L))
					    - dst_lft;

#ifdef	i386
			    dst_count = (Unsgn32)dst_lft_adr & 3L;
			    if (dst_count == 1) lft_mask = 0xFFFFFF00;
			    else if (dst_count == 2) lft_mask = 0xFFFF0000;
			    else if (dst_count == 3) lft_mask = 0xFF000000;
			    else lft_mask = ~0;
			    dst_count = (Unsgn32)dst_rht_adr & 3L;
			    if (dst_count == 0) rht_mask = 0x000000FF;
			    else if (dst_count == 1) rht_mask = 0x0000FFFF;
			    else if (dst_count == 2) rht_mask = 0x00FFFFFF;
			    else rht_mask = ~0;
#else	/* i386 */
			    dst_count = (Unsgn32)dst_lft_adr & 3L;
			    if (dst_count == 1) lft_mask = 0x00FFFFFF;
			    else if (dst_count == 2) lft_mask = 0x0000FFFF;
			    else if (dst_count == 3) lft_mask = 0x000000FF;
			    else lft_mask = ~0;
			    dst_count = (Unsgn32)dst_rht_adr & 3L;
			    if (dst_count == 0) rht_mask = 0xFF000000;
			    else if (dst_count == 1) rht_mask = 0xFFFF0000;
			    else if (dst_count == 2) rht_mask = 0xFFFFFF00;
			    else rht_mask = ~0;
#endif	/* i386 */
			    if (!count) lft_mask &= rht_mask;
#ifdef	BIT_PLANE
			    lft_mask &= mask;
			    rht_mask &= mask;
#endif	/* BIT_PLANE */
			    cur_fill_y = fill.y;
			    for (i = fill_height; i > 0; i--)
			      {
				fill_count = fill_width - fill.x;
				fill_adr = fill_strt_adr;
				dst_count = (Unsgn32)dst_lft_adr & 3;
				for (fill_int = 0; fill_int < 4; fill_int++)
				  {
				    fill_tbl[cur_fill_y].pxl[dst_count++] =
					*fill_adr++;
				    dst_count &= 3;
				    if (--fill_count <= 0)
				      {
					fill_count = fill_width;
					fill_adr = fill_lft_adr;
				      }
				  }
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr = fill_top_adr;
				    fill_strt_adr =
					(Unsgn8 *) ((Unsgn32) fill_lft_adr
						+ fill_strt.x);
				  }
				else
				  {
				    fill_strt_adr += fill_linebytes;
				    fill_lft_adr += fill_linebytes;
				  }

			      }
			    cur_fill_y = fill.y;

			    while (--n >= 0)
			      {
				fill_int = fill_tbl[cur_fill_y].pxls;
				dst_lft =
				    (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
				dst_count = count;
#ifdef	BIT_PLANE
				Set_Pixel(fill_int,dst_lft,lft_mask,rop);
#else	/* BIT_PLANE */
			       Set_Masked_Pixel(fill_int,dst_lft,lft_mask,rop);
#endif	/* BIT_PLANE */
				dst_lft++;
				if (--dst_count >= 0)
				  {
#ifndef	ROP_DRAW
				    while (--dst_count >= 0)
				      {
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
				      }
#else	/* ROP_DRAW */
				    while (dst_count >= 4)
				      {
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
					dst_count -= 4;
				      }

				    switch(dst_count)
				      {
					case 3:
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
					case 2:
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
					case 1:
					Set_Pixel(fill_int,dst_lft,mask,rop);
					dst_lft++;
				      }
#endif	/* ROP_DRAW */

#ifdef	BIT_PLANE
				    Set_Pixel(fill_int,dst_lft,rht_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(fill_int,dst_lft,
								rht_mask,rop);
#endif	/* BIT_PLANE */
				  }
				if (++cur_fill_y >= fill_height)
				    cur_fill_y = 0;
				dst_lft_adr += dst_linebytes;
			      }
			  }
		      }
		  }
		else	/* non optimal fill raster width */
		  {
FAST		    Sgn32	fill_count;
FAST		    Unsgn8	*dst_l_adr,*dst_r_adr,*dst_last;
FAST		    Unsgn8	*fill_adr;
		    Unsgn8	*fill_top_adr;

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
					% fill_width;
			    fill_strt.x = fill_base_x + fill.x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_left.x - dst_base_x));
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					    + (dst_right.x - dst_base_x));
			    fill_top_adr =
					(Unsgn8 *)((Unsgn32)fill_base_y_adr
					    + fill_base_x);
			    fill_lft_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + fill_base_x);
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + fill_strt.x);
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;

			    while (--n >= 0)
			      {
				fill_count = fill_width - fill.x;
				fill_adr = fill_strt_adr;
				dst_l_adr = dst_lft_adr;
				dst_r_adr = dst_rht_adr;

				while (dst_l_adr <= dst_r_adr)
				  {
				    while (((Unsgn32) dst_l_adr & 3L)
					 && (dst_l_adr < dst_r_adr))
				      {
					if (fill_count <= 0)
					  {
					    fill_count = fill_width;
					    fill_adr = fill_lft_adr;
					  }
					Set_Pixel(*fill_adr,dst_l_adr,
							    (Unsgn8)mask,rop);
					fill_adr++;
					dst_l_adr++;
					--fill_count;
				      }
				    if (fill_count <= 0)
				      {
					fill_count = fill_width;
					fill_adr = fill_lft_adr;
				      }
				    switch ((Unsgn32) fill_adr & 3L)
				      {
					case 0:
					  {
					    dst_last = (Unsgn8 *)
						((Unsgn32) dst_r_adr & ~3L);
					    while ((dst_l_adr < dst_last)
						&& (fill_count > 3))
					      {
					      Set_Pixel((*(Unsgn32 *)fill_adr),
						    ((Unsgn32 *)dst_l_adr),
						    (Unsgn32)mask,rop);
						fill_adr = (Unsgn8 *)
						    ((Unsgn32) fill_adr + 4);
						dst_l_adr = (Unsgn8 *)
						    ((Unsgn32)dst_l_adr + 4);
						fill_count -= 4;
					      }
					  }
					break;

					case 2:
					  {
					    dst_last = (Unsgn8 *)
						((Unsgn32)dst_r_adr & ~1L);
					    while ((dst_l_adr < dst_last)
						&& (fill_count > 1))
					      {
					      Set_Pixel((*(Unsgn16 *)fill_adr),
						    ((Unsgn16 *)dst_l_adr),
						    (Unsgn16)mask,rop);
						fill_adr = (Unsgn8 *)
						    ((Unsgn32) fill_adr + 2);
						dst_l_adr = (Unsgn8 *)
						    ((Unsgn32)dst_l_adr + 2);
						fill_count -= 2;
					      }
					  }
					break;

					default:
					break;
				      }
				    while ((dst_l_adr <= dst_r_adr)
						&& (fill_count > 0))
				      {
					Set_Pixel(*fill_adr,dst_l_adr,
							    (Unsgn8)mask,rop);
					fill_adr++;
					dst_l_adr++;
					--fill_count;
				      }
				  }
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr = fill_top_adr;
				    fill_strt_adr = 
					(Unsgn8 *) ((Unsgn32) fill_base_y_adr
						+ fill_strt.x);
				  }
				else
				  {
				    fill_strt_adr += fill_linebytes;
				    fill_lft_adr += fill_linebytes;
				  }
				dst_lft_adr += dst_linebytes;
				dst_rht_adr += dst_linebytes;
			      }
			  }
		      }
	          }
	      }
	  }
  }
