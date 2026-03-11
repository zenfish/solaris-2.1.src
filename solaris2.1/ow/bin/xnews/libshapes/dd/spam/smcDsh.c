#ident "@(#)smcDsh.c 1.6 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 * SPAM Dashed vector routines
 *
 ****/

#include "di/shapes.h" 
#include "di/fb_ctx.h"
#include "sh_win_grab.h"
#include "sh_CTX.h" 
#include "sh_RAS.h" 
#include "sh_CMAP.h" 
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "di/shape.h"
#include "di/fb_render.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "sh_mpg.h"

#include "smc_disp.h"
#include "smc_spam.h"
#include "smc_fb_render.h"
#include "smcVc.h"
/*-
 *-----------------------------------------------------------------------
 * Dashed rectangle routines
 * The various options:
 *  lpat -- patterned lines (Shapes calls dashed)
 *  lsten - stenciled (Shapes calls double dashed)
 *  rop and no-rop
 *  opt and non-opt
 *  depth - 32 or 8
 *
 * are turned on by the following preprocessor flags:
 *  SMCDSH_DEPTH = _8 or _32
 *  SMCDSH_PATTERN = _lpat or _lsten
 *  SMCDSH_ROP	= _rop or ""
 *  SMCDSH_OPT	= _opt or ""
 *
 *-----------------------------------------------------------------------
 */

/****
 *
 * sh_smc_L2R{_lpat,_lsten}{_32,_8}[_rop][_opt]
 *
 * Draws a single patterned vector within a rectangle.
 * If it lies entirely within the rectangle then fast rendering is used.
 * Otherwise the clipped line routines are used.
 *
 * This routine assumes the vector endpoints are in FB_pen and p.
 * It is called from the generic pipeline,
 *
 *
 ****/

void
DASH_RECT(ras,p)
    RASTER	ras;
    POINT_B2D 	*p;
{
    Sgn32		x0, y0, x, y;
    Sgn32		inc;
    Sgn32		clipminx,clipmaxx,clipminy,clipmaxy;
    Sgn32	 	p0cliptest, p1cliptest;
    sl_u8		*fb;
    sl_u32		lb;
    sl_lsetup 		setup;
    Sgn32		offset_inc;

    fb = Get_Raster(ras, RAS_SMC_MAPPING);;
    lb = Get_Raster(ras,RAS_LINEBYTES);

    x0 = lfloorfr(FB_pen.x);
    y0 = lfloorfr(FB_pen.y);
    x = lfloorfr(p->x);
    y = lfloorfr(p->y);

    inc = Get_Context(FB_ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;
    
    clipminy = ras->ras_clip_shape.SHAPE_YMIN;
    clipmaxy = ras->ras_clip_shape.SHAPE_YMAX;
    clipminx = ras->ras_clip_shape.SHAPE_XMIN;
    clipmaxx = ras->ras_clip_shape.SHAPE_XMAX;

    p0cliptest = smc_cliptest(x0,y0,clipminx,clipminy,clipmaxx,clipmaxy);
    p1cliptest = smc_cliptest(x,y,clipminx,clipminy,clipmaxx,clipmaxy);
    if (p0cliptest | p1cliptest) {
	/* Must perform clipping */
	if (p0cliptest & p1cliptest)
	  /* Trivial reject */
	  return;
	offset_inc = DASH_CSETUP
	  (fb, lb, x0, y0, x, y,inc, &SMC_FB_lpat, &setup);
	DASH_CRENDER(clipminx, clipmaxx,clipminy, clipmaxy,&setup);
    } else {
	offset_inc = DASH_RENDER(fb, lb, x0, y0, x, y, inc, &SMC_FB_lpat);
    }
    SMC_FB_lpat.offset = (SMC_FB_lpat.offset + offset_inc) % SMC_FB_lpat.length;
    return;
}

/****
 *
 * sh_smc_L2S{_lpat,_lsten}{_32,_8}[_rop][_opt]
 *
 * sh_smc_lpat_s32(ras, p)
 * Renders a dashed vector into a SHAPE object and clips it against the
 * raster clip area. Assumes endpoints of the vector are in
 * FB_pen and p.
 * 
 *
 ****/
void
DASH_SHAPE(ras,p)
    RASTER ras;		/* raster to draw into */

    POINT_B2D *p;	/* vector endpoint */
{
    ENTRY      		*sptr;
    Sgn32		y1,y2;
    sl_u8		*fb;
    sl_lsetup 		setup;
    int			inc;
    Sgn32		offset_inc;

    fb = Get_Raster(ras, RAS_SMC_MAPPING);

    inc = Get_Context(FB_ctx, CTX_LINE_CAP) != CTX_CAP_NOTLAST;
    offset_inc = DASH_CSETUP(fb,
			     Get_Raster(ras,RAS_LINEBYTES),
			     lfloorfr(FB_pen.x),
			     lfloorfr(FB_pen.y),
			     lfloorfr(p->x),
			     lfloorfr(p->y),
			     inc,  &SMC_FB_lpat, &setup);
    
    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
    while (*sptr != Y_EOL) {
	y1 = *sptr++;
	y2 = *(sptr++);
	while (*sptr != X_EOL) {
	    DASH_CRENDER(*sptr++,*(sptr++),
			 y1, y2,  &SMC_FB_lpat, &setup);
	}    
	sptr++;
    }
    SMC_FB_lpat.offset =
      (SMC_FB_lpat.offset + offset_inc) % SMC_FB_lpat.length ;
}
