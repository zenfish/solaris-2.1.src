#ident "@(#)cg6FlS.c	23.5 92/07/24 SHAPES/CG6 SMI"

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



#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/shape.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ras.h"
#include "rasRop.h"
#include "ras_mac.h"

/****
 *
 * COLOR_SHAPE(dst_raster, attrs, shape)
 * Fill the given shape in the specified cg6 raster.
 *
 ****/
COLOR_SHAPE(dst_raster, attrs, shape)
/*    --needs--			 */
	RASTER	dst_raster;
	FBATTR	*attrs;         /* rendering attributes */ 
	SHAPE	shape;
{
	FAST	ENTRY	*sptr, x_min, x_max;
	FAST	ENTRY	y_max, y_min;

        if (!shape || Get_Shape(shape, SHAPE_EMPTY)) return (~NULL);
	sptr = (ENTRY *) shape;

	/* if cursor needs to be removed, do it */
    	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
				   shape->SHAPE_XMIN, shape->SHAPE_XMAX);

	Begin_Color_Shape_Macros (dst_raster);

        sptr = Get_Shape(shape, shape_data);

/*
 *	Note that fbc is in non overlap mode so rightmost pixel
 *	and bottom most scanline of each shape element is not
 *	rendered by convention.
 */
	while ((y_min = *sptr++) != Y_EOL)
	  {
	    y_max = *sptr++;
	    x_min = *sptr++;
	    x_max = *sptr++;
	    Shape_Fill_Rect (x_min, y_min, x_max, y_max);
	    while ((x_min = *sptr++) != X_EOL)
	      {
		x_max = *sptr++;
		Shape_Fill_Nxt_Rect (x_min, x_max);
	      }
	  }

	End_Color_Shape_Macros (dst_raster);

	return (~NULL);

}	/* eofn COLOR_SHAPE */

#ifdef SH_USER

/* MAXS is somewhat arbitary, take 7000 just in case for antialiasing, 1600*4 */
#define MAXL (2^14)
#define MAXS 7000

void
sh_cg6_fill_rects(ctx, rects, count, offset)
FAST	CONTEXT ctx;		/* context to display in */
	Sgn16   *rects;		/* rectangle list */
	Unsgn32	count;		/* if rectlist, rectangle count */
	Sgn32	offset;		/* border offset */
{
extern	Unsgn32	sh_fbc_fcol_rop[];
FAST	RASTER	ras = ctx->CTX_RASTER;
FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);

	if (!Clip_Raster(ras, ctx))		/* validate clip */
	  return;

	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FBC_WAIT_WHILE_BUSY(fbc);
	FBC_ST_RASOFFX(fbc, 0);
	FBC_ST_RASOFFY(fbc, 0);
	FBC_SELECT_BUFFER(fbc, ras);
	FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
	FBC_ST_FCOLOR(fbc, FB_col);
	FBC_ST_ROP(fbc, FBC_ROP_REG_NO_OVERLAP |
	    sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);

	{
	    FAST Sgn16 *rect_list = rects;
	    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    FAST Sgn32 *rectp = (Sgn32 *)&fbc->fbc_IRECTABSX;
	    FAST Sgn32 status, x, y;
	    FAST Sgn32 i = count;
	    FAST Unsgn32 w, h;
		 Sgn16 rbx = ras->ras_base.x;
		 Sgn16 rby = ras->ras_base.y;


	    x = Get_Raster(ras, RAS_XORG) + offset;
	    y = Get_Raster(ras, RAS_YORG) + offset;
	    FBC_ST_RASOFFXY(fbc, x - rbx, y - rby);
	    FBC_ST(fbc, fbc_CLIPMINY,ras->ras_clip_shape.SHAPE_YMIN-rby);
	    FBC_ST(fbc, fbc_CLIPMAXY,ras->ras_clip_shape.SHAPE_YMAX-1-rby);
	    FBC_ST(fbc, fbc_CLIPMINX,ras->ras_clip_shape.SHAPE_XMIN-rbx);
	    FBC_ST(fbc, fbc_CLIPMAXX,ras->ras_clip_shape.SHAPE_XMAX-1-rbx);

	    --i;
	    y = rect_list[1];
	    x = rect_list[0];
	    h = (Unsgn32) *( (Unsgn16 *)(rect_list+3));
	    w = (Unsgn32) *( (Unsgn16 *)(rect_list+2));
	    rect_list += 4;
	    do 
	      {
		do
		  {
		    rectp[1] = y;
		    rectp[0] = x;
		    rectp[5] = h;
		    rectp[4] = w;
	    	    y = rect_list[1];
	    	    x = rect_list[0];
	    	    h = (Unsgn32) *( (Unsgn16 *)(rect_list+3));
	    	    w = (Unsgn32) *( (Unsgn16 *)(rect_list+2));
		    --i;
		    rect_list += 4;
		    status = *statp;
		  } while ((status | i) >= 0);
		while (status & FBC_DRAW_STATUS_FULL)
		    status = *statp;
		/* exception occured */

		if (status < 0)
		  {
		    rect_list -= 8;
	    	    y = rect_list[1];
	    	    x = rect_list[0];
	    	    h = (Unsgn32) *( (Unsgn16 *)(rect_list+3));
	    	    w = (Unsgn32) *( (Unsgn16 *)(rect_list+2));
		    if (x < -MAXL)
		      {
			w += x;
			x = 0;
		      }
		    if (y < -MAXL)
		      {
			h += y;
			y = 0;
		      }
		    if (w > MAXL)
		      {
			if (x < 0)
			  {
			    w += x;
			    x = 0;
			  }
			if (w > MAXS) w = MAXS;
		      }
		    if (h > MAXL)
		      {
			if (y < 0)
			  {
			    h += y;
			    y = 0;
			  }
			if (h > MAXS) h = MAXS;
		      }
		    rectp[1] = y;
		    rectp[0] = x;
		    rectp[5] = h;
		    rectp[4] = w;
		    status = *statp;
		    while (status & FBC_DRAW_STATUS_FULL)
			status = *statp;
		    rect_list += 4;
	    	    y = rect_list[1];
	    	    x = rect_list[0];
	    	    h = (Unsgn32) *( (Unsgn16 *)(rect_list+3));
	    	    w = (Unsgn32) *( (Unsgn16 *)(rect_list+2));
		    rect_list += 4;
		  }
	      } while (i >= 0);
	}
}

#endif SH_USER



