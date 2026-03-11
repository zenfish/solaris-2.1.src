#ident "@(#)select.c 1.23 92/10/06"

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
 */

#include "jet.h"
#include "select_cps.h"
#include <wire/wire.h>
#include <ctype.h>

extern int total_lines;	/* number of lines of data */
extern int scrolled;	/* where display is scrolled up to */
int selection;	/* current display: 0=none, 1=primary, 2=secondary */
int start_x, start_y, end_x, end_y;	/* the selection */
int pin_x, pin_y;	/* one of the above ends */

/* utility to return a pointer to the start of any line, even if
   it is outside the screen array, y is bottom-relative: */
static SCREENLINE *line(int y) {
    SCREENLINE *foo; int y1;
    if (y < y_size) return(screen[y]);
    for (y1=y_size,foo=screen[y_size-1]->next; y1<y; y1++)
	foo = foo->next;
    return(foo);
    }

/* utility to return a pointer to the start of any line, even if
   it is outside the screen array, y is screen relative: */
SCREENLINE *screenline(int y) {return(line(y+scrolled));}

/* incremental update of the selection state: */

static void start_update() {
    int x,y;
    SCREENLINE *l;
    extern int fast;
    fast = FALSE;
    x = start_x; y = start_y;
    if (y < scrolled) {y = scrolled-1; x = 0;}
    else if (y >= y_size+scrolled) {y = y_size+scrolled-1; x = 0;}
    if (x) {
	SCREENLINE *l = line(y);
	screen_moveto(x,y-scrolled,l);
	}
    else screen_movetosol(y-scrolled);
    highlight_pin_set();
    }

static void end_update() {
    int x,y;
    SCREENLINE *l;
    extern int fast;
    fast = FALSE;
    x = end_x; y = end_y;
    if (y < scrolled) {y = scrolled-1; x = 0;}
    else if (y >= y_size+scrolled) {y = y_size+scrolled-1; x = 0;}
    if (x) {
	SCREENLINE *l = line(y);
	screen_moveto(x,y-scrolled,l);
	}
    else screen_movetosol(y-scrolled);
    highlight_end_set();
    }

#define BELOW(x1,y1,x2,y2) (((y1) < (y2))||(((y1) == (y2)) && ((x1) > (x2))))

static void update(int x1,int y1,int x2,int y2) {
    /* if the new region does not intersect the old one, don't try
       to incrementally update: */
    if (BELOW(x1,y1,end_x,end_y) || BELOW(start_x,start_y,x2,y2))
	highlight_off();
    if (y1 != start_y || x1 != start_x) {
	start_x = x1; start_y = y1;
	start_update();
	}
    if (y2 != end_y || x2 != end_x) {
	end_x = x2; end_y = y2;
	end_update();
	}
    highlight_on();
    }

static int cur_level = 1;	/* number of clicks */

/* Word syntax has been designed to select Unix file names, some
   other system file names, various forms of mail addresses, and
   C++ labels, constants, and function names, as one word, without
   breaking too badly the selection of English words.
*/

static char syntax_table[256];

#define WORD 1		/* characters that are always part of word */
#define PUNCT 2		/* non-word, non-whitespace */
#define LEADPUNCT 3	/* cannot be at end of word */
#define TAILPUNCT 4	/* cannot be at start of word */
#define IMBEDPUNCT 5	/* can be in middle but not ends of word */
#define OTHER 0		/* all other characters */

void init_word_syntax() {
    int i; char *p;
    for (i=0; i<256; i++)
	syntax_table[i] = isalnum(i) ? WORD : (ispunct(i)?PUNCT:OTHER);
    for (p = "#/\\_~"; *p; p++) syntax_table[*p] = WORD;
    for (p = ".$-"; *p; p++) syntax_table[*p] = LEADPUNCT;
    for (p = "~"; *p; p++) syntax_table[*p] = TAILPUNCT;
    for (p = "!%&':@"; *p; p++) syntax_table[*p] = IMBEDPUNCT;
    }

/* return true if point is not at the end of a word: */
static int inword(SCREENLINE *l, int x) {
    int t1,t2;
    if (!x || x >= l->len) return(FALSE);
    t1 = syntax_table[l->line[x-1]];
    t2 = syntax_table[l->line[x]];
    if (t1 == t2 || t1>PUNCT && t2>PUNCT) return(TRUE);
    else if (t1 == LEADPUNCT && t2 == WORD) return(TRUE);
    else if (t1 == WORD && t2 == TAILPUNCT) return(TRUE);
    else if (t1 > PUNCT && t2 == WORD) {
	x--;
	while (--x>0) {
	    t1 = syntax_table[l->line[x]];
	    if (t1 == WORD) return(TRUE);
	    if (t1 <= PUNCT) break;
	    }
	}
    else if (t2 > PUNCT && t1 == WORD) {
	while (++x < l->len) {
	    t2 = syntax_table[l->line[x]];
	    if (t2 == WORD) return(TRUE);
	    if (t2 <= PUNCT) break;
	    }
	}
    return(FALSE);
    }

static void level_up(int *cx, int *cy) {
    SCREENLINE *l;

    switch (cur_level) {
    case 1:			/* Character */
	break;
    case 2:			/* Word */
    case 3:		/* Line, hacked to allow picking of shell commands */
	l = line(*cy);
	while (inword(l,*cx)) (*cx)--;
	break;
#if 0	/* what line should do: */
    case 3:
	while (*cy < total_lines-1 && line((*cy)+1)->wrapped) (*cy)++;
	*cx = 0;
	break;
#endif
    case 4:			/* Page */
	*cx = 0;
	*cy = total_lines-1;
	break;
	}
    }

static void level_down(int *cx, int *cy) {
    SCREENLINE *l;
    if (*cy < 0) return; /* "illegal" position after absent newline */
    switch (cur_level) {
    case 1:			/* Character */
	break;
    case 2:			/* Word */
	l = line(*cy);
	if (*cx >= l->len) break;
	do (*cx)++; while (inword(l,*cx));
	break;
    case 3:			/* Line */
	if (!*cx) break;
	while (*cy > 0 && line(*cy)->wrapped) (*cy)--;
	*cx = line(*cy)->len;
	break;
    case 4:			/* Page */
	*cy = -1;
	*cx = 0;
	break;
	}
    }

void selection_motion_handler() {
    int x1,y1, x2, y2, l, hack;
    float fx,fy;
    SCREENLINE *foo;
    hack = FALSE;

    fx = wire_ReadFloat();
    fy = wire_ReadFloat();

    y1 = to_char_y(fy)+scrolled;
    if (y1 < 0) y1 = 0; else if (y1 >= total_lines) y1 = total_lines-1;
    foo = line(y1);
    x1 = to_char_x(fx,foo);
    if (x1 > foo->len) {y1--; x1 = 0;}

    switch (wire_ReadInt()) {
    case 0: x2 = pin_x = x1; y2 = pin_y = y1; break;
    case 2:
	l = (start_y+end_y)/2;
	if (y1 > l || y1==l && x1<(start_x+end_x)/2) {x2 = end_x; y2 = end_y;}
	else {x2 = start_x; y2 = start_y;}
	if (cur_level==2) hack = TRUE;
	pin_x = x2; pin_y = y2;
	break;
    default: x2 = pin_x; y2 = pin_y; break;
	}

    if (BELOW(x1,y1,x2,y2)) {
	int t;
	t = x1; x1 = x2; x2 = t;
	t = y1; y1 = y2; y2 = t;
	hack = FALSE;
	}

    cur_level = wire_ReadInt();
    if (cur_level > 4) cur_level = 4;

    level_up(&x1, &y1);
    if (!hack || cur_level != 2) level_down(&x2, &y2);

    selection = 1;
    update(x1,y1,x2,y2);
    }

static int extracted_length;
static char *extracted_text;

void selection_stop_handler() {
    char *p;
    int n,x,y;
    SCREENLINE *l;

    for (n=0,y=start_y,l=line(y); y>end_y; y--) {
	n += l->len;
	if (!l->wrapped) n++;
	l = l->prev;
	}
    n += end_x-start_x;
    extracted_length = n;
    ps_length_resume(extracted_length);

    if (extracted_text) free(extracted_text);
    p = extracted_text = malloc(extracted_length);

    x = start_x;
    y = start_y;

    l = line(y);
    while (y > end_y) {
	memmove(p, l->line+x,  l->len-x);
	p += l->len - x;
	if (!l->wrapped) *p++ = '\n';
	y--;
	l = l->prev;
	x = 0;
	}
    if (end_x>x) memmove(p, l->line+x,  end_x - x);
    p += end_x - x;
    }

#define INCREMENT_SIZE 32767 /* should be 65535, but bug in libcps */

void query_text_handler() {
    int packet = wire_ReadInt();
    int off = packet*INCREMENT_SIZE;
    if (off+INCREMENT_SIZE >= extracted_length)
	ps_string_resume(extracted_text+off,extracted_length-off,TRUE);
    else ps_string_resume(extracted_text+off,INCREMENT_SIZE,FALSE);
    }

/* used for multi-head magic, called after window is recreated: */

void init_selection() {
    if (!selection) return;
    ps_create_selection();
    start_update();
    end_update();
    selection_stop_handler();
    }

#ifdef nodef

void find_handler(int tag, caddr_t data) {
    int x,y;
    char *buff;
    SCREENLINE *foo,*foo1;

    ps_bell_c();
    return;
    if (selection == 0) {
	ps_bell_c();
	return;
	}

    buff = extract_selection();

    foo = foo1 = line(end_y);

    foo = foo->prev;
    if (foo == NULL)
	foo = tail;

    while (foo != foo1) {
	if (strstr(foo->line, buff)!= NULL) {
	    SCREENLINE *foo2;
	    int cnt;

	    invert_off();

	    make_visable(foo);
	    }
	foo = foo->prev;
	if (foo == NULL)
	    foo = tail;
	}

    ps_bell_c();
    free(buff);
    }
#endif

#ifdef nodef
void make_visable(SCREENLINE *line) {
    foo2 = screen[0];
    cnt = 0;
    while (foo2 != foo) {
	foo2 = foo2->next;
	cnt++;
	}
    printf("%s - %d\n", buff, cnt);
    }
#endif

/* called after a scroll of the screen display: */
void selection_fix() {
    if (selection && start_y >= scrolled && end_y < scrolled+y_size) {
	start_update(); end_update();
	}
    }

/* call this if it is impossible to preserve the selection during
   an update: */

void cancel_selection() {
    if (selection) {
	highlight_off();
	selection = 0;
	ps_cancel_selection();
	}
    }

/* deselect from UI (i.e a selection made in another app) */

void deselect_handler() {
    highlight_off();
    selection = 0;
    }
