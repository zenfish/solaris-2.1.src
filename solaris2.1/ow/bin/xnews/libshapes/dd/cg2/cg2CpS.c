#ident "@(#)cg2CpS.c	23.6 91/11/15 LIBSHAPES_DD_CG2 SMI"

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


/*
 * CG2 rendering routines for raster copying.
 *
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/shape.h"
#include <sys/types.h>
#ifdef SYSV
#include <sys/memreg.h>
#include <sys/cg2reg.h>
#else
#include <pixrect/memreg.h>
#include <pixrect/cg2reg.h>
#endif
#include "ras.h"
#include "rasRop.h"


#define	TOP_TO_BTM	1
#define	BTM_TO_TOP	0
#define	LFT_TO_RHT	1
#define	RHT_TO_LFT	0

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
/*    --needs--			 */
	RASTER		dst_raster;	/* Destination raster */
      	SHAPE   	shape;		/* Destination clip shape */
	FBATTR		*attrs;		/* rendering attributes */
        RASTER  	src_raster;	/* Source raster */
      	POINT_B2D 	*offset;	/* Offset relative to dest raster */
{
      	ENTRY		*sptr, *first_sptr, *first_x_sptr, *last_x_sptr;
	Sgn32		tb_draw_dir = TOP_TO_BTM;
	Sgn32		lr_draw_dir = LFT_TO_RHT;
	ENTRY		first_y, last_y;
	POINT_B2D 	src;
	POINT_B2D 	dst_left, dst_right;
	POINT_B2D	dst_offset;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		src_base_x = src_raster->ras_base.x;
	Sgn32		src_base_y = src_raster->ras_base.y;
	Unsgn32		size_x, size_y;

        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return(~NULL);
	sptr = (ENTRY *) shape;

	if (!attrs->plane_enable) return;

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < dst_base_y)
	    || (shape->SHAPE_YMIN < 0)
	    || (shape->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y+dst_raster->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < dst_base_x)
	    || (shape->SHAPE_XMIN < 0)
	    || (shape->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x+dst_raster->RAS_DIM.x)))
	{
	   Fatal_Internal(SH_CG2_CPS_BAD_SHAPE,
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
	    Sgn32	src_x;
FAST	    Sgn32	dlb, slb;
	    Unsgn8	*dst_y_adr, *src_y_adr;
	    Unsgn8	*dst_lft_adr, *dst_rht_adr, *src_strt_adr;
	    Unsgn16	rop = (Unsgn16)attrs->rop;
FAST	    Sgn32	n;
	    struct    cg2fb	*cg = CG2_Ctrl_Reg (dst_raster->RAS_DATA);
FAST	    struct    memropc	*allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;
	    Unsgn16	*prime =
		         &cg->ropcontrol[CG2_ALLROP].prime.ropregs.mrc_source1;
		
	    assert((src_linebytes & 3) == 0);

	    Init_CG2_for_Pixels(dst_raster, attrs);
	
	    if (src_raster->ras_depth_index == RAS_DEPTH_1)
	      {
FAST		Unsgn16	*dst_lft, *src_short, *src_save;
FAST		Sgn16	src_shft, dst_count, short_count;
		Unsgn32	dst_lft_mask, dst_lft_skew, dst_rht_mask, dst_rht_skew;
	        Unsgn32	src_strt_skew;
		Unsgn16	lft_mask,rht_mask;
		Unsgn16	dst_skew, src_skew;
	    	Unsgn16	rop0, rop1;

		dst_linebytes >>= 3;
		cg2_setropmode(cg, PWWWRD);
		rop0 = rop & 3;
		rop1 = rop >> 2;
		cg->ppmask.reg = attrs->plane_enable & 255;
		cg2_setfunction(cg,CG2_ALLROP, (rop0 << 2 | rop0));
		cg->ppmask.reg = ~attrs->col & attrs->bcol;
		cg2_setfunction(cg,CG2_ALLROP, (rop0 << 2 | rop1));
		cg->ppmask.reg = attrs->col & ~attrs->bcol;
		cg2_setfunction(cg,CG2_ALLROP, (rop));
		cg->ppmask.reg = attrs->col & attrs->bcol;
		cg2_setfunction(cg,CG2_ALLROP, (rop1 << 2 | rop1));
		cg->ppmask.reg = (attrs->plane_enable & 255);
		allrop->mrc_pattern = 0;

		dlb = dst_linebytes;
		slb = src_linebytes;

		sptr = Get_Shape(shape, shape_data);

		while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		  {
	   	    src.y = dst_left.y - dst_offset.y;
	   	    last_y = *sptr++;
		    if (++dst_frst_y == dst_left.y)
		      {
			dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
					+ dst_linebytes);
			src_y_adr = (Unsgn8 *)((Unsgn32) src_y_adr
					+ slb);
		      }
		    else
		      {
			dst_frst_y = dst_left.y;
			dst_y_adr = (Unsgn8 *)((Unsgn32)(cg)
				+ (Unsgn32)((Unsgn16) (dst_left.y - dst_base_y)
				* (Unsgn16) dst_linebytes));
			src_y_adr = (Unsgn8 *)((Unsgn32)(src_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16) (src.y - src_base_y)
				* (Unsgn16) slb));
		      }
	   	    while ((dst_left.x = *sptr++) != X_EOL)
		      {
	      		dst_right.x = *(sptr++)-1;
              		src.x = dst_left.x - dst_offset.x;
			dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_left.x - dst_base_x) >> 3));
			dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_right.x - dst_base_x) >> 3));
			src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ ((src.x - src_base_x) >> 3));
			dst_lft_skew = 7 - ((dst_left.x - dst_base_x) & 0x07);
			dst_lft_mask = 0x01 << dst_lft_skew;
			dst_rht_skew = 7 - ((dst_right.x - dst_base_x) & 0x07);
			dst_rht_mask = 0x01 << dst_rht_skew;
			src_strt_skew = 7 - ((src.x - src_base_x) & 0x07);

			n = last_y - dst_frst_y;

			dst_lft = (Unsgn16 *) ((Unsgn32) dst_lft_adr & ~1L);
			src_short = (Unsgn16 *) ((Unsgn32) src_strt_adr & ~1L);
			src_save = src_short;

			dst_skew = ((Unsgn32) dst_lft_adr & 1L) ? 0 : 8;
			dst_lft_mask = (Unsgn16) dst_lft_mask << dst_skew;
			dst_skew += dst_lft_skew; 
			lft_mask = ~(dst_lft_mask | (dst_lft_mask - 1));
			rht_mask = ((Unsgn32) dst_rht_adr & 1L) ? 0 : 8;
			rht_mask = ~(-((Sgn16) dst_rht_mask << rht_mask));
			src_skew = ((Unsgn32) src_strt_adr & 1L) ? 0 : 8;
		 	src_skew += src_strt_skew; 

			allrop->mrc_mask2 = rht_mask;
			allrop->mrc_mask1 = lft_mask;

			src_shft = src_skew - dst_skew;

			short_count = ((Unsgn16 *)((Unsgn32)dst_rht_adr & ~1L))
							- dst_lft;
	
			dlb = dst_linebytes - ((short_count + 1) << 1);
			allrop->mrc_width = allrop->mrc_opcount = short_count;

			if (src_shft <= 0)
			  {
			    if (src_shft) src_shft += 16;
			    allrop->mrc_shift = 0x100 + src_shft;
			    while (--n >= 0)
			      {
			        allrop->mrc_source1 = *src_short++;
				dst_count = short_count;
				while (dst_count-- >= 0)
			     	    *dst_lft++ = *src_short++;
			        dst_lft = (Unsgn16 *)((Unsgn32)dst_lft + dlb);
		 		src_short = src_save = (Unsgn16 *)
						((Unsgn32) src_save + slb);
			      }
			  }
			else 
			  {
			    allrop->mrc_shift = 0x100 + src_shft;
			    while (--n >= 0)
			      {
				dst_count = short_count;
				while (dst_count-- >= 0)
			     	    *dst_lft++ = *src_short++;
			        dst_lft = (Unsgn16 *)((Unsgn32)dst_lft + dlb);
			 	src_short = src_save = (Unsgn16 *)
						((Unsgn32) src_save + slb);
			      }
			  }
		      }
	  	  }
		cg->ppmask.reg = 255;	/* next operation may read pixels */
		return;
	      }


	    if (src_raster->ras_depth_index != RAS_DEPTH_8)
	      {
	        Fatal_Internal(SH_CG2_CPS_BAD_DEPTH,
		    "\nCOPY_SHAPE: Unsupported raster depth combination.");
	        return;
	      }

	    if (src_raster->ras_screen != dst_raster->ras_screen)
	      {
	        dlb = dst_linebytes;
	        slb = src_linebytes;

	        sptr = Get_Shape(shape, shape_data);

		while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
	   	  {
	 	    last_y = *sptr++;
	      	    src.y = dst_left.y - dst_offset.y;
		    if (++dst_frst_y == dst_left.y)
		      {
			dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr + dlb);
			src_y_adr = (Unsgn8 *)((Unsgn32) src_y_adr + slb);
		      }
		    else
		      {
			dst_frst_y = dst_left.y;
			dst_y_adr = (Unsgn8 *)((Unsgn32)(cg)
				+ (Unsgn32)((Unsgn16) (dst_left.y - dst_base_y)
				* (Unsgn16) dlb));
			src_y_adr = (Unsgn8 *)((Unsgn32)(src_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16) (src.y - src_base_y)
				* (Unsgn16) slb));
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
				+ src.x - src_base_x);
			n = last_y - dst_frst_y;
			Copy_Rectangle(dst_raster, src_strt_adr, dst_lft_adr,
					dst_rht_adr, n, 1);
		      }
	      	  }
		cg->ppmask.reg = 255;	/* next operation may read pixels */
		return;
	      }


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

	    slb = src_linebytes >> 3;	/* for cg2 word mode copy */
	    dlb = dst_linebytes >> 3;

	    first_sptr = sptr = Get_Shape(shape, shape_data);
	    if (tb_draw_dir)
	      {
		while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
	   	  {
	      	    last_y = *sptr++;
	      	    src.y = dst_left.y - dst_offset.y;
		    if (++dst_frst_y == dst_left.y)
		      {
			dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr + dlb);
			src_y_adr = (Unsgn8 *)((Unsgn32) src_y_adr + slb);
		      }
		    else
		      {
			dst_frst_y = dst_left.y;
			dst_y_adr = (Unsgn8 *)
				((Unsgn32)(&cg->ropio.ropplane[0])
				+ (Unsgn32)((Unsgn16) (dst_left.y - dst_base_y)
				* (Unsgn16) dlb));
			src_y_adr = (Unsgn8 *)
				((Unsgn32)(&cg->ropio.ropplane[0])
				+ (Unsgn32)((Unsgn16) (src.y - src_base_y)
				* (Unsgn16) slb));
		      }
		    first_x_sptr = sptr;
	      	    if (lr_draw_dir)
	      	      {
	   	    	while ((dst_left.x = *sptr++) != X_EOL)
	         	  {
                    	    dst_right.x = *(sptr++)-1;
		    	    src.x = dst_left.x - dst_offset.x;
			    src_x = src.x - src_base_x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_left.x - dst_base_x) >> 3) & ~1);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_right.x - dst_base_x) >> 3) & ~1);
			    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ (src_x >> 3) & ~1);
			    n = last_y - dst_frst_y;
			    Copy_Rect_Fast(dst_raster, src_strt_adr,
					dst_lft_adr, dst_rht_adr,
					(dst_left.x - dst_base_x),
					(dst_right.x - dst_base_y),
					src_x, n, lr_draw_dir);
			  }
	      	      }
		    else		/* lr_draw_dir == RHT_TO_LFT */
	      	      {	/* find right most X span for this Y span */
			while (*(++sptr) != X_EOL);
		 	last_x_sptr = sptr;
	         	while (sptr > first_x_sptr)	/* til strt of X list*/
	         	  {
                    	    dst_right.x = *(--sptr)-1;
	            	    dst_left.x = *(--sptr);
	            	    src.x = dst_right.x - dst_offset.x;
			    src_x = src.x - src_base_x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_left.x - dst_base_x) >> 3) & ~1);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_right.x - dst_base_x) >> 3) & ~1);
			    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ (src_x >> 3) & ~1);
			    n = last_y - dst_frst_y;
			    Copy_Rect_Fast(dst_raster, src_strt_adr,
					dst_lft_adr, dst_rht_adr,
					(dst_left.x - dst_base_x),
					(dst_right.x - dst_base_y),
					src_x, n, lr_draw_dir);
	         	  }
	         	sptr = ++last_x_sptr;	/* skip X_EOL */
	      	      }
	   	  }
	      }
	    else		/* tb_draw_dir == BTM_TO_TOP */
	      {
		dlb = -dlb;
		slb = -slb;
		while (*(++sptr) != Y_EOL);	/* traverse entire clip shape*/
	   	while (sptr > first_sptr) /* while > beginning of Y list */
	   	  {
	      	    last_x_sptr = --sptr; /* point to X_EOL of this Y span*/
		    while ((--sptr >= first_sptr) && (*sptr != X_EOL));
	      	    first_y = *(++sptr);
	      	    dst_left.y = *(++sptr);
		    dst_right.y = dst_left.y = dst_left.y - 1;
	      	    src.y = dst_left.y - dst_offset.y;
		    if (++dst_frst_y == dst_left.y)
		      {
			dst_y_adr = (Unsgn8 *)((Unsgn32) dst_y_adr - dlb);
			src_y_adr = (Unsgn8 *)((Unsgn32) src_y_adr - slb);
		      }
		    else
		      {
			dst_frst_y = dst_left.y;
			dst_y_adr = (Unsgn8 *)
				((Unsgn32)(&cg->ropio.ropplane[0])
				+ (Unsgn32)((Unsgn16) (dst_left.y - dst_base_y)
				* (Unsgn16) -dlb));
			src_y_adr = (Unsgn8 *)
				((Unsgn32)(&cg->ropio.ropplane[0])
				+ (Unsgn32)((Unsgn16) (src.y - src_base_y)
				* (Unsgn16) -slb));
		      }
		    first_x_sptr = ++sptr;
	      	    if (lr_draw_dir)
		      {
	   	    	while ((dst_left.x = *sptr++) != X_EOL)
	         	  {
                    	    dst_right.x = *(sptr++)-1;
                    	    src.x = dst_left.x - dst_offset.x;
			    src_x = src.x - src_base_x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_left.x - dst_base_x) >> 3) & ~1);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_right.x - dst_base_x) >> 3) & ~1);
			    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ (src_x >> 3) & ~1);
			    n = dst_left.y - first_y + 1;
			    Copy_Rect_Fast(dst_raster, src_strt_adr,
					dst_lft_adr, dst_rht_adr,
					(dst_left.x - dst_base_x),
					(dst_right.x - dst_base_y),
					src_x, n, lr_draw_dir);
	         	  }
	         	sptr = first_x_sptr - 3; 	/* previous X_EOL */
	      	      }
	      	    else		/* lr_draw_dir == RHT_TO_LFT */
	      	      {
		 	sptr = last_x_sptr;
	         	while (sptr > first_x_sptr)	/*while > X list strt*/
	         	  {
                    	    dst_right.x = *(--sptr)-1;
	            	    dst_left.x = *(--sptr);
	            	    src.x = dst_right.x - dst_offset.x;
			    src_x = src.x - src_base_x;
			    dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_left.x - dst_base_x) >> 3) & ~1);
			    dst_rht_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
				+ ((dst_right.x - dst_base_x) >> 3) & ~1);
			    src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ (src_x >> 3) & ~1);
			    n = dst_left.y - first_y + 1;
			    Copy_Rect_Fast(dst_raster, src_strt_adr,
					dst_lft_adr, dst_rht_adr,
					(dst_left.x - dst_base_x),
					(dst_right.x - dst_base_y),
					src_x, n, lr_draw_dir);
	         	  }
	         	sptr = first_x_sptr - 2;	/* previous X_EOL */
	      	      }
	   	  }
	      }
	    cg->ppmask.reg = 255;	/* next operation may read pixels */
	  }
}
