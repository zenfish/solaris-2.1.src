#ident "@(#)tnt.c 1.29 92/10/06"
/*
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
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
 *
 * Josh Siegel (siegel@sun.com)
 * Bill Spitzak (spitzak@gree.eng.sun.com)
 */

/*

Although called "tnt.c", this file is supposed to encasulate the
drawing methods so the actual terminal emulation is toolkit-independent.
Because the ability to handle various widths of characters, and
the expense and methods to figure out the widths of characters, is
very renderer-specific, the code has been written so no other part
needs to know *anything* about the widths of characters.

The only assumption that outside code can make is that the position
and appearance of a character in a line is not affected by the
characters *after* it in the line, or by characters in any other
line.  A character may very well be affected by characters before
it in the line: in a proportionally spaced font (or just a non-integer
fixed pitch font on X) it's position can change, it may also become part
of or positioned by a composite character sequence, and this code
could use this to implement imbedded "magic cookie" attribute
changes.

The only legal update operation is to redraw from a given character
through the end of the line.  This is done with the following steps,
some of which may be optimized out if the calling code knows they
are not needed.

1: screen_moveto() - place the current point at left of character.
Not necessary if the you know current point is correct already.

2: screen_cleol() - Erase all the marks from the current point to the
right edge of the screen.  Not necessary if you know the rest of the
line is blank.

3: screen_show() - Draw the text, leaving the current point at the end.

The cursor is tricky.  Because it is probably implemented by an xor,
it is very important to not draw it more than once, and to keep careful
track of it getting erased.  Unfortunatly, only the calling code can
do the second job efficiently.  Use these calls:

cursor_off() - If not already off, erase the cursor.  It stays off
until cursor_on() is called.  Do this before any drawings that will
intersect the cursor.

cursor_qoff() - Turn the cursor off but don't erase it.  Call this before
a drawing that you know will completely erase the cursor.

cursor_on() - If the cursor is off, turn it on.

cursor_set() - Move the cursor to the current point and, if off, turn
it on.

*/

#include "tnt_cps.h"
#include "jet.h"
#include <wire/wire.h>

/*
static double font_width = 7.0;
static double font_height = 13;
static double font_descent = 3.0;
static double font_real_width = 7.0;
*/
static double font_width;
static double font_height;
static double font_descent;
static double font_real_width;

/* missing wire service function: */

static int my_wire_ReadBool(void) {
    int i;
    pscanf(PostScriptInput, (const unsigned char *)"b", &i);
    return(i);
    }

static attribute_type bold_mask,italic_mask,inverse_mask;

/* callback from server when the font changes: */
void text_size_handler() {
    font_width = wire_ReadFloat();
    font_height = wire_ReadFloat();
    font_descent = wire_ReadFloat();
    if (my_wire_ReadBool()) bold_mask = 1; else bold_mask = 0;
    if (my_wire_ReadBool()) italic_mask = ~((1<<6)|1); else italic_mask = 0;
    inverse_mask = ~(bold_mask|italic_mask);
    font_real_width = wire_ReadFloat();
    }

#define line_height(ylen)    (font_height * (ylen))
#define y_text_pos(yval)     (line_height(yval) + font_descent + 2.0)
#define y_cell_pos(yval)     (line_height(yval) + 2.0)
#define x_text_pos(xval)     (font_width*(xval) + 2.0)

static char cursoroff = TRUE; /* local copy of server value */

void cursor_off(void) {
    if (!cursoroff) {
#ifdef TRACE
	puts("cursor_off");
#endif
	ps_cursor_off(); cursoroff=TRUE;
	}
    }

void cursor_qoff(void) {
    if (!cursoroff) {
#ifdef TRACE
	puts("cursor_qoff");
#endif
	ps_cursor_qoff();
	cursoroff=TRUE;
	}
    }

void cursor_on(void) {
    if (cursoroff) {
#ifdef TRACE
	puts("cursor_on");
#endif
	ps_cursor_on();
	cursoroff=FALSE;
	}
    }

void cursor_set(void) {
#ifdef TRACE
    puts("cursor_set");
#endif
    cursoroff = FALSE;
    ps_cursor_set();
    }

/* Return true if the given point in the line should be aligned.
   You can make quite arbitrary rules here except they can only depend
   on the characters before the point.  The code also asummes that
   if column n is aligned and column n contains a space, then column
   n+1 is aligned.  This is never called with column zero.
*/
static int aligned(int x, const SCREENLINE *l) {
    char_type *p = l->line+x;
    return(*(p-1)==' ' && (x<2 || *(p-2)==' ') && (x<3 || *(p-3)==' '));
    }

float tnt_y;	/* stashed value, faster than currentpoint */

void screen_moveto(int xi, int y, const SCREENLINE *l) {
    int x;
#ifdef TRACE
    printf("moveto %d %d\n",xi,y);
#endif
    if (xi <= 0) {screen_movetosol(y); return;}

    for (x=xi; x>0; x--) if (aligned(x,l)) break;

    ps_moveinit(x_text_pos(x));
    if (!l->ats) {
	if (xi > x) ps_moveincr(l->line+x,xi-x);
	}
    else {
	while (x < xi) {
	    attribute_type cur = l->ats[x] & (bold_mask|italic_mask);
	    int x1;
	    for (x1 = x; x1 < xi && (l->ats[x1]&(bold_mask|italic_mask))==cur; x1++);
	    if (cur & bold_mask) {
		if (cur & italic_mask) ps_bolditalicfont();
		else ps_boldfont();
		}
	    else if (cur & italic_mask) ps_italicfont();
	    ps_moveincr(l->line+x,x1-x);
	    if (cur & (bold_mask|italic_mask)) ps_normalfont();
	    x = x1;
	    }
	}
    ps_movefini(tnt_y = y_text_pos(y));
    }

/* position to the start of a line very quickly: */

void screen_movetosol(int y) {
#ifdef TRACE
    printf("movetosol %d\n",y);
#endif
    ps_movetosol(tnt_y = y_text_pos(y));
    }

void screen_cleol(void) {
#ifdef TRACE
    puts("cleol");
#endif
    ps_cleol();
    }

void screen_show(int x, const SCREENLINE *l) {
#ifdef TRACE
    int x1;
    printf("show \"");
    for(x1=x;x1<l->len;x1++) putchar(l->line[x1]);
    puts("\"");
#endif
    while (x<l->len) {
	int e,aflag;
	for (e = x+1; ; e++) if ((aflag=aligned(e,l)) || e >= l->len) break;
	if (!l->ats) {
	    if (e>x) ps_cshow(l->line+x,e-x);
	    x = e;
	    if (aflag) {
		while (x<l->len && l->line[x]==' ') x++;
		ps_movetof(x_text_pos(x),tnt_y);
		}
	    }
	else {
	    attribute_type cur;
	    while (x < e) {
		int x1;
		cur = l->ats[x];
		for (x1 = x; x1 < e && l->ats[x1]==cur; x1++);

		if (cur & bold_mask) {
		    if (cur & italic_mask) ps_bolditalicfont();
		    else ps_boldfont();
		    }
		else if (cur & italic_mask) ps_italicfont();
		if (cur & inverse_mask)
		    ps_inv_show(l->line+x, x1-x);
		else
		    ps_cshow(l->line+x, x1-x);
		if (cur & (bold_mask|italic_mask)) ps_normalfont();
		x = x1;
		}
	    if (aflag) {
		cur = l->ats[x-1];
		while (x<l->len && l->line[x]==' ' && l->ats[x]==cur) x++;
		if (cur & inverse_mask) ps_invto(x_text_pos(x),tnt_y);
		else ps_movetof(x_text_pos(x),tnt_y);
		}
	    }
	}
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }

/* highlight region.  It is up to the calling code to make sure
   no drawings intersect the highlight region.  About the only way
   to do this is to turn it off.  This is probably unacceptable if
   we want the region to be preserved when text inside it is
   changed, but is ok for the current code which cancels the
   region if it is changed.

   The server manages two marks for the highlighted region, called
   arbitrarily "pin" and "end".  You change them by setting them
   to the current point (thus they must align with text, even if
   proportional spacing is on).

   If you update the screen by scrolling it and you know the highlight
   is entirely within the scrolling region, you can inform the server
   of this by calling highlight_scroll.  It updates the marks to
   match the portion clipped by the scroll, but does not draw anything.
*/

static char highlighton; /* cached value to reduce communications */

void highlight_on(void) {
    if (!highlighton) {
#ifdef TRACE
	puts("highlight_on");
#endif
	ps_highlight_on();
	highlighton = TRUE;
	}
    }

void highlight_off(void) {
    if (highlighton) {
#ifdef TRACE
	puts("highlight_off");
#endif
	ps_highlight_off();
	highlighton = FALSE;
	}
    }

void highlight_redraw(void) { /* damage update */
    if (highlighton) {
#ifdef TRACE
	puts("highlight_redraw");
#endif
	ps_highlight_on();
	}
    }

void highlight_pin_set(void) {
#ifdef TRACE
    puts("highlight_pin_set");
#endif
    ps_highlight_pin_set();
    }

void highlight_end_set(void) {
#ifdef TRACE
    puts("highlight_end_set");
#endif
    ps_highlight_end_set();
    }

void highlight_scroll(int y_1, int y_2, int n) {
#ifdef TRACE
    printf("highlight_scroll %d %d %d\n",y_1,y_2,n);
#endif
    ps_highlight_scroll(y_cell_pos(y_1-1),y_cell_pos(y_2),line_height(n));
    }

/* erase all the lines in region, destroys current point:
   When we erase near the top or bottom of the screen, we erase the
   border too.  This gets rid of "droppings" from fonts that extend
   outside their TextHeight. */

void screen_erase(int y1,int y2) {
    double y,top;
    if (y1 <= 0 && y2 >= y_size-1) screen_clear();
    else {
#ifdef TRACE
	printf("erase %d %d\n",y1,y2);
#endif
	y = y1<=0 ? 0.0 : y_cell_pos(y1);
	top = y2 >= y_size-1 ? y_cell_pos(y_size+1) : y_cell_pos(y2+1);
	ps_erase(y,top-y);
#ifdef DEBUG
	ps_flush_PostScript();
#endif
	}
    }

/* erase everything: */

void screen_clear(void) {
#ifdef TRACE
    puts("screen_clear");
#endif
    ps_clear_screen();
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }

/* reinitialize (force it to a known state), destroys current point: */

void screen_reset(void) {
#ifdef TRACE
    puts("screen_reset");
#endif
    ps_reset_canvas();
    }

/*  Scroll a set of lines, erasing the new lines.  Destroys current point:
 *  y1 = start-line
 *  y2 = end line
 *  n  = how far should we scroll it?
 */
void screen_scroll(int y_1,int y_2,int n) {
#ifdef TRACE
    printf("scroll %d %d %d\n",y_1,y_2,n);
#endif
    if ((y_2 - y_1 < n) || (y_2 - y_1 < -n))
	screen_erase(y_1,y_2);
    else {
	if (n>0) {
	    ps_copy(y_cell_pos(y_1),line_height(y_2-y_1+1-n),line_height(n));
	    screen_erase(y_1,y_1+n-1);
	    }
	else {
	    ps_copy(y_cell_pos(y_1-n),line_height(y_2-y_1+1+n),line_height(n));
	    screen_erase(y_2+n+1,y_2);
	    }
	}
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }

/* oooh!  aaah!  wowwww!  Same but smooooth... */
void screen_smooth_scroll(int y_1,int y_2,int n) {
    double y1,y2,y3;
    int cnt;
#ifdef TRACE
    printf("scroll %d %d %d\n",y_1,y_2,n);
#endif
    y3 = line_height(n);
    if (n>0) {
	if (n > y_2-y_1) n = y_2-y_1;
	y1 = y_cell_pos(y_1);
	y2 = line_height(y_2 - y_1 + 1) - 1.0;
	for (cnt = 0; cnt < y3; cnt++) {
	    ps_copy(y1+cnt,y2-cnt,1.0);
	    ps_erase(y1+cnt, 1.0);
	    }
	screen_erase(y_1,y_1+n-1); /* gets rid of droppings */
	}
    else {
	if (n < y_1-y_2) n = y_1-y_2;
	y1 = y_cell_pos(y_1 - n);
	y2 = line_height(y_2 - y_1);
	for (cnt = 0; cnt > y3; cnt--) {
	    ps_copy(y1+cnt,y2, -1.0);
	    ps_erase(y1+cnt+y2, 1.0);
	    }
	screen_erase(y_2+n+1,y_2);
	}
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }

/* simulate ^G: */

void screen_bell(void) {ps_bell();}

/* change the shape of the screen: (do not call this initially!) */

void screen_set_size(int x,int y) {
#ifdef TRACE
    printf("set_size %d %d\n",x,y);
#endif
    ps_set_size(x*font_real_width+3.0,y*font_height+3.0);
    }

/* scrollbar controls: */

static int cache_value,cache_pagesize,cache_datasize;

void scroll_set(int value, int pagesize, int datasize) {
    if (datasize != cache_datasize || pagesize != cache_pagesize) {
	cache_value = value;
	cache_pagesize = pagesize;
	cache_datasize = datasize;
	ps_setparameters(datasize-pagesize-value,pagesize,datasize);
	}
    else if (value != cache_value) {
	cache_value = value;
	ps_setvalue(datasize-pagesize-value);
	}
    }

void update_handler() { /* scrollbar callback */
    int f;
    extern void scroll_to(int);
    f = wire_ReadInt();
    cache_value = f;
    scroll_to(f);
    }

int to_char_x(double x, const SCREENLINE *l) {
    double alignedpos,x1;
    int alignedat,t,r;
    alignedpos = 2.0; alignedat = 0; r = 32767;
    if (l) {	/* for compatability, null screenlines accepted */
	for (t=0; t < l->len; t++) if (aligned(t,l)) {
	    x1 = x_text_pos(t);
	    if (x1 > x) {r = t; break;}
	    alignedpos = x1; alignedat = t;
	}
    }
    t = alignedat + (x-alignedpos)/font_real_width;
    if (t > r) t = r;
    return(t);
    }

int to_char_y(double y) {return((y - 2.0) / font_height);}
