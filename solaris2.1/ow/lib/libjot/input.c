/*
 *	@(#)input.c 1.54 92/07/13 Copyright 1990-91 Sun Microsystems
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

#include "assert.h"
#include <wire/wire.h>
#include <jot/jot.h>
#include "psinter.h"
#include "input.h"
#include "jot_private.h"

#if defined(SUNOS41)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#else
#   include <libintl.h>
#endif 


static int damage_tag, kbd_tag, scrollbar_tag, scrollinit_tag,
	    colors_tag, find_tag, undo_tag, mouse_tag,
	    damagestart_tag, reshape_tag, kbd_string_tag,
	    again_tag, valid_tag, kbd_shift_tag,
	    kbd_shift_string_tag;

static void damage_callback(), kbd_callback(),
	    scrollbar_callback(), scrollinit_callback(),
	    colors_callback(), find_callback(), undo_callback(),
	    mouse_callback(), reshape_callback(), kbd_string(),
	    again_callback(), valid_callback();

static struct tag_desc	input_tags[] = {
    "RESHAPE_TAG", &reshape_tag, reshape_callback,
    "DAMAGE_TAG", &damage_tag, damage_callback,
    "KBD_TAG", &kbd_tag, kbd_callback,
    "KBD_STRING_TAG", &kbd_string_tag, kbd_string,
    "KBD_SHIFT_TAG", &kbd_shift_tag, kbd_callback,
    "KBD_SHIFT_STRING_TAG", &kbd_shift_string_tag, kbd_string,
    "SCROLLBAR_TAG", &scrollbar_tag, scrollbar_callback,
    "SCROLLINIT_TAG", &scrollinit_tag, scrollinit_callback,
    "COLORS", &colors_tag, colors_callback,
    "FINDSELECTION", &find_tag, find_callback,
    "UNDO", &undo_tag, undo_callback,
    "MOUSE_EVENT", &mouse_tag, mouse_callback,
    "DAMAGESTART", &damagestart_tag, 0,
    "AGAIN", &again_tag, again_callback,
    "VALID", &valid_tag, valid_callback,
    0
};

/* This is called once ... */

Input_RegisterTags(tagtable)
struct tag_desc	*tagtable;
{
    for (; tagtable->tagname != 0; tagtable++) {
	int	tag;

	tag = *(tagtable->tagvalue) = wire_AllocateTags(1);
	if (tagtable->callback != 0)
	    wire_RegisterTag(tag, tagtable->callback, NULL);
    }
}

/* ... and this is called for each wire. */

Input_DefTags(tagtable)
struct tag_desc	*tagtable;
{
    for (; tagtable->tagname != 0; tagtable++) {
	int	tag;

	tag = *(tagtable->tagvalue);
	cps_deftag(tagtable->tagname, tag);
    }
}

/* These guys have to match the definitions in the jotcanvas on the
   server.  YUCK! */

#define SCROLL_ABSOLUTE	    0
#define SCROLL_LINE	    1
#define SCROLL_PAGE	    2
#define SCROLL_DOCUMENT	    3
#define SCROLL_HERETOTOP    4
#define SCROLL_TOPTOHERE    5

static void
handle_jot_package()
{
    boolean success;
    static int	tag = -1;

    if (tag == -1)
	tag = wire_AllocateTags(1);
    cps_begin_jot_package(LIBMAJOR, LIBMINOR, &success, tag);
    if (success)
	return;
    cps_define_libjot_package();
    cps_begin_jot_package(LIBMAJOR, LIBMINOR, &success, tag);
    if (!success) {
	fprintf(stderr, 
		dgettext (LIBJOT_TEXTDOMAIN,
		"libjot: Error loading libjot.ps.%d.%d\n"), LIBMAJOR, LIBMINOR);
	exit(1);
    }
}

static int  process_event();

void
Jot_Initialize(wire_Wire connection)
{
    static boolean  beenhere = FALSE;

    if (!wire_SetCurrent(connection))
	return;

    Jot_text_WireReopened(connection);
    Jot_font_WireReopened(connection);
    Jot_color_WireReopened(connection);
    Jot_selection_WireReopened(connection);

    if (!beenhere) {
	Input_RegisterTags(input_tags);
	beenhere = TRUE;
    }
    handle_jot_package();
    cps_startup();
    Jot_selection_init();
    Jot_font_init();
    Jot_style_init();
    Input_DefTags(input_tags);
}

static void
reshape_callback(int tag)
{
    Jot_lineinfo	*ln;
    register JotView	*v;
    int			cv, w, h;

    cps_reshape(&cv, &w, &h);
    v = JotView_View(wire_WireToInt(wire_Current()), cv);
    JotView_SetShapeInternal(v, w, h);
    v->sbar_abs = FALSE;
    JotView_DamageView(v);
}

static void
damage_callback()
{
    extern JotView		*current_view;
    register Jot_lineinfo	*ln;
    register JotView		*v;
    int				canvas, ytop, ybottom, w, i;

    w = wire_WireToInt(wire_Current());

    canvas = wire_ReadInt();
    v = JotView_View(w, canvas);
    cps_damagestart(canvas, &ytop, &ybottom, damagestart_tag);
    JotView_HandleDamage(v, ytop, ybottom);
    cps_damageend(canvas);
}

static void
kbd_callback(int tag)
{
    register JotView	*v;
    int			canvas, c, w, shift_state;

    w = wire_WireToInt(wire_Current());
    shift_state = 0;
    canvas = wire_ReadInt();
    if (tag == kbd_shift_tag)
	shift_state = wire_ReadInt();
    c = wire_ReadInt();
    v = JotView_View(w, canvas);
    (*v->controllers.kbd)(v, c);
    if (v->controllers.kbd_shift != 0)
	(*v->controllers.kbd_shift)(v, c, shift_state);
}

static void
kbd_string(int tag)
{
    register JotView	*v;
    int			canvas, c, w, shift_state, len;
    char		string[128], *sp;

    w = wire_WireToInt(wire_Current());
    canvas = wire_ReadInt();
    shift_state = 0;
    if (tag == kbd_shift_string_tag)
	shift_state = wire_ReadInt();
    len = wire_ReadInt();
    sp = wire_ReadString(string);
    v = JotView_View(w, canvas);
    while (--len >= 0) {
	c = *sp++;
	(*v->controllers.kbd)(v, c);
	if (v->controllers.kbd_shift != 0)
	    (*v->controllers.kbd_shift)(v, c, shift_state);
    }
}

int
JotView_LinePosition(v, line)
JotView	*v;
int	line;
{
    if (line >= v->vlines)
	return 0;
    return floorfr(v->lineinfo[line].fs.y);
}

static void
scrollbar_callback()
{
    register JotView	*v;
    int			canvas, motion, w, arg;

    canvas = wire_ReadInt();
    arg = wire_ReadInt();
    motion = wire_ReadInt();
    w = wire_Current();
    v = JotView_View(w, canvas);
    v->sbarwarp = TRUE;
    v->sbar_abs = FALSE;

    switch (motion) {
    case SCROLL_ABSOLUTE:
	JotView_ScrollAbsolute(v, arg, JotView_LinePosition(v, 0));
	v->sbar_abs = TRUE;
	break;

    case SCROLL_LINE:
	(void) JotView_ScrollRelative(v, Jot_LINES, arg);
	break;

    case SCROLL_PAGE:
	JotView_ScrollRelative(v, Jot_PAGES, arg);
	break;

    case SCROLL_DOCUMENT:
	{
	    int	pos;

	    if (arg == -1)
		pos = 0;
	    else
		pos = JotText_Characters(JotView_Text(v));
	    (void) JotView_EnsurePositionVisible(v, pos);
	    break;
	}

    case SCROLL_HERETOTOP:
	JotView_ScrollAbsolute(v, Jot_locate_mouse(v, 0, fixedi(arg), FALSE),
			       JotView_LinePosition(v, 0));
	break;

    case SCROLL_TOPTOHERE:
	JotView_ScrollAbsolute(v, JotSpan_Position(v->top), arg);
	break;

    }
}

static void
scrollinit_callback()
{
    JotView *v;
    int	    canvas, scrolls, w;

    w = wire_WireToInt(wire_Current());

    canvas = wire_ReadInt();
    scrolls = wire_ReadInt();
    v = JotView_View(w, canvas);
    v->scrollable = scrolls;
    v->scrollbar.top = v->scrollbar.bottom = v->scrollbar.size = -1;
}

static JotColor *
read_color()
{
    int	h, s, b;

    h = wire_ReadInt();
    s = wire_ReadInt();
    b = wire_ReadInt();
    return JotColor_New(h, s, b);
}

static void
colors_callback()
{
    JotColor	*c;
    JotView	*v;
    int		cv;

    cv = wire_ReadInt();
    v = JotView_View(wire_Current(), cv);

    v->bgcolor = read_color();	    /* back ground (fill) color */
    if (v->text != 0)
	v->text->defaultinfo.parameters[Jot_BG_COLOR] = (int) v->bgcolor;

    c = read_color();
    if (v->text != 0)
	v->text->defaultinfo.parameters[Jot_FG_COLOR] = (int) c;
    v->xor_pixel = wire_ReadInt();
}

static void
find_callback()
{
    int	    cv, rank, forward;
    JotView *view;
    char    *string;

    cv = wire_ReadInt();
    rank = wire_ReadInt();
    forward = wire_ReadInt();
    view = JotView_View(wire_Current(), cv);

    if (rank != Jot_SECONDARY && view->controllers.find != 0) {
	(*view->controllers.find) (view, rank,
				   forward ? Jot_FORWARD : Jot_BACKWARD);
	return;
    }

    /* If the selection we want is the primary selection, and there
       is no primary selection, OR, there is one by it's 0 length, then
       let's see if there is a shelf selection instead. */
    string = JotSelection_Contents(view->text, rank);
    if ((string == 0 || string[0] == '\0') && rank == Jot_PRIMARY) {
	if (string != 0)
	    free(string);
	string = JotSelection_Contents(view->text, Jot_SHELF);
	rank = Jot_SHELF;
    }
    if (string == 0)
	cps_beep();
    else {
	JotSpan	*span = JotSelection_Span(view->text, rank);
	int	pos;

	if (span != 0)
	    pos = forward ? JotSpan_Position(span) + JotSpan_Length(span) :
		JotSpan_Position(span);
	else
	    pos = JotText_Caret(view->text);

	if (!JotSearch_Find(view->text, pos,
			    forward ? Jot_FORWARD : Jot_BACKWARD, string,
			    FALSE))
	    cps_beep();
	else
	    JotView_EnsurePositionVisible(view, JotText_Caret(view->text));
	free(string);
    }
}

static void
undo_callback()
{
    JotView *v;
    JotText *t;
    int	    cv, maybe_redo;

    cv = wire_ReadInt();
    maybe_redo = wire_ReadInt();
    v = JotView_View(wire_Current(), cv);
    t = JotView_Text(v);

    if (maybe_redo) {
	if (v->controllers.redo != 0) {
	    (*v->controllers.redo)(v);
	    return;
	}
	JotText_Redo(t);
    } else {
	if (v->controllers.undo != 0) {
	    (*v->controllers.undo)(v);
	    return;
	}
	JotText_Undo(t);
    }
    JotView_EnsurePositionVisible(v, JotText_Caret(t));
}

static void
again_callback()
{
    JotView *v;
    int	    cv;

    cv = wire_ReadInt();
    v = JotView_View(wire_Current(), cv);
    if (v->controllers.again != 0)
	(*v->controllers.again)(v);
}

static void
mouse_callback()
{
    JotView *v;
    int	    cv, button, action;
    fixed   x, y;

    cps_mouse_event(&cv, &button, &action, &x, &y);
    v = JotView_View(wire_Current(), cv);
    (*v->controllers.mouse)(v, button, action, Jot_locate_mouse(v, x, y, FALSE));
}

static void
valid_callback()
{
    JotView *v;
    int	    cv, valid;

    cv = wire_ReadInt();
    valid = wire_ReadInt();
    v = JotView_View(wire_Current(), cv);
    v->valid = valid;
}
