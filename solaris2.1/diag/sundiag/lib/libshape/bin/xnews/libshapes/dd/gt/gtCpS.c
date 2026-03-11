#ident "@(#)gtCpS.c 1.12 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT

/*
 * COPY_SHAPE gt
 * Copy src raster to destination raster through clip shape.
 *
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "sh_mpg.h"
#include "di/fb_render.h"
#include "di/shape.h"
#include "di/sh_SCR.h"
#include "di/mpg.h"
#include "sh_win_grab.h"

#include "gt.h"
#include "gtRas.h"
#include "ras_mac.h"

#define	TOP_TO_BTM	1
#define	BTM_TO_TOP	0
#define	LFT_TO_RHT	1
#define	RHT_TO_LFT	0

/*
 * intermediate buffer used wheny copying bettween RASTERS that
 * are in different buffers 
 */
static Unsgn8  copy_buffer[GT_SCR_LINEBYTES_32];

/*
 * COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
 *
 * Copy the specified source raster onto specified destination raster
 * clipped by the specified shape with an offset relative to the
 * origin of the destination raster.
 *
 */

COPY_SHAPE(dst_raster, attrs,  shape, src_raster, offset)
/* --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;		/* rendering attributes */
	SHAPE	shape;		/* Destination clip path */
	RASTER	src_raster;	/* Source raster */
	POINT_B2D *offset;	/* Offset into destination raster */
{
	ENTRY		*sptr, *first_sptr,	/* ptrs to traverse shape */
			*first_x_sptr, *last_x_sptr; /* data in any direction*/
	Unsgn32		tb_draw_dir = TOP_TO_BTM;
	Unsgn32		lr_draw_dir = LFT_TO_RHT;
	POINT_B2D 	src;
	POINT_B2D 	dst_left, dst_right;	/* clipped dst copy rect */
	POINT_B2D 	dst_offset;		/* offset of src within dst */
	Sgn32	  	sh_sbx = src_raster->ras_base.x;
	Sgn32	  	sh_sby = src_raster->ras_base.y;
	Sgn32	  	sh_dbx = dst_raster->ras_base.x;
	Sgn32	  	sh_dby = dst_raster->ras_base.y;
	Sgn32	  	dst_frst_y = -32768;
	Unsgn32		size_x, size_y;

	if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return;
	sptr = (ENTRY *) shape;

	if (!attrs->plane_enable) return;

	if ((src_raster->ras_depth_index != RAS_DEPTH_1) &&
		(src_raster->ras_screen != dst_raster->ras_screen)) {
	    if (dst_raster->ras_depth_index == RAS_DEPTH_8) {
		extern void sh_mem_CPRS_8_d();
		sh_mem_CPRS_8_d(dst_raster, attrs,  shape, src_raster, offset);
	     } else {
		extern void sh_mem_CPRS_32_d();
		sh_mem_CPRS_32_d(dst_raster, attrs,  shape, src_raster, offset);
	    }
	    return;
	}
		

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < sh_dby)
	    || (shape->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y + dst_raster->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < sh_dbx)
	    || (shape->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x + dst_raster->RAS_DIM.x))) {
	    Fatal_Internal(SH_MEM_CPS_BAD_SHAPE,
			"\nCOPY_SHAPE: Shape exceeds raster boundaries.");
            return;
	}
#endif	/* DEBUG */

	dst_offset.x = floorfr(offset->x);
	dst_offset.y = floorfr(offset->y);

	/* 
	 * If cursor needs to be removed, do it.  For the GT this is only
	 * required if copy involves the WID plane group which is also used
	 * for cursor enable clearing. 
	 */

    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

    	CHK_CURSOR_DEV(src_raster, shape->SHAPE_YMIN - dst_offset.y,
				   shape->SHAPE_YMAX - dst_offset.y,
				   shape->SHAPE_XMIN - dst_offset.x,
				   shape->SHAPE_XMAX - dst_offset.x);

	if (src_raster->ras_depth_index == RAS_DEPTH_1) {
	    Unsgn32	  	*src_y_adr=0;
	    Unsgn32	  	*dst_y_adr=0;
	    Begin_Copy_Shape_1_to_GT(src_raster, dst_raster);

	    sptr = Get_Shape(shape, shape_data);

	    while ((dst_left.y = *sptr++) != Y_EOL) {
		dst_right.y = *sptr++;
		src.y = dst_left.y - dst_offset.y;
		if (++dst_frst_y == dst_left.y) {
		    src_y_adr = (Unsgn32 *)((Unsgn32)src_y_adr
				+ src_raster->RAS_LINEBYTES);
		    dst_y_adr = dst_y_adr + dlw;
		} else {
		    dst_frst_y = dst_left.y;
		    src_y_adr = (Unsgn32 *)((Unsgn32)(src_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16)(src.y - sh_sby)
				* (Unsgn16)src_raster->RAS_LINEBYTES));
		    dst_y_adr = gt_fb
				+ (Unsgn32)((Unsgn16)(dst_frst_y - sh_dby)
				* dlw);
		}
		while ((dst_left.x = *sptr++) != X_EOL) {
		    dst_right.x = *(sptr++);
		    src.x = dst_left.x - dst_offset.x;
		    Shape_Copy_Rect_1_to_GT(src.x, dst_left.x, dst_left.y,
					   dst_right.x, dst_right.y);
		}
	    }
	    End_Copy_Shape_1_to_GT(dst_raster);
	    return;
	}

	if (src_raster->ras_depth_index != dst_raster->ras_depth_index) {
	    Fatal_Internal(SH_MEM_CPS_BAD_DEPTH,
		"\nCOPY_SHAPE: Unsupported raster depth combination.");
	    return;
	}

	/* Source and destination are both GT rasters */

	Begin_Copy_Shape_Macros(src_raster, dst_raster);

	src.x = shape->SHAPE_XMIN - dst_offset.x;
	src.y = shape->SHAPE_YMIN - dst_offset.y;
	size_x = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
	size_y = shape->SHAPE_YMAX - shape->SHAPE_YMIN;
	if  ((shape->SHAPE_YMIN > src.y
	    ? (src.y + size_y >= shape->SHAPE_YMIN)
	    : (shape->SHAPE_YMIN + size_y >= src.y))
	    && (shape->SHAPE_XMIN > src.x 
	    ? (src.x + size_x >= shape->SHAPE_XMIN)
	    : (shape->SHAPE_XMIN + size_x >= src.x))) {
	    if (shape->SHAPE_YMIN > src.y) tb_draw_dir = BTM_TO_TOP;
	    if (shape->SHAPE_XMIN > src.x) lr_draw_dir = RHT_TO_LFT;
	}

	if (dst_plane_group == GT_PG_IMAGE) {
	    /*
	     * detect and handle those cases in which we cannot use
	     * the hardware block copy to copy the image planes
	     */
	    WXINFO *src_info = GT_WX_INFO(src_raster);
	    WXINFO *dst_info = GT_WX_INFO(dst_raster);
	    MPG	src_mpg = Get_Raster(src_raster, RAS_MPG);
	    MPG	dst_mpg = Get_Raster(dst_raster, RAS_MPG);
	    int	src_buf = GT_RBUF_TO_DBUF(src_mpg, src_info);
	    int	dst_buf = GT_WBUF_TO_DBUF(dst_mpg, dst_info);
	    int use_memory = 0;

	    if (src_buf != dst_buf) {
	        if (attrs->rop == CTX_ROP_SRC) {

		     /* block copy will work between buffers with this ROP */

		    gt_set_read_buffer(gtc, src_buf, gtsp);
		} else {
		    use_memory = 1;
		}
	    }
	    
	    if (dst_raster->RAS_DEPTH == 8) {
		/* Block copy requires that src and dst be in same channel */
		int	src_chan = GT_MPG_BUF_TO_CHAN(dst_mpg, 
						src_mpg->read_buffer);
		int	dst_chan = GT_MPG_BUF_TO_CHAN(dst_mpg,
						dst_mpg->write_buffer);

		if (use_memory || (dst_chan != src_chan)) {
		    /* channels are different use intermediate buffer */
		    sptr = Get_Shape(shape, shape_data);
		    while ((dst_left.y = *sptr++) != Y_EOL) {
			dst_right.y = *sptr++;
			src.y = dst_left.y - dst_offset.y;
			while ((dst_left.x = *sptr++) != X_EOL) {
			    dst_right.x = *(sptr++);
			    src.x = dst_left.x - dst_offset.x;
			    Copy_Rect_GT_INTERCHANNEL(src.x, src.y, 
					dst_left.x, dst_left.y,
					dst_right.x, dst_right.y);
			}
		    }
		    return;
		}
	    } else if (use_memory) {
		/*
		 * 32 bit RASTER && different buffers && rop != SRC
		 * have to use an intermediate buffer
		 */
		sptr = Get_Shape(shape, shape_data);
		while ((dst_left.y = *sptr++) != Y_EOL) {
		    dst_right.y = *sptr++;
		    src.y = dst_left.y - dst_offset.y;
		    while ((dst_left.x = *sptr++) != X_EOL) {
			dst_right.x = *(sptr++);
			src.x = dst_left.x - dst_offset.x;
			Copy_Rect_GT_INTERBUFFER(src.x, src.y, 
				    dst_left.x, dst_left.y,
				    dst_right.x, dst_right.y);
		    }
		}
		return;
	    }
	}

	first_sptr = sptr = Get_Shape(shape, shape_data);
	if (tb_draw_dir) {
	    if (lr_draw_dir) {		/* LFT_TO_RHT */
		while ((dst_left.y = *sptr++) != Y_EOL) {
		    dst_right.y = *sptr++;
		    first_x_sptr = sptr;
		    src.y = dst_left.y - dst_offset.y;
		    while ((dst_left.x = *sptr++) != X_EOL) {
			dst_right.x = *(sptr++);
			src.x = dst_left.x - dst_offset.x;
			Copy_Rect_GT_to_GT(src.x, src.y, 
					dst_left.x, dst_left.y,
					dst_right.x, dst_right.y);
		    }
		}
	    } else {				/* lr_draw_dir == RHT_TO_LFT */
		while ((dst_left.y = *sptr++) != Y_EOL) {
		    dst_right.y = *sptr++;
		    first_x_sptr = sptr;
		    src.y = dst_left.y - dst_offset.y;
/*
 * find right most X span for this Y range and step towards
 * left most x span.
 */
		    while (*(++sptr) != X_EOL)
			;
		    last_x_sptr = sptr;
		    while (sptr > first_x_sptr) {  /* until start of X list */
			dst_right.x = *(--sptr);
			dst_left.x = *(--sptr);
			src.x = dst_left.x - dst_offset.x;
			src.y = dst_left.y - dst_offset.y;
			Copy_Rect_GT_to_GT(src.x, src.y, 
					dst_left.x, dst_left.y,
					dst_right.x, dst_right.y);
		    }
		    sptr = ++last_x_sptr;	/* skip X_EOL */
	      	}
	    }
	} else {			/* tb_draw_dir == BTM_TO_TOP */
	    while (*(++sptr) != Y_EOL)	/* traverse entire clip shape */
		;
	    if (lr_draw_dir == LFT_TO_RHT) {
	        while (sptr > first_sptr) {   /* while > beginning of Y list */
		    last_x_sptr = --sptr; /* point to X_EOL of this Y span */
		    while ((--sptr >= first_sptr) && (*sptr != X_EOL))
			;
		    dst_left.y = *(++sptr);
		    dst_right.y = *(++sptr);
		    first_x_sptr = ++sptr;
		    while (*sptr != X_EOL) {	/* until end of X list */
			dst_left.x = *(sptr++);
			dst_right.x = *(sptr++);
			src.x = dst_left.x - dst_offset.x;
			src.y = dst_left.y - dst_offset.y;
			Copy_Rect_GT_to_GT(src.x, src.y, 
					dst_left.x, dst_left.y,
					dst_right.x, dst_right.y);
		    }
		    sptr = first_x_sptr - 3;/* point to previous X_EOL */
		}   
	    } else {			/* lr_draw_dir == RHT_TO_LFT */
	        while (sptr > first_sptr) { /* while > beginning of Y list */
		    last_x_sptr = --sptr; /* point to X_EOL of this Y span */
		    while ((--sptr >= first_sptr) && (*sptr != X_EOL))
			;
		    dst_left.y = *(++sptr);
		    dst_right.y = *(++sptr);
		    first_x_sptr = ++sptr;
		    sptr = last_x_sptr;
		    while (sptr > first_x_sptr) {  /* while > start of X list */
			dst_right.x = *(--sptr);
			dst_left.x = *(--sptr);
			src.x = dst_left.x - dst_offset.x;
			src.y = dst_left.y - dst_offset.y;
			Copy_Rect_GT_to_GT(src.x, src.y, 
					dst_left.x, dst_left.y,
					dst_right.x, dst_right.y);
		    }
		    sptr = first_x_sptr - 2;/* point to previous X_EOL */
		}
	    }
	}
	End_Copy_Shape_Macros(dst_raster);

	return;
}

#endif /* ~SH_NO_GT */
