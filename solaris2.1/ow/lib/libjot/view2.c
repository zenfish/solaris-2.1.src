/*
 *	@(#)view2.c 1.4 92/05/06 Copyright 1990-91 Sun Microsystems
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

#include <ctype.h>
#include <stdarg.h>
#include <jot/jot.h>
#include <jot/view.h>
#include <jot/font.h>
#include <jot/text.h>
#include <jot/color.h>
#include <jot/span.h>
#include "assert.h"
#include "psinter.h"

#if !defined(SVR4)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#endif 

/* IO device driver routines for NeWS */

static void
NeWS_show(JotView *v, char *string, int length)
{
    cps_show(string, length);
}

static void
NeWS_widthshow(JotView *v, char *string, int length, fixed spshim)
{
    cps_widthshow(spshim, string, length);
}

static void
NeWS_setcolor(JotView *v, JotColor *c)
{
    JotColor_SetColor(c, JotView_Wire(v));
}

static void
NeWS_usefont(JotView *v, JotFont *f)
{
    JotFont_SetFont(f, JotView_Wire(v));
}

static void
NeWS_moveto(JotView *v, fixed x, fixed y)
{
    cps_fmoveto(x, y);
}

static void
NeWS_lineto(JotView *v, fixed x, fixed y)
{
    cps_flineto(x, y);
}

static void
NeWS_stroke(JotView *v)
{
    cps_stroke();
}

static Jot_device_ops	NeWS_Ops = {
    &NeWS_show, &NeWS_widthshow, &NeWS_setcolor, &NeWS_usefont,
    &NeWS_moveto, &NeWS_lineto, &NeWS_stroke
};

extern Jot_device_ops	JotPrint_Ops;

void
JotView_SetDevice(JotView *v, int type)
{
    if (type == Jot_Printer)
	v->device = &JotPrint_Ops;
    else if (type == Jot_NeWS)
	v->device = &NeWS_Ops;
    else {
	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"jot: unknown device %d\n"), type);
	return;
    }
    v->type = type;
}

void
JotView_UseDevice(JotView *v)
{
    if (v->type == Jot_NeWS)
	cps_usecanvas(JotView_Canvas(v));
}

void
JotView_UnuseDevice(JotView *v)
{
    if (v->type == Jot_NeWS)
	cps_unusecanvas();
}
