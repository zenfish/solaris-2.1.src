/*
 *	@(#)font.c 1.32 92/07/13 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <wire/wire.h>
#include <jot/jot.h>
#include <jot/cps.h>
#include "assert.h"
#include "jot_private.h"
#include "psinter.h"
#include "font_cps.h"

#if defined(SUNOS41)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#else
#   include <libintl.h>
#endif 


/* Fonts are stored in a font hash table.  A font is hashed on the
   name, and then the linear search checks the size and
   printermatched flag.  This should be changed later.  Anyway, a
   request can be made for a font explicitely, with JotFont_New()
   or with JotFont_FontFromFamily().  FontFromFamily() takes a
   family name, a facecode (italics, bold, etc) and point size and
   a printermatched.  That routine looks in the family structure
   to find out the name of the font which corresponds to the
   name/facecode pair, and then looks up in the normal font table
   for actual font.  This might be too slow.  We'll see. */

#define HASHSIZE    128

static Jot_font	*font_hashtable[HASHSIZE];

static int
fontname_hash(char *s)
{
    int	c, hashval;

    hashval = 0;

    while (c = *s++)
	hashval = (hashval >> 2) + c;

    return hashval % HASHSIZE;
}

Jot_font *
Jot_font_lookup(char *name, int size, boolean pmatched)
{
    Jot_font	*font;
    int		hashval;

    hashval = fontname_hash(name);
    for (font = font_hashtable[hashval]; font != 0; font = font->next)
	if (font->size == size && font->pmatched == pmatched &&
	    strcmp(name, font->name) == 0)
	    break;
    return font;
}

static int  locatefont_tag, uploadfont_tag;

Jot_font *
Jot_font_new(char *name, int size, boolean pmatched)
{
    JotFont	*ff;
    Jot_font	*font;
    wire_Wire	wire;

    font = Jot_font_lookup(name, size, pmatched);
    wire = wire_Current();
    if (font == 0) {
	int	    i, nbytes, token, hashval, length, success;
	fixed	    bbheight, descent;

	wire_DrainSync(wire, NULL);
	cps_locatefont(name, &success, locatefont_tag);
	if (success == FALSE)
	    return 0;

	token = wire_AllocateTokens(wire, 1);
	cps_assignfont(name, size, pmatched, token);
	cps_uploadfont(token, &length, &bbheight, &descent, uploadfont_tag);

	nbytes = sizeof(Jot_font) + length * sizeof (font->width[0])
		+ strlen(name) + 1;
	font = (Jot_font *) jot_alloc(nbytes);
	if (font == 0)
	    return (Jot_font *) 0;

	memset((char *) font, 0, sizeof (Jot_font));
	font->size = size;
	font->pmatched = pmatched;
	font->nchars = length;
	font->name = (char *) &font->width[font->nchars];
	strcpy(font->name, name);
	font->bbheight = bbheight;
	font->descent = descent < 0 ? 0 : descent;
	font->ascent = font->bbheight - font->descent;
	for (i = font->nchars; --i >= 0; )
	    cps_fixed(&font->width[i]);

	hashval = fontname_hash(name);
	font->next = font_hashtable[hashval];
	font_hashtable[hashval] = font;
	wire_RememberToken(&font->tokens, wire, token);
    }
    return font;
}	

void
JotFont_Free(JotFont *f)
{
}

static char *fontdict_keynames[] = {
    "",
    "B",
    "I",
    "BI"
};

static JotFont	*fontfamilies = 0;

static void
font_init()
{
    JotFont *ff;
    char    familyname[256];
    int	    nfamilies, tag;

    wire_DrainSync(wire_Current(), NULL);
    tag = wire_AllocateTags(1);
    cps_uploadfontfamilies(&nfamilies, tag);
    if (nfamilies >= 1000) {
	fprintf(stderr, 
		dgettext (LIBJOT_TEXTDOMAIN,
		"libjot: error receiving font families - aborting!\n"));
	abort(0);
    }
    while (--nfamilies >= 0) {
	cps_getstring(familyname);
	ff = (JotFont *) malloc(sizeof *ff);
	memset((char *) ff, 0, sizeof *ff);
	ff->name = (char *) strdup(familyname);
	ff->next = fontfamilies;
	fontfamilies = ff;
    }
}

void
Jot_font_init()
{
    static int	beenhere = FALSE;

    cps_fontinit();
    if (!beenhere) {
	locatefont_tag = wire_AllocateTags(2);
	uploadfont_tag = locatefont_tag + 1;
	font_init();
	beenhere = TRUE;
    }
}

JotFont *
JotFont_New(char *name)
{
    JotFont *font;

    for (font = fontfamilies; font != 0; font = font->next)
	if (strcmp(font->name, name) == 0)
	    break;
    return font;
}

Jot_font *
Jot_font_from_family(JotFont *family, int facecode, int size, 
		     boolean printermatch)
{
    static int	tag = -1;
    Jot_font	*font;
    char	fontnamebuf[256], *fontname;

    if (tag == -1)
	tag = wire_AllocateTags(1);
    font = family->fonts[facecode];
    if (font == 0) {
	wire_DrainSync(wire_Current(), NULL);
	cps_get_font_name(family->name, fontdict_keynames[facecode],
			  fontnamebuf, tag);
	fontname = fontnamebuf;
    } else
	fontname = font->name;
    font = Jot_font_new(fontname, size, printermatch);
    if (font != 0) {
	font->family = family;
	if (family->fonts[facecode] == 0)
	    family->fonts[facecode] = font;
    }

    return font;
}

void
Jot_font_setfont(Jot_font *f, wire_Wire wire)
{
    int		token;

    token = wire_RetrieveToken(&f->tokens, wire);
    if (token == -1) { 
	token = wire_AllocateTokens(wire, 1);
	cps_assignfont(f->name, f->size, f->pmatched, token);
	wire_RememberToken(&f->tokens, wire, token);
    }
    cps_usefont(token);
}

void
Jot_font_WireReopened(wire_Wire wire)
{
    Jot_font	*font;
    int		i;

    for (i = 0; i < HASHSIZE; i++)
	for (font = font_hashtable[i]; font != 0; font = font->next)
	    wire_check_token(&font->tokens, wire);
}
