#ident "@(#)gtFlGlS.c 1.11 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT

/*
 * FILL_GLYPH_SHAPE	GT version
 *
 * Solid fill the specified glyph list in the specified destination raster.
 *
 */

#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/mpg.h"
#include "di/sh_SCR.h"
#include "gt.h"
#include "gtRas.h"
#include "ras_mac.h"
#include "gly_mac.h"

FILL_GLYPH_SHAPE(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip)
	RASTER		dst_raster;	/* destination raster */
	FBATTR		*attrs;		/* rendering attributes */
FAST	GLYPH_REF  	*glyph_ref;	/* glyph list */
FAST	Sgn32		gly_count;	/* number of glyph references 
	POINT_B2D	*org;		/* upper left corner of bounding box */
	POINT_B2D 	*dim;		/* pixel dimensions of bounding box */
	Sgn32		opt;		/* optimization flags */	
	SHAPE		interclip;	/* intersection of bounding box and */
					/* raster clip shape */	
{
extern	ENTRY	*sh_testband();
FAST	Sgn32		x, y;
	POINT_B2D 	o, d;
	SHAPE		clip = &(dst_raster->ras_clip_shape);
	SHAPE		iclip;
	ENTRY		*sptr, *rectangle_above_band;
	Sgn32		y_max, last_x, last_y;
	POINT_B2D 	dst_left, dst_right, ulc;
FAST	GLYPH   	glyph;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		spans[4];
	Unsgn32		ignore_clip = 0;
/*
 *  if not supplied with an intersected bounding box and raster
 *  clip shape then just use raster clip shape.
 */
	iclip = interclip ? interclip : clip;
/*
 * Compute screen space coords of string bounding box and initialize
 * private glyph rendering variables.
 */
	x = Get_Raster(dst_raster, RAS_XORG);
	y = Get_Raster(dst_raster, RAS_YORG);
	Point_B2D(&o, x + floorfr(((POINT_B2D *)org)->x), 
		      y + floorfr(((POINT_B2D *)org)->y));
	Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));

	Begin_Solid_Glyph_Raster (dst_raster);

	Select_Solid_Glyph_Func (dst_raster);

	if (Get_Shape(iclip, SHAPE_RECT)
	    && (o.x >= iclip->SHAPE_XMIN) && (o.x + d.x < iclip->SHAPE_XMAX)
	      && (o.y >= iclip->SHAPE_YMIN) && (o.y + d.y < iclip->SHAPE_YMAX))
		ignore_clip++;

    /*- Textband decomposes a shape into a band that contains
     *  five rectangles: One completely inside, two completely outside,
     *  and two that are unknown.  Characters are clipped to these
     *  rectangles in the inner rendering loop.
     *
     *  top    ----------+------------+----------+------------+----------
     *          Outside  |  Touching  |  Inside  |  Touching  |  Outside
     *  bottom ----------+------------+----------+------------+----------
     *                   ^spans[0]    ^spans[1]  ^spans[2]    ^spans[3]
     */
	
	if (!ignore_clip) {
	    rectangle_above_band = sh_testband(iclip, o.y, o.y + d.y, spans);

	    if (spans[0] >= spans[3]	/* empty span */
		|| o.x >= spans[3]		/* Entirely off to the right */
		|| o.x + d.x <= spans[0])	/* Entirely off to the left */
	    goto done;
	}

	if (ignore_clip) {
	    while (--gly_count >= 0) {
		if (glyph = glyph_ref->gr_glyph) {
		    ulc.x = glyph_ref->gr_x + x;
		    ulc.y = glyph_ref->gr_y + y;
		    Setup_Solid_Glyph_1_N;
		    Fill_Glyph_Fast;
		}
		glyph_ref++;
	    }
	    goto done;
	}

	while (--gly_count >= 0) {
	    if (glyph = glyph_ref->gr_glyph) {
		ulc.x = glyph_ref->gr_x + x;
		ulc.y = glyph_ref->gr_y + y;
		last_x = ulc.x + glyph->gl_WIDTH;

		/*
		 * figure out where the glyph is relative to the rectangles
		 * computed by sh_testband()
		 */

		if (ulc.x < spans[1] || last_x > spans[2]) {
		    if (ulc.x >= spans[3] || last_x <= spans[0]) {
			glyph_ref++;
			continue;  /* ignore glyph - it's entirely "Outside" */
		    }

		    /*
		     * glyph is in one of the "Touching" rectangles
		     * must traverse the clip shape
		     */
		    sptr = rectangle_above_band;
		    last_y = ulc.y + glyph->gl_HEIGHT;
		    Setup_Solid_Glyph_1_N;
		    while (*sptr != Y_EOL) {
			dst_left.y = *(sptr++);
			if (dst_left.y < ulc.y) dst_left.y = ulc.y;
			dst_right.y = dst_left.y;
			y_max = *(sptr++);
			if (y_max >= last_y) y_max = last_y;
			if (dst_left.y >= last_y) {
			    break;  /* rest of shape is past the glyph bottom */
			}
			Setup_Y_Clip_Range;
			while (*sptr != X_EOL) {
			    dst_left.x = *(sptr++);
			    dst_right.x = *(sptr++)-1;
			    if (dst_left.x < ulc.x) dst_left.x = ulc.x;
			    if (dst_right.x >= last_x) dst_right.x = last_x;
			    if ((dst_left.x < last_x) && 
					(dst_left.x <=dst_right.x)){
				Setup_X_Clip_Range;
				Setup_Clip_to_Shape;
				Fill_Glyph;
			    }
			}
			++sptr;		/* skip X_EOL */
		    }
		    /* reset the H/W clipping bounds because
		     * Setup_Clip_to_Shape modifies them and 
		     * Fill_Glyph_Fast doesn't touch them
		     */
		    Setup_Clip_to_Bounding_Box;
		} else {
		    /* This glyph is in the "Inside" rectangle */
		    Setup_Solid_Glyph_1_N;
		    Fill_Glyph_Fast;
		}
	    }

	    glyph_ref++;
	}

done:
	/* restore the device state (address space register) and return */
	End_Solid_Glyph;

	return (~NULL);
}

#endif  /* ~SH_NO_GT */
