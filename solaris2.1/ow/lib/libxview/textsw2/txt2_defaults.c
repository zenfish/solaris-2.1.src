/*
 * txt2_defaults.c		- handle the defaults loaded by text package.
 * 
 * this is a singluar point where all the defaults that are expected for the
 * behaviour of the textsw/ttysw package are loaded from. the entire set are
 * loaded in a single place, at initialization. this replaces the method that
 * is used in the past implementation, where these calls were scattered like
 * seeds in the wind all over god's code..
 */

/*
 * here is some overall documentation of what the defaults are used for:
 * 
 * 
 * "text.maxDocumentSize", deafult 20,000 bytes in memory.  Once this limit is
 * exceeded, the text package will send a notice to the user to tell them
 * that no more insertions are possible.  If the file being editted is saved
 * to a file, or it is a file being editted, then the limit does not apply.
 * 
 * "text.retained", default False If True, retain text windows with server
 * backing store.
 * 
 * 
 * "text.lineBreak", default wrap at word, no good way to specify something else
 * from user's point of view since the code does not use the enum facility
 * for looking up the default.
 * 
 * "text.extrasMenuFilename", default "/usr/lib/.text_extras_menu" can also be
 * set via environment variable EXTRASMENU.  This file is used for the text
 * package's Extras menu.  The commands specified in the extras menu are
 * applied to the contents of the current selection in the textsw window.
 * 
 * "text.enableScrollbar", default True When False, do not put a scrollbar on
 * the text window.
 * 
 * "text.againLimit", default 1, maximum of 500. Number of opperations the again
 * history backlogs for a textsw.
 * 
 * "text.autoIndent", default False When true, begin the next line at the same
 * indentation as the previous line as typing in text.
 * 
 * "text.autoScrollBy", default 1, maximum of 100 Specifies the number of lines
 * to scroll when type-in moves insertion point below the view.
 * 
 * "text.blinkCaret", always False for performance reasons.
 * 
 * "text.confirmOverwrite", default True. When False, do not give user
 * confirmation if a save will overwrite an existing file.
 * 
 * "text.displayControlChars", default True. When False, use an up arrow plus a
 * letter to display the control character instead of the character that is
 * available for the current font.
 * 
 * "keyboard.deleteChar", default Delete. Character used to delete a character.
 * 
 * "keyboard.deleteWord", default ^W. Character used to delete a word.
 * 
 * "keyboard.deleteLine", default ^U. Character used to delete a line.
 * 
 * "text.undoLimit", default 50 maximum of 500. How many opperations to save in
 * the undo history log.  These opperations will be undone when you press the
 * "Undo" key in the textsw.
 * 
 * "text.insertMakesCaretVisible", default If_auto_scroll. Possible values are
 * "If_auto_scroll" and "Always". Controls whether insertion causes
 * repositioning to make inserted text visible.
 * 
 * "text.lineBreak", default Wrap_word. Possible values are Clip, Wrap_char,
 * Wrap_word.  Determines how the textsw treats treats file lines when they
 * are too big to fit on one display line.
 * 
 * "text.margin.bottom", default 0, maximum 50. Specifies the minimum number of
 * lines to maintain between insertion point and bottom of view.  A value of
 * -1 turns auto scrolling off.
 * 
 * "mouse.multiclick.space", default 4, maximum 500. Specifies the maximum
 * number of pixels between successive mouse clicks to still have the clicks
 * considered as a multi-click event.
 * 
 * "openWindows.multiClickTimeout", default 4, maximum 10, minimum 2
 * 
 * "text.storeChangesFile", default True When False, do not change the name of
 * the current file being editted to the name of the file that is stored.
 * The name of the current file is reflected in the titlebar of the textedit
 * frame.
 * 
 * "text.margin.top", default 2, maximum 50. Specifies the minimum number of
 * lines to maintain between the start of the selection and the top of the
 * view.  A value of -1 means defeat normal actions.
 * 
 * "text.margin.left",  default 8, maximum 2,000. Specifies the margin in pixels
 * that the text should maintain between the left hand border of the window
 * and the first character on each line.
 * 
 * "text.margin.right", default 0, maximum 2000. Specifies the margin in pixels
 * that the text should maintain between the right hand border of the window
 * and the last character on each line.
 * 
 * "text.tabWidth", default 8, maximum 50. Specifies the width in characters of
 * the tab character.
 * 
 * "term.boldStyle", default "Invert". Possible values are None, Offset_X,
 * Offset_Y, Offset_X_and_Y, Offset_XY, Offset_X_and_XY, Offset_Y_and_XY,
 * Offset_X_and_Y_and_XY, Invert.
 * 
 * "term.inverseStyle", default "Enable". Possible values are Enable, Disable,
 * Same_as_bold.
 * 
 * "term.underlineStyle", default "Enable" Possible values are Enable, Disable,
 * Same_as_bold.
 * 
 * "font.name" "term.useAlternateTtyswrc", default TRUE When False, do not look
 * for an alternate file is one is not found in the home directory,
 * $HOME/.ttyswrc.
 * 
 * "term.alternateTtyswrc", default $XVIEWHOME/lib/.ttyswrc Specify a complete
 * filename and absolute path of an alternate ttyswrc file.
 * 
 * "text.autoIndent" "text.displayControlChars" "text.insertMakesCaretVisible"
 * 
 * "term.enableEdit", default True. When False, do not keep an editlog of what
 * has been typed into the termsw.  This is set to false automatically when
 * switching from a scrollable termsw to one that is not scrollable.
 */

#include	<xview_private/txt2_impl.h>
#include	<xview/defaults.h>

typedef enum {
    DO_NOT_AUTO_INDENT = 0,
    DO_AUTO_INDENT = 1,
    AUTO_INDENT_SAME_AS_TEXT = 2
} auto_indent_flags;

typedef enum {
    DO_NOT_USE_FONT = 0,
    DO_USE_FONT = 1,
    USE_FONT_SAME_AS_TEXT = 2
} control_chars_use_font_flags;

static Defaults_pairs insert_makes_visible_pairs[] = {
    "If_auto_scroll", (int) TEXTSW_IF_AUTO_SCROLL,
    "Always", (int) TEXTSW_ALWAYS,
    NULL, (int) TEXTSW_IF_AUTO_SCROLL
};


static Defaults_pairs line_break_pairs[] = {
    "Clip", (int) TEXTSW_CLIP,
    "Wrap_char", (int) TEXTSW_WRAP_AT_CHAR,
    "Wrap_word", (int) TEXTSW_WRAP_AT_WORD,
    NULL, (int) TEXTSW_WRAP_AT_WORD
};

#ifdef NOTUSED
static Defaults_pairs insert_makes_visible_pairs2[] = {
    "If_auto_scroll", (int) TEXTSW_IF_AUTO_SCROLL,
    "Always", (int) TEXTSW_ALWAYS,
    "Same_as_for_text", (int) TEXTSW_INSERT_SAME_AS_TEXT,
    NULL, (int) TEXTSW_IF_AUTO_SCROLL
};
#endif /* NOTUSED */

static Defaults_pairs control_chars_use_font_pairs[] = {
    "False", (int) TEXTSW_DO_NOT_USE_FONT,
    "True", (int) TEXTSW_DO_USE_FONT,
    "Same_as_for_text", (int) TEXTSW_USE_FONT_SAME_AS_TEXT,
    NULL, (int) TEXTSW_USE_FONT_SAME_AS_TEXT
};

static Defaults_pairs auto_indent_pairs[] = {
    "False", (int) TEXTSW_DO_NOT_AUTO_INDENT,
    "True", (int) TEXTSW_DO_AUTO_INDENT,
    "Same_as_for_text", (int) TEXTSW_AUTO_INDENT_SAME_AS_TEXT,
    NULL, (int) TEXTSW_AUTO_INDENT_SAME_AS_TEXT
};

static Defaults_pairs bold_style[] = {
    "None", (int) TTYSW_BOLD_NONE,
    "Offset_X", (int) TTYSW_BOLD_OFFSET_X,
    "Offset_Y", (int) TTYSW_BOLD_OFFSET_Y,
    "Offset_X_and_Y", (int) TTYSW_BOLD_OFFSET_X | TTYSW_BOLD_OFFSET_Y,
    "Offset_XY", (int) TTYSW_BOLD_OFFSET_XY,
    "Offset_X_and_XY", (int) TTYSW_BOLD_OFFSET_X | TTYSW_BOLD_OFFSET_XY,
    "Offset_Y_and_XY", (int) TTYSW_BOLD_OFFSET_Y | TTYSW_BOLD_OFFSET_XY,
    "Offset_X_and_Y_and_XY", (int) TTYSW_BOLD_OFFSET_X | TTYSW_BOLD_OFFSET_Y |
    TTYSW_BOLD_OFFSET_XY,
    "Invert", (int) TTYSW_BOLD_INVERT,
    NULL, (int) -1
};

static Defaults_pairs inverse_and_underline_mode[] = {
    "Enable", (int) TTYSW_ENABLE,
    "Disable", (int) TTYSW_DISABLE,
    "Same_as_bold", (int) TTYSW_SAME_AS_BOLD,
    NULL, (int) -1
};

static char    *
txt2_gstr(stra, strb, usr_default)
    char           *stra, *strb, *usr_default;
{
    char           *str;

    str = defaults_get_string(stra, strb, usr_default);

    if (txt_defaults_debug)
	printf("str: %s: got `%s'\n", stra, (str ? str : "NULL"));

    /* allocate the string for the user's return usage */
    if (str)
	str = txt2_new_string(str);

    return str;
}

static int
txt2_gint(stra, strb, usr_default, low, high)
    char           *stra, *strb;
    int             usr_default, low, high;
{
    int             value;

    value = defaults_get_integer_check(stra, strb, usr_default, low, high);

    if (txt_defaults_debug)
	printf("int: %s: got `%d'\n", stra, value);

    return value;
}

static short
txt2_gboo(stra, strb, usr_default)
    char           *stra, *strb;
    short           usr_default;
{
    short           flag;

    flag = defaults_get_boolean(stra, strb, usr_default);

    if (txt_defaults_debug)
	printf("boo: %s: got `%s'\n", stra,
		    (flag ? "True" : "False"));

    return flag;
}

static char
txt2_gchar(stra, strb, usr_default)
    char           *stra, *strb;
    char           *usr_default;
{
    char           *str;

    str = defaults_get_string(stra, strb, usr_default);

    if (txt_defaults_debug)
	printf("char: %s: got `%c'\n", stra, (str ? *str : '-'));

    /* if there is nothing there -- make it a null */
    if (str == NULL)
	str = "\0";

    return *str;
}

static int
txt2_gset(stra, strb, usr_default, defaults_pairs)
    char           *stra, *strb, *usr_default;
    Defaults_pairs *defaults_pairs;
{
    char           *str;
    int             value;

    str = defaults_get_string(stra, strb, usr_default);

    value = defaults_lookup(str, defaults_pairs);

    if (txt_defaults_debug)
	printf("set: %s: got `%s' ordinal(%d)\n",
		    stra, (str ? str : "NULL"), value);

    return value;
}



static void
txt2_load_booleans(textsw)
    Textob         *textsw;
{
    textsw->retained = txt2_gboo("text.retained",
				"Text.Retained",
				FALSE);

    textsw->enable_scrollbar = txt2_gboo("text.enableScrollbar",
					"Text.EnableScrollbar",
					TRUE);

    textsw->auto_indent = txt2_gboo("text.autoIndent",
				   "Text.AutoIndent",
				   FALSE);

    textsw->blink_caret = txt2_gboo("text.blinkCaret",
				   "Text.BlinkCaret",
				   TRUE);

    textsw->confirm_overwrite = txt2_gboo("text.confirmOverwrite",
					 "Text.ConfirmOverwrite",
					 TRUE);

    textsw->display_control_chars = txt2_gboo("text.displayControlChars",
					     "Text.DisplayControlChars",
					     FALSE);

    textsw->append_only = txt2_gboo("term.enableEdit",
				   "Term.EnableEdit",
				   TRUE);

    textsw->store_changes_file = txt2_gboo("text.storeChangesFile",
					  "Text.StoreChangesFile",
					  TRUE);

    textsw->use_alternate_ttyswrc = txt2_gboo("term.useAlternateTtyswrc",
					     "Term.UseAlternateTtyswrc",
					     TRUE);
}

static void
txt2_load_strings(textsw)
    Textob         *textsw;
{
    textsw->extras_menu_filename = txt2_gstr("text.extrasMenuFilename",
					     "Text.ExtrasMenuFilename",
					     "");

    textsw->delimiter_chars = txt2_gstr("text.delimiterChars",
				        "Text.DelimiterChars",
				        TEXTSW_DELIMITERS);

    textsw->alternate_ttyswrc = txt2_gstr("term.alternateTtyswrc",
					  "Term.AlternateTtyswrc",
					  ".ttyswrc");
}

static void
txt2_load_integers(textsw)
    Textob         *textsw;
{
    textsw->max_document_size = txt2_gint("text.maxDocumentSize",
					 "Text.MaxDocumentSize",
					 20000, 0, TEXTSW_INFINITY + 1);

    textsw->again_limit = txt2_gint("text.againLimit",
				   "Text.AgainLimit",
				   1, 0, 500);

    textsw->auto_scroll_by = txt2_gint("text.autoScrollBy",
				      "Text.AutoScrollBy",
				      1, 0, 100);

    textsw->undo_limit = txt2_gint("text.undoLimit",
				  "Text.UndoLimit",
				  50, 0, 500);

    textsw->tmargin = txt2_gint("text.margin.top",
			       "Text.Margin.Top",
			       TOP_MARGIN, 0, 50);

    textsw->lmargin = txt2_gint("text.margin.left",
			       "Text.Margin.Left",
			       LEFT_MARGIN, 0, 2000);

    textsw->rmargin = txt2_gint("text.margin.right",
			       "Text.Margin.Right",
			       RIGHT_MARGIN, 0, 2000);

    textsw->bmargin = txt2_gint("text.margin.bottom",
			       "Text.Margin.Bottom",
			       BOTTOM_MARGIN, 0, 50);

    textsw->multi_click_space = txt2_gint("mouse.multiclick.space",
					 "Mouse.Multiclick.Space",
					 4, 0, 500);

    textsw->multi_click_timeout = txt2_gint("openWindows.multiClickTimeout",
					   "OpenWindows.MultiClickTimeout",
					   4, 2, 10);

    textsw->tab_width = txt2_gint("text.tabWidth",
				 "Text.TabWidth",
				 8, 0, 50);


}

static void
txt2_load_sets(textsw)
    Textob         *textsw;
{
    textsw->line_break_action = txt2_gset("text.lineBreak",
					 "Text.LineBreak",
					 NULL,
					 line_break_pairs);

    textsw->insert_makes_visible = txt2_gset("text.insertMakesCaretVisible",
					    "Text.InsertMakesCaretVisible",
					    NULL,
					    insert_makes_visible_pairs);

    textsw->bold_style = txt2_gset("term.boldStyle",
				  "Term.BoldStyle",
				  "Invert",
				  bold_style);

    textsw->inverse_style = txt2_gset("term.inverseStyle",
				     "Term.InverseStyle",
				     "Enable",
				     inverse_and_underline_mode);

    textsw->underline_style = txt2_gset("term.underlineStyle",
				       "Term.UnderlineStyle",
				       "Enable",
				       inverse_and_underline_mode);

    textsw->auto_indent = txt2_gset("text.autoIndent",
				   "Text.AutoIndent",
				   "False",
				   auto_indent_pairs);

    textsw->display_control_chars = txt2_gset("text.displayControlChars",
					     "Text.DisplayControlChars",
					     "Same_as_for_text",
					     control_chars_use_font_pairs);

    textsw->insert_makes_visible = txt2_gset("text.insertMakesCaretVisible",
					    "Text.InsertMakesCaretVisible",
					    NULL,
					    insert_makes_visible_pairs);
}

/*
 * this calls all the above routines that read the defaults, as organized by
 * type.
 */
Pkg_private void
txt2_load_defaults(textsw)
    Textob         *textsw;
{
    if (txt_defaults_debug)
	printf("loading defaults\n");

    txt2_load_booleans(textsw);
    txt2_load_integers(textsw);
    txt2_load_strings(textsw);
    txt2_load_sets(textsw);

    if (txt_defaults_debug)
	printf("got all the defaults\n");
}
