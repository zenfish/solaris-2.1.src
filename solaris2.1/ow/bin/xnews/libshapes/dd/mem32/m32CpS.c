#ident "@(#)m32CpS.c	23.6 91/07/08 LIBSHAPES_DD_MEM32 SMI"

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
#undef lfloorfr
#define lfloorfr(x) ((int)(x))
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

	if (!attrs->plane_enable) return;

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

	dst_offset.x = lfloorfr(offset->x);
	dst_offset.y = lfloorfr(offset->y);

	/* if cursor needs removed, do it */
    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

    	CHK_CURSOR_DEV(src_raster, shape->SHAPE_YMIN - dst_offset.y,
				   shape->SHAPE_YMAX - dst_offset.y,
				   shape->SHAPE_XMIN - dst_offset.x,
				   shape->SHAPE_XMAX - dst_offset.x);

	  {
	    Unsgn32	dst_linebytes = dst_raster->RAS_LINEBYTES;
	    Unsgn32	src_linebytes = src_raster->RAS_LINEBYTES;
	    Sgn32	dst_frst_y = -32768;
FAST	    Sgn32	dlb, slb;
	    Unsgn8	*dst_y_adr, *src_y_adr;
	    Unsgn8	*dst_lft_adr, *dst_rht_adr, *src_strt_adr;
	    Unsgn32	rop = attrs->rop;
#ifdef	sparc
FAST	    Sgn32	n;
#else	/* sparc */
FAST	    Sgn16	n;
#endif	/* sparc */

#ifdef	BIT_PLANE
FAST	    Unsgn32	mask = attrs->plane_enable &
			       dst_raster->ras_screen->SCR_MAX_PLANE_MASK;
#endif	/* BIT_PLANE */

	    if (src_raster->ras_depth_index == RAS_DEPTH_1)
	      {
FAST	    	Unsgn32	col = attrs->col;
FAST		Unsgn32 bcol = attrs->bcol;
FAST		Sgn32	dst_count;
FAST		Unsgn32	src_pxls,src_mask;
FAST		Unsgn32	*dst_int,*src_int;
		Sgn32	pxl;
		Unsgn32	dst_width, src_strt_mask;

		sptr = Get_Shape(shape, shape_data);

		while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		 {
	   	    src.y = dst_left.y - dst_offset.y;
	   	    last_y = *sptr++;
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
	      		dst_right.x = *(sptr++)-1;
              		src.x = dst_left.x - dst_offset.x;
			dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					+ ((dst_left.x - dst_base_x) << 2));
			src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
					+ ((src.x - src_base_x) >> 3));
#ifdef	i386
			src_strt_mask = 0x01 << ((src.x - src_base_x) & 0x07);
#else	/* i386 */
			src_strt_mask = (Unsgn32)0x80000000
					>> ((src.x - src_base_x) & 0x07);
#endif	/* i386 */
			dst_width = dst_right.x - dst_left.x + 1;
			n = last_y - dst_frst_y;

			while (--n >= 0)
			  {
			    dst_count = dst_width;
			    dst_int = (Unsgn32 *) dst_lft_adr;
			    src_int = (Unsgn32 *)((Unsgn32)src_strt_adr & ~3L);
			    src_pxls = *src_int++;
#ifdef	i386
			    src_mask = src_strt_mask
				      << (((Unsgn32) src_strt_adr & 3L) << 3);
#else	/* i386 */
			    src_mask = src_strt_mask
				      >> (((Unsgn32) src_strt_adr & 3L) << 3);
#endif	/* i386 */
			    while (dst_count > 3)
			      {
#ifdef	i386
				if (src_mask < 0x10000000)
				  {
				    for (pxl = 3; pxl >= 0; --pxl)
				      {
					if (src_pxls & src_mask)
					  {
					    Set_Pixel(col,dst_int,mask,rop);
					  }
					else
					  {
					    Set_Pixel(bcol,dst_int,mask,rop);
					  }
					dst_int++;
					src_mask <<= 1;
				      }
				    if (!src_mask)
				      {
					src_mask = 0x01;
					src_pxls = *src_int++;
				      }
				  }
				else
				  {
				    for (pxl = 3; pxl >= 0; --pxl)
				      {
					if (src_pxls & src_mask)
					  {
					    Set_Pixel(col,dst_int,mask,rop);
					  }
					else
					  {
					    Set_Pixel(bcol,dst_int,mask,rop);
					  }
					dst_int++;
					if (!(src_mask <<= 1))
					  {
					    src_mask = 0x01;
					    src_pxls = *src_int++;
					  }
				      }
				  }
#else	/* i386 */
				if (src_mask > 4)
				  {
				    for (pxl = 3; pxl >= 0; --pxl)
				      {
					if (src_pxls & src_mask)
					  {
					    Set_Pixel(col,dst_int,mask,rop);
					  }
					else
					  {
					    Set_Pixel(bcol,dst_int,mask,rop);
					  }
					dst_int++;
					src_mask >>= 1;
				      }
				    if (!src_mask)
				      {
					src_mask = (Unsgn32) 0x80000000;
					src_pxls = *src_int++;
				      }
				  }
				else
				  {
				    for (pxl = 3; pxl >= 0; --pxl)
				      {
					if (src_pxls & src_mask)
					  {
					    Set_Pixel(col,dst_int,mask,rop);
					  }
					else
					  {
					    Set_Pixel(bcol,dst_int,mask,rop);
					  }
					dst_int++;
					if (!(src_mask >>= 1))
					  {
					    src_mask = (Unsgn32) 0x80000000;
					    src_pxls = *src_int++;
					  }
				      }
				  }
#endif	/* i386 */
				dst_count -= 4;
			      }
			    while (dst_count-- > 0)
			      {
				if (src_pxls & src_mask)
				  {
				    Set_Pixel(col,dst_int,mask,rop);
				  }
				else
				  {
				    Set_Pixel(bcol,dst_int,mask,rop);
				  }
				dst_int++;
#ifdef	i386
				if (!(src_mask <<= 1))
				  {
				    src_mask = 0x01;
				    src_pxls = *src_int++;
				  }
#else	/* i386 */
				if (!(src_mask >>= 1))
				  {
				    src_mask = (Unsgn32) 0x80000000;
				    src_pxls = *src_int++;
				  }
#endif	/* i386 */
			      }
			    src_strt_adr += src_linebytes;
			    dst_lft_adr += dst_linebytes;
			  }  	
		      }
		  }
		return;
	      }


	    if (src_raster->ras_depth_index != RAS_DEPTH_32)
	      {
	        Fatal_Internal(SH_MEM_CPS_BAD_DEPTH,
		    "\nCOPY_SHAPE: Unsupported raster depth combination.");
	        return;
	      }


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
	    dst_lft_adr = (Unsgn8 *) ((Unsgn32) dst_y_adr
				+ ((dst_left.x - dst_base_x) << 2));
	    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_right.x - dst_base_x) << 2));
	    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ ((src.x - src_base_x) << 2));
	      {
FAST		Unsgn32	*src_int,*dst_lft_int,*dst_rht_int;

		if (lr_draw_dir)	/* if copying left to right */
		  {
		    while (--n >= 0)
		      {
			src_int = (Unsgn32 *) src_strt_adr;
			dst_lft_int = (Unsgn32 *) dst_lft_adr;
			dst_rht_int = (Unsgn32 *) dst_rht_adr;

			while (dst_lft_int <= dst_rht_int)
			  {						
			    Set_Pixel(*src_int,dst_lft_int,mask,rop);
			    src_int++;
			    dst_lft_int++;
			  }						
			src_strt_adr += slb;
			dst_lft_adr += dlb;
			dst_rht_adr += dlb;
		      }
		  }
		else			/* if copying right to left */
		  {
		    while (--n >= 0)
		      {
			src_int = (Unsgn32 *) src_strt_adr;
			dst_lft_int = (Unsgn32 *) dst_lft_adr;
			dst_rht_int = (Unsgn32 *) dst_rht_adr;

			while (dst_rht_int >= dst_lft_int)
			  {						
			    Set_Pixel(*src_int,dst_rht_int,mask,rop);
			    --src_int;
			    --dst_rht_int;
			  }						
			src_strt_adr += slb;
			dst_lft_adr += dlb;
			dst_rht_adr += dlb;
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
