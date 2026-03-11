/*
 *	@(#)styles.h 1.14 92/05/06 Copyright 1990-91 Sun Microsystems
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

#ifndef _STYLES_INCLUDED_

#define _STYLES_INCLUDED_

#include <portable/c_varieties.h>
#include <jot/jot.h>
#include <jot/text.h>

/* well known formatter parameters, and values */

#define Jot_LINE_STYLE	0
    typedef enum {
	Jot_JUSTIFY = 200,
	Jot_LEFT_ALIGN,
	Jot_RIGHT_ALIGN,
	Jot_CENTER,
	Jot_CHARACTER_WRAP,
	Jot_CHARACTER_CLIP
    } JotLineStyle;

#define Jot_FIRST_INDENT    1
#define Jot_LEFT_INDENT	    2
#define Jot_RIGHT_INDENT    3
#define Jot_SPACE_BEFORE    4
#define Jot_SPACE_AFTER	    5
#define Jot_LINE_SPACING    6
#define Jot_TAB_STOPS	    7
#   define Jot_isparagraph_parameter(p)	((p) <= Jot_TAB_STOPS)
#define Jot_FONT_FAMILY	    8
#define Jot_BOLD	    9
#define Jot_ITALIC	    10
#define Jot_UNDERLINE	    11
#define Jot_STRIKETHRU	    12
#define Jot_FONT_SIZE	    13
#define Jot_BASELINE	    14
#define Jot_FG_COLOR	    15
#define Jot_BG_COLOR	    16
#define Jot_PRINTER_MATCH   17
#define Jot_NPARAMS	    18
#define Jot_RULER_NAME	    19
#define Jot_PEOF	    Jot_NPARAMS

#define Jot_OFF		    0
#define Jot_ON		    1
#define Jot_INVERT	    2

/* A snapshot of the values of the various formatter parameters, and
   other pertinent info. */
typedef struct {
    int		    parameters[Jot_NPARAMS];
    int		    next_style_pos;	/* pos of next style change */
    JotFont	    *font;		/* font resulting from current state
					   of parameters */
} Jot_formatter_info;

typedef struct {
    char    which;	/* what paramater we're modifying */
    int	    value;	/* the value used in the modification */
} Jot_mparam;

typedef struct JotRuler {
    Bytestring	    *mods;	    /* parameter modifications */
    char	    *name;	    /* name of this style */
    int		    nmods;	    /* number of mods */
    struct JotRuler *following;	    /* ruler than follows this one */
    struct JotRuler *basedon;	    /* this ruler inherits from basedon */
} JotRuler;

EXTERN_FUNCTION(JotRuler *JotRuler_New, (_VOID_) );
EXTERN_FUNCTION(boolean JotRuler_Insert, (JotText *text, JotRuler *ruler, int pos) );
EXTERN_FUNCTION(void JotRuler_Delete, (JotText *text, int slot) );
EXTERN_FUNCTION(void JotRuler_SetBasedOn, (JotRuler *first, JotRuler *basedon) );
EXTERN_FUNCTION(void JotRuler_SetFollowing, (JotRuler *first, JotRuler *second) );
EXTERN_FUNCTION(void JotRuler_Clear, (JotRuler *ruler) );
EXTERN_FUNCTION(void JotRuler_SetParameters, (JotRuler *ruler, DOTDOTDOT) );
EXTERN_FUNCTION(void JotRuler_GetParameters, (JotRuler *r, JotView *v, DOTDOTDOT));
EXTERN_FUNCTION(void JotRuler_Free, (JotRuler *ruler) );
EXTERN_FUNCTION(JotRuler *JotRuler_RulerAtPosition, (JotText *t, int pos));
EXTERN_FUNCTION(JotRuler *JotRuler_DeleteAtPosition, (JotText *t, int pos));
EXTERN_FUNCTION(JotSpan *JotRuler_Span, (JotText *t, int pos));
EXTERN_FUNCTION(void JotRuler_Copy, (JotRuler *dest, JotRuler *src));

EXTERN_FUNCTION( boolean JotStyle_Apply, (JotSpan *s, int which, int value));
EXTERN_FUNCTION( void JotStyle_GetParameters, (JotView *v, int pos, DOTDOTDOT) );

#define JotRuler_Name(r)	(r)->name
#define JotRuler_Following(r)	(r)->following
#define JotRuler_BasedOn(r)	(r)->basedon

#endif
