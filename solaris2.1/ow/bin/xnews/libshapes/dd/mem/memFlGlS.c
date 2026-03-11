#ident "@(#)memFlGlS.c	23.5 91/07/07 LIBSHAPES_DD_MEM SMI"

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
 * Rendering routine for glyph solid fill shape
 *
 */

#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "sh_glyph.h"
#include "sh_RAS.h"
#include "di/fb_render.h"
#include "mem/gly_typ.h"
#include "mem/gly_mac.h"

#ifdef NEWSHAPE
#undef floorfr
#define floorfr(x) ((int)(x))
#endif

/****
 *
 * FILL_GLYPH_SHAPE
 *
 * Solid fill the specified glyph list in the specified destination raster.
 *
 ****/
FILL_GLYPH_SHAPE(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip)
/*    --needs--			 */
	RASTER		dst_raster;	/* destination raster */
	FBATTR		*attrs;         /* rendering attributes */ 
FAST	GLYPH_REF  	*glyph_ref;	/* glyph list */
FAST	Sgn32		gly_count;	/* number of glyph references */
	POINT_2D	*org;		/* upper left corner of bounding box */
	POINT_2D 	*dim;		/* pixel dimensions of bounding box */
	Sgn32		opt;		/* optimization flags */	
	SHAPE		interclip;	/* intersection of bounding box and */
					/* raster clip shape */
  {
/*    --uses--			 */
extern	ENTRY	*sh_testband();
FAST	Sgn32		x,y;
	POINT_BI2D 	o, d; /* these are integer points not fracts */
	SHAPE		clip = &(dst_raster->ras_clip_shape);
	SHAPE		shape, iclip;
	ENTRY		*sptr, *rectangle_above_band;
	ENTRY		y_max, last_x, last_y;
        /* these are integer points not fracts */
	POINT_BI2D 	dst_left, dst_right, ulc, gly;
FAST	GLYPH   	glyph;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		spans[4];

	/*
	 *  if not supplied with an intersected bounding box and raster
	 *  clip shape then just use raster clip shape.
	 */
	iclip = interclip ? interclip : clip;

	/* absolute glyph positioning used when stippling or opaque stippling*/
	if (opt & GLYPH_OPT_ABSOLUTE)
	  {
	    x = 0;
	    y = 0;
	  }
	else
	  {
	    x = Get_Raster(dst_raster, RAS_XORG);
	    y = Get_Raster(dst_raster, RAS_YORG);
	  }
	Point_B2D(&o, x + floorfr(org->x), y + floorfr(org->y));
	Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));

	Begin_Solid_Glyph_Raster (dst_raster);

	Select_Solid_Glyph_Func (dst_raster);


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

	if (spans[0] >= spans[3]	/* empty span */
	    || o.x >= spans[3]		/* Entirely off to the right */
	    || o.x + d.x <= spans[0])	/* Entirely off to the left */
	return(~NULL);

nxt_glyph:

	while (--gly_count >= 0)
	  {
	    ulc.x = glyph_ref->gr_x + x;
	    ulc.y = glyph_ref->gr_y + y;
	    if (!(glyph = (glyph_ref++)->gr_glyph))
		continue;
	    last_x = ulc.x + glyph->gl_WIDTH;
	    if (ulc.x < spans[1] || last_x > spans[2])
		goto one_slow;		/* Outside of the "Inside" span */
	    Setup_Solid_Glyph_1_32;
	    Fill_Glyph;
	  }
	return(~NULL);

one_slow:

    	if (ulc.x >= spans[3] || last_x <= spans[0])
	    goto nxt_glyph;	/* Ignore this glyph: it's entirely outside */

	sptr = rectangle_above_band;
	last_y = ulc.y + glyph->gl_HEIGHT;
	while (*sptr != Y_EOL)
	  {
	    dst_left.y = *(sptr++);
	    if (dst_left.y < ulc.y) dst_left.y = ulc.y;
	    dst_right.y = dst_left.y;
	    y_max = *(sptr++);
	    if (y_max >= last_y) y_max = last_y;
	    if (dst_left.y >= last_y)
		goto nxt_glyph;
	    while (*sptr != X_EOL)
	      {
		dst_left.x = *(sptr++);
		dst_right.x = *(sptr++)-1;
		if (dst_left.x < ulc.x) dst_left.x = ulc.x;
		if (dst_right.x >= last_x) dst_right.x = last_x;
		if ((dst_left.x < last_x) && (dst_left.x <= dst_right.x))
		  {
		    gly.x = dst_left.x > ulc.x ? dst_left.x : ulc.x;
		    gly.y = dst_left.y > ulc.y ? dst_left.y : ulc.y;
		    Setup_Solid_Glyph_Shape_1_32;
		    Fill_Glyph;
		  }
	      }
	    ++sptr;		/* skip X_EOL */
	  }
	goto nxt_glyph;

	End_Solid_Glyph;
 }

