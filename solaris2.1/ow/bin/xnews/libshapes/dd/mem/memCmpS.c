#ident "@(#)memCmpS.c	1.6 91/07/25 LIBSHAPES_DD_MEM SMI"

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
 * Compresses Rasters for antialiasing.
 *
 */

#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_draw.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"

static	Unsgn32	sh_cmp_tbl[16] =
		{ 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4};

#ifdef NEWSHAPE
#undef floorfr
#define floorfr(x) ((int)(x))
#endif

#define SRC_MASK  0x0000000F

/****
 *
 * Compress_Raster(srcras, ctx, shift)
 *
 * The destination raster should have been cleared to 0's before calling
 * this routine.
 *
 ****/
void
sh_compress_raster(src_raster, ctx, shift)
/*    --needs--			 */
FAST	RASTER src_raster;
FAST	CONTEXT ctx;
	Unsgn32	shift;
{
FAST	RASTER		dstras = ctx->CTX_RASTER;
        /* these points are used for integer coordinates  not fracts */
	POINT_BI2D 	src, pen;
	POINT_BI2D 	dst_left, dst_right;
	Sgn32		dst_base_x = dstras->ras_base.x;
	Sgn32		dst_base_y = dstras->ras_base.y;
	Sgn32		src_base_x = src_raster->ras_base.x;
	Sgn32		src_base_y = src_raster->ras_base.y;
	Sgn32		dly;
	SHAPE		srcshape, t1, tshape;
extern	SHAPE		sh_shape_temp, sh_shape_temp1;
	ENTRY		*sptr;

	Lock_Cursor;
	if ((src_raster->ras_depth_index != RAS_DEPTH_1) ||
	     ! Clip_Raster(dstras, ctx))
	   {
	    Unlock_Cursor;
	    return;
	   }
	{
	Unsgn32	dst_linebytes = dstras->RAS_LINEBYTES;
	Unsgn32	src_linebytes = src_raster->RAS_LINEBYTES;
	Unsgn8	*dst_y_adr, *src_y_adr;
	Unsgn8	*dst_lft_adr, *dst_rht_adr, *src_strt_adr;
	Unsgn8	src_strt_skew, src_skew;

	assert((dst_linebytes & 3) == 0);
	assert((src_linebytes & 3) == 0);

	pen.x = floorfr(ctx->CTX_RASTER_PEN.x) + dstras->RAS_ORG.x;
	pen.y = floorfr(ctx->CTX_RASTER_PEN.y) + dstras->RAS_ORG.y;

	if (!(srcshape = Box_Shape(sh_shape_temp, pen.x, pen.y,
		Get_Raster(src_raster, RAS_WIDTH) >> RAS_AA_SHIFT,
		Get_Raster(src_raster, RAS_HEIGHT)>> RAS_AA_SHIFT)))
	{
	  wg_unlock(src_raster);
	  wg_unlock(dstras);
	  Unlock_Cursor;
	  return;
	}
	tshape = Intersect_Shape(srcshape, &(dstras->ras_clip_shape),
		sh_shape_temp1);
	if (!tshape || Get_Shape(tshape, SHAPE_EMPTY))
	{
	  wg_unlock(src_raster);
	  wg_unlock(dstras);
	  Unlock_Cursor;
	  return;
	}
	{
	/* Clear intersect area */
	FB_rop = CTX_ROP_DRAW;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_col = 0;
	FB_rnd_shape = ((RND_FUNC **)
	    Get_Screen(dstras->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape] [0];
	RenderShape(dstras, FB_attrs, tshape);
	}
	pen.x -= src_raster->RAS_ORG.x;
	pen.y -= src_raster->RAS_ORG.y;

        {
FAST	Unsgn8	*dst_lft;
FAST	Unsgn32	*src_int;
FAST	Unsgn32	src_pxls;
FAST	Sgn32	x_count, y_count;
FAST	Sgn32	dst_count;
FAST	Unsgn8	dst_pxl;
FAST	Sgn32	right_shift, rt_shift;
	Sgn32	save_count;

	sptr = Get_Shape(tshape, shape_data);

	while ((dly = *sptr++) != Y_EOL)
	{
	    dst_right.y = *sptr++ ;
	    dst_y_adr = (Unsgn8 *)((Unsgn32)(dstras->RAS_DATA)
		+ (Unsgn32)((Unsgn16)(dly - dst_base_y)
		* (Unsgn16) dst_linebytes));

	    while ( (dst_left.x = *sptr++) != X_EOL)
	    {
		dst_right.x = *sptr++;
		dst_count = dst_right.x - dst_left.x;
		src.x = (dst_left.x - pen.x) << RAS_AA_SHIFT;
		dst_left.y = dly-1;
		dst_lft_adr = (Unsgn8 *)((Unsgn32) dst_y_adr
			+ dst_left.x - dst_base_x);
		rt_shift = 28 - (src.x & 0x1F);
		while(++dst_left.y < dst_right.y)
	 	{
		    src.y = (dst_left.y - pen.y) << RAS_AA_SHIFT;
		    src_y_adr = (Unsgn8 *)
			((Unsgn32)(src_raster-> RAS_DATA)
			+ (Unsgn32)((Unsgn16)(src.y - src_base_y)
			* (Unsgn16) src_linebytes));
		    y_count = RAS_AA_SCALE;
		    while (--y_count >= 0)
		    {
			src_strt_adr = (Unsgn8 *)((Unsgn32) src_y_adr
				+ ((src.x - src_base_x) >> 3));
			src_int=(Unsgn32 *)((Unsgn32)src_strt_adr & ~3L);
			right_shift = rt_shift;
			dst_lft = dst_lft_adr;
			src_pxls = *src_int++;
			x_count = dst_count;
			while (--x_count >= 0)
			{
			   dst_pxl = sh_cmp_tbl[(src_pxls >> right_shift)
				& SRC_MASK] << shift;
			   if ((right_shift -= 4) < 0)
			   {
				src_pxls = *src_int++;
				right_shift = 28;
			   }
			   *dst_lft++ += dst_pxl;
			}
			src_y_adr += src_linebytes;
		    } /* y_count */
		    dst_lft_adr += dst_linebytes;
		}
	    }
	}  /* Y_EOL */
        }
	}
	Unlock_Cursor;
}

