#ident "@(#)@(#)smcTxGlS.c	1.4 1.4 91/07/08 SMI"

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
 *	@@@@@ @@@@@ @   @ @@@@@  @    @   @  @@@  @   @
 *	  @   @      @ @  @      @    @   @ @     @   @
 *	  @   @@@@    @   @  @@  @     @ @   @@@  @@@@@
 *	  @   @      @ @  @   @  @      @       @ @   @
 *	  @   @@@@@ @   @ @@@@@  @@@@@  @    @@@  @   @
 *
 *	Rendering routines for 2D glyph texturing shape.
 *
 ****/
#include "shapes.h"
#include "di/shapes.h"
#include "sh_glyph.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"
/*
#include "mem/gly_typ.h"
#include "mem/gly_mac.h"
*/

#include "smc_spam.h"
#include "sl_defs.h"

/****
 *
 * TEXTURE_GLYPH_SHAPE
 * Render by texturing the given glyph list on the specified raster clipped
 * by the specified shape using the glyph list as an additional clip shape.
 *
 ****/
TEXTURE_GLYPH_SHAPE(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip)
/*    --needs--				 */
	RASTER		dst_raster;	/* destination raster */
	FBATTR		*attrs;         /* rendering attributes */ 
FAST	GLYPH_REF  	*glyph_ref;	/* glyph list */
FAST	Sgn32		gly_count;	/* number of glyph references */
	POINT_B2D 	*org;		/* upper left corner of bounding box */
	POINT_B2D 	*dim;		/* pixel dimensions of bounding box */
	Sgn32		opt;		/* optimization flags */	
	SHAPE		interclip;	/* intersection of bounding box and */
					/* raster clip shape */
{
/*    --uses--			 */
extern	ENTRY	*sh_testband();
FAST	Sgn32		x, y;
	POINT_B2D 	o, d;
	COORD_2D	torg, tdim;
	SHAPE		clip = &(dst_raster->ras_clip_shape);
	SHAPE		iclip;
	ENTRY		*sptr, *rectangle_above_band;
	ENTRY		y_max, last_x, last_y;
FAST	GLYPH   	glyph = glyph_ref->gr_glyph;
	RASTER		fill_raster = attrs->fill_raster;
	POINT_B2D 	*fill_origin = (POINT_B2D *) (&attrs->fill_origin);
	Sgn32		fill_height, fill_width;
	POINT_B2D	dst_left, dst_right, ulc,
			fill_map, fill, gly, fill_strt;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		fill_base_x;
	Sgn32		fill_base_y;
	Sgn32		min_x, max_x, min_y, max_y;
	Sgn32		spans[4];
	Unsgn32		plane_enable;
FAST	Unsgn32		rop = attrs->rop;
#if DEPTH == 32
FAST	Unsgn32		*da, *sa;
#else
FAST	Unsgn8		*da, *sa;
#endif
FAST	Unsgn32		*ma;
FAST	Unsgn32		dlb, slb, mlb;
FAST	Sgn32		dw, dh, sw, sh, mbit;
	sl_spam		*spam;
FAST	Unsgn32		*base;

    /*
     *  1-bit textures are the same as stippled glyphs 
     */

     if (fill_raster->ras_depth_index == RAS_DEPTH_1) {
		attrs->fill_style = CTX_FILL_STIPPLED;
	STIPPLE_GLYPH_SHAPE(dst_raster, attrs, glyph_ref, gly_count, 
			    org, dim, opt, interclip);
	return;
     }

    /*
     *  if not supplied with an intersected bounding box and raster
     *  clip shape then just use raster clip shape.
     */

    iclip = interclip ? interclip : clip;
	       
    Coord_2D(&torg, floorfr(org->x), floorfr(org->y));
    Coord_2D(&tdim, floorfr(dim->x), floorfr(dim->y));

    x = Get_Raster(dst_raster, RAS_XORG);
    y = Get_Raster(dst_raster, RAS_YORG);
    Point_B2D(&o, x + torg.x, y + torg.y);
    Point_B2D(&d, tdim.x, tdim.y);

    if (fill_raster) {
	fill_base_x = fill_raster->ras_base.x;
	fill_base_y = fill_raster->ras_base.y;
    }
    else {
        Fatal_Internal(SH_MEM_TEXGLYS_NULL_FILL_RAS,
		"\nTEXTURE_GLYPH_SHAPE: Context CTX_FILL_RASTER is NULL.");
        return(NULL);
    }

    fill_width = Get_Raster(fill_raster, RAS_WIDTH);
    fill_height = Get_Raster(fill_raster, RAS_HEIGHT);

    /* determine true base offset of texture raster and */
    /* clip if necessary to only use existing raster image */
    switch (fill_raster->ras_type_index)
    {
    case RAS_CHLD_SCR:
    case RAS_SCR:
	min_x = Get_Raster(fill_raster, RAS_XORG);
	min_y = Get_Raster(fill_raster, RAS_YORG);
	max_x = Get_Screen(fill_raster->ras_screen, SCR_WIDTH) - 1;
	max_y = Get_Screen(fill_raster->ras_screen, SCR_HEIGHT) - 1;
	if (min_x > 0) fill_base_x = min_x;
	if (min_y > 0) fill_base_y = min_y;
	if (fill_base_x + fill_width > max_x)
	    fill_width = max_x - fill_base_x;
	if (fill_base_y + fill_height > max_y)
	    fill_height = max_y - fill_base_y;
	break;

    case RAS_CHLD_MEM:
    case RAS_MEM:
	fill_base_x = fill_base_y = 0;
	break;
    }

    if ((fill_width <= 0) || (fill_height <= 0)) {
	Fatal_Internal(SH_MEM_TEXGLYS_RAS_UNUSABLE,
      "\nTEXTURE_GLYPH_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
	return(NULL);
    }


    /* set the SPAM rendering context */

    base = (Unsgn32 *)Get_Raster(dst_raster, RAS_SMC_MAPPING);
    spam = screen_priv(dst_raster->ras_screen)->spam;

    sl_ctx_set(spam);
#if DEPTH == 32
    sl_ctx_pm_set(spam,
	attrs->plane_enable & dst_raster->ras_screen->SCR_MAX_PLANE_MASK);
#else
    smc_replicate(plane_enable,
	attrs->plane_enable & dst_raster->ras_screen->SCR_MAX_PLANE_MASK);
    sl_ctx_pm_set(spam, plane_enable);
#endif
    if (rop != CTX_ROP_SRC)
	sl_ctx_rop_set(spam, rop);

    /* Map texture raster origin relative to destination raster origin */
    /* i.e. find position within stipple raster which would map to	   */
    /* origin of destination raster.				   */

    fill_map.x = lfloorfr(fill_origin->x);
    if (fill_map.x <= 0)
	fill_map.x = -fill_map.x % fill_width;
    else
	fill_map.x = fill_width - (fill_map.x % fill_width);

    fill_map.y = lfloorfr(fill_origin->y);
    if (fill_map.y <= 0)
	fill_map.y = -fill_map.y % fill_height;
    else
	fill_map.y = fill_height - (fill_map.y % fill_height);


    /*- Textband decomposes a shape into a band that contains
     *  five rectangels: One completely inside, two completely outside,
     *  and two that are unknown.  Characters are clipped to these
     *  rectangles in the inner rendering loop.
     *
     *  top    ----------+------------+----------+------------+----------
     *          Outside  |  Touching  |  Inside  |  Touching  |  Outside
     *  bottom ----------+------------+----------+------------+----------
     *                   ^spans[0]    ^spans[1]  ^spans[2]    ^spans[3]
     */

    rectangle_above_band = sh_testband(iclip, o.y, o.y + d.y, spans); 

    /* test for trivial reject cases.  to render, span[3] must
       be greater than span[0], and some part of glyph must lie
       between those two limits. */

    if ((spans[0] < spans[3]) && (o.x < spans[3]) &&
				 ((o.x + d.x) > spans[0])) {
	while (--gly_count >= 0) {
	    ulc.x = glyph_ref->gr_x + x;
	    ulc.y = glyph_ref->gr_y + y;
	    if (!(glyph = (glyph_ref++)->gr_glyph))  continue;

	    last_x = ulc.x + glyph->gl_WIDTH;
	    if (ulc.x < spans[1] || last_x > spans[2])
	    if ((ulc.x >= spans[1]) && (last_x > spans[2])) {
	        fill.x = (fill_map.x + glyph_ref->gr_x) % fill_width;
	        fill_strt.x = fill_base_x + fill.x;
	        fill.y = (fill_map.y + glyph_ref->gr_y) % fill_height;
	        fill_strt.y = fill_base_y + fill.y;

		dlb = dst_raster->RAS_LINEBYTES;
		slb = fill_raster->RAS_LINEBYTES;
		mlb = glyph->gl_LINEBYTES;
		dw = glyph->gl_WIDTH;
		dh = glyph->gl_HEIGHT;

#if DEPTH == 32
		da = (Unsgn32 *)((Unsgn32)base + 
				 ((ulc.y - dst_base_y) * dlb) +
				 ((x - dst_base_x) * sizeof(Unsgn32)));
		sa = (Unsgn32 *)((Unsgn32)fill_raster->RAS_DATA +
				 (fill_base_y * slb) +
				 (fill_base_x * sizeof(Unsgn32)));
#else
		da = (Unsgn8 *)((Unsgn32)base + 
				 ((ulc.y - dst_base_y) * dlb) +
				 ((x - dst_base_x) * sizeof(Unsgn8)));
		sa = (Unsgn8 *)((Unsgn32)fill_raster->RAS_DATA +
				 (fill_base_y * slb) +
				 (fill_base_x * sizeof(Unsgn8)));
#endif
		ma = (Unsgn32 *)((Unsgn32)((Unsgn8 *)glyph +
				 sizeof(struct sh_glyph)));
		mbit = 0;

#if DEPTH == 32
		if (rop == CTX_ROP_DRAW) {
		    sl_rect_mcopy_32(da,dlb,dw,dh,sa,slb,ma,mbit,mlb);
		}
		else {
		    sl_rect_mcopy_32_rop(da,dlb,dw,dh,sa,slb,ma,mbit,mlb);
		}
#else
		if (rop == CTX_ROP_DRAW) {
		    sl_rect_mcopy_8(da,dlb,dw,dh,sa,slb,ma,mbit,mlb);
		}
		else {
		    sl_rect_mcopy_8_rop(da,dlb,dw,dh,sa,slb,ma,mbit,mlb);
		}
#endif
	    }
	    else if ((last_x > spans[0]) && (ulc.x < spans[3])) {
		sptr = rectangle_above_band;
		last_y = ulc.y + glyph->gl_HEIGHT;

		while (*sptr != Y_EOL) {
		    dst_left.y = *(sptr++);
		    if (dst_left.y < ulc.y) dst_left.y = ulc.y;
		    dst_right.y = dst_left.y;
		    y_max = *(sptr++);
		    if (y_max >= last_y) y_max = last_y;
		    if (dst_left.y >= last_y)
			break;			/* goto next glyph */

		    while (*sptr != X_EOL) {
			dst_left.x = *(sptr++);
			dst_right.x = *(sptr++)-1;
			if (dst_left.x < ulc.x) dst_left.x = ulc.x;
			if (dst_right.x >= last_x) dst_right.x = last_x;
			if ((dst_left.x < last_x) &&
			    (dst_left.x <= dst_right.x)) {
			    gly.x = dst_left.x > ulc.x ? dst_left.x : ulc.x;
			    gly.y = dst_left.y > ulc.y ? dst_left.y : ulc.y;

			    fill.x = (fill_map.x + dst_left.x - x)%fill_width;
			    fill_strt.x = fill_base_x + fill.x;
			    fill.y = (fill_map.y + dst_left.y - y)%fill_height;
			    fill_strt.y = fill_base_y + fill.y;

			    dlb = dst_raster->RAS_LINEBYTES;
			    slb = fill_raster->RAS_LINEBYTES;
			    mlb = glyph->gl_LINEBYTES;
			    dw = glyph->gl_WIDTH;
			    dh = glyph->gl_HEIGHT;

#if DEPTH == 32
			    da = (Unsgn32 *)((Unsgn32)base + 
			    		 ((ulc.y - dst_base_y) * dlb) +
				    	 ((dst_left.x - dst_base_x) *
					   sizeof(Unsgn32)));
			    sa = (Unsgn32 *)((Unsgn32)fill_raster->RAS_DATA +
					 (fill_base_y * slb) +
					 (fill_base_x * sizeof(Unsgn32)));
#else
			    da = (Unsgn8 *)((Unsgn32)base + 
			    		 ((ulc.y - dst_base_y) * dlb) +
				    	 ((dst_left.x - dst_base_x) *
					   sizeof(Unsgn8)));
			    sa = (Unsgn8 *)((Unsgn32)fill_raster->RAS_DATA +
					 (fill_base_y * slb) +
					 (fill_base_x * sizeof(Unsgn8)));
#endif
			    ma = (Unsgn32 *)((Unsgn32)((Unsgn8 *)glyph +
				    	sizeof(struct sh_glyph) +
					((gly.y - ulc.y) * slb) +
					((gly.x - ulc.x) >> 3)));
			    mbit = (Unsgn32)((Unsgn32)((Unsgn8 *)glyph +
					sizeof(struct sh_glyph)) & 3L) << 3;

#if DEPTH == 32
			    if (rop == CTX_ROP_DRAW) {
				sl_rect_mcopy_32(da,dlb,dw,dh,
						    sa,slb,ma,mbit,mlb);
			    }
			    else {
				sl_rect_mcopy_32_rop(da,dlb,dw,dh,
							sa,slb,ma,mbit,mlb);
			    }
#else
			    if (rop == CTX_ROP_DRAW) {
				sl_rect_mcopy_8(da,dlb,dw,dh,
						    sa,slb,ma,mbit,mlb);
			    }
			    else {
				sl_rect_mcopy_8_rop(da,dlb,dw,dh,
							sa,slb,ma,mbit,mlb);
			    }
#endif
			}
		    }
		    ++sptr;		/* skip X_EOL */
		}
	    }
	    /* else glpyh is entirely outside clip region */
	}
    }

    return (~NULL);
}

#if DEPTH == 32
sl_rect_mcopy_32(da, dlb, dw, dh, sa, slb, ma, mbit, mlb)
    sl_u32	*da, *sa;
    sl_u8	*ma;
    sl_s32	dlb, dw, dh, slb, mbit, mlb;
{
    Fatal_Internal(SH_MEM_TEXGLYS_NULL_FILL_RAS,
		"\nTEXTURE_GLYPH_SHAPE: sl_rect_mcopy_32() not supported.");
}

sl_rect_mcopy_32_rop(da, dlb, dw, dh, sa, slb, ma, mbit, mlb)
    sl_u32	*da, *sa;
    sl_u8	*ma;
    sl_s32	dlb, dw, dh, slb, mbit, mlb;
{
    Fatal_Internal(SH_MEM_TEXGLYS_NULL_FILL_RAS,
		"\nTEXTURE_GLYPH_SHAPE: sl_rect_mcopy_32_rop() not supported.");
}

#else
sl_rect_mcopy_8(da, dlb, dw, dh, sa, slb, ma, mbit, mlb)
    sl_u8	*da, *sa;
    sl_u8	*ma;
    sl_s32	dlb, dw, dh, slb, mbit, mlb;
{
    Fatal_Internal(SH_MEM_TEXGLYS_NULL_FILL_RAS,
		"\nTEXTURE_GLYPH_SHAPE: sl_rect_mcopy_8() not supported.");
}

sl_rect_mcopy_8_rop(da, dlb, dw, dh, sa, slb, ma, mbit, mlb)
    sl_u8	*da, *sa;
    sl_u8	*ma;
    sl_s32	dlb, dw, dh, slb, mbit, mlb;
{
    Fatal_Internal(SH_MEM_TEXGLYS_NULL_FILL_RAS,
		"\nTEXTURE_GLYPH_SHAPE: sl_rect_mcopy_8_rop() not supported.");
}

#endif

/* end of file -- smcTxGlS.c */
