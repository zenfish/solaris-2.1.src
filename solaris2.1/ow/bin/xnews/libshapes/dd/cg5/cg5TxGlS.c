#ifndef lint
static char sccsid[] = "@(#)cg5TxGlS.c	1.3 2/5/90 Copyright 1989 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1989 by Sun Microsystems, Inc.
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
    extern	SHAPE	sh_shape_temp, sh_shape_temp1, sh_shape_temp2;
    extern	Sgn32	sh_FB_ROP_TRANS[];
    extern	Sgn8	sh_reverse_src_rop[];
    extern	RASTER		sh_scratch_mem1_ras; /* scratch 1 bit deep raster */
    FAST	Sgn32		x, y;
    POINT_B2D 	o, d;
    COORD_2D	*old_dim;
    FBATTR		save_attrs, tmp_attrs;
    SHAPE		clip = &(dst_raster->ras_clip_shape);
    SHAPE		shape, iclip;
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
    CTX_rop		save_rop;
    Sgn32		spans[4];
    COORD_2D    	torg, tdim;
    
    /*
     *  if not supplied with an intersected bounding box and raster
     *  clip shape then just use raster clip shape.
     */
    iclip = interclip ? interclip : clip;
    
    /* if opaque stippling glyphs */
    if (fill_raster->ras_depth_index == RAS_DEPTH_1)
    {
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
fprintf(stderr,"texture(scratch-solid) - start rendering\n");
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
#ifdef BJA
fprintf(stderr,"texture(scratch-opaque) - start rendering\n");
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
	    save_attrs.fill_style = CTX_FILL_STIPPLED;
	    save_attrs.fill_raster = sh_scratch_mem1_ras;
	    save_attrs.fill_origin = *(POINT_B2D *)org;
	    if (dst_raster->ras_depth_index == RAS_DEPTH_1)
	    {
		save_rop = save_attrs.rop;
		if (!save_attrs.col)
		    save_attrs.rop =
			(CTX_rop)sh_reverse_src_rop[(Sgn32)save_attrs.rop];
		save_attrs.disp =
		    sh_FB_ROP_TRANS[(Sgn32)save_attrs.rop] << FB_ROP_SHIFT;
	    }
	    *FB_attrs = save_attrs;
	    init_rnd_attrs_cg5(dst_raster, FB_ctx, &save_attrs,
			       GPX_ROP | GPX_FSTYLE | GPX_FRASTER |
			       GPX_TX_ORIGIN | GPX_VP_SCREEN,
			       iclip);
	    FB_rnd_shape = ((RND_FUNC **)
			    Get_Screen(dst_raster->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		    [(CTX_FILL_STIPPLED << FB_STYLE_SHIFT)|save_attrs.disp];
#ifdef BJA
fprintf(stderr,"texture - start rendering\n");
#endif
	    RenderShape(dst_raster, &save_attrs, iclip);
#ifdef BJA
fprintf(stderr,"done rendering\n");
#endif
	}
	else return;
	
	/* make another clip rectangle */
	Box_Shape(sh_shape_temp, torg.x, torg.y,
		  tdim.x, tdim.y);
	
	/* render solid glyphs */
	tmp_attrs.fill_style = CTX_FILL_SOLID;
	tmp_attrs.rop = CTX_ROP_DRAW;
	tmp_attrs.col = 1;
	tmp_attrs.bcol = 0;
	tmp_attrs.disp = 0;
	RenderGlyph(sh_scratch_mem1_ras, &tmp_attrs, glyph_ref,
		    gly_count, org,  dim, GLYPH_OPT_ABSOLUTE , sh_shape_temp);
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
#ifdef BJA
fprintf(stderr,"texture(scratch-opaque erase) - start rendering\n");
#endif
	RenderShape(sh_scratch_mem1_ras, &tmp_attrs, sh_shape_temp);
#ifdef BJA
fprintf(stderr,"done rendering\n");
#endif
	
	/* stipple final accumulated result into destination raster */
	if (iclip && !Get_Shape(iclip, SHAPE_EMPTY))
	{
	    if (dst_raster->ras_depth_index == RAS_DEPTH_1)
	    {
		save_attrs.rop = save_rop;
		if (!save_attrs.bcol)
		    save_attrs.rop =
			(CTX_rop)sh_reverse_src_rop[(Sgn32)save_attrs.rop];
		save_attrs.disp =
		    sh_FB_ROP_TRANS [(Sgn32)save_attrs.rop]<<FB_ROP_SHIFT;
	    }
	    else
		save_attrs.col = save_attrs.bcol;
	    *FB_attrs = save_attrs;
	    init_rnd_attrs_cg5(dst_raster, FB_ctx, &save_attrs,
			       GPX_COL | GPX_ROP | GPX_VP_SCREEN,
			       iclip);
	    FB_rnd_shape = ((RND_FUNC **)
			    Get_Screen(dst_raster->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		    [(CTX_FILL_STIPPLED << FB_STYLE_SHIFT)|save_attrs.disp];
#ifdef BJA
fprintf(stderr,"texture(erase) - start rendering\n");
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
	
	return;
    }
    
    x = Get_Raster(dst_raster, RAS_XORG);
    y = Get_Raster(dst_raster, RAS_YORG);
    Point_B2D(&o, x + torg.x,
	      y + torg.y);
    Point_B2D(&d, tdim.x, tdim.y);
    
    if (fill_raster)
    {
	fill_base_x = fill_raster->ras_base.x;
	fill_base_y = fill_raster->ras_base.y;
    }
    else
    {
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
      case RAS_SCR:
      case RAS_CHLD_SCR:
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
	
      case RAS_MEM:
      case RAS_CHLD_MEM:
	fill_base_x = fill_base_y = 0;
	break;
	
    }
    
    if ((fill_width <= 0) || (fill_height <= 0))
    {
	Fatal_Internal(SH_MEM_TEXGLYS_RAS_UNUSABLE,
		       "\nTEXTURE_GLYPH_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
	return(NULL);
    }
    
    
    Begin_Fill_Glyph_Raster(dst_raster,fill_raster,fill_width,fill_height);
    
    Select_Tex_Glyph_Func(dst_raster,fill_raster);
    
    /* Map texture raster origin relative to destination raster origin */
    /* i.e. find position within stipple raster which would map to	   */
    /* origin of destination raster.				   */
    
    fill_map.x = lfloorfr(fill_origin->x);
    if (fill_map.x <= 0) fill_map.x = -fill_map.x % fill_width;
    else fill_map.x = fill_width - (fill_map.x % fill_width);
    fill_map.y = lfloorfr(fill_origin->y);
    if (fill_map.y <= 0) fill_map.y = -fill_map.y % fill_height;
    else fill_map.y = fill_height - (fill_map.y % fill_height);
    
    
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
    
    switch ((((dst_raster->ras_depth_index << RAS_DEPTH_FLD_WDTH)
	      | fill_raster->ras_depth_index) << RAS_DEPTH_FLD_WDTH)
	    | (glyph->gl_TYPE & RAS_DEPTH_MASK))
    { 
	
#ifndef	SH_NO_DEPTH8
      case (((RAS_DEPTH_8 << RAS_DEPTH_FLD_WDTH)
	     | RAS_DEPTH_8) << RAS_DEPTH_FLD_WDTH) | RAS_DEPTH_1:
      {
nxt_glyph8:
	  while (--gly_count >= 0)
	  {
	      if (glyph = glyph_ref->gr_glyph)
	      {
		  ulc.x = glyph_ref->gr_x + x;
		  ulc.y = glyph_ref->gr_y + y;
		  last_x = ulc.x + glyph->gl_WIDTH;
		  if (ulc.x < spans[1] || last_x > spans[2])
		      goto one_slow8; /* Outside of the "Inside" span */
		  fill.x = (fill_map.x + glyph_ref->gr_x) % fill_width;
		  fill_strt.x = fill_base_x + fill.x;
		  fill.y = (fill_map.y + glyph_ref->gr_y) % fill_height;
		  fill_strt.y = fill_base_y + fill.y;
		  Setup_Fill_Glyph_1_8_8;
		  Tex_Glyph;
	      }
	      glyph_ref++;
	  }
	  return (~NULL);
one_slow8:
	  if (ulc.x >= spans[3] || last_x <= spans[0])
	  {
	      glyph_ref++;
	      goto nxt_glyph8; /* Ignore glyph: it's entirely outside */
	  }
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
	      {
		  glyph_ref++;
		  goto nxt_glyph8;
	      }
	      while (*sptr != X_EOL)
	      {
		  dst_left.x = *(sptr++);
		  dst_right.x = *(sptr++)-1;
		  if (dst_left.x < ulc.x) dst_left.x = ulc.x;
		  if (dst_right.x >= last_x) dst_right.x = last_x;
		  if ((dst_left.x < last_x)&&(dst_left.x <= dst_right.x))
		  {
		      gly.x = dst_left.x > ulc.x ? dst_left.x : ulc.x;
		      gly.y = dst_left.y > ulc.y ? dst_left.y : ulc.y;
		      fill.x = (fill_map.x + dst_left.x - x)%fill_width;
		      fill_strt.x = fill_base_x + fill.x;
		      fill.y = (fill_map.y + dst_left.y - y)%fill_height;
		      fill_strt.y = fill_base_y + fill.y;
		      Setup_Fill_Glyph_Shape_1_8_8;
		      Tex_Glyph;
		  }
	      }
	      ++sptr;		/* skip X_EOL */
	  }
	  glyph_ref++;
	  goto nxt_glyph8;
      }
#endif	/* SH_NO_DEPTH8 */
      
      
#ifndef	SH_NO_DEPTH32
    case (((RAS_DEPTH_32 << RAS_DEPTH_FLD_WDTH)
	   | RAS_DEPTH_32) << RAS_DEPTH_FLD_WDTH) | RAS_DEPTH_1:
    {
nxt_glyph32:
	while (--gly_count >= 0)
	{
	    if (glyph = glyph_ref->gr_glyph)
	    {
		ulc.x = glyph_ref->gr_x + x;
		ulc.y = glyph_ref->gr_y + y;
		last_x = ulc.x + glyph->gl_WIDTH;
		if (ulc.x < spans[1] || last_x > spans[2])
		    goto one_slow32; /* Outside of the "Inside" span */
		fill.x = (fill_map.x + glyph_ref->gr_x) % fill_width;
		fill_strt.x = fill_base_x + fill.x;
		fill.y = (fill_map.y + glyph_ref->gr_y) % fill_height;
		fill_strt.y = fill_base_y + fill.y;
		Setup_Fill_Glyph_1_32_32;
		Tex_Glyph;
	    }
	    glyph_ref++;
	}
	return (~NULL);
one_slow32:
	if (ulc.x >= spans[3] || last_x <= spans[0])
	{
	    glyph_ref++;
	    goto nxt_glyph32; /* Ignore glyph: it's entirely outside */
	}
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
	    {
		glyph_ref++;
		goto nxt_glyph32;
	    }
	    while (*sptr != X_EOL)
	    {
		dst_left.x = *(sptr++);
		dst_right.x = *(sptr++)-1;
		if (dst_left.x < ulc.x) dst_left.x = ulc.x;
		if (dst_right.x >= last_x) dst_right.x = last_x;
		if ((dst_left.x < last_x)&&(dst_left.x <= dst_right.x))
		{
		    gly.x = dst_left.x > ulc.x ? dst_left.x : ulc.x;
		    gly.y = dst_left.y > ulc.y ? dst_left.y : ulc.y;
		    fill.x = (fill_map.x + dst_left.x - x)%fill_width;
		    fill_strt.x = fill_base_x + fill.x;
		    fill.y = (fill_map.y + dst_left.y - y)%fill_height;
		    fill_strt.y = fill_base_y + fill.y;
		    Setup_Fill_Glyph_Shape_1_32_32;
		    Tex_Glyph;
		}
	    }
	    ++sptr;		/* skip X_EOL */
	}
	glyph_ref++;
	goto nxt_glyph32;
    }
#endif	/* SH_NO_DEPTH32 */
      
    default:
      Fatal_Internal(SH_MEM_TEXGLYS_BAD_DEPTH,
		     "\nTEXTURE_GLYPH_SHAPE: Unsupported raster depth combination.");
      return(NULL);
      
  } /* end of switch */
    
    End_Fill_Glyph;
}
