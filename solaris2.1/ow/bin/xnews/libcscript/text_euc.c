#ident "@(#)text_euc.c	24.11 92/02/14 LIBCSCRIPT SMI"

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
 * implementation of font methods
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"		/* includes shapes */
#include <cscript/cs_psfont.h>	/* includes cs_font.h */
#include <cscript/cs_context.h>

#include "textrend.h"

#ifdef NEWSHAPE
#include <math.h>
#define ONEHALF 0.5
#define IncrPos(a, b, delta) {a += floatfr(delta.x); b += floatfr(delta.y); }
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(x) ((int)(x))
#undef roundfr
#define roundfr(x) irint(x)
#define Real float
#else
#define ONEHALF FRHALF
#define IncrPos(a, b, delta) {a += delta.x; b += delta.y; }
#define Real fract
#endif

/*
 * method (font, charcode, str, size, ri, ci)
 *   FONT font;
 *   int charcode;
 *   unsigned char * str;
 *   int size;
 *   RENDERING_INFO * ri;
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

#define EUC_GET_CHAR(ch, str, size, action) {\
    ch = *(str)++; \
    if ((ch) & 0200) { \
	if (--(size) < 0) \
	    action; \
	(ch) = ((ch) - 0241) * 96 + (*(str++) - 0241) + 128; \
    } \
}

Sgn32
cv_text_ri_euc(f, charcode, str, size, ri, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    register struct text_modifiers *modifiers = ci->modifiers;
    int         glyphCount, nbytes = size;
    Real        x, y;
    register POINT_2D cp;	/* The starting point in raster coordinates. */
    register GLYPH_REF *ri_gr;

    assert(f != NULL);
    assert(size >= 0);

    if (charcode >= 0 || ci->esccode >= 0)
	return -1;		/* Can't nest EUC Kanji, for now. */
				/* Note assert below in modifiers section. */

    ri_gr = ri_get_glyph_refs(ri);
    assert(ri_gr != NULL);

    ri_gr += ri_get_nglyphs(ri);

    /*
     * Initialize x and y.  In the loop below these variables represent the
     * location of the next glyph to be described by the rendering info.
     * Adding 0.5 allows us to use floor instead of round to convert from
     * fract to integer.
     */

    cp = *ri_get_finalpos(ri);
    x = cp.x + ONEHALF;
    y = cp.y + ONEHALF;

    /* Loop through all the characters and fill in the rendering info. */

    glyphCount = 0;
    while (--size >= 0) {
	register struct wglyph *wg;
	register GLYPH glyph;
	register int xpos;
	register int ypos;
	register unsigned int ch;

	EUC_GET_CHAR(ch, str, size, return -1);

	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, x, y, BC_PAINT);

	/* Where does this character go? */

	xpos = floorfr(x) - wg->origin.x;
	ypos = floorfr(y) - wg->origin.y;

	/* Get the Shapes glyph. */

	glyph = wg->glyph;

	/* Fill in the next glyph ref, if there is anything to render. */

	if (glyph != NULL && Get_Glyph(glyph, GLYPH_HEIGHT) > 0) {
	    ri_gr->gr_glyph = glyph;
	    ri_gr->gr_x = xpos;
	    ri_gr->gr_y = ypos;

	    /* Advance to next glyph ref, and note we've added one. */

	    ri_gr++;
	    glyphCount++;
	}
	/*
	 * Update x and y by using the width of this glyph and the text
	 * modifiers, if applicable.
	 */

	IncrPos(x, y, wg->width);
	if (modifiers != NULL) {
	    IncrPos(x, y, modifiers->alldelta);

	    /* Since we can't nest Kanji, we should have no widthshowoffset. */
	    assert(ci->widthshowoffset == 0);

	    if (ch == modifiers->c) {
	        IncrPos(x, y, modifiers->cdelta);
	    }
	}
    }				/* End of the line. */


    /* Undo the addition of fraction(1,2) above. */

    Point_2D(ri_get_finalpos(ri), x - ONEHALF, y - ONEHALF);

    ri_set_nglyphs(ri, glyphCount);

    if (glyphCount == 0)
	return 0;

    /*
     * Fill in the other slots of the rendering info structure.  If the font
     * is left to right, monotonic, and we did not use any modifiers in
     * rendering it, the bounding box can be computed simply from the first
     * and last positions of the pen.
     */

    if (f->left_to_right && f->monotonic && !modifiers) {
	Point_2D(ri_get_origin(ri),
		  cp.x - fracti(f->origin.x),
		  cp.y - fracti(f->origin.y));

	assert(ri->ri_finalpos.y == cp.y);
	Point_2D(ri_get_dimensions(ri),
		  x + fracti(f->size.x + 1) - cp.x + fracti(f->origin.x),
		  fracti(f->size.y + 1));

	ri_set_optimizations(ri, (GLYPH_opt) 0);
#ifdef DEBUG
	/* Confirm that the bounding box will work. */

	{
	    int         minX;
	    int         minY;
	    int         maxX;
	    int         maxY;

	    ri_gr = ri_get_glyph_refs(ri);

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
	    
	    assert(floorfr(ri->ri_origin.x) <= minX);
	    assert(floorfr(ri->ri_origin.y) <= minY);
	    assert(floorfr(ri->ri_dimensions.x) >= (maxX - minX));
	    assert(floorfr(ri->ri_dimensions.y) >= (maxY - minY));
	}
#endif /* DEBUG */
    } else {
	/* Otherwise, we need to walk through the glyphs again. */

	int         minX;
	int         minY;
	int         maxX;
	int         maxY;

	minX = maxX = roundfr(cp.x);
	minY = maxY = roundfr(cp.y);

	ri_gr = ri_get_glyph_refs(ri);

	while (--glyphCount >= 0) {
	    update_bbox(&minX, &maxX, ri_gr->gr_x);
	    update_bbox(&minY, &maxY, ri_gr->gr_y);
	    update_bbox(&minX, &maxX, ri_gr->gr_x +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH));
	    update_bbox(&minY, &maxY, ri_gr->gr_y +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT));
	    ri_gr++;
	}

	Point_I2D(ri_get_origin(ri), minX, minY);

	Point_I2D(ri_get_dimensions(ri), maxX - minX, maxY - minY);

	ri_set_optimizations(ri, (GLYPH_opt) 0);
    }

    return nbytes;
}

Sgn32
cv_text_width_euc(f, charcode, str, size, ri, ci)
    FONT        f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    Real        xw,
                yw;		/* Accumulated widths */
    unsigned    ch;
    int		nbytes = size;

    if (charcode >= 0 || ci->esccode >= 0)
	return -1;

    if (size < 0)
	size = strlen((char *) str);

    xw = yw = 0;

    while (--size >= 0) {
	register struct wglyph *wg;

	EUC_GET_CHAR(ch, str, size, continue);

	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, 0, 0,
			       BC_WIDTH_ONLY);

	IncrPos(xw, yw, wg->width);
    }

    Point_2D(ri_get_finalpos(ri), xw, yw);
    return nbytes;
}

Sgn32
cv_text_bbox_euc(f, charcode, str, size, ri, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register Unsgn16 *remap = ci->curfont->remap;
    register Unsgn16 offset = ci->curfont->offset;
    register struct wglyph *wg;
    register unsigned short ch;
    GLYPH       glyph;
    fract       minX = 0,
                minY = 0;
    fract       maxX = 0,
                maxY = 0;
    int         xpos,
                ypos;
    Real        x,
                y;
    int		nbytes = size,
		glyphCount;

    if (charcode >= 0 || ci->esccode >= 0)
	return -1;

    if (size <= 0)
	return 0;

    /* Prime bbox with first character */

    size--;
    EUC_GET_CHAR(ch, str, size, return -1);
    font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, 0, 0,
			   BC_WIDTH_AND_SIZE_ONLY);

    xpos = -wg->origin.x;
    ypos = -wg->origin.y;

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

    x = y = 0;
    IncrPos(x, y, wg->width);

    glyphCount = 1;

    while (--size >= 0) {
	EUC_GET_CHAR(ch, str, size, return -1);
	font_get_mapped_wglyph(wg, f, ci, ch, remap, offset, x, y,
			       BC_WIDTH_AND_SIZE_ONLY);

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

    Point_2D(ri_get_origin(ri), minX, minY);
    Point_2D(ri_get_dimensions(ri), maxX - minX, maxY - minY);
    Point_2D(ri_get_finalpos(ri), x, y);
    ri_set_nglyphs(ri, ri_get_nglyphs(ri) + glyphCount);

    return nbytes;
}

/* ARGSUSED */
Sgn32
cv_text_glyphs_euc(f, str, size, remap, glyph_refs, chars)
    FONT        f;
    unsigned char *str;
    int         size;
    unsigned short *remap;
    GLYPH_REF  *glyph_refs;
    unsigned short *chars;
{
#ifdef notyet
    register int glyphCount = 0;

    assert(size >= 0);

    while (--size > 0) {
	register unsigned short ch;

	EUC_GET_CHAR(ch, str, size, continue);

	if (remap)
	    ch = remap[ch];

	if (ch >= f->nglyphs) {
	    (glyph_refs++)->gr_glyph = (GLYPH) & cv_EmptyWGlyph;
	    *chars++ = 0;
	} else {
	    (glyph_refs++)->gr_glyph = (GLYPH) & f->glyphs[ch];
	    *chars++ = ch;
	}

	glyphCount++;
    }
    return glyphCount;
#endif notyet
    return 0;
}

Sgn32
cv_text_charpath_euc(f, charcode, str, size, gc, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register GRAPHICS_CONTEXT gc;
    register CALC_INFO *ci;
{
    if (charcode >= 0 || ci->esccode >= 0)
	return -1;

    return size;
}

Sgn32
cv_text_cshow_euc(f, charcode, str, size, gc, ci)
    register FONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register GRAPHICS_CONTEXT gc;
    register CALC_INFO *ci;
{
    if (charcode >= 0 || ci->esccode >= 0)
	return -1;

    return size;
}
