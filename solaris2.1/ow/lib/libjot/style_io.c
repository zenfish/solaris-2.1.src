/*
 *	@(#)style_io.c 1.14 92/07/13 Copyright 1990-91 Sun Microsystems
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

/* ---------------------------------------------------------------------------
 * There is an acc bug under SunOS 4.1.1 that causes the compiler to
 * sometimes coredump when this file is compiled via make.  The exact
 * circumstances aren't clear, but in its latest manifstation, replacing
 * the `halfpoints_to_points()' macro references with what they would
 * have expanded to seems to prevent it.
 *
 * Note that re-aranging the code can affect the problem, and that
 * using an #ifdef to choose between using the macro or a direct
 * expression did -not- prevent it, nor did re-naming the macro or
 * its parameter.  Note also that it only fails when executed from
 * within the `make' - using cut-and-paste to execute the same
 * command directly succeeds.
 */

#include <ctype.h>
#include <stdarg.h>
#include <jot/jot.h>
#include "jot_private.h"
#include "style_priv.h"
#include "assert.h"

#if defined(SUNOS41)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#else
#   include <libintl.h>
#endif 


#define TOP_LEVEL	    0
#define GROUP_MARKER	    1
#define STYLEREF	    2
#define APPLIED_STYLEREF    3

#define UNSPECIFIED	65536

typedef struct {
    void    (*control_word)();
    void    (*group_begin)();
    void    (*group_end)();
    void    (*char_input)();
} rtf_handler;

typedef struct {
    int	    max;
    char    *objects[256];
} rtf_table;

typedef struct {
    struct rtf_group {
	int		type;
	int		position;   /* start (or end) of ref */
	rtf_handler	*handler;
	Jot_mparam	mod;	    /* styleref */
    } group_stack[256];

    rtf_table	stylesheet;
    rtf_table	fonttbl;
    rtf_table	colortbl;

    int		    sp, pos, pos0;  /* beginning of substring we're building */
    JotText	    *text;
    Bytestring	    *bs;
    PSFILE	    *fp;
    int		    nchars;	    /* chars written */
    char	    name[256];	    /* name we're building */
    int		    name_index;
    boolean	    need_delimitor;
    int		    column;
    JotRuler	    *starting_ruler;	/* ruler we're starting NOW */
} rtf_io_state;

enum rtf_control_word {
    KWD_UNKNOWN = 100,
    KWD_RTF,
    KWD_STYLESHEET,
    KWD_FONTTBL,
    KWD_COLORTBL,
    KWD_FOOTNOTE,
    KWD_INFO,
    KWD_SBASEDON,
    KWD_SNEXT,
    KWD_ANSI,
    KWD_BLUE,
    KWD_DEFF,
    KWD_DN,
    KWD_FROMAN,
    KWD_GREEN,
    KWD_RED,
    KWD_CB,
    KWD_CF,
    KWD_S,
    KWD_UP,
    KWD_PLAIN,
    KWD_PAR,
    KWD_TAB,
    KWD_PAGE,
    KWD_PARD,
    KWD_B = Jot_BOLD,
    KWD_F = Jot_FONT,
    KWD_FI = Jot_FIRST_INDENT,
    KWD_FS = Jot_FONT_SIZE,
    KWD_I = Jot_ITALIC,
    KWD_LI = Jot_LEFT_INDENT,
    KWD_QC = Jot_CENTER,
    KWD_QCC = Jot_CHARACTER_CLIP,
    KWD_QCW = Jot_CHARACTER_WRAP,
    KWD_QJ = Jot_JUSTIFY,
    KWD_QL = Jot_LEFT_ALIGN,
    KWD_QR = Jot_RIGHT_ALIGN,
    KWD_RI = Jot_RIGHT_INDENT,
    KWD_SA = Jot_SPACE_AFTER,
    KWD_SB = Jot_SPACE_BEFORE,
    KWD_SL = Jot_LINE_SPACING,
    KWD_STRIKE = Jot_STRIKETHRU,
    KWD_UL = Jot_UNDERLINE,
};


typedef struct {
    char		    *name;
    enum rtf_control_word   word;
    boolean		    sync_text;
} ControlWord;

static ControlWord cw_table[] = {
    "rtf", KWD_RTF, FALSE,
    "ansi", KWD_ANSI, FALSE,
    "fonttbl", KWD_FONTTBL, FALSE,
    "stylesheet", KWD_STYLESHEET, FALSE,
    "colortbl", KWD_COLORTBL, FALSE,
    "footnote", KWD_FOOTNOTE, FALSE,
    "info", KWD_INFO, FALSE,
    "deff", KWD_DEFF, FALSE, 
    "froman", KWD_FROMAN, FALSE,
    "sbasedon", KWD_SBASEDON, FALSE,
    "snext", KWD_SNEXT, FALSE,
    "s", KWD_S, TRUE,
    "ql", KWD_QL, TRUE,
    "qr", KWD_QR, TRUE,
    "qj", KWD_QJ, TRUE,
    "qc", KWD_QC, TRUE,
    "qcw", KWD_QCW, TRUE,
    "qcc", KWD_QCC, TRUE,
    "fi", KWD_FI, TRUE,
    "li", KWD_LI, TRUE,
    "ri", KWD_RI, TRUE,
    "sb", KWD_SB, TRUE,
    "sa", KWD_SA, TRUE,
    "sl", KWD_SL, TRUE,
    "b", KWD_B, TRUE,
    "i", KWD_I, TRUE,
    "strike", KWD_STRIKE, TRUE,
    "f", KWD_F, TRUE,
    "fs", KWD_FS, TRUE,
    "ul", KWD_UL, TRUE,
    "up", KWD_UP, TRUE,
    "dn", KWD_DN, TRUE,
    "plain", KWD_PLAIN, TRUE,
    "red", KWD_RED, FALSE,
    "green", KWD_GREEN, FALSE,
    "blue", KWD_BLUE, FALSE,
    "cf", KWD_CF, TRUE,
    "cb", KWD_CB, TRUE,
    "par", KWD_PAR, FALSE,
    "tab", KWD_TAB, FALSE,
    "page", KWD_PAGE, FALSE,
    "pard", KWD_PARD, TRUE,
    0,
};

static ControlWord  rtf_unknown_control_word = {
    "unknown", KWD_UNKNOWN, FALSE
};

extern JotRuler	*empty_ruler;
static JotRuler	*current_ruler = 0;
static int	style_number = 0;

static int rtf_red, rtf_green, rtf_blue, rtf_color_number;


static void rtf_toplevel_cw		(rtf_io_state *state,
					 ControlWord *word,
					 int parameter) ;
static void rtf_toplevel_begin		(rtf_io_state *state) ;
static void rtf_toplevel_end		(rtf_io_state *state) ;
static void rtf_toplevel_char_input	(rtf_io_state *state, int c) ;

static rtf_handler toplevel_handler = {
    rtf_toplevel_cw,
    rtf_toplevel_begin,
    rtf_toplevel_end,
    rtf_toplevel_char_input
};


static void rtf_font_cw		(rtf_io_state *state,
				 ControlWord *word,
				 int parameter) ;
static void rtf_null_begin	(rtf_io_state *state) ;
static void rtf_null_end	(rtf_io_state *state) ;
static void rtf_font_char_input	(rtf_io_state *state, int c) ;

static rtf_handler font_handler = {
    rtf_font_cw,
    rtf_null_begin,
    rtf_null_end,
    rtf_font_char_input
};


static void rtf_null_cw		(rtf_io_state *state,
				 ControlWord *word,
				 int parameter) ;
static void rtf_null_char_input	(rtf_io_state *state, int c) ;
    
static rtf_handler null_handler = {
    rtf_null_cw,
    rtf_null_begin,
    rtf_null_end,
    rtf_null_char_input
};



static void rtf_stylesheet_cw		(rtf_io_state *state,
					 ControlWord *word,
					 int parameter) ;
static void rtf_stylesheet_begin	(rtf_io_state *state) ;
static void rtf_stylesheet_end		(rtf_io_state *state) ;
static void rtf_stylesheet_char_input	(rtf_io_state *state, int c) ;

static rtf_handler ss_handler = {
    rtf_stylesheet_cw,
    rtf_stylesheet_begin,
    rtf_stylesheet_end,
    rtf_stylesheet_char_input
};


static void rtf_color_cw	(rtf_io_state *state,
				 ControlWord *word,
				 int parameter) ;
static void rtf_color_char_input(rtf_io_state *state, int c) ;

static int rtf_font_number;
static rtf_handler color_handler = {
    rtf_color_cw,
    rtf_null_begin,
    rtf_null_end,
    rtf_color_char_input
};


#define points_to_twips(p)	    ((p) * 20)
#define twips_to_points(t)	    ((t) / 20)
#define points_to_halfpoints(p)	    ((p) * 2)
#if !defined(BROKEN_ACC)
#define halfpoints_to_points(hp)    ((hp) / 2)
#endif

static int
table_add(rtf_table *table, int object)
{
    int	i;

    for (i = 0; i <= table->max; i++)
	if (table->objects[i] == (char *) object)
	    break;
    if (i > table->max) {
	table->max += 1;
	table->objects[table->max] = (char *) object;
    }
    return i;
}

static char *
table_ref(rtf_table *table, int i)
{
    assert(i <= table->max);
    return table->objects[i];
}

static void *
table_set(rtf_table *table, int i, int value)
{
    table->objects[i] = (char *) value;
    if (table->max < i)
	table->max = i;
}

static void
rtf_build_tables(rtf_io_state *state, int pos0, int pos1)
{
    Jot_formatter_info	fi;
    JotText		*t = state->text;

    state->fonttbl.max = state->colortbl.max = state->stylesheet.max = -1;
    while (pos0 < pos1) {
	extern Jot_formatter_info   Jot_defaultinfo;
	JotRuler    *r;
	int	    next_pos, dummy;

	Jot_ruler_cfi(t, pos0, &fi);
	if (t->nstylerefs > 0) {
	    int style;

	    style = Jot_locate_nearest_styleref(t, pos0);
	    style = Jot_locate_enclosing_styleref(t, pos0, style, &fi.next_style_pos, FALSE);
	    Jot_cfi_aux(t, &fi, style);
	}
	(void) table_add(&state->fonttbl, fi.parameters[Jot_FONT]);
	(void) table_add(&state->colortbl, fi.parameters[Jot_FG_COLOR]);
	(void) table_add(&state->colortbl, fi.parameters[Jot_BG_COLOR]);
	r = JotRuler_RulerAt(t, pos0);
	if (r != 0) {
	    (void) table_add(&state->stylesheet, (int) r);
	    if (r->basedon != 0)
		(void) table_add(&state->stylesheet, (int) r->basedon);
	    if (r->following != 0 && r->following != r)
		(void) table_add(&state->stylesheet, (int) r->following);
	}
	pos0 = fi.next_style_pos;
    }
}
    
#define	rtf_newline_check(state)			\
    if ((state)->column >= 65) {			\
	psio_putc('\n', (state)->fp);			\
	(state)->need_delimitor = FALSE;		\
	(state)->column = 0;				\
	(state)->nchars += 1;				\
    } else

#define	rtf_start_newline(state)			\
    (state)->column = 65;				\
    rtf_newline_check(state)

#define rtf_putc(state, c)				\
    psio_putc(c, (state)->fp), (state)->column += 1,	\
    (state)->nchars += 1

static void
rtf_fprintf(rtf_io_state *state, char *fmt, ...)
{
    va_list ap;
    int	    c, n;

    va_start(ap, fmt);
    while ((c = *fmt++) != '\0') {
	if (c != '%') {
	    rtf_putc(state, c);
	    if (c == ' ')
		rtf_newline_check(state);
	    continue;
	}
	switch (c = *fmt++) {
	case 'd':
	    n = psio_fprintf(state->fp, "%d", va_arg(ap, int));
	    break;

	case 's':
	    n = psio_fprintf(state->fp, "%s", va_arg(ap, char *));
	    break;

	default:
	    fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"Jot internal error: %%%c: unknown.\n"), c);
	    continue;
	}
	state->column += n;
	state->nchars += n;
    }
}

static void
mparam_to_rtf(rtf_io_state *state, Jot_mparam *mod)
{
    PSFILE  *fp = state->fp;

    switch (mod->which) {
    case Jot_LINE_STYLE:
	{
	    /* index by line style parameter */
	    static char *line_style_names[] = {
		"qj", "ql", "qr", "qc", "qcw", "qcc"
	    };
	    rtf_fprintf(state, "\\%s",
			line_style_names[mod->value - (int) Jot_JUSTIFY]);
	    break;
	}

    case Jot_FIRST_INDENT:
    case Jot_LEFT_INDENT:
    case Jot_RIGHT_INDENT:
    case Jot_SPACE_BEFORE:
    case Jot_SPACE_AFTER:
	{
	    static char	*space_names[] = {"fi", "li", "ri", "sb", "sa"};

	    rtf_fprintf(state, "\\%s%d",
			space_names[mod->which - Jot_FIRST_INDENT],
			points_to_twips(mod->value));
	    break;
	}

    case Jot_LINE_SPACING:
	rtf_fprintf(state, "\\sl1000");
	break;

    case Jot_FONT:
	{
	    int n;

	    n = table_add(&state->fonttbl, mod->value);

	    rtf_fprintf(state, "\\f%d", n);
	    break;
	}

    case Jot_BOLD:
    case Jot_ITALIC:
    case Jot_UNDERLINE:
    case Jot_STRIKETHRU:
	{
	    static char	*style_names[] = {"b", "i", "ul", "strike"};

	    rtf_fprintf(state, "\\%s%s", style_names[mod->which - Jot_BOLD],
			 mod->value == 0 ? "0" : "");
	    break;
	}

    case Jot_FONT_SIZE:
	rtf_fprintf(state, "\\fs%d", points_to_halfpoints(mod->value));
	break;

    case Jot_BASELINE_OFFSET:
	rtf_fprintf(state, "\\%s%d",
		     mod->value > 0 ? "up" : "dn",
		     points_to_halfpoints(mod->value));
	break;

    case Jot_FG_COLOR:
    case Jot_BG_COLOR:
	{
	    int	n;

	    n = table_add(&state->colortbl, mod->value);
	    rtf_fprintf(state, "\\%s%d",
			 mod->which == Jot_FG_COLOR ? "cf" : "cb",
			 n);
	    break;
	}
    }
}

static void
rtf_write_begin(rtf_io_state *state)
{
    rtf_fprintf(state, "{\\rtf1\\ansi\\deff0");
}

static void
rtf_write_fonttbl(rtf_io_state *state)
{
    PSFILE  *fp;
    int	    nfonts, i;

    fp = state->fp;
    rtf_fprintf(state, "{\\fonttbl");
    for (i = 0; i <= state->fonttbl.max; i++) {
	JotFont	*ff;

	ff = (JotFont *) table_ref(&state->fonttbl, i);
	if (ff == 0)
	    continue;
	rtf_fprintf(state, "{\\f%d\\froman %s;}",
		     i, JotFont_Name(ff));
	rtf_newline_check(state);
    }
    rtf_fprintf(state, "}");
    rtf_newline_check(state);
}

static void
rtf_write_colortbl(rtf_io_state *state)
{
    PSFILE  *fp;
    int	    ncolors, i;

    fp = state->fp;
    rtf_fprintf(state, "{\\colortbl");
    for (i = 0; i <= state->colortbl.max; i++) {
	JotColor    *c;

	c = (JotColor *) table_ref(&state->colortbl, i);
	if (c == 0)
	    continue;
	rtf_fprintf(state, "\\red%d\\green%d\\blue%d;", 
		     JotColor_Red(c), JotColor_Green(c), JotColor_Blue(c));
	rtf_newline_check(state);
    }
    rtf_fprintf(state, "}");
    rtf_newline_check(state);
}

static void
rtf_write_ruler_params(rtf_io_state *state, JotRuler *r, int entry)
{
    int	j;

    rtf_fprintf(state, "\\s%d", entry + 1);
    for (j = 0; j < r->nmods; j++) {
	Jot_mparam  *mod = ref_mparam(r, j);

	mparam_to_rtf(state, mod);
    }
}

static void
rtf_write_stylesheet(rtf_io_state *state)
{
    PSFILE *fp;
    int	i, nstyles;

    fp = state->fp;
    if (state->stylesheet.max < 0)
	return;
    rtf_fprintf(state, "{\\stylesheet");
    for (i = 0; i <= state->stylesheet.max; i++) {
	JotRuler    *r;
	int	    j;

	rtf_fprintf(state, "{");
	r = (JotRuler *) table_ref(&state->stylesheet, i);
	rtf_write_ruler_params(state, r, i);
	if (r->basedon != 0)
	    rtf_fprintf(state, "\\sbasedon%d",
			 1 + table_add(&state->stylesheet, (int) r->basedon));
	if (r->following != 0)
	    rtf_fprintf(state, "\\snext%d",
			 1 + table_add(&state->stylesheet, (int) r->following));
	rtf_fprintf(state, " %s;}", r->name ? r->name : "");
	rtf_newline_check(state);
    }
    rtf_fprintf(state, "}");
    rtf_newline_check(state);
}

static void
rtf_write_end(rtf_io_state *state)
{
    rtf_fprintf(state, "}\n");
}

static int
rtf_begin_ruler(rtf_io_state *state, int ri)
{
    JotRuler	*ruler;
    int		entry;

    ruler = ref_rulerref(state->text, ri)->ruler;
    entry = table_add(&state->stylesheet, (int) ruler);
    rtf_start_newline(state);
    rtf_fprintf(state, "\\pard\\plain");
    rtf_write_ruler_params(state, ruler, entry);
    rtf_newline_check(state);
    state->need_delimitor = TRUE;
}

static void
style_begin(rtf_io_state *state, Jot_mparam *mod)
{
    rtf_putc(state, '{');
    mparam_to_rtf(state, mod);
    state->need_delimitor = TRUE;
}

static void
style_end(rtf_io_state *state)
{
    rtf_putc(state, '}');
}

void
rtf_putc_2digit_hex(rtf_io_state *state, int c)
{
    static char	digits[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8',
			   '9', 'A', 'B', 'C', 'D', 'E', 'F'};

    rtf_putc(state, '\\');
    rtf_putc(state, '\'');
    rtf_putc(state, digits[c >> 4]);
    rtf_putc(state, digits[c & 0xf]);
}

int
Jot_write_rtf(JotText *text, int pos0, int length, PSFILE *fp)
{
    rtf_io_state	rtf_state;
    Jot_styleref	*sr, *next_sr;
    int			slot0, slot1, slot, dummy, i;
    int			next_pos_of_interest, c, pos1, ruler0;
    int			next_ruler_pos;
    struct rtf_group	*stack;

    pos1 = pos0 + length;
    if (pos0 == pos1)
	return 0;
    memset((char *) &rtf_state, 0, sizeof (rtf_state));
    rtf_state.text = text;
    rtf_state.bs = text->data;
    rtf_state.fp = fp;
    stack = rtf_state.group_stack;

    rtf_build_tables(&rtf_state, pos0, pos1);
    rtf_write_begin(&rtf_state);
    rtf_write_fonttbl(&rtf_state);
    rtf_write_colortbl(&rtf_state);
    rtf_write_stylesheet(&rtf_state);

    /* Initialize the styleref stack with all the styles that are
       in affect at pos0.  If the nearest style to pos0 actually
       begins at pos0, then let the main loop below catch the
       initial stylerefs.  It's only when we start in the middle
       of a styleref that we have to do this weirdness, and it's
       only when we have any styleref's at all that we have to do
       ANYTHING :-) */

    if (text->nstylerefs > 0) {
	slot = Jot_locate_nearest_styleref(text, pos0);
	next_sr = ref_styleref(text, slot);
	if (next_sr->pos == pos0) {
	    next_pos_of_interest = pos0;
	    slot0 = slot;
	} else {
	    slot0 = slot1 =
		Jot_locate_enclosing_styleref(text, pos0, slot, &dummy, FALSE);
	    if (slot0 != -1) {
		do {
		    sr = ref_styleref(text, slot0);
		    rtf_state.sp += 1;
		    slot0 = sr->parent;
		} while (slot0 != -1);
	    }
	    for (slot0 = slot1, i = rtf_state.sp; --i >= 0; ) {
		sr = ref_styleref(text, slot0);
		stack[i].mod = sr->mod;
		stack[i].position = sr->pos + sr->span;
		slot0 = sr->parent;
	    }
	    for (i = 0; i < rtf_state.sp; i++)
		style_begin(&rtf_state, &stack[i].mod);
	    slot0 = slot;
	    next_sr = ref_styleref(text, slot0);

	    if (rtf_state.sp > 0)
		next_pos_of_interest = jot_min(stack[rtf_state.sp - 1].position,
					       next_sr->pos);
	    else
		next_pos_of_interest = next_sr->pos;
	}
	slot1 = Jot_locate_nearest_styleref(text, pos1);
    } else {
	slot0 = slot1 = 0;
	next_pos_of_interest = pos1 + 1;
	next_sr = 0;
    }

    next_ruler_pos = -1;
    ruler0 = Jot_locate_rulerref(text, pos0);
    if (ruler0 < 0 || ref_rulerref(text, ruler0)->pos < pos0)
	ruler0 += 1;
    if (ruler0 < text->nrulers)
	next_ruler_pos = ref_rulerref(text, ruler0)->pos;

    /* As we go through the text, whenever we reach a style change,
       we always check for the end of a styleref, followed by the
       beginning of a ruler, followed by any new stylerefs that
       begin at that position. */

    while (pos0 < pos1) {
	if (pos0 == next_pos_of_interest || pos0 == next_ruler_pos) {
	    if (rtf_state.sp > 0 && pos0 == stack[rtf_state.sp - 1].position) {
		while (rtf_state.sp > 0 && pos0 == stack[rtf_state.sp - 1].position) {
		    style_end(&rtf_state);
		    rtf_state.sp -= 1;
		}
		if (rtf_state.sp > 0)
		    next_pos_of_interest =
			jot_min(stack[rtf_state.sp - 1].position, next_sr->pos);
		else
		    next_pos_of_interest = next_sr->pos;
		continue;
	    }
	    if (pos0 == next_ruler_pos) {
		rtf_begin_ruler(&rtf_state, ruler0);
		ruler0 += 1;
		if (ruler0 >= text->nrulers)
		    next_ruler_pos = -1;
		else
		    next_ruler_pos = ref_rulerref(text, ruler0)->pos;
	    }
	    if (next_sr != 0) {
		if (pos0 == next_sr->pos) {
		    assert(slot0 != text->nstylerefs);
		    while (next_sr->pos == pos0) {
			stack[rtf_state.sp].mod = next_sr->mod;
			stack[rtf_state.sp].position = next_sr->pos + next_sr->span;
			rtf_state.sp += 1;
			slot0 += 1;
			style_begin(&rtf_state, &next_sr->mod);
			next_sr = ref_styleref(text, slot0);
		    }
		    next_pos_of_interest =
			jot_min(next_sr->pos, stack[rtf_state.sp - 1].position);
		} else
		    next_pos_of_interest = next_sr->pos;
	    }
	}
	c = JotText_FastCharacterAt(text, pos0);
	switch (c) {
	case '\\':
	case '{':
	case '}':
	    rtf_putc(&rtf_state, '\\');
	    rtf_putc(&rtf_state, c);
	    rtf_state.need_delimitor = FALSE;
	    break;

	case '\t':
	    rtf_fprintf(&rtf_state, "\\tab");
	    rtf_state.need_delimitor = TRUE;
	    break;

	case '\f':
	    rtf_fprintf(&rtf_state, "\\page");
	    rtf_state.need_delimitor = TRUE;
	    break;

	case '\n':
	    rtf_fprintf(&rtf_state, "\\par\n");
	    rtf_state.need_delimitor = FALSE;
	    rtf_state.column = 0;
	    break;

	default:
	    if (rtf_state.need_delimitor) {
		rtf_putc(&rtf_state, ' ');
		rtf_state.need_delimitor = FALSE;
	    }
	    if (c >= 128)
		rtf_putc_2digit_hex(&rtf_state, c);
	    else
		rtf_putc(&rtf_state, c);
	}
	if (c == ' ')
	    rtf_newline_check(&rtf_state);
	pos0 += 1;
    }
    while (--rtf_state.sp >= 0)
	style_end(&rtf_state);
    rtf_write_end(&rtf_state);
    psio_flush(fp);
    assert(slot0 == slot1);

    return rtf_state.nchars;
}

int
JotText_WriteRtf(JotText *text, int pos0, int length, int fd)
{
    int	    nbytes;
    PSFILE  *psf;

    if ((psf = psio_fdopen(fd, "w")) == NULL)
	return -1;

    nbytes = Jot_write_rtf(text, pos0, length, psf);
    psf->file = -1;
    psio_close(psf);
    return nbytes;
}

static struct rtf_group *
rtf_push(rtf_io_state *state, int type)
{
    struct rtf_group	*grp;

    grp = &state->group_stack[++state->sp];
    grp->handler = grp[-1].handler;
    grp->type = type;

    return grp;
}

static void
rtf_pop(rtf_io_state *state)
{
    state->sp -= 1;
}

static ControlWord *
name_to_cw(char *name)
{
    int	i, len;

    len = strlen(name);
    for (i = 0; cw_table[i].name != 0; i++) {
	if (strncmp(cw_table[i].name, name, len) == 0 &&
	    cw_table[i].name[len] == '\0')
	    return &cw_table[i];
    }
    return 0;
}

static ControlWord *
read_control_word(rtf_io_state *state, int *parameter)
{
    ControlWord	*word;
    char	wordbuf[256], *wp = wordbuf;
    int		c, param, sign;

    while ((c = psio_getc(state->fp)) != EOF) {
	if (!isalpha(c))
	    break;
	*wp++ = c;
    }
    *wp = 0;
    if (wp == wordbuf) {
	psio_ungetc(c, state->fp);
	return 0;
    }

    word = name_to_cw(wordbuf);
    if (word == 0)
	word = &rtf_unknown_control_word;
    *parameter = UNSPECIFIED;

    param = 0;
    sign = 1;
    if (c == '-') {
	sign = -1;
	c = psio_getc(state->fp);
    } else if (!isdigit(c)) {
	if (c != ' ')
	    psio_ungetc(c, state->fp);
	return word;
    }
    do {
	param = param * 10 + c - '0';
	c = psio_getc(state->fp);
    } while (isdigit(c));

    *parameter = param * sign;
    if (c != ' ')
	psio_ungetc(c, state->fp);

    return word;
}



static void
rtf_stylesheet_begin(rtf_io_state *state)
{
    style_number = 0;
    current_ruler = JotRuler_New();
    state->name_index = 0;
}


static void
rtf_stylesheet_end(rtf_io_state *state)
{
    if (current_ruler != 0) {
	table_set(&state->stylesheet, style_number, (int) current_ruler);
	current_ruler = 0;
    }
}


static void
rtf_stylesheet_char_input(rtf_io_state *state, int c)
{
    if (c == ';') {
	state->name[state->name_index] = '\0';
	Jot_ruler_setname(current_ruler, state->name);
    } else
	state->name[state->name_index++] = c;
}


static void
rtf_null_cw(rtf_io_state *state, ControlWord *word, int parameter)
{
}

static void
rtf_null_begin(rtf_io_state *state)
{
}

static void
rtf_null_end(rtf_io_state *state)
{
}

static void
rtf_null_char_input(rtf_io_state *state, int c)
{
}


static void
rtf_color_cw(rtf_io_state *state, ControlWord *word, int parameter)
{
    switch (word->word) {
    case KWD_RED:
	rtf_red = parameter;
	break;

    case KWD_GREEN:
	rtf_green = parameter;
	break;

    case KWD_BLUE:
	rtf_blue = parameter;
	break;

    default:
	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"Unexpected keyword for colortbl: %s\n"), word->name);
	break;
    }
}


static void
rtf_color_char_input(rtf_io_state *state, int c)
{
    if (c == ';') {
	table_set(&state->colortbl, rtf_color_number,
		  (int) JotColor_New(rtf_red, rtf_green, rtf_blue));
	rtf_color_number += 1;
    } else
	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"'%c' is not expected in a colortbl definition.\n"), c);
}



static void
rtf_font_cw(rtf_io_state *state, ControlWord *word, int parameter)
{
    switch (word->word) {
    case KWD_F:
	rtf_font_number = parameter;
	break;
    }
}


static void
rtf_font_char_input(rtf_io_state *state, int c)
{
    if (c == ';') {
	JotFont	*ff;

	state->name[state->name_index] = '\0';
	ff = JotFont_New(state->name);
	if (ff == 0)
	    fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"libjot: can't find font family %s\n"), state->name);
	table_set(&state->fonttbl, rtf_font_number, (int) ff);
	state->name_index = 0;
	rtf_font_number = 0;
    } else
	state->name[state->name_index++] = c;
}


static void
rtf_action_cw(rtf_io_state *state, ControlWord *word, int parameter)
{
    rtf_handler	*handler;

    handler = state->group_stack[state->sp].handler;
    handler->control_word(state, word, parameter);
}

static void
rtf_action_begin(rtf_io_state *state)
{
    struct rtf_group	*grp;
    rtf_handler		*handler;

    grp = rtf_push(state, GROUP_MARKER);
    handler = state->group_stack[state->sp].handler;
    handler->group_begin(state);
}


static void
rtf_action_end(rtf_io_state *state)
{
    rtf_handler	*handler;

    handler = state->group_stack[state->sp].handler;
    handler->group_end(state);
    rtf_pop(state);
}

static void
rtf_action_char_input(rtf_io_state *state, int c)
{
    rtf_handler	*handler;

    handler = state->group_stack[state->sp].handler;
    handler->char_input(state, c);
}


static void
rtf_toplevel_char_input(rtf_io_state *state, int c)
{
    state->starting_ruler = 0;
    Bytestring_InsertChar(state->bs, state->pos, c);
    state->pos += 1;
}

static void rtf_insert_pending(rtf_io_state *state);


static void
rtf_begin_styleref(rtf_io_state *state, int which, int value)
{
    struct rtf_group	*grp;
    int			sp, modvalue;

    /* First check to see if we're defining a ruler (that is, no
       document text since the last ruler was inserted).  If we
       are defining a ruler and this parameter modification is
       also defined in the ruler, then don't bother with this. */

    if (state->starting_ruler != 0 &&
	Jot_ruler_hasmod(state->starting_ruler, which, &modvalue) &&
	modvalue == value)
	return;

    sp = state->sp;
    while (sp >= 0 &&
	   (grp = &state->group_stack[sp])->type >= STYLEREF) {
	/* if this is the same parameter, terminate the current
	   styleref and start the new one. */
	if (grp->type == STYLEREF && grp->mod.which == which) {
	    Jot_style_apply(state->text, grp->position,
			    state->pos - grp->position, &grp->mod);
	    if (sp == state->sp)
		rtf_pop(state);
	    else
		grp->type = APPLIED_STYLEREF;
	    break;
	}
	sp -= 1;
    }

    grp = rtf_push(state, STYLEREF);
    grp->position = state->pos;
    grp->mod.which = which;
    grp->mod.value = value;
}




/* Close off all the pending stylerefs, and apply them! */
static void
rtf_toplevel_end(rtf_io_state *state)
{
    struct rtf_group	*grp;

    rtf_insert_pending(state);
    while (state->sp >= 0 &&
	   (grp = &state->group_stack[state->sp])->type >= STYLEREF) {
	if (grp->type == STYLEREF)
	    Jot_style_apply(state->text, grp->position,
			    state->pos - grp->position, &grp->mod);
	rtf_pop(state);
    }
}


static void
rtf_toplevel_begin(rtf_io_state *state)
{
    state->starting_ruler = 0;
}

static boolean
rtf_read_begin(rtf_io_state *state)
{
    ControlWord		*word;
    struct rtf_group	*grp;
    int			parameter;

    if (psio_getc(state->fp) != '{' || psio_getc(state->fp) != '\\')
	return FALSE;
    word = read_control_word(state, &parameter);
    grp = rtf_push(state, TOP_LEVEL);
    grp->handler = &toplevel_handler;
    return (word != 0 && word->word == KWD_RTF && parameter <= 1);
}


static void
rtf_insert_pending(rtf_io_state *rs)
{
    JotStyle_BytesInserted(rs->text, rs->pos0, rs->pos - rs->pos0);
    JotText_UndoBytesInserted(rs->text, rs->pos0, rs->pos - rs->pos0);
    JotSpan_BytesInserted(rs->text->spans, rs->pos0, rs->pos - rs->pos0);
    rs->pos0 = rs->pos;
}

int
read_2digit_hex(PSFILE *fp)
{
    int	count = 2;
    int	value = 0;

    while (--count >= 0) {
	int c;

	value <<= 4;
	c = psio_getc(fp);
	if (isdigit(c))
	    value += (c - '0');
	else if (isalpha(c)) {
	    if (isupper(c))
		c = tolower(c);
	    if (value > 'f')
		value = 'f';
	    value += 10 + (c - 'a');
	}
    }
    assert(value >= 0 && value < 256);
    return value;
}


int
Jot_read_rtf(JotText *text, int pos, PSFILE *fp)
{
    rtf_io_state	    rtf_state;
    struct rtf_group	    *rtf_group;
    ControlWord		    *cword;
    int			    c, original_pos, parameter;

    rtf_state.sp = -1;
    original_pos = rtf_state.pos = rtf_state.pos0 = pos;
    rtf_state.text = text;
    rtf_state.bs = text->data;
    rtf_state.fp = fp;
    if (!rtf_read_begin(&rtf_state))
	return -1;
    text->in_rtf_read = TRUE;
    JotText_UndoBegin(text);
    while (rtf_state.sp >= 0) {
	if ((c = psio_getc(fp)) == EOF)
	    break;
	switch (c) {
	case '\n':
	    continue;

	case '{':
	    rtf_action_begin(&rtf_state);
	    break;

	case '}':
	    rtf_action_end(&rtf_state);
	    break;

	case '\\':
	    if ((cword = read_control_word(&rtf_state, &parameter)) != 0) {
		rtf_action_cw(&rtf_state, cword, parameter);
		continue;
	    }
	    c = psio_getc(fp);
	    if (c == '\'')
		c = read_2digit_hex(fp);
	    /* Fall into ... */

	default:
	    rtf_action_char_input(&rtf_state, c);
	    break;
	}
    }
    if (rtf_state.sp >= 0)
	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"[libjot: unexpected EOF while reading rtf - sp = %d]\n"), rtf_state.sp);
    rtf_insert_pending(&rtf_state);

    text->in_rtf_read = FALSE;
    JotText_UndoEnd(text);
    JotText_Modify(text);
    return pos - original_pos;
}


int
JotText_ReadRtf(JotText *text, int pos, int fd)
{
    PSFILE  *psf;
    int	    nbytes;

    if ((psf = psio_fdopen(fd, "r")) == NULL)
	return -1;
    nbytes = Jot_read_rtf(text, pos, psf);
    psf->file = -1;
    psio_close(psf);

    return nbytes;
}

int
JotText_ReadRtfFromString(JotText *text, int pos, char *str)
{
    PSFILE  *psf;
    int	    nbytes;

    if ((psf = psio_sopen((unsigned char *) str, strlen(str), "r")) == NULL)
	return -1;
    nbytes = Jot_read_rtf(text, pos, psf);
    psio_close(psf);

    return nbytes;
}



/* This is called when a control_word is encountered while defining
   the stylesheet. */
static void
rtf_stylesheet_cw(rtf_io_state *state, ControlWord *word,
		  int parameter)
{
    assert(current_ruler != 0);
    switch (word->word) {
    case KWD_SBASEDON:
    case KWD_SNEXT:
	{
	    JotRuler	*other_ruler;

	    /* If the ruler we're referencing is the same as the one
	       we're defining (but it isn't in the table yet), then
	       use that one.  Otherwise, look it up in the table. */

	    if (parameter == style_number)
		other_ruler = current_ruler;
	    else
		other_ruler = (JotRuler *) table_ref(&state->stylesheet,
						     parameter);
	    if (word->word == KWD_SBASEDON)
		JotRuler_SetBasedOn(current_ruler, other_ruler);
	    else {
		if (parameter != 222)
		    JotRuler_SetFollowing(current_ruler, other_ruler);
	    }
	    break;
	}

    case KWD_S:
	style_number = parameter;
	break;

    case KWD_QL:
    case KWD_QR:
    case KWD_QJ:
    case KWD_QC:
	JotRuler_SetParameters(current_ruler, Jot_LINE_STYLE,
			       (int) word->word, Jot_NULL_PARAMETER);
	break;

    case KWD_FI:
    case KWD_LI:
    case KWD_RI:
    case KWD_SB:
    case KWD_SA:
    case KWD_SL:
	JotRuler_SetParameters(current_ruler, (int) word->word,
			       twips_to_points(parameter),
			       Jot_NULL_PARAMETER);
	break;

    case KWD_B:
    case KWD_I:
    case KWD_UL:
    case KWD_STRIKE:
	JotRuler_SetParameters(current_ruler, (int) word->word,
			       (parameter == 0) ? FALSE : TRUE,
			       Jot_NULL_PARAMETER);
	break;

    case KWD_F:
	JotRuler_SetParameters(current_ruler, (int) word->word,
			       (JotFont *) table_ref(&state->fonttbl, parameter),
			       Jot_NULL_PARAMETER);
	break;

    case KWD_FS:
	JotRuler_SetParameters(current_ruler,
			       (int) word->word,
			       parameter / 2,	/* halfpoints_to_points(parameter), */
			       Jot_NULL_PARAMETER);
	break;
    case KWD_UP:
    case KWD_DN:
	JotRuler_SetParameters(current_ruler,
			       Jot_BASELINE_OFFSET,
			       (parameter / 2)	/* halfpoints_to_points(parameter) */
			       * (word->word == KWD_DN ? -1 : 1),
			       Jot_NULL_PARAMETER);
	break;
    }
}


static void
rtf_toplevel_cw(rtf_io_state *state, ControlWord *word, int parameter)
{
    extern JotRuler *Jot_pard_ruler;

    if (word->sync_text)
	rtf_insert_pending(state);

    switch (word->word) {
    /* Destinations first. */
    case KWD_STYLESHEET:
	state->group_stack[state->sp].handler = &ss_handler;
	break;

    case KWD_FONTTBL:
	state->name_index = 0;
	rtf_font_number = 0;
	state->group_stack[state->sp].handler = &font_handler;
	break;

    case KWD_COLORTBL:
	rtf_red = rtf_green = rtf_blue = rtf_color_number = 0;
	state->group_stack[state->sp].handler = &color_handler;
	break;

    case KWD_FOOTNOTE:
    case KWD_INFO:
	state->group_stack[state->sp].handler = &null_handler;
	break;

    /* now the rest of the control words that affect formatting */
    case KWD_PAR:
	rtf_toplevel_char_input(state, '\n');
	break;

    case KWD_PAGE:
	rtf_toplevel_char_input(state, '\f');
	break;

    case KWD_TAB:
	rtf_toplevel_char_input(state, '\t');
	break;

    case KWD_PARD:
	/* Close off any open stylerefs. */
	rtf_toplevel_end(state);

	/* Insert a default ruler which brings us back to the default
	   state, and then if there is an actual style specification
	   coming up (see below), that JotRuler_Insert will override
	   this one. */
	JotRuler_Insert(state->text, Jot_pard_ruler, state->pos);
	break;

    case KWD_S:
	{
	    JotRuler	*ruler;

	    ruler = (JotRuler *) table_ref(&state->stylesheet, parameter);
	    assert(ruler != 0);
	    state->starting_ruler = ruler;
	    JotRuler_Insert(state->text, ruler, state->pos);
	    break;
	}

    case KWD_QL:
    case KWD_QR:
    case KWD_QJ:
    case KWD_QC:
/*	rtf_begin_styleref(state, Jot_LINE_STYLE, (int) word->word); */
	break;

    case KWD_FI:
    case KWD_LI:
    case KWD_RI:
    case KWD_SB:
    case KWD_SA:
    case KWD_SL:
	break;

    case KWD_B:
    case KWD_I:
    case KWD_UL:
    case KWD_STRIKE:
	rtf_begin_styleref(state, (int) word->word,
			   (parameter == 0) ? FALSE : TRUE);
	break;

    case KWD_F:
	rtf_begin_styleref(state, Jot_FONT,
			   (int) table_ref(&state->fonttbl, parameter));
	break;

    case KWD_CF:
	rtf_begin_styleref(state, Jot_FG_COLOR,
			   (int) table_ref(&state->colortbl, parameter));
	break;

    case KWD_FS:
	rtf_begin_styleref(state,
			   Jot_FONT_SIZE,
			   parameter / 2	/* halfpoints_to_points(parameter) */
			   );
	break;

    case KWD_UP:
    case KWD_DN:
	rtf_begin_styleref(state,
			   Jot_BASELINE_OFFSET,
			   (parameter / 2)	/* halfpoints_to_points(parameter) */
			   * (word->word == KWD_DN ? -1 : 1));
	break;
    }
}


