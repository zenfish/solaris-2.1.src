#ifndef lint 
static char sccsid[] = "@(#)cg5CpS.c	1.10 2/5/90	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif
/**********
*
*
*      CG5_COPY_SHAPE - Copy src raster to destination raster through
*			 clip shape.
*
**********/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "di/sh_SCR.h"
#include "di/fb_render.h"
#include "sh_SHAPE.h"

#include "gpx_misc.h"
extern     GPX     cg5_context;

#define	STANDARD	0
#define	REVERSE		1

/****
*
* COPY_SHAPE
* Copy the specified source raster to the specified
* destination raster clipped by the supplied clip path.
*
*	 x offset
*	------->
*	+-------------------------------------------------------+
*	|	|		^				|
*	|	| y offset	|				|
*	|  	|		dst raster			|
*	|	\/						|
*	|	+---------------------------------------+	|
*	|	|	^				|	|
*	|	|	|				|	|
*	|	|	src raster			|	|
*	|	|					|	|
*	|	|	+-----------------------+	|	|
*	|	|	|	^		|	|	|
*	|	|	|	|		|	|	|
*	|	|	| dst clip path		|	|	|
*	|	|	|			|	|	|
*	|	|	+-----------------------+	|	|
*	|	|					|	|
*	|	|					|	|
*	|	+---------------------------------------+	|
*	|							|
*	|							|
*	+-------------------------------------------------------+
*
*In english (sorta like...):
*
*	The clip path that is specified is with respect to the
*	destination raster. Data is copied into the destination
*	raster from the source raster until each of the pixels
*	inside the clip path have been modified. (Note that
*	there are currently no optimizations for rectangular
*	copies).
*
*	The offsets specify how the source raster is offset from
*	the origin of the destination raster (the specified offsets
*	are added to the origin of the source raster, since the
*	assumption is made that the two raster are originally
*	aligned). This, in effect, allows one to slide the source
*	raster around under the destination clip path.
*
*	Note: the order of raster copying is important lest we over-
*	write the data on the screen before we have read it into
*	the copy buffer (in the microcode).
*
*
*
*
*
****/
COPY_SHAPE(dst_raster, attrs,  shape, src_raster, offset)
RASTER	dst_raster;			/* Destination raster */
FBATTR	*attrs;				/* rendering attributes */
SHAPE	shape;				/* Destination clip path */
RASTER	src_raster;			/* Source raster */
POINT_B2D *offset;			/* Offset into destination raster */
{
extern	RASTER	sh_scratch_mem1_ras;	/* scratch 1 bit deep raster */    
    ENTRY	*sptr, *first_sptr,	/* ptrs to traverse shape */
    *first_x_sptr, *last_x_sptr;	/* data in any direction  */
    Unsgn8	tb_draw_dir,lr_draw_dir;/* shape traversal direction */
    POINT_B2D dst_left, dst_right;	/* clipped dst copy rect */
    POINT_B2D dst_offset;		/* offset of src within dst */
    Unsgn8	ras_homogeneous;	/* ras physically the same? */
    Unsgn8	src_depth = src_raster->RAS_DEPTH;
    FAST GPX	sh_gpx = cg5_context;
    
    
    if (!shape || Get_Shape(shape, SHAPE_EMPTY))
	return (~NULL);

    /* XXX - currently can't handle mem->screen copies */
    if (Get_Raster(src_raster, RAS_TYPE) == RAS_MEMORY) 
    {
	GPX_SYNC(sh_gpx);
/*
 * NOTE - todo
 * no scratch mem8 raster exists,
 * use general case function for now.
 *
	    *((RND_FUNC *)
	    Get_Screen(sh_scratch_mem8_ras->ras_screen,
	    SCR_COPY_FUN))[FB_disp];
 */
	FB_rnd_copy = fb_copy_fun[FB_disp];
	RenderCopy(dst_raster, FB_attrs, shape, src_raster, &FB_pen);
	return (~NULL);
    }

    sptr = (ENTRY *) shape;
    dst_offset.x = lfloorfr(offset->x);
    dst_offset.y = lfloorfr(offset->y);
    
    /* if cursor needs removed, do it */
    CHK_CURSOR_DEV(dst_raster, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
		   shape->SHAPE_XMIN, shape->SHAPE_XMAX);
    
    CHK_CURSOR_DEV(src_raster, shape->SHAPE_YMIN - dst_offset.y,
		   shape->SHAPE_YMAX - dst_offset.y,
		   shape->SHAPE_XMIN - dst_offset.x,
		   shape->SHAPE_XMAX - dst_offset.x);
    
    ras_homogeneous = (src_raster->ras_screen == dst_raster->ras_screen);
    if (ras_homogeneous)
    {
/*
 * if destination starts below source but within source
 */
	tb_draw_dir =
	    ((dst_offset.y > 0) &&
	     (dst_offset.y <= (((SHAPE) sptr)->SHAPE_YMAX -
			       ((SHAPE) sptr)->SHAPE_YMIN))) ?
				   REVERSE : STANDARD;
/*
 * if destination starts right of but within source
 */
	lr_draw_dir =
	    ((dst_offset.x > 0) &&
	     (dst_offset.x <= (((SHAPE) sptr)->SHAPE_XMAX -
			       ((SHAPE) sptr)->SHAPE_XMIN))) ?
				   REVERSE : STANDARD;
    }
    else
    {
	tb_draw_dir = STANDARD;
	lr_draw_dir = STANDARD;
    }
    first_sptr = sptr = Get_Shape(shape, shape_data);
    if (src_depth == 8)
	GPX_RASTER_BEGIN(sh_gpx, dst_offset.x, dst_offset.y);

    if (tb_draw_dir == STANDARD)
    {
	while (*sptr != Y_EOL)
	{				/* until end of Y list */
	    dst_left.y = *sptr++;
	    dst_right.y = *sptr++ - 1;
	    first_x_sptr = sptr;
	    if (lr_draw_dir == STANDARD)
	    {
		if (ras_homogeneous)
		{
		    while (*sptr != X_EOL)
		    {			/* until end of X list */
			dst_left.x = *(sptr++);
			dst_right.x = *(sptr++) - 1;

			/* hopefully we will change the macro XXX */
			GPX_RASTER_RECT(sh_gpx,
				   dst_left.x - dst_offset.x,
				   dst_left.y - dst_offset.y,
				   dst_right.x - dst_offset.x,
				   dst_right.y - dst_offset.y);
		    }
		}
		else 
		{			/* do mem 1/8 in dumb fb mode	*/
		    while (*sptr != X_EOL)
		    {			/* until end of X list */
			dst_left.x = *(sptr++);
			dst_right.x = *(sptr++)-1;
			GPX_SET_TEXTURE(sh_gpx,
					dst_right.x - dst_left.x,
					dst_right.y - dst_left.y,
					src_depth,
					src_raster->RAS_LINEBYTES,
					(short *)
					((Unsgn32)src_raster->RAS_DATA +
					 (Unsgn32)(((dst_left.y -
						     dst_offset.y) -
						    src_raster->ras_base.y) *
						   src_raster->RAS_LINEBYTES) +
					 (Unsgn32)((dst_left.x -
						    dst_offset.x) -
						   src_raster->ras_base.x)));
			GPX_SHAPE(sh_gpx,
				  dst_left.x,
				  dst_left.y,
				  dst_right.x,
				  dst_right.y);
		    }
		}
		++sptr;			/* skip X_EOL */
	    }
/*
 * find right most X span for this Y range and step towards
 * left most x span.
 */
	    else
	    {				/* lr_draw_dir == REVERSE */
		while (*(++sptr) != X_EOL);
		last_x_sptr = sptr;
		while (sptr > first_x_sptr)
		{			/* until start of X list */
		    dst_right.x = *(--sptr) - 1;
		    dst_left.x = *(--sptr);
		        /* hopefully we will change the macro XXX */
			GPX_RASTER_RECT(sh_gpx,
				   dst_left.x - dst_offset.x,
				   dst_left.y - dst_offset.y,
				   dst_right.x - dst_offset.x,
				   dst_right.y - dst_offset.y);
		}
		sptr = ++last_x_sptr;	/* skip X_EOL */
	    }
	}
    }
    else
    {					/* tb_draw_dir == REVERSE */
	while (*(++sptr) != Y_EOL);	/* traverse entire clip shape */
	
	while (sptr > first_sptr)
	{				/* while > beginning of Y list */
	    last_x_sptr = --sptr;	/* point to X_EOL of this Y span */
	    while ((--sptr >= first_sptr) && (*sptr != X_EOL));
	    dst_left.y = *(++sptr);
	    dst_right.y = *(++sptr) - 1;
	    first_x_sptr = ++sptr;
	    if (lr_draw_dir == STANDARD)
	    {
		while (*sptr != X_EOL)
		{			/* until end of X list */
		    dst_left.x = *(sptr++);
		    dst_right.x = *(sptr++) - 1;
		        /* hopefully we will change the macro XXX */
			GPX_RASTER_RECT(sh_gpx,
				   dst_left.x - dst_offset.x,
				   dst_left.y - dst_offset.y,
				   dst_right.x - dst_offset.x,
				   dst_right.y - dst_offset.y);
		}
		sptr=first_x_sptr - 3;	/* point to previous X_EOL */
	    }
	    else
	    {				/* lr_draw_dir == REVERSE */
		sptr = last_x_sptr;
		while (sptr > first_x_sptr)
		{			/* while > start of X list */
		    dst_right.x = *(--sptr) - 1;
		    dst_left.x = *(--sptr);
		        /* hopefully we will change the macro XXX */
			GPX_RASTER_RECT(sh_gpx,
				   dst_left.x - dst_offset.x,
				   dst_left.y - dst_offset.y,
				   dst_right.x - dst_offset.x,
				   dst_right.y - dst_offset.y);
		}
		sptr=first_x_sptr - 2;	/* point to previous X_EOL */
	    }
	}
    }
    if (src_depth == 8)
    {
	GPX_RASTER_END(sh_gpx);
    }
    GPX_FLUSH(sh_gpx);
}
