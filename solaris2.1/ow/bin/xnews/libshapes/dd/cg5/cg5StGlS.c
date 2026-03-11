#ifndef lint 
static char sccsid[] = "@(#)cg5StGlS.c	1.4 2/5/90 Copyright 1989 Sun Micro";
#endif 
/****
 *
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 *
 *	 @@@  @@@@@ @@@@  @@@@@  @    @   @   @@@   @   @
 *	@       @   @   @ @      @    @   @  @      @   @
 *	 @@@    @   @@@@  @  @@  @     @ @    @@@   @@@@@
 *	    @   @   @     @   @  @      @        @  @   @
 *	 @@@    @   @     @@@@@  @@@@@  @     @@@   @   @
 *
 *	Rendering routine for 2D stipple glyph shape
 *
 ****/
#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_RAS.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"
#include "sh_SHAPE.h"
#include "mem/gly_typ.h"
#include "mem/gly_mac.h"
#include "gpx_misc.h"
/****
 *
 * STIPPLE_GLYPH_SHAPE
 * Render by stippling the given glyph list on the specified raster clipped
 * by the specified shape using the glyph list as an additional clip shape.
 *
 ****/
STIPPLE_GLYPH_SHAPE(dst_raster, attrs, glyph_ref, gly_count, org, dim, opt, interclip)
/*    --needs--			 */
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
    extern	SHAPE	sh_shape_temp, sh_shape_temp1, sh_shape_temp2;
    extern	Sgn32	sh_FB_ROP_TRANS[];
    extern	Sgn8	sh_reverse_src_rop[];
    extern	RASTER		sh_scratch_mem1_ras; /* scratch 1 bit deep raster */
    FAST	Sgn32		x,y;
    POINT_B2D 	o, d;
    COORD_2D	*old_dim;
    FBATTR		save_attrs, tmp_attrs;
    SHAPE		clip = &(dst_raster->ras_clip_shape);
    SHAPE		shape, iclip;
    COORD_2D    	torg, tdim;
    
    /*
     *  if not supplied with an intersected bounding box and raster
     *  clip shape then just use raster clip shape.
     */
    iclip = interclip ? interclip : clip;
    
    old_dim = (COORD_2D *) Get_Raster(sh_scratch_mem1_ras, RAS_DIM);
    
    /* if we need a larger raster, enlarge it */
    Coord_2D(&tdim, floorfr(dim->x), floorfr(dim->y));
    if ((tdim.x > old_dim->x) || (tdim.y > old_dim->y))
#ifndef	ADD_OOM_CHECKS
	Set_Raster(sh_scratch_mem1_ras, RAS_DIM, tdim);
#else
	if (!(Set_Raster(sh_scratch_mem1_ras, RAS_DIM, tdim))) return;
#endif	ADD_OOM_CHECKS
    
    /* make raster origin match bounding box origin */
    Coord_2D(&torg, floorfr(org->x), floorfr(org->y));
    Set_Raster(sh_scratch_mem1_ras, RAS_ORG, &torg);
    
    /* save requested rendering attributes */
    save_attrs = *FB_attrs;
    
    /* setup and clear bounding box */
    sh_shape_temp = &(sh_scratch_mem1_ras->ras_clip_shape);
    Box_Shape(sh_shape_temp, torg.x, torg.y, tdim.x, tdim.y);
    tmp_attrs.fill_style = CTX_FILL_SOLID;
    tmp_attrs.rop = CTX_ROP_DRAW;
    tmp_attrs.col = 0;
    tmp_attrs.bcol = 0;
    tmp_attrs.disp = 0;
    tmp_attrs.plane_enable = ~0;
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(sh_scratch_mem1_ras->ras_screen, SCR_FILL_FUN))
	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	    [(CTX_FILL_SOLID << FB_STYLE_SHIFT)];
#ifdef BJA
fprintf(stderr,"stipple(scratch-solid) - start rendering\n");
#endif
    RenderShape(sh_scratch_mem1_ras, &tmp_attrs, sh_shape_temp);
#ifdef BJA
fprintf(stderr,"done rendering\n");
#endif
    
    /* render solid glyphs */
    tmp_attrs.col = 1;
    FB_rnd_glyph = ((RND_FUNC *)
		    Get_Screen(sh_scratch_mem1_ras->ras_screen, SCR_GLYPH_FUN))
	[CTX_FILL_SOLID];
    RenderGlyph(sh_scratch_mem1_ras, &tmp_attrs, glyph_ref,
		gly_count, org,  dim, GLYPH_OPT_ABSOLUTE , sh_shape_temp);
    /*
     * produce final stipple pattern by opaque stippling the pattern
     * over solid glyphs.
     */
    tmp_attrs.rop = CTX_ROP_AND;
    tmp_attrs.disp = sh_FB_ROP_TRANS [(Sgn32)tmp_attrs.rop] << FB_ROP_SHIFT;
    tmp_attrs.fill_style = CTX_FILL_OPAQUE_STIPPLED;
    tmp_attrs.fill_raster = save_attrs.fill_raster;
    tmp_attrs.fill_origin = save_attrs.fill_origin;
    tmp_attrs.fill_origin.x -= org->x;
    tmp_attrs.fill_origin.y -= org->y;
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(sh_scratch_mem1_ras->ras_screen, SCR_FILL_FUN))
	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	    [(CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)|tmp_attrs.disp];
#ifdef BJA
fprintf(stderr,"stipple(scratch-opaque) - start rendering\n");
#endif
    RenderShape(sh_scratch_mem1_ras, &tmp_attrs, sh_shape_temp);
#ifdef BJA
fprintf(stderr,"done rendering\n");
#endif
    
    /* stipple final accumulated result into destination raster */
    if (!interclip)
    {
	x = Get_Raster(dst_raster, RAS_XORG);
	y = Get_Raster(dst_raster, RAS_YORG);
	Translate_Shape(sh_shape_temp, x, y);
	iclip = Intersect_Shape(iclip, sh_shape_temp, sh_shape_temp2);
    }
    if (iclip && !Get_Shape(iclip, SHAPE_EMPTY))
    {
	save_attrs.fill_raster = sh_scratch_mem1_ras;
	save_attrs.fill_origin = *(POINT_B2D *)org;
	if (dst_raster->ras_depth_index == RAS_DEPTH_1)
	{
	    if (!save_attrs.col) save_attrs.rop =
		(CTX_rop) sh_reverse_src_rop[(Sgn32) save_attrs.rop];
	    save_attrs.disp =
		sh_FB_ROP_TRANS [(Sgn32)save_attrs.rop] << FB_ROP_SHIFT;
	}
	init_rnd_attrs_cg5(dst_raster, FB_ctx, &save_attrs,
			   GPX_ROP | GPX_FRASTER | GPX_TX_ORIGIN | GPX_VP_SCREEN,
			   iclip);
	FB_rnd_shape = ((RND_FUNC **)
			Get_Screen(dst_raster->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(CTX_FILL_STIPPLED << FB_STYLE_SHIFT)|save_attrs.disp];
	*FB_attrs = save_attrs;
#ifdef BJA
fprintf(stderr,"stipple - start rendering\n");
#endif
	RenderShape(dst_raster, &save_attrs, iclip);
#ifdef BJA
fprintf(stderr,"done rendering\n");
#endif
    }
    
    /* if raster is getting too large then shrink it */
    if ((tdim.x > 400) && (tdim.y > 300)) 
    {
	Assign_Obj((&sh_scratch_mem1_ras->RAS_DATA), NULL);
	sh_scratch_mem1_ras->RAS_DIM.x = 0;
	sh_scratch_mem1_ras->RAS_DIM.y = 0;
    }	
    
}
