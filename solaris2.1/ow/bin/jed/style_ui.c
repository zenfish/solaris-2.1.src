/*
 *	@(#)style_ui.c 1.8 92/09/01 Copyright 1990-91 Sun Microsystems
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

#include "buffer.h"
#include "other_cps.h"

static void set_font_popup_from_caret();

void
maybe_apply_style(int which, int value)
{
    JotSpan *span;

    span = JotSelection_Span(current_buffer->text, Jot_PRIMARY);
    if (span == 0)
	return;
    if (JotSpan_Length(span) > 0)
	JotStyle_SetParameters(span, which, value, Jot_NULL_PARAMETER);
}

static void
bold_style()
{
    maybe_apply_style(Jot_BOLD, TRUE);
}

static void
italic_style()
{
    maybe_apply_style(Jot_ITALIC, TRUE);
}

static void
underline_style()
{
    maybe_apply_style(Jot_UNDERLINE, TRUE);
}

static void
strikethru_style()
{
    maybe_apply_style(Jot_STRIKETHRU, TRUE);
}

/* Rulers! */
static void
apply_ruler(JotRuler *r)
{
    JotText *t;

    t = JotView_Text(The_View);
    JotRuler_Insert(t, r, JotText_Caret(t));
}

extern void list_ruler_refs();

static void
list_rulers()
{
    list_ruler_refs(The_View->text);
}

typedef struct ruler {
    JotRuler		*ruler;
    struct ruler	*next;
} Ruler;

static Ruler	*first_ruler = 0;

static void
add_ruler(JotRuler *r)
{
    Ruler   *rn;

    for (rn = first_ruler; rn != 0; rn = rn->next) {
	if (rn->ruler == r)
	    return;
	if (strcmp(rn->ruler->name, r->name) == 0)
	    return;
    }
    rn = (Ruler *) malloc(sizeof (Ruler));
    rn->next = first_ruler;
    rn->ruler = r;
    first_ruler = rn;
}

static void
find_rulers_in_text(JotText *t)
{
    JotRuler	*ruler;
    JotSpan	*sp;
    int		pos, limit;

    pos = 0;
    limit = JotText_Characters(t);
    sp = JotSpan_New(t, 0, 0);
    while (pos < limit && (ruler = JotRuler_RulerAt(t, pos)) != 0) {
	add_ruler(ruler);
	JotRuler_Span(t, pos, sp);
	pos = JotSpan_Position(sp) + JotSpan_Length(sp) + 1;
    }
    JotSpan_Free(sp);
}

void
set_ruler_popup(int which)
{
    Ruler   *rn;
    char    *name;
    int	    mleft, mright, mtop, mbottom, i;
    int	    left_indent, right_indent, first_indent, line_style;
    JotRuler	*ruler;

    find_rulers_in_text(JotView_Text(The_View));
    if (first_ruler == 0)
	return;
    ruler = 0;
    cps_exec("[");
    for (i = 0, rn = first_ruler; rn != 0; rn = rn->next) {
	if (i++ == which)
	    ruler = rn->ruler;
	JotRuler_GetParameters(rn->ruler, JotView_Text(The_View),
			       Jot_RULER_NAME, &name,
			       Jot_NULL_PARAMETER);
	cps_string(name);
    }
    cps_exec("]");
    cps_int(which);
    JotView_Margins(The_View, &mleft, &mright, &mtop, &mbottom);
    JotRuler_GetParameters(ruler, JotView_Text(The_View),
			   Jot_LEFT_INDENT, &left_indent,
			   Jot_RIGHT_INDENT, &right_indent,
			   Jot_FIRST_INDENT, &first_indent,
			   Jot_LINE_STYLE, &line_style,
			   Jot_NULL_PARAMETER);
    cps_int(left_indent);
    cps_int((int) (8.5 * 72) - right_indent);
    cps_int(left_indent + first_indent);
    cps_int(line_style - Jot_JUSTIFY);
    cps_exec("set_ruler_popup");
}

static boolean	ruler_popup_visible = FALSE;

void
toggle_ruler_open(int tag, caddr_t value)
{
    ruler_popup_visible = wire_ReadInt() != 0;
}

static int
ruler_at_caret()
{
    JotText	*text;
    JotRuler	*ruler;
    Ruler	*r;
    int		i;

    text = JotView_Text(The_View);
    find_rulers_in_text(text);
    ruler = JotRuler_RulerAt(text, JotText_Caret(text));
    for (i = 0, r = first_ruler; r != 0; r = r->next, i++)
	if (r->ruler == ruler)
	    return i;
    return 0;
}

static void
ruler_style_popup()
{
    static boolean  beenhere = FALSE;

    if (!beenhere) {
	int	tags = wire_AllocateTags(1);    /* open */
	char	buf[128];

	wire_RegisterTag(tags, toggle_ruler_open, (caddr_t) 0);
	sprintf(buf, "%d Jed_init_ruler_popup", tags);
	cps_exec(buf);
	beenhere = TRUE;
    }
    set_ruler_popup(ruler_at_caret());
    cps_exec("/pin RulerPopup send /open RulerPopup send /totop RulerPopup send");
}

/* Current settings of the font style popup. */
static struct info {
    JotFont	*ff;
    int		bold, italic, underline, strikethru, fontsize;
    JotColor    *color;
} last;

boolean
color_diff(JotColor *c1, JotColor *c2)
{
    if (c1 == 0 || c2 == 0)
	return TRUE;
    return (abs(JotColor_Red(c1) - JotColor_Red(c2)) +
	    abs(JotColor_Green(c1) - JotColor_Green(c2)) +
	    abs(JotColor_Blue(c1) - JotColor_Blue(c2))) > 4;
}

static void
apply_changes(struct info *new, boolean apply_differences)
{
    if (!apply_differences || (new->ff != last.ff))
	maybe_apply_style(Jot_FONT, (int) new->ff);
    if (!apply_differences || (new->bold != last.bold))
	maybe_apply_style(Jot_BOLD, new->bold);
    if (!apply_differences || (new->italic != last.italic))
	maybe_apply_style(Jot_ITALIC, new->italic);
    if (!apply_differences || (new->underline != last.underline))
	maybe_apply_style(Jot_UNDERLINE, new->underline);
    if (!apply_differences || (new->strikethru != last.strikethru))
	maybe_apply_style(Jot_STRIKETHRU, new->strikethru);
    if (!apply_differences || (new->fontsize != last.fontsize))
	maybe_apply_style(Jot_FONT_SIZE, new->fontsize);
    if (!apply_differences || (new->color != last.color && color_diff(new->color, last.color)))
	maybe_apply_style(Jot_FG_COLOR, (int) new->color);
}

static void
apply_font_style(int tag, caddr_t arg)
{
    char	familyname[128], facecode[64];
    int		fontsize, r, g, b;
    boolean	underline;
    JotFont	*ff;
    JotColor    *c;
    struct info	new;
    int		differences_only;

    JotText_UndoBegin(JotView_Text(The_View));

    differences_only = wire_ReadInt();
    wire_ReadString(familyname);
    new.ff = JotFont_New(familyname);
    new.fontsize = wire_ReadInt();
    wire_ReadString(facecode);
    new.bold = strchr(facecode, 'B') != 0;
    new.italic = strchr(facecode, 'I') != 0;
    new.underline = wire_ReadInt() != 0;
    new.strikethru = wire_ReadInt() != 0;
    r = wire_ReadInt();
    g = wire_ReadInt();
    b = wire_ReadInt();
    new.color = JotColor_New(r, g, b);
    apply_changes(&new, differences_only);
    if (!differences_only)
	last = new;
    JotText_UndoEnd(JotView_Text(The_View));
}

static void
set_font_popup_from_caret()
{
    JotText	*text;
    struct info	new;

    text = JotView_Text(The_View);
    JotStyle_GetParameters(text, JotText_Caret(text),
			   Jot_FONT, &new.ff,
			   Jot_BOLD, &new.bold,
			   Jot_ITALIC, &new.italic,
			   Jot_UNDERLINE, &new.underline,
			   Jot_STRIKETHRU, &new.strikethru,
			   Jot_FONT_SIZE, &new.fontsize,
			   Jot_FG_COLOR, &new.color,
			   Jot_NULL_PARAMETER);
    if (TRUE || last.ff != new.ff || last.bold != new.bold ||
	last.italic != new.italic || last.underline != new.underline ||
	last.strikethru != new.strikethru ||
	last.fontsize != new.fontsize || last.color != new.color) {
	cps_string(JotFont_Name(new.ff));
	cps_bool(new.bold);
	cps_bool(new.italic);
	cps_bool(new.underline);
	cps_bool(new.strikethru);
	cps_int(new.fontsize);
	cps_int(JotColor_Red(new.color));
	cps_int(JotColor_Green(new.color));
	cps_int(JotColor_Blue(new.color));
	cps_exec("Jed_set_font_popup");
	last = new;
    }
}

void
reset_font_styles(int tag, caddr_t value)
{
    set_font_popup_from_caret();
}

static boolean	font_popup_visible = FALSE;

void
toggle_open(int tag, caddr_t value)
{
    font_popup_visible = wire_ReadInt() != 0;
}

static void
font_style_popup()
{
    static boolean  beenhere = FALSE;

    if (!beenhere) {
	int	tags = wire_AllocateTags(3);    /* apply, reset, open */
	char	buf[128];

	wire_RegisterTag(tags, apply_font_style, (caddr_t) 0);
	wire_RegisterTag(tags + 1, reset_font_styles, (caddr_t) 0);
	wire_RegisterTag(tags + 2, toggle_open, (caddr_t) 0);
	sprintf(buf, "%d %d %d Jed_create_font_popup", tags, tags + 1, tags + 2);
	cps_exec(buf);
	beenhere = TRUE;
    }
    set_font_popup_from_caret();
    cps_exec("/pin FontPopup send /open FontPopup send /totop FontPopup send");
}

void
list_styles()
{
    Jot_print_styles(The_View->text);
}

void
write_attributed_text()
{
    JotSpan *span;
    int	    fd;

    span = JotSelection_Span(current_buffer->text, Jot_PRIMARY);
    if (span == 0)
	return;
    JotText_WriteRtf(JotSpan_Text(span), JotSpan_Position(span),
		     JotSpan_Length(span), fd = dup(1));
    close(fd);
}

JotRuler    *r_normal;

void
style_init()
{
    r_normal = JotRuler_New();
    JotRuler_SetParameters(r_normal,
			   Jot_RULER_NAME, "Normal",
			   Jot_NULL_PARAMETER);
    add_ruler(r_normal);
    define_cmd("make-selection-bold", bold_style,
	       "^L^B", (char *) 0);
    define_cmd("make-selection-italic", italic_style,
	       "^L^I", (char *) 0);
    define_cmd("make-selection-underline", underline_style,
	       "^L_", (char *) 0);
    define_cmd("make-selection-strikethru", strikethru_style,
	       "^L-", (char *) 0);

    define_cmd("list-rulers", list_rulers, "^X^L", (char *) 0);
    define_cmd("list-styles", list_styles, "^L^P", (char *) 0);
    define_cmd("font-style-popup", font_style_popup, (char *) 0);
    define_cmd("ruler-style-popup", ruler_style_popup, (char *) 0);
    define_cmd("write-attributed-text", write_attributed_text, "^X^A", (char *) 0);
}
