#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty_menu.c 20.44 90/02/26";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * Ttysw menu initialization and call-back procedures.
 * 
 * this was grabbed from the initial implementation for the rewrite.
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/signal.h>

#include <stdio.h>
#include <ctype.h>

#include <pixrect/pixrect.h>
#include <pixrect/pixfont.h>
#include <xview/win_input.h>
#include <xview/frame.h>
#include <xview/scrollbar.h>
#include <xview/notice.h>
#include <xview/openmenu.h>
#include <xview/panel.h>
#include <xview/selection.h>
#include <xview/sel_svc.h>
#include <xview/server.h>
#include <xview/svrimage.h>
#include <xview_private/txt2_impl.h>

#define HELP_INFO(s) XV_HELP_DATA, s,

#define EDITABLE		0
#define READ_ONLY		1
#define ENABLE_SCROLL		2
#define DISABLE_SCROLL		3


static void	    tty2_create_termsw_menu();
static void	    tty2_create_tty_menu();
static void	    tty2_menu_copy();
static void	    tty2_menu_page();
static Menu_item    tty2_menu_page_state();
static void	    tty2_menu_paste();
static void	    tty2_mode_action();
static void	    tty2_enable_scrolling();
static void	    tty2_disable_scrolling();


static char    *tty2_scrolling_disable = "Disable Scrolling";
static char    *tty2_scrolling_enable = "Enable Scrolling";
static Textob  *local_textsw;
static short    firsttime = TRUE;
int             ITEM_DATA_KEY;


/*
 * this routine is called at initialization to generate the two menu
 * structures for the tty/termsw side of the house.
 */
Pkg_private void
tty2_menu_init(textsw)
    Textob         *textsw;
{
    if (firsttime) {

	tty2_create_tty_menu(textsw);
	tty2_create_termsw_menu(textsw);

	firsttime = FALSE;
    }
}


/* ttysw walking menu utilities */
static void
tty2_create_tty_menu(textsw)
    Textob         *textsw;
{				/* This create a ttysw menu */
    Menu            tty2_menu;
    Menu_item       page_mode_item, enable_scroll_item, copy_item, paste_item;

    local_textsw = textsw;

    tty2_menu =
	xv_create(textsw->server, MENU,
		  HELP_INFO("ttysw:menu")
		  0);

    page_mode_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Disable Page Mode",
		  MENU_ACTION, tty2_menu_page,
		  MENU_GEN_PROC, tty2_menu_page_state,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("ttysw:mdsbpage")
		  0);


    copy_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Copy",
		  MENU_ACTION, tty2_menu_copy,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("ttysw:mcopy")
		  0);

    paste_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Paste",
		  MENU_ACTION, tty2_menu_paste,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("ttysw:mpaste")
		  0);

    (void) xv_set(tty2_menu,
		  MENU_TITLE_ITEM, "Term Pane",
		  MENU_APPEND_ITEM, page_mode_item,
		  MENU_APPEND_ITEM, copy_item,
		  MENU_APPEND_ITEM, paste_item,
		  0);

    /* no conditional now? */
    if (TRUE) {
	enable_scroll_item =
	    xv_create(NULL,
		      MENUITEM,
		      MENU_STRING, tty2_scrolling_enable,
		      MENU_ACTION, tty2_enable_scrolling,
		      MENU_CLIENT_DATA, textsw,
		      HELP_INFO("ttysw:menscroll")
		      0);

	(void) xv_set(tty2_menu,
		      MENU_APPEND_ITEM, enable_scroll_item, 0);

    }
    textsw->tty_menu = tty2_menu;
}


Pkg_private void
tty2_do_menu(textsw)
    Textob         *textsw;
{
    Menu            menu;

    if (textsw->is_ca_mode)
	menu = textsw->tty_menu;
    else
	menu = textsw->text_menu;

    if (!menu)
	return;

    menu_show(menu, textsw->public_self, textsw->event, 0);
}


/*
 * Menu item gen procs
 */
static          Menu_item
tty2_menu_page_state(mi, op)
    Menu_item       mi;
    Menu_generate   op;
{
    Textob         *textsw = local_textsw;

    if (op == MENU_DISPLAY_DONE)
	return mi;

    if (textsw->is_frozen)
	(void) menu_set(mi, MENU_STRING, "Continue",
			HELP_INFO("ttysw:mcont")
			0);
    else if (textsw->page_mode)
	(void) menu_set(mi, MENU_STRING, "Disable Page Mode",
			HELP_INFO("ttysw:mdsbpage")
			0);
    else
	(void) menu_set(mi, MENU_STRING, "Enable Page Mode ",
			HELP_INFO("ttysw:menbpage")
			0);
    return mi;
}




/* ARGSUSED */
static void
tty2_menu_page(menu, mi)
    Menu            menu;
    Menu_item       mi;
{
    /*
     * Textob         *textsw = local_textsw;
     */

    printf("tty2_menu_page\n");

    /*
     * if( textsw->is_frozen ) (void) tty2_freeze(ttysw->view, 0); else
     * (void) tty2_setopt(TTY_VIEW_HANDLE_FROM_TTY_FOLIO(ttysw),
     * TTYOPT_PAGEMODE, !tty2_getopt((caddr_t) ttysw, TTYOPT_PAGEMODE));
     */
}


/*ARGSUSED*/
static void
tty2_menu_copy(menu, mi)
    Menu            menu;
    Menu_item       mi;
{
    Textob         *textsw = local_textsw;

    if (textsw->sel_start[TSEL_PRIMARY].tline == NULL) {
	notice_prompt(textsw->frame,
		      (Event *) 0,
		      NOTICE_BUTTON_YES, "Continue",
		      NOTICE_TRIGGER, ACTION_STOP,	/* yes or no */
		      NOTICE_MESSAGE_STRINGS,
		      "Please made a primary selection first.",
		      "Press \"Continue\" to proceed.",
		      0,
		      0);

    } else
	txt2_perform_action(textsw, NULL, ACTION_COPY);
}

/* ARGSUSED */
static void
tty2_menu_paste(menu, mi)
    Menu            menu;
    Menu_item       mi;
{
    Textob         *textsw = local_textsw;

    txt2_perform_action(textsw, NULL, ACTION_PASTE);
}

/* termsw walking menu definitions */

static void
tty2_create_termsw_menu(textsw)
    Textob         *textsw;
{
    Menu            history_menu, scroll_menu, mode_menu;
    Menu_item       edit_item, find_item, extras_item, history_item, mode_item,
		    scroll_item;
    Menu_item       editiable_item, readonly_item, 
                    enable_scroll_item, disable_scroll_item,
                    store_item, clear_item;


    textsw->text_menu =
	xv_create(textsw->server, MENU,
		  HELP_INFO("ttysw:mterms")
		  0);

    /* History sub menu */
    history_menu =
	xv_create(textsw->server, MENU,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("ttysw:mhistory")
		  0);
    mode_menu =
	xv_create(textsw->server, MENU_CHOICE_MENU,
		  HELP_INFO("ttysw:mmode")
		  0);

    editiable_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Editable",
		  MENU_VALUE, EDITABLE,
		  MENU_ACTION, tty2_mode_action,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("ttysw:mmode")
		  0);
    readonly_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Read Only",
		  MENU_VALUE, READ_ONLY,
		  MENU_ACTION, tty2_mode_action,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("ttysw:mmode")
		  0);

    xv_set(mode_menu,
	   MENU_APPEND_ITEM, editiable_item,
	   MENU_APPEND_ITEM, readonly_item,
	   MENU_DEFAULT_ITEM, readonly_item,
	   0);

    mode_item = (Menu_item)
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Mode",
		  MENU_PULLRIGHT, mode_menu,
		  HELP_INFO("ttysw:mmode")
		  0);

    store_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Store log as new file ",
		  MENU_ACTION, txt2_file_do_menu_action,
		  MENU_VALUE, TEXTSW_MENU_STORE,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("textsw:mstorelog")
		  0);
    clear_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Clear log",
		  MENU_ACTION, txt2_file_do_menu_action,
		  MENU_VALUE, TEXTSW_MENU_RESET,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("textsw:mclearlog")
		  0);

    xv_set(history_menu,
	   MENU_APPEND_ITEM, mode_item,
	   MENU_APPEND_ITEM, store_item,
	   MENU_APPEND_ITEM, clear_item,
	   0);

    history_item = (Menu_item)
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "History",
		  MENU_PULLRIGHT, history_menu,
		  HELP_INFO("ttysw:mhistory")
		  0);

    edit_item = (Menu)
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Edit",
	   MENU_PULLRIGHT, xv_get(textsw->public_self, TEXTSW_SUBMENU_EDIT),
		  HELP_INFO("ttysw:medit")
		  0);

    find_item = (Menu)
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Find",
	   MENU_PULLRIGHT, xv_get(textsw->public_self, TEXTSW_SUBMENU_FIND),
		  HELP_INFO("ttysw:mfind")
		  0);

    extras_item = (Menu)
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Extras",
	MENU_PULLRIGHT, xv_get(textsw->public_self, TEXTSW_EXTRAS_CMD_MENU),
		  HELP_INFO("ttysw:mcommands")
		  0);

    /* Scrolling sub menu */
    scroll_menu =
	xv_create(textsw->server, MENU_CHOICE_MENU,
		  HELP_INFO("textsw:mscroll")
		  0);

    enable_scroll_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, tty2_scrolling_enable,
		  MENU_VALUE, ENABLE_SCROLL,
		  MENU_ACTION, tty2_enable_scrolling,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("textsw:menscroll")
		  0);

    disable_scroll_item =
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, tty2_scrolling_disable,
		  MENU_VALUE, DISABLE_SCROLL,
		  MENU_ACTION, tty2_disable_scrolling,
		  MENU_CLIENT_DATA, textsw,
		  HELP_INFO("textsw:mdisscroll")
		  0);

    xv_set(scroll_menu,
	   MENU_APPEND_ITEM, enable_scroll_item,
	   MENU_APPEND_ITEM, disable_scroll_item,
	   HELP_INFO("textsw:mscroll")
	   0);

    scroll_item = (Menu)
	xv_create(NULL,
		  MENUITEM,
		  MENU_STRING, "Scrolling",
		  MENU_PULLRIGHT, scroll_menu,
		  HELP_INFO("ttysw:mscroll")
		  0);

    (void) xv_set(textsw->text_menu,
		  MENU_TITLE_ITEM, "Term Pane",
		  MENU_APPEND_ITEM, history_item,
		  MENU_APPEND_ITEM, edit_item,
		  MENU_APPEND_ITEM, find_item,
		  MENU_APPEND_ITEM, extras_item,
		  MENU_APPEND_ITEM, scroll_item,
		  0);
}

/* ARGSUSED */
static void
tty2_mode_action(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
{
    Textob         *textsw = local_textsw;
    int             value = (int) menu_get(cmd_item, MENU_VALUE, 0);

    switch (value) {
      case READ_ONLY:
	textsw->read_only = TRUE;
	break;

      case EDITABLE:
	textsw->read_only = FALSE;
	break;
    }
}

/* ARGSUSED */
static void
tty2_enable_scrolling(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
/*
 * This routine should only be invoked from the item added to the ttysw menu
 * when sw is created as a termsw.  It relies on the menu argument being the
 * handle for the ttysw menu.
 */
{
    Textob         *textsw = local_textsw;

    xv_set(textsw->sbar, XV_SHOW, TRUE, 0);
    xv_set(cmd_menu, MENU_DEFAULT, 2, 0);

    textsw->enable_scrollbar = TRUE;

    /* don't believe with the current implementation there is need to descern */
    /*
     * if( textsw->is_ca_mode == FALSE ) { xv_set( textsw->sbar, XV_SHOW,
     * TRUE, 0 ); } else {
     * 
     * notice_prompt( textsw->frame, (Event *) 0, NOTICE_BUTTON_YES, "Continue",
     * NOTICE_TRIGGER, ACTION_STOP, NOTICE_MESSAGE_STRINGS, "Exiting vi will
     * enable scrolling.", 0, 0);
     * 
     * } */

}

/* ARGSUSED */
static void
tty2_disable_scrolling(cmd_menu, cmd_item)
    Menu            cmd_menu;
    Menu_item       cmd_item;
{
    Textob         *textsw = local_textsw;

    xv_set(textsw->sbar, XV_SHOW, FALSE, 0);
    xv_set(cmd_menu, MENU_DEFAULT, 1, 0);

    textsw->enable_scrollbar = FALSE;

    /* don't believe with the current implementation there is need to descern */
    /*
     * if( textsw->is_ca_mode == FALSE ) { xv_set( textsw->sbar, XV_SHOW,
     * FALSE, 0 ); } else { notice_prompt(textsw->frame, (Event *) 0,
     * NOTICE_BUTTON_YES, "Continue", NOTICE_TRIGGER, ACTION_STOP,
     * NOTICE_MESSAGE_STRINGS, "Only one termsw view can turn into a ttysw at
     * a time.", 0, 0);
     * 
     * } */
}
