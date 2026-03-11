#ident "@(#)cg12CpS.c	1.12 91/07/18 SHAPES/CG12 SMI"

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
  

#ifndef	SH_NO_CG12

#include <pixrect/cg12_var.h>		/* cg12_* */

#include "di/shapes.h"			/* fb_render RND_FUNC */
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"			/* ras_screen RAS_DEPTH */
#include "sh_SHAPE.h"
#include "di/fb_render.h"		/* FBATTR */
#include "di/sh_SCR.h"			/* SCR_MAX_PLANE_MASK */
#include "di/shape.h"
#include "mem/rop_all.h"

sh_cg12_CPRS(dst_raster, attrs, shape, src_raster, offset)
RASTER              dst_raster;		/* Destination raster */
FBATTR             *attrs;		/* rendering attributes */
SHAPE               shape;		/* Destination clip shape */
RASTER              src_raster;		/* Source raster */
POINT_B2D          *offset;		/* Offset relative to dest raster */
{
    /* dumb framebuffer memory routines to punt to if can't accelerate */
    extern void         sh_mem_CPRS_1_g();
    extern void         sh_mem_CPRS_8_d();
    extern void         sh_mem_CPRS_8_g();
    extern void         sh_mem_CPRS_32_d();
    extern void         sh_mem_CPRS_32_g();

    /* cg12 specific */
    extern void         sh_cg12_ZBUF_CPRS();
    extern struct cg12_ctl_sp *cg12_ctl;

    int                 save_mask;

    if (!shape || Get_Shape(shape, SHAPE_EMPTY) || !attrs->plane_enable)
	return;

    /* insure mask integrity for the destination plane group */

    attrs->plane_enable &= dst_raster->ras_screen->SCR_MAX_PLANE_MASK;
    save_mask = cg12_ctl->dpu.pln_wr_msk_host;

#ifdef	EGRET_ACCELERATION
    if (src_raster->ras_screen != dst_raster->ras_screen ||
	dst_raster->RAS_DEPTH == 1)
    {
#endif
	/* can't accelerate so pass off to the appropriate mem routine */

	switch (dst_raster->RAS_DEPTH)
	{
	    case 1:
		/* this really shouldn't be dispatched here but just in case */
		sh_mem_CPRS_1_g(dst_raster, attrs, shape, src_raster, offset);
		break;

	    case 4:
	    case 8:
		/* use hardware plane mask so software doesn't have to mask */
		cg12_ctl->dpu.pln_wr_msk_host =
		    attrs->plane_enable | attrs->plane_enable << 8 |
		    attrs->plane_enable << 16;
		if (attrs->rop == CTX_ROP_DRAW)
		    sh_mem_CPRS_8_d(dst_raster,attrs,shape,src_raster,offset);
		else
		    sh_mem_CPRS_8_g(dst_raster,attrs,shape,src_raster,offset);
		break;

	    case 16:
		/* this really shouldn't be dispatched here but just in case */
		sh_cg12_ZBUF_CPRS(dst_raster, attrs, shape, src_raster, offset);
		break;

	    case 24:
	    case 32:
		/* use hardware plane mask so software doesn't have to mask */
		cg12_ctl->dpu.pln_wr_msk_host = attrs->plane_enable;
		if (attrs->rop == CTX_ROP_DRAW)
		    sh_mem_CPRS_32_d(dst_raster,attrs,shape,src_raster,offset);
		else
		    sh_mem_CPRS_32_g(dst_raster,attrs,shape,src_raster,offset);
		break;

	    default:
		fprintf(stderr, "sh_cg12_CPRS: bad depth %d\n",
		    dst_raster->RAS_DEPTH);
	}
#ifdef	EGRET_ACCELERATION
    }
    else
    {
	FAST Sgn32          x, y, dx, dy;
	ENTRY              *sptr, *first_sptr, *first_x_sptr, *last_x_sptr;
	Sgn32               tb_draw_dir;
	Sgn32               lr_draw_dir;
	POINT_B2D           dst_offset;
	Unsgn32             size_x, size_y;

	/* if cursor needs removed, do it */

	dst_offset.x = lfloorfr(offset->x);
	dst_offset.y = lfloorfr(offset->y);

	CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
	    shape->SHAPE_XMIN, shape->SHAPE_XMAX);

	CHK_CURSOR_DEV(src_raster, shape->SHAPE_YMIN - dst_offset.y,
	    shape->SHAPE_YMAX - dst_offset.y,
	    shape->SHAPE_XMIN - dst_offset.x,
	    shape->SHAPE_XMAX - dst_offset.x);

	/* need to go bottom to top or right to left? */

	tb_draw_dir = 1;		/* default top to bottom */
	lr_draw_dir = 1;		/* default left to right */

	x = shape->SHAPE_XMIN - dst_offset.x;
	y = shape->SHAPE_YMIN - dst_offset.y;
	size_x = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
	size_y = shape->SHAPE_YMAX - shape->SHAPE_YMIN;

	if ((shape->SHAPE_YMIN > y
		? (y + size_y >= shape->SHAPE_YMIN)
		: (shape->SHAPE_YMIN + size_y >= y))
	    && (shape->SHAPE_XMIN > x
		? (x + size_x >= shape->SHAPE_XMIN)
		: (shape->SHAPE_XMIN + size_x >= x)))
	{
	    if (shape->SHAPE_YMIN > y)
		tb_draw_dir = 0;	/* bottom to top */
	    if (shape->SHAPE_XMIN > x)
		lr_draw_dir = 0;	/* right to left */
	}

#ifdef GPSI_DEBUG
	printf("sh_cg12_CpS()\n");
#endif

	gp3_load_context(attrs);
	gp3_alloc(1);

	first_sptr = sptr = Get_Shape(shape, shape_data);
	dx = shape->SHAPE_XMAX - shape->SHAPE_XMIN;
	dy = shape->SHAPE_YMAX - shape->SHAPE_YMIN;

	if (tb_draw_dir)
	{
	    /* top to bottom */
	    if (lr_draw_dir)
	    {
		/* left to right */
		while ((y = *sptr++) != Y_EOL)
		{
		    dy = *sptr++ - y;
		    while ((x = *sptr++) != X_EOL)
		    {
			dx = *(sptr++) - x;
			gp3_copyrect(x - dst_offset.x, y - dst_offset.y, x, y,
			    dx, dy);
		    }
		}
	    }
	    else
	    {
		/* top to bottom, right to left */
		while ((y = *sptr++) != Y_EOL)
		{
		    dy = *sptr++ - y;
		    first_x_sptr = sptr;	/* -> first X span */
		    while (*(++sptr) != X_EOL);	/* find rightmost X span */
		    last_x_sptr = sptr + 1;	/* -> after last X span */
		    while (sptr > first_x_sptr)	/* til start of X list */
		    {
			dx = *(--sptr);
			x = *(--sptr);
			dx -= x;
			gp3_copyrect(x - dst_offset.x, y - dst_offset.y, x, y,
			    dx, dy);
		    }
		    sptr = last_x_sptr;	/* -> next Y span */
		}
	    }
	}
	else if (lr_draw_dir)
	{
	    /* bottom to top, left to right */

	    first_sptr = sptr;		/* -> first Y span */
	    while (*(++sptr) != Y_EOL);	/* traverse entire clip shape */
	    while (sptr > first_sptr)	/* while > beginning of Y list */
	    {
		last_x_sptr = --sptr;	/* point to X_EOL of this Y span */
		while ((--sptr >= first_sptr) && (*sptr != X_EOL));
		y = *++sptr;
		dy = *++sptr - y;
		first_x_sptr = ++sptr;
		while ((x = *sptr++) != X_EOL)
		{
		    dx = *(sptr++) - x;
		    gp3_copyrect(x - dst_offset.x, y - dst_offset.y, x, y, dx,
			dy);
		}
		sptr = first_x_sptr - 3;	/* previous X_EOL */
	    }
	}
	else
	{
	    /* bottom to top, right to left */

	    first_sptr = sptr;		/* -> first Y span */
	    while (*(++sptr) != Y_EOL);	/* traverse entire clip shape */
	    while (sptr > first_sptr)	/* while > beginning of Y list */
	    {
		last_x_sptr = --sptr;	/* point to X_EOL of this Y span */
		while ((--sptr >= first_sptr) && (*sptr != X_EOL));
		y = *(++sptr);
		dy = *(++sptr) - y;
		first_x_sptr = ++sptr;
		sptr = last_x_sptr;
		while (sptr > first_x_sptr)	/* while > X list strt */
		{
		    dx = *(--sptr);
		    x = *(--sptr);
		    dx -= x;
		    gp3_copyrect(x - dst_offset.x, y - dst_offset.y, x, y,
			dx, dy);
		}
		sptr = first_x_sptr - 2;/* previous X_EOL */
	    }
	}

	cg12_flush_gp(1);
	gp3_sync();
    }
#endif					/* EGRET_ACCELERATION */

    /* restore write mask */

    cg12_ctl->dpu.pln_wr_msk_host = save_mask;
}
#endif					/* !SH_NO_CG12 */
