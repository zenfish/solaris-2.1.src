#ident "@(#)m32TxS.c	23.6 91/07/08 LIBSHAPES_DD_MEM32 SMI"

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
	    fill_base_x = fill_raster->ras_base.x;
	    fill_base_y = fill_raster->ras_base.y;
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
#else	/* BIT_PLANE */
	    Unsgn32	mask = ~0;
#endif	/* BIT_PLANE */ 

    	    assert((dst_linebytes & 3) == 0);
    	    assert((fill_linebytes & 3) == 0);

	    if (fill_raster->ras_depth_index == RAS_DEPTH_1)
	      {
FAST	    	Unsgn32	dst_pxls, dst_mask;
FAST	    	Sgn32	fill_shft;
		Sgn32 i;
	    	Unsgn32	fg_clr = attrs->col;
	    	Unsgn32	bk_clr = attrs->bcol;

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

		if (fill_base_y > 0) 
		    fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_base_y_adr
			    + (Unsgn32) ((Unsgn16) fill_base_y
			    * (Unsgn16) fill_linebytes));

		  {
FAST		    Sgn32	fill_count;
FAST		    Unsgn32	fill_pxls, fill_mask, fill_lft_mask;
FAST		    Unsgn32	*fill_int;
		    Unsgn32	*fill_top_int;
		    Sgn32	count;
		    Unsgn32	fill_strt_mask;
		    Sgn32	pxl;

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
					% fill_width;
			    fill_strt.x = fill_base_x + fill.x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_left.x - dst_base_x) << 2));
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_right.x - dst_base_x) << 2));
			    fill_top_int =
					(Unsgn32 *)(((Unsgn32)fill_base_y_adr
					    + (fill_base_x >> 3)) & ~3L);
			    fill_lft_adr = 
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_base_x >> 3));
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32)fill_strt_y_adr
					    + (fill_strt.x >> 3));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = dst_right.x - dst_left.x + 1;
#ifdef	i386
			    fill_lft_mask = 0x01 << (fill_base_x & 0x07);
        		    fill_strt_mask = 0x01 << (fill_strt.x & 0x07);
#else	/* i386 */
			    fill_lft_mask = (Unsgn32) 0x80000000
					>> (fill_base_x & 0x07);
        		    fill_strt_mask = (Unsgn32) 0x80000000
					>> (fill_strt.x & 0x07);
#endif	/* i386 */

			    while (--n >= 0)
			      {
				dst_count = count;
				fill_count = fill_width - fill.x;
				dst_lft = (Unsgn32 *) dst_lft_adr;
				fill_int =
				  (Unsgn32 *) ((Unsgn32) fill_strt_adr & ~3L);
				fill_lft_int =
				  (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);
				fill_pxls = *fill_int++;
#ifdef	i386
				fill_mask = fill_strt_mask
				    << (((Unsgn32) fill_strt_adr & 3L) << 3);
				fill_lft_mask = fill_lft_mask
				    << (((Unsgn32) fill_lft_adr & 3L) << 3);
#else	/* i386 */
				fill_mask = fill_strt_mask
				    >> (((Unsgn32) fill_strt_adr & 3L) << 3);
				fill_lft_mask = fill_lft_mask
				    >> (((Unsgn32) fill_lft_adr & 3L) << 3);
#endif	/* i386 */
				while (dst_count > 3)
				  {
				    if (fill_count <= 0)
				      {
					fill_count = fill_width;
					fill_int = fill_lft_int;
					fill_mask = fill_lft_mask;
					fill_pxls = *fill_int++;
				      }
#ifdef	i386
				    if ((fill_mask < 0x10000000)
							&& (fill_count > 3))
				      {
					for (pxl = 3; pxl >= 0; --pxl)
					  {
					    if (fill_pxls & fill_mask)
					      {
						Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
					      }
					    else
					      {	
						Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
					      }
					    dst_lft++;
					    fill_mask <<=1;
					  }
					if (!fill_mask)
					  {
					    fill_mask = 0x01;
					    fill_pxls = *fill_int++;
					  }
					fill_count -= 4;
				      }
				    else
				      {
					if (fill_count > 3)
					  {
					    for (pxl = 3; pxl >= 0; --pxl)
					      {
						if (fill_pxls & fill_mask)
						  {
						    Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
						  }
						else
						  {	
						    Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
						  }
						dst_lft++;
						if (!(fill_mask <<=1))
						  {
						    fill_mask = 0x01;
						    fill_pxls = *fill_int++;
						  }
					      }
					    fill_count -= 4;
					  }
					else
					  {
					    for (pxl = 3; pxl >= 0; --pxl)
					      {
						if (fill_pxls & fill_mask)
						  {
						    Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
						  }
						else
						  {	
						    Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
						  }
						dst_lft++;
						if (--fill_count <= 0)
						  {
						    fill_count = fill_width;
						    fill_int = fill_lft_int;
						    fill_mask = fill_lft_mask;
						    fill_pxls = *fill_int++;
						  }
						else if (!(fill_mask <<=1))
						  {
						    fill_mask = 0x01;
						    fill_pxls = *fill_int++;
						  }
					      }
					  }
				      }
#else	/* i386 */
				    if ((fill_mask > 4) && (fill_count > 3))
				      {
					for (pxl = 3; pxl >= 0; --pxl)
					  {
					    if (fill_pxls & fill_mask)
					      {
						Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
					      }
					    else
					      {	
						Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
					      }
					    dst_lft++;
					    fill_mask >>=1;
					  }
					if (!fill_mask)
					  {
					    fill_mask = (Unsgn32) 0x80000000;
					    fill_pxls = *fill_int++;
					  }
					fill_count -= 4;
				      }
				    else
				      {
					if (fill_count > 3)
					  {
					    for (pxl = 3; pxl >= 0; --pxl)
					      {
						if (fill_pxls & fill_mask)
						  {
						    Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
						  }
						else
						  {	
						    Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
						  }
						dst_lft++;
						if (!(fill_mask >>=1))
						  {
						    fill_mask =
							(Unsgn32) 0x80000000;
						    fill_pxls = *fill_int++;
						  }
					      }
					    fill_count -= 4;
					  }
					else
					  {
					    for (pxl = 3; pxl >= 0; --pxl)
					      {
						if (fill_pxls & fill_mask)
						  {
						    Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
						  }
						else
						  {	
						    Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
						  }
						dst_lft++;
						if (--fill_count <= 0)
						  {
						    fill_count = fill_width;
						    fill_int = fill_lft_int;
						    fill_mask = fill_lft_mask;
						    fill_pxls = *fill_int++;
						  }
						else if (!(fill_mask >>=1))
						  {
						    fill_mask =
							(Unsgn32) 0x80000000;
						    fill_pxls = *fill_int++;
						  }
					      }
					  }
				      }
#endif	/* i386 */
				    dst_count -= 4;
				  }
				while (--dst_count >= 0)
				  {
				    if (fill_count <= 0)
				      {
					fill_count = fill_width;
					fill_int = fill_lft_int;
					fill_mask = fill_lft_mask;
					fill_pxls = *fill_int++;
				      }
				    if (fill_pxls & fill_mask)
				      {
					Set_Pixel(fg_clr,dst_lft,mask,rop);
				      }
				    else
				      {	
					Set_Pixel(bk_clr,dst_lft,mask,rop);
				      }
				    dst_lft++;
#ifdef	i386
				    if (!(fill_mask <<= 1))
				      {
					fill_mask = 0x01;
					fill_pxls = *fill_int++;
				      }
#else	/* i386 */
				    if (!(fill_mask >>= 1))
				      {
					fill_mask = (Unsgn32) 0x80000000;
					fill_pxls = *fill_int++;
				      }
#endif	/* i386 */
				    --fill_count;
				  }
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
			      }  	
			  }
		      }
		  }
	      }
	    else	/* fill raster->ras_depth_index == RAS_DEPTH_8 */
	      {
/*
 * if X11 copy plane
 */
		if (attrs->fill_style == CTX_FILL_OPAQUE_STIPPLED)
		  {
FAST		    Unsgn32	*fill_int;
FAST	    	    Unsgn32	fg_clr = attrs->col;
FAST	    	    Unsgn32	bk_clr = attrs->bcol;
FAST		    Sgn32	fill_count;
FAST		    Sgn32	pxl;
FAST		    Unsgn32	fill_plane_mask =
					fill_raster->RAS_PLANE_ENABLE & 
			       		fill_raster->ras_screen->SCR_MAX_PLANE_MASK;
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
					  + ((dst_left.x - dst_base_x) << 2));
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_right.x - dst_base_x) << 2));
			    fill_lft_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_base_x << 2));
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_strt.x << 2));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = dst_right.x - dst_left.x + 1;

			    while (--n >= 0)
			      {
				dst_count = count;
				fill_count = fill_width - fill.x;
				fill_int = (Unsgn32 *) fill_strt_adr;
				dst_lft = (Unsgn32 *) dst_lft_adr;

				while (dst_count > 3)			
				  {
				    if (fill_count <= 0)		
				      {
					fill_count = fill_width;
					fill_int = (Unsgn32 *) fill_lft_adr;
				      }
				    if (fill_count > 3)			
				      {
					for (pxl = 3; pxl >= 0; --pxl)
					  {
					    if (*fill_int++ & fill_plane_mask)
					      {
						Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
					      }
					    else
					      {
						Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
					      }
					    dst_lft++;
					  }
					fill_count -= 4;
				      }
				    else
				      {
					for (pxl = 3; pxl >= 0; --pxl)
					  {
					    if (*fill_int++ & fill_plane_mask)
					      {
						Set_Pixel(fg_clr,dst_lft,
								    mask,rop);
					      }
					    else
					      {
						Set_Pixel(bk_clr,dst_lft,
								    mask,rop);
					      }
					    dst_lft++;
					    if (--fill_count <= 0)	
					      {
						fill_count = fill_width;
						fill_int =
						    (Unsgn32 *) fill_lft_adr;
					      }
					  }
				      }
				    dst_count -= 4;
				  }
				while (--dst_count >= 0)		
				  {
				    if (fill_count <= 0)		
				      {
					fill_count = fill_width;
					fill_int = (Unsgn32 *) fill_lft_adr;
				      }
				    if (*fill_int++ & fill_plane_mask)
				      {
					Set_Pixel(fg_clr,dst_lft,mask,rop);
				      }
				    else
				      {
					Set_Pixel(bk_clr,dst_lft,mask,rop);
				      }
				    dst_lft++;
				    --fill_count;
				  }
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr = fill_base_y_adr;
				    fill_strt_adr =
					(Unsgn8 *) ((Unsgn32) fill_lft_adr
						+ (fill_strt.x << 2));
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
/*
 * 32 bit to 32 bit texturing
 */
		  {
FAST		    Unsgn32	*fill_int, *dst_rht;
FAST		    Sgn32	fill_count;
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
					   + ((dst_left.x - dst_base_x) << 2));
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					  + ((dst_right.x - dst_base_x) << 2));
			    fill_lft_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_base_x << 2));
			    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_strt_y_adr
					    + (fill_strt.x << 2));
			    cur_fill_y = fill.y;
			    n = y_max - dst_frst_y;
			    count = dst_right.x - dst_left.x + 1;

			    fill_strt_width = fill_width - fill.x;

			    while (--n >= 0)
			      {
				fill_int = (Unsgn32 *) fill_strt_adr;
				dst_lft = (Unsgn32 *) dst_lft_adr;
				dst_rht = (Unsgn32 *) dst_rht_adr;
				fill_count = fill_strt_width;

				while (dst_lft <= dst_rht)
				  {
				    while ((dst_lft <= dst_rht)
						&& (fill_count > 0))
				      {
					Set_Pixel(*fill_int,dst_lft,mask,rop);
					fill_int++;
					dst_lft++;
					--fill_count;
				      }
				    if (fill_count <= 0)
				      {
					fill_count = fill_width;
					fill_int = (Unsgn32 *) fill_lft_adr;
				      }
				  }
				if (++cur_fill_y >= fill_height)
				  {
				    cur_fill_y = 0;
				    fill_lft_adr = fill_base_y_adr;
				    fill_strt_adr =
					(Unsgn8 *)((Unsgn32) fill_lft_adr
						+ (fill_strt.x << 2));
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
