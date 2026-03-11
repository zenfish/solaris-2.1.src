#ident "@(#)text_esc.c	1.8 92/02/14 LIBCSCRIPT SMI"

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
 * implementation of escape mapping composite font method
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"		/* includes shapes */
#include <cscript/cs_psfont.h>	/* includes cs_font.h */
#include <cscript/cs_context.h>

#include <NeWS/PostScript.h>

#include "textrend.h"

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

static      Sgn32
cv_doit_esc(type, f, charcode, str, size, ri, ci)
    int         type;
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    register int ec = ci->esccode;
    register Unsgn16 *remap = ci->curfont->remap;
    unsigned char *orig_str = str;
    unsigned int prev_font_num = -1;
    compfont_declare_child_vars;

    assert(size >= 0);

    if (charcode >= 0) {
	/* Can't descend from a non-escchar mapped font. */
	return -1;
    }
    if (ec < 0) {
	/* Esccode hasn't been defined, use this font's esccode. */
	ec = ci->esccode = f->fam.compfamily->enc.escchar;
    }
    while (size > 0) {
	FONT        fo;
	int         ret;
	unsigned int font_num = 0;
	PSFONT      childfont;
	POINT_F2D   transpt;
	fract       tx, ty;
	CONTEXT     ctx;

	if (*str == ec) {
	    if ((size -= 2) < 0) {
		/* Escape code with no font number. */
		return -1;
	    }
	    str++;
	    if ((font_num = *str++) == ec) {
		/* <esc><esc> */
		break;
	    }
	}
	if (prev_font_num != font_num) {
	    compfont_get_child_font(&fo, &childfont, f, font_num,
				    remap, &transpt);
	    if (!childfont->simplescale) {
		tx = fractf(transpt.x);
		ty = fractf(transpt.y);
	    } else {
		tx = 0;
		ty = 0;
	    }
	    prev_font_num = font_num;
	}

	assert(fo != NULL);
	ci->curfont = childfont;

	switch (type) {
	case CALC_RI:
	    ci->widthshowoffset = 256 * font_num;
	    ri_get_finalpos(ri)->x += tx;
	    ri_get_finalpos(ri)->y += ty;
	    ret = font_calc_rendering_info(fo, -1, str, size, ri, ci);
	    ri_get_finalpos(ri)->x -= tx;
	    ri_get_finalpos(ri)->y -= ty;
	    break;
	case CALC_STRINGWIDTH:
	    ret = font_calc_stringwidth(fo, -1, str, size, ri, ci);
	    break;
	case CALC_BBOX:
	    ri_get_finalpos(ri)->x += tx;
	    ri_get_finalpos(ri)->y += ty;
	    ret = font_calc_bbox(fo, -1, str, size, ri, ci);
	    ri_get_finalpos(ri)->x -= tx;
	    ri_get_finalpos(ri)->y -= ty;
	    break;
	case DRAW_CHARPATH:
	    if (!childfont->simplescale) {
		ctx = gc_get_context((GRAPHICS_CONTEXT) ri);
		Draw_F2D(ctx, PT_MOVEREL,
			 childfont->matrix[2][0],
			 childfont->matrix[2][1]);
	    }
	    ret = font_draw_charpath(fo, -1, str, size, ri, ci);
	    if (!childfont->simplescale) {
		Draw_F2D(ctx, PT_MOVEREL,
			 -childfont->matrix[2][0],
			 -childfont->matrix[2][1]);
	    }
	    break;
	case DO_CSHOW:
	    ret = font_do_cshow(fo, -1, str, size, ri, ci);
	    break;
	}

	if (ret < 0) {
	    /* Propagate the error to the top. */
	    return ret;
	}
	size -= ret;
	str += ret;
    }

    return (str - orig_str);
}

Sgn32
cv_text_ri_esc(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_esc(CALC_RI, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_width_esc(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_esc(CALC_STRINGWIDTH, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_bbox_esc(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_esc(CALC_BBOX, f, charcode, str, size, ri, ci);
}

/* ARGSUSED */
Sgn32
cv_text_glyphs_esc(f, str, size, remap, glyph_refs, chars)
    FONT        f;
    unsigned char *str;
    int         size;
    unsigned short *remap;
    GLYPH_REF  *glyph_refs;
    unsigned short *chars;
{
    return 0;
}

Sgn32
cv_text_charpath_esc(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_esc(DRAW_CHARPATH, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_cshow_esc(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_esc(DO_CSHOW, f, charcode, str, size, ri, ci);
}
