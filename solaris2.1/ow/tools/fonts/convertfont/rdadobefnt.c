#ifndef lint
static char sccsid[] = "@(#)rdadobefnt.c 23.15 92/06/29 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

/*-
	Read ASCII coded font files as produced by Adobe Systems Inc.
	(.afb and .bdf bitmap font files)

	rdadobefnt.c, Tue Jun  4 16:41:19 1985
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <ctype.h>

#include <sys/types.h>

#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include <fontutil/NameMap.h>

#include "writebfont.h"

#define	DECIMAL	10

#define	INT	0
#define	STR	1

#define R3COMPAT	1

static struct map_list *this_map;

extern char *x_name;
extern int matrix_encoding;	
extern XFONT_PROP *sproperties;
extern char	  *stringprops;
extern char	   mem2free;

#ifdef DEBUG
extern int debug;
#endif /* DEBUG */
static char *linep;
static char *linee;
static char *filee;
static char *token;
static char *filename;
static      lineno;
static struct font AdobeFont;
static int  NAdobeGlyphs;
static int  NNamedAdobeGlyphs;
struct AdobeGlyphs {
    struct wglyph glyph;
    int         slot;
    int         name_index;
    int         supplied_encoding;
}          *AGroot[256];

unsigned char ReverseBitsInByte[256] =
{
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0, 0x10, 0x90, 0x50, 0xd0,
    0x30, 0xb0, 0x70, 0xf0, 0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8, 0x04, 0x84, 0x44, 0xc4,
    0x24, 0xa4, 0x64, 0xe4, 0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec, 0x1c, 0x9c, 0x5c, 0xdc,
    0x3c, 0xbc, 0x7c, 0xfc, 0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2, 0x0a, 0x8a, 0x4a, 0xca,
    0x2a, 0xaa, 0x6a, 0xea, 0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6, 0x16, 0x96, 0x56, 0xd6,
    0x36, 0xb6, 0x76, 0xf6, 0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe, 0x01, 0x81, 0x41, 0xc1,
    0x21, 0xa1, 0x61, 0xe1, 0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9, 0x19, 0x99, 0x59, 0xd9,
    0x39, 0xb9, 0x79, 0xf9, 0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5, 0x0d, 0x8d, 0x4d, 0xcd,
    0x2d, 0xad, 0x6d, 0xed, 0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3, 0x13, 0x93, 0x53, 0xd3,
    0x33, 0xb3, 0x73, 0xf3, 0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb, 0x07, 0x87, 0x47, 0xc7,
    0x27, 0xa7, 0x67, 0xe7, 0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef, 0x1f, 0x9f, 0x5f, 0xdf,
    0x3f, 0xbf, 0x7f, 0xff,
};

static char *
getline()
{
    lineno++;
    while (linee < filee && (*linee == '\r' || *linee == '\n' || *linee == 0))
	linee++;
    linep = linee;
    while (linee < filee && *linee != '\n' && *linee != '\r' && *linee)
	linee++;
    return linep < filee ? linep : 0;
}

static char *
blgetline()
{				/* Same as getline, except that blanklines are
				 * OK */
    lineno++;
    if (linee < filee && *linee == '\r')
	linee++;
    if (linee < filee && (*linee == '\n' || *linee == 0))
	linee++;
    linep = linee;
    while (linee < filee && *linee != '\n' && *linee != '\r' && *linee)
	linee++;
    return linep < filee ? linep : 0;
}

static char *
gettoken()
{
    while (linep < linee && *linep <= ' ')
	linep++;
    if (linep >= linee) {
	token = 0;
	return 0;
    }
    token = linep;
    while (linep < linee && *linep > ' ')
	linep++;
    return token;
}

static char *
getqtoken()
{
    while (linep < linee && *linep <= ' ')
	linep++;
    if (linep >= linee) {
	token = 0;
	return 0;
    }
    if (*linep != '"') {
	token = linep;
	linep = linee;
	while (linep[-1] <= ' ' && linep > token)
	    linep--;
	*linep = 0;
	return token;
    }
    linep++;
    token = linep;
    while (linep < linee && *linep != '"' && *linep != '\n')
	linep++;
    if (*linep == '"')
	*linep++ = 0;
    else
	*linep = 0;
    return token;
}

static
tokenis(s)
    register char *s;
{
    register char *p = token;
    if (p == 0)
	return 0;
    for (; p < linep && *s && (isupper(*p) ? tolower(*p) == *s : *p == *s); p++, s++);
    return *s == 0 && p == linep;
}

static
startswith(s)
    register char *s;
{
    register char *p = token;
    if (p == 0)
	return 0;
    for (; p < linee && *s && (isupper(*p) ? tolower(*p) == *s : *p == *s); p++, s++);
    return *s == 0;
}

static
foldedeq(p, s)
    register char *s,
               *p;
{
    while (*p && *s && (isupper(*p) ? tolower(*p) == *s : *p == *s))
	p++, s++;
    return *s == 0 && *p == 0;
}

static
struct AdobeGlyphs *
AGL(index)
{
    if (AGroot[index >> 8] == 0)
	AGroot[index >> 8] = (struct AdobeGlyphs *) falloc(sizeof(struct AdobeGlyphs) * 256);
    return AGroot[index >> 8] + (index & 255);
}

static
getint(base)
{
    register    n = 0;
    register    neg = 0;

    gettoken();
    if (token == 0)
	return 0;
    if (*token == '-')
	neg++, token++;
    if (token[0] == '0' && token[1] == 'x')
	base = 16, token += 2;
    while (token < linep && isxdigit(*token)) {
	n = n * base + (isdigit(*token) ? *token - '0' : (*token & 07) + 9);
	token++;
    }
    return neg ? -n : n;
}

static      
float	getfloat()
{
    extern double atof();

    gettoken();
    if (token == 0)
	return 0;
    return atof(token);
}

static      
fract	getfract()
{
    extern double atof();

    gettoken();
    if (token == 0)
	return 0;
    return fractf(atof(token));
}

char
isinteger(str)
    char *str;
{
    char c;
 
    c = *str++;
    if( !(isdigit(c) || c=='-' || c=='+') )
        return(FALSE);
    while((c = *str++) && !isspace(c))
        if( !isdigit(c) )
            return(FALSE);
    return(TRUE);
}

static
LookupName(name, len, table, tsize)
    register char *name;
    struct NameMap *table;
{
    register struct NameMap *lo,
               *hi,
               *mid;

    lo = &table[0];
    hi = &table[tsize - 1];
    while (lo <= hi) {
	register    dif;

	mid = (hi - lo) / 2 + lo;
	if ((dif = name[0] - mid->name[0]) == 0)
	    if (len < mid->namesize) {
		if ((dif = strncmp(name, mid->name, len)) == 0)
		    dif = -1;
	    } else if ((dif = strncmp(name, mid->name, mid->namesize)) == 0)
		if (len == mid->namesize)
		    return mid - table;
		else
		    dif = 1;
	if (dif < 0)
	    hi = mid - 1;
	else
	    lo = mid + 1;
    }
    return -1;
}

static
syntax()
{
    fprintf(stderr, "Syntax error in file %s at line %d:\n	%.*s\n",
	    filename, lineno, linee - token, token);
    exit(0);
}

#ifdef __STDC__
#define Cname(n,i) #n, sizeof #n - 1, i, 0, ""
#else
#define Cname(n,i) "n", sizeof "n"-1, i, 0, ""
#endif

static struct NameMap keywords[] =
{
    Cname(attributes, 29),
    Cname(bbx, 1),
    Cname(bitmap, 2),
    Cname(chars, 3),
    Cname(comment, 4),
    Cname(copyright, 28),
    Cname(default_char, 21),
    Cname(device_font_name, 31),
    Cname(dwidth, 5),
    Cname(encoding, 6),
    Cname(end_space, 36),
    Cname(endchar, 7),
    Cname(endfont, 8),
    Cname(endproperties, 16),
    Cname(family_name, 23),
    Cname(font, 9),
    Cname(font_ascent, 18),
    Cname(font_descent, 20),
    Cname(fontascent, 17),
    Cname(fontboundingbox, 10),
    Cname(fontdescent, 19),
    Cname(full_name, 32),
    Cname(italic_angle, 45),
    Cname(max_space, 35),
    Cname(min_space, 33),
    Cname(norm_space, 34),
    Cname(point_size, 22),
    Cname(quad_width, 27),
    Cname(resolution, 24),
    Cname(size, 11),
    Cname(startchar, 12),
    Cname(startfont, 13),
    Cname(startproperties, 15),
    Cname(strikeout_ascent, 43),
    Cname(strikeout_descent, 44),
    Cname(subscript_x, 39),
    Cname(subscript_y, 40),
    Cname(superscript_x, 37),
    Cname(superscript_y, 38),
    Cname(swidth, 14),
    Cname(underline_position, 41),
    Cname(underline_thickness, 42),
    Cname(weight, 26),
    Cname(x_height, 25),
    Cname(x_lfd_name, 30),
};

static struct NameMap encodings[] =
{
    Cname(adobesymbol, (int) AdobeSymbolEncoding),
    Cname(ascii, (int) ASCIIencoding),	/* 8 bit western European ASCII */
    Cname(chinese-t, (int) RowEncoding),
    Cname(chinese-t2, (int) RowEncoding),
    Cname(chinese-t14, (int) RowEncoding),
    Cname(cyrillic, (int) CyrillicEncoding),
    Cname(devenageri, (int) DevenageriEncoding),
    Cname(dingbats, (int) DingbatsEncoding),
    Cname(hangul, (int) HangulEncoding),
    Cname(jisc6226, (int) JISC6226Encoding),
    Cname(kanji, (int) RowEncoding),
    Cname(korean, (int) RowEncoding),
    Cname(latin, (int) AdobeEncoding),	/* The Adobe version of ASCII */
    Cname(symbol, (int) AdobeSymbolEncoding),
    Cname(unknown, (int) UnknownEncoding),
    Cname(zapfdingbats, (int) DingbatsEncoding),
    Cname(matrix, (int) MatrixEncoding),
};

static enum FontEncoding
getencoding()
{
    register    i;
    char name[50];
    gettoken();
    lowercase();
    i = linep - token;
    if (i >= sizeof name)
	i = sizeof name - 1;
    memcpy(name, token, i);
    name[i] = 0;
    if (strcmp(name,"ascii") == 0 || strcmp(name,"adobe") == 0
	|| strcmp(name,"roman") == 0)
	strcpy(name, "latin");
    this_map = find_map(name);
    i = LookupName(name, strlen(name), encodings,
		   sizeof encodings / sizeof encodings[0]);
#ifdef DEBUG
    if (debug)
	fprintf(stderr, "getencoding: encoding = %s\n",
		i >= 0 ? name : "unknown");
#endif /* DEBUG */
    return i >= 0 ? (enum FontEncoding) encodings[i].index : AdobeEncoding;
}

static
lowercase()
{
    register char *p = token;
    while (p < linep) {
	if (isupper(*p))
	    *p = tolower(*p);
	p++;
    }
}

LookupSymname()
{
    register struct NameMap *p;
    register	tokenlen = linep - token;

    if (this_map == 0)
	return -1;
    for (p = this_map->map; p->name; p++)
	if (p->namesize == tokenlen && p->name[0] == token[0]
		&& strncmp(p->name, token, tokenlen) == 0)
	    return p - this_map->map;
    return -1;
}

/* Store known integer properties from Xatom.h */
XFONT_PROP *
SetProperty(props, name, value, num_props)
XFONT_PROP *props;
Unsgn32 name;
Unsgn32 value;
int *num_props;
{
    int i;
    XFONT_PROP *new_props;

#ifdef DEBUG
    if (debug)
        fprintf(stderr, "set property %d with value %d\n", name, value);
#endif
    if (props) {
	for(i=0; props[i].name != 0L; ++i) {
	    if (props[i].name == name) {
		/* Property already exists so just replace it. */
		props[i].value = value;
		return props;
	    }
	}
	/* Create a new space for the properties and copy the
	 * old properties into the new area.
	 */
	new_props = (XFONT_PROP *) malloc((i+2)*sizeof(XFONT_PROP));
	new_props[0].name = name;
	new_props[0].value = value;
	memcpy(&new_props[1], props, (i+1)*sizeof(XFONT_PROP));
	free(props);
        (*num_props)--;
	return new_props;
    } else {
	props = (XFONT_PROP *) malloc(2*sizeof(XFONT_PROP));
	props[0].name = name;
	props[0].value = value;
	props[1].name = 0;
	props[1].value = 0;
    }
    (*num_props)--;
    return props;
}

Unsgn32
copystring(str)
char *str;
{
     char	*new;

     new = (char *) malloc(strlen(str) + 1);
     strcpy(new, str);
     return (Unsgn32) new;
}

/* Store arbitrary integer and string properties. */
void
SetArbProperty(name, value, type, num_props)
char	*name;
char	*value;
int	 type;
int	*num_props;
{
    XFONT_PROP 	*new_sproperties;
    char	*new_stringprops;
    int i;

#ifdef DEBUG
    if (debug) {
        fprintf(stderr, "set property %s ", name);
	fprintf(stderr, type ? "with value %s\n" : "with value %d\n", value);
    }
#endif
    if (sproperties) {

        /* Test for duplicates. */
        for(i = 0; sproperties[i].name != 0L; ++i) {
            if (strcmp((char *)sproperties[i].name, name) == 0) {
                free((char *)sproperties[i].value);
	        if (stringprops[i] == STR)
                    sproperties[0].value = copystring(value);
	        else
                    sproperties[0].value = (Unsgn32)value;
                return;
            }
        }

	/* Create a new space for the properties and copy the
         * old properties into the new area.
         */
        new_sproperties = (XFONT_PROP *) malloc((i+2)*sizeof(XFONT_PROP));
        new_sproperties[0].name = copystring(name);
	if (type == STR)
            new_sproperties[0].value = copystring(value);
	else
            new_sproperties[0].value = (Unsgn32)value;
        memcpy(&new_sproperties[1], sproperties, (i+1)*sizeof(XFONT_PROP));
        free(sproperties);
	sproperties = new_sproperties;

	/* New space for stringprops */
        new_stringprops = (char *) malloc((i+2)*sizeof(char));
        new_stringprops[0] = type;
        memcpy(&new_stringprops[1], stringprops, (i+1)*sizeof(char));
        free(stringprops);
	stringprops = new_stringprops;
    } else {
	sproperties = (XFONT_PROP *) malloc(2*sizeof(XFONT_PROP));
	sproperties[0].name = copystring(name);
	if (type == STR)
	    sproperties[0].value = copystring(value);
	else
	    sproperties[0].value = (Unsgn32)value;
	sproperties[1].name = 0;
	sproperties[1].value = 0;
	stringprops = (char *) malloc(2*sizeof(char));
	stringprops[0] = type;
	stringprops[1] = 0;
	mem2free = 1;
    } 
    (*num_props)--;
}

/* concatenate token and rest of line, stripping enclosing quotes */
static char *
dequote(str)
char *str;
{
    char	*p = token;
    char	*q = str;

    if (*p == '"')
        p++;
    while (*p && *p > ' ') {
	if (*p == '"') {
	    *q = '\0';
	    return str;
	}
	*q++ = *p++;
    }
    p = linep;
    while (p < linee && *p && *p != '"')
	*q++ = *p++;
    *q = '\0';
    return str;
}

FONT
cst_readadobefont(file, len, name)
    char       *file;
    char       *name;
{
    register struct AdobeGlyphs *p = 0;
    REF         fref;
    struct sh_glyph g;
    int         maxindex = 0;
    char	savetoken[BUFSIZ];
    char	buf[BUFSIZ];
    int		charcount = 0;
    int		tokenlen;
    char       *formatversion = "0.0";
    int         Xfont = strncmp(name + strlen(name) - 4, ".bdf", 4) == 0;
    int         only_full_name = 0;
    int		explicit_font_encoding = 0;
    int		default_char_supplied = 0;
    int		nprops = -1; /* counts both types of props except duplicates */
    char	in_props = 0;
    register    i;
#ifdef R3COMPAT
    char       *charname = 0;
    int		digitwidths = 0;
    int		digitcount = 0;
    int		savexres;
    int		savexheight = -1;
    char	prop_font = 0;
    char	prop_point_size = 0;
    char	prop_resolution = 0;
    char	prop_x_height = 0;
    char	prop_quad_width = 0;
#endif
    
#ifdef DEBUG
    if (debug)
	fprintf(stderr, "cst_readadobefont: XFont = %d\n", Xfont);
#endif /* DEBUG */

    filee = file + len;
    linee = file;
    filename = name;
    lineno = 0;
    NAdobeGlyphs = 0;
    NNamedAdobeGlyphs = 0;
    memset(AGroot, 0, sizeof AGroot);
    memset((char *) &AdobeFont, 0, sizeof AdobeFont);
    AdobeFont.type = cs_font_type;
    assign_ref(fref, &AdobeFont);
    AdobeFont.access = full_access;
    AdobeFont.refcount = 1;

    AdobeFont.ftype = LRbitmapFont;

    if (matrix_encoding) {
#ifdef DEBUG
	if (debug)
	    fprintf(stderr, "convertfont: using MatrixEncoding\n");
#endif /* DEBUG */
	AdobeFont.encoding = MatrixEncoding;
	explicit_font_encoding = 1;
	this_map = 0;
    } else {
	AdobeFont.encoding = AdobeEncoding;
	this_map = find_map("latin");
    }

    AdobeFont.firstRow = 0377;
    AdobeFont.lastRow = 0;
    AdobeFont.firstCol = 0377;
    AdobeFont.lastCol = 0;
    while (getline()) {
	if (gettoken() == 0)
	    continue;
	tokenlen = linep - token;
	strncpy(savetoken, token, tokenlen);
	savetoken[tokenlen < BUFSIZ ? tokenlen : BUFSIZ - 1] = '\0';
	lowercase();
	{
	    register    index = LookupName(token, tokenlen, keywords,
				       sizeof keywords / sizeof keywords[0]);
	    if (index < 0) {
		if (in_props) {

	            /* handle arbitrary properties */
		    if (gettoken() == 0) {
                	fprintf(stderr, "missing '%s' parameter value\n",
				savetoken);
		    } else if (startswith("\"")) {
		    	SetArbProperty(savetoken, dequote(buf), STR, &nprops);
#ifdef R3COMPAT
			if (strncmp("font", savetoken, 4) == 0)
			    prop_font = 1;
#endif
		    } else if (isinteger(token)) {
		    	SetArbProperty(savetoken, atoi(token), INT, &nprops);
                    } else {
                        fprintf(stderr,"invalid '%s' parameter value\n",
                                savetoken);
		    }
		}
		continue;
	    }

	    switch (keywords[index].index) {
	    case 1:		/* bbx */
		g.gl_WIDTH = getint(DECIMAL);
		g.gl_HEIGHT = getint(DECIMAL);
		g.gl_TYPE = RAS_OPT_SPACE | RAS_DEPTH_1 | RAS_ALIGN_16;
		p->glyph.origin.x = -getint(DECIMAL);
		p->glyph.origin.y = g.gl_HEIGHT + getint(DECIMAL);
		break;
	    case 2:		/* bitmap */
		if ((p->glyph.glyph = (GLYPH) falloc(Get_Glyph_Size(&g))) == 0)
		    syntax();
		memset(p->glyph.glyph, 0, Get_Glyph_Size(&g));
		*p->glyph.glyph = g;
		{
		    register unsigned short *bits = (unsigned short *) (p->glyph.glyph + 1);
		    i = 0;

		    while (1) {
			register    n = (((int)g.gl_WIDTH + 15) >> 4);
			register    k;
			register unsigned short w;

			if (blgetline() == 0)
			    break;
			token = linep;
			if (startswith("endchar")) {
			    g.gl_HEIGHT = i;
			    break;
			}
			if (i >= (int)g.gl_HEIGHT)
			    syntax();
			while (n-- != 0) {
			    k = 16;
			    w = 0;
			    while (k > 0) {
				if (linep >= linee)
				    break;
				else if (isdigit(*linep)) {
				    w = (w << 4) + *linep - '0';
				    k -= 4;
				} else if (isalpha(*linep)) {
				    w = (w << 4) + (*linep & 7) + 9;
				    k -= 4;
				} else if (*linep == ' ') {
				    w <<= 1;
				    k--;
				} else if (*linep == '\t') {
				    do {
					w <<= 1;
					k--;
				    } while (k & 7);
				} else if (*linep == '*') {
				    w = (w << 1) | 1;
				    k--;
				} else
				    syntax();
				linep++;
			    }
			    if (k > 0)
				w <<= k;

#ifdef LITTLEENDIAN
			    *bits++ = (ReverseBitsInByte[w & 0xFF] << 8)
				| ReverseBitsInByte[w >> 8];
#else
			    *bits++ = w;
#endif
			}
			i++;
		    }
		}
		if ((g.gl_WIDTH <= 0 || g.gl_HEIGHT <= 0)
			&& p->glyph.width.x == 0
			&& p->glyph.width.y == 0) {
		    NAdobeGlyphs--;	/* delete empty glyphs */
		    if (p->name_index >= 0)
			NNamedAdobeGlyphs--;
		}

#ifdef R3COMPAT
		/* computations for X_HEIGHT and QUAD_WIDTH later */
		if (charname) 
		    if ((charname[0] == 'x') && (charname[1] == '\0'))
		        savexheight = g.gl_HEIGHT;
		    else if ((strcmp(charname, "zero") == 0)  ||
		             (strcmp(charname, "one") == 0)   ||
		             (strcmp(charname, "two") == 0)   ||
		             (strcmp(charname, "three") == 0) ||
		             (strcmp(charname, "four") == 0)  ||
		             (strcmp(charname, "five") == 0)  ||
		             (strcmp(charname, "six") == 0)   ||
		             (strcmp(charname, "seven") == 0) ||
		             (strcmp(charname, "eight") == 0) ||
		             (strcmp(charname, "nine") == 0)) {
			digitwidths += roundfr(p->glyph.width.x);
			digitcount++;
		    }
#endif
		break;
	    case 3:		/* chars */
		charcount = getint(DECIMAL);
		break;
	    case 4:		/* comment */
		if (gettoken())
		    if (tokenis("encoding")) {
			if (explicit_font_encoding) {
			    gettoken();
			} else {
			    AdobeFont.encoding = getencoding();
			    explicit_font_encoding = 1;
			}
		    }
		    else if (tokenis("printermatched"))
			AdobeFont.printermatched = 1;
		    else if (tokenis("copyright") || AdobeFont.comment.owner == 0) {
			AdobeFont.comment.owner = token;
			*linee = 0;
		    } else if (tokenis("matrix")) {
			AdobeFont.matrix[0][0] = getfloat();
			AdobeFont.matrix[0][1] = getfloat();
			AdobeFont.matrix[1][0] = getfloat();
			AdobeFont.matrix[1][1] = getfloat();
			AdobeFont.matrix[2][0] = getfloat();
			AdobeFont.matrix[2][1] = getfloat();
		    }
		break;
	    case 5:		/* dwidth */
		p->glyph.width.x = fracti(getint(DECIMAL));
		p->glyph.width.y = fracti(getint(DECIMAL));
		break;
	    case 6:		/* encoding */
		{
		    register    encoding = getint(DECIMAL);
		    if (encoding < 0)
			encoding = getint(DECIMAL);
		    p->supplied_encoding = token ? encoding : -1;
/*-		    if (slot >= 0 && p->slot < 0) {
			register    byte;

			p->slot = slot;
			byte = p->slot >> 8;
			if (byte > AdobeFont.lastRow)
			    AdobeFont.lastRow = byte;
			if (byte < AdobeFont.firstRow)
			    AdobeFont.firstRow = byte;
			byte = p->slot & 0xFF;
			if (byte > AdobeFont.lastCol)
			    AdobeFont.lastCol = byte;
			if (byte < AdobeFont.firstCol)
			    AdobeFont.firstCol = byte;
			if (p->slot > maxindex)
			    maxindex = p->slot;
		    } */
		}
		break;
	    case 8:		/* endfont */
		if (charcount < 0)
		    fprintf(stderr, "Chars parameter less than number of characters supplied.\n");
		else if (charcount > 0)
		    fprintf(stderr, "Chars parameter greater than number of characters supplied.\n");
		break;
	    case 9:		/* font */
		if (AdobeFont.fam.name == 0	/* strcmp(formatversion,"1.4")
						 * > 0 */
			&& getqtoken()) {
		    register char *scanp;
		    int         xname;

		    AdobeFont.fam.name = token;
		    *linep = 0;
		    CheckSpecialName();
		    for (xname = 0, scanp = token; *scanp; scanp++)
			if (*scanp == '-')
			    xname++;
		    /* for names ending in .bdf, chop it off */
		    if (strncmp(token + strlen(token) - 4, ".bdf", 4) == 0) {
			lowercase();
			token[strlen(token) - 4] = '\0';
		        AdobeFont.fam.name = token;
		    }
		    if (xname > 4) {	/* X lfd name! */
			lowercase();	/* X wants case insensitive */
			x_name = token;
			AdobeFont.fam.name = 0;
			Xfont = 0;	/* treat new format BDF files like AFB
					 * files */
#ifdef DEBUG
			if (debug)
			    fprintf(stderr, "Xfont -> 0 because LFD name\n");
#endif /* DEBUG */
			break;
		    }
		    for (scanp = linep, xname = 0; scanp > token;)	{
			if (*--scanp == '/') {
			    AdobeFont.fam.name = scanp + 1;
			    xname++;
			    break;
			}
		    }
		    /* don't do *anything* to X fonts */
		    if (!xname  && !Xfont)
			for (scanp = linep; *scanp-- = 0, isdigit(*scanp););
		}
		break;
	    case 11:		/* size */
		AdobeFont.matrix[0][0] = getint(DECIMAL);
		AdobeFont.matrix[1][1] = AdobeFont.matrix[0][0];
#ifdef R3COMPAT
		savexres = getint(DECIMAL);
#endif
		break;
	    case 12:		/* startchar */
#ifdef R3COMPAT
		charname = (char *)0;
#endif
		p = AGL(NAdobeGlyphs++);
		gettoken();
		p->slot = -1;
		p->name_index = -1;
		p->supplied_encoding = -1;
		if (token) {
		    p->name_index = LookupSymname();
		    if (p->name_index >= 0)
			NNamedAdobeGlyphs++;
		    *linep = 0;
#ifdef R3COMPAT
		    charname = token;
#endif
		}
		memset(&p->glyph, 0, sizeof &p->glyph);
		memset(&g, 0, sizeof g);
		charcount--;
		break;
	    case 13:		/* startfont */
		if (gettoken()) {
		    formatversion = token;
		    *linep = 0;
		}
		break;
	    case 15:		/* startproperties */
		/* Permit a missing value here to support AFB */
		nprops = getint(DECIMAL);
		in_props = 1;
		break;
	    case 16:		/* endproperties */
		in_props = 0;
		if (strncmp(formatversion, "1.4", 3) == 0)
		    break;
		if (nprops < 0)
		    fprintf(stderr, "StartProperties parameter less than number of properties supplied.\n");
		else if (nprops > 0)
		    fprintf(stderr, "StartProperties parameter greater than number of properties supplied.\n");
		break;
	    case 17:		/* fontascent */
	    case 18:		/* font_ascent */
		i = getint(DECIMAL);
		if (i)
		    AdobeFont.ascent.y = fracti(i);
		while (linep < linee && *linep <= ' ')
		    linep++;
		if (linep < linee) {
		    AdobeFont.ascent.x = AdobeFont.ascent.y;
		    i = getint(DECIMAL);
		    if (i)
		        AdobeFont.ascent.y = fracti(i);
		}

/* bdftosnf parses FONT_ASCENT, FONT_DESCENT AND DEFAULT_CHAR, but does
 * not write them into the font binary as there is space in the font
 * structure for this info.  We preserve this behavior and fabricate the
 * properties when creating a BDF version. */
#ifdef UNOFFICIALPROPERTIES
		SetArbProperty(savetoken, i, INT, &nprops);
#else
		nprops--;
#endif
		break;
	    case 19:		/* fontdescent */
	    case 20:		/* font_descent */
		i = getint(DECIMAL);
		if (i)
		    AdobeFont.descent.y = -fracti(i);
		while (linep < linee && *linep <= ' ')
		    linep++;
		if (linep < linee) {
		    AdobeFont.descent.x = AdobeFont.descent.y;
		    i = getint(DECIMAL);
		    if (i)
		        AdobeFont.descent.y = -fracti(i);
		}
#ifdef UNOFFICIALPROPERTIES
		SetArbProperty(savetoken, i, INT, &nprops);
#else
		nprops--;
#endif
		break;
	    case 21:		/* default_char */
		AdobeFont.defaultchar = getint(DECIMAL);
		default_char_supplied = 1;
#ifdef UNOFFICIALPROPERTIES
		SetArbProperty(savetoken, AdobeFont.defaultchar, INT, &nprops);
#else
		nprops--;
#endif
		break;
	    case 22:		/* point_size */
		{
		    int		i = getint(DECIMAL);
		    AdobeFont.properties = 
			SetProperty(AdobeFont.properties,
				    59, i, &nprops);
#ifdef R3COMPAT
		    prop_point_size = 1;
#endif
		    if (AdobeFont.matrix[0][0] == 0) {
		        float	psize = i;

		    /*
		     * There's a small problem: The Adobe spec says that font
		     * sizes are specified in points.  For some reason, the X
		     * folks decided to use decipoints (10'ths of a point)
		     * rather than allowing decimal points in numbers.  So we
		     * attempt here to "guess" whether to use decipoints or
		     * not
		     */

		        if (Xfont || psize >= 60)
			    psize /= 10.0;
		        AdobeFont.matrix[0][0] = psize;
		        AdobeFont.matrix[1][1] = AdobeFont.matrix[0][0];
		    }
		}
		break;
	    case 23:		/* family_name */
		if (gettoken()) 
		    SetArbProperty(savetoken, dequote(buf), STR, &nprops);
		break;
/* REMIND - The next four properties are an ugly hack because I wanted
 *	    backward compatibility, but there is no real reason. They
 *	    should be at the end of the switch along with the other X
 *	    font properties. To do this just alter the keywords to have
 *	    the correct numbering.
 */
	    case 24:		/* resolution */
		    AdobeFont.properties =
			SetProperty(AdobeFont.properties,
				    60, getint(DECIMAL), &nprops);
#ifdef R3COMPAT
		    prop_resolution = 1;
#endif
		break;
	    case 25:		/* x_height */
		    AdobeFont.properties =
			SetProperty(AdobeFont.properties,
				    56, getint(DECIMAL), &nprops);
#ifdef R3COMPAT
		    prop_x_height = 1;
#endif
		break;
	    case 26:		/* weight */
		    AdobeFont.properties =
			SetProperty(AdobeFont.properties,
				    58, getint(DECIMAL), &nprops);
		break;
	    case 27:		/* quad_width */
		    AdobeFont.properties =
			SetProperty(AdobeFont.properties,
				    57, getint(DECIMAL), &nprops);
#ifdef R3COMPAT
		    prop_quad_width = 1;
#endif
		break;
/* REMIND - END OF UGLY HACK */
	    case 28:		/* copyright */
		{
		    char       *comment = token;

		    if (gettoken()
			    && !startswith("public domain")
			    && !startswith("share and enjoy")) {
			AdobeFont.comment.owner = comment;
		    }
		    *linee++ = 0;
		    SetArbProperty(savetoken, dequote(buf), STR, &nprops);
		}
		break;
	    case 29:		/* attributes */
		break;
	    case 30:		/* x_lfd_name */
		{
		    if (gettoken()) {
			lowercase();
			x_name = token;
			*linee++ = 0;
			SetArbProperty(savetoken, dequote(buf), STR, &nprops);
		    }
		}
		break;
	    case 31:		/* device_font_name */
		Xfont = 0;	/* treat new format BDF files like AFB files */

#ifdef DEBUG
		if (debug)
		    fprintf(stderr, "XFont -> 0 because DEVICE_FONT_NAME seen\n");
#endif /* DEBUG */
		if (AdobeFont.fam.name == 0 || only_full_name)
		    AdobeFont.fam.name = getqtoken();
		SetArbProperty(savetoken, token, STR, &nprops);
		CheckSpecialName();
		break;
	    case 32:		/* full_name */
		Xfont = 0;	/* treat new format BDF files like AFB files */
#ifdef DEBUG
		if (debug)
		    fprintf(stderr, "XFont -> 0 because FULL_NAME seen\n");
#endif DEBUG
		getqtoken();
		SetArbProperty(savetoken, token, STR, &nprops);
		if (AdobeFont.fam.name == 0) {
		    register char *fscanp;
		    only_full_name = 1;
		    AdobeFont.fam.name = token;
		    if (strncmp(AdobeFont.fam.name, "Bitstream ", 10) == 0)
			AdobeFont.fam.name += 10;
		    for (fscanp = AdobeFont.fam.name; *fscanp; fscanp++)
			if (*fscanp == ' ')
			    *fscanp = '-';
		}
		CheckSpecialName();
		break;
	    case 33:	/* min_space */
	    case 34:	/* norm_space */
	    case 35:	/* max_space */
	    case 36:	/* end_space */
	    case 37:	/* superscript_x */
	    case 38:	/* superscript_y */
	    case 39:	/* subscript_x */
	    case 40:	/* subscript_y */
	    case 41:	/* underline_position */
	    case 42:	/* underline_thickness */
	    case 43:	/* strikeout_ascent */
	    case 44:	/* strikeout_descent */
	    case 45:	/* italic_angle */
		/* this property handling code is not very general.
		 * it needs to be maintained for compatibility however.
		 *
		 * 	It should have used Xatom.h to get the
		 *	correct atom values - but this is a limited
		 * 	solution anyway, should take abitrary
		 * 	properties and create new atoms.
		 */
		AdobeFont.properties = 
		    SetProperty(AdobeFont.properties,
				keywords[index].index + 10,
				getint(DECIMAL), &nprops);
		break;
	    }
	}
    }
    {
	register char *s;
	extern char* strrchr();
	int j = 0;

#ifdef R3COMPAT
	/* The following generates certain font properties if they have not
	 * been supplied by the font.  This is done by bdftosnf in R4 (and
	 * bdftopcf in R5) to * support R3 clients and by convertfont because 
	 * clients have come to expect the behavior.  (use of j is throwaway.)
	 */
        if (!prop_font && AdobeFont.fam.name)
	    SetArbProperty("FONT", AdobeFont.fam.name, STR, &j);
        if (!prop_x_height && (savexheight != -1))
	    AdobeFont.properties =
		SetProperty(AdobeFont.properties, 56, savexheight, &j);
	if ((!prop_quad_width) && digitcount) 
	    AdobeFont.properties =
		SetProperty(AdobeFont.properties, 57, 
		(int)((float)digitwidths/(float)digitcount), &j);
        if (!prop_point_size)
	    AdobeFont.properties =
		SetProperty(AdobeFont.properties, 59, 
		(int)AdobeFont.matrix[0][0]*10, &j);
        if (!prop_resolution)
	    AdobeFont.properties =
	        SetProperty(AdobeFont.properties, 60, savexres, &j);
#endif

	/* Last name is always null, last value holds count of stringed props */
	if (sproperties) {
	    i = 0, j = 0;
	    if (!AdobeFont.properties) {
		AdobeFont.properties = (XFONT_PROP *)malloc(sizeof(XFONT_PROP));
		AdobeFont.properties[0].name = 0;
	    } else {
	        while (AdobeFont.properties[i].name != 0L)
		    i++;
	    }
	    while (sproperties[j].name != 0L)
		j++;
	    AdobeFont.properties[i].value = j;
	}
	if ((s = strrchr(name, '/')) == 0)
	    s = name;
	while (*s == '/')
	    s++;
	i = strlen(s);
	if (strncmp(s + i - 5, ".bits", 5) == 0) {
	    register char *d = (char *) falloc(i - 4 + 1);
	    register    extp = i - 5;

	    while (isdigit(s[extp - 1]))
		extp--;
	    AdobeFont.fam.name = d;
	    strncpy(d, s, extp);
	    d[extp] = 0;
	    CheckSpecialName();
	}
    }
    /* dont_munge_name: */
    if (NNamedAdobeGlyphs*100/NAdobeGlyphs < 90 || this_map == 0) {
	/*
	 * If the hit rate on looking up names isn't at least 60%, mark this
	 * font as having an "unknown" encoding
	 */
	if (!explicit_font_encoding) {
/*-	    fprintf(stderr, "Punting to unknown on %s (%d%%)\n",
		filename, NNamedAdobeGlyphs*100/NAdobeGlyphs); */
	    AdobeFont.encoding = UnknownEncoding;
	}
	this_map = 0;
    }
    for (i = NAdobeGlyphs; --i >= 0;) {
	p = AGL(i);
	if (this_map == 0)
	    p->slot = p->supplied_encoding;
	else
	    p->slot = p->name_index < 0 ? -1 : p->name_index + 1;
	if (p->slot > maxindex)
	    maxindex = p->slot;
    }
    if (AdobeFont.encoding == JISC6226Encoding) {
	AdobeFont.firstRow = 040;
	AdobeFont.lastRow = 0177;
	AdobeFont.firstCol = 040;
	AdobeFont.lastCol = 0177;
    } else if (AdobeFont.encoding == MatrixEncoding) {
	for (i = NAdobeGlyphs; --i >= 0;) {
	    register    byte;
	    p = AGL(i);
	    byte = (p->slot >> 8) & 0xFF;
	    if (byte > (int)AdobeFont.lastRow)
		AdobeFont.lastRow = byte;
	    if (byte < (int)AdobeFont.firstRow)
		AdobeFont.firstRow = byte;
	    byte = p->slot & 0xFF;
	    if (byte > (int)AdobeFont.lastCol)
		AdobeFont.lastCol = byte;
	    if (byte < (int)AdobeFont.firstCol)
		AdobeFont.firstCol = byte;
	}
    } else if (AdobeFont.encoding == RowEncoding) {
      if (this_map && (strcmp(this_map->name,"kanji") == 0)) {
		AdobeFont.firstRow = 0x21;
		AdobeFont.lastRow = 0x74;
		AdobeFont.firstCol = 0x21;
		AdobeFont.lastCol = 0x7e;
      } else if (this_map && ( (strcmp(this_map->name, "chinese-t") == 0) ||
			(strcmp(this_map->name, "chinese-t2") == 0) ||
			(strcmp(this_map->name, "chinese-t14") == 0) ||
			(strcmp(this_map->name, "korean") == 0) ) ) {
		AdobeFont.firstRow = 0x21;
		AdobeFont.lastRow = 0xfe;
		AdobeFont.firstCol = 0x21;
		AdobeFont.lastCol = 0xfe;
      }
    } else {
	AdobeFont.firstRow = 0;
	AdobeFont.lastRow = 0;
	AdobeFont.firstCol = 0;
	AdobeFont.lastCol = 0377;
    }

#ifdef DEBUG
    if (debug)
	fprintf(stderr,"firstRow = 0x%x, lastRow = 0x%x, firstCol = 0x%x, lastCol = 0x%x\n",
		AdobeFont.firstRow, AdobeFont.lastRow,
		AdobeFont.firstCol, AdobeFont.lastCol);
#endif DEBUG

    {
	register FONT f;

	/*
	 * Don't use new() processing because of size calculation. Don't do
	 * entity initialization since copying AdobeFont into new font.  This
	 * new font is only used by convertfont() so don't worry about the
	 * refcount, etc.  rdbfont processing in the server will do the right
	 * thing when the server reads in a font.
	 */
	i = sizeof(struct font) + (maxindex + 1) * sizeof(struct wglyph);
	f = (FONT) falloc(i);
	memset((char *) f, 0, i);
	*f = AdobeFont;

	f->nglyphs = maxindex + 1;
	for (i = NAdobeGlyphs; --i >= 0;) {
	    register struct AdobeGlyphs *cap = AGL(i);
	    if (cap->slot >= 0) {
		f->glyphs[cap->slot] = cap->glyph;
		if (default_char_supplied)
		   if (cap->supplied_encoding == AdobeFont.defaultchar)
		       f->defaultchar = cap->slot;
	    }

	}
	return f;
    }
}

CheckSpecialName()
{
    if (foldedeq(AdobeFont.fam.name, "symbol")) {
	AdobeFont.encoding = AdobeSymbolEncoding;
	this_map = find_map("symbol");
    }
    if (foldedeq(AdobeFont.fam.name, "zapfdingbats")) {
	AdobeFont.encoding = DingbatsEncoding;
	this_map = find_map("dingbats");
    }
}

static struct NameMap metrickeywords[] =
{
    Cname(c, 1),
    Cname(comment, 2),
    Cname(font, 4),
    Cname(fontbbox, 3),
    Cname(fontboundingbox, 3),
    Cname(fontname, 4),
    Cname(fullname, 5),
    Cname(notice, 6),
    Cname(startfontmetrics, 7),
};


FONT
cst_readfontmetrics(file, len, name)
    char       *file;
    char       *name;
{
    register struct AdobeGlyphs *p = 0;
    int         maxindex = 0;

    filee = file + len;
    linee = file;
    filename = name;
    lineno = 0;
    NAdobeGlyphs = 0;
    memset(AGroot, 0, sizeof AGroot);
    memset(&AdobeFont, 0, sizeof AdobeFont);
    AdobeFont.ftype = PrinterWidthFont;
    AdobeFont.encoding = AdobeEncoding;
    this_map = find_map("latin");
    AdobeFont.printermatched = 1;
    while (getline()) {
	if (gettoken() == 0)
	    continue;
	lowercase();
#define expecting(s) gettoken(); if(!tokenis(s)) syntax();
	{
	    register    index = LookupName(token, linep - token, metrickeywords,
			   sizeof metrickeywords / sizeof metrickeywords[0]);
	    if (index >= 0)
		switch (metrickeywords[index].index) {
		case 1:	/* c */
		    p = AGL(NAdobeGlyphs++);
		    p->supplied_encoding = getint(DECIMAL);
		    expecting(";");
		    expecting("wx");
		    p->glyph.width.x = fraction(getint(DECIMAL), 1000);
		    expecting(";");
		    expecting("n");
		    gettoken();
		    p->name_index = LookupSymname();
		    p->glyph.glyph = 0;
		    p->glyph.origin.x = 0;
		    p->glyph.origin.y = 0;
		    p->glyph.width.y = 0;
		    break;
		case 2:	/* comment */
		case 6:	/* notice */
		    if (gettoken())
			if (tokenis("encoding"))
			    AdobeFont.encoding = getencoding();
			else if (tokenis("copyright") || AdobeFont.comment.owner == 0) {
			    AdobeFont.comment.owner = token;
			    *linee = 0;
			}
		case 7:	/* startfontmetrics */
		    break;
		case 3:	/* fontbbox */
		    {
			int         llx,
			            lly,
			            urx,
			            ury;

			llx = getint(DECIMAL);
			lly = getint(DECIMAL);
			urx = getint(DECIMAL);
			ury = getint(DECIMAL);
			AdobeFont.size.x = urx - llx;
			AdobeFont.size.y = ury - lly;
			AdobeFont.origin.x = -llx;
			AdobeFont.origin.y = ury;
		    }
		    break;
		case 4:	/* fontname */
		case 5:	/* fullname */
		    if (AdobeFont.fam.name == 0 && gettoken()) {
			register    len = linep - token;

			AdobeFont.fam.name = (char *)
			    falloc(len + 1);
			strncpy(AdobeFont.fam.name, token, len);
			AdobeFont.fam.name[len] = 0;
			CheckSpecialName();
		    }
		    break;
		}
	}
    }
    {
	register FONT f;
	register    i;
	for (i = NAdobeGlyphs; --i >= 0;) {
	    p = AGL(i);
	    if (p->name_index < 0 || (this_map == 0 && p->supplied_encoding >= 0))
		p->slot = p->supplied_encoding;
	    else
		p->slot = p->name_index + 1;
	    if (p->slot > maxindex)
		maxindex = p->slot;
	}
	i = sizeof(struct font) + (maxindex + 1) *
	    sizeof(struct wglyph);
	f = (FONT) falloc(i);
	memset((char *) f, 0, i);
	*f = AdobeFont;
	f->nglyphs = maxindex + 1;
	for (i = NAdobeGlyphs; --i >= 0;) {
	    register struct AdobeGlyphs *cap = AGL(i);
	    if (cap->slot >= 0)
		f->glyphs[cap->slot] = cap->glyph;
	}
	return f;
    }
}
