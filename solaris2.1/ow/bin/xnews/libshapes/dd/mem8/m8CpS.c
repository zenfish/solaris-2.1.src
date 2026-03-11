#ident "@(#)m8CpS.c	23.6 91/07/08 LIBSHAPES_DD_MEM8 SMI"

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
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "mem/rop_all.h"


#define	TOP_TO_BTM	1
#define	BTM_TO_TOP	0
#define	LFT_TO_RHT	1
#define	RHT_TO_LFT	0

#define	Copy_Byte_Fwrd							\
Set_Pixel(*src_adr,dst_adr,(Unsgn8)plane_mask,rop);			\
src_adr++;								\
dst_adr++

#define	Copy_Bytes_Fwrd_1						\
src_pxls = temp_src_pxls << 8;						\
src_adr = (Unsgn8 *)((Unsgn32)src_adr + 4);				\
temp_src_pxls = *(Unsgn32 *)src_adr;					\
src_pxls |= temp_src_pxls >> 24;					\
Set_Pixel(src_pxls,((Unsgn32 *)dst_adr),plane_mask,rop);		\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr + 4)

#define	Copy_Bytes_Fwrd_3						\
src_pxls = temp_src_pxls << 24;						\
src_adr = (Unsgn8 *)((Unsgn32)src_adr + 4);				\
temp_src_pxls = *(Unsgn32 *)src_adr;					\
src_pxls |= temp_src_pxls >> 8;						\
Set_Pixel(src_pxls,((Unsgn32 *)dst_adr),plane_mask,rop);		\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr + 4)

#define	Copy_Shorts_Fwrd						\
src_pxls = temp_src_pxls << 16;						\
src_adr = (Unsgn8 *)((Unsgn32)src_adr + 4);				\
temp_src_pxls = *(Unsgn32 *)src_adr;					\
src_pxls |= temp_src_pxls >> 16;					\
Set_Pixel(src_pxls,((Unsgn32 *)dst_adr),plane_mask,rop);		\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr + 4)

#define	Copy_Long_Fwrd							\
Set_Pixel((*(Unsgn32 *)src_adr),((Unsgn32 *)dst_adr),plane_mask,rop); 	\
src_adr = (Unsgn8 *)((Unsgn32)src_adr + 4);				\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr + 4)

#define	Copy_Byte_Bkwd							\
Set_Pixel(*src_adr,dst_adr,(Unsgn8)plane_mask,rop);			\
--src_adr;								\
--dst_adr

#define	Copy_Bytes_Bkwd_1						\
src_pxls = temp_src_pxls >> 8;						\
src_adr = (Unsgn8 *)((Unsgn32)src_adr - 4);				\
temp_src_pxls = *(Unsgn32 *)src_adr;					\
src_pxls |= temp_src_pxls << 24;					\
Set_Pixel(src_pxls,((Unsgn32 *)dst_adr),plane_mask,rop);		\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr - 4)

#define	Copy_Bytes_Bkwd_3						\
src_pxls = temp_src_pxls >> 24;						\
src_adr = (Unsgn8 *)((Unsgn32)src_adr - 4);				\
temp_src_pxls = *(Unsgn32 *)src_adr;					\
src_pxls |= temp_src_pxls << 8;						\
Set_Pixel(src_pxls,((Unsgn32 *)dst_adr),plane_mask,rop);		\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr - 4)

#define	Copy_Shorts_Bkwd						\
src_pxls = temp_src_pxls >> 16;						\
src_adr = (Unsgn8 *)((Unsgn32)src_adr - 4);				\
temp_src_pxls = *(Unsgn32 *)src_adr;					\
src_pxls |= temp_src_pxls << 16;					\
Set_Pixel(src_pxls,((Unsgn32 *)dst_adr),plane_mask,rop);		\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr - 4)

#define	Copy_Long_Bkwd							\
Set_Pixel((*(Unsgn32 *)src_adr),((Unsgn32 *)dst_adr),plane_mask,rop); 	\
src_adr = (Unsgn8 *)((Unsgn32)src_adr - 4);				\
dst_adr = (Unsgn8 *)((Unsgn32)dst_adr - 4)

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

	if (!attrs->plane_enable) return;

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < dst_base_y)
	    || (shape->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y+dst_raster->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < dst_base_x)
	    || (shape->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x+dst_raster->RAS_DIM.x)))
	  {
	    Fatal_Internal(SH_MEM_CPS_BAD_SHAPE,
			"\nCOPY_SHAPE: Shape exceeds raster boundaries.");
            return;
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
FAST	    Unsgn32	plane_mask = attrs->plane_enable &
			             dst_raster->ras_screen->SCR_MAX_PLANE_MASK;
	    
	    plane_mask |= plane_mask << 8;
	    plane_mask |= plane_mask << 16;
#else	/* BIT_PLANE */
	    Unsgn32	plane_mask = ~0;
#endif	/* BIT_PLANE */

    	    assert((dst_linebytes & 3) == 0);
    	    assert((src_linebytes & 3) == 0);

	    if (src_raster->ras_depth_index == RAS_DEPTH_1)
	      {
extern		Unsgn32	sh_pxl_masks[];
		Unsgn32	pxl_colors[16];
FAST		Unsgn32	*dst_lft, *src_int;
FAST		Unsgn32	*color_tbl = pxl_colors;
FAST		Unsgn32	dst_mask;
FAST		Sgn32	pxl_shft;
FAST		Unsgn32	pxls;
FAST		Unsgn32	src_pxls, dst_pxls;
		Sgn32	src_shft, src_rvrs_shft;
		Unsgn32	src_skew, dst_skew, dst_lft_skew, src_strt_skew;
		Unsgn32	lft_mask;
		Unsgn32	rht_mask;
		Unsgn32	first;
	    	Unsgn32	col = attrs->col;
		Unsgn32 bcol = attrs->bcol;
		Sgn32	count;
#ifdef	sparc
FAST		Sgn32	dst_count;
#else	/* sparc */
FAST		Sgn16	dst_count;
#endif	/* sparc */
		static Unsgn32 masks[]={ /* Mask used for pixel access */
		    0xFF000000,
		    0xFFFF0000,
		    0xFFFFFF00,
		    0xFFFFFFFF,
		    0x00FFFFFF,
		    0x0000FFFF,
		    0x000000FF
		};

	    	col |= col << 8;
	    	col |= col << 16;
	    	bcol |= bcol << 8;
	    	bcol |= bcol << 16;

		for (dst_count = 15; dst_count >= 0; dst_count--)
		    pxl_colors[dst_count] = ((col & sh_pxl_masks[dst_count])
				| (bcol & sh_pxl_masks[15-dst_count]));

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
					+ dst_left.x - dst_base_x);
			dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					+ dst_right.x - dst_base_x);
			src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
					+ ((src.x - src_base_x) >> 3));
			src_strt_skew = ((src.x - src_base_x) & 0x07);
			n = last_y - dst_frst_y;
			dst_lft = (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
			src_int = (Unsgn32 *)((Unsgn32)src_strt_adr & ~3L);
			count = ((Unsgn32 *)
			    ((Unsgn32) dst_rht_adr & ~3L)) - dst_lft;
#ifdef	i386
			src_skew = (((Unsgn32) src_strt_adr & 3L) << 3)
				    + src_strt_skew;
			dst_skew = dst_lft_skew =
				    ((Unsgn32) dst_lft_adr & 0x1F);
			dst_count = (Unsgn32)dst_lft_adr & 3L;
			if (dst_count == 1) lft_mask = 0xFFFFFF00;
			else if (dst_count == 2) lft_mask = 0xFFFF0000;
			else if (dst_count == 3) lft_mask = 0xFF000000;
			dst_count = (Unsgn32)dst_rht_adr & 3L;
			if (dst_count == 0) rht_mask = 0x000000FF;
			else if (dst_count == 1) rht_mask = 0x0000FFFF;
			else if (dst_count == 2) rht_mask = 0x00FFFFFF;
#else	/* i386 */
	    		src_strt_skew = 7 - src_strt_skew;
			src_skew =
			    ((3 - ((Unsgn32) src_strt_adr & 3L)) << 3)
				    + src_strt_skew;
			dst_skew = dst_lft_skew =
			    31 - ((Unsgn32) dst_lft_adr & 0x1F);
			dst_count = (Unsgn32)dst_lft_adr & 3L;
			lft_mask = masks[dst_count+3];

			dst_count = (Unsgn32)dst_rht_adr & 3L;
			rht_mask = masks[dst_count];
#endif	/* i386 */

			while (--n >= 0)
			 {
			    dst_lft = (Unsgn32 *)((Unsgn32)dst_lft_adr & ~3L);
			    src_int = (Unsgn32 *)((Unsgn32)src_strt_adr & ~3L);
			    src_pxls = *src_int++;
			    first = ~0;
			    dst_mask = plane_mask & lft_mask;
			    if (!(dst_count = count)) dst_mask &= rht_mask;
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
#ifdef	ROP_DRAW

#ifdef	i386
			    pxl_shft = dst_lft_skew & 0xFC;
			    dst_count--;
			    pxls = *(color_tbl
					+ ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
			    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
			    Set_Masked_Pixel(pxls, dst_lft, dst_mask, rop);
#endif	/* BIT_PLANE */
			    pxl_shft += 4;
			    dst_lft++;
			    dst_mask = plane_mask;

			    if (dst_count >= 8)
			      {
				switch(pxl_shft)
				  {
				    case 0:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					  ((dst_pxls) & 15)),
						dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 4:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 4) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 8:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 8) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 12:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 12) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 16:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 16) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 20:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 20) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 24:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 24) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 28:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 28) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				      pxl_shft = 32;
				  }
			      }

			    if (dst_count >= 8)
			      {
				while (dst_count >= 8)
				  {
				    if (src_shft)
				      {
					dst_pxls = src_pxls >> src_rvrs_shft;
					src_pxls = *src_int++;
					dst_pxls |= (src_pxls << src_shft);
				      }
				    else dst_pxls = *src_int++;

				    Set_Pixel(*(color_tbl +
						((dst_pxls) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl + 
						((dst_pxls >> 4) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
						((dst_pxls >> 8) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 12) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 16) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 20) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 24) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 28) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    dst_count -= 8;
				  }

				if (src_shft)
				  {
				    dst_pxls =
					src_pxls >> src_rvrs_shft;
				    src_pxls = *src_int++;
				    dst_pxls |= (src_pxls << src_shft);
				  }
				else dst_pxls = *src_int++;
				pxl_shft = 0;

				while (dst_count > 0)
				  { 
				    dst_count--;
				    pxls = *(color_tbl +
						((dst_pxls >> pxl_shft) & 15));
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
				    pxl_shft += 4;
				    dst_lft++;
				  }

				dst_mask &= rht_mask;
				pxls = *(color_tbl +
					    ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				Set_Masked_Pixel(pxls, dst_lft, dst_mask, rop);
#endif	/* BIT_PLANE */
			      }
			    else	/* dst_count < 8 */
			      {
				while (dst_count > 0)
				  { 
				    if (pxl_shft == 32)
				      {
					if (src_shft)
					  {
					    dst_pxls =
						src_pxls >> src_rvrs_shft;
					    src_pxls = *src_int++;
					    dst_pxls |= (src_pxls << src_shft);
					  }
					else dst_pxls = *src_int++;
					pxl_shft = 0;
				      }
				    dst_count--;
				    pxls = *(color_tbl +
						((dst_pxls >> pxl_shft) & 15));
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
				    pxl_shft += 4;
				    dst_lft++;
				  }

				if (dst_count == 0)
				  {
				    if (pxl_shft == 32)
				      {
					if (src_shft)
					  {
					    dst_pxls =
						src_pxls >> src_rvrs_shft;
					    src_pxls = *src_int++;
					    dst_pxls |= (src_pxls << src_shft);
					  }
					else dst_pxls = *src_int++;
					pxl_shft = 0;
				      }
				    dst_mask &= rht_mask;
				    pxls = *(color_tbl +
						((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(pxls, dst_lft,
								dst_mask, rop);
#endif	/* BIT_PLANE */
				  }
			      }
#else	/* i386 */

			    pxl_shft = dst_lft_skew & 0xFC;
			    dst_count--;
			    pxls = *(color_tbl +
				       ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
			    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
			    Set_Masked_Pixel(pxls, dst_lft, dst_mask, rop);
#endif	/* BIT_PLANE */
			    pxl_shft -= 4;
			    dst_lft++;
			    dst_mask = plane_mask;

			    if (dst_count >= 8)
			      {
				switch(pxl_shft)
				  {
				    case 28:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 28) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 24:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 24) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 20:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 20) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 16:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 16) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 12:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 12) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 8:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 8) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 4:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls >> 4) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				    case 0:
				      dst_count--;
				      Set_Pixel(*(color_tbl +
					   ((dst_pxls) & 15)),
					    	dst_lft,dst_mask,rop);
				      dst_lft++;
				      pxl_shft = -4;
				  }
			      }

			    if (dst_count >= 8)
			      {
				while (dst_count >= 8)
				  {
				    if (src_shft)
				      {
					dst_pxls = src_pxls << src_shft;
					src_pxls = *src_int++;
					dst_pxls |= (src_pxls >>src_rvrs_shft);
				      }
				    else dst_pxls = *src_int++;

				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 28) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 24) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 20) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 16) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 12) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 8) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls >> 4) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    Set_Pixel(*(color_tbl +
					       ((dst_pxls) & 15)),
						    dst_lft,dst_mask,rop);
				    dst_lft++;
				    dst_count -= 8;
				  }

				if (src_shft)
				  {
				    dst_pxls = src_pxls << src_shft;
				    src_pxls = *src_int++;
				    dst_pxls |=
					(src_pxls >>src_rvrs_shft);
				  }
				else dst_pxls = *src_int++;
				pxl_shft = 28;

				while (dst_count > 0)
				  { 
				    dst_count--;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
				    pxl_shft -= 4;
				    dst_lft++;
				  }

				dst_mask &= rht_mask;
				pxls = *(color_tbl +
					  ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				Set_Masked_Pixel(pxls, dst_lft, dst_mask, rop);
#endif	/* BIT_PLANE */
			      }
			    else	/* dst_count < 8 */
			      {
				while (dst_count > 0)
				  { 
				    if (pxl_shft < 0)
				      {
					if (src_shft)
					  {
					    dst_pxls = src_pxls << src_shft;
					    src_pxls = *src_int++;
					    dst_pxls |=
						(src_pxls >>src_rvrs_shft);
					  }
					else dst_pxls = *src_int++;
					pxl_shft = 28;
				      }
				    dst_count--;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
				    pxl_shft -= 4;
				    dst_lft++;
				  }

				if (dst_count == 0)
				  { 
				    if (pxl_shft < 0)
				      {
					if (src_shft)
					  {
					    dst_pxls = src_pxls << src_shft;
					    src_pxls = *src_int++;
					    dst_pxls |=
						(src_pxls >>src_rvrs_shft);
					  }
					else dst_pxls = *src_int++;
					pxl_shft = 28;
				      }
				    dst_mask &= rht_mask;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(pxls, dst_lft,
							  	dst_mask, rop);
#endif	/* BIT_PLANE */
				  }
			      }
#endif	/* i386	*/

#else	/* ROP_DRAW */

			    while (dst_count >= 0)
			      {
#ifdef	i386
				if (first)
				  {
				    pxl_shft = dst_lft_skew & 0xFC;
				    first = 0;
				    dst_count--;
				    pxls = *(color_tbl
					    + ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(pxls, dst_lft,
							dst_mask, rop);
#endif	/* BIT_PLANE */
				    pxl_shft += 4;
				    dst_lft++;
				    dst_mask = plane_mask;
				  }
				else pxl_shft = 0;

				while ((pxl_shft <= 28) && (dst_count > 0))
				  { 
				    dst_count--;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
				    pxl_shft += 4;
				    dst_lft++;
				  }

				if ((dst_count == 0) && (pxl_shft <= 28))
				  { 
				    dst_count--;
				    dst_mask &= rht_mask;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(pxls, dst_lft,
							dst_mask, rop);
#endif	/* BIT_PLANE */
				    pxl_shft += 4;
				    dst_lft++;
				  }

				if (dst_count >= 0)
				  {
				    if (src_shft)
				      {
					dst_pxls = src_pxls >> src_rvrs_shft;
					src_pxls = *src_int++;
					dst_pxls |= (src_pxls << src_shft);
				      }
				    else dst_pxls = *src_int++;
				  }
			      }
#else	/* i386 */
				if (first)
				  {
				    pxl_shft = dst_lft_skew & 0xFC;
				    first = 0;
				    dst_count--;
				    pxls = *(color_tbl +
					       ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(pxls, dst_lft,
							dst_mask, rop);
#endif	/* BIT_PLANE */
				    pxl_shft -= 4;
				    dst_lft++;
				    dst_mask = plane_mask;
				  }
				else pxl_shft = 28;

				while ((pxl_shft >= 0) && (dst_count > 0))
				  { 
				    dst_count--;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
				    pxl_shft -= 4;
				    dst_lft++;
				  }

				if ((dst_count == 0) && (pxl_shft >= 0))
				  { 
				    dst_count--;
				    dst_mask &= rht_mask;
				    pxls = *(color_tbl +
					      ((dst_pxls >> pxl_shft) & 15));
#ifdef	BIT_PLANE
				    Set_Pixel(pxls,dst_lft,dst_mask,rop);
#else	/* BIT_PLANE */
				    Set_Masked_Pixel(pxls, dst_lft,
							dst_mask, rop);
#endif	/* BIT_PLANE */
				    pxl_shft -= 4;
				    dst_lft++;
				  }

				if (dst_count >= 0)
				  {
				    if (src_shft)
				      {
					dst_pxls = src_pxls << src_shft;
					src_pxls = *src_int++;
					dst_pxls |= (src_pxls >>src_rvrs_shft);
				      }
				    else dst_pxls = *src_int++;
				  }
			      }
#endif	/* i386 */

#endif	/* ROP_DRAW */
			    src_strt_adr += src_linebytes;
			    dst_lft_adr += dst_linebytes;
			    dst_rht_adr += dst_linebytes;
			  }  	
		      }
		  }
		return;
	      }


	    if (src_raster->ras_depth_index != RAS_DEPTH_8)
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
	    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
			+ dst_left.x - dst_base_x);
	    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
			+ dst_right.x - dst_base_x);
	    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
			+ (src.x - src_base_x));
	      {
FAST		Sgn32	count;
FAST		Unsgn32	src_pxls, temp_src_pxls;
FAST		Unsgn8	*dst_adr,*src_adr;
		Unsgn8	*dst_save_adr, *src_save_adr;
		Unsgn32	use_shorts, odd;
		Sgn32	full_count, init_count, main_count, end_count;
		Sgn32	line_count;
#ifdef i386
        	  {
	    	    Sgn32 dx =(Sgn32)((Unsgn8 *) dst_rht_adr - 
			  (Unsgn8 *)dst_lft_adr) + 1;
	    	    Sgn32 mrsdaddr = (lr_draw_dir)?
	                  (Sgn32)dst_lft_adr:(Sgn32)dst_rht_adr;
	    	    Sgn32 lr = lr_draw_dir;

	    	    bltcompile((Sgn32)src_strt_adr, 
		       		slb, 
		       		rop, 
		       		(Sgn32)n,
		       		dx,
		       		mrsdaddr,
		       		dlb,
		       		(Sgn32)lr_draw_dir,
		       		plane_mask);
		  }
#else	/* i386 */

		full_count = dst_rht_adr - dst_lft_adr + 1;
		line_count = n;
		if (lr_draw_dir)	/* if copying left to right */
		  {
		    use_shorts = 
			((Unsgn32)dst_lft_adr ^ (Unsgn32)src_strt_adr) & 3;
		    odd = use_shorts & 1;
		    init_count = (Unsgn32)dst_lft_adr & 3;
		    if (init_count) init_count = 4 - init_count;
		    end_count = (Unsgn32)dst_rht_adr & 3;
		    if (end_count == 3) end_count = 0;
		    else end_count += 1;
		    if (init_count > full_count)
		      {
			init_count = full_count;
			main_count = 0;
			end_count = 0;
		      }
		    else
		      {
			if (init_count + end_count > full_count)
			    end_count = full_count - init_count;
			if ((main_count =
			    (full_count - init_count - end_count) >> 2) < 0)
				main_count = 0;
		      }
		    dst_save_adr = (Unsgn8 *)
					((Unsgn32)dst_lft_adr + init_count);
		    src_save_adr = (Unsgn8 *)
					((Unsgn32)src_strt_adr + init_count);
		    if (init_count > 0)
		      {
			while (--n >= 0)
			  {
			    dst_adr = (Unsgn8 *) dst_lft_adr;
			    src_adr = (Unsgn8 *) src_strt_adr;
			    count = init_count;
			    do
			      {
				Copy_Byte_Fwrd;
			      }
			    while (--count > 0);
			    src_strt_adr += slb;
			    dst_lft_adr += dlb;
			  }			
			dst_lft_adr = dst_save_adr;
			src_strt_adr = src_save_adr;
		      }
		    if (main_count > 0)
		      {
		    	n = line_count;
			if (odd)
			  { 	/*dst and src off by 3 bytes*/
			    if (((Unsgn32)src_strt_adr & 2L) != 0)
			      {
				while (--n >= 0)
				  {
				    dst_adr = (Unsgn8 *) dst_lft_adr;
				    src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				    temp_src_pxls = *(Unsgn32 *)src_adr;
				    count = main_count;
#ifndef	ROP_DRAW
				    do
				      {
					Copy_Bytes_Fwrd_3;
				      }
				    while (--count > 0);
#else	/* ROP_DRAW */
				    while (count >= 8)
				      {
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					Copy_Bytes_Fwrd_3;
					count -= 8;
				      }

				    switch(count)
				      {
					case 7:
					    Copy_Bytes_Fwrd_3;
					case 6:
					    Copy_Bytes_Fwrd_3;
					case 5:
					    Copy_Bytes_Fwrd_3;
					case 4:
					    Copy_Bytes_Fwrd_3;
					case 3:
					    Copy_Bytes_Fwrd_3;
					case 2:
					    Copy_Bytes_Fwrd_3;
					case 1:
					    Copy_Bytes_Fwrd_3;
				      }
#endif	/* ROP_DRAW */
				    src_strt_adr += slb;
				    dst_lft_adr += dlb;
				  }			
			      }
			    else	/* dst and src off by 1 byte */
			      {
				while (--n >= 0)
				  {
				    dst_adr = (Unsgn8 *) dst_lft_adr;
				    src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				    temp_src_pxls = *(Unsgn32 *)src_adr;
				    count = main_count;
#ifndef	ROP_DRAW
				    do
				      {
					Copy_Bytes_Fwrd_1;
				      }
				    while (--count > 0);
#else	/* ROP_DRAW */
				    while (count >= 8)
				      {
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					Copy_Bytes_Fwrd_1;
					count -= 8;
				      }

				    switch(count)
				      {
					case 7:
					    Copy_Bytes_Fwrd_1;
					case 6:
					    Copy_Bytes_Fwrd_1;
					case 5:
					    Copy_Bytes_Fwrd_1;
					case 4:
					    Copy_Bytes_Fwrd_1;
					case 3:
					    Copy_Bytes_Fwrd_1;
					case 2:
					    Copy_Bytes_Fwrd_1;
					case 1:
					    Copy_Bytes_Fwrd_1;
				      }
#endif	/* ROP_DRAW */
				    src_strt_adr += slb;
				    dst_lft_adr += dlb;
				  }			
			      }
			  }
			else if (use_shorts)
			  {
			    while (--n >= 0)
			      {
				dst_adr = (Unsgn8 *) dst_lft_adr;
				src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				temp_src_pxls = *(Unsgn32 *)src_adr;
				count = main_count;
#ifndef	ROP_DRAW
				do
				  {
				    Copy_Shorts_Fwrd;
				  }
				while (--count > 0);
#else	/* ROP_DRAW */
				while (count >= 8)
				  {
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    Copy_Shorts_Fwrd;
				    count -= 8;
				  }

				switch(count)
				  {
				    case 7:
					Copy_Shorts_Fwrd;
				    case 6:
					Copy_Shorts_Fwrd;
				    case 5:
					Copy_Shorts_Fwrd;
				    case 4:
					Copy_Shorts_Fwrd;
				    case 3:
					Copy_Shorts_Fwrd;
				    case 2:
					Copy_Shorts_Fwrd;
				    case 1:
					Copy_Shorts_Fwrd;
				  }
#endif	/* ROP_DRAW */
				src_strt_adr += slb;
				dst_lft_adr += dlb;
			      }
			  }
			else	/* use longs */
			  {
			    while (--n >= 0)
			      {
				dst_adr = (Unsgn8 *) dst_lft_adr;
				src_adr = (Unsgn8 *) src_strt_adr;
				count = main_count;
#ifndef	ROP_DRAW
				do
				  {
				    Copy_Long_Fwrd;
				  }
				while (--count > 0);		
#else	/* ROP_DRAW */
				while (count >= 8)
				  {
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    Copy_Long_Fwrd;
				    count -= 8;
				  }

				switch(count)
				  {
				    case 7:
					Copy_Long_Fwrd;
				    case 6:
					Copy_Long_Fwrd;
				    case 5:
					Copy_Long_Fwrd;
				    case 4:
					Copy_Long_Fwrd;
				    case 3:
					Copy_Long_Fwrd;
				    case 2:
					Copy_Long_Fwrd;
				    case 1:
					Copy_Long_Fwrd;
				  }
#endif	/* ROP_DRAW */
				src_strt_adr += slb;
				dst_lft_adr += dlb;
			      }
			  }
		      }
		    if (end_count > 0)
		      {
			n = line_count;
			dst_lft_adr = (Unsgn8 *)
				((Unsgn32)dst_save_adr + (main_count << 2));
			src_strt_adr = (Unsgn8 *)
				((Unsgn32)src_save_adr + (main_count << 2));
			while (--n >= 0)
			  {
			    dst_adr = (Unsgn8 *) dst_lft_adr;
			    src_adr = (Unsgn8 *) src_strt_adr;
			    count = end_count;
			    do
			      {
				Copy_Byte_Fwrd;
			      }
			    while (--count > 0);
			    src_strt_adr += slb;
			    dst_lft_adr += dlb;
			  }			
		      }
		  }
		else			/* if copying right to left */
		  {
		    use_shorts = 
			((Unsgn32)dst_rht_adr ^ (Unsgn32)src_strt_adr) & 3;
		    odd = use_shorts & 1;
		    init_count = (Unsgn32)dst_rht_adr & 3;
		    if (init_count == 3) init_count = 0;
		    else init_count += 1;
		    end_count = (Unsgn32)dst_lft_adr & 3;
		    if (end_count) end_count = 4 - end_count;
		    if (init_count > full_count)
		      {
			init_count = full_count;
			main_count = 0;
			end_count = 0;
		      }
		    else
		      {
			if (init_count + end_count > full_count)
			    end_count = full_count - init_count;
			if ((main_count =
			    (full_count - init_count - end_count) >> 2) < 0)
				main_count = 0;
		      }
		    dst_save_adr = (Unsgn8 *)
					((Unsgn32)dst_rht_adr - init_count);
		    src_save_adr = (Unsgn8 *)
					((Unsgn32)src_strt_adr - init_count);
		    if (init_count > 0)
		      {
			while (--n >= 0)
			  {
			    dst_adr = (Unsgn8 *) dst_rht_adr;
			    src_adr = (Unsgn8 *) src_strt_adr;
			    count = init_count;
			    do
			      {
				Copy_Byte_Bkwd;
			      }
			    while (--count > 0);
			    src_strt_adr += slb;
			    dst_rht_adr += dlb;
			  }			
			dst_rht_adr = dst_save_adr;
			src_strt_adr = src_save_adr;
		      }
		    if (main_count > 0)
		      {
			n = line_count;
			if (odd)
			  {	/* dst and src off by 3 bytes */
			    if (((Unsgn32)src_strt_adr & 2L) == 0)
			      {
				while (--n >= 0)
				  {
				    dst_adr = (Unsgn8 *)
						((Unsgn32)dst_rht_adr & ~3L);
				    src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				    temp_src_pxls = *(Unsgn32 *)src_adr;
				    count = main_count;
#ifndef	ROP_DRAW
				    do
				      {
					Copy_Bytes_Bkwd_3;
				      }
				    while (--count > 0);
#else	/* ROP_DRAW */
				    while (count >= 8)
				      {
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					Copy_Bytes_Bkwd_3;
					count -= 8;
				      }

				    switch(count)
				      {
					case 7:
					    Copy_Bytes_Bkwd_3;
					case 6:
					    Copy_Bytes_Bkwd_3;
					case 5:
					    Copy_Bytes_Bkwd_3;
					case 4:
					    Copy_Bytes_Bkwd_3;
					case 3:
					    Copy_Bytes_Bkwd_3;
					case 2:
					    Copy_Bytes_Bkwd_3;
					case 1:
					    Copy_Bytes_Bkwd_3;
				      }
#endif	/* ROP_DRAW */
				    src_strt_adr += slb;
				    dst_rht_adr += dlb;
				  }
			      }
			    else	/* dst and src off by 1 byte */
			      {
				while (--n >= 0)
				  {
				    dst_adr = (Unsgn8 *)
						((Unsgn32)dst_rht_adr & ~3L);
				    src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				    temp_src_pxls = *(Unsgn32 *)src_adr;
				    count = main_count;
#ifndef	ROP_DRAW
				    do
				      {
					Copy_Bytes_Bkwd_1;
				      }
				    while (--count > 0);
#else	/* ROP_DRAW */
				    while (count >= 8)
				      {
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					Copy_Bytes_Bkwd_1;
					count -= 8;
				      }

				    switch(count)
				      {
					case 7:
					    Copy_Bytes_Bkwd_1;
					case 6:
					    Copy_Bytes_Bkwd_1;
					case 5:
					    Copy_Bytes_Bkwd_1;
					case 4:
					    Copy_Bytes_Bkwd_1;
					case 3:
					    Copy_Bytes_Bkwd_1;
					case 2:
					    Copy_Bytes_Bkwd_1;
					case 1:
					    Copy_Bytes_Bkwd_1;
				      }
#endif	/* ROP_DRAW */
				    src_strt_adr += slb;
				    dst_rht_adr += dlb;
				  }
			      }
			  }
			else if (use_shorts)
			  {
			    while (--n >= 0)
			      {
				dst_adr = (Unsgn8 *)
						((Unsgn32)dst_rht_adr & ~3L);
				src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				temp_src_pxls = *(Unsgn32 *)src_adr;
				count = main_count;
#ifndef	ROP_DRAW
				do
				  {
				    Copy_Shorts_Bkwd;
				  }
				while (--count > 0);
#else	/* ROP_DRAW */
				while (count >= 8)
				  {
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    Copy_Shorts_Bkwd;
				    count -= 8;
				  }

				switch(count)
				  {
				    case 7:
					Copy_Shorts_Bkwd;
				    case 6:
					Copy_Shorts_Bkwd;
				    case 5:
					Copy_Shorts_Bkwd;
				    case 4:
					Copy_Shorts_Bkwd;
				    case 3:
					Copy_Shorts_Bkwd;
				    case 2:
					Copy_Shorts_Bkwd;
				    case 1:
					Copy_Shorts_Bkwd;
				  }
#endif	/* ROP_DRAW */
				src_strt_adr += slb;
				dst_rht_adr += dlb;
			      }
			  }
			else	/* use longs */
			  {
			    while (--n >= 0)
			      {
				dst_adr = (Unsgn8 *)
						((Unsgn32)dst_rht_adr & ~3L);
				src_adr = (Unsgn8 *)
						((Unsgn32)src_strt_adr & ~3L);
				count = main_count;
#ifndef	ROP_DRAW
				do
				  {
				    Copy_Long_Bkwd;
				  }
				while (--count > 0);		
#else	/* ROP_DRAW */
				while (count >= 8)
				  {
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    Copy_Long_Bkwd;
				    count -= 8;
				  }

				switch(count)
				  {
				    case 7:
					Copy_Long_Bkwd;
				    case 6:
					Copy_Long_Bkwd;
				    case 5:
					Copy_Long_Bkwd;
				    case 4:
					Copy_Long_Bkwd;
				    case 3:
					Copy_Long_Bkwd;
				    case 2:
					Copy_Long_Bkwd;
				    case 1:
					Copy_Long_Bkwd;
				  }
#endif	/* ROP_DRAW */
				src_strt_adr += slb;
				dst_rht_adr += dlb;
			      }
			  }
		      }
		    if (end_count > 0)
		      {
			n = line_count;
			dst_rht_adr = (Unsgn8 *)
				((Unsgn32)dst_save_adr - (main_count << 2));
			src_strt_adr = (Unsgn8 *)
				((Unsgn32)src_save_adr - (main_count << 2));
			while (--n >= 0)
			  {
			    dst_adr = (Unsgn8 *) dst_rht_adr;
			    src_adr = (Unsgn8 *) src_strt_adr;
			    count = end_count;
			    do
			      {
				Copy_Byte_Bkwd;
			      }
			    while (--count > 0);
			    src_strt_adr += slb;
			    dst_rht_adr += dlb;
			  }			
		      }
		  }
#endif	/* i386 */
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

