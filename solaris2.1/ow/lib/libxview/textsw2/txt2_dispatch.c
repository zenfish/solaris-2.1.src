#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_dispatch.c 1.17 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_dispatch.c	-- event dispatch switch statement
 * 
 * this code represents one of the potential major code entry points for the
 * package. it handles the getting of the textsw object, with the pre-loaded
 * action information and modifiers, and the dispatch of the correct routine
 * needed for the execution of the action. note that all the names of the
 * action routines follow the name of the action token identifier in a
 * general sort of way.  from here the calls go to the txt2_cmd* files, which
 * do the dispatch of underlying code that is private to the implementation.
 */

#include	<xview_private/txt2_impl.h>
#include	<xview/notify.h>

/* forward declare all the action routines	 */
/*
 * note that all of the action routines return a status as to the correct
 * completion of the desired verb. in the current implementation there are a
 * majority of the routines that will return that they are unimplemented.
 */

static void     txt2_lookup_action();


/*
 * this is currently the prototype for simple dispatch of the action that has
 * been preset in the textsw object. This does the simple function of
 * handling the caret and the action. assuming that all goes well this will
 * be replaced when the system is up and running in a real sense.
 * 
 * Currently this is the major entry point for all the actions that are done on
 * the textsw. Any pre and post needs that are neccessary are handled within
 * this module.
 * 
 * the action and the xevent that is associated with it is passed into the
 * textsw object. if there is other information that is needed for the object
 * to correctly act on the action it is assumed (at this time) that the
 * caller has already placed that information into the body of the textsw
 * object.
 */

Pkg_private int
txt2_perform_action(textsw, xevent, action)
    Textob         *textsw;
    XEvent         *xevent;
    int             action;
{
    int             (*routine) ();
    int             status;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "txt2_perform_action");

    /* copy the info into the object */
    textsw->action = action;
    if (xevent != NULL)
	textsw->xevent = xevent;

    /* in the event the text is readonly, and this is not a valid */
    /* operation to perform, we want to fail fast. check cmd set  */
    if (textsw->read_only) {

	status = txt2_check_for_readonly(textsw);

	if (status != TEXT_SUCCESS)
	    return status;
    }
    /* we are currently blind in intelligent caret management.. :-) */
    txt2_remove_cursor(textsw);

    /* determine if normalization is needed */
    if (textsw->is_offscreen_caret)
	txt2_check_for_caret_normalization(textsw);

    /*
     * This is the grand dispatch mechanism for all actions (note that the
     * status value is not returned consistently nor is it checked after
     * setting -- to be addressed..)
     */
    txt2_lookup_action(textsw->action, &routine);

    /* dispatch the routine cooresponding to the action */
    status = (*routine) (textsw);

    /* determine if there is a need to find the cursor */
    if (textsw->is_caret_change)
	txt2_find_caret_loc(textsw);

    /* cursor goes back to the screen, any updates are done */
    txt2_render_cursor(textsw);

    /* set the last character index to the current index */
    /* if the user has just changed columns then skip..  */
    if (textsw->action != ACTION_GO_COLUMN_BACKWARD &&
	textsw->action != ACTION_GO_COLUMN_FORWARD) {
	textsw->lchar = textsw->cchar;
    }
    /* determine if there is need to change the scrollbar info */
    if (textsw->is_line_change || textsw->is_scroll_change)
	txt2_set_scrollbar(textsw);

    /* if there are paint lines outstanding, do them now 	 */
    if (textsw->is_line_pending)
	txt2_paint_flush_ulines(textsw);

    /* assume that the correct numbering of lines is voided	 */
    textsw->is_numbered = FALSE;

    /* insure that the same data is not used again - null it    */
    /* (the fields defined here are the info passing mechanism) */
    textsw->action = TEXT_ACTION_NULL;
    textsw->action_char = '\0';
    XV_BZERO(textsw->action_text, sizeof(textsw->action_text));

    /* if there is user status selected, fill in here */
    if (textsw->usr_status != NULL)
	*textsw->usr_status = status;

    return status;
}

/*
 * this is the great converter that takes the action name and converts it to
 * a like name for the routine that will handle the dispatched verbage needed
 * to process the action. note, for the addition of future actions that are
 * not done by me, that all the actions are alphabetically ordered..
 * 
 * this takes the action rather than the textsw object to make it more general
 * for debugging and other usage..
 */
static void
txt2_lookup_action(action, rroutine)
    int             action;
    int             (**rroutine) ();
{
    int             (*r) ();

    switch (action) {
      case ACTION_ADJUST:
	r = txt2_action_adjust;
	break;
      case ACTION_AGAIN:
	r = txt2_action_again;
	break;
      case ACTION_CAPS_LOCK:
	r = txt2_action_caps_lock;
	break;
      case ACTION_COPY:
	r = txt2_set_clipboard;
	break;
      case ACTION_CUT:
	r = txt2_action_cut_paste;
	break;
      case ACTION_DEFAULT_ACTION:
	r = txt2_action_default_action;
	break;
      case ACTION_EMPTY:
	r = txt2_action_empty;
	break;
      case ACTION_ERASE_CHAR_BACKWARD:
	r = txt2_erase_char_backward;
	break;
      case ACTION_ERASE_CHAR_FORWARD:
	r = txt2_erase_char_forward;
	break;
      case ACTION_ERASE_LINE_BACKWARD:
	r = txt2_erase_line_backward;
	break;
      case ACTION_ERASE_LINE_END:
	r = txt2_erase_line_end;
	break;
      case ACTION_ERASE_WORD_BACKWARD:
	r = txt2_erase_word_backward;
	break;
      case ACTION_ERASE_WORD_FORWARD:
	r = txt2_erase_word_forward;
	break;
      case ACTION_FIND_BACKWARD:
	r = txt2_find_backward;
	break;
      case ACTION_FIND_FORWARD:
	r = txt2_find_forward;
	break;
      case ACTION_GO_CHAR_BACKWARD:
	r = txt2_go_char_backward;
	break;
      case ACTION_GO_CHAR_FORWARD:
	r = txt2_go_char_forward;
	break;
      case ACTION_GO_COLUMN_BACKWARD:
	r = txt2_go_column_backward;
	break;
      case ACTION_GO_COLUMN_FORWARD:
	r = txt2_go_column_forward;
	break;
      case ACTION_GO_DOCUMENT_END:
	r = txt2_go_document_end;
	break;
      case ACTION_GO_DOCUMENT_START:
	r = txt2_go_document_start;
	break;
      case ACTION_GO_LINE_BACKWARD:
	r = txt2_go_line_backward;
	break;
      case ACTION_GO_LINE_END:
	r = txt2_go_line_end;
	break;
      case ACTION_GO_LINE_FORWARD:
	r = txt2_go_line_forward;
	break;
      case ACTION_GO_WORD_BACKWARD:
	r = txt2_go_word_backward;
	break;
      case ACTION_GO_WORD_END:
	r = txt2_go_word_end;
	break;
      case ACTION_GO_WORD_FORWARD:
	r = txt2_go_word_forward;
	break;
      case ACTION_INCLUDE_FILE:
	r = txt2_include_file;
	break;
      case ACTION_INSERT:
	r = txt2_insert;
	break;
      case ACTION_LOAD:
	r = txt2_load;
	break;
      case ACTION_MATCH_DELIMITER:
	r = txt2_match_delimiter;
	break;
      case ACTION_MENU:
	r = txt2_action_menu;
	break;
      case ACTION_PANE_DOWN:
	r = txt2_action_pane_down;
	break;
      case ACTION_PANE_UP:
	r = txt2_action_pane_up;
	break;
      case ACTION_PASTE:
	r = txt2_action_cut_paste;
	break;
      case ACTION_PROPS:
	r = txt2_props;
	break;
      case ACTION_REDO:
	r = txt2_redo;
	break;
      case ACTION_REPLACE:
	r = txt2_replace;
	break;
      case ACTION_SCROLL_PANE_DOWN:
	r = txt2_action_scroll_pane_down;
	break;
      case ACTION_SCROLL_PANE_UP:
	r = txt2_action_scroll_pane_up;
	break;
      case ACTION_SELECT:
	r = txt2_action_select;
	break;
      case ACTION_STOP:
	r = txt2_stop;
	break;
      case ACTION_STORE:
	r = txt2_store;
	break;
      case ACTION_UNDO:
	r = txt2_undo;
	break;
      case KBD_DONE:
	r = txt2_kbd_done;
	break;
      case KBD_USE:
	r = txt2_kbd_use;
	break;
      case LOC_DRAG:
	r = txt2_loc_drag;
	break;
      case SCROLLBAR_REQUEST:
	r = txt2_scrollbar_request;
	break;
      case TEXT_ACTION_FIND_PAIR:
	r = txt2_find_pair;
	break;
      case TEXT_ACTION_FIND_REPLACE:
	r = txt2_find_replace;
	break;
      case TEXT_ACTION_FIND_SELECTION:
	r = txt2_find_selection;
	break;
      case TEXT_ACTION_INSERT_PAIR:
	r = txt2_insert_pair;
	break;
      case TEXT_ACTION_INSERT_CHAR:
	r = txt2_action_insert_char;
	break;
      case TEXT_ACTION_INSERT_STRING:
	r = txt2_action_insert_string;
	break;
      case TEXT_ACTION_NORMALIZE_INSERT:
	r = txt2_normalize_insert;
	break;
      case TEXT_ACTION_NULL:
	r = txt2_null;
	break;
      case TEXT_ACTION_PROG_SELECT:
	r = txt2_action_prog_select;
	break;
      case TEXT_ACTION_PROG_DESELECT:
	r = txt2_action_prog_deselect;
	break;
      case TEXT_ACTION_PROG_SELECT_DEL:
	r = txt2_action_prog_select_delete;
	break;
      case TEXT_ACTION_PROG_SELECT_LINE:
	r = txt2_action_prog_select_line;
	break;
      case TEXT_ACTION_REMOVE_PAIR:
	r = txt2_remove_pair;
	break;
      case TEXT_ACTION_REPLACE_ALL:
	r = txt2_replace_all;
	break;
      case TEXT_ACTION_REPLACE_FIND:
	r = txt2_replace_find;
	break;
      case TEXT_ACTION_RESET_BUFFER:
	r = txt2_reset_buffer;
	break;
      case TEXT_ACTION_SAVE_FILE:
	r = txt2_save_file;
	break;
      case TEXT_ACTION_SCROLL_ABSOLUTE:
	r = txt2_action_scroll_absolute;
	break;
      case TEXT_ACTION_SCROLL_LINE_DOWN:
	r = txt2_action_scroll_line_down;
	break;
      case TEXT_ACTION_SCROLL_LINE_UP:
	r = txt2_action_scroll_line_up;
	break;
      case TEXT_ACTION_SCROLL_TO_TOP:
	r = txt2_action_scroll_to_top;
	break;
      case TEXT_ACTION_SCROLL_TO_BOTTOM:
	r = txt2_action_scroll_to_bottom;
	break;
      case TEXT_ACTION_TTY_COMMAND:
	r = txt2_tty_command;
	break;
      case TEXT_ACTION_TTY_DISABLE:
	r = txt2_tty_disable;
	break;
      case TEXT_ACTION_TTY_ENABLE:
	r = txt2_tty_enable;
	break;
      case TEXT_ACTION_TTY_INITIALIZE:
	r = txt2_tty_initialize;
	break;
      case TEXT_ACTION_TTY_PROCESS:
	r = txt2_tty_process;
	break;
      case TEXT_ACTION_TTY_TERMINATE:
	r = txt2_tty_terminate;
	break;
      case TEXT_ACTION_WIN_REFRESH:
	r = txt2_win_refresh;
	break;
      case WIN_UNMAP_NOTIFY:
	r = txt2_win_unmap_notify;
	break;
      case WIN_MAP_NOTIFY:
	r = txt2_win_map_notify;
	break;
      case WIN_REPAINT:
	r = txt2_win_repaint;
	break;
      case WIN_RESIZE:
	r = txt2_win_resize;
	break;
      default:
	r = txt2_action_unimplemented;
	break;
    }

    /* we got it! return it to the caller */
    *rroutine = r;
}
