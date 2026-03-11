#ident "@(#)cg12Util.c	1.13 91/12/20 SHAPES/CG12 SMI"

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

#ifndef SH_NO_CG12

#include <sys/types.h>
#include <pixrect/pixrect.h>
#include <pixrect/cg12_var.h>
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_SHAPE.h"
#include "di/sh_SCR.h"
#include "di/path.h"
#include "di/shape.h"
#include "di/cmap.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"

/*  FLRS - fill shade with solid color */

/*
 * the number of parameters and performance issues indicate this should
 * be a macro rather than a subroutine (although it is rather excessive)
 */
#define	CG12_FILL_RECT_NO_CLIP						\
    {									\
	/*								\
	 * don't accelerate if the rop does not perform a		\
	 * read-modify-write and we are writing a single raster		\
	 * line or both	dimensions are less than 16.			\
	 */								\
	if ((attrs->rop == CTX_ROP_DRAW) &&				\
	    ((dy == 1) || (((dx < 16) && (dy < 16)))))			\
	{								\
	    extern struct cg12_ctl_sp *cg12_ctl;			\
	    register int        lb;					\
									\
	    switch (dst_raster->RAS_DEPTH)				\
	    {								\
		case 4:							\
		case 8:							\
		    lb = dst_raster->ras_screen->SCR_LINEBYTES;		\
		    cg12_ctl->dpu.pln_wr_msk_host =			\
			    (attrs->plane_enable |			\
			    attrs->plane_enable << 8 |			\
			    attrs->plane_enable << 16 |			\
			    attrs->plane_enable << 24);			\
		    sh_fillrect_mem8((char *)				\
			(dst_raster->ras_screen->SCR_RAS_START +	\
			    x_min + y_min * lb),			\
			(color | color<<8 | color<<16 | color<<24),	\
			dx, dy, lb);					\
		    break;						\
									\
		case 24:						\
		case 32:						\
		    {							\
			int                *fb, x_cnt, y_cnt;		\
									\
			/* keep multiplication out of the loops */	\
			cg12_ctl->dpu.pln_wr_msk_host =			\
				attrs->plane_enable;			\
			lb = dst_raster->ras_screen->SCR_LINEBYTES /	\
			    sizeof(int);				\
			fb = (int *)					\
			    dst_raster->ras_screen->SCR_RAS_START	\
			    + x_min + dx + (y_min - 1) * lb;		\
			for (y_cnt = dy; y_cnt; y_cnt--)		\
			{						\
			    fb += lb - dx;				\
			    for (x_cnt = dx; x_cnt; x_cnt--)		\
				*fb++ = color;				\
			}						\
		    }							\
	    }								\
	}								\
	else								\
	{								\
	    if (first_time)						\
	    {								\
		first_time = 0;						\
		/* Set context attributes in eg_ctx. */			\
		attrs->plane_enable &=					\
		    dst_raster->ras_screen->SCR_MAX_PLANE_MASK;		\
		gp3_load_context(attrs);				\
		gp3_alloc(1);						\
	    }								\
	    gp3_fillrect(x_min, y_min, dx, dy);				\
	}								\
    }

/*
 * the following clip could be used with the CG12_FILL_RECT macro if
 * desired but in theory, isn't necessary?!?!?  x11perf -ellipse10
 * generates a case in which the shapes list contains a shape that
 * doesn't fit the shape bounds.
 */
#ifdef	WANT_CLIP
#define	CG12_FILL_RECT							\
    /* clip to the shape bounds */					\
    if (xmin < shape->SHAPE_XMIN)					\
	xmin = shape->SHAPE_XMIN;					\
    if ((xmin + dx) > shape->SHAPE_XMAX)				\
	dx = shape->SHAPE_XMAX - xmin;					\
    if (ymin < shape->SHAPE_YMIN)					\
	ymin = shape->SHAPE_YMIN;					\
    if ((ymin + dy) > shape->SHAPE_YMAX)				\
	dy = shape->SHAPE_YMAX - ymin;					\
    if (dx > 0 && dy > 0)						\
	CG12_FILL_RECT_NO_CLIP
#else
#define	CG12_FILL_RECT	CG12_FILL_RECT_NO_CLIP
#endif

sh_cg12_FLRS(dst_raster, attrs, shape)
/* --needs-- */
RASTER              dst_raster;
FAST FBATTR        *attrs;	/* rendering attributes (in GP context) */
SHAPE               shape;
{
    /*    --calls--			 */
    local int           gp3_fillrect();

    /*    --uses--			 */
    FAST ENTRY         *sptr;
    FAST ENTRY          x_min, dx;
    FAST ENTRY          y_min, dy;
    register int        first_time, color;

    /* if nothing to do, then don't do it */
    if (!shape || Get_Shape(shape, SHAPE_EMPTY))
	return (~NULL);

    /* if cursor needs to be removed, do it */
    CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
	shape->SHAPE_XMIN, shape->SHAPE_XMAX);

    first_time = 1;
    color = attrs->col;

    sptr = Get_Shape(shape, shape_data);
    while ((y_min = *sptr++) != Y_EOL)
    {
	dy = *sptr++ - y_min;
	x_min = *sptr++;
	dx = *sptr++ - x_min;

	CG12_FILL_RECT;

	while ((x_min = *sptr++) != X_EOL)
	{
	    dx = *sptr++ - x_min;
	    CG12_FILL_RECT;
	}
    }
    if (!first_time)
    {
	cg12_flush_gp(1);
	gp3_sync();
    }
    return (~NULL);
}

#ifdef	EGRET_ACCELERATION_STIPPLE
sh_cg12_STRS(dst_raster, attrs, shape)
/*    --needs--			 */
RASTER              dst_raster;
FAST FBATTR        *attrs;	/* rendering attributes (in GP context) */
SHAPE               shape;
{
    /*    --calls--			 */
    local int           gp3_fillrect();

    /*    --uses--			 */
    FAST ENTRY         *sptr;
    FAST ENTRY          x_min, dx;
    FAST ENTRY          y_min, dy;
    FAST ENTRY          y;
    RASTER              fill_raster = attrs->fill_raster;
    int                 x1, x2, y1, y2, n;

    /* if cursor needs to be removed, do it */
    if (!shape || Get_Shape(shape, SHAPE_EMPTY))
	return (~NULL);
    CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
	shape->SHAPE_XMIN, shape->SHAPE_XMAX);

    /* Set context attributes in eg_ctx. */

#ifdef GPSI_DEBUG
    printf(" sh_cg12_STRS(rop=%d color=%x)\n", attrs->rop, attrs->col);
#endif

    attrs->plane_enable &= dst_raster->ras_screen->SCR_MAX_PLANE_MASK;
    gp3_load_context(attrs);
    gp3_alloc(1);
    sptr = Get_Shape(shape, shape_data);

    while ((y_min = *sptr++) != Y_EOL)
    {
	dy = *sptr++ - y_min;
	x_min = *sptr++;
	dx = *sptr++ - x_min;
	gp3_fillrect(x_min, y_min, dx, dy);
	while ((x_min = *sptr++) != X_EOL)
	{
	    dx = *sptr++ - x_min;
	    gp3_fillrect(x_min, y_min, dx, dy);
	}
    }

    cg12_flush_gp(1);
    gp3_sync();
    return (~NULL);
}
#endif					/* EGRET_ACCELERATION_STIPPLE */

#ifdef	EGRET_ACCELERATION_LINES
/****
 *
 * sh_cg12_L2Ds(ras, p)
 * Draw thin, solid vector using GP. First endpoint is pen position,
 * second endpoint is argument.
 * The vectors are untransformed, in screen coordinates.
 *
 * notes:
 *
 * 1) For each Y pair
 * 3)   For each X pair
 * 4)      If no more room in buffer
 * 5)         flush current buffer
 * 7)      Issue PR_VEC command for vector
 * 8)   Next X
 * 9) Next Y
 *
 ****/
void
sh_cg12_L2Ds(ras, p)
/*    --needs--			 */
RASTER              ras;
POINT_B2D          *p;
{
    FBATTR             *attrs = FB_attrs;	/* rendering attributes (in GP
						 * context) */
    FAST ENTRY         *sptr;
    Unsgn16             rop, col;
    FAST short          x1, y1, x2, y2;
    FAST short          x, y, dx, dy;

#ifdef GPSI_DEBUG
    printf(" sh_cg12_L2Ds()\n");
#endif

    /* Set context attributes in eg_ctx. */

    gp3_load_context(attrs);
    gp3_alloc(1);

    x1 = lfloorfr(FB_pen.x);
    y1 = lfloorfr(FB_pen.y);
    x2 = lfloorfr(p->x);
    y2 = lfloorfr(p->y);

    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
    while (*sptr != Y_EOL)
    {
	y = *sptr++;
	dy = *sptr++ - y;
	while (*sptr != X_EOL)
	{
	    x = *sptr++;
	    dx = *sptr++ - x;
	    gp3_vector(x, y, dx, dy, x1, y1, x2, y2);
	}
	sptr++;
    }
    cg12_flush_gp(1);
    gp3_sync();
}
#endif					/* EGRET_ACCELERATION_LINES */

#endif					/* SH_NO_CG12 */
