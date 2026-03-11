#ident "@(#)parse.c 1.36 92/10/06"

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
 *   Josh Siegel (siegel@sun.com)
 */

#include "jet.h"
#include "actions.h"

#include <sys/ioctl.h>
#include <sys/filio.h>
#include <wire/wire.h>
#include "parse_cps.h"

#ifdef DEBUG
static void super_check();
#endif

extern char states[][256];
extern char actions[][256];

struct term_flags {
    char deccolm, insert, decscnm, decom, decawm, decarm, lnm;
    };

/*
 *  deccolm - TRUE = 132 col mode
 *  insert  - FALSE = insert mode
 *  decscnm - FALSE = white on black
 *  decom   - FALSE = origin is upper left
 *  decawm  - TRUE = auto-wrap mode
 *  decarm  - TRUE = auto-repeat mode
 *  lnm	    - FALSE = only vert movement when I get a LF
 */

static struct term_flags flags =
    {FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, FALSE};

int current_lnm(void) {return(flags.lnm);}

static int	bottom_margin, top_margin;
static int	x_loc, y_loc;	 /* Cursor location */
int		x_size, y_size;	   /* Size of screen */
int		scrolling_method = 3;
static int	state = 0;    /* Parser state */

char term_id[128] = {"NeWS ANSI Terminal"};

static SCREENLINE *cur;
static unsigned char attributes;

int	scrolled;	/* where select.c has scrolled us to */
extern int selection;	/* non zero if a selection is displayed */
extern int start_x, start_y, end_x, end_y;	/* the selection */
extern SCREENLINE *screenline(int); /* lookup lines outside screen[] array */
SCREENLINE     *tail;
SCREENLINE    **screen;
static char    *tabs;
static int	tabs_size;
int		total_lines;	/* number of lines on screen and scrollback */
int		saved_lines = 256; /* goal value for total_lines */

/*
 * Notice that "next" and "prev" are not set here since they are more
 * specific to the actual place allocate_node() is used.
 */

static SCREENLINE *allocate_node() {
    register SCREENLINE *foo;

    foo = 0;
    while (total_lines > saved_lines) {
	if (total_lines <= scrolled+y_size) break;
	if (selection && total_lines <= start_y) {
	    if (end_y >= scrolled+y_size) cancel_selection();
	    else break;
	    }
	if (foo) {
	    free(foo->line);
	    free(foo);
	    }
	foo = tail;
	tail = tail->prev;
	if (foo->ats) free(foo->ats);
	tail->next = 0;
	total_lines--;
	}
    if (foo) {
	if (foo->rsize < x_size) {
	    free(foo->line);
	    foo->line = malloc(x_size * sizeof(char_type));
	    foo->rsize = x_size;
	    }
	}
    else {
	foo = malloc(sizeof (SCREENLINE));
	foo->line = malloc(x_size * sizeof (char_type));
	foo->rsize = x_size;
	}

    total_lines++;
    foo->len = 0;
    foo->trimmed = FALSE;
    foo->wrapped = FALSE;
    foo->dirty = FALSE;

    foo->ats = 0;

    memset (foo->line, ' ', foo->rsize * sizeof (char_type));
    return (foo);
    }

/*
 * Allocate new lines between two points on the screen.
 *
 * The argument is a pointer to the place above the top (when the top is
 * the top of the screen, you can't figure it out yourself).
 */
static void allocate_between(int b, int t, SCREENLINE *next) {
    int		    j;
    SCREENLINE	   *prev;

    if (b == 0)
	prev = 0;
    else
	prev = screen[b - 1];

    for (j = b; j <= t; j++)
	screen[j] = allocate_node();

    for (j = b + 1; j <= t - 1; j++) {
	screen[j]->prev = screen[j - 1];
	screen[j]->next = screen[j + 1];
	}

    screen[b]->prev = prev;
    screen[t]->next = next;

    if (b != t) {
	screen[b]->next = screen[b + 1];
	screen[t]->prev = screen[t - 1];
	}
    if (prev)
	prev->next = screen[b];
    if (next)
	next->prev = screen[t];
    }

void init_term(int cols, int rows) {
    int j;

    x_loc = 0;
    y_loc = rows - 1;

    x_size = cols;
    y_size = rows;

    bottom_margin = 0;
    top_margin = y_size - 1;

    tabs = malloc(x_size + 1);
    bzero(tabs, x_size);

    for (j = 0; j < x_size; j += 8)
	tabs[j] = '\t';

    tabs_size = x_size;

    screen = malloc(sizeof(SCREENLINE *) * y_size);

    allocate_between(0, y_size - 1, 0);
    cur = tail = screen[y_size - 1];
#ifdef DEBUG
    super_check();
#endif
    }

#ifdef DEBUG
/*
 * Screen data structure fsck
 *
 * This is useful to spread about when you arn't quite sure that the state of
 * the screen is still correct.  Its used primarily during bug hunts.
 */
static void super_check() {
    int		    i, cnt;
    SCREENLINE	   *foo;

    assert(screen[0]->prev == 0);
    assert(screen[0]->next == screen[1]);
    assert(screen[y_size - 1]->prev == screen[y_size - 2]);
    assert(bottom_margin >= 0);
    assert(top_margin > bottom_margin);
    assert(top_margin < y_size);

    assert(tail->next == 0);

    if (total_lines > y_size)
	assert(screen[y_size - 1]->next != 0);

    foo = screen[0]->next;
    cnt = 2;

    for (i = 1; i < y_size - 1; i++) {
	assert(foo == screen[i]);
	assert(screen[i]->next == screen[i + 1]);
	assert(screen[i]->prev == screen[i - 1]);
	assert(screen[i]->trimmed == FALSE);
	foo = foo->next;
	cnt++;
	}

    while (foo->next) {
	assert(foo->next->prev == foo);
	foo = foo->next;
	cnt++;
	}
    assert(foo == tail);
    assert(tail->next == 0);
    assert(cnt == total_lines);

    assert (y_loc < y_size);
    }
#endif

/* Try to shrink lines to make the memory usage less: */

static void cleaner() {
    SCREENLINE	   *foo;
    foo = screen[y_size - 1]->next;
    while (foo && !foo->trimmed) {
	foo->trimmed = TRUE;
	foo->line = realloc(foo->line, foo->len * sizeof (char_type));
	if (foo->ats)
	    foo->ats = realloc(foo->ats, foo->len * sizeof (attribute_type));
	foo->rsize = foo->len;
	foo = foo->next;
	}
    }


/*
 * This cuts the requested range out of the screen and rewires it into the
 * saved scrolling buffer off the top of the screen.  It is used most often
 * when a scrolling region is in effect.
 */

static void preserve_range(int b, int t) {
    if (t == y_size - 1) {
	/*
	 * Do what it takes to preverse the lines scrolling off the
	 * absolute top
	 */
	return;
	}
    else {
	/* Cut out scrolled range */
	if (b > 0)
	    screen[b - 1]->next = screen[t]->next;

	screen[t + 1]->prev = screen[b]->prev;

	/* Wire scrolling range into new spot */

	if (screen[y_size - 1]->next)
	    screen[y_size - 1]->next->prev = screen[t];

	screen[t]->next = screen[y_size - 1]->next;
	screen[b]->prev = screen[y_size - 1];
	screen[y_size - 1]->next = screen[b];
	}
    }

/*
 * All this does is free all the allocated data... it does NOT rewire any
 * pointers.
 */

static void free_range(int b, int t) {
    for (; b <= t; b++) {
	free(screen[b]->line);
	free(screen[b]);
	total_lines--;
	}
    }

/* New, simplified, probably less optimized, screen update.
   The screen update may be either "fast" or "slow".

   "slow" means that the display must be scrolled by scroll_cnt,
   and all the lines marked "dirty" must be completely redrawn.

   "fast" means there is no scrolling, only the current line is
   "dirty", the NeWS currentpoint is unchanged from the last
   time it was set, the currentpoint is on the current line, and
   all the changes to that line are after that point.  I.e "fast"
   is typically only true when letters are being appended to the
   current line.  You must be very careful to turn fast off if
   any of these prerequisites become untrue.  It is also useful
   to turn it off when you position someplace you don't think
   you will actually update from.

*/

       int fast;
static int cureol;	/* length of line currently displayed if fast */
static int cur_x,cur_y;	/* currentpoint if fast */
/* if slow, the total cached scrolling is stored here: */
static int	scroll_cnt;
static int	scroll_top;
static int	scroll_bottom;

/* Internal procedure: update the screen to the current state except
   for the cursor.  Set cur_x and cur_y to where currentpoint was left
   on the screen (*not* to where the cursor should be!)
*/

static void do_show() {
    if (fast) {
	assert(cur_y == y_loc);
	assert(cur == screen[y_loc]);
	if (cur->dirty) {
	    if (selection && start_y >= cur_y &&
		(end_y < cur_y || end_y==cur_y && end_x>cur_x))
		cancel_selection();
	    if (cur_x < cureol) {cursor_qoff(); screen_cleol();}
	    cureol = cur->len;
	    if (cur_x < cureol) {
		cursor_off();
		if (x_loc == cur_x) ps_gsave();
		screen_show(cur_x,cur);
		if (x_loc == cur_x) ps_grestore(); else cur_x = cureol;
		}
	    cur->dirty = FALSE;
	    }
	}
    else {
	int i, j, all_clear;
	all_clear = FALSE;
	if (scroll_cnt && scroll_top >= scrolled) {
	    int b = scroll_bottom;
	    cursor_off();
	    if (b < scrolled) {
		if (scroll_cnt > 0) {
		    int i = scrolled+scroll_cnt;
		    if (i>scroll_top) i = scroll_top;
		    for (; i >= b+scroll_cnt; i--) screen[i]->dirty = TRUE;
		    }
		b = scrolled-1;
		}
	    if (abs(scroll_cnt) > scroll_top-b) {
		screen_erase(b-scrolled,scroll_top-scrolled);
		all_clear = TRUE;
		}
	    else if (scrolling_method)
		screen_scroll(b-scrolled,scroll_top-scrolled,scroll_cnt);
	    else screen_smooth_scroll(b-scrolled,scroll_top-scrolled,scroll_cnt);
	    if (selection && scroll_top >= y_size-1 && scroll_cnt>0) {
		highlight_scroll(scroll_bottom,scroll_top,scroll_cnt);
		selection_fix();
		}
	    scroll_cnt = 0;	
	    }
	if (!all_clear) {
	    j = -1;
	    for (i = scrolled; i < y_size; i++) {
		if (screen[i]->dirty) {
		    if (j == -1) {j = i; cursor_off();}
		    if (selection && start_y >= i &&
			(end_y < i || end_y == i && end_x))
			cancel_selection();
		    }
		else if (j != -1) {
		    screen_erase(j-scrolled, i-1-scrolled);
		    j = -1;
		    }
		}
	    if (j != -1) screen_erase(j-scrolled, i-1-scrolled);
	    }
	cur_y = -1; /* we don't know where the currentpoint is */
	for (i = y_size-1; i >= scrolled; i--) if (screen[i]->dirty) {
	    if (screen[i]->len) {
		screen_movetosol(i-scrolled);
		screen_show(0,screen[i]);
		cur_x = screen[i]->len; cur_y = i;
		}
	    screen[i]->dirty = FALSE;
	    }
	}
    }

/* Call this when you move the cursor.  This ensures that the state
   of compression and the screen display is correct.  It also does
   some really useful clipping of the cursor position.  For speed,
   you do not have to call this if the row does not change and the
   new position is >= the previous one.
*/

static void moveto(int x,int y) {
    if (x < 0) x = 0;
    if (x >= x_size) x = x_size-1;
    if (y < 0) y = 0;
    if (y >= y_size) y = y_size-1;
    if (fast && (y != cur_y || x < cur_x)) {
	do_show();
	fast = FALSE;
	}
    x_loc = x; y_loc = y;
    cur = screen[y];
    assert(!cur->trimmed);
    }

/* move the cursor horizontally only: (optimization of above code) */
static void movetocol(int x) {
    if (x < 0) x = 0;
    if (x >= x_size) x = x_size-1;
    x_loc = x;
    if (fast && x < cur_x) {
	assert(cur_y == y_loc);
	do_show();
	fast = FALSE;
	}
    assert(!cur->trimmed);
    }

/* move the cursor to the first column: (optimization of above code) */
static void do_cr() {
    if (!x_loc) return;
    x_loc = 0;
    if (fast && cur_x) {
	assert(cur_y == y_loc);
	do_show();
	fast = FALSE;
	}
    assert(!cur->trimmed);
    }

/* Call this to fully update the text on the display.  This
   is the only way to turn on "fast": */

static void force(void) {
    do_show();
    if (y_loc < scrolled) return;
    if (x_loc != cur_x || y_loc != cur_y) {
	screen_moveto(x_loc,y_loc-scrolled,cur);
	cur_x = x_loc; cur_y = y_loc;
	}
    fast = TRUE;
    cureol = cur->len;
    }

/* Call this to make all aspects of the display be up to date: */
void flush(void) {
    force();
    if (y_loc >= scrolled) cursor_set(); else cursor_off();
    scroll_set(scrolled, y_size, total_lines);
    ps_flush_PostScript();
    }

/* If code outside the interpreter has to draw stuff (and thus lose
   the cursor and current position) then call this to make the
   screen correct.  Use this if you get a "nocurrentpoint" error.
*/
static void force_currentpoint(void) {
    if (y_loc < scrolled) {cursor_off(); fast = FALSE; return;}
    screen_moveto(x_loc,y_loc-scrolled,cur);
    cur_x = x_loc; cur_y = y_loc;
    cursor_set();
    fast = TRUE;
    cureol = cur->len;
    }

/* When we scroll, we update the line arrays immediately, but we
   cache the amount scrolled so a minimal update can be done to the
   screen by do_show().

   If we are scrolling up and the region starts at the top of the
   screen, the lines on top get saved.  This does not require any
   rearrangement of lines.  The older versions of jet would save
   lines even if the region did not start at the top of the screen
   but this is just too hard to handle now that I allow update
   of a partially-scrolled-back screen.

   If super-jump is not set, the caching is purposely broken to
   update more often.
*/

/* kill selection if it will interfere with modifications to the given
   line or any line after that: */
static void cancel_selection_after(int y) {
    if (selection && (end_y < y || end_y==y&&end_x)) cancel_selection();
    }

static void scroll(int bottom, int top, int cnt) {
    int		    t, b;
    int		    diff;
    SCREENLINE	   *next;
#ifdef DEBUG
    super_check();
#endif
    if (top >= scrolled && (fast || scroll_cnt &&
	(scroll_top != top || scroll_bottom != bottom ||
	 (scroll_cnt<0)!=(cnt<0)))) {
	do_show(); fast = FALSE;
	}
    diff = top - bottom + 1;
    if (cnt > 0) {
	if (cnt > diff) cnt = diff;
	if (top >= y_size-1) {	/* scroll off top of screen */
	    next = screen[bottom];
	    memmove(screen+bottom+cnt, screen+bottom,
		    sizeof(SCREENLINE *) * (diff-cnt));
	    allocate_between(bottom,bottom+cnt-1,next);
	    cancel_selection_after(bottom-1);
	    end_y += cnt; start_y += cnt;
	    {extern int pin_y; pin_y += cnt;}
	    if (scrolled) { /* scroll the rest of the display the other way! */
		scrolled += cnt;
		top = bottom; bottom = 0; cnt = -cnt;
		}
	    }
	else {
	    SCREENLINE *t = screen[top]->next;
	    cancel_selection_after(top);
	    next = screen[bottom];
	    free_range(top-cnt+1, top);
	    if (cnt >= diff) next = t;
	    else {
		screen[top-cnt]->next = t;
		t->prev = screen[top-cnt];
		}
	    memmove(screen+bottom+cnt, screen+bottom,
		    sizeof(SCREENLINE *) * (diff-cnt));
	    allocate_between(bottom,bottom+cnt-1,next);
	    }
	}
    else { /* cnt < 0 */
	if (cnt < -diff) cnt = -diff;
	cancel_selection_after(top);
	next = screen[top]->next;
	free_range(bottom, bottom-cnt-1);
	memmove(screen+bottom, screen+bottom-cnt,
		sizeof(SCREENLINE *) * (diff+cnt));
	allocate_between(top+cnt+1, top, next);
	if (bottom == 0) screen[0]->prev = 0;
	else {
	    screen[bottom-1]->next = screen[bottom];
	    screen[bottom]->prev = screen[bottom-1];
	    }
	}
    moveto(x_loc,y_loc);
#ifdef DEBUG
    super_check();
#endif
    if (top < scrolled) return;
    scroll_bottom = bottom;
    scroll_top = top;
    scroll_cnt += cnt;
    if (scrolling_method < 2 ||
	scrolling_method == 2 && abs(scroll_cnt) >= top-bottom) force();
    }

static void do_nl(int cr) {
    if (y_loc == bottom_margin) {
	if (cr) x_loc = 0;
	scroll(bottom_margin, top_margin, 1);
	}
    else moveto(cr ? 0 : x_loc, y_loc-1);
    }

/*
 * This is the actual input handler!
 */

extern char *window_label, *icon_label;
static char label_buf[128];
static char icon_label_buf[128];
static int label_cnt = 0;
static int label_setting = 0; /* 0 - window label, 1 - icon label */
void set_size(int,int);

void input_handler() {
    int		    cnt, chars_read, beeped;
    static int	    saved_x = 1;
    static int	    saved_y = 1;
    static int	    args[9], c_arg;
    unsigned char  buff[8192], *p2;
    char	   *action_table;

    beeped = FALSE;

    chars_read = read(master_fd, buff,
		      scrolling_method > 2 ? sizeof(buff) : 256);
    if (chars_read < 0) quitter(0);
#ifdef DEBUG
/*  write(1,buff,chars_read); */
    super_check();
#endif

    p2 = buff - 1;
    action_table = actions[state];

    assert(!cur->trimmed);

    while (chars_read--) {
	switch (action_table[*++p2]) {
	case action_nop:
	    break;
	case action_state_trans:
	state_trans:
	    state = states[state][*p2];
	    action_table = actions[state];
	    break;
	case action_enq:
	    write(master_fd, term_id, strlen(term_id));
	    break;
	case action_put_char:
	    assert(cur == screen[y_loc]);
	    assert(!cur->trimmed);

	    if (x_loc >= x_size) {
		if (flags.decawm) {
		    cur->wrapped = TRUE;
		    do_nl(TRUE);
		    }
		else x_loc--;
		}
	    if (flags.insert) {
		if (cur->len < cur->rsize) cur->len++;
		memmove(cur->line+x_loc+1, cur->line+x_loc,
			(cur->len - x_loc) * sizeof(char_type));
		if (cur->ats)
		    memmove(cur->ats+x_loc+1, cur->ats+x_loc,
			    (cur->len - x_loc) * sizeof(attribute_type));
		}
	    assert(cur == screen[y_loc]);
	    assert(!cur->trimmed);

	    if (cur->line[x_loc] != *p2) { /* curses prints letters to move */
		cur->line[x_loc] = *p2;
		cur->dirty = TRUE;
		}
	    if (attributes || cur->ats) {
		if (!cur->ats)
		    cur->ats=calloc(cur->rsize,sizeof(attribute_type));
		if (cur->ats[x_loc] != attributes) {
		    cur->ats[x_loc] = attributes;
		    cur->dirty = TRUE;
		    }
		}
	    if (++x_loc > cur->len) cur->len = x_loc;
	    break;
	case action_flush_display:
	    /* this used to have to flush the display for the old update
	       code.  Now it only has to reset the escape sequence
	       interpreter. */
	    c_arg = 0;
	    args[0] = 0;
	    goto state_trans;
	case action_unknown_escape:
#ifdef DEBUG
	    printf("Unknown escape! (state:%d %c)\n", state, *p2);
#endif
	    goto state_trans;
	case action_newline:	/* Do a newline depending on current
				 * newline mode */
#ifdef DEBUG
	    super_check();
#endif
	    do_nl(flags.lnm);
#ifdef DEBUG
	    super_check();
#endif
	    break;
	case action_return:	/* Beginning of line! */
	    do_cr();
	    break;
	case action_set_arg:	/* set argument */
	    args[c_arg] = (args[c_arg] * 10) + (*p2 - '0');
	    break;
	case action_new_arg:	/* New argument */
	    c_arg++;
	    args[c_arg] = 0;
	    break;
	case action_bell:	/* Ring the bell */
	    if (!beeped) {
		screen_bell();
		beeped = TRUE;
		}
	    break;
	case action_tab:	/* Move to next tab stop */
	    /* auto-wrap to duplicate the "curses" bug: */
	    if (x_loc >= x_size) {
		if (flags.decawm) {
		    cur->wrapped = TRUE;
		    do_nl(TRUE);
		    }
		else x_loc--;
		}
	    while (x_loc < x_size - 1) {
		x_loc++;
		if (tabs[x_loc]) break;
		}
	    break;
	case action_error:	/* ERROR */
	    printf("GAG!\n");	/* Not used very often.. :-) */
	    exit(0);
	    break;
	case action_il:		/* insert line */
	    cnt = args[0] == 0 ? 1 : args[0];
	    scroll(bottom_margin, y_loc, -cnt);
	    goto state_trans;
	case action_dl:		/* delete line */
	    cnt = (args[0] == 0) ? 1 : args[0];
	    scroll(bottom_margin, y_loc, cnt);
	    goto state_trans;
	case action_ic:		/* insert char */
	    cnt = (args[0] == 0) ? 1 : args[0];
	    if (x_loc+cnt >= cur->rsize)
		cnt = cur->rsize - x_loc;
	    if (cur->len+cnt >= cur->rsize)
		cur->len = cur->rsize - cnt;
	    memmove(cur->line+x_loc+cnt, cur->line+x_loc,
		    (cur->len - x_loc) * sizeof(char_type));
	    memset(cur->line+x_loc, ' ', cnt * sizeof(char_type));
	    if (cur->ats) {
		memmove(cur->ats+x_loc+cnt, cur->ats+x_loc,
			(cur->len - x_loc) * sizeof(attribute_type));
		bzero(cur->ats+x_loc, cnt * sizeof(attribute_type));
		}
	    cur->len += cnt;
	    cur->dirty = TRUE;
	    goto state_trans;
	case action_dc:		/* delete char */
	    cnt = (args[0] == 0) ? 1 : args[0];
	    if (x_loc + cnt > cur->len) {
		memset(cur->line+x_loc, ' ', (cur->len - x_loc) * sizeof(char_type));
		cur->len = x_loc;
		}
	    else {
		memmove(cur->line+x_loc, cur->line+x_loc+cnt,
			(cur->len - (x_loc + cnt)) * sizeof(char_type));
		memset(cur->line+cur->len-cnt, ' ', cnt * sizeof(char_type));
		if (cur->ats) {
		    memmove(cur->ats+x_loc, cur->ats+x_loc+cnt,
			    (cur->len - (x_loc + cnt)) * sizeof(attribute_type));
		    bzero(cur->ats+cur->len-cnt, cnt * sizeof(attribute_type));
		    }
		cur->len -= cnt;
		}
	    cur->dirty = TRUE;
	    goto state_trans;
	case action_bs:		/* back space */
	    if (!x_loc && y_loc < y_size-1 && cur->prev->wrapped)
		moveto(y_loc+1,x_size-1);
	    else movetocol(x_loc-1);
	    goto state_trans;
	case action_cub:	/* cursor backward */
	    cnt = (args[0] == 0) ? 1 : args[0];
	    movetocol(x_loc-cnt);
	    goto state_trans;
	case action_cud:	/* cursor down */
	    cnt = y_loc - ((args[0] == 0) ? 1 : args[0]);
	    if (cnt < bottom_margin) cnt = bottom_margin;
	    moveto(x_loc,cnt);
	    goto state_trans;
	case action_cuf:	/* cursor forward */
	    cnt = (args[0] == 0) ? 1 : args[0];
	    movetocol(x_loc+cnt);
	    goto state_trans;
	case action_cup:	/* cursor position */
	    cnt = (args[0] == 0) ? 1 : args[0];
	    if (flags.decom) {
		cnt = top_margin + 1 - cnt;
		if (cnt < bottom_margin) cnt = bottom_margin;
		}
	    else
		cnt = y_size - cnt;
	    moveto(c_arg<1?0:args[1]-1, cnt);
	    goto state_trans;
	case action_cuu:	/* cursor up */
	    cnt = y_loc + ((args[0] == 0) ? 1 : args[0]);
	    if (cnt > top_margin) cnt = top_margin;
	    moveto(x_loc,cnt);
	    goto state_trans;
	case action_da:		/* device attributes */
	    write(master_fd, "\033[?1;0c", 7); /* But we really are a
						* ansi term ?! */
	    break;
	case action_decaln:	/* screen alignment display */
	    for (cnt = 0; cnt < y_size; cnt++) {
		memset(screen[cnt]->line, 'E', screen[cnt]->rsize * sizeof(char_type));
		screen[cnt]->len = screen[cnt]->rsize;
		screen[cnt]->dirty = TRUE;
		}
	    fast = FALSE;
	    moveto(0,y_size-1);
	    force();
	    goto state_trans;
	case action_decdhl_top:	/* Double height line */
	    goto state_trans;
	case action_decdhl_bottom: /* Double height line */
	    goto state_trans;
	case action_decdwl:	/* double width line */
	    goto state_trans;
	case action_decid:	/* identify terminal */
	    write(master_fd, "\033/Z", 3);
	    goto state_trans;
	case action_deckpam:	/* keypad application mode */
	    goto state_trans;
	case action_deckpnm:	/* keypad numeric mode */
	    goto state_trans;
	case action_decll:	/* Load LEDS */
	    goto state_trans;
	case action_decrc:	/* Restore Cursor */
	    moveto(saved_x, saved_y);
	    goto state_trans;
	case action_decreqtparm: /* Request terminal paramters */
	    switch (args[0]) {
	    case 0:
#define STR_1 "\033[2;1;1;112;112;1;0x"
		write(master_fd, STR_1, sizeof(STR_1));
		break;
	    case 1:
#define STR_2 "\033[3;1;1;112;112;1;0x"
		write(master_fd, STR_2, sizeof(STR_2));
		break;
		}
	    goto state_trans;
	case action_decsc:	/* Save cursor */
	    saved_x = x_loc;
	    saved_y = y_loc;
	    goto state_trans;
	case action_decstbm:	/* Set top and bottom margins */
	    if (c_arg > 0) {
		if (args[1] - args[0] >= 1) {
		    top_margin = y_size - args[0];
		    bottom_margin = y_size - args[1];
		    if (bottom_margin < 0)
			bottom_margin = 0;
		    if (top_margin >= y_size)
			top_margin = y_size - 1;
		    moveto(0, flags.decom?top_margin : y_size-1);
		    }
		}
	    else {
		top_margin = y_size - 1;
		bottom_margin = 0;
		}
	    goto state_trans;
	case action_decswl:	/* single width line */
	    goto state_trans;
	case action_home:	/* Go home! */
	    moveto(0, flags.decom?top_margin : y_size-1);
	    goto state_trans;
	case action_dsr:	/* Device status report */
	    switch (args[0]) {
	    case 5:
		write(master_fd, "\033[0n", 4);
		break;
	    case 6:
		    {
		    char	    l_buff[64];

		    sprintf(l_buff, "\033[%d;%dR", y_size - y_loc, x_loc + 1);
		    write(master_fd, l_buff, strlen(l_buff));
		    }
		}
	    goto state_trans;
	case action_ed:		/* Erase Display J */
	    switch (args[0]) {
	    case 0:		/* Cursor to end of screen */
		if (x_loc || y_loc != top_margin) {
		    int		    i;

		    for (i=bottom_margin; i<y_loc; i++) {
			screen[i]->len = 0;
			screen[i]->dirty = TRUE;
			memset(screen[i]->line, ' ', screen[i]->rsize * sizeof(char_type));
			if (screen[i]->ats) {
			    free(screen[i]->ats);
			    screen[i]->ats = 0;
			    }
			}

		    if (screen[y_loc]->len > x_loc) {
			screen[y_loc]->len = x_loc;
			screen[y_loc]->dirty = TRUE;
			memset(screen[y_loc]->line + x_loc, ' ',
			       (screen[y_loc]->rsize - x_loc) * sizeof(char_type));
			if(screen[y_loc]->ats)
			    bzero(screen[y_loc]->ats + x_loc,
				  (screen[y_loc]->rsize - x_loc) * sizeof(attribute_type));
			}
		    fast = FALSE;
		    break;
		    }
		/* else fall through to full screen case */
	    case 2:		/* Entire screen */
		    {
		    int i;
		    for (i = bottom_margin; i <= top_margin; i++)
			if (screen[i]->len) break;
		    if (i <= top_margin)
			scroll(bottom_margin, top_margin, top_margin-i+1);
		    }
		break;
	    case 1:		/* Cursor to beginning of screen */
		    {
		    int		    i;

		    for (i = top_margin; i > y_loc; i--) {
			screen[i]->len = 0;
			screen[i]->dirty = TRUE;
			memset(screen[i]->line, ' ', screen[i]->rsize * sizeof(char_type));
			if (screen[i]->ats) {
			    free(screen[i]->ats);
			    screen[i]->ats = 0;
			    }
			}

		    memset(screen[y_loc]->line, ' ', x_loc*sizeof(char_type));
		    if (screen[y_loc]->ats)
			bzero(screen[y_loc]->ats, x_loc*sizeof(attribute_type));
		    cur->dirty = TRUE;
		    fast = FALSE;
		    }
		break;
		}
	    assert(!cur->trimmed);
	    goto state_trans;
	case action_el:		/* Erase line  K */
	    switch (args[0]) {
	    case 0:		/* End of line */
		if (cur->len > x_loc) {
		    cur->len = x_loc;
		    memset(cur->line+x_loc, ' ',
			   (cur->rsize - x_loc) * sizeof(char_type));
		    if (cur->ats)
			bzero(cur->ats+x_loc,
			      (cur->rsize - x_loc) * sizeof(attribute_type));
		    cur->dirty = TRUE;
		    }
		break;
	    case 1:		/* Beginning of line */
		if (x_loc > 0) {
		    memset(cur->line, ' ', x_loc*sizeof(char_type));
		    if (cur->ats)
			bzero(cur->ats, x_loc*sizeof(attribute_type));
		    cur->dirty = TRUE;
		    fast = FALSE;
		    }
		break;
	    case 2:		/* Entire line */
		if (cur->len) {
		    cur->len = 0;
		    memset(cur->line, ' ', cur->rsize * sizeof(char_type));
		    if (cur->ats) {
			free(cur->ats);
			cur->ats = 0;
			}
		    cur->dirty = TRUE;
		    if (x_loc>0) fast = FALSE;
		    }
		break;
		}
	    assert(!cur->trimmed);
	    goto state_trans;
	case action_hts:	/* Horizontal tab set */
	    tabs[x_loc] = '\t';
	    goto state_trans;
	case action_ind:	/* index (move down one line with scroll) */
	    do_nl(FALSE);
	    goto state_trans;
	case action_nel:	/* new line */
	    do_nl(TRUE);
	    goto state_trans;
	case action_ri:		/* Reverse index */
	    if (y_loc == top_margin)
		scroll(bottom_margin, top_margin, -1);
	    else moveto(x_loc,y_loc+1);
	    goto state_trans;
	case action_ris:	/* Reset terminal */
	    goto state_trans;
	case action_rm:		/* Reset Mode */
	    for (cnt = 0; cnt <= c_arg; cnt++) {
		switch (args[cnt]) {
		case DECCOLM:
		    if (flags.deccolm) {
			flags.deccolm = FALSE;
			set_size(80, y_size);
			}
		    break;
		case VT52:
		    vt52_mode();
		    break;
		case INSERT:
		    if (state != 3)
			flags.insert = FALSE;
		    break;
		case DECSCNM:
		    flags.decscnm = FALSE;
		    break;
		case DECOM:
		    flags.decom = FALSE;
		    break;
		case DECAWM:
		    flags.decawm = FALSE;
		    break;
		case DECARM:
		    flags.decarm = FALSE;
		    break;
		case LNM:
		    flags.lnm = FALSE;
		    break;
		default:
		    break;
		    }
		}
	    goto state_trans;
	case action_scs:	/* Select Character Set */
	    goto state_trans;
	case action_sgr:	/* Select Graphics Redition */
	    for (cnt = 0; cnt <= c_arg; cnt++) {
		if (!args[cnt]) attributes = 0;
		/* this allows the redisplay to do any set of attributes: */
		else attributes |= 1<<(args[cnt]-1);
		}
	    goto state_trans;
	case action_sm:		/* Set Mode */
	    for (cnt = 0; cnt <= c_arg; cnt++) {
		switch (args[cnt]) {
		case DECCOLM:
		    if (x_size < 132 || !flags.deccolm) {
			flags.deccolm = TRUE;
			set_size(132, y_size);
			}
		    break;
		case INSERT:
		    if (state != 3)
			flags.insert = TRUE;
		    break;
		case DECSCNM:
		    flags.decscnm = TRUE;
		    break;
		case DECOM:
		    flags.decom = TRUE;
		    if (y_loc < bottom_margin) moveto(x_loc,bottom_margin);
		    if (y_loc > top_margin) moveto(x_loc,top_margin);
		    break;
		case DECAWM:
		    flags.decawm = TRUE;
		    break;
		case DECARM:
		    flags.decarm = TRUE;
		    break;
		case LNM:
		    flags.lnm = TRUE;
		    break;
		default:
		    break;
		    }
		}
	    goto state_trans;
	case action_tbc:	/* Clear tabulation */
	    switch (args[0]) {
	    case 0:
		tabs[x_loc] = '\0';
		break;
	    case 3:
		bzero(tabs, x_size);
		break;
		}
	    goto state_trans;
	case action_dca_arg:	/* DCA arguments */
	    args[c_arg++] = *p2;
	    if (c_arg >= 2) {
		cnt = args[0] - 037;
		moveto(args[1] - 037 - 1,
		       flags.decom ? top_margin+1-cnt : y_size-cnt);
		state = 0;	/* CHEATING! GAG! */
		}
	    break;
	case action_dca:	/* Setup */
	    c_arg = 0;
	    goto state_trans;
	case action_ansi:
	    ansi_mode();
	    goto state_trans;
	case action_set_label:
	    if (label_setting == 0) {
		label_buf[label_cnt] = 0;
		window_label = label_buf;
		ps_set_label(window_label,label_cnt);
		}
	    else {
		icon_label_buf[label_cnt] = 0;
		icon_label = icon_label_buf;
		ps_set_icon_label(icon_label,label_cnt);
		}
	    goto state_trans;
	case action_build_label:
	    if (label_cnt < sizeof(label_buf)-1) {
		if (label_setting == 0)
		    label_buf[label_cnt++] = *p2;
		else {
		    icon_label_buf[label_cnt++] = *p2;
		    }
		}
	    break;
	case action_setup_icon_label:
	    label_setting = 1;
	    label_cnt = 0;
	    goto state_trans;
	case action_setup_label:
	    label_setting = 0;
	    label_cnt = 0;
	    goto state_trans;
	    }
	}

    flush();

    if (total_lines > 1500) cleaner();
#ifdef DEBUG
    super_check();
#endif
    }


/*
 * This changes the size of the internal data structures to a new
 * x_size/y_size values.
 */

void config_size() {
    int		    i;
    SCREENLINE	   *foo;

    assert(x_size > 0);
    assert(y_size > 0);

    if (x_size > tabs_size) {
	tabs = realloc(tabs, x_size);
	bzero(tabs+tabs_size, x_size - tabs_size);

	for (i = tabs_size + (8 - tabs_size & 7); i < x_size; i += 8)
	    tabs[i] = '\t';

	tabs_size = x_size;
	}
    bottom_margin = 0;
    top_margin = y_size - 1;

    pty_set_size(master_fd, x_size, y_size);

    foo = screen[0];

    free(screen);
    screen = malloc(sizeof(SCREENLINE *) * y_size);

    for (i = 0; i < y_size; i++) {
	screen[i] = foo;
	if (foo->rsize < x_size) {
	    foo->line = realloc(foo->line, x_size * sizeof(char_type));
/*	    memset(&foo->line[foo->rsize], ' ', (x_size - foo->rsize) * sizeof(char_type)); */
	    if (foo->ats) {
		foo->ats = realloc(foo->ats, x_size * sizeof(attribute_type));
/*		bzero(foo->ats+foo->rsize,
		      (x_size - foo->rsize * sizeof(attribute_type)); */
		}
	    foo->rsize = x_size;
	    foo->trimmed = FALSE;
	    }
	if (!foo->next) {
	    SCREENLINE	   *foo2;

	    foo2 = allocate_node();
	    foo2->next = 0;
	    foo2->prev = foo;
	    foo->next = foo2;
	    tail = foo2;
	    }
	foo = foo->next;
	}

    cur = screen[y_loc];
    if (scrolled+y_size > total_lines) scrolled = total_lines-y_size;
    }

void set_size(int x,int y) {
    if (x == x_size && y == y_size) return;
    screen_set_size(x,y);
    x_size = x;
    y_size = y;
    config_size();
    screen_reset();	/* Make sure our perception of the canvas is correct */
    force_currentpoint();
    }

int damagestart_tag;

void damage_handler() {
    SCREENLINE *foo;
    int	x1, y1, y2;
    float fx1,fy1,fx2,fy2;
    float saved; extern float tnt_y;

    saved = tnt_y;	/* tnt.c does not understand gsave/grestore... */
    ps_damage_start(damagestart_tag,&fx1,&fy1,&fx2,&fy2);
    x1 = (to_char_x(fx1,0)+1)/2;
    y1 = to_char_y(fy1); if (y1 >= y_size) y1 = y_size-1; if (y1<0) y1 = 0;
    y2 = to_char_y(fy2); if (y2 >= y_size) y2 = y_size-1; if (y1<0) y1 = 0;

    for (foo = screenline(y1); y1 <= y2; y1++, foo=foo->next) {
	if (foo->len > x1) {
	    screen_movetosol(y1);
	    screen_show(0, foo);
	    }
	}
    if (selection) highlight_redraw();
    ps_damage_end();
    tnt_y = saved;
    }

void reshape_handler() {
    int		    lx, ly, ob;
    double tx, ty;

    tx = wire_ReadFloat();
    ty = wire_ReadFloat();

    lx = to_char_x(tx,0);
    ly = to_char_y(ty);

    if (lx != x_size || ly != y_size) {
	x_size = lx;
	y_size = ly;

	if (y_loc > y_size - 1)
	    y_loc = y_size - 1;

	if (x_loc > x_size - 1)
	    x_loc = x_size - 1;

	config_size();
	}
    screen_reset();	/* Make sure our perception of the canvas is correct */
    if (selection) selection_fix();
    force_currentpoint();
    }

void set_mode_handler() {
    int data;

    data = wire_ReadInt();

    switch(data) {
    case 0:			/* Setting the scrolling properties */
	scrolling_method = wire_ReadInt();
	break;
    case 1:			/* Setting the terminal ident string */
	(void) wire_ReadString(term_id);
	break;
    case 2:
	saved_lines = wire_ReadInt();
	break;
	}
    force_currentpoint(); /* not sure why this is needed */
    }

#ifdef DEBUG
int how_many(int fd) {
    int chars_read;

    printf("how_many: %d\n",ioctl(fd, FIONREAD, &chars_read));

    return(chars_read);
    }
#endif

/* Change the scrolling (called by scrollbar notifier): */

void scroll_to(int place) {
    SCREENLINE *l;
    int cnt, t, b;

    /* this should not happen, but could if scrollbar not updated in sync? */
    if (place > total_lines-y_size) place = total_lines-y_size;

    cnt = scrolled - place;
    if (cnt == 0) return;
    scrolled = place;

    cursor_off();
    if (cnt > y_size || cnt < -y_size) {
	screen_clear();
	b = 0; t = y_size - 1;
	}
    else {
	screen_scroll(0, y_size - 1, cnt);
	if (cnt < 0) {
	    b = y_size + cnt; t = y_size - 1;
	    }
	else {
	    b = 0; t = cnt - 1;
	    }
	}
    for (l = screenline(b); b <= t; b++, l = l->next)
	if (l->len) {
	    screen_movetosol(b);
	    screen_show(0, l);
	    }
    if (selection) {
	highlight_scroll(0,y_size-1,cnt);
	selection_fix();
	}
    force_currentpoint();
    }

/* this is called when the user types, get the cursor visible: */

void finish_scrolling() {
    if (y_loc < scrolled) scroll_to(0);
/*  cancel_selection(); */
    }

/* Called after display is opened, but before damage or the file handler: */
void init_display() {
    force_currentpoint();
    }

/* User picks "clear" off the menu, clobber everything: */
void clear_handler() {
    int i;
    SCREENLINE *l,*n;
    cancel_selection();
    scrolled = 0;
    for (i=0; i<y_size; i++) {
	screen[i]->len = 0;
	screen[i]->dirty = TRUE;
	memset(screen[i]->line, ' ', screen[i]->rsize * sizeof(char_type));
	if (screen[i]->ats) {
	    free(screen[i]->ats);
	    screen[i]->ats = 0;
	    }
	}
    for (l = screen[y_size-1]->next; l; l = n) {
	n = l->next;
	if (l->ats) free(l->ats);
	free(l->line);
	free(l);
	}
    total_lines = y_size;
    tail = screen[y_size-1]; tail->next = 0;
    x_loc = 0; y_loc = y_size-1; cur = tail;
    fast = FALSE;
    flush();
#ifdef DEBUG
    super_check();
#endif
    }
