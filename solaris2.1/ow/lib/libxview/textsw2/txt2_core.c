#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_core.c 1.18 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_core.c	-- handle text editing logic
 * 
 * Handles the granular functions needed for text display and editing for
 * replacement of the term code.
 * 
 */

#include <xview_private/txt2_impl.h>
#include <xview/rect.h>

/* routines that are internal to this module	 */
static void	txt2_add_new_line();
static void	txt2_insert_new_line();
static void	txt2_open_line();

#ifdef NOTUSED
static void     txt2_copy_rect(), txt2_copy_left(), txt2_copy_right();
#endif /* NOTUSED */


/*
 * handle recalculation of the size of the display screen
 */
Pkg_private void
txt2_reset_size(textsw)
    Textob         *textsw;
{
    /* XWindowAttributes	wattr; */
    Rect            sizerect;
    int             num_chars, num_lines;
    short           width_changed, height_changed;

    /* ouch if this happens! */
    if (textsw->view == NULL)
	return;

    /* N.B.: We must use win_getsize instead of xv_get here */
    (void) win_getsize(textsw->view, &sizerect);

    width_changed = (textsw->w != sizerect.r_width);
    height_changed = (textsw->h != sizerect.r_height);

    if (!width_changed && !height_changed)
	return;

    textsw->w = sizerect.r_width;
    textsw->h = sizerect.r_height;

    /* determine logically the size */
    num_lines = textsw->h / textsw->line_height;
    num_chars = (textsw->w - textsw->lmargin -
		 textsw->rmargin) / textsw->char_width - 1;

    /* some debugging info for painting */
    if (txt_paint_debug) {
	/* remove this when unneeded */
	printf("new window size: width(%d) height(%d) lines(%d) chars(%d)\n",
	       textsw->w, textsw->h, num_lines, num_chars);
    }
    /* determine logical needs for the resize */
    if (textsw->is_tty_mode)
	txt2_reset_tty_size(textsw, num_chars, num_lines);
    else {
	/* make changes needed for new window sizes */
	if (height_changed) {
	    textsw->view_height_lines = num_lines;
	}
	if (width_changed) {
	    textsw->view_width_chars = num_chars;
	    txt2_rewrap_all(textsw);
	}
	/* fill in the last line */
	txt2_set_last_showing(textsw);
    }

    textsw->is_scroll_change = TRUE;
}


/*
 * Zap the entire buffer. This is done a line at a time, but there is no
 * repaint until everything is gone. We end up with a buffer empty expect for
 * the initial line.
 */
Pkg_private void
txt2_clear_buffer(textsw)
    Textob         *textsw;
{
    TLine          *line, *nline;

    /* don't show partial deletion */
    textsw->is_nonvisible = TRUE;

    for (line = textsw->first_line;
	 line != NULL;
	 line = nline) {

	nline = line->next;

	txt2_kill_line(textsw, line);
    }

    /* there are no lines ! 		 */
    textsw->first_line = NULL;
    textsw->current = NULL;
    textsw->first_line = NULL;
    textsw->last_line = NULL;
    textsw->first_vis = NULL;

    /* set current to first character      	 */
    textsw->cline = 0;
    textsw->cchar = 0;

    /* set values of the global counts 	 */
    textsw->total_lines = 0;
    textsw->total_chars = 0;
    textsw->view_start = 0;

    /* have to create a dummy line to get started */
    txt2_append_line(textsw, "");

    /* refresh entire screen */
    textsw->is_nonvisible = FALSE;

    txt2_paint_all(textsw);

    /* have to reset the modified flag here */
    textsw->modified = FALSE;
}

#ifdef NOTUSED
/*
 * load the buffer from a char** array
 */
void
txt2_load_buffer(textsw, lineptr)
    Textob         *textsw;
    char          **lineptr;
{
    txt2_clear_buffer(textsw);

    while (*lineptr != NULL)
	txt2_append_line(textsw, *lineptr++);

    /* fill in the last line */
    txt2_set_last_showing(textsw);

    /* repaint the content (is this desired here?) */
    txt2_paint_all(textsw);
}


/*
 * Create a copy of the current buffer with an array of char** format. Ends
 * with NULL pointer.
 */
char          **
txt2_create_line_buffer(textsw, numlines)
    Textob         *textsw;
    int            *numlines;
{
    TLine          *lline;
    int             lcount;
    char          **lineptr, **tline;

    for (lline = textsw->first_line, lcount = 0;
	 lline != NULL;
	 lline = lline->next_line, lcount++);

    lineptr = (char **) txt2_calloc(1, sizeof(char *) * lcount + 1);

    if (lineptr != NULL) {

	for (lline = textsw->first_line, tline = lineptr;
	     lline != NULL;
	     lline = lline->next_line) {

	    *tline++ = txt2_new_string(lline->text);
	}
    } else
	lcount = 0;

    *numlines = lcount;

    return lineptr;
}
#endif /* NOTUSED */


/*
 * Routines that are used for the manipulation of lines
 */

/*
 * allocate a line and set the initial value
 */
Pkg_private TLine *
txt2_create_line(textsw, text)
    Textob         *textsw;
    char           *text;
{
    int		    i;
    TLine          *nline;
    int             count;

    /*
     * Enforce TEXTSW_MEMORY_MAXIMUM
     */
    if (!textsw->is_ca_mode &&
	textsw->view_height_lines > 0 &&
	textsw->max_nbr_lines > textsw->view_height_lines &&
	textsw->last_line &&
	textsw->last_line->line_index > textsw->max_nbr_lines) {
	/* Over the limit: reuse the first TLine for the new line */
	nline = textsw->first_line;
	textsw->first_line = nline->next;
	textsw->first_line->previous = NULL;
	nline->next = NULL;
	for (i = 0; i < STEXT_LEN; i++)
	    nline->text[i] = '\0';
	nline->length = 0;
	nline->flags = TEXT_TAB_INVLD;
	return nline;
    }

    nline = txt2_alloc(TLine);

    if (nline == NULL) {
	return NULL;
    }
    nline->text = txt2_calloc(1, STEXT_LEN);

    if (nline->text == NULL) {
	return NULL;
    }
    if (text != NULL) {
	strcpy(nline->text, text);
	nline->length = strlen(text);
    }

    if (textsw->is_ca_mode) {
	/*
	 * Cursor addressable ttysw mode: create the character attributes
	 */
	nline->attr = txt2_calloc(1, STEXT_LEN);

	/* set this to plain text to start */
	for (count = 0; count < (int) nline->length; count++)
	    nline->attr[count] = TEXT_PLAIN;

	/* it is a CA line */
	nline->flags |= TEXT_CA_LINE;

	/* is it the first CA line? */
	if (nline->previous && !IS_LINE_CA(nline->previous))
	    nline->flags |= TEXT_FIRST_CA;
    }

    /* right now hardcoded length set */
    nline->alloc_length = STEXT_LEN;

    /* we don't know if there are going to be tabs */
    nline->flags |= TEXT_TAB_INVLD;

    textsw->total_lines++;

    return nline;
}

/*
 * free allocated line. it is already logically unlinked
 */
Pkg_private void
txt2_destroy_line(line)
    TLine          *line;
{
    /* Free the line content, attributes then the line itself */
    if (line->text)
	xv_free(line->text);

    if (line->attr)
	xv_free(line->attr);

    xv_free(line);
}


Pkg_private void
txt2_set_last_showing(textsw)
    Textob         *textsw;
{
    TLine          *line, *lline;
    int             count;

    lline = textsw->first_vis;
    for (line = textsw->first_vis, count = 0;
	 line != NULL && count < textsw->view_height_lines;
	 line = line->next, count++)
	lline = line;
    textsw->last_vis = lline;
}

Pkg_private void
txt2_kill_line(textsw, kline)
    Textob         *textsw;
    TLine          *kline;
{
    TLine          *pline, *nline, *tline;
    int             view_index;	/* line index, relative to top of view */
    int		    line_index;	/* line index, relative to top of buffer */

    /* Can't kill the line if it's the only one. Instead, clear out the line's
     * text buffer and clear the line's rectangle in the view window.
     */
    if (textsw->total_lines == 1) {
	textsw->first_line->text[0] = '\0';
	textsw->first_line->length = 0;
	txt2_clear_line_rect(textsw, 0);
	return;
    }

    /* remove from visible display */
    for (tline = textsw->first_vis, view_index = 0;
	 tline != NULL && tline != kline && tline != textsw->last_vis;
	 tline = tline->next, view_index++);

    if (tline == kline &&	  /* line to be killed is visible... */
	!textsw->is_nonvisible) { /* ... and screen update is enabled */

	if (textsw->view_height_lines - view_index - 1 > 0) {
	    /* Move all lines from linenum+1 to last line in view up one line */
	    txt2_copy_lines(textsw,
		view_index + 1,  /* source line nbr, relative to view top */
		view_index,  /* destination line nbr, relative to view top */
		textsw->view_height_lines - view_index - 1); /* nbr of lines to copy */
	}

	/*
	 * If there was a line painted at the bottom of the view,
	 * then replace it with the next line (if any) in the buffer.
	 */
	if (textsw->last_vis->line_index - textsw->first_vis->line_index
	    == textsw->view_height_lines - 1) {
	    /* Clear the last line in the view */
	    txt2_clear_line_rect(textsw, textsw->view_height_lines - 1);

	    /* Paint the new last visible line */
	    if (textsw->last_vis->next)
		txt2_paint_line(textsw, textsw->last_vis->next,
				textsw->view_height_lines - 1);
	}
    }

    /* remove from linked list */
    nline = kline->next;
    pline = kline->previous;

    /* connect others together */
    if (pline != NULL)
	pline->next = nline;

    if (nline != NULL)
	nline->previous = pline;

    /* handle boundary conditions */
    if (kline == textsw->first_line)
	textsw->first_line = nline;

    if (kline == textsw->last_line)
	textsw->last_line = pline;

    if (kline == textsw->current)
	textsw->current = nline;

    if (kline == textsw->first_vis)
	textsw->first_vis = nline;

    /* Update line indices */
    for (tline = nline, line_index = kline->line_index;
	 tline;
	 tline = tline->next)
	tline->line_index = line_index++;

    /* Free the memory */
    txt2_destroy_line(kline);

    textsw->is_line_change = TRUE;
    textsw->modified = TRUE;
    textsw->total_lines--;

    /* mark the line that terminates the display */
    txt2_set_last_showing(textsw);
}

/*
 * tag a line onto the end of the buffer that we have
 */
Pkg_private void
txt2_append_line(textsw, text)
    Textob         *textsw;
    char           *text;
{
    TLine          *nline, *lline;
    char            ltext[MAX_SIZE];
    char           *c;

    /* determine length and wrap needs */
    /* wrap using local buffer if needed */
    if (strlen(text) >= (size_t) textsw->view_width_chars) {
	c = text + textsw->view_width_chars;

	while (c > text && *--c != ' ');

	/* ignore lines that have single token too big */
	if (c <= text)
	    return;
	else {
	    *c = '\0';
	    strcpy(ltext, text);
	    strcat(ltext, " ");
	    text = ++c;
	}
    } else {
	strcpy(ltext, text);
	text = NULL;
    }

    /* is this the first line? If so special stuff */
    if (textsw->first_line == NULL) {
	/* create the first single line for input */
	nline = txt2_create_line(textsw, ltext);
	textsw->first_line = nline;
	textsw->last_line = nline;
	textsw->current = nline;
	textsw->first_vis = nline;
	textsw->last_vis = nline;
    } else {
	/* create and link in continuing lines */
	nline = txt2_create_line(textsw, ltext);
	lline = textsw->last_line;
	lline->next = nline;
	textsw->last_line = nline;
	nline->previous = lline;
	nline->line_index = lline->line_index + 1;
    }

    /* if there is still text that we need to insert, recurse! */
    if (text != NULL) {

	/* set the line we just inserted to wrappable */
	lline = textsw->last_line;
	lline->flags |= TEXT_EXTENT;

	txt2_append_line(textsw, text);
    }
    /* number of lines and scrolling have changed */
    textsw->is_line_change = TRUE;
    textsw->is_scroll_change = TRUE;
    textsw->modified = TRUE;
}

Pkg_private void
txt2_insert_line(textsw, line, text)
    Textob         *textsw;
    TLine          *line;	/* insert new line after this line */
    char           *text;	/* text to insert */
{
    TLine          *new_line;	/* newly created line */
    TLine	   *vline;	/* visible Tline pointer */
    TLine	   *iline;	/* line_index Tline pointer */
    int             index;	/* index, from top of view, of line to open */
    int		    line_index;	/* line_index value */

    /* See if the new line will be visible */
    for (vline = textsw->first_vis, index = 1;
	 vline != line && vline != textsw->last_vis;
	 vline = vline->next, index++);

    /* Create new line */
    new_line = txt2_create_line(textsw, text);

    /* Insert new line after 'line' */
    new_line->next = line->next;
    new_line->previous = line;
    line->next = new_line;
    if (new_line->next)
	new_line->next->previous = new_line;

    /* Update line indices */
    for (iline = new_line, line_index = line->line_index+1;
	 iline;
	 iline = iline->next)
	iline->line_index = line_index++;

    if (vline == line) {
	/* The new line is visible */
	if (vline != textsw->last_vis)
	    txt2_open_line(textsw, index);

	if (index < textsw->view_height_lines - 1)
	    txt2_paint_line(textsw, new_line, index);
    }

    /* is this the last line now? */
    if (line == textsw->last_line)
	textsw->last_line = new_line;

    textsw->is_line_change = TRUE;
    textsw->modified = TRUE;

    /* reset the bottom line that we have */
    txt2_set_last_showing(textsw);
}


/*
 * open the display at a certain line
 */
static void
txt2_open_line(textsw, linenum)
    Textob         *textsw;
    int             linenum;
{
    txt2_copy_lines(textsw, linenum, linenum + 1,
		   textsw->view_height_lines - linenum - 1);

    if (textsw->last_vis->previous)
	textsw->last_vis = textsw->last_vis->previous;

    txt2_clear_line_rect(textsw, linenum);
}


/*
 * Routines that handle effects of character addition/deletion
 */

/*
 * insert a character at the current cursor
 */
Pkg_private void
txt2_add_char(textsw, add_char)
    Textob         *textsw;
    char            add_char;
{
    TLine          *line = textsw->current;
    int             cindex = textsw->cchar;

    /* normal characters and new lines are different.. */
    /* short circuit if there is a newline */
    if (TEndOfLine(add_char)) {
	txt2_add_new_line(textsw);
	return;
    }
    /* currently toss non-printing characters */
    if (!isprint((u_char) add_char) && add_char != TTab)
	return;

    /* insert it into the buffer internally */
    strcpy(txt2_scratch, &line->text[cindex]);

    line->text[cindex++] = add_char;
    line->length++;

    /* do we have a tab character? */
    if (add_char == TTab) {
	/* insert filler until get to next tabstop */
	while (cindex % textsw->tab_width) {
	    line->text[cindex++] = TTabFiller;
	    line->length++;
	}
	line->flags |= TEXT_TAB_PRESNT;
    }
    /* copy over remainer */
    strcpy(&line->text[cindex], txt2_scratch);

    /* render rest to the screen */
    txt2_paint_right(textsw, textsw->current, textsw->cchar);

    /* bump the location where we are in string */
    textsw->cchar = cindex;

    /* if we are at the line limit threshhold then wrap it */
    if ((int) line->length > textsw->view_width_chars) {

	/* is this the last line that is on the screen? */
	if (textsw->cline == textsw->view_height_lines)
	    txt2_scroll_line_down(textsw, 1);

	/* handle the wrap and repaint stuff */
	txt2_check_wrap(textsw);
    }
    textsw->modified = TRUE;
}

/*
 * insert entire string a char at a time
 */
Pkg_private void
txt2_add_string(textsw, strptr)
    Textob         *textsw;
    char           *strptr;
{
    /* we be paranoid */
    if (strptr == NULL)
	return;

    while (*strptr != '\0')
	txt2_add_char(textsw, *strptr++);
}

/*
 * insert a new line into the midst of things
 */
static void
txt2_add_new_line(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;
    char            tail[MAX_SIZE];

    /* break at the current character position */
    strcpy(tail, &line->text[textsw->cchar]);
    line->text[textsw->cchar] = 0;

    line->length = textsw->cchar;

    /* repaint new right side of line */
    txt2_paint_right(textsw, textsw->current, textsw->cchar);

    /* disable the wrapping extent, if it was active */
    line->flags &= ~TEXT_EXTENT;

    /* add logical right side of line as new line */
    txt2_insert_line(textsw, line, tail);

    /* is this the last one on the page? */
    if (line == textsw->last_vis)
	txt2_scroll_line_down(textsw, 1);

    /* we are now at the beginning of the next line */
    textsw->cline++;
    textsw->cchar = 0;
    textsw->current = line->next;

    /* paint new current line */
    txt2_paint_line(textsw, textsw->current, textsw->cline);

    /* concept of last line has changed, reset */
    txt2_set_last_showing(textsw);

    textsw->modified = TRUE;
}


/*
 * Routines that add characters programmatically w/o display overhead on per
 * character basis
 * 
 * (currently needs additions for tabs)
 */
Pkg_private void
txt2_insert_char(textsw, add_char)
    Textob         *textsw;
    char            add_char;
{
    TLine          *line = textsw->current;
    int             cindex = textsw->cchar;

    /* short circuit the entry of a new line */
    if (TEndOfLine(add_char)) {
	txt2_insert_new_line(textsw);
	return;
    }
    /* currently toss non-printing characters */
    if (!isprint((u_char) add_char) && add_char != TTab)
	return;

    /* insert it into the buffer internally */
    strcpy(txt2_scratch, &line->text[cindex]);

    line->text[cindex++] = add_char;
    line->length++;

    /* do we have a tab character? */
    if (add_char == TTab) {
	/* insert filler until get to next tabstop */
	while (cindex % textsw->tab_width) {
	    line->text[cindex++] = TTabFiller;
	    line->length++;
	}
	line->flags |= TEXT_TAB_PRESNT;
    }
    /* copy over remainer */
    strcpy(&line->text[cindex], txt2_scratch);

    /* bump the location where we are in string */
    textsw->cchar = cindex;

    /* is there need to handle the wrap aspect? */
    if ((int) line->length > textsw->view_width_chars) {

	/* repaint the current line */
	txt2_paint_line(textsw, line, textsw->cline);

	/* is this the last line? if so then scroll */
	if (textsw->cline == textsw->view_height_lines)
	    txt2_scroll_line_down(textsw, 1);

	/* do the wrap operation, as needed */
	txt2_check_wrap(textsw);
    }
    textsw->modified = TRUE;
}

/*
 * insert of complete line
 */
static void
txt2_insert_new_line(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;
    char            tail[MAX_SIZE];

    strcpy(tail, &line->text[textsw->cchar]);
    line->text[textsw->cchar] = 0;

    line->length = textsw->cchar;

    txt2_paint_line(textsw, line, textsw->cline);

    txt2_insert_line(textsw, line, tail);

    if (line == textsw->last_vis)
	txt2_scroll_line_down(textsw, 1);

    textsw->cline++;
    textsw->cchar = 0;
    textsw->current = line->next;

    textsw->modified = TRUE;
}

/*
 * closure on the insert() operation, rethink things
 */
Pkg_private void
txt2_insert_done(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    txt2_paint_line(textsw, line, textsw->cline);
    txt2_set_last_showing(textsw);
}

/*
 * Routines for deletion of characters/words/lines
 */
Pkg_private int
txt2_delete_char_left(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;
    TLine          *nline;
    short           got_tab;
    short           chk_tab;

    /* is it somewhere in the middle of the line? */
    if (textsw->cchar > 0) {

	chk_tab = (line->text[textsw->cchar - 1] == TTabFiller);

	/* delete single character or tabbed set */
	do {
	    got_tab = (line->text[textsw->cchar - 1] == TTab);

	    strcpy(txt2_scratch, &line->text[textsw->cchar]);
	    strcpy(&line->text[--textsw->cchar], txt2_scratch);
	    line->length--;

	} while (chk_tab && !got_tab);

	txt2_paint_right(textsw, textsw->current, textsw->cchar);
    } else
	/* is it not the first line in buffer? */
    if (line != textsw->first_line) {

	/* is it on the first line, scroll up */
	if (line == textsw->first_vis)
	    txt2_scroll_line_up(textsw, 1);

	/* join last line and current line together */
	nline = line->previous;
	textsw->current = nline;
	textsw->cline--;
	textsw->cchar = nline->length;
	strcat(nline->text, line->text);
	nline->length = strlen(nline->text);

	/* repaint right side, kill off old line */
	txt2_paint_right(textsw, textsw->current, textsw->cchar);
	txt2_kill_line(textsw, line);

	/* see if this is a wrapper! */
	txt2_check_wrap(textsw);
    } else
	window_bell(textsw->view);

    textsw->modified = TRUE;

    return TEXT_SUCCESS;
}

/*
 * delete the next character in the buffer
 */
Pkg_private int
txt2_delete_char_right(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;
    TLine          *nline;

    /* is this in the middle of the line? */
    if (textsw->cchar < (int) line->length) {

	/* delete single character or tabbed set */
	do {
	    strcpy(txt2_scratch, &line->text[textsw->cchar + 1]);
	    strcpy(&line->text[textsw->cchar], txt2_scratch);
	    line->length--;

	} while (line->text[textsw->cchar] == TTabFiller);

	txt2_paint_right(textsw, textsw->current, textsw->cchar);
    } else
	/* is this not the last character of the buffer? */
    if (line != textsw->last_line) {

	/* join current and next lines together */
	nline = line->next;
	strcat(line->text, nline->text);
	line->length = strlen(line->text);

	/* repaint the rest of line, kill the next */
	txt2_paint_right(textsw, textsw->current, textsw->cchar);
	txt2_kill_line(textsw, nline);

	/* see if we need to do more wrapping */
	txt2_check_wrap(textsw);
    } else
	window_bell(textsw->view);

    textsw->modified = TRUE;

    return TEXT_SUCCESS;
}


/*
 * delete the next word in the buffer, either direction.
 */
Pkg_private int
txt2_delete_word_left(textsw)
    Textob         *textsw;
{
    TLine          *tline;
    char           *c, *s, tchar;
    short           normal;

    /* delete the word character by character, until done */
    if (textsw->cchar == 0)
	(void) txt2_delete_char_left(textsw);

    if (textsw->cchar > 0) {

	tline = textsw->current;
	c = &tline->text[textsw->cchar - 1];
	s = &tline->text[0];
	tchar = *c;
	normal = isalnum((u_char) tchar) ? TRUE : FALSE;

	/* delete until we find the correct delimiter */
	do {
	    (void) txt2_delete_char_left(textsw);

	    tchar = *--c;
	}
	while (c >= s &&
	       (isalnum((u_char) *c) ? TRUE : FALSE) == normal);
    }
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_delete_word_right(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    char           *c;

    /* delete the word character by character, until done */
    if (textsw->cchar == tline->length)
	(void) txt2_delete_char_right(textsw);
    else {
	c = &tline->text[textsw->cchar];

	/* delete until we find the correct delimiter */
	do {
	    (void) txt2_delete_char_right(textsw);
	}
	while (textsw->cchar != tline->length && !isspace(*c));
    }

    return TEXT_SUCCESS;
}



/*
 * delete the line to left of the cursor
 */
Pkg_private int
txt2_delete_line_left(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    /* are we already at the beginning of the line? */
    if (textsw->cchar > 0) {

	/* move the part of line after caret into line */
	strcpy(txt2_scratch, &line->text[textsw->cchar]);
	XV_BZERO(line->text, sizeof(line->text));
	strcpy(line->text, txt2_scratch);

	line->length = strlen(line->text);
	textsw->cchar = 0;

	txt2_paint_right(textsw, textsw->current, textsw->cchar);

	/* see if there is need to check the wrapping */
	txt2_check_wrap(textsw);
    }
    return TEXT_SUCCESS;
}

/*
 * delete to the end of the line
 */
Pkg_private int
txt2_delete_line_right(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;
    TLine          *nline;

    /* are we in the middle of the line? */
    if (textsw->cchar != line->length) {
	line->length = textsw->cchar;
	line->text[textsw->cchar] = 0;
	txt2_paint_right(textsw, textsw->current, textsw->cchar);
    } else
	/* is this not the last line in the buffer? */
    if (line != textsw->last_line) {

	/* join this and next line */
	nline = line->next;
	strcat(line->text, nline->text);
	line->length = strlen(line->text);

	/* repaint and kill the next line */
	txt2_paint_right(textsw, textsw->current, textsw->cchar);
	txt2_kill_line(textsw, nline);

	/* see if there is need to check the wrapping */
	txt2_check_wrap(textsw);
    } else
	window_bell(textsw->view);

    return TEXT_SUCCESS;
}

