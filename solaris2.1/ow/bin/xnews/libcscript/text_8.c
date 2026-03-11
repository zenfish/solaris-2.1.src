#ident "@(#)text_8.c	24.15 92/09/01 LIBCSCRIPT SMI"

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
 * implementation of 8 bit font methods
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"		/* includes shapes */
#include <cscript/cs_psfont.h>	/* includes cs_font.h */
#include <cscript/cs_context.h>

#include "textrend.h"

#define USHRT_MAX 65535

#ifdef NEWSHAPE
#include <math.h>
#define	IncrPos(a, b, delta) {a += floatfr(delta.x), b += floatfr(delta.y);}
#define ONEHALF 0.5
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(x) ((int)(x))
#undef roundfr
#define roundfr(x) (irint(x))
#define Real float
#else
#define	IncrPos(a, b, delta) {a += delta.x, b += delta.y;}
#define ONEHALF FRHALF
#define Real fract
#endif /* NEWSHAPE */

/*
 * method (font, charcode, str, size, ri, ci)
 *   FONT font;
 *   int charcode;
 *   unsigned char *str;
 *   int size;
 *   RENDERING_INFO *ri;
 *   CALC_INFO *ci;
 *
 * Most of these arguments are pretty obvious.
 * 'charcode' is the character code to operate on
 *	(or -1 if characters are to be taken from the string).
 * 'str' is the string to be rendered.
 * 'size' is the length of the string (in chars?).
 * 'ci' includes psfont, esccode, modifiers...
 *
 */


Sgn32
cv_text_ri_8(f, charcode, str, size, ri, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register int ec = ci->esccode;
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    register struct text_modifiers *modifiers = ci->modifiers;
    int         glyphCount;
    int         ng;
    Real       x, y;
    register POINT_2D cp;	/* The starting point in raster coordinates. */
    POINT_2D    ul,
                lr;		/* The glyph bbox in raster coordinates. */
    register GLYPH_REF *ri_gr;
    unsigned char thechar;
    int         nbytes;

    assert(f != NULL);
    assert(size >= 0);

    ri_gr = ri_get_glyph_refs(ri);
    assert(ri_gr != NULL);

    ri_gr += ri_get_nglyphs(ri);

    /*
     * Initialize x and y.  In the loop below these variables
     * represent the location of the next glyph to be described by
     * the rendering info. Adding 0.5 allows us to use floor instead
     * of round to convert from fract to integer.
     */

    cp = *ri_get_finalpos(ri);
    x = cp.x + ONEHALF;
    y = cp.y + ONEHALF;

    /*
     * Loop through all the characters and fill in the rendering
     * info.
     */

    if (charcode >= 0) {
	thechar = charcode;
	str = &thechar;
	size = 1;
	nbytes = -1;
    } else
	nbytes = 0;

    glyphCount = 0;

    while (--size >= 0) {
	register struct wglyph *wg;
	register GLYPH glyph;
	register int xpos;
	register int ypos;
	register unsigned int ch = *str++;

	if (ch == ec)
	    break;
	++nbytes;

	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, x, y, BC_PAINT);

	/* Where does this character go? */

	xpos = floorfr(x) - wg->origin.x;
	ypos = floorfr(y) - wg->origin.y;

	/* Get the Shapes glyph. */

	glyph = wg->glyph;

	/*
	 * Fill in the next glyph ref, if there is anything to
	 * render.
	 */

	if (glyph != NULL && Get_Glyph(glyph, GLYPH_HEIGHT) > 0) {
	    ri_gr->gr_glyph = glyph;
	    ri_gr->gr_x = xpos;
	    ri_gr->gr_y = ypos;

	    /* Advance to next glyph ref, and note we've added one. */

	    ri_gr++;
	    glyphCount++;
	}
	/*
	 * Update x and y by using the width of this glyph and the
	 * text modifiers, if applicable.
	 */

	IncrPos(x, y, wg->width);
	if (modifiers != NULL) {
	    IncrPos(x, y, modifiers->alldelta);

	    if (str[-1] + ci->widthshowoffset == modifiers->c) {
	        IncrPos(x, y, modifiers->cdelta);
	    }
	}
    }				/* End of the line. */

    /* Undo the addition of 0.5 above. */

    Point_2D(ri_get_finalpos(ri), x - ONEHALF, y - ONEHALF);

    if (glyphCount == 0)
	return nbytes;

    /*
     * Fill in the other slots of the rendering info structure.  If
     * the font is left to right, monotonic, and we did not use any
     * modifiers in rendering it, the bounding box can be computed
     * simply from the first and last positions of the pen.
     */

    if (f->left_to_right && f->monotonic && !modifiers) {

	Point_2D(&ul,
		  cp.x - fracti(f->origin.x),
		  cp.y - fracti(f->origin.y));

	assert(ri->ri_finalpos.y == cp.y);
	Point_2D(&lr,
		  x + fracti(f->size.x + 1),
		  ul.y + fracti(f->size.y + 1));

	ri_set_optimizations(ri, (GLYPH_opt) 0);

    } else {

	/* Otherwise, we need to walk through the glyphs again. */

	int         minX;
	int         minY;
	int         maxX;
	int         maxY;

	minX = maxX = roundfr(cp.x);
	minY = maxY = roundfr(cp.y);

	for (ng = glyphCount; --ng >= 0;) {
	    --ri_gr;
	    update_bbox(&minX, &maxX, ri_gr->gr_x);
	    update_bbox(&minY, &maxY, ri_gr->gr_y);
	    update_bbox(&minX, &maxX, ri_gr->gr_x +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH));
	    update_bbox(&minY, &maxY, ri_gr->gr_y +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT));
	}

	Point_I2D(&ul, minX, minY);

	Point_I2D(&lr, maxX, maxY);

	ri_set_optimizations(ri, (GLYPH_opt) 0);
    }

    if (ri_get_nglyphs(ri)) {

	/* Now integrate the bounding box from the previous glyphs. */

	ul.x = min(ri_get_origin(ri)->x, ul.x);
	ul.y = min(ri_get_origin(ri)->y, ul.y);
	lr.x = max(ri_get_origin(ri)->x + ri_get_dimensions(ri)->x, lr.x);
	lr.y = max(ri_get_origin(ri)->y + ri_get_dimensions(ri)->y, lr.y);
    }
    Point_2D(ri_get_origin(ri), ul.x, ul.y);
    Point_2D(ri_get_dimensions(ri), lr.x - ul.x, lr.y - ul.y);

    ng = ri_get_nglyphs(ri) + glyphCount;
    ri_set_nglyphs(ri, ng);

#ifdef DEBUG
    /* Confirm that the bounding box will work. */

    {
	int         minX;
	int         minY;
	int         maxX;
	int         maxY;

	ri_gr = ri_get_glyph_refs(ri);
	glyphCount = ri_get_nglyphs(ri);

	minX = ri_gr->gr_x;
	minY = ri_gr->gr_y;
	maxX = minX + Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH);
	maxY = minY + Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT);

	glyphCount--;
	ri_gr++;

	while (--glyphCount >= 0) {
	    update_bbox(&minX, &maxX, ri_gr->gr_x);
	    update_bbox(&minY, &maxY, ri_gr->gr_y);
	    update_bbox(&minX, &maxX, ri_gr->gr_x +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH));
	    update_bbox(&minY, &maxY, ri_gr->gr_y +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT));
	    ri_gr++;
	}

	warningif(floorfr(ri->ri_origin.x) > minX);
	warningif(floorfr(ri->ri_origin.y) > minY);
	warningif(floorfr(ri->ri_dimensions.x) < (maxX - minX));
	warningif(floorfr(ri->ri_dimensions.y) < (maxY - minY));
    }
#endif				/* DEBUG */

    return nbytes;
}

Sgn32
cv_text_width_8(f, charcode, str, size, ri, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register int ec = ci->esccode;
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    Real        xw, yw;		/* Accumulated widths */
    unsigned    ch;
    unsigned char the_char;
    int         nbytes;

    if (size < 0)
	size = strlen((char *) str);

    xw = ri_get_finalpos(ri)->x;
    yw = ri_get_finalpos(ri)->y;

    if (charcode >= 0) {
	the_char = charcode;
	str = &the_char;
	size = 1;
	nbytes = -1;
    } else
	nbytes = 0;

    while (--size >= 0) {
	register struct wglyph *wg;

	if ((ch = *str++) == ec)
	    break;
	nbytes++;

	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, 0, 0,
			       BC_WIDTH_ONLY);

	IncrPos(xw, yw, wg->width);
    }

    Point_2D(ri_get_finalpos(ri), xw, yw);
    return nbytes;
}

Sgn32
cv_text_bbox_8(f, charcode, str, size, ri, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register int ec = ci->esccode;
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    int         glyphCount;
    register struct wglyph *wg;
    register unsigned short ch;
    GLYPH       glyph;
    fract       minX,  /* these are integers for NEWSHAPE */
                minY;
    fract       maxX,
                maxY;
    int         xpos,
                ypos;
    Real        x, y;
    unsigned char the_char;
    int         nbytes;


    if (charcode >= 0) {
	the_char = charcode;
	str = &the_char;
	size = 1;
	nbytes = -1;
    } else {
	nbytes = 0;

	if (size <= 0)
	    return 0;
    }

    /* Prime bbox with first character */

    if ((ch = *str++) == ec)
	return 0;

    size--;
    nbytes++;

    font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, 0, 0,
			   BC_WIDTH_AND_SIZE_ONLY);

    x = ri_get_finalpos(ri)->x + ONEHALF;
    y = ri_get_finalpos(ri)->y + ONEHALF;

    xpos = floorfr(x) - wg->origin.x;
    ypos = floorfr(y) - wg->origin.y;

    glyph = wg->glyph;

    minX = fracti(xpos);
    minY = fracti(ypos);

    if (glyph) {
	maxX = fracti(xpos + Get_Glyph(glyph, GLYPH_WIDTH));
	maxY = fracti(ypos + Get_Glyph(glyph, GLYPH_HEIGHT));
    } else {
	maxX = fracti(xpos + this_glyph_size.x);
	maxY = fracti(ypos + this_glyph_size.y);
    }

    IncrPos(x, y, wg->width);

    glyphCount = 1;

    while (--size >= 0) {
	if ((ch = *str++) == ec)
	    break;
	++nbytes;

	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset,
			       x, y, BC_WIDTH_AND_SIZE_ONLY);

	xpos = floorfr(x) - wg->origin.x;
	ypos = floorfr(y) - wg->origin.y;

	glyph = wg->glyph;

	update_bbox(&minX, &maxX, fracti(xpos));
	update_bbox(&minY, &maxY, fracti(ypos));

	if (glyph) {
	    update_bbox(&minX, &maxX,
			fracti(xpos + Get_Glyph(glyph, GLYPH_WIDTH)));
	    update_bbox(&minY, &maxY,
			fracti(ypos + Get_Glyph(glyph, GLYPH_HEIGHT)));
	} else {
	    update_bbox(&minX, &maxX, fracti(xpos + this_glyph_size.x));
	    update_bbox(&minY, &maxY, fracti(ypos + this_glyph_size.y));
	}

	IncrPos(x, y, wg->width);

	++glyphCount;
    }

    if (ri_get_nglyphs(ri)) {

	/* Now integrate the widths of the previous glyphs. */

	minX = min(ri_get_origin(ri)->x, minX);
	minY = min(ri_get_origin(ri)->y, minY);
	maxX = max(ri_get_origin(ri)->x + ri_get_dimensions(ri)->x, maxX);
	maxY = max(ri_get_origin(ri)->y + ri_get_dimensions(ri)->y, maxY);
    }
    Point_2D(ri_get_origin(ri), minX, minY);
    Point_2D(ri_get_dimensions(ri), maxX - minX, maxY - minY);
    Point_2D(ri_get_finalpos(ri), x, y);
    ri_set_nglyphs(ri, ri_get_nglyphs(ri) + glyphCount);

    return nbytes;
}

/* ARGSUSED */
Sgn32
cv_text_glyphs_8(f, str, size, remap, glyph_refs, chars)
    FONT        f;
    unsigned char *str;
    int         size;
    unsigned short *remap;
    GLYPH_REF  *glyph_refs;
    unsigned short *chars;
{
#ifdef notyet
    register int glyphCount = size;

    assert(size >= 0);

    while (--size > 0) {
	register unsigned short ch = *str++;
	if (remap)
	    ch = remap[ch];

	if (ch >= f->nglyphs) {
	    (glyph_refs++)->gr_glyph = (GLYPH) & cv_EmptyWGlyph;
	    *chars++ = 0;
	} else {
	    (glyph_refs++)->gr_glyph = (GLYPH) & f->glyphs[ch];
	    *chars++ = ch;
	}
    }

    return glyphCount;
#endif
}

Sgn32
cv_text_charpath_8(f, charcode, str, size, gc, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register GRAPHICS_CONTEXT gc;
    register CALC_INFO *ci;
{
    register int ec = ci->esccode;
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    unsigned    ch;
    unsigned char the_char;
    int         nbytes;

    if (size < 0)
	size = strlen((char *) str);

    if (charcode >= 0) {
	the_char = charcode;
	str = &the_char;
	size = 1;
	nbytes = -1;
    } else
	nbytes = 0;

    while (--size >= 0) {
	if ((ch = *str++) == ec)
	    break;
	nbytes++;

	add_charpath_to_gcpath(gc, f, ci, ch, remap, offset);
    }

    return nbytes;
}

Sgn32
cv_text_cshow_8(f, charcode, str, size, ri, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO ri;
    register CALC_INFO *ci;
{
    register int ec = ci->esccode;
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    unsigned    ch;
    unsigned char the_char;
    int         nbytes;

    if (size < 0)
	size = strlen((char *) str);

    if (charcode >= 0) {
	the_char = charcode;
	str = &the_char;
	size = 1;
	nbytes = -1;
    } else
	nbytes = 0;

    while (--size >= 0) {
	register struct wglyph *wg;

	if ((ch = *str++) == ec)
	    break;
	nbytes++;

	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, 0, 0,
			       BC_WIDTH_ONLY);

	ps_do_cshow(f, ci, str[-1], ri, wg->width.x, wg->width.y);
    }

    return nbytes;
}

Sgn32
  cv_text_ri_8_or_16(f, charcode, str, size, ri, ci)
register FONT f;
register int charcode;
register unsigned char *str;
register int size;
register RENDERING_INFO *ri;
register CALC_INFO *ci;
{
  extern Sgn32 cv_text_ri_16();
  
  if (ci->curfont->row == USHRT_MAX)
    return cv_text_ri_16(f, charcode, str, size, ri, ci);
  else
    return cv_text_ri_8(f, charcode, str, size, ri, ci);
}

Sgn32
  cv_text_width_8_or_16(f, charcode, str, size, ri, ci)
register FONT f;
register int charcode;
register unsigned char *str;
register int size;
register RENDERING_INFO *ri;
register CALC_INFO *ci;
{
  extern Sgn32 cv_text_width_16();
  
  if (ci->curfont->row == USHRT_MAX)
    return cv_text_width_16(f, charcode, str, size, ri, ci);
  else
    return cv_text_width_8(f, charcode, str, size, ri, ci);
}

Sgn32
  cv_text_bbox_8_or_16(f, charcode, str, size, ri, ci)
register FONT f;
register int charcode;
register unsigned char *str;
register int size;
register RENDERING_INFO *ri;
register CALC_INFO *ci;
{
  extern Sgn32 cv_text_bbox_16();
  
  if (ci->curfont->row == USHRT_MAX)
    return cv_text_bbox_16(f, charcode, str, size, ri, ci);
  else
    return cv_text_bbox_8(f, charcode, str, size, ri, ci);
}

Sgn32
  cv_text_glyphs_8_or_16(f, str, size, remap, glyph_refs, chars)
FONT        f;
unsigned char *str;
int         size;
unsigned short *remap;
GLYPH_REF  *glyph_refs;
unsigned short *chars;
{
  return cv_text_glyphs_8(f, str, size, remap, glyph_refs, chars);
}

Sgn32
  cv_text_charpath_8_or_16(f, charcode, str, size, gc, ci)
register FONT f;
register int charcode;
register unsigned char *str;
register int size;
register GRAPHICS_CONTEXT gc;
register CALC_INFO *ci;
{
  extern Sgn32 cv_text_charpath_16();
  
  if (ci->curfont->row == USHRT_MAX) {
    return cv_text_charpath_16(f, charcode, str, size, gc, ci);
  } else
    return cv_text_charpath_8(f, charcode, str, size, gc, ci);
}

Sgn32
  cv_text_cshow_8_or_16(f, charcode, str, size, ri, ci)
register FONT f;
register int charcode;
register unsigned char *str;
register int size;
register RENDERING_INFO ri;
register CALC_INFO *ci;
{
  if (ci->curfont->row == USHRT_MAX)
    return 0;
  else
    return cv_text_cshow_8(f, charcode, str, size, ri, ci);
}
