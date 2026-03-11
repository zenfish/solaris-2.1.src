#ifndef lint
static char sccsid[] = "@(#)writebfont.c 23.11 92/06/29 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

/*-
	Write a font in PostScript binary format

	writebfont.c, Tue Nov 19 15:43:19 1985
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>

#include "writebfont.h"

extern XFONT_PROP *sproperties;
extern char	  *stringprops;

/*
 *	Write out a binary font file that has the font structure plus
 *	all the glyphs and properties laid out one behind the other.
 *	This involves having to calculate the offsets for the various
 *	pointers so that when the file is read into memory the pointers
 *	can be corrected.
 */

writebfont(f, name)
    register FONT f;
    char       *name;
{
    void fractf_array();
    register FILE *out = fopen(name, "w");
    register struct wglyph *g;
    register    i;

    struct font temp;	/* Font header with offsets instead of pointers */

    int		pos;	/* Eventual location in binary file */
    int		stringpos; /* Eventual location of start of property strings */
    int 	nstring = 0;  
    int 	glyphCount;
    int 	len;
    XFONT_PROP *sprop_offsets; /* offset locations of property strings */
    /*
     *	Size of the various elements that make up the binary file.
     */

#define fsize (sizeof temp - sizeof temp.glyphs)	/* Font structure */
    int		csize;					/* Comments */
    int		ssize;					/* String prop size */
    int		psize;					/* Properties */
    int		nsize;					/* Family name */
    int		round;					/* bytes to align */
    int		round2 = 0;				/* bytes to align */
    int		actualGlyphs;				/* how many really? */
    
    if (out == 0)
	return -1;

    actualGlyphs = f->nglyphs;

    if (f->encoding == MatrixEncoding)
	f->nglyphs = X11_n2dChars(f);
    else {
	if (f->nglyphs <= 256) {
	    f->firstRow = f->lastRow = 0;
	    f->firstCol = 0;
	    f->lastCol = f->nglyphs - 1;
	}
    }
    temp = *f;
    temp.u.magic = FONT_MAGIC;

    /* Layout the comments following the font header and the glyphs */
    csize = 0;
    pos = fsize + f->nglyphs * sizeof(struct wglyph);
    if (f->comment.owner && f->comment.owner[0]) {
	csize = strlen(f->comment.owner) + 1;
	temp.comment.owner = (char *) pos;
	pos += csize;
    } else
	temp.comment.owner = 0;

    /* Next the family name */
    nsize = 0;
    if (f->fam.name && f->fam.name[0]) {
	nsize = strlen(f->fam.name) + 1;
	temp.fam.name = (char *) pos;
	pos += nsize;
    } else
	temp.fam.name = 0;

    /* Count and size the string properties */
    ssize = 0;
    if (sproperties) {
        for(nstring = 0; sproperties[nstring].name != 0L; nstring++) {
	    ssize += strlen(sproperties[nstring].name) + 1;
	    if (stringprops[nstring])
	        ssize += strlen(sproperties[nstring].value) + 1;
	}
        stringpos = pos;
        sproperties[nstring].value = (Unsgn32)stringpos;
        pos += ssize;
    }

    /* Find out how many bytes needed to align to the next word boundary */
    round = pos;
    pos = (pos + 3) & ~3;
    round = pos - round;

    /* Layout the properties */
    psize = 0;
    if (f->properties) {
	for(; f->properties[psize].name != 0L; psize++)
	    /* Do nothing */ ;

	psize = (psize + 1)*sizeof(XFONT_PROP);
	temp.properties = (XFONT_PROP *) pos;

	/* Stringed properties follow regular properties which is followed
	 * by the stringprops boolean array.  This allows the font
	 * to work with older servers which stop reading properties upon
	 * detecting the null.
	 */
	if (sproperties) {

	    /* Simple props + stringed props + stringprops char array */
	    pos += psize + (nstring + 1)*sizeof(XFONT_PROP) + nstring + 1;

	    /* align to the next word boundary */
	    round2 = pos;
	    pos = (pos + 3) & ~3;
	    round2 = pos - round2;
	} else {
	    pos += psize;
	}
    } else
	temp.properties = 0;

    /*
     * Convert internal float matrix to external fract representation.
     * REMIND: assumes sizeof(float) == sizeof(fract).
     */
    fractf_array(temp.matrix, sizeof(temp.matrix)/sizeof(float));

    /* Start writing out the file now we know where the offsets are. */
    fwrite(&temp, fsize, 1, out);
    glyphCount = 0;

    for (i = 0; i < actualGlyphs; i++) {
	struct wglyph t;
	static      flag;

	if (f->encoding == MatrixEncoding) {
	    unsigned char row = (i >> 8) & 0xff;
	    unsigned char col = i & 0xff;
	    if ((row < f->firstRow) || (row > f->lastRow) ||
		(col < f->firstCol) || (col > f->lastCol)) {
		continue;
	    }
	}

	if ((pos & 3) && flag == 0)
	    fprintf(stderr, "Alignment problem @%d\n", i), flag = 1;

	t = *(g = &f->glyphs[i]);
	if (g->glyph) {
	    t.glyph = (GLYPH) pos;
	    if ((g->glyph->gl_TYPE & RAS_ALIGN_16)
		    && g->glyph->gl_WIDTH > 16) {
		g->glyph->gl_TYPE = g->glyph->gl_TYPE & ~RAS_ALIGN_16 | RAS_ALIGN_32;
		if (((g->glyph->gl_WIDTH - 1) & 0x10) == 0) {
		    GLYPH       ng = (GLYPH) falloc(Get_Glyph_Size(g->glyph));
		    register    row;
		    int     	owidth =
				(((int)g->glyph->gl_WIDTH + 15) >> 3) & ~1;
		    int         nwidth =
				(((int)g->glyph->gl_WIDTH + 31) >> 3) & ~3;
		    memset(ng, 0, Get_Glyph_Size(g->glyph));
		    *ng = *g->glyph;
		    for (row = 0; row < (int)ng->gl_HEIGHT; row++)
			memcpy((char *) (ng + 1) + row * nwidth,
				(char *) (g->glyph + 1) + row * owidth,
			      	owidth);
		    g->glyph = ng;
		}
	    }
	    pos += Get_Glyph_Size(g->glyph);
	    if (g->glyph->gl_WIDTH & 15) {
		register short clrow;
#ifdef LITTLEENDIAN
		register short mask = ~(0xFFFF << (g->glyph->gl_WIDTH & 15));
#else
		register short mask = (0xFFFF0000 >> (g->glyph->gl_WIDTH & 15));
#endif
		for (clrow = g->glyph->gl_HEIGHT; clrow > 0; --clrow)
		    *(short *) ((char *) (g->glyph + 1)
				+ clrow * g->glyph->gl_LINEBYTES - 2) &= mask;
	    }
	} else
	    t.glyph = 0;

	glyphCount++;
	fwrite(&t, sizeof t, 1, out);
    }

    assert(glyphCount <= (int)f->nglyphs);

    if (glyphCount < (int)f->nglyphs) {
	struct wglyph t;

	memset(&t, 0, sizeof(t));
	while (glyphCount++ < (int)f->nglyphs)
	    fwrite(&t, sizeof t, 1, out);
    }

    if (csize)
	fwrite(f->comment.owner, csize, 1, out);
    if (nsize)
	fwrite(f->fam.name, nsize, 1, out);
    if (ssize) {
	/* make a copy so that we can free strings later */
	sprop_offsets = (XFONT_PROP *)
			malloc((nstring + 1) * sizeof(XFONT_PROP));
        for(i = 0; i < nstring; i++) {
	    len = strlen(sproperties[i].name) + 1;
	    fwrite((char *)sproperties[i].name, len, 1, out);
	    sprop_offsets[i].name = (Unsgn32)stringpos;
	    stringpos += len;
	    if (stringprops[i]) {
	        len = strlen(sproperties[i].value) + 1;
	        fwrite((char *)sproperties[i].value, len, 1, out);
	        sprop_offsets[i].value = (Unsgn32)stringpos;
	        stringpos += len;
	    } else {
	        sprop_offsets[i].value = sproperties[i].value;
	    }
	}
	sprop_offsets[nstring].name = sproperties[nstring].name;
	sprop_offsets[nstring].value = sproperties[nstring].value;
    }
    while (--round >= 0)
	putc(0, out);
    if (psize) {
	fwrite(f->properties, psize, 1, out);
        if (sproperties) {
	    fwrite(sprop_offsets, (nstring + 1)*sizeof(XFONT_PROP), 1, out);
	    fwrite(stringprops, nstring + 1, 1, out);
	    free(sprop_offsets);
	}
    }
    while (--round2 >= 0)
	putc(0, out);

    for (i = 0; i < actualGlyphs; i++) {
	if (f->encoding == MatrixEncoding) {
	    unsigned char row = (i >> 8) & 0xff;
	    unsigned char col = i & 0xff;
	    
	    if (row < f->firstRow || row > f->lastRow ||
		col < f->firstCol || col > f->lastCol) {
		assert(f->glyphs[i].glyph == 0);
		continue;
	    }
	}

	if ((g = &f->glyphs[i])->glyph)
	    fwrite(g->glyph, Get_Glyph_Size(g->glyph), 1, out);
    }

    fclose(out);

    return 1;
}

int
Get_Glyph_Size(g)
    register GLYPH g;
{
    register    w = g->gl_WIDTH;

    if ((g->gl_TYPE & RAS_ALIGN_16) && ((w - 1) & 0x10) != 0)
	g->gl_TYPE = g->gl_TYPE & ~RAS_ALIGN_16 | RAS_ALIGN_32;
    switch (g->gl_TYPE) {
    case RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_8:
    case RAS_OPT_SPEED | RAS_DEPTH_1 | RAS_ALIGN_8:
	w = (w + 7) >> 3;
	break;

    case RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_16:
    case RAS_OPT_SPEED | RAS_DEPTH_1 | RAS_ALIGN_16:
	w = (w + 7) >> 3;
	w = (w + 1) & ~1;
	break;

    case RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_32:
    case RAS_OPT_SPEED | RAS_DEPTH_1 | RAS_ALIGN_32:
	w = (w + 7) >> 3;
	w = (w + 3) & ~3;
	break;

    case RAS_OPT_SPACE | RAS_DEPTH_8 | RAS_ALIGN_16:
    case RAS_OPT_SPEED | RAS_DEPTH_8 | RAS_ALIGN_16:
	w = (w + 1) & ~1;
	break;

    case RAS_OPT_SPACE | RAS_DEPTH_8 | RAS_ALIGN_32:
    case RAS_OPT_SPEED | RAS_DEPTH_8 | RAS_ALIGN_32:
	w = (w + 3) & ~3;
	break;
    }
    g->gl_LINEBYTES = w;
    return ((w * g->gl_HEIGHT) + sizeof(struct sh_glyph) + 3) & ~3;
}

#define PSIZE (128*1024)

static struct pool {
    struct pool *next;
    char        space[PSIZE];
}          *proot, *pcurrent;
static long pleft;

void       *
falloc(size)
{
    size = (size + 3) & ~3;
    if (size > pleft) {
	register struct pool *pnew;
	if (size > PSIZE)
	    return (void *) malloc(size);
	if (pcurrent && pcurrent->next)
	    pnew = pcurrent->next;
	else {
	    pnew = (struct pool *) malloc(sizeof *pnew);
	    pnew->next = 0;
	    if (pcurrent)
		pcurrent->next = pnew;
	    else
		proot = pnew;
	}
	pcurrent = pnew;
	pleft = PSIZE;
    }
    pleft -= size;
    return (void *) (pcurrent->space + PSIZE - pleft - size);
}

ffreeall()
{
    if (pcurrent = proot)
	pleft = PSIZE;
    else
	pleft = 0;
}

void
fractf_array(flmat, len)
    register float *flmat;
    register int len;
{
    register fract *frmat = (fract *) flmat;
    register int i;

    for (i=0; i<len; i++, frmat++, flmat++)
        *frmat = (fractf(*flmat));
}


/* Server has its own assert functions which are expected by Core/defs.h,
 * so convertfont maintains private versions here.
 */

#ifdef DEBUG

/*
 * Supports server-specific assert functions (see assert_defs.h):
 *
 * assert(expr)		: abort if expr not true 
 * errorif(expr)	: abort if expr true
 * badarg(expr)		: abort if expr true
 * warningif(expr)	: warning if expr true
 */

/*
 * assert and abort
 */

int
assert_abort(type, x, exprstring, filename, lineno)
    int type, x, lineno;
    char *exprstring, *filename;
{
    char buf[1024];

    if (!x) {
        char *typestring;

	switch (type) {
	    default:
	    case ASSERT_FAILED:  typestring = "Assertion failed"; break;
	    case ASSERT_ERRORIF: typestring = "Error";            break;
	    case ASSERT_BADARG:  typestring = "Bad argument";     break;
	}

        (void)sprintf(buf, "%s: \"%s\" [file %s, line %d]",
		      typestring, exprstring, filename, lineno);
	(void)fprintf(stderr, buf);
    }
    return(0);
}

/*
 * assert and continue
 */

int
assert_cont(type, x, exprstring, filename, lineno)
    int type, x, lineno;
    char *exprstring, *filename;
{
    char buf[1024];

    if (!x) {
        char *typestring;

	switch (type) {
	    default:
	    case ASSERT_WARNINGIF: typestring = "Warning"; break;
	}

        (void)sprintf(buf, "%s: \"%s\" [file %s, line %d]",
		      typestring, exprstring, filename, lineno);
	(void)fprintf(stderr, buf);
    }
    return(0);
}

#endif /* DEBUG */
