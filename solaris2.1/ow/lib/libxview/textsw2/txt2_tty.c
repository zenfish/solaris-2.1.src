#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_tty.c 1.16 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_tty.c	-- this is the file that executes the granular tty format
 * commands that come from the pty stream converter. here is where this stuff
 * is translated into the appropriate actions and executed.
 */


#include <xview_private/txt2_impl.h>
#include <xview_private/tty2_actions.h>

/*
 * these are the routines that are to execute the needs of the passed
 * command. note that these routines are *not* randomly named.  They are
 * based on the enumerated type of the subactions for the ttysw. These names
 * originate from the names of the actions that are associated with the
 * termcap entry for each subaction.  See tty_actions.c and man page for
 * `terminfo' for additional information.
 * 
 * Note also that all entries are alphabetically sorted!
 * 
 */

/*ARGSUSED*/
Pkg_private void
txt2_tty_auto_right_margin(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_char_to_insert(textsw)
    Textob         *textsw;
{

}

Pkg_private void
txt2_tty_clear_screen(textsw)
    Textob         *textsw;
{
    txt2_place_cursor(textsw, 0, 0);
    txt2_tty_clr_eos(textsw);
}

Pkg_private void
txt2_tty_clr_eol(textsw)
    Textob         *textsw;
{
    txt2_blank_line(textsw, textsw->current, textsw->cchar);

    txt2_paint_right(textsw, textsw->current, textsw->cchar);
}

Pkg_private void
txt2_tty_clr_eos(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;

    /* clear current line */
    txt2_tty_clr_eol(textsw);

    /* clear the rest of screen content */
    txt2_clear_from_line(textsw, textsw->cline + 1);

    /* clear interal content of the lines */
    for (tline = tline->next;
	 tline != NULL && IS_LINE_CA(tline);
	 tline = tline->next)
	txt2_blank_line(textsw, tline, 0);
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_columns(textsw)
    Textob         *textsw;
{
    /* nothing to do */
}


Pkg_private void
txt2_tty_delete_character(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;

    strcpy(&tline->text[textsw->cchar], &tline->text[textsw->cchar + 1]);

    tline->text[tline->length - 1] = ' ';

    txt2_paint_right(textsw, textsw->current, textsw->cchar);
}

Pkg_private void
txt2_tty_delete_line(textsw)
    Textob         *textsw;
{
    /* call the multi line one with the correct data setting */
    textsw->action_data[0] = 1;

    txt2_tty_parm_delete_line(textsw);
}

Pkg_private void
txt2_tty_enter_bold_mode(textsw)
    Textob         *textsw;
{
    textsw->text_attr_mode |= TEXT_BOLD;
}

/*
 * this is a big one -- it converts the handling of the stream to the
 * fullscreen mode. the buffers and the actions that are now expected are all
 * for screen activity.
 */
Pkg_private void
txt2_tty_enter_ca_mode(textsw)
    Textob         *textsw;
{
    Ttysw          *ttysw = textsw->tty_object;
    TLine          *lline;
    char           *blanks;
    char           *attr;
    int             i;

    /* if we are already in the ca mode then keep usage count */
    if (textsw->is_ca_mode) {
	ttysw->ca_mode_count++;
	return;
    }
    /*
     * we need to allocate a new screen of lines that will be used for
     * interactivity. we also need to understand that all lines in this mode
     * will have properties for bold, underline and inversion (at least). the
     * lines defined herein will be deleted when the ca mode is exited.
     */

    /* change the textsw object with new info */
    textsw->is_ca_mode = TRUE;
    textsw->text_attr_mode = TEXT_PLAIN;
    textsw->last_before_ca = textsw->first_vis;

    /* have to worry about nesting of ca mode requests */
    ttysw->ca_mode_count = 1;

    /** create the line buffer **/
    lline = textsw->last_line;

    /* return pointers to fresh parameter strings of blank and plain */
    txt2_blanks(textsw->view_width_chars - 1, &blanks, &attr);

    /* disable screen rendering of lines */
    textsw->is_nonvisible = TRUE;

    for (i = 0; i < textsw->view_height_lines; i++)
	txt2_append_line(textsw, blanks);

    /* enable screen rendering of lines */
    textsw->is_nonvisible = FALSE;

    /* mark the first line that is ca */
    if (lline->next != NULL) {
	lline = lline->next;
	lline->flags |= TEXT_FIRST_CA;
    }

    /* we have a new relocation */
    txt2_clear_all(textsw);
    txt2_set_top_to_line(textsw, lline);
    txt2_place_cursor(textsw, 0, 0);

    /* set the non-remote mode */
    tty2_set_tty_mode(ttysw, pty_local);

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_enter_insert_mode(textsw)
    Textob         *textsw;
{
    printf("enter insert mode!\n");
}

Pkg_private void
txt2_tty_enter_reverse_mode(textsw)
    Textob         *textsw;
{
    textsw->text_attr_mode |= TEXT_INVERSE;
}

Pkg_private void
txt2_tty_enter_underline_mode(textsw)
    Textob         *textsw;
{
    textsw->text_attr_mode |= TEXT_UNDERLINE;
}

Pkg_private void
txt2_tty_exit_attr_mode(textsw)
    Textob         *textsw;
{
    textsw->text_attr_mode = TEXT_PLAIN;
}


/*
 * undoes all the stuff that is done when entered.
 */
Pkg_private void
txt2_tty_exit_ca_mode(textsw)
    Textob         *textsw;
{
    Ttysw          *ttysw = textsw->tty_object;
    TLine          *tline, *lline, *xline;
    short           done = FALSE;

    /* there was a user error? */
    if (!textsw->is_ca_mode)
	return;

    /*
     * because the rules aren't as set as I would expect, we can't depend on
     * matched pairs of ti/te escape sequences. therefore when the te
     * sequence is found we will assume there is no nesting and just get the
     * guy out of the ca mode.
     */

    /* check to see if there is nesting of the count */
    /*
     * if( --ttysw->ca_mode_count > 0 ) return;
     */
    /* kill off all the lines that we have */
    for (tline = textsw->last_before_ca;
	 tline != NULL && !done;
	 tline = tline->next) {

	/* determine next line and if done */
	if (IS_FIRST_CA(tline)) {
	    lline = tline;
	    done = TRUE;
	}
    }

    /* this should never happen */
    if (!done) {
	xv_error(NULL,
		 ERROR_STRING,
	  XV_MSG("internal error: logic error exiting cursor-addressable mode"),
		 ERROR_PKG, TEXTSW2,
		 0);
	return;
    }
    /* save this for now */
    xline = lline->previous;

    /* kill all the lines, easy way */
    while (lline != NULL) {
	tline = lline->next;
	txt2_destroy_line(lline);
	lline = tline;
	textsw->total_lines--;
    }

    /* reset the end correctly */
    xline->next= NULL;
    textsw->last_line = xline;
    textsw->is_line_change = TRUE;

    /* we have a new relocation */
    txt2_clear_all(textsw);
    txt2_set_top_to_line(textsw, textsw->last_before_ca);
    txt2_cursor_to_pane_end(textsw);

    /* change the textsw object with new info */
    textsw->is_ca_mode = FALSE;
    textsw->text_attr_mode = TEXT_PLAIN;
    textsw->last_before_ca = NULL;

    /* reset this (above commented out for now) */
    ttysw->ca_mode_count = 0;

    /* set the remote mode */
    tty2_set_tty_mode(ttysw, pty_remote);
}

Pkg_private void
txt2_tty_form_feed(textsw)
    Textob         *textsw;
{
    /* different if we are in ca or normal mode */
    if (textsw->is_ca_mode) {
	txt2_place_cursor(textsw, 0, 0);
	txt2_tty_clr_eos(textsw);
    } else {
	txt2_append_line(textsw, "");
	txt2_set_top_to_line(textsw, textsw->last_line);
	txt2_place_cursor(textsw, 0, 0);
    }
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_has_meta_key(textsw)
    Textob         *textsw;
{

}

Pkg_private void
txt2_tty_insert_character(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;

    /* insert N blank characters */
    strcpy(txt2_scratch, &tline->text[textsw->cchar]);

    txt2_scratch[strlen(txt2_scratch) - 1] = '\0';

    /* changes to the cchar are defered to enable partial line repaint */

    tline->text[textsw->cchar] = ' ';

    strcpy(&tline->text[textsw->cchar + 1], txt2_scratch);

    txt2_paint_right(textsw, textsw->current, textsw->cchar);
}

Pkg_private void
txt2_tty_insert_line(textsw)
    Textob         *textsw;
{
    /* call the parameter one with single line parameter */

    textsw->action_data[0] = 1;

    txt2_tty_parm_insert_line(textsw);
}

Pkg_private void
txt2_tty_key_address(textsw)
    Textob         *textsw;
{
    txt2_place_cursor(textsw,
		      textsw->action_data[0] - 1,
		      textsw->action_data[1] - 1);
}

Pkg_private void
txt2_tty_key_down(textsw)
    Textob         *textsw;
{
    /* only go down if not on the last line already */
    if (textsw->current != textsw->last_vis) {
	textsw->current = textsw->current->next;
	textsw->cline++;
    }
}

Pkg_private void
txt2_tty_key_home(textsw)
    Textob         *textsw;
{
    txt2_place_cursor(textsw, 0, 0);
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f1(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f2(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f3(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f4(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f5(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f6(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f7(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f8(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_key_f9(textsw)
    Textob         *textsw;
{

}

Pkg_private void
txt2_tty_key_left(textsw)
    Textob         *textsw;
{
    /* Move the insert point one character to the left
     * (toward the beginning of the line)
     */
    if (textsw->cchar > 0)
	textsw->cchar--;
}


Pkg_private void
txt2_tty_key_right(textsw)
    Textob         *textsw;
{
    /* Move the insert point one character to the right
     * (toward the end of the line)
     */
    if (textsw->cchar < (int) textsw->current->length)
	textsw->cchar++;
}

Pkg_private void
txt2_tty_key_up(textsw)
    Textob         *textsw;
{
    /* only go up if not already at top of screen */
    if (textsw->cline > 0) {
	textsw->current = textsw->current->previous;
	textsw->cline--;
    }
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_lines(textsw)
    Textob         *textsw;
{
    /* nothing to do */
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_move_insert_mode(textsw)
    Textob         *textsw;
{
    printf("move_insert mode!\n");
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_move_standout_mode(textsw)
    Textob         *textsw;
{

}

Pkg_private void
txt2_tty_parm_dch(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    int             number = textsw->action_data[0];

    strcpy(&tline->text[textsw->cchar],
	       &tline->text[textsw->cchar + number]);

    while (number-- > 0)
	tline->text[tline->length - number] = ' ';

    txt2_paint_right(textsw, textsw->current, textsw->cchar);
}

Pkg_private void
txt2_tty_parm_delete_line(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    TLine          *nline = tline;
    int             number = textsw->action_data[0];
    int             count = number;

    /* this determines the correct outcome and does it in a single shot */

    /* find the start of the next good line */
    while (count-- > 0 && nline != NULL)
	nline = nline->next;

    /* copy lines below up to new places */
    if (nline != NULL) {
	do {
	    txt2_strcpy_line(nline, tline);

	    nline = nline->next;
	    tline = tline->next;
	}
	while (nline != NULL);

	txt2_copy_lines(textsw, textsw->cline + number, textsw->cline,
		       textsw->view_height_lines - textsw->cline - number - 1);

	/* clear out what we had before */
	for (count = number, nline = textsw->last_vis;
	     count > 0 && nline != NULL;
	     count--, nline = nline->previous) {

	    txt2_blank_line(textsw, nline, 0);
	}

	/* repaint rest of screen from the current down */
	txt2_paint_from_line( textsw, textsw->cline );
    }
}

Pkg_private void
txt2_tty_parm_ich(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    int             number = textsw->action_data[0];
    int             count = 0;

    /* insert N blank characters */
    strcpy(txt2_scratch, &tline->text[textsw->cchar]);

    txt2_scratch[strlen(txt2_scratch) - number] = '\0';

    /* changes to the cchar are defered to enable partial line repaint */
    while (number-- > 0)
	tline->text[textsw->cchar + count++] = ' ';

    strcpy(&tline->text[textsw->cchar + count], txt2_scratch);

    txt2_paint_right(textsw, textsw->current, textsw->cchar);

    /* textsw->cchar	+= count; cursor doesn't move! */
}

Pkg_private void
txt2_tty_parm_insert_line(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->last_vis;
    TLine          *nline = tline;
    int             number = textsw->action_data[0];
    int             count = number;
    short           done = FALSE;

    /* just in case this is a noop */
    if (number < 1)
	return;

    /* this determines the correct outcome and does it in a single shot */
    /* note that we have to copy the lines starting at the bottom first */

    /* find the start of the Nth up from the bottom */
    while (count-- > 0 && tline != textsw->first_vis)
	tline = tline->previous;

    /* copy lines down to new places */
    do {
	/* printf("copy %s to %s\n", tline->text, nline->text ); */

	txt2_strcpy_line(tline, nline);

	if (tline == textsw->current)
	    done = TRUE;

	tline = tline->previous;
	nline = nline->previous;
    }
    while (done == FALSE);

    txt2_copy_lines(textsw, textsw->cline, textsw->cline + number,
		   textsw->view_height_lines - textsw->cline - number - 1);

    /* clear out what we had before */
    for (count = 0, tline = textsw->current;
	 count < number && tline != NULL;
	 count++, tline = tline->next) {

	txt2_blank_line(textsw, tline, 0);
	txt2_clear_line_rect(textsw, textsw->cline + count);
    }

    /* repaint rest of screen from the current down */
    /* txt2_paint_from_line( textsw, textsw->cline ); */
}

Pkg_private void
txt2_tty_parm_up_cursor(textsw)
    Textob         *textsw;
{
    int             number = textsw->action_data[0];

    /* repeated up cursor */
    while (number-- > 0)
	txt2_cursor_up(textsw);
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_reset_all(textsw)
    Textob         *textsw;
{

}

/*ARGSUSED*/
Pkg_private void
txt2_tty_ring_bell(textsw)
    Textob         *textsw;
{
    window_bell(textsw->view);
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_tab_char(textsw)
    Textob         *textsw;
{
    printf("tty_tab character!\n");
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_unimplemented(textsw)
    Textob         *textsw;
{
    printf("unimplemented item\n");
}

/*ARGSUSED*/
Pkg_private void
txt2_tty_up_half_line(textsw)
    Textob         *textsw;
{

}
