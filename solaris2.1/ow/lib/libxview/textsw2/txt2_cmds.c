#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_cmds.c 1.14 92/03/03";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_cmds.c	-- perform the actual action commands
 * 
 * This is the set of top level dispatch routines that are called for the
 * actions associated with some condition or other inptr. All the dispatch
 * comes to this level first then either executes the logic or further
 * dispatches the command execution to a different module.
 * 
 * Certain sets of the commands are grouped elsewhere, for example all the
 * commands dealing with find and replace are in txt2_find.c
 * 
 * All of the txt2_go_* routines are in txt2_cmd_go.c
 */

#include <xview_private/txt2_impl.h>


/*ARGSUSED*/
Pkg_private int
txt2_action_again(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_action_caps_lock(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}


/*ARGSUSED*/
Pkg_private int
txt2_action_default_action(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_action_empty(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

Pkg_private int
txt2_erase_char_backward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	return txt2_delete_selection(textsw, TSEL_PRIMARY);
    else
	return txt2_delete_char_left(textsw);
}

Pkg_private int
txt2_erase_char_forward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	return txt2_delete_selection(textsw, TSEL_PRIMARY);
    else
	return txt2_delete_char_right(textsw);
}

Pkg_private int
txt2_erase_line_backward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	return txt2_delete_selection(textsw, TSEL_PRIMARY);
    else
	return txt2_delete_line_left(textsw);
}

Pkg_private int
txt2_erase_line_end(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	return txt2_delete_selection(textsw, TSEL_PRIMARY);
    else
	return txt2_delete_line_right(textsw);
}

Pkg_private int
txt2_erase_word_backward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	return txt2_delete_selection(textsw, TSEL_PRIMARY);
    else
	return txt2_delete_word_left(textsw);
}

Pkg_private int
txt2_erase_word_forward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	return txt2_delete_selection(textsw, TSEL_PRIMARY);
    else
	return txt2_delete_word_right(textsw);
}


/*
 * This is where all the normal characters go thru to get in.
 */
Pkg_private int
txt2_action_insert_char(textsw)
    Textob         *textsw;
{
    /* determine if things go thru the pty filter or normal */
    if (textsw->is_tty_mode == FALSE) {
	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    txt2_delete_selection(textsw, TSEL_PRIMARY);
	txt2_add_char(textsw, textsw->action_char);
    } else {
	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    txt2_clear_selection(textsw, TSEL_PRIMARY);
	txt2_tty_add_char(textsw, textsw->action_char);
    }

    return TEXT_SUCCESS;
}


/*
 * this is used to insert a string of characters
 */
Pkg_private int
txt2_action_insert_string(textsw)
    Textob         *textsw;
{
    int		    i;

    if (textsw->sel_start[TSEL_PRIMARY].tline) {
	if (textsw->is_tty_mode)
	    txt2_clear_selection(textsw, TSEL_PRIMARY);
	else
	    txt2_delete_selection(textsw, TSEL_PRIMARY);
    }
    for (i=0; textsw->action_text[i]; i++) {
	/* determine if things go thru the pty filter or normal */
	if (textsw->is_tty_mode == FALSE)
	    txt2_add_char(textsw, textsw->action_text[i]);
	else
	    txt2_tty_add_char(textsw, textsw->action_text[i]);
    }

    return TEXT_SUCCESS;
}

Pkg_private int
txt2_load(textsw)
    Textob         *textsw;
{
    /* zero out the buffer then include the specified file into it */
    txt2_clear_buffer(textsw);

    return txt2_include_file(textsw);
}

/*ARGSUSED*/
Pkg_private int
txt2_match_delimiter(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

Pkg_private int
txt2_action_menu(textsw)
    Textob         *textsw;
{
    /* putting up the menu ! */
    if (textsw->is_tty_mode)
	tty2_do_menu(textsw);
    else
	txt2_do_menu(textsw);

    return TEXT_SUCCESS;
}

Pkg_private int
txt2_normalize_insert(textsw)
    Textob         *textsw;
{
    TLine          *tline;
    int             count = 3;

    /*
     * this normalizes as per the original implementation to insert three
     * lines from the top. of course, this is hardcoded, but we are following
     * the older implementation to the letter of the law..
     */

    for (tline = textsw->current;
	 tline != NULL && count-- > 1;
	 tline = tline->previous);

    /* if there is a new line for the top, set accordingly */
    if (tline != NULL && tline != textsw->first_vis) {

	/* set the top, and move the caret */
	txt2_set_top_to_line(textsw, tline);
	txt2_place_current(textsw, textsw->current, textsw->cchar);
    }
    return TEXT_SUCCESS;
}

/*ARGSUSED*/
Pkg_private int
txt2_null(textsw)
    Textob         *textsw;
{
    /* this one is really tough... */
    return TEXT_SUCCESS;
}


/*
 * An ACTION_PASTE or ACTION_CUT event has been received.
 *
 * Handle (Primary) Paste, (Primary) Cut, (Secondary) Quick Copy or
 * (Secondary) Quick Move.
 */
Pkg_private int			/* returns TEXT_SUCCESS or TEXT_FAILURE */
txt2_action_cut_paste(textsw)
    Textob         *textsw;
{
    int		    index;
    int		    is_secondary; /* TRUE or FALSE */
    int		    length;
    int		    sel_format;	/* size of data element: 8, 16 or 32 bits */
    long	    sel_length; /* # of elements in selection (excluding any
				 * NULL terminating character) */
    char	   *sel_string;	/* contents of selection */
    int             status = TEXT_SUCCESS;

    if (event_is_down(textsw->event))
	return TEXT_SUCCESS;  /* Nothing happens on the down event */

    if (XGetSelectionOwner(textsw->dpy, textsw->atom.secondary) != None) {
	/* Get the contents of the Secondary Selection */
	xv_set(textsw->sel_req,
	       SEL_RANK, textsw->atom.secondary,
	       0);
	is_secondary = TRUE;
    } else if (event_action(textsw->event) == ACTION_CUT) {
	status = txt2_set_clipboard(textsw);
	if (!textsw->is_tty_mode)
	    txt2_delete_selection(textsw, TSEL_PRIMARY);
	return status;
    } else {
	/* Get the contents of the Clipboard Selection */
	xv_set(textsw->sel_req,
	       SEL_RANK_NAME, "CLIPBOARD",
	       0);
	is_secondary = FALSE;
    }

    /* First try to convert the Selection Type "FILE_NAME" */
    xv_set(textsw->sel_req,
	   SEL_TYPE_NAME, "FILE_NAME",
	   0);
    sel_string = (char *) xv_get(textsw->sel_req, SEL_DATA,
				 &sel_length, &sel_format);
    if (sel_length == SEL_ERROR) {

	/* Unable to convert "FILE_NAME": data type is ASCII string */
	xv_set(textsw->sel_req,
	       SEL_TYPE, XA_STRING,
	       0);
	
	/* Get the contents of the selection.
	 * Note: the returned string is not NULL-terminated.
	 *       'sel_length' will indicate the string's length.
	 */
	sel_string = (char *) xv_get(textsw->sel_req, SEL_DATA,
				     &sel_length, &sel_format);
	if (sel_length == SEL_ERROR) {
	    char    buf[64];
	    sprintf(buf, XV_MSG("Unable to get contents of %s selection"),
		    xv_get(textsw->sel_req, SEL_RANK_NAME));
	    xv_error(NULL,
		     ERROR_STRING, buf,
		     ERROR_PKG, TEXTSW2,
		     0);
	    window_bell(textsw->view);
	}
    }

    /* Insert the string, not more than PTEXT_LEN bytes at a time */
    for (index = 0; sel_length > 0; ) {
	length = MIN(sel_length, PTEXT_LEN);
	strncpy(textsw->action_text, &sel_string[index], length);
	txt2_action_insert_string(textsw);
	index += length;
	sel_length -= length;
    }

    /* If secondary selection, then tell the secondary selection holder
     * that we are done with the selection.  If Quick Move, first tell
     * the holder to delete the selection.
     */
    if (is_secondary) {
	int    format;
	long   length;

	if (event_action(textsw->event) == ACTION_CUT) {
	    /* Post delete request back to owner */
	    xv_set(textsw->sel_req, SEL_TYPE, textsw->atom.delete, 0);
	    (void) xv_get(textsw->sel_req, SEL_DATA, &length, &format);
	}
	/* We're done with the secondary selection */
	xv_set(textsw->sel_req, SEL_TYPE, textsw->atom.selection_end, 0);
	(void) xv_get(textsw->sel_req, SEL_DATA, &length, &format);
	if (length == SEL_ERROR) {
	    /* SunView1 secondary selection: post a SELN_YIELD request */
	    xv_set(textsw->sel_req, SEL_TYPE, textsw->atom.seln_yield, 0);
	    (void) xv_get(textsw->sel_req, SEL_DATA, &length, &format);
	}
    }
    return status;
}

/*
 * clear selection programmatically.
 */
Pkg_private int
txt2_action_prog_deselect(textsw)
    Textob         *textsw;
{
    txt2_clear_selection(textsw, TSEL_PRIMARY);
    return TEXT_SUCCESS;
}

/*
 * perform a programmatic selection
 */
Pkg_private int
txt2_action_prog_select(textsw)
    Textob         *textsw;
{
    return txt2_programmatic_select(textsw);
}

/*
 * perform a programmatic selection
 */
Pkg_private int
txt2_action_prog_select_delete(textsw)
    Textob         *textsw;
{
    return txt2_delete_selection(textsw, TSEL_PRIMARY);
}

/*
 * perform a programmatic selection
 */
Pkg_private int
txt2_action_prog_select_line(textsw)
    Textob         *textsw;
{
    TLine          *tline, *lline;
    int             lineno = textsw->action_data[0];

    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);

    txt2_align_char_count(textsw);

    for (tline = lline = textsw->first_line;
	 tline != NULL && tline->line_index <= lineno;
	 tline = tline->next)
	lline = tline;

    if (lline->line_index == lineno) {

	/* setup to select the beginning to end of line, by index */
	textsw->action_data[0] = lline->buf_index;
	textsw->action_data[1] = lline->buf_index + lline->length;

	return txt2_programmatic_select(textsw);
    }

    return TEXT_SUCCESS;
}

/*ARGSUSED*/
Pkg_private int
txt2_props(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_redo(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}


Pkg_private int
txt2_stop(textsw)
    Textob         *textsw;
{
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */

    if (!event_is_quick_copy(textsw->event) &&
	!event_is_quick_move(textsw->event))
	sel_index = TSEL_PRIMARY;
    else
	sel_index = TSEL_SECONDARY;
    txt2_clear_selection(textsw, sel_index);
    return TEXT_SUCCESS;
}


/*ARGSUSED*/
Pkg_private int
txt2_store(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_undo(textsw)
    Textob         *textsw;	/* Not implemented */
{
    return TEXT_UNIMPLM;
}

Pkg_private int
txt2_action_unimplemented(textsw)
    Textob         *textsw;
{
    if (textsw->action == TEXT_ACTION_ILLEGAL)
	xv_error(NULL,
		 ERROR_STRING, XV_MSG("illegal Textsw action"),
		 ERROR_PKG, TEXTSW2,
		 0);
    else {
	char error_string[64];
	sprintf(error_string, XV_MSG("unimplemented Textsw action (%d)"),
		textsw->action);
	xv_error(NULL,
		 ERROR_STRING, error_string,
		 ERROR_PKG, TEXTSW2,
		 0);
    }

    return TEXT_UNIMPLM;
}
