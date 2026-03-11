#ident "@(#)m1CpR.c	23.3 91/07/07 LIBSHAPES_DD_MEM1 SMI"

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
 *
 *	 @@@  @@@@   @   @  @@@@ 
 *	@     @   @  @   @  @   @   
 *	@     @@@@    @ @   @@@@
 *	@     @        @    @  @
 *	 @@@  @        @    @   @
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
#include "di/shape.h"
#include "mem/rop_all.h"

#ifdef NEWSHAPE
#undef floorfr
#define floorfr(x) ((int)(x))
#endif

/****
 *
 * COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
 *
 * Copy the specified source raster onto specified destination raster
 * clipped by the specified shape with an offset relative to the
 * origin of the destination raster.  Source raster may not conform to
 * Shapes raster scanline alignment rules.
 *
 ****/
COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
/*    --needs--				 */
	RASTER		dst_raster;	/* Destination raster */
	FBATTR		*attrs;         /* rendering attributes */ 
      	SHAPE   	shape;		/* Destination clip shape */
        RASTER  	src_raster;	/* Source raster */
      	POINT_2D 	*offset;	/* Offset relative to dest raster */
  {
      	ENTRY		*sptr;
	ENTRY		first_y, last_y;
	/* these are integer points not fracts */
	POINT_BI2D 	src;
	POINT_BI2D 	dst_left, dst_right;
	POINT_BI2D	dst_offset;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		src_base_x = src_raster->ras_base.x;
	Sgn32		src_base_y = src_raster->ras_base.y;
	Unsgn32		size_x, size_y;

        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return;
	sptr = (ENTRY *) shape;

	if (src_raster->ras_depth_index != RAS_DEPTH_1)
	  {
	    Fatal_Internal(SH_MEM_CPS_BAD_DEPTH,
		"\nCOPY_SHAPE: Unsupported raster depth combination.");
	    return;
	  }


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
#endif	/* DEBUG */

	dst_offset.x = floorfr(offset->x);
	dst_offset.y = floorfr(offset->y);


	  {
	    Unsgn32	dst_linebytes = dst_raster->RAS_LINEBYTES;
	    Unsgn32	src_linebytes = src_raster->RAS_LINEBYTES;
	    Unsgn32	rop = attrs->rop;
	    Sgn32	dst_frst_y = -32768;
	    Unsgn8	*dst_y_adr, *src_y_adr;
	    Unsgn8	*dst_lft_adr, *dst_rht_adr, *src_strt_adr;
	    Unsgn32	dst_lft_mask, dst_lft_skew, dst_rht_mask, dst_rht_skew,
			src_strt_skew;
#ifdef	sparc
FAST	    Sgn32	n;
#else	/* sparc */
FAST	    Sgn16	n;
#endif	/* sparc */

    	    assert((dst_linebytes & 3) == 0);

	    sptr = Get_Shape(shape, shape_data);
	    while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
	      {
		last_y = *sptr++;
		src.y = dst_left.y - dst_offset.y;
		if (++dst_frst_y == dst_left.y)
		  {
		    dst_y_adr = (Unsgn8 *)((Unsgn32)dst_y_adr
				    + dst_linebytes);
		    src_y_adr = (Unsgn8 *)((Unsgn32)src_y_adr
				    + src_linebytes);
		  }
		else
		  {
		    dst_frst_y = dst_left.y;
		    dst_y_adr = (Unsgn8 *)((Unsgn32)(dst_raster->RAS_DATA)
			    + (Unsgn32)((Unsgn16)(dst_left.y - dst_base_y)
			    * (Unsgn16) dst_linebytes));
		    src_y_adr = (Unsgn8 *)((Unsgn32)(src_raster->RAS_DATA)
			    + (Unsgn32)((Unsgn16)(src.y - src_base_y)
			    * (Unsgn16) src_linebytes));
		  }
		while ((dst_left.x = *sptr++) != X_EOL)
		  {
		    n = last_y - dst_left.y;
		    dst_right.x = *(sptr++)-1;
		    src.x = dst_left.x - dst_offset.x;
		    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
			+ ((dst_left.x - dst_base_x) >> 3));
		    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
			+ ((dst_right.x  - dst_base_x) >> 3));
		    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
			+ ((src.x - src_base_x) >> 3));
		    dst_lft_skew = ((dst_left.x - dst_base_x) & 0x07);
		    dst_rht_skew = ((dst_right.x - dst_base_x) & 0x07);
		    src_strt_skew = ((src.x - src_base_x) & 0x07);
#ifndef	i386
		    dst_lft_skew = 7 - dst_lft_skew;
		    dst_rht_skew = 7 - dst_rht_skew;
		    src_strt_skew = 7 - src_strt_skew;
#endif	/* i386 */
		    dst_lft_mask = 0x01 << dst_lft_skew;
		    dst_rht_mask = 0x01 << dst_rht_skew;

		      {
FAST			Unsgn32	*dst_lft, *dst_rht, *src_int;
FAST			Unsgn32	src_pxls,dst_pxls,dst_mask;
FAST			Sgn32	src_shft,src_rvrs_shft;
			Unsgn32	lft_mask, rht_mask;
			Unsgn32	recalc_dst_masks = ((dst_linebytes < 4)
			      || (dst_linebytes & 3)) ? 65535 : 1;
			Unsgn32	dst_skew, src_skew;

			while (--n >= 0)
			  {
			    dst_lft = (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
			    dst_rht = (Unsgn32 *)((Unsgn32)dst_rht_adr & ~3L);
			    src_int = (Unsgn32 *)((Unsgn32)src_strt_adr & ~3L);
			    src_pxls = *src_int++;
#ifdef	i386
			    src_skew = (((Unsgn32) src_strt_adr & 3L) << 3)
					    + src_strt_skew;
			    dst_skew = (((Unsgn32) dst_lft_adr & 3L) << 3);
			    dst_mask = (Unsgn32) dst_lft_mask << dst_skew;
			    dst_skew += dst_lft_skew;

			    if (recalc_dst_masks)
			      {
				--recalc_dst_masks;
				lft_mask = -dst_mask;
				rht_mask = (Unsgn32) dst_rht_mask
					<< (((Unsgn32) dst_rht_adr & 3L) << 3);
				rht_mask |= (rht_mask - 1);
			      }		
#else	/* i386 */
			    src_skew = ((3 - ((Unsgn32) src_strt_adr & 3L))
					    << 3) + src_strt_skew;
			    dst_skew = ((3 - ((Unsgn32) dst_lft_adr & 3L))
					    << 3);
			    dst_mask = (Unsgn32) dst_lft_mask << dst_skew;
			    dst_skew += dst_lft_skew;

			    if (recalc_dst_masks)
			      {
				--recalc_dst_masks;
				lft_mask = dst_mask | (dst_mask - 1);
				rht_mask = -((Unsgn32) dst_rht_mask
				 << ((3 - ((Unsgn32) dst_rht_adr & 3L)) << 3));
			      }		
#endif	/* i386 */
			    src_shft = dst_skew - src_skew;
			    if (src_shft != 0)
			      {
#ifdef	i386
				if (src_shft > 0)
				  {
				    dst_pxls = src_pxls << src_shft;
				  }
				else
				  {
				    src_shft += 32;
				    dst_pxls = src_pxls >> (32 - src_shft);
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				  }
#else	/* i386 */
				if (src_shft > 0)
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> (32 - src_shft));
				  }
				else
				  {
				    src_shft += 32;
				    dst_pxls = src_pxls >> (32 - src_shft);
				  }
#endif	/* i386 */
			      }
			    else dst_pxls = src_pxls;
			    src_rvrs_shft = 32 - src_shft;
			    if (dst_lft == dst_rht)
			      {
				Set_Word(dst_pxls,dst_lft,
					(lft_mask & rht_mask),rop);
			      }
			    else
			      {
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				++dst_lft;
				if (!src_shft) src_pxls = *src_int++;
				while (dst_lft < dst_rht)
				  {
				    if (src_shft)
				      {
					while (dst_lft < dst_rht)
					  {
#ifdef	i386
					    dst_pxls = src_pxls
							>> src_rvrs_shft;
					    src_pxls = *src_int++;
					    dst_pxls |= (src_pxls << src_shft);
#else	/* i386 */
					    dst_pxls = src_pxls << src_shft;
					    src_pxls = *src_int++;
					    dst_pxls |= (src_pxls
							>> src_rvrs_shft);
#endif	/* i386 */
					    Set_Word_Fast(dst_pxls,
							dst_lft,rop);
					    ++dst_lft;
					  }
				      }
				    else
				      {
					while (dst_lft < dst_rht)
					  {
					    Set_Word_Fast(src_pxls,
							dst_lft,rop);
					    src_pxls = *src_int++;
					    ++dst_lft;
					  }
				      }
				  }
				if (src_shft)
				  {
#ifdef	i386
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
#else	/* i386 */
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
#endif	/* i386 */
				  }
				else dst_pxls = src_pxls;
				Set_Word(dst_pxls,dst_lft,rht_mask,rop);
			      }
			    src_strt_adr += src_linebytes;
			    dst_lft_adr += dst_linebytes;
			    dst_rht_adr += dst_linebytes;
			  }
		      }
		  }
	      }
	  }
  }

