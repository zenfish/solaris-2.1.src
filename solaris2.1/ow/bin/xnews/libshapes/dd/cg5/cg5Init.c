#ifndef lint
static char sccsid[] = "@(#)cg5Init.c	1.9 2/5/90	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *      CG5 context attribute routines
 *
 ****/
#include "di/shapes.h"			/* get FOREVER	*/
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "sh_RAS.h"
#include "gpx_misc.h"

RASTER	cg5_ras = 0;
CONTEXT	cg5_ctx = 0;

/***
 *
 * init_rnd_attrs_cg5(ras, ctx, attrs, opts, clip)
 *
 * This function initializes the GPX context based on the various
 * attribute settings and flags.
 * It returns 0 if the GPX context was sucessfully set. Anything else
 * indicates that the GPX cannot assist you with this rendering operation.
 *
 * scrflag is used to indicate if GPX clipping and viewport translation
 * is required.
 *
 * ras_clip shape is used as the GPX ClipShape unless an alternate ClipShape
 * is specified. This is used by higher level routines that have already done
 * some of the clipping and should reduce the number of clip rectangles that
 * the GPX must clip against.
 *
 * NOTE: Since this routine may also modify the dispatch tables in order to
 * invoke dumb frame buffer code in certain cases, any FB_rnd_xxxx function
 * calculations should be done after this function in the calling routines.
 *
 ***/
int
    init_rnd_attrs_cg5(ras, ctx, attrs, opts, clip)
FAST	RASTER	ras;	/* render into this raster		*/
FAST	CONTEXT	ctx;	/* using the attributes of this context	*/
FAST	FBATTR	*attrs;	/* attributes to use for display	*/
Unsgn32	opts;	/* see gpx_misc.h for legal values	*/
SHAPE	clip;	/* alternate (pre-clipped) clip shape	*/
{
    FAST GPX	sh_gpx = cg5_context;
    int		err = 0;
#ifdef DEBUG
    Sgn32	d_rasx,d_rasy,d_filx,d_fily;
#endif
    
    /*
     * if this is a new context, force hardware context set of all attributes
     */
    if (cg5_ctx != ctx) 
    {
	opts |= GPX_ATTR_MASK;
	cg5_ctx = ctx;
    }
    if (opts & GPX_COL)
	GPX_SET_COLOR(sh_gpx, attrs->col);
    if (opts & GPX_BCOL)
	GPX_SET_BACKGROUND_COLOR(sh_gpx, attrs->bcol);
    if (opts & GPX_ROP)
	GPX_SET_ROP(sh_gpx, ((attrs->rop&0xf)<<1));
    if (opts & GPX_PLANES)
	GPX_SET_BIT_PLANES(sh_gpx, attrs->plane_enable);
    if (opts & GPX_FSTYLE)
	GPX_SET_FILL_STYLE(sh_gpx, attrs->fill_style);
    if (attrs->fill_style != CTX_FILL_SOLID && attrs->fill_raster)
    {
	if (opts & GPX_TX_ORIGIN)
	    if (opts & GPX_VP_SCREEN)
	    { 
		GPX_SET_TEXTURE_ORIGIN(sh_gpx, 
				       Get_Raster(ras, RAS_XORG)+lfloorfr(attrs->fill_origin.x), 
				       Get_Raster(ras, RAS_YORG)+lfloorfr(attrs->fill_origin.y));
	    }
	    else 
	    {
		GPX_SET_TEXTURE_ORIGIN(sh_gpx, 0, 0);
	    } 
	if (opts & GPX_FRASTER)
	    if ((err = GPX_SET_TEXTURE(sh_gpx,
				       attrs->fill_raster->RAS_DIM.x,
				       attrs->fill_raster->RAS_DIM.y,
				       attrs->fill_raster->RAS_DEPTH,
				       attrs->fill_raster->RAS_LINEBYTES,
				       attrs->fill_raster->RAS_DATA
				       )) != 0)
	    {
		/*
		 * hardware could not load the texture,
		 * use dumb frame buffer rendering tables for:
		 *   shape (RND_Shape)
		 *   clipped shape (RND_Shape + RND_OPERS)
		 */
		ras->ras_screen->SCR_FILL_FUN[RND_Shape] = 
		    ras->ras_screen->SCR_FILL_FUN[RND_Shape + RND_OPERS] =
			fb_fill_shape;
		ras->ras_screen->SCR_STROKE_FUN[RND_Shape] = 
		    ras->ras_screen->SCR_STROKE_FUN[RND_Shape + RND_OPERS] =
			fb_fill_shape;
	    }
	    else	/* reload cg5 routines just in case */
	    {
		ras->ras_screen->SCR_FILL_FUN[RND_Shape] =
                    ras->ras_screen->SCR_FILL_FUN[RND_Shape + RND_OPERS] =
                        cg5_fill_shape;
                ras->ras_screen->SCR_STROKE_FUN[RND_Shape] =
                    ras->ras_screen->SCR_STROKE_FUN[RND_Shape + RND_OPERS] =
                        cg5_fill_shape;
            }
    }
    if (opts & GPX_VP_SCREEN)
    {
	GPX_SET_VP_OFFSET(sh_gpx, 0, 0, 0);
    } 
    else 
    {
	GPX_SET_VP_OFFSET(sh_gpx, 
			  Get_Raster(ras, RAS_XORG), 
			  Get_Raster(ras, RAS_YORG),
			  0);
    }
    
    /* 
     * Use clip if specified otherwise use raster_clip_shape
     * for GPX clip shape 
     */
    if (clip)
    {
	if (!Get_Shape(clip, SHAPE_EMPTY))
	{
	    sh_cg5_init_clip(clip);
	}
	INVALIDATE_CLIP_KEY(cg5_ras);
	cg5_ras = ras;
    }
    else
    {
	clip = Clip_Raster(ras, ctx);
    }
    return err;
}

sh_cg5_init_clip(clip)
FAST	SHAPE	clip;
{
    FAST GPX	sh_gpx = cg5_context;
    
    GPX_SET_CLIP_START(sh_gpx);
    if (Get_Shape(clip, SHAPE_RECT))
    {
	GPX_SET_CLIP_RECT(sh_gpx,
			  clip->SHAPE_XMIN,
			  clip->SHAPE_YMIN,
			  clip->SHAPE_XMAX-1,
			  clip->SHAPE_YMAX-1);
    }
    else
    {
	ENTRY *ptr;
	ENTRY x1,y1,x2,y2;
	ptr= Get_Shape(clip, shape_data);
	while ((y1 = *ptr++) != Y_EOL)
	{
	    y2 = *ptr++;
	    x1 = *ptr++;
	    x2 = *ptr++;
	    GPX_SET_CLIP_RECT(sh_gpx, x1, y1, x2-1, y2-1);
	    while ((x1 = *ptr++) != X_EOL)
	    {
		x2 = *ptr++;
		GPX_SET_CLIP_RECT(sh_gpx, x1, y1, x2-1, y2-1);
	    }
	}
    }
    GPX_SET_CLIP_END(sh_gpx);
}
