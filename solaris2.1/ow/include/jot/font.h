/*
 *	@(#)font.h 1.23 92/05/06 Copyright 1990-91 Sun Microsystems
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

#include <portable/c_varieties.h>
#include <jot/jot.h>
#include <jot/cps.h>

/* known facecode types - bits OR'd together. */
#define Jot_FC_ROMAN	0
#define Jot_FC_BOLD	1
#define Jot_FC_ITALIC	2
#define Jot_N_FACECODES	(1 << Jot_FC_ITALIC)
    /* Roman, Bold, Italic, BoldItalic */

struct JotFont {
    struct JotFont  *next;
    char	    *name;
    struct Jot_font *fonts[Jot_N_FACECODES];
};

typedef struct Jot_font {
    JotFont	    *family;
    struct Jot_font *next;	/* next in chain */
    char	    *name;	/* font name */
    boolean	    pmatched;	/* is the font printermatched? */
    short	    facecode;	/* face code bits */
    short	    size;	/* size in points */
    fixed	    bbheight;	/* height in points */
    fixed	    descent;	/* distance from descender to baseline */
    fixed	    ascent;	/* and from baseline to highest ascender */
    unsigned short  nchars;	/* the number of characters in the font */
    wire_TokenArray tokens;	/* server token values (one per wire) */
    fixed	    width[1];	/* The array of widths */
} Jot_font;

EXTERN_FUNCTION(Jot_font *Jot_font_from_family,
		(JotFont *family, int facecode,
		 int size, boolean pm));
EXTERN_FUNCTION( void Jot_font_setfont, (Jot_font *f, int w));
EXTERN_FUNCTION(JotFont	*JotFont_New, (char *name) );

#define JotFont_Name(f)		((f)->name)
#define JotFont_Width(f, c)	roundfr((f)->width[(c)])
#define JotFont_Height(f)	roundfr((f)->bbheight)
