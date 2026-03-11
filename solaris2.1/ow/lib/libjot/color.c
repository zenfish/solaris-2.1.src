/*
 *	@(#)color.c 1.16 92/05/06 Copyright 1990-91 Sun Microsystems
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
#include "jot_private.h"
#include "color_cps.h"

#define HASHSIZE	64	/* power of two, please! */
#define hash(r, g, b)	(((r) << 3) + ((g) << 2) + ((b) << 1))

static JotColor *color_ht[HASHSIZE];

static JotColor *
color_lookup(int r, int g, int b)
{
    JotColor    *c;
    int		    hashval;

    hashval = hash(r, g, b) & (HASHSIZE - 1);
    for (c = color_ht[hashval]; c != 0; c = c->next)
	if (c->r == r && c->g == g && c->b == b)
	    break;

    return c;
}

static JotColor *
color_add(int r, int g, int b)
{
    JotColor    *c;
    int		    hashval;

    if (r >= 256)
	r = 255;
    if (g >= 256)
	g = 255;
    if (b >= 256)
	b = 255;

    hashval = hash(r, g, b) & (HASHSIZE - 1);
    for (c = color_ht[hashval]; c != 0; c = c->next)
	if (c->r == r && c->g == g && c->b == b)
	    break;
    if (c == 0) {
	c = (JotColor *) malloc(sizeof (JotColor));
	memset((char *) c, 0, sizeof (JotColor));
	c->r = r;
	c->g = g;
	c->b = b;
	c->next = color_ht[hashval];
	color_ht[hashval] = c;
    }

    return c;
}

/* create a color */
JotColor *
JotColor_New(int r, int g, int b)
{
    JotColor    *c;
    int		token;
    wire_Wire   wire;

    if (r < 0 || g < 0 || b < 0 ||
	r > 255 || g > 255 || b > 255)
	return_error((JotColor *) 0, Jot_ERANGECHECK);

    return color_add(r, g, b);
}

void
JotColor_SetColor(JotColor *c, wire_Wire wire)
{
    int	token;

    token = wire_RetrieveToken(&c->tokens, wire);
    if (token == -1) {
	token = wire_AllocateTokens(wire, 1);
	wire_RememberToken(&c->tokens, wire, token);
	cps_creatergbcolor(fixedi(c->r) / 255, fixedi(c->g) / 255,
			   fixedi(c->b) / 255, token);
    }
    cps_usecolor(token);
}

void
Jot_color_WireReopened(wire_Wire wire)
{
    JotColor	*color;
    int		i;

    for (i = 0; i < HASHSIZE; i++)
	for (color = color_ht[i]; color != 0; color = color->next)
	    wire_check_token(&color->tokens, wire);
}
