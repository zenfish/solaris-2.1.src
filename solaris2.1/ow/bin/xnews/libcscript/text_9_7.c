#ident "@(#)text_9_7.c	1.8 92/02/14 LIBCSCRIPT SMI"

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
 * implementation of 97 mapping composite font methods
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
cv_doit_9_7(type, f, charcode, str, size, ri, ci)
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
    int         nbytes;		/* bytes to be rendered */
    compfont_declare_child_vars;

    assert(size >= 0);

    ci->esccode = -1;

    /*
     * Loop through all the characters and fill in the rendering
     * info.
     */

    do {
	REF         ref;
	unsigned int font_num,
	            twobytes;
	int         char_num;
	FONT        fo;
	int         ret;	/* used bytes by child font */
	PSFONT      childfont;
	POINT_F2D   transpt;
	fract       tx, ty;
	CONTEXT     ctx;

	if (charcode < 0) {
	    if (!size || *str == ec)
		break;
	    if ((size -= 2) < 0) {
		/* Font number, but no character number. */
		return -1;
	    }
	    twobytes = *str++ << 8;
	} else {
	    if (--size < 0) {
		/* Font number, but no character number. */
		return -1;
	    }
	    twobytes = charcode << 8;
	}
	twobytes |= *str++;
	font_num = (twobytes >> 7) & 0x01ff;
	char_num = twobytes & 0x007f;

	compfont_get_child_font(&fo, &childfont, f, font_num,
				remap, &transpt);

	assert(fo != NULL);
	ci->curfont = childfont;

	switch (type) {
	case CALC_RI:
	    ci->widthshowoffset = 128 * font_num;
	    if (!childfont->simplescale) {
		tx = fractf(transpt.x);
		ty = fractf(transpt.y);
		ri_get_finalpos(ri)->x += tx;
		ri_get_finalpos(ri)->y += ty;
	    }
	    ret = font_calc_rendering_info(fo, char_num, str, size, ri, ci);
	    if (!childfont->simplescale) {
		ri_get_finalpos(ri)->x -= tx;
		ri_get_finalpos(ri)->y -= ty;
	    }
	    break;
	case CALC_STRINGWIDTH:
	    ret = font_calc_stringwidth(fo, char_num, str, size, ri, ci);
	    break;
	case CALC_BBOX:
	    if (!childfont->simplescale) {
		tx = fractf(transpt.x);
		ty = fractf(transpt.y);
		ri_get_finalpos(ri)->x += tx;
		ri_get_finalpos(ri)->y += ty;
	    }
	    ret = font_calc_bbox(fo, char_num, str, size, ri, ci);
	    if (!childfont->simplescale) {
		ri_get_finalpos(ri)->x -= tx;
		ri_get_finalpos(ri)->y -= ty;
	    }
	    break;
	case DRAW_CHARPATH:
	    if (!childfont->simplescale) {
		ctx = gc_get_context((GRAPHICS_CONTEXT) ri);
		Draw_F2D(ctx, PT_MOVEREL,
			 childfont->matrix[2][0],
			 childfont->matrix[2][1]);
	    }
	    ret = font_draw_charpath(fo, char_num, str, size, ri, ci);
	    if (!childfont->simplescale) {
		Draw_F2D(ctx, PT_MOVEREL,
			 -childfont->matrix[2][0],
			 -childfont->matrix[2][1]);
	    }
	    break;
	case DO_CSHOW:
	    ret = font_do_cshow(fo, char_num, str, size, ri, ci);
	    break;
	}

	if (ret < 0) {
	    /* Propagate the error to the top. */
	    return ret;
	}
	size -= ret;
	str += ret;
    } while (charcode < 0 && size > 0);

    ci->esccode = ec;

    return (str - orig_str);
}

Sgn32
cv_text_ri_9_7(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_9_7(CALC_RI, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_width_9_7(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_9_7(CALC_STRINGWIDTH, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_bbox_9_7(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_9_7(CALC_BBOX, f, charcode, str, size, ri, ci);
}

/* ARGSUSED */
Sgn32
cv_text_glyphs_9_7(f, str, size, remap, glyph_refs, chars)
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
cv_text_charpath_9_7(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_9_7(DRAW_CHARPATH, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_cshow_9_7(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_9_7(DO_CSHOW, f, charcode, str, size, ri, ci);
}

