#ident "@(#)gtTxGlS.c 1.8 91/07/07 LIBSHAPES_DD_GT SMI"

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
 * Routine for rendering textured glyphs on gt frame buffer
 * This function is identical to the generic version, except for
 * calls to the gt setup routine
 *
 */
#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
#include "di/sh_SCR.h"

/****
 *
 * TEXTURE_GLYPH_SHAPE
 * Render by texturing the given glyph list on the specified raster clipped
 * by the specified shape using the glyph list as an additional clip shape.
 *
 ****/
TEXTURE_GLYPH_SHAPE(dst_raster, attrs, glyph_ref, gly_count, org, dim, opt, interclip)
/*    --needs--				 */
	RASTER		dst_raster;	/* destination raster */
	FBATTR		*attrs;		/* rendering attributes */
FAST	GLYPH_REF  	*glyph_ref;	/* glyph list */
FAST	Sgn32		gly_count;	/* number of glyph references */
	POINT_B2D 	*org;		/* upper left corner of bounding box */
	POINT_B2D 	*dim;		/* pixel dimensions of bounding box */
	Sgn32		opt;		/* optimization flags */	
	SHAPE		interclip;	/* intersection of bounding box and */
					/* raster clip shape */
{
#ifndef	SH_NO_GLYPHS
/*    --uses--			 */
extern	Sgn32	sh_mem_TXGLs___();
extern	SHAPE	sh_shape_temp2;
extern	Sgn32	sh_FB_ROP_TRANS[];
extern	RASTER		sh_scratch_mem1_ras; /* scratch 1 bit deep raster */
FAST	Sgn32		x, y;
	POINT_B2D 	o, d;
	COORD_2D	*old_dim, torg, tdim;
	FBATTR		save_attrs, tmp_attrs;
	SHAPE		clip = &(dst_raster->ras_clip_shape);
	SHAPE		shape, iclip;
FAST	SHAPE		temp_shape;
	ENTRY		*sptr;
FAST	GLYPH   	glyph;
	RASTER		fill_raster = attrs->fill_raster;
	POINT_B2D 	*fill_origin = (POINT_B2D *) (&attrs->fill_origin);
    	ENTRY		y_max;
	Sgn32		fill_height, fill_width;
	POINT_B2D	dst_left, dst_right, ulc,
			fill_map, fill, gly, fill_strt;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		fill_base_x;
	Sgn32		fill_base_y;
	Sgn32		min_x, max_x, min_y, max_y;

	/*
	 *  if not supplied with an intersected bounding box and raster
	 *  clip shape then just use raster clip shape.
	 */
	iclip = interclip ? interclip : clip;

	Coord_2D(&torg, floorfr(org->x), floorfr(org->y));
	Coord_2D(&tdim, floorfr(dim->x), floorfr(dim->y));
	/* if opaque stippling glyphs */
	if (fill_raster->ras_depth_index == RAS_DEPTH_1)
	{
	    old_dim = (COORD_2D *) Get_Raster(sh_scratch_mem1_ras, RAS_DIM);

	    /* if we need a larger raster, enlarge it */
	    if ((tdim.x > old_dim->x) || (tdim.y > old_dim->y))
		Set_Raster(sh_scratch_mem1_ras, RAS_DIM, &tdim);

	    /* make raster origin match bounding box origin */
	    Set_Raster(sh_scratch_mem1_ras, RAS_ORG, &torg);

	    /* save requested rendering attributes */
	    save_attrs = *FB_attrs;

	    /* setup and clear bounding box */
	    temp_shape = &(sh_scratch_mem1_ras->ras_clip_shape);
	    Box_Shape( temp_shape, torg.x, torg.y, tdim.x, tdim.y);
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
	    RenderShape(sh_scratch_mem1_ras, &tmp_attrs,  temp_shape);

	    /* render solid glyphs */
	    tmp_attrs.col = 1;
	    FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(sh_scratch_mem1_ras->ras_screen, SCR_GLYPH_FUN))
		[CTX_FILL_SOLID];
	    RenderGlyph(sh_scratch_mem1_ras, &tmp_attrs, glyph_ref,
		gly_count, org,  dim, GLYPH_OPT_ABSOLUTE ,  temp_shape);
	    /*
	     * produce final foreground stipple pattern by opaque stippling
	     * the pattern over solid glyphs.
	     */
	    tmp_attrs.rop = CTX_ROP_AND;
	    tmp_attrs.disp =
		sh_FB_ROP_TRANS[(Sgn32)tmp_attrs.rop] << FB_ROP_SHIFT;
	    tmp_attrs.fill_style = CTX_FILL_OPAQUE_STIPPLED;
	    tmp_attrs.fill_raster = save_attrs.fill_raster;
	    tmp_attrs.fill_origin = save_attrs.fill_origin;
	    tmp_attrs.fill_origin.x -= org->x;
	    tmp_attrs.fill_origin.y -= org->y;
	    FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(sh_scratch_mem1_ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)|tmp_attrs.disp];
	    RenderShape(sh_scratch_mem1_ras, &tmp_attrs,  temp_shape);

	    /* stipple final accumulated result into destination raster */
	    if (!interclip)
	    {
		x = Get_Raster(dst_raster, RAS_XORG);
		y = Get_Raster(dst_raster, RAS_YORG);
		Translate_Shape( temp_shape, x, y);
		iclip = Intersect_Shape(iclip,  temp_shape, sh_shape_temp2);
	    }
	    if (iclip && !Get_Shape(iclip, SHAPE_EMPTY))
	    {
		save_attrs.fill_style = CTX_FILL_STIPPLED;
		save_attrs.fill_raster = sh_scratch_mem1_ras;
		save_attrs.fill_origin = *(POINT_B2D *)org;
	        save_attrs.plane_enable &=
		 	Get_Screen(dst_raster->ras_screen, SCR_MAX_PLANE_MASK);
	        FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(dst_raster->ras_screen, SCR_FILL_FUN))
		    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		    [(CTX_FILL_STIPPLED << FB_STYLE_SHIFT)|save_attrs.disp];
		Init_GT_for_Rendering(dst_raster, &save_attrs);
		RenderShape(dst_raster, &save_attrs, iclip);
	    }
	    else return;

	    /* make another clip rectangle */
	    Box_Shape( temp_shape, torg.x, torg.y, tdim.x, tdim.y);

	    /* render solid glyphs */
	    tmp_attrs.fill_style = CTX_FILL_SOLID;
	    tmp_attrs.rop = CTX_ROP_DRAW;
	    tmp_attrs.col = 1;
	    tmp_attrs.bcol = 0;
	    tmp_attrs.disp = 0;
	    RenderGlyph(sh_scratch_mem1_ras, &tmp_attrs, glyph_ref,
		gly_count, org,  dim, GLYPH_OPT_ABSOLUTE ,  temp_shape);
	    /*
	     * produce final background stipple pattern by opaque stippling
	     * the pattern over solid glyphs.
	     */
	    tmp_attrs.rop = CTX_ROP_ERASE;
	    tmp_attrs.disp =
		sh_FB_ROP_TRANS[(Sgn32)tmp_attrs.rop] << FB_ROP_SHIFT;
	    tmp_attrs.fill_style = CTX_FILL_OPAQUE_STIPPLED;
	    FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(sh_scratch_mem1_ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)|tmp_attrs.disp];
	    RenderShape(sh_scratch_mem1_ras, &tmp_attrs,  temp_shape);

	    /* stipple final accumulated result into destination raster */
	    if (iclip && !Get_Shape(iclip, SHAPE_EMPTY))
	    {
		save_attrs.col = save_attrs.bcol;
	        FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(dst_raster->ras_screen, SCR_FILL_FUN))
		    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		    [(CTX_FILL_STIPPLED << FB_STYLE_SHIFT)|save_attrs.disp];
		Init_GT_for_Rendering(dst_raster, &save_attrs);
		RenderShape(dst_raster, &save_attrs, iclip);
	    }

	    /* if raster is getting too large then shrink it */
	    if ((tdim.x > 400) && (tdim.y > 300)) 
	    {
		Assign_Obj((&sh_scratch_mem1_ras->RAS_DATA), NULL);
		sh_scratch_mem1_ras->RAS_DIM.x = 0;
		sh_scratch_mem1_ras->RAS_DIM.y = 0;
	    }	

	    return;
	}	/* if texturing with an 8 or 32 bit fill raster */
	else return(sh_mem_TXGLs___(dst_raster, attrs, glyph_ref,
			gly_count, org, dim, opt, interclip));
#endif	/* SH_NO_GLYPHS */
}
#endif /* ~SH_NO_GT */
