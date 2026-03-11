#ifndef lint
static char sccsid[] = "@(#)wrbdffont.c 23.10 92/08/17 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

/*-
	Write BDF 2.1 format font.

 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <math.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include <fontutil/NameMap.h>

extern unsigned char ReverseBitsInByte[256];
extern XFONT_PROP *sproperties;
extern char       *stringprops;

static int
find_enc_from_name(mlist, name)
    struct map_list	*mlist;
    char	*name;
{
register struct	NameMap	*p;
register int	len = strlen(name);

    for (p = mlist->map; p->name; p++)
	if (p->namesize == len && p->name[0] == name[0]
	    && strncmp(p->name, name, len) == 0)
		return p->index;
    return -1;
}

static char *
BDFCharacterName(f, c, enc)
    register FONT f;
    int		*enc;
{
    static enum FontEncoding lastenc = (enum FontEncoding) - 1;
    static struct map_list *mlist;
    static struct map_list *newlist = 0;
    char	*name;
    register	int	row;

    if (f->encoding == MatrixEncoding) {
	row = c / ((int)f->lastCol - (int)f->firstCol + 1);
	*enc = ((f->firstRow + row) * 256)
	       + (c - (row * (f->lastCol - f->firstCol + 1)))
	       + f->firstCol;
#ifdef notdef
	fprintf(stderr, "c %d, frow %d, lrow %d, fcol %d, lcol %d ",
			c, f->firstCol, f->lastCol, f->firstRow, f->lastRow);
	fprintf(stderr, " => %d\n", *enc);
#endif
	return "<unknown>";
    }

    if (newlist == 0)
	newlist = find_map("isolatin1");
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
    if (mlist && (c - 1) < mlist->maplength)	{
	name = mlist->map[c - 1].name;
	if (enc)
	    *enc = find_enc_from_name(newlist, name);
	return name;
    }
    if (enc)
	*enc = c;
    return "<unknown>";
}


int         VerboseASCII;	/* True iff bitmaps should be written in
				 * verbose form (spaces and asterisks instead
				 * of hex) */

#define PROP_ATOM_START 43
char *props[] = {
	"MIN_SPACE",
	"NORM_SPACE",
	"MAX_SPACE",
	"END_SPACE",
	"SUPERSCRIPT_X",
	"SUPERSCRIPT_Y",
	"SUBSCRIPT_X",
	"SUBSCRIPT_Y",
	"UNDERLINE_POSITION",
	"UNDERLINE_THICKNESS",
	"STRIKEOUT_ASCENT",
	"STRIKEOUT_DESCENT",
	"ITALIC_ANGLE",
	"X_HEIGHT",
	"QUAD_WIDTH",
	"WEIGHT",
	"POINT_SIZE",
	"RESOLUTION",
};
#define PROP_ATOM_END 60

writebdffont(f, name)
    register FONT f;
    char       *name;
{
    register FILE *out = fopen(name, "w");
    register GLYPH g;
    int         i; 
    int		start;
    int		enc;
    int		nstring = 0;

    if (out == 0)
	return -1;
    fprintf(out, "STARTFONT 2.1\n");
    fprintf(out, "COMMENT %s\n", f->comment.owner ? f->comment.owner : "No copyright information");
    fprintf(out, "FONT %s-%1d\n", f->fam.name, irint(f->matrix[0][0]));
    fprintf(out, "SIZE %d 72 72\n", irint(f->matrix[0][0]));
    fprintf(out, "FONTBOUNDINGBOX %d %d %d %d\n",
	    f->size.x, f->size.y,
	    -f->origin.x, f->origin.y - f->size.y);
    i = 0;
    if (f->properties) {
	while(f->properties[i].name != 0)
	    ++i;

        /* count of stringed props */
        nstring = f->properties[i].value;
    }

    fprintf(out, "STARTPROPERTIES %d\n", i + 3 + nstring);

    fprintf(out, "FONT_ASCENT ");
    if (f->ascent.x)
	fprintf(out, "%g ", floatfr(f->ascent.x));
    fprintf(out, "%g\n", floatfr(f->ascent.y));
    fprintf(out, "FONT_DESCENT ");
    if (f->descent.x)
	fprintf(out, "%g ", -floatfr(f->descent.x));
    fprintf(out, "%g\n", -floatfr(f->descent.y));
    (void)BDFCharacterName(f, f->defaultchar, &enc);
    fprintf(out, "DEFAULT_CHAR %d\n", enc);
    if (i) {
	i=0;
	while(f->properties[i].name != 0L) {
	    if ( (f->properties[i].name >= PROP_ATOM_START) &&
		 (f->properties[i].name <= PROP_ATOM_END)) {
		fprintf(out, "%s %ld\n",
		        props[f->properties[i].name - PROP_ATOM_START],
		        f->properties[i].value);
	    } else {
		fprintf(out, "UNKNOWN_PROP%ld %ld\n",
		        f->properties[i].name,
		        f->properties[i].value);
	    }
	    i++;
	}
    }
    if (nstring) {
	i = 0;
	while(sproperties[i].name != 0L) {
	    if (stringprops[i])
	        fprintf(out, "%s \"%s\"\n", sproperties[i].name,
					    sproperties[i].value);
	    else
		fprintf(out, "%s %ld\n", sproperties[i].name,
				 	 sproperties[i].value);
	    i++;
	}
    }

    fprintf(out, "ENDPROPERTIES\n");

    /*
     * for ISO/Adobe fonts, the first char is junk.  for others,
     * we may have something useful so we need to spit it out
     */
    if (f->encoding == UnknownEncoding)
	start = 0;
    else start = 1;
    fprintf(out, "CHARS %d\n", f->nglyphs - start);	/* ignore empty char */
    {
	for (i = start; i < (int)f->nglyphs; i++)
	    if (g = f->glyphs[i].glyph) {
		register char *bits;
		register char	*name;
		int	enc;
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
		name = BDFCharacterName(f, i, &enc);
		fprintf(out, "STARTCHAR %s\nENCODING %d\nSWIDTH %d %d\nDWIDTH %g %g\nBBX %d %d %d %d\nBITMAP\n",
			name,
			enc,
/* REMIND -- the real SWIDTH info is in the .afm file. */
			42, 0,
		floatfr(f->glyphs[i].width.x), floatfr(f->glyphs[i].width.y),
			g->gl_WIDTH, g->gl_HEIGHT,
			-f->glyphs[i].origin.x,
			f->glyphs[i].origin.y - g->gl_HEIGHT);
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
			    }
			    else
				spneeded++;
			}
			putc('\n', out);
			bits += ((int)g->gl_LINEBYTES);
		    }
		}
		else {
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
			bits += ((int)g->gl_LINEBYTES) - c0;
		    }
		}
		fprintf(out, "ENDCHAR\n");
	    }	else	{
		register char	*name;
		int	enc;
/*
 * REMIND, taw: this block of code assigns a value to 'r', but this
 * value of 'r' is never used again...
 *
 * I've updated it for the min1/max1 -> firstRow/lastRow change
 * anyway. 
 */
   
#ifdef undef
		register r
		if (f->encoding == JISC6226Encoding || f->nglyphs <= 256)
		    r = i;
		else {
		    r = (i - f->firstCol) / (f->lastCol - f->firstCol + 1);
		    r = (r << 8) + i - r * (f->lastCol - f->firstCol + 1);
		}
#endif
/*
 * spit out an empty glyph for those that are empty, since bdftosnf
 * wants CHARS to equal the actual number spit out
 */
		name = BDFCharacterName(f, i, &enc);
		fprintf(out, "STARTCHAR %s\nENCODING %d\nSWIDTH %d %d\nDWIDTH %d %d\nBBX %d %d %d %d\nBITMAP\n",
			name,
			enc,
/* REMIND -- the real SWIDTH info is in the .afm file. */
			42, 0,
			0, 0,
			0, 0, 0, 0
			);
		fprintf(out, "ENDCHAR\n");
	    }
    }
    fprintf(out, "ENDFONT\n");
    fclose(out);
    return 0;
}
