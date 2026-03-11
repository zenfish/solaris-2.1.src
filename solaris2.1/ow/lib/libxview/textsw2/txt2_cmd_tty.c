#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_cmd_tty.c 1.10 91/09/13";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_cmd_tty.c	-- this is the set of glue routines that take the tty
 * format commands that come through the textsw and convert them to what is
 * needed for the tty/pty connection. this is where the text interacts with
 * the tty code.
 * 
 * this module directly interacts with the supporting ttysw code needed.
 */

#include <xview_private/txt2_impl.h>
#include <xview_private/tty2_actions.h>


static void	txt2_tty_lockin_top();
static void     txt2_lookup_ttysw_subaction();
static void	tty2_debug_output_info();



Pkg_private int
txt2_tty_initialize(textsw)
    Textob         *textsw;
{
    Ttysw          *newttysw;
    int             status = TEXT_SUCCESS;

    /* insure that this isn't already called */
    if (textsw->is_tty_inited == FALSE) {

	/* create the tty object and hang it off the textsw obj */

	/* if there is some program that is desired rather than */
	/* the default login shell it is setup in action_text	 */

	status = tty2_init_ttysw(textsw, &newttysw, textsw->action_text);

	/* copy the object pointer to the textsw object */
	if (status == TTY_SUCCESS) {
	    textsw->tty_object = newttysw;
	    textsw->is_tty_inited = TRUE;
	}
    }
    return status;
}

Pkg_private int
txt2_tty_terminate(textsw)
    Textob         *textsw;
{
    /* allow sloppy programming */
    if (textsw->is_tty_inited) {

	/* free up all the tty stuff (anything pending dies) */
	tty2_term_ttysw(textsw->tty_object);

	/* clear everything out */
	textsw->tty_object = NULL;
	textsw->is_tty_inited = FALSE;
	textsw->is_tty_mode = FALSE;
    }
    return TEXT_SUCCESS;
}

/*
 * the following simply turn on/off all the processing that is done with the
 * ttysw pty/tty connection. (they may not be needed in the long term - but
 * for now..)
 */
Pkg_private int
txt2_tty_disable(textsw)
    Textob         *textsw;
{
    /* flush anything that may be coming in the pty */
    if (textsw->is_pty_pending == TRUE)
	txt2_tty_process(textsw);

    txt2_notify_stop_pipe_watch(textsw);

    textsw->is_tty_mode = FALSE;

    return TEXT_SUCCESS;
}

Pkg_private int
txt2_tty_enable(textsw)
    Textob         *textsw;
{
    if (textsw->is_tty_inited == TRUE) {
	textsw->is_tty_mode = TRUE;

	txt2_notify_start_pipe_watch(textsw);
    }
    return TEXT_SUCCESS;
}

/*
 * this routine is where all the input chars that are read from the user are
 * pumped through to the pty. they are written then the `pending' flag is set
 * to indicate there may be information to read back from the pty connection.
 * 
 * currently we assume there is nothing that is done with errors.
 */
Pkg_private void
txt2_tty_add_char(textsw, cchar)
    Textob         *textsw;
    char            cchar;
{
    Ttysw          *ttysw = textsw->tty_object;
    int             status;

    /* this doesn't really take advantage of the write buffering... */
    status = tty2_write_a_byte(ttysw, cchar);

    if (status == TTY_SUCCESS) {
	status = tty2_flush_write_buffers(ttysw);

	textsw->is_pty_pending = TRUE;
    }
}

/*
 * this routine is a generic call that is done to perform all the processing
 * that may exist in the ttysw input buffer. this reads all the commands
 * needed from the pty input buffer and then converts them into the coores-
 * ponding actions that are needed for the execution of all the little things
 * that are needed. Note that this interacts with the routine that is in the
 * tty code to handle the creation of the command that is needed for
 * generation of the commands we need.
 */

Pkg_private int
txt2_tty_process(textsw)
    Textob         *textsw;
{
    Ttysw          *ttysw = textsw->tty_object;
    int             status = TEXT_SUCCESS;

    /* read from the pty connection until done */
    do {
	status = tty2_read_action(ttysw);

	/* if we have something dispatch it */
	if (status == TTY_SUCCESS) {

	    status = txt2_tty_command(textsw);
	}
    }
    while (status == TEXT_SUCCESS);

    /* if there is nothing to read it's ok status...  */
    /* also reset fact that there is stuff to process */
    if (status == TTY_ERR_PTY_READ) {

	/* there is nothing available to read now */
	textsw->is_pty_avail = FALSE;

	status = TEXT_SUCCESS;
    }
    return status;
}


/*
 * this is used to process a single command that has been put into the textsw
 * object for execution. it determines what needs to be done and then
 * dispatches the correct logic for the operation. the information that is of
 * interest is the `subaction' field, and any action_data or action_text that
 * is associated with it.
 * 
 */

Pkg_private int
txt2_tty_command(textsw)
    Textob         *textsw;
{
    Ttysw          *ttysw = textsw->tty_object;
    void            (*routine) ();
    int             status = TEXT_SUCCESS;

    /* insure that the user is scroll locked in correctly */
    if (textsw->is_ca_mode && !IS_FIRST_CA(textsw->first_vis))
	txt2_tty_lockin_top(textsw);

    /* determine if we are adding chars or doing something special */
    if (ttysw->subaction == char_to_insert) {

	/* determine if we need to adjust the screen before insert */
	if (!textsw->is_ca_mode && textsw->current != textsw->last_line)
	    txt2_cursor_to_bottom(textsw);
	else if (textsw->is_offscreen_caret)
	    txt2_normalize_caret(textsw);

	/* add the characters that we have to the buffer */
	if (textsw->is_ca_mode)
	    txt2_tty_insert_string_ca_mode(textsw, ttysw->action_text);
	else
	    txt2_tty_insert_string_normal(textsw, ttysw->action_text);
    } else {
	if (txt_subaction_debug)
	    tty2_debug_output_info(ttysw);

	/* copy the interesting info to textsw obj */
	textsw->action = ttysw->action;
	textsw->subaction = ttysw->subaction;

	/* copy over any data of interest, to max used */
	textsw->action_data[0] = ttysw->action_data[0];
	textsw->action_data[1] = ttysw->action_data[1];

	txt2_lookup_ttysw_subaction(textsw->subaction, &routine);

	/* don't bother with the return status for now */
	(*routine) (textsw);
    }

    return status;
}

static void
txt2_lookup_ttysw_subaction(subaction, rroutine)
    int             subaction;
    void            (**rroutine) ();
{
    void            (*r) ();

    /* another friggin' massive switch statement! */
    switch (subaction) {
      case auto_right_margin:
	r = txt2_tty_auto_right_margin;
	break;
      case char_to_insert:
	r = txt2_tty_char_to_insert;
	break;
      case clear_screen:
	r = txt2_tty_clear_screen;
	break;
      case clr_eol:
	r = txt2_tty_clr_eol;
	break;
      case clr_eos:
	r = txt2_tty_clr_eos;
	break;
      case columns:
	r = txt2_tty_columns;
	break;
      case delete_character:
	r = txt2_tty_delete_character;
	break;
      case delete_line:
	r = txt2_tty_delete_line;
	break;
      case enter_bold_mode:
	r = txt2_tty_enter_bold_mode;
	break;
      case enter_ca_mode:
	r = txt2_tty_enter_ca_mode;
	break;
      case enter_insert_mode:
	r = txt2_tty_enter_insert_mode;
	break;
      case enter_reverse_mode:
	r = txt2_tty_enter_reverse_mode;
	break;
      case enter_underline_mode:
	r = txt2_tty_enter_underline_mode;
	break;
      case exit_attr_mode:
	r = txt2_tty_exit_attr_mode;
	break;
      case exit_ca_mode:
	r = txt2_tty_exit_ca_mode;
	break;
      case form_feed:
	r = txt2_tty_form_feed;
	break;
      case has_meta_key:
	r = txt2_tty_has_meta_key;
	break;
      case insert_character:
	r = txt2_tty_insert_character;
	break;
      case insert_line:
	r = txt2_tty_insert_line;
	break;
      case key_address:
	r = txt2_tty_key_address;
	break;
      case key_down:
	r = txt2_tty_key_down;
	break;
      case key_home:
	r = txt2_tty_key_home;
	break;
      case key_left:
	r = txt2_tty_key_left;
	break;
      case key_right:
	r = txt2_tty_key_right;
	break;
      case key_up:
	r = txt2_tty_key_up;
	break;
      case key_f1:
	r = txt2_tty_key_f1;
	break;
      case key_f2:
	r = txt2_tty_key_f2;
	break;
      case key_f3:
	r = txt2_tty_key_f3;
	break;
      case key_f4:
	r = txt2_tty_key_f4;
	break;
      case key_f5:
	r = txt2_tty_key_f5;
	break;
      case key_f6:
	r = txt2_tty_key_f6;
	break;
      case key_f7:
	r = txt2_tty_key_f7;
	break;
      case key_f8:
	r = txt2_tty_key_f8;
	break;
      case key_f9:
	r = txt2_tty_key_f9;
	break;
      case lines:
	r = txt2_tty_lines;
	break;
      case move_insert_mode:
	r = txt2_tty_move_insert_mode;
	break;
      case move_standout_mode:
	r = txt2_tty_move_standout_mode;
	break;
      case parm_dch:
	r = txt2_tty_parm_dch;
	break;
      case parm_delete_line:
	r = txt2_tty_parm_delete_line;
	break;
      case parm_ich:
	r = txt2_tty_parm_ich;
	break;
      case parm_insert_line:
	r = txt2_tty_parm_insert_line;
	break;
      case parm_up_cursor:
	r = txt2_tty_parm_up_cursor;
	break;
      case reset_all:
	r = txt2_tty_reset_all;
	break;
      case ring_bell:
	r = txt2_tty_ring_bell;
	break;
      case tab_char:
	r = txt2_tty_tab_char;
	break;
      case up_half_line:
	r = txt2_tty_up_half_line;
	break;
      default:
	r = txt2_tty_unimplemented;
	break;
    }

    *rroutine = r;
}


static void
tty2_debug_output_info(ttysw)
    Ttysw          *ttysw;
{
    char           *p;

    /* convert the subaction to a string */
    switch (ttysw->subaction) {
      case none:
	p = "-none-";
	break;
      case auto_right_margin:
	p = "auto_right_margin";
	break;
      case char_to_insert:
	p = "char_to_insert";
	break;
      case clear_screen:
	p = "clear_screen";
	break;
      case clr_eol:
	p = "clr_eol";
	break;
      case clr_eos:
	p = "clr_eos";
	break;
      case columns:
	p = "columns";
	break;
      case delete_character:
	p = "delete_character";
	break;
      case delete_line:
	p = "delete_line";
	break;
      case enter_bold_mode:
	p = "enter_bold_mode";
	break;
      case enter_ca_mode:
	p = "enter_ca_mode";
	break;
      case enter_insert_mode:
	p = "enter_insert_mode";
	break;
      case enter_reverse_mode:
	p = "enter_reverse_mode";
	break;
      case enter_underline_mode:
	p = "enter_underline_mode";
	break;
      case exit_attr_mode:
	p = "exit_attr_mode";
	break;
      case exit_ca_mode:
	p = "exit_ca_mode";
	break;
      case form_feed:
	p = "form_feed";
	break;
      case has_meta_key:
	p = "has_meta_key";
	break;
      case insert_character:
	p = "insert_character";
	break;
      case insert_line:
	p = "insert_line";
	break;
      case key_address:
	p = "key_address";
	break;
      case key_down:
	p = "key_down";
	break;
      case key_f1:
	p = "key_f1";
	break;
      case key_home:
	p = "key_home";
	break;
      case key_f2:
	p = "key_f2";
	break;
      case key_f3:
	p = "key_f3";
	break;
      case key_f4:
	p = "key_f4";
	break;
      case key_f5:
	p = "key_f5";
	break;
      case key_f6:
	p = "key_f6";
	break;
      case key_f7:
	p = "key_f7";
	break;
      case key_f8:
	p = "key_f8";
	break;
      case key_f9:
	p = "key_f9";
	break;
      case key_left:
	p = "key_left";
	break;
      case key_right:
	p = "key_right";
	break;
      case key_up:
	p = "key_up";
	break;
      case lines:
	p = "lines";
	break;
      case move_insert_mode:
	p = "move_insert_mode";
	break;
      case move_standout_mode:
	p = "move_standout_mode";
	break;
      case parm_dch:
	p = "parm_dch";
	break;
      case parm_delete_line:
	p = "parm_delete_line";
	break;
      case parm_ich:
	p = "parm_ich";
	break;
      case parm_insert_line:
	p = "parm_insert_line";
	break;
      case parm_up_cursor:
	p = "parm_up_cursor";
	break;
      case reset_all:
	p = "reset_all";
	break;
      case ring_bell:
	p = "ring_bell";
	break;
      case tab_char:
	p = "tab_char";
	break;
      case up_half_line:
	p = "up_half_line";
	break;
      default:
	p = "*undefined action*";
	break;
    }

    /* output the stuff that we have */
    printf("(%2d,%2d) %s\n", ttysw->action_data[0], ttysw->action_data[1], p);
}


/*
 * used to insure that the ca mode display is locked in correctly when there
 * has been scrolling of the display.
 */
static void
txt2_tty_lockin_top(textsw)
    Textob         *textsw;
{
    TLine          *tline;
    short           done = FALSE;

    /* find the first line starting at the bottom */
    for (tline = textsw->last_line;
	 tline != NULL && !done;
	 tline = tline->previous) {

	done = IS_FIRST_CA(tline) || !IS_LINE_CA(tline);
    }

    if (done) {
	tline = tline->next;

	if (IS_FIRST_CA(tline))
	    txt2_set_top_to_line(textsw, tline);
    }
}


