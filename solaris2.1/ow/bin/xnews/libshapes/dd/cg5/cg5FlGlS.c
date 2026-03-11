#ifndef lint
static char sccsid[] = "@(#)cg5FlGlS.c	1.4 2/5/90	Copyright (c) 1988 Sun Microsystems, Inc.";
#endif lint

#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "gpx_misc.h"

extern 	GPX		cg5_context;


/****
 *
 * FILL_GLYPH_SHAPE
 *
 * Solid fill the specified glyph list in the specified destination raster.
 *
 ****/

FILL_GLYPH_SHAPE(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip)
RASTER		dst_raster;	/* destination raster */
FBATTR		*attrs;		/* rendering attributes */
GLYPH_REF  	*glyph_ref;	/* glyph list */
Sgn32		gly_count;	/* number of glyph references 
				   POINT_B2D	*org;		/* upper left corner of bounding box */
POINT_B2D 	*dim;		/* pixel dimensions of bounding box */
Sgn32		opt;		/* optimization flags */	
SHAPE		interclip;	/* intersection of bounding box and */
/* raster clip shape */	
{
    extern	ENTRY	*sh_testband();
    Sgn32		x, y;
    POINT_B2D 	o, d;
    SHAPE		shape;
    ENTRY		*sptr, *sh_testband(), *rectangle_above_band;
    GLYPH   	glyph;
    Sgn32		spans[4];
    Unsgn32		ignore_clip = 0;
    FAST	GPX		sh_gpx = cg5_context;
    
    /*
     *  if not supplied with an intersected bounding box and raster
     *  clip shape then just use raster clip shape.
     */
    if (interclip == 0)
	interclip = &(dst_raster->ras_clip_shape);
    if (gly_count <= 0)
	return;
    /*
     * Compute screen space coords of string bounding box
     */
    /* bja
       x = floorfr(org->x) + dst_raster->RAS_ORG.x;
       y = floorfr(org->y) + dst_raster->RAS_ORG.y;
       */
    x = Get_Raster(dst_raster, RAS_XORG);
    y = Get_Raster(dst_raster, RAS_YORG);
    Point_B2D(&o, x + floorfr(((POINT_B2D *)org)->x), 
	      y + floorfr(((POINT_B2D *)org)->y));
    Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));
    
    /* XXX - is disabling clipping on GXi worth it? */
    if (Get_Shape(interclip, SHAPE_RECT)
	&& (o.x >= interclip->SHAPE_XMIN) && (o.x + d.x < interclip->SHAPE_XMAX)
	&& (o.y >= interclip->SHAPE_YMIN) && (o.y + d.y < interclip->SHAPE_YMAX))
	ignore_clip++;
    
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
    
    if (!ignore_clip)
    {
	rectangle_above_band = sh_testband(interclip, o.y, o.y + d.y, spans);
	
	if (spans[0] >= spans[3]	/* empty span */
	    || o.x >= spans[3]		/* Entirely off to the right */
	    || o.x + d.x <= spans[0])	/* Entirely off to the left */
	    return (~NULL);
    }
    
    while (--gly_count >= 0)
    {
	if (glyph = glyph_ref->gr_glyph)
	{
	    /*
	     * Currently GPX_GLYPH loads the data. In the future
	     * we could cache glyph data on the GXi.
	     */
	    GPX_GLYPH(sh_gpx,
		      glyph_ref->gr_x + x,
		      glyph_ref->gr_y + y,
		      glyph->gl_WIDTH,
		      glyph->gl_HEIGHT,
		      (caddr_t)(glyph + 1),
		      glyph->gl_LINEBYTES);
	}
	glyph_ref++;
    }
    GPX_FLUSH(sh_gpx);
    return (~NULL);
}
