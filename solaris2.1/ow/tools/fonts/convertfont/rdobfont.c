#ifndef lint
static char sccsid[] = "@(#)rdobfont.c 23.6 92/08/17 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc. 
 */

/*-
	Read old PostScript binary font

 */

#include <config/generic.h>
#include <portable/portable.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include "oldfont.h"

struct font *
unpackobfont(f)
    register struct oldfont *f;
{
    register    i;
    register struct oldwglyph *og;
    register struct wglyph *g;
    register struct font *new;

    /*
     * Use falloc() since we're not in the server here.  When
     * a font is read in for use, the server Core processing
     * will constructs REFs, etc. and do the right thing.
     */
    i = sizeof *new + f->nglyphs * sizeof(struct wglyph);
    new = (FONT)falloc(i);
    memset((char *)new, 0, i);

    new->type = cs_font_type;
    new->access = full_access;
    new->refcount = 1;

    new->u.magic = FONT_MAGIC;
    if (f->name) new->fam.name = f->name + (int) f;
    if (f->comment)
	new->comment.owner = f->comment + (int) f;
    new->ftype = f->type;
    new->fsize = i;
    new->encoding = f->encoding;
    new->left_to_right = f->left_to_right;
    new->narrow = f->narrow;
    new->fixed_width = f->fixed_width;
    new->printermatched = f->printermatched;
    new->monotonic = f->monotonic;
    new->origin = f->origin;
    new->size = f->size;
    new->nglyphs = f->nglyphs;
    new->matrix[0][0] = f->matrix[0][0];
    new->matrix[0][1] = f->matrix[0][1];
    new->matrix[1][0] = f->matrix[1][0];
    new->matrix[1][1] = f->matrix[1][1];
    new->ascent.y = fracti(new->origin.y);
    new->descent.y = fracti(new->origin.y - new->size.y);
    g = new->glyphs;
    og = f->glyphs;
    for (i = 0; i < f->nglyphs; i++, g++, og++) {
	g->width = og->width;
	if (og->glyph) {
	    * (int *) &og->glyph += (int) f;
	    g->origin = og->glyph->origin;
	    g->glyph = (GLYPH) falloc(sizeof *g->glyph + og->glyph->length);
	    g->glyph->gl_TYPE = RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_16;
	    g->glyph->gl_WIDTH = og->glyph->size.x;
	    g->glyph->gl_HEIGHT = og->glyph->size.y;
	    g->glyph->gl_empty = 0;
	    Get_Glyph_Size(g->glyph);
	    memcpy(((char *)g->glyph) + sizeof *g->glyph,
		((char *)og->glyph) + sizeof *og->glyph,
		og->glyph->size.y*(((og->glyph->size.x+15)>>3)&~1));
	    g->glyph->gl_TYPE = RAS_DEPTH_1 | ((og->glyph->size.x-1) & 0x10 ? RAS_ALIGN_32 : RAS_ALIGN_16);
	}
    }
    return new;
}
