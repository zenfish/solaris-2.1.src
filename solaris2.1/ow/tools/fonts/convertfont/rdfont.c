#ifndef lint
static char sccsid[] = "@(#)rdfont.c 23.15 92/08/17 Copyright 1984 Sun Micro";

#endif

/*
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

/*-
	Routines for reading in fonts
 */

#include <config/generic.h>
#include <portable/portable.h>

#ifdef SYSV
#include "vfont.h"
#else
#include <vfont.h>
#endif
#include <stdio.h>
#include <sys/types.h>

#include <sys/stat.h>
#include <ctype.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include "oldfont.h"
#include "cmufont.h"

extern XFONT_PROP *sproperties;
extern char	  *stringprops;
extern char	   mem2free;

FONT        unpackbfont();
struct	    font	*unpackobfont();
FONT        cst_readcmufont();

char       *read_whole_file();
int         file_size;
char       *font_file_name;

/* CTE 1605 enhancement */
void floatfr_array();
/* end CTE 1605 enhancement */

FONT
cst_readfont(name)
    char       *name;
{
    int         fd = open(name, 0);
    char        buf[300];
    register 	char *fontfile;
    register 	FONT f;
    register    fsize;
    REF         fref;
    register 	GLYPH i;
    register 	struct dispatch *dp;
    register    c;
    int         size;
    int         fontheight;

    if (fd < 0) {
	static char *fontpath;
	register char *s;

	if (fontpath == 0) {
	    fontpath = (char *) getenv("FONTPATH");
	    if (fontpath == 0)
		fontpath = "/usr/local/lib/fonts:/usr/lib/fonts/fixedwidthfonts";
	}
	for (s = fontpath; *s;) {
	    register char *d;

	    for (d = s; *d && *d != ':'; d++);
	    if (d == s)
		strcpy(buf, name);
	    else
		sprintf(buf, "%.*s/%s", d - s, s, name);
	    if ((fd = open(buf, 0)) >= 0) {
		name = buf;
		break;
	    }
	    if (*d == 0)
		break;
	    s = d + 1;
	}
	if (fd < 0)
	    return 0;
    }

    /* De-allocate property info from any previous read */
    if (mem2free) {
	int	j;

	for(j=0; sproperties[j].name != 0L; j++) {
	    free((char *)sproperties[j].name);
	    if (stringprops[j])
	        free((char *)sproperties[j].value);
	}
	free((char *)sproperties);
	free(stringprops);
        mem2free = 0;
        sproperties = 0;
    }


    font_file_name = name;
    fontfile = read_whole_file(fd);
    close(fd);
    if (fontfile == 0)
	return 0;
#define H ((struct header *) fontfile)
#define disp ((struct dispatch *)(fontfile+sizeof(struct header)))
#define VFONT_MAGIC_FLIPPED	7681
    if (H->magic == VFONT_MAGIC_FLIPPED) {
	fprintf(stderr, "byteswapped vfont file format not supported.\n");
	fprintf(stderr, "On the Sun386i, try %s.i386\n",font_file_name);
	return 0;
    } else if (H->magic == VFONT_MAGIC) {
	size = 0;
	for (c = 0; c < 256; c++) {
	    dp = &disp[c];
	    if (dp->nbytes > 0)
		size += (dp->up + dp->down)
		    * (((dp->left + dp->right + 15) >> 4) << 1);
	}
	/*
	 * Don't use new() processing because of size calculation. Must first
	 * zero and initialize the entity information.
	 */
	fsize = sizeof(struct font) + 256 * (sizeof(struct wglyph)
					   + sizeof(struct sh_glyph)) + size;
	f = (FONT) falloc(fsize);
	memset((char *) f, 0, fsize);
	f->type = cs_font_type;

	assign_ref(fref, f);
/*	init_entity(fref); */
	f->access = full_access;
	f->refcount = 1;

	i = (GLYPH) & f->glyphs[256];
	f->left_to_right = 1;
	f->narrow = 1;
	f->ftype = LRbitmapFont;
	f->encoding = UnknownEncoding;
	f->printermatched = 0;
	fontheight = H->maxy;
	{
	    char        newname[100];
	    register char *s,
	               *d;

	    d = name;
	    s = name;
	    while (*d)
		if (*d++ == '/')
		    s = d;
	    d = newname;
	    while (*d++ = *s++);
	    d--;
	    if (strncmp(d - 6, ".vfont", 6) == 0)
		d -= 6;
	    if (isdigit(d[-1])) {
		int         newheight;

		while (isdigit(d[-1]))
		    d--;
		if ((newheight = atoi(d)) > 0)
		    fontheight = newheight;
	    }
	    if (d[-1] == '.')
		d--;
	    if (d[-2] == '.') {
		d -= 2;
		switch (d[1]) {
		case 'b':
		    s = "-Bold";
		    break;
		case 'i':
		    s = "-Italic";
		    break;
		default:
		    s = "";
		    break;
		}
		while (*d++ = *s++);
	    }
	    if (islower(newname[0]))
		newname[0] += 'A' - 'a';
	    f->fam.name = (char *) falloc(strlen(newname) + 1);
	    strcpy(f->fam.name, newname);
	}
	f->comment.owner = "Originally a BSD vfont.";
	f->matrix[0][0] = fontheight;
	f->matrix[0][1] = 0;
	f->matrix[1][0] = 0;
	f->matrix[1][1] = f->matrix[0][0];
	f->nglyphs = 0;
	for (c = 0; c < 256; c++) {
	    register struct wglyph *wg = &f->glyphs[c];

	    dp = &disp[c];
	    if (dp->nbytes > 0 /* && c >= 32 */ ) {
		int         rowws = ((dp->left + dp->right + 15) >> 4);
		int         size = rowws * 2 * (dp->up + dp->down);

		wg->glyph = i;
		wg->width.x = fracti(dp->width);
		wg->width.y = 0;
		wg->origin.x = dp->left;
		wg->origin.y = dp->up;
		i->gl_TYPE = RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_16;
		i->gl_WIDTH = dp->left + dp->right;
		i->gl_HEIGHT = dp->up + dp->down;
		Get_Glyph_Size(i);
		/*
		 * vfont format rounds bitmap rows to a multiple of 8 bits; we
		 * need them rounded to a multiple of 16 bits
		 */
		if (size != dp->nbytes) {
		    register    k;
		    int         rowbs =
		    (dp->left + dp->right + 7) >> 3;

		    memset(i + 1, 0,
			   rowws * 2 * (k = dp->up + dp->down));
		    while (--k >= 0)
			memcpy(((short *) (i + 1)) + k * rowws,
			       fontfile + dp->addr + (sizeof(struct header)
				+ 256 * sizeof(struct dispatch)) + k * rowbs,
			       rowbs);
		} else
		    memcpy(i + 1,
			   fontfile + dp->addr + (sizeof(struct header)
					    + 256 * sizeof(struct dispatch)),
			   dp->nbytes);
		/*
		 * increment i by the size of struct glyph plus size
		 */
		i = (GLYPH) ((int) i + (size + sizeof(struct sh_glyph)));
		f->nglyphs = c + 1;
	    } else
		f->glyphs[c].glyph = 0;
	}
	trim_font(f);
	goto cleanup_font;
#undef H
#undef disp
    } else if (FoldedPrefixMatch(fontfile, "startfontmetrics"))
	return (FONT) cst_readfontmetrics(fontfile, file_size, name);
    else if (FoldedPrefixMatch(fontfile, "startfont")) {
	f = (FONT) cst_readadobefont(fontfile, file_size, name);

cleanup_font:
	pst_compute_font_properties(f);
	if (cfloorfr(f->ascent.y) == 0)
	    f->ascent.y = fracti(f->origin.y);
	if (cfloorfr(f->descent.y) == 0)
	    f->descent.y = fracti(f->origin.y - f->size.y);
	return f;
    } else if (((struct oldfont *) fontfile)->u.magic == OLD_FONT_MAGIC)
	return (FONT) unpackobfont(fontfile);
    else if (((FONT) fontfile)->u.magic == FONT_MAGIC) {

	/*
	 * START - cte1605 - convert the f->matrix array from int to float
	 * as this is how it is internally stored. [jeremy]
	 */
	floatfr_array(((FONT)fontfile)->matrix,
		      sizeof(f->matrix)/sizeof(float));
	/* END - cte1605 */

	return unpackbfont(fontfile);
    } else if (((struct cmufont *) fontfile)->magic == CMUFONTMAGIC) {
	f = (FONT) cst_readcmufont(fontfile);

	goto cleanup_font;
    } else {
	fprintf(stderr, "%s: not a valid font file\n", buf);
	return 0;
    }
}

static
trim_font(f)
    register FONT f;
{
    register    i;

    if (f->ftype == PrinterWidthFont)
	return;
    for (i = 0; i < (int)f->nglyphs; i++) {
	register GLYPH p = f->glyphs[i].glyph;
	register unsigned short *b;
	register    size,
	            delta;

	if (p == 0)
	    continue;
	if (p->gl_WIDTH > 16)
	    continue;
	b = ((unsigned short *) (p + 1));
	size = p->gl_HEIGHT;
	delta = 0;
	while (--size >= 0 && *b++ == 0)
	    delta++;
	if (size < 0) {
	    if (i != ' ')
		f->glyphs[i].glyph = 0;
	    else {
		p->gl_TYPE = RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_16;
		p->gl_HEIGHT = 0, p->gl_WIDTH = 0;
		f->glyphs[i].origin.x = 0, f->glyphs[i].origin.y = 0;
	    }
	    continue;
	}
	if (delta > 0) {
	    b = ((unsigned short *) (p + 1));
	    p->gl_HEIGHT -= delta;
	    f->glyphs[i].origin.y -= delta;
	    while (size >= 0) {
		b[0] = b[delta];
		b++;
		size--;
	    }
	    while (--delta >= 0)
		*b++ = 0;
	}
	b = (unsigned short *) (p + 1);
	size = p->gl_HEIGHT;
	delta = 0;
	while (--size >= 0) {
	    delta++;
	    if (*b++)
		p->gl_HEIGHT = delta;
	}
	b = (unsigned short *) (p + 1);
	size = p->gl_HEIGHT;
	delta = 0;
	while (--size >= 0)
	    delta |= *b++;
	{
	    register    shift = 0;

	    while ((delta & (1 << 15)) == 0) {
		shift++;
		delta <<= 1;
	    }
	    if (shift) {
		p->gl_WIDTH -= shift;
		f->glyphs[i].origin.x -= shift;
		b = (unsigned short *) (p + 1);
		size = p->gl_HEIGHT;
		while (--size >= 0) {
		    *b = *b << shift;
		    b++;
		}
	    }
	    shift = 0;
	    while (((short) delta) != 0) {
		delta <<= 1;
		shift++;
	    }
	    p->gl_WIDTH = shift;
	}
    }
}

print_font(f, level)
    register FONT f;
{
    extern char *FontCharacterName();

    if (f == 0) {
	printf("Font NIL\n");
	return;
    }
    printf("Font %s(%g,%g,%g,%g)",
	   f->fam.name,
	   f->matrix[0][0],
	   f->matrix[0][1],
	   f->matrix[1][0],
	   f->matrix[1][1]);
    printf(" %s pitch", f->fixed_width ? "fixed" : "variable");
    if (f->left_to_right)
	printf(", left_to_right");
    if (f->narrow)
	printf(", narrow");
    switch (f->encoding) {
    case ASCIIencoding:
	printf(", ASCII encoding");
	break;
    case AdobeEncoding:
	printf(", Adobe encoding");
	break;
    case JISC6226Encoding:
	printf(", JISC6226 encoding");
	break;
    case CyrillicEncoding:
	printf(", Cyrillic encoding");
	break;
    case HangulEncoding:
	printf(", Hangul encoding");
	break;
    case DevenageriEncoding:
	printf(", Devenageri encoding");
	break;
    case AdobeSymbolEncoding:
	printf(", Symbol encoding");
	break;
    case DingbatsEncoding:
	printf(", Dingbats encoding");
	break;
    case UnknownEncoding:
	printf(", Unknown encoding");
	break;
    case MatrixEncoding:
	printf(", Matrix encoding");
	break;
    case RowEncoding:
	printf(", Row encoding");
	break;
    };
    switch (f->ftype) {
    case LRbitmapFont:
	printf(", LRbitmap format");
	break;
    case WidthFont:
	printf(", Width format");
	break;
    case PrinterWidthFont:
	printf(", PrinterWidth format");
	break;
    case SplineFont:
	printf(", Spline format");
	break;
    case VectorFont:
	printf(", Vector format");
	break;
    };
    printf(", %d glyphs\n", f->nglyphs);
    if (f->encoding == MatrixEncoding || f->encoding == RowEncoding)
	printf("\tfirstRow=0x%2x, lastRow=0x%2x, firstCol=0x%2x, lastCol=0x%2x\n",
	       f->firstRow, f->lastRow, f->firstCol, f->lastCol);
    if (f->comment.owner)
	printf("\t%s\n", f->comment.owner);
    if (level > 1) {
	register    i,
	            start;

	if (f->ftype != PrinterWidthFont) {
	    if (f->encoding == UnknownEncoding)
		start = 0;
	    else
		start = 1;
	    for (i = start; i < (int)f->nglyphs; i++) {
		register struct wglyph *wp = &f->glyphs[i];
		register GLYPH p = wp->glyph;
		extern char *FontCharacterName();

		if (p == 0) {
		    if (wp->width.x != 0) {
			printf(040 < i && i < 0177 ? "'%c'" : "%3d", i);
			printf(": empty         -> %2d,%2d\n",
			       floorfr(wp->width.x), floorfr(wp->width.y));
		    }
		    continue;
		} {
		    int         lencoding;
		    char       *lcname = FontCharacterName(f, i, &lencoding);

		    printf(040 < lencoding && lencoding < 0177 ? "%10s '%c'@%d" : "%10s %3d@%d",
			   lcname, lencoding, i);
		}
		printf(": %2d,%2d",
		       p->gl_WIDTH, p->gl_HEIGHT);
		if (p->gl_TYPE == (RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_32))
		    printf("w");
		printf(" @ %2d,%2d  -> %2d,%2d (lb=%d)\n",
		       wp->origin.x, wp->origin.y,
		       floorfr(wp->width.x), floorfr(wp->width.y),
		       p->gl_LINEBYTES);
		if (level == 3) {
		    register unsigned short *bits =
		    (unsigned short *) (p + 1);
		    register n = 
		    (int)p->gl_HEIGHT * (((int)p->gl_WIDTH + 15) >> 4);

		    putchar('\t');
		    while (n > 1) {
			printf("%5x", *bits++);
			n -= 2;
		    }
		    putchar('\n');
		}
		if (level > 3) {
		    register    rows;

		    for (rows = 0; rows < (int)p->gl_HEIGHT; rows++) {
			register    col;
			int         lcol = 0;
			register unsigned char *bits =
			(unsigned char *) (p + 1) + rows * p->gl_LINEBYTES;

			for (col = 0; col < (int)p->gl_WIDTH; col++)

#ifdef LITTLEENDIAN		/* VAX, 386 */
			    if (bits[col >> 3] & (1 << (col & 7))) {
#else				/* 680x0 */
			    if (bits[col >> 3] & ((1 << 7) >> (col & 7))) {
#endif

				while (lcol < col)
				    putchar(' '), lcol++;
				putchar('*');
				lcol++;
			    }
			bits += ((int)p->gl_WIDTH + 15) >> 4;
			putchar('\n');
		    }
		}
	    }
	} else {
	    for (i = start; i < (int)f->nglyphs; i++) {
		register struct wglyph *wp = &f->glyphs[i];

		if (wp->width.x != 0) {
		    int         lencoding;
		    char       *lcname = FontCharacterName(f, i, &lencoding);

		    printf(040 < lencoding && lencoding < 0177 ? "%10s '%c'@%d" : "%10s %3d@%d", lcname, lencoding, i);
		    printf(": %.4g\n",
			   floatfr(wp->width.x));
		}
	    }
	}
    }
}

static char *whole_buf;
static int  whole_size;

char       *
read_whole_file(fd)
{
    struct stat st;

    if (fstat(fd, &st) < 0 || st.st_size <= 0)
	return 0;
    if (st.st_size > whole_size) {
	if (whole_size)
	    free(whole_buf);
	whole_buf = (char *) malloc(whole_size = st.st_size);
    }
    if (read(fd, whole_buf, whole_size) != st.st_size)
	return 0;
    file_size = st.st_size;
    return whole_buf;
}

static
FoldedPrefixMatch(s1, s2)
    register char *s1,
               *s2;
{
    while (*s2)
	if (((*s2++ ^ *s1++) & 0337) != 0)
	    return 0;
    return 1;
}

/*-
	Compute the properties of a font.

	cmpt_fprop.c, Fri Feb 21 16:37:52 1986

 */

pst_compute_font_properties(f)
    register FONT f;
{
    register    i;
    int         maxglyph;
    short       llx,
                lly,
                urx,
                ury;
    short       minoy = 9999,
                minox = 9999;
    struct fpoint lastwidth;

    if (f->ftype == PrinterWidthFont)
	return;
    f->left_to_right = 1;
    f->monotonic = 1;
    f->narrow = 1;
    llx = 0;
    lly = 0;
    urx = 0;
    ury = 0;
    lastwidth.x = 0;
    lastwidth.y = 0;
    f->fixed_width = 1;
    maxglyph = f->nglyphs;
/*    if (f->encoding != JISC6226Encoding && maxglyph > 256)
	maxglyph = 256; */
    for (i = 0; i < maxglyph; i++) {
	register struct wglyph *wp = &f->glyphs[i];
	register GLYPH p = wp->glyph;

	if (lastwidth.x == 0 && lastwidth.y == 0)
	    lastwidth = wp->width;
	else {
	    if (lastwidth.x != wp->width.x || lastwidth.y != wp->width.y)
		f->fixed_width = 0;
	    if ((lastwidth.x ^ wp->width.x) < 0
		    || (lastwidth.y ^ wp->width.y) < 0)
		f->monotonic = 0;
	}
	if (wp->width.y != 0 || wp->width.x < 0)
	    f->left_to_right = 0;

	if (p == 0)
	    continue;
	if (wp->origin.x > llx)
	    llx = wp->origin.x;
	if (wp->origin.y > ury)
	    ury = wp->origin.y;
	if (wp->origin.y < minoy)
	    minoy = wp->origin.y;
	if (wp->origin.x < minox)
	    minox = wp->origin.x;
	if (lly < (short) p->gl_HEIGHT - wp->origin.y)
	    lly = p->gl_HEIGHT - wp->origin.y;
	if (urx < (short) p->gl_WIDTH - wp->origin.x)
	    urx = p->gl_WIDTH - wp->origin.x;
    }
    f->origin.x = llx;
    f->origin.y = ury;
    f->size.x = llx + urx;
    f->size.y = lly + ury;
    return;
}

struct sh_glyph EmptyGlyph = {RAS_OPT_SPEED | RAS_DEPTH_1 | RAS_ALIGN_32};

FONT
unpackbfont(f)
    register FONT f;
{
    register    i = 0;
    register	j = 0;
    register struct wglyph *g;
    int		stringpos;
    int		nstring;
    int		saveprops;

    if (f->fam.name)
	f->fam.name = f->fam.name + (int) f;
    if (f->comment.owner)
	f->comment.owner = f->comment.owner + (int) f;
    if (f->properties) {
	saveprops = (int)f->properties + (int) f;
	f->properties = (XFONT_PROP *) saveprops;
        while(f->properties[i].name != 0)
            ++i;

        /* count of stringed props */
        if (nstring = f->properties[i].value) {

	    /* account for null property at ends */
	    i++, nstring++;
	    stringprops = (char *)((i + nstring)*sizeof(XFONT_PROP) + 
                                  saveprops);
            stringpos = f->properties[i + nstring - 1].value;
	    sproperties = (XFONT_PROP *)&(f->properties[i]);
	    while (f->properties[i].name != 0L) {
		f->properties[i].name = (stringpos + (int) f);
		stringpos += strlen(f->properties[i].name) + 1;
		if (stringprops[j]) {
		    f->properties[i].value = (stringpos + (int) f);
		    stringpos += strlen(f->properties[i].value) + 1;
		} 
	        i++, j++;
	    }
        }
    }
    for (i = 0, g = f->glyphs; i < (int)f->nglyphs; i++, g++)
	if (g->glyph)
	    *(int *) &g->glyph += (int) f;
    for (i = 0, g = f->glyphs; i < (int)f->nglyphs; i++, g++)
	if (g->glyph == 0)
	    if (f->defaultchar > 0 && f->defaultchar < f->nglyphs
		    && f->glyphs[f->defaultchar].glyph)
		*g = f->glyphs[f->defaultchar];
	    else
		g->glyph = &EmptyGlyph;
    return f;
}

void floatfr_array(frmat, len)
register fract *frmat;
register int len;
{
    register float *flmat = (float *)frmat;
    register int i;

    for(i=0; i<len; i++, flmat++, frmat++)
	*flmat = (floatfr(*frmat));
}
