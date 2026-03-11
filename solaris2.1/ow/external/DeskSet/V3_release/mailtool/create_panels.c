#ident "@(#)create_panels.c 2.44 13 Oct 1992 Copyr 1987 Sun Micro"

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.  Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
	Government is subject to restrictions as set forth in subparagraph 
	(c)(1)(ii) of the Rights in Technical Data and Computer Software 
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
	NASA FAR Supplement. */
/*
 * Mailtool - creation of control panels
 */

#define NULLSTRING (char *) 0
#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <ctype.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#ifdef SVR4
#include <dirent.h>
#include <netdb.h>
#else
#include <sys/dir.h>
#endif SVR4

#include <xview/selection.h>
#include <xview/sel_svc.h>
#include <xview/sel_attrs.h>
#include <xview/panel.h>
#include <xview/text.h>
#include <xview/xview.h>
#include <xview/font.h>

#include "glob.h"
#include "tool.h"
#include "header.h"
#include "mle.h"
#include "instrument.h"
#include "../maillib/assert.h"

#define DEBUG_FLAG mt_debugging
#include "debug.h"

/*
 * the inactivation list is a list of items which becom deactive when
 * there is no selection
 */
static struct inactivation_list	*mt_inactivation_list;


Panel_item	file_fillin;
extern Menu	mt_menu_append_blank_item();
extern int	mt_view_proc();
extern int	mt_name_proc();
extern int	mt_cut_proc();
extern int	mt_copyshelf_proc();
extern int	mt_save_button_proc();
extern int	mt_copy_button_proc();
extern int	mt_undel_list_show();
extern int	mt_create_query();
extern int	mt_set_new_folder();
extern int	mt_props_proc();
extern int	mt_done_menu_proc();

extern int	mt_tool_width;
extern Frame	view_frame;
Menu	mt_edit_menu, mt_file_menu, mt_view_menu, mt_compose_menu;

static void	mt_create_replysw();

#define BUTTON_SPACING	5
extern int frame_refont_proc();
extern int textsw_do_menu_action();
extern int mt_reset_proc();
extern int mt_get_save_file();
extern int mt_get_copy_file();
extern int mt_new_folder_name();
extern int mt_start_header_selection_proc();
extern int mt_undel_last();
extern int mt_edit_query();

static	time_t	mt_curdir_lastread = 0;
static Menu	mt_run_query_menu = (Menu) NULL;
static Menu	mt_edit_query_menu;
extern Menu	mt_gen_hist_menu();
extern Menu	mt_gen_vac_menu();
extern Menu     mt_folder_menu_gen_proc();
extern Menu_item canvas_gen_proc();


mt_select_headers_from_menu(menu, menu_item, ie)

Menu		menu;
Menu_item	menu_item;
Event		*ie;

{
	Event *event;
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "find");

	if (menu) {
		hd = mt_get_header_data(menu);
	} else {
		ASSERT(ie);
		hd = mt_get_header_data(event_window(ie));
	}
	mt_start_header_selection_proc(hd);
}


Menu
generate_headers_popup()

{
	int		mt_view_short_header_proc();
	Menu		menu, create_reply_pulldown();
	Menu		mt_get_move_menu();
	Menu_item	tmp_item;
	int		i;

	/*
	 * Create the menu.  The MENU_CLIENT_DATA determines how the menu
	 * items go active/inactive: 
	 *	0	Always Active
	 *	1	Active only when there is a selected or current msg
	 *	2	Active only when there is stuff in the Undelete list.
	 *
	 * This is hokey, but it removes positional dependencies
	 */

        /* STRING_EXTRACTION -
         *
         * The next group of functions have to do with the frame header
         * popup.  They are the same items as used in the rest of the tool,
         * but appear in a different collection here.
         *
         * The menu is pinnable and has the title "Messages"
         *
         * It has the following menu structure:
         *
         *      Delete
	 *	Move	>
         *      Print
	 *	Load In-Box
	 *	Undelete
         *      Reply 	>
         */

	menu = xv_create(XV_NULL, MENU,
		MENU_PIN, TRUE, 

		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("Delete"), mt_del_proc,
			XV_HELP_DATA, "mailtool:DeleteItem",
			MENU_CLIENT_DATA,	1,
			0,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("Print"), mt_print_proc, 
			XV_HELP_DATA, 		"mailtool:PrintItem", 
			MENU_CLIENT_DATA,	1,
			0,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("Load In-Box"),
							mt_new_mail_proc, 
			XV_HELP_DATA, 		"mailtool:OpenIntray", 
			MENU_CLIENT_DATA,	0,
			0,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("Undelete"), mt_undel_last,
			MENU_INACTIVE,	TRUE,
			XV_HELP_DATA, "mailtool:UndeleteLastItem",
			MENU_CLIENT_DATA,	2,
			0,
		MENU_ITEM,
			MENU_PULLRIGHT_ITEM, gettext("Reply"), 
				create_reply_pulldown(),
			XV_HELP_DATA, 		"mailtool:ReplyPullright", 
			MENU_CLIENT_DATA,	1,
			0,
		MENU_TITLE_ITEM,	gettext("Messages"),
		MENU_GEN_PIN_WINDOW, mt_frame, gettext("Messages"),
		0);

	mt_copy_header_data(mt_frame, menu);

	for(i = 1; i <= (int)xv_get(menu, MENU_NITEMS); i++) {
		tmp_item = (Menu_item) xv_get(menu, MENU_NTH_ITEM, i);
		if ((int)xv_get(tmp_item, MENU_CLIENT_DATA) == 1)
			mt_add_to_inactive_list(tmp_item, FALSE);
	}

/* we always use the "expert" layout now... */
#ifdef NOVICELAYOUT
	if (mt_value("expertlayout")) {
#endif
		/*
	 	 * Add the Move menu item to the canvas popup menu
	 	 */
		tmp_item = (Menu_item)xv_create(XV_NULL, MENUITEM,
			MENU_PULLRIGHT_ITEM,gettext("Move"), mt_get_move_menu(),
			XV_HELP_DATA, "mailtool:MoveItem",
			MENU_CLIENT_DATA,	1,
			MENU_GEN_PROC, canvas_gen_proc,
			0);

		mt_add_to_inactive_list(tmp_item, FALSE);
		(void)xv_set(menu, MENU_INSERT, 2, tmp_item, 0);
#ifdef NOVICELAYOUT
	}
#endif

	return(menu);
}

mt_set_undelete_inactive(inactive)

	int	inactive;

{
	Menu	menu;
	Menu_item	tmp_item;
	int	i;
	struct header_data *hd;

	/*
	 * Set Undelete items inactive/active
	 */
	(void)xv_set(xv_get(mt_edit_menu, MENU_NTH_ITEM, 5),
				MENU_INACTIVE,	inactive,
				0);

	/*
	 * Loop through the canvas popup and find the Undelete item
	 */
	hd = mt_get_header_data(mt_frame);
	menu = (Menu)xv_get(hd->hd_canvas, WIN_MENU);
	for(i = 1; i <= (int)xv_get(menu, MENU_NITEMS); i++) {
		tmp_item = (Menu_item) xv_get(menu, MENU_NTH_ITEM, i);
		if ((int)xv_get(tmp_item, MENU_CLIENT_DATA) == 2)
			xv_set(tmp_item, MENU_INACTIVE, inactive, 0);
	}
}



static Menu
create_file_pulldown()

{
	Menu		menu;
	Menu_item	tmp_item;
	Menu    mt_mailfiles_menu;
	int	mt_filelist_show();
	int	itemnum;

        /* STRING_EXTRACTION -
         *
         * The file pulldown.  It has the following menu structure:
         *
         *      Load In-Box
         *      Print
         *      Save Changes
         *      Done
	 *	Mail Files... (in expert mode)
         *
         */

	menu = xv_create(XV_NULL, MENU, 0);

	tmp_item = xv_create(XV_NULL, MENUITEM,
		MENU_STRING,		gettext("Load In-Box"),
	        MENU_ACTION_PROC, 	mt_new_mail_proc, 
		XV_HELP_DATA, 		"mailtool:OpenIntray", 
		0);

	xv_set(menu, MENU_APPEND_ITEM, tmp_item, 0);

	define_sys_button("loadInBox", mt_new_mail_proc, 0,
		"mailtool:OpenIntray", 0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Print"),
		MENU_ACTION_PROC, 	mt_print_proc, 
		XV_HELP_DATA, 		"mailtool:PrintItem", 
		0);

	mt_add_to_inactive_list(tmp_item, FALSE);

	xv_set(menu, MENU_APPEND_ITEM, 	tmp_item, 0);

	define_sys_button("print", mt_print_proc, 0,
		"mailtool:PrintItem", 0);

	xv_set(menu,
		MENU_ITEM,
			MENU_STRING, 		gettext("Save Changes"), 
			MENU_ACTION_PROC, 	mt_commit_proc, 
			XV_HELP_DATA, 		"mailtool:CommitChanges", 
			0,
		MENU_ITEM,
			MENU_STRING,		gettext("Done"),
			MENU_ACTION_PROC,	mt_done_menu_proc,
			XV_HELP_DATA,		"mailtool:Done",
			0,
		MENU_GEN_PIN_WINDOW, mt_frame, gettext("File"),
		0);

	mt_copy_header_data(mt_frame, menu);

	define_sys_button("saveChanges", mt_commit_proc, 0,
		"mailtool:CommitChanges", 0);
	define_sys_button("done", mt_done_menu_proc, 0,
		"mailtool:Done", 0);

#ifdef NOVICELAYOUT
	if (mt_value("expertlayout")) {
#endif
		/* Make novice popup available to expert users too */
		xv_set(menu,
			MENU_ITEM,
				MENU_STRING, 	gettext("Mail Files..."), 
				MENU_ACTION_PROC, mt_filelist_show, 
				XV_HELP_DATA, 	"mailtool:FileListShow",
				0,
			0);
#ifdef NOVICELAYOUT
	}
#endif

	return(menu);
}


mt_view_short_header_proc(menu, menu_item)

	Menu		menu;
	Menu_item	menu_item;

{
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "show_short");
	/* ZZZ: too bad that we can't use menu to get header data */
	hd = mt_get_header_data(mt_frame);
	mt_view_messages(hd, TRUE);
}

mt_view_full_header_proc(menu, menu_item)

	Menu		menu;
	Menu_item	menu_item;

{
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "show_full");
	/* ZZZ: too bad that we can't use menu to get header data */
	hd = mt_get_header_data(mt_frame);
	mt_view_messages(hd, FALSE);
}

#ifdef PEM

/* function to decrypt Privacy Enhanced Mail (PEM) */
mt_decrypt_msg_proc(menu, menu_item)

	Menu		menu;
	Menu_item	menu_item;
{
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "decrypt_msg");
	/* ZZZ: too bad that we can't use menu to get header data */
	hd = mt_get_header_data(mt_frame);
	mt_decrypt_PEM_messages(hd);
}

#endif PEM

static Menu
create_view_pulldown()

{
	Menu		menu;
	Menu		submenu;
	Menu_item	tmp_item;

	submenu = xv_create(XV_NULL, MENU, 0);
	menu = xv_create(XV_NULL, MENU,
			0);

	/*
	 * Messages
	 */
        /* STRING_EXTRACTION -
         *
         * The view panel menu.  It has the following format:
         *
         *      Messages
         *              Abbreviated Header
         *              Full Header
         *      Previous
         *      Next
         *      Sort By
         *              Time and Date
         *              Sender
         *              Subject
	 *		Size
	 *		Message Number
         *      Find...
         */

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING,            gettext("Abbreviated Header"),
		MENU_ACTION_PROC,       mt_view_short_header_proc,
		XV_HELP_DATA,           "mailtool:ViewAbbrev",
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING,            gettext("Full Header"),
		MENU_ACTION_PROC,       mt_view_full_header_proc,
		XV_HELP_DATA,           "mailtool:ViewFull",
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

#ifdef PEM
	/* Add a menu item to decrypt Privacy Enhanced Mail (PEM) */

	tmp_item = xv_create(XV_NULL, MENUITEM,
		MENU_STRING,		gettext("Decrypt PEM Message"),
		MENU_ACTION_PROC,	mt_decrypt_msg_proc,
		XV_HELP_DATA,		"mailtool:ViewPEM",
		0);
	
	xv_set(submenu,
		MENU_APPEND_ITEM,	tmp_item,
		0);
	
	define_sys_button("decryptPEM", mt_decrypt_msg_proc,
		0, "mailtool:ViewPEM", 0);
#endif PEM

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_PULLRIGHT_ITEM, 	gettext("Messages"), submenu, 
		XV_HELP_DATA, 		"mailtool:ViewMessages", 
		0);

	
	define_sys_button("abbreviatedHeader", mt_view_short_header_proc,
		0, "mailtool:ViewAbbrev", 0);
	define_sys_button("fullHeader", mt_view_full_header_proc,
		0, "mailtool:ViewFull", 0);
	define_sys_button("viewMessages", 0,
		submenu, "mailtool:ViewMessages", 0);

	
	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	mt_add_to_inactive_list(tmp_item, FALSE);


	/*
	 * Previous
	 */
	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Previous"), 
		MENU_ACTION_PROC, 	mt_prev_proc, 
		XV_HELP_DATA, 		"mailtool:PreviousItem", 
		0);

	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	/*
	 * Next
	 */
	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Next"), 
		MENU_ACTION_PROC, 	mt_next_proc, 
		XV_HELP_DATA, 		"mailtool:NextItem", 
		0);

	/*
	 * Make Next the default item
	 * Why is it 3 and not 2?  I dunno!  Maybe the pushpin counts as 1
	 */
	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		MENU_DEFAULT,		4,
		0);

	
	define_sys_button("previousMessage", mt_prev_proc,
		0, "mailtool:PreviousItem", 0);
	define_sys_button("nextMessage", mt_next_proc,
		0, "mailtool:NextItem", 0);


	/*
	 * Sort By
	 */
	submenu = xv_create(XV_NULL, MENU, 0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Time and Date"), 
		MENU_CLIENT_DATA,	 "date",
		MENU_ACTION_PROC,	 mt_sort_proc, 
		XV_HELP_DATA, 		"mailtool:SortDate", 
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Sender"), 
		MENU_CLIENT_DATA,	 "from",
		MENU_ACTION_PROC,	 mt_sort_proc, 
		XV_HELP_DATA, 		"mailtool:SortSender", 
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Subject"), 
		MENU_CLIENT_DATA,	 "subject",
		MENU_ACTION_PROC,	 mt_sort_proc, 
		XV_HELP_DATA, 		"mailtool:SortSubject", 
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Size"), 
		MENU_CLIENT_DATA,	 "size",
		MENU_ACTION_PROC,	 mt_sort_proc, 
		XV_HELP_DATA, 		"mailtool:SortSize", 
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Status"), 
		MENU_CLIENT_DATA,	 "status",
		MENU_ACTION_PROC,	 mt_sort_proc, 
		XV_HELP_DATA, 		"mailtool:SortStatus", 
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Message Number"), 
		MENU_CLIENT_DATA,	 "msg_number",
		MENU_ACTION_PROC,	 mt_sort_proc, 
		XV_HELP_DATA, 		"mailtool:SortMsgno", 
		0);

	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_PULLRIGHT_ITEM, 	gettext("Sort By"), submenu, 
		XV_HELP_DATA, 		"mailtool:SortBy", 
		0);
	
	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	define_sys_button("sortByTimeAndDate", mt_sort_proc,
		0, "mailtool:SortDate", "date");
	define_sys_button("sortBySender", mt_sort_proc,
		0, "mailtool:SortSender", "from");
	define_sys_button("sortBySubject", mt_sort_proc,
		0, "mailtool:SortSubject", "subject");
	define_sys_button("sortBySize", mt_sort_proc,
		0, "mailtool:SortSize", "size");
	define_sys_button("sortByStatus", mt_sort_proc,
		0, "mailtool:SortStatus", "msg_number");
	define_sys_button("sortByMsgno", mt_sort_proc,
		0, "mailtool:SortMsgno", "msg_number");

	define_sys_button("sortMenu", 0,
		submenu, "mailtool:SortBy", 0);

	/*
	 * Find...
	 */
	tmp_item = xv_create(XV_NULL, MENUITEM,
		MENU_STRING,            gettext("Find..."),
		MENU_ACTION_PROC, mt_select_headers_from_menu,
		XV_HELP_DATA, "mailtool:SelectItem",
		0);
	define_sys_button("findButton", mt_select_headers_from_menu,
		0, "mailtool:SelectItem", 0);

	xv_set(menu,
		MENU_APPEND_ITEM,       tmp_item,
		MENU_GEN_PIN_WINDOW, mt_frame, gettext("View"), 
		0);

	mt_copy_header_data(mt_frame, menu);

	return(menu);
}


static Menu
create_edit_pulldown()

{
	Menu		menu;
	Menu		submenu;
	Menu_item	tmp_item;

	menu = xv_create(XV_NULL, MENU,
			0);

        /* STRING_EXTRACTION -
         *
         * The edit menu
         *
         *      Cut
         *      Copy
         *      Delete
         *      Undelete
         *              Last
         *              From List...
         *
         *      Properties...
         */

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Cut"), 
		MENU_ACTION_PROC, 	mt_cut_proc, 
		XV_HELP_DATA, 		"mailtool:CutItem", 
		0);

	mt_add_to_inactive_list(tmp_item, FALSE);

	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Copy"), 
		MENU_ACTION_PROC, 	mt_copyshelf_proc, 
		XV_HELP_DATA, 		"mailtool:CopyItem", 
		0);

	mt_add_to_inactive_list(tmp_item, FALSE);

	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Delete"), 
		MENU_ACTION_PROC, 	mt_del_proc, 
		XV_HELP_DATA, 		"mailtool:DeleteItem", 
		0);

	mt_add_to_inactive_list(tmp_item, FALSE);

	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		MENU_DEFAULT,		4,
		0);

	/*
	 * Undelete
	 */
	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Last"), 
		MENU_ACTION_PROC, 	mt_undel_last, 
		XV_HELP_DATA, 		"mailtool:UndeleteLastItem", 
		0);

	submenu = xv_create(XV_NULL, MENU, 0);
	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING,		gettext("From List..."),
		MENU_ACTION_PROC,	mt_undel_list_show,
		XV_HELP_DATA, 		"mailtool:UndeleteList", 
		0);
	
	xv_set(submenu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_PULLRIGHT_ITEM, 	gettext("Undelete"), submenu, 
		XV_HELP_DATA, 		"mailtool:UndeletePullright", 
		MENU_INACTIVE,		(mt_delp == NULL),
		0);
	
	xv_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	mt_menu_append_blank_item(menu);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_STRING, 		gettext("Properties..."), 
		MENU_ACTION_PROC, 	mt_props_proc, 
		XV_HELP_DATA, 		"mailtool:PropsItem", 
		0);

	xv_set(menu,
		MENU_APPEND_ITEM, 	tmp_item,
		MENU_GEN_PIN_WINDOW, mt_frame, gettext("Edit"),
		0);

	mt_copy_header_data(mt_frame, menu);

	define_sys_button("cutMessage", mt_cut_proc, 0,
		"mailtool:CutItem", 0);

	define_sys_button("copyMessage", mt_copyshelf_proc, 0,
		"mailtool:CopyItem", 0);

	define_sys_button("deleteMessage", mt_del_proc, 0,
		"mailtool:DeleteItem", 0);

	define_sys_button("undeleteLastMessage", mt_undel_last, 0,
		"mailtool:UndeleteLastItem", 0);

	define_sys_button("undeleteFromList", mt_undel_list_show, 0,
		"mailtool:UndeleteList", 0);

	define_sys_button("undeleteMenu", 0, submenu,
		"mailtool:UndeletePullright", 0);

	define_sys_button("properties", mt_props_proc, 0,
		"mailtool:PropsItem", 0);

	return(menu);
}


static Menu
create_reply_pulldown()

{
	Menu		menu;
	Menu_item	item;

        /* STRING_EXTRACTION -
         *
         * The compose menu
         *
         *      New
         *      Reply
         *              To Sender
         *              To All
         *              To Sender, Include
         *              To All, Include
         *      Forward
         *
         *      Vacation
         */

	menu = xv_create(XV_NULL, MENU,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("To Sender"), mt_reply_proc, 
			MENU_CLIENT_DATA, 0,
			XV_HELP_DATA, "mailtool:ReplySenderItem",
			0,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("To All"), mt_reply_proc, 
			MENU_CLIENT_DATA, 1,
			XV_HELP_DATA, "mailtool:ReplyAllItem",
			0,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("To Sender, Include"),
				mt_reply_proc, 
			MENU_CLIENT_DATA, 2,
			XV_HELP_DATA, "mailtool:ReplySenderIncludeItem",
			0,
		MENU_ITEM,
			MENU_ACTION_ITEM, gettext("To All, Include"),
				mt_reply_proc, 
			MENU_CLIENT_DATA, 3,
			XV_HELP_DATA, "mailtool:ReplyAllIncludeItem",
			0,
		0);

	define_sys_button("replySender", mt_reply_proc, 0,
		"mailtool:ReplySenderItem", 0);

	define_sys_button("replyAll", mt_reply_proc, 0,
		"mailtool:ReplyAllItem", 1);

	define_sys_button("replySenderInclude", mt_reply_proc, 0,
		"mailtool:ReplySenderIncludeItem", 2);

	define_sys_button("replyAllInclude", mt_reply_proc, 0,
		"mailtool:ReplyAllIncludeItem", 3);

	return(menu);
}

static Menu
create_composition_pulldown()

{
	Menu		menu, sub_menu;
	Menu_item	tmp_item;

	menu = xv_create(XV_NULL, MENU,
			0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_ACTION_ITEM, gettext("New"), mt_comp_proc,
		MENU_CLIENT_DATA, 0,
		XV_HELP_DATA,		"mailtool:ComposePullright",
		0);
		
	xv_set(menu, MENU_APPEND_ITEM, 	tmp_item, 0);

	define_sys_button("composeNew", mt_comp_proc, 0,
		"mailtool:ComposePullright", 0);

	sub_menu = create_reply_pulldown();

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_PULLRIGHT_ITEM, 	gettext("Reply"), sub_menu,
		XV_HELP_DATA,		"mailtool:ReplyPullright",
		0);
			
	xv_set(menu, MENU_APPEND_ITEM, 	tmp_item, 0);
	mt_add_to_inactive_list(tmp_item, FALSE);

	define_sys_button("replyMenu", 0, sub_menu,
		"mailtool:ReplyPullright", 0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_ACTION_ITEM,	gettext("Forward"), mt_comp_proc,
		MENU_CLIENT_DATA,	2,
		XV_HELP_DATA,		"mailtool:ForwardPullright",
		0);
		
	xv_set(menu, MENU_APPEND_ITEM, 	tmp_item, 0);
	mt_add_to_inactive_list(tmp_item, FALSE);

	define_sys_button("forwardMessage", mt_comp_proc, 0,
		"mailtool:ForwardPullright", 2);

	mt_menu_append_blank_item(menu);


	/*
	 * Vacation
	 */
	sub_menu = xv_create(XV_NULL, MENU,
		MENU_GEN_PROC, mt_gen_vac_menu,
		0);

	tmp_item = xv_create(XV_NULL, MENUITEM, 
		MENU_PULLRIGHT_ITEM, 	gettext("Vacation"), sub_menu, 
		XV_HELP_DATA, "mailtool:VacationMenu",
		0);

	define_sys_button("vacationMenu", 0, sub_menu,
		"mailtool:VacationMenu", 0);

	xv_set(menu,
		MENU_APPEND_ITEM, 	tmp_item,
		MENU_GEN_PIN_WINDOW, mt_frame, gettext("Compose"),
		0);

	mt_copy_header_data(mt_frame, menu);

	return(menu);
}

/*
 * create control panel using standard buttons, simplified layout.
 * Panel is 3 rows high, not scrollable 
 */
void
mt_create_control_panel(hd)
struct header_data *hd;
{
	Menu            menu;
	Menu_item	menu_item;
	int		n, charwidth;
	Panel_item	tmp_item, create_file_fillin();
	int     	mt_filelist_show();

	charwidth = xv_get(mt_font, FONT_COLUMN_WIDTH);

	/*
	 * Scrunch buttons closer together
	 */

        /* STRING_EXTRACTION -
         *
         * The names of the top level header panel.  It has the following
         * buttons:
         *
         *      File   View   Edit   Compose   Mail File:
         */
	xv_set(hd->hd_cmdpanel,
		WIN_COLUMN_GAP,
			(int)xv_get(hd->hd_cmdpanel, WIN_COLUMN_GAP) / 2,
		WIN_ROW_GAP,
			(int)xv_get(hd->hd_cmdpanel, WIN_ROW_GAP) / 3,
		PANEL_ITEM_X_GAP,
			(int)xv_get(hd->hd_cmdpanel,PANEL_ITEM_X_GAP) / 2,
		PANEL_ITEM_Y_GAP,
			(int)xv_get(hd->hd_cmdpanel,PANEL_ITEM_Y_GAP) / 3,
		WIN_COLUMNS,		200,
		0),

	/* create the pulldown menus for the "file" button 
	 * on the top level of the command panel.
	 */

	mt_file_menu = create_file_pulldown();
	define_sys_button("file", 0, mt_file_menu, "mailtool:FileButton", 0);
	bind_button(0, 0, gettext("File"), "file");

	mt_view_menu = create_view_pulldown();
	define_sys_button("view", 0, mt_view_menu, "mailtool:ViewButton", 0);
	bind_button(0, 1, gettext("View"), "view");

	mt_edit_menu = create_edit_pulldown();
	define_sys_button("edit", 0, mt_edit_menu, "mailtool:EditButton", 0);
	bind_button(0, 2, gettext("Edit"), "edit");

	mt_compose_menu = create_composition_pulldown();
	define_sys_button("compose", 0, mt_compose_menu,
		"mailtool:ComposeButton", 0);
	bind_button(0, 3, gettext("Compose"), "compose");

	define_sys_button("mailfiles", mt_filelist_show, 0,
		"mailtool:MailFilesButon", 0);

#ifdef NOVICELAYOUT
	if (mt_value("expertlayout")) {
#endif
		file_fillin =
			create_file_fillin(hd->hd_cmdpanel, 2 * charwidth);
		mt_create_expert_row(hd->hd_cmdpanel, 1);
#ifdef NOVICELAYOUT
	} else {
		file_fillin = NULL;

		bind_button(0, 4, gettext("Mail Files..."), "mailfiles");
	}
#endif

	commit_buttons();
}




mt_add_to_inactive_list(handle, panel_item)

Xv_opaque	handle;
int		panel_item;

{
	struct inactivation_list	*base;
	struct inactivation_list	*new_entry;

	base = mt_inactivation_list;
	
	new_entry = (struct inactivation_list *) malloc(sizeof(struct inactivation_list));
	new_entry->handle = handle;
	new_entry->panel_item = panel_item;
	new_entry->next_ptr = base;
	mt_inactivation_list = new_entry;
}

mt_deactivate_functions()
{
	struct inactivation_list	*base;

	base = mt_inactivation_list;
	while (base)
	{
		if (base->panel_item)
		{
			xv_set(base->handle, PANEL_INACTIVE, TRUE, 0);
		}
		else /* a menu item */
		{
			xv_set(base->handle, MENU_INACTIVE, TRUE, 0);
		}
		base = base->next_ptr;
	}

}

mt_activate_functions()
{
	struct inactivation_list	*base;

	base = mt_inactivation_list;

	while (base)
	{
		if (base->panel_item)
		{
			xv_set(base->handle, PANEL_INACTIVE, FALSE, 0);
		}
		else /* a menu item */
		{
			xv_set(base->handle, MENU_INACTIVE, FALSE, 0);
		}
		base = base->next_ptr;
	}

}

Menu_item
mt_menu_append_blank_item(menu)

	Menu	menu;

{
	Menu_item	tmp_item;

	tmp_item = menu_create_item(
		MENU_STRING, 		"", 
		MENU_FEEDBACK,	FALSE,
		0);

	menu_set(menu, 
		MENU_APPEND_ITEM, 	tmp_item, 
		0);

	return(tmp_item);
}

static void
reposition_callback(button, x, y)
Panel_item button;
{
	int width;
	Xv_opaque parent;

	parent = (Xv_opaque) xv_get(button, PANEL_PARENT_PANEL);
	xv_set(button, XV_X, x, XV_Y, y, 0);
	width = xv_get(button, XV_WIDTH) + xv_get(parent, WIN_ROW_GAP);

	xv_set(file_fillin, XV_X, x + width, XV_Y, y, 0);
}



static Panel_item
create_file_fillin(panel, right_pad)
	Panel	panel;
	int	right_pad;
{
	Panel_item	tmp_item;
	Menu		menu;
	extern Menu	mt_mail_file_menu_create();
	int		x_gap;

	menu = mt_mail_file_menu_create();
	tmp_item = xv_create(panel, PANEL_ABBREV_MENU_BUTTON,
		PANEL_ITEM_MENU,     menu,
		PANEL_LABEL_STRING,	gettext("Mail File:"),
		PANEL_LABEL_BOLD,	TRUE,
		XV_HELP_DATA, "mailtool:MailFileMenu",
		0);

	set_button_callback(0, 6, reposition_callback, tmp_item);

	tmp_item = xv_create(panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 	20,
		XV_HELP_DATA, "mailtool:MailFile",
		0);
	return(tmp_item);
}

mt_resize_fillin(panel, fillin)

	Panel		panel;
	Panel_item	fillin;

{
	int	width;
	int	n;

	if (fillin == NULL)
		return;

	/*
	 * Set the display width of the fillin field to extend to the
	 * right edge of the panel.  This will vary depending on how the
	 * user resizes the tool
	 */
	width = (int)xv_get(panel, XV_WIDTH) -
			(int)xv_get(fillin, PANEL_VALUE_X) - 5;

	n = width / (int)xv_get(mt_font, FONT_COLUMN_WIDTH);

	if (n < 5)
		n = 5;
	else if (n > (int)xv_get(fillin, PANEL_VALUE_STORED_LENGTH))
		n = (int)xv_get(fillin, PANEL_VALUE_STORED_LENGTH);

	(void)xv_set(fillin, PANEL_VALUE_DISPLAY_LENGTH, n, 0);

	return(n);
}


static void
create_accel(row, col, name, label, op, help)
	int row;
	int col;
	char *name;
	char *label;
	int op;
	char *help;
{

	Menu menu;

	menu = mt_short_file_menu_create(mt_frame, op, name, file_fillin);

	define_sys_button(name, 0, menu, help, 0);
	bind_button(row, col, label, name);
}


mt_create_expert_row(panel, row)

	Panel	panel;
	int	row;

{
	char *name;

	/*
	 * Create the row of accelerator buttons beneath the  File, View, Edit
	 * and Compose menu buttons.
	 */

        /* STRING_EXTRACTION -
         *
         * The names of the row of accelerator buttons beneath 
	 * the  File, View, Edit and Compose menu buttons..  
	 * It has the following buttons:
         *
         *      Done   Next   Delete   Reply
         *      
         */
	bind_button(1, 0, gettext("Done"), "done");
	bind_button(1, 1, gettext("Next"), "nextMessage");
	bind_button(1, 2, gettext("Delete"), "deleteMessage");
	bind_button(1, 3, gettext("Reply"), "replyMenu");

	create_accel(1, 6, "Move List", gettext("Move"), MT_MOVE_OP,
		"mailtool:MoveAccel");
	create_accel(1, 7, "Copy List", gettext("Copy"), MT_COPY_OP,
		"mailtool:CopyAccel");
	create_accel(1, 8, "Load List", gettext("Load"), MT_LOAD_OP,
		"mailtool:LoadAccel");

}

mt_button_label_width(button)

	Panel_item	button;

{
	int	button_width;
	static int	menu_glyph_width;

	/*
	 * PANEL_LABEL_WIDTH does not include the width of the menu glyph.
	 * This routine returns PANEL_LABEL_WIDTH + width of the menu glyph
	 *
	 * Note that menu_glyph_width is set on the first call so this
	 * routine cannot be used accurately on buttons rendered in 
	 * different fonts.
	 */
	if (menu_glyph_width == 0) {
		Menu		dummy_menu;
		Panel_item	dummy_menu_button, dummy_button;
		Panel		panel;

		/*
		 * Get the width of the menu glyph and associated whitespace.
		 * This is a gross hack, but it makes sure the value is
		 * accurate. We create 2 dummy buttons:  one with a menu
		 * glyph, the other without, and get the difference in 
		 * width.
		 */
		panel = (Panel)xv_get(button, XV_OWNER);
		dummy_button = (Panel_item)xv_create(panel, PANEL_BUTTON,
					PANEL_LABEL_STRING,	"",
					0);
		dummy_menu = (Menu)xv_create(NULL, MENU);
		dummy_menu_button = (Panel_item)xv_create(panel, PANEL_BUTTON,
					PANEL_LABEL_STRING,	"",
					PANEL_ITEM_MENU,	dummy_menu,
					0);

		menu_glyph_width = ((Rect *)xv_get(dummy_menu_button, 
						PANEL_ITEM_RECT))->r_width -
		       ((Rect *)xv_get(dummy_button, PANEL_ITEM_RECT))->r_width;

		(void)xv_destroy_safe(dummy_button);
		(void)xv_destroy_safe(dummy_menu_button);
		(void)xv_destroy_safe(dummy_menu);
	}

	button_width = (int)xv_get(button, PANEL_LABEL_WIDTH);
	if ((Menu)xv_get(button, PANEL_ITEM_MENU))
		button_width += menu_glyph_width;

	return(button_width);
}
