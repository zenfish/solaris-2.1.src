#ifndef lint
static char sccsid[] = "@(#)writeafont.c 23.8 91/08/14 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

/*-
	Write ASCII (Adobe) format font.

	writeafont.c, Tue Nov 19 14:07:42 1985
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include <fontutil/NameMap.h>
#include <math.h>

extern unsigned char ReverseBitsInByte[256];

char       *
FontCharacterName(f, c, enc)
    register FONT f;
    int        *enc;
{
    static enum FontEncoding lastenc = (enum FontEncoding) - 1;
    static struct map_list *mlist;

    if (lastenc != f->encoding) {
	lastenc = f->encoding;
	switch (lastenc) {
	case AdobeSymbolEncoding:
	    mlist = find_map("symbol");
	    break;
	case DingbatsEncoding:
	    mlist = find_map("dingbats");
	    break;
	case AdobeEncoding:
	    mlist = find_map("latin");
	    break;
	default:
	    mlist = 0;
	}
    }
    if (mlist && c - 1 < mlist->maplength) {
	if (enc)
	    *enc = mlist->map[c - 1].index;
	return mlist->map[c - 1].name;
    }
    if (enc)
	*enc = c;
    return "<unknown>";
}

int         VerboseASCII;	/* True iff bitmaps should be written in
				 * verbose form (spaces and asterisks instead
				 * of hex) */

int
writeafont(f, name)
    register FONT f;
    char       *name;
{
    register FILE *out = fopen(name, "w");
    register GLYPH g;
    int         i;
    int		start;
    int		enc;

    if (out == 0)
	return -1;
    fprintf(out,
	    f->ftype == PrinterWidthFont ? "StartFontMetrics 1.0\n" : "StartFont 1.4\n");
    fprintf(out, "Comment %s\n",
	    f->comment.owner ? f->comment.owner : "No copyright information");
    fprintf(out, "Font %s\n", f->fam.name);
    /*
     * The size information doesn't take into account any possible rotation or
     * skew
     */
    if (f->ftype != PrinterWidthFont) {
	fprintf(out, "Size %d 72 72\n", irint(f->matrix[0][0]));
	if (irint(f->matrix[0][0]) != f->matrix[0][0]
		|| f->matrix[0][0] != f->matrix[1][1]
		|| f->matrix[1][0] != 0
		|| f->matrix[0][1] != 0
		|| f->matrix[2][0] != 0
		|| f->matrix[2][1] != 0)
	    fprintf(out, "Comment matrix %g %g %g %g %g %g\n",
		    f->matrix[0][0], f->matrix[0][1],
		    f->matrix[1][0], f->matrix[1][1],
		    f->matrix[2][0], f->matrix[2][1]);
    }
    fprintf(out, "FontBoundingBox %d %d %d %d\n",
	    f->size.x, f->size.y,
	    -f->origin.x, f->origin.y - f->size.y);
    {
	static char *EncodingTable[] =
	{
	    "ISO-Latin-1",	/* 8 bit western European ASCII */
	    "Latin",		/* The Adobe version of ASCII */
	    "JISC6226",		/* Japanese Industrial Standard Kanjii */
	    "Cyrillic",
	    "Hangul",
	    "Devenageri",
	    "Symbol",
	    "Dingbats",
	    "Unknown",
	    "Matrix"
	};
	fprintf(out, "Comment encoding %s\n", EncodingTable[(int) f->encoding]);
    }
    /*
     * for ISO/Adobe fonts, the first char is junk.  for others,
     * we may have something useful so we need to spit it out
     */
    if (f->encoding == UnknownEncoding)
        start = 0;
    else start = 1;

    fprintf(out, "%s %d\n",
	    f->ftype == PrinterWidthFont ? "StartCharMetrics" : "Chars",
	    f->nglyphs - start);

    if (f->printermatched)
	fprintf(out, "Comment PrinterMatched\n");
    fprintf(out, "StartProperties\n");
    fprintf(out, "Font_Ascent ");
    if (f->ascent.x)
	fprintf(out, "%g ", floatfr(f->ascent.x));
    fprintf(out, "%g\n", floatfr(f->ascent.y));
    fprintf(out, "Font_Descent ");
    if (f->descent.x)
	fprintf(out, "%g ", -floatfr(f->descent.x));
    fprintf(out, "%g\n", -floatfr(f->descent.y));
    if (f->defaultchar != 0) {
	(void)FontCharacterName(f, f->defaultchar, &enc);
	fprintf(out, "Default_Char %d\n", enc);
    }
    fprintf(out, "EndProperties\n");

    if (f->ftype == PrinterWidthFont) {
	for (i = start; i < (int)f->nglyphs; i++)
	    if (f->glyphs[i].width.x != 0) {
		int         encoding;
		char       *fname = FontCharacterName(f, i, &encoding);
		fprintf(out, "C %d ; WX %d ; N %s\n",
			encoding,
			roundfr(f->glyphs[i].width.x * 1000),
			fname);
	    }
    } else
	for (i = start; i < (int)f->nglyphs; i++)
	    if (g = f->glyphs[i].glyph) {
		register char *bits;
		register    r,
		            c,
		            c0;

/*
 * REMIND, taw: this block of code assigns a value to 'r', but this
 * value of 'r' is never used again...
 *
 * I've updated it for the min1/max1 -> firstRow/lastRow change
 * anyway. 
 */
   
#ifdef undef
		if (f->encoding == JISC6226Encoding || f->nglyphs <= 256)
		    r = i;
		else {
		    r = (i - f->firstCol) / (f->lastCol - f->firstCol + 1);
		    r = (r << 8) + i - r * (f->lastCol - f->firstCol + 1);
		}
#endif
		{
		    int         lencoding;
		    char       *lcname = FontCharacterName(f, i, &lencoding);
		    fprintf(out, "StartChar %s\nEncoding %d\nDWidth %g %g\nBBX %d %d %d %d\nBitMap\n",
			    lcname,
			    lencoding,
			    floatfr(f->glyphs[i].width.x), floatfr(f->glyphs[i].width.y),
			    g->gl_WIDTH, g->gl_HEIGHT,
			    -f->glyphs[i].origin.x,
			    f->glyphs[i].origin.y - g->gl_HEIGHT);
		}
		bits = (char *) (g + 1);
		if (VerboseASCII) {
		    for (r = g->gl_HEIGHT; --r >= 0;) {
			register    spneeded = 0;

			for (c = 0; c < (int)g->gl_WIDTH; c++) {

#ifdef LITTLEENDIAN
			    c0 = ((unsigned short *) bits)[c >> 4] & (1 << (c & 0xF));
#else
			    c0 = ((unsigned short *) bits)[c >> 4] & ((1 << 15) >> (c & 0xF));
#endif

			    if (c0) {
				while (--spneeded >= 0)
				    putc(' ', out);
				spneeded = 0;
				putc('*', out);
			    } else
				spneeded++;
			}
			putc('\n', out);
			bits += (((int)g->gl_WIDTH + 15) >> 4) << 1;
		    }
		} else {
		    c0 = ((int)g->gl_WIDTH + 7) >> 3;
		    for (r = g->gl_HEIGHT; --r >= 0;) {
			for (c = c0; --c >= 0;) {
			    static char hex[] = "0123456789ABCDEF";

#ifdef LITTLEENDIAN
			    putc(hex[(ReverseBitsInByte[*bits] >> 4) & 0xF], out);
			    putc(hex[ReverseBitsInByte[*bits++] & 0xF], out);
#else
			    putc(hex[(*bits >> 4) & 0xF], out);
			    putc(hex[*bits++ & 0xF], out);
#endif
			}
			putc('\n', out);
			if (c0 & 1)
			    bits++;
		    }
		}
		fprintf(out, "EndChar\n");
	    }
    fprintf(out, "EndFont\n");
    fclose(out);
    return 0;
}
