/*
 *	@(#)menu_cmds.c 1.26 92/09/01 Copyright 1990-91 Sun Microsystems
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
#include <locale.h>
#include "buffer.h"
#include "keymap.h"
#include "utils.h"
#include "other_cps.h"
#include "popups_cps.h"

static struct menu_entry {
    char    *menu_name;
    char    *builtin_name;
} menu_cmds[] = {
    "Load File...", "load-file",
    "Save Current File", "save-current-file",
    "Store as New File...", "write-file",
    "Include File...", "insert-file",
    "Empty Document", "empty-buffer",

    "Select Line at Number...", "select-line-at-number",
    "What Line Number?", "display-position",
    "Show Caret at Top", "show-caret-at-top",
    "Make View 8.5 x 11", "make-view-8.5-by-11",

    "Wrap at Word", "wrap-at-word",
    "Wrap at Character", "wrap-at-character",
    "Clip Lines", "clip-lines",

    "Last Change", "undo",
    "All Changes", "undo-all",
    "Redo", "redo",
    "Again", "repeat-last-sequence",
    "Copy", "copy-selection",
    "Cut", "cut-selection",
    "Paste", "paste-selection",

    "Left Justify", "left-justify-lines",
    "Right Justify", "right-justify-lines",
    "Full Justify", "full-justify-lines",
    "Center", "center-lines",

    "Page Preview", "preview-pages",
    "Print...", "print",

    "Font Attributes...", "font-style-popup",
    "Ruler Attributes...", "ruler-style-popup",

    "Quit", "quit-jed",
    "About Jed...", "about-jed-popup",
    0
};

void
menu_cmd_exec()
{
    struct menu_entry	*me;
    object		*cmd;
    char		menu_name[256], *cmd_name;
    int			i;

    wire_ReadString(menu_name);
    cmd_name = 0;
    for (i = 0; menu_cmds[i].menu_name != 0; i++)
	if (strcmp(menu_name, gettext(menu_cmds[i].menu_name)) == 0) {
	    cmd_name = gettext(menu_cmds[i].builtin_name);
	    break;
	}
    if (cmd_name == 0) {
	fprintf(stderr, gettext("jed: unknown menu command: %s\n"), menu_name);
	return;
    }	    
    cmd = object_find(cmd_name);
    if (cmd == 0)
	fprintf(stderr, gettext("jed: unknown command: %s\n"), cmd_name);
    else
	exec_object(cmd);
}

void
insert_file()
{
    map_popup("IncludePopup");
}

void
empty_buffer()
{
    if (Buffer_Modified(current_buffer))
	if (!ask_yes_no(gettext("\nBuffer is modified.  Do you really want to empty the document?")))
	    error();
    Buffer_Clear(current_buffer);
    Buffer_SetFileName(current_buffer, NULL);
    Buffer_UnModified(current_buffer);
}

void
select_line_at_number()
{
    char    *lineno;
    Buffer  *b = current_buffer;

    lineno = JotSelection_Contents(b->text, Jot_PRIMARY);
    if (lineno != 0) {
	int n, pos;

	if (!isdigit(*lineno))
	    signal_warning(gettext("Please select a number."));
	n = atoi(lineno);
	free(lineno);
	pos = JotText_ScanCharacter(b->text, 0, '\n', n - 1);
	JotText_SetCaret(b->text, pos + 1);
	Buffer_CaretVisible(b);
    }
}

void
display_position()
{
    JotText *t;
    int	    targetpos, pos, linenum;

    t = current_buffer->text;
    targetpos = JotText_Caret(t);
    pos = -1;
    linenum = 0;
    do {
	linenum += 1;
	pos = JotText_ScanCharacter(t, pos + 1, '\n', 1);
	if (pos < 0)
	    break;
    } while (pos < targetpos);
    signal_warning(gettext("Caret is displayed on line %d, position %d."),
		   linenum, targetpos);
}

void
show_caret_at_top()
{
    JotView_ScrollAbsolute(The_View, JotText_Caret(JotView_Text(The_View)),
			   JotView_LinePosition(The_View, 1));
}

static void
setlinestyle(JotView *v, int style)
{
    JotRuler	*ruler;

    ruler = JotText_DefaultRuler(current_buffer->text);
    JotRuler_SetParameters(ruler, Jot_LINE_STYLE, style,
			   Jot_NULL_PARAMETER);
    JotText_SetDefaultRuler(current_buffer->text, ruler);
}

void
wrap_at_word()
{
    setlinestyle(The_View, Jot_LEFT_ALIGN);
}

void
wrap_at_character()
{
    setlinestyle(The_View, Jot_CHARACTER_WRAP);
}

void
clip_lines()
{
    setlinestyle(The_View, Jot_CHARACTER_CLIP);
}

void
undo_all()
{
    while (JotText_Undo(current_buffer->text))
	;
    Buffer_CaretVisible(current_buffer);
}

void
full_justify_lines()
{
    setlinestyle(The_View, Jot_JUSTIFY);
}

void
center_lines()
{
    setlinestyle(The_View, Jot_CENTER);
}

void
right_justify_lines()
{
    setlinestyle(The_View, Jot_RIGHT_ALIGN);
}

void
quit_jed()
{
    if (Buffer_Modified(current_buffer))
	if (!ask_yes_no(gettext("\nBuffer is modified.  Quitting will erase those changes.  Do you really want to do this?")))
	    error();
    Buffer_CleanUp(current_buffer);
    exit(0);
}

void
DnDload()
{
    char    filename[256], host[256];

    wire_ReadString(filename);
    wire_ReadString(host);
    printf("Loading %s from host %s.\n", filename, host);
    Buffer_LoadFile(current_buffer, filename);
}

void
copy_selection()
{
    if (JotSelection_Span(current_buffer->text, Jot_PRIMARY) != 0)
	cps_exec("{createevent /selectioncopy ClassUI send} fork pop");
}

void
paste_selection()
{
    cps_exec("{createevent /selectionpaste ClassUI send} fork pop");
}

void
cut_selection()
{
    if (JotSelection_Span(current_buffer->text, Jot_PRIMARY) != 0)
	cps_exec("{createevent /selectioncut ClassUI send} fork pop");
}

void
make_view_printer_sized()
{
    int	left, right, top, bottom;

    JotView_Margins(The_View, &left, &right, &top, &bottom);
    cps_change_view_size(JotView_Canvas(The_View),
			 ((int) (7.5 * 72) + (left + right)),
			 (10 * 72) + (top + bottom));
}

/* Code to handle the "About Jed..." popup. */

#include "jed.6.h"

static JotView  *view = 0;
static JotText  *text = 0;

void
init_about_popup()
{
    text = JotText_New(1024);
    view = JotView_New(text, TRUE);
    JotText_ReadRtfFromString(text, 0, helptext);
    JotText_SetCaret(text, 0);
    cps_build_about_popup("about_popup", "About Jed", JotView_Canvas(view));
}

void
map_about_popup()
{
    static boolean beenhere = FALSE;

    if (!beenhere) {
	init_about_popup();
	beenhere = TRUE;
    }
    cps_open("about_popup");
}

menu_cmds_init()
{
    int	i, tag;

    tag = wire_AllocateTags(1);
    wire_RegisterTag(tag, menu_cmd_exec, NULL);
    ps_set_menu_tag(tag);

    define_cmd("insert-file", insert_file, (char *) 0);
    define_cmd("empty-buffer", empty_buffer, (char *) 0);
    define_cmd("select-line-at-number", select_line_at_number, (char *) 0);
    define_cmd("display-position", display_position, "^X=", (char *) 0);
    define_cmd("show-caret-at-top", show_caret_at_top, (char *) 0);
    define_cmd("undo-all", undo_all, (char *) 0);
    define_cmd("wrap-at-word", wrap_at_word, (char *) 0);
    define_cmd("wrap-at-character", wrap_at_character, (char *) 0);
    define_cmd("left-justify-lines", wrap_at_word, (char *) 0);
    define_cmd("right-justify-lines", right_justify_lines, (char *) 0);
    define_cmd("full-justify-lines", full_justify_lines, (char *) 0);
    define_cmd("center-lines", center_lines, (char *) 0);
    define_cmd("clip-lines", clip_lines, (char *) 0);
    define_cmd("quit-jed", quit_jed, "^X^C", "^X^Z", (char *) 0);
    define_cmd("copy-selection", copy_selection, (char *) 0);
    define_cmd("paste-selection", paste_selection, (char *) 0);
    define_cmd("cut-selection", cut_selection, (char *) 0);
    define_cmd("make-view-8.5-by-11", make_view_printer_sized, (char *) 0);
    define_cmd("about-jed-popup", map_about_popup, "^[?", "^X?", (char *) 0);
}
	
