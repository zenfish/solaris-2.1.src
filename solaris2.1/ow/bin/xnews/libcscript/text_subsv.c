#ident "@(#)text_subsv.c	1.10 92/02/14 LIBCSCRIPT SMI"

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
 * implementation of subsvector mapping composite font methods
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
cv_doit_subsv(type, f, charcode, str, size, ri, ci)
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

    unsigned char *subsvector;
    int         nextract;
    int         svlen;
    int         nrange;
    int        *range_tbl;
    int         i,
                j,
                n;
    compfont_declare_child_vars;

    assert(size >= 0);

    ci->esccode = -1;
	
    subsvector = corpus_of(f->fam.compfamily->enc.subsvector)->corpus.string.chars;
    nextract = subsvector[0] + 1;	/* # of bytes to be extracted */
    svlen = corpus_of(f->fam.compfamily->enc.subsvector)->corpus.string.size;
    if ((svlen - 1) % nextract != 0) {
	/* Propagate the error to the top. */
	return -1;
    }
    nrange = (svlen - 1) / nextract;

    range_tbl = (int *) ALLOCATE_LOCAL(nrange * sizeof(int));
    for (i = 0; i < nrange; i++) {
	for (j = 0, n = 0; j < nextract; j++) {
	    n = n * 256 + subsvector[i * nextract + 1 + j];
	}
	*(range_tbl + i) = (i == 0 ? n : *(range_tbl + i - 1) + n);
    }

    /*
     * Loop through all the characters and fill in the rendering
     * info.
     */

    do {
	REF         ref;
	int         font_num;
	int         char_num,
	            ex;
	FONT        fo;
	int         ret;	/* used bytes by child font */
	PSFONT      childfont;
	POINT_F2D   transpt;
	fract       tx, ty;
	CONTEXT     ctx;

	if (charcode < 0) {
	    if (!size || *str == ec)
		break;
	    if ((size -= nextract) < 0) {
		/* Font number, but no character number. */
		return -1;
	    }
	    for (i = 0, ex = 0; i < nextract; i++) {
		ex = ex * 256 + *str++;
	    }
	} else {
	    if ((size -= (nextract - 1)) < 0) {
		/* Font number, but no character number. */
		return -1;
	    }
	    for (i = 0, ex = charcode; i < nextract - 1; i++) {
		ex = ex * 256 + *str++;
	    }
	}

	for (i = 0, font_num = -1; i < nrange; i++) {
	    if (ex < range_tbl[i]) {
		font_num = i;
		break;
	    }
	}

	if (font_num == -1) {
	    font_num = i;
	}
	if (font_num == 0)
	    char_num = ex;
	else
	    char_num = ex - range_tbl[font_num - 1];

	compfont_get_child_font(&fo, &childfont, f, font_num,
				remap, &transpt);

	assert(fo != NULL);
	ci->curfont = childfont;

	switch (type) {
	case CALC_RI:
	    ci->widthshowoffset = 256 * font_num;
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

    DEALLOCATE_LOCAL(range_tbl);

    ci->esccode = ec;

    return (str - orig_str);
}

Sgn32
cv_text_ri_subsv(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_subsv(CALC_RI, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_width_subsv(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_subsv(CALC_STRINGWIDTH, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_bbox_subsv(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_subsv(CALC_BBOX, f, charcode, str, size, ri, ci);
}

/* ARGSUSED */
Sgn32
cv_text_glyphs_subsv(f, str, size, remap, glyph_refs, chars)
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
cv_text_charpath_subsv(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_subsv(DRAW_CHARPATH, f, charcode, str, size, ri, ci);
}

Sgn32
cv_text_cshow_subsv(f, charcode, str, size, ri, ci)
    register COMPFONT f;
    register int charcode;
    register unsigned char *str;
    register int size;
    register RENDERING_INFO *ri;
    register CALC_INFO *ci;
{
    return cv_doit_subsv(DO_CSHOW, f, charcode, str, size, ri, ci);
}
