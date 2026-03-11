#ident "@(#)cg12_16bitCpS.c	1.10 91/08/29 SHAPES/CG12 SMI"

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

#ifndef	SH_NO_CG12

#ifndef	ROP_DRAW
#define	ROP_DRAW
#endif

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

/****
 *
 * COPY_SHAPE(dst_raster, attrs, shape, src_raster, offset)
 *
 * Copy the specified source raster onto specified destination raster
 * clipped by the specified shape with an offset relative to the
 * origin of the destination raster.
 *
 * STRUCTURE:
 * -- check input params, setup local vars, deal with cursor
 * -- if screen to screen then
 *     -- determine direction of operation
 *     -- initialize gp3 data
 *     -- if (top to bottom)
 *           -- if (left to right)
 *                 parse rectangles and call gp3_copyrect
 *           -- else if (right to left)
 *                 parse rectangles and call gp3_copyrect
 *     -- else if (bottom to top)
 *           -- if (left to right)
 *                 parse rectangles and call gp3_copyrect
 *           -- else if (right to left)
 *                 parse rectangles and call gp3_copyrect
 * -- else not screen to screen so do through mem
 *
 ****/
sh_cg12_ZBUF_CPRS(dst_raster, attrs, shape, src_raster, offset)
/*    --needs--				 */
	RASTER		dst_raster;	/* Destination raster */
	FBATTR		*attrs;         /* rendering attributes */ 
      	SHAPE   	shape;		/* Destination clip shape */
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
	Sgn16		dst_base_x = dst_raster->ras_base.x;
	Sgn16		dst_base_y = dst_raster->ras_base.y;
	Sgn16		src_base_x = src_raster->ras_base.x;
	Sgn16		src_base_y = src_raster->ras_base.y;
	Unsgn32		size_x, size_y;

        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return;
	sptr = (ENTRY *) shape;

	if (!attrs->plane_enable) return;

 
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
FAST	    Sgn32	n;

FAST	    Unsgn32	mask = attrs->plane_enable &
			       dst_raster->ras_screen->SCR_MAX_PLANE_MASK;

  

	    first_sptr = sptr = Get_Shape(shape, shape_data);

#ifdef	EGRET_ACCELERATION
	    if (src_raster->ras_screen == dst_raster->ras_screen)
	      {
		FAST Sgn32 x,y,dx,dy;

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

		/* 
		 * set up initial dx and dy 
		 * Note, these are really dw and dh in GP3 terms
		 */

		dx = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
		dy = shape->SHAPE_YMAX - shape->SHAPE_YMIN;

		/* set up information for gp3 calls */

		gp3_load_context(attrs);
		gp3_alloc(1);

		/*
		 * consider 4 cases:
		 * top to bottom and left to right
		 * top to bottom and right to left
		 * bottom to top and left to right
		 * bottom to top and right to left
		 *
		 */

		/*first_sptr = sptr = Get_Shape(shape, shape_data);*/

		if (tb_draw_dir) 
		  {
		    /* 
		     * parse rects of shape from TOP to BOTTOM, LEFT to RIGHT
		     */
		    if (lr_draw_dir)
		      {
			while ((y = *sptr++) != Y_EOL)
			  {
			    dy = *sptr++ -y;
			    while ((x = *sptr++) != X_EOL)
			      {
				dx = *(sptr++) -x;
 				gp3_copyrect(x-dst_offset.x,y-dst_offset.y,
					     x,y,dx,dy);
			      }
			  }
		      } else
			/* 
			 * parse rects of shape from TOP to BOTTOM RIGHT to LEFT
			 */
			{ 
			  while ((y = *sptr++) != Y_EOL)
			    {
			      dy = *sptr++ - y;
			      
			      /* -> first X span */
			      first_x_sptr = sptr;    
			      
			      /* find rightmost X span */
			      while (*(++sptr) != X_EOL) ; 
			      
			      last_x_sptr = sptr + 1;
			      
			      /* til start of X list */
			      while (sptr > first_x_sptr) 
				{
				  dx = *(--sptr);
				  x = *(--sptr);
				  dx -= x;
				  gp3_copyrect(x-dst_offset.x,y-dst_offset.y,
					       x,y,dx,dy);
				}
			      sptr = last_x_sptr;      /* -> next Y span */
			    }
			}
		  } else if (lr_draw_dir) 
		    /* 
		     * parse rects of shape from BOTTOM to TOP, LEFT to RIGHT
		     */
		    {
		      /* -> first Y span */
		      first_sptr = sptr;        

		      /* traverse entire clip shape */
		      while (*(++sptr) != Y_EOL);    

		      /* while > beginning of Y list */
		      while (sptr > first_sptr)    
			{
			  /* point to X_EOL of this Y span */
			  last_x_sptr = --sptr;    

			  while ((--sptr >= first_sptr) && (*sptr != X_EOL)) ;
			  y = *++sptr;
			  dy = *++sptr - y;
			  first_x_sptr = ++sptr;
			  while ((x = *sptr++) != X_EOL)
			    {
			      dx = *(sptr++) - x;
			      gp3_copyrect(x-dst_offset.x,y-dst_offset.y,
					   x,y,dx,dy);
			    }
			  sptr = first_x_sptr - 3;    /* previous X_EOL */
			}
		    } else 
		      /*
		       * Parse rects of shape from BOTTOM to TOP, RIGHT to LEFT
		       */
		      /* -> first Y span */
		      {
			first_sptr = sptr;        
			/* traverse entire clip shape */
			while (*(++sptr) != Y_EOL);    
			/* while > beginning of Y list */
			while (sptr > first_sptr)    
			  {
			    /* point to X_EOL of this Y span */
			    last_x_sptr = --sptr;    
			    while ((--sptr >= first_sptr) && (*sptr != X_EOL)) ;

			    y = *(++sptr);
			    dy = *(++sptr) - y;
			    first_x_sptr = ++sptr;
			    sptr = last_x_sptr;

			    /* while > X list strt*/
			    while (sptr > first_x_sptr)    
			      {
				dx = *(--sptr) ;
				x = *(--sptr);
				dx -= x;
				gp3_copyrect(x-dst_offset.x,y-dst_offset.y,
					     x,y,dx,dy);
			      }

			    /* previous X_EOL */
			    sptr = first_x_sptr - 2;    
			  }
		      }
		cg12_flush_gp(1);
		gp3_sync();
		return;
	      } else
#endif	/* EGRET_ACCELERATION */

	      if (tb_draw_dir)
		/*
		 * not a screen to screen operation, so use dumb framebuffer
		 */
		{
		  dlb = dst_linebytes;
		  slb = src_linebytes;
		  while ((dst_left.y = dst_right.y = *sptr++) != Y_EOL)
		    {
		      last_y = *sptr++;
		      src.y = dst_left.y - dst_offset.y;
		      if (++dst_frst_y == dst_left.y)
			{
			  dst_y_adr = (Unsgn8 *)(dst_y_adr + dst_linebytes);
			  src_y_adr = (Unsgn8 *)(src_y_adr + src_linebytes);
			}
		      else
			{
			  dst_frst_y = dst_left.y;
			  dst_y_adr = (Unsgn8 *)((dst_raster->RAS_DATA)
						 + ((dst_left.y - dst_base_y) 
						    * dst_linebytes));
			  src_y_adr = (Unsgn8 *)((src_raster->RAS_DATA)
						 + ((src.y - src_base_y) 
						    *  src_linebytes));
			}
		      first_x_sptr = sptr;
		      if (lr_draw_dir)
			{
			nxtrct_TBLR: if ((dst_left.x = *sptr++) != X_EOL)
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
			  /* til strt of X list */
			nxtrct_TBRL:  if (sptr > first_x_sptr)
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
			  dst_y_adr = (Unsgn8 *)(dst_y_adr + dst_linebytes);
			  src_y_adr = (Unsgn8 *)(src_y_adr + src_linebytes);
			}
		      else
			{
			  dst_frst_y = dst_left.y;
			  dst_y_adr = (Unsgn8 *)((dst_raster->RAS_DATA)
						 + ((dst_left.y - dst_base_y) 
						    *  dst_linebytes));
			  src_y_adr = (Unsgn8 *)((src_raster->RAS_DATA)
						 + ((src.y - src_base_y) 
						    * src_linebytes));
			}
		      first_x_sptr = ++sptr;
		      if (lr_draw_dir)
			{
			  /* until end of X list */
			nxtrct_BTLR: if (*sptr != X_EOL) 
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
			  /* while > X list strt*/
			nxtrct_BTRL:		if (sptr > first_x_sptr) 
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
	    dst_lft_adr = (Unsgn8 *) (dst_y_adr
				      + ((dst_left.x - dst_base_x) << 1));
	    dst_rht_adr = (Unsgn8 *)(dst_y_adr
				     + ((dst_right.x - dst_base_x) << 1));
	    src_strt_adr = (Unsgn8 *)(src_y_adr
				      + ((src.x - src_base_x) << 1));
	    {
	      FAST		Unsgn16	*src_int,*dst_lft_int,*dst_rht_int;
	      
	      if (lr_draw_dir)	/* if copying left to right */
		{
		  while (--n >= 0)
		    {
		      src_int = (Unsgn16 *) src_strt_adr;
		      dst_lft_int = (Unsgn16 *) dst_lft_adr;
		      dst_rht_int = (Unsgn16 *) dst_rht_adr;
		      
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
		      src_int = (Unsgn16 *) src_strt_adr;
		      dst_lft_int = (Unsgn16 *) dst_lft_adr;
		      dst_rht_int = (Unsgn16 *) dst_rht_adr;
		      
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
#endif	/* !SH_NO_CG12 */
