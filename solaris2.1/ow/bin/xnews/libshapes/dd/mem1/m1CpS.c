#ident "@(#)m1CpS.c	23.7 91/07/07 LIBSHAPES_DD_MEM1 SMI"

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
#include "di/shape.h"
#include "mem/rop_all.h"

#define	TOP_TO_BTM	1
#define	BTM_TO_TOP	0
#define	LFT_TO_RHT	1
#define	RHT_TO_LFT	0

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
 * origin of the destination raster.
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
      	ENTRY		*sptr, *first_sptr, *first_x_sptr, *last_x_sptr;
	Sgn32		tb_draw_dir = TOP_TO_BTM;
	Sgn32		lr_draw_dir = LFT_TO_RHT;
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

	/* if cursor needs removed, do it */
    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

    	CHK_CURSOR_DEV(src_raster, shape->SHAPE_YMIN - dst_offset.y,
				   shape->SHAPE_YMAX - dst_offset.y,
				   shape->SHAPE_XMIN - dst_offset.x,
				   shape->SHAPE_XMAX - dst_offset.x);

	if (src_raster->ras_screen == dst_raster->ras_screen)
	  {
	    src.x = shape->SHAPE_XMIN - dst_offset.x;
	    src.y = shape->SHAPE_YMIN - dst_offset.y;
	    size_x = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
	    size_y = shape->SHAPE_YMAX - shape->SHAPE_YMIN;
	    if  ((shape->SHAPE_YMIN > src.y
		? (src.y + size_y >= shape->SHAPE_YMIN)
		: (shape->SHAPE_YMIN + size_y >= src.y))
		&& (shape->SHAPE_XMIN > src.x 
		? (src.x + size_x >= shape->SHAPE_XMIN)
		: (shape->SHAPE_XMIN + size_x >= src.x)))
	      {
		if (shape->SHAPE_YMIN > src.y) tb_draw_dir = BTM_TO_TOP;
		if (shape->SHAPE_XMIN > src.x) lr_draw_dir = RHT_TO_LFT;
	      }
	  }


	  {
	    Unsgn32	dst_linebytes = dst_raster->RAS_LINEBYTES;
	    Unsgn32	src_linebytes = src_raster->RAS_LINEBYTES;
	    Unsgn32	rop = attrs->rop;
	    Sgn32	dst_frst_y = -32768;
	    Sgn32	dlb, slb;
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
    	    assert((src_linebytes & 3) == 0);

	    first_sptr = sptr = Get_Shape(shape, shape_data);
	    if (tb_draw_dir)
	      {
		dlb = dst_linebytes;
		slb = src_linebytes;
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
		    first_x_sptr = sptr;
		    if (lr_draw_dir)
		      {
nxtrct_TBLR:		while ((dst_left.x = *sptr++) != X_EOL)
			  {
			    n = last_y - dst_left.y;
			    dst_right.x = *(sptr++)-1;
			    src.x = dst_left.x - dst_offset.x;
			    goto copy_rect;
			  }
		      }
		    else		/* lr_draw_dir == RHT_TO_LFT */
		      {	/* find right most X span for this Y span */
			while (*(++sptr) != X_EOL);
			last_x_sptr = sptr;
nxtrct_TBRL:		while (sptr > first_x_sptr)/* til strt of X list */
			  {
			    n = last_y - dst_left.y;
			    dst_right.x = *(--sptr)-1;
			    dst_left.x = *(--sptr);
			    src.x = dst_right.x - dst_offset.x;
			    goto copy_rect;
			  }
			sptr = ++last_x_sptr;	/* skip X_EOL */
		      }
		  }
	      }
	    else		/* tb_draw_dir == BTM_TO_TOP */
	      {
		dlb = -dst_linebytes;
		slb = -src_linebytes;
		while (*(++sptr) != Y_EOL);/* traverse entire clip shape */
		while (sptr > first_sptr) /* while > beginning of Y list */
		  {
		    last_x_sptr = --sptr;/* point to X_EOL of this Y span*/
		    while ((--sptr >= first_sptr) && (*sptr != X_EOL));
		    first_y = *(++sptr);
		    --first_y;
		    dst_left.y = *(++sptr);
		    dst_right.y = dst_left.y = dst_left.y - 1;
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
		    first_x_sptr = ++sptr;
		    if (lr_draw_dir)
		      {
nxtrct_BTLR:		while (*sptr != X_EOL) /* until end of X list */
			  {
			    n = dst_left.y - first_y;
			    dst_left.x = *(sptr++);
			    dst_right.x = *(sptr++)-1;
			    src.x = dst_left.x - dst_offset.x;
			    goto copy_rect;
			  }
			sptr = first_x_sptr - 3; 	/* previous X_EOL */
		      }
		    else		/* lr_draw_dir == RHT_TO_LFT */
		      {
			sptr = last_x_sptr;
nxtrct_BTRL:		while (sptr > first_x_sptr) /* while > X list strt*/
			  {
			    n = dst_left.y - first_y;
			    dst_right.x = *(--sptr)-1;
			    dst_left.x = *(--sptr);
			    src.x = dst_right.x - dst_offset.x;
			    goto copy_rect;
			  }
			sptr = first_x_sptr - 2;	/* previous X_EOL */
		      }
		  }
	      }
	    return;

copy_rect:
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
FAST		Unsgn32	*dst_lft = (Unsgn32 *) ((Unsgn32) dst_lft_adr & ~3L);
FAST		Unsgn32	*dst_rht = (Unsgn32 *) ((Unsgn32) dst_rht_adr & ~3L);
FAST		Unsgn32	*src_int = (Unsgn32 *) ((Unsgn32) src_strt_adr & ~3L);
FAST		Unsgn32	*src_save = src_int;
FAST		Unsgn32	*dst_save;
FAST		Unsgn32	src_pxls, dst_pxls;
FAST		Sgn32	src_shft, src_rvrs_shft;
FAST		Unsgn32	lft_mask, rht_mask;
#ifdef	sparc
FAST	    	Sgn32	dst_count;
		Sgn32	count = dst_rht - dst_lft;
#else	/* sparc */
FAST	    	Sgn16	dst_count;
		Sgn16	count = dst_rht - dst_lft;
#endif	/* sparc */
		Unsgn32	dst_mask, dst_skew, src_skew;
		Sgn32	preload = 0;

		if (lr_draw_dir)	/* if copying left to right */
		  {
		    dst_save = dst_lft;
#ifdef	i386
		    src_skew = (((Unsgn32) src_strt_adr & 3) << 3)
				+ src_strt_skew;
		    dst_skew = (((Unsgn32) dst_lft_adr & 3) << 3);
		    dst_mask = (Unsgn32) dst_lft_mask << dst_skew;
		    dst_skew += dst_lft_skew;
		    lft_mask = -dst_mask;
		    rht_mask = (Unsgn32) dst_rht_mask
				    << (((Unsgn32) dst_rht_adr & 3) << 3);
		    rht_mask |= (rht_mask - 1);
#else	/* i386 */
		    src_skew = ((3 - ((Unsgn32) src_strt_adr & 3)) << 3)
				+ src_strt_skew;
		    dst_skew = ((3 - ((Unsgn32) dst_lft_adr & 3)) << 3);
		    dst_mask = (Unsgn32) dst_lft_mask << dst_skew;
		    dst_skew += dst_lft_skew;
		    lft_mask = dst_mask | (dst_mask - 1);
		    rht_mask = -((Unsgn32) dst_rht_mask
				<< ((3 - ((Unsgn32) dst_rht_adr & 3)) << 3));
#endif	/* i386 */
		    src_shft = dst_skew - src_skew;

		    if (!src_shft)
		      {
			if (!count)				
			  {
			    lft_mask &= rht_mask;
			    while (--n >= 0)
			      {
				dst_pxls = *src_int;
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				dst_lft = (Unsgn32 *) ((Unsgn32)dst_lft + dlb);
				src_int = (Unsgn32 *) ((Unsgn32)src_int + slb);
			      }
			  }
			else
			  {		
			    while (--n >= 0)
			      {
				dst_pxls = *src_int++;
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				dst_lft++;
#ifdef	ROP_DRAW
				dst_count = count - 1;
				while (dst_count >= 4)
				  {
				    *dst_lft++ = *src_int++;
				    *dst_lft++ = *src_int++;
				    *dst_lft++ = *src_int++;
				    *dst_lft++ = *src_int++;
				    dst_count -= 4;
				  }
				switch (dst_count)
				  {
				    case 3:
				    *dst_lft++ = *src_int++;
				    case 2:
				    *dst_lft++ = *src_int++;
				    case 1:
				    *dst_lft++ = *src_int++;
				  }
#else	/* ROP_DRAW */
				dst_count = count;
				while (--dst_count > 0)			
				  {
				    dst_pxls = *src_int++;
				    Set_Word_Fast(dst_pxls,dst_lft,rop);
				    dst_lft++;
				  }					
#endif	/* ROP_DRAW */
				dst_pxls = *src_int;
				Set_Word(dst_pxls,dst_lft,rht_mask,rop);
				dst_lft = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save = 
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      }
			  }
		      }
		    else	/* if src_shft */
		      {
			if (src_shft < 0)
			  {
			    src_shft += 32;
			    preload = ~0;
			  }
			src_rvrs_shft = 32 - src_shft;
			if (!count)				
			  {
			    lft_mask &= rht_mask;
			    if (--n > 0)
			      {
#ifdef	i386
				src_pxls = *src_int++;
				if (preload)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				else dst_pxls = src_pxls << src_shft;
#else	/* i386 */
				src_pxls = *src_int++;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				 	if ((~(~0 << src_shft)) & lft_mask)
					{
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    }
				    else {
				    dst_pxls = src_pxls << src_shft;
				    }
				  }
#endif	/* i386 */
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				dst_lft = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save =
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      }
			    while (--n > 0)
			      {
#ifdef	i386
				src_pxls = *src_int++;
				if (preload)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				else dst_pxls = src_pxls << src_shft;
#else	/* i386 */
				src_pxls = *src_int++;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
#endif	/* i386 */
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				dst_lft = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save =
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      }
			      { /* n == 0 */
				/*
				 * don't ask for memory thats not there if you
				 * dont need it;
				 */
				src_pxls = *src_int++;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				 	if ((~(~0 << src_shft)) & lft_mask)
					{
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    }
				    else {
				    dst_pxls = src_pxls << src_shft;
				    }
				  }
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				dst_lft = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save =
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      } /* n == 0 */
			  }
			else
			  {		
			    while (--n >= 0)
			      {
#ifdef	i386
				src_pxls = *src_int++;
				if (preload)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				else dst_pxls = src_pxls << src_shft;
#else	/* i386 */
				src_pxls = *src_int++;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
#endif	/* i386 */
				Set_Word(dst_pxls,dst_lft,lft_mask,rop);
				dst_lft++;
#ifdef	i386

#ifdef	ROP_DRAW
				dst_count = count - 1;
				while (dst_count >= 4)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				    dst_count -= 4;
				  }
				switch (dst_count)
				  {
				    case 3:
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				    case 2:
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				    case 1:
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_lft++ = dst_pxls;
				  }
#else	/* ROP_DRAW */
				dst_count = count;
				while (--dst_count > 0)			
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				    Set_Word_Fast(dst_pxls,dst_lft,rop);
				    dst_lft++;
				  }					
#endif	/* ROP_DRAW */
				dst_pxls = src_pxls >> src_rvrs_shft;
				if ((0x01 << src_shft) & rht_mask)
				  {
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				src_int = src_save =
					(Unsgn32 *) ((Unsgn32)src_save + slb);
#else	/* i386 */

#ifdef	ROP_DRAW
				dst_count = count - 1;
				while (dst_count >= 4)
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				    dst_count -= 4;
				  }
				switch (dst_count)
				  {
				    case 3:
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				    case 2:
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				    case 1:
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_lft++ = dst_pxls;
				  }
#else	/* ROP_DRAW */
				dst_count = count;
				while (--dst_count > 0)			
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    Set_Word_Fast(dst_pxls,dst_lft,rop);
				    dst_lft++;
				  }					
#endif	/* ROP_DRAW */
				dst_pxls = src_pxls << src_shft;
				if (((Unsgn32)0x80000000 >> src_rvrs_shft)
					& rht_mask)
				  {
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
				src_int = src_save =
					(Unsgn32 *) ((Unsgn32)src_save + slb);
#endif	/* i386 */
				Set_Word(dst_pxls,dst_lft,rht_mask,rop);
				dst_lft = dst_save =
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
			      }
			  }
		      }
		  }
		else			/* if copying right to left */
		  {
		    dst_save = dst_rht;
#ifdef	i386
		    src_skew = (((Unsgn32) src_strt_adr & 3) << 3)
				+ src_strt_skew;
		    dst_skew = (((Unsgn32) dst_rht_adr & 3) << 3)
				+ dst_rht_skew;
		    dst_mask = dst_lft_mask
				<< (((Unsgn32) dst_lft_adr & 3) << 3);
		    lft_mask = -dst_mask;
		    rht_mask = (Unsgn32) dst_rht_mask
				<< (((Unsgn32) dst_rht_adr & 3) << 3);
		    rht_mask |= (rht_mask - 1);
#else	/* i386 */
		    src_skew = ((3 - ((Unsgn32) src_strt_adr & 3)) << 3)
				+ src_strt_skew;
		    dst_skew = ((3 - ((Unsgn32) dst_rht_adr & 3)) << 3)
				+ dst_rht_skew;
		    dst_mask = dst_lft_mask
				<< ((3 - ((Unsgn32) dst_lft_adr & 3)) << 3);
		    lft_mask = dst_mask | (dst_mask - 1);
		    rht_mask = -((Unsgn32) dst_rht_mask
				<< ((3 - ((Unsgn32) dst_rht_adr & 3)) << 3));
#endif	/* i386 */
		    src_shft = dst_skew - src_skew;

		    if (!src_shft)
		      {
			if (!count)				
			  {
			    lft_mask &= rht_mask;
			    while (--n >= 0)
			      {
				dst_pxls = *src_int;
				Set_Word(dst_pxls,dst_rht,lft_mask,rop);
				dst_rht = (Unsgn32 *)((Unsgn32)dst_rht + dlb);
				src_int = (Unsgn32 *)((Unsgn32)src_int + slb);
			      }
			  }
			else
			  {		
			    while (--n >= 0)
			      {
				dst_pxls = *src_int--;
				Set_Word(dst_pxls,dst_rht,rht_mask,rop);
				--dst_rht;
#ifdef	ROP_DRAW
				dst_count = count - 1;
				while (dst_count >= 4)
				  {
				    *dst_rht-- = *src_int--;
				    *dst_rht-- = *src_int--;
				    *dst_rht-- = *src_int--;
				    *dst_rht-- = *src_int--;
				    dst_count -= 4;
				  }
				switch (dst_count)
				  {
				    case 3:
				    *dst_rht-- = *src_int--;
				    case 2:
				    *dst_rht-- = *src_int--;
				    case 1:
				    *dst_rht-- = *src_int--;
				  }
#else	/* ROP_DRAW */
				dst_count = count;
				while (--dst_count > 0)			
				  {
				    dst_pxls = *src_int--;
				    Set_Word_Fast(dst_pxls,dst_rht,rop);
				    --dst_rht;
				  }					
#endif	/* ROP_DRAW */
				dst_pxls = *src_int;
				Set_Word(dst_pxls,dst_rht,lft_mask,rop);
				dst_rht = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save = 
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      }
			  }
		      }
		    else	/* if src_shft */
		      {
			if (src_shft < 0)
			  {
			    src_shft += 32;
			    preload = ~0;
			  }
			src_rvrs_shft = 32 - src_shft;

			if (!count)				
			  {
			    lft_mask &= rht_mask;
			    if (--n > 0)
			      {
#ifdef	i386
				src_pxls = *src_int--;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
#else	/* i386 */
				src_pxls = *src_int--;
				if (preload)
					if ((~(((unsigned int) ~0) >> src_rvrs_shft)) & lft_mask) {
					    dst_pxls = src_pxls >> src_rvrs_shft;
					    src_pxls = *src_int;
					    dst_pxls |= (src_pxls << src_shft);
					} else {
					    dst_pxls = src_pxls >> src_rvrs_shft;
					}
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				  }
#endif	/* i386 */
				Set_Word(dst_pxls,dst_rht,lft_mask,rop);
				dst_rht = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save = 
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      }
			    while (--n > 0)
			      {
#ifdef	i386
				src_pxls = *src_int--;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
#else	/* i386 */
				src_pxls = *src_int--;
				if (preload)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				  }
#endif	/* i386 */
				Set_Word(dst_pxls,dst_rht,lft_mask,rop);
				dst_rht = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save = 
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      }
			    /*
			     * fence post case so as not to read before the
			     * beginning of the fb
			     */
			      {	/* fence post */
				src_pxls = *src_int--;
				if (preload)
				  {
					if ((~(((unsigned int) ~0) >> src_rvrs_shft)) & lft_mask) {
					    dst_pxls = src_pxls >> src_rvrs_shft;
					    src_pxls = *src_int;
					    dst_pxls |= (src_pxls << src_shft);
					} else {
					    dst_pxls = src_pxls >> src_rvrs_shft;
					}
				  }
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				  }
				Set_Word(dst_pxls,dst_rht,lft_mask,rop);
				dst_rht = dst_save = 
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
				src_int = src_save = 
					(Unsgn32 *) ((Unsgn32)src_save + slb);
			      } /* fence post */
			  }
			else
			  {		
			    while (--n >= 0)
			      {
#ifdef	i386
				src_pxls = *src_int--;
				if (preload)
				    dst_pxls = src_pxls >> src_rvrs_shft;
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
#else	/* i386 */
				src_pxls = *src_int--;
				if (preload)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				else
				  {
				    dst_pxls = src_pxls << src_shft;
				  }
#endif	/* i386 */
				Set_Word(dst_pxls,dst_rht,rht_mask,rop);
				--dst_rht;
#ifdef	i386

#ifdef	ROP_DRAW
				dst_count = count - 1;
				while (dst_count >= 4)
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				    dst_count -= 4;
				  }
				switch (dst_count)
				  {
				    case 3:
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				    case 2:
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				    case 1:
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    *dst_rht-- = dst_pxls;
				  }
#else	/* ROP_DRAW */
				dst_count = count;
				while (--dst_count > 0)			
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				    Set_Word_Fast(dst_pxls,dst_rht,rop);
				    --dst_rht;
				  }					
#endif	/* ROP_DRAW */
				dst_pxls = src_pxls << src_shft;
				if (dst_mask < (0x01 << src_shft))
				  {
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls >> src_rvrs_shft);
				  }
				src_int = src_save = 
					(Unsgn32 *) ((Unsgn32)src_save + slb);
#else	/* i386 */

#ifdef	ROP_DRAW
				dst_count = count - 1;
				while (dst_count >= 4)
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				    dst_count -= 4;
				  }
				switch (dst_count)
				  {
				    case 3:
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				    case 2:
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				    case 1:
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    *dst_rht-- = dst_pxls;
				  }
#else	/* ROP_DRAW */
				dst_count = count;
				while (--dst_count > 0)			
				  {
				    dst_pxls = src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int--;
				    dst_pxls |= (src_pxls << src_shft);
				    Set_Word_Fast(dst_pxls,dst_rht,rop);
				    --dst_rht;
				  }					
#endif	/* ROP_DRAW */
				dst_pxls = src_pxls >> src_rvrs_shft;
				if (dst_mask >
				    ((Unsgn32)0x80000000 >> src_rvrs_shft))
				  {
				    src_pxls = *src_int;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				src_int = src_save =
					(Unsgn32 *) ((Unsgn32)src_save + slb);
#endif	/* i386 */
				Set_Word(dst_pxls,dst_rht,lft_mask,rop);
				dst_rht = dst_save =
					(Unsgn32 *) ((Unsgn32)dst_save + dlb);
			      }
			  }
		      }
		  }
	      }	
	    if (tb_draw_dir)
	      {
		if (lr_draw_dir) goto nxtrct_TBLR;
		else goto nxtrct_TBRL;
	      }
	    else
	      {
		if (lr_draw_dir) goto nxtrct_BTLR;
		else goto nxtrct_BTRL;
	      }
	  }
  }

