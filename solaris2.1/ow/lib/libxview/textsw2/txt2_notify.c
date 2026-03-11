#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_notify.c 1.14 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_notify.c		- handles notifier events
 */

#include	<xview_private/txt2_impl.h>

Xv_public char xv_iso_cancel;

static int	txt2_notify_translate_event();


/*
 * This is where the textsw view events come in and are processed.
 */
Pkg_private Notify_value
txt2_notify_view_event(textsw_view, event, arg, type)
    Textsw_view     textsw_view;
    Event          *event;
    Notify_arg      arg;
    Notify_event_type type;
{
    static Textsw_view last_view = NULL;
    static Textsw   textsw_pub = NULL;
    Textob         *textsw;
    int             textsw_action = TEXT_ACTION_NULL;
    XEvent         *xevent = event->ie_xevent;

    /* we have the view information cached here */
    if (textsw_view != last_view) {
	textsw_pub = xv_get(textsw_view, WIN_PARENT, 0);
	last_view = textsw_view;
    }

    textsw = TEXTSW_PRIVATE(textsw_pub);

    /* Check that we have a valid textsw pointer */
    txt2_check_object_integrity(textsw, "txt2_notify_view_event");

    /* turn of events, the notifier event becomes part of textsw object */
    textsw->event = event;
    textsw->xevent = xevent;

    /* Skip all up events events except PASTE-up and CUT-up */
    if (event_is_up(event) &&
	!(event_action(event) == ACTION_PASTE ||
	  event_action(event) == ACTION_CUT))
	return notify_next_event_func((Notify_client) textsw_view,
				      (Notify_event) event, arg, type);

    /* Pick off the keystrokes first.
     *    Note: We don't use event_is_iso(event) because we don't translate
     *		modified ISO characters into XView semantic actions in terminal
     *		emulation (tty) mode.  event_is_iso() uses event->action instead
     *		of event->ie_code.
     */
    if (textsw->is_tty_mode &&
	event_id(event) >= ISO_FIRST && event_id(event) <= ISO_LAST) {
	    /* There is no filtering of ISO characters for the
	     * terminal emulation mode.
	     */
	    textsw_action = TEXT_ACTION_INSERT_CHAR;
	    textsw->action_char = event->ie_code;
    } else
	textsw_action = txt2_notify_translate_event(textsw,
						    event_action(event));

    /* If no Textsw action has been found, check for ASCII and function
     * key mappings via keymap tables.
     */
    if (textsw_action == TEXT_ACTION_NULL) {
	if (text_return_action_for_key(textsw) == TEXT_SUCCESS) {
	    textsw_action = textsw->action;
	    textsw->action_char = event->ie_code;
	} else if (text_return_action_for_misc_key(textsw) == TEXT_SUCCESS)
	    textsw_action = textsw->action;
    }

    /* perform anything we have determined */
    if (textsw_action != TEXT_ACTION_NULL)
	(void) txt2_perform_action(textsw, xevent, textsw_action);

    /* Pass the event on to the next event handler */
    return notify_next_event_func((Notify_client) textsw_view,
				  (Notify_event) event, arg, type);
}



/*
 * these routines are used to watch what's happening with the pty input
 * stream using the notifier. the stuff from the pty comes when it wants to
 * so we have to be able to grab it and run with it on demand.
 */
/*ARGSUSED*/
static void
txt2_notify_process_pipe(textsw_public, fd)
    Textsw          textsw_public;
    int             fd;
{
    txt2_perform_action(TEXTSW_PRIVATE(textsw_public), NULL,
			TEXT_ACTION_TTY_PROCESS);
}

Pkg_private void
txt2_notify_start_pipe_watch(textsw)
    Textob         *textsw;
{
    Ttysw          *ttysw = textsw->tty_object;

    notify_set_input_func(TEXTSW_PUBLIC(textsw),
			  (Notify_func) txt2_notify_process_pipe,
			  ttysw->pfd);
}

Pkg_private void
txt2_notify_stop_pipe_watch(textsw)
    Textob         *textsw;
{
    Ttysw          *ttysw = textsw->tty_object;

    notify_set_input_func(TEXTSW_PUBLIC(textsw),
			  NOTIFY_FUNC_NULL,
			  ttysw->pfd);
}





/*
 * table lookup of event action translation
 */
static int
txt2_notify_translate_event(textsw, event_type)
    Textob         *textsw;
    int             event_type;
{
    int             action = TEXT_ACTION_NULL;

    /* determine what we want to do */
    switch (event_type) {
      case ACTION_ADJUST:
      case ACTION_AGAIN:
      case ACTION_CAPS_LOCK:
      case ACTION_COPY:
      case ACTION_CUT:
      case ACTION_DEFAULT_ACTION:
      case ACTION_EMPTY:
      case ACTION_ERASE_CHAR_BACKWARD:
      case ACTION_ERASE_CHAR_FORWARD:
      case ACTION_ERASE_LINE_BACKWARD:
      case ACTION_ERASE_LINE_END:
      case ACTION_ERASE_WORD_BACKWARD:
      case ACTION_ERASE_WORD_FORWARD:
      case ACTION_FIND_BACKWARD:
      case ACTION_FIND_FORWARD:
      case ACTION_GO_DOCUMENT_END:
      case ACTION_GO_DOCUMENT_START:
      case ACTION_GO_LINE_BACKWARD:
      case ACTION_GO_LINE_END:
      case ACTION_GO_LINE_FORWARD:
      case ACTION_GO_WORD_BACKWARD:
      case ACTION_GO_WORD_END:
      case ACTION_GO_WORD_FORWARD:
      case ACTION_INCLUDE_FILE:
      case ACTION_LOAD:
      case ACTION_MATCH_DELIMITER:
      case ACTION_MENU:
      case ACTION_PANE_DOWN:
      case ACTION_PANE_UP:
      case ACTION_PASTE:
      case ACTION_PROPS:
      case ACTION_REDO:
      case ACTION_REPLACE:
      case ACTION_SCROLL_PANE_DOWN:
      case ACTION_SCROLL_PANE_UP:
      case ACTION_SELECT:
      case ACTION_SELECT_FIELD_BACKWARD:
      case ACTION_SELECT_FIELD_FORWARD:
      case ACTION_STOP:
      case ACTION_STORE:
      case ACTION_UNDO:
      case KBD_DONE:
      case KBD_USE:
      case LOC_DRAG:
      case SCROLLBAR_REQUEST:
      case WIN_MAP_NOTIFY:
      case WIN_REPAINT:
      case WIN_RESIZE:
      case WIN_UNMAP_NOTIFY:
	action = event_type;
	break;

      case ACTION_GO_CHAR_BACKWARD:
      if (textsw->is_tty_mode) {
	    /* Translate key into the "kl" (left arrow key) string
	     * specified in /etc/termcap for a "sun" terminal.
	     * For this to work, the "term" shell variable must
	     * be set to "sun" or "sun-cmd", which it is by default.
	     */
	    strcpy(textsw->action_text, "\033[D");
	    action = TEXT_ACTION_INSERT_STRING;
	} else
	    action = event_type;
	break;

      case ACTION_GO_CHAR_FORWARD:
      if (textsw->is_tty_mode) {
	    /* Translate key into the "kr" (right arrow key) string
	     * specified in /etc/termcap for a "sun" terminal.
	     * For this to work, the "term" shell variable must
	     * be set to "sun" or "sun-cmd", which it is by default.
	     */
	    strcpy(textsw->action_text, "\033[C");
	    action = TEXT_ACTION_INSERT_STRING;
	} else
	    action = event_type;
	break;

      case ACTION_GO_COLUMN_BACKWARD:
      if (textsw->is_tty_mode) {
	    /* Translate key into the "ku" (up arrow key) string
	     * specified in /etc/termcap for a "sun" terminal.
	     * For this to work, the "term" shell variable must
	     * be set to "sun" or "sun-cmd", which it is by default.
	     */
	    strcpy(textsw->action_text, "\033[A");
	    action = TEXT_ACTION_INSERT_STRING;
	} else
	    action = event_type;
	break;

      case ACTION_GO_COLUMN_FORWARD:
	if (textsw->is_tty_mode) {
	    /* Translate key into the "kd" (down arrow key) string
	     * specified in /etc/termcap for a "sun" terminal.
	     * For this to work, the "term" shell variable must
	     * be set to "sun" or "sun-cmd", which it is by default.
	     */
	    strcpy(textsw->action_text, "\033[B");
	    action = TEXT_ACTION_INSERT_STRING;
	} else
	    action = event_type;
	break;

      default:
	/* Note: This routine is not called in TTY mode. */
	if (event_type == xv_iso_cancel)
	    action = ACTION_STOP;  /* ACTION_STOP = ACTION_CANCEL */
	break;
    }

    return action;
}
