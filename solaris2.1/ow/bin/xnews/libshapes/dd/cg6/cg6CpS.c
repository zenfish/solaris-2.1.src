#ident "@(#)cg6CpS.c	23.24 92/07/20 SHAPES/CG6 SMI"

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


/**********
 *
 *
 *      CG6_COPY_SHAPE - Copy src raster to destination raster through
 *			 clip shape.
 *
 **********/
#include "di/shapes.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/shape.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ras.h"
#include "rasRop.h"
#include "ras_mac.h"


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
COPY_SHAPE(dst_raster, attrs,  shape, src_raster, offset)
/* --needs--			 */
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;		/* rendering attributes */
	SHAPE	shape;		/* Destination clip path */
	RASTER	src_raster;	/* Source raster */
	POINT_B2D *offset;	/* Offset into destination raster */
  {
extern	Unsgn32		sh_fbc_blit_rop[];
extern	Unsgn32		sh_fbc_18_copy_rop[];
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
	Unsgn32	  	dst_frst_y = -32768;
	Unsgn8	  	*src_y_adr;
	Unsgn32		size_x, size_y;
	Sgn32		line_count;
	Sgn32		increment;
	Unsgn32 	vd_start;
	Unsgn32 	line_count0;
	Unsgn32 	line_count1;
	Sgn32 		wait_line;
	Unsgn32		fast_copy = 0;
	Unsgn32		alt_bufs = 0;
	Sgn32		buf_num = -1;

	if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return;
	sptr = (ENTRY *) shape;

	if (!attrs->plane_enable) return;

#ifdef	DEBUG
	/* Check against clip boundaries */
	if (   (shape->SHAPE_YMIN < sh_dby)
	    || (shape->SHAPE_YMAX >
		(dst_raster->RAS_ORG.y + dst_raster->RAS_DIM.y))
	    || (shape->SHAPE_XMIN < sh_dbx)
	    || (shape->SHAPE_XMAX >
		(dst_raster->RAS_ORG.x + dst_raster->RAS_DIM.x)))
	  {
	    Fatal_Internal(SH_MEM_CPS_BAD_SHAPE,
			"\nCOPY_SHAPE: Shape exceeds raster boundaries.");
            return;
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


	if (src_raster->ras_depth_index == RAS_DEPTH_1)
	  {
	    Begin_Copy_Shape_Macros(src_raster, dst_raster);
	    FBC_ST_FCOLOR(fbc, attrs->col);
	    FBC_ST_BCOLOR(fbc, attrs->bcol);
	    if (FB_aa)
	      {
		FBC_ST(fbc, fbc_MISC, FBC_MISC_HRMONO);
		FBC_ST_ROP(fbc, TEXTURE_LINEAR_ROP | FBC_ROP_REG_OVERLAP
			| FBC_ROP_REG_LINEAR_ROP);
	      } else
	      {
		FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR1);
		FBC_ST_ROP(fbc, sh_fbc_18_copy_rop [
		  (Unsgn32) attrs->rop] | FBC_ROP_REG_OVERLAP);	    
	      }
	    FBC_SELECT_BUFFER(fbc, dst_raster);

	    sptr = Get_Shape(shape, shape_data);

	    while ((dst_left.y = *sptr++) != Y_EOL)
	     {
		dst_right.y = *sptr++;
		src.y = dst_left.y - dst_offset.y;
		if (++dst_frst_y == dst_left.y)
		    src_y_adr = (Unsgn8 *)((Unsgn32)src_y_adr
				+ src_raster->RAS_LINEBYTES);
		else
		  {
		    dst_frst_y = dst_left.y;
		    src_y_adr = (Unsgn8 *)((Unsgn32)(src_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16)(src.y - sh_sby)
				* (Unsgn16)src_raster->RAS_LINEBYTES));
		  }
		while ((dst_left.x = *sptr++) != X_EOL)
		  {
		    dst_right.x = *(sptr++)-1;
		    src.x = dst_left.x - dst_offset.x;
		    Shape_Copy_Rect_1_to_8(src.x, src.y,
					   src.x + (dst_right.x - dst_left.x),
					   src.y + (dst_right.y - dst_left.y),
					   dst_left.x, dst_left.y,
					   dst_right.x, dst_right.y);
		  }
	      }
	    End_Copy_Shape_Macros(dst_raster);
	    return;
	  }

	if (src_raster->ras_depth_index != RAS_DEPTH_8)
	  {
	    Fatal_Internal(SH_MEM_CPS_BAD_DEPTH,
		"\nCOPY_SHAPE: Unsupported raster depth combination.");
	    return;
	  }

	if (src_raster->ras_screen != dst_raster->ras_screen)
	  {
	    Begin_Copy_Shape_Macros(src_raster, dst_raster);
	    FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR8);
	    FBC_SELECT_BUFFER(fbc, dst_raster);
	    FBC_ST_ROP(fbc, sh_fbc_blit_rop [
		(Unsgn32) attrs->rop] | FBC_ROP_REG_OVERLAP);	    

	    sptr = Get_Shape(shape, shape_data);

	    while ((dst_left.y = *sptr++) != Y_EOL)
	     {
		dst_right.y = *sptr++;
		src.y = dst_left.y - dst_offset.y;
		if (++dst_frst_y == dst_left.y)
		    src_y_adr = (Unsgn8 *)((Unsgn32)src_y_adr
				+ src_raster->RAS_LINEBYTES);
		else
		  {
		    dst_frst_y = dst_left.y;
		    src_y_adr = (Unsgn8 *)((Unsgn32)(src_raster->RAS_DATA)
				+ (Unsgn32)((Unsgn16)(src.y - sh_sby)
				* (Unsgn16)src_raster->RAS_LINEBYTES));
		  }
		while ((dst_left.x = *sptr++) != X_EOL)
		  {
		    dst_right.x = *(sptr++)-1;
		    src.x = dst_left.x - dst_offset.x;
		    Shape_Copy_Rect_8_to_8(src.x, src.y,
					   src.x + (dst_right.x - dst_left.x),
					   src.y + (dst_right.y - dst_left.y),
					   dst_left.x, dst_left.y,
					   dst_right.x, dst_right.y);
		  }
	      }
	    End_Copy_Shape_Macros(dst_raster);
	    return;
	  }

	/* scr_raster->ras_screen == dst_raster->ras_screen */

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

	if (Get_Raster(src_raster, RAS_CACHE_REQUESTED) &&
	    Get_Raster(src_raster, RAS_CACHED))
	  {
	    FBC_PTR fbc = SCR_FBC(dst_raster->ras_screen);
	    vd_start = fbc->tec_LSC_VDS & 0x7FF;
	    line_count0 = 0;
	    line_count1 = 1;
	    wait_line = shape->SHAPE_YMAX - sh_dby;

	    if ((wait_line >= 0) &&
		(wait_line < (Sgn32)dst_raster->ras_screen->SCR_HEIGHT))
		    while ((line_count0 != line_count1)
			&& ((line_count0 - vd_start) != wait_line))
		      {
			line_count0 = fbc->tec_LSC_LINECOUNT & 0x7FF;
			line_count1 = fbc->tec_LSC_LINECOUNT & 0x7FF;
		      }    
	  }
	else if (Get_Screen(dst_raster->ras_screen, SCR_HAS_HDB))
	  {
	    FBC_PTR fbc = SCR_FBC(dst_raster->ras_screen);
	    THC_PTR thc = SCR_THC(dst_raster->ras_screen);
	    Unsgn32 cur_thc_misc, buf1_visible;
	    
	    if (dst_raster->RAS_DOUBLE_BUFFERED &&
	        src_raster->RAS_DOUBLE_BUFFERED &&
	        ((src_raster->RAS_DB_SIBLING == dst_raster) ||
		 (src_raster == dst_raster)) &&
		(dst_offset.x == 0) && (dst_offset.y == 0))
	        {
/*	double buffer mode 1 not supported for xnews *
		  if (Get_Screen(dst_raster->ras_screen,SCR_DB_RAS_COUNT) == 1)
		    {
			* wait while flip pending *
			while(FBC_RD(fbc, fbc_MISC) & FBC_MISC_FLIP_PENDNG);
			buf1_visible =
				THC_RD(thc, fhc_CONFIG) & FHC_BUF_DISPLAYED;
			FBC_WAIT_WHILE_BUSY(fbc);
			FBC_SELECT_BUFFER(fbc, src_raster);
			if (src_raster->RAS_BUFFER == 0)
			  {
			    if (buf1_visible)
				FBC_ST(fbc, fbc_MISC, FBC_MISC_FLIP_VBUF);
			  }
			else
			  {
			    if (!buf1_visible)
				FBC_ST(fbc, fbc_MISC, FBC_MISC_FLIP_VBUF);
			  }
			while(FBC_RD(fbc, fbc_MISC) & FBC_MISC_FLIP_PENDNG);
			return;
		    }		    
*/		  if (Get_Screen(dst_raster->ras_screen,SCR_DB_RAS_COUNT) > 1)
		    {
	    	      vd_start = fbc->tec_LSC_VDS & 0x7FF;
	    	      line_count0 = 0;
	    	      line_count1 = 1;
	    	      wait_line = shape->SHAPE_YMAX - sh_dby;

		      fast_copy = ~0;
		      if ((wait_line >= 0) &&
			  (wait_line <
				(Sgn32)dst_raster->ras_screen->SCR_HEIGHT))
			      while ((line_count0 != line_count1)
				&& ((line_count0 - vd_start) < wait_line))
			        {
				  line_count0 = fbc->tec_LSC_LINECOUNT & 0x7FF;
				  line_count1 = fbc->tec_LSC_LINECOUNT & 0x7FF;
			        }    
		    } 
		}
	      else
		{
	    	  if ((dst_raster->RAS_DOUBLE_BUFFERED &&
	              (!src_raster->RAS_DOUBLE_BUFFERED)) ||
		      (src_raster->RAS_DOUBLE_BUFFERED &&
		      (!dst_raster->RAS_DOUBLE_BUFFERED)))
		    {
		      if (dst_raster->RAS_DOUBLE_BUFFERED)
			{
			  if (SCR_visible_buffer(dst_raster->ras_screen) !=
			      dst_raster->RAS_BUFFER)
				alt_bufs = 1;
			}
		      else
			{
			  if (SCR_visible_buffer(dst_raster->ras_screen) !=
			      src_raster->RAS_BUFFER)
				alt_bufs = 2;
			}
		    }	   
		}
	  }

	if ((!fast_copy) && (!alt_bufs) &&
	   (Get_Screen(dst_raster->ras_screen,SCR_DB_RAS_COUNT) > 0))
	   buf_num = 1;

other_buffer:

	line_count = dst_offset.y;
	increment = -line_count;

	if ((dst_raster->RAS_SMOOTH_SCROLL) && (dst_offset.y != 0))
	  {
	    if (dst_offset.y < 0) increment = 1;
	    else increment = -1;
	  }


	{
	Begin_Copy_Shape_Macros(src_raster, dst_raster);
	FBC_DEFAULT_CLIP(fbc, dst_raster);
	FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR8);
	FBC_ST_ROP(fbc, sh_fbc_blit_rop [
	    (Unsgn32) attrs->rop] | FBC_ROP_REG_OVERLAP);	    
	if (dst_raster->ras_screen->SCR_HAS_HDB)
	  {
	    if (fast_copy)
	      {
		if (src_raster->RAS_BUFFER == 1)
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY10);
		else
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY01);
	      }
	    else if (alt_bufs)
	      {
		if (alt_bufs == 1)
		  {
		    if (dst_raster->RAS_BUFFER == 0)
		        FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY10);
		    else
		        FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY01);
		  }
		else
		  {
		    if (src_raster->RAS_BUFFER == 0)
		        FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY01);
		    else
		        FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY10);
		  }
	      }
	    else
	      {
		if (buf_num == 1)
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_BUF1);
		else if (buf_num == 0)
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_BUF0);
		else
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_SNGL_BUF);
	      }
	  }

	first_sptr = Get_Shape(shape, shape_data);
	if (tb_draw_dir)
	  {
	    if (lr_draw_dir)		/* LFT_TO_RHT */
	      {
	        do
		  {
		    sptr = first_sptr;
		    while ((dst_left.y = *sptr++) != Y_EOL)
		      {
			dst_right.y = *sptr++;
			first_x_sptr = sptr;
			src.y = dst_left.y - line_count;
			dst_left.y -= (line_count + increment);
			dst_right.y -= (line_count + increment);
			while ((dst_left.x = *sptr++) != X_EOL)
			  {
			    dst_right.x = *(sptr++)-1;
			    src.x = dst_left.x - dst_offset.x;
			    Shape_Copy_Rect_CG6_to_CG6(src.x, src.y,
					    src.x + (dst_right.x - dst_left.x),
					    src.y + (dst_right.y - dst_left.y),
					    dst_left.x, dst_left.y,
					    dst_right.x, dst_right.y);
			  }
		      }
		    line_count += increment;
		    if (dst_offset.y < 0)
		      {
			if (line_count > 0) line_count = 0;
		      }
		    else
		      {
			if (line_count < 0) line_count = 0;
		      }
		  } while(line_count);
	      }
	    else
	      {				/* lr_draw_dir == RHT_TO_LFT */
	        do
		  {
		    sptr = first_sptr;
		    while ((dst_left.y = *sptr++) != Y_EOL)
		      {
			dst_right.y = *sptr++;
			first_x_sptr = sptr;
			src.y = dst_left.y - line_count;
			dst_left.y -= (line_count + increment);
			dst_right.y -= (line_count + increment);
/*
 * find right most X span for this Y range and step towards
 * left most x span.
 */
			while (*(++sptr) != X_EOL);
			last_x_sptr = sptr;
			while (sptr > first_x_sptr)
			  {			/* until start of X list */
			    dst_right.x = *(--sptr) - 1;
			    dst_left.x = *(--sptr);
			    src.x = dst_left.x - dst_offset.x;
			    Shape_Copy_Rect_CG6_to_CG6(src.x, src.y,
					    src.x + (dst_right.x - dst_left.x),
					    src.y + (dst_right.y - dst_left.y),
					    dst_left.x, dst_left.y,
					    dst_right.x, dst_right.y);
			  }
			sptr = ++last_x_sptr;	/* skip X_EOL */
		      }
		    line_count += increment;
		    if (dst_offset.y < 0)
		      {
			if (line_count > 0) line_count = 0;
		      }
		    else
		      {
			if (line_count < 0) line_count = 0;
		      }
		  } while(line_count);
	      }
	  }
	else				/* tb_draw_dir == BTM_TO_TOP */
	  {
	    ENTRY *save_sptr;
	    sptr = first_sptr;
	    while (*(++sptr) != Y_EOL);	/* traverse entire clip shape */
	    save_sptr = sptr;
	    if (lr_draw_dir == LFT_TO_RHT)
	      {
	        do
		  {
		    sptr = save_sptr;
		    while (sptr > first_sptr)
		      {			/* while > beginning of Y list */
			last_x_sptr = --sptr; /*point to X_EOL of this Y span*/
			while ((--sptr >= first_sptr) && (*sptr != X_EOL));
			dst_left.y = *(++sptr);
			dst_right.y = *(++sptr);
			src.y = dst_left.y - line_count;
			dst_left.y -= (line_count + increment);
			dst_right.y -= (line_count + increment);
			first_x_sptr = ++sptr;
			while (*sptr != X_EOL)
			  {			/* until end of X list */
			    dst_left.x = *(sptr++);
			    dst_right.x = *(sptr++) - 1;
			    src.x = dst_left.x - dst_offset.x;
			    Shape_Copy_Rect_CG6_to_CG6(src.x, src.y,
					    src.x + (dst_right.x - dst_left.x),
					    src.y + (dst_right.y - dst_left.y),
					    dst_left.x, dst_left.y,
					    dst_right.x, dst_right.y);
			  }
			sptr = first_x_sptr - 3;/* point to previous X_EOL */
		      }   
		    line_count += increment;
		    if (dst_offset.y < 0)
		      {
			if (line_count > 0) line_count = 0;
		      }
		    else
		      {
			if (line_count < 0) line_count = 0;
		      }
		  } while(line_count);
	      }
	    else
	      {			/* lr_draw_dir == RHT_TO_LFT */
		do
		  {
		    sptr = save_sptr;
		    while (sptr > first_sptr)
		      {			/* while > beginning of Y list */
			last_x_sptr = --sptr; /*point to X_EOL of this Y span*/
			while ((--sptr >= first_sptr) && (*sptr != X_EOL));
			dst_left.y = *(++sptr);
			dst_right.y = *(++sptr);
			src.y = dst_left.y - line_count;
			dst_left.y -= (line_count + increment);
			dst_right.y -= (line_count + increment);
			first_x_sptr = ++sptr;
			sptr = last_x_sptr;
			while (sptr > first_x_sptr)
			  {			/* while > start of X list */
			    dst_right.x = *(--sptr) - 1;
			    dst_left.x = *(--sptr);
			    src.x = dst_left.x - dst_offset.x;
			    Shape_Copy_Rect_CG6_to_CG6(src.x, src.y,
					    src.x + (dst_right.x - dst_left.x),
					    src.y + (dst_right.y - dst_left.y),
					    dst_left.x, dst_left.y,
					    dst_right.x, dst_right.y);
			  }
			sptr = first_x_sptr - 2;/* point to previous X_EOL */
		      }
		    line_count += increment;
		    if (dst_offset.y < 0)
		      {
			if (line_count > 0) line_count = 0;
		      }
		    else
		      {
			if (line_count < 0) line_count = 0;
		      }
		  } while(line_count);
	      }
	  }
	End_Copy_Shape_Macros(dst_raster);
	if (buf_num-- > 0)
	    goto other_buffer;
      }
  }


#ifdef SH_USER

void
sh_cg6_fast_copy(srcras, ctx, shape)
/*    --needs--			 */
	RASTER srcras;
	CONTEXT ctx;
	SHAPE	shape;
{
extern	Unsgn32	sh_fbc_blit_rop[];
	RASTER	dstras = ctx->CTX_RASTER;
FAST	SHAPE   dst_clip = &dstras->RAS_CLIP_AREA;
FAST	Sgn32   src_x, src_y, dst_x0, dst_y0, dst_x1, dst_y1;
	Sgn32	x, y;
	Sgn32	sh_sbx = srcras->ras_base.x;
	Sgn32	sh_sby = srcras->ras_base.y;
	Sgn32	sh_dbx = dstras->ras_base.x;
	Sgn32	sh_dby = dstras->ras_base.y;
	POINT_B2D 	dst_offset;		/* offset of src within dst */
	Sgn32	buf_num = -1;

	if (Clip_Raster(dstras, ctx))
	  {

	    FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(dstras->RAS_ORG.x);
	    FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(dstras->RAS_ORG.y);
	    x = lfloorfr(FB_pen.x); y = lfloorfr(FB_pen.y);
	    FB_pen.x -= fracti(srcras->RAS_ORG.x); /* subtract src raster */
	    FB_pen.y -= fracti(srcras->RAS_ORG.y);

	    if ((srcras->ras_screen != dstras->ras_screen) &&
		(srcras->ras_screen->SCR_PHYS_DEV >= SCR_DEV_CG6))
		Dispatch_Raster(srcras, 0, -1);

	    shape->SHAPE_XMIN += x;
	    if (shape->SHAPE_XMIN < dst_clip->SHAPE_XMIN)
	        shape->SHAPE_XMIN = dst_clip->SHAPE_XMIN;
	    shape->SHAPE_XMAX += x;
	    if (shape->SHAPE_XMAX > dst_clip->SHAPE_XMAX)
	        shape->SHAPE_XMAX = dst_clip->SHAPE_XMAX;
	    if (shape->SHAPE_XMAX < shape->SHAPE_XMIN)
	        return;
	    shape->SHAPE_YMIN += y;
	    if (shape->SHAPE_YMIN < dst_clip->SHAPE_YMIN)
	        shape->SHAPE_YMIN = dst_clip->SHAPE_YMIN;
	    shape->SHAPE_YMAX += y;
	    if (shape->SHAPE_YMAX > dst_clip->SHAPE_YMAX)
	        shape->SHAPE_YMAX = dst_clip->SHAPE_YMAX;
	    if (shape->SHAPE_YMAX < shape->SHAPE_YMIN)
	        return;


	    if (ctx->CTX_PLANE_ENABLE == 0)
	        return;

	    dst_offset.x = lfloorfr(FB_pen.x);
	    dst_offset.y = lfloorfr(FB_pen.y);

	    dst_y0 = shape->SHAPE_YMIN - sh_dby;
	    dst_y1 = shape->SHAPE_YMAX - 1 - sh_dby;		
	    src_y = shape->SHAPE_YMIN - dst_offset.y - sh_sby;
	    dst_x0 = shape->SHAPE_XMIN - sh_dbx;
	    dst_x1 = shape->SHAPE_XMAX - 1 - sh_dbx;
	    src_x = shape->SHAPE_XMIN - dst_offset.x - sh_sbx;

	    if (srcras->ras_screen == dstras->ras_screen)
	      {
FAST		FBC_PTR fbc = SCR_FBC(dstras->ras_screen);
FAST		Sgn32   *blitp = (Sgn32 *)&fbc->fbc_X0;
FAST		Sgn32   *statp = &fbc->fbc_BLITSTATUS;
FAST		Sgn32   status;

	        if (Get_Screen(dstras->ras_screen,SCR_DB_RAS_COUNT) > 0)
	            buf_num = 1;

        	FBC_WAIT_WHILE_BUSY(fbc);
		FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
		FBC_DEFAULT_CLIP(fbc, dstras);
		FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR8);
		FBC_ST_ROP(fbc, sh_fbc_blit_rop [
		    (Unsgn32) ctx->CTX_ROP] | FBC_ROP_REG_OVERLAP);	    

		blitp[0] = src_x;
		blitp[1] = src_y;
		blitp[4] = src_x + (dst_x1 - dst_x0);
		blitp[5] = src_y + (dst_y1 - dst_y0);
		blitp[8] = dst_x0;
		blitp[9] = dst_y0;
		blitp[12] = dst_x1;
		blitp[13] = dst_y1;

other_buffer:
		if (dstras->ras_screen->SCR_HAS_HDB)
		  {
			if (buf_num == 1)
			    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_BUF1);
			else if (buf_num == 0)
			    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_BUF0);
			else
			    FBC_ST(fbc, fbc_MISC, FBC_MISC_SNGL_BUF);
		  }

		status = *statp;
		while (status & FBC_DRAW_STATUS_FULL)
		    status = *statp;
		
		if (buf_num-- > 0) {
		while (status & FBC_DRAW_STATUS_BUSY)
		    status = *statp;
	    	    goto other_buffer;
		}

		return;
	      }

	    if (srcras->ras_depth_index == RAS_DEPTH_1)
	      {

	        FB_col = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
	        FB_bcol =
		    APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));

	    	FB_rop = ctx->CTX_ROP;
	    	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);

	    	FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dstras->ras_screen, SCR_COPY_FUN))
			[FB_disp];
		
	        RenderCopy(dstras, FB_attrs, shape, srcras, &FB_pen);

		return;
	      }

	    /* scrras->ras_screen != dstras->ras_screen */

	      {
FAST		FBC_PTR fbc = SCR_FBC(dstras->ras_screen);
FAST		Unsgn32 *fontp = &fbc->fbc_FONT;
FAST		Unsgn8	*sh_src_data, *nxt_src_data;
FAST		Sgn32	odd_cnt, dcnt, cnt;
		Unsgn8	*src_y_adr;
FAST		Sgn32	height = dst_y1 - dst_y0 + 1;
		Sgn32	width = dst_x1 - dst_x0 + 1;
		Unsgn32	slb = (Unsgn32)(srcras->RAS_LINEBYTES);

		dst_y1 += 1;

		src_y_adr = (Unsgn8 *)((Unsgn32)(srcras->RAS_DATA)
			    + (Unsgn32)((Unsgn16)src_y
			    * (Unsgn16)srcras->RAS_LINEBYTES));

		sh_src_data = (Unsgn8 *) ((Unsgn32)src_y_adr
			    + (Unsgn32)src_x);

		if (srcras->ras_depth_index != RAS_DEPTH_8)
		    return;

        	FBC_WAIT_WHILE_BUSY(fbc);
		FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
		FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR8);
		FBC_SELECT_BUFFER(fbc, dstras);
		FBC_ST_ROP(fbc, sh_fbc_blit_rop [
		    (Unsgn32) ctx->CTX_ROP] | FBC_ROP_REG_OVERLAP);	    

		FBC_ST (fbc, fbc_AUTOINCY, 0);
		FBC_ST (fbc, fbc_AUTOINCX, 4);

		FBC_ST (fbc, fbc_CLIPMINX, dst_x0);
		FBC_ST (fbc, fbc_CLIPMINY, dst_y0);
		FBC_ST (fbc, fbc_CLIPMAXX, dst_x1);
		FBC_ST (fbc, fbc_CLIPMAXY, dst_y1);

		odd_cnt = ((Unsgn32) sh_src_data) & 3L;
		if (odd_cnt)
		  {
		    sh_src_data = (Unsgn8 *) ((Unsgn32)sh_src_data & ~3L);
		    dst_x0 -= odd_cnt;
		    dst_x1 = dst_x0 + 3;
		  }
		else
		  {
		    dst_x1 = dst_x0 + 3;
		  }
		cnt = odd_cnt + width;

		while (height--)
		  {
		    FAST Unsgn32 p0, p1;
		    nxt_src_data = (Unsgn8 *) ((Unsgn32)sh_src_data + slb);
		    FBC_ST (fbc, fbc_Y0, dst_y0++);
		    FBC_ST (fbc, fbc_X0, dst_x0);
		    FBC_ST (fbc, fbc_X1, dst_x1);
		    dcnt = cnt;

		    while (dcnt >= 16)
		      {
			p0 = *(Unsgn32 *)sh_src_data;
			p1 = *((Unsgn32 *)sh_src_data + 1);
			*fontp = p0;
			p0 = *((Unsgn32 *)sh_src_data + 2);
			*fontp = p1;
			p1 = *((Unsgn32 *)sh_src_data + 3);
			*fontp = p0;
			sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 4);
			*fontp = p1;
			dcnt -= 16;
		      }

		    while (dcnt > 0)
		      {
			p0 = *(Unsgn32 *)sh_src_data;
			*fontp = p0;
			sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);
			dcnt -= 4;
		      }
		    sh_src_data = nxt_src_data;
		  }
	      }
	  }
}

#endif /* SH_USER */


