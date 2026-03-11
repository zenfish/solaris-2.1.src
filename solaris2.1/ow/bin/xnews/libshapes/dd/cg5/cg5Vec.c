#ifndef lint
static char sccsid[] = "@(#)cg5Vec.c	1.5 1/9/90	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif
/****
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *    Render a "zero width" vector clipped to the current clip path.
 *    This routine is specifically for the i386 'roadracer' accelerator.
 *
 ****/
#ifdef REF
#include <ref/config.h>
#endif

#include <sys/types.h>
#include "shapes.h"
#include <di/shapes.h>
#include <di/fb_ctx.h>
#include <di/fb_render.h>

#include "mem/vec_typ.h"

#include "gpx_misc.h"

extern	GPX	cg5_context;
#define CLIP_LEFT       0x08
#define CLIP_RIGHT      0x04
#define CLIP_TOP        0x02
#define CLIP_BOTTOM     0x01

#define TRIVIAL_ACCEPT  1
#define DO_CLIP         2

sh_cg5_Vect(ras, p)
RASTER      ras;
POINT_B2D  *p;
{
    int X1, Y1, X2, Y2;
    
    if (FB_hol_close == HOL_ON)
    {					/* closed - use polygon code	*/
	GPX_POLY_I2D (cg5_context);
	GPX_POLY_BOUND (cg5_context);
	GPX_POLY_VERTEX_I2D  (cg5_context, X1, Y1);
	GPX_POLY_END (cg5_context);
    }
    else
    {					/* this is a polyline	*/	
	X1 = lfloorfr(FB_pen.x);	/* currentpoint */
	Y1 = lfloorfr(FB_pen.y);
	X2 = lfloorfr(p->x);		/* lineto */
	Y2 = lfloorfr(p->y);
	FB_pen.x = fracti(X2);	/* move currentpoint */
	FB_pen.y = fracti(Y2);
	
	GPX_LINE_I2D (cg5_context);
	GPX_LINE_MOVE_I2D (cg5_context, X1, Y1);
	GPX_LINE_DRAW_I2D (cg5_context, X2, Y2);
	GPX_LINE_END (cg5_context);
    }
}

