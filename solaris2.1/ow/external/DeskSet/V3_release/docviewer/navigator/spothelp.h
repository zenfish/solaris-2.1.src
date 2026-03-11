#ifndef	_SPOTHELP_H
#define	_SPOTHELP_H

#ident "@(#)spothelp.h	1.11 91/10/03 Copyright 1990 Sun Microsystems, Inc."


/*
 * Navigator "Spot Help" definitions.
 */


/*
 * Spot help for the main panel buttons: "View", "Print", and "New Bookmark".
 */
#define	VIEW_BUTTON_HELP		"navigator:view_button"
#define	PRINT_BUTTON_HELP		"navigator:print_button"
#define	NEW_BOOKMARK_BUTTON_HELP	"navigator:new_bookmark_button"
#define	PRINT_SELECTION_MENU_ITEM_HELP	"navigator:print_selection_menu_item"
#define	PRINT_PAGE_MENU_ITEM_HELP	"navigator:print_page_menu_item"

/*
 * Spot help for main window background for the 3 major modes.
 */
#define	MODE_TOC_HELP			"navigator:mode_toc"
#define	MODE_SEARCH_HELP		"navigator:mode_search"
#define	MODE_BOOKMARK_HELP		"navigator:mode_bookmark"
#define	MODE_TOC_HELP1			"navigator:mode_toc1"
#define	MODE_SEARCH_HELP1		"navigator:mode_search1"
#define	MODE_BOOKMARK_HELP1		"navigator:mode_bookmark1"

/*
 * Spot help for the mode select buttons: differs depending on the current mode
 */
#define	MODE_BUTTON_TOC_HELP		"navigator:mode_button_toc"
#define	MODE_BUTTON_SEARCH_HELP		"navigator:mode_button_search"
#define	MODE_BUTTON_BOOKMARK_HELP	"navigator:mode_button_bookmark"

/*
 * TOC-mode spot help: ancestor list and contents list.
 */
#define	TOC_ANCESTOR_HELP		"navigator:toc_ancestor"
#define	TOC_CONTENTS_HELP		"navigator:toc_contents"

/*
 * Search-mode spot help.
 */
#define	SEARCH_QUERYWIN_HELP		"navigator:search_querywin"
#define	SEARCH_FULL_BUTTON_HELP		"navigator:search_full_button"
#define	SEARCH_PARTIAL_BUTTON_HELP	"navigator:search_partial_button"
#define	SEARCH_HISTORY_BUTTON_HELP	"navigator:search_history_button"
#define	SEARCH_PROPS_BUTTON_HELP	"navigator:search_props_button"
#define	SEARCH_HITLIST_HELP		"navigator:search_hitlist"

/*
 * Spot help for Search history popup window.
 */
#define	SEARCH_HISTORY_HELP		"navigator:search_history"

/*
 * Spot help for Search Properties sheet.
 */
#define	SEARCH_PROPS_HELP		"navigator:search_props"
#define	SEARCH_PROPS_SCOPE_TOGGLE_HELP	"navigator:search_props_scope_toggle"
#define	SEARCH_PROPS_SCOPE_LIST_HELP	"navigator:search_props_scope_list"
#define	SEARCH_PROPS_TITLES_TOGGLE_HELP	"navigator:search_props_titles_toggle"
#define	SEARCH_PROPS_FIRST_DOC_HELP	"navigator:search_props_first_doc"
#define	SEARCH_PROPS_WILDCARD_HELP	"navigator:search_props_wildcard"
#define	SEARCH_PROPS_APPLY_BUTTON_HELP	"navigator:search_props_apply_button"
#define	SEARCH_PROPS_RESET_BUTTON_HELP	"navigator:search_props_reset_button"

/*
 * Bookmark-mode spot help.
 */
#define	BOOKMARK_LIST_HELP		"navigator:bookmark_list"
#define	BOOKMARK_COMMENT_HELP		"navigator:bookmark_comment"
#define	BOOKMARK_EDIT_BUTTON_HELP	"navigator:bookmark_edit_button"
#define	BOOKMARK_DELETE_BUTTON_HELP	"navigator:bookmark_delete_button"

/*
 * Spot help for 'New Bookmark' popup window.
 */
#define	BMNEW_HELP			"navigator:bmnew"
#define	BMNEW_TITLE_HELP		"navigator:bmnew_title"
#define	BMNEW_COMMENT_HELP		"navigator:bmnew_comment"
#define	BMNEW_CREATE_BUTTON_HELP	"navigator:bmnew_create_button"

/*
 * Spot help for 'Edit Bookmark' popup window.
 */
#define	BMEDIT_HELP			"navigator:bmedit"
#define	BMEDIT_TITLE_HELP		"navigator:bmedit_title"
#define	BMEDIT_COMMENT_HELP		"navigator:bmedit_comment"
#define	BMEDIT_SAVE_BUTTON_HELP		"navigator:bmedit_save_button"

/*
 * Spot help for 'Print' popup window.
 */
#define	PRINTWIN_HELP			"navigator:printwin"
#define	PRINTWIN_LIST_HELP		"navigator:printwin_list"
#define	PRINTWIN_COPIES_HELP		"navigator:printwin_copies"
#define	PRINTWIN_TOTAL_PAGES_HELP	"navigator:printwin_total_pages"
#define	PRINTWIN_DESTINATION_HELP	"navigator:printwin_destination"
#define	PRINTWIN_PATHNAME_HELP		"navigator:printwin_pathname"
#define	PRINTWIN_FILENAME_HELP		"navigator:printwin_filename"
#define	PRINTWIN_PRINTER_NAME_HELP	"navigator:printwin_printer_name"
#define	PRINTWIN_PAGE_ORDER_HELP	"navigator:printwin_page_order"
#define	PRINTWIN_BUTTON_HELP		"navigator:printwin_button"

// Spot help for main Property Sheet
//
#define	PROPS_HELP			"navigator:props"
#define	PROPS_LANGUAGE_CHOICES_HELP	"navigator:props_language_choices"
#define	PROPS_APPLY_BUTTON_HELP		"navigator:props_apply_button"
#define	PROPS_RESET_BUTTON_HELP		"navigator:props_reset_button"

#endif	_SPOTHELP_H
