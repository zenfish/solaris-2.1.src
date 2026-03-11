#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_ttysup.c 1.17 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_ttysup.c  -- the routines herein are support routines needed by the
 * textsw support of the ttysw command stream modes.
 */

#include	<xview_private/txt2_impl.h>
#include 	<xview_private/tty2_actions.h>

static void     txt2_do_tty_add_new_line(),
                txt2_roll_screen(), txt2_mark_current(),
                txt2_unmark_current();

/*
 * Routines that add characters programmatically from strings returned from
 * the pty connection. the following two routine are the main entry point.
 * there is (completely) different logic if in ca or normal mode..
 */

/*
 * this is the screen oriented means of input
 */
Pkg_private void
txt2_tty_insert_string_ca_mode(textsw, istring)
    Textob         *textsw;
    char           *istring;
{
    TLine          *line = textsw->current;
    char            cchar = *istring;
    short           is_insert = FALSE;	/* true if need for repaint */
    short           done = (cchar == TNull);
    int             index;

    /* enable current buffering modes for ca */
    txt2_mark_current(textsw);

    while (done == FALSE) {

	/* quick pointer to current character */
	index = textsw->cchar;

	/* process all printing characters in a group */
	while (isprint((u_char) cchar)) {

	    /* add a normal character to string */
	    if (index < textsw->view_width_chars) {

		line->attr[index] = textsw->text_attr_mode;
		line->text[index] = cchar;
		line->flags |= textsw->text_attr_mode;

		index++;
		is_insert = TRUE;

		cchar = *++istring;
	    } else {
		/* set the length correctly */
		line->length = strlen(line->text);

		/* roll around the end of the line */
		txt2_unmark_current(textsw);
		txt2_paint_current(textsw);

		/* advance to the next if there is one */
		if (line->next != NULL) {
		    textsw->current = line->next;
		    textsw->cline++;
		    line = textsw->current;
		    index = 0;
		} else {	/* we are out of space on the current line
				 * and there are no more lines on the page.
				 * in this case we will wrap on current line? */

		    index = 0;

		    txt2_blank_line(textsw, line, 0);
		}
	    }
	}

	textsw->cchar = index;

	/* determine classification of the character and execute */
	switch (cchar) {

	  case TNewline:

	    /* dump anything that we have currently */
	    if (is_insert)
		txt2_paint_current(textsw);

	    /* do we have to scroll? */
	    if (textsw->cline == textsw->view_height_lines - 1) {
		/* this rolls the screen */
		txt2_roll_screen(textsw);

		txt2_unmark_current(textsw);
	    } else if (textsw->current->next != NULL) {

		/* proceed to the next line */
		textsw->cline++;
		textsw->current = textsw->current->next;
		line = textsw->current;
	    }
	    break;

	  case TCarriageRet:

	    /* dump anything that we have currently */
	    if (is_insert)
		txt2_paint_current(textsw);

	    textsw->cchar = 0;
	    break;

	  case TTab:

	    /* round the current position to the next tabstop */
	    textsw->cchar |= 7;
	    textsw->cchar++;
	    break;

	  case TDelete:

	    /* backup one and disable the partial line buffering */
	    line->text[index] = '\0';
	    line->attr[index] = TEXT_PLAIN;

	    textsw->cchar--;

	    txt2_unmark_current(textsw);

	    is_insert = TRUE;
	    break;

	  case TNull:
	    done = TRUE;
	    break;

	  default:
	    printf("unhandled character %d\n", cchar);
	}

	/* get to the next character in string */
	if (done == FALSE)
	    done = ((cchar = *++istring) == TNull);
    }

    if (is_insert)
	txt2_paint_current(textsw);
}

/*
 * this is the standard appending log mode of insert
 */
Pkg_private void
txt2_tty_insert_string_normal(textsw, istring)
    Textob         *textsw;
    char           *istring;
{
    TLine          *line = textsw->current;
    char            cchar = *istring;
    short           is_insert = FALSE;	/* true if need for repaint */
    short           done = (cchar == TNull);
    int             index;

    /* mark the current line for intelligent (?!) insert */
    txt2_mark_current(textsw);

    while (done == FALSE) {

	/* quick pointer to current character */
	index = textsw->cchar;

	/* process all printing characters in a group */
	while (isprint((u_char) cchar)) {

	    /* add a normal character to string */
	    if ((int) line->length < textsw->view_width_chars) {

		line->text[index] = cchar;
		line->flags |= textsw->text_attr_mode;

		line->length++;
		index++;

		is_insert = TRUE;

		cchar = *++istring;
	    } else {
		txt2_unmark_current(textsw);

		/* add end of line and get a new one */
		txt2_do_tty_add_new_line(textsw);
		line = textsw->current;
		index = textsw->cchar;
	    }
	}

	textsw->cchar = index;

	/* determine classification of the character and execute */
	switch (cchar) {

	  case TNewline:

	    txt2_unmark_current(textsw);

	    /* output the line that we have and build another */
	    txt2_do_tty_add_new_line(textsw);
	    line = textsw->current;
	    is_insert = FALSE;
	    break;

	  case TCarriageRet:

	    txt2_unmark_current(textsw);

	    textsw->cchar = 0;
	    break;

	  case TTab:

	    /* add spaces until at tabstop */
	    /*** this will not work with wrap needs yet *** */
	    do {
		line->text[index] = ' ';

		textsw->cchar++;
		index++;
	    }
	    while (textsw->cchar & 0x07);	/* tabs of eight char */

	    is_insert = TRUE;

	    break;

	  case TDelete:

	    txt2_unmark_current(textsw);

	    /* backup one and disable the partial line buffering */
	    line->text[index] = '\0';

	    textsw->cchar--;

	    is_insert = TRUE;
	    break;

	  case TNull:
	    done = TRUE;
	    break;

	  default:
	    printf("unhandled character %d\n", cchar);
	    break;
	}

	/* get to the next character in string */
	if (done == FALSE)
	    done = ((cchar = *++istring) == TNull);
    }

    /* see if there is need for more painting */
    if (is_insert) {
	line->length = strlen(line->text);
	txt2_paint_current(textsw);
    }
}

/*
 * the following two routines are used with the ttysw insert mode. they are
 * used to improve the rendering nature of the users single or few character
 * input. the improvement is to intelligently only update the characters that
 * are needed for the purpose of keeping up with the user.
 */

static void
txt2_mark_current(textsw)
    Textob         *textsw;
{
    textsw->is_buf_line = TRUE;
    textsw->bchar = textsw->cchar;
}

static void
txt2_unmark_current(textsw)
    Textob         *textsw;
{
    textsw->is_buf_line = FALSE;
    textsw->bchar = 0;
}

/*
 * insert a new empty line from the pty connection
 */
static void
txt2_do_tty_add_new_line(textsw)
    Textob         *textsw;
{
    TLine          *nline, *lline;

    /* Paint the current line */
    txt2_paint_current(textsw);

    /* Create a new line */
    nline = txt2_create_line(textsw, NULL);

    /* Link in new line and initialize */
    lline = textsw->last_line;
    lline->next = nline;
    nline->previous = lline;
    nline->buf_index = -1; /* invalid */
    nline->line_index = lline->line_index + 1;

    textsw->last_line = nline;
    textsw->current = nline;
    textsw->cchar = 0;
    textsw->cline++;

    txt2_set_last_showing(textsw);   /* update textsw->last_vis */

    /* is this the last line? if so then scroll */
    if (textsw->cline >= textsw->view_height_lines) {
	txt2_scroll_line_down(textsw, 1); /* scroll one line down */
    }

    textsw->is_line_change = TRUE;
}


/*
 * this is used to roll the screen when vi is 'j'ing.
 */
static void
txt2_roll_screen(textsw)
    Textob         *textsw;
{
    TLine          *tline, *nline;

    /* move things up one */
    txt2_copy_lines(textsw, 1, 0, textsw->view_height_lines - 1);

    /* semantically (? - Mitch) and visually reset the line content */
    txt2_clear_line_rect(textsw, textsw->view_height_lines - 1);

    tline = textsw->first_vis;
    nline = tline->next;

    /* have to lock in the screen */
    txt2_set_last_showing(textsw);

    while (tline != NULL && tline != textsw->last_vis) {

	txt2_strcpy_line(nline, tline);

	nline = nline->next;
	tline = tline->next;
    }

    /* have to lock in the screen */
    txt2_set_last_showing(textsw);

    /* semantic reset of line content ??? - Mitch */
    /* if (textsw->last_vis != NULL) ??? == Not a full screen of text? ??? */
	txt2_blank_line(textsw, textsw->last_vis, 0);
}

/*
 * called to set the size of the tty window, this does the correct ioctl to
 * tell the application there is a change. if we are in _ca_ mode then there
 * is a lot more that needs to be done.. basically what is done is the
 * current screen image is cropped or expanded to meet the new size.
 */
Pkg_private void
txt2_reset_tty_size(textsw, num_chars, num_lines)
    Textob         *textsw;
    int             num_chars;
    int             num_lines;
{
    Ttysw          *ttysw = textsw->tty_object;
    TLine          *tline, *nline;
#ifndef SVR4
    struct ttysize  ttsize;
#endif
    int             delta;
    char           *blanks;
    char           *attr;
    int             process_group;
    int             sig = SIGWINCH;
    short           size_changed = (textsw->view_height_lines != num_lines) ||
    (textsw->view_width_chars != num_chars);

    /* there is a race condition during startup where have to check */
    if (textsw->is_tty_inited == FALSE)
	return;

#ifndef SVR4
    /* do a magic incantation to tell us and them the size is different */
    ttsize.ts_lines = num_lines;
    ttsize.ts_cols = num_chars;

    if (txt_paint_debug)
	printf("set size to %d lines by %d columns\n", num_lines, num_chars);

    /* can we change the size? */
    if (tty2_ioctl(ttysw->tfd, TIOCSSIZE, &ttsize) == SYSERR)
	return;
#endif /* SVR4 */

    /* if there is someone hanging off us, send a window change signal */
    if (ttysw->slave_pid > 1) {

#ifndef SVR4
	/* can we change the process group? */
	if (tty2_ioctl(ttysw->tfd, TIOCGPGRP, &process_group) == SYSERR)
	    return;
#endif /* SVR4 */

	/*
	 * have to insure that the process group isn't the tools. this is the
	 * case of haven't yet completed the fork and are getting the darn
	 * resize events.
	 */

	if (getpgrp(0) != process_group) {
#ifndef sun
	    (void) killpg(process_group, SIGWINCH);
#else
#ifdef SVR4
	    kill(process_group, SIGWINCH);
#else
	    tty2_ioctl(ttysw->pfd, TIOCSIGNAL, &sig);
#endif /* SVR4 */
#endif /* sun */
	}
    }
    if (size_changed && textsw->is_ca_mode) {

	if (txt_paint_debug)
	    printf("redo ca size..;");

	/* see if there is change in number of chars needed */
	delta = num_chars - textsw->view_width_chars;

	if (delta > 0) {
	    if (txt_paint_debug)
		printf("add %d chars;", delta);

	    /* fresh parameter strings of blank and plain */
	    txt2_blanks(delta, &blanks, &attr);

	    /* append blanks to all lines on screen */
	    for (tline = textsw->first_vis;
		 tline != NULL;
		 tline = tline->next) {

		/* append to length of current string */
		strcpy(&tline->text[textsw->view_width_chars], blanks);
		strcpy(&tline->attr[textsw->view_width_chars], attr);

		tline->length += delta;
	    }
	} else if (delta < 0) {
	    if (txt_paint_debug)
		printf("kill %d chars;", delta);

	    /* trim the lines by the number of characters */
	    for (tline = textsw->first_vis;
		 tline != NULL;
		 tline = tline->next) {

		XV_BZERO(&tline->text[num_chars], -delta);
		XV_BZERO(&tline->attr[num_chars], -delta);

		tline->length += delta;
	    }
	} else if (txt_paint_debug)
	    printf("same number of chars;");

	/* see if there is change in number of lines needed */
	delta = num_lines - textsw->view_height_lines;

	if (delta > 0) {
	    if (txt_paint_debug)
		printf("add %d lines;", delta);

	    /* add blank lines to the picture */
	    txt2_blanks(num_chars, &blanks, &attr);

	    /* mark where we start */
	    nline = textsw->last_line;

	    /* create blank lines */
	    while (delta-- > 0)
		txt2_append_line(textsw, blanks);

	    /* setup the mode for the lines */
	    for (tline = nline;
		 tline != NULL;
		 tline = tline->next) {
		tline->flags |= TEXT_CA_LINE;
	    }
	} else if (delta < 0) {
	    if (txt_paint_debug)
		printf("kill %d lines;", delta);

	    /* save this for now */
	    nline = textsw->last_line;

	    /* kill all the lines, easy way */
	    for (tline = nline;
		 tline != NULL && delta > 0;
		 tline = nline, delta--) {

		nline = tline->previous;
		txt2_destroy_line(tline);
		textsw->total_lines--;
	    }

	    /* reset the end correctly */
	    nline->next = NULL;
	    textsw->last_line = nline;
	    textsw->is_line_change = TRUE;
	} else {
	    if (txt_paint_debug)
		printf("same number of lines;");
	}

	if (txt_paint_debug)
	    printf("\n");
    }
    /* do this for either mode */
    if (size_changed) {
	/* store the size back into the object */
	textsw->view_height_lines = num_lines;
	textsw->view_width_chars = num_chars;

	/* see if there needs to be a change in current cursor */
	if (textsw->cchar > textsw->view_width_chars)
	    textsw->cchar = textsw->view_width_chars;

	/* was the old line off the screen with current changes? */
	if (textsw->cline >= textsw->view_height_lines) {
	    textsw->current = textsw->last_vis;
	    textsw->cline = textsw->view_height_lines - 1;
	}
	/* cleanup the idea of the end of the screen */
	txt2_set_last_showing(textsw);
    }
}

/*
 * reset the specified line starting at index, including attrs
 */
Pkg_private void
txt2_blank_line(textsw, tline, index)
    Textob         *textsw;
    TLine          *tline;
    int             index;
{
    char           *blanks;
    char           *attr;

    txt2_blanks(textsw->view_width_chars - index, &blanks, &attr);

    strcpy(&tline->text[index], blanks);

    if (tline->attr != NULL)
	strcpy(&tline->attr[index], attr);
}

/*
 * duplicate the source line to the destination line
 */
Pkg_private void
txt2_strcpy_line(stline, dtline)
    TLine          *stline;
    TLine          *dtline;
{
    strncpy(dtline->text, stline->text, STEXT_LEN);
    strncpy(dtline->attr, stline->attr, STEXT_LEN);

    /* get the length and the character attribute flags */
    dtline->length = stline->length;

    dtline->flags &= ~TEXT_CHR_ATTR;
    dtline->flags |= (stline->flags & TEXT_CHR_ATTR);
}
