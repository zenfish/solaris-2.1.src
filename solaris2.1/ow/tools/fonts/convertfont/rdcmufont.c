#ifndef lint
static char sccsid[] = "@(#)rdcmufont.c 23.8 92/08/17 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc. 
 */

/*-
	Read a font in CMU's funny format
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <ctype.h>
#include <sys/types.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include "cmufont.h"

FONT
cst_readcmufont(cf)
    register struct cmufont *cf;
{
    register FONT f;
    register	  fsize;

    /*
     * Use falloc() since we're not in the server here.  When
     * a font is read in for use, the server Core processing
     * will constructs REFs, etc. and do the right thing.
     */
    fsize = sizeof *f + cf->size * sizeof f->glyphs[0];
    f = (FONT)falloc(fsize);
    memset((char *)f, 0, fsize);
    f->type = cs_font_type;
    f->access = full_access;
    f->refcount = 1;

    f->u.magic = FONT_MAGIC;
    f->ftype = LRbitmapFont;
    f->encoding = ASCIIencoding;
    f->printermatched = 0;
    f->fsize = fsize;
    {
	char        buf[200];
	register char *s = cf->fn.fname, *d = buf;
	int         length;

	while (*s && s < &cf->fn.fname[cmufnamesize])
	    *d++ = *s++;
	if (strncmp(d - 5, "Roman", 5) == 0) {
	    d -= 5;
	if (cf->fn.flags == 0)
	    for (s = "-Roman"; *s; *d++ = *s++);
	}
	if (cf->fn.flags & BoldFace)
	    for (s = "-Bold"; *s; *d++ = *s++);
	if (cf->fn.flags & ItalicFace)
	    for (s = "-Italic"; *s; *d++ = *s++);
	if (cf->fn.flags & FixedWidthFace)
	    for (s = "-Fixed"; *s; *d++ = *s++);
	*d++ = 0;
	if (islower(buf[0]))
	    buf[0] += 'A' - 'a';
	length = strlen(buf) + 1;
	f->fam.name = (char *) falloc(length);
	memcpy(f->fam.name, buf, length);
    }
    f->matrix[0][0] = cf->fn.height;
    f->matrix[0][1] = 0;
    f->matrix[1][0] = 0;
    f->matrix[1][1] = f->matrix[0][0];
    f->comment.owner = "Originally CMU/ITC font.";
    f->nglyphs = cf->size;
    {
	register    i;
	for (i = 0; i < (int)f->nglyphs; i++)
	    if (i>=' ' && cf->chars[i].goff && cf->chars[i].soff) {
		register GLYPH g;
		register struct cmubmiconsp *sp;
		register struct cmuicongp *gp;
		unsigned short *top;
		int         colcnt, rowcnt, colreset, rowreset;
		int         gsize;

		sp = (struct cmubmiconsp *) (((int) &cf->chars[i]) + 
					cf->chars[i].soff);
		gp = (struct cmuicongp *) (((int) &cf->chars[i]) + 
					cf->chars[i].goff);
		colreset = ((int)sp->sx + 15) >> 4;
		rowreset = sp->sy;
		gsize = sizeof *g + rowreset * colreset * sizeof(short);
		g = (GLYPH) falloc(gsize);
		f->glyphs[i].glyph = g;
		f->glyphs[i].origin.x = sp->ox;
		f->glyphs[i].origin.y = sp->oy;
		g->gl_TYPE = RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_16;
		g->gl_WIDTH = sp->sx;
		g->gl_HEIGHT = sp->sy;
		Get_Glyph_Size(g);
		f->glyphs[i].width.x = fracti(gp->width.x);
		f->glyphs[i].width.y = fracti(gp->width.y);

		gp = (struct cmuicongp *) sp->bits;
		top = ((unsigned short *) (g+1));
		for (colcnt = colreset; --colcnt >= 0;) {
		    sp = (struct cmubmiconsp *) top;
		    top++;
		    for (rowcnt = rowreset; --rowcnt >= 0;) {
			*sp = *((struct cmubmiconsp *)gp);
			gp++;
			sp = (struct cmubmiconsp *)((int) sp + colreset);
		    }
		}
	    }
	    else
		f->glyphs[i].glyph = 0;
    }
    return f;
}
