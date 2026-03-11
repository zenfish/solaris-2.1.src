#ifndef lint
static char sccsid[] = "@(#)writevfont.c 23.5 91/03/25 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

/*-
	Write a vfont file

	writevfont.c, Mon Jun 10 15:12:46 1985
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#ifdef SYSV
#include "vfont.h"
#else
#include <vfont.h>
#endif
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>


#define bmsize(g) ((((int)g->gl_WIDTH + 7) >> 3)*g->gl_HEIGHT)

writevfont(f, name)
    FONT f;
    char       *name;
{
    static	int	remap[NUM_DISPATCH];
    struct	header 	h;
    static	struct	dispatch	disparray[NUM_DISPATCH];
    struct dispatch d;
    char	*fname;
    int         nglyphs = NUM_DISPATCH < f->nglyphs ? NUM_DISPATCH : f->nglyphs;
    int		enc;
    register	i;
    register    j;
    register	offset = 0;
    register 	GLYPH	g;
    register	size;
    register	wsize;
    register	FILE *out = fopen(name, "w");
    char	*FontCharacterName();

    if (out == 0)
	return -1;

    /* Write out header information. */

    h.size = 0;
    for (i = nglyphs; i-- != 0;)
        if (f->glyphs[i].glyph)
	    h.size += bmsize(f->glyphs[i].glyph);
    h.magic = VFONT_MAGIC;
    h.maxx = f->size.x;
    h.maxy = f->size.y;
    h.xtend = 0;
    fwrite(&h, sizeof h, 1, out);

    /* if source font has Adobe encoding, convert to ISOLatin1.	*/

    if (f->encoding == AdobeEncoding) {
	for(i = 0; i < (int)f->nglyphs; i++) {
	    fname = FontCharacterName(f, i, &enc);
	    if ((enc >= 0) && (enc < NUM_DISPATCH))
		if ((g = f->glyphs[i].glyph) != 0) {
		    disparray[enc].nbytes = bmsize(g);
		    disparray[enc].up = f->glyphs[i].origin.y;
		    disparray[enc].left = f->glyphs[i].origin.x;
		    disparray[enc].right = g->gl_WIDTH - disparray[enc].left;
		    disparray[enc].down = g->gl_HEIGHT - disparray[enc].up;
		    disparray[enc].width = cfloorfr(f->glyphs[i].width.x);
		    remap[enc] = i;
		}
	}

	/* Calculate offsets & write out array of dispatch structs. */

	for(i = 0; i < NUM_DISPATCH; i++) {
	    disparray[i].addr = offset;
	    offset += disparray[i].nbytes;
	    fwrite(&disparray[i], sizeof disparray[i], 1, out);
	}

	/* Write glyphs. */

	for (i = 0; i < NUM_DISPATCH; i++) {
	    if(g = f->glyphs[remap[i]].glyph) {
	        size = (((int)g->gl_WIDTH + 7) >> 3);
	        wsize = (((int)g->gl_WIDTH + 15) >> 4);
	        for (j = 0; j < (int)g->gl_HEIGHT; j++)
	            fwrite(((short *) (g + 1)) + j * wsize, size, 1, out);
		}
	}
     } else {

        /* Otherwise assume user knows what he wants. */

	for (i = 0; i < NUM_DISPATCH; i++) {
	    if (i < (int)f->nglyphs && (g = f->glyphs[i].glyph) != 0) {
		d.up = f->glyphs[i].origin.y;
		d.left = f->glyphs[i].origin.x;
		d.right = g->gl_WIDTH - d.left;
		d.down = g->gl_HEIGHT - d.up;
		d.addr = offset;
		d.nbytes = bmsize(g);
		offset += d.nbytes;
		d.width = cfloorfr(f->glyphs[i].width.x);
	    } else {
		d.addr = 0;
		d.nbytes = 0;
		d.up = 0;
		d.left = 0;
		d.right = 0;
		d.down = 0;
		d.width = 0;
	    }
	    fwrite(&d, sizeof d, 1, out);
	}
	for (i = 0; i < NUM_DISPATCH; i++) {
	    if (i < (int)f->nglyphs && (g = f->glyphs[i].glyph) != 0) {
		register    j;
		register    size = (((int)g->gl_WIDTH + 7) >> 3);
		register    wsize = (((int)g->gl_WIDTH + 15) >> 4);
		for (j = 0; j < (int)g->gl_HEIGHT; j++)
		    fwrite(((short *) (g + 1)) + j * wsize, size, 1, out);
	    }
	}
    }
    fclose(out);
    return 0;
}
