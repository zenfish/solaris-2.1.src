#ident "@(#)text.c	24.19 92/02/14 LIBCSCRIPT SMI"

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
 * PostScript operator 'show' and X11 text and imagetext.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <graphics/shapes.h>
#include <cscript/cscript.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include <cscript/cs_context.h>
#include <cscript/cs_transform.h>
#include "cv_common.h"

#define LOCAL_ALLOC_SIZE	256

#ifdef	NEWSPLATE
extern short IN_RECORDING_MODE;
#endif	/* NEWSPLATE */

#ifdef	NEWSHAPE
#undef fracti
#define fracti(x) x
#undef floorfr
#define floorfr(x)  ((int)x)
#endif	/* NEWSHAPE */

/* Define some useful replacements. */

#define adjust_glyph_ref_array(RI,LENGTH)  { \
if ((LENGTH) < LOCAL_ALLOC_SIZE) \
    ri_set_glyph_refs((RI), &ri_local_glyph_refs[0]); \
else \
    ri_set_glyph_refs((RI), \
        (GLYPH_REF*) ALLOCATE_LOCAL((LENGTH) * sizeof(GLYPH_REF))); \
}

#define done_with_glyph_ref_array(RI,LENGTH)  { \
if ((LENGTH) >= LOCAL_ALLOC_SIZE) \
    DEALLOCATE_LOCAL(ri_get_glyph_refs(RI)); \
}

#define HELLO_RI(RI,LENGTH)						\
    RENDERING_INFO RI;							\
    GLYPH_REF ri_local_glyph_refs[LOCAL_ALLOC_SIZE];			\
    adjust_glyph_ref_array(&RI, (LENGTH));

#ifdef SYSV
#define SO_LONG_RI(RI,LENGTH) done_with_glyph_ref_array(&RI,LENGTH)
#else
#define SO_LONG_RI(RI,LENGTH) done_with_glyph_ref_array(RI,LENGTH)
#endif

/* Render text in a canvas of unknown depth */
#ifdef NEWSPLATE
#define TEXT(CVREF,GC,RI) { \
    CONTEXT      ctx = gc_get_context((GC)); \
    register int fillPattern = 0; \
 \
    if (canvas_get_depth(ocanvas_of((CVREF))) == 1) { \
        if (IN_RECORDING_MODE) { \
	    cv_setcurfgpixel(gc, gray_pattern_index(gc_get_fgpixel(gc)));\
	    cv_setcurbgpixel(gc, gray_pattern_index(gc_get_bgpixel(gc)));\
	} else {\
	  if ((fillPattern = Set_Context(ctx, CTX_HALFTONE_PATTERN, \
		 gray_pattern_index(gc_get_fgpixel(gc)))) != NULL) { \
		      cv_setcurfgpixel((GC), (long) 1); \
		      cv_setcurbgpixel((GC), (long) 0); \
	  } else { \
	    if (is_black_pixel(gc_get_fgpixel(GC))) \
		cv_setcurfgpixel((GC), (long) 1); \
	    else \
		cv_setcurfgpixel((GC), (long) 0); \
	  } \
	} \
    } else { \
	cv_setcurfgpixel((GC), gc_get_fgpixel((GC))); \
	cv_setcurbgpixel((GC), gc_get_bgpixel((GC))); \
    } \
 \
    SIMPLE_TEXT((CVREF), ctx, (RI)); \
 \
    if (canvas_get_depth(ocanvas_of((CVREF))) == 1 && fillPattern) { \
	Set_Context(ctx, CTX_FILL_RASTER, NULL); \
	Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID); \
    } \
}

#else /* NEWSPLATE */

#define TEXT(CVREF,GC,RI) { \
    CONTEXT      ctx = gc_get_context((GC)); \
    register int fillPattern = 0; \
 \
    if (canvas_get_depth(ocanvas_of((CVREF))) == 1) { \
	if ((fillPattern = Set_Context(ctx, CTX_HALFTONE_PATTERN, \
		gray_pattern_index(gc_get_fgpixel(gc)))) != NULL) { \
	    cv_setcurfgpixel((GC), (long) 1); \
	    cv_setcurbgpixel((GC), (long) 0); \
	} else { \
	    if (is_black_pixel(gc_get_fgpixel(GC))) \
		cv_setcurfgpixel((GC), (long) 1); \
	    else \
		cv_setcurfgpixel((GC), (long) 0); \
	} \
    } else { \
	cv_setcurfgpixel((GC), gc_get_fgpixel((GC))); \
	cv_setcurbgpixel((GC), gc_get_bgpixel((GC))); \
    } \
 \
    SIMPLE_TEXT((CVREF), ctx, (RI)); \
 \
    if (canvas_get_depth(ocanvas_of((CVREF))) == 1 && fillPattern) { \
	Set_Context(ctx, CTX_FILL_RASTER, NULL); \
	Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID); \
    } \
}
#endif /* NEWSPLATE */

/* Render text in a canvas.  Assume context colors are already correct. */

#define SIMPLE_TEXT(CVREF, CTX, RI) { \
    if ((CVREF).type != orphan_canvas_type) \
	SCREEN_TEXT((CVREF), (CTX), (RI)); \
 \
    RETAINED_TEXT((CVREF), (CTX), (RI)); \
}

/* Render text in the screen part of a canvas. */

#define SCREEN_TEXT(CVREF, CTX, RI) { \
    RASTER      screenRaster = canvas_get_screenpart(rcanvas_of((CVREF))); \
 \
    if (screenRaster != 0) { \
	cv_overlaysdown (); \
	Set_Context((CTX), CTX_RASTER, screenRaster); \
	Poly_Glyph((CTX), ri_get_glyph_refs((RI)), ri_get_nglyphs((RI)), \
		   ri_get_origin((RI)), ri_get_dimensions((RI)), \
		   (int) ri_get_optimizations((RI))); \
    } \
}

/* Render text in the retained part of a canvas. */

#define RETAINED_TEXT(CVREF, CTX, RI) { \
    RASTER      retainedRaster = canvas_get_retainedpart(ocanvas_of((CVREF))); \
 \
    if (retainedRaster != NULL && \
	    canvas_get_retainedclipnotempty(ocanvas_of((CVREF)))) { \
	Set_Context((CTX), CTX_RASTER, retainedRaster); \
	Poly_Glyph((CTX), ri_get_glyph_refs((RI)), ri_get_nglyphs((RI)), \
		   ri_get_origin((RI)), ri_get_dimensions((RI)), \
		   (int) ri_get_optimizations((RI))); \
    } \
}

int
cv_text_show(gc, string, length, modifiers)
    register GRAPHICS_CONTEXT gc;
    register unsigned char *string;
    register int length;
    register struct text_modifiers *modifiers;
{
    int	    ret = 0;

    assert(length >= 0);
    if (length != 0) {
	CONTEXT     ctx;
	POINT      *cur_point;
	PSFONT      psfont;
	FONTFAMILY  family;
	REF         fref;
	FONT        f;
	CALC_INFO   ci;
	POINT_F2D   transpt;
	HELLO_RI(ri, length);

	if (gc_get_pathisshape(gc)) {
	    cv_convert_pathshape_to_geometry(gc);
	}

	ctx = gc_get_context(gc);
	cur_point = (POINT *) Get_Context(ctx, CTX_PATH_RASTER_PEN);
	psfont = (PSFONT) (entity_addr(gc->font));
	family = (FONTFAMILY) (entity_addr(psfont->family));

	ri_set_nglyphs(&ri,0);

#ifndef	NEWSHAPE
	if (Point_Type(cur_point) == PT_BIN2D)
	    Point_B2D(ri_get_finalpos(&ri), cur_point->b.x, cur_point->b.y);
	else
	    Point_B2D(ri_get_finalpos(&ri),
		      fractf(cur_point->f.x), fractf(cur_point->f.y));
#else
	Point_F2D(ri_get_finalpos(&ri), cur_point->f.x, cur_point->f.y);
#endif	/* NEWSHAPE */

	/* Ask the font to provide us with rendering info.  A non-zero */
	/* return means there are characters to render.  */

 	fref = fontfamily_concretefont(family, psfont, gc, (COMPFONT) 0);
	f = (FONT) entity_addr(fref);
	if (!psfont->simplescale) {
	    transpt.t = PT_MOVEREL_F2D;
	    transpt.x = psfont->matrix[2][0];
	    transpt.y = psfont->matrix[2][1];
	    Point_Transform(Get_Context(ctx, CTX_VIEW_TRANSFORM), &transpt);
	    ri_get_finalpos(&ri)->x += fractf(transpt.x);
	    ri_get_finalpos(&ri)->y += fractf(transpt.y);
	}

	set_calc_info(ci, psfont, psfont, -1, 0, modifiers);
	
	ret = font_calc_rendering_info(f, -1, string, length, &ri, &ci);

	if (ret >= 0) {
	    if (ri_get_nglyphs(&ri)) {
		REF         cvref;

		cvref = gc_get_canvas(gc);

		if (cvref.type != orphan_canvas_type &&
		    canvas_get_overlay(rcanvas_of(cvref))) {
		    cv_overlaysdown();
		    cv_showinoverlay(gc, &ri);
		    cv_overlaysup();
		} else {
		    if (cvref.type != orphan_canvas_type)
			cv_validate_clip(rcanvas_of(cvref),
					 gc->drawthrough, gc->paintouter, 0);
		    TEXT(cvref, gc, &ri);
		}
	    }
	    if (!psfont->simplescale) {
		ri_get_finalpos(&ri)->x -= fractf(transpt.x);
		ri_get_finalpos(&ri)->y -= fractf(transpt.y);
	    }
	    Set_Context(ctx, CTX_PATH_RASTER_PEN, ri_get_finalpos(&ri));
#ifdef NEWSPLATE
/* for right now this will live in <cscript>/recording.c */
	    if (IN_RECORDING_MODE) {
		font_remove_rendering_bitmap(f,string,length,&ri,
				 ((PSFONT) (entity_addr(gc->font)))->remap);
	    }
#endif /* NEWSPLATE */
	}
	SO_LONG_RI(ri, length);
    }
    return ret;
}




#ifndef NEWS_ONLY

void
cv_text_xshow(gc, string, length, cp, charbytes)
    register GRAPHICS_CONTEXT gc;
    register unsigned char *string;
    register int length;
    POINT_2D *cp;
    int         charbytes;
{
    assert(length >= 0);
    if (length != 0) {
	CONTEXT     ctx = gc_get_context(gc);
	PSFONT      psfont = (PSFONT) entity_addr(gc_get_font(gc));
	FONTFAMILY  family = (FONTFAMILY) entity_addr(psfont->family);
	CALC_INFO   ci;
	REF         fref;
	FONT        f;

	HELLO_RI(ri, length);

	/* Ask the font to provide us with rendering info.  A non-zero */
	/* return means there are characters to render.  */
 	fref = fontfamily_concretefont(family, psfont,
				       (GRAPHICS_CONTEXT) NULL,
				       (COMPFONT) NULL);
	f = (FONT) entity_addr(fref);
	set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *) 0);
	if (cv_xrendering_info(f, string, length, cp, &ci, &ri, charbytes)) {
	    REF         cvref;

	    cvref = gc_get_canvas(gc);

	    assert(cvref.type == orphan_canvas_type ||
		   canvas_get_overlay(rcanvas_of(cvref)) == 0);
	    if (cvref.type != orphan_canvas_type)
		cv_validate_clip(rcanvas_of(cvref),
				 gc->drawthrough, gc->paintouter, 0);

	    SIMPLE_TEXT(cvref, ctx, &ri);
	    Point_2D(cp, ri_get_finalpos(&ri)->x, ri_get_finalpos(&ri)->y);

	}
	SO_LONG_RI(ri, length);
    }
}

/*
 * This is only used in cv_text_ximageshow() below.
 *
 * text_fill_image_rect()
 */


#define text_fill_image_rect(ctx, fill_org, fill_dim) do {		\
    if (fill_dim.x && fill_dim.y) {					\
	Bound_Shape(&privateTextRectShape,				\
	    floorfr(fill_org.x), floorfr(fill_org.y),			\
	    floorfr(fill_org.x + fill_dim.x),				\
	    floorfr(fill_org.y + fill_dim.y));				\
	Display_Shape(&privateTextRectShape, ctx, 0);			\
    }									\
} while(0);

void
cv_text_ximageshow(gc, string, length, cp, charbytes)
    register GRAPHICS_CONTEXT gc;
    register unsigned char *string;
    register int length;
    POINT_2D *cp;
    int         charbytes;
{
    static Static_Obj(privateTextRectShape, static struct class_SHAPE);
    static int init;
    assert(length >= 0);

    if (init == 0) {
        Static_Shape(&privateTextRectShape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
        Bound_Shape(&privateTextRectShape, 0, 0, 1, 1);
	init = 1;
    }

    if (length != 0) {
	CONTEXT     ctx = gc_get_context(gc);
	PSFONT      psfont = (PSFONT) entity_addr(gc_get_font(gc));
	FONTFAMILY  family = (FONTFAMILY) entity_addr(psfont->family);
	CTX_fill_style old_style = Get_Context(ctx, CTX_FILL_STYLE);
	CTX_rop     old_rop = Get_Context(ctx, CTX_ROP);
	register CTX_shade old_shade = Get_Context(ctx, CTX_SHADE);
	CALC_INFO   ci;
	REF         fref;
	FONT        f;
	RASTER raster;
	REF         cvref;
	int         glyphCount;
	POINT_2D    fill_org;
	POINT_2D    fill_dim;
	COLOR	fg = *Get_Context(ctx, CTX_COLOR);

	HELLO_RI(ri, length);

	/* Ask the font to provide us with rendering info. */

	fref = fontfamily_concretefont(family, psfont,
				       (GRAPHICS_CONTEXT) NULL,
				       (COMPFONT) NULL);
	f = (FONT) entity_addr(fref);
	set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *) 0);
	glyphCount = cv_xrendering_info(f, string, length, cp,
					&ci, &ri, charbytes);

	cvref = gc_get_canvas(gc);

	assert(cvref.type == orphan_canvas_type ||
	       canvas_get_overlay(rcanvas_of(cvref)) == 0);

	Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID);
	Set_Context(ctx, CTX_ROP, CTX_ROP_DRAW);
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);

	Point_2D(&fill_org, cp->x, cp->y - fracti(font_get_Xascent(f)));
	Point_2D(&fill_dim,
		  ri.ri_finalpos.x - cp->x,
		  fracti(font_get_Xascent(f) + font_get_Xdescent(f)));

	if (cvref.type != orphan_canvas_type) {
	    cv_validate_clip(rcanvas_of(cvref),
			     gc->drawthrough, gc->paintouter, 0);
	    if (raster = canvas_get_screenpart(rcanvas_of(cvref))) {
		cv_overlaysdown();
		Set_Context(ctx, CTX_COLOR, Get_Context(ctx, CTX_BACK_COLOR));
		Set_Context(ctx, CTX_RASTER, raster);
		text_fill_image_rect(ctx, fill_org, fill_dim);
		Set_Context(ctx, CTX_COLOR, &fg);
		if (glyphCount) {
		    Poly_Glyph(ctx, ri_get_glyph_refs(&ri), ri_get_nglyphs(&ri),
			       ri_get_origin(&ri), ri_get_dimensions(&ri),
			       (int) ri_get_optimizations(&ri));
		}
	    }
	}
	if ((raster = canvas_get_retainedpart(ocanvas_of(cvref))) &&
		canvas_get_retainedclipnotempty(ocanvas_of(cvref))) {
	    Set_Context(ctx, CTX_COLOR, Get_Context(ctx, CTX_BACK_COLOR));
	    Set_Context(ctx, CTX_RASTER, raster);
	    text_fill_image_rect(ctx, fill_org, fill_dim);
	    Set_Context(ctx, CTX_COLOR, &fg);
	    if (glyphCount) {
		Poly_Glyph(ctx, ri_get_glyph_refs(&ri),
			   ri_get_nglyphs(&ri), ri_get_origin(&ri),
			   ri_get_dimensions(&ri),
			   (int) ri_get_optimizations(&ri));
	    }
	}
	Set_Context(ctx, CTX_FILL_STYLE, old_style);
	Set_Context(ctx, CTX_ROP, old_rop);
	Set_Context(ctx, CTX_SHADE, old_shade);

	SO_LONG_RI(ri, length);
    }
}
#endif				/* !NEWS_ONLY */

initialize_5_text()
{
#ifndef NEWS_ONLY
#endif
}

int
cv_charpath(gc, string, length, modifiers)
    register GRAPHICS_CONTEXT gc;
    register unsigned char *string;
    register int length;
    register struct text_modifiers *modifiers;
{
    int	    ret = 0;

    assert(length >= 0);
    if (length != 0) {
	CONTEXT     ctx = gc_get_context(gc);
	PSFONT      psfont = (PSFONT) (entity_addr(gc->font));
	FONTFAMILY  family = (FONTFAMILY) (entity_addr(psfont->family));
	REF         fref;
	FONT        f;
	CALC_INFO   ci;

	if (gc_get_pathisshape(gc)) {
	    cv_convert_pathshape_to_geometry(gc);
	}

	/* Ask the font to provide us with rendering info.  A non-zero */
	/* return means there are characters to render.  */

 	fref = fontfamily_concretefont(family, psfont, gc, (COMPFONT) 0);
	f = (FONT) entity_addr(fref);
	if (!psfont->simplescale) {
	    Draw_F2D(ctx, PT_MOVEREL,
		     psfont->matrix[2][0],
		     psfont->matrix[2][1]);
	}

	set_calc_info(ci, psfont, psfont, -1, 0, modifiers);

	ret = font_draw_charpath(f, -1, string, length, gc, &ci);

	if (!psfont->simplescale) {
	    Draw_F2D(ctx, PT_MOVEREL,
		     -psfont->matrix[2][0],
		     -psfont->matrix[2][1]);
	}
    }
    return ret;
}
