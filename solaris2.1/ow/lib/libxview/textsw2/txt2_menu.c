#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt_menu.c 20.65 90/05/18";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * this started out from the txt_menu.c file that was used with the initial
 * textsw release, however it has been grabbed and cleaned up for the
 * rewrite. this makes it a lot easier to be compatable with the old
 * release...
 */

/*
 * Text subwindow menu creation and support.
 */

#include <xview_private/primal.h>
#include <errno.h>
#include <xview/defaults.h>
#include <xview/win_input.h>
#include <xview/win_struct.h>
#include <xview/fullscreen.h>
#include <xview/notice.h>
#include <xview/frame.h>
#include <xview/openmenu.h>
#include <xview/window.h>
#include <xview/cursor.h>
#include <xview/screen.h>
#include <xview/server.h>
#include <xview/svrimage.h>
#include <xview_private/txt2_impl.h>

#define HELP_INFO(s) XV_HELP_DATA, s,

#ifdef NOTUSED
static void     text_done_menu();
#endif /* NOTUSED */

#define MAX_SIZE_MENU_STRING	30

int             TXT_MENU_REFCOUNT_KEY, TXT_MENU_KEY, TXT_SUB_MENU_KEY;
int             TXT_MENU_ITEMS_KEY, TXT_FILE_MENU_KEY, TXT_SET_DEF_KEY;
static Menu    *text_file_menu;

extern int      text_has_been_modified();

extern Menu     text_get_unique_menu();

static Textob  *local_textsw;

int             STORE_FILE_POPUP_KEY;
int             LOAD_FILE_POPUP_KEY;
int             FILE_STUFF_POPUP_KEY;
int             SEARCH_POPUP_KEY;
int             MATCH_POPUP_KEY;
int             SEL_LINE_POPUP_KEY;
int             EXTRASMENU_FILENAME_KEY;
int             TEXTSW_MENU_DATA_KEY;


/* Menu strings for File sub menu */
#define	SAVE_FILE		"Save Current File"
#define	STORE_NEW_FILE		"Store as New File..."
#define	LOAD_FILE		"Load File..."
#define	INCLUE_FILE		"Include File..."
#define	EMPTY_DOC		"Empty Document"

/* Menu strings for Edit sub menu */
#define	AGAIN_STR		"Again"
#define	UNDO_STR		"Undo"
#define	COPY_STR		"Copy"
#define	PASTE_STR		"Paste"
#define	CUT_STR			"Cut"

/* Menu strings for View sub menu */
#define	SEL_LINE_AT_NUM		"Select Line at Number..."
#define	WHAT_LINE_NUM		"What Line Number?"
#define	SHOW_CARET_AT_TOP	"Show Caret at Top"
#define	CHANGE_LINE_WRAP	"Change Line Wrap"

/* Menu strings for Find sub menu */
#define	FIND_REPLACE		"Find and Replace..."
#define	FIND_SELECTION		"Find Selection"
#define	FIND_MARKED_TEXT	"Find Marked Text..."
#define	REPLACE_FIELD		"Replace |>field<| "

/* VARARGS0 */
static void
text_new_menu(textsw)
    Textob         *textsw;
{
    Menu           *sub_menu;
    Menu_item      *menu_items;
    Menu            undo_cmds, break_mode, find_sel_cmds, select_field_cmds,
                    top_menu;
    Menu_item       break_mode_item, undo_cmds_item, find_sel_cmds_item,
                    select_field_cmds_item;
    static int      text_edit_do_menu_action(), text_view_do_menu_action(), text_find_do_menu_action();
    int             index;
    char           *filename;
    int             line_break;
    unsigned int    alloc_size;

    /* this has to go later on... */
    local_textsw = textsw;

    if (!STORE_FILE_POPUP_KEY) {
	STORE_FILE_POPUP_KEY = xv_unique_key();
	LOAD_FILE_POPUP_KEY = xv_unique_key();
	FILE_STUFF_POPUP_KEY = xv_unique_key();
	SEARCH_POPUP_KEY = xv_unique_key();
	MATCH_POPUP_KEY = xv_unique_key();
	SEL_LINE_POPUP_KEY = xv_unique_key();
	EXTRASMENU_FILENAME_KEY = xv_unique_key();
	TEXTSW_MENU_DATA_KEY = xv_unique_key();
	TXT_MENU_REFCOUNT_KEY = xv_unique_key();
	TXT_MENU_KEY = xv_unique_key();
	TXT_SUB_MENU_KEY = xv_unique_key();
	TXT_MENU_ITEMS_KEY = xv_unique_key();
	TXT_FILE_MENU_KEY = xv_unique_key();
	TXT_SET_DEF_KEY = xv_unique_key();
    }
    alloc_size = (unsigned) TEXTSW_MENU_LAST_CMD *sizeof(Menu_item);
    menu_items = (Menu_item *) txt2_malloc(alloc_size);

    alloc_size = ((unsigned) TXTSW_EXTRAS_SUB_MENU + 1) * (sizeof(Menu));
    sub_menu = (Menu *) txt2_malloc(alloc_size);

    break_mode = xv_create(textsw->server, MENU_CHOICE_MENU,
			   HELP_INFO("textsw:mbreakmode")
			   0);

    menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_WORD] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Wrap at Word",
		  MENU_VALUE, TEXTSW_MENU_WRAP_LINES_AT_WORD,
		  HELP_INFO("textsw:mwrapwords")
		  0);

    menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_CHAR] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Wrap at Character",
		  MENU_VALUE, TEXTSW_MENU_WRAP_LINES_AT_CHAR,
		  HELP_INFO("textsw:mwrapchars")
		  0);

    menu_items[(int) TEXTSW_MENU_CLIP_LINES] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Wrap at Character",
		  MENU_STRING, "Clip Lines",
		  MENU_VALUE, TEXTSW_MENU_CLIP_LINES,
		  HELP_INFO("textsw:mcliplines")
		  0);

    line_break = textsw->line_break;

    if (line_break == TEXTSW_WRAP_AT_WORD)
	xv_set(break_mode,
	 MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_WORD],
	 MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_CHAR],
	       MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_CLIP_LINES],
	       0);
    else if (TEXTSW_WRAP_AT_CHAR == line_break)
	xv_set(break_mode,
	 MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_CHAR],
	 MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_WORD],
	       MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_CLIP_LINES],
	       0);
    else
	xv_set(break_mode,
	       MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_CLIP_LINES],
	 MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_CHAR],
	 MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_WRAP_LINES_AT_WORD],
	       0);

    undo_cmds = xv_create(textsw->server, MENU,
			  HELP_INFO("textsw:mundocmds")
			  0);

    menu_items[(int) TEXTSW_MENU_UNDO] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Undo Last Edit",
		  MENU_VALUE, TEXTSW_MENU_UNDO,
		  HELP_INFO("textsw:mundolast")
		  0);

    menu_items[(int) TEXTSW_MENU_UNDO_ALL] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Undo All Edits",
		  MENU_VALUE, TEXTSW_MENU_UNDO_ALL,
		  HELP_INFO("textsw:mundoall")
		  0);
    xv_set(undo_cmds,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_UNDO],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_UNDO_ALL],
	   0);

    xv_set(undo_cmds, XV_KEY_DATA, TEXTSW_MENU_DATA_KEY, textsw, 0);

    select_field_cmds = xv_create(textsw->server, MENU,
				  HELP_INFO("textsw:mselfieldcmds")
				  0);

    menu_items[(int) TEXTSW_MENU_SEL_ENCLOSE_FIELD] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Expand",
		  MENU_VALUE, TEXTSW_MENU_SEL_ENCLOSE_FIELD,
		  HELP_INFO("textsw:mselexpand")
		  0);

    menu_items[(int) TEXTSW_MENU_SEL_NEXT_FIELD] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Next",
		  MENU_VALUE, TEXTSW_MENU_SEL_NEXT_FIELD,
		  HELP_INFO("textsw:mselnext")
		  0);

    menu_items[(int) TEXTSW_MENU_SEL_PREV_FIELD] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Previous",
		  MENU_VALUE, TEXTSW_MENU_SEL_PREV_FIELD,
		  HELP_INFO("textsw:mselprevious")
		  0);

    xv_set(select_field_cmds,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_SEL_ENCLOSE_FIELD],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_SEL_NEXT_FIELD],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_SEL_PREV_FIELD],
	   0);


    find_sel_cmds =
	xv_create(textsw->server, MENU,
		  HELP_INFO("textsw:mfindselcmds")
		  0);

    menu_items[(int) TEXTSW_MENU_FIND] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Forward",
		  MENU_VALUE, TEXTSW_MENU_FIND,
		  HELP_INFO("textsw:mfindforward")
		  0);

    menu_items[(int) TEXTSW_MENU_FIND_BACKWARD] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Backward",
		  MENU_VALUE, TEXTSW_MENU_FIND_BACKWARD,
		  HELP_INFO("textsw:mfindbackward")
		  0);

    xv_set(find_sel_cmds,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_FIND],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_FIND_BACKWARD],
	   0);

    menu_items[(int) TEXTSW_MENU_LOAD] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, LOAD_FILE,
		  MENU_VALUE, TEXTSW_MENU_LOAD,
		  HELP_INFO("textsw:mloadfile")
		  0);

    menu_items[(int) TEXTSW_MENU_SAVE] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, SAVE_FILE,
		  MENU_VALUE, TEXTSW_MENU_SAVE,
		  HELP_INFO("textsw:msavefile")
		  0);

    menu_items[(int) TEXTSW_MENU_STORE] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, STORE_NEW_FILE,
		  MENU_VALUE, TEXTSW_MENU_STORE,
    /* MENU_LINE_AFTER_ITEM,	MENU_HORIZONTAL_LINE, */
		  HELP_INFO("textsw:mstorefile")
		  0);

    menu_items[(int) TEXTSW_MENU_FILE_STUFF] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, INCLUE_FILE,
		  MENU_VALUE, TEXTSW_MENU_FILE_STUFF,
		  HELP_INFO("textsw:mincludefile")
		  0);

    menu_items[(int) TEXTSW_MENU_RESET] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, EMPTY_DOC,
		  MENU_VALUE, TEXTSW_MENU_RESET,
		  HELP_INFO("textsw:memptydoc")
		  0);

    sub_menu[(int) TXTSW_FILE_SUB_MENU] =
	xv_create(textsw->server, MENU,
		  HELP_INFO("textsw:mfilecmds")
		  0);

    xv_set(sub_menu[(int) TXTSW_FILE_SUB_MENU],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_LOAD],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_SAVE],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_STORE],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_FILE_STUFF],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_RESET],
	   0);

    menu_items[(int) TEXTSW_MENU_AGAIN] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, AGAIN_STR,
		  MENU_VALUE, TEXTSW_MENU_AGAIN,
		  HELP_INFO("textsw:meditagain")
		  0);

    undo_cmds_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, UNDO_STR,
		  MENU_PULLRIGHT, undo_cmds,
    /* MENU_LINE_AFTER_ITEM,	 MENU_HORIZONTAL_LINE, */
		  HELP_INFO("textsw:meditundo")
		  0);

    menu_items[(int) TEXTSW_MENU_COPY] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, COPY_STR,
		  MENU_VALUE, TEXTSW_MENU_COPY,
		  HELP_INFO("textsw:meditcopy")
		  0);

    menu_items[(int) TEXTSW_MENU_PASTE] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, PASTE_STR,
		  MENU_VALUE, TEXTSW_MENU_PASTE,
		  HELP_INFO("textsw:meditpaste")
		  0);

    menu_items[(int) TEXTSW_MENU_CUT] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, CUT_STR,
		  MENU_VALUE, TEXTSW_MENU_CUT,
    /* MENU_LINE_AFTER_ITEM,	MENU_HORIZONTAL_LINE, */
		  HELP_INFO("textsw:meditcut")
		  0);

    sub_menu[(int) TXTSW_EDIT_SUB_MENU] =
	xv_create(textsw->server, MENU,
		  HELP_INFO("textsw:meditcmds")
		  0);

    xv_set(sub_menu[(int) TXTSW_EDIT_SUB_MENU],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_AGAIN],
	   MENU_APPEND_ITEM, undo_cmds_item,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_COPY],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_PASTE],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_CUT],
	   0);

    menu_items[(int) TEXTSW_MENU_NORMALIZE_LINE] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, SEL_LINE_AT_NUM,
		  MENU_VALUE, TEXTSW_MENU_NORMALIZE_LINE,
		  HELP_INFO("textsw:mselectline")
		  0);

    menu_items[(int) TEXTSW_MENU_COUNT_TO_LINE] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, WHAT_LINE_NUM,
		  MENU_VALUE, TEXTSW_MENU_COUNT_TO_LINE,
    /* MENU_LINE_AFTER_ITEM,	MENU_HORIZONTAL_LINE, */
		  HELP_INFO("textsw:mwhatline")
		  0);

    menu_items[(int) TEXTSW_MENU_NORMALIZE_INSERTION] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, SHOW_CARET_AT_TOP,
		  MENU_VALUE, TEXTSW_MENU_NORMALIZE_INSERTION,
		  HELP_INFO("textsw:mshowcaret")
		  0);

    break_mode_item = xv_create(NULL,
				MENUITEM,
				MENU_STRING, CHANGE_LINE_WRAP,
				MENU_PULLRIGHT, break_mode,
				HELP_INFO("textsw:mchangelinewrap")
				0);

    sub_menu[(int) TXTSW_VIEW_SUB_MENU] =
	xv_create(textsw->server, MENU,
		  HELP_INFO("textsw:mdisplaycmds")
		  0);

    xv_set(sub_menu[(int) TXTSW_VIEW_SUB_MENU],
	   MENU_CLIENT_DATA, textsw,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_NORMALIZE_LINE],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_COUNT_TO_LINE],
	MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_NORMALIZE_INSERTION],
	   MENU_APPEND_ITEM, break_mode_item,
	   0);

    menu_items[(int) TEXTSW_MENU_FIND_AND_REPLACE] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, FIND_REPLACE,
		  MENU_VALUE, TEXTSW_MENU_FIND_AND_REPLACE,
    /* MENU_LINE_AFTER_ITEM,	MENU_HORIZONTAL_LINE, */
		  HELP_INFO("textsw:mfindreplace")
		  0);

    find_sel_cmds_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, FIND_SELECTION,
		  MENU_PULLRIGHT, find_sel_cmds,
		  HELP_INFO("textsw:mfindselcmds")
		  0);

    menu_items[(int) TEXTSW_MENU_SEL_MARK_TEXT] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, FIND_MARKED_TEXT,
		  MENU_VALUE, TEXTSW_MENU_SEL_MARK_TEXT,
		  HELP_INFO("textsw:mfindtext")
		  0);

    select_field_cmds_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, REPLACE_FIELD,
		  MENU_PULLRIGHT, select_field_cmds,
		  HELP_INFO("textsw:mselfieldcmds")
		  0);

    sub_menu[(int) TXTSW_FIND_SUB_MENU] =
	xv_create(textsw->server, MENU,
		  HELP_INFO("textsw:mfindcmds")
		  0);

    xv_set(sub_menu[(int) TXTSW_FIND_SUB_MENU],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_FIND_AND_REPLACE],
	   MENU_APPEND_ITEM, find_sel_cmds_item,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_SEL_MARK_TEXT],
	   MENU_APPEND_ITEM, select_field_cmds_item,
	   0);

    sub_menu[(int) TXTSW_EXTRAS_SUB_MENU] =
	xv_create(textsw->server, MENU,
		  HELP_INFO("textsw:extrasmenu")
		  0);

    top_menu =
	xv_create(textsw->server, MENU,
		  MENU_TITLE_ITEM, "Text Pane",
		  HELP_INFO("textsw:mtopmenu")
		  0);

    menu_items[(int) TEXTSW_MENU_FILE_CMDS] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "File",
		  MENU_PULLRIGHT, sub_menu[(int) TXTSW_FILE_SUB_MENU],
		  HELP_INFO("textsw:mfilecmds")
		  0);


    menu_items[(int) TEXTSW_MENU_VIEW_CMDS] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "View",
		  MENU_PULLRIGHT, sub_menu[(int) TXTSW_VIEW_SUB_MENU],
		  HELP_INFO("textsw:mdisplaycmds")
		  0);
    menu_items[(int) TEXTSW_MENU_EDIT_CMDS] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Edit",
		  MENU_PULLRIGHT, sub_menu[(int) TXTSW_EDIT_SUB_MENU],
		  HELP_INFO("textsw:meditcmds")
		  0);
    menu_items[(int) TEXTSW_MENU_FIND_CMDS] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Find",
		  MENU_PULLRIGHT, sub_menu[(int) TXTSW_FIND_SUB_MENU],
		  HELP_INFO("textsw:mfindcmds")
		  0);
    menu_items[(int) TEXTSW_MENU_EXTRAS_CMDS] =
	xv_create(NULL,
		  MENUITEM,
		  MENU_GEN_PROC, txt2_extras_gen_proc,
		  MENU_PULLRIGHT, sub_menu[(int) TXTSW_EXTRAS_SUB_MENU],
		  MENU_STRING, "Extras",
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("textsw:mextras")
		  0);

    text_file_menu = (Menu *) menu_items[(int) TEXTSW_MENU_FILE_CMDS];

    filename = txt2_get_extras_filename(textsw,
				 menu_items[(int) TEXTSW_MENU_EXTRAS_CMDS]);

    (void) txt2_build_extras_menu_items(textsw, filename,
					sub_menu[(int) TXTSW_EXTRAS_SUB_MENU]);

    xv_set(top_menu,
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_FILE_CMDS],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_VIEW_CMDS],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_EDIT_CMDS],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_FIND_CMDS],
	   MENU_APPEND_ITEM, menu_items[(int) TEXTSW_MENU_EXTRAS_CMDS],
	   0);

    for (index = (int) TEXTSW_MENU_LOAD;
	 index <= (int) TEXTSW_MENU_RESET;
	 index++) {
	if (menu_items[index]) {
	    menu_set(menu_items[index],
		     MENU_ACTION, txt2_file_do_menu_action,
		     0);
	}
    }

    for (index = (int) TEXTSW_MENU_AGAIN;
	 index <= (int) TEXTSW_MENU_CUT;
	 index++) {
	if (menu_items[index]) {
	    menu_set(menu_items[index],
		     MENU_ACTION, text_edit_do_menu_action,
		     0);
	}
    }

    for (index = (int) TEXTSW_MENU_NORMALIZE_LINE;
	 index <= (int) TEXTSW_MENU_CLIP_LINES;
	 index++) {
	if (menu_items[index]) {
	    menu_set(menu_items[index],
		     MENU_ACTION, text_view_do_menu_action,
		     0);
	}
    }

    for (index = (int) TEXTSW_MENU_FIND_AND_REPLACE;
	 index <= (int) TEXTSW_MENU_SEL_PREV_FIELD;
	 index++) {
	if (menu_items[index]) {
	    menu_set(menu_items[index],
		     MENU_ACTION, text_find_do_menu_action,
		     0);
	}
    }


    xv_set(sub_menu[(int) TXTSW_EDIT_SUB_MENU],
	   MENU_GEN_PIN_WINDOW, textsw->frame, "Edit",
	   0);

    textsw->sub_menu_table = sub_menu;
    textsw->menu_table = menu_items;

    textsw->menu = top_menu;
}


Pkg_private void
txt2_menu_init(textsw)
    Textob         *textsw;
{
    int             ref;

    if (xv_get(textsw->screen, XV_KEY_DATA, TXT_MENU_KEY) != 0) {
	textsw->menu = (Menu)
	    xv_get(textsw->screen, XV_KEY_DATA, TXT_MENU_KEY);
	textsw->menu_table = (Menu_item *)
	    xv_get(textsw->screen, XV_KEY_DATA, TXT_MENU_ITEMS_KEY);
	textsw->sub_menu_table = (Menu *)
	    xv_get(textsw->screen, XV_KEY_DATA, TXT_SUB_MENU_KEY);
    } else {
	(void) text_new_menu(textsw);

	xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_KEY, textsw->menu, 0);
	xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_ITEMS_KEY, textsw->menu_table, 0);
	xv_set(textsw->screen, XV_KEY_DATA, TXT_SUB_MENU_KEY, textsw->sub_menu_table, 0);

	xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_REFCOUNT_KEY, 0, 0);
    }


    ref = (int) xv_get(textsw->screen, XV_KEY_DATA, TXT_SUB_MENU_KEY) + 1;

    xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_REFCOUNT_KEY, ref, 0);
}

extern          Menu
text_get_unique_menu(textsw)
    Textob         *textsw;
{
    int             ref;

    if (textsw->menu == (Menu) xv_get(textsw->screen, XV_KEY_DATA, TXT_MENU_KEY)) {
	/* refcount == 1 ==> textsw is the only referencer */
	ref = (int) xv_get(textsw->screen, XV_KEY_DATA, TXT_SUB_MENU_KEY);
	if (ref == 1) {
	    xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_KEY, 0, 0);
	    xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_ITEMS_KEY, 0, 0);
	    xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_REFCOUNT_KEY, 0, 0);
	} else {
	    (void) text_new_menu(textsw);
	    xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_KEY, textsw->menu, 0);
	    ref--;
	    xv_set(textsw->screen, XV_KEY_DATA, TXT_MENU_REFCOUNT_KEY, ref, 0);
	}
    }
    return (textsw->menu);
}

Pkg_private void
txt2_do_menu(textsw)
    Textob         *textsw;
{
    /*
     * xv_set(textsw->menu, XV_KEY_DATA, TEXTSW_MENU_DATA_KEY,
     * textsw->public_self, MENU_DONE_PROC, text_done_menu, 0);
     */

    /*
     * there are problems using the above means to cache the textsw pointer.
     * so I am going to use a local variable to cache the current textsw
     * handle for use within the dispatched routines for the menu operations.
     * This is cleared when the menu is done.
     */
    local_textsw = textsw;

    menu_show(textsw->menu, textsw->public_self, textsw->event, 0);
}

#ifdef NOTUSED
static void
text_done_menu(menu, result)
    Menu            menu;
    Xv_opaque       result;
{
    /* printf("down goes the menu\n"); */

    /* local_textsw	= NULL; */
}
#endif /* NOTUSED */

/*ARGSUSED*/
Pkg_private Textob *
text_from_menu(menu)
    Menu            menu;
{
    /*
     * ** we are using the local variable instead of this code ** Textob
     * extsw; Menu 			temp_menu; Menu_item
     * tem;
     * 
     * while (menu) { temp_item 	= xv_get(menu, MENU_PARENT);
     * 
     * if (temp_item) { temp_menu 	= xv_get(temp_item, MENU_PARENT); menu
     *  temp_menu; } else { textsw		= (Textob *) xv_get(menu,
     * XV_KEY_DATA, TEXTSW_MENU_DATA_KEY); break; } }
     * 
     * return textsw;
     */
    return local_textsw;
}

Pkg_private int
txt2_file_do_menu_action(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
{
    Textob         *textsw = text_from_menu(cmd_menu);
    Textsw_menu_cmd cmd = (Textsw_menu_cmd)
    menu_get(cmd_item, MENU_VALUE, 0);
    int             action = TEXT_ACTION_NULL;

    /* debugging message */
    if (txt_popup_debug)
	printf("txt2_file_do_menu_action: do file action %d\n", cmd);

    switch (cmd) {

      case TEXTSW_MENU_RESET:
	action = TEXT_ACTION_RESET_BUFFER;
	break;

      case TEXTSW_MENU_LOAD:
	if (textsw->disable_load)
	    (void) notice_prompt(textsw->frame,
				 (Event *) 0,
				 NOTICE_MESSAGE_STRINGS,
				 "Illegal Operation.",
				 "Load File Has Been Disabled.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 NOTICE_TRIGGER, ACTION_STOP,
				 0);
	else
	    txt2_activate_popup(textsw, TEXTSW_POPUP_LOAD);
	break;

      case TEXTSW_MENU_SAVE:
	if (textsw->modified) {

	    if (textsw->is_file_loaded == FALSE) {

		(void) notice_prompt(
				     textsw->frame,
				     (Event *) 0,
				     NOTICE_MESSAGE_STRINGS,
				     "Unable to Save Current File.",
				     "You are not currently editing a file.",
			     "Use \"Store as New File\" to save your work.",
				     0,
				     NOTICE_BUTTON_YES, "Continue",
				     NOTICE_TRIGGER, ACTION_STOP,
				     0);
	    } else {
		action = TEXT_ACTION_SAVE_FILE;
	    }
	} else {
	    (void) notice_prompt(
				 textsw->frame,
				 (Event *) 0,
				 NOTICE_MESSAGE_STRINGS,
				 "File has not been modified.",
				 "Save File operation ignored.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 NOTICE_TRIGGER, ACTION_STOP,
				 0);
	}
	break;

      case TEXTSW_MENU_STORE:

	txt2_activate_popup(textsw, TEXTSW_POPUP_STORE);

	break;

      case TEXTSW_MENU_FILE_STUFF:

	txt2_activate_popup(textsw, TEXTSW_POPUP_INCLUDE);

	break;

      default:
	break;
    }

    if (action != TEXT_ACTION_NULL)
	txt2_perform_action(textsw, NULL, action);
}

static int
text_edit_do_menu_action(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
{
    Textob         *textsw = text_from_menu(cmd_menu);
    Textsw_menu_cmd cmd = (Textsw_menu_cmd)
    menu_get(cmd_item, MENU_VALUE, 0);
    int             action = TEXT_ACTION_NULL;

    /* debugging message */
    if (txt_popup_debug)
	printf("text_edit_do_menu_action: do edit action %d\n", cmd);

    switch (cmd) {

      case TEXTSW_MENU_AGAIN:
	break;

      case TEXTSW_MENU_UNDO:
	break;

      case TEXTSW_MENU_UNDO_ALL:
	if (textsw->modified) {
	    int             result;

	    result = notice_prompt(textsw->frame,
				   (Event *) 0,
				   NOTICE_MESSAGE_STRINGS,
			       "Undo All Edits will discard unsaved edits.",
				   "Please confirm.",
				   0,
				NOTICE_BUTTON_YES, "Confirm, discard edits",
				   NOTICE_BUTTON_NO, "Cancel",
				   NOTICE_NO_BEEPING, 1,
				   0);
	    if (result == NOTICE_YES)
		action = ACTION_LOAD;
	}
	break;

      case TEXTSW_MENU_CUT:
	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    action = ACTION_CUT;
	else {
	    (void) notice_prompt(textsw->frame,
				 (Event *) 0,
				 NOTICE_MESSAGE_STRINGS,
			      "Please make a primary text selection first.",
				 "Press \"Continue\" to proceed.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 NOTICE_TRIGGER, ACTION_STOP,
				 0);
	}
	break;

      case TEXTSW_MENU_COPY:
	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    action = ACTION_COPY;
	else {
	    (void) notice_prompt(textsw->frame,
				 (Event *) 0,
				 NOTICE_MESSAGE_STRINGS,
			      "Please make a primary text selection first.",
				 "Press \"Continue\" to proceed.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 NOTICE_TRIGGER, ACTION_STOP,
				 0);
	}
	break;

      case TEXTSW_MENU_PASTE:
	action = ACTION_PASTE;
	break;

      default:
	break;
    }

    if (action != TEXT_ACTION_NULL)
	txt2_perform_action(textsw, NULL, action);
}

static int
text_view_do_menu_action(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
{
    Textob         *textsw = text_from_menu(cmd_menu);
    Textsw_menu_cmd cmd = (Textsw_menu_cmd)
    menu_get(cmd_item, MENU_VALUE, 0);
    int             action = TEXT_ACTION_NULL;
    char            msg[80];
    int             count;

    /* debugging message */
    if (txt_popup_debug)
	printf("text_view_do_menu_action: do view action %d\n", cmd);

    switch (cmd) {

      case TEXTSW_MENU_CLIP_LINES:
	break;

      case TEXTSW_MENU_WRAP_LINES_AT_CHAR:
	break;

      case TEXTSW_MENU_WRAP_LINES_AT_WORD:
	break;

      case TEXTSW_MENU_NORMALIZE_INSERTION:
	action = TEXT_ACTION_NORMALIZE_INSERT;
	break;

      case TEXTSW_MENU_NORMALIZE_LINE:

	txt2_activate_popup(textsw, TEXTSW_POPUP_LINENUMBER);

	break;

      case TEXTSW_MENU_COUNT_TO_LINE:

	if (textsw->sel_start[TSEL_PRIMARY].tline == NULL) {
	    (void) notice_prompt(textsw->frame,
				 (Event *) 0,
				 NOTICE_MESSAGE_STRINGS,
				 "Please make a primary selection first.",
				 "Press \"Continue\" to proceed.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 NOTICE_TRIGGER, ACTION_STOP,
				 0);
	} else {

	    /* align character count then extract correct line offset */
	    txt2_align_char_count(textsw);
	    count = textsw->sel_start[TSEL_PRIMARY].tline->line_index;

	    (void) sprintf(msg, "Selection starts in line %d.", count + 1);
	    (void) notice_prompt(textsw->frame,
				 (Event *) 0,
				 NOTICE_NO_BEEPING, 1,
				 NOTICE_MESSAGE_STRINGS,
				 msg,
				 "Press \"Continue\" to proceed.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 NOTICE_TRIGGER, ACTION_STOP,
				 0);
	}
	break;

      default:
	break;
    }

    if (action != TEXT_ACTION_NULL)
	txt2_perform_action(textsw, NULL, action);
}
static int
text_find_do_menu_action(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
{
    Textob         *textsw = text_from_menu(cmd_menu);
    Textsw_menu_cmd cmd = (Textsw_menu_cmd)
    menu_get(cmd_item, MENU_VALUE, 0);
    int             action = TEXT_ACTION_NULL;
    int             delim, direct;

    if (txt_popup_debug)
	printf("do find action %d\n", cmd);

    switch (cmd) {

      case TEXTSW_MENU_FIND_BACKWARD:
	action = TEXT_ACTION_FIND_SELECTION;
	textsw->find_direction = FindBackward;
	break;
      case TEXTSW_MENU_FIND:
	action = TEXT_ACTION_FIND_SELECTION;
	textsw->find_direction = FindForward;
	break;

	/* the following three are specials for FIND_PAIR, simulate it */

      case TEXTSW_MENU_SEL_ENCLOSE_FIELD:
	action = TEXT_ACTION_FIND_PAIR;
	delim = 4;
	direct = 2;		/* expand */

	txt2_package_delim_direction(textsw, delim, direct);

	break;
      case TEXTSW_MENU_SEL_NEXT_FIELD:

	action = TEXT_ACTION_FIND_PAIR;
	delim = 4;
	direct = 0;		/* forward */

	txt2_package_delim_direction(textsw, delim, direct);

	break;

      case TEXTSW_MENU_SEL_PREV_FIELD:
	action = TEXT_ACTION_FIND_PAIR;
	delim = 4;
	direct = 1;		/* backward */

	txt2_package_delim_direction(textsw, delim, direct);

	break;

      case TEXTSW_MENU_SEL_MARK_TEXT:

	txt2_activate_popup(textsw, TEXTSW_POPUP_FIND_MARKED);
	break;

      case TEXTSW_MENU_FIND_AND_REPLACE:

	txt2_activate_popup(textsw, TEXTSW_POPUP_FIND_REPLACE);
	break;

      default:
	break;
    }

    if (action != TEXT_ACTION_NULL)
	txt2_perform_action(textsw, NULL, action);
}


/*
 * this routine returns the pointer to the menu the user asks for within the
 * submenu array. If there is nothing created, return NULL.
 */
Pkg_private Menu
txt2_menu_ptr(textsw, which_submenu)
    Textob         *textsw;
    Textsw_sub_menu which_submenu;
{
    if (textsw->menu == NULL || textsw->sub_menu_table == NULL)
	return ((Xv_opaque) NULL);
    else
	return ((Xv_opaque) textsw->sub_menu_table[(int) which_submenu]);
}
