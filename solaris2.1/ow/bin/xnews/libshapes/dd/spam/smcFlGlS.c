#ident "@(#)smcFlGlS.c 1.9 91/07/08 SMI"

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
	Poly_Glyph routine for 32-bit SPAM rasters
 */

#include <sys/types.h>
#include "shapes.h"
#include "di/shapes.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"

#include "smc_spam.h"
#include "sl_defs.h"

/****
 *
 * FILL_GLYPH_SHAPE
 *
 * Solid file the specified glyph list in the specified destination raster.
 *
 ****/

FILL_GLYPH_SHAPE(ras, attrs, ref, nref, org, dim, opt, interclip)
    RASTER      ras;
    FBATTR     *attrs;
    GLYPH_REF  *ref;
    POINT_B2D  *org,
               *dim;
    Sgn32       opt;
    SHAPE       interclip;
{
    Unsgn32     color, plane_enable;
    Sgn32       x, y;
    Sgn32  	offst_x, offst_y;
    POINT_B2D   gly, dst_left, dst_right;
    Sgn32       spans[4];
    ENTRY	last_x, last_y, y_max;
    ENTRY	*sptr;
    ENTRY	*rectangle_above_band,
		*sh_testband();
    FAST GLYPH  glyph;
    FAST Unsgn32 word;
    Sgn32	dst_base_x = ras->ras_base.x;
    Sgn32	dst_base_y = ras->ras_base.y;
    FAST Unsgn32 rop = attrs->rop;
#if DEPTH == 32
    FAST Unsgn32 *da;
#else
    FAST Unsgn8  *da;
#endif
    FAST Unsgn32 dlb = ras->RAS_LINEBYTES;
    FAST Sgn32    dw;
    FAST Sgn16    dh;
    FAST Unsgn32 *sa;
    FAST Unsgn32 sbit;
    FAST Unsgn32 slb;
    FAST Unsgn32  sw;
    FAST Unsgn32  sh;
    sl_spam	*spam;
    FAST Unsgn32 *base;


    if (interclip == 0)
	interclip = &(ras->ras_clip_shape);

    if (nref <= 0)
	return;

    plane_enable = attrs->plane_enable & ras->ras_screen->SCR_MAX_PLANE_MASK;
    color = attrs->col;
    switch (rop) {
    case CTX_ROP_NOT(CTX_ROP_DST):
	rop = CTX_ROP_SRC ^ CTX_ROP_DST;
	color = ~0;
	break;
    case CTX_ROP_CLEAR:
	rop = CTX_ROP_SRC;
	color = 0;
	break;
    case CTX_ROP_SET:
	rop = CTX_ROP_SRC;
	color = ~0;
	break;
    }

    /* set the SPAM rendering context */

    base = (Unsgn32 *)Get_Raster(ras,RAS_SMC_MAPPING);
    spam = screen_priv(ras->ras_screen)->spam;

    sl_ctx_set(spam);
#if DEPTH == 32
    sl_ctx_pm_set(spam, plane_enable);
    sl_ctx_fg_set(spam, color);
#else
    smc_replicate(plane_enable, plane_enable);
    sl_ctx_pm_set(spam, plane_enable);
    smc_replicate(color, color);
    sl_ctx_fg_set(spam, color);
#endif
    if (rop != CTX_ROP_SRC)
	sl_ctx_rop_set(spam, spam_rop[rop]);

    /*- Testband decomposes a shape into a band that contains
     *  five rectangels: One completely inside, two completely outside,
     *  and two that are unknown.  Characters are clipped to these
     *  rectangles in the inner rendering loop.
     *
     *  top    ----------+------------+----------+------------+----------
     *          Outside  |  Touching  |  Inside  |  Touching  |  Outside
     *  bottom ----------+------------+----------+------------+----------
     *                   ^spans[0]    ^spans[1]  ^spans[2]    ^spans[3]
     */
      /* absolute glyph positioning used when stippling or opaque stippling*/

    if (opt & GLYPH_OPT_ABSOLUTE)
      {
        offst_x = 0;
        offst_y = 0;
      }
    else
      {
    	offst_x = Get_Raster(ras, RAS_XORG);
    	offst_y = Get_Raster(ras, RAS_YORG);
      }
    x = offst_x + lfloorfr(org->x);
    y = offst_y + lfloorfr(org->y);

    rectangle_above_band = sh_testband(interclip, y, y+lfloorfr(dim->y), spans);

     /* test for trivial reject cases.  to render, span[3] must
	be greater than span[0], and some part of glyph must lie
	between those two limits. */

    if ((spans[0] < spans[3]) && (x < spans[3]) &&
				 ((x+lfloorfr(dim->x)) > spans[0])) {
	while (--nref >= 0) {
	    x = ref->gr_x + offst_x;
	    y = ref->gr_y + offst_y;
	    if (!(glyph = (ref++)->gr_glyph))  continue;

	    dw = sw = glyph->gl_WIDTH;
	    dh = sh = glyph->gl_HEIGHT;
	    slb = glyph->gl_LINEBYTES;
	    last_x = x + sw;
	    last_y = y + sh;

	    if ((x >= spans[1]) && (last_x <= spans[2])) {
					/* Inside "Inside" span */
#if DEPTH == 32
		da  = (Unsgn32 *)((Unsgn32)base + 
				   ((y - dst_base_y) * dlb) +
				   ((x - dst_base_x) * sizeof(Unsgn32)));
#else
		da  = (Unsgn8 *)((Unsgn32)base + 
				   ((y - dst_base_y) * dlb) +
				   ((x - dst_base_x) * sizeof(Unsgn8)));
#endif
		sa  = (Unsgn32 *)((Unsgn32)((Unsgn8 *)glyph + 
				   sizeof(struct sh_glyph)));
		sbit = 0;

#if DEPTH == 32
		if (rop == CTX_ROP_DRAW) {
		    if (dh > 1) {
			sl_rect_sten_32(da,dlb,dw,dh,sa,sbit,slb,sw,sh,0,0);
		    }
		    else {
			sl_span_sten_32(da,dw,sa,sbit,sw,0);
		    }     
		}
		else {
		    if (dh > 1) {
			sl_rect_sten_32_rop(da,dlb,dw,dh,sa,sbit,slb,sw,sh,0,0);
		    }
		    else {
			sl_span_sten_32_rop(da,dw,sa,sbit,sw,0);
		    }     
		}
#else
		if (rop == CTX_ROP_DRAW) {
		    if (dh > 1) {
			sl_rect_sten_8(da,dlb,dw,dh,sa,sbit,slb,sw,sh,0,0);
		    }
		    else {
			sl_span_sten_8(da,dw,sa,sbit,sw,0);
		    }     
		}
		else {
		    if (dh > 1) {
			sl_rect_sten_8_rop(da,dlb,dw,dh,sa,sbit,slb,sw,sh,0,0);
		    }
		    else {
			sl_span_sten_8_rop(da,dw,sa,sbit,sw,0);
		    }     
		}
#endif

	    }          
	    else if ((last_x > spans[0]) && (x < spans[3])) {
		sptr = rectangle_above_band;

		while ((dst_left.y = *(sptr++)) != Y_EOL) {
		    dst_right.y = *(sptr++);
		    if (dst_left.y < y)  dst_left.y = y;
		    if (dst_right.y > last_y)  dst_right.y = last_y;
		    if (dst_left.y >= last_y)
			break;              /* goto next glyph */
		    sh = dh = dst_right.y - dst_left.y;
		    while ((dst_left.x = *(sptr++)) != X_EOL) {
			dst_right.x = *(sptr++);
			if (dst_left.x < x) dst_left.x = x;
			if (dst_right.x > last_x) dst_right.x = last_x;
			sw = dw = dst_right.x - dst_left.x;
			if ((dw > 0) && (dh > 0)) {
			    gly.x = dst_left.x > x ? dst_left.x : x;
			    gly.y = dst_left.y > y ? dst_left.y : y;

#if DEPTH == 32
			    da  = (Unsgn32 *)((Unsgn32)base + 
					((dst_left.y - dst_base_y) * dlb) +
					((dst_left.x - dst_base_x) *
							sizeof(Unsgn32)));
#else
			    da  = (Unsgn8 *)((Unsgn32)base + 
					((dst_left.y - dst_base_y) * dlb) +
					((dst_left.x - dst_base_x) *
							sizeof(Unsgn8)));
#endif
			    sa  = (Unsgn32 *)((Unsgn32)((Unsgn8 *)glyph + 
					    sizeof(struct sh_glyph) +
					    ((gly.y - y) * slb)));
			    sbit = gly.x - x;

#if DEPTH == 32
			    if (rop == CTX_ROP_DRAW) {
		    	        if (dh > 1) {
				    sl_rect_sten_32(da,dlb,dw,dh,
						    sa,sbit,slb,sw,sh,0,0);
		    	        }
		    	        else {
				    sl_span_sten_32(da,dw,sa,sbit,sw,0);
		    	        }     
			    }
			    else {
		    	        if (dh > 1) {
				    sl_rect_sten_32_rop(da,dlb,dw,dh,
							sa,sbit,slb,sw,sh,0,0);
		    	        }
		    	        else {
				    sl_span_sten_32_rop(da,dw,sa,sbit,sw,0);
		    	        }     
			    }
#else
			    if (rop == CTX_ROP_DRAW) {
		    	        if (dh > 1) {
				    sl_rect_sten_8(da,dlb,dw,dh,
						    sa,sbit,slb,sw,sh,0,0);
		    	        }
		    	        else {
				    sl_span_sten_8(da,dw,sa,sbit,sw,0);
		    	        }     
			    }
			    else {
		    	        if (dh > 1) {
				    sl_rect_sten_8_rop(da,dlb,dw,dh,
							sa,sbit,slb,sw,sh,0,0);
		    	        }
		    	        else {
				    sl_span_sten_8_rop(da,dw,sa,sbit,sw,0);
		    	        }     
			    }
#endif
			}
		    }
		}
	    }                        
	    /* else glyph is entirely outside clip region */
	}
    }

    return (~NULL);
}

/* end of file -- smcFlGlS.c */
