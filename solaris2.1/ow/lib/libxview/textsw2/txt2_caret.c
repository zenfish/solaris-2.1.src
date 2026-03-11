#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_caret.c 1.15 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_caret.c	-- handle cursor/caret functions
 * 
 * Handles the granular functions needed for display and movement of the
 * caret/cursor in the buffer.
 * 
 */

/* include files			 */

#include <xview_private/txt2_impl.h>

#define	CARET_FOCUS	208
#define	CARET_NOFOCUS	209

/* quicky for how the caret rendering is done	 */
typedef enum {
    Render_Caret,
    Remove_Caret
} Render_mode;


static void	    txt2_compute_index();


/*
 * Routines that adjust the positioning of the cursor
 */

Pkg_private void
txt2_cursor_beg_line(textsw)
    Textob         *textsw;
{
    textsw->cchar = 0;
}

Pkg_private void
txt2_cursor_end_line(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    textsw->cchar = line->length;
}

Pkg_private void
txt2_cursor_left(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    if (textsw->cchar > 0)
	textsw->cchar--;
    else if (line != textsw->first_line) {

	if (line == textsw->first_vis)
	    txt2_scroll_line_up(textsw, 1);

	line = line->previous;
	textsw->cline--;
	textsw->current = line;
	textsw->cchar = line->length;
    } else
	window_bell(textsw->view);

    /* in the event that we are on a tab filler character, keep going */
    if (textsw->current->text[textsw->cchar] == TTabFiller)
	txt2_cursor_left(textsw);
}


Pkg_private void
txt2_cursor_right(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    if (textsw->cchar < (int) line->length)
	textsw->cchar++;
    else if (line != textsw->last_line) {

	if (line == textsw->last_vis)
	    txt2_scroll_line_down(textsw, 1);

	line = line->next;
	textsw->cline++;
	textsw->current = line;
	textsw->cchar = 0;
    } else
	window_bell(textsw->view);

    /* in the event that we are on a tab filler character, keep going */
    if (textsw->current->text[textsw->cchar] == TTabFiller)
	txt2_cursor_right(textsw);
}

Pkg_private void
txt2_cursor_up(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    if (line != textsw->first_vis) {
	textsw->current = line->previous;
	txt2_compute_index(textsw);
	textsw->cline--;
    } else if (line != textsw->first_line) {
	txt2_scroll_line_up(textsw, 1);
	textsw->current = line->previous;
	txt2_compute_index(textsw);
	textsw->cline--;
    } else
	window_bell(textsw->view);

    /* in the event that we are on a tab filler character, keep going */
    if (textsw->current->text[textsw->cchar] == TTabFiller)
	txt2_cursor_right(textsw);
}

Pkg_private void
txt2_cursor_down(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    if (line != textsw->last_vis &&
	line != textsw->last_line) {
	textsw->current = line->next;
	txt2_compute_index(textsw);
	textsw->cline++;
    } else if (line != textsw->last_line) {
	txt2_scroll_line_down(textsw, 1);
	textsw->current = line->next;
	txt2_compute_index(textsw);
	textsw->cline++;
    } else
	window_bell(textsw->view);

    /* in the event that we are on a tab filler character, keep going */
    if (textsw->current->text[textsw->cchar] == TTabFiller)
	txt2_cursor_right(textsw);
}

/*
 * the following two routines position to start/end of document, with
 * changing of the buffer placement if needed.
 */

Pkg_private void
txt2_cursor_to_top(textsw)
    Textob         *textsw;
{
    /* get to the top of things */
    txt2_scroll_to_top(textsw);

    /* put it at the beginning! */
    txt2_place_cursor(textsw, 0, 0);
}

Pkg_private void
txt2_cursor_to_bottom(textsw)
    Textob         *textsw;
{
    TLine          *line;
    int             num = 0;

    /* get to the bottom of things */
    txt2_scroll_to_bottom(textsw);

    /* determine the correct current location now */
    for (line = textsw->first_vis;
	 line != textsw->last_line;
	 line = line->next, num++);

    txt2_place_cursor(textsw, num, line->length);
}

/*
 * locate the cursor at the end of the current screen, w/o scroll
 */
Pkg_private void
txt2_cursor_to_pane_end(textsw)
    Textob         *textsw;
{
    TLine          *line;
    int             num = 0;

    /* determine the correct current location now */
    for (line = textsw->first_vis;
	 line != NULL && line != textsw->last_vis;
	 line = line->next, num++);

    txt2_place_cursor(textsw, num, line->length);
}




/*
 * This routine is used to change things needed associated with the cursor
 * going active/inactive. with the current paridigm of the cursor this is not
 * used. It is called from the code that handles the window enter/exit.
 */
/*ARGSUSED*/
Pkg_private void
txt2_setup_cursor(textsw)
    Textob         *textsw;	/* Not implemented */
{

}


/*
 * Code to handle the caret rendering that is needed.
 */

/*
 * renders the current image on the screen - returns true if we did
 */
static int
real_render_cursor(textsw, render_mode)
    Textob         *textsw;
    Render_mode     render_mode;
{
    int             x, y;
    char            glyph[2];
    GC             *use_gc;

    /* prevent inversion problems with multiple calls */
    if (textsw->is_offscreen_caret ||
	!textsw->is_mapped)
	return FALSE;

    /* determine block mode for tty or caret mode for normal */
    if (textsw->is_ca_mode) {
	/* where do we start rendering it? */
	x = textsw->cchar * textsw->char_width +
	    textsw->lmargin;
	y = textsw->cline * textsw->line_height;

	XFillRectangle(textsw->dpy, textsw->win, txt2_gci,
		       x, y, textsw->char_width, textsw->char_height);
    } else {
	/* this is the glyph based rendering model */
	x = textsw->cchar * textsw->char_width +
	    textsw->lmargin - CARET_SIZE / 2;
	y = textsw->cline * textsw->line_height + textsw->char_height + 2;

	/* determine the correct appearance, with font offset */
	glyph[0] = (char) (textsw->is_active ? CARET_FOCUS : CARET_NOFOCUS);
	glyph[1] = '\0';

	/*
	 * the gc that is used depends on what we are doing. in the text
	 * editor mode we have to be none-destructive, so we are doing pure
	 * inversion (which can leave turds)
	 * 
	 * in the tty mode we can do rendering directly, so we either set or
	 * clear where the caret lives. this is done a lot of the time, but
	 * only when we are appending.
	 */
	if (textsw->is_tty_mode &&
	    textsw->current == textsw->last_line)
	    use_gc = (render_mode == Remove_Caret ?
		      &txt2_gcc : &txt2_gcx);
	else
	    use_gc = &txt2_gci;

	/* put the little sucker down on the screen */
	XDrawString(textsw->dpy, textsw->win, *use_gc, x, y, glyph, 1);
    }

    return TRUE;
}

/*
 * these two are the ones called from elsewhere
 */
Pkg_private void
txt2_render_cursor(textsw)
    Textob         *textsw;
{
    if (!textsw->is_caret_render &&
	real_render_cursor(textsw, Render_Caret))
	textsw->is_caret_render = TRUE;
}

Pkg_private void
txt2_remove_cursor(textsw)
    Textob         *textsw;
{
    if (textsw->is_caret_render &&
	real_render_cursor(textsw, Remove_Caret))
	textsw->is_caret_render = FALSE;
}


Pkg_private void
txt2_place_cursor(textsw, linenum, index)
    Textob         *textsw;
    int             linenum, index;
{
    TLine          *line;
    int             count;

    /* determine and place next cursor */
    for (line = textsw->first_vis, count = 0;
	 line != NULL && count < linenum;
	 line = line->next, count++);

    if (line != NULL) {
	textsw->current = line;
    } else {
	line = textsw->last_line;
	textsw->current = line;
    }

    textsw->cline = count;
    textsw->cchar = MIN(index, (int) line->length);
    textsw->is_offscreen_caret = FALSE;

    /* if we have landed on a tabfiller, move right */
    if (textsw->current->text[textsw->cchar] == TTabFiller)
	txt2_cursor_right(textsw);
}

/*
 * this places the current line that is selected, and determines if it is
 * onscreen or not
 */
Pkg_private void
txt2_place_current(textsw, line, index)
    Textob         *textsw;
    TLine          *line;
    int             index;
{
    textsw->current = line;
    textsw->cchar = index;

    txt2_find_caret_loc(textsw);
}


/*
 * Look for the caret according to the current line.
 *
 * Call this routine when the caret position has changed and may be off screen.
 * Currently, this occurs when the window is scrolled, or the entire document
 * is selected by quadruple clicking the SELECT button.
 */
Pkg_private void
txt2_find_caret_loc(textsw)
    Textob         *textsw;
{
    TLine          *cline = textsw->current;
    int             lindex = cline->line_index;
    int             count;
    short           onscreen;

    /* calculate if the caret is onscreen according to line_index */
    if (lindex >= textsw->first_vis->line_index) {

	if (lindex > textsw->last_vis->line_index)
	    onscreen = FALSE;
	else {
	    /* brute force lookup for it */
	    count = txt2_line_for_tline(textsw, cline);

	    if (count == TEXT_NOMATCH)
		onscreen = FALSE;
	    else
		onscreen = TRUE;
	}
    } else
	onscreen = FALSE;

    /* set the current line and the boolean */
    if (onscreen) {
	textsw->cline = count;
	textsw->is_offscreen_caret = FALSE;
    } else {
	textsw->cline = -1;
	textsw->is_offscreen_caret = TRUE;
    }

    textsw->is_caret_change = FALSE;
}




/*
 * this routine is called if there is an event coming in that may need to
 * normalize the position of the caret before performing the action.
 */
Pkg_private void
txt2_check_for_caret_normalization(textsw)
    Textob         *textsw;
{
    short           normalize_caret;

    /* determine if there is something to do! */

    /* since there will be quite a number of these special check */
    if (textsw->action == TEXT_ACTION_INSERT_CHAR)
	normalize_caret = TRUE;
    else {
	/*
	 * the following list is those that are not ok to execute with the
	 * caret offscreen.
	 */

	switch (textsw->action) {
	  case ACTION_ERASE_CHAR_BACKWARD:
	  case ACTION_ERASE_CHAR_FORWARD:
	  case ACTION_ERASE_LINE_BACKWARD:
	  case ACTION_ERASE_LINE_END:
	  case ACTION_ERASE_WORD_BACKWARD:
	  case ACTION_ERASE_WORD_FORWARD:
	  case ACTION_GO_CHAR_BACKWARD:
	  case ACTION_GO_CHAR_FORWARD:
	  case ACTION_GO_COLUMN_BACKWARD:
	  case ACTION_GO_COLUMN_FORWARD:
	  case ACTION_GO_DOCUMENT_END:
	  case ACTION_GO_DOCUMENT_START:
	  case ACTION_GO_LINE_BACKWARD:
	  case ACTION_GO_LINE_END:
	  case ACTION_GO_LINE_FORWARD:
	  case ACTION_GO_WORD_BACKWARD:
	  case ACTION_GO_WORD_END:
	  case ACTION_GO_WORD_FORWARD:
	    normalize_caret = TRUE;
	    break;
	  default:
	    normalize_caret = FALSE;
	    break;
	}
    }

    /* if there is a selection action specified, go ahead */
    if (normalize_caret)
	txt2_normalize_caret(textsw);
}



/*
 * make the caret appear in the center (textsw) or bottom (tty)
 * area of the screen.
 */
Pkg_private void
txt2_normalize_caret(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    int             nlines;
    
    if (textsw->is_tty_mode)
	nlines = textsw->view_height_lines - 1;
    else
	nlines = textsw->view_height_lines / 2;

    /* backup to find the first line visible */
    while (tline != textsw->first_line && nlines-- > 0)
	tline = tline->previous;

    /* just in case it already was there.. */
    if (tline != textsw->first_vis) {
	txt2_set_top_to_line(textsw, tline);

	/* set the flags for the current state */
	textsw->is_scroll_change = TRUE;
	textsw->is_offscreen_caret = FALSE;

	/* ensure correct offset for the current line */
	textsw->cline = txt2_line_for_tline(textsw, textsw->current);
    }
}


/*
 * compute where the current index is
 */
static void
txt2_compute_index(textsw)
    Textob         *textsw;
{
    if (textsw->lchar < (int) textsw->current->length)
	textsw->cchar = textsw->lchar;
    else
	textsw->cchar = textsw->current->length;
}
